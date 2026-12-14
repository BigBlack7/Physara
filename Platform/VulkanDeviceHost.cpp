#include "VulkanDeviceHost.hpp"

/// @file
/// @brief 在共用 GLFW 生命周期内装配独占的 Vulkan 窗口, 实例, 设备和队列.
/// 同一 surface 上先试独显, 每个候选独立检查能力和建链条件. 交换链按代创建, 取得和在途工作由呈现协议跟踪.
/// 关闭先停收并收拢 RHI 命令, 再处理窗口提交和呈现责任. 两者都结束后还须等外部引用解除.

#include <algorithm>
#include <bit>
#include <cstring>
#include <map>
#include <new>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

#include <Vulkan/Window.hpp>
#include <Validation.hpp>

#include "GraphicsAdapter.hpp"
#include "HostOperation.hpp"
#include "VulkanHostInternal.hpp"
#include "VulkanLoader.hpp"

namespace Physara::Platform::Detail
{
    namespace VK = RHI::Vulkan;

    HostError VulkanFailure(VulkanHostState &state, const char *operation, VkResult result)
    {
        // 缺少入口或能力时也会到达这里. VK_SUCCESS 表示没有原生错误码可附, 操作名仍给出拒因.
        auto error = MakeError(&state.host, HostErrorReason::PresentationFailed, state.host.stage, operation);
        if (result != VK_SUCCESS)
        {
            error.context.nativeCode = Core::NativeErrorCode{Core::NativeErrorDomain::Vulkan, result};
        }
        // 下一候选会替换快照, 拒因必须在这里复制已有身份. 未到达选族阶段则省略族号.
        const auto &properties = state.info.properties;
        if (properties.deviceName[0])
        {
            auto &text = error.context.description;
            text.Append(" on ");
            text.Append(properties.deviceName);
            AppendAdapterValue(text, " vendor=", properties.vendorID);
            AppendAdapterValue(text, " device=", properties.deviceID);
            AppendAdapterValue(text, " driverVersion=", properties.driverVersion);
            if (state.adapter.driver.driverInfo[0])
            {
                text.Append(" driverInfo=");
                text.Append(state.adapter.driver.driverInfo);
            }
            if (state.info.family != VK_QUEUE_FAMILY_IGNORED)
            {
                AppendAdapterValue(text, " family=", state.info.family);
            }
        }
        if (result == VK_ERROR_DEVICE_LOST && !state.lost)
        {
            // 丢失可先由窗口或资源操作发现. 停止另一侧工作, 资源回调已报 Fatal 时不重复发送.
            state.lost = true;
            if (state.host.rawDevice)
            {
                VK::StopResources(*state.host.rawDevice, result);
            }
            if (!state.host.rhiMessages.FatalSeen())
            {
                state.host.rhiMessages.Message(RHI::MessageSeverity::Fatal, operation);
            }
        }
        return error;
    }

    HostError VulkanFailure(VulkanHostState &state, const VK::Failure &failure)
    {
        auto error = VulkanFailure(state, failure.operation, failure.result);
        // 只有首次准入可以据能力缺项换卡. 保留原生码, 例如格式组合不支持也有对应的 VkResult.
        // 呈现期间的换代失败仍属于原窗口, 不再进入设备选择循环.
        if (failure.unsupported && state.host.stage == HostStage::RhiCreation)
        {
            error.reason = HostErrorReason::UnsupportedContext;
        }
        // 任一侧提供了数值就成对记录. 实得值为零也可能是缺少全部所需用途.
        if (failure.required || failure.available)
        {
            AppendAdapterValue(error.context.description, " required=", failure.required);
            AppendAdapterValue(error.context.description, " available=", failure.available);
        }
        return error;
    }

