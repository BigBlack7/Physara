#include "FrameStatistics.hpp"

/// @file
/// @brief 汇集宿主等待, View 准备和图提交事实. 按面板需求复制日志, 编译明细及有限历史.
/// 异步整图区间按原提交票据回填, 面板隐藏也继续轮询. 包的退休由 RHI 管理.

#include <algorithm>
#include <cassert>
#include <cmath>
#include <new>
#include <utility>

#include <Renderer/RenderGraph/GraphInspection.hpp>

namespace Physara::Runtime
{
    void FrameStatistics::PublishFroxels(std::size_t index, const Renderer::PreparedView *view,
                                         std::optional<Core::BoundedText> deliveryFailure) noexcept
    {
        auto &entry = m_Stats.froxels[index];
        entry = view && view->froxelStatistics ? std::optional{Editor::ViewFroxelStatistics{
            view->view, view->requestRevision, view->cameraRevision, view->documentRevision,
            view->reason, view->froxelStatus, *view->froxelStatistics, deliveryFailure, m_Stats.host.sequence}} : std::nullopt;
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
        // 无槽轮次仍可能收到编译回执. 清空临时主体, 不改变最近图的公开摘要.
        m_GraphAttempt = {.sequence = sequence};
        m_Subject = {};
        m_ShaderUseTicket = 0;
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
        // 提交后未调用交换也可能留下票据. 只有实际调用才更新等待样本, 只有成功交换才替换窗口图.
        if (!result.swapped && result.ticket)
        {
            auto &issue = m_Stats.presentIssue;
            if (!issue || !issue->Current() || issue->subject != m_Subject)
            {
                issue = Editor::DiagnosticIssue{.origin = m_GraphAttempt, .subject = m_Subject,
                    .reason = Core::BoundedText(result.attempted ? "Window exchange failed" :
                                                                   "Submitted but exchange skipped"),
                    .id = ++m_LastIssue, .ticket = result.ticket, .nativeResult = result.nativeResult};
            }
        }
        if (result.attempted)
        {
            m_Stats.latestPresent = result;
        }
        if (result.swapped && result.ticket && m_Stats.latestGraph &&
            m_Stats.latestGraph->submission == result.ticket)
        {
            m_Stats.latestGraph->swapped = true;
            m_Stats.lastWindowGraph = m_Stats.latestGraph;
            if (m_Capture && m_Capture->ticket == result.ticket)
            {
                m_Capture->swapped = true;
            }
        }
    }

    // 只从主路本轮准备取值. 先清掉上一轮的行, 防止无布局或明细已隐藏时沿用旧可见集.
    void FrameStatistics::PublishLight(const Renderer::PreparedView &view,
                                       std::optional<Scene::EntityHandle> selected) noexcept
    {
        const auto &demand = m_Stats.diagnostics.demand;
        m_Stats.light.reset();
        const bool inspector = demand.light && demand.light == selected;
        if (!view.camera || (!inspector && demand.rowCount == 0 && !demand.shadowBudget))
        {
            return;
        }
        auto &sample = m_Stats.light.emplace();
        sample.view = view.view;
        sample.plan = view.shadowStatistics;
        // 汇总上限已合并设备, 引擎和字节约束. 还需同轮原始能力才能解释某组在哪项受限.
        sample.limits = view.shadowSource.policy.limits;
        sample.documentRevision = view.documentRevision;
        sample.layoutRevision = view.requestRevision;
        sample.sequence = m_Stats.host.sequence;
        sample.preview = view.preview;
        sample.cameraRevision = view.cameraRevision;
        sample.camera = view.camera->entity;
        sample.sceneCameraRevision = view.camera->sceneCameraRevision;
        sample.renderExtent = view.layouts.render.outputExtent;
        sample.outputExtent = view.layouts.display.outputExtent;

        // Inspector 最多额外贡献一行. 两页按完整句柄合并, 选择已变时仍可保留 Render 单独请求的行.
        const auto append = [&](Scene::EntityHandle light)
        {
            using Row = Editor::LightInspection::Row;
            const auto rows = std::span(sample.rows).first(sample.count);
            if (light.scene == view.scene.scene && std::ranges::find(rows, light, &Row::light) == rows.end())
            {
                sample.rows[sample.count++].light = light;
            }
        };
        if (inspector)
        {
            append(*demand.light);
        }
        for (const auto light : std::span(demand.rows).first(demand.rowCount))
        {
            append(light);
        }
        if (!sample.count)
        {
            return;
        }
        // i 指向可见表和同序的计划链接. 读取场景灯记录前, 还要通过可见表映射到场景索引.
        // 关闭阴影或整份计划被拒时仍有独立的可见集, 此时可见灯沿用该轮的总体原因.
        const auto rows = std::span(sample.rows).first(sample.count);
        for (std::size_t i = 0; i < view.lights.size(); ++i)
        {
            const auto id = view.scene.lights[view.lights[i]].entity;
            const auto row = std::ranges::find(rows, id, &Editor::LightInspection::Row::light);
            if (row == rows.end())
            {
                continue;
            }
            row->visible = true;
            row->reason = sample.plan.reason;
            if (view.shadows)
            {
                const auto &link = view.shadows->lights[i];
                row->reason = link.reason;
                row->budget = link.budget;
                if (link.plan)
                {
                    const auto regions = view.shadows->admitted[*link.plan].Regions();
                    std::ranges::copy(regions, row->regions.begin());
                    row->count = static_cast<std::uint32_t>(regions.size());
                }
            }
        }
    }

