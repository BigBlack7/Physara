#include "Panels.hpp"

/// @file
/// @brief 将 Runtime 各自带身份的值快照转换为工作区诊断行和历史曲线.
/// 文本按窗口限频, 日志按批次筛选, 曲线直接读取票据环. 由 WorkspaceFrame 交回本轮展示需求.

#include <algorithm>
#include <cstdio>
#include <new>
#include <string_view>
#include <type_traits>

#include <imgui.h>
#include <imgui_internal.h>

#include "ImGui/AssetThumbnails.hpp"
#include "Panels/PanelUi.hpp"
#include "Panels/Workspace.hpp"

namespace Physara::Editor::Detail
{
    /// @brief 在刷新时格式化诊断文本, 逐帧只提交裁剪后的已拥有行.
    struct Lines
    {
        std::vector<std::string> &values;

        void Add(std::string_view text)
        {
            values.emplace_back(text);
        }

        /// @brief 每行只复制缓冲区内实际写入的正文. snprintf 返回的所需长度可能超过缓冲区.
        template <typename... Args>
        void Print(const char *format, Args... args)
        {
            char text[2048];
            const auto size = std::snprintf(text, sizeof(text), format, args...);
            if (size > 0)
            {
                Add({text, std::min(static_cast<std::size_t>(size), sizeof(text) - 1)});
            }
        }
    };

    static unsigned long long Count(std::uint64_t value) noexcept
    {
        return static_cast<unsigned long long>(value);
    }

    /// @brief 取得状态属于本轮, 各类事件等待来自最近结束的对应轮次, 交换等待另按窗口票据标识.
    static void FormatHostStatistics(Lines &rows, const FrameStatistics &stats)
    {
        constexpr const char *kinds[]{"Pacing", "FrameSlot busy", "Suspended", "Upload pending", "Window pending"};
        const auto &host = stats.host;
        rows.Print("Host round %llu / %s / %zu slots / %llu busy rounds", Count(host.sequence),
                   kinds[static_cast<std::size_t>(host.acquisition)], host.slotCapacity, Count(host.slotBusyRounds));
        for (std::size_t i = 0; i < host.latestWait.size(); ++i)
        {
            const auto &wait = host.latestWait[i];
            if (wait.sequence)
            {
                rows.Print("%s event wait %.3f ms / host round %llu", kinds[i], wait.seconds * 1000, Count(wait.sequence));
            }
        }
        if (const auto &present = stats.latestPresent)
        {
            rows.Print("PresentWait %.3f ms / window ticket %llu / %s", present->presentWaitSeconds * 1000,
                       Count(present->ticket), present->swapped ? "swapped" : "failed");
            // 原生成功码也有值. 按同一次尝试显示返回码, 不用最近的场景票据解释安全 UI 的呈现.
            if (present->nativeResult)
            {
                rows.Print("Vulkan present result %d", *present->nativeResult);
            }
        }
    }

    /// @brief 查询和读回按各自池的槽数显示. 截图还区分可复用的 staging 和已预留的 CPU 像素.
    static void FormatReadbackCapacity(Lines &rows, const FrameStatistics &stats)
    {
        const auto pool = [&](const char *name, const OperationPoolStatistics &usage)
        {
            rows.Print("%s: %zu of %zu occupied / %llu deferred / %llu failures", name, usage.inFlight,
                       usage.capacity, Count(usage.skipped), Count(usage.failed));
        };
        pool("Whole GPU queries", stats.wholeTimers);
        pool("Pass GPU queries", stats.passTimers);
        pool("Pick readbacks", stats.picks);
        const auto &shots = stats.screenshots;
        pool("Screenshot requests", shots.requests);
        rows.Print("Screenshot: %zu GPU in flight / %zu staging B / %zu raw CPU B / %zu B per budget",
                   shots.gpuInFlight, shots.stagingBytes, shots.rawBytes, shots.byteBudget);
    }

    /// @brief 显示单次共享提取和各 View 的实际裁剪, 状态及开销来自同一正常提交.
    static void DrawPreparationStatistics(Lines &rows, const ScenePreparationStatistics &data)
    {
        constexpr const char *extraction[]{"Skipped", "Reused", "Updated", "Rebuilt"};
        rows.Print("Scene & View CPU: slot %zu / structure %llu / extraction %s %.3f ms", data.slot,
                    static_cast<unsigned long long>(data.structureRevision),
                    extraction[static_cast<std::size_t>(data.extraction.mode)], data.extraction.seconds * 1000);
        rows.Print("Scene records: objects %zu / primitives %zu / lights %zu",
                    data.extraction.objects, data.extraction.primitives, data.extraction.lights);
        rows.Print("Static encodes: objects %zu / materials %zu / lights %zu",
                    data.encodings.objects, data.encodings.materials, data.encodings.lights);
        for (std::size_t i = 0; i < data.views.size(); ++i)
        {
            const auto &view = data.views[i];
            if (view.view.IsValid())
            {
                rows.Print("View #%llu %s / cull %.3f ms / primitives %zu of %zu / lights %zu of %zu",
                            static_cast<unsigned long long>(view.view.generation),
                            view.accepted ? "accepted" : "prepared", view.seconds * 1000,
                            view.visiblePrimitives, view.primitiveCandidates, view.visibleLights, view.lightCandidates);
                rows.Print("  Scene & View CPU: prepare %.3f ms (includes cull) / Draw build %.3f ms", view.prepareSeconds * 1000,
                           view.drawBuildSeconds * 1000);
                const auto &draws = data.opaqueDraws[i];
                rows.Print("  Opaque Draws %zu of %zu records / peak %zu / %zu growths", draws.size, draws.capacity,
                           draws.highWater, draws.growths);
            }
        }
        rows.Print("Graph Forward uploads: static %zu / %zu B, view data %zu / %zu B",
                    data.staticUploads.writes, data.staticUploads.bytes, data.viewUploads.writes, data.viewUploads.bytes);
        rows.Print("Graph Forward instance and command uploads: %zu writes / %zu B",
                    data.drawUploads.writes, data.drawUploads.bytes);
        rows.Print("Payload arena: peak %zu of %zu B / %zu growths",
                    data.payload.highWater, data.payload.capacity, data.payload.growths);
        rows.Print("Graph arena: peak %zu of %zu B / %zu growths",
                    data.graph.highWater, data.graph.capacity, data.graph.growths);
    }

