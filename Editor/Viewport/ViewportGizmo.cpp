#include "ViewportGizmo.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <imgui_internal.h>
#include <ImGuizmo.h>

/// @file
/// @brief 在固定库的指针边界使用有序逻辑采样, 将运算代理与 Scene 的有符号 TRS 隔离.
/// 帧内列表独立于已封存的工作区列表, 只供匹配正常图像的 UI 读取.

namespace Physara::Editor::Detail
{
    static constexpr char GizmoId[] = "Physara.Viewport.Transform";

    /// @brief 核对稳定屏幕映射与实际裁剪区间. 无限透视的裁剪远面随包围盒变化, 不影响本手柄.
    static bool SameStableCamera(const Renderer::CameraSnapshot &a, const Renderer::CameraSnapshot &b) noexcept
    {
        if (a.entity != b.entity || a.viewFromWorld != b.viewFromWorld || a.cutRevision != b.cutRevision ||
            a.orthographic != b.orthographic || a.nearPlane != b.nearPlane || a.renderFar != b.renderFar)
        {
            return false;
        }
        for (std::size_t column = 0; column < a.stableClipFromView.size(); column += 4)
        {
            if (a.stableClipFromView[column] != b.stableClipFromView[column] ||
                a.stableClipFromView[column + 1] != b.stableClipFromView[column + 1] ||
                a.stableClipFromView[column + 3] != b.stableClipFromView[column + 3])
            {
                return false;
            }
        }
        return true;
    }

    /// @brief 用同一画布比例把 View 的有效显示像素矩形换回逻辑窗口.
    static ImVec4 LogicalImageRect(const ViewportRegion &region, const Renderer::ViewImageLayout &layout) noexcept
    {
        const auto dx = (region.canvas[2] - region.canvas[0]) / static_cast<float>(layout.outputExtent.width);
        const auto dy = (region.canvas[3] - region.canvas[1]) / static_cast<float>(layout.outputExtent.height);
        const auto x = region.canvas[0] + dx * static_cast<float>(layout.rect.x);
        const auto y = region.canvas[1] + dy * static_cast<float>(layout.rect.y);
        return {x, y, x + dx * static_cast<float>(layout.rect.extent.width),
                      y + dy * static_cast<float>(layout.rect.extent.height)};
    }

    /// @brief 恢复稳定投影的位置. 大世界坐标先与相机原点相减再乘旋转, 避免平移项抵消.
    static glm::dvec3 RelativePivot(const Renderer::CameraSnapshot &camera, const Scene::Pose &pose) noexcept
    {
        return glm::make_vec3(pose.translation.data()) - glm::make_vec3(camera.worldFromView.data() + 12);
    }

    // 用稳定 XY 投影定位, 深度区间沿用实际相机. 无限远相机的包围盒远面只供裁剪规划.
    static std::optional<ImVec2> Project(const Renderer::CameraSnapshot &camera, glm::dvec3 pivot,
                                        ImVec4 rect) noexcept
    {
        const auto v = glm::dmat3(glm::make_mat4(camera.viewFromWorld.data())) * pivot;
        const auto clip = glm::make_mat4(camera.stableClipFromView.data()) * glm::dvec4(v, 1);
        const auto depth = -v.z;
        if (!(clip.w > 0 && std::isfinite(depth) && depth >= camera.nearPlane &&
              (!camera.renderFar || depth <= *camera.renderFar)))
        {
            return std::nullopt;
        }
        const double x = rect.x + (rect.z - rect.x) * (0.5 + 0.5 * clip.x / clip.w);
        const double y = rect.y + (rect.w - rect.y) * (0.5 - 0.5 * clip.y / clip.w);
        constexpr double limit = std::numeric_limits<float>::max();
        if (!(std::abs(x) < limit && std::abs(y) < limit))
        {
            return std::nullopt;
        }
        return ImVec2(static_cast<float>(x), static_cast<float>(y));
    }

    static glm::dquat Quaternion(const std::array<double, 4> &xyzw) noexcept
    {
        return {xyzw[3], xyzw[0], xyzw[1], xyzw[2]};
    }

