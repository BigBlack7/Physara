#pragma once

/// @file
/// @brief 规划静态场景的三条不透明路径及共享透明后段, 向图消费者交付同一 View 的表面和颜色.
/// 设备缓存持有可复用的程序, 安全帧槽持有本次绘制和绑定引用.

#include <array>
#include <cstdint>
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <utility>

#include <Shader/Reload.hpp>

#include "../Picking.hpp"
#include "../PostProcess/DisplayOutput.hpp"
#include "../Prepare/ViewPreparation.hpp"

namespace Physara::Renderer
{
    inline constexpr std::size_t ForwardAttachmentBudget = 128 * 1024 * 1024;
    inline constexpr std::size_t ForwardBufferLimit = 64 * 1024 * 1024;
    /// @brief 本配置的工作集位置 0 供主视口, 位置 1 供显式离屏出口. View 身份随各自的请求传入.
    inline constexpr std::size_t ForwardViewCount = 2;

    /// @brief 同一轮重组中逐路记录附件或上传容量的旁路原因. 空值沿用该路冻结的准备计划.
    /// 已撤去的分支保留原因, 上游效果或入图的 View 组合改变后再重新准入.
    using BloomFallbacks = std::array<std::optional<BloomState>, ForwardViewCount>;

    /// @brief 当前配置的程序包路径, 由 Runtime 按实际 exe 定位. 物理变体按需加载.
    struct ForwardPackagePaths
    {
        std::filesystem::path color;
        std::filesystem::path depth;
        std::filesystem::path display;
        std::filesystem::path physical;
        std::filesystem::path ibl;
        std::filesystem::path sky;
        std::filesystem::path grading;
        std::filesystem::path fxaa;
        std::filesystem::path scale;
        std::filesystem::path shadowDepth;
        std::filesystem::path cascadePreview;
        std::filesystem::path spotShadowPreview;
        std::filesystem::path pointShadowPreview;
        std::filesystem::path colorShadows;
        std::filesystem::path physicalShadows;
        std::filesystem::path iblShadows;
        std::array<std::filesystem::path, 6> froxelColors; ///< Direct, DFG, IBL, 再按同序保存带阴影角色.
        std::filesystem::path coreGBuffer;
        std::filesystem::path surfaceAux;
        std::array<std::filesystem::path, 6> deferredColors; ///< 与前向 Froxel 受光角色的次序一致.
        std::array<std::filesystem::path, 5> surfacePreviews; ///< 与表面及类型化资源预览的产品角色同序.
        /// @brief 由 IorSpecularProgramIndex 寻址. Deferred 的扩展颜色和 Forward+ 共用 Froxel 组的包.
        std::array<std::filesystem::path, Shader::IorSpecularProgramCount> iorSpecularColors{};
        /// @brief 清漆包沿同一光照顺序覆盖全灯与 Froxel, 其基底由材质行选择.
        std::array<std::filesystem::path, Shader::ClearcoatProgramCount> clearcoatColors{};
        /// @brief 前十二项为独立 sheen, 后十二项同时取清漆框架. 由 SheenProgramIndex 寻址.
        std::array<std::filesystem::path, Shader::SheenProgramCount> sheenColors{};
        /// @brief 依次为全灯和 Froxel 的各向异性颜色包.
        std::array<std::filesystem::path, Shader::AnisotropyProgramCount> anisotropyColors{};
        /// @brief 前十二项为独立薄膜, 后十二项叠加清漆. 每组先全灯后 Froxel, 对应 IridescenceProgramIndex.
        std::array<std::filesystem::path, Shader::IridescenceProgramCount> iridescenceColors{};
        std::array<std::filesystem::path, Shader::RefractionProgramCount> refractionColors{};
        std::filesystem::path editorOverlay{};
        std::filesystem::path selectionMask{};
        std::filesystem::path staticViewportPick{};
        std::filesystem::path pickIcons{};
        std::filesystem::path placementSample{};
    };

    /// @brief 同一 View 的屏幕读者请求. highestMip 包含零级, 且同时需要真实覆盖.
    struct ScreenSurfaceNeeds
    {
        bool surface{};
        bool ssrEligibility{};
        std::optional<std::uint32_t> highestMip;

        [[nodiscard]] bool NeedsSurface() const noexcept { return surface || ssrEligibility || highestMip.has_value(); }
    };

    /// @brief 按实际消费者准备表面. 普通主视口由 ShadeOpaque 同时写颜色和深度.
    struct ViewResourceNeeds
    {
        bool earlyDepth = false; ///< 普通颜色的独立深度预通道.
        bool coreGBuffer = false; ///< 为独立消费者额外交付最终不透明表面.
        /// Direct 或 Physical Lighting 的 Deferred 策略使用最终表面. 显式内部请求拒绝与阴影诊断或 alternate 并用.
        /// 受光批次需要本 View 的 Froxel 列表. 核心颜色采样最终 D32, 辅助颜色在同一 D32 上做只读等深测试.
        bool deferredLighting = false;
        /// @brief 仅交付最终 GBuffer 与 D32, 调用方按需读取或导出这些图版本.
        /// 此请求跳过普通颜色与显示准备. PlanView 拒绝同时请求 DeferredLighting 或备选颜色路径.
        bool surfaceOnly = false;
        /// @brief 正常 Physical Lighting 的后继需要采样透明前背景. 物理存储由存活的图读取驱动.
        bool refractionBackground = false;
        ScreenSurfaceNeeds screen;

        [[nodiscard]] bool NeedsCoreSurface() const noexcept { return coreGBuffer || deferredLighting || surfaceOnly; }
        [[nodiscard]] bool NeedsForwardSurface() const noexcept
        {
            return screen.NeedsSurface() && !deferredLighting && !surfaceOnly;
        }
        [[nodiscard]] bool NeedsEarlyDepth() const noexcept
        {
            return earlyDepth && !deferredLighting && !surfaceOnly && !NeedsForwardSurface();
        }
        [[nodiscard]] bool UsesPreparedDepth() const noexcept { return NeedsEarlyDepth() || NeedsForwardSurface(); }
    };

    /// @brief 未交付候选时的 View 状态及具体说明. Pending 可重试, 硬限制须改变输入后再准备.
    struct ForwardFailure
    {
        ViewSettingReason reason;
        Core::BoundedText description;
        std::optional<PreviewCoverage> rejectedCoverage; ///< 完整枚举且全部跳过时仍可解释缺席范围.

        /// @brief 为可选效果保存独立的程序拒绝原因. 等待中的程序返回空指针, 仍按准备状态报告.
        /// @pre 失败来自该效果实际需要的 Shader 键.
        /// @throws std::bad_alloc 保存拒绝正文时分配失败, 由 FinishView 撤回本路准备.
        [[nodiscard]] EffectShaderFailures::Detail ShaderRejection() const
        {
            return reason == ViewSettingReason::ShaderPending ? nullptr :
                std::make_shared<const Core::BoundedText>(description);
        }
    };

    enum class ShaderPreparationState : std::uint8_t { Active, Pending, Failed };

    /// @brief 失败的实际作用域. 活动包级错误适用于该角色的全部变体, 原生单键错误只适用于原槽.
    enum class ShaderFailureStage : std::uint8_t { Source, Admission, Candidate, Active, Startup };
    /// @brief 诊断保留的程序身份. variant 为空时未定位到单个固定状态槽, 槽零本身有效.
    struct ShaderFailureKey
    {
        Shader::ProductShader role = Shader::ProductShader::Count;
        std::optional<std::size_t> variant;
        ShaderFailureStage stage{};
        bool operator==(const ShaderFailureKey &) const = default;
    };