    /// @brief 当期图和池来自值快照, 可以在首个正常场景前显示安全图或准入压力.
    static void FormatPoolStatistics(Lines &rows, const FrameStatistics &stats)
    {
        // 池的总量与峰值覆盖整个设备会话. 下方图规模和原生创建数只覆盖最近一张已编译的图.
        const auto &pool = stats.graphPool;
        const auto bytes = [](std::uint64_t value) { return static_cast<unsigned long long>(value); };
        rows.Print("Graph pool: %zu / %zu objects, %llu / %llu logical B",
                    pool.used.objects, pool.limit.objects, bytes(pool.used.bytes), bytes(pool.limit.bytes));
        rows.Print("Peak: %zu objects / %llu B; idle limit: %zu / %llu B",
                    pool.highWater.objects, bytes(pool.highWater.bytes), pool.idleLimit.objects, bytes(pool.idleLimit.bytes));
        rows.Print("Reserved: %zu / %llu B; in flight: %zu / %llu B", pool.reserved.objects,
                    bytes(pool.reserved.bytes), pool.inFlight.objects, bytes(pool.inFlight.bytes));
        rows.Print("Retained: %zu / %llu B; idle: %zu / %llu B", pool.retained.objects, bytes(pool.retained.bytes),
                    pool.idle.objects, bytes(pool.idle.bytes));
        rows.Print("Pool hits %llu / created %llu / evicted %llu / denied %llu",
                    bytes(pool.hits), bytes(pool.created), bytes(pool.evicted), bytes(pool.rejected));
    }

    /// @brief 早于图创建的拒绝仍保有宿主轮次和候选号.
    static void FormatGraphAttempt(Lines &rows, const char *label, const GraphAttemptIdentity &source)
    {
        if (source.generation)
        {
            rows.Print("%s / host round %llu / attempt %llu / graph %llu", label, Count(source.sequence),
                       Count(source.attempt), Count(source.generation));
        }
        else
        {
            rows.Print("%s / host round %llu / attempt %llu / before graph creation", label, Count(source.sequence),
                       Count(source.attempt));
        }
    }

    /// @brief 失败阶段及原始原因随对应候选显示. 容量暂占可在后续轮次恢复.
    static void FormatGraphRejection(Lines &rows, const char *label, const GraphAdmissionRejection &failure)
    {
        constexpr const char *stages[]{"Reserve", "Declare", "Attachments", "Seal", "Compile", "Upload", "Pool"};
        constexpr const char *states[]{"rejected", "capacity exceeded", "waiting"};
        FormatGraphAttempt(rows, label, failure.source);
        rows.Print("%s / %s / %s", stages[static_cast<std::size_t>(failure.stage)],
                   states[static_cast<std::size_t>(failure.status)], failure.reason.View().data());
    }

    /// @brief 分开展示最近编译图, 实际拒绝和预览对照. 后继安全图使用自己的票据.
    static void FormatGraphSummary(Lines &rows, const FrameStatistics &stats)
    {
        const auto bytes = [](std::uint64_t value) { return static_cast<unsigned long long>(value); };
        if (stats.latestGraph)
        {
            const auto &graph = *stats.latestGraph;
            rows.Print("Graph %llu (%s) / %s %llu", bytes(graph.generation), graph.safeUi ? "safe UI" : graph.main ? "main" : graph.offscreen ? "offscreen" :
                       graph.accepted ? "UI only" : "plan",
                        graph.accepted ? "accepted ticket" : graph.submission ? "prefix ticket" : "no ticket",
                        bytes(graph.submission));
            rows.Print("Passes declared %zu / live %zu / culled %zu; imports %zu / exports %zu",
                        graph.declared, graph.live, graph.declared - graph.live, graph.imports, graph.exports);
            rows.Print("Physical slots %zu / %llu logical B; native storage creates %llu texture / %llu buffer",
                        graph.slots, bytes(graph.plannedBytes), bytes(graph.nativeTextures), bytes(graph.nativeBuffers));
        }
        if (stats.graphRejection)
        {
            FormatGraphRejection(rows, "Latest admission rejection", *stats.graphRejection);
        }
        if (const auto &comparison = stats.previewComparison)
        {
            FormatGraphRejection(rows, "With preview", comparison->withPreview);
            if (comparison->comparisonFailure)
            {
                FormatGraphRejection(rows, "Without preview", *comparison->comparisonFailure);
            }
            else
            {
                FormatGraphAttempt(rows, comparison->admitted ? "Without preview: admitted" :
                                   "Without preview: admission incomplete", comparison->withoutPreview);
                if (comparison->submission)
                {
                    rows.Print("Comparison submission ticket %llu", Count(comparison->submission));
                }
            }
        }
    }

    // 面板只读取 Runtime 已复制的准备计数和失败原因. 下方的场景代与票据取自独立的提交快照.
    static void DrawShaderStatistics(Lines &rows, const FrameStatistics &stats)
    {
        using Renderer::ShaderPreparationState;
        const auto &shader = stats.shader;
        const auto &cpu = stats.shaderCpu;
        const auto counts = [](auto value) { return static_cast<unsigned long long>(value); };
        const char *status = shader.state == ShaderPreparationState::Active ? "Active" :
            (shader.state == ShaderPreparationState::Failed ? "Failed" : "Pending");
        rows.Print("Shader active %llu / request %llu %s", counts(shader.active), counts(shader.request), status);
        rows.Print("Programs %zu / Pipeline demand %zu / step %zu of %zu", Shader::ProductShaderCount,
                    shader.demand, shader.started, shader.budget);
        // 目录数按产品角色计. 实际设备上的失败角色和原因在下方读取, 当前帧的需求另按 Pipeline 键计数.
        rows.Print("Opaque extension color roles: %zu (OPAQUE / MASK, single sample)",
            Shader::IorSpecularProgramCount + Shader::ClearcoatProgramCount + Shader::SheenProgramCount +
            Shader::AnisotropyProgramCount + Shader::IridescenceProgramCount);
        rows.Print("Pipeline cache %zu / %zu, hits %llu, created %llu, native preparation CPU %.3f ms",
                    shader.inCache, shader.cacheLimit, counts(shader.nativeHits), counts(shader.nativeCreated),
                    shader.nativeSeconds * 1000);
        if (shader.request)
        {
            rows.Print("CPU packages %zu / %zu, bytes %zu / %zu, hits %llu",
                cpu.entries, cpu.limit.entries, cpu.bytes, cpu.limit.bytes, counts(cpu.hits));
            rows.Print("Package attempts %llu / %.3f ms, GLSL stages %llu / %.3f ms",
                counts(cpu.builds), cpu.buildSeconds * 1000, counts(cpu.compilation.stages),
                cpu.compilation.seconds * 1000);
            if (cpu.discarded)
            {
                rows.Print("Superseded shader results %llu", counts(cpu.discarded));
            }
        }
        if (shader.reason)
        {
            if (const auto *program = Shader::FindProductProgram(shader.role))
            {
                rows.Print("%.*s / variant %u", static_cast<int>(program->name.size()), program->name.data(),
                            program->key.physicalLighting);
            }
            const auto reason = shader.reason->View();

            rows.Add(reason);

        }
    }

