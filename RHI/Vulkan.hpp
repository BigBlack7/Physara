#pragma once

/// @file
/// @brief 单队列 Vulkan 设备准入和执行环境装配. 宿主从 Loader 逐台查询 Adapter, 按用途检查能力并创建设备.
/// 宿主保有原生环境的销毁权. 资源, 描述符和管线通过同一个 CreateResourceDevice 结果准备.

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <variant>
#include <vector>

#include <vulkan/vulkan_core.h>

#include "RHI.hpp"

namespace Physara::RHI::Vulkan
{
    /// @brief 布局冲突的坐标. index 是调用方列表下标, set 是按布局模式解析的集合号.
    /// 只检查单个顺序布局时下标和集合号均为零. slot 是逻辑槽, binding 包含类别偏移.
    /// 两项可选坐标用空值表示未提供, 零是有效位置.
    struct LayoutLocation
    {
        std::uint32_t index;
        std::uint32_t set;
        std::optional<std::uint32_t> slot;
        std::optional<std::uint32_t> binding; ///< push 不占原生描述符, 只有逻辑槽.
    };

    /// @brief operation 指向静态诊断名. result 为 VK_SUCCESS 时仍可能缺入口, 缺功能或超限.
    /// @note 限额诊断按 operation 解释为数量, 位掩码或对齐要求与实际偏移. 候选和角色由调用方关联.
    /// unsupported 表示已查明的能力缺项. 是否继续尝试下一候选还取决于窗口宿主所处的阶段.
    struct Failure
    {
        const char *operation;
        VkResult result = VK_SUCCESS;
        std::uint64_t required = 0;
        std::uint64_t available = 0;
        ShaderType stage = ShaderType::None; ///< None 用于跨阶段合计或与阶段无关的检查.
        std::optional<LayoutLocation> location; ///< 只在能定位声明时填写, 不复用限额字段表示下标.
        std::optional<LayoutLocation> first; ///< 两处声明冲突时的首次声明位置.
        bool unsupported = false; ///< 与原生码独立. 例如 VK_ERROR_FORMAT_NOT_SUPPORTED 仍保留原码和缺项标记.

        /// @brief 标记已查明的能力缺项. 保留原诊断名和实际限额, 不从错误文本或 VK_SUCCESS 推断可否换卡.
        [[nodiscard]] static Failure Unsupported(const char *name, std::uint64_t need = 0,
                                                 std::uint64_t actual = 0) noexcept
        {
            return {.operation = name, .required = need, .available = actual, .unsupported = true};
        }
    };

    /// @brief 产出值的操作只交付成功值或失败原因之一. 纯检查用空 Issue 表示通过.
    template<class T>
    using Result = std::variant<T, Failure>;
    using Issue = std::optional<Failure>;

    /// @brief 全局入口与加载环境的 API 版本. 复制 Loader 不延长动态库或扩展名的寿命.
    struct Loader
    {
        PFN_vkGetInstanceProcAddr resolve;
        PFN_vkCreateInstance createInstance;
        std::uint32_t version;
        std::span<const char *const> surfaceExtensions{}; ///< 宿主要求的实例扩展, 随 loader 一并借用.
    };

    /// @brief 从宿主提供的全局入口核对 1.3 核心路径. 缺入口, 版本过低或查询出错时返回 Failure.
    /// @note 成功时 surfaceExtensions 为空. 窗口宿主另行提供平台所需的完整实例扩展列表.
    [[nodiscard]] Result<Loader> InspectLoader(PFN_vkGetInstanceProcAddr resolve);

    /// @brief 映射已接入的 RHI 格式. 缺少映射时返回 VK_FORMAT_UNDEFINED, 映射本身不证明支持.
    [[nodiscard]] VkFormat ConvertFormat(Format format) noexcept;

    /// @brief 单个候选对给定 surface 的查询结果. 空句柄表示未查询, 失败时不能消费部分填充的表.
    /// @note surface 由宿主持有. 更换 surface 后须重新查询, 本快照也不跟踪窗口尺寸变化.
    struct SurfaceInfo
    {
        VkSurfaceKHR surface{};
        Issue failure;
        VkSurfaceCapabilitiesKHR capabilities{};
        std::vector<VkSurfaceFormatKHR> formats;
        std::vector<VkPresentModeKHR> modes;
        std::vector<VkBool32> presentation; ///< 与本设备的队列族一一对应.
    };

