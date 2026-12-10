#include "Backend.hpp"

/// @file
/// @brief 设备初始化, 线程/context 前提, 原生失败锁存和删除 FIFO, 提交与上传由同一 Device 的其他文件管理.

#include <algorithm>
#include <cstdio>
#include <exception>
#include <memory>
#include <new>
#include <thread>
#include <utility>

#include "Submission.hpp"
#include "InputLayout.hpp"

namespace Physara::RHI::OpenGL
{
    OpenGLDevice::OpenGLDevice(const DeviceDesc &desc) : m_Desc(desc)
    {
    }

    // 最后 CPU 引用可在 worker 释放, 但显式退出必须已经撤销全部物理包, 内部 lease 和原生删除记录.
    OpenGLDevice::~OpenGLDevice()
    {
        if (m_Phase != Phase::Stopped || m_DeletionHead != nullptr || m_UploadCapacity != 0 || m_VolatileCapacity != 0 ||
            m_InternallyRetainedWrappers != 0 || m_TimerNames != 0 || (m_Submissions && m_Submissions->count != 0) ||
            std::any_of(m_Packets.begin(), m_Packets.end(), [](const auto &packet) { return packet != nullptr; }))
        {
            // 原生 owner 必须先显式收拢; Stopped 后只剩 CPU 状态, 最后引用可跨线程释放.
            std::terminate();
        }
    }

    void OpenGLDevice::Report(const char *operation, const char *reason, const char *resource, GLenum nativeError,
                              std::source_location location, MessageSeverity severity) const noexcept
    {
        char message[1024]{};
        std::snprintf(message, sizeof(message), "OpenGL.%s: %s; resource=%s; native=0x%x [%s:%u]", operation, reason,
                      resource ? resource : "<none>", nativeError, location.file_name(), location.line());
        m_Desc.messageCallback->Message(severity, message);
    }

    // 收尾可放宽 Active 阶段限制, 但仍须在所属线程持有可用的原 context.
    bool OpenGLDevice::RequireContext(const char *operation, bool allowFaulted) const noexcept
    {
        if (std::this_thread::get_id() != m_OwnerThread)
        {
            Report(operation, "InvalidState: wrong owner thread");
            return false;
        }
        if (m_Phase == Phase::Stopped || (!allowFaulted && m_Phase != Phase::Active))
        {
            Report(operation, "InvalidState: device is stopped or faulted");
            return false;
        }
        if (!m_Desc.context.isCurrent(m_Desc.context.user))
        {
            Report(operation, "InvalidState: owning context is not current");
            return false;
        }
        if (!m_NativeUsable)
        {
            Report(operation, "InvalidState: context is unusable");
            return false;
        }
        return true;
    }

    // 设备首码保留到关闭. 本次操作的正文另交给宿主, 让调用方能在自己的诊断区间定位失败.
    void OpenGLDevice::NativeFailure(const char *operation, GLenum error, const char *resource,
                                     std::source_location location) noexcept
    {
        if (m_FirstNativeError == GL_NO_ERROR)
        {
            m_FirstNativeError = error;
        }
        m_Phase = Phase::Faulted;
        m_WorkFailed = true;
        if (error == GL_CONTEXT_LOST)
        {
            m_NativeUsable = false;
        }
        else if (glGetGraphicsResetStatus != nullptr && glGetGraphicsResetStatus() != GL_NO_ERROR)
        {
            m_NativeUsable = false;
        }
        // Faulted 设备已拒绝新工作. 即使错误先由异步查询观察到, 宿主也必须停止运行并按真实健康状态收拢.
        Report(operation, "NativeFailure", resource, error, location, MessageSeverity::Fatal);
    }

    bool OpenGLDevice::CheckNative(const char *operation, GLuint object, const char *label,
                                   std::source_location location) noexcept
    {
        const auto error = glGetError();
        if (error != GL_NO_ERROR)
        {
            char resource[256]{};
            std::snprintf(resource, sizeof(resource), "native-name=%u label=%s", object, label ? label : "<unnamed>");
            NativeFailure(operation, error, resource, location);
            return false;
        }
        return true;
    }

