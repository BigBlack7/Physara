#include "ScenePanels.hpp"

/// @file
/// @brief Inspector 直接读取选中实体的本地字段, 层级投影在 Hierarchy.cpp 中构建.
/// View 面板从同一 owner 读取物理请求和渲染记录, 单位换算后只提交字段意图.
/// 欧拉角只用于活动控件, 领域入口消费 xyzw 四元数; 所有写入均留给 Session 的编辑边界.

#include <limits>
#include <cmath>
#include <numbers>
#include <utility>

#include <imgui.h>
#include <imgui_internal.h>

#include "ConfirmNumber.hpp"
#include "PanelUi.hpp"
#include "Workspace.hpp"

namespace Physara::Editor::Detail
{
    // 组合槽位与代, 避免同名实体或已删除槽位共享 ImGui 控件状态.
    void ScenePanels::PushEntityId(Scene::EntityHandle id)
    {
        ImGui::PushID(static_cast<int>(id.scene.generation));
        ImGui::PushID(static_cast<int>(id.scene.generation >> 32));
        ImGui::PushID(static_cast<int>(id.index));
        ImGui::PushID(static_cast<int>(id.generation));
        ImGui::PushID(static_cast<int>(id.generation >> 32));
    }

    // 与 PushEntityId 成对结束完整实体身份作用域, 简单子控件共用该前缀.
    void ScenePanels::PopEntityId()
    {
        for (int i = 0; i < 5; ++i)
        {
            ImGui::PopID();
        }
    }

    // 名称和稳定 ID 用于辨认对象. 交出的每项编辑仍携带本轮读取的运行期句柄.
    void ScenePanels::DrawInspector(const Scene::Scene *scene, std::optional<Scene::EntityHandle> selection,
                                    ObjectFields &fields)
    {
        const auto entity = scene && selection ? scene->Get(*selection) : std::nullopt;
        if (!entity)
        {
            ImGui::TextUnformatted("No selection.");
            return;
        }
        const auto &properties = entity->record.properties;
        ImGui::TextColored({0.49f, 0.87f, 0.91f, 1}, "%s",
                           properties.name.empty() ? "(Unnamed)" : PanelUi::Display(properties.name).c_str());
        ImGui::TextDisabled("ID  %s%s", PanelUi::Display(entity->record.id).c_str(),
                            properties.camera ? " / Camera" : "");
        if (!ImGui::CollapsingHeader("Local Transform", ImGuiTreeNodeFlags_DefaultOpen))
        {
            return;
        }
        const auto &local = properties.local;
        constexpr double limit = std::numeric_limits<double>::max();
        constexpr NumericDomain domain{.02, -limit, limit, false};
        // 平移和缩放分别按活动轴检查外部修改. 确认时从本轮快照补入另外两轴的最新值.
        fields.Bind([](const auto &record, const auto *) { return record.properties.local.translation; });
        if (const auto position = fields.Vector("Translation (m)", local.translation, domain, false))
        {
            fields.Emit({LocalEdit{{*selection, TransformField::Translation}, *position}, "Translation (m)"});
        }
        // ObjectFields 保管活动轴的欧拉分支, 此处直接交出它生成的 xyzw.
        // 仅有角度候选时才重建四元数, 单独修改平移或缩放不会往返欧拉表示.
        fields.Bind([](const auto &record, const auto *) { return record.properties.local.rotation; });
        if (const auto rotation = fields.Rotation(local.rotation))
        {
            fields.Emit({LocalEdit{{*selection, TransformField::Rotation}, *rotation}, "Rotation (deg)"});
        }
        fields.Bind([](const auto &record, const auto *) { return record.properties.local.scale; });
        if (const auto scale = fields.Vector("Scale", local.scale, domain, false))
        {
            fields.Emit({LocalEdit{{*selection, TransformField::Scale}, *scale}, "Scale"});
        }
    }

