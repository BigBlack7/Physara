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
#include "Buffer.hpp"

#include <algorithm>
#include <new>

#include "../Common/Transfer.hpp"

/// @file
/// @brief 由合法角色生成原生缓冲描述. 映射的缓存维护按真实内存类型与分配末尾处理.

namespace Physara::RHI::Vulkan
{
    BufferImpl::BufferImpl(ResourceDevice &owner, const BufferDesc &source)
        : storage(owner), desc(source), state(desc)
    {
    }

    BufferImpl::~BufferImpl()
    {
        // 未配对的写入不能交接, 析构只收回意外遗留的映射.
        auto &owner = *storage.device;
        if (access == HostAccess::Mapped)
        {
            owner.vk.unmapMemory(owner.device, storage.memory);
        }
        if (buffer)
        {
            if (desc.isVolatile)
            {
                // 按实际版本步长归还整份容量, 与创建后登记的字节数配对. 绑定失败也由本析构处理.
                owner.volatileBytes -= versionStride * desc.maxVersions;
            }
            owner.vk.destroyBuffer(owner.device, buffer, nullptr);
        }
    }

    Object BufferImpl::GetNativeObject(ObjectType type)
    {
        if (type == ObjectTypes::VK_Buffer)
        {
            return buffer;
        }
        return type == ObjectTypes::VK_DeviceMemory ? storage.memory : nullptr;
    }

    bool BufferImpl::QueryMemoryRequirements(MemoryRequirements &out)
    {
        out = storage.requirements;
        return true;
    }

    // 保留显式偏移和长度, 同时检查描述符绑定限制与结构化元素边界.
    Result<BufferRange> BufferImpl::ViewRange(ResourceType role, BufferRange range) const
    {
        // 结构化写比读多一项授权. 常量的普通和动态角色由创建描述区分.
        const bool structured = role == ResourceType::StructuredBuffer_SRV ||
                                role == ResourceType::StructuredBuffer_UAV;
        const auto constant = desc.isVolatile ? ResourceType::VolatileConstantBuffer : ResourceType::ConstantBuffer;
        if (structured ? !desc.structStride || (role == ResourceType::StructuredBuffer_UAV && !desc.canHaveUAVs)
                       : !desc.isConstantBuffer || role != constant)
        {
            return Failure{"buffer.role"};
        }
        if (range.byteOffset >= desc.byteSize)
        {
            return Failure{"buffer.offset"};
        }
        // 只展开哨兵. 显式长度原样交给 CheckBuffer, 避免通用 Resolve 求交后掩盖越界.
        if (range.byteSize == 0 || range.byteSize == ~0ull)
        {
            range.byteSize = desc.byteSize - range.byteOffset;
        }
        if (structured && (range.byteOffset % desc.structStride || range.byteSize % desc.structStride))
        {
            return Failure{"buffer.element"};
        }
        if (auto issue = CheckBuffer(storage.device->adapter.properties.limits, role, desc.byteSize, range))
        {
            return *issue;
        }
        return range;
    }

    /// @brief 单一写状态不能与读状态叠加. 只允许已声明用途对应的读组合.
    bool ValidBufferState(const BufferDesc &d, ResourceStates state)
    {
        using S = ResourceStates;
        if (state == S::Unknown)
        {
            return !d.keepInitialState;
        }
        if (state == S::Common || state == S::CopyDest || state == S::CopySource)
        {
            return true;
        }
        if (state == S::UnorderedAccess)
        {
            return d.canHaveUAVs;
        }
        const auto reads = S::CopySource | (d.isVertexBuffer ? S::VertexBuffer : S::Unknown) |
            (d.isIndexBuffer ? S::IndexBuffer : S::Unknown) | (d.isConstantBuffer ? S::ConstantBuffer : S::Unknown) |
            (d.isDrawIndirectArgs ? S::IndirectArgument : S::Unknown) |
            (d.structStride || d.canHaveRawViews ? S::ShaderResource : S::Unknown);
        return (state & reads) == state;
    }

