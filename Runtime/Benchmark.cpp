#include "Benchmark.hpp"

/// @file
/// @brief 使用当前帧接受回执推进固定输入采样, 并在原查询身份上结算 GPU 区间.
/// 文档与首笔预热分别固定请求和实际工作. 采样行只在合格交换时追加, 计时可在后续轮次补齐.
/// 停止采样后才查询本进程的显存记账, 不在帧循环中重新枚举设备.

#include <algorithm>
#include <cassert>
#include <fstream>
#include <limits>
#include <ranges>
#include <span>
#include <tuple>

#include <Shader/ProductVariants.hpp>

#include "Frame.hpp"
#include "FrameStatistics.hpp"
#include "Resources.hpp"

namespace Physara::Runtime
{
    Benchmark::Benchmark(BenchmarkOptions options, const Platform::HostDesc &window) noexcept
        : m_Options(std::move(options)), m_RequestedLogical{window.clientWidthLogical, window.clientHeightLogical},
          m_RequestedVisible(window.visible)
    {
    }

    // 重试次数由主循环累计. 此处只保存最后一次关闭的结果, 不改写运行期首错.
    void Benchmark::ObserveShutdown(bool stopped, const std::optional<Platform::HostError> &error) noexcept
    {
        m_HostStopped = stopped;
        if (error)
        {
            m_ShutdownError = Platform::DescribeHostError(*error);
        }
    }

    void Benchmark::IdentifyBuild(const ResourceLocations &resources)
    {
        // 从实际进程路径读取程序字节, 避免报告候选名或当前目录下的碰巧同名文件.
        std::ifstream file(resources.executable, std::ios::binary | std::ios::ate);
        const auto length = static_cast<std::streamoff>(file.tellg());
        if (length > 0 && length <= static_cast<std::streamoff>(std::numeric_limits<std::uint32_t>::max()))
        {
            std::vector<std::byte> bytes(static_cast<std::size_t>(length));
            if (file.seekg(0) && file.read(reinterpret_cast<char *>(bytes.data()), length))
            {
                const auto digest = Core::ComputeSha256(bytes);
                if (const auto *hash = std::get_if<Core::Sha256Digest>(&digest))
                {
                    m_ExecutableHash = *hash;
                    return;
                }
            }
        }
        Fail(Core::BoundedText("Cannot fingerprint the running Physara executable"));
    }

    /// @brief 资源记录使用平台无关路径分隔和 UTF-8 字节.
    static std::string Utf8Path(const std::filesystem::path &path)
    {
        const auto bytes = path.generic_u8string();
        return {reinterpret_cast<const char *>(bytes.data()), bytes.size()};
    }

    void Benchmark::IdentifyProject(std::string_view source, const Core::ProjectRoot *project)
    {
        m_ProjectSource = source;
        if (project)
        {
            m_ProjectRoot = Utf8Path(project->Path());
        }
    }

    void Benchmark::ObserveDocument(const Editor::SceneDocumentStatus &document, const Scene::Scene &scene,
                                    const Renderer::View &view, std::string_view uiShader)
    {
        if (document.phase != Editor::SceneFilePhase::Idle)
        {
            return;
        }
        if (document.lastFailure)
        {
            Fail(*document.lastFailure);
            return;
        }
        if (!document.path || !document.openedSourceHash)
        {
            Fail(Core::BoundedText("The benchmark scene open did not publish its source identity"));
            return;
        }
        // 调用方刚推进过文档状态机. 路径和文件摘要来自同一次 Open, 资产则取已安装的 CPU 版本.
        m_Document = document.version;
        m_ScenePath = Utf8Path(*document.path);
        m_SceneHash = document.openedSourceHash;
        m_SceneVersions = scene.Versions();
        m_View = view.Id();
        m_ViewRequests = view.DocumentRequests();
        m_CameraRevision = view.CameraRevision();
        m_CutRevision = view.CameraCutRevision();
        m_ShadowRevision = view.ShadowRequestRevision();
        m_RequestedEnvironment = scene.Environment();
        m_UiShader.assign(uiShader);
        m_Samples.reserve(m_Options.samples);

        for (const auto &model : scene.PinnedModels())
        {
            m_Assets.push_back({"model", Utf8Path(model->source), model->sourceVersion, model->sourceScene});
        }
        scene.VisitEntities([&](Scene::EntityHandle, const Scene::EntityView &entity)
        {
            for (const auto &primitive : entity.record.overrides)
            {
                for (const auto &texture : primitive.textures)
                {
                    if (texture && texture->image)
                    {
                        const auto &image = *texture->image;
                        m_Assets.push_back({"texture", Utf8Path(image.source), image.sourceFingerprint, std::nullopt});
                    }
                }
            }
        });
        if (m_RequestedEnvironment)
        {
            const auto &source = *m_RequestedEnvironment->source;
            m_Assets.push_back({"environment", Utf8Path(source.source), source.sourceFingerprint, std::nullopt});
        }
        // 多个实例可能共享同一输入. 使用内容和模型场景一起去重, 使清单不依赖实体遍历顺序.
        const auto key = [](const SourceAsset &asset)
        {
            return std::tie(asset.kind, asset.path, asset.modelScene, asset.hash);
        };
        std::ranges::sort(m_Assets, {}, key);
        const auto duplicates = std::ranges::unique(m_Assets, {}, key);
        m_Assets.erase(duplicates.begin(), duplicates.end());
        m_LastProgress = Clock::now();
    }

