#pragma once

/// @file
/// @brief 提交固定面板和停靠布局, 由只读快照构建字段编辑及窗口意图.
/// Workspace 持有面板展示状态和标题草稿, 会话在 UI 封存后消费编辑意图.

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <DeviceHost.hpp>

#include "Commands/EditHistory.hpp"
#include "Commands/HierarchyEdit.hpp"
#include "Commands/PhysicalEdits.hpp"
#include "Diagnostics/Panels.hpp"
#include "AssetPanel.hpp"
#include "AssetUse.hpp"
#include "DocumentPanel.hpp"
#include "ObjectFields.hpp"
#include "PanelUi.hpp"
#include "PhysicalInspector.hpp"
#include "ScenePanels.hpp"
#include "ImGui/ActivationInput.hpp"
#include "ImGui/AssetThumbnails.hpp"
#include "Session/AssetBrowser.hpp"
#include "Session/FrameStatistics.hpp"
#include "Session/RecentProjects.hpp"
#include "Session/SceneDocumentTypes.hpp"
#include "Session/ScreenshotTypes.hpp"
#include "Session/UiFrame.hpp"
#include "Viewport/ViewportGizmo.hpp"

namespace Physara::Editor::Detail
{
    struct InputClaims;
    class EditorIcons;

    /// @brief 将 View 的准备和拒绝状态转换为设置面板与 Inspector 共用的标签.
    [[nodiscard]] const char *ViewStatus(Renderer::ViewSettingReason reason) noexcept;
    [[nodiscard]] const char *ShadowStatus(Renderer::ShadowPlanReason reason) noexcept;
    [[nodiscard]] const char *ShadowFilterName(Renderer::ShadowFilter filter) noexcept;

    /// @brief 菜单及快捷键的共享动作. 主视口之前的序号索引本地面板展示状态.
    /// 从 ToggleStatistics 到 ToggleViewport 之前为底区动作, 与菜单中的展示次序无关.
    enum class ActionId : std::uint8_t
    {
        ToggleHierarchy,
        ToggleInspector,
        ToggleViewSettings,
        ToggleStatistics,
        ToggleAssets,
        ToggleLog,
        ToggleRenderGraph,
        ToggleResources,
        ToggleViewport,
        FocusViewport,
        ResetLayout,
        NewScene,
        OpenScene,
        SaveScene,
        SaveSceneAs,
        /// 关闭当前场景后工作区继续使用新空文档, 原生窗口仍由 Runtime 管理.
        CloseScene,
        ImportModel,
        DeleteSelection,
        Move,
        Rotate,
        Scale,
        WorldAxes,
        LocalAxes,
        FrameSelection,
        Undo,
        Redo
    };

    /// @brief 相机来源意图只修改 View 的实体引用, 保留该 View 已保存的导航位姿.
    struct CameraSource
    {
        std::optional<Scene::EntityId> entity; ///< 空引用选择导航相机.
    };

    /// @brief 操作和轴向仍属于会话, 触发时的选择用于阻止旧激活转交给另一目标.
    struct ToolIntent
    {
        Scene::EntityHandle target;
        GizmoSettings settings;
    };

    /// @brief 只接受原文档和主 View 的离散取景. target 为空仅表示用户明确选择了 Frame All.
    struct FramingIntent
    {
        Scene::SceneId scene;
        Renderer::ViewId view;
        std::optional<Scene::EntityHandle> target;
    };

    /// @brief 一个物理相机字段的离散提交. 值已经换成 View 请求使用的领域单位.
    /// field 由面板选取非空成员指针, Session 只合并这一字段, 其余值在应用时读取当前 View.
    struct PhysicalCameraEdit
    {
        using Field = double Renderer::PhysicalCameraRequest::*;
        Field field;
        double value;
    };

    /// @brief 保存控件确认时的文档目标和改动字段. 会话合入最新请求, 避免覆盖同批历史重放的其它设置.
    struct ShadowSettingsIntent
    {
        Scene::SceneId scene;
        Renderer::ViewId view;
        std::optional<bool> enabled; ///< 空值沿用当前开关, 显式 false 提交关闭并保留其它参数.
        std::optional<Renderer::ShadowFilter> filter;
        std::optional<std::uint32_t> edge; ///< 请求的单层边长, 单位为 texel.
        std::optional<std::uint64_t> byteBudget; ///< 控件按 MiB 显示, 交给 View 时使用字节.
    };

    /// @brief 封存 UI 后按 View 和灯身份提交这一诊断选择.
    struct ShadowDiagnosticIntent
    {
        Renderer::ViewId view;
        Renderer::ShadowDiagnostic selection;
    };

    /// @brief 路径选择携带绘制控件时的 Scene 和 View 身份. 会话应用意图时再取得其余文档字段.
    struct OpaquePathIntent
    {
        Scene::SceneId scene;
        Renderer::ViewId view;
        Renderer::OpaquePath path;
    };

