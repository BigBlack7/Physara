#include "HeightFog.hpp"

/// @file
/// @brief 将米制指数介质与生产相机一起编码, 由一个声明式全屏 Pass 应用于透明后工作色.

#include <array>
#include <cassert>
#include <cmath>
#include <limits>
#include <span>

namespace Physara::Renderer::PostProcess
{
    /// @brief 将已知可窄化的双精度值拆为 FP32 主值及编码余量.
    static std::array<float, 2> SplitFloat(double value) noexcept
    {
        const auto high = static_cast<float>(value);
        return {high, static_cast<float>(value - high)};
    }

    std::optional<HeightFogControls> PrepareHeightFogControls(const Scene::HeightFogMedium &medium,
        const CameraSnapshot &camera, ViewImageRect rect) noexcept
    {
        assert(medium.densityPerMeter > 0);
        constexpr double floatLimit = std::numeric_limits<float>::max();
        HeightFogControls result{};
        const auto &inverse = camera.viewFromRenderClip;
        for (const auto coefficient : inverse)
        {
            if (!(std::abs(coefficient) <= floatLimit))
            {
                return std::nullopt;
            }
        }
        const auto falloff = medium.heightFalloffPerMeter;
        // 列主序矩阵的 Y 行给出视空间各轴在世界竖直方向的分量.
        const std::array worldUp{camera.worldFromView[1], camera.worldFromView[5], camera.worldFromView[9]};
        for (std::size_t axis = 0; axis < worldUp.size(); ++axis)
        {
            const auto [high, low] = SplitFloat(worldUp[axis]);
            result.worldUpAndLogBaseDensity[axis] = high;
            result.worldUpLow[axis] = low;
        }
        // 在双精度中把实际逆投影的横纵尺度换算为每半像素的步长.
        const auto stepX = inverse[0] / rect.extent.width;
        const auto stepY = -inverse[5] / rect.extent.height;
        // 透视取眼点, 正交取渲染矩形中心的近面高度, 包括实际逆投影的 XY 偏移.
        if (falloff > 0)
        {
            auto referenceHeight = camera.worldFromView[13] - medium.baseHeightMeters;
            if (camera.orthographic)
            {
                referenceHeight = std::fma(-camera.nearPlane, worldUp[2], referenceHeight);
                referenceHeight = std::fma(inverse[12], worldUp[0], referenceHeight);
                referenceHeight = std::fma(inverse[13], worldUp[1], referenceHeight);
                result.orthoHeightStepX = SplitFloat(worldUp[0] * stepX);
                result.orthoHeightStepY = SplitFloat(worldUp[1] * stepY);
            }
            if (!(std::abs(referenceHeight) <= floatLimit))
            {
                return std::nullopt;
            }
            result.referenceHeight = SplitFloat(referenceHeight);
        }
        if (camera.orthographic)
        {
            result.orthoSpan = SplitFloat(inverse[10]);
        }
        else
        {
            // 透视齐次分子在视空间 Z = -1. 其 W 由 D32 乘尺度加偏置得到, 表示正向视深的倒数.
            result.rayStepX = SplitFloat(stepX);
            result.rayStepY = SplitFloat(stepY);
            result.rayCenterX = SplitFloat(inverse[12]);
            result.rayCenterY = SplitFloat(inverse[13]);
            result.inverseDepthScale = SplitFloat(inverse[11]);
            result.inverseDepthBias = SplitFloat(inverse[15]);
        }
        // 基准消光独立编码. 片元在端点高度抵消之后再应用密度指数.
        result.worldUpAndLogBaseDensity[3] = static_cast<float>(std::log(medium.densityPerMeter));
        // 先保存曝光后的散射对数, 使薄雾权重可在进入半精度前恢复实际亮度.
        const auto logExposure = std::log(static_cast<double>(camera.exposure.preExposure));
        for (std::size_t channel = 0; channel < medium.scatterRadiance.size(); ++channel)
        {
            const auto radiance = medium.scatterRadiance[channel];
            result.logScatterAndDistance[channel] =
                radiance == 0 ? -1024.f : static_cast<float>(std::log(radiance) + logExposure);
        }
        const auto [maxDistance, maxDistanceLow] = SplitFloat(medium.maxDistanceMeters);
        result.logScatterAndDistance[3] = maxDistance;
        result.maxDistanceLow = maxDistanceLow;
        result.renderRect = {rect.x, rect.y, rect.extent.width, rect.extent.height};
        result.heightFalloff = static_cast<float>(falloff);
        result.orthographic = camera.orthographic ? 1u : 0u;
        return result;
    }

