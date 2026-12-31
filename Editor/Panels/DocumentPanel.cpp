#include "DocumentPanel.hpp"

/// @file
/// @brief 将 File 动作和窗口关闭请求转为路径输入与处置选择.
/// DrawDialog 只向当轮工作区交回自持值. 操作进度由工作区统一展示.

#include <algorithm>
#include <cstring>
#include <string>
#include <utility>

#include <imgui.h>
#include <imgui_internal.h>

#include "PanelUi.hpp"
#include "Workspace.hpp"

namespace Physara::Editor::Detail
{
    // 新操作建立独立的输入身份. 导入模态可以在文件作业等待期间使用, 不接管保存的恢复信息.
    void DocumentPanel::Open(Scene::SceneId scene, const char *initialPath)
    {
        m_Project.reset();
        m_ChosenScene.reset();
        m_Choosing = false;
        m_ChooserPopup = false;
        m_Chooser = {};
        m_Scene = scene;
        std::fill(m_Path.begin(), m_Path.end(), '\0');
        m_Save.reset();
        m_Reason.reset();
        ++m_Epoch;
        std::fill(m_SourceScene.begin(), m_SourceScene.end(), '\0');
        std::copy_n(initialPath, std::strlen(initialPath), m_Path.begin());
        m_OpenNext = true;
    }

