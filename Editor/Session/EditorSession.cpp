#include "EditorSession.hpp"

#include <algorithm>
#include <cassert>
#include <charconv>
#include <cmath>
#include <exception>
#include <string_view>
#include <utility>

#include <imgui.h>
#include <imgui_internal.h>

#include <DeviceHost.hpp>
#include <Renderer/Prepare/ViewPreparation.hpp>
#include <EditorOverlay/Data.hpp>

#include "ActionRouter.hpp"
#include "AssetBrowser.hpp"
#include "Commands/HierarchyEdit.hpp"
#include "ImGui/AssetThumbnails.hpp"
#include "ImGui/GlfwPlatform.hpp"
#include "ImGui/UiRenderer.hpp"
#include "Panels/Workspace.hpp"
#include "SceneDocuments.hpp"
#include "SceneImport.hpp"
#include "Viewport/ViewportGizmo.hpp"
#include "Viewport/ViewportNavigation.hpp"

/// @file
/// @brief 将宿主发布推进为一次 Editor 轮次. 先处理输入失效边沿, 再封存布局和 DrawData.
/// 编辑历史在封存后应用字段意图, 视口像素请求采用同批度量与此时的 View 请求.
/// 物理参数与相机引用共用主 View 事务, 由该入口核对文档冻结, 目标身份和历史资格.
/// 文档协调器另由 CPU 输入边界推进, 与本轮 UI 准备及 GPU 合成的成功与否分离.

namespace Physara::Editor
{
    /// @brief 聚合本会话的布局, 编辑与纹理身份, 以及一轮内有效的 UI 借用.
    struct EditorSession::State
    {
        /// @brief 本次正常合成期望的布局与场景来源, 从 Advance 后的准备值按值封存.
        struct PreparedViewport
        {
            Renderer::ViewLayouts layouts;
            Scene::SceneId scene;
            std::uint64_t contentRevision;
            std::uint64_t sceneCameraRevision; ///< 与所属 Scene 一起匹配; View 的相机请求由文档代覆盖.
            std::uint64_t documentRevision;
            std::uint64_t shadowRequestRevision;
            Renderer::PreviewMode preview;

            /// @pre prepared 已成功准备相机及所属场景.
            explicit PreparedViewport(const Renderer::PreparedView &prepared) noexcept
                : layouts(prepared.layouts), scene(prepared.scene.scene), contentRevision(prepared.scene.contentRevision),
                  sceneCameraRevision(prepared.camera->sceneCameraRevision), documentRevision(prepared.documentRevision),
                  shadowRequestRevision(prepared.shadowStatistics.requestRevision), preview(prepared.preview)
            {
            }

            bool operator==(const PreparedViewport &) const noexcept = default;

            /// @brief 测试图核对渲染布局, 场景色还核对两套布局及生产来源. 调用方核对 View 身份和比例请求代.
            /// 选中灯无可用阴影组时也可使用本轮普通场景色, 其阴影请求代仍须与当前准备值相同.
            [[nodiscard]] bool Matches(const Renderer::ViewOutput &output) const noexcept
            {
                const auto &rendered = output.scene;
                if (!rendered)
                {
                    return output.layout == layouts.render;
                }
                return output.layout == layouts.display && rendered->renderLayout == layouts.render &&
                       rendered->scene == scene && rendered->contentRevision == contentRevision &&
                       rendered->camera.sceneCameraRevision == sceneCameraRevision &&
                       rendered->documentRevision == documentRevision && rendered->mode == preview &&
                       rendered->shadowRequestRevision == shadowRequestRevision;
            }
        };

        /// @brief 正常图已采样并确认的坐标依据. 两种视口颜色都带当时的 Scene 和相机版本.
        struct AcceptedImage
        {
            Renderer::ViewId view;
            Scene::SceneId scene;
            std::uint64_t contentRevision;
            std::uint64_t sceneCameraRevision;
            std::uint64_t viewCameraRevision;
            std::uint64_t requestRevision;
            std::uint64_t metricsRevision;
            std::uint64_t shadowRequestRevision;
            Renderer::OpaquePath requestedPath;
            Renderer::PreviewMode preview;
            Renderer::AntiAliasing requestedAa; ///< 命中匹配当时的请求, 不是诊断场景固定采用的 None.
            Detail::ViewportRegion region;
            Renderer::ViewImageLayout layout;
            // 从已交换的常态列表复制目标, 工具和世界位姿. 仅绘制拖动反馈时为空.
            std::optional<Detail::GizmoTarget> gizmoTarget;
        };

        /// @brief 只从接受的正常场景色建立. 图标列表从同一次实际叠加采样转移.
        struct PickImage
        {
            std::uint64_t generation, ticket, shaderGeneration;
            Renderer::OpaquePath path;
            Renderer::ViewLayouts layouts;
            Renderer::CameraSnapshot camera;
            bool overlayPresented;
            std::vector<Renderer::PickIcon> icons;
        };

        // 平台适配最后析构, renderer 先结束借用并解除纹理关联, 再销毁 UI context.
        Detail::GlfwPlatform platform;
        std::unique_ptr<Detail::UiRenderer> renderer;
        Detail::Workspace workspace;
        Detail::Viewport viewport;
        UiTextureId surfacePreviewToken;
        Detail::ViewportNavigation navigation;
        Detail::FlyKeyClaims flyKeys;
        Detail::ViewportGizmo gizmo;
        // 编辑状态在平台适配接入成功后建立, 结束会话时释放事务与历史.
        std::optional<Detail::EditHistory> edits;
        std::optional<Core::BoundedText> editError;
        std::optional<Core::BoundedText> fileError;
        std::optional<Core::BoundedText> importError;
        std::optional<Core::BoundedText> overlayReason;
        std::optional<Core::BoundedText> gizmoError;
        GizmoPresentation acceptedGizmo = GizmoPresentation::Absent;
        Platform::GraphicsBackend backend = Platform::GraphicsBackend::OpenGL;
        FrameDisplay display;
        std::optional<FrameDiagnostic> frameDiagnostic;
        std::optional<OffscreenDiagnostic> offscreenDiagnostic;
        std::uint64_t diagnosticRecord{}; ///< 只在替换故障记录时递增, 与 GPU 提交和交换无关.
        // 逻辑布局与 DrawData 同轮封存. 像素请求在编辑应用后生成, 供准备时核对输出.
        Detail::ViewportLayout viewportLayout;
        Detail::ViewportImage displayStatus; ///< 封存面板位置, 文字由每次图尝试按其采样选择生成.
        Detail::ViewportImage surfacePreviewImage;
        std::optional<Detail::ViewportRegion> viewportRegion;
        std::optional<Renderer::ViewportRequest> viewportRequest;
        std::optional<PreparedViewport> preparedViewport; ///< 候选专用, 仅供本轮 UI 准备校验.
        std::optional<AcceptedImage> acceptedImage;
        std::optional<PickImage> pickImage;
        std::optional<Renderer::PickRequest> pick;
        std::optional<Core::BoundedText> pickError;
        std::uint64_t pickMappingGeneration{}, selectionIntent{};
        // 仅当 pick 存在时才有意义. BeginPick 为新请求重置它, 旧复制仍由读回槽跟踪.
        bool pickSubmitted = false;
        std::uint64_t readbackId{}; ///< 取样和拾取共用唯一编号, 选择顺序独立.
        std::optional<Detail::PlacementProbe> placement;
        std::optional<Renderer::ViewImageLayout> imageInput; ///< 本轮匹配后的命中映射, 不代表图候选已被接受.
        std::uint64_t metricsRevision{};
        std::optional<Scene::EntityHandle> selection;
        std::optional<Scene::EntityHandle> panelSelection; ///< 本次布局读取的实体, 不随封存后的编辑或读回改变.
        bool showOverlays = true;
        std::unique_ptr<Detail::SceneDocuments> documents;
        Detail::SceneImport modelImport;
        Detail::PhysicalEdits physicalEdits;
        Detail::AssetBrowser assetBrowser;
        Detail::AssetThumbnails thumbnails;
        const ImDrawData *drawData = nullptr; ///< 借用本轮封存数据, 随下一次 Advance 失效.
        bool firstDecision{}; ///< 只随同轮 drawData 使用, 在实际窗口交换后划分新目标的原生输入.
        Detail::DecisionProgress decision;
        bool decisionQueryFailed{};
        Platform::WindowExtent extentPixels; ///< 仅在 drawData 有效时使用, 单位为 framebuffer 像素.
        // 上一轮是否可接收交互, 与本批次的窗口事实合用.
        bool inputAvailable = true;
        // 上一轮是否跳过 UI 帧, 用于恢复时重建时间基线.
        bool suspended = false;

        /// @brief 先收拢封存 UI 的 CPU 借用, 再撤下独立预览纹理.
        ~State()
        {
            gizmo.Cancel();
            if (renderer)
            {
                renderer->CancelPending();
            }
            thumbnails.Clear(renderer.get());
        }

        /// @brief 两种入口在同一时刻验证目录和编辑资格. 不使用最近记录授权实际文件访问.
        void ChooseProject(const std::filesystem::path &path, bool selectionPath, Renderer::View &view)
        {
            if (!documents || !platform.Interactive() || workspace.HasFileDialog() ||
                documents->MainView() != view.Id() || edits->HasGesture() || gizmo.Active() || navigation.Active())
            {
                fileError.emplace("Finish the current interaction before switching projects");
                return;
            }
            const auto current = documents->Status(view);
            if (current.operation || documents->IsStopped())
            {
                fileError.emplace("Finish the current file operation before switching projects");
                return;
            }
            auto result = Core::ProjectRoot::Open(path, selectionPath);
            if (const auto *failure = std::get_if<Core::ResourceFailure>(&result))
            {
                fileError = failure->description;
                const auto bytes = path.generic_u8string();
                fileError->Append(": ");
                fileError->Append({reinterpret_cast<const char *>(bytes.data()), bytes.size()});
                return;
            }
            fileError.reset();
            auto target = std::get<Core::ProjectRoot>(std::move(result));
            if (target == documents->Root())
            {
                return;
            }
            if (current.modified)
            {
                workspace.ConfirmProject(std::move(target), current.version);
                return;
            }
            fileError = documents->RequestProject(std::move(target), current.version, {}, view, *edits);
        }

        /// @brief 同时核对文档和主 View 身份, 不让上一文档的意图作用于当前 owner.
        [[nodiscard]] bool MatchesDocument(Scene::SceneId id, const Renderer::View &view) const noexcept
        {
            return documents && documents->MainView() == view.Id() && documents->Active().Id() == id;
        }

        /// @brief 浏览与手动路径入口共用文档准入, 各自带上来源约束.
        [[nodiscard]] std::optional<Core::BoundedText> BeginModelImport(Asset::AssetManager &assets, Scene::SceneId scene,
            const std::filesystem::path &path, std::optional<std::uint32_t> sourceScene,
            Detail::SceneImport::Origin origin, Detail::ModelPlacement location = {})
        {
            if (!documents || documents->Active().Id() != scene || documents->Frozen())
            {
                return Core::BoundedText("Model import requires the active, editable document");
            }
            // 重选同一实体也会推进顺序. 在发起请求前保存此值, 拒绝准入时仍让原拾取结算.
            location.selectionIntent = selectionIntent;
            const auto error = modelImport.Begin(assets, scene, path, {sourceScene}, origin, location);
            if (!error)
            {
                // 更早的拾取已不代表用户当前的选择意图. 复制资源仍按原提交回收.
                pick.reset();
                pickError.reset();
                // 只有本次受理才可取得对应登记. 忙时 PendingAsset 仍可能属于上次导入, 不能解除新来源的卸载记录.
                assetBrowser.AcceptModelLoad(path, sourceScene, modelImport.PendingAsset());
            }
            return error;
        }

        /// @brief 每次提交或重放后, 先撤销失效的命中依据. 恢复同名实体不恢复旧选择.
        void ObserveSceneEdit(const Renderer::View *view) noexcept
        {
            if (documents)
            {
                // 逐次重放也要观察中间的稀疏状态. 不能等到下一次布局, 届时原值可能已恢复.
                workspace.Inspector().ObserveSceneEdit(documents->Active());
                physicalEdits.RefreshSourceStatus(documents->Active());
                workspace.ObservePropertyTargets(documents->Active(), view);
            }
            // 只改相机图标时 MatchImage 仍可成功. 撤销旧拾取映射和请求, 让迟到的背景与命中一起失效.
            if (edits->TakeEntityVisibilityChange())
            {
                RetirePickImage();
                if (documents)
                {
                    // 每次写入后立即核对激活中的字段. 同批重放可能再次翻转它, 不能等到批末才比较.
                    workspace.ObserveVisibility(documents->Active());
                }
            }
            if (selection && documents && !documents->Active().Get(*selection))
            {
                selection.reset();
                pick.reset();
                gizmoError.reset();
            }
        }

