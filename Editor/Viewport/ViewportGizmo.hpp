#pragma once

/// @file
/// @brief 将已路由的视口按钮和稳定图像转换为 Scene 字段手势与帧内 UI 几何.
/// ImGuizmo 只操作相机相对代理. 权威变换和历史由 Scene 与 Commands 持有.

#include "Commands/EditHistory.hpp"
#include "Viewport.hpp"

namespace Physara::Editor::Detail
{
    /// @brief 工具和轴空间共同决定采样方式. 面板当前值, 拖动首值与本轮列表各保留自己的副本.
    struct GizmoSettings
    {
        TransformField operation = TransformField::Translation;
        bool local{};
        bool operator==(const GizmoSettings &) const = default;
    };

    /// @brief 非拖动列表实际使用的目标和世界空间代理. World 使用固定轴向, Local 使用目标的刚体朝向.
    struct GizmoTarget
    {
        Scene::EntityHandle entity;
        GizmoSettings settings;
        Scene::Pose pose;

        /// @brief 核对目标仍可见, 且工具, 枢轴和有效轴向与上屏时一致. 取景及布局由会话另验.
        [[nodiscard]] bool Matches(const Scene::Scene &scene, Scene::EntityHandle selection,
                                   GizmoSettings current) const noexcept;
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

        /// @brief 核对开始时的身份, 取景, 完整父变换及当前枢轴资格. 本手势自己的目标版本可以前进.
        [[nodiscard]] bool Matches(const Scene::Scene &scene, Scene::EntityHandle target,
                                   const GizmoImage &image) const noexcept;
        /// @brief 在逻辑窗口坐标采样一次. 路由负责先核对 Press 的呈现依据, 仅命中后才建立拖动.
        /// @return 字段手势交给历史处理. 反解失败时通过 error 报告原因, 无新预览也可由 Release 结束手势.
        [[nodiscard]] FieldGesture Sample(const Scene::Scene &scene, Scene::EntityHandle target, const GizmoImage &image,
            Platform::LogicalPoint cursor, GizmoSample sample, std::optional<Core::BoundedText> &error);
        /// @brief 判断释放后是否需要按已接受的变换重画常态列表. 同批已换工具时略去旧列表.
        [[nodiscard]] bool NeedsRestingDraw() const noexcept;
        /// @brief 按值取得本轮常态列表的命中依据. 活动反馈返回空, 调用方仅在实际绘制并交换成功后采纳.
        [[nodiscard]] std::optional<GizmoTarget> HitTarget() const noexcept;
        /// @brief 按实际接受的枢轴平移拖动反馈. 常态列表的目标失效或代理变化时撤下列表, 等待重新采样.
        void Align(const Scene::Scene &scene) noexcept;
        /// @brief 对照目标, 采样工具和相机返回本轮列表. 空值表示本次 UI 跳过手柄.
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

        /// @brief 本轮列表的生成条件, 释放拖动后仍供 Align 和 Geometry 使用. 是否上屏由窗口回执确认.
        struct Drawn
        {
            Scene::EntityHandle target;
            Renderer::CameraSnapshot camera;
            ViewportRegion region;
            Renderer::ViewImageLayout layout;
            ImVec2 center;
            GizmoSettings settings; ///< 生成列表时的操作和轴空间, Release 之后同批仍可能换工具.
            std::optional<Scene::Pose> restingPose; ///< 活动手势的反馈图形不提供新捕获依据.
        };

        [[nodiscard]] static std::optional<Parent> ReadParent(const Scene::Scene &scene,
                                                             const Scene::EntityView &target) noexcept;

        std::optional<Drag> m_Drag;
        std::optional<Drawn> m_Drawn;
        std::optional<ImDrawList> m_Geometry;
    };
}
