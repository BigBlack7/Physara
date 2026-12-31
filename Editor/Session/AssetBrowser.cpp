#include "AssetBrowser.hpp"

/// @file
/// @brief 在 CPU 编辑边界协调目录快照, 固定模型计划, GPU 回执和磁盘源复核.

#include <algorithm>
#include <cassert>
#include <exception>
#include <utility>

#include <Asset/SourceVerification.hpp>
#include <Core/Jobs.hpp>

#include "Commands/EditHistory.hpp"

namespace Physara::Editor::Detail
{
    // 场景名称只做词法核对. 不对目录中的每个文件打开句柄或分配加载登记.
    BrowserIndex::BrowserIndex(const Asset::CatalogSnapshot &snapshot)
    {
        const auto append = [&](const std::filesystem::path &path, bool directory,
                                std::optional<Asset::CatalogKind> kind, const std::vector<std::uint8_t> &rules)
        {
            const auto bytes = path.generic_u8string();
            items.push_back({path, {reinterpret_cast<const char *>(bytes.data()), bytes.size()},
                             kind, directory, rules});
        };
        for (const auto &dir : snapshot.directories)
        {
            append(dir, true, {}, {});
        }
        for (const auto &dir : snapshot.scenes.directories)
        {
            append(dir, true, {}, {});
        }
        // 先固定目录在 items 中的位置. 文件只在后缀区间排序, 不改变 children 持有的目录下标.
        std::ranges::sort(items, {}, &BrowserEntry::text);
        for (std::size_t i = 0; i < items.size(); ++i)
        {
            children[items[i].path.parent_path()].push_back(i);
        }
        const auto directoryCount = items.size();
        for (const auto &file : snapshot.entries)
        {
            append(file.source, false, file.kind, file.insensitive);
        }
        for (const auto &file : snapshot.scenes.files)
        {
            if (std::holds_alternative<SceneDocumentPath>(SceneDocumentPath::Parse(file.source)))
            {
                append(file.source, false, {}, file.insensitive);
            }
        }
        std::ranges::sort(items.begin() + directoryCount, items.end(), {}, &BrowserEntry::text);
    }

    bool BrowserIndex::Contains(const std::filesystem::path &directory) const
    {
        const auto found = children.find(directory.parent_path());
        return found != children.end() && std::ranges::any_of(found->second,
            [&](std::size_t i) { return items[i].path == directory; });
    }

    /// @brief 复查只固定候选版本, 不借用可能更换的 Scene 或 UI.
    struct ModelSourceCheck
    {
        std::uint64_t serial;
        Core::ProjectRoot root;
        Asset::ModelVersion model;
    };

    /// @brief 只把候选序号与文件校验结果交回 UI 线程.
    struct CheckedModelSource
    {
        std::uint64_t serial;
        Asset::SourceVerification source;
    };

    using ModelCheckQueue = Core::JobQueue<ModelSourceCheck, CheckedModelSource>;

    /// @brief 用候选固定的依赖清单复查磁盘. 异常转成可显示的不可用状态.
    static CheckedModelSource CheckModelSource(const ModelSourceCheck &job, std::stop_token stop) noexcept
    {
        try
        {
            return {job.serial, Asset::VerifySource(job.root, *job.model, stop)};
        }
        catch (const std::exception &error)
        {
            return {job.serial, {Asset::SourceMatch::Unavailable, Core::BoundedText(error.what())}};
        }
    }

    /// @brief 从共享资产请求取得本次候选, 单独固定受影响记录和目标运行期身份.
    struct PendingModelChange
    {
        Scene::SceneId document;
        Asset::AssetRequest load;
        std::optional<std::uint32_t> sourceScene;
        Asset::ModelVersion model;
        Scene::ModelReplacement mode = Scene::ModelReplacement::Adopt;
        std::optional<Scene::Change> plan;
        std::vector<Scene::EntityHandle> handles;
        std::uint64_t checkedRevision{};
        ModelCheckQueue::Id check;
        // 取得准备借用时标记. 未交给 Renderer 的后继计划退役时不产生回执.
        bool handedToRenderer{};
    };