        /// @brief 直接替换及保存后继续都在这里处理旧文档的输入和待提交工作.
        /// Open 开始冻结时撤销挂起意图. 成功安装后清除旧文档的导入展示, 选择及命中映射.
        void ObserveDocumentReplacement(Scene::SceneId previous, bool wasFrozen) noexcept
        {
            const bool installed = documents->Active().Id() != previous;
            const bool frozen = documents->Frozen();
            const bool enteringFreeze = !wasFrozen && frozen;
            // 失败或取消也能恢复同一文档. 当前轮询可能已排入冻结期的按下, 必须在首次可写布局前隔离.
            if (installed || wasFrozen != frozen)
            {
                workspace.CancelPropertyInput();
            }
            if (installed)
            {
                // 主 View 在文档之间复用. 新文档尚无窗口回执, 历史中的路径与首错仍归原 Scene.
                display = {};
                if (frameDiagnostic)
                {
                    frameDiagnostic->recovery = FrameRecovery::PreviousDocument;
                }
                if (offscreenDiagnostic)
                {
                    offscreenDiagnostic->recovery = FrameRecovery::PreviousDocument;
                }
                modelImport.ResetForDocument();
                selection.reset();
                fileError.reset();
                pickError.reset();
                importError.reset();
                editError.reset();
                gizmoError.reset();
                acceptedImage.reset();
                imageInput.reset();
            }
            else if (enteringFreeze)
            {
                modelImport.Retire();
            }
            if (installed || enteringFreeze)
            {
                RetirePickImage();
                workspace.CancelHierarchyInput();
                workspace.InterruptBrowser();
                assetBrowser.Cancel();
                physicalEdits.Reset();
                navigation.Reset();
                gizmo.Cancel();
            }
        }

        /// @brief 映射退出后, 即使下一次取景恢复到同一尺寸也重新分配代号.
        /// @note 切换叠加只需撤销拾取来源和请求. 隐藏视口还须通过 RetireViewportImage 清除画布映射.
        void RetirePickImage() noexcept
        {
            pickImage.reset();
            pick.reset();
            if (placement && placement->request)
            {
                placement->Reject("Viewport changed. Choose a new point");
                placement->request.reset();
            }
        }

        /// @brief 撤销整张图的输入资格. 已提交的复制仍由 Runtime 按对应票据退休.
        void RetireViewportImage() noexcept
        {
            RetirePickImage();
            acceptedImage.reset();
            imageInput.reset();
            acceptedGizmo = GizmoPresentation::Absent;
        }

        /// @brief 面板, 快捷键和公开重放入口共用此边界. 逐项观察已接受的显隐, 保留首错前的有效前缀.
        [[nodiscard]] std::optional<Core::BoundedText> ApplyEdits(std::span<const Detail::EditAction> actions,
            Scene::Scene *scene, Renderer::View *view, bool frozen)
        {
            for (const auto &action : actions)
            {
                if (auto error = edits->Apply(edits->Id(), view, std::span(&action, 1), scene, frozen))
                {
                    return error;
                }
                // 同一批里的下一项可立即恢复视口. 此时要等新图呈现, 不能再命中隐藏前的画面.
                ObserveSceneEdit(view);
                if (!edits->Snapshot().viewportVisible)
                {
                    RetireViewportImage();
                }
            }
            return std::nullopt;
        }

        /// @brief 移动立即撤回旧点. 只有正式呈现建立的映射才允许一次新的取样.
        void SamplePoint(std::optional<Platform::LogicalPoint> cursor) noexcept
        {
            if (!cursor)
            {
                placement.reset();
                return;
            }
            // 同一位置可以继续等原复制, 或沿用其结果和拒因. 映射退出会先撤回 request.
            if (placement && placement->cursor == *cursor && placement->request)
            {
                return;
            }
            auto &probe = placement.emplace();
            probe.cursor = *cursor;
            const auto uv = imageInput && viewportRegion ?
                viewportRegion->ImageUv(*imageInput, cursor->x, cursor->y) : std::nullopt;
            if (!uv || !pickImage || !acceptedImage)
            {
                return probe.Reject("Choose a visible lighting image");
            }
            if (!Core::AdvanceGeneration(readbackId))
            {
                return probe.Reject("Readback identity exhausted");
            }
            const auto &image = *acceptedImage;
            const auto &source = *pickImage;
            probe.request.emplace(Renderer::PickRequest{readbackId, pickMappingGeneration, source.generation,
                source.ticket, image.view, image.scene, image.contentRevision, image.requestRevision,
                image.viewCameraRevision, source.shaderGeneration, source.path, source.layouts, source.camera,
                *uv, {}, true});
        }

        /// @brief 点击意图只借用已接受的值记录, 按叠加原顺序收集覆盖该显示点的图标.
        void BeginPick(const std::array<double, 2> &uv)
        {
            pick.reset();
            pickError.reset();
            if (!Core::AdvanceGeneration(selectionIntent) || !Core::AdvanceGeneration(readbackId))
            {
                editError.emplace("Viewport selection intent capacity exhausted");
                return;
            }
            const auto &image = *acceptedImage;
            const auto &source = *pickImage;
            Renderer::PickRequest request{readbackId, pickMappingGeneration, source.generation, source.ticket,
                image.view, image.scene, image.contentRevision, image.requestRevision, image.viewCameraRevision,
                source.shaderGeneration, source.path, source.layouts, source.camera, uv, {}};
            const auto &rect = source.layouts.display.rect;
            // 在已呈现的显示矩形内只筛选图标点击范围. 锚点深度和几何 ID 要由后续同图的光栅结果确认.
            const double x = rect.x + uv[0] * rect.extent.width;
            const double y = rect.y + uv[1] * rect.extent.height;
            constexpr auto radius = Shader::Generated::EditorOverlay::OverlayIconRadius;
            for (const auto &icon : source.icons)
            {
                const auto &anchor = icon.anchor;
                if (x >= anchor[0] - radius && x < anchor[0] + radius &&
                    y >= anchor[1] - radius && y < anchor[1] + radius)
                {
                    request.icons.push_back(icon);
                }
            }
            pick.emplace(std::move(request));
            pickSubmitted = false;
        }

        /// @brief 按画布, 场景内容, 取景与请求判定已接受图像是否可复用.
        /// @note 不比较文档代和世界更新代. 例如移动空组会改变手柄位置, 但不改变受光图.
        [[nodiscard]] std::optional<Renderer::ViewImageLayout> MatchImage(const Scene::Scene *scene,
                                                                         const Renderer::View *view) const noexcept
        {
            if (!acceptedImage || !scene || !view || viewportRegion != acceptedImage->region ||
                metricsRevision != acceptedImage->metricsRevision || !edits->Snapshot().viewportVisible)
            {
                return std::nullopt;
            }
            const auto &image = *acceptedImage;
            const auto revisions = scene->Versions();
            const auto settings = view->Settings();
            if (view->Id() != image.view || scene->Id() != image.scene || revisions.renderContent != image.contentRevision ||
                revisions.camera != image.sceneCameraRevision || view->CameraRevision() != image.viewCameraRevision ||
                view->ShadowRequestRevision() != image.shadowRequestRevision ||
                view->RequestedOpaquePath() != image.requestedPath ||
                settings.requestRevision != image.requestRevision || settings.preview != image.preview ||
                settings.requestedAa != image.requestedAa)
            {
                return std::nullopt;
            }
            return image.layout;
        }

        /// @brief 新捕获核对当前普通色. 活动拖动及其释放后的重画可沿用本手势的稳定取景.
        [[nodiscard]] std::optional<Detail::GizmoImage> MatchGizmo(const Scene::Scene *scene,
            const Renderer::View *view, bool active) const noexcept
        {
            const auto *rendered = view ? view->AcceptedScenePreview() : nullptr;
            if (!showOverlays || !scene || !rendered || !rendered->IsLighting() || !acceptedImage ||
                viewportRegion != acceptedImage->region ||
                metricsRevision != acceptedImage->metricsRevision || !edits->Snapshot().viewportVisible ||
                rendered->scene != scene->Id() || acceptedImage->view != view->Id())
            {
                return std::nullopt;
            }
            const auto &image = *acceptedImage;
            const auto settings = view->Settings();
            if (settings.requestRevision != image.requestRevision || settings.preview != image.preview ||
                view->ShadowRequestRevision() != image.shadowRequestRevision ||
                view->RequestedOpaquePath() != image.requestedPath ||
                settings.requestedAa != image.requestedAa || view->CameraRevision() != image.viewCameraRevision ||
                (!active && (!pickImage || !MatchImage(scene, view))))
            {
                return std::nullopt;
            }
            return Detail::GizmoImage{viewportLayout, *viewportRegion, image.layout, rendered->camera};
        }

        /// @brief 先确认被移出的输入框, 再将历史交给拖动. 选择替换和中断不属于字段移焦.
        /// @note 离开原控件或被弹窗打断时恢复原实体. 资源请求另按自身寿命提交.
        void ApplyObject(const Detail::ObjectActions &object, Scene::Scene *scene, Renderer::View *view,
                         Asset::AssetManager *assets, bool interrupted, bool popup)
        {
            auto &inspector = workspace.Inspector();
            if (edits->HasObjectGesture() && (interrupted || !object.dragging || popup || !scene || !view))
            {
                // 恢复失败时历史仍保有原对象记录. 停止本次交接, 不能把后续控件合入未结束的手势.
                editError = edits->CancelGesture(scene, view);
                if (editError)
                {
                    return;
                }
            }
            if (interrupted || !scene || !view)
            {
                return;
            }
            if (object.submit)
            {
                const auto error = physicalEdits.Apply(*scene, *view, *edits, *object.submit);
                inspector.Respond(error);
                // 先把拒因交还原框. 仅成功时让新框接续本次确认产生的覆盖, 不放宽按钮的检查.
                inspector.ObserveSceneEdit(*scene, !error);
            }
            if (object.source)
            {
                if (assets)
                {
                    // 此处只结束文字确认. 准入拒因及后续发布状态由 PhysicalEdits 按原来源目标反馈.
                    physicalEdits.Begin(*assets, *scene, *object.source);
                    inspector.Respond(std::nullopt);
                }
                else
                {
                    inspector.Respond(Core::BoundedText("No asset service is attached to this editor frame"));
                }
            }
            if (object.dragging && !popup && panelSelection)
            {
                // 先结算移焦, 再从拖动取得资格的这一轮起阻止历史重放和异步发布, 不等待首个合法值.
                if (!edits->HasObjectGesture())
                {
                    if (auto error = edits->BeginObject(*scene, *panelSelection))
                    {
                        // 历史未接纳新手势, 后续移动和释放也须失去本次控件资格.
                        inspector.Respond(error, true);
                        inspector.Cancel();
                        return;
                    }
                }
                if (object.preview)
                {
                    const auto error = physicalEdits.Apply(*scene, *view, *edits, *object.preview, true, object.restore);
                    inspector.Respond(error, true);
                }
                if (object.released)
                {
                    // 释放帧可能没有新值, 也可能刚被拒绝. 结算依据始终是 Scene 最后接受的记录.
                    edits->FinishObject();
                }
            }
        }

        /// @brief 先释放库捕获, 再从独立编辑历史恢复原实体字段.
        void CancelGizmo(Scene::Scene *scene, Renderer::View *view)
        {
            if (gizmo.Active())
            {
                gizmo.Cancel();
                gizmoError = edits->CancelGesture(scene, view);
            }
        }
    };

    EditorSession::EditorSession() : m_State(std::make_unique<State>())
    {
    }

    EditorSession::~EditorSession() = default;

    // CPU 会话没有图形程序. 图形会话沿用初始化成功的 renderer 所持摘要.
    std::string_view EditorSession::UiProgramContent() const noexcept
    {
        return m_State->renderer ? m_State->renderer->ProgramContent() : std::string_view{};
    }

    EditorSession::CreateResult EditorSession::Create(Platform::DeviceHost &host)
    {
        return CreateImpl(host, nullptr, WorkspaceMode::Interactive);
    }

    EditorSession::CreateResult EditorSession::Create(Platform::DeviceHost &host, const UiRendererDesc &renderer,
                                                      WorkspaceMode mode)
    {
        return CreateImpl(host, &renderer, mode);
    }

    // 两种消费方式共享平台接入. 资源准备失败时, 会话局部 owner 负责逆序清理.
    EditorSession::CreateResult EditorSession::CreateImpl(Platform::DeviceHost &host, const UiRendererDesc *renderer,
                                                          WorkspaceMode mode)
    {
        // 录制通过宿主回调观察失败, 因此 renderer 只接入该宿主借出的 Device.
        if (renderer != nullptr && host.GetDevice() != &renderer->device)
        {
            return Core::BoundedText("Editor UI renderer requires the ready host device on its owner thread");
        }
        auto session = std::unique_ptr<EditorSession>(new EditorSession());
        auto &state = *session->m_State;
        // 后端在会话存续期间不变. 交换链重建只影响逐轮借用的窗口设置.
        state.backend = host.GetInfo().backend;
        if (auto error = state.platform.Attach(host, mode == WorkspaceMode::Interactive))
        {
            return *error;
        }
        state.edits.emplace();
        if (!state.edits->Id().IsValid())
        {
            return Core::BoundedText("Editor edit session identity exhausted");
        }
        // RHI 路径由 ImGui 动态生成 atlas. CPU 路径在首帧前预建 atlas 以满足固定版本的合同.
        if (renderer != nullptr)
        {
            auto created = Detail::UiRenderer::Create(host, *renderer);
            if (const auto *error = std::get_if<Core::BoundedText>(&created))
            {
                return *error;
            }
            state.renderer = std::get<std::unique_ptr<Detail::UiRenderer>>(std::move(created));
            // 每个会话只为主 View 注册一次逻辑 token. 随后的布局和换代沿用该身份.
            if (renderer->mainView.IsValid())
            {
                auto token = state.renderer->RegisterView(renderer->mainView);
                if (const auto *error = std::get_if<Core::BoundedText>(&token))
                {
                    return *error;
                }
                state.viewport = Detail::Viewport(renderer->mainView, std::get<UiTextureId>(token));
                auto preview = state.renderer->RegisterView(renderer->mainView, Renderer::ViewOutputRole::SurfacePreviewColor);
                if (const auto *error = std::get_if<Core::BoundedText>(&preview))
                {
                    return *error;
                }
                state.surfacePreviewToken = std::get<UiTextureId>(preview);
            }
        }
        else if (!ImGui::GetIO().Fonts->Build())
        {
            return Core::BoundedText("Editor CPU font atlas initialization failed");
        }
        return session;
    }