    /// @brief 有界源码请求和帧前原生准备统计. active 记录准备器选中的代, 已接受的 View 另有提交票据.
    /// @note demand 按最近登记的不同键计数, started 和 budget 是本轮准备量, nativeSeconds 是累计秒数.
    /// 设备绑定预检与 Pipeline 创建共用准备量及耗时, nativeCreated 只累计成功创建的 Pipeline.
    struct ShaderPreparationStatistics
    {
        std::uint64_t active{}, request{}, nativeCreated{}, nativeHits{};
        std::size_t demand{}, inCache{}, cacheLimit{}, budget = 1, started{};
        double nativeSeconds{};
        ShaderPreparationState state = ShaderPreparationState::Pending;
        Shader::ProductShader role = Shader::ProductShader::Count;
        std::optional<Core::BoundedText> reason;
        /// 源码编译或链接失败时可保留原报告. 未生成报告的失败仍应读取 reason.
        std::shared_ptr<const Shader::CompilationReport> report;
        ShaderFailureKey lastFailure; ///< 失败退出准备表后仍可按原键区分撤回需求和重新就绪.
        /// 仅表示 lastFailure 对应的角色或键仍在本轮需求中. 是否真正绑定要等存活 Pass 录制.
        bool demanded{};
    };

    /// @brief 实际在途槽为退役代提供可计数的持有. entryLimit 为零时按有限键和帧槽数导出.
    struct ShaderPreparationLimits
    {
        std::size_t frames = 3;
        std::size_t perStep = 1;
        std::size_t entryLimit = 0;
    };

    /// @brief 显示前工作色及深度共用的来源. layout 是渲染栅格, camera.exposure 是本帧的曝光快照.
    /// mode 保存该 View 请求的基础预览. 实际诊断另保存级数或局部灯身份.
    /// 常规 PhysicalLighting 输出预曝光 linear Rec.709/D65, DirectLighting 包含预曝光直接光与自发光.
    /// 程序旁路原因随这份来源复制到图出口, 只供诊断, 不参与颜色或历史兼容性的判断.
    struct ForwardWorkingSource
    {
        ViewId view;
        Scene::SceneId scene;
        std::uint64_t contentRevision;
        PreviewMode mode;
        CameraSnapshot camera;
        ViewImageLayout layout;
        std::uint32_t directionalCascades{};
        std::optional<LocalShadowSelection> localShadow;
        OpaquePath opaquePath = OpaquePath::Forward;
        EffectShaderFailures shaderFailures; ///< 仅收集本路本轮需求, 随工作色交给发布候选.
    };

    /// @brief 同一 View 的最终不透明表面, 含四个颜色版本和配对的 Reverse-Z 深度.
    /// colors 按逻辑 G0-G3 排列. 后继在本图按 rect 内同像素读字段, 仅在核心资格有效处解码核心材质.
    struct CoreGBufferOutput
    {
        static constexpr std::array Formats{RHI::Format::SRGBA8_UNORM, RHI::Format::RGBA16_FLOAT,
            RHI::Format::R11G11B10_FLOAT, RHI::Format::R16_UINT};
        std::array<TextureId, Formats.size()> colors;
        TextureId depth;
        ViewImageRect rect;
        PassId producer; ///< 最近一次定义 D32, G1, G3 的 Pass, 可能在核心生产之后.
    };

    /// @brief 同一 View 的匹配透明前表面. flags 有值时使用最终 G1/G3, 否则读紧凑附件的 A.
    /// 栅格及采样相机取所属 ForwardOutput::source. 背景覆盖独立于 raw D32.
    struct SurfaceOutput
    {
        TextureId depth;
        TextureId normalMaterial; ///< 两种表示均以 XY 存有符号八面体世界法线, Z 存过滤后的感知粗糙度.
        TextureId flags; ///< Deferred 的 R16_UINT G3. 前向用 normalMaterial.a 的整数位表示覆盖和可选资格.
        PassId producer;
        bool ssrEligibility{}; ///< 此表面是否交付基底资格. 为假时消费者只能查询覆盖.
    };

    /// @brief 有效矩形起点映射到层级的 (0, 0), mipCount 包含实际生产的基础级.
    struct DepthHierarchyOutput
    {
        TextureId depth;
        ViewImageRect sourceRect;
        std::uint32_t mipCount{};
    };

    /// @brief 透明前间接光读取的最终可见性. 纹理原点对应有效渲染矩形的原点, 仅供本图使用.
    struct AmbientOcclusionOutput
    {
        TextureId visibility;
        ViewImageRect sourceRect;
    };

    /// @brief 同一 View 在天空合成后用于折射取样的预曝光 RGBA16F 图版本. 仅供本图读取.
    /// mip 0 保留源矩形内的 RGBA. 后续级的 RGB 表示过滤后的辐亮度, 几何覆盖与深度仍从原表面读取.
    /// 源画布整数像素 p 的中心对应背景 UV (p + 0.5 - origin) / sourceRect.extent, origin 为矩形左上角 (x, y).
    /// 过滤采样使用 clamp-to-edge. 声明和绑定的 mip 范围应包含 LOD 滤波会访问的相邻级.
    struct RefractionBackgroundOutput
    {
        TextureId color;
        ViewImageRect sourceRect; ///< 源渲染画布上的半开矩形. 背景纹理自身从 (0, 0) 开始.
        std::uint32_t mipCount; ///< 包含基础级及末端的 1x1.
        PassId basePass; ///< 所有背景 mip 的共同生产前驱, 供物理规划前核对背景活性.
    };

    /// @brief 同一 View 透明后, 高度雾前的工作色与代表性 Reverse-Z 深度, 两者按 source 的渲染栅格配对.
    /// 声明完成后, 消费者只在本图读取这两个版本. 折射表面通过测试的像素记录其入口深度,
    /// 其余像素保留透明前 D32. 整路没有折射 Draw 时直接复用最终不透明 D32.
    /// 普通 BLEND 只改 RGB, 配对深度和工作色中的几何覆盖仍由通过测试的表面决定.
    struct CompositeOutput
    {
        TextureId hdrColor;
        TextureId depth;
        CompositeDepthInfo depthInfo; ///< 说明整路使用的 D32 来源及透明阶段. 单像素覆盖仍从有效矩形内的 hdrColor.a 读取.
        TextureId reactive; ///< 有实际透明及 TAA 消费时交付同栅格的 R8_UINT 标记.
    };

