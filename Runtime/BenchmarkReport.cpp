#include "Benchmark.hpp"

/// @file
/// @brief 在宿主关闭后序列化已结算的采样. 汇总保留各项的单位, 有效数量与测量范围.
/// 报告从同一组样本生成逐行数据和分布. 这里只消费会话保留的值, 不再访问帧槽或设备.

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <numeric>
#include <ranges>
#include <tuple>

#include <nlohmann/json.hpp>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>

#include "Resources.hpp"

namespace Physara::Runtime
{
    using Json = nlohmann::json;

    /// @brief 序列化可缺席的读数. 零是有值, 未交付才写 null.
    template<class T>
    static Json Nullable(const std::optional<T> &value)
    {
        return value ? Json(*value) : Json(nullptr);
    }

    /// @brief 按固定顺序写原始 SHA-256, 便于和文件清单直接比对.
    static std::string Hex(const Core::Sha256Digest &digest)
    {
        constexpr std::string_view digits = "0123456789abcdef";
        std::string text;
        text.reserve(2 * digest.size());
        for (const auto value : digest)
        {
            text.push_back(digits[value >> 4]);
            text.push_back(digits[value & 15]);
        }
        return text;
    }

    /// @brief 进程内身份也保留槽号, 以便按运行内的 Scene/View 匹配原始回执.
    template<class Tag>
    static Json Identity(Core::Identity<Tag> id)
    {
        return {{"index", id.index}, {"generation", id.generation}};
    }

    /// @brief 输出单位由外层的字段名及范围说明给出, 同一结构用于客户区和离屏栅格.
    static Json Extent(const auto &value) { return Json::array({value.width, value.height}); }

    /// @brief 同时记录整张画布和其中的相机矩形. 后者依次为左上角 x, y 和有效宽高, 单位为像素.
    static Json Layout(const Renderer::ViewImageLayout &value)
    {
        return {{"pixels", Extent(value.outputExtent)},
                {"imageRect", {value.rect.x, value.rect.y, value.rect.extent.width, value.rect.extent.height}}};
    }

    /// @brief 记录未抖动矩阵和光学参数; 每笔样本的 Halton 相位单独写出.
    static Json Camera(const Renderer::CameraSnapshot &value)
    {
        return {{"worldFromView", value.worldFromView}, {"stableClipFromView", value.stableClipFromView},
                {"orthographic", value.orthographic}, {"aspect", value.aspectRatio}, {"nearMeters", value.nearPlane},
                {"farMeters", Nullable(value.renderFar)}, {"cullingFarMeters", value.cullingFar},
                {"fNumber", value.lens.fNumber}, {"sensorHeightMeters", value.lens.sensorHeightMeters},
                {"focusDistanceMeters", value.lens.focusDistanceMeters}, {"yfovRadians", Nullable(value.lens.yfov)},
                {"focalLengthMeters", Nullable(value.lens.focalLengthMeters)}, {"ev100", value.exposure.ev100},
                {"preExposure", value.exposure.preExposure}};
    }

    // 下面两张名称表沿用产品枚举顺序. 请求和实际回执共用同一套报告拼写.
    static std::string_view PathName(Renderer::OpaquePath path) noexcept
    {
        constexpr std::array names{"Forward", "Forward+", "Deferred"};
        return names[static_cast<std::size_t>(path)];
    }

    static std::string_view AaName(Renderer::AntiAliasing value) noexcept
    {
        constexpr std::array names{"None", "FXAA", "TAA"};
        return names[static_cast<std::size_t>(value)];
    }

    // AO 和调色同时用于文档请求与实得效果. 保留原设置精度, 不转成界面显示值.
    static Json AmbientOcclusion(const Renderer::AmbientOcclusionSettings &value)
    {
        return {{"enabled", value.enabled}, {"quality", value.quality}, {"radiusMeters", value.radiusMeters},
                {"biasMeters", value.biasMeters}, {"intensity", value.intensity}};
    }

    static Json ColorGrading(const Renderer::ColorGradingSettings &value)
    {
        return {{"temperature", value.temperature}, {"tint", value.tint}, {"contrast", value.contrast},
                {"saturation", value.saturation}};
    }

