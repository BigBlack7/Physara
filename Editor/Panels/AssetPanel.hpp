#pragma once

/// @file
/// @brief 资产浏览和详情共享同一轮检索结果. 所有文件和加载动作在会话边界再次核对.

#include <optional>

#include "DirectoryView.hpp"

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
