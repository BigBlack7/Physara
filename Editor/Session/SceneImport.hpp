#pragma once

/// @file
/// @brief 追踪单个活动文档的模型实例意图. CPU 解码与共享请求归 Asset, 实例提交归 Scene/历史.

#include "SceneDocumentTypes.hpp"

#include <Asset/AssetManager.hpp>

namespace Physara::Renderer
{
    class View;
}

namespace Physara::Editor::Detail
{
    class EditHistory;

    /// @brief owner 线程上最多一份待实例化意图. 只跟踪准确请求代, 不拥有共享解码的取消权.
    class SceneImport final
    {
    public:
        /// @brief 文件对话框按显式路径请求. 浏览器请求还以完整目录为实例提交的依据.
        enum class Origin { ExplicitPath, AssetBrowser };

        /// @brief 在可编辑文档中准入一个实例意图, 不修改 Scene.
        /// @note 调用者已核对活动文档和冻结状态. 浏览器意图另受完整目录的缺失结论约束.
        [[nodiscard]] std::optional<Core::BoundedText> Begin(Asset::AssetManager &assets, Scene::SceneId scene,
            const std::filesystem::path &path, Asset::ModelImportOptions options, Origin origin);
        /// @brief 在 Asset 发布之后推进匹配请求, 只在历史边界空闲时提交完整实例.
        /// @pre 调用者已处理本轮文件结果, scene/view 是当前可编辑文档及其主 View.
        /// @note 换文档, 请求代失效或失败均退休本意图; 成功只生成一笔可撤销 Scene 事务.
        void Advance(Asset::AssetManager &assets, Scene::Scene &scene, Renderer::View &view, EditHistory &history);
        /// @brief 放弃当前意图的实例资格. 合并的 Asset 请求可继续完成.
        void Retire() noexcept;
        /// @brief 换文档后清除旧意图及展示状态. 操作号继续递增, 避免旧取消请求命中新导入.
        /// @note 共享 Asset 作业继续由资产服务推进.
        void ResetForDocument() noexcept;
        /// @brief 借当前意图取得共享登记身份. 调用者只在本次 Begin 成功后用它通知浏览器.
        /// @note 忙时拒绝新请求会保留旧意图. 无意图时返回无效身份, 有身份也须另查加载状态.
        [[nodiscard]] Asset::AssetId PendingAsset() const noexcept
        {
            return m_Pending ? m_Pending->request.asset : Asset::AssetId{};
        }

        [[nodiscard]] const SceneImportStatus &Status() const noexcept { return m_Status; }

    private:
        void Fail(const Core::BoundedText &error) noexcept;

        /// @brief 将实例意图绑定到文档和共享请求. 目录核对沿用发起意图时的路径, 独立于后续 UI 选择.
        struct Pending
        {
            Scene::SceneId scene;
            Asset::AssetRequest request;
            std::optional<std::filesystem::path> catalogSource; ///< 只有浏览器意图以目录来源为提交资格.
            std::shared_ptr<const Asset::CatalogSnapshot> checkedCatalog; ///< 记录本意图已核对的目录代.
        };

        std::optional<Pending> m_Pending;
        SceneImportStatus m_Status;
    };
}
