#include "DepthOfField.hpp"

/// @file
/// @brief 在 D32 上计算有符号景深半径的系数, 并按配方逐级声明全屏读写.

#include <algorithm>
#include <cmath>
#include <limits>
#include <span>

namespace Physara::Renderer::PostProcess
{
    static constexpr double MaxRadiusPixels = Shader::Generated::DepthOfField::DofMaxRadiusPixels;
    static constexpr auto TileSize = Shader::Generated::DepthOfField::DofTileSize;
    static constexpr TextureRange DepthRange{.aspect = TextureAspect::Depth};
    using DepthOfFieldImages = std::array<TextureId, std::size_t(DepthOfFieldImage::Count)>;

    std::optional<DepthOfFieldControls> PrepareDepthOfFieldControls(
        const CameraSnapshot &camera, const ViewLayouts &layouts, bool stableColor) noexcept
    {
        const auto &lens = camera.lens;
        assert(!camera.orthographic && lens.focalLengthMeters && lens.focusDistanceMeters > *lens.focalLengthMeters);
        const auto focal = *lens.focalLengthMeters;
        const auto focus = lens.focusDistanceMeters;
        const auto rect = layouts.render.rect;
        const auto display = layouts.display.rect.extent;
        const auto pixelsPerMeter = double(rect.extent.height) / lens.sensorHeightMeters;
        const auto infinityRadius = (focal / lens.fNumber) * (focal / (focus - focal)) * (0.5 * pixelsPerMeter);
        const auto scaledDepth = focus * camera.viewFromRenderClip[11];
        // 端点的 1-S/d 先求长度差, 保留与近面或有限远面重合的焦点. 逆投影只提供 raw 的斜率.
        const auto nearFactor = (camera.nearPlane - focus) / camera.nearPlane;
        const auto farFactor = camera.renderFar ? (*camera.renderFar - focus) / *camera.renderFar : 1.0;
        // 两个端点共用同一斜率. 选绝对因子较小的一端, 可缩短到焦点的 raw 差, 端点合焦时差为零.
        const bool useNear = std::abs(nearFactor) < std::abs(farFactor);
        const double anchor = useNear ? 1.0 : 0.0;
        const auto offset = (useNear ? nearFactor : farFactor) / scaledDepth;
        const auto focusRaw = anchor + offset;
        const auto radiusPerRaw = infinityRadius * scaledDepth;
        constexpr double minFloat = (std::numeric_limits<float>::min)();
        constexpr double maxFloat = (std::numeric_limits<float>::max)();
        if (!(radiusPerRaw >= minFloat && radiusPerRaw <= maxFloat && std::abs(focusRaw) <= maxFloat))
        {
            return std::nullopt;
        }
        // 以同一显示像素半径限制两轴. 任一渲染轴达到硬上限时等比例缩小整个圆.
        const double scaleX = double(rect.extent.width) / display.width;
        const double scaleY = double(rect.extent.height) / display.height;
        const auto displayRadius = std::min({MaxRadiusPixels, MaxRadiusPixels / scaleX, MaxRadiusPixels / scaleY});
        const auto maxRadius = displayRadius * scaleY;

        // 用端点差计算低位, 以保留靠近 raw 1 时加法丢失的精度.
        const auto high = static_cast<float>(focusRaw);
        const auto residual = offset - (double(high) - anchor);
        const auto low = static_cast<float>(residual);
        // 留一半 0.05 像素容差给根的准备, 包括投影和根的 FP64 运算, 拆分窄化和 FP32 非正规值损失.
        constexpr double maxRootErrorPixels = 0.025;
        const auto rawError = 8.0 * std::numeric_limits<double>::epsilon() * std::abs(offset) +
                              std::abs(residual - double(low)) + minFloat;
        if (!(rawError * radiusPerRaw <= maxRootErrorPixels))
        {
            return std::nullopt;
        }

        DepthOfFieldControls controls{};
        controls.renderRect = {rect.x, rect.y, rect.extent.width, rect.extent.height};
        if (stableColor)
        {
            controls.jitterPixels = {static_cast<float>(camera.jitterPixels[0]),
                                     static_cast<float>(camera.jitterPixels[1])};
        }
        controls.focusRaw = {high, low};
        controls.radiusPerRaw = static_cast<float>(radiusPerRaw);
        // 背景无覆盖时使用独立的无穷远极限.
        controls.skyRadius = static_cast<float>(std::min(infinityRadius, maxRadius));
        controls.maxRadius = {static_cast<float>(displayRadius * scaleX), static_cast<float>(maxRadius)};
        controls.finiteFar = camera.renderFar.has_value() ? 1u : 0u;
        return controls;
    }