    /// @brief 一个 View 在本图的表面, 合成及显示出口. 所有 TextureId 仅在本图有效.
    /// preTemporalHdr 与 composite->depth 属于采样栅格. displayHdr 是显示实际读取的 HDR 版本.
    /// displayLayout 描述显示输出的画布和有效矩形. 对照场景样点时还须使用 source.layout 的渲染栅格.
    /// 仅表面请求交付 coreGBuffer 及其配对 opaqueDepth, 此时无 composite 和显示色.
    struct ForwardOutput
    {
        std::optional<CoreGBufferOutput> coreGBuffer;
        TextureId opaqueDepth; ///< 透明前的主 Reverse-Z 深度. 独立请求的 GBuffer 有自己的配对 depth.
        TextureId skySource; ///< 普通天空实际使用的线性环境 cube 版本, 沿同一个图导入及上传.
        TextureId selectionCoverage; ///< 当前主视口编辑读者专用, 与同图配对 D32 共栅格.
        std::optional<Core::BoundedText> selectionCoverageFailure; ///< 无法证明重画覆盖时仅省去轮廓.
        /// 本次叠加未能完成声明. 保留错误类别, 由调用方区分共享图存储不足与叠加自身的拒绝.
        GraphFailure editorOverlayFailure;
        std::optional<SurfaceOutput> surface;
        std::optional<DepthHierarchyOutput> depthHierarchy;
        std::optional<AmbientOcclusionOutput> ambientOcclusion;
        TextureId contactShadows; ///< 只在实际不透明颜色消费接触可见性时声明.
        ReflectionReceipt reflections;
        TextureId reflectionColor; ///< 图尾精确导出的透明前颜色, 与 opaqueDepth 成对.
        TextureId reflectionMips; ///< 当帧追踪的局部预乘 RGBA 层级.
        std::uint32_t reflectionLevels{};
        std::optional<ReflectionHistory> reflectionCapture; ///< 图内冻结生产信息, 接受时填入两项保留出口.
        std::optional<CompositeOutput> composite;
        TextureId preTemporalHdr; ///< 雾后的实际颜色, 中性时就是 composite 的工作色.
        std::optional<HeightFogProduction> heightFogProduction;
        HeightFogState heightFogState = HeightFogState::Off;
        PassId heightFogPass; ///< 仅有实际雾生产时有效.
        TextureId taaHdr; ///< 稳定历史只从 TAA 解析导出, 与当笔 raw 深度及标记成对.
        TextureId taaValidity; ///< 与 taaHdr 同次解析. raw 覆盖及透明位在深度坐标点取, 可靠位按稳定色足迹读取.
        PassId taaPass;
        std::optional<TaaHistory> taaCapture; ///< 当前 TAA 的元数据, Runtime 从三个匹配出口完成配对.
        DepthOfFieldState depthOfFieldState = DepthOfFieldState::Off;
        PassId depthOfFieldPass; ///< 有效时写出景深 HDR, 可作为 Bloom 输入.
        BloomReceipt bloom;
        PassId bloomPass; ///< 本路实际写出 Bloom 合成色的末级. 旁路时为空.
        bool bloomExceedsBudgetWithBackground = false; ///< 无折射 Draw 时, 附件余额取决于显式背景是否存活.
        TextureId displayHdr; ///< 显示变换实际读取的只读 HDR, 取最后生效的时域或镜头阶段.
        PostProcess::DisplayOutput display;
        ViewImageLayout displayLayout; ///< 本次显示出口的画布与有效矩形, 与 source 中的渲染布局各自记录.
        DisplaySettings displaySettings; ///< 本图绑定的配置, 包括表的实际调色值.
        ForwardWorkingSource source;
        /// 显式背景请求或可绘的折射批次会声明此版本. 它与 source 共用本轮相机, 曝光和渲染矩形.
        std::optional<RefractionBackgroundOutput> refractionBackground;
        PassId depthPass; ///< 普通 Forward 的独立深度预通道. 使用最终表面 D32 时此 ID 为空.
        PassId colorPass; ///< 普通路径为 ShadeOpaque, 接续核心工作色时为辅助重画. 无辅助批次时后者为空.
        PassId lastOpaquePass; ///< 天空之后且透明之前, 保持不透明统计的阶段边界.
        PassId blendPass; ///< 本路有普通 BLEND 批次时记录其只读深度的合成阶段.
        PassId refractionPass; ///< 实际合成薄壁及体积 HDR 与覆盖深度.
        PassId lastWorkingPass; ///< 实际合成色的最后阶段, 早于显示及诊断消费.
        TextureId shadowDepth; ///< 本图用于受光或诊断的分层常规深度.
        std::uint64_t shadowBytes{}; ///< 这路消费的紧凑数组字节, 用于图准入.
        /// @brief 供按需计时的本 View 独占 Pass 分项. Taa 起为后处理组, 此前为屏幕效果组.
        enum TimingGroup : std::size_t
        {
            DepthHierarchy, Sao, Contact, Reflection, HistoryCopy, Taa, DepthOfField, Bloom, TimingGroupCount
        };
        /// @brief 当前图的声明下标范围 [first, end). 两端相等时此项没有独立声明的 Pass.
        struct PassRange
        {
            std::size_t first{}, end{};
        };
        /// @brief 先用 OwnsPass 匹配图代和 View, 再按本表归属已执行的 Pass. 声明区间长度可包含被裁剪的工作.
        std::array<PassRange, TimingGroupCount> timedPasses{};
        PassId firstPass, lastPass; ///< 本 View 私有子图的声明范围, 不含共享上传和 UI.

        /// @brief 根据存活的背景与 Bloom 生产者结算附件余量. 超限时以 AttachmentCapacity 重组该路.
        /// @pre livePasses 来自此输出所属图的活性分析. 重组须保留原读者, 并重新声明, 编译及核对上传.
        [[nodiscard]] bool BloomExceedsAttachmentBudget(std::span<const PlannedGraphPass> livePasses) const noexcept;

        /// @brief 检查 DeclareView 连续声明的 Pass. 含先行独占上传的完整归属由 ForwardGraph::PassOwner 查询.
        [[nodiscard]] bool OwnsPass(PassId pass) const noexcept
        {
            return pass.IsValid() && pass.generation == firstPass.generation &&
                pass.index >= firstPass.index && pass.index <= lastPass.index;
        }
    };

    /// @brief 持有当前 Shader 代的预览 Pipeline 与片元常量. 图回调和参数上传借用这个准备值.
    class PreparedSurfacePreview final
    {
    public:
        /// @brief 从同一已选 View 产生仅供本图 UI 采样的颜色版本, 并登记所需参数上传.
        /// @pre source 来自以本准备值调用 ForwardFrame::Declare 得到的主 View.
        /// 从声明到执行或放弃期间, 准备值须存活且地址稳定.
        /// @note 返回图错误时调用方须放弃候选图, 已追加的图节点和上传不单独回滚.
        [[nodiscard]] GraphResult<TextureId> Declare(RenderGraph &graph, const ForwardOutput &source,
            std::vector<GraphUpload> &uploads) const;
        /// @brief 预留预览显示 Pass 及其参数的图回调空间. 共享深度层级由 ForwardFrame 另计.
        [[nodiscard]] std::size_t GraphStorageBytes() const noexcept;
        /// @brief 当前预览读取 SurfaceOutput 时为真. 已有配对表面可直接复用.
        /// 普通前向计划仅为预览补画表面时, 重画使用该计划最终的只读主 D32.
        [[nodiscard]] bool NeedsSurface() const noexcept;
        [[nodiscard]] bool ReadsAmbientOcclusion() const noexcept
        {
            return m_Request.mode == SurfacePreviewMode::ScreenAo;
        }
        /// @brief 层级通道读取的最高级, 包含基础级 0. 其它通道返回空值.
        [[nodiscard]] std::optional<std::uint32_t> HierarchyMip() const noexcept;
        /// @brief 层级通道返回所选 mip 的尺寸, Screen AO 返回过滤后有效矩形的尺寸, 其它通道为空.
        [[nodiscard]] ViewExtent MipExtent() const noexcept { return m_MipExtent; }
        [[nodiscard]] SurfacePreviewRequest Request() const noexcept { return m_Request; }
        /// @brief 借用当前通道的源范围和输出尺寸. 普通表面, 层级深度和 AO 不使用此映射.
        [[nodiscard]] const std::optional<TypedPreviewInfo> &Typed() const noexcept { return m_Typed; }