    /// @brief 生成物理大小, 保持调用方的 byteSize 和 cpuAccess 不变. 对齐前检查加法, 乘法和动态偏移.
    static Issue DescribeBuffer(const Adapter &adapter, const BufferDesc &d, VkBufferCreateInfo &info,
                                VkDeviceSize &stride)
    {
        if (!d.byteSize || (d.structStride && d.byteSize % d.structStride) ||
            (d.canHaveRawViews && d.byteSize % 4) || !ValidBufferState(d, d.initialState))
        {
            return Failure{"InvalidArgument: CreateBuffer size, layout or initial state"};
        }
        if (d.isVirtual || d.isAccelStructBuildInput || d.isAccelStructStorage || d.isShaderBindingTable ||
            d.format != Format::UNKNOWN || d.canHaveTypedViews || (d.canHaveUAVs && !d.structStride) ||
            d.sharedResourceFlags != SharedResourceFlags::None ||
            (d.cpuAccess != CpuAccessMode::None && !Transfer::DedicatedBuffer(d)))
        {
            return Failure{"Unsupported: CreateBuffer profile"};
        }

        // 专用 Read 接收设备复制结果, Write 提供上传源. 普通缓冲按全部声明角色累加用途.
        info.size = d.byteSize;
        info.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        if (d.cpuAccess == CpuAccessMode::Read)
        {
            info.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        }
        if (d.cpuAccess == CpuAccessMode::Write)
        {
            info.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        }
        if (d.isVertexBuffer)
        {
            info.usage |= VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
        }
        if (d.isIndexBuffer)
        {
            info.usage |= VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
        }
        if (d.isDrawIndirectArgs)
        {
            info.usage |= VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;
        }
        if (d.isConstantBuffer)
        {
            info.usage |= VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
        }
        if (d.structStride || d.canHaveRawViews)
        {
            info.usage |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
        }

        if (d.isVolatile)
        {
            const auto &limits = adapter.properties.limits;
            if (!d.maxVersions || !d.isConstantBuffer || d.structStride || d.canHaveRawViews || d.isVertexBuffer ||
                d.isIndexBuffer || d.isDrawIndirectArgs || d.byteSize > limits.maxUniformBufferRange)
            {
                return Failure{"InvalidArgument: CreateBuffer volatile description"};
            }
            // 两种 Vulkan 对齐均为二的幂. 逻辑上限是 uint32_t, 版本偏移也必须能作为动态偏移表示.
            const auto alignment = (std::max)(limits.minUniformBufferOffsetAlignment, limits.nonCoherentAtomSize);
            if (d.byteSize > UINT64_MAX - (alignment - 1))
            {
                return Failure{"CreateBuffer volatile alignment"};
            }
            stride = (d.byteSize + alignment - 1) & ~(alignment - 1);
            // 总容量用设备字节数表示, 最后一版的起点还要能放入 32 位动态偏移.
            if (stride > adapter.maxBufferSize / d.maxVersions ||
                d.maxVersions - 1 > UINT32_MAX / stride)
            {
                return Failure{"CreateBuffer volatile capacity"};
            }
            info.size = stride * d.maxVersions;
        }
        if (info.size > adapter.maxBufferSize || info.size > adapter.maxAllocationSize)
        {
            return Failure{"CreateBuffer buffer or allocation size limit"};
        }
        return {};
    }

