#include "ScreenTiming.hpp"

/// @file
/// @brief 记录实际进入执行器的分项 Pass. 工作量随颜色接受确认, GPU 秒数可以在更晚的宿主轮次到达.

#include <cmath>

#include <ImmediateGraphics.hpp>

namespace Physara::Runtime
{
    // 按 ForwardOutput::TimingGroup 的顺序映射. 后处理使用独立行名, 屏幕效果消费者可沿用原格式.
    static constexpr const char *GroupNames[]{"depth", "sao", "contact", "ssr", "history-copy", "taa", "dof", "bloom"};
    static_assert(std::size(GroupNames) == Renderer::ForwardOutput::TimingGroupCount);

    ScreenTiming::ScreenTiming(RHI::Device &device, std::FILE &output) : m_Output(output)
    {
        for (auto &interval : m_Intervals)
        {
            interval.query = device.CreateTimerQuery();
            if (!interval.query)
            {
                break;
            }
            ++m_Usable;
        }
    }

    ScreenTiming::~ScreenTiming()
    {
        // Poll 已清除结算过的票据. 剩余槽只为已发布的 View 写 closed, 每项沿用原 Pass 身份.
        for (const auto &slot : m_Intervals)
        {
            if (slot.ticket && slot.accepted)
            {
                WriteInterval(slot, "closed");
            }
        }
    }

    // 分项记录保留原 View, Pass 与票据. 只有已取得有效秒数的终态才填写时长列.
    void ScreenTiming::WriteInterval(const Interval &interval, const char *state, std::optional<double> seconds)
    {
        const char *row = interval.group < Output::Taa ? "screen-pass" : "post-pass";
        std::fprintf(&m_Output, "%s,%llu,%u,%llu,%s,%u,%s,", row, interval.ticket, interval.view.index,
                     interval.view.generation, GroupNames[interval.group], interval.pass.index, state);
        if (seconds)
        {
            std::fprintf(&m_Output, "%.12g", *seconds);
        }
        std::fputc('\n', &m_Output);
    }

    // 只借用本轮 Forward 输出到 Finish. 图的首次使用位置须还原为原声明中的 Pass 身份.
    void ScreenTiming::Prepare(const Renderer::ForwardGraph &scene, const Renderer::CompiledGraphPlan &plan) noexcept
    {
        m_Views = {};
        for (std::size_t i = 0; i < scene.views.size(); ++i)
        {
            const auto &view = scene.views[i];
            if (view && view->composite && !view->source.directionalCascades && !view->source.localShadow &&
                Renderer::IsLitPreview(view->source.mode))
            {
                m_Views[i].source = &*view;
            }
        }
        // firstUse 是编译后的执行位置, 须先还原为声明 PassId 才能定位 View 和分项.
        // 字节数来自整个存活计划. 同一物理槽承载的两个逻辑对象分别计数.
        const auto account = [&](const auto &resources, std::uint64_t Work::*member)
        {
            for (const auto &resource : resources)
            {
                if (resource.transientSlot && resource.firstUse < plan.passes.size())
                {
                    if (const auto owner = FindOwner(plan.passes[resource.firstUse].id))
                    {
                        auto &work = m_Views[owner->view].groups[owner->group];
                        work.*member += plan.transientSlots[*resource.transientSlot].bytes;
                    }
                }
            }
        };
        account(plan.textures, &Work::textureBytes);
        account(plan.buffers, &Work::bufferBytes);
    }

    // 先核对所属 View 的 Pass, 再定位该路计时组. 未标记的工作不占分项查询槽.
    std::optional<ScreenTiming::Owner> ScreenTiming::FindOwner(Renderer::PassId pass) const noexcept
    {
        for (std::size_t i = 0; i < m_Views.size(); ++i)
        {
            auto &view = m_Views[i];
            if (!view.source || !view.source->OwnsPass(pass))
            {
                continue;
            }
            for (std::size_t group = 0; group < view.groups.size(); ++group)
            {
                const auto range = view.source->timedPasses[group];
                if (pass.index < range.first || pass.index >= range.end)
                {
                    continue;
                }
                return Owner{i, group};
            }
        }
        return std::nullopt;
    }

