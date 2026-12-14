#include "DeviceHostInternal.hpp"

/// @file
/// @brief 在宿主 current context 加载 GL 入口并查询实际环境, 将观察值与创建偏好分开保存.
/// 先检查 Core 上下文和默认后缓冲, 再把执行设备与系统清单核对. 失败时由创建方回滚窗口.

#include <algorithm>
#include <array>
#include <bit>
#include <string_view>

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
// GLFW 头已提供 APIENTRY. 让 Windows 头为下方 WGL 和扩展函数指针统一定义调用约定.
#undef APIENTRY
#include <Windows.h>
#include <glad/gl.h>

#include "GraphicsAdapter.hpp"

namespace Physara::Platform::Detail
{
    /// @brief GLAD 加载回调, 按 GLFW 当前 context 解析名称. 回调无需持有窗口或函数表.
    static GLADapiproc ResolveGlEntry(void *user, const char *name)
    {
        static_cast<void>(user);
        return glfwGetProcAddress(name);
    }

    // 将 GL 数值错误附到宿主阶段, 不以日志级别猜测 context 是否仍然可用.
    static HostError GlQueryError(const DeviceHostState &state, GLenum code, std::string_view description) noexcept
    {
        auto error = MakeError(&state, HostErrorReason::EnvironmentQuery, state.stage, description);
        error.context.nativeCode =
            Physara::Core::NativeErrorCode{Physara::Core::NativeErrorDomain::OpenGL, static_cast<std::int64_t>(code)};
        return error;
    }

    // 原生字符串立即拷贝到有界值, 空指针或空正文不作为有效环境信息.
    static bool ReadGlString(GLenum name, Physara::Core::BoundedText &destination) noexcept
    {
        const auto *text = glGetString(name);
        if (text == nullptr || text[0] == 0)
        {
            return false;
        }
        destination.Assign(reinterpret_cast<const char *>(text));
        return true;
    }

    // 查询保留的 Win32 GLFW 平台及版本, 避免把构建配置当成运行期观察值.
    static std::optional<HostError> ReadGlfwEnvironment(DeviceHostState &state)
    {
        BeginNativeOperation(state);
        int major = 0;
        int minor = 0;
        int revision = 0;
        glfwGetVersion(&major, &minor, &revision);
        const auto platform = glfwGetPlatform();
        if (auto error = TakeNativeError(state, HostErrorReason::EnvironmentQuery, state.stage))
        {
            return error;
        }
        if (platform != GLFW_PLATFORM_WIN32 || major < 0 || minor < 0 || revision < 0)
        {
            return MakeError(&state, HostErrorReason::UnsupportedContext, state.stage,
                             "This host requires the retained Win32 GLFW platform");
        }
        state.info.platform = HostPlatform::Win32;
        state.info.glfwMajor = static_cast<std::uint32_t>(major);
        state.info.glfwMinor = static_cast<std::uint32_t>(minor);
        state.info.glfwRevision = static_cast<std::uint32_t>(revision);
        return std::nullopt;
    }

    // 原生有符号查询结果先集中保存, 验证后才窄化到公开无符号快照.
    struct GlObservations
    {
        GLint major = 0;
        GLint minor = 0;
        GLint profile = 0;
        GLint flags = 0;
        GLint drawFramebuffer = 0;
        GLint encoding = 0;
        GLboolean doubleBuffered = GL_FALSE;
        std::array<GLint, 7> limits{};
        GLint64 uniformBlockBytes = 0;
        GLint64 storageBlockBytes = 0;
    };

