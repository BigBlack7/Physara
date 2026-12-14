#include "../Vulkan.hpp"

/// @file
/// @brief 按全局, 实例和设备三层解析入口. 将物理设备查询与可选的窗口查询保存在同一候选中.
/// 请求通过复核后才组装原生创建链, 设备交付前的清理仍由创建方负责.
/// 在判定支持条件处标出能力缺项. 解析, 枚举或创建中断保留原操作的错误, 不在 RHI 内选择替代设备.

#include <algorithm>
#include <bit>
#include <cstring>

#include "Dispatch.hpp"

namespace Physara::RHI::Vulkan
{
    Result<Loader> InspectLoader(PFN_vkGetInstanceProcAddr resolve)
    {
        if (!resolve)
        {
            return Failure{"vkGetInstanceProcAddr"};
        }
        // 此时还没有实例. loader 版本只证明全局环境, 实例请求和物理版本在后面分别核对.
        const auto version = std::bit_cast<PFN_vkEnumerateInstanceVersion>(
            resolve(nullptr, "vkEnumerateInstanceVersion"));
        if (!version)
        {
            return Failure{"vkEnumerateInstanceVersion"};
        }
        std::uint32_t api{};
        if (auto status = version(&api); status != VK_SUCCESS)
        {
            return Failure{"vkEnumerateInstanceVersion", status};
        }
        if (VK_API_VERSION_VARIANT(api) != 0 || api < VK_API_VERSION_1_3)
        {
            return Failure{"loader.apiVersion", VK_SUCCESS, VK_API_VERSION_1_3, api};
        }
        const auto create = std::bit_cast<PFN_vkCreateInstance>(resolve(nullptr, "vkCreateInstance"));
        if (!create)
        {
            return Failure{"vkCreateInstance"};
        }
        return Loader{resolve, create, api};
    }

    /// @brief 对新建列表先查容量再读条目. 第二次实际写入可变少, VK_INCOMPLETE 等非成功结果拒绝整表.
    template<class T, class Query>
    static Issue Enumerate(std::vector<T> &items, const char *name, Query query)
    {
        std::uint32_t count{};
        auto status = query(&count, nullptr);
        if (status != VK_SUCCESS)
        {
            return Failure{name, status};
        }
        if (count)
        {
            items.resize(count);
            status = query(&count, items.data());
            if (status != VK_SUCCESS)
            {
                return Failure{name, status};
            }
            items.resize(count);
        }
        return {};
    }

    /// @brief 从本次实例的创建参数查找实际启用的扩展名, 不以 loader 枚举结果代替.
    static bool Enabled(const VkInstanceCreateInfo &creation, const char *name)
    {
        for (std::uint32_t i = 0; i < creation.enabledExtensionCount; ++i)
        {
            const auto *extension = creation.ppEnabledExtensionNames[i];
            if (extension && std::strcmp(extension, name) == 0)
            {
                return true;
            }
        }
        return false;
    }

    /// @brief 在同一物理设备上查询给定 surface 的族支持, 能力和颜色组合及呈现模式.
    /// @note 按查询顺序填充窗口表. 失败时已写入的条目不能作为有效的窗口结果.
    static Issue InspectSurface(Adapter &adapter, const Loader &loader, VkInstance instance)
    {
        Issue missing;
        const auto load = ResolveWith(loader.resolve, instance, missing);
        PFN_vkGetPhysicalDeviceSurfaceSupportKHR support{};
        PFN_vkGetPhysicalDeviceSurfaceCapabilitiesKHR capabilities{};
        PFN_vkGetPhysicalDeviceSurfaceFormatsKHR formats{};
        PFN_vkGetPhysicalDeviceSurfacePresentModesKHR modes{};
        load(support, "vkGetPhysicalDeviceSurfaceSupportKHR");
        load(capabilities, "vkGetPhysicalDeviceSurfaceCapabilitiesKHR");
        load(formats, "vkGetPhysicalDeviceSurfaceFormatsKHR");
        load(modes, "vkGetPhysicalDeviceSurfacePresentModesKHR");
        if (missing)
        {
            return missing;
        }

        // 保留原始族下标. 后续选队列时要用同一个下标关联此表和物理设备的操作能力.
        auto &window = adapter.window;
        const auto gpu = adapter.physical;
        window.presentation.resize(adapter.families.size());
        for (std::uint32_t i = 0; i < window.presentation.size(); ++i)
        {
            const auto status = support(gpu, i, window.surface, &window.presentation[i]);
            if (status != VK_SUCCESS)
            {
                return Failure{"vkGetPhysicalDeviceSurfaceSupportKHR", status};
            }
        }
        // 至少一个族支持该 surface 才能查询能力, 格式和呈现模式. 同族要求留给队列选择.
        if (std::ranges::find(window.presentation, VK_TRUE) == window.presentation.end())
        {
            return Failure::Unsupported("surface.noPresentFamily");
        }
        const auto status = capabilities(gpu, window.surface, &window.capabilities);
        if (status != VK_SUCCESS)
        {
            return Failure{"vkGetPhysicalDeviceSurfaceCapabilitiesKHR", status};
        }
        if (auto error = Enumerate(window.formats, "vkGetPhysicalDeviceSurfaceFormatsKHR",
            [&](auto *count, auto data) { return formats(gpu, window.surface, count, data); }))
        {
            return error;
        }
        return Enumerate(window.modes, "vkGetPhysicalDeviceSurfacePresentModesKHR",
            [&](auto *count, auto data) { return modes(gpu, window.surface, count, data); });
    }

