#pragma once

/// @file
/// @brief 在共享反射之上保留 GL 设备归属和阶段诊断, 供 Pipeline 准备使用.
/// 入口与资源位置沿用 canonical 表示. GL 单元分配和组合采样在管线准备时完成.

#include "Backend.hpp"
#include "../Spirv/Reflection.hpp"

#include <array>
#include <compare>
#include <span>
#include <string>
#include <vector>

namespace Physara::RHI::OpenGL
{
    using Spirv::GraphicsPushConstantKey;
    using Spirv::ShaderBindingKey;
    using Spirv::ShaderIo;
    using Spirv::ShaderResource;
    using Spirv::ShaderSamplingPair;

    /// @brief 将接口的数值类别转成 GL 标量, 供顶点输入, 片元输出和实际采样视图比较.
    /// 空类别返回 GL_NONE. 归一化存储在接口中按浮点值处理.
    [[nodiscard]] inline GLenum NativeScalar(Spirv::Numeric type) noexcept
    {
        switch (type)
        {
        case Spirv::Numeric::Float: return GL_FLOAT;
        case Spirv::Numeric::UInt: return GL_UNSIGNED_INT;
        case Spirv::Numeric::Int: return GL_INT;
        default: return GL_NONE;
        }
    }

    /// @brief 原始模块边界完成一次解析, 之后按不可变反射准备 Pipeline.
    /// @note 仅持有 CPU 模块和 Device, 不创建 GL Shader; 反射/字节借用均不跨对象销毁.
    class OpenGLShader final : public RefCounter<RHI::Shader>, public Spirv::Reflection
    {
    public:
        /// @brief 复制已通过工厂长度/阶段预检的字节, 解析 profile, 活动资源, IO 和采样对.
        /// @throws std::exception 解析或准备失败时由 CreateShader 转为诊断和空句柄.
        OpenGLShader(OpenGLDevice *device, const ShaderDesc &desc, const void *bytes, std::size_t size);
        [[nodiscard]] const ShaderDesc &GetDesc() const override
        {
            return m_Desc;
        }
        /// @brief 返回对象内字节借用, Shader 销毁前有效, 不引用调用方输入.
        void GetBytecode(const void **bytes, std::size_t *size) const override;
        [[nodiscard]] OpenGLDevice *Owner() const noexcept
        {
            return m_Device.Get();
        }

    private:
        friend class OpenGLCommandList;
        RefCountPtr<OpenGLDevice> m_Device;
        InternalOwnership m_InternalOwners;
        ShaderDesc m_Desc;
    };

    /// @brief 模块检查和原生 Program 共用的 profile 与阶段标签. 两个字段均指向静态字符串.
    struct ShaderDiagnosticLabels
    {
        const char *profile;
        const char *stage;
    };

    /// @brief 为单个 VS, FS 或 CS 返回对应标签. 未支持的阶段或阶段组合使用 unknown.
    [[nodiscard]] ShaderDiagnosticLabels DescribeShaderStage(ShaderType stage) noexcept;

    /// @brief 准备错误随回调传递的固定大小字符数组.
    using ShaderDiagnosticContext = std::array<char, 288>;
    /// @brief 返回自持的诊断文本并保留原始阶段位. 入口和源名分别取至多 32 和 160 字节.
    [[nodiscard]] ShaderDiagnosticContext FormatShaderDiagnosticContext(const ShaderDesc &desc) noexcept;

    /// @brief 准备算法内部的失败出口, 由公开工厂捕获并转为既有空句柄/诊断.
    void RequirePreparation(bool condition, const std::string &reason);
} // namespace Physara::RHI::OpenGL
