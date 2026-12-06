#pragma once

/// @file
/// @brief 定义构图阶段与后续编译共用的值类型.
/// 资源记录保存描述和导入事实, Pass 记录保存逐版本的用途, 写入效果及前一版本.

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include <RHI.hpp>

#include "Core/Error.hpp"
#include "Core/Identity.hpp"

namespace Physara::RHI
{
    struct GraphicsResourceUse;
}

namespace Physara::Renderer
{
    class RenderGraph;
    class PassBuilder;
    namespace Detail
    {
        class GraphExecutor;
        struct GraphPoolEntry;
    }
    struct GraphTextureTag;
    struct GraphBufferTag;
    struct GraphPassTag;

    /// @brief 某资源的图内身份和逻辑版本. 只有创建, 有权导入或写入的调用方取得写权限.
    /// @note 从身份和版本构造只读引用. 比较只看内容身份, 同一版本的读写引用共享同一资源.
    template <typename Tag>
    class GraphId
    {
        Core::Identity<Tag> m_Identity;

    public:
        std::uint32_t version = 0; ///< 版本 0 表示创建或导入时的内容. 每次成功写声明产生后继版本.
        constexpr GraphId() noexcept = default;
        constexpr GraphId(Core::Identity<Tag> identity, std::uint32_t versionNumber) noexcept
            : m_Identity(identity), version(versionNumber) {}

        /// @brief 仅区分空值. 所属图, 索引和已发布版本由图验证.
        [[nodiscard]] constexpr bool IsValid() const noexcept { return m_Identity.IsValid(); }
        [[nodiscard]] constexpr Core::Identity<Tag> Identity() const noexcept { return m_Identity; }
        /// @brief 该引用可用于声明或解析写入. 调用方仍须匹配图代, 版本, 用途和范围.
        [[nodiscard]] constexpr bool CanWrite() const noexcept { return m_CanWrite; }
        [[nodiscard]] constexpr GraphId AsReadOnly() const noexcept { return {m_Identity, version}; }
        [[nodiscard]] constexpr bool operator==(const GraphId &other) const noexcept
        {
            return m_Identity == other.m_Identity && version == other.version;
        }

    private:
        friend class RenderGraph;
        friend class PassBuilder;
        constexpr GraphId(Core::Identity<Tag> identity, std::uint32_t versionNumber, bool writable) noexcept
            : m_Identity(identity), version(versionNumber), m_CanWrite(writable) {}
        bool m_CanWrite = false;
    };

    using TextureId = GraphId<GraphTextureTag>;
    using BufferId = GraphId<GraphBufferTag>;
    /// @brief 由图代和 Pass 声明索引组成, 供生产者记录和回调入口使用.
    using PassId = Core::Identity<GraphPassTag>;

    /// @brief 图声明沿用 RHI 的分量位集. 范围必须选定明确分量, 省略范围才表示整个允许范围.
    using TextureAspect = RHI::TextureAspect;

    /// @brief mip 和 layer 使用起点与正计数, aspect 必须来自实际格式.
    /// @note 整个允许范围以省略参数表达. 显式范围不裁剪, 3D 纹理的深度不作为数组层.
    struct TextureRange
    {
        std::uint32_t firstMip = 0;
        std::uint32_t mipCount = 1;
        std::uint32_t firstLayer = 0;
        std::uint32_t layerCount = 1;
        TextureAspect aspect = TextureAspect::Color;

        bool operator==(const TextureRange &) const = default;
    };

    /// @brief Graph 的访问用途, 同时作为 Pass 查询的匹配键.
    /// StorageRead 消费已定义版本, StorageWrite 完整覆盖声明范围, StorageReadWrite 读取旧版本并产出新版本.
    /// @note 首发的普通纹理复制对 packed depth/stencil 使用两个 aspect.
    /// typed clear 可按 aspect 选择, 由编译计划单独调度.
    enum class GraphUsage : std::uint8_t
    {
        Sampled,
        ShaderRead,
        VertexBuffer,
        IndexBuffer,
        IndirectArgument, ///< 从参数 Buffer 消费命令记录. 声明的偏移和长度均为字节, 独立于顶点和索引用途.
        ConstantBuffer,
        CopySource,
        CopyDestination,
        ColorAttachment,
        DepthStencilAttachment,
        DepthStencilRead,
        StorageRead,
        StorageWrite,
        StorageReadWrite
    };