    /// @brief 解析当前设备专用的命令及回收入口. 保留第一个缺项, 调用方拒绝并撤销整台候选设备.
    static WindowError LoadWindowCommands(VulkanHostState &state)
    {
        WindowError missing;
        const auto load = [&](auto &entry, const char *name)
        {
            entry = std::bit_cast<std::remove_reference_t<decltype(entry)>>(
                state.adapter.getDeviceProcAddr(state.device.device, name));
            if (!entry && !missing)
            {
                missing = VulkanFailure(state, name);
            }
        };
        auto &table = state.dispatch;
        load(table.createFence, "vkCreateFence");
        load(table.destroyFence, "vkDestroyFence");
        load(table.resetFences, "vkResetFences");
        load(table.waitFences, "vkWaitForFences");
        load(table.waitQueue, "vkQueueWaitIdle");
        load(table.createPool, "vkCreateCommandPool");
        load(table.destroyPool, "vkDestroyCommandPool");
        load(table.allocate, "vkAllocateCommandBuffers");
        load(table.reset, "vkResetCommandBuffer");
        load(table.begin, "vkBeginCommandBuffer");
        load(table.end, "vkEndCommandBuffer");
        load(table.clear, "vkCmdClearColorImage");
        return missing;
    }

    /// @brief 撤销候选或释放已停止的设备. 队列随设备销毁, surface 和实例仍由外层宿主持有.
    static void ReleaseDevice(VulkanHostState &state) noexcept
    {
        if (state.device.device)
        {
            DestroyChain(state);
            if (state.timeline)
            {
                state.device.destroySemaphore(state.device.device, state.timeline, nullptr);
                state.timeline = {};
            }
            state.device.destroyDevice(state.device.device, nullptr);
            state.device = {};
            state.dispatch = {};
        }
    }

    /// @brief 用同一物理设备完成能力探查, 队列选择, 特性启用和首次建链.
    /// @return 空错误表示选定该设备. 零尺寸或表面暂时失配时, 后续取得入口仍须检查交换链.
    /// @note 每项已取得的原生对象立即归宿主所有. 失败时尚无提交, 由选择循环或创建回滚逆序释放.
    static WindowError OpenCandidate(VulkanHostState &state, const VkInstanceCreateInfo &creation,
                                     VkPhysicalDevice physical)
    {
        auto &info = state.info;
        auto candidate = VK::InspectAdapter(state.loader, state.instance, creation, physical, state.surface,
                                            &info.properties);
        if (const auto *failure = std::get_if<VK::Failure>(&candidate))
        {
            return VulkanFailure(state, *failure);
        }
        state.adapter = std::move(std::get<VK::Adapter>(candidate));
        // 先按该候选的扩展交集检查基础条件. None 可生成基础窗口计划, 但不能承担这里的显式归还和呈现退休.
        // 产品管线需要 depthClamp. 规划和创建设备使用同一组要求, 避免只查支持而未启用.
        const bool editor = state.host.info.backend == GraphicsBackend::Vulkan;
        const VK::Requirements needs{.window = true,
            .extendedStorageFormats = editor && state.adapter.features.shaderStorageImageExtendedFormats != 0,
            .maintenance = state.adapter.maintenance, .depthClamp = editor};
        const auto plan = VK::PlanDevice(state.adapter, needs);
        if (const auto *failure = std::get_if<VK::Failure>(&plan))
        {
            return VulkanFailure(state, *failure);
        }
        const auto &request = std::get<VK::DeviceRequest>(plan);
        // 计划已选定队列族. 即使后续的维护要求或设备创建失败, 也有可报告的候选族号.
        info.family = request.family;
        if (needs.maintenance == VK::SwapchainMaintenance::None)
        {
            return VulkanFailure(state, VK::Failure::Unsupported(
                "No matching surface and swapchain maintenance1 extensions"));
        }
        const auto result = VK::CreateProfileDevice(state.adapter, needs, request);
        if (const auto *failure = std::get_if<VK::Failure>(&result))
        {
            return VulkanFailure(state, *failure);
        }
        state.device = std::get<VK::CreatedDevice>(result);
        info.maintenance = state.device.enabled.maintenance;
        if (auto error = LoadWindowCommands(state))
        {
            return error;
        }

        // 这是窗口自己的时间线, 换代不重置序号. 按需装配的资源设备另建时间线, 两者共用同一原生队列.
        VkSemaphoreTypeCreateInfo type{VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO};
        type.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
        VkSemaphoreCreateInfo desc{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO, &type};
        VkSemaphore timeline{};
        const auto status = state.device.createSemaphore(state.device.device, &desc, nullptr, &timeline);
        if (status != VK_SUCCESS)
        {
            return VulkanFailure(state, "vkCreateSemaphore(timeline)", status);
        }
        state.timeline = timeline;
        return BuildChain(state);
    }

