#pragma once

/// @file
/// @brief 发布创建时的设备选择, 窗口与输入事实及实时设置, 借出 RHI Device.
/// 原生请求, 索引呈现和关闭均由宿主 owner 线程串行推进.

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>

#include "Input.hpp"
#include <GraphicsStatistics.hpp>

#include "Presentation.hpp"

#include <Core/Error.hpp>
#include <Core/Identity.hpp>

namespace Physara::Core
{
    class Diagnostics;
}

namespace Physara::RHI
{
    class Device;
}

namespace Physara::Platform
{
    /// @brief 一个拟录制包的上传准入结果. Pending 可随已有包退休恢复.
    enum class UploadAdmission : std::uint8_t
    {
        Ready,
        Pending,
        ExceedsLimit,
        InvalidState
    };

    namespace Detail
    {
        struct DeviceHostState;
        class VulkanDeviceHost;
        struct DeviceHostFactory;
        struct GlfwAccess;
    }

    /// @brief 创建后端在整个窗口寿命内固定, 省略时沿用 OpenGL.
    enum class GraphicsBackend : std::uint8_t { OpenGL, Vulkan };

    /// @brief 创建一个产品窗口的配置, 尺寸使用窗口逻辑单位.
    struct HostDesc
    {
        std::uint32_t clientWidthLogical = 1280;
        std::uint32_t clientHeightLogical = 720;
        // 仅在 Create 调用期间借用, GLFW 创建时复制标题.
        std::string_view title = "Physara";
        bool visible = true;
        bool vsync = true;
        bool debugContext = false;
        std::size_t presentationSlotCount = 1; ///< Runtime 传入其固定帧槽数, 须位于 [1, MaxPresentationSlots].
        GraphicsBackend backend = GraphicsBackend::OpenGL;
        bool startMaximized = false; ///< 仅可见窗口首显使用. 逻辑宽高仍是还原尺寸请求.
    };

    enum class HostPlatform : std::uint8_t
    {
        Unknown,
        Win32
    };

    /// @brief 创建时查询的默认后缓冲颜色编码, 供末端复制选择转换方式.
    enum class FramebufferEncoding : std::uint8_t
    {
        Unverified,
        Linear,
        SRGB
    };

    /// @brief 产品窗口只接纳已确认的独显或核显. Unknown 表示尚未核实, 不能作为回退.
    enum class AdapterKind : std::uint8_t { Unknown, Discrete, Integrated };

    /// @brief 创建时的适配器选择事实. 只在同一次枚举内比较原编号, 跨后端另核对 LUID 和节点.
    /// LUID 只在本次系统启动周期有效. GL 按名称匹配时可保留系统 LUID, 但未查明上下文节点.
    struct AdapterSelection
    {
        AdapterKind kind{};
        std::optional<std::uint64_t> luid;
        std::uint32_t nodeMask{}; ///< 原生节点位集, 0 表示未知. 只有单位置位时才能归属进程显存读数.
        std::uint32_t preferred{}; ///< 首选原编号. GL 取系统适配器编号, Vulkan 取物理设备枚举编号.
        std::uint32_t selected{}; ///< 实际设备的原编号, 允许与首选不同.
        std::uint32_t attempt{}; ///< 从 1 开始的硬件尝试序号.
        bool performanceOrder{}; ///< 所选组按系统高性能偏好排序时为真, 否则保持原枚举顺序.
        bool matchedByName{}; ///< GL 无可用 LUID 时仅接受硬件上下文与唯一适配器的精确匹配.
    };

    /// @brief 系统进程记账, 不是实际物理驻留量. 每组独立记录不可用原因.
    struct AdapterMemoryGroup
    {
        std::uint64_t usageBytes{};
        std::uint64_t budgetBytes{};
        const char *unavailable = "no qualifying sample"; ///< 原因指向静态字符串, 有效读数时为空指针.
    };

    /// @brief 同一适配器节点的本地和非本地内存段. 仅当相应组的 unavailable 为空指针时可读取数值.
    struct AdapterMemory
    {
        AdapterMemoryGroup local;
        AdapterMemoryGroup nonLocal;
    };

