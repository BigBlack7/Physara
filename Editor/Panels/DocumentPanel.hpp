#pragma once

/// @file
/// @brief 管理文件菜单, 模型导入和原生窗口关闭共用的模态草稿.
/// 面板只交出当轮选择. 文档发布和应用退出分别由 Session 与 Runtime 决定.

#include <array>
#include <optional>
#include <string>
#include <variant>

#include "Session/SceneDocumentTypes.hpp"

namespace Physara::Editor::Detail
{
    struct WorkspaceFrame;

    /// @brief 未保存提示的处置选择; None 不携带放弃授权, Save 仍需等待实际保存结果.
    enum class ReplaceDecision : std::uint8_t
    {
        None,
        Discard,
        Save
    };

    /// @brief 保留弹窗前核实的目标及确认时的文档版本. savePath 有值表示先保存, 空缺表示本次无需保存.
    struct ProjectDecision
    {
        Core::ProjectRoot target;
        SceneDocumentVersion version;
        std::optional<std::string> savePath;
    };

    /// @brief 文件确认时看到的文档身份和版本, 文本在应用边界转换为项目相对路径.
    struct FileIntent
    {
        SceneDocumentVersion version;
        SceneFileAction action;
        ReplaceDecision decision = ReplaceDecision::None;
        std::string path;
        std::string savePath;
    };

    /// @brief 窗口确认控件展示的文档版本和处置选择. 取消不会产生此意图.
    /// savePath 缺值表示放弃. 有值时已有路径的文档按原路径保存, 未命名文档才使用草稿.
    /// 空字符串仍是待校验的保存请求, 不能解释成放弃.
    struct WindowCloseIntent
    {
        SceneDocumentVersion version;
        std::optional<std::string> savePath;
    };

    /// @brief 用户确认的模型路径与源 scene 草稿. 下标解析和资产准入由 Session/Asset 负责.
    struct ImportIntent
    {
        Scene::SceneId scene;
        std::string path;
        std::string sourceScene; ///< 可空的十进制 glTF scene 下标.
    };

    /// @brief 单个文件/导入模态的展示 owner. 草稿绑定 Scene, 不直接发起 I/O 或清除 dirty.
    class DocumentPanel final
    {
    public:
        /// @brief 已有路径的保存和干净文档的新建或关闭可直接交出意图, 其它动作先创建模态草稿.
        /// @pre 调用者已按当前文档检查文件槽和输入归属.
        /// @note 替换动作记录提示所对应的文档版本. 路径草稿不授予放弃权限.
        void Request(SceneFileAction action, const SceneDocumentStatus &document, WorkspaceFrame &frame);
        /// @brief 在下一次可布局时显示指定文档版本的关闭提示. 同一提示已待处理时保留当前输入.
        void RequestWindowClose(SceneDocumentVersion version);
        /// @brief 仅在需要处理未保存内容时显示, 确认仍绑定原文档版本.
        void ConfirmProject(Core::ProjectRoot target, SceneDocumentVersion version);
        /// @brief 接收当前项目的场景相对路径. 有修改时保留完整目标, 确认原文档的处置后再交回意图.
        void RequestRecent(std::string path, const SceneDocumentStatus &document, WorkspaceFrame &frame);
        /// @brief 为当前文档打开模型路径草稿, 不取消已有共享资产工作.
        void RequestImport(Scene::SceneId scene);
        /// @brief 在正常工作区层级收集当前文档的路径和处置选择, 模态期间屏蔽全局快捷键.
        /// @note 替换场景或退出时, 同一文档换版会保留路径并撤销原确认, 刷新当轮不能提交.
        /// Scene 换代使弹窗失效. 仅原生关闭提示需另行通知会话, 用户取消则只收起提示.
        void DrawDialog(const SceneDocumentStatus *document, bool allowActions, WorkspaceFrame &frame);
        [[nodiscard]] bool HasDialog() const noexcept { return m_Action.has_value(); }
        [[nodiscard]] bool HasWindowClose() const noexcept;

    private:
        /// @brief 与文件动作共用弹窗的辅助操作. WindowClose 不创建新的空 Scene.
        enum class AuxiliaryDialog : std::uint8_t { Import, WindowClose, Project };

        /// @brief 为已选动作重置草稿并登记一次弹窗请求. initialPath 为可放入 m_Path 的目录前缀.
        void Open(Scene::SceneId scene, const char *initialPath);
        /// @brief 有待处理动作时取得显示标题和共用的 ImGui 弹窗标识.
        [[nodiscard]] const char *Title() const noexcept;

        // 两种固定目标都由弹窗持有, 不借用菜单列表. 新请求在 Open 中清除前一次的目标.
        std::optional<Core::ProjectRoot> m_Project;
        std::optional<std::string> m_RecentScene;
        Scene::SceneId m_Scene;
        std::optional<std::variant<SceneFileAction, AuxiliaryDialog>> m_Action;
        // 窗口关闭和场景替换共用. 每次换版都要废弃旧交互, 提示文字保留到下一次独立请求.
        SceneDocumentVersion m_ConfirmVersion{};
        bool m_ConfirmVersionChanged = false;
        bool m_OpenNext = false;
        std::array<char, 2048> m_Path{};
        std::array<char, 2048> m_SavePath{};
        std::array<char, 16> m_SourceScene{};
    };
}
