#pragma once

/// @file
/// @brief Runtime 面向编辑器发布的只读统计值. 借用只覆盖同一次 EditorSession::Advance.
/// 宿主轮次, 场景提交和 GPU 查询各自推进. 同屏出现的最近值可能属于不同帧, 配对时须核对来源.

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <memory>

#include <GraphicsStatistics.hpp>
#include <Presentation.hpp>
#include <Renderer/Paths/Forward.hpp>
#include <Renderer/Prepare/ViewPreparation.hpp>
#include <Renderer/RenderGraph/GraphResourcePool.hpp>

#include "Diagnostics.hpp"
#include "UiFrame.hpp"

namespace Physara::Editor
{
    /// @brief 本轮有限事件等待的原因. SlotBusy 表示轮询完候选槽仍忙, WindowPending 表示等待取得或重建.
    /// UploadPending 已经取得过槽. 这些等待与本次实际呈现调用的耗时分开统计.
    enum class HostWaitKind : std::size_t { Pacing, SlotBusy, Suspended, UploadPending, WindowPending, Count };

    /// @brief 本轮取得与各等待类别的最近样本. 所有时间均为 CPU 单调秒.
    struct HostIterationStatistics
    {
        struct Wait
        {
            std::uint64_t sequence{};
            double seconds{};
        };

        std::uint64_t sequence{}, slotBusyRounds{};
        std::size_t slotCapacity = Platform::MaxPresentationSlots;
        HostWaitKind acquisition = HostWaitKind::Suspended;
        std::array<Wait, static_cast<std::size_t>(HostWaitKind::Count)> latestWait;
    };

    /// @brief 等待, 顺延及失败由各池的原操作更新. inFlight 涵盖仅供退休的工作.
    struct OperationPoolStatistics
    {
        std::size_t capacity{}, inFlight{};
        std::uint64_t skipped{}, failed{};
    };

    /// @brief 截图请求占用与两份独立的逻辑像素容量. GPU 在途是请求占用的一部分.
    struct ScreenshotCapacityStatistics
    {
        OperationPoolStatistics requests;
        std::size_t gpuInFlight{}, stagingBytes{}, rawBytes{}, byteBudget{};
    };

    /// @brief 标识一次正常场景的完整提交. 基础预览请求与实际阴影诊断各有标识.
    /// 路径, 显示设置和两个布局均来自已接受的颜色. 计时器按值保留这份身份, 查询完成时仍归原票据.
    struct SceneFrameIdentity
    {
        std::uint64_t submission;
        Scene::SceneId scene;
        Renderer::ViewId view;
        /// 两个版本分别来自场景静态内容和本条记录对应的 View 文档请求.
        std::uint64_t contentRevision;
        std::uint64_t viewRevision;
        Renderer::PreviewMode preview;
        /// 渲染和显示布局各含整张画布尺寸及相机在其中实际使用的像素矩形.
        Renderer::ViewImageLayout render;
        Renderer::ViewImageLayout displayLayout;
        Renderer::DisplaySettings display;
        std::uint64_t shaderGeneration{}; ///< 此票据实际使用的程序代, 后续准备轮可独立推进.
        std::uint32_t directionalCascades{}; ///< 当前颜色若为级联诊断则交付实际级数.
        std::optional<Renderer::LocalShadowSelection> localShadow; ///< 当前颜色查询的局部灯.
        Renderer::OpaquePath opaquePath = Renderer::OpaquePath::Forward; ///< 该票据实际接受的不透明策略.
    };