    /// @brief 按采样报告的字段和单位记录打开文档时的画质请求.
    /// 普通阴影始终列出八项, 即使 v1 文件省略了整组. filter 用枚举序号, budgetBytes 用字节.
    static Json RequestedView(const Renderer::ViewDocumentRequests &value)
    {
        const auto &lens = value.physicalCamera;
        const auto &shadow = value.shadows;
        return {{"camera", Nullable(value.cameraEntityId)}, {"renderScale", value.renderScale},
            {"cameraPose", {{"translationMeters", value.cameraPose.translation}, {"rotation", value.cameraPose.rotation}}},
            {"physicalCamera", {{"fNumber", lens.fNumber}, {"shutterSeconds", lens.shutterSeconds}, {"iso", lens.iso},
                {"exposureCompensationEv", lens.exposureCompensationEv}, {"sensorHeightMeters", lens.sensorHeightMeters},
                {"navigationFocalLengthMeters", lens.navigationFocalLengthMeters},
                {"focusDistanceMeters", lens.focusDistanceMeters}}},
            {"path", PathName(value.opaquePath)}, {"aa", AaName(value.antiAliasing)}, {"dispersion", value.dispersionQuality},
            {"ambientOcclusion", AmbientOcclusion(value.ambientOcclusion)}, {"contactShadows", value.contactShadows},
            {"reflections", value.screenSpaceReflections}, {"heightFog", value.heightFog},
            {"depthOfField", value.depthOfField}, {"colorGrading", ColorGrading(value.colorGrading)},
            {"bloom", {{"quality", value.bloom.quality}, {"threshold", value.bloom.threshold},
                {"intensity", value.bloom.intensity}}},
            {"shadows", {{"enabled", shadow.enabled}, {"edge", shadow.edge}, {"distanceMeters", shadow.shadowDistanceMeters},
                {"cascades", shadow.directionalCascades}, {"splitLambda", shadow.splitLambda},
                {"transitionFraction", shadow.transitionFraction}, {"filter", shadow.filter},
                {"budgetBytes", shadow.byteBudget}}}};
    }

    /// @brief 请求和回执共用源及参数的表示, lighting 与 sky 各自描述其用途.
    static Json Environment(const std::optional<Scene::SceneEnvironment> &value)
    {
        return value ? Json{{"sourceSha256", Hex(value->source->sourceFingerprint)},
            {"rotation", value->settings.rotation}, {"intensity", value->settings.intensity},
            {"lighting", value->settings.lighting}, {"sky", value->settings.sky}} : Json(nullptr);
    }

    /// @brief 实际效果取接受回执. 未消费的分支提供各自原因, 图外历史状态不覆盖本回执.
    static Json EffectiveView(const BenchmarkQuality &value)
    {
        return {{"path", PathName(value.path)}, {"aa", AaName(value.display.antiAliasing)},
            {"displayProfile", value.display.profile}, {"colorGrading", ColorGrading(value.display.colorGrading)},
            {"taaResolved", value.taaResolved}, {"environment", Environment(value.environment)},
            {"dispersion", Nullable(value.dispersion)},
            {"ambientOcclusion", {{"settings", value.ao ? AmbientOcclusion(*value.ao) : Json(nullptr)},
                {"pixels", Extent(value.aoPixels)}, {"reason", Renderer::DescribeAmbientOcclusionReason(value.aoReason)}}},
            {"contactShadows", {{"quality", value.contact ? Json(value.contact->quality) : Json(nullptr)},
                {"reason", Renderer::DescribeContactShadowReason(value.contactReason)}}},
            {"reflections", {{"state", value.reflections}, {"quality", value.reflectionQuality},
                {"capacity", Renderer::DescribeReflectionCapacity(value.reflectionCapacity)}}},
            {"heightFog", value.fog}, {"depthOfField", value.depthOfField},
            {"bloom", {{"state", value.bloom}, {"quality", value.bloomQuality}, {"levels", value.bloomLevels}}}};
    }

