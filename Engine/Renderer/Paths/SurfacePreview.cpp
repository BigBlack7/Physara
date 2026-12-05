#include "Forward.hpp"
#include "ScreenInputs.hpp"

/// @file
/// @brief 将主 View 的透明前表面或过滤后可见性编码为 UI 颜色. 屏幕 AO 通道读取普通光照的同图输出.

#include <algorithm>
#include <bit>
#include <cassert>
#include <charconv>
#include <utility>

#include <SurfacePreview/Bindings.hpp>

#include "../Materials/StaticGpu.hpp"

namespace Physara::Renderer
{
    namespace PreviewAbi = Shader::Generated::SurfacePreview;
    using Shader::ProductShader;

    static_assert(std::uint32_t(SurfacePreviewMode::BaseColor) == PreviewAbi::PreviewBaseColor &&
                  std::uint32_t(SurfacePreviewMode::Occlusion) == PreviewAbi::PreviewOcclusion &&
                  std::uint32_t(SurfacePreviewMode::Normal) == PreviewAbi::PreviewNormal &&
                  std::uint32_t(SurfacePreviewMode::Roughness) == PreviewAbi::PreviewRoughness &&
                  std::uint32_t(SurfacePreviewMode::Metallic) == PreviewAbi::PreviewMetallic &&
                  std::uint32_t(SurfacePreviewMode::Emission) == PreviewAbi::PreviewEmission &&
                  std::uint32_t(SurfacePreviewMode::Route) == PreviewAbi::PreviewRoute);

    // 两个通道都读同一套基底字段. Deferred 沿 G1/G3 路由, 前向预览则使用紧凑附件.
    static bool IsCommonSurfaceChannel(SurfacePreviewMode mode) noexcept
    {
        return mode == SurfacePreviewMode::Normal || mode == SurfacePreviewMode::Roughness;
    }

    // 深度直接读取 D32. 已有 GBuffer 通道沿用原混合类型配方.
    static Detail::ShaderPipelineRequest PreviewKey(SurfacePreviewMode mode, bool compact = false) noexcept
    {
        using enum SurfacePreviewMode;
        switch (mode)
        {
        case Depth: return {ProductShader::SurfaceDepthPreview, 0};
        case DepthHierarchy: return {ProductShader::ScreenDepthMipPreview, 0};
        case ScreenAo: return {ProductShader::ScreenAmbientOcclusionPreview, 0};
        default: return {compact ? ProductShader::ScreenSurfacePreview : ProductShader::SurfaceGBufferPreview, 0};
        }
    }

    void ForwardRenderer::RequestSurfacePreview(const ForwardFrame &frame, SurfacePreviewRequest request) noexcept
    {
        assert(m_Resources && frame.m_Data && frame.m_Data->planned[0]);
        const auto &prepared = frame.m_Data->views.front();
        const auto extent = prepared.source.layout.rect.extent;
        const bool hierarchy = request.mode == SurfacePreviewMode::DepthHierarchy;
        const bool common = IsCommonSurfaceChannel(request.mode) || hierarchy;
        if (hierarchy && request.mip >= Detail::ScreenMipCount(extent))
        {
            return;
        }
        const auto add = [&](Detail::ShaderPipelineRequest key) { m_Resources->shaderDemand.Add(key, false); };
        if (request.mode == SurfacePreviewMode::ScreenAo)
        {
            if (prepared.aoPlan)
            {
                add(PreviewKey(request.mode));
            }
            return;
        }
        const auto pathNeeds = [&](OpaquePath path, const ViewResourceNeeds &needs)
        {
            const bool deferred = path == OpaquePath::Deferred;
            if (!common && !deferred && request.mode != SurfacePreviewMode::Depth)
            {
                return;
            }
            add(PreviewKey(request.mode, common && !deferred && !hierarchy));
            if (hierarchy)
            {
                add({Detail::HierarchyBaseRole(deferred), 0});
                if (request.mip != 0)
                {
                    add({ProductShader::ScreenDepthReduce, 0});
                }
            }
            if (common && !deferred && !needs.NeedsForwardSurface() && !prepared.aoPlan && !prepared.contactPlan && !prepared.reflectionControls)
            {
                // 任一普通表面计划可供复用. 实际候选失去表面时, 由收尾补办预览等深重画键.
                for (const auto &draw : prepared.draws)
                {
                    add(Detail::CompactSurfaceShader(draw, false, true));
                }
            }
        };
        pathNeeds(prepared.source.opaquePath, prepared.needs);
        if (prepared.alternate && !prepared.alternate->failure)
        {
            pathNeeds(prepared.alternate->path, prepared.alternate->needs);
        }
    }

