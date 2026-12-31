#include "SceneDocuments.hpp"

/// @file
/// @brief 串行场景文件状态机. worker 读写自持值, owner 按操作编号采纳完整结果.

#include <array>
#include <cassert>
#include <exception>
#include <memory>
#include <string>
#include <unordered_set>
#include <utility>

#include <Asset/SourceVerification.hpp>
#include <Core/Jobs.hpp>

#include "Commands/EditHistory.hpp"
#include "SceneDocumentAssets.hpp"
#include "SceneSavepoint.hpp"

namespace Physara::Editor::Detail
{
    /// @brief 初次读取可复用的活动模型快照, 不包含活动 Scene 的借用.
    struct ReadDocument
    {
        std::vector<Asset::ModelVersion> pinned;
    };

    /// @brief 保存捕获的创作值与资源引用, 后续编辑不会改变本载荷.
    struct SaveDocument
    {
        std::vector<Scene::EntityRecord> entities;
        Renderer::ViewDocumentRequests view;
        std::optional<Scene::SceneEnvironment> environment;
        std::optional<Scene::HeightFogMedium> heightFog;
        Core::ResourceWritePolicy policy;
    };

    /// @brief 从主线程移交的已就绪资产集合, worker 独占验证期间的可变状态.
    struct PrepareCandidate
    {
        std::shared_ptr<SceneOpenInputs> inputs;
    };

    using FileWork = std::variant<ReadDocument, SaveDocument, PrepareCandidate>;

    /// @brief 单槽队列的自持输入. stop 负责合作取消, commit 单独裁决是否仍可替换目标.
    struct DocumentJob
    {
        std::uint64_t operation;
        Core::ProjectRoot root;
        Core::ResourcePath path;
        std::stop_source stop;
        std::shared_ptr<Core::ResourceCommit> commit;
        FileWork work;
    };

    /// @brief 已通过领域校验的新 Scene 和同文件的主 View 请求, 等待 owner 整体安装.
    struct CandidateDocument
    {
        std::unique_ptr<Scene::Scene> scene;
        Renderer::ViewDocumentRequests view;
        std::optional<Core::Sha256Digest> sourceHash;
    };

    /// @brief worker 查明缓存过期后交回 owner, 由 AssetManager 失效并重新请求实际源.
    struct RefreshSources
    {
        std::shared_ptr<SceneOpenInputs> inputs;
        std::vector<std::size_t> stale;
    };

    /// @brief 另存冲突只保留一次确认所需的值. 项目由文档会话唯一确定, 切换后原确认退役.
    struct OverwriteOffer
    {
        SceneDocumentVersion version;
        std::filesystem::path target;
        Core::ResourceFileStamp file;
    };
    /// @brief 带实际固定来源的保存冲突, 供 owner 定位资产面板.
    struct SaveSourceConflict
    {
        ModelSource source;
        Core::BoundedText detail;
    };
    using FileResult = std::variant<std::shared_ptr<SceneOpenInputs>, RefreshSources, CandidateDocument,
                                    Core::ResourcePublication, Core::ResourceFileStamp, SaveSourceConflict,
                                    Core::BoundedText>;

    /// @brief 单个文件阶段的回执. 同一打开操作可依次交回读取, 刷新和候选构造结果.
    struct DocumentCompletion
    {
        std::uint64_t operation;
        FileResult result;
    };

    using FileQueue = Core::JobQueue<DocumentJob, DocumentCompletion>;

    /// @brief 优先保留失败原因及内部来源, 用剩余空间附加文件路径或项目根.
    /// @param overflow 可选的原文接收槽. 原因与路径合计超限时尝试写入, 分配失败仍返回原因.
    static Core::BoundedText PathError(const std::filesystem::path &path, std::string_view description,
                                      std::shared_ptr<const std::string> *overflow = nullptr) noexcept
    {
        Core::BoundedText error(description);
        try
        {
            const auto text = path.generic_u8string();
            std::string_view location(reinterpret_cast<const char *>(text.data()), text.size());
            const auto remaining = Core::MaxTextBytes - error.View().size();
            std::string_view prefix = " [";
            if (prefix.size() + location.size() + 1 > remaining)
            {
                // 跟进打开未受理或切项目失败时没有新的文件号, 由保存回执另存放不下的目标.
                if (overflow)
                {
                    *overflow = std::make_shared<const std::string>(location);
                }
                // 目录太长时仍保留完整文件名. 上层文件路径不能挤掉已记录的资产路径.
                if (const auto slash = location.rfind('/'); slash != std::string_view::npos)
                {
                    prefix = " [.../";
                    location.remove_prefix(slash + 1);
                }
            }
            if (prefix.size() + location.size() + 1 <= remaining)
            {
                error.Append(prefix);
                error.Append(location);
                error.Append("]");
            }
        }
        catch (const std::exception &)
        {
            // 路径转码或留存失败时仍保留原诊断.
        }
        return error;
    }

