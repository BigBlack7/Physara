#include "PreviewPixels.hpp"

/// @file
/// @brief 图像缩小时积分覆盖面积, 放大时在同一线性域内插值. 与模型卡片共享颜色转换, 不共享滤波足迹.

#include <algorithm>
#include <array>
#include <cmath>

namespace Physara::Editor::Detail
{
    // 每轴至少覆盖一个像素宽度. 放大时宽度固定为一, 两个重叠长度正好是线性插值权重.
    struct PreviewFootprint
    {
        double left, right;
        std::uint32_t first, end;

        PreviewFootprint(int index, double scale, std::uint32_t limit) noexcept
        {
            const double center = (index + .5) * scale;
            const double radius = .5 * std::max(1., scale);
            left = std::max(0., center - radius);
            right = std::min(double(limit), center + radius);
            first = static_cast<std::uint32_t>(left);
            end = static_cast<std::uint32_t>(std::ceil(right));
        }

        // 在源边界截短的区间按剩余长度归一化, 常色图放大后四边仍与内部等亮.
        [[nodiscard]] double Weight(std::uint32_t i) const noexcept
        {
            return (std::min(right, i + 1.) - std::max(left, double(i))) / (right - left);
        }
    };

    // 线性合成结束后再量化. UI 的 SRGBA8 采样会把这个字节解码回线性显示域.
    unsigned char DisplayByte(double linear) noexcept
    {
        const double srgb = linear <= .0031308 ? 12.92 * linear : 1.055 * std::pow(linear, 1. / 2.4) - .055;
        return static_cast<unsigned char>(std::clamp(std::lround(srgb * 255), 0L, 255L));
    }

    // 仅颜色用途的 RGB 查此表. 数据通道和覆盖率按字节的归一化值参与运算.
    static const auto LinearColors = []
    {
        std::array<double, 256> result{};
        for (std::size_t i = 0; i < result.size(); ++i)
        {
            const double x = double(i) / 255;
            result[i] = x <= .04045 ? x / 12.92 : std::pow((x + .055) / 1.055, 2.4);
        }
        return result;
    }();

    double PreviewLinear(unsigned char encoded) noexcept
    {
        return LinearColors[encoded];
    }

    using PreviewSum = std::array<double, 4>;

    // 输入域决定如何累计每个样本, 仅在目标像素完成后做背景复合或色调映射.
    template <class Accumulate, class Finish>
    static PreviewPixels Resample(std::uint32_t width, std::uint32_t height, int edge, std::stop_token stop,
                                  Accumulate add, Finish finish)
    {
        PreviewPixels result{width, height};
        // 极窄图的短轴仍需一个采样点, 所以不能用量化后的宽高反推源图比例.
        const auto extent = [&](std::uint32_t side)
        {
            return std::max(1, int(std::lround(double(edge) * side / std::max(width, height))));
        };
        result.width = extent(width);
        result.height = extent(height);
        result.rgba.resize(std::size_t(result.width) * result.height * 4);
        for (int y = 0; y < result.height; ++y)
        {
            if (stop.stop_requested())
            {
                return {};
            }
            const PreviewFootprint rows(y, double(height) / result.height, height);
            for (int x = 0; x < result.width; ++x)
            {
                const PreviewFootprint columns(x, double(width) / result.width, width);
                PreviewSum sum{};
                for (auto j = rows.first; j < rows.end; ++j)
                {
                    const double weight = rows.Weight(j);
                    for (auto i = columns.first; i < columns.end; ++i)
                    {
                        if ((i & 4095u) == 0 && stop.stop_requested())
                        {
                            return {};
                        }
                        add(sum, std::size_t(j) * width + i, columns.Weight(i) * weight);
                    }
                }
                finish(sum, x, y);
                auto *out = result.rgba.data() + (std::size_t(y) * result.width + x) * 4;
                for (int k = 0; k < 3; ++k)
                {
                    out[k] = DisplayByte(sum[k]);
                }
                out[3] = 255;
            }
        }
        return result;
    }

    PreviewPixels FilterPreview(const Asset::Rgba8Image &source, PreviewStyle style, std::stop_token stop)
    {
        const auto pixels = source.Pixels();
        const bool data = style.use == PreviewUse::Data;
        const auto add = [&](PreviewSum &sum, std::size_t index, double weight)
        {
            const auto *pixel = pixels.data() + index * 4;
            // 数据的 A 不表示覆盖率. 颜色按直通 alpha 读入, 只在这次积分中乘覆盖率.
            const double coverage = data || !source.hasSourceAlpha ? weight : weight * pixel[3] / 255;
            for (int k = 0; k < 3; ++k)
            {
                sum[k] += coverage * (data ? pixel[k] / 255. : LinearColors[pixel[k]]);
            }
            sum[3] += coverage;
        };
        // 棋盘格以输出纹素为单位. 已乘覆盖率的 RGB 只需补入未覆盖的背景, 数据模式覆盖率为一.
        const auto finish = [](PreviewSum &sum, int x, int y)
        {
            const double background = ((x / 8 + y / 8) & 1) ? .34 : .13;
            for (int k = 0; k < 3; ++k)
            {
                sum[k] += (1. - sum[3]) * background;
            }
        };
        return Resample(source.width, source.height, style.edge, stop, add, finish);
    }

    PreviewPixels FilterPreview(const Asset::EnvironmentImage &source, PreviewStyle style, std::stop_token stop)
    {
        const auto pixels = source.Pixels();
        // 解码器已去掉 alpha 和负值. 用 double 保留极亮的有限输入, 单位白只作说明.
        const double exposure = std::exp2(.5 * std::clamp(style.halfStops, -24, 24));
        auto result = Resample(source.width, source.height, style.edge, stop,
            [&](PreviewSum &sum, std::size_t index, double weight)
            {
                for (int k = 0; k < 3; ++k)
                {
                    sum[k] += pixels[index * 3 + k] * weight;
                }
            },
            [exposure](PreviewSum &sum, int, int)
            {
                for (int k = 0; k < 3; ++k)
                {
                    const double value = sum[k] * exposure;
                    sum[k] = value / (1. + value);
                }
            });
        result.whiteLuminance = source.whiteLuminance;
        return result;
    }
}
