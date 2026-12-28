#include "Workspace.hpp"

#include <algorithm>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

#include <imgui.h>
#include <imgui_internal.h>

#include "ConfirmNumber.hpp"
#include "ImGui/EditorIcons.hpp"
#include "ImGui/UiTextures.hpp"
#include "PanelUi.hpp"
#include "PhysicalInspector.hpp"
#include "Session/ActionRouter.hpp"

/// @file
/// @brief 在主窗口绘制停靠面板, 收集手势, 菜单及快捷键动作.
/// 编辑意图交给 EditorSession, 标题和 VSync 请求随本轮结果交给 Runtime.
/// 菜单读取布局前的准备结果和已接受回执. 同轮视口的实际颜色由后续 UI 合成确定.

namespace Physara::Editor::Detail
{
    constexpr auto Control = static_cast<unsigned>(Platform::Modifier::Control);
    constexpr auto Shift = static_cast<unsigned>(Platform::Modifier::Shift);
    constexpr auto ShortcutModifiers = Control | Shift | static_cast<unsigned>(Platform::Modifier::Alt) |
                                       static_cast<unsigned>(Platform::Modifier::Super);

    /// @brief 文档和编辑动作的菜单标签与键盘映射共用同一描述.
    struct CommandItem
    {
        ActionId action;
        const char *label;
        const char *shortcut;
        Platform::Key key;
        unsigned modifiers;
    };


    static constexpr std::array FileItems{
        CommandItem{ActionId::NewScene, "New Scene", "Ctrl+N", Platform::Key::N, Control},
        CommandItem{ActionId::OpenScene, "Open Scene", "Ctrl+O", Platform::Key::O, Control},
        CommandItem{ActionId::SaveScene, "Save Scene", "Ctrl+S", Platform::Key::S, Control},
        CommandItem{ActionId::SaveSceneAs, "Save Scene As", "Ctrl+Shift+S", Platform::Key::S, Control | Shift},
        CommandItem{ActionId::CloseScene, "Close Scene", nullptr, Platform::Key::Unknown, 0},
        CommandItem{ActionId::ImportModel, "Import Model", nullptr, Platform::Key::Unknown, 0}};

    static constexpr std::array EditItems{
        CommandItem{ActionId::Undo, "Undo", "Ctrl+Z", Platform::Key::Z, Control},
        CommandItem{ActionId::Redo, "Redo", "Ctrl+Y", Platform::Key::Y, Control},
        CommandItem{ActionId::DeleteSelection, "Delete", "Delete", Platform::Key::Delete, 0}};

    static constexpr std::array ToolItems{
        CommandItem{ActionId::Move, "Move", "W", Platform::Key::W, 0},
        CommandItem{ActionId::Rotate, "Rotate", "E", Platform::Key::E, 0},
        CommandItem{ActionId::Scale, "Scale", "R", Platform::Key::R, 0}};
    static constexpr CommandItem FrameCommand{
        ActionId::FrameSelection, "Frame Selection", "F", Platform::Key::F, 0};

    static constexpr CommandItem FocusCommand{
        ActionId::FocusViewport, "Focus Viewport", "F11", Platform::Key::F11, 0};
    static constexpr CommandItem InspectorCommand{
        ActionId::ToggleInspector, "Inspector", "Ctrl+Shift+I", Platform::Key::I, Control | Shift};
    static constexpr std::array ViewItems{FocusCommand, InspectorCommand, FrameCommand};

    /// @brief 将当前 View 请求的状态转换为面板用语. 是否存在仍可显示的上一代颜色另由 View 提供.
    const char *ViewStatus(Renderer::ViewSettingReason reason) noexcept
    {
        using enum Renderer::ViewSettingReason;
        switch (reason)
        {
        case None: return "Applied";
        case LayoutPending: return "Pending - waiting for viewport layout";
        case SlotPending: return "Pending - waiting for a frame slot";
        case SubmissionPending: return "Pending - waiting for accepted output";
        case ViewportSamplingPending: return "Pending - waiting for viewport sampling";
        case UploadPending: return "Pending - waiting for upload";
        case InvalidExtent: return "Failed - invalid viewport pixel extent";
        case TextureSizeLimit: return "Failed - device texture size limit";
        case DiagnosticBudget: return "Failed - diagnostic texture budget";
        case CameraUnavailable: return "Failed - scene camera unavailable";
        case InvalidProjection: return "Failed - invalid camera projection";
        case InvalidImageRect: return "Failed - camera image does not fit the viewport";
        case InvalidSampling: return "Failed - invalid camera sampling profile";
        case ScenePreparationFailed: return "Failed - scene preparation";
        case ScenePipelineUnavailable: return "Failed - scene pipeline unavailable";
        case ShaderPending: return "Pending - preparing Shader pipelines";
        case SceneResidencyPending: return "Pending - waiting for scene residency";
        case SceneResidencyLimit: return "Failed - scene residency budget";
        case SceneAttachmentLimit: return "Failed - scene attachment limit";
        case SceneUnsupported: return "Failed - unsupported scene geometry";
        case SceneUploadLimit: return "Failed - scene upload limit";
        case SceneLightTableRejected: return "Failed - visible light table rejected";
        case EnvironmentPending: return "Pending - preparing HDR environment or DFG";
        case EnvironmentRejected: return "Failed - HDR environment unavailable";
        case DisplayUnavailable: return "Failed - display processing unavailable";
        case InvalidViewRequest: return "Failed - stale or duplicate view request";
        case ViewCapacityLimit: return "Failed - offscreen view capacity";
        case SceneOutputUnavailable: return "No scene output";
        }
        return "";
    }

    /// @brief CPU 阴影准备的状态及额度用语. 其结果可与上一接受场景同时显示.
    const char *ShadowStatus(Renderer::ShadowPlanReason reason) noexcept
    {
        using enum Renderer::ShadowPlanReason;
        switch (reason)
        {
        case Planned: return "Planned";
        case Disabled: return "Disabled";
        case ViewUnavailable: return "View unavailable";
        case DepthArrayUnavailable: return "Depth array unsupported";
        case DeviceSizeLimit: return "Device size limit";
        case NoLights: return "No visible lights";
        case NoReceiverCoverage: return "Outside receiver coverage";
        case InvalidVolume: return "Unrepresentable shadow volume";
        case DirectionalLimit: return "Primary directional light limit";
        case Budget: return "Layer or byte budget";
        case StorageUnavailable: return "CPU allocation failed";
        case RevisionExhausted: return "Plan revision exhausted";
        case LightUnavailable: return "Selected light unavailable";
        case Count: break;
        }
        return "";
    }

    /// @brief 用灯型和名称生成预览. 同名灯由调用处的实体身份区分, 空名称改用文档 ID.
    static std::string ShadowLightLabel(const Scene::EntityRecord &record, Asset::ModelLightKind kind)
    {
        std::string label(kind == Asset::ModelLightKind::Directional ? "Directional light" : LocalShadowPreviewName(kind));
        label.append(" - ");
        label.append(PanelUi::Display(record.properties.name.empty() ? record.id : record.properties.name));
        return label;
    }

    // 按字段散列, 不读取句柄填充字节. 调用者另用所属文档隔离跨场景的同号实体.
    static void PushTarget(std::uint32_t index, std::uint64_t generation)
    {
        ImGui::PushID(static_cast<int>(ImHashData(&generation, sizeof(generation), index)));
    }

    // 常量选项沿用 ImGui 的下拉选择行为, 项数来自调用方的数组.
    template <std::size_t Count>
    static bool Choice(const char *label, int &index, const char *const (&options)[Count])
    {
        return ImGui::Combo(PanelUi::Field(label).c_str(), &index, options, static_cast<int>(Count));
    }

    /// @brief 在当前请求的副本上编辑过滤和预算等字段. 调用者在帧边界一次提交, 保留未显示的级联和距离设置.
    static void EditShadowSettings(Renderer::ShadowSettings &settings)
    {
        const char *filters[] = {"Hard", "PCF 3x3"};
        int filter = settings.filter == Renderer::ShadowFilter::Hard ? 0 : 1;
        ImGui::Checkbox("Shadows", &settings.enabled);
        if (Choice("Shadow filter", filter, filters))
        {
            settings.filter = filter == 0 ? Renderer::ShadowFilter::Hard : Renderer::ShadowFilter::Pcf;
        }
        constexpr std::array<std::uint32_t, 3> Edges{1024, 512, 256};
        const char *edgeNames[] = {"1024 texels", "512 texels", "256 texels"};
        int edge = static_cast<int>(std::ranges::find(Edges, settings.edge) - Edges.begin());
        if (Choice("Shadow resolution", edge, edgeNames))
        {
            settings.edge = Edges[edge];
        }
        constexpr std::uint64_t MiB = 1024 * 1024;
        constexpr std::array Budgets{4 * MiB, 8 * MiB, 16 * MiB, 32 * MiB};
        const char *budgetNames[] = {"4 MiB", "8 MiB", "16 MiB", "32 MiB"};
        int budget = static_cast<int>(std::ranges::find(Budgets, settings.byteBudget) - Budgets.begin());
        if (Choice("Shadow budget per view", budget, budgetNames))
        {
            settings.byteBudget = Budgets[budget];
        }
    }

    const char *ShadowFilterName(Renderer::ShadowFilter filter) noexcept
    {
        return filter == Renderer::ShadowFilter::Hard ? "Hard" : "PCF 3x3";
    }

    /// @brief 解释一笔反射回执. 建立历史的颜色还没有执行追踪, 容量不足时显示对应的资源限制.
    static const char *ReflectionStatus(const Renderer::ReflectionReceipt &receipt) noexcept
    {
        using enum Renderer::ReflectionState;
        switch (receipt.state)
        {
        case Disabled: return "Off";
        case NoConsumer: return "No opaque environment reflection consumer";
        case Orthographic: return "Orthographic projection unsupported";
        case ProjectionRange: return "Projection outside the supported numeric range";
        case FormatUnavailable: return "Required image format unavailable";
        case ShaderPending: return "Waiting for reflection pipelines";
        case ShaderUnavailable: return "Reflection shader unavailable";
        case Capacity: return Renderer::DescribeReflectionCapacity(receipt.capacity);
        case Primed: return "History established";
        case Traced: return "Traced";
        }
        return "Unavailable";
    }

    /// @brief 收集反射档位意图, 分开显示当前画面状态和同场景最近接受的受光票据.
    /// 诊断画面可以替换当前颜色, 但不更新反射所用的历史来源.
    static void DrawReflections(const Renderer::View &view, const Scene::Scene *scene, bool allowEdits,
                                WorkspaceFrame &frame)
    {
        using namespace Renderer;
        constexpr const char *names[]{"Off", "Low", "High"};
        const auto requested = view.DocumentRequests().screenSpaceReflections;
        int quality = static_cast<int>(requested);
        ImGui::BeginDisabled(!allowEdits || !scene);
        const bool changed = Choice("Screen space reflections", quality, names);
        ImGui::EndDisabled();
        if (scene && changed)
        {
            frame.reflections = ReflectionIntent{scene->Id(), view.Id(), static_cast<ReflectionQuality>(quality)};
        }
        if (!scene)
        {
            return;
        }
        PanelUi::Report report("Reflections", 2);
        const auto *current = view.CurrentScenePreview(*scene);
        const char *status = "Awaiting current view";
        if (current)
        {
            status = ReflectionStatus(current->reflections);
        }
        else if (const auto reason = view.Settings().reason; reason != ViewSettingReason::None)
        {
            status = ViewStatus(reason);
        }
        else if (view.HasAcceptedTestPattern())
        {
            status = "Test pattern has no reflection consumer";
        }
        ImGui::Text("Current SSR: %s", status);
        std::uint64_t ticket{};
        if (const auto *last = view.LastReflections(scene->Id(), ticket))
        {
            ImGui::Text("Accepted SSR: %s / %s, ticket %llu", names[std::size_t(last->quality)],
                ReflectionStatus(*last), static_cast<unsigned long long>(ticket));
            if (last->predecessor)
            {
                ImGui::Text("Reflection source ticket: %llu", static_cast<unsigned long long>(last->predecessor));
            }
        }
        else
        {
            ImGui::TextUnformatted("Accepted SSR: Unconfirmed");
        }
    }