    // 核对实际 Core profile, 双缓冲默认目标和正数限制后, 才发布公开环境字段.
    static std::optional<HostError> ValidateObservations(DeviceHostState &state, const GlObservations &observed)
    {
        if (!(observed.major > 4 || (observed.major == 4 && observed.minor >= 6)) ||
            (observed.profile & GL_CONTEXT_CORE_PROFILE_BIT) == 0 ||
            (observed.profile & GL_CONTEXT_COMPATIBILITY_PROFILE_BIT) != 0 || observed.doubleBuffered != GL_TRUE)
        {
            return MakeError(&state, HostErrorReason::UnsupportedContext, state.stage,
                             "Actual context must be OpenGL 4.6+ Core with a double-buffered default framebuffer");
        }
        if (observed.drawFramebuffer != 0 || observed.flags < 0 || observed.minor < 0 ||
            (observed.encoding != GL_SRGB && observed.encoding != GL_LINEAR))
        {
            return MakeError(&state, HostErrorReason::EnvironmentQuery, state.stage,
                             "Unexpected default framebuffer, context flags or color encoding");
        }
        if (observed.uniformBlockBytes <= 0 || observed.storageBlockBytes <= 0 ||
            std::ranges::any_of(observed.limits, [](GLint limit) { return limit <= 0; }))
        {
            return MakeError(&state, HostErrorReason::EnvironmentQuery, state.stage,
                             "Required startup limit is not a positive representable value");
        }
        auto &info = state.info;
        info.glMajor = static_cast<std::uint32_t>(observed.major);
        info.glMinor = static_cast<std::uint32_t>(observed.minor);
        info.contextFlags = static_cast<std::uint32_t>(observed.flags);
        info.coreProfile = true;
        info.debugContext = (observed.flags & GL_CONTEXT_FLAG_DEBUG_BIT) != 0;
        info.doubleBuffered = true;
        info.defaultFramebufferEncoding =  observed.encoding == GL_SRGB ? FramebufferEncoding::SRGB : FramebufferEncoding::Linear;
        info.maxTextureSizePixels = static_cast<std::uint32_t>(observed.limits[0]);
        info.maxRenderbufferSizePixels = static_cast<std::uint32_t>(observed.limits[1]);
        info.maxUniformBufferBindings = static_cast<std::uint32_t>(observed.limits[2]);
        info.maxStorageBufferBindings = static_cast<std::uint32_t>(observed.limits[3]);
        info.maxCombinedTextureUnits = static_cast<std::uint32_t>(observed.limits[4]);
        info.uniformBufferOffsetAlignmentBytes = static_cast<std::uint32_t>(observed.limits[5]);
        info.storageBufferOffsetAlignmentBytes = static_cast<std::uint32_t>(observed.limits[6]);
        info.maxUniformBufferBlockBytes = static_cast<std::uint64_t>(observed.uniformBlockBytes);
        info.maxStorageBufferBlockBytes = static_cast<std::uint64_t>(observed.storageBlockBytes);
        return std::nullopt;
    }
}

namespace Physara::Platform::Detail
{
    std::optional<HostError> LoadGlEntries(DeviceHostState &state)
    {
        state.stage = HostStage::EntryLoading;
        BeginNativeOperation(state);
        // UserPtr 使用相同固定 loader, 让 resolver 借用当前 owner 而不增加全局指针.
        const auto version = gladLoadGLUserPtr(ResolveGlEntry, &state);
        if (auto error = TakeNativeError(state, HostErrorReason::EntryLoading, state.stage))
        {
            return error;
        }
        if (version == 0 || !GLAD_GL_VERSION_4_6 || glGetString == nullptr || glGetStringi == nullptr ||
            glGetIntegerv == nullptr ||
            glGetInteger64v == nullptr || glGetBooleanv == nullptr || glGetError == nullptr ||
            glGetFramebufferAttachmentParameteriv == nullptr)
        {
            return MakeError(&state, HostErrorReason::EntryLoading, state.stage,
                             "GLAD failed to load the required OpenGL 4.6 Core query entries");
        }
        return std::nullopt;
    }