    /// @brief 当前场景图的 CPU 单调时长, 单位为秒. 工作合计取 ui 到 graphDeclare 五项.
    /// ui 包括编辑器推进和本次图前 UI 准备. uiAdvance 是其中的子区间, submit 独立统计.
    /// scenePreparation 截止于候选构图前, graphCompile 只覆盖 CompileRenderGraph.
    /// graphDeclare 包含构图, 资源声明及 Seal. graphExecute 只覆盖 ExecuteRenderGraph.
    struct FrameCpuSeconds
    {
        double ui{};
        double scenePreparation{};
        double graphCompile{};
        double graphExecute{};
        double graphDeclare{};
        double submit{}; ///< 对应票据的 SubmitPresentation 调用耗时, 允许为零. 不含提交准备和交换.
        double uiAdvance{}; ///< ui 中的 EditorSession::Advance 子区间, 含编辑事务和 DrawData 封存.
    };

    /// @brief 一路实际完成的裁剪及其输出确认, 暂停或无匹配布局不产生裁剪记录.
    struct ViewCullingStatistics
    {
        Renderer::ViewId view;
        double seconds{};
        std::size_t primitiveCandidates{}, visiblePrimitives{};
        std::size_t lightCandidates{}, visibleLights{};
        bool accepted{};
        double prepareSeconds{}, drawBuildSeconds{}; ///< 所属场景准备区间的子区间, prepare 包含裁剪.
    };

    /// @brief 单个 arena 的容量和历史峰值以字节计, growths 累计该槽存续期间成功扩容的次数.
    struct FrameArenaStatistics
    {
        std::size_t capacity{}, highWater{}, growths{};
    };

    /// @brief 按对应阶段统计的 Forward 写入笔数与载荷字节数.
    struct ForwardUploadStatistics
    {
        std::size_t writes{}, bytes{};
    };

    /// @brief 一次共享提取及各 View 的裁剪. 上传按已执行的图写入分类, 原生总量在外层记录.
    struct ScenePreparationStatistics
    {
        std::size_t slot{};
        std::uint64_t structureRevision{};
        Renderer::SceneExtractionStatistics extraction;
        Renderer::ForwardEncodingCounts encodings;
        std::array<ViewCullingStatistics, Renderer::ForwardViewCount> views;
        /// 三项合计本图所有存活 View 的 Forward 写入. drawUploads 包含实例块和间接参数, 单位为笔和字节.
        ForwardUploadStatistics staticUploads, viewUploads, drawUploads, uiGeometry;
        /// 封存前两路合计的原始需求. 各来源的写入只计最终计划中的存活写 Pass.
        ForwardUploadStatistics uploadDemand;
        /// @brief 四项均包含在 viewUploads 内. 记录参数, 格头, 有限索引及全局局部灯的原始和完整写入量.
        struct FroxelBytes
        {
            std::size_t useful{}, written{};
        };
        std::array<std::array<FroxelBytes, 4>, Renderer::ForwardViewCount> froxelWrites{};
        FrameArenaStatistics payload, graph;
        std::array<Renderer::DrawArrayUsage, Renderer::ForwardViewCount> opaqueDraws;
    };

    /// @brief 一路 View 最近一次正常接受的场景及其阴影工作. work 缺席表示该颜色没有消费阴影.
    struct AcceptedViewShadows
    {
        Renderer::ViewId view;
        Scene::SceneId scene;
        std::uint64_t submission;
        std::optional<Renderer::RenderedShadows> work;
    };

    /// @brief 某路普通颜色接受的接触工作. 准备中的请求及诊断不替换该条事实.
    struct AcceptedViewContactShadows
    {
        Renderer::ViewId view;
        Scene::SceneId scene;
        Renderer::RenderedContactShadows frame;
        [[nodiscard]] std::uint32_t TracePasses() const noexcept { return frame.receipt.work ? 1u : 0u; }
    };

    /// @brief 当前 Froxel 请求的副本. 上传失败时仍保留 CPU 规划和所属输入身份.
    struct ViewFroxelStatistics
    {
        Renderer::ViewId view;
        /// 三项分别标识布局请求, View 相机和 View 文档代. 场景内容和场景相机代保存在 plan.
        std::uint64_t layoutRevision{}, cameraRevision{}, documentRevision{};
        Renderer::ViewSettingReason viewReason;
        Renderer::FroxelStatus status;
        Renderer::FroxelPreparationStatistics plan;
        std::optional<Core::BoundedText> deliveryFailure;
        std::uint64_t sequence{}; ///< 取得本次准备的宿主轮次, 即使没有构图也可确定.
    };

