#include "ScenePanels.hpp"

#include <algorithm>
#include <cmath>
#include <string_view>
#include <unordered_map>
#include <utility>

#include <imgui.h>
#include <imgui_internal.h>

#include "ImGui/EditorIcons.hpp"
#include "PanelUi.hpp"
#include "Workspace.hpp"

/// @file
/// @brief 在只读快照上投影层级. 过滤, 展开与临时编辑只归面板, 按下及放下均绑定实际实体.

namespace Physara::Editor::Detail
{
    void ScenePanels::CancelHierarchyInput() noexcept
    {
        m_Rename.reset();
        m_Visibility.reset();
        m_Drag.reset();
    }

    // 同一次按住期间若发生隐藏再恢复, 仅对照释放时的布尔值会漏掉中间写入.
    void ScenePanels::ObserveVisibility(const Scene::Scene &scene) noexcept
    {
        if (m_Visibility)
        {
            const auto entity = scene.Get(m_Visibility->entity);
            if (!entity)
            {
                m_Visibility.reset();
            }
            else if (entity->record.properties.visible != m_Visibility->original)
            {
                m_Visibility->conflicted = true;
            }
        }
    }

    // 用原始字符串查找. 仅折叠 ASCII 字母, UTF-8 的其它字节保持精确匹配.
    static bool MatchesQuery(std::string_view value, std::string_view query) noexcept
    {
        const auto fold = [](char c) { return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : static_cast<int>(c); };
        return !std::ranges::search(value, query, {}, fold, fold).empty();
    }

    // 保留同一文档中仍存活节点的展开状态, 只投影 UI 所需的字段.
    void ScenePanels::RefreshHierarchy(const Scene::Scene &scene)
    {
        const auto version = scene.Versions().document;
        if (m_Scene == scene.Id() && m_Revision == version)
        {
            return;
        }
        std::unordered_map<std::uint32_t, const Node *> previous;
        if (m_Scene == scene.Id())
        {
            previous.reserve(m_Nodes.size());
            for (const auto &node : m_Nodes)
            {
                previous.emplace(node.handle.index, &node);
            }
        }
        else
        {
            CancelHierarchyInput();
            m_Query.clear();
            m_ShownSelection.reset();
        }
        std::vector<Node> nodes;
        std::vector<std::optional<Scene::EntityId>> parents;
        scene.VisitEntities([&](Scene::EntityHandle handle, const Scene::EntityView &entity)
        {
            const auto old = previous.find(handle.index);
            const bool known = old != previous.end() && old->second->handle == handle;
            nodes.push_back({handle, entity.record.id, entity.record.properties.name, {},
                             !known || old->second->expanded, false, false, std::nullopt});
            parents.push_back(entity.record.parent);
        });
        // 等节点数组停止增长再借用 ID 字节. 访问顺序不保证父节点排在孩子前面, 故分两遍连接.
        std::unordered_map<std::string_view, std::size_t> byId;
        byId.reserve(nodes.size());
        for (std::size_t i = 0; i < nodes.size(); ++i)
        {
            byId.emplace(nodes[i].id, i);
        }
        std::vector<std::size_t> roots;
        for (std::size_t i = 0; i < nodes.size(); ++i)
        {
            if (parents[i])
            {
                nodes[i].parent = byId.at(*parents[i]);
                nodes[*nodes[i].parent].children.push_back(i);
            }
            else
            {
                roots.push_back(i);
            }
        }
        m_Nodes = std::move(nodes);
        m_Roots = std::move(roots);
        m_Scene = scene.Id();
        m_Revision = version;
        m_RowsDirty = true;
    }

    // 搜索时暂时遍历全部节点, 逆序把匹配标记传到父节点. 不改变手动折叠的原始状态.
    void ScenePanels::RebuildVisibleRows()
    {
        const bool filtering = !m_Query.empty();
        std::vector<Row> pending;
        const auto push = [&](const std::vector<std::size_t> &children, std::size_t depth)
        {
            for (auto i = children.rbegin(); i != children.rend(); ++i)
            {
                pending.push_back({*i, depth});
            }
        };
        m_Rows.clear();
        push(m_Roots, 0);
        while (!pending.empty())
        {
            const auto row = pending.back();
            pending.pop_back();
            m_Rows.push_back(row);
            auto &node = m_Nodes[row.node];
            node.matches = !filtering || MatchesQuery(node.name, m_Query) || MatchesQuery(node.id, m_Query);
            node.included = node.matches;
            if (filtering || node.expanded)
            {
                push(node.children, row.depth + 1);
            }
        }
        if (filtering)
        {
            // 父行总在后代之前. 逆序只传播 included, 保留 matches 区分直接命中与路径上的祖先.
            for (auto it = m_Rows.rbegin(); it != m_Rows.rend(); ++it)
            {
                const auto &node = m_Nodes[it->node];
                if (node.included && node.parent)
                {
                    m_Nodes[*node.parent].included = true;
                }
            }
            std::erase_if(m_Rows, [&](const Row &row) { return !m_Nodes[row.node].included; });
        }
        m_MaxDepth = 0;
        for (const auto &row : m_Rows)
        {
            m_MaxDepth = std::max(m_MaxDepth, row.depth);
        }
        m_RowsDirty = false;
    }

