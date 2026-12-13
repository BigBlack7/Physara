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
#include "Queue.hpp"

/// @file
/// @brief 队列接受和时间线完成是两个独立发布点. 提交后不再分配保活存储.

#include <algorithm>
#include <array>
#include <iterator>

#include "CommandList.hpp"
#include "Window.hpp"

namespace Physara::RHI::Vulkan
{
    Queue::Queue(ResourceDevice &owner, VkQueue handle)
        : device(owner), native(handle), thread(std::this_thread::get_id())
    {
    }
    // 宿主在交还设备之前先收拢所有批次. 这里只释放 RHI 自有的时间线, 队列仍归宿主.
    Queue::~Queue()
    {
        if (timeline)
        {
            device.vk.destroySemaphore(device.device, timeline, nullptr);
        }
    }
    // 每个在途槽对应一个物理包. 总数上限也包含未提交包, 因而驱动接受后无需扩容.
    Issue Queue::Initialize()
    {
        pending.reserve(MaxPackets);
        VkSemaphoreTypeCreateInfo type{VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO, nullptr,
                                       VK_SEMAPHORE_TYPE_TIMELINE, 0};
        VkSemaphoreCreateInfo info{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO, &type};
        VkSemaphore handle{};
        const auto rc = device.vk.createSemaphore(device.device, &info, nullptr, &handle);
        if (rc != VK_SUCCESS)
        {
            return Failure{"vkCreateSemaphore(RHI)", rc};
        }
        timeline = handle;
        return {};
    }
    // 以资源设备装配线程为准, 共享同一原生队列的窗口操作也须由宿主在此线程串行推进.
    bool Queue::OnThread() const noexcept
    {
        if (thread == std::this_thread::get_id())
        {
            return true;
        }
        device.Report("queue owner thread required");
        return false;
    }
    /// @brief 只消费真实计数器证明的前缀. 观察失败封住新工作, 原批次仍归队列.
    bool Queue::Collect()
    {
        if (!OnThread() || device.Lost())
        {
            return false;
        }
        if (pending.empty())
        {
            return true;
        }
        uint64_t value{};
        const auto status = device.vk.getSemaphoreCounterValue(device.device, timeline, &value);
        if (status != VK_SUCCESS || value < completed || value > accepted)
        {
            device.Stop(status);
            device.Report("vkGetSemaphoreCounterValue", status);
            return false;
        }
        // 一个票据可能覆盖多份列表. 依次发布完成观察, 移除包时才释放该包实际持有的依赖.
        completed = value;
        std::erase_if(pending, [&](auto &item) {
            if (item->ticket > completed)
            {
                return false;
            }
            item->Complete();
            return true;
        });
        return true;
    }
    // 显式等待只针对调用者的快照. 超时允许重试, 其它错误封住新工作但保留未确认的在途包.
    bool Queue::Wait(uint64_t target)
    {
        if (!OnThread() || device.Lost())
        {
            return false;
        }
        if (target > accepted)
        {
            device.Report("wait requires accepted submission");
            return false;
        }
        if (target <= completed)
        {
            return true;
        }
        VkSemaphoreWaitInfo wait{VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO};
        wait.semaphoreCount = 1;
        wait.pSemaphores = &timeline;
        wait.pValues = &target;
        const auto rc = device.vk.waitSemaphores(device.device, &wait, 1000000000ull);
        if (rc != VK_SUCCESS)
        {
            if (rc != VK_TIMEOUT)
            {
                device.Stop(rc);
            }
            device.Report("vkWaitSemaphores", rc);
            return false;
        }
        // 复用轮询的唯一退休路径. 等待期间也可能已有更多批次完成.
        if (!Collect())
        {
            return false;
        }
        if (completed < target)
        {
            device.Stop(VK_SUCCESS);
            device.Report("timeline wait below target");
            return false;
        }
        return true;
    }
    /// @brief 正常退出只等待本队列最后一次接受. 丢失时可能在用的批次须另行收拢, 不发布完成.
    bool Queue::Drain()
    {
        if (!OnThread())
        {
            return false;
        }
        if (!device.Lost())
        {
            return Wait(accepted);
        }
        if (pending.empty())
        {
            return true;
        }
        // 失败提交没有可等待的票据. 队列失效收拢只给出销毁依据, 不触发 Complete 或更新计数.
        const auto result = device.vk.queueWaitIdle(native);
        if (result != VK_SUCCESS && result != VK_ERROR_DEVICE_LOST)
        {
            device.Report("vkQueueWaitIdle(lost)", result);
            return false;
        }
        pending.clear();
        return true;
    }