    /// @brief 提交主 View 的档位意图, 分别显示当前颜色的不可用原因和最近一次普通颜色的接触回执.
    static void DrawContactShadows(const Renderer::View &view, const Scene::Scene *scene, bool allowEdits,
                                   WorkspaceFrame &frame)
    {
        using namespace Renderer;
        constexpr const char *names[]{"Off", "Low", "High"};
        const auto requested = view.DocumentRequests().contactShadows;
        int quality = static_cast<int>(requested);
        ImGui::BeginDisabled(!allowEdits || !scene);
        const bool changed = Choice("Contact shadows", quality, names);
        ImGui::EndDisabled();
        if (changed && scene)
        {
            frame.contactShadows = ContactShadowIntent{scene->Id(), view.Id(), static_cast<ContactShadowQuality>(quality)};
        }
        if (!scene)
        {
            return;
        }
        PanelUi::Report report("Contact", 2);
        const auto last = view.LastRenderedContactShadows(scene->Id());
        const auto *current = view.CurrentScenePreview(*scene);
        // 优先展示匹配画面的原因. 缺少匹配画面时, 已关闭的阴影开关仍能确定主光组不可用.
        const auto currentReason = current ? current->contactShadows.reason :
            (requested != ContactShadowQuality::Off && !view.RequestedShadows().enabled ?
                ContactShadowReason::NoDirectionalGroup : ContactShadowReason::None);
        if (!last)
        {
            ImGui::TextUnformatted("Contact shadow state - Unconfirmed");
        }
        else
        {
            const auto &work = last->receipt.work;
            // 诊断可以替换显示色. 用票据和文档代判断这份普通受光回执应显示为当前还是历史.
            const bool matches = current && current->submission == last->submission &&
                last->documentRevision == view.DocumentRevision();
            ImGui::Text("%s contact shadows - %s (frame %llu)", matches ? "Effective" : "Last accepted",
                work ? names[std::size_t(work->selection.quality)] : "Off",
                static_cast<unsigned long long>(last->submission));
            if (work)
            {
                const auto light = scene->Get(work->selection.light);
                if (light)
                {
                    const auto label = ShadowLightLabel(light->record, Asset::ModelLightKind::Directional);
                    ImGui::TextUnformatted(label.c_str());
                }
                else
                {
                    ImGui::Text("Directional light %u (generation %llu)", work->selection.light.index,
                        static_cast<unsigned long long>(work->selection.light.generation));
                }
                ImGui::Text("1 trace pass, up to %u steps, %u x %u, %llu logical bytes", work->stepLimit,
                    work->extent.width, work->extent.height, static_cast<unsigned long long>(work->LogicalBytes()));
            }
            else if (last->receipt.reason != currentReason)
            {
                ImGui::TextWrapped("Last accepted reason - %s", DescribeContactShadowReason(last->receipt.reason));
            }
        }
        if (currentReason != ContactShadowReason::None)
        {
            ImGui::TextWrapped("%s", DescribeContactShadowReason(currentReason));
        }
    }

    /// @brief 记录本 View 的选择意图, 同时区分当前 CPU 计划, 显示退路和最后接受的诊断.
    static void DrawViewShadows(const WorkspaceState &state, const Renderer::RenderedScene *accepted,
                                bool allowEdits, WorkspaceFrame &frame)
    {
        using namespace Renderer;
        const auto &view = *state.view;
        const auto &selection = view.RequestedShadowDiagnostic();
        const auto *local = std::get_if<LocalShadowSelection>(&selection);
        const bool cascades = std::holds_alternative<CascadeDiagnostic>(selection);
        const auto entity = local && state.scene ? state.scene->Get(local->light) : std::nullopt;
        const std::string label = local ? (entity && entity->record.properties.light &&
            entity->record.properties.light->type == local->kind ? ShadowLightLabel(entity->record, local->kind) :
            "Selected light unavailable") : (cascades ? "Directional CSM" : "Off");

        const auto requested = view.RequestedShadows();
        auto shadows = requested;
        ImGui::BeginDisabled(!allowEdits || !state.scene);
        EditShadowSettings(shadows);
        if (shadows != requested)
        {
            frame.shadowSettings = ShadowSettingsIntent{view.Id(), shadows};
        }
        const auto document = state.scene ? state.scene->Id() : Scene::SceneId{};
        PushTarget(document.index, document.generation);
        if (ImGui::BeginCombo(PanelUi::Field("Shadow diagnostic").c_str(), nullptr))
        {
            if (ImGui::Selectable("Off", !local && !cascades))
            {
                frame.shadowDiagnostic = ShadowDiagnosticIntent{view.Id(), {}};
            }
            if (ImGui::Selectable("Directional CSM", cascades))
            {
                frame.shadowDiagnostic = ShadowDiagnosticIntent{view.Id(), CascadeDiagnostic{}};
            }
            if (state.scene)
            {
                state.scene->VisitEntities([&](Scene::EntityHandle handle, const Scene::EntityView &candidate)
                {
                    const auto &light = candidate.record.properties.light;
                    if (light && light->type != Asset::ModelLightKind::Directional)
                    {
                        const LocalShadowSelection option{handle, light->type};
                        const auto name = ShadowLightLabel(candidate.record, light->type);
                        PushTarget(handle.index, handle.generation);
                        if (PanelUi::SelectText(name, local && *local == option))
                        {
                            frame.shadowDiagnostic = ShadowDiagnosticIntent{view.Id(), option};
                        }
                        ImGui::PopID();
                    }
                });
            }
            ImGui::EndCombo();
        }
        PanelUi::ComboPreview(label);
        ImGui::PopID();
        ImGui::EndDisabled();

        PanelUi::Report report("Shadow", 3);
        if (const auto &last = view.LastShadowDiagnostic(); last && state.scene && last->scene == state.scene->Id())
        {
            if (const auto *past = std::get_if<LocalShadowSelection>(&last->selection))
            {
                ImGui::Text("Last accepted %s / light %u:%llu / ticket %llu", LocalShadowPreviewName(past->kind),
                            past->light.index, static_cast<unsigned long long>(past->light.generation),
                            static_cast<unsigned long long>(last->submission));
            }
            else
            {
                ImGui::Text("Last accepted CSM / ticket %llu", static_cast<unsigned long long>(last->submission));
            }
        }
        if (!state.scene)
        {
            return;
        }
        const auto settings = view.Settings();
        const auto revisions = state.scene->Versions();
        const auto scene = state.scene->Id();
        const auto *planned = state.statistics && state.statistics->shadows[0] ? &*state.statistics->shadows[0] : nullptr;
        // 计划和颜色分别核对各自的来源. 相机移动时仍可查看上次接受的诊断和票据.
        if (planned && planned->view == view.Id() && planned->layoutRevision == settings.requestRevision &&
            planned->plan.scene == scene && planned->plan.contentRevision == revisions.renderContent &&
            planned->plan.requestRevision == view.ShadowRequestRevision() &&
            planned->sceneCameraRevision == revisions.camera && planned->documentRevision == view.DocumentRevision())
        {
            const auto &plan = planned->plan;
            ImGui::Text("Shadow plan: %s / %u requested, %u planned texels",
                        ShadowStatus(local || cascades ? plan.diagnosticReason : plan.reason),
                        plan.requestedEdge, plan.effectiveEdge);
            const auto budgetRejected = plan.unallocated[static_cast<std::size_t>(ShadowPlanReason::Budget)];
            if (budgetRejected != 0)
            {
                ImGui::Text("%zu light groups exceed the shadow budget", budgetRejected);
            }
        }
        if (settings.reason != ViewSettingReason::None && (requested.enabled || local || cascades))
        {
            ImGui::Text("Shadow output: %s", ViewStatus(settings.reason));
        }
        else if (accepted && accepted->scene == scene && accepted->contentRevision == revisions.renderContent &&
                 accepted->shadowRequestRevision == view.ShadowRequestRevision() &&
                 accepted->camera.sceneCameraRevision == revisions.camera &&
                 accepted->documentRevision == view.DocumentRevision() &&
                 (local ? accepted->localShadow == *local :
                          (cascades ? accepted->directionalCascades != 0 : accepted->shadows.has_value())))
        {
            ImGui::TextUnformatted("Shadow output: accepted");
            if (const auto &work = accepted->shadows)
            {
                ImGui::Text("%s / %u texels / %u layers", ShadowFilterName(work->filter), work->edge, work->layers);
            }
        }
    }

    /// @brief 用调用方选定的场景请求或已接受帧显示同一路径可对照的源代, 查询参数和角色.
    static void DrawEnvironmentSummary(const char *label, const Scene::SceneEnvironment &environment)
    {
        const auto source = environment.source->source.generic_u8string();
        ImGui::TextWrapped("%s - %s", label, reinterpret_cast<const char *>(source.c_str()));
        constexpr char Hex[] = "0123456789abcdef";
        char fingerprint[13]{};
        for (std::size_t index = 0; index < 6; ++index)
        {
            const auto value = environment.source->sourceFingerprint[index];
            fingerprint[index * 2] = Hex[value >> 4];
            fingerprint[index * 2 + 1] = Hex[value & 15];
        }
        ImGui::TextWrapped("Source revision %llu, SHA-256 %.12s",
                           static_cast<unsigned long long>(environment.source->revision.value), fingerprint);
        const auto &settings = environment.settings;
        const auto &rotation = settings.rotation;
        ImGui::TextWrapped("Rotation xyzw (%.9g, %.9g, %.9g, %.9g)",
                           rotation[0], rotation[1], rotation[2], rotation[3]);
        const auto *roles = settings.lighting ? (settings.sky ? "Lighting and sky" : "Lighting") : "Sky";
        if (const auto white = environment.source->image.whiteLuminance)
        {
            ImGui::TextWrapped("%s, file white %.4g cd/m2, intensity %.4g", roles, double(*white), settings.intensity);
        }
        else
        {
            ImGui::TextWrapped("%s, relative radiance, intensity %.4g", roles, settings.intensity);
        }
    }


