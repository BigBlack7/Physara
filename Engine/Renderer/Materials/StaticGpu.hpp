#pragma once

/// @file
/// @brief Forward 的设备缓存, 拥有型写区段与可绘记录. 类型仅在 Renderer 实现内共享.

#include <algorithm>
#include <array>
#include <bit>
#include <bitset>
#include <chrono>
#include <map>
#include <numeric>
#include <set>
#include <tuple>
#include <utility>

#include <Asset/ModelAsset.hpp>
#include <Shader/RhiProgram.hpp>
#include <StaticForward/Data.hpp>

#include "../Paths/Forward.hpp"
#include "../Paths/ScreenInputs.hpp"
#include "../Lighting/EnvironmentCache.hpp"
#include "../Lighting/FroxelGpu.hpp"
#include "../PostProcess/Bloom.hpp"
#include "../PostProcess/Display.hpp"
#include "../PostProcess/HeightFog.hpp"
#include "../PostProcess/DepthOfField.hpp"
#include "../PostProcess/Taa.hpp"
#include "../Prepare/VolumeGeometry.hpp"

namespace Physara::Renderer::Detail
{
    namespace StaticAbi = Shader::Generated::StaticForward;

    inline constexpr std::size_t ForwardUploadBudget = 64 * 1024 * 1024;
    inline constexpr std::size_t ForwardUploadItems = 4096;
    inline constexpr std::size_t CoverageWhiteBytes = 4;
    inline constexpr std::uint8_t VertexUv0 = 1, VertexUv1 = 2, VertexTangent = 4, VertexCoatTangent = 8;
    inline constexpr std::size_t NormalSlot = static_cast<std::size_t>(Asset::MaterialSlot::Normal);
    inline constexpr std::size_t CoatNormalSlot = static_cast<std::size_t>(Asset::MaterialSlot::ClearcoatNormal);
    inline constexpr auto WorkingFormat = RHI::Format::RGBA16_FLOAT;
    inline constexpr auto DepthFormat = RHI::Format::D32;
    inline constexpr auto DisplayFormat = RHI::Format::SRGBA8_UNORM;
    inline constexpr auto BufferBoundary = RHI::ResourceStates::Common;
    // 新建纹理首次录制的真实初态为 Common. 之后也交还 Common, 使失败前缀与正常重用入口一致.
    inline constexpr auto TextureBoundary = RHI::ResourceStates::Common;
    // 模型预准备单独记账, 不占用任一 View 的工作集下标.
    inline constexpr std::size_t ModelPreparation = ForwardViewCount;

    /// @brief 有效渲染矩形的下采样链, 包含基底和末端 1x1. 同时用于资源和取样常量.
    [[nodiscard]] constexpr std::uint32_t RefractionMipCount(ViewExtent extent) noexcept
    {
        return static_cast<std::uint32_t>(std::bit_width(std::max(extent.width, extent.height)));
    }

    using AssetVersionKey = std::array<std::uint64_t, 3>; ///< 领域槽, 分配代, 该资产内容版本.
    /// @brief 资源键只由发布身份组成, 不使用路径, 进程内地址或绘制顺序.
    [[nodiscard]] inline AssetVersionKey Version(Asset::AssetId id, Asset::ContentRevision revision) noexcept
    {
        return {id.index, id.generation, revision.value};
    }
    /// @brief 模型版本, mesh, 源槽, 属性位和两个切线来源. 负值分别标识源或无附加切线.
    using GeometryKey = std::tuple<AssetVersionKey, std::uint32_t, std::uint32_t, std::uint8_t, std::int8_t, std::int8_t>;
    /// @brief 外置标志, 固定资产版本, 源 image 下标, 颜色域及完整 mip 策略, sampler 另行共享.
    using TextureKey = std::tuple<bool, AssetVersionKey, std::uint32_t, Asset::ImageDomain, bool>;
    using ObjectKey = std::array<std::uint64_t, 4>; ///< Scene 与对象各自的槽和分配代.
    /// @brief Draw, 候选及目录回收按同一完整身份区分文档替换和实体槽复用.
    [[nodiscard]] inline ObjectKey ObjectIdentity(Scene::EntityHandle entity) noexcept
    {
        return {entity.scene.index, entity.scene.generation, entity.index, entity.generation};
    }
    /// @brief 排序保留双精度局部中心. 绘制和目录回收共用窄化一次的光照基点.
    struct PrimitiveCenter
    {
        explicit PrimitiveCenter(const Asset::ModelBounds &bounds) noexcept
        {
            for (std::size_t axis = 0; axis < local.size(); ++axis)
            {
                local[axis] = std::midpoint(double(bounds.minimum[axis]), double(bounds.maximum[axis]));
                anchor[axis] = static_cast<float>(local[axis]);
            }
        }

        std::array<double, 3> local;
        std::array<float, 3> anchor;
    };

    /// @brief 以对象身份和固定图元的局部基点定位对象行. 命中后核对实际变换代.
    using ObjectRowKey = std::pair<ObjectKey, std::array<float, 3>>;
    /// @brief 按消费者区分固定布局内绑定真实图像的位置. 主材质行可逐步补齐所需的连续槽.
    enum class MaterialUse : std::uint8_t { Main, Coverage, OpaqueAuxiliary };
    /// @brief 模型版本, 源材质, 覆盖对象, 源 Primitive 槽及消费用途. 无实例覆盖时对象与槽取零.
    /// 独立 OPAQUE 辅助表面的键保留基色占位, 供颜色与表面请求各自复用正确的绑定.
    using MaterialKey = std::tuple<AssetVersionKey, std::uint32_t, ObjectKey, std::uint32_t, MaterialUse>;
    using SamplerKey = std::array<std::uint32_t, 4>; ///< min, mag, wrapS, wrapT, 已填充缺省值.

    /// @brief 记账附着于资源实际寿命, 被替换而仍由槽保活的代继续占用额度.
    struct ResidencyCapacity
    {
        std::size_t bytes = 0;
        std::size_t entries = 0;
        std::size_t textureBytes = 0;
        std::size_t environmentBytes = 0;
        ResidencyUsage peak, retiring;
        std::size_t retiringPageBytes{}; ///< 仍在页内的待退区间, 仅说明占用构成, 不再叠加到设备字节.
        std::size_t materialBindingEntries{};
    };

    /// @brief 尚未分配的设备驻留需求. 字节数是物理容量, 条目数按 Allocation 对象计.
    struct ResidencyDemand
    {
        std::size_t bytes = 0;
        std::size_t entries = 0;
        bool coverageWhite = false; ///< 跨 View 共用的白图申请, 不包含在私有字节数及条目数中.
    };

    /// @brief 设备准入按存储来源计量. 独立资源计字节和条目, 页区间只计条目, 覆盖白图可与对端共用预留.
    enum class ResidentStorage : std::uint8_t { Standalone, PageSlice, CoverageWhite };

    /// @brief 一代存储的逻辑预算与上传事实. accepted 允许后继有序读取, 不表示 GPU 已完成.
    /// @note 由派生类型的 shared_ptr 销毁, 最后一个缓存或帧槽引用释放时归还预算.
    struct Allocation
    {
        Allocation(std::shared_ptr<ResidencyCapacity> quota, std::size_t size, bool paged = false) noexcept;
        ~Allocation();
        Allocation(const Allocation &) = delete;
        Allocation &operator=(const Allocation &) = delete;
        /// @brief 判断任一路是否自本次共享批开始使用了该代.
        [[nodiscard]] bool UsedSince(std::uint64_t preparation) const noexcept;
        /// @brief 退出缓存后仍由帧或写入持有, 实际析构才归还记账.
        /// @pre 每代仅在失去缓存命中资格时登记一次. 分页代还须分别标记其占用的区间.
        void MarkRetiring() noexcept;

        std::shared_ptr<ResidencyCapacity> capacity;
        std::size_t bytes;
        std::size_t chargedBytes; ///< 分页资源的物理容量只由页计入设备账目.
        std::array<std::uint64_t, ForwardViewCount + 1> lastUse{}; ///< 各 View 及模型候选的最近准备代.
        bool accepted = false;
        bool retiring{};
    };

    /// @brief 兼容用途的物理页及其已出租区间. 空洞可用于新代, 活区间不迁移.
    struct BufferPage
    {
        /// @brief 按起点排序的一笔租用. owner 的上传确认决定本区间能否作为图的初始内容.
        struct Occupied
        {
            RHI::BufferRange range;
            const Allocation *owner; ///< 区间随该代的最后一个强引用退回, 页只借用该地址.
            bool retiring = false;
        };

        BufferPage(std::shared_ptr<ResidencyCapacity> quota, RHI::BufferHandle storage, GraphUsage use,
                   std::uint8_t layout, std::uint64_t ordinal);
        ~BufferPage();
        /// @brief 从首个满足对齐的空洞分配连续字节. 容量不足时返回空值, 原有租用保持有效.
        [[nodiscard]] std::optional<RHI::BufferRange> Claim(const Allocation &owner, std::size_t size,
                                                            std::size_t alignment);
        /// @brief 所属版本的 PageSlice 析构时归还这个区间, 相邻空洞随即可以一起出租.
        void Release(RHI::BufferRange range) noexcept;
        /// @brief 目录替换该代时标为待退休. 原租用一直保留到 Release.
        void Retire(RHI::BufferRange range) noexcept;

        std::shared_ptr<ResidencyCapacity> capacity;
        RHI::BufferHandle buffer;
        GraphUsage usage;
        std::uint8_t layout;
        std::uint64_t ordinal; ///< 页分配顺序, 作为本设备稳定的排序身份.
        bool initialized = false; ///< 正常图已定义整张表页的字节. 各行逻辑内容另由其 Allocation 确认.
        bool initializationRecorded = false; ///< 曾录制冷初始化且无接受回执时, 新代使用独立页.
        std::vector<Occupied> occupied = std::vector<Occupied>(0);
        std::size_t usedBytes = 0;
        std::size_t retiringBytes = 0;
        std::size_t largestGap;
    };

