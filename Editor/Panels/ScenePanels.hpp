#pragma once

/// @file
/// @brief 层级面板缓存只读树投影, Inspector 只保留活动旋转草稿.
/// 选择, 字段手势, 相机引用和物理参数在会话编辑边界提交, 面板不保存第二份 View 配置.

#include <array>
#include <cstddef>
#include <optional>
#include <vector>

#include "Commands/EditHistory.hpp"

namespace Physara::Editor::Detail
{
    struct WorkspaceFrame;
    class EditorIcons;

    /// @brief 只拥有层级展示投影和旋转输入草稿, 不拥有可写 Scene 或编辑历史.
    /// @note 在当前 ImGui 帧同步借用领域数据, 返回的意图由 Session 封存后应用.
    class ScenePanels final
    {
    public:
        /// @brief 显示活动文档的可见层级行, 按存活实体身份生成选择意图.
        /// @param icons 本轮借用的图集, 可为空. 灯标记按实体当前组件判断, 不参与展开或身份计算.
        void DrawHierarchy(const Scene::Scene *scene, const std::optional<Scene::EntityHandle> &selection,
                           bool allowActions, WorkspaceFrame &frame, EditorIcons *icons);
        /// @brief 同步借用所选实体并生成局部 TRS 手势, 不保留 Scene 记录.
        /// @note 平移使用米, 旋转控件使用 XYZ 欧拉角的度数, 提交为 xyzw 单位四元数.
        /// 非有限数和传播失败由 Scene 拒绝, 后续展示重新读取已接受值.
        void DrawInspector(const Scene::Scene *scene, const std::optional<Scene::EntityHandle> &selection,
                           bool allowEdits, WorkspaceFrame &frame);
        /// @brief 枚举相机来源, 读取 View 镜头及曝光. 选择提交稳定 ID, 物理控件提交领域字段值.
        /// 长度输入将 mm 转为 m; Enter 的净变化才形成离散意图, allowEdits 为 false 时只读.
        void DrawCamera(const Scene::Scene *scene, const Renderer::View &view, bool allowEdits, WorkspaceFrame &frame);
        /// @brief Inspector 读取主 View 的四个曝光字段及最近场景曝光, 复用 View Settings 的字段事务.
        static void DrawExposure(const Scene::Scene *scene, const Renderer::View &view, bool allowEdits,
                                 WorkspaceFrame &frame);
        void EndRotationInput() noexcept { m_Rotation.reset(); }

    private:
        /// @brief revision 驱动的展示节点. children 仅索引同一批 m_Nodes, 不作为领域层级的写入口.
        struct Node
        {
            Scene::EntityHandle handle;
            Scene::EntityId id;
            std::string name;
            std::vector<std::size_t> children;
            bool expanded = true;
            std::optional<std::size_t> parent; ///< 仅在选择变化时回溯, 不修改 Scene 层级.
        };

        /// @brief 展开投影中的一行. node 索引当前 m_Nodes, depth 从根的 0 起算, 与屏幕缩进无关.
        struct Row
        {
            std::size_t node;
            std::size_t depth;
        };

        /// @brief 仅在旋转控件活跃时保存度数, 避免四元数往返转换导致欧拉分支跳变.
        struct RotationDraft
        {
            Scene::EntityHandle entity;
            std::array<double, 3> angles;
        };

        /// @brief 文档身份或版本变化时重建节点, 使旧行索引和对应深度失效.
        void RefreshHierarchy(const Scene::Scene &scene);
        /// @brief 依当前展开状态一起重算行序与最大深度. 单独改变字号或栏宽时可复用这份投影.
        void RebuildVisibleRows();

        Scene::SceneId m_Scene;
        std::uint64_t m_Revision{};
        std::vector<Node> m_Nodes;
        std::vector<std::size_t> m_Roots;
        std::vector<Row> m_Rows;
        std::size_t m_MaxDepth{}; ///< 本次展开行的最大深度, 用于按栏宽分配统一缩进步长.
        bool m_RowsDirty = false;
        /// 上次绘制层级时看到的运行期身份, 仅用于一次定位. 当前选择仍由会话持有.
        std::optional<Scene::EntityHandle> m_ShownSelection;
        std::optional<RotationDraft> m_Rotation;
    };
}
