#include "Workspace.hpp"

#include "PanelUi.hpp"

#include <algorithm>
#include <utility>

#include <imgui.h>
#include <imgui_internal.h>

/// @file
/// @brief 首次停靠, 显式重置和临时展示. ImGui 持有实际分组, 会话持有主视口显隐.

namespace Physara::Editor::Detail
{
    // 沿用 DockSpaceOverViewport 在单窗口内生成的根 ID, 在提交宿主窗口前就可恢复或拆分它.
    static ImGuiID WorkspaceRoot()
    {
        char name[48];
        ImFormatString(name, sizeof(name), "WindowOverViewport_%08X", ImGui::GetMainViewport()->ID);
        return ImHashStr("DockSpace", 0, ImHashStr(name));
    }

    // 依赖 ActionId 中连续的底区动作. 单独持有显隐和纹理的 Surface Preview 另行判断.
    static bool BottomPanel(ActionId action) noexcept
    {
        return action >= ActionId::ToggleStatistics && action < ActionId::ToggleViewport;
    }

    // 恢复后尚未提交首轮 DockSpace, CentralNode 缓存可能仍为空.
    // 递归查找带中央标记的叶节点, 没有标记时沿第一分支取叶节点.
    static ImGuiDockNode *CentralLeaf(ImGuiDockNode *node)
    {
        if (!node || node->IsLeafNode())
        {
            return node;
        }
        auto *first = CentralLeaf(node->ChildNodes[0]);
        if (first && first->IsCentralNode())
        {
            return first;
        }
        auto *second = CentralLeaf(node->ChildNodes[1]);
        return second && second->IsCentralNode() ? second : first;
    }

    // 从中央叶向上找该方向最近的相邻分区. 节点 ID 会在拖放和拆分时变化.
    static ImGuiDockNode *Adjacent(ImGuiDockNode *central, ImGuiDir direction)
    {
        const auto axis = direction == ImGuiDir_Down ? ImGuiAxis_Y : ImGuiAxis_X;
        const int side = direction == ImGuiDir_Left ? 0 : 1;
        for (auto *node = central; node && node->ParentNode; node = node->ParentNode)
        {
            auto *parent = node->ParentNode;
            if (parent->SplitAxis == axis && parent->ChildNodes[side] != node)
            {
                return parent->ChildNodes[side];
            }
        }
        return nullptr;
    }

    // 首帧尚无活动窗口, 必须从设置判断叶节点是否属于已有的用户分组.
    static bool Vacant(const ImGuiDockNode *node)
    {
        if (!node || !node->IsLeafNode())
        {
            return false;
        }
        auto &windows = ImGui::GetCurrentContext()->SettingsWindows;
        for (auto *saved = windows.begin(); saved; saved = windows.next_chunk(saved))
        {
            if (!saved->WantDelete && saved->DockId == node->ID)
            {
                return false;
            }
        }
        return true;
    }

