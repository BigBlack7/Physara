#include "DocumentPanel.hpp"

/// @file
/// @brief 将 File 动作和窗口关闭请求转为路径输入与处置选择.
/// DrawStatus 展示文件和导入各自的进度. DrawDialog 只向当轮工作区交回自持值.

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
        Open(document.version.scene, "Assets/Scenes/");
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
            m_CloseVersion = version;
            m_CloseVersionChanged = false;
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

    // 当前路径和操作状态分别来自文档 owner, 模型状态由导入 owner 独立推进.
    void DocumentPanel::DrawStatus(const SceneDocumentStatus &document, const SceneImportStatus &model,
        const std::optional<Core::BoundedText> &failure, bool allowActions, WorkspaceFrame &frame) const
    {
        if (!ImGui::BeginMenu(document.modified ? "Scene status *###SceneStatus" : "Scene status###SceneStatus"))
        {
            return;
        }
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + 36.0f * ImGui::GetFontSize());
        if (document.path)
        {
            const auto text = document.path->generic_u8string();
            ImGui::TextUnformatted(PanelUi::Display(reinterpret_cast<const char *>(text.c_str())).c_str());
        }
        else
        {
            ImGui::TextUnformatted("Untitled scene");
        }
        if (document.modified)
        {
            ImGui::TextUnformatted("Unsaved changes");
        }
        switch (document.phase)
        {
        case SceneFilePhase::Idle: break;
        case SceneFilePhase::Reading: ImGui::TextUnformatted("Reading scene file"); break;
        case SceneFilePhase::LoadingAssets: ImGui::TextUnformatted("Loading referenced assets"); break;
        case SceneFilePhase::Validating: ImGui::TextUnformatted("Validating scene"); break;
        case SceneFilePhase::Saving: ImGui::TextUnformatted("Saving scene"); break;
        case SceneFilePhase::Cancelling: ImGui::TextUnformatted("Cancelling scene file operation"); break;
        }
        if (document.lastFailure)
        {
            PanelUi::Issue(document.lastFailure->View());
        }
        // 从保存回执的固定源定位恢复入口, 工作区负责显隐, 会话负责变更选择.
        if (document.modelConflict && ImGui::MenuItem("Show conflicting model in Assets", nullptr, false, allowActions))
        {
            frame.focusAsset = document.modelConflict;
        }
        if (failure)
        {
            PanelUi::Issue(failure->View());
        }
        if (document.operation != 0 && document.phase != SceneFilePhase::Cancelling &&
            ImGui::MenuItem("Cancel scene operation", nullptr, false, allowActions))
        {
            frame.cancelDocument = document.operation;
        }
        if (model.phase != SceneImportPhase::Idle)
        {
            ImGui::SeparatorText("Model import");
            ImGui::TextUnformatted(model.path.View().data());
            switch (model.phase)
            {
            case SceneImportPhase::Idle: break;
            case SceneImportPhase::Loading: ImGui::TextUnformatted("Loading model (CPU)"); break;
            case SceneImportPhase::CpuReady: ImGui::TextUnformatted("CPU ready - waiting to instantiate"); break;
            case SceneImportPhase::Instantiated: ImGui::TextUnformatted("Instantiated in the scene"); break;
            case SceneImportPhase::Failed: ImGui::TextUnformatted("Import failed"); break;
            case SceneImportPhase::Cancelled: ImGui::TextUnformatted("Import cancelled"); break;
            }
            if (!model.detail.View().empty())
            {
                ImGui::TextUnformatted(model.detail.View().data());
            }
            if (model.phase == SceneImportPhase::Failed && model.modelSource &&
                ImGui::MenuItem("Show model source in Assets", nullptr, false, allowActions))
            {
                frame.focusAsset = model.modelSource;
            }
            if (model.Pending() && ImGui::MenuItem("Cancel model import", nullptr, false, allowActions))
            {
                frame.cancelImport = model.operation;
            }
        }
        ImGui::PopTextWrapPos();
        ImGui::EndMenu();
    }

    // 文档可能在两次布局间完成打开. 即使旧弹窗尚未显示, 也要让会话知道关闭目标已失效.
    void DocumentPanel::DrawDialog(const SceneDocumentStatus *document, bool allowActions, WorkspaceFrame &frame)
    {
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
        if (!ImGui::BeginPopupModal(title, nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings))
        {
            m_Action.reset();
            return;
        }
        if (!matches || (allowActions && ImGui::IsKeyPressed(ImGuiKey_Escape, false)))
        {
            ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
            m_Action.reset();
            return;
        }
        const auto *file = std::get_if<SceneFileAction>(&*m_Action);
        const bool importing = !file && !closing;
        const bool refreshed = closing && m_CloseVersion != document->version;
        if (refreshed)
        {
            // ImGui 按控件 ID 跨帧配对按下与释放. 只撤销关闭按钮的捕获, 保留路径输入的焦点和草稿.
            // 下方同时禁用本轮确认, 防止键盘激活直接作用于刷新后的版本.
            const auto active = ImGui::GetActiveID();
            if (active == ImGui::GetID("Save and Close") || active == ImGui::GetID("Discard") ||
                active == ImGui::GetID("Close"))
            {
                ImGui::ClearActiveID();
            }
            m_CloseVersion = document->version;
            m_CloseVersionChanged = true;
        }
        if (closing && m_CloseVersionChanged)
        {
            ImGui::TextUnformatted("The scene changed. Confirm the current version before closing.");
        }
        // 普通保存在等待期间也可能成功. 此时提示改为 Close, 仍需用户明确选择才产生窗口意图.
        const bool dirty = (closing || (file && ReplacesScene(*file))) && document->modified;
        const bool busy = document->operation != 0 &&
            !(importing && (document->phase == SceneFilePhase::Saving || document->phase == SceneFilePhase::Cancelling));
        ImGui::BeginDisabled(!allowActions || busy);
        if (importing || (file && (*file == SceneFileAction::Open || *file == SceneFileAction::SaveAs)))
        {
            ImGui::SetNextItemWidth(pathWidth);
            ImGui::InputText("Project-relative path", m_Path.data(), m_Path.size());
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
                if (closing)
                {
                    frame.windowClose = WindowCloseIntent{m_CloseVersion, std::string(m_SavePath.data())};
                }
                else
                {
                    frame.file = FileIntent{document->version, *file, ReplaceDecision::Save, m_Path.data(),
                                            m_SavePath.data()};
                }
            }
            ImGui::EndDisabled();
        }
        else if (ImGui::Button(*file == SceneFileAction::SaveAs ? "Save" : *file == SceneFileAction::Open ? "Open" :
                               *file == SceneFileAction::Close ? "Close" : "New"))
        {
            frame.file = FileIntent{document->version, *file, ReplaceDecision::None, m_Path.data()};
        }
        ImGui::EndDisabled();
        if (dirty || closing)
        {
            // 文件槽被占用时不能再排一次保存或替换. 放弃并退出仍可选, 在途写入另由提交边界裁决.
            ImGui::SameLine();
            ImGui::BeginDisabled(!allowActions || (busy && !closing) || refreshed);
            if (ImGui::Button(closing && !dirty ? "Close" : "Discard"))
            {
                if (closing)
                {
                    frame.windowClose = WindowCloseIntent{m_CloseVersion, std::nullopt};
                }
                else
                {
                    frame.file = FileIntent{document->version, *file, ReplaceDecision::Discard, m_Path.data()};
                }
            }
            ImGui::EndDisabled();
        }
        ImGui::SameLine();
        if ((allowActions && ImGui::Button("Cancel")) || frame.file || frame.import || frame.windowClose)
        {
            ImGui::CloseCurrentPopup();
            m_Action.reset();
        }
        ImGui::EndPopup();
    }
}
