#pragma once

/// @file
/// @brief CPU 资产请求, 拥有型版本及图片采样语义. 主线程掌管请求与发布, 只读预览另取值快照.

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <span>
#include <stop_token>
#include <string>
#include <variant>
#include <vector>

#include <Core/ContentHash.hpp>
#include <Core/Error.hpp>
#include <Core/Identity.hpp>
#include <Core/ResourceIO.hpp>

namespace Physara::Asset
{
    struct AssetTag;
    using AssetId = Core::Identity<AssetTag>;

    /// @brief 单个 manager 内成功准入的请求序号, 0 表示没有请求; 不等于已发布内容版本.
    struct RequestId
    {
        std::uint64_t value = 0;
        bool operator==(const RequestId &) const = default;
    };

    /// @brief 进程内已发布的内容版本, 0 表示还没有有效内容.
    struct ContentRevision
    {
        std::uint64_t value = 0;
        bool operator==(const ContentRevision &) const = default;
    };

    /// @brief 最近一次请求的状态. CpuReady 只确认 CPU 内容, 失败或取消不清空已发布版本.
    enum class AssetState
    {
        Unloaded,
        Loading,
        CpuReady,
        Failed,
        Cancelled
    };

    enum class AssetError
    {
        InvalidConfiguration,
        InvalidPath,
        CannotOpen,
        IncompleteRead,
        SourceByteLimit,
        HashFailed,
        UnsupportedEncoding,
        InvalidImage,
        ImageByteLimit,
        PixelCapacity,
        AssetCapacity,
        QueueFull,
        Stopped,
        InvalidAsset,
        IdentityExhausted,
        OutOfMemory,
        WorkerUnavailable,
        UnexpectedFailure,
        InvalidModel,
        UnsupportedModel,
        ModelByteLimit
    };

    /// @brief 跨 worker/owner 传递的自持失败值, 文本截断不影响可判断的错误类别.
    struct AssetFailure
    {
        AssetError reason;
        Core::BoundedText description;
    };

    enum class ImageEncoding
    {
        Png,
        Jpeg
    };

    /// @brief 单层 RGBA8, 从顶部起按行无填充存储. 共享同份只读像素的引用沿用解码时取得的额度.
    struct Rgba8Image
    {
        ImageEncoding encoding;
        std::uint32_t width;
        std::uint32_t height;
        bool hasSourceAlpha;
        std::size_t byteCount;
        std::shared_ptr<const unsigned char[]> storage;

        static constexpr std::uint32_t MipLevels = 1;
        [[nodiscard]] std::size_t RowBytes() const noexcept { return static_cast<std::size_t>(width) * 4; }
        [[nodiscard]] std::span<const unsigned char> Pixels() const noexcept { return {storage.get(), byteCount}; }
    };

    /// @brief 从已限长的内存快照解码单张程序图片. 像素自持, 不登记项目资产.
    /// @param bytes 仅在调用内借用. 按签名识别 PNG 或 JPEG, 具体角色要求由调用者核对.
    /// 程序 PNG 逐块核对 CRC 直至 IEND. 项目图像的共享额度入口保持原来的格式合同.
    /// @param imageLimit 单图解码后的 RGBA8 字节上限, 源文件长度由调用者限制.
    /// @return 成功时返回顶部行在前的完整像素, 格式或额度不符时返回 AssetFailure.
    /// @note 每次调用独立记账. C++ 分配异常由加载边界处理.
    [[nodiscard]] std::variant<Rgba8Image, AssetFailure>
    DecodeImage(std::span<const std::byte> bytes, std::size_t imageLimit);

    /// @brief 成功发布的完整记录. source 是项目资源根相对路径, 指纹覆盖实际解码的源字节.
    /// @note manager 仅交付 const 共享引用; 后续替换或 manager 析构不使已持有的版本失效.
    struct ImageRecord
    {
        AssetId asset;
        ContentRevision revision;
        std::filesystem::path source;
        Core::Sha256Digest sourceFingerprint;
        Rgba8Image image;
        std::size_t sourceByteCount{}; ///< 实际源文件字节数, 供文档核对读取上界, 与解码后的 image.byteCount 分开.
    };

    using ImageVersion = std::shared_ptr<const ImageRecord>;

