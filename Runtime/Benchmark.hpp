#pragma once

/// @file
/// @brief 正式 Runtime 的一次固定输入采样. 各帧 owner 提供已接受事实, 本对象负责筛选和配对.
/// CPU 轮次, 原生提交和计时结算分别记录. 统计保留至宿主关闭后写报告.

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <Core/ContentHash.hpp>
#include <DeviceHost.hpp>
#include <Renderer/Prepare/ViewPreparation.hpp>
#include <Session/SceneDocumentTypes.hpp>
#include <Session/FrameStatistics.hpp>

namespace Physara::Runtime
{
    struct ResourceLocations;
    class FrameStatistics;
    enum class FrameStatus;

    inline constexpr std::uint32_t MaxBenchmarkFrames = 10'000;

    /// @brief 完整的命令行选项组. scene 已验证语法, requestedScene 拥有原参数的 UTF-8 拼写.
    struct BenchmarkOptions
    {
        Editor::SceneDocumentPath scene;
        std::string requestedScene;
        std::uint32_t warmup{}, samples{};
        bool vsync{};
        std::optional<std::string> requestedProject; ///< 命令行原文, 在宿主创建失败时也可检查.
    };

    /// @brief 固定采样核对的窗口条件. 最小化时保留最后可绘制的观测, 恢复后重新比对.
    /// GL 按实际区间确认, Vulkan 按已建链的 FIFO 模式确认. 等待重建时撤销本轮观测, 保留冻结条件.
    struct BenchmarkWindow
    {
        Platform::WindowExtent logical, pixels;
        Platform::ContentScale scale;
        std::optional<int> swapInterval;
        bool fifo{}; ///< 仅由实际 Vulkan 交换链确认.
        bool operator==(const BenchmarkWindow &) const = default;
    };

    /// @brief 分箱准备和受光消费分开记录. 仅透明受光时可以有 CPU 网格而没有不透明网格读者.
    /// cells 和 overflowCells 按格计, indices 按索引条目计. 这些量均不表示实际着色像素数.
    struct BenchmarkFroxels
    {
        Renderer::FroxelStatus preparation;
        bool used;
        std::uint32_t indexBudget{}, cells{}, overflowCells{}, indices{};
        std::optional<std::size_t> fullTableLocalLights; ///< 一次退路查询的局部灯行数. 已知零行仍有值.
        bool operator==(const BenchmarkFroxels &) const = default;
    };

    /// @brief 用于跨帧比较的已接受画质. 不含相位, 前驱票据及每帧阴影复用计数.
    struct BenchmarkQuality
    {
        Renderer::OpaquePath path;
        Renderer::DisplaySettings display;
        bool taaResolved;
        std::optional<Renderer::AmbientOcclusionSettings> ao;
        Renderer::AmbientOcclusionReason aoReason;
        Renderer::ViewExtent aoPixels;
        std::optional<Renderer::ContactShadowSelection> contact;
        Renderer::ContactShadowReason contactReason;
        Renderer::ReflectionState reflections;
        Renderer::ReflectionQuality reflectionQuality;
        Renderer::AmbientOcclusionReason reflectionCapacity;
        Renderer::HeightFogState fog;
        Renderer::DepthOfFieldState depthOfField;
        Renderer::BloomState bloom;
        Renderer::BloomQuality bloomQuality;
        std::uint8_t bloomLevels;
        std::optional<Renderer::DispersionQuality> dispersion;
        std::optional<Renderer::RenderedEnvironment> environment;
        bool operator==(const BenchmarkQuality &) const = default;
    };