    /// @brief 采样结束且设备仍有效时, 用本次 HostInfo 中的选择结果查询进程用量和预算.
    /// @return 无法唯一定位适配器和节点时两组均不可用. 查询不等待队列完成, 结果可跨宿主关闭保留.
    [[nodiscard]] AdapterMemory QueryAdapterMemory(const AdapterSelection &selection) noexcept;

    /// @brief 自持的创建快照. backend 区分两套设备信息, GL 上下文和默认后缓冲字段只由 GL 填充.
    /// @note 当前尺寸和缩放以 PollEvents 的 WindowState 为准, 呈现设置另查 GetWindowSettings.
    struct HostInfo
    {
        // Vulkan 的 vendor, renderer 和 version 来自同一候选, 缓冲范围与对齐均按该设备的实际限制填写.
        WindowId identity;
        AdapterSelection adapter;
        HostPlatform platform = HostPlatform::Unknown;
        GraphicsBackend backend = GraphicsBackend::OpenGL;
        std::uint32_t glfwMajor = 0;
        std::uint32_t glfwMinor = 0;
        std::uint32_t glfwRevision = 0;
        std::uint32_t glMajor = 0;
        std::uint32_t glMinor = 0;
        std::uint32_t contextFlags = 0;
        bool coreProfile = false;
        bool doubleBuffered = false;
        bool visible = false;
        bool debugContext = false;
        FramebufferEncoding defaultFramebufferEncoding = FramebufferEncoding::Unverified;
        Core::BoundedText vendor;
        Core::BoundedText renderer;
        Core::BoundedText version;
        Core::BoundedText shadingLanguageVersion;
        std::uint32_t maxTextureSizePixels = 0;
        std::uint32_t maxRenderbufferSizePixels = 0;
        std::uint32_t maxUniformBufferBindings = 0;
        std::uint32_t maxStorageBufferBindings = 0;
        std::uint32_t maxCombinedTextureUnits = 0;
        std::uint32_t uniformBufferOffsetAlignmentBytes = 0;
        std::uint64_t maxUniformBufferBlockBytes = 0; ///< 设备对单个 UBO 块的字节上限.
        std::uint64_t maxStorageBufferBlockBytes = 0; ///< 设备对单个 SSBO 块的字节上限.
        std::uint32_t storageBufferOffsetAlignmentBytes = 0; ///< SSBO 绑定起始字节偏移的对齐要求.
        // 记录请求的间隔, 不表示驱动实际执行的等待或测得的呈现耗时.
        std::int32_t requestedSwapInterval = 0;
        double creationSeconds = 0.0;
    };

    /// @brief 失败所在的宿主操作阶段, 与错误原因和原生错误域分别记录.
    enum class HostStage : std::uint8_t
    {
        Validation,
        Reservation,
        GlfwInitialization,
        WindowCreation,
        ContextActivation,
        EntryLoading,
        EnvironmentQuery,
        SwapInterval,
        Ready,
        Shutdown,
        InputSetup,
        EventPolling,
        EventWait,
        RequestApplication,
        RhiCreation,
        RhiShutdown,
        Presentation
    };

    /// @brief 供调用方处理的宿主原因. 关闭失败时还须查 IsStopped 确认是否继续保留所有者.
    enum class HostErrorReason : std::uint8_t
    {
        InvalidConfiguration,
        AlreadyActive,
        WrongThread,
        IdentityExhausted,
        OutOfMemory,
        GlfwInitialization,
        WindowCreation,
        ContextActivation,
        EntryLoading,
        UnsupportedContext, ///< 已查明的上下文或候选能力缺项. Vulkan 初次准入时仅这种拒绝允许换卡.
        EnvironmentQuery,
        SwapInterval,
        Cleanup,
        InternalFailure,
        Stopped,
        ReentrantCall,
        InputOverflow,
        InputInvalidData,
        CounterExhausted,
        EventProcessing,
        RequestApplication,
        RequestRejected,
        RhiCreation,
        RhiShutdown,
        ResourceInUse,
        RhiDrainPending,
        PresentationFailed
    };

