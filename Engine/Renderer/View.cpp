#include "View.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstring>
#include <limits>
#include <string_view>
#include <utility>

#include <Core/FrameArena.hpp>

#include "Prepare/ViewPreparation.hpp"

/// @file
/// @brief 准备视口候选和测试图. 主路经 UI 采样, 离屏路经显式导出, 均以匹配的正常提交发布显示色.
/// 持久请求先校验并求值镜头/曝光, 再一起发布; 准备和确认输出是之后的独立边界.
/// 文档, 几何相机, 比例和阴影各有请求代. 同一画幅也可能换了曝光, 阴影质量或诊断目标.

namespace Physara::Renderer
{
    bool RenderedLayerDraw::Uses(MaterialLayer layer) const noexcept
    {
        switch (layer)
        {
        case MaterialLayer::Clearcoat: return UsesClearcoat(profile);
        case MaterialLayer::Sheen: return UsesSheen(profile);
        case MaterialLayer::Anisotropy: return profile == MaterialColorProfile::Anisotropy;
        case MaterialLayer::Iridescence: return UsesIridescence(profile);
        case MaterialLayer::IorSpecular: return iorSpecularBase;
        case MaterialLayer::Transmission:
            return profile == MaterialColorProfile::Refractive || profile == MaterialColorProfile::Volume;
        }
        return false;
    }

    const RenderedLayerDraw *RenderedLayerColors::Find(const RenderedMaterialTarget &target) const noexcept
    {
        if (!plan)
        {
            return nullptr;
        }
        const auto draw = std::ranges::find(plan->draws, target, &RenderedLayerDraw::target);
        return draw == plan->draws.end() ? nullptr : &*draw;
    }

    std::optional<MaterialDrawSkipReason> RenderedLayerColors::SkipReason(
        const RenderedMaterialTarget &target) const noexcept
    {
        if (!plan)
        {
            return std::nullopt;
        }
        const auto skipped = std::ranges::find(plan->skipped, target, &SkippedMaterialDraw::target);
        return skipped == plan->skipped.end() ? std::nullopt : std::optional{skipped->reason};
    }

    const std::array<char, 64> &RenderedLayerColors::Program(const RenderedLayerDraw &draw) const noexcept
    {
        if (draw.sortedAlphaBlend)
        {
            // 即使本次不透明策略为 Deferred, 透明目标也从同一票据的前向合成程序取得摘要.
            return blend;
        }
        switch (draw.profile)
        {
        case MaterialColorProfile::IorSpecular: return iorSpecular;
        case MaterialColorProfile::Clearcoat: return clearcoat;
        case MaterialColorProfile::Sheen: return sheen;
        case MaterialColorProfile::SheenClearcoat: return sheenClearcoat;
        case MaterialColorProfile::Anisotropy: return anisotropy;
        case MaterialColorProfile::Iridescence: return iridescence;
        case MaterialColorProfile::IridescenceClearcoat: return iridescenceClearcoat;
        case MaterialColorProfile::Refractive: return refraction;
        case MaterialColorProfile::Volume: return volume;
        // Deferred 用屏幕光照程序交付核心表面, 同场的 Unlit 通过几何颜色程序交付基色.
        default: return !draw.unlit && deferred.front() ? deferred : forward;
        }
    }

    const std::array<char, 64> *RenderedLayerColors::Program(const RenderedMaterialTarget &target,
                                                            MaterialLayer layer) const noexcept
    {
        const auto *draw = Find(target);
        if (draw && draw->Uses(layer))
        {
            const auto &program = Program(*draw);
            return program.front() ? &program : nullptr;
        }
        return nullptr;
    }

    std::optional<RenderedMaterialColor> View::LastLayerColor(const RenderedMaterialTarget &target,
                                                              std::optional<MaterialLayer> layer) const noexcept
    {
        if (!m_LitLayerFrame || m_LitLayerFrame->scene != target.entity.scene)
        {
            return std::nullopt;
        }
        const auto &colors = m_LitLayerFrame->colors;
        const auto *draw = colors.Find(target);
        if (!draw || (layer && !draw->Uses(*layer)))
        {
            return std::nullopt;
        }
        const auto &program = colors.Program(*draw);
        if (!program.front())
        {
            return std::nullopt;
        }
        return RenderedMaterialColor{program, m_LitLayerFrame->submission,
            draw->profile == MaterialColorProfile::IridescenceClearcoat, draw->profile,
            draw->iorSpecularBase, draw->unlit, m_LitLayerFrame->path, m_LitLayerFrame->shaderGeneration,
            draw->sortedAlphaBlend, draw->volumeFallback, draw->dispersionQuality};
    }

    static constexpr std::size_t PixelBytes = 4;
    // 进程只有一个活动宿主. View 在该宿主 owner 线程分配身份, 后续创建不会复用旧代.
    static std::uint64_t LastViewIdentity = 0;

    // 文档和离屏请求共用连续枚举的值域. 附件与角色的可用性在取得帧输入后判断.
    [[nodiscard]] static constexpr bool ValidOpaquePath(OpaquePath path) noexcept
    {
        return path <= OpaquePath::Deferred;
    }

    std::string_view InvalidColorGradingField(const ColorGradingSettings &settings) noexcept
    {
        if (!(settings.temperature >= -1.0 && settings.temperature <= 1.0))
        {
            return "temperature";
        }
        if (!(settings.tint >= -1.0 && settings.tint <= 1.0))
        {
            return "tint";
        }
        if (!(settings.contrast >= 0.5 && settings.contrast <= 1.5))
        {
            return "contrast";
        }
        if (!(settings.saturation >= 0.0 && settings.saturation <= 2.0))
        {
            return "saturation";
        }
        return {};
    }

    /// @brief 校验普通阴影的创作值. 关闭时仍会保存全部非缺省参数, 设备与当前接收范围留给规划器判断.
    static std::optional<Core::BoundedText> ValidateShadowSettings(const ShadowSettings &settings) noexcept
    {
        if (settings.filter != ShadowFilter::Hard && settings.filter != ShadowFilter::Pcf)
        {
            return Core::BoundedText("Invalid mainView.requested.shadows.filter");
        }
        if (settings.edge != MaxShadowEdge && settings.edge != 512 && settings.edge != 256)
        {
            return Core::BoundedText("mainView.requested.shadows.edge requires 256, 512 or 1024 texels");
        }
        if (!std::isfinite(settings.shadowDistanceMeters) || settings.shadowDistanceMeters <= 0)
        {
            return Core::BoundedText("mainView.requested.shadows.shadowDistanceMeters must be finite and positive");
        }
        if (settings.directionalCascades < 1 || settings.directionalCascades > MaxDirectionalCascades)
        {
            return Core::BoundedText("mainView.requested.shadows.directionalCascades requires [1, 4]");
        }
        if (!(settings.splitLambda >= 0 && settings.splitLambda <= 1))
        {
            return Core::BoundedText("mainView.requested.shadows.splitLambda requires [0, 1]");
        }
        if (!(settings.transitionFraction >= 0 && settings.transitionFraction <= 0.25))
        {
            return Core::BoundedText("mainView.requested.shadows.transitionFraction requires [0, 0.25]");
        }
        constexpr std::uint64_t MiB = 1024 * 1024;
        if (settings.byteBudget != 4 * MiB && settings.byteBudget != 8 * MiB &&
            settings.byteBudget != 16 * MiB && settings.byteBudget != MaxShadowBytes)
        {
            return Core::BoundedText("mainView.requested.shadows.byteBudget requires 4, 8, 16 or 32 MiB in bytes");
        }
        return std::nullopt;
    }