    /// @brief 色散档位意图由绘制控件时的文档目标解释.
    struct DispersionQualityIntent
    {
        Scene::SceneId scene;
        Renderer::ViewId view;
        Renderer::DispersionQuality quality;
    };

    /// @brief SAO 控件按一次完整请求提交, 保留收集意图时的文档目标.
    struct AmbientOcclusionIntent
    {
        Scene::SceneId scene;
        Renderer::ViewId view;
        Renderer::AmbientOcclusionSettings settings;
    };

    /// @brief 主 View 文档中请求的透视反射档位.
    struct ReflectionIntent
    {
        Scene::SceneId scene;
        Renderer::ViewId view;
        Renderer::ReflectionQuality quality;
    };

    /// @brief 在编辑边界为同一场景和主 View 更新文档中的雾档位.
    struct HeightFogIntent
    {
        Scene::SceneId scene;
        Renderer::ViewId view;
        Renderer::HeightFogQuality quality;
    };

    /// @brief 在场景与主 View 仍匹配时提交景深请求.
    struct DepthOfFieldIntent
    {
        Scene::SceneId scene;
        Renderer::ViewId view;
        Renderer::DepthOfFieldQuality quality;
    };

    /// @brief Bloom 三项请求随同一主 View 编辑提交, 场景和 View 身份取自绘制该组控件时.
    struct BloomIntent
    {
        Scene::SceneId scene;
        Renderer::ViewId view;
        Renderer::BloomSettings settings;
    };

    /// @brief 当前主 View 的整组调色编辑, 由活动文档事务确认场景和 View 身份.
    struct ColorGradingIntent
    {
        Scene::SceneId scene;
        Renderer::ViewId view;
        Renderer::ColorGradingSettings settings;
    };

    /// @brief 接触档位与当前 View 的持久化请求一起提交.
    struct ContactShadowIntent
    {
        Scene::SceneId scene;
        Renderer::ViewId view;
        Renderer::ContactShadowQuality quality;
    };

    /// @brief 当前 UI 批次的布局及值意图. 会话封存绘制数据后消费.
    /// @note 视口图像借用当轮 ImGui 列表及字体. 编辑和窗口请求由本值持有.
    /// 相机字段意图只在本批当前文档的编辑边界消费, 先于可替换 Scene 的文件操作.
    /// object 交接对象页文字与预览. physicalEdits 保存离散操作, physicalSource 交付槽或世界的来源意图.
    struct WorkspaceFrame
    {
        std::optional<bool> screenTiming; ///< 用户本轮确认的分项采集请求.
        DiagnosticsDemand diagnostics;
        ViewportLayout viewport;
        // 工具栏和快捷键都绑定当次选择. 已开始的手势持有其自己的操作与轴空间.
        std::optional<ToolIntent> gizmo;
        ViewportImage displayStatus; ///< View Settings 的封存文字区域, 准备时随实际视口颜色绘制.
        std::optional<Renderer::SurfacePreviewRequest> surfacePreview;
        ViewportImage surfacePreviewImage; ///< 封存诊断画布, 当前颜色和状态由 UI 准备解析.
        FieldGestures gestures;
        ObjectActions object;
        std::optional<Scene::EntityHandle> selection;
        std::optional<HierarchyEdit> hierarchy; ///< 层级离散操作, 删除仍走共享动作表.
        std::optional<CameraSource> camera;
        std::optional<FramingIntent> framing;
        std::optional<PhysicalCameraEdit> physicalCamera;
        std::vector<PhysicalEdit> physicalEdits; ///< 对象离散命令派发前还须复查 Inspector 的激活记录.
        PanelUi::LineConfirmation physicalInput; ///< 确认后的草稿解析或控件范围诊断.
        std::optional<PhysicalResourceIntent> physicalSource;
        std::uint64_t cancelPhysicalSource{}; ///< 非零时只取消原来源操作, 不能沿用可复用的资产请求号.
        std::optional<Renderer::AntiAliasing> antiAliasing; ///< 持久化意图, 走主 View 文档事务.
        std::optional<OpaquePathIntent> opaquePath;
        std::optional<DispersionQualityIntent> dispersionQuality;
        std::optional<AmbientOcclusionIntent> ambientOcclusion;
        std::optional<ContactShadowIntent> contactShadows;
        std::optional<ReflectionIntent> reflections;
        std::optional<HeightFogIntent> heightFog;
        std::optional<DepthOfFieldIntent> depthOfField;
        std::optional<BloomIntent> bloom;
        std::optional<ColorGradingIntent> colorGrading;
        std::optional<Renderer::PreviewMode> preview; ///< 会话内显示意图, 不进入持久化文档或撤销历史.
        bool returnToLighting = false; ///< 同时解除阴影诊断. 普通模式选择仍只修改基础模式.
        /// 无值表示本轮未切换. false 仅关闭编辑标记, 仍可在普通受光图上点选几何.
        std::optional<bool> showOverlays;
        std::optional<ShadowSettingsIntent> shadowSettings;
        std::optional<ShadowDiagnosticIntent> shadowDiagnostic;
        std::vector<EditAction> edits;
        std::optional<Platform::SetWindowTitle> title;
        std::optional<Platform::SetWindowVSync> vsync;
        std::optional<std::uint64_t> cancelDocument; ///< 本轮看到的文件操作编号, 会话接受时再次核对资格.
        std::optional<FileIntent> file;
        /// 有值时会话要回传本轮保存的准入结果. 零表示不带覆盖许可, 非零指向待复核的同名冲突.
        /// 已命名文档直接 Save 时没有模态草稿, 只通过 file 提交.
        std::optional<std::uint64_t> saveDecision;
        std::uint64_t dismissOverwrite{}; ///< 只放弃此次同名冲突, 不取消独立的在途写入.
        // 选择目录由下一次宿主轮询前的原生对话框完成. 其余三项自持菜单选择或确认结果.
        bool pickProject{};
        std::optional<std::filesystem::path> recentProject;
        std::optional<RemoveRecent> removeRecent;
        std::optional<ProjectDecision> project;
        // 窗口处置独立于 Close Scene. 文档已换代时只报告失效, 取消则两个字段都保持默认值.
        std::optional<WindowCloseIntent> windowClose;
        bool staleWindowClose = false; ///< 对话框等待期间活动文档已替换.
        std::optional<ImportIntent> import;
        std::optional<std::uint64_t> cancelImport;
        // Assets, 打开选择器和命名框都可请求目录. 预览需求只取实际显示的资产.
        bool catalogNeeded{};
        std::optional<AssetBrowserIntent> asset;
        std::optional<ModelSource> focusAsset;
        AssetUse *use{}; ///< 借用当前工作区的交互状态, 只在布局期间使用.
        std::optional<BrowserAsset> locate;
        std::optional<PlaceModel> place;
        std::uint64_t lockPoint{}; ///< 非零时, 先复验本次落点, 再允许后台列表沿用该世界坐标.
        std::optional<Platform::LogicalPoint> sample; ///< 本轮仍需跟踪的窗口逻辑点, 缺席时撤回取样资格.
        bool manualImport{}, usingAsset{};
        /// 同轮卡片和大图的值需求. 在 ImGui 收集纹理前交给预览缓存, 文件动作在封存后才生效.
        std::vector<PreviewDemand> thumbnailDemand;
        ScreenshotActions screenshots; ///< 菜单和详情只交值意图, 会话在文档意图生效前补入本批作品名.
        bool firstDecision{}; ///< 本轮有尚未取得显示回执的可见确认目标. 多个面板共用一次合成等待.
    };

