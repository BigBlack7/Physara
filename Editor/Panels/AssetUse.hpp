#pragma once

/// @file
/// @brief 工作区的项目来源选择和一次放置手势. 不持有场景记录, 不提交领域事务.

#include <array>

#include <Core/Jobs.hpp>

#include "Commands/PhysicalEdits.hpp"
#include "DirectoryView.hpp"
#include "Viewport/PlacementProbe.hpp"

namespace Physara::Editor::Detail
{
    /// @brief 本次编辑边界使用的来源和位置. 视口确认后不再从指针位置推算.
    struct PlaceModel
    {
        BrowserAsset source;
        std::array<double, 3> point{};
        std::uint64_t sample{}; ///< 本帧采用落点时复验. 原点和已经锁定的点无此要求.
        bool catalog = true;
    };

    /// @brief 宿主线程持有的单次资产交互. 只查目录和收集意图, 正式请求由会话受理.
    /// @note 每轮先 Begin, 各面板提交行和目标, 最后 Finish. 查询作业只保留项目读取器和路径的副本.
    class AssetUse final
    {
    public:
        /// @brief 布局开始时观察实际释放和点选事件, 不用批末光标代替原事件.
        void Begin(const WorkspaceState &state, WorkspaceFrame &frame);
        /// @brief 等所有目标提交位置后只交出一次确认. 弹层在固定层级打开.
        void Finish(const WorkspaceState &state, WorkspaceFrame &frame, const DirectoryView &assets);
        /// @brief 撤回未交付的手势和列表查询. 已交给会话的加载另按操作号取消.
        void Cancel() noexcept;
        /// @brief 从当前模型子目录或模型根开始文件选择, 不改变底区的导航和过滤.
        void ChooseModel(const WorkspaceState &state, const std::filesystem::path &folder);
        /// @brief 只选择底区的源 scene 选项. 查阅成功也不创建实例.
        void Inspect(const WorkspaceState &state, const BrowserAsset &source);
        /// @brief 用底区来源请求原点放置. 需要补选时保留本次来源, 等待新的明确选择.
        void Place(const WorkspaceState &state, WorkspaceFrame &frame, const BrowserAsset &source);
        /// @brief 将菜单确认的 EXR 送往当前文档的环境, 无需选中实体.
        void Environment(const WorkspaceState &state, WorkspaceFrame &frame, const BrowserAsset &source);
        /// @brief 紧跟目录行提交. 跨帧只保留原条目的值, 裁剪不会借用新行.
        bool Drag(const WorkspaceState &state, const BrowserEntry &entry, bool selected, unsigned epoch);
        /// @brief 紧跟槽或世界字段的标题调用. 只在当前实际矩形内接收释放.
        /// @pre 每轮为每个可见标题调用一次, 折叠时也要登记. 槽不接受新图像时用 rejection 给出原因.
        /// @note 释放点所指的字段须在相邻两帧保持可用, 身份和矩形不变. 无需先悬停一帧.
        void Field(WorkspaceFrame &frame, PhysicalResourceTarget target, std::optional<std::uint32_t> initialUv,
                   const char *label, const char *rejection, bool expanded, const std::filesystem::path *source,
                   Asset::AssetId asset, Asset::ContentRevision revision);
        [[nodiscard]] bool Busy() const noexcept { return m_Mode != Mode::Idle; }
        [[nodiscard]] bool Dragging() const noexcept { return m_Mode == Mode::Drag; }
        /// @brief 点选由宿主事件定位. 在 ImGui 消费按下前就要排除底层控件.
        [[nodiscard]] bool Aiming() const noexcept { return m_Mode == Mode::Aim; }

    private:
        // Drag 和 Aim 分别以松开和按下定位. Waiting 固定事件坐标等待回读,
        // Origin 只征求另放原点的确认. Scenes 可单独查阅, 也可接续已确认的放置.
        enum class Mode { Idle, Drag, Choose, Scenes, Aim, Waiting, Origin };
        struct Query
        {
            std::uint64_t number;
            Asset::PreviewReader reader;
            std::filesystem::path path;
        };
        struct Result
        {
            std::uint64_t number;
            Asset::SceneListResult list;
        };
        using Jobs = Core::JobQueue<Query, Result>;

        void Start(Mode mode, Scene::SceneId scene);
        void ReadScenes(const WorkspaceState &state, BrowserAsset source, bool inspect);
        void ConfirmModel(const WorkspaceState &state, WorkspaceFrame &frame, PlaceModel model);
        void DrawChooser(const WorkspaceState &state, WorkspaceFrame &frame);
        void DrawScenes(WorkspaceFrame &frame);
        void Aim(const WorkspaceState &state, WorkspaceFrame &frame);
        void Deliver(WorkspaceFrame &frame, const BrowserAsset &source, const PhysicalResourceIntent &target);
        void StopQuery() noexcept;

        Mode m_Mode{};
        Scene::SceneId m_Document;
        DirectoryView m_Chooser;
        std::optional<PhysicalResourceIntent> m_Target; ///< 选择器打开时固定的槽或世界, 每轮由原字段续认.
        std::optional<PhysicalResourceIntent> m_Drop; ///< 本轮实际命中的可接收字段, 下轮布局前清空.
        // 每帧只展示一个 Primitive 或 World. 前者按槽索引, 最后一项留给文档的环境字段.
        struct FieldSite
        {
            PhysicalResourceTarget target;
            Asset::AssetId asset;
            Asset::ContentRevision revision;
            std::array<float, 4> rect;
            int frame{};
            bool allowed{};
        };
        std::array<FieldSite, Scene::MaterialSlotCount + 1> m_Sites{};
        std::optional<Platform::LogicalPoint> m_Locked, m_Released; ///< 跨帧等待点和本批释放点, 均为窗口逻辑坐标.
        std::optional<PlaceModel> m_Model;
        std::optional<BrowserAsset> m_Source;
        std::optional<Scene::EntityHandle> m_DragSelection;
        Asset::AssetId m_Registration;
        Asset::RequestId m_Request;
        unsigned m_Epoch{};
        bool m_Open{}, m_Seen{}, m_Inspect{}, m_AimNext{}, m_HasPopup{};
        bool m_CancelledDrag{};
        bool m_FromBrowser{}, m_ListChoice{};
        Asset::AssetId m_FieldAsset;
        Asset::ContentRevision m_FieldRevision;
        std::string m_Message;
        std::unique_ptr<Jobs> m_Jobs;
        Jobs::Id m_Job;
        std::uint64_t m_Query{};
        Asset::SceneListResult m_List;
    };
}
