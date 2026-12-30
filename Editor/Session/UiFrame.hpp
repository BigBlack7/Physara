#pragma once

/// @file
/// @brief 编辑器封存帧的拥有型准备值, 当前槽的图绑定及同次执行的接受回执.
/// Runtime 负责目标初始化, 图编译执行和宿主交接, UI 只声明依赖并确认自己的请求.

#include <array>
#include <filesystem>
#include <memory>
#include <optional>
#include <string_view>
#include <variant>
#include <vector>

#include <Core/Error.hpp>
#include <Core/Identity.hpp>
#include <Renderer/View.hpp>

namespace Physara::Core
{
    class Diagnostics;
}

namespace Physara::Editor
{
    namespace Detail
    {
        struct UiFrameData;
        class UiRenderer;
    }

    /// @brief 从运行模块定位的程序资源. 路径和诊断仅在创建期间借用.
    /// @pre directory 为从实际程序位置取得的绝对图标目录. 会话不查找项目中的同名文件.
    struct UiIconSource
    {
        std::filesystem::path directory;
        Core::Diagnostics &diagnostics;
    };

    /// @brief 设备由宿主持有, 包路径只在创建期间借用, mainView 为稳定逻辑身份.
    struct UiRendererDesc
    {
        RHI::Device &device;
        const std::filesystem::path &packagePath;
        Renderer::ViewId mainView;
        const UiIconSource *icons = nullptr; ///< 未提供时使用原文字界面.
    };

    struct UiTextureTag;
    /// @brief 普通图消费匹配候选或带原因的占位. 安全图只读同一 View 的旧输出.
    enum class UiFrameMode : std::uint8_t
    {
        Normal, ///< 解析当前请求匹配的候选, 完整接受后可确认 View.
        SafeUi ///< 失败主图未 Open 时的独立图, 只读旧输出且没有 View 发布资格.
    };

    /// @brief 只描述最近一次窗口交接, 不用离屏输出推断主视口可见.
    enum class FrameImage : std::uint8_t
    {
        Unconfirmed, NoViewport, Placeholder, Retained, TestPattern, Current
    };

    /// @brief Runtime 在本轮呈现结算后交给工作区的值. 未确认交换时使用缺省值.
    /// 工作区下一轮读取此快照. Current 必须匹配同票的场景记录, 输入资格由会话另行核对.
    struct FrameDisplay
    {
        FrameImage image = FrameImage::Unconfirmed;
        std::uint64_t ticket{}; ///< 本轮成功交换的窗口票据.
        std::optional<Renderer::PreviewCoverage> rejectedCoverage; ///< 只说明这次准备拒绝, 不属于保留图.
        std::optional<Renderer::ShadowPlanReason> shadowFallback; ///< 已显示基础模式, 但请求的阴影组不可用.
        std::uint64_t retainedScene{}; ///< 交换时实际读到的旧场景票据. 旧测试图不具有场景票据.
    };

    /// @brief 普通尝试仍可能带首错. 作为故障记录时, Normal 表示后续已恢复, Failed 表示仍待确认.
    enum class FrameRecovery : std::uint8_t
    {
        Normal, SafeUi, Cancelled, Stopped, Superseded, PreviousDocument, Failed
    };

    /// @brief 按失败发生的阶段决定恢复条件. UI 准备失败不要求主视口产生场景色.
    enum class FrameFailureSource : std::uint8_t { Window, Viewport };

    /// @brief 独立出口的最近失败. 只有同一请求的发布票据能确认恢复, 撤回或修改请求只使它退出活动提示.
    struct OffscreenDiagnostic
    {
        Scene::SceneId scene;
        Renderer::ViewportRequest request;
        Core::BoundedText detail;
        Core::BoundedText document;
        FrameRecovery recovery = FrameRecovery::Failed;
        std::uint64_t submission{}; ///< 仅在同一离屏请求恢复后记录对应的出口票据.
        std::uint64_t record{}; ///< 会话内的故障记录号, 标题与恢复状态不参与复制操作的身份.
    };

    /// @brief 主视口请求的来源. 仅布局代不足以区分另一个文档或同一布局下的编辑.
    struct FrameSubject
    {
        Scene::SceneId scene;
        Renderer::ViewId view;
        // content 取自 Scene 渲染内容代. 其余依次为 View 比例请求代, 相机代, 文档代和阴影请求代.
        std::uint64_t content{}, layout{}, camera{}, settings{}, shadows{};
        Renderer::PreviewMode preview{};
        bool operator==(const FrameSubject &) const = default;
    };