    /// @brief 在回滚前保存首个失败操作及原生码. target 可指向首选设备或妨碍确定首选的未分类项.
    /// @note actual 和 nodes 仅传入已成功查询的值. 未查询与查得无效的零掩码分别报告.
    static HostError RoutingError(DeviceHostState &state, const AdapterIssue &issue,
                                   const AdapterCandidate *target = nullptr,
                                   std::optional<std::uint64_t> actual = {},
                                   std::optional<std::uint32_t> nodes = {})
    {
        Core::BoundedText reason("OpenGL adapter not verified. ");
        reason.Append(issue.operation);
        if (target)
        {
            reason.Append(target->kind == AdapterKind::Unknown ? ". Unconfirmed: " : ". Required: ");
            reason.Append(target->name);
            AppendAdapterValue(reason, " DXGI index=", target->index);
            if (target->luid)
            {
                AppendAdapterValue(reason, " luid=", *target->luid);
            }
            if (target->rank)
            {
                AppendAdapterValue(reason, " rank=", *target->rank);
            }
        }
        reason.Append(". Actual: ");
        reason.Append(state.info.renderer.View());
        if (actual)
        {
            AppendAdapterValue(reason, " luid=", *actual);
        }
        else
        {
            reason.Append(" luid=unverified");
        }
        if (nodes)
        {
            AppendAdapterValue(reason, " nodes=", *nodes);
        }
        reason.Append(". Check driver. Select High performance in Windows Settings > System > Display > Graphics and restart: ");
        wchar_t path[1024];
        char utf8[4096];
        const auto length = GetModuleFileNameW(nullptr, path, static_cast<DWORD>(std::size(path)));
        if (length && length < std::size(path) &&
            WideCharToMultiByte(CP_UTF8, 0, path, -1, utf8, static_cast<int>(sizeof(utf8)), nullptr, nullptr))
        {
            reason.Append(utf8);
        }
        else
        {
            reason.Append("Physara.exe");
        }
        auto error = MakeError(&state, HostErrorReason::EnvironmentQuery, state.stage, reason.View());
        error.context.nativeCode = issue.code;
        return error;
    }

