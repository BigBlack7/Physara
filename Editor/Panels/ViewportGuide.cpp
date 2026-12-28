#include "Workspace.hpp"

/// @file
/// @brief 将窗口回执, 主图实际模式和主相机的参绘范围解释给作者.
/// 在下一次布局读取交接快照, 不把刚选择的基础模式套在保留色上.

#include <imgui.h>

#include "PanelUi.hpp"

namespace Physara::Editor::Detail
{
    void Workspace::DrawSelectionName(const WorkspaceState &state)
    {
        const auto entity = state.selection && state.scene ? state.scene->Get(*state.selection) : std::nullopt;
        if (!entity)
        {
            ImGui::TextDisabled("No selection");
            return;
        }
        const auto &record = entity->record;
        const auto name = PanelUi::Display(record.properties.name.empty() ? "(Unnamed)" : record.properties.name);
        ImGui::Text("Selected  %s  [%s]", name.c_str(), PanelUi::Display(record.id).c_str());
    }

    // 每个原因的对象集合可相交, 各自列明源槽单位, 只从已完成枚举的结果读取总数.
    static void DrawCoverage(const Renderer::PreviewCoverage &coverage)
    {
        ImGui::Text("Objects in view  %u / %u missing / %u partial",
                    coverage.candidates, coverage.missing, coverage.partial);
        for (std::size_t i = 0; i < coverage.excluded.size(); ++i)
        {
            const auto &reason = coverage.excluded[i];
            if (reason.objects)
            {
                ImGui::TextWrapped("%s - %u object%s, %u source slot%s",
                    PreviewExclusion(static_cast<Renderer::MaterialDrawSkipReason>(i)), reason.objects,
                    reason.objects == 1 ? "" : "s", reason.slots, reason.slots == 1 ? "" : "s");
            }
        }
        ImGui::TextDisabled("Counts follow the camera after culling. An object can have multiple reasons.");
    }

    // 先解释实际使用的阴影组. 基础模式仍保留在回执里, 未交付阴影诊断时才决定颜色含义.
    static void DrawMeaning(const Renderer::RenderedScene &scene)
    {
        if (scene.directionalCascades || scene.localShadow)
        {
            if (scene.localShadow)
            {
                ImGui::TextUnformatted(scene.localShadow->kind == Asset::ModelLightKind::Spot ?
                    "Spot light - color marks the projected cone." :
                    "Point light - each color marks a cube face.");
            }
            else
            {
                ImGui::Text("Directional light - color marks the cascade (%u active).", scene.directionalCascades);
            }
            ImGui::TextUnformatted("Brightness shows visibility. Gray is outside shadow coverage.");
            return;
        }
        using enum Renderer::PreviewMode;
        switch (scene.mode)
        {
        case BaseColor: ImGui::TextUnformatted("Base color before lighting."); break;
        case WorldNormal: ImGui::TextUnformatted("World shading normal XYZ mapped from [-1, 1] to RGB."); break;
        case MaterialChannels:
            ImGui::TextUnformatted("R  Material occlusion (before screen AO)\n"
                                   "G  Perceptual roughness\nB  Metallic");
            break;
        case Emissive: ImGui::TextUnformatted("Linear emissive color."); break;
        case DirectLighting:
            ImGui::TextUnformatted("Direct lights and emission. Linear display clamped to [0, 1].");
            return;
        case PhysicalLighting:
            ImGui::TextUnformatted("Direct lights and emission with physical exposure and ACES display.");
            if (scene.environment)
            {
                const auto &uses = scene.environment->settings;
                ImGui::Text("Environment lighting %s / Sky %s", uses.lighting ? "on" : "off", uses.sky ? "on" : "off");
            }
            else
            {
                ImGui::TextUnformatted("No environment lighting or sky used.");
            }
            return;
        }
        ImGui::TextUnformatted("Unlit uses base color. Linear display clamped to [0, 1].");
    }

