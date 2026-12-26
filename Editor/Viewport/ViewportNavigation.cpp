#include "ViewportNavigation.hpp"

/// @file
/// @brief 从世界范围构造一次取景位姿, 或从捕获区间的鼠标运动和有界键盘步长生成连续导航位姿.
/// 点和方向使用右手系, 相机局部 -Z 为前方, 局部 +Y 为上方.

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <numeric>

#include <glm/gtc/quaternion.hpp>

namespace Physara::Editor::Detail
{
    static constexpr glm::dvec3 Up{0, 1, 0};
    static constexpr glm::dvec3 Forward{0, 0, -1};
    static constexpr glm::dvec3 Right{1, 0, 0};
    static constexpr double DefaultOrbitDistance = 4.0; // 未选择可用几何时的导航距离, 单位为米.

    // 使用当前领域保存的 xyzw 约定, GLM 构造参数为 wxyz.
    static glm::dquat Rotation(const Scene::Pose &pose) noexcept
    {
        const auto &q = pose.rotation;
        return {q[3], q[0], q[1], q[2]};
    }

    // 首个有效范围直接确定两端, 避免把不属于目标的世界原点也算进取景范围.
    static void IncludeBounds(std::optional<Scene::Bounds> &total, const Scene::Bounds &bounds) noexcept
    {
        if (!total)
        {
            total = bounds;
            return;
        }
        for (std::size_t i = 0; i < 3; ++i)
        {
            total->minimum[i] = std::min(total->minimum[i], bounds.minimum[i]);
            total->maximum[i] = std::max(total->maximum[i], bounds.maximum[i]);
        }
    }

    // 只在离散操作时遍历. 聚焦允许选择隐藏对象, 但不会解除隐藏. 灯或空组使用自己的世界原点.
    static std::optional<Scene::Bounds> FramingBounds(const Scene::Scene &scene,
        std::optional<Scene::EntityHandle> target)
    {
        std::optional<Scene::Bounds> geometry, anchors;
        scene.VisitEntities([&](Scene::EntityHandle entity, const Scene::EntityView &item)
        {
            const auto &properties = item.record.properties;
            if (target ? !scene.ContainsInHierarchy(*target, entity) : !properties.visible)
            {
                return;
            }
            if (item.world.bounds)
            {
                IncludeBounds(geometry, *item.world.bounds);
            }
            else if (target ? *target == entity : properties.light || properties.camera)
            {
                const auto &point = item.world.pose.translation;
                IncludeBounds(anchors, {point, point});
            }
        });
        // 几何与锚点分开合并. 只有整个目标都没有几何时, 才由灯, 相机或所选节点的位置定中心.
        return geometry ? geometry : anchors;
    }

    std::variant<Scene::Pose, Core::BoundedText> FrameViewport(const Scene::Scene &scene,
        const Renderer::View &view, std::optional<Scene::EntityHandle> target, Renderer::ViewExtent canvas)
    {
        if (!canvas.width || !canvas.height)
        {
            return Core::BoundedText("Framing requires a visible viewport with a valid size");
        }
        const auto bounds = FramingBounds(scene, target);
        if (!bounds)
        {
            return Core::BoundedText(target ? "The framing target is no longer available" :
                "Frame All needs visible geometry, a light or a camera");
        }
        const auto &request = view.DocumentRequests();
        auto pose = request.cameraPose;
        if (request.cameraEntityId)
        {
            const auto camera = scene.FindCamera(*request.cameraEntityId);
            if (!camera)
            {
                return Core::BoundedText("The current scene camera is unavailable");
            }
            pose.rotation = camera->pose.rotation;
        }
        const auto world = glm::normalize(Rotation(pose));
        const auto local = glm::conjugate(world);
        const auto projection = view.NavigationCameraProjection();
        const double tanY = std::tan(projection.yfov * 0.5);
        const double tanX = tanY * double(canvas.width) / canvas.height;
        const auto &lo = bounds->minimum;
        const auto &hi = bounds->maximum;
        // 各轴独立求中点, 避免同号大坐标相加溢出. 角点先相对中心平移, 再旋转到相机空间.
        const glm::dvec3 center(std::midpoint(lo[0], hi[0]), std::midpoint(lo[1], hi[1]),
                                std::midpoint(lo[2], hi[2]));
        // 朝向为局部 -Z. 每个角的深度是 distance - offset.z, 两个方向各保留 10% 的半幅余量.
        double distance = lo == hi ? DefaultOrbitDistance : 0.0;
        std::array<glm::dvec3, 8> corners;
        for (std::size_t i = 0; i < corners.size(); ++i)
        {
            const glm::dvec3 point(i & 1 ? hi[0] : lo[0], i & 2 ? hi[1] : lo[1], i & 4 ? hi[2] : lo[2]);
            corners[i] = point;
            const auto offset = local * (point - center);
            const auto depth = std::max({projection.znear * 1.1, std::abs(offset.x) / (0.9 * tanX),
                                         std::abs(offset.y) / (0.9 * tanY)});
            distance = std::max(distance, offset.z + depth);
        }
        const auto eye = center - world * Forward * distance;
        pose.translation = {eye.x, eye.y, eye.z};
        // 大坐标可能吞掉整个退让距离. 用最终可存储的眼点复核居中与留边, 不发布半次相机切换.
        const auto aim = local * (center - eye);
        if (!Scene::IsValidPose(pose) || !(distance <= std::numeric_limits<float>::max()) ||
            !(std::abs(aim.x) <= -aim.z * tanX * 0.001 && std::abs(aim.y) <= -aim.z * tanY * 0.001))
        {
            return Core::BoundedText("Cannot represent the framing position at this scale");
        }
        for (const auto &point : corners)
        {
            const auto offset = local * (point - eye);
            if (!(-offset.z > projection.znear && std::abs(offset.x) < -offset.z * tanX * 0.95 &&
                  std::abs(offset.y) < -offset.z * tanY * 0.95))
            {
                return Core::BoundedText("Cannot fit the target inside the navigation camera");
            }
        }
        return pose;
    }

