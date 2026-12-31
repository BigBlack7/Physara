#include "Forward.hpp"

#include <PickIcons/Data.hpp>
#include <PlacementSample/Data.hpp>
#include "ScreenInputs.hpp"

#include <algorithm>
#include <bit>
#include <cassert>
#include <new>
#include <utility>

#include <ImmediateGraphics.hpp>

#include "../Materials/StaticGpu.hpp"
#include "../PostProcess/DepthOfField.hpp"
#include "../PostProcess/HeightFog.hpp"
#include "../RenderGraph/GraphRanges.hpp"

/// @file
/// @brief 在同一图中登记共享上传及各 View 的几何, 阴影深度, 天空和显示转换.
/// 受光分支按准入组紧排深度层, 诊断只取选中组. 深度逐层写入或整体只读导入, 颜色 Pass 绑定连续数组视图.
/// 显式表面请求先写核心 MRT, 再按辅助覆盖更新 G1, G3 和 D32. Deferred 从这些最终版本着色,
/// 与 Forward+ 共用本 View 的 Froxel 上传. 薄壁与体积读取天空后的独立背景, 体积另读透明前 D32.
/// 两类折射 Draw 按入口几何写入同一后段深度. 排序混合用它测试遮挡, 高度雾用它定位代表面.
/// 透明后工作色依次经过有效的雾, TAA, 景深与 Bloom. 历史和显示变换读取各自阶段的 HDR.
/// SSR 在天空完成处截取历史. 其追踪和 Gaussian 使用当前图的局部栅格, 受光在透明合成前读取结果.

namespace Physara::Renderer
{
    using Detail::BufferBoundary;
    using Detail::DepthFormat;
    static constexpr TextureRange OpaqueDepthRange{.aspect = TextureAspect::Depth};
    using Detail::TextureBoundary;
    using Detail::WorkingFormat;

    ForwardFrame::ForwardFrame() noexcept = default;
    ForwardFrame::~ForwardFrame() = default;

    ForwardWorkCounts ForwardFrame::WorkCounts(std::size_t index) const noexcept
    {
        if (!m_Data)
        {
            return {};
        }
        const auto &view = m_Data->views[index];
        const auto &lights = view.activeLights;
        return {.draws = view.draws.size() + view.blend.draws.size() + view.refraction.draws.size(),
                .lights = lights ? std::size_t(lights->directionalCount) + lights->localCount : 0};
    }

    ForwardWorkCounts ForwardFrame::ExecutedWorkCounts(std::size_t index, const ForwardOutput &output,
                                                       const CompiledGraphPlan &plan) const noexcept
    {
        auto counts = WorkCounts(index);
        const auto &view = m_Data->views[index];
        if (view.needs.surfaceOnly)
        {
            return counts;
        }
        ForwardPassWork work{};
        for (const auto &batch : view.batches)
        {
            const auto &draw = view.draws[batch.firstDraw];
            if (view.needs.deferredLighting && view.materialRows[draw.material]->route ==
                Detail::OpaqueSurfaceRoute::CoreDeferred)
            {
                continue;
            }
            ++work.batches;
            work.records += batch.commandCount;
        }
        if (IsLivePass(plan, output.depthPass))
        {
            counts.depth = work;
        }
        if (IsLivePass(plan, output.colorPass))
        {
            counts.color = work;
        }
        const auto addPostColor = [&](PassId pass, const Detail::StaticDrawWork &post)
        {
            if (!IsLivePass(plan, pass))
            {
                return;
            }
            counts.color.batches += post.batches.size();
            for (const auto &batch : post.batches)
            {
                counts.color.records += batch.commandCount;
            }
        };
        addPostColor(output.refractionPass, view.refraction);
        addPostColor(output.blendPass, view.blend);
        return counts;
    }

    OpaqueWorkStatistics ForwardFrame::ExecutedOpaqueWork(std::size_t index, const ForwardOutput &output,
        const RenderGraph &graph, const CompiledGraphPlan &plan, TextureId preview) const noexcept
    {
        OpaqueWorkStatistics work;
        const auto &view = m_Data->views[index];
        // 同一材质行可被多个实例引用. 路由占比的分母按可绘实例表面计, 每个 DrawRecord 贡献一项.
        work.surfaceCount = view.draws.size();
        for (const auto &draw : view.draws)
        {
            const auto route = view.materialRows[draw.material]->route;
            work.extensionCount += route == Detail::OpaqueSurfaceRoute::OpaqueForwardExtension;
            work.unlitCount += route == Detail::OpaqueSurfaceRoute::Unlit;
        }
        // Forward 和 Forward+ 在普通颜色中画扩展, Deferred 在核心光照后用辅助批次重画.
        // 两者都由 colorPass 标识. 只写 GBuffer 或深度时不能据此确认扩展着色.
        if (IsLivePass(plan, output.colorPass))
        {
            work.executedExtensionCount = work.extensionCount;
        }

        // 这里的六种表面及颜色目标都是一层, 一 mip 的单样本栅格, 图版本共享各自的逻辑存储.
        const auto bytes = [&](TextureId resource) -> std::uint64_t
        {
            if (!resource.IsValid() || !std::ranges::any_of(plan.textures, [&](const auto &texture)
                { return texture.resource.Identity() == resource.Identity(); }))
            {
                return 0;
            }
            const auto &desc = graph.Textures()[resource.Identity().index].desc;
            const auto &format = RHI::GetFormatInfo(desc.format);
            assert(desc.mipLevels == 1 && desc.arraySize == 1 && desc.sampleCount == 1 && format.blockSize == 1);
            return std::uint64_t(desc.width) * desc.height * format.bytesPerBlock;
        };
        constexpr std::size_t gbufferCount = CoreGBufferOutput::Formats.size();
        // 合成色各版本沿用不透明工作色的存储. 深度统计仍按透明前 D32 结算.
        const auto hdrColor = output.composite ? output.composite->hdrColor : TextureId{};
        std::array<TextureId, gbufferCount + 2> ids{output.opaqueDepth, hdrColor};
        if (output.coreGBuffer)
        {
            std::ranges::copy(output.coreGBuffer->colors, ids.begin() + 2);
        }
        std::array<std::uint64_t, ids.size()> attachmentBytes{};
        std::ranges::transform(ids, attachmentBytes.begin(), bytes);
        work.depthBytes = attachmentBytes[0];
        work.workingColorBytes = attachmentBytes[1];
        std::copy_n(attachmentBytes.begin() + 2, gbufferCount, work.gbufferBytes.begin());
        // 预览颜色可能小于主画布. 从图描述取实际字节, 预览转换本身在下方的不透明统计边界之外.
        work.previewBytes = bytes(preview);

        for (const auto &pass : plan.passes)
        {
            if (!output.OwnsPass(pass.id) || pass.id.index > output.lastOpaquePass.index)
            {
                continue;
            }
            // 只计此生产范围实际使用的主附件. 同一 Pass 的显式读, 只读深度和 Load 在同一范围合并.
            std::array<bool, ids.size()> reads{}, writes{};
            for (const auto &entry : pass.uses)
            {
                const auto *texture = std::get_if<TextureUse>(&entry.declaration);
                if (!texture)
                {
                    continue;
                }
                const auto found = std::ranges::find(ids, texture->access.resource.Identity(), &TextureId::Identity);
                if (found == ids.end())
                {
                    continue;
                }
                const auto slot = std::size_t(found - ids.begin());
                reads[slot] |= !texture->write || texture->write->ops.load == LoadOp::Load;
                writes[slot] |= texture->write.has_value();
            }
            for (std::size_t i = 0; i < ids.size(); ++i)
            {
                work.readBytes += reads[i] ? attachmentBytes[i] : 0;
                work.writeBytes += writes[i] ? attachmentBytes[i] : 0;
            }
        }
        return work;
    }

    ForwardEncodingCounts ForwardFrame::EncodingCounts() const noexcept
    {
        return m_Data ? m_Data->encodings : ForwardEncodingCounts{};
    }

    std::pair<std::size_t, std::size_t> ForwardFrame::UploadDemand() const noexcept
    {
        return m_Data ? std::pair{m_Data->uploads.writes, m_Data->uploads.bytes} : std::pair<std::size_t, std::size_t>{};
    }

    bool ForwardFrame::HoldsOpaqueResidency(std::size_t index) const noexcept
    {
        if (!m_Data || !m_Data->planned[index])
        {
            return false;
        }
        const auto &view = m_Data->views[index];
        return !view.opaqueResourcesReady && view.effectiveOpaqueResidency &&
            (view.effectiveOpaqueResidency->entries != 0 || view.effectiveOpaqueResidency->coverageWhite);
    }

    bool ForwardFrame::UsesFroxels(std::size_t index) const noexcept
    {
        return Detail::UsesFroxels(m_Data->views[index].environment.program);
    }

    bool ForwardFrame::AddsOpaqueResources(std::size_t index, std::optional<OpaquePath> effective) const noexcept
    {
        const auto &view = m_Data->views[index];
        const bool froxels = UsesFroxels(index);
        if (effective != view.source.opaquePath)
        {
            return froxels || view.deferredColor.has_value();
        }
        return view.alternate && !view.alternate->failure &&
            ((view.usesLighting && UsesFroxelCandidates(view.alternate->path) && !froxels) ||
             (view.alternate->needs.deferredLighting && view.deferredViewValues));
    }

    /// @brief 解除本轮绘制引用. 槽内保留 View 行, 实例块和参数缓冲供下次准备比较.
    static void ResetDrawWork(Detail::StaticDrawWork &work) noexcept
    {
        work.batches.clear();
        // 清除本轮记录时保留 vector 容量及其历史计数, 下次取得同一槽后继续累计.
        work.draws.clear();
        work.materialRows.clear();
        work.opaqueDepthTexture.reset();
        work.degradation.reset();
        work.skippedMaterialDraws.clear();
    }

    /// @brief 在安全帧槽中清理已结束的工作集, 也供提交前撤回单路候选.
    static void ResetView(Detail::ForwardFrameData &view) noexcept
    {
        view.coverage = {};
        view.selectionDraws.clear();
        ResetDrawWork(view);
        ResetDrawWork(view.blend);
        view.blend.view.reset();
        ResetDrawWork(view.refraction);
        view.refraction.view.reset();
        view.indirectArguments.clear();
        if (view.shadow)
        {
            for (auto &level : view.shadow->levels)
            {
                ResetDrawWork(level);
            }
            view.shadow->depth = {};
        }
        view.activeLights.reset();
        view.needs = {};
        view.aoPlan.reset();
        view.aoReceipt = {};
        view.aoLightLayout = nullptr;
        view.aoSheenLayout = nullptr;
        view.contactPlan.reset();
        view.contactReceipt = {};
        view.heightFogControls.reset();
        view.heightFogProduction.reset();
        view.heightFogState = HeightFogState::Off;
        view.depthOfFieldControls.reset();
        view.depthOfFieldState = DepthOfFieldState::Off;
        view.bloomPlan.reset();
        view.bloom = {};
        view.taaSample.reset();
        view.taaHistory.reset();
        view.reflectionReceipt = {};
        view.reflectionProfile = {};
        view.reflectionHistory.reset();
        view.shadowHistory = {};
        view.reflectionControls.reset();
        view.reflectionLightLayouts = {};
        view.reflectionSheenLayouts = {};
        view.contactLightLayouts = {};
        view.contactSheenLayouts = {};
        view.alternate.reset();
        view.opaqueResourcesReady = false;
        view.lightLayout = nullptr;
        view.sheenLightLayout = nullptr;
        view.refractionLightLayout = nullptr;
        view.volumeLightLayout = nullptr;
        view.froxelViewLayout = nullptr;
        view.deferredColor.reset();
        view.deferredViewValues.reset();
        if (std::exchange(view.deferredViewWriteRecorded, false))
        {
            // 已尝试写入却没有完整图回执, 原内容可能已被覆盖. 下次使用时重新上传.
            view.deferredView->accepted = false;
        }
        view.deferredPipeline = nullptr;
        view.deferredSurfaceLayout = nullptr;
        view.froxelUpload.reset();
        view.opaqueUploadReservation = {};
        view.effectiveOpaqueResidency.reset();
        view.environment = {};
        view.display = {};
        view.displaySettings = {};
        view.displayReserved = false;
        view.production = {};
        view.layerDraws.reset();
        view.drawBuildSeconds = 0.0;
        view.preparationStamp = 0;
    }

    void ForwardFrame::Reset() noexcept
    {
        if (m_Data)
        {
            m_Data->uploads.Clear();
            // 主表面与各层 caster 都向槽累计编码. 拒绝一路后, 另一条接受的路仍可报告已发生的工作.
            m_Data->encodings = {};
            for (auto &view : m_Data->views)
            {
                ResetView(view);
            }
            m_Data->begun = false;
            m_Data->residencyBegin = 0;
            m_Data->hasPreparedView = false;
            m_Data->planned.reset();
            m_Data->shaders.reset();
            m_Data->modelAssets.reset();
        }
    }

    std::uint64_t ForwardFrame::ShaderGeneration() const noexcept
    {
        return m_Data && m_Data->shaders ? m_Data->shaders->generation : 0;
    }

    // 帧槽固定的是表的身份. 后续补备仍会更新这张表, 调用方需在观察交换时保存当时的进度值.
    std::uint64_t ForwardFrame::ShaderPreparationRevision() const noexcept
    {
        return m_Data && m_Data->shaders ? m_Data->shaders->preparationRevision : 0;
    }

    // 显示阶段和场景阶段各自拥有装载结果. 沿槽选中的同一代查询, 不重读磁盘文件.
    std::string_view ForwardFrame::ShaderContent(Shader::ProductShader role) const noexcept
    {
        if (!m_Data || !m_Data->shaders)
        {
            return {};
        }
        const auto &shaders = *m_Data->shaders;
        using PostProcess::DisplayDevice;
        if (DisplayDevice::IsRole(role))
        {
            return shaders.display[DisplayDevice::ProgramIndex(role)].shaders.contentHash;
        }
        return shaders.programs.ProgramContent(role);
    }

    const ShadowDepthSet *ForwardFrame::PreparedShadowDepth(std::size_t index) const noexcept
    {
        assert(m_Data);
        const auto &shadow = m_Data->views[index].shadow;
        return shadow ? &shadow->depth : nullptr;
    }

    DrawArrayUsage ForwardFrame::OpaqueDrawStorage(std::size_t index) const noexcept
    {
        const auto &view = m_Data->views[index];
        return {view.draws.size(), view.draws.capacity(), view.drawHighWater, view.drawGrowths};
    }

    double ForwardFrame::DrawBuildSeconds(std::size_t index) const noexcept
    {
        return m_Data->views[index].drawBuildSeconds;
    }

    const PreparedShadowHistory &ForwardFrame::PreparedShadows(std::size_t index) const noexcept
    {
        return m_Data->views[index].shadowHistory;
    }

    const AmbientOcclusionReceipt &ForwardFrame::PreparedAmbientOcclusion(std::size_t index) const noexcept
    {
        return m_Data->views[index].aoReceipt;
    }

    RenderedLayerDraws ForwardFrame::LayerDraws(std::size_t index) const noexcept
    {
        return m_Data->views[index].layerDraws;
    }

    PreviewCoverage ForwardFrame::Coverage() const noexcept
    {
        return m_Data->views.front().coverage;
    }

    const ContactShadowReceipt &ForwardFrame::PreparedContactShadows(std::size_t index) const noexcept
    {
        return m_Data->views[index].contactReceipt;
    }

    // 重试可分别撤去 AO 或接触. 与历史比较的配置只采信本次声明包含的普通光照输入.
    static ReflectionProfile CurrentReflectionProfile(const Detail::ForwardFrameData &frame, bool ao, bool contact)
    {
        auto profile = frame.reflectionProfile;
        profile.path = frame.source.opaquePath;
        profile.ao = ao ? frame.aoReceipt.settings : std::nullopt;
        profile.contact = contact ? std::optional{frame.contactReceipt.work->selection} : std::nullopt;
        return profile;
    }

    // 旧对保留它实际使用过的程序集合. 热重载跨过多代时, 仅这些角色的最后改动代影响这份内容.
    static bool CanTraceReflection(const Detail::ForwardFrameData &frame,
        const Detail::ForwardShaderGeneration &shaders, const ReflectionProfile &profile) noexcept
    {
        const auto &old = frame.reflectionHistory;
        if (!frame.reflectionControls || !old || profile != old->profile)
        {
            return false;
        }
        if (old->shaderGeneration != shaders.generation)
        {
            for (std::size_t i = 0; i < shaders.changedAt.size(); ++i)
            {
                if (old->producers[i] && shaders.changedAt[i] > old->shaderGeneration)
                {
                    return false;
                }
            }
        }
        return true;
    }

    bool ForwardFrame::TracesReflections(std::size_t index, bool ao, bool contact) const noexcept
    {
        const auto &frame = m_Data->views[index];
        return frame.reflectionReceipt.state == ReflectionState::Primed &&
            CanTraceReflection(frame, *m_Data->shaders, CurrentReflectionProfile(frame, ao, contact));
    }

    bool ForwardFrame::RequestsReflectionCapture(std::size_t index) const noexcept
    {
        return m_Data->views[index].reflectionReceipt.state == ReflectionState::Primed;
    }

    // 只合并当前尝试还需要的屏幕深度读者. 中性重试从原计划重新计算.
    static ViewResourceNeeds NeedsWithScreenEffects(const Detail::ForwardFrameData &view,
                                                     bool ao, bool contact, bool reflection = false) noexcept
    {
        auto needs = Detail::WithScreenEffects(view.needs,
            ao ? std::optional{view.aoPlan->highestMip} : std::nullopt, contact || reflection);
        needs.screen.ssrEligibility |= reflection;
        return needs;
    }

    // 按本路实际绘制的角色收集包摘要. View 在接受新颜色时用这些摘要判断能否接续上一笔提交.
    static OpaqueProduction CollectProduction(const Detail::ForwardFrameData &view,
        const Detail::ForwardPrograms &programs, bool useAo = false, bool useContact = false,
        bool useReflection = false, ReflectionPrograms *producers = nullptr, bool includeTransparency = false,
        bool includeBlend = true) noexcept
    {
        const auto needs = NeedsWithScreenEffects(view, useAo, useContact, useReflection);
        const bool composed = needs.deferredLighting;
        const bool surfaceOnly = needs.surfaceOnly;
        const bool useDeferredSurface = composed || surfaceOnly;
        OpaqueProduction production{.color = surfaceOnly ? RHI::Format::UNKNOWN : WorkingFormat, .depth = DepthFormat};
        bool beforeTransparency = true;
        const auto store = [&](std::array<char, 64> &digest, Shader::ProductShader role, bool track = true)
        {
            if (producers && track && (beforeTransparency || includeTransparency))
            {
                producers->set(std::size_t(role));
            }
            const auto content = programs.ProgramContent(role);
            assert(content.size() == digest.size());
            std::ranges::copy(content, digest.begin());
        };
        if (view.deferredColor)
        {
            const auto role = view.deferredColor->role;
            store(production.deferredColor, Detail::ScreenColorRole(role, useAo, useContact, useReflection));
        }
        if (useAo)
        {
            using enum Shader::ProductShader;
            production.ambientOcclusion = view.aoReceipt.settings;
            store(production.aoEstimate, ScreenAmbientOcclusion);
            store(production.aoFilter, ScreenAmbientOcclusionFilter);
            store(production.aoHierarchyBase, Detail::HierarchyBaseRole(composed));
            if (view.aoPlan->highestMip != 0)
            {
                store(production.aoHierarchyReduce, ScreenDepthReduce);
            }
        }
        if (useContact)
        {
            production.contactShadows = view.contactReceipt.work->selection;
            store(production.contactTrace, Shader::ProductShader::ScreenContactShadow);
            store(production.contactHierarchyBase, Detail::HierarchyBaseRole(composed));
        }
        if (useReflection)
        {
            production.reflectionQuality = view.reflectionProfile.quality;
            store(production.reflectionTrace, composed ? Shader::ProductShader::ScreenReflectionTraceGBuffer :
                                                       Shader::ProductShader::ScreenReflectionTrace);
            if (Detail::ReflectionMipCount(view.source.layout.rect.extent) > 1)
            {
                store(production.reflectionGaussian, Shader::ProductShader::ScreenReflectionGaussian);
            }
            if (producers)
            {
                producers->set(std::size_t(Detail::HierarchyBaseRole(composed)));
            }
        }
        if (useDeferredSurface || needs.NeedsForwardSurface())
        {
            // 普通图所需的表面复用绑定时的批首角色选择. 按参绘配方分别记录摘要.
            const bool eligibility = needs.screen.ssrEligibility;
            for (const auto &batch : view.batches)
            {
                const auto &draw = view.draws[batch.firstDraw];
                const auto role = useDeferredSurface ?
                    Detail::SurfaceShader(*view.materialRows[draw.material], draw, eligibility).role :
                    Detail::CompactSurfaceShader(draw, eligibility).role;
                std::array<char, 64> *digest;
                using enum Shader::ProductShader;
                switch (role)
                {
                case StaticCoreGBuffer: digest = &production.coreSurface; break;
                case StaticSurfaceAux: digest = &production.surfaceAux; break;
                case StaticSurfaceAuxEligibility: digest = &production.surfaceAuxEligibility; break;
                case StaticSurfaceAuxAnisotropy: digest = &production.surfaceAuxAnisotropy; break;
                case StaticForwardSurface: digest = &production.forwardSurface; break;
                case StaticForwardSurfaceEligibility: digest = &production.forwardSurfaceEligibility; break;
                case StaticForwardSurfaceAnisotropy: digest = &production.forwardSurfaceAnisotropy; break;
                default: assert(false); continue;
                }
                if (digest->front() == '\0')
                {
                    store(*digest, role);
                }
            }
        }
        // 同一 View 可以同时使用核心与扩展颜色角色. 历史键记录实际绘制的每个角色.
        if (!surfaceOnly)
        {
            for (const auto &batch : view.batches)
            {
                const auto &draw = view.draws[batch.firstDraw];
                const auto &material = *view.materialRows[draw.material];
                if (composed && material.route == Detail::OpaqueSurfaceRoute::CoreDeferred)
                {
                    continue;
                }
                auto &digest = [&]() -> std::array<char, 64> &
                {
                    using Color = Detail::MaterialColorProfile;
                    switch (draw.color)
                    {
                    case Color::IorSpecular: return production.forwardExtensionColor;
                    case Color::Clearcoat: return production.clearcoatColor;
                    case Color::Sheen: return production.sheenColor;
                    case Color::SheenClearcoat: return production.sheenClearcoatColor;
                    case Color::Anisotropy: return production.anisotropyColor;
                    case Color::Iridescence: return production.iridescenceColor;
                    case Color::IridescenceClearcoat: return production.iridescenceClearcoatColor;
                    default: return production.forwardColor;
                    }
                }();
                if (digest.front() == '\0')
                {
                    const auto key = useAo || useContact || useReflection ?
                        Detail::ScreenColorShader(view, draw, useAo, useContact, useReflection) :
                                             Detail::OpaqueColorShader(view, draw);
                    store(digest, key.role);
                }
            }
            if (needs.NeedsEarlyDepth() && !view.batches.empty())
            {
                store(production.earlyDepth, Shader::ProductShader::StaticDepth);
            }
        }
        if (view.environment.sky)
        {
            store(production.sky, Shader::ProductShader::ForwardSky);
        }
        // 普通颜色摘要还包含透明后段. 反射出口在天空后截取, 其角色集合在此跳过折射和 BLEND.
        beforeTransparency = false;
        if (!view.blend.batches.empty())
        {
            // blendColor 记录共享后段实际用的全灯程序, 即使前面的不透明颜色使用 Froxel 或屏幕光照.
            const auto key = Detail::GeometryRequest(0, false, false, Detail::SurfacePhase::AlphaBlend,
                Detail::FullListProgram(view.environment.program));
            store(production.blendColor, view.taaSample ? Shader::TaaMarkerProgram(key.role) : key.role, includeBlend);
        }
        for (const auto &batch : view.refraction.batches)
        {
            const auto color = view.refraction.draws[batch.firstDraw].color;
            auto &digest = color == MaterialColorProfile::Volume ? production.volumeColor : production.refractionColor;
            if (digest.front())
            {
                continue;
            }
            const auto key = Detail::GeometryRequest(0, false, false, Detail::SurfacePhase::Combined,
                Detail::FullListProgram(view.environment.program), color);
            store(digest, view.taaSample ? Shader::TaaMarkerProgram(key.role) : key.role);
        }
        beforeTransparency = true;
        if (view.shadow && view.shadow->depth.variants.any())
        {
            store(production.shadowDepth, Shader::ProductShader::StaticShadowDepth);
        }
        return production;
    }

    OpaqueProduction ForwardFrame::Production(std::size_t index, bool useAo, bool useContact, bool useReflection) const noexcept
    {
        const auto &view = m_Data->views[index];
        return useAo || useContact || useReflection ?
            CollectProduction(view, m_Data->shaders->programs, useAo, useContact, useReflection) : view.production;
    }

    /// @brief 冻结正常颜色计划实际参绘和跳过的源槽, 诊断无此快照.
    static RenderedLayerDraws CollectLayerDraws(const SceneFrame &scene, Detail::ForwardFrameData &view)
    try
    {
        if ((view.draws.empty() && view.blend.draws.empty() && view.refraction.draws.empty()) ||
            view.needs.surfaceOnly || !IsLitPreview(view.source.mode) ||
            view.source.directionalCascades || view.source.localShadow)
        {
            return {};
        }
        MaterialDrawPlan plan;
        // 一个间接批次可合并多个实例. 各 Draw 保留自己的目标和基底, 程序摘要则由该 View 的生产记录共享.
        plan.draws.reserve(view.draws.size() + view.blend.draws.size() + view.refraction.draws.size());
        const auto collect = [&](const Detail::StaticDrawWork &work, bool blended)
        {
            for (const auto &draw : work.draws)
            {
                const auto &primitive = scene.primitives[draw.source];
                const auto &model = *scene.models[primitive.model];
                const bool unlit = work.materialRows[draw.material]->route == Detail::OpaqueSurfaceRoute::Unlit;
                plan.draws.push_back({{scene.objects[primitive.object].entity, model.asset, model.revision,
                                        primitive.sourceSlot}, draw.color, draw.iorSpecularBase, unlit, blended,
                                      draw.volumeFallback, draw.dispersionQuality});
                if (draw.dispersionQuality)
                {
                    // 同一 View 的合格 Draw 共享一个冻结请求. 薄壁和其它 Draw 保留各自回执, 不改变整帧档位.
                    plan.dispersionQuality = draw.dispersionQuality;
                }
            }
        };
        collect(view, false);
        collect(view.refraction, false);
        collect(view.blend, true);
        plan.skipped = std::move(view.skippedMaterialDraws);
        return std::make_shared<const MaterialDrawPlan>(std::move(plan));
    }
    catch (const std::bad_alloc &)
    {
        Detail::Reject(ViewSettingReason::ScenePreparationFailed, "Forward layer draw snapshot allocation failed");
    }

    void ForwardFrame::ConfirmShadowDepth(View &owner, std::size_t index, const GraphRetainedResource &retained,
                                               std::uint64_t ticket) const noexcept
    {
        assert(m_Data && m_Data->views[index].source.view == owner.Id());
        const auto &frame = m_Data->views[index].shadow;
        if (frame && retained)
        {
            auto depth = frame->depth;
            depth.retained = retained;
            owner.AcceptShadowDepth(std::move(depth), ticket);
        }
    }

    const std::optional<Core::BoundedText> &ForwardFrame::Degradation(std::size_t index) const noexcept
    {
        assert(m_Data);
        return m_Data->views[index].degradation;
    }

    const std::optional<RenderedEnvironment> &ForwardFrame::Environment(std::size_t index) const noexcept
    {
        assert(m_Data);
        return m_Data->views[index].environment.applied;
    }

    /// @brief 共享载荷只为选中且仍持有该版本的准备代进入本图.
    static bool UsesSharedUpload(const Detail::ForwardFrameStorage &frame,
        const std::array<bool, ForwardViewCount> &selected, const Detail::Allocation &allocation) noexcept
    {
        for (std::size_t index = 0; index < selected.size(); ++index)
        {
            const auto stamp = frame.views[index].preparationStamp;
            if (selected[index] && stamp != 0 && allocation.lastUse[index] == stamp)
            {
                return true;
            }
        }
        return false;
    }

    /// @brief 找到同一表在本次选路中的首个读者. 顺序也用于上传预留和重新构图.
    static std::size_t FirstLutReader(const Detail::ForwardFrameStorage &frame,
        const std::array<bool, ForwardViewCount> &selected, std::size_t index) noexcept
    {
        if (const auto *lut = frame.views[index].display.Lut())
        {
            for (std::size_t peer = 0; peer < index; ++peer)
            {
                if (selected[peer] && frame.views[peer].display.Lut() == lut)
                {
                    return peer;
                }
            }
        }
        return index;
    }

