#include "SceneState.hpp"

/// @file
/// @brief Scene 公开入口将类型化命令转为最小记录改动, 由同一事务入口安装及重放.

#include <algorithm>
#include <atomic>
#include <cassert>
#include <charconv>
#include <cmath>
#include <limits>
#include <string_view>
#include <tuple>
#include <unordered_set>
#include <utility>

namespace Physara::Scene
{
    /// @brief 场景候选可由后台线程建立, 身份单独分配且禁止回绕.
    static SceneId AllocateSceneId() noexcept
    {
        static std::atomic<std::uint64_t> last{0};
        auto previous = last.load(std::memory_order_relaxed);
        while (previous != std::numeric_limits<std::uint64_t>::max())
        {
            if (last.compare_exchange_weak(previous, previous + 1, std::memory_order_relaxed))
            {
                return {0, previous + 1};
            }
        }
        return {};
    }

    // 只在诊断中缩短 ID, 查找和保存仍用原值. 反斜杠及可打印 ASCII 以外的内容按原字节转义,
    // 避免内嵌零提前结束显示, 也能区分字面反斜杠与转义序列.
    // 48 字节按显示文本计, 不拆开转义单元. 缩短标记另计, 与字段和拒因共用剩余空间.
    static void AppendDiagnosticId(Core::BoundedText &error, std::string_view id) noexcept
    {
        constexpr char Hex[] = "0123456789ABCDEF";
        std::size_t remaining = 48;
        for (const char value : id)
        {
            const auto byte = static_cast<unsigned char>(value);
            const bool literal = byte >= 0x20 && byte <= 0x7e && value != '\\';
            const char escaped[]{'\\', 'x', Hex[byte >> 4], Hex[byte & 15]};
            const auto part = literal ? std::string_view(&value, 1) : std::string_view(escaped, sizeof(escaped));
            if (part.size() > remaining)
            {
                error.Append("...[shortened]");
                break;
            }
            error.Append(part);
            remaining -= part.size();
        }
    }

    // 计划失败会抛出有界错误, 重放可以直接返回同格式的值. 两者只缩短显示用身份.
    static Core::BoundedText EntityError(std::string_view id, std::string_view field, std::string_view reason) noexcept
    {
        Core::BoundedText error("Entity ");
        AppendDiagnosticId(error, id);
        error.Append(".");
        error.Append(field);
        error.Append(": ");
        error.Append(reason);
        return error;
    }

    // 用有界错误中止计划或事务预检. 先限制来自文档的 ID, 让调用方提供的字段和原因仍可读.
    void Reject(std::string_view id, std::string_view field, std::string_view reason)
    {
        throw EntityError(id, field, reason);
    }

    void RejectPrimitiveOverride(std::string_view id, std::uint32_t slot, std::string_view reason)
    {
        std::array<char, std::numeric_limits<std::uint32_t>::digits10 + 1> number;
        const auto end = std::to_chars(number.data(), number.data() + number.size(), slot).ptr;
        Core::BoundedText field("primitiveOverrides[");
        field.Append({number.data(), static_cast<std::size_t>(end - number.data())});
        field.Append("]");
        Reject(id, field.View(), reason);
    }

    SceneNode::SceneNode(entt::entity token, EntityHandle identity, EntityId id)
        : native(token), handle(identity)
    {
        record.id = std::move(id);
    }

    const Asset::ModelVersion *SceneNode::Model() const noexcept
    {
        if (instance)
        {
            return &instance->record.model;
        }
        return record.model ? &record.model : nullptr;
    }

    SceneNode *SceneState::Find(std::string_view entityId) const noexcept
    {
        const auto found = entities.find(entityId);
        return found == entities.end() ? nullptr : found->second;
    }

    const SceneNode *SceneState::Find(EntityHandle handle) const noexcept
    {
        using Traits = entt::entt_traits<entt::entity>;
        if (handle.scene != id || handle.generation == 0 || handle.index >= Traits::entity_mask)
        {
            return nullptr;
        }
        const auto token = Traits::construct(handle.index, registry.current(static_cast<entt::entity>(handle.index)));
        if (!registry.valid(token))
        {
            return nullptr;
        }
        const auto &node = registry.get<SceneNode>(token);
        return node.handle.generation == handle.generation ? &node : nullptr;
    }