    std::optional<Core::BoundedText>
    EditorSession::AttachSceneDocument(Core::ProjectRoot root, std::unique_ptr<Scene::Scene> scene,
                                       const Renderer::View &view, bool remember)
    {
        auto &state = *m_State;
        if (state.documents || !scene ||
            (state.viewport.Id().IsValid() && state.viewport.Id() != view.Id()))
        {
            return Core::BoundedText("Cannot attach a scene document to this session and main View");
        }
        state.documents = std::make_unique<Detail::SceneDocuments>(std::move(root), std::move(scene), view);
        if (remember && state.platform.Interactive())
        {
            // 启动项目已经确定. 用户记录只补充菜单, 即使读取失败也要登记本次进入的项目.
            state.documents->Recents().Load();
            state.documents->Recents().Remember(state.documents->Root());
        }
        if (!state.viewport.Id().IsValid())
        {
            state.viewport = Detail::Viewport(view.Id(), {});
        }
        return std::nullopt;
    }

    const Scene::Scene *EditorSession::ActiveScene() const noexcept
    {
        return m_State->documents ? &m_State->documents->Active() : nullptr;
    }

    void EditorSession::AcknowledgeSceneRenderChanges() noexcept
    {
        assert(m_State->documents);
        m_State->documents->Active().AcknowledgeRenderChanges();
    }

    std::optional<SceneDocumentStatus> EditorSession::SceneStatus(const Renderer::View &view) const
    {
        const auto &docs = m_State->documents;
        return docs && docs->MainView() == view.Id() ? std::optional(docs->Status(view)) : std::nullopt;
    }

    std::optional<Scene::EntityHandle> EditorSession::Selection() const noexcept
    {
        return m_State->selection;
    }

    std::optional<Scene::EntityHandle> EditorSession::OverlaySelection() const noexcept
    {
        const auto &state = *m_State;
        if (!state.showOverlays || !state.selection || state.panelSelection != state.selection)
        {
            return std::nullopt;
        }
        // 隐藏后仍能从层级编辑, 但场景图标位置必须让给后面的表面. 手柄绘制和命中共用此目标.
        const auto *scene = ActiveScene();
        const auto selected = scene ? scene->Get(*state.selection) : std::nullopt;
        return selected && selected->record.properties.visible ? state.selection : std::nullopt;
    }

    bool EditorSession::Select(std::optional<Scene::EntityHandle> entity) noexcept
    {
        const auto *scene = ActiveScene();
        if (entity && (!scene || !scene->Get(*entity)))
        {
            return false;
        }
        // 同一行重选或再次清空也表达新意图, 旧读回不能覆盖它.
        m_State->pick.reset();
        m_State->pickError.reset();
        m_State->workspace.CancelVisibilityInput();
        static_cast<void>(Core::AdvanceGeneration(m_State->selectionIntent));
        if (m_State->selection != entity)
        {
            // 读回也可在布局封存之后改变选择. 立即退役控件, 历史在下一次交接时核对原目标并取消.
            m_State->workspace.Inspector().Cancel();
            m_State->selection = entity;
            m_State->gizmoError.reset();
        }
        return true;
    }

    std::optional<Core::BoundedText> EditorSession::EditScene(Scene::SceneId scene, Renderer::View &view,
                                                             const Scene::Command &command)
    {
        auto &state = *m_State;
        if (!state.MatchesDocument(scene, view) || state.documents->Frozen())
        {
            return Core::BoundedText("Scene edit requires the active, editable document");
        }
        try
        {
            state.CancelGizmo(&state.documents->Active(), &view);
            auto result = state.physicalEdits.ApplyScene(state.documents->Active(), view, *state.edits, command);
            state.ObserveSceneEdit(&view);
            return result;
        }
        catch (const std::exception &error)
        {
            return Core::BoundedText(error.what());
        }
    }

    // 普通创建只分配一个稳定 ID. 先保有计划中的 ID, 提交失败时不得拿它去查找或选择实体.
    static std::variant<Scene::EntityHandle, Core::BoundedText> AddHierarchyRoot(Scene::Scene &scene,
        Renderer::View &view, Detail::EditHistory &history, const Scene::CreateEntity &create)
    {
        auto plan = scene.Plan(create);
        if (const auto *error = std::get_if<Core::BoundedText>(&plan))
        {
            return *error;
        }
        auto &change = std::get<Scene::Change>(plan);
        assert(change.after.size() == 1);
        // 提交会移走计划, 成功后只能用预先复制的稳定 ID 解析新句柄.
        const auto id = change.after.front().id;
        if (auto error = history.ApplyPlannedScene(scene, view, std::move(change)))
        {
            return *error;
        }
        return *scene.Find(id);
    }

    std::optional<Core::BoundedText> EditorSession::EditMainView(Scene::SceneId scene, Renderer::View &view,
        Renderer::ViewDocumentRequests requests, bool cameraCut)
    {
        auto &state = *m_State;
        if (!state.MatchesDocument(scene, view) || state.documents->Frozen())
        {
            return Core::BoundedText("Main View edit requires the active, editable document");
        }
        try
        {
            auto error = state.edits->ApplyView(state.documents->Active(), view, std::move(requests), cameraCut);
            // 单独的 View 事务也能切换取景来源. 立即观察生效值, 以免下一笔撤销掩盖这次切换.
            state.workspace.ObservePropertyTargets(state.documents->Active(), &view);
            return error;
        }
        catch (const std::exception &error)
        {
            return Core::BoundedText(error.what());
        }
    }

    std::optional<Core::BoundedText> EditorSession::ReplayEdit(Scene::SceneId scene, Renderer::View &view, bool undo)
    {
        auto &state = *m_State;
        // 停机拒绝整个入口. Open 只冻结文档条目, 交给共享历史按实际条目类型判断重放资格.
        if (!state.MatchesDocument(scene, view) || state.documents->IsStopped())
        {
            return Core::BoundedText("History replay requires an active document session and its main View");
        }
        try
        {
            auto &documents = *state.documents;
            const Detail::EditAction action = undo ? Detail::HistoryAction::Undo : Detail::HistoryAction::Redo;
            auto error = state.ApplyEdits(std::span(&action, 1), &documents.Active(), &view, documents.Frozen());
            state.physicalEdits.RefreshSourceStatus(documents.Active());
            return error;
        }
        catch (const std::exception &error)
        {
            return Core::BoundedText(error.what());
        }
    }

    std::optional<Core::BoundedText> EditorSession::RequestSceneFile(const SceneFileRequest &request,
                                                                    Renderer::View &view)
    {
        auto &state = *m_State;
        if (!state.documents)
        {
            return Core::BoundedText("No scene document is attached");
        }
        const auto before = state.documents->Active().Id();
        const auto wasFrozen = state.documents->Frozen();
        auto result = state.documents->Begin(request, view, *state.edits);
        state.ObserveDocumentReplacement(before, wasFrozen);
        return result;
    }

    std::optional<Core::BoundedText> EditorSession::SaveBeforeReplacing(SceneFileRequest replacement,
        const std::filesystem::path &saveAs, Renderer::View &view, std::uint64_t overwrite)
    {
        auto &state = *m_State;
        if (!state.documents)
        {
            return Core::BoundedText("No scene document is attached");
        }
        return state.documents->SaveBeforeReplacing(std::move(replacement), saveAs, view, *state.edits, overwrite);
    }

    std::optional<Core::BoundedText> EditorSession::CancelSceneFile(std::uint64_t operation) noexcept
    {
        auto &state = *m_State;
        if (!state.documents)
        {
            return Core::BoundedText("No scene document is attached");
        }
        // 等资产时取消会直接释放文件槽. 有在途作业时转入 Cancelling 也会解除冻结.
        // 两条路径都要在此比较取消前后的资格, 下一次 AdvanceSceneDocument 已看不到这次变化.
        const auto before = state.documents->Active().Id();
        const bool wasFrozen = state.documents->Frozen();
        auto result = state.documents->Cancel(operation);
        state.ObserveDocumentReplacement(before, wasFrozen);
        return result;
    }

    std::optional<Core::BoundedText> EditorSession::RequestModelImport(Asset::AssetManager &assets,
        Scene::SceneId scene, const std::filesystem::path &path, std::optional<std::uint32_t> sourceScene)
    {
        return m_State->BeginModelImport(assets, scene, path, sourceScene, Detail::SceneImport::Origin::ExplicitPath);
    }

    const SceneImportStatus &EditorSession::ImportStatus() const noexcept { return m_State->modelImport.Status(); }

    bool EditorSession::CancelModelImport(std::uint64_t operation) noexcept
    {
        auto &model = m_State->modelImport;
        if (!model.Status().Pending() || model.Status().operation != operation)
        {
            return false;
        }
        model.Retire();
        return true;
    }

    // 原生模态可在两次宿主轮询间收取输入. 即使取消, 下一轮也只重建交互基线, 不重放弹窗操作.
    void EditorSession::ReceiveProjectChoice(Platform::FolderChoice choice, Renderer::View &view)
    {
        auto &state = *m_State;
        state.inputAvailable = false;
        state.RetirePickImage();
        if (const auto *failure = std::get_if<Core::BoundedText>(&choice))
        {
            state.fileError = *failure;
        }
        if (const auto *path = std::get_if<std::filesystem::path>(&choice))
        {
            try
            {
                state.ChooseProject(*path, true, view);
            }
            catch (const std::exception &error)
            {
                state.fileError.emplace(error.what());
            }
        }
    }

    // 提示由工作区持有. 用户选择保存后, 文件操作接管等待状态, 两阶段都只消费一次关闭请求.
    bool EditorSession::RequestWindowClose(const Renderer::View &view)
    {
        auto &state = *m_State;
        if (state.documents)
        {
            state.documents->CancelProject();
        }
        if (state.workspace.HasWindowClose() || (state.documents && state.documents->SavingBeforeWindowClose()))
        {
            return false;
        }
        const auto document = SceneStatus(view);
        // 本轮文件回执尚未推进. 撤销回旧保存点后, 在途写入仍可能让当前内容重新变成未保存.
        // 预览暂时与保存点一致时, 弹窗打断手势仍可能恢复尚未保存的首值.
        if (!document || (!document->modified && !document->waitForSaveOnClose && !state.edits->HasChangedPreview()))
        {
            return true;
        }
        // 这里只登记一次意图. 本轮可能先收到保存回执, 实际选项由工作区布局时重新取到的状态决定.
        state.workspace.RequestWindowClose(document->version);
        return false;
    }

    // 文件结果可能替换整个 Scene 或确认退出. 只有继续的轮次才允许实例或物理编辑发布.
    bool EditorSession::AdvanceSceneDocument(std::unique_ptr<Asset::AssetManager> &assets, Renderer::View &view)
    {
        auto &state = *m_State;
        if (state.documents)
        {
            const auto before = state.documents->Active().Id();
            const auto wasFrozen = state.documents->Frozen();
            if (state.documents->Advance(*assets, view, *state.edits))
            {
                return true;
            }
            // 先取走原项目本轮的目录需求. 随后切换若失败, 已提交的文件仍要在原根可见.
            const bool saved = state.documents->TakeCatalogUpdate();
            if (auto next = state.documents->CommitProject(view, *state.edits))
            {
                // 结束已封存的 UI 借用再撤销旧项目预览. 已发提交的原生引用随原票据退休.
                if (state.renderer)
                {
                    state.renderer->CancelPending();
                }
                state.drawData = nullptr;
                state.thumbnails.Clear(state.renderer.get());
                // 先撤回旧项目的采用计划并保留释放通知, 再收拢共享作业. 后续推进只借用新服务.
                state.workspace.ResetProject();
                state.assetBrowser.ResetProject();
                assets->Shutdown();
                assets = std::move(next);
                state.inputAvailable = false;
            }
            else if (saved)
            {
                // 切根成功后旧目录已经退役. 同项目内即使跟进打开或关闭场景, 仍须观察已写入的文件.
                state.assetBrowser.SceneSaved(*assets);
            }
            state.ObserveDocumentReplacement(before, wasFrozen);
            // 若文档已替换, 此时原实例及属性意图均已撤销. 新服务即使复用请求号也不会接手旧编辑.
            const auto frozen = state.documents->Frozen();
            if (state.documents->MainView() == view.Id())
            {
                if (!frozen)
                {
                    state.modelImport.Advance(*assets, state.documents->Active(), view, *state.edits);
                    if (const auto root = state.modelImport.Created(state.selectionIntent))
                    {
                        static_cast<void>(Select(*root));
                    }
                    state.physicalEdits.Advance(*assets, state.documents->Active(), view, *state.edits);
                }
                // 浏览器在普通实例及物理编辑推进后查看文档终态, 再评估本轮采用资格.
                state.assetBrowser.Advance(*assets, state.documents->Active(), view, *state.edits, frozen);
                state.ObserveSceneEdit(&view);
            }
        }
        return false;
    }