    std::size_t ForwardFrame::GraphStorageBytes(const std::array<bool, ForwardViewCount> &selected,
        const PreparedSurfacePreview *preview, const std::array<bool, ForwardViewCount> &skipAo,
        const std::array<bool, ForwardViewCount> &skipContact,
        const std::array<bool, ForwardViewCount> &skipReflection, const BloomFallbacks &bloomFallback,
        bool includeModel) const noexcept
    {
        assert(m_Data);
        // 只给本图的上传回调和 Pass 描述预留. 合并页的写入不会多于所选行数, 载荷字节另由帧槽持有.
        const auto &batch = m_Data->uploads;
        const auto *model = includeModel ? m_Data->modelAssets.get() : nullptr;
        const auto used = [&](const auto &upload)
        {
            return (model && model->required.contains(upload.revision.get())) ||
                UsesSharedUpload(*m_Data, selected, *upload.revision);
        };
        auto writes = static_cast<std::size_t>(std::ranges::count_if(batch.buffers, [&](const auto &upload)
        {
            return upload.view ? selected[*upload.view] : used(upload);
        }));
        for (const auto &upload : batch.textures)
        {
            if (used(upload))
            {
                writes += upload.levels.size();
            }
        }
        for (const auto &upload : batch.environmentTextures)
        {
            if (used(upload))
            {
                const auto &desc = upload.revision->texture->GetDesc();
                writes += std::size_t(desc.mipLevels) * desc.arraySize;
            }
        }
        std::size_t bytes = 4096 * m_Data->views.size() + writes * 256;
        if (model)
        {
            bytes += 128 * (2 * model->geometry.size() + model->materials.size() + model->textures.size());
        }
        for (std::size_t index = 0; index < selected.size(); ++index)
        {
            if (!selected[index])
            {
                continue;
            }
            const auto &view = m_Data->views[index];
            const bool sharedWrite = view.display.LutUploadBytes() != 0 &&
                FirstLutReader(*m_Data, selected, index) != index;
            bytes += (view.display.UploadCount() - std::size_t(sharedWrite)) * 256;
            const bool useAo = view.aoPlan && !skipAo[index];
            const bool useContact = view.contactPlan && !skipContact[index];
            const bool reflection = !skipReflection[index] && RequestsReflectionCapture(index);
            const bool trace = reflection && TracesReflections(index, useAo, useContact);
            const auto needs = NeedsWithScreenEffects(view, useAo, useContact, trace);
            if (reflection)
            {
                bytes += 512;
            }
            if (trace)
            {
                bytes += 2048 * Detail::ReflectionMipCount(view.source.layout.rect.extent);
            }
            if (useAo)
            {
                bytes += 3 * 1024; // 两次屏幕绘制及其共用常量.
            }
            if (useContact)
            {
                bytes += 2 * 1024; // 一次追踪和其常量上传, 基础级由存活读者另计.
            }
            if (view.heightFogControls)
            {
                bytes += 2 * 1024; // 与显示阶段独立的全屏写入和参数上传.
            }
            if (view.taaSample)
            {
                bytes += 3 * 1024; // HDR/标记出口, 解析常量及配对资源导入.
            }
            const auto lens = LensEffectsForGraph(view, useAo, useContact, reflection, trace, bloomFallback[index]);
            if (lens.depthOfField == DepthOfFieldState::Physical)
            {
                bytes += PostProcess::DepthOfFieldPhases.size() * 2048 + 1024; // 有界多附件 Pass 和一次常量上传.
            }
            if (lens.bloom.Applied())
            {
                bytes += std::size_t(lens.bloom.levels) * (2 * 1024 + 256); // 每级两项全屏工作及一笔常量上传.
            }
            if (view.needs.refractionBackground)
            {
                bytes += 2 * 256; // 两个小型传输 Pass 的数据, 回调和对齐, 沿用上传 Pass 的预留粒度.
            }
            if (!view.refraction.batches.empty())
            {
                bytes += 2048 + 256; // 共享折射颜色 Pass 及其独立 D32 的初始化复制.
            }
            if (view.needs.NeedsCoreSurface())
            {
                bytes += view.HasAuxiliarySurface() ? 2048 : 1024; // 核心及可选辅助写入的 SceneRaster.
            }
            if (view.needs.deferredLighting)
            {
                bytes += 1024; // 核心颜色或背景初始化的声明.
            }
            if (needs.NeedsForwardSurface())
            {
                bytes += 1024;
            }
            auto highestMip = needs.screen.highestMip;
            if (index == 0 && preview)
            {
                highestMip = std::max(highestMip, preview->HierarchyMip());
                bytes += preview->GraphStorageBytes();
            }
            if (highestMip)
            {
                bytes += 768 * (std::size_t(*highestMip) + 1);
            }
            if (view.shadow && !view.shadow->depth.retained)
            {
                bytes += view.shadow->depth.count * 1024;
            }
        }
        return bytes;
    }

    void ForwardFrame::ReleasePayload() noexcept
    {
        if (m_Data)
        {
            m_Data->uploads.Clear();
            for (auto &view : m_Data->views)
            {
                view.display.ReleasePayload();
                view.taaHistory.reset();
            }
        }
    }

    ForwardRenderer::ForwardRenderer(RHI::Device &device, ForwardPackagePaths packages, std::uint32_t maxTextureSize,
                                     std::uint32_t maxAttachmentSize, std::uint32_t uniformAlignment) noexcept
        : m_Device(device), m_Packages(std::move(packages)), m_MaxTextureSize(maxTextureSize),
          m_MaxAttachmentSize(maxAttachmentSize), m_UniformAlignment(uniformAlignment)
    {
    }

    ForwardRenderer::~ForwardRenderer() = default;

    void ForwardRenderer::SetShaderPreparationLimits(Core::BoundedText deviceIdentity,
                                                       ShaderPreparationLimits limits) noexcept
    {
        assert(!m_Resources && limits.frames && limits.perStep);
        m_ShaderDevice = deviceIdentity;
        m_ShaderLimits = limits;
    }

    bool ForwardRenderer::InitializeResources() noexcept
    {
        assert(!m_Resources && m_InitialShaders);
        auto &failure = m_InitialShaders->deviceFailure;
        try
        {
            m_Resources = std::make_unique<Detail::ForwardDevice>(m_Device, m_Packages, m_MaxTextureSize,
                m_UniformAlignment, m_ShaderDevice, m_ShaderLimits);
            failure.reset();
            return true;
        }
        catch (const ForwardFailure &error)
        {
            failure = error;
        }
        catch (const std::bad_alloc &)
        {
            failure = ForwardFailure{ViewSettingReason::ScenePreparationFailed,
                                     Core::BoundedText("Shader preparation allocation failed")};
        }
        catch (const std::exception &error)
        {
            failure = ForwardFailure{ViewSettingReason::ScenePreparationFailed, Core::BoundedText(error.what())};
        }
        return false;
    }

    void ForwardRenderer::AdvanceShaderPreparation(std::uint64_t request,
                                                    std::optional<Shader::ReloadResult> result) noexcept
    {
        if (m_InitialShaders)
        {
            auto &initial = *m_InitialShaders;
            if (request < initial.request)
            {
                return;
            }
            if (request != initial.request)
            {
                initial.request = request;
                initial.result.reset();
            }
            const bool delivered = result && result->request == request;
            if (delivered)
            {
                initial.result = std::move(result);
            }
            // 首份回执可在无 View 时装配设备. 若分配失败, 空闲轮询继续持有回执, 下次有效规划可重新装配.
            if (!m_Resources && (!delivered || !InitializeResources()))
            {
                return;
            }
            // 以本轮确认过的修订交给设备准备器, 从此由它管理该请求和后续候选.
            result = std::move(initial.result);
            m_InitialShaders.reset();
        }
        m_Resources->AdvanceShaders(request, std::move(result));
    }

    void ForwardRenderer::ContinueShaderPreparation() noexcept
    {
        assert(m_Resources);
        m_Resources->AdvanceShaders(m_Resources->shaderStatistics.request, std::nullopt, true);
    }

    void ForwardRenderer::BeginShaderRequests() noexcept
    {
        if (m_Resources)
        {
            m_Resources->shaderDemand = {};
        }
    }

    bool ForwardRenderer::ShaderCandidateReady() const noexcept
    {
        return m_Resources && m_Resources->ShaderCandidateReady();
    }

    void ForwardRenderer::PublishShaderPreparation(std::uint64_t request,
                                                    std::optional<Shader::ReloadResult> result) noexcept
    {
        if (m_Resources)
        {
            m_Resources->PublishShaders(request, std::move(result));
        }
    }

    ShaderPreparationStatistics ForwardRenderer::ShaderStatistics() const noexcept
    {
        if (!m_InitialShaders)
        {
            return m_Resources->shaderStatistics;
        }
        ShaderPreparationStatistics statistics;
        statistics.request = m_InitialShaders->request;
        statistics.budget = m_ShaderLimits.perStep;
        if (const auto &failure = m_InitialShaders->deviceFailure)
        {
            statistics.state = ShaderPreparationState::Failed;
            statistics.reason = failure->description;
            statistics.lastFailure.stage = ShaderFailureStage::Startup;
        }
        return statistics;
    }

    void ForwardRenderer::RecordShaderDiagnostic(const Core::BoundedText &reason) noexcept
    {
        if (m_Resources)
        {
            m_Resources->RecordShaderDiagnostic(reason);
        }
        else if (m_InitialShaders && m_InitialShaders->deviceFailure)
        {
            auto &description = m_InitialShaders->deviceFailure->description;
            if (description.View() != reason.View())
            {
                description.Append("\n");
                description.Append(reason.View());
            }
        }
    }

    void ForwardRenderer::BeginEnvironmentRequests(const Asset::EnvironmentVersion &source) noexcept
    {
        if (m_Resources)
        {
            m_Resources->environmentCache.BeginFrame(source);
        }
    }

    void ForwardRenderer::EndEnvironmentRequests() noexcept
    {
        if (m_Resources)
        {
            m_Resources->environmentCache.EndFrame();
        }
    }

    std::optional<ForwardFailure> ForwardRenderer::ObserveModelTable(const SceneFrame &scene) noexcept
    try
    {
        if (m_Resources)
        {
            m_Resources->ObserveGeometry(scene);
        }
        return std::nullopt;
    }
    catch (const std::bad_alloc &)
    {
        return ForwardFailure{ViewSettingReason::ScenePreparationFailed,
                              Core::BoundedText("Forward model table observation allocation failed")};
    }

    std::variant<bool, ForwardFailure> ForwardRenderer::PrepareModelCandidate(ForwardFrame &frame,
        std::uint64_t request, const Scene::Scene &scene, const Scene::Change &change, const Asset::ModelRecord &model)
    {
        if (!m_Resources && !InitializeResources())
        {
            return *m_InitialShaders->deviceFailure;
        }
        auto &device = *m_Resources;
        // 同一请求的已接受存储由设备侧候选持有, 可跨安全槽复用.
        if (device.modelCandidate && device.modelCandidate->request == request && device.modelCandidate->Ready())
        {
            return true;
        }
        if (!device.activeShaders->programs.layouts[2])
        {
            return ForwardFailure{ViewSettingReason::ShaderPending,
                                  Core::BoundedText("Waiting for the static material layout")};
        }
        if (device.modelCandidate)
        {
            // 未接受的写入由原槽继续保有. 同一请求允许从缓存重用其中已接受的依赖.
            device.modelCandidate.reset();
        }
        if (!frame.m_Data)
        {
            frame.m_Data = std::make_unique<Detail::ForwardFrameStorage>();
        }
        auto &storage = *frame.m_Data;
        auto &batch = storage.uploads;
        const auto buffers = batch.buffers.size();
        const auto textures = batch.textures.size();
        const auto tables = batch.coldTables.size();
        const auto writes = batch.writes;
        const auto bytes = batch.bytes;
        const auto version = Detail::Version(model.asset, model.revision);
        ForwardFailure failure{ViewSettingReason::ScenePreparationFailed, Core::BoundedText{}};
        try
        {
            if (!storage.begun)
            {
                device.Begin(storage.residencyBegin);
                storage.begun = true;
            }
            device.BeginView(Detail::ModelPreparation, {});
            auto prepared = std::make_shared<Detail::PreparedModelAssets>();
            prepared->request = request;
            prepared->version = version;
            Detail::PrepareModelAssets(device, batch, storage.encodings, scene, change, model, *prepared);
            storage.modelAssets = device.modelCandidate = std::move(prepared);
            return storage.modelAssets->Ready();
        }
        catch (const ForwardFailure &error)
        {
            failure = error;
        }
        catch (const std::exception &error)
        {
            failure.description.Assign(error.what());
        }
        // 只撤销本轮追加的载荷. 已完成的正常 View 仍能使用自己的共享生产记录.
        batch.buffers.erase(batch.buffers.begin() + buffers, batch.buffers.end());
        batch.textures.erase(batch.textures.begin() + textures, batch.textures.end());
        batch.coldTables.resize(tables);
        batch.writes = writes;
        batch.bytes = bytes;
        device.RetireModel(version);
        return failure;
    }

    void ForwardRenderer::ReleaseModelCandidate(std::uint64_t request, bool keepModel) noexcept
    {
        if (m_Resources && m_Resources->modelCandidate && m_Resources->modelCandidate->request == request)
        {
            const auto version = m_Resources->modelCandidate->version;
            m_Resources->modelCandidate.reset();
            if (keepModel)
            {
                m_Resources->modelOwnershipChanged = true;
            }
            else
            {
                m_Resources->RetireModel(version);
            }
        }
    }

    ForwardResidencyCounts ForwardRenderer::ResidencyCounts() const noexcept
    {
        if (!m_Resources)
        {
            return {};
        }
        const auto &cache = *m_Resources;
        ForwardResidencyCounts result{cache.geometry.size(), cache.textures.size() + std::size_t(bool(cache.white)),
            cache.materials.size(), cache.environmentTextures.size() + std::size_t(bool(cache.dfgTexture))};
        result.textureBytes = cache.capacity->textureBytes;
        result.environmentBytes = cache.capacity->environmentBytes;
        result.samplerEntries = cache.samplers.size() + std::size_t(bool(cache.environmentSampler));
        result.materialRequests = cache.materialRequests;
        result.materialHits = cache.materialHits;
        result.materialGeneration = cache.materialGeneration;
        result.materialBindingEntries = cache.capacity->materialBindingEntries;
        result.materialBindingRequests = cache.materialBindingRequests;
        result.materialBindingHits = cache.materialBindingHits;
        result.materialBindingGeneration = cache.materialBindingGeneration;
        for (const auto &page : cache.pages)
        {
            const auto bytes = static_cast<std::size_t>(page->buffer->GetDesc().byteSize);
            if (page->usage == GraphUsage::ShaderRead)
            {
                auto &tables = page->layout == std::uint8_t(Detail::TableLayout::Materials) ?
                    result.materialPageBytes : result.objectPageBytes;
                tables += bytes;
                continue;
            }
            ++result.geometryPages;
            result.geometryPageBytes += bytes;
            result.geometryUsedBytes += page->usedBytes;
            result.geometryRetiringBytes += page->retiringBytes;
            result.largestGeometryGap = std::max(result.largestGeometryGap, page->largestGap);
        }
        return result;
    }

    ForwardResidencyBudget ForwardRenderer::ResidencyBudget(const ForwardFrame &frame) const noexcept
    {
        return m_Resources ? m_Resources->ResidencyBudget(frame.m_Data ? frame.m_Data->residencyBegin : 0) :
                             ForwardResidencyBudget{};
    }

    /// @brief 核算已校验尺寸上的单路附件预算. 背景 mip 链和折射额外写入的 D32 分别按需求计费.
    /// @param surfacePreview 传统预览随主画布逐像素计费. 类型化预览只通过 typedPreviewBytes 扣除实际颜色字节.
    static std::optional<ForwardFailure> CheckAttachmentBytes(ViewExtent render, ViewExtent output,
        DisplaySettings display, bool resample, ViewResourceNeeds needs, bool surfacePreview,
        std::optional<ViewExtent> refractionSource = std::nullopt, bool refractionDepth = false,
        ViewExtent hierarchySource = {},
        std::optional<ViewExtent> aoWorkExtent = std::nullopt, bool useContact = false,
        std::size_t reflectionBytes = 0, bool useFog = false, bool reactiveTaa = false,
        std::uint64_t dofBytes = 0, std::uint64_t bloomBytes = 0,
        bool editorOverlay = false, bool selectionMask = false, bool viewportPick = false,
        std::size_t typedPreviewBytes = 0, bool placement = false) noexcept
    {
        // 主 D32 为 4 字节. 最终表面另有 18 字节颜色, 或在普通颜色附带表面时合计 22 字节.
        std::size_t renderBytesPerPixel = 4 + (needs.NeedsCoreSurface() ? 18 : 0);
        renderBytesPerPixel += needs.NeedsForwardSurface() ? 8 : 0;
        if (!needs.surfaceOnly)
        {
            const bool fxaa = display.antiAliasing == AntiAliasing::Fxaa;
            renderBytesPerPixel += 8 * (1 + std::size_t(fxaa) + std::size_t(resample));
            if (display.antiAliasing == AntiAliasing::Taa)
            {
                renderBytesPerPixel += 9 + std::size_t(reactiveTaa); // RGBA16F, 历史标记及按需透明标记.
            }
            renderBytesPerPixel += surfacePreview ? 4 : 0;
            if (!needs.deferredLighting && needs.coreGBuffer)
            {
                renderBytesPerPixel += 4;
            }
        }
        if (render.height > ForwardAttachmentBudget / renderBytesPerPixel / render.width)
        {
            const auto text = display.antiAliasing == AntiAliasing::Taa ? "TAA attachments exceed the view byte budget" :
                needs.NeedsCoreSurface() ? "GBuffer attachments exceed the view byte budget" :
                "Forward attachments exceed the view byte budget";
            return ForwardFailure{ViewSettingReason::SceneAttachmentLimit, Core::BoundedText(text)};
        }
        const auto renderPixels = std::size_t(render.width) * render.height;
        auto remaining = ForwardAttachmentBudget - renderPixels * renderBytesPerPixel;
        if (typedPreviewBytes > remaining)
        {
            return ForwardFailure{ViewSettingReason::SceneAttachmentLimit,
                Core::BoundedText("Typed preview color exceeds the view attachment byte budget")};
        }
        remaining -= typedPreviewBytes;
        if (reflectionBytes > remaining)
        {
            return ForwardFailure{ViewSettingReason::SceneAttachmentLimit,
                Core::BoundedText("Screen reflections exceed the view attachment byte budget")};
        }
        remaining -= reflectionBytes;
        if (aoWorkExtent)
        {
            const auto bytes = 2 * (std::size_t(aoWorkExtent->width) * aoWorkExtent->height +
                std::size_t(hierarchySource.width) * hierarchySource.height);
            if (bytes > remaining)
            {
                return ForwardFailure{ViewSettingReason::SceneAttachmentLimit,
                    Core::BoundedText("Screen AO exceeds the view attachment byte budget")};
            }
            remaining -= bytes;
        }
        if (useContact)
        {
            const auto bytes = std::size_t(hierarchySource.width) * hierarchySource.height;
            if (bytes > remaining)
            {
                return ForwardFailure{ViewSettingReason::SceneAttachmentLimit,
                    Core::BoundedText("Contact shadow visibility exceeds the view attachment byte budget")};
            }
            remaining -= bytes;
        }
        if (needs.screen.highestMip && hierarchySource.width != 0)
        {
            for (std::uint32_t mip = 0; mip <= *needs.screen.highestMip; ++mip)
            {
                const auto extent = Detail::ScreenMipExtent(hierarchySource, mip);
                if (extent.height > remaining / 4 / extent.width)
                {
                    return ForwardFailure{ViewSettingReason::SceneAttachmentLimit,
                        Core::BoundedText("Screen depth hierarchy exceeds the view attachment byte budget")};
                }
                remaining -= std::size_t(extent.width) * extent.height * 4;
            }
        }
        if (needs.surfaceOnly)
        {
            return std::nullopt;
        }
        // 用余量核算显示画布的 SRGBA8. 两套栅格均先按行宽折算可容纳的高度, 避免直接相乘越界.
        if (output.height > remaining / 4 / output.width)
        {
            return ForwardFailure{ViewSettingReason::SceneAttachmentLimit,
                                  Core::BoundedText("Display output exceeds the view byte budget")};
        }
        remaining -= std::size_t(output.width) * output.height * 4;
        if (refractionSource)
        {
            assert(refractionSource->width <= render.width && refractionSource->height <= render.height);
            auto extraBytes = refractionDepth ? renderPixels * 4 : 0;
            for (std::uint32_t level = 0; level < Detail::RefractionMipCount(*refractionSource); ++level)
            {
                const auto width = std::max(1u, refractionSource->width >> level);
                const auto height = std::max(1u, refractionSource->height >> level);
                extraBytes += std::size_t(width) * height * 8;
            }
            if (extraBytes > remaining)
            {
                return ForwardFailure{ViewSettingReason::SceneAttachmentLimit,
                    Core::BoundedText(refractionDepth ? "Refraction background and depth exceed the view attachment byte budget" :
                        "Refraction background exceeds the view attachment byte budget")};
            }
            remaining -= extraBytes;
        }
        // 雾写入整张渲染画布, 包括从合成色原样复制的留边.
        if (useFog)
        {
            const auto fogBytes = renderPixels * RHI::GetFormatInfo(PostProcess::HeightFogFormat).bytesPerBlock;
            if (fogBytes > remaining)
            {
                return ForwardFailure{ViewSettingReason::SceneAttachmentLimit,
                    Core::BoundedText("Height fog exceeds the view attachment byte budget")};
            }
            remaining -= fogBytes;
        }
        if (dofBytes > remaining)
        {
            return ForwardFailure{ViewSettingReason::SceneAttachmentLimit,
                Core::BoundedText("Depth of field exceeds the view attachment byte budget")};
        }
        remaining -= static_cast<std::size_t>(dofBytes);
        if (bloomBytes > remaining)
        {
            return ForwardFailure{ViewSettingReason::SceneAttachmentLimit,
                Core::BoundedText("Bloom exceeds the view attachment byte budget")};
        }
        remaining -= static_cast<std::size_t>(bloomBytes);
        if (editorOverlay && (output.height > remaining / 4 / output.width ||
            (selectionMask && renderPixels > remaining - std::size_t(output.width) * output.height * 4)))
        {
            return ForwardFailure{ViewSettingReason::SceneAttachmentLimit,
                Core::BoundedText("Editor overlay exceeds the view attachment byte budget")};
        }
        if (editorOverlay)
        {
            remaining -= std::size_t(output.width) * output.height * 4 + (selectionMask ? renderPixels : 0);
        }
        if (placement && remaining < sizeof(std::uint32_t))
        {
            return ForwardFailure{ViewSettingReason::SceneAttachmentLimit,
                Core::BoundedText("Placement sample exceeds the view attachment budget")};
        }
        if (viewportPick && !placement && renderPixels > remaining / 8)
        {
            return ForwardFailure{ViewSettingReason::SceneAttachmentLimit,
                Core::BoundedText("Viewport pick ID and depth exceed the view attachment budget")};
        }
        return std::nullopt;
    }

    std::optional<ForwardFailure> ForwardRenderer::CheckAttachments(ViewExtent render, ViewExtent output,
        DisplaySettings display, bool resample, ViewResourceNeeds needs, std::uint32_t samples,
        bool surfacePreview) const noexcept
    {
        if (samples != 1)
        {
            const auto text = needs.deferredLighting ? "Deferred MSAA is unsupported" :
                "Opaque rendering requires single-sample attachments";
            return ForwardFailure{ViewSettingReason::InvalidViewRequest, Core::BoundedText(text)};
        }
        if (render.width == 0 || render.height == 0 ||
            (!needs.surfaceOnly && (output.width == 0 || output.height == 0)))
        {
            return ForwardFailure{ViewSettingReason::InvalidExtent, Core::BoundedText("Forward extent is empty")};
        }
        const auto limit = std::min(m_MaxAttachmentSize, m_MaxTextureSize);
        if (std::max(render.width, render.height) > limit ||
            (!needs.surfaceOnly && std::max(output.width, output.height) > limit))
        {
            return ForwardFailure{ViewSettingReason::SceneAttachmentLimit,
                                  Core::BoundedText("Forward extent exceeds the attachment limit")};
        }
        if (needs.NeedsCoreSurface())
        {
            using RHI::FormatSupport;
            const auto check = [&](RHI::Format format, FormatSupport required) -> std::optional<ForwardFailure>
            {
                if ((m_Device.QueryFormatSupport(format) & required) == required)
                {
                    return std::nullopt;
                }
                Core::BoundedText detail("Opaque surface attachment unsupported: ");
                detail.Append(RHI::GetFormatInfo(format).name);
                return ForwardFailure{ViewSettingReason::SceneAttachmentLimit, detail};
            };
            for (const auto format : CoreGBufferOutput::Formats)
            {
                const auto read = format == RHI::Format::R16_UINT ? FormatSupport::ShaderLoad :
                    FormatSupport::ShaderLoad | FormatSupport::ShaderSample;
                if (auto failure = check(format, FormatSupport::Texture | FormatSupport::RenderTarget | read))
                {
                    return failure;
                }
            }
            const auto depthRead = needs.deferredLighting ? FormatSupport::ShaderSample : FormatSupport::None;
            if (auto failure = check(DepthFormat, FormatSupport::Texture | FormatSupport::DepthStencil | depthRead))
            {
                return failure;
            }
        }
        if (!needs.surfaceOnly && display.antiAliasing == AntiAliasing::Taa)
        {
            using RHI::FormatSupport;
            const auto rgba = FormatSupport::Texture | FormatSupport::RenderTarget | FormatSupport::ShaderLoad;
            const auto depth = FormatSupport::Texture | FormatSupport::DepthStencil | FormatSupport::ShaderLoad;
            if ((m_Device.QueryFormatSupport(PostProcess::TaaHdrFormat) & rgba) != rgba ||
                (m_Device.QueryFormatSupport(PostProcess::TaaValidityFormat) & rgba) != rgba ||
                (m_Device.QueryFormatSupport(DepthFormat) & depth) != depth)
            {
                return ForwardFailure{ViewSettingReason::SceneAttachmentLimit,
                    Core::BoundedText("TAA needs RGBA16F, R8_UINT and sampled D32 attachments")};
            }
        }
        if (needs.screen.NeedsSurface())
        {
            using RHI::FormatSupport;
            const auto supported = [&](RHI::Format format, FormatSupport use)
            {
                return (m_Device.QueryFormatSupport(format) & use) == use;
            };
            const auto color = FormatSupport::Texture | FormatSupport::RenderTarget | FormatSupport::ShaderLoad;
            if (!supported(DepthFormat, FormatSupport::DepthStencil | FormatSupport::ShaderSample) ||
                (needs.NeedsForwardSurface() && !supported(RHI::Format::RGBA16_FLOAT, color)) ||
                (needs.screen.highestMip && !supported(RHI::Format::R32_FLOAT, color)))
            {
                return ForwardFailure{ViewSettingReason::SceneAttachmentLimit,
                    Core::BoundedText("Device cannot render or sample the requested screen surface attachments")};
            }
        }
        return CheckAttachmentBytes(render, output, display, resample, needs, surfacePreview);
    }