    // 缺失窗口按角色补位. 仅在首轮或明确重置时分配节点, 不逐帧覆盖用户拖动结果.
    void Workspace::BuildLayout(bool reset, float width, float height)
    {
        const auto root = WorkspaceRoot();
        const ImVec2 size{width, height};
        auto *existing = ImGui::DockBuilderGetNode(root);
        const bool fresh = reset || !existing || !existing->IsDockSpace();
        ImGuiID middle = root, left = 0, right = 0, bottom = 0;
        if (fresh)
        {
            ImGui::DockBuilderAddNode(root, ImGuiDockNodeFlags_DockSpace);
            ImGui::DockBuilderSetNodeSize(root, size);
            // 限制大屏侧栏占用, 在小屏仍给视口留出空间.
            const float em = ImGui::GetFontSize();
            const float inspector = std::clamp(26.f * em / size.x, 0.22f, 0.42f);
            const float hierarchy = std::clamp(15.f * em / (size.x * (1.f - inspector)), 0.16f, 0.30f);
            ImGui::DockBuilderSplitNode(root, ImGuiDir_Right, inspector, &right, &middle);
            ImGui::DockBuilderSplitNode(middle, ImGuiDir_Down, 0.30f, &bottom, &middle);
            ImGui::DockBuilderSplitNode(middle, ImGuiDir_Left, hierarchy, &left, &middle);
        }
        else
        {
            // 旧布局可能仅保存了曾显示的窗口. 缺席的底部页优先沿用同组.
            middle = CentralLeaf(existing)->ID;
            bool needLeft = false, needRight = false;
            for (const auto &panel : Panels)
            {
                const auto *saved = ImGui::FindWindowSettingsByID(ImHashStr(panel.window));
                if (!saved)
                {
                    needLeft |= panel.action == ActionId::ToggleHierarchy;
                    needRight |= panel.action == ActionId::ToggleInspector ||
                                 panel.action == ActionId::ToggleViewSettings;
                    continue;
                }
                if (!saved->DockId)
                {
                    continue;
                }
                if (BottomPanel(panel.action))
                {
                    bottom = saved->DockId;
                }
                else if (panel.action == ActionId::ToggleInspector || panel.action == ActionId::ToggleViewSettings)
                {
                    right = saved->DockId;
                }
            }
            if (!bottom)
            {
                if (const auto *surface = ImGui::FindWindowSettingsByID(ImHashStr(SurfaceWindow)))
                {
                    bottom = surface->DockId;
                }
            }
            // 先复用原分区的空叶. 若该侧没有空位, 只拆中央叶, 原组整体移到继承侧.
            const auto supply = [&](ImGuiDir direction, float fraction)
            {
                auto *central = ImGui::DockBuilderGetNode(middle);
                if (const auto *side = Adjacent(central, direction); Vacant(side))
                {
                    return side->ID;
                }
                const ImGuiID original = middle;
                // 子节点的 ini 只有 SizeRef, 在 ImGui 首次分配实际尺寸前不能按零尺寸拆分.
                const auto minimum = ImGui::GetStyle().WindowMinSize;
                if (central->Size.x < minimum.x || central->Size.y < minimum.y)
                {
                    const auto ref = central->SizeRef;
                    ImGui::DockBuilderSetNodeSize(original, ref.x >= minimum.x && ref.y >= minimum.y ? ref : size);
                }
                ImGuiID added{};
                ImGui::DockBuilderSplitNode(original, direction, fraction, &added, &middle);
                // 原叶变成分支. 已记录的同组目标须跟随继承侧, 后续补页才能与原窗口停靠在一起.
                if (right == original)
                {
                    right = middle;
                }
                if (bottom == original)
                {
                    bottom = middle;
                }
                return added;
            };
            if (needRight && !right)
            {
                right = supply(ImGuiDir_Right, 0.32f);
            }
            if (!bottom)
            {
                // 不拆散用户已有的组. 新区域没有可见面板时不占工作区.
                bottom = supply(ImGuiDir_Down, 0.30f);
            }
            if (needLeft)
            {
                left = supply(ImGuiDir_Left, 0.27f);
            }
        }

        // 即使面板本轮不显示, 也先给它登记下次打开的目标. 有显式位置的浮窗同样有设置记录.
        const auto place = [&](const char *name, ImGuiID target)
        {
            if (reset || !ImGui::FindWindowSettingsByID(ImHashStr(name)))
            {
                ImGui::DockBuilderDockWindow(name, target ? target : middle);
            }
        };
        for (const auto &panel : Panels)
        {
            using enum ActionId;
            if (BottomPanel(panel.action))
            {
                if (bottom)
                {
                    place(panel.window, bottom);
                }
                continue;
            }
            place(panel.window, panel.action == ToggleHierarchy ? left :
                                panel.action == ToggleViewport ? middle : right);
        }
        if (bottom)
        {
            place(SurfaceWindow, bottom);
        }
        if (fresh)
        {
            const auto inspector = std::ranges::find(Panels, ActionId::ToggleInspector, &Panel::action);
            // 固定版 ImGui 用窗口 ID 作为种子派生标签 ID. 首选页需要后者.
            ImGui::DockBuilderGetNode(right)->SelectedTabId = ImHashStr("#TAB", 0, ImHashStr(inspector->window));
        }
        ImGui::DockBuilderFinish(root);
        m_LayoutReady = true;
        m_ResetLayout = false;
    }

    /// @brief ImGui 按逻辑单位保留中央区相邻分区的参考尺寸. 临时限制本轮分配,
    /// 覆盖停靠宿主和首次显示的面板. 不把缩窗限制写回用户偏好.
    class DockLimit final
    {
    public:
        DockLimit(ImGuiDockNode *node, ImGuiAxis axis, float available) : m_Axis(axis)
        {
            m_Limit = ImTrunc(std::max(ImGui::GetStyle().WindowMinSize[axis], available));
            if (node && node->SizeRef[axis] > m_Limit)
            {
                m_Id = node->ID;
                m_Preferred = std::exchange(node->SizeRef[axis], m_Limit);
            }
        }