    /// @brief 检查仅按路径保存的引用仍可定位到允许目录内的普通文件.
    static void VerifyReferencedFile(const Core::ProjectRoot &root, const std::filesystem::path &path,
                                     std::wstring_view directory, std::stop_token stop)
    {
        if (stop.stop_requested())
        {
            throw Core::BoundedText("Document save was cancelled");
        }
        const auto parsed = Core::ResourcePath::Parse(path, std::array{directory});
        if (const auto *failure = std::get_if<Core::ResourceFailure>(&parsed))
        {
            throw PathError(path, failure->description.View());
        }
        const auto resolved = std::get<Core::ResourcePath>(parsed).ResolveFile(root);
        if (const auto *failure = std::get_if<Core::ResourceFailure>(&resolved))
        {
            throw PathError(path, failure->description.View());
        }
    }

    /// @brief 模型需要固定版本的内容证明, 外置图和环境只须验证文档记录的路径.
    static FileResult SaveSnapshot(const SaveDocument &save, const DocumentJob &job, std::stop_token stop)
    {
        // 模型按快照固定的记录核对内容, 同一路径可能涉及不同固定版本. 外置图只按所写路径去重.
        std::unordered_set<const Asset::ModelRecord *> checked;
        std::unordered_set<std::filesystem::path> texturePaths;
        for (const auto &entity : save.entities)
        {
            if (entity.model && checked.insert(entity.model.get()).second)
            {
                const auto source = Asset::VerifySource(job.root, *entity.model, stop);
                if (source.result != Asset::SourceMatch::Unchanged)
                {
                    Core::BoundedText error("Cannot save fixed model source: ");
                    error.Append(source.detail.View());
                    throw SaveSourceConflict{{entity.model->source, entity.model->sourceScene}, error};
                }
            }
            for (const auto &primitive : entity.overrides)
            {
                for (const auto &texture : primitive.textures)
                {
                    if (texture && texture->image && texturePaths.insert(texture->image->source).second)
                    {
                        VerifyReferencedFile(job.root, texture->image->source, L"Textures", stop);
                    }
                }
            }
        }
        if (save.environment)
        {
            VerifyReferencedFile(job.root, save.environment->source->source, L"Environments", stop);
        }
        const auto encoded = EncodeSceneDocument(save.entities, save.view, stop, save.environment, save.heightFog);
        const auto bytes = std::as_bytes(std::span(encoded.data(), encoded.size()));
        const auto written = Core::WriteResourceFile(job.root, job.path, bytes, save.policy, *job.commit, stop);
        if (const auto *failure = std::get_if<Core::ResourceFailure>(&written))
        {
            throw failure->description;
        }
        if (const auto *existing = std::get_if<Core::ResourceFileStamp>(&written))
        {
            return *existing;
        }
        return std::get<Core::ResourcePublication>(written);
    }

    /// @brief 唯一 worker 入口. 输入只拥有值及已固定资产, 不借用 owner 或 UI.
    static DocumentCompletion ProcessDocument(const DocumentJob &job, std::stop_token queueStop) noexcept
    {
        std::stop_callback queueCancel(queueStop, [source = job.stop]() mutable { source.request_stop(); });
        const auto stop = job.stop.get_token();
        Core::BoundedText error;
        try
        {
            if (const auto *read = std::get_if<ReadDocument>(&job.work))
            {
                auto file = Core::ReadResourceFile(job.root, job.path, DocumentByteLimit, stop);
                if (const auto *failure = std::get_if<Core::ResourceFailure>(&file))
                {
                    throw failure->description;
                }
                // 摘要与解析共用本次受控读取. 等待依赖及重新核对资产时不再按路径读取场景.
                const auto &input = std::get<Core::ResourceBytes>(file);
                return {job.operation, std::make_shared<SceneOpenInputs>(DecodeSceneDocument(input.bytes, stop),
                                                                         read->pinned, input.fingerprint)};
            }
            if (const auto *verify = std::get_if<PrepareCandidate>(&job.work))
            {
                auto stale = verify->inputs->Verify(job.root, stop);
                if (!stale.empty())
                {
                    return {job.operation, RefreshSources{verify->inputs, std::move(stale)}};
                }
                return {job.operation, CandidateDocument{verify->inputs->Build(stop), verify->inputs->TakeView(),
                                                         verify->inputs->SourceHash()}};
            }
            return {job.operation, SaveSnapshot(std::get<SaveDocument>(job.work), job, stop)};
        }
        catch (SaveSourceConflict &conflict)
        {
            return {job.operation, std::move(conflict)};
        }
        catch (const Core::BoundedText &failure)
        {
            error = failure;
        }
        catch (const std::exception &failure)
        {
            error.Assign(failure.what());
        }
        catch (...)
        {
            error.Assign("Unexpected scene file failure");
        }
        return {job.operation, PathError(job.path.Relative(), error.View())};
    }

