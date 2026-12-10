#include "Submission.hpp"

/// @file
/// @brief 即时工作的提交接受, 真实完成与退出收拢, CPU lease/chunk 到完成或受控退出才撤销.

#include <algorithm>
#include <chrono>
#include <exception>
#include <limits>

#include "CommandList.hpp"
#include "Queries.hpp"

namespace Physara::RHI::OpenGL
{
    // 物理包先建立可失败的 CPU 容器和 tracker, 后续取得 recording claim 才向列表发布.
    UploadWorkPacket::UploadWorkPacket(MessageCallback *callback, std::uint64_t identity, std::size_t minimum)
        : tracker(callback), recordingId(identity), minimumChunk(minimum), resources(0), timers(0), chunks(0)
    {
    }

    // 无有效 sync 或等待明确失败也会丢失完成证明. 此时没有可登记的 GL 错误码, 保留原有健康事实.
    void OpenGLDevice::FailCompletion(const char *operation, const char *reason, std::source_location location) noexcept
    {
        m_WorkFailed = true;
        m_Phase = Phase::Faulted;
        Report(operation, reason, nullptr, GL_NO_ERROR, location, MessageSeverity::Fatal);
    }

    bool OpenGLDevice::CheckCompletionFence(GLsync sync, const char *operation) noexcept
    {
        if (!CheckNative(operation))
        {
            return false;
        }
        const bool valid = sync != nullptr && glIsSync(sync) == GL_TRUE;
        if (!CheckNative(operation))
        {
            return false;
        }
        if (!valid)
        {
            FailCompletion(operation, "NativeFailure: no valid completion fence");
        }
        return valid;
    }

    // 全批预检后建 fence 并 flush, 两者成功才发布票据和 tracker metadata, 已发 GL 工作不会再次重放.
    uint64_t OpenGLDevice::ExecuteCommandLists(CommandList *const *lists, size_t count, CommandQueue queue)
    {
        if (count == 0)
        {
            return 0;
        }
        if (!RequireContext("ExecuteCommandLists"))
        {
            return 0;
        }
        if (queue != CommandQueue::Graphics || lists == nullptr || count > UploadPacketLimit ||
            m_ActiveRecording.load() != 0 || m_LastSubmissionId == std::numeric_limits<std::uint64_t>::max() ||
            m_Submissions->count == UploadPacketLimit)
        {
            Report("ExecuteCommandLists", "InvalidArgument: batch, queue, active recording or submission capacity");
            return 0;
        }
        std::array<OpenGLCommandList *, UploadPacketLimit> nativeLists{};
        // 全批只读预检完成前不消耗任何原生包. 列表的实际发出顺序已经确定, 数组顺序不能重排 GPU 写入.
        for (std::size_t index = 0; index < count; ++index)
        {
            auto *list = dynamic_cast<OpenGLCommandList *>(lists[index]);
            if (list == nullptr || list->m_Device.Get() != this || list->m_Packet == nullptr ||
                list->m_Packet->phase != PacketPhase::Closed || list->m_Packet->invalid ||
                list->m_Packet->tracker.HasErrors())
            {
                Report("ExecuteCommandLists", "InvalidState: batch contains foreign, invalid or consumed list");
                return 0;
            }
            for (std::size_t previous = 0; previous < index; ++previous)
            {
                if (nativeLists[previous] == list)
                {
                    Report("ExecuteCommandLists", "InvalidArgument: duplicate list");
                    return 0;
                }
            }
            nativeLists[index] = list;
        }
        if (!BeginNative("ExecuteCommandLists"))
        {
            return 0;
        }
        auto &record = m_Submissions->records[(m_Submissions->head + m_Submissions->count) % UploadPacketLimit];
        record = {};
        record.count = count;
        for (std::size_t index = 0; index < count; ++index)
        {
            record.packets[index] = nativeLists[index]->m_Packet;
        }
        record.accessEpoch = m_AccessEpoch;
        record.sync = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
        // 即使 flush 失败也保存真实 sync 供退出处理, 不把它发布为正常 Pending 票据.
        ++m_Submissions->count;
        if (!CheckCompletionFence(record.sync, "ExecuteCommandLists.Fence"))
        {
            return 0;
        }
        glFlush();
        if (!CheckNative("ExecuteCommandLists.Flush"))
        {
            m_WorkFailed = true;
            return 0;
        }
        // fence 与 flush 都成功才分配公开身份并发布 tracker metadata. 原生失败记录仍留在 FIFO 供受控退出,
        // 此时逻辑列表继续拥有自己的包, 不能靠返回 0 把已经发出的前缀当成未执行工作释放.
        record.submissionId = ++m_LastSubmissionId;
        for (std::size_t index = 0; index < count; ++index)
        {
            auto *packet = record.packets[index];
            packet->phase = PacketPhase::Submitted;
            packet->submissionId = record.submissionId;
            // 同一批次的观察共用接受票据. 这里仍须保留包和所有 GPU 依赖.
            for (auto &observation : packet->observations)
            {
                observation.use->ticket = record.submissionId;
            }
            // 旧包也可能保留同一 Timer 的强引用. 只有当前使用属于被接受的包时才给这个区间提交身份.
            for (auto *query : packet->timers)
            {
                if (query->m_Packet == packet)
                {
                    query->m_SubmissionId = record.submissionId;
                }
            }
            packet->tracker.CommandListSubmitted();
            nativeLists[index]->m_Packet = nullptr;
        }
        return record.submissionId;
    }