    /// @brief 只在一次库调用内使用已路由的按钮边沿. UI 原始回调与其它控件的 IO 保持原样.
    class PointerSample final
    {
    public:
        PointerSample(ImGuiID window, Platform::LogicalPoint cursor, GizmoSample sample, bool over) noexcept
            : m_Context(*ImGui::GetCurrentContext()), m_Position(m_Context.IO.MousePos),
              m_Down(m_Context.IO.MouseDown[0]), m_Duration(m_Context.IO.MouseDownDuration[0]),
              m_Hover(m_Context.HoveredWindow), m_HoveredId(m_Context.HoveredId), m_ActiveId(m_Context.ActiveId),
              m_Style(ImGuizmo::GetStyle()), m_Text(std::exchange(m_Style.Colors[ImGuizmo::TEXT].w, 0.f)),
              m_Shadow(std::exchange(m_Style.Colors[ImGuizmo::TEXT_SHADOW].w, 0.f))
        {
            const auto *owner = ImGui::FindWindowByID(window);
            m_Context.IO.MousePos = {static_cast<float>(cursor.x), static_cast<float>(cursor.y)};
            const bool press = sample == GizmoSample::Press;
            m_Context.IO.MouseDown[0] = press || sample == GizmoSample::Move;
            m_Context.IO.MouseDownDuration[0] = press ? 0.f : (m_Context.IO.MouseDown[0] ? 1.f : -1.f);
            if (over)
            {
                m_Context.HoveredWindow = ImGui::FindWindowByID(window);
                if (press)
                {
                    // 路由已验证 Press 处为视口图像. 批末其它窗口的 hover 不参与库的可按检查.
                    m_Context.HoveredId = 0;
                }
            }
            // Render 的末尾会给图像背景设置 MoveId. 命中成功后由会话结束这一窗口拖动.
            if (press && owner && m_Context.ActiveIdWindow &&
                m_Context.ActiveIdWindow->RootWindowDockTree == owner->RootWindowDockTree &&
                m_ActiveId == m_Context.ActiveIdWindow->MoveId)
            {
                m_Context.ActiveId = 0;
            }
        }

        ~PointerSample()
        {
            // 库的浮点代理数值不是 Scene 已接受的字段. 保留图形反馈, 数值由 Inspector 提供.
            m_Style.Colors[ImGuizmo::TEXT].w = m_Text;
            m_Style.Colors[ImGuizmo::TEXT_SHADOW].w = m_Shadow;
            m_Context.IO.MousePos = m_Position;
            m_Context.IO.MouseDown[0] = m_Down;
            m_Context.IO.MouseDownDuration[0] = m_Duration;
            m_Context.HoveredWindow = m_Hover;
            m_Context.HoveredId = m_HoveredId;
            m_Context.ActiveId = m_ActiveId;
        }

    private:
        ImGuiContext &m_Context;
        ImVec2 m_Position;
        bool m_Down;
        float m_Duration;
        ImGuiWindow *m_Hover;
        ImGuiID m_HoveredId;
        ImGuiID m_ActiveId;
        ImGuizmo::Style &m_Style;
        float m_Text;
        float m_Shadow;
    };

    bool GizmoTarget::Matches(const Scene::Scene &scene, Scene::EntityHandle selection,
                              GizmoSettings current) const noexcept
    {
        if (entity != selection || settings != current)
        {
            return false;
        }
        // 空组的变换不必改变受光图. 直接比较构造代理时复制的世界值, 不用文档版本推断手柄是否移动.
        // World 轴不随实体旋转. Local 轴还会受祖先旋转影响, 因而核对世界刚体朝向.
        const auto selected = scene.Get(entity);
        return selected && selected->record.properties.visible &&
            pose.translation == selected->world.pose.translation &&
            (!settings.local || pose.rotation == selected->world.pose.rotation);
    }

    void ViewportGizmo::BeginFrame()
    {
        ClearGeometry();
        ImGuizmo::BeginFrame();
    }

    void ViewportGizmo::Cancel() noexcept
    {
        if (m_Drag)
        {
            ImGuizmo::PushID(GizmoId);
            ImGuizmo::Enable(false);
            ImGuizmo::PopID();
            m_Drag.reset();
        }
        ClearGeometry();
    }