    /// @brief 显示每路 CPU 规划和最近接受的阴影工作. 接受票据来自对应 View 的场景颜色.
    static void DrawShadowStatistics(Lines &rows, const FrameStatistics &statistics)
    {
        for (const auto &shadow : statistics.shadows)
        {
            if (!shadow)
            {
                continue;
            }
            const auto &plan = shadow->plan;
            rows.Print("CPU shadows / View #%llu / Scene #%llu: %s",
                        static_cast<unsigned long long>(shadow->view.generation),
                        static_cast<unsigned long long>(plan.scene.generation), ShadowStatus(plan.reason));
            if (!plan.enabled)
            {
                continue;
            }
            if (plan.reason == Renderer::ShadowPlanReason::ViewUnavailable)
            {
                rows.Add(ViewStatus(shadow->viewReason));
            }
            rows.Print("Request %llu / plan %llu / allocation %llu",
                        static_cast<unsigned long long>(plan.requestRevision),
                        static_cast<unsigned long long>(plan.planRevision),
                        static_cast<unsigned long long>(plan.allocationRevision));
            rows.Print("%s / %u requested / %u planned texels", ShadowFilterName(plan.filter),
                        plan.requestedEdge, plan.effectiveEdge);
            if (plan.qualityReason != Renderer::ShadowPlanReason::Planned)
            {
                // 降档时 Budget 指单层所需的逻辑字节. 下方逐灯拒绝仍可能来自层数上限.
                const auto *reason = plan.qualityReason == Renderer::ShadowPlanReason::Budget ?
                    "Logical byte budget" : ShadowStatus(plan.qualityReason);
                rows.Print("Lower resolution: %s", reason);
            }
            rows.Print("%u regions / %u layer span of %u / %llu of %llu logical B",
                        plan.regions, plan.layerSpan, plan.layerLimit, static_cast<unsigned long long>(plan.logicalBytes),
                        static_cast<unsigned long long>(plan.byteLimit));
            rows.Print("Directional cascades: %u (%s)", plan.directionalCascades,
                        ShadowStatus(plan.directionalReason));
            rows.Print("%zu lights planned / %u dirty / %u released%s", plan.plannedLights, plan.dirtyRegions,
                        plan.releasedRegions, plan.reused ? " / cache hit" : "");
            for (std::size_t reason = 0; reason < plan.unallocated.size(); ++reason)
            {
                if (plan.unallocated[reason] != 0)
                {
                    rows.Print("%zu lights: %s", plan.unallocated[reason],
                                ShadowStatus(static_cast<Renderer::ShadowPlanReason>(reason)));
                }
            }
        }
        for (const auto &entry : statistics.acceptedShadows)
        {
            if (!entry)
            {
                continue;
            }
            rows.Print("Accepted shadows / View #%llu / Scene #%llu / ticket %llu",
                        static_cast<unsigned long long>(entry->view.generation),
                        static_cast<unsigned long long>(entry->scene.generation),
                        static_cast<unsigned long long>(entry->submission));
            if (const auto &work = entry->work)
            {
                rows.Print("  %s / %s / %u texels / %u groups / %u layers",
                            work->diagnostic ? "Diagnostic" : "Lighting", ShadowFilterName(work->filter),
                            work->edge, work->groups, work->layers);
                rows.Print("  %u produced / %u reused / %zu depth batches / %llu array B", work->producedLayers,
                            work->reusedLayers, work->drawBatches, static_cast<unsigned long long>(work->logicalBytes));
            }
            else
            {
                rows.Add("  No shadow consumption");
            }
        }
    }

    /// @brief 显示各 View 本轮的 CPU 分箱结果与后续交付失败原因. 退路行数按单次查询计, 上传另按票据显示.
    static void DrawFroxelStatistics(Lines &rows, const FrameStatistics &statistics)
    {
        for (const auto &entry : statistics.froxels)
        {
            if (!entry)
            {
                continue;
            }
            const auto &plan = entry->plan;
            rows.Print("CPU Froxel / View #%llu / Scene #%llu: %s",
                        static_cast<unsigned long long>(entry->view.generation),
                        static_cast<unsigned long long>(plan.scene.generation), Renderer::FroxelStatusName(entry->status));
            if (entry->status == Renderer::FroxelStatus::ViewUnavailable)
            {
                rows.Add(ViewStatus(entry->viewReason));
            }
            if (entry->deliveryFailure)
            {
                rows.Print("%s", entry->deliveryFailure->View().data());
            }
            rows.Print("Round %llu / content %llu / View revision %llu", Count(entry->sequence),
                       Count(plan.contentRevision), Count(entry->documentRevision));
            if (plan.visibleLights)
            {
                rows.Print("%zu visible lights", *plan.visibleLights);
            }
            else
            {
                rows.Add("Visible lights: unknown");
            }
            if (plan.buildSeconds)
            {
                rows.Print("Froxel build %.3f ms (included in View preparation)", *plan.buildSeconds * 1000);
            }
            else
            {
                rows.Add("No Froxel build attempted");
            }
            if (entry->status == Renderer::FroxelStatus::Ready)
            {
                rows.Print("%u of %u index entries / %u overflow of %u cells",
                           plan.indexCount, plan.indexBudget, plan.overflowCellCount, plan.cellCount);
            }
            else
            {
                rows.Print("Budget %u indices / list and overflow counts unavailable", plan.indexBudget);
            }
            if (plan.fallbackLocalCount)
            {
                rows.Print("%zu local light rows per fallback query", *plan.fallbackLocalCount);
            }
            else
            {
                rows.Add("Local light rows per fallback query: unknown");
            }
        }
    }