    /// @brief 一个会话同时只推进一个采用流程. 目录和共享资产请求由 AssetManager 发布.
    /// 主动卸载的来源随项目保留, 不依附于某一份文档, 当前选择或可淘汰的缩略图.
    struct AssetBrowser::State
    {
        std::optional<BrowserAsset> selection;
        std::shared_ptr<const Asset::CatalogSnapshot> catalog;
        std::shared_ptr<const BrowserIndex> index;
        std::optional<Core::BoundedText> issue;
        std::optional<PendingModelChange> pending;
        ModelChangeStatus status;
        std::optional<ReleasedModelPreparation> released;
        std::unique_ptr<ModelCheckQueue> checks;
        bool catalogStarted{};
        std::optional<Asset::RequestId> beforeSave; ///< 已在保存前开始的目录轮次, 等结算后再发一次.
        // 卸载记录跟随文件和请求选项. 此时登记已释放, 不能用槽号或解析后的 scene 代替原选项.
        struct Unloaded
        {
            Asset::CatalogEntry file;
            std::optional<std::uint32_t> scene;
        };

        // 图像与环境共用原有额度. 模型另计, 默认选项与显式 scene 0 也不能互相解除.
        struct History
        {
            std::vector<Unloaded> unloaded;
            std::size_t units{};
            bool limitReached{};
        };
        History images;
        History models;
        // 正式槽跨种类共用. 只记录完整身份, 槽号复用不会继承明确加载的许可.
        std::vector<Asset::AssetId> explicitLoads;

        // 卸载后登记已不存在. 保留实际拼写和查找规则. 显式手输路径可能没有对应的目录项.
        [[nodiscard]] bool SameSource(const Unloaded &item, const std::filesystem::path &path,
                                      Asset::CatalogKind kind, std::optional<std::uint32_t> scene) const noexcept
        {
            if (item.file.kind != kind || item.scene != scene)
            {
                return false;
            }
            if (const auto *current = catalog ? catalog->FindExact(path) : nullptr)
            {
                // 拼写不同须由两次目录观察共同确认, 避免把大小写敏感目录中的邻项计入同一来源.
                return item.file.Name().Matches(current->Name());
            }
            return item.file.Name().Matches(path);
        }

        // 只在正式登记已经撤销后记录. 条数和 UTF-16 路径单元分别限量, 达限后保留已有记录.
        void RememberUnload(const BrowserAsset &target) noexcept
        {
            auto &history = target.kind == Asset::CatalogKind::Model ? models : images;
            if (history.limitReached || std::ranges::any_of(history.unloaded, [&](const auto &item)
                {
                    return SameSource(item, target.path, target.kind, target.scene);
                }))
            {
                return;
            }
            const auto units = target.path.native().size();
            if (history.unloaded.size() >= 4096 || units > 1024 * 1024 - history.units)
            {
                history.limitReached = true;
                return;
            }
            try
            {
                const auto *observed = catalog ? catalog->FindExact(target.path) : nullptr;
                auto file = observed ? *observed : Asset::CatalogEntry{target.path, target.kind, {}};
                history.unloaded.push_back({std::move(file), target.scene});
                history.units += units;
            }
            catch (const std::exception &)
            {
                // 正式卸载已成功. 无法可靠保留意图时只允许明确加载, 其它消费者不能替代用户操作.
                history.limitReached = true;
            }
        }

        // 同一次明确请求提供两份证据. 名称和选项用于移除旧记录, 完整登记身份用于历史不全时放行.
        // 归还路径空间不能补回超限期间缺失的历史, 该项目内仍须逐次核对登记身份.
        void ResumePreview(const std::filesystem::path &path, Asset::CatalogKind kind,
                           std::optional<std::uint32_t> scene, Asset::AssetId id) noexcept
        {
            auto &history = kind == Asset::CatalogKind::Model ? models : images;
            // 只使用服务实际返回的槽号, 存量受正式登记表上限约束. 满额前的明确请求也能继续显示.
            try
            {
                if (explicitLoads.size() <= id.index)
                {
                    explicitLoads.resize(std::size_t(id.index) + 1);
                }
                explicitLoads[id.index] = id;
            }
            catch (const std::exception &)
            {
                // 历史完整时仍可按名称解除卸载记录. 历史已有缺口时必须保存登记身份, 失败只影响预览.
                if (history.limitReached)
                {
                    issue.emplace("Load accepted. Not enough memory to resume preview. Retry loading.");
                    return;
                }
            }
            std::erase_if(history.unloaded, [&](const auto &item)
            {
                if (!SameSource(item, path, kind, scene))
                {
                    return false;
                }
                history.units -= item.file.source.native().size();
                return true;
            });
        }