    /// @brief 由采样槽指定像素的解释. 清漆强度取线性 R, 粗糙度取线性 G, 法线独立解码 RGB.
    /// sheen 颜色走 sRGB 解码, sheen 粗糙度直接读取 A. 同一源图可同时用于这两个槽.
    enum class ImageUse
    {
        BaseColor,
        EditorColor,
        Emissive,
        Normal,
        OcclusionRoughnessMetallic,
        LinearData,
        Specular,
        SpecularColor,
        Clearcoat,
        ClearcoatRoughness,
        ClearcoatNormal,
        SheenColor,
        SheenRoughness,
        Anisotropy, ///< 线性 RG 是切线方向, B 是强度, A 不参与采样.
        Iridescence, ///< 线性 R 是薄膜强度乘数.
        IridescenceThickness, ///< 线性 G 是薄膜厚度端点之间的插值系数.
        Transmission, ///< 线性 R 是光学透射的乘数.
        VolumeThickness ///< 线性 G 缩放 mesh 空间厚度.
    };

    enum class ImageDomain
    {
        Srgb,
        LinearData,
        LinearRadiance
    };

    enum class AlphaMeaning
    {
        StraightCoverage,
        Opaque,
        Ignored,
        Data
    };

    /// @brief 同一用途在模型内嵌图像与项目纹理中的采样解释.
    struct ImageSampling
    {
        ImageDomain domain;
        AlphaMeaning alpha;
    };

    /// @brief 沿用途解释 RGB 和 A. hasSourceAlpha 只影响覆盖槽的缺省值.
    [[nodiscard]] std::optional<ImageSampling> DescribeImageSampling(ImageUse use, bool hasSourceAlpha) noexcept;

    /// @brief 采样解释独立于像素. image 的拥有引用固定了 AssetId 和 ContentRevision.
    /// use 是用途身份的一部分; DescribeImage 只附加解释, 不转换字节或生成 GPU 资源.
    struct ImageSample
    {
        ImageVersion image;
        ImageUse use;
        ImageDomain domain;
        AlphaMeaning alpha;
    };

    /// @brief 描述现有版本的用途, 共享存储并保留原通道. 无有效图像或用途时返回空.
    [[nodiscard]] std::optional<ImageSample> DescribeImage(ImageVersion image, ImageUse use) noexcept;

    enum class EnvironmentEncoding
    {
        RadianceHdr,
        OpenExr
    };

    enum class RadianceCalibration
    {
        Relative,
        Absolute
    };

    /// @brief 描述环境输入的编码和标定方式. 解码的 EXR 以文件单位白是否存在确定标定方式.
    struct EnvironmentSource
    {
        EnvironmentEncoding encoding;
        RadianceCalibration calibration = RadianceCalibration::Relative;
        static constexpr ImageDomain Domain = ImageDomain::LinearRadiance;
        static constexpr AlphaMeaning Alpha = AlphaMeaning::Ignored;
    };

    /// @brief 等距柱状环境, 顶部起行的线性 RGB32F, alpha 不参与辐亮度解释.
    struct EnvironmentImage
    {
        std::uint32_t width;
        std::uint32_t height;
        std::shared_ptr<const float[]> storage;
        EnvironmentSource source;
        std::optional<float> whiteLuminance; ///< 文件声明的 cd/m² 单位白. 空值表示相对亮度.

        [[nodiscard]] std::span<const float> Pixels() const noexcept
        {
            return {storage.get(), std::size_t(width) * height * 3};
        }
    };

    /// @brief 不可变环境源版本, 源身份和标定来自同次受控读快照.
    struct EnvironmentRecord
    {
        AssetId asset;
        ContentRevision revision;
        std::filesystem::path source;
        Core::Sha256Digest sourceFingerprint;
        EnvironmentImage image;
        std::size_t sourceByteCount;
    };

    using EnvironmentVersion = std::shared_ptr<const EnvironmentRecord>;

    /// @brief 指向一次准入的目标和请求身份. 合并的调用者共享此值和取消效果.
    struct AssetRequest
    {
        AssetId asset;
        RequestId request;
        bool operator==(const AssetRequest &) const = default;
    };

    /// @brief 最近请求的状态和最后发布版本独立. 刷新失败时两者可同时存在.
    /// @note Status 返回值快照, 后续状态变化需重新查询; published 持有相应版本和像素额度.
    struct AssetStatus
    {
        AssetState state = AssetState::Unloaded;
        RequestId request;
        ImageVersion published;
        std::optional<AssetFailure> failure;
    };

    struct ModelRecord;
    using ModelVersion = std::shared_ptr<const ModelRecord>;

    /// @brief 有效源 scene 下标. 空值表示使用文件默认, 未声明默认时仅自动选择唯一 scene.
    struct ModelImportOptions
    {
        std::optional<std::uint32_t> scene;
        bool operator==(const ModelImportOptions &) const = default;
    };

