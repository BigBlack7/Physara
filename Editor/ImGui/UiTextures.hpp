#pragma once

/// @file
/// @brief 私有 UI 纹理注册表和逐请求上传协议. 图身份只保存在当前准备值及帧槽中.

#include <array>
#include <optional>
#include <span>
#include <vector>

#include <imgui.h>
#include "EditorIcons.hpp"
#include "Session/UiFrame.hpp"

namespace Physara::Editor::Detail
{
    /// @brief 按固定 ImGui 的 64 位 ImTextureID 协议编码槽位和代, 不编码 RHI 指针.
    [[nodiscard]] ImTextureID EncodeUiTexture(UiTextureId id) noexcept;

    /// @brief 资产预览独占的托管图像. 布局先读上次规划的原因, 再交付本轮需求.
    /// @note 图像地址同时标识 ImGui 命令和可选请求. 从交付到解除托管关联期间不能搬移图像.
    /// deferred 借用静态原因文本. deferUpload 是同一帧后续准备的输入, 下轮借出图像时清除.
    struct UiPreviewTexture
    {
        ImTextureData image;
        const char *deferred{};
        // 同一预览键在 Assets 和当前选择器各至多一行. 共享像素和上传, 每个列表独立替换自己的矩形.
        std::array<ModelIconFallback, 2> modelFallbacks{};
        bool deferUpload{}; ///< 整图准入要求本封存帧让出上传额度. 仅影响尚未接受的像素请求.
    };

    /// @brief 请求元数据借用到确认, 紧密 RGBA8 像素借用当前帧槽, 终结 Pass 用于逐项确认.
    struct UiTextureUpload
    {
        ImTextureData *request = nullptr;
        UiTextureId created;
        bool preview{};
        RHI::TextureHandle target; ///< 独立执行路径更新的原对象.
        Renderer::GraphRetainedResource retainedTarget; ///< 池路径更新的原代, 用于向本图登记可写导入.
        RHI::TextureSlice region;
        std::span<const std::byte> pixels;
        Renderer::GraphTextureWrite written;
        [[nodiscard]] std::size_t ByteCount() const noexcept;
        [[nodiscard]] bool Updates() const noexcept { return bool(target) || bool(retainedTarget); }
    };

    /// @brief 同次准备的请求集合. bytes 只计托管像素, 占位使用静态像素并由存活计划单独记账.
    struct UiTextureUploads
    {
        std::vector<UiTextureUpload> items = std::vector<UiTextureUpload>(0);
        std::size_t bytes = 0;
        const ImTextureData *deferredIcons = nullptr; ///< 额度不足时本批仅略过该装饰图集的命令.
        std::vector<const UiPreviewTexture *> deferredPreviews; ///< 未准入的预览图像命令, 不含原文字和命中区.
        bool usesPlaceholder = false;
        bool reportedPlaceholder = false; ///< 本批首个纹理解析失败是否已触发告警. 有效预览沿独立的状态标签路径处理.
        Renderer::GraphTextureWrite placeholder;
    };

    /// @brief 视口解析状态及共享占位原因. RetainedOutput 只加标签, 仍采样已接受的旧图像.
    /// 源自当前 View 的等待和拒绝原因可与旧图标签同时出现. ShaderPending 表示所需 Pipeline 尚在准备.
    enum class UiFallback : std::uint8_t
    {
        None, InvalidIdentity, MissingOutput, UploadPending, InvalidExtent, TextureSizeLimit, DiagnosticBudget,
        CameraUnavailable, InvalidProjection, InvalidImageRect, InvalidSampling, ScenePreparationFailed,
        ScenePipelineUnavailable, ShaderPending, SceneResidencyPending, SceneResidencyLimit, SceneAttachmentLimit,
        SceneUnsupported, SceneUploadLimit, RetainedOutput, FrameFailed, SceneLightTableRejected,
        EnvironmentPending, EnvironmentRejected, DisplayUnavailable
    };

    /// @brief 成功准备的外部驻留引用. 普通资源持有原对象, 托管别名持有原池租用和导入事实.
    /// 注销只阻止后续准备的新解析.
    /// @note 不保存 GraphId 或 BindingSet. 构图导入后由图继续保活, 已发访问再沿 RHI 包退休.
    struct UiResidentSnapshot
    {
        UiTextureId token;
        RHI::TextureHandle texture;
        UiTextureImport imported;
        Renderer::GraphRetainedResource retained;
    };

    /// @brief 仅在封存帧解析期间借用 View 显示色及主视口命令. 独立 Image 同样参与颜色消费.
    /// residents 独立持有外部引用, 解析成功后移交批次, 准备失败时随本值释放.
    struct UiFrameBindings
    {
        const Renderer::ViewOutput *output = nullptr;
        UiFallback missingView = UiFallback::MissingOutput; ///< 无本 View 输出时使用的占位原因.
        bool usesDiagnostic = false; ///< 有可见 draw 读普通显示色, 包括测试图或场景色. Runtime 据此判断主 View 能否发布.
        bool usesSurfacePreview = false; ///< 诊断 Image 的消费独立于普通视口的接受条件.
        const ImDrawCmd *viewportDraw = nullptr;
        UiFallback viewportFallback = UiFallback::None;
        std::vector<UiResidentSnapshot> residents = std::vector<UiResidentSnapshot>(0);
    };

