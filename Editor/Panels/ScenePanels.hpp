#pragma once

/// @file
/// @brief 层级面板缓存只读树投影与临时输入, Inspector 只保留活动旋转草稿.
/// 选择, 字段手势, 相机引用和物理参数在会话编辑边界提交, 面板不保存第二份 View 配置.

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "Commands/HierarchyEdit.hpp"

namespace Physara::Editor::Detail
{
    struct WorkspaceFrame;
    struct WorkspaceState;

    /// @brief 只拥有层级展示投影和面板草稿, 不拥有可写 Scene 或编辑历史.
    /// @note 在当前 ImGui 帧同步借用领域数据, 返回的意图由 Session 封存后应用.
    class ScenePanels final
    {
    public:
        /// @brief 交付当前文档的查找与结构编辑意图. 仅返回层级的删除激活, 由共享动作入口消费.
        [[nodiscard]] bool DrawHierarchy(const WorkspaceState &state, WorkspaceFrame &frame, const char *deleteReason);
        /// @brief 隐藏或失焦时丢弃临时编辑. 仍保留该文档的检索和展开偏好.
        void CancelHierarchyInput() noexcept;
        /// @brief 显式重选也终止旧勾选框的激活. 同一按下新建的行拖动仍可继续.
        void CancelVisibilityInput() noexcept { m_Visibility.reset(); }
        /// @brief 每次显隐变更生效后复核被按住的字段. 其它实体的显隐不影响本次操作.
        void ObserveVisibility(const Scene::Scene &scene) noexcept;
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
            bool matches{}; ///< 名称或稳定 ID 直接匹配.
            bool included{}; ///< 匹配项及通往匹配项的祖先.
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

        /// @brief 为一组控件压入 Scene 代, 槽位和实体代. 必须在同一窗口内用 PopEntityId 配对.
        static void PushEntityId(Scene::EntityHandle id);
        static void PopEntityId();

        /// @brief 文档身份或版本变化时重建节点, 使旧行索引和对应深度失效.
        void RefreshHierarchy(const Scene::Scene &scene);
        /// @brief 依当前展开状态一起重算行序与最大深度. 单独改变字号或栏宽时可复用这份投影.
        void RebuildVisibleRows();
        /// @brief 展开目标通往根的路径. 只标记投影待重建, 滚动留给目标行定位.
        void Reveal(Scene::EntityHandle target);
        /// @brief 区分同一行上的展开, 选中及拖放. 行索引仅在当前投影内有效.
        void DrawRow(const WorkspaceState &state, WorkspaceFrame &frame, const Row &row, float indent, bool reveal,
                     bool editable);
        /// @brief 按等高行裁剪. reveal 只在本轮额外提交选中行, 不改变其它行的展开偏好.
        void DrawRows(const WorkspaceState &state, WorkspaceFrame &frame, bool reveal, bool editable);
        /// @brief 拖动时提供根级落点. 平时仅显式点击定位返回 true, 空选择不能请求定位.
        [[nodiscard]] bool DrawLocation(const Scene::EntityRecord *record, WorkspaceFrame &frame);
        /// @brief 收集选择操作, 定位时清空查询并设置 reveal. 返回值仅用于派发共享删除动作.
        [[nodiscard]] bool DrawActions(const WorkspaceState &state, WorkspaceFrame &frame, const char *deleteReason,
                                       bool editable, bool &reveal);
        /// @brief 在所选实体的控件作用域内编辑名称. 取消或原名变化时不提交草稿.
        void DrawRename(const Scene::EntityRecord &record, WorkspaceFrame &frame);

        std::string m_Query; ///< 仅作用于本次文档的原始名称和 ID.
        std::optional<RenameEntity> m_Rename;
        std::optional<SetEntityVisibility> m_Visibility; ///< 勾选框激活时的目标与原值, 只跨越同一次持续按住.
        std::optional<MoveEntity> m_Drag; ///< 从源行按下到放下, 不跨越文档变更.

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