    bool OpenGLDevice::BeginNative(const char *operation, const char *label, std::source_location location) noexcept
    {
        return RequireContext(operation) && CheckNative(operation, 0, label, location);
    }

    bool OpenGLDevice::Initialize()
    {
        // 列出实际使用的入口; 版本标志存在不证明驱动返回了所有函数地址.
        struct Entry
        {
            bool available;
            const char *name;
        };
        const Entry entries[] = {{glGetError != nullptr, "glGetError"},
                                 {glGetIntegerv != nullptr, "glGetIntegerv"},
                                 {glGetFloatv != nullptr, "glGetFloatv"},
                                 {glGetInternalformativ != nullptr, "glGetInternalformativ"},
                                 {glGetGraphicsResetStatus != nullptr, "glGetGraphicsResetStatus"},
                                 {glClipControl != nullptr, "glClipControl"},
                                 {glCreateBuffers != nullptr, "glCreateBuffers"},
                                 {glNamedBufferStorage != nullptr, "glNamedBufferStorage"},
                                 {glDeleteBuffers != nullptr, "glDeleteBuffers"},
                                 {glCreateTextures != nullptr, "glCreateTextures"},
                                 {glTextureStorage1D != nullptr, "glTextureStorage1D"},
                                 {glTextureStorage2D != nullptr, "glTextureStorage2D"},
                                 {glTextureStorage3D != nullptr, "glTextureStorage3D"},
                                 {glTextureStorage2DMultisample != nullptr, "glTextureStorage2DMultisample"},
                                 {glTextureStorage3DMultisample != nullptr, "glTextureStorage3DMultisample"},
                                 {glTextureParameteri != nullptr, "glTextureParameteri"},
                                 {glTextureParameteriv != nullptr, "glTextureParameteriv"},
                                 {glDeleteTextures != nullptr, "glDeleteTextures"},
                                 {glGenTextures != nullptr, "glGenTextures"},
                                 {glTextureView != nullptr, "glTextureView"},
                                 {glCreateSamplers != nullptr, "glCreateSamplers"},
                                 {glSamplerParameteri != nullptr, "glSamplerParameteri"},
                                 {glSamplerParameterf != nullptr, "glSamplerParameterf"},
                                 {glSamplerParameterfv != nullptr, "glSamplerParameterfv"},
                                 {glDeleteSamplers != nullptr, "glDeleteSamplers"},
                                 {glCreateFramebuffers != nullptr, "glCreateFramebuffers"},
                                 {glNamedFramebufferTexture != nullptr, "glNamedFramebufferTexture"},
                                 {glNamedFramebufferTextureLayer != nullptr, "glNamedFramebufferTextureLayer"},
                                 {glNamedFramebufferDrawBuffer != nullptr, "glNamedFramebufferDrawBuffer"},
                                 {glNamedFramebufferDrawBuffers != nullptr, "glNamedFramebufferDrawBuffers"},
                                 {glNamedFramebufferReadBuffer != nullptr, "glNamedFramebufferReadBuffer"},
                                 {glCheckNamedFramebufferStatus != nullptr, "glCheckNamedFramebufferStatus"},
                                 {glDeleteFramebuffers != nullptr, "glDeleteFramebuffers"},
                                 {glNamedBufferSubData != nullptr, "glNamedBufferSubData"},
                                 {glCopyNamedBufferSubData != nullptr, "glCopyNamedBufferSubData"},
                                 {glClearNamedBufferData != nullptr, "glClearNamedBufferData"},
                                 {glMapNamedBufferRange != nullptr, "glMapNamedBufferRange"},
                                 {glUnmapNamedBuffer != nullptr, "glUnmapNamedBuffer"},
                                 {glBindBuffer != nullptr, "glBindBuffer"},
                                 {glPixelStorei != nullptr, "glPixelStorei"},
                                 {glTextureSubImage1D != nullptr, "glTextureSubImage1D"},
                                 {glTextureSubImage2D != nullptr, "glTextureSubImage2D"},
                                 {glTextureSubImage3D != nullptr, "glTextureSubImage3D"},
                                 {glFenceSync != nullptr, "glFenceSync"},
                                 {glClientWaitSync != nullptr, "glClientWaitSync"},
                                 {glDeleteSync != nullptr, "glDeleteSync"},
                                 {glIsSync != nullptr, "glIsSync"},
                                 {glFlush != nullptr, "glFlush"},
                                 {glFinish != nullptr, "glFinish"}};
        for (const auto &entry : entries)
        {
            if (!entry.available)
            {
                Report("CreateDevice", "Unsupported: missing required entry", entry.name);
                return false;
            }
        }
        if (!BeginNative("CreateDevice"))
        {
            return false;
        }
        // 原生资源使用前准备固定提交记录并查询限制, 后续 fence 建立后不再分配 FIFO 节点.
        m_Submissions = std::make_unique<SubmissionState>();
        glGetIntegerv(GL_MIN_MAP_BUFFER_ALIGNMENT, &m_Caps.minMapAlignment);
        if (!CheckNative("CreateDevice.MapAlignment") || m_Caps.minMapAlignment <= 0 ||
            (m_Caps.minMapAlignment & (m_Caps.minMapAlignment - 1)) != 0)
        {
            Report("CreateDevice", "Unsupported: invalid minimum map alignment");
            return false;
        }
        GLint major = 0;
        GLint minor = 0;
        GLint profile = 0;
        glGetIntegerv(GL_MAJOR_VERSION, &major);
        glGetIntegerv(GL_MINOR_VERSION, &minor);
        glGetIntegerv(GL_CONTEXT_PROFILE_MASK, &profile);
        if (!CheckNative("CreateDevice.Version"))
        {
            return false;
        }
        if (major < 4 || minor < 0 || (major == 4 && minor < 6) || (profile & GL_CONTEXT_CORE_PROFILE_BIT) == 0 ||
            (profile & GL_CONTEXT_COMPATIBILITY_PROFILE_BIT) != 0)
        {
            Report("CreateDevice", "Unsupported: OpenGL 4.6 Core is required");
            return false;
        }
        if (!BuildCaps(*this, m_Caps) || !BuildShaderCaps(*this, m_Caps.shader))
        {
            return false;
        }
        // 约定由设备入口唯一建立并查询确认, 不用默认 GL 状态推测渲染坐标空间.
        glClipControl(GL_UPPER_LEFT, GL_ZERO_TO_ONE);
        GLint origin = 0;
        GLint depth = 0;
        glGetIntegerv(GL_CLIP_ORIGIN, &origin);
        glGetIntegerv(GL_CLIP_DEPTH_MODE, &depth);
        if (!CheckNative("CreateDevice.ClipControl"))
        {
            return false;
        }
        if (origin != GL_UPPER_LEFT || depth != GL_ZERO_TO_ONE)
        {
            Report("CreateDevice", "NativeFailure: clip convention was not established");
            return false;
        }
        glGetIntegerv(GL_MAX_VIEWPORT_DIMS, m_Caps.maxViewportDimensions.data());
        glGetFloatv(GL_VIEWPORT_BOUNDS_RANGE, m_Caps.viewportBounds.data());
        // 可失败的缓存存储和唯一 VAO/FBO 在工厂发布 Device 前准备, Draw 不再查询这些 limits.
        return CheckNative("CreateDevice.ViewportLimits") && m_ContextState.Initialize(*this);
    }