    std::optional<ModelAssetPreparation> EditorSession::AcquireModelAssets() noexcept
    {
        return m_State->assetBrowser.AcquireGpu(ActiveScene());
    }

    void EditorSession::ReportModelAssets(std::uint64_t request, Renderer::ViewSettingReason reason,
                                          Core::BoundedText detail) noexcept
    {
        m_State->assetBrowser.ReportGpu(request, reason, detail);
    }

    std::optional<ReleasedModelPreparation> EditorSession::TakeReleasedModelAssets() noexcept
    {
        return m_State->assetBrowser.TakeReleased();
    }

    void EditorSession::StopSceneFilePublication() noexcept
    {
        if (m_State->documents)
        {
            m_State->documents->Stop();
        }
    }

    void EditorSession::ShutdownSceneDocument() noexcept
    {
        StopSceneFilePublication();
        m_State->modelImport.Retire();
        m_State->assetBrowser.Shutdown();
        m_State->physicalEdits.Reset();
        m_State->navigation.Reset();
        m_State->gizmo.Cancel();
        if (m_State->documents)
        {
            m_State->documents->Shutdown();
        }
    }

    std::optional<Core::BoundedText> EditorSession::SaveWorkspaceLayout() const noexcept
    {
        // 首轮可能只有菜单或尚未开始绘制. 未建立普通工作区时直接保留磁盘上的布局.
        return m_State->workspace.HasLayout() ? m_State->platform.SaveWorkspaceLayout() : std::nullopt;
    }

    // UTF-8 草稿在提交边界转成路径. 路径范围和物理落点继续由文件与资产入口校验.
    static std::filesystem::path DraftPath(const std::string &text)
    {
        return std::filesystem::path(std::u8string(reinterpret_cast<const char8_t *>(text.data()), text.size()));
    }

    // 文件和实例意图各走自己的接受入口, 取消使用 UI 观察到的操作编号.
    static std::optional<Core::BoundedText> ApplyFileIntents(EditorSession &editor,
        const Detail::WorkspaceFrame &workspace, Renderer::View &view, Asset::AssetManager *assets)
    {
        if (workspace.cancelDocument)
        {
            return editor.CancelSceneFile(*workspace.cancelDocument);
        }
        if (workspace.cancelImport && !editor.CancelModelImport(*workspace.cancelImport))
        {
            return Core::BoundedText("Model import is no longer active");
        }
        if (const auto &intent = workspace.file)
        {
            if (workspace.saveDecision)
            {
                // 从模态取得的决定绑定布局时的两个持久化版本. 普通 Save 在动作到达时直接捕获.
                const auto current = editor.SceneStatus(view);
                if (!current || current->version != intent->version)
                {
                    return Core::BoundedText("The scene changed. Confirm the current version again");
                }
            }
            SceneFileRequest request{intent->action, intent->version.scene, DraftPath(intent->path), {}};
            if (intent->decision == Detail::ReplaceDecision::Save)
            {
                return editor.SaveBeforeReplacing(std::move(request), DraftPath(intent->savePath), view,
                                                  workspace.saveDecision.value_or(0));
            }
            request.overwrite = workspace.saveDecision.value_or(0);
            if (intent->decision == Detail::ReplaceDecision::Discard)
            {
                request.discard = intent->version;
            }
            return editor.RequestSceneFile(request, view);
        }
        if (const auto &intent = workspace.import)
        {
            if (!assets)
            {
                return Core::BoundedText("Model import requires the project asset service");
            }
            std::optional<std::uint32_t> scene;
            if (!intent->sourceScene.empty())
            {
                const auto *end = intent->sourceScene.data() + intent->sourceScene.size();
                std::uint32_t value{};
                const auto parsed = std::from_chars(intent->sourceScene.data(), end, value);
                if (parsed.ec != std::errc{} || parsed.ptr != end)
                {
                    return Core::BoundedText("Source scene must be a nonnegative integer index");
                }
                scene = value;
            }
            return editor.RequestModelImport(*assets, intent->scene, DraftPath(intent->path), scene);
        }
        return std::nullopt;
    }

    // Escape 由当前手势消费. 失去资格时用相同取消路径恢复首值.
    static bool IsEscape(const Platform::InputEvent &event) noexcept
    {
        const auto *key = std::get_if<Platform::KeyEvent>(&event);
        return key && key->key == Platform::Key::Escape && key->action == Platform::KeyAction::Press;
    }

    // 同批已经释放的 Press 在宿主收到捕获请求前便已结束.
    static bool StillHeld(const Platform::InputSnapshot &input, Platform::MouseButton button,
                         std::span<const Platform::InputEvent> after) noexcept
    {
        const auto state = input.MouseState(button);
        return state.down && (!state.released || std::ranges::none_of(after, [button](const auto &event)
        {
            const auto *edge = std::get_if<Platform::MouseButtonEvent>(&event);
            return edge && edge->button == button && edge->action == Platform::KeyAction::Release;
        }));
    }

    /// @brief 手柄采样结果及其已消费的输入前缀长度, 含结束边沿.
    struct GizmoStep
    {
        Detail::FieldGesture gesture;
        std::size_t consumed; ///< 相对于本次传入的事件区间计数. 未遇 Release 时消费整个区间.
    };

    /// @brief 在 Release 截断有序采样. 提交最后一个可表达的预览后可继续路由剩余事件.
    static GizmoStep StepGizmo(Detail::ViewportGizmo &gizmo, const Scene::Scene &scene,
        Scene::EntityHandle target, const Detail::GizmoImage &image, const Platform::InputSnapshot &input,
        std::span<const Platform::InputEvent> events, std::optional<Core::BoundedText> &error)
    {
        Detail::FieldGesture accepted;
        std::optional<Platform::LogicalPoint> lastInside;
        const auto sample = [&](Platform::LogicalPoint position, Detail::GizmoSample phase)
        {
            std::optional<Core::BoundedText> issue;
            auto current = gizmo.Sample(scene, target, image, position, phase, issue);
            accepted.target = current.target;
            accepted.finished = current.finished;
            if (issue || current.preview)
            {
                error = std::move(issue);
            }
            if (current.preview)
            {
                accepted.preview = std::move(current.preview);
            }
        };
        const auto inside = [&](Platform::LogicalPoint position)
        {
            return image.region.ImageUv(image.pixels, position.x, position.y).has_value();
        };
        for (std::size_t i = 0; i < events.size(); ++i)
        {
            const auto &event = events[i];
            if (const auto *motion = std::get_if<Platform::CursorPositionEvent>(&event))
            {
                if (inside(motion->position))
                {
                    lastInside = motion->position;
                    sample(*lastInside, Detail::GizmoSample::Move);
                }
            }
            else if (const auto *button = std::get_if<Platform::MouseButtonEvent>(&event);
                button && button->button == Platform::MouseButton::Primary && button->action == Platform::KeyAction::Release)
            {
                const auto cursor = button->positionLogical;
                sample(!inside(cursor) && lastInside ? *lastInside : cursor, Detail::GizmoSample::Release);
                return {std::move(accepted), i + 1};
            }
        }
        const auto cursor = input.cursorPositionLogical;
        if (!lastInside || (inside(cursor) && (cursor.x != lastInside->x || cursor.y != lastInside->y)))
        {
            sample(cursor, Detail::GizmoSample::Move);
        }
        return {std::move(accepted), events.size()};
    }

    /// @brief 合格手柄和 Orbit 使用图像上的主键后, 撤下 ImGui 为窗口背景建立的拖动.
    static void ReleaseViewportBackgroundMove() noexcept
    {
        auto &gui = *ImGui::GetCurrentContext();
        if (gui.ActiveIdWindow && gui.ActiveId == gui.ActiveIdWindow->MoveId)
        {
            ImGui::StopMouseMovingWindow();
            ImGui::ClearActiveID();
        }
    }