    // 已命名文档可直接保存. 新建和关闭看动作到达时的修改状态, 恢复到保存点的非空场景也可直接替换.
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
        if (std::get<SceneFileAction>(*m_Action) == SceneFileAction::SaveAs)
        {
            m_Save.emplace(document.path);
        }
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
            // 关闭提示接管弹窗. 保留待恢复的命名输入, 但恢复后只能独立另存.
            // 此处仅改变面板记住的动作. 已受理的作业及其跟进由文档服务结算.
            if (m_Pending && m_Pending->draft)
            {
                m_Pending->action = SceneFileAction::SaveAs;
                m_Pending->project.reset();
                m_Pending->chosen.reset();
                m_Pending->deferred = true;
            }
            else
            {
                m_Pending.reset();
            }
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
        RestoreFailure(state, frame);
        if (!m_Action)
        {
            return;
        }
        const bool closing = HasWindowClose();
        // 普通保存和关窗各自结算. 等待结果期间取消的是关窗, 不向文件槽提交取消请求.
        const bool waitForSave = closing && !m_Save && document && document->waitForSaveOnClose;
        const auto *file = std::get_if<SceneFileAction>(&*m_Action);
        const bool replacing = closing || m_Project || (file && ReplacesScene(*file));
        const bool decision = !m_Choosing && (m_Save ? m_Save->overwrite != 0 : replacing);
        // 标题先于本轮输入判断生成. 用上轮等待结果提示当前步骤, 不改变冲突号或处置选择.
        // 用原有标题栏显示等待, 不增减自动居中的正文行. 保留 ### 后的窗口身份和按住的返回按钮.
        const char *title = Title();
        std::string pendingTitle;
        const bool waiting = decision && !waitForSave && state.allowActions && m_ShownEpoch == m_Epoch &&
                             state.activationInput.waitingForDesktop && !m_StepInput.Presented();
        if (waiting)
        {
            pendingTitle = title;
            pendingTitle.insert(pendingTitle.find("###"), "  [!] Display pending");
            title = pendingTitle.c_str();
        }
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
        constexpr auto WaitingText = "Waiting for the save result.";
        constexpr auto UnsavedText = "The current scene has unsaved changes.";
        constexpr auto CleanText = "No unsaved changes.";
        if (m_Choosing)
        {
            // 手输栏占满可用宽度, 由窗口给出稳定约束, 避免按上一轮输入框宽度反推窗口.
            const auto size = main->GetWorkRect().GetSize();
            const bool browse = !m_Manual && state.assets && state.assetBrowser && state.scene;
            const float height = browse ? std::min(size.y * .87f, 28.f * em) : 0.f;
            ImGui::SetNextWindowSize({std::min(size.x * .92f, 48.f * em), height});
        }
        else if (m_Save || m_Reason)
        {
            const auto size = main->GetWorkRect().GetSize();
            const auto width = std::min(size.x * .92f, 34.f * em);
            ImGui::SetNextWindowSizeConstraints({width, 0.f}, {width, size.y * .9f});
            ImGui::SetNextWindowPos(main->GetWorkCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        }
        else if (closing)
        {
            // 关窗时三种提示可能在同一次按下期间切换. 从首轮就给最长提示留宽,
            // 避免回执使弹窗越过右缘, 下一轮重新居中时移走仍有效的 Cancel.
            // 用本帧字体测量, 按工作区安全边距限制最小宽度. 按钮行仍由弹窗自动布局.
            const auto &style = ImGui::GetStyle();
            const float textWidth = std::max({ImGui::CalcTextSize(WaitingText).x, ImGui::CalcTextSize(UnsavedText).x,
                                              ImGui::CalcTextSize(CleanText).x});
            const float available = std::max(0.f, main->WorkSize.x - 2.f * style.DisplaySafeAreaPadding.x);
            const float width = std::min(textWidth + 2.f * style.WindowPadding.x, available);
            ImGui::SetNextWindowSizeConstraints({width, 0.f}, {FLT_MAX, FLT_MAX});
        }
        if (waiting)
        {
            // BeginPopupModal 在进入窗口时绘制标题. 随后无论窗口是否展开都要还原正文颜色.
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4{0.97f, 0.86f, 0.46f, 1.f});
        }
        const bool open = ImGui::BeginPopupModal(title, nullptr,
            ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings);
        if (waiting)
        {
            ImGui::PopStyleColor();
        }
        if (!open)
        {
            m_Action.reset();
            return;
        }
        // 同名模态在选文件, 处置修改和命名之间复用. 步骤变化时不能继承旧内容的交换回执.
        const bool stepChanged = m_ShownEpoch != m_Epoch;
        if (stepChanged)
        {
            m_ShownEpoch = m_Epoch;
            m_ReturnInput = {};
        }
        // 普通保存完成可能只改变保存基线, 文档版本和弹窗步骤号仍然相同.
        // 这里记录正在展示的选项, 文档的修改状态仍取自会话. 选择器和命名草稿各有自己的步骤.
        // 等待页与拒写后的 Close 都没有星号. 等待期间逐轮清除决定资格, 避免沿用空白位置的交换回执.
        // 同一步骤的 Cancel 使用独立的输入分界.
        const bool showUnsaved = !m_Choosing && !m_Save && replacing && document && document->modified;
        if (stepChanged || showUnsaved != m_ShownUnsaved || waitForSave)
        {
            m_ShownUnsaved = showUnsaved;
            m_StepInput = {};
            m_DiscardInput = {};
        }
        // 先阻止旧按下取得按钮, 再在提交处核对步骤已交换. 仅在松开时检查会漏掉跨帧点击.
        const bool stalePress = m_StepInput.PreviousActivation(state.queuedAtSwap, state.activationInput, decision);
        const bool allowActions = state.allowActions && !stalePress;
        // 本步骤已有一次有效交换即可区分返回输入. 后续完成查询或合成等待失败不阻断取消和改名.
        // 返回可能早于批准取得资格, 因此单独扣减排队前缀, 不能复用决定按钮的判断.
        const bool staleReturn = m_ReturnInput.PreviousActivation(state.queuedAtSwap, state.activationInput);
        const bool allowReturn = state.allowActions && !staleReturn;
        // NewFrame 已先处理顶层弹窗. 目录状态或祖先菜单关闭的同一按键不能再取消外层选择.
        const bool escape = allowReturn && !m_ChooserPopup && ImGui::IsKeyPressed(ImGuiKey_Escape, false);
        if (matches && escape && m_Save && m_Save->overwrite)
        {
            frame.dismissOverwrite = std::exchange(m_Save->overwrite, 0);
            m_Reason.reset();
            ++m_Epoch;
            ImGui::EndPopup();
            return;
        }
        if (!matches || escape)
        {
            ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
            m_Action.reset();
            m_Save.reset();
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
        const bool importing = !file && !closing && !m_Project;
        const bool busy = document->operation != 0 &&
            !(importing && (document->phase == SceneFilePhase::Saving || document->phase == SceneFilePhase::Cancelling));
        const bool discard = showUnsaved || (closing && !m_Save && !waitForSave);
        // 关闭时普通保存可能还占用文件槽. 放弃可以先于保存取得资格, 不能共用主动作的输入分界.
        const bool staleDiscard = discard &&
            m_DiscardInput.PreviousActivation(state.queuedAtSwap, state.activationInput, true);
        // 可交互的覆盖和文档处置步骤在缺回执时请求合成等待. 隐藏测量和停用输入的布局不申请.
        // 编辑名称只更新草稿和预览, 不逐字等待. 任一可用决定尚缺常亮回执时继续请求窗口观察.
        const bool needPrimary = (m_Save || !closing || showUnsaved) && !busy && !m_StepInput.Presented();
        const bool needDiscard = discard && (closing || !busy) && !m_DiscardInput.Presented();
        if (state.allowActions && decision && (needPrimary || needDiscard) && !ImGui::GetCurrentWindow()->Hidden)
        {
            frame.firstDecision = true;
        }
        const bool refreshed = !importing && m_ConfirmVersion != document->version;
        if (refreshed)
        {
            // 换版时保留目录, 原文和跟进目标. 更换控件 ID 使旧按下失效, 同时归还旧版本的冲突号.
            ++m_Epoch;
            m_ConfirmVersion = document->version;
            m_ConfirmVersionChanged = true;
            if (m_Save && m_Save->overwrite)
            {
                frame.dismissOverwrite = std::exchange(m_Save->overwrite, 0);
                m_Reason.reset();
            }
        }
        ImGui::PushID(static_cast<int>(m_Epoch));
        if (m_Project || m_ChosenScene)
        {
            // 先显示固定的跟进目标, 再单独显示本次保存的完整路径.
            const auto target = m_Project ? m_Project->Path().generic_u8string() : std::u8string{};
            const auto path = m_Project ? std::string_view(reinterpret_cast<const char *>(target.data()), target.size())
                                        : std::string_view(*m_ChosenScene);
            ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + pathWidth);
            ImGui::TextUnformatted(m_Project ? "Switch to project" : "Open scene");
            ImGui::TextUnformatted(PanelUi::Display(path).c_str());
            ImGui::PopTextWrapPos();
        }
        if (!importing && m_ConfirmVersionChanged)
        {
            ImGui::TextWrapped("The scene changed. Confirm the current version again.");
        }
        if (m_Save)
        {
            ImGui::PushTextWrapPos(0.f);
            DrawSave(state, frame, allowActions && !refreshed, allowReturn && !refreshed);
            ImGui::PopTextWrapPos();
        }
        else
        {
            const char *saveLabel = closing ? "Save and Close" : "Save and Continue";
            ImGui::BeginDisabled(!allowActions || busy || refreshed);
            if (m_Reason)
            {
                PanelUi::Issue(PanelUi::Display(m_Reason->View()));
            }
            if (importing)
            {
                ImGui::SetNextItemWidth(pathWidth);
                ImGui::InputText("Project-relative path", m_Path.data(), m_Path.size());
                ImGui::SetNextItemWidth(pathWidth);
                ImGui::InputText("Source scene (optional)", m_SourceScene.data(), m_SourceScene.size(),
                                 ImGuiInputTextFlags_CharsDecimal);
                if (ImGui::Button("Import"))
                {
                    frame.import = ImportIntent{m_Scene, m_Path.data(), m_SourceScene.data()};
                }
            }
            else if (waitForSave)
            {
                // 成功可能重新出现差异, 失败则保留原基线. 结果到达前只允许取消关闭.
                // 空白占用两个处置按钮的行内宽度, 使 Cancel 相对正文左边缘的偏移保持一致.
                ImGui::TextUnformatted(WaitingText);
                const float padding = 2.f * ImGui::GetStyle().FramePadding.x;
                ImGui::Dummy({ImGui::CalcTextSize(saveLabel).x + padding, 0.f});
                ImGui::SameLine();
                ImGui::Dummy({ImGui::CalcTextSize("Discard").x + padding, ImGui::GetFrameHeight()});
            }
            else if (showUnsaved)
            {
                ImGui::TextUnformatted(UnsavedText);
                if (m_StepInput.Button(saveLabel))
                {
                    // 未命名时这次选择只进入命名步骤. 再次确认目标后才产生保存及跟进意图.
                    if (document->path)
                    {
                        SubmitSave(frame);
                    }
                    else
                    {
                        m_Save.emplace(document->path);
                        ++m_Epoch;
                    }
                }
            }
            else if (m_Project)
            {
                if (m_StepInput.Button("Switch project"))
                {
                    frame.project.emplace(ProjectDecision{*m_Project, m_ConfirmVersion, std::nullopt});
                }
            }
            else if (!closing && m_StepInput.Button(*file == SceneFileAction::Open ? "Open" :
                                                    *file == SceneFileAction::Close ? "Close" : "New"))
            {
                frame.file = FileIntent{document->version, *file, ReplaceDecision::None,
                                        m_ChosenScene.value_or(m_Path.data())};
            }
            ImGui::EndDisabled();
            if (discard && !frame.saveDecision)
            {
                // 从 Discard 换到 Close 时, 不同的 ImGui ID 隔离已捕获的按下.
                // 尚在队列中或迟到的按下则由上方重置过的输入边界隔离.
                // 普通保存期间原生关闭仍可明确放弃, 文件提交与取消按原边界裁决.
                const char *discardLabel = "Discard";
                float width = 0.f;
                if (!showUnsaved)
                {
                    // 原生关闭在保存成功后可能已无差异, 等待中的写入失败也可能仍匹配旧保存点.
                    // 两种情况都要明确选择 Close. 保留说明行和两个按钮原来的宽度,
                    // 用不参与导航的空白替代保存按钮. Close 提供行高, Cancel 仍在原处接收松开.
                    ImGui::TextUnformatted(CleanText);
                    const float padding = 2.f * ImGui::GetStyle().FramePadding.x;
                    ImGui::Dummy({ImGui::CalcTextSize(saveLabel).x + padding, 0.f});
                    width = ImGui::CalcTextSize(discardLabel).x + padding;
                }
                ImGui::SameLine();
                ImGui::BeginDisabled(!state.allowActions || staleDiscard || (busy && !closing) || refreshed);
                if (m_DiscardInput.Button(showUnsaved ? discardLabel : "Close", width))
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
                // 保存完成时, 正向 Tab 找不到已消失的导航起点. 只接替撤下选项的焦点, 不激活 Close.
                // FocusItem 作用于最后提交的控件. 须在同一 ID 栈内核对旧焦点, 并在提交 Cancel 前调用.
                // 同轮按下可能属于仍有效的 Cancel. 此时排入聚焦请求会在下一轮打断它的鼠标捕获.
                if (!showUnsaved && !staleDiscard && ImGui::IsWindowFocused())
                {
                    const auto &context = *ImGui::GetCurrentContext();
                    if (context.NavCursorVisible &&
                        (context.NavId == ImGui::GetID(discardLabel) || context.NavId == ImGui::GetID(saveLabel)))
                    {
                        ImGui::FocusItem();
                    }
                }
            }
        }
        m_ChooserPopup = ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId);
        ImGui::SameLine();
        ImGui::BeginDisabled(!allowReturn);
        const bool cancel = ImGui::Button("Cancel");
        ImGui::EndDisabled();
        if (cancel || frame.file || frame.import || frame.windowClose || frame.project)
        {
            if (m_Save && m_Save->overwrite)
            {
                frame.dismissOverwrite = m_Save->overwrite;
            }
            ImGui::CloseCurrentPopup();
            m_Action.reset();
            m_Save.reset();
            m_Reason.reset();
        }
        ImGui::PopID();
        ImGui::EndPopup();
    }
}