    /// @brief 本次布局及动作路由使用的只读借用. 会话在 UI 封存后才修改领域 owner.
    struct WorkspaceState
    {
        const Scene::Scene *scene;
        std::optional<Scene::EntityHandle> selection;
        const Renderer::View *view;
        EditState edits;
        const Platform::WindowSettings *window;
        const SceneDocumentStatus *document;
        const SceneImportStatus &model;
        const PhysicalResourceStatus &physicalResource;
        const std::optional<Core::BoundedText> &editError;
        const std::optional<Core::BoundedText> &fileError;
        const std::optional<Core::BoundedText> &importError;
        const std::optional<FrameDiagnostic> &frameDiagnostic;
        const std::optional<OffscreenDiagnostic> &offscreenDiagnostic;
        const FrameStatistics *statistics;
        Platform::GraphicsBackend backend;
        const FrameDisplay &display;
        bool allowActions;
        bool frozen;
        bool navigating;
        UiTextureId surfacePreviewToken;
        const Asset::AssetManager *assets;
        const AssetBrowser *assetBrowser;
        const AssetThumbnails *thumbnails;
        EditorIcons *icons; ///< CPU 会话为空. 图形会话借用当前 renderer 的图集.
        GizmoSettings gizmo;
        bool gizmoActive;
        const std::optional<Core::BoundedText> &overlayReason;
        const std::optional<Core::BoundedText> &gizmoError;
        const ScreenshotSnapshot *screenshots; ///< 仅本轮 Draw 借用. 无截图 owner 时省去该子菜单.
        bool showOverlays = true;
        // 只借看本轮列表. 文件操作和连续编辑手势都可能暂时占用项目切换入口.
        const RecentProjects *recents;
        bool projectGesture;
        std::string_view pickError; ///< 最新有效点击的拒因, 新选择或换文档时清除.
        const PlacementProbe *probe{}; ///< 仅供本轮布局借读, 可能仍是移动前的位置.
        std::optional<Platform::LogicalPoint> press, release;
        bool escape{};
        std::uint64_t metricsRevision{}; ///< 截图菜单的预计尺寸与结果列表的滚动范围须匹配本轮窗口度量.
        /// 上一轮 UI 交换回执中的 ImGui 待处理事件数. 空值表示无回执, 与已交换且无积压的零值不同.
        /// 每个面板按自己的布局判断回执是否适用, 不从最近展示的诊断或主视口图像推算.
        std::optional<int> queuedAtSwap;
        // 本轮各入口共享同一批按下. presses 的存储由平台适配持有, 不放入返回的工作区意图.
        ActivationInput activationInput; ///< 按下可晚于多轮布局才派发, 与上轮有无回执无关.
    };

