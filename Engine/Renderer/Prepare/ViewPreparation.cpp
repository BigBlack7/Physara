#include "ViewPreparation.hpp"

/// @file
/// @brief 以相机刚体轴和稳定有限投影准备主可见集, 采样偏移只改变渲染矩阵.
/// 布局和相机先确定稳定视锥, 再从同一 SceneFrame 选出主可见集. 阴影与可选的 Froxel 各用自己的范围和预算.

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <new>

#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "../Lighting/Froxel.hpp"
#include "../Lighting/PunctualLights.hpp"
#include "ViewFrustum.hpp"
#include "VolumeGeometry.hpp"

namespace Physara::Renderer
{
    using Detail::CullingPlane;
    using Detail::Outside;
    using Detail::PlaneTerms;
    using Detail::SupportPoint;

    /// @brief 成对保留正反投影, 解析逆式避免用通用 4x4 行列式放大近远范围的数值风险.
    struct ProjectionMatrices
    {
        glm::dmat4 clipFromView{0.0};
        glm::dmat4 viewFromClip{0.0};
    };

    /// @brief 已接受投影的派生尺度. aspect 用于留边, scaleX/scaleY 用于矩阵与裁剪面.
    struct ProjectionParameters
    {
        double aspect;
        double scaleX;
        double scaleY;
        double nearPlane;
        std::optional<double> farPlane;
        bool orthographic;
        bool fixedAspect; ///< 显式透视比例或正交画幅须分别在两张栅格留边; 自适应透视则共享显示投影.
    };

    /// @brief 从有效渲染像素换算的 NDC 参数, 将实际偏移与稳定裁剪上界分开保存.
    struct SamplingOffsets
    {
        glm::dvec2 jitter;
        glm::dvec2 sideLimit; ///< 展宽后的 NDC 侧面极值, 正负两侧共用.
    };

    /// @brief 相机数组为列主序的 CPU 值, 无第三方对象寿命依赖.
    static std::array<double, 16> MatrixValue(const glm::dmat4 &matrix) noexcept
    {
        std::array<double, 16> value;
        std::copy_n(glm::value_ptr(matrix), value.size(), value.begin());
        return value;
    }

    /// @brief 拒绝派生矩阵中的非有限分量; 投影参数的合法区间已由 Scene/View 入口检查.
    static bool FiniteMatrix(const glm::dmat4 &matrix) noexcept
    {
        return std::ranges::all_of(std::span(glm::value_ptr(matrix), 16),
                                   [](double value) { return std::isfinite(value); });
    }

    /// @brief 从已校验相机取得矩阵尺度. 画布只为未指定比例的透视提供宽高比.
    static ProjectionParameters Parameters(const Scene::Camera &projection, ViewExtent output) noexcept
    {
        if (const auto *camera = std::get_if<Asset::ModelPerspective>(&projection))
        {
            const auto aspect = camera->aspectRatio.value_or(static_cast<double>(output.width) / output.height);
            const auto scale = 1.0 / std::tan(camera->yfov * 0.5);
            return {aspect, scale / aspect, scale, camera->znear, camera->zfar, false, camera->aspectRatio.has_value()};
        }
        const auto &camera = std::get<Asset::ModelOrthographic>(projection);
        return {camera.xmag / camera.ymag, 1.0 / camera.xmag, 1.0 / camera.ymag, camera.znear, camera.zfar, true, true};
    }

    /// @brief 以限制轴居中保留比例. 非限制轴向下取整, 余下的奇数像素位于右或下.
    static std::optional<ViewImageLayout> FitImage(ViewExtent canvas, double aspect) noexcept
    {
        auto extent = canvas;
        const double canvasAspect = static_cast<double>(canvas.width) / canvas.height;
        if (aspect > canvasAspect)
        {
            extent.height = static_cast<std::uint32_t>(std::floor(canvas.width / aspect));
        }
        else if (aspect < canvasAspect)
        {
            extent.width = static_cast<std::uint32_t>(std::floor(canvas.height * aspect));
        }
        if (extent.width == 0 || extent.height == 0)
        {
            return std::nullopt;
        }
        return ViewImageLayout{canvas, {(canvas.width - extent.width) / 2, (canvas.height - extent.height) / 2,
                                        extent}};
    }

    /// @brief 两张画布沿同一相机的实际比例分别取样. 自适应透视的渲染画布填满.
    static std::optional<ViewLayouts> ImageLayouts(const ViewportRequest &request,
                                                   const ProjectionParameters &parameters) noexcept
    {
        const auto display = FitImage(request.outputExtent, parameters.aspect);
        const auto render = parameters.fixedAspect ? FitImage(request.renderExtent, parameters.aspect) :
            std::optional(ViewImageLayout{request.renderExtent, {0, 0, request.renderExtent}});
        return display && render ? std::optional(ViewLayouts{*render, *display}) : std::nullopt;
    }

