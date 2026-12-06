#include "ColorLut.hpp"

/// @file
/// @brief 在 CPU 生成设备共享的 ColorGrading 节点, 保持场景曝光作为 LUT 的输入.

#include <algorithm>
#include <cmath>
#include <span>

#include <FilamentDisplay.hpp>
#include <glm/common.hpp>
#include <glm/gtc/packing.hpp>
#include <glm/vector_relational.hpp>

#include "../View.hpp"

namespace Physara::Renderer::PostProcess
{
    /// @brief 对均匀 LogC 网格求逆, 同一坐标系用于节点烘焙和单元内精度检查.
    static float ShaperInput(double gridIndex) noexcept
    {
        constexpr double A = 5.555556;
        constexpr double B = 0.047996;
        constexpr double C = 0.244161;
        constexpr double D = 0.386036;
        const double black = C * std::log10(B) + D;
        const double encoded = std::lerp(black, 1.0, gridIndex / (LutEdge - 1));
        return static_cast<float>((std::pow(10.0, (encoded - D) / C) - B) / A);
    }

    /// @brief 将 RGB 网格节点定位到对应 B 片的像素. 相邻 B 片可能位于不同 atlas 行.
    static constexpr std::size_t LutOffset(std::uint32_t r, std::uint32_t g, std::uint32_t b) noexcept
    {
        return (b / LutTilesPerRow * LutEdge + g) * LutAtlasEdge + b % LutTilesPerRow * LutEdge + r;
    }

    /// @brief 用半精度存储值比较单元中心和六个面中心, 为采样与存储误差预留余量.
    static bool NeedsCellRefinement(const FilamentDisplay::SdrGrade &grade,
        const std::array<LutTexel *, 8> &corners, glm::vec3 lower, glm::vec3 center, glm::vec3 upper) noexcept
    {
        constexpr float MaxProbeError = 0.005f;
        const auto differs = [&](glm::vec3 input, glm::vec3 interpolated)
        {
            const auto [rgb, refine] = grade.Evaluate(input);
            return refine || glm::any(glm::greaterThan(glm::abs(rgb - interpolated), glm::vec3(MaxProbeError)));
        };
        std::array<glm::vec3, 8> colors;
        glm::vec3 sum(0.0f);
        for (std::size_t i = 0; i < corners.size(); ++i)
        {
            const auto &texel = *corners[i];
            colors[i] = {glm::unpackHalf1x16(texel[0]), glm::unpackHalf1x16(texel[1]),
                         glm::unpackHalf1x16(texel[2])};
            sum += colors[i];
        }
        if (differs(center, sum * 0.125f))
        {
            return true;
        }
        // 各面只插值面上的四个节点. 边界像素也可能跨过节点之间的非线性变化.
        for (int axis = 0; axis < 3; ++axis)
        {
            glm::vec3 lowerSum(0.0f);
            for (std::size_t i = 0; i < colors.size(); ++i)
            {
                if ((i & (std::size_t{1} << axis)) == 0)
                {
                    lowerSum += colors[i];
                }
            }
            auto face = center;
            face[axis] = lower[axis];
            if (differs(face, lowerSum * 0.25f))
            {
                return true;
            }
            face[axis] = upper[axis];
            if (differs(face, (sum - lowerSum) * 0.25f))
            {
                return true;
            }
        }
        return false;
    }

    /// @brief 为需要复算的单元标记全部角点, 使共享面和上端点也能选择同一固定求值.
    static void MarkRefinedCells(std::span<LutTexel> pixels, const std::array<float, LutEdge> &nodes,
                                 const FilamentDisplay::SdrGrade &grade)
    {
        std::array<float, LutEdge - 1> centers;
        for (std::size_t i = 0; i < centers.size(); ++i)
        {
            centers[i] = ShaperInput(double(i) + 0.5);
        }
        const auto marked = glm::packHalf1x16(1.0f);
        for (std::uint32_t b = 0; b < centers.size(); ++b)
        {
            for (std::uint32_t g = 0; g < centers.size(); ++g)
            {
                for (std::uint32_t r = 0; r < centers.size(); ++r)
                {
                    std::array<LutTexel *, 8> corners;
                    for (std::uint32_t i = 0; i < corners.size(); ++i)
                    {
                        corners[i] = &pixels[LutOffset(r + (i & 1u), g + ((i >> 1) & 1u), b + (i >> 2))];
                    }
                    if (std::ranges::all_of(corners, [](const LutTexel *texel) { return (*texel)[3] != 0; }))
                    {
                        continue;
                    }
                    const glm::vec3 lower{nodes[r], nodes[g], nodes[b]};
                    const glm::vec3 center{centers[r], centers[g], centers[b]};
                    const glm::vec3 upper{nodes[r + 1], nodes[g + 1], nodes[b + 1]};
                    if (NeedsCellRefinement(grade, corners, lower, center, upper))
                    {
                        for (auto *texel : corners)
                        {
                            (*texel)[3] = marked;
                        }
                    }
                }
            }
        }
    }

    BakedColorLut BakeColorLut(const ColorGradingSettings &settings)
    {
        // 请求以 double 烘焙. Shader 所用矩阵和表的节点取自同一个白平衡变换.
        const FilamentDisplay::SdrGrade grade(settings.temperature, settings.tint, settings.contrast, settings.saturation);
        const bool custom = settings != ColorGradingSettings{};
        // 首节点严格为零, 末节点覆盖约 58.8566 的预曝光输入.
        std::array<float, LutEdge> nodes{};
        for (std::size_t i = 1; i < nodes.size(); ++i)
        {
            nodes[i] = ShaperInput(double(i));
        }
        BakedColorLut lut;
        const auto &matrix = grade.InputTransform();
        for (int column = 0; column < 3; ++column)
        {
            for (int row = 0; row < 3; ++row)
            {
                const double value = matrix[column][row];
                const auto rounded = static_cast<float>(value);
                lut.inputTransform.value[column][row] = rounded;
                lut.inputTransform.residual[column][row] = static_cast<float>(value - double(rounded));
            }
        }
        lut.pixels.resize(std::size_t(LutAtlasEdge) * LutAtlasEdge);
        for (std::uint32_t b = 0; b < LutEdge; ++b)
        {
            for (std::uint32_t g = 0; g < LutEdge; ++g)
            {
                for (std::uint32_t r = 0; r < LutEdge; ++r)
                {
                    const auto [rgb, refine] = grade.Evaluate({nodes[r], nodes[g], nodes[b]});
                    if (!std::isfinite(rgb.r) || !std::isfinite(rgb.g) || !std::isfinite(rgb.b))
                    {
                        return {};
                    }
                    // A 先记录节点自身的非线性风险, 单元精度检查可继续标记其相邻节点.
                    lut.pixels[LutOffset(r, g, b)] = {
                        glm::packHalf1x16(rgb.r), glm::packHalf1x16(rgb.g), glm::packHalf1x16(rgb.b),
                        glm::packHalf1x16(custom && refine ? 1.0f : 0.0f)};
                }
            }
        }
        if (custom)
        {
            MarkRefinedCells(lut.pixels, nodes, grade);
        }
        return lut;
    }
}