    /// @brief 管理主窗口停靠和展示状态. 主视口显隐及比例由领域快照提供.
    /// @note Draw 只收集意图; ApplyShortcut 沿同一动作表和启用规则追加当轮意图.
    class Workspace final
    {
    public:
        /// @brief 在当前 ImGui 帧构建菜单, 控件及可见面板.
        /// @param window 本轮输入携带的窗口度量. 与视口使用同一逻辑尺寸和帧缓冲比例核对灯光准备.
        [[nodiscard]] WorkspaceFrame Draw(const WorkspaceState &state, const Viewport &viewport,
                                          const Platform::WindowState &window);

        /// @brief 从当轮有资格的 Press 生成动作. 会话依发布顺序调用并应用意图.
        void ApplyShortcut(const Platform::InputEvent &event, const InputClaims &claims, const WorkspaceState &state,
                           WorkspaceFrame &frame);
        /// @brief 会话借用工作区的对象输入状态, 供同轮回执或输入中断处理. 不持有 Scene 记录.
        [[nodiscard]] ObjectFields &Inspector() noexcept { return m_Object; }
        void CancelHierarchyInput() noexcept { m_ScenePanels.CancelHierarchyInput(); }
        [[nodiscard]] bool AimingModel() const noexcept { return m_Use.Aiming(); }
        void CancelAssetUse() noexcept { m_Use.Cancel(); }
        /// @brief 文档冻结, 恢复或替换时让两窗的活动输入换代, 并记录阴影页的原生消息和 ImGui 输入边界.
        void CancelPropertyInput() noexcept;
        /// @brief 同时撤销两处目录视图的按下和双击记录, 同项目内的导航状态仍保留.
        void InterruptBrowser() noexcept
        {
            m_Assets.View().Interrupt();
            m_Documents.Interrupt();
            m_Use.Cancel();
        }
        /// @brief 只在新项目提交后重置两处视图和文档草稿. 面板显隐与停靠位置仍归工作区.
        void ResetProject() noexcept
        {
            m_Assets = {};
            m_Documents = {};
            m_Use.Cancel();
        }
        /// @brief 会话核实文档后, 按本帧结果复查来源. 放弃采用只核对在途身份, 场景打开走文件意图.
        [[nodiscard]] bool AcceptsAsset(const AssetBrowser &browser, const AssetBrowserIntent &intent) const
        {
            return m_Assets.View().Accepts(browser, intent);
        }
        /// @brief 在单笔写入和重放边界记录全局字段的目标变化. 无 View 时只更新世界页.
        void ObservePropertyTargets(const Scene::Scene &scene, const Renderer::View *view) noexcept;
        void CancelVisibilityInput() noexcept { m_ScenePanels.CancelVisibilityInput(); }
        void ObserveVisibility(const Scene::Scene &scene) noexcept { m_ScenePanels.ObserveVisibility(scene); }
        /// @brief 普通工作区至少完成过一次建树或恢复. 退出时据此区分未布局和临时专注.
        [[nodiscard]] bool HasLayout() const noexcept { return m_LayoutReady; }
        /// @brief 文件模态共用快捷键门控. HasWindowClose 只覆盖提示阶段, 保存跟进另由文件操作持有.
        [[nodiscard]] bool HasFileDialog() const noexcept { return m_Documents.HasDialog(); }
        [[nodiscard]] bool HasWindowClose() const noexcept { return m_Documents.HasWindowClose(); }
        /// @brief 布局结束后交回本次保存的准入结果. 未受理的输入仍可原处修正.
        void SaveSubmitted(std::uint64_t operation, const std::optional<Core::BoundedText> &error) noexcept
        {
            m_Documents.SaveSubmitted(operation, error);
        }
        /// @brief 登记已核实的切换目标. 下次可布局时询问原文档的处置, 本次调用不替换文档.
        void ConfirmProject(Core::ProjectRoot target, SceneDocumentVersion version)
        {
            m_Documents.ConfirmProject(std::move(target), version);
        }
        /// @brief 在 UI 帧外登记关闭目标. Draw 在可交互时将选择交回会话, 不在此处操作宿主窗口.
        void RequestWindowClose(SceneDocumentVersion version) { m_Documents.RequestWindowClose(version); }
        /// @brief 保存主视口和预览同时接受时的回执. 当前通道切换或临时不可用不改写该历史值.
        void ConfirmSurfacePreview(const SurfacePreviewStatus &status) noexcept { m_SurfaceStatus = status; }