    /// @brief Storage 的方向同时约束读写版本和实际绑定的授权, 公共 RHI 状态使用同一 UAV 位.
    [[nodiscard]] constexpr bool IsStorageUsage(GraphUsage usage) noexcept
    {
        return usage == GraphUsage::StorageRead || usage == GraphUsage::StorageWrite ||
               usage == GraphUsage::StorageReadWrite;
    }

    /// @brief 写入前对范围内内容的处理. Load 保留并依赖旧内容, Clear 初始化, Discard 放弃旧值.
    enum class LoadOp : std::uint8_t
    {
        Load,
        Clear,
        Discard
    };

    /// @brief 写入后的保留策略. Store 保留产生的结果, DontCare 使所选范围的内容无效.
    enum class StoreOp : std::uint8_t
    {
        Store,
        DontCare
    };

    /// @brief Pass 对声明范围的覆盖承诺. Full 覆盖该范围的全部内容, Partial 可留下未写区域.
    enum class WriteCoverage : std::uint8_t
    {
        Partial,
        Full
    };

    /// @brief 深度与模板清除值. 只有声明选中的字段会被消费, 深度为 [0, 1] 的无量纲值.
    struct DepthStencilClear
    {
        float depth = 0.f;
        std::uint8_t stencil = 0;
    };

    /// @brief 声明所选纹理范围的写入. 对于局部复制, Load 表示保留范围内未改写的内容.
    /// @note 附件和传输 Clear 都要求 isRenderTarget, 清除值须匹配格式与所选 aspect.
    /// Load 和 Discard 使用 monostate.
    /// Full 由 Pass 保证. Store 保留已有写入效果, 本身不初始化内容.
    struct TextureWriteOps
    {
        LoadOp load = LoadOp::Discard;
        StoreOp store = StoreOp::Store;
        WriteCoverage coverage = WriteCoverage::Partial;
        std::variant<std::monostate, RHI::Color, std::uint32_t, DepthStencilClear> clearValue;
    };

    /// @brief 外部 owner 提供允许范围的进出状态与初始内容事实.
    /// @note 导入方须填写 entry 和 final. 两者都须为公共 RHI 定义的非零状态位组合.
    /// entry 用于接管外部对象时的状态跟踪, final 用于将其交还给外部 owner.
    /// contentDefined 为 true 时, 整个导入范围初始有效. 也可单独提供部分有效范围.
    struct ImportState
    {
        RHI::ResourceStates entry = RHI::ResourceStates::Unknown;
        RHI::ResourceStates final = RHI::ResourceStates::Unknown;
        bool contentDefined = false;

        bool operator==(const ImportState &) const = default;
    };

    /// @brief 最后一个 Pass 之后的外部消费用途.
    /// @note 纹理 ShaderRead 需要所选范围的同格式采样视图, packed depth/stencil 的 Readback 使用两个 aspect.
    /// Presentation 使用导入的颜色目标. VertexBuffer/IndexBuffer 仅交接外部拥有的几何区间.
    /// @note 几何出口保留声明的字节范围. 图尾状态由导入者提供.
    enum class ExportUsage : std::uint8_t
    {
        ShaderRead,
        Readback,
        Presentation,
        VertexBuffer,
        IndexBuffer
    };

    /// @brief 由图尾交接保留的物理资源, 连同其精确出口和生成录制一并持有.
    /// @note 只在设备 owner 线程检查或使用. 复制此值延续池租用, 不保存原图身份.
    /// Texture/Buffer 返回短借用. 跨录制访问须经图导入或本出口的读回入口登记.
    class GraphRetainedResource
    {
    public:
        [[nodiscard]] explicit operator bool() const noexcept { return bool(m_Entry); }
        /// @brief 核对生成本出口的提交票据和出口范围的 Close 状态. 接受时 GPU 可以仍在执行.
        [[nodiscard]] bool Accepted(std::uint64_t ticket) const noexcept;
        /// @brief 检查生产票据与最近的物理状态. 跟随可更新存储的引用还须核对当前内容覆盖.
        [[nodiscard]] bool Readable() const noexcept;
        /// @brief 复制现有持有并撤去原地更新权. 已固定的范围仍受保护, 从可写 owner 派生的读别名跟随当前内容.
        [[nodiscard]] GraphRetainedResource AsReadOnly() const noexcept
        {
            auto retained = *this;
            retained.m_OwnerWrite = false;
            return retained;
        }
        [[nodiscard]] ExportUsage Usage() const noexcept { return m_Usage; }
        /// @brief 受保留出口授予的原地更新权. 使用前仍须核对对应的接受回执.
        [[nodiscard]] bool AllowsOwnerWrite() const noexcept { return m_OwnerWrite; }
        [[nodiscard]] RHI::Texture *Texture() const noexcept;
        [[nodiscard]] RHI::Buffer *Buffer() const noexcept;
        /// @brief 将已接受的 Readback 出口登记到本设备打开的后继录制. 范围或录制不匹配时返回空.
        /// @note 取得短借用后在同一录制内复制指定范围. CPU 取数还须等复制所属提交完成.
        [[nodiscard]] RHI::Texture *ReadbackTexture(RHI::CommandList &commands, TextureRange range) const;
        [[nodiscard]] RHI::Buffer *ReadbackBuffer(RHI::CommandList &commands, RHI::BufferRange range) const;