    private:
        friend class ForwardRenderer;
        PreparedSurfacePreview(SurfacePreviewRequest request, RHI::GraphicsPipelineHandle pipeline,
                               bool compact, ViewExtent mipExtent) noexcept;
        PreparedSurfacePreview(SurfacePreviewRequest request, RHI::GraphicsPipelineHandle pipeline,
                               TypedPreviewInfo info, ViewImageRect source) noexcept;
        /// @brief 在同图生产者之后声明映射常量和转换. 返回新颜色的写后版本, 由 UI 建立读取依赖.
        [[nodiscard]] GraphResult<TextureId> DeclareTyped(RenderGraph &graph, const ForwardOutput &source,
                                                         std::vector<GraphUpload> &uploads) const;

        SurfacePreviewRequest m_Request;
        RHI::GraphicsPipelineHandle m_Pipeline;
        // 深度和 GBuffer 用 32 字节常量, 类型化映射使用下方的 48 字节常量.
        // 层级深度, 共同表面及 Screen AO 则由 AddScreenImagePass 另建 b4 的 ScreenPreviewControls.
        std::array<std::byte, 32> m_Controls{};
        bool m_Compact;
        ViewExtent m_MipExtent;
        std::optional<TypedPreviewInfo> m_Typed;
        ViewImageRect m_TypedRect;
        std::array<std::byte, 48> m_TypedControls{};
    };

    namespace Detail
    {
        struct Allocation;
        struct BufferPage;
        struct ForwardFrameData;
        struct ForwardFrameStorage;
        struct ForwardDevice;
    }

    /// @brief 主路的一次实体拾取或落点读回. 复制获接受后移交请求及相应依据, 失败前缀只等待退休.
    /// 请求和主 View 在构图期间保持有效. 图回调借用本对象及其中的上传字节, 直至本次图尝试结束.
    struct PickGraphWork
    {
        const PickRequest &request;
        const PreparedView &view;
        RHI::StagingTexture &staging;
        std::vector<Scene::EntityHandle> lookup;
        std::vector<std::array<std::uint32_t, 2>> indices;
        std::vector<std::byte> iconControls; ///< 两种用途互斥. 本次只持有图标仲裁常量或落点的像素坐标常量.
        std::vector<std::byte> iconInstances;
        std::optional<CameraSnapshot> sampleCamera; ///< 落点真正取样的相机, 含生产帧抖动.
        bool copyRecorded = false; ///< 已进入 Copy 调用, 包括随后报错的前缀. 成功交付另查整图回执.
    };

    /// @brief 同图声明的各路输出及存储代的真实生产者. 借用 ForwardFrame 至当前候选结束.
    struct ForwardGraph
    {
        std::array<std::optional<ForwardOutput>, ForwardViewCount> views;
        std::uint64_t modelRequest{}; ///< 本图交付的模型驻留请求, 零表示未声明.
        /// 拾取声明失败时保留原拒因. 尚未发出复制, 允许在同一次取得内重试原请求.
        GraphFailure pickFailure;
        /// 同一次图尝试内的附件拒绝. Runtime 保留消费者, 撤去预览后再做准入对照.
        std::optional<Core::BoundedText> previewAttachmentFailure;
        std::optional<Core::BoundedText> previewBackgroundFailure; ///< 仅当独立背景的基础 Pass 存活时生效.

        /// @brief 查找本图中私有子图或独占写入的 View. 共享写入与外部 Pass 返回空身份.
        [[nodiscard]] ViewId PassOwner(PassId pass) const noexcept;

    private:
        friend class ForwardFrame;
        std::map<Detail::Allocation *, std::vector<PassId>> m_StorageWrites;
        std::vector<std::pair<Detail::BufferPage *, PassId>> m_TableWrites;
        std::array<std::vector<PassId>, ForwardViewCount> m_ViewUploadPasses;
        std::array<PassId, ForwardViewCount> m_LutWrites{}; ///< 以图内首个引用该表的 View 槽索引记录写入.
    };

    /// @brief 一个存活几何 Pass 发出的批次数与它们消费的间接参数记录数.
    struct ForwardPassWork
    {
        std::size_t batches{};
        std::size_t records{};
    };

    /// @brief View 工作集与各存活几何 Pass 的执行口径. 表面数不随 Pass 重复计.
    struct ForwardWorkCounts
    {
        std::size_t draws{};
        std::size_t lights{};
        ForwardPassWork depth;
        ForwardPassWork color;
    };

    /// @brief 所选 View 已接受的不透明及天空工作量. 读写量按存活 Pass 的声明范围计, 单位为逻辑字节.
    /// 路由计数以可绘实例表面为单位, 与作图命令或最终像素覆盖独立.
    struct OpaqueWorkStatistics
    {
        std::uint64_t depthBytes{}, workingColorBytes{};
        std::array<std::uint64_t, CoreGBufferOutput::Formats.size()> gbufferBytes{};
        std::uint64_t readBytes{}, writeBytes{}, previewBytes{};
        std::size_t surfaceCount{}, extensionCount{}, unlitCount{};
        /// 同图颜色 Pass 存活时计入其中的扩展表面. 与 extensionCount 同单位, 不按批次或像素计数.
        std::size_t executedExtensionCount{};
    };

    /// @brief 真正执行的对象, 材质和世界灯行编码, 包括未产出可绘项的准备工作.
    struct ForwardEncodingCounts
    {
        std::size_t objects{};
        std::size_t materials{};
        std::size_t lights{};
    };

    /// @brief 同槽同一路不透明 Draw 数组的记录数和容量. 峰值与扩容次数在该槽重复取得时保留.
    /// 每次追加引起的容量增长计一次, 与实际发出的绘制批次数分开统计.
    struct DrawArrayUsage
    {
        std::size_t size{}, capacity{}, highWater{}, growths{};
    };

    /// @brief 设备级 Forward 缓存快照. 几何已用字节包含标为待退休的区间, 最大空洞取单页的连续空闲长度.
    /// materials 统计目录中的行, 页容量包含空洞. textureBytes 按仍存活的材质图像计费, 含共享白图.
    /// @note 材质请求和命中按设备累计, materialGeneration 在发布新材质行时推进.
    struct ForwardResidencyCounts
    {
        std::size_t geometry{};
        std::size_t textures{};
        std::size_t materials{};
        std::size_t environment{};
        std::size_t geometryPages{}, geometryPageBytes{}, geometryUsedBytes{}, geometryRetiringBytes{};
        std::size_t largestGeometryGap{}, objectPageBytes{}, materialPageBytes{};
        std::size_t textureBytes{}, environmentBytes{}, samplerEntries{};
        std::uint64_t materialRequests{}, materialHits{}, materialGeneration{};
        /// 计入仍有强引用的绑定集合. 同页的不同材质行可共用一个集合, 绑定查找和命中单独累计.
        std::size_t materialBindingEntries{};
        std::uint64_t materialBindingRequests{}, materialBindingHits{}, materialBindingGeneration{};
    };

    /// @brief 驻留准入的字节和条目. 设备按物理容量, 单 View 按每代实际引用的逻辑工作集.
    struct ResidencyUsage
    {
        std::size_t bytes{}, entries{};
    };

