#include "Panels.hpp"

/// @file
/// @brief 以编译时的身份和实际内容交集浏览一次图采样. 行号只在锁定的同一份快照内有效.

#include <algorithm>
#include <cstdio>
#include <type_traits>
#include <variant>

#include <imgui.h>

#include "Panels/Workspace.hpp"

namespace Physara::Editor::Detail
{
    static void DrawRange(const Renderer::TextureRange &texture)
    {
        ImGui::Text("aspect %u / mip %u +%u / layer %u +%u", unsigned(texture.aspect),
                    texture.firstMip, texture.mipCount, texture.firstLayer, texture.layerCount);
    }

    static void DrawRange(const RHI::BufferRange &bytes)
    {
        ImGui::Text("bytes %llu +%llu", bytes.byteOffset, bytes.byteSize);
    }

    // 空端点使用导入或出口名称. 声明存在但超出行限时仍显示原序号, 不猜测同名 Pass.
    static const char *PassName(const GraphDetails &sample, std::optional<std::size_t> pass,
                                const char *boundary, char (&name)[128])
    {
        if (!pass)
        {
            return boundary;
        }
        const auto it = std::ranges::find(sample.passes, *pass, &GraphDetails::Pass::declaration);
        std::snprintf(name, sizeof(name), "P%zu %s", *pass,
                      it == sample.passes.end() ? "outside sample" : it->label.data());
        return name;
    }

    // 写入版本和所读版本可不同. 同一 Pass 通过 Load 同时出现在两条边上.
    static void DrawLinks(const GraphDetails &sample, std::optional<std::size_t> pass,
                          const GraphDetails::Resource *resource)
    {
        bool found = false;
        for (const auto &edge : sample.contributions)
        {
            if (resource ? (edge.texture != resource->texture || edge.index != resource->index) :
                           (edge.producer != pass && edge.consumer != pass))
            {
                continue;
            }
            found = true;
            char producer[128], consumer[128];
            const auto *from = PassName(sample, edge.producer, "Import", producer);
            const auto *to = PassName(sample, edge.consumer, "Export", consumer);
            ImGui::TextColored({0.36f, 0.85f, 0.89f, 1.f}, "%s > %c%u v%u -> v%u > %s",
                               from, edge.texture ? 'T' : 'B', edge.index, edge.written, edge.read, to);
            std::visit([](const auto &range) { DrawRange(range); }, edge.range);
        }
        if (!found)
        {
            ImGui::TextDisabled("%s", sample.truncated ? "Connections unknown - partial sample" :
                                                       "No live content edge in this sample");
        }
    }

    /// @brief 每个用途保留声明的用途和版本. 点击可在资源和 Pass 之间跳转, 不靠标签匹配.
    static void DrawUses(const GraphDetails &sample, const GraphDetails::Pass *pass,
                         const GraphDetails::Resource *resource, std::size_t &next, bool &jump)
    {
        constexpr const char *names[]{"Sample", "Read", "Vertex", "Index", "Indirect", "Constant", "Copy from",
            "Copy to", "Color", "Depth", "Depth read", "Storage read", "Storage write", "Update"};
        for (std::size_t i = 0; i < sample.uses.size(); ++i)
        {
            const auto &row = sample.uses[i];
            if (pass && pass->declaration != row.pass)
            {
                continue;
            }
            std::visit([&](const auto &use)
            {
                constexpr bool texture = std::is_same_v<std::decay_t<decltype(use)>, Renderer::TextureUse>;
                const auto id = use.access.resource;
                if (resource && (resource->texture != texture || resource->index != id.Identity().index))
                {
                    return;
                }
                const auto item = std::ranges::find_if(sample.resources, [&](const auto &r)
                {
                    return r.texture == texture && r.index == id.Identity().index;
                });
                const auto writer = std::ranges::find(sample.passes, row.pass, &GraphDetails::Pass::declaration);
                const bool available = item != sample.resources.end() && writer != sample.passes.end();
                char label[224];
                std::snprintf(label, sizeof(label), "%s %c%u v%u   %s   P%zu   %s", use.write ? "Write" : "Read",
                              texture ? 'T' : 'B', id.Identity().index, id.version,
                              names[std::size_t(use.access.usage)], row.pass, !available ? "Outside sample" :
                              pass ? item->label.data() : writer->label.data());
                ImGui::PushID(static_cast<int>(i));
                ImGui::BeginDisabled(!available);
                if (ImGui::Selectable(label) && available)
                {
                    next = pass ? std::size_t(item - sample.resources.begin()) :
                                  std::size_t(writer - sample.passes.begin());
                    jump = true;
                }
                ImGui::EndDisabled();
                if constexpr (texture)
                {
                    if (use.write && use.write->ops.load == Renderer::LoadOp::Load)
                    {
                        ImGui::Text("Load v%u", use.write->previous.version);
                        ImGui::SameLine();
                    }
                }
                DrawRange(use.access.range);
                ImGui::PopID();
            }, row.declaration);
        }
    }