    /// @brief 在原上下文仍为 current 时核对执行设备, 不以显示器所在 GPU 推断渲染 GPU.
    /// @param selection 首选项的临时快照. 本函数只填节点或名称匹配标志, 唯一性由持有清单的调用方核对.
    /// @return 空值表示通过本次匹配. 扩展已公布但查询失败时保留具体操作和可用原生码, 不改按名称匹配.
    static std::optional<HostError> MatchCurrentAdapter(DeviceHostState &state, const AdapterCandidate &target,
                                                         AdapterSelection &selection)
    {
        // 固定 GLAD 仅包含 Core. 两个 Win32 扩展共用 DEVICE_LUID_EXT 和 DEVICE_NODE_MASK_EXT,
        // 仅在当前上下文声明支持后加载查询入口. LUID 按原始字节和 DXGI 快照比较.
        constexpr GLenum DeviceLuid = 0x9599;
        constexpr GLenum DeviceNodeMask = 0x959A;
        using GetBytes = void(APIENTRY *)(GLenum, GLubyte *);
        GLint count{};
        glGetIntegerv(GL_NUM_EXTENSIONS, &count);
        if (const auto code = glGetError(); code != GL_NO_ERROR)
        {
            return RoutingError(state, {"glGetIntegerv(GL_NUM_EXTENSIONS)",
                Core::NativeErrorCode{Core::NativeErrorDomain::OpenGL, code}}, &target);
        }
        for (GLint i = 0; i < count; ++i)
        {
            const auto *name = glGetStringi(GL_EXTENSIONS, static_cast<GLuint>(i));
            if (!name)
            {
                AdapterIssue issue{"glGetStringi(GL_EXTENSIONS)"};
                if (const auto code = glGetError(); code != GL_NO_ERROR)
                {
                    issue.code = Core::NativeErrorCode{Core::NativeErrorDomain::OpenGL, code};
                }
                return RoutingError(state, issue, &target);
            }
            const std::string_view extension(reinterpret_cast<const char *>(name));
            if (extension != "GL_EXT_memory_object_win32" && extension != "GL_EXT_semaphore_win32")
            {
                continue;
            }
            BeginNativeOperation(state);
            const auto get = std::bit_cast<GetBytes>(glfwGetProcAddress("glGetUnsignedBytevEXT"));
            if (auto error = TakeNativeError(state, HostErrorReason::EnvironmentQuery, state.stage))
            {
                const auto route = RoutingError(state, {"glfwGetProcAddress(glGetUnsignedBytevEXT)"}, &target);
                error->context.description.Append(". ");
                error->context.description.Append(route.context.description.View());
                return error;
            }
            if (!get)
            {
                return RoutingError(state, {"Missing glGetUnsignedBytevEXT"}, &target);
            }
            std::uint64_t luid{};
            GLint mask{};
            get(DeviceLuid, reinterpret_cast<GLubyte *>(&luid));
            if (const auto code = glGetError(); code != GL_NO_ERROR)
            {
                return RoutingError(state, {"glGetUnsignedBytevEXT(GL_DEVICE_LUID_EXT)",
                    Core::NativeErrorCode{Core::NativeErrorDomain::OpenGL, code}}, &target);
            }
            // LUID 已经确认读出. 节点查询若失败, 诊断仍能显示实得 LUID, 不能使用尚未写入的 mask.
            glGetIntegerv(DeviceNodeMask, &mask);
            if (const auto code = glGetError(); code != GL_NO_ERROR)
            {
                return RoutingError(state, {"glGetIntegerv(GL_DEVICE_NODE_MASK_EXT)",
                    Core::NativeErrorCode{Core::NativeErrorDomain::OpenGL, code}}, &target, luid);
            }
            selection.nodeMask = static_cast<std::uint32_t>(mask);
            if (mask == 0 || target.luid != luid)
            {
                return RoutingError(state, {mask == 0 ? "Invalid GL_DEVICE_NODE_MASK_EXT" : "LUID mismatch"},
                                    &target, luid, selection.nodeMask);
            }
            return std::nullopt;
        }

        // 仅在未声明上述扩展时比较完整名称. 通用像素格式不足以证明硬件加速, 重名由调用方排除.
        const auto dc = wglGetCurrentDC();
        if (!dc)
        {
            return RoutingError(state, {"wglGetCurrentDC returned no current DC"}, &target);
        }
        PIXELFORMATDESCRIPTOR format{};
        const auto index = GetPixelFormat(dc);
        if (!index || !DescribePixelFormat(dc, index, sizeof(format), &format))
        {
            return RoutingError(state, {index ? "DescribePixelFormat" : "GetPixelFormat",
                Core::NativeErrorCode{Core::NativeErrorDomain::Win32, GetLastError()}}, &target);
        }
        if (format.dwFlags & PFD_GENERIC_FORMAT)
        {
            return RoutingError(state, {"Generic pixel format cannot verify hardware"}, &target);
        }
        if (state.info.renderer.View() != target.name)
        {
            return RoutingError(state, {"No LUID extension and renderer name mismatch"}, &target);
        }
        selection.matchedByName = true;
        return std::nullopt;
    }

    /// @brief 对已创建的唯一 WGL 上下文核对清单首选项. 成功才发布选择值, 不在此处重建窗口.
    static std::optional<HostError> VerifyRenderingAdapter(DeviceHostState &state)
    {
        auto inventory = EnumerateHardware();
        if (const auto *issue = std::get_if<AdapterIssue>(&inventory))
        {
            return RoutingError(state, *issue);
        }
        auto &devices = std::get<std::vector<AdapterCandidate>>(inventory);
        if (devices.empty())
        {
            return RoutingError(state, {"Empty hardware inventory"});
        }
        OrderHardware(devices);
        // Unknown 排在末尾. 只有排除其改变优先级的可能, 才能继续核对已分类的首选.
        if (const auto *unknown = UnresolvedPreference(devices))
        {
            return RoutingError(state, unknown->classification, unknown);
        }
        const auto &target = devices.front();
        auto selection = Selection(devices, 0);
        if (auto error = MatchCurrentAdapter(state, target, selection))
        {
            return error;
        }
        // 无原生 LUID 时须在整张清单中排除同名项, 不能只比较排在前面的两张设备.
        if (selection.matchedByName && std::ranges::count(devices, target.name, &AdapterCandidate::name) != 1)
        {
            return RoutingError(state, {"No LUID extension and ambiguous hardware name"}, &target);
        }
        state.info.adapter = selection;
        return std::nullopt;
    }

