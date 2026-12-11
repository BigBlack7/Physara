#include "FrameStatistics.hpp"

/// @file
/// @brief 汇集宿主等待, View 准备和图提交事实. 按面板需求复制日志, 编译明细及有限历史.
/// 异步整图区间按原提交票据回填, 面板隐藏也继续轮询. 包的退休由 RHI 管理.

#include <algorithm>
#include <cassert>
#include <cmath>
#include <new>
#include <utility>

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
            ++m_Stats.wholeTimers.capacity;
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

    void FrameStatistics::BeginIteration(std::uint64_t sequence, Editor::HostWaitKind acquisition) noexcept
    {
        auto &host = m_Stats.host;
        host.sequence = sequence;
        host.acquisition = acquisition;
        host.slotBusyRounds += acquisition == Editor::HostWaitKind::SlotBusy;
    }

    void FrameStatistics::FinishWait(Editor::HostWaitKind kind, double seconds) noexcept
    {
        auto &host = m_Stats.host;
        host.latestWait[static_cast<std::size_t>(kind)] = {host.sequence, seconds};
        if (auto *stream = ScreenTimers())
        {
            stream->HostWait(host.sequence, kind, seconds);
        }
    }

    void FrameStatistics::PublishPresent(Platform::PresentationResult result) noexcept
    {
        if (result.attempted)
        {
            m_Stats.latestPresent = result;
        }
    }

    void FrameStatistics::PublishLight(const Renderer::PreparedView &view,
                                       std::optional<Scene::EntityHandle> selected) noexcept
    {
        const auto demand = m_Stats.diagnostics.demand.light;
        if (!demand || demand != selected)
        {
            m_Stats.light.reset();
            return;
        }
        Editor::LightInspection sample{.light = *demand, .scene = view.scene.scene, .view = view.view,
            .contentRevision = view.scene.contentRevision, .documentRevision = view.documentRevision,
            .shadowRevision = view.shadowStatistics.requestRevision, .sequence = m_Stats.host.sequence,
            .preview = view.preview, .cameraRevision = view.cameraRevision};
        // 仅在可见集已建立时解释灯索引. 未入可见集与未取得相机是两种不同的结果.
        if (view.camera)
        {
            sample.camera = view.camera->entity;
            sample.sceneCameraRevision = view.camera->sceneCameraRevision;
            sample.renderExtent = view.layouts.render.outputExtent;
            sample.outputExtent = view.layouts.display.outputExtent;
            sample.visible = std::ranges::any_of(view.lights, [&](std::uint32_t index)
            {
                return view.scene.lights[index].entity == *demand;
            });
            sample.shadowReason = view.shadowStatistics.reason;
            if (view.shadows && *sample.visible)
            {
                const auto link = std::ranges::find(view.shadows->lights, *demand, &Renderer::ShadowLightLink::light);
                if (link != view.shadows->lights.end())
                {
                    sample.shadowReason = link->reason;
                }
            }
        }
        m_Stats.light = sample;
    }

    void FrameStatistics::AcceptLight(const Editor::SceneFrameIdentity &source,
                                      const Renderer::CameraSnapshot &camera,
                                      const Renderer::PreparedShadowHistory &history) noexcept
    {
        // 只有实际接受的主路可推进灯光历史. 两张画布及会话模式都可能独立于文档代变化.
        if (const auto &light = m_Stats.light; light && source.scene == light->scene && source.view == light->view &&
            source.contentRevision == light->contentRevision && source.viewRevision == light->documentRevision &&
            source.preview == light->preview && camera.entity == light->camera &&
            camera.sceneCameraRevision == light->sceneCameraRevision &&
            source.render.outputExtent == light->renderExtent && source.displayLayout.outputExtent == light->outputExtent)
        {
            auto accepted = *light;
            accepted.ticket = source.submission;
            // CPU 规划准入不保证实际受光绘制使用影图. 绑定与否取自该次提交的查询层.
            accepted.sampledShadow = history.sampling && std::ranges::any_of(history.sampling->layers,
                [&](const auto &layer) { return layer.light == light->light; });
            m_Stats.acceptedLight = accepted;
        }
    }

    void FrameStatistics::BeginGraphFrame() noexcept
    {
        // 新取得结束上一组候选的归因. 已编译摘要和按需复制的明细仍可分别等待下一次替换.
        m_GraphAttempt = {.sequence = m_Stats.host.sequence};
        m_Stats.graphRejection.reset();
        m_Stats.previewComparison.reset();
        m_Stats.graphPressure.reset();
    }

    void FrameStatistics::BeginGraphAttempt() noexcept
    {
        ++m_GraphAttempt.attempt;
        m_GraphAttempt.generation = 0;
    }

    void FrameStatistics::RejectGraph(Editor::GraphAdmissionStage stage, Editor::GraphAdmissionStatus status,
                                     std::string_view reason) noexcept
    {
        m_Stats.graphRejection = Editor::GraphAdmissionRejection{m_GraphAttempt, stage, status, Core::BoundedText(reason)};
    }

    const Editor::GraphAdmissionRejection *FrameStatistics::CurrentGraphRejection() const noexcept
    {
        const auto &rejection = m_Stats.graphRejection;
        return rejection && rejection->source == m_GraphAttempt ? &*rejection : nullptr;
    }

    void FrameStatistics::ComparePreview(const Editor::GraphAdmissionRejection &original,
                                         bool admitted, std::uint64_t submission) noexcept
    {
        // 对照可能在生成新拒绝记录前就退出. 只采纳本次尝试的拒因, 避免把原图的拒绝再抄给对照图.
        const auto *rejection = CurrentGraphRejection();
        m_Stats.previewComparison = Editor::GraphPreviewComparison{original, m_GraphAttempt,
            !admitted && rejection ? std::optional{*rejection} : std::nullopt,
            submission, admitted};
    }

    void FrameStatistics::Publish(Editor::SceneFrameStatistics frame) noexcept
    {
        const auto &previous = m_Stats.latestScene;
        if (m_Stats.diagnostics.demand.statistics)
        {
            auto &history = m_Stats.history;
            const auto &cpu = frame.cpu;
            const auto &source = frame.source;
            // 先用接受票据占一个位置. GPU 值由 Poll 独立补入, 跳采和失败都保留空值.
            auto &point = history.points[history.next];
            point = {.ticket = source.submission,
                .cpuSeconds = cpu.ui + cpu.scenePreparation + cpu.graphDeclare + cpu.graphCompile + cpu.graphExecute,
                .resumes = m_HistoryPaused || !previous || previous->source.scene != source.scene ||
                           previous->source.view != source.view};
            history.next = (history.next + 1) % history.points.size();
            if (history.size == history.points.size())
            {
                ++history.evicted;
            }
            else
            {
                ++history.size;
            }
            m_HistoryPaused = false;
        }
        m_Stats.latestScene = frame;
        if (auto *stream = ScreenTimers())
        {
            stream->SceneFrame(frame, m_Stats.host.sequence, m_Stats.diagnostics);
        }
    }

    void FrameStatistics::UpdateDiagnostics(Editor::DiagnosticsDemand demand, const Core::Diagnostics &log) noexcept
    {
        auto &presentation = m_Stats.diagnostics;
        presentation.demand = demand;
        presentation.snapshotSeconds = 0.0;
        m_HistoryPaused |= !demand.statistics;
        const auto start = std::chrono::steady_clock::now();
        if (demand.log && start >= m_NextLog)
        {
            m_NextLog = start + Editor::DiagnosticRefreshInterval;
            ++presentation.logReads;
            // 失败也消耗这次刷新机会. 单独更新失败原因, 保留上批自持正文供面板继续读取.
            auto result = log.ReadRecent(256);
            if (auto *snapshot = std::get_if<Core::DiagnosticSnapshot>(&result))
            {
                m_Stats.log = std::move(*snapshot);
                m_Stats.logFailure.reset();
            }
            else
            {
                m_Stats.logFailure = std::get<Core::DiagnosticFailure>(result).context.description;
            }
            presentation.snapshotSeconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        }
    }

    // 只复制少量已准入命令的值与有界标签. 不复制声明中的回调、存储或原生引用.
    void FrameStatistics::CaptureGraphDetails(const Renderer::RenderGraph &graph,
                                               const Renderer::CompiledGraphPlan &plan) noexcept
    {
        const auto start = std::chrono::steady_clock::now();
        auto &presentation = m_Stats.diagnostics;
        if (!presentation.demand.graph || start < m_NextGraph)
        {
            return;
        }
        m_NextGraph = start + Editor::DiagnosticRefreshInterval;
        ++presentation.graphCaptures;
        try
        {
            using Editor::GraphDetails;
            GraphDetails details{.generation = plan.graphGeneration, .safeUi = m_Stats.latestGraph->safeUi};
            const auto label = [](std::string_view source, auto &destination)
            {
                std::copy_n(source.begin(), std::min(source.size(), destination.size() - 1), destination.begin());
            };
            const auto addPass = [&](std::size_t index, std::optional<std::size_t> order)
            {
                GraphDetails::Pass pass{.declaration = index, .order = order};
                label(graph.Passes()[index].name, pass.label);
                details.passes.push_back(pass);
            };
            // 优先按执行顺序复制存活 Pass 及其用途. 剩余名额按声明顺序补入被裁剪的 Pass.
            const auto passCount = std::min(plan.passes.size(), GraphDetails::PassLimit);
            for (std::size_t position = 0; position < passCount; ++position)
            {
                const auto &pass = plan.passes[position];
                addPass(pass.id.index, position);
                const auto count = std::min(pass.uses.size(), GraphDetails::UseLimit - details.uses.size());
                for (std::size_t i = 0; i < count; ++i)
                {
                    details.uses.push_back({pass.id.index, pass.uses[i].declaration});
                }
                details.truncated |= count != pass.uses.size();
            }
            for (std::size_t index = 0; index < graph.Passes().size() &&
                 details.passes.size() < GraphDetails::PassLimit; ++index)
            {
                if (!std::ranges::any_of(plan.passes, [index](const auto &pass) { return pass.id.index == index; }))
                {
                    addPass(index, std::nullopt);
                }
            }
            const auto copyResources = [&](const auto &resources, const auto &declarations, bool texture)
            {
                const auto count = std::min(resources.size(), GraphDetails::ResourceLimit - details.resources.size());
                for (std::size_t i = 0; i < count; ++i)
                {
                    const auto &source = resources[i];
                    const auto index = source.resource.Identity().index;
                    GraphDetails::Resource entry{.index = index, .firstUse = source.firstUse,
                        .lastUse = source.lastUse, .slot = source.transientSlot, .texture = texture};
                    label(declarations[index].desc.debugName, entry.label);
                    details.resources.push_back(entry);
                }
                details.truncated |= count != resources.size();
            };
            copyResources(plan.textures, graph.Textures(), true);
            copyResources(plan.buffers, graph.Buffers(), false);
            details.truncated |= details.passes.size() != graph.Passes().size();
            // 各表都复制成功后才替换旧图. 失败时原明细仍由自己的图代接收回执.
            m_Stats.graphDetails = std::move(details);
            m_Stats.graphDetailsUnavailable = false;
        }
        catch (const std::bad_alloc &)
        {
            m_Stats.graphDetailsUnavailable = true;
        }
        presentation.snapshotSeconds += std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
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
            using State = Editor::GpuIntervalState;
            m_Stats.wholeTimers.skipped += source && timer.state == State::Skipped;
            if (source && timer.reportWhole)
            {
                const char *reason = timer.state == State::Skipped ? "skipped" :
                    timer.state == State::Unavailable ? "unavailable" : "failed";
                m_ScreenTiming->Whole(source->submission, reason);
            }
            return;
        }
        auto &interval = m_Intervals[timer.index];
        assert(timer.query == interval.query.Get() && !interval.awaiting);
        interval.awaiting = true;
        ++m_Stats.wholeTimers.inFlight;
        // 是否写采集流取自录制起点. 之后关闭面板开关仍须结算已借出的整图区间.
        interval.reportWhole = timer.reportWhole;
        interval.source = source ? std::optional(*source) : std::nullopt;
    }

    void FrameStatistics::FailTimer(TimerReservation timer) noexcept
    {
        auto &interval = m_Intervals[timer.index];
        assert(timer.query == interval.query.Get());
        interval = {};
        --m_Stats.wholeTimers.capacity;
        ++m_Stats.wholeTimers.failed;
        m_QueryFailed = true;
    }

    // 先观察可用性, 再读取已解析的结果. 无来源区间也要等两个时间戳可读才可复用句柄.
    void FrameStatistics::Poll(Platform::DeviceHost &host)
    {
        using State = Editor::GpuIntervalState;
        auto &device = *host.GetDevice();
        // 两组回执只覆盖本次轮询. 每个查询槽最多贡献一个终态, 顺序由槽决定.
        m_Stats.resolvedGpu = {};
        std::size_t resolved = 0;
        m_FailedGpuCount = 0;
        if (m_ScreenTiming)
        {
            m_ScreenTiming->Poll(host);
            m_Stats.passTimers = m_ScreenTiming->Statistics();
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
                if (valid)
                {
                    const Editor::SceneGpuInterval reading{source, seconds};
                    // 数组按查询槽遍历顺序交付, 不保证票据递增. 最新单值在下方另取最大有效票据.
                    m_Stats.resolvedGpu[resolved++] = reading;
                    // 查询池最多轮转三项. 面板关闭期间也可结算已保留的点, 只在接受可见提交时追加.
                    auto &history = m_Stats.history;
                    for (std::size_t n = 0; n < history.size; ++n)
                    {
                        auto &point = history.points[(history.next + history.points.size() - 1 - n) % history.points.size()];
                        if (point.ticket <= source.submission)
                        {
                            if (point.ticket == source.submission)
                            {
                                point.gpuSeconds = seconds;
                            }
                            break;
                        }
                    }
                    if (!m_Stats.latestGpu || m_Stats.latestGpu->source.submission < source.submission)
                    {
                        m_Stats.latestGpu = reading;
                    }
                }
                else
                {
                    // 先复制原票据再撤下失败的句柄. 迟到的失败也可能属于早于 latestScene 的样本.
                    m_FailedGpu[m_FailedGpuCount++] = source;
                }
            }
            interval.awaiting = false;
            interval.source.reset();
            --m_Stats.wholeTimers.inFlight;
            if (!valid)
            {
                interval.query.Reset();
                --m_Stats.wholeTimers.capacity;
                ++m_Stats.wholeTimers.failed;
                m_QueryFailed = true;
            }
        }
    }
}