    /// @brief 按本次接受的影图记录层数及其生产和复用. 缺席与已有影图但本次零重画分开表示.
    /// layers 和 logicalBytes 按紧排后的物理数组统计, 与 CPU 计划中含空位的逻辑跨度分开.
    static Json Shadows(const std::optional<Renderer::RenderedShadows> &value)
    {
        return value ? Json{{"filter", value->filter}, {"edge", value->edge}, {"groups", value->groups},
            {"layers", value->layers}, {"producedLayers", value->producedLayers}, {"reusedLayers", value->reusedLayers},
            {"drawBatches", value->drawBatches}, {"logicalBytes", value->logicalBytes}} : Json(nullptr);
    }

    /// @brief 按已接受颜色家族计数, 保留跳过的源槽及每个体积降级到薄壁的身份和原因.
    static Json Materials(const Renderer::RenderedLayerDraws &plan)
    {
        constexpr std::array names{"core", "iorSpecular", "clearcoat", "sheen", "sheenClearcoat", "anisotropy",
                                   "iridescence", "iridescenceClearcoat", "refractive", "volume"};
        constexpr std::array fallbacks{"none", "shear", "path_range"};
        std::array<std::size_t, names.size()> counts{};
        std::size_t unlit = 0, blended = 0;
        Json skipped = Json::array(), reducedVolumes = Json::array();
        if (plan)
        {
            for (const auto &draw : plan->draws)
            {
                const auto role = static_cast<std::size_t>(draw.profile);
                ++counts[role];
                unlit += draw.unlit;
                blended += draw.sortedAlphaBlend;
                if (draw.volumeFallback != Renderer::VolumeFallback::None)
                {
                    const auto &target = draw.target;
                    reducedVolumes.push_back({{"entityIndex", target.entity.index},
                        {"entityGeneration", target.entity.generation}, {"model", Identity(target.model)},
                        {"modelRevision", target.revision.value}, {"primitive", target.primitive},
                        {"requestedProfile", "volume"}, {"actualProfile", names[role]},
                        {"reason", fallbacks[static_cast<std::size_t>(draw.volumeFallback)]}});
                }
            }
            for (const auto &skip : plan->skipped)
            {
                skipped.push_back({{"entityIndex", skip.target.entity.index}, {"primitive", skip.target.primitive},
                                   {"reason", skip.reason}});
            }
        }
        Json roles = Json::object();
        for (std::size_t index = 0; index < names.size(); ++index)
        {
            roles[names[index]] = counts[index];
        }
        return {{"roles", std::move(roles)}, {"unlit", unlit}, {"sortedBlend", blended},
                {"skipped", std::move(skipped)}, {"volumeFallbacks", std::move(reducedVolumes)}};
    }

    /// @brief 分母是可绘不透明表面数. 零分母时占比无定义, 附件读写仍按图声明的逻辑字节记录.
    static Json Opaque(const Renderer::OpaqueWorkStatistics &value)
    {
        const auto ratio = value.surfaceCount ? Json(static_cast<double>(value.extensionCount) /
            static_cast<double>(value.surfaceCount)) : Json(nullptr);
        return {{"surfaces", value.surfaceCount}, {"forwardExtension", value.extensionCount}, {"extensionRatio", ratio},
                {"executedForwardExtension", value.executedExtensionCount},
                {"unlit", value.unlitCount}, {"depthBytes", value.depthBytes}, {"workingColorBytes", value.workingColorBytes},
                {"gbufferBytes", value.gbufferBytes}, {"readBytes", value.readBytes}, {"writeBytes", value.writeBytes}};
    }

    /// @brief 沿用五项 CPU 工作合计. ui 已含 uiAdvance, 提交调用, 诊断快照和宿主等待各自另列.
    static double CpuWork(const Editor::FrameCpuSeconds &value) noexcept
    {
        return value.ui + value.scenePreparation + value.graphDeclare + value.graphCompile + value.graphExecute;
    }

    static double Ms(double seconds) noexcept { return seconds * 1000.0; }

    // 明细和分布都从原始秒数转换一次, 保留嵌套区间以便复核加总口径.
    static Json Cpu(const Editor::FrameCpuSeconds &value, double diagnosticSnapshot)
    {
        return {{"workMs", Ms(CpuWork(value))}, {"uiMs", Ms(value.ui)}, {"uiAdvanceWithinUiMs", Ms(value.uiAdvance)},
                {"scenePreparationMs", Ms(value.scenePreparation)}, {"graphDeclareMs", Ms(value.graphDeclare)},
                {"graphCompileMs", Ms(value.graphCompile)}, {"graphExecuteMs", Ms(value.graphExecute)},
                {"diagnosticsSnapshotOutsideWorkMs", Ms(diagnosticSnapshot)}};
    }

