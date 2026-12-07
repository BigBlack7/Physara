#pragma once

/// @file
/// @brief 将已路由的视口按钮和稳定图像转换为 Scene 字段手势与帧内 UI 几何.
/// ImGuizmo 只操作相机相对代理. 权威变换和历史由 Scene 与 Commands 持有.

#include "Commands/EditHistory.hpp"
#include "Viewport.hpp"

namespace Physara::Editor::Detail
{
    struct GizmoSettings
    {
        TransformField operation = TransformField::Translation;
        bool local{};
        bool operator==(const GizmoSettings &) const = default;
    };

    /// @brief 本轮图像依据. 只借用当前视口和已经接受的稳定相机.
    struct GizmoImage
    {
        const ViewportLayout &layout;
        const ViewportRegion &region;
        const Renderer::ViewImageLayout &pixels;
        const Renderer::CameraSnapshot &camera;
    };

    enum class GizmoSample { Draw, Press, Move, Release };

    /// @brief 管理本会话的手柄捕获和本轮几何. 调用方将 Sample 的字段意图交给 EditHistory.
    /// BeginFrame 清除上一批绘制资格. 活动拖拽跨帧保留首值, 直到 Release 或 Cancel.
    class ViewportGizmo final
    {
    public:
        GizmoSettings settings;

        void BeginFrame();
        void ClearGeometry() noexcept { m_Drawn.reset(); }
        /// @brief 退出库中的活动操作并撤下几何. 调用方另行取消历史事务以恢复 Scene 字段.
        void Cancel() noexcept;
        [[nodiscard]] bool Active() const noexcept { return m_Drag.has_value(); }

        /// @brief 核对开始时的身份、取景、完整父变换及当前枢轴资格. 本手势自己的目标版本可以前进.
        [[nodiscard]] bool Matches(const Scene::Scene &scene, Scene::EntityHandle target,
                                   const GizmoImage &image) const noexcept;
        /// @brief 单次逻辑采样. Press 必须由路由授权. Release 交付最后有效场景值的结束标记.
        [[nodiscard]] FieldGesture Sample(const Scene::Scene &scene, Scene::EntityHandle target, const GizmoImage &image,
            Platform::LogicalPoint cursor, GizmoSample sample, std::optional<Core::BoundedText> &error);
        /// @brief 使用实际接受的本轮枢轴对齐手柄, 并封存供当前正常候选读取的几何.
        void Align(const Scene::Scene &scene) noexcept;
        /// @brief 对照候选的选择和相机返回本轮列表. 空值表示本次 UI 跳过手柄.
        /// @note 返回值为临时借用. 下一次采样或开始新帧前完成 UI 准备.
        [[nodiscard]] ImDrawList *Geometry(const Renderer::RenderedScene &scene,
            const Renderer::ViewImageLayout &layout, std::optional<Scene::EntityHandle> selection) noexcept;

    private:
        struct Parent
        {
            Scene::EntityHandle entity;
            std::array<double, 16> world;
            bool operator==(const Parent &) const = default;
        };

        struct Drag
        {
            Scene::EntityHandle target;
            Scene::LocalTransform start;
            std::optional<Parent> parent;
            Renderer::CameraSnapshot camera;
            std::optional<Scene::CameraState> cameraSource;
            ViewportRegion region;
            Renderer::ViewImageLayout layout;
            std::array<float, 3> pivot; ///< 起始代理原点, 以稳定相机为原点.
            std::array<double, 4> axes;
            std::array<double, 4> rotation{0, 0, 0, 1}; ///< 库的连续旋转增量积, 不持有场景字段.
            Platform::LogicalPoint press;
            Platform::LogicalPoint lastInside;
            GizmoSettings settings;
        };

        struct Drawn
        {
            Scene::EntityHandle target;
            Renderer::CameraSnapshot camera;
            ViewportRegion region;
            Renderer::ViewImageLayout layout;
            ImVec2 center;
        };

        [[nodiscard]] static std::optional<Parent> ReadParent(const Scene::Scene &scene,
                                                             const Scene::EntityView &target) noexcept;

        std::optional<Drag> m_Drag;
        std::optional<Drawn> m_Drawn;
        std::optional<ImDrawList> m_Geometry;
    };
}
