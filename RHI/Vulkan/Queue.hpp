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
/// @brief 单队列拥有完成时间线与在途批次. 各录制独占命令池, 异线程最终释放不触碰其它池.

#include <atomic>
#include <memory>
#include <thread>
#include <vector>

#include "Device.hpp"

namespace Physara::RHI::Vulkan
{
    struct Packet;
    struct WindowSubmission;

    /// @brief 宿主与 RHI 共用相同的队列 owner. 只有 owner 可以提交和推进完成前缀.
    struct Queue
    {
        explicit Queue(ResourceDevice &owner, VkQueue handle);
        ~Queue();
        /// @brief 提前保留全部在途槽并建立初值为零的私有时间线. 创建失败时不交付资源设备.
        Issue Initialize();
        bool OnThread() const noexcept;
        /// @brief 非阻塞观察队列. true 表示本次观察未失败, 可回收范围以 completed 为准.
        /// @param failure 关闭时接收终止错误, 普通轮询只经设备回调报告.
        bool Collect(Issue *failure = nullptr);
        /// @brief 只等已接受的目标. 超时保留原批次, 等待或后续查询的终止错误经 failure 交回.
        bool Wait(uint64_t target, Issue *failure = nullptr);
        /// @brief 停机时由 owner 收拢已接受的工作. 失效后只确认可销毁性. 返回 false 时仍须保留队列.
        bool Drain(Issue *failure = nullptr);
        /// @brief 非空批先整体预检并按提交顺序准备入口, 再一次委托原生队列.
        /// @return 成功时所有列表共享非零票据. 原生提交已尝试后不重放, 异常交由设备入口报告.
        /// @note 存在 window 时只允许匹配 windowRecording 的单包. 普通批次一律拒绝带窗口目标的录制.
        uint64_t Submit(CommandList *const *lists, size_t count);

        static constexpr size_t MaxPackets = 128;
        ResourceDevice &device;
        VkQueue native;
        const std::thread::id thread;
        VkSemaphore timeline{};
        WindowSubmission *window{}; ///< 仅在匹配提交调用栈内有效, 预检失败也须归还.
        uint64_t windowRecording{}; ///< 对应授权包的物理编号. 与 window 在同一作用域撤销.
        // recording 在准备物理包时分配. accepted 和 completed 只统计本队列的真实接受和完成前缀.
        uint64_t recording{}, accepted{}, completed{};
        // 创建和认领串行进行. 最后一个 CPU 引用可能在其它线程解除, 因此退还额度使用原子操作.
        std::atomic_size_t packets{}, events{}, timers{};
        std::atomic_uint64_t uploadBytes{};
        std::atomic_bool immediate{};
        // 正常按接受顺序持有, 末尾还可能是设备丢失时无票据的隔离包.
        std::vector<std::unique_ptr<Packet>> pending;
    };
}