    /// @brief 一次合格交换的正常场景统计, 外加同轮快照和原图 GPU 结算状态.
    /// round 标记宿主轮次. frame 按值保留该次提交和交换的主机耗时, 迟到的 GPU 回执只更新原票据的计时.
    struct BenchmarkSample
    {
        std::uint64_t round;
        Editor::SceneFrameStatistics frame;
        Renderer::GraphPoolStatistics graphPool;
        double diagnosticsSeconds;
        std::optional<Renderer::RenderedShadows> shadows;
        std::optional<std::uint8_t> taaSample;
        std::optional<double> gpuSeconds;
        bool gpuDeadline{}; ///< 正常结算结束仍在等待. 提前关闭留下的 Pending 不设此标记.
    };

    /// @brief 按原提交和主路生产配置配对计时. 空时长交付失败终态, 有值的零秒是有效读数.
    /// @pre samples 按唯一提交票据升序. 已结算和未登记的样本保持原样.
    /// @return 仅在匹配的 Pending 样本首次转为终态时返回 true, 调用方据此扣减待结算数.
    [[nodiscard]] bool ApplyBenchmarkGpu(std::span<BenchmarkSample> samples, const Editor::SceneFrameIdentity &source,
                                         std::optional<double> seconds) noexcept;

    /// @brief 宿主线程单次采样的 owner. 持有值和只读 CPU 快照, 不接管计时句柄或 GPU 退休.
    /// 文档发布时固定输入, 首次合格交换时固定实得条件. 预热与测量各按自己的票据计数.
    /// 失败后保留首因和当前阶段, 已登记样本可在宿主退出后写出.
    class Benchmark final
    {
    public:
        explicit Benchmark(BenchmarkOptions options, const Platform::HostDesc &window) noexcept;
        [[nodiscard]] const BenchmarkOptions &Options() const noexcept { return m_Options; }

        /// @brief 复制创建成功的原生宿主信息, 尺寸和交换状态由每轮输入另行确认.
        void IdentifyHost(const Platform::HostInfo &info) noexcept { m_Host = info; }
        /// @brief 记录 drain 尚未收拢而保留宿主的重试轮次.
        void CountShutdownRetry() noexcept { ++m_ShutdownRetries; }
        /// @brief 独立记录宿主最终状态和清理错误. 运行期首因及样本由采样阶段保留.
        void ObserveShutdown(bool stopped, const std::optional<Platform::HostError> &error) noexcept;
        /// @brief 冷启动读取主模块并计算摘要. 无法取得摘要时登记失败, 不进入帧循环.
        void IdentifyBuild(const ResourceLocations &resources);
        /// @brief 在尝试打开场景前记录已知的项目事实, 未完成目录核对时不伪造实际根.
        /// @param project 目录未能确认时为空. 成功时在调用内复制实际路径, 不保留项目服务的借用.
        void IdentifyProject(std::string_view source, const Core::ProjectRoot *project);

        /// @brief Open 仍在推进时保持等待. 结束后固定本次 Scene 和请求, 缺少来源或打开失败时保留首因.
        /// @pre 每轮在文档发布后调用, 直到 HasDocument 或 Failure 成立. uiShader 只在调用内借用.
        void ObserveDocument(const Editor::SceneDocumentStatus &document, const Scene::Scene &scene,
                             const Renderer::View &view, std::string_view uiShader);
        [[nodiscard]] bool HasDocument() const noexcept { return m_Document.has_value(); }

        /// @brief 取得尝试后核对本轮窗口事实, 无进展时限和已冻结输入. 失败时调用方归还已有取得.
        void BeginRound(const Platform::HostFrameInput &input, const Platform::WindowSettings *settings,
                        const Scene::Scene &scene, const Renderer::View &view) noexcept;
        /// @brief 读取本轮主 View 的接受事实与实际合成. prepared, forward 和错误只在调用内借用.
        /// @note 仅匹配本次文档和实际交换的票据更新观察. 等待画质和明确拒绝均保留观察, 不占预热或样本名额.
        void ObserveFrame(const Editor::FrameStatistics &statistics, const Renderer::GraphPoolStatistics &pool,
                          const Renderer::View &view, const Renderer::PreparedView &prepared,
                          const Renderer::ForwardFrame &forward, const Scene::Scene &scene,
                          Platform::WindowExtent targetPixels, std::uint64_t ticket, bool overlayPresented,
                          const std::optional<Renderer::ForwardFailure> &overlayFailure);
        /// @brief 保留没有新正常场景时的实际拒绝或等待, 不使用历史输出续计.
        void ObserveRejection(const Renderer::View &view, const Editor::FrameStatistics &statistics) noexcept;
        /// @brief 按轮次开始时的阶段累计一次结果. 未取得目标时 frame 为空, 未执行事件等待时 waitSeconds 为空.
        /// waitKind 标识宿主等待原因, 不能据此推断呈现调用时长或该轮是否入样.
        void FinishRound(std::optional<FrameStatus> frame, Editor::HostWaitKind waitKind,
                         std::optional<double> waitSeconds) noexcept;

