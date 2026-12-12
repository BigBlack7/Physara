#pragma once

/// @file
/// @brief 窗口设备的私有分发与寿命记录. 链管理和提交协议共用同一份槽及所有权事实.

#include <array>
#include <vector>

#include "VulkanDeviceHost.hpp"
#include "DeviceHostInternal.hpp"

namespace Physara::Platform::Detail
{
    /// @brief 仅绑定当前逻辑设备的窗口命令与同步入口.
    struct WindowDispatch
    {
        PFN_vkCreateFence createFence{};
        PFN_vkDestroyFence destroyFence{};
        PFN_vkResetFences resetFences{};
        PFN_vkWaitForFences waitFences{};
        PFN_vkQueueWaitIdle waitQueue{}; ///< 仅在提交本身报告设备丢失时确认可能在途的队列访问.
        PFN_vkCreateCommandPool createPool{};
        PFN_vkDestroyCommandPool destroyPool{};
        PFN_vkAllocateCommandBuffers allocate{};
        PFN_vkResetCommandBuffer reset{};
        PFN_vkBeginCommandBuffer begin{};
        PFN_vkEndCommandBuffer end{};
        PFN_vkCmdClearColorImage clear{};
    };

    /// @brief 一个槽从取得到可回收的阶段. 正常操作中 Acquired 和 Submitted 对应 active.
    /// @note Presented 表示呈现等待已入队, 即使原生返回过期也可能处于该阶段.
    /// 失效退出先撤销 active, 再按残留阶段判断每个槽可能仍被哪些原生操作使用.
    enum class ImagePhase
    {
        Free,
        Acquired,
        Submitted,
        Releasing, ///< 取消或未入队的失败, 只在所有访问结束后显式释放.
        Presented, ///< 已交还取得, 还须观察呈现 fence.
        RetireWithChain, ///< 对象已满足销毁条件, 只能随整代销毁, 不作为成功归还或空闲槽.
        Uncertain ///< 原生操作是否入队不明. submission 为零时出错的是提交, 非零时出错的是呈现.
    };

    /// @brief 一个有界 CPU 槽的原生存储. 图像下标来自本次取得, 与上次使用此槽的图像无关.
    /// @note 各 fence 重置后仍可能没有绑定操作. 按阶段和 submission 选择需要观察的完成条件.
    struct WindowSlot
    {
        VkSemaphore available{}; ///< 取得时发信号, 正常提交或取消提交等待一次.
        VkSemaphore finished{}; ///< 仅清色提交发信号, 由同一次呈现等待.
        VkFence acquired{}; ///< 即使等待提交未接受, 仍能观察取得信号操作完成.
        VkFence submitted{}; ///< 证明整批工作和同批信号都已完成, 包括没有入队呈现的失败路径.
        VkFence presented{}; ///< 呈现队列及呈现引擎对关联对象的引用已满足安全回收条件时发信号.
        VkCommandBuffer commands{};
        ImagePhase phase{};
        std::uint32_t imageIndex{};
        std::uint64_t submission{}; ///< 仅提交接受后设置. 失败退出时可能只有取得 fence.
    };

    /// @brief 同一代图像均借用自 swapchain. 命令池和同步对象归该代所有.
    struct WindowChain
    {
        VkSwapchainKHR handle{};
        VkCommandPool pool{};
        std::vector<VkImage> images;
        std::array<WindowSlot, MaxPresentationSlots> slots{};
        bool rebuild{}; ///< 禁止该代新取得, 不撤销已经交付的图像或呈现责任.
    };

    /// @brief 宿主持有实例, surface, 设备和链. 物理设备, 队列和链内图像是借用句柄.
    /// @note host 为窗口回调提供稳定地址. 清除 active 只结束调用方权限, 槽仍记录在途责任.
    struct VulkanHostState
    {
        explicit VulkanHostState(Core::Diagnostics &diagnostics) : host(diagnostics) {}

        DeviceHostState host;
        RHI::Vulkan::Loader loader{};
        VkInstance instance{};
        PFN_vkDestroyInstance destroyInstance{};
        VkSurfaceKHR surface{};
        PFN_vkDestroySurfaceKHR destroySurface{};
        RHI::Vulkan::Adapter adapter;
        RHI::Vulkan::CreatedDevice device;
        WindowDispatch dispatch;
        VkSemaphore timeline{}; ///< 同一逻辑设备跨交换链代共用的单队列时间线.
        WindowChain chain;
        VulkanWindowInfo info;
        std::size_t slotCount{};
        std::uint64_t acquisition{};
        std::optional<PresentationToken> active;
        std::optional<VulkanPresentResult> shutdownPresentation; ///< 单次关闭接管的回执, 寿命独立于链.
        bool lost{}; ///< 原生 DEVICE_LOST 的停止标记, 不代表各槽已完成.
    };

    using WindowError = std::optional<HostError>;

    /// @brief 保留操作和 VkResult. 仅明确设备丢失时锁存失效并通知 Fatal.
    [[nodiscard]] HostError VulkanFailure(VulkanHostState &state, const char *operation, VkResult result = VK_SUCCESS);
    /// @brief 保留准入与图像查询中的请求值和实得值, 数量或位掩码由操作名区分.
    [[nodiscard]] HostError VulkanFailure(VulkanHostState &state, const RHI::Vulkan::Failure &failure);
    /// @brief 当前窗口非零时按表面限制完整建链. 调用前已收拢并销毁旧链.
    /// @return 空错误也可能没有新链. 此时 rebuild 区分暂时失配与暂停.
    [[nodiscard]] WindowError BuildChain(VulkanHostState &state);
    /// @brief 释放当前代已创建的子对象及链, 保留设备时间线和最后发布的代号.
    /// @pre 调用方负责确认相关原生对象可销毁, 本函数不执行等待.
    void DestroyChain(VulkanHostState &state) noexcept;
    /// @brief 关闭时接管活动取得并有限等待. 尚有未完成引用时保留整代.
    [[nodiscard]] WindowError DrainWindow(VulkanHostState &state);
    /// @brief 确认设备失效后逐槽核对销毁条件. 不等待时间线值, 不发布业务完成.
    /// @note 逐槽保留已核实的进度. 未全部收拢时返回错误, 调用者须保留整代供重试.
    [[nodiscard]] WindowError DrainLostWindow(VulkanHostState &state);
}