    /// @brief 会话持久身份及已接受物理纹理. 准备失败撤销临时 token, GPU 引用由 RHI 持有.
    class UiTextures final
    {
    public:
        static constexpr int MaxTextureSize = 2048;
        explicit UiTextures(RHI::Device &device) noexcept : m_Device(device) {}
        /// @brief 建立共享布局, 投影缓冲和采样器. 部分失败的句柄由本对象析构收拢.
        [[nodiscard]] std::optional<Core::BoundedText> Initialize(const RHI::BindingLayoutDesc &layout);
        [[nodiscard]] RHI::BindingLayout *GetLayout() const noexcept { return m_Layout.Get(); }
        [[nodiscard]] RHI::Buffer *GetProjectionBuffer() const noexcept { return m_Projection.Get(); }
        [[nodiscard]] RHI::Sampler *GetSampler() const noexcept { return m_Sampler.Get(); }

        /// @brief 保存外部纹理强引用及 owner 提供的导入事实, 不在注册阶段创建采样绑定.
        /// @pre texture 属于本会话设备, imported 描述已定义的单 mip 颜色范围及真实进出状态.
        /// @note 任一仍登记的同对象池条目都可提供别名来源. 导入事实匹配后复制只读租用, 冲突时不分配新 token.
        [[nodiscard]] UiTextureResult RegisterResident(RHI::Texture &texture, UiTextureImport imported);
        /// @brief 仅停止外部驻留项的新解析. 已准备快照继续保活, 托管请求和 View 项不能经此入口移除.
        [[nodiscard]] bool UnregisterResident(UiTextureId id) noexcept;
        /// @brief 为有效 View 的指定输出角色分配会话 token. 图像换代时沿用该 token, 帧内解析当次纹理版本.
        [[nodiscard]] UiTextureResult RegisterView(Renderer::ViewId view, Renderer::ViewOutputRole role);
        /// @brief 校验全部请求并结束逻辑销毁, 未使用上传仍可在后续图中裁剪.
        /// @pre 使用当前上下文封存的绘制数据. 非空 icons 独立传入, 不得同时出现在 drawData.Textures 中.
        /// @param icons 当前 renderer 的不可变装饰图集, 仅在有实际消费且其它请求已准入后规划.
        /// @param usesIcons 首次创建时是否已有直接采样图集的可见命令. 模型备用图块在预览规划后另查.
        /// @param previews 由资产面板按优先级交付的本帧可见纹理, 借用到准备结束.
        /// @note 顺延项借用原缓存对象到几何准备结束, 用于匹配图像并查找备用标识. 不安装临时身份.
        /// 已处理的逻辑销毁不会随后续准备失败回滚, 仍持有像素的预览可以申请新代.
        [[nodiscard]] std::optional<Core::BoundedText> PlanUploads(const ImDrawData &drawData,
            UiTextureUploads &uploads, ImTextureData *icons, bool usesIcons,
            std::span<UiPreviewTexture *const> previews = {});
        /// @brief 只复制像素并安装临时逻辑身份, 原生纹理留到图执行时创建.
        [[nodiscard]] std::optional<Core::BoundedText> PrepareUploads(UiTextureUploads &uploads,
                                                                     Core::FrameArena &arena);
        /// @brief 核对元数据与 token 是否仍关联, 不表示像素已上传或请求已获接受.
        [[nodiscard]] bool HasManagedTexture(const ImTextureData &source) noexcept;
        /// @brief 返回当前可用 token, 无效 token 表示共享占位, nullopt 表示必需字体缺失.
        /// 外部驻留项按 token 去重保存拥有型快照, 随成功准备值移交到批次.
        [[nodiscard]] std::optional<UiTextureId> Resolve(const ImDrawCmd &draw, UiTextureUploads &uploads,
                                                        UiFrameBindings &bindings);
        /// @brief 声明创建和局部更新, 将更新后的当前版本登记到帧槽映射.
        [[nodiscard]] Renderer::GraphFailure DeclareUploads(Renderer::RenderGraph &graph, UiTextureUploads &uploads,
            FrameSlotUiFrameBindings &bindings, std::vector<Renderer::GraphUpload> &writes);
        /// @brief 从规范导入的当前写版本解析 token. 不把 ImportTexture 返回的版本零当成最新内容.
        /// @param surfacePreview 当前图的诊断颜色. 合成器在缺色时先换成标签绘制, 标签使用字体 token.
        /// @pre 若调用方直接解析缺色的预览 token, bindings 中必须已有共享占位条目.
        /// @param residents 本批准备时捕获的驻留快照, 构图不再要求这些 token 仍在 registry 中.
        [[nodiscard]] Renderer::GraphResult<UiFrameTexture> ResolveGraph(Renderer::RenderGraph &graph,
            UiTextureId token, Renderer::TextureId diagnostic, Renderer::TextureId surfacePreview,
            FrameSlotUiFrameBindings &bindings,
            std::span<const UiResidentSnapshot> residents);
        /// @brief 只确认同一成功执行中存活的终结写. 取消和裁剪均撤销尚未发布的 token.
        /// @pre 非空 submission 已由 PreparedUiFrame 核对整图成功, 非零票据及有效 outputs.
        /// @note 空回执撤回临时身份, 不撤销已发 GPU 写入. 重试所需像素由各自的字体, 缩略图或图标对象保留.
        void Finish(const UiTextureUploads &uploads, const UiSubmission *submission) noexcept;
        /// @brief 在 ImGui context 销毁前清除全部托管元数据关联, GPU 引用仍沿原提交退休.
        void Detach() noexcept;
        /// @brief 调用方已结束这份自持图像的 UI 帧借用, 由原提交继续保活纹理.
        /// @note 调用可结束该纹理代的新解析. 像素尚有效时, 后续可按 ImGui 协议申请新代.
        void Destroy(ImTextureData &source) noexcept;