    /// @brief 展示最近一次场景提交. 表面, 批次和参数记录取自 source.view, 原生调用数还包括同图 UI 等消费者.
    /// GPU 时长可以稍后就绪, 使用它自己的场景和票据标注.
    static void FormatFrameStatistics(Lines &rows, const WorkspaceState &state)
    {
        if (state.statistics)
        {
            FormatHostStatistics(rows, *state.statistics);
            DrawShadowStatistics(rows, *state.statistics);
            DrawFroxelStatistics(rows, *state.statistics);
        }
        if (!state.statistics || !state.statistics->latestScene)
        {
            rows.Add("Awaiting accepted scene frame");
            return;
        }
        const auto &frame = *state.statistics->latestScene;
        const auto &source = frame.source;
        // 只接受附加出口的帧也属于当前文档. 场景标签取自 Scene 身份, View 和票据取自这次提交.
        const bool current = state.scene && source.scene == state.scene->Id();
        rows.Print("%s scene #%llu / View #%llu / ticket %llu", current ? "Accepted" : "Previous",
                    static_cast<unsigned long long>(source.scene.generation),
                    static_cast<unsigned long long>(source.view.generation),
                    static_cast<unsigned long long>(source.submission));
        rows.Print("Accepted shader generation %llu", static_cast<unsigned long long>(source.shaderGeneration));
        rows.Print("%s / %s / %s", source.localShadow ? LocalShadowPreviewName(source.localShadow->kind) :
                    source.directionalCascades ? "Directional CSM" :
                    PreviewNames[static_cast<std::size_t>(source.preview)],
                    source.display.profile == Renderer::DisplayProfile::AcesSdr ? "Filament ACES SDR" : "Linear clamp",
                    AaNames[static_cast<std::size_t>(source.display.antiAliasing)]);
        rows.Print("Render %u x %u / Output %u x %u", source.render.outputExtent.width,
                    source.render.outputExtent.height, source.displayLayout.outputExtent.width,
                    source.displayLayout.outputExtent.height);
        rows.Print("Submit %.3f ms (outside CPU work)", frame.cpu.submit * 1000);
        rows.Print("CPU (ms) UI %.3f / Scene & View %.3f", frame.cpu.ui * 1000, frame.cpu.scenePreparation * 1000);
        rows.Print("CPU (ms) graph declare %.3f / compile %.3f / execute %.3f", frame.cpu.graphDeclare * 1000,
                    frame.cpu.graphCompile * 1000, frame.cpu.graphExecute * 1000);
        DrawPreparationStatistics(rows, frame.preparation);
        if (frame.presentWaitSeconds)
        {
            rows.Print("Present wait (ms) %.3f", *frame.presentWaitSeconds * 1000);
        }
        else
        {
            rows.Add("Window exchange skipped");
        }
        rows.Print("View surfaces %zu / lights %zu", frame.forward.draws, frame.forward.lights);
        const auto &opaque = frame.opaque;
        rows.Print("%s logical attachment bytes / depth %llu / working color %llu",
            OpaquePathNames[std::size_t(source.opaquePath)], static_cast<unsigned long long>(opaque.depthBytes),
            static_cast<unsigned long long>(opaque.workingColorBytes));
        rows.Print("G0 %llu / G1 %llu / G2 %llu / G3 %llu / preview %llu B",
            static_cast<unsigned long long>(opaque.gbufferBytes[0]), static_cast<unsigned long long>(opaque.gbufferBytes[1]),
            static_cast<unsigned long long>(opaque.gbufferBytes[2]), static_cast<unsigned long long>(opaque.gbufferBytes[3]),
            static_cast<unsigned long long>(opaque.previewBytes));
        rows.Print("Opaque + sky logical accesses / read %llu / write %llu B",
            static_cast<unsigned long long>(opaque.readBytes), static_cast<unsigned long long>(opaque.writeBytes));
        if (opaque.surfaceCount)
        {
            const double scale = 100.0 / double(opaque.surfaceCount);
            rows.Print("ForwardExtension %zu / %.2f%%, Unlit %zu / %.2f%% of %zu surfaces",
                opaque.extensionCount, double(opaque.extensionCount) * scale,
                opaque.unlitCount, double(opaque.unlitCount) * scale, opaque.surfaceCount);
        }
        else
        {
            rows.Add("Route proportions unavailable for an empty opaque work set");
        }
        rows.Print("Depth: %zu batches / %zu records. Color: %zu batches / %zu records",
                    frame.forward.depth.batches, frame.forward.depth.records,
                    frame.forward.color.batches, frame.forward.color.records);
        rows.Print("Graph: %zu passes / %llu draws / %llu dispatches / %llu binds / %llu barriers",
                    frame.livePasses,
                    static_cast<unsigned long long>(frame.native.draws),
                    static_cast<unsigned long long>(frame.native.dispatches),
                    static_cast<unsigned long long>(frame.native.bindings),
                    static_cast<unsigned long long>(frame.native.barriers));
        rows.Print("Graph native uploads %llu / %llu bytes", static_cast<unsigned long long>(frame.native.uploads),
                    static_cast<unsigned long long>(frame.native.uploadBytes));
        rows.Print("Native storage creates %llu texture / %llu buffer / scene ticket %llu",
                   Count(frame.native.textureStorages), Count(frame.native.bufferStorages), Count(source.submission));
        constexpr const char *timingStates[]{"Unavailable", "Skipped - query capacity", "Pending", "Ready", "Failed"};
        rows.Print("GPU graph (scene + UI): %s", timingStates[static_cast<std::size_t>(frame.gpu)]);
        // 面板可能先看到新场景票据, 后收到旧区间的时长. 两行分别使用各自快照中的身份.
        if (const auto &gpu = state.statistics->latestGpu)
        {
            rows.Print("GPU %.3f ms / Scene #%llu / ticket %llu", gpu->seconds * 1000,
                        static_cast<unsigned long long>(gpu->source.scene.generation),
                        static_cast<unsigned long long>(gpu->source.submission));
        }
    }

