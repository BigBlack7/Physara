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
/// @brief 事件只观察时间线的既有值. 计时对象独占两个查询位置, 结果和所在批次的完成分别检查.

namespace Physara::RHI::Vulkan
{
    /// @brief 事件只保存设备和已接受前缀. 零值表示没有等待义务, 不能证明未提交的复制已完成.
    class Event final : public RefCounter<EventQuery>
    {
      public:
        explicit Event(ResourceDevice &d) : owner(&d) { ++d.queue->events; }
        ~Event() override { --owner->queue->events; }
        RefCountPtr<ResourceDevice> owner;
        uint64_t value{};
    };
    /// @brief 每个对象独占一对原生时间戳. recording 非零时由该包配对, 接受后改由 ticket 标识.
    /// seconds 保存本代已解析的结果, 有值时即使为零也表示测量已完成.
    class Timer final : public RefCounter<TimerQuery>
    {
      public:
        explicit Timer(ResourceDevice &d) : owner(&d) { ++d.queue->timers; }
        ~Timer() override
        {
            if (pool)
            {
                owner->vk.destroyQueryPool(owner->device, pool, nullptr);
            }
            --owner->queue->timers;
        }
        RefCountPtr<ResourceDevice> owner;
        VkQueryPool pool{};
        std::atomic_uint64_t recording{};
        uint64_t ticket{};
        bool ended{};
        std::optional<float> seconds;
    };

    // 查询只在设备 owner 上操作. 匹配公开类型仍须核对实际资源设备.
    template <class Impl, class Query> static Impl *OwnedQuery(ResourceDevice &device, Query *query)
    {
        if (!device.queue->OnThread() || !device.Ready())
        {
            return nullptr;
        }
        auto *q = dynamic_cast<Impl *>(query);
        if (!q || q->owner.Get() != &device)
        {
            device.Report("invalid query or owner");
            return nullptr;
        }
        return q;
    }
    // 额度按仍存活的事件对象计, 复位只释放快照, 不归还对象额度.
    EventQueryHandle ResourceDevice::CreateEventQuery()
    {
        return Prepare(*this, "CreateEventQuery", [&] {
            Require(queue->OnThread() && queue->events < 4096, "event capacity or owner");
            return EventQueryHandle::Create(new Event(*this));
        });
    }
    // 已捕获的非零前缀必须先复位. 后续提交不会扩大本次事件的等待范围.
    void ResourceDevice::SetEventQuery(EventQuery *query, CommandQueue source)
    {
        if (auto *q = OwnedQuery<Event>(*this, query))
        {
            if (q->value || source != CommandQueue::Graphics)
            {
                Report("SetEventQuery requires reset and graphics queue");
                return;
            }
            q->value = queue->accepted;
        }
    }
    // 已观察到的前缀可以直接命中, 否则只做一次不阻塞的收割.
    bool ResourceDevice::PollEventQuery(EventQuery *query)
    {
        auto *q = OwnedQuery<Event>(*this, query);
        return q && (q->value <= queue->completed || (queue->Collect() && q->value <= queue->completed));
    }
    // 等待失败通过设备诊断返回. 事件仍保留原目标, 超时后可再次观察.
    void ResourceDevice::WaitEventQuery(EventQuery *query)
    {
        if (auto *q = OwnedQuery<Event>(*this, query))
        {
            queue->Wait(q->value);
        }
    }
    // 清除快照不改变提交责任, 也不强制等待对应批次.
    void ResourceDevice::ResetEventQuery(EventQuery *query)
    {
        if (auto *q = OwnedQuery<Event>(*this, query))
        {
            q->value = 0;
        }
    }

