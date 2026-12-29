#include "Taa.hpp"

/// @file
/// @brief 编码同一 View 的两帧变换并构图. 当前样本和两种历史栅格通过匹配的图版本交付.

#include <bit>
#include <cmath>
#include <limits>
#include <numbers>

#include <glm/gtc/type_ptr.hpp>

#include "../RenderGraph/GraphRanges.hpp"

namespace Physara::Renderer::PostProcess
{
    // Lanczos-2 的三点截取来自固定 Filament TAA 合同. 相位在像素域, 两轴各自归一化.
    static std::array<float, 4> FilterWeights(double sampleOffset) noexcept
    {
        // 零相位的相邻整数抽头恰好为零. 足迹判定也使用这些归一化权重.
        if (sampleOffset == 0.0)
        {
            return {0.0f, 1.0f, 0.0f, 0.0f};
        }
        const auto sinc = [](double x)
        {
            const auto angle = std::numbers::pi * x;
            return angle == 0.0 ? 1.0 : std::sin(angle) / angle;
        };
        std::array<double, 3> weights{};
        double sum = 0.0;
        for (std::size_t index = 0; index < weights.size(); ++index)
        {
            const auto distance = double(index) - 1.0 + sampleOffset;
            weights[index] = sinc(distance) * sinc(0.5 * distance);
            sum += weights[index];
        }
        return {static_cast<float>(weights[0] / sum), static_cast<float>(weights[1] / sum),
                static_cast<float>(weights[2] / sum), 0.0f};
    }

    TaaControls PrepareTaaControls(const CameraSnapshot &camera, ViewImageRect rect) noexcept
    {
        TaaControls result{};
        result.renderRect = {rect.x, rect.y, rect.extent.width, rect.extent.height};
        // 光栅投影右移等于当前像素从稳定栅格向左取得样本.
        result.weightsX = FilterWeights(-camera.jitterPixels[0]);
        result.weightsY = FilterWeights(-camera.jitterPixels[1]);
        result.finiteFar = camera.renderFar.has_value() ? 1u : 0u;
        result.orthographic = camera.orthographic ? 1u : 0u;
        return result;
    }

    bool AddTaaReprojection(TaaControls &controls, const CameraSnapshot &camera,
                            const CameraSnapshot &previous) noexcept
    {
        // 先在 double 中作相机眼点之差, 保留大世界中的相对位置精度.
        auto currentBasis = glm::make_mat4(camera.worldFromView.data());
        const auto previousWorld = glm::make_mat4(previous.worldFromView.data());
        currentBasis[3] -= previousWorld[3];
        currentBasis[3].w = 1.0;
        auto previousBasis = glm::make_mat4(previous.viewFromWorld.data());
        previousBasis[3] = glm::dvec4(0, 0, 0, 1);
        const auto currentProjection = camera.UnjitteredRenderProjection();
        const auto previousProjection = previous.UnjitteredRenderProjection();
        const glm::dmat4 clipFromUv(glm::dvec4(2, 0, 0, 0), glm::dvec4(0, -2, 0, 0),
                                    glm::dvec4(0, 0, 1, 0), glm::dvec4(-1, 1, 0, 1));
        const auto transform = glm::make_mat4(previousProjection.clipFromView.data()) * previousBasis *
            currentBasis * glm::make_mat4(currentProjection.viewFromClip.data()) * clipFromUv;
        for (glm::length_t column = 0; column < 4; ++column)
        {
            for (glm::length_t row = 0; row < 4; ++row)
            {
                const auto value = transform[column][row];
                if (!(std::abs(value) <= (std::numeric_limits<float>::max)()))
                {
                    return false;
                }
                controls.previousFromUv[static_cast<std::size_t>(column)].value[static_cast<std::size_t>(row)] =
                    static_cast<float>(value);
            }
        }
        const double ratio = double(camera.exposure.preExposure) / double(previous.exposure.preExposure);
        if (!(ratio >= (std::numeric_limits<float>::min)() && ratio <= (std::numeric_limits<float>::max)()))
        {
            return false;
        }
        controls.jitterDeltaAndExposure = {
            static_cast<float>(previous.jitterPixels[0] - camera.jitterPixels[0]),
            static_cast<float>(previous.jitterPixels[1] - camera.jitterPixels[1]),
            static_cast<float>(ratio), 0.0f};
        // 相容两帧共用投影参数. 正交记录仿射 Z 的截距, 透视记录相除后的偏置, 无限远透视为零.
        controls.depthCancellation = static_cast<float>(previousProjection.clipFromView[previous.orthographic ? 14 : 10]);
        return true;
    }

