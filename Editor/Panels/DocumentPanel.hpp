#pragma once

/// @file
/// @brief 管理文件菜单, 模型导入和原生窗口关闭共用的模态草稿.
/// 面板只交出当轮选择. 文档发布和应用退出分别由 Session 与 Runtime 决定.

#include <array>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "DirectoryView.hpp"
#include "PanelUi.hpp"
#include "Session/SceneDocumentTypes.hpp"

namespace Physara::Editor::Detail
{
    struct WorkspaceFrame;
    struct WorkspaceState;

    /// @brief 未保存提示的处置选择. None 不携带放弃授权, Save 仍需等待实际保存结果.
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
    /// savePath 缺值表示用户明确选择直接退出, 包括放弃修改和普通保存成功后另选 Close.
    /// 有值时先保存, 已命名文档用原路径, 未命名文档校验草稿. 空字符串也不能解释成直接退出.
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
        /// @note 已在进行的普通保存只更新文档状态. 即使写入成功, 本次请求仍需用户决定是否退出.
        void RequestWindowClose(SceneDocumentVersion version);
        /// @brief 仅在需要处理未保存内容时显示, 确认仍绑定原文档版本.
        void ConfirmProject(Core::ProjectRoot target, SceneDocumentVersion version);
        /// @brief 接收当前项目的场景相对路径. 有修改时保留完整目标, 确认原文档的处置后再交回意图.
        /// @pre 调用方已核对 Open 资格. 目录和最近记录交入 UTF-8 原文, 实际读写由文档服务校验.
        void RequestSelected(std::string path, const SceneDocumentStatus &document, WorkspaceFrame &frame);
        /// @brief File 与快捷键共用的场景选择器. 独立保存本次查询及手输草稿.
        void ChooseScene(const std::filesystem::path &directory, const SceneDocumentStatus &document,
                         WorkspaceFrame &frame);
        /// @brief 中断选择器和跨帧按钮激活, 保留路径草稿和已选定的替换目标.
        void Interrupt() noexcept { m_Chooser.Interrupt(); ++m_Epoch; }
        /// @brief 会话处理完本轮保存决定后调用. 受理时记录实际文件号, 同步拒绝时只复制 error.
        /// @note 拒绝时 operation 可能属于占槽的其它工作. 恢复草稿时不能据它查找结果.
        void SaveSubmitted(std::uint64_t operation, const std::optional<Core::BoundedText> &error) noexcept;
        /// @brief 延迟恢复时由状态页明确请求, 不抢走其它输入的焦点.
        [[nodiscard]] bool HasDeferredSave() const noexcept { return m_Pending && m_Pending->deferred; }
        void ResumeSave() noexcept
        {
            if (m_Pending)
            {
                m_Pending->deferred = false;
            }
        }
        /// @brief 为当前文档打开模型路径草稿, 不取消已有共享资产工作.
        void RequestImport(Scene::SceneId scene);
        /// @brief 在正常工作区层级收集当前文档的路径和处置选择, 模态期间屏蔽全局快捷键.
        /// @note 替换场景或退出时, 同一文档换版会保留路径并撤销原确认, 刷新当轮不能提交.
        /// 同版保存使处置选项改变时, 替换的按钮重新等待显示, 仍有效的取消操作保留原手势.
        /// Scene 换代使弹窗失效. 仅原生关闭提示需另行通知会话, 用户取消则只收起提示.
        void DrawDialog(const WorkspaceState &state, WorkspaceFrame &frame);
        [[nodiscard]] bool HasDialog() const noexcept { return m_Action.has_value(); }
        [[nodiscard]] bool HasWindowClose() const noexcept;

    private:
        /// @brief 与文件动作共用弹窗的辅助操作. WindowClose 不创建新的空 Scene.
        enum class AuxiliaryDialog : std::uint8_t { Import, WindowClose, Project };
        using Action = std::variant<SceneFileAction, AuxiliaryDialog>;

        /// @brief 两种输入各自持有未缩略的原文. 覆盖时只展示已交给文档服务的那条路径.
        struct SaveDraft
        {
            /// @brief 首次保存从场景根开始. 另存从活动路径分别预填目录, 文件名和完整路径.
            explicit SaveDraft(const std::optional<std::filesystem::path> &current);
            /// @brief 按当前输入方式生成预览和提交共用的 UTF-8 相对路径. 失败返回原因, 不改输出和原稿.
            [[nodiscard]] std::optional<Core::BoundedText> Resolve(std::string &target) const;
            std::filesystem::path directory;
            std::vector<char> name, path;
            bool manual{}, nameRejected{}, pathRejected{}, focus{true};
            std::string target;
            std::uint64_t overwrite{};
        };

