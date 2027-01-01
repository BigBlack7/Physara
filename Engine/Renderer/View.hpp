#pragma once

/// @file
/// @brief 每个 View 持有相机, 不透明路径, 比例, AA, 调色, 阴影请求和会话预览, 以及最近接受的显示色.
/// 主视口按编辑器布局请求像素, 附加离屏 View 由调用方提供布局. Runtime 按各自的图出口确认颜色.
/// Prepare 取得当前镜头和曝光, 匹配场景颜色获接受时才同时确认渲染相机与曝光.

#include <array>
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <numbers>
#include <optional>
#include <span>
#include <string_view>
#include <variant>
#include <vector>

#include <Core/Error.hpp>
#include <Core/Identity.hpp>
#include <RHI.hpp>
#include <Scene/Scene.hpp>
#include <Shader/ProductVariants.hpp>
#include "FrameGraph.hpp"
#include "Lighting/ShadowPlan.hpp"
#include "Prepare/CameraSnapshot.hpp"

namespace Physara::Core
{
    class FrameArena;
}

namespace Physara::Renderer
{
    struct PreparedView;
    class ViewWork;
    struct ViewIdentityTag;
    /// @brief 跨布局和纹理换代保持稳定的逻辑 View 身份.
    using ViewId = Core::Identity<ViewIdentityTag>;

    /// @brief 无单位渲染比例的闭区间. 初始请求使用上界.
    inline constexpr float MinRenderScale = 0.5f;
    inline constexpr float MaxRenderScale = 1.0f;
    /// @brief 导航透视缺省: 垂直 FOV 为 pi/3 弧度, 近面为 0.10 m, 远面无限.
    /// 有效视场由 View 镜头给出, 宽高比来自有效画布.
    inline constexpr Asset::ModelPerspective NavigationProjection{std::numbers::pi / 3, 0.10, {}, {}};

    /// @brief View 拥有的物理相机请求, 供新 View 和省略该对象的 v1 场景共用缺省.
    /// 除补偿为有限档数外, 各字段须有限且为正; View 另检查导航 FOV 和派生 FP32 倍率.
    /// 三项长度均为米. 薄透镜关系在实际透视相机确定后, 由景深准备阶段核对.
    struct PhysicalCameraRequest
    {
        static constexpr double DefaultSensorHeightMeters = 0.024;

        double fNumber = 16.0; ///< 无单位的光圈 f 数, 不按孔径直径解释.
        double shutterSeconds = 1.0 / 125.0;
        double iso = 100.0;
        double exposureCompensationEv = 0.0; ///< 正一档令倍率加倍.
        double sensorHeightMeters = DefaultSensorHeightMeters;
        // 24 mm 传感器在 60 度垂直视场下的焦距, 与缺省导航透视一致.
        double navigationFocalLengthMeters = DefaultSensorHeightMeters * std::numbers::sqrt3 / 2.0;
        double focusDistanceMeters = 10.0;

        bool operator==(const PhysicalCameraRequest &) const = default;
    };

    /// @brief 主 View 持久化的单样本抗锯齿请求.
    enum class AntiAliasing : std::uint8_t
    {
        None,
        Fxaa,
        Taa
    };

    inline constexpr std::uint8_t TaaSampleCount = 16;

    /// @brief 成功 TAA 帧采用的环内相位及前驱票据. 相位 0 对应 Halton(2,3) 的第 1 个样本.
    struct TaaReceipt
    {
        std::uint8_t sample{};
        std::uint64_t predecessor{}; ///< 零表示仅重建当前采样.
    };

    /// @brief 体积透射质量请求. RGB 在合格的体积 Draw 内使用有限的三波段近似.
    enum class DispersionQuality : std::uint8_t { SingleIor, Rgb };

    /// @brief 同时选择 SAO 的工作分辨率和采样上限. 枚举顺序也用于 v1 质量名称表.
    enum class AmbientOcclusionQuality : std::uint8_t { Low, Medium, High };

    /// @brief 每 View 的主方向光接触追踪档位. 枚举顺序对应 v1 的档位名称.
    enum class ContactShadowQuality : std::uint8_t { Off, Low, High };

    /// @brief 每 View 的透视屏幕反射请求. 两个追踪档共用渲染栅格, 只改变步长与上限.
    enum class ReflectionQuality : std::uint8_t { Off, Low, High };

    /// @brief 雾介质可由同一 Scene 共享, 档位由每个 View 请求.
    enum class HeightFogQuality : std::uint8_t { Off, Analytic };

    /// @brief 实际时域前颜色采用的雾状态. 只有 Analytic 经过雾 Pass.
    enum class HeightFogState : std::uint8_t
    {
        Off, Diagnostic, NoMedium, ZeroDensity, ShaderPending, ShaderUnavailable, InputRange, Analytic
    };

    /// @brief 每 View 的薄透镜景深请求, 由主 View 保存到场景文档.
    enum class DepthOfFieldQuality : std::uint8_t { Off, Physical };

    /// @brief 已接受图的镜头状态. 只有 Physical 表示显示颜色实际消费景深合成.
    enum class DepthOfFieldState : std::uint8_t
    {
        Off, Diagnostic, Orthographic, InvalidLens, InputRange, FormatUnavailable, AttachmentCapacity,
        ShaderPending, ShaderUnavailable, Physical
    };

    /// @brief 每 View 的 Bloom 质量. Low 和 High 选择有界的滤波层级.
    enum class BloomQuality : std::uint8_t { Off, Low, High };

    inline constexpr double MaxBloomThreshold = std::numeric_limits<float>::max();

    /// @brief 每个 View 独立持有的作者请求. 主 View 随场景文档保存, 关闭时也保留阈值和增益.
    struct BloomSettings
    {
        BloomQuality quality = BloomQuality::Off;
        double threshold = 1.0; ///< 未预曝光的场景线性 Rec.709 亮度.
        double intensity = 0.10; ///< 终端合成的无量纲增益.

        bool operator==(const BloomSettings &) const = default;
    };

    /// @brief 本 View 的 SDR 调色请求. 默认值对应固定 ACES profile 的中性映射.
    struct ColorGradingSettings
    {
        double temperature = 0.0; ///< 归一化冷暖轴, 范围 [-1, 1].
        double tint = 0.0; ///< 归一化绿到品红轴, 范围 [-1, 1].
        double contrast = 1.0; ///< LogC 中灰枢轴的对比度, 范围 [0.5, 1.5].
        double saturation = 1.0; ///< 线性 Rec.2020 饱和度, 范围 [0, 2].

        bool operator==(const ColorGradingSettings &) const = default;
    };

    /// @brief 返回首个不满足调色请求值域的字段名, 合法时为空.
    [[nodiscard]] std::string_view InvalidColorGradingField(const ColorGradingSettings &settings) noexcept;

    /// @brief 实际颜色的 Bloom 准备及旁路原因. Applied 需有本图的有效合成出口.
    enum class BloomState : std::uint8_t
    {
        Off, ZeroIntensity, Diagnostic, FormatUnavailable, ShaderPending, ShaderUnavailable, AttachmentCapacity,
        UploadPending, UploadCapacity, Applied
    };

    /// @brief 匹配该次正常颜色的生效设置. 只有 Applied 随输出交付质量和层数.
    struct BloomReceipt
    {
        BloomState state = BloomState::Off;
        BloomQuality quality = BloomQuality::Off;
        std::uint8_t levels = 0;

        [[nodiscard]] bool Applied() const noexcept { return state == BloomState::Applied; }
    };

    /// @brief 区分普通颜色未使用反射的原因与实际完成的历史建立或追踪.
    enum class ReflectionState : std::uint8_t
    {
        Disabled, NoConsumer, Orthographic, ProjectionRange, FormatUnavailable, ShaderPending, ShaderUnavailable,
        Capacity, Primed, Traced
    };

    /// @brief 进入普通颜色的实际档位和带代数的主方向光身份.
    struct ContactShadowSelection
    {
        Scene::EntityHandle light;
        ContactShadowQuality quality;
        bool operator==(const ContactShadowSelection &) const = default;
    };

    /// @brief 每 View 的 SAO 请求. 保留文档数值的精度, 在建立 GPU 控制时转换.
    struct AmbientOcclusionSettings
    {
        bool enabled = false;
        AmbientOcclusionQuality quality = AmbientOcclusionQuality::Medium;
        double radiusMeters = 0.30;
        double biasMeters = 0.01;
        double intensity = 1.0;

        [[nodiscard]] bool Requested() const noexcept { return enabled && intensity > 0.0; }
        bool operator==(const AmbientOcclusionSettings &) const = default;
    };

    /// @brief 不透明照明策略. 三路共用场景工作集和后续输出合同.
    enum class OpaquePath : std::uint8_t { Forward, ForwardPlus, Deferred };

    /// @brief 实际受光时由本 View 的 Froxel 提供局部候选, 并保有完整灯集合用于退路.
    [[nodiscard]] constexpr bool UsesFroxelCandidates(OpaquePath path) noexcept
    {
        return path == OpaquePath::ForwardPlus || path == OpaquePath::Deferred;
    }

    /// @brief 各 View 独立持有的请求值. 只有主 View 进入文档, 相机引用由会话根据候选 Scene 解释.
    /// 保存点和历史比较整份请求. 普通阴影和接触档位互不改写, 设备降档与诊断选择留在运行期.
    struct ViewDocumentRequests
    {
        Scene::Pose cameraPose;
        std::optional<Scene::EntityId> cameraEntityId;
        float renderScale = MaxRenderScale;
        PhysicalCameraRequest physicalCamera;
        AntiAliasing antiAliasing = AntiAliasing::None;
        OpaquePath opaquePath = OpaquePath::Forward;
        DispersionQuality dispersionQuality = DispersionQuality::Rgb;
        AmbientOcclusionSettings ambientOcclusion;
        ShadowSettings shadows;
        ContactShadowQuality contactShadows = ContactShadowQuality::Off;
        ReflectionQuality screenSpaceReflections = ReflectionQuality::Off;
        HeightFogQuality heightFog = HeightFogQuality::Off;
        DepthOfFieldQuality depthOfField = DepthOfFieldQuality::Off;
        BloomSettings bloom;
        ColorGradingSettings colorGrading;

