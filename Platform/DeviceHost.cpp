#include "DeviceHost.hpp"

/// @file
/// @brief 在产品入口选择 OpenGL 或 Vulkan 宿主. 窗口身份, 输入和错误由同一份稳定状态承载.
/// GL 在此分阶段创建, Vulkan 由内部宿主装配. 设备选择随创建快照交付, 取得和提交按创建时的后端分派.

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cstdio>
#include <exception>
#include <limits>
#include <new>
#include <utility>

#include <OpenGL.hpp>
#include <Vulkan/Window.hpp>

#include "DeviceHostInternal.hpp"
#include "GlfwAccess.hpp"
#include "GraphicsAdapter.hpp"
#include "HostOperation.hpp"
#include "VulkanHostInternal.hpp"

namespace Physara::Platform
{

    static constexpr std::array<std::string_view, 18> StageNames = {
        "Validation", "Reservation", "GlfwInitialization",
        "WindowCreation", "ContextActivation", "EntryLoading",
        "EnvironmentQuery", "SwapInterval", "Ready",
        "Shutdown", "InputSetup", "EventPolling",
        "EventWait", "RequestApplication", "RhiCreation", "RhiShutdown", "Presentation", "Unknown"};

    // 将槽索引与分配代写入同一有界正文, 不为诊断建立动态字符串.
    static void AppendIdentity(Physara::Core::BoundedText &text, WindowId identity) noexcept
    {
        std::array<char, 32> number{};
        text.Append(" window=");
        auto result = std::to_chars(number.data(), number.data() + number.size(), identity.index);
        text.Append({number.data(), static_cast<std::size_t>(result.ptr - number.data())});
        text.Append("@");
        result = std::to_chars(number.data(), number.data() + number.size(), identity.generation);
        text.Append({number.data(), static_cast<std::size_t>(result.ptr - number.data())});
    }

    // 两条路径都将逻辑尺寸传给 GLFW 的 int 参数, 并用同一上限分配呈现槽.
    std::optional<HostError> Detail::ValidateDescription(const HostDesc &desc) noexcept
    {
        constexpr auto MaxDimension = static_cast<std::uint32_t>(std::numeric_limits<int>::max());
        if (desc.clientWidthLogical == 0 || desc.clientHeightLogical == 0 || desc.clientWidthLogical > MaxDimension ||
            desc.clientHeightLogical > MaxDimension || desc.title.find('\0') != std::string_view::npos)
        {
            return Detail::MakeError(nullptr, HostErrorReason::InvalidConfiguration, HostStage::Validation,
                                     "Initial logical size must be positive and fit int; title must not contain NUL");
        }
        if (desc.presentationSlotCount == 0 || desc.presentationSlotCount > MaxPresentationSlots)
        {
            return Detail::MakeError(nullptr, HostErrorReason::InvalidConfiguration, HostStage::Validation,
                                     "Presentation slot count exceeds the supported range");
        }
        return std::nullopt;
    }

    /// @brief 依次建立 GL 窗口, 当前上下文, 设备与输入. 失败时工厂按已取得的所有权回滚.
    static std::optional<HostError> StartNativeHost(Detail::DeviceHostState &state, const HostDesc &desc)
    {
        // 固定进入顺序与统一回滚是一项完整算法, 保留在一起便于核对每个已取得阶段.
        auto error = Detail::InitializeGlfw(state);
        if (!error)
        {
            error = Detail::CreateGlfwWindow(state, desc, Detail::WindowApi::OpenGL);
        }
        if (!error)
        {
            error = Detail::ActivateContext(state);
        }
        if (!error)
        {
            error = Detail::LoadGlEntries(state);
        }
        if (!error)
        {
            // 在创建任何 RHI 资源之前核对实际 GL 环境和执行设备. 失败时由工厂撤销当前上下文.
            error = Detail::InspectEnvironment(state);
        }
        if (!error)
        {
            state.stage = HostStage::RhiCreation;
            error = Detail::InitializeResourceDevice(state);
        }
        if (!error)
        {
            error = Detail::RequestSwapInterval(state, desc.vsync);
        }
        if (!error)
        {
            error = Detail::InitializeWindowInput(state);
        }
        if (!error)
        {
            // 以现有窗口和已激活的 context 读回启动值, 字段确认结果留在实时快照.
            Detail::InspectWindowSettings(state, desc);
        }
        return error;
    }

