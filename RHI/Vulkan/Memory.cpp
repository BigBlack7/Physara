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
#include "Memory.hpp"

#include <algorithm>

/// @file
/// @brief 分别读取 Buffer 和 Image 的真实内存需求. 分配按兼容类型位筛选, 再按访问方向排序.

namespace Physara::RHI::Vulkan
{
    Allocation::~Allocation()
    {
        if (memory)
        {
            // 最后引用可能由其它线程释放. 先归还真实分配, 再让创建方重新使用这个名额.
            device->vk.freeMemory(device->device, memory, nullptr);
            --device->allocations;
        }
    }

    /// @brief 可见性是映射的硬约束. 读优先 cached, 写优先 coherent, 普通资源优先 device local.
    static std::optional<std::uint32_t> SelectType(const VkPhysicalDeviceMemoryProperties &memory,
                                                   VkMemoryRequirements needs, CpuAccessMode access)
    {
        const auto preferred = access == CpuAccessMode::Read ? VK_MEMORY_PROPERTY_HOST_CACHED_BIT :
            access == CpuAccessMode::Write ? VK_MEMORY_PROPERTY_HOST_COHERENT_BIT : VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
        // 掩码决定能否绑定. 排除当前创建路径未启用的特殊类型后, 保留第一个满足硬条件的候选.
        std::optional<std::uint32_t> fallback;
        for (std::uint32_t i = 0; i < memory.memoryTypeCount; ++i)
        {
            const auto &candidate = memory.memoryTypes[i];
            const auto flags = candidate.propertyFlags;
            if (!(needs.memoryTypeBits & (1u << i)) ||
                (flags & (VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT | VK_MEMORY_PROPERTY_PROTECTED_BIT |
                          VK_MEMORY_PROPERTY_DEVICE_COHERENT_BIT_AMD)) ||
                (access != CpuAccessMode::None && !(flags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)) ||
                needs.size > memory.memoryHeaps[candidate.heapIndex].size)
            {
                continue;
            }
            if (flags & preferred)
            {
                return i;
            }
            if (!fallback)
            {
                fallback = i;
            }
        }
        return fallback;
    }

    bool Allocation::Allocate(const VkMemoryRequirements2 &needs, VkMemoryDedicatedAllocateInfo dedicated,
                              CpuAccessMode access)
    {
        const auto &adapter = device->adapter;
        const auto &req = needs.memoryRequirements;
        if (req.size > adapter.maxAllocationSize ||
            device->allocations >= adapter.properties.limits.maxMemoryAllocationCount)
        {
            device->Report("Allocation: size or count limit");
            return false;
        }
        auto selected = SelectType(adapter.memory, req, access);
        if (!selected)
        {
            device->Unsupported("Allocation: no compatible memory type");
            return false;
        }

        // 需求查询时同时取得专用分配条件. 普通独占分配无须无条件带上资源句柄.
        const auto &policy = *static_cast<const VkMemoryDedicatedRequirements *>(needs.pNext);
        VkMemoryAllocateInfo info{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        if (policy.requiresDedicatedAllocation || policy.prefersDedicatedAllocation)
        {
            info.pNext = &dedicated;
        }
        info.allocationSize = req.size;
        info.memoryTypeIndex = *selected;
        VkDeviceMemory acquired{};
        const auto status = device->vk.allocateMemory(device->device, &info, nullptr, &acquired);
        if (status != VK_SUCCESS)
        {
            device->Report("vkAllocateMemory", status);
            return false;
        }
        ++device->allocations;
        memory = acquired;
        requirements = {req.size, req.alignment};
        type = *selected;
        flags = adapter.memory.memoryTypes[type].propertyFlags;
        return true;
    }

    bool Allocation::Bind(VkBuffer buffer, CpuAccessMode access)
    {
        VkBufferMemoryRequirementsInfo2 query{VK_STRUCTURE_TYPE_BUFFER_MEMORY_REQUIREMENTS_INFO_2, nullptr, buffer};
        VkMemoryDedicatedRequirements policy{VK_STRUCTURE_TYPE_MEMORY_DEDICATED_REQUIREMENTS};
        VkMemoryRequirements2 needs{VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2, &policy};
        device->vk.getBufferMemoryRequirements2(device->device, &query, &needs);
        VkMemoryDedicatedAllocateInfo dedicated{VK_STRUCTURE_TYPE_MEMORY_DEDICATED_ALLOCATE_INFO};
        dedicated.buffer = buffer;
        if (!Allocate(needs, dedicated, access))
        {
            return false;
        }
        const auto status = device->vk.bindBufferMemory(device->device, buffer, memory, 0);
        if (status != VK_SUCCESS)
        {
            device->Report("vkBindBufferMemory", status);
            return false;
        }
        return true;
    }

    bool Allocation::Bind(VkImage image)
    {
        VkImageMemoryRequirementsInfo2 query{VK_STRUCTURE_TYPE_IMAGE_MEMORY_REQUIREMENTS_INFO_2, nullptr, image};
        VkMemoryDedicatedRequirements policy{VK_STRUCTURE_TYPE_MEMORY_DEDICATED_REQUIREMENTS};
        VkMemoryRequirements2 needs{VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2, &policy};
        device->vk.getImageMemoryRequirements2(device->device, &query, &needs);
        VkMemoryDedicatedAllocateInfo dedicated{VK_STRUCTURE_TYPE_MEMORY_DEDICATED_ALLOCATE_INFO};
        dedicated.image = image;
        if (!Allocate(needs, dedicated, CpuAccessMode::None))
        {
            return false;
        }
        const auto status = device->vk.bindImageMemory(device->device, image, memory, 0);
        if (status != VK_SUCCESS)
        {
            device->Report("vkBindImageMemory", status);
            return false;
        }
        return true;
    }

    std::optional<BufferRange> MaintenanceRange(BufferRange range, VkDeviceSize size, VkDeviceSize atom) noexcept
    {
        if (!range.byteSize || range.byteOffset > size || range.byteSize > size - range.byteOffset)
        {
            return {};
        }
        // 半开终点已通过减法界检. 只补到下一原子或分配末尾, 避免先向上取整导致溢出.
        const auto first = range.byteOffset - range.byteOffset % atom;
        const auto end = range.byteOffset + range.byteSize;
        const auto tail = end % atom;
        const auto extra = tail ? (std::min)(atom - tail, size - end) : 0;
        return BufferRange{first, end + extra - first};
    }
}