    /// @brief 呈现 fence 和未用图像归还共用一条扩展路径.
    /// @note 在 Adapter 中表示匹配的扩展族, 在请求中表示本次选用的路径. None 仍允许只核对基础窗口.
    enum class SwapchainMaintenance : std::uint8_t { None, KHR, EXT };

    /// @brief 同一实例内一台物理设备的查询快照. 查询得到的功能只表示物理支持.
    /// @note 设备事实只读, 窗口表可由 RefreshSurface 整体替换. 查询链已断开, 分发入口和句柄借用自原生环境.
    /// 所有接收 Adapter 的操作都依赖同一份有效快照, 不可拼接不同设备的属性或入口.
    struct Adapter
    {
        VkPhysicalDevice physical{};
        VkPhysicalDeviceProperties properties{};
        VkPhysicalDeviceIDProperties identity{};
        VkPhysicalDeviceDriverProperties driver{};
        VkPhysicalDeviceFeatures features{};
        VkPhysicalDeviceVulkan12Features features12{};
        VkPhysicalDeviceVulkan13Features features13{};
        VkPhysicalDeviceMemoryProperties memory{};
        VkDeviceSize maxAllocationSize{}; ///< 单份分配的字节上限, 不表示当前堆空闲量.
        std::uint64_t maxTimelineDifference{}; ///< 单次信号与当前计数器允许的最大差值.
        VkDeviceSize maxBufferSize{}; ///< 包含版本和填充的 VkBuffer 上限.
        std::vector<VkExtensionProperties> extensions;
        std::vector<VkQueueFamilyProperties> families;
        SurfaceInfo window;
        SwapchainMaintenance maintenance{}; ///< 已启用实例依赖与设备扩展的交集, 优先 KHR.
        bool swapchainMaintenance1{}; ///< maintenance 非 None 时才是实际查询结果, 仍需在设备创建时启用.
        PFN_vkGetPhysicalDeviceFormatProperties2 formatProperties{};
        PFN_vkGetPhysicalDeviceImageFormatProperties2 imageProperties{};
        PFN_vkCreateDevice createDevice{};
        PFN_vkDestroyDevice destroyDevice{};
        PFN_vkGetDeviceProcAddr getDeviceProcAddr{};
    };

    /// @brief 读取一台设备. 实例或设备查询失败返回 Failure, 仅窗口查询失败时保留设备侧快照.
    /// @pre 使用通过 InspectLoader 的入口和创建 instance 时的真实参数. physical 和非空 surface 均来自该实例.
    /// @note creation 及其指向的数据只在调用期间读取. 需要窗口时另查 window.failure 和呈现条件.
    /// @param observed 可选的基本属性副本, 供版本拒绝时标识候选. 未读到属性时清零, 不代表通过准入.
    [[nodiscard]] Result<Adapter> InspectAdapter(const Loader &loader, VkInstance instance,
        const VkInstanceCreateInfo &creation, VkPhysicalDevice physical, VkSurfaceKHR surface = nullptr,
        VkPhysicalDeviceProperties *observed = nullptr);

    /// @brief 核对窗口快照, 交换链扩展, 色彩组合, 用途和呈现模式列表. 未查询与原生失败分别返回.
    /// @note 同族呈现由 PlanDevice 检查. 宿主另对照 surface 范围选择尺寸, 用 InspectImage 核对图像及混合.
    [[nodiscard]] Issue CheckWindow(const Adapter &adapter);

    /// @brief 同一实例与 surface 重建前替换窗口事实, 不改变设备选择. 查询失败使旧表失效.
    /// @pre adapter 来自同一 loader 和 instance, 且此前成功检查过该窗口.
    /// @post 旧列表的引用失效. 使用新表前检查 CheckWindow 和原设备所选族的呈现支持.
    void RefreshSurface(Adapter &adapter, const Loader &loader, VkInstance instance);

    /// @brief 从当前消费者提取的附加条件. 计划和创建时传入同一组需求.
    /// 默认 RasterState 关闭深度裁剪, 使用该状态的宿主须提前请求 depthClamp.
    /// 物理设备支持某项可选功能并不会自动启用它.
    struct Requirements
    {
        bool window = false; ///< 要求核对当前 surface, 选择可呈现的族并请求交换链扩展.
        bool extendedStorageFormats = false; ///< 由待用 Shader 的 StorageImageExtendedFormats 能力决定.
        SwapchainMaintenance maintenance{}; ///< 实际管理呈现退休时显式指定, 只适用于窗口请求.
        bool depthClamp = false; ///< 使用关闭深度裁剪的光栅状态时显式申请.
    };

