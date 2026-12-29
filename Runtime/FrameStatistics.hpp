#pragma once

/// @file
/// @brief 分别发布当前 View 的阴影和 Froxel 准备结果, 最近编译图, 设备池容量及已接受的场景统计.

#include <array>
#include <memory>
#include <span>

#include <DeviceHost.hpp>
#include <Session/FrameStatistics.hpp>

#include "ScreenTiming.hpp"

namespace Physara::Runtime
{
    /// @brief 在宿主线程保有查询, 必须先于宿主关闭销毁. 正常调度不等待结果.
    class FrameStatistics final
    {
    public:
        /// @brief 创建整图查询池. 提供输出流时同时启用屏幕分项, 调用者须让该流存活至本对象销毁.
        /// 整图最多保有 MaxPresentationSlots 对时间戳, 各池按实际取得的句柄采集.
        explicit FrameStatistics(Platform::DeviceHost &host, std::FILE *screenOutput = nullptr);
        /// @brief 已创建分项采集器时, 在宿主仍可用且无错误时作末次轮询, 并结算该流的剩余记录.
        /// 固定采样由主循环在本对象析构前单独结算. 析构不等待 GPU.
        ~FrameStatistics();
        /// @brief 开启时借出本次录制使用的采集器. FrameStatistics 持有它并在关闭新采集后继续轮询.
        [[nodiscard]] ScreenTiming *ScreenTimers() noexcept { return m_Stats.screenTiming ? m_ScreenTiming.get() : nullptr; }

        /// @brief 宿主消费启停请求. 首次打开才创建查询, 停止后仍回收已发区间.
        void SetScreenTiming(RHI::Device &device, bool enabled);
        /// @brief 单次录制借用的池项. 只有 query 非空时 index 才标识池内句柄.
        struct TimerReservation
        {
            RHI::TimerQuery *query{};
            std::size_t index{};
            Editor::GpuIntervalState state = Editor::GpuIntervalState::Unavailable;
            bool reportWhole{}; ///< 开始录制时该整图是否属于采集会话.
        };

        /// @brief 借用空闲或已读取的查询. 成功录制以 FinishTimer 交回, 起点拒绝后可重置再复用.
        [[nodiscard]] TimerReservation ReserveTimer() const noexcept;
        /// @brief 结束已录制的区间. source 为空时仅回收有效区间, 不发布失败图的数值.
        /// 有句柄时两点已录制并取得可靠票据. 无句柄时仅为获接受的采集帧发布缺样原因.
        void FinishTimer(TimerReservation timer, const Editor::SceneFrameIdentity *source) noexcept;
        /// @brief 无法安全复用时释放池引用. RHI 保留已登记到包中的资源直至退休.
        void FailTimer(TimerReservation timer) noexcept;
        /// @brief 在录制开始前轮询待处理区间, 就绪后读取秒数. 同轮可回收多组查询.
        /// @note resolvedGpu 交付本轮全部有效结果, latestGpu 保留最大票据的单项显示值.
        void Poll(Platform::DeviceHost &host);
        /// @brief 借用最近一次 Poll 结算的失败身份, 与 resolvedGpu 的有效读数分别交付.
        /// @note 仅含已经登记来源的区间. 下次 Poll 重用存储, 调用者须在此前消费两组结果.
        [[nodiscard]] std::span<const Editor::SceneFrameIdentity> FailedGpuIntervals() const noexcept
        {
            return std::span(m_FailedGpu).first(m_FailedGpuCount);
        }

