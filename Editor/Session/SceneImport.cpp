#include "SceneImport.hpp"

/// @file
/// @brief 从已发布的模型请求创建独立静态实例. 任何失配都在场景事务前终止.

#include <exception>
#include <utility>

#include <Asset/ModelAsset.hpp>

#include "Commands/EditHistory.hpp"

namespace Physara::Editor::Detail
{
    // 先固定浏览器来源及会话操作号, 再请求共享模型. 实例资格由 Pending 保存的身份决定.
    std::optional<Core::BoundedText> SceneImport::Begin(Asset::AssetManager &assets, Scene::SceneId scene,
        const std::filesystem::path &path, Asset::ModelImportOptions options, Origin origin, ModelPlacement placement)
    {
        if (m_Pending)
        {
            return Core::BoundedText("Another model import is active");
        }
        if (!Core::AdvanceGeneration(m_Status.operation))
        {
            return Core::BoundedText("Model import identity exhausted");
        }
        try
        {
            const auto text = path.generic_u8string();
            m_Status.path.Assign({reinterpret_cast<const char *>(text.data()), text.size()});
            m_Status.detail = {};
            m_Status.modelSource.reset();
            m_Status.root.reset();
            m_Status.name = {};
            auto catalogSource = origin == Origin::AssetBrowser ? std::optional(path) : std::nullopt;
            const auto submitted = assets.RequestModel(path, options);
            if (const auto *error = std::get_if<Asset::AssetFailure>(&submitted))
            {
                Fail(error->description);
                return error->description;
            }
            m_Pending = Pending{scene, std::get<Asset::AssetRequest>(submitted), placement,
                                std::move(catalogSource), {}};
            m_Status.phase = SceneImportPhase::Loading;
            return std::nullopt;
        }
        catch (const std::exception &error)
        {
            const Core::BoundedText failure(error.what());
            Fail(failure);
            return failure;
        }
    }

    // 文档身份和准确请求代先于 CpuReady 判断, 避免把 manager 保留的旧有效版本当作本次结果.
    void SceneImport::Advance(Asset::AssetManager &assets, Scene::Scene &scene, Renderer::View &view,
                              EditHistory &history)
    {
        m_Created.reset();
        if (!m_Pending)
        {
            return;
        }
        if (m_Pending->scene != scene.Id())
        {
            ResetForDocument();
            return;
        }
        if (m_Pending->catalogSource)
        {
            const auto catalog = assets.Catalog().published;
            if (catalog && catalog != m_Pending->checkedCatalog)
            {
                // 使用本轮已发布的目录, 在请求就绪或历史手势结束前先撤销缺失来源的写入资格.
                if (catalog->Missing(*m_Pending->catalogSource, Asset::CatalogKind::Model))
                {
                    Retire();
                    m_Status.detail.Assign("Model source is missing from the refreshed catalog");
                    return;
                }
                // 同一份不可变快照已核对. 等待手势期间只在新快照发布后重查缺失结论.
                m_Pending->checkedCatalog = catalog;
            }
        }
        const auto outcome = assets.StatusModel(m_Pending->request.asset);
        if (outcome.request != m_Pending->request.request)
        {
            Fail(Core::BoundedText("Model import request was superseded"));
            return;
        }
        if (outcome.state == Asset::AssetState::Loading)
        {
            return;
        }
        if (outcome.state != Asset::AssetState::CpuReady)
        {
            Fail(outcome.failure ? outcome.failure->description : Core::BoundedText("Model request is no longer ready"));
            return;
        }
        const auto &model = outcome.published;
        const auto &placement = m_Pending->placement;
        // 同路径和编号可能命中重排前的缓存. 这里只比列表读过的主文件,
        // 实际依赖仍属于发布记录, 同源组冲突由 Scene 在提交实例事务时校验.
        if (placement.inspected && (model->inputFiles.empty() ||
            model->inputFiles.front().fingerprint != *placement.inspected))
        {
            Fail(Core::BoundedText("Source scene list changed. Refresh source and choose the scene again."));
            return;
        }
        m_Status.phase = SceneImportPhase::CpuReady;
        m_Status.detail = model->supportReport;
        if (history.HasGesture())
        {
            // 不把实例事务插进字段预览与完成之间. 下一次 CPU 发布边界仍须重新核对请求代.
            return;
        }
        try
        {
            const auto stem = model->source.stem().u8string();
            // 即使领域事务因同源冲突拒绝实例化, 仍能定位本次实际解析的模型场景.
            m_Status.modelSource = ModelSource{model->source, model->sourceScene};
            std::string name(reinterpret_cast<const char *>(stem.data()), stem.size());
            auto plan = scene.Plan(Scene::Instantiate{{}, model, std::move(name), placement.point});
            if (const auto *error = std::get_if<Core::BoundedText>(&plan))
            {
                Fail(*error);
                return;
            }
            auto &change = std::get<Scene::Change>(plan);
            // Instantiate 在所有源节点之前追加唯一创作根. 在移走计划之前复制稳定身份.
            const auto id = change.after.front().id;
            m_Status.name.Assign(change.after.front().properties.name);
            if (const auto error = history.ApplyPlannedScene(scene, view, std::move(change)))
            {
                Fail(*error);
                return;
            }
            m_SelectionIntent = placement.selectionIntent;
            m_Created = m_Status.root = scene.Find(id);
            m_Pending.reset();
            m_Status.phase = SceneImportPhase::Instantiated;
        }
        catch (const std::exception &error)
        {
            Fail(Core::BoundedText(error.what()));
        }
    }

    // 仅撤销实例发布资格, 不取消可能被文档打开或其它实例请求复用的 Asset 作业.
    void SceneImport::Retire() noexcept
    {
        if (m_Pending)
        {
            m_Pending.reset();
            m_Status.phase = SceneImportPhase::Cancelled;
            m_Status.detail = {};
        }
    }

    void SceneImport::ResetForDocument() noexcept
    {
        m_Pending.reset();
        m_Status = SceneImportStatus{.operation = m_Status.operation};
    }

    // 保留有界失败和操作号供工作区显示, 不保留可被之后误提交的 Pending.
    void SceneImport::Fail(const Core::BoundedText &error) noexcept
    {
        m_Pending.reset();
        m_Status.phase = SceneImportPhase::Failed;
        m_Status.detail = error;
    }
}
