#pragma once

/// @file
/// @brief EditorSession 的单文档协调器. 文件工作与活动 Scene/View 隔离.
/// 一次只推进一个文件操作. 保存成功后的文档替换或窗口退出也绑定该操作的身份.

#include "SceneDocumentTypes.hpp"
#include "RecentProjects.hpp"

#include <memory>

#include <Renderer/View.hpp>

namespace Physara::Editor::Detail
{
    class EditHistory;

    /// @brief owner 线程的单文档状态机. 只允许一个文件操作, worker 不访问活动 Scene/View/历史.
    class SceneDocuments final
    {
    public:
        /// @brief 接管活动 Scene, 绑定主 View 身份并以当前持久化内容建立初始基线.
        /// @pre scene 非空, root 为项目资源根; View 仍由组合调用者持有.
        SceneDocuments(Core::ProjectRoot root, std::unique_ptr<Scene::Scene> scene, const Renderer::View &view);
        ~SceneDocuments();
        SceneDocuments(const SceneDocuments &) = delete;
        SceneDocuments &operator=(const SceneDocuments &) = delete;

        /// @brief 借用活动文档. Begin, Advance 或 CommitProject 成功安装新文档后原引用失效.
        [[nodiscard]] Scene::Scene &Active() noexcept;
        [[nodiscard]] Renderer::ViewId MainView() const noexcept;
        /// @brief 文档会话已停止接收操作及发布结果.
        [[nodiscard]] bool IsStopped() const noexcept;
        /// @brief 当前文件槽的操作号, 空闲返回零. 不借用最近完成的回执.
        [[nodiscard]] std::uint64_t Operation() const noexcept;
        /// @brief Open 准备期间和 Shutdown 后冻结编辑. Close 成功后可立即编辑新文档.
        /// Save 和已接受取消后的作业收尾允许继续编辑, 作业占槽期间仍须等候下一次文件操作.
        [[nodiscard]] bool Frozen() const noexcept;
        /// @brief 复制当前文档及操作状态. 按 Scene 和主 View 内容判断修改, 版本仍供异步决定核对.
        /// @pre view 是构造时登记的主 View.
        /// @note 未取回的保存仍使用旧基线. 原生关闭还要检查 waitForSaveOnClose 及历史中的待恢复预览.
        [[nodiscard]] SceneDocumentStatus Status(const Renderer::View &view) const;

        /// @brief 在编辑边界接受文件意图或返回原因. New/Close 当场提交, 其余由 Advance 推进.
        /// @note 无放弃授权时按内容判断, 不允许未收束的预览掩盖修改. 有授权时必须匹配版本.
        /// Open 冻结文档并结束字段预览.
        /// Save 捕获自持快照后允许继续编辑, 当前路径和保存基线只随成功结果更新.
        /// 文件槽可用时, 本次准入检查会消费上一笔同名冲突. 同步拒绝不发布新的 activity.
        [[nodiscard]] std::optional<Core::BoundedText> Begin(const SceneFileRequest &request, Renderer::View &view,
                                                           EditHistory &history);
        /// @brief 将替换意图附到本次保存. 只在同一操作成功且当前版本仍等于保存版本时继续.
        /// @note 保存阶段仍可编辑. 失败, 取消或保存期间版本改变时丢弃继续意图, 保留活动文档.
        /// 以下先保存入口的 overwrite 仅用于未命名文档, 指向用户刚确认的同名冲突.
        [[nodiscard]] std::optional<Core::BoundedText> SaveBeforeReplacing(SceneFileRequest replacement,
            const std::filesystem::path &saveAs, Renderer::View &view, EditHistory &history, std::uint64_t overwrite = 0);
        /// @brief 接受一次保存及其窗口退出跟进. 调用前须确认用户选择的文档版本仍匹配.
        /// @param saveAs 仅未命名文档使用. 路径或准入失败时不挂接退出动作.
        /// @return 空值只表示已排入保存. 实际文件结果和退出资格由 Advance 结算.
        [[nodiscard]] std::optional<Core::BoundedText> SaveBeforeWindowClose(const std::filesystem::path &saveAs,
            Renderer::View &view, EditHistory &history, std::uint64_t overwrite = 0);
        /// @brief 该操作仍占用关闭请求, 包括已接受取消但尚未收回作业的阶段.
        [[nodiscard]] bool SavingBeforeWindowClose() const noexcept;
        /// @brief 取消指定操作的发布资格. 已进入文件替换时拒绝取消, 等待实际结果.
        /// @note 等资产阶段立即结束, 文件 worker 仍占槽时进入 Cancelling; 不取消共享资产作业.
        [[nodiscard]] std::optional<Core::BoundedText> Cancel(std::uint64_t operation) noexcept;
        /// @brief 资产完成发布后非阻塞取回文件结果, 跟进准入或整体安装候选, 与 GPU 槽无关.
        /// @note 只推进匹配的主 View 和当前操作; 失败记入 Status 并保留原活动文档.
        /// @return 仅在窗口关闭所等待的保存成功且捕获版本仍为当前版本时返回 true.
        [[nodiscard]] bool Advance(Asset::AssetManager &assets, Renderer::View &view, EditHistory &history);
        /// @brief 在文件推进后, 切根前取走本项目的目录更新需求. 不依赖后续打开是否覆盖最近回执.
        /// @return 另存成功或普通保存重建了文件时为 true. 成功切换项目后丢弃该需求.
        [[nodiscard]] bool TakeCatalogUpdate() noexcept;
        /// @brief 用户返回改名或关闭确认时释放匹配的冲突. 不干预其它操作及其取消裁决.
        void DismissOverwrite(std::uint64_t operation) noexcept;
        /// @brief 绑定所选目录和用户确认的版本. saveAs 有值表示先完成原根的保存.
        /// @pre 不保存时, 调用方已确认文档干净或用户明确放弃该版本. 选中同一项目无副作用.
        /// @return 空值表示同根或已受理. 真正替换由 CommitProject 完成, 原项目的保存可单独成功.
        [[nodiscard]] std::optional<Core::BoundedText> RequestProject(Core::ProjectRoot target,
            SceneDocumentVersion confirmed, const std::optional<std::filesystem::path> &saveAs,
            Renderer::View &view, EditHistory &history, std::uint64_t overwrite = 0);
        /// @brief 在文件推进之后, 旧导入推进之前发布已确认项目. 失败时原服务和文档均有效.
        /// @return 成功时取得同一新根的资产服务, owner 必须在本次边界结束前替换旧服务.
        /// @note 没有候选或准备失败时返回空. 失败原因见 Status, 已完成的保存及其路径仍然生效.
        [[nodiscard]] std::unique_ptr<Asset::AssetManager> CommitProject(Renderer::View &view, EditHistory &history);
        /// @brief 原生关闭优先, 仅撤销后续切换, 已受理的保存仍按文件提交结果结算.
        void CancelProject() noexcept;
        [[nodiscard]] RecentProjects &Recents() noexcept;
        /// @brief 借用当前文档的项目身份. 成功切换后应重新获取, 不可保留为旧项目的依据.
        [[nodiscard]] const Core::ProjectRoot &Root() const noexcept;
        /// @brief 停止新操作及发布, 取消尚未取得提交资格的文件工作, 不等待 worker.
        void Stop() noexcept;
        /// @brief 停止并收拢文件工作. 活动 Scene 由会话继续持有至销毁.
        /// @note 在 owner 线程等待 worker 结束. 已进入文件提交的写入可改变磁盘, 不再更新会话基线.
        void Shutdown() noexcept;

    private:
        struct State;
        std::unique_ptr<State> m_State;
    };
}
