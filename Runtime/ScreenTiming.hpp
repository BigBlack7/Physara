#pragma once

/// @file
/// @brief 在宿主线程采集普通 View 的屏幕效果与后处理时间戳. 录制所得查询随实际提交非阻塞结算.

#include <array>
#include <cstdio>

#include <DeviceHost.hpp>
#include <Renderer/Paths/Forward.hpp>
#include <Session/FrameStatistics.hpp>

namespace Physara::Runtime
{
    /// @brief 仅在请求分项采集时构造. 输出借用至销毁, 每个就绪结果仍带原 View 和提交身份.
    class ScreenTiming final
    {
    public:
        /// @brief 从设备取得有界的时间戳对. 首次创建失败即停止扩池, 已取得的查询仍可用于采样.
        ScreenTiming(RHI::Device &device, std::FILE &output);

        /// @brief 将最后一轮轮询仍未就绪的已接受 Pass 记作关闭缺样.
        ~ScreenTiming();
        /// @brief 借用本图的声明范围至 Finish. plan 来自同一次构图, 其首用位置决定逻辑字节的归属.
        void Prepare(const Renderer::ForwardGraph &scene, const Renderer::CompiledGraphPlan &plan) noexcept;
        /// @brief 执行器进入存活 Pass 时调用一次. 属于已声明分项即登记工作量, 成功发出起点才借出查询.
        [[nodiscard]] RHI::TimerQuery *Begin(Renderer::PassId pass, RHI::GraphRecording &recording);
        /// @brief 按非零提交票据结算. accepted 与 Prepare 的 View 槽位一一对应, 空指针表示该路未发布颜色.
        /// 本次借出的查询都进入待回收集合. 只有接受的 View 会输出带原身份的区间终态.
        void Finish(std::uint64_t ticket, const std::array<const Renderer::RenderedScene *,
                    Renderer::ForwardViewCount> &accepted);
        /// @brief 在宿主持有 context 时回收已有票据的区间. 仅为已发布颜色写结果, 失败的查询退出池.
        void Poll(Platform::DeviceHost &host);
        /// @brief 输出一笔整图终态, 供消费者按原票据关联各分项. 只有 ready 携带秒数, 零秒也是有效读数.
        void Whole(std::uint64_t ticket, const char *state, std::optional<double> seconds = {});
        /// @brief 按宿主轮次单独输出实际等待. 槽忙或暂停时可以没有对应的正常提交.
        void HostWait(std::uint64_t sequence, Editor::HostWaitKind kind, double seconds) noexcept;
        /// @brief 按正常场景票据输出 CPU 秒数, 原生操作计数和本轮展示工作. uiAdvance 是 ui 的子区间.
        void SceneFrame(const Editor::SceneFrameStatistics &frame, std::uint64_t sequence,
                        const Editor::DiagnosticsPresentationStatistics &diagnostics) noexcept;
        /// @brief 当前可用查询总数及待轮询数, 另附累计的满池跳采和失败次数.
        [[nodiscard]] Editor::OperationPoolStatistics Statistics() const noexcept
        {
            return {m_Usable, m_Pending, m_Skipped, m_Failed};
        }

    private:
        using Output = Renderer::ForwardOutput;
        /// @brief 一个 View 的单项工作. passes 在访问执行计划时计数, queries 只计已借出的查询.
        struct Work
        {
            unsigned passes{}, queries{};
            std::uint64_t textureBytes{}, bufferBytes{}; ///< 本组首次使用的逻辑瞬态对象, 不含池的原生开销.
        };
        /// @brief 只在本次图执行期间借用 Forward 的声明, Finish 后异步回读依靠 Interval 中的值.
        struct ViewWork
        {
            const Output *source{};
            std::array<Work, Output::TimingGroupCount> groups{};
        };
        /// @brief pass 有效表示槽已借出. Finish 写入提交票据后才可轮询, accepted 决定是否发布结果.
        struct Interval
        {
            RHI::TimerQueryHandle query;
            Renderer::ViewId view;
            std::uint64_t ticket{};
            std::size_t owner{}, group{};
            Renderer::PassId pass;
            bool accepted{};
        };

        /// @brief 当前候选中的 View 数组下标和分项下标. 跨帧报告另存带代号的 ViewId.
        struct Owner
        {
            std::size_t view, group;
        };

        /// @brief 用 Renderer 声明的区间对照已编译 Pass. 其它场景工作和 UI 没有归属.
        [[nodiscard]] std::optional<Owner> FindOwner(Renderer::PassId pass) const noexcept;
        /// @brief 按原票据和 Pass 写入区间终态. 只有就绪区间带有效秒数.
        void WriteInterval(const Interval &interval, const char *state, std::optional<double> seconds = {});

        // 单列表内每个区间独占一个查询. 池满只跳过观测, 不等待当前或在途图.
        static constexpr std::size_t Capacity = 64 * Platform::MaxPresentationSlots;
        std::array<Interval, Capacity> m_Intervals{};
        std::array<ViewWork, Renderer::ForwardViewCount> m_Views{};
        std::size_t m_Cursor{}, m_Pending{}, m_Usable{};
        std::uint64_t m_Skipped{}, m_Failed{};
        bool m_QueryFailed{};
        std::FILE &m_Output;
    };
}