    /// @brief 中间级别以有效图像为原点, 末尾部分像素组也各占一个 texel.
    static ViewExtent PhaseExtent(DepthOfFieldGrid grid, const ViewImageLayout &layout) noexcept
    {
        const auto size = layout.rect.extent;
        const ViewExtent half{(size.width + 1) / 2, (size.height + 1) / 2};
        const ViewExtent tiles{(half.width + TileSize - 1) / TileSize, (half.height + TileSize - 1) / TileSize};
        const std::array extents{size, half, tiles, layout.outputExtent};
        return extents[std::size_t(grid)];
    }

    std::uint64_t DepthOfFieldAttachmentBytes(const ViewImageLayout &layout) noexcept
    {
        std::uint64_t bytes = 0;
        for (const auto &phase : DepthOfFieldPhases)
        {
            const auto extent = PhaseExtent(phase.grid, layout);
            for (const auto target : phase.targets)
            {
                if (target.format == RHI::Format::UNKNOWN)
                {
                    break;
                }
                bytes += std::uint64_t(extent.width) * extent.height * RHI::GetFormatInfo(target.format).bytesPerBlock;
            }
        }
        return bytes;
    }

    /// @brief 记录前一阶段的读版本. 同槽在下一阶段使用新纹理时, 既有图回调仍保留本阶段版本.
    struct DepthOfFieldPass
    {
        DepthOfFieldImages inputs;
        BufferId controls;
        RHI::GraphicsPipeline *pipeline;
        const DepthOfFieldPhase *phase;
    };

