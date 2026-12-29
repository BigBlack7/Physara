#include "Panels.hpp"

/// @file
/// @brief 展示实际操作的有界回执. 定位只改变诊断页, 原始文本和首错不从日志反查.

#include <string>
#include <string_view>

#include <imgui.h>

#include "Panels/Workspace.hpp"

namespace Physara::Editor::Detail
{
    static void Paragraph(std::string_view text)
    {
        ImGui::PushTextWrapPos(0.f);
        ImGui::TextUnformatted(text.data(), text.data() + text.size());
        ImGui::PopTextWrapPos();
    }

    // 只接受由 string 或 BoundedText 持有的完整零结尾视图. ImGui 写入回调没有成功返回值,
    // 在平台复用读回缓冲前逐字比较. 核对一致只证明留存部分已写入, 截断标记另行报告.
    static const char *CopyMessage(std::string_view text, bool partial)
    {
        const auto &platform = ImGui::GetPlatformIO();
        if (!platform.Platform_SetClipboardTextFn || !platform.Platform_GetClipboardTextFn)
        {
            return "Clipboard unavailable";
        }
        ImGui::SetClipboardText(text.data());
        const auto *read = ImGui::GetClipboardText();
        return !read || text != read ? "Could not confirm copy" : partial ? "Copied retained text only" : "Copied";
    }

