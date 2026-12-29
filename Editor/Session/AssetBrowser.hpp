#pragma once

/// @file
/// @brief 编辑会话的资产选择, 模型采用意图及后台源复查. 面板只读取状态并返回动作.

#include <filesystem>
#include <memory>
#include <optional>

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

        bool operator==(const BrowserAsset &) const = default;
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
        /// @brief 首次可见时启动目录枚举, 后续刷新由明确的面板动作触发.
        void ShowCatalog(Asset::AssetManager &assets);
        /// @brief 应用 UI 已封存的意图. 加载走共享服务, 冻结时仅处理允许的浏览动作.
        void Handle(Asset::AssetManager &assets, Scene::Scene &scene, const AssetBrowserIntent &intent, bool frozen);
        /// @brief 在资产发布后的 CPU 边界核对组, 源和匹配的 GPU 资格, 可能提交 Scene 历史.
        void Advance(Asset::AssetManager &assets, Scene::Scene &scene, Renderer::View &view,
                     EditHistory &history, bool frozen);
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

        [[nodiscard]] const std::optional<BrowserAsset> &Selection() const noexcept;
        [[nodiscard]] const ModelChangeStatus &Status() const noexcept;
        /// @brief 面板借看当前重新实例化范围. 选择, 采用流程或文档改变后重新取得.
        [[nodiscard]] const Scene::Change *ReplacementPlan() const noexcept;
        [[nodiscard]] const std::optional<Core::BoundedText> &Issue() const noexcept;
        /// @brief 按最新完整快照的类型, 路径和已采集的目录规则判断缺失. 部分快照不能证明来源已消失.
        [[nodiscard]] bool Missing(const BrowserAsset &asset) const noexcept;

        /// @brief 从模型记录的实际文件拼写定位导入配置. 源版本的处置随后由显式动作发起.
        void Focus(const ModelSource &source);
        [[nodiscard]] static Asset::AssetId Registered(const Asset::AssetManager &assets,
                                                       const BrowserAsset &target) noexcept;

    private:
        struct State;
        std::unique_ptr<State> m_State;
    };
}
