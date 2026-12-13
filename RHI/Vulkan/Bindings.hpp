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
/// @brief 普通布局描述位置和元素数, 集合保留本次写入解释及其依赖. 不在此处改变资源状态.

#include <vector>

#include "Texture.hpp"

namespace Physara::RHI::Vulkan
{
    /// @brief 将普通寄存器映射到同一 set 内的原生编号. push 与 b 共用逻辑槽, 不产生描述符.
    /// 这里只计算偏移, 不验证槽位. 发布前由布局检查限制类别及范围, 数组元素另按 element 定位.
    [[nodiscard]] inline std::uint32_t BindingNumber(ResourceType type, std::uint32_t slot) noexcept
    {
        constexpr VulkanBindingOffsets offsets{};
        switch (type)
        {
        case ResourceType::Texture_SRV:
        case ResourceType::StructuredBuffer_SRV: return offsets.shaderResource + slot;
        case ResourceType::Sampler: return offsets.sampler + slot;
        case ResourceType::Texture_UAV:
        case ResourceType::StructuredBuffer_UAV: return offsets.unorderedAccess + slot;
        default: return offsets.constantBuffer + slot;
        }
    }

    /// @brief 同设备普通集合布局. 保留原描述顺序, 原生位置由类别和 slot 决定.
    /// sizes 按原生描述符类型汇总一份完整集合的池需求. 管线的空 set 位置无需分配集合.
    class LayoutImpl final : public RefCounter<BindingLayout>
    {
    public:
        LayoutImpl(ResourceDevice &device, const BindingLayoutDesc &source) : owner(&device), desc(source) {}
        ~LayoutImpl() override;
        const BindingLayoutDesc *GetDesc() const override { return &desc; }
        const BindlessLayoutDesc *GetBindlessDesc() const override { return nullptr; }
        Object GetNativeObject(ObjectType type) override;

        const RefCountPtr<ResourceDevice> owner;
        const BindingLayoutDesc desc;
        VkDescriptorSetLayout handle{};
        std::vector<VkDescriptorPoolSize> sizes;
        std::size_t elements{}; ///< 含 push 的公开实参数, 与池中的描述符总数不同.
    };

    /// @brief 按 type 解释一个已解析的实参. 图像保存视图解释和要求的访问布局, 缓冲保存实际字节区间.
    /// 图像视图独归集合, 由 SetImpl 统一销毁. push 仅保留逻辑位置, 没有资源或描述符写入.
    struct BoundItem
    {
        RefCountPtr<Resource> resource;
        std::uint32_t binding{};
        std::uint32_t element{};
        ResourceType type{};
        ImageView view{};
        VkDescriptorImageInfo image{};
        VkDescriptorBufferInfo buffer{};
        VkDeviceSize versionStride{}; ///< 非零时由录制方选择版本, 描述符始终只给出一版长度.
    };

    /// @brief 一个不可变版本拥有独立的池和集合. desc 中的裸指针由 items 的资源引用保活.
    /// 对外保持原描述顺序, 对内按 binding 和数组元素排序. 动态偏移还需按管线的原生 set 次序组合.
    /// @note 池和集合仅可借用. trackLiveness 只影响录制保活, 不改变本对象的依赖寿命.
    class SetImpl final : public RefCounter<BindingSet>
    {
    public:
        SetImpl(LayoutImpl &schema, const BindingSetDesc &source) : layout(&schema), desc(source) {}
        ~SetImpl() override;
        const BindingSetDesc *GetDesc() const override { return &desc; }
        BindingLayout *GetLayout() const override { return layout.Get(); }
        Object GetNativeObject(ObjectType type) override;

        const RefCountPtr<LayoutImpl> layout;
        const BindingSetDesc desc;
        std::vector<BoundItem> items;
        VkDescriptorPool pool{};
        VkDescriptorSet handle{};
    };

    /// @brief 校验实现及逻辑设备, 失败返回空. 成功值由调用方持有的采样器保活.
    [[nodiscard]] VkSampler OwnedSampler(ResourceDevice &device, Resource *resource) noexcept;
}
