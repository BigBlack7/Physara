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

#include "Device.hpp"

/// @file
/// @brief 一份自有对象独占一次原生分配. 图像借用不调用 Bind, 不获得内存释放权.

namespace Physara::RHI::Vulkan
{
    /// @brief 持有设备到内存释放之后. 外层析构先解除映射并销毁父 Buffer 或 Image.
    class Allocation final
    {
    public:
        explicit Allocation(ResourceDevice &owner) : device(&owner) {}
        ~Allocation();
        Allocation(const Allocation &) = delete;
        Allocation &operator=(const Allocation &) = delete;

        /// @brief 一次性查询并绑定本设备刚创建的对象. 偏移零满足原生对齐, 主机方向决定可见性要求.
        /// @pre 外层已接管原生对象且尚未分配. 失败后丢弃整个候选, 已取得的内存随外层资源回滚.
        [[nodiscard]] bool Bind(VkBuffer buffer, CpuAccessMode access);
        [[nodiscard]] bool Bind(VkImage image);

        const RefCountPtr<ResourceDevice> device;
        VkDeviceMemory memory{};
        MemoryRequirements requirements{}; ///< 驱动报告的字节数和对齐. 独占分配使用相同的字节数.
        std::uint32_t type{}; ///< 仅在持有内存时有效, 是设备内存类型表的索引.
        VkMemoryPropertyFlags flags{}; ///< 实选类型的全部属性, 主机缓存维护依据此值.

    private:
        /// @brief 筛选兼容类型并按需关联专用对象. 只有原生分配成功才登记内存与计数.
        /// @pre needs 的下一节点为本次查询填写的 VkMemoryDedicatedRequirements.
        [[nodiscard]] bool Allocate(const VkMemoryRequirements2 &needs, VkMemoryDedicatedAllocateInfo dedicated,
                                    CpuAccessMode access);
    };

    /// @brief 按分配起点计算覆盖给定字节区间的最小缓存维护范围. 空区间或越界返回空结果.
    /// @pre range 是实际长度, 不含剩余范围哨兵. size 为整份映射的分配字节数, atom 是设备报告的正数.
    [[nodiscard]] std::optional<BufferRange> MaintenanceRange(BufferRange range, VkDeviceSize size,
                                                             VkDeviceSize atom) noexcept;
}