    void RefreshSurface(Adapter &adapter, const Loader &loader, VkInstance instance)
    {
        // 同一 surface 的实例依赖已在首查时确认. 先丢弃旧列表, 避免本次失败后继续沿用旧的能力或队列支持.
        const auto surface = adapter.window.surface;
        adapter.window = {};
        adapter.window.surface = surface;
        adapter.window.failure = InspectSurface(adapter, loader, instance);
    }

    /// @brief 只查当前物理设备公布的扩展, 与实例已启用的名称和设备实际请求分开.
    static bool Supports(const Adapter &adapter, const char *name)
    {
        return std::ranges::any_of(adapter.extensions, [name](const auto &ext)
        {
            return std::strcmp(ext.extensionName, name) == 0;
        });
    }

    /// @brief 只在实例已启用配套依赖时选择设备扩展. KHR 与 EXT 共享同一特性结构.
    static SwapchainMaintenance MaintenancePath(const Adapter &adapter, const VkInstanceCreateInfo &creation)
    {
        if (Enabled(creation, VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME))
        {
            if (Enabled(creation, VK_KHR_SURFACE_MAINTENANCE_1_EXTENSION_NAME) &&
                Supports(adapter, VK_KHR_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME))
            {
                return SwapchainMaintenance::KHR;
            }
            if (Enabled(creation, VK_EXT_SURFACE_MAINTENANCE_1_EXTENSION_NAME) &&
                Supports(adapter, VK_EXT_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME))
            {
                return SwapchainMaintenance::EXT;
            }
        }
        return SwapchainMaintenance::None;
    }