    std::optional<ForwardFailure> ForwardRenderer::CheckPreparedAttachmentBytes(const Detail::ForwardFrameData &data,
        const ViewLayouts &layouts, ViewResourceNeeds needs, DisplaySettings display, AttachmentEffects effects,
        const PreparedSurfacePreview *preview) noexcept
    {
        const bool refractionDepth = !data.refraction.batches.empty();
        const auto background = refractionDepth || effects.explicitRefractionBackground ?
            std::optional{data.source.layout.rect.extent} : std::nullopt;
        assert((!effects.ambientOcclusion || data.aoPlan) && (!effects.contactShadows || data.contactPlan));
        const auto aoWork = effects.ambientOcclusion ? std::optional{data.aoPlan->workExtent} : std::nullopt;
        const bool reactiveTaa = data.taaSample && (!data.refraction.batches.empty() || !data.blend.batches.empty());
        needs = Detail::WithScreenEffects(needs,
            effects.ambientOcclusion ? std::optional{data.aoPlan->highestMip} : std::nullopt,
            effects.contactShadows || effects.reflectionTrace);
        needs.screen.ssrEligibility |= effects.reflectionTrace;
        std::size_t typedPreviewBytes = 0;
        if (preview)
        {
            // 传统预览按主画布计费. 类型化颜色的实际尺寸由准备器限制为最多 512 x 512.
            if (const auto &typed = preview->Typed())
            {
                typedPreviewBytes = std::size_t(typed->output.width) * typed->output.height * 4;
            }
            else
            {
                effects.surfacePreview = true;
            }
            needs.screen.surface |= preview->NeedsSurface();
            needs.screen.highestMip = std::max(needs.screen.highestMip, preview->HierarchyMip());
        }
        if (!background && !effects.surfacePreview && typedPreviewBytes == 0 && !needs.screen.highestMip &&
            !effects.reflectionCapture && !effects.heightFog && !reactiveTaa && !effects.depthOfField && !effects.bloom &&
            !effects.editorOverlay && !effects.viewportPick)
        {
            return std::nullopt;
        }
        const auto work = data.source.layout.rect.extent;
        const auto canvas = layouts.render.outputExtent;
        const bool copiesReflectionColor =
            effects.reflectionCapture && (!data.refraction.batches.empty() || !data.blend.batches.empty());
        std::size_t reflectionBytes = copiesReflectionColor ?
            std::size_t(canvas.width) * canvas.height * 8 : 0;
        if (effects.reflectionTrace)
        {
            reflectionBytes += std::size_t(work.width) * work.height * 8;
            const auto count = Detail::ReflectionMipCount(work);
            for (std::uint32_t level = 1; level < count; ++level)
            {
                const auto next = Detail::ScreenMipExtent(work, level);
                reflectionBytes += std::size_t(next.width) * (next.height + Detail::ScreenMipExtent(work, level - 1).height) * 8;
            }
        }
        return CheckAttachmentBytes(layouts.render.outputExtent, layouts.display.outputExtent, display,
            layouts.render != layouts.display, needs, effects.surfacePreview, background, refractionDepth,
            data.source.layout.rect.extent, aoWork, effects.contactShadows, reflectionBytes, effects.heightFog, reactiveTaa,
            effects.depthOfField ? PostProcess::DepthOfFieldAttachmentBytes(layouts.render) : 0,
            effects.bloom ? data.bloomPlan->AttachmentBytes() : 0, effects.editorOverlay, effects.selectionCoverage,
            effects.viewportPick, typedPreviewBytes, effects.placement);
    }

    DepthOfFieldState ForwardFrame::DepthOfFieldForGraph(const Detail::ForwardFrameData &view,
        bool ao, bool contact, bool reflectionCapture, bool reflectionTrace) noexcept
    {
        if (!view.depthOfFieldControls)
        {
            return view.depthOfFieldState;
        }
        assert(view.depthOfFieldState == DepthOfFieldState::Physical);
        // 每次尝试使用实际 AO, 接触阴影, SSR 捕获和追踪组合. 单路重试可用释放的容量接回已就绪镜头.
        const auto issue = ForwardRenderer::CheckPreparedAttachmentBytes(view, view.display.Layouts(), view.needs,
            view.displaySettings, {.heightFog = view.heightFogControls.has_value(), .ambientOcclusion = ao,
                .contactShadows = contact, .reflectionCapture = reflectionCapture, .reflectionTrace = reflectionTrace,
                .depthOfField = true});
        return issue ? DepthOfFieldState::AttachmentCapacity : DepthOfFieldState::Physical;
    }

    ForwardFrame::LensEffects ForwardFrame::LensEffectsForGraph(const Detail::ForwardFrameData &view,
        bool ao, bool contact, bool reflectionCapture, bool reflectionTrace,
        std::optional<BloomState> bloomFallback) noexcept
    {
        const auto depthOfField = DepthOfFieldForGraph(view, ao, contact, reflectionCapture, reflectionTrace);
        if (!view.bloom.Applied())
        {
            return {depthOfField, view.bloom};
        }
        if (bloomFallback)
        {
            return {depthOfField, {*bloomFallback}};
        }
        // 所有预览都晚于普通镜头效果准入. 组合超限时由 Runtime 撤去预览复查相同的普通候选.
        ForwardRenderer::AttachmentEffects effects{.heightFog = view.heightFogControls.has_value(),
            .ambientOcclusion = ao, .contactShadows = contact,
            .reflectionCapture = reflectionCapture, .reflectionTrace = reflectionTrace,
            .depthOfField = depthOfField == DepthOfFieldState::Physical, .bloom = true};
        if (ForwardRenderer::CheckPreparedAttachmentBytes(view, view.display.Layouts(), view.needs,
                                                          view.displaySettings, effects))
        {
            return {depthOfField, {BloomState::AttachmentCapacity}};
        }
        if (view.needs.refractionBackground && view.refraction.batches.empty())
        {
            // 独立背景可以在编译时裁掉. 只记录有存活读者时是否必须让出 Bloom, 保留本路原 D32.
            effects.explicitRefractionBackground = true;
            const auto issue = ForwardRenderer::CheckPreparedAttachmentBytes(
                view, view.display.Layouts(), view.needs, view.displaySettings, effects);
            return {depthOfField, view.bloom, issue.has_value()};
        }
        return {depthOfField, view.bloom};
    }

    /// @brief 拒绝或取消一路后, 以仍在准备中的 View 或已就绪的 View 重算上传额度.
    static void DiscardViewUploads(Detail::ForwardFrameStorage &frame, std::size_t index) noexcept
    {
        auto &view = frame.views[index];
        const auto stamp = std::exchange(view.preparationStamp, 0);
        if (!stamp)
        {
            return;
        }
        std::array<std::uint64_t, ForwardViewCount> retained;
        std::ranges::transform(frame.views, retained.begin(), &Detail::ForwardFrameData::preparationStamp);
        frame.uploads.DiscardView(index, stamp, retained);
        view.froxelUpload.reset();
        view.opaqueUploadReservation = {};
        view.displayReserved = false;
        view.display.ReleasePayload();
        // DiscardView 已按实际载荷重算额度. 仍在等待收尾的不透明写入预留各补计一次,
        // 显示常量按路补计, LUT 由仍持有预留的首个读者补计.
        std::array<bool, ForwardViewCount> reserved{};
        std::ranges::transform(frame.views, reserved.begin(), &Detail::ForwardFrameData::displayReserved);
        for (std::size_t peer = 0; peer < frame.views.size(); ++peer)
        {
            const auto &candidate = frame.views[peer];
            const auto [bytes, writes] = candidate.opaqueUploadReservation;
            frame.uploads.bytes += bytes;
            frame.uploads.writes += writes;
            if (candidate.displayReserved)
            {
                const auto lutBytes = candidate.display.LutUploadBytes();
                const bool sharedLut = lutBytes != 0 && FirstLutReader(frame, reserved, peer) != peer;
                frame.uploads.bytes += candidate.display.UploadBytes() - (sharedLut ? lutBytes : 0);
                frame.uploads.writes += candidate.display.UploadCount() - std::size_t(sharedLut);
                if (candidate.taaSample)
                {
                    frame.uploads.bytes += sizeof(PostProcess::TaaControls);
                    ++frame.uploads.writes;
                }
            }
        }
        assert(frame.uploads.bytes <= Detail::ForwardUploadBudget && frame.uploads.writes <= Detail::ForwardUploadItems);
    }

    /// @brief 结束失败候选的独占准备, 在批次还有其它候选时保留可共享的生产者.
    static void RejectView(Detail::ForwardFrameStorage &frame, std::size_t index) noexcept
    {
        DiscardViewUploads(frame, index);
        auto &view = frame.views[index];
        ResetView(view);
        // 被撤回的透明准备未入图. 当前安全槽可归还其私有存储, 不影响其它槽的提交.
        view.blend.ReleaseDrawBuffers();
        view.refraction.ReleaseDrawBuffers();
        frame.planned.reset(index);
        // 另一路可能已经登记了本批写入, 尚在等待 FinishView. 保留它所依赖的上传载荷和准备代.
        if (!frame.hasPreparedView && frame.planned.none())
        {
            // 这批写入已失去消费者. 下路重新 Begin, 使设备缓存能识别只在旧批次中拥有生产者的代.
            frame.uploads.Clear();
            frame.begun = false;
            frame.shaders.reset();
        }
    }

    /// @brief 取得本路的显示输入并预留写入额度. 内容资源失败只归属这一路, 不拦截其它路的 Shader 代.
    static void PlanDisplay(Detail::ForwardDevice &device, Detail::ForwardFrameStorage &frame,
                            Detail::ForwardFrameData &view, const ViewLayouts &layouts, DisplaySettings settings)
    {
        auto &display = view.display;
        if (const auto failure = device.display.PrepareInputs(display, layouts, settings))
        {
            Detail::Reject(ViewSettingReason::DisplayUnavailable, failure->View());
        }
        const auto lutBytes = display.LutUploadBytes();
        const bool sharedLut = lutBytes != 0 && std::ranges::any_of(frame.views, [&](const auto &peer)
        {
            return peer.displayReserved && peer.display.Lut() == display.Lut();
        });
        const auto taaBytes = view.taaSample ? sizeof(PostProcess::TaaControls) : 0;
        frame.uploads.ReserveWrites(display.UploadBytes() - (sharedLut ? lutBytes : 0) + taaBytes,
                                    display.UploadCount() - std::size_t(sharedLut) + std::size_t(bool(view.taaSample)));
        view.displayReserved = true;
        const auto requests = PostProcess::DisplayDevice::SelectStages(layouts, settings);
        for (const auto key : requests.Stages())
        {
            device.shaderDemand.Add(key);
        }
    }

    std::optional<ForwardFailure> ForwardRenderer::Prepare(ForwardFrame &frame, const PreparedView &view,
        PreviewMode mode, ViewResourceNeeds needs, std::size_t index, const GraphBufferSupport &buffers)
    {
        if (auto failure = PlanView(frame, view, mode, needs, index))
        {
            return failure;
        }
        return FinishView(frame, view, index, buffers);
    }

    /// @brief 汇总其它仍在准备的有效计划需要的新存储. 已物化或撤回的计划由现有容量计数反映.
    static Detail::ResidencyDemand PendingEffectiveResidency(const Detail::ForwardFrameStorage &frame,
                                                              std::size_t index) noexcept
    {
        Detail::ResidencyDemand demand{};
        for (std::size_t peer = 0; peer < frame.views.size(); ++peer)
        {
            const auto &view = frame.views[peer];
            if (peer != index && frame.planned[peer] && !view.opaqueResourcesReady && view.effectiveOpaqueResidency)
            {
                demand.bytes += view.effectiveOpaqueResidency->bytes;
                demand.entries += view.effectiveOpaqueResidency->entries;
                demand.coverageWhite |= view.effectiveOpaqueResidency->coverageWhite;
            }
        }
        return demand;
    }

    std::pair<std::size_t, std::size_t> ForwardRenderer::AvailableResidency(const ForwardFrame &frame,
        std::size_t index) const noexcept
    {
        return m_Resources && frame.m_Data
            ? m_Resources->AvailableResidency(PendingEffectiveResidency(*frame.m_Data, index))
            : std::pair<std::size_t, std::size_t>{};
    }

    static constexpr Detail::ShaderPipelineRequest HeightFogPipeline{Shader::ProductShader::HeightFog, 0};

    /// @brief 在帧前 Shader 推进之前登记本次可用的雾程序需求. 参数与 View 的生产投影一起冻结.
    static HeightFogState PlanHeightFog(Detail::ForwardDevice &device, Detail::ForwardFrameData &data,
                                       const PreparedView &view, DisplaySettings display)
    {
        using enum HeightFogState;
        if (display.profile != DisplayProfile::AcesSdr || data.needs.surfaceOnly)
        {
            return Diagnostic;
        }
        if (view.requestedHeightFog == HeightFogQuality::Off)
        {
            return Off;
        }
        const auto &medium = view.scene.heightFog;
        if (!medium)
        {
            return NoMedium;
        }
        if (medium->densityPerMeter == 0)
        {
            return ZeroDensity;
        }
        data.heightFogControls = PostProcess::PrepareHeightFogControls(*medium, data.source.camera,
                                                                      data.source.layout.rect);
        if (!data.heightFogControls)
        {
            return InputRange;
        }
        device.shaderDemand.Add(HeightFogPipeline, false);
        return ShaderPending;
    }

    /// @brief 为可用的 HDR 颜色登记本布局所需的可选程序, 等待时仍可交付原显示计划.
    static BloomReceipt PlanBloom(Detail::ForwardDevice &device, Detail::ForwardFrameData &data,
                                  const PreparedView &view, DisplaySettings display)
    {
        using enum BloomState;
        if (view.requestedBloom.quality == BloomQuality::Off)
        {
            return {Off};
        }
        if (view.requestedBloom.intensity == 0.0)
        {
            return {ZeroIntensity};
        }
        if (display.profile != DisplayProfile::AcesSdr || data.needs.surfaceOnly)
        {
            return {Diagnostic};
        }
        using RHI::FormatSupport;
        const auto uses = FormatSupport::Texture | FormatSupport::RenderTarget | FormatSupport::ShaderLoad;
        if ((device.device.QueryFormatSupport(PostProcess::BloomFormat) & uses) != uses)
        {
            return {FormatUnavailable};
        }
        data.bloomPlan = PostProcess::PrepareBloom(data.source.layout, view.requestedBloom,
                                                  data.source.camera.exposure.preExposure);
        for (const auto role : PostProcess::BloomPrograms)
        {
            if (data.bloomPlan->Uses(role))
            {
                device.shaderDemand.Add({role, 0}, false);
            }
        }
        return {ShaderPending};
    }

    /// @brief 只为可生产镜头图的 View 登记可选程序. 不可用时仍可准备原显示计划.
    static DepthOfFieldState PlanDepthOfField(Detail::ForwardDevice &device, Detail::ForwardFrameData &data,
                                              const PreparedView &view, DisplaySettings display)
    {
        using enum DepthOfFieldState;
        if (view.requestedDepthOfField == DepthOfFieldQuality::Off)
        {
            return Off;
        }
        if (display.profile != DisplayProfile::AcesSdr || data.needs.surfaceOnly)
        {
            return Diagnostic;
        }
        const auto &camera = data.source.camera;
        if (camera.orthographic)
        {
            return Orthographic;
        }
        if (!camera.lens.focalLengthMeters || !(camera.lens.focusDistanceMeters > *camera.lens.focalLengthMeters))
        {
            return InvalidLens;
        }
        auto controls = PostProcess::PrepareDepthOfFieldControls(camera, view.layouts, data.taaSample.has_value());
        if (!controls)
        {
            return InputRange;
        }
        using RHI::FormatSupport;
        const auto supports = [&](RHI::Format format, FormatSupport use)
        {
            return (device.device.QueryFormatSupport(format) & use) == use;
        };
        const auto color = FormatSupport::Texture | FormatSupport::RenderTarget | FormatSupport::ShaderLoad;
        if (!supports(Detail::DepthFormat, FormatSupport::Texture | FormatSupport::DepthStencil | FormatSupport::ShaderLoad) ||
            !supports(RHI::Format::RGBA16_FLOAT, color) || !supports(RHI::Format::RG32_FLOAT, color) ||
            !supports(RHI::Format::RGBA32_FLOAT, color))
        {
            return FormatUnavailable;
        }
        data.depthOfFieldControls = std::move(controls);
        for (const auto &phase : PostProcess::DepthOfFieldPhases)
        {
            device.shaderDemand.Add({phase.role, 0}, false);
        }
        return ShaderPending;
    }

    std::optional<ForwardFailure> ForwardRenderer::PlanView(ForwardFrame &frame, const PreparedView &view,
        PreviewMode mode, ViewResourceNeeds needs, std::size_t index, std::optional<OpaquePath> alternate,
        bool protectEffectiveResources)
    try
    {
        assert(view.camera && view.reason == ViewSettingReason::None && index < ForwardViewCount);
        if (needs.refractionBackground &&
            (needs.surfaceOnly || view.previewShadow || mode != PreviewMode::PhysicalLighting))
        {
            return ForwardFailure{ViewSettingReason::InvalidViewRequest,
                Core::BoundedText("Refraction background needs a normal Physical Lighting view")};
        }
        if (needs.surfaceOnly && (needs.deferredLighting || alternate))
        {
            return ForwardFailure{ViewSettingReason::InvalidViewRequest,
                Core::BoundedText("Surface-only output cannot be combined with a color path request")};
        }
        if (needs.screen.NeedsSurface() && !needs.surfaceOnly && (view.previewShadow || !IsLitPreview(mode)))
        {
            return ForwardFailure{ViewSettingReason::InvalidViewRequest,
                Core::BoundedText("Screen surface inputs require a lit or explicit surface-only view")};
        }
        if (needs.screen.highestMip &&
            *needs.screen.highestMip >= Detail::ScreenMipCount(view.layouts.render.rect.extent))
        {
            return ForwardFailure{ViewSettingReason::InvalidViewRequest,
                Core::BoundedText("Screen depth mip is outside the rendered image rectangle")};
        }
        if (needs.deferredLighting && view.previewShadow)
        {
            return ForwardFailure{ViewSettingReason::InvalidViewRequest,
                Core::BoundedText("Deferred opaque composition cannot be combined with a shadow diagnostic")};
        }
        if (needs.deferredLighting && (!IsLitPreview(mode) || alternate))
        {
            return ForwardFailure{ViewSettingReason::InvalidViewRequest,
                Core::BoundedText("DeferredLighting needs a lit view with no alternate opaque path request")};
        }
        const auto display = ResolveDisplaySettings(view.previewShadow ? PreviewMode::BaseColor : mode,
                                                    view.requestedAa, view.requestedColorGrading);
        const bool lit = IsLitPreview(mode) && !view.previewShadow;
        auto path = needs.deferredLighting ? OpaquePath::Deferred :
            lit && !needs.surfaceOnly ? view.opaquePath : OpaquePath::Forward;
        needs.deferredLighting = path == OpaquePath::Deferred;
        const auto check = [&](ViewResourceNeeds options)
        {
            return CheckAttachments(view.layouts.render.outputExtent, view.layouts.display.outputExtent,
                                    display, view.layouts.render != view.layouts.display, options);
        };
        // 两条路径使用同一显示配置. Deferred 改变表面附件和深度用途, 因此单独核算其布局.
        const auto attachmentFailure = check(needs);
        std::optional<Detail::OpaqueCandidate> candidate;
        if (alternate)
        {
            assert(lit && *alternate != path);
            auto candidateNeeds = needs;
            candidateNeeds.deferredLighting = *alternate == OpaquePath::Deferred;
            const auto candidateFailure = candidateNeeds.deferredLighting == needs.deferredLighting
                ? attachmentFailure : check(candidateNeeds);
            candidate.emplace(Detail::OpaqueCandidate{*alternate, candidateNeeds, candidateFailure});
        }
        if (attachmentFailure)
        {
            if (!candidate || candidate->failure)
            {
                throw candidate ? *candidate->failure : *attachmentFailure;
            }
            // 旧策略的附件限制不能拦截当前仍可执行的请求.
            path = candidate->path;
            needs = candidate->needs;
            candidate.reset();
            protectEffectiveResources = false;
        }
        if (!m_Resources && !InitializeResources())
        {
            throw *m_InitialShaders->deviceFailure;
        }
        if (!frame.m_Data)
        {
            frame.m_Data = std::make_unique<Detail::ForwardFrameStorage>();
        }
        assert(!frame.m_Data->uploads.sealed);
        assert(!frame.m_Data->planned[index]);
        if (!frame.m_Data->begun)
        {
            m_Resources->ObserveGeometry(view.scene);
            m_Resources->Begin(frame.m_Data->residencyBegin);
            frame.m_Data->begun = true;
        }
        auto &data = frame.m_Data->views[index];
        assert(data.draws.empty() && data.materialRows.empty());
        // 普通灯缓冲和 View 行都随各自帧槽跨帧保留. 更换 Renderer 时以预算 owner 识别旧缓存.
        if (data.view && data.view->capacity != m_Resources->capacity)
        {
            // 帧槽更换准备 owner 后, 原 UBO 集合的布局不再是当前 Pipeline 的布局.
            data.view.reset();
            data.viewValues.reset();
        }
        if (data.lightTable && data.lightTable->capacity != m_Resources->capacity)
        {
            data.lightTable.reset();
        }
        // 同一帧槽可能服务另一份请求. 整体替换来源, 从空的效果诊断开始收集本路结果.
        data.source = {.view = view.view, .scene = view.scene.scene, .contentRevision = view.scene.contentRevision,
            .mode = mode, .camera = *view.camera, .layout = view.layouts.render, .opaquePath = path};
        data.needs = needs;
        data.alternate = std::move(candidate);
        if (!needs.surfaceOnly && display.antiAliasing == AntiAliasing::Taa)
        {
            if (!view.taaSample)
            {
                Detail::Reject(ViewSettingReason::InvalidSampling, "TAA requires a prepared camera sample");
            }
            data.taaSample = view.taaSample;
            data.taaInputs = view.HistoryInputs();
            data.taaDispersion = view.requestedDispersion;
            data.taaHistory = view.taaHistory;
        }
        m_Resources->BeginView(index, PendingEffectiveResidency(*frame.m_Data, index), view.view);
        data.preparationStamp = m_Resources->viewBudgets[index].stamp;
        // 独立离屏和表面需求都没有主视口图例读者.
        Detail::PlanDraws(*m_Resources, data, view, mode, needs.surfaceOnly ? nullptr : view.previewShadow,
                          index == 0 && !needs.surfaceOnly ? &data.coverage : nullptr);
        if (data.taaSample)
        {
            const bool reactive = !data.blend.batches.empty() || !data.refraction.batches.empty();
            m_Resources->shaderDemand.Add({Detail::TaaProgram(false, reactive), 0});
            m_Resources->shaderDemand.Add({Detail::TaaProgram(true, reactive), 0});
        }
        if (!needs.surfaceOnly)
        {
            PlanDisplay(*m_Resources, *frame.m_Data, data, view.layouts, display);
        }
        data.heightFogState = PlanHeightFog(*m_Resources, data, view, display);
        data.depthOfFieldState = PlanDepthOfField(*m_Resources, data, view, display);
        data.bloom = PlanBloom(*m_Resources, data, view, display);
        if (protectEffectiveResources)
        {
            const auto demand = Detail::OpaqueRequirements(*m_Resources, data, view,
                data.deferredColor.has_value(), data.environment.program);
            if (demand.residency.entries != 0 || demand.residency.coverageWhite)
            {
                // 有效计划按规划次序准入. 新预留必须与已获准的对端预留同时容纳, 实际分配仍按物理寿命记账.
                try
                {
                    m_Resources->CheckDeviceResidency(demand.residency);
                    data.effectiveOpaqueResidency = demand.residency;
                }
                catch (const ForwardFailure &)
                {
                    // 本次预留未获准, 本路仍可进入收尾. 按选定策略重新检查实际需求, 仍受对端已获准的预留约束.
                }
            }
            // 写入另计入共享批次, 用于保护有效策略实际未物化的写入.
            try
            {
                frame.m_Data->uploads.ReserveWrites(demand.uploads.first, demand.uploads.second);
                data.opaqueUploadReservation = demand.uploads;
            }
            catch (const ForwardFailure &)
            {
                if (!data.alternate)
                {
                    throw;
                }
                // 待选路径可独立取得更少的私有资源. 若仍使用旧路, 收尾按实际需求重新准入.
            }
        }
        frame.m_Data->planned.set(index);
        return std::nullopt;
    }
    catch (const ForwardFailure &failure)
    {
        if (frame.m_Data)
        {
            RejectView(*frame.m_Data, index);
        }
        return failure;
    }
    catch (const std::bad_alloc &)
    {
        if (frame.m_Data)
        {
            RejectView(*frame.m_Data, index);
        }
        return ForwardFailure{ViewSettingReason::ScenePreparationFailed,
                              Core::BoundedText("Forward plan allocation failed")};
    }

    std::optional<ForwardFailure> ForwardRenderer::SelectOpaquePath(ForwardFrame &frame, PreparedView &view,
        View &owner, std::size_t index, const GraphBufferSupport &buffers)
    {
        auto &storage = *frame.m_Data;
        auto &data = storage.views[index];
        if (data.needs.surfaceOnly)
        {
            return std::nullopt;
        }
        const auto report = [&](ViewSettingReason reason, const Core::BoundedText *detail = nullptr)
        {
            owner.ReportOpaquePreparation(view.scene.scene, view.documentRevision, reason, detail);
        };
        const bool lit = IsLitPreview(view.preview) && !view.previewShadow;
        const auto effective = owner.OpaqueSettings(view.scene.scene).effective;
        view.opaquePath = data.source.opaquePath;
        if (data.alternate)
        {
            const auto &candidate = *data.alternate;
            if (candidate.failure)
            {
                report(candidate.failure->reason, &candidate.failure->description);
                return std::nullopt;
            }
            if (!owner.CanSwitchOpaquePath(view, m_Resources->activeShaders->generation))
            {
                return std::nullopt;
            }
            const auto program = Detail::OpaqueColorProgram(data, candidate.path);
            if (const auto issue = Detail::CheckOpaqueShaders(*m_Resources, data, candidate.needs, program))
            {
                report(issue->reason, &issue->description);
                return std::nullopt;
            }
            const auto display = ResolveDisplaySettings(view.preview, view.requestedAa, view.requestedColorGrading);
            const bool useFog = data.heightFogControls &&
                m_Resources->activeShaders->programs.FindPipeline(HeightFogPipeline);
            if (const auto issue = CheckPreparedAttachmentBytes(data, view.layouts, candidate.needs, display,
                                                                {.heightFog = useFog}))
            {
                report(issue->reason, &issue->description);
                return std::nullopt;
            }
            // 局部失败仍可交付已准备的有效策略. 路径和工作集在私有资源就绪后一起切换.
            try
            {
                m_Resources->ResumeView(index, PendingEffectiveResidency(storage, index));
                Detail::PrepareOpaqueResources(*m_Resources, data, view, candidate.needs, program, buffers);
                view.opaquePath = data.source.opaquePath = candidate.path;
            }
            catch (const ForwardFailure &failure)
            {
                report(failure.reason, &failure.description);
            }
            catch (const std::bad_alloc &)
            {
                const Core::BoundedText detail("Opaque candidate allocation failed");
                report(ViewSettingReason::ScenePreparationFailed, &detail);
            }
        }
        else if (lit && effective != data.source.opaquePath)
        {
            // 没有有效计划时也可保留失败输入. 调用方撤回本路准备, 其它路继续构图.
            if (!owner.CanSwitchOpaquePath(view, m_Resources->activeShaders->generation))
            {
                const auto status = owner.OpaqueSettings(view.scene.scene);
                return ForwardFailure{status.reason, status.detail ? *status.detail :
                    Core::BoundedText("Opaque path submission was rejected")};
            }
            return Detail::CheckOpaqueShaders(*m_Resources, data, data.needs, data.environment.program);
        }
        return std::nullopt;
    }

    void ForwardRenderer::CancelPlannedView(ForwardFrame &frame, std::size_t index) noexcept
    {
        assert(frame.m_Data && frame.m_Data->planned[index]);
        RejectView(*frame.m_Data, index);
    }

    /// @brief 选取帧前已准备的雾程序. 等待或拒绝时移除本路雾参数, 交付透明后工作色与原因.
    static void FinishHeightFog(const Detail::ForwardDevice &device, Detail::ForwardFrameData &data,
                                const PreparedView &view)
    {
        if (!data.heightFogControls)
        {
            return;
        }
        const auto &programs = device.activeShaders->programs;
        if (!programs.FindPipeline(HeightFogPipeline))
        {
            const auto issue = device.CheckSwitchShader(HeightFogPipeline);
            assert(issue);
            data.source.shaderFailures.heightFog = issue->ShaderRejection();
            data.heightFogControls.reset();
            data.heightFogState = issue->reason == ViewSettingReason::ShaderPending ?
                HeightFogState::ShaderPending : HeightFogState::ShaderUnavailable;
            return;
        }
        const auto identity = programs.ProgramContent(HeightFogPipeline.role);
        // 普通前驱比较实际介质与程序摘要. 视线和预曝光随本帧相机保存, 透明前反射有自己的生产身份.
        assert(view.scene.heightFog);
        auto &production = data.heightFogProduction.emplace(HeightFogProduction{*view.scene.heightFog, {}});
        assert(identity.size() == production.program.size());
        std::ranges::copy(identity, production.program.begin());
        data.heightFogState = HeightFogState::Analytic;
    }

    /// @brief 按景深阶段顺序检查冻结代. 首个缺项决定本轮旁路状态, 硬拒绝同时留存具体程序名和原因.
    static DepthOfFieldState FinishDepthOfField(const Detail::ForwardDevice &device, EffectShaderFailures &failures)
    {
        using enum DepthOfFieldState;
        const auto &programs = device.activeShaders->programs;
        for (const auto &phase : PostProcess::DepthOfFieldPhases)
        {
            const Detail::ShaderPipelineRequest key{phase.role, 0};
            if (!programs.FindPipeline(key))
            {
                const auto issue = device.CheckSwitchShader(key);
                assert(issue);
                failures.depthOfField = issue->ShaderRejection();
                return issue->reason == ViewSettingReason::ShaderPending ? ShaderPending : ShaderUnavailable;
            }
        }
        return Physical;
    }