    private:
        friend class RenderGraph;
        friend class Detail::GraphExecutor;
        [[nodiscard]] bool HasStates(const RHI::GraphicsResourceUse &use) const noexcept;
        std::shared_ptr<Detail::GraphPoolEntry> m_Entry;
        std::shared_ptr<const RHI::GraphicsResourceUse> m_Produced;
        std::shared_ptr<const TextureRange> m_ContentPin; ///< 可写对象的只读出口用它阻止相交的原地写.
        std::variant<TextureRange, RHI::BufferRange> m_Range;
        ExportUsage m_Usage = ExportUsage::ShaderRead;
        bool m_OwnerWrite{};
    };

    /// @brief 一次访问的精确版本, 已校验范围与用途.
    /// 同一组值用于追溯内容, 验证查询权限, 并交给执行期解析器定位实际对象.
    template <typename Id, typename Range>
    struct ResourceAccess
    {
        Id resource;
        Range range;
        GraphUsage usage;
    };

    using TextureAccess = ResourceAccess<TextureId, TextureRange>;
    using BufferAccess = ResourceAccess<BufferId, RHI::BufferRange>;

    /// @brief 纹理写入的前一版本和内容效果. 所选范围由关联的 access 提供.
    struct TextureWrite
    {
        TextureId previous;
        TextureWriteOps ops;
    };

    /// @brief 缓冲写入的前一版本. 声明字节区间以外的内容沿此版本继承.
    struct BufferWrite
    {
        BufferId previous;
    };

    /// @brief 无 write 表示读. 写的 access 指向新版本, Load 通过 previous 引用旧内容.
    /// 纹理的写范围以外也继承前一版本. 旧内容是否被此写读取由 ops 决定.
    /// Buffer 的读改写保留 previous 的输入依赖, 完整覆写直接定义声明的字节区间.
    template <typename Access, typename Write>
    struct ResourceUse
    {
        using AccessType = Access;
        Access access;
        std::optional<Write> write;
    };

    using TextureUse = ResourceUse<TextureAccess, TextureWrite>;
    /// @brief 跟踪实际字节访问. 已初始化的索引表可额外授权严格匹配的 SSBO 绑定范围.
    struct BufferUse
    {
        using AccessType = BufferAccess;
        BufferAccess access;
        std::optional<BufferWrite> write;
        std::optional<RHI::BufferRange> indexedBinding; ///< 只授权绑定, 不扩大 access 的内容依赖或查询范围.
    };

    using PassUse = std::variant<TextureUse, BufferUse>;

    /// @brief 最后一个 Pass 之后的外部消费, 保留所需的逻辑版本和精确范围.
    /// 编译器据此追溯活性并延长物理存储的使用区间.
    template <typename Id, typename Range>
    struct ResourceExport
    {
        Id resource;
        Range range;
        ExportUsage usage;
        bool ownerWrite = false; ///< 只给 UI 托管的可更新版本, View/历史及读回保持只读.
    };

    using TextureExport = ResourceExport<TextureId, TextureRange>;
    using BufferExport = ResourceExport<BufferId, RHI::BufferRange>;
    using GraphExport = std::variant<TextureExport, BufferExport>;

    /// @brief 由 PassId 和该 Pass 的用途索引定位写入. 版本 0 没有图内生产者.
    struct VersionProducer
    {
        PassId pass;
        std::size_t useIndex = 0;
    };

    /// @brief 图持有描述, 允许范围和外部强引用. 创建的逻辑资源不带导入引用或状态.
    /// @invariant writes[v - 1] 指向已发布版本 v 的生产者, writes.size() 为当前写版本.
    template <typename Desc, typename Range, typename Handle>
    struct ResourceDeclaration
    {
        using Description = Desc;
        using AccessRange = Range;
        using ResourceHandle = Handle;

        ResourceDeclaration(const Desc &description, Range allowed, const Handle &handle,
                            std::optional<ImportState> state)
            : desc(description), range(allowed), imported(handle), importState(state)
        {
        }