        /// @brief 终止本计划的磁盘复查, 暂存需要交给 Runtime 的驻留退出回执.
        void RetirePlan(bool adopted = false) noexcept
        {
            if (pending->check.IsValid())
            {
                checks->Cancel(pending->check);
                pending->check = {};
            }
            if (pending->plan)
            {
                // 同一轮 CPU 可重规划再取消. 只有已交给 Renderer 的计划产生退出回执.
                if (std::exchange(pending->handedToRenderer, false))
                {
                    assert(!released);
                    released = ReleasedModelPreparation{status.candidate, adopted};
                }
                pending->plan.reset();
            }
        }

        /// @brief 结束本次采用并保留阶段诊断. 共享导入的发布资格仍归 AssetManager.
        void End(ModelChangePhase phase, Core::BoundedText detail, bool adopted = false) noexcept
        {
            if (pending)
            {
                RetirePlan(adopted);
                pending.reset();
            }
            status.phase = phase;
            status.detail = detail;
        }

        /// @brief 申请目录作业并保留准入错误, 上一份可读快照仍由服务持有.
        void RefreshCatalog(Asset::AssetManager &assets)
        {
            if (auto result = assets.RefreshCatalog(); std::holds_alternative<Asset::AssetFailure>(result))
            {
                issue = std::get<Asset::AssetFailure>(result).description;
            }
            else
            {
                issue.reset();
            }
        }

        /// @brief 只在文档记录变化后重查组. 不相关变更保留既有 GPU 和确认资格.
        void Plan(Scene::Scene &scene)
        {
            auto &current = *pending;
            const auto revision = scene.Versions().document;
            const auto versions = scene.PinnedModels();
            if (std::ranges::none_of(versions, [&](const auto &version)
                { return Asset::SameModelSource(*version, *current.model); }))
            {
                End(ModelChangePhase::Current, Core::BoundedText("Source loaded. No active instances use it."));
                return;
            }
            auto result = scene.Plan(Scene::ReplaceModelGroup{current.model, current.mode});
            current.checkedRevision = revision;
            if (const auto *error = std::get_if<Core::BoundedText>(&result))
            {
                RetirePlan();
                status.phase = ModelChangePhase::Conflict;
                status.detail = *error;
                return;
            }
            auto plan = std::get<Scene::Change>(std::move(result));
            if (plan.Empty())
            {
                End(ModelChangePhase::Current, Core::BoundedText("The effective group already matches the source"));
                return;
            }
            std::vector<Scene::EntityHandle> handles;
            handles.reserve(plan.before.size());
            for (const auto &record : plan.before)
            {
                handles.push_back(*scene.Find(record.id));
            }
            if (!current.plan || current.plan->before != plan.before || current.handles != handles)
            {
                RetirePlan();
                if (!Core::AdvanceGeneration(status.candidate))
                {
                    End(ModelChangePhase::Failed, Core::BoundedText("Model adoption identity exhausted"));
                    return;
                }
                status.phase = ModelChangePhase::Preparing;
                status.detail.Assign("Waiting for the candidate's static geometry and material uploads");
            }
            // 重新实例化的空闲持久 ID 可被无关创建消耗. 组未变时用最新 ID, 复用同一静态资源资格.
            current.plan = std::move(plan);
            current.handles = std::move(handles);
        }
    };

    AssetBrowser::AssetBrowser() : m_State(std::make_unique<State>()) {}
    AssetBrowser::~AssetBrowser() = default;

    void AssetBrowser::ShowCatalog(Asset::AssetManager &assets)
    {
        auto &state = *m_State;
        if (!state.catalogStarted)
        {
            state.catalogStarted = true;
            state.RefreshCatalog(assets);
        }
    }

    void AssetBrowser::SceneSaved(Asset::AssetManager &assets)
    {
        auto &state = *m_State;
        const auto catalog = assets.Catalog();
        if (catalog.state == Asset::AssetState::Loading)
        {
            // 服务会合并扫描中的请求. 记下这轮编号, 让 Advance 在其结束后申请提交后的快照.
            state.beforeSave = catalog.request;
        }
        else if (state.catalogStarted || catalog.published)
        {
            state.beforeSave.reset();
            state.RefreshCatalog(assets);
        }
        // 从未浏览过的项目仍由 ShowCatalog 按需启动, 不为保存强制打开面板.
    }