    std::optional<ViewLayouts> ResolveViewLayouts(const Scene::Camera &projection,
                                                 const ViewportRequest &request) noexcept
    {
        if (!request.renderExtent.width || !request.renderExtent.height ||
            !request.outputExtent.width || !request.outputExtent.height)
        {
            return std::nullopt;
        }
        const auto parameters = Parameters(projection, request.outputExtent);
        return std::isfinite(parameters.aspect) && parameters.aspect > 0 ?
            ImageLayouts(request, parameters) : std::nullopt;
    }

    /// @brief 对矩形有效采样尺寸求 NDC 偏移和保守侧面范围, 下方像素对应 NDC 负 Y.
    static std::optional<SamplingOffsets> SampleOffsets(const CameraSampling &sampling, ViewExtent render) noexcept
    {
        SamplingOffsets offsets{};
        const std::array<double, 2> extent{static_cast<double>(render.width), static_cast<double>(render.height)};
        for (glm::length_t axis = 0; axis < 2; ++axis)
        {
            const auto i = static_cast<std::size_t>(axis);
            const auto displacement = sampling.jitterPixels[i];
            const auto limit = sampling.maxAbsJitterPixels[i];
            const auto filter = sampling.filterRadiusPixels[i];
            if (!std::isfinite(displacement) || !std::isfinite(limit) || !std::isfinite(filter) ||
                !(std::abs(displacement) <= limit) || filter < 0)
            {
                return std::nullopt;
            }
            offsets.jitter[axis] = (axis == 0 ? 2.0 : -2.0) * (displacement / extent[i]);
            offsets.sideLimit[axis] = 1.0 + 2.0 * (limit / extent[i] + filter / extent[i]);
            if (!std::isfinite(offsets.sideLimit[axis]))
            {
                return std::nullopt;
            }
        }
        return offsets;
    }

    /// @brief 构造右手系 Reverse-Z 投影. 透视 clip.w 为正向视深, 正交 clip.w 固定为 1.
    static ProjectionMatrices Project(const ProjectionParameters &parameters, std::optional<double> farPlane,
                                       const glm::dvec2 &jitter) noexcept
    {
        const double nearPlane = parameters.nearPlane;
        const double scaleX = parameters.scaleX;
        const double scaleY = parameters.scaleY;
        ProjectionMatrices matrices;
        auto &clip = matrices.clipFromView;
        auto &view = matrices.viewFromClip;
        clip[0][0] = scaleX;
        clip[1][1] = scaleY;
        view[0][0] = 1.0 / scaleX;
        view[1][1] = 1.0 / scaleY;
        view[3][0] = -jitter.x / scaleX;
        view[3][1] = -jitter.y / scaleY;
        if (parameters.orthographic)
        {
            const double span = *farPlane - nearPlane;
            clip[2][2] = 1.0 / span;
            clip[3] = {jitter.x, jitter.y, *farPlane / span, 1.0};
            view[2][2] = span;
            view[3][2] = -*farPlane;
            view[3][3] = 1.0;
        }
        else
        {
            // 令 d=-viewZ, 深度为 -depthScale + depthOffset/d; 无远面时退化为 near/d.
            const double depthScale = farPlane ? nearPlane / (*farPlane - nearPlane) : 0;
            const double depthOffset = nearPlane * (1.0 + depthScale);
            clip[2] = {-jitter.x, -jitter.y, depthScale, -1.0};
            clip[3][2] = depthOffset;
            view[2][3] = 1.0 / depthOffset;
            view[3][2] = -1.0;
            view[3][3] = depthScale / depthOffset;
        }
        return matrices;
    }

    /// @brief 有限相机沿用远面. 无限透视的稳定远面覆盖场景可绘范围的最远正向深度.
    static double CullingFar(const ProjectionParameters &parameters, const std::optional<Scene::Bounds> &bounds,
                             const glm::dvec3 &position, const glm::dvec3 &forward) noexcept
    {
        if (parameters.farPlane)
        {
            return *parameters.farPlane;
        }
        // 空场景仍须有严格大于 near 的有限裁剪区间, 渲染投影的无限远语义不受影响.
        double farPlane = 2 * parameters.nearPlane;
        if (bounds)
        {
            const auto terms = PlaneTerms(SupportPoint(*bounds, forward), position, forward);
            const double depth = terms.x + terms.y + terms.z;
            if (!std::isfinite(depth))
            {
                return depth;
            }
            farPlane = std::max(farPlane, depth);
        }
        return farPlane;
    }