        /// @brief 在每次 Poll 后立即消费就绪和失败两批回执. 未登记的预热和其它帧保持在集合之外.
        void ResolveGpu(const FrameStatistics &statistics) noexcept;
        /// @brief 取得全部 CPU 样本后进入结算. 此后只轮询既有区间, 不再调用 BeginRound.
        [[nodiscard]] bool ReadyToSettle() const noexcept;
        void BeginSettlement() noexcept { m_Phase = Phase::Settling; }
        [[nodiscard]] bool HasPendingGpu() const noexcept { return m_PendingGpu != 0; }
        /// @brief 待结算数归零或结算时限到达时结束计时, 随后观察一次适配器进程记账.
        /// @pre 已收齐非空的合格样本并进入结算, 宿主仍持有本次选定的设备.
        /// @note GPU 缺样和显存缺项分别保留原因. 结算完成后仍需检查宿主关闭结果.
        void CompleteSettlement() noexcept;
        [[nodiscard]] bool Succeeded() const noexcept
        {
            return m_Phase == Phase::Complete && m_HostStopped && !m_Failure;
        }
        void Fail(const Core::BoundedText &reason) noexcept;
        [[nodiscard]] const auto &Failure() const noexcept { return m_Failure; }

        /// @brief 宿主关闭后输出 UTF-8 JSON 单记录. 输出失败返回有界原因, 原失败仍已保留.
        [[nodiscard]] std::optional<Core::BoundedText> WriteReport();

    private:
        using Clock = std::chrono::steady_clock;
        enum class Phase : std::uint8_t { Preparing, Warmup, Sampling, Settling, Complete };
        enum class RoundResult : std::uint8_t
        {
            NoNewScene, SlotBusy, Suspended, SafeUi, Cancelled, UploadPending, NotPresented, PendingQuality,
            RejectedWork, Accepted, Count
        };

        /// @brief 单个录制阶段的宿主累计量. 一轮只有一种结果, 可以没有事件等待.
        struct RoundCounts
        {
            std::array<std::uint64_t, static_cast<std::size_t>(RoundResult::Count)> outcomes{};
            std::array<std::uint64_t, static_cast<std::size_t>(Editor::HostWaitKind::Count)> waits{};
            std::array<double, static_cast<std::size_t>(Editor::HostWaitKind::Count)> seconds{};
        };

        /// @brief 活动文档固定的源身份. 模型还需区分同一个 glTF 内选择的 scene.
        struct SourceAsset
        {
            std::string kind, path;
            Core::Sha256Digest hash;
            std::optional<std::uint32_t> modelScene;
        };

        /// @brief 场景提取的世界灯与文档稳定 ID. inView 记录本次裁剪结果.
        struct InputLight
        {
            std::string id;
            Renderer::LightRecord light;
            bool inView;
        };

        /// @brief 记录实际取得清单的交换票据, 自持灯及程序身份. 空灯表表示已确认场景中没有灯.
        struct WorkInputs
        {
            std::uint64_t ticket;
            std::vector<InputLight> lights;
            std::vector<std::pair<std::string, std::string>> shaders;
        };

