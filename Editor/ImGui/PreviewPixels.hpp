#pragma once

/// @file
/// @brief 仅生成不透明的 sRGB 显示副本. 不修改资产像素或参与场景曝光.

#include <cstdint>
#include <optional>
#include <stop_token>
#include <vector>

#include <Asset/AssetManager.hpp>

namespace Physara::Editor::Detail
{
    /// @brief 独立图可按颜色或数据解释. Model 使用源场景几何, Panorama 使用环境辐亮度.
    enum class PreviewUse { Color, Data, Panorama, Model };

    struct PreviewStyle
    {
        PreviewUse use = PreviewUse::Color;
        int edge = 64; ///< 物理像素长边, 已按可用区域选择尺寸档.
        int halfStops{}; ///< 仅全景查看使用, 每步 0.5 EV.
        bool operator==(const PreviewStyle &) const = default;
    };

    /// @brief 自持的顶行在前 RGBA8. 上传按 width 和 height 取紧密行, 空 rgba 不可交付.
    /// @note sourceWidth 和 sourceHeight 用于布局. 图像保留滤波前的比例, 模型两者都取方形画布边长.
    struct PreviewPixels
    {
        std::uint32_t sourceWidth{}, sourceHeight{};
        std::optional<float> whiteLuminance;
        int width{}, height{};
        std::vector<unsigned char> rgba;
    };

    /// @brief 将一个 sRGB 颜色字节解码为 [0, 1] 线性分量. 覆盖率和数据通道不使用此转换.
    [[nodiscard]] double PreviewLinear(unsigned char encoded) noexcept;
    /// @brief 将预览合成后的线性 RGB 分量编码为 sRGB 字节, 超出显示范围时限幅.
    /// @pre 输入为已滤波或着色的有限显示值, HDR 由调用者先做高光压缩.
    [[nodiscard]] unsigned char DisplayByte(double linear) noexcept;

    /// @brief 在源空间滤波后合成棋盘底或压缩 HDR. 输入是已校验的不可变像素, 仅在调用期间借用.
    /// @pre edge 是已准入的正像素数, 至多 1024. 普通图像使用 Color 或 Data.
    /// @return 观察到取消时 rgba 为空. 显示缓冲区分配失败由作业边界处理.
    [[nodiscard]] PreviewPixels FilterPreview(const Asset::Rgba8Image &source, PreviewStyle style,
                                              std::stop_token stop);
    /// @brief 以相同尺寸约束处理 Panorama. 独立曝光限于正负 12 EV, 单位白仅作为来源信息返回.
    /// @note 仅借用已校验的线性 RGB. 取消后即使仍有标定信息, 空 rgba 也不能作为可用结果.
    [[nodiscard]] PreviewPixels FilterPreview(const Asset::EnvironmentImage &source, PreviewStyle style,
                                              std::stop_token stop);
}