        ~DockLimit()
        {
            // 提交停靠区时可合并节点, 不能跨提交持有原指针. 按 ID 重查并保留分隔线写入的新尺寸.
            if (m_Id)
            {
                auto *node = ImGui::DockBuilderGetNode(m_Id);
                if (node && node->SizeRef[m_Axis] == m_Limit)
                {
                    node->SizeRef[m_Axis] = m_Preferred;
                }
            }
        }

        DockLimit(const DockLimit &) = delete;
        DockLimit &operator=(const DockLimit &) = delete;

    private:
        ImGuiID m_Id{};
        ImGuiAxis m_Axis;
        float m_Preferred{}, m_Limit{};
    };

    // 先用同一份快照绘制菜单和各面板. Workspace 可立即调整面板显隐, 领域变更留到 UI 封存后.
    WorkspaceFrame Workspace::Draw(const WorkspaceState &state, const Viewport &viewport,
                                   const Platform::WindowState &window)
    {
        WorkspaceFrame frame;
        m_Use.Begin(state, frame);
        const bool wasFocused = m_Focused;
        BeginLayout(state);
        // 先取走上轮请求. 本轮菜单可能再次请求重置或切页, 留给下一次布局统一消费.
        const bool reset = m_ResetLayout;
        // 退出专注的第一轮先提交整组停靠窗口. 新标签会触发 ImGui 的自动选页,
        // 恢复普通停靠树后再交出显式选页请求, 防止后加入的同组标签覆盖它.
        const auto reveal = m_Focused || wasFocused ? std::nullopt : std::exchange(m_Reveal, std::nullopt);
        DrawMenus(state, frame);
        DrawLayoutBar(state, frame);
        // 定位请求携带原路径和源 scene. 停靠页或目录可在后续帧就绪, 会话选择在本帧封存后更新.
        if (frame.focusAsset)
        {
            m_Assets.View().Locate({frame.focusAsset->path, Asset::CatalogKind::Model, frame.focusAsset->scene});
            SetVisible(ActionId::ToggleAssets, true, frame);
            ImGui::SetWindowFocus("Assets###Physara.Assets");
        }

        const auto size = static_cast<ImGuiViewportP *>(ImGui::GetMainViewport())->GetBuildWorkRect().GetSize();
        const auto &style = ImGui::GetStyle();
        const float gap = style.DockingSeparatorSize;
        // 极小窗口不能生成有效的三列两行. 不创建临时根或面板记录, 否则首次放大时会误作个人布局.
        if (size.x < 3 * style.WindowMinSize.x + 2 * gap || size.y < 2 * style.WindowMinSize.y + gap)
        {
            if (m_LayoutReady)
            {
                ImGui::DockSpaceOverViewport(0, nullptr, ImGuiDockNodeFlags_KeepAliveOnly);
            }
            // 本轮不会进入 DrawPanels, 在早退处同样结束失去控件的草稿和拖动.
            m_Object.Cancel();
            m_ScenePanels.CancelHierarchyInput();
            InterruptBrowser();
            return frame;
        }
        if (!m_LayoutReady || reset)
        {
            BuildLayout(reset, size.x, size.y);
        }

        // 为工具栏和可点击画面留出空间. 空间足够时沿用分隔线的实际位置, 紧张时让两栏分摊余量.
        auto *central = CentralLeaf(ImGui::DockBuilderGetNode(WorkspaceRoot()));
        auto *left = Adjacent(central, ImGuiDir_Left);
        auto *right = Adjacent(central, ImGuiDir_Right);
        auto *bottom = Adjacent(central, ImGuiDir_Down);
        const float em = ImGui::GetFontSize();
        const float sides = size.x - std::min(24.f * em, 0.52f * size.x) - 2 * gap;
        const float rightWidth = right ? right->SizeRef.x : 0.f;
        // 先给左侧留出一部分余量, 再按本轮实际保留的左宽限制右侧. 左栏让位时右侧可用全部余量.
        const DockLimit leftLimit(left, ImGuiAxis_X, std::max(0.36f * sides, sides - rightWidth));
        const float leftWidth = left && !m_FoldLeft && Visible(ActionId::ToggleHierarchy, state.edits)
                                    ? left->SizeRef.x : 0.f;
        const DockLimit rightLimit(right, ImGuiAxis_X, sides - leftWidth);
        const DockLimit bottomLimit(bottom, ImGuiAxis_Y, size.y - std::min(22.f * em, 0.60f * size.y) - gap);

        // 专注时仅维持普通停靠树的寿命. 临时容器不写入 ini, 普通面板由 Suppressed 跳过.
        ImGui::DockSpaceOverViewport(0, nullptr, m_Focused ? ImGuiDockNodeFlags_KeepAliveOnly : 0);
        DrawPanels(state, viewport, window, reveal, frame);
        // 等视口和属性窗口均给出本轮命中范围, 再解释释放位置. 这里只交接值, 不应用场景修改.
        m_Use.Finish(state, frame, m_Assets.View());
        if (frame.manualImport)
        {
            m_Documents.RequestImport(state.scene->Id());
        }
        if (frame.locate)
        {
            m_Assets.View().Locate(*frame.locate);
            SetVisible(ActionId::ToggleAssets, true, frame);
            Reveal(ActionId::ToggleAssets);
        }
        return frame;
    }

