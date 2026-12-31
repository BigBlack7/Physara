#include "DirectoryView.hpp"

/// @file
/// @brief 从当前目录快照生成树和检索结果. 列表与网格只为当前裁剪区域绘制条目和请求预览.

#include <algorithm>
#include <cmath>
#include <string_view>
#include <utility>

#include <imgui.h>
#include <imgui_internal.h>

#include "ImGui/AssetThumbnails.hpp"
#include "ImGui/EditorIcons.hpp"
#include "PanelUi.hpp"
#include "Workspace.hpp"

namespace Physara::Editor::Detail
{
    // 与索引统一使用正斜线和原始 UTF-8. 缺字替代仅发生在显示边界.
    static std::string DirectoryText(const std::filesystem::path &path)
    {
        const auto bytes = path.generic_u8string();
        return {reinterpret_cast<const char *>(bytes.data()), bytes.size()};
    }

    // 按完整组件限定选择器的起点, 同前缀的相邻目录不能带入.
    static bool SceneDirectory(const std::filesystem::path &path)
    {
        const auto text = DirectoryText(path);
        return text == "Assets/Scenes" || text.starts_with("Assets/Scenes/");
    }

    void DirectoryView::StartChooser(const std::filesystem::path &directory)
    {
        *this = DirectoryView{};
        m_Chooser = true;
        m_Root = "Assets/Scenes";
        m_Directory = SceneDirectory(directory) ? directory : std::filesystem::path("Assets/Scenes");
    }

    // 分类根同时限制面包屑和目录树. 只继承同类子目录, 其它状态随新选择器重置.
    void DirectoryView::StartAssetChooser(Asset::CatalogKind kind, const std::filesystem::path &directory)
    {
        *this = DirectoryView{};
        m_Chooser = true;
        m_Category = kind;
        m_Root = kind == Asset::CatalogKind::Model ? "Assets/Models" :
                 kind == Asset::CatalogKind::Image ? "Assets/Textures" : "Assets/Environments";
        m_Directory = DirectoryText(directory).starts_with(DirectoryText(m_Root) + '/') ? directory : m_Root;
    }

    bool DirectoryView::Current() const noexcept
    {
        return m_LastFrame == ImGui::GetFrameCount();
    }

    void DirectoryView::Interrupt() noexcept
    {
        ++m_Epoch;
        m_Pressed = m_Clicked = 0;
        m_Double = m_OpenPress = false;
    }

    void DirectoryView::Locate(const BrowserAsset &source)
    {
        m_Locate = source;
        m_Scene.reset();
        m_Type = 0;
        m_Query = {};
        m_Dirty = true;
        Interrupt();
    }

    // 进入新目录时从首行显示, 保留检索条件. 是否仍可操作原资产取决于新的结果集.
    void DirectoryView::Navigate(const std::filesystem::path &path)
    {
        m_Directory = path;
        m_Notice.clear();
        m_Locate.reset();
        m_Scene.reset();
        m_Scroll = m_RevealTree = m_Dirty = true;
        m_Reveal = 0;
        Interrupt();
    }

    // 一次发布只替换索引, 不把当前筛选投影当成完整目录的缺失证据.
    void DirectoryView::Bind(const AssetBrowser &browser, const Asset::CatalogSnapshot *snapshot)
    {
        if (m_Index != browser.Index())
        {
            m_Index = browser.Index();
            m_Notice.clear();
            m_RevealTree = true;
            Interrupt();
            m_Dirty = true;
            m_Results.clear();
            if (m_Index)
            {
                const auto &root = m_Root;
                while (m_Directory != root && !m_Index->Contains(m_Directory))
                {
                    m_Directory = m_Directory.parent_path();
                    m_Notice = "Previous folder unavailable. Showing its parent.";
                    m_Scroll = m_RevealTree = true;
                    m_Reveal = 0;
                }
                if (!m_Category && m_Scene && snapshot && !snapshot->scenes.issue &&
                    std::ranges::none_of(m_Index->items, [&](const auto &row)
                    {
                        return row.IsScene() && row.path == *m_Scene;
                    }))
                {
                    m_Scene.reset();
                }
            }
        }
        if (!m_Index || !m_Locate)
        {
            return;
        }
        // 有索引后消费一次定位. 部分扫描未找到时给出重试提示, 后续发布不再自动抢回位置.
        const auto target = std::move(*m_Locate);
        m_Locate.reset();
        const auto match = std::ranges::find_if(m_Index->items, [&](const auto &row) { return row.Matches(target); });
        if (match == m_Index->items.end())
        {
            m_Notice = snapshot && snapshot->issue ? "Partial catalog. Refresh to locate source." :
                                                    "Source is missing from the catalog.";
            return;
        }
        auto folder = match->path.parent_path();
        if (m_Index->Contains(folder))
        {
            Navigate(folder);
        }
        else
        {
            // 导航记录截断时从根检索, 仍保留选中模型的精确拼写和源 scene.
            Navigate("Assets");
            m_Type = 2 + static_cast<int>(target.kind);
        }
        Filter();
        const auto position = static_cast<std::size_t>(match - m_Index->items.begin());
        m_Reveal = std::size_t(std::ranges::find(m_Results, position) - m_Results.begin());
    }

