#pragma once

/// @file
/// @brief 编排一次窗口取得. 正常图与安全 UI 图独立编译, 共用设备预算和宿主提交协议.
/// Main 调度帧槽, 输入和退出. Renderer 与 Editor 各自持有场景声明及 UI 请求.

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <variant>

#include <Core/Diagnostics.hpp>
#include <Core/FrameArena.hpp>
#include <DeviceHost.hpp>
#include <Renderer/Paths/Forward.hpp>
#include <Renderer/RenderGraph/GraphCompiler.hpp>
#include <Session/EditorSession.hpp>

#include "FrameStatistics.hpp"

namespace Physara::Runtime
{
    inline constexpr std::size_t FrameSlotCount = Platform::MaxPresentationSlots;

    /// @brief 保存本次帧候选的图编译能力和预算. Options 引用的格式表及边界状态表只在本对象存活期间有效.
    class EditorGraphProfile final
    {
    public:
        /// @pre 在就绪宿主的 owner 线程构造. sceneViews 为本次候选的场景视图数, 有场景时才追加结构化 UAV 和数组 image 能力.
        /// @param shadowBytes 当前声明的阴影数组字节, 用于准入与设备能力选择.
        /// @param coreGBuffer 任一 View 声明了核心输出时, 追加两种二维格式并为四路颜色写入设置图编译上限.
        /// @param depthHierarchy 本次候选声明 R32F 层级时, 登记同一二维格式的渲染与采样能力.
        /// @param ambientOcclusion 任一选中 View 声明了 SAO 时, 为求值与过滤登记 R16F 附件能力.
        /// @param contactShadows 任一选中 View 声明了短射线追踪时, 登记 R8 可见性附件能力.
        /// @param taa 任一选中 View 声明了稳定颜色解析时, 登记双颜色输出及整数标记能力.
        /// @param depthOfField 任一选中 View 声明了景深合成时, 登记两个二维 FP32 格式和三路颜色写入能力.
        /// @param modelAssets 即使无场景色, 也为模型候选的页和表提供图编译能力.
        /// @param selectionCoverage 主路已声明选中覆盖时, 为其登记二维 R8_UNORM 能力.
        EditorGraphProfile(const Platform::DeviceHost &host, std::size_t sceneViews, bool diagnostic,
                           std::uint64_t shadowBytes = 0, bool coreGBuffer = false, bool depthHierarchy = false,
                           bool ambientOcclusion = false, bool contactShadows = false, bool taa = false,
                           bool depthOfField = false, bool modelAssets = false, bool selectionCoverage = false);
        EditorGraphProfile(const EditorGraphProfile &) = delete;
        EditorGraphProfile &operator=(const EditorGraphProfile &) = delete;

        [[nodiscard]] const Renderer::GraphCompileOptions &Options() const noexcept { return m_Options; }

    private:
        // 核心附件、影图和 R32F 层级按需要登记. 二维 R32F 与 R32_UINT 各自共用图形和存储能力行.
        std::array<Renderer::GraphTextureSupport, 19> m_Textures{};
        // 前两项也供缓冲使用. 其余按需容纳深度采样的复合状态和窗口 Present.
        std::array<RHI::ResourceStates, 4> m_States{RHI::ResourceStates::Common, RHI::ResourceStates::ShaderResource};
        Renderer::GraphCompileOptions m_Options;
    };

    /// @brief 一份有界的帧内存储. 按宿主授予的槽号选择, 与交换链返回的图像下标无关.
    /// @note Vulkan 渲染时间线完成后可以解除短期引用. 再次取得仍须由宿主确认呈现同步对象可用.
    /// Scene, 各路 View 和 Forward 独立于两份 arena, 图重试继续使用冻结记录.
    struct FrameSlot
    {
        Renderer::SceneFrameStorage sceneFrame; ///< 在输入边界合并索引, 仅在同槽 Ready 后更新快照.
        Renderer::ViewWork mainView; ///< 本轮主 View 的独立索引区间.
        Renderer::ViewWork offscreenView; ///< 只在本轮有附加请求时准备.
        Renderer::ForwardFrame forward; ///< 版本引用保留到该槽实际完成, 上传字节借用止于录制结束.
        Core::FrameArena arena;
        Core::FrameArena graphArena; ///< 图析构回退不影响 UI/上传载荷.
        Editor::FrameSlotUiFrameBindings bindings;
        bool discardRecording = false; ///< 确认从未提交的窗口录制, 返回主循环后释放列表.
        std::uint64_t lastSubmission = 0; ///< 本次取得的接受票据, 0 表示本轮尚未提交; 非零不代表颜色有效.
        std::size_t diagnosticUploadBytes = 0; ///< 以字节计. 完成或确认弃包后归还诊断上传额度.
    };