    // 对当前选择只展开它的祖先, 保留其它分支的折叠偏好.
    void ScenePanels::Reveal(Scene::EntityHandle target)
    {
        const auto found = std::ranges::find(m_Nodes, target, &Node::handle);
        if (found != m_Nodes.end())
        {
            for (auto parent = found->parent; parent; parent = m_Nodes[*parent].parent)
            {
                auto &node = m_Nodes[*parent];
                m_RowsDirty |= !node.expanded;
                node.expanded = true;
            }
        }
    }

    // 变长缓冲由面板持有. ImGui 在写入前通知需要的实际字节数, 包括粘贴和撤销文字.
    static bool TextInput(const char *label, const char *hint, std::string &value, ImGuiInputTextFlags flags = 0)
    {
        const auto resize = [](ImGuiInputTextCallbackData *data)
        {
            auto &text = *static_cast<std::string *>(data->UserData);
            text.resize(static_cast<std::size_t>(data->BufTextLen));
            data->Buf = text.data();
            return 0;
        };
        return ImGui::InputTextWithHint(label, hint, value.data(), value.capacity() + 1,
            flags | ImGuiInputTextFlags_CallbackResize, resize, &value);
    }

    // 草稿只在原字段仍匹配时有效, 按钮和回车合并成一次确认.
    void ScenePanels::DrawRename(const Scene::EntityRecord &record, WorkspaceFrame &frame)
    {
        if (!ImGui::BeginPopup("Rename entity"))
        {
            m_Rename.reset();
            return;
        }
        if (!m_Rename || m_Rename->original != record.properties.name || ImGui::IsKeyPressed(ImGuiKey_Escape, false))
        {
            ImGui::CloseCurrentPopup();
        }
        else
        {
            ImGui::TextUnformatted("Rename");
            if (ImGui::IsWindowAppearing())
            {
                ImGui::SetKeyboardFocusHere();
            }
            ImGui::SetNextItemWidth(std::min(18.f * ImGui::GetFontSize(), ImGui::GetMainViewport()->Size.x * 0.7f));
            const bool enter = TextInput("##Name", "(Unnamed)", m_Rename->name,
                ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
            if (ImGui::Button("Apply") || enter)
            {
                frame.hierarchy = std::move(*m_Rename);
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel"))
            {
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::EndPopup();
    }

    static constexpr char EntityPayload[] = "Physara.Hierarchy";

    // 放下目标独立于源控件, 因此落回自身也能给出明确拒因. 空白区没有落点.
    static void DropTarget(const MoveEntity &source, std::optional<Scene::EntityHandle> parent, WorkspaceFrame &frame)
    {
        const ImRect rect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
        if (ImGui::BeginDragDropTargetCustom(rect, ImGui::GetID("Parent")))
        {
            // 默认只在交付时返回载荷. 悬停预览不提交, 源身份和版本始终来自按下时的面板记录.
            if (ImGui::AcceptDragDropPayload(EntityPayload))
            {
                frame.hierarchy = MoveEntity{source.entity, parent, source.revision};
            }
            ImGui::EndDragDropTarget();
        }
    }

    // 只提交新增类型与文档身份, 默认属性由命令层从当前主 View 取值.
    static void DrawAdd(Scene::SceneId scene, WorkspaceFrame &frame)
    {
        if (ImGui::Button("Add"))
        {
            ImGui::OpenPopup("Add at root");
        }
        if (ImGui::BeginPopup("Add at root"))
        {
            ImGui::TextDisabled("Add at root");
            const auto item = [&](const char *label, EntityKind kind)
            {
                if (ImGui::MenuItem(label))
                {
                    frame.hierarchy = AddEntity{scene, kind};
                }
            };
            item("Empty Group", EntityKind::Group);
            item("Camera", EntityKind::Camera);
            ImGui::Separator();
            item("Directional Light", EntityKind::Directional);
            item("Point Light", EntityKind::Point);
            item("Spot Light", EntityKind::Spot);
            ImGui::EndPopup();
        }
    }

    // 占位和缺字转义仅用于提示. 查询与改名仍读取未处理的原文.
    static std::string IdentityText(std::string_view name, std::string_view id)
    {
        return PanelUi::Display(name.empty() ? "(Unnamed)" : name) + "  [" + PanelUi::Display(id) + "]";
    }

    // 正文与控件 ID 分离. 传入完整区间, 保留名称中的字面井号, 让省略号适应实际栏宽.
    static void DrawLabel(ImVec2 start, float width, std::string_view display)
    {
        if (width > 0.f)
        {
            const ImVec2 end{start.x + width, start.y + ImGui::GetTextLineHeight()};
            ImGui::RenderTextEllipsis(ImGui::GetWindowDrawList(), start, end, end.x,
                                      display.data(), display.data() + display.size(), nullptr);
        }
    }

    // 拖动时显示根级落点, 平时展示实际选中对象. 两种状态共用一行, 树不会随拖动上下跳动.
    bool ScenePanels::DrawLocation(const Scene::EntityRecord *record, WorkspaceFrame &frame)
    {
        const auto width = ImGui::GetContentRegionAvail().x;
        if (m_Drag && ImGui::GetDragDropPayload())
        {
            ImGui::TextUnformatted(width >= ImGui::CalcTextSize("Drop at root").x ? "Drop at root" : "Root");
            DropTarget(*m_Drag, std::nullopt, frame);
            return false;
        }

        ImGui::TextDisabled("Root");
        PanelUi::Tooltip("Drag a row here to move it to the root and keep its world pose.");
        ImGui::SameLine();
        const auto space = ImGui::GetContentRegionAvail().x;
        if (!record && space >= ImGui::CalcTextSize("No selection").x)
        {
            ImGui::TextDisabled("No selection");
            return false;
        }
        const auto padding = 2.f * ImGui::GetStyle().FramePadding.x;
        ImGui::BeginDisabled(!record);
        const bool locate = ImGui::SmallButton(space >= ImGui::CalcTextSize("Locate").x + padding ? "Locate" : "Go");
        ImGui::EndDisabled();
        if (!record)
        {
            PanelUi::Tooltip("Select an entity to locate it.");
            return false;
        }

        const auto identity = IdentityText(record->properties.name, record->id);
        PanelUi::Tooltip("Clear search and reveal " + identity);
        const auto available = space - ImGui::GetItemRectSize().x - ImGui::GetStyle().ItemSpacing.x;
        if (available >= 2 * ImGui::GetFontSize())
        {
            ImGui::SameLine();
            const auto &name = record->properties.name;
            const auto display = ImGui::CalcTextSize(identity.c_str()).x <= available ?
                identity : PanelUi::Display(name.empty() ? "(Unnamed)" : name);
            DrawLabel(ImGui::GetCursorScreenPos(), available, display);
            ImGui::Dummy({available, ImGui::GetTextLineHeight()});
            PanelUi::Tooltip(identity);
        }
        return locate;
    }

    // 添加只依赖当前文档. 其余动作及弹层的控件 ID 还要绑定选中实体, 换目标后旧释放不会激活新行.
    bool ScenePanels::DrawActions(const WorkspaceState &state, WorkspaceFrame &frame, const char *deleteReason,
                                  bool editable, bool &reveal)
    {
        const auto &style = ImGui::GetStyle();
        const auto gap = style.ItemSpacing.x;
        const auto width = ImGui::GetContentRegionAvail().x;
        const auto selected = state.selection;
        const auto entity = selected ? state.scene->Get(*selected) : std::nullopt;
        ImGui::BeginDisabled(!editable);
        DrawAdd(m_Scene, frame);
        ImGui::EndDisabled();
        if (!editable)
        {
            PanelUi::Tooltip(state.frozen ? "Opening a scene" : "Finish the current interaction first");
        }

        const auto button = [&](const char *label) { return ImGui::CalcTextSize(label).x + 2 * style.FramePadding.x; };
        const float buttons = button("Add") + button("Edit") + gap;
        const bool compact = width < buttons + gap + ImGui::GetFrameHeight() +
            style.ItemInnerSpacing.x + ImGui::CalcTextSize("Visible").x;
        if (width >= buttons)
        {
            ImGui::SameLine();
        }
        PushEntityId(selected.value_or(Scene::EntityHandle{}));
        ImGui::BeginDisabled(!entity || !editable);
        if (ImGui::Button("Edit"))
        {
            ImGui::OpenPopup("Entity actions");
        }
        if (deleteReason)
        {
            PanelUi::Tooltip(deleteReason);
        }
        // Visible 仅控制目标本身. 过窄时与重命名及删除一起放入 Edit 弹层.
        // 仅由本轮实际绘制且持续激活的同一控件续接. 收起弹层, 换目标或失去资格都不能转交旧释放.
        auto activation = std::exchange(m_Visibility, std::nullopt);
        const auto visibility = [&]
        {
            const bool original = entity && entity->record.properties.visible;
            // checked 只供本轮显示和检测确认. 鼠标释放时它可能已反映别的编辑, 不能据此重建按下时的意图.
            bool checked = original;
            const bool changed = ImGui::Checkbox("Visible", &checked);
            if (editable && entity)
            {
                // 键盘可以在激活当轮确认. 鼠标在松开时才确认, 此时交由命令层核对按下时的值.
                if (ImGui::IsItemActivated() || ImGui::IsItemClicked())
                {
                    activation = SetEntityVisibility{*selected, original};
                }
                if (changed && activation && activation->entity == selected)
                {
                    frame.hierarchy = *activation;
                }
                else if (ImGui::IsItemActive())
                {
                    m_Visibility = activation;
                }
            }
            PanelUi::Tooltip("Only this entity. Children keep their own visibility.");
        };
        bool erase = false;
        bool rename = false;
        if (entity && ImGui::BeginPopup("Entity actions"))
        {
            const auto &record = entity->record;
            const auto &name = record.properties.name;
            const auto identity = IdentityText(name, record.id);
            const auto limit = std::min(18.f * ImGui::GetFontSize(), ImGui::GetMainViewport()->WorkSize.x * 0.7f);
            const auto labelWidth = std::min(limit, ImGui::CalcTextSize(identity.c_str()).x);
            DrawLabel(ImGui::GetCursorScreenPos(), labelWidth, identity);
            ImGui::Dummy({labelWidth, ImGui::GetTextLineHeight()});
            PanelUi::Tooltip(identity);
            ImGui::Separator();
            const bool singleLine = name.find_first_of("\r\n\0", 0, 3) == std::string::npos;
            rename = ImGui::MenuItem("Rename", nullptr, false, singleLine);
            if (!singleLine)
            {
                PanelUi::Tooltip("Cannot edit a name with line breaks or embedded nulls in a single line.");
            }
            if (compact)
            {
                visibility();
            }
            erase = ImGui::MenuItem("Delete", "Delete", false, !deleteReason);
            PanelUi::Tooltip("Delete subtree, including source nodes moved outside an instance.");
            if (state.editError)
            {
                ImGui::PushTextWrapPos(18.f * ImGui::GetFontSize());
                ImGui::TextDisabled("Last edit");
                PanelUi::Issue(state.editError->View());
                ImGui::PopTextWrapPos();
            }
            ImGui::EndPopup();
        }
        if (entity && rename)
        {
            const auto &name = entity->record.properties.name;
            m_Rename = RenameEntity{*selected, name, name};
            ImGui::OpenPopup("Rename entity");
        }
        if (entity)
        {
            DrawRename(entity->record, frame);
        }
        if (!compact)
        {
            ImGui::SameLine();
            visibility();
        }
        ImGui::EndDisabled();

        if (DrawLocation(entity ? &entity->record : nullptr, frame))
        {
            m_Query.clear();
            m_RowsDirty = true;
            reveal = true;
        }
        PopEntityId();
        return erase;
    }

    bool ScenePanels::DrawHierarchy(const WorkspaceState &state, WorkspaceFrame &frame, const char *deleteReason)
    {
        if (!state.scene)
        {
            CancelHierarchyInput();
            ImGui::TextUnformatted("No scene document.");
            return false;
        }
        RefreshHierarchy(*state.scene);
        const auto selected = state.selection;
        const bool editable = state.allowActions && state.view && !state.frozen &&
                              !state.navigating && !state.gizmoActive;
        // 改名允许无关字段先行提交, DrawRename 另核对原名. 拖动还依赖整条父链, 按文档版本取消.
        if (!editable || selected != m_ShownSelection)
        {
            m_Rename.reset();
            m_Visibility.reset();
        }
        if (!editable || (m_Drag && (m_Drag->revision != m_Revision || m_Drag->entity != selected)) ||
            ImGui::IsKeyPressed(ImGuiKey_Escape, false))
        {
            m_Drag.reset();
            m_Visibility.reset();
        }
        bool reveal = selected && selected != m_ShownSelection;
        m_ShownSelection = selected;
        ImGui::BeginDisabled(!state.allowActions);
        ImGui::PushID(static_cast<int>(m_Scene.generation));
        ImGui::PushID(static_cast<int>(m_Scene.generation >> 32));
        const auto &style = ImGui::GetStyle();
        const float gap = style.ItemSpacing.x;
        const float width = ImGui::GetContentRegionAvail().x;
        const float clearWidth = ImGui::GetFrameHeight();
        const auto fieldWidth = std::max(1.f, width - clearWidth - gap);
        const bool compact = fieldWidth < ImGui::CalcTextSize("Find name or ID").x + style.FramePadding.x * 2;
        ImGui::SetNextItemWidth(fieldWidth);
        if (TextInput("##Find", compact ? "Find" : "Find name or ID", m_Query))
        {
            m_RowsDirty = true;
            reveal = selected && m_Query.empty();
        }
        if (compact && !ImGui::IsItemActive())
        {
            PanelUi::Tooltip("Find by name or ID, including hidden entities.");
        }
        ImGui::SameLine();
        if (ImGui::Button("X", {clearWidth, 0}))
        {
            m_Query.clear();
            m_RowsDirty = true;
            reveal = selected.has_value();
        }
        PanelUi::Tooltip("Clear search");
        const bool erase = DrawActions(state, frame, deleteReason, editable, reveal);
        // 视口可以选中查询之外的实体. 保留正在输入的查询, 由显式定位解除过滤.
        if (reveal && m_Query.empty())
        {
            Reveal(*selected);
        }
        if (m_RowsDirty)
        {
            RebuildVisibleRows();
        }
        ImGui::Separator();
        if (ImGui::BeginChild("Tree", {0.f, 0.f}, ImGuiChildFlags_None))
        {
            if (m_Rows.empty())
            {
                ImGui::TextWrapped(m_Nodes.empty() ? "Empty scene. Use Add or File > Import Model." :
                    "No matches. Clear search or locate the current selection.");
            }
            else
            {
                DrawRows(state, frame, reveal, editable);
            }
        }
        ImGui::EndChild();
        // 根级和实体行都已检查过本轮释放. 在此之前清空来源会漏掉合法放下.
        if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
        {
            m_Drag.reset();
        }
        ImGui::PopID();
        ImGui::PopID();
        ImGui::EndDisabled();
        return erase;
    }

    // 叶节点将箭头列留给图标. 分支保留独立的展开箭头, 选择和拖动共享名称命中区.
    void ScenePanels::DrawRow(const WorkspaceState &state, WorkspaceFrame &frame, const Row &row, float indent,
                              bool reveal, bool editable)
    {
        const auto selection = state.selection;
        const auto *scene = state.scene;
        auto *icons = state.icons;
        const auto &style = ImGui::GetStyle();
        auto &node = m_Nodes[row.node];
        // ImGui 把 Indent(0) 解释为使用默认步长. 根行和没有缩进余量的行都跳过这对调用.
        if (indent > 0)
        {
            ImGui::Indent(indent);
        }
        PushEntityId(node.handle);
        auto flags = ImGuiTreeNodeFlags_NoTreePushOnOpen | ImGuiTreeNodeFlags_SpanAvailWidth |
                     ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick;
        const bool filtering = !m_Query.empty();
        const bool leaf = filtering || node.children.empty();
        if (leaf)
        {
            flags |= ImGuiTreeNodeFlags_Leaf;
        }
        if (selection == node.handle)
        {
            flags |= ImGuiTreeNodeFlags_Selected;
        }
        ImGui::SetNextItemOpen(filtering || node.expanded, ImGuiCond_Always);
        // 树节点保留完整命中宽度和箭头. 文字与图标分别绘制, 不改变控件及裁剪器的行高.
        const auto entity = scene->Get(node.handle);
        const auto start = ImGui::GetCursorScreenPos();
        const float spacing = ImGui::GetTreeNodeToLabelSpacing();
        const float gap = leaf ? 0.f : ImGui::GetFontSize() + style.ItemInnerSpacing.x;
        const bool light = icons && entity && entity->record.properties.light &&
            (leaf || ImGui::GetContentRegionAvail().x >= spacing + gap + 4 * ImGui::GetFontSize());
        const bool open = ImGui::TreeNodeEx("Entity", flags, "%s", "");
        const auto name = PanelUi::Display(node.name.empty() ? "(Unnamed)" : node.name);
        if (ImGui::IsItemVisible())
        {
            if (!node.matches)
            {
                ImGui::PushStyleColor(ImGuiCol_Text, style.Colors[ImGuiCol_TextDisabled]);
            }
            const bool hidden = entity && !entity->record.properties.visible;
            const auto left = start.x + spacing + (light ? gap : 0.f);
            DrawLabel({left, start.y}, ImGui::GetItemRectMax().x - left, hidden ? "[off] " + name : name);
            if (!node.matches)
            {
                ImGui::PopStyleColor();
            }
        }
        if (reveal && selection == node.handle)
        {
            const auto *draw = ImGui::GetWindowDrawList();
            if (ImGui::GetItemRectMin().y < draw->GetClipRectMin().y ||
                ImGui::GetItemRectMax().y > draw->GetClipRectMax().y)
            {
                ImGui::SetScrollHereY(0.5f);
            }
        }
        // Draw 只追加绘制命令. 后续点击, 展开状态和完整名称提示仍查询同一树节点.
        if (light && ImGui::IsItemVisible())
        {
            const float offset = leaf ? std::floor((spacing - ImGui::GetFontSize()) * 0.5f) : spacing;
            icons->Draw(Icon::Light, {start.x + offset, start.y}, ImGui::GetFontSize());
        }
        const bool arrow = !leaf && ImGui::GetIO().MousePos.x < start.x + spacing;
        if (state.allowActions && ImGui::IsItemClicked() && !arrow && !ImGui::IsItemToggledOpen())
        {
            frame.selection = node.handle;
            if (editable)
            {
                m_Drag = MoveEntity{node.handle, std::nullopt, m_Revision};
            }
        }
        if (state.allowActions && !leaf && open != node.expanded)
        {
            node.expanded = open;
            m_RowsDirty = true;
        }
        if (m_Drag)
        {
            DropTarget(*m_Drag, node.handle, frame);
            if (m_Drag->entity == node.handle && ImGui::BeginDragDropSource(
                    ImGuiDragDropFlags_SourceNoHoldToOpenOthers))
            {
                // 源身份和文档版本由面板保管. 跨过裁剪区时仍只接受同一次拖动.
                ImGui::SetDragDropPayload(EntityPayload, nullptr, 0);
                ImGui::Text("Keep world pose: %s", name.c_str());
                ImGui::EndDragDropSource();
            }
        }
        else if (ImGui::IsItemHovered())
        {
            PanelUi::Tooltip(IdentityText(node.name, node.id) +
                (node.matches ? "\nDrag onto a parent or Root." : "\nAncestor of a search result."));
        }
        PopEntityId();
        if (indent > 0)
        {
            ImGui::Unindent(indent);
        }
    }

    // 只在明确定位或选择变化时把目标加入裁剪范围, 后续由用户自由滚动.
    void ScenePanels::DrawRows(const WorkspaceState &state, WorkspaceFrame &frame, bool reveal, bool editable)
    {
        const auto selection = state.selection;
        // 在整棵展开树上统一压缩缩进. 扣除箭头后至少留出三分之二给名称和选择,
        // 只滚动列表时步长不随裁剪范围变化.
        const float labelSpace = ImGui::GetContentRegionAvail().x - ImGui::GetTreeNodeToLabelSpacing();
        const float steps = static_cast<float>(std::max(std::size_t{1}, m_MaxDepth));
        const float step = std::min(ImGui::GetStyle().IndentSpacing, std::max(0.f, labelSpace) / (3.f * steps));
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(m_Rows.size()));
        if (reveal)
        {
            // 把目标行加入这次裁剪范围, 才能用它的实际行高定位原来在屏幕外的项.
            const auto row = std::ranges::find_if(m_Rows, [&](const Row &item)
            {
                return m_Nodes[item.node].handle == selection;
            });
            if (row != m_Rows.end())
            {
                clipper.IncludeItemByIndex(static_cast<int>(row - m_Rows.begin()));
            }
        }
        while (clipper.Step())
        {
            for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i)
            {
                const auto &row = m_Rows[static_cast<std::size_t>(i)];
                DrawRow(state, frame, row, static_cast<float>(row.depth) * step, reveal, editable);
            }
        }
    }
}