    /// @brief 保存候选身份和拟启用项. 不借用创建结构或查询链, 也不接管 physical 和 surface.
    struct DeviceRequest
    {
        VkPhysicalDevice physical{};
        VkSurfaceKHR surface{}; ///< 空句柄表示仅请求设备侧能力.
        std::uint32_t family{}; ///< 队列族索引, 族内固定只请求下标 0.
        bool timelineSemaphore{};
        bool dynamicRendering{};
        bool synchronization2{};
        bool multiDrawIndirect{};
        bool drawIndirectFirstInstance{};
        bool independentBlend{}; ///< 透明合成时 HDR 颜色混合, TAA 整数标记单独写入.
        bool extendedStorageFormats{};
        SwapchainMaintenance maintenance{}; ///< 非 None 时同时要求配套的扩展名, 特性位和图像释放入口.
        bool depthClamp{}; ///< 实际启用后才允许将深度限制到视口范围.
        bool operator==(const DeviceRequest &) const = default;
    };

    /// @brief 检查功能和同族队列, 选择首个满足需求的族. 缺项时只返回拒因, 不创建原生对象.
    /// @note 设备侧请求可忽略窗口失败. 计划成功仍需按实际用途另查图像, 布局和绘制规模.
    [[nodiscard]] Result<DeviceRequest> PlanDevice(const Adapter &adapter, Requirements needs);

    /// @brief 成功创建后将一个逻辑设备交给宿主. enabled 只描述该次请求, queue 由设备持有.
    /// @note 这是原生句柄和入口的值记录. 复制不增加所有权, 析构也不销毁设备.
    /// 宿主须先收拢在途工作并释放子对象, 在实例仍有效时调用一次 destroyDevice(device, nullptr).
    struct CreatedDevice
    {
        DeviceRequest enabled;
        VkDevice device{};
        VkQueue queue{};
        PFN_vkDestroyDevice destroyDevice{};
        PFN_vkQueueSubmit submit{};
        PFN_vkWaitSemaphores wait{};
        PFN_vkGetSemaphoreCounterValue counter{};
        PFN_vkCreateSemaphore createSemaphore{};
        PFN_vkDestroySemaphore destroySemaphore{};
        PFN_vkCmdBeginRendering beginRendering{};
        PFN_vkCmdEndRendering endRendering{};
        PFN_vkCmdPipelineBarrier2 barrier{};
        PFN_vkCmdDrawIndexedIndirect drawIndexedIndirect{};
        // 以下窗口入口仅在 enabled.surface 非空时解析. 交换链及其图像的使用由宿主跟踪.
        PFN_vkCreateSwapchainKHR createSwapchain{};
        PFN_vkDestroySwapchainKHR destroySwapchain{};
        PFN_vkGetSwapchainImagesKHR swapchainImages{};
        PFN_vkAcquireNextImageKHR acquire{};
        PFN_vkQueuePresentKHR present{};
        PFN_vkReleaseSwapchainImagesKHR releaseImages{}; ///< 仅在启用对应 KHR 或 EXT 路径后有效.

        /// @brief 对照创建成功时留存的三项值, 识别替换过的设备, 队列或请求.
        /// @note 只比较记录. 句柄是否仍然存活和分发入口的来源由持有原生环境的宿主保证.
        [[nodiscard]] bool MatchesCreation() const noexcept
        {
            return device && device == m_Device && queue && queue == m_Queue && enabled == m_Enabled;
        }

    private:
        friend Result<CreatedDevice> CreateProfileDevice(const Adapter &, Requirements, const DeviceRequest &);
        VkDevice m_Device{};
        VkQueue m_Queue{};
        DeviceRequest m_Enabled{};
    };

    /// @brief 复核请求后创建单队列设备. 只有设备入口齐全且取得队列才交付 CreatedDevice.
    /// @pre request 来自本次候选的计划. 借用的实例及所选 surface 在创建期间保持有效.
    /// @return 请求不匹配或原生操作失败时返回首因. 已成功创建的设备在后续检查失败时由本函数销毁.
    [[nodiscard]] Result<CreatedDevice> CreateProfileDevice(const Adapter &adapter, Requirements needs,
                                                           const DeviceRequest &request);