    /// @brief 从投影尺度构造未抖动的视锥半空间. 侧面使用 profile 的最大采样范围.
    static std::array<CullingPlane, 6> Frustum(const CameraSnapshot &camera,
                                              const std::array<double, 2> &sideLimit) noexcept
    {
        const auto world = glm::make_mat4(camera.worldFromView.data());
        const glm::dvec3 right(world[0]);
        const glm::dvec3 up(world[1]);
        const glm::dvec3 forward(-world[2]);
        const double sx = camera.stableClipFromView[0];
        const double sy = camera.stableClipFromView[5];
        auto side = [&](const glm::dvec3 &axis, double scale, double limit) -> CullingPlane
        {
            if (camera.orthographic)
            {
                return {axis, limit / scale};
            }
            // 先归一系数, 避免投影尺度较大时方向长度溢出.
            const double largest = std::max(scale, limit);
            return {glm::normalize(axis * (scale / largest) + forward * (limit / largest)), 0};
        };
        return {side(right, sx, sideLimit[0]), side(-right, sx, sideLimit[0]),
                side(up, sy, sideLimit[1]), side(-up, sy, sideLimit[1]),
                CullingPlane{forward, -camera.nearPlane}, CullingPlane{-forward, camera.cullingFar}};
    }

    CameraProjection CameraSnapshot::UnjitteredRenderProjection() const noexcept
    {
        auto projection = CameraProjection{renderClipFromView, viewFromRenderClip};
        // Project 生成中心对称的镜头, 这两个 XY 项只含采样偏移. 透视用 -Z 产生 clip.w, 正交用常量 1.
        // 两种逆矩阵都在平移列消去偏移. 保留其余元素可直接解释本次 D32, 包括无限远透视.
        const auto jitterColumn = orthographic ? 12 : 8;
        projection.clipFromView[jitterColumn] = 0.0;
        projection.clipFromView[jitterColumn + 1] = 0.0;
        projection.viewFromClip[12] = 0.0;
        projection.viewFromClip[13] = 0.0;
        return projection;
    }

    std::optional<CameraRay> CameraSnapshot::RayAt(double u, double v) const noexcept
    {
        if (!(u >= 0 && u < 1 && v >= 0 && v < 1))
        {
            return std::nullopt;
        }
        const double x = (2 * u - 1) * viewFromStableClip[0];
        const double y = (1 - 2 * v) * viewFromStableClip[5];
        const auto basis = glm::make_mat4(worldFromView.data());
        glm::dvec3 origin(basis[3]);
        glm::dvec3 direction(-basis[2]);
        if (orthographic)
        {
            // 直接使用声明的近平面, 避免近远跨度大时相减丢失近面距离.
            origin = glm::dvec3(basis * glm::dvec4(x, y, -nearPlane, 1));
        }
        else
        {
            // 在视深 1 处取方向, 省去透视除法及两个世界位置相减.
            direction = glm::dmat3(basis) * glm::dvec3(x, y, -1);
        }
        const auto length = std::hypot(direction.x, direction.y, direction.z);
        if (!std::isfinite(length) || length <= 0 ||
            !std::isfinite(origin.x) || !std::isfinite(origin.y) || !std::isfinite(origin.z))
        {
            return std::nullopt;
        }
        return CameraRay{{origin.x, origin.y, origin.z}, {direction.x / length, direction.y / length,
                                                         direction.z / length}};
    }

