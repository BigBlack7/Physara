#include "SceneSavepoint.hpp"

/// @file
/// @brief 对照 v1 写出字段比较已验证的记录. 不依赖文件排版, 实体遍历顺序或运行期资源代.

#include <functional>
#include <utility>

namespace Physara::Editor::Detail
{
    // 与写出端一致, 外置图像的身份只有项目相对路径. 采样和 UV 也能单独覆盖继承图像.
    static Scene::TextureOverride TextureFields(const Scene::TextureOverride &value) noexcept
    {
        auto fields = value;
        fields.image.reset();
        return fields;
    }

    // Scene 已校验组件与槽的合法性. 保留可选字段本身, 不能用求值后的材质代替显式同值覆盖.
    SceneSavepoint::Entity::Entity(const Scene::EntityRecord &record)
        : parent(record.parent), properties(record.properties), source(record.source)
    {
        if (record.model)
        {
            model.emplace(record.model->source, record.model->sourceScene, record.model->sourceVersion);
        }
        overrides.reserve(record.overrides.size());
        for (const auto &value : record.overrides)
        {
            Primitive entry{value.primitiveSlot, value.material, {}};
            for (std::size_t slot = 0; slot < value.textures.size(); ++slot)
            {
                if (const auto &texture = value.textures[slot])
                {
                    auto &saved = entry.textures.emplace_back(Texture{slot, {}, TextureFields(*texture)});
                    if (texture->image)
                    {
                        saved.path = texture->image->source;
                    }
                }
            }
            overrides.push_back(std::move(entry));
        }
    }

    // 两端的 Primitive 按源槽严格递增. 逐项比较稀疏纹理, 包括仅在其中一端存在的槽.
    bool SceneSavepoint::Entity::Matches(const Scene::EntityRecord &record) const noexcept
    {
        // 实体属性可整体比较. 例如 v1 仅为聚光灯写锥角, Scene 已要求其它灯的两个锥角都为零.
        // 模型和图像则需剥离运行期身份. 只有模型将源版本也写入文件.
        if (parent != record.parent || properties != record.properties || source != record.source ||
            model.has_value() != static_cast<bool>(record.model) || overrides.size() != record.overrides.size())
        {
            return false;
        }
        if (model && (model->path != record.model->source || model->scene != record.model->sourceScene ||
                      model->version != record.model->sourceVersion))
        {
            return false;
        }
        for (std::size_t i = 0; i < overrides.size(); ++i)
        {
            const auto &saved = overrides[i];
            const auto &current = record.overrides[i];
            if (saved.slot != current.primitiveSlot || saved.material != current.material)
            {
                return false;
            }
            auto next = saved.textures.begin();
            for (std::size_t slot = 0; slot < current.textures.size(); ++slot)
            {
                if (const auto &texture = current.textures[slot])
                {
                    if (next == saved.textures.end() || next->slot != slot ||
                        next->path.has_value() != static_cast<bool>(texture->image) ||
                        (texture->image && *next->path != texture->image->source) ||
                        next->fields != TextureFields(*texture))
                    {
                        return false;
                    }
                    ++next;
                }
            }
            if (next != saved.textures.end())
            {
                return false;
            }
        }
        return true;
    }

    SceneSavepoint::SceneSavepoint(const Renderer::ViewDocumentRequests &view,
                                   const std::optional<Scene::SceneEnvironment> &environment,
                                   const std::optional<Scene::HeightFogMedium> &heightFog, std::uint64_t revision)
        : m_View(view), m_HeightFog(heightFog), m_ComparedRevision(revision)
    {
        if (environment)
        {
            m_EnvironmentPath = environment->source->source;
            m_EnvironmentSettings = environment->settings;
        }
    }

    // 安装文档时直接借读候选. 访问结束后只留下保存点自持的值, 无需另建一份完整的实体快照.
    SceneSavepoint::SceneSavepoint(const Scene::Scene &scene, const Renderer::ViewDocumentRequests &view)
        : SceneSavepoint(view, scene.Environment(), scene.HeightFog(), scene.Versions().document)
    {
        scene.VisitEntities([this](Scene::EntityHandle, const Scene::EntityView &entity)
        {
            m_Entities.try_emplace(entity.record.id, entity.record);
        });
    }

    SceneSavepoint::SceneSavepoint(std::span<const Scene::EntityRecord> entities,
                                   const Renderer::ViewDocumentRequests &view,
                                   const std::optional<Scene::SceneEnvironment> &environment,
                                   const std::optional<Scene::HeightFogMedium> &heightFog, std::uint64_t revision)
        : SceneSavepoint(view, environment, heightFog, revision)
    {
        m_Entities.reserve(entities.size());
        for (const auto &entity : entities)
        {
            m_Entities.try_emplace(entity.id, entity);
        }
    }

    // 只借读活动实体. 稳定 ID 在同一 Scene 内唯一, 还需核对数量以发现已经删除的实体.
    bool SceneSavepoint::MatchesScene(const Scene::Scene &scene) const
    {
        const auto &environment = scene.Environment();
        if (m_HeightFog != scene.HeightFog() || m_EnvironmentPath.has_value() != environment.has_value() ||
            (environment && (*m_EnvironmentPath != environment->source->source ||
                             m_EnvironmentSettings != environment->settings)))
        {
            return false;
        }
        std::size_t matched = 0;
        bool same = true;
        const auto compare = [&](Scene::EntityHandle, const Scene::EntityView &value)
        {
            if (same)
            {
                const auto found = m_Entities.find(value.record.id);
                same = found != m_Entities.end() && found->second.Matches(value.record);
                ++matched;
            }
        };
        // VisitEntities 同步遍历全部实体. 首处失配后跳过剩余查表, 回调只在本次调用中借用局部计数.
        scene.VisitEntities(std::cref(compare));
        return same && matched == m_Entities.size();
    }

    // View 有差异即可判定未保存, 此时不能提前更新 Scene 的缓存版本.
    // 若两者都被修改, 单独还原 View 后仍要核对期间发生的 Scene 编辑.
    bool SceneSavepoint::Modified(const Scene::Scene &scene, const Renderer::ViewDocumentRequests &view) const
    {
        if (m_View != view)
        {
            return true;
        }
        const auto revision = scene.Versions().document;
        if (m_ComparedRevision != revision)
        {
            m_SceneChanged = !MatchesScene(scene);
            m_ComparedRevision = revision;
        }
        return m_SceneChanged;
    }
}