    /// @brief 校验 View 的持久请求, 包括米制 bias 与半径的联合范围. 组合方核对 Scene 的具体相机引用.
    static std::optional<Core::BoundedText> ValidateDocumentFields(const ViewDocumentRequests &requests) noexcept
    {
        if (!(requests.renderScale >= MinRenderScale && requests.renderScale <= MaxRenderScale))
        {
            return Core::BoundedText("Invalid mainView.requested.renderScale");
        }
        if (requests.antiAliasing > AntiAliasing::Taa)
        {
            return Core::BoundedText("Invalid mainView.requested.antiAliasing");
        }
        if (!ValidOpaquePath(requests.opaquePath))
        {
            return Core::BoundedText("Invalid mainView.requested.opaquePath");
        }
        if (requests.dispersionQuality > DispersionQuality::Rgb)
        {
            return Core::BoundedText("Invalid mainView.requested.dispersionQuality");
        }
        if (auto error = ValidateShadowSettings(requests.shadows))
        {
            return error;
        }
        if (requests.contactShadows > ContactShadowQuality::High)
        {
            return Core::BoundedText("Invalid mainView.requested.contactShadows");
        }
        if (requests.screenSpaceReflections > ReflectionQuality::High)
        {
            return Core::BoundedText("Invalid mainView.requested.screenSpaceReflections");
        }
        if (requests.heightFog > HeightFogQuality::Analytic)
        {
            return Core::BoundedText("Invalid mainView.requested.heightFog");
        }
        if (requests.depthOfField > DepthOfFieldQuality::Physical)
        {
            return Core::BoundedText("Invalid mainView.requested.depthOfField");
        }
        const auto &bloom = requests.bloom;
        if (bloom.quality > BloomQuality::High)
        {
            return Core::BoundedText("Invalid mainView.requested.bloom.quality");
        }
        if (!(bloom.threshold >= 0.0 && bloom.threshold <= MaxBloomThreshold))
        {
            return Core::BoundedText("mainView.requested.bloom.threshold requires a finite value in [0, FP32_MAX]");
        }
        if (!(bloom.intensity >= 0.0 && bloom.intensity <= 1.0))
        {
            return Core::BoundedText("mainView.requested.bloom.intensity requires a finite value in [0, 1]");
        }
        if (const auto field = InvalidColorGradingField(requests.colorGrading); !field.empty())
        {
            Core::BoundedText error("Invalid mainView.requested.colorGrading.");
            error.Append(field);
            return error;
        }
        const auto &ao = requests.ambientOcclusion;
        if (ao.quality > AmbientOcclusionQuality::High)
        {
            return Core::BoundedText("Invalid mainView.requested.ambientOcclusion.quality");
        }
        if (!(ao.radiusMeters >= 0.01 && ao.radiusMeters <= 5.0))
        {
            return Core::BoundedText("mainView.requested.ambientOcclusion.radiusMeters requires [0.01, 5]");
        }
        if (!(ao.biasMeters >= 0.0 && ao.biasMeters <= 0.5 * ao.radiusMeters))
        {
            return Core::BoundedText("mainView.requested.ambientOcclusion.biasMeters requires [0, radiusMeters / 2]");
        }
        if (!(ao.intensity >= 0.0 && ao.intensity <= 2.0))
        {
            return Core::BoundedText("mainView.requested.ambientOcclusion.intensity requires [0, 2]");
        }
        if (!Scene::IsValidPose(requests.cameraPose))
        {
            return Core::BoundedText("Invalid mainView.cameraPose");
        }
        if (requests.cameraEntityId && requests.cameraEntityId->empty())
        {
            return Core::BoundedText("Empty mainView.cameraEntityId");
        }
        return std::nullopt;
    }

    /// @brief 校验物理字段, 派生垂直视场和可用于 GPU 的预曝光.
    static std::variant<PhysicalCameraEvaluation, Core::BoundedText>
    EvaluatePhysicalCamera(const PhysicalCameraRequest &camera) noexcept
    {
        using Field = std::pair<std::string_view, double>;
        const std::array positive{
            Field{"fNumber", camera.fNumber},
            Field{"shutterSeconds", camera.shutterSeconds},
            Field{"iso", camera.iso},
            Field{"sensorHeightMeters", camera.sensorHeightMeters},
            Field{"navigationFocalLengthMeters", camera.navigationFocalLengthMeters},
            Field{"focusDistanceMeters", camera.focusDistanceMeters}};
        for (const auto &[field, value] : positive)
        {
            if (!(std::isfinite(value) && value > 0.0))
            {
                Core::BoundedText error("mainView.requested.physicalCamera.");
                error.Append(field);
                error.Append(" requires a finite positive value");
                return error;
            }
        }
        if (!std::isfinite(camera.exposureCompensationEv))
        {
            return Core::BoundedText("mainView.requested.physicalCamera.exposureCompensationEv requires a finite value");
        }

        // 先缩放两项长度, 保留 atan2 的比值, 避免中间的两倍焦距溢出.
        const double lensScale = std::max(camera.sensorHeightMeters, camera.navigationFocalLengthMeters);
        const double yfov = 2.0 * std::atan2(camera.sensorHeightMeters / lensScale,
                                            2.0 * (camera.navigationFocalLengthMeters / lensScale));
        if (!(yfov > 0.0 && yfov < std::numbers::pi))
        {
            return Core::BoundedText("mainView.requested.physicalCamera navigation lens yields an invalid vertical FOV");
        }

        // EV100 保持未补偿的名义值. 倍率在对数域应用补偿及 1.2 标定, 避免先计算 N^2/t 溢出.
        // 转成 GPU float 前拒绝非正规正值及溢出, 下游直接复制这一份 FP32 倍率.
        const double ev100 = 2.0 * std::log2(camera.fNumber) - std::log2(camera.shutterSeconds) +
                             std::log2(100.0) - std::log2(camera.iso);
        const double preExposure = std::exp2(camera.exposureCompensationEv - ev100 - std::log2(1.2));
        if (!(preExposure >= std::numeric_limits<float>::min() && preExposure <= std::numeric_limits<float>::max()))
        {
            return Core::BoundedText("mainView.requested.physicalCamera preExposure exceeds the normal FP32 range");
        }
        return PhysicalCameraEvaluation{yfov, {ev100, static_cast<float>(preExposure)}};
    }

    // 用预算的除法上界校验尺寸, 再计算紧密 RGBA8 字节数.
    std::size_t DiagnosticPixelBytes(ViewExtent extent) noexcept
    {
        if (extent.width == 0 || extent.height == 0 ||
            extent.height > DiagnosticUploadBudget / PixelBytes / extent.width)
        {
            return 0;
        }
        return static_cast<std::size_t>(extent.width) * extent.height * PixelBytes;
    }

    std::optional<std::array<double, 2>> ViewImageLayout::ImageUv(double x, double y) const noexcept
    {
        // 使用连续像素坐标和半开边界, 不在此叠加 DPI, 渲染比例或第二次 Y 翻转.
        x -= rect.x;
        y -= rect.y;
        if (!(x >= 0 && x < rect.extent.width && y >= 0 && y < rect.extent.height))
        {
            return std::nullopt;
        }
        return std::array{x / rect.extent.width, y / rect.extent.height};
    }

    // 只分配逻辑身份与能力上限, View 不持有 Device 或原生分配权.
    std::optional<View> View::Create(std::uint32_t maxTextureSize) noexcept
    {
        if (!Core::AdvanceGeneration(LastViewIdentity))
        {
            return std::nullopt;
        }
        return View({0, LastViewIdentity}, maxTextureSize);
    }

    // 固定缺省满足求值前提, 新建 View 与读取旧 v1 文档使用同一组参数.
    View::View(ViewId id, std::uint32_t maxTextureSize) noexcept
        : m_Id(id), m_MaxTextureSize(maxTextureSize),
          m_Physical(std::get<PhysicalCameraEvaluation>(EvaluatePhysicalCamera(m_Document.physicalCamera)))
    {
    }

    Asset::ModelPerspective View::NavigationCameraProjection() const noexcept
    {
        auto projection = NavigationProjection;
        projection.yfov = m_Physical.navigationYfov;
        return projection;
    }

    CameraLens View::ResolveLens(const Scene::Camera *sceneProjection) const noexcept
    {
        const auto &request = m_Document.physicalCamera;
        CameraLens lens{request.fNumber, request.sensorHeightMeters, request.focusDistanceMeters, {}, {}};
        if (!sceneProjection)
        {
            lens.yfov = m_Physical.navigationYfov;
            lens.focalLengthMeters = request.navigationFocalLengthMeters;
        }
        else if (const auto *perspective = std::get_if<Asset::ModelPerspective>(sceneProjection))
        {
            lens.yfov = perspective->yfov;
            // 源投影继续作为权威. 等效焦距只在可表示为正有限长度时交付.
            const double focalLength = request.sensorHeightMeters * (0.5 / std::tan(perspective->yfov * 0.5));
            if (std::isfinite(focalLength) && focalLength > 0.0)
            {
                lens.focalLengthMeters = focalLength;
            }
        }
        // 正交没有透视视场或等效焦距, 光圈, 传感器和对焦请求仍属于这个 View.
        return lens;
    }

