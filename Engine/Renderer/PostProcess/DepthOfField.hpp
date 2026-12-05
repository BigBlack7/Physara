#pragma once

/// @file
/// @brief 透视薄透镜参数和每 View 的有界 HDR 景深子图.
/// 镜头输入可来自时域前合成或稳定 TAA. 代表性深度和几何覆盖始终来自本帧的采样栅格.

#include <array>
#include <cassert>
#include <initializer_list>
#include <optional>
#include <string_view>

#include <DepthOfField/Data.hpp>

#include "../../Shader/ProductVariants.hpp"
#include "../View.hpp"

namespace Physara::Renderer::PostProcess
{
    using DepthOfFieldControls = Shader::Generated::DepthOfField::DepthOfFieldControls;

    /// @brief 与生成 ABI 对应的纹理槽. Result 是图内的只写出口.
    enum class DepthOfFieldImage : std::uint8_t
    {
        Hdr, Depth, Coverage, Coc, Near, Far, Layers, Tiles, GatherDepth, Result, Count
    };

    inline constexpr std::array<std::string_view, std::size_t(DepthOfFieldImage::Result)> DepthOfFieldTextureNames{
        "sourceHdr", "sourceDepth", "coverageHdr", "cocDepth", "nearColor", "farColor", "layerData",
        "tileRanges", "gatherDepth"};

    /// @brief 前三级以有效渲染矩形左上角为原点. 最终 Canvas 使用整张源画布的坐标.
    enum class DepthOfFieldGrid : std::uint8_t { RenderRect, Half, Tiles, Canvas };

    /// @brief targets 中的位置对应片元输出 location, UNKNOWN 结束该阶段的附件列表.
    struct DepthOfFieldTarget
    {
        DepthOfFieldImage image{};
        RHI::Format format = RHI::Format::UNKNOWN;
    };

    /// @brief 同一配方约束包反射、原生 Pipeline、图读写和附件预算.
    struct DepthOfFieldPhase
    {
        Shader::ProductShader role;
        const char *name;
        DepthOfFieldGrid grid;
        std::uint32_t sampled;
        std::array<DepthOfFieldTarget, 3> targets;

        [[nodiscard]] constexpr bool Reads(std::uint32_t slot) const noexcept { return (sampled & (1u << slot)) != 0; }
    };

    /// @brief 将该阶段读取的 ABI 纹理槽编码为位集, 供反射校验和图读声明共用.
    [[nodiscard]] constexpr std::uint32_t DepthOfFieldReads(std::initializer_list<DepthOfFieldImage> images) noexcept
    {
        std::uint32_t mask = 0;
        for (const auto image : images)
        {
            mask |= 1u << std::uint32_t(image);
        }
        return mask;
    }

    inline constexpr auto DepthOfFieldPhases = []
    {
        using enum DepthOfFieldGrid;
        using I = DepthOfFieldImage;
        using P = Shader::ProductShader;
        using enum RHI::Format;
        return std::array{
            DepthOfFieldPhase{P::DepthOfFieldCoc, "DoF CoC", RenderRect, DepthOfFieldReads({I::Depth, I::Coverage}),
                {{{I::Coc, RG32_FLOAT}}}},
            DepthOfFieldPhase{P::DepthOfFieldLayers, "DoF layers", Half, DepthOfFieldReads({I::Hdr, I::Coc}),
                {{{I::Near, RGBA16_FLOAT}, {I::Far, RGBA16_FLOAT}, {I::Layers, RGBA32_FLOAT}}}},
            DepthOfFieldPhase{P::DepthOfFieldTiles, "DoF tile ranges", Tiles, DepthOfFieldReads({I::Layers}),
                {{{I::Tiles, RG32_FLOAT}}}},
            DepthOfFieldPhase{P::DepthOfFieldDilate, "DoF dilated tile ranges", Tiles, DepthOfFieldReads({I::Tiles}),
                {{{I::Tiles, RG32_FLOAT}}}},
            DepthOfFieldPhase{P::DepthOfFieldGather, "DoF gather", Half,
                DepthOfFieldReads({I::Near, I::Far, I::Layers, I::Tiles}),
                {{{I::Near, RGBA16_FLOAT}, {I::Far, RGBA16_FLOAT}, {I::GatherDepth, RG32_FLOAT}}}},
            DepthOfFieldPhase{P::DepthOfFieldComposite, "DoF composite", Canvas,
                DepthOfFieldReads({I::Hdr, I::Coverage, I::Coc, I::Near, I::Far, I::GatherDepth}),
                {{{I::Result, RGBA16_FLOAT}}}}};
    }();

    /// @brief 按产品目录中的连续景深角色查对应阶段. 配方表依照同一顺序排列.
    [[nodiscard]] inline const DepthOfFieldPhase &DepthOfFieldPhaseFor(Shader::ProductShader role) noexcept
    {
        assert(Shader::IsDepthOfField(role));
        return DepthOfFieldPhases[std::size_t(role) - std::size_t(DepthOfFieldPhases.front().role)];
    }

    using DepthOfFieldPipelines = std::array<RHI::GraphicsPipeline *, DepthOfFieldPhases.size()>;

    /// @brief 同一张图的镜头颜色与其写入 Pass. 显示阶段读颜色, 提交确认检查该 Pass 的存活性.
    struct DepthOfFieldOutput
    {
        TextureId color;
        PassId pass; ///< 实际写出显示 HDR 的合成阶段.
    };

    /// @brief 从渲染投影准备在 D32 上求有符号纵向渲染像素半径的参数.
    /// @param layouts 生产颜色、深度的渲染画布和同一 View 的显示布局, 矩形均已验证为非空.
    /// @param stableColor 镜头输入来自稳定 TAA 栅格时才将色中心映射到当前合成样点.
    /// @pre 已确认透视相机具有有效焦距且对焦距离大于焦距.
    /// @return raw 焦点和斜率可表示且焦点编码误差通过像素容差检查时交付参数, 否则请求方报告 InputRange.
    [[nodiscard]] std::optional<DepthOfFieldControls> PrepareDepthOfFieldControls(
        const CameraSnapshot &camera, const ViewLayouts &layouts, bool stableColor) noexcept;

    /// @brief 已准入渲染布局下的全部景深逻辑附件字节, 与实际中间级别和产物格式对应.
    [[nodiscard]] std::uint64_t DepthOfFieldAttachmentBytes(const ViewImageLayout &layout) noexcept;

    /// @brief 声明当前 View 的空间子图, 只读取镜头输入和本笔合成深度及覆盖.
    /// @pre Pipeline 已完整准备, controls 和 Pipeline 寿命由帧槽持有. 图尝试失败时整体丢弃其上传.
    /// @note 返回的纹理与 Pass 只在本图有效. 上传回调借用 controls 的字节直至录制结束.
    [[nodiscard]] GraphResult<DepthOfFieldOutput> DeclareDepthOfField(RenderGraph &graph,
        std::vector<GraphUpload> &uploads, TextureId color, TextureId depth, TextureId coverage,
        const ViewImageLayout &layout, const DepthOfFieldControls &controls, const DepthOfFieldPipelines &pipelines);
}