    /// @brief 先列本轮准备的驻留压力和各池当前用量, 再按最近的正常场景票据展示缓存及上传样本.
    /// 首次出图前也可能耗尽工作集, 因此只在读取第二组数据时要求已接受的场景.
    static void FormatResources(Lines &rows, const WorkspaceState &state, const FrameStatistics &stats)
    {
        FormatPoolStatistics(rows, stats);
        DrawShaderStatistics(rows, stats);
        FormatReadbackCapacity(rows, stats);
        if (state.thumbnails)
        {
            // 读本轮布局前的缓存统计. UI 驻留只计已确认的逻辑纹理, 不与下方场景驻留或图池在途量相加.
            const auto budget = state.thumbnails->Statistics();
            rows.Print("Thumbnails: %zu of %zu entries / %zu of %zu jobs / max %d px",
                       budget.entries, budget.entryLimit, budget.pending, budget.jobLimit, budget.maxEdge);
            rows.Print("Preview peaks: %zu entries / %zu jobs, UI resident %zu B", budget.entriesPeak,
                       budget.jobsPeak, budget.resident);
            rows.Print("Preview cache: %zu of %zu B, peak %zu B", budget.pixels, budget.pixelLimit, budget.pixelPeak);
            rows.Print("Preview results reserved: %zu of %zu B, peak %zu B", budget.reserved, budget.resultLimit,
                       budget.reservedPeak);
            rows.Print("Deferred preview uploads: %zu", budget.deferred);
            // 预留跟随尚未收拢的请求. last 只展示最近接纳的模型结果, peak 也包含后来被取消的实际分配.
            const auto &model = budget.model;
            rows.Print("3D workspace: reserved %zu of %zu B, last %zu B, peak %zu B", budget.modelReserved,
                       model.WorkspaceLimit, model.bytes, budget.modelPeak);
            rows.Print("Last 3D preview: %zu nodes / %zu primitives / %zu triangles / %zu sample tests",
                       model.nodes, model.primitives, model.triangles, model.samples);
            if (!model.failure.empty())
            {
                rows.Print("3D preview: %.*s", int(model.failure.size()), model.failure.data());
            }
            if (!budget.pressure.empty())
            {
                rows.Print("Preview pressure: %.*s", int(budget.pressure.size()), budget.pressure.data());
            }
        }
        const auto &budget = stats.residencyBudget;
        if (budget.limit.entries)
        {
            rows.Print("Forward residency / host round %llu / %zu of %zu physical B / %zu of %zu entries",
                       Count(stats.residencySequence), budget.charged.bytes, budget.limit.bytes,
                       budget.charged.entries, budget.limit.entries);
            rows.Print("Device residency peak %zu physical B / %zu entries", budget.peak.bytes, budget.peak.entries);
            rows.Print("Still charged: %zu retiring physical B / %zu retiring entries / %zu logical page B retiring",
                       budget.retiring.bytes, budget.retiring.entries, budget.retiringPageBytes);
            for (const auto &work : budget.views)
            {
                if (work.view.IsValid())
                {
                    rows.Print("View #%llu residency: %zu of %zu logical B / %zu of %zu entries",
                               Count(work.view.generation), work.used.bytes, budget.viewLimit.bytes,
                               work.used.entries, budget.viewLimit.entries);
                }
            }
            if (const auto &pressure = budget.pressure)
            {
                if (pressure->view.IsValid())
                {
                    rows.Print("View #%llu residency / %s", Count(pressure->view.generation), ViewStatus(pressure->reason));
                }
                else
                {
                    rows.Print("Model residency / %s", ViewStatus(pressure->reason));
                }
                rows.Add(pressure->detail.View());
            }
        }
        if (!stats.latestScene)
        {
            return;
        }
        const auto &frame = *stats.latestScene;
        rows.Print("Resource sample, scene ticket %llu", Count(frame.source.submission));
        DrawPreparationStatistics(rows, frame.preparation);
        rows.Print("Forward cache: geometry %zu / textures %zu / materials %zu / environment %zu",
                    frame.residency.geometry, frame.residency.textures, frame.residency.materials,
                    frame.residency.environment);
        // 待退休区间仍占用页容量. 总空闲字节可分布在多页, 最大空洞表示单次连续分配的上界.
        const auto &resident = frame.residency;
        rows.Print("Geometry: %zu pages, %zu used / %zu free B, %zu retiring / largest gap %zu B",
                    resident.geometryPages, resident.geometryUsedBytes, resident.geometryPageBytes -
                    resident.geometryUsedBytes, resident.geometryRetiringBytes, resident.largestGeometryGap);
        rows.Print("Object pages %zu B / material pages %zu B / material hits %llu of %llu / generation %llu",
                    resident.objectPageBytes, resident.materialPageBytes,
                    static_cast<unsigned long long>(resident.materialHits),
                    static_cast<unsigned long long>(resident.materialRequests),
                    static_cast<unsigned long long>(resident.materialGeneration));
        rows.Print("Material binding cache: %zu live sets / %llu hits of %llu requests / generation %llu",
                   resident.materialBindingEntries, Count(resident.materialBindingHits),
                   Count(resident.materialBindingRequests), Count(resident.materialBindingGeneration));
        rows.Print("Texture %zu B / Environment %zu B / samplers %zu",
                    resident.textureBytes, resident.environmentBytes, resident.samplerEntries);
        const auto &mapping = frame.uploadStorage;
        rows.Print("Upload pool %llu of %llu B / available %llu B / peak %llu B / volatile %llu B",
                    static_cast<unsigned long long>(mapping.capacity), static_cast<unsigned long long>(mapping.limit),
                    static_cast<unsigned long long>(mapping.available), static_cast<unsigned long long>(mapping.highWater),
                    static_cast<unsigned long long>(mapping.volatileCapacity));
        rows.Print("Upload chunks %llu new / %llu reused / prepared %zu writes (%zu B)",
                    static_cast<unsigned long long>(frame.native.uploadChunksAllocated),
                    static_cast<unsigned long long>(frame.native.uploadChunksReused),
                    frame.preparation.uploadDemand.writes, frame.preparation.uploadDemand.bytes);
    }


