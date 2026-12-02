#include "ScreenInputs.hpp"

/// @file
/// @brief 将同一 View 的深度与覆盖映射到局部 R32F 层级, 逐级声明图版本和实际绑定范围.

#include <algorithm>
#include <bit>
#include <cassert>

#include <ScreenSpace/Bindings.hpp>

#include "../Materials/StaticGpu.hpp"

namespace Physara::Renderer::Detail
{
    namespace ScreenAbi = Shader::Generated::ScreenSpace;

    std::uint32_t ScreenMipCount(ViewExtent extent) noexcept
    {
        return std::bit_width(std::max(extent.width, extent.height));
    }

    ViewExtent ScreenMipExtent(ViewExtent extent, std::uint32_t mip) noexcept
    {
        assert(mip < ScreenMipCount(extent));
        return {std::max(1u, extent.width >> mip), std::max(1u, extent.height >> mip)};
    }

    /// @brief 常量属于单个图尝试, 由延迟上传回调保有. 候选废弃时不产生设备写入.
    struct ScreenControlUpload
    {
        BufferId result;
        std::array<std::byte, sizeof(ScreenAbi::ScreenControls)> bytes;
    };

    // 每个全屏 Pass 有独立的源矩形和控制值. 把值复制进图, 录制时才向已解析的缓冲写入.
    static GraphResult<BufferId> AddScreenControls(RenderGraph &graph, const ScreenImagePass &input,
                                                   std::vector<GraphUpload> &uploads, GraphUploadSource source)
    {
        auto buffer = graph.CreateBuffer({.byteSize = sizeof(ScreenAbi::ScreenControls),
            .debugName = "Screen input controls", .isConstantBuffer = true});
        if (const auto *error = std::get_if<GraphError>(&buffer))
        {
            return *error;
        }
        BufferId result;
        auto pass = graph.AddPass<ScreenControlUpload>("Upload screen input controls", [&](PassBuilder &builder, auto &data)
        {
            data.result = result = builder.Write(std::get<BufferId>(buffer), GraphUsage::CopyDestination);
            const ScreenAbi::ScreenControls controls{{input.source.x, input.source.y, input.control, 0},
                {input.source.extent.width, input.source.extent.height, 0, 0}};
            data.bytes = std::bit_cast<decltype(data.bytes)>(controls);
            return result.IsValid();
        }, +[](PassResources &resources, const ScreenControlUpload &data, RHI::CommandList &commands)
            noexcept -> GraphFailure
        {
            if (auto *target = resources.Resolve(data.result, GraphUsage::CopyDestination))
            {
                commands.WriteBuffer(target, data.bytes.data(), data.bytes.size(), 0);
            }
            return {};
        });
        if (const auto *error = std::get_if<GraphError>(&pass))
        {
            return *error;
        }
        uploads.push_back({std::get<PassId>(pass), sizeof(ScreenAbi::ScreenControls), false, source});
        return result;
    }

    /// @brief 一个全屏绘制的图内输入. 纹理与常量保留版本号, Pipeline 由当前帧的程序代持有.
    struct ScreenRaster
    {
        ScreenImagePass input;
        BufferId controls;
    };

    // 按当前配方的有效句柄建组. 同一纹理的不同 mip 必须使用声明时的范围创建视图.
    static GraphFailure BindScreenImage(PassPreparation &preparation, const ScreenRaster &data)
    {
        constexpr std::uint32_t ControlSlot = 0, DepthSlot = 0, SurfaceSlot = 1, FlagsSlot = 2;
        std::array<RHI::BindingSetItem, 4> bindings{};
        std::size_t count = 0;
        const auto push = [&](const std::optional<RHI::BindingSetItem> &item)
        {
            if (!item)
            {
                return false;
            }
            bindings[count++] = *item;
            return true;
        };
        const auto &input = data.input;
        if (!push(preparation.ReadBuffer(ControlSlot, data.controls, GraphUsage::ConstantBuffer)) ||
            (input.depth.IsValid() && !push(preparation.SampledTexture(DepthSlot, input.depth, input.depthRange))) ||
            (input.surface.IsValid() && !push(preparation.SampledTexture(SurfaceSlot, input.surface))) ||
            (input.flags.IsValid() && !push(preparation.SampledTexture(FlagsSlot, input.flags))))
        {
            return {}; // 解析错误由 PassPreparation 锁存, 帧不会执行未绑定的 Pass.
        }
        static_cast<void>(preparation.CreateBindingSet(*input.pipeline->GetDesc().bindingLayouts.front(),
                                                       std::span(bindings).first(count)));
        return {};
    }

