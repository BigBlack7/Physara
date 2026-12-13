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
#include "CommandList.hpp"

/// @file
/// @brief 普通更新使用命令自带字节或录制独占上传块, volatile 写入直接选择物理版本.

#include <algorithm>
#include <cstring>
#include <numeric>

namespace Physara::RHI::Vulkan
{
    /// @brief 写入独占上传范围. 覆盖的非 coherent atom 不与其它在途版本共用.
    static void WriteMemory(BufferImpl &b, uint64_t offset, const void *data, size_t stride, size_t row, size_t rows)
    {
        auto &a = b.storage;
        auto &dev = *a.device;
        void *mapped{};
        CheckNative(dev.vk.mapMemory(dev.device, a.memory, 0, VK_WHOLE_SIZE, 0, &mapped), "vkMapMemory(upload)");
        for (size_t i = 0; i < rows; ++i)
        {
            std::memcpy(static_cast<std::byte *>(mapped) + offset + i * row,
                        static_cast<const std::byte *>(data) + i * stride, row);
        }
        VkResult status = VK_SUCCESS;
        // 映射覆盖整份分配. 非 coherent 仅刷新本次连续写入涉及的原子, 随后始终结束映射.
        if (!(a.flags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT))
        {
            auto range = MaintenanceRange({offset, row * rows}, a.requirements.size,
                                          dev.adapter.properties.limits.nonCoherentAtomSize);
            if (range)
            {
                VkMappedMemoryRange area{VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE, nullptr, a.memory, range->byteOffset,
                                         range->byteSize};
                status = dev.vk.flushMappedMemoryRanges(dev.device, 1, &area);
            }
            else
            {
                status = VK_ERROR_MEMORY_MAP_FAILED;
            }
        }
        dev.vk.unmapMemory(dev.device, a.memory);
        if (status != VK_SUCCESS)
        {
            b.access = HostAccess::Failed;
        }
        CheckNative(status, "vkFlushMappedMemoryRanges(upload)");
    }

    // 先验证源的最后一次有效读取和紧排后的总量. 上传块只在同一物理包内追加使用.
    Packet::Slice Packet::Upload(const void *data, size_t stride, size_t row, size_t rows, size_t texel)
    {
        constexpr uint64_t budget = 256ull << 20;
        Require(data && row && stride >= row && rows && rows <= budget / row && (rows - 1) <= (SIZE_MAX - row) / stride,
                "invalid upload pitch or size");
        const uint64_t bytes = row * rows;
        // 同一块可混放多种格式. 先把游标补到 16 和纹素字节数的公倍数, 再判断余量能否容纳本次数据.
        const auto alignment = std::lcm<size_t, size_t>(16, texel);
        cursor = (cursor + alignment - 1) / alignment * alignment;
        if (!chunk || cursor > chunk->desc.byteSize || bytes > chunk->desc.byteSize - cursor)
        {
            // 大请求可独占更大的块. 总额不足时先收割已完成的包, 不等待仍在途的上传.
            const auto size = (std::max)(bytes, chunkSize);
            auto &used = owner.queue->uploadBytes;
            Require(size <= budget, "upload exceeds device budget");
            if (used > budget - size)
            {
                Require(owner.queue->Collect() && used <= budget - size, "upload storage busy");
            }
            BufferDesc desc;
            desc.byteSize = size;
            desc.cpuAccess = CpuAccessMode::Write;
            auto buf = owner.CreateBuffer(desc);
            Require(buf != nullptr, "upload buffer unavailable");
            // 即使后续换块, 先前命令借用的缓冲也要随本包保留.
            holds.emplace_back(buf.Get());
            chunk = static_cast<BufferImpl *>(buf.Get());
            cursor = 0;
            used += size;
            uploadCharge += size;
        }
        auto offset = cursor;
        WriteMemory(*chunk, offset, data, stride, row, rows);
        cursor = (offset + bytes + 15u) & ~uint64_t(15);
        return {chunk->buffer, offset};
    }