    /// @brief 记录本图的 RHI 操作增量. 一次间接调用与该调用覆盖的表面数分别计量.
    /// Vulkan 计入提交时补录的首用屏障. 上传块的分配和复用单列, 不计入普通缓冲存储新建数.
    static Json Native(const RHI::GraphicsOperationCounts &value)
    {
        return {{"draws", value.draws}, {"dispatches", value.dispatches}, {"bindings", value.bindings},
                {"uploads", value.uploads}, {"uploadBytes", value.uploadBytes}, {"barriers", value.barriers},
                {"textureStorages", value.textureStorages}, {"bufferStorages", value.bufferStorages},
                {"uploadChunksAllocated", value.uploadChunksAllocated}, {"uploadChunksReused", value.uploadChunksReused}};
    }

    /// @brief 设备上传存储使用字节快照. 分配或重用的块数属于上面的原生操作增量.
    static Json UploadStorage(const RHI::GraphicsUploadStorage &value)
    {
        return {{"capacityBytes", value.capacity}, {"availableBytes", value.available}, {"highWaterBytes", value.highWater},
                {"limitBytes", value.limit}, {"volatileCapacityBytes", value.volatileCapacity}};
    }

    /// @brief 取场景准备结束时的驻留统计. 几何使用量已含待退休区间, 不能再将两者相加.
    static Json Residency(const Renderer::ForwardResidencyCounts &value)
    {
        return {{"geometryPages", value.geometryPages}, {"geometryPageBytes", value.geometryPageBytes},
            {"geometryUsedBytes", value.geometryUsedBytes}, {"geometryRetiringBytes", value.geometryRetiringBytes},
            {"textureBytes", value.textureBytes}, {"textures", value.textures}, {"environmentBytes", value.environmentBytes},
            {"environmentObjects", value.environment}, {"objectPageBytes", value.objectPageBytes},
            {"materialPageBytes", value.materialPageBytes}, {"materials", value.materials},
            {"bindingEntries", value.materialBindingEntries}};
    }

    /// @brief 图池按对象数和逻辑字节分组. 创建与命中计数为会话累计值, 不是本次图的创建增量.
    static Json GraphPool(const Renderer::GraphPoolStatistics &value)
    {
        const auto capacity = [](const Renderer::GraphPoolCapacity &group) -> Json
        {
            return {{"bytes", group.bytes}, {"objects", group.objects}};
        };
        return {{"used", capacity(value.used)}, {"reserved", capacity(value.reserved)},
                {"inFlight", capacity(value.inFlight)}, {"retained", capacity(value.retained)},
                {"idle", capacity(value.idle)}, {"highWater", capacity(value.highWater)},
                {"createdSinceStartup", value.created}, {"hitsSinceStartup", value.hits}};
    }

    /// @brief 仍在等待的区间按结算到期或运行提前结束区分, 两种情况都没有可用时长.
    static std::string_view GpuState(const BenchmarkSample &sample) noexcept
    {
        constexpr std::array names{"unavailable", "capacity_skip", "closed_pending", "ready", "failed"};
        return sample.gpuDeadline ? "settlement_timeout" : names[static_cast<std::size_t>(sample.frame.gpu)];
    }

    /// @brief 各指标只统计自身的有效值. p95 先算从 1 起的最近秩, 再转成数组下标.
    static Json Distribution(std::vector<double> values)
    {
        std::ranges::sort(values);
        const auto count = values.size();
        if (count == 0)
        {
            return {{"count", 0}, {"medianMs", nullptr}, {"p95Ms", nullptr}};
        }
        const auto median = std::midpoint(values[(count - 1) / 2], values[count / 2]);
        return {{"count", count}, {"medianMs", median}, {"p95Ms", values[(95 * count + 99) / 100 - 1]}};
    }

