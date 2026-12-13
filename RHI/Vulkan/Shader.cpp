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
#include "Shader.hpp"

/// @file
/// @brief 模块经过字节检查, 目标环境验证, 反射和设备检查后才交给驱动.
/// 顶点布局另按流和位置展开. 创建图形管线时才将布局与具体 VS 配对.

#include <algorithm>
#include <cstring>
#include <memory>
#include <string>
#include <utility>

#include <spirv-tools/libspirv.hpp>

#include "Preparation.hpp"

namespace Physara::RHI::Vulkan
{
    ShaderImpl::ShaderImpl(ResourceDevice &device, const ShaderDesc &source, std::vector<std::uint32_t> words)
        : Spirv::Reflection(source, std::move(words), GraphicsAPI::VULKAN), owner(&device), desc(source)
    {
    }

    ShaderImpl::~ShaderImpl()
    {
        if (module)
        {
            owner->vk.destroyShaderModule(owner->device, module, nullptr);
        }
    }

    void ShaderImpl::GetBytecode(const void **bytes, size_t *size) const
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

    Object ShaderImpl::GetNativeObject(ObjectType type)
    {
        return type == ObjectTypes::VK_ShaderModule ? module : nullptr;
    }

    ShaderImpl &Stage(const ResourceDevice &owner, Shader *shader, ShaderType expected)
    {
        auto *stage = dynamic_cast<ShaderImpl *>(shader);
        Require(stage && stage->owner.Get() == &owner && stage->desc.shaderType == expected,
                "incompatible shader stage or device");
        // 预检和工厂共用此入口. 未写入的片元输出也占用位置, 与实际绑定的颜色附件数量无关.
        const auto limit = owner.adapter.properties.limits.maxFragmentOutputAttachments;
        if (const auto location = stage->MaxFragmentOutputLocation(); location && *location >= limit)
        {
            throw std::invalid_argument("fragment output location=" + std::to_string(*location) +
                                        " out of range, maxFragmentOutputAttachments=" + std::to_string(limit));
        }
        return *stage;
    }

    /// @brief 原生编译器不能代替直接输入检查. 先复制到对齐存储, 验证失败保留字偏移.
    static std::vector<std::uint32_t> ValidateModule(const ShaderDesc &desc, const void *bytes, size_t size)
    {
        Require(bytes && size >= 20 && size % 4 == 0 && size <= 64 * 1024 * 1024 && desc.entryName == "main" &&
                    (desc.shaderType == ShaderType::Vertex || desc.shaderType == ShaderType::Pixel ||
                     desc.shaderType == ShaderType::Compute) &&
                    desc.hlslExtensionsUAV < 0 && !desc.useSpecificShaderExt && !desc.numCustomSemantics &&
                    !desc.pCustomSemantics && desc.fastGSFlags == FastGeometryShaderFlags(0) &&
                    !desc.pCoordinateSwizzling,
                "unsupported canonical stage, extension or byte range");
        std::vector<std::uint32_t> words(size / 4);
        std::memcpy(words.data(), bytes, size);
        Require(words[0] == 0x07230203 && words[1] == 0x00010300 && words[4] == 0, "invalid SPIR-V 1.3 header");

        char reason[192] = "SPIR-V validator unavailable";
        // 目标环境跟随包的 ABI. 即使设备支持更高版本, 直接字节也走相同的指令验证.
        spvtools::SpirvTools validator(SPV_ENV_VULKAN_1_1);
        validator.SetMessageConsumer([&](spv_message_level_t, const char *, const spv_position_t &position,
                                         const char *message) {
            std::snprintf(reason, sizeof(reason), "word %zu: %.150s", position.index, message ? message : "invalid");
        });
        Require(validator.IsValid() && validator.Validate(words.data(), words.size()), reason);
        return words;
    }

