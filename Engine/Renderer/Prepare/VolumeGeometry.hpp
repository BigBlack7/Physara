#pragma once

/// @file
/// @brief 共享体积 Draw 的实例准入和 View 的保守出口范围, 均由冻结变换与有效厚度推导.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>

#include <glm/geometric.hpp>
#include <glm/mat3x3.hpp>

#include <Asset/ModelAsset.hpp>
#include <Scene/Scene.hpp>

#include "../View.hpp"

namespace Physara::Renderer::Detail
{
    /// @brief double 世界矩阵验证后的列长及其体积限制, 随对象版本缓存.
    struct VolumeTransform
    {
        std::array<float, 3> scale{};
        VolumeFallback fallback{};

        /// @brief 检查未乘纹理的轴向厚度. 采样后的正光程由 Shader 分解指数求值.
        [[nodiscard]] VolumeFallback CheckPath(float thickness) const noexcept
        {
            if (fallback != VolumeFallback::None)
            {
                return fallback;
            }
            const auto [smallest, largest] = std::ranges::minmax(scale);
            constexpr double maximum = double(std::numeric_limits<float>::max()) *
                (1 - 8 * std::numeric_limits<float>::epsilon());
            if (thickness < std::numeric_limits<float>::min() ||
                double(thickness) * smallest < std::numeric_limits<float>::min() ||
                double(thickness) * largest > maximum)
            {
                return VolumeFallback::PathRange;
            }
            return VolumeFallback::None;
        }
    };

    /// @brief 在 double 世界空间检测正交列, 包括各自合法 TRS 组合后产生的剪切.
    [[nodiscard]] inline VolumeTransform EncodeVolumeTransform(const glm::dmat3 &worldLinear) noexcept
    {
        VolumeTransform result;
        glm::dmat3 axes;
        for (glm::length_t axis = 0; axis < 3; ++axis)
        {
            const auto length = glm::length(worldLinear[axis]);
            const auto scale = Asset::NarrowNonnegativeFloat(length);
            if (!scale || *scale < std::numeric_limits<float>::min())
            {
                result.fallback = VolumeFallback::PathRange;
                return result;
            }
            result.scale[axis] = *scale;
            axes[axis] = worldLinear[axis] / length;
        }
        constexpr double tolerance = 8 * std::numeric_limits<float>::epsilon();
        if (std::abs(glm::dot(axes[0], axes[1])) > tolerance ||
            std::abs(glm::dot(axes[0], axes[2])) > tolerance ||
            std::abs(glm::dot(axes[1], axes[2])) > tolerance)
        {
            result.fallback = VolumeFallback::Shear;
        }
        return result;
    }

    /// @brief 可见体积入口逐轴扩张后的世界空间 AABB. View 合并它们以筛选局部灯候选.
    /// 盒内包括图元之间的空隙. 球体相交只说明该灯可能到达出口, 实际出口按片元求得.
    struct VolumeExitBounds
    {
        std::array<double, 3> minimum;
        std::array<double, 3> maximum;

        /// @brief 用线性 G 与单位折射向量分量的上界扩展入口包围盒. 端点向外舍入.
        /// 三个波段各自的方向分量都在 [-1, 1] 内, 一份盒即可筛选能到达任一出口的局部灯.
        [[nodiscard]] static VolumeExitBounds FromEntrance(const Scene::Bounds &entrance,
            const VolumeTransform &volume, float thickness) noexcept
        {
            VolumeExitBounds bounds;
            constexpr double rounding = 1 + 8 * std::numeric_limits<float>::epsilon();
            for (std::size_t axis = 0; axis < bounds.minimum.size(); ++axis)
            {
                const double reach = double(thickness) * volume.scale[axis] * rounding;
                bounds.minimum[axis] = std::nextafter(entrance.minimum[axis] - reach,
                                                     -std::numeric_limits<double>::infinity());
                bounds.maximum[axis] = std::nextafter(entrance.maximum[axis] + reach,
                                                     std::numeric_limits<double>::infinity());
            }
            return bounds;
        }

        /// @brief 合并另一个可见图元的保守出口范围.
        void Include(const VolumeExitBounds &other) noexcept
        {
            for (std::size_t axis = 0; axis < minimum.size(); ++axis)
            {
                minimum[axis] = std::min(minimum[axis], other.minimum[axis]);
                maximum[axis] = std::max(maximum[axis], other.maximum[axis]);
            }
        }

        /// @brief 按影响球与出口盒的最近距离筛选候选. 聚光影图随后用其有限外锥检查接收范围.
        [[nodiscard]] bool Reaches(const std::array<double, 3> &position, double radius) const noexcept
        {
            std::array<double, 3> separation;
            for (std::size_t axis = 0; axis < separation.size(); ++axis)
            {
                separation[axis] = position[axis] - std::clamp(position[axis], minimum[axis], maximum[axis]);
            }
            constexpr double rounding = 1 + 8 * std::numeric_limits<double>::epsilon();
            return std::hypot(separation[0], separation[1], separation[2]) <= radius * rounding;
        }

        bool operator==(const VolumeExitBounds &) const = default;
    };
}