    /// @brief 输出 GL 环境和窗口代. Vulkan 在自身装配完成后单独报告设备及队列族.
    static void ReportReady(Physara::Core::Diagnostics &diagnostics, const HostInfo &info) noexcept
    {
        Physara::Core::BoundedText message("DeviceHost.Ready");
        AppendIdentity(message, info.identity);
        static_cast<void>(diagnostics.Write(Physara::Core::Severity::Info, message.View()));
        static_cast<void>(diagnostics.Write(Core::Severity::Info, Detail::DescribeSelection(info.adapter).View()));
        const std::array<std::pair<std::string_view, std::string_view>, 4> environment = {
            {{"vendor", info.vendor.View()},
             {"renderer", info.renderer.View()},
             {"version", info.version.View()},
             {"GLSL", info.shadingLanguageVersion.View()}}};
        for (const auto &[name, text] : environment)
        {
            Physara::Core::BoundedText value("DeviceHost.Environment");
            AppendIdentity(value, info.identity);
            value.Append(" ");
            value.Append(name);
            value.Append("=");
            value.Append(text);
            static_cast<void>(diagnostics.Write(Physara::Core::Severity::Info, value.View()));
        }
    }
}

namespace Physara::Platform::Detail
{
    HostError MakeError(const DeviceHostState *state, HostErrorReason reason, HostStage stage, std::string_view message,
                        std::source_location source) noexcept
    {
        HostError error;
        error.reason = reason;
        error.stage = stage;
        error.context = {Core::BoundedText(message), std::nullopt, source};
        if (state != nullptr)
        {
            if (state->info.identity.IsValid())
            {
                error.attempt = state->info.identity;
            }
            error.elapsedSeconds =
                std::chrono::duration<double>(std::chrono::steady_clock::now() - state->started).count();
        }
        return error;
    }

    void ReportError(Core::Diagnostics &diagnostics, const HostError &error) noexcept
    {
        const auto text = DescribeHostError(error);
        static_cast<void>(diagnostics.Write(Core::Severity::Error, text.View(), error.context.source));
    }

    void AttachCleanupFailure(HostError &primary, const HostError &cleanup) noexcept
    {
        if (!primary.cleanupError)
        {
            primary.cleanupError = cleanup.context;
            primary.additionalCleanupErrors = cleanup.additionalNativeErrors;
        }
        else
        {
            constexpr auto max = std::numeric_limits<std::uint64_t>::max();
            const auto count = cleanup.additionalNativeErrors == max ? max : cleanup.additionalNativeErrors + 1;
            primary.additionalCleanupErrors += std::min(count, max - primary.additionalCleanupErrors);
        }
    }

    void MergeCleanupError(std::optional<HostError> &first, std::optional<HostError> next) noexcept
    {
        // 子阶段可能已合并多次失败. 有主错时将整组计入附加数, 不用最后一次失败覆盖首因.
        if (!next)
        {
            return;
        }
        if (!first)
        {
            first = std::move(next);
            return;
        }
        constexpr auto MaxCount = std::numeric_limits<std::uint64_t>::max();
        const auto additional = next->additionalNativeErrors == MaxCount ? MaxCount : next->additionalNativeErrors + 1;
        first->additionalNativeErrors += std::min(additional, MaxCount - first->additionalNativeErrors);
    }

    [[noreturn]] void TerminateForContract(std::string_view message) noexcept
    {
        static_cast<void>(std::fwrite(message.data(), 1, message.size(), stderr));
        static_cast<void>(std::fwrite("\n", 1, 1, stderr));
        std::terminate();
    }

