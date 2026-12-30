#include "DocumentPanel.hpp"

/// @file
/// @brief 将 File 动作和窗口关闭请求转为路径输入与处置选择.
/// DrawDialog 只向当轮工作区交回自持值. 操作进度由工作区统一展示.

#include <algorithm>
#include <cstring>

#include <imgui.h>
#include <imgui_internal.h>

#include "PanelUi.hpp"
#include "Workspace.hpp"

namespace Physara::Editor::Detail
{
    // 同一编辑窗口复用固定大小输入草稿. 新操作建立全新的正文和文档身份.
    void DocumentPanel::Open(Scene::SceneId scene, const char *initialPath)
    {
        m_Project.reset();
        m_ChosenScene.reset();
        m_Choosing = false;
        m_ChooserPopup = false;
        m_Chooser = {};
        m_Scene = scene;
        std::fill(m_Path.begin(), m_Path.end(), '\0');
        std::fill(m_SavePath.begin(), m_SavePath.end(), '\0');
        std::fill(m_SourceScene.begin(), m_SourceScene.end(), '\0');
        std::copy_n(initialPath, std::strlen(initialPath), m_Path.begin());
        constexpr char defaultSave[] = "Assets/Scenes/";
        std::copy(std::begin(defaultSave), std::end(defaultSave), m_SavePath.begin());
        m_OpenNext = true;
    }

    // 普通保存和无需确认的空文档切换可直接提交, 其余操作由模态收集路径和未保存处置.
    void DocumentPanel::Request(SceneFileAction action, const SceneDocumentStatus &document, WorkspaceFrame &frame)
    {
        if ((action == SceneFileAction::Save && document.path) ||
            ((action == SceneFileAction::New || action == SceneFileAction::Close) && !document.modified))
        {
            frame.file = FileIntent{document.version, action};
            return;
        }
        m_Action = action == SceneFileAction::Save ? SceneFileAction::SaveAs : action;
        m_ConfirmVersion = document.version;
        m_ConfirmVersionChanged = false;
        Open(document.version.scene, "Assets/Scenes/");
    }

    void DocumentPanel::ConfirmProject(Core::ProjectRoot target, SceneDocumentVersion version)
    {
        m_Action = AuxiliaryDialog::Project;
        m_ConfirmVersion = version;
        m_ConfirmVersionChanged = false;
        Open(version.scene, "");
        m_Project = std::move(target);
    }

    // 干净文档可直接尝试打开. 否则沿用 Open 的换版保护, 另存草稿与指定的打开目标相互独立.
    void DocumentPanel::RequestSelected(std::string path, const SceneDocumentStatus &document, WorkspaceFrame &frame)
    {
        if (!document.modified)
        {
            frame.file = FileIntent{document.version, SceneFileAction::Open, ReplaceDecision::None, std::move(path)};
            return;
        }
        Request(SceneFileAction::Open, document, frame);
        m_ChosenScene = std::move(path);
    }

    bool DocumentPanel::HasWindowClose() const noexcept
    {
        const auto *extra = m_Action ? std::get_if<AuxiliaryDialog>(&*m_Action) : nullptr;
        return extra && *extra == AuxiliaryDialog::WindowClose;
    }

    // 原生意图可能早于可绘制的 UI 帧. 此处只选择动作, 弹窗留到 DrawDialog 的固定层级打开.
    void DocumentPanel::RequestWindowClose(SceneDocumentVersion version)
    {
        if (!HasWindowClose())
        {
            m_Action = AuxiliaryDialog::WindowClose;
            m_ConfirmVersion = version;
            m_ConfirmVersionChanged = false;
            Open(version.scene, "Assets/Scenes/");
        }
    }

    void DocumentPanel::RequestImport(Scene::SceneId scene)
    {
        m_Action = AuxiliaryDialog::Import;
        Open(scene, "Assets/Models/");
    }

    // 显示标题随动作改变, ### 后的 ImGui 身份保持一致, 同时只存在一份模态草稿.
    const char *DocumentPanel::Title() const noexcept
    {
        if (const auto *auxiliary = std::get_if<AuxiliaryDialog>(&*m_Action))
        {
            if (*auxiliary == AuxiliaryDialog::Project)
            {
                return "Open Project###SceneFileDialog";
            }
            return *auxiliary == AuxiliaryDialog::Import ? "Import Model###SceneFileDialog" :
                                                          "Close Window###SceneFileDialog";
        }
        switch (std::get<SceneFileAction>(*m_Action))
        {
        case SceneFileAction::Open: return "Open Scene###SceneFileDialog";
        case SceneFileAction::SaveAs: return "Save Scene As###SceneFileDialog";
        case SceneFileAction::Close: return "Close Scene###SceneFileDialog";
        default: return "New Scene###SceneFileDialog";
        }
    }

