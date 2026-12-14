#include "VulkanHostInternal.hpp"

/// @file
/// @brief 根据当前 surface 能力建立完整一代. 设备与交换链图像的寿命由窗口宿主统一管理.
/// 图像按驱动返回的下标借用. 命令和同步存储按 CPU 槽分配, 两者的数量和复用顺序相互独立.

#include <algorithm>
#include <bit>
#include <limits>

namespace Physara::Platform::Detail
{
    /// @brief 固定范围优先. 自由范围按表面上下限钳制本次协商的窗口像素尺寸, 零范围保持暂停.
    static VkExtent2D ChooseExtent(const VkSurfaceCapabilitiesKHR &caps, WindowExtent pixels)
    {
        if (caps.currentExtent.width != (std::numeric_limits<std::uint32_t>::max)())
        {
            return caps.currentExtent;
        }
        return {std::clamp(pixels.width, caps.minImageExtent.width, caps.maxImageExtent.width),
                std::clamp(pixels.height, caps.minImageExtent.height, caps.maxImageExtent.height)};
    }

    /// @brief 按真实表面限制选择直连格式和呈现参数, 不把逻辑槽数当成交换链图像数.
    /// @note 首次建链和后续换代共用此检查. 返回能力缺项时仍由宿主按所处阶段决定如何处理.
    static WindowError DescribeChain(VulkanHostState &state, WindowExtent pixels, VkSwapchainCreateInfoKHR &desc)
    {
        const auto &adapter = state.adapter;
        const auto &window = adapter.window;
        if (auto failure = RHI::Vulkan::CheckWindow(adapter))
        {
            return VulkanFailure(state, *failure);
        }
        // 刷新后仍须由已经创建队列的那个族呈现. 其他族支持不允许当前设备原地换队列.
        if (!window.presentation[state.info.family])
        {
            return VulkanFailure(state, RHI::Vulkan::Failure::Unsupported(
                "Selected queue family no longer supports the surface"));
        }
        const auto &caps = window.capabilities;
        if (!caps.supportedCompositeAlpha)
        {
            return VulkanFailure(state, RHI::Vulkan::Failure::Unsupported("surface.supportedCompositeAlpha"));
        }
        if (!caps.maxImageArrayLayers)
        {
            return VulkanFailure(state, RHI::Vulkan::Failure::Unsupported(
                "surface.maxImageArrayLayers", 1, caps.maxImageArrayLayers));
        }
        if (!(caps.currentTransform & caps.supportedTransforms))
        {
            const auto required = static_cast<VkSurfaceTransformFlagsKHR>(caps.currentTransform);
            return VulkanFailure(state, RHI::Vulkan::Failure::Unsupported(
                "surface.currentTransform", required, caps.supportedTransforms));
        }
        if (std::ranges::find(window.modes, VK_PRESENT_MODE_FIFO_KHR) == window.modes.end())
        {
            return VulkanFailure(state, RHI::Vulkan::Failure::Unsupported("surface.presentModes.FIFO"));
        }
        desc.surface = state.surface;
        // 槽数是期望的并行容量. maxImageCount 为零表示表面没有公布数量上限.
        desc.minImageCount = (std::max)(caps.minImageCount, static_cast<std::uint32_t>(state.slotCount));
        if (caps.maxImageCount)
        {
            desc.minImageCount = (std::min)(desc.minImageCount, caps.maxImageCount);
        }
        desc.imageFormat = VK_FORMAT_R8G8B8A8_SRGB;
        desc.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
        desc.imageExtent = ChooseExtent(caps, pixels);
        desc.imageArrayLayers = 1;
        desc.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
                          VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        desc.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        desc.preTransform = caps.currentTransform;
        // 不透明是最低位. 不支持时选取实际提供的最低位, 不自行拼接多个枚举.
        desc.compositeAlpha = static_cast<VkCompositeAlphaFlagBitsKHR>(
            1u << std::countr_zero(caps.supportedCompositeAlpha));
        desc.presentMode = VK_PRESENT_MODE_FIFO_KHR;
        if (desc.imageExtent.width && desc.imageExtent.height)
        {
            // surface 允许这些用途还不够. 同一格式和实际尺寸还要满足设备侧的组合用途与附件混合限制.
            const auto result = RHI::Vulkan::InspectImage(adapter, {
                .format = RHI::Format::SRGBA8_UNORM, .usage = desc.imageUsage,
                .width = desc.imageExtent.width, .height = desc.imageExtent.height, .blend = true});
            if (const auto *failure = std::get_if<RHI::Vulkan::Failure>(&result))
            {
                return VulkanFailure(state, *failure);
            }
        }
        return {};
    }