    /// @brief 一个固定版本的页内区间. 几何代, 对象行或材质行持有它, 直到最后一个引用释放.
    struct PageSlice
    {
        PageSlice() = default;
        ~PageSlice();
        PageSlice(const PageSlice &) = delete;
        PageSlice &operator=(const PageSlice &) = delete;
        /// @brief 将仍占用的区间计入待退字节. 已取得的区间只登记一次, 析构时才归还空洞.
        void Retire() noexcept;

        std::shared_ptr<BufferPage> page;
        RHI::BufferRange range;
    };

    /// @brief 仅存此布局实际消费的 UV 与切线. 缺席的输入位置绑定到不会被材质读取的字段.
    struct VertexLayout
    {
        std::array<std::uint32_t, 7> offsets{};
        std::uint32_t stride = 0;
    };

    /// @brief 一项固定布局的顶点和索引区间. 索引值保留原图元的局部顶点地址.
    struct GeometryRef final : Allocation
    {
        using Allocation::Allocation;
        /// @brief 目录撤销命中资格时登记两个区间待退休. Draw 强引用仍保活原区间.
        void Retire() noexcept;
        GeometryKey key;
        PageSlice vertices;
        PageSlice indices;
        std::uint32_t indexCount = 0;
    };

    /// @brief 指定颜色解释及 mip 策略的图像代, 层级内容由 UploadBatch 完整生产.
    struct ResidentTexture final : Allocation
    {
        ResidentTexture(std::shared_ptr<ResidencyCapacity> quota, std::size_t bytes, bool environment = false);
        ~ResidentTexture();
        RHI::TextureHandle texture;
        RHI::TextureSubresourceSet sampling; ///< 与初始化上传范围匹配的视图.
        bool environment;
        bool uploadRecorded = false; ///< 材质上传回调触及目标后锁存, 即使图未获接受.
    };

    /// @brief GPU 环境代及其查询所需的小量 CPU 元数据. 像素仍由冷烘焙缓存或本轮上传持有.
    struct ResidentEnvironment
    {
        std::shared_ptr<ResidentTexture> texture;
        std::array<EnvironmentTexel, 9> sh{};
    };

    /// @brief 一个普通 UBO 及其布局匹配的集合. per-view 行只在安全槽内重写.
    struct ConstantRow final : Allocation
    {
        using Allocation::Allocation;
        RHI::BufferHandle buffer;
        RHI::BindingSetHandle binding;
    };

    /// @brief 固定对象版本租用只读对象表中的一行.
    struct ObjectStorage final : Allocation
    {
        using Allocation::Allocation;
        PageSlice storage;
        VolumeTransform volume;
    };

    /// @brief 一行灯字节的源身份和数据代, 独立于当前提取数组中的索引.
    struct LightSource
    {
        Scene::EntityHandle entity;
        std::uint64_t revision;
        bool operator==(const LightSource &) const = default;
    };

    /// @brief 一块定长灯缓冲及其 CPU 复用依据. sources 保存可见灯原序, 字节按灯类型分段.
    /// 两个计数随同槽 View 常量交付. 接受前只可依赖本图的上传版本, 同槽 GPU 完成后才可重写.
    struct LightTable final : Allocation
    {
        using Allocation::Allocation;
        RHI::BufferHandle buffer;
        std::vector<LightSource> sources;
        std::vector<StaticAbi::ForwardLight> packed;
        std::uint32_t directionalCount = 0;
        std::uint32_t localCount = 0;
    };

    /// @brief 只用此对象的变换代核对行, 兼容检查在矩阵编码前完成.
    struct ObjectRow
    {
        std::uint64_t transformRevision;
        std::shared_ptr<ObjectStorage> resident;
    };

    /// @brief 有效材质对几何和光栅状态的要求, 命中时无需重新解析全部纹理槽.
    struct MaterialGeometry
    {
        std::uint8_t attributes{};
        std::int8_t normalUv = -1;
        bool doubleSided{};
        std::uint8_t surfaceAttributes{}; ///< SurfaceAux 使用的 MASK, 粗糙度及法线相关属性.
        std::uint8_t shadowAttributes{}; ///< 写阴影时仅依赖 MASK 实际使用的 UV.
        std::uint8_t specularAttributes{}; ///< 只有扩展受光角色需要的附加 UV.
        std::uint8_t coatAttributes{}; ///< 清漆颜色额外读取的流. 两套有效 UV 不同时包含第二条切线.
        std::uint8_t sheenAttributes{}; ///< sheen 两个槽额外读取的 UV, 与切线框架无关.
        std::uint8_t anisotropyAttributes{}; ///< 颜色专用的基础切线和方向图 UV.
        std::uint8_t iridescenceAttributes{}; ///< 薄膜颜色两张数据图所需的 UV.
        std::uint8_t transmissionAttributes{}; ///< 折射颜色的透射纹理所需 UV.
        std::uint8_t volumeAttributes{}; ///< 体积使用的厚度槽所需 UV.
        std::int8_t coatNormalUv = -1; ///< 负值表示本次颜色准备无需清漆法线框架.
        MaterialColorProfile color{};
        bool iorSpecularBase{};
    };

    /// @brief 保活期间唯一的视图及 sampler 组合. 仅用于查找相等组合, 不是绘制排序值.
    using SamplingKey = std::array<std::uintptr_t, 2 * Scene::MaterialSlotCount>;
    using MaterialBinding = std::shared_ptr<const RHI::BindingSetHandle>;

    /// @brief 绑定缓存保存弱引用. MaterialBinding 通过别名共享此对象, 最后一个强引用释放时扣回集合数.
    struct ResidentMaterialBinding
    {
        ResidentMaterialBinding(std::shared_ptr<ResidencyCapacity> quota, RHI::BindingSetHandle handle) noexcept;
        ~ResidentMaterialBinding();
        std::shared_ptr<ResidencyCapacity> capacity;
        RHI::BindingSetHandle binding;
    };

    /// @brief 冻结有效材质的表面路由. MASK 的覆盖规则独立于路由.
    enum class OpaqueSurfaceRoute : std::uint8_t { CoreDeferred, Unlit, OpaqueForwardExtension, Refractive };

    /// @brief GPU 材质行与预解析集合. UV 行描述有效材质, sampledSlots 记录当前角色所需的采样位.
    /// 未采样的槽复用已准备的句柄. 独立 OPAQUE 辅助行的基色槽也使用占位绑定.
    /// 已冻结的 Draw 持有原行直至其帧槽释放.
    struct MaterialRow final : Allocation
    {
        using Allocation::Allocation;
        std::array<std::shared_ptr<ResidentTexture>, Scene::MaterialSlotCount> textures;
        std::array<RHI::SamplerHandle, Scene::MaterialSlotCount> samplers;
        PageSlice storage;
        SamplingKey sampling;
        MaterialBinding binding;
        OpaqueSurfaceRoute route = OpaqueSurfaceRoute::CoreDeferred;
        std::uint32_t sampledSlots{}; ///< 原生角色所需的采样槽位集合, 含该角色的占位.
        StaticAbi::ForwardMaterial values{};
    };

    /// @brief 路由和版本只属于当前缓存, 已准备的 Draw 独立保有 GPU 行.
    struct MaterialEntry
    {
        std::uint64_t revision;
        MaterialGeometry geometry;
        std::shared_ptr<MaterialRow> resident;
    };

    /// @brief 当前场景内一行已编码的世界灯, 供选择它的 View 复用.
    struct EncodedLight
    {
        StaticAbi::ForwardLight row;
        std::uint64_t revision;
        const char *error; ///< 编码失败时为静态字段名, 只影响实际选择此灯的 View.
    };

    /// @brief 拥有缓冲和稳定字节, revision 用于接受后确认所属存储代, 不以声明成功确认.
    struct BufferUpload
    {
        std::shared_ptr<Allocation> revision;
        RHI::BufferHandle buffer;
        std::vector<std::byte> payload;
        GraphUploadSource source = GraphUploadSource::ForwardStatic;
        std::uint64_t offset = 0;
        BufferPage *page = nullptr; ///< 非空时由 revision 的区间强引用保活.
        std::optional<std::size_t> view; ///< 仅 View 独占的目标登记所属工作集位置. 共享存储留空.
        /// 只标记分箱的四类私有写入. 此时仍是候选, 编译后按实际存活的上传 Pass 计费.
        std::optional<FroxelWrite> froxel;
    };

    /// @brief levels 按 mip 0 起的完整紧密 RGBA8 层级排列, 同一次接受确认整条链.
    struct TextureUpload
    {
        std::shared_ptr<ResidentTexture> revision;
        std::vector<std::vector<std::byte>> levels;
    };

    /// @brief 每项持有一种紧密 CPU 载荷. DFG 写单层, cube 由 role 选择源层链并写入目标各 mip 的六个面.
    /// revision 标记同一目标的全部写入, 完整图接受后方可在后继帧直接读取.
    struct EnvironmentUpload
    {
        std::shared_ptr<ResidentTexture> revision;
        std::shared_ptr<const BakedEnvironment> environment;
        std::shared_ptr<const DfgTable> dfg;
        EnvironmentCubeRole role = EnvironmentCubeRole::Sky;
    };

    /// @brief 帧拥有的写入内容. 缓冲按精确字节区间, 纹理按完整 mip 层写入.
    /// @note 各路在准备期间共用 bytes/writes 额度. 显示阶段的矩形常量和 LUT 也计入额度, 字节由 DisplayFrame 保有.
    /// 超限使正在准备的 View 返回失败. 构图后, 本批字节保持稳定直到录制或放弃结束.
    struct UploadBatch
    {
        std::vector<BufferUpload> buffers;
        std::vector<TextureUpload> textures;
        std::vector<EnvironmentUpload> environmentTextures;
        std::vector<std::vector<std::byte>> merged;
        std::vector<std::shared_ptr<const BufferPage>> coldTables; ///< 同一冷页的真实上传只预留一次.
        std::size_t bytes = 0;
        std::size_t writes = 0;
        bool sealed = false;

