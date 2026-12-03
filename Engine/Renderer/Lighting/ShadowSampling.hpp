#pragma once

/// @file
/// @brief 把一层阴影规划编码为普通受光及写深度使用的值. 反射历史复用同一编码核对两套质量设置.

#include <cstddef>
#include <cstdint>
#include <optional>

#include <StaticForward/Data.hpp>

namespace Physara::Renderer
{
    struct ShadowLightPlan;
}

namespace Physara::Renderer::Detail
{
    /// @brief 查询使用无偏矩阵, 深度写入用 casterClipZ 替换该矩阵的 [3][2]. 局部灯各面共用组首行原点.
    struct EncodedShadowLayer
    {
        Shader::Generated::StaticForward::ForwardShadowLayer query{};
        float casterClipZ{};
    };

    /// @brief 编码已准入组的一个子视图. 原点或投影超出 GPU 有限范围时返回空.
    /// @pre layer 小于组的 regionCount, edge 为该阴影数组实际采用的 texel 边长.
    [[nodiscard]] std::optional<EncodedShadowLayer> EncodeShadowLayer(const ShadowLightPlan &light,
        std::size_t layer, std::uint32_t edge) noexcept;

    /// @brief 在同一冻结场景和接收位姿下核对灯身份, 有效子视图, 投射物及两条 Shader 路径的交付值.
    /// @pre 两组使用相同的有效边长 edge, 投射物下标来自同一份 SceneFrame.
    /// @return 任一层无法编码时返回 false. 没有投射物的层跳过写深度偏移比较.
    [[nodiscard]] bool SameShadowGroupSampling(const ShadowLightPlan &a, const ShadowLightPlan &b,
                                                std::uint32_t edge) noexcept;
}
