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

#include "Memory.hpp"
#include "../Common/StateTracking.hpp"

/// @file
/// @brief 缓冲逻辑范围独立于原生版本与分配大小. CPU 借用与后续设备访问共享同一占用状态.

namespace Physara::RHI::Vulkan
{
    /// @brief 整份存储的互斥访问状态, 由串行调用方推进. 缓存一致性不解除占用.
    enum class HostAccess
    {
        Idle,        ///< 当前无冲突访问, 不代表内容已写入.
        Mapped,      ///< 调用方须持有引用直到 Unmap.
        DeviceBusy,  ///< 设备访问尚未交还主机. 命令侧确认依赖和完成后才能回到 Idle.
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
        VkBuffer buffer{};
        VkDeviceSize versionStride{}; ///< 普通存储为零. 每个 volatile 版本独占其覆盖的缓存原子.
        HostAccess access{};
    };
}