    ViewSettings View::Settings() const noexcept
    {
        ViewSettings snapshot{.view = m_Id, .requestedScale = m_Document.renderScale, .reason = m_Reason,
                              .requestRevision = m_RequestRevision, .preview = m_Preview,
                              .requestedAa = m_Document.antiAliasing};
        if (m_Accepted)
        {
            snapshot.effective = EffectiveViewport{m_EffectiveScale, m_Accepted->layout};
        }
        return snapshot;
    }

    // 模式是会话请求. 保留旧颜色和场景记录, 直到 Publish 收到与新模式匹配的候选.
    void View::RequestPreview(PreviewMode mode) noexcept
    {
        assert(mode <= PreviewMode::PhysicalLighting);
        if (m_Preview != mode)
        {
            m_Preview = mode;
            m_Reason = ViewSettingReason::SubmissionPending;
            m_OpaquePreparationReported = false;
        }
    }

    std::optional<Core::BoundedText> View::RequestPhysicalLighting(ViewId view) noexcept
    {
        // 阴影诊断切换可能耗尽请求代. 先完成唯一可失败的步骤, 保留灯组质量设置.
        if (auto error = SetShadowDiagnostic(view, {}))
        {
            return error;
        }
        RequestPreview(PreviewMode::PhysicalLighting);
        return std::nullopt;
    }

    bool View::RequestOpaquePath(OpaquePath path) noexcept
    {
        if (!ValidOpaquePath(path))
        {
            return false;
        }
        if (m_Document.opaquePath != path)
        {
            if (!Core::AdvanceGeneration(m_DocumentRevision))
            {
                return false;
            }
            m_Document.opaquePath = path;
            OpaquePathChanged();
        }
        return true;
    }

    // 新意图留待正常渲染确认. 原颜色与相机继续对应其实际提交.
    void View::OpaquePathChanged() noexcept
    {
        m_Reason = ViewSettingReason::SubmissionPending;
        m_OpaqueReason = OpaqueSettings(m_PlanScene).effective == RequestedOpaquePath()
            ? ViewSettingReason::None : ViewSettingReason::SubmissionPending;
        m_OpaquePreparationReported = false;
        m_OpaqueDetail.reset();
        m_OpaqueRejection.reset();
    }

    void View::ObserveScene(Scene::SceneId scene) noexcept
    {
        if (m_PlanScene != scene)
        {
            // 新 Scene 从待定路径开始. 旧普通回执与反射对继续归原 Scene, 直到下一次普通接受.
            m_PlanScene = scene;
            m_OpaqueReason = ViewSettingReason::LayoutPending;
            m_OpaquePreparationReported = false;
            m_OpaqueDetail.reset();
            m_OpaqueRejection.reset();
        }
    }

    void View::BeginScenePreparation(Scene::SceneId scene) noexcept
    {
        ObserveScene(scene);
        // 同一 Scene 的路径拒绝仍可供重选. 若本轮再次命中该拒绝, CanSwitchOpaquePath 会重新报告原因.
        m_OpaquePreparationReported = false;
    }

    OpaquePathSettings View::OpaqueSettings(Scene::SceneId scene) const noexcept
    {
        if (scene != m_PlanScene)
        {
            return {RequestedOpaquePath(), {}, ViewSettingReason::LayoutPending, false, nullptr};
        }
        const auto *accepted = FindAcceptedOpaquePlan(scene);
        // 报告失效和正文存储释放可以发生在不同时间. 只有仍有效的报告才能借出正文.
        return {RequestedOpaquePath(), accepted ? std::optional{accepted->key.path} : std::nullopt,
                m_OpaqueReason, m_OpaquePreparationReported,
                m_OpaquePreparationReported && m_OpaqueDetail ? &*m_OpaqueDetail : nullptr};
    }

    // 生产回执按原 Scene 查询, 独立于活动路径的作用域.
    const View::AcceptedOpaquePlan *View::FindAcceptedOpaquePlan(Scene::SceneId scene) const noexcept
    {
        return m_AcceptedOpaquePlan && m_AcceptedOpaquePlan->key.inputs.scene == scene ?
            &*m_AcceptedOpaquePlan : nullptr;
    }

    std::optional<RenderedAmbientOcclusion> View::LastRenderedAmbientOcclusion(Scene::SceneId scene) const noexcept
    {
        if (const auto *accepted = FindAcceptedOpaquePlan(scene))
        {
            return RenderedAmbientOcclusion{accepted->ambientOcclusion, accepted->shadowHistory.submission};
        }
        return std::nullopt;
    }

    std::optional<RenderedContactShadows> View::LastRenderedContactShadows(Scene::SceneId scene) const noexcept
    {
        if (const auto *accepted = FindAcceptedOpaquePlan(scene))
        {
            return accepted->contactShadows;
        }
        return std::nullopt;
    }

    const ReflectionReceipt *View::LastReflections(Scene::SceneId scene, std::uint64_t &ticket) const noexcept
    {
        if (const auto *accepted = FindAcceptedOpaquePlan(scene))
        {
            ticket = accepted->shadowHistory.submission;
            return &accepted->reflections;
        }
        return nullptr;
    }

    const RenderedHeightFog *View::LastHeightFog(Scene::SceneId scene) const noexcept
    {
        return m_RenderedHeightFog && m_RenderedHeightFog->scene == scene ? &*m_RenderedHeightFog : nullptr;
    }

    const RenderedBloom *View::LastBloom(Scene::SceneId scene) const noexcept
    {
        return m_RenderedBloom && m_RenderedBloom->scene == scene ? &*m_RenderedBloom : nullptr;
    }

    void View::ReportOpaquePreparation(Scene::SceneId scene, std::uint64_t revision,
        ViewSettingReason reason, const Core::BoundedText *detail) noexcept
    {
        if (scene == m_PlanScene && revision == m_DocumentRevision)
        {
            m_OpaqueReason = reason;
            m_OpaquePreparationReported = true;
            m_OpaqueDetail = detail ? std::optional{*detail} : std::nullopt;
        }
    }

    void View::RejectOpaqueSubmission(const PreparedViewOutput &candidate, ViewSettingReason reason,
        const Core::BoundedText *detail) noexcept
    {
        if (!candidate.m_OpaquePlan || candidate.IsRetained())
        {
            return;
        }
        const auto &scene = *candidate.m_Output->scene;
        if (scene.scene != m_PlanScene || scene.documentRevision != m_DocumentRevision ||
            candidate.m_CameraRevision != m_CameraRevision || scene.opaquePath != RequestedOpaquePath())
        {
            return;
        }
        ReportOpaquePreparation(scene.scene, scene.documentRevision, reason, detail);
        if (OpaqueSettings(scene.scene).effective != scene.opaquePath)
        {
            m_OpaqueRejection = OpaqueRejection{
                {scene.scene, scene.contentRevision, scene.documentRevision, candidate.m_CameraRevision,
                 scene.camera.sceneCameraRevision, {scene.renderLayout, candidate.m_Output->layout}, scene.mode,
                 scene.shadowRequestRevision, scene.shaderGeneration}, reason, m_OpaqueDetail};
        }
    }

    bool View::CanSwitchOpaquePath(const PreparedView &prepared, std::uint64_t shaderGeneration) noexcept
    {
        if (!m_OpaqueRejection)
        {
            return true;
        }
        const OpaqueAttempt current{prepared.scene.scene, prepared.scene.contentRevision, prepared.documentRevision,
            prepared.cameraRevision, prepared.camera->sceneCameraRevision, prepared.layouts, prepared.preview,
            prepared.shadowStatistics.requestRevision, shaderGeneration};
        // 相机或计划输入更新后允许重试. 等待期间旧策略取得的新票据仍属于旧策略, 不会解除拒绝.
        if (current != m_OpaqueRejection->input)
        {
            m_OpaqueRejection.reset();
            return true;
        }
        const auto &rejection = *m_OpaqueRejection;
        ReportOpaquePreparation(current.scene, current.documentRevision, rejection.reason,
                                rejection.detail ? &*rejection.detail : nullptr);
        return false;
    }