    /// @brief 只检查本布局实际需要的 Bloom 阶段. 首个缺项使整条链旁路, 不把部分层数报告为已应用.
    static BloomReceipt FinishBloom(const Detail::ForwardDevice &device, const PostProcess::BloomPlan &plan,
                                    BloomQuality quality, EffectShaderFailures &failures)
    {
        for (const auto role : PostProcess::BloomPrograms)
        {
            const Detail::ShaderPipelineRequest key{role, 0};
            if (plan.Uses(role) && !device.activeShaders->programs.FindPipeline(key))
            {
                const auto issue = device.CheckSwitchShader(key);
                assert(issue);
                failures.bloom = issue->ShaderRejection();
                return {issue->reason == ViewSettingReason::ShaderPending ?
                    BloomState::ShaderPending : BloomState::ShaderUnavailable};
            }
        }
        return {BloomState::Applied, quality, plan.levels};
    }

    std::optional<ForwardFailure> ForwardRenderer::FinishView(ForwardFrame &frame, const PreparedView &view,
        std::size_t index, const GraphBufferSupport &buffers)
    try
    {
        assert(m_Resources && frame.m_Data && frame.m_Data->planned[index]);
        auto &data = frame.m_Data->views[index];
        assert(data.source.view == view.view && data.source.scene == view.scene.scene);
        if (!frame.m_Data->shaders)
        {
            // 同一帧的两路 View 固定使用这张表, 直至槽安全 Reset.
            frame.m_Data->shaders = m_Resources->activeShaders;
        }
        assert(frame.m_Data->shaders == m_Resources->activeShaders);
        const auto displayMode = Detail::IsShadowPreview(data.environment.program) ?
            PreviewMode::BaseColor : data.source.mode;
        const auto display = ResolveDisplaySettings(displayMode, view.requestedAa, view.requestedColorGrading);
        if (data.taaSample)
        {
            const bool reactive = !data.blend.batches.empty() || !data.refraction.batches.empty();
            const auto &programs = frame.m_Data->shaders->programs;
            for (const bool history : {false, true})
            {
                const Detail::ShaderPipelineRequest key{Detail::TaaProgram(history, reactive), 0};
                // 已冻结代能提供此配方时继续出图. 缺管线的候选才查询新源码的等待或拒绝原因.
                if (!programs.FindPipeline(key))
                {
                    const auto issue = m_Resources->CheckSwitchShader(key);
                    assert(issue);
                    throw *issue;
                }
            }
        }
        // 先确定雾能否参与, 再计算附件占用. 旁路原因属于当前工作色, 与设备上最后一次失败的角色无关.
        FinishHeightFog(*m_Resources, data, view);
        const bool useFog = data.heightFogControls.has_value();
        if (!data.opaqueResourcesReady)
        {
            if (const auto issue = CheckPreparedAttachmentBytes(data, view.layouts, data.needs, display,
                                                                {.heightFog = useFog}))
            {
                throw *issue;
            }
        }
        const auto effectsExceedCapacity = [&](bool ao, bool contact)
        {
            const auto needs = NeedsWithScreenEffects(data, ao, contact);
            const auto render = view.layouts.render.outputExtent;
            const auto output = view.layouts.display.outputExtent;
            return CheckAttachments(render, output, display, view.layouts.render != view.layouts.display, needs) ||
                CheckPreparedAttachmentBytes(data, view.layouts, needs, display,
                                             {.heightFog = useFog, .ambientOcclusion = ao, .contactShadows = contact});
        };
        // 合计额度先撤去接触, 仍过限再释放 AO. 普通颜色始终沿用本轮原图.
        if (data.contactPlan && effectsExceedCapacity(bool(data.aoPlan), true))
        {
            data.contactPlan.reset();
            data.contactReceipt = {{}, ContactShadowReason::AttachmentCapacity};
        }
        if (!data.contactPlan && data.aoPlan && effectsExceedCapacity(true, false))
        {
            data.aoReceipt.reason = AmbientOcclusionReason::AttachmentCapacity;
            data.aoPlan.reset();
        }
        if (!data.needs.surfaceOnly && !m_Resources->RequestDisplay(view.layouts, display))
        {
            Detail::Reject(ViewSettingReason::ShaderPending, "Waiting for prepared display pipelines");
        }
        // 自己的预留随实物结算. 无论哪路先收尾, 分配都继续为对端已获准的预留留出余量.
        m_Resources->ResumeView(index, PendingEffectiveResidency(*frame.m_Data, index));
        if (!data.opaqueResourcesReady)
        {
            Detail::PrepareOpaqueResources(*m_Resources, data, view, data.needs, data.environment.program, buffers);
        }
        Detail::ApplyDrawShaders(*m_Resources, data, view);
        if (data.reflectionReceipt.state == ReflectionState::Primed)
        {
            const bool ao = data.aoPlan.has_value(), contact = data.contactPlan.has_value();
            // 固定附件额度须容纳同布局的追踪帧, 才值得建立历史. 实际首帧仍只声明捕获.
            const auto needs = NeedsWithScreenEffects(data, ao, contact, true);
            if (CheckAttachments(view.layouts.render.outputExtent, view.layouts.display.outputExtent, display,
                                 view.layouts.render != view.layouts.display, needs) ||
                CheckPreparedAttachmentBytes(data, view.layouts, data.needs, display,
                    {.heightFog = useFog, .ambientOcclusion = ao, .contactShadows = contact,
                     .reflectionCapture = true, .reflectionTrace = true}))
            {
                data.reflectionControls.reset();
                data.reflectionReceipt = {.state = ReflectionState::Capacity, .capacity = AmbientOcclusionReason::AttachmentCapacity};
            }
        }
        if (data.depthOfFieldControls)
        {
            // 收尾只能确认程序资格. 每次组图还要按当次存活的屏幕效果核算景深和 Bloom 的容量.
            data.depthOfFieldState = FinishDepthOfField(*m_Resources, data.source.shaderFailures);
            if (data.depthOfFieldState != DepthOfFieldState::Physical)
            {
                data.depthOfFieldControls.reset();
            }
        }
        if (data.bloomPlan)
        {
            data.bloom = FinishBloom(*m_Resources, *data.bloomPlan, view.requestedBloom.quality,
                                     data.source.shaderFailures);
        }
        if (!data.needs.surfaceOnly)
        {
            m_Resources->display.BindStages(data.display, frame.m_Data->shaders->display, display);
            data.displaySettings = display;
        }
        assert(Detail::UsesFroxels(data.environment.program) == bool(data.froxelViewLayout));
        assert(Detail::UsesFroxels(data.environment.program) == data.froxelUpload.has_value());
        data.production = CollectProduction(data, frame.m_Data->shaders->programs);
        data.layerDraws = CollectLayerDraws(view.scene, data);
        // 两份身份都已冻结才确认收尾. 快照分配失败时, 本路仍可沿 RejectView 归还上传预留.
        frame.m_Data->hasPreparedView = true;
        frame.m_Data->planned.reset(index);
        return std::nullopt;
    }
    catch (const ForwardFailure &failure)
    {
        RejectView(*frame.m_Data, index);
        return failure;
    }
    catch (const std::bad_alloc &)
    {
        // 换代后的 caster 准备仍会分配. 只撤销本路, 保留另一路可能引用的共享生产者.
        RejectView(*frame.m_Data, index);
        return ForwardFailure{ViewSettingReason::ScenePreparationFailed,
                              Core::BoundedText("Forward final preparation allocation failed")};
    }

    /// @brief 将声明失败交还本次图的唯一入口, 保留图的具体错误.
    template <typename T>
    static T TakeGraph(GraphResult<T> result)
    {
        if (const auto *error = std::get_if<GraphError>(&result))
        {
            throw *error;
        }
        return std::get<T>(std::move(result));
    }

    /// @brief 仅在本图保存物理资源到最后生产版本及实际范围的映射.
    struct SceneGraphResources
    {
        std::map<RHI::Buffer *, BufferId> buffers;
        std::map<RHI::Texture *, TextureId> textures;

        /// @brief 每页只导入一次. 已接受的区间可读, 新代仍须找到本图的生产者.
        [[nodiscard]] BufferId &BufferVersion(RenderGraph &graph, const RHI::BufferHandle &buffer,
            const Detail::BufferPage *page, bool defined)
        {
            const auto [item, inserted] = buffers.try_emplace(buffer.Get());
            if (inserted)
            {
                std::vector<RHI::BufferRange> initial(0);
                if (page && !page->initialized)
                {
                    for (const auto &entry : page->occupied)
                    {
                        if (entry.owner->accepted)
                        {
                            initial.push_back(entry.range);
                        }
                    }
                }
                const bool initialContents = page ? page->initialized : defined;
                item->second = TakeGraph(graph.ImportBuffer(buffer, {BufferBoundary, BufferBoundary, initialContents},
                                                            std::nullopt, initial));
            }
            return item->second;
        }

        /// @brief 优先取本图的生产版本. 首次以读者身份导入时沿用纹理代的接受状态, 由图检查读取权限.
        [[nodiscard]] TextureId ReadTexture(RenderGraph &graph, const Detail::ResidentTexture &product)
        {
            const auto &texture = product.texture;
            const auto [item, inserted] = textures.try_emplace(texture.Get());
            if (inserted)
            {
                item->second = TakeGraph(graph.ImportTexture(texture,
                    {TextureBoundary, TextureBoundary, product.accepted}));
            }
            return item->second;
        }
    };

    /// @brief 按选入图的 View 收集行写入. 冷表生成一份整页载荷, 暖页按消费集合归并连续区间.
    /// 各行关联实际写 Pass, 供正常提交后对照编译计划确认.
    static void DeclarePageUploads(RenderGraph &graph, SceneGraphResources &resources,
        Detail::ForwardFrameStorage &frame, const std::array<bool, ForwardViewCount> &selected,
        const Detail::PreparedModelAssets *model,
        std::vector<GraphUpload> &uploads, std::map<Detail::Allocation *, std::vector<PassId>> &storageWrites,
        std::vector<std::pair<Detail::BufferPage *, PassId>> &tableWrites)
    {
        std::map<const Detail::Allocation *, unsigned> consumers;
        for (std::size_t index = 0; index < selected.size(); ++index)
        {
            if (!selected[index])
            {
                continue;
            }
            const auto &view = frame.views[index];
            const auto collect = [&](const Detail::StaticDrawWork &work)
            {
                for (const auto &draw : work.draws)
                {
                    consumers[draw.geometry.get()] |= 1u << index;
                    consumers[draw.object.get()] |= 1u << index;
                    consumers[work.materialRows[draw.material].get()] |= 1u << index;
                }
            };
            collect(view);
            collect(view.refraction);
            collect(view.blend);
            if (view.shadow && !view.shadow->depth.retained)
            {
                for (const auto &level : std::span(view.shadow->levels).first(view.shadow->depth.count))
                {
                    collect(level);
                }
            }
        }
        // 用独立消费者位保留候选写入, 避免与仅服务某一路 View 的邻接区间合并.
        if (model)
        {
            for (const auto *entry : model->required)
            {
                consumers[entry] |= 1u << Detail::ModelPreparation;
            }
        }

        struct Write
        {
            const Detail::BufferUpload *source;
            unsigned consumers;
        };
        std::vector<Write> ordered(0);
        for (const auto &upload : frame.uploads.buffers)
        {
            const auto match = consumers.find(upload.revision.get());
            if (upload.page && match != consumers.end())
            {
                ordered.push_back({&upload, match->second});
            }
        }
        std::ranges::sort(ordered, [](const Write &a, const Write &b)
        {
            if (a.source->page != b.source->page)
            {
                return std::less<const Detail::BufferPage *>{}(a.source->page, b.source->page);
            }
            return a.source->offset < b.source->offset;
        });
        for (std::size_t first = 0; first < ordered.size();)
        {
            const auto &head = *ordered[first].source;
            const bool cold = head.page->usage == GraphUsage::ShaderRead && !head.page->initialized;
            auto end = head.offset + head.payload.size();
            auto last = first + 1;
            for (; last < ordered.size(); ++last)
            {
                // 已初始化的页只合并同消费条件下的实际脏区间. 冷表的完整绑定需要一次填满.
                const auto &next = ordered[last];
                if (next.source->page != head.page ||
                    (!cold && (next.consumers != ordered[first].consumers || next.source->offset != end)))
                {
                    break;
                }
                end += next.source->payload.size();
            }

            std::span<const std::byte> bytes = head.payload;
            auto offset = head.offset;
            if (cold)
            {
                // 每个已选行直接写到初始化载荷, 间隙实写零. 同页只登记一次生产和接受.
                offset = 0;
                auto &image = frame.uploads.merged.emplace_back(head.buffer->GetDesc().byteSize);
                for (const auto &part : std::span(ordered).subspan(first, last - first))
                {
                    const auto &source = *part.source;
                    std::ranges::copy(source.payload, image.begin() + source.offset);
                }
                bytes = image;
            }
            else if (last != first + 1)
            {
                // 合并载荷留在封存批中, Graph 的回调直到执行结束都借用此区段.
                auto &merged = frame.uploads.merged.emplace_back(0);
                merged.reserve(static_cast<std::size_t>(end - head.offset));
                for (auto part : std::span(ordered).subspan(first, last - first))
                {
                    merged.insert(merged.end(), part.source->payload.begin(), part.source->payload.end());
                }
                bytes = merged;
            }
            auto &version = resources.BufferVersion(graph, head.buffer, head.page, false);
            version = TakeGraph(AddBufferUpload(graph, version, bytes, uploads, offset,
                                                cold ? &head.page->initializationRecorded : nullptr));
            const auto pass = uploads.back().pass;
            uploads.back().source = GraphUploadSource::ForwardStatic;
            if (cold)
            {
                tableWrites.emplace_back(head.page, pass);
            }
            for (auto part : std::span(ordered).subspan(first, last - first))
            {
                storageWrites[part.source->revision.get()].push_back(pass);
            }
            first = last;
        }
    }

    /// @brief 按资源接续待写版本, 保留已有有效页区间与新写入的不同来源.
    static SceneGraphResources DeclareUploads(RenderGraph &graph, Detail::ForwardFrameStorage &frame,
                                               const std::array<bool, ForwardViewCount> &selected,
                                               const Detail::PreparedModelAssets *model,
                                               std::vector<GraphUpload> &uploads,
                                               std::map<Detail::Allocation *, std::vector<PassId>> &storageWrites,
                                               std::vector<std::pair<Detail::BufferPage *, PassId>> &tableWrites,
                                               std::array<std::vector<PassId>, ForwardViewCount> &viewUploadPasses)
    {
        const auto &batch = frame.uploads;
        SceneGraphResources resources;
        // 选择针对本图. 共享上传可由任一选中准备代保住, 未选路的原始载荷留给后继尝试.
        const auto used = [&](const auto &upload)
        {
            return (model && model->required.contains(upload.revision.get())) ||
                UsesSharedUpload(frame, selected, *upload.revision);
        };
        // 一代几何可有两块缓冲, 一个 cube 可有多个面和 mip. 确认时须能逐笔找到同一代的写入.
        const auto record = [&](Detail::Allocation *storage, std::size_t first, GraphUploadSource source,
                                std::optional<std::size_t> view = {})
        {
            auto &passes = storageWrites[storage];
            for (auto &write : std::span(uploads).subspan(first))
            {
                write.source = source;
                passes.push_back(write.pass);
                if (view)
                {
                    // 灯表可按 ForwardStatic 统计, 但缓冲仍归单个 View. 用写入记录的 view 定位失败.
                    viewUploadPasses[*view].push_back(write.pass);
                }
            }
        };
        for (const auto &upload : batch.textures)
        {
            if (!used(upload))
            {
                continue;
            }
            const auto first = uploads.size();
            const auto &texture = upload.revision->texture;
            auto version = TakeGraph(graph.ImportTexture(texture, {TextureBoundary, TextureBoundary, false}));
            auto width = texture->GetDesc().width;
            for (std::uint32_t mip = 0; mip < upload.levels.size(); ++mip)
            {
                version = TakeGraph(AddTextureUpload(graph, version, upload.levels[mip], std::size_t(width) * 4,
                    uploads, mip, 0, &upload.revision->uploadRecorded)).texture;
                width = std::max(1u, width / 2);
            }
            resources.textures.emplace(texture.Get(), version);
            record(upload.revision.get(), first, GraphUploadSource::ForwardStatic);
        }
        for (const auto &upload : batch.environmentTextures)
        {
            if (!used(upload))
            {
                continue;
            }
            const auto first = uploads.size();
            const auto &texture = upload.revision->texture;
            const auto &desc = texture->GetDesc();
            auto version = TakeGraph(graph.ImportTexture(texture, {TextureBoundary, TextureBoundary, false}));
            if (upload.dfg)
            {
                version = TakeGraph(AddTextureUpload(graph, version, std::as_bytes(std::span(upload.dfg->pixels)),
                    std::size_t(desc.width) * sizeof(upload.dfg->pixels.front()), uploads)).texture;
            }
            else
            {
                // 每个实际面和 mip 是完整写入. 下一层读依赖同一存储的最后生产版本.
                for (std::uint32_t mip = 0; mip < desc.mipLevels; ++mip)
                {
                    const auto &level = upload.environment->Level(upload.role, mip);
                    for (std::uint32_t face = 0; face < desc.arraySize; ++face)
                    {
                        version = TakeGraph(AddTextureUpload(graph, version, std::as_bytes(level.Face(face)),
                            std::size_t(level.edge) * sizeof(Detail::EnvironmentTexel), uploads, mip, face)).texture;
                    }
                }
            }
            resources.textures.emplace(texture.Get(), version);
            record(upload.revision.get(), first, GraphUploadSource::ForwardStatic);
        }
        for (const auto &upload : batch.buffers)
        {
            if (upload.page || (upload.view ? !selected[*upload.view] : !used(upload)))
            {
                continue;
            }
            const auto first = uploads.size();
            auto &version = resources.BufferVersion(graph, upload.buffer, upload.page, false);
            bool *recorded = nullptr;
            if (upload.view)
            {
                auto &view = frame.views[*upload.view];
                if (upload.revision == view.deferredView)
                {
                    recorded = &view.deferredViewWriteRecorded;
                }
            }
            version = TakeGraph(AddBufferUpload(graph, version, upload.payload, uploads, upload.offset, recorded));
            // 每个私有块在本图只追加一笔缓冲写入. 重组时沿新 Pass 传递原标签, 统计再按存活性筛选.
            uploads[first].froxel = upload.froxel;
            record(upload.revision.get(), first, upload.source, upload.view);
        }
        DeclarePageUploads(graph, resources, frame, selected, model, uploads, storageWrites, tableWrites);
        return resources;
    }

    /// @brief 为候选登记后继用途. 已接受范围可直接重用, 待生产范围必须从本图获得完整出口.
    static void DeclareModelOutputs(RenderGraph &graph, SceneGraphResources &resources,
                                    const Detail::PreparedModelAssets &model)
    {
        const auto exportSlice = [&](const Detail::PageSlice &slice, ExportUsage usage)
        {
            const auto version = resources.BufferVersion(graph, slice.page->buffer, slice.page.get(), false);
            if (auto error = graph.Export(version, usage, slice.range))
            {
                throw *error;
            }
        };
        for (const auto &geometry : model.geometry)
        {
            if (!geometry->accepted)
            {
                exportSlice(geometry->vertices, ExportUsage::VertexBuffer);
                exportSlice(geometry->indices, ExportUsage::IndexBuffer);
            }
        }
        std::set<const Detail::BufferPage *> materialPages;
        for (const auto &material : model.materials)
        {
            const auto *page = material->storage.page.get();
            if (!material->accepted && materialPages.insert(page).second)
            {
                // 正常材质绑定以整页为 SSBO, 图尾沿用相同的设备对齐和绑定范围.
                const auto version = resources.BufferVersion(graph, page->buffer, page, false);
                if (auto error = graph.Export(version, ExportUsage::ShaderRead))
                {
                    throw *error;
                }
            }
        }
        for (const auto &texture : model.textures)
        {
            if (!texture->accepted)
            {
                const auto version = resources.ReadTexture(graph, *texture);
                if (auto error = graph.Export(version, ExportUsage::ShaderRead))
                {
                    throw *error;
                }
            }
        }
    }

    /// @brief 本 Pass 的共享页, 原生批次状态及精确参数区间. 借用的集合由 ForwardFrame 保活.
    struct GraphBatch
    {
        BufferAccess vertices;
        BufferAccess indices;
        BufferAccess arguments;
        RHI::BindingSet *renderables;
        RHI::BindingSet *material;
        RHI::GraphicsPipeline *pipeline;
        std::uint32_t commandCount;
        bool alternateLighting; ///< 不透明使用 sheen 布局, 折射后段使用体积布局.
    };

    /// @brief 同一 View 普通颜色可读的两个局部纹理版本. 无效 ID 表示本次尝试省略该项.
    struct OpaqueScreenTextures
    {
        TextureId ao;
        TextureId contact;
        TextureId reflection;
        std::uint32_t reflectionLevels{};
    };

    /// @brief 当前 View 的灯表, 环境和阴影访问, 供几何颜色及屏幕光照创建绑定.
    /// shadowRows 按物理层索引, shadowReferences 将灯行映射到相应组的首层.
    struct LightingInputs
    {
        std::optional<BufferAccess> lights;
        RHI::BindingLayout *lightLayout = nullptr;
        std::optional<BufferAccess> environment;
        std::optional<TextureAccess> dfg;
        std::optional<TextureAccess> reflection;
        std::optional<TextureAccess> sheenReflection;
        std::optional<TextureAccess> refractionBackground;
        std::optional<TextureAccess> volumeOpaqueDepth;
        std::optional<TextureAccess> ambientOcclusion;
        std::optional<TextureAccess> contactShadows;
        std::optional<TextureAccess> screenReflection;
        RHI::Sampler *environmentSampler = nullptr;
        std::optional<BufferAccess> shadowConstants;
        std::optional<BufferAccess> shadowRows;
        std::optional<BufferAccess> shadowReferences;
        std::optional<TextureAccess> shadowImage;
    };

    /// @brief 一个几何 Pass 的图像矩形, View 集合与 Draw 顺序.
    struct SceneRaster
    {
        RHI::ViewportState viewport;
        RHI::BindingSet *view = nullptr;
        RHI::BindingLayout *froxelViewLayout = nullptr;
        std::optional<Detail::FroxelGraphInputs> froxels;
        BufferAccess viewRow{}; ///< 本图的 b0. Froxel 颜色在预检时与四个块合为一组.
        LightingInputs lighting;
        RHI::BindingLayout *alternateLightLayout = nullptr;
        std::vector<GraphBatch> batches;
    };

    /// @brief 同一 Pass 按资源及范围去重, 同页上不同几何或材质区间仍各自保留.
    /// 表键使用本图的存储索引, 值内的 BufferUse 和 TextureAccess 仍携带相应内容版本.
    struct RasterReads
    {
        std::map<std::tuple<std::uint32_t, std::uint64_t, std::uint64_t, GraphUsage>, BufferUse> buffers;
        std::map<std::uint32_t, TextureAccess> textures;

        /// @brief 登记实际读区间. 索引表可绑定整页, 对应的图依赖仍只覆盖使用的行.
        void AddBuffer(BufferAccess access, std::optional<RHI::BufferRange> indexed = std::nullopt)
        {
            buffers.try_emplace(std::tuple{access.resource.Identity().index, access.range.byteOffset,
                                          access.range.byteSize, access.usage}, BufferUse{access, std::nullopt, indexed});
        }
    };

    /// @brief 登记整块常量或结构化缓冲的读取. 同图上传优先, 已驻留的输入沿用导入版本.
    static BufferAccess ReadColorBuffer(RenderGraph &graph, SceneGraphResources &versions, RasterReads &reads,
                                         const RHI::BufferHandle &buffer, GraphUsage usage)
    {
        const BufferAccess access{versions.BufferVersion(graph, buffer, nullptr, true),
                                  {0, buffer->GetDesc().byteSize}, usage};
        reads.AddBuffer(access);
        return access;
    }

    /// @brief 按本轮角色取得共享颜色输入. 诊断仅使用获准的阴影范围.
    static LightingInputs ReadLightingInputs(RenderGraph &graph, SceneGraphResources &versions, RasterReads &reads,
        const Detail::ForwardFrameData &frame, TextureId shadowDepth, RHI::BindingLayout *baseLayout,
        RHI::BindingLayout *alternateLayout = nullptr, OpaqueScreenTextures screen = {})
    {
        LightingInputs lighting;
        lighting.lightLayout = baseLayout;
        const auto readScreenImage = [&](TextureId texture) -> std::optional<TextureAccess>
        {
            if (!texture.IsValid())
            {
                return std::nullopt;
            }
            const TextureAccess access{texture, {}, GraphUsage::Sampled};
            reads.textures.try_emplace(texture.Identity().index, access);
            return access;
        };
        lighting.ambientOcclusion = readScreenImage(screen.ao);
        lighting.contactShadows = readScreenImage(screen.contact);
        if (screen.reflection.IsValid())
        {
            const TextureAccess image{screen.reflection, {.mipCount = screen.reflectionLevels}, GraphUsage::Sampled};
            reads.textures.try_emplace(screen.reflection.Identity().index, image);
            lighting.screenReflection = image;
        }
        const bool preview = Detail::IsShadowPreview(frame.environment.program);
        const auto buffer = [&](const RHI::BufferHandle &handle, GraphUsage usage)
        {
            return ReadColorBuffer(graph, versions, reads, handle, usage);
        };
        if (frame.shadow)
        {
            const auto &shadow = *frame.shadow;
            lighting.shadowConstants = buffer(shadow.constants->buffer, GraphUsage::ConstantBuffer);
            lighting.shadowRows = buffer(shadow.layerRows->buffer, GraphUsage::ShaderRead);
            if (!preview)
            {
                lighting.shadowReferences = buffer(shadow.references->buffer, GraphUsage::ShaderRead);
            }
            const TextureAccess access{shadowDepth, {.layerCount = shadow.depth.count, .aspect = TextureAspect::Depth},
                                       GraphUsage::Sampled};
            lighting.shadowImage = access;
            reads.textures.try_emplace(shadowDepth.Identity().index, access);
        }
        if (!preview)
        {
            lighting.lights = buffer(frame.activeLights->buffer, GraphUsage::ShaderRead);
            const auto &environment = frame.environment;
            const auto sample = [&](const Detail::ResidentTexture &texture)
            {
                const auto version = versions.ReadTexture(graph, texture);
                const auto &desc = texture.texture->GetDesc();
                const TextureAccess access{version, {.mipCount = desc.mipLevels, .layerCount = desc.arraySize},
                                           GraphUsage::Sampled};
                reads.textures.try_emplace(version.Identity().index, access);
                return access;
            };
            const auto samples = [&](std::uint32_t slot)
            {
                const auto inLayout = [slot](const RHI::BindingLayout *layout)
                {
                    return layout && std::ranges::any_of(layout->GetDesc()->bindings, [slot](const auto &item)
                    {
                        return item.type == RHI::ResourceType::Texture_SRV && item.slot == slot;
                    });
                };
                return inLayout(baseLayout) || inLayout(alternateLayout);
            };
            if (samples(Detail::DfgSlot))
            {
                lighting.dfg = sample(*environment.dfg);
                lighting.environmentSampler = environment.sampler.Get();
            }
            if (samples(Detail::ReflectionSlot))
            {
                lighting.reflection = sample(*environment.reflection);
                lighting.environment = buffer(environment.lightingConstants->buffer, GraphUsage::ConstantBuffer);
            }
            if (samples(Detail::SheenReflectionSlot))
            {
                lighting.sheenReflection = sample(*environment.sheenReflection);
            }
        }
        return lighting;
    }

    /// @brief 从有效图像矩形建立光栅视口及同边界的裁剪.
    static RHI::ViewportState RasterViewport(const ViewImageRect &rect)
    {
        RHI::ViewportState state;
        state.AddViewportAndScissorRect(RHI::Viewport(static_cast<float>(rect.x),
            static_cast<float>(rect.x + rect.extent.width), static_cast<float>(rect.y),
            static_cast<float>(rect.y + rect.extent.height), 0.f, 1.f));
        return state;
    }

    /// @brief 几何 Pass 对已排序表面的选择. 两个辅助 Pass 共用 Auxiliary 选择.
    enum class RasterSurfaces : std::uint8_t { All, Core, Auxiliary, Compact };