    /// @brief CPU 区间, 原生计数与存活 Pass 数属于整图. forward 的表面, 灯及两个几何 Pass 的计数属于 source.view.
    /// 两路都接受时选主视口为 source, 仅附加路接受时选该路. 每路裁剪与接受情况在 preparation.views 中.
    /// 提交后未交换仍可有场景快照. 只有尝试交换时才有耗时, 实际成功由 presented 表示.
    struct SceneFrameStatistics
    {
        SceneFrameIdentity source;
        FrameCpuSeconds cpu;
        RHI::GraphicsOperationCounts native;
        RHI::GraphicsUploadStorage uploadStorage;
        Renderer::ForwardWorkCounts forward;
        Renderer::ForwardResidencyCounts residency;
        std::size_t livePasses;
        bool presented;
        std::optional<double> presentWaitSeconds;
        GpuIntervalState gpu;
        ScenePreparationStatistics preparation;
        Renderer::OpaqueWorkStatistics opaque; ///< 所选 View 的存活工作.
        std::uint64_t graph{}, sequence{}, attempt{};
        std::optional<ViewFroxelStatistics> froxels; ///< 该 View 的同轮准备, 独立于后继请求.
    };

    /// @brief GPU 区间由后续帧观察, 始终附带当时的图身份, 响应延迟不计入区间.
    struct SceneGpuInterval
    {
        SceneFrameIdentity source;
        double seconds;
    };

    /// @brief 最近编译结果的有界摘要. 安全图与失败前缀可以有提交身份, 不覆盖正常场景快照.
    struct GraphFrameSummary
    {
        /// generation 沿用构图时分配的身份. submission 为零表示尚无提交票据, 非零时再由 accepted 区分接受和前缀.
        std::uint64_t generation{}, plannedBytes{}, submission{};
        std::size_t declared{}, live{}, imports{}, exports{}, slots{};
        std::uint64_t nativeTextures{}, nativeBuffers{}; ///< 此图执行区间内实际新建的原生存储数.
        bool safeUi{}, accepted{};
        std::uint64_t sequence{}, attempt{};
        bool safeComposition{}, main{}, offscreen{}, swapped{};
    };

    /// @brief 记录录制前拒绝的位置和性质. 同轮缩小候选时保留原尝试身份.
    enum class GraphAdmissionStage : std::uint8_t { Reserve, Declare, Attachments, Seal, Compile, Upload, Pool };
    enum class GraphAdmissionStatus : std::uint8_t { Rejected, Capacity, Waiting };

    /// @brief 某宿主轮次中的一次尝试. 预留失败时尚未构图, generation 为零.
    struct GraphAttemptIdentity
    {
        std::uint64_t sequence{}, attempt{}, generation{};
        bool operator==(const GraphAttemptIdentity &) const = default;
    };

    /// @brief 独立于最近编译和图明细. 重建成功时仍可定位发生过的准入拒绝.
    struct GraphAdmissionRejection
    {
        GraphAttemptIdentity source;
        GraphAdmissionStage stage;
        GraphAdmissionStatus status;
        Core::BoundedText reason;
    };

    /// @brief 保留原候选和仅撤去预览的实际对照. admitted 只确认录制前准入, 提交票据单独记录.
    struct GraphPreviewComparison
    {
        GraphAdmissionRejection withPreview;
        GraphAttemptIdentity withoutPreview;
        std::optional<GraphAdmissionRejection> comparisonFailure;
        std::uint64_t submission{};
        bool admitted{};
    };