    Asset::AssetId AssetBrowser::Registered(const Asset::AssetManager &assets, const BrowserAsset &target) noexcept
    {
        return assets.FindRegistered(target.path, target.kind == Asset::CatalogKind::Model ?
            std::optional(Asset::ModelImportOptions{target.scene}) : std::nullopt);
    }

    bool AssetBrowser::Missing(const BrowserAsset &asset) const noexcept
    {
        const auto &catalog = m_State->catalog;
        // 缺失判定使用当前完整目录中条目的查找规则, 无需再次打开源文件.
        return catalog && catalog->Missing(asset.path, asset.kind);
    }

    void AssetBrowser::Focus(const ModelSource &source)
    {
        m_State->selection = BrowserAsset{source.path, Asset::CatalogKind::Model, source.scene};
    }

    void AssetBrowser::Locate(BrowserAsset source)
    {
        m_State->selection = std::move(source);
    }

    const std::shared_ptr<const BrowserIndex> &AssetBrowser::Index() const noexcept { return m_State->index; }
    const std::optional<BrowserAsset> &AssetBrowser::Selection() const noexcept { return m_State->selection; }
    const ModelChangeStatus &AssetBrowser::Status() const noexcept { return m_State->status; }
    const std::optional<Core::BoundedText> &AssetBrowser::Issue() const noexcept { return m_State->issue; }

    const Scene::Change *AssetBrowser::ReplacementPlan() const noexcept
    {
        const auto &pending = m_State->pending;
        return pending && pending->mode == Scene::ModelReplacement::Reinstantiate && pending->plan ?
            &*pending->plan : nullptr;
    }

    // 结束后仍保留候选号和诊断供面板显示. 只有 pending 还持有原文档的采用意图.
    bool AssetBrowser::CanCancel(Scene::SceneId document, std::uint64_t candidate) const noexcept
    {
        return m_State->pending && m_State->pending->document == document && m_State->status.candidate == candidate;
    }

    void AssetBrowser::Cancel() noexcept
    {
        if (m_State->pending)
        {
            m_State->End(ModelChangePhase::Idle, {});
        }
    }

    void AssetBrowser::Shutdown() noexcept
    {
        Cancel();
        m_State->checks.reset();
    }

    void AssetBrowser::AcceptModelLoad(const std::filesystem::path &path, std::optional<std::uint32_t> scene,
                                       Asset::AssetId id) noexcept
    try
    {
        // 手输路径可能保留点组件. 仅对服务已验证并受理的路径复用 ResourcePath::Parse 的词法化简.
        // 大小写仍由目录规则判定. 传入原请求的 scene 选项和返回的完整身份, 不重新打开文件.
        auto source = path.lexically_normal();
        source.make_preferred();
        m_State->ResumePreview(source, Asset::CatalogKind::Model, scene, id);
    }
    catch (const std::exception &)
    {
        // 导入已经受理. 路径临时存储失败时保留卸载意图, 不影响后续实例提交.
        m_State->issue.emplace("Import accepted. Cannot resume the preview. Retry with Load.");
    }

    const char *AssetBrowser::PreviewBlock(const BrowserAsset &target, Asset::AssetId id) const noexcept
    {
        const auto &state = *m_State;
        // 历史截断后, 查不到卸载记录不能证明用户从未卸载. 先核对本项目明确加载的槽和代.
        const auto &history = target.kind == Asset::CatalogKind::Model ? state.models : state.images;
        if (history.limitReached && (!id.IsValid() || id.index >= state.explicitLoads.size() ||
                                   state.explicitLoads[id.index] != id))
        {
            return "Preview history full. Use Load.";
        }
        for (const auto &item : history.unloaded)
        {
            if (state.SameSource(item, target.path, target.kind, target.scene))
            {
                return "Unloaded. Use Load to resume preview.";
            }
        }
        return nullptr;
    }