    // 先封存布局, 再按本轮输入和领域状态产生事务及像素请求.
    EditorFrame EditorSession::Advance(const Platform::HostFrameInput &input, Renderer::View *view,
        const Platform::WindowSettings *window, Asset::AssetManager *assets, const FrameStatistics *statistics,
        const ScreenshotSnapshot *screenshots)
    {
        auto &state = *m_State;
        if (state.renderer)
        {
            state.renderer->CancelPending();
        }
        state.drawData = nullptr;
        state.thumbnails.BeginFrame(state.renderer.get(), assets);
        state.viewportLayout = {};
        state.displayStatus = {};
        state.surfacePreviewImage = {};
        state.viewportRegion.reset();
        state.viewportRequest.reset();
        state.preparedViewport.reset();
        state.imageInput.reset();
        state.gizmo.ClearGeometry();
        state.metricsRevision = input.window.metricsRevision;
        auto &history = *state.edits;
        auto *scene = state.documents ? &state.documents->Active() : nullptr;
        const bool frozen = state.documents && state.documents->Frozen();
        if (view && view->Id() != state.viewport.Id())
        {
            state.editError.emplace("Editor frame received a View outside its session");
            view = nullptr;
        }
        const auto events = state.platform.EventsSinceAttach(input);
        const bool renderable = input.window.Renderable();
        // 固定会话始终没有动作资格, 即使窗口恢复焦点也不建立拾取映射或恢复键鼠.
        // renderable 单独控制下方布局和绘制, 让固定会话仍提交同一工作区的 UI.
        const bool inputAvailable = state.platform.Interactive() && renderable && input.window.focused;
        // 恢复批次及含中间失效边沿的批次只清理交互, 下一批才允许新动作.
        const bool discard = !inputAvailable || !state.inputAvailable ||
                             std::ranges::any_of(events, Detail::InterruptsInput);
        const bool escapePressed = !discard && std::ranges::any_of(events, IsEscape);
        const bool wasNavigating = state.navigation.Active();
        const bool wasManipulating = state.gizmo.Active();
        const auto gizmoCapacity = GizmoCapacityMessage(state.acceptedGizmo);
        EditorFrame frame;
        state.panelSelection = state.selection;
        Detail::WorkspaceFrame workspace;
        auto document = view ? SceneStatus(*view) : std::nullopt;
        // 面板只在 Draw 期间借用工作区图集. 封存命令中的纹理引用由 renderer 保活,
        // 与拾取使用的场景叠加图标分开, 不进入 PickImage.
        Detail::WorkspaceState snapshot{scene, state.selection, view, history.Snapshot(frozen), window,
            document ? &*document : nullptr, state.modelImport.Status(), state.physicalEdits.Status(),
            state.editError, state.fileError, state.importError,
            state.frameDiagnostic, state.offscreenDiagnostic, statistics, state.backend, state.display,
            !discard, frozen, wasNavigating, state.surfacePreviewToken,
            assets, &state.assetBrowser, &state.thumbnails, state.renderer ? &state.renderer->Icons() : nullptr,
            state.gizmo.settings, wasManipulating, state.overlayReason,
            gizmoCapacity.empty() ? state.gizmoError : std::optional{Core::BoundedText(gizmoCapacity)}, screenshots,
            state.showOverlays, state.documents ? &state.documents->Recents() : nullptr, history.HasGesture(),
            state.pickError ? state.pickError->View() : std::string_view{}};
        snapshot.probe = state.placement ? &*state.placement : nullptr;
        // 即使本轮因暂停跳过布局也要取走回执. 各面板只在当前快照中独立核对上一轮的控件.
        snapshot.queuedAtSwap = state.platform.TakeQueuedAtSwap();
        snapshot.escape = escapePressed;
        snapshot.metricsRevision = input.window.metricsRevision;
        for (const auto &event : events)
        {
            const auto *button = std::get_if<Platform::MouseButtonEvent>(&event);
            if (button && button->button == Platform::MouseButton::Primary)
            {
                auto &position = button->action == Platform::KeyAction::Press ? snapshot.press : snapshot.release;
                if (!position)
                {
                    position = button->positionLogical;
                }
            }
        }
        Detail::InputClaims claims{.gizmoActive = wasManipulating, .cursorMode = input.state.cursorMode};
        if (discard && state.platform.Interactive())
        {
            state.platform.DiscardInput(input.window.focused);
            state.workspace.CancelHierarchyInput();
            state.workspace.InterruptBrowser();
            state.workspace.Inspector().Cancel();
        }
        if (renderable)
        {
            // NewFrame 也会消费 Esc 并关闭弹层. 在此之前保留该批的输入归属.
            // 本帧还没有当前窗口. 按全部层级查询, 无需借用窗口的 ID 栈解析弹层名称.
            constexpr auto allPopups = ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel;
            const bool popupBefore = ImGui::IsPopupOpen(nullptr, allPopups);
            // 普通光标重入时, Win32 适配在按钮前向宿主和 ImGui 发布当时的客户区位置.
            // 追加批末位置只会更新后续事件, 无法修正已排队的按钮, 也不能替代宿主封存的按下坐标.
            state.platform.BeginFrame(input.window, state.suspended, state.workspace.AimingModel());
            // 主键隔离可能压缩队列. 取调整后的位置与本轮已消费的事件对照, 不按宿主事件下标配对.
            snapshot.activationInput = state.platform.TakeActivations();
            // 有值且为零也代表交换成功. 缺回执时不复用状态中上一次的完成值或查询错误.
            if (snapshot.queuedAtSwap)
            {
                snapshot.activationInput.decision = state.decision;
                snapshot.activationInput.waitingForDesktop |= state.decisionQueryFailed;
            }
            state.gizmo.BeginFrame();
            // 保留布局前的占用, 防止文本或弹窗在本帧释放后, 同批按键又触发领域快捷键.
            const bool keyboardBefore = popupBefore || ImGui::IsAnyItemActive() || ImGui::GetIO().WantTextInput ||
                                        ImGui::GetDragDropPayload() != nullptr;
            workspace = state.workspace.Draw(snapshot, state.viewport, input.window);
            // 新请求和仍待取源的请求都用本批布局的作品名. 封存后文档可能替换, 已发复制不再取名.
            if (screenshots && document && document->path &&
                (workspace.screenshots.capture || std::ranges::any_of(screenshots->active, [](const auto &entry)
                {
                    return entry.id && entry.phase == ScreenshotPhase::Queued;
                })))
            {
                const std::wstring_view path = document->path->native();
                auto leaf = path.substr(path.find_last_of(L"\\/") + 1);
                constexpr std::wstring_view Suffix = L".scene.json";
                if (leaf.ends_with(Suffix))
                {
                    leaf.remove_suffix(Suffix.size());
                }
                auto &title = workspace.screenshots.title;
                auto count = std::min(leaf.size(), title.size() - 1);
                if (count && leaf[count - 1] >= 0xd800 && leaf[count - 1] <= 0xdbff)
                {
                    --count; // 截断落在 UTF-16 代理对中间时退回完整字符边界. 数组末尾保留初始零值.
                }
                leaf.copy(title.data(), count);
            }
            state.firstDecision = workspace.firstDecision;
            claims.blockingPopup = popupBefore || ImGui::IsPopupOpen(nullptr, allPopups);
            // 源行被滚动裁剪后, 拖动中的载荷仍占用输入, 直到释放或取消.
            const bool active = ImGui::IsAnyItemActive() || ImGui::GetDragDropPayload() != nullptr;
            claims.uiKeyboard = workspace.usingAsset || keyboardBefore || active || ImGui::GetIO().WantTextInput;
            claims.uiPointer = workspace.usingAsset || active || ImGui::GetCurrentContext()->MovingWindow != nullptr;
            try
            {
                // 在 ImGui 收集本帧纹理列表前, 交接实际出现在绘制数据中的预览.
                state.thumbnails.Use(state.renderer.get(), assets, workspace.thumbnailDemand);
            }
            catch (const std::exception &error)
            {
                state.editError.emplace(error.what());
            }
            ImGui::Render();
            state.drawData = ImGui::GetDrawData();
            state.extentPixels = input.window.framebufferSizePixels;
            state.viewportLayout = workspace.viewport;
            state.displayStatus = workspace.displayStatus;
            state.surfacePreviewImage = workspace.surfacePreviewImage;
            frame.surfacePreview = workspace.surfacePreview;
            frame.screenTiming = workspace.screenTiming;
            // 此处只交回本轮需求. Runtime 在 Advance 返回后才能替换布局刚刚借用的日志和图明细.
            frame.diagnostics = workspace.diagnostics;
            frame.hasDrawData = state.drawData != nullptr;
            if (state.drawData)
            {
                state.viewportRegion = workspace.viewport.image.Region(*state.drawData);
            }
        }

        try
        {
            // 打开和命名都可在 Assets 收起时申请目录. ShowCatalog 只负责首次扫描, 保存后的刷新另行推进.
            if (assets && workspace.catalogNeeded)
            {
                state.assetBrowser.ShowCatalog(*assets);
            }
            if (!renderable)
            {
                state.thumbnails.Use(state.renderer.get(), assets, {});
            }
            // 先按面板的隐藏意图收束活动手势. 历史重放也能隐藏视口, 旧图的失效由 ApplyEdits 逐项确认.
            const bool hiding = std::ranges::any_of(workspace.edits, [](const auto &action)
            {
                const auto *visibility = std::get_if<Detail::SetViewportVisibility>(&action);
                return visibility && !visibility->visible;
            });
            state.flyKeys.Observe(events, input.state, discard, claims.uiKeyboard || claims.blockingPopup);
            // 旧手势默认占用整批. 完成边沿之后的事件才有资格发起新的领域动作.
            std::size_t nextInput = wasManipulating ? events.size() : 0;
            if (wasManipulating)
            {
                const auto image = state.MatchGizmo(scene, view, true);
                if (discard || frozen || hiding || escapePressed || claims.blockingPopup || claims.uiKeyboard ||
                    claims.uiPointer || workspace.selection || workspace.camera || workspace.file ||
                    input.state.cursorMode != Platform::CursorMode::Normal || !image || !state.selection ||
                    !state.gizmo.Matches(*scene, *state.selection, *image))
                {
                    state.CancelGizmo(scene, view);
                    if (discard || frozen || claims.blockingPopup || escapePressed)
                    {
                        workspace.gestures = {};
                    }
                }
                else
                {
                    std::optional<Core::BoundedText> error;
                    auto step = StepGizmo(state.gizmo, *scene, *state.selection, *image, input.state, events, error);
                    nextInput = step.consumed;
                    workspace.gestures = {{}, std::move(step.gesture)};
                    if (error || workspace.gestures.current.preview)
                    {
                        state.gizmoError = error;
                    }
                }
            }
            else if (wasNavigating)
            {
                // 捕获中的手势可等待自己的相机回执, 但失焦, 隐藏和更高优先级 UI 会取消原预览.
                const bool eligible = !discard && !frozen && !hiding && !claims.blockingPopup &&
                                      !claims.uiKeyboard && !claims.uiPointer && !claims.gizmoActive;
                workspace.gestures.current = state.navigation.Step(scene, view, state.viewportRegion,
                    state.flyKeys.ForNavigation(input), events, eligible, ImGui::GetIO().DeltaTime);
            }
            else if (discard || frozen || claims.blockingPopup || escapePressed)
            {
                if (history.HasGesture())
                {
                    ImGui::ClearActiveID();
                }
                workspace.gestures = {};
            }

            // 层级选择尚未应用, 但已使本轮旧对象的输入失效. 下拉弹层则可由一次正常转字段打开.
            const bool interruptObject = discard || frozen || escapePressed || workspace.selection ||
                                         wasNavigating || wasManipulating;
            if (interruptObject || !scene || !view)
            {
                // Esc 关闭下拉时不应收起整组. 仍有按住项则必须让迟到的释放失去原控件.
                state.workspace.Inspector().Cancel(escapePressed && !ImGui::IsAnyItemActive());
            }
            // 确认合法原值或申请来源时可能没有同步写入. 先退役旧诊断, 再由本轮解析及领域结算报告新错.
            if (workspace.physicalInput.entered && !discard && !frozen)
            {
                state.editError.reset();
            }
            state.ApplyObject(workspace.object, scene, view, assets, interruptObject, claims.blockingPopup);
            // 完成旧项后才开启新项. 失效时输入为空, 沿原字段协议恢复已接受的预览.
            const auto &gestures = workspace.gestures;
            if (!history.HasObjectGesture() && (history.HasGesture() || gestures.completed || gestures.current.began))
            {
                auto result = history.ApplyGestures(scene, view, gestures);
                if (wasManipulating && result)
                {
                    state.gizmoError = std::move(result);
                }
                else if (!wasManipulating &&
                    (result || gestures.current.preview || (gestures.completed && gestures.completed->preview)))
                {
                    state.editError = std::move(result);
                }
            }
            // UI 已经封存. 后续动作只更新资格与目标快照, 不重入面板布局.
            // snapshot.document 借用本轮的状态副本. 重取后同步更新指针, 已收集的文件决定仍保留原版本.
            const auto refreshEditSnapshot = [&]
            {
                document = view ? SceneStatus(*view) : std::nullopt;
                snapshot.document = document ? &*document : nullptr;
                snapshot.selection = state.selection;
                snapshot.edits = history.Snapshot(frozen);
            };
            if (wasManipulating && nextInput < events.size())
            {
                // 跨轮手势只放行释放之后的事件. 末次采样可能新增修改或刚好回到保存点,
                // 后续快捷键须同时看到实际文档状态和刚结算的历史资格.
                claims.gizmoActive = state.gizmo.Active();
                snapshot.gizmoActive = claims.gizmoActive;
                refreshEditSnapshot();
            }
            const auto apply = [&](std::span<const Detail::EditAction> actions)
            {
                if (!actions.empty())
                {
                    state.editError = state.ApplyEdits(actions, scene, view, frozen);
                    if (scene)
                    {
                        state.physicalEdits.RefreshSourceStatus(*scene);
                    }
                    refreshEditSnapshot();
                }
            };
            // 领域修改先落到当前 owner, 选择再按存活 handle 接受; 后续文件操作可能替换整个文档.
            apply(workspace.edits);
            if (workspace.selection)
            {
                static_cast<void>(Select(workspace.selection));
                snapshot.selection = state.selection;
            }
            // 层级动作依赖上面已结算的手势和当前选择. 创建成功时才发布新选择, 重放不再执行这一步.
            if (workspace.hierarchy && scene && view && !discard && !frozen && !wasNavigating && !wasManipulating)
            {
                auto result = Detail::HierarchyCommand(*workspace.hierarchy, *scene, *view, state.selection);
                if (const auto *error = std::get_if<Core::BoundedText>(&result))
                {
                    state.editError = *error;
                }
                else
                {
                    const auto &command = std::get<Scene::Command>(result);
                    if (const auto *create = std::get_if<Scene::CreateEntity>(&command))
                    {
                        const auto added = AddHierarchyRoot(*scene, *view, history, *create);
                        if (const auto *entity = std::get_if<Scene::EntityHandle>(&added))
                        {
                            static_cast<void>(Select(*entity));
                            state.editError.reset();
                            state.physicalEdits.RefreshSourceStatus(*scene);
                        }
                        else
                        {
                            state.editError = std::get<Core::BoundedText>(added);
                        }
                    }
                    else
                    {
                        state.editError = EditScene(scene->Id(), *view, command);
                    }
                }
                refreshEditSnapshot();
            }
            if (view && scene && workspace.camera)
            {
                auto requests = view->DocumentRequests();
                requests.cameraEntityId = std::move(workspace.camera->entity);
                state.editError = EditMainView(scene->Id(), *view, std::move(requests));
            }
            if (view && scene && workspace.physicalCamera)
            {
                // 只把提交的字段合入当前请求, 保留本批先前相机或历史动作的结果.
                // 数值已在面板换成领域单位, EditMainView 仍核对冻结状态并经 View 预检后记录撤销项.
                auto requests = view->DocumentRequests();
                const auto &edit = *workspace.physicalCamera;
                requests.physicalCamera.*edit.field = edit.value;
                state.editError = EditMainView(scene->Id(), *view, std::move(requests));
            }
            // 按钮在封存后消费一次, 快捷键在各自事件处消费. 后续键必须看到上一个动作的实际结果.
            const auto applyViewportAction = [&]()
            {
                if (workspace.gizmo)
                {
                    const auto intent = *workspace.gizmo;
                    workspace.gizmo.reset();
                    if (!discard && !frozen && !history.HasGesture() && state.viewportRegion &&
                        snapshot.edits.viewportVisible && state.selection == intent.target)
                    {
                        state.gizmo.settings = intent.settings;
                        state.gizmoError.reset();
                        snapshot.gizmo = intent.settings;
                    }
                }
                if (!workspace.framing || discard || frozen)
                {
                    return;
                }
                // 取景只接受布局时的目标. 拟合用新导航画布, 成功后一起提交位姿和相机来源.
                const auto intent = *workspace.framing;
                workspace.framing.reset();
                const auto request = view && state.viewportRegion && history.Snapshot().viewportVisible ?
                    state.viewport.Request(state.viewportLayout, input.window, view->Settings()) : std::nullopt;
                if (!scene || !view || scene->Id() != intent.scene || view->Id() != intent.view ||
                    (intent.target && intent.target != state.selection))
                {
                    state.editError.emplace("The framing target changed. Select it again.");
                }
                else if (!request || !request->renderExtent.width || !request->renderExtent.height)
                {
                    state.editError.emplace("Framing requires a visible viewport with a valid size");
                }
                else
                {
                    const auto result = Detail::FrameViewport(*scene, *view, intent.target, request->outputExtent);
                    if (const auto *error = std::get_if<Core::BoundedText>(&result))
                    {
                        state.editError = *error;
                    }
                    else
                    {
                        auto requests = view->DocumentRequests();
                        requests.cameraEntityId.reset();
                        requests.cameraPose = std::get<Scene::Pose>(result);
                        state.editError = EditMainView(intent.scene, *view, std::move(requests), true);
                    }
                }
                refreshEditSnapshot();
            };
            applyViewportAction();
            if (workspace.showOverlays && state.showOverlays != *workspace.showOverlays)
            {
                state.showOverlays = *workspace.showOverlays;
                // 不等待下一帧完成. 旧图标及其后方几何的优先级已变, 来回切换也不能恢复旧点击.
                state.RetirePickImage();
            }
            if (view && workspace.returnToLighting)
            {
                state.editError = view->RequestPhysicalLighting(view->Id());
            }
            else if (view && workspace.preview)
            {
                view->RequestPreview(*workspace.preview);
            }
            if (view && workspace.shadowSettings && !frozen && !discard)
            {
                const auto &edit = *workspace.shadowSettings;
                if (edit.view == view->Id())
                {
                    // 前面的手势或重放可能已更新文档. 只合入本次确认的字段, 用原 Scene 身份交给历史事务.
                    // 诊断选择在下方单独处理, 不随普通阴影的撤销或重做改变.
                    auto requests = view->DocumentRequests();
                    auto &shadows = requests.shadows;
                    shadows.enabled = edit.enabled.value_or(shadows.enabled);
                    shadows.filter = edit.filter.value_or(shadows.filter);
                    shadows.edge = edit.edge.value_or(shadows.edge);
                    shadows.byteBudget = edit.byteBudget.value_or(shadows.byteBudget);
                    state.editError = EditMainView(edit.scene, *view, std::move(requests));
                }
            }
            if (view && scene && workspace.shadowDiagnostic && !workspace.returnToLighting && !frozen && !discard)
            {
                const auto &request = *workspace.shadowDiagnostic;
                if (auto error = view->RequestShadowDiagnostic(request.view, *scene, request.selection))
                {
                    state.editError = std::move(error);
                }
            }
            if (view && scene && workspace.antiAliasing)
            {
                auto requests = view->DocumentRequests();
                requests.antiAliasing = *workspace.antiAliasing;
                state.editError = EditMainView(scene->Id(), *view, std::move(requests));
            }
            if (view && workspace.opaquePath)
            {
                // 同一批次可能刚改过相机或 AA. 身份匹配后只向最新请求合入路径, 由 EditMainView 处理冻结和撤销.
                const auto &intent = *workspace.opaquePath;
                if (intent.view == view->Id())
                {
                    auto requests = view->DocumentRequests();
                    requests.opaquePath = intent.path;
                    state.editError = EditMainView(intent.scene, *view, std::move(requests));
                }
            }
            if (view && workspace.dispersionQuality)
            {
                const auto &intent = *workspace.dispersionQuality;
                if (intent.view == view->Id())
                {
                    auto requests = view->DocumentRequests();
                    requests.dispersionQuality = intent.quality;
                    state.editError = EditMainView(intent.scene, *view, std::move(requests));
                }
            }
            if (view && workspace.ambientOcclusion)
            {
                const auto &intent = *workspace.ambientOcclusion;
                if (intent.view == view->Id())
                {
                    auto requests = view->DocumentRequests();
                    requests.ambientOcclusion = intent.settings;
                    state.editError = EditMainView(intent.scene, *view, std::move(requests));
                }
            }
            if (view && workspace.reflections && workspace.reflections->view == view->Id())
            {
                const auto &intent = *workspace.reflections;
                auto requests = view->DocumentRequests();
                requests.screenSpaceReflections = intent.quality;
                state.editError = EditMainView(intent.scene, *view, std::move(requests));
            }
            if (view && workspace.heightFog && workspace.heightFog->view == view->Id())
            {
                const auto &intent = *workspace.heightFog;
                auto requests = view->DocumentRequests();
                requests.heightFog = intent.quality;
                state.editError = EditMainView(intent.scene, *view, std::move(requests));
            }
            if (view && workspace.depthOfField && workspace.depthOfField->view == view->Id())
            {
                const auto &intent = *workspace.depthOfField;
                auto requests = view->DocumentRequests();
                requests.depthOfField = intent.quality;
                state.editError = EditMainView(intent.scene, *view, std::move(requests));
            }
            if (view && workspace.bloom && workspace.bloom->view == view->Id())
            {
                const auto &intent = *workspace.bloom;
                auto requests = view->DocumentRequests();
                requests.bloom = intent.settings;
                state.editError = EditMainView(intent.scene, *view, std::move(requests));
            }
            if (view && workspace.colorGrading && workspace.colorGrading->view == view->Id())
            {
                const auto &intent = *workspace.colorGrading;
                auto requests = view->DocumentRequests();
                requests.colorGrading = intent.settings;
                state.editError = EditMainView(intent.scene, *view, std::move(requests));
            }
            if (view && workspace.contactShadows && workspace.contactShadows->view == view->Id())
            {
                const auto &intent = *workspace.contactShadows;
                auto requests = view->DocumentRequests();
                requests.contactShadows = intent.quality;
                state.editError = EditMainView(intent.scene, *view, std::move(requests));
            }
            if (view && scene && !frozen && !discard)
            {
                // 控件可以来自同一批布局. 按顺序把每个字段合入当前 Scene, 文件替换在本批最后处理.
                // 对象路径可能已在 ApplyObject 中发起下一次申请. 旧取消只能作用于布局时那一次.
                if (workspace.cancelPhysicalSource &&
                    workspace.cancelPhysicalSource == state.physicalEdits.Status().operation)
                {
                    state.physicalEdits.Cancel();
                }
                if (workspace.physicalInput.error || !workspace.physicalEdits.empty())
                {
                    // 文本解析失败没有对应的领域命令. 保留本批首错, 同批其它字段仍逐项提交.
                    state.editError = std::move(workspace.physicalInput.error);
                    for (const auto &edit : workspace.physicalEdits)
                    {
                        // 复选框, 下拉选项和重置也属于布局时的选择. 全局环境与介质独立.
                        const bool global = std::holds_alternative<Detail::EnvironmentEdit>(edit.value) ||
                                            std::holds_alternative<Detail::HeightFogEdit>(edit.value);
                        if (!global && (interruptObject || state.selection != state.panelSelection ||
                                        !state.workspace.Inspector().CanApplyButton(state.physicalEdits.Status())))
                        {
                            continue;
                        }
                        if (const auto error = state.physicalEdits.Apply(*scene, *view, history, edit);
                            error && !state.editError)
                        {
                            state.editError = error;
                        }
                        state.ObserveSceneEdit(view);
                    }
                }
                if (workspace.physicalSource)
                {
                    const auto *texture = std::get_if<Detail::TextureTarget>(&workspace.physicalSource->target);
                    if (texture && (interruptObject || state.selection != texture->surface.entity))
                    {
                        state.editError.emplace("Texture target changed. Choose it again.");
                    }
                    else if (assets)
                    {
                        state.physicalEdits.Begin(*assets, *scene, *workspace.physicalSource);
                    }
                    else
                    {
                        state.editError.emplace("No asset service is attached to this editor frame");
                    }
                }
            }

            // 已命名文档的普通保存没有模态, 也不会替换 Scene. 立即捕获此时的内容, 刷新文件槽资格,
            // 让同批后续编辑继续落在活动文档上. 需要确认或可能销毁场景的请求仍留在最后的交接边界.
            const auto captureSave = [&]()
            {
                if (view && workspace.file && workspace.file->action == SceneFileAction::Save)
                {
                    state.fileError = ApplyFileIntents(*this, workspace, *view, assets);
                    workspace.file.reset();
                    document = SceneStatus(*view);
                    snapshot.document = document ? &*document : nullptr;
                }
            };
            captureSave();
            bool sampledGizmo = wasManipulating;
            if (!discard && !wasNavigating)
            {
                for (std::size_t i = nextInput; i < events.size(); ++i)
                {
                    // 首个需要模态或延后提交的文件动作占用后续输入, 不再打开另一个确认或相机捕获.
                    if (workspace.file || workspace.import || workspace.pickProject || workspace.recentProject ||
                        workspace.project || state.workspace.HasFileDialog())
                    {
                        break;
                    }
                    if (const auto *key = std::get_if<Platform::KeyEvent>(&events[i]))
                    {
                        // 面板和前面按键追加的动作都已执行. 本次只派发新增后缀, 再用最新快照解释下一个事件.
                        const auto count = workspace.edits.size();
                        state.workspace.ApplyShortcut(events[i], claims, snapshot, workspace);
                        if (workspace.gizmo)
                        {
                            state.flyKeys.ClaimTool(key->key, events.subspan(i + 1));
                        }
                        applyViewportAction();
                        captureSave();
                        apply(std::span<const Detail::EditAction>(workspace.edits).subspan(count));
                        continue;
                    }
                    const auto *press = std::get_if<Platform::MouseButtonEvent>(&events[i]);
                    if (!press || press->action != Platform::KeyAction::Press || !scene || !view || frozen ||
                        escapePressed ||
                        history.HasGesture() || claims.uiKeyboard ||
                        input.state.cursorMode != Platform::CursorMode::Normal)
                    {
                        continue;
                    }
                    // 按下后可能在同批内移到另一物体. 拾取和手势都用按下时的坐标核对当前图像与顶层窗口.
                    const auto layout = state.MatchImage(scene, view);
                    const auto cursor = press->positionLogical;
                    const auto uv = layout ? state.viewportRegion->ImageUv(*layout, cursor.x, cursor.y) : std::nullopt;
                    if (!uv)
                    {
                        continue;
                    }
                    claims.viewportHit = state.viewportLayout.OwnsPointer(cursor);
                    if (Detail::ResolveInputOwner(claims, events[i]) != Detail::InputOwner::Viewport)
                    {
                        continue;
                    }
                    const bool alt = (static_cast<unsigned>(press->modifiers) &
                                      static_cast<unsigned>(Platform::Modifier::Alt)) != 0;
                    const auto &accepted = *state.acceptedImage;
                    // 同批前面的撤销或重做可能只移动手柄. 先核对已显示的代理, 再按当前位姿试算命中.
                    if (!alt && press->button == Platform::MouseButton::Primary && state.selection &&
                        accepted.gizmoTarget &&
                        accepted.gizmoTarget->Matches(*scene, *state.selection, state.gizmo.settings))
                    {
                        if (const auto image = state.MatchGizmo(scene, view, false))
                        {
                            std::optional<Core::BoundedText> error;
                            const auto start = state.gizmo.Sample(*scene, *state.selection, *image, cursor,
                                                                 Detail::GizmoSample::Press, error);
                            sampledGizmo = true;
                            if (start.began)
                            {
                                state.pick.reset();
                                ReleaseViewportBackgroundMove();
                                if (auto rejected = history.ApplyGesture(scene, view, start))
                                {
                                    state.gizmo.Cancel();
                                    state.gizmoError = std::move(rejected);
                                    break;
                                }
                                const auto step = StepGizmo(state.gizmo, *scene, *state.selection, *image,
                                                            input.state, events.subspan(i + 1), error);
                                auto result = history.ApplyGesture(scene, view, step.gesture);
                                state.gizmoError = result ? std::move(result) : std::move(error);
                                if (step.gesture.finished)
                                {
                                    // 按下和释放均在本批时, 同样按最后一次领域写入解释后续事件.
                                    refreshEditSnapshot();
                                }
                                // StepGizmo 只收到当前 Press 之后的事件. 跳过已消费的前缀, 循环再前进到首个未处理事件.
                                i += step.consumed;
                                continue;
                            }
                            if (error)
                            {
                                state.gizmoError = error;
                            }
                        }
                    }
                    if (!alt && press->button == Platform::MouseButton::Primary && state.pickImage)
                    {
                        ReleaseViewportBackgroundMove();
                        state.BeginPick(*uv);
                        continue;
                    }
                    if (view->DocumentRequests().cameraEntityId ||
                        !StillHeld(input.state, press->button, events.subspan(i + 1)))
                    {
                        continue;
                    }
                    const auto start = state.navigation.Start(*scene, *view, state.selection,
                        *state.viewportRegion, input.window, *press);
                    if (start.began)
                    {
                        if (auto error = history.ApplyGesture(scene, view, start))
                        {
                            state.navigation.Reset();
                            state.editError = std::move(error);
                        }
                        else
                        {
                            if (press->button == Platform::MouseButton::Primary)
                            {
                                ReleaseViewportBackgroundMove();
                            }
                            frame.hostRequest = Platform::SetCursorMode{Platform::CursorMode::Relative};
                        }
                        break;
                    }
                }
            }
            // 等历史结算和后续快捷键处理完再重画. 只提交 Draw 采样, 不重放 Release 或追加字段编辑.
            // 释放后的重画可沿用同一手势的稳定相机, 再由 Geometry 核对交付图.
            const bool released = state.gizmo.NeedsRestingDraw();
            if ((!sampledGizmo || released) && !discard && !frozen && !state.navigation.Active() && OverlaySelection())
            {
                if (const auto image = state.MatchGizmo(scene, view, released))
                {
                    static_cast<void>(state.gizmo.Sample(*scene, *state.selection, *image,
                        input.state.cursorPositionLogical, Detail::GizmoSample::Draw, state.gizmoError));
                }
            }
            if (scene)
            {
                state.gizmo.Align(*scene);
            }
            // UI 已封存, 这里才把恢复入口和资产动作交给会话, 避免在布局期间改写读取快照.
            if (!discard && assets && scene)
            {
                if (workspace.locate)
                {
                    state.assetBrowser.Locate(std::move(*workspace.locate));
                }
                // 冷请求把坐标交给列表后不再跟随视口. 直达导入的请求则连同坐标在下方一次复验.
                if (workspace.lockPoint && (!state.placement || !state.placement->request ||
                    state.placement->request->id != workspace.lockPoint || !state.MatchImage(scene, view)))
                {
                    state.workspace.CancelAssetUse();
                    state.importError.emplace("Placement changed. Choose the point again.");
                }
                if (workspace.place && !frozen && !workspace.file && !workspace.project && !workspace.windowClose)
                {
                    const auto &use = *workspace.place;
                    const auto &source = use.source;
                    const bool valid = !use.sample || (state.placement && state.placement->request &&
                        state.placement->request->id == use.sample && state.placement->point == use.point &&
                        state.MatchImage(scene, view));
                    if (!valid || (use.catalog && state.assetBrowser.Missing(source)))
                    {
                        state.importError.emplace("Model or placement changed. Choose it again.");
                    }
                    else
                    {
                        state.importError = state.BeginModelImport(*assets, scene->Id(), source.path, source.scene,
                            use.catalog ? Detail::SceneImport::Origin::AssetBrowser : Detail::SceneImport::Origin::ExplicitPath,
                            {use.point, source.inspected});
                    }
                }
                if (workspace.focusAsset)
                {
                    state.assetBrowser.Focus(*workspace.focusAsset);
                }
                // 先应用诊断定位, 再核对动作与当前结果. 实例化也经过这里, 不依赖 Handle 的检查.
                if (workspace.asset && workspace.asset->document == scene->Id() &&
                    state.workspace.AcceptsAsset(state.assetBrowser, *workspace.asset))
                {
                    const auto &intent = *workspace.asset;
                    // 浏览器的实例化交给同一文档的 SceneImport. AssetBrowser 只持有重导入的采用计划.
                    if (intent.action == Detail::AssetBrowserAction::Instantiate && intent.target)
                    {
                        state.importError = state.BeginModelImport(*assets, intent.document, intent.target->path,
                            intent.target->scene, Detail::SceneImport::Origin::AssetBrowser);
                    }
                    else
                    {
                        state.assetBrowser.Handle(*assets, *scene, intent, frozen);
                    }
                }
            }
            if (workspace.staleWindowClose)
            {
                state.fileError.emplace("The active scene changed. Request window close again.");
            }
            // 提示先验证控件使用的版本. 此处防止布局之后接受的同批编辑被先前的选择覆盖.
            // 保存分支只移交跟进意图. 放弃分支直接通知 Runtime, 活动 Scene 仍由会话持有至退出.
            if (view && workspace.windowClose)
            {
                const auto &intent = *workspace.windowClose;
                const auto current = SceneStatus(*view);
                if (!current || current->version != intent.version || current->waitForSaveOnClose ||
                    state.edits->HasChangedPreview())
                {
                    state.fileError.emplace("The active scene changed. Request window close again.");
                }
                else if (intent.savePath)
                {
                    state.fileError = state.documents->SaveBeforeWindowClose(DraftPath(*intent.savePath), *view,
                        *state.edits, workspace.saveDecision.value_or(0));
                }
                else
                {
                    frame.closeWindow = true;
                }
            }
            // 优先消费当前模态的决定. 最近项目复用目录校验, 系统选择器要等本轮呈现目标交还.
            else if (view && state.documents && !discard && workspace.project)
            {
                auto &decision = *workspace.project;
                std::optional<std::filesystem::path> saveAs;
                if (decision.savePath)
                {
                    saveAs = DraftPath(*decision.savePath);
                }
                state.fileError = state.documents->RequestProject(std::move(decision.target), decision.version,
                    saveAs, *view, history, workspace.saveDecision.value_or(0));
            }
            else if (view && state.documents && !discard && workspace.recentProject)
            {
                state.ChooseProject(*workspace.recentProject, false, *view);
            }
            else if (state.documents && !discard && workspace.removeRecent)
            {
                state.documents->Recents().Remove(*workspace.removeRecent);
            }
            else if (!discard && workspace.pickProject)
            {
                frame.pickProject = true;
            }
            // New/Close 可在调用内销毁本帧借用的 Scene. 此处是旧快照的最后使用边界.
            else if (view && (workspace.file || workspace.import || workspace.cancelDocument || workspace.cancelImport))
            {
                // 拒绝受理时没有新操作号. 保留尝试的目标, 不用活动文档路径代替失败的另存目标.
                auto &failure = workspace.import || workspace.cancelImport ? state.importError : state.fileError;
                try
                {
                    failure = ApplyFileIntents(*this, workspace, *view, assets);
                }
                catch (const std::filesystem::filesystem_error &error)
                {
                    failure.emplace(error.what());
                }
                if (failure && (workspace.file || workspace.import))
                {
                    const auto &path = workspace.import ? workspace.import->path :
                        workspace.file->decision == Detail::ReplaceDecision::Save ?
                            workspace.file->savePath : workspace.file->path;
                    if (!path.empty())
                    {
                        const bool savingFirst = workspace.file &&
                            workspace.file->decision == Detail::ReplaceDecision::Save;
                        const char *action = workspace.import ? "Import" : savingFirst ? "Save before replacing" :
                            workspace.file->action == SceneFileAction::Open ? "Open" : "Save As";
                        failure->Append("\n");
                        failure->Append(action);
                        failure->Append(" target: ");
                        failure->Append(path);
                    }
                }
            }
        }
        catch (const std::exception &error)
        {
            state.editError.emplace(error.what());
        }

        if (workspace.dismissOverwrite && state.documents)
        {
            state.documents->DismissOverwrite(workspace.dismissOverwrite);
        }
        if (workspace.saveDecision && state.documents)
        {
            // 文件替换, 窗口关闭和项目切换的先保存共用这次回传. 同步错误优先于当前文件槽的编号.
            state.workspace.SaveSubmitted(state.documents->Operation(), state.fileError);
        }
        if (!state.navigation.Active() && input.state.cursorMode == Platform::CursorMode::Relative)
        {
            frame.hostRequest = Platform::SetCursorMode{Platform::CursorMode::Normal};
        }
        // 文件动作可能已替换 Scene, 此后从会话重取活动对象. 视口范围用本轮编辑后的比例和显隐重算.
        if (view && history.Snapshot().viewportVisible)
        {
            state.viewportRequest = state.viewport.Request(state.viewportLayout, input.window, view->Settings());
            frame.viewport = state.viewportRequest;
        }
        if (!state.viewportRegion || !frame.viewport)
        {
            state.acceptedImage.reset();
        }
        // 专注或重排可在窗口度量不变时改变画布. 旧映射在 Runtime 轮询迟到拾取前就须失效.
        state.imageInput = state.MatchImage(ActiveScene(), view);
        // 弹层拦截开合操作及自身的 Esc, 但阅读图例不改变先前按下的依据. 文档模态仍撤销拾取.
        const bool cancelPick = escapePressed && !claims.blockingPopup;
        if (!state.imageInput || discard || cancelPick || state.workspace.HasFileDialog() ||
            (state.documents && state.documents->Frozen()))
        {
            state.RetirePickImage();
        }
        state.SamplePoint(!discard && !frozen && !escapePressed && !workspace.place ?
            workspace.sample : std::nullopt);
        frame.titleRequest = std::move(workspace.title);
        frame.showOverlays = state.showOverlays;
        frame.vsyncRequest = workspace.vsync;
        // 只交出值. 宿主按最终文档和布局复核选择, 在轮询旧作业前按原编号处理定位与取消.
        frame.screenshots = workspace.screenshots;
        // 普通模式的恢复批次重建指针基线. 相对模式等 Runtime 完成实际归还.
        if (discard && inputAvailable && !frame.hostRequest)
        {
            state.platform.ResumeInput();
        }
        state.inputAvailable = inputAvailable;
        state.suspended = !renderable;
        return frame;
    }

