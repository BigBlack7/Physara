#include "AssetPanel.hpp"

/// @file
/// @brief 绘制有界目录和固定源状态, 将加载, 确认与卸载动作返回给工作区.

#include <algorithm>
#include <string>

#include <imgui.h>
#include <imgui_internal.h>

#include <Asset/ModelAsset.hpp>

#include "ImGui/AssetThumbnails.hpp"
#include "PanelUi.hpp"
#include "ImGui/EditorIcons.hpp"
#include "Workspace.hpp"

namespace Physara::Editor::Detail
{
    /// @brief 将项目相对路径转成 ImGui 使用的 UTF-8 字节.
    [[nodiscard]] static std::string DisplayPath(const std::filesystem::path &path)
    {
        const auto bytes = path.generic_u8string();
        return {reinterpret_cast<const char *>(bytes.data()), bytes.size()};
    }

    /// @brief 显示 CPU 登记阶段, 已固定实例与候选状态由各自的快照展示.
    [[nodiscard]] static const char *AssetPhase(Asset::AssetState state) noexcept
    {
        using enum Asset::AssetState;
        switch (state)
        {
        case Unloaded: return "Unloaded";
        case Loading: return "Loading";
        case CpuReady: return "CPU ready";
        case Failed: return "Failed";
        case Cancelled: return "Cancelled";
        }
        return "";
    }

    /// @brief 将当前文档的采用阶段转换为标签, 详细失败原因由会话提供.
    [[nodiscard]] static const char *AdoptionPhase(ModelChangePhase phase) noexcept
    {
        using enum ModelChangePhase;
        switch (phase)
        {
        case Idle: return "";
        case Loading: return "Refreshing source";
        case Conflict: return "Source mapping conflict";
        case Preparing: return "GPU preparation pending";
        case Ready: return "GPU ready for confirmation";
        case Verifying: return "Rechecking source bytes";
        case Applied: return "Adopted in the scene";
        case Current: return "Source current";
        case Failed: return "Refresh or adoption failed";
        }
        return "";
    }

    /// @brief 实际绘制回执只对当前 Scene 内容与同一个固定模型代有效.
    [[nodiscard]] static bool DrewModel(const Renderer::View *view, const Scene::Scene &scene,
                                       const Asset::ModelRecord &model) noexcept
    {
        const auto *color = view ? view->AcceptedScenePreview() : nullptr;
        return color && color->scene == scene.Id() && color->contentRevision == scene.Versions().renderContent &&
            color->submission != 0 && color->layerColors.plan &&
            std::ranges::any_of(color->layerColors.plan->draws, [&](const auto &draw)
            {
                return draw.target.model == model.asset && draw.target.revision == model.revision;
            });
    }

    /// @brief 为面板显示十六进制短摘要, 底层分组与持久化使用完整指纹.
    [[nodiscard]] static std::array<char, 13> SourcePrefix(const Core::Sha256Digest &digest) noexcept
    {
        constexpr char digits[] = "0123456789abcdef";
        std::array<char, 13> text{};
        for (std::size_t i = 0; i < (text.size() - 1) / 2; ++i)
        {
            text[2 * i] = digits[digest[i] >> 4];
            text[2 * i + 1] = digits[digest[i] & 15];
        }
        return text;
    }

    // 紧跟上一项调用, 用其右边界判断下一项能否同行. 可用宽度已扣除滚动条和窗口内边距.
    // label 应与接下来绘制的固定文案一致. 纯文字不计按钮内边距, 空间不足时保留默认换行.
    static void ContinueRow(const char *label, bool button = true)
    {
        const auto &style = ImGui::GetStyle();
        const float right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
        const float width = ImGui::CalcTextSize(label).x + (button ? 2.f * style.FramePadding.x : 0.f);
        if (ImGui::GetItemRectMax().x + style.ItemSpacing.x + width <= right)
        {
            ImGui::SameLine();
        }
    }