        /// @brief 已交换主路的工作快照. m_ObservedWork 先保存本次实得值, m_Work 保留首个合格基准.
        /// 材质计划独立保活, 相机移除本帧投影抖动, 动态成本仍随各自样本记录.
        struct AcceptedWork
        {
            BenchmarkQuality quality;
            Renderer::ViewImageLayout render, display;
            Renderer::CameraSnapshot camera;
            BenchmarkFroxels froxels;
            Renderer::RenderedLayerDraws materials;
            Renderer::OpaqueWorkStatistics opaque;
            std::size_t visiblePrimitives, deliveredLights, visibleLights, draws;
            std::optional<Renderer::RenderedShadows> shadows;
            std::uint64_t shaderGeneration, shaderPreparationRevision;
            std::uint64_t ticket;
            bool overlayPresented;
            bool hasLitDraws{};
        };

        /// @brief 在帧槽复用前复制场景灯表和已装载的程序摘要. ticket 标识本次复制所依据的交换.
        /// @return 自持清单, 宿主停止后仍可输出. 后续交换复用清单时保留其来源票据.
        [[nodiscard]] WorkInputs CaptureInputs(const Renderer::PreparedView &view,
            const Renderer::ForwardFrame &forward, const Scene::Scene &scene, std::uint64_t ticket) const;

        BenchmarkOptions m_Options;
        Platform::WindowExtent m_RequestedLogical;
        bool m_RequestedVisible;
        Clock::time_point m_LastProgress = Clock::now();
        std::optional<Platform::HostInfo> m_Host;
        std::optional<Platform::AdapterMemory> m_AdapterMemory; ///< GPU 有界结算后, 窗口设备释放前的进程记账.
        bool m_HostStopped{};
        std::uint64_t m_ShutdownRetries{};
        std::optional<Core::BoundedText> m_ShutdownError;
        std::optional<Core::Sha256Digest> m_ExecutableHash;
        std::optional<std::string> m_ProjectSource;
        std::optional<std::string> m_ProjectRoot;
        std::optional<Editor::SceneDocumentVersion> m_Document;
        std::optional<Core::Sha256Digest> m_SceneHash;
        std::string m_ScenePath;
        std::vector<SourceAsset> m_Assets;
        Scene::Revisions m_SceneVersions{};
        Renderer::ViewId m_View;
        Renderer::ViewDocumentRequests m_ViewRequests; ///< Open 发布的请求, 含普通阴影. 实际用量见各笔样本.
        std::optional<Scene::SceneEnvironment> m_RequestedEnvironment;
        // 仅切换阴影诊断也能改变着色分支, 文档版本无法替代 m_ShadowRevision.
        std::uint64_t m_CameraRevision{}, m_CutRevision{}, m_ShadowRevision{};
        std::vector<Scene::EntityHandle> m_VisibleLights;
        std::string m_UiShader, m_FixedOverlayShader;
        std::optional<BenchmarkWindow> m_ObservedWindow, m_Window;
        std::optional<AcceptedWork> m_ObservedWork, m_Work;
        // 有观察且独立清单为空时, 该票据已确认可复用冻结清单. 每份清单保留最初取得时的交换票据.
        std::optional<WorkInputs> m_ObservedInputs, m_FrozenInputs;
        std::optional<Core::BoundedText> m_ObservedOverlayFailure;
        std::optional<Core::BoundedText> m_Failure;
        std::optional<Core::BoundedText> m_LastRejection;
        std::array<RoundCounts, 3> m_Rounds{};
        Phase m_Phase = Phase::Preparing, m_RoundPhase = Phase::Preparing;
        RoundResult m_RoundResult = RoundResult::NoNewScene;
        std::uint64_t m_FirstWarmupTicket{}, m_LastWarmupTicket{}, m_Round{};
        std::uint32_t m_WarmupFrames{}, m_PendingGpu{};
        std::vector<BenchmarkSample> m_Samples;
    };
}