    void EditorSession::SetPreparedViewport(const Renderer::PreparedView *prepared) noexcept
    {
        auto &state = *m_State;
        const auto &request = state.viewportRequest;
        state.preparedViewport.reset();
        if (prepared && prepared->reason == Renderer::ViewSettingReason::None && prepared->camera && request &&
            prepared->view == request->view && prepared->requestRevision == request->requestRevision &&
            prepared->layouts.display.outputExtent == request->outputExtent &&
            prepared->layouts.render.outputExtent == request->renderExtent)
        {
            state.preparedViewport.emplace(*prepared);
        }
    }

    // 调用方已核实正常图实际采样, 提交, View 发布及窗口交换. 此处只复制身份/布局, 不保留帧槽借用.
    void EditorSession::SetAcceptedViewport(const Renderer::PreparedView *accepted, const Renderer::View &view,
        GizmoPresentation gizmo, std::optional<std::vector<Renderer::PickIcon>> icons) noexcept
    {
        auto &state = *m_State;
        if (!accepted || !state.viewportRegion)
        {
            state.RetireViewportImage();
            return;
        }
        state.acceptedGizmo = gizmo;
        assert(state.preparedViewport && state.viewportRequest && accepted->camera &&
               state.viewportRequest->view == accepted->view && state.viewportRequest->requestRevision ==
                   accepted->requestRevision && state.preparedViewport == State::PreparedViewport{*accepted});
        // 同一个 token 可以显示两种画布. 场景色已经过输出适配, 无场景测试图仍使用渲染栅格.
        const auto *scene = view.AcceptedScenePreview();
        const auto &layout = scene ? accepted->layouts.display : accepted->layouts.render;
        const auto generation = view.AcceptedOutputGeneration();
        const bool pickable = scene && scene->submission && generation && scene->IsLighting() &&
            state.inputAvailable && state.documents && !state.documents->Frozen();
        const bool overlayPresented = state.showOverlays && icons.has_value();
        if (pickable)
        {
            // 先用旧图的身份匹配当前文档. 同取景的新票据可以替换画面, 已提交的点击仍按原身份完成.
            const bool sameMapping = state.pickImage && state.MatchImage(ActiveScene(), &view) &&
                state.pickImage->layouts == accepted->layouts && state.pickImage->path == scene->opaquePath &&
                state.pickImage->overlayPresented == overlayPresented &&
                state.pickImage->shaderGeneration == scene->shaderGeneration &&
                Renderer::SamePickCamera(state.pickImage->camera, scene->camera);
            if (!sameMapping)
            {
                state.RetirePickImage();
            }
            // 可沿用映射时仍刷新下一次按下的来源. 已有请求自己保存原颜色代和票据, 不随刷新改写.
            if (sameMapping || Core::AdvanceGeneration(state.pickMappingGeneration))
            {
                state.pickImage.emplace(State::PickImage{generation, scene->submission, scene->shaderGeneration,
                    scene->opaquePath, accepted->layouts, scene->camera, overlayPresented,
                    overlayPresented ? std::move(*icons) : std::vector<Renderer::PickIcon>{}});
            }
        }
        else
        {
            state.RetirePickImage();
        }
        // 绘制回执只能证明列表上屏. 新按下的依据取自该列表, 拖动反馈或省略的列表都不提供目标.
        const auto gizmoTarget = pickable && gizmo == GizmoPresentation::Drawn ?
            state.gizmo.HitTarget() : std::nullopt;
        state.acceptedImage = State::AcceptedImage{accepted->view, accepted->scene.scene,
            accepted->scene.contentRevision, accepted->camera->sceneCameraRevision, accepted->cameraRevision,
            accepted->requestRevision, state.metricsRevision, accepted->shadowStatistics.requestRevision,
            view.RequestedOpaquePath(), accepted->preview, accepted->requestedAa,
            *state.viewportRegion, layout, gizmoTarget};
        state.imageInput = layout;
    }

