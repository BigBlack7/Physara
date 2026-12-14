#pragma once

/// @file
/// @brief Platform 内部的原生 Vulkan 窗口入口. 取得后可按需借用 RHI 目标, 呈现责任仍归宿主.

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <variant>

#include <Vulkan.hpp>

#include "DeviceHost.hpp"

namespace Physara::Platform::Detail
{
    struct VulkanHostState;

    /// @brief 活动窗口的设备和交换链事实. imageCount 非零表示有完整的链, 仍可能暂停或等待旧代退休.
    /// @note generation 只在发布整代时递增. submitted 和 completed 属于窗口时间线, 包含宿主取消工作.
    /// 数值跨代延续. 产品使用独立的 RHI 票据确认图的接受, 两条时间线均不能证明呈现退休.
    struct VulkanWindowInfo
    {
        WindowId identity;
        VkPhysicalDeviceProperties properties{};
        std::uint32_t candidate{}; ///< 选定设备在本次物理设备枚举中的原下标, 不随交换链重建改变.
        std::uint32_t family = VK_QUEUE_FAMILY_IGNORED; ///< 选择前没有族索引, 不能将默认值当作族 0.
        RHI::Vulkan::SwapchainMaintenance maintenance{};
        WindowExtent requestedPixels; ///< 用于判定窗口变化的 framebuffer 像素尺寸.
        WindowExtent extentPixels; ///< 当前交换链图像尺寸, 受原生表面限制.
        std::uint32_t requestedImages{}; ///< 创建时要求的最少图像数. 实际枚举数量另见 imageCount.
        std::uint32_t imageCount{};
        VkPresentModeKHR mode{};
        std::uint64_t generation{};
        std::uint64_t submitted{};
        std::uint64_t completed{};
    };

    /// @brief 单次取得快照. 真实图像下标与 CPU 槽号相互独立, 宿主按 token 查回本次取得.
    /// @note 复制快照不增加操作次数. suboptimal 仍是成功取得, 须先提交或取消, 再处理重建.
    struct VulkanFrame
    {
        PresentationToken token;
        WindowExtent extentPixels;
        std::uint32_t imageIndex{};
        bool suboptimal{};
    };

    /// @brief 仅 attempted 时结果和 CPU 秒区间有效. 呈现出错也保留已接受的提交值.
    /// @note waitSeconds 只测量本次原生调用, 不表示 GPU 完成或图像已显示.
    struct VulkanPresentResult
    {
        PresentationToken token{}; ///< 关联窗口, 槽, 交换链代和取得号.
        std::uint32_t imageIndex{}; ///< 本次实际尝试的原生图像下标.
        std::uint64_t ticket{}; ///< 编辑器路径为 RHI 票据, 独立清色为窗口提交号. 按 token 和 imageIndex 核对本次尝试.
        bool attempted{};
        VkResult result = VK_NOT_READY;
        double waitSeconds{};
    };

    /// @brief 同一次取得对应的直接资源设备和窗口纹理. 两个句柄均持有引用, 取得凭据仍由宿主核对.
    /// @note 仅在该次取得允许访问时使用目标. 提交或取消后即使保留引用, 也不能据此再次访问图像.
    struct VulkanTarget
    {
        RHI::DeviceHandle device; ///< 可创建独立资源, 最后引用会影响宿主关闭.
        RHI::TextureHandle texture; ///< 对应实际 imageIndex, 只允许颜色附件和传输用途.
    };

    /// @brief 独占窗口, 实例, 逻辑设备与交换链. 主线程创建, 同线程串行使用并关闭.
    /// @note 一次至多交付一个 CPU 取得. 提交与取消二选一, 正常提交后调用 Present.
    /// 调用方先显式 Shutdown 至 IsStopped, 不得在待收拢时丢弃宿主.
    class VulkanDeviceHost final
    {
    public:
        using CreateResult = std::variant<std::unique_ptr<VulkanDeviceHost>, HostError>;
        using AcquireResult = std::variant<VulkanFrame, PresentationStatus, HostError>;

