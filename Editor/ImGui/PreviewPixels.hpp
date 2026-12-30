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
    /// @brief 独立图可按颜色或数据解释. Material 只显示模型的基色参考, Panorama 使用环境辐亮度.
    enum class PreviewUse { Color, Data, Panorama, Material };

    struct PreviewStyle
    {
        PreviewUse use = PreviewUse::Color;
        int edge = 64; ///< 物理像素长边, 已按可用区域选择尺寸档.
        int halfStops{}; ///< 仅全景查看使用, 每步 0.5 EV.
        bool operator==(const PreviewStyle &) const = default;
    };

    /// @brief 自持的顶行在前 RGBA8. 画布按源尺寸适配, 上传按滤波后的整数宽高取紧密行.
    struct PreviewPixels
    {
        std::uint32_t sourceWidth{}, sourceHeight{};
        std::optional<float> whiteLuminance;
        int width{}, height{};
        std::vector<unsigned char> rgba;
    };

    /// @brief 在源空间滤波后合成棋盘底或压缩 HDR. 输入是已校验的不可变像素, 仅在调用期间借用.
    /// @pre edge 是已准入的正像素数, 至多 1024. 普通图像使用 Color, Data 或 Material.
    /// @return 观察到取消时 rgba 为空. 显示缓冲区分配失败由作业边界处理.
    [[nodiscard]] PreviewPixels FilterPreview(const Asset::Rgba8Image &source, PreviewStyle style,
                                              std::stop_token stop);
    /// @brief 以相同尺寸约束处理 Panorama. 独立曝光限于正负 12 EV, 单位白仅作为来源信息返回.
    /// @note 仅借用已校验的线性 RGB. 取消后即使仍有标定信息, 空 rgba 也不能作为可用结果.
    [[nodiscard]] PreviewPixels FilterPreview(const Asset::EnvironmentImage &source, PreviewStyle style,
                                              std::stop_token stop);
}