    /// @brief 一路 View 最近完成的 CPU 阴影准备. 包含当前布局原因, 与场景接受票据无关.
    struct ViewShadowStatistics
    {
        Renderer::ViewId view;
        std::uint64_t layoutRevision; ///< 本次像素布局的请求代. 普通阴影与诊断的请求代另见 plan.requestRevision.
        std::uint64_t sceneCameraRevision; ///< 场景相机可独立于光源及几何内容换代.
        std::uint64_t documentRevision; ///< 包含导航相机, 相机引用及两种阴影请求. 仅切诊断不推进此代.
        Renderer::ViewSettingReason viewReason;
        Renderer::ShadowPlanStatistics plan;
    };

    /// @brief 主视图本轮可见行的准备明细. 只复制逻辑区域, 不跨帧持有计划中的投射物和指针.
    struct LightInspection
    {
        /// @brief 一个请求目标的准备结果. 有行才可解释其可见性, 未请求的灯不在表中.
        struct Row
        {
            Scene::EntityHandle light;
            bool visible{}; ///< 是否在这一轮主视图的可见灯表中, 与影图是否分配分开判断.
            Renderer::ShadowPlanReason reason = Renderer::ShadowPlanReason::ViewUnavailable;
            Renderer::ShadowGroupBudget budget{}; ///< 拒绝时的评估, 不从整轮结束后的层余额反推.
            std::array<Renderer::ShadowRegion, Renderer::MaxShadowSubviews> regions{};
            std::uint32_t count{}; ///< 逻辑区域的有效前缀长度, 按组内子视图顺序排列.
        };

        Renderer::ViewId view;
        Renderer::ShadowPlanStatistics plan; ///< 与 rows 对应的同轮上限, 层跨度和版本.
        Renderer::ShadowPlanningLimits limits; ///< 冻结的设备和规划输入, 与作者请求及合并后的上限分开.
        std::uint64_t documentRevision{}, layoutRevision{}, sequence{};
        Renderer::PreviewMode preview{};
        std::uint64_t cameraRevision{}, sceneCameraRevision{};
        std::optional<Scene::EntityHandle> camera;
        Renderer::ViewExtent renderExtent, outputExtent;
        std::array<Row, DiagnosticsDemand::LightsPerPage + 1> rows{};
        std::size_t count{}; ///< 合并同灯后的有效行数. 仅查询总额时为零.
    };

    /// @brief 最近正常受光提交使用的紧排查询层. sampling 为空表示该票据没有使用影图.
    /// @note source 标记原图, 与当前准备轮次无关. 层表只记录绑定的灯, 不能据此还原当时的全场实体.
    struct AcceptedLightInspection
    {
        SceneFrameIdentity source;
        std::optional<Renderer::ShadowHistorySampling> sampling;
    };

    /// @brief 拒绝发生时同图要交付的出口. 预览和附加 View 退出时, 普通窗口不能替它们确认恢复.
    struct UploadTarget
    {
        /// image 指主窗口需要的画面. 主视口隐藏时仍可能有同图的离屏生产者.
        FrameImage image = FrameImage::NoViewport;
        std::optional<FrameSubject> offscreen;
        std::optional<Renderer::SurfacePreviewRequest> preview;
        bool operator==(const UploadTarget &) const = default;
    };

    /// @brief 独立于日志环的原始请求和恢复证据. 记录号只在当前会话有效.
    /// origin 属于原操作. ticket 只标记当时已知的提交, recoveredTicket 单独记录后继窗口回执.
    /// 编译报告按需共享不可变正文, 不保留后台作业或任何设备资源.
    struct DiagnosticIssue
    {
        GraphAttemptIdentity origin;
        FrameSubject subject;
        Core::BoundedText reason;
        std::optional<Core::BoundedText> additional;
        std::uint64_t id{}, ticket{}, request{}, active{}, resolvedRequest{}, resolvedGeneration{}, recoveredTicket{};
        Renderer::ShaderFailureKey shaderKey;
        UploadTarget upload;
        std::shared_ptr<const Shader::CompilationReport> report;
        std::optional<RHI::GraphicsUploadStorage> storage;
        std::optional<std::int32_t> nativeResult;
        std::uint64_t chunk{};
        /// waiting 记录原拒绝性质, 恢复后仍可保留. withdrawn 表示键已离开需求, 不证明已修复.
        bool waiting{}, superseded{}, stopped{}, reduced{}, withdrawn{};