    /// @brief 每次图尝试持有自己的逻辑资源版本. 原生 Pipeline 取自该帧的冻结表.
    struct FogPass
    {
        TextureId color, depth;
        BufferId controls;
        RHI::GraphicsPipeline *pipeline;
    };

    static constexpr TextureRange FogDepthRange{.aspect = TextureAspect::Depth};

    GraphResult<TextureId> DeclareHeightFog(RenderGraph &graph, std::vector<GraphUpload> &uploads,
        TextureId color, TextureId depth, ViewExtent extent, const HeightFogControls &controls,
        RHI::GraphicsPipeline &pipeline)
    {
        const auto buffer = graph.CreateBuffer({.byteSize = sizeof(controls),
            .debugName = "Height fog constants", .isConstantBuffer = true});
        if (const auto *failure = std::get_if<GraphError>(&buffer))
        {
            return *failure;
        }
        const auto constants = AddBufferUpload(graph, std::get<BufferId>(buffer),
            std::as_bytes(std::span(&controls, 1)), uploads);
        if (const auto *failure = std::get_if<GraphError>(&constants))
        {
            return *failure;
        }
        // 保留输入合成对供其它读者使用. 雾写满新目标, 有效矩形外也从合成色复制像素.
        const auto target = graph.CreateTexture({.width = extent.width, .height = extent.height,
            .format = HeightFogFormat, .debugName = "Fogged pre-temporal HDR", .isRenderTarget = true});
        if (const auto *failure = std::get_if<GraphError>(&target))
        {
            return *failure;
        }
        TextureId written;
        const auto pass = graph.AddPass<FogPass>("Composite height fog",
            [&](PassBuilder &builder, FogPass &data)
            {
                data = {color, depth, std::get<BufferId>(constants), &pipeline};
                written = builder.Write(std::get<TextureId>(target), GraphUsage::ColorAttachment,
                    {.load = LoadOp::Discard, .coverage = WriteCoverage::Full});
                return written.IsValid() && builder.Read(color, GraphUsage::Sampled) &&
                    builder.Read(depth, GraphUsage::Sampled, FogDepthRange) &&
                    builder.Read(data.controls, GraphUsage::ConstantBuffer);
            }, +[](PassResources &resources, const FogPass &data, RHI::CommandList &commands) noexcept -> GraphFailure
            {
                auto *framebuffer = resources.Framebuffer();
                RHI::GraphicsState state;
                state.SetPipeline(data.pipeline).SetFramebuffer(framebuffer).AddBindingSet(resources.BindingSet(0));
                state.viewport.AddViewportAndScissorRect(framebuffer->GetFramebufferInfo().GetViewport());
                resources.SetGraphicsState(commands, state);
                commands.Draw(RHI::DrawArguments().SetVertexCount(3).SetInstanceCount(1));
                return {};
            }, +[](PassPreparation &preparation, const FogPass &data) -> GraphFailure
            {
                const auto depthBinding = preparation.SampledTexture(0, data.depth, FogDepthRange);
                const auto colorBinding = preparation.SampledTexture(1, data.color);
                const auto controlBinding = preparation.ReadBuffer(0, data.controls, GraphUsage::ConstantBuffer);
                if (depthBinding && colorBinding && controlBinding)
                {
                    const std::array items{*controlBinding, *depthBinding, *colorBinding};
                    static_cast<void>(preparation.CreateBindingSet(*data.pipeline->GetDesc().bindingLayouts.front(), items));
                }
                return {};
            });
        if (const auto *failure = std::get_if<GraphError>(&pass))
        {
            return *failure;
        }
        return written.AsReadOnly();
    }
}