    DeviceHost::CreateResult DeviceHostFactory::Create(const HostDesc &desc, Core::Diagnostics &diagnostics) noexcept
    {
        const auto started = std::chrono::steady_clock::now();
        std::unique_ptr<DeviceHost> host;
        // 所有阶段失败都经过同一逆序释放入口, 保留首错并附上清理故障.
        const auto fail = [&](HostError error) -> DeviceHost::CreateResult
        {
            if (host)
            {
                if (auto cleanup = ReleaseNativeState(*host->m_State))
                {
                    AttachCleanupFailure(error, *cleanup);
                }
            }
            error.elapsedSeconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
            ReportError(diagnostics, error);
            return error;
        };
        try
        {
            if (auto error = ValidateDescription(desc))
            {
                return fail(*error);
            }
            auto state = std::make_unique<DeviceHostState>(diagnostics);
            state->started = started;
            state->presentation.slotCount = desc.presentationSlotCount;
            host = std::unique_ptr<DeviceHost>(new DeviceHost(std::move(state)));
            if (auto error = ReserveProcess(*host->m_State))
            {
                return fail(*error);
            }
            if (auto error = StartNativeHost(*host->m_State, desc))
            {
                return fail(*error);
            }
            host->m_State->info.creationSeconds =
                std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
            host->m_State->stage = HostStage::Ready;
            host->m_State->ready = true;
            ReportReady(diagnostics, host->m_State->info);
            return host;
        }
        catch (const std::bad_alloc &)
        {
            return fail(MakeError(host ? host->m_State : nullptr, HostErrorReason::OutOfMemory,
                                  host ? host->m_State->stage : HostStage::Reservation, "Host allocation failed"));
        }
        catch (const std::exception &error)
        {
            return fail(MakeError(host ? host->m_State : nullptr, HostErrorReason::InternalFailure,
                                  host ? host->m_State->stage : HostStage::Reservation, error.what()));
        }
        catch (...)
        {
            return fail(MakeError(host ? host->m_State : nullptr, HostErrorReason::InternalFailure,
                                  host ? host->m_State->stage : HostStage::Reservation,
                                  "Unknown host initialization failure"));
        }
    }

    GLFWwindow *GlfwAccess::Borrow(DeviceHost &host, InputBoundary *inputBoundary) noexcept
    {
        const auto &state = *host.m_State;
        if (state.ownerThread != std::this_thread::get_id() || !state.ready)
        {
            return nullptr;
        }
        if (inputBoundary)
        {
            // 回调也会在宿主操作内借用. 由 owner 线程一次读取发布与等待进度, 不消费待发布的事件.
            *inputBoundary = {state.input.PublishedSequence(), state.input.PendingEventCount(), state.completedWaits};
        }
        return state.window;
    }

}

namespace Physara::Platform
{
    Core::BoundedText DescribeHostError(const HostError &error) noexcept
    {
        // 窗口代定位本次创建, 原生域解释数值. 例如 Vulkan 窗口的创建也可能只有 GLFW 错误.
        const auto stageIndex = static_cast<std::size_t>(error.stage);
        Core::BoundedText message("DeviceHost.");
        message.Append(StageNames[stageIndex < StageNames.size() - 1 ? stageIndex : StageNames.size() - 1]);
        if (error.attempt)
        {
            AppendIdentity(message, *error.attempt);
        }
        if (error.context.nativeCode)
        {
            switch (error.context.nativeCode->domain)
            {
            case Core::NativeErrorDomain::Glfw: message.Append(" GLFW="); break;
            case Core::NativeErrorDomain::OpenGL: message.Append(" GL="); break;
            case Core::NativeErrorDomain::Vulkan: message.Append(" Vulkan="); break;
            case Core::NativeErrorDomain::Win32: message.Append(" Win32="); break;
            case Core::NativeErrorDomain::HResult: message.Append(" HRESULT="); break;
            }
            std::array<char, 32> number{};
            const auto result =
                std::to_chars(number.data(), number.data() + number.size(), error.context.nativeCode->value);
            message.Append({number.data(), static_cast<std::size_t>(result.ptr - number.data())});
        }
        if (error.requestIndex)
        {
            std::array<char, 32> number{};
            const auto result = std::to_chars(number.data(), number.data() + number.size(), *error.requestIndex);
            message.Append(" request=");
            message.Append({number.data(), static_cast<std::size_t>(result.ptr - number.data())});
        }
        message.Append(": ");
        message.Append(error.context.description.View());
        if (error.cleanupError)
        {
            message.Append("; cleanup: ");
            message.Append(error.cleanupError->description.View());
        }
        return message;
    }