    // 活动场景已保证父引用可解析. 即使父句柄未变, 祖先的缩放也可能改变手势反解所用的世界矩阵.
    std::optional<ViewportGizmo::Parent> ViewportGizmo::ReadParent(const Scene::Scene &scene,
                                                                const Scene::EntityView &target) noexcept
    {
        if (!target.record.parent)
        {
            return {};
        }
        const auto parent = *scene.Find(*target.record.parent);
        return Parent{parent, scene.Get(parent)->world.worldFromLocal};
    }

    bool ViewportGizmo::Matches(const Scene::Scene &scene, Scene::EntityHandle target,
                               const GizmoImage &image) const noexcept
    {
        if (!m_Drag || m_Drag->target != target || !SameStableCamera(m_Drag->camera, image.camera) ||
            m_Drag->region != image.region || m_Drag->layout != image.pixels)
        {
            return false;
        }
        const auto entity = scene.Get(target);
        if (!entity || m_Drag->parent != ReadParent(scene, *entity) ||
            !Project(image.camera, RelativePivot(image.camera, entity->world.pose),
                     LogicalImageRect(image.region, image.pixels)))
        {
            return false;
        }
        if (m_Drag->cameraSource)
        {
            const auto camera = scene.Get(m_Drag->cameraSource->entity);
            return camera && camera->record.properties.camera &&
                *camera->record.properties.camera == m_Drag->cameraSource->projection &&
                camera->world.pose == m_Drag->cameraSource->pose;
        }
        return true;
    }

    /// @brief 保留相机 XY 和 w. 固定库的透视裁剪判断使用从近向远递增的 Z.
    static glm::mat4 WidgetProjection(const Renderer::CameraSnapshot &camera) noexcept
    {
        auto projection = glm::make_mat4(camera.stableClipFromView.data());
        for (glm::length_t column = 0; column < 4; ++column)
        {
            projection[column][2] = projection[column][3] - projection[column][2];
        }
        return glm::mat4(projection);
    }

