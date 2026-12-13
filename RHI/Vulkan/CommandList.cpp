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
/// @brief 列表只提供录制窗口. 物理命令缓冲的存储和本次访问的资源一起移交队列.

namespace Physara::RHI::Vulkan
{
    // 计数覆盖正在准备, 已关闭和在途的所有物理包. Begin 失败也由同一析构路径退还额度.
    Packet::Packet(ResourceDevice &device, uint64_t id)
        : owner(device), recording(id), tracker(device.GetMessageCallback())
    {
        ++owner.queue->packets;
    }
    // 未提交包直接放弃, 正常在途包先由 Complete 交付观察. 丢失隔离包只有在失效收拢后才释放.
    Packet::~Packet()
    {
        if (!ticket)
        {
            RetireTimers(true);
        }
        for (auto &[resource, use] : uses)
        {
            if (use.buffer)
            {
                --use.buffer->reservations;
            }
            // 无票据也可能处于失效隔离. 只有确认未被使用时, 池才可沿用此前的已接受状态.
            if (use.observation && !ticket && !quarantined)
            {
                use.observation->unused = true;
            }
        }
        // 版本槽在写入时独占. uses 中的缓冲强引用仍存活, 直到这里交还完全部槽.
        for (auto &v : versions)
        {
            std::atomic_ref(v.object->versions[v.slot]).store(0);
        }
        owner.queue->uploadBytes -= uploadCharge;
        if (pool)
        {
            owner.vk.destroyCommandPool(owner.device, pool, nullptr);
        }
        --owner.queue->packets;
    }
    /// @brief 每份物理录制独立分配两个主命令缓冲. 未提交时可以单独销毁, 不影响别的批次.
    void Packet::Begin()
    {
        VkCommandPoolCreateInfo info{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        info.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT | VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        info.queueFamilyIndex = owner.enabled.family;
        VkCommandPool result{};
        CheckNative(owner.vk.createCommandPool(owner.device, &info, nullptr, &result), "vkCreateCommandPool");
        pool = result;
        VkCommandBuffer handles[2]{};
        VkCommandBufferAllocateInfo alloc{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, nullptr, pool,
                                          VK_COMMAND_BUFFER_LEVEL_PRIMARY, 2};
        CheckNative(owner.vk.allocateCommandBuffers(owner.device, &alloc, handles), "vkAllocateCommandBuffers");
        // 同一个池内两个缓冲共享寿命, 只有 prefix 可能在整批预检重试时单独重录.
        prefix = handles[0];
        cmd = handles[1];
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        CheckNative(owner.vk.beginCommandBuffer(cmd, &begin), "vkBeginCommandBuffer");
    }
    // 直接传输和作用域外的依赖共用此出口, 无活动渲染时也可调用.
    void Packet::EndRendering() noexcept
    {
        if (rendering)
        {
            owner.vk.cmdEndRendering(cmd);
            rendering = false;
        }
    }
    /// @brief 关闭只生成最终状态和主机读依赖. 接受票据与可读结果在队列的两个不同阶段发布.
    void Packet::Close()
    {
        EndRendering();
        CheckTimers();
        // 恢复属于后续状态转换. 先结束前一组请求, 不让 Common 把写用途与恢复状态合并.
        Commit();
        tracker.KeepBufferInitialStates();
        tracker.KeepTextureInitialStates();
        Commit();
        for (auto &[resource, use] : uses)
        {
            // HOST_READ 的内存依赖在提交前录入. 时间线完成和非 coherent 失效分别由队列和 Map 处理.
            if (use.buffer && use.buffer->desc.cpuAccess == CpuAccessMode::Read)
            {
                AccessRange(use, 0, use.buffer->desc.byteSize,
                            {VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT});
            }
            if (!use.observation)
            {
                continue;
            }
            // 只回填 tracker 知道的末态, 未追踪单元继续保留登记观察时带入的前态.
            auto &states = use.observation->states;
            for (uint32_t i = 0; i < states.size(); i++)
            {
                const auto mip = use.texture ? use.texture->desc.mipLevels : 1u;
                auto state = use.texture ? tracker.GetTextureSubresourceState(&use.texture->state, i / mip, i % mip)
                                         : tracker.GetBufferState(&use.buffer->state);
                if (state != State::Unknown)
                {
                    states[i] = state;
                }
            }
        }
        Require(!invalid && !tracker.HasErrors(), "unusable recording");
        CheckNative(owner.vk.endCommandBuffer(cmd), "vkEndCommandBuffer");
    }
    // 驱动已接受整批. 先关联观察与计时对象, 再让 Common 发布永久状态并结束本地跟踪.
    void Packet::Accept(uint64_t value) noexcept
    {
        for (auto &[resource, use] : uses)
        {
            if (use.observation)
            {
                use.observation->ticket = value;
            }
        }
        // 按实际队列次序登记覆盖者. 即使图执行失败, 已录入的复制仍会覆盖主机缓冲, 必须撤销旧结果.
        for (const auto &entry : downloads)
        {
            entry.target->accepted = entry.generation;
            entry.target->ready = false;
        }
        ticket = value;
        RetireTimers(false);
        tracker.CommandListSubmitted();
    }

    // 队列已证明本批完成. 此处只交付读回标记和池观察, 实际资源在移除物理包时归还.
    void Packet::Complete() noexcept
    {
        for (auto &entry : downloads)
        {
            auto &slice = *entry.target;
            // 新请求会使旧结果过期, 晚提交的旧请求又可能覆盖新数据. 两个条件分别排除这两种情况.
            if (slice.accepted == entry.generation && slice.requested == entry.generation)
            {
                slice.ready = entry.publish;
            }
        }
        for (auto &[resource, use] : uses)
        {
            if (use.observation)
            {
                use.observation->complete = true;
            }
        }
    }

    // 列表创建只保存参数和设备. 打开时才会占用命令存储, 外部退休跟踪器没有接管入口.
    CommandListHandle ResourceDevice::CreateCommandList(const CommandListParameters &params)
    {
        return Prepare(*this, "CreateCommandList", [&] {
            Require(params.queueType == CommandQueue::Graphics && !params.lifetimeTracker,
                    "requires Graphics queue and device retirement");
            Require(queue->OnThread(), "wrong recording owner");
            return CommandListHandle::Create(new Commands(*this, params));
        });
    }
    Commands::~Commands()
    {
        ReleaseClaim();
    }
    // Open 失败, Close 和析构均可能到达这里, 只有成功取得资格的列表可以释放它.
    void Commands::ReleaseClaim() noexcept
    {
        if (m_Claim)
        {
            owner->queue->immediate = false;
            m_Claim = false;
        }
    }
    // 只短借仍在录制的主缓冲. 入口衔接和提交同步由队列独占.
    Object Commands::GetNativeObject(ObjectType type)
    {
        if (type == ObjectTypes::VK_CommandBuffer && packet && !packet->closed && !packet->invalid && owner->Ready())
        {
            return packet->cmd;
        }
        return nullptr;
    }
    /// @brief 先取得即时占用, 再替换允许放弃的旧包. 新录制准备失败时交还独占权.
    void Commands::Open()
    {
        auto &q = *owner->queue;
        if (!q.OnThread() || !owner->Ready())
        {
            return;
        }
        if (packet && (!packet->closed || (desc.enableImmediateExecution && !packet->invalid)))
        {
            owner->Report("Open requires initial or reusable recording");
            return;
        }
        if (desc.enableImmediateExecution && q.immediate.exchange(true))
        {
            owner->Report("overlapping immediate command lists");
            return;
        }
        m_Claim = desc.enableImmediateExecution;
        // 只有允许放弃的旧包才能到达这里. 先退还其额度, 达到上限时再尝试非阻塞收割.
        packet.reset();
        if (q.packets >= Queue::MaxPackets && !q.Collect())
        {
            ReleaseClaim();
            return;
        }
        packet = Prepare(*owner, "Open", [&] {
            Require(q.packets < Queue::MaxPackets && q.recording != UINT64_MAX, "recording budget exhausted");
            auto work = std::make_unique<Packet>(*owner, ++q.recording);
            work->chunkSize = desc.uploadChunkSize;
            work->Begin();
            return work;
        });
        if (!packet)
        {
            ReleaseClaim();
        }
    }
    // 图接管期间由执行器决定归还时机. 其余关闭即使失败也要解除即时占用, 无效包不能提交.
    void Commands::Close()
    {
        if (!owner->queue->OnThread())
        {
            return;
        }
        if (!packet || packet->closed)
        {
            owner->Report("Close requires open recording");
            return;
        }
        if (packet->graph)
        {
            owner->Report("graph owns recording");
            return;
        }
        if (!packet->invalid)
        {
            packet->invalid = !Prepare(*owner, "Close", [&] {
                packet->Close();
                return true;
            });
        }
        packet->closed = true;
        ReleaseClaim();
    }
    // 主动清空时连同动态区域一起撤销. 用途, 版本和早先命令的保活独立于当前候选.
    void Commands::ClearState()
    {
        Record("ClearState", [](Packet &p) {
            p.ClearExecution();
            p.viewport.reset();
            p.scissor.reset();
        });
    }
}
