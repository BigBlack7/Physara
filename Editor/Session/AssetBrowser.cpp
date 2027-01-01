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
        Asset::AssetId reselectedDefault; ///< 显式选中了文件默认项时, 保留同文件默认登记的完整身份.
        Asset::ModelVersion model;
        Scene::ModelReplacement mode = Scene::ModelReplacement::Adopt;
        std::optional<Scene::Change> plan;
        std::vector<Scene::EntityHandle> handles;
        std::vector<std::uint32_t> candidateOnly; ///< 没有同号活动成员的候选节点下标, 不属于退役闭包.
        std::uint64_t checkedRevision{};
        ModelCheckQueue::Id check;
        std::optional<Scene::EntityHandle> confirmedCamera;
        // 取得准备借用时标记. 未交给 Renderer 的后继计划退役时不产生回执.
        bool handedToRenderer{};
    };

    // 用导入时保留的摘要和源值生成面板概览. 各项独立比较, 不能据此给实例槽建立映射.
    static ModelComparison Compare(const Asset::ModelRecord &previous, const Asset::ModelRecord &next)
    {
        ModelComparison result{previous.sourceVersion, next.sourceVersion, next.sourceScene,
                               Asset::CompareModelSources(previous, next)};
        const auto sameGeometry = [](const Asset::ModelMesh &a, const Asset::ModelMesh &b)
        {
            return a.sourceIndex == b.sourceIndex &&
                std::ranges::equal(a.primitives, b.primitives, {}, &Asset::ModelPrimitive::geometryFingerprint,
                                   &Asset::ModelPrimitive::geometryFingerprint);
        };
        result.geometry = !std::ranges::equal(previous.meshes, next.meshes, sameGeometry);
        result.color = !std::ranges::equal(previous.materials, next.materials, {},
                                           &Asset::ModelMaterial::baseColor, &Asset::ModelMaterial::baseColor);
        result.images = !std::ranges::equal(previous.images, next.images,
            [](const Asset::ModelImage &a, const Asset::ModelImage &b)
            {
                return a.sourceIndex == b.sourceIndex && a.pixels.width == b.pixels.width &&
                       a.pixels.height == b.pixels.height && a.pixelFingerprint == b.pixelFingerprint;
            });
        // 首文件的变化已由源版本和描述单独表达. 这里专指参与导入的外部文件.
        if (!previous.inputFiles.empty() && !next.inputFiles.empty())
        {
            result.dependencies = !std::ranges::equal(std::span(previous.inputFiles).subspan(1),
                std::span(next.inputFiles).subspan(1), [](const auto &a, const auto &b)
                {
                    return a.source == b.source && a.fingerprint == b.fingerprint;
                });
        }
        return result;
    }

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
        std::uint64_t observedRevision{}; ///< 仅在文档变化后复查已结束的显示结果.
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

        // 按槽号查找, 用登记代和文档限定有效期. checkedPins 为假时, scene 仅供没有同文件实例时参考.
        // 核对固定版后, scene 有值表示已确定的默认编号, 空值表示须显式重选. 两种状态均不持有模型.
        struct DefaultChoice
        {
            Asset::AssetId asset;
            Scene::SceneId document;
            std::optional<std::uint32_t> scene;
            bool checkedPins{};
        };
        std::vector<DefaultChoice> defaults;

        // 提交前留足槽位, 避免历史已经接受变更后再分配. 未登记时不替默认来源发起加载.
        void ReserveDefault(Asset::AssetId id)
        {
            if (id.IsValid() && defaults.size() <= id.index)
            {
                defaults.resize(id.index + 1);
            }
        }

        // 显式刷新匹配活动组或成功提交后, 才用事先预留的登记槽记录重选结果并清除重选要求.
        void AcceptReselection() noexcept
        {
            const auto id = pending->reselectedDefault;
            if (id.IsValid())
            {
                defaults[id.index] = {id, pending->document, pending->model->sourceScene, true};
            }
        }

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

        // 先撤销后台复查和计划借用, 再释放候选. 已采用和明确保留只留下展示摘要.
        void End(ModelChangePhase phase, Core::BoundedText detail, bool adopted = false) noexcept
        {
            if (pending)
            {
                RetirePlan(adopted);
                pending.reset();
            }
            status.phase = phase;
            status.detail = detail;
            if (phase == ModelChangePhase::Idle || phase == ModelChangePhase::Failed)
            {
                status.comparison.reset();
                status.replacement = false;
            }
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

        // 计划改变时, 旧驻留回执和磁盘复查均失去授权. 冲突页的准备按钮也要换代.
        bool NextPlan()
        {
            // 首次发布沿用刷新号, 加载期间按下的保留按钮仍指向同一次请求.
            if (status.phase == ModelChangePhase::Loading)
            {
                return true;
            }
            RetirePlan();
            if (!Core::AdvanceGeneration(status.candidate))
            {
                End(ModelChangePhase::Failed, Core::BoundedText("Model adoption identity exhausted"));
                return false;
            }
            return true;
        }

        // 冲突时从当前实例及来源成员取得明细. 有计划时沿用 before 的句柄顺序, 包含重建删除闭包.
        void Describe(const Scene::Scene &scene, const Asset::ModelRecord &previous, Scene::ModelConflict conflict,
                      Core::BoundedText reason)
        {
            auto &current = *pending;
            auto report = Compare(previous, *current.model);
            report.conflict = conflict;
            report.reason = reason;
            if (!current.plan)
            {
                current.handles.clear();
                scene.VisitEntities([&](Scene::EntityHandle handle, const Scene::EntityView &entry)
                {
                    if (entry.model && Asset::SameModelSource(**entry.model, *current.model))
                    {
                        current.handles.push_back(handle);
                    }
                });
            }
            // 汇总本组所有实例仍存活的源节点号. 附加后代即使同号也只参与退役和损失统计.
            std::vector<std::uint32_t> represented;
            for (const auto handle : current.handles)
            {
                const auto entry = scene.Get(handle);
                const auto &record = entry->record;
                if (record.model && Asset::SameModelSource(*record.model, *current.model))
                {
                    ++report.instances;
                }
                if (conflict != Scene::ModelConflict::None && entry->sourceNode &&
                    Asset::SameModelSource(**entry->model, *current.model))
                {
                    represented.push_back(entry->sourceNode->sourceIndex);
                }
                report.overrides += record.overrides.size();
            }
            current.candidateOnly.clear();
            if (conflict != Scene::ModelConflict::None)
            {
                std::ranges::sort(represented);
                const auto &nodes = current.model->nodes;
                for (std::uint32_t i = 0; i < nodes.size(); ++i)
                {
                    if (!std::ranges::binary_search(represented, nodes[i].sourceIndex))
                    {
                        current.candidateOnly.push_back(i);
                    }
                }
            }
            status.comparison = report;
        }

        // 显式实例也按文件当时的默认项取证, 不能用实例选中的编号代替. 每次规划都要核对全部同文件固定版.
        // 普通 Load 可能已读到改指后的编号. 首次取得固定版证据要先替换参考值, 即使随后会拒绝候选.
        bool CheckDefault(std::span<const Asset::ModelVersion> versions)
        {
            const auto &current = *pending;
            auto &choice = defaults[current.load.asset.index];
            std::optional<std::uint32_t> pinned;
            for (const auto &version : versions)
            {
                if (!Asset::SameModelFile(*version, *current.model))
                {
                    continue;
                }
                if (!version->defaultScene || (pinned && pinned != version->defaultScene))
                {
                    // 首次核对若缺少统一的默认项, 记下重选要求. 已核对时, 撤销带回的冲突只阻止本次规划.
                    if (!choice.checkedPins)
                    {
                        choice.scene.reset();
                        choice.checkedPins = true;
                    }
                    return false;
                }
                pinned = version->defaultScene;
            }
            if (!choice.checkedPins && pinned)
            {
                choice.scene = pinned;
                choice.checkedPins = true;
            }
            else if (!choice.checkedPins && !choice.scene)
            {
                // 既无同文件固定版也无参考值时, 暂记首次解析值. 保持 checkedPins 为假, 等待固定版取证.
                choice.scene = current.model->sourceScene;
            }
            return choice.scene == current.model->sourceScene && (!pinned || pinned == choice.scene);
        }

        // 首次加载完成或场景文档变化时, 按活动固定版规划. 旧记录与句柄均相同才可复用原准备.
        void Plan(Scene::Scene &scene)
        {
            auto &current = *pending;
            const auto versions = scene.PinnedModels();
            if (!status.target->scene && !CheckDefault(versions))
            {
                End(ModelChangePhase::Failed,
                    Core::BoundedText("The default source scene changed. Select the intended source scene."));
                return;
            }
            const auto previous = std::ranges::find_if(versions, [&](const auto &version)
                { return Asset::SameModelSource(*version, *current.model); });
            if (previous == versions.end())
            {
                status.comparison.reset();
                observedRevision = scene.Versions().document;
                End(ModelChangePhase::Current, Core::BoundedText("Source loaded. No active instances use it."));
                return;
            }
            Scene::ModelConflict conflict{};
            auto result = scene.Plan(Scene::ReplaceModelGroup{current.model, current.mode}, &conflict);
            current.checkedRevision = scene.Versions().document;
            if (const auto *error = std::get_if<Core::BoundedText>(&result))
            {
                if (conflict == Scene::ModelConflict::None)
                {
                    End(ModelChangePhase::Failed, *error);
                    return;
                }
                if (NextPlan())
                {
                    status.replacement = false;
                    Describe(scene, **previous, conflict, *error);
                    status.phase = ModelChangePhase::Conflict;
                    status.detail = *error;
                }
                return;
            }
            auto plan = std::get<Scene::Change>(std::move(result));
            if (plan.Empty())
            {
                AcceptReselection();
                status.comparison.reset();
                observedRevision = current.checkedRevision;
                End(ModelChangePhase::Current, Core::BoundedText("The effective group already matches the source"));
                return;
            }
            std::vector<Scene::EntityHandle> handles;
            handles.reserve(plan.before.size());
            for (const auto &record : plan.before)
            {
                handles.push_back(*scene.Find(record.id));
            }
            if (current.plan && current.plan->before == plan.before && current.handles == handles)
            {
                // 无关创建可能占用尚未发布的新 ID. 重建不转移旧覆盖, 资源准备不依赖这些新 ID.
                current.plan = std::move(plan);
                return;
            }
            if (current.plan && current.mode == Scene::ModelReplacement::Reinstantiate)
            {
                // 用户只要求准备原范围的重建. 组或附加后代变化时, 先重新判断能否保留覆盖.
                current.mode = Scene::ModelReplacement::Adopt;
                RetirePlan();
                Plan(scene);
                return;
            }
            if (!NextPlan())
            {
                return;
            }
            current.plan = std::move(plan);
            current.handles = std::move(handles);
            status.replacement = current.mode == Scene::ModelReplacement::Reinstantiate;
            if (status.replacement && status.comparison)
            {
                // 准备替换时保留触发重建的原始原因, 损失范围改用完整的删除闭包.
                conflict = status.comparison->conflict;
                Describe(scene, **previous, conflict, status.comparison->reason);
            }
            else
            {
                Describe(scene, **previous, conflict, {});
            }
            status.phase = ModelChangePhase::Preparing;
            status.detail.Assign("Waiting for the candidate's static geometry and material uploads");
        }

        // 保留后统计旧版, 采用后统计新版. 文档变化时重算该版本的实例和覆盖数, 最后一根消失时撤下结果.
        void ObserveGroup(const Scene::Scene &scene)
        {
            observedRevision = scene.Versions().document;
            if (!status.comparison || !status.target)
            {
                return;
            }
            auto &report = *status.comparison;
            const auto &version = status.phase == ModelChangePhase::Applied ? report.next : report.previous;
            report.instances = 0;
            report.overrides = 0;
            scene.VisitEntities([&](Scene::EntityHandle, const Scene::EntityView &entry)
            {
                if (!entry.model)
                {
                    return;
                }
                const auto &model = **entry.model;
                if (model.sourceScene == report.scene && model.sourceVersion == version &&
                    model.SourceName().Matches(status.target->path))
                {
                    report.instances += entry.record.model ? 1 : 0;
                    report.overrides += entry.record.overrides.size();
                }
            });
            if (report.instances == 0)
            {
                status = ModelChangeStatus{.candidate = status.candidate};
            }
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

    std::optional<ModelReview> AssetBrowser::Review(const Scene::Scene &scene) const noexcept
    {
        const auto &pending = m_State->pending;
        if (!pending || pending->document != scene.Id() || !pending->model ||
            pending->checkedRevision != scene.Versions().document || !m_State->status.comparison)
        {
            return {};
        }
        return ModelReview{*pending->model, pending->handles, pending->candidateOnly};
    }
    const std::optional<Core::BoundedText> &AssetBrowser::Issue() const noexcept { return m_State->issue; }

    const Scene::Change *AssetBrowser::ReplacementPlan() const noexcept
    {
        const auto &pending = m_State->pending;
        return pending && pending->mode == Scene::ModelReplacement::Reinstantiate && pending->plan ?
            &*pending->plan : nullptr;
    }

    // 重建全部分配新 ID. 只有在真实删除闭包里的活动相机才会被 EditHistory 切回导航.
    std::optional<Scene::EntityHandle> AssetBrowser::RetiringCamera(const Scene::Scene &scene,
                                                                    const Renderer::View &view) const
    {
        const auto &camera = view.DocumentRequests().cameraEntityId;
        if (camera && ReplacementPlan())
        {
            const auto handle = scene.Find(*camera);
            const auto &handles = m_State->pending->handles;
            if (handle && std::ranges::find(handles, *handle) != handles.end())
            {
                return handle;
            }
        }
        return {};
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
        state.defaults.clear();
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
                // 只有用户的明确决定才留下保留结果. 比较尚未完成时不能断言两端匹配或冲突.
                state.End(ModelChangePhase::Kept, Core::BoundedText(state.status.comparison ?
                    "Old source in this session only. Save and Save As require matching source files." :
                    "Refresh cancelled. Source match unknown. Save and Save As will verify the pinned files."));
                state.ObserveGroup(scene);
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
            if (state.pending->checkedRevision != scene.Versions().document)
            {
                state.Plan(scene);
            }
            if (!state.pending || state.status.candidate != intent.candidate ||
                assets.StatusModel(state.pending->load.asset).request != state.pending->load.request)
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
                    pending.confirmedCamera = intent.retiringCamera;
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
            // 撤销前按登记核对别名与 scene 选项, 列表检查摘要不属于加载身份.
            const bool displayed = state.status.target && Registered(assets, *state.status.target) == id;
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
            else if (!state.pending && displayed)
            {
                state.status = ModelChangeStatus{.candidate = state.status.candidate};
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
        // 刷新前暂存上次发布的编号. 它只初始化新登记代或新文档的参考值, 不改变实际请求选项.
        std::optional<std::uint32_t> publishedDefault;
        if (intent.action == Refresh && target.kind == Asset::CatalogKind::Model && !target.scene && id.IsValid())
        {
            if (const auto published = assets.StatusModel(id).published)
            {
                publishedDefault = published->sourceScene;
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
            const auto load = std::get<Asset::AssetRequest>(submitted);
            if (!target.scene)
            {
                state.ReserveDefault(load.asset);
                auto &choice = state.defaults[load.asset.index];
                if (choice.asset != load.asset || choice.document != scene.Id())
                {
                    choice = {load.asset, scene.Id(), publishedDefault};
                }
            }
            this->Cancel();
            if (!Core::AdvanceGeneration(state.status.candidate))
            {
                state.issue.emplace("Model adoption identity exhausted");
                return;
            }
            state.pending.emplace(PendingModelChange{.document = scene.Id(), .load = load});
            state.status = ModelChangeStatus{.candidate = state.status.candidate, .target = target};
            state.status.document = scene.Id();
            state.status.phase = ModelChangePhase::Loading;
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
            // 文档换代或 Undo/Redo 已换掉显示的固定端点时, 旧结果不再代表当前状态.
            const auto &info = state.status;
            bool expired = info.target && info.document != scene.Id();
            // Current 未保存可复核的两个端点, 场景变化后撤下同版或无实例的结论.
            if (info.phase == ModelChangePhase::Current && state.observedRevision != scene.Versions().document)
            {
                expired = true;
            }
            if (!expired && info.target && info.comparison && state.observedRevision != scene.Versions().document)
            {
                state.ObserveGroup(scene);
            }
            if (expired)
            {
                state.status = ModelChangeStatus{.candidate = state.status.candidate};
            }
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
            state.status.resolvedScene = pending.model->sourceScene;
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
            // 显式编号由请求指定. 默认编号须等 Plan 核对同文件的固定版本后再判断, 不能提前按 CPU 值拒绝.
            const auto selected = state.status.target->scene;
            if (selected && selected != pending.model->sourceScene)
            {
                state.End(ModelChangePhase::Failed,
                    Core::BoundedText("The requested source scene does not match the loaded scene."));
                return;
            }
            // 只有用户明确重选了该文件本次解析的默认项, 才能在核实活动组后更新旧选择.
            // 绑定当前登记代, 等待确认期间卸载或复用槽位不会把许可交给后继登记.
            if (selected && pending.model->defaultScene == pending.model->sourceScene)
            {
                pending.reselectedDefault = assets.FindRegistered(pending.model->source, Asset::ModelImportOptions{});
                state.ReserveDefault(pending.reselectedDefault);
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
            // View 的取景绑定可独立于文档变化. 新回退对象须重新确认, 不撤销仍适用的驻留准备.
            if (pending.confirmedCamera != RetiringCamera(scene, view))
            {
                state.status.phase = ModelChangePhase::Ready;
                state.status.detail.Assign("Camera fallback changed. Review the impact and confirm again.");
                return;
            }
            if (history.HasGesture())
            {
                // 复查只对应这次确认. 手势结束后由用户重新确认并复读, 不暂存本次通过结果.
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
                state.AcceptReselection();
                if (state.status.replacement)
                {
                    state.status.removedOverrides = state.status.comparison->overrides;
                }
                state.End(ModelChangePhase::Applied,
                          Core::BoundedText("The scene now pins the new source version"), true);
                state.ObserveGroup(scene);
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
        // 释放通知只有一个槽位. 上一代尚未交回 Runtime 时不再借出, 以免连续取消覆盖通知.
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
        // 暂时等待仅更新进度. 就绪仍需用户确认和文件复查, 其余拒绝结束本次计划.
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