    /// @brief 在实例层启用所有已公布且可能由候选使用的配套路径, 设备层再从中选择一种.
    static WindowError InstanceExtensions(VulkanHostState &state, std::vector<const char *> &names)
    {
        const auto enumerate = std::bit_cast<PFN_vkEnumerateInstanceExtensionProperties>(
            state.loader.resolve(nullptr, "vkEnumerateInstanceExtensionProperties"));
        if (!enumerate)
        {
            return VulkanFailure(state, "vkEnumerateInstanceExtensionProperties");
        }
        std::uint32_t count{};
        auto status = enumerate(nullptr, &count, nullptr);
        if (status != VK_SUCCESS)
        {
            return VulkanFailure(state, "vkEnumerateInstanceExtensionProperties(count)", status);
        }
        std::vector<VkExtensionProperties> available(count);
        if (count)
        {
            status = enumerate(nullptr, &count, available.data());
            if (status != VK_SUCCESS)
            {
                return VulkanFailure(state, "vkEnumerateInstanceExtensionProperties", status);
            }
            available.resize(count);
        }
        // 名称借用自 GLFW 或静态扩展常量, 不把局部枚举表中的字符数组交给实例创建.
        const auto include = [&](const char *name)
        {
            if (!std::ranges::any_of(available, [name](const auto &item)
                { return std::strcmp(item.extensionName, name) == 0; }))
            {
                return false;
            }
            if (!std::ranges::any_of(names, [name](const char *item) { return std::strcmp(item, name) == 0; }))
            {
                names.push_back(name);
            }
            return true;
        };
        for (const auto *name : state.loader.surfaceExtensions)
        {
            if (!include(name))
            {
                return VulkanFailure(state, name);
            }
        }
        if (!include(VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME))
        {
            return VulkanFailure(state, VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME);
        }
        const bool khr = include(VK_KHR_SURFACE_MAINTENANCE_1_EXTENSION_NAME);
        const bool ext = include(VK_EXT_SURFACE_MAINTENANCE_1_EXTENSION_NAME);
        if (!khr && !ext)
        {
            return VulkanFailure(state, "Missing surface maintenance1 extension");
        }
        return {};
    }

    /// @brief 过滤时尚无创建设备的尝试序号. 保存原编号和物理属性, 不覆盖后续真实准入的拒因.
    static HostError FilterFailure(VulkanHostState &state, const char *reason, std::uint32_t index,
                                   const VkPhysicalDeviceProperties &properties)
    {
        auto error = VulkanFailure(state, reason);
        auto &text = error.context.description;
        AppendAdapterValue(text, " candidate=", index);
        AppendAdapterValue(text, " deviceType=", properties.deviceType);
        text.Append(" name=");
        text.Append(properties.deviceName);
        return error;
    }