    // 两种构造都只移动唯一所有者. 回调和 GlfwAccess 继续借用创建时的同一地址.
    DeviceHost::DeviceHost(std::unique_ptr<Detail::DeviceHostState> state) noexcept
        : m_OpenGL(std::move(state)), m_State(m_OpenGL.get())
    {
    }

    DeviceHost::DeviceHost(std::unique_ptr<Detail::VulkanDeviceHost> host) noexcept
        : m_Vulkan(std::move(host)), m_State(&m_Vulkan->m_State->host)
    {
    }

    DeviceHost::~DeviceHost()
    {
        if (m_State->ownerThread != std::this_thread::get_id())
        {
            Detail::TerminateForContract("DeviceHost destroyed on a non-owner thread");
        }
        if (m_State->operationActive)
        {
            Detail::TerminateForContract("DeviceHost destroyed during an active native operation");
        }
        static_cast<void>(Shutdown());
        if (!m_State->stopped)
        {
            Detail::TerminateForContract("DeviceHost destroyed with external RHI owners or an unfinished RHI drain");
        }
    }

    DeviceHost::CreateResult DeviceHost::Create(const HostDesc &desc, Core::Diagnostics &diagnostics) noexcept
    {
        // 在接触窗口系统前完成分派. 显式路径创建失败时保留原拒因, 不再尝试其它后端.
        if (desc.backend == GraphicsBackend::OpenGL)
        {
            return Detail::DeviceHostFactory::Create(desc, diagnostics);
        }
        if (desc.backend != GraphicsBackend::Vulkan)
        {
            return Detail::MakeError(nullptr, HostErrorReason::InvalidConfiguration, HostStage::Validation,
                                     "Unknown graphics backend");
        }
        auto result = Detail::VulkanDeviceHost::Create(desc, diagnostics);
        if (auto *error = std::get_if<HostError>(&result))
        {
            return *error;
        }
        auto &owner = std::get<std::unique_ptr<Detail::VulkanDeviceHost>>(result);
        try
        {
            return std::unique_ptr<DeviceHost>(new DeviceHost(std::move(owner)));
        }
        catch (const std::bad_alloc &)
        {
            return Detail::MakeError(&owner->m_State->host, HostErrorReason::OutOfMemory, HostStage::RhiCreation,
                                     "Vulkan host allocation failed");
        }
    }

    std::optional<HostError> DeviceHost::Shutdown() noexcept
    {
        if (m_Vulkan)
        {
            return m_Vulkan->Shutdown();
        }
        if (m_State->ownerThread != std::this_thread::get_id())
        {
            return Detail::MakeError(m_State, HostErrorReason::WrongThread, HostStage::Shutdown,
                                     "Shutdown requires the host owner thread");
        }
        if (m_State->operationActive)
        {
            return Detail::MakeError(m_State, HostErrorReason::ReentrantCall, HostStage::Shutdown,
                                     "Shutdown is not reentrant");
        }
        OperationScope scope(*m_State, HostStage::Shutdown);
        try
        {
            // 排空待重试和最终清理出错都带诊断. 由释放路径在收拢窗口及设备后单独标记 stopped.
            auto error = Detail::ReleaseNativeState(*m_State);
            if (error)
            {
                Detail::ReportError(m_State->diagnostics, *error);
            }
            return error;
        }
        catch (...)
        {
            Detail::TerminateForContract("DeviceHost release synchronization failed");
        }
    }

    bool DeviceHost::IsReady() const noexcept
    {
        return m_State->ready;
    }

    bool DeviceHost::IsStopped() const noexcept
    {
        return m_State->stopped;
    }

    HostInfo DeviceHost::GetInfo() const noexcept
    {
        return m_State->info;
    }