    // 物理相机只提交当前字段. 保留未改值的米制精度, 无法用毫米表达时不伪造零值.
    static void DrawPhysicalField(const char *label, const Renderer::PhysicalCameraRequest &camera,
                                  PhysicalCameraEdit::Field field, WorkspaceFrame &frame, double scale = 1.0)
    {
        const auto current = (camera.*field) * scale;
        const std::optional<double> displayed = std::isfinite(current) ? std::optional{current} : std::nullopt;
        const auto value = ConfirmNumber<double>(label, displayed, frame.physicalInput, "Outside display range");
        if (value)
        {
            // 修正回原值也要结清先前的错误, 用原始米制值避免来回换算产生净变化.
            frame.physicalCamera = PhysicalCameraEdit{field, value == displayed ? camera.*field : *value / scale};
        }
    }

    // 名称只用于阅读. 对同名和空名相机同时给出持久化 ID.
    static std::string CameraLabel(const Scene::EntityRecord &record)
    {
        const auto &name = record.properties.name;
        return PanelUi::Display(name.empty() ? "(Unnamed camera)" : name) + " / " + PanelUi::Display(record.id);
    }

    // Shot 与 Render 共用请求说明. 稳定引用失效时保留明确的缺失状态, 不能把它解释为导航相机.
    void ScenePanels::DrawCameraSource(const Scene::Scene &scene, const Renderer::View &view)
    {
        const auto &source = view.DocumentRequests().cameraEntityId;
        if (!source)
        {
            ImGui::TextWrapped("Navigation / Perspective");
            return;
        }
        const auto id = scene.Find(*source);
        const auto entity = id ? scene.Get(*id) : std::nullopt;
        if (!entity || !entity->record.properties.camera)
        {
            ImGui::TextWrapped("Camera unavailable - choose a source in Shot");
            return;
        }
        const auto lens = view.ResolveLens(&*entity->record.properties.camera);
        ImGui::TextWrapped("%s / %s", lens.yfov ? "Perspective" : "Orthographic",
                           CameraLabel(entity->record).c_str());
    }

    // 正交不产生透视焦距. 绑定透视相机时保留源投影, 传感器只用于计算等效焦距.
    static void DrawLens(const Renderer::View &view, const Scene::Camera *projection, WorkspaceFrame &frame)
    {
        using Request = Renderer::PhysicalCameraRequest;
        const auto &request = view.DocumentRequests();
        const auto &camera = request.physicalCamera;
        DrawPhysicalField("Sensor height (mm)", camera, &Request::sensorHeightMeters, frame, 1000.);
        DrawPhysicalField("Focus distance (m)", camera, &Request::focusDistanceMeters, frame);
        if (!request.cameraEntityId)
        {
            DrawPhysicalField("Navigation focal length (mm)", camera, &Request::navigationFocalLengthMeters,
                              frame, 1000.);
        }
        else
        {
            ImGui::TextWrapped("Source projection is read only. Switch to Navigation to edit focal length.");
            if (!projection)
            {
                return;
            }
        }
        const auto lens = view.ResolveLens(projection);
        if (lens.yfov)
        {
            ImGui::TextWrapped("Vertical FOV %.6g deg", *lens.yfov * (180.0 / std::numbers::pi));
            const auto mm = lens.focalLengthMeters.value_or(0.0) * 1000.;
            if (mm > 0.0 && std::isfinite(mm))
            {
                ImGui::TextWrapped("Effective focal length %.9g mm", mm);
            }
            else
            {
                ImGui::TextWrapped("Effective focal length unavailable");
            }
        }
        else
        {
            ImGui::TextWrapped("Orthographic - no perspective focus or depth of field.");
        }
        ImGui::TextWrapped("Aperture f/%.6g (edit in Exposure)", camera.fNumber);
    }

