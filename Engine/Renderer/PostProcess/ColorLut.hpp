#pragma once

/// @file
/// @brief 线性 SDR 显示查表的 CPU 像素与固定二维 atlas 约定.

#include <array>
#include <cstdint>
#include <vector>

namespace Physara::Renderer
{
    struct ColorGradingSettings;
}

namespace Physara::Renderer::PostProcess
{
    inline constexpr std::uint32_t LutEdge = 64;
    inline constexpr std::uint32_t LutTilesPerRow = 8;
    inline constexpr std::uint32_t LutAtlasEdge = LutEdge * LutTilesPerRow;

    using LutTexel = std::array<std::uint16_t, 4>;

    /// @brief 与表节点同源的色彩输入, 按列记录 float 主值及其舍入残差.
    /// 矩阵将 linear Rec.709/D65 转换到白平衡后的 linear Rec.2020.
    struct LutInputTransform
    {
        std::array<std::array<float, 3>, 3> value;
        std::array<std::array<float, 3>, 3> residual;
    };

    /// @brief 显示线性表及其对应的白平衡输入.
    struct BakedColorLut
    {
        std::vector<LutTexel> pixels;
        LutInputTransform inputTransform;
    };

    /// @brief 返回紧密排列的 RGBA16F atlas. 片内向右递增 R, 向下递增 G, B 每 8 个切片换一行.
    /// @pre settings 属于已校验的 View 请求.
    /// @return 自持的显示线性 RGB 和 A 通道求值标记. 节点非有限时像素为空, 分配失败向调用方传播.
    [[nodiscard]] BakedColorLut BakeColorLut(const ColorGradingSettings &settings);
}