        bool operator==(const ViewDocumentRequests &) const = default;
    };

    /// @brief 从同一合法请求求出的导航视场和预曝光, 跟随该请求发布.
    /// 这是当前请求的派生值, 不表示 GPU 已渲染该曝光; 渲染记录由 RenderedScene 提供.
    struct PhysicalCameraEvaluation
    {
        double navigationYfov;
        CameraExposure exposure;
    };

    /// @brief 已校验的 View 文档更新. 两个版本记录预检时的文档和阴影请求, 只供原 View 一次发布.
    class ViewDocumentUpdate final
    {
    public:
        ViewDocumentUpdate(ViewDocumentUpdate &&) noexcept = default;
        ViewDocumentUpdate &operator=(ViewDocumentUpdate &&) noexcept = default;

    private:
        friend class View;
        ViewDocumentUpdate(ViewId view, std::uint64_t revision, std::uint64_t shadowRevision,
                           ViewDocumentRequests value, PhysicalCameraEvaluation physical,
                           bool cameraChanged, bool cameraCut, bool clearDiagnostic) noexcept;

        ViewId m_View;
        std::uint64_t m_Revision;
        std::uint64_t m_ShadowRevision;
        ViewDocumentRequests m_Value;
        PhysicalCameraEvaluation m_Physical;
        bool m_CameraChanged;
        bool m_CameraCut;
        bool m_ClearDiagnostic;
    };

    /// @brief 离屏目标的物理像素宽高. Editor 从本帧布局请求生成有效范围.
    struct ViewExtent
    {
        std::uint32_t width = 0;
        std::uint32_t height = 0;
        bool operator==(const ViewExtent &) const = default;
    };

    /// @brief 在左上原点的像素画布内定位有效图像, 像素区间为半开.
    struct ViewImageRect
    {
        std::uint32_t x = 0;
        std::uint32_t y = 0;
        ViewExtent extent;

        bool operator==(const ViewImageRect &) const = default;
    };

    /// @brief 一张栅格的完整画布与有效矩形. 两种范围均以像素为单位.
    struct ViewImageLayout
    {
        ViewExtent outputExtent;
        ViewImageRect rect;

        /// @brief 由连续画布像素坐标得到左上原点的图像 UV. 留边与无效范围返回空.
        [[nodiscard]] std::optional<std::array<double, 2>> ImageUv(double x, double y) const noexcept;

        bool operator==(const ViewImageLayout &) const = default;
    };

    /// @brief 同一投影在渲染及显示栅格中的布局. 诊断测试图直接使用渲染布局.
    struct ViewLayouts
    {
        ViewImageLayout render;
        ViewImageLayout display;

        bool operator==(const ViewLayouts &) const = default;
    };

    /// @brief 指定一个 View 本轮的渲染及显示画布. 主视口由封存的面板布局换算, 附加消费者提供自己的范围.
    /// @note View 用请求代确认换算依据, 颜色纹理另有自己的资源代.
    struct ViewportRequest
    {
        ViewId view;
        ViewExtent renderExtent; ///< 乘请求比例后取整. 无法换算时为零.
        ViewExtent outputExtent; ///< 实际面板像素向下取整, 供正常场景的显示输出使用.
        std::uint64_t requestRevision = 0; ///< 用于计算像素范围的比例请求代.
    };

    /// @brief 编辑器可用渲染栅格显示诊断图, 显式离屏请求始终需要完整显示目标.
    enum class ViewportUse : std::uint8_t { DisplayOutput, EditorViewport };

    /// @brief 最后一次被接受的视口比例和实际像素范围.
    struct EffectiveViewport
    {
        float scale;
        ViewImageLayout layout;
    };

    /// @brief 准备或设置确认的原因. PreparedView 中 None 表示可消费, ViewSettings 中表示已接受.
    enum class ViewSettingReason : std::uint8_t
    {
        None,
        LayoutPending,
        SlotPending,
        SubmissionPending,
        UploadPending,
        InvalidExtent,
        TextureSizeLimit,
        DiagnosticBudget,
        CameraUnavailable,
        InvalidProjection,
        InvalidImageRect,
        InvalidSampling,
        ScenePreparationFailed,
        ScenePipelineUnavailable,
        ShaderPending,
        SceneResidencyPending,
        SceneResidencyLimit,
        SceneAttachmentLimit,
        SceneUnsupported,
        SceneUploadLimit,
        SceneLightTableRejected, ///< 可见灯集合超容量或行字段无法编码.
        EnvironmentPending,
        EnvironmentRejected,
        DisplayUnavailable,
        InvalidViewRequest,
        ViewCapacityLimit,
        SceneOutputUnavailable,
        ViewportSamplingPending ///< 有效请求等待主视口的可见采样, 上次接受的颜色及尺寸仍有效.
    };

    /// @brief 会话内 Forward 模式. 顺序同时用于编辑器菜单和 ForwardView.mode 的 Shader ABI.
    enum class PreviewMode : std::uint32_t
    {
        BaseColor,
        WorldNormal,
        MaterialChannels,
        Emissive,
        DirectLighting, ///< 直接光诊断, 使用当帧预曝光.
        PhysicalLighting
    };

    /// @brief 普通模式中会执行逐灯求值的两种预览.
    [[nodiscard]] constexpr bool IsLitPreview(PreviewMode mode) noexcept
    {
        return mode == PreviewMode::DirectLighting || mode == PreviewMode::PhysicalLighting;
    }

    /// @brief 场景输出实际采用的显示变换.
    enum class DisplayProfile : std::uint8_t
    {
        LinearClamp,
        AcesSdr
    };

    /// @brief 已解析的显示配置, 与正常帧实际生成的颜色配对.
    struct DisplaySettings
    {
        DisplayProfile profile = DisplayProfile::LinearClamp;
        AntiAliasing antiAliasing = AntiAliasing::None;
        ColorGradingSettings colorGrading;

        bool operator==(const DisplaySettings &) const = default;
    };

    /// @brief 物理预览使用请求的 AA 和调色. 诊断预览返回线性限幅及默认参数, View 仍保存原请求.
    [[nodiscard]] constexpr DisplaySettings ResolveDisplaySettings(PreviewMode mode, AntiAliasing requested,
        ColorGradingSettings grading = {}) noexcept
    {
        return mode == PreviewMode::PhysicalLighting ? DisplaySettings{DisplayProfile::AcesSdr, requested, grading}
                                                     : DisplaySettings{};
    }

    /// @brief 同一 View 的请求和确认快照, 可独立用于面板显示.
    /// effective 在首个匹配的测试图或场景预览获接受前为空. 等待或拒绝时保留上次确认值.
    struct ViewSettings
    {
        ViewId view;
        float requestedScale = MaxRenderScale;
        std::optional<EffectiveViewport> effective;
        ViewSettingReason reason = ViewSettingReason::LayoutPending;
        std::uint64_t requestRevision = 0; ///< 比例请求的布局代, 不是 AA 的版本或 GPU 输出代.
        PreviewMode preview = PreviewMode::BaseColor; ///< 当前请求模式; 已接受像素的模式由 ViewOutput::scene 表达.
        AntiAliasing requestedAa = AntiAliasing::None; ///< 当前文档意图, 与最近场景帧实际采用的 AA 可以不同.
    };

    /// @brief 当前路径选择和准备结果. 有效值只来自该 Scene 正常接受的受光计划.
    /// 槽忙时 Settings().reason 描述本轮等待, 本结构仍可解释同一请求上次实际准备遇到的问题.
    struct OpaquePathSettings
    {
        OpaquePath requested;
        std::optional<OpaquePath> effective;
        ViewSettingReason reason;
        bool preparationReported; ///< 当前请求仍有可用的普通受光准备报告, 不含初始原因.
        const Core::BoundedText *detail; ///< 仅在报告带有正文时可用. 借用至下次 View 请求或准备状态更新.

        [[nodiscard]] bool HasPreparationIssue() const noexcept
        {
            return preparationReported && reason != ViewSettingReason::None;
        }
    };

    /// @brief HDR 和深度实际生产接口. 摘要包含已用程序的 ABI 及内容, 空元素表示该阶段未被用到.
    struct OpaqueProduction
    {
        std::array<char, 64> forwardColor{}, forwardExtensionColor{}, clearcoatColor{}, sky{}, earlyDepth{}, shadowDepth{},
            coreSurface{}, surfaceAux{}, deferredColor{}, sheenColor{}, sheenClearcoatColor{}, anisotropyColor{},
            iridescenceColor{}, iridescenceClearcoatColor{}, blendColor{}, refractionColor{}, volumeColor{};
        std::array<char, 64> surfaceAuxEligibility{}, surfaceAuxAnisotropy{};
        /// 普通 View 请求紧凑前置时, 每种参绘配方独立留存包摘要. 仅由面板追加的配方不计入这三个字段.
        std::array<char, 64> forwardSurface{}, forwardSurfaceEligibility{}, forwardSurfaceAnisotropy{};
        std::array<char, 64> aoEstimate{}, aoFilter{}, aoHierarchyBase{}, aoHierarchyReduce{};
        std::optional<AmbientOcclusionSettings> ambientOcclusion; ///< 仅实际改变普通颜色的 AO 配方进入兼容判断.
        std::array<char, 64> contactTrace{}, contactHierarchyBase{}, reflectionTrace{}, reflectionGaussian{};
        ReflectionQuality reflectionQuality = ReflectionQuality::Off;
        std::optional<ContactShadowSelection> contactShadows;
        RHI::Format color = RHI::Format::UNKNOWN;
        RHI::Format depth = RHI::Format::UNKNOWN;
        std::uint32_t samples = 1;
        bool operator==(const OpaqueProduction &) const = default;
    };