    /// @brief 模型请求的当前状态与最后发布版本. ModelAsset.hpp 定义记录内容.
    /// 状态是调用时的快照, 失败/取消可与旧 published 共存; 持有 published 同时保有其几何和像素额度.
    struct ModelStatus
    {
        AssetState state = AssetState::Unloaded;
        RequestId request;
        ModelVersion published;
        std::optional<AssetFailure> failure;
    };

    /// @brief 最新环境请求及最后成功的 CPU 版本. 失败或取消时已有版本仍可固定.
    struct EnvironmentStatus
    {
        AssetState state = AssetState::Unloaded;
        RequestId request;
        EnvironmentVersion published;
        std::optional<AssetFailure> failure;
    };

    enum class CatalogKind { Model, Image, Environment };

    /// @brief 浏览目录项只描述项目相对文件, 不持有导入结果, 像素或设备资源.
    struct CatalogEntry
    {
        std::filesystem::path source;
        CatalogKind kind;
        std::vector<std::uint8_t> insensitive; ///< 目录枚举已取得的路径查找规则.

        [[nodiscard]] Core::ResourceNameView Name() const noexcept { return {source, insensitive}; }
    };

    /// @brief 一次发布供各浏览入口使用. 原有资产和场景目录独立记录不完整原因.
    /// 场景只提供普通文件名, 由 Editor 识别文档格式. 它们不能成为加载登记或参与别名归并.
    struct CatalogSnapshot
    {
        std::vector<CatalogEntry> entries; ///< 按实际路径排序, 供显式选中项复用本次扫描的名称证据.
        std::optional<AssetFailure> issue; ///< 只决定三类可加载资产的缺失判据.
        std::vector<std::filesystem::path> directories; ///< 可加载资产所属的已观察目录, 包含空目录.
        bool directoriesTruncated{}; ///< 仅目录记录超出预算, 不能据此判定文件枚举不完整.
        Core::ResourceListing scenes; ///< 同一请求内单独枚举的 Scenes, 仍含普通 JSON 等非场景文件.

        /// @brief 按精确拼写取得本次枚举的条目及其目录规则.
        [[nodiscard]] const CatalogEntry *FindExact(const std::filesystem::path &source) const noexcept;

        /// @brief 精确定位已枚举的模型. 缺席无法提供该路径的目录规则.
        [[nodiscard]] const CatalogEntry *FindModel(const std::filesystem::path &source) const noexcept;

        /// @brief 只有完整快照能证明指定类型及拼写的资源缺失. 匹配使用枚举条目的目录规则.
        [[nodiscard]] bool Missing(const std::filesystem::path &source, CatalogKind kind) const noexcept;
    };

    /// @brief 当前扫描状态和最后可读快照分开保存. 失败不抹去已发布目录.
    struct CatalogStatus
    {
        AssetState state = AssetState::Unloaded;
        RequestId request;
        std::shared_ptr<const CatalogSnapshot> published;
        std::optional<AssetFailure> failure;
    };

    /// @brief 每个服务的工作及存储额度. 模型依赖同样受单文件上限约束, 内嵌图像同样使用像素额度.
    struct ImportLimits
    {
        std::uint32_t assetCount = 256; ///< 同时登记的不同来源及导入配置数.
        std::uint32_t pendingJobs = 8; ///< 排队中, 运行中与完成待取的作业共同占用此额度.
        std::uint32_t workerCount = 2;
        std::size_t sourceBytes = 32 * 1024 * 1024;
        std::size_t imageBytes = 64 * 1024 * 1024;
        std::size_t retainedPixels = 256 * 1024 * 1024; ///< 包含候选和仍被旧版本读者持有的像素.
        std::size_t modelInputBytes = 128 * 1024 * 1024; ///< 每个模型及其实际依赖的累计输入.
        std::size_t modelParseBytes = 48 * 1024 * 1024; ///< JSON 树和 C 元数据 arena 各自上限.
        std::size_t modelGeometryBytes = 128 * 1024 * 1024; ///< 单模型输出与几何准备的上界.
        std::size_t retainedGeometry = 256 * 1024 * 1024; ///< 候选及所有保有模型的几何.
    };

    /// @brief 一次受控读取产生的指纹和图像. 只供预览, 不携带正式资产或请求身份.
    /// @note 调用方保留配对的目录条目和请求号. 指纹只标识这次读取的字节, 不能单独定位来源.
    struct PreviewImage
    {
        Core::Sha256Digest fingerprint;
        std::variant<Rgba8Image, EnvironmentImage> pixels;
    };