    // 与筛选框的选项顺序对应. 0 在控件中表示不限类型, 条目中仅目录使用该值.
    static int FileType(const BrowserEntry &row) noexcept
    {
        if (row.IsScene())
        {
            return 1;
        }
        if (row.kind == Asset::CatalogKind::Model)
        {
            return 2;
        }
        if (row.kind == Asset::CatalogKind::Image)
        {
            return 3;
        }
        if (row.kind == Asset::CatalogKind::Environment)
        {
            return 4;
        }
        return 0;
    }

    // 无条件时显示直接子项. 有任一条件时在当前子树中找文件, 路径和类型必须同时匹配.
    void DirectoryView::Filter()
    {
        if (!m_Dirty || !m_Index)
        {
            return;
        }
        m_Results.clear();
        const auto prefix = DirectoryText(m_Directory) + '/';
        const bool recursive = m_Query[0] || m_Type;
        for (std::size_t i = 0; i < m_Index->items.size(); ++i)
        {
            const auto &row = m_Index->items[i];
            if (!row.text.starts_with(prefix) || (m_Category && !row.directory && row.kind != m_Category))
            {
                continue;
            }
            if (recursive)
            {
                if (row.directory || (m_Type && m_Type != FileType(row)) ||
                    (m_Query[0] && !ImStristr(row.text.c_str(), nullptr, m_Query.data(), nullptr)))
                {
                    continue;
                }
            }
            else if (row.text.find('/', prefix.size()) != std::string::npos)
            {
                continue;
            }
            m_Results.push_back(i);
        }
        m_Dirty = false;
    }

    const BrowserEntry *DirectoryView::SelectedScene() const
    {
        return m_Category ? nullptr : Chosen();
    }

    // 场景行和目录都没有资产种类. 即使选中路径仍在结果中, 也要排除同名替代目录.
    const BrowserEntry *DirectoryView::Chosen() const
    {
        if (m_Scene && m_Index)
        {
            for (const auto i : m_Results)
            {
                const auto &row = m_Index->items[i];
                if (!row.directory && row.kind == m_Category && row.path == *m_Scene)
                {
                    return &row;
                }
            }
        }
        return nullptr;
    }

    const BrowserEntry *DirectoryView::Visible(const BrowserAsset &target) const
    {
        if (m_Index)
        {
            for (const auto i : m_Results)
            {
                const auto &row = m_Index->items[i];
                if (row.Matches(target))
                {
                    return &row;
                }
            }
        }
        return nullptr;
    }

    bool DirectoryView::Accepts(const AssetBrowser &browser, const AssetBrowserIntent &intent) const
    {
        using enum AssetBrowserAction;
        if (intent.action == RefreshCatalog || intent.action == CancelCatalog)
        {
            return true;
        }
        if (m_LastFrame != ImGui::GetFrameCount())
        {
            return false;
        }
        // 取消的是已受理的计划. 部分刷新或索引暂不可用时, 仍可按原文档和候选号退出.
        if (intent.action == Cancel)
        {
            return browser.CanCancel(intent.document, intent.candidate);
        }
        if (!m_Index || m_Index != browser.Index())
        {
            return false;
        }
        if (intent.action == Select)
        {
            return intent.target ? Visible(*intent.target) != nullptr : SelectedScene() != nullptr;
        }
        if (intent.action == Confirm || intent.action == PlanReplacement)
        {
            const auto &status = browser.Status();
            return status.target && status.candidate == intent.candidate && Visible(*status.target);
        }
        // 同一行允许目录规则已证明的别名. 行本身只标识模型文件, 还须核对导入时的源 scene.
        const auto &selected = browser.Selection();
        return selected && intent.target && intent.target->scene == selected->scene &&
               Visible(*selected) && Visible(*selected) == Visible(*intent.target);
    }