    // 按实际进入的 Pass 累计工作量. 计时可选, 无空槽时只记跳采, 不等待旧区间.
    RHI::TimerQuery *ScreenTiming::Begin(Renderer::PassId pass, RHI::GraphRecording &recording)
    {
        const auto owner = FindOwner(pass);
        if (!owner)
        {
            return nullptr;
        }
        auto &view = m_Views[owner->view];
        auto &work = view.groups[owner->group];
        ++work.passes;
        if (!m_Usable)
        {
            return nullptr;
        }
        for (std::size_t n = 0; n < Capacity; ++n)
        {
            auto &slot = m_Intervals[m_Cursor];
            m_Cursor = (m_Cursor + 1) % Capacity;
            if (slot.query && !slot.pass.IsValid())
            {
                if (!recording.TryBeginTimer(*slot.query.Get()))
                {
                    ++m_Failed;
                    return nullptr;
                }
                slot.pass = pass;
                slot.owner = owner->view;
                slot.view = view.source->source.view;
                slot.group = owner->group;
                ++work.queries;
                return slot.query.Get();
            }
        }
        ++m_Skipped;
        return nullptr;
    }

    // 用已接受颜色的 TAA 前驱区分建史与解析, 样本下标在相位绕回时也可以为零.
    // 渲染布局来自该颜色的相机栅格, 显示布局来自同图实际声明的出口, 两者可以有不同留边.
    static void WritePostView(std::FILE &stream, const Renderer::ForwardOutput &source,
                              const Renderer::RenderedScene &color, std::uint64_t ticket)
    {
        const auto &view = source.source.view;
        const auto &render = color.renderLayout;
        const auto &display = source.displayLayout;
        const auto &taa = color.taa;
        const char *phase = !taa ? "off" : taa->predecessor ? "resolve" : "prime";
        std::fprintf(&stream, "post-view,%llu,%u,%llu,%u,%u,%s,%u,%llu,%u,%u,%u,%u"
                             ",%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
            ticket, view.index, view.generation, unsigned(color.opaquePath), unsigned(color.display.antiAliasing),
            phase, taa ? unsigned(taa->sample) : 0u, taa ? taa->predecessor : 0,
            unsigned(color.depthOfField), unsigned(color.bloom.state), unsigned(color.bloom.quality),
            unsigned(color.bloom.levels),
            render.outputExtent.width, render.outputExtent.height, render.rect.x, render.rect.y,
            render.rect.extent.width, render.rect.extent.height,
            display.outputExtent.width, display.outputExtent.height, display.rect.x, display.rect.y,
            display.rect.extent.width, display.rect.extent.height);
    }

    // 逐路配对图形接受回执. 有票据但未发布颜色的查询只做退休. 已确认弃包时传零以撤销预借.
    void ScreenTiming::Finish(std::uint64_t ticket, const std::array<const Renderer::RenderedScene *,
                              Renderer::ForwardViewCount> &accepted)
    {
        for (std::size_t i = 0; i < m_Views.size(); ++i)
        {
            const auto *src = m_Views[i].source;
            if (!src)
            {
                continue;
            }
            const auto *color = accepted[i];
            const auto &rect = src->source.layout.rect;
            if (color)
            {
                const auto &ao = color->ambientOcclusion;
                const auto &contact = color->contactShadows.work;
                std::fprintf(&m_Output, "screen-view,%llu,%u,%llu,%u,%u,%u,%u,%u,%u,%u,%u,%u,%llu,%u,%u,%u,%u,%u,%u,%u\n",
                    ticket, src->source.view.index, src->source.view.generation, unsigned(src->source.opaquePath),
                    rect.x, rect.y, rect.extent.width, rect.extent.height,
                    ao.settings ? 1u + unsigned(ao.settings->quality) : 0u,
                    contact ? unsigned(contact->selection.quality) : 0u, unsigned(color->reflections.quality),
                    unsigned(color->reflections.state), color->reflections.predecessor,
                    src->depthHierarchy ? src->depthHierarchy->mipCount : 0u, src->reflectionLevels,
                    ao.workExtent.width, ao.workExtent.height, src->reflectionCapture ? 2u : 0u,
                    src->source.layout.outputExtent.width, src->source.layout.outputExtent.height);
                WritePostView(m_Output, *src, *color, ticket);
            }
            for (std::size_t group = 0; group < m_Views[i].groups.size(); ++group)
            {
                const auto work = m_Views[i].groups[group];
                // 部分 Pass 借到查询时整组记为 skipped. 已借区间仍逐笔结算, 只有全部存活 Pass 就绪才能求总时长.
                const char *state = !color ? "discarded" : !work.passes ? "culled" :
                    work.queries == work.passes ? "pending" : m_Usable ? "skipped" :
                    m_QueryFailed ? "failed" : "unavailable";
                const char *row = group < Output::Taa ? "screen-work" : "post-work";
                std::fprintf(&m_Output, "%s,%llu,%u,%llu,%s,%u,%u,%s,%llu,%llu\n", row, ticket,
                    src->source.view.index, src->source.view.generation, GroupNames[group], work.passes, work.queries,
                    state, work.textureBytes, work.bufferBytes);
            }
        }
        // 两路可共用 ticket. 将录制时保存的 owner 对到各自颜色的发布结果, 再释放对声明的借用.
        for (auto &slot : m_Intervals)
        {
            if (slot.pass.IsValid() && !slot.ticket)
            {
                if (!ticket)
                {
                    // 只归还本次预借的槽. 已有票据的旧区间仍归原帧, 实际查询的录制占用随弃包解除.
                    slot.pass = {};
                    continue;
                }
                ++m_Pending;
                slot.ticket = ticket;
                slot.accepted = accepted[slot.owner] != nullptr;
            }
        }
        m_Views = {};
    }