    void Benchmark::BeginRound(const Platform::HostFrameInput &input, const Platform::WindowSettings *settings,
                               const Scene::Scene &scene, const Renderer::View &view) noexcept
    {
        m_Round = input.sequence;
        // 记录轮次开始时的阶段. 即使本轮完成最后一次预热, 轮末的等待也仍归预热.
        m_RoundPhase = m_Phase;
        m_RoundResult = RoundResult::NoNewScene;
        if (Clock::now() - m_LastProgress >= std::chrono::seconds(60))
        {
            Core::BoundedText reason("No eligible benchmark progress for 60 seconds");
            if (m_LastRejection)
            {
                reason.Append(": ");
                reason.Append(m_LastRejection->View());
            }
            Fail(reason);
            return;
        }
        const int requested = m_Options.vsync ? 1 : 0;
        // 最小化时不以临时空尺寸替换最后观察值. 恢复后的首次可绘轮次再次核对冻结窗口.
        if (input.window.Renderable())
        {
            m_ObservedWindow = BenchmarkWindow{input.window.clientSizeLogical, input.window.framebufferSizePixels,
                input.window.contentScale, settings ? settings->effectiveSwapInterval : std::nullopt, settings && settings->fifo};
        }
        // 按实际宿主核对同步请求. FIFO 只能满足开启同步的条件, 报告中不把它换算成交换区间.
        const bool confirmed = settings && settings->requestedSwapInterval == requested &&
            (settings->fifo ? m_Options.vsync : settings->effectiveSwapInterval == requested);
        // 等待新交换链时没有可采样的窗口, 也没有已确认的同步模式. 明确拒绝仍按失败报告.
        const bool rebuilding = m_Host && m_Host->backend == Platform::GraphicsBackend::Vulkan && settings &&
            requested == 1 && settings->requestedSwapInterval == requested && !settings->fifo &&
            !settings->swapIntervalFailure;
        if (rebuilding)
        {
            m_ObservedWindow.reset();
        }
        else if (!confirmed)
        {
            Core::BoundedText reason("The host did not confirm the benchmark swap interval");
            if (settings && settings->swapIntervalFailure)
            {
                reason.Append(": ");
                reason.Append(settings->swapIntervalFailure->View());
            }
            Fail(reason);
            return;
        }
        if (input.window.Renderable() && !rebuilding && m_Window && m_ObservedWindow != m_Window)
        {
            Fail(Core::BoundedText("Benchmark window extent, DPI or swap interval changed"));
            return;
        }
        if (m_Document && (scene.Id() != m_Document->scene || scene.Versions() != m_SceneVersions ||
            view.Id() != m_View || view.DocumentRevision() != m_Document->view ||
            view.CameraRevision() != m_CameraRevision || view.CameraCutRevision() != m_CutRevision ||
            view.ShadowRequestRevision() != m_ShadowRevision || view.Preview() != Renderer::PreviewMode::PhysicalLighting))
        {
            Fail(Core::BoundedText("Benchmark scene or View request changed after open"));
        }
    }

