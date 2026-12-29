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

    /// @brief 保存世界页上一次观察到的目标身份, 不持有环境图像. 各组只在自身资格变化时退役.
    struct WorldInput
    {
        /// @brief 每次场景写入或重放后及布局前调用, 捕获两次布局间已恢复的中间失效.
        void Observe(const Scene::Scene &scene) noexcept;

        /// 控件 ID 的分组代号. source 隔离已安装环境的设置, 路径框始终随 Scene.
        /// roles 在 source 内隔离用途开关, medium 独立跟踪介质的添加和移除.
        unsigned source{}, roles{}, medium{};

    private:
        Asset::AssetId m_Asset{};
        Asset::ContentRevision m_Revision{};
        bool m_Lighting{}, m_Sky{}, m_Medium{};
    };

    /// @brief 世界页读取当前 Scene, 无选择也可用. medium 为真时只画雾介质, 否则画环境及其来源状态.
    /// @note 在本轮布局内借用 scene 和 resource. 确认的路径随 frame 交给会话, 此处不启动加载.
    /// 只读状态仍展示来源结果. 会话按操作号取消, 发布时复核原目标和资产请求.
    void DrawWorld(const Scene::Scene &scene, const PhysicalResourceStatus &resource,
                   const WorldInput &input, bool medium, bool allowEdits, WorkspaceFrame &frame);

    /// @brief 对象页和诊断的选择页共享同一份按源槽核对的参绘结果.
    /// @pre target 由同一场景的实体句柄, 固定模型版本和源 Primitive 编号组成. 只在绘制期间借用.
    /// @note 诊断颜色可能已替换视口. 上次普通受光的参绘结果只描述它自己的提交.
    void DrawMaterialDelivery(const Scene::Scene &scene, const Renderer::View &view,
                              const Renderer::RenderedMaterialTarget &target);

    /// @brief 对象页按选择编辑局部属性. 材质槽只在当前实体的源网格上展开.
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