    private:
        /// @brief 菜单, 停靠恢复和首启分区共用的窗口身份. window 的 ### 后缀也是本机配置键.
        struct Panel
        {
            ActionId action;
            const char *menu;
            const char *window;
        };

        static constexpr std::array Panels{
            Panel{ActionId::ToggleHierarchy, "Hierarchy", "Hierarchy###Physara.Hierarchy"},
            Panel{ActionId::ToggleInspector, "Inspector", "Inspector###Physara.Inspector"},
            Panel{ActionId::ToggleViewSettings, "View Settings", "View Settings###Physara.ViewSettings"},
            Panel{ActionId::ToggleAssets, "Assets", "Assets###Physara.Assets"},
            Panel{ActionId::ToggleLog, "Log", "Log###Physara.Log"},
            Panel{ActionId::ToggleStatistics, "Frame Statistics", "Frame Statistics###Physara.FrameStatistics"},
            Panel{ActionId::ToggleRenderGraph, "Render Graph", "Render Graph###Physara.RenderGraph"},
            Panel{ActionId::ToggleResources, "Resources", "Resources###Physara.Resources"},
            Panel{ActionId::ToggleViewport, "Viewport", "Viewport###Physara.Viewport"}};
        static constexpr auto SurfaceWindow = "Surface Preview###Physara.SurfacePreview";

        /// @brief 在本帧入口处理上轮动作. 专注资格取自会话已应用的主视口显隐.
        void BeginLayout(const WorkspaceState &state);
        /// @brief 在已扣除上下菜单栏的逻辑宽高内首次分区或重置.
        /// @pre Draw 已确认空间足以容纳三列两行及分隔线.
        /// @param reset 为真时重新指定全部面板的去向, 否则保留可用的已有记录.
        void BuildLayout(bool reset, float width, float height);
        /// @brief 先收集主菜单和文件对话框意图. 空间不足以分区时仍可处理文件操作.
        void DrawMenus(const WorkspaceState &state, WorkspaceFrame &frame);
        /// @brief 在本轮停靠尺寸生效期间提交面板. 普通容器和专注容器只由其中一个测量主视口.
        /// @param reveal 上轮请求打开的面板, 有值且实际提交该窗口时才请求焦点.
        void DrawPanels(const WorkspaceState &state, const Viewport &viewport, const Platform::WindowState &window,
                        std::optional<ActionId> reveal, WorkspaceFrame &frame);
        /// @brief 四页的正文分组. 顺序与各页按钮一致, 划分 Inspector 和 View Settings 的归属范围.
        enum class Property : std::uint8_t
        {
            Object, Environment, Medium, Exposure, Lens, Quality, Shadows, Screen, Imaging
        };
        /// @brief 每个停靠窗口只保存自己的定位和布局观察. 两窗分开停靠时可同时绘制.
        struct PropertyWindow
        {
            Property current;
            int lastFrame = -1; ///< 上次实际提交正文的 UI 帧, 隐藏后旧输入失去资格.
            unsigned activation{}; ///< 正文控件 ID 的前缀, 隔离断续布局和重新定位前的激活.
            bool editable{};
            bool scrollToStart{}; ///< 停靠标签可能隔轮才可见, 定位只在首次真正显示时消费.
        };
        PropertyWindow m_Inspector{Property::Object}, m_Settings{Property::Exposure};
        PanelUi::RetiredActivations m_ShadowInput; ///< 普通阴影, 诊断选择和接触阴影共用. 已激活的输入由正文 ID 隔离.
        WorldInput m_World;
        std::optional<Scene::EntityHandle> m_ShotSource;
        std::optional<Property> m_Destination;
        std::size_t m_LightPage{}; ///< 渲染页的灯列表页码, 与层级选择独立.
        /// @brief 显示目标窗口并登记下轮分组. 重复定位仍保持可见, 不修改选择或编辑历史.
        void Locate(Property target, WorkspaceFrame &frame);
        /// @brief 在已展开的窗口中画页签和当前分组. request 来自本轮主视口布局, 未测得时为空.
        /// @param resetScroll 本轮显式定位, 仅将该分组的滚动位置复位一次.
        /// @return 本次确实画出对象输入时返回 true, 否则调用方负责取消未完成的对象手势.
        bool DrawProperties(PropertyWindow &panel, const WorkspaceState &state, WorkspaceFrame &frame,
                            const std::optional<Renderer::ViewportRequest> &request, bool resetScroll);
        /// @brief 收集 Render 当前分组的编辑, 为合成时才知道的图像配置留出位置.
        /// @pre state 借用当前 Scene 和主 View, group 为 Quality 至 Imaging 中的一项.
        void DrawRenderGroup(Property group, const WorkspaceState &state, bool editable, WorkspaceFrame &frame,
                             const std::optional<Renderer::ViewportRequest> &request);
        /// @brief 提供底区切换及布局动作. 专注时仍保留退出, 状态摘要和详情入口.
        void DrawLayoutBar(const WorkspaceState &state, WorkspaceFrame &frame);
        /// @brief 详情页的顺序与弹层页签一致. 每轮都从各自的快照读取正文.
        enum class Page : std::uint8_t { Scene, Frame, Capture, Window };
        /// @brief 在底栏消费本轮打开请求. 异步消息只更新摘要, 不切换已打开的页.
        void DrawFeedback(const WorkspaceState &state, WorkspaceFrame &frame);
        /// @brief 展示文件与导入的独立进度. 可恢复延后的保存草稿或重开相应入口, 取消按当前操作号提交.
        void DrawSceneFeedback(const WorkspaceState &state, WorkspaceFrame &frame);
        /// @brief 菜单和详情按槽显示活动请求, 按结束顺序显示最近结果. 两处都可按请求号取消.
        /// @param details 为真时为成功项添加定位和路径复制, 不发起新截图.
        void DrawCaptureFeedback(const WorkspaceState &state, WorkspaceFrame &frame, bool details = false);
        /// @brief 在 File 弹层内请求测量, 用上轮回传的布局展示三个出口. 本轮最终目标由宿主复查.
        void DrawScreenshots(const WorkspaceState &state, WorkspaceFrame &frame);
        Page m_Page = Page::Scene;
        std::optional<Page> m_OpenDetails; ///< 顶栏和底栏在同一弹层作用域打开指定页, 消费后清空.
        const char *m_CopyResult = nullptr; ///< 仅指向静态结果文案, 不保存剪贴板内容.
        /// @brief 展示按长度借用的诊断原文, 用户请求复制后在本页反馈读回结果.
        /// @param display 可选的缺字显示文本, 只在本次调用期间借用, 复制仍取 reason.
        /// @param capture 仅截图详情和菜单传入. 当前按钮还须匹配原输入的操作号与来源.
        /// @note 调用方为不同目标提供独立的 ID 作用域. 截图行已按原文分配作用域, 其它诊断另取正文摘要.
        /// @return Copy 是否正在接收本次激活, 供动态列表保持当前行序.
        bool Explain(const char *field, std::string_view reason, const char *caption = nullptr,
                     std::string_view display = {}, const char *button = "Copy",
                     const ScreenshotActivity *capture = nullptr);