    /// @brief 按独显优先的顺序尝试同一窗口的候选. 同组按完整的系统偏好排序, 否则沿用物理设备原序.
    /// @return 首个成功候选留在 state 中. 全部普通拒绝时返回首因. 冲突影响当前首选时返回冲突并附已有首因.
    /// @note 实例参数与 surface 在尝试之间共用. 仅已证实的能力缺项允许重试, 操作失败或丢失立即终止.
    static WindowError SelectDevice(VulkanHostState &state, const VkInstanceCreateInfo &creation)
    {
        const auto enumerate = std::bit_cast<PFN_vkEnumeratePhysicalDevices>(
            state.loader.resolve(state.instance, "vkEnumeratePhysicalDevices"));
        if (!enumerate)
        {
            return VulkanFailure(state, "vkEnumeratePhysicalDevices");
        }
        std::uint32_t count{};
        auto status = enumerate(state.instance, &count, nullptr);
        if (status != VK_SUCCESS || !count)
        {
            return VulkanFailure(state, status == VK_SUCCESS ? "vkEnumeratePhysicalDevices(count): no devices" :
                "vkEnumeratePhysicalDevices(count)", status);
        }
        std::vector<VkPhysicalDevice> devices(count);
        status = enumerate(state.instance, &count, devices.data());
        if (status != VK_SUCCESS || !count)
        {
            return VulkanFailure(state, status == VK_SUCCESS ? "vkEnumeratePhysicalDevices: no devices" :
                "vkEnumeratePhysicalDevices", status);
        }
        // 这里只读取排序所需的物理事实. 保留句柄数组原序, 由有序表的 index 找回要验证的物理设备.
        const auto properties = std::bit_cast<PFN_vkGetPhysicalDeviceProperties2>(
            state.loader.resolve(state.instance, "vkGetPhysicalDeviceProperties2"));
        if (!properties)
        {
            return VulkanFailure(state, "vkGetPhysicalDeviceProperties2");
        }
        const auto inventory = EnumerateHardware();
        const auto *hardware = std::get_if<std::vector<AdapterCandidate>>(&inventory);
        WindowError filtered;
        // 冲突项也参与优先级判断. 按原物理编号单独保留它的两份身份, 排序不会改写诊断.
        std::map<std::uint32_t, HostError> conflicts;
        std::vector<AdapterCandidate> order;
        for (std::uint32_t index = 0; index < count; ++index)
        {
            VkPhysicalDeviceIDProperties id{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES};
            VkPhysicalDeviceProperties2 info{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &id};
            properties(devices[index], &info);
            const auto type = info.properties.deviceType;
            if (type != VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU && type != VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU)
            {
                if (!filtered)
                {
                    const char *reason = type == VK_PHYSICAL_DEVICE_TYPE_CPU ? "CPU is not a hardware GPU" :
                        "Expected a discrete or integrated hardware GPU";
                    filtered = FilterFailure(state, reason, index, info.properties);
                }
                continue;
            }
            AdapterCandidate entry;
            entry.index = index;
            entry.kind = type == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? AdapterKind::Discrete : AdapterKind::Integrated;
            // 只有有效的 LUID 才能关联 DXGI 名次. 节点掩码来自物理设备, 不从排序或名称推断.
            if (id.deviceLUIDValid)
            {
                entry.luid = std::bit_cast<std::uint64_t>(id.deviceLUID);
                entry.nodeMask = id.deviceNodeMask;
                if (hardware)
                {
                    const auto match = std::ranges::find(*hardware, entry.luid, &AdapterCandidate::luid);
                    if (match != hardware->end())
                    {
                        if (match->kind != AdapterKind::Unknown && match->kind != entry.kind)
                        {
                            // 同一 LUID 的类别冲突不能当作独显缺席. 记录双方的编号和分类, 尚未准入就没有尝试序号.
                            auto error = FilterFailure(state, "Conflicting adapter classes", index, info.properties);
                            auto &text = error.context.description;
                            AppendAdapterValue(text, " luid=", *entry.luid);
                            text.Append(entry.kind == AdapterKind::Discrete ? " Vulkan=discrete" : " Vulkan=integrated");
                            text.Append(match->kind == AdapterKind::Discrete ? " DXCore=discrete" : " DXCore=integrated");
                            AppendAdapterValue(text, " DXGI index=", match->index);
                            text.Append(" name=");
                            text.Append(match->name);
                            conflicts.emplace(index, std::move(error));
                            entry.kind = AdapterKind::Unknown;
                        }
                        entry.rank = match->rank;
                    }
                }
            }
            order.push_back(std::move(entry));
        }
        if (order.empty())
        {
            // 枚举已确认非空. 只有全部条目都在类型检查时被排除, 才用首个过滤原因结束本次创建.
            return filtered;
        }
        OrderHardware(order);

        // 进入下一轮前归还失败候选的全部设备对象. 诊断自持设备信息, 可跨越后续快照替换.
        WindowError first;
        for (std::size_t position = 0; position < order.size(); ++position)
        {
            // 已明确拒绝的前缀不再争夺首选. 剩余冲突只要可能改变当前首选, 就不能继续降档.
            // Unknown 在此表中仅来自同一 LUID 的类别冲突, 不会作为硬件传入 OpenCandidate.
            if (!conflicts.empty())
            {
                const auto remaining = std::span{order}.subspan(position);
                if (const auto *blocked = UnresolvedPreference(remaining))
                {
                    auto error = std::move(conflicts.at(blocked->index));
                    if (first)
                    {
                        error.context.description.Append(". Earlier rejection: ");
                        error.context.description.Append(DescribeHostError(*first).View());
                    }
                    return error;
                }
            }
            const auto i = order[position].index;
            auto error = OpenCandidate(state, creation, devices[i]);
            if (!error)
            {
                // 原生窗口与产品共用同一次成功. 保存原编号及尝试位置, 不能用排序后的下标索引句柄.
                state.info.candidate = i;
                state.host.info.adapter = Selection(order, position);
                // 已核实的首选在两种分类下都更优. 较低优先级的冲突仍可查, 不计作一次准入尝试.
                for (const auto &conflict : conflicts)
                {
                    static_cast<void>(state.host.diagnostics.Write(Core::Severity::Warning,
                                                                   conflict.second.context.description.View()));
                }
                return {};
            }
            ReleaseDevice(state);
            // 早于属性快照的失败也要能定位本次枚举中的候选.
            AppendAdapterValue(error->context.description, " candidate=", i);
            AppendAdapterValue(error->context.description, " attempt=", position + 1);
            // 操作失败无法证明更高优先级设备不合格. 回滚完成后只对明确的能力拒绝重试.
            if (error->reason != HostErrorReason::UnsupportedContext)
            {
                return error;
            }
            if (!first)
            {
                first = error;
            }
            const auto reason = DescribeHostError(*error);
            static_cast<void>(state.host.diagnostics.Write(Core::Severity::Warning, reason.View()));
            // 下一候选仍服务同一窗口, 不能继承前一设备的属性, 队列选择或分发.
            state.info = {.identity = state.host.info.identity};
            state.adapter = {};
        }
        return first;
    }