    /// @brief 为新 ID 选取与文件中全部 ID 不重叠的前缀. 任意原生文件 ID 均可保留.
    static std::string SelectGeneratedPrefix(std::span<const EntityRecord> records)
    {
        std::unordered_set<std::string_view> occupied;
        for (const auto &record : records)
        {
            const std::string_view id = record.id;
            if (const auto separator = id.rfind('-'); separator != id.npos)
            {
                occupied.insert(id.substr(0, separator + 1));
            }
        }
        std::string prefix("entity-");
        for (std::size_t i = 1; occupied.contains(prefix); ++i)
        {
            prefix = "entity-" + std::to_string(i) + "-";
        }
        return prefix;
    }

    Scene::Scene(SceneId id, std::string generatedPrefix)
        : m_State(std::make_unique<SceneState>(id, std::move(generatedPrefix)))
    {
    }

    Scene::~Scene() = default;

    std::optional<Core::BoundedText> CheckEnvironment(const SceneEnvironment &environment) noexcept
    {
        const auto &settings = environment.settings;
        if (!environment.source)
        {
            return Core::BoundedText("Environment source requires a published HDR version");
        }
        if (!IsValidPose(Pose{{}, settings.rotation}))
        {
            return Core::BoundedText("Environment rotation must be a finite unit quaternion");
        }
        if (!std::isfinite(settings.intensity) || settings.intensity < 0)
        {
            return Core::BoundedText("Environment intensity must be finite and nonnegative");
        }
        if (!(settings.lighting || settings.sky))
        {
            return Core::BoundedText("Enable at least one environment role or remove the environment");
        }
        return std::nullopt;
    }

    const char *HeightFogError(const HeightFogMedium &medium) noexcept
    {
        const auto positiveGpuValue = [](double value)
        {
            return value >= std::numeric_limits<float>::min() && value <= std::numeric_limits<float>::max();
        };
        if (!std::isfinite(medium.baseHeightMeters))
        {
            return "environment.heightFog.baseHeightMeters must be finite";
        }
        if (!std::isfinite(medium.densityPerMeter) || medium.densityPerMeter < 0)
        {
            return "environment.heightFog.densityPerMeter must be finite and nonnegative";
        }
        if (medium.heightFalloffPerMeter != 0 && !positiveGpuValue(medium.heightFalloffPerMeter))
        {
            return "environment.heightFog.heightFalloffPerMeter must be zero or a positive normal float";
        }
        if (!positiveGpuValue(medium.maxDistanceMeters))
        {
            return "environment.heightFog.maxDistanceMeters must be a positive normal float";
        }
        if (!std::ranges::all_of(medium.scatterRadiance, [](double channel) { return channel >= 0 && channel <= 65504; }))
        {
            return "environment.heightFog.scatterRadiance channels must be in [0, 65504]";
        }
        return nullptr;
    }

    Scene::Creation Scene::Create(std::span<const EntityRecord> records, std::stop_token stop,
                                  std::optional<SceneEnvironment> environment, std::optional<HeightFogMedium> heightFog)
    {
        if (environment)
        {
            if (const auto error = CheckEnvironment(*environment))
            {
                return *error;
            }
        }
        if (heightFog)
        {
            if (const auto *error = HeightFogError(*heightFog))
            {
                return Core::BoundedText(error);
            }
        }
        const auto id = AllocateSceneId();
        if (!id.IsValid())
        {
            return Core::BoundedText("Scene identity exhausted");
        }
        std::unique_ptr<Scene> candidate(new Scene(id, SelectGeneratedPrefix(records)));
        if (auto error = candidate->m_State->Commit({id, {}, {records.begin(), records.end()}}, stop))
        {
            return *error;
        }
        candidate->m_State->environment = std::move(environment);
        candidate->m_State->heightFog = heightFog;
        return candidate;
    }

    SceneId Scene::Id() const noexcept { return m_State->id; }
    Revisions Scene::Versions() const noexcept { return m_State->revisions; }
    const std::optional<SceneEnvironment> &Scene::Environment() const noexcept { return m_State->environment; }
    const std::optional<HeightFogMedium> &Scene::HeightFog() const noexcept { return m_State->heightFog; }

