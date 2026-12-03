#include "FrameStatistics.hpp"

/// @file
/// @brief 按值保存本次 View 的准备事实. 异步查询读到的秒数另按原提交票据发布, 包的退休由 RHI 管理.

#include <cassert>
#include <cmath>

namespace Physara::Runtime
{
    void FrameStatistics::PublishFroxels(std::size_t index, const Renderer::PreparedView *view,
                                         std::optional<Core::BoundedText> deliveryFailure) noexcept
    {
        auto &entry = m_Stats.froxels[index];
        entry = view && view->froxelStatistics ? std::optional{Editor::ViewFroxelStatistics{
            view->view, view->requestRevision, view->cameraRevision, view->documentRevision,
            view->reason, view->froxelStatus, *view->froxelStatistics, deliveryFailure}} : std::nullopt;
    }

    FrameStatistics::FrameStatistics(Platform::DeviceHost &host, std::FILE *screenOutput) : m_Host(host)
    {
        auto &device = *host.GetDevice();
        for (auto &interval : m_Intervals)
        {
            interval.query = device.CreateTimerQuery();
            if (!interval.query)
            {
                // 设备可能不支持 timestamps. 保留已取得的项并使用实际容量, 无有效句柄时仍可绘制.
                break;
            }
        }
        // 每个整图和分项查询都消耗设备上的两个原生名字. 先满足原有整图池, 再以剩余配额启动分项.
        if (screenOutput)
        {
            m_ScreenTiming = std::make_unique<ScreenTiming>(device, *screenOutput);
            m_Stats.screenTiming = true;
        }
    }

    FrameStatistics::~FrameStatistics()
    {
        if (!m_ScreenTiming)
        {
            return;
        }
        // 宿主可用且没有已记录的 RHI 首错时, 最后一次轮询可取回已经就绪的结果.
        // 以下只给仍在等待表中的整图写终态. 各 Pass 的剩余记录由 ScreenTiming 析构时结算.
        if (m_Host.IsReady() && !m_Host.HasFatalGraphicsError() && !m_Host.FirstGraphicsError())
        {
            Poll(m_Host);
        }
        for (const auto &interval : m_Intervals)
        {
            if (interval.awaiting && interval.reportWhole && interval.source)
            {
                m_ScreenTiming->Whole(interval.source->submission, "closed");
            }
        }
    }

    void FrameStatistics::SetScreenTiming(RHI::Device &device, bool enabled)
    {
        if (enabled && !m_ScreenTiming)
        {
            m_ScreenTiming = std::make_unique<ScreenTiming>(device, *stdout);
        }
        m_Stats.screenTiming = enabled;
    }

    FrameStatistics::TimerReservation FrameStatistics::ReserveTimer() const noexcept
    {
        using State = Editor::GpuIntervalState;
        auto unavailable = m_QueryFailed ? State::Failed : State::Unavailable;
        for (std::size_t i = 0; i < m_Intervals.size(); ++i)
        {
            const auto &interval = m_Intervals[i];
            if (interval.query)
            {
                if (!interval.awaiting)
                {
                    return {interval.query.Get(), i, State::Pending, m_Stats.screenTiming};
                }
                unavailable = State::Skipped;
            }
        }
        return {.state = unavailable, .reportWhole = m_Stats.screenTiming};
    }

    void FrameStatistics::FinishTimer(TimerReservation timer, const Editor::SceneFrameIdentity *source) noexcept
    {
        if (!timer.query)
        {
            if (source && timer.reportWhole)
            {
                using State = Editor::GpuIntervalState;
                const char *reason = timer.state == State::Skipped ? "skipped" :
                    timer.state == State::Unavailable ? "unavailable" : "failed";
                m_ScreenTiming->Whole(source->submission, reason);
            }
            return;
        }
        auto &interval = m_Intervals[timer.index];
        assert(timer.query == interval.query.Get() && !interval.awaiting);
        interval.awaiting = true;
        // 是否写采集流取自录制起点. 之后关闭面板开关仍须结算已借出的整图区间.
        interval.reportWhole = timer.reportWhole;
        interval.source = source ? std::optional(*source) : std::nullopt;
    }

    void FrameStatistics::FailTimer(TimerReservation timer) noexcept
    {
        auto &interval = m_Intervals[timer.index];
        assert(timer.query == interval.query.Get());
        interval = {};
        m_QueryFailed = true;
    }

    // 先观察可用性, 再读取已解析的结果. 无来源区间也要等两个时间戳可读才可复用句柄.
    void FrameStatistics::Poll(Platform::DeviceHost &host)
    {
        using State = Editor::GpuIntervalState;
        auto &device = *host.GetDevice();
        if (m_ScreenTiming)
        {
            m_ScreenTiming->Poll(host);
        }
        for (auto &interval : m_Intervals)
        {
            if (!interval.awaiting)
            {
                continue;
            }
            const auto scope = host.CaptureRhiErrors();
            const auto ready = device.PollTimerQuery(interval.query.Get());
            if (!ready && scope.IsClear())
            {
                continue;
            }
            // 零秒也可能是合法测量. 两次查询的诊断和 ready 共同决定本次读数能否发布.
            const auto seconds = ready ? static_cast<double>(device.GetTimerQueryTime(interval.query.Get())) : 0.0;
            const bool valid = ready && scope.IsClear() && std::isfinite(seconds) && seconds >= 0;
            if (interval.source)
            {
                const auto &source = *interval.source;
                if (interval.reportWhole)
                {
                    m_ScreenTiming->Whole(source.submission, valid ? "ready" : "failed",
                                          valid ? std::optional(seconds) : std::nullopt);
                }
                if (m_Stats.latestScene && m_Stats.latestScene->source.submission == source.submission)
                {
                    m_Stats.latestScene->gpu = valid ? State::Ready : State::Failed;
                }
                if (valid && (!m_Stats.latestGpu || m_Stats.latestGpu->source.submission < source.submission))
                {
                    // 同次轮询可能收回多个池项. 显示顺序按原提交票据, 与遍历池项的顺序无关.
                    m_Stats.latestGpu = Editor::SceneGpuInterval{source, seconds};
                }
            }
            interval.awaiting = false;
            interval.source.reset();
            if (!valid)
            {
                interval.query.Reset();
                m_QueryFailed = true;
            }
        }
    }
}