    // 路径过长时保留回上层和完整的祖先菜单, 不能用显示截断的字符串反推路径.
    void DirectoryView::Breadcrumbs(float width)
    {
        const auto &root = m_Root;
        std::vector<std::filesystem::path> chain;
        float required = 0.f;
        for (auto dir = m_Directory; !dir.empty(); dir = dir.parent_path())
        {
            chain.push_back(dir);
            const auto label = PanelUi::Display(DirectoryText(dir.filename()));
            required += ImGui::CalcTextSize(label.c_str()).x + ImGui::GetFontSize() * 2.f;
            if (dir == root)
            {
                break;
            }
        }
        std::ranges::reverse(chain);
        const bool compact = required > width;
        if (compact && chain.size() > 1)
        {
            if (ImGui::SmallButton("...##ancestors"))
            {
                ImGui::OpenPopup("Ancestors");
            }
            if (ImGui::BeginPopup("Ancestors"))
            {
                for (std::size_t i = 0; i + 1 < chain.size(); ++i)
                {
                    ImGui::PushID(static_cast<int>(i));
                    if (PanelUi::SelectText(PanelUi::Display(DirectoryText(chain[i])), false))
                    {
                        Navigate(chain[i]);
                    }
                    ImGui::PopID();
                }
                ImGui::EndPopup();
            }
            ImGui::SameLine();
        }
        for (std::size_t i = compact ? chain.size() - 1 : 0; i < chain.size(); ++i)
        {
            const auto name = PanelUi::Display(DirectoryText(chain[i].filename()));
            if (i + 1 == chain.size())
            {
                const auto at = ImGui::GetCursorScreenPos();
                const float end = at.x + std::max(ImGui::GetFontSize(), compact ? width - 4.f * ImGui::GetFontSize() :
                    ImGui::CalcTextSize(name.c_str()).x);
                ImGui::Dummy({end - at.x, ImGui::GetTextLineHeight()});
                ImGui::RenderTextEllipsis(ImGui::GetWindowDrawList(), at, {end, at.y + ImGui::GetTextLineHeight()},
                                          end, name.data(), name.data() + name.size(), nullptr);
                PanelUi::Tooltip(PanelUi::Display(DirectoryText(chain[i])));
                break;
            }
            ImGui::PushID(static_cast<int>(i));
            const auto p = ImGui::GetCursorScreenPos();
            if (ImGui::InvisibleButton("##up", ImGui::CalcTextSize(name.c_str()), ImGuiButtonFlags_EnableNav))
            {
                Navigate(chain[i]);
            }
            ImGui::GetWindowDrawList()->AddText(p, ImGui::GetColorU32(ImGuiCol_TextLink), name.c_str());
            ImGui::PopID();
            ImGui::SameLine();
            ImGui::TextDisabled("/");
            ImGui::SameLine();
        }
    }

