#pragma once

/// @file
/// @brief 以同一主路的当前准备和最近受光查询解释阴影. 只收集可见行的下一轮明细需求.

#include <cstddef>
#include <optional>

#include <Renderer/View.hpp>

namespace Physara::Editor
{
    struct FrameStatistics;
}

namespace Physara::Editor::Detail
{
    struct WorkspaceFrame;
    struct WorkspaceState;

    /// @brief 读取已发布的单灯明细, 同时登记下一轮需求. 无画布请求时不能确认当前计划.
    /// @pre 在对象页可见的回执区内调用. light 是 scene 中仍带灯组件的选中实体.
    /// @note 只在调用期间借用统计和场景, frame 只带回灯的运行期身份.
    void DrawSelectedLight(const Scene::Scene &scene, Scene::EntityHandle light, const Renderer::View &view,
                           const FrameStatistics &statistics, WorkspaceFrame &frame,
                           const std::optional<Renderer::ViewportRequest> &request);

    /// @brief 逐页展示场景灯光, 分别登记可见的总额和行需求. 缺少统计时只说明不可用.
    /// @pre 在 Render 的阴影组内每轮调用一次, state 提供当前 Scene 和主 View.
    /// @param page 从零开始的页码. 翻页在下次绘制时生效, 不改变选择和诊断目标.
    void DrawShadowInspection(const WorkspaceState &state, const std::optional<Renderer::ViewportRequest> &request,
                              WorkspaceFrame &frame, std::size_t &page);
}