    /// @brief 先显示最新摘要, 再按采样图代列出 Pass 顺序, 存储区间和逻辑访问.
    /// 资源序号在纹理和缓冲表中分别编址. 首末使用位置按执行顺序解释, 与声明序号分开.
    static void FormatGraphDetails(Lines &rows, const FrameStatistics &stats)
    {
        FormatGraphSummary(rows, stats);
        if (stats.graphDetailsUnavailable)
        {
            rows.Add("Latest detail snapshot failed");
        }
        if (!stats.graphDetails)
        {
            rows.Add("Waiting for a sampled compiled graph");
            return;
        }
        const auto &details = *stats.graphDetails;
        rows.Print("Detail graph %llu / %s / %s %llu%s", Count(details.generation),
            details.safeUi ? "safe UI" : details.main ? "main" : details.offscreen ? "offscreen" :
            details.accepted ? "UI only" : "plan",
            details.accepted ? "accepted ticket" : details.ticket ? "prefix ticket" : "no ticket",
            Count(details.ticket), details.truncated ? " / truncated" : "");
        rows.Print("%zu pass rows / %zu resource rows / %zu use rows", details.passes.size(),
                   details.resources.size(), details.uses.size());
        for (const auto &pass : details.passes)
        {
            if (pass.order)
            {
                rows.Print("Pass %zu: %s / live at %zu", pass.declaration, pass.label.data(), *pass.order);
            }
            else
            {
                rows.Print("Pass %zu: %s / culled", pass.declaration, pass.label.data());
            }
        }
        for (const auto &resource : details.resources)
        {
            const auto type = resource.texture ? "Texture" : "Buffer";
            if (resource.slot)
            {
                rows.Print("%s %zu: %s / uses %zu–%zu / physical slot %zu", type, resource.index,
                           resource.label.data(), resource.firstUse, resource.lastUse, *resource.slot);
            }
            else
            {
                rows.Print("%s %zu: %s / uses %zu–%zu / imported", type, resource.index, resource.label.data(),
                           resource.firstUse, resource.lastUse);
            }
        }
        constexpr const char *usages[]{"Sample", "Shader read", "Vertex", "Index", "Indirect", "Constant", "Copy from",
            "Copy to", "Color", "Depth/stencil", "Depth read", "Storage read", "Storage write", "Storage read/write"};
        for (const auto &entry : details.uses)
        {
            std::visit([&](const auto &use)
            {
                const auto &access = use.access;
                const auto *usage = usages[static_cast<std::size_t>(access.usage)];
                if constexpr (std::is_same_v<std::decay_t<decltype(use)>, Renderer::TextureUse>)
                {
                    const auto &range = access.range;
                    rows.Print("Pass %zu / T%u v%u / %s / aspect %u / mip %u +%u / layer %u +%u", entry.pass,
                               access.resource.Identity().index, access.resource.version, usage, unsigned(range.aspect),
                               range.firstMip, range.mipCount, range.firstLayer, range.layerCount);
                }
                else
                {
                    rows.Print("Pass %zu / B%u v%u / %s / bytes %llu +%llu", entry.pass, access.resource.Identity().index,
                               access.resource.version, usage, Count(access.range.byteOffset), Count(access.range.byteSize));
                }
            }, entry.declaration);
        }
    }