    /// @brief 取已接受回执中影响画质和工作量的实际设置, 过滤每帧变化的时域序号.
    static BenchmarkQuality ReadQuality(const Renderer::RenderedScene &frame)
    {
        return {frame.opaquePath, frame.display, frame.taa && frame.taa->predecessor != 0,
                frame.ambientOcclusion.settings, frame.ambientOcclusion.reason, frame.ambientOcclusion.workExtent,
                frame.contactShadows.work ? std::optional(frame.contactShadows.work->selection) : std::nullopt,
                frame.contactShadows.reason, frame.reflections.state, frame.reflections.quality,
                frame.reflections.capacity, frame.heightFog, frame.depthOfField, frame.bloom.state,
                frame.bloom.quality, frame.bloom.levels,
                frame.layerColors.plan ? frame.layerColors.plan->dispersionQuality : std::nullopt, frame.environment};
    }

    /// @brief 只允许已知仍会推进的准备状态. 其余明确拒绝的候选结束固定质量采样.
    static bool IsPending(Renderer::ViewSettingReason reason) noexcept
    {
        using enum Renderer::ViewSettingReason;
        switch (reason)
        {
        case None:
        case LayoutPending:
        case SlotPending:
        case SubmissionPending:
        case UploadPending:
        case ShaderPending:
        case SceneResidencyPending:
        case EnvironmentPending:
        case ViewportSamplingPending:
            return true;
        default:
            return false;
        }
    }

    /// @brief 解释请求与实际画质的第一个差异. 第二项标识合法的冷准备或时域初始化.
    /// @return 原因可能借自路径准备报告或当前颜色的效果回执, 调用方须在这些记录更新前复制.
    static std::pair<std::string_view, bool> CheckQuality(const Renderer::ViewDocumentRequests &request,
        const BenchmarkQuality &quality, const std::optional<Renderer::RenderedShadows> &shadows,
        const Renderer::OpaquePathSettings &path,
        const std::optional<Scene::HeightFogMedium> &fog, const Renderer::EffectShaderFailures &failures)
    {
        using namespace Renderer;
        // 只在这笔已接受颜色的对应效果失配时使用首因. 不借用其它 View 或全局最近一次编译错误.
        const auto detail = [](const EffectShaderFailures::Detail &failure, std::string_view fallback)
        {
            return failure ? failure->View() : fallback;
        };
        if (request.opaquePath != quality.path)
        {
            return {path.detail ? path.detail->View() : "Accepted opaque path differs from the benchmark request",
                    IsPending(path.reason)};
        }
        if (quality.display != ResolveDisplaySettings(PreviewMode::PhysicalLighting, request.antiAliasing,
                                                       request.colorGrading))
        {
            return {"Accepted display profile, AA or grading differs from the benchmark request", false};
        }
        if (request.antiAliasing == AntiAliasing::Taa && !quality.taaResolved)
        {
            return {"TAA has not yet resolved using an accepted predecessor", true};
        }
        if (request.ambientOcclusion.Requested() && quality.ao != request.ambientOcclusion)
        {
            return {detail(failures.ambientOcclusion, "Requested ambient occlusion did not reach the accepted frame"),
                quality.aoReason == AmbientOcclusionReason::ShaderPending ||
                quality.aoReason == AmbientOcclusionReason::UploadPending};
        }
        // 部分灯组被裁剪时仍核对其余受光实际查询的影图. 只有完全未查询时才跳过边长和过滤检查.
        // 两项失配都直接拒绝本次采样. 后续 ShadowQuality 只比较帧间稳定性, 无法发现首帧已经降档.
        if (shadows && shadows->edge != request.shadows.edge)
        {
            return {"Accepted shadow map edge differs from the requested shadow resolution", false};
        }
        if (shadows && shadows->filter != request.shadows.filter)
        {
            return {"Accepted shadow filter differs from the benchmark request", false};
        }
        if (request.contactShadows != ContactShadowQuality::Off &&
            (!quality.contact || quality.contact->quality != request.contactShadows))
        {
            return {detail(failures.contactShadows, "Requested contact shadows did not reach the accepted frame"),
                quality.contactReason == ContactShadowReason::ShaderPending ||
                quality.contactReason == ContactShadowReason::UploadPending};
        }
        if (request.screenSpaceReflections != ReflectionQuality::Off &&
            (quality.reflections != ReflectionState::Traced || quality.reflectionQuality != request.screenSpaceReflections))
        {
            return {detail(failures.reflections, "Requested reflections have not reached steady tracing"),
                quality.reflections == ReflectionState::Primed || quality.reflections == ReflectionState::ShaderPending};
        }
        if (request.heightFog == HeightFogQuality::Analytic && quality.fog != HeightFogState::Analytic &&
            !(fog && fog->densityPerMeter == 0 && quality.fog == HeightFogState::ZeroDensity))
        {
            return {detail(failures.heightFog, "Requested analytic height fog did not reach the accepted frame"),
                quality.fog == HeightFogState::ShaderPending};
        }
        if (request.depthOfField == DepthOfFieldQuality::Physical && quality.depthOfField != DepthOfFieldState::Physical)
        {
            return {detail(failures.depthOfField, "Requested depth of field did not reach the accepted frame"),
                quality.depthOfField == DepthOfFieldState::ShaderPending};
        }
        if (request.bloom.quality != BloomQuality::Off && request.bloom.intensity > 0 &&
            (quality.bloom != BloomState::Applied || quality.bloomQuality != request.bloom.quality))
        {
            return {detail(failures.bloom, "Requested Bloom did not reach the accepted frame"),
                quality.bloom == BloomState::ShaderPending || quality.bloom == BloomState::UploadPending};
        }
        if (quality.dispersion && quality.dispersion != request.dispersionQuality)
        {
            return {"Accepted dispersion differs from the benchmark request", false};
        }
        return {};
    }