    void FrameStatistics::AcceptLight(const Editor::SceneFrameIdentity &source,
                                      const Renderer::PreparedShadowHistory &history) noexcept
    {
        // 固定大小的物理查询表连同原票据一起发布. 无查询也是一次受光结果, 不沿用旧图绑定.
        m_Stats.acceptedLight = Editor::AcceptedLightInspection{source, history.sampling};
    }

    void FrameStatistics::BeginGraphFrame(Editor::FrameSubject subject) noexcept
    {
        m_Subject = subject;
        m_PreviousUploadRejected = std::exchange(m_UploadRejected, false);
        for (auto *issue : {&m_Stats.uploadIssue, &m_Stats.presentIssue})
        {
            if (*issue && (*issue)->Current() && (*issue)->subject != subject)
            {
                (*issue)->superseded = true;
            }
        }
        // 新取得结束上一组候选的归因. 已编译摘要和按需复制的明细仍可分别等待下一次替换.
        m_Capture.reset();
        m_GraphAttempt = {.sequence = m_Stats.host.sequence};
        m_Stats.latestAttempt = m_GraphAttempt;
        m_Stats.graphRejection.reset();
        m_Stats.previewComparison.reset();
        m_Stats.graphPressure.reset();
    }

    void FrameStatistics::BeginGraphAttempt() noexcept
    {
        m_UploadTarget = {};
        ++m_GraphAttempt.attempt;
        m_Capture.reset();
        SetGraphGeneration(0);
    }

    void FrameStatistics::RejectGraph(Editor::GraphAdmissionStage stage, Editor::GraphAdmissionStatus status,
                                     std::string_view reason) noexcept
    {
        if (stage == Editor::GraphAdmissionStage::Upload)
        {
            RecordUpload(status == Editor::GraphAdmissionStatus::Waiting, reason, m_UploadTarget);
        }
        m_Stats.graphRejection = Editor::GraphAdmissionRejection{m_GraphAttempt, stage, status, Core::BoundedText(reason)};
    }

    const Editor::GraphAdmissionRejection *FrameStatistics::CurrentGraphRejection() const noexcept
    {
        const auto &rejection = m_Stats.graphRejection;
        return rejection && rejection->source == m_GraphAttempt ? &*rejection : nullptr;
    }

    void FrameStatistics::RecordUpload(bool waiting, std::string_view reason, Editor::UploadTarget target) noexcept
    {
        auto &issue = m_Stats.uploadIssue;
        // 同一压力可能连续多轮只交付缩减图. 保持首因和定位按钮的身份, 本轮结果仍由 FinishDiagnostics 判定.
        if (!m_UploadRejected && m_PreviousUploadRejected && issue && issue->reduced &&
            issue->subject == m_Subject && issue->upload == target && issue->waiting == waiting &&
            issue->reason.View() == reason)
        {
            issue->reduced = false;
        }
        if (!m_UploadRejected && (!issue || !issue->Current() || issue->waiting != waiting || issue->upload != target))
        {
            issue = Editor::DiagnosticIssue{.origin = m_GraphAttempt, .subject = m_Subject,
                .reason = Core::BoundedText(reason), .id = ++m_LastIssue, .upload = target, .waiting = waiting};
        }
        else if (issue && !issue->additional && issue->reason.View() != reason)
        {
            issue->additional.emplace(reason);
        }
        m_UploadRejected = true;
    }

    void FrameStatistics::CaptureUploadBudget(RHI::GraphicsUploadStorage storage, std::uint64_t chunk) noexcept
    {
        if (auto &issue = m_Stats.uploadIssue; issue && issue->origin == m_GraphAttempt)
        {
            issue->storage = storage;
            issue->chunk = chunk;
        }
    }