    /// @brief 捕获刚体相机, 两份投影及 View 已求值的镜头/曝光. 仅接受正反矩阵都可表示的结果.
    static std::optional<CameraSnapshot> BuildCamera(const Scene::CameraState &input,
        const ProjectionParameters &parameters, const SceneFrame &frame, std::uint64_t cameraRevision,
        const CameraSampling &profile, const SamplingOffsets &sampling, const View &owner) noexcept
    {
        const auto &q = input.pose.rotation;
        auto world = glm::mat4_cast(glm::normalize(glm::dquat(q[3], q[0], q[1], q[2])));
        const auto position = glm::make_vec3(input.pose.translation.data());
        const double farPlane = CullingFar(parameters, frame.drawableBounds, position, glm::dvec3(-world[2]));
        if (!std::isfinite(farPlane) || farPlane <= parameters.nearPlane)
        {
            return std::nullopt;
        }
        auto view = glm::transpose(world);
        view[3] = glm::dvec4(-(glm::dmat3(view) * position), 1);
        world[3] = glm::dvec4(position, 1);
        const auto stable = Project(parameters, farPlane, glm::dvec2(0));
        const auto render = Project(parameters, parameters.farPlane, sampling.jitter);
        if (!FiniteMatrix(view) || !FiniteMatrix(stable.clipFromView) || !FiniteMatrix(stable.viewFromClip) ||
            !FiniteMatrix(render.clipFromView) || !FiniteMatrix(render.viewFromClip) ||
            stable.clipFromView[2][2] <= 0)
        {
            return std::nullopt;
        }
        // 曝光不参与几何矩阵或裁剪. 场景投影保留源 yfov, 有效显示焦距另由 View 反推.
        return CameraSnapshot{input.entity.scene.IsValid() ? std::optional(input.entity) : std::nullopt, cameraRevision,
            MatrixValue(world), MatrixValue(view), MatrixValue(stable.clipFromView), MatrixValue(stable.viewFromClip),
            MatrixValue(render.clipFromView), MatrixValue(render.viewFromClip), profile.jitterPixels,
            parameters.aspect, parameters.nearPlane, farPlane, parameters.farPlane, parameters.orthographic,
            owner.ResolveLens(input.entity.scene.IsValid() ? &input.projection : nullptr), owner.Exposure(),
            owner.CameraCutRevision()};
    }

    const std::variant<SceneFrame, Core::BoundedText> &SceneFramePreparation::Extract()
    {
        if (!m_Extracted)
        {
            m_Extracted.emplace(m_Storage.Prepare(m_Scene));
        }
        return *m_Extracted;
    }

    const SceneFrame *SceneFramePreparation::Result() const noexcept
    {
        return m_Extracted ? std::get_if<SceneFrame>(&*m_Extracted) : nullptr;
    }

    /// @brief 取冻结材质和实际实例的最大可能出口范围. 由已保留的入口图元调用.
    static std::optional<Detail::VolumeExitBounds> VolumeBounds(const SceneFrame &frame,
                                                               const PrimitiveRef &primitive) noexcept
    {
        const auto &material = primitive.materialOverride ? frame.materialOverrides[*primitive.materialOverride].values :
            frame.models[primitive.model]->materials[primitive.material];
        if (!(material.thicknessFactor > 0) || material.unlit || !frame.UsesThinTransmission(primitive))
        {
            return std::nullopt;
        }
        const auto &object = frame.objects[primitive.object];
        const auto transform = Detail::EncodeVolumeTransform(glm::dmat3(glm::make_mat4(object.worldFromLocal.data())));
        if (object.orientation == 0 || transform.CheckPath(material.thicknessFactor) != VolumeFallback::None)
        {
            return std::nullopt;
        }
        return Detail::VolumeExitBounds::FromEntrance(*primitive.bounds, transform, material.thicknessFactor);
    }

    // 普通准备和旧位姿的质量复算采用同一可见判据. 视锥与体积出口同时命中时只保留一条灯记录.
    static void CollectVisibleLights(const SceneFrame &frame, const CameraSnapshot &camera,
        std::span<const CullingPlane, 6> planes, const std::optional<Detail::VolumeExitBounds> &exits,
        std::vector<std::uint32_t> &lights)
    {
        const auto origin = glm::make_vec3(camera.worldFromView.data() + 12);
        for (std::uint32_t index = 0; index < frame.lights.size(); ++index)
        {
            const auto &light = frame.lights[index];
            if (light.visible && (!light.light.range || std::ranges::none_of(planes, [&](const auto &plane)
            {
                return Outside(plane, glm::make_vec3(light.position.data()), origin, *light.light.range);
            }) || (exits && exits->Reaches(light.position, *light.light.range))))
            {
                lights.push_back(index);
            }
        }
    }

    ViewHistoryInputs PreparedView::HistoryInputs() const noexcept
    {
        assert(camera);
        // 对角项是实际光栅的横纵尺度. 裁剪远面可随位姿变化, 此处只取参与深度编码的 renderFar.
        return {view, scene.scene, scene.contentRevision, layouts, camera->entity, camera->cutRevision,
                camera->renderClipFromView[0], camera->renderClipFromView[5], camera->nearPlane, camera->renderFar,
                camera->orthographic};
    }

