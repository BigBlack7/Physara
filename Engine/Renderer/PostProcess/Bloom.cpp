#include "Bloom.hpp"

#include <algorithm>
#include <cassert>
#include <limits>
#include <span>

/// @file
/// @brief 从有效矩形建立紧凑滤波层, 再把重建结果合入原 HDR 画布. 各级读写和临时附件寿命由图管理.

namespace Physara::Renderer::PostProcess
{
    static constexpr double MaxWorkingLuminance = 65504.0;

    BloomPlan PrepareBloom(const ViewImageLayout &layout, const BloomSettings &request, float preExposure) noexcept
    {
        assert(request.quality != BloomQuality::Off && request.intensity > 0.0);
        const auto &rect = layout.rect;
        const double exposed = request.threshold * double(preExposure);
        // 以 FP64 先乘输入. 小于 FP32 正规值的阈值远低于半精度源色的有效采样.
        const float threshold = exposed < std::numeric_limits<float>::min() ? 0.0f :
            static_cast<float>(std::min(exposed, MaxWorkingLuminance));
        BloomPlan plan{.canvas = layout.outputExtent};
        auto extent = rect.extent;
        const auto limit = request.quality == BloomQuality::Low ? 3u : MaxBloomLevels;
        for (std::size_t level = 0; level < limit; ++level)
        {
            extent = {extent.width / 2 + extent.width % 2, extent.height / 2 + extent.height % 2};
            plan.extents[level] = extent;
            plan.controls[level] = {.renderRect = {rect.x, rect.y, rect.extent.width, rect.extent.height},
                .threshold = threshold, .intensity = static_cast<float>(request.intensity),
                .levelStep = 2u << level};
            ++plan.levels;
            if (extent.width == 1 && extent.height == 1)
            {
                break;
            }
        }
        return plan;
    }

    std::uint64_t BloomPlan::AttachmentBytes() const noexcept
    {
        const auto pixels = [](ViewExtent extent) { return std::uint64_t(extent.width) * extent.height; };
        auto count = pixels(canvas);
        for (std::size_t level = 0; level < levels; ++level)
        {
            // 最粗层直接开始重建, 其它层各有分离的降采样与重建目标.
            count += pixels(extents[level]) * (level + 1 < levels ? 2 : 1);
        }
        return count * RHI::GetFormatInfo(BloomFormat).bytesPerBlock;
    }

    /// @brief 该阶段借用帧槽持有的 Pipeline. 两个纹理槽只记录本阶段实际读取的版本.
    struct BloomPass
    {
        TextureId source, coarse;
        BufferId controls;
        RHI::GraphicsPipeline *pipeline;
    };

    /// @brief 声明一个全覆盖附件. 粗层绑定只用于上采样与合成, 读写从不指向同一附件.
    static GraphResult<BloomOutput> DeclareBloomPass(RenderGraph &graph, const char *name, ViewExtent extent,
        BloomPass inputs)
    {
        const auto target = graph.CreateTexture({.width = extent.width, .height = extent.height,
            .format = BloomFormat, .debugName = name, .isRenderTarget = true});
        if (const auto *error = std::get_if<GraphError>(&target))
        {
            return *error;
        }
        TextureId written;
        const auto pass = graph.AddPass<BloomPass>(name, [&](PassBuilder &builder, BloomPass &data)
        {
            data = inputs;
            written = builder.Write(std::get<TextureId>(target), GraphUsage::ColorAttachment,
                {.load = LoadOp::Discard, .coverage = WriteCoverage::Full});
            return written.IsValid() && builder.Read(data.source, GraphUsage::Sampled) &&
                (!data.coarse.IsValid() || builder.Read(data.coarse, GraphUsage::Sampled)) &&
                builder.Read(data.controls, GraphUsage::ConstantBuffer);
        }, +[](PassResources &resources, const BloomPass &data, RHI::CommandList &commands) noexcept -> GraphFailure
        {
            auto *framebuffer = resources.Framebuffer();
            RHI::GraphicsState state;
            state.SetPipeline(data.pipeline).SetFramebuffer(framebuffer).AddBindingSet(resources.BindingSet(0));
            state.viewport.AddViewportAndScissorRect(framebuffer->GetFramebufferInfo().GetViewport());
            resources.SetGraphicsState(commands, state);
            commands.Draw(RHI::DrawArguments().SetVertexCount(3).SetInstanceCount(1));
            return {};
        }, +[](PassPreparation &preparation, const BloomPass &data) -> GraphFailure
        {
            const auto control = preparation.ReadBuffer(0, data.controls, GraphUsage::ConstantBuffer);
            const auto source = preparation.SampledTexture(0, data.source);
            if (!control || !source)
            {
                return {};
            }
            std::array items{*control, *source, RHI::BindingSetItem{}};
            std::size_t count = 2;
            if (data.coarse.IsValid())
            {
                const auto coarse = preparation.SampledTexture(1, data.coarse);
                if (!coarse)
                {
                    return {};
                }
                items[count++] = *coarse;
            }
            static_cast<void>(preparation.CreateBindingSet(*data.pipeline->GetDesc().bindingLayouts.front(),
                                                          std::span(items).first(count)));
            return {};
        });
        if (const auto *error = std::get_if<GraphError>(&pass))
        {
            return *error;
        }
        return BloomOutput{written.AsReadOnly(), std::get<PassId>(pass)};
    }