    /// @brief Runtime 对诊断纹理像素记账的总字节上限, 同时约束单张诊断图的尺寸.
    inline constexpr std::size_t DiagnosticUploadBudget = 32 * 1024 * 1024;

    /// @brief 主 View 表面诊断的单一通道. 共同表面通道及层级可由三条不透明路径交付.
    enum class SurfacePreviewMode : std::uint8_t
    {
        Depth, BaseColor, Occlusion, Normal, Roughness, Metallic, Emission, Route, DepthHierarchy, ScreenAo,
        TaaValidity, EnvironmentFace, DirectionalShadowLayer
    };

    /// @brief 这三个通道按生产者的纹理类型取样, 各自只转换一个明确的子资源.
    [[nodiscard]] constexpr bool IsTypedSurfacePreview(SurfacePreviewMode mode) noexcept
    {
        return mode >= SurfacePreviewMode::TaaValidity && mode <= SurfacePreviewMode::DirectionalShadowLayer;
    }

    /// @brief 线性灰阶两端的原始数值. 端点由观察者提供, 不属于创作设置.
    struct PreviewRange
    {
        float low{}, high = 1.f;
        bool operator==(const PreviewRange &) const = default;

        [[nodiscard]] bool Valid() const noexcept
        {
            // 按上传时的 FP32 数值比较. 拒绝非有限端点及小于最小正规数的跨度, 防止片元除数被冲零.
            return low >= 0.f && high <= 1.f && high - low >= std::numeric_limits<float>::min();
        }
    };

    /// @brief 仅这些通道允许改变归一化标量的观察范围. 背景和多分量编码沿用各自的解释.
    [[nodiscard]] constexpr bool ScalarPreview(SurfacePreviewMode mode) noexcept
    {
        using enum SurfacePreviewMode;
        return mode == Depth || mode == DepthHierarchy || mode == Roughness || mode == Occlusion ||
               mode == Metallic || mode == ScreenAo || mode == DirectionalShadowLayer;
    }

    /// @brief mip 只用于层级深度. subresource 为环境面或方向灯级联的选择.
    struct SurfacePreviewRequest
    {
        SurfacePreviewMode mode{};
        std::uint32_t mip{};
        std::uint32_t subresource{};
        PreviewRange range;
        bool operator==(const SurfacePreviewRequest &) const = default;
    };

    /// @brief 记录一种类型化预览的源画布, 采样范围和缩放后的输出画布. 尺寸均以像素计.
    /// revision 分别取场景内容代, 环境资产内容代或阴影区域所需的内容代, 须结合通道和提交身份解释.
    /// 阴影的 selection 是请求的级联序号, range.firstLayer 是本次实际数组层. 仅阴影使用灯和分配代.
    /// 此值不保活图资源. 重新构图时须从该图的 ForwardOutput 取得源版本.
    struct TypedPreviewInfo
    {
        RHI::Format format;
        ViewExtent source, output;
        TextureRange range;
        std::uint64_t revision{};
        Scene::EntityHandle light;
        std::uint64_t allocationGeneration{};
        std::uint32_t selection{};
    };

    /// @brief 视口 token 持有的颜色角色. 测试图和场景色共享普通角色, 表面诊断有独立的帧内来源.
    enum class ViewOutputRole : std::uint8_t
    {
        DisplayColor,
        SurfacePreviewColor
    };

    /// @brief 正常帧实际消费的源与角色. settings 交付查询参数及活跃角色, 可独立于活动 Scene 保留.
    using RenderedEnvironment = Scene::SceneEnvironment;

    /// @brief 普通合成与各历史角色共用的相机和栅格身份. 角色的实际路径和生产配方另行结算.
    /// 位姿, 曝光和采样偏移随成功输出保存. 投影使用光栅远面语义, 包括无限远.
    struct ViewHistoryInputs
    {
        ViewId view;
        Scene::SceneId scene;
        std::uint64_t contentRevision{};
        ViewLayouts layouts;
        std::optional<Scene::EntityHandle> camera;
        std::uint64_t cameraCutRevision{};
        double scaleX{}, scaleY{}, nearPlane{};
        std::optional<double> renderFar; ///< 米. 空值为无限远透视, 与本帧有限裁剪范围独立.
        bool orthographic{};
        bool operator==(const ViewHistoryInputs &) const = default;
    };

    /// @brief 透明前辐亮度的语义输入. 位姿和曝光随历史保存, 可在兼容栅格间重投影.
    struct ReflectionProfile
    {
        ViewHistoryInputs inputs;
        OpaquePath path{};
        ReflectionQuality quality{};
        std::optional<AmbientOcclusionSettings> ao;
        std::optional<ContactShadowSelection> contact;
        std::optional<RenderedEnvironment> environment;
        bool operator==(const ReflectionProfile &) const = default;
    };

    /// @brief 用于在同一位姿重放阴影质量选择的有界输入. 相机已随历史保存, Scene 内容由其版本核对.
    struct ShadowHistorySource
    {
        ShadowPlanningPolicy policy;
        std::array<double, 2> sideLimit{}; ///< 稳定视锥经采样范围展宽后的 NDC 侧界.
        std::optional<Scene::Bounds> volumeExits; ///< 此位姿可见体积的世界空间出口包围盒.
    };

    /// @brief 普通照明实际使用的阴影边长, 过滤及查询行. 空余层不表示阴影生产.
    struct ShadowHistorySampling
    {
        /// @brief 一层对应一盏灯的一个子视图. 组首层另带整组查询使用的近平面或半径.
        struct Layer
        {
            Scene::EntityHandle light;
            float farDepth{}; ///< 方向光级联的分割深度.
            std::array<float, 2> transition{};
            std::array<float, 2> groupRange{}; ///< 组首层近深度及局部灯的最远距离, 单位为米.
            bool operator==(const Layer &) const = default;
        };

        std::uint32_t edge{};
        ShadowFilter filter{};
        std::array<Layer, MaxShadowLayers> layers{};
        bool operator==(const ShadowHistorySampling &) const = default;
    };

    /// @brief 上次普通提交的阴影规划与实际查询. 在前后接收位姿比较设置时共用于普通合成与反射.
    struct AcceptedShadowHistory
    {
        CameraSnapshot camera;
        ShadowHistorySource source;
        std::optional<ShadowHistorySampling> sampling; ///< 仅在普通颜色实际读取影图时有值.
        std::uint64_t submission{};
        bool hasReceiver{}; ///< 受光绘制可接收阴影, 即使当次规划未交付影图.
    };

    /// @brief 本轮普通颜色的实际阴影查询和可接续的上一笔票据. 各颜色角色另行核对自身配方.
    struct PreparedShadowHistory
    {
        std::optional<ShadowHistorySampling> sampling;
        std::uint64_t compatiblePredecessor{}; ///< 零表示没有可接续的普通票据. 未使用影图的成功帧也可能有前驱.
        bool hasReceiver{}; ///< 同次普通颜色是否有可接收阴影的绘制.
    };

    /// @brief 每一位对应一次透明前历史生产用到的产品角色, 与该次 Shader 代一起解释.
    using ReflectionPrograms = std::bitset<Shader::ProductShaderCount>;

    /// @brief 同一 View 成功提交的不透明颜色和深度. 两份保留出口共同保护历史实际使用的存储.
    struct ReflectionHistory
    {
        ReflectionProfile profile;
        CameraSnapshot camera;
        ReflectionPrograms producers;
        std::uint64_t shaderGeneration{}, submission{};
        GraphRetainedResource color, depth;
    };

    /// @brief 当前颜色候选的实际阴影消耗. 只有该颜色被接受时才作为已渲染事实交付.
    struct RenderedShadows
    {
        ShadowFilter filter;
        std::uint32_t edge;
        std::uint32_t groups;
        std::uint32_t layers;
        std::uint32_t producedLayers;
        std::uint32_t reusedLayers;
        std::size_t drawBatches;
        std::uint64_t logicalBytes; ///< 本数组的描述符字节, 与 CPU 规划层跨度及池占用独立.
        bool diagnostic;
    };

    enum class MaterialLayer : std::uint8_t { Clearcoat, Sheen, Anisotropy, Iridescence, IorSpecular, Transmission };

    /// @brief 冻结的颜色家族. 同一家族内的基底, 采样和受光配方随实际 Draw 与 View 确定.
    enum class MaterialColorProfile : std::uint8_t
    {
        Core, IorSpecular, Clearcoat, Sheen, SheenClearcoat, Anisotropy, Iridescence, IridescenceClearcoat,
        Refractive, Volume
    };

    /// @brief 实例只能交付薄壁时的体积限制. 源材质与纹理仍有效.
    enum class VolumeFallback : std::uint8_t { None, Shear, PathRange };

    /// @brief 排序混合支持核心受光与 Unlit. 以实例覆盖合成后的颜色家族判断.
    [[nodiscard]] inline bool SupportsSortedAlphaBlend(const Scene::EffectiveMaterial &material) noexcept
    {
        return material.values.unlit || !(material.iorSpecular || material.clearcoat || material.sheen ||
                                          material.anisotropy || material.iridescence || material.transmission);
    }

    [[nodiscard]] constexpr bool UsesSheen(MaterialColorProfile profile) noexcept
    {
        return profile == MaterialColorProfile::Sheen || profile == MaterialColorProfile::SheenClearcoat;
    }

