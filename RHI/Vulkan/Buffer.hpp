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

#include "Access.hpp"
#include "Memory.hpp"
#include "../Common/StateTracking.hpp"

/// @file
/// @brief 缓冲逻辑范围独立于原生版本与分配大小. CPU 借用与后续设备访问共享同一占用状态.

namespace Physara::RHI::Vulkan
{
    /// @brief 主机借用由串行调用方推进. 设备占用由 reservations 单独计数, 缓存一致性不解除占用.
    enum class HostAccess
    {
        Idle,        ///< 当前无冲突访问, 不代表内容已写入.
        Mapped,      ///< 调用方须持有引用直到 Unmap.
        Failed       ///< 写后刷新失败或解除映射时设备已丢失, 不再允许消费本次存储.
    };

    /// @brief 同一缓冲保留一份逻辑描述和一份物理分配. state 始终借用本对象的 desc.
    /// @note 创建方绑定成功后才交付. 释放时先收回映射并销毁缓冲, 最后由 storage 释放内存和设备引用.
    class BufferImpl final : public RefCounter<Buffer>
    {
    public:
        BufferImpl(ResourceDevice &owner, const BufferDesc &source);
        ~BufferImpl() override;

        const BufferDesc &GetDesc() const override { return desc; }
        GpuVirtualAddress GetGpuVirtualAddress() const override
        {
            storage.device->Unsupported("GetGpuVirtualAddress");
            return 0;
        }
        /// @brief 借出本对象的缓冲或内存句柄. 调用方须保活对象并遵守现有映射的独占约束.
        Object GetNativeObject(ObjectType type) override;
        bool QueryMemoryRequirements(MemoryRequirements &out) override;

        /// @brief 按结构化或常量角色解析逻辑字节范围, 长度零和全一表示从偏移到逻辑末尾.
        /// volatile 常量展开后必须完整覆盖一版的逻辑范围, 不能借用对齐填充或其它版本.
        /// @return 返回区间或失败原因. 结果不包含版本基址, 也不取得某个版本的写入权.
        [[nodiscard]] Result<BufferRange> ViewRange(ResourceType role, BufferRange range) const;

        Allocation storage;
        const BufferDesc desc;
        BufferStateExtension state;
        History history; ///< 最近一次已接受提交留下的物理访问, 不代表已完成.
        std::atomic_uint32_t reservations{}; ///< 未提交与在途的设备借用共同排斥主机映射.
        // 首次 volatile 写入时建立定长槽表. 跨线程归还通过原子访问单个槽, 不改变表长.
        std::vector<std::uint64_t> versions; ///< 非零时为当前占用者的 recording ID, 直到物理批次退休.
        VkBuffer buffer{};
        VkDeviceSize versionStride{}; ///< 普通存储为零. 每个 volatile 版本独占其覆盖的缓存原子.
        HostAccess access{};
    };
}