    std::variant<PreparedSurfacePreview, ForwardFailure> ForwardRenderer::PrepareSurfacePreview(
        const ForwardFrame &frame, const PreparedView &view, SurfacePreviewRequest request,
        AmbientOcclusionReason aoFallback, bool skipContact, bool skipReflection) noexcept
    {
        assert(frame.m_Data && frame.m_Data->shaders && m_Resources);
        // 选路已结束. 请求尚未切换时, 只有本轮实际准备的主 View 能决定可读的表面.
        const auto &prepared = frame.m_Data->views.front();
        const auto mode = request.mode;
        if (mode > SurfacePreviewMode::ScreenAo || !IsLitPreview(prepared.source.mode) ||
            prepared.source.directionalCascades != 0 || prepared.source.localShadow)
        {
            return ForwardFailure{ViewSettingReason::SceneOutputUnavailable,
                                  Core::BoundedText("Surface preview requires the current lit View")};
        }
        const bool hierarchy = mode == SurfacePreviewMode::DepthHierarchy;
        const bool ao = mode == SurfacePreviewMode::ScreenAo;
        const bool useAo = prepared.aoPlan && aoFallback == AmbientOcclusionReason::None;
        const bool useContact = prepared.contactPlan && !skipContact;
        const bool capture = !skipReflection && frame.RequestsReflectionCapture(0);
        const bool trace = capture && frame.TracesReflections(0, useAo, useContact);
        const bool dof = frame.DepthOfFieldForGraph(prepared, useAo, useContact, capture, trace) == DepthOfFieldState::Physical;
        if (ao && !useAo)
        {
            const auto reason = aoFallback == AmbientOcclusionReason::None ? prepared.aoReceipt.reason : aoFallback;
            return ForwardFailure{ViewSettingReason::SceneOutputUnavailable,
                Core::BoundedText(DescribeAmbientOcclusionReason(reason))};
        }
        const bool common = IsCommonSurfaceChannel(mode) || hierarchy;
        const bool deferred = prepared.needs.deferredLighting;
        if (mode != SurfacePreviewMode::Depth && !ao && !common && !deferred)
        {
            return ForwardFailure{ViewSettingReason::SceneOutputUnavailable,
                                  Core::BoundedText("Current path has no Deferred GBuffer")};
        }
        const auto sourceExtent = prepared.source.layout.rect.extent;
        const auto mipCount = Detail::ScreenMipCount(sourceExtent);
        ViewExtent mipExtent = ao ? sourceExtent : ViewExtent{};
        if (hierarchy)
        {
            if (request.mip >= mipCount)
            {
                Core::BoundedText reason("Screen depth mip out of range. Available levels: 0 to ");
                char digits[12];
                const auto number = std::to_chars(digits, digits + sizeof(digits), mipCount - 1);
                reason.Append(std::string_view(digits, static_cast<std::size_t>(number.ptr - digits)));
                return ForwardFailure{ViewSettingReason::InvalidViewRequest, reason};
            }
            mipExtent = Detail::ScreenMipExtent(sourceExtent, request.mip);
        }
        auto needs = prepared.needs;
        needs.screen.surface |= common;
        if (hierarchy)
        {
            needs.screen.highestMip = std::max(needs.screen.highestMip.value_or(0), request.mip);
        }
        // 预览与主图共用单路额度. 折射, 雾和景深仍按主图的消费计费, 预览按自身读端取得表面.
        const auto display = ResolveDisplaySettings(prepared.source.mode, view.requestedAa);
        if (common)
        {
            if (const auto failure = CheckAttachments(view.layouts.render.outputExtent, view.layouts.display.outputExtent,
                display, view.layouts.render != view.layouts.display, needs, 1, true))
            {
                return *failure;
            }
        }
        if (const auto failure = CheckPreparedAttachmentBytes(prepared, view.layouts, needs, display,
            {.heightFog = prepared.heightFogControls.has_value(), .surfacePreview = true,
             .ambientOcclusion = useAo, .contactShadows = useContact,
             .reflectionCapture = capture, .reflectionTrace = trace,
             .depthOfField = dof}))
        {
            return ForwardFailure{failure->reason, Core::BoundedText("Surface preview exceeds the View attachment budget")};
        }
        if (mode == SurfacePreviewMode::Depth &&
            (m_Device.QueryFormatSupport(Detail::DepthFormat) & RHI::FormatSupport::ShaderSample) == 0)
        {
            return ForwardFailure{ViewSettingReason::SceneAttachmentLimit,
                                  Core::BoundedText("Device cannot sample the main D32 surface")};
        }
        const auto &programs = frame.m_Data->shaders->programs;
        const auto unavailable = [&](Detail::ShaderPipelineRequest key) -> std::optional<ForwardFailure>
        {
            if (programs.FindPipeline(key))
            {
                return std::nullopt;
            }
            return m_Resources->CheckSwitchShader(key).value_or(ForwardFailure{
                ViewSettingReason::ShaderPending, Core::BoundedText("Waiting for the frame's surface preview program")});
        };
        const bool compact = common && !deferred;
        const auto key = PreviewKey(mode, compact && !hierarchy);
        if (auto failure = unavailable(key))
        {
            return *failure;
        }
        if (compact && !useAo && !useContact && !trace && !prepared.needs.NeedsForwardSurface() && !prepared.batches.empty())
        {
            // 等深重画还需要同一覆盖及等深胜出次序. ABI 就绪只能证明绑定兼容, 几何配对另行核对正式内容.
            const auto mismatch = [&](ProductShader role) -> std::optional<ForwardFailure>
            {
                if (m_Resources->MatchesInstalledPreviewGeometry(role, programs.ProgramContent(role)))
                {
                    return std::nullopt;
                }
                Core::BoundedText detail("Surface preview coverage cannot be matched for ");
                detail.Append(Shader::FindProductProgram(role)->name);
                return ForwardFailure{ViewSettingReason::SceneOutputUnavailable, detail};
            };
            if (prepared.needs.NeedsEarlyDepth())
            {
                if (auto failure = mismatch(ProductShader::StaticDepth))
                {
                    return *failure;
                }
            }
            std::bitset<Shader::ProductShaderCount> verifiedColors;
            bool requestRedraw = false;
            for (const auto &batch : prepared.batches)
            {
                const auto &draw = prepared.draws[batch.firstDraw];
                const auto color = Detail::OpaqueColorShader(prepared, draw).role;
                const auto index = std::size_t(color);
                if (!verifiedColors[index])
                {
                    if (auto failure = mismatch(color))
                    {
                        return *failure;
                    }
                    verifiedColors.set(index);
                }
            }
            // 普通颜色已无需紧凑表面时, 在 Open 前按剩余额度补齐预览独占的等深重画键.
            for (const auto &batch : prepared.batches)
            {
                const auto redraw = Detail::CompactSurfaceShader(prepared.draws[batch.firstDraw], false, true);
                if (!programs.FindPipeline(redraw) && !m_Resources->shaderDemand.Contains(redraw))
                {
                    m_Resources->shaderDemand.Add(redraw, false);
                    requestRedraw = true;
                }
            }
            if (requestRedraw)
            {
                ContinueShaderPreparation();
            }
            for (const auto &batch : prepared.batches)
            {
                if (auto failure = unavailable(Detail::CompactSurfaceShader(prepared.draws[batch.firstDraw], false, true)))
                {
                    return *failure;
                }
            }
            if (auto failure = mismatch(ProductShader::StaticForwardSurface))
            {
                return *failure;
            }
        }
        if (hierarchy)
        {
            if (auto failure = unavailable({Detail::HierarchyBaseRole(deferred), 0}))
            {
                return *failure;
            }
            if (request.mip != 0)
            {
                if (auto failure = unavailable({ProductShader::ScreenDepthReduce, 0}))
                {
                    return *failure;
                }
            }
        }
        return PreparedSurfacePreview(request, programs.FindPipeline(key), compact, mipExtent);
    }