    bool OpenGLDevice::DeleteNative(NativeDeletion &record) noexcept
    {
        if (!m_NativeUsable)
        {
            return false;
        }
        if (record.name != 0)
        {
            // 名称可能被后续创建复用, 删除前解除 VAO/单元等 native 引用并撤销全部相关缓存事实.
            // timestamp 名字没有绑定关系, 不为删除一个 query 撤销全部图形绑定.
            if (record.kind != NativeKind::Query)
            {
                m_ContextState.ReleaseBindings();
                if (!CheckNative("DeleteNative.ReleaseBindings"))
                {
                    return false;
                }
            }
            const GLuint name = record.name;
            switch (record.kind)
            {
            case NativeKind::Buffer:
                glDeleteBuffers(1, &record.name);
                break;
            case NativeKind::Texture:
                glDeleteTextures(1, &record.name);
                break;
            case NativeKind::Sampler:
                glDeleteSamplers(1, &record.name);
                break;
            case NativeKind::Framebuffer:
                glDeleteFramebuffers(1, &record.name);
                break;
            case NativeKind::Program:
                glDeleteProgram(record.name);
                break;
            case NativeKind::Shader:
                glDeleteShader(record.name);
                break;
            case NativeKind::Query:
                glDeleteQueries(1, &record.name);
                break;
            }
            record.name = 0;
            constexpr const char *Kinds[] = {"Buffer",  "Texture", "Sampler", "Framebuffer",
                                             "Program", "Shader",  "Query"};
            if (!CheckNative("DeleteNative", name, Kinds[std::size_t(record.kind)]))
            {
                return false;
            }
            if (record.kind == NativeKind::Query)
            {
                // 入队/CPU wrapper 析构不归还预算, 只有实际删除成功才减少活名字数.
                --m_TimerNames;
            }
            // 版本槽与公开 staging 分别记账. 只有原生删除成功才归还字节, 每个 staging 名字同时归还一个对象名额.
            m_VolatileCapacity -= record.volatileBytes;
            if (record.stagingBytes != 0)
            {
                m_StagingCapacity -= record.stagingBytes;
                --m_StagingObjects;
            }
        }
        // FBO 已解除原生附件引用, 才撤销该 FBO 自己拥有的 view.
        for (std::uint32_t index = 0; index < record.viewCount && m_NativeUsable; ++index)
        {
            glDeleteTextures(1, &record.views[index]);
            if (!CheckNative("DeleteNative.View", record.views[index]))
            {
                return false;
            }
        }
        record.viewCount = 0;
        return true;
    }