    /// @brief 从最旧点开始按接受顺序画两条曲线. CPU 和 GPU 共用纵轴, 断点前后不连线.
    /// 曲线可见且未暂停时向 frame 登记采样需求, 首次展开尚无样本也可启动.
    void DiagnosticsPanels::DrawHistory(const DiagnosticHistory &source, WorkspaceFrame &frame)
    {
        if (ImGui::SmallButton(m_Paused ? "Resume" : "Pause"))
        {
            if (m_Paused)
            {
                m_Paused.reset();
            }
            else
            {
                m_Paused = source;
            }
            m_Point = 0;
        }
        ImGui::SameLine();
        const auto &history = m_Paused ? *m_Paused : source;
        const auto at = [&](std::size_t i) -> const DiagnosticHistory::Point &
        {
            return history.points[(history.next + history.points.size() - history.size + i) % history.points.size()];
        };
        ImGui::Text("CPU (blue), GPU (green) / %zu of %zu points / %llu evicted",
                    history.size, history.points.size(), Count(history.evicted));
        const ImVec2 size{std::max(1.f, ImGui::GetContentRegionAvail().x), 76.f};
        const auto origin = ImGui::GetCursorScreenPos();
        const bool visible = ImGui::IsRectVisible(size);
        ImGui::InvisibleButton("##History", size);
        // 点击曲线自动固定这一批, 拖动检查相邻票据. 迟到结果只补入运行期环.
        if (visible && history.size && ImGui::IsItemActive())
        {
            const auto x = std::clamp((ImGui::GetIO().MousePos.x - origin.x) / size.x, 0.f, 1.f);
            m_Point = at(std::size_t(x * float(history.size - 1) + 0.5f)).ticket;
            if (!m_Paused)
            {
                m_Paused = source;
            }
        }
        // 必须先处理本次按下, 避免在冻结的展示副本以外追加一个样点.
        frame.diagnostics.statistics |= visible && !m_Paused;
        if (!visible || history.size == 0)
        {
            return;
        }
        double peak = 0.001;
        for (std::size_t i = 0; i < history.size; ++i)
        {
            const auto &point = at(i);
            peak = std::max({peak, point.cpuSeconds, point.gpuSeconds.value_or(0)});
        }
        auto *draw = ImGui::GetWindowDrawList();
        draw->AddRectFilled(origin, {origin.x + size.x, origin.y + size.y}, IM_COL32(17, 23, 27, 255));
        const auto plot = [&](std::size_t i, double elapsed)
        {
            return ImVec2{origin.x + float(i) * size.x / float(std::max(std::size_t{1}, history.size - 1)),
                          origin.y + size.y * (1.f - float(elapsed / peak))};
        };
        for (std::size_t i = 1; i < history.size; ++i)
        {
            const auto &before = at(i - 1);
            const auto &after = at(i);
            if (!after.resumes)
            {
                draw->AddLine(plot(i - 1, before.cpuSeconds), plot(i, after.cpuSeconds), IM_COL32(95, 160, 255, 255));
                if (before.gpuSeconds && after.gpuSeconds)
                {
                    draw->AddLine(plot(i - 1, *before.gpuSeconds), plot(i, *after.gpuSeconds), IM_COL32(105, 210, 100, 255));
                }
            }
        }
        for (std::size_t i = 0; i < history.size; ++i)
        {
            const auto &point = at(i);
            draw->AddCircleFilled(plot(i, point.cpuSeconds), 1.4f, IM_COL32(95, 160, 255, 255));
            if (point.gpuSeconds)
            {
                draw->AddCircleFilled(plot(i, *point.gpuSeconds), 1.4f, IM_COL32(105, 210, 100, 255));
            }
            if (point.ticket == (m_Point ? m_Point : at(history.size - 1).ticket))
            {
                draw->AddLine(plot(i, 0), plot(i, peak), IM_COL32(230, 230, 230, 200));
                ImGui::Text("T%llu  G%llu  Scene %llu r%llu  View %llu  %s   CPU %.3f ms", point.ticket,
                            point.graph, point.scene.generation, point.revision, point.view.generation,
                            OpaquePathNames[std::size_t(point.path)], point.cpuSeconds * 1000);
                ImGui::SameLine();
                constexpr const char *states[]{"Unavailable", "Skipped", "Pending", "Ready", "Failed"};
                if (point.gpuSeconds)
                {
                    ImGui::Text("GPU %.3f ms", *point.gpuSeconds * 1000);
                }
                else
                {
                    ImGui::Text("GPU -- (%s)", states[std::size_t(point.state)]);
                }
                ImGui::Text("%s / %s", point.offscreen ? "Offscreen" : "Main", PreviewNames[std::size_t(point.preview)]);
                if (point.directionalCascades)
                {
                    ImGui::SameLine();
                    ImGui::Text("/ Directional shadow, %u cascades", point.directionalCascades);
                }
                if (const auto &local = point.localShadow)
                {
                    ImGui::SameLine();
                    ImGui::Text("/ %s shadow, light %u:%llu",
                        local->kind == Asset::ModelLightKind::Point ? "Point" : "Spot",
                        local->light.index, Count(local->light.generation));
                }
            }
        }
    }

    /// @brief 保留正文在滚动内容中的范围, 让被全裁剪的面板仍能滚动到已有行或首次刷新位置.
    static ImVec2 DiagnosticBodySize(std::size_t rows) noexcept
    {
        const auto height = float(std::max(std::size_t{1}, rows)) * ImGui::GetTextLineHeightWithSpacing();
        return {std::max(1.f, ImGui::GetContentRegionAvail().x), height - ImGui::GetStyle().ItemSpacing.y};
    }