        /// @brief 在复制载荷前累计逻辑字节和命令数, 超限抛 ForwardFailure; 不预留设备上传池.
        void ReserveWrites(std::size_t byteCount, std::size_t count);
        /// @brief 归还尚未封存的预留, 从未录制过这些写入.
        void ReleaseWrites(std::size_t byteCount, std::size_t count) noexcept;
        /// @brief 撤回本次 View 使用, 只保留还有准备代引用的写入并据此重算批次额度.
        /// @pre 批次未封存. retained 的每项是该路仍有效的准备代, 零表示无候选.
        /// 返回时 bytes/writes 只含保留下来的载荷与冷表页预留. 调用方再补计各路尚未物化的不透明写入预留,
        /// 每路的显示和 TAA 常量, 以及按纹理身份去重后仍需上传的 LUT.
        void DiscardView(std::size_t index, std::uint64_t stamp,
                         const std::array<std::uint64_t, ForwardViewCount> &retained) noexcept;
        /// @brief 材质纹理已接受, 或本批持有定义全部可采样层的载荷.
        [[nodiscard]] bool HasMaterialTexture(const ResidentTexture &texture) const noexcept;
        /// @brief 保有目标及所属代, 复制 source 全部字节. 调用返回后不再借用源区段.
        void Add(const std::shared_ptr<Allocation> &revision, const RHI::BufferHandle &buffer,
                 std::span<const std::byte> payload, GraphUploadSource source = GraphUploadSource::ForwardStatic,
                 std::optional<std::size_t> view = std::nullopt);
        /// @brief 复制恰好覆盖 slice 的字节, 保留页内偏移和所属代供构图合并及逐代确认.
        void Add(const std::shared_ptr<Allocation> &revision, const PageSlice &slice,
                 std::span<const std::byte> source);
        /// @brief 结束 CPU 载荷与上传记录的所有权, 不修改资源代的 accepted 状态.
        void Clear() noexcept;
    };

    /// @brief 按实际资源形状选择颜色变体, 与每轮连续创作参数独立.
    enum class LightingProgram : std::uint8_t
    {
        Legacy, Physical, Ibl, CascadePreview, SpotPreview, PointPreview, LegacyShadows, PhysicalShadows, IblShadows,
        Froxel, FroxelPhysical, FroxelIbl, FroxelShadows, FroxelPhysicalShadows, FroxelIblShadows
    };

    /// @brief 将全灯 Physical 或 IBL 及各自的阴影配方映射到折射程序和 PerPass 布局的共同下标.
    /// @return 其它输入返回 RefractionProgramCount. Froxel 调用方须先取得对应全灯配方.
    [[nodiscard]] constexpr std::size_t RefractionLayoutIndex(LightingProgram program, bool volume = false) noexcept
    {
        const auto offset = volume ? Shader::RefractionLightingCount : 0u;
        switch (program)
        {
        case LightingProgram::Physical: return offset;
        case LightingProgram::Ibl: return offset + 1;
        case LightingProgram::PhysicalShadows: return offset + 2;
        case LightingProgram::IblShadows: return offset + 3;
        default: return Shader::RefractionProgramCount;
        }
    }

    [[nodiscard]] constexpr bool IsShadowPreview(LightingProgram program) noexcept
    {
        return program >= LightingProgram::CascadePreview && program <= LightingProgram::PointPreview;
    }

    [[nodiscard]] constexpr bool UsesFroxels(LightingProgram program) noexcept
    {
        return program >= LightingProgram::Froxel;
    }

    /// @brief 两个候选策略共用 PerPass 的灯, 环境与阴影配方, 仅 PerView 布局不同.
    [[nodiscard]] constexpr LightingProgram FullListProgram(LightingProgram program) noexcept
    {
        if (program >= LightingProgram::FroxelShadows)
        {
            return static_cast<LightingProgram>(std::size_t(LightingProgram::LegacyShadows) +
                std::size_t(program) - std::size_t(LightingProgram::FroxelShadows));
        }
        return UsesFroxels(program)
            ? static_cast<LightingProgram>(std::size_t(program) - std::size_t(LightingProgram::Froxel)) : program;
    }

    /// @brief sheen 的 Direct 增加 DFG, IBL 增加 Charlie 读. DFG-only 可复用原 PerPass 配方.
    [[nodiscard]] constexpr std::size_t LightLayoutIndex(LightingProgram program, bool sheen = false) noexcept
    {
        const auto full = FullListProgram(program);
        const bool separate = sheen && full != LightingProgram::Physical && full != LightingProgram::PhysicalShadows;
        return std::size_t(full) + (separate ? ForwardPerPassLayouts : 0);
    }

    /// @brief 根据已解析的普通受光角色取得同资源组合的 Froxel 颜色角色.
    /// @pre program 属于全灯 Direct, Physical 或 IBL 及其带阴影版本. 诊断角色单独规划.
    [[nodiscard]] constexpr LightingProgram WithFroxels(LightingProgram program) noexcept
    {
        return program >= LightingProgram::LegacyShadows
            ? static_cast<LightingProgram>(std::size_t(LightingProgram::FroxelShadows) + std::size_t(program) -
                                           std::size_t(LightingProgram::LegacyShadows))
            : static_cast<LightingProgram>(std::size_t(LightingProgram::Froxel) + std::size_t(program));
    }

    /// @brief 屏幕角色与前向 Froxel 角色共享 Direct, DFG, IBL 和对应的阴影配方.
    [[nodiscard]] constexpr LightingProgram DeferredLightingKind(Shader::ProductShader role) noexcept
    {
        return static_cast<LightingProgram>(ForwardPerPassLayouts + DeferredLightingIndex(role));
    }

    /// @brief 将已选好的六种 Froxel 受光组合之一映射到屏幕程序, 每种组合只使用固定状态槽零.
    [[nodiscard]] constexpr ShaderPipelineRequest DeferredLightingRequest(LightingProgram program) noexcept
    {
        const auto role = std::size_t(Shader::ProductShader::DeferredLighting) +
                          std::size_t(program) - ForwardPerPassLayouts;
        return {static_cast<Shader::ProductShader>(role), 0};
    }

    inline constexpr std::uint32_t DeferredViewSlot = 0; ///< 屏幕专用 set 1 b0.
    inline constexpr std::uint32_t GBufferFirstSlot = 2; ///< 逻辑 G0 至 G3 连续映射到 set 1 t2 至 t5.
    inline constexpr std::uint32_t GBufferDepthSlot = 6;

    inline constexpr std::uint32_t DfgSlot = 1; ///< StaticForward 的 PerPass t1.
    inline constexpr std::uint32_t ReflectionSlot = 2; ///< StaticForward 的 PerPass t2.
    inline constexpr std::uint32_t ScreenAoSlot = StaticAbi::ScreenAoSlot; ///< 仅启用 AO 的不透明 IBL 角色读取.
    inline constexpr std::uint32_t ScreenContactSlot = 10; ///< StaticForward 的 PerPass t10.
    inline constexpr std::uint32_t SheenReflectionSlot = StaticAbi::SheenReflectionSlot;
    inline constexpr std::uint32_t RefractionBackgroundSlot = StaticAbi::RefractionBackgroundSlot;
    inline constexpr std::uint32_t VolumeOpaqueDepthSlot = StaticAbi::VolumeOpaqueDepthSlot;
    inline constexpr std::uint32_t ShadowConstantsSlot = 1; ///< StaticForward 的 PerPass b1.
    inline constexpr std::uint32_t ShadowImageSlot = 3; ///< 本 View 的连续深度层, PerPass t3.
    inline constexpr std::uint32_t ShadowLayersSlot = 4; ///< 组首行和层投影表, PerPass t4.
    inline constexpr std::uint32_t ShadowReferencesSlot = 5; ///< 按灯行索引的组引用表, PerPass t5.
    inline constexpr std::size_t CoreMaterialTextureCount = StaticAbi::SpecularTextureIndex;
    static_assert(CoreMaterialTextureCount == std::size_t(Asset::MaterialSlot::Specular));
    static_assert(StaticAbi::SpecularColorTextureIndex == std::size_t(Asset::MaterialSlot::SpecularColor));
    inline constexpr std::size_t IorSpecularTextureCount = StaticAbi::ClearcoatTextureIndex;
    static_assert(IorSpecularTextureCount == std::size_t(Asset::MaterialSlot::Clearcoat));
    static_assert(StaticAbi::ClearcoatRoughnessTextureIndex == std::size_t(Asset::MaterialSlot::ClearcoatRoughness));
    static_assert(StaticAbi::ClearcoatNormalTextureIndex == CoatNormalSlot);
    inline constexpr std::size_t ClearcoatTextureCount = StaticAbi::SheenColorTextureIndex;
    static_assert(ClearcoatTextureCount == std::size_t(Asset::MaterialSlot::SheenColor));
    static_assert(StaticAbi::SheenRoughnessTextureIndex == std::size_t(Asset::MaterialSlot::SheenRoughness));
    inline constexpr std::size_t SheenTextureCount = StaticAbi::AnisotropyTextureIndex;
    static_assert(SheenTextureCount == std::size_t(Asset::MaterialSlot::Anisotropy));
    inline constexpr std::size_t AnisotropyTextureCount = StaticAbi::IridescenceTextureIndex;
    static_assert(AnisotropyTextureCount == std::size_t(Asset::MaterialSlot::Iridescence));
    static_assert(StaticAbi::IridescenceThicknessTextureIndex ==
                  std::size_t(Asset::MaterialSlot::IridescenceThickness));
    inline constexpr std::uint32_t IridescenceTextureSlots =
        (1u << StaticAbi::IridescenceTextureIndex) | (1u << StaticAbi::IridescenceThicknessTextureIndex);
    static_assert(StaticAbi::TransmissionTextureIndex == std::size_t(Asset::MaterialSlot::Transmission));
    static_assert(StaticAbi::VolumeThicknessTextureIndex == std::size_t(Asset::MaterialSlot::VolumeThickness));
    static_assert(Scene::MaterialSlotCount < 32);
    inline constexpr std::size_t CoverageTextureCount = 1; ///< 覆盖配方只读取材质首槽的基色.
    inline constexpr std::size_t AuxSurfaceTextureCount = std::size_t(Asset::MaterialSlot::Normal) + 1;

