#pragma once

/// @file
/// @brief 宿主线程持有截图的准入, 图读取, 完成观察和 CPU 作业交接.

#include <array>
#include <optional>
#include <string_view>
#include <variant>

#include <Core/Jobs.hpp>
#include <Renderer/RenderGraph/RenderGraph.hpp>
#include <Session/FrameStatistics.hpp>

#include "ScreenshotEncoding.hpp"

namespace Physara::Renderer
{
    struct ForwardOutput;
}

namespace Physara::Runtime
{
    /// @brief 一次候选图的录制记录. Pass 回调借用本对象至该次执行结束, 重建候选时另建记录.
    /// opened 标记已越过可重建边界, issued 标记进入复制命令, accepted 来自正常图的提交回执.
    struct ScreenshotCopy
    {
        std::optional<std::size_t> slot;
        ScreenshotImage image;
        std::size_t bytes{}; ///< 有效矩形的紧密像素字节数. 正常图接受复制后才占用 CPU 额度.
        bool opened{};
        bool issued{};
        bool accepted{};
    };

    /// @brief 候选正常图的确切生产版本. main 和 presentation 只在本次声明中借用.
    /// @note main 可缺席. window 仅在 UI 实际合成时有效, 还需复查本批 File 弹层的遮挡.
    struct ScreenshotSources
    {
        const Renderer::ForwardOutput *main{};
        std::uint64_t viewGeneration{};
        Renderer::TextureId window;
        const Platform::PresentationFrame &presentation;
    };

    /// @brief 两项主 View 截图共享视口资格, 窗口截图使用独立的合成资格.
    enum class ScreenshotTarget { MainView, Window };

    /// @brief 最多三个截图请求, 端点各自按本次接受票据进行退休.
    /// @note 所有方法由宿主线程调用. 析构先取消并 join worker, 再释放对 GPU 资源的外部持有.
    class ScreenshotReadbacks final
    {
    public:
        ScreenshotReadbacks();
        ~ScreenshotReadbacks();
        /// @brief 撤销未取得提交资格的截图写入. Runtime 停止接单及发布后, 在等待任何 worker 前调用.
        /// @note 已进入提交的写入保留实际结果. worker 由析构收拢.
        void CancelPendingWrites() noexcept;
        /// @brief 分别统计活动请求, 在途复制和两份字节预算. 空闲端点仍占 staging, 编码时仍保留 CPU 额度.
        [[nodiscard]] Editor::ScreenshotCapacityStatistics Statistics() const noexcept;

        /// @brief 按值返回活动槽与被拒目标, 借出最近结果和拒因. 在下一次修改队列前结束借用.
        [[nodiscard]] Editor::ScreenshotSnapshot Snapshot() const noexcept;

        /// @brief 在呈现取得之间消费一次已核对的定位请求. 系统拒绝只更新定位诊断, 不重试或改变保存结果.
        void ShowRequestedFile() noexcept;

        /// @brief 先核对定位对象, 再结算取消和失效, 轮询已完成的工作, 最后受理本轮选择.
        /// @pre 在本轮 UI 封存和编辑生效后, 首次构图之前调用一次. 未取得呈现槽时也要推进.
        /// @note area 缺席时若窗口仍可绘制, 原主路请求失去布局依据. 窗口请求独立核对度量代.
        void Advance(Platform::DeviceHost &host, const Platform::WindowState &window, Platform::WindowId windowId,
            const Scene::Scene *scene, const Renderer::View &view, const std::optional<Renderer::ViewportRequest> &area,
            Editor::ScreenshotActions actions) noexcept;

        /// @brief 已确定目标缺少合格生产者时, 以给定原因结束该目标的全部排队请求.
        /// 暂时等待时由调用方保留队列. 已发复制或已移交的编码作业按原身份推进.
        void RejectQueued(ScreenshotTarget target, std::string_view reason) noexcept;

        /// @brief 追加至多一项图读回, 选择有来源且符合当帧端点及原始像素额度的最早请求.
        /// @pre copy 为本次候选新建. 重试保留排队项和可复用端点, 重新选择本图的来源版本.
        /// @return 暂忙项保持排队. 返回拒绝时 copy.slot 标识受影响的请求.
        /// 复制 Pass 的图存储拒绝保留原类别, 供调用方在不消费排队请求的前提下复算共享压力.
        [[nodiscard]] Renderer::GraphFailure Declare(Platform::DeviceHost &host, Renderer::RenderGraph &graph,
            const ScreenshotSources &sources, ScreenshotCopy &copy);

        /// @brief 收束已 Open 的复制, 须在本次提交尝试之后, 后继 Graphics 提交之前调用.
        /// @param ticket 此次录制实际取得的票据, 零表示未取得. 仅保活失败前缀的票据不授予文件资格.
        void Submitted(Platform::DeviceHost &host, const ScreenshotCopy &copy, std::uint64_t ticket) noexcept;