        /// @brief 记录本轮提交的结果行, 包括裁剪区外的行. 可命中的按钮另由 CaptureButton 登记.
        struct CaptureRow
        {
            std::uint64_t id; ///< 零表示拒因行, 操作另查来源及被拒编号.
            float top; ///< 行首相对子窗口的内容坐标, 单位为逻辑像素. 换算屏幕位置时还要扣除滚动量.
            int control; ///< 行内控件共用的 ImGui 作用域, 可在旧行退出布局后复用. 不用于查找请求.
            std::string text; ///< 自持成功路径或原因原文, 用于跨帧比较. 复制仍读当前快照.
        };
        /// @brief 由交换过的布局识别输入, 包括还在 ImGui 队列中的按下. 不借用历史列表和绘制数据.
        struct CaptureButton
        {
            unsigned id{}, window{}; ///< 所属行与具体动作共同决定控件 ID. 行的原文改变时换用新的作用域.
            std::uint64_t request{}; ///< 另核完整请求号. 菜单和入队拒因没有请求号.
            ScreenshotSource source{};
            bool choice{}, focused{};
            float left{}, top{}, right{}, bottom{}; ///< 与子窗口裁剪区相交后的屏幕范围.
            ActivationTime since; ///< 同一目标连续可用的起点. 鼠标看命中范围, 导航看焦点.
            /// @brief 核对动作及所属入口和请求. 位置与焦点只用于认领按下, 不参与后续身份比较.
            [[nodiscard]] bool Matches(const CaptureButton &other) const noexcept
            {
                return id == other.id && window == other.window && request == other.request &&
                       source == other.source && choice == other.choice;
            }
        };
        /// @brief 按下首次入队或被消费时绑定的值副本. 按钮 ID 为零时不允许激活截图操作.
        struct CapturePress
        {
            std::uint32_t event{}; ///< ImGui 输入事件序号, 跨帧取回原按下时使用, 与截图请求号无关.
            CaptureButton button;
            ScreenshotTargets targets; ///< 菜单按下时的展示值, 释放时交 Runtime 复查.
        };
        /// @brief 一次布局的可操作范围和列表行序. 只有收到窗口交换回执的布局能认领新按下.
        struct CaptureLayout
        {
            std::vector<CaptureButton> buttons;
            ScreenshotTargets targets;
            std::vector<CaptureRow> rows; ///< 最多三条最近结果, 三条未解决问题和一条拒因.
            unsigned list{}, menu{}; ///< 反馈列表和截图子菜单的窗口 ID, 对应入口未绘制时为零.
            float scrollY{}, contentHeight{}; ///< 子窗口开始时采用的偏移和内容高度, 单位为逻辑像素. 仅 list 非零时有效.
            std::uint64_t metricsRevision{}; ///< 客户区度量变化后不把旧滚动范围移到新布局.
            /// @brief 在结果子窗口当前行首登记本轮布局. shown 为最近一次已交换的布局, 本轮只读.
            /// @param pinned 为真时只延续原行序中正文未变的记录, 为假时按快照顺序补齐尚未登记的行.
            /// @return 重复行或无法延续的固定行返回空值. 否则调用方用返回值为整行配对 PushID 和 PopID, 零有效.
            [[nodiscard]] std::optional<int> BeginRow(const CaptureLayout &shown, std::uint64_t id,
                                                      std::string_view text, bool pinned);
            /// @brief 本次交换成为输入依据. 目标, 位置和焦点与前一次分开比较.
            void PresentedAfter(const CaptureLayout &prior, ActivationTime swap) noexcept;
            /// @brief 从原按下位置或本布局的导航焦点取得值副本. 空白区域不授予操作.
            [[nodiscard]] CapturePress Hit(std::uint32_t event, bool mouse, float x, float y,
                                           const ActivationInput &input) const noexcept;
            /// @brief 用当前可交互的入口及记录判断旧手势能否继续.
            [[nodiscard]] bool Retains(const CapturePress &press) const noexcept;
        };
        /// @brief 每次布局前按原事件序号绑定主键和导航确认, 不消费或重新派发 ImGui 事件.
        void BeginCaptureInput(const WorkspaceState &state);
        /// @brief 判断是否为同一列表保留行序和滚动范围, 包括尚未派发到控件的按下.
        /// @param list 反馈子窗口的非零 ID. 主键释放当轮仍需用原行序核对按钮.
        [[nodiscard]] bool CaptureListHeld(unsigned list) const noexcept;
        /// @brief 为连续显示的同一列表保留原命中范围. 度量变化或入口中断后由 ImGui 自然布局.
        /// @pre 在与目标 BeginChild 相同的父窗口和 ID 栈中紧邻它调用, child 传入相同的子窗口名.
        /// @note 滚轮, 导航或滚动条已有输入时不回写旧偏移. 目标是否仍可操作由 CaptureActivation 另行核对.
        void PrepareCaptureScroll(const WorkspaceState &state, const char *child);
        /// @brief 紧随控件提交调用. 登记可操作范围, 仅原按下仍匹配时返回本轮操作的来源.
        [[nodiscard]] const CapturePress *CaptureActivation(bool pressed, const ScreenshotActivity &entry,
                                                            bool choice = false);
        CaptureLayout m_CaptureDrawn, m_CaptureShown; ///< 本轮收集的候选布局和最近一次确认交换的布局.
        bool m_CaptureScrollInput{}; ///< 最近交换后列表收到滚动目标或滚动条操作, 不能恢复交换时的旧偏移.
        std::vector<CapturePress> m_QueuedCapture; ///< 尚待 ImGui 消费且仍有对应入口的按下, 不保存事件指针.
        CapturePress m_CaptureMouse, m_CaptureKey; ///< 主键可跨轮保留至释放, 导航只取本轮确认.
        std::uint32_t m_CaptureFirst{}, m_CaptureCount{}; ///< 上轮剩余事件的序号范围, 包含未命中控件的按下.