    /// @brief 将从基色开始的连续槽数转换成位掩码. count 至多为 MaterialSlotCount.
    [[nodiscard]] constexpr std::uint32_t MaterialTexturePrefix(std::size_t count) noexcept
    {
        return (1u << count) - 1;
    }

    /// @brief 颜色角色的采样槽集合, 图读与上传使用同一配方. 薄膜在基底或清漆前缀外只取强度和厚度两位.
    /// 共用颜色角色始终保留 ABI 所需的基底绑定, 无实际纹理的槽由材质准备提供占位.
    [[nodiscard]] constexpr std::uint32_t ColorTextureSlots(MaterialColorProfile profile) noexcept
    {
        constexpr auto SheenSlots = MaterialTexturePrefix(SheenTextureCount) &
                                    ~MaterialTexturePrefix(ClearcoatTextureCount);
        switch (profile)
        {
        case MaterialColorProfile::IorSpecular: return MaterialTexturePrefix(IorSpecularTextureCount);
        case MaterialColorProfile::Clearcoat: return MaterialTexturePrefix(ClearcoatTextureCount);
        case MaterialColorProfile::Sheen: return MaterialTexturePrefix(IorSpecularTextureCount) | SheenSlots;
        case MaterialColorProfile::SheenClearcoat: return MaterialTexturePrefix(SheenTextureCount);
        case MaterialColorProfile::Anisotropy:
            return MaterialTexturePrefix(IorSpecularTextureCount) | (1u << StaticAbi::AnisotropyTextureIndex);
        case MaterialColorProfile::Iridescence:
            return MaterialTexturePrefix(IorSpecularTextureCount) | IridescenceTextureSlots;
        case MaterialColorProfile::IridescenceClearcoat:
            return MaterialTexturePrefix(ClearcoatTextureCount) | IridescenceTextureSlots;
        case MaterialColorProfile::Refractive:
            return MaterialTexturePrefix(IorSpecularTextureCount) | (1u << StaticAbi::TransmissionTextureIndex);
        case MaterialColorProfile::Volume:
            return MaterialTexturePrefix(IorSpecularTextureCount) | (1u << StaticAbi::TransmissionTextureIndex) |
                (1u << StaticAbi::VolumeThicknessTextureIndex);
        default: return MaterialTexturePrefix(CoreMaterialTextureCount);
        }
    }

    /// @brief 返回该角色额外核对的活动资源组, 供冷包和热候选共用.
    /// Aux 明列片元的三个纹理槽及材质行. Core 的空组由调用方补上完整的静态材质合同.
    [[nodiscard]] std::span<const Shader::ExpectedActiveResources> OpaqueProgramResources(
        Shader::ProductShader role) noexcept;
    /// @brief 冷包与热发布共用的叠加角色活动资源配方.
    [[nodiscard]] std::span<const Shader::ExpectedActiveResources> EditorOverlayResources() noexcept;
    /// @brief 冷包与热发布共用的图标拾取资源配方, 包含锚点遮挡所需的片元场景深度.
    [[nodiscard]] std::span<const Shader::ExpectedActiveResources> PickIconResources() noexcept;
    /// @brief 落点的像素坐标, 代表深度和几何覆盖必须同时参与片元阶段.
    [[nodiscard]] std::span<const Shader::ExpectedActiveResources> PlacementResources() noexcept;

    /// @brief 两种只写深度的几何角色使用独立的阶段槽, 片元没有颜色输出.
    [[nodiscard]] bool IsDepthRole(Shader::ProductShader role) noexcept;

    /// @brief 判断基础或扩展几何颜色角色是否使用 Froxel 光照配方及其额外的 PerView 绑定.
    [[nodiscard]] bool IsFroxelProgram(Shader::ProductShader role) noexcept;

    /// @brief 明确区分同为 ShaderRead 的对象和材质页, 两者记录步长由生成接口决定.
    enum class TableLayout : std::uint8_t { Objects, Materials };

    /// @brief 安全 View 槽可复用的绘制缓冲. accepted 表示缓存字节具有正常读取资格.
    /// 屏幕几何常量在图确认后更新缓存字节.
    struct DrawBuffer final : Allocation
    {
        using Allocation::Allocation;
        RHI::BufferHandle buffer;
        std::vector<std::byte> contents;
    };

    /// @brief 一个可见表面的有序绘制输入. 几何和对象保有其固定代, material 索引所属工作集的 materialRows.
    /// 实例块从对象和材质各自的驻留区间取得 Shader 所需的页内行号.
    /// 每批首项在本帧代确定后持有 Pipeline, 其余实例共享首项的状态.
    struct DrawRecord
    {
        std::shared_ptr<GeometryRef> geometry;
        std::shared_ptr<ObjectStorage> object;
        std::size_t material;
        RHI::GraphicsPipelineHandle pipeline;
        RHI::GraphicsPipelineHandle depthPipeline;
        RHI::GraphicsPipelineHandle surfacePipeline; ///< 请求表面时, 批首按同一材质路由持有对应 MRT.
        std::uint32_t pipelineKey;
        double viewDepth; ///< 包围盒中心的相机空间负 Z, 正值朝向相机前方.
        std::uint32_t source; ///< 冻结 SceneFrame 的 Primitive 下标. 透明同深排序由它查回实体代和源槽.
        std::uint8_t attributes;
        bool mirrored;
        bool doubleSided;
        MaterialColorProfile color{}; ///< 当前 Draw 使用的色角色, 与表面路由独立.
        bool iorSpecularBase{}; ///< 组合颜色使用的基底, 随 Draw 冻结供已接受事实读取.
        VolumeFallback volumeFallback{};
        std::optional<DispersionQuality> dispersionQuality; ///< 仅可用体积且波段可区分时记录冻结档位.
    };

    /// @brief 相邻兼容状态的一次 indexed indirect 调用, 使用本 View 的实例块及参数区段.
    /// 两个可选材质集合分别供覆盖与 SurfaceAux 使用. 空值表示该 Pass 可沿用首个 Draw 的材质集合.
    struct DrawBatch
    {
        std::size_t firstDraw; ///< 代表完整批次状态的有序表面下标.
        std::size_t instanceBlock;
        std::uint32_t firstCommand; ///< 参数缓冲中的记录下标.
        std::uint32_t commandCount;
        RHI::BindingSetHandle renderables; ///< 编码命令时留空, BindBatches 在实际实例块就绪后填入.
        MaterialBinding opaqueDepthMaterial; ///< 共享材质页, 以白图替代深度配方的基色绑定.
        MaterialBinding opaqueAuxiliaryMaterial; ///< 共享材质页, 将辅助表面的基色绑定指向其表面图像.
    };

    /// @brief 将常规绘制的页, 索引和范围编码复用于逐实例覆盖重画.
    [[nodiscard]] RHI::DrawIndexedIndirectArguments EncodeCommand(const GeometryRef &geometry,
        std::uint32_t instance, std::uint32_t count);

    /// @brief 借用同一帧槽的静态绘制工作集. draw 定位单个实例, batch 定位其对象表及实例块绑定.
    /// 工作集完成排序后才记录下标, 清理帧槽时先撤下这些引用.
    struct SelectionDraw
    {
        const struct StaticDrawWork *work;
        std::size_t draw;
        std::size_t batch;
    };

    /// @brief 本轮着色与天空所需的实际驻留产品, 保有期覆盖帧槽在途工作.
    struct EnvironmentFrame
    {
        LightingProgram program = LightingProgram::Legacy;
        std::shared_ptr<ResidentTexture> dfg;
        std::shared_ptr<ResidentTexture> reflection;
        std::shared_ptr<ResidentTexture> sheenReflection;
        std::shared_ptr<ResidentTexture> sky;
        std::shared_ptr<ConstantRow> lightingConstants;
        std::shared_ptr<ConstantRow> skyConstants;
        RHI::SamplerHandle sampler;
        RHI::BindingLayoutHandle skyLayout;
        RHI::GraphicsPipelineHandle skyPipeline;
        std::optional<RenderedEnvironment> applied;
    };

    /// @brief 不透明表面, 薄壁折射, 排序混合或单个阴影层各自持有的静态批次及绑定. 整个槽共用上传批.
    /// 当前 Draw 引用在安全复用时解除. 同形的常量和参数存储可在下次准备时比较或重写.
    struct StaticDrawWork
    {
        StaticDrawWork(UploadBatch &batch, ForwardEncodingCounts &counts) noexcept :
            uploads(batch), encodings(counts) {}

        /// @brief 放开安全槽的私有实例块和间接缓冲. 收集 Draw 时可在压力下回收旧缓存, 稍后按实际批次重建.
        /// @pre 当前工作集仍在绑定前, 或其准备已经撤回. GPU 在途槽各自持有提交引用.
        void ReleaseDrawBuffers() noexcept
        {
            instanceBlocks.clear();
            indirect.reset();
        }

        std::shared_ptr<ConstantRow> view;
        std::optional<StaticAbi::ForwardView> viewValues;
        std::vector<std::shared_ptr<MaterialRow>> materialRows;
        std::shared_ptr<ResidentTexture> opaqueDepthTexture; ///< 保活当前预深度或诊断绑定的白图.
        std::vector<DrawRecord> draws;
        // 每个工作集独立累计最大记录数和追加引发的扩容次数. 主路统计只读取本路不透明数组.
        std::size_t drawHighWater{}, drawGrowths{};
        std::vector<DrawBatch> batches;
        std::vector<std::shared_ptr<DrawBuffer>> instanceBlocks; ///< 每块从行 0 起索引, 长度固定为生成接口的容量.
        std::shared_ptr<DrawBuffer> indirect; ///< 本 View 各批次的参数按顺序紧排, 跨块延续记录下标.
        UploadBatch &uploads;
        std::optional<Core::BoundedText> degradation;
        std::vector<SkippedMaterialDraw> skippedMaterialDraws; ///< 仅主颜色计划登记, 供封存后按目标读取.
        ForwardEncodingCounts &encodings; ///< 直接计入同槽的实际 CPU 编码, 拒绝单路时仍保留事实.
    };

