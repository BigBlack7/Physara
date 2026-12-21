#include "DeviceHostInternal.hpp"

/// @file
/// @brief 两条后端路径共用进程占用, GLFW 错误捕获与窗口身份分配.
/// 窗口先于图形对象建立, 在各自的设备清理完成后再按创建时的 API 释放.

#include <limits>
#include <mutex>
#include <stdexcept>
#include <string>

namespace Physara::Platform::Detail
{
    /// @brief 进程内唯一的宿主占用和窗口代分配源. active 借用至原错误回调恢复后.
    struct GlfwProcessState
    {
        std::mutex mutex;
        DeviceHostState *active = nullptr;
        std::uint64_t lastGeneration = 0;
    };

    static GlfwProcessState s_Process;

    // GLFW 的错误描述只在回调期间有效. 锁内只保存首错/计数, 不再调用 GLFW 或日志消费者.
    static void CaptureGlfwError(int code, const char *description) noexcept
    {
        try
        {
            std::scoped_lock lock(s_Process.mutex);
            if (s_Process.active == nullptr)
            {
                return;
            }
            auto &capture = s_Process.active->capture;
            if (!capture.first)
            {
                capture.first = Physara::Core::ErrorContext{
                    Physara::Core::BoundedText(description != nullptr ? description : "GLFW error without text"),
                    Physara::Core::NativeErrorCode{Physara::Core::NativeErrorDomain::Glfw, code}, capture.source};
            }
            else if (capture.additional != std::numeric_limits<std::uint64_t>::max())
            {
                ++capture.additional;
            }
        }
        catch (...)
        {
            TerminateForContract("GLFW error capture synchronization failed");
        }
    }

    // 只允许实际 claim owner 解除进程占用, 失败不触碰其他宿主的状态.
    static bool ReleaseProcess(DeviceHostState &state)
    {
        std::scoped_lock lock(s_Process.mutex);
        if (s_Process.active != &state || !state.ownsProcess)
        {
            return false;
        }
        s_Process.active = nullptr;
        state.ownsProcess = false;
        return true;
    }

}

namespace Physara::Platform::Detail
{
    std::optional<HostError> ReserveProcess(DeviceHostState &state)
    {
        // 在同一临界区分配身份并占用进程. 后续创建即使失败也不退回代号.
        {
            std::scoped_lock lock(s_Process.mutex);
            if (s_Process.active != nullptr)
            {
                return MakeError(&state, HostErrorReason::AlreadyActive, HostStage::Reservation,
                                 "Only one initializing or active DeviceHost is supported");
            }
            if (!Core::AdvanceGeneration(s_Process.lastGeneration))
            {
                return MakeError(&state, HostErrorReason::IdentityExhausted, HostStage::Reservation,
                                 "Window identity generation exhausted");
            }
            state.info.identity = {0, s_Process.lastGeneration};
            state.ownsProcess = true;
            s_Process.active = &state;
        }
        return std::nullopt;
    }

    void BeginNativeOperation(DeviceHostState &state, std::source_location source)
    {
        std::scoped_lock lock(s_Process.mutex);
        state.capture.first.reset();
        state.capture.additional = 0;
        state.capture.source = source;
    }

    std::optional<HostError> TakeNativeError(DeviceHostState &state, HostErrorReason reason, HostStage stage)
    {
        std::scoped_lock lock(s_Process.mutex);
        if (!state.capture.first)
        {
            return std::nullopt;
        }
        auto error = MakeError(&state, reason, stage, "");
        error.context = *state.capture.first;
        error.additionalNativeErrors = state.capture.additional;
        return error;
    }

    std::optional<HostError> InitializeGlfw(DeviceHostState &state)
    {
        // 回调的安装早于 GLFW 初始化. 初始化失败也必须按安装记录恢复原回调.
        state.stage = HostStage::GlfwInitialization;
        BeginNativeOperation(state);
        state.previousCallback = glfwSetErrorCallback(CaptureGlfwError);
        state.callbackInstalled = true;
        state.initialized = glfwInit() == GLFW_TRUE;
        if (auto error = TakeNativeError(state, HostErrorReason::GlfwInitialization, state.stage))
        {
            return error;
        }
        if (!state.initialized)
        {
            return MakeError(&state, HostErrorReason::GlfwInitialization, state.stage,
                             "glfwInit returned false without an error description");
        }
        return std::nullopt;
    }

