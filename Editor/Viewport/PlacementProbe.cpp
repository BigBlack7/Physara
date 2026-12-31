#include "PlacementProbe.hpp"

/// @file
/// @brief 将合成覆盖和深度还原为实例根位置. 与窗口显示使用同一左上原点和稳定投影.

#include <bit>
#include <cmath>

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace Physara::Editor::Detail
{
    void PlacementProbe::Reject(std::string_view reason) noexcept
    {
        point.reset();
        error.emplace(reason);
    }

    void PlacementProbe::Resolve(const Renderer::PickRequest &sample, std::uint32_t value) noexcept
    {
        const auto &camera = sample.camera;
        glm::dvec4 world;
        ground = value == 0xffffffffu;
        if (ground)
        {
            // 背景没有表面像素中心可用. 沿指针的稳定射线求世界 y=0, 再按生产投影检查深度范围.
            const auto ray = camera.RayAt(sample.uv[0], sample.uv[1]);
            if (!ray || std::abs(ray->direction[1]) < 1e-6)
            {
                return Reject("No reliable ground intersection");
            }
            // 网格的可靠距离从近面起算. RayAt 的正交起点已在近面, 透视起点在眼点,
            // 近面视深须按这条射线沿前向轴的分量换成斜距. 不改变其它射线消费者的起点.
            auto origin = glm::make_vec3(ray->origin.data());
            const auto direction = glm::make_vec3(ray->direction.data());
            if (!camera.orthographic)
            {
                const auto forward = -glm::make_vec3(camera.worldFromView.data() + 8);
                origin += direction * (camera.nearPlane / glm::dot(direction, forward));
            }
            const auto distance = -origin.y / direction.y;
            const auto intersection = origin + distance * direction;
            world = glm::dvec4(intersection.x, 0.0, intersection.z, 1.0);
            const auto view = glm::make_mat4(camera.viewFromWorld.data()) * world;
            const auto clip = glm::make_mat4(camera.renderClipFromView.data()) * view;
            if (!(distance >= 0 && distance < 1000 && clip.w > 0 && clip.z >= 0 && clip.z <= clip.w))
            {
                return Reject("Ground outside the usable view");
            }
        }
        else
        {
            // 有覆盖的有限远面允许深度零. 取样程序的非法标志 0xfffffffe 按浮点解释为 NaN, 也在此拒绝.
            const auto z = std::bit_cast<float>(value);
            if (!(z >= 0 && z <= 1))
            {
                return Reject("Invalid placement depth");
            }
            const auto &rect = sample.layouts.render.rect;
            // 复算图内实际读取的整数位置. 像素中心相对有效矩形, 逆渲染投影已经包含抖动修正.
            const auto pixel = Renderer::PickPixel(rect, sample.uv, camera.jitterPixels);
            const double x = 2.0 * (pixel[0] - rect.x + .5) / rect.extent.width - 1;
            const double y = 1 - 2.0 * (pixel[1] - rect.y + .5) / rect.extent.height;
            const auto view = glm::make_mat4(camera.viewFromRenderClip.data()) * glm::dvec4(x, y, z, 1);
            if (!(view.w > 0))
            {
                return Reject("No finite surface at this point");
            }
            world = glm::make_mat4(camera.worldFromView.data()) * (view / view.w);
        }
        // 提示标在世界点的稳定投影上. 画布留边和逻辑缩放由面板按当前布局补回.
        const auto stable = glm::make_mat4(camera.stableClipFromView.data()) *
            (glm::make_mat4(camera.viewFromWorld.data()) * world);
        marker = {.5 + .5 * stable.x / stable.w, .5 - .5 * stable.y / stable.w};
        if (!(stable.w > 0 && std::isfinite(world.x) && std::isfinite(world.y) && std::isfinite(world.z) &&
              marker[0] >= 0 && marker[0] < 1 && marker[1] >= 0 && marker[1] < 1))
        {
            return Reject("Placement point outside the image");
        }
        point = {world.x, world.y, world.z};
    }
}