    bool View::RequestCameraCut(ViewId view) noexcept
    {
        if (view != m_Id || !Core::AdvanceGeneration(m_CameraRevision))
        {
            return false;
        }
        // cut 是相机代的一种更新, 因而在相机代能前进时没有独立的回绕风险.
        ++m_CameraCutRevision;
        m_OpaquePreparationReported = false;
        m_Reason = ViewSettingReason::SubmissionPending;
        return true;
    }

    std::optional<Core::BoundedText> View::RequestShadows(ViewId view, ShadowSettings settings) noexcept
    {
        if (view != m_Id)
        {
            return Core::BoundedText("Shadow planning requires the active View identity");
        }
        if (auto error = ValidateShadowSettings(settings))
        {
            return error;
        }
        // 直接请求只更新固定大小的值, 无需复制可能分配的相机 ID.
        if (settings != m_Document.shadows)
        {
            constexpr auto Max = std::numeric_limits<std::uint64_t>::max();
            if (m_DocumentRevision == Max || m_ShadowRequestRevision == Max)
            {
                return Core::BoundedText("View or shadow request revision exhausted");
            }
            ++m_DocumentRevision;
            ApplyShadowChange(settings, false);
        }
        return std::nullopt;
    }

    void View::ApplyShadowChange(const ShadowSettings &settings, bool clearDiagnostic) noexcept
    {
        // 普通设置和诊断共同决定下一次着色分支. 同次安装只发布一个终态, 已接受颜色保留原代.
        ++m_ShadowRequestRevision;
        m_OpaquePreparationReported = false;
        if (clearDiagnostic)
        {
            m_ShadowDiagnostic = {};
        }
        if (!settings.enabled)
        {
            // 这里只撤下 View 的复用引用. 在途读取由原提交保活, 其它配置变化留给准备阶段逐层匹配.
            m_ShadowDepth.reset();
        }
        m_Document.shadows = settings;
        m_Reason = ViewSettingReason::SubmissionPending;
    }

    std::optional<Core::BoundedText> View::RequestCascadePreview(ViewId view, bool enabled) noexcept
    {
        return SetShadowDiagnostic(view, enabled ? ShadowDiagnostic{CascadeDiagnostic{}} : ShadowDiagnostic{});
    }

    std::optional<Core::BoundedText> View::RequestShadowDiagnostic(ViewId view, const Scene::Scene &scene,
                                                                  ShadowDiagnostic diagnostic) noexcept
    {
        if (const auto *local = std::get_if<LocalShadowSelection>(&diagnostic))
        {
            const auto entity = scene.Get(local->light);
            if (!entity || !entity->record.properties.light || entity->record.properties.light->type != local->kind ||
                (local->kind != Asset::ModelLightKind::Spot && local->kind != Asset::ModelLightKind::Point))
            {
                return Core::BoundedText("Shadow diagnostic requires a current spot or point light");
            }
        }
        return SetShadowDiagnostic(view, diagnostic);
    }

    std::optional<Core::BoundedText> View::SetShadowDiagnostic(ViewId view, ShadowDiagnostic diagnostic) noexcept
    {
        if (view != m_Id)
        {
            return Core::BoundedText("Shadow diagnostic requires the active View identity");
        }
        if (diagnostic != m_ShadowDiagnostic)
        {
            if (!Core::AdvanceGeneration(m_ShadowRequestRevision))
            {
                return Core::BoundedText("Shadow request revision exhausted");
            }
            m_ShadowDiagnostic = diagnostic;
            m_OpaquePreparationReported = false;
        }
        return std::nullopt;
    }

    bool ShadowDepthSet::Matches(ViewId owner, Scene::SceneId current, const ShadowPlan &plan,
                                 std::span<const ShadowLightPlan> required) const noexcept
    {
        if (view != owner || scene != current || edge != plan.edge || groups != required.size())
        {
            return false;
        }
        // index 是本数组的物理层. 每层保存的逻辑地址和内容代仍可因预算及场景编辑而改变.
        std::size_t index = 0;
        for (const auto &group : required)
        {
            for (const auto &region : group.Regions())
            {
                if (index == count || layers[index].light != group.light || layers[index].region != region)
                {
                    return false;
                }
                ++index;
            }
        }
        return index == count;
    }

    void View::AcceptShadowDepth(ShadowDepthSet depth, std::uint64_t ticket) noexcept
    {
        // 调用方已发布本 View 的受光或诊断颜色. 数组出口与实际消费对应同一次正常接受.
        const auto *scene = AcceptedScenePreview();
        if (!m_Document.shadows.enabled || !scene || depth.view != m_Id || scene->scene != depth.scene ||
            scene->submission != ticket || scene->shadowRequestRevision != m_ShadowRequestRevision ||
            !scene->shadows || scene->shadows->layers != depth.count || scene->shadows->edge != depth.edge ||
            depth.retained.Usage() != ExportUsage::ShaderRead || !depth.retained.Accepted(ticket))
        {
            return;
        }
        m_ShadowDepth = std::move(depth);
    }

    std::optional<Core::BoundedText> View::RequestRenderScale(ViewId view, float scale) noexcept
    {
        if (view != m_Id || !(scale >= MinRenderScale && scale <= MaxRenderScale))
        {
            return Core::BoundedText("Render scale requires the active View and a finite value in [0.5, 1.0]");
        }
        if (scale != m_Document.renderScale)
        {
            // 每次实际变化分配请求代, 使回到同一比例也无法接受早先准备的候选.
            if (m_RequestRevision == std::numeric_limits<std::uint64_t>::max() ||
                !Core::AdvanceGeneration(m_DocumentRevision))
            {
                return Core::BoundedText("View request revision exhausted");
            }
            ApplyRenderScale(scale);
        }
        return std::nullopt;
    }

    ViewDocumentUpdate::ViewDocumentUpdate(ViewId view, std::uint64_t revision, std::uint64_t shadowRevision,
                                           ViewDocumentRequests value, PhysicalCameraEvaluation physical,
                                           bool cameraChanged, bool cameraCut, bool clearDiagnostic) noexcept
        : m_View(view), m_Revision(revision), m_ShadowRevision(shadowRevision), m_Value(std::move(value)),
          m_Physical(physical), m_CameraChanged(cameraChanged), m_CameraCut(cameraCut),
          m_ClearDiagnostic(clearDiagnostic)
    {
    }

    std::optional<Core::BoundedText> View::ValidateDocumentRequests(const ViewDocumentRequests &requests) noexcept
    {
        if (auto failure = ValidateDocumentFields(requests))
        {
            return failure;
        }
        const auto result = EvaluatePhysicalCamera(requests.physicalCamera);
        if (const auto *failure = std::get_if<Core::BoundedText>(&result))
        {
            return *failure;
        }
        return std::nullopt;
    }