    /// @brief 以配方声明一轮全屏读写, 写端使用互不别名的全覆盖附件.
    static GraphResult<PassId> DeclarePhase(RenderGraph &graph, const ViewImageLayout &layout,
        const DepthOfFieldPhase &phase, DepthOfFieldImages &images, BufferId controls, RHI::GraphicsPipeline *pipeline)
    {
        const auto extent = PhaseExtent(phase.grid, layout);
        std::array<TextureId, 3> targets{};
        std::size_t count = 0;
        for (const auto target : phase.targets)
        {
            if (target.format == RHI::Format::UNKNOWN)
            {
                break;
            }
            const auto texture = graph.CreateTexture({.width = extent.width, .height = extent.height,
                .format = target.format, .debugName = phase.name, .isRenderTarget = true});
            if (const auto *failure = std::get_if<GraphError>(&texture))
            {
                return *failure;
            }
            targets[count++] = std::get<TextureId>(texture);
        }
        return graph.AddPass<DepthOfFieldPass>(phase.name, [&](PassBuilder &builder, DepthOfFieldPass &pass)
        {
            // 先按值保存该级读取的版本, 再在 images 中登记新写端. Gather 会复用 Near 和 Far 的逻辑槽名.
            pass = {images, controls, pipeline, &phase};
            for (std::uint32_t slot = 0; slot < DepthOfFieldTextureNames.size(); ++slot)
            {
                if (phase.Reads(slot) && !builder.Read(pass.inputs[slot], GraphUsage::Sampled,
                        slot == std::uint32_t(DepthOfFieldImage::Depth) ? DepthRange : TextureRange{}))
                {
                    return false;
                }
            }
            if (!builder.Read(controls, GraphUsage::ConstantBuffer))
            {
                return false;
            }
            for (std::size_t index = 0; index < count; ++index)
            {
                const auto written = builder.Write(targets[index], GraphUsage::ColorAttachment,
                    {.load = LoadOp::Discard, .coverage = WriteCoverage::Full});
                if (!written.IsValid())
                {
                    return false;
                }
                images[std::size_t(phase.targets[index].image)] = written.AsReadOnly();
            }
            return true;
        }, +[](PassResources &resources, const DepthOfFieldPass &pass, RHI::CommandList &commands) noexcept -> GraphFailure
        {
            auto *framebuffer = resources.Framebuffer();
            RHI::GraphicsState state;
            state.SetPipeline(pass.pipeline).SetFramebuffer(framebuffer).AddBindingSet(resources.BindingSet(0));
            state.viewport.AddViewportAndScissorRect(framebuffer->GetFramebufferInfo().GetViewport());
            resources.SetGraphicsState(commands, state);
            commands.Draw(RHI::DrawArguments().SetVertexCount(3).SetInstanceCount(1));
            return {};
        }, +[](PassPreparation &preparation, const DepthOfFieldPass &pass) -> GraphFailure
        {
            std::array<RHI::BindingSetItem, DepthOfFieldTextureNames.size() + 1> items{};
            const auto control = preparation.ReadBuffer(0, pass.controls, GraphUsage::ConstantBuffer);
            if (!control)
            {
                return {};
            }
            items[0] = *control;
            std::size_t size = 1;
            for (std::uint32_t slot = 0; slot < DepthOfFieldTextureNames.size(); ++slot)
            {
                if (pass.phase->Reads(slot))
                {
                    const auto item = preparation.SampledTexture(slot, pass.inputs[slot],
                        slot == std::uint32_t(DepthOfFieldImage::Depth) ? DepthRange : TextureRange{});
                    if (!item)
                    {
                        return {};
                    }
                    items[size++] = *item;
                }
            }
            static_cast<void>(preparation.CreateBindingSet(*pass.pipeline->GetDesc().bindingLayouts.front(),
                                                          std::span(items).first(size)));
            return {};
        });
    }

    GraphResult<DepthOfFieldOutput> DeclareDepthOfField(RenderGraph &graph, std::vector<GraphUpload> &uploads,
        TextureId color, TextureId depth, TextureId coverage, const ViewImageLayout &layout,
        const DepthOfFieldControls &controls, const DepthOfFieldPipelines &pipelines)
    {
        const auto buffer = graph.CreateBuffer({.byteSize = sizeof(controls), .debugName = "DoF controls",
                                                .isConstantBuffer = true});
        if (const auto *failure = std::get_if<GraphError>(&buffer))
        {
            return *failure;
        }
        const auto upload = AddBufferUpload(graph, std::get<BufferId>(buffer),
                                           std::as_bytes(std::span(&controls, 1)), uploads);
        if (const auto *failure = std::get_if<GraphError>(&upload))
        {
            return *failure;
        }
        // 所有级共用一笔常量上传. 只有镜头输入, D32 和覆盖来自子图外, 其余槽按生产顺序填充.
        DepthOfFieldImages images{color, depth, coverage};
        PassId last;
        for (std::size_t index = 0; index < DepthOfFieldPhases.size(); ++index)
        {
            const auto result = DeclarePhase(graph, layout, DepthOfFieldPhases[index], images,
                                             std::get<BufferId>(upload), pipelines[index]);
            if (const auto *failure = std::get_if<GraphError>(&result))
            {
                return *failure;
            }
            last = std::get<PassId>(result);
        }
        return DepthOfFieldOutput{images[std::size_t(DepthOfFieldImage::Result)], last};
    }
}