    bool RenderChange::operator<(const RenderChange &other) const noexcept
    {
        // 同一运行期实体的同类修改合并为一个键. 材质再按源槽区分, 删除后重用的实体槽由分配代隔开.
        return std::tie(entity.scene.index, entity.scene.generation, entity.index, entity.generation, record,
                        sourceSlot) <
            std::tie(other.entity.scene.index, other.entity.scene.generation, other.entity.index,
                     other.entity.generation, other.record, other.sourceSlot);
    }

    RenderChanges Scene::PendingRenderChanges() const noexcept
    {
        return {Id(), m_State->revisions.renderStructure, m_State->deliveredRenderContent,
                m_State->revisions.renderContent, m_State->renderChanges};
    }

    void Scene::AcknowledgeRenderChanges() noexcept
    {
        m_State->renderChanges.clear();
        m_State->deliveredRenderContent = m_State->revisions.renderContent;
    }

    EntityView SceneNode::Read() const noexcept
    {
        return {record, world, Model(), sourceNode, transformRevision, lightRevision, overrideRevisions};
    }

    std::optional<EntityHandle> Scene::Find(std::string_view id) const noexcept
    {
        const auto *node = m_State->Find(id);
        return node ? std::optional(node->handle) : std::nullopt;
    }

    std::optional<EntityView> Scene::Get(EntityHandle entity) const noexcept
    {
        const auto *node = m_State->Find(entity);
        return node ? std::optional(node->Read()) : std::nullopt;
    }

    bool Scene::ContainsInHierarchy(EntityHandle ancestor, EntityHandle entity) const noexcept
    {
        for (auto *node = m_State->Find(entity); node; node = node->parent)
        {
            if (node->handle == ancestor)
            {
                return true;
            }
        }
        return false;
    }

    // 按实际子树寻找相机, 方向灯或聚光灯. 任一命中都要约束重挂根的旋转, 不能只按几何分解负缩放.
    [[nodiscard]] static bool HasOrientedComponent(const SceneNode &root)
    {
        std::vector<const SceneNode *> pending{&root};
        while (!pending.empty())
        {
            const auto *node = pending.back();
            pending.pop_back();
            const auto &props = node->record.properties;
            if (props.camera || (props.light && props.light->type != Asset::ModelLightKind::Point))
            {
                return true;
            }
            pending.insert(pending.end(), node->children.begin(), node->children.end());
        }
        return false;
    }

    LocalTransformResult Scene::SolveLocalTransform(EntityHandle entity, const LocalTransform &start,
                                                    const WorldTransformDelta &delta) const
    {
        const auto *node = m_State->Find(entity);
        if (!node)
        {
            return Core::BoundedText("Gizmo target is no longer live");
        }
        return SolveLocalDelta(start, node->parent ? &node->parent->world : nullptr, delta,
                               std::holds_alternative<WorldRotation>(delta) && HasOrientedComponent(*node));
    }

    std::optional<CameraState> Scene::FindCamera(std::string_view id) const noexcept
    {
        const auto *node = m_State->Find(id);
        if (!node || !node->record.properties.camera)
        {
            return std::nullopt;
        }
        // 位姿和投影来自同次已接受状态, 按值交付后不再借用 ECS 组件.
        return CameraState{node->handle, node->world.pose, *node->record.properties.camera};
    }

    void Scene::VisitEntities(const std::function<void(EntityHandle, const EntityView &)> &visit) const
    {
        for (const auto &[id, node] : m_State->entities)
        {
            visit(node->handle, node->Read());
        }
    }

    std::vector<EntityRecord> Scene::Snapshot() const
    {
        std::vector<EntityRecord> records;
        records.reserve(m_State->entities.size());
        for (const auto &[id, node] : m_State->entities)
        {
            records.push_back(node->record);
        }
        return records;
    }

    std::vector<Asset::ModelVersion> Scene::PinnedModels() const
    {
        std::vector<Asset::ModelVersion> versions;
        std::unordered_set<const Asset::ModelRecord *> seen;
        for (const auto &[id, node] : m_State->entities)
        {
            const auto &model = node->record.model;
            if (model && seen.insert(model.get()).second)
            {
                versions.push_back(model);
            }
        }
        return versions;
    }