    /// @brief 只标识查询时读取的主文件, 不证明依赖或所选层级可以导入.
    /// @note 不含路径或登记身份, 请求方须另存来源. 缺少默认项时只有单项列表可省略编号.
    struct ModelScenes
    {
        Core::Sha256Digest fingerprint;
        std::optional<std::uint32_t> defaultScene;
        std::vector<std::string> names; ///< 保留原顺序和空名, 下标就是源 scene 编号.
    };
    using SceneListResult = std::variant<std::monostate, ModelScenes, AssetFailure>;

    /// @brief 主线程从服务取得的值快照. worker 不借用服务和目录, 像素额度与正式加载分开.
    class PreviewReader final
    {
    public:
        /// @brief 在调用线程同步查阅项目模型的 scene 声明. 不生成加载登记或读取外部依赖.
        /// @note 传入项目相对路径, 调用方安排后台作业. 名称列表超出独立额度时整份拒绝.
        /// @return 取消时交回空值. 调用者须复核项目, 查询身份和正式导入的主文件指纹.
        [[nodiscard]] SceneListResult Scenes(const std::filesystem::path &path, std::stop_token stop) const noexcept;

        /// @brief 同步读取已枚举的纹理或环境. 调用者限制并发量, 缩放后即释放原图.
        /// @pre entry 来自同一项目的目录快照, 调用期间保持有效. 读取器可随作业移交给后台线程.
        /// @note 取消在阶段间生效. 即使取得完整图像, 发布前仍须复核请求, 目录和正式登记.
        /// @return 成功时指纹和像素来自同一文件. 取消返回 monostate, 失败不交付部分像素.
        [[nodiscard]] std::variant<std::monostate, PreviewImage, AssetFailure>
            Read(const CatalogEntry &entry, std::stop_token stop) const noexcept;

    private:
        friend class AssetManager;
        PreviewReader(const Core::ProjectRoot &root, const ImportLimits &limits)
            : m_Root(root), m_SourceBytes(limits.sourceBytes), m_ImageBytes(limits.imageBytes),
              m_ModelInputBytes(limits.modelInputBytes), m_ModelParseBytes(limits.modelParseBytes) {}

        Core::ProjectRoot m_Root;
        std::size_t m_SourceBytes;
        std::size_t m_ImageBytes;
        std::size_t m_ModelInputBytes;
        std::size_t m_ModelParseBytes;
    };

    /// @brief 主线程独占请求表和完成发布. worker 只拥有 CPU 输入和结果.
    /// @note 所有管理接口及析构均由同一主线程串行调用, 只读版本可独立跨线程持有.
    /// 创建后首个实际需求启动 worker. 析构停止接单和发布并收拢所有作业.
    class AssetManager final
    {
    public:
        using Creation = std::variant<std::unique_ptr<AssetManager>, AssetFailure>;
        using Submission = std::variant<AssetRequest, AssetFailure>;

        /// @brief 创建 CPU 资产 owner. root 已通过选择校验, 实际访问还需匹配目录身份.
        /// @return 配置拒绝或内部预留失败时返回 AssetFailure, 成功时尚未启动线程或读取资产.
        [[nodiscard]] static Creation Create(Core::ProjectRoot root, ImportLimits limits = {});

        /// @brief 借用本服务绑定的项目, 供文档与刷新使用同一已确认身份.
        /// @note 服务替换或销毁后引用失效. 交给 worker 时复制整个根, 包括已确认的目录身份.
        [[nodiscard]] const Core::ProjectRoot &Root() const noexcept;

        /// @brief 复制本项目的读取身份和单文件额度. 只读预览不修改登记和正式加载队列.
        /// @note 返回值独立于服务寿命. 服务的 Cancel 和 Shutdown 不负责取消这些读取.
        [[nodiscard]] PreviewReader PreviewSource() const;

        AssetManager(const AssetManager &) = delete;
        AssetManager &operator=(const AssetManager &) = delete;
        ~AssetManager();

        /// @brief 请求 Assets/Textures 或 Assets/Editor 下的图片. 同源同代合并进行中或已就绪的请求.
        /// @return 共享结果的请求身份, 或未准入的有界错误. 失败或取消后可显式再次请求.
        /// @note 队列拒绝不建立 Loading 状态. 外部文件修改须先 InvalidateSource, 不隐式轮询磁盘.
        /// 冷请求可先打开元数据核对别名, 正文与像素解码在 worker 上完成. 环境由 RequestEnvironment 解释为线性辐亮度.
        [[nodiscard]] Submission RequestImage(const std::filesystem::path &source);