    /// @brief 图尝试记录的实际采样版本. Prime 的历史和当前深度句柄均为空.
    struct TaaPass
    {
        TextureId color, depth, reactive, historyColor, historyDepth, historyValidity;
        BufferId controls;
        RHI::GraphicsPipeline *pipeline;
    };

    /// @brief 每次图尝试独立保有选择前驱后的常量, 与图一起回收.
    struct TaaUpload
    {
        BufferId target;
        std::array<std::byte, sizeof(TaaControls)> bytes;
    };

    // 按图中实际声明的读项建立 set 0. 两个 D32 都取深度面, 标记纹理保留无符号整数格式.
    static GraphFailure BindTaa(PassPreparation &preparation, const TaaPass &data)
    {
        std::array<RHI::BindingSetItem, 7> bindings;
        std::size_t count = 0;
        const auto add = [&](const std::optional<RHI::BindingSetItem> &item)
        {
            if (!item)
            {
                return false;
            }
            bindings[count++] = *item;
            return true;
        };
        if (!add(preparation.ReadBuffer(0, data.controls, GraphUsage::ConstantBuffer)) ||
            !add(preparation.SampledTexture(0, data.color)) ||
            (data.depth.IsValid() && !add(preparation.SampledTexture(1, data.depth, TaaDepthRange))) ||
            (data.reactive.IsValid() && !add(preparation.SampledTexture(2, data.reactive))) ||
            (data.historyColor.IsValid() && (!add(preparation.SampledTexture(3, data.historyColor)) ||
                !add(preparation.SampledTexture(4, data.historyDepth, TaaDepthRange)) ||
                !add(preparation.SampledTexture(5, data.historyValidity)))))
        {
            return {}; // PassPreparation 保留首项绑定错误.
        }
        static_cast<void>(preparation.CreateBindingSet(*data.pipeline->GetDesc().bindingLayouts.front(),
                                                       std::span(bindings).first(count)));
        return {};
    }

