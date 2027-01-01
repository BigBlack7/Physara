#include "AssetPanel.hpp"

/// @file
/// @brief 绘制目录, 固定源状态与只读大图. 加载, 确认与卸载动作另交工作区核对.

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
        case Conflict: return "Adoption conflict";
        case Preparing: return "GPU preparation pending";
        case Ready: return "GPU ready";
        case Verifying: return "Rechecking source bytes";
        case Applied: return "Applied in scene";
        case Current: return "Refresh complete";
        case Kept: return "Kept current version";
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
        DirectoryHint hint;
        opened = m_View.Draw(state, frame, content ? height : 0.f, !openReason, &hint);
        ImGui::EndChild();
        if (wide)
        {
            ImGui::SameLine();
        }
        if (m_Document != id)
        {
            m_Document = id;
            m_Preview.reset();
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
        DrawPreview(state, frame);
        // 大图也使用本轮名额. 在 Use 接管借用前, 按最后的需求集合解释悬停行.
        hint.Show(frame);
        return opened;
    }

    // 弹层使用固定窗口, 不将路径, 版本或曝光写入窗口名. 交互换代后旧释放不能落到另一张图.
    void AssetPanel::DrawPreview(const WorkspaceState &state, WorkspaceFrame &frame)
    {
        // 详情里的按钮在动态 ID 栈内. 离开子窗口后再成对打开和提交弹层, 避免身份随选择增长.
        constexpr auto popup = "Asset preview";
        if (m_OpenPreview)
        {
            ImGui::OpenPopup(popup);
            m_OpenPreview = false;
        }
        if (!ImGui::IsPopupOpen(popup))
        {
            m_Preview.reset();
            return;
        }
        const auto *viewport = ImGui::GetMainViewport();
        const ImVec2 size{std::min(1080.f, viewport->Size.x * .88f), std::min(900.f, viewport->Size.y * .88f)};
        ImGui::SetNextWindowSize(size);
        ImGui::SetNextWindowPos(viewport->GetCenter(), ImGuiCond_Always, {.5f, .5f});
        if (!ImGui::BeginPopup(popup, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoSavedSettings))
        {
            return;
        }
        // 选择在封存后更新. 本帧已有资产意图时, 不把旧选择继续用作大图的操作目标.
        const auto &selection = state.assetBrowser->Selection();
        const auto *row = selection ? m_View.Visible(*selection) : nullptr;
        if (!m_Preview || !state.allowActions || !row || row->path != m_Preview->path ||
            m_View.SelectedScene() || frame.asset || m_Epoch != m_View.Epoch() ||
            !state.thumbnails || ImGui::IsKeyPressed(ImGuiKey_Escape, false) || ImGui::Button("Close"))
        {
            m_Preview.reset();
            ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
            return;
        }
        ImGui::SameLine();
        const bool hdr = m_Preview->kind == Asset::CatalogKind::Environment;
        ImGui::TextUnformatted(hdr ? "EXR (Linear HDR)" : "Texture preview");
        const auto path = PanelUi::Display(DisplayPath(m_Preview->path));
        const auto em = ImGui::GetFontSize();
        if (ImGui::BeginChild("##path", {0.f, em * 2.f}))
        {
            ImGui::TextWrapped("%s", path.c_str());
        }
        ImGui::EndChild();
        PreviewStyle style;
        if (hdr)
        {
            // 传给滤波和缓存的是半档整数. 预览不写入主视图的曝光请求.
            ImGui::SetNextItemWidth(std::max(5.f * em, std::min(18.f * em, ImGui::GetContentRegionAvail().x * .48f)));
            // 关闭内置的整数文案, 保留滑块矩形. 复位按钮可能在同一帧改值, 最后再在原位置绘制 EV.
            ImGui::SliderInt("##ev", &m_HalfStops, -24, 24, "",
                             ImGuiSliderFlags_AlwaysClamp | ImGuiSliderFlags_NoInput);
            const auto minimum = ImGui::GetItemRectMin();
            const auto maximum = ImGui::GetItemRectMax();
            ContinueRow("Reset EV");
            if (ImGui::Button("Reset EV"))
            {
                m_HalfStops = 0;
            }
            // 拖动和复位当帧都从生效的档位生成读数, 保持与本轮需求键一致.
            style.halfStops = m_HalfStops;
            char label[32];
            ImFormatString(label, sizeof(label), "Preview %.1f EV", style.halfStops * .5);
            ImGui::RenderTextClipped(minimum, maximum, label, nullptr, nullptr, {.5f, .5f});
        }
        else
        {
            ImGui::RadioButton("Color (sRGB)", &m_Data, 0);
            ContinueRow("Data (Linear RGB)");
            ImGui::RadioButton("Data (Linear RGB)", &m_Data, 1);
            style.use = m_Data ? PreviewUse::Data : PreviewUse::Color;
        }
        // 先预留状态行, 等待, 失败和细化都使用同一块画布. 完全裁剪时无大图请求.
        const auto pos = ImGui::GetCursorScreenPos();
        const auto available = ImGui::GetContentRegionAvail();
        const ImVec2 area{std::max(1.f, available.x), std::max(4.f * em, available.y - 4.f * em)};
        PreviewDisplay display;
        if (ImGui::IsRectVisible(area))
        {
            const auto scale = ImGui::GetIO().DisplayFramebufferScale;
            // 按帧缓冲像素选滤波档位. 绘制仍在逻辑画布中按源尺寸居中, 保留完整 UV.
            const float edge = std::max(area.x * scale.x, area.y * scale.y);
            display = state.thumbnails->RequestVisible(*state.assets, *state.assetBrowser,
                {*m_Preview, style, true, true}, edge, frame.thumbnailDemand);
            if (auto *image = display.image)
            {
                const float fit = std::min(area.x / display.width, area.y / display.height);
                const ImVec2 extent{std::max(1.f, display.width * fit), std::max(1.f, display.height * fit)};
                const ImVec2 start{pos.x + (area.x - extent.x) * .5f, pos.y + (area.y - extent.y) * .5f};
                ImGui::GetWindowDrawList()->AddImage(image->GetTexRef(), start,
                    {start.x + extent.x, start.y + extent.y});
            }
        }
        ImGui::Dummy(area);
        if (display.image)
        {
            ImGui::Text("%u x %u", display.width, display.height);
            if (hdr)
            {
                ImGui::SameLine();
                if (display.whiteLuminance)
                {
                    ImGui::Text("White %.6g cd/m^2", *display.whiteLuminance);
                }
                else
                {
                    ImGui::TextUnformatted("Relative radiance");
                }
            }
        }
        // 大图自身是优先项, 准入后不会再让出名额, 可直接显示请求返回的状态.
        ImGui::TextWrapped("%s", PanelUi::Display(display.status).c_str());
        ImGui::EndPopup();
    }

    // 候选, 动作或将退役的取景相机改变时, 已按下的控件不能把释放事件交给新目标.
    // 交换分界排除排队和迟到的旧按下. 准备只请求计划, 确认还须等可用按钮的显示回执.
    void AssetPanel::DrawDecision(const WorkspaceState &state, WorkspaceFrame &frame, bool ready, bool replacing)
    {
        const auto &browser = *state.assetBrowser;
        const auto &status = browser.Status();
        const bool prepare = status.phase == ModelChangePhase::Conflict;
        const char *label = prepare ? "Prepare reinstantiation" :
                            replacing ? "Confirm reinstantiation" : "Adopt candidate";
        const auto camera = replacing && state.view ? browser.RetiringCamera(*state.scene, *state.view) : std::nullopt;
        if (camera)
        {
            ImGui::PushID(static_cast<int>(camera->index));
            ImGui::PushID(std::to_string(camera->generation).c_str());
        }
        const auto id = ImGui::GetID(label);
        if (!ready || id != m_DecisionId)
        {
            m_DecisionInput = {};
            m_DecisionId = id;
        }
        const bool previous = ready &&
            m_DecisionInput.PreviousActivation(state.queuedAtSwap, state.activationInput, !prepare);
        ImGui::BeginDisabled(!ready || previous);
        if (m_DecisionInput.Button(label))
        {
            const auto action = prepare ? AssetBrowserAction::PlanReplacement : AssetBrowserAction::Confirm;
            frame.asset = AssetBrowserIntent{action, state.scene->Id(), {}, status.candidate, {}, camera};
            m_DecisionInput = {};
        }
        ImGui::EndDisabled();
        if (!ImGui::IsItemVisible())
        {
            m_DecisionInput = {};
        }
        else if (ready && !prepare && !m_DecisionInput.Presented() && !frame.asset)
        {
            frame.firstDecision = true;
            PanelUi::Tooltip(state.activationInput.waitingForDesktop ? "Waiting for desktop presentation" :
                             "Waiting for the confirmation button to be shown");
        }
        if (camera)
        {
            ImGui::PopID();
            ImGui::PopID();
        }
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
            const BrowserAsset target{visible->path, *visible->kind, selection->scene, selection->inspected};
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
                source.inspected.reset();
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
                    // 刷新失败或加载中也可能保留上次发布的记录. 这里展示其来源供核对, 卡片另查本次就绪状态.
                    const auto loaded = assets.StatusModel(id);
                    showState(loaded);
                    if (target.inspected && loaded.published && (loaded.published->inputFiles.empty() ||
                        loaded.published->inputFiles.front().fingerprint != *target.inspected))
                    {
                        ImGui::TextWrapped("Scene list and registered file differ. Refresh and choose again.");
                    }
                    if (loaded.published)
                    {
                        ImGui::TextWrapped("Scene %u / %s", loaded.published->sourceScene,
                                           SourcePrefix(loaded.published->sourceVersion).data());
                        ImGui::TextWrapped("%s", loaded.published->supportReport.View().data());
                    }
                    // 优先用已枚举文件的规则定位活动固定记录, 目录缺少证据时沿用记录的查找规则.
                    const auto *observed = catalog.published ? catalog.published->FindModel(target.path) : nullptr;
                    // 默认选项下列出同一路径的各个固定 scene. 是否实际绘制只认对应实例版本的视口回执.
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
            if (target.kind != Asset::CatalogKind::Model && state.thumbnails)
            {
                const auto *blocked = browser.PreviewBlock(target, id);
                ImGui::BeginDisabled(blocked || !allowEdits);
                if (ImGui::Button("Preview"))
                {
                    m_Preview = target;
                    m_OpenPreview = true;
                    m_Epoch = m_View.Epoch();
                    m_Data = m_HalfStops = 0;
                }
                ImGui::EndDisabled();
                if (blocked)
                {
                    ImGui::TextWrapped("%s", blocked);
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
                    frame.use->Place(state, frame, target);
                }
                ContinueRow("Scenes...");
                if (ImGui::Button("Scenes..."))
                {
                    frame.use->Inspect(state, target);
                }
                ImGui::EndDisabled();
            }
            if (target.kind == Asset::CatalogKind::Environment)
            {
                ContinueRow("Use...");
                if (ImGui::Button("Use..."))
                {
                    ImGui::OpenPopup("Use environment");
                }
                if (ImGui::BeginPopup("Use environment"))
                {
                    if (ImGui::MenuItem("Assign to World"))
                    {
                        frame.use->Environment(state, frame, target);
                    }
                    ImGui::EndPopup();
                }
            }
            ImGui::EndDisabled();
            if (target.kind == Asset::CatalogKind::Model)
            {
                // 放在操作区之后, 不占用固定行数的加载报告. 目录图不可见时仍能核对卸载原因.
                if (const auto *blocked = browser.PreviewBlock(target, id))
                {
                    ImGui::TextWrapped("%s", blocked);
                }
                ImGui::TextWrapped("3D preview uses the loaded source. Simplified lighting, blend coverage, "
                                   "no extension layers or instance overrides.");
            }
            ImGui::PopID();
            ImGui::PopID();
            ImGui::PopID();
        }
        // 切换选择不会改投已受理的刷新. 候选的路径, 源 scene 和编号始终从同一份状态取出.
        const auto &status = browser.Status();
        if (status.phase == ModelChangePhase::Idle || !status.target || status.document != state.scene->Id())
        {
            return;
        }
        using enum ModelChangePhase;
        ImGui::PushID(std::to_string(status.candidate).c_str());
        ImGui::SeparatorText("Model refresh");
        ImGui::TextWrapped("%s", PanelUi::Display(DisplayPath(status.target->path)).c_str());
        const bool pending = browser.CanCancel(state.scene->Id(), status.candidate);
        // 目录筛选只限制新的准备和确认. 用户仍可按原候选号保留旧组, 无需重新选择该文件.
        const bool located = m_View.Visible(*status.target) != nullptr;
        const auto review = browser.Review(*state.scene);
        const auto *replacement = browser.ReplacementPlan();
        {
            // 固定预览行数. 加载, 准备和复查时报告长度变化不能移动当前操作.
            PanelUi::Report report("Candidate", 5, DetailSlot("##candidate"));
            ImGui::TextUnformatted(status.phase == Applied && status.replacement ?
                                   "Rebuilt in scene" : AdoptionPhase(status.phase));
            if (const auto &diff = status.comparison)
            {
                const auto from = SourcePrefix(diff->previous);
                const auto to = SourcePrefix(diff->next);
                if (diff->difference == Asset::ModelDifference::Formatting)
                {
                    ImGui::TextUnformatted("JSON formatting only");
                }
                else if (!diff->color && !diff->geometry && !diff->images && !diff->dependencies)
                {
                    ImGui::TextUnformatted(diff->difference == Asset::ModelDifference::Unproven ?
                        "Source mapping unproven." : "Source bytes changed.");
                }
                else
                {
                    ImGui::TextWrapped("%s%s%s%s%s",
                        diff->difference == Asset::ModelDifference::Unproven ? "Mapping unproven. " : "",
                        diff->color ? "Base color. " : "", diff->geometry ? "Geometry. " : "",
                        diff->images ? "Image data. " : "", diff->dependencies ? "Dependencies. " : "");
                }
                ImGui::Text("Scene %u  %s -> %s", diff->scene, from.data(), to.data());
                if (from == to)
                {
                    // 短摘要可能相同. 仅在这种情况下补充两端首个不同的字节, 身份仍用全量摘要.
                    const auto first = std::ranges::mismatch(diff->previous, diff->next).in1;
                    if (first != diff->previous.end())
                    {
                        const auto i = static_cast<std::size_t>(first - diff->previous.begin());
                        ImGui::Text("Byte %zu: %02x -> %02x", i, unsigned(*first), unsigned(diff->next[i]));
                    }
                }
                ImGui::Text("%zu roots / %zu overrides", diff->instances, diff->overrides);
                if (status.phase == Applied && status.replacement)
                {
                    ImGui::Text("Removed by rebuild: %zu overrides", status.removedOverrides);
                }
                if (pending)
                {
                    ImGui::TextUnformatted(status.phase == Conflict ?
                        (diff->conflict == Scene::ModelConflict::Override ? "Override invalid." : "Review before rebuilding.") :
                        status.replacement ? "Rebuild removes listed edits." : "Adopt keeps valid overrides.");
                    ImGui::TextUnformatted("Save the scene after applying to record the new source.");
                }
                else if (status.phase == Applied)
                {
                    ImGui::TextUnformatted("Save the scene to record the new source. Files are checked again on save.");
                }
                if (status.replacement && !diff->reason.View().empty())
                {
                    ImGui::TextWrapped("%s", diff->reason.View().data());
                }
            }
            if (!status.detail.View().empty())
            {
                ImGui::TextWrapped("%s", status.detail.View().data());
            }
            if (status.resolvedScene)
            {
                ImGui::Text("Source scene %u", *status.resolvedScene);
            }
            else if (status.target->scene)
            {
                ImGui::Text("Requested scene %u", *status.target->scene);
            }
            else
            {
                ImGui::TextUnformatted("Default source scene");
            }
            ImGui::Text("Candidate #%llu / CPU %llu", static_cast<unsigned long long>(status.candidate),
                        static_cast<unsigned long long>(status.revision.value));
        }

        if (!located || status.phase == Kept)
        {
            if (!located && pending)
            {
                ImGui::TextWrapped("Locate the source to review or apply this candidate.");
            }
            if (ImGui::Button("Show source") && state.allowActions)
            {
                auto source = *status.target;
                if (status.phase == Kept && status.resolvedScene)
                {
                    // 还原这次实际比较的源 scene. 旧列表的主文件摘要只属于当时的列表选择.
                    source.scene = status.resolvedScene;
                    source.inspected.reset();
                }
                m_View.Locate(source);
                frame.locate = std::move(source);
            }
        }
        if (status.phase == Kept)
        {
            // 决定已结束, 浏览器不再持有候选. 保留恢复说明, 不把上次观察当成本次保存许可.
            ImGui::TextWrapped("%s", status.detail.View().data());
            ImGui::TextWrapped("Restore matching files, or use Refresh source and review the new version.");
        }
        if (pending)
        {
            ImGui::BeginDisabled(!allowEdits);
            if (located)
            {
                // 冲突动作只请求生成删除闭包. 有效计划取得驻留资格后, 确认才会发起源文件复查.
                const bool ready = allowEdits && review && (status.phase == Conflict || status.phase == Ready);
                DrawDecision(state, frame, ready, replacement != nullptr);
            }
            // 保留可跨越同一候选的加载与准备, 不借用确认的回执, 也不接受前一候选的按下.
            const auto keep = ImGui::GetID("Keep current version");
            if (keep != m_KeepId)
            {
                m_KeepId = keep;
                m_KeepInput = {};
            }
            ImGui::BeginDisabled(m_KeepInput.PreviousActivation(state.queuedAtSwap, state.activationInput));
            if (m_KeepInput.Button("Keep current version"))
            {
                intent(AssetBrowserAction::Cancel, {}, status.candidate);
            }
            ImGui::EndDisabled();
            ImGui::EndDisabled();
            if (located && review)
            {
                if (replacement)
                {
                    ImGui::TextWrapped("Replace %zu entities with %zu new entities. Root placement retained.",
                                       replacement->before.size(), replacement->after.size());
                    if (state.view && browser.RetiringCamera(*state.scene, *state.view))
                    {
                        const auto &id = *state.view->DocumentRequests().cameraEntityId;
                        ImGui::TextWrapped("Active camera %s will switch to navigation.", PanelUi::Display(id).c_str());
                    }
                }
                DrawImpact(state, *review, replacement != nullptr);
            }
        }
        ImGui::PopID();
    }
}