    /// @brief 保留最近失败的原始正文及来源, 不借用帧内资源. 正常恢复只更新处置状态.
    struct FrameDiagnostic
    {
        Core::BoundedText primary;
        std::optional<Core::BoundedText> additional;
        FrameRecovery recovery;
        FrameSubject subject;
        Core::BoundedText document; ///< 首错发生时的路径或未命名标识. 文档判等使用 subject.scene.
        bool needsViewport{}; ///< 为真时, 仅窗口交换还不足以解除此故障.
        std::uint64_t ticket{}; ///< 首错当轮的窗口票据, 可属于安全 UI. 未确认时为零.
        std::uint64_t record{}; ///< 新故障取得独立记录号. 未提交的故障也可有相同正文和零票据.

        /// @brief 历史保留可查, 不再占用当前状态栏. 停止原因不能由后续界面帧解除.
        [[nodiscard]] bool Historical() const noexcept
        {
            return recovery == FrameRecovery::Normal || recovery == FrameRecovery::PreviousDocument ||
                   recovery == FrameRecovery::Superseded;
        }
    };

    /// @brief 本会话的槽位和不复用的代, 与当前图的资源身份及原生纹理名无关.
    using UiTextureId = Core::Identity<UiTextureTag>;
    using UiTextureResult = std::variant<UiTextureId, Core::BoundedText>;

    /// @brief 外部 owner 提供的有效内容和进出状态, 范围用于当帧规范导入和采样.
    struct UiTextureImport
    {
        Renderer::ImportState states;
        Renderer::TextureRange range;
    };

    /// @brief 当前图中的规范纹理版本. 多个 token 可以引用同一个版本及范围.
    struct UiFrameTexture
    {
        Renderer::TextureId texture;
        Renderer::TextureRange range;
    };

    /// @brief 准备时可预生成标签, 由当前图选择与实际绑定相符的一种.
    enum class SurfacePreviewIssue : std::uint8_t { None, Unavailable, PoolCapacity, UploadCapacity, Omitted };

    /// @brief 当前预览所选深度级或最终 AO 的像素范围.
    struct SurfacePreviewLevel
    {
        std::uint32_t mip;
        Renderer::ViewExtent extent;
        bool ambientOcclusion = false;
    };

    /// @brief 当前候选的栅格, 图像元数据及占位原因. reason 只借用到本次 Prepare 返回.
    /// 显式传入空 reason 时, EditorSession 才按本轮视口可见性和候选状态补齐占位文字. 非空正文只在本次尝试有效.
    /// 类型化通道按转换后的 raster 拟合图像, typed 另带源尺寸. 失败时只尝试提交标签, 几何或上传额度不足可省略.
    struct SurfacePreviewInput
    {
        Renderer::ViewExtent raster;
        std::string_view reason = "Waiting for the matching surface";
        SurfacePreviewIssue issue = SurfacePreviewIssue::Unavailable;
        std::optional<SurfacePreviewLevel> level;
        std::optional<Renderer::TypedPreviewInfo> typed;
    };

    /// @brief 返回固定额度提示. 其它状态由具体失败正文或当前图像解释.
    [[nodiscard]] constexpr std::string_view SurfacePreviewCapacityMessage(SurfacePreviewIssue issue) noexcept
    {
        switch (issue)
        {
        case SurfacePreviewIssue::PoolCapacity: return "Surface preview exceeds the available graph pool capacity";
        case SurfacePreviewIssue::UploadCapacity: return "Surface preview upload capacity unavailable";
        default: return {};
        }
    }

    /// @brief 最近一次已接受的表面预览身份. 只用于历史标记, 不保存图资源或当前失败原因.
    struct SurfacePreviewStatus
    {
        Renderer::SurfacePreviewMode mode;
        Renderer::OpaquePath path = Renderer::OpaquePath::Forward;
        std::uint64_t submission{};
        std::uint32_t mip{};
        Renderer::ViewExtent mipExtent; ///< 所选层级或最终 AO 的像素尺寸, 其它通道为零.
        std::uint64_t viewGeneration{}; ///< 同一正常颜色代, 对应图像标签所用的 View 帧号.
        Scene::SceneId scene;
        Renderer::ViewId view;
        std::optional<Renderer::TypedPreviewInfo> typed;
        /// 原提交使用的线性灰阶端点. 后继控件的草稿不改变这份回执.
        Renderer::PreviewRange range;
    };

