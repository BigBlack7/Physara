/*
* Copyright (c) 2014-2021, NVIDIA CORPORATION. All rights reserved.
*
* Permission is hereby granted, free of charge, to any person obtaining a
* copy of this software and associated documentation files (the "Software"),
* to deal in the Software without restriction, including without limitation
* the rights to use, copy, modify, merge, publish, distribute, sublicense,
* and/or sell copies of the Software, and to permit persons to whom the
* Software is furnished to do so, subject to the following conditions:
*
* The above copyright notice and this permission notice shall be included in
* all copies or substantial portions of the Software.
*
* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
* IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
* FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL
* THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
* LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
* FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
* DEALINGS IN THE SOFTWARE.
*/
#pragma once

/// @file
/// @brief 原生模块与顶点输入随公开句柄保活. 管线组合时再核对入口声明与布局.

#include <vector>

#include "Device.hpp"
#include "../Spirv/Reflection.hpp"

namespace Physara::RHI::Vulkan
{
    /// @brief 反射和原生模块使用同一份字节. 构造只准备 CPU 部分, 工厂在原生创建成功后发布.
    /// 设备引用覆盖模块销毁. 字节码和原生模块均随最后一个 Shader 引用失效.
    class ShaderImpl final : public RefCounter<Shader>, public Spirv::Reflection
    {
    public:
        ShaderImpl(ResourceDevice &device, const ShaderDesc &source, std::vector<std::uint32_t> words);
        ~ShaderImpl() override;
        const ShaderDesc &GetDesc() const override { return desc; }
        /// @brief 可分别查询对象内地址和字节数. 任一输出为空时略过该项, 无需调用方释放.
        void GetBytecode(const void **bytes, size_t *size) const override;
        Object GetNativeObject(ObjectType type) override;

        const RefCountPtr<ResourceDevice> owner;
        const ShaderDesc desc;
        VkShaderModule module{};
    };

    /// @brief 公开查询按原声明计数, 越界返回空. 原生输入按数组展开, 每个位置对应一项 attributes 和 scalars.
    /// streams 按首次出现的流号建项, 由属性的 binding 查找. 布局不持有创建时传入的 VS.
    class InputLayoutImpl final : public RefCounter<InputLayout>
    {
    public:
        explicit InputLayoutImpl(ResourceDevice &device) : owner(&device) {}
        std::uint32_t GetNumAttributes() const override { return static_cast<std::uint32_t>(source.size()); }
        const VertexAttributeDesc *GetAttributeDesc(std::uint32_t index) const override
        {
            return index < source.size() ? &source[index] : nullptr;
        }

        const RefCountPtr<ResourceDevice> owner;
        std::vector<VertexAttributeDesc> source;
        std::vector<VkVertexInputBindingDescription> streams;
        std::vector<VkVertexInputAttributeDescription> attributes;
        std::vector<Spirv::Numeric> scalars;
    };

    /// @brief 检查实现, 逻辑设备和单一阶段, 返回调用方句柄保活的借用.
    /// @throws std::invalid_argument 缺少阶段, 类型错误, 来自另一设备或片元输出声明越界.
    [[nodiscard]] ShaderImpl &Stage(const ResourceDevice &owner, Shader *shader, ShaderType expected);
}