    /// @brief 取得实际 GLFW 扩展并建立 surface. 创建成功后立即接管句柄, 后续失败统一由宿主回滚.
    static WindowError OpenSurface(VulkanHostState &state)
    {
        auto &host = state.host;
        host.stage = HostStage::EntryLoading;
        BeginNativeOperation(host);
        const auto loader = LoadWindowVulkan();
        if (auto error = TakeNativeError(host, HostErrorReason::EntryLoading, host.stage))
        {
            return error;
        }
        if (const auto *failure = std::get_if<VK::Failure>(&loader))
        {
            return VulkanFailure(state, *failure);
        }
        // 全局分发和平台扩展名借用至 glfwTerminate. creation 连同名称列表保留到全部候选检查结束.
        state.loader = std::get<VK::Loader>(loader);
        std::vector<const char *> names;
        if (auto error = InstanceExtensions(state, names))
        {
            return error;
        }
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion = VK_API_VERSION_1_3;
        VkInstanceCreateInfo creation{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        creation.pApplicationInfo = &app;
        creation.enabledExtensionCount = static_cast<std::uint32_t>(names.size());
        creation.ppEnabledExtensionNames = names.data();
        VkInstance instance{};
        auto status = state.loader.createInstance(&creation, nullptr, &instance);
        if (status != VK_SUCCESS)
        {
            return VulkanFailure(state, "vkCreateInstance", status);
        }
        state.instance = instance;
        state.destroyInstance = std::bit_cast<PFN_vkDestroyInstance>(
            state.loader.resolve(instance, "vkDestroyInstance"));
        if (!state.destroyInstance)
        {
            TerminateForContract("Vulkan loader did not provide the core instance destructor");
        }
        // 在创建 surface 之前准备销毁入口, 后续任何候选失败都可以沿相同的依赖顺序回滚.
        state.destroySurface = std::bit_cast<PFN_vkDestroySurfaceKHR>(
            state.loader.resolve(instance, "vkDestroySurfaceKHR"));
        if (!state.destroySurface)
        {
            return VulkanFailure(state, "vkDestroySurfaceKHR");
        }
        VkSurfaceKHR surface{};
        BeginNativeOperation(host);
        status = glfwCreateWindowSurface(instance, host.window, nullptr, &surface);
        auto glfw = TakeNativeError(host, HostErrorReason::WindowCreation, host.stage);
        if (status != VK_SUCCESS)
        {
            auto failure = VulkanFailure(state, "glfwCreateWindowSurface", status);
            if (glfw)
            {
                failure.context.description.Append(" ");
                failure.context.description.Append(glfw->context.description.View());
            }
            return failure;
        }
        state.surface = surface;
        if (glfw)
        {
            return glfw;
        }
        host.stage = HostStage::RhiCreation;
        return SelectDevice(state, creation);
    }

    // 产品在第一次取得前装配, 独立窗口延迟到首次借图. 只在创建成功后登记宿主根引用.
    // 资源设备借用已选定的逻辑设备和队列, 关闭时必须先于原生设备释放.
    WindowError EnsureResourceDevice(VulkanHostState &state)
    {
        auto &owner = state.host.rawDevice;
        if (!owner)
        {
            auto device = VK::CreateResourceDevice(state.adapter, state.device, &state.host.rhiMessages);
            if (const auto *failure = std::get_if<VK::Failure>(&device))
            {
                return VulkanFailure(state, *failure);
            }
            owner = std::move(std::get<RHI::DeviceHandle>(device));
        }
        return {};
    }

    /// @brief 在窗口候选选定后装配产品的 Validation 设备并复制上层需要的限制.
    /// @note 此时可能尚无交换链. 创建成功只表示可以准备资源, 编辑器就绪仍须等待 UI 初始化.
    /// 选择循环已经结束, 此处失败由 Create 回滚整个宿主.
    static WindowError PrepareEditor(VulkanHostState &state, const HostDesc &desc)
    {
        if (auto error = EnsureResourceDevice(state))
        {
            return error;
        }
        auto &host = state.host;
        host.validatedDevice = RHI::Validation::CreateValidationLayer(host.rawDevice.Get());
        if (!host.validatedDevice || host.rhiMessages.FatalSeen())
        {
            return VulkanFailure(state, "Vulkan RHI validation assembly failed");
        }
        auto &info = host.info;
        const auto &properties = state.adapter.properties;
        const auto &limits = properties.limits;
        info.platform = HostPlatform::Win32;
        info.vendor = Core::BoundedText("Vulkan");
        AppendAdapterValue(info.vendor, " vendor=", properties.vendorID);
        info.renderer = Core::BoundedText(properties.deviceName);
        info.version = Core::BoundedText(state.adapter.driver.driverName);
        AppendAdapterValue(info.version, " driver=", properties.driverVersion);
        AppendAdapterValue(info.version, " api=", properties.apiVersion);
        info.shadingLanguageVersion = Core::BoundedText("SPIR-V");
        info.maxTextureSizePixels = limits.maxImageDimension2D;
        info.maxRenderbufferSizePixels = (std::min)(limits.maxFramebufferWidth, limits.maxFramebufferHeight);
        info.maxUniformBufferBindings = limits.maxPerStageDescriptorUniformBuffers;
        info.maxStorageBufferBindings = limits.maxPerStageDescriptorStorageBuffers;
        info.maxCombinedTextureUnits = limits.maxDescriptorSetSampledImages;
        info.uniformBufferOffsetAlignmentBytes = static_cast<std::uint32_t>(limits.minUniformBufferOffsetAlignment);
        info.storageBufferOffsetAlignmentBytes = static_cast<std::uint32_t>(limits.minStorageBufferOffsetAlignment);
        info.maxUniformBufferBlockBytes = limits.maxUniformBufferRange;
        info.maxStorageBufferBlockBytes = limits.maxStorageBufferRange;
        info.requestedSwapInterval = desc.vsync ? 1 : 0;
        InspectWindowSettings(host, desc);
        info.creationSeconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - host.started).count();
        Core::BoundedText message("Vulkan editor device ready: ");
        AppendAdapterValue(message, "candidate=", state.info.candidate);
        message.Append(" ");
        message.Append(info.renderer.View());
        message.Append(" ");
        message.Append(info.version.View());
        AppendAdapterValue(message, " family=", state.info.family);
        message.Append(" depthClamp=1 validation=1 ");
        message.Append(DescribeSelection(info.adapter).View());
        static_cast<void>(host.diagnostics.Write(Core::Severity::Info, message.View()));
        return {};
    }