    /// @brief 选择器读取文档请求, 档位标签和帧号取自同一份已接受的颜色计划.
    /// 没有合格体积 Draw 的普通帧也有票据, 其计划中的色散档位为空.
    static void DrawDispersionQuality(const Renderer::View &view, const Scene::Scene *scene, bool allowEdits,
                                      WorkspaceFrame &frame)
    {
        using Renderer::DispersionQuality;
        constexpr const char *names[]{"Single IOR", "RGB"};
        int quality = static_cast<int>(view.DocumentRequests().dispersionQuality);
        ImGui::BeginDisabled(!allowEdits || !scene);
        const bool changed = Choice("Dispersion quality", quality, names);
        ImGui::EndDisabled();
        if (changed && scene)
        {
            frame.dispersionQuality = DispersionQualityIntent{scene->Id(), view.Id(),
                static_cast<DispersionQuality>(quality)};
        }
        if (!scene)
        {
            return;
        }
        PanelUi::Report report("Dispersion", 2);
        const auto *current = view.CurrentScenePreview(*scene);
        const auto &last = view.LastRenderedScene();
        const bool currentDiagnostic = current && (current->directionalCascades || current->localShadow);
        const bool colorMatches = current && current->mode == Renderer::PreviewMode::PhysicalLighting &&
            !currentDiagnostic;
        if (last && last->scene == scene->Id() && last->mode == Renderer::PreviewMode::PhysicalLighting &&
            !last->directionalCascades && !last->localShadow)
        {
            const auto &plan = last->layerColors.plan;
            const auto effective = plan ? plan->dispersionQuality : std::nullopt;
            ImGui::Text("%s dispersion - %s (frame %llu)", colorMatches ? "Effective" : "Last accepted",
                effective ? names[std::size_t(*effective)] : "No eligible dispersion draw",
                static_cast<unsigned long long>(last->submission));
        }
        if (view.Preview() != Renderer::PreviewMode::PhysicalLighting || currentDiagnostic)
        {
            ImGui::TextUnformatted("Dispersion applies in normal Physical Lighting.");
            return;
        }
        const auto status = view.OpaqueSettings(scene->Id());
        if (status.HasPreparationIssue())
        {
            ImGui::TextWrapped("Dispersion preparation - %s",
                status.detail ? status.detail->View().data() : ViewStatus(status.reason));
        }
        else if (!colorMatches)
        {
            const auto reason = view.Settings().reason;
            ImGui::TextWrapped("Dispersion preparation - %s", reason == Renderer::ViewSettingReason::None ?
                "Awaiting a matching normal Physical Lighting frame" : ViewStatus(reason));
        }
    }

    /// @brief 编辑完整的 AO 请求并以正常颜色提交为实际生效依据.
    static void DrawAmbientOcclusion(const Renderer::View &view, const Scene::Scene *scene, bool allowEdits,
                                     WorkspaceFrame &frame)
    {
        using namespace Renderer;
        const char *qualities[]{"Low", "Medium", "High"};
        auto request = view.DocumentRequests().ambientOcclusion;
        int quality = static_cast<int>(request.quality);
        PanelUi::Section("Screen Ambient Occlusion");
        ImGui::BeginDisabled(!allowEdits || !scene);
        bool changed = ImGui::Checkbox("Enable screen AO", &request.enabled);
        changed |= Choice("AO quality", quality, qualities);
        const double minRadius = std::max(0.01, 2.0 * request.biasMeters);
        constexpr double maxRadius = 5.0, zero = 0.0, maxIntensity = 2.0;
        changed |= ImGui::SliderScalar(PanelUi::Field("AO radius [m]").c_str(), ImGuiDataType_Double,
            &request.radiusMeters,
            &minRadius, &maxRadius, "%.3f", ImGuiSliderFlags_NoInput);
        const double maxBias = 0.5 * request.radiusMeters;
        changed |= ImGui::SliderScalar(PanelUi::Field("AO bias [m]").c_str(), ImGuiDataType_Double, &request.biasMeters,
            &zero, &maxBias, "%.3f", ImGuiSliderFlags_NoInput);
        changed |= ImGui::SliderScalar(PanelUi::Field("AO intensity").c_str(), ImGuiDataType_Double, &request.intensity,
            &zero, &maxIntensity, "%.2f", ImGuiSliderFlags_NoInput);
        ImGui::EndDisabled();
        if (changed && scene)
        {
            request.quality = static_cast<AmbientOcclusionQuality>(quality);
            frame.ambientOcclusion = AmbientOcclusionIntent{scene->Id(), view.Id(), request};
        }
        if (!scene)
        {
            return;
        }
        PanelUi::Report report("Occlusion", 2);
        const auto last = view.LastRenderedAmbientOcclusion(scene->Id());
        const auto *current = view.CurrentScenePreview(*scene);
        const bool matches = current && last && current->submission == last->submission;
        if (last)
        {
            const auto &ao = last->receipt;
            ImGui::Text("%s AO - %s (frame %llu)", matches ? "Effective" : "Last accepted",
                ao.settings ? qualities[std::size_t(ao.settings->quality)] : "Off",
                static_cast<unsigned long long>(last->submission));
            if (ao.settings)
            {
                ImGui::Text("SAO samples at %u x %u", ao.workExtent.width, ao.workExtent.height);
            }
            else if (ao.reason != Renderer::AmbientOcclusionReason::None)
            {
                ImGui::TextWrapped("%s", Renderer::DescribeAmbientOcclusionReason(ao.reason));
            }
        }
        else
        {
            ImGui::TextUnformatted("AO state - Unconfirmed");
        }
        const auto *displayed = view.AcceptedScenePreview();
        const bool normalRequested = IsLitPreview(view.Preview());
        const bool diagnostic = !normalRequested || view.HasAcceptedTestPattern() ||
            (displayed && displayed->scene == scene->Id() &&
             (!IsLitPreview(displayed->mode) || displayed->directionalCascades || displayed->localShadow));
        if (diagnostic)
        {
            ImGui::TextUnformatted("Diagnostic preview. Normal lighting confirms screen AO.");
        }
        const auto reason = view.Settings().reason;
        if (normalRequested && !matches && (!diagnostic || reason != ViewSettingReason::None))
        {
            ImGui::TextWrapped("AO preparation - %s", reason == ViewSettingReason::None ?
                "Awaiting a matching normal AO frame" : ViewStatus(reason));
        }
    }

    /// @brief 编辑当前文档的路径请求. 有效路径和准备原因分别来自已接受的受光计划和当轮候选.
    static void DrawOpaquePath(const Renderer::View &view, Scene::SceneId scene, bool allowEdits,
                               WorkspaceFrame &frame)
    {
        // 同一序表用于请求控件和有效路径回显. 后者从最近接受的受光提交取值.
        constexpr const char *names[]{"Forward", "Forward+", "Deferred"};
        static_assert(IM_ARRAYSIZE(names) == static_cast<int>(Renderer::OpaquePath::Deferred) + 1);
        const auto status = view.OpaqueSettings(scene);
        int path = static_cast<int>(status.requested);
        ImGui::BeginDisabled(!allowEdits || !scene.IsValid());
        const bool changed = Choice("Requested opaque path", path, names);
        ImGui::EndDisabled();
        if (changed)
        {
            frame.opaquePath = OpaquePathIntent{scene, view.Id(), static_cast<Renderer::OpaquePath>(path)};
        }
        PanelUi::Report report("Path", 2);
        ImGui::Text("Effective opaque path - %s", status.effective ?
            names[static_cast<std::size_t>(*status.effective)] : "Awaiting a lit scene frame");
        // 测试图与诊断帧按实际接受的显示色提示范围. 有效路径仍来自最近接受的受光计划.
        const auto *displayed = view.AcceptedScenePreview();
        if (!Renderer::IsLitPreview(view.Preview()) || view.HasAcceptedTestPattern() ||
            (displayed && (!Renderer::IsLitPreview(displayed->mode) ||
                           displayed->directionalCascades || displayed->localShadow)))
        {
            ImGui::TextUnformatted("Opaque path applies to the regular lighting previews.");
        }
        // 原策略可以用最新输入继续出图. 请求的准备原因与上面的有效路径分别更新.
        if (status.HasPreparationIssue())
        {
            ImGui::TextUnformatted(ViewStatus(status.reason));
            if (status.detail)
            {
                const auto detail = status.detail->View();
                ImGui::TextWrapped("%.*s", static_cast<int>(detail.size()), detail.data());
            }
        }
    }

    /// @brief 雾控件只更新请求. 当前画面和最近一次匹配物理提交具有各自的状态.
    static void DrawHeightFog(const Renderer::View &view, const Scene::Scene *scene, bool allowEdits,
                              WorkspaceFrame &frame)
    {
        using namespace Renderer;
        constexpr const char *names[]{"Off", "Analytic"};
        const auto requested = view.DocumentRequests().heightFog;
        int quality = static_cast<int>(requested);
        ImGui::BeginDisabled(!allowEdits || !scene);
        const bool changed = Choice("Height fog", quality, names);
        ImGui::EndDisabled();
        if (!scene)
        {
            return;
        }
        if (changed)
        {
            frame.heightFog = HeightFogIntent{scene->Id(), view.Id(), static_cast<HeightFogQuality>(quality)};
        }
        constexpr const char *states[]{"Off", "Physical Lighting only", "No scene fog medium", "Zero extinction",
            "Waiting for fog pipeline", "Fog program unavailable", "Fog inputs outside the supported numeric range",
            "Analytic"};
        static_assert(std::size(states) == std::size_t(HeightFogState::Analytic) + 1);
        PanelUi::Report report("Fog", 2);
        const char *status = "Awaiting current view";
        // 当前状态要求画面与此刻的场景和请求相符. 下方的物理回执按 Scene 身份查询, 可跨诊断帧显示.
        if (const auto *current = view.CurrentScenePreview(*scene))
        {
            status = current->display.profile == DisplayProfile::AcesSdr ?
                states[std::size_t(current->heightFog)] : states[std::size_t(HeightFogState::Diagnostic)];
        }
        else if (const auto reason = view.Settings().reason; reason != ViewSettingReason::None)
        {
            status = ViewStatus(reason);
        }
        else if (view.HasAcceptedTestPattern())
        {
            status = "Test pattern has no fog consumer";
        }
        ImGui::Text("Current fog: %s", status);
        if (const auto *last = view.LastHeightFog(scene->Id()))
        {
            const bool enabled = last->state == HeightFogState::Analytic;
            ImGui::Text("Accepted fog: %s, ticket %llu", names[enabled],
                        static_cast<unsigned long long>(last->submission));
        }
        else
        {
            ImGui::TextUnformatted("Accepted fog: no physical frame yet");
        }
        if (requested == HeightFogQuality::Analytic)
        {
            ImGui::TextWrapped("Sky uses a finite fog distance. Transparency uses one representative depth.");
        }
    }

    /// @brief 显示当前请求及实际接受的镜头状态, 请求变化期间标出仍在显示的上一图.
    static void DrawDepthOfField(const Renderer::View &view, const Scene::Scene *scene, bool allowEdits,
                                 WorkspaceFrame &frame)
    {
        using namespace Renderer;
        constexpr const char *names[]{"Off", "Physical"};
        int quality = static_cast<int>(view.DocumentRequests().depthOfField);
        ImGui::BeginDisabled(!allowEdits || !scene);
        const bool changed = Choice("Depth of field", quality, names);
        ImGui::EndDisabled();
        if (!scene)
        {
            return;
        }
        if (changed)
        {
            frame.depthOfField = DepthOfFieldIntent{scene->Id(), view.Id(), static_cast<DepthOfFieldQuality>(quality)};
        }
        constexpr const char *status[]{"Off", "Physical Lighting only", "Unsupported on orthographic cameras",
            "Focus distance must exceed a valid focal length", "Lens coefficients outside the supported range",
            "Depth or intermediate formats unavailable", "View attachment budget exceeded",
            "Waiting for lens pipelines", "Lens program unavailable", "Physical"};
        static_assert(std::size(status) == std::size_t(DepthOfFieldState::Physical) + 1);
        PanelUi::Report report("Lens", 2);
        if (const auto *current = view.CurrentScenePreview(*scene))
        {
            ImGui::TextWrapped("Effective depth of field: %s", status[std::size_t(current->depthOfField)]);
            return;
        }
        const auto reason = view.Settings().reason;
        // 只有当前就绪的测试图能确认诊断旁路. 新请求等待期间, 上笔场景票据单列为先前结果.
        if (view.HasAcceptedTestPattern() && reason == ViewSettingReason::None)
        {
            ImGui::TextUnformatted("Effective depth of field: test pattern bypass");
            return;
        }
        ImGui::TextWrapped("Current depth of field: %s", reason == ViewSettingReason::None ?
            "Awaiting matching view output" : ViewStatus(reason));
        if (const auto *previous = view.AcceptedScenePreview(); previous && previous->scene == scene->Id())
        {
            ImGui::TextWrapped("Previous accepted depth of field: %s (ticket %llu)",
                status[std::size_t(previous->depthOfField)], static_cast<unsigned long long>(previous->submission));
        }
        else
        {
            ImGui::TextUnformatted("Effective depth of field: awaiting first scene output");
        }
    }

