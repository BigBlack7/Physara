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
#include "Bindings.hpp"

#include <cmath>
#include <new>

/// @file
/// @brief 独立采样器只接受能精确表达的过滤, 寻址和边界色. 固定来源的比较语义为 LESS.

namespace Physara::RHI::Vulkan
{
    /// @brief 自持采样描述, 与纹理分别管理寿命. 成功取得原生句柄后才占用设备的采样器额度.
    class SamplerImpl final : public RefCounter<Sampler>
    {
    public:
        SamplerImpl(ResourceDevice &device, const SamplerDesc &source) : m_Device(&device), m_Desc(source) {}

        ~SamplerImpl() override
        {
            if (handle)
            {
                m_Device->vk.destroySampler(m_Device->device, handle, nullptr);
                --m_Device->samplers;
            }
        }

        const SamplerDesc &GetDesc() const override { return m_Desc; }
        Object GetNativeObject(ObjectType type) override
        {
            return type == ObjectTypes::VK_Sampler ? handle : nullptr;
        }

        ResourceDevice *Owner() const noexcept { return m_Device.Get(); }
        VkSampler handle{};

    private:
        const RefCountPtr<ResourceDevice> m_Device;
        const SamplerDesc m_Desc;
    };

    VkSampler OwnedSampler(ResourceDevice &device, Resource *resource) noexcept
    {
        // 相同描述或相同句柄值不能证明来自同一设备. 集合取得借用后还会保活传入的资源.
        const auto *sampler = dynamic_cast<SamplerImpl *>(resource);
        return sampler && sampler->Owner() == &device ? sampler->handle : nullptr;
    }

    /// @brief 只转换已支持的寻址模式, 其它值用无效枚举标记并在创建前拒绝.
    static VkSamplerAddressMode AddressMode(SamplerAddressMode mode)
    {
        switch (mode)
        {
        case SamplerAddressMode::Clamp: return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        case SamplerAddressMode::Wrap: return VK_SAMPLER_ADDRESS_MODE_REPEAT;
        case SamplerAddressMode::Border: return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
        case SamplerAddressMode::Mirror: return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
        default: return VK_SAMPLER_ADDRESS_MODE_MAX_ENUM;
        }
    }

    /// @brief 基础设备没有启用自定义边界色, 各向异性或额外 reduction 模式.
    SamplerHandle ResourceDevice::CreateSampler(const SamplerDesc &desc)
    {
        if (!Ready())
        {
            return nullptr;
        }
        const auto &limits = adapter.properties.limits;
        const auto &color = desc.borderColor;
        if (!std::isfinite(desc.mipBias) || std::abs(desc.mipBias) > limits.maxSamplerLodBias ||
            !std::isfinite(desc.maxAnisotropy) || desc.maxAnisotropy < 1.f ||
            !std::isfinite(color.r) || !std::isfinite(color.g) || !std::isfinite(color.b) || !std::isfinite(color.a))
        {
            Report("InvalidArgument: CreateSampler parameters");
            return nullptr;
        }
        VkSamplerCreateInfo info{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        info.addressModeU = AddressMode(desc.addressU);
        info.addressModeV = AddressMode(desc.addressV);
        info.addressModeW = AddressMode(desc.addressW);
        if (info.addressModeU == VK_SAMPLER_ADDRESS_MODE_MAX_ENUM ||
            info.addressModeV == VK_SAMPLER_ADDRESS_MODE_MAX_ENUM ||
            info.addressModeW == VK_SAMPLER_ADDRESS_MODE_MAX_ENUM || desc.maxAnisotropy > 1.f ||
            desc.reductionType > SamplerReductionType::Comparison || samplers >= limits.maxSamplerAllocationCount)
        {
            Unsupported("CreateSampler profile or count");
            return nullptr;
        }
        // 零初始化对应浮点透明黑. 只有启用 Border 的轴会读取边界色, 此时要求精确匹配固定值.
        if (color == Color(1.f))
        {
            info.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
        }
        else if (color == Color(0.f, 0.f, 0.f, 1.f))
        {
            info.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_BLACK;
        }
        else if (color != Color(0.f) && (desc.addressU == SamplerAddressMode::Border ||
                 desc.addressV == SamplerAddressMode::Border || desc.addressW == SamplerAddressMode::Border))
        {
            Unsupported("CreateSampler border color");
            return nullptr;
        }
        info.magFilter = desc.magFilter ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
        info.minFilter = desc.minFilter ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
        info.mipmapMode = desc.mipFilter ? VK_SAMPLER_MIPMAP_MODE_LINEAR : VK_SAMPLER_MIPMAP_MODE_NEAREST;
        info.mipLodBias = desc.mipBias;
        info.maxAnisotropy = 1.f;
        info.compareEnable = desc.reductionType == SamplerReductionType::Comparison;
        info.compareOp = VK_COMPARE_OP_LESS;
        info.maxLod = VK_LOD_CLAMP_NONE;
        // 先备好持有者, 再取得原生对象. 原生调用失败时不接管输出参数, 析构也不归还未占用的名额.
        auto result = RefCountPtr<SamplerImpl>::Create(new (std::nothrow) SamplerImpl(*this, desc));
        if (!result)
        {
            Report("CreateSampler", VK_ERROR_OUT_OF_HOST_MEMORY);
            return nullptr;
        }
        VkSampler sampler{};
        if (auto status = vk.createSampler(device, &info, nullptr, &sampler); status != VK_SUCCESS)
        {
            Report("vkCreateSampler", status);
            return nullptr;
        }
        ++samplers;
        result->handle = sampler;
        return result;
    }
}