    const WindowSettings *DeviceHost::GetWindowSettings() const noexcept
    {
        return m_State->ownerThread == std::this_thread::get_id() && m_State->ready ?
                   &m_State->windowSettings : nullptr;
    }

    RHI::Device *DeviceHost::GetDevice() const noexcept
    {
        if (m_State->ownerThread != std::this_thread::get_id() || !m_State->ready)
        {
            return nullptr;
        }
        return m_State->validatedDevice.Get();
    }

    RHI::FormatSupport DeviceHost::QueryCubeFormatSupport(RHI::Format format, std::uint32_t &maxEdge) const noexcept
    {
        if (m_Vulkan)
        {
            maxEdge = 0;
            if (!GetDevice())
            {
                return RHI::FormatSupport::None;
            }
            const auto &adapter = m_Vulkan->m_State->adapter;
            // 环境贴图按完整六面和线性采样查询. 原生尺寸还须受 cube 专用边长限制.
            auto result = RHI::Vulkan::InspectImage(adapter, {format, VK_IMAGE_USAGE_SAMPLED_BIT |
                VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, 1, 1,
                RHI::TextureDimension::TextureCube, 6, 1, 1, false, true});
            if (const auto *image = std::get_if<VkImageFormatProperties>(&result))
            {
                maxEdge = (std::min)({image->maxExtent.width, image->maxExtent.height,
                                      adapter.properties.limits.maxImageDimensionCube});
                return GetDevice()->QueryFormatSupport(format);
            }
            return RHI::FormatSupport::None;
        }
        return RHI::OpenGL::QueryCubeFormatSupport(GetDevice() ? m_State->rawDevice.Get() : nullptr, format, maxEdge);
    }

    bool DeviceHost::SupportsDirectCompute() const noexcept
    {
        if (m_Vulkan)
        {
            return GetDevice() != nullptr; // 同一已启用队列族已验证 Graphics 和 Compute.
        }
        return RHI::OpenGL::SupportsDirectCompute(GetDevice() ? m_State->rawDevice.Get() : nullptr);
    }

    RHI::FormatSupport DeviceHost::QueryStorageImageFormatSupport(RHI::Format format,
        RHI::TextureDimension dimension, std::uint32_t &maxLayers) const noexcept
    {
        if (m_Vulkan)
        {
            maxLayers = 0;
            auto *device = GetDevice();
            if (!device || (dimension != RHI::TextureDimension::Texture2D &&
                            dimension != RHI::TextureDimension::Texture2DArray))
            {
                return RHI::FormatSupport::None;
            }
            const auto &adapter = m_Vulkan->m_State->adapter;
            // 当前消费方同时要求采样与存储. 原子操作能力单独探查, 普通存储不依赖该附加位.
            RHI::Vulkan::ImageUse request{format, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT |
                VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, 1, 1, dimension, 1};
            auto result = RHI::Vulkan::InspectImage(adapter, request);
            if (const auto *image = std::get_if<VkImageFormatProperties>(&result))
            {
                // 驱动接受该用途仍不足以创建后端 UAV. 与实际纹理创建共用设备公布的存储格式集合.
                auto support = device->QueryFormatSupport(format);
                if (!(support & (RHI::FormatSupport::ShaderUavLoad | RHI::FormatSupport::ShaderUavStore)))
                {
                    return RHI::FormatSupport::None;
                }
                maxLayers = dimension == RHI::TextureDimension::Texture2D ? 1u :
                    (std::min)(image->maxArrayLayers, adapter.properties.limits.maxImageArrayLayers);
                request.atomic = true;
                if (std::holds_alternative<VkImageFormatProperties>(RHI::Vulkan::InspectImage(adapter, request)))
                {
                    support = support | RHI::FormatSupport::ShaderAtomic;
                }
                return support;
            }
            return RHI::FormatSupport::None;
        }
        return RHI::OpenGL::QueryStorageImageFormatSupport(GetDevice() ? m_State->rawDevice.Get() : nullptr,
                                                          format, dimension, maxLayers);
    }