    const Renderer::PickRequest *EditorSession::PendingPick() const noexcept
    {
        const auto &probe = m_State->placement;
        if (probe && probe->request && !probe->error && !probe->submitted)
        {
            return &*probe->request;
        }
        return m_State->pick && !m_State->pickSubmitted ? &*m_State->pick : nullptr;
    }

    void EditorSession::ObservePickSubmission(std::uint64_t id) noexcept
    {
        if (auto &probe = m_State->placement; probe && probe->request && probe->request->id == id)
        {
            probe->submitted = true;
            return;
        }
        if (m_State->pick && m_State->pick->id == id)
        {
            m_State->pickSubmitted = true;
        }
    }

    void EditorSession::DiscardPick(std::uint64_t id, std::string_view reason) noexcept
    {
        if (auto &probe = m_State->placement; probe && probe->request && probe->request->id == id)
        {
            return probe->Reject(reason);
        }
        if (m_State->pick && m_State->pick->id == id)
        {
            m_State->pickError.emplace(reason);
            m_State->pick.reset();
        }
    }

    void EditorSession::CompletePlacement(const Renderer::PickRequest &request, std::uint32_t value,
                                          const Renderer::View &view) noexcept
    {
        auto &state = *m_State;
        auto &probe = state.placement;
        if (!request.placement || !probe || !probe->submitted || !probe->request ||
            probe->request->id != request.id || probe->error || probe->point)
        {
            return;
        }
        if (!state.pickImage || state.pickMappingGeneration != request.mappingGeneration ||
            request.imageGeneration != probe->request->imageGeneration ||
            request.sourceTicket != probe->request->sourceTicket || !state.MatchImage(ActiveScene(), &view))
        {
            return probe->Reject("Placement image expired");
        }
        probe->Resolve(request, value);
    }

