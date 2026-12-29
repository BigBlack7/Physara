#pragma once

/// @file
/// @brief 工作区诊断面板的展示缓存和过滤状态. 各 owner 发布的原始值只在 Draw 内借用.

#include <array>
#include <cstddef>
#include <cstdint>
#include <chrono>
#include <string>
#include <memory>
#include <optional>

#include <vector>

#include "Session/FrameStatistics.hpp"

namespace Physara::Editor::Detail
{
    class ObjectFields;

    struct WorkspaceFrame;
    struct WorkspaceState;

    /// @brief 工作区分派的四个诊断窗口. Log 使用记录索引, 其余窗口各有独立的文本刷新时限.
    enum class DiagnosticPanel : std::size_t { Statistics, Log, Graph, Resources };

    /// @brief 随工作区保存筛选条件和最近一次格式化结果. 场景切换不转移资源所有权.
    /// 日志行号只在该次读取中有效. 固定阅读会单独持有图明细或复制历史环, 不延长帧槽寿命.
    class DiagnosticsPanels final
    {
    public:
        /// @brief 下次目标正文可见时回到开头. 标记保持到手动换页, 便于识别已经更换的回执.
        /// @param page 对应 Resources 的上传, Shader 或呈现页. record 为零时没有指定历史记录.
        void Locate(int page, std::uint64_t record) noexcept
        {
            m_Page[std::size_t(DiagnosticPanel::Resources)] = page;
            m_Locate = record;
            m_Reveal = true;
        }

        /// @brief 在已展开的可见窗口内构建内容, 交回本轮真正需要的诊断刷新.
        /// @pre 绘制 Graph 时同时传入对象页状态和本轮视口请求的地址. 请求值可为空, 地址只借用到返回.
        void Draw(DiagnosticPanel panel, const WorkspaceState &state, WorkspaceFrame &frame,
                  const ObjectFields *fields = nullptr,
                  const std::optional<Renderer::ViewportRequest> *request = nullptr);

    private:
        /// @brief 刷新失败时保留上批完整行. 隐藏和重开同一窗口沿用原先的最早刷新时间.
        struct TextCache
        {
            std::chrono::steady_clock::time_point next{};
            std::vector<std::string> lines;
        };

        /// @brief 提交过滤控件和日志内容. 等待提示, 摘要或列表任一可见时返回 true, 请求日志快照.
        [[nodiscard]] bool DrawLog(const WorkspaceState &state);

        /// @brief 画已选的运行期摘要或可交互明细. 返回 false 时继续绘制原始分项表.
        bool DrawPage(DiagnosticPanel panel, const WorkspaceState &state, WorkspaceFrame &frame,
                      const ObjectFields *fields, const std::optional<Renderer::ViewportRequest> *request);
        /// @brief 曲线按接受顺序读取, 暂停只冻结展示副本. 选点按票据定位.
        void DrawHistory(const DiagnosticHistory &history, WorkspaceFrame &frame);
        /// @brief 显示同一图中的 Pass 或资源页. 跳转保留采样, 由下一次布局定位另一页.
        void DrawGraph(const FrameStatistics &stats, WorkspaceFrame &frame, bool resources);
        /// @brief 对照定位号与对应类别的留存记录, 已替换时先提示原记录失效.
        void DrawIssues(const WorkspaceState &state, int page);

        std::array<int, 4> m_Page{};
        std::shared_ptr<const GraphDetails> m_Held;
        bool m_SceneSample{}, m_Follow{};
        /// 两页行号和待跳转位置只在同一固定批次内有效. 零表示没有可用样本.
        std::uint64_t m_SelectionGraph{};
        std::size_t m_Pass{}, m_Resource{};
        std::optional<DiagnosticHistory> m_Paused;
        std::uint64_t m_Point{};
        std::array<TextCache, 3> m_Text;
        std::array<char, 128> m_Filter{};
        std::array<std::size_t, 256> m_LogRows{};
        std::size_t m_LogSize{};
        int m_Severity = int(Core::Severity::Warning);
        bool m_GroupNormal = true;
        std::array<std::size_t, 3> m_GroupCounts{};
        std::uint64_t m_Locate{}, m_Copied{};
        bool m_Reveal{};
        const char *m_CopyResult{};
        std::uint64_t m_LastLogRead{};
        bool m_LogFilterDirty{};
    };
}