    /// @brief 作者设置依次收集为同一条意图. 有效状态只跟随匹配画面, 旧正常票据可单独回看.
    static void DrawBloom(const Renderer::View &view, const Scene::Scene *scene, bool allowEdits, WorkspaceFrame &frame)
    {
        using namespace Renderer;
        constexpr const char *qualities[]{"Off", "Low", "High"};
        constexpr const char *reasons[]{"Off", "Zero gain", "Physical Lighting only", "HDR format unavailable",
            "Waiting for Bloom programs", "Bloom program unavailable", "View attachment budget exceeded",
            "Waiting for upload capacity", "Upload budget exceeded"};
        static_assert(std::size(qualities) == std::size_t(BloomQuality::High) + 1);
        static_assert(std::size(reasons) == std::size_t(BloomState::Applied));

        const auto &previous = view.DocumentRequests().bloom;
        auto settings = previous;
        int quality = static_cast<int>(settings.quality);
        const auto sceneId = scene ? scene->Id() : Scene::SceneId{};
        // 切换文档时淘汰旧文档的输入草稿. 主 View 在本窗口内有稳定身份.
        ImGui::PushID(static_cast<int>(sceneId.generation));
        ImGui::PushID(static_cast<int>(sceneId.generation >> 32));
        ImGui::BeginDisabled(!allowEdits || !scene);
        if (Choice("Bloom quality", quality, qualities))
        {
            settings.quality = static_cast<BloomQuality>(quality);
        }
        std::optional<Core::BoundedText> inputError;
        if (const auto value = ConfirmNumber<double>("Bloom threshold (scene-linear)", previous.threshold, inputError))
        {
            settings.threshold = *value;
        }
        if (const auto value = ConfirmNumber<double>("Bloom gain (linear)", previous.intensity, inputError))
        {
            settings.intensity = *value;
        }
        ImGui::EndDisabled();
        ImGui::PopID();
        ImGui::PopID();
        if (inputError)
        {
            frame.physicalInputError = std::move(inputError);
        }
        else if (scene && settings != previous)
        {
            frame.bloom = BloomIntent{sceneId, view.Id(), settings};
        }
        if (!scene)
        {
            return;
        }
        PanelUi::Report report("Bloom", 2);
        const auto reason = view.Settings().reason;
        const auto *current = view.CurrentScenePreview(*scene);
        const auto *last = view.LastBloom(sceneId);
        const bool diagnostic = (current && (current->mode != PreviewMode::PhysicalLighting ||
            current->directionalCascades || current->localShadow)) ||
            (view.HasAcceptedTestPattern() && reason == ViewSettingReason::None);
        const bool matches = current && last && current->submission == last->submission && !diagnostic;
        if (diagnostic)
        {
            ImGui::TextUnformatted("Effective Bloom: diagnostic bypass");
        }
        else if (!matches)
        {
            ImGui::TextWrapped("Bloom preparation: %s", reason == ViewSettingReason::None ?
                "Awaiting matching view output" : ViewStatus(reason));
        }
        if (last)
        {
            const auto &bloom = last->bloom;
            const auto *label = matches ? "Effective Bloom" : "Previous accepted Bloom";
            const auto ticket = static_cast<unsigned long long>(last->submission);
            if (bloom.Applied())
            {
                ImGui::Text("%s: %s, %u levels (ticket %llu)", label,
                    qualities[std::size_t(bloom.quality)], static_cast<unsigned>(bloom.levels), ticket);
            }
            else
            {
                ImGui::TextWrapped("%s: %s (ticket %llu)", label, reasons[std::size_t(bloom.state)], ticket);
                if (const auto *failures = view.EffectFailures(*scene); failures && failures->bloom)
                {
                    const auto detail = failures->bloom->View();
                    ImGui::TextWrapped("%.*s", static_cast<int>(detail.size()), detail.data());
                }
            }
        }
        else if (!diagnostic)
        {
            ImGui::TextUnformatted("Effective Bloom: unconfirmed");
        }
    }

    /// @brief 从当前合法请求起草整组调色. Enter 解析失败时只返回字段诊断, 合法数值再由 View 校验值域.
    static void DrawColorGrading(const Renderer::View &view, const Scene::Scene *scene, bool allowEdits,
                                 WorkspaceFrame &frame)
    {
        const auto &previous = view.DocumentRequests().colorGrading;
        auto grade = previous;
        const auto sceneId = scene ? scene->Id() : Scene::SceneId{};
        ImGui::PushID(static_cast<int>(sceneId.generation));
        ImGui::PushID(static_cast<int>(sceneId.generation >> 32));
        ImGui::BeginDisabled(!allowEdits || !scene);
        std::optional<Core::BoundedText> error;
        const auto edit = [&](const char *label, double &value)
        {
            if (const auto confirmed = ConfirmNumber<double>(label, value, error))
            {
                value = *confirmed;
            }
        };
        edit("Color temperature", grade.temperature);
        edit("Color tint", grade.tint);
        edit("Color contrast", grade.contrast);
        edit("Color saturation", grade.saturation);
        if (ImGui::Button("Reset color grading"))
        {
            grade = {};
        }
        ImGui::EndDisabled();
        ImGui::PopID();
        ImGui::PopID();
        if (error)
        {
            frame.physicalInputError = std::move(error);
        }
        else if (scene && grade != previous)
        {
            frame.colorGrading = ColorGradingIntent{sceneId, view.Id(), grade};
        }
    }

    /// @brief 将连续缩放交给会话合并为一次手势, 离散修改直接生成编辑意图.
    /// 滑块展示请求值, 下方尺寸取自最近接受的画布, 两者可能处在不同的布局代.
    static void DrawViewSettings(const Renderer::ViewSettings &view, bool allowEdits, WorkspaceFrame &frame)
    {
        // 查询活动项和提交滑块必须使用同一隐藏标签, 否则释放帧无法归还给原手势.
        const auto scaleLabel = PanelUi::Field("Render scale");
        auto scale = view.requestedScale;
        const auto &context = *ImGui::GetCurrentContext();
        const auto slider = ImGui::GetID(scaleLabel.c_str());
        const bool sampleRelease = allowEdits && context.ActiveId == slider &&
                                   context.ActiveIdSource == ImGuiInputSource_Mouse &&
                                   ImGui::IsMouseReleased(ImGuiMouseButton_Left) && ImGui::IsMousePosValid();
        auto &mouseDown = ImGui::GetIO().MouseDown[ImGuiMouseButton_Left];
        if (sampleRelease)
        {
            // 固定版 SliderBehavior 在释放时先清除活动项. 暂时保持本滑块的按下状态,
            // 让它用原有抓取偏移和舍入计算末段位置. 真实的释放边沿仍供手势判断.
            mouseDown = true;
        }
        ImGui::BeginDisabled(!allowEdits);
        const bool changed = ImGui::SliderFloat(scaleLabel.c_str(), &scale, Renderer::MinRenderScale,
                                                Renderer::MaxRenderScale, "%.2fx", ImGuiSliderFlags_NoInput);
        ImGui::EndDisabled();
        if (sampleRelease)
        {
            // 先恢复真实按钮状态并结束活动项, 再读取项状态以提交本次末段采样.
            mouseDown = false;
            if (context.ActiveId == slider)
            {
                ImGui::ClearActiveID();
            }
        }
        if (allowEdits)
        {
            // 释放和导航确认作为正常结束信号, Escape 通过手势的取消标志处理.
            const bool began = ImGui::IsItemActivated();
            const bool active = ImGui::IsItemActive();
            const bool deactivated = ImGui::IsItemDeactivated();
            const bool finished = deactivated && (ImGui::IsMouseReleased(ImGuiMouseButton_Left) ||
                ImGui::IsKeyPressed(ImGuiKey_Enter, false) || ImGui::IsKeyPressed(ImGuiKey_Space, false) ||
                ImGui::IsKeyPressed(ImGuiKey_GamepadFaceDown, false));
            const auto preview = changed ? std::optional<FieldValue>(scale) : std::nullopt;
            if (finished && slider == context.ActiveIdPreviousFrame)
            {
                frame.gestures.completed = FieldGesture{view.view, preview, false, true};
            }
            else if (active || began)
            {
                frame.gestures.current = {view.view, preview, began, false};
            }
            else if (changed && !deactivated)
            {
                frame.edits.emplace_back(SetViewScale{view.view, scale});
            }
        }
        PanelUi::Report report("Scale", 3);
        ImGui::Text("Requested %.2fx", view.requestedScale);
        if (view.effective)
        {
            // 显示最后已接受的整张画布尺寸, 不是当前请求或留边后的相机采样尺寸.
            const auto extent = view.effective->layout.outputExtent;
            ImGui::Text("Effective %.2fx (%u x %u)", view.effective->scale,
                        extent.width, extent.height);
        }
        else
        {
            ImGui::TextUnformatted("Effective - awaiting confirmation");
        }
        ImGui::TextUnformatted(ViewStatus(view.reason));
    }

    // 后端由创建会话的宿主确定. 无链期间 fifo 为假, 此时也不能提供 GL 同步动作.
    // GL 勾选跟踪用户请求. 原生确认失败时, 上次读回值和本次拒因仍可同时存在.
    void Workspace::DrawWindowMenu(const WorkspaceState &state, WorkspaceFrame &frame)
    {
        const auto *window = state.window;
        const bool allowActions = state.allowActions;
        if (!window || !ImGui::BeginMenu("Window"))
        {
            m_TitleEditing = false;
            return;
        }
        if (state.backend == Platform::GraphicsBackend::Vulkan)
        {
            ImGui::TextDisabled("VSync: FIFO only (read-only)");
            ImGui::TextUnformatted(window->fifo ? "Vulkan presentation: FIFO" : "Presentation not confirmed");
        }
        else
        {
            const bool requested = window->requestedSwapInterval != 0;
            if (ImGui::MenuItem("VSync", nullptr, requested, allowActions))
            {
                frame.vsync = Platform::SetWindowVSync{window->window, !requested};
            }
            ImGui::Text("Requested interval %d", window->requestedSwapInterval);
            if (window->effectiveSwapInterval)
            {
                ImGui::Text("Effective interval %d%s", *window->effectiveSwapInterval,
                    window->swapIntervalFailure ? " (last confirmed)" : "");
            }
            else
            {
                ImGui::TextDisabled("Effective interval not confirmed");
            }
        }

        // 草稿只在输入项持有键盘期间保留. Enter 提交, 失焦或关闭菜单丢弃草稿.
        if (!m_TitleEditing || !allowActions)
        {
            m_TitleDraft.fill('\0');
            if (window->requestedTitle.size() < m_TitleDraft.size())
            {
                std::ranges::copy(window->requestedTitle, m_TitleDraft.begin());
            }
        }
        ImGui::SetNextItemWidth(std::min(17.f * ImGui::GetFontSize(), ImGui::GetMainViewport()->Size.x * 0.65f));
        if (ImGui::InputText("Title", m_TitleDraft.data(), m_TitleDraft.size(), ImGuiInputTextFlags_EnterReturnsTrue) &&
            allowActions)
        {
            frame.title = Platform::SetWindowTitle{window->window, m_TitleDraft.data()};
        }
        m_TitleEditing = allowActions && ImGui::IsItemActive();
        // 标题与拒因只在独立区域换行, 回执不改变菜单和输入框的尺寸.
        const float em = ImGui::GetFontSize();
        const auto size = ImGui::GetMainViewport()->Size;
        const ImVec2 area{std::min(24.f * em, size.x * 0.8f), std::min(6.f * em, size.y * 0.35f)};
        if (ImGui::BeginChild("Window results", area, 0, ImGuiWindowFlags_AlwaysVerticalScrollbar))
        {
            ImGui::PushTextWrapPos(0.f);
            if (m_TitleEditing)
            {
                const std::string_view draft(m_TitleDraft.data());
                const auto display = PanelUi::Display(draft);
                if (display != draft)
                {
                    ImGui::TextUnformatted("Draft title");
                    ImGui::TextUnformatted(display.c_str());
                }
            }
            ImGui::Text("Requested title %s", PanelUi::Display(window->requestedTitle).c_str());
            if (window->effectiveTitle)
            {
                ImGui::Text("Effective title %s", PanelUi::Display(*window->effectiveTitle).c_str());
            }
            else
            {
                ImGui::TextUnformatted("Effective title unavailable");
            }
            if (window->swapIntervalFailure)
            {
                PanelUi::Issue(window->swapIntervalFailure->View());
            }
            if (window->titleFailure)
            {
                PanelUi::Issue(window->titleFailure->View());
            }
            ImGui::PopTextWrapPos();
        }
        ImGui::EndChild();
        ImGui::EndMenu();
    }

