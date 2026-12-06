#pragma once

/// @file
/// @brief 本 View 在一张图内的实际显示色生产者. 颜色版本与 Pass 仅在声明它们的图内有效.

#include "../RenderGraph/GraphResources.hpp"

namespace Physara::Renderer::PostProcess
{
    /// @brief 配对一个显示阶段的 Pass 和它写出的纹理版本. 旁路阶段的两个身份均为空.
    struct DisplayPassOutput
    {
        PassId pass;
        TextureId color;
    };

    /// @brief 调色或线性限幅始终有输出. FXAA 和空间缩放按实际阶段返回, 末级是本 View 的显示出口.
    struct DisplayOutput
    {
        DisplayPassOutput transform;
        DisplayPassOutput fxaa;
        DisplayPassOutput scale;
        TextureId lut; ///< 实际被调色阶段读取的图版本, 诊断限幅时为空.

        /// @brief 取物理调色的输出. 后续有滤波时为线性中间色, 直写终点时采样会解码 sRGB.
        /// 诊断限幅的结果通过 transform 取得, 此处返回空版本.
        [[nodiscard]] TextureId GradedColor() const noexcept
        {
            return lut.IsValid() ? transform.color : TextureId{};
        }

        /// @brief 返回显示布局的末级写版本, 供 UI 采样或离屏导出.
        [[nodiscard]] TextureId Color() const noexcept
        {
            if (scale.color.IsValid())
            {
                return scale.color;
            }
            return fxaa.color.IsValid() ? fxaa.color : transform.color;
        }
    };
}