    /// @brief 在唯一进程占用内创建无客户端 API 的窗口. 输入先提供像素事实, 再由 surface 协商首代.
    static WindowError StartWindow(VulkanHostState &state, const HostDesc &desc)
    {
        auto &host = state.host;
        if (auto error = ReserveProcess(host))
        {
            return error;
        }
        state.info.identity = host.info.identity;
        state.slotCount = desc.presentationSlotCount;
        host.info.backend = desc.backend;
        if (auto error = InitializeGlfw(host))
        {
            return error;
        }
        if (auto error = CreateGlfwWindow(host, desc, WindowApi::Vulkan))
        {
            return error;
        }
        if (auto error = InitializeWindowInput(host))
        {
            return error;
        }
        if (auto error = OpenSurface(state))
        {
            return error;
        }
        return desc.backend == GraphicsBackend::Vulkan ? PrepareEditor(state, desc) : WindowError{};
    }

    VulkanDeviceHost::VulkanDeviceHost(Core::Diagnostics &diagnostics)
        : m_State(std::make_unique<VulkanHostState>(diagnostics))
    {
        // 输入和呈现共用故障出口. 资源设备按需创建, 由出口在故障发生时传入当时仍存活的直接设备.
        m_State->host.stopResourcesOnFailure = [](RHI::Device &device) noexcept { VK::StopResources(device); };
    }

