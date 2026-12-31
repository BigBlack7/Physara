#include "DocumentPanel.hpp"

/// @file
/// @brief 保存目标的输入, 确认与失败恢复. 只交出当次决定, 不在 UI 线程探测或写入文件.

#include <algorithm>
#include <exception>
#include <string_view>
#include <utility>

#include <imgui.h>
#include <imgui_internal.h>

#include "PanelUi.hpp"
#include "Workspace.hpp"

namespace Physara::Editor::Detail
{
    static constexpr std::string_view SceneSuffix = ".scene.json";

    // 保留 UTF-8 原文和统一的正斜杠. 只有绘制时才由 Display 转义缺字.
    static std::string PathText(const std::filesystem::path &path)
    {
        const auto utf8 = path.generic_u8string();
        return {reinterpret_cast<const char *>(utf8.data()), utf8.size()};
    }

    // 受控路径少于 32768 个 UTF-16 单元. 仅命名时分配, 单行控件另留一个越界码点和结束符.
    DocumentPanel::SaveDraft::SaveDraft(const std::optional<std::filesystem::path> &current)
        : directory(current ? current->parent_path() : std::filesystem::path("Assets/Scenes")),
          name(1024 + 5), path(3 * 32768 + 5)
    {
        const auto original = current ? PathText(*current) : "Assets/Scenes/";
        std::copy(original.begin(), original.end(), path.begin());
        if (current)
        {
            // 预填完整文件名, 避免将原有多段后缀误解释成另一个文件.
            const auto leaf = PathText(current->filename());
            if (leaf.size() <= name.size() - 5)
            {
                std::copy(leaf.begin(), leaf.end(), name.begin());
            }
            else
            {
                manual = true;
            }
        }
    }

    // 手输完整路径沿用严格解析. 只有作品名可以补全后缀, 反复预览不改写输入框.
    std::optional<Core::BoundedText> DocumentPanel::SaveDraft::Resolve(std::string &result) const
    try
    {
        const auto &buffer = manual ? path : name;
        const std::string_view input(buffer.data());
        // 整次粘贴被拒时缓冲区仍可能是合法旧值. 两个框各自保留拒绝状态, 切换入口不会解除它.
        if ((manual ? pathRejected : nameRejected) || input.size() > buffer.size() - 5)
        {
            return Core::BoundedText("Use one complete line within the field limit.");
        }
        std::string text(input);
        if (!manual)
        {
            if (input.empty() || input == SceneSuffix || input.find_first_of("/\\") != std::string_view::npos)
            {
                return Core::BoundedText("Enter a scene name without a folder.");
            }
            if (!input.ends_with(SceneSuffix))
            {
                auto tail = text.substr(text.size() - std::min(text.size(), SceneSuffix.size()));
                for (auto &ch : tail)
                {
                    if (ch >= 'A' && ch <= 'Z')
                    {
                        ch = char(ch - 'A' + 'a');
                    }
                }
                if (tail == SceneSuffix)
                {
                    return Core::BoundedText("Use the lowercase .scene.json suffix or omit it.");
                }
                if (input.back() == ' ' || input.back() == '.')
                {
                    return Core::BoundedText("The scene name cannot end in a space or period.");
                }
                text += SceneSuffix;
            }
        }
        std::filesystem::path file(std::u8string_view(reinterpret_cast<const char8_t *>(text.data()), text.size()));
        if (!manual && (file.has_root_path() || file.has_parent_path()))
        {
            return Core::BoundedText("Choose the folder separately.");
        }
        const auto parsed = SceneDocumentPath::Parse(manual ? file : directory / file);
        if (const auto *error = std::get_if<Core::ResourceFailure>(&parsed))
        {
            return error->description;
        }
        result = PathText(std::get<SceneDocumentPath>(parsed).Relative());
        return std::nullopt;
    }
    catch (const std::exception &)
    {
        return Core::BoundedText("Cannot represent the complete scene path.");
    }