    /// @brief 从当前实体取得固定版本内的网格, 分离创作组件是否存在与源记录.
    static const Asset::ModelMesh *Mesh(const SceneNode &node) noexcept
    {
        if (!node.record.properties.castsShadow)
        {
            return nullptr;
        }
        assert(node.instance && node.sourceNode && node.sourceNode->mesh);
        return &node.instance->record.model->meshes[*node.sourceNode->mesh];
    }

    std::optional<EffectiveMaterial> Scene::Material(EntityHandle entity, std::uint32_t slot) const noexcept
    {
        const auto *node = m_State->Find(entity);
        const auto *mesh = node ? Mesh(*node) : nullptr;
        const auto *primitive = mesh ? FindPrimitive(*mesh, slot) : nullptr;
        if (!primitive)
        {
            return std::nullopt;
        }
        const auto &values = node->record.overrides;
        const auto found = std::ranges::lower_bound(values, slot, {}, &PrimitiveOverride::primitiveSlot);
        const auto *value = found != values.end() && found->primitiveSlot == slot ? &*found : nullptr;
        return ResolveMaterial(*node->instance->record.model, *primitive, value);
    }

    /// @brief 与活动组件无共享写入, 命令准备完成后才交给 SceneState 提交.
    class CommandPlan final
    {
    public:
        explicit CommandPlan(const SceneState &state)
            : m_State(state), m_NextId(state.lastEntityId), m_Change{state.id, {}, {}} {}

        /// @brief 生成受影响记录, 值域, 关系与世界数据的最终预检留给提交入口.
        [[nodiscard]] Change Build(const Command &command)
        {
            std::visit([this](const auto &value) { Prepare(value); }, command);
            return std::move(m_Change);
        }

    private:
        /// @brief 在复制记录前核对运行期身份, 旧 Scene 或已退役 generation 均拒绝.
        [[nodiscard]] const SceneNode &Target(EntityHandle target) const
        {
            const auto *node = m_State.Find(target);
            if (!node)
            {
                throw Core::BoundedText("Scene edit targets an expired entity");
            }
            return *node;
        }

        /// @brief 在本计划内产生新稳定 ID, 只有事务提交后才推进 owner 的已用上界.
        [[nodiscard]] EntityId Allocate()
        {
            if (!Core::AdvanceGeneration(m_NextId))
            {
                throw Core::BoundedText("Persistent entity identity exhausted");
            }
            return m_State.generatedPrefix + std::to_string(m_NextId);
        }

        /// @brief 只记录实际不同的前后值, 同值命令不产生历史或 revision.
        void Replace(const SceneNode &node, EntityRecord after)
        {
            if (node.record != after)
            {
                m_Change.before.push_back(node.record);
                m_Change.after.push_back(std::move(after));
            }
        }

        /// @brief 普通实体只复制创作值和经身份校验的父引用, 不隐式绑定模型.
        void Prepare(const CreateEntity &command)
        {
            EntityRecord record;
            record.id = Allocate();
            if (command.parent)
            {
                record.parent = Target(*command.parent).record.id;
            }
            record.properties = command.properties;
            m_Change.after.push_back(std::move(record));
        }