    FieldGesture ViewportGizmo::Sample(const Scene::Scene &scene, Scene::EntityHandle target, const GizmoImage &image,
        Platform::LogicalPoint cursor, GizmoSample sample, std::optional<Core::BoundedText> &error)
    {
        ClearGeometry();
        const auto entity = scene.Get(target);
        if (!entity || (image.camera.entity && scene.ContainsInHierarchy(target, *image.camera.entity)))
        {
            return {};
        }
        const auto operation = m_Drag ? m_Drag->settings : settings;
        const auto rect = LogicalImageRect(image.region, image.pixels);
        // 新按下用当前实体位姿重建代理. 捕获后固定起始枢轴和轴向, Align 再按实际预览位置移动列表.
        const auto pivot = m_Drag ? glm::dvec3(glm::make_vec3(m_Drag->pivot.data())) :
            RelativePivot(image.camera, entity->world.pose);
        const auto center = Project(image.camera, pivot, rect);
        const LocalFieldTarget field{target, operation.operation};
        const bool finished = sample == GizmoSample::Release;
        const auto finishWithoutPreview = [&]
        {
            const auto gesture = m_Drag ? FieldGesture{field, {}, false, finished} : FieldGesture{};
            if (finished)
            {
                Cancel();
            }
            return gesture;
        };
        if (!center)
        {
            return finishWithoutPreview();
        }
        const auto axes = m_Drag ? m_Drag->axes : operation.local ? entity->world.pose.rotation :
            std::array{0.0, 0.0, 0.0, 1.0};
        auto proxy = glm::mat4(glm::mat4_cast(Quaternion(axes)));
        proxy[3] = glm::vec4(glm::vec3(pivot), 1);
        const auto initial = proxy[3];
        auto view = glm::mat4(glm::make_mat4(image.camera.viewFromWorld.data()));
        view[3] = {0, 0, 0, 1};
        // 拖拽期间沿用按下时的库深度映射和原代理. 本轮枢轴资格另由实际相机核对.
        const auto projection = WidgetProjection(m_Drag ? m_Drag->camera : image.camera);
        const auto projected = projection * view * initial;
        if (!std::isfinite(projected.w) || !std::isfinite(projected.z) ||
            (!image.camera.orthographic && projected.z < 0.001f))
        {
            if (sample == GizmoSample::Press)
            {
                error.emplace("Gizmo pivot is outside the usable camera projection");
            }
            return finishWithoutPreview();
        }

        const bool inside = image.region.ImageUv(image.pixels, cursor.x, cursor.y).has_value();
        const bool useSample = inside && (m_Drag || image.layout.OwnsPointer(cursor));
        if (m_Drag && !inside)
        {
            cursor = m_Drag->lastInside;
        }
        if (!m_Geometry)
        {
            m_Geometry.emplace(ImGui::GetDrawListSharedData());
        }
        auto &list = *m_Geometry;
        list._ResetForNewFrame();
        // 独立列表沿用面板的物理像素密度. 线段与圆弧的描边宽度依赖该值.
        list._SetPixelDensity(image.layout.image.list->_InvFringeScale);
        list._OwnerName = image.layout.image.list->_OwnerName;
        list.PushTexture(image.layout.image.font->OwnerAtlas->TexRef);
        const auto &clip = image.region.clip;
        list.PushClipRect({clip[0], clip[1]}, {clip[2], clip[3]});

        ImGuizmo::PushID(GizmoId);
        ImGuizmo::Enable(true);
        ImGuizmo::SetDrawlist(&list);
        ImGuizmo::SetRect(rect.x, rect.y, rect.z - rect.x, rect.w - rect.y);
        ImGuizmo::SetOrthographic(image.camera.orthographic);
        constexpr std::array operations{ImGuizmo::TRANSLATE, ImGuizmo::ROTATE, ImGuizmo::SCALE};
        glm::mat4 delta(1);
        bool changed = false;
        {
            // 活动手柄离开图像时保持最后一次合法位置. 单独处理 Release, 不依赖库的 hover 结束手势.
            const PointerSample input(image.layout.window, cursor,
                sample == GizmoSample::Press && !useSample ? GizmoSample::Draw : sample, useSample || m_Drag.has_value());
            changed = ImGuizmo::Manipulate(glm::value_ptr(view), glm::value_ptr(projection),
                operations[static_cast<std::size_t>(operation.operation)], ImGuizmo::LOCAL,
                glm::value_ptr(proxy), glm::value_ptr(delta));
        }
        const bool began = sample == GizmoSample::Press && ImGuizmo::IsUsing() && !m_Drag;
        if (finished)
        {
            ImGuizmo::Enable(false);
        }
        ImGuizmo::PopID();
        for (auto &draw : list.CmdBuffer)
        {
            draw.ClipRect.x = std::max(draw.ClipRect.x, clip[0]);
            draw.ClipRect.y = std::max(draw.ClipRect.y, clip[1]);
            draw.ClipRect.z = std::min(draw.ClipRect.z, clip[2]);
            draw.ClipRect.w = std::min(draw.ClipRect.w, clip[3]);
        }
        // 列表随本次采样保存设置. 即使本次 Release 结束拖动, 后续工具键也不能改变已生成的顶点.
        m_Drawn = Drawn{target, image.camera, image.region, image.pixels, *center, operation, {}};
        // 普通绘制和未命中的按下都生成常态列表. Release 采样时旧拖动尚在, 不能给反馈顶点授予命中资格.
        if (!m_Drag && !began)
        {
            m_Drawn->restingPose = Scene::Pose{entity->world.pose.translation, axes};
        }
        if (began)
        {
            const auto activeCamera = image.camera.entity ? scene.Get(*image.camera.entity) : std::nullopt;
            const auto source = activeCamera && activeCamera->record.properties.camera ?
                std::optional(Scene::CameraState{*image.camera.entity, activeCamera->world.pose,
                                                 *activeCamera->record.properties.camera}) : std::nullopt;
            m_Drag = Drag{target, entity->record.properties.local, ReadParent(scene, *entity), image.camera,
                source, image.region, image.pixels, {initial.x, initial.y, initial.z}, axes, {0, 0, 0, 1},
                cursor, cursor, operation};
            return {field, {}, true, false};
        }
        if (!m_Drag)
        {
            return {};
        }
        FieldGesture gesture{field, {}, false, finished};
        if (useSample && changed &&
            (cursor.x != m_Drag->lastInside.x || cursor.y != m_Drag->lastInside.y))
        {
            auto &active = *m_Drag;
            // 指针回到按下位置时恢复字段首值, 避免浮点代理留下净零手势的历史条目.
            const bool atStart = cursor.x == active.press.x && cursor.y == active.press.y;
            Scene::WorldTransformDelta intent;
            // 代理每次从起点重建. 平移和缩放给出相对起点的量, 旋转矩阵只含相邻两次采样的角差.
            switch (operation.operation)
            {
            case TransformField::Translation:
                intent = atStart ? Scene::WorldTranslation{} : Scene::WorldTranslation{{
                    double(proxy[3].x) - active.pivot[0], double(proxy[3].y) - active.pivot[1],
                    double(proxy[3].z) - active.pivot[2]}};
                break;
            case TransformField::Rotation:
            {
                const auto q = atStart ? glm::dquat(1, 0, 0, 0) :
                    glm::normalize(glm::quat_cast(glm::dmat3(delta)) * Quaternion(active.rotation));
                active.rotation = {q.x, q.y, q.z, q.w};
                intent = Scene::WorldRotation{active.rotation};
                break;
            }
            case TransformField::Scale:
                intent = Scene::WorldScale{axes, atStart ? std::array{1.0, 1.0, 1.0} :
                    std::array{double(delta[0].x), double(delta[1].y), double(delta[2].z)}};
                break;
            }
            auto solved = scene.SolveLocalTransform(target, active.start, intent);
            if (const auto *local = std::get_if<Scene::LocalTransform>(&solved))
            {
                if (operation.operation == TransformField::Rotation)
                {
                    gesture.preview = local->rotation;
                }
                else
                {
                    gesture.preview = operation.operation == TransformField::Scale ? local->scale : local->translation;
                }
            }
            else
            {
                error = std::get<Core::BoundedText>(solved);
            }
        }
        m_Drag->lastInside = cursor;
        if (finished)
        {
            m_Drag.reset();
        }
        return gesture;
    }