    void OpenGLDevice::RetirePacket(UploadWorkPacket &packet, bool nativeAvailable) noexcept
    {
        // 仅无实发工作的未提交包可以撤回本次观察. 失效退出不能制造完成.
        if (packet.submissionId == 0 && !packet.issuedWork)
        {
            for (auto &observation : packet.observations)
            {
                observation.use->unused = true;
            }
        }
        // 只由完成收集或最终退出调用. 先收拢查询并断开包借用, 再释放 tracker/chunk, lease 和包.
        ReconcileQueries(packet, true);
        // 正常接受的包和孤包都能走到退休. 前者还须保留本次复制的发布资格才能使 Read 可映射.
        // ready 与 access 借自 resources 中的对象, 先完成交接再释放强引用.
        const bool publish = nativeAvailable && m_Phase == Phase::Active && packet.submissionId != 0;
        for (const auto &lease : packet.staging)
        {
            if (lease.issued)
            {
                if (lease.readReady)
                {
                    *lease.readReady = publish && lease.publish;
                }
                lease.access->packet = nullptr;
            }
        }
        packet.tracker.Reset();
        // 版本记录借用 Buffer wrapper. 必须先归还版本再释放 resources 中的强引用.
        for (const auto &lease : packet.volatileLeases)
        {
            lease.buffer->m_Versions[lease.version] = 0;
        }
        for (auto &chunk : packet.chunks)
        {
            if (nativeAvailable && m_NativeUsable && m_Phase == Phase::Active && chunk->mapping != nullptr)
            {
                const auto available = std::ranges::find_if(m_AvailableUploads, [](const auto &item) { return !item; });
                if (available != m_AvailableUploads.end())
                {
                    m_AvailableUploadCapacity += chunk->capacity;
                    *available = std::move(chunk);
                    continue;
                }
            }
            nativeAvailable = DeleteUploadChunk(*chunk, nativeAvailable);
        }
        // 先解除 lease 计数再 Release wrapper; 后者只入原生删除 FIFO.
        packet.resources.clear();
        for (auto &slot : m_Packets)
        {
            if (slot.get() == &packet)
            {
                slot.reset();
                return;
            }
        }
        std::terminate();
    }

    bool OpenGLDevice::SealOrphans()
    {
        // acquire 接收 worker 的最后交接. 无已发工作可直接退休, 已发前缀先建内部 fence, 不发布提交 metadata.
        std::array<UploadWorkPacket *, UploadPacketLimit> issued{};
        std::size_t count = 0;
        for (auto &slot : m_Packets)
        {
            if (!slot || !slot->orphaned.load(std::memory_order_acquire) || slot->phase == PacketPhase::Submitted)
            {
                continue;
            }
            if (!slot->issuedWork)
            {
                RetirePacket(*slot, true);
                if (m_WorkFailed || !m_NativeUsable)
                {
                    return false;
                }
            }
            else
            {
                // 放弃不提供有效计时结果, 但时间点与 Draw 前缀一起等内部 fence, 不能就地解除 lease.
                ReconcileQueries(*slot, false);
                issued[count++] = slot.get();
            }
        }
        if (count == 0)
        {
            return true;
        }
        if (m_Submissions->count == UploadPacketLimit)
        {
            return false;
        }
        auto &record = m_Submissions->records[(m_Submissions->head + m_Submissions->count) % UploadPacketLimit];
        record = {};
        record.packets = issued;
        record.count = count;
        record.accessEpoch = m_AccessEpoch;
        record.sync = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
        ++m_Submissions->count;
        for (std::size_t index = 0; index < count; ++index)
        {
            issued[index]->phase = PacketPhase::Submitted;
        }
        if (!CheckCompletionFence(record.sync, "RetireOrphan.Fence"))
        {
            return false;
        }
        glFlush();
        if (!CheckNative("RetireOrphan.Flush"))
        {
            m_WorkFailed = true;
            return false;
        }
        return true;
    }