    /// @brief LUID 以十进制文本交付, 避免只支持双精度数字的读取端丢失身份位.
    /// @pre 来自创建成功的宿主. 原编号只在该后端的本次枚举内有效, 跨端还须核对身份来源和节点.
    static Json Adapter(const Platform::AdapterSelection &value)
    {
        const bool discrete = value.kind == Platform::AdapterKind::Discrete;
        const auto fallback = value.attempt > 1 ? "earlier candidates rejected" :
            (discrete ? "none" : "no discrete candidate");
        return {{"kind", discrete ? "discrete" : "integrated"},
                {"order", value.performanceOrder ? "high-performance" : "enumeration"},
                {"preferred", value.preferred}, {"selected", value.selected}, {"attempt", value.attempt},
                {"fallback", fallback}, {"luid", value.luid ? Json(std::to_string(*value.luid)) : Json(nullptr)},
                {"identitySource", value.matchedByName ? "unique hardware name" :
                    (value.luid ? "native LUID" : "native device type")},
                {"nodeMask", value.nodeMask ? Json(value.nodeMask) : Json(nullptr)}};
    }

    /// @brief 保留各组的缺项和实测零值. 末帧票据只界定采样截止位置, 不是单帧的显存增量.
    static Json MemoryGroup(const Platform::AdapterMemoryGroup &group)
    {
        if (group.unavailable)
        {
            return {{"usageBytes", nullptr}, {"budgetBytes", nullptr}, {"unavailable", group.unavailable}};
        }
        return {{"usageBytes", group.usageBytes}, {"budgetBytes", group.budgetBytes}, {"unavailable", nullptr}};
    }

    /// @brief 保留所选设备的原始版本信息. 仅 GL 从已知版本串提取驱动号, Vulkan 沿用物理设备属性.
    static Json Device(const Platform::HostInfo &host)
    {
        auto version = host.version.View();
        Json driver = nullptr;
        for (const std::string_view mark : {" - Build ", " NVIDIA "})
        {
            if (const auto offset = version.find(mark); offset != std::string_view::npos)
            {
                const auto tail = version.substr(offset + mark.size());
                const auto digits = tail.substr(0, tail.find_first_not_of("0123456789."));
                if (!digits.empty() && digits.front() != '.')
                {
                    driver = digits;
                }
                break;
            }
        }
        if (host.backend == Platform::GraphicsBackend::Vulkan)
        {
            return {{"backend", "Vulkan"}, {"adapter", Adapter(host.adapter)}, {"platform", "Win32 x64"}, {"vendor", host.vendor.View()},
                    {"renderer", host.renderer.View()}, {"nativeVersion", version},
                    {"driverVersionSource", "VkPhysicalDeviceProperties"}};
        }
        return {{"backend", "OpenGL"}, {"adapter", Adapter(host.adapter)}, {"platform", "Win32 x64"}, {"vendor", host.vendor.View()},
                {"renderer", host.renderer.View()}, {"nativeVersion", version}, {"glslVersion", host.shadingLanguageVersion.View()},
                {"coreProfile", host.coreProfile}, {"debugContext", host.debugContext}, {"doubleBuffered", host.doubleBuffered},
                {"backBufferEncoding", host.defaultFramebufferEncoding}, {"driverVersion", driver},
                {"driverVersionSource", driver.is_null() ? "unavailable" : "GL_VERSION"}};
    }

    /// @brief 独立记录逻辑尺寸, 实际像素和缩放. FIFO 以模式名输出, 缺席的交换区间不能写成零.
    static Json Window(const BenchmarkWindow &value)
    {
        if (value.fifo)
        {
            return {{"clientLogical", Extent(value.logical)}, {"framebufferPixels", Extent(value.pixels)},
                    {"contentScale", {value.scale.x, value.scale.y}}, {"confirmedPresentMode", "FIFO"},
                    {"confirmedSwapInterval", nullptr}};
        }
        return {{"clientLogical", Extent(value.logical)}, {"framebufferPixels", Extent(value.pixels)},
                {"contentScale", {value.scale.x, value.scale.y}}, {"confirmedSwapInterval", Nullable(value.swapInterval)}};
    }

