#pragma once

/// @file
/// @brief 资产工作区从只读会话快照收集选择、刷新及确认动作.

#include <array>

namespace Physara::Editor::Detail
{
    struct WorkspaceState;
    struct WorkspaceFrame;

    /// @brief 仅拥有过滤控件状态. 目录, 选择和载荷由领域会话及资产服务持有.
    class AssetPanel
    {
    public:
        /// @brief 消费本帧快照并追加可见预览需求. 实际领域变更在 UI 封存后执行.
        void Draw(const WorkspaceState &state, WorkspaceFrame &frame);
        void ClearFilter() noexcept { m_Filter = {}; m_Kind = 0; }

    private:
        std::array<char, 256> m_Filter{};
        int m_Kind{};
    };
}
