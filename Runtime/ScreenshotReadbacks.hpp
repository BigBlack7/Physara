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
        std::size_t bytes{};
        bool opened{};
        bool issued{};
        bool accepted{};
    };

    /// @brief 候选正常图的确切生产版本. 主路的实际模式与诊断角色由 main 的来源快照给出.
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

        /// @brief 先应用来源失效和取消, 再轮询完成, 与是否取得新呈现槽无关.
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

        /// @brief 收束已 Open 的复制, 须在同一提交之后, 后继 Graphics 提交之前调用.
        void Submitted(Platform::DeviceHost &host, const ScreenshotCopy &copy, std::uint64_t ticket) noexcept;

        /// @brief 结束本次录制前被拒绝的排队项. 本轮候选间可保留其槽位置, 端点仍可复用.
        void Reject(std::size_t slot, Core::BoundedText reason) noexcept;

    private:
        static constexpr std::size_t Capacity = 3;
        using Queue = Core::JobQueue<ScreenshotJob, Editor::ScreenshotResult>;

        /// @brief 主路请求的匹配条件. 普通相机移动或输出代轮转可继续匹配同一文档和像素布局.
        struct ViewTarget
        {
            Scene::SceneId scene;
            Renderer::ViewId view;
            Renderer::ViewLayouts layouts;
            bool operator==(const ViewTarget &) const = default;
        };

        /// @brief 跨帧比较窗口及其度量代. 实际取得号等到选中窗口颜色时才记入 ScreenshotImage.
        struct WindowTarget
        {
            Platform::WindowId window;
            Platform::WindowExtent extent;
            std::uint64_t metricsRevision{};
            bool operator==(const WindowTarget &) const = default;
        };

        /// @brief staging 和完成查询一起复用. bytes 是整个已分配端点的大小, 包含较宽画布的行尾.
        struct Endpoint
        {
            RHI::StagingTextureHandle staging;
            RHI::EventQueryHandle event;
            std::size_t bytes{};
        };

        /// @brief activity.id 为零时可受理新请求. 已撤销的 GPU 请求仍由原票据占用其端点.
        struct Slot
        {
            Editor::ScreenshotActivity activity;
            std::variant<ViewTarget, WindowTarget> target = ViewTarget{};
            Endpoint endpoint;
            ScreenshotImage image;
            std::size_t rawBytes{}; ///< 接受复制后预留的紧密像素字节, CPU 作业结束并收回结果后才归还.
            std::shared_ptr<Core::ResourceCommit> commit;
            std::optional<Editor::ScreenshotPhase> discarded;
            Core::BoundedText reason;
        };

        /// @brief 只登记目标和请求身份, 实际取源和 staging 准入等到 Declare.
        void Accept(Editor::ScreenshotSource source, const std::optional<ViewTarget> &view,
                    const WindowTarget &window) noexcept;
        /// @brief 撤销仍可取消的请求. 已发复制等票据退休, 已进入文件提交的写入等待实际结果.
        void Cancel(Slot &slot, Editor::ScreenshotPhase state) noexcept;
        /// @brief 发布一次终态并释放请求额度, 已安全退休的端点可留在槽中复用.
        void Finish(Slot &slot, Editor::ScreenshotResult result) noexcept;
        void Finish(Slot &slot, Editor::ScreenshotPhase state, Core::BoundedText reason = {}) noexcept;
        /// @brief 取回文件结果并轮询实际复制. Fatal 后保留当前错误供 Runtime 在继续准备前读取.
        void Poll(Platform::DeviceHost &host) noexcept;

        /// @brief 取已退休的匹配端点或在截图额度内创建新端点. false 且无正文表示暂时忙.
        [[nodiscard]] bool PrepareEndpoint(Platform::DeviceHost &host, Slot &slot, RHI::Format format,
            Renderer::ViewExtent extent, std::size_t bytes, std::optional<Core::BoundedText> &error);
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
        std::unique_ptr<Queue> m_Jobs;
    };
}