    BufferHandle ResourceDevice::CreateBuffer(const BufferDesc &desc)
    {
        if (!Ready())
        {
            return nullptr;
        }
        VkBufferCreateInfo info{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        VkDeviceSize stride{};
        if (auto issue = DescribeBuffer(adapter, desc, info, stride))
        {
            Report(issue->operation);
            return nullptr;
        }
        try
        {
            auto result = RefCountPtr<BufferImpl>::Create(new BufferImpl(*this, desc));
            VkBuffer buffer{};
            if (auto status = vk.createBuffer(device, &info, nullptr, &buffer); status != VK_SUCCESS)
            {
                Report("vkCreateBuffer", status);
                return nullptr;
            }
            // 先由局部对象接管已创建的缓冲. 后续找不到类型或绑定失败均走同一析构顺序.
            result->buffer = buffer;
            // 普通存储以原生缓冲创建为计数点. 专用主机缓冲中的上传块由录制单独核算.
            if (desc.cpuAccess == CpuAccessMode::None)
            {
                ++counts.bufferStorages;
            }
            result->versionStride = stride;
            if (desc.isVolatile)
            {
                volatileBytes += stride * desc.maxVersions;
            }
            if (!result->storage.Bind(buffer, desc.isVolatile ? CpuAccessMode::Write : desc.cpuAccess))
            {
                return nullptr;
            }
            return result;
        }
        catch (const std::bad_alloc &)
        {
            Report("CreateBuffer", VK_ERROR_OUT_OF_HOST_MEMORY);
            return nullptr;
        }
    }

    MemoryRequirements ResourceDevice::GetBufferMemoryRequirements(Buffer *buffer)
    {
        auto *own = dynamic_cast<BufferImpl *>(buffer);
        if (!own || own->storage.device.Get() != this)
        {
            Report("InvalidArgument: GetBufferMemoryRequirements owner");
            return {};
        }
        return own->storage.requirements;
    }

    /// @brief 公共 Map 借出整个逻辑范围. 刷新先于解除, 失效先于指针交付, coherent 仅跳过原生维护.
    static bool Maintain(BufferImpl &buffer, bool write)
    {
        const auto &storage = buffer.storage;
        if (storage.flags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)
        {
            return true;
        }
        auto &owner = *storage.device;
        const auto range = MaintenanceRange({0, buffer.desc.byteSize}, storage.requirements.size,
                                             owner.adapter.properties.limits.nonCoherentAtomSize);
        if (!range)
        {
            owner.Report("MapBuffer maintenance range");
            return false;
        }
        const VkMappedMemoryRange mapped{VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE, nullptr, storage.memory,
                                         range->byteOffset, range->byteSize};
        const auto status = write ? owner.vk.flushMappedMemoryRanges(owner.device, 1, &mapped) :
                                    owner.vk.invalidateMappedMemoryRanges(owner.device, 1, &mapped);
        if (status != VK_SUCCESS)
        {
            owner.Report(write ? "vkFlushMappedMemoryRanges" : "vkInvalidateMappedMemoryRanges", status);
            return false;
        }
        return true;
    }

    void *ResourceDevice::MapBuffer(Buffer *buffer, CpuAccessMode mode)
    {
        if (!Ready())
        {
            return nullptr;
        }
        auto *own = dynamic_cast<BufferImpl *>(buffer);
        // 未提交的录制也可能已引用该存储. 只有最后一份设备借用归还后才可重新 Map.
        if (!own || own->storage.device.Get() != this || mode == CpuAccessMode::None ||
            mode != own->desc.cpuAccess || own->access != HostAccess::Idle || own->reservations != 0)
        {
            Report("InvalidArgument: MapBuffer owner, direction or active access");
            return nullptr;
        }

        // 录制取得的占用一直保持到弃用或真实完成. 主机缓存操作不能代替设备写入后的依赖和完成观察.
        const auto memory = own->storage.memory;
        void *data{};
        // 整份分配从零开始映射, 允许维护区间越过逻辑末尾进入末个原子内的填充.
        const auto status = vk.mapMemory(device, memory, 0, VK_WHOLE_SIZE, 0, &data);
        if (status != VK_SUCCESS)
        {
            Report("vkMapMemory", status);
            return nullptr;
        }
        // 串行调用期间没有第二个使用者. 读前维护成功才发布指针, 失败撤销原生映射并保留 Idle.
        if (mode == CpuAccessMode::Read && !Maintain(*own, false))
        {
            vk.unmapMemory(device, memory);
            return nullptr;
        }
        own->access = HostAccess::Mapped;
        return data;
    }

    void ResourceDevice::UnmapBuffer(Buffer *buffer)
    {
        auto *own = dynamic_cast<BufferImpl *>(buffer);
        if (!own || own->storage.device.Get() != this || own->access != HostAccess::Mapped)
        {
            Report("InvalidArgument: UnmapBuffer owner or mapping");
            return;
        }

        // 即便刷新失败也结束指针借用. Failed 状态禁止把未刷新内容交给后续消费者.
        // 宿主已停止新工作时仍须完成已有映射的交接. 只在设备确实丢失后跳过缓存维护.
        const bool valid = !Lost() && (own->desc.cpuAccess != CpuAccessMode::Write || Maintain(*own, true));
        vk.unmapMemory(device, own->storage.memory);
        own->access = valid ? HostAccess::Idle : HostAccess::Failed;
    }
}