    /// @brief 一次保存成功后请求退出应用. 文档替换则使用自己的文件请求.
    struct CloseWindowAfterSave {};

    /// @brief 只在编辑线程持有的后续动作. 保存失败时随原操作释放, 无独立发布机会.
    struct ProjectTransfer
    {
        Core::ProjectRoot target;
        SceneDocumentVersion confirmed;
        bool afterSave;
    };

    /// @brief owner 当前唯一操作的身份和捕获版本. 等资产时拥有 open, 排入 worker 后移交它.
    struct ActiveFileOperation
    {
        std::uint64_t id;
        SceneFilePhase phase;
        SceneDocumentVersion captured;
        Core::ResourcePath target;
        std::filesystem::path nextPath; ///< 成功后发布所需的自持路径, 提交阶段不再分配.
        std::stop_source stop;
        std::shared_ptr<Core::ResourceCommit> commit;
        std::shared_ptr<SceneOpenInputs> open;
        // 保存后至多跟进一种动作. 替换文档与切项目分别复验, 只有关闭窗口能让 Advance 批准退出.
        std::variant<std::monostate, SceneFileRequest, CloseWindowAfterSave, ProjectTransfer> afterSave;
        std::unique_ptr<SceneSavepoint> snapshot; ///< 保存成功才能移交, 文件作业不借用此记录.
        bool changesBaseline{}; ///< 回执到达前若又回到原基线, 不能直接退出.
    };

    /// @brief 活动文档, 保存基线和串行操作的唯一 owner, 与 worker 的结果存储分离.
    struct SceneDocuments::State
    {
        State(Core::ProjectRoot projectRoot, std::unique_ptr<Scene::Scene> initial, const Renderer::View &main)
            : root(std::move(projectRoot)), scene(std::move(initial)), view(main.Id())
        {
            saved = Current(main);
            baseline = std::make_unique<SceneSavepoint>(*scene, main.DocumentRequests());
        }

        /// @brief 主 View 跨文档复用. Scene 身份区分不同文档, 两个版本分别覆盖各自的持久化内容.
        [[nodiscard]] SceneDocumentVersion Current(const Renderer::View &main) const noexcept
        {
            return {scene->Id(), scene->Versions().document, main.DocumentRevision()};
        }

        Core::ProjectRoot root;
        std::unique_ptr<Scene::Scene> scene;
        Renderer::ViewId view;
        SceneDocumentVersion saved; ///< 当前基线对应的捕获版本. 保存后继续须匹配两个 owner 的版本.
        std::unique_ptr<SceneSavepoint> baseline; ///< 当前文档的比较依据. 在途快照由 active 独立持有.
        std::optional<std::filesystem::path> path;
        std::optional<Core::Sha256Digest> openedSourceHash;
        std::optional<Core::BoundedText> failure;
        std::optional<ModelSource> modelConflict;
        std::optional<ActiveFileOperation> active;
        std::optional<OverwriteOffer> offer;
        bool catalogUpdate{};
        // 不经保存的决定直接放入此槽. 需保存时, 仅匹配的成功回执能把后续动作移到这里.
        std::optional<ProjectTransfer> project;
        RecentProjects recents;
        SceneFileActivity activity;
        std::unique_ptr<FileQueue> queue;
        std::uint64_t serial{};
        bool stopped{};

        /// @brief 按需启动单 worker, 将下一阶段值排入已空出的槽; 拒绝时没有新工作被接受.
        void Submit(const ActiveFileOperation &operation, FileWork work)
        {
            if (!queue)
            {
                queue = std::make_unique<FileQueue>(1, 1, ProcessDocument);
            }
            auto job = std::make_unique<DocumentJob>(DocumentJob{operation.id, root, operation.target, operation.stop,
                                                                 operation.commit, std::move(work)});
            if (std::holds_alternative<Core::JobRejection>(queue->TrySubmit(std::move(job))))
            {
                throw Core::BoundedText("Scene file job could not be admitted");
            }
        }