    std::variant<ViewDocumentUpdate, Core::BoundedText>
    View::PrepareDocumentUpdate(ViewId view, ViewDocumentRequests requests, bool cameraCut,
                                bool exitShadowDiagnostic) const noexcept
    {
        if (view != m_Id)
        {
            return Core::BoundedText("Document update targets an expired View");
        }
        if (auto failure = ValidateDocumentFields(requests))
        {
            return *failure;
        }
        // 规范化可为零的字段, 使持久快照和 LUT 查找共享同一组语义值.
        auto &grading = requests.colorGrading;
        grading.temperature += 0.0;
        grading.tint += 0.0;
        grading.saturation += 0.0;
        auto physical = m_Physical;
        if (requests.physicalCamera != m_Document.physicalCamera)
        {
            const auto result = EvaluatePhysicalCamera(requests.physicalCamera);
            if (const auto *failure = std::get_if<Core::BoundedText>(&result))
            {
                return *failure;
            }
            physical = std::get<PhysicalCameraEvaluation>(result);
        }
        constexpr auto Max = std::numeric_limits<std::uint64_t>::max();
        // 位姿和相机来源都参与相机代. 镜头参数只有改变当前导航视场时才影响这个代号.
        const bool cameraChanged = requests.cameraPose != m_Document.cameraPose ||
            requests.cameraEntityId != m_Document.cameraEntityId ||
            (!requests.cameraEntityId && physical.navigationYfov != m_Physical.navigationYfov);
        if ((requests != m_Document && m_DocumentRevision == Max) ||
            (requests.renderScale != m_Document.renderScale && m_RequestRevision == Max) ||
            (cameraChanged && m_CameraRevision == Max))
        {
            return Core::BoundedText("View document revision exhausted");
        }
        // 打开场景时普通设置与诊断一起切换. 即使两项都有变化, 也只有一个新状态需要发布.
        const bool clearDiagnostic =
            exitShadowDiagnostic && !std::holds_alternative<std::monostate>(m_ShadowDiagnostic);
        if ((clearDiagnostic || requests.shadows != m_Document.shadows) && m_ShadowRequestRevision == Max)
        {
            return Core::BoundedText("Shadow request revision exhausted");
        }
        return ViewDocumentUpdate(m_Id, m_DocumentRevision, m_ShadowRequestRevision, std::move(requests),
                                  physical, cameraChanged, cameraCut, clearDiagnostic);
    }

    void View::PublishDocumentUpdate(ViewDocumentUpdate &&update) noexcept
    {
        // 同一 owner 线程在预检后发布已拥有的值, 这里不再做可失败的物理求值或分配.
        assert(update.m_View == m_Id && update.m_Revision == m_DocumentRevision &&
               update.m_ShadowRevision == m_ShadowRequestRevision);
        // ApplyShadowChange 会先写入普通设置, 须在此之前判定文档净变化, 避免漏掉只改阴影的一笔.
        // 同值重开也可能退出旧诊断, 此时只推进阴影请求代.
        const bool documentChanged = m_Document != update.m_Value;
        if (m_Document.shadows != update.m_Value.shadows || update.m_ClearDiagnostic)
        {
            ApplyShadowChange(update.m_Value.shadows, update.m_ClearDiagnostic);
        }
        if (documentChanged)
        {
            ++m_DocumentRevision;
            // 即使路径枚举不变, 新画质或相机也可能改变本路需要的程序. 旧准备报告只属于原请求.
            m_OpaquePreparationReported = false;
            if (update.m_CameraChanged)
            {
                ++m_CameraRevision;
                if (update.m_CameraCut)
                {
                    // 跳转代只随相机代增长, 已由同一次预检保证容量.
                    ++m_CameraCutRevision;
                }
            }
            // 画质改动使用文档代, 使同尺寸的旧场景候选不能通过 Publish.
            if (m_Document.physicalCamera != update.m_Value.physicalCamera ||
                m_Document.antiAliasing != update.m_Value.antiAliasing ||
                m_Document.dispersionQuality != update.m_Value.dispersionQuality ||
                m_Document.ambientOcclusion != update.m_Value.ambientOcclusion ||
                m_Document.contactShadows != update.m_Value.contactShadows ||
                m_Document.screenSpaceReflections != update.m_Value.screenSpaceReflections ||
                m_Document.heightFog != update.m_Value.heightFog ||
                m_Document.depthOfField != update.m_Value.depthOfField ||
                m_Document.bloom != update.m_Value.bloom ||
                m_Document.colorGrading != update.m_Value.colorGrading)
            {
                m_Reason = ViewSettingReason::SubmissionPending;
            }
            if (m_Document.opaquePath != update.m_Value.opaquePath)
            {
                m_Document.opaquePath = update.m_Value.opaquePath;
                OpaquePathChanged();
            }
            if (m_Document.cameraEntityId != update.m_Value.cameraEntityId)
            {
                m_Reason = ViewSettingReason::LayoutPending;
            }
            if (m_Document.renderScale != update.m_Value.renderScale)
            {
                ApplyRenderScale(update.m_Value.renderScale);
            }
            m_Document = std::move(update.m_Value);
            m_Physical = update.m_Physical;
        }
    }

    /// @brief 版号已经预留. 只更新比例使用的布局代, 保留最后被接受的输出.
    void View::ApplyRenderScale(float scale) noexcept
    {
        ++m_RequestRevision;
        m_OpaquePreparationReported = false;
        m_Document.renderScale = scale;
        m_Reason = ViewSettingReason::LayoutPending;
    }

    // 旧图只在最近的物理状态仍可接入时交给安全 UI. 快照独立持有该颜色代, 即使布局已经改变.
    PreparedViewOutput View::LastAcceptedOutput(ViewSettingReason reason) const noexcept
    {
        PreparedViewOutput outputs;
        if (m_Accepted && m_Accepted->HasReadableColor())
        {
            outputs.m_Output = m_Accepted;
        }
        outputs.m_Retained = true;
        outputs.m_Scale = m_EffectiveScale;
        outputs.m_UnavailableReason = reason;
        return outputs;
    }

    const RenderedScene *View::AcceptedScenePreview() const noexcept
    {
        return m_Accepted && m_Accepted->scene ? &*m_Accepted->scene : nullptr;
    }

    const RenderedScene *View::CurrentScenePreview(const Scene::Scene &scene) const noexcept
    {
        // 只有视口交付就绪时, 这份回执才可作为当前画面展示.
        return m_Reason == ViewSettingReason::None ? MatchingScenePreview(scene) : nullptr;
    }

    const EffectShaderFailures *View::EffectFailures(const Scene::Scene &scene) const noexcept
    {
        // 没有失败时不必解析场景相机. 有失败时使用与当前画面相同的身份检查, 允许暂时没有帧槽.
        const auto *accepted = AcceptedScenePreview();
        if (!accepted || !accepted->shaderFailures.Any())
        {
            return nullptr;
        }
        return MatchingScenePreview(scene) ? &accepted->shaderFailures : nullptr;
    }

    // 文档代覆盖导航位姿和相机选择. 实体相机还会随场景编辑变化, 需核对实体身份及相机代.
    const RenderedScene *View::MatchingScenePreview(const Scene::Scene &scene) const noexcept
    {
        const auto *accepted = AcceptedScenePreview();
        const auto revisions = scene.Versions();
        if (!accepted || accepted->scene != scene.Id() ||
            accepted->contentRevision != revisions.renderContent ||
            accepted->documentRevision != m_DocumentRevision ||
            accepted->shadowRequestRevision != m_ShadowRequestRevision || accepted->mode != m_Preview ||
            accepted->camera.cutRevision != m_CameraCutRevision)
        {
            return nullptr;
        }
        if (!m_Document.cameraEntityId)
        {
            return accepted->camera.entity ? nullptr : accepted;
        }
        // 纯实体相机编辑只推进 Scene 相机代. 同名相机重建时还须匹配实体代.
        const auto camera = scene.FindCamera(*m_Document.cameraEntityId);
        return camera && accepted->camera.entity == camera->entity &&
            accepted->camera.sceneCameraRevision == revisions.camera ? accepted : nullptr;
    }

    // 槽忙时本轮 UI 不会呈现, 也没有新的路径准备结果. 下次可呈现的菜单仍需解释同一请求的失败.
    void View::Defer(ViewSettingReason reason) noexcept
    {
        m_Reason = reason;
        if (reason != ViewSettingReason::SlotPending)
        {
            m_OpaquePreparationReported = false;
        }
    }

    ViewSettingReason View::CheckViewport(const std::optional<ViewportRequest> &request, ViewportUse use) const noexcept
    {
        if (!request || request->view != m_Id || request->requestRevision != m_RequestRevision)
        {
            return ViewSettingReason::LayoutPending;
        }
        const auto extent = request->renderExtent;
        if (extent.width == 0 || extent.height == 0 ||
            request->outputExtent.width == 0 || request->outputExtent.height == 0)
        {
            return ViewSettingReason::InvalidExtent;
        }
        const auto output = request->outputExtent;
        if (extent.width > m_MaxTextureSize || extent.height > m_MaxTextureSize ||
            (use == ViewportUse::DisplayOutput && (output.width > m_MaxTextureSize || output.height > m_MaxTextureSize)))
        {
            return ViewSettingReason::TextureSizeLimit;
        }
        return ViewSettingReason::None;
    }