    // 只有显式打开才覆盖窄窗折叠. 跨过阈值时重新判断, 显隐值与停靠记录不随尺寸写回.
    void Workspace::Reveal(ActionId action)
    {
        if (action == ActionId::ToggleHierarchy)
        {
            m_FoldLeft = false;
        }
        if (BottomPanel(action))
        {
            // 显式打开同时解除两种收起原因, 仍沿用各页的显隐和停靠记录.
            m_BottomClosed = m_FoldBottom = false;
        }
        // 显式打开面板的动作在这里退出专注. 后来的 F11 可以再次进入, 不由下一帧覆盖.
        m_FocusRequested = false;
        m_Reveal = action;
    }

    bool Workspace::Suppressed(ActionId action, bool focused) const noexcept
    {
        return focused || (action == ActionId::ToggleHierarchy && m_FoldLeft) ||
               (BottomPanel(action) && BottomFolded());
    }

    // ImGui 默认仅保留数个像素的边缘. 移回标题栏的可拖动区域, 同组浮窗只移动宿主.
    static void RecoverFloatingWindows()
    {
        auto &context = *ImGui::GetCurrentContext();
        const auto *main = ImGui::GetMainViewport();
        const auto min = main->WorkPos;
        const auto size = main->WorkSize;
        const float title = ImGui::GetFrameHeight();
        // 拖动时让指针决定位置. 工作区不足以容纳标题操作区时, 留到后续布局再试.
        if (context.MovingWindow || size.x < 6 * title || size.y < 2 * title)
        {
            return;
        }
        for (auto *window : context.Windows)
        {
            if (!window->WasActive || window->DockNode || (window->Flags & (ImGuiWindowFlags_ChildWindow |
                ImGuiWindowFlags_NoMove | ImGuiWindowFlags_Popup | ImGuiWindowFlags_Tooltip)) ||
                (!window->DockNodeAsHost && (window->Flags & ImGuiWindowFlags_NoSavedSettings)))
            {
                continue;
            }
            const auto pos = window->Pos;
            if (pos.x + window->Size.x < min.x + 4 * title || pos.x > min.x + size.x - 4 * title ||
                pos.y + title <= min.y || pos.y > min.y + size.y - 2 * title)
            {
                const ImVec2 restored{std::clamp(pos.x, min.x, min.x + std::max(0.f, size.x - window->Size.x)),
                                      std::clamp(pos.y, min.y, min.y + std::max(0.f, size.y - window->Size.y))};
                ImGui::SetWindowPos(window, restored);
            }
        }
    }

    // 在主菜单收集下一轮动作前消费前一轮请求. 专注时保持原树, 退出后继续使用原窗口身份.
    void Workspace::BeginLayout(const WorkspaceState &state)
    {
        const auto size = ImGui::GetMainViewport()->Size;
        RecoverFloatingWindows();
        // 宽度先触发底区收起, 再触发左栏收起. 单独降低窗口高度只影响底区.
        // 保留尺寸分类和当前折叠状态两份信息, 使手动展开在同一尺寸区间内持续有效.
        const float em = ImGui::GetFontSize();
        const bool narrow = size.x < 47.f * em;
        const bool compact = size.x < 60.f * em || size.y < 35.f * em;
        if (m_ResetLayout || narrow != m_Narrow)
        {
            m_Narrow = m_FoldLeft = narrow;
        }
        if (m_ResetLayout || compact != m_Compact)
        {
            m_Compact = m_FoldBottom = compact;
        }
        // 显隐历史也能在专注期间关闭主视口. 本轮先确定绘制容器, 菜单与快捷键再更新下轮目标.
        if (!state.edits.viewportVisible || m_ResetLayout)
        {
            m_FocusRequested = false;
        }
        m_Focused = m_FocusRequested;
        if (m_ResetLayout)
        {
            m_Visible = {true, true, true};
            m_BottomClosed = false;
            m_SurfaceVisible = false;
            m_Reveal.reset();
        }
    }