    PreparedSurfacePreview::PreparedSurfacePreview(SurfacePreviewRequest request, RHI::GraphicsPipelineHandle pipeline,
        bool compact, ViewExtent mipExtent) noexcept
        : m_Request(request), m_Pipeline(std::move(pipeline)), m_Compact(compact), m_MipExtent(mipExtent)
    {
        // 路由值来自生产者的 ABI, 避免两个生成接口各自声明相同的位型.
        const PreviewAbi::PreviewControls controls{{std::uint32_t(request.mode), Detail::StaticAbi::CoreDeferredEligible,
            Detail::StaticAbi::SurfaceUnlit, Detail::StaticAbi::SurfaceForwardExtension}};
        m_Controls = std::bit_cast<decltype(m_Controls)>(controls);
    }

    std::size_t PreparedSurfacePreview::GraphStorageBytes() const noexcept
    {
        return m_Request.mode == SurfacePreviewMode::Depth ? 2048 : 2048 + 768;
    }

    std::optional<std::uint32_t> PreparedSurfacePreview::HierarchyMip() const noexcept
    {
        return m_Request.mode == SurfacePreviewMode::DepthHierarchy ? std::optional{m_Request.mip} : std::nullopt;
    }

    bool PreparedSurfacePreview::NeedsSurface() const noexcept
    {
        return m_Compact || m_Request.mode == SurfacePreviewMode::DepthHierarchy;
    }