    /// @brief 当前驻留账本. 已撤销的代在最后一次引用释放前继续计入设备额度.
    struct ForwardResidencyBudget
    {
        struct ViewWorkSet
        {
            ViewId view;
            ResidencyUsage used;
        };

        struct Pressure
        {
            ViewId view; ///< 空值表示模型候选.
            ViewSettingReason reason;
            Core::BoundedText detail;
        };

        ResidencyUsage charged, limit, peak;
        ResidencyUsage retiring; ///< 仍计费的已撤销缓存代. 字节仅计独立存储, 页容量另计.
        std::size_t retiringPageBytes{}; ///< 仍占用已计费页的逻辑区间字节.
        ResidencyUsage viewLimit;
        std::array<ViewWorkSet, ForwardViewCount> views;
        std::optional<Pressure> pressure; ///< 本轮最近一次驻留拒绝. 重试可替换工作集用量, 拒绝正文仍记录当时的数值.
    };

    /// @brief 槽拥有的 Draw 和上传快照. Draw 及其 RHI 引用持续保活至槽取得安全复用证明.
    class ForwardFrame final
    {
    public:
        ForwardFrame() noexcept;
        ~ForwardFrame();
        ForwardFrame(const ForwardFrame &) = delete;
        ForwardFrame &operator=(const ForwardFrame &) = delete;

        /// @brief 同槽安全取得时释放上轮 Draw 和活动绑定. View 常量, 普通灯表以及各路批次数据可供下轮复用.
        void Reset() noexcept;
        /// @brief 本槽持有的程序表编号, 尚未取得表时为零. View 的接受票据另由正常图提交产生.
        [[nodiscard]] std::uint64_t ShaderGeneration() const noexcept;
        /// @brief 读取本槽所选表当前的准备进度. 未取得表时返回零, 新表的初始进度也可为零.
        /// @note 在同一设备会话内先核对非零 ShaderGeneration, 再比较进度. 任一变化都须重读装载摘要.
        [[nodiscard]] std::uint64_t ShaderPreparationRevision() const noexcept;
        /// @brief 借用本槽所选代中已装载的角色内容摘要. 未取得程序表或尚未装载时为空.
        /// @pre role 是产品目录的有效角色. 需长期保留时在本次读取后复制.
        /// @note 同代可继续补备其它角色. 有摘要只说明已装载, 实际使用还须核对本图消费者.
        [[nodiscard]] std::string_view ShaderContent(Shader::ProductShader role) const noexcept;
        /// @brief 借用本轮被跳过项的有界摘要, 下次 Reset/Prepare 后失效; 空值表示无局部降级.
        [[nodiscard]] const std::optional<Core::BoundedText> &Degradation(std::size_t index = 0) const noexcept;
        /// @brief 本候选实际使用的环境角色, 与当前 PreparedView 一起交给 View.
        [[nodiscard]] const std::optional<RenderedEnvironment> &Environment(std::size_t index = 0) const noexcept;
        /// @brief 预留共享上传和选中 View 的图回调存储. View, 预览及可选效果与本次 Declare 一致.
        [[nodiscard]] std::size_t GraphStorageBytes(const std::array<bool, ForwardViewCount> &selected,
            const PreparedSurfacePreview *preview = nullptr,
            const std::array<bool, ForwardViewCount> &skipAo = {},
            const std::array<bool, ForwardViewCount> &skipContact = {},
            const std::array<bool, ForwardViewCount> &skipReflection = {},
            const BloomFallbacks &bloomFallback = {}, bool includeModel = false) const noexcept;
        /// @brief 返回本槽已准备的几何绘制项和活动灯表行数. 同一项供深度及颜色 Pass 消费时仍只计一次.
        [[nodiscard]] ForwardWorkCounts WorkCounts(std::size_t index = 0) const noexcept;
        /// @brief 表面和灯按该 View 计一次, 批次和参数记录分别计入存活的深度与颜色 Pass.
        /// @pre output 属于本槽 index 对应的 View, plan 来自完整执行且已接受的同一张图.
        [[nodiscard]] ForwardWorkCounts ExecutedWorkCounts(std::size_t index, const ForwardOutput &output,
                                                           const CompiledGraphPlan &plan) const noexcept;
        /// @brief 根据实际接受 View 的工作集, 纹理描述和存活图计划核算逻辑附件工作量.
        /// @param preview 本轮实际由该 View 的 UI 消费的预览色. 空表示无该项生产.
        [[nodiscard]] OpaqueWorkStatistics ExecutedOpaqueWork(std::size_t index, const ForwardOutput &output,
            const RenderGraph &graph, const CompiledGraphPlan &plan, TextureId preview = {}) const noexcept;
        /// @brief 汇总自本槽 Reset 起两路实际执行的编码. 命中已编码的共享行时计数保持原值.
        [[nodiscard]] ForwardEncodingCounts EncodingCounts() const noexcept;
        /// @brief 读取指定 View 的不透明数组, 不含折射, 混合和各层阴影工作集.
        /// @pre 本槽已建立工作集, index 是本次主路或离屏路的有效下标.
        [[nodiscard]] DrawArrayUsage OpaqueDrawStorage(std::size_t index) const noexcept;
        /// @brief 同一槽位最近完成的可见绘制项准备和分批用时, 单位为秒. Reset 后尚未完成时为零.
        [[nodiscard]] double DrawBuildSeconds(std::size_t index) const noexcept;
        /// @brief 封存前拥有的写入需求, 包含之后可能不进入存活计划的写入.
        [[nodiscard]] std::pair<std::size_t, std::size_t> UploadDemand() const noexcept;
        /// @brief 查询仍在规划中, 已获得准入且尚待物化的有效策略预留.
        [[nodiscard]] bool HoldsOpaqueResidency(std::size_t index) const noexcept;
        /// @brief 读取当前规划的 Froxel 消费, 供多 View 私有资源准入排序.
        [[nodiscard]] bool UsesFroxels(std::size_t index) const noexcept;
        /// @brief 首次或待选策略是否引入 Froxel 或核心屏幕资源, 供收尾时优先结算已有效的消费者.
        [[nodiscard]] bool AddsOpaqueResources(std::size_t index, std::optional<OpaquePath> effective) const noexcept;