    /// @brief 调用方借出本轮的 View 及其像素请求, 以 ShaderRead 导出这路显示色.
    /// @note RenderFrame 在返回前写回 reason 和 submission. 非零票据关联刚发布给该 View 的颜色.
    /// 零票据时仍可用 LastAcceptedOutput 取得该 View 先前的颜色, 首次接受前该值为空.
    struct OffscreenViewRequest
    {
        Renderer::View &view;
        std::optional<Renderer::ViewportRequest> layout;
        Renderer::ViewSettingReason reason = Renderer::ViewSettingReason::LayoutPending;
        std::uint64_t submission{};
    };

    /// @brief 当前输入的事务已结算, 将增量同步合并到所有槽后确认消费.
    /// @pre editor 已装配活动 Scene, slots 包含本 Runtime 的全部帧槽.
    void CollectSceneChanges(Editor::EditorSession &editor, std::span<FrameSlot, FrameSlotCount> slots) noexcept;

    /// @brief Rendered/SafeUi 包括接受后因窗口变化跳过交换, 不表示 GPU 已完成.
    /// Cancelled 可持有失败前缀票据; UploadPending 已归还无录制取得.
    enum class FrameStatus
    {
        Rendered,
        SafeUi,
        Cancelled,
        UploadPending
    };

    /// @brief 从 next 起有界轮询各槽. 只对 Retry 换槽, 取得成功才推进 next. WindowPending 留到下一轮.
    /// @note 挂起时仍须进入宿主, 使 Vulkan 在不取得新图像时也能推进取消归还和呈现退休.
    [[nodiscard]] Platform::DeviceHost::PresentationAcquire
        AcquireFrame(Platform::DeviceHost &host, std::size_t &next);

    /// @brief 在录制外推进一次原生预算, 有本帧计划时在复核源修订后发布, 再交付只读统计.
    /// @param hasFramePlan 本轮已取得呈现槽并收齐可规划 View 的需求时为真. 槽忙或暂停时为假, 只推进预热.
    /// @pre 允许发布时, 各路尚未冻结本帧的程序表. 最后一次原生准备返回后再轮询已到达的文件通知.
    void AdvanceFrameShaders(Platform::DeviceHost &host, Renderer::ForwardRenderer &forward,
        FrameStatistics &statistics, Shader::SourceReload *reload, std::optional<Shader::Failure> startupFailure,
        bool hasFramePlan) noexcept;

    class PickReadbacks;
    class ScreenshotReadbacks;
    class Benchmark;

    /// @brief 从封存 UI 推进一次取得. Open 前容量拒绝时可去掉预览并依次准入单路场景, 最后可独立提交安全 UI.
    /// @pre slot 对应 presentation 的安全取得, commands 来自同一宿主且无活动录制.
    /// editorFrame 来自本轮尚未失效的 Advance, editor 已装配 Scene 文档.
    /// remainingDiagnosticBytes 已扣除其它槽的在途额度.
    /// @param editorSeconds 产生 editorFrame 的 Advance 实测秒数. 与本次 UI 准备时间共同归入 UI 阶段.
    /// @param statistics 此宿主的查询及统计 owner. 只在 View 接受本次场景输出后发布场景统计.
    /// @param graphPool 此设备会话共用的池. 本轮的正常候选和独立安全 UI 各按自己的编译计划准入.
    /// @param offscreenRequests 当前配置额外接受一路, 身份须与主 View 不同. 请求对象和 View 借用至返回.
    /// @param reload 可选开发源会话, 在原生准备前和候选切换前读取通知和当前请求.
    /// @param picks 持有跨帧的读回槽. 空指针时本次图不接收拾取请求.
    /// @param screenshots 可选宿主截图 owner, 仅借用至本次取得结算.
    /// @param benchmark 显式测量时借用. 当前正常主 View 发布后交给它核对交换与入样资格.
    /// 未发布主 View 的轮次由调用者另行结算, 不用上次接受的快照推进计数.
    /// @return 正常或可恢复状态; 文本错误表示必须退出, 未证明完成的工作仍归 RHI/宿主收拢.
    /// 若 slot.discardRecording 为真, 宿主已接管取消, 主循环须释放未提交列表并另建下一份录制.
    /// @note 准备值和图的 CPU 借用在返回前结束, 已发 GPU 引用由原物理包保活.
    [[nodiscard]] std::variant<FrameStatus, Core::BoundedText> RenderFrame(
        Platform::DeviceHost &host, Editor::EditorSession &editor, Renderer::View &view,
        Renderer::ForwardRenderer &forward,
        const Editor::EditorFrame &editorFrame, const Platform::PresentationFrame &presentation, FrameSlot &slot,
        std::size_t remainingDiagnosticBytes, RHI::CommandList &commands, Core::Diagnostics &diagnostics,
        FrameStatistics &statistics, Renderer::GraphResourcePool &graphPool, double editorSeconds,
        std::span<OffscreenViewRequest> offscreenRequests = {}, Shader::SourceReload *reload = nullptr,
        std::optional<Shader::Failure> startupShaderFailure = {}, PickReadbacks *picks = nullptr,
        ScreenshotReadbacks *screenshots = nullptr, Benchmark *benchmark = nullptr);
}