    [[nodiscard]] constexpr bool UsesClearcoat(MaterialColorProfile profile) noexcept
    {
        return profile == MaterialColorProfile::Clearcoat || profile == MaterialColorProfile::SheenClearcoat ||
            profile == MaterialColorProfile::IridescenceClearcoat;
    }

    [[nodiscard]] constexpr bool UsesIridescence(MaterialColorProfile profile) noexcept
    {
        return profile == MaterialColorProfile::Iridescence || profile == MaterialColorProfile::IridescenceClearcoat;
    }

    /// @brief 源槽由实体代及其固定模型版本共同解释, 可在帧槽复用后与 Inspector 选择比对.
    struct RenderedMaterialTarget
    {
        Scene::EntityHandle entity;
        Asset::AssetId model;
        Asset::ContentRevision revision;
        std::uint32_t primitive;
        bool operator==(const RenderedMaterialTarget &) const = default;
    };

    /// @brief 正常颜色计划中的实际 Draw. Unlit 共用基色程序, 与 Deferred 核心屏幕颜色区分.
    struct RenderedLayerDraw
    {
        RenderedMaterialTarget target;
        MaterialColorProfile profile;
        bool iorSpecularBase;
        bool unlit;
        bool sortedAlphaBlend = false; ///< 本次 Draw 按覆盖率做排序混合.
        VolumeFallback volumeFallback{}; ///< 本次薄壁 Draw 对所请求体积的局部回退.
        std::optional<DispersionQuality> dispersionQuality; ///< 本次参绘合格体积的实际色散档位.

        /// @brief 判断本次 Draw 的程序家族或基底是否包含指定层. 清漆家族可保留零强度声明.
        [[nodiscard]] bool Uses(MaterialLayer layer) const noexcept;
    };

    /// @brief 已进入主相机候选集的源槽未参与本次预览的原因. ShadowBlend 只用于阴影诊断.
    enum class MaterialDrawSkipReason : std::uint8_t
    {
        UnsupportedBlend, ObjectTransform, TangentFrame, RequiresPhysicalRefraction, ShadowBlend
    };

    /// @brief 本次主相机裁剪后, 按实例实体和源 Primitive 槽统计的参绘范围, 不推断像素遮挡.
    /// 同一对象可涉及多种原因. 只有遍历完成才交给颜色候选或全部跳过的准备拒因.
    struct PreviewCoverage
    {
        /// @brief 同一种原因下分别统计去重后的实体数和受影响的源槽数.
        struct Exclusion
        {
            std::uint32_t objects{}, slots{};
        };

        /// 下列三项均以实体计. candidates 包括全缺席和部分缺席, 空视锥可为零.
        std::uint32_t candidates{}, missing{}, partial{};
        static constexpr auto ReasonCount = std::size_t(MaterialDrawSkipReason::ShadowBlend) + 1;
        std::array<Exclusion, ReasonCount> excluded{};
    };

    /// @brief 单个固定源槽在本次颜色计划中的局部拒绝. 所属 View 和票据由外层接受记录提供.
    struct SkippedMaterialDraw
    {
        RenderedMaterialTarget target;
        MaterialDrawSkipReason reason;
    };

    /// @brief 同一 View 正常颜色计划的参绘与跳过记录. 裁剪未入选的 Primitive 不在其中.
    struct MaterialDrawPlan
    {
        std::vector<RenderedLayerDraw> draws;
        std::vector<SkippedMaterialDraw> skipped;
        std::optional<DispersionQuality> dispersionQuality; ///< 为空时此计划没有合格色散 Draw.
    };
    using RenderedLayerDraws = std::shared_ptr<const MaterialDrawPlan>;

    /// @brief 同一正常颜色候选的 Draw 身份和实际族摘要. 绘制记录经接受后成为只读快照.
    struct RenderedLayerColors
    {
        RenderedLayerDraws plan;
        std::array<char, 64> clearcoat{}, sheen{}, sheenClearcoat{}, anisotropy{},
            iridescence{}, iridescenceClearcoat{}, iorSpecular{}, forward{}, deferred{}, blend{}, refraction{}, volume{};

        /// @return 借出匹配实体代, 模型版本和源槽的 Draw, 未参绘时返回空. 共享 Draw 集释放后指针失效.
        [[nodiscard]] const RenderedLayerDraw *Find(const RenderedMaterialTarget &target) const noexcept;
        /// @brief 按透明阶段或不透明表面家族选择同次候选的程序摘要. 首字节为零表示没有生产记录.
        /// @pre draw 来自本快照的 plan. 返回的引用随本 RenderedLayerColors 对象有效.
        [[nodiscard]] const std::array<char, 64> &Program(const RenderedLayerDraw &draw) const noexcept;

        /// @return 本次计划跳过该实体代, 模型版本和源槽的原因. 裁剪或没有匹配拒绝时返回空.
        [[nodiscard]] std::optional<MaterialDrawSkipReason> SkipReason(
            const RenderedMaterialTarget &target) const noexcept;

        /// @return 目标在本帧确有这层受光时借出其程序摘要, 否则返回空.
        [[nodiscard]] const std::array<char, 64> *Program(const RenderedMaterialTarget &target,
                                                           MaterialLayer layer) const noexcept;
    };

    /// @brief 正常颜色使用单位屏幕可见性的原因. 保持短值以便候选及历史按值传递.
    enum class AmbientOcclusionReason : std::uint8_t
    {
        None, Disabled, NoConsumer, FormatUnavailable, ProjectionRange, AttachmentCapacity,
        ShaderPending, ShaderUnavailable, GraphStorage, GraphTransientCapacity, PoolCapacity,
        PoolInFlight, PoolRetained, PoolRecording, UploadPending, UploadCapacity
    };

    /// @brief 为界面和验证提供 AO 本身的失败原因. 原生错误仍由对应的准入点记录.
    [[nodiscard]] const char *DescribeAmbientOcclusionReason(AmbientOcclusionReason reason) noexcept;

    /// @brief 普通颜色的反射记录. 前驱只在实际读取配对历史时非零.
    struct ReflectionReceipt
    {
        ReflectionState state = ReflectionState::Disabled;
        ReflectionQuality quality = ReflectionQuality::Off;
        std::uint64_t predecessor{};
        AmbientOcclusionReason capacity = AmbientOcclusionReason::None;
    };

    /// @brief 在普通视口和图诊断中解释 SSR 记录的实际容量退路.
    [[nodiscard]] const char *DescribeReflectionCapacity(AmbientOcclusionReason reason) noexcept;

    /// @brief 普通候选实际使用的 AO. 未使用时保留当前原因, 不保存图纹理或原生绑定.
    struct AmbientOcclusionReceipt
    {
        std::optional<AmbientOcclusionSettings> settings;
        ViewExtent workExtent;
        AmbientOcclusionReason reason = AmbientOcclusionReason::None;
    };

    /// @brief 此 View 最近一次普通受光提交确认的 AO 及其票据.
    struct RenderedAmbientOcclusion
    {
        AmbientOcclusionReceipt receipt;
        std::uint64_t submission;
    };

    /// @brief 中性接触项的来源. 帧的首份原生错误由实际失败阶段记录.
    enum class ContactShadowReason : std::uint8_t
    {
        None, Disabled, NoConsumer, NoDirectionalGroup, FormatUnavailable, ProjectionRange, AttachmentCapacity,
        ShaderPending, ShaderUnavailable, GraphStorage, GraphTransientCapacity, PoolCapacity, PoolInFlight,
        PoolRetained, PoolRecording, UploadPending, UploadCapacity
    };

    [[nodiscard]] const char *DescribeContactShadowReason(ContactShadowReason reason) noexcept;

    /// @brief 只有配对的正常颜色读者存活时才含工作量. 一次追踪写一张本地 R8_UNORM.
    struct ContactShadowWork
    {
        ContactShadowSelection selection;
        ViewExtent extent;
        std::uint32_t stepLimit;
        [[nodiscard]] std::uint64_t LogicalBytes() const noexcept
        {
            return std::uint64_t(extent.width) * extent.height;
        }
    };

    /// @brief 记录图准入后实际选择的接触项或中性原因. 不保存瞬态图纹理.
    struct ContactShadowReceipt
    {
        std::optional<ContactShadowWork> work;
        ContactShadowReason reason = ContactShadowReason::Disabled;
    };

    /// @brief 普通颜色已接受的接触回执. submission 和 documentRevision 都取自该次发布.
    /// 最近一次显示为阴影诊断时, 此票据仍指向先前消费或关闭接触的那张普通颜色图.
    struct RenderedContactShadows
    {
        ContactShadowReceipt receipt;
        std::uint64_t submission;
        std::uint64_t documentRevision;
    };

    /// @brief 普通合成深度的生产阶段. 折射深度包含从透明前附件保留的覆盖.
    enum class CompositeDepthSource : std::uint8_t { Opaque, Refraction };

    /// @brief 和合成 HDR, 代表性 raw D32 同次生产的深度解释.
    /// 几何覆盖来自该 HDR 的 alpha 和有效矩形. TAA 计划同时声明同一栅格的透明失效.
    struct CompositeDepthInfo
    {
        CompositeDepthSource source = CompositeDepthSource::Opaque;
        bool transparentReprojectionUnknown{}; ///< 有透明绘制且缺少逐像素标记时为真, 不指示具体像素是否被覆盖.
        bool hasReactiveMask{}; ///< 实际透明贡献由本轮附属整数颜色版本解释.
    };

    /// @brief 各可选效果实际拒绝的程序和首因. 仅失败时保有正文, 由同一视图的帧槽和接受结果共享.
    /// 程序等待或非程序原因的旁路留空, 具体状态由对应效果的回执给出.
    struct EffectShaderFailures
    {
        using Detail = std::shared_ptr<const Core::BoundedText>;
        Detail ambientOcclusion, contactShadows, reflections, heightFog, depthOfField, bloom;