    // 多次短等共用调用方的截止时间. 超时仍可稍后观察, 原生错误或 WAIT_FAILED 则停止正常退休.
    bool OpenGLDevice::WaitSync(GLsync sync, std::chrono::steady_clock::time_point deadline)
    {
        for (;;)
        {
            const auto remaining =
                std::chrono::duration_cast<std::chrono::nanoseconds>(deadline - std::chrono::steady_clock::now())
                    .count();
            if (remaining <= 0)
            {
                return false;
            }
            const auto timeout = std::min<GLuint64>(GLuint64(remaining), 1'000'000);
            const auto status = glClientWaitSync(sync, 0, timeout);
            if (!CheckNative("WaitForCompletion"))
            {
                return false;
            }
            if (status == GL_WAIT_FAILED)
            {
                FailCompletion("WaitForCompletion", "NativeFailure: completion wait failed");
                return false;
            }
            if (status == GL_ALREADY_SIGNALED || status == GL_CONDITION_SATISFIED)
            {
                return true;
            }
        }
    }

    bool OpenGLDevice::CollectWork(bool wait, std::uint64_t stopAt)
    {
        // false 同时表示 Pending 或失败, 由 m_WorkFailed/设备 phase 区分. 只按 FIFO 中已证明的完成退休.
        if (stopAt != 0 && m_CompletedSubmissionId >= stopAt)
        {
            // 已完成快照可重复观察, 不重复查询/删除 fence 或退休其它较晚记录.
            return true;
        }
        // Event 只等待已接受前缀, 不为之后的未提交 orphan 创建新 fence 或延长观察目标.
        if (m_WorkFailed || (stopAt == 0 && !SealOrphans()))
        {
            return false;
        }
        // 一次显式收拢共享截止点, 不因逐条 fence 完成而重新获得五秒等待预算.
        const auto deadline =
            wait ? std::chrono::steady_clock::now() + std::chrono::seconds(5) : std::chrono::steady_clock::time_point{};
        while (m_Submissions->count != 0)
        {
            auto &record = m_Submissions->records[m_Submissions->head];
            bool complete = false;
            if (wait)
            {
                complete = WaitSync(record.sync, deadline);
            }
            else
            {
                const auto status = glClientWaitSync(record.sync, 0, 0);
                if (!CheckNative("RunGarbageCollection.Poll"))
                {
                    return false;
                }
                if (status == GL_WAIT_FAILED)
                {
                    FailCompletion("RunGarbageCollection.Poll", "NativeFailure: completion poll failed");
                    return false;
                }
                complete = status == GL_ALREADY_SIGNALED || status == GL_CONDITION_SATISFIED;
            }
            if (!complete)
            {
                return false;
            }
            glDeleteSync(record.sync);
            const bool clean = CheckNative("RetireSubmission.Sync");
            // sync 删除失败不撤销已经取得的完成证明, 但禁止后续未知的 GL 清理.
            for (std::size_t index = 0; index < record.count; ++index)
            {
                auto &packet = *record.packets[index];
                if (packet.submissionId != 0)
                {
                    // 已观察到这个 fence 完成. 在撤销包内强引用前将完成事实交给继续持有观察值的 owner.
                    for (auto &observation : packet.observations)
                    {
                        observation.use->complete = true;
                    }
                }
                RetirePacket(packet, clean && m_Phase != Phase::Faulted);
            }
            m_CompletedSubmissionId = std::max(m_CompletedSubmissionId, record.submissionId);
            // 这份 fence 覆盖的访问已物理完成, 可解除后继写的顺序约束. 各消费域的可见性仍由其屏障推进.
            m_CompletedAccessEpoch = std::max(m_CompletedAccessEpoch, record.accessEpoch);
            record = {};
            m_Submissions->head = (m_Submissions->head + 1) % UploadPacketLimit;
            --m_Submissions->count;
            if (!clean || m_WorkFailed || m_Phase == Phase::Faulted)
            {
                m_WorkFailed = true;
                return false;
            }
            if (stopAt != 0 && m_CompletedSubmissionId >= stopAt)
            {
                return true;
            }
        }
        return stopAt == 0 || m_CompletedSubmissionId >= stopAt;
    }