    /// @brief 核对当前合格工作集所需的两个独立环境用途. 天空由文档请求, IBL 还需要受光 Draw.
    static bool MatchesEnvironment(const std::optional<Scene::SceneEnvironment> &requested,
        const std::optional<Renderer::RenderedEnvironment> &applied, bool hasLitDraws) noexcept
    {
        if (!requested)
        {
            return !applied;
        }
        auto settings = requested->settings;
        settings.lighting = settings.lighting && hasLitDraws;
        if (!settings.lighting && !settings.sky)
        {
            return !applied;
        }
        return applied && applied->source == requested->source && applied->settings == settings;
    }

    /// @brief 按颜色计划顺序比较源槽和实际角色. 驻留与原生绘制计数不参与这个比较.
    static bool SameMaterialWork(const Renderer::RenderedLayerDraws &a, const Renderer::RenderedLayerDraws &b)
        noexcept
    {
        if (!a || !b)
        {
            return bool(a) == bool(b);
        }
        return std::ranges::equal(a->draws, b->draws, [](const auto &left, const auto &right)
        {
            return left.target == right.target && left.profile == right.profile && left.unlit == right.unlit &&
                left.sortedAlphaBlend == right.sortedAlphaBlend && left.iorSpecularBase == right.iorSpecularBase &&
                left.volumeFallback == right.volumeFallback && left.dispersionQuality == right.dispersionQuality;
        });
    }

    /// @brief 比较两次交换实际使用的影图规模和过滤方式. 各帧复用和重画的成本留在各自样本中.
    /// @note 比较基准取自首笔入选的交换. 后续各帧相同只能证明实得配置稳定.
    static auto ShadowQuality(const std::optional<Renderer::RenderedShadows> &shadows) noexcept
    {
        return shadows ? std::tuple{true, shadows->edge, shadows->groups, shadows->layers,
                                   shadows->filter, shadows->logicalBytes} :
                         std::tuple{false, 0u, 0u, 0u, Renderer::ShadowFilter{}, std::uint64_t{}};
    }