    void FrameStatistics::PublishShaders(Renderer::ShaderPreparationStatistics native,
                                         Shader::ReloadStatistics cpu) noexcept
    {
        using enum Renderer::ShaderPreparationState;
        auto &issue = m_Stats.shaderIssue;
        if (native.state == Failed && native.reason)
        {
            // 同请求同键重复失败时保留首次来源. 角色相同的不同变体或准备阶段各自起一条记录.
            auto key = native.lastFailure;
            key.role = native.role;
            if (!issue || issue->resolvedGeneration || issue->request != native.request || issue->shaderKey != key)
            {
                issue = Editor::DiagnosticIssue{.origin = m_GraphAttempt, .subject = m_Subject,
                    .reason = *native.reason, .id = ++m_LastIssue, .request = native.request, .active = native.active,
                    .shaderKey = key, .report = native.report};
            }
            issue->withdrawn = false;
        }
        else if (issue && !issue->recoveredTicket && native.request >= issue->request)
        {
            using Stage = Renderer::ShaderFailureStage;
            const auto &key = issue->shaderKey;
            const bool sameKey = native.lastFailure == key;
            const bool needsKey = key.stage == Stage::Active || key.stage == Stage::Candidate;
            // 键退出本轮计划时只撤下活动提示. 同内容源码可以复用有效代, 但仍须等实际绘制.
            issue->withdrawn = needsKey && !(sameKey && native.demanded);
            if (native.state == Renderer::ShaderPreparationState::Active && native.active && !issue->withdrawn &&
                (key.stage != Stage::Source || native.request > issue->request))
            {
                issue->resolvedRequest = native.request;
                issue->resolvedGeneration = native.active;
            }
        }
        m_Stats.shader = std::move(native);
        m_Stats.shaderCpu = cpu;
    }

