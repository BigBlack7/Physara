#pragma once

/// @file
/// @brief 分别发布当前 View 的阴影和 Froxel 准备结果, 最近编译图, 设备池容量及已接受的场景统计.

#include <array>
#include <memory>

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
        /// @brief 在宿主销毁前最后轮询一次并结算尚未就绪的采集记录. 不等待 GPU.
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
        /// @note latestGpu 只保留有效结果中提交票据最大的一组. 逐轮读取快照可能跳过已经就绪的较早区间.
        void Poll(Platform::DeviceHost &host);

        /// @brief 发布已接受场景的值快照. 之前票据的就绪 GPU 区间沿自己的身份保留.
        void Publish(Editor::SceneFrameStatistics frame) noexcept { m_Stats.latestScene = frame; }
        /// @brief 每次窗口取得重新记录首个容量原因. 同一次取得内重建安全图时保留主候选原因.
        void BeginGraphFrame() noexcept { m_Stats.graphPressure.reset(); }
        /// @brief 编译成功就登记候选. 其后才可为这张图补充原生创建数和宿主回执.
        void PublishGraph(Editor::GraphFrameSummary graph) noexcept { m_Stats.latestGraph = graph; }
        void PublishPool(Renderer::GraphPoolStatistics pool) noexcept { m_Stats.graphPool = pool; }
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
        void PublishShaders(Renderer::ShaderPreparationStatistics native, Shader::ReloadStatistics cpu) noexcept
        {
            m_Stats.shader = native;
            m_Stats.shaderCpu = cpu;
        }
        void ReportPoolPressure(const Core::BoundedText &reason) noexcept
        {
            if (!m_Stats.graphPressure)
            {
                m_Stats.graphPressure = reason;
            }
        }
        /// @brief ticket 也可属于失败前缀. accepted 表示本图完整执行且宿主确认了有效颜色.
        void GraphReceipt(std::uint64_t ticket, bool accepted) noexcept
        {
            m_Stats.latestGraph->submission = ticket;
            m_Stats.latestGraph->accepted = accepted;
        }
        void GraphStorageCreated(RHI::GraphicsOperationCounts native) noexcept
        {
            m_Stats.latestGraph->nativeTextures = native.textureStorages;
            m_Stats.latestGraph->nativeBuffers = native.bufferStorages;
        }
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
        Platform::DeviceHost &m_Host;
        std::unique_ptr<ScreenTiming> m_ScreenTiming;
        bool m_QueryFailed{};
        Editor::FrameStatistics m_Stats;
    };
}
