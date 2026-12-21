#pragma once

/// @file
/// @brief 工作区诊断面板的展示缓存和过滤状态. 各 owner 发布的原始值只在 Draw 内借用.

#include <array>
#include <cstddef>
#include <cstdint>
#include <chrono>
#include <string>
#include <vector>

namespace Physara::Editor::Detail
{
    struct WorkspaceFrame;
    struct WorkspaceState;

    /// @brief 工作区分派的四个诊断窗口. Log 使用记录索引, 其余窗口各有独立的文本刷新时限.
    enum class DiagnosticPanel : std::size_t { Statistics, Log, Graph, Resources };

    /// @brief 随工作区保存筛选条件和最近一次格式化结果. 场景切换不转移资源所有权.
    /// 快照在下一次布局前可被替换, 缓存只持有自有字符串或对应日志批次内的行号.
    class DiagnosticsPanels final
    {
    public:
        /// @brief 在已展开的可见窗口内构建内容, 交回本轮真正需要的诊断刷新.
        void Draw(DiagnosticPanel panel, const WorkspaceState &state, WorkspaceFrame &frame);

    private:
        /// @brief 刷新失败时保留上批完整行. 隐藏和重开同一窗口沿用原先的最早刷新时间.
        struct TextCache
        {
            std::chrono::steady_clock::time_point next{};
            std::vector<std::string> lines;
        };

        /// @brief 提交过滤控件和日志内容. 等待提示, 摘要或列表任一可见时返回 true, 请求日志快照.
        [[nodiscard]] bool DrawLog(const WorkspaceState &state);

        std::array<TextCache, 3> m_Text;
        std::array<char, 128> m_Filter{};
        std::array<std::size_t, 256> m_LogRows{};
        std::size_t m_LogSize{};
        int m_Severity{};
        std::uint64_t m_LastLogRead{};
        bool m_LogFilterDirty{};
    };
}