    std::uint64_t PreparedView::CompatibleShadowPredecessor(
        const std::optional<ShadowHistorySampling> &sampling, bool hasReceiver) const noexcept
    try
    {
        if (!previousShadows)
        {
            return 0;
        }
        const auto &old = *previousShadows;
        const auto &previous = old.source;
        const bool samePolicy = previous.policy == shadowSource.policy ||
            (!previous.policy.settings.enabled && !shadowSource.policy.settings.enabled);
        // 两帧均无接收者时不需要试算. 同设置允许灯进出视锥, 采样状态变化时核对各帧实际准入.
        if ((!old.hasReceiver && !hasReceiver) || (samePolicy && old.sampling.has_value() == sampling.has_value()))
        {
            return old.submission;
        }
        const auto exitsOf = [](const ShadowHistorySource &source) -> std::optional<Detail::VolumeExitBounds>
        {
            if (source.volumeExits)
            {
                return Detail::VolumeExitBounds{source.volumeExits->minimum, source.volumeExits->maximum};
            }
            return std::nullopt;
        };
        const auto exits = exitsOf(shadowSource);
        const auto oldExits = exitsOf(previous);
        const bool sameReceiver = old.hasReceiver && hasReceiver && camera->worldFromView == old.camera.worldFromView &&
            camera->cullingFar == old.camera.cullingFar && shadowSource.sideLimit == previous.sideLimit &&
            exits == oldExits;
        // 同一接收位姿下先核对已交付的查询行. 行相同仍需检查投影和投射物, 这些数据由完整计划提供.
        if (sameReceiver && old.sampling != sampling)
        {
            return 0;
        }
        // 终点有接收者时沿用本轮实际计划, 试算上一套设置. 即使本轮没有影图, 旧设置也可能在此准入.
        if (hasReceiver && !SameShadowSamplingAt(scene, *camera, Frustum(*camera, shadowSource.sideLimit),
            shadowSource.sideLimit, lights, exits ? &*exits : nullptr, shadowSource.policy, previous.policy, shadows,
            sampling.has_value()))
        {
            return 0;
        }
        if (!old.hasReceiver || sameReceiver)
        {
            return old.submission;
        }
        // 起点按最近一次普通提交的接收范围重放两套设置, 检出只影响旧位姿的变化.
        const auto oldPlanes = Frustum(old.camera, previous.sideLimit);
        std::vector<std::uint32_t> oldLights;
        CollectVisibleLights(scene, old.camera, oldPlanes, oldExits, oldLights);
        return SameShadowSamplingAt(scene, old.camera, oldPlanes, previous.sideLimit, oldLights,
            oldExits ? &*oldExits : nullptr, previous.policy, shadowSource.policy, nullptr, old.sampling.has_value()) ?
            old.submission : 0;
    }
    catch (const std::bad_alloc &)
    {
        // 只读试算没有改写 View 的活动分配. 本路仍可用正式计划出图, 由下次成功提交重新提供前驱.
        return 0;
    }

    ViewWork::ViewWork() = default;
    ViewWork::~ViewWork() = default;

    PreparedView ViewWork::Prepare(SceneFrameStorage &sceneStorage, const Scene::Scene &scene, const View &view,
                                   const std::optional<ViewportRequest> &request, const CameraSampling &sampling,
                                    ViewportUse use, const ShadowPlanningLimits &shadowLimits,
                                    const FroxelRequest *froxelRequest)
    {
        SceneFramePreparation frame(sceneStorage, scene);
        return Prepare(frame, view, request, sampling, use, shadowLimits, false, froxelRequest);
    }

    const char *FroxelStatusName(FroxelStatus status) noexcept
    {
        switch (status)
        {
        case FroxelStatus::Ready: return "Ready";
        case FroxelStatus::ViewUnavailable: return "View unavailable";
        case FroxelStatus::InvalidGrid: return "Invalid grid";
        case FroxelStatus::UnrepresentableGrid: return "Grid cannot be represented";
        case FroxelStatus::HeaderCapacity: return "Header budget exceeded";
        case FroxelStatus::LightCapacity: return "Light row capacity exceeded";
        case FroxelStatus::StorageUnavailable: return "CPU storage unavailable";
        case FroxelStatus::NotRequested: return "Not requested";
        }
        return "Unknown";
    }

    // 无法准备画幅或相机时也按当前请求结算. 本槽撤下计划, View 放弃深度复用,
    // 摘要仍带本次请求代, 请求边长和过滤方式. 其它槽持有的计划继续服务原帧.
    ShadowPlanStatistics ViewWork::UnavailableShadows(const Scene::Scene &scene, const View &view,
                                                      const ShadowPlanningLimits &limits) noexcept
    {
        m_Shadows.reset();
        view.m_ShadowDepth.reset();
        return view.m_ShadowPlan.Unavailable(scene.Id(), scene.Versions(), view.RequestedShadows(),
                                             view.m_ShadowRequestRevision, limits).statistics;
    }