    GraphResult<TextureId> AddScreenImagePass(RenderGraph &graph, std::vector<GraphUpload> &uploads,
        const char *name, ScreenImagePass inputs, TextureId target, TextureRange range, TextureWriteOps ops,
        GraphUploadSource uploadSource)
    {
        assert(inputs.pipeline);
        const auto controls = AddScreenControls(graph, inputs, uploads, uploadSource);
        if (const auto *error = std::get_if<GraphError>(&controls))
        {
            return *error;
        }
        TextureId result;
        const auto pass = graph.AddPass<ScreenRaster>(name, [&](PassBuilder &builder, auto &data)
        {
            data = {inputs, std::get<BufferId>(controls)};
            if (!builder.Read(data.controls, GraphUsage::ConstantBuffer) ||
                (inputs.depth.IsValid() && !builder.Read(inputs.depth, GraphUsage::Sampled, inputs.depthRange)) ||
                (inputs.surface.IsValid() && !builder.Read(inputs.surface, GraphUsage::Sampled)) ||
                (inputs.flags.IsValid() && !builder.Read(inputs.flags, GraphUsage::Sampled)))
            {
                return false;
            }
            result = builder.Write(target, GraphUsage::ColorAttachment, ops, range);
            return result.IsValid();
        }, +[](PassResources &resources, const ScreenRaster &data, RHI::CommandList &commands) noexcept -> GraphFailure
        {
            const auto &rect = data.input.viewport;
            RHI::GraphicsState state;
            state.SetPipeline(data.input.pipeline).SetFramebuffer(resources.Framebuffer())
                .AddBindingSet(resources.BindingSet(0));
            state.viewport.AddViewportAndScissorRect(RHI::Viewport(float(rect.x), float(rect.x + rect.extent.width),
                float(rect.y), float(rect.y + rect.extent.height), 0.f, 1.f));
            commands.SetGraphicsState(state);
            commands.Draw(RHI::DrawArguments().SetVertexCount(3).SetInstanceCount(1));
            return {};
        }, BindScreenImage);
        if (const auto *error = std::get_if<GraphError>(&pass))
        {
            return *error;
        }
        return result;
    }

    GraphResult<DepthHierarchyOutput> AddDepthHierarchy(RenderGraph &graph, std::vector<GraphUpload> &uploads,
        const SurfaceOutput &surface, ViewImageRect rect, std::uint32_t highestMip,
        std::optional<std::uint32_t> viewMip, const ForwardPrograms &programs)
    {
        assert(surface.depth.IsValid() && highestMip < ScreenMipCount(rect.extent));
        const auto texture = graph.CreateTexture({.width = rect.extent.width, .height = rect.extent.height,
            .mipLevels = highestMip + 1, .format = RHI::Format::R32_FLOAT,
            .debugName = "Representative reverse depth", .isRenderTarget = true});
        if (const auto *error = std::get_if<GraphError>(&texture))
        {
            return *error;
        }
        // 先从原画布的 rect 复制 D32, 用同一片元的 G3 或紧凑 A 区分有效零深度与空白.
        const bool gbuffer = surface.flags.IsValid();
        const auto basePipeline = programs.FindPipeline({HierarchyBaseRole(gbuffer), 0});
        const auto reduction = highestMip == 0 ? RHI::GraphicsPipelineHandle{} :
            programs.FindPipeline({Shader::ProductShader::ScreenDepthReduce, 0});
        const TextureWriteOps full{.coverage = WriteCoverage::Full};
        const auto uploadSource = [viewMip](std::uint32_t mip)
        {
            return viewMip && mip <= *viewMip ? GraphUploadSource::ForwardView : GraphUploadSource::Other;
        };
        auto version = AddScreenImagePass(graph, uploads, "Screen depth base",
            {.depth = surface.depth, .surface = gbuffer ? TextureId{} : surface.normalMaterial, .flags = surface.flags,
             .depthRange = {.aspect = TextureAspect::Depth}, .viewport = {.extent = rect.extent}, .source = rect,
             .pipeline = basePipeline.Get()},
            std::get<TextureId>(texture), {}, full, uploadSource(0));
        // 后续级均以局部原点绘制. 输入版本只读上一 mip, 输出版本只定义下一 mip.
        for (std::uint32_t mip = 1; mip <= highestMip && std::holds_alternative<TextureId>(version); ++mip)
        {
            const auto previous = std::get<TextureId>(version);
            version = AddScreenImagePass(graph, uploads, "Screen depth mip",
                {.depth = previous, .depthRange = {.firstMip = mip - 1},
                 .viewport = {.extent = ScreenMipExtent(rect.extent, mip)},
                 .source = {.extent = ScreenMipExtent(rect.extent, mip - 1)}, .pipeline = reduction.Get()},
                previous, {.firstMip = mip}, full, uploadSource(mip));
        }
        if (const auto *error = std::get_if<GraphError>(&version))
        {
            return *error;
        }
        return DepthHierarchyOutput{std::get<TextureId>(version), rect, highestMip + 1};
    }
}