    void OpenGLDevice::ReleaseAllocation(std::unique_ptr<NativeDeletion> record, bool published) noexcept
    {
        // 未发布且仍在所属 context 的失败分配可立即回滚; 发布后只把预留节点交给 FIFO.
        // 提交包必须先保活 wrapper 到 GPU 完成, 本删除队列自身不持有完成票据, 也不延迟猜测固定帧数.
        if (!record || !record->HasObjects())
        {
            return;
        }
        if (!published && std::this_thread::get_id() == m_OwnerThread && m_NativeUsable &&
            m_Desc.context.isCurrent(m_Desc.context.user))
        {
            static_cast<void>(DeleteNative(*record));
            return;
        }
        // 节点已在创建前分配. 最后一个 CPU Release 只转移所有权, 不调用 GL.
        try
        {
            std::lock_guard lock(m_DeletionMutex);
            auto *node = record.release();
            if (m_DeletionTail != nullptr)
            {
                m_DeletionTail->next = node;
            }
            else
            {
                m_DeletionHead = node;
            }
            m_DeletionTail = node;
        }
        catch (...)
        {
            std::terminate();
        }
    }

    void OpenGLDevice::Drain(bool nativeAvailable) noexcept
    {
        // 批量摘走队列后在锁外删除. 原生清理失败后仍释放 CPU 节点, 剩余原生存储交最终 context 退出.
        for (;;)
        {
            NativeDeletion *chain = nullptr;
            try
            {
                std::lock_guard lock(m_DeletionMutex);
                chain = m_DeletionHead;
                m_DeletionHead = nullptr;
                m_DeletionTail = nullptr;
            }
            catch (...)
            {
                std::terminate();
            }
            if (chain == nullptr)
            {
                return;
            }
            // 不递归析构链, 不持锁调用驱动或诊断目标.
            while (chain != nullptr)
            {
                std::unique_ptr<NativeDeletion> record(chain);
                chain = record->next;
                if (nativeAvailable && m_NativeUsable)
                {
                    nativeAvailable = DeleteNative(*record);
                }
            }
        }
    }