    /// @brief 一次宿主操作的首错及附加错误计数, 保留创建代与清理失败上下文.
    struct HostError
    {
        HostErrorReason reason = HostErrorReason::InternalFailure;
        HostStage stage = HostStage::Validation;
        std::optional<WindowId> attempt; ///< 尚未取得进程创建代时为空.
        Core::ErrorContext context;
        std::uint64_t additionalNativeErrors = 0;
        std::optional<Core::ErrorContext> cleanupError;
        std::uint64_t additionalCleanupErrors = 0;
        double elapsedSeconds = 0.0;
        std::optional<std::size_t> requestIndex; ///< 请求应用失败时定位批内首个失败项.
    };

    /// @brief 无分配地格式化自持错误描述, 不执行原生操作, 返回后可跨线程读取.
    [[nodiscard]] Core::BoundedText DescribeHostError(const HostError &error) noexcept;

    inline constexpr std::size_t MaxWindowTitleBytes = 255;

    /// @brief 自持的标题意图, 目标为本次宿主创建代.
    /// @note 运行期标题使用最多 MaxWindowTitleBytes 字节的 UTF-8, 正文中禁止 NUL.
    struct SetWindowTitle
    {
        WindowId window;
        std::string title;
    };

    /// @brief 对原窗口提出同步意图. GL 请求交换区间 1 或 0, Vulkan 只能满足开启同步的请求.
    struct SetWindowVSync
    {
        WindowId window;
        bool enabled;
    };

    /// @brief 分别记录标题和垂直同步的请求, 确认值及拒因. 更新一个字段不抹去另一个字段的结果.
    /// @note requestedSwapInterval 表示用户意图. GL 读回 effectiveSwapInterval, Vulkan 用 fifo 表示已确认的模式.
    struct WindowSettings
    {
        WindowId window;
        std::string requestedTitle;
        std::optional<std::string> effectiveTitle;
        std::optional<Core::BoundedText> titleFailure;
        int requestedSwapInterval = 0;
        std::optional<int> effectiveSwapInterval;
        bool fifo = false; ///< 仅在当前 Vulkan 交换链已确认 FIFO 时为真. 无链时为假, 不代表已关闭同步.
        std::optional<Core::BoundedText> swapIntervalFailure;
    };

    /// @brief 从取样时刻起观察同一宿主 Device 的 Error/Fatal, 供同步命令决定是否继续.
    /// @note 借用宿主回调中的计数和永久 Fatal 事实, 不拥有诊断正文. 在 owner 线程使用并在 Shutdown 前结束.
    class RhiErrorScope final
    {
    public:
        /// @brief 取样有效, 此后无 Error 且宿主从未锁存 Fatal 时为 true. 计数耗尽视为失败.
        /// @note 结果独立于日志写入, 提交是否接受及 GPU 是否完成由调用者另行确认.
        [[nodiscard]] bool IsClear() const noexcept;

    private:
        friend class DeviceHost;
        const std::atomic<std::uint64_t> *m_ErrorCount = nullptr;
        const std::atomic<bool> *m_FatalSeen = nullptr;
        std::uint64_t m_InitialCount = 0;
    };

    /// @brief 独占进程 GLFW 生命周期, 拥有窗口, 原生环境, 输入与 raw/Validation Device.
    /// 按应用提供的索引保有窗口目标和完成观察, 每次只推进一个活动取得.
    /// @par 线程与寿命
    /// 首次 Create 从进程 main 线程调用; 活跃操作限创建线程且不可重入.
    /// diagnostics 必须活到本 owner 完成关闭, 原生借用不得跨成功关闭保留.
    class DeviceHost final
    {
    public:
        using CreateResult = std::variant<std::unique_ptr<DeviceHost>, HostError>;
        using PollResult = std::variant<HostFrameInput, HostError>;

        /// @brief 校验配置并按阶段装配宿主, 任一初始化失败都尝试逆序回滚.
        /// @return Ready 的独占宿主或携带首错及清理上下文的 HostError.
        [[nodiscard]] static CreateResult Create(const HostDesc &desc, Core::Diagnostics &diagnostics) noexcept;
        ~DeviceHost();
        DeviceHost(const DeviceHost &) = delete;
        DeviceHost &operator=(const DeviceHost &) = delete;
        DeviceHost(DeviceHost &&) = delete;
        DeviceHost &operator=(DeviceHost &&) = delete;