    // 菜单与输入分别绑定候选及当前来源. 选择实体不能改写取景请求.
    void ScenePanels::DrawCamera(const Scene::Scene &scene, const Renderer::View &view, bool lens, bool allowEdits,
                                 WorkspaceFrame &frame)
    {
        using Request = Renderer::PhysicalCameraRequest;
        const auto &source = view.DocumentRequests().cameraEntityId;
        const auto handle = source ? scene.Find(*source) : std::nullopt;
        const auto entity = handle ? scene.Get(*handle) : std::nullopt;
        const auto *projection = entity && entity->record.properties.camera ? &*entity->record.properties.camera :
            nullptr;
        ImGui::BeginDisabled(!allowEdits);
        if (ImGui::BeginCombo(PanelUi::Field("Camera", 12.f).c_str(), nullptr))
        {
            if (ImGui::Selectable("Navigation camera", !source) && allowEdits)
            {
                frame.camera = CameraSource{std::nullopt};
            }
            scene.VisitEntities([&](Scene::EntityHandle id, const Scene::EntityView &candidate)
            {
                if (candidate.record.properties.camera)
                {
                    PushEntityId(id);
                    if (PanelUi::SelectText(CameraLabel(candidate.record), source == candidate.record.id) && allowEdits)
                    {
                        frame.camera = CameraSource{candidate.record.id};
                    }
                    PopEntityId();
                }
            });
            ImGui::EndCombo();
        }
        PanelUi::ComboPreview(!source ? "Navigation camera" : entity ? CameraLabel(entity->record) :
                              "Camera unavailable");
        DrawCameraSource(scene, view);
        if (handle)
        {
            PushEntityId(*handle);
        }
        if (lens)
        {
            DrawLens(view, projection, frame);
        }
        else
        {
            const auto &camera = view.DocumentRequests().physicalCamera;
            DrawPhysicalField("Aperture (f-number)", camera, &Request::fNumber, frame);
            DrawPhysicalField("Shutter (s)", camera, &Request::shutterSeconds, frame);
            DrawPhysicalField("ISO", camera, &Request::iso, frame);
            DrawPhysicalField("Exposure compensation (EV)", camera, &Request::exposureCompensationEv, frame);
            const auto exposure = view.Exposure();
            ImGui::TextWrapped("Requested EV100 %.6g / pre-exposure %.9g", exposure.ev100,
                               double(exposure.preExposure));
        }
        if (handle)
        {
            PopEntityId();
        }
        ImGui::EndDisabled();
        if (!source)
        {
            ImGui::TextWrapped("Right mouse + WASD/QE: Fly. Alt + left mouse: Orbit. Middle mouse: Pan.");
        }
        else
        {
            ImGui::TextWrapped("Switch to Navigation to fly, orbit or pan.");
        }
        // 最近场景色可以早于新请求, 也可以是诊断图. 投影, 镜头和曝光均取自该票据的相机快照.
        // 只用原句柄回查名称. 删除或换代后不按稳定 ID 将历史归给替代相机.
        PanelUi::Report report("Camera", 5);
        if (const auto &accepted = view.LastRenderedScene())
        {
            const auto &camera = accepted->camera;
            ImGui::TextWrapped("%s / %s / ticket %llu", view.CurrentScenePreview(scene) ? "Accepted" : "Previous",
                               camera.orthographic ? "Orthographic" : "Perspective", accepted->submission);
            ImGui::TextWrapped("EV100 %.6g / pre-exposure %.9g", camera.exposure.ev100,
                               double(camera.exposure.preExposure));
            if (camera.entity)
            {
                const auto previous = scene.Get(*camera.entity);
                ImGui::TextWrapped("Camera %u:%llu / %s", camera.entity->index, camera.entity->generation,
                                   previous ? CameraLabel(previous->record).c_str() : "Retired");
            }
            else
            {
                ImGui::TextUnformatted("Navigation camera");
            }
            ImGui::TextWrapped("Near %.5g m / aspect %.5g / f/%.5g / focus %.6g m", camera.nearPlane,
                               camera.aspectRatio, camera.lens.fNumber, camera.lens.focusDistanceMeters);
        }
        else
        {
            ImGui::TextUnformatted("Camera unconfirmed");
        }
    }
}
