#include "DeviceHostInternal.hpp"

/// @file
/// @brief 将两个后端的原生计数和上传容量交给帧调度, 用同一诊断回调记录区间错误与永久 Fatal.
/// 此处还负责 GL 上下文上的资源根装配和收尾. Vulkan 的原生根和队列由 VulkanDeviceHost 收拢.

#include <limits>

#include <OpenGL.hpp>
#include <Validation.hpp>
#include <Vulkan/Window.hpp>

namespace Physara::Platform
{
    RHI::GraphicsOperationCounts DeviceHost::ReadGraphicsCounts() const noexcept
    {
        if (m_Vulkan && GetDevice())
        {
            return RHI::Vulkan::ReadGraphicsCounts(*m_State->rawDevice);
        }
        return GetDevice() ? RHI::OpenGL::ReadGraphicsCounts(m_State->rawDevice.Get()) : RHI::GraphicsOperationCounts{};
    }

    RHI::GraphicsUploadStorage DeviceHost::ReadUploadStorage() const noexcept
    {
        if (m_Vulkan && GetDevice())
        {
            return RHI::Vulkan::ReadUploadStorage(*m_State->rawDevice);
        }
        return GetDevice() ? RHI::OpenGL::ReadUploadStorage(m_State->rawDevice.Get()) : RHI::GraphicsUploadStorage{};
    }

    // 预检只借用本轮的有序账单. GL 只用字节数, Vulkan 还按实际对齐判断直接写入与分块占用.
    UploadAdmission DeviceHost::CheckUploadCapacity(std::size_t chunkSize,
                                                     std::span<const std::size_t> textureWrites,
                                                     std::span<const std::size_t> bufferWrites,
                                                     std::span<const std::uint8_t> texels,
                                                     std::span<const std::uint8_t> aligned) const noexcept
    {
        if (GetDevice() == nullptr)
        {
            return UploadAdmission::InvalidState;
        }
        if (m_Vulkan)
        {
            switch (RHI::Vulkan::CheckUploadCapacity(*m_State->rawDevice, chunkSize, textureWrites,
                                                       bufferWrites, texels, aligned))
            {
            case RHI::Vulkan::UploadAdmission::Ready: return UploadAdmission::Ready;
            case RHI::Vulkan::UploadAdmission::Pending: return UploadAdmission::Pending;
            case RHI::Vulkan::UploadAdmission::ExceedsLimit: return UploadAdmission::ExceedsLimit;
            case RHI::Vulkan::UploadAdmission::InvalidState: return UploadAdmission::InvalidState;
            }
            return UploadAdmission::InvalidState;
        }
        switch (RHI::OpenGL::CheckUploadCapacity(m_State->rawDevice.Get(), chunkSize, textureWrites, bufferWrites))
        {
        case RHI::OpenGL::UploadAdmission::Ready: return UploadAdmission::Ready;
        case RHI::OpenGL::UploadAdmission::Pending: return UploadAdmission::Pending;
        case RHI::OpenGL::UploadAdmission::ExceedsLimit: return UploadAdmission::ExceedsLimit;
        case RHI::OpenGL::UploadAdmission::InvalidState: return UploadAdmission::InvalidState;
        }
        return UploadAdmission::InvalidState;
    }
}

namespace Physara::Platform::Detail
{
    // 同步诊断先写停止事实和候选首错, 最后尝试日志输出, 日志后端失败不影响帧判定.
    void RhiMessageAdapter::Message(RHI::MessageSeverity severity, const char *message) noexcept
    {
        const std::string_view text = message != nullptr ? message : "RHI diagnostic without text";
        if (severity == RHI::MessageSeverity::Fatal)
        {
            // 日志可能失败或被覆盖. 永久停止事实独立于本轮错误捕获和原生设备健康.
            m_FatalSeen.store(true, std::memory_order_relaxed);
        }
        const bool failed = severity == RHI::MessageSeverity::Error || severity == RHI::MessageSeverity::Fatal;
        if (failed)
        {
            // 日志写入或诊断环挤出不影响录制方发现失败. 计数饱和后区间直接拒绝继续.
            auto count = m_ErrorCount.load(std::memory_order_relaxed);
            while (count != std::numeric_limits<std::uint64_t>::max())
            {
                if (m_ErrorCount.compare_exchange_weak(count, count + 1, std::memory_order_relaxed))
                {
                    break;
                }
            }
        }
        if (m_Capturing && failed)
        {
            if (!m_First)
            {
                m_First.emplace(text);
            }
            else if (m_Additional != std::numeric_limits<std::uint64_t>::max())
            {
                ++m_Additional;
            }
        }
        // 先保存有界主错, 日志写入失败不能替换原始 RHI 结果.
        const auto level = severity == RHI::MessageSeverity::Fatal     ? Core::Severity::Critical
                           : severity == RHI::MessageSeverity::Error   ? Core::Severity::Error
                           : severity == RHI::MessageSeverity::Warning ? Core::Severity::Warning
                                                                       : Core::Severity::Info;
        static_cast<void>(m_Diagnostics.Write(level, text));
    }