        /// @brief 收拢 RHI 后按依赖释放原生环境和 GLFW, owner 线程重复关闭成功.
        /// @pre 先停止并 join 资源使用者, 释放全部资源及额外 Device owner.
        /// @return 宿主先释放自有呈现句柄. ResourceInUse 保留设备和窗口, 释放外部引用后可重试.
        /// RhiDrainPending 时保留原生环境和 owner. 关闭也可能先交回错误而仍未停止, 应保留首错并重试至 IsStopped.
        /// @note 无硬实时保证; 错误线程析构或析构前未收拢 owner 是致命合同违例.
        [[nodiscard]] std::optional<HostError> Shutdown() noexcept;
        /// @brief 查询宿主是否就绪. 排空期间也会返回 false, 判断能否结束关闭应使用 IsStopped.
        [[nodiscard]] bool IsReady() const noexcept;
        /// @brief owner 线程查询原生资源是否已完成收拢. 即使返回 true, 仍须检查 Shutdown 的清理错误.
        [[nodiscard]] bool IsStopped() const noexcept;
        /// @brief 取得自持环境值, 拷贝可跨线程或关闭保留; 活跃 host 本身不并发访问.
        [[nodiscard]] HostInfo GetInfo() const noexcept;
        /// @brief 仅在 owner/Ready 状态借出 Validation Device, 其他情况返回空指针.
        /// @note 借用不增加引用计数. 后续操作失败可能使宿主退出就绪状态, 已有票据不能保证仍可借用设备.
        [[nodiscard]] RHI::Device *GetDevice() const noexcept;
        /// @brief 在就绪宿主的 owner 线程复制原生图形计数. 调度方可对同一设备的两次采样取差.
        /// @return 所属线程及就绪条件满足时返回当时的累计值, 其它情况返回全零.
        [[nodiscard]] RHI::GraphicsOperationCounts ReadGraphicsCounts() const noexcept;
        /// @brief 在就绪宿主的 owner 线程复制上传池容量, 空闲字节和高水位, 不轮询 GPU.
        /// @return 无法取得当前设备或 context 时返回全零.
        [[nodiscard]] RHI::GraphicsUploadStorage ReadUploadStorage() const noexcept;
        /// @brief 在 owner/Ready 状态读取 cube 目标的实测采样能力和面宽上限.
        /// @return 无有效设备时返回 None 并清零 maxEdge. 可用时面宽为设备上限, 格式用途单独判断.
        [[nodiscard]] RHI::FormatSupport QueryCubeFormatSupport(RHI::Format format, std::uint32_t &maxEdge) const noexcept;
        /// @brief 在 owner/Ready 状态读取直接 Dispatch 能力, 用于图的结构化 UAV profile.
        [[nodiscard]] bool SupportsDirectCompute() const noexcept;
        /// @brief 读取单样本 2D 或 2DArray 目标的格式能力和层数上限, 保留各自的 image load/store 位.
        /// @return 未取得就绪设备或目标没有存储用途时返回 None 并将 maxLayers 置零.
        [[nodiscard]] RHI::FormatSupport QueryStorageImageFormatSupport(RHI::Format format,
            RHI::TextureDimension dimension, std::uint32_t &maxLayers) const noexcept;
        /// @brief 在就绪宿主的 owner 线程读取 2D array 同时作深度附件和采样源时的设备上限.
        /// @return 成功时回填单层边长上限 (texel) 和数组层数上限. 设备不可借用或缺少用途时返回 false 并清零二者.
        [[nodiscard]] bool QueryDepthArrayLimits(RHI::Format format, std::uint32_t &maxEdge,
                                                 std::uint32_t &maxLayers) const noexcept;
        /// @brief 在 owner/Ready 状态取样 RHI 错误计数. 多个区间各自持有起点, 可以重叠.
        /// @return 无法取样时返回 IsClear 为 false 的值.
        [[nodiscard]] RhiErrorScope CaptureRhiErrors() const noexcept;
        /// @brief 开始独立帧候选的首错捕获, 并取样其准备/执行区间. 不清除 Fatal.
        /// @pre owner 线程且宿主就绪. 先结束并保存上一候选结果; 同步捕获至下一候选或 Shutdown.
        [[nodiscard]] RhiErrorScope BeginFrameGraphicsDiagnostics() noexcept;
        /// @brief 复制当前候选或生命周期捕获的首个原始 RHI 失败, 无失败时为空.
        /// @note 仅 owner 线程返回捕获值. CaptureRhiErrors 不重开正文捕获, 重开前须保存需要的旧结果.
        [[nodiscard]] std::optional<Core::BoundedText> FirstGraphicsError() const noexcept;
        /// @brief 设备曾报告 Fatal 时停止新渲染, 此事实不代表 context 已失效.
        [[nodiscard]] bool HasFatalGraphicsError() const noexcept;