    bool DeviceHost::QueryDepthArrayLimits(RHI::Format format, std::uint32_t &maxEdge,
                                           std::uint32_t &maxLayers) const noexcept
    {
        // GetDevice 检查线程和就绪状态. 格式表由同一宿主的原生根持有, 帧准备只取回两个数值.
        if (m_Vulkan)
        {
            maxEdge = maxLayers = 0;
            if (!GetDevice())
            {
                return false;
            }
            const auto &adapter = m_Vulkan->m_State->adapter;
            auto result = RHI::Vulkan::InspectImage(adapter, {format, VK_IMAGE_USAGE_SAMPLED_BIT |
                VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
                VK_IMAGE_USAGE_TRANSFER_DST_BIT, 1, 1, RHI::TextureDimension::Texture2DArray, 1});
            if (const auto *image = std::get_if<VkImageFormatProperties>(&result))
            {
                const auto &limits = adapter.properties.limits;
                maxEdge = (std::min)({image->maxExtent.width, image->maxExtent.height, limits.maxImageDimension2D,
                                      limits.maxFramebufferWidth, limits.maxFramebufferHeight});
                maxLayers = (std::min)(image->maxArrayLayers, limits.maxImageArrayLayers);
                return true;
            }
            return false;
        }
        return RHI::OpenGL::QueryDepthArrayLimits(GetDevice() ? m_State->rawDevice.Get() : nullptr,
                                                 format, maxEdge, maxLayers);
    }

    bool RhiErrorScope::IsClear() const noexcept
    {
        // 同步回调在命令返回前更新计数和 Fatal 锁存. 这里只读取原子事实, 不借此发布其它数据.
        return m_ErrorCount != nullptr && !m_FatalSeen->load(std::memory_order_relaxed) &&
               m_InitialCount != std::numeric_limits<std::uint64_t>::max() &&
               m_ErrorCount->load(std::memory_order_relaxed) == m_InitialCount;
    }

    // 每个 scope 只保存计数起点. 普通失败后的 Close/提交可另取区间, Fatal 则对所有区间持续有效.
    RhiErrorScope DeviceHost::CaptureRhiErrors() const noexcept
    {
        RhiErrorScope scope;
        if (GetDevice() != nullptr)
        {
            scope.m_ErrorCount = &m_State->rhiMessages.ErrorCount();
            scope.m_FatalSeen = &m_State->rhiMessages.FatalSeen();
            scope.m_InitialCount = scope.m_ErrorCount->load(std::memory_order_relaxed);
        }
        return scope;
    }

    // 新候选取得自己的首错正文, 原候选是否失败由调用方已复制的结果保存, 不因重开捕获而复活.
    RhiErrorScope DeviceHost::BeginFrameGraphicsDiagnostics() noexcept
    {
        if (GetDevice() != nullptr)
        {
            m_State->rhiMessages.BeginCapture();
        }
        return CaptureRhiErrors();
    }

    std::optional<Core::BoundedText> DeviceHost::FirstGraphicsError() const noexcept
    {
        return m_State->ownerThread == std::this_thread::get_id() ? m_State->rhiMessages.First() : std::nullopt;
    }

    bool DeviceHost::HasFatalGraphicsError() const noexcept
    {
        return m_State->rhiMessages.FatalSeen().load(std::memory_order_relaxed);
    }