    void RhiMessageAdapter::BeginCapture() noexcept
    {
        // 生命周期操作或独立帧候选重新捕获首错, 贯穿宿主寿命的计数和 Fatal 继续保留.
        m_First.reset();
        m_Additional = 0;
        m_Capturing = true;
    }

    void RhiMessageAdapter::EndCapture() noexcept
    {
        m_Capturing = false;
    }

    // 供原生后端在每次受限操作前确认 owner 线程与实际 current context.
    static bool IsResourceContextCurrent(void *user) noexcept
    {
        const auto &state = *static_cast<DeviceHostState *>(user);
        return state.ownerThread == std::this_thread::get_id() && glfwGetCurrentContext() == state.window;
    }

    // 首个 RHI 回调优先于兜底正文, 原生错误码独立保存, 不依赖日志写入成功.
    static HostError ResourceError(DeviceHostState &state, HostErrorReason reason, std::string_view fallback,
                                   std::uint32_t nativeCode = 0) noexcept
    {
        const auto &first = state.rhiMessages.First();
        auto error = MakeError(&state, reason, state.stage, first ? first->View() : fallback);
        error.additionalNativeErrors = state.rhiMessages.Additional();
        if (nativeCode != 0)
        {
            error.context.nativeCode = Core::NativeErrorCode{Core::NativeErrorDomain::OpenGL, nativeCode};
        }
        return error;
    }

    std::optional<HostError> InitializeResourceDevice(DeviceHostState &state)
    {
        state.stage = HostStage::RhiCreation;
        state.rhiMessages.BeginCapture();
        std::uint32_t nativeError = 0;
        const RHI::OpenGL::DeviceDesc desc{&state.rhiMessages, {&state, IsResourceContextCurrent}};
        state.rawDevice = RHI::OpenGL::CreateDevice(desc, &nativeError);
        if (state.rawDevice)
        {
            {
                state.validatedDevice = RHI::Validation::CreateValidationLayer(state.rawDevice.Get());
            }
        }
        state.rhiMessages.EndCapture();
        if (!state.validatedDevice)
        {
            return ResourceError(state, HostErrorReason::RhiCreation, "RHI device or validation creation failed",
                                 nativeError);
        }
        return std::nullopt;
    }

    bool HasExternalRhiOwners(const DeviceHostState &state) noexcept
    {
        // 调用方必须先收拢用户. 此处只验证已知根引用关系, 不作为并发停止协议.
        return (state.validatedDevice && state.validatedDevice->GetRefCount() != 1) ||
               (state.rawDevice &&
                RHI::OpenGL::CheckShutdownPreconditions(state.rawDevice.Get(), state.validatedDevice ? 2ul : 1ul) !=
                    RHI::OpenGL::ShutdownPrecondition::Ready);
    }

    std::optional<HostError> ReleaseResourceDevice(DeviceHostState &state)
    {
        // 调用者已完成外部引用预检. 先恢复 owner context, 再 drain; 不可用时由 Host 最终销毁 context.
        // Fatal 只禁止新帧, 不能在这里代替后端健康判断; 仍可用的设备必须完成真实收拢.
        if (!state.rawDevice)
        {
            return std::nullopt;
        }
        state.stage = HostStage::RhiShutdown;
        state.rhiMessages.BeginCapture();
        std::optional<HostError> first;
        BeginNativeOperation(state);
        if (state.window != nullptr && glfwGetCurrentContext() != state.window)
        {
            {
                glfwMakeContextCurrent(state.window);
            }
        }
        first = TakeNativeError(state, HostErrorReason::RhiShutdown, state.stage);
        const bool current = !first && state.window != nullptr && glfwGetCurrentContext() == state.window;
        if (!current && !first)
        {
            first =
                MakeError(&state, HostErrorReason::RhiShutdown, state.stage,
                          "Owning context unavailable during final RHI shutdown; releasing context without GL cleanup");
        }
        std::uint32_t nativeError = 0;
        const auto result = RHI::OpenGL::DrainDeviceWork(
            state.rawDevice.Get(),
            current ? RHI::OpenGL::ShutdownMode::Normal : RHI::OpenGL::ShutdownMode::ContextUnavailable, &nativeError);
        if (result != RHI::OpenGL::DrainResult::Ready)
        {
            // 此时两份根引用、adapter 和窗口仍须一起存活, 不能让重试面对已销毁的 callback/context.
            state.rhiMessages.EndCapture();
            return MakeError(&state, HostErrorReason::RhiDrainPending, state.stage,
                             "RHI drain incomplete; retain host and retry Shutdown before destruction");
        }
        if (nativeError != 0 || state.rhiMessages.First())
        {
            MergeCleanupError(first,
                              ResourceError(state, HostErrorReason::RhiShutdown, "RHI cleanup failed", nativeError));
        }
        state.validatedDevice.Reset();
        state.rawDevice.Reset();
        state.rhiMessages.EndCapture();
        return first;
    }
}