        /// @brief 预检新 Graphics 包的纹理和缓冲写入. 尺寸为单次写入的紧密字节数, 0 表示省略.
        /// @pre 在宿主所属线程上调用, GL 路径持有当前 context. 无开放录制, chunkSize 取自拟使用的列表.
        /// 提供的序列与实际录制一致, 纹理写入后录制缓冲写入.
        /// @param texels 每笔纹理写的纹素字节数. 非空时与 textureWrites 等长.
        /// @param aligned 每笔缓冲写的源地址与目标偏移是否均按四字节对齐. 非空时与 bufferWrites 等长.
        /// @return Ready 表示物理录制包槽和上传余量均可用. Pending 可在释放占用并收集后重试.
        /// @note Vulkan 省略附加表时按单字节纹素和字对齐缓冲估算. 准入不预留空间, 调用方须按原序录制.
        [[nodiscard]] UploadAdmission CheckUploadCapacity(std::size_t chunkSize,
                                                           std::span<const std::size_t> textureWrites,
                                                           std::span<const std::size_t> bufferWrites,
                                                           std::span<const std::uint8_t> texels = {},
                                                           std::span<const std::uint8_t> aligned = {}) const noexcept;

        /// @brief 一次取得返回拥有型帧, 正常暂不可用状态或宿主错误.
        using PresentationAcquire = std::variant<PresentationFrame, PresentationStatus, HostError>;
        /// @brief 按索引取得最近发布的窗口像素目标, 返回帧时可复用该槽的帧内存储.
        /// @pre 宿主就绪, 由 owner 线程调用. 可用的取得经 Present 或 CancelPresentation 结束.
        /// @note 返回的 entryState 属于本目标代; 取得次数, CPU 帧号及交换结果都不代替该状态事实.
        /// @return 槽忙为 Retry, 等待窗口为 WindowPending, 暂停为 Suspended. 借图出错由宿主收拢取得.
        [[nodiscard]] PresentationAcquire BeginPresentation(std::size_t slotIndex) noexcept;
        /// @brief 在 Open 后, 图接管前交付本次窗口访问. GL 沿已有离屏目标路径录制.
        /// @pre Vulkan 要求活动凭据与同一验证设备的即时 Graphics 列表. 授权后不能将该录制交给普通 Execute.
        /// @return 拒绝不消费本次取得. 成功后使用同一物理录制准备提交, 或由宿主取消.
        [[nodiscard]] std::optional<HostError> AuthorizePresentation(PresentationToken token,
                                                                    RHI::CommandList &commands) noexcept;
        /// @brief 返回已观察的 Vulkan 渲染完成前缀. 不轮询, 不证明呈现退休. GL 或无法借用设备时返回零.
        [[nodiscard]] std::uint64_t CompletedGraphics() const noexcept;
        /// @brief 关联本次取得和闭合 Graphics 列表. 仅 GL 在此发出末端复制.
        /// @param frameSucceeded 表示本次录制已完整初始化颜色, 并且录制与 Close 区间均成功.
        /// 有效颜色已按取得值的 finalState 交回. 失败前缀的目标在完成后换代, 不作为有效颜色读取.
        /// 调用者须保证可再用的其它持久导入状态可靠; 无法证明时沿设备关闭收拢.
        /// @pre commands 来自此宿主的验证设备. 准备成功后由 SubmitPresentation 消费同一次录制.
        /// @return 空值表示可进入提交. GL 保护已发前缀, Vulkan 可以丢弃未提交包并接管取消.
        /// RequestRejected 保留当前取得. 末端原生失败进入宿主关闭收拢.
        [[nodiscard]] std::optional<HostError> PrepareSubmission(PresentationToken token, RHI::CommandList &commands,
                                                                bool frameSucceeded) noexcept;
        /// @brief 委托验证设备提交已关联的列表. Vulkan 可能改走未提交取消, 此时返回 cancelled.
        /// @return 票据与颜色资格. GL 观察登记失败仍返回保护票据, Vulkan 异常接受由宿主独立保活.
        /// @param error 写入本次操作错误. 无错误且未取消时继续调用 Present 消费取得.
        [[nodiscard]] PresentationSubmission SubmitPresentation(PresentationToken token,
                                                                std::optional<HostError> &error) noexcept;
        /// @brief 消费已提交取得. GL 可跳过交换, Vulkan 已接受的有效图即使遇到尺寸变化也须处理呈现信号.
        /// @return 实际调用后以 attempted, swapped 和原生结果区分已尝试和已成功. 出错不撤销此前接受的票据.
        [[nodiscard]] PresentationResult Present(PresentationToken token, std::optional<HostError> &error) noexcept;
        /// @brief 归还未提交取得. GL 仅允许在关联前取消, 已发前缀须提交或随设备收拢.
        /// @note Vulkan 取消时撤销录制授权. 调用者仍须释放未交给队列的列表, 不能将其重新提交.
        [[nodiscard]] std::optional<HostError> CancelPresentation(PresentationToken token) noexcept;