        /// @brief 声明共享上传及被选中的各路 Forward 输出. 先声明 UI 纹理, 最后声明 UI 缓冲.
        /// @pre selected 只包含有完整准备值的路, 本槽继续保有图借用直至执行结束.
        /// 只声明选中路的私有及共享生产者, 保留原始准备载荷供容量拒绝后以其它选择重新组图.
        /// 显示前读回从所选路的 composite 取色和深度, 按 source.layout 的渲染像素寻址.
        /// 跨提交读取须在本图导出所需版本, 并按该次提交的完成票据使用保留资源.
        /// @note 调用方用 UI 采样或显式导出建立颜色消费者. 本路新生产的 shadowDepth 若要跨帧复用,
        /// 调用方为其声明完整层范围的 ShaderRead 出口, 在本路颜色获接受后确认. 只读导入沿用原回执.
        /// 调用方也可按实际范围为 shadowDepth 独立声明读回.
        /// @param preview 仅在主 View 及其预览都有读者时传入. 同一深度层级覆盖普通与预览读者的最大范围.
        /// @param skipAo 按 View 撤去本次尝试的 AO 分支. View 的文档请求仍可用于下一帧.
        /// @param skipContact 同一尝试中撤去选定 View 的接触追踪与消费.
        /// @param skipReflection 本次重组按路撤去透明前配对出口及其追踪, 其它读者仍按各自需求声明.
        /// @param bloomFallback 本次重组对指定 View 旁路 Bloom, 显示直接读取该路的前序 HDR.
        /// @param pick 当前主 View 的可选单像素复制. 重建时沿用请求和端点, 按新图生成实体表或记录取样相机.
        /// @note 返回的图若带叠加或拾取声明错误, 只可读取拒因. 重试前先销毁旧图并调用 AbandonGraphDeclaration.
        /// @note 同图显式读者完成声明后, 调用方在图活性分析完成且规划物理存储之前结算 Bloom 附件余量.
        [[nodiscard]] GraphResult<ForwardGraph> Declare(RenderGraph &graph, std::vector<GraphUpload> &uploads,
            const std::array<bool, ForwardViewCount> &selected = {true, false},
            const PreparedSurfacePreview *preview = nullptr,
            const std::array<bool, ForwardViewCount> &skipAo = {},
            const std::array<bool, ForwardViewCount> &skipContact = {},
            const std::array<bool, ForwardViewCount> &skipReflection = {},
            const BloomFallbacks &bloomFallback = {}, bool includeModel = false, bool includeEditorOverlay = false,
            PickGraphWork *pick = nullptr);
        /// @brief 编辑器覆盖重画所需图声明空间, 仅在编辑合成存活时计入.
        [[nodiscard]] std::size_t SelectionGraphBytes() const noexcept;
        /// @brief 放弃一次候选并清理可能存在的合并载荷, 保留已冻结的准备值以重新组图.
        /// @pre 旧图及其所有 CPU 借用均已销毁, 该候选尚未开放原生命令列表.
        /// @note 纯 UI 候选可在 Forward 存储尚未建立时调用, 此时没有载荷需要撤回.
        void AbandonGraphDeclaration() noexcept;
        /// @brief 完整正常图获接受后, 分别确认全部所需写入均存活的存储代.
        /// @pre output 来自本次声明, plan 是接受的同图计划, 前缀提交不具备确认资格.
        void Confirm(const ForwardGraph &output, const CompiledGraphPlan &plan) noexcept;
        /// @brief 核对本槽确认的驻留请求及其全量存储.
        [[nodiscard]] bool ModelAssetsReady(std::uint64_t request) const noexcept;
        /// @brief 本 View 的受光或诊断颜色发布后, 用同一正常提交的出口确认本次生产的深度数组.
        void ConfirmShadowDepth(View &owner, std::size_t index, const GraphRetainedResource &retained,
                                     std::uint64_t ticket) const noexcept;
        /// @brief 借出该路实际消费的深度集合, 无消费时返回空指针. retained 有值表示本次使用已接受的数组.
        /// @pre 本路 FinishView 已成功. 返回值只借用到槽 Reset 或再次准备.
        [[nodiscard]] const ShadowDepthSet *PreparedShadowDepth(std::size_t index = 0) const noexcept;
        /// @brief 借用本路普通照明的阴影查询和前驱票据, 有效至本槽重置或本路撤回.
        [[nodiscard]] const PreparedShadowHistory &PreparedShadows(std::size_t index = 0) const noexcept;
        /// @brief 复制收尾时冻结的表面, 天空和场景颜色程序摘要, 随 View 的颜色接受结果保存.
        /// 仅表面请求记录其深度格式和参与写入的表面阶段.
        /// @param useAo 图确实交付本路过滤可见性时传 true, 此时历史键包含 AO 和消费它的颜色角色.
        /// @param useContact 本路颜色实际读取接触纹理时传 true, 将追踪程序, 基础级, 灯和档位纳入历史比较.
        /// @param useReflection 颜色实际读取过滤后的反射图时传 true. 仅建立历史的图使用原颜色角色.
        /// @pre 本槽的 index 已成功完成绑定. 返回值拥有程序摘要, 可随输出保存到槽复用之后.
        [[nodiscard]] OpaqueProduction Production(std::size_t index = 0, bool useAo = false,
                                                   bool useContact = false, bool useReflection = false) const noexcept;
        /// @brief 取得本路尚未公布的 AO 准备结果, 由正常图按实际消费选择回执.
        [[nodiscard]] const AmbientOcclusionReceipt &PreparedAmbientOcclusion(std::size_t index = 0) const noexcept;
        /// @brief 本路收尾后是否准备捕获透明前颜色和深度. 容量重试可在声明时撤去这对出口.
        [[nodiscard]] bool RequestsReflectionCapture(std::size_t index) const noexcept;
        /// @brief 以本次实际保留的 AO 和接触配置, 判断构图能否读取上次接受的反射对.
        [[nodiscard]] bool TracesReflections(std::size_t index, bool ao, bool contact) const noexcept;
        /// @brief 取得尚未公布的接触计划或中性原因. 回执由普通颜色提交确认.
        [[nodiscard]] const ContactShadowReceipt &PreparedContactShadows(std::size_t index) const noexcept;
        /// @brief 取得该路为正常颜色准备的源槽集合. 仅表面, 诊断及空 Draw 集返回空指针.
        /// 该集合记录参与计划的实例及局部跳过的原因. 颜色所属票据由 View 在正常提交后填写.
        /// @pre 本路 FinishView 已成功. 结果独立保活, 读取不分配存储.
        [[nodiscard]] RenderedLayerDraws LayerDraws(std::size_t index = 0) const noexcept;
        /// @brief 主视口完成绘制准备后复制本帧范围, 不借用帧槽中的几何或材质.
        /// @pre 主路已成功收尾. 准备拒绝时只能读取拒因自带的统计, 不再访问已清理的帧槽.
        [[nodiscard]] PreviewCoverage Coverage() const noexcept;
        /// @brief 结束本帧场景和显示上传的 CPU 借用. 此后不能再用本批次声明或确认上传.
        /// @pre 图已结束录制或已放弃. 正常发布的候选先 Confirm; 放弃的候选跳过确认. GPU 引用仍由槽和提交包保活.
        void ReleasePayload() noexcept;

    private:
        friend class ForwardRenderer;
        /// @brief 核算本次图尝试保留的上游效果及景深. 附件拒绝只影响这一次尝试.
        [[nodiscard]] static DepthOfFieldState DepthOfFieldForGraph(const Detail::ForwardFrameData &view,
            bool ao, bool contact, bool reflectionCapture, bool reflectionTrace) noexcept;
        /// @brief 本次尝试的镜头方案. 独立背景的欠额待其读者的活性确定后结算.
        struct LensEffects
        {
            DepthOfFieldState depthOfField;
            BloomReceipt bloom;
            bool bloomExceedsBudgetWithBackground = false;
        };
        /// @brief 先按普通生产确定景深和 Bloom. 可选预览只使用剩余额度.
        [[nodiscard]] static LensEffects LensEffectsForGraph(
            const Detail::ForwardFrameData &view, bool ao, bool contact, bool reflectionCapture, bool reflectionTrace,
            std::optional<BloomState> bloomFallback) noexcept;
        std::unique_ptr<Detail::ForwardFrameStorage> m_Data;
    };

