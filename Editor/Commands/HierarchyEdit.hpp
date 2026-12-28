#pragma once

/// @file
/// @brief 层级面板封存的单次操作. 身份和原字段按值跨过 UI 边界, 不持有场景借用.

#include <cstdint>
#include <optional>
#include <string>
#include <variant>

#include <Core/Error.hpp>
#include <Renderer/View.hpp>
#include <Scene/Scene.hpp>

namespace Physara::Editor::Detail
{
    enum class EntityKind
    {
        Group,
        Camera,
        Directional,
        Point,
        Spot
    };

    /// @brief 只绑定发起操作的 Scene. 新实体建在根级, 不从当前选择继承父级或来源.
    struct AddEntity
    {
        Scene::SceneId scene;
        EntityKind kind;
    };

    /// @brief original 是开始改名时的原文, name 是确认的单行 UTF-8 草稿. 两者都允许为空.
    struct RenameEntity
    {
        Scene::EntityHandle entity;
        std::string original;
        std::string name;
    };

    /// @brief 请求翻转本地显隐. original 取自控件激活时的实体记录, 确认时仍以该值为起点.
    struct SetEntityVisibility
    {
        Scene::EntityHandle entity;
        bool original;
        bool conflicted{}; ///< 激活期间同一实体的显隐已被其他事务写入, 即使后来恢复原值也不沿用旧操作.
    };

    /// @brief revision 取自按下源行时的文档版本, 覆盖父链和局部变换. 任一文档编辑都会使旧拖动失效.
    /// @note 封存的意图中 parent 为空只表示明确放到根级. 无落点时不交出意图.
    struct MoveEntity
    {
        Scene::EntityHandle entity;
        std::optional<Scene::EntityHandle> parent;
        std::uint64_t revision;
    };

    using HierarchyEdit = std::variant<AddEntity, RenameEntity, SetEntityVisibility, MoveEntity>;

    /// @brief 在当前选择及活动文档内解释层级意图. 属性意图只覆盖对应字段.
    /// @pre scene 和 view 属于同一活动文档. 会话负责检查冻结与手势占用.
    /// @return 独立命令或拒因, 不写入领域状态. 改父级的变换求解与最终校验由 Scene 执行.
    [[nodiscard]] std::variant<Scene::Command, Core::BoundedText>
        HierarchyCommand(const HierarchyEdit &edit, const Scene::Scene &scene, const Renderer::View &view,
                         std::optional<Scene::EntityHandle> selection);
}