    /// @brief 当前槽使用期的解析表. Reset 只可在结束候选图或同槽真实完成后调用.
    /// @note 表项不进入跨帧 registry. 旧图的索引即使相同, 也不能用于新图代.
    struct FrameSlotUiFrameBindings
    {
        /// @brief token 到当前生产版本的映射. 空 token 专用于共享诊断占位.
        struct Token
        {
            UiTextureId token;
            UiFrameTexture value;
        };
        std::uint64_t graphGeneration = 0;
        std::vector<Token> tokens = std::vector<Token>(0); ///< 包含上传候选及已解析身份, 不代表全部会被采样.
        std::vector<UiFrameTexture> sampled = std::vector<UiFrameTexture>(0); ///< 普通可见 draw 的去重读取, 顺序即绑定索引.

        /// @brief 清除本图的身份和读取, 保留容量供后续安全使用期复用.
        void Reset() noexcept;
        /// @brief 按准备时的图代读取去重采样. 代或索引不匹配时返回空.
        /// @note 返回指针借用到表被修改或销毁, 不持有物理资源.
        [[nodiscard]] const UiFrameTexture *Find(std::uint64_t generation, std::size_t index) const noexcept;
    };

    /// @brief 同图执行和关闭提交后的回执, 计划和输出只在 Finish 中借用.
    /// @pre commands, plan, outputs 和 ticket 来自本准备值的同一次图执行和提交.
    /// @note executedWithoutErrors 包含 Close, Execute 诊断及宿主 colorValid, 前缀票据不足以确认.
    struct UiSubmission
    {
        RHI::CommandList &commands;
        const Renderer::CompiledGraphPlan &plan;
        const Renderer::GraphExecutionOutputList *outputs = nullptr;
        std::uint64_t ticket = 0;
        bool executedWithoutErrors = false;
    };

    /// @brief 准备值中实际可录制的手柄状态, 经正常提交后才用于输入.
    enum class GizmoPresentation { Absent, Drawn, GeometryCapacity, UploadCapacity };

    /// @brief 返回正常票据上省去手柄的容量原因. 其它状态没有容量说明.
    [[nodiscard]] constexpr std::string_view GizmoCapacityMessage(GizmoPresentation state) noexcept
    {
        switch (state)
        {
        case GizmoPresentation::GeometryCapacity: return "Viewport gizmo exceeds the Editor UI geometry budget";
        case GizmoPresentation::UploadCapacity: return "Viewport gizmo omitted to fit Graphics upload capacity";
        default: return {};
        }
    }

    /// @brief 持有本轮请求和绘制值, 借用帧槽已复制的载荷, 最多向一张图声明一次.
    /// 普通外部驻留引用保留准备时的原纹理和导入事实, 后续注销不影响本准备值构图.
    /// @note owner 线程调用. 下一次 Advance 或会话销毁取消尚未确认的准备值.
    /// 候选图须在准备值及载荷失效前结束执行, GPU 已发依赖由 RHI 包继续保活.
    class PreparedUiFrame final
    {
    public:
        /// @brief 析构或移动赋值替换活动准备值时, 取消尚未确认的请求和临时身份.
        ~PreparedUiFrame();
        PreparedUiFrame(PreparedUiFrame &&) noexcept;
        PreparedUiFrame &operator=(PreparedUiFrame &&) noexcept;
        PreparedUiFrame(const PreparedUiFrame &) = delete;
        PreparedUiFrame &operator=(const PreparedUiFrame &) = delete;