    /// @brief 设备 owner 线程准备驻留, 绑定及原生 Pipeline, 仅消费帧内固定的资产版本.
    /// @note Device 由宿主持有. Renderer 和各槽须在原生 context 关闭前销毁.
    class ForwardRenderer final
    {
    public:
        ForwardRenderer(RHI::Device &device, ForwardPackagePaths packages, std::uint32_t maxTextureSize,
                        std::uint32_t maxAttachmentSize,
                        std::uint32_t uniformAlignment = RHI::ConstantBufferOffsetSizeAlignment) noexcept;
        ~ForwardRenderer();
        ForwardRenderer(const ForwardRenderer &) = delete;
        ForwardRenderer &operator=(const ForwardRenderer &) = delete;

        /// @brief 以当前 Scene 的有效源开启需求收集, 各路 Prepare 合并自己的实际环境需求.
        void BeginEnvironmentRequests(const Asset::EnvironmentVersion &source) noexcept;
        /// @brief 所有可消费的 View 已准备, 撤销已失去消费者的环境作业.
        void EndEnvironmentRequests() noexcept;

        /// @brief 按完整场景快照更新已有驻留目录, 包括本帧只构建诊断图的情况.
        /// 退出的实体代及失去覆盖和候选引用的外置图像不再命中, 仍适用的模型材质可跨场景复用.
        /// @pre scene 来自本轮成功提取. 本轮未提取时调用方沿用上次观察.
        /// @return 建立活动版本表内存不足时报告错误并保留上次观察.
        /// @note 此入口不创建驻留缓存. 目录撤销后的区间由持有相应 Draw 的槽保活.
        [[nodiscard]] std::optional<ForwardFailure> ObserveModelTable(const SceneFrame &scene) noexcept;

        /// @brief 在正常 View 准备后, 为待确认的 Scene 事务登记图上传. true 表示所需存储已接受.
        /// @return false 表示仍需本槽正常图的接受回执, 失败值携带等待或拒绝原因.
        [[nodiscard]] std::variant<bool, ForwardFailure> PrepareModelCandidate(ForwardFrame &frame,
            std::uint64_t request, const Scene::Scene &scene, const Scene::Change &change,
            const Asset::ModelRecord &model);
        /// @brief 放弃不再拥有的准备请求. keepModel 表示已转交给活动 Scene.
        void ReleaseModelCandidate(std::uint64_t request, bool keepModel) noexcept;

        /// @brief 在创建资源前核对渲染和显示画布的单边上限及本 View 的固定附件预算.
        /// @param display 本路预览模式和 AA 请求解析出的实际显示配置.
        /// @param resample 显示阶段需要从渲染栅格重采样时为 true, 对应一个额外的线性中间目标.
        /// @param needs 按实际准备需求核算 GBuffer, Forward 深度与显示附件. 仅表面时只检查 render.
        /// @param samples 期望的原生采样数. 现有三路 profile 只交付单样本.
        /// @param surfacePreview 在已合法的普通计划上, 另核对一张 SRGBA8 诊断颜色的预算.
        /// @return 空值表示附件可容纳. 失败携带具体的 View 原因, 显式离屏请求可在共享场景提取前返回该原因.
        [[nodiscard]] std::optional<ForwardFailure> CheckAttachments(ViewExtent render, ViewExtent output,
            DisplaySettings display, bool resample, ViewResourceNeeds needs = {}, std::uint32_t samples = 1,
            bool surfacePreview = false) const noexcept;

        /// @brief 主 View 成功 PlanView 后登记可选程序键. 类型化通道的源资格留到选路后判断.
        /// @pre 本轮尚未推进 Shader 准备. frame 的主 View 及 request 须与收尾时相同.
        void RequestSurfacePreview(const ForwardFrame &frame, SurfacePreviewRequest request) noexcept;
        /// @brief 选代前登记当前主视口使用的叠加及选中表面角色. 同一帧收尾复用该选择.
        void RequestEditorOverlay(const ForwardFrame &frame, const PreparedView &view,
                                  std::optional<Scene::EntityHandle> selection) noexcept;
        /// @brief 普通拾取登记静态与图标角色, 放置时只登记合成图单点取样.
        /// @pre 主路已成功规划, 本轮尚未推进原生程序准备. icons 表示按下位置有图标候选.
        void RequestViewportPick(const ForwardFrame &frame, bool icons, bool placement = false) noexcept;
        /// @brief 主 View 收尾后检查本次拾取或放置登记的全部变体. 不追加准备额度或代替图内的覆盖核对.
        /// @return ShaderPending 表示仍可按原额度推进. 其它拒因结束请求, 空值允许尝试构图.
        /// @pre 已为同一帧的主路请求登记需求并冻结程序表. 本轮需求尚未清空.
        [[nodiscard]] std::optional<ForwardFailure> CheckViewportPick(const ForwardFrame &frame) const noexcept;
        /// @brief 按本次尝试保留的普通表面和屏幕效果检查主 View 预览. 失败原因交给预览占位.
        /// 需要补画时可使用本帧剩余的活动代原生准备额度. 不切换 Shader 代.
        /// @note 仅标量通道可用非默认灰阶. 端点随本次准备值传入转换 Pass, 不写回 View.
        /// @pre 传入本轮已收尾的主 View 和登记时的 request. aoFallback 为此次尝试撤去 AO 的原因.
        /// @param skipContact 接触已在本次取得中退回中性时传 true, 预览须重新核算表面来源和附件额度.
        [[nodiscard]] std::variant<PreparedSurfacePreview, ForwardFailure> PrepareSurfacePreview(
            const ForwardFrame &frame, const PreparedView &view, SurfacePreviewRequest request,
            AmbientOcclusionReason aoFallback = AmbientOcclusionReason::None, bool skipContact = false,
            bool skipReflection = false) noexcept;