        [[nodiscard]] bool Any() const noexcept
        {
            return ambientOcclusion || contactShadows || reflections || heightFog || depthOfField || bloom;
        }
    };

    /// @brief 一代场景预览的身份, 相机与模式. 候选携带准备值, View 接受后才成为已渲染记录.
    struct RenderedScene
    {
        Scene::SceneId scene;
        std::uint64_t contentRevision;
        CameraSnapshot camera;
        PreviewMode mode; ///< 该次提交的基础预览请求. 阴影诊断使用单独的实际光源标识.
        std::optional<Core::BoundedText> degradation;
        std::uint64_t documentRevision; ///< 准备时的 View 文档代, 不等于 Scene 内容代或时域历史 key.
        std::optional<RenderedEnvironment> environment; ///< 本颜色代实际使用的源和角色, 无环境消费时为空.
        DisplaySettings display; ///< 本场景候选选用的配置, 随正常图确认, 不是此刻界面上的请求.
        ViewImageLayout renderLayout; ///< 配对 HDR, 深度和相机实际采样的栅格.
        ViewExtent outputExtent; ///< 此次场景输出的显示像素尺寸, 随场景历史保留.
        std::uint64_t shaderGeneration{}; ///< 正常图实际使用的冻结代, 随颜色提交确认.
        std::uint32_t directionalCascades{}; ///< 级联诊断的实际级数.
        std::uint64_t shadowRequestRevision{}; ///< 场景色所对应的阴影请求代, 含诊断退回常规预览的情形.
        std::optional<LocalShadowSelection> localShadow; ///< 局部诊断实际查询的灯与灯型.
        std::uint64_t submission{}; ///< 接受该颜色的正常提交票据.
        std::optional<RenderedShadows> shadows;
        OpaquePath opaquePath = OpaquePath::Forward; ///< 本颜色代采用的策略, 与请求及准备状态分别保存.
        std::uint64_t compatiblePredecessor{}; ///< 同一 View 此次可接续的受光提交, 零表示需重新开始.
        RenderedLayerColors layerColors;
        AmbientOcclusionReceipt ambientOcclusion;
        ContactShadowReceipt contactShadows;
        ReflectionReceipt reflections;
        std::optional<CompositeDepthInfo> compositeDepth; ///< 合成实际生产的深度解释, 随匹配的颜色确认.
        HeightFogState heightFog = HeightFogState::Off;
        std::optional<TaaReceipt> taa; ///< 仅在同笔 TAA 颜色与历史对发布后有值.
        DepthOfFieldState depthOfField = DepthOfFieldState::Off; ///< 随实际显示色确认, 不参与时域历史.
        BloomReceipt bloom; ///< 由本路显示实际消费的镜头 HDR 确认.
        EffectShaderFailures shaderFailures; ///< 仅说明本次颜色因程序不可用而旁路的效果.
        PreviewCoverage coverage; ///< 仅说明这张图, 与 Inspector 保留的正常受光角色分开.

        /// @brief 实际阴影诊断会保留基础模式, 不能只看模式判断拾取和编辑叠加资格.
        [[nodiscard]] bool IsLighting() const noexcept
        {
            return IsLitPreview(mode) && !directionalCascades && !localShadow;
        }
    };

    /// @brief 最近正常物理结果的雾状态与其成功票据, 独立于当前画面和请求.
    struct RenderedHeightFog
    {
        Scene::SceneId scene;
        HeightFogState state;
        std::uint64_t submission;
    };

    /// @brief 最近正常物理颜色的 Bloom 状态. 诊断画面可使用独立票据, 但不覆盖该回执.
    struct RenderedBloom
    {
        Scene::SceneId scene;
        BloomReceipt bloom;
        std::uint64_t submission;
    };

    /// @brief 普通时域前颜色的雾生产身份. 只有实际执行 Analytic 时才与前驱比较这组值.
    /// 相机和预曝光按各自的历史合同判断. 透明前反射取自更早的颜色版本.
    struct HeightFogProduction
    {
        Scene::HeightFogMedium medium;
        std::array<char, 64> program;
        bool operator==(const HeightFogProduction &) const = default;
    };

    /// @brief 稳定 HDR 解析所需的本路生产配方. 各屏幕效果取存活图的实际配置.
    struct TaaProfile
    {
        ViewHistoryInputs inputs; ///< 静态内容代含环境源和创作设置. 受光 Draw 的可见性由逐像素历史判定处理.
        OpaquePath path{};
        std::optional<AmbientOcclusionSettings> ao;
        std::optional<ContactShadowSelection> contact;
        ReflectionQuality reflection = ReflectionQuality::Off;
        std::optional<HeightFogProduction> fog;
        DispersionQuality dispersion = DispersionQuality::Rgb;
        bool usesDispersion{};
    };

    /// @brief 同笔成功 TAA 的稳定 HDR, jittered 代表性 D32 及两种坐标的可靠性标记.
    /// 槽内图声明先封存配方和相机, 接受时才填入保留引用和非零票据.
    struct TaaHistory
    {
        TaaProfile profile;
        CameraSnapshot camera;
        std::bitset<Shader::ProductShaderCount> producers;
        std::uint64_t shaderGeneration{}, submission{};
        TaaReceipt receipt;
        GraphRetainedResource color, depth, validity;
    };

    /// @brief 最近一次成功诊断的身份. 普通画面替换颜色后仍可显示这次诊断的记录.
    struct RenderedShadowDiagnostic
    {
        Scene::SceneId scene;
        ShadowDiagnostic selection;
        std::uint64_t submission;
    };

    /// @brief 最近获接受的源槽颜色事实, 同一场景的诊断可以替换显示色并保留该记录.
    struct RenderedMaterialColor
    {
        std::array<char, 64> program;
        std::uint64_t submission;
        bool iridescenceClearcoat = false; ///< 此票据实际使用薄膜与清漆组合色角色.
        MaterialColorProfile profile{};
        bool iorSpecularBase{};
        bool unlit{};
        OpaquePath path{};
        std::uint64_t shaderGeneration{};
        bool sortedAlphaBlend = false;
        VolumeFallback volumeFallback{}; ///< 当前票据中, 请求体积却以薄壁交付的实例原因.
        std::optional<DispersionQuality> dispersionQuality; ///< 本票据中目标 Draw 的配方, 空值表示它没有色散质量回执.
    };

    /// @brief 某 View 使用的完整深度数组. 物理层按实际消费的各组顺序紧排.
    /// 每层记录灯身份及逻辑区域代. 只有匹配的正常提交接受后 retained 才持有可导入像素.
    struct ShadowDepthSet
    {
        struct Layer
        {
            Scene::EntityHandle light;
            ShadowRegion region;
        };

        ViewId view;
        Scene::SceneId scene;
        std::uint32_t edge{};
        std::uint32_t count{};
        std::uint32_t groups{};
        std::array<Layer, MaxShadowLayers> layers{};
        const RHI::Device *device{};
        Core::BoundedText program;
        std::bitset<64> variants; ///< 沿固定几何槽寻址, 阴影只登记覆盖实际使用的布局.
        std::optional<Core::BoundedText> degradation; ///< 随该组生产确认的 caster 跳过摘要, 与主表面独立.
        GraphRetainedResource retained;
        std::size_t drawBatches{}; ///< 本候选中为该数组组织的深度批次, 只读导入时为零.
        ShadowFilter filter = ShadowFilter::Hard;

        /// @brief 核对本次所有消费组的顺序, 逻辑地址及内容代, 不依赖计划的容器下标.
        [[nodiscard]] bool Matches(ViewId owner, Scene::SceneId current, const ShadowPlan &plan,
                                   std::span<const ShadowLightPlan> required) const noexcept;

        [[nodiscard]] std::uint64_t LogicalBytes() const noexcept
        {
            return std::uint64_t(edge) * edge * count * RHI::GetFormatInfo(ShadowDepthFormat).bytesPerBlock;
        }
    };

    /// @brief 视口颜色代及其身份. generation 随新候选分配, ViewId 保持稳定.
    /// @note 新颜色尚无物理对象. 池输出获接受后由 retained 持有, 独立执行的颜色由 texture 持有.
    struct ViewOutput
    {
        ViewId view;
        ViewOutputRole role = ViewOutputRole::DisplayColor;
        std::uint64_t generation = 0;
        ViewImageLayout layout;
        RHI::TextureHandle texture;
        std::optional<RenderedScene> scene; ///< 缺席表示空文档诊断图.
        GraphRetainedResource retained; ///< 设备池交接持有, 普通外部颜色使用 texture.
        [[nodiscard]] bool HasReadableColor() const noexcept { return retained ? retained.Readable() : bool(texture); }
    };

    /// @brief 本轮视口候选或安全 UI 的只读旧输出.
    /// @note 普通候选保存准备时的比例及请求代. 复用或旧输出拥有颜色句柄, 新像素借用本槽 arena.
    /// 不含跨帧 GraphId. IsRetained 区分旧输出快照, 不能仅凭纹理非空判断本轮发布资格.
    class PreparedViewOutput final
    {
    public:
        /// @brief 只在本次准备中借用的颜色代, 返回空时由 UI 决定占位.
        [[nodiscard]] const ViewOutput *Color() const noexcept { return m_Output ? &*m_Output : nullptr; }
        /// @brief 只读旧输出快照不代表本次请求候选, 只能供安全 UI 读取, 不能再次 Publish.
        [[nodiscard]] bool IsRetained() const noexcept { return m_Retained; }
        /// @brief 普通候选颜色匹配的比例请求代. 仅在 Color 非空且非 IsRetained 时使用.
        [[nodiscard]] std::uint64_t RequestRevision() const noexcept { return m_RequestRevision; }
        /// @brief 本次测试图需要的紧密像素字节数. 场景上传另由 ForwardFrame 持有, 不计入此值.
        [[nodiscard]] std::size_t UploadBytes() const noexcept { return m_UploadBytes; }
        /// @brief 当前候选的等待或拒绝原因, 可随占位或只读旧图一起显示.
        [[nodiscard]] ViewSettingReason UnavailableReason() const noexcept { return m_UnavailableReason; }