        /// @brief 先保有固定模型, 再按导入器的父先子后顺序追加一组独立实体及来源映射.
        void AppendInstance(const Asset::ModelVersion &model, EntityRecord root)
        {
            root.model = model;
            const auto instanceId = root.id;
            const auto first = m_Change.after.size();
            m_Change.after.push_back(std::move(root));

            // 导入器保证根和内部下标属于所选静态 scene, 这里生成创作身份和可编辑值.
            std::vector<std::size_t> parents(model->nodes.size(), 0);
            for (std::size_t i = 0; i < model->nodes.size(); ++i)
            {
                for (const auto child : model->nodes[i].children)
                {
                    parents[child] = i + 1;
                }
            }
            for (std::size_t i = 0; i < model->nodes.size(); ++i)
            {
                const auto &source = model->nodes[i];
                EntityRecord node;
                node.id = Allocate();
                assert(first + parents[i] < m_Change.after.size());
                node.parent = m_Change.after[first + parents[i]].id;
                node.source = SourceRef{instanceId, source.sourceIndex};
                node.properties.name = source.name;
                const auto local = ImportLocal(source.local);
                if (!local)
                {
                    Reject(node.id, "local", "Source transform cannot be represented as TRS");
                }
                node.properties.local = *local;
                if (source.mesh)
                {
                    node.properties.castsShadow = true;
                }
                if (source.camera)
                {
                    node.properties.camera = model->cameras[*source.camera].projection;
                }
                if (source.light)
                {
                    const auto &light = model->lights[*source.light];
                    node.properties.light = Light{light.kind, light.color, light.intensity, light.range,
                                                  light.innerConeAngle, light.outerConeAngle};
                }
                m_Change.after.push_back(std::move(node));
            }
        }

        /// @brief 普通实例化先分配创作根, 再从固定源追加独立的子记录.
        void Prepare(const Instantiate &command)
        {
            if (!command.model || !command.model->asset.IsValid() || command.model->revision.value == 0)
            {
                throw Core::BoundedText("Instancing requires a published CPU model version");
            }
            EntityRecord root;
            root.id = Allocate();
            root.properties.name = command.name;
            // 随整棵树一次校验, 源节点始终保留模型内的相对变换.
            root.properties.local.translation = command.translation;
            if (command.parent)
            {
                root.parent = Target(*command.parent).record.id;
            }
            AppendInstance(command.model, std::move(root));
        }

        /// @brief 同时沿层级和实例来源收集删除闭包, 去重后交提交入口一次退役.
        void GatherRemoval(std::vector<const SceneNode *> pending)
        {
            std::unordered_set<const SceneNode *> visited;
            while (!pending.empty())
            {
                const auto *node = pending.back();
                pending.pop_back();
                if (visited.insert(node).second)
                {
                    m_Change.before.push_back(node->record);
                    pending.insert(pending.end(), node->children.begin(), node->children.end());
                    pending.insert(pending.end(), node->sourceNodes.begin(), node->sourceNodes.end());
                }
            }
        }

        /// @brief 从活动目标取得层级和源关联组成的统一删除闭包.
        void Prepare(const EraseSubtree &command)
        {
            GatherRemoval({&Target(command.entity)});
        }

        /// @brief 同源根和仍存活的 SourceRef 一并进入事务, 包括移动到其他父级的源节点.
        void AdoptModel(const Asset::ModelVersion &candidate, std::span<const SceneNode *const> roots)
        {
            m_Change.modelRebind = true;
            for (const auto *root : roots)
            {
                const auto &current = root->record.model;
                if (current == candidate)
                {
                    continue;
                }
                if (!current->descriptionFingerprint || current->descriptionFingerprint != candidate->descriptionFingerprint)
                {
                    Reject(root->record.id, "modelInstance", "Source mapping cannot be proven. Reinstantiate this model group");
                }
                auto after = root->record;
                after.model = candidate;
                Replace(*root, std::move(after));
                for (const auto *node : root->sourceNodes)
                {
                    m_Change.before.push_back(node->record);
                    m_Change.after.push_back(node->record);
                }
            }
        }

        /// @brief 用现有删除闭包和实例化规则生成完整替换. 型号组内的根父级可映射到新根.
        void ReinstantiateModel(const Asset::ModelVersion &candidate, const std::vector<const SceneNode *> &roots)
        {
            GatherRemoval(roots);
            std::map<EntityId, EntityId, std::less<>> replacements;
            for (const auto *root : roots)
            {
                replacements.emplace(root->record.id, Allocate());
            }
            std::unordered_set<std::string_view> removed;
            for (const auto &record : m_Change.before)
            {
                removed.insert(record.id);
            }
            for (const auto *root : roots)
            {
                EntityRecord after;
                after.id = replacements.at(root->record.id);
                after.properties = root->record.properties;
                after.parent = root->record.parent;
                if (after.parent)
                {
                    const auto mapped = replacements.find(*after.parent);
                    if (mapped != replacements.end())
                    {
                        after.parent = mapped->second;
                    }
                    else if (removed.contains(*after.parent))
                    {
                        Reject(root->record.id, "parent", "Reparent this instance before replacing its source group");
                    }
                }
                AppendInstance(candidate, std::move(after));
            }
        }