    // 零超时收集已证明完成的包, 随后排空删除 FIFO; 失败保留未知完成的工作到显式退出.
    void OpenGLDevice::RunGarbageCollection()
    {
        if (RequireContext("RunGarbageCollection", true) && CheckNative("RunGarbageCollection"))
        {
            if (!m_WorkFailed && m_Phase != Phase::Faulted)
            {
                static_cast<void>(CollectWork(false));
            }
            Drain(true);
        }
    }

    // 临时 fence 覆盖当前命令流尾, 最多按一次五秒期限等待, 不把未提交 recording 伪装为已接受提交.
    bool OpenGLDevice::WaitForIdle()
    {
        // 临时 fence 仅证明调用时命令尾的物理完成; 不把仍由逻辑列表拥有的 recording 当作已接受提交.
        if (!BeginNative("WaitForIdle"))
        {
            return false;
        }
        const auto sync = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
        if (!CheckCompletionFence(sync, "WaitForIdle.Fence"))
        {
            return false;
        }
        glFlush();
        bool complete = CheckNative("WaitForIdle.Flush");
        if (complete)
        {
            complete = WaitSync(sync, std::chrono::steady_clock::now() + std::chrono::seconds(5));
        }
        bool clean = false;
        if (m_NativeUsable)
        {
            glDeleteSync(sync);
            clean = CheckNative("WaitForIdle.DeleteSync");
        }
        if (!clean)
        {
            m_WorkFailed = true;
        }
        if (complete)
        {
            m_CompletedAccessEpoch = m_AccessEpoch;
        }
        // 只退休已有提交/交接包, 活 recording 即使已物理完成也继续持有自己的存储.
        return complete && clean && CollectWork(false);
    }

    ShutdownPrecondition OpenGLDevice::CheckShutdown(unsigned long knownRoots) const noexcept
    {
        // 调用者先停止/join 使用者, 本检查才有稳定输入. 每个资源 wrapper 自身只持有一份 Device 引用,
        // 同一 wrapper 在多个包中的 lease 数另行精确核对, 不把内部寿命环误判成外部 owner.
        if (std::this_thread::get_id() != m_OwnerThread || knownRoots == 0)
        {
            return ShutdownPrecondition::InvalidState;
        }
        if (const_cast<OpenGLDevice *>(this)->GetRefCount() != knownRoots + m_InternallyRetainedWrappers)
        {
            return ShutdownPrecondition::ResourceInUse;
        }
        for (const auto &slot : m_Packets)
        {
            if (slot)
            {
                for (const auto &lease : slot->resources)
                {
                    if (!lease.OnlyInternalOwners())
                    {
                        return ShutdownPrecondition::ResourceInUse;
                    }
                }
            }
        }
        return ShutdownPrecondition::Ready;
    }

