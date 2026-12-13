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
        VkSemaphore finished{}; ///< 清色或编辑器提交发信号, 由同一次呈现等待.
        VkFence acquired{}; ///< 即使等待提交未接受, 仍能观察取得信号操作完成.
        VkFence submitted{}; ///< 证明整批工作和同批信号都已完成, 包括没有入队呈现的失败路径.
        VkFence presented{}; ///< 呈现队列及呈现引擎对关联对象的引用已满足安全回收条件时发信号.
        VkCommandBuffer commands{};
        ImagePhase phase{};
        std::uint64_t ticket{}; ///< 编辑器图的 RHI 接受值. 清色和取消保留零, submission 另用于窗口退休.
        std::uint32_t imageIndex{};
        std::uint64_t submission{}; ///< 仅提交接受后设置. 失败退出时可能只有取得 fence.
    };

    /// @brief 同一代图像均借用自 swapchain. 命令池和同步对象归该代所有.
    /// @note images 与非空的 targets 表按 imageIndex 对应. slots 以 CPU 槽号索引, 两张表的长度可以不同.
    /// 旧代停止取得后仍保留图像根引用, 等待设备访问, 呈现和外部纹理引用分别结束.
    struct WindowChain
    {
        /// @brief 以数量构造两张空表, 让 MSVC Debug 的迭代器代理分配失败可由宿主工厂捕获.
        WindowChain() : images(0), targets(0) {}

        VkSwapchainKHR handle{};
        VkCommandPool pool{};
        std::vector<VkImage> images;
        std::vector<RHI::TextureHandle> targets; ///< 首次借用时按 images 计数, 每个非空项保留一个根引用.
        std::array<WindowSlot, MaxPresentationSlots> slots{};
        bool presented{}; ///< 本代曾有入队的呈现, 显式取消后须在下次取得前换代.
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
        std::uint64_t recording{}; ///< 活动取得授权的物理包, 不跨取得复用.
        RHI::CommandListHandle prepared; ///< 准备成功后持有验证列表至提交, 取消或关闭撤权. 仍须核对物理包.
        bool discard{}; ///< 仅对已准备的列表有效. 无效颜色改走宿主取消, 不提交图形包.
        bool windowPending{}; ///< 上次 Retry 是否由窗口或呈现归还造成.
        std::optional<PresentationToken> active;
        std::optional<VulkanPresentResult> shutdownPresentation; ///< 单次关闭接管的回执, 寿命独立于链.
        bool lost{}; ///< 原生 DEVICE_LOST 的停止标记, 不代表各槽已完成.
    };

    using WindowError = std::optional<HostError>;
    /// @brief 复用当前原生设备的唯一资源包装, 不触发窗口取得.
    [[nodiscard]] WindowError EnsureResourceDevice(VulkanHostState &state);

    /// @brief 活动取得只授权给同设备刚打开的物理录制. 调用方在宿主操作保护内串行推进.
    [[nodiscard]] WindowError AuthorizeEditor(VulkanHostState &, PresentationToken, RHI::CommandList &);
    /// @brief 复核已关闭的同一录制. 无效颜色也须匹配原授权, 拒绝不改变已登记的取得.
    [[nodiscard]] WindowError PrepareEditorSubmission(VulkanHostState &, PresentationToken, RHI::CommandList &, bool);
    /// @brief 消费已准备的取得. 有效图与窗口信号一次提交, 窗口失配或放弃颜色时只提交取消等待.
    /// @note 原生接受与对外回执分别记录. 返回错误时不得据零票据再次取消.
    [[nodiscard]] WindowError SubmitEditor(VulkanHostState &, PresentationToken, PresentationSubmission &);
    /// @brief 在清除 active 前撤销图像授权并释放准备引用. 不解除在途包或呈现槽的责任.
    void ReleaseEditorRecording(VulkanHostState &state) noexcept;

    /// @brief 检查宿主根引用以外的纹理持有者, 包括仍持有附件的 Framebuffer.
    /// @pre 宿主串行维护根引用. 原生视图使用者须同时持有纹理, 裸句柄本身不参与计数.
    /// @note 这里只观察 CPU 持有关系. 槽的在途责任和独立的设备引用由调用方分别检查.
    [[nodiscard]] bool HasWindowBorrowers(const WindowChain &chain) noexcept;

    /// @brief 保留操作和 VkResult. 仅明确设备丢失时锁存失效并通知 Fatal.
    [[nodiscard]] HostError VulkanFailure(VulkanHostState &state, const char *operation, VkResult result = VK_SUCCESS);
    /// @brief 保留准入与图像查询中的请求值和实得值, 数量或位掩码由操作名区分.
    [[nodiscard]] HostError VulkanFailure(VulkanHostState &state, const RHI::Vulkan::Failure &failure);
    /// @brief 当前窗口非零时按表面限制完整建链. 调用前已收拢并销毁旧链.
    /// @return 空错误也可能没有新链. 此时 rebuild 区分暂时失配与暂停.
    [[nodiscard]] WindowError BuildChain(VulkanHostState &state);
    /// @brief 释放当前代已创建的子对象及链, 保留设备时间线和最后发布的代号.
    /// @pre 调用方已确认相关原生对象可销毁且不再有外部纹理引用. 本函数不执行等待, 不分配新表.
    void DestroyChain(VulkanHostState &state) noexcept;
    /// @brief 关闭时接管活动取得并有限等待. 尚有未完成引用时保留整代.
    [[nodiscard]] WindowError DrainWindow(VulkanHostState &state);
    /// @brief 确认设备失效后逐槽核对销毁条件. 不等待时间线值, 不发布业务完成.
    /// @note 逐槽保留已核实的进度. 未全部收拢时返回错误, 调用者须保留整代供重试.
    [[nodiscard]] WindowError DrainLostWindow(VulkanHostState &state);
}
