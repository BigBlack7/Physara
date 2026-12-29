#include "Display.hpp"

/// @file
/// @brief 编排颜色分级, 抗锯齿及缩放, 只由本图最终消费者决定其活性.

#include <algorithm>
#include <cassert>
#include <limits>
#include <new>
#include <utility>

#include <DisplayPost/Bindings.hpp>
#include <ForwardDisplay/Bindings.hpp>

namespace Physara::Renderer::PostProcess
{
    static constexpr auto LutBoundary = RHI::ResourceStates::Common;

    DisplayDevice::DisplayDevice(RHI::Device &device, std::array<std::filesystem::path, 4> paths)
        : m_Device(device), m_Paths(std::move(paths))
    {
    }

    using Shader::ProductShader;
    static constexpr std::array DisplayRoles{ProductShader::ForwardDisplay, ProductShader::DisplayColorGrading,
        ProductShader::DisplayFxaa, ProductShader::DisplayScale};
    static constexpr std::array<std::string_view, 4> DisplayNames{
        "Forward display clamp", "Display color grading", "Display FXAA", "Display scale"};

    bool DisplayDevice::IsRole(ProductShader role) noexcept
    {
        return std::ranges::find(DisplayRoles, role) != DisplayRoles.end();
    }

    std::size_t DisplayDevice::ProgramIndex(ProductShader role) noexcept
    {
        const auto index = std::ranges::find(DisplayRoles, role);
        assert(index != DisplayRoles.end());
        return static_cast<std::size_t>(index - DisplayRoles.begin());
    }

    DisplayDevice::Requests DisplayDevice::SelectStages(const ViewLayouts &layouts, DisplaySettings settings) noexcept
    {
        const bool physical = settings.profile == DisplayProfile::AcesSdr;
        const bool fxaa = settings.antiAliasing == AntiAliasing::Fxaa;
        const bool scale = layouts.render != layouts.display;
        Requests result{};
        result.keys[result.count++] = {physical ? ProductShader::DisplayColorGrading : ProductShader::ForwardDisplay,
                                      std::size_t(!fxaa && !scale)};
        if (fxaa)
        {
            result.keys[result.count++] = {ProductShader::DisplayFxaa, std::size_t(!scale)};
        }
        if (scale)
        {
            result.keys[result.count++] = {ProductShader::DisplayScale, 1};
        }
        return result;
    }

    // 阶段由包内逻辑入口辨别. FXAA 和缩放的活动槽相同, 仍各自匹配源身份.
    void DisplayDevice::PrepareStage(ProgramTable &programs, Detail::ShaderPipelineRequest key,
                                     const Shader::ProductPackages &packages)
    {
        static constexpr std::array<std::string_view, 4> Grade{
            "displayRects", "sourceColor", "colorLut", "linearSampler"};
        static constexpr std::array<std::string_view, 3> Filter{"displayRects", "sourceColor", "linearSampler"};
        namespace ClampAbi = Shader::Generated::ForwardDisplay;
        const auto index = ProgramIndex(key.role);
        const auto stage = static_cast<Stage>(index);
        auto &program = programs[index];
        auto &binding = m_Layouts[index];
        if (!program.shaders.vertex)
        {
            const Shader::ExpectedActiveResources resources{Shader::Stage::Fragment, 0,
                stage == Stage::Grade ? std::span<const std::string_view>(Grade) :
                                        std::span<const std::string_view>(Filter)};
            const auto expected = stage == Stage::Clamp ? std::span<const Shader::ExpectedActiveResources>{} :
                std::span(&resources, 1);
            auto shaders = Detail::LoadProductProgram(m_Device, key.role, m_Paths[index], packages,
                stage == Stage::Clamp ? ClampAbi::AbiHash : Abi::AbiHash, expected);
            if (const auto *error = std::get_if<Detail::ProductProgramFailure>(&shaders))
            {
                // 线性与 sRGB 目标使用同一阶段包. 将加载首因连同阶段名称交给帧前准备器.
                Detail::RejectProductProgram(DisplayNames[index], *error);
            }
            if (!binding)
            {
                // 已验证的角色配方固定, 所有代共用同一个布局对象供实际 BindSet 使用.
                auto layout = stage == Stage::Clamp ? ClampAbi::MakeBindingLayouts().front() :
                                                      Abi::MakeBindingLayouts().front();
                if (stage == Stage::Fxaa || stage == Stage::Scale)
                {
                    std::erase_if(layout.bindings, [](const auto &item)
                    {
                        return item.type == RHI::ResourceType::Texture_SRV && item.slot == 1;
                    });
                }
                binding = m_Device.CreateBindingLayout(layout);
                if (!binding)
                {
                    throw Core::BoundedText("Cannot create display binding layout");
                }
            }
            program.shaders = std::get<Shader::RhiProgram>(std::move(shaders));
        }
        // 同一角色的两种目标共用 Shader 和绑定布局, 只有附件格式不同的 Pipeline 要分别链接.
        auto &pipeline = program.variants[key.variant];
        if (!pipeline)
        {
            const auto format = key.variant ? OutputFormat : LinearFormat;
            RHI::GraphicsPipelineDesc desc;
            desc.SetVertexShader(program.shaders.vertex.Get()).SetFragmentShader(program.shaders.fragment.Get())
                .AddBindingLayout(binding.Get());
            desc.renderState.depthStencilState.DisableDepthTest().DisableDepthWrite().DisableStencil();
            desc.renderState.rasterState.SetCullMode(RHI::RasterCullMode::None);
            pipeline = m_Device.CreateGraphicsPipeline(desc, RHI::FramebufferInfo().AddColorFormat(format));
            if (!pipeline)
            {
                Core::BoundedText issue("Cannot link ");
                issue.Append(DisplayNames[index]);
                throw issue;
            }
        }
    }