    void AssetBrowser::ResetProject() noexcept
    {
        Shutdown();
        auto &state = *m_State;
        state.selection.reset();
        state.catalog.reset();
        state.index.reset();
        state.catalogStarted = false;
        state.beforeSave.reset();
        state.models = {};
        state.images = {};
        state.explicitLoads.clear();
        state.issue.reset();
        // 若旧计划已经交给 Renderer, 其释放通知仍待转交. 延续原序号, 避免与新候选混淆.
        state.status = ModelChangeStatus{.candidate = state.status.candidate};
    }

    void AssetBrowser::Handle(Asset::AssetManager &assets, Scene::Scene &scene, const AssetBrowserIntent &intent,
                             bool frozen)
    {
        auto &state = *m_State;
        using enum AssetBrowserAction;
        if (intent.document != scene.Id())
        {
            return;
        }
        if (intent.action == RefreshCatalog)
        {
            state.RefreshCatalog(assets);
            return;
        }
        if (intent.action == CancelCatalog)
        {
            // 目录序号只在当前服务内有效. 上方先排除旧文档, 再由服务核对请求号和进行中状态.
            assets.CancelCatalog(intent.catalogRequest);
            return;
        }
        if (intent.action == Select)
        {
            state.selection = intent.target;
            state.issue.reset();
            return;
        }
        if (intent.action == Cancel)
        {
            if (CanCancel(intent.document, intent.candidate))
            {
                this->Cancel();
            }
            return;
        }
        if (frozen)
        {
            return;
        }
        state.issue.reset();
        // 采用类动作只对交回的候选序号生效. 磁盘检查接受后仍须等待 CPU 边界消费.
        if (intent.action == PlanReplacement || intent.action == Confirm)
        {
            if (!state.pending || !state.pending->model || intent.candidate != state.status.candidate)
            {
                return;
            }
            auto &pending = *state.pending;
            if (intent.action == PlanReplacement && state.status.phase == ModelChangePhase::Conflict)
            {
                pending.mode = Scene::ModelReplacement::Reinstantiate;
                state.Plan(scene);
            }
            else if (intent.action == Confirm && state.status.phase == ModelChangePhase::Ready)
            {
                if (pending.checkedRevision != scene.Versions().document)
                {
                    state.Plan(scene);
                }
                if (!state.pending || state.status.phase != ModelChangePhase::Ready ||
                    state.status.candidate != intent.candidate || assets.StatusModel(pending.load.asset).request != pending.load.request)
                {
                    return;
                }
                if (!state.checks)
                {
                    state.checks = std::make_unique<ModelCheckQueue>(2, 1, CheckModelSource);
                }
                // 随固定模型复制当前服务的根. 复查期间只读作业持有的值, 切项目时先撤销这次复查.
                const auto submitted = state.checks->TrySubmit(std::make_unique<ModelSourceCheck>(
                    ModelSourceCheck{state.status.candidate, assets.Root(), pending.model}));
                if (const auto *id = std::get_if<ModelCheckQueue::Id>(&submitted))
                {
                    pending.check = *id;
                    state.status.phase = ModelChangePhase::Verifying;
                    state.status.detail.Assign("Verifying the actual model and dependency bytes");
                }
                else
                {
                    state.issue.emplace("Source verification is busy. Confirm again when it is available.");
                }
            }
            return;
        }
        if (!intent.target)
        {
            return;
        }
        const auto &target = *intent.target;
        const auto id = Registered(assets, target);
        if (intent.action == Unload)
        {
            if (const auto error = assets.Unload(id))
            {
                state.issue = error->description;
                return;
            }
            state.RememberUnload(target);
            if (state.pending && state.pending->load.asset == id)
            {
                this->Cancel();
            }
            state.selection.reset();
            return;
        }
        if (intent.action != Load && intent.action != Refresh)
        {
            return;
        }
        const auto submit = [&]
        {
            using enum Asset::CatalogKind;
            switch (target.kind)
            {
            case Model: return assets.RequestModel(target.path, {target.scene});
            case Image: return assets.RequestImage(target.path);
            case Environment: return assets.RequestEnvironment(target.path);
            }
            return Asset::AssetManager::Submission{Asset::AssetFailure{
                Asset::AssetError::InvalidConfiguration, Core::BoundedText("Unsupported asset type")}};
        };
        // 推断值只约束刷新后的实例采用. 登记和卡片仍使用 target.scene, 保留默认与显式选择的区别.
        auto sourceScene = target.scene;
        if (!sourceScene && target.kind == Asset::CatalogKind::Model && intent.action == Refresh)
        {
            if (const auto published = assets.StatusModel(id).published)
            {
                sourceScene = published->sourceScene;
            }
            else
            {
                // 未明确选择源 scene 时, 从仍匹配的固定记录推断默认采用目标.
                const auto *observed = state.catalog ? state.catalog->FindModel(target.path) : nullptr;
                for (const auto &model : scene.PinnedModels())
                {
                    const auto name = model->SourceName();
                    if (observed ? observed->Name().Matches(model->source) : name.Matches(target.path))
                    {
                        if (sourceScene && *sourceScene != model->sourceScene)
                        {
                            state.issue.emplace("Choose a source scene for this model before refreshing");
                            return;
                        }
                        sourceScene = model->sourceScene;
                    }
                }
            }
        }
        // 源刷新推进同一登记的请求代. 只有模型刷新会另起一个文档采用流程.
        if (intent.action == Refresh && id.IsValid())
        {
            if (const auto error = assets.InvalidateSource(id))
            {
                state.issue = error->description;
                return;
            }
        }
        const auto submitted = submit();
        if (const auto *error = std::get_if<Asset::AssetFailure>(&submitted))
        {
            state.issue = error->description;
            return;
        }
        // 只在用户的加载请求真正被受理后解除. 目录刷新和其它消费者的加载不替用户决定.
        state.ResumePreview(target.path, target.kind, target.scene, std::get<Asset::AssetRequest>(submitted).asset);
        if (intent.action == Refresh && target.kind == Asset::CatalogKind::Model)
        {
            this->Cancel();
            if (!Core::AdvanceGeneration(state.status.candidate))
            {
                state.issue.emplace("Model adoption identity exhausted");
                return;
            }
            state.pending.emplace(PendingModelChange{.document = scene.Id(),
                .load = std::get<Asset::AssetRequest>(submitted), .sourceScene = sourceScene});
            state.status.target = target;
            state.status.phase = ModelChangePhase::Loading;
            state.status.revision = {};
            state.status.detail = {};
        }
    }

