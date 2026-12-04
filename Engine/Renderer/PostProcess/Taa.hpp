#pragma once

/// @file
/// @brief 稳定 HDR 的采样参数和图声明. View 管理成功历史, 本模块仅消费已获准的配对.

#include <Taa/Data.hpp>

#include "../View.hpp"

namespace Physara::Renderer::PostProcess
{
    using TaaControls = Shader::Generated::Taa::TaaControls;
    inline constexpr RHI::Format TaaHdrFormat = RHI::Format::RGBA16_FLOAT;
    inline constexpr RHI::Format TaaValidityFormat = RHI::Format::R8_UINT;
    inline constexpr TextureRange TaaDepthRange{.aspect = TextureAspect::Depth};

    /// @brief 以实际渲染矩形和相机采样偏移编码当前重建.
    [[nodiscard]] TaaControls PrepareTaaControls(const CameraSnapshot &camera, ViewImageRect rect) noexcept;

    /// @brief 为同一有效矩形编码从当前局部 UV 和 raw D32 到前次稳定 clip 的变换.
    /// @pre 历史准入已匹配两帧的投影类型和近远面. 深度误差估计沿用这组投影参数, 单位为前帧 raw D32.
    /// @return 成功时可选择有历史的程序. 失败时仅当前重建所需的权重和矩形仍可使用.
    [[nodiscard]] bool AddTaaReprojection(TaaControls &controls, const CameraSnapshot &camera,
                                         const CameraSnapshot &previous) noexcept;

    /// @brief 两项同一解析 Pass 的图出口. raw 深度继续借用实际合成对.
    struct TaaOutput
    {
        TextureId color, validity;
        PassId pass;
    };

    /// @brief 采样初始化过的时域前颜色, 仅当 history 非空时导入前次完整配对.
    /// @pre pipeline 匹配可选 history 和 reactive. 控制值由本次图的上传回调持有.
    /// @note 两个返回的纹理 ID 仅对本图有效. Runtime 在成功提交时用合成深度补全下一帧的配对.
    [[nodiscard]] GraphResult<TaaOutput> DeclareTaa(RenderGraph &graph, std::vector<GraphUpload> &uploads,
        ViewExtent extent, TextureId color, TextureId depth, TextureId reactive, const TaaHistory *history,
        const TaaControls &controls, RHI::GraphicsPipeline &pipeline);
}
