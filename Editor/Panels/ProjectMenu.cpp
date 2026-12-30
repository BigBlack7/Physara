#include "Workspace.hpp"

/// @file
/// @brief File 菜单内的项目和场景快捷入口. 显示使用路径预览, 所有动作携带原始路径.

#include <algorithm>
#include <string>

#include <imgui.h>
#include <imgui_internal.h>

#include "PanelUi.hpp"

namespace Physara::Editor::Detail
{
    // 统一用 UTF-8 和正斜杠显示及传递场景引用. 缺字转义只在绘制时应用.
    static std::string ProjectPathText(const std::filesystem::path &path)
    {
        const auto bytes = path.generic_u8string();
        return {reinterpret_cast<const char *>(bytes.data()), bytes.size()};
    }

    // 移除与重开使用独立控件. 以完整路径区分同名项, 可见文本截短时也保留原始选择目标.
    static bool RecentRow(const std::filesystem::path &path, bool current, bool enabled, bool &remove)
    {
        const auto text = ProjectPathText(path);
        ImGui::PushID(static_cast<int>(ImHashData(text.data(), text.size())));
        remove = ImGui::SmallButton("Remove");
        ImGui::SameLine();
        ImGui::BeginDisabled(!enabled);
        const bool chosen = PanelUi::SelectText(PanelUi::Display(text), current, ImGui::GetFrameHeight());
        ImGui::EndDisabled();
        ImGui::PopID();
        return chosen;
    }

    // MenuItem 可在松手时激活. 用鼠标实际位置判断按下所在的行, 不取键盘导航的高亮项.
    // 由独立 ID 持有左键到释放, 文件回执即使更换了 Scene, 新行也拿不到这次释放.
    void Workspace::BlockDisabledFilePress()
    {
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled | ImGuiHoveredFlags_NoNavOverride) &&
            ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        {
            ImGui::SetKeyOwner(ImGuiKey_MouseLeft, ImGui::GetID("##BlockedFilePress"),
                               ImGuiInputFlags_LockUntilRelease);
        }
    }

    void Workspace::DrawProjects(const WorkspaceState &state, WorkspaceFrame &frame)
    {
        const auto &project = state.assets->Root();
        const auto &root = project.Path();
        const float width = std::min(ImGui::GetFontSize() * 24.f, ImGui::GetMainViewport()->WorkSize.x * 0.65f);
        // 项目切换沿用 Open 的文件槽和输入资格, 还需等待当前手势或已登记的模态结束.
        const auto *reason = DisabledReason(ActionId::OpenScene, state);
        if (!reason && (HasFileDialog() || state.projectGesture))
        {
            reason = "Finish the current edit or file dialog first";
        }
        // 标题旁始终保留相同大小的提示位. 异步保存和恢复只更新标记与悬停内容.
        ImGui::TextDisabled("Current project");
        ImGui::SameLine();
        constexpr auto warning = "[!] Recent";
        if (state.recents && state.recents->Issue())
        {
            ImGui::TextUnformatted(warning);
            PanelUi::Tooltip(state.recents->Issue()->View());
        }
        else
        {
            ImGui::Dummy(ImGui::CalcTextSize(warning));
        }
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
        ImGui::TextUnformatted(PanelUi::Display(ProjectPathText(root)).c_str());
        ImGui::PopTextWrapPos();
        if (ImGui::MenuItem("Open Project...", nullptr, false, !reason))
        {
            frame.pickProject = true;
        }
        if (reason)
        {
            BlockDisabledFilePress();
            PanelUi::Tooltip(reason);
        }
        if (state.recents)
        {
            // 本轮只读列表. 在帧内复制选中的路径, 延后移除和重排, 避免遍历时使借用失效.
            const auto entries = state.recents->Entries();
            // 路径可用于重新选择项目. 只有两级目录身份都匹配, 才能把场景相对名交给当前文档.
            const auto current = std::ranges::find_if(entries, [&](const RecentProject &entry)
            {
                return entry.identity == project.Identity();
            });
            if (ImGui::BeginMenu("Recent Projects", !entries.empty() && !reason))
            {
                ImGui::Dummy({width + ImGui::GetFontSize() * 5.f, 0.f});
                for (const auto &entry : entries)
                {
                    bool remove{};
                    if (RecentRow(entry.root, entry.identity == project.Identity(), !reason, remove))
                    {
                        frame.recentProject = entry.root;
                    }
                    if (remove)
                    {
                        frame.removeRecent = RemoveRecent{entry.root, {}};
                    }
                }
                ImGui::EndMenu();
            }
            else if (entries.empty() || reason)
            {
                BlockDisabledFilePress();
            }
            // 最近场景只交给当前文档的 Open 流程, 由该流程核对未保存决定和实际文件.
            const bool hasScenes = current != entries.end() && !current->scenes.empty();
            if (ImGui::BeginMenu("Recent Scenes", hasScenes && !reason))
            {
                ImGui::Dummy({width + ImGui::GetFontSize() * 5.f, 0.f});
                for (const auto &scene : current->scenes)
                {
                    bool remove{};
                    if (RecentRow(scene, state.document->path == scene, !reason, remove))
                    {
                        m_Documents.RequestSelected(ProjectPathText(scene), *state.document, frame);
                    }
                    if (remove)
                    {
                        frame.removeRecent = RemoveRecent{current->root, scene};
                    }
                }
                ImGui::EndMenu();
            }
            else if (!hasScenes || reason)
            {
                BlockDisabledFilePress();
            }
        }
        ImGui::Separator();
    }
}