    // 主视口使用会话快照. 其余面板的展示开关由 Workspace 持有.
    bool Workspace::Visible(ActionId action, EditState edits) const noexcept
    {
        return action == ActionId::ToggleViewport ? edits.viewportVisible : m_Visible[static_cast<std::size_t>(action)];
    }

    // 菜单与面板关闭共享此入口. 主视口操作交由帧边界的历史应用处理.
    void Workspace::SetVisible(ActionId action, bool visible, WorkspaceFrame &frame)
    {
        if (visible)
        {
            Reveal(action);
        }
        else if (m_Reveal == action)
        {
            // 较早的打开可能还在等待退出专注. 只撤销同一面板的选页请求, 保留其它面板的请求.
            m_Reveal.reset();
        }
        if (action == ActionId::ToggleViewport)
        {
            frame.edits.emplace_back(SetViewportVisibility{visible});
        }
        else
        {
            m_Visible[static_cast<std::size_t>(action)] = visible;
        }
    }

    // 文件, 历史, 层级删除和视口动作共用当前快照. 能切换工具并不授予手柄捕获资格.
    const char *Workspace::DisabledReason(ActionId action, const WorkspaceState &state) noexcept
    {
        if (!state.allowActions)
        {
            return "Workspace input is unavailable";
        }
        // 面板入口只改变工作区. 显隐历史仍由会话在当前事务边界判断.
        if (action <= ActionId::ToggleViewport)
        {
            return nullptr;
        }
        if (state.navigating || state.gizmoActive)
        {
            return "Finish navigation or the active handle first";
        }
        switch (action)
        {
        case ActionId::Undo:
            return state.edits.canUndo ? nullptr : "No undo available for the current transaction";
        case ActionId::Redo:
            return state.edits.canRedo ? nullptr : "No redo available for the current transaction";
        case ActionId::FocusViewport:
            return state.edits.viewportVisible ? nullptr : "Reopen Viewport first";
        case ActionId::ResetLayout:
            return nullptr;
        case ActionId::Move:
        case ActionId::Rotate:
        case ActionId::Scale:
        case ActionId::WorldAxes:
        case ActionId::LocalAxes:
        case ActionId::FrameSelection:
            if (!state.edits.viewportVisible)
            {
                return "Reopen Viewport first";
            }
            [[fallthrough]];
        case ActionId::DeleteSelection:
            if (state.frozen)
            {
                return "The document is frozen while opening a scene";
            }
            return state.scene && state.view && state.selection && state.scene->Get(*state.selection) ?
                nullptr : "Select an entity in the active scene";
        case ActionId::ImportModel:
            if (state.model.Pending())
            {
                return "A model import is already in progress";
            }
            return state.document && !state.frozen && state.assets ?
                nullptr : "Import needs an editable scene and assets";
        default:
            if (!state.document)
            {
                return "No document service available";
            }
            return state.document->operation == 0 ? nullptr : "A scene file operation is in progress";
        }
    }

    // 从统一身份生成布局, 历史或文件意图. 菜单和快捷键对相同快照遵循同一入口.
    void Workspace::Activate(ActionId action, const WorkspaceState &state, WorkspaceFrame &frame)
    {
        if (DisabledReason(action, state))
        {
            return;
        }
        using enum ActionId;
        switch (action)
        {
        case ToggleHierarchy:
        case ToggleInspector:
        case ToggleViewSettings:
        case ToggleStatistics:
        case ToggleAssets:
        case ToggleLog:
        case ToggleRenderGraph:
        case ToggleResources:
        case ToggleViewport:
            SetVisible(action, !Visible(action, state.edits) ||
                (action != ToggleViewport && Suppressed(action, m_FocusRequested)), frame);
            break;
        case FocusViewport:
            // 布局在下一轮统一更新. 每个合格 Press 都从前一动作留下的目标状态开始切换.
            m_FocusRequested = !m_FocusRequested;
            break;
        case ResetLayout:
            // 重建停靠不清空编辑历史. 只有主视口原本关闭时才额外提交一次显隐编辑.
            m_FocusRequested = false;
            m_ResetLayout = true;
            if (!state.edits.viewportVisible)
            {
                SetVisible(ToggleViewport, true, frame);
            }
            break;
        case NewScene: m_Documents.Request(SceneFileAction::New, *state.document, frame); break;
        case OpenScene: m_Documents.Request(SceneFileAction::Open, *state.document, frame); break;
        case SaveScene: m_Documents.Request(SceneFileAction::Save, *state.document, frame); break;
        case SaveSceneAs: m_Documents.Request(SceneFileAction::SaveAs, *state.document, frame); break;
        case CloseScene: m_Documents.Request(SceneFileAction::Close, *state.document, frame); break;
        case ImportModel: m_Documents.RequestImport(state.document->version.scene); break;
        case DeleteSelection: frame.edits.emplace_back(Scene::EraseSubtree{*state.selection}); break;
        case Move:
        case Rotate:
        case Scale:
        {
            const auto field = action == Move ? TransformField::Translation :
                action == Rotate ? TransformField::Rotation : TransformField::Scale;
            frame.gizmo = ToolIntent{*state.selection, {field, state.gizmo.local}};
            break;
        }
        case WorldAxes:
        case LocalAxes:
            frame.gizmo = ToolIntent{*state.selection, {state.gizmo.operation, action == LocalAxes}};
            break;
        case FrameSelection:
            frame.framing = FramingIntent{state.scene->Id(), state.view->Id(), state.selection};
            break;
        case Undo: frame.edits.emplace_back(HistoryAction::Undo); break;
        case Redo: frame.edits.emplace_back(HistoryAction::Redo); break;
        }
    }

    // 三种来源保留独立资格. 进度和按身份取消由菜单和常驻详情共用.
    void Workspace::DrawScreenshots(const WorkspaceState &state, WorkspaceFrame &frame)
    {
        if (!state.screenshots || !ImGui::BeginMenu("Capture Screenshot"))
        {
            return;
        }
        const auto &snapshot = *state.screenshots;
        const float limit = std::min(38.f * ImGui::GetFontSize(), ImGui::GetMainViewport()->Size.x * 0.8f);
        const float height = std::min(16.f * ImGui::GetFontSize(), ImGui::GetMainViewport()->Size.y * 0.6f);
        ImGui::PushTextWrapPos(0.f);
        const bool hasView = state.scene && state.view && state.edits.viewportVisible &&
                             Renderer::IsLitPreview(state.view->Preview());
        // 已显示的诊断只用于提示. 本次图可能因灯或场景变化恢复普通受光, 最终资格由实际生产者给出.
        const auto *shown = hasView ? state.view->CurrentScenePreview(*state.scene) : nullptr;
        // 菜单读取本轮布局前的状态快照. 点击只产生来源意图, Runtime 在编辑生效后分配请求身份.
        const bool canCapture = state.allowActions && !snapshot.full;
        const auto scene = state.scene ? state.scene->Id() : Scene::SceneId{};
        PushTarget(scene.index, scene.generation);
        if (ImGui::MenuItem("SceneHDR (.exr)", nullptr, false, canCapture && hasView))
        {
            frame.screenshots.capture = ScreenshotSource::SceneHdr;
        }
        if (ImGui::MenuItem("ViewOutput (.png)", nullptr, false, canCapture && hasView))
        {
            frame.screenshots.capture = ScreenshotSource::ViewOutput;
        }
        ImGui::PopID();
        if (ImGui::MenuItem("FrameOutput with UI (.png)", nullptr, false, canCapture && state.window))
        {
            frame.screenshots.capture = ScreenshotSource::FrameOutput;
        }
        // 操作始终留在固定位置. 队列与记录独立滚动, 拒因不会挤走仍可取消的槽.
        if (ImGui::BeginChild("Capture history", {limit, height}, 0, ImGuiWindowFlags_AlwaysVerticalScrollbar))
        {
            ImGui::PushTextWrapPos(0.f);
            DrawCaptureFeedback(state, frame);
            ImGui::PopTextWrapPos();
        }
        ImGui::EndChild();
        if (!hasView)
        {
            ImGui::TextDisabled("SceneHDR and ViewOutput require a visible lighting viewport.");
        }
        else if (shown && (shown->directionalCascades || shown->localShadow))
        {
            ImGui::TextDisabled("The viewport is showing a shadow diagnostic.");
        }
        else if (state.view->HasAcceptedTestPattern() && state.view->Settings().reason == Renderer::ViewSettingReason::None)
        {
            ImGui::TextDisabled("The viewport is showing a test pattern.");
        }
        else if (snapshot.full)
        {
            ImGui::TextDisabled("Screenshot queue is full.");
        }
        else
        {
            ImGui::TextDisabled("Three capture slots");
        }
        ImGui::PopTextWrapPos();
        ImGui::EndMenu();
    }

    // 使用固定 ImGui 的菜单图标列, 不改变正文 ID, 快捷键和勾选列.
    // 空格参与列宽量测. 首次展开或跨屏后, 上轮列宽尚未容纳当前字号时略过装饰.
    static bool IconMenuItem(EditorIcons *icons, Icon icon, const char *label, const char *shortcut,
                             bool selected, bool enabled)
    {
        const auto origin = ImGui::GetCursorScreenPos();
        const auto &columns = ImGui::GetCurrentWindow()->DC.MenuColumns;
        const bool pressed = ImGui::MenuItemEx(label, "   ", shortcut, selected, enabled);
        const float edge = ImGui::GetFontSize();
        if (icons && ImGui::IsItemVisible() && float(columns.OffsetLabel - columns.OffsetIcon) >= edge)
        {
            ImGui::BeginDisabled(!enabled);
            icons->Draw(icon, {origin.x + columns.OffsetIcon, origin.y}, edge);
            ImGui::EndDisabled();
        }
        return pressed;
    }