    /// @brief 将预解析的 Draw 绑定关联到本 Pass 的实际读范围.
    /// 深度和阴影诊断只取基色. 辅助表面写入另取粗糙度与法线. 几何着色由 color 选用 set 3.
    /// 阴影附件使用自己的方形 viewport.
    static SceneRaster RasterInputs(RenderGraph &graph, SceneGraphResources &versions,
        const Detail::StaticDrawWork &work, const ViewImageRect &rect, RasterReads &reads,
        const Detail::ForwardFrameData *color = nullptr, TextureId shadowDepth = {},
        const Detail::FroxelGraphInputs *froxels = nullptr, RasterSurfaces surfaces = RasterSurfaces::All,
        const RefractionBackgroundOutput *background = nullptr, TextureId volumeOpaqueDepth = {},
        const Detail::ForwardPrograms *screenPrograms = nullptr, bool surfaceEligibility = false,
        bool readOnlySurface = false, OpaqueScreenTextures screen = {})
    {
        SceneRaster raster;
        raster.viewport = RasterViewport(rect);
        const auto selected = [surfaces](const Detail::MaterialRow &material)
        {
            return surfaces == RasterSurfaces::All || surfaces == RasterSurfaces::Compact ||
                (surfaces == RasterSurfaces::Core) ==
                (material.route == Detail::OpaqueSurfaceRoute::CoreDeferred);
        };
        if (work.draws.empty() || (surfaces != RasterSurfaces::All &&
            std::ranges::none_of(work.materialRows, [&](const auto &row) { return selected(*row); })))
        {
            return raster;
        }
        const auto readBuffer = [&](const RHI::BufferHandle &handle, GraphUsage usage, RHI::BufferRange range,
                                    const Detail::BufferPage *page,
                                    std::optional<RHI::BufferRange> indexedBinding = std::nullopt)
        {
            BufferAccess access{versions.BufferVersion(graph, handle, page, true), range, usage};
            reads.AddBuffer(access, indexedBinding);
            return access;
        };
        const auto slice = [&](const Detail::PageSlice &storage)
        {
            return readBuffer(storage.page->buffer, storage.page->usage, storage.range, storage.page.get());
        };
        const auto table = [&](const Detail::PageSlice &storage)
        {
            // 冷页依赖同图整页生产. 暖页仍绑定整页, 只有实际实例索引的行带来增量依赖.
            const auto &page = storage.page;
            const RHI::BufferRange binding{0, page->buffer->GetDesc().byteSize};
            const auto range = page->initialized ? storage.range : binding;
            static_cast<void>(readBuffer(page->buffer, GraphUsage::ShaderRead, range, page.get(),
                                        page->initialized ? std::optional{binding} : std::nullopt));
        };
        raster.viewRow = ReadColorBuffer(graph, versions, reads, work.view->buffer, GraphUsage::ConstantBuffer);
        if (froxels)
        {
            assert(color && color->froxelViewLayout);
            raster.froxels = *froxels;
            raster.froxelViewLayout = color->froxelViewLayout.Get();
        }
        else
        {
            raster.view = work.view->binding.Get();
        }
        if (color)
        {
            bool baseLighting = false;
            bool sheenLighting = false;
            for (const auto &draw : work.draws)
            {
                if (selected(*work.materialRows[draw.material]))
                {
                    const bool sheen = Detail::UsesSheen(draw.color);
                    baseLighting |= !sheen;
                    sheenLighting |= sheen;
                }
            }
            const bool ao = screen.ao.IsValid();
            const bool contact = screen.contact.IsValid();
            const auto reflectionIndex = 2 * std::size_t(contact) + std::size_t(ao);
            auto *baseLayout = screen.reflection.IsValid() ? color->reflectionLightLayouts[reflectionIndex].Get() :
                contact ? color->contactLightLayouts[std::size_t(ao)].Get() :
                (ao ? color->aoLightLayout.Get() : color->lightLayout.Get());
            auto *sheenLayout = screen.reflection.IsValid() ? color->reflectionSheenLayouts[reflectionIndex].Get() :
                contact ? color->contactSheenLayouts[std::size_t(ao)].Get() :
                (ao ? color->aoSheenLayout.Get() : color->sheenLightLayout.Get());
            raster.alternateLightLayout = background ? color->volumeLightLayout.Get() :
                sheenLighting ? sheenLayout : nullptr;
            baseLayout = background ? color->refractionLightLayout.Get() : baseLighting ? baseLayout : nullptr;
            raster.lighting = ReadLightingInputs(graph, versions, reads, *color, shadowDepth,
                                                 baseLayout, raster.alternateLightLayout, screen);
            if (background)
            {
                // 透射 LOD 与相邻取样级由同一背景视图决定, 精确声明整个存活的 mip 链.
                const TextureAccess access{background->color, {.mipCount = background->mipCount}, GraphUsage::Sampled};
                raster.lighting.refractionBackground = access;
                reads.textures.try_emplace(background->color.Identity().index, access);
            }
            if (volumeOpaqueDepth.IsValid())
            {
                const TextureAccess access{volumeOpaqueDepth, OpaqueDepthRange, GraphUsage::Sampled};
                raster.lighting.volumeOpaqueDepth = access;
                reads.textures.try_emplace(volumeOpaqueDepth.Identity().index, access);
            }
        }
        const bool preview = color && Detail::IsShadowPreview(color->environment.program);
        // 同一批的实例可以选取不同对象行和材质行. 逐表面登记这些行及几何区间, 重复的读由 readBuffer 合并.
        for (const auto &draw : work.draws)
        {
            const auto &material = *work.materialRows[draw.material];
            if (!selected(material))
            {
                continue;
            }
            static_cast<void>(slice(draw.geometry->vertices));
            static_cast<void>(slice(draw.geometry->indices));
            table(draw.object->storage);
            table(material.storage);
        }
        const bool surfaceWrite = !color && surfaces != RasterSurfaces::All;
        constexpr auto commandBytes = sizeof(RHI::DrawIndexedIndirectArguments);
        raster.batches.reserve(work.batches.size());
        for (const auto &batch : work.batches)
        {
            const auto &draw = work.draws[batch.firstDraw];
            const auto &material = *work.materialRows[draw.material];
            if (!selected(material))
            {
                continue;
            }
            static_cast<void>(ReadColorBuffer(graph, versions, reads, work.instanceBlocks[batch.instanceBlock]->buffer,
                                             GraphUsage::ShaderRead));
            auto slots = color ? Detail::ColorTextureSlots(draw.color) :
                                 Detail::MaterialTexturePrefix(Detail::CoreMaterialTextureCount);
            const auto *base = material.textures.front().get();
            auto *binding = material.binding->Get();
            if (surfaces == RasterSurfaces::Compact)
            {
                slots = Detail::MaterialTexturePrefix(Detail::AuxSurfaceTextureCount);
                if (surfaceEligibility && draw.color == MaterialColorProfile::Anisotropy)
                {
                    slots |= 1u << Detail::StaticAbi::AnisotropyTextureIndex;
                }
            }
            else if (surfaceWrite && surfaces == RasterSurfaces::Auxiliary)
            {
                // 原生配方保留 MASK 基色槽. OPAQUE 的占位与已采样的表面图像合并为同一图读.
                slots = Detail::MaterialTexturePrefix(Detail::AuxSurfaceTextureCount);
                if (surfaceEligibility && material.route == Detail::OpaqueSurfaceRoute::OpaqueForwardExtension &&
                    material.values.anisotropy[0] > 0.f)
                {
                    slots |= 1u << Detail::StaticAbi::AnisotropyTextureIndex;
                }
                if (batch.opaqueAuxiliaryMaterial)
                {
                    base = material.textures[Detail::CoverageTextureCount].get();
                    binding = batch.opaqueAuxiliaryMaterial->Get();
                }
            }
            else if ((!color && !surfaceWrite) || preview)
            {
                slots = Detail::MaterialTexturePrefix(Detail::CoverageTextureCount);
                if (batch.opaqueDepthMaterial)
                {
                    base = work.opaqueDepthTexture.get();
                    binding = batch.opaqueDepthMaterial->Get();
                }
            }
            for (std::size_t i = 0; i < material.textures.size(); ++i)
            {
                if ((slots & (1u << i)) == 0)
                {
                    continue;
                }
                const auto &product = i == 0 ? *base : *material.textures[i];
                const auto version = versions.ReadTexture(graph, product);
                reads.textures.try_emplace(version.Identity().index,
                    TextureAccess{version, {.firstMip = product.sampling.baseMipLevel,
                        .mipCount = product.sampling.numMipLevels}, GraphUsage::Sampled});
            }
            const auto arguments = readBuffer(work.indirect->buffer, GraphUsage::IndirectArgument,
                {batch.firstCommand * commandBytes, batch.commandCount * commandBytes}, nullptr);
            auto *pipeline = (surfaceWrite ? draw.surfacePipeline : (color ? draw.pipeline : draw.depthPipeline)).Get();
            if (surfaces == RasterSurfaces::Compact)
            {
                assert(screenPrograms);
                const auto key = Detail::CompactSurfaceShader(draw, surfaceEligibility, readOnlySurface);
                pipeline = screenPrograms->FindPipeline(key).Get();
                assert(pipeline);
            }
            if (surfaces == RasterSurfaces::Auxiliary && screenPrograms && surfaceEligibility)
            {
                pipeline = screenPrograms->FindPipeline(Detail::SurfaceShader(material, draw, true)).Get();
                assert(pipeline);
            }
            if (screen.ao.IsValid() || screen.contact.IsValid() || screen.reflection.IsValid())
            {
                assert(screenPrograms && color);
                const auto key = Detail::ScreenColorShader(*color, draw, screen.ao.IsValid(), screen.contact.IsValid(), screen.reflection.IsValid());
                pipeline = screenPrograms->FindPipeline(key).Get();
                assert(pipeline);
            }
            raster.batches.push_back({slice(draw.geometry->vertices), slice(draw.geometry->indices), arguments,
                batch.renderables.Get(), binding, pipeline,
                batch.commandCount, color && (background ? draw.color == MaterialColorProfile::Volume :
                                                           Detail::UsesSheen(draw.color))});
        }
        return raster;
    }

    /// @brief 执行只使用图授权的几何, 桥接附件和现成集合. RHI 对集合里的活动资源检查实际范围.
    static GraphFailure DrawScene(PassResources &resources, const SceneRaster &raster,
                                  RHI::CommandList &commands) noexcept
    {
        auto *viewBindings = raster.froxels ? resources.BindingSet(0) : raster.view;
        // 图集合按创建次序寻址. Froxel set 0 可选, 之后是本 Pass 的基础及附加颜色配方.
        // 不透明 DFG-only 的普通及 sheen 布局可共用 set 3. 纯体积时仅有附加集合, 它占第一个灯光位置.
        const auto firstLighting = raster.froxels ? 1u : 0u;
        auto *baseBindings = raster.lighting.lightLayout ? resources.BindingSet(firstLighting) : nullptr;
        auto *alternateBindings = raster.alternateLightLayout ?
            (raster.alternateLightLayout == raster.lighting.lightLayout ? baseBindings :
                resources.BindingSet(firstLighting + (baseBindings ? 1u : 0u))) : nullptr;
        if ((raster.froxels && !viewBindings) || (raster.lighting.lightLayout && !baseBindings) ||
            (raster.alternateLightLayout && !alternateBindings))
        {
            // BindingSet 已将失败记入本 Pass. 停止录制, 由执行器返回该原因.
            return std::nullopt;
        }
        for (const auto &batch : raster.batches)
        {
            auto *vertices = resources.Resolve(batch.vertices.resource, batch.vertices.usage, batch.vertices.range);
            auto *indices = resources.Resolve(batch.indices.resource, batch.indices.usage, batch.indices.range);
            auto *arguments = resources.Resolve(batch.arguments.resource, batch.arguments.usage, batch.arguments.range);
            if (!vertices || !indices || !arguments)
            {
                return std::nullopt;
            }
            RHI::GraphicsState state{};
            // firstIndex 和 baseVertex 已含各自的页内起点. 这里按页基准绑定, 仅命令参数另取字节偏移.
            state.SetFramebuffer(resources.Framebuffer()).SetPipeline(batch.pipeline).SetViewport(raster.viewport)
                .AddBindingSet(viewBindings).AddBindingSet(batch.renderables).AddBindingSet(batch.material)
                .AddVertexBuffer(RHI::VertexBufferBinding().SetBuffer(vertices).SetOffset(0))
                .SetIndexBuffer(RHI::IndexBufferBinding().SetBuffer(indices).SetFormat(RHI::Format::R32_UINT)
                    .SetOffset(0)).SetIndirectParams(arguments);
            if (auto *passBindings = batch.alternateLighting ? alternateBindings : baseBindings)
            {
                state.AddBindingSet(passBindings);
            }
            resources.SetGraphicsState(commands, state);
            commands.DrawIndexedIndirect(static_cast<std::uint32_t>(batch.arguments.range.byteOffset),
                                          batch.commandCount);
        }
        return std::nullopt;
    }

    /// @brief 声明光栅 Pass 的几何和材质读范围, 阴影数组一次声明全部实际采样层.
    static bool DeclareRasterReads(PassBuilder &builder, const RasterReads &reads)
    {
        for (const auto &[index, use] : reads.buffers)
        {
            const auto &access = use.access;
            const bool declared = use.indexedBinding ?
                builder.ReadIndexedRows(access.resource, access.range, *use.indexedBinding) :
                builder.Read(access.resource, access.usage, access.range);
            if (!declared)
            {
                return false;
            }
        }
        for (const auto &[index, access] : reads.textures)
        {
            if (!builder.Read(access.resource, access.usage, access.range))
            {
                return false;
            }
        }
        return true;
    }

    /// @brief 将相机常量与同一图内写出的四块网格数据绑定到 set 0.
    static bool BindFroxelView(PassPreparation &preparation, BufferAccess viewRow,
                               const Detail::FroxelGraphInputs &froxels, RHI::BindingLayout &layout)
    {
        const auto constants = preparation.ReadBuffer(0, viewRow.resource, viewRow.usage, viewRow.range);
        const auto froxelItems = froxels.Bind(preparation);
        if (!constants || !froxelItems)
        {
            return false;
        }
        const std::array items{*constants, (*froxelItems)[0], (*froxelItems)[1], (*froxelItems)[2], (*froxelItems)[3]};
        return preparation.CreateBindingSet(layout, items).has_value();
    }

    /// @brief 由实际用途和共享布局绑定灯, 环境及阴影集合. 纹理视图限于本 Pass 声明的范围.
    static void BindLighting(PassPreparation &preparation, const LightingInputs &data, RHI::BindingLayout *layout)
    {
        if (!layout)
        {
            return;
        }
        std::array<RHI::BindingSetItem, 13> items; ///< 体积 IBL 与阴影同时启用时的完整 PerPass 配方.
        std::size_t count = 0;
        for (const auto &slot : layout->GetDesc()->bindings)
        {
            std::optional<RHI::BindingSetItem> binding;
            if (slot.type == RHI::ResourceType::StructuredBuffer_SRV)
            {
                const auto &access = slot.slot == Detail::ShadowLayersSlot ? *data.shadowRows :
                    (slot.slot == Detail::ShadowReferencesSlot ? *data.shadowReferences : *data.lights);
                binding = preparation.ReadBuffer(slot.slot, access.resource, access.usage, access.range);
            }
            else if (slot.type == RHI::ResourceType::ConstantBuffer)
            {
                const auto &access = slot.slot == Detail::ShadowConstantsSlot ? *data.shadowConstants : *data.environment;
                binding = preparation.ReadBuffer(slot.slot, access.resource, access.usage, access.range);
            }
            else if (slot.type == RHI::ResourceType::Sampler)
            {
                binding = RHI::BindingSetItem::Sampler(slot.slot, data.environmentSampler);
            }
            else if (slot.slot == Detail::ShadowImageSlot)
            {
                const auto &access = *data.shadowImage;
                binding = preparation.SampledTexture(slot.slot, access.resource, access.range,
                                                     RHI::TextureDimension::Texture2DArray);
            }
            else if (slot.slot == Detail::RefractionBackgroundSlot)
            {
                const auto &access = *data.refractionBackground;
                binding = preparation.SampledTexture(slot.slot, access.resource, access.range,
                                                     RHI::TextureDimension::Texture2D);
            }
            else if (slot.slot == Detail::VolumeOpaqueDepthSlot)
            {
                const auto &access = *data.volumeOpaqueDepth;
                binding = preparation.SampledTexture(slot.slot, access.resource, access.range,
                                                     RHI::TextureDimension::Texture2D);
            }
            else if (slot.slot == Detail::ScreenAoSlot)
            {
                const auto &access = *data.ambientOcclusion;
                binding = preparation.SampledTexture(slot.slot, access.resource, access.range);
            }
            else if (slot.slot == Detail::StaticAbi::ScreenReflectionSlot)
            {
                const auto &access = *data.screenReflection;
                binding = preparation.SampledTexture(slot.slot, access.resource, access.range);
            }
            else if (slot.slot == Detail::ScreenContactSlot)
            {
                const auto &access = *data.contactShadows;
                binding = preparation.SampledTexture(slot.slot, access.resource, access.range);
            }
            else
            {
                const bool sheen = slot.slot == Detail::SheenReflectionSlot;
                const bool cube = sheen || slot.slot == Detail::ReflectionSlot;
                assert(cube || slot.slot == Detail::DfgSlot);
                const auto &access = sheen ? *data.sheenReflection : cube ? *data.reflection : *data.dfg;
                binding = preparation.SampledTexture(slot.slot, access.resource, access.range,
                    cube ? RHI::TextureDimension::TextureCube : RHI::TextureDimension::Texture2D);
            }
            if (!binding)
            {
                return;
            }
            assert(count < items.size());
            items[count++] = *binding;
        }
        static_cast<void>(preparation.CreateBindingSet(*layout, std::span(items).first(count)));
    }

    /// @brief Froxel 颜色先保存 set 0, 再保存 set 3. 普通颜色直接借用已有的 set 0.
    static GraphFailure PrepareRasterBindings(PassPreparation &preparation, const SceneRaster &data)
    {
        if (!data.froxels || BindFroxelView(preparation, data.viewRow, *data.froxels, *data.froxelViewLayout))
        {
            BindLighting(preparation, data.lighting, data.lighting.lightLayout);
            if (data.alternateLightLayout != data.lighting.lightLayout)
            {
                BindLighting(preparation, data.lighting, data.alternateLightLayout);
            }
        }
        return std::nullopt;
    }

    static const RHI::Color OpaqueBackground(0.018f, 0.018f, 0.018f, 0.f);

    /// @brief 深度和颜色共享 Draw 顺序及声明规则. 读前置深度时使用只读附件, 从而确定 WAW/RAW 关系.
    static PassId AddGeometryPass(RenderGraph &graph, SceneGraphResources &versions,
        const Detail::ForwardFrameData &frame, TextureId &depth, TextureId *color, bool readOnlyDepth,
        TextureId shadowDepth = {}, const Detail::FroxelGraphInputs *froxels = nullptr,
        TextureId *compact = nullptr, const Detail::ForwardPrograms *screenPrograms = nullptr,
        OpaqueScreenTextures screen = {}, bool reflectionSurface = false)
    {
        RasterReads reads;
        auto raster = RasterInputs(graph, versions, frame, frame.source.layout.rect, reads,
            color ? &frame : nullptr, shadowDepth, froxels, compact ? RasterSurfaces::Compact : RasterSurfaces::All,
            nullptr, {}, screenPrograms, frame.needs.screen.ssrEligibility || reflectionSurface, readOnlyDepth, screen);
        const auto *label = color ? (froxels ? "Forward+ ShadeOpaque" : "Forward ShadeOpaque") :
            compact ? (readOnlyDepth ? "Forward surface preview replay" : "Forward compact opaque surface") :
            "Forward PrepareSurface";
        return TakeGraph(graph.AddPass<SceneRaster>(label,
            [&](PassBuilder &builder, auto &data)
            {
                data = std::move(raster);
                if (!DeclareRasterReads(builder, reads) || (data.froxels && !data.froxels->DeclareReads(builder)))
                {
                    return false;
                }
                const TextureRange depthRange{.aspect = TextureAspect::Depth};
                if (readOnlyDepth)
                {
                    if (!builder.Read(depth, GraphUsage::DepthStencilRead, depthRange))
                    {
                        return false;
                    }
                }
                else
                {
                    depth = builder.Write(depth, GraphUsage::DepthStencilAttachment,
                        {.load = LoadOp::Clear, .clearValue = DepthStencilClear{0.f, 0}}, depthRange);
                }
                if (color)
                {
                    *color = builder.Write(*color, GraphUsage::ColorAttachment,
                         {.load = LoadOp::Clear, .clearValue = OpaqueBackground});
                }
                if (compact)
                {
                    *compact = builder.Write(*compact, GraphUsage::ColorAttachment,
                         {.load = LoadOp::Clear, .clearValue = RHI::Color(0.f)});
                }
                return depth.IsValid() && (!color || color->IsValid()) && (!compact || compact->IsValid());
            }, DrawScene, PrepareRasterBindings));
    }

    /// @brief 使用普通光栅键的顶点属性, 正面及双面约定, 选择覆盖另用单通道和只读深度.
    static Detail::ShaderPipelineRequest SelectionShader(const Detail::DrawRecord &draw) noexcept
    {
        const auto geometry = Detail::GeometryRequest(draw.attributes, draw.mirrored, draw.doubleSided,
            Detail::SurfacePhase::Combined, Detail::LightingProgram::Legacy);
        return {Shader::ProductShader::StaticSelectionMask, geometry.variant};
    }

    static constexpr Detail::ShaderPipelineRequest EditorOverlayPipeline{Shader::ProductShader::EditorOverlay, 0};
    static constexpr Detail::ShaderPipelineRequest PickIconsPipeline{Shader::ProductShader::PickIcons, 0};
    static constexpr Detail::ShaderPipelineRequest PlacementPipeline{Shader::ProductShader::PlacementSample, 0};

    /// @brief 拾取只有私有写深度的固定阶段, 复用同一布局和绕序变体.
    static Detail::ShaderPipelineRequest PickShader(const Detail::DrawRecord &draw) noexcept
    {
        return {Shader::ProductShader::StaticViewportPick, SelectionShader(draw).variant};
    }

    // 落点直接读合成对, 无需重画几何. 实体拾取按深度写入者登记变体, 仅有候选时追加图标仲裁.
    void ForwardRenderer::RequestViewportPick(const ForwardFrame &frame, bool icons, bool placement) noexcept
    {
        auto &demand = m_Resources->shaderDemand;
        if (placement)
        {
            demand.Add(PlacementPipeline, false);
            return;
        }
        const auto &view = frame.m_Data->views.front();
        for (const auto *work : std::array<const Detail::StaticDrawWork *, 2>{&view, &view.refraction})
        {
            for (const auto &draw : work->draws)
            {
                demand.Add(PickShader(draw), false);
            }
        }
        if (icons)
        {
            demand.Add(PickIconsPipeline, false);
        }
    }

    std::optional<ForwardFailure> ForwardRenderer::CheckViewportPick(const ForwardFrame &frame) const noexcept
    {
        assert(m_Resources && frame.m_Data && frame.m_Data->shaders);
        const auto &demand = m_Resources->shaderDemand;
        const auto &programs = frame.m_Data->shaders->programs;
        bool waiting = false;
        // 单次拾取可同时用到多种几何布局和图标. 逐键检查当轮需求, 避免首个等待掩盖另一键的硬拒绝.
        for (auto role : {Shader::ProductShader::StaticViewportPick, Shader::ProductShader::PickIcons,
                          Shader::ProductShader::PlacementSample})
        {
            for (std::size_t variant = 0; variant < Detail::GeometryPipelineSlots; ++variant)
            {
                const Detail::ShaderPipelineRequest key{role, variant};
                if (!demand.Contains(key) || programs.FindPipeline(key))
                {
                    continue;
                }
                if (auto failure = m_Resources->CheckSwitchShader(key);
                    failure && failure->reason != ViewSettingReason::ShaderPending)
                {
                    return failure;
                }
                waiting = true;
            }
        }
        if (!waiting)
        {
            return std::nullopt;
        }
        // 这里比较整轮上限. 当轮额度用完可以等下一轮, 零额度或缓存已满时不能靠重复登记取得新槽.
        const auto &work = m_Resources->shaderStatistics;
        if (!work.budget || work.inCache >= work.cacheLimit)
        {
            return ForwardFailure{ViewSettingReason::ScenePipelineUnavailable,
                                  Core::BoundedText("No native Shader capacity for viewport picking")};
        }
        return ForwardFailure{ViewSettingReason::ShaderPending,
                              Core::BoundedText("Preparing viewport pick programs")};
    }

    /// @brief 计划和重画都按实际可见记录定位实体, 保持选择身份跨批处理不变.
    static bool DrawsSelection(const PreparedView &view, const Detail::DrawRecord &record,
                               Scene::EntityHandle selection) noexcept
    {
        return view.scene.objects[view.scene.primitives[record.source].object].entity == selection;
    }

    void ForwardRenderer::RequestEditorOverlay(const ForwardFrame &frame, const PreparedView &view,
                                               std::optional<Scene::EntityHandle> selection) noexcept
    {
        assert(m_Resources && frame.m_Data && frame.m_Data->planned[0]);
        auto &demand = m_Resources->shaderDemand;
        demand.Add(EditorOverlayPipeline, false);
        const auto &data = frame.m_Data->views.front();
        if (selection && selection->scene == data.source.scene)
        {
            const std::array<const Detail::StaticDrawWork *, 3> works{&data, &data.refraction, &data.blend};
            for (const auto *work : works)
            {
                for (const auto &record : work->draws)
                {
                    if (DrawsSelection(view, record, *selection))
                    {
                        demand.Add(SelectionShader(record), false);
                    }
                }
            }
        }
    }

    std::variant<RHI::GraphicsPipelineHandle, ForwardFailure> ForwardRenderer::PrepareEditorOverlay(
        ForwardFrame &frame, const PreparedView &view, std::optional<Scene::EntityHandle> selection)
    {
        assert(frame.m_Data && frame.m_Data->shaders && m_Resources);
        auto &data = frame.m_Data->views.front();
        data.selectionDraws.clear();
        const auto &programs = frame.m_Data->shaders->programs;
        if (selection && selection->scene == data.source.scene)
        {
            const std::array<const Detail::StaticDrawWork *, 3> works{&data, &data.refraction, &data.blend};
            for (const auto *work : works)
            {
                for (std::size_t batch = 0; batch < work->batches.size(); ++batch)
                {
                    const auto end = batch + 1 == work->batches.size() ? work->draws.size() :
                        work->batches[batch + 1].firstDraw;
                    for (auto draw = work->batches[batch].firstDraw; draw < end; ++draw)
                    {
                        const auto &record = work->draws[draw];
                        if (DrawsSelection(view, record, *selection))
                        {
                            data.selectionDraws.push_back({work, draw, batch});
                        }
                    }
                }
            }
        }
        const auto unavailable = [&](Detail::ShaderPipelineRequest key)
        {
            return m_Resources->CheckSwitchShader(key).value_or(ForwardFailure{ViewSettingReason::ShaderPending,
                Core::BoundedText("Waiting for the frame's editor overlay program")});
        };
        auto pipeline = programs.FindPipeline(EditorOverlayPipeline);
        if (!pipeline)
        {
            return unavailable(EditorOverlayPipeline);
        }
        for (const auto &selected : data.selectionDraws)
        {
            const auto key = SelectionShader(selected.work->draws[selected.draw]);
            if (!programs.FindPipeline(key))
            {
                return unavailable(key);
            }
        }
        return pipeline;
    }

    std::size_t ForwardFrame::SelectionGraphBytes() const noexcept
    {
        // 覆盖 Pass 的逐实例记录, 读范围和共享图版本映射均在构图期结算.
        return 4096 + m_Data->views.front().selectionDraws.size() * 768;
    }

    /// @brief 检查这次物理图实际用到的位置, 材质覆盖与遮挡生产者, 包括不写深度的 BLEND.
    static std::optional<Core::BoundedText> SelectionCoverageFailure(const Detail::ForwardFrameData &view,
        const Detail::ForwardPrograms &programs, bool ao, bool contact, bool trace) noexcept
    {
        ReflectionPrograms producers;
        static_cast<void>(CollectProduction(view, programs, ao, contact, trace, &producers, true));
        // 物理生产者和遮罩程序都与本配置的参照表比对. 任一侧失配时仍可提交网格, 图标和物理色.
        producers.set(std::size_t(Shader::ProductShader::StaticSelectionMask));
        for (const auto &program : Shader::ProductPrograms())
        {
            if (producers.test(std::size_t(program.key.role)) && program.vertex == "Passes/Forward/Static.vert" &&
                !programs.MatchesSelectionCoverage(program.key.role))
            {
                Core::BoundedText reason("Selection outline unavailable: coverage differs from the built program ");
                reason.Append(program.name);
                return reason;
            }
        }
        return std::nullopt;
    }

