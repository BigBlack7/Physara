#include "SceneState.hpp"

/// @file
/// @brief 在私有记录和链接上预检事务. 世界更新也在预检阶段完成, 发布只移动已经准备好的值.

#include <algorithm>
#include <cassert>
#include <charconv>
#include <limits>
#include <span>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace Physara::Scene
{
    /// @brief 单次编辑的临时拥有者. 未提交的 ECS 槽在退出时回收, 活动记录尚未被改写.
    class StagedChange final
    {
    public:
        StagedChange(SceneState &state, std::stop_token stop)
            : m_State(state), m_Stop(stop), m_Generation(state.lastGeneration), m_Revision(state.revisions),
              m_LastId(state.lastEntityId) {}

        ~StagedChange()
        {
            for (const auto token : m_Created)
            {
                m_State.registry.destroy(token);
            }
        }

        /// @brief 在临时存储完成引用, 层级, 世界数据和版号预检, 失败不改写活动记录.
        void Prepare(const Change &change)
        {
            CheckStop();
            if (change.environment)
            {
                const auto &environment = *change.environment;
                if (environment.before != m_State.environment)
                {
                    throw Core::BoundedText("Environment history no longer matches the scene");
                }
                if (environment.after)
                {
                    if (const auto error = CheckEnvironment(*environment.after))
                    {
                        throw *error;
                    }
                }
                if (environment.after != environment.before)
                {
                    // 地址标记本次需要发布环境. 即使 after 为空也要保留这个地址, 以便 Publish 移除旧源.
                    m_Environment = &environment.after;
                    m_RenderChanged = true;
                }
            }
            PrepareHeightFog(change.heightFog);
            if (change.before.empty() && change.after.empty() && !m_Environment && !m_HeightFog)
            {
                return;
            }
            m_ModelRebind = change.modelRebind;
            TrackRecords(change);
            for (auto &[id, entry] : m_Entries)
            {
                CheckStop();
                if (entry.after)
                {
                    Resolve(entry);
                }
                Classify(entry);
                PlanLinks(entry);
            }
            // 以事务终态核对受影响分组, 普通实例化和历史重放也经过此处.
            ValidateModelGroups();
            ValidateHierarchy();
            PrepareLinks();
            PrepareWorld();
            if (!Core::AdvanceGeneration(m_Revision.document) ||
                (m_RenderChanged && !Core::AdvanceGeneration(m_Revision.renderContent)) ||
                (m_StructureChanged && !Core::AdvanceGeneration(m_Revision.renderStructure)) ||
                (m_CameraChanged && !Core::AdvanceGeneration(m_Revision.camera)) ||
                (!m_World.empty() && !Core::AdvanceGeneration(m_Revision.transforms)))
            {
                throw Core::BoundedText("Scene revision exhausted");
            }
            CheckStop();
        }

        /// @brief 消费准备好的记录和容器, 不再分配或执行可失败的领域校验.
        void Publish() noexcept
        {
            // 先安装活节点的属性和边, 等所有引用切换后再退休删除的 ECS 槽.
            for (auto &[id, entry] : m_Entries)
            {
                if (entry.after)
                {
                    entry.node->record = std::move(*entry.after);
                    entry.node->parent = entry.parent;
                    entry.node->instance = entry.instance;
                    entry.node->sourceNode = entry.source;
                    if (entry.newObject)
                    {
                        entry.node->transformRevision = m_Revision.renderContent;
                    }
                    if (entry.lightChanged)
                    {
                        entry.node->lightRevision = m_Revision.renderContent;
                    }
                    if (entry.overrideRevisions)
                    {
                        entry.node->overrideRevisions = std::move(*entry.overrideRevisions);
                    }
                }
            }
            for (auto &[node, links] : m_Links)
            {
                node->children = std::move(links.children);
                node->sourceNodes = std::move(links.sources);
            }
            for (auto &update : m_World)
            {
                update.node->world = std::move(update.world);
                if (update.transformChanged)
                {
                    update.node->transformRevision = m_Revision.renderContent;
                }
                if (update.lightChanged)
                {
                    update.node->lightRevision = m_Revision.renderContent;
                }
            }
            m_State.entities.merge(m_NewEntries);
            for (const auto &[id, entry] : m_Entries)
            {
                if (!entry.after)
                {
                    m_State.entities.erase(id);
                    m_State.registry.destroy(entry.node->native);
                }
            }
            m_State.lastEntityId = m_LastId;
            m_State.lastGeneration = m_Generation;
            if (m_Environment)
            {
                m_State.environment = *m_Environment;
            }
            if (m_HeightFog)
            {
                m_State.heightFog = *m_HeightFog;
            }
            if (m_StructureChanged)
            {
                // 新布局按完整记录发布. 各槽将从结构代识别这次更换, 旧源槽的明细到此失效.
                m_State.renderChanges.clear();
            }
            else
            {
                // 复用事务准备阶段拥有的节点, 重复记录留在临时集合中销毁.
                m_State.renderChanges.merge(m_RenderChanges);
            }
            m_State.revisions = m_Revision;
            m_Created.clear();
        }

    private:
        /// @brief 介质与实体使用同一提交. 拒绝旧端点或非法值时尚未修改场景.
        void PrepareHeightFog(const std::optional<HeightFogChange> &change)
        {
            if (!change)
            {
                return;
            }
            if (change->before != m_State.heightFog)
            {
                throw Core::BoundedText("Height fog history no longer matches the scene");
            }
            if (change->after)
            {
                if (const auto *error = HeightFogError(*change->after))
                {
                    throw Core::BoundedText(error);
                }
            }
            if (change->before != change->after)
            {
                m_HeightFog = &change->after;
                m_RenderChanged = true;
            }
        }

        /// @brief 本次事务对一个实体的替换, after 为空表示删除; 新槽尚未进入公开 ID 索引.
        struct Entry
        {
            SceneNode *node{};
            std::optional<EntityRecord> after;
            SceneNode *parent{};
            SceneNode *instance{};
            const Asset::ModelNode *source{};
            bool created{};
            bool newObject{};
            bool lightChanged{};
            std::optional<std::vector<std::uint64_t>> overrideRevisions;
        };

        /// @brief 仅为受影响 owner 准备的新关系表, 发布前仍使用活动表解释旧状态.
        struct Links
        {
            std::vector<SceneNode *> children;
            std::vector<SceneNode *> sources;
        };

        /// @brief 发布前独立持有的一项派生数据, 包括完整矩阵、刚体位姿及网格范围.
        struct WorldUpdate
        {
            SceneNode *node;
            WorldState world;
            bool transformChanged;
            bool lightChanged;
        };

        /// @brief 候选构建在阶段和遍历边界合作取消, 由同一事务析构路径释放临时槽.
        void CheckStop() const
        {
            if (m_Stop.stop_requested())
            {
                throw Core::BoundedText("Scene validation was cancelled");
            }
        }

        /// @brief 只覆盖领域变更涉及的字段和实体, 冷路径从持久 ID 定位.
        [[nodiscard]] const Entry *Proposed(const SceneNode *node) const noexcept
        {
            const auto found = m_Entries.find(node->record.id);
            return found == m_Entries.end() ? nullptr : &found->second;
        }

        [[nodiscard]] SceneNode *Find(std::string_view id) const noexcept
        {
            const auto found = m_Entries.find(id);
            if (found != m_Entries.end())
            {
                return found->second.after ? found->second.node : nullptr;
            }
            return m_State.Find(id);
        }

        [[nodiscard]] bool Alive(const SceneNode *node) const noexcept
        {
            const auto *entry = Proposed(node);
            return !entry || entry->after.has_value();
        }

        [[nodiscard]] SceneNode *Parent(const SceneNode *node) const noexcept
        {
            const auto *entry = Proposed(node);
            return entry ? entry->parent : node->parent;
        }

        [[nodiscard]] SceneNode *Instance(const SceneNode *node) const noexcept
        {
            const auto *entry = Proposed(node);
            return entry ? entry->instance : node->instance;
        }

        [[nodiscard]] const EntityRecord &Record(const SceneNode *node) const noexcept
        {
            const auto *entry = Proposed(node);
            return entry ? *entry->after : node->record;
        }

        /// @brief 记录此 Scene 自动 ID 的已使用上界. 删除后也保持退役.
        void NoteId(std::string_view id) noexcept
        {
            if (id.starts_with(m_State.generatedPrefix))
            {
                id.remove_prefix(m_State.generatedPrefix.size());
                std::uint64_t number{};
                const auto result = std::from_chars(id.data(), id.data() + id.size(), number);
                if (result.ec == std::errc{} && result.ptr == id.data() + id.size())
                {
                    m_LastId = std::max(m_LastId, number);
                }
            }
        }

        /// @brief 合并前后记录并检查身份冲突, 预留新 ECS 槽和稳定 ID 索引节点.
        void TrackRecords(const Change &change)
        {
            for (const auto &record : change.before)
            {
                auto *node = m_State.Find(record.id);
                auto [found, first] = m_Entries.try_emplace(record.id);
                if (!node || !first)
                {
                    Reject(record.id, "id", "Missing or repeated edit target");
                }
                found->second.node = node;
            }
            std::size_t newCount = 0;
            for (const auto &record : change.after)
            {
                CheckStop();
                auto [found, fresh] = m_Entries.try_emplace(record.id);
                if (record.id.empty() || found->second.after || (fresh && m_State.Find(record.id)))
                {
                    Reject(record.id, "id", "Empty or duplicate entity identity");
                }
                found->second.after = record;
                newCount += static_cast<std::size_t>(fresh);
            }
            const auto available = static_cast<std::size_t>(entt::entt_traits<entt::entity>::entity_mask) -
                m_State.entities.size();
            if (newCount > available || newCount > std::numeric_limits<std::uint64_t>::max() - m_Generation)
            {
                throw Core::BoundedText("Scene entity capacity exhausted");
            }
            m_Created.reserve(newCount);
            for (auto &[id, entry] : m_Entries)
            {
                if (!entry.node)
                {
                    const auto token = m_State.registry.create();
                    m_Created.push_back(token);
                    const auto handle = EntityHandle{m_State.id, entt::to_entity(token), ++m_Generation};
                    entry.node = &m_State.registry.emplace<SceneNode>(token, token, handle, id);
                    entry.created = true;
                    m_NewEntries.emplace(id, entry.node);
                    NoteId(id);
                }
            }
        }

        /// @brief 每个参与新绑定的模型只索引一次原始下标. 常规编辑复用已经绑定的节点.
        [[nodiscard]] const Asset::ModelNode *SourceNode(const Asset::ModelRecord &model, std::uint32_t index)
        {
            auto [table, first] = m_Sources.try_emplace(&model);
            if (first)
            {
                table->second.reserve(model.nodes.size());
                for (const auto &node : model.nodes)
                {
                    table->second.emplace(node.sourceIndex, &node);
                }
            }
            const auto found = table->second.find(index);
            return found == table->second.end() ? nullptr : found->second;
        }

        /// @brief 来源一致的模型描述也须保留解码后的实际网格和材质槽关联.
        static void ValidateReboundNode(const SceneNode &node, const Asset::ModelRecord &replacement,
                                         const Asset::ModelNode &next)
        {
            const auto &previous = *node.sourceNode;
            const auto &current = *node.instance->record.model;
            if (previous.mesh.has_value() != next.mesh.has_value() ||
                previous.camera.has_value() != next.camera.has_value() ||
                previous.light.has_value() != next.light.has_value())
            {
                Reject(node.record.id, "sourceRef.node", "Source node component mapping changed");
            }
            if (!previous.mesh)
            {
                return;
            }
            const auto &oldMesh = current.meshes[*previous.mesh];
            const auto &newMesh = replacement.meshes[*next.mesh];
            if (oldMesh.sourceIndex != newMesh.sourceIndex || oldMesh.primitives.size() != newMesh.primitives.size())
            {
                Reject(node.record.id, "sourceRef.mesh", "Source mesh or Primitive slot mapping changed");
            }
            for (const auto &oldPrimitive : oldMesh.primitives)
            {
                const auto *newPrimitive = FindPrimitive(newMesh, oldPrimitive.sourceSlot);
                if (!newPrimitive || current.materials[oldPrimitive.material].sourceIndex !=
                    replacement.materials[newPrimitive->material].sourceIndex)
                {
                    RejectPrimitiveOverride(node.record.id, oldPrimitive.sourceSlot, "Source material mapping changed");
                }
            }
        }

        /// @brief 仅显式换绑和已有换绑记录可以交换实例根, 反向索引中的子记录也必须参与.
        void ValidateReboundRoot(const SceneNode &node, const EntityRecord &next) const
        {
            const auto &previous = node.record.model;
            if (!m_ModelRebind || !previous || !next.model || !Asset::SameModelSource(*previous, *next.model) ||
                !previous->descriptionFingerprint ||
                previous->descriptionFingerprint != next.model->descriptionFingerprint ||
                std::ranges::any_of(node.sourceNodes, [this](const SceneNode *source)
                {
                    const auto *entry = Proposed(source);
                    return !entry || !entry->after;
                }))
            {
                Reject(next.id, "modelInstance", "Model replacement lacks a complete compatible source mapping");
            }
        }

        /// @brief 按事务终态解析父级和固定来源, 已存在实体不允许隐式换绑模型版本.
        void Resolve(Entry &entry)
        {
            const auto &next = *entry.after;
            const auto *prev = entry.created ? nullptr : &entry.node->record;
            if (next.parent)
            {
                entry.parent = Find(*next.parent);
                if (!entry.parent)
                {
                    Reject(next.id, "parent", "Missing parent");
                }
            }
            if (prev && next.source != prev->source)
            {
                Reject(next.id, "sourceRef", "An existing entity keeps its source binding");
            }
            if (prev && next.model != prev->model)
            {
                ValidateReboundRoot(*entry.node, next);
            }
            if (next.model && (next.source || !next.model->asset.IsValid() || next.model->revision.value == 0))
            {
                Reject(next.id, "modelInstance", "Expected a published model on an instance root");
            }
            bool rebound = false;
            if (next.source)
            {
                entry.instance = Find(next.source->instanceEntityId);
                if (!entry.instance || !Record(entry.instance).model)
                {
                    Reject(next.id, "sourceRef", "Missing model instance");
                }
                const auto &model = Record(entry.instance).model;
                // 一般编辑沿用固定源指针. 换绑事务必须从拟提交的新根重新索引.
                rebound = prev && model != entry.instance->record.model;
                entry.source = prev && !rebound ? entry.node->sourceNode : SourceNode(*model, next.source->node);
                if (!entry.source)
                {
                    Reject(next.id, "sourceRef.node", "Node is outside the active model version");
                }
                if (rebound)
                {
                    ValidateReboundNode(*entry.node, *model, *entry.source);
                }
            }
            ValidateProperties(next, prev, entry.source);
            if (!prev || rebound || next.overrides != prev->overrides)
            {
                ValidateOverrides(entry, next);
            }
        }

        /// @brief 只在引入或换绑新模型版本时核对相应的文档组, 包括计划之后新加入的实例.
        void ValidateModelGroups() const
        {
            // 名称排序只定位可能关联的来源. 每个固定版本仍和候选逐一核对路径证据.
            using Key = std::pair<std::uint32_t, Core::ResourceNameView>;
            using Versions = std::vector<const Asset::ModelRecord *>;
            const auto less = [](const Key &left, const Key &right)
            {
                return left.first != right.first ? left.first < right.first :
                    left.second.CompareSpellingIgnoringCase(right.second) < 0;
            };
            // 同一名称范围可有不同的实际文件. 对每对固定版本用较新观测核对同源指纹冲突.
            const auto check = [](const EntityId &id, const Asset::ModelRecord &model, const Versions &versions)
            {
                if (std::ranges::any_of(versions, [&](const auto *other)
                    { return model.sourceVersion != other->sourceVersion && Asset::SameModelSource(model, *other); }))
                {
                    Reject(id, "modelInstance", "Resolve the source conflict for the whole model group");
                }
            };
            std::map<Key, Versions, decltype(less)> changed(less);
            for (const auto &[id, entry] : m_Entries)
            {
                if (!entry.after || !entry.after->model || entry.after->model == entry.node->record.model)
                {
                    continue;
                }
                const auto &model = *entry.after->model;
                auto &versions = changed[{model.sourceScene, model.SourceName()}];
                if (std::ranges::find(versions, &model) == versions.end())
                {
                    check(id, model, versions);
                    versions.push_back(&model);
                }
            }
            if (changed.empty())
            {
                return;
            }
            for (const auto &[id, node] : m_State.entities)
            {
                if (Alive(node) && Record(node).model)
                {
                    const auto &model = *Record(node).model;
                    const auto found = changed.find({model.sourceScene, model.SourceName()});
                    if (found != changed.end())
                    {
                        check(id, model, found->second);
                    }
                }
            }
        }

        /// @brief 仅重验变化的数值, 同时确认网格组件及覆盖确有可解析的源网格.
        static void ValidateProperties(const EntityRecord &next, const EntityRecord *prev,
                                       const Asset::ModelNode *source)
        {
            const auto &value = next.properties;
            if ((!prev || value.local != prev->properties.local) && !ValidLocal(value.local))
            {
                Reject(next.id, "local", "Invalid local TRS");
            }
            if (value.camera && (!prev || value.camera != prev->properties.camera) && !ValidCamera(*value.camera))
            {
                Reject(next.id, "camera", "Invalid camera parameters");
            }
            if (value.light && (!prev || value.light != prev->properties.light))
            {
                if (const auto *error = LightError(*value.light))
                {
                    Reject(next.id, "light", error);
                }
            }
            if (value.castsShadow && (!source || !source->mesh))
            {
                Reject(next.id, "meshRenderer", "Source node has no mesh");
            }
            if (!value.castsShadow && !next.overrides.empty())
            {
                Reject(next.id, "primitiveOverrides", "Missing MeshRenderer");
            }
        }

        /// @brief 检查覆盖的源槽顺序与有效采样语义, 不重新解码已发布的模型或图像.
        void ValidateOverrides(const Entry &entry, const EntityRecord &next) const
        {
            if (next.overrides.empty())
            {
                return;
            }
            const auto &model = Record(entry.instance).model;
            const auto &mesh = model->meshes[*entry.source->mesh];
            std::span<const PrimitiveOverride> previous;
            // 文档候选与新实体没有已确认的覆盖. 仅借用同一不可变来源下的活动记录.
            if (!entry.created && entry.node->instance == entry.instance && entry.node->sourceNode == entry.source &&
                entry.instance->record.model == model)
            {
                previous = entry.node->record.overrides;
            }
            std::optional<std::uint32_t> last;
            for (const auto &value : next.overrides)
            {
                const auto *primitive = FindPrimitive(mesh, value.primitiveSlot);
                if (!primitive || (last && value.primitiveSlot <= *last))
                {
                    RejectPrimitiveOverride(next.id, value.primitiveSlot, "Invalid or repeated Primitive slot");
                }
                const auto old = std::ranges::lower_bound(previous, value.primitiveSlot, {},
                                                          &PrimitiveOverride::primitiveSlot);
                const auto *confirmed = old != previous.end() && old->primitiveSlot == value.primitiveSlot ?
                    &*old : nullptr;
                if (auto error = ValidateOverride(*model, *primitive, value, confirmed))
                {
                    RejectPrimitiveOverride(next.id, value.primitiveSlot, error->View());
                }
                last = value.primitiveSlot;
            }
        }

        [[nodiscard]] static bool Renderable(const EntityProperties &props) noexcept
        {
            return props.castsShadow.has_value() || props.light.has_value();
        }

        /// @brief 同一结构只稳定追踪实体和源槽, 布局换代时由消费方重建索引.
        void MarkRender(const SceneNode &node, RenderRecord record, std::uint32_t sourceSlot = 0)
        {
            m_RenderChanged = true;
            if (!m_StructureChanged)
            {
                m_RenderChanges.insert({node.handle, record, sourceSlot});
            }
        }

        /// @brief 同步遍历按源槽排序的两组覆盖, 为新数组配对版本并登记新增, 替换或清除的槽.
        /// 原值相同的槽沿用旧版本, 即使它在稀疏数组中的位置发生移动.
        void ClassifyOverrides(Entry &entry)
        {
            const auto &before = entry.node->record.overrides;
            const auto &after = entry.after->overrides;
            if (before == after)
            {
                return;
            }
            auto &versions = entry.overrideRevisions.emplace();
            versions.reserve(after.size());
            std::size_t old = 0;
            for (const auto &value : after)
            {
                while (old < before.size() && before[old].primitiveSlot < value.primitiveSlot)
                {
                    MarkRender(*entry.node, RenderRecord::Material, before[old++].primitiveSlot);
                }
                const bool sameSlot = old < before.size() && before[old].primitiveSlot == value.primitiveSlot;
                if (sameSlot && before[old] == value)
                {
                    versions.push_back(entry.node->overrideRevisions[old]);
                }
                else
                {
                    // Prepare 结尾校验内容代能否推进, 溢出的候选不会发布.
                    versions.push_back(m_Revision.renderContent + 1);
                    MarkRender(*entry.node, RenderRecord::Material, value.primitiveSlot);
                }
                old += sameSlot;
            }
            while (old < before.size())
            {
                MarkRender(*entry.node, RenderRecord::Material, before[old++].primitiveSlot);
            }
        }

        /// @brief 将字段变化分配给文档, 内容和相机版本, 需要世界求值的实体登记为脏根.
        void Classify(Entry &entry)
        {
            const auto *before = entry.created ? nullptr : &entry.node->record;
            const auto *after = entry.after ? &*entry.after : nullptr;
            if (!before || !after)
            {
                const auto &value = before ? before->properties : after->properties;
                m_RenderChanged |= Renderable(value);
                m_StructureChanged |= Renderable(value);
                m_CameraChanged |= value.camera.has_value();
                if (after)
                {
                    entry.newObject = value.castsShadow.has_value();
                    entry.lightChanged = value.light.has_value();
                    ClassifyOverrides(entry);
                    m_Dirty.insert(entry.node);
                }
                return;
            }
            const auto &a = before->properties;
            const auto &b = after->properties;
            const bool meshLayoutChanged = a.castsShadow.has_value() != b.castsShadow.has_value();
            const bool lightLayoutChanged = a.light.has_value() != b.light.has_value();
            const bool rebound = before->model != after->model;
            m_StructureChanged |= meshLayoutChanged || lightLayoutChanged || rebound;
            m_RenderChanged |= meshLayoutChanged || lightLayoutChanged || rebound;
            entry.newObject = meshLayoutChanged && b.castsShadow.has_value();
            entry.lightChanged = a.light != b.light;
            if (b.castsShadow && (a.castsShadow != b.castsShadow || a.visible != b.visible))
            {
                MarkRender(*entry.node, RenderRecord::PrimitiveFlags);
            }
            if (b.light && (entry.lightChanged || a.visible != b.visible))
            {
                MarkRender(*entry.node, RenderRecord::Light);
            }
            ClassifyOverrides(entry);
            m_CameraChanged |= a.camera != b.camera;
            if (entry.parent != entry.node->parent || a.local != b.local || meshLayoutChanged ||
                entry.source != entry.node->sourceNode)
            {
                m_Dirty.insert(entry.node);
            }
        }

        /// @brief 标记失去链接的旧 owner, 并把新增链接暂存到新 owner 的候选表.
        void PlanLinks(const Entry &entry)
        {
            auto *node = entry.node;
            if (node->parent != entry.parent)
            {
                if (node->parent)
                {
                    m_Links.try_emplace(node->parent);
                }
                if (entry.parent)
                {
                    m_Links[entry.parent].children.push_back(node);
                }
            }
            if (node->instance != entry.instance)
            {
                if (node->instance)
                {
                    m_Links.try_emplace(node->instance);
                }
                if (entry.instance)
                {
                    m_Links[entry.instance].sources.push_back(node);
                }
            }
        }

        /// @brief 从变化的边查找祖先, 共享已检查的路径, 同一事务可接入任意记录顺序.
        void ValidateHierarchy() const
        {
            std::unordered_map<const SceneNode *, bool> complete;
            std::vector<const SceneNode *> path;
            for (const auto &[id, entry] : m_Entries)
            {
                if (!entry.after || entry.parent == entry.node->parent)
                {
                    continue;
                }
                for (const auto *node = entry.node; node; node = Parent(node))
                {
                    const auto [flag, fresh] = complete.emplace(node, false);
                    if (!fresh)
                    {
                        if (!flag->second)
                        {
                            Reject(id, "parent", "Hierarchy contains a cycle");
                        }
                        break;
                    }
                    path.push_back(node);
                }
                for (const auto *node : path)
                {
                    complete.find(node)->second = true;
                }
                path.clear();
            }
        }

        /// @brief 合并仍存活的旧链接, 拒绝同实例重复源节点和删除后残留的引用.
        void PrepareLinks()
        {
            // 待更新的链接只遍历一次. 原关系仍用于所有未触及的实体.
            for (auto &[node, links] : m_Links)
            {
                for (auto *child : node->children)
                {
                    if (Alive(child) && Parent(child) == node)
                    {
                        links.children.push_back(child);
                    }
                }
                for (auto *source : node->sourceNodes)
                {
                    if (Alive(source) && Instance(source) == node)
                    {
                        links.sources.push_back(source);
                    }
                }
                if (!links.sources.empty())
                {
                    std::unordered_set<std::uint32_t> seen;
                    seen.reserve(links.sources.size());
                    for (auto *source : links.sources)
                    {
                        const auto &record = Record(source);
                        if (!seen.insert(record.source->node).second)
                        {
                            Reject(record.id, "sourceRef.node", "Repeated source node in one instance");
                        }
                    }
                }
            }
            for (const auto &[id, entry] : m_Entries)
            {
                if (!entry.after)
                {
                    const auto links = m_Links.find(entry.node);
                    const bool empty = links == m_Links.end() ?
                        entry.node->children.empty() && entry.node->sourceNodes.empty() :
                        links->second.children.empty() && links->second.sources.empty();
                    if (!empty)
                    {
                        Reject(id, "id", "Removal would leave a dangling entity reference");
                    }
                }
            }
        }

        /// @brief 从已验证的事务终态取得网格, 无 MeshRenderer 时返回空.
        [[nodiscard]] const Asset::ModelMesh *ProposedMesh(SceneNode *node, const EntityRecord &record) const noexcept
        {
            if (!record.properties.castsShadow)
            {
                return nullptr;
            }
            const auto *entry = Proposed(node);
            const auto *source = entry ? entry->source : node->sourceNode;
            return &Record(Instance(node)).model->meshes[*source->mesh];
        }

        /// @brief 几何看完整仿射变换, 相机和灯分别看自己使用的刚体分量.
        void ClassifyWorld(const EntityProperties &props, WorldUpdate &update)
        {
            const auto &before = update.node->world;
            const auto &after = update.world;
            // 零缩放可能掩盖矩阵中的旋转变化, 因此相机和灯不能只比较 worldFromLocal.
            const bool translated = before.pose.translation != after.pose.translation;
            const bool rotated = before.pose.rotation != after.pose.rotation;
            m_CameraChanged |= props.camera.has_value() && (translated || rotated);
            update.transformChanged = props.castsShadow.has_value() &&
                (before.worldFromLocal != after.worldFromLocal || before.orientation != after.orientation);
            if (update.transformChanged)
            {
                MarkRender(*update.node, RenderRecord::Transform);
            }
            if (props.light)
            {
                // 方向灯不消费位置, 点光不消费朝向; 定向灯绕自身光轴旋转也不改变发射方向.
                const auto type = props.light->type;
                update.lightChanged = (translated && type != Asset::ModelLightKind::Directional) ||
                    (rotated && type != Asset::ModelLightKind::Point && before.Forward() != after.Forward());
                if (update.lightChanged)
                {
                    MarkRender(*update.node, RenderRecord::Light);
                }
            }
        }

        /// @brief 合并被脏祖先覆盖的根, 以父结果索引传递世界数据, 避免 vector 扩容使指针失效.
        void PrepareWorld()
        {
            static constexpr auto UseActiveParent = std::numeric_limits<std::size_t>::max();
            struct Visit
            {
                SceneNode *node;
                std::size_t parentResult;
            };
            std::vector<Visit> pending;
            // 空脏根直接跳过全部实体. 结构校验已经保证 Parent 链终止且所有链接存活.
            for (auto *root : m_Dirty)
            {
                auto *ancestor = Parent(root);
                while (ancestor && !m_Dirty.contains(ancestor))
                {
                    ancestor = Parent(ancestor);
                }
                if (!ancestor)
                {
                    pending.push_back({root, UseActiveParent});
                }
            }
            while (!pending.empty())
            {
                CheckStop();
                const auto [node, parentResult] = pending.back();
                pending.pop_back();
                const auto *parent = Parent(node);
                const auto *parentWorld = parentResult == UseActiveParent ? (parent ? &parent->world : nullptr) :
                    &m_World[parentResult].world;
                const auto &record = Record(node);
                auto world = ComputeWorld(record.properties.local, parentWorld, ProposedMesh(node, record));
                if (!world)
                {
                    Reject(record.id, "local", "World transform or bounds exceeds representation");
                }
                const auto index = m_World.size();
                m_World.push_back({node, std::move(*world), false, false});
                ClassifyWorld(record.properties, m_World.back());
                const auto updated = m_Links.find(node);
                const auto &children = updated == m_Links.end() ? node->children : updated->second.children;
                for (auto *child : children)
                {
                    pending.push_back({child, index});
                }
            }
        }

        SceneState &m_State;
        std::stop_token m_Stop;
        std::uint64_t m_Generation;
        Revisions m_Revision;
        std::uint64_t m_LastId;
        bool m_ModelRebind{};
        bool m_RenderChanged{};
        bool m_StructureChanged{};
        bool m_CameraChanged{};
        const std::optional<SceneEnvironment> *m_Environment{}; ///< 借用提交输入, 仅在同次 Prepare/Publish 使用.
        const std::optional<HeightFogMedium> *m_HeightFog{}; ///< 仅借用当前事务的待发布端点.
        std::map<EntityId, Entry, std::less<>> m_Entries;
        std::vector<entt::entity> m_Created;
        std::map<EntityId, SceneNode *, std::less<>> m_NewEntries;
        std::set<RenderChange> m_RenderChanges;
        std::unordered_map<SceneNode *, Links> m_Links;
        std::unordered_set<SceneNode *> m_Dirty;
        std::unordered_map<const Asset::ModelRecord *, std::unordered_map<std::uint32_t, const Asset::ModelNode *>>
            m_Sources;
        std::vector<WorldUpdate> m_World;
    };

    std::optional<Core::BoundedText> SceneState::Commit(const Change &change, std::stop_token stop)
    {
        if (change.Empty())
        {
            return std::nullopt;
        }
        try
        {
            StagedChange pending(*this, stop);
            pending.Prepare(change);
            pending.Publish();
            return std::nullopt;
        }
        catch (const Core::BoundedText &error)
        {
            return error;
        }
    }

    std::optional<Core::BoundedText> SceneState::Validate(const Change &change)
    {
        try
        {
            StagedChange pending(*this, {});
            pending.Prepare(change);
            return std::nullopt;
        }
        catch (const Core::BoundedText &error)
        {
            return error;
        }
    }
}