    // 使用动作表生成菜单, 由状态快照统一控制可用性.
    void Workspace::DrawActions(const WorkspaceState &state, WorkspaceFrame &frame)
    {
        const auto menu = [&](const char *name, std::span<const CommandItem> items, bool file = false)
        {
            if (ImGui::BeginMenu(name))
            {
                // 文档被替换或选择换代时, 旧控件上的释放不能提交给菜单里的新目标.
                const auto scene = state.scene ? state.scene->Id() : Scene::SceneId{};
                PushTarget(scene.index, scene.generation);
                for (const auto &item : items)
                {
                    const auto *reason = DisabledReason(item.action, state);
                    const bool enabled = !reason;
                    const bool decorated = item.action == ActionId::OpenScene || item.action == ActionId::SaveSceneAs;
                    const auto selected = item.action == ActionId::DeleteSelection && state.selection ?
                        *state.selection : Scene::EntityHandle{};
                    PushTarget(selected.index, selected.generation);
                    const bool activated = decorated ?
                        IconMenuItem(state.icons, item.action == ActionId::OpenScene ? Icon::Scene : Icon::File,
                                     item.label, item.shortcut, false, enabled) :
                        ImGui::MenuItem(item.label, item.shortcut, false, enabled);
                    if (reason)
                    {
                        PanelUi::Tooltip(reason);
                    }
                    ImGui::PopID();
                    if (activated)
                    {
                        Activate(item.action, state, frame);
                    }
                }
                ImGui::PopID();
                if (file)
                {
                    DrawScreenshots(state, frame);
                }
                ImGui::EndMenu();
            }
        };
        menu("File", FileItems, true);
        menu("Edit", EditItems);
        if (ImGui::BeginMenu("View"))
        {
            for (const auto &panel : Panels)
            {
                const bool visible = Visible(panel.action, state.edits) &&
                                     (panel.action == ActionId::ToggleViewport || !Suppressed(panel.action, m_Focused));
                const auto *shortcut = panel.action == InspectorCommand.action ? InspectorCommand.shortcut : nullptr;
                if (IconMenuItem(state.icons, Icon::Panel, panel.menu, shortcut, visible,
                                 !DisabledReason(panel.action, state)))
                {
                    Activate(panel.action, state, frame);
                }
            }
            if (ImGui::MenuItem("Surface Preview", nullptr, m_SurfaceVisible && !BottomFolded() && !m_Focused,
                                state.allowActions && state.surfacePreviewToken.IsValid()))
            {
                // 预览拥有独立的显隐开关. 底区收起或正在专注时, 点击菜单表示返回普通布局并展示预览.
                m_SurfaceVisible = !m_SurfaceVisible || BottomFolded() || m_Focused;
                m_BottomClosed = m_FoldBottom = false;
                m_FocusRequested = false;
            }
            ImGui::Separator();
            const auto *focusReason = DisabledReason(FocusCommand.action, state);
            if (IconMenuItem(state.icons, Icon::Shortcut, FocusCommand.label, FocusCommand.shortcut,
                             m_Focused, !focusReason))
            {
                Activate(FocusCommand.action, state, frame);
            }
            if (focusReason)
            {
                PanelUi::Tooltip(focusReason);
            }
            const auto *resetReason = DisabledReason(ActionId::ResetLayout, state);
            if (ImGui::MenuItem("Reset Layout", nullptr, false, !resetReason))
            {
                Activate(ActionId::ResetLayout, state, frame);
            }
            if (resetReason)
            {
                PanelUi::Tooltip(resetReason);
            }
            ImGui::EndMenu();
        }
    }

    /// @brief 按通道及子资源展示匹配的历史回执, 为当前预览预留画布.
    /// 本轮能否采样和如何适配画布由 UI 准备决定. 只有实际接受后才会更新历史回执.
    void Workspace::DrawSurfacePreview(const WorkspaceState &state, WorkspaceFrame &frame)
    {
        if (!m_SurfaceVisible || BottomFolded() || m_Focused || !state.surfacePreviewToken.IsValid())
        {
            return;
        }
        ImGui::SetNextWindowSize({360.f, 320.f}, ImGuiCond_FirstUseEver);
        if (ImGui::Begin(SurfaceWindow, &m_SurfaceVisible,
                         ImGuiWindowFlags_NoFocusOnAppearing) && m_SurfaceVisible)
        {
            using enum Renderer::SurfacePreviewMode;
            static constexpr const char *Channels[]{"Reverse-Z depth", "Base color", "Material AO (G0)",
                "World normal", "Perceptual roughness", "Metallic", "Pre-exposed emission", "Surface route",
                "Reverse-Z hierarchy", "Screen AO", "TAA Validity", "Environment Face", "Directional Shadow Layer"};
            ImGui::BeginDisabled(!state.allowActions);
            Choice("Channel", m_SurfaceChannel, Channels);
            const auto mode = static_cast<Renderer::SurfacePreviewMode>(m_SurfaceChannel);
            std::uint32_t subresource = 0;
            if (mode == DepthHierarchy)
            {
                ImGui::InputInt(PanelUi::Field("Mip").c_str(), &m_SurfaceMip);
                m_SurfaceMip = std::max(0, m_SurfaceMip);
            }
            else if (mode == EnvironmentFace)
            {
                constexpr const char *faces[]{"+X", "-X", "+Y", "-Y", "+Z", "-Z"};
                Choice("Cube face", m_EnvironmentFace, faces);
                subresource = static_cast<std::uint32_t>(m_EnvironmentFace);
            }
            else if (mode == DirectionalShadowLayer)
            {
                ImGui::InputInt(PanelUi::Field("Cascade").c_str(), &m_ShadowCascade);
                m_ShadowCascade = std::max(0, m_ShadowCascade);
                subresource = static_cast<std::uint32_t>(m_ShadowCascade);
            }
            ImGui::EndDisabled();
            const auto mip = static_cast<std::uint32_t>(m_SurfaceMip);
            if (mode == Depth)
            {
                ImGui::TextUnformatted("Device depth, near = 1");
            }
            else if (mode == Route)
            {
                ImGui::TextWrapped("Core (cyan)  Unlit (orange)  ForwardExtension (violet)  Background (dark)");
            }
            else if (mode == Emission)
            {
                ImGui::TextUnformatted("Each channel uses x / (1 + x)");
            }
            else if (mode == DepthHierarchy)
            {
                ImGui::TextUnformatted("Near = 1, empty = gray");
            }
            else if (mode == ScreenAo)
            {
                ImGui::TextUnformatted("Indirect visibility, 1 = unoccluded");
            }
            else if (mode == TaaValidity)
            {
                ImGui::TextUnformatted("R8_UINT / R coverage, G reactive, B reliable");
            }
            else if (mode == EnvironmentFace)
            {
                ImGui::TextUnformatted("Linear environment cube / mip 0 / x / (1 + x)");
            }
            else if (mode == DirectionalShadowLayer)
            {
                ImGui::TextUnformatted("D32 array / device depth, clear and far = 1");
            }
            // 旧票据只能说明同一选项上次显示了什么. 当前画布直接使用本轮绑定或本轮的占位原因.
            if (m_SurfaceStatus && m_SurfaceStatus->mode == mode &&
                (mode != DepthHierarchy || m_SurfaceStatus->mip == mip) &&
                (!m_SurfaceStatus->typed || m_SurfaceStatus->typed->selection == subresource))
            {
                ImGui::TextWrapped("Previous accepted preview: %s / View frame %llu / ticket %llu",
                    OpaquePathNames[std::size_t(m_SurfaceStatus->path)],
                    static_cast<unsigned long long>(m_SurfaceStatus->viewGeneration),
                    static_cast<unsigned long long>(m_SurfaceStatus->submission));
                if (const auto &typed = m_SurfaceStatus->typed)
                {
                    ImGui::TextWrapped("Scene #%llu / View #%llu / mip %u, layer %u / source rev %llu",
                        m_SurfaceStatus->scene.generation, m_SurfaceStatus->view.generation, typed->range.firstMip,
                        typed->range.firstLayer, typed->revision);
                    if (typed->light.generation)
                    {
                        ImGui::Text("Light %u:%llu / allocation %llu", typed->light.index, typed->light.generation,
                                    typed->allocationGeneration);
                    }
                }
            }

            const auto size = ImGui::GetContentRegionAvail();
            if (size.x > 0.f && size.y > 0.f)
            {
                frame.surfacePreviewImage = ViewportImage::Reserve(EncodeUiTexture(state.surfacePreviewToken), size);
                frame.surfacePreview = Renderer::SurfacePreviewRequest{mode, mip, subresource};
            }
        }
        ImGui::End();
    }

    // 展开与预览使用同一组图文. 选择仍由组合框独占, 只在当前值确实变化时发布设置.
    static bool ChooseOperation(EditorIcons *icons, int &operation)
    {
        static constexpr Icon Images[]{Icon::Translate, Icon::Rotation, Icon::Scale};
        const float edge = ImGui::GetFontSize();
        const auto &style = ImGui::GetStyle();
        const float gap = edge + style.ItemInnerSpacing.x;
        // 按布局时的可用位留槽. 后续上传即使延后, 也只略过图形命令, 文字和选择范围保持原位.
        const auto label = [&](int i, ImVec2 pos, bool decorated)
        {
            if (decorated && icons)
            {
                icons->Draw(Images[i], pos, edge);
                pos.x += gap;
            }
            ImGui::GetWindowDrawList()->AddText(pos, ImGui::GetColorU32(ImGuiCol_Text), ToolItems[i].label);
        };
        // 弹层进入时的选中项决定默认焦点. 新选择只更新预览和本轮意图.
        const int previous = operation;
        // 可选行使用隐藏 ID, 手绘文字不参与弹层的自动宽度. 弹层独立容纳最长项,
        // 不扩大窄浮窗中的组合框. 极窄时先让出图槽, 再以悬停提示补足正文.
        const float popupWidth = ImGui::CalcTextSize("Rotate   E").x + gap + 2.f * style.WindowPadding.x;
        ImGui::SetNextWindowSizeConstraints({popupWidth, 0.f}, {FLT_MAX, FLT_MAX});
        if (ImGui::BeginCombo("##GizmoOperation", nullptr))
        {
            for (int i = 0; i < 3; ++i)
            {
                const auto pos = ImGui::GetCursorScreenPos();
                ImGui::PushID(i);
                if (ImGui::Selectable("##tool", i == operation))
                {
                    operation = i;
                }
                if (ImGui::IsItemVisible())
                {
                    const float width = ImGui::CalcTextSize(ToolItems[i].label).x;
                    const float space = ImGui::GetContentRegionAvail().x;
                    label(i, pos, icons && icons->Available(Images[i]) && space >= width + gap);
                    const float keyWidth = ImGui::CalcTextSize(ToolItems[i].shortcut).x;
                    if (space >= width + gap + keyWidth)
                    {
                        ImGui::GetWindowDrawList()->AddText({pos.x + space - keyWidth, pos.y},
                            ImGui::GetColorU32(ImGuiCol_TextDisabled), ToolItems[i].shortcut);
                    }
                    else
                    {
                        PanelUi::Tooltip(ToolItems[i].label);
                    }
                }
                if (i == previous)
                {
                    ImGui::SetItemDefaultFocus();
                }
                ImGui::PopID();
            }
            ImGui::EndCombo();
        }
        const float space = ImGui::GetItemRectSize().x - ImGui::GetFrameHeight() -
                            2.f * ImGui::GetStyle().FramePadding.x;
        const auto width = ImGui::CalcTextSize(ToolItems[operation].label).x;
        if (space < width)
        {
            PanelUi::Tooltip(ToolItems[operation].label);
        }
        if (ImGui::BeginComboPreview())
        {
            const bool decorated = icons && icons->Available(Images[operation]) && space >= width + gap;
            label(operation, ImGui::GetCursorScreenPos(), decorated);
            // 告知组合框实际内容宽度, 以便窄预览保留裁剪并避开右侧箭头.
            ImGui::Dummy({width + (decorated ? gap : 0.f), edge});
            ImGui::EndComboPreview();
        }
        return operation != previous;
    }