    // 先让 Request 建立文档身份并清空旧草稿, 再设置本次选择器的起点.
    void DocumentPanel::ChooseScene(const std::filesystem::path &directory, const SceneDocumentStatus &document,
                                    WorkspaceFrame &frame)
    {
        Request(SceneFileAction::Open, document, frame);
        m_Chooser.StartChooser(directory);
        m_Choosing = true;
        m_Manual = false;
    }

    // 选择和处置共用同一层模态. 进入处置后不再从光标, 当前目录或查询结果重建目标.
    void DocumentPanel::DrawChooser(const WorkspaceState &state, WorkspaceFrame &frame)
    {
        const auto &document = *state.document;
        const bool catalog = state.assets && state.assetBrowser && state.scene;
        // 入口切换在下一帧生效. 本帧的正文, 按钮和确认值都取自同一种输入方式.
        const bool manual = !catalog || m_Manual;
        const bool busy = document.operation != 0 || state.navigating || state.gizmoActive;
        const auto em = ImGui::GetFontSize();
        ImGui::BeginDisabled(!state.allowActions);
        if (catalog)
        {
            if (ImGui::Button(manual ? "Browse scenes" : "Enter path"))
            {
                m_Manual = !m_Manual;
                m_Chooser.Interrupt();
            }
        }
        else
        {
            ImGui::TextDisabled("Scene catalog unavailable. Enter a project-relative path.");
        }
        std::optional<std::string> target;
        if (manual)
        {
            ImGui::TextUnformatted("Project-relative path");
            ImGui::SetNextItemWidth(-1.f);
            if (ImGui::InputText("##path", m_Path.data(), m_Path.size(), ImGuiInputTextFlags_EnterReturnsTrue) &&
                (ImGui::IsKeyPressed(ImGuiKey_Enter, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false)))
            {
                target = m_Path.data();
            }
        }
        else if (catalog)
        {
            const float remaining = ImGui::GetContentRegionAvail().y - 2.f * ImGui::GetFrameHeightWithSpacing();
            target = m_Chooser.Draw(state, frame, remaining, state.allowActions && !busy);
        }
        const auto *selected = manual ? nullptr : m_Chooser.SelectedScene();
        if (!manual)
        {
            const auto label = selected ? PanelUi::Display(selected->text) : "Select a scene";
            ImGui::TextUnformatted(label.c_str());
            PanelUi::Tooltip(label);
        }
        // 身份或资格变化后旧按下不能交给同一位置的新按钮.
        ImGui::PushID(manual ? "Typed" : "FromCatalog");
        ImGui::PushID(busy ? "Busy" : "Available");
        ImGui::PushID(static_cast<int>(m_Chooser.Epoch()));
        if (selected)
        {
            ImGui::PushID(static_cast<int>(ImHashData(selected->text.data(), selected->text.size())));
        }
        ImGui::BeginDisabled(busy || (!manual && !selected));
        if (ImGui::Button("Open", {5.f * em, 0.f}))
        {
            target = manual ? std::string(m_Path.data()) : selected->text;
        }
        ImGui::EndDisabled();
        if (selected)
        {
            ImGui::PopID();
        }
        ImGui::PopID();
        ImGui::PopID();
        ImGui::PopID();
        ImGui::SameLine();
        const bool cancel = ImGui::Button("Cancel", {5.f * em, 0.f});
        ImGui::EndDisabled();
        if (busy)
        {
            ImGui::SameLine();
            ImGui::TextDisabled("Finish the current action first");
        }
        if (!cancel && !(target && state.allowActions && !busy))
        {
            return;
        }
        if (!cancel)
        {
            RequestSelected(std::move(*target), document, frame);
            if (!frame.file)
            {
                // 仍在这个弹窗中. 下轮显示未保存确认, 首次 Enter 或双击不能再操作处置按钮.
                m_OpenNext = false;
                return;
            }
        }
        ImGui::CloseCurrentPopup();
        m_Action.reset();
        m_Chooser = {};
    }