    Benchmark::WorkInputs Benchmark::CaptureInputs(const Renderer::PreparedView &view,
        const Renderer::ForwardFrame &forward, const Scene::Scene &scene, std::uint64_t ticket) const
    {
        WorkInputs inputs{.ticket = ticket};
        if (!m_UiShader.empty())
        {
            inputs.shaders.emplace_back("EditorUi", m_UiShader);
        }
        // 角色目录给出稳定名称, 摘要取自此时槽内的装载结果. 此处不持有 Shader 字符串视图.
        const auto programs = Shader::ProductPrograms();
        for (std::size_t index = 0; index < programs.size(); ++index)
        {
            const auto content = forward.ShaderContent(static_cast<Shader::ProductShader>(index));
            if (!content.empty())
            {
                inputs.shaders.emplace_back(programs[index].name, content);
            }
        }
        // 场景表含裁剪前的灯. 分开记录本 View 选中的行, 包括合法的空集合.
        std::vector<bool> inView(view.scene.lights.size());
        for (const auto index : view.lights)
        {
            inView[index] = true;
        }
        inputs.lights.reserve(inView.size());
        for (std::size_t index = 0; index < inView.size(); ++index)
        {
            const auto &light = view.scene.lights[index];
            const auto entity = scene.Get(light.entity);
            assert(entity);
            inputs.lights.push_back({entity->record.id, light, inView[index]});
        }
        return inputs;
    }