        /// @brief 对已校验的 Scene 候选完成 View 请求及版号预检, 然后一起切换文档和保存基线.
        /// @note 打开场景和更换项目还须成功退出原阴影诊断. 两项检查通过后才发布新文档, 外层会话随后清理旧选择.
        void Install(CandidateDocument candidate, std::optional<std::filesystem::path> next,
                     Renderer::View &main, EditHistory &history, bool changeProject = false)
        {
            // 内容记录和 View 都可能准备失败. 先完成分配, 发布时只接管这一份候选的内容.
            auto initial = std::make_unique<SceneSavepoint>(*candidate.scene, candidate.view);
            auto result = main.PrepareDocumentUpdate(view, std::move(candidate.view));
            if (const auto *error = std::get_if<Core::BoundedText>(&result))
            {
                throw *error;
            }
            // 只有成功 Open 携带路径. 在文档预检之后切换会话预览, 此后发布步骤均不再失败.
            // New / Close 保留原行为. 固定采样已在发出 Open 前选好同一模式.
            if (next || changeProject)
            {
                if (auto error = main.RequestPhysicalLighting(view))
                {
                    throw *error;
                }
                // 新项目从空场景的启动预览开始, 不继承旧文档的受光模式或阴影诊断.
                if (changeProject)
                {
                    main.RequestPreview(Renderer::PreviewMode::BaseColor);
                }
            }
            main.PublishDocumentUpdate(std::get<Renderer::ViewDocumentUpdate>(std::move(result)));
            scene = std::move(candidate.scene);
            // 新文档即使与旧文档请求相同, 有效路径也要等新 Scene 的首个受光提交确认.
            main.ObserveScene(scene->Id());
            path = std::move(next);
            openedSourceHash = candidate.sourceHash;
            saved = Current(main);
            baseline = std::move(initial);
            offer.reset();
            history.Clear();
        }

        /// @brief 释放当前操作并登记结果, 不改写活动 Scene, 当前路径或保存基线.
        void Finish(const Core::BoundedText *error = nullptr) noexcept
        {
            failure = error ? std::optional(*error) : std::nullopt;
            modelConflict.reset();
            if (active && active->phase == SceneFilePhase::Cancelling)
            {
                activity.cancelled = true;
            }
            active.reset();
        }
    };

    SceneDocuments::SceneDocuments(Core::ProjectRoot root, std::unique_ptr<Scene::Scene> scene,
                                   const Renderer::View &view)
        : m_State(std::make_unique<State>(std::move(root), std::move(scene), view))
    {
    }

    SceneDocuments::~SceneDocuments()
    {
        Shutdown();
    }

    Scene::Scene &SceneDocuments::Active() noexcept { return *m_State->scene; }
    Renderer::ViewId SceneDocuments::MainView() const noexcept { return m_State->view; }
    bool SceneDocuments::IsStopped() const noexcept { return m_State->stopped; }
    std::uint64_t SceneDocuments::Operation() const noexcept { return m_State->active ? m_State->active->id : 0; }

    bool SceneDocuments::Frozen() const noexcept
    {
        if (IsStopped())
        {
            return true;
        }
        if (const auto &active = m_State->active)
        {
            return active->phase == SceneFilePhase::Reading || active->phase == SceneFilePhase::LoadingAssets ||
                active->phase == SceneFilePhase::Validating;
        }
        return false;
    }

    SceneDocumentStatus SceneDocuments::Status(const Renderer::View &view) const
    {
        const auto &state = *m_State;
        const auto current = state.Current(view);
        const bool modified = state.baseline->Modified(*state.scene, view.DocumentRequests());
        // 先于当轮文件结果到达的关闭意图也要看到风险. 获准取消的写入已经失去发布资格.
        const bool pending = !modified && state.active && state.active->phase == SceneFilePhase::Saving &&
                             state.active->changesBaseline;
        return {current, state.path, state.active ? state.active->phase : SceneFilePhase::Idle,
                Operation(), modified, state.failure, state.modelConflict,
                state.openedSourceHash, state.activity, pending};
    }