        /// @brief 至少一条普通可见 draw 引用本轮 View 候选, 用于接受提交后的 View 发布判断.
        [[nodiscard]] bool UsesViewOutput() const noexcept;
        /// @brief 取得可见手柄命令状态或其容量拒绝原因. 调用方在 Finish 前取值.
        [[nodiscard]] GizmoPresentation Gizmo() const noexcept;
        /// @brief 封存帧内至少一条有效普通 draw 采样同 View 的表面预览角色.
        [[nodiscard]] bool UsesSurfacePreview() const noexcept;
        /// @brief 整图上传额度不足时, 若有存活的资产预览写入, 在本封存帧的重建中顺延新预览上传.
        /// @pre 仅在同图编译后且尚未录制时调用. 返回 true 后放弃本候选, 不确认任何请求.
        /// @return 仅在同代计划有可顺延的写入时置位并返回 true. 准备已失效或无此写入时不改变请求.
        /// @note 标记只影响像素上传, 不改封存的几何或已驻留的身份. 下次布局交付需求时解除.
        [[nodiscard]] bool DeferAssetPreviewUploads(const Renderer::CompiledGraphPlan &plan) noexcept;
        /// @brief 指定预览选项因 UI 几何预算被排除. 仅通过像素裁剪并生成的候选参与此准入.
        /// @note 构图时按实际选项查询. 同帧的备用标签可以有不同的准入结果.
        [[nodiscard]] bool SurfacePreviewGeometryRejected(SurfacePreviewIssue issue) const noexcept;
        /// @brief 返回本次 UI 为指定标签使用的原始原因, 供省略诊断使用.
        /// @return Unavailable 返回本次准备保存的原因, 容量标签返回对应的固定正文, 没有对应标签时返回空串.
        /// @note 借用到准备值被消费或取消. 如需随提交票据记录, 在构图时复制正文.
        [[nodiscard]] std::string_view SurfacePreviewLabelReason(SurfacePreviewIssue issue) const noexcept;
        /// @brief 返回普通 UI 和指定预览选项的投影, 顶点及索引字节. None 对应实际图像, Omitted 只含普通 UI.
        /// @note 指定选项没有可绘区段时, 结果与 Omitted 相同.
        [[nodiscard]] std::array<std::size_t, 3> GeometryUploadBytes(SurfacePreviewIssue issue) const noexcept;
        /// @brief 按本轮请求数预留图对象上界, 载荷 arena 由 Prepare 单独预留.
        [[nodiscard]] std::size_t GraphStorageBytes() const noexcept;
        /// @brief 在场景缓冲上传前提交 UI 的纹理生产者. 如需声明后续 UI, 使用同图及相同绑定表.
        /// @pre 本准备值尚未声明纹理, target 属于当前图且 bindings 为空; 同一准备值只声明一次.
        /// @note 提前声明只建立生产者和图代, 不确认上传; 失败后放弃整图并取消准备值.
        [[nodiscard]] Renderer::GraphFailure DeclareTextureUploads(Renderer::RenderGraph &graph,
            Renderer::TextureId target, FrameSlotUiFrameBindings &bindings, std::vector<Renderer::GraphUpload> &uploads);
        /// @brief 追加纹理/几何上传和 Raster, 返回原窗口对象的合成版本.
        /// @pre bindings 为本次图的空表或已通过 DeclareTextureUploads 追加的表, diagnostics 借用至执行结束.
        /// color 是本图已初始化的窗口目标. 若 UsesViewOutput 为 true, diagnostic 是该视口实际采样的颜色.
        /// @param transientViewport 为 true 时 diagnostic 是本图编辑合成色, 物理显示色由调用方独立导出.
        /// @param surfacePreview 同一普通主 View 的诊断颜色版本. 有效时保留预览图像的绘制命令.
        /// @param previewIssue 缺少诊断颜色时选择本图的原因标签, 用已有字体绘制到预览画布.
        /// @note 只形成 CPU 声明. 回调仍借用本准备值的投影和回执地址, Finish/Cancel 前须结束图执行.
        /// 失败不回滚已追加的声明, 调用方须放弃候选图并取消准备值, 重试使用新准备值.
        [[nodiscard]] Renderer::GraphResult<Renderer::TextureId> BuildGraph(
            Renderer::RenderGraph &graph, Renderer::TextureId color, Renderer::TextureId diagnostic,
            FrameSlotUiFrameBindings &bindings, std::vector<Renderer::GraphUpload> &uploads,
            Renderer::GraphExecutionDiagnostics diagnostics, Renderer::TextureId surfacePreview = {},
            SurfacePreviewIssue previewIssue = SurfacePreviewIssue::Unavailable, bool transientViewport = false);
        /// @brief 按存活终结 Pass 和成功导出逐项确认请求, 同时消费准备值.
        /// @return 回执匹配且完整颜色被接受时为 true, 不表示 GPU 已完成.
        /// @note 不匹配回执也会取消并消费活动准备值. 已被 Advance 取消的值直接返回 false.
        [[nodiscard]] bool Finish(const UiSubmission &submission) noexcept;
        /// @brief 撤销本轮临时 token 并释放准备值持有的引用, 不撤销图已导入或 RHI 已发的引用.
        /// @note 已发命令仍由调用者关闭并提交或受控退出.
        void Cancel() noexcept;

    private:
        friend class Detail::UiRenderer;
        explicit PreparedUiFrame(std::unique_ptr<Detail::UiFrameData> data) noexcept;
        std::unique_ptr<Detail::UiFrameData> m_Data;
    };

    /// @brief 空值表示没有封存 UI, 其余为可构图的准备值或有界准备失败.
    using PrepareUiResult = std::variant<std::monostate, PreparedUiFrame, Core::BoundedText>;
}