    // 先选明细来源, 再在可见区域内登记采样. 持有的是自持值快照, 图本身可以正常退休.
    void DiagnosticsPanels::DrawGraph(const FrameStatistics &stats, WorkspaceFrame &frame, bool resources)
    {
        bool held = bool(m_Held);
        if (ImGui::Checkbox("Hold", &held))
        {
            m_Held = held ? (m_SceneSample ? stats.sampledScene : stats.graphDetails) : nullptr;
        }
        ImGui::SameLine();
        if (ImGui::Checkbox("Last sampled scene", &m_SceneSample))
        {
            m_Held.reset();
        }
        const auto &sample = m_Held ? m_Held : m_SceneSample ? stats.sampledScene : stats.graphDetails;
        // 两个页共享同一批. 解锁或换源时同时清除两页位置和待执行的跳转.
        if (!m_Held || m_Held->generation != m_SelectionGraph)
        {
            m_Pass = m_Resource = 0;
            m_Follow = false;
        }
        m_SelectionGraph = sample ? sample->generation : 0;
        if (stats.graphDetailsUnavailable)
        {
            ImGui::SameLine();
            ImGui::TextColored({1.f, 0.65f, 0.34f, 1.f}, "Capture failed");
        }
        const float em = ImGui::GetFontSize();
        auto size = ImGui::GetContentRegionAvail();
        if (size.y <= 0.f || size.x <= 0.f || !ImGui::IsRectVisible(size))
        {
            return;
        }
        frame.diagnostics.graph |= !m_Held;
        if (!sample)
        {
            ImGui::TextWrapped("No detail captured yet. Show this page during a matching frame.");
            return;
        }
        const auto &graph = *sample;
        const bool latest = stats.latestGraph && stats.latestGraph->generation == graph.generation;
        const bool scene = stats.latestScene && stats.latestScene->graph == graph.generation;
        if (size.x >= 49.f * em && !stats.graphDetailsUnavailable)
        {
            ImGui::SameLine();
        }
        ImGui::Text("%s G%llu %s / %s %llu%s%s", latest ? "Latest" : "Sample", graph.generation,
                    graph.main ? "Main" : graph.offscreen ? "Offscreen" : graph.safeUi ? "Safe UI" :
                    graph.accepted ? "UI / no scene" : "No published scene",
                    graph.accepted ? "ticket" : graph.ticket ? "prefix" : "unsubmitted", graph.ticket,
                    graph.truncated ? " PARTIAL" : "", scene ? "" : " (older / other)");
        if (ImGui::GetContentRegionAvail().y < 1.f)
        {
            return;
        }
        ImGui::PushID(resources ? "Resources" : "Passes");
        const auto count = resources ? graph.resources.size() : graph.passes.size();
        auto &selected = resources ? m_Resource : m_Pass;
        if (selected >= count)
        {
            selected = 0;
        }
        const float width = std::min(23.f * em, 0.38f * size.x);
        if (m_Follow)
        {
            const float pitch = ImGui::GetTextLineHeightWithSpacing();
            ImGui::SetNextWindowScroll({0.f, float(selected) * pitch});
        }
        if (ImGui::BeginChild("Items", {width, 0.f}, ImGuiChildFlags_Borders))
        {
            ImGui::PushID(&graph);
            ImGuiListClipper clipper;
            clipper.Begin(static_cast<int>(count));
            while (clipper.Step())
            {
                for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i)
                {
                    const auto n = std::size_t(i);
                    char label[160];
                    if (resources)
                    {
                        const auto &r = graph.resources[n];
                        std::snprintf(label, sizeof(label), "%c%zu  %s", r.texture ? 'T' : 'B', r.index, r.label.data());
                    }
                    else
                    {
                        const auto &p = graph.passes[n];
                        std::snprintf(label, sizeof(label), "%sP%zu  %s", p.order ? "" : "Cut ", p.declaration, p.label.data());
                    }
                    ImGui::PushID(i);
                    if (ImGui::Selectable(label, n == selected))
                    {
                        m_Follow = true;
                        selected = n;
                        m_Held = sample;
                    }
                    if (ImGui::IsItemActivated())
                    {
                        m_Held = sample;
                    }
                    ImGui::PopID();
                }
            }
            ImGui::PopID();
        }
        ImGui::EndChild();
        ImGui::SameLine();
        bool jump = false;
        if (m_Follow)
        {
            ImGui::SetNextWindowScroll({0.f, 0.f});
            m_Follow = false;
        }
        ImGui::PushID("Connections");
        if (ImGui::BeginChild(resources ? "Resource" : "Pass", {}, ImGuiChildFlags_Borders,
                              ImGuiWindowFlags_HorizontalScrollbar) && count)
        {
            ImGui::PushID(&graph);
            ImGui::PushID(static_cast<int>(selected));
            const auto *pass = resources ? nullptr : &graph.passes[selected];
            const auto *resource = resources ? &graph.resources[selected] : nullptr;
            if (pass)
            {
                ImGui::Text("P%zu  %s", pass->declaration, pass->label.data());
                ImGui::SameLine();
                if (pass->order)
                {
                    ImGui::TextDisabled("/ order %zu", *pass->order);
                }
                else
                {
                    ImGui::TextDisabled("Culled - no execution");
                }
            }
            else
            {
                const auto &r = *resource;
                ImGui::Text("%s / uses %zu - %zu", r.label.data(), r.firstUse, r.lastUse);
                if (r.slot)
                {
                    ImGui::Text("Physical slot %zu", *r.slot);
                }
                else
                {
                    ImGui::TextDisabled("Imported storage");
                }
            }
            if (resource || pass->order)
            {
                const auto first = resource ? resource->firstUse : *pass->order;
                const auto last = resource ? resource->lastUse : *pass->order;
                const auto pos = ImGui::GetCursorScreenPos();
                const float step = std::max(1.f, size.x - width - 2.f * em) / float(graph.liveCount + 1);
                ImGui::GetWindowDrawList()->AddRectFilled({pos.x + step * float(first), pos.y},
                    {pos.x + step * float(last + 1), pos.y + 4.f}, IM_COL32(65, 184, 205, 255));
                ImGui::Dummy({0.f, 4.f});
            }
            ImGui::SeparatorText("Content / producer to consumer");
            DrawLinks(graph, pass ? std::optional(pass->declaration) : std::nullopt, resource);
            ImGui::SeparatorText(resources ? "Go to pass" : "Go to resource");
            DrawUses(graph, pass, resource, resources ? m_Pass : m_Resource, jump);
            ImGui::PopID();
            ImGui::PopID();
            if (ImGui::IsWindowHovered() && ImGui::IsMouseDown(ImGuiMouseButton_Left))
            {
                m_Held = sample;
            }
        }
        ImGui::EndChild();
        ImGui::PopID();
        ImGui::PopID();
        // 右栏只产生下一页的索引. 两栏绘制结束后再切页, 避免用新页的索引读取本页数据.
        if (jump)
        {
            m_Held = sample;
            m_Follow = true;
            m_Page[std::size_t(DiagnosticPanel::Graph)] = resources ? 0 : 1;
        }
    }
}