    /// @brief 一路 View 的查询表及可重绘层. levels 和 queryRows 的有效前缀按实际物理层排列.
    /// depth.retained 命中后只读导入数组, 各槽仍独立持有自己的查询及灯行对应数据.
    struct ShadowFrame
    {
        std::vector<StaticDrawWork> levels;
        ShadowDepthSet depth;
        std::shared_ptr<ConstantRow> constants;
        std::optional<StaticAbi::ForwardShadowView> values;
        StaticAbi::ShadowLayersData queryRows{};
        std::array<float, MaxShadowLayers> casterClipZ{}; ///< 与查询行同次编码, 补画时仍用该层写深度的齐次 Z.
        std::shared_ptr<DrawBuffer> layerRows;
        std::shared_ptr<DrawBuffer> references;
    };

    /// @brief 同一冻结 View 的待选路径和附件准入结果. 可执行的待选路径先准备自己的原生键.
    struct OpaqueCandidate
    {
        OpaquePath path;
        ViewResourceNeeds needs;
        std::optional<ForwardFailure> failure;
    };

    /// @brief 本路不透明策略从现有槽存储出发所需的新分配及上传.
    struct OpaqueResourceDemand
    {
        ResidencyDemand residency;
        std::pair<std::size_t, std::size_t> uploads{}; ///< 字节数和写入次数.
    };

    /// @brief 安全槽中的一个 View 候选. Draw, 灯光和阴影各自在实际消费前准备.
    /// 选路先共用可见表面及实例行, 再把一个策略的角色和私有写入交给本轮图.
    /// @note 同槽完成后方可重用常量, 实例块和间接缓冲.
    struct ForwardFrameData : StaticDrawWork
    {
        ForwardFrameData(UploadBatch &batch, ForwardEncodingCounts &counts) noexcept :
            StaticDrawWork(batch, counts), blend(batch, counts), refraction(batch, counts) {}

        double drawBuildSeconds{}; ///< 可见绘制项收集至批次缓冲整理的 CPU 秒数, 不含后续光照准备.
        PreviewCoverage coverage; ///< 对本次主相机的候选计一次, 不含各层的阴影投射者.

        /// @brief 在已准备的可见材质中查找需要辅助深度和前向颜色的表面.
        [[nodiscard]] bool HasAuxiliarySurface() const noexcept
        {
            return std::ranges::any_of(materialRows, [](const auto &row)
            {
                return row->route != OpaqueSurfaceRoute::CoreDeferred;
            });
        }

        ForwardWorkingSource source;
        ViewResourceNeeds needs;
        // aoPlan 保存本槽可声明的投影与档位. aoReceipt 供 Runtime 在图准入后填写颜色候选.
        std::optional<AmbientOcclusionPlan> aoPlan;
        AmbientOcclusionReceipt aoReceipt;
        RHI::BindingLayoutHandle aoLightLayout;
        RHI::BindingLayoutHandle aoSheenLayout;
        // plan 固定此 View 的控制数据. 接触单开与共用 AO 时的 set 3 不同, 按本次实际读者选布局.
        std::optional<Shader::Generated::ScreenSpace::ContactShadowControls> contactPlan;
        ContactShadowReceipt contactReceipt;
        std::optional<PostProcess::HeightFogControls> heightFogControls; ///< 冻结的雾参数供本槽各次图尝试借用.
        // 收尾选中可用程序后才保存介质和程序身份. 中性色只携带本路未启用雾的原因.
        std::optional<HeightFogProduction> heightFogProduction;
        HeightFogState heightFogState = HeightFogState::Off;
        // 规划时冻结镜头常量. 收尾确认程序齐备, 各次构图按实际效果组合核算附件.
        // 准入图的上传回调借用该槽直至录制结束.
        std::optional<PostProcess::DepthOfFieldControls> depthOfFieldControls;
        DepthOfFieldState depthOfFieldState = DepthOfFieldState::Off;
        std::optional<PostProcess::BloomPlan> bloomPlan; ///< 层级与常量随帧槽保留, 用于预算和实际图声明.
        BloomReceipt bloom; ///< 等待, 准备失败或完整就绪, 图尝试再决定附件准入.
        DisplaySettings displaySettings; ///< 已绑定的显示设置, 供本槽各次构图核算实际附件.
        std::optional<std::uint8_t> taaSample; ///< 非空表示本路正常颜色以 TAA 光栅采样.
        ViewHistoryInputs taaInputs; ///< 有 taaSample 时冻结. 图重试沿用同一相机, 布局和静态内容版本.
        DispersionQuality taaDispersion = DispersionQuality::Rgb;
        std::optional<TaaHistory> taaHistory;
        // 反射请求在准备时冻结. 旧对和控制量供本次构图使用, 新对由 Runtime 收齐图出口后交给 View.
        ReflectionReceipt reflectionReceipt;
        ReflectionProfile reflectionProfile;
        std::optional<ReflectionHistory> reflectionHistory;
        std::optional<Shader::Generated::ScreenSpace::ReflectionControls> reflectionControls;
        // 下标为 2 * contact + ao. Sheen 另需绑定其环境反射贴图.
        std::array<RHI::BindingLayoutHandle, 4> reflectionLightLayouts, reflectionSheenLayouts;
        std::array<RHI::BindingLayoutHandle, 2> contactLightLayouts; ///< 无 AO, 含 AO.
        std::array<RHI::BindingLayoutHandle, 2> contactSheenLayouts;
        StaticDrawWork blend; ///< 当前 View 独立排序的透明颜色, 借用同一份观察常量和灯光.
        StaticDrawWork refraction; ///< 同一冻结 View 的薄壁颜色, 写入独立的后段遮挡深度.
        std::vector<SelectionDraw> selectionDraws; ///< 当前主路已确认绘制的选中实例, 仅供本轮构图.
        // 附件不兼容的候选也保留在这里, 供选择阶段向对应请求报告具体失败.
        std::optional<OpaqueCandidate> alternate;
        std::vector<RHI::DrawIndexedIndirectArguments> indirectArguments; ///< 有效策略的待物化参数, 与实例块同序.
        bool usesLighting = false; ///< 不透明工作集含受光 Draw 时为真, 供策略选择 Froxel. 透明受光另取全灯表.
        bool opaqueResourcesReady = false; ///< 选定策略已物化私有资源, 可继续绑定同一程序代.
        std::uint64_t preparationStamp{}; ///< 与 Allocation::lastUse 配对, 零表示本槽无准备或已撤回.
        std::shared_ptr<LightTable> lightTable; ///< 本槽可复用的非空表.
        std::shared_ptr<LightTable> activeLights;
        RHI::BindingLayoutHandle lightLayout;
        RHI::BindingLayoutHandle sheenLightLayout;
        RHI::BindingLayoutHandle refractionLightLayout;
        RHI::BindingLayoutHandle volumeLightLayout; ///< 当前工作集有体积批次时取得, 也决定原 D32 的图读需求.
        RHI::BindingLayoutHandle froxelViewLayout; ///< 选定颜色角色的完整 PerView 布局, 深度仍使用普通布局.
        std::optional<ShaderPipelineRequest> deferredColor; ///< 实际有核心受光时才登记的颜色角色.
        std::optional<StaticAbi::DeferredView> deferredViewValues; ///< 本轮核心角色所需的重建值, 无法编码时为空.
        std::shared_ptr<DrawBuffer> deferredView; ///< 安全帧槽可复用的屏幕几何常量.
        bool deferredViewWriteRecorded = false; ///< 屏幕写入已尝试录制, 尚未获得完整图确认.
        RHI::GraphicsPipelineHandle deferredPipeline;
        RHI::BindingLayoutHandle deferredSurfaceLayout;
        std::optional<FroxelUpload> froxelUpload; ///< 本路拥有的上传组, 已发工作按安全槽完成保留预算凭据.
        std::pair<std::size_t, std::size_t> opaqueUploadReservation{}; ///< 有效方案尚未物化的字节数和写入数.
        std::optional<ResidencyDemand> effectiveOpaqueResidency; ///< 有效策略已经准入但尚未物化的设备驻留.
        EnvironmentFrame environment;
        std::optional<ShadowFrame> shadow;
        PreparedShadowHistory shadowHistory; ///< 此槽中本 View 的阴影查询及前驱. 组图重试沿用, ResetView 时清空.
        PostProcess::DisplayFrame display;
        bool displayReserved = false; ///< PlanDisplay 已为这份输入登记额度, 本轮失败时可撤回.
        OpaqueProduction production; ///< FinishView 冻结的实际生产身份.
        RenderedLayerDraws layerDraws; ///< 正常颜色计划的源槽, 色家族和跳过原因, 随 View 票据保留.
    };

    struct ForwardShaderGeneration;

    /// @brief 为待确认的 Scene 变更保有静态资源. required 借用下列容器持有的存储代, 按身份去重.
    struct PreparedModelAssets
    {
        std::uint64_t request{};
        AssetVersionKey version{};
        std::vector<std::shared_ptr<GeometryRef>> geometry;
        std::vector<std::shared_ptr<MaterialRow>> materials;
        std::vector<std::shared_ptr<ResidentTexture>> textures;
        std::set<const Allocation *> required;

        /// @brief 只有已登记的每项物理存储得到接受后才报告就绪.
        [[nodiscard]] bool Ready() const noexcept;
    };

    /// @brief 同槽的两份 Draw 各自保活, 通过 uploads 引用向一个图候选登记所需的写入.
    /// 各路登记各自的显示输入, 其中同一 atlas 只计一次. 驻留内容由图执行后的确认决定.
    struct ForwardFrameStorage
    {
        UploadBatch uploads;
        ForwardEncodingCounts encodings;
        std::array<ForwardFrameData, ForwardViewCount> views{
            ForwardFrameData(uploads, encodings), ForwardFrameData(uploads, encodings)};
        std::shared_ptr<const ForwardShaderGeneration> shaders; ///< 保留本槽已冻结的原生代直至真实完成.
        std::shared_ptr<PreparedModelAssets> modelAssets; ///< 本槽保有准备代直到原工作退休.
        std::bitset<ForwardViewCount> planned; ///< 本路资源和工作集已准备, 等候 FinishView 绑定选定代.
        std::uint64_t residencyBegin{}; ///< 本轮首个驻留准备代. 放弃候选不清掉已经发生的压力.
        bool begun = false;
        bool hasPreparedView = false;
    };