    /// @brief 通过同批对象, 实例与材质绑定重画单个选中表面. 参数仍使用页内元素索引.
    struct SelectionRaster
    {
        struct Draw
        {
            BufferAccess vertices, indices;
            RHI::BindingSet *view;
            RHI::BindingSet *renderables;
            RHI::BindingSet *material;
            RHI::GraphicsPipeline *pipeline;
            RHI::DrawArguments arguments;
        };
        RHI::ViewportState viewport;
        std::vector<Draw> draws;
    };

    /// @brief 覆盖类重画只读取原批次的基色, 实例, 对象及实际几何区间.
    static SelectionRaster::Draw IdentityDraw(RenderGraph &graph, SceneGraphResources &versions, RasterReads &reads,
        const Detail::StaticDrawWork &work, const Detail::DrawBatch &batch, std::size_t index,
        RHI::GraphicsPipeline &pipeline)
    {
        const auto table = [&](const Detail::PageSlice &slice)
        {
            const auto &page = slice.page;
            const RHI::BufferRange binding{0, page->buffer->GetDesc().byteSize};
            const auto range = page->initialized ? slice.range : binding;
            reads.AddBuffer({versions.BufferVersion(graph, page->buffer, page.get(), true), range,
                GraphUsage::ShaderRead}, page->initialized ? std::optional(binding) : std::nullopt);
        };
        const auto geometry = [&](const Detail::PageSlice &slice)
        {
            BufferAccess access{versions.BufferVersion(graph, slice.page->buffer, slice.page.get(), true),
                slice.range, slice.page->usage};
            reads.AddBuffer(access);
            return access;
        };
        const auto &draw = work.draws[index];
        const auto &material = *work.materialRows[draw.material];
        static_cast<void>(ReadColorBuffer(graph, versions, reads, work.view->buffer, GraphUsage::ConstantBuffer));
        static_cast<void>(ReadColorBuffer(graph, versions, reads, work.instanceBlocks[batch.instanceBlock]->buffer,
                                         GraphUsage::ShaderRead));
        table(draw.object->storage);
        table(material.storage);
        const auto &image = *material.textures.front();
        const auto color = versions.ReadTexture(graph, image);
        reads.textures.try_emplace(color.Identity().index, TextureAccess{color,
            {.firstMip = image.sampling.baseMipLevel, .mipCount = image.sampling.numMipLevels}, GraphUsage::Sampled});
        const auto command = Detail::EncodeCommand(*draw.geometry,
            static_cast<std::uint32_t>(index % Detail::StaticAbi::DrawInstancesCapacity), 1);
        return {geometry(draw.geometry->vertices), geometry(draw.geometry->indices), work.view->binding.Get(),
            batch.renderables.Get(), material.binding->Get(), &pipeline,
            RHI::DrawArguments().SetVertexCount(command.indexCount).SetStartIndexLocation(command.startIndexLocation)
                .SetStartVertexLocation(static_cast<std::uint32_t>(command.baseVertexLocation))
                .SetStartInstanceLocation(command.startInstanceLocation)};
    }

    /// @brief 只声明选中几何的覆盖, 普通场景深度作为同图只读附件.
    static TextureId AddSelectionMask(RenderGraph &graph, SceneGraphResources &versions,
        const Detail::ForwardFrameData &frame, const Detail::ForwardPrograms &programs, TextureId depth)
    {
        RasterReads reads;
        SelectionRaster raster{RasterViewport(frame.source.layout.rect), {}};
        raster.draws.reserve(frame.selectionDraws.size());
        for (const auto &selected : frame.selectionDraws)
        {
            const auto &work = *selected.work;
            const auto pipeline = programs.FindPipeline(SelectionShader(work.draws[selected.draw]));
            raster.draws.push_back(IdentityDraw(graph, versions, reads, work, work.batches[selected.batch],
                selected.draw, *pipeline));
        }
        const auto extent = frame.source.layout.outputExtent;
        const auto target = TakeGraph(graph.CreateTexture({.width = extent.width, .height = extent.height,
            .format = RHI::Format::R8_UNORM, .debugName = "Editor selection mask", .isRenderTarget = true}));
        TextureId mask;
        static_cast<void>(TakeGraph(graph.AddPass<SelectionRaster>("Editor selection coverage",
            [&](PassBuilder &builder, SelectionRaster &data)
            {
                data = std::move(raster);
                mask = builder.Write(target, GraphUsage::ColorAttachment,
                    {.load = LoadOp::Clear, .clearValue = RHI::Color(0.f)});
                return mask.IsValid() && DeclareRasterReads(builder, reads) &&
                    builder.Read(depth, GraphUsage::DepthStencilRead, OpaqueDepthRange);
            }, +[](PassResources &resources, const SelectionRaster &data, RHI::CommandList &commands) noexcept -> GraphFailure
            {
                for (const auto &draw : data.draws)
                {
                    auto *vertices = resources.Resolve(draw.vertices.resource, draw.vertices.usage, draw.vertices.range);
                    auto *indices = resources.Resolve(draw.indices.resource, draw.indices.usage, draw.indices.range);
                    if (!vertices || !indices)
                    {
                        return {};
                    }
                    RHI::GraphicsState state;
                    state.SetFramebuffer(resources.Framebuffer()).SetPipeline(draw.pipeline).SetViewport(data.viewport)
                        .AddBindingSet(draw.view).AddBindingSet(draw.renderables).AddBindingSet(draw.material)
                        .AddVertexBuffer(RHI::VertexBufferBinding().SetBuffer(vertices))
                        .SetIndexBuffer(RHI::IndexBufferBinding().SetBuffer(indices).SetFormat(RHI::Format::R32_UINT));
                    resources.SetGraphicsState(commands, state);
                    commands.DrawIndexed(draw.arguments);
                }
                return {};
            })));
        return mask;
    }

    /// @brief 一个工作实体只占一条捕获记录, 索引零始终留给清屏.
    class PickTable
    {
    public:
        explicit PickTable(std::vector<Scene::EntityHandle> &lookup) noexcept : m_Lookup(lookup) {}

        /// @pre 调用者已经核对本轮所有表面和图标总数的非零容量.
        std::uint32_t Add(Scene::EntityHandle entity)
        {
            const auto key = std::pair{entity.index, entity.generation};
            const auto [item, inserted] = m_Indices.try_emplace(key, 0);
            if (inserted)
            {
                m_Lookup.push_back(entity);
                item->second = static_cast<std::uint32_t>(m_Lookup.size());
            }
            return item->second;
        }

    private:
        std::vector<Scene::EntityHandle> &m_Lookup;
        std::map<std::pair<std::uint32_t, std::uint64_t>, std::uint32_t> m_Indices;
    };

    /// @brief 复用原几何页及材质集合. 每个 Draw 另绑定同一实例块对应的拾取索引区间.
    struct PickRaster
    {
        struct Draw
        {
            SelectionRaster::Draw geometry;
            std::uint64_t indexOffset;
        };
        RHI::ViewportState viewport;
        BufferId indices;
        std::vector<Draw> draws;
    };

    /// @brief 拾取上传在正常图中独立计费, 旁路时重新编译实际存活的账单.
    static BufferId UploadPickBuffer(RenderGraph &graph, std::vector<GraphUpload> &uploads,
        std::span<const std::byte> bytes, bool vertex)
    {
        const auto buffer = TakeGraph(graph.CreateBuffer({.byteSize = bytes.size(),
            .debugName = vertex ? "Viewport pick instances" : "Viewport pick controls",
            .isVertexBuffer = vertex, .isConstantBuffer = !vertex}));
        const auto result = TakeGraph(AddBufferUpload(graph, buffer, bytes, uploads));
        uploads.back().source = GraphUploadSource::ViewportPick;
        return result;
    }

    /// @brief 重放实际深度写入顺序. 保留原实例页内行号, 拾取索引从独立实例流取得.
    static TextureId AddPickRaster(RenderGraph &graph, SceneGraphResources &versions,
        std::vector<GraphUpload> &uploads, const Detail::ForwardFrameData &view, const SceneFrame &scene,
        const Detail::ForwardPrograms &programs, PickGraphWork &pick, PickTable &table, RHI::ViewportState viewport)
    {
        const auto count = view.draws.size() + view.refraction.draws.size();
        pick.indices.resize(count);
        RasterReads reads;
        PickRaster raster{viewport, {}, {}};
        raster.draws.reserve(count);
        const auto append = [&](const Detail::StaticDrawWork &work, RasterSurfaces surfaces, std::size_t base, bool marker)
        {
            for (std::size_t b = 0; b < work.batches.size(); ++b)
            {
                const auto &batch = work.batches[b];
                const auto end = b + 1 < work.batches.size() ? work.batches[b + 1].firstDraw : work.draws.size();
                for (auto i = batch.firstDraw; i < end; ++i)
                {
                    const auto &draw = work.draws[i];
                    const bool core = work.materialRows[draw.material]->route == Detail::OpaqueSurfaceRoute::CoreDeferred;
                    if (surfaces != RasterSurfaces::All && (surfaces == RasterSurfaces::Core) != core)
                    {
                        continue;
                    }
                    const auto pipeline = programs.FindPipeline(PickShader(draw));
                    if (!pipeline)
                    {
                        throw GraphError{GraphErrorCode::InvalidResource, Core::BoundedText("Viewport pick Shader is not ready")};
                    }
                    const auto &entity = scene.objects[scene.primitives[draw.source].object].entity;
                    auto &entry = pick.indices[base + i];
                    entry = {table.Add(entity), std::uint32_t(marker)};
                    // 首实例已经含页内行号. 第二路顶点缓冲只偏移到不透明或折射工作集的块首.
                    const auto offset = base + batch.instanceBlock * Detail::StaticAbi::DrawInstancesCapacity;
                    raster.draws.push_back({IdentityDraw(graph, versions, reads, work, batch, i, *pipeline),
                        offset * sizeof(entry)});
                }
            }
        };
        if (view.needs.deferredLighting)
        {
            append(view, RasterSurfaces::Core, 0, false);
            append(view, RasterSurfaces::Auxiliary, 0, false);
        }
        else
        {
            append(view, RasterSurfaces::All, 0, false);
        }
        // 折射接在最终不透明深度之后. 只有透明标记变体会丢弃零覆盖 BLEND, 普通排序 BLEND 不写深度.
        append(view.refraction, RasterSurfaces::All, view.draws.size(), bool(view.taaSample));
        if (count != 0)
        {
            raster.indices = UploadPickBuffer(graph, uploads, std::as_bytes(std::span(pick.indices)), true);
        }
        const auto extent = view.source.layout.outputExtent;
        const auto id = TakeGraph(graph.CreateTexture({.width = extent.width, .height = extent.height,
            .format = RHI::Format::R32_UINT, .debugName = "Viewport pick ID", .isRenderTarget = true}));
        const auto depth = TakeGraph(graph.CreateTexture({.width = extent.width, .height = extent.height,
            .format = DepthFormat, .debugName = "Viewport pick depth", .isRenderTarget = true}));
        TextureId output;
        static_cast<void>(TakeGraph(graph.AddPass<PickRaster>("Viewport pick ID",
            [&](PassBuilder &builder, PickRaster &data)
            {
                data = std::move(raster);
                output = builder.Write(id, GraphUsage::ColorAttachment,
                    {.load = LoadOp::Clear, .clearValue = std::uint32_t{0}});
                return output.IsValid() && builder.Write(depth, GraphUsage::DepthStencilAttachment,
                    {.load = LoadOp::Clear, .clearValue = DepthStencilClear{0.f, 0}}, OpaqueDepthRange).IsValid() &&
                    (data.draws.empty() || builder.Read(data.indices, GraphUsage::VertexBuffer)) &&
                    DeclareRasterReads(builder, reads);
            }, +[](PassResources &resources, const PickRaster &data, RHI::CommandList &commands) noexcept -> GraphFailure
            {
                if (data.draws.empty())
                {
                    return {};
                }
                auto *ids = resources.Resolve(data.indices, GraphUsage::VertexBuffer);
                for (const auto &entry : data.draws)
                {
                    const auto &draw = entry.geometry;
                    auto *vertices = resources.Resolve(draw.vertices.resource, draw.vertices.usage, draw.vertices.range);
                    auto *indices = resources.Resolve(draw.indices.resource, draw.indices.usage, draw.indices.range);
                    if (!ids || !vertices || !indices)
                    {
                        return {};
                    }
                    RHI::GraphicsState state;
                    state.SetFramebuffer(resources.Framebuffer()).SetPipeline(draw.pipeline).SetViewport(data.viewport)
                        .AddBindingSet(draw.view).AddBindingSet(draw.renderables).AddBindingSet(draw.material)
                        .AddVertexBuffer(RHI::VertexBufferBinding().SetBuffer(vertices))
                        .AddVertexBuffer(RHI::VertexBufferBinding().SetBuffer(ids).SetSlot(1).SetOffset(entry.indexOffset))
                        .SetIndexBuffer(RHI::IndexBufferBinding().SetBuffer(indices).SetFormat(RHI::Format::R32_UINT));
                    resources.SetGraphicsState(commands, state);
                    commands.DrawIndexed(draw.arguments);
                }
                return {};
            })));
        return output;
    }

    static TextureId AddPickIcons(RenderGraph &graph, std::vector<GraphUpload> &uploads, const ForwardOutput &source,
        PickGraphWork &pick, PickTable &table, RHI::GraphicsPipeline &pipeline, RHI::ViewportState viewport,
        TextureId id);

    /// @brief 读取一对实际配对的颜色覆盖和代表深度. 整数结果与普通拾取共用复制协议.
    /// @pre pixel 为本图有效渲染矩形内的画布坐标. 两个输入都取透明合成后的版本, 不读显示叠加.
    static TextureId AddPlacementSample(RenderGraph &graph, std::vector<GraphUpload> &uploads,
        const ForwardOutput &source, const Detail::ForwardPrograms &programs, PickGraphWork &pick,
        std::array<std::uint32_t, 2> pixel)
    {
        // 接口匹配不能证明背景与深度的编码约定未变. 取样程序还须匹配本次构建的模块记录.
        const auto pipeline = programs.FindPipeline(PlacementPipeline);
        if (!pipeline || !programs.MatchesSelectionCoverage(Shader::ProductShader::PlacementSample))
        {
            throw GraphError{GraphErrorCode::InvalidResource,
                             Core::BoundedText("Placement sample shader does not match this build")};
        }
        const Shader::Generated::PlacementSample::PlacementControls controls{{pixel[0], pixel[1], 0, 0}};
        const auto bytes = std::as_bytes(std::span(&controls, 1));
        pick.iconControls.assign(bytes.begin(), bytes.end());
        const auto cb = UploadPickBuffer(graph, uploads, pick.iconControls, false);
        const auto texture = TakeGraph(graph.CreateTexture({.width = 1, .height = 1,
            .format = RHI::Format::R32_UINT, .debugName = "Placement sample", .isRenderTarget = true}));
        struct Sample
        {
            RHI::GraphicsPipeline *pipeline;
            TextureId color, depth;
            BufferId controls;
        };
        TextureId output;
        static_cast<void>(TakeGraph(graph.AddPass<Sample>("Model placement",
            [&](PassBuilder &builder, Sample &data)
            {
                data = {pipeline.Get(), source.composite->hdrColor, source.composite->depth, cb};
                output = builder.Write(texture, GraphUsage::ColorAttachment,
                    {.load = LoadOp::Clear, .clearValue = std::uint32_t{0xfffffffe}});
                return output.IsValid() && builder.Read(data.depth, GraphUsage::Sampled, OpaqueDepthRange) &&
                    builder.Read(data.color, GraphUsage::Sampled) && builder.Read(cb, GraphUsage::ConstantBuffer);
            }, +[](PassResources &resources, const Sample &data, RHI::CommandList &commands) noexcept -> GraphFailure
            {
                RHI::GraphicsState state;
                state.SetFramebuffer(resources.Framebuffer()).SetPipeline(data.pipeline)
                    .SetViewport(RasterViewport({0, 0, {1, 1}})).AddBindingSet(resources.BindingSet(0));
                resources.SetGraphicsState(commands, state);
                commands.Draw(RHI::DrawArguments().SetVertexCount(3));
                return {};
            }, +[](PassPreparation &prep, const Sample &data) -> GraphFailure
            {
                const auto constants = prep.ReadBuffer(0, data.controls, GraphUsage::ConstantBuffer);
                const auto color = prep.SampledTexture(1, data.color);
                const auto depth = prep.SampledTexture(2, data.depth, OpaqueDepthRange);
                if (constants && color && depth)
                {
                    const std::array items{*constants, *color, *depth};
                    static_cast<void>(prep.CreateBindingSet(*data.pipeline->GetDesc().bindingLayouts.front(), items));
                }
                return {};
            })));
        return output;
    }

    /// @brief 普通点击按实际表面重画 ID, 再按图标锚点的遮挡顺序仲裁.
    static TextureId AddPickIdentity(RenderGraph &graph, SceneGraphResources &versions, std::vector<GraphUpload> &uploads,
        const Detail::ForwardFrameData &view, const Detail::ForwardShaderGeneration &shaders, const ForwardOutput &source,
        PickGraphWork &pick, bool ao, bool contact, bool trace, std::array<std::uint32_t, 2> pixel)
    {
        const auto &request = pick.request;
        const auto count = view.draws.size() + view.refraction.draws.size();
        if (count > ForwardBufferLimit / sizeof(pick.indices.front()) ||
            !CanEncodePickIndices(count, request.icons.size()))
        {
            throw GraphError{GraphErrorCode::TransientBudgetExceeded, Core::BoundedText("Viewport pick index capacity exhausted")};
        }
        const auto &programs = shaders.programs;
        ReflectionPrograms producers;
        static_cast<void>(CollectProduction(view, programs, ao, contact, trace, &producers, true, false));
        for (const auto &program : Shader::ProductPrograms())
        {
            if (producers.test(std::size_t(program.key.role)) && program.vertex == "Passes/Forward/Static.vert" &&
                !programs.MatchesSelectionCoverage(program.key.role))
            {
                Core::BoundedText reason("Viewport pick coverage differs from the built program ");
                reason.Append(program.name);
                throw GraphError{GraphErrorCode::InvalidResource, reason};
            }
        }
        if (count != 0 && (!programs.FindPipeline(PickShader(view.draws.empty() ? view.refraction.draws.front() :
            view.draws.front())) || !programs.MatchesSelectionCoverage(Shader::ProductShader::StaticViewportPick)))
        {
            throw GraphError{GraphErrorCode::InvalidResource, Core::BoundedText("Viewport pick Shader is unavailable or differs from the built coverage program")};
        }
        const auto iconProgram = request.icons.empty() ? RHI::GraphicsPipelineHandle{} : programs.FindPipeline(PickIconsPipeline);
        if (!request.icons.empty() && (!iconProgram || !programs.MatchesSelectionCoverage(Shader::ProductShader::PickIcons) ||
            !programs.MatchesSelectionCoverage(Shader::ProductShader::EditorOverlay)))
        {
            throw GraphError{GraphErrorCode::InvalidResource, Core::BoundedText("Viewport pick icon visibility program is unavailable or mismatched")};
        }
        // UV 来自原按下所在的显示矩形. 复制使用本图的深度和相机, 只在换算渲染像素时加一次本图抖动.
        auto viewport = RasterViewport(source.source.layout.rect);
        const auto x = static_cast<int>(pixel[0]);
        const auto y = static_cast<int>(pixel[1]);
        viewport.scissorRects.front() = RHI::Rect(x, x + 1, y, y + 1);
        // 上一候选可能填过身份表但没有进入录制. 索引从本次光栅的绘制顺序重新生成.
        PickTable table(pick.lookup);
        auto id = AddPickRaster(graph, versions, uploads, view, pick.view.scene, programs, pick, table, viewport);
        if (iconProgram)
        {
            id = AddPickIcons(graph, uploads, source, pick, table, *iconProgram, viewport, id);
        }
        return id;
    }

    /// @brief 核对原呈现与本图的生产参数, 再选择实体 ID 或落点位型的复制来源.
    /// @note 声明失败由调用者在录制前撤下该分支. 录制过的复制须按实际提交结算, 无法靠重建撤回.
    static void AddPickReadback(RenderGraph &graph, SceneGraphResources &versions, std::vector<GraphUpload> &uploads,
        const Detail::ForwardFrameData &view, const Detail::ForwardShaderGeneration &shaders, const ForwardOutput &source,
        PickGraphWork &pick, bool ao, bool contact, bool trace)
    {
        const auto &request = pick.request;
        if (!source.composite || !IsLitPreview(pick.view.preview) || pick.view.previewShadow ||
            request.view != source.source.view || request.scene != source.source.scene ||
            request.contentRevision != source.source.contentRevision || request.path != pick.view.opaquePath ||
            request.cameraRevision != pick.view.cameraRevision || request.requestRevision != pick.view.requestRevision ||
            request.shaderGeneration != shaders.generation || request.layouts.render != source.source.layout ||
            request.layouts.display != source.displayLayout || !SamePickCamera(request.camera, source.source.camera))
        {
            throw GraphError{GraphErrorCode::InvalidResource, Core::BoundedText("Viewport pick source changed")};
        }
        pick.lookup.clear();
        pick.copyRecorded = false;
        const auto &camera = source.source.camera;
        auto pixel = PickPixel(source.source.layout.rect, request.uv, camera.jitterPixels);
        TextureId id;
        if (request.placement)
        {
            id = AddPlacementSample(graph, uploads, source, shaders.programs, pick, pixel);
            pick.sampleCamera = camera;
            pixel = {0, 0}; // 单点附件只写一个像素. 原采样位置由 UV 和实际生产相机复算.
        }
        else
        {
            id = AddPickIdentity(graph, versions, uploads, view, shaders, source, pick, ao, contact, trace, pixel);
        }
        struct PickCopy
        {
            TextureId source;
            RHI::TextureSlice slice;
            PickGraphWork *pick;
        };
        static_cast<void>(TakeGraph(graph.AddPass<PickCopy>("Viewport pick readback", [&](PassBuilder &builder, PickCopy &data)
        {
            data = {id, RHI::TextureSlice().SetOrigin(pixel[0], pixel[1]).SetSize(1, 1, 1), &pick};
            return builder.Read(id, GraphUsage::CopySource) && builder.MarkReadback(id);
        }, +[](PassResources &resources, const PickCopy &data, RHI::CommandList &commands) noexcept -> GraphFailure
        {
            if (auto *texture = resources.Resolve(data.source, GraphUsage::CopySource))
            {
                data.pick->copyRecorded = true;
                commands.CopyTexture(&data.pick->staging, RHI::TextureSlice().SetSize(1, 1, 1), texture, data.slice);
            }
            return {};
        })));
    }

    /// @brief 候选顺序来自输入帧的叠加, 锚点遮挡使用本图的合成深度. scissor 限定最终写入的像素.
    struct PickIconRaster
    {
        RHI::GraphicsPipeline *pipeline;
        RHI::ViewportState viewport;
        TextureId depth;
        BufferId controls, icons;
        std::uint32_t count;
    };

    /// @brief 仅写已通过叠加可见性测试的 ID. 原实例顺序为重叠图标提供优先级.
    static TextureId AddPickIcons(RenderGraph &graph, std::vector<GraphUpload> &uploads, const ForwardOutput &source,
        PickGraphWork &pick, PickTable &table, RHI::GraphicsPipeline &pipeline, RHI::ViewportState viewport,
        TextureId id)
    {
        namespace Abi = Shader::Generated::PickIcons;
        const auto rect = [](const ViewImageRect &area)
        {
            return std::array{area.x, area.y, area.extent.width, area.extent.height};
        };
        const auto &jitter = source.source.camera.jitterPixels;
        const Abi::PickIconControls controls{rect(source.displayLayout.rect), rect(source.source.layout.rect),
            {static_cast<float>(jitter[0]), static_cast<float>(jitter[1]), 0, 0}};
        const auto constants = std::as_bytes(std::span(&controls, 1));
        pick.iconControls.assign(constants.begin(), constants.end());
        std::vector<Abi::PickIconInstance> icons;
        icons.reserve(pick.request.icons.size());
        for (const auto &icon : pick.request.icons)
        {
            icons.push_back({icon.anchor, {table.Add(icon.entity), 0, 0, 0}});
        }
        const auto instances = std::as_bytes(std::span(icons));
        pick.iconInstances.assign(instances.begin(), instances.end());
        const auto cb = UploadPickBuffer(graph, uploads, pick.iconControls, false);
        const auto vb = UploadPickBuffer(graph, uploads, pick.iconInstances, true);
        TextureId output;
        static_cast<void>(TakeGraph(graph.AddPass<PickIconRaster>("Viewport pick visible icons",
            [&](PassBuilder &builder, PickIconRaster &data)
            {
                data = {&pipeline, viewport, source.composite->depth, cb, vb, static_cast<std::uint32_t>(icons.size())};
                output = builder.Write(id, GraphUsage::ColorAttachment, {.load = LoadOp::Load});
                return output.IsValid() && builder.Read(data.depth, GraphUsage::Sampled, OpaqueDepthRange) &&
                    builder.Read(data.controls, GraphUsage::ConstantBuffer) && builder.Read(data.icons, GraphUsage::VertexBuffer);
            }, +[](PassResources &resources, const PickIconRaster &data, RHI::CommandList &commands) noexcept -> GraphFailure
            {
                if (auto *iconsBuffer = resources.Resolve(data.icons, GraphUsage::VertexBuffer))
                {
                    RHI::GraphicsState state;
                    state.SetFramebuffer(resources.Framebuffer()).SetPipeline(data.pipeline).SetViewport(data.viewport)
                        .AddBindingSet(resources.BindingSet(0))
                        .AddVertexBuffer(RHI::VertexBufferBinding().SetBuffer(iconsBuffer));
                    resources.SetGraphicsState(commands, state);
                    commands.Draw(RHI::DrawArguments().SetVertexCount(3).SetInstanceCount(data.count));
                }
                return {};
            }, +[](PassPreparation &prep, const PickIconRaster &data) -> GraphFailure
            {
                const auto cbItem = prep.ReadBuffer(0, data.controls, GraphUsage::ConstantBuffer);
                const auto depth = prep.SampledTexture(2, data.depth, OpaqueDepthRange);
                if (cbItem && depth)
                {
                    const std::array items{*cbItem, *depth};
                    static_cast<void>(prep.CreateBindingSet(*data.pipeline->GetDesc().bindingLayouts.front(), items));
                }
                return {};
            })));
        return output;
    }

    /// @brief 命中时只读导入已接受的层组. 新组按子视图顺序写连续物理层, 每次 Write 接续上一图版本.
    /// 存活的空 caster 层也执行 Clear/Store. 跨帧保留由建立颜色消费者的调用方声明.
    static TextureId DeclareShadowDepth(RenderGraph &graph, SceneGraphResources &resources,
                                             const Detail::ShadowFrame &frame)
    {
        const auto &group = frame.depth;
        const TextureRange all{.layerCount = group.count, .aspect = TextureAspect::Depth};
        if (group.retained)
        {
            return TakeGraph(graph.ImportTexture(group.retained, Detail::SampledState(all.aspect), all));
        }
        constexpr auto *label = "Shadow depth";
        auto depth = TakeGraph(graph.CreateTexture({.width = group.edge, .height = group.edge, .arraySize = group.count,
            .format = ShadowDepthFormat, .dimension = RHI::TextureDimension::Texture2DArray,
            .debugName = label, .isRenderTarget = true}));
        const ViewImageRect rect{.extent = {group.edge, group.edge}};
        for (std::uint32_t layer = 0; layer < group.count; ++layer)
        {
            RasterReads reads;
            auto raster = RasterInputs(graph, resources, frame.levels[layer], rect, reads);
            const TextureRange range{.firstLayer = layer, .aspect = TextureAspect::Depth};
            static_cast<void>(TakeGraph(graph.AddPass<SceneRaster>(label,
                [&](PassBuilder &builder, auto &data)
                {
                    data = std::move(raster);
                    if (!DeclareRasterReads(builder, reads))
                    {
                        return false;
                    }
                    depth = builder.Write(depth, GraphUsage::DepthStencilAttachment,
                        {.load = LoadOp::Clear, .clearValue = DepthStencilClear{ShadowDepthConvention::Clear, 0}}, range);
                    return depth.IsValid();
                }, DrawScene)));
        }
        return depth;
    }

    /// @brief 天空读取本图的一个完整基础 cube, 加载不透明工作色后只填其未覆盖 RGB.
    struct SkyPass
    {
        TextureId sky;
        BufferAccess view;
        RHI::Sampler *sampler;
        RHI::GraphicsPipeline *pipeline;
        RHI::BindingLayout *layout;
        RHI::ViewportState viewport;
    };

