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

/// @file
/// @brief 用布局核对完整实参, 保存物理范围与资源引用, 最后一次写齐独立描述符集合.

#include <algorithm>
#include <memory>
#include <utility>

#include "Buffer.hpp"
#include "Preparation.hpp"

namespace Physara::RHI::Vulkan
{
    /// @brief 资源类别已由 CheckLayout 限定, push 不参与原生池或写入.
    static VkDescriptorType Descriptor(ResourceType type)
    {
        switch (type)
        {
        case ResourceType::Texture_SRV: return VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
        case ResourceType::Texture_UAV: return VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        case ResourceType::Sampler: return VK_DESCRIPTOR_TYPE_SAMPLER;
        case ResourceType::ConstantBuffer: return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        case ResourceType::VolatileConstantBuffer: return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
        case ResourceType::StructuredBuffer_SRV:
        case ResourceType::StructuredBuffer_UAV: return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        default: throw std::invalid_argument("unsupported descriptor type");
        }
    }

    LayoutImpl::~LayoutImpl()
    {
        if (handle)
        {
            owner->vk.destroyDescriptorSetLayout(owner->device, handle, nullptr);
        }
    }

    Object LayoutImpl::GetNativeObject(ObjectType type)
    {
        return type == ObjectTypes::VK_DescriptorSetLayout ? handle : nullptr;
    }

