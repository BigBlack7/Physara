#pragma once

/// @file
/// @brief Scene 实现中的 ECS 实体及事务共享入口. EnTT 类型由此文件隔离.
/// 命令计划借用活动节点. 提交先准备记录和关系, 算出世界数据后才共同发布并推进版本.

#include "Scene.hpp"

#include <map>
#include <utility>

#include <entt/entt.hpp>

namespace Physara::Scene
{
    /// @brief 地址稳定的 ECS 组件. 关系只借用同一 registry 中仍存在的节点.
    struct SceneNode
    {
        static constexpr bool in_place_delete = true; ///< EnTT 组件删除协议, 保证其他节点地址稳定.

        entt::entity native;
        EntityHandle handle;
        EntityRecord record;
        SceneNode *parent{}; ///< 创作层级, 与 instance 来源关系分别维护.
        std::vector<SceneNode *> children;
        // instance 指向源节点所属的模型实例根. 改父级不转移来源.
        SceneNode *instance{};
        std::vector<SceneNode *> sourceNodes; ///< 实例根的反向来源索引, 覆盖已移出其层级的节点.
        const Asset::ModelNode *sourceNode{};
        WorldState world;
        // 保存各自最近一次变更的内容代. 覆盖版本与 record.overrides 按同一源槽顺序发布.
        std::uint64_t transformRevision{};
        std::uint64_t lightRevision{};
        std::vector<std::uint64_t> overrideRevisions;

        SceneNode(entt::entity native, EntityHandle handle, EntityId id);
        /// @brief 借用实例根或自身持有的模型版本. 无模型时返回空, 编辑后须从当前节点重新取得.
        [[nodiscard]] const Asset::ModelVersion *Model() const noexcept;
        /// @brief 记录和世界值均借自当前状态, 不能跨场景编辑保存这一视图.
        [[nodiscard]] EntityView Read() const noexcept;
    };

    /// @brief Scene 的唯一可写存储. ID 索引和 ECS 组件在一次提交中更新, 世界数据由创作值派生.
    struct SceneState
    {
        SceneState(SceneId id, std::string prefix) : id(id), generatedPrefix(std::move(prefix)) {}
        SceneId id;
        std::string generatedPrefix;
        Revisions revisions;
        std::optional<SceneEnvironment> environment;
        std::optional<HeightFogMedium> heightFog;
        std::uint64_t lastGeneration{};
        std::uint64_t lastEntityId{};
        // 明细只覆盖上次分发之后的事务. 结构换代清除旧键, 由各槽在安全复用时重建.
        std::uint64_t deliveredRenderContent{};
        std::set<RenderChange> renderChanges;
        entt::registry registry;
        std::map<EntityId, SceneNode *, std::less<>> entities;

        [[nodiscard]] SceneNode *Find(std::string_view entityId) const noexcept;
        /// @brief 先核对 Scene 与 ECS 槽存活, 再比较独立的非回绕 generation, 拒绝删除前的 handle.
        [[nodiscard]] const SceneNode *Find(EntityHandle handle) const noexcept;

        /// @brief 预检变更集和受影响的世界数据, 将关系和记录与版号一同提交.
        /// @return 成功时返回空. 拒绝或取消时返回原因, 活动层级和版本保持不变.
        [[nodiscard]] std::optional<Core::BoundedText> Commit(const Change &change, std::stop_token stop = {});

        /// @brief 预检异步准备所需的变更, 临时节点在返回前释放, 活动记录和代保持有效.
        /// @note 校验使用与提交相同的层级, 绑定和世界范围检查.
        /// @param conflict 由 Scene::Plan 预置为 None 或传空指针. 只在本次预检中借用.
        [[nodiscard]] std::optional<Core::BoundedText> Validate(const Change &change, ModelConflict *conflict);
    };