    // 列表取已发布目录, 详情取会话选择. 筛选只改变本轮索引, 被筛掉的已选项仍可查看和操作.
    // 将动作和可见缩略图需求交回会话, 避免绘制中改变正在借用的目录或固定源.
    void AssetPanel::Draw(const WorkspaceState &state, WorkspaceFrame &frame)
    {
        if (!state.assets || !state.scene || !state.assetBrowser)
        {
            ImGui::TextUnformatted("Project asset service unavailable");
            return;
        }
        frame.assetPanelVisible = true;
        const auto &assets = *state.assets;
        const auto &browser = *state.assetBrowser;
        const auto document = state.scene->Id();
        const auto catalog = assets.Catalog();
        const auto &selection = browser.Selection();
        const auto intent = [&](AssetBrowserAction action, std::optional<BrowserAsset> target = {},
                                std::uint64_t candidate = 0)
        {
            frame.asset = AssetBrowserIntent{action, document, std::move(target), candidate};
        };
        // 过滤文字由面板保留. 文档换代后, 原列表的活动控件不能把释放操作交给新场景.
        ImGui::PushID(static_cast<int>(ImHashData(&document.generation, sizeof(document.generation))));
        ImGui::BeginDisabled(!state.allowActions);
        // 装饰与正文共用原按钮. 窄栏让出图槽时保留按钮身份和所在行.
        const auto padding = ImGui::GetStyle().FramePadding;
        const bool folder = state.icons && ImGui::GetContentRegionAvail().x >=
            ImGui::CalcTextSize("   Refresh catalog").x + 2 * padding.x;
        if (ImGui::Button(folder ? "   Refresh catalog###RefreshCatalog" : "Refresh catalog###RefreshCatalog"))
        {
            intent(AssetBrowserAction::RefreshCatalog);
        }
        if (folder && ImGui::IsItemVisible())
        {
            const auto pos = ImGui::GetItemRectMin();
            state.icons->Draw(Icon::Folder, {pos.x + padding.x, pos.y + padding.y}, ImGui::GetFontSize());
        }
        ContinueRow("Cancel scan");
        const bool scanning = catalog.state == Asset::AssetState::Loading;
        ImGui::BeginDisabled(!scanning);
        if (ImGui::Button("Cancel scan"))
        {
            intent(AssetBrowserAction::CancelCatalog);
        }
        ImGui::EndDisabled();
        {
            PanelUi::Report report("Catalog", 1);
            if (scanning)
            {
                ImGui::TextUnformatted("Scanning");
            }
            if (catalog.failure)
            {
                PanelUi::Issue(catalog.failure->description.View());
            }
            if (catalog.published && catalog.published->issue)
            {
                PanelUi::Issue("Partial catalog. " + std::string(catalog.published->issue->description.View()), true);
            }
            if (browser.Issue())
            {
                PanelUi::Issue(browser.Issue()->View());
            }
            if (!scanning && !catalog.failure && !browser.Issue() && catalog.published && !catalog.published->issue)
            {
                ImGui::TextUnformatted("Catalog ready");
            }
        }
        const float available = ImGui::GetContentRegionAvail().x;
        const float typeWidth = ImGui::GetFontSize() * 12.f;
        const bool inlineType = available > 2.4f * typeWidth;
        ImGui::SetNextItemWidth(inlineType ? available - typeWidth - ImGui::GetStyle().ItemSpacing.x : -1.f);
        ImGui::InputTextWithHint("##assetPath", "Filter project paths", m_Filter.data(), m_Filter.size());
        constexpr const char *types[] = {"All", "Models", "Textures", "Environments"};
        if (inlineType)
        {
            ImGui::SameLine();
        }
        ImGui::SetNextItemWidth(-ImGui::CalcTextSize("Type").x - ImGui::GetStyle().ItemInnerSpacing.x);
        ImGui::Combo("Type", &m_Kind, types, IM_ARRAYSIZE(types));
        // 过滤只读取已发布路径. 行裁剪后才收集实际可见的预览需求.
        if (catalog.published)
        {
            const auto &entries = catalog.published->entries;
            std::vector<std::size_t> filtered;
            filtered.reserve(entries.size());
            const auto *filterEnd = m_Filter.data() + std::char_traits<char>::length(m_Filter.data());
            for (std::size_t i = 0; i < entries.size(); ++i)
            {
                const auto &entry = entries[i];
                if (m_Kind && int(entry.kind) + 1 != m_Kind)
                {
                    continue;
                }
                const auto path = DisplayPath(entry.source);
                if (filterEnd == m_Filter.data() || ImStristr(path.data(), path.data() + path.size(),
                                                             m_Filter.data(), filterEnd))
                {
                    filtered.push_back(i);
                }
            }
            // 缩略图和路径共用一行. 裁剪步长含行间距, 传给选择控件的是内容高度, 预览像素不决定布局.
            const float thumb = ImGui::GetFontSize() * 2.5f;
            const auto row = thumb + ImGui::GetStyle().ItemSpacing.y;
            if (ImGui::BeginChild("Assets##entries", {0, row * 5.f}, ImGuiChildFlags_Borders))
            {
                if (filtered.empty())
                {
                    ImGui::TextDisabled("No matching assets");
                }
                ImGuiListClipper clipper;
                clipper.Begin(int(filtered.size()), row);
                while (clipper.Step())
                {
                    for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i)
                    {
                        const auto &entry = entries[filtered[std::size_t(i)]];
                        BrowserAsset target{entry.source, entry.kind, {}};
                        // 用当前目录条目的规则匹配旧选择, 显示和请求仍使用实际列出的拼写.
                        const bool selected = selection && selection->kind == target.kind &&
                            entry.Name().Matches(selection->path);
                        if (selected)
                        {
                            target.scene = selection->scene;
                        }
                        // 路径按完整字节散列, 不让 ### 改变 ID 种子, 过滤重排后也不复用行号.
                        const auto path = DisplayPath(target.path);
                        ImGui::PushID(static_cast<int>(ImHashData(path.data(), path.size())));
                        ImTextureData *texture = nullptr;
                        // 按可见方框登记当前来源, 再查已完成的版本. 类型图只参与展示, 不占作业名额.
                        if (frame.thumbnailDemand.size() < 32 && ImGui::IsRectVisible({thumb, thumb}))
                        {
                            frame.thumbnailDemand.push_back(target);
                            texture = state.thumbnails->Find(assets, target);
                        }
                        const auto origin = ImGui::GetCursorScreenPos();
                        const char *label = entry.kind == Asset::CatalogKind::Model ? "3D" :
                            entry.kind == Asset::CatalogKind::Environment ? "EXR" : "IMG";
                        const auto role = entry.kind == Asset::CatalogKind::Model ? Icon::Mesh : Icon::Texture;
                        const bool typeIcon = !texture && state.icons && state.icons->Available(role);
                        auto display = PanelUi::Display(path);
                        if (typeIcon)
                        {
                            // 上传延后时主图框可能留空, 路径前的类型缩写仍可见. 筛选和动作身份沿用原始路径.
                            display = std::string(label) + "  " + display;
                        }
                        // 先提交覆盖主图与路径的唯一选择行, 再把预览或退路画在同一高亮背景上.
                        if (PanelUi::SelectText(display, selected, thumb, thumb + ImGui::GetStyle().ItemSpacing.x))
                        {
                            intent(AssetBrowserAction::Select, std::move(target));
                        }
                        if (texture)
                        {
                            // 匹配预览独占主图框. 模型在这里展示材质基色图, 加载状态仍从登记查询.
                            const float scale = thumb / float(std::max(texture->Width, texture->Height));
                            const ImVec2 size{float(texture->Width) * scale, float(texture->Height) * scale};
                            const ImVec2 start{origin.x + (thumb - size.x) * 0.5f, origin.y + (thumb - size.y) * 0.5f};
                            ImGui::GetWindowDrawList()->AddImage(texture->GetTexRef(), start,
                                                                 {start.x + size.x, start.y + size.y});
                        }
                        else if (typeIcon)
                        {
                            state.icons->Draw(role, origin, thumb);
                        }
                        else
                        {
                            const auto size = ImGui::CalcTextSize(label);
                            ImGui::GetWindowDrawList()->AddText(
                                {origin.x + (thumb - size.x) * 0.5f, origin.y + (thumb - size.y) * 0.5f},
                                ImGui::GetColorU32(ImGuiCol_TextDisabled), label);
                        }
                        ImGui::PopID();
                    }
                }
            }
            ImGui::EndChild();
        }
        else
        {
            // 首份目录仍在扫描时, 先按有目录时的五行高度占位.
            ImGui::Dummy({0.f, (ImGui::GetFontSize() * 2.5f + ImGui::GetStyle().ItemSpacing.y) * 5.f});
        }
        ImGui::EndDisabled();