    // 工具设置只产生会话意图. 画面是否实际交付这套手柄, 要等合成和窗口交换后才能确认.
    void Workspace::DrawTransformTools(const WorkspaceState &state, WorkspaceFrame &frame,
                                       float operationWidth, float toolWidth)
    {
        auto tool = state.gizmo;
        int operation = static_cast<int>(tool.operation);
        int space = tool.local ? 1 : 0;
        // 操作类型和轴空间随同一目标换代. 两个控件都离开作用域后, 再布置独立的视口画布.
        const auto selected = state.selection.value_or(Scene::EntityHandle{});
        PushTarget(selected.scene.index, selected.scene.generation);
        PushTarget(selected.index, selected.generation);
        const auto *reason = DisabledReason(ToolItems[operation].action, state);
        ImGui::BeginDisabled(reason != nullptr);
        const float available = ImGui::GetContentRegionAvail().x;
        ImGui::SetNextItemWidth(std::min(available, operationWidth));
        const bool operationChanged = ChooseOperation(state.icons, operation);
        if (reason)
        {
            PanelUi::Tooltip(reason);
        }
        if (available >= operationWidth + toolWidth + ImGui::GetStyle().ItemSpacing.x)
        {
            ImGui::SameLine();
        }
        ImGui::SetNextItemWidth(std::min(available, toolWidth));
        const bool spaceChanged = ImGui::Combo("##GizmoSpace", &space, "World\0Local\0");
        ImGui::EndDisabled();
        if (reason)
        {
            PanelUi::Tooltip(reason);
        }
        ImGui::PopID();
        ImGui::PopID();
        if (operationChanged)
        {
            Activate(ToolItems[operation].action, state, frame);
        }
        else if (spaceChanged)
        {
            Activate(space ? ActionId::LocalAxes : ActionId::WorldAxes, state, frame);
        }
    }

    // 两处预览只修改基础模式. 阴影覆盖由独立选择或明确的返回动作解除.
    static int DrawPreviewChoice(const WorkspaceState &state, bool allowEdits, WorkspaceFrame &frame, float width = 0)
    {
        const auto scene = state.scene ? state.scene->Id() : Scene::SceneId{};
        PushTarget(scene.index, scene.generation);
        int preview = static_cast<int>(state.view->Settings().preview);
        ImGui::BeginDisabled(!allowEdits || state.gizmoActive);
        if (width > 0)
        {
            ImGui::SetNextItemWidth(width);
        }
        const bool changed = width > 0 ? ImGui::Combo("##Preview", &preview, PreviewNames, IM_ARRAYSIZE(PreviewNames)) :
                                         Choice("Preview", preview, PreviewNames);
        ImGui::EndDisabled();
        if (changed)
        {
            frame.preview = static_cast<Renderer::PreviewMode>(preview);
        }
        ImGui::PopID();
        return preview;
    }