    // 文件槽只在实际受理后有编号. 同步拒因随本次草稿保存, 不查询上次操作的遗留错误.
    void DocumentPanel::SaveSubmitted(std::uint64_t operation, const std::optional<Core::BoundedText> &error) noexcept
    {
        if (m_Pending)
        {
            m_Pending->operation = error ? 0 : operation;
            m_Pending->rejected = error;
        }
    }

    // 只有本次保存失败才恢复. 成功后被拒的跟进, 取消和迟到回执都不应再次打开保存步骤.
    void DocumentPanel::RestoreFailure(const WorkspaceState &state, const WorkspaceFrame &frame)
    {
        if (!m_Pending)
        {
            return;
        }
        auto &pending = *m_Pending;
        const auto *doc = state.document;
        if (!doc || doc->version.scene != pending.version.scene ||
            (pending.operation && doc->activity.id != pending.operation))
        {
            m_Pending.reset();
            return;
        }
        if (pending.operation && doc->operation == pending.operation)
        {
            return;
        }
        // 保存成功后跟进 Open 会取得新号. 跟进未能启动时仍是保存号, 要用 continuationDeclined 区分.
        const auto &error = pending.operation ? doc->lastFailure : pending.rejected;
        if (!error || (pending.operation && (doc->activity.cancelled || doc->activity.continuationDeclined)))
        {
            m_Pending.reset();
            return;
        }
        if (pending.deferred || !state.allowActions)
        {
            return;
        }
        if (m_Action || frame.file || frame.pickProject || frame.recentProject || state.gizmoActive ||
            state.navigating || state.projectGesture || ImGui::IsAnyItemActive() || ImGui::GetIO().WantTextInput ||
            ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel))
        {
            pending.deferred = true;
            return;
        }
        Open(pending.version.scene, "");
        m_Action = pending.action;
        m_Project = std::move(pending.project);
        m_ChosenScene = std::move(pending.chosen);
        // 还原提交时看到的版本, 让 DrawDialog 能发现等待期间的编辑并撤销失效的覆盖选择.
        m_ConfirmVersion = pending.version;
        m_ConfirmVersionChanged = false;
        m_Save = std::move(pending.draft);
        m_Reason = error;
        if (m_Save)
        {
            m_Save->focus = true;
            m_Save->overwrite = pending.operation && doc->activity.needsOverwrite ? pending.operation : 0;
        }
        m_Pending.reset();
    }

    // 同一份目标交给三种不同的后续动作. 打开目标和保存路径独立, 已命名文档先保存时由会话取当前路径.
    void DocumentPanel::SubmitSave(WorkspaceFrame &frame)
    {
        const auto target = m_Save ? m_Save->target : std::string{};
        if (m_Project)
        {
            frame.project.emplace(ProjectDecision{*m_Project, m_ConfirmVersion, target});
        }
        else if (HasWindowClose())
        {
            frame.windowClose = WindowCloseIntent{m_ConfirmVersion, target};
        }
        else
        {
            const auto action = std::get<SceneFileAction>(*m_Action);
            if (action == SceneFileAction::SaveAs)
            {
                frame.file = FileIntent{m_ConfirmVersion, action, ReplaceDecision::None, target};
            }
            else
            {
                frame.file = FileIntent{m_ConfirmVersion, action, ReplaceDecision::Save,
                                        m_ChosenScene.value_or(m_Path.data()), target};
            }
        }
        frame.saveDecision = m_Save ? m_Save->overwrite : 0;
        m_Pending.emplace(SaveAttempt{*m_Action, m_ConfirmVersion, std::move(m_Project),
                                      std::move(m_ChosenScene), std::move(m_Save)});
        m_Save.reset();
    }

    // 独立选目录, 不借用 Assets 的导航状态. 目录记录可截断, 不据此判断同名文件是否存在.
    void DocumentPanel::DrawDirectory(const WorkspaceState &state, WorkspaceFrame &frame)
    {
        auto &draft = *m_Save;
        if (!state.assets || !state.assetBrowser)
        {
            ImGui::TextDisabled("Catalog unavailable. Use Enter path.");
            return;
        }
        frame.catalogNeeded = true;
        const auto catalog = state.assets->Catalog();
        const auto *scenes = catalog.published ? &catalog.published->scenes : nullptr;
        const bool scanning = catalog.state == Asset::AssetState::Loading;
        const auto refresh = scanning ? "Scanning..." : "Refresh";
        const float gap = ImGui::GetStyle().ItemSpacing.x;
        const float width = 7.f * ImGui::GetFontSize();
        ImGui::SetNextItemWidth(std::max(1.f, ImGui::GetContentRegionAvail().x - width - gap));
        if (ImGui::BeginCombo("##Directory", nullptr))
        {
            if (scenes)
            {
                ImGuiListClipper clip;
                clip.Begin(static_cast<int>(scenes->directories.size()));
                while (clip.Step())
                {
                    for (int i = clip.DisplayStart; i < clip.DisplayEnd; ++i)
                    {
                        const auto &dir = scenes->directories[i];
                        const auto text = PathText(dir);
                        ImGui::PushID(static_cast<int>(ImHashData(text.data(), text.size())));
                        if (PanelUi::SelectText(PanelUi::Display(text), dir == draft.directory))
                        {
                            draft.directory = dir;
                            m_Reason.reset();
                            draft.focus = true;
                        }
                        ImGui::PopID();
                    }
                }
            }
            if (!scenes || scenes->directories.empty())
            {
                ImGui::TextDisabled("No folders listed");
            }
            ImGui::EndCombo();
        }
        PanelUi::ComboPreview(PanelUi::Display(PathText(draft.directory)));
        ImGui::SameLine();
        ImGui::BeginDisabled(scanning);
        if (ImGui::Button(refresh, {width, 0}))
        {
            frame.asset = AssetBrowserIntent{AssetBrowserAction::RefreshCatalog, m_Scene, {}};
        }
        ImGui::EndDisabled();
        // 扫描可能在按住 Save 时完成. 提示预留两行, 展开查看完整原因也不移动字段和按钮.
        // 预览子窗口按模态窗口复用. 展开按钮仍在步骤的 ID 栈内, 换步后由 Report 收起原详情.
        const auto slot = ImHashStr("##SceneDirectoryStatus", 0, ImGui::GetCurrentWindow()->ID);
        const PanelUi::Report report("Scene directory status", 2, slot);
        if (catalog.failure || state.assetBrowser->Issue())
        {
            PanelUi::Issue(catalog.failure ? catalog.failure->description.View() : state.assetBrowser->Issue()->View());
        }
        else if (catalog.state == Asset::AssetState::Cancelled)
        {
            ImGui::TextWrapped("Scan cancelled. Refresh to try again.");
        }
        else if (scenes && (scenes->issue || scenes->directoriesTruncated))
        {
            PanelUi::Issue("Partial directory list. Refresh or enter a full project-relative path.", true);
        }
        else if (scenes && std::ranges::find(scenes->directories, draft.directory) == scenes->directories.end())
        {
            PanelUi::Issue("Folder not found. Choose an existing folder or refresh.", true);
        }
        else
        {
            ImGui::TextDisabled(scanning || !scenes ? "Scanning folders..." : "Folder list ready");
        }
    }

    // 命名步骤从活动输入框取得 Enter. 覆盖步骤只画固定目标和操作按钮, 鼠标另检查多击序号.
    void DocumentPanel::DrawSave(const WorkspaceState &state, WorkspaceFrame &frame, bool allowActions,
                                 bool allowReturn)
    {
        auto &draft = *m_Save;
        const bool overwrite = draft.overwrite != 0;
        const bool busy = state.document->operation || state.navigating || state.gizmoActive;
        bool enter = false;
        std::optional<Core::BoundedText> invalid;
        ImGui::BeginDisabled(!allowActions || busy);
        if (!overwrite)
        {
            const bool manual = draft.manual;
            const bool switchMode = ImGui::Button(manual ? "Choose folder" : "Enter path");
            if (!manual)
            {
                ImGui::TextUnformatted("Folder");
                DrawDirectory(state, frame);
            }
            ImGui::TextUnformatted(manual ? "Project-relative path" : "Scene name");
            if (draft.focus && allowActions && !busy &&
                !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId))
            {
                ImGui::SetKeyboardFocusHere();
                draft.focus = false;
            }
            ImGui::SetNextItemWidth(-1.f);
            enter = PanelUi::InputLine(manual ? "##SavePath" : "##Name",
                manual ? "Assets/Scenes/Example.scene.json" : "Example",
                manual ? draft.path : draft.name, manual ? draft.pathRejected : draft.nameRejected);
            if (ImGui::IsItemEdited())
            {
                m_Reason.reset();
            }
            draft.target.clear();
            invalid = draft.Resolve(draft.target);
            enter = enter && (ImGui::IsKeyPressed(ImGuiKey_Enter, false) ||
                              ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false));
            if (switchMode)
            {
                // 当帧仍展示原输入与预览, 下轮才启用另一种目标, 不沿用同批 Enter.
                draft.manual = !manual;
                draft.focus = true;
                m_Reason.reset();
                allowActions = false;
                ++m_Epoch;
            }
        }
        if (state.assets)
        {
            ImGui::TextUnformatted("Project");
            ImGui::TextUnformatted(PanelUi::Display(PathText(state.assets->Root().Path())).c_str());
        }
        ImGui::TextUnformatted(overwrite ? "Overwrite this file?" : "Save to");
        ImGui::TextUnformatted(draft.target.empty() ? "-" : PanelUi::Display(draft.target).c_str());
        if (m_Reason)
        {
            PanelUi::Issue(PanelUi::Display(m_Reason->View()), overwrite);
        }
        const auto *action = std::get_if<SceneFileAction>(&*m_Action);
        const char *label = overwrite ? "Overwrite" : HasWindowClose() ? "Save and Close" :
            action && *action == SceneFileAction::SaveAs ? "Save" : "Save and Continue";
        // 完整目标参与按钮身份. 用原始字节计算, 避免文件名中的 ### 被当成 ImGui 标签分隔符.
        // 输入框的 Enter 和按钮都要核对当前步骤的交换回执. 覆盖另由文档服务复核冲突号和版本.
        ImGui::PushID(static_cast<int>(ImHashData(draft.target.data(), draft.target.size())));
        ImGui::BeginDisabled(!allowActions);
        if (m_StepInput.Button(label) || (enter && allowActions && !busy && m_StepInput.Presented()))
        {
            if (invalid)
            {
                m_Reason = invalid;
            }
            else if (!overwrite || ImGui::GetIO().MouseClickedLastCount[0] < 2 ||
                     !ImGui::IsMouseReleased(ImGuiMouseButton_Left))
            {
                SubmitSave(frame);
            }
        }
        ImGui::EndDisabled();
        ImGui::PopID();
        ImGui::EndDisabled();
        if (overwrite && !frame.saveDecision)
        {
            // 返回只交还本次冲突号, 保留原始输入和跟进目标. 新步骤重新核对输入, 不沿用覆盖资格.
            ImGui::SameLine();
            ImGui::BeginDisabled(!allowReturn || busy);
            if (ImGui::Button("Edit name"))
            {
                frame.dismissOverwrite = std::exchange(draft.overwrite, 0);
                m_Reason.reset();
                ++m_Epoch;
            }
            ImGui::EndDisabled();
        }
    }
}