    /// @brief 先核对整个批次, 确认可提交后才移动物理录制. 时间线只在驱动接受后前进.
    uint64_t Queue::Submit(CommandList *const *lists, size_t count)
    {
        Require(lists && count <= MaxPackets, "invalid list array or count");
        std::array<Commands *, MaxPackets> batch{};
        for (size_t i = 0; i < count; ++i)
        {
            auto *list = dynamic_cast<Commands *>(lists[i]);
            Require(list && list->owner.Get() == &device && list->packet && list->packet->closed &&
                        !list->packet->invalid,
                    "foreign, open or invalid list");
            Require(std::find(batch.begin(), batch.begin() + i, list) == batch.begin() + i, "duplicate command list");
            batch[i] = list;
        }
        // 只在差值受限时主动观察完成. 不能为本次尝试提前消耗时间线值.
        if (accepted - completed >= device.adapter.maxTimelineDifference)
        {
            Require(Collect(), "cannot observe timeline capacity");
        }
        Require(accepted < UINT64_MAX && accepted - completed < device.adapter.maxTimelineDifference, "timeline limit");
        std::array<VkCommandBuffer, 2 * MaxPackets> buffers{};
        Transitions tails;
        uint32_t n = 0;
        // 按调用方顺序把每对 prefix 和 cmd 排在一起. 后项看到的是临时末态, 任一准备失败都可重试.
        for (size_t i = 0; i < count; ++i)
        {
            auto &work = *batch[i]->packet;
            work.Prefix(tails);
            buffers[n++] = work.prefix;
            buffers[n++] = work.cmd;
        }
        const auto value = accepted + 1;
        VkTimelineSemaphoreSubmitInfo signal{VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO};
        signal.signalSemaphoreValueCount = 1;
        signal.pSignalSemaphoreValues = &value;
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO, &signal};
        submit.commandBufferCount = n;
        submit.pCommandBuffers = buffers.data();
        submit.signalSemaphoreCount = 1;
        submit.pSignalSemaphores = &timeline;
        const auto rc = device.vk.queueSubmit(native, 1, &submit, VK_NULL_HANDLE);
        // 丢失返回不能证明没有原生访问. 批次保留在隔离的停机路径, 不给它一个可等待的值.
        for (size_t i = 0; i < count; ++i)
        {
            auto work = std::move(batch[i]->packet);
            if (rc == VK_SUCCESS)
            {
                work->Accept(value);
            }
            if (rc == VK_ERROR_DEVICE_LOST)
            {
                work->quarantined = true;
            }
            if (rc == VK_SUCCESS || rc == VK_ERROR_DEVICE_LOST)
            {
                pending.push_back(std::move(work));
            }
        }
        // 普通提交失败的包已经随局部持有者释放. 失败时从此处退出, 不把临时末态写回资源.
        CheckNative(rc, "vkQueueSubmit");
        for (auto &[target, tail] : tails)
        {
            // 仅保留仍能区分访问事实的边界. 长期局部写入不积累已被整段覆盖的分割点.
            for (auto i = tail.access.begin(); i != tail.access.end();)
            {
                auto next = std::next(i);
                if (next != tail.access.end() && next->second == i->second)
                {
                    tail.access.erase(next);
                }
                else
                {
                    i = next;
                }
            }
            target->swap(tail.access);
        }
        accepted = value;
        return value;
    }

    // 空批无工作. 其余失败通过设备统一报告, 返回零不说明哪一阶段失败或能否重试.
    uint64_t ResourceDevice::ExecuteCommandLists(CommandList *const *lists, size_t count, CommandQueue type)
    {
        if (!count || !queue->OnThread())
        {
            return 0;
        }
        return Prepare(*this, "ExecuteCommandLists", [&] {
            Require(type == CommandQueue::Graphics, "unsupported execution queue");
            return queue->Submit(lists, count);
        });
    }
    // 此入口只确认同队列的既有依赖, 没有发布新票据或 CPU 等待的含义.
    void ResourceDevice::QueueWaitForCommandList(CommandQueue wait, CommandQueue source, uint64_t target)
    {
        if (!queue->OnThread() || !Ready())
        {
            return;
        }
        // 同队列已经按提交顺序串联, 所需内存依赖由后继录制入口提供.
        if (wait != CommandQueue::Graphics || source != wait || !target || target > queue->accepted)
        {
            Report("invalid queue dependency");
        }
    }
    // 仅匹配当前设备 Graphics 队列的借用请求. 调用方不取得提交调度权.
    Object ResourceDevice::GetNativeQueue(ObjectType type, CommandQueue which)
    {
        if (Ready() && which == CommandQueue::Graphics && type == ObjectTypes::VK_Queue)
        {
            return queue->native;
        }
        return nullptr;
    }
    // 取进入调用时的最后接受值, 不等待其它所有者的窗口信号.
    bool ResourceDevice::WaitForIdle()
    {
        return queue->Wait(queue->accepted);
    }
    // 可用队列只轮询. 已锁存丢失时不能再按计数器的正常完成规则退休.
    void ResourceDevice::RunGarbageCollection()
    {
        if (Lost())
        {
            queue->Drain();
            return;
        }
        queue->Collect();
    }
    // Platform 的停机入口仍持有直接设备, 包装设备不能代替该设备的队列所有者.
    bool DrainResources(Device &owner) noexcept
    {
        auto *impl = dynamic_cast<ResourceDevice *>(&owner);
        return impl && impl->queue->Drain();
    }
}