    /// @brief 一代几何颜色, 深度, 屏幕照明及天空程序的原生表. 透明和不透明颜色各用对应的光栅槽.
    struct ForwardPrograms
    {
        /// @brief 取得 ABI 约定的场景布局. 程序和 Pipeline 只在帧前按需求准备.
        explicit ForwardPrograms(RHI::Device &device);
        /// @brief 从该角色的几何或天空槽取拥有型句柄. 槽为空时由帧前准备器补办.
        [[nodiscard]] RHI::GraphicsPipelineHandle FindPipeline(ShaderPipelineRequest key) const noexcept;
        /// @brief 在当前设备 context 创建缺少的角色程序, 布局与指定槽. 创建被拒时抛出 ForwardFailure.
        void PreparePipeline(ForwardDevice &owner, ShaderPipelineRequest key, const Shader::ProductPackages &packages);
        /// @brief 用实际颜色集合验证两阶段资源和设备限额. 首次使用可建立共享布局, Program 链接留到实际绘制需求.
        void CheckLightingBindings(ForwardDevice &owner, Shader::ProductShader role, const Shader::RhiProgram &program)
            const;
        /// @brief 借用该角色已载入包的内容摘要, 尚未载入时为空. 替换程序后重新取值.
        [[nodiscard]] std::string_view ProgramContent(Shader::ProductShader role) const noexcept;
        /// @brief 核对实际原生表中的位置与覆盖程序是否为构建时配对的模块.
        /// @pre role 已在本表装载. 可核对场景位置与覆盖, 选择遮罩, 实体与图标拾取, 编辑叠加和落点取样.
        [[nodiscard]] bool MatchesSelectionCoverage(Shader::ProductShader role) const noexcept;
        /// @brief 接续同设备同角色, 包内容及固定状态相同的 Pipeline. 天空槽随带布局, 颜色角色共用设备布局.
        /// @note 几何程序的摘要复制失败时保留目标槽原状. 成功后两代各自保活其句柄.
        [[nodiscard]] bool ReusePipeline(const ForwardPrograms &source, ShaderPipelineRequest key,
                                         std::string_view content);
        /// @brief 清除由该角色派生的程序和 Pipeline 槽, 兼容的顶点布局和其他角色的句柄可沿用.
        void ReplaceProgram(Shader::ProductShader role) noexcept;

        std::array<Shader::RhiProgram, ForwardColorPrograms> colors;
        std::array<Shader::RhiProgram, DeferredLightingCount> deferredColors;
        std::array<Shader::RhiProgram, SurfacePreviewRoleCount> surfacePreviews; ///< 随同代 Pipeline 保存各预览角色的程序及内容摘要.
        Shader::RhiProgram depth;
        Shader::RhiProgram shadowDepth;
        Shader::RhiProgram selectionMask;
        Shader::RhiProgram editorOverlay;
        Shader::RhiProgram staticViewportPick;
        Shader::RhiProgram pickIcons;
        Shader::RhiProgram placementSample;
        Shader::RhiProgram coreGBuffer;
        Shader::RhiProgram surfaceAux;
        std::array<Shader::RhiProgram, ScreenGeometryRoleCount> screenGeometry;
        std::array<Shader::RhiProgram, ScreenImageRoleCount> screenImages;
        std::array<Shader::RhiProgram, Shader::ScreenColorCount> screenColors;
        std::array<RHI::BindingLayoutHandle, 3> layouts;
        std::string skyContent;
        RHI::BindingLayoutHandle skyLayout;
        RHI::GraphicsPipelineHandle skyPipeline;
        mutable RHI::BindingLayoutHandle editorOverlayLayout; ///< 同设备固定 ABI, 与帧内资源分别准备.
        mutable RHI::BindingLayoutHandle pickIconsLayout;
        mutable RHI::BindingLayoutHandle placementLayout;
        std::array<RHI::InputLayoutHandle, GeometryLayoutCount> inputLayouts;
        std::array<RHI::InputLayoutHandle, GeometryLayoutCount> pickInputLayouts; ///< 第二路逐实例输入存放索引和覆盖标志.
        std::array<RHI::GraphicsPipelineHandle, ScenePipelineCount> pipelines;

    private:
        /// @brief 借用非天空角色的阶段对象, 未加载时摘要为空.
        [[nodiscard]] const Shader::RhiProgram &PackageProgram(Shader::ProductShader role) const noexcept;
        /// @brief 叠加只有一个 Shader 绑定布局, 源代之间共用.
        [[nodiscard]] RHI::BindingLayoutVector OverlayBindings(RHI::Device &device) const;
        /// @brief 按生成接口准备实例顶点输入及 SRGBA8 混合状态. 原生对象齐备后才写入程序表.
        void PrepareEditorOverlay(ForwardDevice &owner, const Shader::ProductPackages &packages);
        /// @brief 仅带 CPU 图标候选的拾取使用此单样本整数 Pipeline.
        void PreparePickIcons(ForwardDevice &owner, const Shader::ProductPackages &packages);
        /// @brief 惰性创建图标仲裁用的常量和深度布局, 供候选预检及实际 Pipeline 共用.
        [[nodiscard]] RHI::BindingLayoutVector PickIconsBindings(RHI::Device &device) const;
        /// @brief 落点使用单像素整数输出的全屏三角形. 只有原生管线就绪才发布程序和管线.
        void PreparePlacement(ForwardDevice &owner, const Shader::ProductPackages &packages);
        /// @brief 惰性取得像素常量和合成对的固定布局, 供热重载预检与管线创建共用.
        [[nodiscard]] RHI::BindingLayoutVector PlacementBindings(RHI::Device &device) const;
        /// @brief 颜色和表面角色共用几何集合, 受光角色按配方附加灯光集合.
        [[nodiscard]] RHI::BindingLayoutVector GeometryBindings(ForwardDevice &owner, Shader::ProductShader role) const;
        /// @brief 屏幕光照组合 Froxel, 表面采样和灯光布局. 表面集合只保留片元重建所需的绑定.
        [[nodiscard]] RHI::BindingLayoutVector DeferredBindings(ForwardDevice &owner, Shader::ProductShader role) const;
        /// @brief 按颜色角色取得通过包级准入的阶段对象. 三种阴影诊断共用基色覆盖和数组查询配方.
        void PrepareLighting(ForwardDevice &owner, Shader::ProductShader role, const Shader::ProductPackages &packages);
        /// @brief 在当前固定角色槽准备全屏颜色程序及其三个集合, 交由冻结帧持有.
        void PrepareDeferredLighting(ForwardDevice &owner, ShaderPipelineRequest key,
                                     const Shader::ProductPackages &packages);
        /// @brief 按独立预览接口建立固定单样本颜色 Pipeline. 结果沿普通 Shader 代保活.
        void PrepareSurfacePreview(ForwardDevice &owner, ShaderPipelineRequest key,
                                   const Shader::ProductPackages &packages);
        /// @brief 按全屏角色的活动纹理槽和附件格式准备 Pipeline. 具体图版本在帧内绑定.
        void PrepareScreenImage(ForwardDevice &owner, ShaderPipelineRequest key,
                                const Shader::ProductPackages &packages);
        /// @brief 准备只写工作色 RGB 的天空 Pipeline, 成功后保存其包摘要供下次换代比较.
        void PrepareSky(RHI::Device &device, const ForwardPackagePaths &paths, const Shader::ProductPackages &packages);
    };

    /// @brief 一个设备会话内原子选择的程序表. 旧表由冻结帧持有, 未变化的兼容项可在候选间共用.
    /// generation 标识选中的表, 表内仍可补装程序. 候选从活动表复制准备进度, 只能在同一代内比较该进度.
    struct ForwardShaderGeneration
    {
        ForwardShaderGeneration(RHI::Device &owner, Core::BoundedText nativeIdentity)
            : device(&owner), driver(nativeIdentity), programs(owner) {}
        RHI::Device *device;
        Core::BoundedText driver;
        ForwardPrograms programs;
        PostProcess::DisplayDevice::ProgramTable display;
        std::uint64_t generation = 1;
        std::uint64_t preparationRevision{}; ///< 代内的原生准备及接续进度, 供装载清单判断是否需要重取.
        std::array<std::uint64_t, Shader::ProductShaderCount> changedAt{}; ///< 各产品包最近一次语义换代.
    };

    /// @brief 磁盘包的拒绝观察. 文件写入后可立即重读, 保留时间戳的替换或临时读失败按限频重试.
    struct RejectedShaderFile
    {
        std::filesystem::path path;
        std::filesystem::file_time_type written;
        std::chrono::steady_clock::time_point retryAfter;
        bool retry{}; ///< 仅在帧前更新, 同帧补备沿用此次决定.
    };

    /// @brief 带程序角色的自持诊断. 初始化或全局观察失败时, role 可为 Count.
    struct ShaderPreparationFailure
    {
        Shader::ProductShader role;
        Core::BoundedText text;
        std::optional<std::size_t> variant; ///< 原生失败的固定状态槽. 包级拒绝覆盖角色, 源诊断可不涉及槽.
        std::unique_ptr<RejectedShaderFile> file; ///< 仅活动代从磁盘读取失败的包持有路径与重试时机.
        ShaderFailureStage stage = ShaderFailureStage::Active;
        /// 编译报告可以由诊断继续共享. 设备准备失败时可为空, 不影响失败键的重试条件.
        std::shared_ptr<const Shader::CompilationReport> report;
    };

    /// @brief 设备线程维护静态驻留目录, 程序代和容量账本. stamp 只区分准备轮次与消费者.
    /// 帧槽另行保有实际使用的存储代. GPU 完成由宿主确认, 不能从 stamp 或目录状态推断.
    struct ForwardDevice
    {
        enum class ShaderPreparationPhase : std::uint8_t { Admission, Active, Candidate };