    std::optional<Core::BoundedText> Benchmark::WriteReport()
    {
        constexpr std::array phaseNames{"preparing", "warmup", "sampling", "settling", "complete"};
        constexpr std::array roundNames{"no_new_scene", "slot_busy", "suspended", "safe_ui", "cancelled",
                                       "upload_pending", "not_presented", "pending_quality", "rejected_work", "accepted"};
        // 名称顺序与 HostWaitKind 一致. window_pending 记录事件等待, 各样本的 presentWaitMs 只计实际交换.
        constexpr std::array waitNames{"pacing", "slot_busy", "suspended", "upload_pending", "window_pending"};
        static_assert(roundNames.size() == static_cast<std::size_t>(RoundResult::Count));
        static_assert(waitNames.size() == static_cast<std::size_t>(Editor::HostWaitKind::Count));
        const auto work = [](const AcceptedWork &value) -> Json
        {
            const auto &froxels = value.froxels;
            return {{"quality", EffectiveView(value.quality)}, {"render", Layout(value.render)},
                {"display", Layout(value.display)}, {"camera", Camera(value.camera)}, {"opaque", Opaque(value.opaque)},
                {"materials", Materials(value.materials)}, {"shadows", Shadows(value.shadows)},
                {"editorOverlayPresented", value.overlayPresented}, {"hasLitDraws", value.hasLitDraws},
                {"drawItems", value.draws}, {"visiblePrimitives", value.visiblePrimitives},
                {"visibleLights", value.visibleLights}, {"deliveredLights", value.deliveredLights},
                {"shaderGeneration", value.shaderGeneration}, {"froxels", {{"used", froxels.used},
                    {"preparation", Renderer::FroxelStatusName(froxels.preparation)}, {"indexBudget", froxels.indexBudget},
                    {"cells", froxels.cells}, {"overflowCells", froxels.overflowCells}, {"indices", froxels.indices},
                    {"fullTableLocalLightsPerQuery", Nullable(froxels.fullTableLocalLights)}}}};
        };
        // 未交换的轮次没有样本行. 按记录时的阶段分别输出结果和实际发生的等待.
        Json rounds = Json::object();
        for (std::size_t phase = 0; phase < m_Rounds.size(); ++phase)
        {
            const auto &counts = m_Rounds[phase];
            auto &entry = rounds[phaseNames[phase]];
            for (std::size_t index = 0; index < roundNames.size(); ++index)
            {
                entry["rounds"][roundNames[index]] = counts.outcomes[index];
            }
            for (std::size_t index = 0; index < waitNames.size(); ++index)
            {
                entry["waits"][waitNames[index]] = {{"count", counts.waits[index]}, {"totalMs", Ms(counts.seconds[index])}};
            }
        }

        Json assets = Json::array();
        for (const auto &asset : m_Assets)
        {
            assets.push_back({{"kind", asset.kind}, {"path", asset.path}, {"sha256", Hex(asset.hash)},
                              {"modelScene", Nullable(asset.modelScene)}});
        }
        // 空灯表是已知结果. 只有尚未取得清单时才保留空值.
        const auto shaderHashes = [](const WorkInputs &inputs)
        {
            Json result = Json::object();
            for (const auto &[role, digest] : inputs.shaders)
            {
                result[role] = digest;
            }
            return result;
        };
        const auto lightList = [](const WorkInputs &inputs)
        {
            Json result = Json::array();
            for (const auto &entry : inputs.lights)
            {
                const auto &light = entry.light;
                result.push_back({{"id", entry.id}, {"kind", light.light.type}, {"positionMeters", light.position},
                    {"direction", light.direction}, {"color", light.light.color}, {"intensity", light.light.intensity},
                    {"unit", light.intensityUnit}, {"rangeMeters", Nullable(light.light.range)},
                    {"innerConeRadians", light.light.innerConeAngle}, {"outerConeRadians", light.light.outerConeAngle},
                    {"enabledInScene", light.visible}, {"visibleInView", entry.inView}});
            }
            return result;
        };
        // 关闭或显示变化可发生在两次交换之间. ticket 指向最后的匹配交换, inputsFromTicket 指向清单来源.
        // 补备或拒绝后优先用独立清单. 仅在观察仍沿用首个合格预热的清单时读取冻结值.
        Json lastObserved;
        if (m_Failure && m_ObservedWork)
        {
            assert(m_ObservedInputs || m_FrozenInputs);
            const auto &inputs = m_ObservedInputs ? *m_ObservedInputs : *m_FrozenInputs;
            lastObserved = work(*m_ObservedWork);
            lastObserved["ticket"] = m_ObservedWork->ticket;
            lastObserved["inputsFromTicket"] = inputs.ticket;
            lastObserved["editorOverlayReason"] = m_ObservedOverlayFailure ?
                Json(m_ObservedOverlayFailure->View()) : Json(nullptr);
            lastObserved["lights"] = lightList(inputs);
            lastObserved["loadedShaderContentHashes"] = shaderHashes(inputs);
        }

        // 每条合格行各贡献一次 CPU 工作, 主机提交和交换, 包括零耗时. GPU 只汇总已有读数.
        // 没有合格行时四组分布均为空, 失败及缺样仍按实际 GPU 状态计数.
        Json rows = Json::array(), gpuStates = Json::object();
        std::vector<double> cpu, gpu, submit, present;
        for (const auto &sample : m_Samples)
        {
            const auto &frame = sample.frame;
            cpu.push_back(Ms(CpuWork(frame.cpu)));
            submit.push_back(Ms(frame.cpu.submit));
            assert(frame.presentWaitSeconds);
            present.push_back(Ms(*frame.presentWaitSeconds));
            if (sample.gpuSeconds)
            {
                gpu.push_back(Ms(*sample.gpuSeconds));
            }
            const auto state = std::string(GpuState(sample));
            gpuStates[state] = gpuStates.value(state, std::size_t{}) + 1;
            rows.push_back({{"ticket", frame.source.submission}, {"hostRound", sample.round},
                {"scene", Identity(frame.source.scene)}, {"view", Identity(frame.source.view)},
                {"contentRevision", frame.source.contentRevision}, {"viewRevision", frame.source.viewRevision},
                {"frameSlot", frame.preparation.slot}, {"cpu", Cpu(frame.cpu, sample.diagnosticsSeconds)},
                {"gpuState", state}, {"gpuMs", sample.gpuSeconds ? Json(Ms(*sample.gpuSeconds)) : Json(nullptr)},
                {"submitMs", submit.back()}, {"presentWaitMs", present.back()},
                {"taaSample", Nullable(sample.taaSample)}, {"livePasses", frame.livePasses},
                {"native", Native(frame.native)}, {"opaque", Opaque(frame.opaque)}, {"shadows", Shadows(sample.shadows)},
                {"uploadPool", UploadStorage(frame.uploadStorage)}, {"residency", Residency(frame.residency)},
                {"graphPool", GraphPool(sample.graphPool)}});
        }

        // reason 保留运行首因. shutdown 分列停止状态和清理错误, 允许已停止的宿主同时报告错误.
        // 只有收齐样本并结束结算后才有显存快照. 此时可以用最后一行标出测量截止票据.
        const auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        // 显式请求在宿主创建前就已知, 默认来源要等配置解析. 根与场景分别在各自确认后才有值.
        const Json report = {{"schemaVersion", 1}, {"status", Succeeded() ? "complete" : "failed"},
            {"phase", phaseNames[static_cast<std::size_t>(m_Phase)]}, {"processId", GetCurrentProcessId()},
            {"reportedUnixMs", now}, {"reason", m_Failure ? Json(m_Failure->View()) : Json(nullptr)},
            {"lastPreparationReason", m_LastRejection ? Json(m_LastRejection->View()) : Json(nullptr)},
            {"shutdown", {{"hostCreated", m_Host.has_value()}, {"completed", m_HostStopped},
                {"drainRetries", m_ShutdownRetries},
                {"error", m_ShutdownError ? Json(m_ShutdownError->View()) : Json(nullptr)}}},
            {"build", {{"configuration", BuildConfiguration()}, {"projectVersion", ProductVersion()},
                {"exeSha256", m_ExecutableHash ? Json(Hex(*m_ExecutableHash)) : Json(nullptr)}}},
            {"device", m_Host ? Device(*m_Host) : Json(nullptr)},
            {"project", {{"requestedPath", m_Options.requestedProject ? Json(*m_Options.requestedProject) : Json(nullptr)},
                {"resolvedRoot", m_ProjectRoot ? Json(*m_ProjectRoot) : Json(nullptr)},
                {"source", m_Options.requestedProject ? Json("explicit") :
                    (m_ProjectSource ? Json(*m_ProjectSource) : Json(nullptr))}}},
            {"scene", {{"requestedPath", m_Options.requestedScene},
                {"openedPath", m_SceneHash ? Json(m_ScenePath) : Json(nullptr)},
                {"sha256", m_SceneHash ? Json(Hex(*m_SceneHash)) : Json(nullptr)}, {"assets", std::move(assets)},
                {"requestedEnvironment", Environment(m_RequestedEnvironment)},
                {"lights", m_FrozenInputs ? lightList(*m_FrozenInputs) : Json(nullptr)}}},
            {"loadedShaderContentHashes", m_FrozenInputs ? shaderHashes(*m_FrozenInputs) : Json(nullptr)},
            {"window", {{"requestedLogical", Extent(m_RequestedLogical)}, {"requestedVisible", m_RequestedVisible},
                {"actualVisible", m_Host ? Json(m_Host->visible) : Json(nullptr)},
                {"requestedSwapInterval", m_Options.vsync ? 1 : 0}, {"fixed", m_Window ? Window(*m_Window) : Json(nullptr)},
                {"lastObserved", m_ObservedWindow ? Window(*m_ObservedWindow) : Json(nullptr)}}},
            {"view", {{"requested", m_Document ? RequestedView(m_ViewRequests) : Json(nullptr)},
                {"fixed", m_Work ? work(*m_Work) : Json(nullptr)},
                {"lastObserved", std::move(lastObserved)}}},
            {"adapterMemory", m_AdapterMemory ? Json{
                {"source", "DXGI process accounting after bounded GPU settlement, before shutdown"},
                {"lastSampleTicket", m_Samples.back().frame.source.submission},
                {"local", MemoryGroup(m_AdapterMemory->local)}, {"nonLocal", MemoryGroup(m_AdapterMemory->nonLocal)}} :
                Json{{"unavailable", "sampling did not reach settlement"}}},
            {"scopes", {{"submit", "host submission call only, outside cpuWork and presentWait"},
                {"editor", "normal compositor, default in-memory layout, fixed input"},
                {"viewportOverlay", m_Work ? Json("included") : Json(nullptr)},
                {"native", "accepted graph operations including editor UI"},
                {"gpu", "whole accepted graph including editor UI"}, {"present", "actual matching window swap"},
                {"cpu", "measured UI, scene preparation, graph declaration, compile and execute"},
                {"resources", "native creates and transfers separate from logical or estimated owner storage"},
                {"physicalVideoMemory", "unavailable"}}},
            {"selection", {{"requestedWarmup", m_Options.warmup}, {"warmup", m_WarmupFrames},
                {"firstWarmupTicket", m_FirstWarmupTicket ? Json(m_FirstWarmupTicket) : Json(nullptr)},
                {"lastWarmupTicket", m_LastWarmupTicket ? Json(m_LastWarmupTicket) : Json(nullptr)},
                {"requestedSamples", m_Options.samples}, {"samples", m_Samples.size()}}},
            {"hostRounds", std::move(rounds)}, {"gpuStates", std::move(gpuStates)},
            {"summary", {{"medianMethod", "middle value or mean of two middle values"}, {"p95Method", "nearest rank"},
                {"cpuWork", Distribution(std::move(cpu))}, {"gpu", Distribution(std::move(gpu))},
                {"submit", Distribution(std::move(submit))}, {"presentWait", Distribution(std::move(present))}}}, {"samples", std::move(rows)}};
        // 完整序列化后才开始输出. 写入及刷新均须成功, 失败原因经调用方交给 stderr.
        auto text = report.dump(-1, ' ', false, Json::error_handler_t::replace);
        text.push_back('\n');
        if (std::fwrite(text.data(), 1, text.size(), stdout) != text.size() || std::fflush(stdout) != 0)
        {
            return Core::BoundedText("Could not write the benchmark report to stdout");
        }
        return std::nullopt;
    }
}
