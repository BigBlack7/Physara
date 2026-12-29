#include "ScreenInputs.hpp"

/// @file
/// @brief 从完整不透明表面建立局部 R32F 深度层级, 供 SAO, 接触阴影和读取配对历史的反射追踪使用.

#include <algorithm>
#include <bit>
#include <cassert>
#include <cmath>
#include <limits>

#include <ScreenSpace/Bindings.hpp>

#include "../Materials/StaticGpu.hpp"
#include "../RenderGraph/GraphRanges.hpp"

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

    ViewResourceNeeds WithScreenEffects(ViewResourceNeeds needs, std::optional<std::uint32_t> aoMip,
                                         bool contact) noexcept
    {
        needs.screen.highestMip = std::max(needs.screen.highestMip, aoMip);
        if (contact)
        {
            needs.screen.highestMip = std::max(needs.screen.highestMip, std::optional{0u});
        }
        return needs;
    }

    /// @brief 常量属于单个图尝试, 由延迟上传回调保有. 候选废弃时不产生设备写入.
    template <typename Controls>
    struct ScreenControlUpload
    {
        BufferId result;
        std::array<std::byte, sizeof(Controls)> bytes;
    };

    // 每个全屏 Pass 有独立的源矩形和控制值. 把值复制进图, 录制时才向已解析的缓冲写入.
    template <typename Controls>
    static GraphResult<BufferId> AddScreenControls(RenderGraph &graph, const Controls &controls,
        std::vector<GraphUpload> &uploads, GraphUploadSource source)
    {
        using Upload = ScreenControlUpload<Controls>;
        auto buffer = graph.CreateBuffer({.byteSize = sizeof(Controls),
            .debugName = "Screen input controls", .isConstantBuffer = true});
        if (const auto *error = std::get_if<GraphError>(&buffer))
        {
            return *error;
        }
        BufferId result;
        auto pass = graph.AddPass<Upload>("Upload screen input controls", [&](PassBuilder &builder, auto &data)
        {
            data.result = result = builder.Write(std::get<BufferId>(buffer), GraphUsage::CopyDestination);
            data.bytes = std::bit_cast<decltype(data.bytes)>(controls);
            return result.IsValid();
        }, +[](PassResources &resources, const Upload &data, RHI::CommandList &commands)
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
        uploads.push_back({std::get<PassId>(pass), sizeof(Controls), false, source});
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
        constexpr std::uint32_t DepthSlot = 0, SurfaceSlot = 1, FlagsSlot = 2, VisibilitySlot = 3;
        std::array<RHI::BindingSetItem, 7> bindings{};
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
        if (!push(preparation.ReadBuffer(input.controlSlot, data.controls, GraphUsage::ConstantBuffer)) ||
            (input.depth.IsValid() && !push(preparation.SampledTexture(DepthSlot, input.depth, input.depthRange))) ||
            (input.surface.IsValid() && !push(preparation.SampledTexture(SurfaceSlot, input.surface))) ||
            (input.flags.IsValid() && !push(preparation.SampledTexture(FlagsSlot, input.flags))) ||
            (input.visibility.IsValid() && !push(preparation.SampledTexture(VisibilitySlot, input.visibility))) ||
            (input.historyColor.IsValid() && !push(preparation.SampledTexture(4, input.historyColor))) ||
            (input.historyDepth.IsValid() && !push(preparation.SampledTexture(5, input.historyDepth,
                TextureRange{.aspect = TextureAspect::Depth}))))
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
        // 用独立的活动绑定证明片元程序理解观察端点. 普通路径仍上传两组尺寸.
        const auto controls = [&]() -> GraphResult<BufferId>
        {
            if (inputs.uploadedControls.IsValid())
            {
                assert(!inputs.observation);
                return inputs.uploadedControls;
            }
            if (const auto &range = inputs.observation)
            {
                inputs.controlSlot = ScreenPreviewControlSlot;
                const ScreenAbi::ScreenPreviewControls value{{inputs.source.x, inputs.source.y, inputs.control, 0},
                    {inputs.source.extent.width, inputs.source.extent.height}, {range->low, range->high}};
                return AddScreenControls(graph, value, uploads, uploadSource);
            }
            const ScreenAbi::ScreenControls value{{inputs.source.x, inputs.source.y, inputs.control, 0},
                {inputs.source.extent.width, inputs.source.extent.height, inputs.viewport.extent.width,
                 inputs.viewport.extent.height}};
            return AddScreenControls(graph, value, uploads, uploadSource);
        }();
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
                (inputs.flags.IsValid() && !builder.Read(inputs.flags, GraphUsage::Sampled)) ||
                (inputs.visibility.IsValid() && !builder.Read(inputs.visibility, GraphUsage::Sampled)) ||
                (inputs.historyColor.IsValid() && !builder.Read(inputs.historyColor, GraphUsage::Sampled)) ||
                (inputs.historyDepth.IsValid() && !builder.Read(inputs.historyDepth, GraphUsage::Sampled,
                    TextureRange{.aspect = TextureAspect::Depth})))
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
            resources.SetGraphicsState(commands, state);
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

    std::optional<AmbientOcclusionPlan> PlanAmbientOcclusion(const AmbientOcclusionSettings &settings,
                                                             const ForwardWorkingSource &source) noexcept
    {
        struct Quality
        {
            std::uint32_t divisor, taps, mip;
        };
        constexpr std::array qualities{Quality{2, 7, 2}, Quality{2, 11, 3}, Quality{1, 16, 4}};
        const auto [divisor, taps, mipLimit] = qualities[std::size_t(settings.quality)];
        const auto &camera = source.camera;
        const auto &rect = source.layout.rect;
        const auto &extent = rect.extent;
        AmbientOcclusionPlan result{};
        auto &controls = result.controls;
        // 深度来自实际采样投影. 法线只需世界到观察空间的旋转, 无需相机平移.
        constexpr double limit = (std::numeric_limits<float>::max)();
        for (std::size_t column = 0; column < 4; ++column)
        {
            for (std::size_t row = 0; row < 4; ++row)
            {
                const auto value = camera.viewFromRenderClip[column * 4 + row];
                if (!(std::abs(value) <= limit))
                {
                    return std::nullopt;
                }
                controls.viewFromRenderClip[column].value[row] = static_cast<float>(value);
            }
        }
        for (std::size_t column = 0; column < 3; ++column)
        {
            for (std::size_t row = 0; row < 3; ++row)
            {
                controls.viewBasis[column].value[row] = static_cast<float>(camera.viewFromWorld[4 * column + row]);
            }
        }
        // 保存米制半径在两轴上的投影系数. 透视片元还要除以自身视深, 正交片元直接使用.
        const double x = 0.5 * extent.width * std::abs(camera.renderClipFromView[0]) * settings.radiusMeters;
        const double y = 0.5 * extent.height * std::abs(camera.renderClipFromView[5]) * settings.radiusMeters;
        if (!(x <= limit && y <= limit))
        {
            return std::nullopt;
        }
        // 屏外候选在 Shader 内直接丢弃. 法线核不会访问超过图像对侧的有效深度格.
        const auto depthDivisor = camera.orthographic ? 1.0 : camera.nearPlane;
        const auto span = std::max(std::min(double(extent.width), x / depthDivisor),
                                   std::min(double(extent.height), y / depthDivisor));
        const auto maxMip = std::min(mipLimit, ScreenMipCount(extent) - 1);
        // 预算上推一个足以包住 FP32 取整的边界, 实际采样逐候选限制在该前缀中.
        while (result.highestMip < maxMip && span + 1.0 >= double(1u << (result.highestMip + 3u)))
        {
            ++result.highestMip;
        }
        result.workExtent = {(extent.width - 1) / divisor + 1, (extent.height - 1) / divisor + 1};
        controls.renderRect = {rect.x, rect.y, extent.width, extent.height};
        controls.profile = {divisor, taps, result.highestMip, std::uint32_t(camera.orthographic)};
        controls.projectedRadius = {static_cast<float>(x), static_cast<float>(y)};
        controls.kernel = {static_cast<float>(settings.radiusMeters), static_cast<float>(settings.biasMeters),
            static_cast<float>(settings.intensity),
            static_cast<float>(std::clamp(0.1 * settings.radiusMeters, 0.001, 0.05))};
        return result;
    }

    GraphResult<AmbientOcclusionOutput> AddAmbientOcclusion(RenderGraph &graph, std::vector<GraphUpload> &uploads,
        const SurfaceOutput &surface, const DepthHierarchyOutput &hierarchy, const AmbientOcclusionPlan &plan,
        const ForwardPrograms &programs)
    {
        using Shader::ProductShader;
        assert(plan.highestMip < hierarchy.mipCount);
        const auto controls = AddScreenControls(graph, plan.controls, uploads, GraphUploadSource::ForwardView);
        if (const auto *error = std::get_if<GraphError>(&controls))
        {
            return *error;
        }
        const auto makeTarget = [&](ViewExtent size, const char *name)
        {
            return graph.CreateTexture({.width = size.width, .height = size.height, .format = RHI::Format::R16_FLOAT,
                                        .debugName = name, .isRenderTarget = true});
        };
        const auto raw = makeTarget(plan.workExtent, "SAO visibility");
        if (const auto *error = std::get_if<GraphError>(&raw))
        {
            return *error;
        }
        const auto evaluate = programs.FindPipeline({ProductShader::ScreenAmbientOcclusion, 0});
        const auto filter = programs.FindPipeline({ProductShader::ScreenAmbientOcclusionFilter, 0});
        const TextureWriteOps full{.coverage = WriteCoverage::Full};
        ScreenImagePass input{.depth = hierarchy.depth, .surface = surface.normalMaterial,
            .depthRange = {.mipCount = plan.highestMip + 1}, .viewport = {.extent = plan.workExtent},
            .pipeline = evaluate.Get(), .uploadedControls = std::get<BufferId>(controls),
            .controlSlot = ScreenAoControlSlot};
        const auto visibility = AddScreenImagePass(graph, uploads, "Screen ambient occlusion", input,
            std::get<TextureId>(raw), {}, full, GraphUploadSource::ForwardView);
        if (const auto *error = std::get_if<GraphError>(&visibility))
        {
            return *error;
        }
        const auto output = makeTarget(hierarchy.sourceRect.extent, "Filtered screen ambient occlusion");
        if (const auto *error = std::get_if<GraphError>(&output))
        {
            return *error;
        }
        // 求值使用本路申请的 mip 前缀. 过滤只在基础级重建引导面, 两次绘制共用同一笔常量上传.
        input.depthRange = {};
        input.viewport = {.extent = hierarchy.sourceRect.extent};
        input.pipeline = filter.Get();
        input.visibility = std::get<TextureId>(visibility);
        const auto filtered = AddScreenImagePass(graph, uploads, "Filter screen ambient occlusion", input,
            std::get<TextureId>(output), {}, full, GraphUploadSource::ForwardView);
        if (const auto *error = std::get_if<GraphError>(&filtered))
        {
            return *error;
        }
        return AmbientOcclusionOutput{std::get<TextureId>(filtered), hierarchy.sourceRect};
    }

    std::uint32_t ReflectionMipCount(ViewExtent extent) noexcept
    {
        const auto count = ScreenMipCount(extent);
        return std::max(std::min(4u, count), count > 4 ? count - 4 : 0u);
    }

    std::optional<ScreenAbi::ReflectionControls> PlanReflections(const ForwardWorkingSource &source,
        const CameraSnapshot &history, ReflectionQuality quality) noexcept
    {
        const auto &camera = source.camera;
        ScreenAbi::ReflectionControls value{};
        // 静态世界的变换只需两相机的相对旋转和眼点之差. 在 double 中作差后再窄化.
        auto relative = std::array<double, 16>{};
        relative[15] = 1.0;
        for (std::size_t column = 0; column < 4; ++column)
        {
            for (std::size_t row = 0; row < 3; ++row)
            {
                for (std::size_t axis = 0; axis < 3; ++axis)
                {
                    const double component = column == 3 ?
                        camera.worldFromView[12 + axis] - history.worldFromView[12 + axis] :
                        camera.worldFromView[4 * column + axis];
                    relative[4 * column + row] += history.viewFromWorld[4 * axis + row] * component;
                }
                if (column < 3)
                {
                    value.viewBasis[column].value[row] = static_cast<float>(camera.viewFromWorld[4 * column + row]);
                }
            }
        }
        const auto encode = [](auto &gpu, const std::array<double, 16> &matrix)
        {
            for (std::size_t i = 0; i < matrix.size(); ++i)
            {
                if (!(std::abs(matrix[i]) <= (std::numeric_limits<float>::max)()))
                {
                    return false;
                }
                gpu[i / 4].value[i % 4] = static_cast<float>(matrix[i]);
            }
            return true;
        };
        if (!encode(value.clipFromView, camera.renderClipFromView) || !encode(value.viewFromClip, camera.viewFromRenderClip) ||
            !encode(value.historyFromView, relative) || !encode(value.historyClip, history.renderClipFromView) ||
            !encode(value.historyFromClip, history.viewFromRenderClip))
        {
            return std::nullopt;
        }
        const auto &rect = source.layout.rect;
        value.rect = {rect.x, rect.y, rect.extent.width, rect.extent.height};
        const bool high = quality == ReflectionQuality::High;
        value.trace = {static_cast<float>(camera.nearPlane), high ? 1.f : 2.f, high ? 128.f : 64.f, 3.f};
        // 两个预曝光值均为正的 FP32 正规数. 在 double 内求比并拆指数, Shader 在乘入置信度后还原.
        int exponent;
        const double ratio = double(camera.exposure.preExposure) / double(history.exposure.preExposure);
        value.exposure = {static_cast<float>(std::frexp(ratio, &exponent)), static_cast<float>(exponent)};
        return value;
    }

    GraphResult<TextureId> AddReflectionTrace(RenderGraph &graph, std::vector<GraphUpload> &uploads,
        const SurfaceOutput &surface, const DepthHierarchyOutput &hierarchy, const ReflectionHistory &history,
        const ScreenAbi::ReflectionControls &plan, TextureId target, const ForwardPrograms &programs)
    {
        constexpr auto source = GraphUploadSource::ForwardView;
        const auto controls = AddScreenControls(graph, plan, uploads, source);
        if (const auto *error = std::get_if<GraphError>(&controls))
        {
            return *error;
        }
        // 两项导入都沿前驱图的只读终态. D32 限定 depth aspect, 以便原生状态和实际采样范围相符.
        auto color = graph.ImportTexture(history.color, RHI::ResourceStates::ShaderResource);
        if (const auto *error = std::get_if<GraphError>(&color))
        {
            return *error;
        }
        auto depth = graph.ImportTexture(history.depth, SampledState(TextureAspect::Depth),
                                         TextureRange{.aspect = TextureAspect::Depth});
        if (const auto *error = std::get_if<GraphError>(&depth))
        {
            return *error;
        }
        const auto role = surface.flags.IsValid() ? Shader::ProductShader::ScreenReflectionTraceGBuffer :
            Shader::ProductShader::ScreenReflectionTrace;
        return AddScreenImagePass(graph, uploads, "Screen reflection trace",
            {.depth = hierarchy.depth, .surface = surface.normalMaterial, .flags = surface.flags, .depthRange = {},
             .viewport = {.extent = hierarchy.sourceRect.extent}, .pipeline = programs.FindPipeline({role, 0}).Get(),
             .uploadedControls = std::get<BufferId>(controls), .controlSlot = ScreenReflectionControlSlot,
             .historyColor = std::get<TextureId>(color), .historyDepth = std::get<TextureId>(depth)},
            target, {}, {.coverage = WriteCoverage::Full}, source);
    }

    std::optional<ScreenAbi::ContactShadowControls> PlanContactShadows(ContactShadowQuality quality,
        const ForwardWorkingSource &source, const std::array<float, 3> &toLight) noexcept
    {
        assert(quality == ContactShadowQuality::Low || quality == ContactShadowQuality::High);
        const auto &camera = source.camera;
        ScreenAbi::ContactShadowControls result{};
        constexpr double limit = (std::numeric_limits<float>::max)();
        for (std::size_t column = 0; column < 4; ++column)
        {
            for (std::size_t row = 0; row < 4; ++row)
            {
                const auto forward = camera.renderClipFromView[4 * column + row];
                const auto inverse = camera.viewFromRenderClip[4 * column + row];
                if (!(std::abs(forward) <= limit && std::abs(inverse) <= limit))
                {
                    return std::nullopt;
                }
                result.renderClipFromView[column].value[row] = static_cast<float>(forward);
                result.viewFromRenderClip[column].value[row] = static_cast<float>(inverse);
            }
        }
        // 方向由已编码的阴影组给出, 仅旋转到观察空间. 归一化使步长仍以米为单位.
        std::array<double, 3> viewDirection{};
        for (std::size_t row = 0; row < viewDirection.size(); ++row)
        {
            viewDirection[row] = camera.viewFromWorld[row] * toLight[0] +
                camera.viewFromWorld[4 + row] * toLight[1] + camera.viewFromWorld[8 + row] * toLight[2];
        }
        const auto length = std::hypot(viewDirection[0], viewDirection[1], viewDirection[2]);
        assert(length > 0.0);
        result.directionDistance = {static_cast<float>(viewDirection[0] / length),
            static_cast<float>(viewDirection[1] / length), static_cast<float>(viewDirection[2] / length), 0.30f};
        result.biasThickness = {0.02f, 0.04f};
        const auto extent = source.layout.rect.extent;
        result.extentSteps = {extent.width, extent.height, quality == ContactShadowQuality::Low ? 8u : 16u, 0};
        return result;
    }

    GraphResult<TextureId> AddContactShadows(RenderGraph &graph, std::vector<GraphUpload> &uploads,
        const DepthHierarchyOutput &hierarchy, const ScreenAbi::ContactShadowControls &plan,
        const ForwardPrograms &programs)
    {
        // 常量上传与追踪同属普通 View. 即使另一读者把层级延伸到更高 mip, 本 Pass 的 SRV 也只开放第零级.
        constexpr auto source = GraphUploadSource::ForwardView;
        const auto controls = AddScreenControls(graph, plan, uploads, source);
        if (const auto *error = std::get_if<GraphError>(&controls))
        {
            return *error;
        }
        const auto extent = hierarchy.sourceRect.extent;
        const auto target = graph.CreateTexture({.width = extent.width, .height = extent.height,
            .format = RHI::Format::R8_UNORM, .debugName = "Contact shadow visibility", .isRenderTarget = true});
        if (const auto *error = std::get_if<GraphError>(&target))
        {
            return *error;
        }
        const auto pipeline = programs.FindPipeline({Shader::ProductShader::ScreenContactShadow, 0});
        return AddScreenImagePass(graph, uploads, "Screen contact shadows",
            {.depth = hierarchy.depth, .depthRange = {}, .viewport = {.extent = extent},
             .pipeline = pipeline.Get(), .uploadedControls = std::get<BufferId>(controls),
             .controlSlot = ScreenContactControlSlot},
            std::get<TextureId>(target), {}, {.coverage = WriteCoverage::Full}, source);
    }
}