    /// @brief 先用基础入口确认物理版本, 再读取设备和驱动身份, 内存属性及各版本的功能位.
    static Issue ReadProperties(Adapter &adapter, const Loader &loader, VkInstance instance,
                                const VkInstanceCreateInfo &creation)
    {
        Issue missing;
        const auto load = ResolveWith(loader.resolve, instance, missing);
        PFN_vkGetPhysicalDeviceProperties basic{};
        PFN_vkGetPhysicalDeviceProperties2 properties{};
        PFN_vkGetPhysicalDeviceFeatures2 features{};
        PFN_vkGetPhysicalDeviceMemoryProperties memory{};
        load(basic, "vkGetPhysicalDeviceProperties");
        load(properties, "vkGetPhysicalDeviceProperties2");
        load(features, "vkGetPhysicalDeviceFeatures2");
        load(memory, "vkGetPhysicalDeviceMemoryProperties");
        if (missing)
        {
            return missing;
        }
        basic(adapter.physical, &adapter.properties);
        const auto api = adapter.properties.apiVersion;
        if (VK_API_VERSION_VARIANT(api) != 0 || api < VK_API_VERSION_1_3)
        {
            return Failure::Unsupported("physical.apiVersion", VK_API_VERSION_1_3, api);
        }
        // pNext 暂时指向快照内的另一成员. 查询后立即拆链, 防止按值交付时仍指向原对象.
        adapter.identity.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES;
        adapter.driver.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES;
        adapter.identity.pNext = &adapter.driver;
        // 版本展开后的缓冲容量和驱动返回的分配需求分别受限. 保存标量, 返回前解除对栈上结构的借用.
        VkPhysicalDeviceMaintenance4Properties buffer{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_4_PROPERTIES};
        VkPhysicalDeviceMaintenance3Properties allocation{
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_3_PROPERTIES, &buffer};
        // 时间线特性决定能否请求, 差值上限另约束尚未完成的信号. 队列只保留查询出的数值.
        VkPhysicalDeviceTimelineSemaphoreProperties timeline{
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TIMELINE_SEMAPHORE_PROPERTIES};
        buffer.pNext = &timeline;
        adapter.driver.pNext = &allocation;
        VkPhysicalDeviceProperties2 details{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &adapter.identity};
        properties(adapter.physical, &details);
        adapter.driver.pNext = nullptr;
        adapter.maxAllocationSize = allocation.maxMemoryAllocationSize;
        adapter.maxBufferSize = buffer.maxBufferSize;
        adapter.maxTimelineDifference = timeline.maxTimelineSemaphoreValueDifference;
        adapter.identity.pNext = nullptr;
        adapter.properties = details.properties;
        memory(adapter.physical, &adapter.memory);

        adapter.features12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
        adapter.features13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
        VkPhysicalDeviceSwapchainMaintenance1FeaturesKHR maintenance{
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SWAPCHAIN_MAINTENANCE_1_FEATURES_KHR};
        // KHR 和 EXT 是同一特性结构的别名. 即使两条路径都可用, 查询链中也只放一份.
        adapter.maintenance = MaintenancePath(adapter, creation);
        if (adapter.maintenance != SwapchainMaintenance::None)
        {
            adapter.features13.pNext = &maintenance;
        }
        adapter.features12.pNext = &adapter.features13;
        VkPhysicalDeviceFeatures2 available{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &adapter.features12};
        features(adapter.physical, &available);
        // 断开指向栈上特性和对象内部成员的两段链接, 只向后续计划传递查询值.
        adapter.features13.pNext = nullptr;
        adapter.swapchainMaintenance1 = maintenance.swapchainMaintenance1 == VK_TRUE;
        adapter.features12.pNext = nullptr;
        adapter.features = available.features;
        return {};
    }

    Result<Adapter> InspectAdapter(const Loader &loader, VkInstance instance, const VkInstanceCreateInfo &creation,
                                   VkPhysicalDevice physical, VkSurfaceKHR surface,
                                   VkPhysicalDeviceProperties *observed)
    {
        if (observed)
        {
            *observed = {};
        }
        if (!loader.resolve || !instance || !physical ||
            (creation.enabledExtensionCount && !creation.ppEnabledExtensionNames))
        {
            return Failure{"instance.arguments"};
        }
        const auto api = creation.pApplicationInfo ? creation.pApplicationInfo->apiVersion : VK_API_VERSION_1_0;
        if (VK_API_VERSION_VARIANT(api) != 0 || api < VK_API_VERSION_1_3)
        {
            return Failure{"instance.apiVersion", VK_SUCCESS, VK_API_VERSION_1_3, api};
        }

        Adapter adapter{};
        adapter.physical = physical;
        Issue missing;
        const auto load = ResolveWith(loader.resolve, instance, missing);
        PFN_vkGetPhysicalDeviceQueueFamilyProperties families{};
        PFN_vkEnumerateDeviceExtensionProperties extensions{};
        load(families, "vkGetPhysicalDeviceQueueFamilyProperties");
        load(extensions, "vkEnumerateDeviceExtensionProperties");
        load(adapter.formatProperties, "vkGetPhysicalDeviceFormatProperties2");
        load(adapter.imageProperties, "vkGetPhysicalDeviceImageFormatProperties2");
        load(adapter.createDevice, "vkCreateDevice");
        load(adapter.destroyDevice, "vkDestroyDevice");
        load(adapter.getDeviceProcAddr, "vkGetDeviceProcAddr");
        if (missing)
        {
            return *missing;
        }
        // 族列表保留驱动顺序. 扩展枚举取设备自身的清单, 不混入其它候选的能力.
        std::uint32_t count{};
        families(physical, &count, nullptr);
        if (count)
        {
            adapter.families.resize(count);
            families(physical, &count, adapter.families.data());
            adapter.families.resize(count);
        }
        if (auto issue = Enumerate(adapter.extensions, "vkEnumerateDeviceExtensionProperties",
            [&](auto *size, auto data) { return extensions(physical, nullptr, size, data); }))
        {
            return *issue;
        }
        // 读取可选特性之前先取得设备扩展表, 以便与本次实例的实际启用项配对.
        const auto propertiesIssue = ReadProperties(adapter, loader, instance, creation);
        if (observed)
        {
            // 版本拒绝也已读取基本属性. 仅交付独立值, 不泄漏未完成的查询链.
            *observed = adapter.properties;
        }
        if (propertiesIssue)
        {
            return *propertiesIssue;
        }
        // 设备事实已完整. 可选的窗口失败存入子结果, 让无窗口请求仍能使用同一候选.
        if (surface)
        {
            adapter.window.surface = surface;
            if (loader.surfaceExtensions.empty() || !Enabled(creation, VK_KHR_SURFACE_EXTENSION_NAME) ||
                !std::ranges::all_of(loader.surfaceExtensions,
                    [&](const char *name) { return name && Enabled(creation, name); }))
            {
                adapter.window.failure = Failure{"instance.surfaceExtensions"};
            }
            else
            {
                adapter.window.failure = InspectSurface(adapter, loader, instance);
            }
        }
        return adapter;
    }