    // 中性表有独立缓存位. 非中性表命中时移到首位, 未命中时先完整创建, 再换下最久未使用的表.
    // 即使表被换下, 已准备的帧仍持有原纹理和录制所需的像素.
    std::shared_ptr<ResidentLut> DisplayDevice::PrepareLut(const ColorGradingSettings &settings)
    {
        if (settings == ColorGradingSettings{})
        {
            if (!m_NeutralLut)
            {
                m_NeutralLut = CreateLut(settings);
            }
            return m_NeutralLut;
        }
        for (auto &entry : m_RecentLuts)
        {
            if (entry && entry->settings == settings)
            {
                std::swap(entry, m_RecentLuts.front());
                return m_RecentLuts.front();
            }
        }
        auto entry = CreateLut(settings);
        m_RecentLuts.back() = std::move(m_RecentLuts.front());
        m_RecentLuts.front() = entry;
        return entry;
    }

    std::shared_ptr<ResidentLut> DisplayDevice::CreateLut(const ColorGradingSettings &settings)
    {
        auto entry = std::make_shared<ResidentLut>();
        entry->settings = settings;
        entry->texture = m_Device.CreateTexture({.width = LutAtlasEdge, .height = LutAtlasEdge,
            .format = LinearFormat, .debugName = "ACES SDR color grading LUT",
            .initialState = LutBoundary, .keepInitialState = true});
        if (!entry->texture)
        {
            throw Core::BoundedText("Device rejected the ACES color grading LUT texture");
        }
        auto baked = BakeColorLut(settings);
        if (baked.pixels.empty())
        {
            throw Core::BoundedText("ACES color grading LUT produced non-finite color");
        }
        entry->inputTransform = baked.inputTransform;
        entry->pendingPixels = std::make_shared<const std::vector<LutTexel>>(std::move(baked.pixels));
        return entry;
    }

    std::optional<Core::BoundedText> DisplayDevice::PrepareInputs(DisplayFrame &frame, const ViewLayouts &layouts,
                                                                 DisplaySettings settings)
    try
    {
        const bool physical = settings.profile == DisplayProfile::AcesSdr;
        const bool fxaa = settings.antiAliasing == AntiAliasing::Fxaa;
        const bool scale = layouts.render != layouts.display;
        DisplayFrame candidate;
        candidate.m_Layouts = layouts;
        if (physical || scale)
        {
            if (!m_Sampler)
            {
                m_Sampler = m_Device.CreateSampler(
                    RHI::SamplerDesc().SetAllFilters(true).SetAllAddressModes(RHI::SamplerAddressMode::Clamp));
                if (!m_Sampler)
                {
                    return Core::BoundedText("Device rejected the display linear sampler");
                }
            }
            const auto &render = layouts.render.rect;
            const auto &output = layouts.display.rect;
            candidate.m_Sampler = m_Sampler;
            candidate.m_Rects.renderRect = {render.x, render.y, render.extent.width, render.extent.height};
            candidate.m_Rects.outputRect = {output.x, output.y, output.extent.width, output.extent.height};
            candidate.m_Rects.renderExtent = {layouts.render.outputExtent.width, layouts.render.outputExtent.height};
            candidate.m_Rects.encodeLuma = fxaa ? 1u : 0u;
        }
        if (physical)
        {
            // 图上传回调借用像素. 即使另一个槽先确认了同一张表, 本槽的回调仍须能读到原字节.
            candidate.m_Lut = PrepareLut(settings.colorGrading);
            candidate.m_LutPixels = candidate.m_Lut->pendingPixels;
            const auto &table = *candidate.m_Lut;
            for (std::size_t column = 0; column < table.inputTransform.value.size(); ++column)
            {
                candidate.m_Rects.gradeInput[column].value = table.inputTransform.value[column];
                candidate.m_Rects.gradeInputResidual[column].value = table.inputTransform.residual[column];
            }
            candidate.m_Rects.gradeContrast = static_cast<float>(table.settings.contrast);
            // 零饱和度有专用灰阶端点. 正请求收窄时保留正正规值, 使 Shader 与烘焙选择同一端点语义.
            const auto saturation = table.settings.saturation;
            candidate.m_Rects.gradeSaturation = saturation == 0.0 ? 0.0f :
                std::max(static_cast<float>(saturation), std::numeric_limits<float>::min());
            candidate.m_Rects.gradeContrastResidual = static_cast<float>(
                table.settings.contrast - candidate.m_Rects.gradeContrast);
            candidate.m_Rects.gradeSaturationResidual = static_cast<float>(
                saturation - candidate.m_Rects.gradeSaturation);
        }
        frame = std::move(candidate);
        return std::nullopt;
    }
    catch (const Core::BoundedText &error)
    {
        return error;
    }
    catch (const std::bad_alloc &)
    {
        return Core::BoundedText("Display preparation allocation failed");
    }