    // 准备只推进待确认状态. 已接受的画布, 有效图像和比例由正常提交单独确认.
    std::variant<PreparedViewOutput, Core::BoundedText> View::PrepareDiagnostic(const PreparedView &prepared,
                                                                          std::size_t remainingUploadBytes)
    {
        if (prepared.view != m_Id)
        {
            return PreparedViewOutput{};
        }
        if (prepared.requestRevision != m_RequestRevision || prepared.cameraRevision != m_CameraRevision)
        {
            return Unavailable(ViewSettingReason::LayoutPending);
        }
        if (prepared.reason != ViewSettingReason::None)
        {
            return Unavailable(prepared.reason);
        }
        PreparedViewOutput outputs;
        outputs.m_RequestRevision = prepared.requestRevision;
        outputs.m_CameraRevision = prepared.cameraRevision;
        outputs.m_Scale = m_Document.renderScale;
        const auto &layout = prepared.layouts.render;
        // 画布尺寸相同且有效矩形吻合时, 可以直接读取已接受的颜色代.
        // 当前图案只依赖布局. 纯相机位姿变化不改写像素, 也不发布场景渲染历史.
        if (m_Accepted && !m_Accepted->scene && m_Accepted->layout == layout)
        {
            outputs.m_Output = m_Accepted;
            if (m_Reason != ViewSettingReason::None || m_Document.renderScale != m_EffectiveScale)
            {
                m_Reason = ViewSettingReason::SubmissionPending;
            }
            return outputs;
        }
        const auto bytes = DiagnosticPixelBytes(layout.outputExtent);
        if (bytes == 0)
        {
            return Unavailable(ViewSettingReason::DiagnosticBudget);
        }
        // 保留无颜色结果供 Editor 解析占位. 未创建新纹理, 下次按届时布局重新判断额度.
        if (bytes > remainingUploadBytes)
        {
            return Unavailable(ViewSettingReason::UploadPending);
        }

        if (!Core::AdvanceGeneration(m_LastGeneration))
        {
            return Core::BoundedText("Viewport diagnostic generation exhausted");
        }
        outputs.m_Output = ViewOutput{m_Id, ViewOutputRole::DisplayColor, m_LastGeneration, layout, {}, {}};
        outputs.m_UploadBytes = bytes;
        m_Reason = ViewSettingReason::SubmissionPending;
        return outputs;
    }

    /// @brief 绘制快照及此次图实际选用的颜色家族共同解释 Inspector 的程序摘要.
    static RenderedLayerColors MakeRenderedLayerColors(RenderedLayerDraws draws,
                                                        const OpaqueProduction &programs) noexcept
    {
        return {std::move(draws), programs.clearcoatColor, programs.sheenColor, programs.sheenClearcoatColor,
            programs.anisotropyColor, programs.iridescenceColor, programs.iridescenceClearcoatColor,
            programs.forwardExtensionColor, programs.forwardColor, programs.deferredColor,
            programs.blendColor, programs.refractionColor, programs.volumeColor};
    }

    std::variant<PreparedViewOutput, Core::BoundedText> View::PreparePreview(
        const PreparedView &prepared, std::optional<Core::BoundedText> degradation,
        std::optional<RenderedEnvironment> environment, std::uint64_t shaderGeneration,
        const ShadowDepthSet *shadow, OpaqueProduction production, RenderedLayerDraws layerDraws,
        const PreparedShadowHistory &shadowHistory, PreviewCoverage coverage)
    {
        // 即使布局相同也分配独立场景代, 失败回退仍可只读上一代颜色及其相机记录.
        assert(prepared.camera && prepared.view == m_Id && prepared.reason == ViewSettingReason::None);
        if (!Core::AdvanceGeneration(m_LastGeneration))
        {
            return Core::BoundedText("Viewport scene output generation exhausted");
        }
        PreparedViewOutput outputs;
        outputs.m_RequestRevision = prepared.requestRevision;
        outputs.m_CameraRevision = prepared.cameraRevision;
        outputs.m_Scale = m_Document.renderScale;
        if (!shadow || !shadow->retained)
        {
            // 即使只有深度程序换代也应让旧组退出 View 记账. 旧图和槽各自保有原访问.
            m_ShadowDepth.reset();
        }
        // 已准入的诊断需要同次准备的深度组. 普通受光也可消费影图, 因此不能单凭深度存在判断模式.
        const bool diagnostic = prepared.previewShadow != nullptr;
        assert(!diagnostic || (shadow && prepared.shadows &&
            shadow->Matches(m_Id, prepared.scene.scene, *prepared.shadows, prepared.ShadowGroups(false))));
        const auto displayMode = diagnostic ? PreviewMode::BaseColor : prepared.preview;
        const auto *local = diagnostic ? std::get_if<LocalShadowSelection>(&prepared.shadowDiagnostic) : nullptr;
        // previewShadow 借自本轮准备槽. 颜色回执只复制所选灯的级联数或局部光身份, 供图例和命中判断使用.
        const auto cascades = diagnostic && !local ? prepared.previewShadow->regionCount : 0;
        std::optional<RenderedShadows> shadowWork;
        if (shadow)
        {
            shadowWork = RenderedShadows{shadow->filter, shadow->edge, shadow->groups, shadow->count,
                shadow->retained ? 0u : shadow->count, shadow->retained ? shadow->count : 0u,
                shadow->drawBatches, shadow->LogicalBytes(), diagnostic};
        }
        if (!diagnostic && IsLitPreview(prepared.preview))
        {
            outputs.m_OpaquePlan.emplace(PreparedViewOutput::OpaquePlan{
                prepared.HistoryInputs(), prepared.opaquePath, prepared.preview, environment, production,
                layerDraws ? layerDraws->dispersionQuality : std::nullopt});
            outputs.m_ShadowSource = prepared.shadowSource;
            outputs.m_ShadowHistory = shadowHistory;
        }
        // 将本轮策略, 曝光, 显示设置和程序代一起留在颜色候选. Publish 核对当前请求与提交回执后才更新历史.
        outputs.m_Output = ViewOutput{m_Id, ViewOutputRole::DisplayColor, m_LastGeneration, prepared.layouts.display, {},
            RenderedScene{prepared.scene.scene, prepared.scene.contentRevision, *prepared.camera, prepared.preview,
                          std::move(degradation), prepared.documentRevision, std::move(environment),
                          ResolveDisplaySettings(displayMode, prepared.requestedAa, prepared.requestedColorGrading),
                          prepared.layouts.render,
                          prepared.layouts.display.outputExtent, shaderGeneration, cascades,
                          prepared.shadowStatistics.requestRevision, local ? std::optional{*local} : std::nullopt,
                          0, shadowWork, prepared.opaquePath, 0,
                          MakeRenderedLayerColors(std::move(layerDraws), production)}};
        outputs.m_Output->scene->coverage = coverage;
        m_Reason = ViewSettingReason::SubmissionPending;
        return outputs;
    }

    const char *DescribeAmbientOcclusionReason(AmbientOcclusionReason reason) noexcept
    {
        using enum AmbientOcclusionReason;
        switch (reason)
        {
        case Disabled: return "Screen AO is disabled or has zero intensity";
        case NoConsumer: return "No opaque Physical Lighting environment consumer for screen AO";
        case FormatUnavailable: return "Screen AO requires renderable and readable R16F";
        case ProjectionRange: return "Screen AO projection exceeds the native parameter range";
        case AttachmentCapacity: return "Screen AO attachments exceed the View budget or device limits";
        case ShaderPending: return "Waiting for screen AO shader pipelines";
        case ShaderUnavailable: return "A screen AO surface, filter or lighting shader was rejected";
        case GraphStorage: return "Cannot reserve graph storage with screen AO";
        case GraphTransientCapacity: return "The graph's transient limit was reached with screen AO";
        case PoolCapacity: return "The graph pool's capacity was reached with screen AO";
        case PoolInFlight: return "Screen AO allocation is waiting for the graph pool's in-flight resources";
        case PoolRetained: return "Screen AO allocation is blocked by retained graph pool resources";
        case PoolRecording: return "Screen AO allocation is blocked by a graph pool reservation";
        case UploadPending: return "Screen AO upload capacity is still in flight";
        case UploadCapacity: return "Screen AO uploads exceed available capacity";
        case None: return "No matching screen AO result";
        }
        return "No matching screen AO result";
    }