    void Benchmark::ObserveFrame(const Editor::FrameStatistics &statistics, const Renderer::GraphPoolStatistics &pool,
                                 const Renderer::View &view, const Renderer::PreparedView &prepared,
                                 const Renderer::ForwardFrame &forward, const Scene::Scene &scene,
                                 Platform::WindowExtent targetPixels, std::uint64_t ticket, bool overlayPresented,
                                 const std::optional<Renderer::ForwardFailure> &overlayFailure)
    {
        // 安全图可保留先前的正常快照. 先用本次提交配对两处接受记录, 再核对文档和同轮交换.
        if (!statistics.latestScene || statistics.latestScene->source.submission != ticket ||
            !view.LastRenderedScene() || view.LastRenderedScene()->submission != ticket)
        {
            return;
        }
        const auto &frame = *statistics.latestScene;
        const auto &rendered = *view.LastRenderedScene();
        if (!m_Document || frame.source.scene != m_Document->scene || frame.source.view != m_View ||
            frame.source.contentRevision != m_SceneVersions.renderContent || frame.source.viewRevision != m_Document->view)
        {
            return; // 读取未完成或属于其他文档的颜色不能推进本次采样.
        }
        // 场景可以已提交而未交换, 最近一次交换也可能来自安全 UI. 只让同轮同票据的提交和交换一起入样.
        if (statistics.host.sequence != m_Round || !frame.presented || !frame.presentWaitSeconds ||
            !statistics.latestPresent || statistics.latestPresent->ticket != ticket || !statistics.latestPresent->swapped)
        {
            m_RoundResult = RoundResult::NotPresented;
            return;
        }
        // 分箱规模来自当前裁剪结果, 不透明着色所用的程序则以主路实际选定的方案为准.
        BenchmarkFroxels froxels{prepared.froxelStatus, forward.UsesFroxels(0)};
        if (const auto &counts = prepared.froxelStatistics)
        {
            froxels.indexBudget = counts->indexBudget;
            froxels.cells = counts->cellCount;
            froxels.overflowCells = counts->overflowCellCount;
            froxels.indices = counts->indexCount;
            froxels.fullTableLocalLights = counts->fallbackLocalCount;
        }
        AcceptedWork observed{ReadQuality(rendered), frame.source.render, frame.source.displayLayout, rendered.camera,
            froxels, rendered.layerColors.plan, frame.opaque, prepared.primitives.size(), frame.forward.lights,
            prepared.lights.size(), frame.forward.draws, rendered.shadows, frame.source.shaderGeneration,
            forward.ShaderPreparationRevision(), ticket, overlayPresented};
        // 同一帧可能同时有正常体积和退回薄壁的表面. 全局色散仍可生效, 须逐项检查退路.
        bool volumeReduced = false;
        if (observed.materials)
        {
            for (const auto &draw : observed.materials->draws)
            {
                observed.hasLitDraws |= !draw.unlit;
                volumeReduced |= draw.volumeFallback != Renderer::VolumeFallback::None;
            }
        }
        // 同一镜头的实际 Reverse-Z 远面独立记录. 用稳定矩阵和镜头字段比较, 避开 Halton 相位变化.
        observed.camera.jitterPixels = {};
        observed.camera.renderClipFromView = observed.camera.stableClipFromView;
        observed.camera.viewFromRenderClip = observed.camera.viewFromStableClip;

        const auto [qualityIssue, pending] = CheckQuality(m_ViewRequests, observed.quality, observed.shadows,
            view.OpaqueSettings(scene.Id()), scene.HeightFog(), rendered.shaderFailures);
        // 同代可继续补备程序. 只有 UI 实际采样的叠加色才有本帧叠加程序身份.
        const auto overlayShader = overlayPresented ?
            forward.ShaderContent(Shader::ProductShader::EditorOverlay) : std::string_view{};
        bool waitingForQuality = false;
        if (!m_ObservedWindow || m_ObservedWindow->pixels != targetPixels)
        {
            Fail(Core::BoundedText("Accepted benchmark target differs from the observed window pixels"));
        }
        else if (!qualityIssue.empty())
        {
            // 按本次实际交换的首个画质差异固定原因. 后续槽复用或其它 View 的失败不能改写报告.
            m_LastRejection.emplace(qualityIssue);
            // 冷启动允许先交付尚在建史或等待程序的颜色. 冻结后再次回到该状态即为条件变化.
            waitingForQuality = !m_Work && pending;
            if (!waitingForQuality)
            {
                Fail(*m_LastRejection);
            }
        }
        else if (rendered.mode != Renderer::PreviewMode::PhysicalLighting || rendered.localShadow ||
                 rendered.directionalCascades || !view.Settings().effective ||
                 view.Settings().effective->scale != m_ViewRequests.renderScale)
        {
            Fail(Core::BoundedText("Accepted benchmark View is not the requested physical display"));
        }
        else if (rendered.degradation || (observed.materials && !observed.materials->skipped.empty()) ||
                 observed.draws != observed.visiblePrimitives ||
                 observed.opaque.executedExtensionCount != observed.opaque.extensionCount)
        {
            Fail(rendered.degradation.value_or(Core::BoundedText("Accepted color omitted a visible material draw")));
        }
        else if (volumeReduced)
        {
            Fail(Core::BoundedText("Accepted color reduced a requested volume draw to thin-wall refraction"));
        }
        else if (!MatchesEnvironment(m_RequestedEnvironment, observed.quality.environment, observed.hasLitDraws))
        {
            Fail(Core::BoundedText("The accepted frame omitted or changed a required environment source or role"));
        }
        else if (observed.deliveredLights != observed.visibleLights && observed.hasLitDraws)
        {
            Fail(Core::BoundedText("Accepted color did not deliver the complete visible light table"));
        }
        else if (froxels.used && (!froxels.fullTableLocalLights || prepared.froxelStatus != Renderer::FroxelStatus::Ready))
        {
            Fail(Core::BoundedText("Accepted Froxel work has no matching complete fallback light table"));
        }
        else if (!overlayPresented)
        {
            m_LastRejection = overlayFailure ? overlayFailure->description :
                Core::BoundedText("The accepted window did not compose the editor viewport overlay");
            waitingForQuality = !m_Work && overlayFailure &&
                overlayFailure->reason == Renderer::ViewSettingReason::ShaderPending;
            if (!waitingForQuality)
            {
                Fail(*m_LastRejection);
            }
        }
        else if (overlayShader.empty() || (m_Work && overlayShader != m_FixedOverlayShader))
        {
            Fail(Core::BoundedText("The accepted editor viewport overlay has no matching Shader content identity"));
        }
        else if (m_Work)
        {
            const auto &fixed = *m_Work;
            if (fixed.render != observed.render || fixed.display != observed.display || fixed.camera != observed.camera)
            {
                Fail(Core::BoundedText("Accepted benchmark camera or View raster changed"));
            }
            else if (fixed.quality != observed.quality || fixed.shaderGeneration != observed.shaderGeneration ||
                     ShadowQuality(fixed.shadows) != ShadowQuality(observed.shadows))
            {
                Fail(Core::BoundedText("Accepted benchmark effect quality, shadow layout or Shader generation changed"));
            }
            else if (fixed.froxels != observed.froxels || fixed.deliveredLights != observed.deliveredLights ||
                     !std::ranges::equal(m_VisibleLights, prepared.lights, {}, {}, [&](std::uint32_t index)
                     { return prepared.scene.lights[index].entity; }) ||
                     fixed.opaque.surfaceCount != observed.opaque.surfaceCount ||
                     fixed.opaque.extensionCount != observed.opaque.extensionCount ||
                     fixed.opaque.unlitCount != observed.opaque.unlitCount ||
                     !SameMaterialWork(fixed.materials, observed.materials))
            {
                Fail(Core::BoundedText("Accepted benchmark material or lighting work set changed"));
            }
        }
        // 冻结后的合格帧已核对 Scene 版本, 有序可见灯集和程序代. 用上次交换的进度识别同代补备,
        // 避免每帧重抄清单. 必须在覆盖观察值前比较, 等待画质或拒绝的交换始终取本票据的清单.
        if (!m_Work || m_Failure || m_ObservedWork->shaderPreparationRevision != observed.shaderPreparationRevision)
        {
            m_ObservedInputs = CaptureInputs(prepared, forward, scene, ticket);
        }
        m_ObservedWork = observed;
        m_ObservedOverlayFailure = overlayFailure ? std::optional(overlayFailure->description) : std::nullopt;
        if (waitingForQuality)
        {
            m_RoundResult = RoundResult::PendingQuality;
            return;
        }
        if (m_Failure)
        {
            m_RoundResult = RoundResult::RejectedWork;
            return;
        }
        if (!m_Work)
        {
            m_Work = observed;
            m_Window = m_ObservedWindow;
            // 首个合格交换同时是最近观察和冻结基准. 此后独立清单只随观察更新, 基准保留至报告输出.
            m_FrozenInputs = std::move(m_ObservedInputs);
            m_ObservedInputs.reset();
            m_FixedOverlayShader.assign(overlayShader);
            m_VisibleLights.reserve(prepared.lights.size());
            for (const auto index : prepared.lights)
            {
                m_VisibleLights.push_back(prepared.scene.lights[index].entity);
            }
            m_FirstWarmupTicket = ticket;
            // 首次满足全部条件的交换本身就是预热第 1 帧, 同步修正该轮的等待归属.
            m_Phase = m_RoundPhase = Phase::Warmup;
        }
        m_RoundResult = RoundResult::Accepted;
        m_LastRejection.reset();
        m_LastProgress = Clock::now();
        if (m_Phase == Phase::Warmup)
        {
            m_LastWarmupTicket = ticket;
            if (++m_WarmupFrames == m_Options.warmup)
            {
                m_Phase = Phase::Sampling;
            }
            return;
        }
        // 预热分支始终提前返回. 此处保留原查询状态, 仅 Pending 会占用结算等待名额.
        assert(m_Phase == Phase::Sampling && m_Samples.size() < m_Options.samples);
        m_Samples.push_back({m_Round, frame, pool, statistics.diagnostics.snapshotSeconds, rendered.shadows,
            rendered.taa ? std::optional(rendered.taa->sample) : std::nullopt, std::nullopt, false});
        m_PendingGpu += frame.gpu == Editor::GpuIntervalState::Pending;
    }