        /// @brief 场景或帧详情中按住的字段及所属诊断组. 只保留身份和随滚动移动的内容坐标.
        struct FeedbackAnchor
        {
            unsigned field{}; ///< 在当前 ID 栈中取得的字段键. Copy 按钮的最终 ID 还包含正文摘要.
            float top{}; ///< 操作行相对详情子窗口的内容坐标, 单位为 ImGui 逻辑像素.
            std::uint64_t record{}; ///< 帧故障记录号或场景详情中的分组键, 零表示无分组.
            float groupTop{}; ///< record 非零时记录所属诊断组标题的内容坐标.
        };
        /// @brief 在 Scene 或 Frame 的正文子窗口内使用. 析构前须提交本页全部内容, 以便结算滚动范围.
        class FeedbackLayout;
        /// @brief 绘制详情时取走上一轮的锚点. 仅本轮仍活动的正文按钮可以续存位置.
        FeedbackAnchor m_FeedbackAnchor;

        /// @brief 分列窗口交接, View 接受与首错的原始目标. 查看历史不改变图像输入资格.
        void DrawFrameFeedback(const WorkspaceState &state);
        /// @brief 在当前可见容器内测量工具栏后的画布, 将绘制借用交给当轮会话封存.
        void DrawViewport(const WorkspaceState &state, const Viewport &viewport, bool allowEdits, WorkspaceFrame &frame);
        /// @brief 工具栏和窄栏弹层共用的选择器. 两项宽度按逻辑像素传入, 工具切换保留轴空间.
        void DrawTransformTools(const WorkspaceState &state, WorkspaceFrame &frame,
                                float operationWidth, float toolWidth);
        /// @brief 明示切换到导航的影响. 聚焦需要当前选择, 全景允许空目标, 位姿由会话在封存后求解.
        void DrawFraming(const WorkspaceState &state, bool enabled, WorkspaceFrame &frame);
        /// @brief 在视口弹层内解释最近一次窗口交接. 本帧实际颜色由封存后的独立摘要说明.
        static void DrawViewportGuide(const WorkspaceState &state);
        /// @brief 名称只作展示, 同名实体由当前场景内的文档 ID 区分.
        static void DrawSelectionName(const WorkspaceState &state);
        /// @brief 判断在指定专注状态下是否跳过普通面板. 临时不提交窗口不产生显隐编辑.
        /// @param focused 本轮绘制传实际容器状态, 连续动作判断传前一动作留下的目标状态.
        [[nodiscard]] bool Suppressed(ActionId action, bool focused) const noexcept;
        /// @brief 解除目标区的折叠并登记下一轮要聚焦的面板.
        void Reveal(ActionId action);
        /// @brief 用户主动收起和空间不足都会暂停底区内容. 放大窗口只解除后者.
        [[nodiscard]] bool BottomFolded() const noexcept { return m_BottomClosed || m_FoldBottom; }

