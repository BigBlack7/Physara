#include "Shader.hpp"

/// @file
/// @brief 核对 OpenGL 阶段与参数, 将自持字节交给两后端共用的 canonical 反射.
/// 工厂将解析异常转成带入口与源身份的诊断. 这里尚未生成 GLSL 或创建 GL 程序.

#include <cstdio>
#include <cstring>
#include <stdexcept>

namespace Physara::RHI::OpenGL
{
    ShaderDiagnosticLabels DescribeShaderStage(ShaderType stage) noexcept
    {
        switch (stage)
        {
        case ShaderType::Vertex: return {"GraphicsBaselineV1", "vertex"};
        case ShaderType::Pixel: return {"GraphicsBaselineV1", "fragment"};
        case ShaderType::Compute: return {"ComputeBaselineV1", "compute"};
        default: return {"unknown", "unknown"};
        }
    }

    ShaderDiagnosticContext FormatShaderDiagnosticContext(const ShaderDesc &desc) noexcept
    {
        const auto labels = DescribeShaderStage(desc.shaderType);
        ShaderDiagnosticContext context{};
        std::snprintf(context.data(), context.size(), "profile=%s stage=%s entry=%.32s source=%.160s stageMask=%u",
                      labels.profile, labels.stage, desc.entryName.c_str(), desc.debugName.c_str(),
                      static_cast<unsigned>(desc.shaderType));
        return context;
    }

    void RequirePreparation(bool condition, const std::string &reason)
    {
        if (!condition)
        {
            throw std::runtime_error(reason);
        }
    }

    /// @brief 调用方字节地址不要求对齐, 反射对象接管这份字存储.
    static std::vector<std::uint32_t> CopyWords(const void *bytes, std::size_t size)
    {
        std::vector<std::uint32_t> words(size / 4);
        std::memcpy(words.data(), bytes, size);
        return words;
    }

    OpenGLShader::OpenGLShader(OpenGLDevice *device, const ShaderDesc &desc, const void *bytes, std::size_t size)
        : Spirv::Reflection(desc, CopyWords(bytes, size), GraphicsAPI::OpenGL), m_Device(device), m_Desc(desc)
    {
    }

    void OpenGLShader::GetBytecode(const void **bytes, std::size_t *size) const
    {
        if (bytes)
        {
            *bytes = Words().data();
        }
        if (size)
        {
            *size = Words().size() * sizeof(std::uint32_t);
        }
    }

    ShaderHandle OpenGLDevice::CreateShader(const ShaderDesc &desc, const void *bytes, std::size_t size)
    {
        if (!RequireContext("CreateShader"))
        {
            return nullptr;
        }
        if (!bytes || size < 20 || size % 4 != 0 || size > 64 * 1024 * 1024 || desc.entryName != "main" ||
            (desc.shaderType != ShaderType::Vertex && desc.shaderType != ShaderType::Pixel &&
             (desc.shaderType != ShaderType::Compute || !m_Caps.shader.compute)) ||
            desc.hlslExtensionsUAV >= 0 || desc.useSpecificShaderExt || desc.numCustomSemantics != 0 ||
            desc.pCustomSemantics || desc.fastGSFlags != FastGeometryShaderFlags(0) || desc.pCoordinateSwizzling)
        {
            const auto context = FormatShaderDiagnosticContext(desc);
            Report("CreateShader", "InvalidArgument or Unsupported: canonical module/descriptor", context.data());
            return nullptr;
        }
        // 先以字节长度保护头部读取, 再复制到对齐的 words; 调用方地址无需具有 uint32_t 对齐.
        try
        {
            return ShaderHandle::Create(new OpenGLShader(this, desc, bytes, size));
        }
        catch (const std::exception &error)
        {
            const auto context = FormatShaderDiagnosticContext(desc);
            Report("CreateShader", error.what(), context.data());
            return nullptr;
        }
    }
} // namespace Physara::RHI::OpenGL