    void FrameStatistics::FinishDiagnostics(Editor::FrameRecovery recovery, const Editor::FrameDisplay &display,
        const std::optional<Core::BoundedText> &primary, const std::optional<Core::BoundedText> &additional) noexcept
    {
        // display 在窗口交接后才有票据. 同轮撤减后仍能出图时, 将处置与原上传拒绝分别保留.
        const bool current = display.ticket && display.image == Editor::FrameImage::Current &&
                             recovery == Editor::FrameRecovery::Normal;
        for (auto *entry : {&m_Stats.uploadIssue, &m_Stats.presentIssue})
        {
            if (!*entry || !(*entry)->Current())
            {
                continue;
            }
            auto &issue = **entry;
            const bool upload = entry == &m_Stats.uploadIssue;
            if (issue.origin.sequence == m_GraphAttempt.sequence)
            {
                if (!issue.additional)
                {
                    issue.additional = primary && primary->View() != issue.reason.View() ? primary : additional;
                }
                issue.stopped = recovery == Editor::FrameRecovery::Stopped;
            }
            if (upload && m_UploadRejected)
            {
                issue.reduced = current && issue.origin.generation != m_GraphAttempt.generation;
            }
            else if (display.ticket && recovery == Editor::FrameRecovery::Normal)
            {
                // 纯 UI 也有上传. 核对原出口和同次交换, 不能以旧色或其它 View 的提交代替.
                const auto &target = issue.upload;
                const auto &window = m_Stats.lastWindowGraph;
                if (!upload || (window && window->accepted && window->submission == display.ticket &&
                    display.image == target.image && !window->safeComposition && !window->safeUi &&
                    (target.image != Editor::FrameImage::NoViewport || target.offscreen || !window->offscreen) &&
                    (target.image != Editor::FrameImage::Current || window->main) &&
                    (!target.offscreen || (window->offscreen && target.offscreen == m_UploadTarget.offscreen)) &&
                    (!target.preview || target.preview == m_UploadTarget.preview)))
                {
                    issue.recoveredTicket = display.ticket;
                }
            }
        }
        // 准备就绪只确定请求及有效代. 交换票据还要与实际用键及原场景配对, 无目标记录不能事后补挂.
        auto &shader = m_Stats.shaderIssue;
        if (current && shader && shader->resolvedGeneration && !shader->recoveredTicket && m_Stats.latestScene &&
            m_ShaderUseTicket == display.ticket && shader->resolvedRequest == m_Stats.shader.request &&
            m_Stats.shader.state == Renderer::ShaderPreparationState::Active)
        {
            const auto &source = m_Stats.latestScene->source;
            if (source.submission == display.ticket && source.scene == shader->subject.scene &&
                source.view == shader->subject.view && source.shaderGeneration == shader->resolvedGeneration)
            {
                shader->recoveredTicket = display.ticket;
            }
        }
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
        // 只按实际发布的出口分辨仅 UI 和场景. 离屏接受与窗口交换独立.
        const auto &views = frame.preparation.views;
        if (auto &graph = m_Stats.latestGraph; graph && graph->accepted && graph->submission == frame.source.submission)
        {
            frame.graph = graph->generation;
            frame.sequence = graph->sequence;
            frame.attempt = graph->attempt;
            graph->main = views[0].accepted;
            graph->offscreen = views[1].accepted;
            if (graph->swapped)
            {
                m_Stats.lastWindowGraph = graph;
            }
            if (m_Capture && m_Capture->generation == graph->generation)
            {
                m_Capture->scene = frame.source.scene;
                m_Capture->view = frame.source.view;
                m_Capture->main = graph->main;
                m_Capture->offscreen = graph->offscreen;
                m_Stats.sampledScene = m_Capture;
            }
        }
        // 准备值按工作集位置发布. 在下一轮准备覆盖它之前, 只把选定出口的这批值复制进场景样本.
        const auto &grid = m_Stats.froxels[views[0].accepted ? 0 : 1];
        // 同一 View 可在后续轮次重新准备相同内容. 轮次与文档代不匹配时保留缺项, 不借最近的灯表.
        if (grid && grid->sequence == frame.sequence && grid->view == frame.source.view &&
            grid->plan.scene == frame.source.scene && grid->plan.contentRevision == frame.source.contentRevision &&
            grid->documentRevision == frame.source.viewRevision)
        {
            frame.froxels = grid;
        }
        const auto &previous = m_Stats.latestScene;
        if (m_Stats.diagnostics.demand.statistics)
        {
            auto &history = m_Stats.history;
            const auto &cpu = frame.cpu;
            const auto &source = frame.source;
            // 先用接受票据占一个位置. GPU 值由 Poll 独立补入, 跳采和失败都保留空值.
            auto &point = history.points[history.next];
            point = {.ticket = source.submission, .scene = source.scene, .view = source.view,
                .revision = source.contentRevision, .graph = frame.graph, .path = source.opaquePath, .preview = source.preview,
                .directionalCascades = source.directionalCascades, .localShadow = source.localShadow,
                .offscreen = !views[0].accepted, .state = frame.gpu,
                .cpuSeconds = cpu.ui + cpu.scenePreparation + cpu.graphDeclare + cpu.graphCompile + cpu.graphExecute,
                .resumes = m_HistoryPaused || !previous || previous->source.scene != source.scene ||
                           previous->source.view != source.view || previous->source.opaquePath != source.opaquePath ||
                           previous->source.contentRevision != source.contentRevision ||
                           previous->source.preview != source.preview ||
                           previous->source.directionalCascades != source.directionalCascades ||
                           previous->source.localShadow != source.localShadow ||
                           previous->preparation.views[0].accepted != views[0].accepted};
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

    // 只复制少量已准入命令的值与有界标签. 不复制声明中的回调, 存储或原生引用.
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
            auto capture = std::make_shared<GraphDetails>();
            auto &details = *capture;
            details.liveCount = plan.passes.size();
            details.generation = plan.graphGeneration;
            details.sequence = m_GraphAttempt.sequence;
            details.attempt = m_GraphAttempt.attempt;
            details.safeUi = m_Stats.latestGraph->safeUi;
            details.safeComposition = m_Stats.latestGraph->safeComposition;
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
            // 读取和导出共用追溯额度. 达到上限可发布标有缺口的批次, 分配失败则保留上批和原票据.
            std::size_t steps = GraphDetails::StepLimit;
            const auto append = [&](auto from, auto to, auto write, auto read, const auto &range)
            {
                if (details.contributions.size() == GraphDetails::SegmentLimit)
                {
                    return false;
                }
                details.contributions.push_back({from, to, std::is_same_v<decltype(read), Renderer::TextureId>,
                    read.Identity().index, write.version, read.version, range});
                return true;
            };
            for (const auto &use : details.uses)
            {
                if (!Renderer::InspectGraphRead(graph, use.pass, use.declaration, steps, append))
                {
                    details.truncated = true;
                    break;
                }
            }
            for (const auto &output : plan.exports)
            {
                if (!Renderer::InspectGraphExport(graph, output, steps, append))
                {
                    details.truncated = true;
                    break;
                }
            }
            // 本尝试仍可补写回执. 工作区在下轮布局才读取新快照, 不会看到构造中的表.
            m_Capture = std::move(capture);
            m_Stats.graphDetails = m_Capture;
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
                // 查询池最多轮转三项. 面板关闭期间也可结算已保留的点, 只在接受可见提交时追加.
                auto &history = m_Stats.history;
                for (std::size_t n = 0; n < history.size; ++n)
                {
                    auto &point = history.points[(history.next + history.points.size() - 1 - n) % history.points.size()];
                    if (point.ticket <= source.submission)
                    {
                        if (point.ticket == source.submission)
                        {
                            point.state = valid ? State::Ready : State::Failed;
                            if (valid)
                            {
                                point.gpuSeconds = seconds;
                            }
                        }
                        break;
                    }
                }
                if (valid)
                {
                    const Editor::SceneGpuInterval reading{source, seconds};
                    // 数组按查询槽遍历顺序交付, 不保证票据递增. 最新单值在下方另取最大有效票据.
                    m_Stats.resolvedGpu[resolved++] = reading;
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