    /// @brief Pass 只借用同一提交的已准备 Pipeline, 读取的每个图版本由声明授权.
    struct PreviewRaster
    {
        TextureId depth;
        std::array<TextureId, CoreGBufferOutput::Formats.size()> colors{};
        BufferId controls;
        ViewImageRect rect;
        RHI::GraphicsPipeline *pipeline{};
    };

    static constexpr TextureRange PreviewDepthRange{.aspect = TextureAspect::Depth};

    // 绑定与片元配方一致的采样集合. 解析或建组失败由 PassPreparation 锁存, 执行器在绘制前检查.
    static GraphFailure BindPreview(PassPreparation &preparation, const PreviewRaster &data)
    {
        auto &layout = *data.pipeline->GetDesc().bindingLayouts.front();
        if (data.depth.IsValid())
        {
            if (const auto depth = preparation.SampledTexture(Detail::PreviewDepthSlot, data.depth, PreviewDepthRange))
            {
                static_cast<void>(preparation.CreateBindingSet(layout, std::span(&*depth, 1)));
            }
            return {};
        }
        const auto params = preparation.ReadBuffer(Detail::PreviewControlsSlot, data.controls, GraphUsage::ConstantBuffer);
        if (!params)
        {
            return {};
        }
        std::array<RHI::BindingSetItem, CoreGBufferOutput::Formats.size() + 1> items;
        items.back() = *params;
        for (std::uint32_t i = 0; i < data.colors.size(); ++i)
        {
            const auto color = preparation.SampledTexture(Detail::PreviewGBufferSlot + i, data.colors[i]);
            if (!color)
            {
                return {};
            }
            items[i] = *color;
        }
        static_cast<void>(preparation.CreateBindingSet(layout, items));
        return {};
    }