    std::optional<Core::BoundedText> SceneDocuments::Begin(const SceneFileRequest &request, Renderer::View &view,
                                                          EditHistory &history)
    {
        auto &state = *m_State;
        if (state.stopped || request.scene != state.scene->Id() || view.Id() != state.view)
        {
            return Core::BoundedText("File operation belongs to an expired document or View");
        }
        if (state.active || state.project)
        {
            return Core::BoundedText("Another scene file operation is active");
        }
        try
        {
            // 只接受用户确认的那组版本. 即使当前又处于已保存状态, 过期的放弃授权也不能复用.
            const auto current = state.Current(view);
            // 通过会话和空槽检查后先取走冲突记录. 这里核对操作号和版本, 路径要等规范化后再比.
            const auto offer = std::exchange(state.offer, std::nullopt);
            if (request.overwrite && (request.action != SceneFileAction::SaveAs || !offer ||
                request.overwrite != state.activity.id || offer->version != current))
            {
                return Core::BoundedText("The overwrite decision has expired. Review the target again");
            }
            if (ReplacesScene(request.action) && (request.discard ? request.discard != current :
                state.baseline->Modified(*state.scene, view.DocumentRequests())))
            {
                return Core::BoundedText("Resolve unsaved changes before replacing this scene");
            }
            // 手势可能从未保存的首值拖到保存点. 打开会取消预览, 直接替换也会丢失首值.
            if (ReplacesScene(request.action) && !request.discard && history.HasChangedPreview())
            {
                return Core::BoundedText("Finish the active edit before replacing this scene");
            }
            if (request.action == SceneFileAction::New || request.action == SceneFileAction::Close)
            {
                auto created = Scene::Scene::Create();
                if (const auto *error = std::get_if<Core::BoundedText>(&created))
                {
                    return *error;
                }
                state.Install({std::get<std::unique_ptr<Scene::Scene>>(std::move(created)), {}, std::nullopt},
                              std::nullopt, view, history);
                state.activity = {};
                state.Finish();
                return std::nullopt;
            }
            if (request.action == SceneFileAction::Save && !state.path)
            {
                return Core::BoundedText("Select a scene path with Save As");
            }
            // 启动时已校验的路径从只读请求复制一份, 供后续作业独立持有. UI 输入和现用保存名在此解析.
            const auto resolve = [&]() -> std::variant<SceneDocumentPath, Core::ResourceFailure>
            {
                if (request.action == SceneFileAction::Save)
                {
                    return SceneDocumentPath::Parse(*state.path);
                }
                if (const auto *validated = std::get_if<SceneDocumentPath>(&request.path))
                {
                    return *validated;
                }
                return SceneDocumentPath::Parse(std::get<std::filesystem::path>(request.path));
            };
            auto target = resolve();
            if (auto *error = std::get_if<Core::ResourceFailure>(&target))
            {
                return error->description;
            }
            if (!Core::AdvanceGeneration(state.serial))
            {
                return Core::BoundedText("Scene file operation identity exhausted");
            }
            auto path = std::get<SceneDocumentPath>(std::move(target)).TakeResource();
            const bool opening = request.action == SceneFileAction::Open;
            if (opening)
            {
                // 版本授权已匹配. 进入冻结前结束旧文档的字段预览, 保留已提交的历史.
                if (const auto error = history.CancelGesture(state.scene.get(), &view))
                {
                    return error;
                }
            }
            ActiveFileOperation started{state.serial, opening ? SceneFilePhase::Reading : SceneFilePhase::Saving,
                state.Current(view), path, path.Relative(), std::stop_source{},
                std::make_shared<Core::ResourceCommit>(), {}, {}, {}};
            // 转换路径可能抛出异常. 先取展示用的字节, 避免作业入队后因生成回执失败而失去槽记录.
            const auto targetText = started.nextPath.generic_u8string();
            const std::string_view bytes(reinterpret_cast<const char *>(targetText.data()), targetText.size());
            SceneFileActivity activity{state.serial, request.action, Core::BoundedText(bytes)};
            if (activity.target.WasTruncated())
            {
                activity.longTarget = std::make_shared<const std::string>(bytes);
            }
            if (opening)
            {
                state.Submit(started, ReadDocument{state.scene->PinnedModels()});
            }
            else
            {
                Core::ResourceWritePolicy policy = request.action == SceneFileAction::Save ?
                    Core::ResourceWriteMode::Update : Core::ResourceWriteMode::Create;
                if (request.overwrite)
                {
                    // 同名文件的观察值只随这次快照交给 worker, 写入时还要复查实际目标.
                    if (offer->target != started.nextPath)
                    {
                        return Core::BoundedText("The overwrite target changed. Confirm the new target separately");
                    }
                    policy = offer->file;
                }
                // 先从同一载荷准备待确认的保存点. 入队后不再为保存点分配, 不在回执时读取更新后的值.
                SaveDocument save{state.scene->Snapshot(), view.DocumentRequests(),
                                  state.scene->Environment(), state.scene->HeightFog(), policy};
                started.snapshot = std::make_unique<SceneSavepoint>(save.entities, save.view, save.environment,
                                                                    save.heightFog, started.captured.document);
                // 当前线程尚未让出编辑权, 活动实体仍与快照一致. 单文件槽保证结算前没有其它保存推进基线.
                started.changesBaseline = state.baseline->Modified(*state.scene, save.view);
                state.Submit(started, std::move(save));
            }
            state.active.emplace(std::move(started));
            state.activity = std::move(activity);
            state.failure.reset();
            state.modelConflict.reset();
            return std::nullopt;
        }
        catch (const Core::BoundedText &error)
        {
            return error;
        }
        catch (const std::exception &error)
        {
            return Core::BoundedText(error.what());
        }
    }

