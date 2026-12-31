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