        /// @brief 固定同一文档的完整来源组, 只在身份与存储变更时产生新历史.
        void Prepare(const ReplaceModelGroup &command)
        {
            const auto &model = command.candidate;
            if (!model || !model->asset.IsValid() || model->revision.value == 0)
            {
                throw Core::BoundedText("Model replacement requires a published CPU model");
            }
            std::vector<const SceneNode *> roots;
            for (const auto &[id, node] : m_State.entities)
            {
                if (node->record.model && Asset::SameModelSource(*node->record.model, *model))
                {
                    roots.push_back(node);
                }
            }
            if (roots.empty())
            {
                throw Core::BoundedText("No active instances use this source and scene");
            }
            if (std::ranges::all_of(roots, [&model](const SceneNode *root)
                { return root->record.model->sourceVersion == model->sourceVersion; }))
            {
                return;
            }
            if (command.mode == ModelReplacement::Reinstantiate)
            {
                ReinstantiateModel(model, roots);
            }
            else
            {
                AdoptModel(model, roots);
            }
        }

        /// @brief 同父级时不生成记录. 换父时保留原局部值或按 KeepWorld 反解候选, 交由事务校验.
        void Prepare(const Reparent &command)
        {
            const auto &node = Target(command.entity);
            const auto *parent = command.parent ? &Target(*command.parent) : nullptr;
            if (parent == node.parent)
            {
                return;
            }
            auto after = node.record;
            after.parent = parent ? std::optional(parent->record.id) : std::nullopt;
            if (command.policy == ReparentPolicy::KeepWorld)
            {
                // 约束覆盖实际层级子树. 无相机或定向灯时仍允许原有的几何 TRS 分解自由度.
                const bool preservePose = HasOrientedComponent(node);
                // 求解只读已提交的世界值. 计划只带走目标父级 ID 和求出的创作值,
                // 不保存节点指针, 也不提前改动现有父子关系.
                const auto local = RelativeLocal(node.world, parent ? &parent->world : nullptr, preservePose);
                if (!local)
                {
                    // orientation 累乘整条父链的缩放符号. 零轴可来自祖先, 其它逆解或拟合失败不能归因于零轴.
                    if (parent && parent->world.orientation == 0)
                    {
                        Reject(after.id, "parent", "The new parent has a zero scale axis in its hierarchy");
                    }
                    Reject(after.id, "parent", "World pose cannot be preserved with a local TRS");
                }
                after.properties.local = *local;
                // 计划与提交可以分开. 记录策略, 让首次提交及正反重放都按当时的父链检查精度和子树.
                m_Change.keepWorld = true;
            }
            Replace(node, std::move(after));
        }

        /// @brief 替换创作值. 移除 MeshRenderer 后同步清掉依附它的实例覆盖.
        void Prepare(const EditProperties &command)
        {
            const auto &node = Target(command.entity);
            auto after = node.record;
            after.properties = command.properties;
            if (!after.properties.castsShadow)
            {
                after.overrides.clear();
            }
            Replace(node, std::move(after));
        }

        /// @brief 按源槽替换稀疏记录, 空纹理和全空 Primitive 修改归并为清除覆盖.
        void Prepare(const EditOverride &command)
        {
            const auto &node = Target(command.entity);
            const auto *mesh = Mesh(node);
            if (!mesh || !FindPrimitive(*mesh, command.primitiveSlot) ||
                (command.value && command.value->primitiveSlot != command.primitiveSlot))
            {
                RejectPrimitiveOverride(node.record.id, command.primitiveSlot, "Unknown or mismatched Primitive slot");
            }
            auto after = node.record;
            auto found = std::ranges::lower_bound(after.overrides, command.primitiveSlot, {},
                                                  &PrimitiveOverride::primitiveSlot);
            const bool exists = found != after.overrides.end() && found->primitiveSlot == command.primitiveSlot;
            auto value = command.value;
            if (value)
            {
                for (auto &texture : value->textures)
                {
                    if (texture && *texture == TextureOverride{})
                    {
                        texture.reset();
                    }
                }
                if (value->material == MaterialOverride{} &&
                    std::ranges::none_of(value->textures, [](const auto &texture) { return texture.has_value(); }))
                {
                    value.reset();
                }
            }
            if (value)
            {
                if (exists)
                {
                    *found = std::move(*value);
                }
                else
                {
                    after.overrides.insert(found, std::move(*value));
                }
            }
            else if (exists)
            {
                after.overrides.erase(found);
            }
            Replace(node, std::move(after));
        }