    /// @brief 领域输入的值域检查, 只返回是否合法, 不修正调用者的创作值.
    [[nodiscard]] bool ValidLocal(const LocalTransform &value) noexcept;
    /// @brief 以实体和字段补齐定位并抛出有界错误, 由事务入口统一转为失败值.
    [[noreturn]] void Reject(std::string_view id, std::string_view field, std::string_view reason);
    /// @brief 定位到固定模型的源 Primitive, 保留该覆盖字段或纹理槽的拒绝原因.
    [[noreturn]] void RejectPrimitiveOverride(std::string_view id, std::uint32_t slot, std::string_view reason);
    /// @brief 检查支持的投影参数, 包括透视相机的可空远面.
    [[nodiscard]] bool ValidCamera(const Camera &camera) noexcept;
    /// @brief 检查灯的线性色值, 光度, 米制范围和锥角. 合法时返回空指针, 失败正文为静态字符串.
    [[nodiscard]] const char *LightError(const Light &light) noexcept;
    /// @brief 候选文档与编辑共用的环境源及创作字段校验.
    [[nodiscard]] std::optional<Core::BoundedText> CheckEnvironment(const SceneEnvironment &environment) noexcept;
    /// @brief 候选文档与编辑共用的介质值域, 失败信息包含 v1 字段名.
    [[nodiscard]] const char *HeightFogError(const HeightFogMedium &medium) noexcept;
    /// @brief 将已导入的矩阵或 TRS 转为 Scene local. 无法表示为有限 TRS 时返回空.
    [[nodiscard]] std::optional<LocalTransform> ImportLocal(const Asset::ModelTransform &value) noexcept;
    /// @brief 原点, 单位基列和图元位移按世界坐标分量分别使用这个绝对上限, 不随图元尺寸变化.
    /// @note 仅用于 KeepWorld. 事务据此筛查两侧父链的平移量级, 再按组件和三角形的实际尺度收紧限值.
    inline constexpr double WorldToleranceMeters = 1.e-8;
    /// @brief 用求解时的条件复查新父级当前的世界基列能否求逆. 正向重放保留已记录的局部解.
    [[nodiscard]] bool CanInvertParent(const WorldState &parent) noexcept;
    /// @brief 以重挂根和新父级的已提交世界值反解局部 TRS. parent 为空表示改挂到根级.
    /// @param preservePose 子树有相机或定向光源时为真, 分解几何矩阵还需服从刚体朝向.
    /// @note 仅在求解期间借用世界值. 返回的候选自持局部 TRS, 历史重放直接使用记录中的值.
    /// @return 新父级无法求逆或未得到候选时返回空. 事务仍须排除环, 检查精度并按实际父链校验整棵子树.
    [[nodiscard]] std::optional<LocalTransform> RelativeLocal(const WorldState &world, const WorldState *parent,
                                                              bool preservePose) noexcept;
    /// @brief 换算世界增量并检验固定字段下能否表示, 保留初始轴符号和指定的刚体朝向.
    [[nodiscard]] LocalTransformResult SolveLocalDelta(const LocalTransform &start, const WorldState *parent,
        const WorldTransformDelta &delta, bool preservePose) noexcept;
    /// @brief 合成世界矩阵, 刚体位姿, 绕序及可选网格范围. 矩阵或包围盒超出表示范围时返回空.
    /// @note 空父级按单位变换处理. 传入空网格只跳过范围计算.
    [[nodiscard]] std::optional<WorldState> ComputeWorld(const LocalTransform &local, const WorldState *parent,
                                                         const Asset::ModelMesh *mesh);

    /// @brief 源 Primitive 槽在导入时保持连续, 越界返回空, 不以材质或顶点下标定位.
    [[nodiscard]] const Asset::ModelPrimitive *FindPrimitive(const Asset::ModelMesh &mesh,
                                                              std::uint32_t slot) noexcept;
    /// @brief 按固定源叠加语义检查材质值, 纹理用途和 UV, 返回首个拒绝原因.
    /// @param previous 同一固定模型及 Primitive 的已提交覆盖, 用于复用输入相同的切线校验.
    /// @param rebind 仅换绑时非空, 同时启用普通法线槽复查. 切线生成超出预算时清除覆盖冲突分类.
    [[nodiscard]] std::optional<Core::BoundedText> ValidateOverride(const Asset::ModelRecord &model,
                                                                    const Asset::ModelPrimitive &primitive,
                                                                    const PrimitiveOverride &value,
                                                                    const PrimitiveOverride *previous,
                                                                    ModelConflict *rebind);
}