        /// @brief 全部跳过时没有可接受的新图. 失败统计仅供本轮 UI, 不进入保留色.
        std::optional<PreviewCoverage> rejectedCoverage;

        /// @brief 在已预留的本槽空间中生成测试图像素. 复用已有代或无测试图上传时直接成功.
        /// @return 可供本轮录制时为 true. 空间不足时返回 false, 由调用方结束本次准备.
        [[nodiscard]] bool PrepareUpload(Core::FrameArena &arena) noexcept;
        /// @brief 将候选上传或已接受颜色的导入加入当前图, 不创建原生纹理.
        /// @pre Color 非空且为测试图或旧输出, PrepareUpload 已成功, 像素区段借用至图执行结束.
        /// @note 返回本图版本, 由实际消费者决定活性与持久导出. 声明本身不发布有效设置.
        [[nodiscard]] GraphResult<TextureId> Declare(RenderGraph &graph, std::vector<GraphUpload> &uploads) const;

    private:
        friend class View;
        /// @brief 普通时域前出口的生产身份. 阴影按实际查询核对, 位姿, 曝光和抖动随颜色保存.
        struct OpaquePlan
        {
            ViewHistoryInputs inputs;
            OpaquePath path;
            PreviewMode mode;
            std::optional<RenderedEnvironment> environment;
            OpaqueProduction production;
            std::optional<DispersionQuality> dispersionQuality; ///< 参与本轮生产的档位才影响历史.
            std::optional<HeightFogProduction> heightFog; ///< 本图实际存活的下游生产者. 中性输出为空.
            bool operator==(const OpaquePlan &) const = default;
        };

        std::optional<ViewOutput> m_Output;
        std::optional<OpaquePlan> m_OpaquePlan;
        ShadowHistorySource m_ShadowSource;
        PreparedShadowHistory m_ShadowHistory;
        std::size_t m_UploadBytes = 0;
        std::span<const std::byte> m_Pixels;
        bool m_Retained = false;
        ViewSettingReason m_UnavailableReason = ViewSettingReason::None;
        float m_Scale = MaxRenderScale;
        std::uint64_t m_RequestRevision = 0;
        std::uint64_t m_CameraRevision = 0;
    };

    /// @brief 计算紧密 RGBA8 像素字节数. 零尺寸或超出 32 MiB 诊断预算时返回 0.
    [[nodiscard]] std::size_t DiagnosticPixelBytes(ViewExtent extent) noexcept;

    /// @brief 在 owner 线程管理持久化请求及会话模式, 准备并发布测试图或场景预览.
    /// @note 测试图在布局相同时可复用, 场景预览逐次分配新颜色代. GPU 在途访问由原提交保活.
    class View final
    {
    public:
        /// @brief 按宿主能力建立逻辑 View, 纹理创建由本轮图执行负责.
        /// @return 身份代耗尽时返回空. 视图输出随首次有效请求准备.
        [[nodiscard]] static std::optional<View> Create(std::uint32_t maxTextureSize) noexcept;
        View(const View &) = delete;
        View &operator=(const View &) = delete;
        View(View &&) noexcept = default;
        View &operator=(View &&) = delete;

        [[nodiscard]] ViewId Id() const noexcept { return m_Id; }
        /// @brief 按值读取比例请求, 最后确认的有效设置及当前原因.
        [[nodiscard]] ViewSettings Settings() const noexcept;
        /// @brief 当前持久请求的借用, 不得跨请求更新保留其内部字符串引用.
        [[nodiscard]] const ViewDocumentRequests &DocumentRequests() const noexcept { return m_Document; }
        /// @brief 任一持久请求净变化都推进此代, 用于保存及拒绝陈旧场景候选.
        [[nodiscard]] std::uint64_t DocumentRevision() const noexcept { return m_DocumentRevision; }
        /// @brief 位姿, 相机引用, 有效导航 FOV 或显式跳转的变化代.
        [[nodiscard]] std::uint64_t CameraRevision() const noexcept { return m_CameraRevision; }
        /// @brief 标记同一相机输入的显式跳转. 只改变运行期相机代, 由后续正常帧确认历史.
        /// @return 别的 View 或代号耗尽时返回 false, 已接受记录保持有效.
        [[nodiscard]] bool RequestCameraCut(ViewId view) noexcept;
        [[nodiscard]] std::uint64_t CameraCutRevision() const noexcept { return m_CameraCutRevision; }
        /// @brief 读取当前合法请求的曝光, 可早于该请求的首次场景提交.
        [[nodiscard]] CameraExposure Exposure() const noexcept { return m_Physical.exposure; }
        /// @brief 按当前合法镜头构造导航投影, 沿用导航的裁剪和 aspect 合同.
        [[nodiscard]] Asset::ModelPerspective NavigationCameraProjection() const noexcept;
        /// @brief 解析当前请求的显示镜头. 空指针选择导航, 实体投影来自当前 Scene.
        /// @pre 非空投影已经过 Scene 校验, 仅在调用期间借用. 本入口不改写源投影.
        /// @return 正交没有 yfov 和焦距; 场景透视的等效焦距无法表示时仅该字段为空.
        [[nodiscard]] CameraLens ResolveLens(const Scene::Camera *sceneProjection) const noexcept;
        [[nodiscard]] PreviewMode Preview() const noexcept { return m_Preview; }
        /// @brief 借用最近一次已接受的真实场景记录, 测试图和安全 UI 不推进此值; 后续 Publish 可替换它.
        /// @note 记录可能属于上一文档. 使用前须核对 Scene 身份及相关版本; 当前显示说明用 AcceptedScenePreview.
        [[nodiscard]] const std::optional<RenderedScene> &LastRenderedScene() const noexcept { return m_RenderedScene; }
        /// @brief 最近接受的完整反射对. 切换文档后仍可能来自先前 Scene, 可按其身份和票据追溯.
        /// 本轮能否读取还取决于冻结的场景, 栅格和实际生产配方.
        [[nodiscard]] const std::optional<ReflectionHistory> &LastReflectionHistory() const noexcept { return m_ReflectionHistory; }
        /// @brief 最近的完整稳定 HDR 配对. 消费者须按本图实际生产输入核对取样资格.
        [[nodiscard]] const std::optional<TaaHistory> &LastTaaHistory() const noexcept { return m_TaaHistory; }
        /// @brief 根据本 View 上次成功 TAA 得到本次候选相位. 失败重试使用同一相位.
        [[nodiscard]] std::uint8_t NextTaaSample() const noexcept;
        /// @brief 按生产 Scene 查询最近一次普通提交的反射回执. 文档切换与诊断保留此记录.
        /// 借用持续到下一次普通计划获接受. 查询回执不授予当前 Scene 取样资格.
        /// @param ticket 仅找到回执时写入其生产票据. 追踪读取的前驱另存于回执内.
        [[nodiscard]] const ReflectionReceipt *LastReflections(Scene::SceneId scene, std::uint64_t &ticket) const noexcept;
        /// @brief 查询指定场景最近接受的物理雾状态. 诊断及失败不会替换该记录.
        /// @return 匹配时借用 View 内的回执, 下一次物理颜色发布可替换其内容. 无匹配场景时返回空.
        [[nodiscard]] const RenderedHeightFog *LastHeightFog(Scene::SceneId scene) const noexcept;
        /// @brief 按生产 Scene 借用最近正常物理颜色的 Bloom 回执. 失配时返回空.
        /// 后续正常物理颜色可替换此值. 用作当前状态时, 调用方还须匹配当前画面的提交票据.
        [[nodiscard]] const RenderedBloom *LastBloom(Scene::SceneId scene) const noexcept;
        /// @brief 查询最近一次普通提交的 AO. 按生产 Scene 匹配, 诊断及保留旧图不会更新回执.
        /// @return 空值表示该 Scene 尚无匹配普通回执. 有回执而 settings 为空表示此票据确认了单位可见性.
        [[nodiscard]] std::optional<RenderedAmbientOcclusion> LastRenderedAmbientOcclusion(
            Scene::SceneId scene) const noexcept;
        /// @brief 查询最近一次普通提交的接触项. 按生产 Scene 匹配, 诊断颜色不会替换此回执.
        [[nodiscard]] std::optional<RenderedContactShadows> LastRenderedContactShadows(
            Scene::SceneId scene) const noexcept;
        /// @brief 查询此 View 最近一次正常受光提交中的固定实例和源槽. 诊断帧保留这份快照.
        /// @return 命中返回实际家族, 颜色程序和提交票据. 指定层时要求该层参与实际 Draw.
        [[nodiscard]] std::optional<RenderedMaterialColor> LastLayerColor(const RenderedMaterialTarget &target,
            std::optional<MaterialLayer> layer = std::nullopt) const noexcept;
        /// @brief 借用最后一次获接受的阴影诊断及票据. 展示历史时须核对 Scene, 当前颜色另见 AcceptedScenePreview.
        [[nodiscard]] const std::optional<RenderedShadowDiagnostic> &LastShadowDiagnostic() const noexcept
        {
            return m_LastShadowDiagnostic;
        }

        /// @brief 在完成 UI 布局后选择本轮预览模式. 该请求不参与场景 JSON.
        /// @pre mode 为已声明的枚举值. 修改只进入待确认状态, 上一接受画面的模式随其颜色代保留.
        void RequestPreview(PreviewMode mode) noexcept;