        // 固定源列表从 Scene 读取. 对已从目录消失的路径仍可追到当前实际版本.
        const auto pinned = state.scene->PinnedModels();
        const bool allowEdits = state.allowActions && !state.frozen && !state.navigating;
        {
            PanelUi::Report report("Sources", 1);
            for (const auto &model : pinned)
            {
                BrowserAsset source{model->source, Asset::CatalogKind::Model, model->sourceScene};
                if (browser.Missing(source))
                {
                    ImGui::TextWrapped("Missing source, fixed in scene %u. %s",
                        model->sourceScene, DisplayPath(model->source).c_str());
                }
            }
            if (state.frozen)
            {
                ImGui::TextUnformatted("Asset edits are paused while opening a scene");
            }
        }
        if (selection)
        {
            const auto &target = *selection;
            const auto path = target.path.generic_u8string();
            ImGui::PushID(static_cast<int>(ImHashData(path.data(), path.size())));
            ImGui::PushID(static_cast<int>(target.kind));
            // 未指定源 scene 和显式选择 0 可以指向不同场景, 不共用同一份输入草稿.
            ImGui::PushID(target.scene ? std::to_string(*target.scene).c_str() : "default");
            PanelUi::Section("Selected asset");
            ImGui::TextWrapped("%s", PanelUi::Display(DisplayPath(target.path)).c_str());
            ImGui::BeginDisabled(!state.allowActions);
            if (target.kind == Asset::CatalogKind::Model)
            {
                auto source = target;
                bool defaultScene = !target.scene;
                if (ImGui::Checkbox("Use default source scene", &defaultScene))
                {
                    source.scene = defaultScene ? std::nullopt : std::optional(0u);
                    intent(AssetBrowserAction::Select, source);
                }
                if (target.scene)
                {
                    auto sceneIndex = *target.scene;
                    if (ImGui::InputScalar(PanelUi::Field("Source scene").c_str(), ImGuiDataType_U32,
                                           &sceneIndex, nullptr, nullptr, "%u",
                                           ImGuiInputTextFlags_EnterReturnsTrue))
                    {
                        source.scene = sceneIndex;
                        intent(AssetBrowserAction::Select, std::move(source));
                    }
                }
            }
            ImGui::EndDisabled();
            const auto id = AssetBrowser::Registered(assets, target);
            {
                PanelUi::Report report("Registered", 3);
                const auto showState = [](const auto &loaded)
                {
                    ImGui::TextUnformatted(AssetPhase(loaded.state));
                    if (loaded.published)
                    {
                        ImGui::Text("Last CPU revision %llu", static_cast<unsigned long long>(loaded.published->revision.value));
                    }
                    if (loaded.failure)
                    {
                        ImGui::TextWrapped("%s", loaded.failure->description.View().data());
                    }
                };
                switch (target.kind)
                {
                case Asset::CatalogKind::Model:
                {
                    const auto loaded = assets.StatusModel(id);
                    showState(loaded);
                    if (loaded.published)
                    {
                        ImGui::Text("Resolved scene %u, source %s", loaded.published->sourceScene,
                                    SourcePrefix(loaded.published->sourceVersion).data());
                        ImGui::TextWrapped("%s", loaded.published->supportReport.View().data());
                    }
                    // 优先用已枚举文件的规则定位活动固定记录, 目录缺少证据时沿用记录的查找规则.
                    const auto *observed = catalog.published ? catalog.published->FindModel(target.path) : nullptr;
                    for (const auto &model : pinned)
                    {
                        const auto name = model->SourceName();
                        const auto matches = observed ? observed->Name().Matches(model->source) : name.Matches(target.path);
                        if (matches && (!target.scene || *target.scene == model->sourceScene))
                        {
                            ImGui::Text("Scene %u, fixed source %s, CPU %llu", model->sourceScene,
                                SourcePrefix(model->sourceVersion).data(), static_cast<unsigned long long>(model->revision.value));
                            ImGui::TextUnformatted(
                                DrewModel(state.view, *state.scene, *model) ? "drawn in the accepted viewport" :
                                    "waiting for a matching draw");
                        }
                    }
                    break;
                }
                case Asset::CatalogKind::Image: showState(assets.Status(id)); break;
                case Asset::CatalogKind::Environment: showState(assets.StatusEnvironment(id)); break;
                }
            }
            ImGui::BeginDisabled(!allowEdits);
            if (ImGui::Button("Load"))
            {
                intent(AssetBrowserAction::Load, target);
            }
            ContinueRow("Refresh source");
            if (ImGui::Button("Refresh source"))
            {
                intent(AssetBrowserAction::Refresh, target);
            }
            ContinueRow("Unload");
            ImGui::BeginDisabled(!id.IsValid());
            if (ImGui::Button("Unload"))
            {
                intent(AssetBrowserAction::Unload, target);
            }
            ImGui::EndDisabled();
            if (target.kind == Asset::CatalogKind::Model)
            {
                ImGui::BeginDisabled(state.model.Pending());
                if (ImGui::Button("Instantiate"))
                {
                    intent(AssetBrowserAction::Instantiate, target);
                }
                ImGui::EndDisabled();
            }
            ImGui::EndDisabled();
            ImGui::PopID();
            ImGui::PopID();
            ImGui::PopID();
        }
        const auto &status = browser.Status();
        if (status.phase != ModelChangePhase::Idle && status.target)
        {
            ImGui::PushID(std::to_string(status.candidate).c_str());
            ImGui::SeparatorText("Model refresh");
            ImGui::TextWrapped("%s", DisplayPath(status.target->path).c_str());
            {
                PanelUi::Report report("Candidate", 2);
                ImGui::TextUnformatted(AdoptionPhase(status.phase));
                if (status.revision.value)
                {
                    ImGui::Text("Candidate CPU revision %llu", static_cast<unsigned long long>(status.revision.value));
                }
                ImGui::TextWrapped("%s", status.detail.View().data());
            }
            // 确认动作绑定当前候选序号. 重新实例化时额外展示删除闭包及每条记录的覆盖数量.
            const auto *replacement = browser.ReplacementPlan();
            if (replacement)
            {
                ImGui::Text("Replace %zu entities with %zu new entities",
                            replacement->before.size(), replacement->after.size());
                if (ImGui::TreeNode("Affected entities"))
                {
                    if (ImGui::BeginChild("##Affected", {0, 120}, ImGuiChildFlags_Borders))
                    {
                        ImGuiListClipper clipper;
                        clipper.Begin(int(replacement->before.size()));
                        while (clipper.Step())
                        {
                            for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i)
                            {
                                const auto &entry = replacement->before[std::size_t(i)];
                                ImGui::Text("%s [%s], %zu overrides", entry.properties.name.c_str(), entry.id.c_str(),
                                            entry.overrides.size());
                            }
                        }
                    }
                    ImGui::EndChild();
                    ImGui::TreePop();
                }
            }
            ImGui::BeginDisabled(!allowEdits);
            if (status.phase == ModelChangePhase::Conflict && ImGui::Button("Prepare reinstantiation"))
            {
                intent(AssetBrowserAction::PlanReplacement, {}, status.candidate);
            }
            if (status.phase == ModelChangePhase::Ready &&
                ImGui::Button(replacement ? "Confirm reinstantiation" : "Adopt candidate"))
            {
                intent(AssetBrowserAction::Confirm, {}, status.candidate);
            }
            if ((status.phase == ModelChangePhase::Loading || status.phase == ModelChangePhase::Conflict ||
                status.phase == ModelChangePhase::Preparing || status.phase == ModelChangePhase::Ready ||
                status.phase == ModelChangePhase::Verifying) && ImGui::Button("Keep current version"))
            {
                intent(AssetBrowserAction::Cancel, {}, status.candidate);
            }
            ImGui::EndDisabled();
            ImGui::PopID();
        }
        ImGui::PopID();
    }
}
