#pragma once

/// @file
/// @brief 资产浏览和详情共享同一轮检索结果. 所有文件和加载动作在会话边界再次核对.

#include <optional>

#include "DirectoryView.hpp"
#include "PanelUi.hpp"

namespace Physara::Editor::Detail
{
    /// @brief 持有 Assets 的导航状态. 会话保留可加载资产的选择和采用计划.
    class AssetPanel
    {
    public:
        /// @brief 返回待打开的场景相对路径. 其他资产意图和预览需求由 frame 带出.
        /// @param openReason 非空时说明本轮禁止打开的原因, 文件仍可浏览. 字符串仅在绘制期间借用.
        [[nodiscard]] std::optional<std::string> Draw(const WorkspaceState &state, WorkspaceFrame &frame,
                                                      const char *openReason);
        DirectoryView &View() noexcept { return m_View; }
        const DirectoryView &View() const noexcept { return m_View; }

    private:
        /// @brief 按本轮检索结果绘制资产操作, 另列活动场景的固定来源和独立的刷新候选.
        void Details(const WorkspaceState &state, WorkspaceFrame &frame);
        /// @brief 在详情子窗口外打开固定弹层. 目标须仍在当前检索结果中, 用途与曝光仅属本次查看.
        void DrawPreview(const WorkspaceState &state, WorkspaceFrame &frame);
        /// @brief 分别查看旧成员和候选独有节点. 切换列表会重选行和槽页, 不改变场景中的实体选择.
        /// @pre review 来自本轮活动 Scene 的 Review. replacing 表示已取得重建计划, 尚未提交.
        void DrawImpact(const WorkspaceState &state, const ModelReview &review, bool replacing);
        /// @brief 准备与确认共用位置, 按连续显示的目标核对排队和迟到的原生按下.
        /// @param ready 当前阶段允许发起动作. 按钮还须通过可见性和输入时序检查.
        /// @param replacing 已有重建计划, 确认时一并记录会退役的取景相机.
        void DrawDecision(const WorkspaceState &state, WorkspaceFrame &frame, bool ready, bool replacing);
        PanelUi::ActivationBoundary m_DecisionInput;
        PanelUi::ActivationBoundary m_KeepInput;
        unsigned m_DecisionId{};
        unsigned m_KeepId{};
        std::uint64_t m_Reviewed{};
        bool m_ShowNewNodes{}; ///< 查看候选节点时不使用旧实体的句柄或覆盖.
        std::size_t m_Member{}; ///< 当前列表内的行号, 切换列表或计划后重选.
        int m_SlotPage{1}; ///< 当前成员的 Primitive 页码, 切换成员后回到第一页.
        DirectoryView m_View;
        /// 打开时复制目标, 不持有目录行或图像. 再次打开时重置用途和曝光.
        std::optional<BrowserAsset> m_Preview;
        bool m_OpenPreview{};
        /// 记录打开时的目录交互代, 中断后即使同一路径仍可见也要结束原操作.
        unsigned m_Epoch{};
        int m_Data{}, m_HalfStops{};
        Scene::SceneId m_Document{}; ///< 详情列在文档切换时回到顶部, 不为每份文档保留一个子窗口.
    };
}
