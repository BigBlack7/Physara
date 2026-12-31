#pragma once

/// @file
/// @brief 编辑会话的资产选择, 主动卸载记录, 模型采用意图及后台源复查. 面板只读取状态并返回动作.

#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <Asset/AssetManager.hpp>

#include "EditorSession.hpp"

namespace Physara::Editor::Detail
{
    class EditHistory;

    /// @brief 模型可选明确的源 scene. 其它种类没有导入选项.
    struct BrowserAsset
    {
        std::filesystem::path path;
        Asset::CatalogKind kind;
        std::optional<std::uint32_t> scene;
        std::optional<Core::Sha256Digest> inspected; ///< 从显式列表选定的编号只适用于同一主文件.

        bool operator==(const BrowserAsset &) const = default;
    };

    /// @brief 对应快照内的一项. kind 仅用于可加载的资产, 文件夹和场景不进入登记表.
    struct BrowserEntry
    {
        std::filesystem::path path;
        std::string text; ///< 原始项目相对路径, 统一使用正斜线进行检索.
        std::optional<Asset::CatalogKind> kind;
        bool directory{};
        std::vector<std::uint8_t> insensitive;

        [[nodiscard]] bool IsScene() const noexcept { return !directory && !kind; }
        /// @brief 按种类及本轮枚举的组件规则匹配来源. 同一文件的源 scene 由动作持有者另行核对.
        [[nodiscard]] bool Matches(const BrowserAsset &asset) const noexcept
        {
            return kind == asset.kind && Core::ResourceNameView{path, insensitive}.Matches(asset.path);
        }
    };

    /// @brief 同一代目录供工作区和文件弹窗借读. 条目编号只在本对象内有效.
    struct BrowserIndex
    {
        /// @brief 复制本次发布的名称及查找规则, 只对场景路径作词法检查. 构建失败交给 Advance 报告.
        explicit BrowserIndex(const Asset::CatalogSnapshot &snapshot);
        std::vector<BrowserEntry> items; ///< 目录按路径排列在前, 其后为按路径排列的文件.
        std::map<std::filesystem::path, std::vector<std::size_t>> children; ///< 仅存目录节点的子目录号.

        /// @brief 按原拼写查找已登记的子目录. 目录表截断时, 未找到不代表磁盘上不存在.
        [[nodiscard]] bool Contains(const std::filesystem::path &directory) const;
    };

    /// @brief 目录动作更新快照. 实例化由文档导入入口处理, 采用确认另携带候选号.
    enum class AssetBrowserAction
    {
        Select, RefreshCatalog, CancelCatalog, Load, Refresh, Instantiate, Unload, Cancel,
        PlanReplacement, Confirm
    };

    /// @brief UI 帧提交的值对象, 不借用构建面板时的条目或计划.
    struct AssetBrowserIntent
    {
        AssetBrowserAction action;
        Scene::SceneId document;
        std::optional<BrowserAsset> target;
        std::uint64_t candidate{};
        Asset::RequestId catalogRequest{}; ///< 工具栏交回意图时的扫描号. 取消只作用于同一项目的该请求.
    };

    /// @brief 当前文档级采用流程的阶段, 与共享资产登记的 CPU 状态独立.
    enum class ModelChangePhase
    {
        Idle, Loading, Conflict, Preparing, Ready, Verifying, Applied, Current, Failed
    };

    /// @brief 面板展示的采用身份, 目标与最近进度或失败信息.
    struct ModelChangeStatus
    {
        std::uint64_t candidate{};
        ModelChangePhase phase = ModelChangePhase::Idle;
        std::optional<BrowserAsset> target;
        Core::BoundedText detail;
        Asset::ContentRevision revision;
    };

    /// @brief 浏览选择与采用流程相互独立. 每轮只在 Editor 的 CPU 边界修改.
    class AssetBrowser
    {
    public:
        AssetBrowser();
        ~AssetBrowser();
        AssetBrowser(const AssetBrowser &) = delete;
        AssetBrowser &operator=(const AssetBrowser &) = delete;

