#include "AssetPanel.hpp"

/// @file
/// @brief 绘制有界目录和固定源状态, 将加载, 确认与卸载动作返回给工作区.

#include <algorithm>
#include <string>

#include <imgui.h>
#include <imgui_internal.h>

#include <Asset/ModelAsset.hpp>

#include "ImGui/AssetThumbnails.hpp"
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
        ImGui::BeginDisabled(!state.allowActions);
        if (ImGui::Button("Refresh catalog"))
        {
            intent(AssetBrowserAction::RefreshCatalog);
        }
        if (catalog.state == Asset::AssetState::Loading)
        {
            ImGui::SameLine();
            if (ImGui::Button("Cancel scan"))
            {
                intent(AssetBrowserAction::CancelCatalog);
            }
            ImGui::SameLine();
            ImGui::TextUnformatted("Scanning");
        }
        if (catalog.failure)
        {
            ImGui::TextWrapped("%s", catalog.failure->description.View().data());
        }
        if (catalog.published && catalog.published->issue)
        {
            ImGui::TextWrapped("Partial catalog. %s", catalog.published->issue->description.View().data());
        }
        if (browser.Issue())
        {
            ImGui::TextWrapped("%s", browser.Issue()->View().data());
        }
        ImGui::InputTextWithHint("##assetPath", "Filter project paths", m_Filter.data(), m_Filter.size());
        constexpr const char *types[] = {"All", "Models", "Textures", "Environments"};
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
            constexpr float thumb = 40;
            const auto row = thumb + ImGui::GetStyle().ItemSpacing.y;
            if (ImGui::BeginChild("Assets##entries", {0, row * 5.f}, ImGuiChildFlags_Borders))
            {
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
                        ImGui::PushID(i);
                        ImTextureData *texture = nullptr;
                        if (frame.thumbnailDemand.size() < 32 && ImGui::IsRectVisible({thumb, thumb}))
                        {
                            frame.thumbnailDemand.push_back(target);
                            texture = state.thumbnails->Find(assets, target);
                        }
                        const auto origin = ImGui::GetCursorScreenPos();
                        ImGui::Dummy({thumb, thumb});
                        if (texture)
                        {
                            const float scale = thumb / float(std::max(texture->Width, texture->Height));
                            const ImVec2 size{float(texture->Width) * scale, float(texture->Height) * scale};
                            const ImVec2 start{origin.x + (thumb - size.x) * 0.5f, origin.y + (thumb - size.y) * 0.5f};
                            ImGui::GetWindowDrawList()->AddImage(texture->GetTexRef(), start,
                                                                 {start.x + size.x, start.y + size.y});
                        }
                        else
                        {
                            const char *label = entry.kind == Asset::CatalogKind::Model ? "3D" :
                                entry.kind == Asset::CatalogKind::Environment ? "EXR" : "IMG";
                            const auto size = ImGui::CalcTextSize(label);
                            ImGui::GetWindowDrawList()->AddText(
                                {origin.x + (thumb - size.x) * 0.5f, origin.y + (thumb - size.y) * 0.5f},
                                ImGui::GetColorU32(ImGuiCol_TextDisabled), label);
                        }
                        ImGui::SameLine();
                        const auto path = DisplayPath(target.path);
                        if (ImGui::Selectable(path.c_str(), selected, 0, {0, thumb}))
                        {
                            intent(AssetBrowserAction::Select, std::move(target));
                        }
                        ImGui::PopID();
                    }
                }
            }
            ImGui::EndChild();
        }
        ImGui::EndDisabled();

        // 固定源列表从 Scene 读取. 对已从目录消失的路径仍可追到当前实际版本.
        const auto pinned = state.scene->PinnedModels();
        for (const auto &model : pinned)
        {
            BrowserAsset source{model->source, Asset::CatalogKind::Model, model->sourceScene};
            if (browser.Missing(source))
            {
                ImGui::TextWrapped("Missing source, fixed in scene %u. %s",
                    model->sourceScene, DisplayPath(model->source).c_str());
            }
        }
        const bool allowEdits = state.allowActions && !state.frozen && !state.navigating;
        if (state.frozen)
        {
            ImGui::TextUnformatted("Asset edits are paused while opening a scene");
        }
        if (selection)
        {
            const auto &target = *selection;
            ImGui::SeparatorText("Selected asset");
            ImGui::TextWrapped("%s", DisplayPath(target.path).c_str());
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
                    if (ImGui::InputScalar("Source scene", ImGuiDataType_U32, &sceneIndex, nullptr, nullptr, "%u",
                                           ImGuiInputTextFlags_EnterReturnsTrue))
                    {
                        source.scene = sceneIndex;
                        intent(AssetBrowserAction::Select, std::move(source));
                    }
                }
            }
            ImGui::EndDisabled();
            const auto id = AssetBrowser::Registered(assets, target);
            const auto showState = [](const auto &loaded)
            {
                ImGui::Text("CPU %s", AssetPhase(loaded.state));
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
            ImGui::BeginDisabled(!allowEdits);
            if (ImGui::Button("Load"))
            {
                intent(AssetBrowserAction::Load, target);
            }
            ImGui::SameLine();
            if (ImGui::Button("Refresh source"))
            {
                intent(AssetBrowserAction::Refresh, target);
            }
            ImGui::SameLine();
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
        }
        const auto &status = browser.Status();
        if (status.phase != ModelChangePhase::Idle && status.target)
        {
            ImGui::SeparatorText("Model refresh");
            ImGui::TextWrapped("%s", DisplayPath(status.target->path).c_str());
            ImGui::TextUnformatted(AdoptionPhase(status.phase));
            if (status.revision.value)
            {
                ImGui::Text("Candidate CPU revision %llu", static_cast<unsigned long long>(status.revision.value));
            }
            ImGui::TextWrapped("%s", status.detail.View().data());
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
        }
    }
}