    void AssetBrowser::Advance(Asset::AssetManager &assets, Scene::Scene &scene, Renderer::View &view,
                               EditHistory &history, bool frozen)
    try
    {
        auto &state = *m_State;
        const auto catalog = assets.Catalog();
        if (state.beforeSave && (catalog.request != *state.beforeSave || catalog.state != Asset::AssetState::Loading))
        {
            // 更新一轮就能覆盖期间的多次保存. 已有更新请求时尊重它的失败或取消, 不自动重试.
            const bool needsScan = catalog.request == *state.beforeSave;
            state.beforeSave.reset();
            if (needsScan)
            {
                state.RefreshCatalog(assets);
            }
        }
        // 发起下一轮不会同步替换索引. 这里仍消费本轮边界已经发布的结果, 即使补扫还在等待.
        const auto &published = catalog.published;
        if (published != state.catalog)
        {
            // 先切换缺失判据并撤下旧索引. 索引分配失败时仍须按新快照核对选择和候选.
            state.catalog = published;
            state.index.reset();
            if (state.selection && Missing(*state.selection))
            {
                state.selection.reset();
            }
            if (state.pending && Missing(*state.status.target))
            {
                state.End(ModelChangePhase::Failed, Core::BoundedText("Source is missing from the refreshed catalog"));
            }
            if (published)
            {
                // 展示索引失败不撤销已接纳的模型工作. 再次刷新可重新创建.
                try
                {
                    state.index = std::make_shared<BrowserIndex>(*published);
                }
                catch (const std::exception &error)
                {
                    state.issue.emplace(error.what());
                }
            }
        }
        // 先取结果, 再复验文档, 请求代和组计划. 计划可能在同一个 CPU 边界被重新生成.
        std::optional<CheckedModelSource> checked;
        if (state.checks)
        {
            while (auto completion = state.checks->TakeCompleted())
            {
                if (completion->serial == state.status.candidate)
                {
                    checked = std::move(completion);
                }
            }
        }
        if (!state.pending)
        {
            return;
        }
        auto &pending = *state.pending;
        if (pending.document != scene.Id() || frozen)
        {
            Cancel();
            return;
        }
        const auto outcome = assets.StatusModel(pending.load.asset);
        if (outcome.request != pending.load.request ||
            (pending.model && (outcome.state != Asset::AssetState::CpuReady || pending.model != outcome.published)))
        {
            state.End(ModelChangePhase::Failed, Core::BoundedText("The selected asset request has expired"));
            return;
        }
        if (!pending.model)
        {
            if (outcome.state == Asset::AssetState::Loading)
            {
                return;
            }
            if (outcome.state != Asset::AssetState::CpuReady)
            {
                state.End(ModelChangePhase::Failed, outcome.failure ? outcome.failure->description :
                    Core::BoundedText("The source refresh did not publish a model"));
                return;
            }
            pending.model = outcome.published;
            state.status.revision = pending.model->revision;
            // 刷新仍发布新版本, 但旧列表授权的编号只能解释同一主文件. 在建组计划之前退役候选,
            // 使后续的冲突确认也不能把重排后的场景当成原选择. 外部依赖单独变化仍走常规采用.
            const auto &inspected = state.status.target->inspected;
            if (inspected && (pending.model->inputFiles.empty() ||
                pending.model->inputFiles.front().fingerprint != *inspected))
            {
                state.End(ModelChangePhase::Failed,
                    Core::BoundedText("Source scenes changed. Choose the source scene again before refreshing."));
                return;
            }
            if (pending.sourceScene && *pending.sourceScene != pending.model->sourceScene)
            {
                state.End(ModelChangePhase::Failed,
                    Core::BoundedText("The default source scene changed. Select the intended source scene."));
                return;
            }
            state.Plan(scene);
        }
        else if (pending.checkedRevision != scene.Versions().document)
        {
            state.Plan(scene);
        }
        if (checked && state.pending && checked->serial == state.status.candidate &&
            state.status.phase == ModelChangePhase::Verifying)
        {
            if (checked->source.result != Asset::SourceMatch::Unchanged)
            {
                state.End(ModelChangePhase::Failed, checked->source.detail);
                return;
            }
            pending.check = {};
            if (history.HasGesture())
            {
                state.status.phase = ModelChangePhase::Ready;
                state.status.detail.Assign("Finish the active edit and confirm again");
                return;
            }
            // 历史入口先准备相机回退再校验和提交 Scene. 保留 plan 槽供两种结果共用退休路径.
            if (const auto error = history.ApplyPlannedScene(scene, view, std::move(*pending.plan)))
            {
                state.End(ModelChangePhase::Failed, *error);
            }
            else
            {
                state.End(ModelChangePhase::Applied, Core::BoundedText("The scene now pins the new source version"), true);
            }
        }
    }
    catch (const std::exception &error)
    {
        m_State->End(ModelChangePhase::Failed, Core::BoundedText(error.what()));
    }