    // 摘要和列表共用本轮借用的快照. Runtime 在布局结束后按需限频读取下一批, 不会在筛选时替换记录.
    bool DiagnosticsPanels::DrawLog(const WorkspaceState &state)
    {
        const auto &stats = *state.statistics;
        m_LogFilterDirty |= ImGui::InputText(PanelUi::Field("Filter").c_str(), m_Filter.data(), m_Filter.size());
        constexpr const char *levels[]{"Trace", "Debug", "Info", "Warning", "Error", "Critical"};
        m_LogFilterDirty |= ImGui::Combo(PanelUi::Field("Minimum severity").c_str(), &m_Severity, levels,
                                         IM_ARRAYSIZE(levels));
        m_LogFilterDirty |= ImGui::Checkbox("Group routine submissions and presents", &m_GroupNormal);
        // 读取失败时 Runtime 保留上批自持记录. 本轮可同时显示失败原因和上批可筛选的正文.
        if (stats.logFailure)
        {
            PanelUi::Issue(stats.logFailure->View());
        }
        if (!stats.log)
        {
            ImGui::TextUnformatted("Waiting for the diagnostic log");
            return ImGui::IsItemVisible();
        }
        const auto &log = *stats.log;
        // 匹配数决定摘要文字, 摘要高度又决定列表起点. 先判断是否排到可见区域,
        // 即使最后只露出摘要, 也要用当前收到的快照和过滤条件算出匹配数.
        const bool reached = ImGui::GetCursorScreenPos().y < ImGui::GetWindowDrawList()->GetClipRectMax().y;
        if (!reached)
        {
            ImGui::Dummy(DiagnosticBodySize(m_LogSize + 1));
            return false;
        }
        if (m_LogFilterDirty || m_LastLogRead != stats.diagnostics.logReads)
        {
            // 快照被替换后, 相同行号可能已经指向别的记录. 先重建索引再交给裁剪器.
            m_LastLogRead = stats.diagnostics.logReads;
            m_LogFilterDirty = false;
            m_LogSize = 0;
            m_GroupCounts = {};
            for (std::size_t i = 0; i < log.records.size(); ++i)
            {
                const auto &record = log.records[i];
                const auto message = record.payload.View();
                if (int(record.severity) >= m_Severity && (!m_Filter[0] ||
                    ImStristr(message.data(), message.data() + message.size(), m_Filter.data(), nullptr)))
                {
                    const auto group = std::size_t(record.event);
                    // 后续成员只累计数量, 首个匹配项保留在原来的时间位置.
                    if (m_GroupNormal && group && group < m_GroupCounts.size() &&
                        record.severity == Core::Severity::Info && !record.payload.WasTruncated() &&
                        ++m_GroupCounts[group] > 1)
                    {
                        continue;
                    }
                    m_LogRows[m_LogSize++] = i;
                }
            }
        }
        ImGui::TextWrapped("%zu shown / %zu copied / %zu retained / %llu evicted / %llu truncated / "
                           "%llu write failures",
            m_LogSize, log.records.size(), log.stats.retained, Count(log.stats.evicted), Count(log.stats.truncated),
            Count(log.stats.writeFailed));
        // 首行消息被裁掉时, 仍可见的匹配数和保留量也需要新快照. Dummy 会覆盖摘要的可见状态.
        const bool summaryVisible = ImGui::IsItemVisible();
        // 摘要和失败说明都可能折行. 在排版后的实际位置裁剪等高列表.
        // 零匹配也保留一行, 让滚动后露出的空列表仍能等到包含新匹配项的快照.
        const auto list = DiagnosticBodySize(m_LogSize);
        const bool listVisible = ImGui::IsRectVisible(list);
        if (!listVisible || m_LogSize == 0)
        {
            ImGui::Dummy(list);
            return summaryVisible || listVisible;
        }
        bool expand = false;
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(m_LogSize), ImGui::GetTextLineHeightWithSpacing());
        while (clipper.Step())
        {
            for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i)
            {
                const auto &record = log.records[m_LogRows[static_cast<std::size_t>(i)]];
                // 匹配使用整条原文. 列表只画首行以保持固定步长, 悬停再预览全部内容, 换行显示为码点.
                const auto message = record.payload.View();
                const auto first = message.substr(0, message.find_first_of("\r\n"));
                const auto level = std::size_t(record.severity);
                const auto prefix = level >= 4 ? "[x]" : level == 3 ? "[!]" : "-";
                const auto color = level >= 4 ? ImVec4{1, 0.56f, 0.60f, 1} :
                    level == 3 ? ImVec4{0.97f, 0.86f, 0.46f, 1} : ImGui::GetStyleColorVec4(ImGuiCol_Text);
                const auto group = std::size_t(record.event);
                if (m_GroupNormal && group && group < m_GroupCounts.size() && m_GroupCounts[group] > 1 &&
                    record.severity == Core::Severity::Info && !record.payload.WasTruncated())
                {
                    char title[120];
                    std::snprintf(title, sizeof(title), "+ %zu %s / first T%llu  (show all)###Expand",
                                  m_GroupCounts[group], group == 1 ? "submissions" : "presents", record.ticket);
                    // 点击针对事件种类. 正常滚动换批会改变次数和首票据, 不改变展开动作.
                    ImGui::PushID(static_cast<int>(group));
                    expand |= ImGui::Selectable(title, false, 0, {0.f, ImGui::GetTextLineHeight()});
                    ImGui::PopID();
                    continue;
                }
                ImGui::TextColored(color, "%s %s  %s", prefix, levels[level], PanelUi::Display(first).c_str());
                if (ImGui::IsItemHovered())
                {
                    PanelUi::Tooltip(PanelUi::Display(message));
                }
            }
        }
        if (expand)
        {
            m_GroupNormal = false;
            m_LogFilterDirty = true;
        }
        return true;
    }

    // 先核对可见范围, 再收集本轮需求. 历史曲线逐帧取值, 大段文本只在各自的刷新期限到达后重建.
    void DiagnosticsPanels::Draw(DiagnosticPanel panel, const WorkspaceState &state, WorkspaceFrame &frame,
                                 const ObjectFields *fields, const std::optional<Renderer::ViewportRequest> *request)
    {
        const auto *draw = ImGui::GetWindowDrawList();
        const auto first = draw->GetClipRectMin();
        const auto last = draw->GetClipRectMax();
        if (last.x <= first.x || last.y <= first.y || !state.statistics)
        {
            return;
        }
        const auto start = std::chrono::steady_clock::now();
        auto &demand = frame.diagnostics;
        ++demand.panelBuilds;
        if (panel != DiagnosticPanel::Log && DrawPage(panel, state, frame, fields, request))
        {
            demand.seconds += std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
            return;
        }
        if (panel == DiagnosticPanel::Log)
        {
            demand.log |= DrawLog(state);
        }
        else
        {
            const auto index = panel == DiagnosticPanel::Statistics ? 0u : panel == DiagnosticPanel::Graph ? 1u : 2u;
            if (panel == DiagnosticPanel::Statistics)
            {
                bool capture = state.statistics->screenTiming;
                if (ImGui::Checkbox("Capture screen GPU timings to stdout", &capture))
                {
                    frame.screenTiming = capture;
                }
            }
            // 曲线和正文各自裁剪. 滚到统计文字时仍可刷新数值, 不为屏幕外的曲线追加采样.
            auto &cache = m_Text[index];
            const auto body = DiagnosticBodySize(cache.lines.size());
            if (!ImGui::IsRectVisible(body))
            {
                ImGui::Dummy(body);
                demand.seconds += std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
                return;
            }
            demand.graph |= panel == DiagnosticPanel::Graph;
            if (start >= cache.next)
            {
                cache.next = start + DiagnosticRefreshInterval;
                try
                {
                    std::vector<std::string> values;
                    Lines rows{values};
                    switch (panel)
                    {
                    case DiagnosticPanel::Statistics: FormatFrameStatistics(rows, state); break;
                    case DiagnosticPanel::Graph: FormatGraphDetails(rows, *state.statistics); break;
                    case DiagnosticPanel::Resources: FormatResources(rows, state, *state.statistics); break;
                    default: break;
                    }
                    // 整批格式化成功再替换, 避免把新票据标题和旧数据行拼在一起.
                    cache.lines.swap(values);
                    ++demand.textRefreshes;
                }
                catch (const std::bad_alloc &)
                {
                    ImGui::TextUnformatted("Diagnostic refresh allocation failed");
                }
            }
            ImGuiListClipper clipper;
            clipper.Begin(static_cast<int>(cache.lines.size()), ImGui::GetTextLineHeightWithSpacing());
            while (clipper.Step())
            {
                for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i)
                {
                    const auto &line = cache.lines[static_cast<std::size_t>(i)];
                    // 单行维持裁剪步长, 详细诊断正文由悬停查看.
                    const auto end = line.find_first_of("\r\n");
                    ImGui::TextUnformatted(line.data(), end == std::string::npos ? line.data() + line.size() :
                                                                                   line.data() + end);
                    if (ImGui::IsItemHovered())
                    {
                        ImGui::SetTooltip("%s", line.c_str());
                    }
                }
            }
        }
        demand.seconds += std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    }
}