    std::optional<HostError> CreateGlfwWindow(DeviceHostState &state, const HostDesc &desc, WindowApi api)
    {
        state.stage = HostStage::WindowCreation;
        const std::string title(desc.title);
        BeginNativeOperation(state);
        // 重置进程级 hints, 再选择客户端 API. 可见性与是否需要 GL context 互相独立.
        glfwDefaultWindowHints();
        glfwWindowHint(GLFW_CLIENT_API, api == WindowApi::OpenGL ? GLFW_OPENGL_API : GLFW_NO_API);
        glfwWindowHint(GLFW_VISIBLE, desc.visible ? GLFW_TRUE : GLFW_FALSE);
        // 在首显前交由系统最大化, 保留标题栏, 工作区边界和还原能力.
        glfwWindowHint(GLFW_MAXIMIZED, desc.visible && desc.startMaximized ? GLFW_TRUE : GLFW_FALSE);
        if (api == WindowApi::OpenGL)
        {
            glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
            glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
            glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
            glfwWindowHint(GLFW_DOUBLEBUFFER, GLFW_TRUE);
            // 优先选择 sRGB 像素格式. InspectEnvironment 按实际默认附件编码决定末端复制方式.
            glfwWindowHint(GLFW_SRGB_CAPABLE, GLFW_TRUE);
            glfwWindowHint(GLFW_CONTEXT_DEBUG, desc.debugContext ? GLFW_TRUE : GLFW_FALSE);
        }
        state.window = glfwCreateWindow(static_cast<int>(desc.clientWidthLogical),
                                        static_cast<int>(desc.clientHeightLogical), title.c_str(), nullptr, nullptr);
        if (auto error = TakeNativeError(state, HostErrorReason::WindowCreation, state.stage))
        {
            return error;
        }
        if (state.window == nullptr)
        {
            return MakeError(&state, HostErrorReason::WindowCreation, state.stage,
                             "glfwCreateWindow returned null without an error description");
        }
        glfwSetWindowUserPointer(state.window, &state);
        state.info.visible = glfwGetWindowAttrib(state.window, GLFW_VISIBLE) == GLFW_TRUE;
        if (auto error = TakeNativeError(state, HostErrorReason::WindowCreation, state.stage))
        {
            return error;
        }
        return std::nullopt;
    }

    std::optional<HostError> ActivateContext(DeviceHostState &state)
    {
        state.stage = HostStage::ContextActivation;
        BeginNativeOperation(state);
        glfwMakeContextCurrent(state.window);
        const bool current = glfwGetCurrentContext() == state.window;
        if (auto error = TakeNativeError(state, HostErrorReason::ContextActivation, state.stage))
        {
            return error;
        }
        if (!current)
        {
            return MakeError(&state, HostErrorReason::ContextActivation, state.stage,
                             "Created context did not become current on the owner thread");
        }
        return std::nullopt;
    }

    std::optional<HostError> ReleaseNativeState(DeviceHostState &state)
    {
        // GL 路径先撤销宿主自有的呈现引用, 再预检外部 owner. 两种可重试返回都须保留 context.
        if (state.stopped)
        {
            return std::nullopt;
        }
        ReleasePresentation(state);
        if (HasExternalRhiOwners(state))
        {
            return MakeError(&state, HostErrorReason::ResourceInUse, HostStage::RhiShutdown,
                             "Release all resources and extra Device owners before host shutdown");
        }
        state.ready = false;
        // 外部 owner 预检成功后关闭宿主和输入入口. Pending 时由调用方保留 owner 并重试关闭.
        state.inputAccepting = false;
        auto first = ReleaseResourceDevice(state);
        if (first && first->reason == HostErrorReason::RhiDrainPending)
        {
            return first;
        }
        MergeCleanupError(first, ReleaseGlfwWindow(state, WindowApi::OpenGL));
        return first;
    }

    std::optional<HostError> ReleaseGlfwWindow(DeviceHostState &state, WindowApi api)
    {
        // 共用退出尾段也用于创建回滚. 逐项检查所有权, 未占用进程的失败候选不能改动活动宿主.
        std::optional<HostError> first;
        state.stage = HostStage::Shutdown;
        if (state.window != nullptr)
        {
            MergeCleanupError(first, ReleaseWindowInput(state));
            BeginNativeOperation(state);
            glfwSetWindowUserPointer(state.window, nullptr);
            MergeCleanupError(first, TakeNativeError(state, HostErrorReason::Cleanup, state.stage));
            if (api == WindowApi::OpenGL)
            {
                BeginNativeOperation(state);
                const auto current = glfwGetCurrentContext();
                if (current == state.window)
                {
                    glfwMakeContextCurrent(nullptr);
                    if (glfwGetCurrentContext() == state.window)
                    {
                        TerminateForContract("DeviceHost cannot safely detach its current context");
                    }
                }
                MergeCleanupError(first, TakeNativeError(state, HostErrorReason::Cleanup, state.stage));
            }
            BeginNativeOperation(state);
            glfwDestroyWindow(state.window);
            state.window = nullptr;
            MergeCleanupError(first, TakeNativeError(state, HostErrorReason::Cleanup, state.stage));
        }
        if (state.initialized)
        {
            // GLFW 终止时仍可能报错, 此前必须完成借用其 loader 的全部 Vulkan 调用.
            BeginNativeOperation(state);
            glfwTerminate();
            state.initialized = false;
            MergeCleanupError(first, TakeNativeError(state, HostErrorReason::Cleanup, state.stage));
        }
        if (state.callbackInstalled)
        {
            glfwSetErrorCallback(state.previousCallback);
            state.callbackInstalled = false;
        }
        if (state.ownsProcess && !ReleaseProcess(state))
        {
            TerminateForContract("DeviceHost tried to release another owner's process claim");
        }
        state.stopped = true;
        return first;
    }
}