    DrainResult OpenGLDevice::DrainWork(ShutdownMode mode, std::uint32_t *nativeError)
    {
        // 使用者及外部 owner 由入口合同预先收拢. 正常超时保留 Draining/全部存储以便重试;
        // 无可靠完成证明时仅在退出尝试全流收拢, context 不可用则撤销 CPU 状态并交外部 owner 销毁 context.
        if (nativeError != nullptr)
        {
            *nativeError = m_FirstNativeError;
        }
        if (std::this_thread::get_id() != m_OwnerThread || mode > ShutdownMode::ContextUnavailable ||
            m_ActiveRecording.load() != 0)
        {
            return DrainResult::InvalidState;
        }
        if (m_Phase == Phase::Stopped)
        {
            return DrainResult::Ready;
        }
        for (const auto &slot : m_Packets)
        {
            if (slot && slot->phase != PacketPhase::Submitted && !slot->orphaned.load(std::memory_order_acquire))
            {
                return DrainResult::InvalidState;
            }
        }
        bool nativeAvailable = mode == ShutdownMode::Normal && m_NativeUsable;
        if (nativeAvailable && !RequireContext("DrainDeviceWork", true))
        {
            return DrainResult::InvalidState;
        }
        // 先记住进入关闭前是否已经丢失完成证明. 下方的 CollectWork 也可能在退出等待中首次失败.
        const bool faulted = m_Phase == Phase::Faulted || m_WorkFailed;
        m_Phase = Phase::Draining;
        if (nativeAvailable)
        {
            const bool healthy = CheckNative("DrainDeviceWork");
            nativeAvailable = m_NativeUsable;
            if (healthy && !faulted && !m_WorkFailed)
            {
                if (!CollectWork(true) && !m_WorkFailed && m_Phase != Phase::Faulted)
                {
                    return DrainResult::Pending;
                }
            }
            // 完成轮询/退休自身也可能确认 loss; 后续退出调用不能沿用进入 collector 前的健康快照.
            nativeAvailable = nativeAvailable && m_NativeUsable;
            if (nativeAvailable && (faulted || !healthy || m_WorkFailed || m_Phase == Phase::Faulted))
            {
                // 只在关闭且无可靠 fence 时使用一次全流收拢. 驱动调用本身无硬实时保证.
                glFinish();
                nativeAvailable = CheckNative("DrainDeviceWork.ExitFinish") && m_NativeUsable;
                if (nativeAvailable)
                {
                    // 此前的等待故障已由退出收拢处理. 进入删除阶段, 仍保留首错和失败锁存.
                    // 后续清理若再次置 Faulted, 余下原生对象由 context 销毁收回.
                    m_Phase = Phase::Draining;
                }
                // 再次失败后由 owner 销毁 context. 不重试 GL, 不推进 completed ID 或 tracker metadata.
            }
        }
        if (m_Submissions)
        {
            for (auto &record : m_Submissions->records)
            {
                if (nativeAvailable && record.sync != nullptr)
                {
                    glDeleteSync(record.sync);
                    nativeAvailable = CheckNative("DrainDeviceWork.DeleteSync");
                }
                record = {};
            }
            m_Submissions->count = 0;
        }
        for (auto &slot : m_Packets)
        {
            if (slot)
            {
                RetirePacket(*slot, nativeAvailable);
                nativeAvailable = nativeAvailable && m_NativeUsable && m_Phase != Phase::Faulted;
            }
        }
        // 活动包已收拢. 设备保留的空闲映射也须在宿主释放 context 前解除.
        for (auto &chunk : m_AvailableUploads)
        {
            if (chunk)
            {
                m_AvailableUploadCapacity -= chunk->capacity;
                nativeAvailable = DeleteUploadChunk(*chunk, nativeAvailable);
                chunk.reset();
            }
        }
        // 包依赖已退休后才释放唯一 VAO/清除 FBO, 随后排空 wrapper 的原生删除记录.
        // 设备自有 dummy sampler 没有 wrapper/反向引用, 与普通退休记录一起在正确 context 收拢.
        m_ContextState.Shutdown(*this, nativeAvailable);
        nativeAvailable = nativeAvailable && m_NativeUsable && m_Phase != Phase::Faulted;
        ReleaseAllocation(std::move(m_DummySampler), true);
        Drain(nativeAvailable);
        // 原生删除失败或 context 不可用时, 剩余名字交确切 context 的最终销毁, 不恢复 Active 预算.
        m_TimerNames = 0;
        m_VolatileCapacity = 0;
        m_StagingCapacity = m_StagingObjects = 0;
        m_Phase = Phase::Stopped;
        if (nativeError != nullptr)
        {
            *nativeError = m_FirstNativeError;
        }
        return DrainResult::Ready;
    }

    bool OpenGLDevice::Shutdown(ShutdownMode mode, std::uint32_t *nativeError)
    {
        if (nativeError != nullptr)
        {
            *nativeError = 0;
        }
        if (CheckShutdown(1) != ShutdownPrecondition::Ready)
        {
            Report("ShutdownDevice", "ResourceInUse or InvalidState: release external owners first");
            return false;
        }
        if (m_Phase == Phase::Stopped)
        {
            return true;
        }
        return DrainWork(mode, nativeError) == DrainResult::Ready && m_FirstNativeError == GL_NO_ERROR && !m_WorkFailed;
    }

    ShutdownPrecondition CheckShutdownPreconditions(RHI::Device *device, unsigned long knownRoots) noexcept
    {
        auto *native = dynamic_cast<OpenGLDevice *>(device);
        return native != nullptr ? native->CheckShutdown(knownRoots) : ShutdownPrecondition::InvalidState;
    }

    DrainResult DrainDeviceWork(RHI::Device *device, ShutdownMode mode, std::uint32_t *nativeError)
    {
        if (nativeError != nullptr)
        {
            *nativeError = 0;
        }
        auto *native = dynamic_cast<OpenGLDevice *>(device);
        return native != nullptr ? native->DrainWork(mode, nativeError) : DrainResult::InvalidState;
    }
}