    VulkanDeviceHost::CreateResult VulkanDeviceHost::Create(const HostDesc &desc,
                                                            Core::Diagnostics &diagnostics) noexcept
    {
        std::unique_ptr<VulkanDeviceHost> owner;
        // 尚未发布的宿主也可能已经安装回调或持有原生根. 关闭只清理本次已取得的部分, 失败附到创建首错.
        const auto rollback = [&](HostError error) -> CreateResult
        {
            if (owner)
            {
                if (auto cleanup = owner->Shutdown())
                {
                    AttachCleanupFailure(error, *cleanup);
                }
            }
            ReportError(diagnostics, error);
            return error;
        };
        try
        {
            if (auto error = ValidateDescription(desc))
            {
                return rollback(*error);
            }
            owner.reset(new VulkanDeviceHost(diagnostics));
            auto &state = *owner->m_State;
            if (auto error = StartWindow(state, desc))
            {
                return rollback(*error);
            }
            state.host.stage = HostStage::Ready;
            state.host.ready = true;
            return owner;
        }
        catch (const std::bad_alloc &)
        {
            const auto *host = owner ? &owner->m_State->host : nullptr;
            return rollback(MakeError(host, HostErrorReason::OutOfMemory,
                                      host ? host->stage : HostStage::Reservation, "Vulkan window allocation failed"));
        }
        catch (...)
        {
            const auto *host = owner ? &owner->m_State->host : nullptr;
            return rollback(MakeError(host, HostErrorReason::InternalFailure,
                                      host ? host->stage : HostStage::Reservation, "Vulkan window creation failed"));
        }
    }

    const VulkanWindowInfo *VulkanDeviceHost::Info() const noexcept
    {
        const auto &host = m_State->host;
        return host.ownerThread == std::this_thread::get_id() && host.ready && !host.operationActive ?
            &m_State->info : nullptr;
    }

    DeviceHost::PollResult VulkanDeviceHost::PollEvents() noexcept
    {
        return PollWindowEvents(m_State->host);
    }

    WindowError VulkanDeviceHost::WaitForEvents(double timeoutSeconds) noexcept
    {
        return RunHostOperation(m_State->host, HostStage::EventWait,
                                [&] { return WaitNativeInput(m_State->host, timeoutSeconds); });
    }

    std::optional<VulkanPresentResult> VulkanDeviceHost::ShutdownPresentation() const noexcept
    {
        const auto &host = m_State->host;
        if (host.ownerThread != std::this_thread::get_id() || host.operationActive)
        {
            return std::nullopt;
        }
        return m_State->shutdownPresentation;
    }

    bool VulkanDeviceHost::IsStopped() const noexcept
    {
        return m_State->host.stopped;
    }