    // 继续意图随已接受的保存任务持有, 取消和失败会和任务一起释放.
    std::optional<Core::BoundedText> SceneDocuments::SaveBeforeReplacing(SceneFileRequest replacement,
        const std::filesystem::path &saveAs, Renderer::View &view, EditHistory &history, std::uint64_t overwrite)
    {
        auto &state = *m_State;
        if (!ReplacesScene(replacement.action))
        {
            return Core::BoundedText("Save continuation requires New, Open or Close Scene");
        }
        const auto action = state.path ? SceneFileAction::Save : SceneFileAction::SaveAs;
        if (const auto error = Begin({action, replacement.scene, saveAs, {}, overwrite}, view, history))
        {
            return error;
        }
        state.active->afterSave = std::move(replacement);
        return std::nullopt;
    }

    // Begin 失败时可能已有其它操作占槽. 只给本次成功捕获的快照附加退出动作.
    std::optional<Core::BoundedText> SceneDocuments::SaveBeforeWindowClose(const std::filesystem::path &saveAs,
        Renderer::View &view, EditHistory &history, std::uint64_t overwrite)
    {
        auto &state = *m_State;
        const auto action = state.path ? SceneFileAction::Save : SceneFileAction::SaveAs;
        if (const auto error = Begin({action, state.scene->Id(), saveAs, {}, overwrite}, view, history))
        {
            return error;
        }
        state.active->afterSave = CloseWindowAfterSave{};
        return std::nullopt;
    }

    RecentProjects &SceneDocuments::Recents() noexcept { return m_State->recents; }
    const Core::ProjectRoot &SceneDocuments::Root() const noexcept { return m_State->root; }

    // 目标与确认版本一同进入串行流程. 未命名文档的草稿只供原项目另存, 不交给目标项目.
    std::optional<Core::BoundedText> SceneDocuments::RequestProject(Core::ProjectRoot target,
        SceneDocumentVersion confirmed, const std::optional<std::filesystem::path> &saveAs,
        Renderer::View &view, EditHistory &history, std::uint64_t overwrite)
    {
        auto &state = *m_State;
        if (state.stopped || state.active || state.project || history.HasGesture() ||
            view.Id() != state.view || confirmed != state.Current(view))
        {
            return Core::BoundedText("Project switch is busy or the document changed. Choose the project again.");
        }
        if (target == state.root)
        {
            return std::nullopt;
        }
        ProjectTransfer transfer{std::move(target), confirmed, saveAs.has_value()};
        if (!saveAs)
        {
            state.project.emplace(std::move(transfer));
            return std::nullopt;
        }
        const auto action = state.path ? SceneFileAction::Save : SceneFileAction::SaveAs;
        if (const auto error = Begin({action, confirmed.scene, *saveAs, {}, overwrite}, view, history))
        {
            return error;
        }
        state.active->afterSave = std::move(transfer);
        return std::nullopt;
    }

    // 关闭窗口可能早于或晚于保存回执. 清除两处可能持有的切换决定, 保留文件作业的独立裁决.
    void SceneDocuments::CancelProject() noexcept
    {
        m_State->project.reset();
        auto &active = m_State->active;
        if (active && std::holds_alternative<ProjectTransfer>(active->afterSave))
        {
            active->afterSave = std::monostate{};
        }
    }

    std::unique_ptr<Asset::AssetManager> SceneDocuments::CommitProject(Renderer::View &view, EditHistory &history)
    {
        auto &state = *m_State;
        if (!state.project)
        {
            return {};
        }
        // 先取走唯一决定. 版本变化或准备失败都要求用户重新选择, 后续空闲轮次不会自动重试.
        auto transfer = std::move(*state.project);
        state.project.reset();
        Core::BoundedText message("Project switch failed. ");
        try
        {
            if (state.stopped || state.active || view.Id() != state.view || state.Current(view) != transfer.confirmed ||
                history.HasGesture())
            {
                throw Core::BoundedText("Document changed. Confirm the project switch again.");
            }
            auto created = Scene::Scene::Create();
            if (const auto *failure = std::get_if<Core::BoundedText>(&created))
            {
                throw *failure;
            }
            auto service = Asset::AssetManager::Create(transfer.target);
            if (const auto *failure = std::get_if<Asset::AssetFailure>(&service))
            {
                throw failure->description;
            }
            // 弹窗等待或原根保存期间, 目标路径可能已经换成同名目录.
            auto checked = Core::ProjectRoot::Open(transfer.target.Path(), false);
            if (const auto *failure = std::get_if<Core::ResourceFailure>(&checked))
            {
                throw failure->description;
            }
            if (std::get<Core::ProjectRoot>(checked) != transfer.target)
            {
                throw Core::BoundedText("The selected project directory changed");
            }
            // Install 完成最后一次可失败的主 View 预检. 随后只移动已拥有的状态.
            state.Install({std::get<std::unique_ptr<Scene::Scene>>(std::move(created)), {}, std::nullopt},
                          std::nullopt, view, history, true);
            state.root = std::move(transfer.target);
            state.catalogUpdate = false;
            state.activity = {};
            state.Finish();
            // 新根和空文档已就绪. 此时只登记项目, 等实际打开或保存后再登记场景.
            state.recents.Remember(state.root);
            return std::get<std::unique_ptr<Asset::AssetManager>>(std::move(service));
        }
        catch (const Core::BoundedText &failure)
        {
            message.Append(failure.View());
        }
        catch (const std::exception &failure)
        {
            message.Append(failure.what());
        }
        if (transfer.afterSave)
        {
            state.activity.continuationDeclined = true;
        }
        else
        {
            // 本次失败属于项目选择, 不能把上一次成功的打开或保存标成失败.
            state.activity = {};
        }
        // 先计入完整前缀与拒因, 再判断能否容下项目根. 跟进目标不能覆盖原保存文件的完整路径.
        state.failure = PathError(transfer.target.Path(), message.View(),
                                  transfer.afterSave ? &state.activity.declinedProject : nullptr);
        return {};
    }