    /// @brief 在有效矩形内加载上一版工作色, 以目的 alpha 混入天空. 保留已有的深度版本.
    /// @return 本次天空实际读取的 cube 版本, 供同图预览取单面. 未绘制天空时返回无效身份.
    static TextureId AddSky(RenderGraph &graph, SceneGraphResources &resources, const Detail::ForwardFrameData &frame,
                          TextureId &color)
    {
        const auto &environment = frame.environment;
        if (!environment.sky)
        {
            return {};
        }
        const auto &view = environment.skyConstants->buffer;
        const auto cube = resources.ReadTexture(graph, *environment.sky);
        const BufferAccess constants{resources.BufferVersion(graph, view, nullptr, true), {0, view->GetDesc().byteSize},
                                     GraphUsage::ConstantBuffer};
        static_cast<void>(TakeGraph(graph.AddPass<SkyPass>("Forward Sky",
            [&](PassBuilder &builder, SkyPass &data)
            {
                data = {cube, constants, environment.sampler.Get(), environment.skyPipeline.Get(),
                        environment.skyLayout.Get(), RasterViewport(frame.source.layout.rect)};
                color = builder.Write(color, GraphUsage::ColorAttachment, {.load = LoadOp::Load});
                return color.IsValid() && builder.Read(cube, GraphUsage::Sampled) &&
                       builder.Read(constants.resource, constants.usage, constants.range);
            }, +[](PassResources &resources, const SkyPass &data, RHI::CommandList &commands) noexcept -> GraphFailure
            {
                RHI::GraphicsState state;
                state.SetPipeline(data.pipeline).SetFramebuffer(resources.Framebuffer())
                    .SetViewport(data.viewport).AddBindingSet(resources.BindingSet(0));
                resources.SetGraphicsState(commands, state);
                commands.Draw(RHI::DrawArguments().SetVertexCount(3).SetInstanceCount(1));
                return std::nullopt;
            }, +[](PassPreparation &preparation, const SkyPass &data) -> GraphFailure
            {
                const auto view = preparation.ReadBuffer(0, data.view.resource, data.view.usage, data.view.range);
                const auto sky = preparation.SampledTexture(0, data.sky, std::nullopt, RHI::TextureDimension::TextureCube);
                if (view && sky)
                {
                    const std::array items{*view, *sky, RHI::BindingSetItem::Sampler(0, data.sampler)};
                    static_cast<void>(preparation.CreateBindingSet(*data.layout, items));
                }
                return std::nullopt;
            })));
        return cube;
    }

    /// @brief 从透明前的工作色复制有效图像, 供同图消费者读取独立的线性 HDR mip 链.
    /// 返回的只读版本继承已定义的 mip 0. 各级共用这一份背景存储.
    static RefractionBackgroundOutput AddRefractionBackground(RenderGraph &graph, TextureId source,
                                                               const ViewImageRect &rect)
    {
        static constexpr TextureRange BaseMip{};
        const auto [width, height] = rect.extent;
        const auto mipCount = Detail::RefractionMipCount(rect.extent);
        auto color = TakeGraph(graph.CreateTexture({.width = width, .height = height, .mipLevels = mipCount,
            .format = WorkingFormat, .debugName = "Refraction background", .isRenderTarget = true}));
        // 源矩形带渲染画布偏移, 目标 mip 0 的整层恰好等于矩形大小. 复制时不重采样或施加曝光.
        struct RefractionBackgroundCopy
        {
            TextureId source, destination;
            RHI::TextureSlice sourceRegion;
        };
        const auto basePass = TakeGraph(graph.AddPass<RefractionBackgroundCopy>("Copy refraction background",
            [&](PassBuilder &builder, RefractionBackgroundCopy &data)
            {
                color = builder.Write(color, GraphUsage::CopyDestination, {.coverage = WriteCoverage::Full}, BaseMip);
                data = {source.AsReadOnly(), color, RHI::TextureSlice().SetOrigin(rect.x, rect.y).SetSize(width, height)};
                return color.IsValid() && builder.Read(source, GraphUsage::CopySource, BaseMip);
            }, +[](PassResources &resources, const RefractionBackgroundCopy &data,
                   RHI::CommandList &commands) noexcept -> GraphFailure
            {
                auto *source = resources.Resolve(data.source, GraphUsage::CopySource, BaseMip);
                auto *destination = resources.Resolve(data.destination, GraphUsage::CopyDestination, BaseMip);
                if (source && destination)
                {
                    commands.CopyTexture(destination, {}, source, data.sourceRegion);
                }
                return std::nullopt;
            }));
        // 两个 Pass 分别定义基础级和其余级. 只读 mip 0 的消费者可以单独保留复制.
        if (mipCount > 1)
        {
            struct RefractionBackgroundMips
            {
                TextureId base, generated;
                TextureRange levels;
            };
            static_cast<void>(TakeGraph(graph.AddPass<RefractionBackgroundMips>("Generate refraction background mips",
                [&](PassBuilder &builder, RefractionBackgroundMips &data)
                {
                    const TextureRange levels{.firstMip = 1, .mipCount = mipCount - 1};
                    const auto base = color.AsReadOnly();
                    if (!builder.Read(base, GraphUsage::CopySource, BaseMip))
                    {
                        return false;
                    }
                    color = builder.Write(color, GraphUsage::CopyDestination, {.coverage = WriteCoverage::Full}, levels);
                    data = {base, color, levels};
                    return color.IsValid();
                }, +[](PassResources &resources, const RefractionBackgroundMips &data,
                       RHI::CommandList &commands) noexcept -> GraphFailure
                {
                    auto *base = resources.Resolve(data.base, GraphUsage::CopySource, BaseMip);
                    auto *texture = resources.Resolve(data.generated, GraphUsage::CopyDestination, data.levels);
                    if (base && texture && !RHI::GenerateMipmaps(commands, texture, {0, data.levels.mipCount + 1, 0, 1}))
                    {
                        return GraphError{GraphErrorCode::ExecutionFailed,
                            Core::BoundedText("Refraction background mip generation failed"), {}};
                    }
                    return std::nullopt;
                })));
        }
        return {color.AsReadOnly(), rect, mipCount, basePass};
    }

    /// @brief 以核心材质批次绘制同一份四附件快照, 深度与资格位显式初始化以支持池内存复用.
    static CoreGBufferOutput DeclareCoreSurface(RenderGraph &graph, SceneGraphResources &versions,
                                                const Detail::ForwardFrameData &frame)
    {
        CoreGBufferOutput surface{};
        surface.rect = frame.source.layout.rect;
        const auto extent = frame.source.layout.outputExtent;
        const auto texture = [&](RHI::Format format, const char *name)
        {
            return TakeGraph(graph.CreateTexture({.width = extent.width, .height = extent.height,
                .format = format, .debugName = name, .isRenderTarget = true}));
        };
        constexpr std::array names{"G0 base color and AO", "G1 normal and material", "G2 pre-exposed emission", "G3 flags"};
        for (std::size_t i = 0; i < surface.colors.size(); ++i)
        {
            surface.colors[i] = texture(surface.Formats[i], names[i]);
        }
        surface.depth = texture(DepthFormat, "Opaque surface reverse depth");
        RasterReads reads;
        auto raster = RasterInputs(graph, versions, frame, surface.rect, reads, nullptr, {}, nullptr,
                                   RasterSurfaces::Core);
        surface.producer = TakeGraph(graph.AddPass<SceneRaster>("Core GBuffer",
            [&](PassBuilder &builder, SceneRaster &data)
            {
                data = std::move(raster);
                if (!DeclareRasterReads(builder, reads))
                {
                    return false;
                }
                for (auto i : Detail::CoreSurfaceAttachments)
                {
                    TextureWriteOps ops{.load = LoadOp::Clear, .clearValue = RHI::Color(0.f)};
                    if (surface.Formats[i] == RHI::Format::R16_UINT)
                    {
                        ops.clearValue = std::uint32_t{0};
                    }
                    auto &color = surface.colors[i];
                    color = builder.Write(color, GraphUsage::ColorAttachment, ops);
                    if (!color.IsValid())
                    {
                        return false;
                    }
                }
                surface.depth = builder.Write(surface.depth, GraphUsage::DepthStencilAttachment,
                    {.load = LoadOp::Clear, .clearValue = DepthStencilClear{0.f, 0}}, TextureRange{.aspect = TextureAspect::Depth});
                return surface.depth.IsValid();
            }, DrawScene));
        return surface;
    }

    /// @brief 核心阶段初始化整个表面, 辅助批次随后以同一栅格的最近覆盖接续 G1, G3 和 D32.
    static CoreGBufferOutput PrepareDeferredSurface(RenderGraph &graph, SceneGraphResources &versions,
        const Detail::ForwardFrameData &frame, const Detail::ForwardPrograms *reflectionPrograms = nullptr)
    {
        auto surface = DeclareCoreSurface(graph, versions, frame);
        if (!frame.HasAuxiliarySurface())
        {
            return surface;
        }
        RasterReads reads;
        auto raster = RasterInputs(graph, versions, frame, surface.rect, reads, nullptr, {}, nullptr,
            RasterSurfaces::Auxiliary, nullptr, {}, reflectionPrograms,
            reflectionPrograms || (frame.needs.screen.ssrEligibility && !frame.needs.NeedsForwardSurface()));
        surface.producer = TakeGraph(graph.AddPass<SceneRaster>("SurfaceAux",
            [&](PassBuilder &builder, SceneRaster &data)
            {
                data = std::move(raster);
                if (!DeclareRasterReads(builder, reads))
                {
                    return false;
                }
                // G0 和 G2 保留核心阶段的版本. 两个 Load 加上下方深度 Load 保留孔内和遮挡后的表面.
                for (auto index : Detail::AuxSurfaceAttachments)
                {
                    auto &attachment = surface.colors[index];
                    attachment = builder.Write(attachment, GraphUsage::ColorAttachment, {.load = LoadOp::Load});
                    if (!attachment.IsValid())
                    {
                        return false;
                    }
                }
                surface.depth = builder.Write(surface.depth, GraphUsage::DepthStencilAttachment,
                    {.load = LoadOp::Load}, TextureRange{.aspect = TextureAspect::Depth});
                return surface.depth.IsValid();
            }, DrawScene));
        return surface;
    }

    /// @brief 屏幕颜色的冻结输入. 纯背景初始化时 pipeline 为空且没有采样或灯光依赖.
    struct DeferredLightingPass
    {
        CoreGBufferOutput surface;
        BufferAccess view;
        BufferAccess reconstruction;
        RHI::BindingLayout *froxelLayout = nullptr;
        RHI::BindingLayout *surfaceLayout = nullptr;
        RHI::GraphicsPipeline *pipeline = nullptr;
        Detail::FroxelGraphInputs froxels;
        LightingInputs lighting;
    };

    /// @brief 按屏幕 Pipeline 的顺序保存 View, 表面及共享灯光三个集合.
    /// 录制时按预检保存的顺序取回集合 0, 1, 2, 分别对应 Shader set 0, 1, 3.
    /// 资源解析或建集失败由 PassPreparation 记录, 无 Pipeline 的背景 Pass 只执行附件清除.
    static GraphFailure BindDeferredLighting(PassPreparation &preparation, const DeferredLightingPass &data)
    {
        if (!data.pipeline || !BindFroxelView(preparation, data.view, data.froxels, *data.froxelLayout))
        {
            return std::nullopt;
        }
        const auto constants = preparation.ReadBuffer(Detail::DeferredViewSlot, data.reconstruction.resource,
                                                       data.reconstruction.usage, data.reconstruction.range);
        const auto depth = preparation.SampledTexture(Detail::GBufferDepthSlot, data.surface.depth, OpaqueDepthRange);
        if (!constants || !depth)
        {
            return std::nullopt;
        }
        std::array<RHI::BindingSetItem, CoreGBufferOutput::Formats.size() + 2> items;
        items.front() = *constants;
        items.back() = *depth;
        for (std::uint32_t index = 0; index < data.surface.colors.size(); ++index)
        {
            const auto color = preparation.SampledTexture(Detail::GBufferFirstSlot + index,
                                                           data.surface.colors[index]);
            if (!color)
            {
                return std::nullopt;
            }
            items[index + 1] = *color;
        }
        if (preparation.CreateBindingSet(*data.surfaceLayout, items))
        {
            BindLighting(preparation, data.lighting, data.lighting.lightLayout);
        }
        return std::nullopt;
    }

    /// @brief 以最终表面资格遮罩屏幕颜色, 工作域自发光和各项共享受光直接写到已初始化的 HDR.
    static void ShadeDeferredOpaque(RenderGraph &graph, SceneGraphResources &versions,
        const Detail::ForwardFrameData &frame, const CoreGBufferOutput &surface, TextureId &color,
        TextureId shadowDepth, const Detail::FroxelGraphInputs *froxels,
        const Detail::ForwardPrograms &programs, OpaqueScreenTextures screen)
    {
        RasterReads reads;
        DeferredLightingPass pass{};
        if (frame.deferredPipeline)
        {
            assert(froxels && frame.deferredView && frame.froxelViewLayout && frame.deferredSurfaceLayout);
            pass.surface = surface;
            const bool ao = screen.ao.IsValid();
            const bool contact = screen.contact.IsValid();
            pass.pipeline = ao || contact || screen.reflection.IsValid() ?
                programs.FindPipeline({Detail::ScreenColorRole(frame.deferredColor->role, ao, contact, screen.reflection.IsValid()), 0}).Get() :
                frame.deferredPipeline.Get();
            assert(pass.pipeline);
            pass.froxelLayout = frame.froxelViewLayout.Get();
            pass.surfaceLayout = frame.deferredSurfaceLayout.Get();
            pass.froxels = *froxels;
            pass.view = ReadColorBuffer(graph, versions, reads, frame.view->buffer, GraphUsage::ConstantBuffer);
            pass.reconstruction = ReadColorBuffer(graph, versions, reads, frame.deferredView->buffer,
                                                  GraphUsage::ConstantBuffer);
            auto *lightLayout = screen.reflection.IsValid() ?
                frame.reflectionLightLayouts[2 * std::size_t(contact) + std::size_t(ao)].Get() : contact ? frame.contactLightLayouts[std::size_t(ao)].Get() :
                (ao ? frame.aoLightLayout.Get() : frame.lightLayout.Get());
            pass.lighting = ReadLightingInputs(graph, versions, reads, frame, shadowDepth, lightLayout, nullptr, screen);
        }
        static_cast<void>(TakeGraph(graph.AddPass<DeferredLightingPass>(
            pass.pipeline ? "DeferredLighting" : "Deferred opaque background",
            [&](PassBuilder &builder, DeferredLightingPass &data)
            {
                data = pass;
                if (data.pipeline)
                {
                    if (!DeclareRasterReads(builder, reads) || !data.froxels.DeclareReads(builder) ||
                        !builder.Read(surface.depth, GraphUsage::Sampled, OpaqueDepthRange))
                    {
                        return false;
                    }
                    for (const auto attachment : surface.colors)
                    {
                        if (!builder.Read(attachment, GraphUsage::Sampled))
                        {
                            return false;
                        }
                    }
                }
                color = builder.Write(color, GraphUsage::ColorAttachment,
                                     {.load = LoadOp::Clear, .clearValue = OpaqueBackground});
                return color.IsValid();
            }, +[](PassResources &resources, const DeferredLightingPass &data, RHI::CommandList &commands) noexcept -> GraphFailure
            {
                if (data.pipeline)
                {
                    auto *view = resources.BindingSet(0);
                    auto *surfaceBindings = resources.BindingSet(1);
                    auto *lighting = resources.BindingSet(2);
                    if (view && surfaceBindings && lighting)
                    {
                        RHI::GraphicsState state;
                        state.SetPipeline(data.pipeline).SetFramebuffer(resources.Framebuffer())
                            .SetViewport(RasterViewport(data.surface.rect))
                            .AddBindingSet(view).AddBindingSet(surfaceBindings).AddBindingSet(lighting);
                        resources.SetGraphicsState(commands, state);
                        commands.Draw(RHI::DrawArguments().SetVertexCount(3).SetInstanceCount(1));
                    }
                }
                return std::nullopt;
            }, BindDeferredLighting)));
    }

    /// @brief 沿 SurfaceAux 的批次次序重画已覆盖的颜色. 读取最终 D32, 保留其它像素的核心色或底色.
    static PassId AddOpaqueForwardExtensions(RenderGraph &graph, SceneGraphResources &versions,
        const Detail::ForwardFrameData &frame, const CoreGBufferOutput &surface, TextureId &color,
        TextureId shadowDepth, const Detail::FroxelGraphInputs *froxels,
        const Detail::ForwardPrograms &programs, OpaqueScreenTextures screen)
    {
        if (!frame.HasAuxiliarySurface())
        {
            return {};
        }
        RasterReads reads;
        auto raster = RasterInputs(graph, versions, frame, surface.rect, reads, &frame, shadowDepth, froxels,
            RasterSurfaces::Auxiliary, nullptr, {}, &programs, false, false, screen);
        return TakeGraph(graph.AddPass<SceneRaster>("Forward opaque extensions",
            [&](PassBuilder &builder, SceneRaster &data)
            {
                data = std::move(raster);
                if (!DeclareRasterReads(builder, reads) || (data.froxels && !data.froxels->DeclareReads(builder)) ||
                    !builder.Read(surface.depth, GraphUsage::DepthStencilRead, OpaqueDepthRange))
                {
                    return false;
                }
                color = builder.Write(color, GraphUsage::ColorAttachment, {.load = LoadOp::Load});
                return color.IsValid();
            }, DrawScene, PrepareRasterBindings));
    }

    /// @brief 同格式复制整个透明前附件, 保留矩形外像素. 历史保活独立 HDR, 折射后段独立写 D32.
    static TextureId CopyOpaqueAttachment(RenderGraph &graph, TextureId input, ViewExtent extent, TextureRange range,
        RHI::Format format, const char *label)
    {
        auto target = TakeGraph(graph.CreateTexture({.width = extent.width, .height = extent.height,
            .format = format, .debugName = label, .isRenderTarget = true}));
        struct AttachmentCopy
        {
            TextureId source, destination;
            TextureRange range;
        };
        static_cast<void>(TakeGraph(graph.AddPass<AttachmentCopy>(label, [&](PassBuilder &builder, AttachmentCopy &data)
        {
            target = builder.Write(target, GraphUsage::CopyDestination, {.coverage = WriteCoverage::Full}, range);
            data = {input.AsReadOnly(), target, range};
            return target.IsValid() && builder.Read(input, GraphUsage::CopySource, range);
        }, +[](PassResources &resources, const AttachmentCopy &data, RHI::CommandList &commands) noexcept -> GraphFailure
        {
            auto *source = resources.Resolve(data.source, GraphUsage::CopySource, data.range);
            auto *destination = resources.Resolve(data.destination, GraphUsage::CopyDestination, data.range);
            if (source && destination)
            {
                commands.CopyTexture(destination, {}, source, {});
            }
            return std::nullopt;
        })));
        return target;
    }

    /// @brief 从透明前合成对接续薄壁与体积. 原 D32 供体积采样, 新 D32 表示折射后的遮挡.
    static PassId AddRefraction(RenderGraph &graph, SceneGraphResources &versions,
        const Detail::ForwardFrameData &frame, const RefractionBackgroundOutput &background, TextureId shadowDepth,
        CompositeOutput &composite)
    {
        const auto opaqueDepth = composite.depth;
        composite.depth = CopyOpaqueAttachment(graph, opaqueDepth, frame.source.layout.outputExtent, OpaqueDepthRange,
                                              DepthFormat, "Copy refraction depth");
        RasterReads reads;
        const auto volumeDepth = frame.volumeLightLayout ? opaqueDepth : TextureId{};
        auto raster = RasterInputs(graph, versions, frame.refraction, frame.source.layout.rect, reads, &frame,
                                   shadowDepth, nullptr, RasterSurfaces::All, &background, volumeDepth);
        return TakeGraph(graph.AddPass<SceneRaster>(frame.volumeLightLayout ? "Refraction with volume" : "Thin refraction",
            [&](PassBuilder &builder, SceneRaster &data)
            {
                data = std::move(raster);
                if (!DeclareRasterReads(builder, reads))
                {
                    return false;
                }
                composite.hdrColor = builder.Write(composite.hdrColor, GraphUsage::ColorAttachment,
                                                   {.load = LoadOp::Load});
                composite.depth = builder.Write(composite.depth, GraphUsage::DepthStencilAttachment,
                                                {.load = LoadOp::Load}, OpaqueDepthRange);
                if (composite.reactive.IsValid())
                {
                    composite.reactive = builder.Write(composite.reactive, GraphUsage::ColorAttachment,
                        {.load = LoadOp::Clear, .clearValue = std::uint32_t{0}});
                    if (!composite.reactive.IsValid())
                    {
                        return false;
                    }
                }
                return composite.hdrColor.IsValid() && composite.depth.IsValid();
            }, DrawScene, PrepareRasterBindings));
    }

    /// @brief 三条不透明路径共用透明后段. 固定混合加载目的色, 深度只作遮挡测试.
    static PassId AddSortedAlphaBlend(RenderGraph &graph, SceneGraphResources &versions,
        const Detail::ForwardFrameData &frame, CompositeOutput &composite, TextureId shadowDepth, bool refracted)
    {
        if (frame.blend.batches.empty())
        {
            return {};
        }
        RasterReads reads;
        auto raster = RasterInputs(graph, versions, frame.blend, frame.source.layout.rect, reads, &frame, shadowDepth);
        return TakeGraph(graph.AddPass<SceneRaster>("Sorted Alpha Blend",
            [&](PassBuilder &builder, SceneRaster &data)
            {
                data = std::move(raster);
                if (!DeclareRasterReads(builder, reads) ||
                    !builder.Read(composite.depth, GraphUsage::DepthStencilRead, OpaqueDepthRange))
                {
                    return false;
                }
                composite.hdrColor = builder.Write(composite.hdrColor, GraphUsage::ColorAttachment,
                                                   {.load = LoadOp::Load});
                if (composite.reactive.IsValid())
                {
                    // 折射已清过标记并可能写入 1. 只有 BLEND 首次使用这张附件时才清零.
                    const auto ops = refracted ? TextureWriteOps{.load = LoadOp::Load} :
                        TextureWriteOps{.load = LoadOp::Clear, .clearValue = std::uint32_t{0}};
                    composite.reactive = builder.Write(composite.reactive, GraphUsage::ColorAttachment, ops);
                    if (!composite.reactive.IsValid())
                    {
                        return false;
                    }
                }
                return composite.hdrColor.IsValid();
            }, DrawScene, PrepareRasterBindings));
    }

    /// @brief 从不透明和天空的末版构造共享透明后段, 返回同一渲染画布的只读颜色与遮挡深度.
    /// 显式背景读者可以独立保留复制或 mip 生成. 只有折射绘制会替换合成对的深度.
    static CompositeOutput AddRefractionAndSortedTransparency(RenderGraph &graph, SceneGraphResources &versions,
        const Detail::ForwardFrameData &frame, TextureId workingColor, ForwardOutput &output)
    {
        CompositeOutput composite{workingColor, output.opaqueDepth};
        if (frame.taaSample && (!frame.blend.batches.empty() || !frame.refraction.batches.empty()))
        {
            const auto extent = frame.source.layout.outputExtent;
            composite.reactive = TakeGraph(graph.CreateTexture({.width = extent.width, .height = extent.height,
                .format = PostProcess::TaaValidityFormat, .debugName = "Transparent TAA validity", .isRenderTarget = true}));
        }
        if (frame.needs.refractionBackground)
        {
            // 用透明前工作色的版本建立独立背景. 图依赖将复制排在后续颜色覆盖之前.
            output.refractionBackground = AddRefractionBackground(graph, workingColor, frame.source.layout.rect);
        }
        if (!frame.refraction.batches.empty())
        {
            assert(output.refractionBackground);
            output.refractionPass = AddRefraction(graph, versions, frame, *output.refractionBackground,
                                                  output.shadowDepth, composite);
        }
        const bool refracted = output.refractionPass.IsValid();
        output.blendPass = AddSortedAlphaBlend(graph, versions, frame, composite, output.shadowDepth, refracted);
        output.lastWorkingPass = output.blendPass.IsValid() ? output.blendPass :
            output.refractionPass.IsValid() ? output.refractionPass : output.lastOpaquePass;
        // 仅 BLEND 时仍交付不透明 D32, 但 RGB 可能含其它深度的贡献. 两项信息须分别提供给时域读者.
        const bool marked = composite.reactive.IsValid();
        return {composite.hdrColor.AsReadOnly(), composite.depth.AsReadOnly(),
            {refracted ? CompositeDepthSource::Refraction : CompositeDepthSource::Opaque,
             !marked && (refracted || output.blendPass.IsValid()), marked},
            marked ? composite.reactive.AsReadOnly() : TextureId{}};
    }

    /// @brief 普通读者需要紧凑表面时写主 D32. 专属诊断重画只在末版主 D32 上等深测试.
    static SurfaceOutput AddForwardCompactSurface(RenderGraph &graph, SceneGraphResources &resources,
        const Detail::ForwardFrameData &frame, const Detail::ForwardPrograms &programs, TextureId &depth,
        bool readOnlyDepth, bool reflectionSurface = false)
    {
        const auto extent = frame.source.layout.outputExtent;
        auto attachment = TakeGraph(graph.CreateTexture({.width = extent.width, .height = extent.height,
            .format = RHI::Format::RGBA16_FLOAT, .debugName = "Compact opaque surface", .isRenderTarget = true}));
        const auto producer = AddGeometryPass(graph, resources, frame, depth, nullptr, readOnlyDepth,
            {}, nullptr, &attachment, &programs, {}, reflectionSurface);
        return {depth, attachment, {}, producer, frame.needs.screen.ssrEligibility || reflectionSurface};
    }

    /// @brief 只为普通计划声明主 D32 的生产方式. 早期深度由实际屏幕读者或普通路径需求决定.
    /// 显式附加 GBuffer 有独立的深度与胜出顺序, 另行交付给它自己的读者.
    static void PrepareForwardSurface(RenderGraph &graph, SceneGraphResources &resources,
        const Detail::ForwardFrameData &frame, ForwardOutput &output, const Detail::ForwardPrograms &programs,
        bool, bool screenLighting, bool reflectionSurface)
    {
        if (frame.needs.coreGBuffer)
        {
            output.coreGBuffer = PrepareDeferredSurface(graph, resources, frame);
        }
        const auto extent = frame.source.layout.outputExtent;
        output.opaqueDepth = TakeGraph(graph.CreateTexture({.width = extent.width, .height = extent.height,
            .format = DepthFormat, .debugName = "Forward reverse depth", .isRenderTarget = true}));
        if (frame.needs.NeedsForwardSurface() || screenLighting)
        {
            output.surface = AddForwardCompactSurface(graph, resources, frame, programs, output.opaqueDepth, false, reflectionSurface);
            output.depthPass = output.surface->producer;
        }
        else if (frame.needs.NeedsEarlyDepth())
        {
            output.depthPass = AddGeometryPass(graph, resources, frame, output.opaqueDepth, nullptr, false);
        }
    }

    /// @brief Deferred 屏幕光照和辅助几何共用同一份末版 D32.
    static void PrepareDeferredOpaqueSurface(RenderGraph &graph, SceneGraphResources &resources,
        const Detail::ForwardFrameData &frame, ForwardOutput &output, const Detail::ForwardPrograms &programs,
        bool previewSurface, bool screenLighting, bool reflectionSurface)
    {
        output.coreGBuffer = PrepareDeferredSurface(graph, resources, frame, reflectionSurface ? &programs : nullptr);
        output.opaqueDepth = output.coreGBuffer->depth;
        if (frame.needs.screen.NeedsSurface() || previewSurface || screenLighting)
        {
            const auto &surface = *output.coreGBuffer;
            output.surface = SurfaceOutput{surface.depth, surface.colors[1], surface.colors[3], surface.producer,
                                          frame.needs.screen.ssrEligibility || reflectionSurface};
        }
    }

    /// @brief 全灯和 Froxel 颜色共用几何入口, 按选定角色取得相应绑定.
    static void ShadeForwardOpaque(RenderGraph &graph, SceneGraphResources &resources,
        const Detail::ForwardFrameData &frame, ForwardOutput &output, TextureId &workingColor,
        const Detail::FroxelGraphInputs *froxels, const Detail::ForwardPrograms &programs)
    {
        const OpaqueScreenTextures screen{output.ambientOcclusion ? output.ambientOcclusion->visibility : TextureId{},
                                          output.contactShadows, output.reflectionMips, output.reflectionLevels};
        output.colorPass = AddGeometryPass(graph, resources, frame, output.opaqueDepth, &workingColor,
            output.depthPass.IsValid(), output.shadowDepth, froxels, nullptr, &programs, screen);
    }