    // 只在完整初始化后发布根引用. 失败时交回首个原生码, 未发布的状态由工厂与宿主分别清理.
    DeviceHandle CreateDevice(const DeviceDesc &desc, std::uint32_t *nativeError)
    {
        if (nativeError != nullptr)
        {
            *nativeError = 0;
        }
        if (desc.messageCallback == nullptr || desc.context.user == nullptr || desc.context.isCurrent == nullptr)
        {
            if (desc.messageCallback != nullptr)
            {
                desc.messageCallback->Message(MessageSeverity::Error,
                                              "OpenGL.CreateDevice: InvalidArgument: missing context access");
            }
            return nullptr;
        }
        if (!desc.context.isCurrent(desc.context.user))
        {
            desc.messageCallback->Message(MessageSeverity::Error,
                                          "OpenGL.CreateDevice: InvalidState: owning context is not current");
            return nullptr;
        }
        try
        {
            const auto deleter = [](OpenGLDevice *device)
            {
                // 工厂失败还未发布任何资源, 外部 owner 随后负责原生环境退出.
                static_cast<void>(device->Shutdown(ShutdownMode::ContextUnavailable, nullptr));
                delete device;
            };
            std::unique_ptr<OpenGLDevice, decltype(deleter)> device(new OpenGLDevice(desc), deleter);
            if (!device->Initialize())
            {
                if (nativeError != nullptr)
                {
                    *nativeError = device->GetFirstNativeError();
                }
                return nullptr;
            }
            return DeviceHandle::Create(device.release());
        }
        catch (const std::bad_alloc &)
        {
            desc.messageCallback->Message(MessageSeverity::Error, "OpenGL.CreateDevice: CPU allocation failed");
            return nullptr;
        }
    }

    bool ShutdownDevice(RHI::Device *device, ShutdownMode mode, std::uint32_t *nativeError)
    {
        if (nativeError != nullptr)
        {
            *nativeError = 0;
        }
        auto *native = dynamic_cast<OpenGLDevice *>(device);
        return native != nullptr && native->Shutdown(mode, nativeError);
    }

    GraphicsAPI OpenGLDevice::GetGraphicsAPI()
    {
        return GraphicsAPI::OpenGL;
    }

    MessageCallback *OpenGLDevice::GetMessageCallback()
    {
        return m_Desc.messageCallback;
    }

    // 常量子范围已有实际 BindingSet 消费者, 其它未交付 Feature 仍拒绝且不写调用方输出.
    bool OpenGLDevice::QueryFeatureSupport(Feature feature, void *, size_t)
    {
        return RequireContext("QueryFeatureSupport") && feature == Feature::ConstantBufferRanges;
    }

    // 纹理用途返回 2D 基线, 顶点用途叠加独立的 core 格式映射, 两者不互相推导支持.
    FormatSupport OpenGLDevice::QueryFormatSupport(Format format)
    {
        if (!RequireContext("QueryFormatSupport"))
        {
            return FormatSupport::None;
        }
        auto support = GetFormatCaps(format, TextureDimension::Texture2D).support;
        VertexInput input;
        if (VertexFormat(format, input))
        {
            support = support | FormatSupport::VertexBuffer;
        }
        return support;
    }

    const FormatCaps &OpenGLDevice::GetFormatCaps(Format format, TextureDimension dimension) const noexcept
    {
        static const FormatCaps Unsupported;
        if (format <= Format::UNKNOWN || format >= Format::COUNT || dimension <= TextureDimension::Unknown ||
            dimension > TextureDimension::Texture3D)
        {
            return Unsupported;
        }
        return m_Caps.formats[std::size_t(format)][std::size_t(dimension)];
    }

