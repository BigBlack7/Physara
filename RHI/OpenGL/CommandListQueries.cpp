#include "CommandList.hpp"

/// @file
/// @brief 在原即时 recording 发出 timestamp 对, 包 lease 先于点取得, 不保存重放命令.

#include <new>

#include "Queries.hpp"

namespace Physara::RHI::OpenGL
{
    // 公共 Begin 通过设备诊断通知调用方. 图内可选起点另用返回值决定是否需要配对 End.
    void OpenGLCommandList::BeginTimerQuery(TimerQuery *query)
    {
        static_cast<void>(StartTimer(query, false));
    }

    bool OpenGLCommandList::TryBeginGraphTimer(TimerQuery &query)
    {
        return StartTimer(&query, true);
    }

    // 可选观测的 CPU 登记拒绝发生在发点前. 已触及原生设备的错误保持原诊断及包失效语义.
    bool OpenGLCommandList::StartTimer(TimerQuery *query, bool optional)
    {
        auto *packet = Recording("BeginTimerQuery");
        if (packet == nullptr)
        {
            return false;
        }
        auto *native = dynamic_cast<OpenGLTimerQuery *>(query);
        if (native == nullptr || native->Owner() != m_Device.Get())
        {
            m_Device->Report("BeginTimerQuery", "InvalidArgument: null or foreign query implementation/Device");
            return false;
        }
        native->ObserveRecording();
        if ((native->m_Phase != OpenGLTimerQuery::Phase::Idle && native->m_Phase != OpenGLTimerQuery::Phase::Ready) ||
            native->m_LastRecordingId == packet->recordingId)
        {
            m_Device->Report("BeginTimerQuery", "InvalidState: unresolved interval or repeated use in this recording");
            return false;
        }
        // resources 持有强引用, timers 供 Close 和退休遍历. 若后一次登记失败, 已取得的引用仍保留到包退休.
        if (RetainResource(native, optional) == nullptr)
        {
            return false;
        }
        try
        {
            packet->timers.push_back(native);
        }
        catch (const std::bad_alloc &)
        {
            if (!optional)
            {
                m_Device->Report("BeginTimerQuery", "CPU allocation failed before timestamp");
            }
            return false;
        }
        if (!m_Device->BeginNative("BeginTimerQuery"))
        {
            packet->invalid = true;
            return false;
        }
        native->m_Packet = packet;
        // Ready 结果已解析, 下一次合法 recording 的 Begin 明确消费前值, 旧包仍保留自己的 lease.
        native->m_LastRecordingId = packet->recordingId;
        native->m_SubmissionId = 0;
        native->m_Phase = OpenGLTimerQuery::Phase::Begun;
        native->m_Seconds = 0;
        // 标记可能发出, 失败也不能撤销驱动已消费的点或提前释放其名字.
        packet->issuedWork = true;
        glQueryCounter(native->m_Deletion[0]->name, GL_TIMESTAMP);
        if (!m_Device->CheckNative("BeginTimerQuery.Timestamp", native->m_Deletion[0]->name))
        {
            native->m_Phase = OpenGLTimerQuery::Phase::Failed;
            packet->invalid = true;
            return false;
        }
        return true;
    }

    // End 复用同一包中 Begin 取得的 lease. 原生成功只补齐结束点, Execute 接受本包后才可查询这次区间.
    void OpenGLCommandList::EndTimerQuery(TimerQuery *query)
    {
        auto *packet = Recording("EndTimerQuery");
        if (packet == nullptr)
        {
            return;
        }
        auto *native = dynamic_cast<OpenGLTimerQuery *>(query);
        if (native == nullptr || native->Owner() != m_Device.Get())
        {
            m_Device->Report("EndTimerQuery", "InvalidArgument: null or foreign query implementation/Device");
            return;
        }
        if (native->m_Phase != OpenGLTimerQuery::Phase::Begun || native->m_Packet != packet ||
            native->m_LastRecordingId != packet->recordingId)
        {
            m_Device->Report("EndTimerQuery", "InvalidState: matching Begin in this recording required");
            return;
        }
        if (!m_Device->BeginNative("EndTimerQuery"))
        {
            packet->invalid = true;
            return;
        }
        packet->issuedWork = true;
        glQueryCounter(native->m_Deletion[1]->name, GL_TIMESTAMP);
        if (!m_Device->CheckNative("EndTimerQuery.Timestamp", native->m_Deletion[1]->name))
        {
            native->m_Phase = OpenGLTimerQuery::Phase::Failed;
            packet->invalid = true;
            return;
        }
        native->m_Phase = OpenGLTimerQuery::Phase::Ended;
    }
} // namespace Physara::RHI::OpenGL
