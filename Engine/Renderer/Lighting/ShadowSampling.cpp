#include "ShadowSampling.hpp"

/// @file
/// @brief 交付方向光级联及局部灯各面的查询行和写入偏移. CPU 拟合保持双精度, 只在交付边界舍入.

#include <algorithm>
#include <array>
#include <cassert>
#include <variant>

#include "PunctualLights.hpp"
#include "ShadowPlan.hpp"

namespace Physara::Renderer::Detail
{
    // XY 按投影半宽归一, Z 按深度范围归一. 原点另用三段位置交付, 此矩阵只变换相对原点的坐标.
    static bool StoreCascadeClip(StaticAbi::ForwardShadowLayer &row,
                                 const DirectionalShadowProjection &projection) noexcept
    {
        const double xyScale = 1.0 / projection.halfExtent;
        const double zScale = 1.0 / projection.depthRange;
        for (std::size_t column = 0; column < 3; ++column)
        {
            const std::array values{projection.axes[0][column] * xyScale, projection.axes[1][column] * xyScale,
                                    projection.axes[2][column] * zScale};
            std::array<float, 3> encoded;
            if (!StoreGpuVector(encoded, values))
            {
                return false;
            }
            std::ranges::copy(encoded, row.clipFromOrigin[column].value.begin());
        }
        row.clipFromOrigin[3].value[3] = 1.f;
        return true;
    }

    std::optional<EncodedShadowLayer> EncodeShadowLayer(const ShadowLightPlan &light,
        std::size_t layer, std::uint32_t edge) noexcept
    {
        assert(layer < light.regionCount && edge);
        EncodedShadowLayer result;
        auto &row = result.query;
        // Shader 先从组首读取层数和灯型, 再用组内下标取各层投影. 其余行保留各自需要的字段.
        if (layer == 0)
        {
            row.count = light.regionCount;
        }
        if (const auto *plan = std::get_if<DirectionalShadowPlan>(&light.views))
        {
            const auto &cascade = plan->cascades[layer];
            const auto &projection = cascade.projection;
            if (!StoreGpuPosition(row.originHigh, row.originLow, row.originResidual, projection.origin) ||
                !StoreCascadeClip(row, projection))
            {
                return std::nullopt;
            }
            if (layer == 0)
            {
                row.nearDepth = plan->nearDepth;
                std::ranges::transform(projection.axes[2], row.lightDirection.begin(),
                    [](double value) { return static_cast<float>(-value); });
            }
            const double texel = projection.halfExtent * (2.0 / edge);
            row.worldTexel = static_cast<float>(texel);
            row.farDepth = cascade.farDepth;
            row.transition = cascade.transition;
            result.casterClipZ =
                static_cast<float>(texel * ShadowDepthConvention::CasterBiasTexels / projection.depthRange);
        }
        else
        {
            const auto &local = std::get<LocalShadowPlan>(light.views);
            if (layer == 0)
            {
                const auto &volume = local.volume;
                static_assert(std::uint32_t(Asset::ModelLightKind::Directional) == 0 &&
                              std::uint32_t(Asset::ModelLightKind::Point) == 1 &&
                              std::uint32_t(Asset::ModelLightKind::Spot) == 2);
                const auto kind = volume.outerCone > 0 ? Asset::ModelLightKind::Spot : Asset::ModelLightKind::Point;
                row.kind = static_cast<std::uint32_t>(kind);
                if (!StoreGpuPosition(row.originHigh, row.originLow, row.originResidual, volume.position))
                {
                    return std::nullopt;
                }
                row.nearDepth = static_cast<float>(volume.nearPlane);
                row.farPlane = static_cast<float>(volume.farPlane);
                row.receiverOffsetRatio = local.receiverOffsetRatio;
            }
            const auto &projection = local.projections[layer];
            for (std::size_t column = 0; column < projection.clipFromLight.size(); ++column)
            {
                row.clipFromOrigin[column].value = projection.clipFromLight[column];
            }
            result.casterClipZ = projection.casterClipZ;
        }
        return result;
    }

    // 按生成行的数值字段比较. 原点三段均参与定位, 布局填充字节不表示采样差异.
    static bool SameShadowQuery(const StaticAbi::ForwardShadowLayer &a, const StaticAbi::ForwardShadowLayer &b) noexcept
    {
        const auto column = &StaticAbi::ForwardShadowLayer::ClipFromOriginColumn::value;
        return a.count == b.count && a.kind == b.kind && a.nearDepth == b.nearDepth && a.farPlane == b.farPlane &&
            a.farDepth == b.farDepth && a.transition == b.transition && a.worldTexel == b.worldTexel &&
            a.lightDirection == b.lightDirection && a.receiverOffsetRatio == b.receiverOffsetRatio &&
            a.originHigh == b.originHigh && a.originLow == b.originLow && a.originResidual == b.originResidual &&
            std::ranges::equal(a.clipFromOrigin, b.clipFromOrigin, {}, column, column);
    }

    bool SameShadowGroupSampling(const ShadowLightPlan &a, const ShadowLightPlan &b, std::uint32_t edge) noexcept
    {
        if (a.light != b.light || a.regionCount != b.regionCount)
        {
            return false;
        }
        // 局部组的各面共享投射物列表, 方向光则逐级筛选.
        const bool perCascade = std::holds_alternative<DirectionalShadowPlan>(a.views);
        for (std::size_t i = 0; i < a.regionCount; ++i)
        {
            const auto casters = a.Casters(i);
            if (a.regions[i].subview != b.regions[i].subview ||
                ((i == 0 || perCascade) && !std::ranges::equal(casters, b.Casters(i))))
            {
                return false;
            }
            const auto left = EncodeShadowLayer(a, i, edge);
            const auto right = EncodeShadowLayer(b, i, edge);
            // 空层只清深度, 有投射物的层还要核对实际写入矩阵使用的齐次 Z.
            if (!left || !right || !SameShadowQuery(left->query, right->query) ||
                (!casters.empty() && left->casterClipZ != right->casterClipZ))
            {
                return false;
            }
        }
        return true;
    }
}