    BindingLayoutHandle ResourceDevice::CreateBindingLayout(const BindingLayoutDesc &source)
    {
        return Prepare(*this, "CreateBindingLayout", [&] {
            if (auto issue = CheckLayout(adapter.properties.limits, std::span(&source, 1), 0))
            {
                throw *issue;
            }
            auto layout = std::make_unique<LayoutImpl>(*this, source);
            std::vector<VkDescriptorSetLayoutBinding> bindings;
            for (const auto &item : source.bindings)
            {
                // push 的 size 是字节数, 公开集合仍只对应一个实参. 池容量和原生布局均跳过它.
                layout->elements += item.GetArraySize();
                if (item.type == ResourceType::PushConstants)
                {
                    continue;
                }
                const auto type = Descriptor(item.type);
                bindings.push_back({BindingNumber(item.type, item.slot), type, item.size,
                                    static_cast<VkShaderStageFlags>(source.visibility), nullptr});
                auto &sizes = layout->sizes;
                const auto entry = std::ranges::find(sizes, type, &VkDescriptorPoolSize::type);
                if (entry == sizes.end())
                {
                    sizes.push_back({type, item.size});
                }
                else
                {
                    entry->descriptorCount += item.size;
                }
            }
            VkDescriptorSetLayoutCreateInfo info{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
            info.bindingCount = static_cast<std::uint32_t>(bindings.size());
            info.pBindings = bindings.data();
            // 可见数量没有超过上限也不能排除设备的单集合内部存储限制.
            VkDescriptorSetLayoutSupport support{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_SUPPORT};
            vk.getDescriptorSetLayoutSupport(device, &info, &support);
            Require(support.supported != VK_FALSE, "device descriptor set layout limit");
            VkDescriptorSetLayout handle{};
            CheckNative(vk.createDescriptorSetLayout(device, &info, nullptr, &handle), "vkCreateDescriptorSetLayout");
            layout->handle = handle;
            return BindingLayoutHandle::Create(layout.release());
        });
    }

    SetImpl::~SetImpl()
    {
        // 池销毁同时归还集合. 之后回收本版本成功创建的视图, 最后才由成员析构释放图像和布局.
        const auto &owner = *layout->owner;
        if (pool)
        {
            owner.vk.destroyDescriptorPool(owner.device, pool, nullptr);
        }
        for (auto &item : items)
        {
            if (item.image.imageView)
            {
                owner.vk.destroyImageView(owner.device, item.image.imageView, nullptr);
            }
        }
    }

    Object SetImpl::GetNativeObject(ObjectType type)
    {
        if (type == ObjectTypes::VK_DescriptorPool)
        {
            return pool;
        }
        return type == ObjectTypes::VK_DescriptorSet ? handle : nullptr;
    }

    /// @brief 解析采样与存储视图的不同解释. 写入的 imageLayout 是后续访问要求, 此处不发 barrier.
    static void ResolveImage(ResourceDevice &owner, const BindingSetItem &item, BoundItem &bound)
    {
        auto *texture = dynamic_cast<TextureImpl *>(item.resourceHandle);
        Require(texture && texture->storage.device.Get() == &owner && !texture->window &&
                    texture->desc.sampleCount == 1,
                "invalid texture owner, window usage or sample count");
        const bool storage = item.type == ResourceType::Texture_UAV;
        // 分量重排只属于采样解释. 存储读写使用原分量, 并由 ResolveView 核对用途和子资源.
        const auto mapping = storage ? ComponentMapping{} :
            ResolveComponentMapping(item.overrideComponentMapping, texture->desc.defaultComponentMapping);
        bound.view = {item.format, item.dimension, item.subresources, mapping,
                      VkImageUsageFlags(storage ? VK_IMAGE_USAGE_STORAGE_BIT : VK_IMAGE_USAGE_SAMPLED_BIT)};
        Require(texture->ResolveView(bound.view), "invalid texture usage or view");
        if (storage)
        {
            Require(bound.view.range.numMipLevels == 1 &&
                        StorageFormat(bound.view.format), "invalid storage image");
            bound.image.imageLayout = VK_IMAGE_LAYOUT_GENERAL;
        }
        else
        {
            // 只读深度附件与采样可共用布局. 仅供采样的 D32 没有附件用途, 不能转换到该布局.
            const bool depthAttachment = (texture->usage & VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT) != 0;
            bound.image.imageLayout = depthAttachment ?
                VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        }
    }

    /// @brief 一个位置只解释对应种类的载荷. 版本存储已在缓冲创建时检查最大动态偏移.
    static void ResolveItem(ResourceDevice &owner, const BindingSetItem &item, BoundItem &bound)
    {
        Require(item.format < Format::COUNT && item.dimension <= TextureDimension::Texture3D &&
                    !(item.overrideComponentMapping & ~std::uint16_t(ComponentMappingExplicit | 0x0fffu)),
                "invalid format, dimension or component mapping");
        Require(item.type == ResourceType::Texture_SRV || !item.overrideComponentMapping,
                "component mapping requires a sampled texture");
        bound.type = item.type;
        bound.binding = BindingNumber(item.type, item.slot);
        bound.element = item.arrayElement;
        switch (item.type)
        {
        case ResourceType::Texture_SRV:
        case ResourceType::Texture_UAV:
            ResolveImage(owner, item, bound);
            break;
        case ResourceType::Sampler:
            bound.image.sampler = OwnedSampler(owner, item.resourceHandle);
            Require(bound.image.sampler != nullptr, "missing or foreign sampler");
            break;
        case ResourceType::PushConstants:
            Require(!item.resourceHandle && !item.range.byteOffset, "invalid push item");
            break;
        default:
        {
            auto *buffer = dynamic_cast<BufferImpl *>(item.resourceHandle);
            Require(buffer && buffer->storage.device.Get() == &owner && item.format == Format::UNKNOWN,
                    "invalid buffer owner or format");
            // 交给缓冲按角色展开尾长哨兵, 保留显式越界错误. 动态偏移稍后选版, 此处不加到基址.
            auto result = buffer->ViewRange(item.type, item.range);
            if (auto *error = std::get_if<Failure>(&result))
            {
                throw *error;
            }
            const auto range = std::get<BufferRange>(result);
            bound.buffer = {buffer->buffer, range.byteOffset, range.byteSize};
            bound.versionStride = buffer->versionStride;
            break;
        }
        }
        bound.resource = item.resourceHandle;
    }

    /// @brief 数量相等, 每项合法且位置唯一, 三者一起保证元素完整. 排序后动态偏移不再依赖实参顺序.
    static void ResolveSet(SetImpl &set)
    {
        const auto &layout = *set.layout;
        Require(set.desc.bindings.size() == layout.elements, "binding element count mismatch");
        set.items.reserve(layout.elements);
        for (const auto &item : set.desc.bindings)
        {
            const auto match = [&](const BindingLayoutItem &slot) {
                return slot.type == item.type && slot.slot == item.slot && item.arrayElement < slot.GetArraySize() &&
                    (item.type != ResourceType::PushConstants || item.range.byteSize == slot.size);
            };
            if (!std::ranges::any_of(layout.desc.bindings, match))
            {
                RejectBinding("invalid element, type or push size", layout.desc.registerSpace,
                              BindingNumber(item.type, item.slot));
            }
            try
            {
                ResolveItem(*layout.owner, item, set.items.emplace_back());
            }
            catch (const std::invalid_argument &error)
            {
                RejectBinding(error.what(), layout.desc.registerSpace, BindingNumber(item.type, item.slot));
            }
        }
        // 在建立视图和写入指针前排好序. 同一 binding 的不同数组元素可共存, 完整位置不可重复.
        const auto key = [](const BoundItem &item) { return std::pair{item.binding, item.element}; };
        std::ranges::sort(set.items, {}, key);
        Require(std::ranges::adjacent_find(set.items, {}, key) == set.items.end(), "duplicate descriptor element");
    }

    /// @brief 所有实参已验证, 再取得集合独占的视图及池. 写入指针只借用不再移动的 items.
    static bool WriteSet(SetImpl &set)
    {
        const auto &layout = *set.layout;
        const auto &owner = *layout.owner;
        VkDescriptorPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        poolInfo.maxSets = 1;
        poolInfo.poolSizeCount = static_cast<std::uint32_t>(layout.sizes.size());
        poolInfo.pPoolSizes = layout.sizes.data();
        VkDescriptorPool pool{};
        CheckNative(owner.vk.createDescriptorPool(owner.device, &poolInfo, nullptr, &pool), "vkCreateDescriptorPool");
        set.pool = pool;
        const VkDescriptorSetAllocateInfo allocation{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, nullptr,
                                                     pool, 1, &layout.handle};
        CheckNative(owner.vk.allocateDescriptorSets(owner.device, &allocation, &set.handle),
                    "vkAllocateDescriptorSets");

        // 先让 set 接管池, 再逐项建立视图. 分配异常或视图创建失败时由同一析构路径回收.
        std::vector<VkWriteDescriptorSet> writes;
        writes.reserve(set.items.size());
        for (auto &item : set.items)
        {
            if (item.type == ResourceType::PushConstants)
            {
                continue;
            }
            if (item.type == ResourceType::Texture_SRV || item.type == ResourceType::Texture_UAV)
            {
                item.image.imageView = static_cast<TextureImpl *>(item.resource.Get())->CreateView(item.view);
                if (!item.image.imageView)
                {
                    // CreateView 已报告原生错误. 尚未提交任何写入, 调用方直接舍弃此版本.
                    return false;
                }
            }
            VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
            write.dstSet = set.handle;
            write.dstBinding = item.binding;
            write.dstArrayElement = item.element;
            write.descriptorCount = 1;
            write.descriptorType = Descriptor(item.type);
            write.pImageInfo = &item.image;
            write.pBufferInfo = &item.buffer;
            writes.push_back(write);
        }
        // 更新入口没有返回码. 所有地址只需稳定到同步调用结束, 资源本身随集合继续保活.
        if (!writes.empty())
        {
            owner.vk.updateDescriptorSets(owner.device, static_cast<std::uint32_t>(writes.size()), writes.data(), 0,
                                          nullptr);
        }
        return true;
    }

    BindingSetHandle ResourceDevice::CreateBindingSet(const BindingSetDesc &source, BindingLayout *schema)
    {
        return Prepare(*this, "CreateBindingSet", [&]() -> BindingSetHandle {
            auto *layout = dynamic_cast<LayoutImpl *>(schema);
            Require(layout && layout->owner.Get() == this, "missing or foreign binding layout");
            auto set = std::make_unique<SetImpl>(*layout, source);
            ResolveSet(*set);
            if (!WriteSet(*set))
            {
                return {};
            }
            return BindingSetHandle::Create(set.release());
        });
    }
}
