#include "Panels.hpp"

/// @file
/// @brief 在工作区中对照不同轮次的接受与交换事实. 容量条只使用同一 owner 的同单位量.

#include <algorithm>
#include <array>
#include <span>

#include <imgui.h>

#include "Panels/PanelUi.hpp"
#include "Panels/ShadowInspection.hpp"
#include "Panels/Workspace.hpp"

namespace Physara::Editor::Detail
{
    // 用窗口交换票据匹配实际消费. 最近场景可以只在离屏接受, 也可能已提交而尚未交换.
    static void DrawSources(const WorkspaceState &state)
    {
        const auto &stats = *state.statistics;
        const auto &window = stats.lastWindowGraph;
        const auto &display = state.display;
        using enum FrameImage;
        if (window && window->submission == display.ticket && display.ticket)
        {
            const char *kind = display.image == Current ? "main" : display.image == NoViewport ? "UI only" :
                display.image == Retained ? "old image" : display.image == TestPattern ? "test" : "placeholder";
            ImGui::Text("Window  G%llu / T%llu   %s%s", window->generation, display.ticket,
                        window->safeComposition ? "safe UI / " : "", kind);
            if (display.image == Retained && display.retainedScene)
            {
                ImGui::SameLine();
                ImGui::Text("from T%llu", display.retainedScene);
            }
        }
        else
        {
            ImGui::TextDisabled("Window  exchange unconfirmed");
        }
        if (ImGui::GetContentRegionAvail().x > 27.f * ImGui::GetFontSize())
        {
            ImGui::SameLine(0.f, ImGui::GetFontSize());
        }
        if (const auto &last = stats.latestScene)
        {
            const auto &s = last->source;
            ImGui::TextColored({0.46f, 0.84f, 0.91f, 1.f}, "Last scene %llu / View %llu  %s  G%llu / T%llu%s",
                s.scene.generation, s.view.generation, last->preparation.views[0].accepted ? "main" : "offscreen",
                last->graph, s.submission, last->presented ? "" : "  not swapped");
        }
        else
        {
            ImGui::TextDisabled("No accepted scene yet");
        }
    }