    bool EditorSession::CompletePick(const Renderer::PickRequest &request, std::optional<Scene::EntityHandle> entity,
        const Renderer::View &view) noexcept
    {
        auto &state = *m_State;
        const auto *scene = ActiveScene();
        // 先确认是哪次按下的复制, 再看这次按下依赖的映射是否仍有效. 正常换帧不必沿用原颜色票据.
        if (!state.pickSubmitted || !state.pick || state.pick->id != request.id ||
            state.pick->imageGeneration != request.imageGeneration || state.pick->sourceTicket != request.sourceTicket ||
            !state.pickImage || state.pickMappingGeneration != request.mappingGeneration ||
            !state.MatchImage(scene, &view))
        {
            return false;
        }
        state.pick.reset();
        if (entity)
        {
            const auto value = scene->Get(*entity);
            if (!value || !value->record.properties.visible)
            {
                return false;
            }
        }
        return Select(entity);
    }

    std::optional<std::array<double, 2>> EditorSession::ViewportImageUv(double x, double y) const noexcept
    {
        const auto &state = *m_State;
        return state.viewportRegion && state.imageInput ? state.viewportRegion->ImageUv(*state.imageInput, x, y) :
            std::nullopt;
    }

    // 正常模式按本轮准备的布局及生产来源筛选场景色. 安全模式另取已接受快照, 不确认当前请求.
    // 不重放 Advance 或编辑事务, 不在会话状态中保存图版本或取得原生目标.
    PrepareUiResult EditorSession::PrepareUiFrame(Platform::WindowExtent extentPixels,
                                                   Core::FrameArena &arena, const Renderer::PreparedViewOutput &outputs,
                                                   UiFrameMode mode, SurfacePreviewInput surface, bool omitGizmo)
    {
        auto &state = *m_State;
        // 暂停或零像素范围直接返回, 待处理纹理请求留给下一次有效准备.
        if (state.drawData == nullptr || extentPixels.width == 0 || extentPixels.height == 0)
        {
            return std::monostate{};
        }
        if (!state.renderer || extentPixels != state.extentPixels)
        {
            return Core::BoundedText("Editor UI prepare requires a renderer and the sealed frame's pixel extent");
        }
        const auto *color = outputs.Color();
        state.viewportLayout.image.pickPending = state.pick.has_value();
        state.viewportLayout.image.pickFailed = state.pickError.has_value();
        const auto &layout = state.viewportLayout;
        if (surface.reason.empty() && state.surfacePreviewImage.list)
        {
            // 图像拟合等早退可能只给出枚举. 确认视口有实际像素读者后才解释该状态, 避免关窗后沿用旧原因.
            const auto reason = outputs.UnavailableReason();
            surface.reason = reason != Renderer::ViewSettingReason::None && state.viewportRequest &&
                HasViewportSample(extentPixels) ? Detail::ViewStatus(reason) :
                "Surface preview requires a matching visible scene viewport";
        }
        if (!color || mode != UiFrameMode::Normal)
        {
            // 占位与只读旧颜色都没有本轮图像输入资格.
            state.imageInput.reset();
        }
        if (mode == UiFrameMode::SafeUi)
        {
            // 旧输出可以沿用旧布局. 除本会话的 View 和颜色角色外, 池对象还须有可接入的录制状态.
            // 预览只带入本次候选的占位原因. 旧颜色没有可供本图重新采样的预览子资源.
            if (!outputs.IsRetained() || (color &&
                (color->view != state.viewport.Id() ||
                 color->role != Renderer::ViewOutputRole::DisplayColor || !color->HasReadableColor())))
            {
                return Core::BoundedText("Safe UI requires this View's retained output snapshot");
            }
            return state.renderer->Prepare(*state.drawData, extentPixels, arena, outputs, layout.image,
                                           state.displayStatus, mode,
                                           state.surfacePreviewImage, {.reason = surface.reason});
        }
        if (outputs.IsRetained() || (color &&
            (!state.viewportRequest || !state.preparedViewport || color->view != state.viewportRequest->view ||
             !state.preparedViewport->Matches(*color) ||
             outputs.RequestRevision() != state.viewportRequest->requestRevision)))
        {
            // 生产来源失配时在图内采样前改用占位并撤销命中, 尺寸相同的旧场景也适用.
            state.imageInput.reset();
            return state.renderer->Prepare(*state.drawData, extentPixels, arena, {}, layout.image,
                                           state.displayStatus, mode,
                                           state.surfacePreviewImage, {.reason = surface.reason});
        }
        const auto target = OverlaySelection();
        auto *gizmo = target && color && color->scene && color->scene->IsLighting() ?
            state.gizmo.Geometry(*color->scene, color->layout, target) : nullptr;
        return state.renderer->Prepare(*state.drawData, extentPixels, arena, outputs, layout.image,
                                       state.displayStatus, mode, state.surfacePreviewImage, surface, gizmo, omitGizmo);
    }

    bool EditorSession::HasViewportSample(Platform::WindowExtent extentPixels) const noexcept
    {
        const auto &state = *m_State;
        return state.drawData && state.renderer && extentPixels == state.extentPixels &&
            Detail::UiRenderer::HasViewSample(*state.drawData, extentPixels, state.viewportLayout.image.token);
    }

    bool EditorSession::HasSurfacePreviewSample(Platform::WindowExtent extentPixels, Renderer::ViewExtent raster) const noexcept
    {
        const auto &state = *m_State;
        return state.drawData && state.renderer && extentPixels == state.extentPixels &&
            Detail::UiRenderer::HasSurfacePreviewSample(*state.drawData, extentPixels, state.surfacePreviewImage, raster);
    }

    void EditorSession::ReportSurfacePreview(const SurfacePreviewStatus &status) noexcept
    {
        if (status.submission)
        {
            m_State->workspace.ConfirmSurfacePreview(status);
        }
    }

    void EditorSession::ReportViewportOverlay(std::optional<Core::BoundedText> reason) noexcept
    {
        m_State->overlayReason = std::move(reason);
    }

    bool EditorSession::BaseFontReady() const noexcept
    {
        return m_State->renderer && m_State->renderer->BaseFontReady();
    }

    // 取状态及转为 UTF-8 都可能分配. 即使路径不可用, 也要保住首错正文和已取得的身份.
    static Core::BoundedText FrameDocument(const EditorSession &editor, const Renderer::View &main) noexcept
    {
        Core::BoundedText path("Untitled scene");
        try
        {
            if (const auto document = editor.SceneStatus(main); document && document->path)
            {
                const auto utf8 = document->path->generic_u8string();
                path.Assign(reinterpret_cast<const char *>(utf8.c_str()));
            }
        }
        catch (const std::exception &)
        {
            path.Assign("Document path unavailable");
        }
        return path;
    }

    // 附加 View 的失败有自己的目标及发布条件. 窗口交换, 主图恢复都不参与这里的判定.
    void EditorSession::ReportOffscreenOutcome(const Renderer::View &main, const Renderer::ViewportRequest *request,
        std::uint64_t submission, const std::optional<Core::BoundedText> &error) noexcept
    {
        auto &issue = m_State->offscreenDiagnostic;
        const auto *scene = ActiveScene();
        // 同一布局代也可用不同的像素范围提交. 改小超限请求属于替换, 不能用新票据确认旧范围恢复.
        const bool matches = issue && scene && request && issue->scene == scene->Id() &&
            issue->request.view == request->view && issue->request.requestRevision == request->requestRevision &&
            issue->request.renderExtent == request->renderExtent &&
            issue->request.outputExtent == request->outputExtent;
        if (scene && request && error && !submission)
        {
            if (!matches || issue->recovery != FrameRecovery::Failed)
            {
                // 两路诊断共用会话序号. 恢复只更新原记录, 再次失败时即使正文相同也要取得新号.
                issue = OffscreenDiagnostic{scene->Id(), *request, *error, FrameDocument(*this, main)};
                issue->record = ++m_State->diagnosticRecord;
            }
        }
        else if (issue && issue->recovery == FrameRecovery::Failed)
        {
            if (!matches)
            {
                issue->recovery = FrameRecovery::Superseded;
            }
            else if (submission)
            {
                issue->submission = submission;
                issue->recovery = FrameRecovery::Normal;
            }
        }
    }

    // 窗口交换和主视口匹配是两个条件. 隐藏主视口, 仅重画 UI 或离屏成功都不替代场景回执.
    void EditorSession::ReportFrameOutcome(const Renderer::View &view, FrameRecovery recovery, FrameDisplay display,
        const std::optional<Core::BoundedText> &primary, const std::optional<Core::BoundedText> &additional,
        FrameFailureSource source) noexcept
    {
        auto &state = *m_State;
        state.display = display;
        // Runtime 仅在窗口交换成功时给出票据. 正常图与安全图都合成本轮 UI, 无须主视口也发布.
        // 这里计数的是回执时已进入 ImGui 的事件. 原生消息要等 GLFW 派发才入队,
        // 因此本次计数不包含已到达窗口但尚未回调的输入.
        // 迟到的按下随派发批次补交, 各面板用当前目标首次匹配的回执时间判断归属.
        if (state.drawData && display.ticket && display.image != FrameImage::Unconfirmed &&
            (recovery == FrameRecovery::Normal || recovery == FrameRecovery::SafeUi))
        {
            // 新目标的首次交换只供预览. 后续交换先核对较早的绘制完成, 再请求本次桌面合成.
            // 无请求的普通帧不提供决定票据, 包括失焦或重入时只清理输入的布局.
            const auto ticket = state.firstDecision ? display.ticket : 0;
            const auto completed = state.renderer ? state.renderer->ObserveDecision(ticket) : std::nullopt;
            // 等待中与查询失败都没有新完成值. 只有后者需要和窗口等待失败一起向面板报告.
            state.decision = {ticket, completed.value_or(0)};
            state.decisionQueryFailed = ticket && !completed;
            state.platform.ObserveUiSwap(state.firstDecision);
        }
        auto &failure = state.frameDiagnostic;
        const auto *scene = ActiveScene();
        if (!scene || (!primary && !failure))
        {
            return;
        }
        const auto settings = view.Settings();
        const FrameSubject subject{scene->Id(), view.Id(), scene->Versions().renderContent, settings.requestRevision,
            view.CameraRevision(), view.DocumentRevision(), view.ShadowRequestRevision(), settings.preview};
        if (failure && failure->recovery == FrameRecovery::Stopped)
        {
            return;
        }
        if (primary)
        {
            const bool needsViewport = source == FrameFailureSource::Viewport;
            // 连续重试只更新处置. 首个失败的归属, 路径和票据不能被后续安全图覆盖.
            // 同一目标先后出现主图和 UI 故障时, UI 失败或恢复均不能撤下主图条件.
            if (failure && !failure->Historical() && failure->subject == subject)
            {
                failure->needsViewport |= needsViewport;
                failure->recovery = recovery == FrameRecovery::Normal ? FrameRecovery::Failed : recovery;
                if (!failure->additional)
                {
                    failure->additional = primary->View() == failure->primary.View() ? additional : primary;
                }
                return;
            }
            failure = FrameDiagnostic{*primary, additional, recovery, subject, FrameDocument(*this, view),
                needsViewport, display.ticket, ++state.diagnosticRecord};
            // 即使同轮有其它成功的候选, 也先保留失败. 下一次匹配成功时才转为历史.
            if (recovery == FrameRecovery::Normal)
            {
                failure->recovery = FrameRecovery::Failed;
            }
            return;
        }
        if (failure->Historical())
        {
            return;
        }
        if (subject.scene != failure->subject.scene || subject.view != failure->subject.view)
        {
            failure->recovery = FrameRecovery::PreviousDocument;
        }
        else if (failure->needsViewport && subject != failure->subject)
        {
            failure->recovery = FrameRecovery::Superseded;
        }
        // 纯窗口故障允许在测试图或隐藏视口时恢复. 主图故障还要有本次请求的场景色.
        else if (recovery == FrameRecovery::Normal && display.ticket &&
                 (!failure->needsViewport || display.image == FrameImage::Current))
        {
            failure->recovery = FrameRecovery::Normal;
        }
    }

    UiTextureResult EditorSession::RegisterUiTexture(RHI::Texture &texture, UiTextureImport imported)
    {
        auto &renderer = m_State->renderer;
        if (!renderer)
        {
            return Core::BoundedText("Editor UI texture registration requires an attached renderer");
        }
        return renderer->RegisterResident(texture, imported);
    }

    bool EditorSession::UnregisterUiTexture(UiTextureId id) noexcept
    {
        auto &renderer = m_State->renderer;
        return renderer && renderer->UnregisterResident(id);
    }

    void EditorSession::CompleteCursorRelease()
    {
        auto &state = *m_State;
        if (state.inputAvailable)
        {
            state.platform.ResumeInput();
        }
    }
}