    const char *DescribeReflectionCapacity(AmbientOcclusionReason reason) noexcept
    {
        using enum AmbientOcclusionReason;
        switch (reason)
        {
        case AttachmentCapacity: return "Reflection attachments exceed the View budget or device limits";
        case GraphStorage: return "Cannot reserve reflection graph storage";
        case GraphTransientCapacity: return "Reflection graph exceeds the transient budget";
        case PoolCapacity: return "Reflection allocation exceeds the graph pool capacity";
        case PoolInFlight: return "Reflection allocation is waiting for in-flight resources";
        case PoolRetained: return "Retained resources limit reflection allocation";
        case PoolRecording: return "A graph reservation limits reflection allocation";
        case UploadPending: return "Reflection upload space is still in flight";
        case UploadCapacity: return "Reflection uploads exceed available capacity";
        default: return "Reflection capacity unavailable";
        }
    }

    const char *DescribeContactShadowReason(ContactShadowReason reason) noexcept
    {
        using enum ContactShadowReason;
        switch (reason)
        {
        case None: return "Contact shadows are active";
        case Disabled: return "Contact shadows are off";
        case NoConsumer: return "Contact shadows require ordinary opaque lighting";
        case NoDirectionalGroup: return "Contact shadows require an admitted main directional shadow";
        case FormatUnavailable: return "The contact shadow image format is unavailable";
        case ProjectionRange: return "The contact shadow projection exceeds float range";
        case AttachmentCapacity: return "Contact shadows exceed the view attachment budget";
        case ShaderPending: return "Contact shadow pipelines are preparing";
        case ShaderUnavailable: return "A contact shadow shader is unavailable";
        case GraphStorage: return "Contact shadows exceed available graph storage";
        case GraphTransientCapacity: return "Contact shadows exceed the transient graph budget";
        case PoolCapacity: return "Contact shadows exceed the graph pool budget";
        case PoolInFlight: return "Contact shadow allocation is blocked by in-flight resources";
        case PoolRetained: return "Contact shadow allocation is blocked by retained resources";
        case PoolRecording: return "Contact shadow allocation is blocked by a recording reservation";
        case UploadPending: return "Contact shadow upload capacity is still in flight";
        case UploadCapacity: return "Contact shadow uploads exceed available capacity";
        }
        return "No matching contact shadow result";
    }

    void View::SetPreparedScreenEffects(PreparedViewOutput &candidate, AmbientOcclusionReceipt ao,
        ContactShadowReceipt contact, const OpaqueProduction *production, ReflectionReceipt reflection,
        const EffectShaderFailures &failures) const noexcept
    {
        assert(candidate.m_Output && candidate.m_Output->scene && !candidate.m_Retained);
        auto &scene = *candidate.m_Output->scene;
        scene.ambientOcclusion = std::move(ao);
        scene.contactShadows = std::move(contact);
        scene.reflections = reflection;
        scene.shaderFailures = failures;
        // 图重组可能已将屏幕效果换成容量旁路. 只为最终仍因程序拒绝的效果保留正文.
        if (scene.ambientOcclusion.reason != AmbientOcclusionReason::ShaderUnavailable)
        {
            scene.shaderFailures.ambientOcclusion.reset();
        }
        if (scene.contactShadows.reason != ContactShadowReason::ShaderUnavailable)
        {
            scene.shaderFailures.contactShadows.reset();
        }
        if (scene.reflections.state != ReflectionState::ShaderUnavailable)
        {
            scene.shaderFailures.reflections.reset();
        }
        if (production && candidate.m_OpaquePlan)
        {
            // 组图才决定实际屏幕颜色角色. 材质回执与合成兼容判断共用这一份最终摘要.
            candidate.m_OpaquePlan->production = *production;
            scene.layerColors = MakeRenderedLayerColors(std::move(scene.layerColors.plan), *production);
        }
    }

    PreparedViewOutput View::Unavailable(ViewSettingReason reason) noexcept
    {
        PreparedViewOutput outputs;
        outputs.m_UnavailableReason = m_Reason = reason;
        return outputs;
    }

    void View::SetPreparedHeightFog(PreparedViewOutput &candidate, HeightFogState state,
                                    const std::optional<HeightFogProduction> &production) const noexcept
    {
        assert(candidate.m_Output && candidate.m_Output->scene && !candidate.m_Retained);
        assert((state == HeightFogState::Analytic) == bool(production));
        candidate.m_Output->scene->heightFog = state;
        if (candidate.m_OpaquePlan)
        {
            candidate.m_OpaquePlan->heightFog = production;
        }
    }

    void View::SetPreparedDepthOfField(PreparedViewOutput &candidate, DepthOfFieldState state) const noexcept
    {
        assert(candidate.m_Output && candidate.m_Output->scene && !candidate.m_Retained);
        candidate.m_Output->scene->depthOfField = state;
    }

    void View::SetPreparedBloom(PreparedViewOutput &candidate, BloomReceipt bloom) const noexcept
    {
        assert(candidate.m_Output && candidate.m_Output->scene && !candidate.m_Retained);
        candidate.m_Output->scene->bloom = bloom;
    }

    // 一次填充当前新代的紧密像素. 声明图只借用该区段, 不转移 arena 所有权.
    bool PreparedViewOutput::PrepareUpload(Core::FrameArena &arena) noexcept
    {
        if (m_UploadBytes == 0)
        {
            return true;
        }
        auto pixels = arena.Allocate(m_UploadBytes, 1);
        if (pixels.empty())
        {
            return false;
        }
        // 四个象限用固定的 sRGB 编码字节. 单独的颜色可观测上下行序, 不依赖窗口底色.
        constexpr std::array<std::array<std::uint8_t, PixelBytes>, 4> Colors{{
            {180, 71, 53, 255}, {41, 109, 149, 255}, {55, 127, 82, 255}, {118, 75, 161, 255}}};
        constexpr std::array<std::uint8_t, PixelBytes> Background{28, 28, 28, 255};
        auto *pixel = pixels.data();
        const auto &[extent, rect] = m_Output->layout;
        for (std::uint32_t y = 0; y < extent.height; ++y)
        {
            const auto row = y < rect.y + rect.extent.height / 2 ? 0u : 2u;
            const bool insideY = y >= rect.y && y < rect.y + rect.extent.height;
            for (std::uint32_t x = 0; x < extent.width; ++x)
            {
                const bool inside = insideY && x >= rect.x && x < rect.x + rect.extent.width;
                const auto &color = inside ? Colors[row + (x >= rect.x + rect.extent.width / 2)] : Background;
                std::memcpy(pixel, color.data(), PixelBytes);
                pixel += PixelBytes;
            }
        }
        m_Pixels = pixels;
        return true;
    }

    // 新代只有描述和上传声明. 实际 UI 读取决定其活性, 执行时才物化.
    GraphResult<TextureId> PreparedViewOutput::Declare(RenderGraph &graph, std::vector<GraphUpload> &uploads) const
    {
        assert(m_Output);
        if (m_Output->retained)
        {
            return graph.ImportTexture(m_Output->retained, RHI::ResourceStates::ShaderResource);
        }
        if (m_Output->texture)
        {
            return graph.ImportTexture(m_Output->texture,
                {RHI::ResourceStates::ShaderResource, RHI::ResourceStates::ShaderResource, true});
        }
        assert(!m_Pixels.empty());
        const auto extent = m_Output->layout.outputExtent;
        const RHI::TextureDesc desc{.width = extent.width, .height = extent.height,
            .format = RHI::Format::SRGBA8_UNORM, .debugName = "Viewport diagnostic color",
            .initialState = RHI::ResourceStates::ShaderResource, .keepInitialState = true};
        auto texture = graph.CreateTexture(desc);
        if (const auto *error = std::get_if<GraphError>(&texture))
        {
            return *error;
        }
        auto written = AddTextureUpload(graph, std::get<TextureId>(texture), m_Pixels,
                                        extent.width * PixelBytes, uploads);
        if (const auto *error = std::get_if<GraphError>(&written))
        {
            return *error;
        }
        return std::get<GraphTextureWrite>(written).texture;
    }