    bool SceneDocuments::SavingBeforeWindowClose() const noexcept
    {
        const auto &active = m_State->active;
        return active && std::holds_alternative<CloseWindowAfterSave>(active->afterSave);
    }

    std::optional<Core::BoundedText> SceneDocuments::Cancel(std::uint64_t operation) noexcept
    {
        auto &state = *m_State;
        if (!state.active || state.active->id != operation || state.stopped)
        {
            return Core::BoundedText("Scene file operation is no longer active");
        }
        auto &active = *state.active;
        // stop 只能请求 worker 结束, 文件是否还可撤回取决于写入者与 Cancel 对提交资格的竞争.
        if (!active.commit->Cancel())
        {
            return Core::BoundedText("File replacement is already committing");
        }
        active.stop.request_stop();
        // 等资产阶段没有文件作业, 已共享的 Asset 作业由其自己的请求继续.
        if (active.phase == SceneFilePhase::LoadingAssets)
        {
            // 此处直接释放文件槽, 不经过有 worker 在途时的 Cancelling 阶段.
            state.activity.cancelled = true;
            state.Finish();
        }
        else
        {
            active.phase = SceneFilePhase::Cancelling;
        }
        return std::nullopt;
    }

    // 保存已落盘. 跟进动作仍须重新准入, 被拒时不借用保存号或把保存路径当作打开目标.
    static Core::BoundedText ContinuationError(SceneFileActivity &save, const SceneFileRequest *request,
                                              std::string_view reason) noexcept
    {
        save.continuationDeclined = true;
        const auto action = !request ? "Window close" : request->action == SceneFileAction::New ? "New" :
            request->action == SceneFileAction::Close ? "Close Scene" : "Open";
        Core::BoundedText error(action);
        error.Append(" not started: ");
        error.Append(reason);
        if (request && request->action == SceneFileAction::Open)
        {
            const auto *path = std::get_if<std::filesystem::path>(&request->path);
            return PathError(path ? *path : std::get<SceneDocumentPath>(request->path).Relative(),
                             error.View(), &save.declinedOpen);
        }
        return error;
    }

    bool SceneDocuments::TakeCatalogUpdate() noexcept
    {
        return std::exchange(m_State->catalogUpdate, false);
    }

    void SceneDocuments::DismissOverwrite(std::uint64_t operation) noexcept
    {
        auto &state = *m_State;
        if (state.offer && state.activity.id == operation)
        {
            state.offer.reset();
            state.activity.needsOverwrite = false;
            state.activity.cancelled = true;
            state.failure.reset();
        }
    }