    GraphResult<TextureId> PreparedSurfacePreview::Declare(RenderGraph &graph, const ForwardOutput &source,
        std::vector<GraphUpload> &uploads) const
    {
        PreviewRaster inputs{.rect = source.source.layout.rect, .pipeline = m_Pipeline.Get()};
        const auto extent = source.source.layout.outputExtent;
        const auto target = graph.CreateTexture({.width = extent.width, .height = extent.height,
            .format = Detail::DisplayFormat, .debugName = "Surface preview color", .isRenderTarget = true});
        if (const auto *error = std::get_if<GraphError>(&target))
        {
            return *error;
        }
        const TextureWriteOps clear{.load = LoadOp::Clear, .clearValue = RHI::Color(0.018f, 0.018f, 0.018f, 1.f)};
        if (ReadsAmbientOcclusion())
        {
            assert(source.ambientOcclusion);
            const auto &ao = *source.ambientOcclusion;
            return Detail::AddScreenImagePass(graph, uploads, "Screen AO preview",
                {.viewport = inputs.rect, .source = ao.sourceRect, .pipeline = m_Pipeline.Get(),
                 .visibility = ao.visibility}, std::get<TextureId>(target), {}, clear, GraphUploadSource::Other);
        }
        if (NeedsSurface())
        {
            assert(source.surface);
            Detail::ScreenImagePass screen{.viewport = inputs.rect, .source = inputs.rect, .pipeline = m_Pipeline.Get()};
            if (m_Request.mode == SurfacePreviewMode::DepthHierarchy)
            {
                // 组图先为全部读者声明一条前缀. 预览只读取同一纹理的所选级.
                assert(source.depthHierarchy && m_Request.mip < source.depthHierarchy->mipCount);
                screen.depth = source.depthHierarchy->depth;
                screen.depthRange.firstMip = m_Request.mip;
                screen.source.extent = m_MipExtent;
                screen.control = m_Request.mip;
            }
            else
            {
                screen.surface = source.surface->normalMaterial;
                screen.control = m_Request.mode == SurfacePreviewMode::Roughness ? 1u : 0u;
            }
            return Detail::AddScreenImagePass(graph, uploads, "Screen surface preview", screen,
                                              std::get<TextureId>(target), {}, clear, GraphUploadSource::Other);
        }
        if (m_Request.mode == SurfacePreviewMode::Depth)
        {
            // 折射覆盖可使同一像素的合成深度前移. 表面面板显示上游几何, 保留主 D32 的读依赖.
            inputs.depth = source.opaqueDepth;
        }
        else
        {
            assert(source.coreGBuffer && source.coreGBuffer->depth == source.opaqueDepth);
            inputs.colors = source.coreGBuffer->colors;
            const auto buffer = graph.CreateBuffer({.byteSize = m_Controls.size(), .debugName = "Surface preview controls",
                .isConstantBuffer = true});
            if (const auto *error = std::get_if<GraphError>(&buffer))
            {
                return *error;
            }
            const auto written = AddBufferUpload(graph, std::get<BufferId>(buffer), m_Controls, uploads);
            if (const auto *error = std::get_if<GraphError>(&written))
            {
                return *error;
            }
            inputs.controls = std::get<BufferId>(written);
        }

        // 目标和源共用渲染画布. 整张清背景后只绘制有效矩形, 片元按同一像素坐标取源 texel.
        TextureId result;
        const auto pass = graph.AddPass<PreviewRaster>("Surface preview", [&](PassBuilder &builder, auto &data)
        {
            data = inputs;
            if (data.depth.IsValid())
            {
                if (!builder.Read(data.depth, GraphUsage::Sampled, PreviewDepthRange))
                {
                    return false;
                }
            }
            else if (!builder.Read(data.controls, GraphUsage::ConstantBuffer) ||
                !std::ranges::all_of(data.colors, [&](auto color) { return builder.Read(color, GraphUsage::Sampled); }))
            {
                return false;
            }
            result = builder.Write(std::get<TextureId>(target), GraphUsage::ColorAttachment, clear);
            return result.IsValid();
        }, +[](PassResources &resources, const PreviewRaster &data, RHI::CommandList &commands) noexcept -> GraphFailure
        {
            const auto &rect = data.rect;
            RHI::GraphicsState state;
            state.SetPipeline(data.pipeline).SetFramebuffer(resources.Framebuffer()).AddBindingSet(resources.BindingSet(0));
            state.viewport.AddViewportAndScissorRect(RHI::Viewport(float(rect.x), float(rect.x + rect.extent.width),
                float(rect.y), float(rect.y + rect.extent.height), 0.f, 1.f));
            commands.SetGraphicsState(state);
            commands.Draw(RHI::DrawArguments().SetVertexCount(3).SetInstanceCount(1));
            return {};
        }, BindPreview);
        if (const auto *error = std::get_if<GraphError>(&pass))
        {
            return *error;
        }
        return result;
    }
}