    std::uint8_t View::NextTaaSample() const noexcept
    {
        return m_TaaHistory ? static_cast<std::uint8_t>((m_TaaHistory->receipt.sample + 1) % TaaSampleCount) : 0;
    }

    // 换入已接受的新代并释放旧代的 View 引用. 原有 UI 绑定由已提交的 RHI 包继续持有.
    bool View::Publish(PreparedViewOutput &&outputs, const RHI::TextureHandle &acceptedTexture,
                       const GraphRetainedResource &retained, std::uint64_t ticket, const ReflectionHistory *reflection,
                       const CompositeDepthInfo *compositeDepth, const TaaHistory *taa) noexcept
    {
        // 拒绝安全图旧快照和已被后继编辑取代的候选, 即使尺寸或比例碰巧相同也不重新确认.
        const auto *color = retained ? retained.Texture() : acceptedTexture.Get();
        auto *scene = outputs.m_Output && outputs.m_Output->scene ? &*outputs.m_Output->scene : nullptr;
        if (outputs.m_Retained || !color || !outputs.m_Output || outputs.m_Output->view != m_Id ||
            outputs.m_RequestRevision != m_RequestRevision || outputs.m_CameraRevision != m_CameraRevision ||
            (scene && (scene->mode != m_Preview || scene->shadowRequestRevision != m_ShadowRequestRevision ||
                scene->documentRevision != m_DocumentRevision || outputs.m_Output->generation != m_LastGeneration ||
                (m_PlanScene.IsValid() && scene->scene != m_PlanScene))))
        {
            return false;
        }
        // 等候另一条路径时仍可接受本轮重建的有效计划. 其资格来自同一场景的已接受路径.
        if (outputs.m_OpaquePlan && (!ticket || (scene->opaquePath != RequestedOpaquePath() &&
            OpaqueSettings(scene->scene).effective != scene->opaquePath)))
        {
            return false;
        }
        if (retained && (!retained.Accepted(ticket) || retained.Usage() != ExportUsage::ShaderRead ||
            color->GetDesc().width != outputs.m_Output->layout.outputExtent.width ||
            color->GetDesc().height != outputs.m_Output->layout.outputExtent.height))
        {
            return false;
        }
        // Primed 与 Traced 都要交付本帧出口, 只有 Traced 还须对上实际读取的旧票据.
        // 所有拒绝都先于 View 状态替换. 同一提交中的另一路可独立通过自己的检查.
        const bool expectsPair = scene && (scene->reflections.state == ReflectionState::Primed ||
                                            scene->reflections.state == ReflectionState::Traced);
        if (expectsPair != bool(reflection))
        {
            return false;
        }
        if (reflection && (!outputs.m_OpaquePlan || reflection->profile.inputs != outputs.m_OpaquePlan->inputs ||
            reflection->profile.path != scene->opaquePath ||
            reflection->profile.quality != scene->reflections.quality || reflection->shaderGeneration != scene->shaderGeneration ||
            reflection->camera != scene->camera ||
            (scene->reflections.state == ReflectionState::Traced && (!m_ReflectionHistory ||
                scene->reflections.predecessor != m_ReflectionHistory->submission ||
                reflection->profile != m_ReflectionHistory->profile)) ||
            !reflection->color.Accepted(ticket) || !reflection->depth.Accepted(ticket)))
        {
            return false;
        }
        // Runtime 已按图版本取齐三项出口. 此处在替换旧回执前核对共同票据及本路应接受的相位.
        const bool expectsTaa = scene && scene->display.antiAliasing == AntiAliasing::Taa;
        if (expectsTaa != bool(taa))
        {
            return false;
        }
        if (taa && (!outputs.m_OpaquePlan || taa->profile.inputs != outputs.m_OpaquePlan->inputs ||
            taa->profile.path != scene->opaquePath || taa->camera != scene->camera ||
            taa->shaderGeneration != scene->shaderGeneration || taa->receipt.sample != NextTaaSample() ||
            (taa->receipt.predecessor != 0 && (!m_TaaHistory ||
                taa->receipt.predecessor != m_TaaHistory->submission)) ||
            !taa->color.Accepted(ticket) || !taa->depth.Accepted(ticket) || !taa->validity.Accepted(ticket)))
        {
            return false;
        }
        if (scene)
        {
            if (outputs.m_OpaquePlan)
            {
                ObserveScene(scene->scene);
                const auto &shadows = outputs.m_ShadowHistory;
                // 阴影使用共用的前驱判断, 普通合成还需核对实际屏幕效果和透明后段程序及色散档位.
                if (m_AcceptedOpaquePlan &&
                    m_AcceptedOpaquePlan->shadowHistory.submission == shadows.compatiblePredecessor &&
                    m_AcceptedOpaquePlan->key == *outputs.m_OpaquePlan)
                {
                    scene->compatiblePredecessor = shadows.compatiblePredecessor;
                }
                m_AcceptedOpaquePlan = AcceptedOpaquePlan{std::move(*outputs.m_OpaquePlan),
                    {scene->camera, outputs.m_ShadowSource, shadows.sampling, ticket, shadows.hasReceiver},
                    scene->ambientOcclusion, {scene->contactShadows, ticket, scene->documentRevision}, scene->reflections};
                if (reflection)
                {
                    m_ReflectionHistory = *reflection;
                    m_ReflectionHistory->submission = ticket;
                }
                else
                {
                    m_ReflectionHistory.reset();
                }
                if (taa)
                {
                    m_TaaHistory = *taa;
                    m_TaaHistory->submission = ticket;
                    scene->taa = taa->receipt;
                }
                else
                {
                    m_TaaHistory.reset();
                }
                // 正常受光接受时一起替换参绘和跳过记录. 同场诊断保留原集及其票据, 供 Inspector 回看.
                m_LitLayerFrame = LitLayerFrame{scene->scene, scene->layerColors, ticket,
                    scene->opaquePath, scene->shaderGeneration};
                if (scene->mode == PreviewMode::PhysicalLighting)
                {
                    m_RenderedHeightFog = RenderedHeightFog{scene->scene, scene->heightFog, ticket};
                    m_RenderedBloom = RenderedBloom{scene->scene, scene->bloom, ticket};
                }
                if (scene->opaquePath == RequestedOpaquePath())
                {
                    m_OpaqueReason = ViewSettingReason::None;
                    m_OpaquePreparationReported = false;
                    m_OpaqueDetail.reset();
                    m_OpaqueRejection.reset();
                }
            }
            // 测试图恢复为空文档时只替换显示色, 不伪造一次新的场景渲染记录.
            scene->submission = ticket;
            if (compositeDepth)
            {
                scene->compositeDepth = *compositeDepth;
            }
            m_RenderedScene = outputs.m_Output->scene;
            // 实际显示的诊断可替换场景帧, 同场景的受光快照仍由原票据保有.
            if (m_LitLayerFrame && m_LitLayerFrame->scene != scene->scene)
            {
                m_LitLayerFrame.reset();
            }
            if (m_RenderedScene->directionalCascades != 0 || m_RenderedScene->localShadow)
            {
                m_LastShadowDiagnostic = RenderedShadowDiagnostic{m_RenderedScene->scene, m_ShadowDiagnostic, ticket};
            }
            else if (m_LastShadowDiagnostic && m_LastShadowDiagnostic->scene != m_RenderedScene->scene)
            {
                m_LastShadowDiagnostic.reset();
            }
        }
        outputs.m_Output->texture = retained ? RHI::TextureHandle{} : acceptedTexture;
        outputs.m_Output->retained = retained;
        m_Accepted = std::move(outputs.m_Output);
        m_EffectiveScale = outputs.m_Scale;
        m_Reason = ViewSettingReason::None;
        return true;
    }
}