    void Benchmark::ObserveRejection(const Renderer::View &view, const Editor::FrameStatistics &statistics) noexcept
    {
        if (!m_Document || m_Failure || m_RoundResult != RoundResult::NoNewScene)
        {
            return;
        }
        const auto path = view.OpaqueSettings(m_Document->scene);
        // 路径准备与显示请求分开报告. 优先读取本次路径的拒因, 图诊断还须匹配宿主轮次.
        const auto reason = path.HasPreparationIssue() ? path.reason : view.Settings().reason;
        if (path.detail)
        {
            m_LastRejection = *path.detail;
        }
        else if (statistics.graphRejection && statistics.graphRejection->source.sequence == m_Round)
        {
            m_LastRejection = statistics.graphRejection->reason;
        }
        if (!IsPending(reason))
        {
            using Reason = Renderer::ViewSettingReason;
            const auto fallback = reason == Reason::SceneLightTableRejected ?
                "Benchmark scene light table was rejected" : "The current View rejected the benchmark configuration";
            Fail(m_LastRejection.value_or(Core::BoundedText(fallback)));
            m_RoundResult = RoundResult::RejectedWork;
        }
    }

    void Benchmark::FinishRound(std::optional<FrameStatus> frame, Editor::HostWaitKind waitKind,
                                std::optional<double> waitSeconds) noexcept
    {
        auto &rounds = m_Rounds[static_cast<std::size_t>(m_RoundPhase)];
        // 只有主路没有留下更具体的结果时, 才从窗口帧状态或取得状态补充分类.
        if (m_RoundResult == RoundResult::NoNewScene)
        {
            if (frame == FrameStatus::SafeUi) { m_RoundResult = RoundResult::SafeUi; }
            if (frame == FrameStatus::Cancelled) { m_RoundResult = RoundResult::Cancelled; }
            if (frame == FrameStatus::UploadPending) { m_RoundResult = RoundResult::UploadPending; }
            if (waitKind == Editor::HostWaitKind::SlotBusy) { m_RoundResult = RoundResult::SlotBusy; }
            if (waitKind == Editor::HostWaitKind::Suspended) { m_RoundResult = RoundResult::Suspended; }
        }
        // 轮次结果与事件等待分别记账. 等待窗口取得或重建时可没有新场景, 也不计三槽全忙.
        ++rounds.outcomes[static_cast<std::size_t>(m_RoundResult)];
        if (waitSeconds)
        {
            const auto kind = static_cast<std::size_t>(waitKind);
            ++rounds.waits[kind];
            rounds.seconds[kind] += *waitSeconds;
        }
    }