    // 关闭可重复进入. 先收拢会持有设备的已接受批次, 再按原生失效事实选择窗口清理路径.
    WindowError VulkanDeviceHost::Shutdown() noexcept
    {
        auto &state = *m_State;
        auto &host = state.host;
        if (host.ownerThread != std::this_thread::get_id())
        {
            return MakeError(&host, HostErrorReason::WrongThread, HostStage::Shutdown, "Wrong shutdown thread");
        }
        if (host.operationActive)
        {
            return MakeError(&host, HostErrorReason::ReentrantCall, HostStage::Shutdown, "Reentrant shutdown");
        }
        if (host.stopped)
        {
            return {};
        }
        // 先封住普通入口和回调写入. 未收拢时保留进程占用, 调用方仍可从本入口重试.
        OperationScope scope(host, HostStage::Shutdown);
        host.ready = false;
        host.inputAccepting = false;
        // 先撤销未消费的授权, 此时 active 仍能定位原图像. 后续关闭由槽阶段决定取消或呈现.
        ReleaseEditorRecording(state);
        WindowError first;
        if (host.rawDevice)
        {
            // 资源错误后调用方可能直接关闭, 不一定再进入呈现入口. 在选择清理协议前接收失效事实.
            state.lost |= VK::ResourcesLost(*host.rawDevice);
            VK::StopResources(*host.rawDevice, state.lost ? VK_ERROR_DEVICE_LOST : VK_SUCCESS);
            // 普通命令和窗口提交使用独立的时间线. 收拢失败时保留所有根引用, 下次从本入口重试.
            VK::Issue failure;
            if (!VK::DrainResources(*host.rawDevice, failure))
            {
                // 等待或查询本身也可能首次发现设备丢失, 下次关闭须按失效协议继续.
                if (failure)
                {
                    return VulkanFailure(state, *failure);
                }
                return MakeError(&host, HostErrorReason::RhiDrainPending, HostStage::Shutdown,
                                 "Vulkan command batches still require retirement");
            }
        }
        if (!state.lost && state.chain.handle)
        {
            first = DrainWindow(state);
            if (first && !state.lost)
            {
                return first;
            }
        }
        // 正常收拢本身也可能报告丢失. 失效只停止业务, 不能解除其它槽的在途访问.
        if (state.lost && state.chain.handle)
        {
            if (auto cleanup = DrainLostWindow(state))
            {
                // 首次关闭可能同时遇到设备丢失和清理超时. 保留首错, 由 IsStopped 表明是否仍需重试.
                MergeCleanupError(first, cleanup);
                return first;
            }
        }
        if (host.rawDevice)
        {
            // 只在没有外部借用时释放整张根引用表. 未清空时, 每个包装仍持有设备并阻止关闭.
            // 普通入口已停止. 先归还内部 Validation 根, 外部包装或资源仍通过 rawDevice 维持原生环境.
            host.validatedDevice.Reset();
            if (!HasWindowBorrowers(state.chain))
            {
                state.chain.targets.clear();
            }
            // 设备应只剩宿主根引用. 独立资源和 Validation 包装也会延长其寿命, 队列空闲不能替代此检查.
            if (host.rawDevice->GetRefCount() != 1)
            {
                auto pending = MakeError(&host, HostErrorReason::RhiDrainPending, HostStage::Shutdown,
                                         "Vulkan resource references are still held");
                MergeCleanupError(first, pending);
                return first;
            }
            host.rawDevice.Reset();
        }
        // surface 依赖实例与原生窗口, GLFW 还持有 loader. 先释放设备树, 最后才允许终止 GLFW.
        ReleaseDevice(state);
        if (state.surface)
        {
            state.destroySurface(state.instance, state.surface, nullptr);
            state.surface = {};
        }
        if (state.instance)
        {
            state.destroyInstance(state.instance, nullptr);
            state.instance = {};
        }
        MergeCleanupError(first, ReleaseGlfwWindow(host, WindowApi::Vulkan));
        return first;
    }

    VulkanDeviceHost::~VulkanDeviceHost()
    {
        // 析构没有返回 Pending 的渠道. 必须由调用者在此之前处理仍需重试的关闭.
        static_cast<void>(Shutdown());
        if (!IsStopped())
        {
            TerminateForContract("Vulkan window destroyed on wrong thread or before completing shutdown");
        }
    }
}