        /// @brief 写入期间不占用模态. 失败时只恢复原动作和输入, 新一轮须重新确认当前版本.
        struct SaveAttempt
        {
            Action action;
            SceneDocumentVersion version;
            std::optional<Core::ProjectRoot> project;
            std::optional<std::string> chosen;
            std::optional<SaveDraft> draft;
            std::uint64_t operation{};
            std::optional<Core::BoundedText> rejected;
            bool deferred{};
        };

        /// @brief 每轮布局前结算上一笔尝试. 占用期间暂存失败, 用户可从 Scene status 请求恢复.
        void RestoreFailure(const WorkspaceState &state, const WorkspaceFrame &frame);
        /// @brief 将本次选择交给会话, 同时移存原动作与草稿. 已命名文档先保存时无需命名草稿.
        void SubmitSave(WorkspaceFrame &frame);
        /// @brief 在命名与覆盖两步中显示同一目标. 换版当轮不提交保存.
        /// @param allowActions 当前输入可参与本步操作. 提交仍需核对交换回执和文件槽状态.
        /// @param allowReturn 允许返回草稿. 只核对当前步骤的交换和输入, 不依赖批准覆盖的资格.
        void DrawSave(const WorkspaceState &state, WorkspaceFrame &frame, bool allowActions, bool allowReturn);
        /// @brief 借读当前项目的场景目录, 通过工作区意图申请扫描. 选择值按路径复制.
        void DrawDirectory(const WorkspaceState &state, WorkspaceFrame &frame);

        /// @brief 为已选动作重置草稿并登记一次弹窗请求. initialPath 为可放入 m_Path 的目录前缀.
        void Open(Scene::SceneId scene, const char *initialPath);
        /// @brief 有待处理动作时取得显示标题和共用的 ImGui 弹窗标识.
        /// @return 借用固定字符串. 每个分支均含 ### 分隔符, 等待提示只插入其前面的显示部分.
        [[nodiscard]] const char *Title() const noexcept;

        /// @brief 在当前模态收集一种路径来源. 干净文档交回文件意图, 脏文档转入处置确认.
        void DrawChooser(const WorkspaceState &state, WorkspaceFrame &frame);
        DirectoryView m_Chooser;
        bool m_Choosing{};
        bool m_Manual{};
        bool m_ChooserPopup{}; ///< 上轮打开的目录子弹层在 NewFrame 中可能已消费 Esc.
        // 两种固定目标都由弹窗持有, 不借用菜单列表. 新请求在 Open 中清除前一次的目标.
        std::optional<Core::ProjectRoot> m_Project;
        std::optional<std::string> m_ChosenScene; ///< 已确认的打开目标, 长度不受手输缓冲区限制.
        Scene::SceneId m_Scene;
        std::optional<Action> m_Action;
        // m_Save 属于当前弹窗. m_Pending 独立于弹窗, 在等待回执或延后恢复时仍持有原输入.
        std::optional<SaveDraft> m_Save;
        std::optional<SaveAttempt> m_Pending;
        std::optional<Core::BoundedText> m_Reason;
        unsigned m_Epoch{}; ///< 失焦, 换版及步骤切换后撤销旧按钮的按下资格.
        unsigned m_ShownEpoch{}; ///< 上次记录输入边界的步骤.
        bool m_ShownUnsaved{}; ///< 上轮是否在询问如何处置修改. 保存完成可以只切换选项, 不改变文档版本.
        // 主动作, 放弃或关闭, 安全返回各自记录输入边界. 换步骤时一起重置, 同一步骤可以先后取得资格.
        PanelUi::ActivationBoundary m_StepInput;
        PanelUi::ActivationBoundary m_DiscardInput; ///< 忙时仍可明确放弃, 不能借其常亮状态批准另一个保存按钮.
        PanelUi::ActivationBoundary m_ReturnInput; ///< 取消和改名共用, 不让确认失败锁死返回途径.
        // 窗口关闭和场景替换共用. 每次换版都要废弃旧交互, 提示文字保留到下一次独立请求.
        SceneDocumentVersion m_ConfirmVersion{};
        bool m_ConfirmVersionChanged = false;
        bool m_OpenNext = false;
        std::array<char, 2048> m_Path{};
        std::array<char, 16> m_SourceScene{};
    };
}