    ShaderHandle ResourceDevice::CreateShader(const ShaderDesc &desc, const void *bytes, size_t size)
    {
        char context[196];
        std::snprintf(context, sizeof(context), "CreateShader stage=%u entry=%.28s source=%.96s",
                      static_cast<unsigned>(desc.shaderType), desc.entryName.c_str(), desc.debugName.c_str());
        return Prepare(*this, context, [&] {
            // 反射接管验证过的副本. 驱动查询到的物理支持不能替代本次设备请求中的启用位.
            auto shader = std::make_unique<ShaderImpl>(*this, desc, ValidateModule(desc, bytes, size));
            Require(!shader->ExtendedStorageFormats() || enabled.extendedStorageFormats,
                    "shaderStorageImageExtendedFormats not enabled");
            // 顶点和片元间的 32 位标量/向量各占一个 location, 不能用稀疏编号绕过组件上限.
            const bool vertex = desc.shaderType == ShaderType::Vertex;
            const auto &limits = adapter.properties.limits;
            const auto &varyings = vertex ? shader->Outputs() : shader->Inputs();
            const auto bound = vertex ? limits.maxVertexOutputComponents : limits.maxFragmentInputComponents;
            for (const auto &io : varyings)
            {
                Require(std::uint64_t(io.location) * 4 + io.components <= bound, "stage IO exceeds component limit");
            }
            VkShaderModuleCreateInfo info{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
            info.codeSize = size;
            info.pCode = shader->Words().data();
            VkShaderModule module{};
            CheckNative(vk.createShaderModule(device, &info, nullptr, &module), "vkCreateShaderModule");
            shader->module = module;
            return ShaderHandle::Create(shader.release());
        });
    }

    /// @brief 同一流只产生一条绑定, 数组属性连续占用位置. 展开后使用已有顶点能力检查.
    static void AppendAttribute(InputLayoutImpl &input, const VertexAttributeDesc &item,
                                std::vector<VertexAttributeDesc> &expanded)
    {
        Require(item.format > Format::UNKNOWN && item.format < Format::COUNT && item.arraySize &&
                    item.bufferIndex < MaxVertexAttributes && item.arraySize <= MaxVertexAttributes - expanded.size(),
                "invalid vertex format, stream or attribute count");
        const auto &format = GetFormatInfo(item.format);
        const auto end = std::uint64_t(item.offset) + std::uint64_t(format.bytesPerBlock) * item.arraySize;
        Require(format.blockSize == 1 && format.kind != FormatKind::DepthStencil && format.bytesPerBlock &&
                    end <= UINT32_MAX,
                "invalid vertex extent");

        const auto rate = item.isInstanced ? VK_VERTEX_INPUT_RATE_INSTANCE : VK_VERTEX_INPUT_RATE_VERTEX;
        const auto stream =
            std::ranges::find(input.streams, item.bufferIndex, &VkVertexInputBindingDescription::binding);
        if (stream == input.streams.end())
        {
            input.streams.push_back({item.bufferIndex, item.elementStride, rate});
        }
        else
        {
            Require(stream->inputRate == rate && stream->stride == item.elementStride, "inconsistent vertex stream");
        }
        // 原始声明只保存一次. 原生属性和 CheckDraw 的输入按相同的连续位置与字节偏移展开.
        input.source.push_back(item);
        for (std::uint32_t i = 0; i < item.arraySize; ++i)
        {
            auto &field = expanded.emplace_back(item);
            field.arraySize = 1;
            field.offset += i * format.bytesPerBlock;
            input.attributes.push_back({static_cast<std::uint32_t>(input.attributes.size()), field.bufferIndex,
                                        ConvertFormat(field.format), field.offset});
            input.scalars.push_back(Spirv::FormatNumeric(format));
        }
    }

    InputLayoutHandle ResourceDevice::CreateInputLayout(const VertexAttributeDesc *items, std::uint32_t count,
                                                        Shader *vertex)
    {
        return Prepare(*this, "CreateInputLayout", [&] {
            Require((!count || items) && count <= MaxVertexAttributes, "invalid attribute storage");
            if (vertex)
            {
                (void)Stage(*this, vertex, ShaderType::Vertex);
            }
            auto input = std::make_unique<InputLayoutImpl>(*this);
            std::vector<VertexAttributeDesc> expanded;
            for (std::uint32_t i = 0; i < count; ++i)
            {
                AppendAttribute(*input, items[i], expanded);
            }
            if (auto issue = CheckDraw(adapter, expanded, 0))
            {
                throw *issue;
            }
            return InputLayoutHandle::Create(input.release());
        });
    }
} // namespace Physara::RHI::Vulkan