    /// @brief 核心屏幕颜色后接续只读等深辅助绘制. 最终 D32 继续属于表面生产者.
    static void ShadeDeferredView(RenderGraph &graph, SceneGraphResources &resources,
        const Detail::ForwardFrameData &frame, ForwardOutput &output, TextureId &workingColor,
        const Detail::FroxelGraphInputs *froxels, const Detail::ForwardPrograms &programs)
    {
        const auto &surface = *output.coreGBuffer;
        const OpaqueScreenTextures screen{output.ambientOcclusion ? output.ambientOcclusion->visibility : TextureId{},
                                          output.contactShadows, output.reflectionMips, output.reflectionLevels};
        ShadeDeferredOpaque(graph, resources, frame, surface, workingColor, output.shadowDepth, froxels, programs, screen);
        output.colorPass = AddOpaqueForwardExtensions(graph, resources, frame, surface, workingColor,
                                                      output.shadowDepth, froxels, programs, screen);
    }

    /// @brief 将同一不透明策略的表面与着色入口配对, 输出的工作色和 D32 交给共享后段.
    struct OpaqueStrategy
    {
        decltype(&PrepareForwardSurface) prepareSurface;
        decltype(&ShadeForwardOpaque) shadeOpaque;
    };

    static constexpr std::array OpaqueStrategies{
        OpaqueStrategy{PrepareForwardSurface, ShadeForwardOpaque},
        OpaqueStrategy{PrepareForwardSurface, ShadeForwardOpaque},
        OpaqueStrategy{PrepareDeferredOpaqueSurface, ShadeDeferredView},
    };
    static_assert(OpaqueStrategies.size() == std::size_t(OpaquePath::Deferred) + 1);

    // 当前图的 RGBA 以局部栅格递减. 横向临时层和纵向落点分别声明, 禁止采样尚未写出的级.
    static void AddReflectionMips(RenderGraph &graph, std::vector<GraphUpload> &uploads, ForwardOutput &output,
        const Detail::ForwardFrameData &frame, const Detail::ForwardPrograms &programs)
    {
        const auto extent = frame.source.layout.rect.extent;
        const auto levels = Detail::ReflectionMipCount(extent);
        auto texture = TakeGraph(graph.CreateTexture({.width = extent.width, .height = extent.height, .mipLevels = levels,
            .format = WorkingFormat, .debugName = "Filtered screen reflection", .isRenderTarget = true}));
        texture = TakeGraph(Detail::AddReflectionTrace(graph, uploads, *output.surface, *output.depthHierarchy,
            *frame.reflectionHistory, *frame.reflectionControls, texture, programs));
        constexpr TextureWriteOps full{.coverage = WriteCoverage::Full};
        for (std::uint32_t level = 1; level < levels; ++level)
        {
            const auto src = Detail::ScreenMipExtent(extent, level - 1);
            const auto dst = Detail::ScreenMipExtent(extent, level);
            const ViewExtent intermediate{dst.width, src.height};
            auto temp = TakeGraph(graph.CreateTexture({.width = intermediate.width, .height = intermediate.height,
                .format = WorkingFormat, .debugName = "Horizontal reflection filter", .isRenderTarget = true}));
            auto *pipeline = programs.FindPipeline({Shader::ProductShader::ScreenReflectionGaussian, 0}).Get();
            temp = TakeGraph(Detail::AddScreenImagePass(graph, uploads, "Gaussian reflection X",
                {.depth = texture, .depthRange = {.firstMip = level - 1}, .viewport = {.extent = intermediate},
                 .source = {.extent = src}, .pipeline = pipeline}, temp, {}, full, GraphUploadSource::ForwardView));
            texture = TakeGraph(Detail::AddScreenImagePass(graph, uploads, "Gaussian reflection Y",
                {.depth = temp, .depthRange = {}, .viewport = {.extent = dst}, .source = {.extent = intermediate},
                 .control = 1, .pipeline = pipeline}, texture, {.firstMip = level}, full, GraphUploadSource::ForwardView));
        }
        output.reflectionMips = texture.AsReadOnly();
        output.reflectionLevels = levels;
    }

    // 先匹配同一 View 的输入和阴影前驱, 再查两次生产涉及的角色自旧票据以来是否换过程序.
    static bool CanUseTaaHistory(const Detail::ForwardFrameData &frame, const TaaHistory &next,
                                 const Detail::ForwardShaderGeneration &shaders) noexcept
    {
        if (!frame.taaHistory)
        {
            return false;
        }
        const auto &old = *frame.taaHistory;
        const auto &a = old.profile;
        const auto &b = next.profile;
        // Scene 内容代已包含环境源和创作设置. 活动 IBL 会随受光 Draw 进出可见集, 逐像素处理该变化.
        if (frame.shadowHistory.compatiblePredecessor != old.submission || a.inputs != b.inputs || a.path != b.path ||
            a.ao != b.ao || a.contact != b.contact ||
            a.reflection != b.reflection || a.fog != b.fog ||
            ((a.usesDispersion || b.usesDispersion) && a.dispersion != b.dispersion))
        {
            return false;
        }
        if (old.shaderGeneration != shaders.generation)
        {
            const auto producers = old.producers | next.producers;
            for (std::size_t index = 0; index < shaders.changedAt.size(); ++index)
            {
                if (producers[index] && shaders.changedAt[index] > old.shaderGeneration)
                {
                    return false;
                }
            }
        }
        return true;
    }

    // 用组合图真正存活的颜色配方选择前驱, 在同一解析 Pass 冻结新稳定色和逐像素有效性.
    static void AddTaa(RenderGraph &graph, std::vector<GraphUpload> &uploads, ForwardOutput &output,
        const Detail::ForwardFrameData &frame, const Detail::ForwardShaderGeneration &shaders,
        bool useAo, bool useContact, bool trace)
    {
        const auto &composite = *output.composite;
        const bool reactive = composite.reactive.IsValid();
        auto &next = output.taaCapture.emplace();
        next.profile = {.inputs = frame.taaInputs, .path = frame.source.opaquePath,
            .ao = useAo ? frame.aoReceipt.settings : std::nullopt,
            .contact = useContact ? std::optional{frame.contactReceipt.work->selection} : std::nullopt,
            .reflection = trace ? output.reflections.quality : ReflectionQuality::Off,
            .fog = output.heightFogProduction,
            .dispersion = frame.taaDispersion,
            .usesDispersion = frame.layerDraws && frame.layerDraws->dispersionQuality.has_value()};
        next.camera = frame.source.camera;
        next.shaderGeneration = shaders.generation;
        next.receipt.sample = *frame.taaSample;
        static_cast<void>(CollectProduction(frame, shaders.programs, useAo, useContact, trace, &next.producers, true));
        if (output.heightFogPass.IsValid())
        {
            next.producers.set(std::size_t(Shader::ProductShader::HeightFog));
        }
        // 核对本轮若累积所需的程序. 首帧与累积变体属于同一解析合同, 下一相容帧可直接用历史.
        const auto resolve = Detail::TaaProgram(true, reactive);
        next.producers.set(std::size_t(resolve));
        auto controls = PostProcess::PrepareTaaControls(frame.source.camera, frame.source.layout.rect);
        const auto *history = CanUseTaaHistory(frame, next, shaders) &&
            PostProcess::AddTaaReprojection(controls, frame.source.camera, frame.taaHistory->camera)
            ? &*frame.taaHistory : nullptr;
        const auto role = Detail::TaaProgram(history != nullptr, reactive);
        if (!history)
        {
            next.producers.reset(std::size_t(resolve));
            next.producers.set(std::size_t(role));
        }
        else
        {
            next.receipt.predecessor = history->submission;
        }
        const auto pipeline = shaders.programs.FindPipeline({role, 0});
        assert(pipeline);
        const auto result = TakeGraph(PostProcess::DeclareTaa(graph, uploads, frame.source.layout.outputExtent,
            output.preTemporalHdr, composite.depth, composite.reactive, history, controls, *pipeline));
        output.taaHdr = result.color;
        output.taaValidity = result.validity;
        output.taaPass = result.pass;
    }

    /// @brief 声明本 View 的表面与颜色链. 反射在透明前取色, TAA 在镜头处理前交付稳定历史.
    static ForwardOutput DeclareView(RenderGraph &graph, SceneGraphResources &versions,
                                     std::vector<GraphUpload> &uploads, const Detail::ForwardFrameData &frame,
        TextureId lut, const Detail::FroxelGraphInputs *froxels, const Detail::ForwardShaderGeneration &shaders,
        const PreparedSurfacePreview *preview, bool useAo, bool useContact, bool skipReflection, bool trace,
        DepthOfFieldState depthOfField, BloomReceipt bloom)
    {
        const auto extent = frame.source.layout.outputExtent;
        const auto firstPass = graph.Passes().size();
        ForwardOutput output;
        output.source = frame.source;
        output.bloom = bloom;
        const auto &programs = shaders.programs;
        output.reflections = frame.reflectionReceipt;
        if (skipReflection)
        {
            output.reflections = {ReflectionState::Capacity};
        }
        const bool capture = output.reflections.state == ReflectionState::Primed;
        if (capture)
        {
            auto &next = output.reflectionCapture.emplace();
            next.profile = CurrentReflectionProfile(frame, useAo, useContact);
            next.camera = frame.source.camera;
            next.shaderGeneration = shaders.generation;
            if (trace)
            {
                output.reflections.state = ReflectionState::Traced;
                output.reflections.predecessor = frame.reflectionHistory->submission;
            }
            static_cast<void>(CollectProduction(frame, programs, useAo, useContact, trace, &next.producers));
        }
        const auto &strategy = OpaqueStrategies[std::size_t(frame.needs.surfaceOnly ? OpaquePath::Deferred :
                                                           frame.source.opaquePath)];
        const bool previewSurface = preview && preview->NeedsSurface();
        strategy.prepareSurface(graph, versions, frame, output, programs, previewSurface, useAo || useContact || trace, trace);
        // 接触只读 mip 0. AO 和预览可延长同一条 R32F 前缀, viewMip 区分普通颜色与预览专用的上传.
        const auto viewMip = NeedsWithScreenEffects(frame, useAo, useContact, trace).screen.highestMip;
        const auto highestMip = preview ? std::max(viewMip, preview->HierarchyMip()) : viewMip;
        // 此处记录的是声明范围. 共享层级只登记一次, 编译后由真正进入执行器的 Pass 决定采样数.
        const auto declareHierarchy = [&]
        {
            if (highestMip)
            {
                assert(output.surface);
                const auto first = graph.Passes().size();
                output.depthHierarchy = TakeGraph(Detail::AddDepthHierarchy(graph, uploads, *output.surface,
                    frame.source.layout.rect, *highestMip, viewMip, programs));
                output.timedPasses[ForwardOutput::DepthHierarchy] = {first, graph.Passes().size()};
            }
        };
        if (output.surface)
        {
            declareHierarchy();
        }
        if (useAo)
        {
            assert(output.surface && output.depthHierarchy);
            const auto first = graph.Passes().size();
            output.ambientOcclusion = TakeGraph(Detail::AddAmbientOcclusion(graph, uploads, *output.surface,
                *output.depthHierarchy, *frame.aoPlan, programs));
            output.timedPasses[ForwardOutput::Sao] = {first, graph.Passes().size()};
        }
        if (useContact)
        {
            assert(output.depthHierarchy && frame.contactPlan);
            const auto first = graph.Passes().size();
            output.contactShadows = TakeGraph(Detail::AddContactShadows(graph, uploads, *output.depthHierarchy,
                                                                       *frame.contactPlan, programs));
            output.timedPasses[ForwardOutput::Contact] = {first, graph.Passes().size()};
        }
        if (trace)
        {
            const auto first = graph.Passes().size();
            AddReflectionMips(graph, uploads, output, frame, programs);
            output.timedPasses[ForwardOutput::Reflection] = {first, graph.Passes().size()};
        }
        if (frame.needs.surfaceOnly)
        {
            // 表面消费者以同一最终深度及表面写入范围交付, 无需声明颜色或显示阶段.
            output.firstPass = graph.Passes()[firstPass].id;
            output.lastPass = graph.Passes().back().id;
            return output;
        }
        auto workingColor = TakeGraph(graph.CreateTexture({.width = extent.width, .height = extent.height,
            .format = WorkingFormat, .debugName = "Opaque linear working color", .isRenderTarget = true}));
        if (frame.shadow)
        {
            output.shadowDepth = DeclareShadowDepth(graph, versions, *frame.shadow);
            output.shadowBytes = frame.shadow->depth.LogicalBytes();
        }
        strategy.shadeOpaque(graph, versions, frame, output, workingColor, froxels, programs);
        output.skySource = AddSky(graph, versions, frame, workingColor);
        output.lastOpaquePass = graph.Passes().back().id;
        if (capture)
        {
            // 后续折射或混合会覆盖当前工作色, 此时先复制整个画布. 直接导出 HDR 时复制范围为空.
            // 历史深度始终导出透明前 D32. 折射给自己复制的深度由透明后段承担.
            const auto first = graph.Passes().size();
            output.reflectionColor = frame.refraction.batches.empty() && frame.blend.batches.empty() ? workingColor.AsReadOnly() :
                CopyOpaqueAttachment(graph, workingColor, extent, {}, WorkingFormat, "Capture pre-transparency reflection").AsReadOnly();
            output.timedPasses[ForwardOutput::HistoryCopy] = {first, graph.Passes().size()};
        }
        if (previewSurface && !output.surface)
        {
            // 普通 HDR 与主 D32 已有独立生产者. 诊断重画仅读取末版深度, 再交给预览读者.
            output.surface = AddForwardCompactSurface(graph, versions, frame, programs, output.opaqueDepth, true);
            declareHierarchy();
        }
        output.composite = AddRefractionAndSortedTransparency(graph, versions, frame, workingColor, output);
        // 先完成同一次采样栅格上的雾. 时域解析之后才将实际 HDR 出口交给显示变换.
        const auto first = uploads.size();
        output.preTemporalHdr = output.composite->hdrColor;
        output.heightFogState = frame.heightFogState;
        if (frame.heightFogControls)
        {
            const auto pipeline = programs.FindPipeline(HeightFogPipeline);
            assert(pipeline && frame.heightFogProduction);
            output.preTemporalHdr = TakeGraph(PostProcess::DeclareHeightFog(graph, uploads,
                output.composite->hdrColor, output.composite->depth, extent, *frame.heightFogControls, *pipeline));
            output.heightFogPass = graph.Passes().back().id;
            output.heightFogProduction = frame.heightFogProduction;
        }
        output.displayHdr = output.preTemporalHdr;
        // 三个分项各从本阶段的首个声明起算, 包含本阶段独占的常量上传. 旁路保留空区间和上游 HDR.
        // 图前共用的页上传已在 DeclareUploads 声明. 末尾的调色和缩放由显示阶段单独声明.
        if (frame.taaSample)
        {
            const auto firstTaaPass = graph.Passes().size();
            AddTaa(graph, uploads, output, frame, shaders, useAo, useContact, trace);
            output.displayHdr = output.taaHdr;
            output.timedPasses[ForwardOutput::Taa] = {firstTaaPass, graph.Passes().size()};
        }
        // 景深只替换显示输入. 代表性 D32 和覆盖仍取同笔透明合成, 两份已选历史保留原来的图版本.
        output.depthOfFieldState = depthOfField;
        if (depthOfField == DepthOfFieldState::Physical)
        {
            const auto firstDofPass = graph.Passes().size();
            PostProcess::DepthOfFieldPipelines pipelines{};
            for (std::size_t index = 0; index < pipelines.size(); ++index)
            {
                pipelines[index] = programs.FindPipeline({PostProcess::DepthOfFieldPhases[index].role, 0}).Get();
                assert(pipelines[index]);
            }
            const auto dof = TakeGraph(PostProcess::DeclareDepthOfField(graph, uploads, output.displayHdr,
                output.composite->depth, output.composite->hdrColor, frame.source.layout,
                *frame.depthOfFieldControls, pipelines));
            output.displayHdr = dof.color;
            output.depthOfFieldPass = dof.pass;
            output.timedPasses[ForwardOutput::DepthOfField] = {firstDofPass, graph.Passes().size()};
        }
        if (bloom.Applied())
        {
            const auto firstBloomPass = graph.Passes().size();
            // 上游镜头和历史仍保有自己的版本. 只有显示端沿用本次 Bloom 合成.
            PostProcess::BloomPipelines pipelines{};
            for (std::size_t index = 0; index < pipelines.size(); ++index)
            {
                const auto role = PostProcess::BloomPrograms[index];
                if (frame.bloomPlan->Uses(role))
                {
                    pipelines[index] = programs.FindPipeline({role, 0}).Get();
                }
            }
            const auto result = TakeGraph(PostProcess::DeclareBloom(graph, uploads, output.displayHdr,
                                                                   *frame.bloomPlan, pipelines));
            output.displayHdr = result.color;
            output.bloomPass = result.pass;
            output.timedPasses[ForwardOutput::Bloom] = {firstBloomPass, graph.Passes().size()};
        }
        output.display = TakeGraph(frame.display.Declare(graph, uploads, output.displayHdr, lut));
        output.displayLayout = frame.display.Layouts().display;
        output.displaySettings = frame.displaySettings;
        if (const auto *table = frame.display.Lut())
        {
            // 用实际绑定表的内容身份填写回执, Runtime 随后与 View 的冻结请求核对.
            output.displaySettings.colorGrading = table->settings;
        }
        for (auto &entry : std::span(uploads).subspan(first))
        {
            if (entry.source == GraphUploadSource::Other)
            {
                entry.source = GraphUploadSource::ForwardView;
            }
        }
        output.firstPass = graph.Passes()[firstPass].id;
        output.lastPass = graph.Passes().back().id;
        return output;
    }

    GraphResult<ForwardGraph> ForwardFrame::Declare(RenderGraph &graph, std::vector<GraphUpload> &uploads,
        const std::array<bool, ForwardViewCount> &selected, const PreparedSurfacePreview *preview,
        const std::array<bool, ForwardViewCount> &skipAo, const std::array<bool, ForwardViewCount> &skipContact,
        const std::array<bool, ForwardViewCount> &skipReflection, const BloomFallbacks &bloomFallback,
        bool includeModel, bool includeEditorOverlay, PickGraphWork *pick)
    try
    {
        assert(m_Data && !m_Data->uploads.sealed);
        m_Data->uploads.sealed = true;
        ForwardGraph output;
        std::array<TextureId, ForwardViewCount> luts{};
        std::array<bool, ForwardViewCount> sharedLuts{};
        for (std::size_t index = 0; index < selected.size(); ++index)
        {
            const auto &display = m_Data->views[index].display;
            if (!selected[index] || !display.Lut())
            {
                continue;
            }
            const auto owner = FirstLutReader(*m_Data, selected, index);
            if (owner != index)
            {
                luts[index] = luts[owner];
                sharedLuts[owner] = true;
                continue;
            }
            // 每份表只导入一次, 纹理写先于场景缓冲. 首个声明者被裁剪时, 任一存活读者仍可保留该写入.
            const auto first = uploads.size();
            luts[index] = TakeGraph(display.DeclareLut(graph, uploads));
            if (uploads.size() != first)
            {
                uploads.back().source = GraphUploadSource::ForwardStatic;
                output.m_LutWrites[index] = uploads.back().pass;
            }
        }
        // 写入确认按首个声明者找载荷. 失败归属仅记录本图中只有一路消费的写入.
        for (std::size_t index = 0; index < luts.size(); ++index)
        {
            if (output.m_LutWrites[index].IsValid() && !sharedLuts[index])
            {
                output.m_ViewUploadPasses[index].push_back(output.m_LutWrites[index]);
            }
        }
        // 生产版本只建立一次. 逐路声明读取时沿用同一映射, 因而存活的任一路都能保住共享上传.
        const auto *model = includeModel ? m_Data->modelAssets.get() : nullptr;
        auto versions = DeclareUploads(graph, *m_Data, selected, model, uploads, output.m_StorageWrites,
                                       output.m_TableWrites, output.m_ViewUploadPasses);
        // 额外出口只交付后继绘制所需的新存储, 活动 View 仍消费原有工作集.
        if (model)
        {
            DeclareModelOutputs(graph, versions, *model);
            output.modelRequest = model->request;
        }
        for (std::size_t index = 0; index < selected.size(); ++index)
        {
            if (selected[index])
            {
                const auto &view = m_Data->views[index];
                const auto froxels = view.froxelUpload
                    ? std::optional{TakeGraph(view.froxelUpload->Resolve(m_Data->uploads, versions.buffers))} : std::nullopt;
                const bool ao = view.aoPlan && !skipAo[index];
                const bool contact = view.contactPlan && !skipContact[index];
                const bool capture = !skipReflection[index] && RequestsReflectionCapture(index);
                const bool trace = capture && TracesReflections(index, ao, contact);
                const auto lens = LensEffectsForGraph(view, ao, contact, capture, trace, bloomFallback[index]);
                output.views[index] = DeclareView(graph, versions, uploads, view, luts[index], froxels ? &*froxels : nullptr,
                    *m_Data->shaders, index == 0 ? preview : nullptr, ao, contact, skipReflection[index], trace,
                    lens.depthOfField, lens.bloom);
                output.views[index]->bloomExceedsBudgetWithBackground = lens.bloomExceedsBudgetWithBackground;
                auto &produced = *output.views[index];
                if (index != 0)
                {
                    continue;
                }
                // 只为主路叠加编辑与拾取成本. 每次检查都沿用已声明的普通效果, 便于单独比较预览开销.
                ForwardRenderer::AttachmentEffects effects{
                    .heightFog = produced.heightFogPass.IsValid(), .ambientOcclusion = ao,
                    .contactShadows = contact, .reflectionCapture = capture, .reflectionTrace = trace,
                    .depthOfField = produced.depthOfFieldPass.IsValid(), .bloom = produced.bloomPass.IsValid()};
                const auto checkAttachments = [&]()
                {
                    return ForwardRenderer::CheckPreparedAttachmentBytes(view, view.display.Layouts(), view.needs,
                        view.displaySettings, effects, preview);
                };
                if (includeEditorOverlay && produced.composite)
                {
                    const auto &programs = m_Data->shaders->programs;
                    // 覆盖校验先于轮廓 Pass 声明. 校验不通过只省去轮廓, 其余叠加和离屏路仍可继续声明.
                    if (!view.selectionDraws.empty())
                    {
                        produced.selectionCoverageFailure = SelectionCoverageFailure(view, programs, ao, contact, trace);
                    }
                    effects.editorOverlay = true;
                    effects.selectionCoverage = !view.selectionDraws.empty() && !produced.selectionCoverageFailure;
                    if (const auto failure = checkAttachments())
                    {
                        if (preview)
                        {
                            output.previewAttachmentFailure = failure->description;
                            return output;
                        }
                        produced.editorOverlayFailure = GraphError{GraphErrorCode::TransientBudgetExceeded,
                                                                  failure->description};
                    }
                    else if (effects.selectionCoverage)
                    {
                        try
                        {
                            produced.selectionCoverage = AddSelectionMask(graph, versions, view,
                                programs, produced.composite->depth);
                        }
                        catch (const GraphError &failure)
                        {
                            produced.editorOverlayFailure = failure;
                        }
                    }
                }
                // 叠加覆盖声明失败后, 本次主路不再追加拾取. 两者的错误均需保留类别供录制前准入判断.
                if (pick && !produced.editorOverlayFailure)
                {
                    effects.editorOverlay = includeEditorOverlay;
                    effects.selectionCoverage = produced.selectionCoverage.IsValid();
                    effects.viewportPick = true;
                    effects.placement = pick->request.placement;
                    if (const auto failure = checkAttachments())
                    {
                        if (preview)
                        {
                            output.previewAttachmentFailure = failure->description;
                            return output;
                        }
                        output.pickFailure = GraphError{GraphErrorCode::TransientBudgetExceeded, failure->description};
                    }
                    else
                    {
                        try
                        {
                            AddPickReadback(graph, versions, uploads, view, *m_Data->shaders, produced,
                                *pick, ao, contact, trace);
                        }
                        catch (const GraphError &failure)
                        {
                            output.pickFailure = failure;
                        }
                        catch (const std::bad_alloc &)
                        {
                            output.pickFailure = GraphError{GraphErrorCode::OutOfStorage,
                                Core::BoundedText("Viewport pick preparation exceeded CPU storage")};
                        }
                    }
                }
                // 主路声明失败后图可能已禁止追加 Pass. 交回原消费者的首错, 离屏路随重建的候选重新声明.
                if (produced.editorOverlayFailure || output.pickFailure)
                {
                    // 此时的离屏出口尚未填充. 调用方须先处理主路拒因, 不能据空出口判定离屏路被拒.
                    return output;
                }
                if (preview)
                {
                    if (!effects.editorOverlay && !effects.viewportPick)
                    {
                        if (const auto failure = checkAttachments())
                        {
                            output.previewAttachmentFailure = failure->description;
                            return output;
                        }
                    }
                    // 无折射批次时, 独立背景的读者可能被裁剪. 将组合超限的原因留给编译期的存活检查.
                    if (produced.refractionBackground && view.refraction.batches.empty())
                    {
                        effects.explicitRefractionBackground = true;
                        if (const auto failure = checkAttachments())
                        {
                            output.previewBackgroundFailure = failure->description;
                        }
                    }
                }
            }
        }
        return output;
    }
    catch (const GraphError &failure)
    {
        return failure;
    }

    void ForwardFrame::AbandonGraphDeclaration() noexcept
    {
        if (m_Data)
        {
            // 合并页的连续字节专供旧图回调借用. 保留原始逐项载荷, 下次 Declare 会重建合并页和图内版本.
            m_Data->uploads.merged.clear();
            m_Data->uploads.sealed = false;
        }
    }

    bool ForwardOutput::BloomExceedsAttachmentBudget(std::span<const PlannedGraphPass> livePasses) const noexcept
    {
        if (!bloomExceedsBudgetWithBackground)
        {
            return false;
        }
        assert(refractionBackground);
        const auto isLive = [livePasses](PassId pass)
        {
            return std::ranges::find(livePasses, pass, &PlannedGraphPass::id) != livePasses.end();
        };
        // 所有高 mip 都读取基础级. 任一背景读取或导出存活时, 基础级复制必然也存活.
        return isLive(bloomPass) && isLive(refractionBackground->basePass);
    }

    ViewId ForwardGraph::PassOwner(PassId pass) const noexcept
    {
        if (pass.IsValid())
        {
            for (std::size_t index = 0; index < views.size(); ++index)
            {
                const auto &output = views[index];
                const auto &writes = m_ViewUploadPasses[index];
                if (output && (output->OwnsPass(pass) || std::ranges::find(writes, pass) != writes.end()))
                {
                    return output->source.view;
                }
            }
        }
        return {};
    }

    void ForwardFrame::Confirm(const ForwardGraph &output, const CompiledGraphPlan &plan) noexcept
    {
        assert(m_Data);
        // 表的首个声明者持有待写字节. 同表的任一读者均可使写入存活, 裁剪掉的写入留给下次构图.
        for (std::size_t index = 0; index < output.m_LutWrites.size(); ++index)
        {
            if (IsLivePass(plan, output.m_LutWrites[index]))
            {
                m_Data->views[index].display.Confirm();
            }
        }
        for (const auto &[page, write] : output.m_TableWrites)
        {
            if (IsLivePass(plan, write))
            {
                page->initialized = true;
            }
        }
        // 一代几何须同时确认顶点和索引, 一个 cube 须确认所有面和 mip.
        // 材质行与其引用的纹理分别拥有写入记录, 各自依据本图的存活 Pass 取得确认.
        for (const auto &[storage, writes] : output.m_StorageWrites)
        {
            if (std::ranges::all_of(writes, [&](PassId pass) { return IsLivePass(plan, pass); }))
            {
                storage->accepted = true;
            }
        }
        for (auto &view : m_Data->views)
        {
            if (view.deferredViewWriteRecorded)
            {
                const auto write = output.m_StorageWrites.find(view.deferredView.get());
                if (write != output.m_StorageWrites.end() && IsLivePass(plan, write->second.front()))
                {
                    // 屏幕常量只有这一笔生产写入. 以完整图的回执更新安全槽可复用的字节身份.
                    const auto values = std::as_bytes(std::span(&*view.deferredViewValues, 1));
                    auto &contents = view.deferredView->contents;
                    contents.resize(values.size());
                    std::ranges::copy(values, contents.begin());
                    view.deferredViewWriteRecorded = false;
                }
            }
        }
    }

    bool ForwardFrame::ModelAssetsReady(std::uint64_t request) const noexcept
    {
        return request && m_Data && m_Data->modelAssets && m_Data->modelAssets->request == request &&
            m_Data->modelAssets->Ready();
    }
}