        /// @brief 在同一已选代中连续规划并完成一路 View. 空可见集允许背景输出.
        /// 产品多 View 帧分别调用 PlanView 和 FinishView, 在两者之间推进一次原生预算.
        /// @pre frame 已由安全槽 Reset, index 是本轮尚未准备的工作集位置. 各路在同一候选内连续准备.
        /// @note 局部失败清理该路的 Draw 和已标记的私有写入. 批次仍有其它候选时保留共享资源的生产记录.
        [[nodiscard]] std::optional<ForwardFailure> Prepare(ForwardFrame &frame, const PreparedView &view,
            PreviewMode mode, ViewResourceNeeds needs = {}, std::size_t index = 0, const GraphBufferSupport &buffers = {});
        /// @brief 准备一路的常量, 批次及驻留资源, 汇入原生键供本帧统一选代.
        /// @param alternate 同一 View 另行准备的请求路径. view.opaquePath 是本轮先规划的策略.
        /// @param protectEffectiveResources 为仍可执行的有效策略预留私有写入并登记待分配的设备驻留需求.
        /// @pre frame 已由安全槽 Reset, index 是本帧尚未规划的位置. 局部失败仍允许规划其它路.
        [[nodiscard]] std::optional<ForwardFailure> PlanView(ForwardFrame &frame, const PreparedView &view,
            PreviewMode mode, ViewResourceNeeds needs = {}, std::size_t index = 0,
            std::optional<OpaquePath> alternate = {}, bool protectEffectiveResources = true);
        /// @brief 绑定选定代, 补办失效的 caster 准备, 按实际核心屏幕及 Froxel 消费向帧批次登记拥有型载荷.
        /// @return 必需工作失败时撤回本路并返回原因. 可选效果因程序不可用而旁路时, 原因跟随工作色.
        /// @pre view 和 index 与成功的 PlanView 相同, 第一条成功绑定后本帧无 Shader 切换.
        /// @param buffers 同一设备的场景图缓冲区能力. 默认值只允许普通 Forward 与无 Froxel 消费的预览.
        [[nodiscard]] std::optional<ForwardFailure> FinishView(ForwardFrame &frame, const PreparedView &view,
            std::size_t index = 0, const GraphBufferSupport &buffers = {});
        /// @brief 检查待选路径的表面及颜色角色, 并物化它的专用资源. 局部拒绝保留当轮有效计划及原因.
        /// @param view 返回本轮收尾要绑定的路径. 正常提交的采样或导出回执再确认 View 的有效路径.
        /// @pre 当前 View 已 PlanView, 两路需求已进入本帧原生准备. 调用方为此阶段独立捕获 RHI 错误.
        /// @return 无有效策略可接续的错误才交给调用方撤回准备.
        [[nodiscard]] std::optional<ForwardFailure> SelectOpaquePath(ForwardFrame &frame, PreparedView &view,
            View &owner, std::size_t index, const GraphBufferSupport &buffers);
        /// @brief 结算选路边界上无法继续的计划, 其它路的有效需求继续持有.
        void CancelPlannedView(ForwardFrame &frame, std::size_t index) noexcept;
        /// @brief 查询该路可用的设备字节数和条目数. 已结算的物理占用及对端待结算的有效预留均已扣除.
        [[nodiscard]] std::pair<std::size_t, std::size_t> AvailableResidency(const ForwardFrame &frame,
            std::size_t index) const noexcept;
        /// @brief 在设备 owner 线程读取目录条目数, 物理存储占用和材质复用计数. 首次准备前各项为零.
        [[nodiscard]] ForwardResidencyCounts ResidencyCounts() const noexcept;
        /// @brief 本轮实际驻留账本与失败, 独立于最近已接受图的历史缓存计数.
        [[nodiscard]] ForwardResidencyBudget ResidencyBudget(const ForwardFrame &frame) const noexcept;
        /// @brief 初始化会话的原生设备身份和额度, 在首帧准备前调用.
        void SetShaderPreparationLimits(Core::BoundedText deviceIdentity, ShaderPreparationLimits limits) noexcept;
        /// @brief 在 context owner 的帧前轮次推进已登记的原生需求及当前源码候选, 不切换有效代.
        /// @param request 本次已观察的源码修订, 纯打包会话为零. result 为空时仍可推进未完成的原生准备.
        /// @note 首次设备初始化前持有最新回执. 初始化失败后由后续 View 规划或新回执重新触发装配.
        void AdvanceShaderPreparation(std::uint64_t request = 0,
            std::optional<Shader::ReloadResult> result = {}) noexcept;
        /// @brief 用本轮剩余额度补备当前代, 供归还上传额度后重试的 View 使用.
        /// @pre 本帧已调用 AdvanceShaderPreparation 并登记重试所需的键. 已开始的预检与创建继续计入同一额度.
        /// 源码候选的准入和发布仍在帧边界处理.
        void ContinueShaderPreparation() noexcept;
        /// @brief 从冻结主 View 请求可选编辑合成及选中几何程序. 失败保留普通场景准备.
        /// @pre frame 已完成主路准备, view 是生成该工作集及其 primitive 索引的同一份输入.
        /// @note 选中实例下标留在帧槽, 供本次 Declare 按配对深度重画. 返回的合成 Pipeline 由调用方持有.
        [[nodiscard]] std::variant<RHI::GraphicsPipelineHandle, ForwardFailure> PrepareEditorOverlay(
            ForwardFrame &frame, const PreparedView &view, std::optional<Scene::EntityHandle> selection);
        /// @brief 开始汇总本帧需求和显示资源结果. 槽忙时继续沿用最近一次规划的事实.
        void BeginShaderRequests() noexcept;
        /// @brief 本帧须已登记原生键, 候选覆盖全部键, 各路显示输入已通过规划, 且有空间记录旧表.
        [[nodiscard]] bool ShaderCandidateReady() const noexcept;
        /// @brief 在本帧所有需求已收集且尚未冻结帧槽时, 以刚观察的源修订核对并提交完整候选.
        void PublishShaderPreparation(std::uint64_t request = 0,
            std::optional<Shader::ReloadResult> result = {}) noexcept;
        [[nodiscard]] ShaderPreparationStatistics ShaderStatistics() const noexcept;
        /// @brief 仅供本轮图录制时核对原失败角色和固定槽. 只读已冻结表和需求, 不发起补备.
        [[nodiscard]] bool MatchesActiveShader(ShaderFailureKey key, const RHI::GraphicsPipeline *pipeline) const noexcept;
        /// @brief 将本次原生边界的首错附加到候选, 错误持有随候选身份保留.
        void RecordShaderDiagnostic(const Core::BoundedText &reason) noexcept;

    private:
        friend class ForwardFrame;
        /// @brief 本次核算使用的屏幕效果和预览附件. 无需求的效果保持关闭.
        struct AttachmentEffects
        {
            bool heightFog = false;
            bool surfacePreview = false;
            bool ambientOcclusion = false;
            bool contactShadows = false;
            bool reflectionCapture = false;
            bool reflectionTrace = false;
            bool depthOfField = false;
            bool bloom = false;
            bool explicitRefractionBackground = false;
            bool editorOverlay = false;
            bool selectionCoverage = false;
            bool viewportPick = false;
            bool placement = false; ///< 仅有单点整数附件, 不计全屏 ID 与私有深度.
        };

        /// @brief 基础布局通过 CheckAttachments 后, 按实际批次和本次启用的效果核算单 View 附件总量.
        /// 折射背景按源矩形逐级计费. 仅折射 Draw 需要后段 D32. 单独的背景读者由图活性结算.
        /// 景深中间级按有效矩形派生, 最终镜头色和雾后色占完整渲染画布.
        /// 仅在当前程序代和参数均可用于出图时计入雾目标. 表面预览与普通色共享同一笔额度.
        [[nodiscard]] static std::optional<ForwardFailure> CheckPreparedAttachmentBytes(
            const Detail::ForwardFrameData &data, const ViewLayouts &layouts, ViewResourceNeeds needs,
            DisplaySettings display, AttachmentEffects effects, const PreparedSurfacePreview *preview = nullptr) noexcept;

        /// @brief 设备准备器首次接管前的当前请求与回执. 更新的修订撤销旧回执, 设备失败后仍可交接.
        struct InitialShaderPreparation
        {
            std::uint64_t request{};
            std::optional<Shader::ReloadResult> result;
            std::optional<ForwardFailure> deviceFailure;
        };

        /// @brief 由首份当前回执或首个有效 View 触发设备装配. 失败时保留请求与回执供恢复.
        [[nodiscard]] bool InitializeResources() noexcept;

        RHI::Device &m_Device;
        ForwardPackagePaths m_Packages;
        std::uint32_t m_MaxTextureSize;
        std::uint32_t m_MaxAttachmentSize;
        std::uint32_t m_UniformAlignment;
        Core::BoundedText m_ShaderDevice;
        ShaderPreparationLimits m_ShaderLimits;
        std::optional<InitialShaderPreparation> m_InitialShaders{std::in_place};
        std::unique_ptr<Detail::ForwardDevice> m_Resources;
    };
}