    // 时间戳为可选能力. 创建前同时检查计时分发, 当前队列的有效位数和设备周期.
    TimerQueryHandle ResourceDevice::CreateTimerQuery()
    {
        return Prepare(*this, "CreateTimerQuery", [&] {
            Require(queue->OnThread() && queue->timers < 256, "timer capacity or owner");
            Require(vk.cmdWriteTimestamp2 && enabled.family < adapter.families.size() &&
                        adapter.families[enabled.family].timestampValidBits &&
                        adapter.families[enabled.family].timestampValidBits <= 64 &&
                        adapter.properties.limits.timestampPeriod > 0,
                    "timestamps unavailable");
            auto q = std::make_unique<Timer>(*this);
            VkQueryPoolCreateInfo info{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
            info.queryType = VK_QUERY_TYPE_TIMESTAMP;
            info.queryCount = 2;
            VkQueryPool result{};
            CheckNative(vk.createQueryPool(device, &info, nullptr, &result), "vkCreateQueryPool");
            q->pool = result;
            return TimerQueryHandle::Create(q.release());
        });
    }
    /// @brief 先登记查询再写入. 不允许覆盖未解析的一代, reset 必须在动态渲染作用域之外执行.
    void Packet::Timestamp(TimerQuery *object, bool begin)
    {
        auto *q = dynamic_cast<Timer *>(object);
        Require(q && q->owner.Get() == &owner, "foreign timer");
        if (begin)
        {
            Require(!q->recording.load() && (!q->ticket || q->seconds.has_value()), "timer already pending");
            // 先保活查询, 再覆盖上一代已解析结果. 登记分配失败时不会发出原生 reset.
            queries.emplace_back(q);
            q->recording = recording;
            q->ended = false;
            q->seconds.reset();
            q->ticket = 0;
            EndRendering();
            owner.vk.cmdResetQueryPool(cmd, q->pool, 0, 2);
        }
        else
        {
            Require(q->recording == recording && !q->ended, "unpaired timer");
            q->ended = true;
        }
        owner.vk.cmdWriteTimestamp2(
            cmd, begin ? VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT : VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, q->pool,
            begin ? 0u : 1u);
    }
    // Close 不能留下需要由另一份物理录制结束的区间.
    void Packet::CheckTimers() const
    {
        for (auto &item : queries)
        {
            Require(static_cast<Timer *>(item.Get())->ended, "missing EndTimerQuery");
        }
    }
    // 接受时关联整批票据, 弃用时保持零票据. 解除录制占用本身不证明查询已有结果.
    void Packet::RetireTimers(bool abandon) noexcept
    {
        for (auto &item : queries)
        {
            auto *q = static_cast<Timer *>(item.Get());
            if (!abandon)
            {
                q->ticket = ticket;
            }
            q->recording = 0;
        }
    }
    // 普通计时的配对错误沿录制失败路径报告, 开始和结束必须使用同一查询对象.
    void Commands::BeginTimerQuery(TimerQuery *query)
    {
        Record("BeginTimerQuery", [&](Packet &p) { p.Timestamp(query, true); });
    }
    void Commands::EndTimerQuery(TimerQuery *query)
    {
        Record("EndTimerQuery", [&](Packet &p) { p.Timestamp(query, false); });
    }
    // 图计时是可选统计. 登记内存不足时跳过该点, 协议错误仍向执行器的诊断作用域报告.
    bool Commands::TryBeginGraphTimer(TimerQuery &query)
    {
        if (!packet || !packet->graph || packet->invalid || !owner->queue->OnThread() || !owner->Ready())
        {
            return false;
        }
        try
        {
            packet->Timestamp(&query, true);
            return true;
        }
        catch (const std::bad_alloc &)
        {
            return false;
        }
        catch (const std::exception &e)
        {
            owner->Report(e.what());
            return false;
        }
    }
    /// @brief 旧代 availability 在新 reset 实际执行之前仍可能为真. 先证明本代批次完成, 再读取双端.
    bool ResourceDevice::PollTimerQuery(TimerQuery *query)
    {
        auto *q = OwnedQuery<Timer>(*this, query);
        if (!q || !q->ticket)
        {
            return false;
        }
        if (q->seconds)
        {
            return true;
        }
        if (q->ticket > queue->completed && (!queue->Collect() || q->ticket > queue->completed))
        {
            return false;
        }
        struct ResultPair
        {
            uint64_t time, available;
        };
        ResultPair results[2]{};
        auto status = vk.getQueryPoolResults(device, q->pool, 0, 2, sizeof(results), results, sizeof(ResultPair),
                                             VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
        if (status == VK_NOT_READY)
        {
            return false;
        }
        if (status != VK_SUCCESS)
        {
            Report("vkGetQueryPoolResults", status);
            return false;
        }
        if (!results[0].available || !results[1].available)
        {
            return false;
        }
        // 先按队列有效位数做模减法, 再把设备的纳秒周期换成秒, 允许两个端点落在同一 tick.
        auto bits = adapter.families[enabled.family].timestampValidBits;
        auto ticks = (results[1].time - results[0].time) & (UINT64_MAX >> (64 - bits));
        q->seconds = static_cast<float>(double(ticks) * adapter.properties.limits.timestampPeriod * 1e-9);
        return true;
    }
    // 直接取值可能有限等待. 失败和合法的零秒都返回零, 调用方须结合 Poll 结果及诊断判断.
    float ResourceDevice::GetTimerQueryTime(TimerQuery *query)
    {
        auto *q = OwnedQuery<Timer>(*this, query);
        if (!q)
        {
            return 0;
        }
        if (!q->ticket)
        {
            Report("timer not accepted");
            return 0;
        }
        if (!queue->Wait(q->ticket))
        {
            return 0;
        }
        if (!PollTimerQuery(q))
        {
            if (!Lost())
            {
                Report("timer unavailable");
            }
            return 0;
        }
        return *q->seconds;
    }
    // 正在录制或已提交但结果尚未解析的区间不能被复位. 真正的池重置留给下次开始命令.
    void ResourceDevice::ResetTimerQuery(TimerQuery *query)
    {
        if (auto *q = OwnedQuery<Timer>(*this, query))
        {
            if (q->recording || (q->ticket && !q->seconds))
            {
                Report("unresolved timer");
                return;
            }
            q->ticket = 0;
            q->seconds.reset();
        }
    }
}