    std::optional<ModelAssetPreparation> AssetBrowser::AcquireGpu(const Scene::Scene *scene) noexcept
    {
        auto &state = *m_State;
        if (!state.released && state.status.phase == ModelChangePhase::Preparing && state.pending &&
            state.pending->plan && scene &&
            state.pending->document == scene->Id() && state.pending->checkedRevision == scene->Versions().document)
        {
            state.pending->handedToRenderer = true;
            return ModelAssetPreparation{state.status.candidate, &*state.pending->plan, state.pending->model.get()};
        }
        return std::nullopt;
    }

    void AssetBrowser::ReportGpu(std::uint64_t request, Renderer::ViewSettingReason reason,
                                 Core::BoundedText detail) noexcept
    {
        auto &state = *m_State;
        if (state.status.phase != ModelChangePhase::Preparing || state.status.candidate != request ||
            !state.pending || !state.pending->handedToRenderer)
        {
            return;
        }
        using enum Renderer::ViewSettingReason;
        if (reason == None)
        {
            state.status.phase = ModelChangePhase::Ready;
            state.status.detail = {};
        }
        else if (reason == ShaderPending || reason == SceneResidencyPending || reason == UploadPending)
        {
            state.status.detail = detail;
        }
        else
        {
            state.End(ModelChangePhase::Failed, detail);
        }
    }

    std::optional<ReleasedModelPreparation> AssetBrowser::TakeReleased() noexcept
    {
        return std::exchange(m_State->released, std::nullopt);
    }
}