    // 按钮放在变化的名称和拒因之前. 目标或相机来源变化时, 原按下不能归给替代对象.
    void Workspace::DrawFraming(const WorkspaceState &state, bool enabled, WorkspaceFrame &frame)
    {
        const auto &camera = state.view->DocumentRequests().cameraEntityId;
        ImGui::TextUnformatted(camera ? "Framing switches to Navigation" : "Using Navigation");
        ImGui::PushID(camera ? camera->c_str() : "##Navigation");
        ImGui::BeginDisabled(!enabled || !state.scene);
        const auto target = state.selection.value_or(Scene::EntityHandle{});
        PushTarget(target.index, target.generation);
        const auto *reason = DisabledReason(FrameCommand.action, state);
        ImGui::BeginDisabled(reason != nullptr);
        if (ImGui::Button("Frame Selection  (F)", {-1.f, 0.f}))
        {
            Activate(FrameCommand.action, state, frame);
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndDisabled();
        ImGui::PopID();
        if (ImGui::Button("Frame All", {-1.f, 0.f}))
        {
            frame.framing = FramingIntent{state.scene->Id(), state.view->Id(), std::nullopt};
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndDisabled();
        ImGui::PopID();
        if (reason)
        {
            ImGui::TextWrapped("%s", reason);
        }
        if (state.editError)
        {
            PanelUi::Issue(state.editError->View());
        }
    }

    // 普通停靠与专注共用一排工具和固定两行摘要. 空间不足时把操作收入弹层, 不推动图像或活动手柄.
    void Workspace::DrawViewport(const WorkspaceState &state, const Viewport &viewport, bool allowEdits,
                                 WorkspaceFrame &frame)
    {
        if (!state.view)
        {
            frame.viewport = viewport.Draw();
            return;
        }
        const auto &style = ImGui::GetStyle();
        const float em = ImGui::GetFontSize();
        const float gap = style.ItemSpacing.x;
        const float available = ImGui::GetContentRegionAvail().x;
        const float right = ImGui::GetCursorScreenPos().x + available;
        const auto buttonWidth = [&](const char *text)
        {
            return ImGui::CalcTextSize(text).x + 2.f * style.FramePadding.x;
        };
        const float operationWidth = buttonWidth("Rotate") + em + style.ItemInnerSpacing.x + ImGui::GetFrameHeight();
        const float spaceWidth = buttonWidth("World") + ImGui::GetFrameHeight();
        const float previewWidth = std::max(buttonWidth("Material Channels"), buttonWidth("Physical Lighting")) +
            ImGui::GetFrameHeight();
        const float guideWidth = buttonWidth("Guide !");
        // 在快捷键生效前提示相机切换. 专注和窄栏也能从可见按钮辨认 F 的作用.
        const bool bound = state.view->DocumentRequests().cameraEntityId.has_value();
        const char *frameLabel = bound ? "Frame F->Nav" : "Frame";
        const float others = previewWidth + buttonWidth(frameLabel) + guideWidth + ImGui::GetFrameHeight() +
            style.ItemInnerSpacing.x + ImGui::CalcTextSize("Overlays").x + 3 * gap;
        const bool inlineTools = available >= others + operationWidth + spaceWidth + 2 * gap;
        const bool compact = !inlineTools && available < others + buttonWidth("Tools") + gap;
        const bool enabled = allowEdits && !state.gizmoActive;
        const auto scene = state.scene ? state.scene->Id() : Scene::SceneId{};
        PushTarget(scene.index, scene.generation);
        const auto popup = [&](const char *id, float width)
        {
            const auto area = ImGui::GetMainViewport()->WorkSize;
            ImGui::SetNextWindowSizeConstraints({std::min(width * em, area.x * 0.92f), 0.f},
                                                 {std::min(width * em, area.x * 0.92f), area.y * 0.9f});
            return ImGui::BeginPopup(id);
        };
        const auto overlays = [&]
        {
            bool show = state.showOverlays;
            ImGui::BeginDisabled(!enabled);
            if (ImGui::Checkbox("Overlays", &show))
            {
                frame.showOverlays = show;
            }
            ImGui::EndDisabled();
        };
        if (inlineTools)
        {
            DrawTransformTools(state, frame, operationWidth, spaceWidth);
        }
        else
        {
            if (ImGui::Button(compact ? (bound ? "View F->Nav" : "View") : "Tools"))
            {
                ImGui::OpenPopup("Viewport tools");
            }
            if (compact && bound)
            {
                PanelUi::Tooltip("F frames the selection and switches to Navigation.");
            }
            if (popup("Viewport tools", 22))
            {
                if (compact)
                {
                    DrawPreviewChoice(state, allowEdits, frame);
                    overlays();
                }
                DrawTransformTools(state, frame, operationWidth, spaceWidth);
                if (compact)
                {
                    ImGui::Separator();
                    DrawFraming(state, enabled, frame);
                    ImGui::PushTextWrapPos(0.f);
                    DrawSelectionName(state);
                    ImGui::PopTextWrapPos();
                }
                ImGui::EndPopup();
            }
        }
        if (!compact)
        {
            ImGui::SameLine();
            DrawPreviewChoice(state, allowEdits, frame, previewWidth);
            ImGui::SameLine();
            if (ImGui::Button(frameLabel))
            {
                ImGui::OpenPopup("Frame viewport");
            }
            PanelUi::Tooltip(bound ? "F frames the selection and switches to Navigation." : "F frames the selection.");
            if (popup("Frame viewport", 22))
            {
                DrawFraming(state, enabled, frame);
                ImGui::PushTextWrapPos(0.f);
                DrawSelectionName(state);
                ImGui::PopTextWrapPos();
                ImGui::EndPopup();
            }
            ImGui::SameLine();
            overlays();
        }
        ImGui::SameLine();
        // 告警只改变可见文字. 固定控件 ID 和预留宽度, 避免异步结果挪动按下中的入口.
        const bool issue = state.gizmoError || state.overlayReason || state.editError ||
                           state.display.shadowFallback || !state.pickError.empty();
        if (ImGui::Button(issue ? "Guide !###Guide" : "Guide###Guide", {guideWidth, 0}))
        {
            ImGui::OpenPopup("Preview guide");
        }
        if (popup("Preview guide", 32))
        {
            DrawViewportGuide(state);
            ImGui::EndPopup();
        }
        const float nameWidth = right - ImGui::GetItemRectMax().x - gap;
        if (state.scene && state.selection && nameWidth >= 3 * em)
        {
            if (const auto entity = state.scene->Get(*state.selection))
            {
                // 只用工具栏的空余宽度. 完整名称和同名对象的 ID 可在 Guide 中查看.
                ImGui::SameLine();
                const auto start = ImGui::GetCursorScreenPos();
                const auto &name = entity->record.properties.name;
                const auto display = PanelUi::Display(name.empty() ? "(Unnamed)" : name);
                ImGui::RenderTextEllipsis(ImGui::GetWindowDrawList(), {start.x, start.y + style.FramePadding.y},
                    {right, start.y + ImGui::GetFrameHeight()}, right, display.data(), display.data() + display.size(),
                    nullptr);
                ImGui::Dummy({nameWidth, ImGui::GetFrameHeight()});
                PanelUi::Tooltip(display);
            }
        }

        // 按钮与摘要占用独立的逻辑区域. 即使同批只有快速按下和释放, 场景命中也从下方画布开始.
        const float height = 2 * em + 8.f;
        const bool shortLabel = available < 32 * em;
        const char *label = shortLabel ? "Return" : "Return to\nPhysical Lighting";
        const float width = std::min(buttonWidth(label) + gap, std::max(1.f, available - gap - 1.f));
        const auto start = ImGui::GetCursorScreenPos();
        ImGui::Dummy({std::max(1.f, available - width - gap), height});
        const auto end = ImGui::GetItemRectMax();
        ImGui::SameLine();
        const bool physical = state.view->Settings().preview == Renderer::PreviewMode::PhysicalLighting &&
            std::holds_alternative<std::monostate>(state.view->RequestedShadowDiagnostic());
        ImGui::BeginDisabled(!enabled || physical);
        frame.returnToLighting = ImGui::Button(label, {width, height});
        ImGui::EndDisabled();
        PanelUi::Tooltip("Return to Physical Lighting and exit shadow diagnostics");
        ImGui::PopID();
        frame.viewport = viewport.Draw();
        frame.viewport.image.legend = {start.x, start.y, end.x, end.y};
    }

    // 文件状态与本轮诊断取自同一份只读快照.
    void Workspace::DrawMenus(const WorkspaceState &state, WorkspaceFrame &frame)
    {
        if (ImGui::BeginMainMenuBar())
        {
            DrawActions(state, frame);
            DrawWindowMenu(state, frame);
            // 顶栏只登记目标页. OpenPopup 和 BeginPopup 都留在底栏, 使两个入口使用同一 ID 栈.
            if (state.document && ImGui::MenuItem(state.document->modified ?
                "Scene status *###SceneStatus" : "Scene status  ###SceneStatus", nullptr, false, state.allowActions))
            {
                m_OpenDetails = Page::Scene;
            }
            if (ImGui::MenuItem("Frame status", nullptr, false, state.allowActions))
            {
                m_OpenDetails = Page::Frame;
            }
            ImGui::EndMainMenuBar();
        }

        // 路径与未保存确认也在当前 UI 帧参与归属判定, 不从快捷键回调直接启动后台任务.
        m_Documents.DrawDialog(state.document, state.allowActions, frame);
    }

    // 临时专注容器和普通窗口共用面板快照. 仅实际展开的内容发布本帧需求.
    void Workspace::DrawPanels(const WorkspaceState &state, const Viewport &viewport,
                               const Platform::WindowState &window, std::optional<ActionId> reveal,
                               WorkspaceFrame &frame)
    {
        const auto *acceptedPreview = state.view ? state.view->AcceptedScenePreview() : nullptr;
        const bool allowEdits = state.allowActions && !state.frozen && !state.navigating;
        const auto drawEditError = [&]()
        {
            PanelUi::Report report("Edits", 1);
            if (state.editError)
            {
                PanelUi::Issue(state.editError->View());
            }
        };
        if (m_Focused)
        {
            const auto *main = ImGui::GetMainViewport();
            ImGui::SetNextWindowPos(main->WorkPos);
            ImGui::SetNextWindowSize(main->WorkSize);
            if (ImGui::Begin("###Physara.Focus", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings))
            {
                DrawViewport(state, viewport, allowEdits, frame);
            }
            ImGui::End();
        }
        bool hierarchyDrawn = false;
        const char *inspectorWindow = nullptr;
        for (const auto &panel : Panels)
        {
            bool visible = Visible(panel.action, state.edits);
            if (!visible || Suppressed(panel.action, m_Focused))
            {
                continue;
            }
            if (reveal == panel.action)
            {
                ImGui::SetNextWindowFocus();
            }
            // 停靠组内未选中的标签仍需配对 Begin 和 End. 只让展开的页面登记缩略图和诊断需求.
            const bool fixedWidth = panel.action == ActionId::ToggleViewSettings ||
                                    panel.action == ActionId::ToggleInspector || panel.action == ActionId::ToggleAssets;
            const int flags = fixedWidth ? ImGuiWindowFlags_AlwaysVerticalScrollbar : ImGuiWindowFlags_None;
            if (ImGui::Begin(panel.window, &visible, flags) && visible)
            {
                switch (panel.action)
                {
                case ActionId::ToggleViewport:
                {
                    DrawViewport(state, viewport, allowEdits, frame);
                    break;
                }
                case ActionId::ToggleHierarchy:
                    hierarchyDrawn = true;
                    if (m_ScenePanels.DrawHierarchy(state, frame, DisabledReason(ActionId::DeleteSelection, state)))
                    {
                        Activate(ActionId::DeleteSelection, state, frame);
                    }
                    break;
                case ActionId::ToggleStatistics:
                    m_Diagnostics.Draw(DiagnosticPanel::Statistics, state, frame);
                    break;
                case ActionId::ToggleLog:
                    m_Diagnostics.Draw(DiagnosticPanel::Log, state, frame);
                    break;
                case ActionId::ToggleRenderGraph:
                    m_Diagnostics.Draw(DiagnosticPanel::Graph, state, frame);
                    break;
                case ActionId::ToggleResources:
                    m_Diagnostics.Draw(DiagnosticPanel::Resources, state, frame);
                    break;
                case ActionId::ToggleAssets:
                    m_Assets.Draw(state, frame);
                    break;
                case ActionId::ToggleInspector:
                    inspectorWindow = panel.window;
                    break;
                case ActionId::ToggleViewSettings:
                    // 详情正文沿当前页的内容边界折行. 组合框预览在自己的裁剪范围内单独排版.
                    ImGui::PushTextWrapPos(0.f);
                    if (state.view)
                    {
                        m_ScenePanels.DrawCamera(state.scene, *state.view, allowEdits, frame);
                        if (!state.view->DocumentRequests().cameraEntityId)
                        {
                            if (state.icons && ImGui::GetContentRegionAvail().x >= 8.f * ImGui::GetFontSize())
                            {
                                state.icons->Draw(Icon::Info, ImGui::GetCursorScreenPos(), ImGui::GetFontSize());
                                ImGui::Dummy({ImGui::GetFontSize(), ImGui::GetFontSize()});
                                ImGui::SameLine();
                            }
                            ImGui::TextWrapped("Right mouse + WASD/QE: Fly. Alt + left mouse: Orbit. Middle mouse: Pan.");
                        }
                        const auto settings = state.view->Settings();
                        // 选择框说明当前请求的着色方式. 本次实际合成的模式由视口按颜色代读取.
                        const int preview = DrawPreviewChoice(state, allowEdits, frame);
                        DrawOpaquePath(*state.view, state.scene ? state.scene->Id() : Scene::SceneId{},
                                       allowEdits, frame);
                        DrawDispersionQuality(*state.view, state.scene, allowEdits, frame);
                        DrawAmbientOcclusion(*state.view, state.scene, allowEdits, frame);
                        DrawReflections(*state.view, state.scene, allowEdits, frame);
                        int antiAliasing = static_cast<int>(settings.requestedAa);
                        ImGui::BeginDisabled(!allowEdits);
                        const bool aaChanged = Choice("Anti-aliasing", antiAliasing, AaNames);
                        ImGui::EndDisabled();
                        if (aaChanged)
                        {
                            frame.antiAliasing = static_cast<Renderer::AntiAliasing>(antiAliasing);
                        }
                        if (antiAliasing != static_cast<int>(Renderer::AntiAliasing::None) &&
                            preview != static_cast<int>(Renderer::PreviewMode::PhysicalLighting))
                        {
                            ImGui::TextUnformatted("Anti-aliasing applies in Physical Lighting.");
                        }
                        DrawColorGrading(*state.view, state.scene, allowEdits, frame);
                        // 此时视口可能尚未布局. 只预留文字位置, 合成时再按实际采样的颜色填写显示配置.
                        frame.displayStatus = ViewportImage::ReserveDisplayStatus();
                        {
                            PanelUi::Report report("Environment", 2);
                            const auto &rendered = state.view->LastRenderedScene();
                            const auto *lastScene = rendered && state.scene && rendered->scene == state.scene->Id() ?
                                &*rendered : nullptr;
                            if (lastScene && lastScene->directionalCascades)
                            {
                                ImGui::Text("Last directional CSM: %u cascades", lastScene->directionalCascades);
                            }
                            if (preview == static_cast<int>(Renderer::PreviewMode::DirectLighting))
                            {
                                ImGui::TextWrapped("Punctual lights and emission. The viewport uses a linear clamp display.");
                            }
                            if (preview == static_cast<int>(Renderer::PreviewMode::PhysicalLighting))
                            {
                                if (state.scene && state.scene->Environment())
                                {
                                    DrawEnvironmentSummary("Requested environment", *state.scene->Environment());
                                }
                                else
                                {
                                    ImGui::TextUnformatted("Requested environment - none");
                                }
                            }
                            if (lastScene && lastScene->environment)
                            {
                                DrawEnvironmentSummary("Last scene environment", *lastScene->environment);
                            }
                            else if (lastScene && !lastScene->directionalCascades && !lastScene->localShadow &&
                                     lastScene->mode == Renderer::PreviewMode::PhysicalLighting)
                            {
                                ImGui::TextUnformatted("Last scene environment - unused");
                            }
                        }
                        DrawViewSettings(settings, allowEdits, frame);
                        DrawHeightFog(*state.view, state.scene, allowEdits, frame);
                        DrawDepthOfField(*state.view, state.scene, allowEdits, frame);
                        DrawBloom(*state.view, state.scene, allowEdits, frame);
                        DrawViewShadows(state, acceptedPreview, allowEdits, frame);
                        DrawContactShadows(*state.view, state.scene, allowEdits, frame);
                        drawEditError();
                    }
                    ImGui::PopTextWrapPos();
                    break;
                default:
                    break;
                }
            }
            ImGui::End();
            if (!visible && state.allowActions)
            {
                SetVisible(panel.action, false, frame);
            }
        }
        if (!hierarchyDrawn)
        {
            m_ScenePanels.CancelHierarchyInput();
        }
        bool inspectorDrawn = false;
        if (inspectorWindow)
        {
            // 第一次 Begin 决定停靠顺序和开关状态. 在同一帧向该窗口追加控件, 让 Inspector 读到刚测得的视口.
            // 首次未展开或已关闭时不会进入这里, 下方仍按未绘制取消对象输入.
            inspectorDrawn = ImGui::Begin(inspectorWindow);
            if (inspectorDrawn)
            {
                ImGui::PushTextWrapPos(0.f);
                if (state.scene)
                {
                    const auto request = state.view ? viewport.Request(frame.viewport, window, state.view->Settings()) :
                                                      std::nullopt;
                    DrawPhysicalInspector(*state.scene, state.selection, state.physicalResource,
                                          allowEdits && state.view, frame, m_Object, state.view,
                                          state.statistics, request);
                }
                else
                {
                    m_Object.Cancel();
                    ImGui::TextUnformatted("No selection.");
                }
                if (state.view)
                {
                    {
                        PanelUi::Report report("SceneOutput", 2);
                        const auto &last = state.view->LastRenderedScene();
                        ImGui::TextWrapped("Scene output - %s", ViewStatus(state.view->Settings().reason));
                        if (last && last->environment)
                        {
                            const bool currentScene = state.scene && last->scene == state.scene->Id();
                            const auto *label = currentScene ? "Last scene environment" : "Previous scene environment";
                            DrawEnvironmentSummary(label, *last->environment);
                        }
                    }
                    ScenePanels::DrawExposure(state.scene, *state.view, allowEdits, frame);
                }
                drawEditError();
                ImGui::PopTextWrapPos();
            }
            ImGui::End();
        }
        if (!inspectorDrawn)
        {
            // 未提交的标签页也会失去输入资格. 本轮没有对象手势, 会话在封存后恢复尚未完成的预览.
            m_Object.Cancel();
        }
        DrawSurfacePreview(state, frame);
    }

    // 只派发有资格的 Press. 事件次序来自会话, 文件输入和控件不在这里重新消费.
    void Workspace::ApplyShortcut(const Platform::InputEvent &event, const InputClaims &claims,
                                  const WorkspaceState &state, WorkspaceFrame &frame)
    {
        if (ResolveInputOwner(claims, event) != InputOwner::Workspace)
        {
            return;
        }
        const auto &key = std::get<Platform::KeyEvent>(event);
        if (key.action != Platform::KeyAction::Press || key.key == Platform::Key::Unknown)
        {
            return;
        }
        // 使用本次按下自带的修饰键, 避免同批稍后的松开改变快捷键含义. 锁定键不参与命令匹配.
        const auto modifiers = static_cast<unsigned>(key.modifiers) & ShortcutModifiers;
        const auto dispatch = [&](std::span<const CommandItem> items)
        {
            const auto item = std::ranges::find_if(items, [&](const CommandItem &command)
            {
                return command.key == key.key && command.modifiers == modifiers;
            });
            if (item != items.end())
            {
                Activate(item->action, state, frame);
                return true;
            }
            return false;
        };
        if (!dispatch(ViewItems) && !dispatch(FileItems))
        {
            if (!dispatch(EditItems))
            {
                static_cast<void>(dispatch(ToolItems));
            }
        }
    }
}