    // 同一口径的用量与正额度才能形成比例. 条形长度截到满格, 原始数值保留超限量.
    static void Meter(const char *name, std::uint64_t used, std::uint64_t limit, const char *unit)
    {
        if (limit)
        {
            ImGui::Text("%s   %llu / %llu %s", name, used, limit, unit);
            const auto ratio = float(double(used) / double(limit));
            ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ratio >= 0.9f ? ImVec4{0.98f, 0.69f, 0.30f, 1.f} :
                                                                        ImVec4{0.23f, 0.73f, 0.81f, 1.f});
            ImGui::ProgressBar(std::min(1.f, ratio), {-1.f, 5.f}, "");
            ImGui::PopStyleColor();
        }
        else
        {
            ImGui::Text("%s   %llu %s / no positive limit", name, used, unit);
        }
    }

    // 图池和驻留取当前账本. 上传池只取已接受场景的快照, 单独显示其票据.
    static void DrawCapacity(const FrameStatistics &stats)
    {
        const auto &pool = stats.graphPool;
        Meter("Graph pool", pool.used.bytes, pool.limit.bytes, "logical B");
        ImGui::TextWrapped("Peak %llu B / %llu in flight / %llu retained (may overlap) / %llu denied",
                          pool.highWater.bytes, pool.inFlight.bytes, pool.retained.bytes, pool.rejected);
        const auto &gpu = stats.residencyBudget;
        Meter("Residency", gpu.charged.bytes, gpu.limit.bytes, "physical B");
        ImGui::Text("Peak %zu B / %zu retiring / round %llu", gpu.peak.bytes, gpu.retiring.bytes,
                    stats.residencySequence);
        if (gpu.pressure)
        {
            PanelUi::Issue(gpu.pressure->detail.View());
        }
        Meter("Pipeline cache", stats.shader.inCache, stats.shader.cacheLimit, "entries");
        Meter("Whole GPU timers", stats.wholeTimers.inFlight, stats.wholeTimers.capacity, "queries");
        Meter("Picking", stats.picks.inFlight, stats.picks.capacity, "readbacks");
        if (const auto &scene = stats.latestScene)
        {
            const auto &mapping = scene->uploadStorage;
            ImGui::Text("Accepted T%llu / peak %llu B", scene->source.submission, mapping.highWater);
            Meter("Upload pool", mapping.capacity, mapping.limit, "B");
        }
    }

    // 灯数和准备时间取被选作统计来源的 View. 下方的上传总数覆盖整图, 四块分箱再按工作集拆开.
    static void DrawWork(const FrameStatistics &stats)
    {
        const auto &frame = stats.latestScene;
        if (!frame)
        {
            ImGui::TextDisabled("No accepted scene. Current preparation is listed in Details.");
            return;
        }
        const auto &p = frame->preparation;
        const auto &main = p.views[p.views[0].accepted ? 0 : 1];
        ImGui::TextWrapped("%s   %u x %u   Lights %zu visible / %zu delivered   %zu passes   %zu surfaces",
            OpaquePathNames[std::size_t(frame->source.opaquePath)], frame->source.render.rect.extent.width,
            frame->source.render.rect.extent.height, main.visibleLights, frame->forward.lights, frame->livePasses,
            frame->forward.draws);
        ImGui::Text("Scene preparation %.3f ms / View %.3f ms (included)",
                    frame->cpu.scenePreparation * 1000, main.prepareSeconds * 1000);
        if (const auto &entry = frame->froxels)
        {
            // 只读该票据附带的 CPU 准备. 有构造耗时仍可能失败, 只有 Ready 才有格数和列表占用.
            const auto &g = entry->plan;
            ImGui::Text("CPU Froxel / T%llu / %s", frame->source.submission, Renderer::FroxelStatusName(entry->status));
            if (entry->deliveryFailure)
            {
                PanelUi::Issue(entry->deliveryFailure->View());
            }
            if (g.buildSeconds)
            {
                ImGui::Text("Froxel build %.3f ms (included)", *g.buildSeconds * 1000);
            }
            else
            {
                ImGui::TextDisabled("No binning work in this preparation");
            }
            if (g.fallbackLocalCount)
            {
                ImGui::Text("Full fallback per query  %zu local rows", *g.fallbackLocalCount);
            }
            else
            {
                ImGui::TextDisabled("Fallback work unknown");
            }
            if (entry->status == Renderer::FroxelStatus::Ready)
            {
                Meter("Overflow", g.overflowCellCount, g.cellCount, "cells");
                Meter("Finite list", g.indexCount, g.indexBudget, "indices");
            }
            else
            {
                ImGui::Text("Budget %u indices / list and overflow counts unavailable", g.indexBudget);
            }
        }
        else
        {
            ImGui::TextDisabled("No froxel request for this sample");
        }
        ImGui::SeparatorText("Graph transfers / includes UI");
        ImGui::TextWrapped("%llu native writes / %llu B   Upload chunks %llu new / %llu reused",
            frame->native.uploads, frame->native.uploadBytes, frame->native.uploadChunksAllocated,
            frame->native.uploadChunksReused);
        ImGui::Text("UI projection + vertices + indices  %zu B", p.uiGeometry.bytes);
        ImGui::TextWrapped("Prepared Forward %zu B   Live static %zu B / draw %zu B / View %zu B",
                           p.uploadDemand.bytes, p.staticUploads.bytes, p.drawUploads.bytes, p.viewUploads.bytes);
        constexpr const char *blocks[]{"Grid", "Headers", "Finite indices", "Global locals"};
        for (std::size_t i = 0; i < p.views.size(); ++i)
        {
            const auto &v = p.views[i];
            if (!v.accepted)
            {
                continue;
            }
            ImGui::Text("View %llu / subset of View writes", v.view.generation);
            std::size_t total = 0, useful = 0;
            for (std::size_t n = 0; n < p.froxelWrites[i].size(); ++n)
            {
                const auto &bytes = p.froxelWrites[i][n];
                if (bytes.written)
                {
                    Meter(blocks[n], bytes.useful, bytes.written, "B useful / written");
                }
                useful += bytes.useful;
                total += bytes.written;
            }
            ImGui::Text("Froxel %zu B useful / %zu B written (full bindings)", useful, total);
        }
    }

    // 读取层级当前实体及对象页已经选中的源槽. 仅请求展示用的灯行, 不发起选择或编辑动作.
    static void DrawSubject(const WorkspaceState &state, WorkspaceFrame &frame, const ObjectFields &fields,
                            const std::optional<Renderer::ViewportRequest> &request)
    {
        if (!state.scene || !state.selection || !state.view || !state.scene->Get(*state.selection))
        {
            ImGui::TextDisabled("Select a light or mesh in the scene.");
            return;
        }
        const auto id = *state.selection;
        const auto entity = state.scene->Get(id);
        ImGui::TextWrapped("%s   Scene %llu / entity %u:%llu",
                           PanelUi::Display(entity->record.properties.name).c_str(), id.scene.generation,
                           id.index, id.generation);
        if (entity->record.properties.light)
        {
            DrawSelectedLight(*state.scene, id, *state.view, *state.statistics, frame, request);
        }
        if (entity->model && entity->sourceNode && entity->sourceNode->mesh)
        {
            const auto &model = **entity->model;
            const auto slot = fields.SelectedSlot(id, model);
            if (slot < model.meshes[*entity->sourceNode->mesh].primitives.size())
            {
                ImGui::Text("Primitive %u / model revision %llu", slot, model.revision.value);
                DrawMaterialDelivery(*state.scene, *state.view, {id, model.asset, model.revision, slot});
                ImGui::TextDisabled("Pass times and transfers belong to the graph, not one instance.");
                return;
            }
        }
        if (!entity->record.properties.light)
        {
            ImGui::TextDisabled("No matching surface or light record");
        }
    }

    // 原始分项留在最后一页. 在窄栏中把切页收为一个组合框, 让图像和关键读数优先显示.
    bool DiagnosticsPanels::DrawPage(DiagnosticPanel panel, const WorkspaceState &state, WorkspaceFrame &frame,
                                     const ObjectFields *fields, const std::optional<Renderer::ViewportRequest> *request)
    {
        static constexpr std::array graphs{"Passes", "Resources", "Selection", "Details"};
        static constexpr std::array times{"History", "Lighting & uploads", "Details"};
        static constexpr std::array resources{"Capacity", "Uploads", "Shader", "Present", "Details"};
        using Labels = std::span<const char *const>;
        const Labels labels = panel == DiagnosticPanel::Graph ? Labels(graphs) :
                              panel == DiagnosticPanel::Statistics ? Labels(times) : Labels(resources);
        auto &page = m_Page[std::size_t(panel)];
        const auto priorPage = page;
        if (ImGui::GetContentRegionAvail().x < 32.f * ImGui::GetFontSize())
        {
            ImGui::SetNextItemWidth(-1.f);
            ImGui::Combo("##Inspect", &page, labels.data(), static_cast<int>(labels.size()));
        }
        else
        {
            for (int i = 0; i < static_cast<int>(labels.size()); ++i)
            {
                if (i)
                {
                    ImGui::SameLine();
                }
                if (i == page)
                {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_HeaderActive));
                }
                const bool pressed = ImGui::SmallButton(labels[i]);
                if (i == page)
                {
                    ImGui::PopStyleColor();
                }
                if (pressed)
                {
                    page = i;
                }
            }
        }
        if (priorPage != page && panel == DiagnosticPanel::Resources)
        {
            m_Locate = 0;
            m_Reveal = false;
        }
        DrawSources(state);
        if (page == static_cast<int>(labels.size()) - 1)
        {
            return false;
        }
        if (ImGui::GetContentRegionAvail().y <= 0.f)
        {
            return true;
        }
        ImGui::PushID(page);
        if (panel == DiagnosticPanel::Resources && m_Reveal)
        {
            ImGui::SetNextWindowScroll({0, 0});
        }
        if (ImGui::BeginChild("Overview", {}, ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar))
        {
            const auto &stats = *state.statistics;
            if (panel == DiagnosticPanel::Graph)
            {
                if (page == 2)
                {
                    DrawSubject(state, frame, *fields, *request);
                }
                else
                {
                    DrawGraph(stats, frame, page == 1);
                }
            }
            else if (panel == DiagnosticPanel::Statistics && page == 0)
            {
                DrawHistory(stats.history, frame);
            }
            else if (page == 1)
            {
                if (panel == DiagnosticPanel::Resources)
                {
                    DrawIssues(state, page);
                }
                DrawWork(stats);
            }
            else if (page == 0)
            {
                DrawCapacity(stats);
            }
            else
            {
                DrawIssues(state, page);
            }
        }
        ImGui::EndChild();
        ImGui::PopID();
        return true;
    }
}