        /// @brief 当前请求自持的 CPU 包及设备准入进度. 新请求整体撤销, 固定状态槽失败重选时继续持有.
        struct ShaderCandidateInput
        {
            Shader::ProductPackages packages;
            std::optional<std::size_t> nextBinding; ///< 空表示尚未通过 CPU 准入. 完成时等于目录大小.
        };

        /// @brief 单个覆盖角色在设备会话内的配套包校验状态. 摘要缺失时按重试时间读取.
        struct PreviewGeometryReference
        {
            std::optional<std::array<char, 64>> digest;
            std::chrono::steady_clock::time_point retryAt = std::chrono::steady_clock::time_point::min();
        };

        ForwardDevice(RHI::Device &source, const ForwardPackagePaths &paths, std::uint32_t textureLimit,
                      std::uint32_t uniformAlignment, Core::BoundedText nativeIdentity,
                      ShaderPreparationLimits shaderLimits);
        /// @brief 登记几何或天空键并查询 Active. 缺项返回空句柄, 已登记的硬失败抛出 ForwardFailure.
        [[nodiscard]] RHI::GraphicsPipelineHandle RequestShader(ShaderPipelineRequest key);
        /// @brief 查询指定角色和变体的源码及原生准备结果, 不改写活动表和使用统计.
        /// @return 空值表示可用. ShaderPending 可以跨轮等待, 硬失败保留具体角色及原因.
        [[nodiscard]] std::optional<ForwardFailure> CheckSwitchShader(ShaderPipelineRequest key) const noexcept;
        /// @brief 核对冻结帧参绘的覆盖程序是否仍与本会话安装的配套包一致.
        /// 仅诊断重画调用. 读取失败时撤回预览, 后续准备会限频重试, 校验成功的摘要保留到会话结束.
        [[nodiscard]] bool MatchesInstalledPreviewGeometry(Shader::ProductShader role,
                                                            std::string_view content) noexcept;
        /// @brief 登记本 View 的整条显示链. 返回 true 时, 该链可从 Active 取得全部阶段.
        [[nodiscard]] bool RequestDisplay(const ViewLayouts &layouts, DisplaySettings settings);
        /// @brief 仅在帧前 owner 阶段尝试接纳当前包并推进一次有界的原生工作.
        /// @param continueActive 同帧补备只推进活动表, 沿用本轮已消耗的额度和已登记的失败.
        void AdvanceShaders(std::uint64_t request, std::optional<Shader::ReloadResult> result,
                            bool continueActive = false) noexcept;
        /// @brief 候选程序代已满足本帧登记的管线需求, 且退休队列能容纳旧代.
        /// LUT 及矩形常量由各 View 单独准入.
        [[nodiscard]] bool ShaderCandidateReady() const noexcept;
        /// @brief 构图前核对最新源修订, 只在已准备的候选仍具备资格时切换.
        void PublishShaders(std::uint64_t request, std::optional<Shader::ReloadResult> result) noexcept;
        /// @brief 将上下文首个错误附加到本轮刚失败的原生工作, 供同一诊断快照读取.
        void RecordShaderDiagnostic(const Core::BoundedText &reason) noexcept;
        /// @brief 分配共享图候选的准备代. 本轮首次准备时开始独立的驻留诊断区间.
        void Begin(std::uint64_t &residencyBegin);
        /// @brief 按成功提取的完整图元表撤下不再使用的实体与基点组合. 隐藏和被剔除的图元仍可保留行.
        /// 实例覆盖按实体代保留, 不依赖局部基点.
        /// 外置纹理以覆盖固定的图像版本为准. 共享材质, 几何和内嵌图像随模型代管理.
        /// 待确认候选独立保有其所需资源, 即使当前场景为空.
        /// @note 只在调用期间借用 scene. 建表失败保留上次观察, 已提交的 Draw 继续持有原区间.
        void ObserveGeometry(const SceneFrame &scene);
        /// @brief 撤销已无活动来源的静态缓存命中资格. 现有帧槽继续保有实际代.
        void RetireModel(const AssetVersionKey &version) noexcept;
        /// @brief 开始独立 View 的工作集记账, 为其它已规划策略保留尚待分配的容量.
        void BeginView(std::size_t index, ResidencyDemand protectedResidency, ViewId view = {});
        /// @brief 回到先前已规划的同一路, 继续使用去重记录, 并按此轮仍有效的对端需求更新分配上限.
        void ResumeView(std::size_t index, ResidencyDemand peerResidency) noexcept;
        /// @brief 检查该代是否已接受或已在本轮登记使用. 共用待写代的调用方须确保本批已持有生产者.
        [[nodiscard]] bool Current(const Allocation &entry) const noexcept;
        /// @brief 每代每轮只计一次工作集占用, 超出单 View 硬预算时抛 ForwardFailure.
        void Use(Allocation &entry);
        /// @brief 新分配和缓存命中共用同一工作集准入及诊断.
        void CheckViewCapacity(std::size_t bytes);
        /// @brief 分配前核对单 View 及全缓存容量, 尝试淘汰空闲代, 仍受占用时返回等待错误.
        void Reserve(std::size_t bytes, ResidentStorage storage = ResidentStorage::Standalone);
        /// @brief 核对一组未分配的设备驻留需求, 包括其它有效计划需要保留的余量.
        /// 仅淘汰空闲代. 实际字节和条目仍随分配对象寿命记账.
        void CheckDeviceResidency(ResidencyDemand demand);
        /// @brief 扣除实际存储和有效预留后, 返回可供新申请使用的设备字节数和条目数. 不驱逐缓存.
        [[nodiscard]] std::pair<std::size_t, std::size_t> AvailableResidency(ResidencyDemand reserved) const noexcept;
        /// @brief 按本轮起始代过滤各路工作集. 起始代为零时只返回设备账目和上限, 不沿用上一轮拒因.
        [[nodiscard]] ForwardResidencyBudget ResidencyBudget(std::uint64_t residencyBegin) const noexcept;
        /// @brief 冻结本轮实际拒绝的额度与请求, 再沿原准备失败路径交付.
        [[noreturn]] void RejectResidency(ViewSettingReason reason, const char *resource,
                                         std::size_t requested, std::size_t retained, std::size_t limit);
        /// @brief 当前步骤是否须为其它有效 View 保留设备容量.
        [[nodiscard]] bool HasProtectedResidency() const noexcept
        {
            return protectedResidency.entries != 0 || protectedResidency.coverageWhite;
        }
        /// @brief 从兼容页中借出一个新代的区间. 失败由已有准备边界回收未发布区间.
        /// @param tableRows 非零时按 ABI 的固定行数创建表页. 为零时按区间申请几何存储, 余量充足才扩页.
        void AllocateSlice(PageSlice &slice, const Allocation &owner, GraphUsage usage, std::uint8_t layout,
                           std::size_t bytes, std::size_t alignment, std::size_t tableRows = 0);
        /// @brief 只删除缓存独占且本轮未使用的代. 帧槽保有的引用阻止在途代被提前扣账.
        void EvictUnused() noexcept;

        RHI::Device &device;
        std::uint32_t maxTextureSize;
        std::uint32_t uniformAlignment;
        const ForwardPackagePaths packagePaths;
        const Core::BoundedText shaderDevice;
        const ShaderPreparationLimits shaderLimits;
        ShaderDemand shaderDemand; ///< 本轮各路实际请求的键并集.
        ShaderPreparationStatistics shaderStatistics;
        std::shared_ptr<ForwardShaderGeneration> activeShaders;
        std::shared_ptr<ForwardShaderGeneration> candidateShaders;
        std::vector<std::weak_ptr<const ForwardShaderGeneration>> retiredShaders;
        std::vector<RHI::GraphicsPipeline *> countedPipelines; ///< 预留全部表的计数空间, 只在 owner 内借用.
        Shader::ProductPackages activePackages;
        std::array<PreviewGeometryReference, Shader::ProductShaderCount> installedPreviewGeometry{};
        std::optional<ShaderCandidateInput> candidateInput;
        bool sourcePending{};
        bool shaderCacheDirty{};
        bool retryOnReselection{}; ///< 已观察到候选的原生失败键退出计划, 同一键再出现时重试.
        std::optional<ShaderPreparationFailure> sourceFailure;
        std::vector<ShaderPreparationFailure> activeFailures; ///< 保留活动代仍在需求中的失败角色或单键及首因.
        std::optional<ShaderPreparationPhase> lastShaderFailure; ///< 记录本次推进失败的诊断归属.
        PostProcess::DisplayDevice display;
        std::array<RHI::BindingLayoutHandle, 2 * ForwardPerPassLayouts> lightLayouts; ///< 基础和 sheen 的固定配方.
        std::array<RHI::BindingLayoutHandle, 2 * ForwardPerPassLayouts> aoLightLayouts;
        std::array<std::array<RHI::BindingLayoutHandle, 2 * ForwardPerPassLayouts>, 2> contactLightLayouts;
        std::array<std::array<RHI::BindingLayoutHandle, 2 * ForwardPerPassLayouts>, 4> reflectionLightLayouts;
        std::array<RHI::BindingLayoutHandle, Shader::RefractionProgramCount> refractionLightLayouts;
        RHI::BindingLayoutHandle froxelViewLayout; ///< 首次需要 Froxel Pipeline 时准备, 同设备各代共用.
        RHI::BindingLayoutHandle deferredSurfaceLayout; ///< 屏幕常量和最终表面采样, 同设备各代共用.
        std::shared_ptr<ResidencyCapacity> capacity = std::make_shared<ResidencyCapacity>();
        std::uint64_t stamp = 0;
        std::uint64_t frameBegin = 0; ///< 本候选最早使用代, 各 View 再单独推进 stamp.
        /// @brief 一路 View 从规划到补办 caster 准备共用的额度. 同一存储在该 stamp 内只计一次.
        struct ViewBudget
        {
            std::uint64_t stamp{};
            std::size_t bytes{};
            std::size_t entries{};
            ViewId view;
        };
        std::array<ViewBudget, ForwardViewCount + 1> viewBudgets;
        std::size_t preparingView = 0;
        ResidencyDemand protectedResidency; ///< 当前步骤中其它有效策略尚未物化的设备需求.
        ForwardFrameData *reclaimableDrawBuffers{}; ///< 只在收集当前安全槽 Draw 时借用, 私有绘制缓冲尚未绑定.
        std::uint64_t materialRequests = 0;
        std::uint64_t materialHits = 0;
        std::uint64_t materialGeneration = 0;
        std::uint64_t materialBindingRequests{}, materialBindingHits{}, materialBindingGeneration{};
        std::optional<ForwardResidencyBudget::Pressure> residencyPressure;
        std::uint64_t pageOrdinal = 0;
        std::vector<std::shared_ptr<BufferPage>> pages = std::vector<std::shared_ptr<BufferPage>>(0);
        std::map<GeometryKey, std::shared_ptr<GeometryRef>> geometry;
        Scene::SceneId geometryScene;
        std::uint64_t geometryStructure{};
        std::uint64_t geometryContent{};
        std::vector<AssetVersionKey> geometryVersions = std::vector<AssetVersionKey>(0);
        std::shared_ptr<PreparedModelAssets> modelCandidate;
        bool modelOwnershipChanged{}; ///< 候选移交或撤销后, 即使 Scene 未变也重查目录归属.
        std::map<TextureKey, std::shared_ptr<ResidentTexture>> textures;
        std::map<ObjectRowKey, ObjectRow> objects;
        std::map<MaterialKey, MaterialEntry> materials;
        std::map<std::pair<std::uint64_t, SamplingKey>, std::weak_ptr<const RHI::BindingSetHandle>> materialBindings;
        std::map<SamplerKey, RHI::SamplerHandle> samplers;
        std::shared_ptr<ResidentTexture> white;
        std::shared_ptr<LightTable> emptyLights; ///< 初始化后只读, 供诊断, 零灯及全 Unlit 工作集使用.
        Scene::SceneId encodedLightScene;
        std::uint64_t encodedLightStructure{};
        std::map<std::pair<std::uint32_t, std::uint64_t>, EncodedLight> encodedLights; ///< 当前 Scene 的实体槽和代.
        EnvironmentCache environmentCache;
        std::map<std::pair<EnvironmentKey, EnvironmentCubeRole>, ResidentEnvironment> environmentTextures;
        std::shared_ptr<ResidentTexture> dfgTexture;
        RHI::SamplerHandle environmentSampler;
    };