    private:
        /// @brief 注册表按稳定 token 持有外部或托管纹理. View 项只保存身份和输出角色.
        /// @note WantCreate 先占用逻辑预算. 匹配提交后, 池对象由 retained 持有, 其它对象由 texture 持有.
        struct Entry
        {
            UiTextureId id;
            RHI::TextureHandle texture;
            UiTextureImport imported;
            ImTextureData *managed = nullptr;
            std::size_t managedBytes = 0;
            bool preview{};
            Renderer::ViewId view;
            Renderer::ViewOutputRole role = Renderer::ViewOutputRole::DisplayColor;
            Renderer::GraphRetainedResource retained;
            [[nodiscard]] RHI::Texture *Texture() const noexcept { return retained ? retained.Texture() : texture.Get(); }
        };
        /// @brief 本次 CPU 解析的借用结果. 两字段均为空表示必需字体缺失, 由调用方拒绝整批.
        struct Sample
        {
            const Entry *entry = nullptr;
            UiFallback fallback = UiFallback::None;
        };

        [[nodiscard]] Entry *Find(UiTextureId id) noexcept;
        /// @brief 按命令身份选择真实采样或占位原因, 不在此创建 GPU 绑定或确认请求.
        [[nodiscard]] Sample FindSample(const ImDrawCmd &draw, const UiFrameBindings &bindings) noexcept;
        /// @brief 为解析失败的图像选择共享占位, 并向设备回调报告本批首个真实失败.
        void Placeholder(UiTextureUploads &uploads, UiFallback reason) const;
        /// @brief 从固定槽表分配不复用的代, 并接管条目强引用及托管字节记账.
        [[nodiscard]] UiTextureResult Register(Entry entry);
        /// @brief 仅解除 CPU 注册和预算. 已封存或已发引用继续由各自 owner 持有.
        void Erase(Entry &entry) noexcept;
        /// @brief 尝试为当前创建腾出额度, 返回实际释放的逻辑槽数. 未满足全部缺口时保持原登记.
        /// @param previews 本帧借用的完整集合, 包括已被后续需求替换但仍有绘制命令的图像.
        /// @param missingSlots 计入已规划的创建后仍缺的槽数. 可以仅缺字节而不缺槽.
        /// @param bytes 此次创建所需的总字节数, 含义与槽数缺口不同.
        /// @param remainingResident 试算成功时增加实际回收的字节, 由调用方另扣本次创建的用量.
        [[nodiscard]] std::size_t ReclaimIdlePreviews(std::span<UiPreviewTexture *const> previews,
            std::size_t missingSlots, std::size_t bytes, std::size_t &remainingResident) noexcept;
        /// @brief 校验一次完整创建或局部更新. 准入时记录并扣减相应额度, 暂不复制像素.
        /// @return 非空错误拒绝本批. 可选项顺延时只登记到 deferredPreviews, 同样返回空错误.
        [[nodiscard]] std::optional<Core::BoundedText> PlanUpload(ImTextureData &source, UiTextureUploads &uploads,
            std::size_t &remainingResident, UiPreviewTexture *preview = nullptr,
            std::span<UiPreviewTexture *const> previews = {});

        RHI::Device &m_Device;
        RHI::BindingLayoutHandle m_Layout;
        RHI::BufferHandle m_Projection;
        RHI::SamplerHandle m_Sampler;
        RHI::TextureHandle m_Placeholder;
        Renderer::GraphRetainedResource m_RetainedPlaceholder;
        std::array<Entry, 64> m_Entries;
        std::size_t m_ManagedBytes = 0;
    };
}