        /// @brief 结束本次录制前被拒绝的排队项. 本轮候选间可保留其槽位置, 端点仍可复用.
        void Reject(std::size_t slot, Core::BoundedText reason) noexcept;

    private:
        static constexpr std::size_t Capacity = 3;
        using Queue = Core::JobQueue<ScreenshotJob, Editor::ScreenshotResult>;

        using ViewTarget = Editor::ScreenshotView;
        using WindowTarget = Editor::ScreenshotWindow;

        /// @brief staging 和完成查询一起复用. bytes 按创建时的完整画布计, 复用较小矩形不缩减.
        struct Endpoint
        {
            RHI::StagingTextureHandle staging;
            RHI::EventQueryHandle event;
            std::size_t bytes{}; ///< 创建时的整块行距乘高度, 包含后端对每行的填充, 不含设备分配器开销.
        };

        /// @brief activity.id 为零时可受理新请求. 已撤销的 GPU 请求仍由原票据占用其端点.
        struct Slot
        {
            Editor::ScreenshotActivity activity;
            std::variant<ViewTarget, WindowTarget> target = ViewTarget{};
            Endpoint endpoint;
            ScreenshotImage image;
            std::size_t rawBytes{}; ///< 接受复制后预留的紧密像素字节, CPU 作业结束并收回结果后才归还.
            std::shared_ptr<Core::ResourceCommit> commit; ///< 作业受理后与 worker 共享, 只裁决取消与提交的先后.
            std::optional<Editor::ScreenshotPhase> discarded; ///< 已撤销结果资格, 仍需等原复制退休或取回作业.
            Core::BoundedText reason;
        };

        /// @brief 只登记目标和请求身份, 实际取源和 staging 准入等到 Declare.
        void Accept(const Editor::ScreenshotSelection &choice, const std::optional<ViewTarget> &view,
                    const WindowTarget &window) noexcept;
        /// @brief 撤销仍可取消的请求. 已发复制等票据退休, 已进入文件提交的写入等待实际结果.
        void Cancel(Slot &slot, Editor::ScreenshotPhase state) noexcept;
        /// @brief 发布一次终态并释放请求额度, 已安全退休的端点可留在槽中复用.
        void Finish(Slot &slot, Editor::ScreenshotResult result) noexcept;
        void Finish(Slot &slot, Editor::ScreenshotPhase state, Core::BoundedText reason = {}) noexcept;
        /// @brief 取回文件结果并轮询实际复制. Fatal 后保留当前错误供 Runtime 在继续准备前读取.
        void Poll(Platform::DeviceHost &host) noexcept;

        /// @brief 取已退休的匹配端点或在截图额度内创建新端点. false 且无正文表示暂时忙.
        /// @param extent 已校验非空的有效像素范围. 新端点按此尺寸规划, 复用时允许端点比它大.
        /// @param error 调用方传入空值. 布局不可用, 单块超限或设备创建失败时写入拒因.
        [[nodiscard]] bool PrepareEndpoint(Platform::DeviceHost &host, Slot &slot, RHI::Format format,
            Renderer::ViewExtent extent, std::optional<Core::BoundedText> &error);
        /// @brief 将完成且仍有效的读回复制为自持像素. 解除映射并检查成功后才排入编码队列.
        void CopyToJob(Platform::DeviceHost &host, Slot &slot) noexcept;

        std::array<Slot, Capacity> m_Slots;
        std::array<Editor::ScreenshotResult, Capacity> m_Recent;
        std::size_t m_RecentCount{};
        // 每种来源独立跟踪最后受理号, 只保存该号的失败正文. 不扩大请求槽或最近完成列表.
        std::array<Editor::ScreenshotResult, 3> m_Latest;
        std::optional<Core::BoundedText> m_Rejection;
        Editor::ScreenshotActivity m_Rejected; ///< 仅在 m_Rejection 有值时记录拒绝针对的来源或取消编号.
        std::uint64_t m_LastId{};
        std::uint64_t m_Deferred{}, m_Failed{};
        std::filesystem::path m_Directory;
        std::string m_DirectoryText;
        std::optional<Editor::ScreenshotTargets> m_Measured;
        bool m_FileMenu{}; ///< 与本次 Advance 封存的 UI 配对, 同次取得的重建继续沿用.
        Editor::ScreenshotTitle m_Title{}; ///< 本轮可选的作品名. Declare 复制到候选, 未录制的候选可撤回.
        std::filesystem::path m_ShowFile; ///< 从最近成功记录复制, 列表淘汰不影响待执行的定位. 空表示无待办.
        std::uint64_t m_Located{};
        Core::BoundedText m_LocationError;
        std::unique_ptr<Queue> m_Jobs;
    };
}
