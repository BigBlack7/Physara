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
/// @brief 以缓冲字节或单个纹理子资源为坐标. 状态声明和真实读写分别维护.

#include <map>
#include "Device.hpp"

namespace Physara::RHI::Vulkan
{
    /// @brief 创建和显式用途共享资源角色判定. Unknown 只能用于未跟踪的创建描述.
    bool ValidBufferState(const BufferDesc &desc, ResourceStates state);
    bool ValidImageState(const TextureDesc &desc, ResourceStates state);

    /// @brief 已发生的访问保留最后写入与此后的读取域. 图像另需记住真实布局.
    /// stages 与 mask 为累计域. writes 表示累计访问中包含写, 不能据此判断像素已定义或命令已完成.
    struct Access
    {
        VkPipelineStageFlags2 stages{};
        VkAccessFlags2 mask{};
        VkImageLayout layout{};
        bool writes{};
        // 入口记录所需读域, 尾部记录已满足的读域. Pixel 与 NonPixel 分开, 避免从累计掩码反推阶段组合.
        ResourceStates reads{};
        bool operator==(const Access &) const = default;
    };
    /// @brief 相邻键界定半开区间. 仅在原生接受后更新资源持有的尾部事实.
    using History = std::map<uint64_t, Access>;

    /// @brief 本录制的入口需求与尾部结果. 入口布局固定为首次使用, 访问域覆盖后续消费.
    /// first 保持首用布局, last 随访问推进. replaced 表示包内已有写入, 合并时可替换前序历史.
    struct Interval
    {
        Access first{}, last{};
        bool replaced{};
    };
}