        /// @brief 发布已接受场景的值快照. 之前票据的就绪 GPU 区间沿自己的身份保留.
        void Publish(Editor::SceneFrameStatistics frame) noexcept;
        /// @brief 记录本轮取得状态. 所有帧槽均忙时每轮只计一次, 与逐槽尝试次数无关.
        /// @post 新轮尚未关联 View 或图. 上轮已发布的图仍可供面板和迟到回执读取.
        void BeginIteration(std::uint64_t sequence, Editor::HostWaitKind acquisition) noexcept;
        /// @brief 记录该轮实际完成的事件等待. 已取得槽的轮次也可能因上传暂忙而等待.
        void FinishWait(Editor::HostWaitKind kind, double seconds) noexcept;
        /// @brief 仅交换尝试更新窗口等待. 取得被取消或跳过交换时保留前一次样本.
        void PublishPresent(Platform::PresentationResult result) noexcept;
        /// @brief 消费本轮实际可见需求, 日志和值明细各有自己的最短刷新间隔.
        void UpdateDiagnostics(Editor::DiagnosticsDemand demand, const Core::Diagnostics &log) noexcept;
        /// @brief 仅从本轮选中的已准入计划采样; 调用点在命令列表 Open 之前.
        void CaptureGraphDetails(const Renderer::RenderGraph &graph, const Renderer::CompiledGraphPlan &plan) noexcept;
        /// @brief 为可见行及仍匹配的 Inspector 合并主路准备明细. 接受票据由 AcceptLight 另行确认.
        /// @pre 已用当轮布局更新需求, selected 为读回处理后的选择. 只在调用期间借用主路工作集.
        /// @post 缺少相机或有效需求时清空准备明细, 已接受的受光快照保持原值.
        void PublishLight(const Renderer::PreparedView &view, std::optional<Scene::EntityHandle> selected) noexcept;
        /// @brief 仅从同次主路普通受光和实际采样层更新历史. 不依赖当前明细需求.
        /// @pre 调用方已确认主视口实际采样且主 View 发布了普通受光色. history 来自同槽同次主路.
        /// @post 按值保存来源和查询表. 本次无查询时也替换旧记录, 不保留图资源.
        void AcceptLight(const Editor::SceneFrameIdentity &source,
                         const Renderer::PreparedShadowHistory &history) noexcept;
        /// @brief 在本轮编辑器输入前发布两个读回池的占用, 本轮新增与退休在下一次采样可见.
        void PublishReadbacks(Editor::OperationPoolStatistics picks,
                              Editor::ScreenshotCapacityStatistics screenshots) noexcept
        {
            m_Stats.picks = picks;
            m_Stats.screenshots = screenshots;
        }
        /// @brief 每次窗口取得重新开始准入记录. 最后编译和采样的图各自保留旧代.
        void BeginGraphFrame(Editor::FrameSubject subject = {}) noexcept;
        /// @brief 主图准备可能在首次构图之前就达到上传上限. 保留拒绝当时的身份和可用预算.
        /// @param target 默认是构图前的主场景. 图上传拒绝另传本次编译所得的实际出口.
        void RecordUpload(bool waiting, std::string_view reason,
                          Editor::UploadTarget target = {Editor::FrameImage::Current}) noexcept;
        /// @brief 记录本轮已编译候选的实际生产者. 下次重组从空的 UI 目标重新开始.
        void SetUploadTarget(Editor::UploadTarget target) noexcept { m_UploadTarget = target; }
        /// @brief 仅本轮已提交并确认执行的主路绘制可以为原失败键提供证据.
        /// @pre ticket 属于本轮已交换的主场景. 仅在录制期间观察到匹配键的绑定后调用.
        void RecordShaderUse(std::uint64_t ticket) noexcept { m_ShaderUseTicket = ticket; }
        /// @brief 只给同一次拒绝附上设备上传池快照和列表分块字节数. 未经过设备准入时没有这份读数.
        void CaptureUploadBudget(RHI::GraphicsUploadStorage storage, std::uint64_t chunk) noexcept;
        /// @brief 恢复只在原目标取得所需回执时成立. 无交换, 仅 UI 和离屏更新均不能恢复主图.
        void FinishDiagnostics(Editor::FrameRecovery recovery, const Editor::FrameDisplay &display,
                               const std::optional<Core::BoundedText> &primary,
                               const std::optional<Core::BoundedText> &additional) noexcept;
        /// @brief 同次取得可重建不同候选, 即使在生成图代前失败也有尝试身份.
        void BeginGraphAttempt() noexcept;
        void SetGraphGeneration(std::uint64_t generation) noexcept
        {
            m_GraphAttempt.generation = generation;
            m_Stats.latestAttempt = m_GraphAttempt;
        }
        /// @brief 复制当前候选的阶段和拒因. 后继拒绝可替换此项, 已配对的预览对照持有独立副本.
        void RejectGraph(Editor::GraphAdmissionStage stage, Editor::GraphAdmissionStatus status,
                         std::string_view reason) noexcept;
        /// @brief 借用刚结束候选的拒因. 若本次没有登记拒绝, 旧候选的记录仍仅供诊断展示.
        /// @return 只在当前尝试的记录仍匹配时返回指针. 开始下一次尝试或替换拒绝记录前须复制所需内容.
        [[nodiscard]] const Editor::GraphAdmissionRejection *CurrentGraphRejection() const noexcept;
        /// @brief 只在对照结束后发布配对结果, 比较失败时保留它自己的首因.
        void ComparePreview(const Editor::GraphAdmissionRejection &original,
                            bool admitted, std::uint64_t submission) noexcept;
        /// @brief 编译成功就登记候选. 其后才可为这张图补充原生创建数和宿主回执.
        void PublishGraph(Editor::GraphFrameSummary graph) noexcept
        {
            graph.sequence = m_GraphAttempt.sequence;
            graph.attempt = m_GraphAttempt.attempt;
            m_Stats.latestGraph = graph;
        }
        void PublishPool(Renderer::GraphPoolStatistics pool) noexcept { m_Stats.graphPool = pool; }
        /// @brief 准备结束后即发布驻留账本. 后继安全图不覆盖本轮用量和最近一次驻留拒绝.
        void PublishResidencyBudget(Renderer::ForwardResidencyBudget budget) noexcept
        {
            m_Stats.residencyBudget = budget;
            m_Stats.residencySequence = m_Stats.host.sequence;
        }
        /// @brief 图尝试前替换主路和附加路的规划摘要. offscreen 缺席时清空旧项.
        /// 后续图取消或仅接受安全 UI 时, 仍可在 Snapshot 中按 View 身份读取此次 CPU 结果.
        void PublishShadows(Editor::ViewShadowStatistics main,
                            std::optional<Editor::ViewShadowStatistics> offscreen = std::nullopt) noexcept
        {
            m_Stats.shadows = {main, offscreen};
        }
        /// @brief 发布本轮显式 Froxel 请求的值快照. 缺席时清空该路当前规划, 不改写场景接受记录.
        /// @param index 本帧主路或附加路的槽号. view 仅在调用期间借用.
        /// @param deliveryFailure 此路在 CPU 网格准备之后遇到的交付错误.
        void PublishFroxels(std::size_t index, const Renderer::PreparedView *view,
                           std::optional<Core::BoundedText> deliveryFailure = std::nullopt) noexcept;
        /// @brief 从该 View 复制最近场景色的阴影图工作及同场景最近普通受光颜色的接触工作.
        /// 级联诊断可有自己的阴影图票据, 接触工作沿用普通颜色票据. 附加路准备时也可回读已选 View 的记录.
        void PublishAcceptedShadows(std::size_t index, const Renderer::View &view) noexcept
        {
            const auto &scene = view.LastRenderedScene();
            m_Stats.acceptedShadows[index] = scene ?
                std::optional{Editor::AcceptedViewShadows{view.Id(), scene->scene, scene->submission, scene->shadows}} :
                std::nullopt;
            const auto contact = scene ? view.LastRenderedContactShadows(scene->scene) : std::nullopt;
            m_Stats.acceptedContactShadows[index] = contact ?
                std::optional{Editor::AcceptedViewContactShadows{view.Id(), scene->scene, *contact}} : std::nullopt;
        }
        /// @brief 复制本轮 owner 准备及最近一次 worker 回报. 场景统计另随实际接受的提交发布.
        void PublishShaders(Renderer::ShaderPreparationStatistics native, Shader::ReloadStatistics cpu) noexcept;
        /// @brief 保留本次取得首次上报的压力正文, 避免重建的后继图覆盖原始原因.
        void ReportPoolPressure(const Core::BoundedText &reason) noexcept
        {
            if (!m_Stats.graphPressure)
            {
                m_Stats.graphPressure = reason;
            }
        }
        /// @brief ticket 也可属于失败前缀. accepted 表示本图完整执行且宿主确认了有效颜色.
        /// @pre 当前候选已经 PublishGraph. 此处只更新提交结果, 各路实际发布及交换在后续分别补齐.
        void GraphReceipt(std::uint64_t ticket, bool accepted) noexcept
        {
            m_Stats.latestGraph->submission = ticket;
            m_Stats.latestGraph->accepted = accepted;
            if (auto &details = m_Capture; details && details->generation == m_Stats.latestGraph->generation)
            {
                details->ticket = ticket;
                details->accepted = accepted;
            }
        }
        /// @brief 为当前编译摘要补记图执行区间内实际新建的纹理和缓冲存储.
        void GraphStorageCreated(RHI::GraphicsOperationCounts native) noexcept
        {
            m_Stats.latestGraph->nativeTextures = native.textureStorages;
            m_Stats.latestGraph->nativeBuffers = native.bufferStorages;
        }
        /// @brief 借出宿主线程正在维护的值. 更新前结束本次读取, 跨轮展示须另存快照或持有自持明细.
        [[nodiscard]] const Editor::FrameStatistics &Snapshot() const noexcept { return m_Stats; }