    std::optional<HostError> InspectEnvironment(DeviceHostState &state)
    {
        state.stage = HostStage::EnvironmentQuery;
        if (auto error = ReadGlfwEnvironment(state))
        {
            return error;
        }
        if (const auto code = glGetError(); code != GL_NO_ERROR)
        {
            return GlQueryError(state, code, "GL error preceded environment inspection");
        }
        GlObservations observed;
        glGetIntegerv(GL_MAJOR_VERSION, &observed.major);
        glGetIntegerv(GL_MINOR_VERSION, &observed.minor);
        glGetIntegerv(GL_CONTEXT_PROFILE_MASK, &observed.profile);
        glGetIntegerv(GL_CONTEXT_FLAGS, &observed.flags);
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &observed.drawFramebuffer);
        glGetBooleanv(GL_DOUBLEBUFFER, &observed.doubleBuffered);
        glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER, GL_BACK_LEFT,
                                              GL_FRAMEBUFFER_ATTACHMENT_COLOR_ENCODING, &observed.encoding);
        constexpr std::array<GLenum, 7> LimitNames = {GL_MAX_TEXTURE_SIZE,
                                                      GL_MAX_RENDERBUFFER_SIZE,
                                                      GL_MAX_UNIFORM_BUFFER_BINDINGS,
                                                      GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS,
                                                      GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS,
                                                      GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT,
                                                      GL_SHADER_STORAGE_BUFFER_OFFSET_ALIGNMENT};
        for (std::size_t index = 0; index < LimitNames.size(); ++index)
        {
            glGetIntegerv(LimitNames[index], &observed.limits[index]);
        }
        // 块大小按 64 位字节数查询. 与绑定起点对齐分别交付, 由图核对每个实际读取区间.
        glGetInteger64v(GL_MAX_UNIFORM_BLOCK_SIZE, &observed.uniformBlockBytes);
        glGetInteger64v(GL_MAX_SHADER_STORAGE_BLOCK_SIZE, &observed.storageBlockBytes);
        const bool stringsValid = ReadGlString(GL_VENDOR, state.info.vendor) &&
                                  ReadGlString(GL_RENDERER, state.info.renderer) &&
                                  ReadGlString(GL_VERSION, state.info.version) &&
                                  ReadGlString(GL_SHADING_LANGUAGE_VERSION, state.info.shadingLanguageVersion);
        if (const auto code = glGetError(); code != GL_NO_ERROR)
        {
            return GlQueryError(state, code, "OpenGL environment query failed");
        }
        if (!stringsValid)
        {
            return MakeError(&state, HostErrorReason::EnvironmentQuery, state.stage,
                             "OpenGL returned an empty required environment string");
        }
        if (auto error = ValidateObservations(state, observed))
        {
            return error;
        }
        return VerifyRenderingAdapter(state);
    }

    std::optional<HostError> RequestSwapInterval(DeviceHostState &state, bool vsync)
    {
        state.stage = HostStage::SwapInterval;
        BeginNativeOperation(state);
        glfwSwapInterval(vsync ? 1 : 0);
        if (auto error = TakeNativeError(state, HostErrorReason::SwapInterval, state.stage))
        {
            return error;
        }
        state.info.requestedSwapInterval = vsync ? 1 : 0;
        return std::nullopt;
    }
}