    void DisplayDevice::BindStages(DisplayFrame &frame, const ProgramTable &programs,
                                   DisplaySettings settings) const noexcept
    {
        assert(frame.m_StageCount == 0);
        const auto requests = SelectStages(frame.m_Layouts, settings);
        for (const auto key : requests.Stages())
        {
            const auto index = ProgramIndex(key.role);
            const auto &pipeline = programs[index].variants[key.variant];
            assert(pipeline && m_Layouts[index]);
            frame.m_Stages[frame.m_StageCount++] = {key.role, DisplayNames[index], m_Layouts[index], pipeline};
        }
    }

    std::size_t DisplayFrame::UploadBytes() const noexcept
    {
        return LutUploadBytes() + (m_Sampler ? sizeof(m_Rects) : 0);
    }

    std::size_t DisplayFrame::UploadCount() const noexcept
    {
        return std::size_t(LutUploadBytes() != 0) + std::size_t(bool(m_Sampler));
    }

    std::size_t DisplayFrame::LutUploadBytes() const noexcept
    {
        return m_LutPixels && m_Lut->pendingPixels ? m_LutPixels->size() * sizeof(LutTexel) : 0;
    }

    /// @brief 在候选声明内传递首个图错误, 调用者放弃部分声明的图.
    template <typename T>
    static T TakeGraph(GraphResult<T> result)
    {
        if (const auto *error = std::get_if<GraphError>(&result))
        {
            throw *error;
        }
        return std::get<T>(std::move(result));
    }

    GraphResult<TextureId> DisplayFrame::DeclareLut(RenderGraph &graph, std::vector<GraphUpload> &uploads) const
    try
    {
        if (!m_Lut)
        {
            return TextureId{};
        }
        // 若别的完整图已确认同一表, 当前候选可直接导入, 保留所借字节直至其回调都已结束.
        const bool needsWrite = bool(m_Lut->pendingPixels);
        const auto version = TakeGraph(graph.ImportTexture(m_Lut->texture, {LutBoundary, LutBoundary, !needsWrite}));
        if (!needsWrite)
        {
            return version;
        }
        assert(m_LutPixels);
        return TakeGraph(AddTextureUpload(graph, version, std::as_bytes(std::span(*m_LutPixels)),
            LutAtlasEdge * sizeof(LutTexel), uploads)).texture;
    }
    catch (const GraphError &failure)
    {
        return failure;
    }

    /// @brief 本图授权的源与常量, 设备句柄由 DisplayFrame 持有至提交后安全复用.
    struct PassData
    {
        TextureId input;
        TextureId lut;
        BufferId rects;
        RHI::Sampler *sampler;
        RHI::BindingLayout *layout;
        RHI::GraphicsPipeline *pipeline;
    };