    // 最近请求失败或取消时仍可能有旧结果. 分列两侧扫描问题和仅影响导航的截断.
    static void CatalogStatus(const WorkspaceState &state, const std::string &notice)
    {
        const auto catalog = state.assets->Catalog();
        const auto &data = catalog.published;
        const auto &issue = state.assetBrowser->Issue();
        const bool partial = data && (data->issue || data->scenes.issue || data->directoriesTruncated ||
                                      data->scenes.directoriesTruncated);
        const char *title = catalog.state == Asset::AssetState::Loading ? "Scanning" :
            catalog.failure || issue ? "Error" : catalog.state == Asset::AssetState::Cancelled ? "Cancelled" :
            partial ? "Partial" : !notice.empty() ? "Notice" : data ? "Ready" : "Waiting";
        // 状态按钮固定宽度. 即使后台发布了长错误也不移动刷新按钮或结果列表.
        if (ImGui::Button(title, {ImGui::GetFontSize() * 6.f, 0.f}))
        {
            ImGui::OpenPopup("Catalog status");
        }
        PanelUi::Tooltip("Show catalog status");
        if (ImGui::BeginPopup("Catalog status"))
        {
            ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + ImGui::GetFontSize() * 20.f);
            ImGui::TextUnformatted(title);
            if (data && catalog.state != Asset::AssetState::CpuReady)
            {
                ImGui::TextUnformatted("Displaying the last published results.");
            }
            if (!notice.empty())
            {
                ImGui::TextUnformatted(notice.c_str());
            }
            if (issue)
            {
                PanelUi::Issue(issue->View());
            }
            if (catalog.failure)
            {
                PanelUi::Issue(catalog.failure->description.View());
            }
            if (data && data->issue)
            {
                ImGui::TextUnformatted("Models, textures and environments");
                PanelUi::Issue(data->issue->description.View(), true);
            }
            if (data && data->scenes.issue)
            {
                ImGui::TextUnformatted("Scenes");
                PanelUi::Issue(data->scenes.issue->description.View(), true);
            }
            if (data && (data->directoriesTruncated || data->scenes.directoriesTruncated))
            {
                ImGui::TextUnformatted("Folder list truncated. Search from the root to find more files.");
            }
            ImGui::PopTextWrapPos();
            ImGui::EndPopup();
        }
    }

    // 筛选重算结果并回到起点. 布局和缩放只改变排布, 以原首行的来源定位.
    void DirectoryView::Toolbar(const WorkspaceState &state, WorkspaceFrame &frame)
    {
        const auto em = ImGui::GetFontSize();
        const auto gap = ImGui::GetStyle().ItemSpacing.x;
        const float width = ImGui::GetContentRegionAvail().x;
        const float type = m_Chooser ? 0.f : em * 10.f + gap;
        const float zoom = m_Grid ? 6.f * em + gap : 0.f;
        const float buttons = type + zoom + 5.f * em + gap;
        const bool wrap = width < buttons + 6.f * em;
        ImGui::SetNextItemWidth(wrap ? -1.f : width - buttons);
        bool changed = ImGui::InputTextWithHint("##search", m_Chooser && !m_Category ? "Search scenes" : "Search project paths",
                                                m_Query.data(), m_Query.size());
        if (!wrap)
        {
            ImGui::SameLine();
        }
        if (!m_Chooser)
        {
            constexpr const char *types[] = {"All types", "Scenes", "Models", "Textures", "Environments"};
            ImGui::SetNextItemWidth(std::min(10.f * em, width));
            changed |= ImGui::Combo("##type", &m_Type, types, IM_ARRAYSIZE(types));
            if (width >= type + 5.f * em)
            {
                ImGui::SameLine();
            }
        }
        if (changed)
        {
            m_Locate.reset();
            m_Notice.clear();
            m_Dirty = m_Scroll = true;
            m_Reveal = 0;
            Interrupt();
        }
        if (ImGui::Button(m_Grid ? "List" : "Grid", {5.f * em, 0.f}))
        {
            m_Grid = !m_Grid;
            m_Scroll = true;
            m_Reveal = m_First;
            Interrupt();
        }
        if (m_Grid)
        {
            if (width >= type + 11.f * em + gap)
            {
                ImGui::SameLine();
            }
            ImGui::SetNextItemWidth(6.f * em);
            if (ImGui::SliderFloat("##zoom", &m_Zoom, 5.f, 13.f, "Size %.1f", ImGuiSliderFlags_AlwaysClamp))
            {
                m_Scroll = true;
                m_Reveal = m_First;
                Interrupt();
            }
        }
        const auto catalog = state.assets->Catalog();
        const bool scanning = catalog.state == Asset::AssetState::Loading;
        const bool wide = width > 28.f * em;
        if (ImGui::Button("Tree", {4.f * em, 0.f}))
        {
            if (width < 23.f * em)
            {
                ImGui::OpenPopup("Folders");
            }
            else
            {
                m_Tree = !m_Tree;
            }
            m_RevealTree = true;
            Interrupt();
        }
        ImGui::SetNextWindowSize({16.f * em, 12.f * em});
        if (ImGui::BeginPopup("Folders"))
        {
            if (m_Index)
            {
                Tree(state);
                if (m_Enter)
                {
                    ImGui::CloseCurrentPopup();
                }
            }
            ImGui::EndPopup();
        }
        if (wide)
        {
            ImGui::SameLine();
            const float extent = width - 17.f * em - 3.f * gap;
            const auto start = ImGui::GetCursorScreenPos();
            ImGui::PushClipRect(start, {start.x + extent, start.y + ImGui::GetFrameHeight()}, true);
            ImGui::BeginGroup();
            ImGui::AlignTextToFramePadding();
            Breadcrumbs(extent);
            ImGui::EndGroup();
            ImGui::PopClipRect();
            ImGui::SameLine(width - 13.f * em - gap + ImGui::GetCursorPosX());
        }
        else if (width > 17.f * em + 2.f * gap)
        {
            ImGui::SameLine();
        }
        // 补扫可能紧接旧轮开始. 用本次布局的请求号区分按钮, 使旧按钮已捕获的按下无法在新轮释放生效.
        // 控件 ID 只在 ImGui 内配对, 实际取消仍传递完整请求号.
        // 滚轮可能让同批的按下留到下一轮. 换文档或请求时, 新按钮先等待自己的窗口交换.
        // 刷新与停止共用位置. 由请求号和文档决定取消对象, 不能从松开时的最新目录重新取号.
        const auto request = scanning ? catalog.request : Asset::RequestId{};
        if (m_ScanDocument != state.scene->Id() || m_ScanRequest != request)
        {
            m_ScanDocument = state.scene->Id();
            m_ScanRequest = request;
            m_ScanInput = {};
        }
        const bool previous = m_ScanInput.PreviousActivation(state.queuedAtSwap, state.activationInput, scanning);
        // 只有在途扫描有可取消的请求. 刷新只需普通交换, 停止须等当前请求的预览绘制完成.
        // 与文档弹窗共用窗口时只追加等待请求. 较早弹窗的完成票据不能替新扫描取得资格.
        const bool firstDecision = state.allowActions && scanning && !m_ScanInput.Presented() &&
                                   !ImGui::GetCurrentWindow()->Hidden;
        if (firstDecision)
        {
            frame.firstDecision = true;
        }
        ImGui::PushID(static_cast<int>(ImHashData(&catalog.request.value, sizeof(catalog.request.value))));
        ImGui::BeginDisabled(previous);
        if (m_ScanInput.Button(scanning ? "Stop scan" : "Refresh", 7.f * em))
        {
            frame.asset = AssetBrowserIntent{scanning ? AssetBrowserAction::CancelCatalog :
                                                       AssetBrowserAction::RefreshCatalog,
                                               m_ScanDocument, {}, 0, m_ScanRequest};
        }
        ImGui::EndDisabled();
        ImGui::PopID();
        PanelUi::Tooltip(firstDecision && state.activationInput.waitingForDesktop ? "Waiting for desktop presentation" :
                         scanning ? "Cancel scan" : "Refresh catalog");
        if (width > 13.f * em + gap)
        {
            ImGui::SameLine();
        }
        CatalogStatus(state, m_Notice);
        if (!wide)
        {
            Breadcrumbs(width);
        }
    }

    // 目录节点按实际父路径分组. 展开只改本视图, 切换目录在遍历结束后统一刷新检索结果.
    void DirectoryView::Tree(const WorkspaceState &state)
    {
        const auto draw = [&](auto &&self, const std::filesystem::path &path) -> void
        {
            const auto text = DirectoryText(path);
            const auto children = m_Index->children.find(path);
            const bool leaf = children == m_Index->children.end();
            const bool selected = path == m_Directory;
            ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
            if (leaf)
            {
                flags |= ImGuiTreeNodeFlags_Leaf;
            }
            if (selected)
            {
                flags |= ImGuiTreeNodeFlags_Selected;
            }
            if (m_RevealTree && (selected || DirectoryText(m_Directory).starts_with(text + '/')))
            {
                ImGui::SetNextItemOpen(true);
            }
            ImGui::PushID(static_cast<int>(ImHashData(text.data(), text.size())));
            const bool expanded = ImGui::TreeNodeEx("##dir", flags, "%s", "");
            if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
            {
                m_Enter = path;
            }
            if (ImGui::IsItemVisible())
            {
                auto position = ImGui::GetItemRectMin();
                const float em = ImGui::GetFontSize();
                position.x += ImGui::GetTreeNodeToLabelSpacing();
                if (state.icons && state.icons->Draw(Icon::Folder, position, em))
                {
                    position.x += em + 4.f;
                }
                const auto name = PanelUi::Display(DirectoryText(path.filename()));
                ImGui::GetWindowDrawList()->AddText(position, ImGui::GetColorU32(ImGuiCol_Text), name.c_str());
                PanelUi::Tooltip(PanelUi::Display(text));
            }
            if (selected && m_RevealTree)
            {
                ImGui::SetScrollHereY(0.5f);
            }
            if (expanded)
            {
                if (!leaf)
                {
                    for (const auto i : children->second)
                    {
                        self(self, m_Index->items[i].path);
                    }
                }
                ImGui::TreePop();
            }
            ImGui::PopID();
        };
        draw(draw, m_Root);
        m_RevealTree = false;
    }

    // 路径与来源说明已在命中时复制. 只有普通名额可能在后续布局换位, 缓存内的原因须在 Use 前读完.
    void DirectoryHint::Show(const WorkspaceFrame &frame) const
    {
        if (path.empty())
        {
            return;
        }
        const auto status = preview.FinalStatus(frame.thumbnailDemand);
        if (status.empty())
        {
            PanelUi::ShowTooltip(path);
        }
        else
        {
            PanelUi::ShowTooltip(path + "\n" + PanelUi::Display(status));
        }
    }

    // 每个可见模型图位只占一个矩形. 缺图块或仅露出图位边缘时, 取当前字体的 M 作为备用.
    // 字形仍在居中的标识区域内裁剪. 没有可用字形时保留行内类型文字.
    static IconQuad ModelMarker(EditorIcons *icons, ImVec2 position, float size)
    {
        if (icons)
        {
            const auto icon = icons->Quad(Icon::Mesh, position, size);
            if (icon.atlas)
            {
                return icon;
            }
        }
        auto *font = ImGui::GetFontBaked();
        const auto *glyph = font->FindGlyph('M');
        if (!glyph || !glyph->Visible)
        {
            return {};
        }
        const float scale = std::min(size, ImGui::GetFontSize()) / font->Size;
        const float width = (glyph->X1 - glyph->X0) * scale;
        const float height = (glyph->Y1 - glyph->Y0) * scale;
        const ImVec2 start{position.x + (size - width) * .5f, position.y + (size - height) * .5f};
        return {ImGui::GetFont()->OwnerAtlas->TexRef._TexData, start, {start.x + width, start.y + height},
                {glyph->U0, glyph->V0}, {glyph->U1, glyph->V1}, ImGui::GetColorU32(ImGuiCol_TextDisabled)};
    }

    // 同一个选择框覆盖图像与文字. 即使装饰暂不可用也保留类型和原始路径提示.
    static void DrawEntry(const WorkspaceState &state, WorkspaceFrame &frame, const BrowserEntry &row,
                          bool grid, bool selected, const BrowserAsset *options, ImVec2 pos,
                          float width, float height, DirectoryHint &hint)
    {
        const auto em = ImGui::GetFontSize();
        const auto side = std::max(1.f, std::min(width - 6.f, height - (grid ? 2.7f * em : 6.f)));
        const ImVec2 image{pos.x + (grid ? (width - side) * .5f : 3.f), pos.y + 3.f};
        PreviewDisplay preview;
        // 部分露出的行可能只有文字可见. 目录和场景没有加载种类, 不参与预览预算.
        const bool imageVisible = ImGui::IsRectVisible(image, {image.x + side, image.y + side});
        if (row.kind && state.thumbnails && imageVisible)
        {
            // 独立选择器从默认选项开始, 不能借用底栏同路径的显式 scene.
            BrowserAsset asset{row.path, *row.kind, {}};
            if (options)
            {
                asset.scene = options->scene;
                asset.inspected = options->inspected;
            }
            const auto scale = ImGui::GetIO().DisplayFramebufferScale;
            preview = state.thumbnails->RequestVisible(*state.assets, *state.assetBrowser,
                {std::move(asset), {}, false, selected}, side * std::max(scale.x, scale.y), frame.thumbnailDemand);
        }
        const auto icon = row.directory ? Icon::Folder : row.IsScene() ? Icon::Scene :
                          row.kind == Asset::CatalogKind::Model ? Icon::Mesh : Icon::Texture;
        auto *draw = ImGui::GetWindowDrawList();
        draw->PushClipRect(pos, {pos.x + width, pos.y + height}, true);
        const float iconSide = std::min(side, em * 3.f);
        const float inset = (side - iconSide) * .5f;
        const ImVec2 iconStart{image.x + inset, image.y + inset};
        const auto marker = icon == Icon::Mesh && imageVisible
            ? ModelMarker(state.icons, iconStart, iconSide) : IconQuad{};
        if (auto *texture = preview.image)
        {
            // AddImage 可能为 16 位索引另起一段. 记录追加前的列表顶点数, 不借用可能扩容的数组地址.
            if (preview.modelFallback)
            {
                *preview.modelFallback = {draw, draw->VtxBuffer.Size, marker};
            }
            // 模型占满方形画布. 极窄纹理缩到一个采样点后仍以原图宽高适配, 避免按缓存比例拉伸.
            const float scale = side / float(std::max(preview.width, preview.height));
            const ImVec2 size{std::max(1.f, preview.width * scale), std::max(1.f, preview.height * scale)};
            const ImVec2 start{image.x + (side - size.x) * .5f, image.y + (side - size.y) * .5f};
            draw->AddImage(texture->GetTexRef(), start, {start.x + size.x, start.y + size.y});
        }
        else if (marker.atlas)
        {
            draw->AddImage(marker.atlas->GetTexRef(), marker.start, marker.end, marker.uv0, marker.uv1, marker.color);
        }
        else if (state.icons && icon != Icon::Mesh)
        {
            state.icons->Draw(icon, iconStart, iconSide);
        }
        const float x = grid ? pos.x + 4.f : image.x + side + 7.f;
        const float y = grid ? image.y + side + 3.f : pos.y + (height - 2.1f * em) * .5f;
        const auto slash = row.text.rfind('/');
        const auto name = PanelUi::Display(std::string_view(row.text).substr(slash + 1));
        constexpr const char *types[] = {"Folder", "Scene", "Model", "Image", "EXR"};
        auto type = std::string(types[FileType(row)]);
        // 模型的类型和所在目录不随预览就绪而变. 用途与简化范围见悬停和详情, 避免为每行增加上传的字形.
        if (preview.image && row.kind != Asset::CatalogKind::Model)
        {
            // 纹理和 EXR 沿用 CPU 图像的显示用途. 顺延时跳过采样, 仍保留用途文字和悬停状态.
            type = row.kind == Asset::CatalogKind::Environment ? "EXR / 0 EV" : "Image / sRGB";
        }
        if (!row.directory)
        {
            const auto parent = row.path.parent_path();
            type += " / " + PanelUi::Display(DirectoryText(parent.filename()));
        }
        const float end = pos.x + width - 3.f;
        if (end > x)
        {
            // 外部文件名里的 ## 是可见正文, 明确指定结尾.
            ImGui::RenderTextEllipsis(draw, {x, y}, {end, y + em}, end,
                                      name.data(), name.data() + name.size(), nullptr);
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
            ImGui::RenderTextEllipsis(draw, {x, y + 1.1f * em}, {end, y + 2.1f * em}, end,
                                      type.data(), type.data() + type.size(), nullptr);
            ImGui::PopStyleColor();
        }
        draw->PopClipRect();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
        {
            // 悬停只在原 Selectable 上判断. 后到的选中项或大图仍能换走普通项的名额.
            hint = {PanelUi::Display(row.text), preview};
            // 同一文件可能有多个登记. 使用本行请求取得的版本, 避免借用详情列中另一个 scene 的状态.
            if (preview.sourceScene)
            {
                hint.path += "\nSource scene " + std::to_string(*preview.sourceScene) +
                             " / CPU revision " + std::to_string(preview.revision.value);
                // 仅在已有失败结果时省去材质说明, 为完整诊断留出空间. 上传顺延仍保留用途说明.
                // 状态或失败原因由 DirectoryHint::Show 在名额确定后追加, 此处只复制本行来源和说明.
                hint.path += preview.preparationFailed ? "\n3D preview unavailable" :
                    "\n3D preview: simplified light and materials."
                    "\nBlend uses coverage. Extension layers are omitted.";
            }
        }
    }

    // 整个条目共用一个命中区. 鼠标按下和释放跨帧配对, 键盘另查本轮激活归属.
    void DirectoryView::Item(const WorkspaceState &state, WorkspaceFrame &frame, const BrowserEntry &entry,
                             float width, float height, bool canOpen, DirectoryHint &hint)
    {
        const auto &selection = state.assetBrowser->Selection();
        const bool selected = (m_Category || entry.IsScene()) ? m_Scene == entry.path :
                              !m_Chooser && selection && entry.Matches(*selection);
        const auto pos = ImGui::GetCursorScreenPos();
        ImGui::PushID(static_cast<int>(ImHashData(entry.text.data(), entry.text.size())));
        const bool hit = ImGui::Selectable("##item", selected, ImGuiSelectableFlags_NoAutoClosePopups,
                                           {width, height});
        const auto id = ImGui::GetItemID();
        // ImGui 的双击计数按位置判断. 还须两次都命中本视图同代的同一来源, 并且当时可打开.
        if (ImGui::IsItemClicked())
        {
            m_Double = m_Clicked == id && ImGui::IsMouseDoubleClicked(0);
            m_Pressed = id;
            m_OpenPress = !m_Chooser && entry.kind == Asset::CatalogKind::Model ?
                state.allowActions && !state.frozen && !state.model.Pending() && !state.navigating && !state.gizmoActive :
                canOpen;
            m_Clicked = 0;
        }
        // 源行未必是先前选中行. 拖动必须消费本次点击, 标签和内容仍走同一绘制与出栈路径.
        if (!m_Chooser && entry.kind && frame.use && m_Pressed == id &&
            frame.use->Drag(state, entry, selected, Epoch()))
        {
            m_Double = m_OpenPress = false;
            m_Clicked = 0;
        }
        // 弹窗关闭恢复的导航焦点不能复用同批按键.
        const auto activation = ImGui::GetCurrentContext()->NavActivatePressedId;
        // 有明确激活目标时只认该项的 Selectable 回执, 不能再退回先前选中的行.
        const bool ownsEnter = activation ? activation == id && hit : selected && !ImGui::IsAnyItemActive();
        const bool keyboard = ownsEnter && ImGui::IsItemFocused() && !ImGui::GetIO().WantTextInput &&
            !ImGui::GetIO().KeyCtrl && !ImGui::GetIO().KeyAlt && !ImGui::IsKeyPressed(ImGuiKey_Escape, false) &&
            !ImGui::IsMouseDown(0) && !ImGui::IsMouseReleased(0) &&
            (ImGui::IsKeyPressed(ImGuiKey_Enter, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false));
        const bool mouse = hit && ImGui::IsMouseReleased(0) && m_Pressed == id &&
            (!frame.use || !frame.use->Dragging());
        if (state.allowActions && (mouse || keyboard || (hit && ImGui::IsKeyPressed(ImGuiKey_Space, false))))
        {
            const bool activate = keyboard || (mouse && m_Double);
            m_Clicked = mouse && m_OpenPress && !activate ? id : 0;
            m_Pressed = 0;
            m_Double = false;
            m_Locate.reset();
            if (entry.directory)
            {
                m_Enter = entry.path;
            }
            else if (m_Category || entry.IsScene())
            {
                m_Scene = entry.path;
                if (activate && canOpen && (keyboard || m_OpenPress))
                {
                    m_Opened = entry.text;
                }
                if (!m_Chooser)
                {
                    frame.asset = AssetBrowserIntent{AssetBrowserAction::Select, state.scene->Id()};
                }
            }
            else if (!m_Chooser && entry.kind)
            {
                m_Scene.reset();
                BrowserAsset source = selected ? *selection : BrowserAsset{entry.path, *entry.kind, {}};
                source.path = entry.path;
                if (activate && mouse && m_OpenPress && source.kind == Asset::CatalogKind::Model && frame.use)
                {
                    frame.use->Place(state, frame, source);
                }
                else
                {
                    frame.asset = AssetBrowserIntent{AssetBrowserAction::Select, state.scene->Id(), source};
                }
            }
        }
        if (ImGui::IsItemVisible())
        {
            const auto *options = !m_Chooser && selected && entry.kind ? &*selection : nullptr;
            DrawEntry(state, frame, entry, m_Grid, selected, options, pos, width, height, hint);
        }
        ImGui::PopID();
    }

    // 按行裁剪, 同行的各格使用相同高度. 在列数改变时保住原来首个可见来源.
    void DirectoryView::Entries(const WorkspaceState &state, WorkspaceFrame &frame, bool canOpen, DirectoryHint &hint)
    {
        if (!m_Index || m_Results.empty())
        {
            ImGui::TextDisabled("%s", m_Index ? "No matching files or folders" : "No catalog yet");
            return;
        }
        const auto em = ImGui::GetFontSize();
        const auto gap = ImGui::GetStyle().ItemSpacing;
        const float available = std::max(1.f, ImGui::GetContentRegionAvail().x);
        const int columns = m_Grid ? std::max(1, int((available + gap.x) / (m_Zoom * em + gap.x))) : 1;
        const float width = (available + gap.x) / float(columns) - gap.x;
        const float height = m_Grid ? (m_Zoom + 2.7f) * em : em * 2.7f;
        const float step = height + gap.y;
        if (columns != m_Columns)
        {
            if (!m_Scroll)
            {
                m_Reveal = m_First;
            }
            m_Scroll = true;
            m_Columns = columns;
            Interrupt();
        }
        if (m_Scroll)
        {
            const auto target = std::min(m_Reveal, m_Results.size() - 1);
            ImGui::SetScrollY(float(target / columns) * step);
            m_Scroll = false;
        }
        m_First = static_cast<std::size_t>(ImGui::GetScrollY() / step) * columns;
        const int count = static_cast<int>(m_Results.size());
        ImGuiListClipper clipper;
        // 裁剪单位是整行, 包含不足一行的尾部. 内层仍按实际条目数取索引.
        clipper.Begin((count + columns - 1) / columns, step);
        ImGui::PushID(static_cast<int>(m_Epoch));
        while (clipper.Step())
        {
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row)
            {
                for (int col = 0; col < columns && row * columns + col < count; ++col)
                {
                    if (col)
                    {
                        ImGui::SameLine();
                    }
                    const auto i = m_Results[std::size_t(row * columns + col)];
                    Item(state, frame, m_Index->items[i], width, height, canOpen, hint);
                }
            }
        }
        ImGui::PopID();
    }

    // 先绑定快照, 再处理导航和筛选. 条目区里触发的目录变化也要在外层绘制详情前生效.
    std::optional<std::string> DirectoryView::Draw(const WorkspaceState &state, WorkspaceFrame &frame,
        float height, bool canOpen, DirectoryHint *deferred)
    {
        DirectoryHint hint;
        if (deferred)
        {
            // 高度不足时会在绘制条目前返回. 先清除旧提示, 避免外层显示已失效的路径和状态.
            *deferred = {};
        }
        frame.catalogNeeded = true;
        if (m_Directory.empty())
        {
            m_Directory = "Assets";
        }
        if (!state.allowActions || m_LastFrame + 1 != ImGui::GetFrameCount())
        {
            Interrupt();
            m_ScanInput = {};
        }
        if (!canOpen && m_Chooser)
        {
            m_Clicked = 0;
            m_Double = m_OpenPress = false;
        }
        m_LastFrame = ImGui::GetFrameCount();
        const auto catalog = state.assets->Catalog();
        Bind(*state.assetBrowser, catalog.published.get());
        if (height <= 0.f)
        {
            Filter();
            m_Pressed = m_Clicked = 0;
            return {};
        }
        const float top = ImGui::GetCursorPosY();
        ImGui::BeginDisabled(!state.allowActions);
        // 文档代只隔离交互控件. 滚动容器固定复用, 不让旧项目的编辑草稿或按下跟到新项目.
        const auto id = state.scene->Id();
        const auto document = static_cast<int>(ImHashData(&id.generation, sizeof(id.generation)));
        ImGui::PushID(document);
        Toolbar(state, frame);
        ImGui::PopID();
        const auto em = ImGui::GetFontSize();
        const auto extent = std::max(4.f * em, height - (ImGui::GetCursorPosY() - top));
        const float width = ImGui::GetContentRegionAvail().x;
        if (m_Index && m_Tree && width >= 23.f * em)
        {
            const float tree = std::min(width * .34f, 13.f * em);
            if (ImGui::BeginChild("##folders", {tree, extent}, ImGuiChildFlags_Borders,
                                  ImGuiWindowFlags_HorizontalScrollbar))
            {
                ImGui::PushID(document);
                Tree(state);
                ImGui::PopID();
            }
            ImGui::EndChild();
            ImGui::SameLine();
        }
        if (m_Enter)
        {
            Navigate(*m_Enter);
            m_Enter.reset();
        }
        Filter();
        if (ImGui::BeginChild("##files", {0.f, extent}, ImGuiChildFlags_Borders,
                              ImGuiWindowFlags_AlwaysVerticalScrollbar))
        {
            ImGui::PushID(document);
            Entries(state, frame, canOpen, deferred ? *deferred : hint);
            ImGui::PopID();
        }
        ImGui::EndChild();
        if (m_Enter)
        {
            Navigate(*m_Enter);
            m_Enter.reset();
            Filter();
        }
        ImGui::EndDisabled();
        if (!deferred)
        {
            hint.Show(frame);
        }
        return std::exchange(m_Opened, std::nullopt);
    }
}