    // 文档可能在两次布局间完成打开. 即使旧弹窗尚未显示, 也要让会话知道关闭目标已失效.
    void DocumentPanel::DrawDialog(const WorkspaceState &state, WorkspaceFrame &frame)
    {
        const auto *document = state.document;
        const bool allowActions = state.allowActions;
        if (!m_Action)
        {
            return;
        }
        const char *title = Title();
        const bool closing = HasWindowClose();
        const bool matches = document && document->version.scene == m_Scene;
        frame.staleWindowClose = closing && !matches;
        const bool opening = m_OpenNext && matches;
        if (opening)
        {
            ImGui::OpenPopup(title);
        }
        m_OpenNext = false;
        // 同名模态在上次关闭后可能已移到更小的客户区. 每次打开都按当前工作区定位.
        const auto *main = static_cast<ImGuiViewportP *>(ImGui::GetMainViewport());
        const auto *previous = ImGui::FindWindowByName(title);
        if (opening || (previous && !main->GetWorkRect().Contains(previous->Rect())))
        {
            ImGui::SetNextWindowPos(main->GetWorkCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        }
        // 按本轮字号为路径右侧的标签留出空间. 只调整显示宽度, 确认时仍从各自的 UTF-8 缓冲区取值.
        const float em = ImGui::GetFontSize();
        const float pathWidth = std::clamp(main->WorkSize.x - 16.f * em, 4.f * em, 25.f * em);
        if (m_Choosing)
        {
            // 手输栏占满可用宽度, 由窗口给出稳定约束, 避免按上一轮输入框宽度反推窗口.
            const auto size = main->GetWorkRect().GetSize();
            const bool browse = !m_Manual && state.assets && state.assetBrowser && state.scene;
            const float height = browse ? std::min(size.y * .87f, 28.f * em) : 0.f;
            ImGui::SetNextWindowSize({std::min(size.x * .92f, 48.f * em), height});
        }
        if (!ImGui::BeginPopupModal(title, nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings))
        {
            m_Action.reset();
            return;
        }
        // NewFrame 已先处理顶层弹窗. 目录状态或祖先菜单关闭的同一按键不能再取消外层选择.
        if (!matches || (allowActions && !m_ChooserPopup && ImGui::IsKeyPressed(ImGuiKey_Escape, false)))
        {
            ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
            m_Action.reset();
            m_Chooser = {};
            return;
        }
        if (m_Choosing)
        {
            DrawChooser(state, frame);
            m_ChooserPopup = m_Action && m_Choosing && ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId);
            ImGui::EndPopup();
            return;
        }
        const auto *file = std::get_if<SceneFileAction>(&*m_Action);
        const bool importing = !file && !closing && !m_Project;
        const bool replacing = closing || m_Project || (file && ReplacesScene(*file));
        const bool refreshed = replacing && m_ConfirmVersion != document->version;
        if (refreshed)
        {
            // ImGui 按控件 ID 跨帧配对按下与释放. 只撤销替换或关闭按钮的捕获, 保留路径输入的焦点和草稿.
            // 下方同时禁用本轮确认, 防止键盘激活直接作用于刷新后的版本.
            const auto active = ImGui::GetActiveID();
            if (active == ImGui::GetID("Save and Close") || active == ImGui::GetID("Discard") ||
                active == ImGui::GetID("Close") || active == ImGui::GetID("Save and Continue") ||
                active == ImGui::GetID("Open") || active == ImGui::GetID("Switch project"))
            {
                ImGui::ClearActiveID();
            }
            m_ConfirmVersion = document->version;
            m_ConfirmVersionChanged = true;
        }
        // 普通保存在等待期间也可能成功. 此时提示改为 Close, 仍需用户明确选择才产生窗口意图.
        const bool dirty = replacing && document->modified;
        // 保存使用独立快照, 此后仍可导入. Cancelling 已撤销旧操作的发布资格, 文件槽仍待回收.
        const bool busy = document->operation != 0 &&
            !(importing && (document->phase == SceneFilePhase::Saving || document->phase == SceneFilePhase::Cancelling));
        ImGui::BeginDisabled(!allowActions || busy);
        if (m_Project || m_ChosenScene)
        {
            // 场景和项目均已选定. 显示完整来源, 不把显示退路写回路径.
            const auto target = m_Project ? m_Project->Path().generic_u8string() : std::u8string{};
            const auto path = m_Project ? std::string_view(reinterpret_cast<const char *>(target.data()), target.size())
                                        : std::string_view(*m_ChosenScene);
            ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + pathWidth);
            ImGui::TextUnformatted(PanelUi::Display(path).c_str());
            ImGui::PopTextWrapPos();
        }
        else if (importing || (file && (*file == SceneFileAction::Open || *file == SceneFileAction::SaveAs)))
        {
            ImGui::SetNextItemWidth(pathWidth);
            ImGui::InputText("Project-relative path", m_Path.data(), m_Path.size());
        }
        if (replacing && m_ConfirmVersionChanged)
        {
            ImGui::TextUnformatted("The scene changed. Confirm the current version again.");
        }
        if (importing)
        {
            ImGui::SetNextItemWidth(pathWidth);
            ImGui::InputText("Source scene (optional)", m_SourceScene.data(), m_SourceScene.size(),
                             ImGuiInputTextFlags_CharsDecimal);
            if (ImGui::Button("Import"))
            {
                frame.import = ImportIntent{m_Scene, m_Path.data(), m_SourceScene.data()};
            }
        }
        else if (dirty || closing)
        {
            // 替换意图的目标与当前未命名场景的保存目标分开. Open 后继续时两个路径可能不同.
            if (dirty)
            {
                ImGui::TextUnformatted("The current scene has unsaved changes.");
            }
            if (!document->path)
            {
                ImGui::SetNextItemWidth(pathWidth);
                ImGui::InputText("Save to", m_SavePath.data(), m_SavePath.size());
            }
            ImGui::BeginDisabled(refreshed);
            if (ImGui::Button(closing ? "Save and Close" : "Save and Continue"))
            {
                if (m_Project)
                {
                    frame.project.emplace(ProjectDecision{*m_Project, m_ConfirmVersion, std::string(m_SavePath.data())});
                }
                else if (closing)
                {
                    frame.windowClose = WindowCloseIntent{m_ConfirmVersion, std::string(m_SavePath.data())};
                }
                else
                {
                    frame.file = FileIntent{m_ConfirmVersion, *file, ReplaceDecision::Save,
                                            m_ChosenScene.value_or(m_Path.data()),
                                            m_SavePath.data()};
                }
            }
            ImGui::EndDisabled();
        }
        // 等待期间文档可能已变为干净状态. 仍须对眼前版本确认切换, 不再发起保存.
        else if (m_Project)
        {
            ImGui::BeginDisabled(refreshed);
            if (ImGui::Button("Switch project"))
            {
                frame.project.emplace(ProjectDecision{*m_Project, m_ConfirmVersion, std::nullopt});
            }
            ImGui::EndDisabled();
        }
        else
        {
            ImGui::BeginDisabled(refreshed);
            if (ImGui::Button(*file == SceneFileAction::SaveAs ? "Save" : *file == SceneFileAction::Open ? "Open" :
                              *file == SceneFileAction::Close ? "Close" : "New"))
            {
                frame.file = FileIntent{document->version, *file, ReplaceDecision::None,
                                        m_ChosenScene.value_or(m_Path.data())};
            }
            ImGui::EndDisabled();
        }
        ImGui::EndDisabled();
        if (dirty || closing)
        {
            // 文件槽被占用时不能再排一次保存或替换. 放弃并退出仍可选, 在途写入另由提交边界裁决.
            ImGui::SameLine();
            ImGui::BeginDisabled(!allowActions || (busy && !closing) || refreshed);
            if (ImGui::Button(closing && !dirty ? "Close" : "Discard"))
            {
                if (m_Project)
                {
                    frame.project.emplace(ProjectDecision{*m_Project, m_ConfirmVersion, std::nullopt});
                }
                else if (closing)
                {
                    frame.windowClose = WindowCloseIntent{m_ConfirmVersion, std::nullopt};
                }
                else
                {
                    frame.file = FileIntent{m_ConfirmVersion, *file, ReplaceDecision::Discard,
                                            m_ChosenScene.value_or(m_Path.data())};
                }
            }
            ImGui::EndDisabled();
        }
        ImGui::SameLine();
        if ((allowActions && ImGui::Button("Cancel")) || frame.file || frame.import ||
            frame.windowClose || frame.project)
        {
            ImGui::CloseCurrentPopup();
            m_Action.reset();
        }
        ImGui::EndPopup();
    }
}
