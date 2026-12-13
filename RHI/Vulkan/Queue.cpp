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
/// @brief 按队列顺序衔接首用并接受完整批次, 由渲染时间线回收物理包. 接受后不再分配保活存储.
/// 窗口同步只借给一次匹配的提交. 宿主另行观察提交 fence 与呈现 fence.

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
    /// @brief 超时保留待收拢的工作. 其它错误停止新工作, 关闭时向宿主回传原因, 避免重试覆盖首错.
    static bool ObservationFailed(ResourceDevice &device, Issue *failure, const char *operation, VkResult result)
    {
        if (result != VK_TIMEOUT)
        {
            device.Stop(result);
            if (failure)
            {
                *failure = Failure{operation, result};
            }
        }
        device.Report(operation, result);
        return false;
    }

    /// @brief 只按计数器证明的前缀退休. 查询失败不推进 completed, 未确认的批次继续由队列保管.
    bool Queue::Collect(Issue *failure)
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
            return ObservationFailed(device, failure, "vkGetSemaphoreCounterValue", status);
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
    // 等待成功后, 计数器查询仍可能首次报告设备丢失. 只由 Collect 根据实际观察值推进完成前缀.
    bool Queue::Wait(uint64_t target, Issue *failure)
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
            return ObservationFailed(device, failure, "vkWaitSemaphores", rc);
        }
        // 复用轮询的唯一退休路径. 等待期间也可能已有更多批次完成.
        if (!Collect(failure))
        {
            return false;
        }
        if (completed < target)
        {
            return ObservationFailed(device, failure, "timeline wait below target", VK_SUCCESS);
        }
        return true;
    }
    /// @brief 正常退出只等待本队列最后一次接受. 丢失时可能在用的批次须另行收拢, 不发布完成.
    bool Queue::Drain(Issue *failure)
    {
        if (!OnThread())
        {
            return false;
        }
        if (!device.Lost())
        {
            return Wait(accepted, failure);
        }
        if (pending.empty())
        {
            return true;
        }
        // 失败提交没有可等待的票据. 队列失效收拢只给出销毁依据, 不触发 Complete 或更新计数.
        const auto result = device.vk.queueWaitIdle(native);
        if (result != VK_SUCCESS && result != VK_ERROR_DEVICE_LOST)
        {
            return ObservationFailed(device, failure, "vkQueueWaitIdle(lost)", result);
        }
        pending.clear();
        return true;
    }

    // 同一包装可以跨取得复用, 授权只覆盖当前打开的物理包.
    uint64_t AuthorizeWindow(CommandList *commands, Texture &target, uint64_t acquisition)
    {
        auto *list = dynamic_cast<Commands *>(commands);
        auto *image = dynamic_cast<TextureImpl *>(&target);
        if (!list || !image || !image->window || image->storage.device.Get() != list->owner.Get() ||
            !list->owner->queue->OnThread() || !list->owner->Ready() || !list->HasOpenRecording() ||
            list->packet->invalid || list->packet->windowTarget || !acquisition || image->acquisition)
        {
            return 0;
        }
        auto &work = *list->packet;
        work.windowTarget = image;
        work.acquisition = acquisition;
        image->acquisition = acquisition;
        return work.recording;
    }

    // 清除图像上的取得号, 使旧包无法再次通过归属检查. 强引用仍由弃包或完成退休解除.
    void RevokeWindow(Texture &target) noexcept
    {
        static_cast<TextureImpl &>(target).acquisition = 0;
    }

    // 准备与实际提交分别核对同一包. 取消准备可省去颜色条件, 仍须命中原取得和录制身份.
    bool WindowReady(CommandList *commands, Texture &target, uint64_t acquisition, uint64_t recording,
                     bool requireColor)
    {
        auto *list = dynamic_cast<Commands *>(commands);
        if (!list || !list->HasUnsubmittedRecording())
        {
            return false;
        }
        const auto &work = *list->packet;
        if (work.windowTarget.Get() != &target || work.recording != recording ||
            work.acquisition != acquisition || static_cast<TextureImpl &>(target).acquisition != acquisition)
        {
            return false;
        }
        if (!requireColor)
        {
            return true;
        }
        // 窗口只有一个子资源. 以实际访问尾部核对 Close, 不能依靠声明的 final.
        const auto it = work.uses.find(&target);
        return work.windowCleared && it != work.uses.end() && !it->second.ranges.empty() &&
               it->second.ranges.begin()->second.last.layout == VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    }

    // 将同步对象限于本次验证委托. 由物理编号排除同一逻辑列表重开后产生的另一份录制.
    uint64_t ExecuteWindow(Device &device, CommandList &list, CommandList &native, WindowSubmission &sync)
    {
        auto &commands = static_cast<Commands &>(native);
        auto &queue = *commands.owner->queue;
        if (queue.window || !commands.HasUnsubmittedRecording())
        {
            return 0;
        }
        // Validation 必须观察 Execute 成败. 任何拒绝或异常都不能把借用留给下一次调用.
        struct Scope
        {
            Queue &queue;
            ~Scope()
            {
                queue.window = nullptr;
                queue.windowRecording = 0;
            }
        } scope{queue};
        queue.windowRecording = commands.packet->recording;
        queue.window = &sync;
        return device.ExecuteCommandList(&list);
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
            // 普通路径即使持有正确图像也不能提交窗口包, 反之离屏工作不得拿走窗口信号.
            const auto &packet = *list->packet;
            Require(window ? count == 1 && packet.windowTarget && packet.recording == windowRecording
                           : !packet.windowTarget, "missing or foreign window handoff");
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
        // 等待范围覆盖首用前缀. 两条时间线分别服务 RHI 批次和宿主窗口操作.
        const uint64_t waitValue = 0;
        // 只有窗口包才追加宿主时间线和二进制 finished. 二进制项仍须保留对应的值下标.
        const uint64_t values[] = {value, window ? window->value : 0, 0};
        const VkSemaphore signals[] = {timeline, window ? window->timeline : VK_NULL_HANDLE,
                                       window ? window->finished : VK_NULL_HANDLE};
        const VkPipelineStageFlags stage = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
        signal.signalSemaphoreValueCount = window ? 3u : 1u;
        signal.pSignalSemaphoreValues = values;
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO, &signal};
        if (window)
        {
            signal.waitSemaphoreValueCount = 1;
            signal.pWaitSemaphoreValues = &waitValue;
            submit.waitSemaphoreCount = 1;
            submit.pWaitSemaphores = &window->available;
            submit.pWaitDstStageMask = &stage;
        }
        submit.commandBufferCount = n;
        submit.pCommandBuffers = buffers.data();
        submit.signalSemaphoreCount = signal.signalSemaphoreValueCount;
        submit.pSignalSemaphores = signals;
        const auto rc = device.vk.queueSubmit(native, 1, &submit, window ? window->fence : VK_NULL_HANDLE);
        if (window)
        {
            // 先把原生结果留给宿主. 即使返回时有额外诊断, 仍可区分已接受, 未发出和须隔离的提交.
            window->result = rc;
            window->accepted = rc == VK_SUCCESS ? value : 0;
        }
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
    // 仅读取已观察的完成前缀, 不发起新查询. 平台在同一线程按此前缀解除帧内短期引用.
    uint64_t CompletedGraphics(Device &owner) noexcept
    {
        return static_cast<ResourceDevice &>(owner).queue->completed;
    }

    // 窗口只有一个子资源. 历史由已接受的包写回, 取消和未提交的清除不改变下一次入口.
    ResourceStates WindowEntry(Texture &target) noexcept
    {
        return static_cast<TextureImpl &>(target).history.empty() ? State::Common : State::Present;
    }

    // 停机入口仍持有直接设备, 包装设备不能代替该设备的队列所有者.
    bool DrainResources(Device &owner, Issue &failure) noexcept
    {
        auto *impl = dynamic_cast<ResourceDevice *>(&owner);
        failure.reset();
        return impl && impl->queue->Drain(&failure);
    }
}