    // 两条路径都返回通用目标和单次凭据. 只有指定槽尚未退休时, Runtime 才应换槽再试.
    DeviceHost::PresentationAcquire DeviceHost::BeginPresentation(std::size_t slotIndex) noexcept
    {
        if (m_Vulkan)
        {
            // 两个原生入口各自拥有操作保护, 不在外层重复进入. 借图中断由宿主保留取得.
            auto acquired = m_Vulkan->BeginPresentation(slotIndex);
            if (const auto *error = std::get_if<HostError>(&acquired))
            {
                return *error;
            }
            if (const auto *status = std::get_if<PresentationStatus>(&acquired))
            {
                return *status == PresentationStatus::Retry && m_Vulkan->m_State->windowPending
                    ? PresentationStatus::WindowPending : *status;
            }
            const auto &frame = std::get<Detail::VulkanFrame>(acquired);
            auto target = m_Vulkan->BorrowTarget(frame.token);
            if (const auto *error = std::get_if<HostError>(&target))
            {
                return *error;
            }
            // Vulkan 的附件由图按实际使用物化. 这里交出本图像的入口和本代像素范围, 不缓存跨帧 framebuffer.
            auto &image = std::get<Detail::VulkanTarget>(target).texture;
            return PresentationFrame{{image, {}, frame.extentPixels, RHI::Vulkan::WindowEntry(*image),
                                       RHI::ResourceStates::Present}, frame.token};
        }
        PresentationAcquire result = PresentationStatus::Retry;
        auto error = RunHostOperation(*m_State, HostStage::Presentation, [&]() -> std::optional<HostError>
        {
            result = Detail::BeginPresentation(*m_State, slotIndex);
            if (const auto *failure = std::get_if<HostError>(&result))
            {
                return *failure;
            }
            return std::nullopt;
        });
        return error ? PresentationAcquire{*error} : std::move(result);
    }

    std::uint64_t DeviceHost::CompletedGraphics() const noexcept
    {
        return m_Vulkan && GetDevice() ? RHI::Vulkan::CompletedGraphics(*m_State->rawDevice) : 0;
    }

    std::optional<HostError> DeviceHost::AuthorizePresentation(PresentationToken token,
                                                              RHI::CommandList &commands) noexcept
    {
        if (!m_Vulkan)
        {
            return {};
        }
        return RunHostOperation(*m_State, HostStage::Presentation,
                                [&] { return Detail::AuthorizeEditor(*m_Vulkan->m_State, token, commands); });
    }

    std::optional<HostError> DeviceHost::PrepareSubmission(PresentationToken token, RHI::CommandList &commands,
                                                         bool frameSucceeded) noexcept
    {
        return RunHostOperation(*m_State, HostStage::Presentation,
                                [&] {
            return m_Vulkan ? Detail::PrepareEditorSubmission(*m_Vulkan->m_State, token, commands, frameSucceeded)
                            : Detail::PrepareSubmission(*m_State, token, commands, frameSucceeded);
        });
    }

    // 分开读取 error 与回执. GL 可能带回保护前缀的票据, Vulkan 在受理后报错时由宿主和队列保活.
    PresentationSubmission DeviceHost::SubmitPresentation(PresentationToken token,
                                                          std::optional<HostError> &error) noexcept
    {
        PresentationSubmission result;
        error = RunHostOperation(*m_State, HostStage::Presentation, [&]() -> std::optional<HostError>
        {
            std::optional<HostError> failure;
            if (m_Vulkan)
            {
                return Detail::SubmitEditor(*m_Vulkan->m_State, token, result);
            }
            result = Detail::SubmitPresentation(*m_State, token, failure);
            return failure;
        });
        return result;
    }

    PresentationResult DeviceHost::Present(PresentationToken token, std::optional<HostError> &error) noexcept
    {
        // 原生呈现可能已入队且返回过期. 保留实际结果和等待时间, 不改变先前的图形接受事实.
        if (m_Vulkan)
        {
            const auto result = m_Vulkan->Present(token, error);
            const bool success = result.result == VK_SUCCESS || result.result == VK_SUBOPTIMAL_KHR;
            return {result.ticket, result.attempted && success, result.attempted, result.waitSeconds,
                    result.attempted ? std::optional<std::int32_t>(result.result) : std::nullopt};
        }
        PresentationResult result;
        error = RunHostOperation(*m_State, HostStage::Presentation, [&]() -> std::optional<HostError>
        {
            std::optional<HostError> failure;
            result = Detail::Present(*m_State, token, failure);
            return failure;
        });
        return result;
    }

    std::optional<HostError> DeviceHost::CancelPresentation(PresentationToken token) noexcept
    {
        if (m_Vulkan)
        {
            return m_Vulkan->CancelPresentation(token);
        }
        return RunHostOperation(*m_State, HostStage::Presentation,
                                [&] { return Detail::CancelPresentation(*m_State, token); });
    }