    // 仅使用在眼前的非退化锚点. 选择不带几何的实体时使用相机光轴上的确定距离.
    static std::array<double, 3> Pivot(const Scene::Scene &scene,
        const std::optional<Scene::EntityHandle> &selection, const Scene::Pose &pose) noexcept
    {
        const glm::dvec3 eye(pose.translation[0], pose.translation[1], pose.translation[2]);
        const auto forward = Rotation(pose) * Forward;
        if (const auto entity = selection ? scene.Get(*selection) : std::nullopt)
        {
            if (const auto &bounds = entity->world.bounds)
            {
                const glm::dvec3 center(std::midpoint(bounds->minimum[0], bounds->maximum[0]),
                    std::midpoint(bounds->minimum[1], bounds->maximum[1]),
                    std::midpoint(bounds->minimum[2], bounds->maximum[2]));
                const auto distance = glm::dot(center - eye, forward);
                if (std::isfinite(distance) && distance > Renderer::NavigationProjection.znear)
                {
                    return {center.x, center.y, center.z};
                }
            }
        }
        const auto center = eye + forward * DefaultOrbitDistance;
        return {center.x, center.y, center.z};
    }

    // 这里只选择手势并固定目标. 原始按下位置的正常图命中和顶层输入归属已由 Session 核对.
    FieldGesture ViewportNavigation::Start(const Scene::Scene &scene, const Renderer::View &view,
        const std::optional<Scene::EntityHandle> &selection, const ViewportRegion &region,
        const Platform::WindowState &window, const Platform::MouseButtonEvent &press) noexcept
    {
        using enum Platform::MouseButton;
        Mode mode;
        if (press.button == Secondary)
        {
            mode = Mode::Fly;
        }
        else if (press.button == Middle)
        {
            mode = Mode::Pan;
        }
        else if (press.button == Primary && (static_cast<unsigned>(press.modifiers) &
                 static_cast<unsigned>(Platform::Modifier::Alt)) != 0)
        {
            mode = Mode::Orbit;
        }
        else
        {
            return {};
        }
        const NavigationTarget target{scene.Id(), view.Id()};
        // 读取当前导航镜头而非固定缺省 FOV, 整个 Pan 手势沿用该比例以保持像素位移尺度一致.
        m_Capture = Capture{target, press.button, mode, region, window.metricsRevision, view.Settings().requestRevision,
                            Pivot(scene, selection, view.DocumentRequests().cameraPose),
                            std::tan(view.NavigationCameraProjection().yfov / 2.0)};
        return {target, {}, true, false};
    }

    // 运动只累加到首次释放. Host 已按焦点和相对模式建立逻辑位移基线.
    FieldGesture ViewportNavigation::Step(const Scene::Scene *scene, const Renderer::View *view,
        const std::optional<ViewportRegion> &region, const Platform::HostFrameInput &input,
        std::span<const Platform::InputEvent> events, bool eligible, double seconds) noexcept
    {
        const auto &capture = *m_Capture;
        if (!eligible || !scene || !view || scene->Id() != capture.target.scene || view->Id() != capture.target.view ||
            view->DocumentRequests().cameraEntityId || region != capture.region ||
            input.window.metricsRevision != capture.metricsRevision ||
            view->Settings().requestRevision != capture.extentRevision ||
            input.state.cursorMode != Platform::CursorMode::Relative)
        {
            Reset();
            return {};
        }
        Platform::LogicalPoint motion;
        bool released = false;
        for (const auto &event : events)
        {
            if (const auto *key = std::get_if<Platform::KeyEvent>(&event);
                key && key->key == Platform::Key::Escape && key->action == Platform::KeyAction::Press)
            {
                Reset();
                return {};
            }
            if (const auto *button = std::get_if<Platform::MouseButtonEvent>(&event);
                button && button->button == capture.button && button->action == Platform::KeyAction::Release)
            {
                released = true;
                break;
            }
            if (const auto *cursor = std::get_if<Platform::CursorPositionEvent>(&event);
                cursor && cursor->mode == Platform::CursorMode::Relative)
            {
                motion.x += cursor->deltaLogical.x;
                motion.y += cursor->deltaLogical.y;
            }
        }
        if (!released && !input.state.MouseState(capture.button).down)
        {
            Reset();
            return {};
        }
        const auto pose = Move(capture, view->DocumentRequests().cameraPose, motion, input.state, seconds, released);
        FieldGesture result{capture.target, pose ? std::optional<FieldValue>(*pose) : std::nullopt, false, released};
        if (released)
        {
            Reset();
        }
        return result;
    }