        /// @brief 显式返回物理受光. 退出阴影诊断失败时保留原基础预览.
        /// 打开场景由 PrepareDocumentUpdate 一并预检诊断退出, 安装时不单独调用此入口.
        [[nodiscard]] std::optional<Core::BoundedText> RequestPhysicalLighting(ViewId view) noexcept;

        /// @brief 在 owner 线程为后续帧提交不透明策略. 使用与文档事务相同的值域和请求代.
        /// @return 非法值或版号耗尽时返回 false. 重复选择同值直接成功.
        [[nodiscard]] bool RequestOpaquePath(OpaquePath path) noexcept;
        [[nodiscard]] OpaquePath RequestedOpaquePath() const noexcept { return m_Document.opaquePath; }

        /// @brief 为当前文档或离屏调用绑定场景身份. 新 Scene 独立建立有效路径, 旧回执按生产身份追溯.
        void ObserveScene(Scene::SceneId scene) noexcept;
        /// @brief 为本轮场景准备清空普通受光报告标记. 已确认的路径和候选重试信息仍由 View 持有.
        void BeginScenePreparation(Scene::SceneId scene) noexcept;
        /// @brief 读取该场景的路径状态. 另一 Scene 的接受记录不能作为当前有效计划.
        [[nodiscard]] OpaquePathSettings OpaqueSettings(Scene::SceneId scene) const noexcept;
        /// @brief 记录匹配当前场景及 View 请求代的实际准备结果, 不推进有效路径.
        void ReportOpaquePreparation(Scene::SceneId scene, std::uint64_t revision, ViewSettingReason reason,
            const Core::BoundedText *detail = nullptr) noexcept;
        /// @brief 记录本路受光候选的 Pass 拒绝. 首次确认和切换均保存引起拒绝的输入.
        void RejectOpaqueSubmission(const PreparedViewOutput &candidate, ViewSettingReason reason,
            const Core::BoundedText *detail) noexcept;
        /// @brief 输入仍匹配时恢复本候选的拒绝原因并返回 false. 首次受光和已有路径切换共用此检查.
        [[nodiscard]] bool CanSwitchOpaquePath(const PreparedView &prepared, std::uint64_t shaderGeneration) noexcept;

        /// @brief 按值读取本 View 的普通阴影请求. 实际准入的质量与层数见当轮 PreparedView::shadowStatistics.
        [[nodiscard]] ShadowSettings RequestedShadows() const noexcept { return m_Document.shadows; }
        /// @brief 在帧边界接收普通阴影请求. 距离为有限正米数, 边长为支持档位, 级数为 1 到 4.
        /// splitLambda 和 transitionFraction 分别接受 [0,1] 和 [0,0.25]. 过滤可选 Hard 或 PCF, 预算为 4/8/16/32 MiB.
        /// @return 成功返回空, 相同设置沿用原请求代. 身份过期, 参数无效或版号耗尽时返回原因并保留原请求.
        /// @note 净变化推进文档代和阴影请求代. 编辑器通过主 View 事务记录历史, 实际颜色由后续提交确认.
        [[nodiscard]] std::optional<Core::BoundedText> RequestShadows(ViewId view, ShadowSettings settings) noexcept;
        [[nodiscard]] const ShadowDiagnostic &RequestedShadowDiagnostic() const noexcept { return m_ShadowDiagnostic; }
        /// @brief 普通设置和会话诊断共用的请求代. 接触档位单独随文档代更新, 深度内容代见 ShadowRegion.
        [[nodiscard]] std::uint64_t ShadowRequestRevision() const noexcept { return m_ShadowRequestRevision; }
        [[nodiscard]] bool CascadePreviewRequested() const noexcept
        {
            return std::holds_alternative<CascadeDiagnostic>(m_ShadowDiagnostic);
        }
        /// @brief 为匹配的 View 更新诊断请求, 与规划开关共用请求代. 拒绝时保留原值, 成功返回空.
        /// 关闭级联诊断恢复基础预览. 下一轮按该分支所需的层匹配深度, 画面切换由新颜色的接受确认.
        [[nodiscard]] std::optional<Core::BoundedText> RequestCascadePreview(ViewId view, bool enabled) noexcept;
        /// @brief 提交当前 Scene 的诊断选择. 局部灯身份和类型必须仍可解析, 拒绝保留原请求.
        [[nodiscard]] std::optional<Core::BoundedText> RequestShadowDiagnostic(
            ViewId view, const Scene::Scene &scene, ShadowDiagnostic diagnostic) noexcept;
        /// @brief 在本路受光或诊断颜色发布后接收新生产的数组. 颜色, 请求代和深度出口须对应同一接受票据.
        /// @note 关闭或回执失配时丢弃传入引用, 不重新授予旧数组复用资格.
        void AcceptShadowDepth(ShadowDepthSet depth, std::uint64_t ticket) noexcept;

        /// @brief 无副作用地校验字段及派生 FOV/曝光, 失败返回可定位原因.
        /// 具体相机实体归 Scene, 由组合调用者校验; 成功不代表布局或 GPU 输出已就绪.
        [[nodiscard]] static std::optional<Core::BoundedText>
            ValidateDocumentRequests(const ViewDocumentRequests &requests) noexcept;
        /// @brief 预检全部请求和版号, 允许调用者与 Scene 事务一起发布.
        /// @param cameraCut 离散取景和重放传 true. 只在有效相机发生变化时一同推进跳转代.
        /// @param exitShadowDiagnostic 打开场景或切换项目时同时退出阴影诊断, 与普通阴影变化合用一次版本更新.
        /// @note 返回值拥有候选请求及已求值曝光, 失败保留原请求和渲染记录.
        /// 准备本身不改写 owner; 有效输出仍由图形提交确认.
        [[nodiscard]] std::variant<ViewDocumentUpdate, Core::BoundedText>
            PrepareDocumentUpdate(ViewId view, ViewDocumentRequests requests, bool cameraCut = false,
                                  bool exitShadowDiagnostic = false) const noexcept;
        /// @brief 在同一 owner 线程发布已预检的文档请求. 已采纳的显示资源仍由原提交保有.
        /// @pre 候选来自此 View. 自预检起不得改写持久请求或另行推进相机代和阴影请求代.
        void PublishDocumentUpdate(ViewDocumentUpdate &&update) noexcept;
        /// @brief 取得最后接受颜色的拥有型只读快照, 缺失时仍明确表示安全 UI 输入.
        /// @note 不产生新代或上传, 不改变请求及有效设置. 旧图的 GraphId 不进入快照.
        /// reason 描述当前候选的等待或拒绝, 同旧输出的身份独立交付.
        /// 快照可跨后续 View 换代持有; 测试图和 Forward 预览均不原地覆写已接受颜色.
        [[nodiscard]] PreparedViewOutput LastAcceptedOutput(
            ViewSettingReason reason = ViewSettingReason::None) const noexcept;

        /// @brief 借用最近接受的显示色所关联的场景预览, 供会话同步布局.
        /// @return 若尚无显示色或最近接受的是测试图, 返回空.
        /// 与保留场景历史的 LastRenderedScene 分开, 防止测试图继续显示先前场景的降级摘要.
        /// @note 借用止于下一次成功 Publish 或 View 销毁.
        [[nodiscard]] const RenderedScene *AcceptedScenePreview() const noexcept;
        /// @brief 当前接受的显示产物代. 同一取景的后续帧仍各有独立代号.
        [[nodiscard]] std::uint64_t AcceptedOutputGeneration() const noexcept
        {
            return m_Accepted ? m_Accepted->generation : 0;
        }
        /// @brief 取得输出就绪且仍匹配场景内容, 文档请求与相机的已接受画面.
        /// 实体相机还须核对 Scene 相机代. 替代路径成功提交后可返回其画面, 路径原因由 OpaqueSettings 提供.
        /// @note 借用止于下一次成功 Publish 或 View 销毁.
        [[nodiscard]] const RenderedScene *CurrentScenePreview(const Scene::Scene &scene) const noexcept;
        /// @brief 查询最近接受颜色中仍匹配场景与请求的效果失败. 等槽或布局暂停不改变已接受的原因.
        /// 新颜色一旦被接受就取代原记录, 不跨诊断图或测试图查找更早的受光颜色.
        /// @return 无匹配失败时为空. 借用止于下次成功发布或 View 销毁, 不表示本轮画面已就绪.
        [[nodiscard]] const EffectShaderFailures *EffectFailures(const Scene::Scene &scene) const noexcept;
        /// @brief 最近确认并可供 UI 采样的颜色是否为视口测试图.
        [[nodiscard]] bool HasAcceptedTestPattern() const noexcept { return m_Accepted && !m_Accepted->scene; }

        /// @brief 在帧边界接收此 View 的有限比例. 同值请求直接成功.
        /// @return 身份或比例无效, 或请求代耗尽时返回原因, 保留已有状态.
        [[nodiscard]] std::optional<Core::BoundedText> RequestRenderScale(ViewId view, float scale) noexcept;

        /// @brief 没有可提交的帧时记录视口等待原因, 供面板读取历史颜色及本轮状态.
        /// SlotPending 保留现有路径准备报告. 其它等待使报告失效, 均不推进已接受的颜色代.
        void Defer(ViewSettingReason reason) noexcept;