    /// @brief 在同一图内为实际阶段绑定已定义的输入范围, 并完整写入目标画布.
    static DisplayPassOutput AddDisplayPass(RenderGraph &graph, const DisplayStage &stage,
                                            PassData data, TextureId target)
    {
        TextureId written;
        const auto passId = TakeGraph(graph.AddPass<PassData>(stage.name,
            [&](PassBuilder &builder, PassData &pass)
            {
                pass = data;
                written = builder.Write(target, GraphUsage::ColorAttachment,
                    {.load = LoadOp::Discard, .coverage = WriteCoverage::Full});
                return written.IsValid() && builder.Read(data.input, GraphUsage::Sampled) &&
                    (!data.rects.IsValid() || builder.Read(data.rects, GraphUsage::ConstantBuffer)) &&
                    (!data.lut.IsValid() || builder.Read(data.lut, GraphUsage::Sampled));
            }, +[](PassResources &resources, const PassData &pass, RHI::CommandList &commands) noexcept -> GraphFailure
            {
                auto *framebuffer = resources.Framebuffer();
                RHI::GraphicsState state;
                state.SetFramebuffer(framebuffer).SetPipeline(pass.pipeline).AddBindingSet(resources.BindingSet(0));
                state.viewport.AddViewport(framebuffer->GetFramebufferInfo().GetViewport());
                resources.SetGraphicsState(commands, state);
                commands.Draw(RHI::DrawArguments().SetVertexCount(3).SetInstanceCount(1));
                return std::nullopt;
            }, +[](PassPreparation &preparation, const PassData &pass) -> GraphFailure
            {
                const auto source = preparation.SampledTexture(0, pass.input);
                if (!source)
                {
                    return std::nullopt;
                }
                if (!pass.rects.IsValid())
                {
                    static_cast<void>(preparation.CreateBindingSet(*pass.layout, std::span(&*source, 1)));
                    return std::nullopt;
                }
                const auto rects = preparation.ReadBuffer(0, pass.rects, GraphUsage::ConstantBuffer);
                if (!rects)
                {
                    return std::nullopt;
                }
                std::array<RHI::BindingSetItem, 4> items{*source, *rects,
                    RHI::BindingSetItem::Sampler(0, pass.sampler)};
                std::size_t count = 3;
                if (pass.lut.IsValid())
                {
                    const auto lut = preparation.SampledTexture(1, pass.lut);
                    if (!lut)
                    {
                        return std::nullopt;
                    }
                    items[count++] = *lut;
                }
                static_cast<void>(preparation.CreateBindingSet(*pass.layout, std::span(items.data(), count)));
                return std::nullopt;
            }));
        return {passId, written};
    }

    GraphResult<DisplayOutput> DisplayFrame::Declare(RenderGraph &graph, std::vector<GraphUpload> &uploads,
                                                    TextureId working, TextureId lut) const
    try
    {
        assert(m_StageCount != 0 && lut.IsValid() == bool(m_Lut));
        BufferId rects;
        if (m_Sampler)
        {
            const auto target = TakeGraph(graph.CreateBuffer({.byteSize = sizeof(m_Rects),
                .debugName = "Display rectangles and grading", .isConstantBuffer = true}));
            rects = TakeGraph(AddBufferUpload(graph, target, std::as_bytes(std::span(&m_Rects, 1)), uploads));
        }
        // 前一阶段的写版本是后一阶段唯一的颜色输入. 只有末级改用显示画布和 sRGB 附件.
        DisplayOutput output{.lut = lut};
        TextureId current = working;
        for (std::size_t index = 0; index < m_StageCount; ++index)
        {
            const auto &stage = m_Stages[index];
            const bool final = index + 1 == m_StageCount;
            const auto extent = final ? m_Layouts.display.outputExtent : m_Layouts.render.outputExtent;
            const auto target = TakeGraph(graph.CreateTexture({.width = extent.width, .height = extent.height,
                .format = final ? OutputFormat : LinearFormat,
                .debugName = final ? "Forward viewport color" : "Display linear intermediate", .isRenderTarget = true,
                .initialState = final ? RHI::ResourceStates::ShaderResource : RHI::ResourceStates::Unknown,
                .keepInitialState = final}));
            const bool clamp = index == 0 && !m_Lut;
            const auto drawn = AddDisplayPass(graph, stage, {current, index == 0 ? lut : TextureId{},
                clamp ? BufferId{} : rects, m_Sampler.Get(), stage.layout.Get(), stage.pipeline.Get()}, target);
            switch (stage.role)
            {
            case ProductShader::DisplayFxaa: output.fxaa = drawn; break;
            case ProductShader::DisplayScale: output.scale = drawn; break;
            default: output.transform = drawn; break;
            }
            current = drawn.color;
        }
        return output;
    }
    catch (const GraphError &failure)
    {
        return failure;
    }

    void DisplayFrame::Confirm() noexcept
    {
        if (m_LutPixels)
        {
            // 只释放设备的待写引用. 已准备槽仍各自拥有其图所借用的字节.
            m_Lut->pendingPixels.reset();
        }
    }

    void DisplayFrame::ReleasePayload() noexcept
    {
        m_LutPixels.reset();
    }
}