        bool m_LayoutReady = false;
        bool m_ResetLayout = false;
        bool m_FocusRequested = false; ///< 已消费动作的目标状态, 供同批后续动作判断. 布局开始时才切换容器.
        bool m_Focused = false; ///< 当前使用临时视口容器, 与原生窗口的输入焦点无关.
        // 仅在尺寸分类切换或重置时重算临时折叠, 使用户在窄窗中也能重新展开面板.
        bool m_Narrow = false;
        bool m_Compact = false;
        bool m_FoldLeft = false;
        bool m_FoldBottom = false;
        bool m_BottomClosed = false; ///< 用户收起整个底区, 跨尺寸分类和专注往返保留.
        std::optional<ActionId> m_Reveal; ///< 普通面板下次可见时消费, 同轮最后一次打开决定焦点.

        /// @brief 普通面板取本地显隐值, 主视口的显隐改动通过编辑历史提交.
        [[nodiscard]] bool Visible(ActionId action, EditState edits) const noexcept;
        void SetVisible(ActionId action, bool visible, WorkspaceFrame &frame);
        /// @brief 菜单与快捷键共用文档冻结, 文件忙和手势占用条件.
        /// @return 可用时返回空指针, 否则返回可直接显示的静态原因. 领域动作仍由会话复验.
        [[nodiscard]] static const char *DisabledReason(ActionId action, const WorkspaceState &state) noexcept;
        void Activate(ActionId action, const WorkspaceState &state, WorkspaceFrame &frame);
        /// @brief 在刚绘制的禁用文件入口接住按下, 防止松手时误触已恢复或相邻的菜单项.
        /// @pre 依赖 ImGui 的上一项, 紧跟该入口调用, 先于提示或下一控件.
        static void BlockDisabledFilePress();
        /// @brief 借用当前项目和最近列表绘制 File 菜单的项目区. 重开场景仍经过文档确认入口.
        void DrawProjects(const WorkspaceState &state, WorkspaceFrame &frame);
        /// @brief 绘制文件, 编辑及面板入口. 窗口参数另向宿主提交, 预览只交出本帧的采样需求.
        void DrawActions(const WorkspaceState &state, WorkspaceFrame &frame);
        void DrawWindowMenu(const WorkspaceState &state, WorkspaceFrame &frame);
        void DrawSurfacePreview(const WorkspaceState &state, WorkspaceFrame &frame);

        std::array<bool, static_cast<std::size_t>(ActionId::ToggleViewport)> m_Visible{true, true, true};
        DiagnosticsPanels m_Diagnostics;
        ScenePanels m_ScenePanels;
        ObjectFields m_Object;
        DocumentPanel m_Documents;
        AssetPanel m_Assets;
        AssetUse m_Use;
        /// @brief 控件激活期间保留 UTF-8 草稿. 退出编辑后重新从宿主快照取值.
        std::array<char, Platform::MaxWindowTitleBytes + 1> m_TitleDraft{};
        bool m_TitleEditing = false;
        bool m_SurfaceVisible = false;
        float m_PreviewZoom = 1.f;
        ImVec2 m_PreviewPan{0.5f, 0.5f};
        bool m_PreviewLegend{};
        /// 前者为最近合法的组合, 后者允许暂存单端已确认但整组越界的值. 两者都只属于此工作区.
        Renderer::PreviewRange m_PreviewRange, m_RangeInput;
        std::optional<Core::BoundedText> m_RangeError;
        int m_SurfaceChannel = 0; ///< ImGui combo 的序号与固定预览通道顺序一致.
        int m_SurfaceMip = 0; ///< 当前用户选择. 由实际渲染矩形校验, 尺寸变化时保留请求.
        int m_EnvironmentFace{}, m_ShadowCascade{};
        std::optional<SurfacePreviewStatus> m_SurfaceStatus;
    };
}