        /// @brief 判断是否仍占用当前问题提示. 退出提示的记录可能只是被替换或已缩减, 恢复票据另查.
        [[nodiscard]] bool Current() const noexcept
        {
            return !superseded && !recoveredTicket && !reduced && !resolvedGeneration && !withdrawn;
        }
    };

    /// @brief 场景, 计时, 图准入和灯光准备分别发布. 当前准备可先于首次场景提交出现.
    /// 读取 CPU 规划时按各路自身的 Scene 和 View 定位, latestScene 带此前被接受的提交身份.
    struct FrameStatistics
    {
        bool screenTiming{}; ///< 当前是否为屏幕效果新建采样, 已提交的结果可在关闭后到达.
        std::optional<SceneFrameStatistics> latestScene;
        std::optional<DiagnosticIssue> uploadIssue, presentIssue, shaderIssue;
        std::optional<SceneGpuInterval> latestGpu;
        /// 本轮已就绪的全部整图区间, 与 latestGpu 的最大票据选择独立.
        std::array<std::optional<SceneGpuInterval>, Platform::MaxPresentationSlots> resolvedGpu;
        HostIterationStatistics host;
        std::optional<Platform::PresentationResult> latestPresent; ///< 最近一次呈现尝试, 含安全 UI 和失败结果.
        OperationPoolStatistics wholeTimers, passTimers, picks;
        ScreenshotCapacityStatistics screenshots;
        DiagnosticsPresentationStatistics diagnostics;
        DiagnosticHistory history;
        std::optional<Core::DiagnosticSnapshot> log;
        std::optional<Core::BoundedText> logFailure;
        /// 依次为最近成功采样和最近采到的已发布场景. 同图可共用, 任一均可能落后于摘要.
        std::shared_ptr<const GraphDetails> graphDetails, sampledScene;
        GraphAttemptIdentity latestAttempt; ///< 即使未编译成功也可区分本轮和最近成功编译.
        std::optional<GraphFrameSummary> lastWindowGraph; ///< 只随真实交换更新.
        bool graphDetailsUnavailable{};
        // 准备按实际可见需求复制. 受光查询随普通主路颜色发布, 诊断不替换它.
        std::optional<LightInspection> light;
        std::optional<AcceptedLightInspection> acceptedLight;
        std::optional<GraphFrameSummary> latestGraph;
        // 本次窗口取得内的最近拒绝和最近一组预览对照. 两者各带尝试身份, 与 latestGraph 可以来自不同候选.
        std::optional<GraphAdmissionRejection> graphRejection;
        std::optional<GraphPreviewComparison> previewComparison;
        Renderer::GraphPoolStatistics graphPool;
        std::optional<Core::BoundedText> graphPressure;
        Renderer::ForwardResidencyBudget residencyBudget;
        std::uint64_t residencySequence{}; ///< 当前驻留账本的准备轮次, 独立于旧场景票据.
        Renderer::ShaderPreparationStatistics shader;
        Shader::ReloadStatistics shaderCpu;
        std::array<std::optional<ViewShadowStatistics>, 2> shadows; ///< 主 View 和本轮附加 View 的当前规划.
        std::array<std::optional<ViewFroxelStatistics>, Renderer::ForwardViewCount> froxels;
        /// 主 View 及最近选定的附加 View 各自的接受事实. 缺席表示该 View 尚未接受正常场景色.
        std::array<std::optional<AcceptedViewShadows>, Renderer::ForwardViewCount> acceptedShadows;
        std::array<std::optional<AcceptedViewContactShadows>, Renderer::ForwardViewCount> acceptedContactShadows;
    };
}