    // 底栏在面板折叠后仍可用. 再点当前页即收起底区, 选择另一页直接激活其标签.
    void Workspace::DrawLayoutBar(const WorkspaceState &state, WorkspaceFrame &frame)
    {
        constexpr auto flags = ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar |
                               ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking;
        if (ImGui::BeginViewportSideBar("###Physara.LayoutBar", ImGui::GetMainViewport(), ImGuiDir_Down,
                                        ImGui::GetFrameHeight(), flags) && ImGui::BeginMenuBar())
        {
            const auto item = [&](ActionId action, const char *title)
            {
                const auto *reason = DisabledReason(action, state);
                if (ImGui::MenuItem(title, nullptr, false, !reason))
                {
                    Activate(action, state, frame);
                }
                if (reason)
                {
                    PanelUi::Tooltip(reason);
                }
            };
            using enum ActionId;
            // 先按字号为状态和当前选择留出空间. 把面板动作收进同一菜单, 不随故障正文或选择变化重排.
            const float width = ImGui::GetWindowWidth() / ImGui::GetFontSize();
            const bool grouped = width < 39.f;
            const bool tight = width < 26.f;
            // 低于完整短摘要所需的宽度时, 重置也移入菜单. 文件操作仍在顶栏.
            const bool minimal = width < 20.5f;
            if (m_Focused)
            {
                item(FocusViewport, tight ? "Exit" : "Exit Focus (F11)");
            }
            else
            {
                if (!grouped || ImGui::BeginMenu(minimal ? "UI" : "Panels"))
                {
                    if (minimal)
                    {
                        item(ResetLayout, "Reset Layout");
                        ImGui::Separator();
                    }
                    // 短标签取决于空间, 即使用户重新展开左栏也不切回长标签.
                    if (m_Narrow)
                    {
                        item(ToggleHierarchy, "Tree");
                    }
                    for (const auto &panel : Panels)
                    {
                        if (panel.action != ToggleAssets && panel.action != ToggleLog &&
                            panel.action != ToggleStatistics)
                        {
                            continue;
                        }
                        // 底栏先于本轮面板提交. 用上轮实际显示的标签区分切页和收起整区.
                        const auto *window = ImGui::FindWindowByName(panel.window);
                        const bool active = window && window->WasActive && !window->Hidden && !BottomFolded() &&
                                            (!window->DockNode || window->DockNode->VisibleWindow == window);
                        const auto *label = panel.action == ToggleStatistics ?
                            (m_Narrow ? "Stats" : "Diagnostics") : panel.menu;
                        if (ImGui::MenuItem(label, nullptr, active, !DisabledReason(panel.action, state)))
                        {
                            if (active)
                            {
                                m_BottomClosed = true;
                            }
                            else
                            {
                                SetVisible(panel.action, true, frame);
                            }
                        }
                    }
                    if (grouped)
                    {
                        if (tight)
                        {
                            item(FocusViewport, "Focus (F11)");
                        }
                        if (minimal && state.scene && state.selection)
                        {
                            if (const auto selected = state.scene->Get(*state.selection))
                            {
                                const auto &name = selected->record.properties.name;
                                const auto text = PanelUi::Display(name.empty() ? "(Unnamed)" : name);
                                const float limit = ImGui::GetMainViewport()->Size.x * 0.7f;
                                ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + limit);
                                ImGui::TextDisabled("Selected: %s", text.c_str());
                                ImGui::PopTextWrapPos();
                            }
                        }
                        ImGui::EndMenu();
                    }
                }
                if (!minimal)
                {
                    item(ResetLayout, m_Narrow ? "Reset" : "Reset Layout");
                }
                if (!tight)
                {
                    item(FocusViewport, m_Narrow ? "Focus" : "Focus Viewport (F11)");
                }
            }
            // 两种布局共用这一行. 先确定固定动作的占宽, 再把剩余空间交给摘要.
            DrawFeedback(state, frame);
            ImGui::EndMenuBar();
        }
        ImGui::End();
    }
}