    GraphResult<BloomOutput> DeclareBloom(RenderGraph &graph, std::vector<GraphUpload> &uploads,
        TextureId color, const BloomPlan &plan, const BloomPipelines &pipelines)
    {
        using enum BloomProgram;
        const auto pipeline = [&](BloomProgram role)
        {
            auto *result = pipelines[std::size_t(role) - std::size_t(BloomPrefilter)];
            assert(result);
            return result;
        };
        std::array<BufferId, MaxBloomLevels> controls{};
        std::array<TextureId, MaxBloomLevels> down{};
        for (std::size_t level = 0; level < plan.levels; ++level)
        {
            const auto constants = graph.CreateBuffer({.byteSize = sizeof(BloomControls),
                .debugName = "Bloom level controls", .isConstantBuffer = true});
            if (const auto *error = std::get_if<GraphError>(&constants))
            {
                return *error;
            }
            const auto upload = AddBufferUpload(graph, std::get<BufferId>(constants),
                std::as_bytes(std::span(&plan.controls[level], 1)), uploads);
            if (const auto *error = std::get_if<GraphError>(&upload))
            {
                return *error;
            }
            uploads.back().source = GraphUploadSource::ForwardBloom;
            controls[level] = std::get<BufferId>(upload);
            // 降采样按输入层的面积加权. 首层直接读取源画布, 使用有效矩形的起点.
            const auto result = level == 0 ?
                DeclareBloomPass(graph, "Bloom prefilter", plan.extents[level],
                    {color, {}, controls[0], pipeline(BloomPrefilter)}) :
                DeclareBloomPass(graph, "Bloom downsample", plan.extents[level],
                    {down[level - 1], {}, controls[level - 1], pipeline(BloomDownsample)});
            if (const auto *error = std::get_if<GraphError>(&result))
            {
                return *error;
            }
            down[level] = std::get<BloomOutput>(result).color;
        }
        assert(plan.levels > 0);
        // 最粗层的降采样结果就是重建起点. 每次上采样读取细层原值和粗层重建值,
        // 用粗层的 levelStep 定位真实格心. 单层图可直接进入全画布合成.
        auto reconstruction = down[plan.levels - 1];
        for (std::size_t coarse = plan.levels - 1; coarse > 0; --coarse)
        {
            const auto result = DeclareBloomPass(graph, "Bloom upsample", plan.extents[coarse - 1],
                {down[coarse - 1], reconstruction, controls[coarse], pipeline(BloomUpsample)});
            if (const auto *error = std::get_if<GraphError>(&result))
            {
                return *error;
            }
            reconstruction = std::get<BloomOutput>(result).color;
        }
        return DeclareBloomPass(graph, "Bloom composite", plan.canvas,
            {color, reconstruction, controls[0], pipeline(BloomComposite)});
    }
}