    Issue CheckWindow(const Adapter &adapter)
    {
        const auto &window = adapter.window;
        if (!window.surface)
        {
            return Failure{"surface.unobserved"};
        }
        if (window.failure)
        {
            // 先交回原查询结果. 失败后尚未填充的格式或模式列表不能证明设备缺少对应能力.
            return window.failure;
        }
        if (!Supports(adapter, VK_KHR_SWAPCHAIN_EXTENSION_NAME))
        {
            return Failure::Unsupported(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
        }
        // 格式和色彩空间必须由同一条记录支持, 否则窗口写入的编码合同无法成立.
        if (!std::ranges::any_of(window.formats, [](const auto &pair)
            {
                return pair.format == VK_FORMAT_R8G8B8A8_SRGB && pair.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
            }))
        {
            return Failure::Unsupported("surface.R8G8B8A8_SRGB/SRGB_NONLINEAR");
        }
        // 直连窗口图像同时承担颜色合成, 截图读回和初始化清除.
        constexpr VkImageUsageFlags usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
                                            VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        const auto actual = window.capabilities.supportedUsageFlags;
        if ((actual & usage) != usage)
        {
            return Failure::Unsupported("surface.supportedUsageFlags", usage, actual);
        }
        if (window.modes.empty())
        {
            return Failure::Unsupported("surface.presentModes");
        }
        return {};
    }

    Result<DeviceRequest> PlanDevice(const Adapter &adapter, Requirements needs)
    {
        if (needs.window)
        {
            if (auto error = CheckWindow(adapter))
            {
                return *error;
            }
        }
        // 基础窗口请求只需要交换链. 只有负责呈现退休的消费者才要求匹配路径和特性位同时成立.
        if (needs.maintenance != SwapchainMaintenance::None &&
            (!needs.window || needs.maintenance != adapter.maintenance || !adapter.swapchainMaintenance1))
        {
            return Failure::Unsupported("supported.swapchainMaintenance1");
        }
        // 只读物理支持. 版本达标仍可能缺少具体功能, 请求遗漏则由 CheckRequest 单独诊断.
        if (!adapter.features12.timelineSemaphore)
        {
            return Failure::Unsupported("supported.timelineSemaphore");
        }
        if (!adapter.features13.dynamicRendering)
        {
            return Failure::Unsupported("supported.dynamicRendering");
        }
        if (!adapter.features13.synchronization2)
        {
            return Failure::Unsupported("supported.synchronization2");
        }
        if (!adapter.features.multiDrawIndirect)
        {
            return Failure::Unsupported("supported.multiDrawIndirect");
        }
        if (!adapter.features.drawIndirectFirstInstance)
        {
            return Failure::Unsupported("supported.drawIndirectFirstInstance");
        }
        if (!adapter.features.independentBlend)
        {
            return Failure::Unsupported("supported.independentBlend");
        }
        // 关闭深度裁剪的光栅状态要求核心 depthClamp. 仅创建资源或只用深度裁剪的消费者可不请求.
        if (needs.depthClamp && !adapter.features.depthClamp)
        {
            return Failure::Unsupported("supported.depthClamp");
        }
        if (needs.extendedStorageFormats && !adapter.features.shaderStorageImageExtendedFormats)
        {
            return Failure::Unsupported("supported.shaderStorageImageExtendedFormats");
        }

        // Graphics 和 Compute 隐含基本传输操作, 无需另选传输族或强求独立 TRANSFER 位.
        constexpr VkQueueFlags required = VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT;
        const auto &window = adapter.window;
        for (std::uint32_t i = 0; i < adapter.families.size(); ++i)
        {
            const auto &family = adapter.families[i];
            if (family.queueCount && (family.queueFlags & required) == required &&
                (!needs.window || (i < window.presentation.size() && window.presentation[i])))
            {
                return DeviceRequest{
                    .physical = adapter.physical,
                    .surface = needs.window ? window.surface : nullptr,
                    .family = i,
                    .timelineSemaphore = true,
                    .dynamicRendering = true,
                    .synchronization2 = true,
                    .multiDrawIndirect = true,
                    .drawIndirectFirstInstance = true,
                    .independentBlend = true,
                    .extendedStorageFormats = needs.extendedStorageFormats,
                    .maintenance = needs.maintenance,
                    .depthClamp = needs.depthClamp};
            }
        }
        return Failure::Unsupported(needs.window ? "queue.graphicsComputePresent" : "queue.graphicsCompute");
    }

    /// @brief 宿主传回的请求是独立值. 按本次需求重算选择, 再核对身份, 队列族及请求位.
    static Issue CheckRequest(const Adapter &adapter, Requirements needs, const DeviceRequest &request)
    {
        const auto plan = PlanDevice(adapter, needs);
        if (auto *error = std::get_if<Failure>(&plan))
        {
            return *error;
        }
        const auto &expected = std::get<DeviceRequest>(plan);
        if (request.physical != expected.physical || request.surface != expected.surface ||
            request.family != expected.family)
        {
            return Failure{"request.deviceSurfaceQueue"};
        }
        if (request.maintenance != expected.maintenance)
        {
            return Failure{"request.swapchainMaintenance1"};
        }
        if (!request.timelineSemaphore)
        {
            return Failure{"request.timelineSemaphore"};
        }
        if (!request.dynamicRendering)
        {
            return Failure{"request.dynamicRendering"};
        }
        if (!request.synchronization2)
        {
            return Failure{"request.synchronization2"};
        }
        if (!request.multiDrawIndirect)
        {
            return Failure{"request.multiDrawIndirect"};
        }
        if (!request.drawIndirectFirstInstance)
        {
            return Failure{"request.drawIndirectFirstInstance"};
        }
        if (!request.independentBlend)
        {
            return Failure{"request.independentBlend"};
        }
        if (request.depthClamp != expected.depthClamp)
        {
            return Failure{"request.depthClamp"};
        }
        if (request.extendedStorageFormats != expected.extendedStorageFormats)
        {
            return Failure{"request.shaderStorageImageExtendedFormats"};
        }
        return {};
    }

    /// @brief 只解析当前设备的入口, 全部到齐后才取队列. 出错时由调用方用实例级入口回滚.
    static Issue BindDevice(const Adapter &adapter, CreatedDevice &created)
    {
        Issue missing;
        const auto load = ResolveWith(adapter.getDeviceProcAddr, created.device, missing);
        PFN_vkGetDeviceQueue getQueue{};
        load(getQueue, "vkGetDeviceQueue");
        load(created.destroyDevice, "vkDestroyDevice");
        load(created.submit, "vkQueueSubmit");
        load(created.wait, "vkWaitSemaphores");
        load(created.counter, "vkGetSemaphoreCounterValue");
        load(created.createSemaphore, "vkCreateSemaphore");
        load(created.destroySemaphore, "vkDestroySemaphore");
        load(created.beginRendering, "vkCmdBeginRendering");
        load(created.endRendering, "vkCmdEndRendering");
        load(created.barrier, "vkCmdPipelineBarrier2");
        load(created.drawIndexedIndirect, "vkCmdDrawIndexedIndirect");
        if (missing)
        {
            return missing;
        }
        if (created.enabled.surface)
        {
            // 分发入口与实际启用路径一致. 交换链和取得协议由宿主另行管理.
            load(created.createSwapchain, "vkCreateSwapchainKHR");
            load(created.destroySwapchain, "vkDestroySwapchainKHR");
            load(created.swapchainImages, "vkGetSwapchainImagesKHR");
            load(created.acquire, "vkAcquireNextImageKHR");
            load(created.present, "vkQueuePresentKHR");
            if (created.enabled.maintenance != SwapchainMaintenance::None)
            {
                // 结构别名可以共用, 命令仍须按实际启用的扩展名解析.
                load(created.releaseImages, created.enabled.maintenance == SwapchainMaintenance::KHR ?
                     "vkReleaseSwapchainImagesKHR" : "vkReleaseSwapchainImagesEXT");
            }
            if (missing)
            {
                return missing;
            }
        }
        // 创建时仅向该族请求一条队列, family 即使非零, 族内下标仍为 0.
        getQueue(created.device, created.enabled.family, 0, &created.queue);
        if (!created.queue)
        {
            return Failure{"vkGetDeviceQueue"};
        }
        return {};
    }

    Result<CreatedDevice> CreateProfileDevice(const Adapter &adapter, Requirements needs,
                                              const DeviceRequest &request)
    {
        if (auto error = CheckRequest(adapter, needs, request))
        {
            return *error;
        }
        // 功能链全部从零开始, 不能把驱动返回的支持链直接传给 vkCreateDevice.
        VkPhysicalDeviceVulkan13Features core13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        core13.dynamicRendering = request.dynamicRendering;
        core13.synchronization2 = request.synchronization2;
        VkPhysicalDeviceVulkan12Features core12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &core13};
        core12.timelineSemaphore = request.timelineSemaphore;
        VkPhysicalDeviceFeatures core{};
        core.multiDrawIndirect = request.multiDrawIndirect;
        core.drawIndirectFirstInstance = request.drawIndirectFirstInstance;
        core.independentBlend = request.independentBlend;
        core.depthClamp = request.depthClamp;
        core.shaderStorageImageExtendedFormats = request.extendedStorageFormats;
        const float priority = 1.0f;
        VkDeviceQueueCreateInfo queue{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        queue.queueFamilyIndex = request.family;
        queue.queueCount = 1;
        queue.pQueuePriorities = &priority;

        // 创建结构借用栈上的优先级, 扩展名数组和功能链. 结果只保存对应的值请求.
        const char *extensions[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME,
            request.maintenance == SwapchainMaintenance::KHR ? VK_KHR_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME :
                                                              VK_EXT_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME};
        VkPhysicalDeviceSwapchainMaintenance1FeaturesKHR maintenance{
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SWAPCHAIN_MAINTENANCE_1_FEATURES_KHR};
        VkDeviceCreateInfo info{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &core12};
        info.queueCreateInfoCount = 1;
        info.pQueueCreateInfos = &queue;
        info.pEnabledFeatures = &core;
        // 有效前缀依次为无扩展, 仅交换链, 交换链加维护扩展. 第二个名称与维护特性一同启用.
        if (request.surface)
        {
            info.enabledExtensionCount = 1;
            info.ppEnabledExtensionNames = extensions;
            if (request.maintenance != SwapchainMaintenance::None)
            {
                maintenance.swapchainMaintenance1 = VK_TRUE;
                core13.pNext = &maintenance;
                ++info.enabledExtensionCount;
            }
        }
        CreatedDevice created{};
        created.enabled = request;
        const auto status = adapter.createDevice(request.physical, &info, nullptr, &created.device);
        if (status != VK_SUCCESS)
        {
            return Failure{"vkCreateDevice", status};
        }
        if (auto error = BindDevice(adapter, created))
        {
            // 设备级销毁入口本身也可能缺失. 此时尚无提交和子对象, 可直接使用预先取得的回滚入口.
            adapter.destroyDevice(created.device, nullptr);
            return *error;
        }
        // 队列和本次启用的入口均已就绪, 此时才留存资源工厂核对用的身份.
        created.m_Enabled = request;
        created.m_Device = created.device;
        created.m_Queue = created.queue;
        return created;
    }
}