    bool SceneDocuments::Advance(Asset::AssetManager &assets, Renderer::View &view, EditHistory &history)
    {
        auto &state = *m_State;
        if (state.stopped || !state.active || view.Id() != state.view)
        {
            return false;
        }
        try
        {
            auto &active = *state.active;
            if (auto completed = state.queue->TakeCompleted())
            {
                // 先退还队列槽, 再核对业务身份. 取消结果只被回收, 不进入 Scene/View 安装分支.
                if (completed->operation != active.id || active.captured.scene != state.scene->Id())
                {
                    return false;
                }
                if (active.phase == SceneFilePhase::Cancelling)
                {
                    const Core::BoundedText notice("Save cancelled. Retry the original scene action.");
                    state.Finish(std::holds_alternative<std::monostate>(active.afterSave) ? nullptr : &notice);
                    return false;
                }
                auto &result = completed->result;
                if (const auto *existing = std::get_if<Core::ResourceFileStamp>(&result))
                {
                    // 同名只结束本次尝试. Finish 释放文件槽和跟进动作, 留下与原捕获版本配对的文件信息.
                    state.offer.emplace(OverwriteOffer{active.captured, std::move(active.nextPath), *existing});
                    state.activity.needsOverwrite = true;
                    const Core::BoundedText message("The file already exists. Confirm overwrite or choose another name");
                    state.Finish(&message);
                    return false;
                }
                // 仅匹配活动文件操作的回执可更新错误和恢复入口. 失败保留原保存状态及路径.
                if (auto *conflict = std::get_if<SaveSourceConflict>(&result))
                {
                    state.Finish(&conflict->detail);
                    state.modelConflict.emplace(std::move(conflict->source));
                    return false;
                }
                if (const auto *error = std::get_if<Core::BoundedText>(&result))
                {
                    state.Finish(error);
                    return false;
                }
                if (auto *input = std::get_if<std::shared_ptr<SceneOpenInputs>>(&result))
                {
                    active.open = std::move(*input);
                    active.phase = SceneFilePhase::LoadingAssets;
                }
                else if (auto *refresh = std::get_if<RefreshSources>(&result))
                {
                    refresh->inputs->Refresh(assets, refresh->stale);
                    active.open = std::move(refresh->inputs);
                    active.phase = SceneFilePhase::LoadingAssets;
                }
                else if (auto *opened = std::get_if<CandidateDocument>(&result))
                {
                    state.Install(std::move(*opened), std::move(active.nextPath), view, history);
                    state.recents.Remember(state.root, state.path);
                    state.Finish();
                    return false;
                }
                else
                {
                    // 跟进可能立即安装新文档或发起 Open. 单独保留一次目录更新需求, 不靠最近操作号推断.
                    const auto published = std::get<Core::ResourcePublication>(result);
                    state.catalogUpdate |= state.activity.action == SceneFileAction::SaveAs ||
                        published == Core::ResourcePublication::Created;
                    // 整体更换保存点及其比较缓存. 即使当前版本没变, 相对新保存点的结果也可能反转.
                    state.saved = active.captured;
                    state.baseline = std::move(active.snapshot);
                    state.path = std::move(active.nextPath);
                    // 先把成功的保存记到原项目. 后续切换是否获准不影响此次保存的归属.
                    state.recents.Remember(state.root, state.path);
                    // 保存使用重新编码的快照. 成功替换后, 原 Open 的字节不能再代表新路径上的文件.
                    state.openedSourceHash.reset();
                    // Finish 会销毁 active. 先取走跟进动作, 再释放串行槽供可能的下一次 Begin 使用.
                    auto afterSave = std::move(active.afterSave);
                    state.Finish();
                    if (std::holds_alternative<std::monostate>(afterSave))
                    {
                        return false;
                    }
                    // 磁盘和另存路径已经生效. 跟进被拒也保留这次保存, 星号取决于当前内容与新基线的差异.
                    // 切换还需核对原确认版本和目标目录. 下一步由 CommitProject 处理, 此处不批准退出.
                    if (auto *project = std::get_if<ProjectTransfer>(&afterSave))
                    {
                        state.project.emplace(std::move(*project));
                        return false;
                    }
                    const auto *replacement = std::get_if<SceneFileRequest>(&afterSave);
                    // 即使用户又撤销回捕获内容, 旧的跟进授权也已随中途的版本变化失效.
                    if (state.Current(view) != state.saved)
                    {
                        state.failure = ContinuationError(state.activity, replacement,
                                                          "Scene changed during save. Confirm again.");
                        return false;
                    }
                    if (replacement)
                    {
                        if (const auto error = Begin(*replacement, view, history))
                        {
                            state.failure = ContinuationError(state.activity, replacement, error->View());
                        }
                        else if (replacement->action == SceneFileAction::Open)
                        {
                            state.activity.followsSave = true;
                        }
                        return false;
                    }
                    return true;
                }
            }
            if (active.open && active.open->Advance(assets))
            {
                state.Submit(active, PrepareCandidate{std::move(active.open)});
                active.phase = SceneFilePhase::Validating;
            }
        }
        catch (const Core::BoundedText &failure)
        {
            const auto error = state.active ? PathError(state.active->target.Relative(), failure.View()) : failure;
            state.Finish(&error);
        }
        catch (const std::exception &failure)
        {
            const auto error = state.active ? PathError(state.active->target.Relative(), failure.what()) :
                                              Core::BoundedText(failure.what());
            state.Finish(&error);
        }
        return false;
    }

    void SceneDocuments::Stop() noexcept
    {
        auto &state = *m_State;
        // 先封住 Begin 和 Advance. 只在赢得提交竞争时请求取消, 由 Shutdown 等待并释放仍占槽的操作.
        if (!std::exchange(state.stopped, true) && state.active && state.active->commit->Cancel())
        {
            state.active->stop.request_stop();
        }
    }

    void SceneDocuments::Shutdown() noexcept
    {
        Stop();
        auto &state = *m_State;
        if (state.queue)
        {
            // 已取得提交资格的写入不再观察取消, join 等待实际替换或失败结束.
            state.queue->Shutdown();
        }
        state.active.reset();
    }
}