        /// @brief 切换项目后丢弃旧目录及选择, 保留候选序号和待交给 Runtime 的释放通知.
        /// @note 在主线程收拢源复查. 共享导入由旧资产服务停止, 已发设备工作按原提交退休.
        void ResetProject() noexcept;
        /// @brief 在用户指定的模型导入受理后通知浏览器. 文档自动请求依赖时不调用.
        /// @pre id 是服务为该路径和导入选项返回的完整登记身份. scene 保留请求时的可选值.
        /// @note 仅按来源和选项核对卸载记录. 预览仍需当前登记就绪, 实例提交由导入流程单独决定.
        void AcceptModelLoad(const std::filesystem::path &path, std::optional<std::uint32_t> scene,
                             Asset::AssetId id) noexcept;
        /// @brief 自动预览是否因主动卸载或历史容量被阻止. 返回静态原因, 空指针表示仍须核对加载状态.
        /// @pre target 是当前目录中的来源及其实际选项, id 是按该来源查询的本轮登记, 未登记时传无效身份.
        [[nodiscard]] const char *PreviewBlock(const BrowserAsset &target, Asset::AssetId id) const noexcept;
        /// @brief 首次需要目录时启动枚举, 失败后由用户重试.
        void ShowCatalog(Asset::AssetManager &assets);
        /// @brief 当前项目成功另存或新建文件后调用. 已用目录立即申请刷新或等在途扫描结算后补扫.
        /// @pre assets 属于保存所在的项目. 从未请求过目录时仍由 ShowCatalog 按需启动.
        void SceneSaved(Asset::AssetManager &assets);
        /// @brief 应用 UI 已封存的意图. 加载走共享服务, 冻结时仅处理允许的浏览动作.
        void Handle(Asset::AssetManager &assets, Scene::Scene &scene, const AssetBrowserIntent &intent, bool frozen);
        /// @brief 在资产发布后的 CPU 边界核对组, 源和匹配的 GPU 资格, 可能提交 Scene 历史.
        void Advance(Asset::AssetManager &assets, Scene::Scene &scene, Renderer::View &view,
                     EditHistory &history, bool frozen);
        /// @brief 只允许取消原文档仍在进行的那次采用, 不要求当前目录列出该来源.
        [[nodiscard]] bool CanCancel(Scene::SceneId document, std::uint64_t candidate) const noexcept;
        /// @brief 撤销采用意图和磁盘检查. 共享导入继续由服务管理.
        void Cancel() noexcept;
        void Shutdown() noexcept;
        /// @brief 将匹配的准备输入借给 Renderer, 直到会话再次推进.
        /// @note 已借出的计划退出时产生回执. 上次退出未交付时暂不借出新计划.
        [[nodiscard]] std::optional<ModelAssetPreparation> AcquireGpu(const Scene::Scene *scene) noexcept;
        /// @brief 消费匹配序号的 GPU 结果, 区分就绪, 可重试等待和终止原因.
        void ReportGpu(std::uint64_t request, Renderer::ViewSettingReason reason, Core::BoundedText detail) noexcept;
        /// @brief 交回上一代退出回执. Runtime 在再次取得准备借用前消费.
        [[nodiscard]] std::optional<ReleasedModelPreparation> TakeReleased() noexcept;

        /// @brief 尚无发布或构建索引失败时为空. 刷新进行中仍可借读上次发布的索引.
        /// @note 返回引用指向会话的当前槽. 跨帧保留条目编号时须复制共享指针, 使用前核对索引身份.
        [[nodiscard]] const std::shared_ptr<const BrowserIndex> &Index() const noexcept;
        /// @brief 借用当前选择与采用状态, 二者可以指向不同来源. 会话推进或处理动作后重新读取.
        [[nodiscard]] const std::optional<BrowserAsset> &Selection() const noexcept;
        [[nodiscard]] const ModelChangeStatus &Status() const noexcept;
        /// @brief 面板借看当前重新实例化范围. 选择, 采用流程或文档改变后重新取得.
        [[nodiscard]] const Scene::Change *ReplacementPlan() const noexcept;
        [[nodiscard]] const std::optional<Core::BoundedText> &Issue() const noexcept;
        /// @brief 按最新完整快照的类型, 路径和已采集的目录规则判断缺失. 部分快照不能证明来源已消失.
        [[nodiscard]] bool Missing(const BrowserAsset &asset) const noexcept;

        /// @brief 从模型记录的实际文件拼写定位导入配置. 源版本的处置随后由显式动作发起.
        void Focus(const ModelSource &source);
        /// @brief 从属性位置返回对应的文件, 不申请正式加载.
        void Locate(BrowserAsset source);
        /// @brief 只查询共享服务的现有登记. 模型还区分默认与显式源 scene, 命中不保证本次加载就绪.
        [[nodiscard]] static Asset::AssetId Registered(const Asset::AssetManager &assets,
                                                       const BrowserAsset &target) noexcept;

    private:
        struct State;
        std::unique_ptr<State> m_State;
    };
}
