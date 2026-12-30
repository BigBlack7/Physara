#include "AssetPanel.hpp"

/// @file
/// @brief 绘制有界目录和固定源状态, 将加载, 确认与卸载动作返回给工作区.

#include <algorithm>
#include <string>

#include <imgui.h>
#include <imgui_internal.h>

#include <Asset/ModelAsset.hpp>

#include "PanelUi.hpp"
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

    // 同一详情列里每个只读容器只出现一次. 子窗口由 ImGui 跨帧保留, 不能跟随文档, 手势或选择换代.
    static ImGuiID DetailSlot(const char *name)
    {
        return ImHashStr(name, 0, ImGui::GetCurrentWindow()->ID);
    }

    // 宽布局保留独立的详情列. 选中某项不改变格子尺寸, 双击的第二次命中仍属于同一条目.
    std::optional<std::string> AssetPanel::Draw(const WorkspaceState &state, WorkspaceFrame &frame,
                                               const char *openReason)
    {
        if (!state.assets || !state.scene || !state.assetBrowser)
        {
            ImGui::TextUnformatted("Project asset service unavailable");
            return {};
        }
        const float em = ImGui::GetFontSize();
        const auto area = ImGui::GetContentRegionAvail();
        const bool wide = area.x >= 46.f * em;
        const float details = std::min(area.x * .33f, em * 23.f);
        const float width = wide ? area.x - details - ImGui::GetStyle().ItemSpacing.x : 0.f;
        const float height = std::max(10.f * em, area.y);
        std::optional<std::string> opened;
        const auto id = state.scene->Id();
        const bool content = ImGui::BeginChild("##browse", {width, height});
        // 窄布局可把整个上半区滚出视口. 详情仍需核对本轮发布的目录, 但不产生预览需求.
        opened = m_View.Draw(state, frame, content ? height : 0.f, !openReason);
        ImGui::EndChild();
        if (wide)
        {
            ImGui::SameLine();
        }
        if (m_Document != id)
        {
            m_Document = id;
            ImGui::SetNextWindowScroll({0.f, 0.f});
        }
        if (ImGui::BeginChild("##assetDetails", {0.f, height}, ImGuiChildFlags_Borders))
        {
            // 先进入可复用的滚动区域, 再让其中的输入框和按钮随文档及手势换代.
            ImGui::PushID(static_cast<int>(ImHashData(&id.generation, sizeof(id.generation))));
            ImGui::PushID(static_cast<int>(m_View.Epoch()));
            // 新选择在本帧封存后生效. 不在同一轮将旧详情的释放意图写回新目标.
            ImGui::BeginDisabled(!state.allowActions || frame.asset.has_value());
            if (const auto *row = m_View.SelectedScene())
            {
                PanelUi::Section("Scene document");
                ImGui::PushID(static_cast<int>(ImHashData(row->text.data(), row->text.size())));
                ImGui::TextWrapped("%s", PanelUi::Display(row->text).c_str());
                ImGui::BeginDisabled(openReason != nullptr);
                if (ImGui::Button("Open Scene"))
                {
                    opened = row->text;
                }
                ImGui::EndDisabled();
                if (openReason)
                {
                    ImGui::TextWrapped("%s", openReason);
                }
                ImGui::PopID();
            }
            else if (!state.assetBrowser->Selection() || !m_View.Visible(*state.assetBrowser->Selection()))
            {
                ImGui::TextDisabled("Project assets");
                ImGui::TextWrapped("Select a file for details. Double-click a scene or press Enter to open it.");
            }
            Details(state, frame);
            ImGui::EndDisabled();
            ImGui::PopID();
            ImGui::PopID();
        }
        ImGui::EndChild();
        return opened;
    }

    // 目录决定可定位的文件, 登记提供 CPU 状态, 当前场景的固定版本须从实例取得.
    void AssetPanel::Details(const WorkspaceState &state, WorkspaceFrame &frame)
    {
        const auto &assets = *state.assets;
        const auto &browser = *state.assetBrowser;
        const auto catalog = assets.Catalog();
        const auto &selection = browser.Selection();
        const auto intent = [&](AssetBrowserAction action, std::optional<BrowserAsset> target = {},
                                std::uint64_t candidate = 0)
        {
            frame.asset = AssetBrowserIntent{action, state.scene->Id(), std::move(target), candidate};
        };
        // 固定源列表从 Scene 读取. 对已从目录消失的路径仍可追到当前实际版本.
        const auto pinned = state.scene->PinnedModels();
        const bool allowEdits = state.allowActions && !state.frozen && !state.navigating;
        {
            std::optional<PanelUi::Report> report;
            for (const auto &model : pinned)
            {
                BrowserAsset source{model->source, Asset::CatalogKind::Model, model->sourceScene};
                if (browser.Missing(source))
                {
                    if (!report)
                    {
                        report.emplace("Sources", 1, DetailSlot("##sources"));
                    }
                    ImGui::TextWrapped("Missing source, fixed in scene %u. %s",
                        model->sourceScene, PanelUi::Display(DisplayPath(model->source)).c_str());
                }
            }
            if (state.frozen)
            {
                ImGui::TextUnformatted("Asset edits are paused while opening a scene");
            }
        }
        const auto *visible = selection && !m_View.SelectedScene() ? m_View.Visible(*selection) : nullptr;
        if (visible)
        {
            const BrowserAsset target{visible->path, *visible->kind, selection->scene};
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
                PanelUi::Report report("Registered", 3, DetailSlot("##registered"));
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
        // 切换选择不会改投已受理的刷新. 候选的路径, 源 scene 和编号始终从同一份状态取出.
        const auto &status = browser.Status();
        if (status.phase != ModelChangePhase::Idle && status.target)
        {
            ImGui::PushID(std::to_string(status.candidate).c_str());
            ImGui::SeparatorText("Model refresh");
            ImGui::Text("Candidate #%llu", static_cast<unsigned long long>(status.candidate));
            ImGui::PushTextWrapPos(0.f);
            ImGui::TextUnformatted(PanelUi::Display(DisplayPath(status.target->path)).c_str());
            ImGui::PopTextWrapPos();
            if (status.target->scene)
            {
                ImGui::Text("Source scene %u", *status.target->scene);
            }
            else
            {
                ImGui::TextDisabled("Default source scene");
            }
            {
                PanelUi::Report report("Candidate", 2, DetailSlot("##candidate"));
                ImGui::TextUnformatted(AdoptionPhase(status.phase));
                if (status.revision.value)
                {
                    ImGui::Text("Candidate CPU revision %llu", static_cast<unsigned long long>(status.revision.value));
                }
                ImGui::TextWrapped("%s", status.detail.View().data());
            }
            const bool located = m_View.Visible(*status.target) != nullptr;
            if (!located)
            {
                ImGui::TextWrapped("Locate the source to review or apply this candidate.");
                if (ImGui::Button("Show source") && state.allowActions)
                {
                    m_View.Locate(*status.target);
                }
            }
            // 确认动作绑定当前候选序号. 重新实例化时额外展示删除闭包及每条记录的覆盖数量.
            const auto *replacement = located ? browser.ReplacementPlan() : nullptr;
            if (replacement)
            {
                ImGui::Text("Replace %zu entities with %zu new entities",
                            replacement->before.size(), replacement->after.size());
                if (ImGui::TreeNode("Affected entities"))
                {
                    if (ImGui::IsItemToggledOpen())
                    {
                        ImGui::SetNextWindowScroll({0.f, 0.f});
                    }
                    if (ImGui::BeginChild(DetailSlot("##affected"), {0, 120}, ImGuiChildFlags_Borders))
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
            const bool pending = browser.CanCancel(state.scene->Id(), status.candidate);
            // 结束后仍能查看最近回执. 只有在途候选保留处置入口, 其中准备和确认还要求能定位原来源.
            if (located && pending)
            {
                // 为候选处置保留一整行. 就绪和复查只改变可用性, 不能占用上一帧的取消位置或改变滚动范围.
                // 冲突时只请求生成替换计划. 确认针对准备完成的候选号, 交给会话复查磁盘后才可能写入历史.
                const bool conflict = status.phase == ModelChangePhase::Conflict;
                const bool ready = status.phase == ModelChangePhase::Ready;
                const char *label = conflict ? "Prepare reinstantiation" :
                                    replacement ? "Confirm reinstantiation" : "Adopt candidate";
                ImGui::BeginDisabled(!conflict && !ready);
                if (ImGui::Button(label))
                {
                    intent(conflict ? AssetBrowserAction::PlanReplacement : AssetBrowserAction::Confirm,
                           {}, status.candidate);
                }
                ImGui::EndDisabled();
            }
            // 放弃只绑定上方列出的在途候选. 来源暂不可见仍可退出, 不卸载已发布的共享版本.
            if (pending && ImGui::Button("Keep current version"))
            {
                intent(AssetBrowserAction::Cancel, {}, status.candidate);
            }
            ImGui::EndDisabled();
            ImGui::PopID();
        }
    }
}