        /// @brief 在场景提取前核对请求, 渲染栅格和显式离屏显示范围.
        /// 编辑器视口只要求渲染栅格在纹理上限内, 以便空文档仍能准备诊断图.
        [[nodiscard]] ViewSettingReason CheckViewport(const std::optional<ViewportRequest> &request,
            ViewportUse use = ViewportUse::DisplayOutput) const noexcept;
        /// @brief 复用布局相同的已接受测试图, 或按当前有效矩形建立测试图候选.
        /// @pre prepared 来自本轮已封存的布局和已应用的 Scene/View 请求.
        /// @param remainingUploadBytes 本轮可用的诊断像素额度, 由 Runtime 按槽记账.
        /// @return 无有效范围或上传额度不足时返回无颜色的结果. 身份代耗尽时返回原因.
        [[nodiscard]] std::variant<PreparedViewOutput, Core::BoundedText>
            PrepareDiagnostic(const PreparedView &prepared, std::size_t remainingUploadBytes);
        /// @brief 用本轮相机和实际选定的生产阶段建立显示色候选. 受光路径在 Publish 接受该候选后生效.
        /// @pre 场景 Draw 已使用此 View 准备值及其 preview 模式. degradation 只描述局部不支持项.
        /// @param environment 同一渲染计划实际采用的环境角色和源, 可与场景声明的用途不同.
        /// @param shaderGeneration 产品传入该帧槽持有的程序表编号, 随输出一起留给提交阶段核对.
        /// @param shadow 借用本轮受光或诊断消费的深度集合以记录候选工作量. 重新生产或无消费时解除旧深度引用.
        /// @pre prepared.previewShadow 非空时应提供同一组的深度, 以便候选与实际诊断使用相同的显示配置.
        /// @param production 正常渲染入口传入本槽该 View 已绑定的 HDR/深度生产描述, 用于核对前次提交的兼容性.
        /// @param layerDraws 本 View 正常颜色计划的参绘及跳过项, 与 production 一起冻结并随候选持有.
        /// @param shadowHistory 本路共享照明实际采用的查询和相容票据, 与 shadow 来自同一次准备.
        /// @param coverage 主视口当前颜色候选的完整参绘范围. 其它路没有图例读者, 使用空值.
        [[nodiscard]] std::variant<PreparedViewOutput, Core::BoundedText>
            PreparePreview(const PreparedView &prepared, std::optional<Core::BoundedText> degradation,
                           std::optional<RenderedEnvironment> environment = std::nullopt,
                           std::uint64_t shaderGeneration = 0, const ShadowDepthSet *shadow = nullptr,
                           OpaqueProduction production = {}, RenderedLayerDraws layerDraws = {},
                           const PreparedShadowHistory &shadowHistory = {}, PreviewCoverage coverage = {});
        /// @brief 组图后绑定实际采用的屏幕效果及程序摘要, 重试可分别为各效果选择中性输入.
        /// @pre candidate 是该 View 的新场景候选, 不能用保留色更新回执.
        /// @param failures 本路工作色的全部可选效果诊断. 复制不可变正文的持有权, 不借用图或帧槽.
        /// 屏幕效果按本次图的旁路原因筛选, 雾和镜头状态由调用方在发布前按同一出口确认.
        void SetPreparedScreenEffects(PreparedViewOutput &candidate, AmbientOcclusionReceipt ao,
            ContactShadowReceipt contact, const OpaqueProduction *production = nullptr, ReflectionReceipt reflection = {},
            const EffectShaderFailures &failures = {}) const noexcept;
        /// @brief 记录与实际图颜色相符的雾状态, 仍由 Publish 核对并确认该候选.
        /// @pre candidate 持有本 View 的新场景输出. Analytic 须提供已核对存活的雾生产身份.
        void SetPreparedHeightFog(PreparedViewOutput &candidate, HeightFogState state,
                                  const std::optional<HeightFogProduction> &production) const noexcept;
        /// @brief 在核对本图显示生产后记录镜头状态, 由 Publish 与该 View 的颜色一起确认.
        void SetPreparedDepthOfField(PreparedViewOutput &candidate, DepthOfFieldState state) const noexcept;
        /// @brief 记录同笔显示输入的 Bloom 状态, 由 Publish 按当前请求及票据确认.
        void SetPreparedBloom(PreparedViewOutput &candidate, BloomReceipt bloom) const noexcept;
        /// @brief 为本轮缺失的可绘输出记录同一原因, 供设置快照与 UI 占位读取.
        /// @note 已接受的显示色和有效设置仍归 View 持有.
        [[nodiscard]] PreparedViewOutput Unavailable(ViewSettingReason reason) noexcept;
        /// @brief 接受本轮匹配的颜色, 发布比例, 布局与实际场景记录. 复用测试图也可确认新比例.
        /// @pre outputs 属于本轮准备, 其显示色在已接受的完整图中被 UI 采样或由该 View 显式导出.
        /// @param retained 池路径传入该颜色的 ShaderRead 出口和匹配的 ticket, 可在 GPU 完成前发布.
        /// @param acceptedTexture 独立执行路径传入同一版本的已接受句柄, 由调用者核对提交.
        /// @param reflection 建史或追踪时传入本路透明前的成对出口. Runtime 按图版本和读范围取对,
        /// View 再核对候选身份与两项生产票据, 随普通显示色一同发布.
        /// @param compositeDepth Runtime 传入同一合成颜色的深度解释. 测试图和无合成出口的调用为空.
        /// @param taa 实际 TAA 解析的同笔颜色, 深度, 有效性出口与相机. 随实际显示色一起发布.
        /// @note 比例, 相机或场景候选携带的持久请求代过期时保留原状态. 旧代由原 RHI 包保活.
        /// @return true 表示输出和有效设置已发布, false 表示候选无资格且原状态保留.
        [[nodiscard]] bool Publish(PreparedViewOutput &&outputs, const RHI::TextureHandle &acceptedTexture,
                                   const GraphRetainedResource &retained = {}, std::uint64_t ticket = 0,
                                   const ReflectionHistory *reflection = nullptr,
                                   const CompositeDepthInfo *compositeDepth = nullptr,
                                   const TaaHistory *taa = nullptr) noexcept;

    private:
        friend class ViewWork;
        View(ViewId id, std::uint32_t maxTextureSize) noexcept;
        /// @brief 仅核对已接受记录的输入身份. 当前画面是否就绪由调用方另行判断.
        [[nodiscard]] const RenderedScene *MatchingScenePreview(const Scene::Scene &scene) const noexcept;
        void ApplyRenderScale(float scale) noexcept;
        /// @brief 已预检版本后一次发布普通阴影与诊断的净变化. 是否推进文档代由外层事务决定.
        void ApplyShadowChange(const ShadowSettings &settings, bool clearDiagnostic) noexcept;
        void OpaquePathChanged() noexcept;
        [[nodiscard]] std::optional<Core::BoundedText> SetShadowDiagnostic(ViewId view,
            ShadowDiagnostic diagnostic) noexcept;

        ViewId m_Id;
        std::uint32_t m_MaxTextureSize;
        std::uint64_t m_LastGeneration = 0;
        std::uint64_t m_RequestRevision = 0;
        ViewDocumentRequests m_Document;
        PhysicalCameraEvaluation m_Physical;
        std::uint64_t m_DocumentRevision = 0;
        std::uint64_t m_CameraRevision = 0;
        std::uint64_t m_CameraCutRevision = 0;
        float m_EffectiveScale = MaxRenderScale;
        ViewSettingReason m_Reason = ViewSettingReason::LayoutPending;
        Scene::SceneId m_PlanScene;
        ViewSettingReason m_OpaqueReason = ViewSettingReason::LayoutPending;
        bool m_OpaquePreparationReported = false;
        std::optional<Core::BoundedText> m_OpaqueDetail;
        /// @brief 被拒候选与实际生产输入配对. 不以帧号或新票据作为重试依据.
        struct OpaqueAttempt
        {
            Scene::SceneId scene;
            std::uint64_t contentRevision, documentRevision, cameraRevision, sceneCameraRevision;
            ViewLayouts layouts;
            PreviewMode preview;
            std::uint64_t shadowRevision, shaderGeneration;
            bool operator==(const OpaqueAttempt &) const = default;
        };
        struct OpaqueRejection
        {
            OpaqueAttempt input;
            ViewSettingReason reason;
            std::optional<Core::BoundedText> detail;
        };
        std::optional<OpaqueRejection> m_OpaqueRejection;
        /// @brief 最近一次获接受的普通颜色身份, 包括其阴影生产及屏幕效果回执. 独立于活动文档和显示诊断.
        struct AcceptedOpaquePlan
        {
            PreparedViewOutput::OpaquePlan key;
            AcceptedShadowHistory shadowHistory;
            AmbientOcclusionReceipt ambientOcclusion;
            RenderedContactShadows contactShadows;
            ReflectionReceipt reflections;
        };
        /// @brief 按生产 Scene 查找最近普通提交. 判断活动路径时还须核对 m_PlanScene.
        [[nodiscard]] const AcceptedOpaquePlan *FindAcceptedOpaquePlan(Scene::SceneId scene) const noexcept;
        std::optional<AcceptedOpaquePlan> m_AcceptedOpaquePlan;
        PreviewMode m_Preview = PreviewMode::BaseColor;
        std::uint64_t m_ShadowRequestRevision{};
        ShadowDiagnostic m_ShadowDiagnostic;
        mutable ShadowPlanCache m_ShadowPlan; ///< 只由 owner 线程的 ViewWork 更新派生结果.
        mutable std::optional<ShadowDepthSet> m_ShadowDepth; ///< 当前 View 已接受的只读深度数组.
        std::optional<ViewOutput> m_Accepted;
        std::optional<RenderedScene> m_RenderedScene;
        std::optional<ReflectionHistory> m_ReflectionHistory;
        std::optional<TaaHistory> m_TaaHistory;
        std::optional<RenderedHeightFog> m_RenderedHeightFog;
        std::optional<RenderedBloom> m_RenderedBloom;
        struct LitLayerFrame
        {
            Scene::SceneId scene;
            RenderedLayerColors colors;
            std::uint64_t submission;
            OpaquePath path;
            std::uint64_t shaderGeneration;
        };
        std::optional<LitLayerFrame> m_LitLayerFrame;
        std::optional<RenderedShadowDiagnostic> m_LastShadowDiagnostic;
    };
}