    /// @brief 中止本次准备并携带有界原因, 由 ForwardRenderer::Prepare 转换为可见结果.
    [[noreturn]] void Reject(ViewSettingReason reason, std::string_view description);
    /// @brief 按两组 UV 和两层切线的需求生成交错流偏移和步长, 必有 position/normal/color.
    [[nodiscard]] VertexLayout StaticVertexLayout(std::uint8_t attributes) noexcept;
    /// @brief 把实际阶段及光照角色和固定状态映射到一个无碰撞的准备槽.
    [[nodiscard]] ShaderPipelineRequest GeometryRequest(std::uint8_t layout, bool mirrored, bool doubleSided,
                                                        SurfacePhase phase, LightingProgram kind,
                                                        MaterialColorProfile color = MaterialColorProfile::Core) noexcept;
    /// @brief 分配 Common 进出的普通缓冲. 只读表从结构步长定义角色, 内容尚未初始化.
    [[nodiscard]] RHI::BufferHandle AllocateBuffer(RHI::Device &device, GraphUsage usage, std::size_t size,
        std::uint32_t stride = 0, const char *name = "Forward buffer");
    /// @brief 创建并记账常量. set 有值时建立固定 View 集合, 否则由图声明实际绑定.
    [[nodiscard]] std::shared_ptr<ConstantRow> CreateConstantRow(ForwardDevice &device, std::size_t bytes,
                                                                  std::optional<std::size_t> set);
    /// @brief 为有 Draw 的颜色 Pass 选择普通灯表或共享零表, 将匹配的表留在 frame.activeLights.
    /// @param usesLighting 当前有 Draw 在直接光或物理模式受光. 为假或可见灯为空时使用零表.
    /// @pre frame 所在帧槽已可安全重写. 编码或额度失败沿 Forward 准备入口返回, 整个候选停止.
    void PrepareLightTable(ForwardDevice &device, ForwardFrameData &frame, const PreparedView &view,
                           bool usesLighting);
    /// @brief 冻结当前有效角色与曝光. 产品未准备时中止当前正常候选, 由 View 保留旧接受输出.
    void PrepareEnvironment(ForwardDevice &device, ForwardFrameData &frame, const PreparedView &view,
                            PreviewMode mode, bool litDraws);
    /// @brief 复用已接受或本批能完整生产的纹理. 从未录制的代可原地补传, 已尝试写入的未接受代另建存储.
    /// @pre image 来自固定的已发布 CPU 记录, key 包含对应版本, 颜色解释和 mip 策略.
    [[nodiscard]] std::shared_ptr<ResidentTexture> PrepareTexture(ForwardDevice &device, UploadBatch &uploads,
        const TextureKey &key, const Asset::Rgba8Image &image);
    /// @brief 为缺席槽提供共享线性白图, 首次使用仍须经同一图上传及接受确认.
    [[nodiscard]] std::shared_ptr<ResidentTexture> WhiteTexture(ForwardDevice &device, UploadBatch &uploads);
    /// @brief 对合法 glTF sampler 填入本预览 profile 的线性过滤缺省值, 保留显式环绕和 mip 选择.
    [[nodiscard]] SamplerKey EffectiveSampler(const Asset::ModelSampler &sampler) noexcept;
    /// @brief 共享合法枚举组合的 sampler, LOD 可访问范围由对应纹理层数约束.
    [[nodiscard]] RHI::SamplerHandle PrepareSampler(ForwardDevice &device, const SamplerKey &key);
    /// @brief 根据拟提交实体准备可参与的静态布局与材质, 包含主色, 覆盖和独立表面角色.
    /// @note 将所需 GPU 存储交给候选持有, View 的动态工作集仍由正常帧规划.
    void PrepareModelAssets(ForwardDevice &device, UploadBatch &batch, ForwardEncodingCounts &encodings,
        const Scene::Scene &scene, const Scene::Change &change, const Asset::ModelRecord &model,
        PreparedModelAssets &candidate);
    /// @brief 准备主可见集及程序键. 按诊断选择或实际受光材质决定查询范围, 再为需要重绘的层准备 caster.
    /// 有可绘项时, 按有效策略的间接命令字节数和设备归属筛选槽内缓冲. 匹配的缓冲留给选路及失败回退.
    /// @param shadowLight 诊断时借用选中组. 空指针选择基础预览, 受光分支可从 view 取得多个组.
    /// @param coverage 仅主视口颜色计划传入空的统计工作区, 其余消费者传空指针.
    /// @note 准备失败时只撤回本路的工作集. 只有完整枚举后随拒因带出的统计可供外部展示.
    /// @pre 调用方已取得此 View 所在帧槽的安全复用资格.
    void PlanDraws(ForwardDevice &device, ForwardFrameData &frame, const PreparedView &view, PreviewMode mode,
                   const ShadowLightPlan *shadowLight, PreviewCoverage *coverage);
    /// @brief 从本帧选定代取得每个批次和天空所需的句柄. 缺项报告等待或硬失败, 不创建 Pipeline.
    void ApplyDrawShaders(ForwardDevice &device, ForwardFrameData &frame, const PreparedView &view);
    /// @brief 从同一灯光配方选择该策略的候选来源.
    [[nodiscard]] LightingProgram OpaqueColorProgram(const ForwardFrameData &frame, OpaquePath path) noexcept;
    /// @brief 核对当前可见表面对所选表面及颜色路径所需的原生键.
    [[nodiscard]] std::optional<ForwardFailure> CheckOpaqueShaders(const ForwardDevice &device,
        const ForwardFrameData &frame, const ViewResourceNeeds &needs, LightingProgram program) noexcept;
    /// @brief 由批首确定核心或辅助 MRT 的实际角色, 供绑定与生产回执使用.
    [[nodiscard]] ShaderPipelineRequest SurfaceShader(const MaterialRow &material, const DrawRecord &draw,
                                                       bool eligibility) noexcept;
    /// @brief 从冻结批首取得紧凑配方. readOnlyDepth 只供无资格字段的诊断重画.
    [[nodiscard]] ShaderPipelineRequest CompactSurfaceShader(const DrawRecord &draw, bool eligibility,
                                                             bool readOnlyDepth = false) noexcept;
    /// @brief 获取同一普通 View 实际使用的几何颜色键.
    [[nodiscard]] ShaderPipelineRequest OpaqueColorShader(const ForwardFrameData &frame, const DrawRecord &draw)
        noexcept;
    /// @brief 从批首和已选受光配方派生只读等深的颜色角色, 各屏幕输入按本次实际读者组合.
    [[nodiscard]] ShaderPipelineRequest ScreenColorShader(const ForwardFrameData &frame,
        const DrawRecord &draw, bool ao, bool contact, bool reflection = false) noexcept;
    /// @brief 从有效策略的间接参数, 覆盖输入, 屏幕常量和 CPU Froxel 推导分配及写入需求.
    [[nodiscard]] OpaqueResourceDemand OpaqueRequirements(const ForwardDevice &device, const ForwardFrameData &frame,
        const PreparedView &view, bool coreLighting, LightingProgram program) noexcept;
    /// @brief 完成所选路径的批次, 覆盖绑定, 屏幕常量和 Froxel. 局部失败保留先前已准备的策略.
    /// @pre 当前设备记账已指向该 View 及此步骤须保护的对端驻留, 上传批尚未封存.
    void PrepareOpaqueResources(ForwardDevice &device, ForwardFrameData &frame, const PreparedView &view,
        const ViewResourceNeeds &needs, LightingProgram program, const GraphBufferSupport &buffers);
}