        /// @brief 仅在环境请求变化时固定前后版本, 留待提交统一校验.
        void Prepare(const SetEnvironment &command)
        {
            if (command.value != m_State.environment)
            {
                m_Change.environment = EnvironmentChange{m_State.environment, command.value};
            }
        }

        /// @brief 记录实际介质变更, 由提交统一校验端点及版号.
        void Prepare(const SetHeightFog &command)
        {
            if (command.value != m_State.heightFog)
            {
                m_Change.heightFog = HeightFogChange{m_State.heightFog, command.value};
            }
        }

        const SceneState &m_State;
        std::uint64_t m_NextId;
        Change m_Change;
    };

    // 直接应用在同一次调用内完成计划和提交. 分开执行的编辑由 Replay 复查计划依赖.
    Scene::EditResult Scene::Apply(const Command &command)
    {
        auto planned = Plan(command);
        if (const auto *failure = std::get_if<Core::BoundedText>(&planned))
        {
            return *failure;
        }
        if (const auto error = m_State->Commit(std::get<Change>(planned)))
        {
            return *error;
        }
        return planned;
    }

    Scene::EditResult Scene::Plan(const Command &command) const
    {
        try
        {
            auto result = CommandPlan(*m_State).Build(command);
            if (std::holds_alternative<ReplaceModelGroup>(command))
            {
                if (const auto error = m_State->Validate(result))
                {
                    return *error;
                }
            }
            return result;
        }
        catch (const Core::BoundedText &error)
        {
            return error;
        }
    }

    std::optional<Core::BoundedText> Scene::Replay(const Change &change, bool undo)
    {
        if (change.scene != Id())
        {
            return Core::BoundedText("Scene history belongs to an expired scene");
        }
        // 核对本次将替换的创作记录. 重挂只改根记录, 父级和后代的派生值不在此快照中.
        const auto &expected = undo ? change.after : change.before;
        for (const auto &record : expected)
        {
            const auto *node = m_State->Find(record.id);
            if (!node || node->record != record)
            {
                return Core::BoundedText("Scene history no longer matches its target");
            }
        }
        if (!undo)
        {
            // 计划之后, 新父或其祖先可能变成不可逆. 子树自身也有零轴时, 世界值相等仍不能证明可逆.
            // 撤销直接恢复原记录, 原父级可以有零轴, 不需要为它重新求逆.
            if (change.keepWorld)
            {
                for (const auto &record : change.after)
                {
                    // 计划中的目标父级 ID 仍交给事务解析. 指定的父级已被删除时, Resolve 会报告缺失父级.
                    const auto *parent = record.parent ? m_State->Find(*record.parent) : nullptr;
                    if (parent && !CanInvertParent(parent->world))
                    {
                        return EntityError(record.id, "parent", "The new parent transform is no longer invertible");
                    }
                }
            }
            return m_State->Commit(change);
        }
        // 反向重放交换创作记录, 仍按原操作的约束检查换绑和重挂. 世界数据从反向候选重新计算.
        Change reversed{change.scene, change.after, change.before};
        reversed.modelRebind = change.modelRebind;
        reversed.keepWorld = change.keepWorld;
        if (change.environment)
        {
            // Commit 用 before 核对当前值. 交换两端后, 撤销与重做共用同一个校验和版本推进入口.
            reversed.environment = EnvironmentChange{change.environment->after, change.environment->before};
        }
        if (change.heightFog)
        {
            reversed.heightFog = HeightFogChange{change.heightFog->after, change.heightFog->before};
        }
        return m_State->Commit(reversed);
    }
}