    GraphicsOperationCounts OpenGLDevice::GraphicsCounts() const noexcept
    {
        // 两处状态都只由设备 owner 写入. 在同一线程取样得到同一命令边界上的累计值.
        auto counts = m_CommandCounts;
        counts.bindings = m_ContextState.BindingCount();
        return counts;
    }

    GraphicsOperationCounts ReadGraphicsCounts(Device *device) noexcept
    {
        const auto *native = dynamic_cast<const OpenGLDevice *>(device);
        return native ? native->GraphicsCounts() : GraphicsOperationCounts{};
    }

    // 以下入口只读创建设备时的能力快照. 外来设备没有可供本后端使用的格式或维度上限.
    FormatSupport QueryCubeFormatSupport(Device *device, Format format, std::uint32_t &maxEdge) noexcept
    {
        const auto *native = dynamic_cast<const OpenGLDevice *>(device);
        maxEdge = 0;
        if (!native)
        {
            return FormatSupport::None;
        }
        maxEdge = static_cast<std::uint32_t>(native->GetCaps().maxCubeTextureSize);
        return native->GetFormatCaps(format, TextureDimension::TextureCube).support;
    }

    bool SupportsDirectCompute(Device *device) noexcept
    {
        const auto *native = dynamic_cast<const OpenGLDevice *>(device);
        return native && native->GetCaps().shader.compute;
    }

    FormatSupport QueryStorageImageFormatSupport(Device *device, Format format, TextureDimension dimension,
                                                 std::uint32_t &maxLayers) noexcept
    {
        maxLayers = 0;
        const auto *native = dynamic_cast<const OpenGLDevice *>(device);
        if (!native || !native->GetCaps().shader.compute ||
            (dimension != TextureDimension::Texture2D && dimension != TextureDimension::Texture2DArray))
        {
            return FormatSupport::None;
        }
        const auto support = native->GetFormatCaps(format, dimension).support;
        if (!(support & (FormatSupport::ShaderUavLoad | FormatSupport::ShaderUavStore)))
        {
            return FormatSupport::None;
        }
        maxLayers = dimension == TextureDimension::Texture2D ? 1u :
            static_cast<std::uint32_t>(native->GetCaps().maxArrayLayers);
        return support;
    }

    bool QueryDepthArrayLimits(Device *device, Format format, std::uint32_t &maxEdge, std::uint32_t &maxLayers) noexcept
    {
        maxEdge = 0;
        maxLayers = 0;
        const auto *native = dynamic_cast<const OpenGLDevice *>(device);
        // 只有数组目标本身同时支持写深度与着色采样时, 通用纹理尺寸和层数上限才适用于此规划.
        const auto required = FormatSupport::DepthStencil | FormatSupport::ShaderSample;
        if (!native || (native->GetFormatCaps(format, TextureDimension::Texture2DArray).support & required) != required)
        {
            return false;
        }
        const auto &caps = native->GetCaps();
        maxEdge = static_cast<std::uint32_t>(caps.maxTextureSize);
        maxLayers = static_cast<std::uint32_t>(caps.maxArrayLayers);
        return true;
    }

    bool ValidInitialState(ResourceStates state, bool keepInitialState) noexcept
    {
        // 与通用 GL profile 一致保留普通状态元数据, 不把它解释为当前已交付的执行能力.
        const auto Allowed = ResourceStates::Common | ResourceStates::ConstantBuffer | ResourceStates::VertexBuffer |
                             ResourceStates::IndexBuffer | ResourceStates::IndirectArgument |
                             ResourceStates::ShaderResource | ResourceStates::UnorderedAccess |
                             ResourceStates::RenderTarget | ResourceStates::DepthWrite | ResourceStates::DepthRead |
                             ResourceStates::StreamOut | ResourceStates::CopyDest | ResourceStates::CopySource |
                             ResourceStates::ResolveDest | ResourceStates::ResolveSource | ResourceStates::Present;
        return (state & ~Allowed) == ResourceStates::Unknown && (!keepInitialState || state != ResourceStates::Unknown);
    }
}