    /// @brief 驱动失败时输出参数未必有效. 仅将已成功取得的对象登记到槽.
    static WindowError PrepareSlot(VulkanHostState &state, WindowSlot &slot)
    {
        // 二进制信号分别连接取得和呈现. 三个 fence 独立记录取得, 整批提交和呈现的结束.
        const auto device = state.device.device;
        VkSemaphoreCreateInfo semaphoreInfo{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        for (auto *target : {&slot.available, &slot.finished})
        {
            VkSemaphore semaphore{};
            const auto status = state.device.createSemaphore(device, &semaphoreInfo, nullptr, &semaphore);
            if (status != VK_SUCCESS)
            {
                return VulkanFailure(state, "vkCreateSemaphore(binary)", status);
            }
            *target = semaphore;
        }
        VkFenceCreateInfo fenceInfo{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        for (auto *target : {&slot.acquired, &slot.submitted, &slot.presented})
        {
            VkFence fence{};
            const auto status = state.dispatch.createFence(device, &fenceInfo, nullptr, &fence);
            if (status != VK_SUCCESS)
            {
                return VulkanFailure(state, "vkCreateFence", status);
            }
            *target = fence;
        }
        VkCommandBufferAllocateInfo allocation{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        allocation.commandPool = state.chain.pool;
        allocation.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        allocation.commandBufferCount = 1;
        const auto status = state.dispatch.allocate(device, &allocation, &slot.commands);
        if (status != VK_SUCCESS)
        {
            return VulkanFailure(state, "vkAllocateCommandBuffers", status);
        }
        return {};
    }

    /// @brief 枚举驱动实际借出的图像并建立整代命令存储. 不接受部分枚举.
    static WindowError PrepareChain(VulkanHostState &state, std::uint32_t minimum)
    {
        auto &chain = state.chain;
        const auto &device = state.device;
        std::uint32_t count{};
        auto status = device.swapchainImages(device.device, chain.handle, &count, nullptr);
        if (status != VK_SUCCESS || count < minimum)
        {
            return VulkanFailure(state, "vkGetSwapchainImagesKHR(count)", status);
        }
        // 请求值只是下限. 此后所有图像下标都解释为这次完整枚举的下标.
        chain.images.resize(count);
        status = device.swapchainImages(device.device, chain.handle, &count, chain.images.data());
        if (status != VK_SUCCESS || count != chain.images.size())
        {
            return VulkanFailure(state, "vkGetSwapchainImagesKHR", status);
        }

        VkCommandPoolCreateInfo pool{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        pool.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        pool.queueFamilyIndex = state.info.family;
        VkCommandPool handle{};
        status = state.dispatch.createPool(device.device, &pool, nullptr, &handle);
        if (status != VK_SUCCESS)
        {
            return VulkanFailure(state, "vkCreateCommandPool", status);
        }
        chain.pool = handle;
        for (std::size_t i = 0; i < state.slotCount; ++i)
        {
            if (auto failure = PrepareSlot(state, chain.slots[i]))
            {
                return failure;
            }
        }
        return {};
    }

    bool HasWindowBorrowers(const WindowChain &chain) noexcept
    {
        // 宿主保留每个包装的一份引用. 直接观察计数, 不复制句柄或改变最后释放发生的线程.
        for (const auto &target : chain.targets)
        {
            if (target && target->GetRefCount() > 1)
            {
                return true;
            }
        }
        return false;
    }

    void DestroyChain(VulkanHostState &state) noexcept
    {
        // 首建中断时可能只有部分槽创建成功. 池统一释放命令缓冲, 链内图像随交换链销毁.
        auto &chain = state.chain;
        const auto device = state.device.device;
        if (chain.pool)
        {
            state.dispatch.destroyPool(device, chain.pool, nullptr);
        }
        for (const auto &slot : chain.slots)
        {
            for (const auto fence : {slot.presented, slot.submitted, slot.acquired})
            {
                if (fence)
                {
                    state.dispatch.destroyFence(device, fence, nullptr);
                }
            }
            for (const auto semaphore : {slot.finished, slot.available})
            {
                if (semaphore)
                {
                    state.device.destroySemaphore(device, semaphore, nullptr);
                }
            }
        }
        // 重建在此释放纹理缓存的视图. 关闭可能已为核对设备引用而清空此表.
        // 借用的 VkImage 随交换链释放, 不单独销毁.
        chain.targets.clear();
        if (chain.handle)
        {
            state.device.destroySwapchain(device, chain.handle, nullptr);
        }
        // 原地复位. 保留空表的容量供下一代使用, 避免在 noexcept 清理路径创建新的迭代器代理.
        // 当前模式属于已建成的这一代. 请求和拒绝原因属于窗口, 跨重建保留.
        state.host.windowSettings.fifo = false;
        chain.handle = {};
        chain.pool = {};
        chain.images.clear();
        chain.slots = {};
        chain.presented = false;
        chain.rebuild = false;
        // 清空当前可用范围, 保留上次代号. 下次成功发布不能让旧凭据重新命中.
        state.info.imageCount = 0;
        state.info.extentPixels = {};
    }

    WindowError BuildChain(VulkanHostState &state)
    {
        // WSI 调用可同步派发窗口消息. 协商和发布必须使用同一份值, 不能跨调用借用累积器.
        const auto window = state.host.input.Window();
        if (!window.Renderable())
        {
            return {};
        }
        auto &info = state.info;
        if (info.generation == (std::numeric_limits<std::uint64_t>::max)())
        {
            return VulkanFailure(state, "Swapchain generation exhausted");
        }
        // 创建候选时已查询一次. 暂停恢复或重建只更新窗口事实, 不重新选设备.
        if (state.host.stage != HostStage::RhiCreation)
        {
            RHI::Vulkan::RefreshSurface(state.adapter, state.loader, state.instance);
        }
        VkSwapchainCreateInfoKHR desc{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
        if (auto failure = DescribeChain(state, window.framebufferSizePixels, desc))
        {
            return failure;
        }
        if (!desc.imageExtent.width || !desc.imageExtent.height)
        {
            return {};
        }
        // 旧代已释放, oldSwapchain 保持为空. 创建期间再次失配时留给下一取得边界重查.
        // 暂时过期不否定设备能力, 其它创建错误则保留实际 VkResult 交给宿主.
        VkSwapchainKHR chain{};
        const auto status = state.device.createSwapchain(state.device.device, &desc, nullptr, &chain);
        if (status == VK_ERROR_OUT_OF_DATE_KHR)
        {
            state.chain.rebuild = true;
            return {};
        }
        if (status != VK_SUCCESS)
        {
            return VulkanFailure(state, "vkCreateSwapchainKHR", status);
        }
        state.chain.handle = chain;
        if (auto failure = PrepareChain(state, desc.minImageCount))
        {
            DestroyChain(state);
            return failure;
        }
        // 配套对象齐全后一次发布. 用协商前的像素快照识别后续变化, 固定或钳制后的实际范围仅描述图像.
        info.requestedPixels = window.framebufferSizePixels;
        info.extentPixels = {desc.imageExtent.width, desc.imageExtent.height};
        info.requestedImages = desc.minImageCount;
        info.imageCount = static_cast<std::uint32_t>(state.chain.images.size());
        info.mode = desc.presentMode;
        // 只有整代创建成功才得到原生模式. 不从创建请求或窗口同步意图推算它.
        state.host.windowSettings.fifo = info.mode == VK_PRESENT_MODE_FIFO_KHR;
        ++info.generation;
        return {};
    }
}