    void Workspace::DrawViewportGuide(const WorkspaceState &state)
    {
        using enum FrameImage;
        const auto &display = state.display;
        const auto *accepted = state.view ? state.view->AcceptedScenePreview() : nullptr;
        // 当前图应与窗口同票. 旧图的生产票据早于这次窗口提交, 单独展示它和本次拒绝的两份统计.
        const bool current = display.image == Current && accepted && accepted->submission == display.ticket;
        const bool retained = display.image == Retained && accepted;
        ImGui::PushTextWrapPos(0.f);
        DrawSelectionName(state);
        if (state.view)
        {
            const auto &shadow = state.view->RequestedShadowDiagnostic();
            const auto *local = std::get_if<Renderer::LocalShadowSelection>(&shadow);
            const auto *overrideName = local ? LocalShadowPreviewName(local->kind) :
                std::holds_alternative<Renderer::CascadeDiagnostic>(shadow) ? "Directional CSM" : "Off";
            ImGui::Text("Request  %s / Shadow diagnostic  %s",
                        PreviewNames[std::size_t(state.view->Settings().preview)], overrideName);
        }
        ImGui::SeparatorText("Last window result");
        if (display.rejectedCoverage)
        {
            PanelUi::Issue("No eligible geometry in the requested preview.");
            DrawCoverage(*display.rejectedCoverage);
        }
        else if (!current && state.view)
        {
            ImGui::Text("%s / Coverage unconfirmed", ViewStatus(state.view->Settings().reason));
        }
        if (current || retained)
        {
            ImGui::Text("%s%s / ticket %llu", retained ? "Read-only previous image / " : "",
                        ScenePreviewName(*accepted), static_cast<unsigned long long>(accepted->submission));
            if (display.shadowFallback)
            {
                ImGui::Text("Shadow diagnostic unavailable - %s", ShadowStatus(*display.shadowFallback));
            }
            DrawMeaning(*accepted);
            DrawCoverage(accepted->coverage);
        }
        else
        {
            ImGui::TextUnformatted(display.image == TestPattern ? "Test image" :
                display.image == Retained ? "Read-only previous test image" :
                display.image == Placeholder ? "Placeholder" : "No confirmed viewport");
        }
        ImGui::SeparatorText("Selection");
        if (!state.pickError.empty())
        {
            ImGui::TextUnformatted("Last pick failed. Click again after the problem is resolved.");
            PanelUi::Issue(PanelUi::Display(state.pickError));
        }
        if (current && accepted->IsLighting())
        {
            ImGui::TextUnformatted("Visible handles take priority, then visible light and camera icons, "
                                   "then the nearest covered surface. A background hit clears selection.");
            ImGui::TextUnformatted("MASK holes and ordinary BLEND let clicks through. BLEND still draws.");
            if (accepted->mode == Renderer::PreviewMode::PhysicalLighting)
            {
                ImGui::TextUnformatted("Transmission picks the entry surface where it writes depth.");
            }
        }
        else
        {
            ImGui::TextUnformatted("No viewport picking or handles across this image.");
        }
        ImGui::TextUnformatted("Find a name or ID in Hierarchy. F frames the selection and switches to Navigation. "
                               "Framing keeps hidden and occluded objects as they are.");
        ImGui::TextUnformatted("W Move, E Rotate, R Scale. In right-button flight, W moves forward and E moves up.");
        // 限制覆盖整条取景相机父链. 即使选中的是空组, 移动它也会同时移动观察点.
        if (state.scene && state.view && state.selection && state.view->DocumentRequests().cameraEntityId)
        {
            const auto camera = state.scene->FindCamera(*state.view->DocumentRequests().cameraEntityId);
            if (camera && state.scene->ContainsInHierarchy(*state.selection, camera->entity))
            {
                ImGui::TextUnformatted("Switch view camera to transform this selection.");
            }
        }
        ImGui::TextUnformatted("Return to Physical Lighting exits shadow diagnostics. "
                               "Overlays toggles the grid, icons, outlines and handles in lighting views.");
        if (state.overlayReason)
        {
            PanelUi::Issue(state.overlayReason->View(), true);
        }
        if (state.gizmoError)
        {
            PanelUi::Issue(state.gizmoError->View());
        }
        if (state.editError)
        {
            PanelUi::Issue(state.editError->View());
        }
        ImGui::PopTextWrapPos();
    }
}
