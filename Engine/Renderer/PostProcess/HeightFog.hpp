#pragma once

/// @file
/// @brief 从同一合成对声明时域前雾颜色. 常量和程序身份随帧槽保有至该图结束.

#include <optional>

#include <HeightFog/Data.hpp>

#include "../View.hpp"

namespace Physara::Renderer::PostProcess
{
    using HeightFogControls = Shader::Generated::HeightFog::HeightFogControls;

    /// @brief 雾后全画布 HDR 的存储格式, 供图声明与单 View 附件准入共用.
    inline constexpr RHI::Format HeightFogFormat = RHI::Format::RGBA16_FLOAT;

    /// @brief 按实际渲染投影编码常量. 所属 Scene 已验证介质, 调用方已排除零消光.
    /// 高度衰减生效时, 将眼点或正交矩形中心近面的相对基准面高度以米拆为高位和余量.
    /// 两类投影均拆分竖直基向量和最大雾程. 正交编码横向高度步长及近远面跨度.
    /// 透视拆分齐次视线的 XY 系数及深度倒数的尺度与偏置, 供片元补偿求方向和覆盖行程.
    /// 派生值超过本 profile 的 GPU 表示范围时返回空, 由该 View 交付无雾结果及原因.
    /// @param rect 本次合成色与 D32 共用的非空渲染矩形. 宽高决定投影步长, 起点用于定位片元.
    [[nodiscard]] std::optional<HeightFogControls> PrepareHeightFogControls(const Scene::HeightFogMedium &medium,
        const CameraSnapshot &camera, ViewImageRect rect) noexcept;

    /// @brief 读取同一栅格的透明后色及代表性 D32, 写独立的全画布 HDR.
    /// @param extent 合成色和深度的整张画布尺寸. 有效像素矩形已编码在 controls 中.
    /// @pre 图 ID 属于 graph. 上传回调借用 controls 的字节, 帧槽须保持其地址和值稳定至记录结束.
    /// @return 本次图的只读颜色版本. 声明失败时调用方一并丢弃该图及其部分上传账单.
    [[nodiscard]] GraphResult<TextureId> DeclareHeightFog(RenderGraph &graph, std::vector<GraphUpload> &uploads,
        TextureId color, TextureId depth, ViewExtent extent, const HeightFogControls &controls,
        RHI::GraphicsPipeline &pipeline);
}