    private:
        /// @brief awaiting 跨帧保留一次待解析的区间. 只有产生正常场景输出的区间才附带 source.
        struct Interval
        {
            RHI::TimerQueryHandle query;
            bool awaiting{}, reportWhole{};
            std::optional<Editor::SceneFrameIdentity> source;
        };

        std::array<Interval, Platform::MaxPresentationSlots> m_Intervals;
        std::array<Editor::SceneFrameIdentity, Platform::MaxPresentationSlots> m_FailedGpu{};
        std::size_t m_FailedGpuCount{};
        Platform::DeviceHost &m_Host;
        std::unique_ptr<ScreenTiming> m_ScreenTiming;
        std::chrono::steady_clock::time_point m_NextLog{}, m_NextGraph{};
        bool m_HistoryPaused = true;
        bool m_QueryFailed{};
        Editor::FrameSubject m_Subject;
        std::uint64_t m_LastIssue{};
        bool m_UploadRejected{}, m_PreviousUploadRejected{};
        Editor::UploadTarget m_UploadTarget;
        std::uint64_t m_ShaderUseTicket{};
        Editor::GraphAttemptIdentity m_GraphAttempt;
        std::shared_ptr<Editor::GraphDetails> m_Capture; ///< 当前尝试补写回执, 下次尝试前结束写权限.
        Editor::FrameStatistics m_Stats;
    };
}