    GraphResult<TaaOutput> DeclareTaa(RenderGraph &graph, std::vector<GraphUpload> &uploads,
        ViewExtent extent, TextureId color, TextureId depth, TextureId reactive, const TaaHistory *history,
        const TaaControls &controls, RHI::GraphicsPipeline &pipeline)
    {
        TaaPass inputs{.color = color, .reactive = reactive, .pipeline = &pipeline};
        if (history)
        {
            // 导入上次提交的内容引用, 由图接续该资源最近一次已接受访问的状态.
            auto oldColor = graph.ImportTexture(history->color, RHI::ResourceStates::ShaderResource);
            if (const auto *error = std::get_if<GraphError>(&oldColor))
            {
                return *error;
            }
            auto oldDepth = graph.ImportTexture(history->depth, Detail::SampledState(TextureAspect::Depth), TaaDepthRange);
            if (const auto *error = std::get_if<GraphError>(&oldDepth))
            {
                return *error;
            }
            auto oldValidity = graph.ImportTexture(history->validity, RHI::ResourceStates::ShaderResource);
            if (const auto *error = std::get_if<GraphError>(&oldValidity))
            {
                return *error;
            }
            inputs.depth = depth;
            inputs.historyColor = std::get<TextureId>(oldColor);
            inputs.historyDepth = std::get<TextureId>(oldDepth);
            inputs.historyValidity = std::get<TextureId>(oldValidity);
        }
        // 配方在本次构图才确定. 将常量复制进 Pass 载荷, 重试时与旧图一起撤回.
        const auto constants = graph.CreateBuffer({.byteSize = sizeof(controls), .debugName = "TAA constants",
                                                   .isConstantBuffer = true});
        if (const auto *error = std::get_if<GraphError>(&constants))
        {
            return *error;
        }
        const auto upload = graph.AddPass<TaaUpload>("Upload TAA constants", [&](PassBuilder &builder, TaaUpload &data)
        {
            inputs.controls = builder.Write(std::get<BufferId>(constants), GraphUsage::CopyDestination);
            data = {inputs.controls, std::bit_cast<decltype(data.bytes)>(controls)};
            return inputs.controls.IsValid();
        }, +[](PassResources &resources, const TaaUpload &data, RHI::CommandList &commands) noexcept -> GraphFailure
        {
            if (auto *target = resources.Resolve(data.target, GraphUsage::CopyDestination))
            {
                commands.WriteBuffer(target, data.bytes.data(), data.bytes.size(), 0);
            }
            return {};
        });
        if (const auto *error = std::get_if<GraphError>(&upload))
        {
            return *error;
        }
        uploads.push_back({std::get<PassId>(upload), sizeof(controls), false, GraphUploadSource::ForwardView});
        auto hdr = graph.CreateTexture({.width = extent.width, .height = extent.height, .format = TaaHdrFormat,
                                        .debugName = "TaaHdr", .isRenderTarget = true});
        if (const auto *error = std::get_if<GraphError>(&hdr))
        {
            return *error;
        }
        auto validity = graph.CreateTexture({.width = extent.width, .height = extent.height,
                                             .format = TaaValidityFormat, .debugName = "TAA history validity",
                                             .isRenderTarget = true});
        if (const auto *error = std::get_if<GraphError>(&validity))
        {
            return *error;
        }
        TaaOutput output;
        const auto pass = graph.AddPass<TaaPass>(history ? "Resolve HDR TAA" : "Prime HDR TAA",
            [&](PassBuilder &builder, TaaPass &data)
            {
                data = inputs;
                // 全屏覆盖两项出口. 片元程序在留边复制当前底色并清零有效位.
                constexpr TextureWriteOps full{.load = LoadOp::Discard, .coverage = WriteCoverage::Full};
                output.color = builder.Write(std::get<TextureId>(hdr), GraphUsage::ColorAttachment, full);
                output.validity = builder.Write(std::get<TextureId>(validity), GraphUsage::ColorAttachment, full);
                return output.color.IsValid() && output.validity.IsValid() &&
                    builder.Read(data.color, GraphUsage::Sampled) &&
                    builder.Read(data.controls, GraphUsage::ConstantBuffer) &&
                    (!data.reactive.IsValid() || builder.Read(data.reactive, GraphUsage::Sampled)) &&
                    (!history || (builder.Read(data.depth, GraphUsage::Sampled, TaaDepthRange) &&
                        builder.Read(data.historyColor, GraphUsage::Sampled) &&
                        builder.Read(data.historyDepth, GraphUsage::Sampled, TaaDepthRange) &&
                        builder.Read(data.historyValidity, GraphUsage::Sampled)));
            }, +[](PassResources &resources, const TaaPass &data, RHI::CommandList &commands) noexcept -> GraphFailure
            {
                auto *framebuffer = resources.Framebuffer();
                RHI::GraphicsState state;
                state.SetPipeline(data.pipeline).SetFramebuffer(framebuffer).AddBindingSet(resources.BindingSet(0));
                state.viewport.AddViewportAndScissorRect(framebuffer->GetFramebufferInfo().GetViewport());
                resources.SetGraphicsState(commands, state);
                commands.Draw(RHI::DrawArguments().SetVertexCount(3).SetInstanceCount(1));
                return {};
            }, BindTaa);
        if (const auto *error = std::get_if<GraphError>(&pass))
        {
            return *error;
        }
        return TaaOutput{output.color.AsReadOnly(), output.validity.AsReadOnly(), std::get<PassId>(pass)};
    }
}