    /// @brief 单写者选择空版本. ID 在录制和在途期间不变, 物理包析构才交还该版本.
    void Packet::WriteVersion(BufferImpl &b, const void *data, size_t bytes)
    {
        Require(bytes <= 65536 && bytes <= b.desc.byteSize, "volatile write exceeds version");
        Track(b);
        if (b.versions.empty())
        {
            b.versions.resize(b.desc.maxVersions);
        }
        // 搜索从槽零开始. 只有 owner 认领, 异线程可归还. 并行认领不能沿用分开的 load 和 store.
        for (unsigned pass = 0; pass < 2; pass++)
        {
            for (uint32_t i = 0; i < b.versions.size(); ++i)
            {
                std::atomic_ref slot(b.versions[i]);
                if (slot.load())
                {
                    continue;
                }
                // 先登记可回收的槽再写入. 即使映射或刷新失败, 包析构也能准确归还该槽.
                versions.push_back({&b, i, bytes});
                slot.store(recording);
                WriteMemory(b, b.versionStride * i, data, bytes, bytes, 1);
                return;
            }
            if (pass == 0 && !owner.queue->Collect())
            {
                break;
            }
        }
        throw std::invalid_argument("volatile versions busy");
    }
    // 普通更新和 volatile 版本共享逻辑容量检查. 前者记录传输, 后者更新本包可选的版本.
    void Commands::WriteBuffer(Buffer *target, const void *data, size_t bytes, uint64_t start)
    {
        Record("WriteBuffer", [&](Packet &p) {
            auto &b = p.Owned(target);
            Require(b.desc.cpuAccess == CpuAccessMode::None && start <= b.desc.byteSize &&
                        bytes <= b.desc.byteSize - start,
                    "invalid write range");
            if (!bytes && !b.desc.isVolatile)
            {
                return;
            }
            Require(data && bytes, "empty buffer write");
            if (b.desc.isVolatile)
            {
                Require(!start, "volatile write offset");
                p.Authorize(b, {0, bytes}, State::CopyDest, StorageAccess::None);
                p.WriteVersion(b, data, bytes);
                return;
            }
            p.Use(b, {start, bytes}, State::CopyDest);
            p.EndRendering();
            // 原生内联条件全部满足时直接记录源字节. 其余更新用精确长度复制, 避免覆盖相邻数据.
            if (bytes <= 65536 && !(start % 4) && !(bytes % 4) && !(reinterpret_cast<uintptr_t>(data) % 4))
            {
                owner->vk.cmdUpdateBuffer(p.cmd, b.buffer, start, bytes, data);
            }
            else
            {
                auto src = p.Upload(data, bytes, bytes, 1);
                VkBufferCopy region{src.offset, start, bytes};
                owner->vk.cmdCopyBuffer(p.cmd, src.buffer, b.buffer, 1, &region);
            }
        });
    }
    // 整缓冲按四字节重复填充. 先核对 UAV 角色, 实际发出的是传输写.
    void Commands::ClearBufferUInt(Buffer *target, uint32_t value)
    {
        Record("ClearBufferUInt", [&](Packet &p) {
            auto &b = p.Owned(target);
            Require(b.desc.canHaveUAVs && b.desc.byteSize % 4 == 0, "UInt clear requires aligned UAV");
            p.Use(b, {0, b.desc.byteSize}, State::CopyDest);
            p.EndRendering();
            owner->vk.cmdFillBuffer(p.cmd, b.buffer, 0, b.desc.byteSize, value);
        });
    }
    // 先核对方向和自复制重叠, 再登记源读和目标写. 同一缓冲的两段按各自区间同步.
    void Commands::CopyBuffer(Buffer *dest, uint64_t offset, Buffer *source, uint64_t from, uint64_t size)
    {
        Record("CopyBuffer", [&](Packet &p) {
            auto &dst = p.Owned(dest);
            auto &src = p.Owned(source);
            Require(!dst.desc.isVolatile && !src.desc.isVolatile && dst.desc.cpuAccess != CpuAccessMode::Write &&
                        src.desc.cpuAccess != CpuAccessMode::Read,
                    "invalid copy direction");
            Require(size && (&src != &dst || (offset > from ? offset - from : from - offset) >= size),
                    "empty or overlapping buffer copy");
            p.Use(src, {from, size}, State::CopySource);
            p.Use(dst, {offset, size}, State::CopyDest);
            // 即使两个端点早已准备好, 复制也不能留在动态渲染作用域.
            p.EndRendering();
            VkBufferCopy region{from, offset, size};
            owner->vk.cmdCopyBuffer(p.cmd, src.buffer, dst.buffer, 1, &region);
        });
    }
}
