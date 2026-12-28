#pragma once

/// @file
/// @brief 用活动场景及资源请求快照构建物理 Inspector. 控件只向本轮追加领域意图.

#include "Commands/PhysicalEdits.hpp"

namespace Physara::Editor
{
    struct FrameStatistics;
}

namespace Physara::Editor::Detail
{
    class ObjectFields;
    struct WorkspaceFrame;

    /// @brief 环境和来源状态在无实体选择时也可用. 材质槽只在当前实体的源网格上展开.
    /// view 可为空. 提供时按实例, 固定模型版本和 Primitive 核对实际参绘角色及跳过原因.
    /// 同时提供 statistics 时, 可见的灯检查区登记所选实体, 用当轮 viewport 核对准备并保留历史票据.
    /// @param fields 属于当前工作区, 跨帧保存对象输入. 隐藏 Inspector 时由工作区调用 Cancel.
    /// @param allowEdits 为假时只展示当前值, 同时结束对象区尚未确认的输入.
    /// @param viewport 未取得图像区域时为空, 此时同一目标的旧票据仍可作为历史显示.
    /// @note 调用期间借用 Scene 和资源状态. 确认的字段和路径随 frame 返回, 由会话封存布局后应用.
    void DrawPhysicalInspector(const Scene::Scene &scene, std::optional<Scene::EntityHandle> selected,
                               const PhysicalResourceStatus &resource, bool allowEdits, WorkspaceFrame &frame,
                               ObjectFields &fields,
                               const Renderer::View *view, const FrameStatistics *statistics,
                               const std::optional<Renderer::ViewportRequest> &viewport);
}