    DeviceHost::PollResult DeviceHost::PollEvents() noexcept
    {
        return Detail::PollWindowEvents(*m_State);
    }

    DeviceHost::PollResult Detail::PollWindowEvents(DeviceHostState &state) noexcept
    {
        // 等待期间累积的事件也归本次发布. 先分发并补查窗口事实, 失败时不交付部分事件.
        std::optional<HostFrameInput> frame;
        auto error = RunHostOperation(state, HostStage::EventPolling,
                                       [&]() -> std::optional<HostError>
                                       {
                                           if (auto failure = Detail::PollNativeInput(state))
                                           {
                                               return failure;
                                           }
                                           // Publish 切换写入区, 让返回的事件视图在下一次轮询前保持稳定.
                                           frame = state.input.Publish();
                                           if (!frame)
                                           {
                                               if (auto failure = Detail::TakeInputFault(state))
                                               {
                                                   return failure;
                                               }
                                               return Detail::MakeError(&state, HostErrorReason::InternalFailure,
                                                                        HostStage::EventPolling,
                                                                        "Publication failed without input fault");
                                           }
                                           return std::nullopt;
                                       });
        if (error)
        {
            return *error;
        }
        return *frame;
    }

    std::optional<HostError> DeviceHost::WaitForEvents(double timeoutSeconds) noexcept
    {
        return RunHostOperation(*m_State, HostStage::EventWait,
                                 [&]
                                 { return Detail::WaitNativeInput(*m_State, timeoutSeconds); });
    }
    std::optional<HostError> DeviceHost::ApplyDeferredRequests(std::span<const HostRequest> requests) noexcept
    {
        return RunHostOperation(*m_State, HostStage::RequestApplication,
                                 [&]
                                 { return Detail::ApplyNativeRequests(*m_State, requests); });
    }

    // 两项设置共用宿主操作检查. 只有命中当前窗口代的意图才进入原生字段入口.
    std::optional<HostError> DeviceHost::ApplyWindowTitle(const SetWindowTitle &request) noexcept
    {
        return RunHostOperation(*m_State, HostStage::RequestApplication, [&]() -> std::optional<HostError>
        {
            if (request.window != m_State->info.identity)
            {
                return Detail::MakeError(m_State, HostErrorReason::RequestRejected, HostStage::RequestApplication,
                                         "Title request belongs to an expired window");
            }
            return Detail::ApplyWindowTitle(*m_State, request.title);
        });
    }

    std::optional<HostError> DeviceHost::ApplyWindowIcon(std::span<unsigned char> small,
                                                        std::span<unsigned char> large) noexcept
    {
        return RunHostOperation(*m_State, HostStage::RequestApplication, [&]() -> std::optional<HostError>
        {
            if (small.size() != 16 * 16 * 4 || large.size() != 32 * 32 * 4)
            {
                return Detail::MakeError(m_State, HostErrorReason::RequestRejected, HostStage::RequestApplication,
                                         "Expected 16 and 32 pixel RGBA window icons");
            }
            // 两种后端都向既有窗口设置图标. GLFW 在调用内复制像素, 可写指针只用于适配 GLFWimage.
            // 本次原生错误单独取回, 调用方据此报告标志设置失败.
            const GLFWimage images[]{{16, 16, small.data()}, {32, 32, large.data()}};
            Detail::BeginNativeOperation(*m_State);
            glfwSetWindowIcon(m_State->window, 2, images);
            return Detail::TakeNativeError(*m_State, HostErrorReason::RequestRejected, HostStage::RequestApplication);
        });
    }

    std::optional<HostError> DeviceHost::ApplyWindowVSync(SetWindowVSync request) noexcept
    {
        return RunHostOperation(*m_State, HostStage::RequestApplication, [&]() -> std::optional<HostError>
        {
            if (request.window != m_State->info.identity)
            {
                return Detail::MakeError(m_State, HostErrorReason::RequestRejected, HostStage::RequestApplication,
                                         "VSync request belongs to an expired window");
            }
            return Detail::ApplyWindowVSync(*m_State, request.enabled);
        });
    }
}
