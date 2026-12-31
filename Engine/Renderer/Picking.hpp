#pragma once

/// @file
/// @brief 主视口选取实体和放置模型共用的呈现快照与单像素坐标换算.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

#include "View.hpp"

namespace Physara::Renderer
{
    /// @brief 实际接受的叠加实例. 锚点使用显示像素和本 View 的 Reverse-Z.
    struct PickIcon
    {
        Scene::EntityHandle entity;
        std::array<float, 4> anchor; ///< xy 为稳定显示像素, z 为光栅深度, w 沿用叠加类别与高亮符号.
    };

    /// @brief 会话为一次点击或一个放置位置冻结的请求. 用 id 区分同一映射上的多次操作.
    /// @note 图使用匹配的生产相机解析 uv. 放置读回带回该相机, 原图代和来源票据仍指向输入时的呈现.
    struct PickRequest
    {
        std::uint64_t id;
        std::uint64_t mappingGeneration; ///< 取景失效后退出的会话代. 同取景的新颜色可以接续.
        std::uint64_t imageGeneration; ///< 输入所依据的颜色产物代.
        std::uint64_t sourceTicket; ///< 产生该颜色的提交. 后续复制另有自己的完成票据.
        ViewId view;
        Scene::SceneId scene;
        std::uint64_t contentRevision;
        std::uint64_t requestRevision;
        std::uint64_t cameraRevision;
        std::uint64_t shaderGeneration;
        OpaquePath path;
        ViewLayouts layouts;
        CameraSnapshot camera;
        std::array<double, 2> uv; ///< 相对于有效显示矩形的左上原点坐标, 两轴均在 [0, 1) 内.
        std::vector<PickIcon> icons;
        bool placement{}; ///< 仅读代表深度与覆盖, 不参与选择或图标仲裁.
    };

    /// @brief 非零 uint32 区间内预留全部候选, 避免先加后溢出.
    [[nodiscard]] constexpr bool CanEncodePickIndices(std::size_t geometry, std::size_t icons) noexcept
    {
        constexpr auto maxIndex = std::numeric_limits<std::uint32_t>::max();
        return geometry <= maxIndex && icons <= maxIndex - geometry;
    }

    /// @brief 取景可跨 jitter 和派生裁剪远面. 深度合同仍核对实际近远面及投影类型.
    [[nodiscard]] inline bool SamePickCamera(const CameraSnapshot &left, const CameraSnapshot &right) noexcept
    {
        if (left.entity != right.entity || left.sceneCameraRevision != right.sceneCameraRevision ||
            left.viewFromWorld != right.viewFromWorld || left.cutRevision != right.cutRevision ||
            left.nearPlane != right.nearPlane || left.renderFar != right.renderFar ||
            left.orthographic != right.orthographic)
        {
            return false;
        }
        // 稳定投影的 Z 行含派生的裁剪远面. 取景只比较影响透视除法和屏幕坐标的 X, Y, W 行.
        for (std::size_t column = 0; column < 16; column += 4)
        {
            for (const std::size_t row : {0u, 1u, 3u})
            {
                if (left.stableClipFromView[column + row] != right.stableClipFromView[column + row])
                {
                    return false;
                }
            }
        }
        return true;
    }

    /// @brief 将已命中的稳定 uv 变为左上原点 texel.
    /// @pre uv 属于有效图像, rect 非空且位于已验证的 render extent 中.
    [[nodiscard]] inline std::array<std::uint32_t, 2> PickPixel(const ViewImageRect &rect,
        const std::array<double, 2> &uv, const std::array<double, 2> &jitter) noexcept
    {
        const auto axis = [](std::uint32_t start, std::uint32_t size, double u, double offset)
        {
            const auto sample = std::floor(u * size + offset);
            return start + static_cast<std::uint32_t>(std::clamp(sample, 0.0, double(size - 1)));
        };
        return {axis(rect.x, rect.extent.width, uv[0], jitter[0]),
                axis(rect.y, rect.extent.height, uv[1], jitter[1])};
    }
}
