#include "HierarchyEdit.hpp"

#include <numbers>
#include <utility>

/// @file
/// @brief 把层级操作还原为当前 Scene 能一次提交的命令. 不从树行推导实体或世界变换.

namespace Physara::Editor::Detail
{
    // 普通实体从根级建立. 相机复制导航镜头和位姿, 不引用当前正在取景的场景相机.
    static Scene::CreateEntity NewRoot(EntityKind kind, const Renderer::View &view)
    {
        Scene::CreateEntity create;
        auto &value = create.properties;
        if (kind == EntityKind::Group)
        {
            value.name = "Empty Group";
        }
        else if (kind == EntityKind::Camera)
        {
            value.name = "Camera";
            static_cast<Scene::Pose &>(value.local) = view.DocumentRequests().cameraPose;
            value.camera = view.NavigationCameraProjection();
        }
        else
        {
            auto &light = value.light.emplace();
            if (kind == EntityKind::Directional)
            {
                value.name = "Directional Light";
                light.type = Asset::ModelLightKind::Directional;
            }
            else
            {
                value.local.translation[2] = 2;
                value.name = kind == EntityKind::Point ? "Point Light" : "Spot Light";
                light.type = kind == EntityKind::Point ? Asset::ModelLightKind::Point : Asset::ModelLightKind::Spot;
                if (kind == EntityKind::Spot)
                {
                    light.outerConeAngle = std::numbers::pi / 4;
                }
            }
        }
        return create;
    }

    std::variant<Scene::Command, Core::BoundedText> HierarchyCommand(const HierarchyEdit &edit,
        const Scene::Scene &scene, const Renderer::View &view, std::optional<Scene::EntityHandle> selection)
    {
        if (const auto *add = std::get_if<AddEntity>(&edit))
        {
            if (add->scene != scene.Id())
            {
                return Core::BoundedText("The scene changed. Add the entity again.");
            }
            return Scene::Command{NewRoot(add->kind, view)};
        }
        const auto current = selection ? scene.Get(*selection) : std::nullopt;
        if (!current)
        {
            return Core::BoundedText("The hierarchy selection is no longer available");
        }
        if (const auto *move = std::get_if<MoveEntity>(&edit))
        {
            if (move->entity != selection || move->revision != scene.Versions().document ||
                (move->parent && !scene.Get(*move->parent)))
            {
                return Core::BoundedText("The hierarchy changed. Drag the entity again.");
            }
            if (move->parent && scene.ContainsInHierarchy(move->entity, *move->parent))
            {
                return Core::BoundedText("Cannot parent an entity to itself or a descendant");
            }
            return Scene::Command{Scene::Reparent{move->entity, move->parent, Scene::ReparentPolicy::KeepWorld}};
        }

        // Scene 接收整组属性. 从此刻的记录复制, 才能保留本批已完成的局部变换和其它独立字段.
        auto properties = current->record.properties;
        if (const auto *rename = std::get_if<RenameEntity>(&edit))
        {
            if (rename->entity != selection || rename->original != properties.name)
            {
                return Core::BoundedText("The rename target changed. Edit the current name instead.");
            }
            if (rename->name.find_first_of("\r\n\0", 0, 3) != std::string::npos)
            {
                return Core::BoundedText("Use a single line without embedded nulls");
            }
            properties.name = rename->name;
        }
        else
        {
            const auto &toggle = std::get<SetEntityVisibility>(edit);
            if (toggle.entity != selection)
            {
                return Core::BoundedText("The visibility target changed. Check the current selection.");
            }
            if (toggle.conflicted || properties.visible != toggle.original)
            {
                return Core::BoundedText("Visibility changed. Check the current value and try again.");
            }
            properties.visible = !toggle.original;
        }
        return Scene::Command{Scene::EditProperties{*selection, std::move(properties)}};
    }
}