        /// @brief 消费原生事件并发布一批有序输入; 接受的 poll 开始即结束上批 events 借用.
        /// @return 完整输入批次或 HostError, 输入故障不发布成功的部分批次.
        [[nodiscard]] PollResult PollEvents() noexcept;
        /// @brief 等待有限正秒并累积回调, 不发布输入, 不缩短已有 events 借用.
        [[nodiscard]] std::optional<HostError> WaitForEvents(double timeoutSeconds) noexcept;
        /// @brief 顺序应用本次借用的请求, 不保存队列; 原生失败允许此前缀已经生效.
        /// @return 成功为空; 失败的 HostError 通过 requestIndex 定位首个失败项.
        [[nodiscard]] std::optional<HostError> ApplyDeferredRequests(std::span<const HostRequest> requests) noexcept;

        /// @brief 在就绪 owner 线程借用实时设置. 应用请求或重建交换链都可能更新结果.
        /// @return 其它线程或宿主已停止接收操作时为空.
        /// @note 仅在当前宿主寿命内有效. 若要跨请求或跨取得保留观察值, 先复制所需字段.
        [[nodiscard]] const WindowSettings *GetWindowSettings() const noexcept;

        /// @brief 回调与录制之外分别应用窗口设置, 只在原生确认后更新有效值.
        /// @pre 由宿主 owner 线程在本轮 CPU 请求边界调用, 目标身份来自活动窗口.
        /// @return RequestRejected 表示字段拒绝, 宿主仍可用. 其它失败沿宿主合同处理.
        [[nodiscard]] std::optional<HostError> ApplyWindowTitle(const SetWindowTitle &request) noexcept;

        /// @brief 在宿主线程应用 16 和 32 像素窗口图标. 左上起紧密直通 RGBA8, 仅借用到调用返回.
        /// @pre 宿主已就绪, 在原生回调和其它宿主操作之外调用.
        /// @return 尺寸不符或 GLFW 报错时返回 RequestRejected. 不重建或主动显示窗口, 其它错误沿宿主合同处理.
        [[nodiscard]] std::optional<HostError> ApplyWindowIcon(std::span<unsigned char> small,
                                                              std::span<unsigned char> large) noexcept;
        /// @brief 按当前宿主确认垂直同步请求. WGL 回读区间, Vulkan 只支持 FIFO.
        /// @see ApplyWindowTitle
        [[nodiscard]] std::optional<HostError> ApplyWindowVSync(SetWindowVSync request) noexcept;

    private:
        explicit DeviceHost(std::unique_ptr<Detail::DeviceHostState> state) noexcept;
        explicit DeviceHost(std::unique_ptr<Detail::VulkanDeviceHost> host) noexcept;
        std::unique_ptr<Detail::DeviceHostState> m_OpenGL;
        std::unique_ptr<Detail::VulkanDeviceHost> m_Vulkan;
        Detail::DeviceHostState *const m_State; ///< 借用当前唯一宿主的稳定回调状态.
        friend struct Detail::DeviceHostFactory;
        friend struct Detail::GlfwAccess;
    };
}