    /// @brief 借用同一次创建的环境并解析资源入口. 返回公共 Device 或带操作名的首错.
    /// @pre 同一逻辑设备由宿主串行装配一个资源设备. 原生环境及不抛异常, 不重入的回调覆盖所有子对象.
    /// @return 成功后可用 Validation 包装此设备. 失败时宿主保留原生对象及清理责任.
    /// @note 创建, 取视图和映射由调用方串行化. 原生对象与视图均按所属资源的寿命借用.
    /// 宿主在装配线程串行录制, 提交和推进回收, 并持有设备直至最后批次收拢.
    /// RHI 返回值只标识本设备队列接受的批次. 采纳前检查同步诊断和持久 Fatal, 完成由时间线另证.
    /// 队列与窗口呈现共用原生句柄, 两者的完成值不能相互代用.
    /// 停止访问后可在其它线程释放资源引用. 宿主须等所有子对象与包装释放后再销毁原生设备.
    [[nodiscard]] Result<DeviceHandle> CreateResourceDevice(const Adapter &adapter, const CreatedDevice &created,
                                                            MessageCallback *messages);

    /// @brief 一张图像的完整创建用途. 固定最优平铺, width 和 height 是基础级像素数.
    /// @note 数组按实际层数填写, 单 cube 为六面. 多样本只查询资源条件, 须指定对应的 MS 维度.
    struct ImageUse
    {
        Format format;
        VkImageUsageFlags usage;
        std::uint32_t width;
        std::uint32_t height;
        TextureDimension dimension = TextureDimension::Texture2D;
        std::uint32_t layers = 1;
        std::uint32_t mips = 1; ///< 包含基础级的级数.
        std::uint32_t samples = 1; ///< 一个样本数, 不接受多个样本位的并集.
        bool blend = false; ///< 颜色附件需要混合.
        bool linear = false; ///< 单样本 Shader 读取需要线性过滤, 只按 texel 读取时不要求.
        bool filteredBlit = false; ///< 同格式单样本颜色图像做线性 blit, 需要传输源和目的两种用途.
        bool atomic = false; ///< 存储图像另需格式的原子操作位.
        bool mutableFormat = false; ///< 查询与创建同时启用可变格式, 各视图用途另行检查.
    };

    /// @brief 核对描述, 格式特性和组合创建上限. 任一步失败只返回对应原因.
    /// @return 成功值为驱动对该组合报告的原始上限. 样本掩码还须受具体用途约束, 每种请求分别检查.
    /// @note 不分配图像, 也不查询 surface 或承诺 Shader 已启用所需功能.
    [[nodiscard]] Result<VkImageFormatProperties> InspectImage(const Adapter &adapter, const ImageUse &use);

    /// @brief 检查同一管线的普通集合位置, 各阶段可见量及全布局合计.
    /// @param layouts 顺序布局按下标落位, 显式布局可保留集合空洞. 按集合可见性统计全部描述符.
    /// @param colorAttachments 同时使用的颜色附件数, 另计入片元资源. 计算管线传 0.
    /// @note 单项检查不能证明整条管线兼容. 管线规划还要按活动 IR 核对存储资源与片元输出的合计限制.
    [[nodiscard]] Issue CheckLayout(const VkPhysicalDeviceLimits &limits, std::span<const BindingLayoutDesc> layouts,
                                    std::uint32_t colorAttachments);

    /// @brief 按常量或结构化缓冲的类别检查容量, 偏移对齐和一次绑定的最大范围. 单位均为字节.
    /// volatile 常量的 capacity 为单版逻辑大小, 只能整版绑定.
    /// @pre range 是已解析的实际绑定区间. 结构化元素的步长约束由持有资源描述的调用方核对.
    [[nodiscard]] Issue CheckBuffer(const VkPhysicalDeviceLimits &limits, ResourceType type,
                                    std::uint64_t capacity, BufferRange range);

    /// @brief 检查顶点与实例流的格式和输入限额. 每项描述对应一个属性位置.
    /// @param indirectCount 一次间接调用中的命令条数, 与单条命令的实例数分开计量.
    /// @note 这里只检查设备上限. 间接绘制功能由 PlanDevice 核对, 具体索引和缓冲范围由绘制方核对.
    [[nodiscard]] Issue CheckDraw(const Adapter &adapter, std::span<const VertexAttributeDesc> attributes,
                                  std::uint32_t indirectCount);

    /// @brief 按编译期 local size 和实际组数检查三个轴及每组调用总量. 本路径要求各轴非零.
    /// 该检查没有模块信息. 每组共享存储的字节限制由计算管线工厂结合反射结果另行核对.
    [[nodiscard]] Issue CheckDispatch(const VkPhysicalDeviceLimits &limits,
                                      std::array<std::uint32_t, 3> local, std::array<std::uint32_t, 3> groups);
}