    bool ApplyBenchmarkGpu(std::span<BenchmarkSample> samples, const Editor::SceneFrameIdentity &source,
                           std::optional<double> seconds) noexcept
    {
        // 提交票据递增但不连续, 预热和未交换的图也会占票据. 命中候选后仍要核对生产身份.
        const auto found = std::ranges::lower_bound(samples, source.submission, {},
            [](const BenchmarkSample &sample) { return sample.frame.source.submission; });
        if (found == samples.end() || found->frame.gpu != Editor::GpuIntervalState::Pending)
        {
            return false;
        }
        const auto &expected = found->frame.source;
        if (expected.submission != source.submission || expected.scene != source.scene || expected.view != source.view ||
            expected.contentRevision != source.contentRevision || expected.viewRevision != source.viewRevision ||
            expected.shaderGeneration != source.shaderGeneration || expected.preview != source.preview ||
            expected.render != source.render || expected.displayLayout != source.displayLayout ||
            expected.display != source.display || expected.opaquePath != source.opaquePath)
        {
            return false;
        }
        found->frame.gpu = seconds ? Editor::GpuIntervalState::Ready : Editor::GpuIntervalState::Failed;
        found->gpuSeconds = seconds;
        return true;
    }

    void Benchmark::ResolveGpu(const FrameStatistics &statistics) noexcept
    {
        // 查询按槽返回, 同轮可结算多笔且顺序独立于提交. latestGpu 只供显示, 不能替代整批回执.
        for (const auto &interval : statistics.Snapshot().resolvedGpu)
        {
            if (interval && ApplyBenchmarkGpu(m_Samples, interval->source, interval->seconds))
            {
                --m_PendingGpu;
            }
        }
        for (const auto &source : statistics.FailedGpuIntervals())
        {
            if (ApplyBenchmarkGpu(m_Samples, source, std::nullopt))
            {
                --m_PendingGpu;
            }
        }
    }

    bool Benchmark::ReadyToSettle() const noexcept
    {
        return m_Phase == Phase::Sampling && m_Samples.size() == m_Options.samples;
    }

    void Benchmark::CompleteSettlement() noexcept
    {
        // 时限到达只结束报告等待. 实际提交及查询对象仍由宿主的正常退休链收拢.
        for (auto &sample : m_Samples)
        {
            sample.gpuDeadline = sample.frame.gpu == Editor::GpuIntervalState::Pending;
        }
        // 最后一行的票据界定采样终点. 即使还有 GPU 缺样, 仍可在设备释放前独立取得进程记账.
        m_AdapterMemory = Platform::QueryAdapterMemory(m_Host->adapter);
        m_Phase = Phase::Complete;
    }

    void Benchmark::Fail(const Core::BoundedText &reason) noexcept
    {
        if (!m_Failure)
        {
            m_Failure = reason;
        }
    }
}