    // 围绕世界 Y 轴转向, 再绕视线的水平横轴俯仰. 同一增量也用于 Orbit 的眼点偏移.
    static glm::dquat LookTurn(const glm::dquat &rotation, Platform::LogicalPoint motion) noexcept
    {
        constexpr double RadiansPerLogicalPixel = 0.004;
        constexpr double PitchLimit = std::numbers::pi / 2 - 0.01;
        const auto yaw = glm::angleAxis(-motion.x * RadiansPerLogicalPixel, Up);
        const auto turned = yaw * rotation;
        const auto forward = turned * Forward;
        const auto elevation = std::asin(std::clamp(forward.y, -1.0, 1.0));
        const double pitch = std::clamp(-motion.y * RadiansPerLogicalPixel,
            std::min(0.0, -PitchLimit - elevation), std::max(0.0, PitchLimit - elevation));
        auto axis = glm::cross(forward, Up);
        // 接近竖直的保存位姿仍以现有相机右轴作为有效的起始基准.
        axis = glm::dot(axis, axis) > 1.0e-12 ? glm::normalize(axis) : turned * Right;
        return glm::angleAxis(pitch, axis) * yaw;
    }

    // 键盘读取本轮 held, 鼠标只用捕获期间的逻辑位移. 拖动速度与 framebuffer 比例无关.
    std::optional<Scene::Pose> ViewportNavigation::Move(const Capture &capture, const Scene::Pose &current,
        Platform::LogicalPoint motion, const Platform::InputSnapshot &input, double seconds, bool released) noexcept
    {
        if (!std::isfinite(motion.x) || !std::isfinite(motion.y))
        {
            return std::nullopt;
        }
        const bool moved = motion.x != 0 || motion.y != 0;
        const glm::dvec3 original(current.translation[0], current.translation[1], current.translation[2]);
        const glm::dvec3 pivot(capture.pivot[0], capture.pivot[1], capture.pivot[2]);
        auto eye = original;
        auto pose = current;
        auto rotation = Rotation(current);
        if (moved && capture.mode != Mode::Pan)
        {
            const auto turn = LookTurn(rotation, motion);
            rotation = glm::normalize(turn * rotation);
            pose.rotation = {rotation.x, rotation.y, rotation.z, rotation.w};
            if (capture.mode == Mode::Orbit)
            {
                eye = pivot + turn * (eye - pivot);
            }
        }
        if (moved && capture.mode == Mode::Pan)
        {
            // 导航投影填满画布. 用捕获的视场, 逻辑高度和观察深度求世界位移, 不再乘 DPI 或渲染比例.
            const auto &canvas = capture.region.canvas;
            const double depth = glm::dot(pivot - eye, rotation * Forward);
            const double distance = depth > Renderer::NavigationProjection.znear ? depth : DefaultOrbitDistance;
            const auto scale = 2.0 * distance * capture.tanHalfYfov / (canvas[3] - canvas[1]);
            eye += scale * ((rotation * Right) * -motion.x + (rotation * Up) * motion.y);
        }
        if (capture.mode == Mode::Fly && !released)
        {
            // Release 批次不再使用批末 held 推进键盘位移, 避免消费启动按钮释放之后才到达的按键.
            const auto down = [&](Platform::Key key) { return static_cast<int>(input.KeyState(key).down); };
            using Key = Platform::Key;
            const auto step = (rotation * Forward) * static_cast<double>(down(Key::W) - down(Key::S)) +
                              (rotation * Right) * static_cast<double>(down(Key::D) - down(Key::A)) +
                              Up * static_cast<double>(down(Key::E) - down(Key::Q));
            const auto length = glm::length(step);
            if (length > 0)
            {
                constexpr double MoveSpeedMetersPerSecond = 4.0;
                eye += step / length * (std::clamp(seconds, 0.0, 0.1) * MoveSpeedMetersPerSecond);
            }
        }
        pose.translation = {eye.x, eye.y, eye.z};
        return pose != current ? std::optional(pose) : std::nullopt;
    }
}