    bool ViewportGizmo::NeedsRestingDraw() const noexcept
    {
        // Release 沿用手势起点的代理. 仅平移这些顶点不能还原新深度下的投影或旋转后的 Local 轴.
        return m_Drawn && !m_Drag && !m_Drawn->restingPose && m_Drawn->settings == settings;
    }

    std::optional<GizmoTarget> ViewportGizmo::HitTarget() const noexcept
    {
        if (!m_Drawn || !m_Drawn->restingPose)
        {
            return std::nullopt;
        }
        return GizmoTarget{m_Drawn->target, m_Drawn->settings, *m_Drawn->restingPose};
    }

    void ViewportGizmo::Align(const Scene::Scene &scene) noexcept
    {
        if (!m_Drawn)
        {
            return;
        }
        if (const auto target = HitTarget())
        {
            // 一次未命中的 Press 之后同批仍可能重放历史. 不把旧轴向的列表移到新位置.
            if (!target->Matches(scene, target->entity, settings))
            {
                ClearGeometry();
            }
            return;
        }
        const auto &drawn = *m_Drawn;
        const auto entity = scene.Get(drawn.target);
        const auto center = entity ? Project(drawn.camera, RelativePivot(drawn.camera, entity->world.pose),
                                             LogicalImageRect(drawn.region, drawn.layout)) : std::nullopt;
        if (!center)
        {
            ClearGeometry();
            return;
        }
        // 领域层可能拒绝候选. 以 Scene 中实际留下的枢轴平移本批顶点, 保持原绘制裁剪.
        const ImVec2 shift{center->x - drawn.center.x, center->y - drawn.center.y};
        for (auto &vertex : m_Geometry->VtxBuffer)
        {
            vertex.pos.x += shift.x;
            vertex.pos.y += shift.y;
        }
        m_Drawn->center = *center;
    }

    ImDrawList *ViewportGizmo::Geometry(const Renderer::RenderedScene &scene,
        const Renderer::ViewImageLayout &layout, std::optional<Scene::EntityHandle> selection) noexcept
    {
        // Release 已生成的旧列表不能代表此后选定的工具. 本次跳过后, 新采样随下次正常交换取得命中资格.
        return m_Drawn && m_Drawn->settings == settings && selection == m_Drawn->target &&
            selection->scene == scene.scene && m_Drawn->layout == layout &&
            SameStableCamera(m_Drawn->camera, scene.camera) &&
            !m_Geometry->IdxBuffer.empty() ? &*m_Geometry : nullptr;
    }
}