namespace Physara::Renderer::Detail
{
    void ForwardPrograms::PrepareSurfacePreview(ForwardDevice &owner, ShaderPipelineRequest key,
                                                 const Shader::ProductPackages &packages)
    {
        const auto index = SurfacePreviewIndex(key.role);
        auto &pipeline = pipelines[SurfacePreviewPipelineBase + index];
        assert(!pipeline && key.variant == 0);
        auto loaded = LoadProductProgram(owner.device, key.role, owner.packagePaths.surfacePreviews[index],
            packages, PreviewAbi::AbiHash);
        if (const auto *failure = std::get_if<ProductProgramFailure>(&loaded))
        {
            RejectProductProgram(Shader::FindProductProgram(key.role)->name, *failure);
        }
        auto shaders = std::get<Shader::RhiProgram>(std::move(loaded));
        // 生成接口同时描述两种角色. 只保留当前程序使用的绑定, 常量 b0 和深度 t0 属于不同资源类型.
        auto previewLayouts = PreviewAbi::MakeBindingLayouts();
        auto &layout = previewLayouts.front();
        const bool depthOnly = key.role == ProductShader::SurfaceDepthPreview;
        std::erase_if(layout.bindings, [depthOnly](const auto &binding)
        {
            return (binding.type == RHI::ResourceType::Texture_SRV && binding.slot == PreviewDepthSlot) != depthOnly;
        });
        auto binding = owner.device.CreateBindingLayout(layout);
        if (!binding)
        {
            Reject(ViewSettingReason::ScenePipelineUnavailable, "Cannot create the surface preview layout");
        }
        RHI::GraphicsPipelineDesc desc;
        desc.SetVertexShader(shaders.vertex.Get()).SetFragmentShader(shaders.fragment.Get()).AddBindingLayout(binding.Get());
        desc.renderState.depthStencilState.DisableDepthTest().DisableDepthWrite().DisableStencil();
        desc.renderState.rasterState.SetCullMode(RHI::RasterCullMode::None).EnableScissor();
        auto ready = owner.device.CreateGraphicsPipeline(desc, RHI::FramebufferInfo().AddColorFormat(DisplayFormat));
        if (!ready)
        {
            Reject(ViewSettingReason::ScenePipelineUnavailable, "Cannot link the surface preview pipeline");
        }
        surfacePreviews[index] = std::move(shaders);
        pipeline = std::move(ready);
    }
}