        Desc desc;
        Range range;
        Handle imported;
        std::optional<ImportState> importState;
        std::vector<Range> initialContent = std::vector<Range>(0); ///< 规范化的版本 0 部分内容.
        GraphRetainedResource retained; ///< 原图的池租用. 本图仍使用自己的版本和权限.
        std::shared_ptr<const RHI::GraphicsResourceUse> importUse; ///< 构图时经接受的逐单元状态.
        std::vector<VersionProducer> writes = std::vector<VersionProducer>(0);
    };

    using TextureDeclaration = ResourceDeclaration<RHI::TextureDesc, TextureRange, RHI::TextureHandle>;
    using BufferDeclaration = ResourceDeclaration<RHI::BufferDesc, RHI::BufferRange, RHI::BufferHandle>;

    /// @brief 供编译读取的已发布 Pass. 名称仅用于诊断, uses 按 setup 的声明顺序保存.
    /// @invariant 生产者和读回记录的用途索引均指向同一份 uses. 图通过 PassId 关联拥有型回调.
    struct PassDeclaration
    {
        PassDeclaration(PassId pass, std::string_view label) : id(pass), name(label)
        {
        }

        PassId id;
        std::string name;
        std::vector<PassUse> uses = std::vector<PassUse>(0);
        std::vector<std::size_t> readbackUses = std::vector<std::size_t>(0); ///< 图内读回对应的 CopySource 用途索引.
    };

    /// @brief 区分声明, 编译, 录制执行及状态交接的失败.
    enum class GraphErrorCode : std::uint8_t
    {
        InvalidPhase,
        InvalidResource,
        InvalidDescription,
        InvalidRange,
        ConflictingImport,
        InvalidUsage,
        StaleWrite,
        UndefinedContent,
        OutOfStorage,
        SetupFailed,
        InvalidPass,
        AccessDenied,
        UnresolvedResource,
        UnsupportedCapability,
        IncompatibleAttachments,
        InvalidFeedback,
        CyclicDependency,
        OverwrittenExport,
        TransientBudgetExceeded,
        PoolBudgetExceeded, ///< 空池也不能接纳请求.
        PoolRecording, ///< 预留或尚未取得票据的录制仍占据所需容量.
        PoolInFlight, ///< 仍需完成正在使用池容量的工作.
        PoolRetained, ///< 外部 owner 或准备值仍持有池容量.
        InvalidRecording, ///< 调用阶段或录制接管前提不满足.
        StateMismatch, ///< 已知物理状态与导入声明的 entry 不符.
        ConflictingExport, ///< 一个瞬态追踪单元的图尾用途无法合并.
        ExecutionFailed, ///< 执行阶段的 RHI 诊断或操作失败.
        LivePassesRejected ///< 调用方拒绝已裁剪的 Pass 组合, 尚未规划瞬态槽.
    };

    /// @brief 错误正文独立持有阶段及已知对象信息, 可在图销毁后报告.
    /// Pass 身份由错误发生处填写, 消费者通过同一张图的声明查找所属工作.
    struct GraphError
    {
        GraphErrorCode code;
        Core::BoundedText description;
        PassId pass; ///< 仅在失败归属于具体 Pass 时交付. 身份只在对应图内可用.
    };

    /// @brief 成功时返回阶段结果, 失败时返回诊断.
    template <typename T>
    using GraphResult = std::variant<T, GraphError>;

    /// @brief 无业务值的操作结果. 空值表示成功.
    using GraphFailure = std::optional<GraphError>;

    namespace Detail
    {
        /// @brief 验证公共 RHI 位域, 状态位从 Common 连续到 ConvertCoopVecMatrixOutput.
        /// @note 调用方解释零值, 并按相应阶段检查状态组合和设备能力.
        [[nodiscard]] inline bool HasKnownResourceStateBits(RHI::ResourceStates state) noexcept
        {
            constexpr auto last = static_cast<std::uint32_t>(RHI::ResourceStates::ConvertCoopVecMatrixOutput);
            constexpr auto known = (last << 1u) - 1u;
            return (static_cast<std::uint32_t>(state) & ~known) == 0;
        }

        /// @brief 生成独立的有界诊断, 调试名称仅在调用期间借用.
        [[nodiscard]] GraphError MakeGraphError(GraphErrorCode code, std::string_view stage, std::string_view pass,
                                                std::string_view resource, std::string_view reason,
                                                std::optional<std::uint32_t> version = std::nullopt) noexcept;
    }
}