        /// @brief 在同一队列中请求 Assets/Models 下的静态模型. 来源与 scene 选项共同标识请求.
        /// @return 成功准入或合并后的请求身份; 拒绝不建立 Loading 状态, 不清除旧版本.
        /// @note 与图片共用 pendingJobs. 默认选择和显式 scene 是不同逻辑 key, 即使最终选择相同 scene.
        /// 冷请求核对文件实际拼写及查找规则, 正文留给 worker. 外部依赖变化后调用 InvalidateSource 再请求.
        [[nodiscard]] Submission RequestModel(const std::filesystem::path &source, ModelImportOptions options = {});

        /// @brief 从 Assets/Environments 请求线性 EXR. 相同源代复用请求, 刷新须先调用 InvalidateSource.
        /// @note StatusEnvironment 的 CpuReady 表示可固定 RGB 和标定. 视口另外按所需用途准备环境.
        [[nodiscard]] Submission RequestEnvironment(const std::filesystem::path &source);

        /// @brief 异步取得有界目录快照. 进行中重复刷新共享请求, 不加载条目.
        /// @note 两侧结果一起发布. CpuReady 仍可包含扫描问题, 失败或取消时保留上次发布的快照.
        [[nodiscard]] std::variant<RequestId, AssetFailure> RefreshCatalog();
        /// @brief 只取消仍匹配的扫描. 作业完成即使迟到也不会覆盖已发布结果.
        void CancelCatalog(RequestId request) noexcept;
        /// @brief 复制当前目录状态. 共享快照不随下一次刷新失效.
        [[nodiscard]] CatalogStatus Catalog() const noexcept;

        /// @brief 按项目相对路径查找现有登记. 精确命中优先, 别名沿目录条目或原登记的查找规则匹配.
        /// @note 只读查询. 模型须提供导入选项, 默认场景用 ModelImportOptions{} 表示.
        [[nodiscard]] AssetId FindRegistered(const std::filesystem::path &source,
            std::optional<ModelImportOptions> model = std::nullopt) const noexcept;

        /// @brief 显式推进已知源代, 撤销旧请求的发布资格. 调用者可另行请求新代.
        /// @return 空值表示失效已生效; 后继请求暂满不会恢复旧资格, 最后有效版本仍可取得.
        /// 当前 Loading 变为 Cancelled, 其它状态变为 Unloaded; 不改变 ContentRevision.
        [[nodiscard]] std::optional<AssetFailure> InvalidateSource(AssetId asset) noexcept;

        /// @brief 退役登记及其发布资格, 归还登记容量. 固定版本按读者寿命继续有效.
        /// @return 空值表示当前登记已卸载; 过期或未知身份失败, 不影响后继代.
        [[nodiscard]] std::optional<AssetFailure> Unload(AssetId asset) noexcept;

        /// @brief 取消 identity 仍匹配的请求. 合并请求的观察者共享这一次取消.
        /// 已发布, 过期或未知请求不变. 未发布载荷由作业交接或关闭释放, 此调用不等待 worker.
        void Cancel(AssetRequest request) noexcept;

        /// @brief 返回自持状态. 未登记身份返回 Unloaded, 已持有的旧版本独立有效.
        [[nodiscard]] AssetStatus Status(AssetId asset) const noexcept;

        /// @brief 查询模型状态. 未登记或其它种类身份返回 Unloaded.
        [[nodiscard]] ModelStatus StatusModel(AssetId asset) const noexcept;
        /// @brief 查询环境请求及版本. 未登记或其它种类身份返回 Unloaded.
        [[nodiscard]] EnvironmentStatus StatusEnvironment(AssetId asset) const noexcept;

        /// @brief 主线程在继续的 CPU 输入轮次调用. 仅处理已经交接的结果.
        /// @return 本次实际发布的新内容版本数, 不计失败, 取消, 过期与相同内容.
        /// @note 单批最多处理 pendingJobs 个完成槽, 不等待仍在执行的任务.
        std::size_t PublishCompleted() noexcept;

        /// @brief 停止新请求和发布, 取消并 join 作业, 释放尚未发布的载荷. 可重复调用.
        /// @note 等待已进入的 I/O/解码调用返回; Status 和既有只读版本仍可查询或持有.
        void Shutdown() noexcept;

    private:
        struct Impl;
        explicit AssetManager(std::unique_ptr<Impl> state) noexcept;
        std::unique_ptr<Impl> m_State;
    };
}