        /// @brief 使用无客户端 API 的窗口和 FIFO 呈现. GL 调试与交换区间参数不参与 Vulkan 协商.
        /// @pre 进程主线程调用, diagnostics 的寿命覆盖宿主.
        /// @note 内部独立窗口可按需借图. 经产品工厂选择 Vulkan 时, 在第一次取得前即建立验证设备.
        /// @return 成功时独占窗口和设备, 暂停时可尚无交换链. 创建失败返回自持错误并回滚已取得的对象.
        [[nodiscard]] static CreateResult Create(const HostDesc &desc, Core::Diagnostics &diagnostics) noexcept;
        ~VulkanDeviceHost();

        VulkanDeviceHost(const VulkanDeviceHost &) = delete;
        VulkanDeviceHost &operator=(const VulkanDeviceHost &) = delete;

        /// @brief 所属线程在就绪且无活动调用时借用, 其它情况返回空. 跨操作保存观察值须复制.
        [[nodiscard]] const VulkanWindowInfo *Info() const noexcept;
        /// @brief 发布自上次轮询以来的输入. 事件视图借用至下次接受轮询或开始关闭.
        [[nodiscard]] DeviceHost::PollResult PollEvents() noexcept;
        /// @brief 按有限正秒等待并累积事件, 不发布新批次, 也不使上次事件视图失效.
        [[nodiscard]] std::optional<HostError> WaitForEvents(double timeoutSeconds) noexcept;

        /// @brief 按创建时的槽范围请求一次取得. 不能在同一宿主上同时保有两个活动凭据.
        /// @return 只有 VulkanFrame 需要交还. Suspended 表示窗口暂停, Retry 表示本次没有可交付的图像.
        /// @note 两种状态都可在处理事件后重试. 原生取得成功但交付前发现窗口失配时, 宿主已接管取消.
        /// 槽或凭据拒绝不改变原取得, 原生操作故障交给 Shutdown 收拢.
        [[nodiscard]] AcquireResult BeginPresentation(std::size_t slotIndex) noexcept;
        /// @brief 只为活动且未提交的取得按需包装本代实际图像. 重复调用共享纹理, 不重复取得.
        /// @return 过期或阶段错误的凭据不消费当前取得. 装配故障后由 Shutdown 接管未结束的取得.
        /// @note 纹理和附件的外部引用会延迟重建. 关闭前还须收回设备及所有自有资源.
        [[nodiscard]] std::variant<VulkanTarget, HostError> BorrowTarget(PresentationToken token) noexcept;
        /// @brief 完整清色并交回 Present 布局. 非零票据只表示提交已接受, 此后应使用同一 token 呈现.
        /// @return 零且 error 为空表示已按窗口变化改走取消. 返回零并带错误时按拒绝或故障处理.
        [[nodiscard]] std::uint64_t SubmitClear(PresentationToken token, std::optional<HostError> &error) noexcept;
        /// @brief 一次呈现已提交的图像. 结果只说明本次尝试, 安全退休由宿主另行观察.
        /// @note error 为空也要检查 result. OUT_OF_DATE 不表示呈现成功, SUBOPTIMAL 仍可用, 两者均安排重建.
        /// 实际调用后凭据失效, 不得重交或再取消.
        [[nodiscard]] VulkanPresentResult Present(PresentationToken token, std::optional<HostError> &error) noexcept;
        /// @brief 接管未提交的取得. 返回成功后凭据失效, 图像可能仍在等待归还.
        [[nodiscard]] std::optional<HostError> CancelPresentation(PresentationToken token) noexcept;

        /// @brief 停止新取得并有限收拢. RhiDrainPending 或仍未停止的错误须保留宿主并重试.
        /// @note 设备可用时由宿主取消未提交的取得或接管已提交的呈现. 失效后只检查原生销毁条件.
        /// 已交还图像仍可能有外部引用. 即使返回首错也应检查 IsStopped, 未停止时须保留宿主和诊断对象.
        [[nodiscard]] std::optional<HostError> Shutdown() noexcept;
        /// @brief 仅关闭接管已提交取得并实际尝试呈现时有值. 关闭重试不覆盖, 停止后仍可按值读取.
        /// @note 在所属线程且无活动操作时查询. 呈现结果独立于关闭是否成功.
        [[nodiscard]] std::optional<VulkanPresentResult> ShutdownPresentation() const noexcept;
        [[nodiscard]] bool IsStopped() const noexcept;

    private:
        friend class Physara::Platform::DeviceHost;
        explicit VulkanDeviceHost(Core::Diagnostics &diagnostics);
        std::unique_ptr<VulkanHostState> m_State;
    };
}