    // 轮询已提交的区间, 就绪或失败时结束该次占用. 未发布颜色的区间也要收回查询资格.
    void ScreenTiming::Poll(Platform::DeviceHost &host)
    {
        if (!m_Pending)
        {
            return;
        }
        auto &device = *host.GetDevice();
        for (auto &slot : m_Intervals)
        {
            if (!slot.ticket)
            {
                continue;
            }
            const auto errors = host.CaptureRhiErrors();
            const bool ready = device.PollTimerQuery(slot.query.Get());
            if (!ready && errors.IsClear())
            {
                continue;
            }
            // RHI 只在 Ready 后保证读取不等待. 合法零秒也要通过两次设备调用的诊断检查.
            const double seconds = ready ? device.GetTimerQueryTime(slot.query.Get()) : 0;
            const bool valid = ready && errors.IsClear() && std::isfinite(seconds) && seconds >= 0;
            if (slot.accepted)
            {
                WriteInterval(slot, valid ? "ready" : "failed", valid ? std::optional(seconds) : std::nullopt);
            }
            if (!valid)
            {
                slot.query.Reset();
                --m_Usable;
                ++m_Failed;
                m_QueryFailed = true;
            }
            slot.pass = {};
            slot.ticket = 0;
            --m_Pending;
        }
    }

    void ScreenTiming::HostWait(std::uint64_t sequence, Editor::HostWaitKind kind, double seconds) noexcept
    {
        std::fprintf(&m_Output, "host-wait,%llu,%zu,%.12g\n", sequence, static_cast<std::size_t>(kind), seconds);
    }

    void ScreenTiming::SceneFrame(const Editor::SceneFrameStatistics &frame, std::uint64_t sequence,
                                  const Editor::DiagnosticsPresentationStatistics &diagnostics) noexcept
    {
        const auto &cpu = frame.cpu;
        const auto &native = frame.native;
        const auto &source = frame.source;
        // sequence 用于关联同轮宿主等待. GPU 结果可以乱序到达, 消费方按 submission 与整图区间配对.
        std::fprintf(&m_Output, "scene-frame,%llu,%llu,%llu,%u,%u,%.12g,%.12g,%.12g,%.12g,%.12g,%.12g,"
                     "%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,",
                     sequence, source.submission, source.view.generation, unsigned(source.opaquePath),
                     unsigned(source.display.antiAliasing), cpu.uiAdvance, cpu.ui, cpu.scenePreparation,
                     cpu.graphDeclare, cpu.graphCompile, cpu.graphExecute, native.draws, native.dispatches,
                     native.bindings, native.uploads, native.uploadBytes, native.barriers, native.textureStorages,
                     native.bufferStorages);
        // 这一列留空表示没有交换尝试. 实测零秒仍输出数值, 不能作为缺样处理.
        if (frame.presentWaitSeconds)
        {
            std::fprintf(&m_Output, "%.12g", *frame.presentWaitSeconds);
        }
        std::fprintf(&m_Output, ",%zu,%zu,%llu,%llu,%.12g,%.12g,%zu\n", diagnostics.demand.panelBuilds,
                     diagnostics.demand.textRefreshes, diagnostics.logReads, diagnostics.graphCaptures,
                     diagnostics.demand.seconds, diagnostics.snapshotSeconds, frame.livePasses);
    }

    void ScreenTiming::Whole(std::uint64_t ticket, const char *state, std::optional<double> seconds)
    {
        std::fprintf(&m_Output, "screen-graph,%llu,%s,", ticket, state);
        if (seconds)
        {
            std::fprintf(&m_Output, "%.12g", *seconds);
        }
        std::fputc('\n', &m_Output);
    }
}