    // Halton(2,3) 用从 1 开始的索引. 返回以渲染像素中心为原点的光栅偏移.
    static double HaltonOffset(std::uint32_t index, std::uint32_t base) noexcept
    {
        double offset = -0.5;
        double place = 1.0;
        for (; index != 0; index /= base)
        {
            place /= base;
            offset += (index % base) * place;
        }
        return offset;
    }

    PreparedView ViewWork::Prepare(SceneFramePreparation &shared, const View &view,
                                   const std::optional<ViewportRequest> &request, const CameraSampling &sampling,
                                   ViewportUse use, const ShadowPlanningLimits &shadowLimits,
                                    bool requireShadowPreview, const FroxelRequest *froxelRequest)
    {
        m_Primitives.clear();
        m_Lights.clear();
        // 到这里就结束旧 Froxel 借用. 本轮稍后可能因布局失败提前返回, 也可能只要求完整灯表.
        m_Froxels.reset();
        const auto path = view.RequestedOpaquePath();
        const auto preview = view.Preview();
        const FroxelRequest defaultFroxels;
        const auto effective = view.OpaqueSettings(shared.Source().Id()).effective;
        // 选路在 Shader 准备后确定. 两个可能策略共用当前相机的一份 CPU 列表.
        const bool needsFroxels = UsesFroxelCandidates(path) || (effective && UsesFroxelCandidates(*effective));
        const bool automaticFroxels = !froxelRequest && needsFroxels && IsLitPreview(preview);
        const auto *listsRequest = automaticFroxels ? &defaultFroxels : froxelRequest;
        const auto &document = view.DocumentRequests();
        // 质量请求与文档代同轮封存, 即使这次布局或相机尚不能交付颜色.
        PreparedView result{.view = view.Id(), .requestRevision = request ? request->requestRevision : 0,
                            .cameraRevision = view.CameraRevision(), .documentRevision = view.DocumentRevision(),
                            .preview = preview, .opaquePath = path, .reason = view.CheckViewport(request, use),
                            .requestedDispersion = document.dispersionQuality,
                            .requestedAo = document.ambientOcclusion,
                            .requestedContactShadows = document.contactShadows,
                            .requestedReflections = document.screenSpaceReflections,
                            .requestedHeightFog = document.heightFog,
                            .requestedDepthOfField = document.depthOfField,
                            .requestedBloom = document.bloom,
                            .requestedColorGrading = document.colorGrading,
                            .shadowSource = {.policy = {view.RequestedShadows(), shadowLimits}},
                            .shadowDiagnostic = view.RequestedShadowDiagnostic(),
                            .froxelStatus = listsRequest ? FroxelStatus::ViewUnavailable : FroxelStatus::NotRequested};
        if (result.requestedReflections != ReflectionQuality::Off)
        {
            const auto scene = shared.Source().Id();
            const auto &history = view.LastReflectionHistory();
            if (history && history->profile.inputs.scene == scene)
            {
                result.reflectionHistory = history;
            }
            const auto ao = view.LastRenderedAmbientOcclusion(scene);
            const auto contact = view.LastRenderedContactShadows(scene);
            result.previousColorUsedAo = ao && ao->receipt.settings;
            result.previousColorUsedContact = contact && contact->receipt.work;
        }
        const auto &scene = shared.Source();
        if (listsRequest)
        {
            // 布局检查可能先于共享场景提取返回. 此处只复制输入版本和请求额度.
            const auto versions = scene.Versions();
            result.froxelStatistics.emplace(FroxelPreparationStatistics{
                .scene = scene.Id(), .contentRevision = versions.renderContent, .sceneCameraRevision = versions.camera,
                .indexBudget = listsRequest->IndexBudget()});
        }
        const auto unavailable = [&]
        {
            // 即使本轮在提取前退出, 也要结束上次阴影映射, 并将原因与这次 View 准备一起交付.
            result.shadowStatistics = UnavailableShadows(scene, view, shadowLimits);
            return result;
        };
        if (result.reason != ViewSettingReason::None)
        {
            return unavailable();
        }
        // 实体相机读取 Scene 已传播的世界刚体和资产投影, 导航相机读取 View 的位姿和镜头.
        const auto camera = document.cameraEntityId ? scene.FindCamera(*document.cameraEntityId) :
            std::optional(Scene::CameraState{{}, document.cameraPose, view.NavigationCameraProjection()});
        if (!camera)
        {
            result.reason = ViewSettingReason::CameraUnavailable;
            return unavailable();
        }
        const auto parameters = Parameters(camera->projection, request->outputExtent);
        if (!std::isfinite(parameters.aspect) || parameters.aspect <= 0 ||
            !std::isfinite(parameters.scaleX) || parameters.scaleX <= 0 ||
            !std::isfinite(parameters.scaleY) || parameters.scaleY <= 0)
        {
            result.reason = ViewSettingReason::InvalidProjection;
            return unavailable();
        }
        const auto layouts = ImageLayouts(*request, parameters);
        if (!layouts)
        {
            result.reason = ViewSettingReason::InvalidImageRect;
            return unavailable();
        }
        auto activeSampling = sampling;
        // 相位取自本 View 上次接受的颜色. 同一候选的多次准备共享相位, 裁剪上界覆盖整个采样环.
        if (preview == PreviewMode::PhysicalLighting && document.antiAliasing == AntiAliasing::Taa &&
            !requireShadowPreview)
        {
            result.taaSample = view.NextTaaSample();
            const auto index = 1u + *result.taaSample;
            activeSampling = {{HaltonOffset(index, 2), HaltonOffset(index, 3)}, {0.5, 0.5}};
            const auto &history = view.LastTaaHistory();
            if (history && history->profile.inputs.scene == scene.Id())
            {
                result.taaHistory = history;
            }
        }
        const auto offsets = SampleOffsets(activeSampling, layouts->render.rect.extent);
        if (!offsets)
        {
            result.reason = ViewSettingReason::InvalidSampling;
            return unavailable();
        }
        // 后续的无限远裁剪需要场景范围. 到达这里的各路共用提取结果, 裁剪索引分别写到各自的 ViewWork.
        const auto &extracted = shared.Extract();
        if (const auto *error = std::get_if<Core::BoundedText>(&extracted))
        {
            result.reason = ViewSettingReason::ScenePreparationFailed;
            result.failure = *error;
            return unavailable();
        }
        const auto &frame = std::get<SceneFrame>(extracted);
        const auto snapshot = BuildCamera(*camera, parameters, frame, scene.Versions().camera, activeSampling,
                                          *offsets, view);
        if (!snapshot)
        {
            result.reason = ViewSettingReason::InvalidProjection;
            return unavailable();
        }

        // 仅工作集随相机/采样 profile 重建, 静态记录在同一安全槽内复用.
        // 相交或数值上无法证明分离时保留候选, 这些索引不承担屏幕外阴影 caster 的筛选.
        const auto cullingStart = std::chrono::steady_clock::now();
        result.shadowSource.sideLimit = {offsets->sideLimit.x, offsets->sideLimit.y};
        const auto planes = Frustum(*snapshot, result.shadowSource.sideLimit);
        const auto origin = glm::make_vec3(camera->pose.translation.data());
        std::optional<Detail::VolumeExitBounds> volumeExits;
        try
        {
            for (std::uint32_t index = 0; index < frame.primitives.size(); ++index)
            {
                const auto &primitive = frame.primitives[index];
                if (primitive.visible && primitive.bounds && std::ranges::none_of(planes, [&](const auto &plane)
                {
                    return Outside(plane, SupportPoint(*primitive.bounds, plane.normal), origin);
                }))
                {
                    m_Primitives.push_back(index);
                    if (preview == PreviewMode::PhysicalLighting && !requireShadowPreview)
                    {
                        if (const auto bounds = VolumeBounds(frame, primitive))
                        {
                            if (volumeExits)
                            {
                                volumeExits->Include(*bounds);
                            }
                            else
                            {
                                volumeExits = *bounds;
                            }
                        }
                    }
                }
            }
            CollectVisibleLights(frame, *snapshot, planes, volumeExits, m_Lights);
        }
        catch (const std::bad_alloc &)
        {
            result.reason = ViewSettingReason::ScenePreparationFailed;
            result.failure.emplace("View visibility storage allocation failed");
            return unavailable();
        }
        result.camera = snapshot;
        result.requestedAa = document.antiAliasing;
        result.layouts = *layouts;
        result.scene = frame;
        result.primitives = m_Primitives;
        result.lights = m_Lights;
        result.cullingSeconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - cullingStart).count();
        if (IsLitPreview(preview))
        {
            const auto *accepted = view.FindAcceptedOpaquePlan(frame.scene);
            if (accepted && accepted->key.inputs == result.HistoryInputs())
            {
                result.previousShadows = accepted->shadowHistory;
            }
        }
        std::uint32_t directionalCount = 0;
        if (result.froxelStatistics)
        {
            // 灯裁剪已完成, 单次全灯退路的规模可确定. 后续附件拒绝仍使用这份诊断值.
            directionalCount = Detail::CountDirectionalLights(frame.lights, result.lights);
            result.froxelStatistics->visibleLights = result.lights.size();
            result.froxelStatistics->fallbackLocalCount = result.lights.size() - directionalCount;
        }
        const bool hasVisibleGeometry = !m_Primitives.empty();
        // 单灯和级联诊断只画 OPAQUE/MASK. BLEND 仍可作为普通受光帧的接收者.
        const bool hasDiagnosticReceivers = !std::holds_alternative<std::monostate>(result.shadowDiagnostic) &&
            std::ranges::any_of(result.primitives, [&](auto index)
            {
                return frame.AlphaMode(frame.primitives[index]) != Asset::ModelAlpha::Blend;
            });
        // Lighting 读取冻结场景全表. 保持主可见集及其计时口径, 即使阴影预算拒绝也交付完整灯集.
        if (volumeExits)
        {
            result.shadowSource.volumeExits = Scene::Bounds{volumeExits->minimum, volumeExits->maximum};
        }
        auto shadows = view.m_ShadowPlan.Prepare(frame, *snapshot, planes, result.shadowSource.sideLimit,
            m_Lights, result.shadowSource.policy.settings, view.m_ShadowRequestRevision, shadowLimits,
            result.shadowDiagnostic, requireShadowPreview, hasDiagnosticReceivers,
            volumeExits ? &*volumeExits : nullptr);
        // PreparedView 只借裸指针. 本槽保有这份计划, 让后续槽可以独立替换同一 View 的缓存.
        m_Shadows = std::move(shadows.plan);
        result.shadows = m_Shadows.get();
        result.previewShadow = hasDiagnosticReceivers ? shadows.diagnostic : nullptr;
        result.shadowStatistics = shadows.statistics;
        if (result.previewShadow && result.taaSample)
        {
            // 诊断资格来自稳定拟合. 发布前将光栅恢复为去抖动的实际深度编码.
            const auto unjittered = result.camera->UnjitteredRenderProjection();
            result.camera->renderClipFromView = unjittered.clipFromView;
            result.camera->viewFromRenderClip = unjittered.viewFromClip;
            result.camera->jitterPixels = {};
            result.taaSample.reset();
            result.taaHistory.reset();
        }
        if (automaticFroxels && (result.previewShadow || !hasVisibleGeometry))
        {
            // 有效诊断和纯背景无逐灯颜色. 诊断不可用但仍有普通受光候选时保留请求.
            listsRequest = nullptr;
            result.froxelStatus = FroxelStatus::NotRequested;
            result.froxelStatistics.reset();
        }
        if (shadows.diagnostic && !hasDiagnosticReceivers)
        {
            result.shadowStatistics.diagnosticReason = ShadowPlanReason::NoReceiverCoverage;
        }
        if (requireShadowPreview && !result.previewShadow)
        {
            // 规划器已在旧计划上完成释放. 保留该次摘要和实际执行的裁剪记录.
            result.reason = ViewSettingReason::SceneAttachmentLimit;
        }
        // 候选仍有消费时借用本 View 的旧数组. Forward 按实际绘制组, 内容和程序匹配它.
        if (view.m_ShadowDepth)
        {
            const bool lighting = hasVisibleGeometry && IsLitPreview(result.preview);
            if (!result.ShadowGroups(lighting).empty())
            {
                result.acceptedShadowDepth = view.m_ShadowDepth;
            }
            else
            {
                view.m_ShadowDepth.reset();
            }
        }
        if (listsRequest && result.reason == ViewSettingReason::None)
        {
            // 只发布完整的本轮工作集. 失败保留相机与完整灯集合供其它消费者使用.
            auto &stats = *result.froxelStatistics;
            const auto start = std::chrono::steady_clock::now();
            // 只量本次列表构造, 不含先前的灯裁剪和后续整块上传. 拒绝时也保留这段耗时.
            auto froxels = Detail::BuildFroxelLightLists(result, *listsRequest,
                {offsets->sideLimit.x, offsets->sideLimit.y}, directionalCount);
            stats.buildSeconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
            if (auto *lists = std::get_if<std::unique_ptr<FroxelLightLists>>(&froxels))
            {
                m_Froxels = std::move(*lists);
                result.froxels = m_Froxels.get();
                result.froxelStatus = FroxelStatus::Ready;
                stats.cellCount = static_cast<std::uint32_t>(m_Froxels->headers.size());
                stats.overflowCellCount = m_Froxels->overflowCellCount;
                stats.indexCount = m_Froxels->grid.indexCount;
            }
            else
            {
                result.froxelStatus = std::get<FroxelStatus>(froxels);
            }
        }
        return result;
    }
}