    // 显式定位只消费一次滚动请求. 记录号继续用于区分原问题和后继问题, 复制反馈也绑定这一编号.
    void DiagnosticsPanels::DrawIssues(const WorkspaceState &state, int page)
    {
        const auto &stats = *state.statistics;
        const auto &item = page == 1 ? stats.uploadIssue : page == 2 ? stats.shaderIssue : stats.presentIssue;
        m_Reveal = false;
        if (m_Locate && (!item || item->id != m_Locate))
        {
            ImGui::TextWrapped("Requested record #%llu expired. Latest record shown separately.", m_Locate);
        }
        if (page == 2)
        {
            using enum Renderer::ShaderPreparationState;
            const auto &status = stats.shader;
            ImGui::TextWrapped("Active %llu  /  Request %llu  %s   /   %zu of %zu preparation steps",
                status.active, status.request, status.state == Failed ? "Failed" :
                status.state == Active ? "Ready" : "Pending", status.started, status.budget);
            if (status.state == Pending && status.reason)
            {
                Paragraph(status.reason->View());
            }
        }
        if (item)
        {
            const auto &r = *item;
            ImGui::PushID(static_cast<int>(r.id));
            ImGui::PushID(static_cast<int>(r.id >> 32));
            const bool retry = page == 2 && r.Current() &&
                               stats.shader.state == Renderer::ShaderPreparationState::Pending;
            const char *label = r.withdrawn ? "Outside plan / unconfirmed" : retry ? "Previous failure" :
                r.stopped ? "Stopped" : r.superseded ? "Superseded" :
                r.recoveredTicket ? "Recovered" : r.reduced ? "Reduced candidate" :
                r.resolvedGeneration ? "Ready / image unconfirmed" : r.waiting ? "Waiting" : "Failure";
            // 首行供直接阅读. 展开和复制使用同一份未经过排版的正文, 原生失败可只有摘要.
            const auto text = r.report ? std::string_view(r.report->text) : r.reason.View();
            const bool truncated = r.report ? r.report->truncated : r.reason.WasTruncated();
            if (ImGui::SmallButton(truncated ? "Copy retained" : "Copy details"))
            {
                m_Copied = r.id;
                m_CopyResult = CopyMessage(text, truncated);
            }
            ImGui::SameLine();
            ImGui::TextColored(r.Current() ? ImVec4{1.f, 0.64f, 0.45f, 1.f} : ImVec4{0.55f, 0.79f, 0.85f, 1.f},
                               "%s #%llu   %s", label, r.id, m_Copied == r.id ? m_CopyResult : "");
            if (truncated)
            {
                ImGui::TextWrapped("Truncated by source or retention limit");
            }
            Paragraph(r.report ? r.report->firstError.View() : r.reason.View());
            if (page == 2)
            {
                if (const auto *program = Shader::FindProductProgram(r.shaderKey.role))
                {
                    ImGui::TextWrapped("%.*s / role %u", static_cast<int>(program->name.size()),
                                       program->name.data(), static_cast<unsigned>(program->key.role));
                }
                constexpr const char *stages[]{"Source", "Bindings", "Candidate", "Active program", "Startup"};
                ImGui::Text("%s", stages[std::size_t(r.shaderKey.stage)]);
                if (r.shaderKey.variant)
                {
                    ImGui::SameLine();
                    ImGui::Text("/ variant %zu", *r.shaderKey.variant);
                }
                ImGui::TextWrapped("Failed request %llu / active at failure %llu", r.request, r.active);
                if (r.resolvedGeneration)
                {
                    ImGui::Text("Ready request %llu / generation %llu", r.resolvedRequest, r.resolvedGeneration);
                }
            }
            ImGui::Text("Round %llu", r.origin.sequence);
            if (r.subject.view.generation)
            {
                ImGui::TextWrapped("Scene %llu r%llu / View %llu", r.subject.scene.generation, r.subject.content,
                                   r.subject.view.generation);
            }
            else
            {
                ImGui::TextDisabled("No View associated");
            }
            if (r.origin.attempt)
            {
                ImGui::Text("Attempt %llu", r.origin.attempt);
            }
            if (r.origin.generation)
            {
                ImGui::Text("Graph %llu", r.origin.generation);
            }
            else
            {
                ImGui::TextDisabled("No graph for this report");
            }
            if (page == 1)
            {
                constexpr const char *targets[]{"Unknown", "UI only", "Placeholder", "Old color", "Test", "Scene"};
                ImGui::Text("Target %s%s", targets[std::size_t(r.upload.image)], r.upload.preview ? " + preview" : "");
                if (r.upload.offscreen)
                {
                    ImGui::Text("Offscreen View %llu", r.upload.offscreen->view.generation);
                }
            }
            if (r.ticket)
            {
                ImGui::Text("Original ticket %llu", r.ticket);
            }
            else
            {
                ImGui::TextDisabled("No submission for this operation");
            }
            if (r.storage)
            {
                ImGui::TextWrapped("Upload chunk %llu B / pool %llu of %llu B, %llu B available",
                    r.chunk, r.storage->capacity, r.storage->limit, r.storage->available);
            }
            if (r.nativeResult)
            {
                ImGui::Text("Native result %d", *r.nativeResult);
            }
            if (r.additional)
            {
                Paragraph(r.additional->View());
            }
            if (r.recoveredTicket)
            {
                ImGui::Text("Recovered on T%llu", r.recoveredTicket);
            }
            if (r.report && ImGui::TreeNode("Compiler output"))
            {
                Paragraph(text);
                ImGui::TreePop();
            }
            ImGui::PopID();
            ImGui::PopID();
            ImGui::Separator();
        }
        else
        {
            ImGui::TextDisabled("No problem retained for this operation");
        }
        if (page == 2 && stats.latestScene)
        {
            const auto &s = stats.latestScene->source;
            ImGui::Text("Last accepted scene T%llu / shader %llu", s.submission, s.shaderGeneration);
            ImGui::TextWrapped("Session totals  CPU build %.3f ms / native preparation %.3f ms",
                               stats.shaderCpu.buildSeconds * 1000, stats.shader.nativeSeconds * 1000);
        }
        if (page == 3 && stats.latestPresent)
        {
            const auto &p = *stats.latestPresent;
            ImGui::TextWrapped("Last exchange call T%llu / %s / %.3f ms", p.ticket,
                               p.swapped ? "swapped" : "not swapped", p.presentWaitSeconds * 1000);
        }
    }
}
