#pragma once

/// @file
/// @brief Assets 与文件选择器的目录视图. 共用只读目录, 分别保留导航, 查询和键鼠激活状态.

#include <array>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "ImGui/AssetThumbnails.hpp"
#include "PanelUi.hpp"
#include "Session/AssetBrowser.hpp"

namespace Physara::Editor::Detail
{
    struct WorkspaceState;
    struct WorkspaceFrame;

    /// @brief 仅在本轮布局内保存命中的一行. 在所有预览需求收集后和纹理交接前显示.
    struct DirectoryHint
    {
        std::string path;
        PreviewDisplay preview;

        /// @brief 用命中行的显示路径和同一布局的最终需求生成提示. 空路径表示本轮没有命中.
        /// @note 路径由提示持有, 复制 preview 不延长其中状态文本的借用期.
        void Show(const WorkspaceFrame &frame) const;
    };

    /// @brief 打开路径只来自当前结果. 文件夹改变导航, 普通资产按原有意图交给会话.
    class DirectoryView final
    {
    public:
        /// @brief 重置为独立的场景选择器. 只取 Assets 当前的场景子目录, 首次绑定索引时再核实.
        void StartChooser(const std::filesystem::path &directory);
        /// @brief 资产选择器独占分类根和本次选择, 不借用底区已选来源.
        void StartAssetChooser(Asset::CatalogKind kind, const std::filesystem::path &directory);
        /// @brief 从当前结果重查本窗口所选文件. 返回值只借到索引替换或视图重置前.
        [[nodiscard]] const BrowserEntry *Chosen() const;
        /// @brief 本轮是否提交过目录布局. 行被滚动裁掉时仍可核对来源.
        [[nodiscard]] bool Current() const noexcept;
        /// @brief 清除筛选, 在下次有索引的布局中定位一次项目资产. 不替会话修改选择或申请加载.
        void Locate(const BrowserAsset &source);
        /// @brief 撤销跨帧按下和双击记录, 保留当前目录, 查询和文件选择.
        void Interrupt() noexcept;
        /// @brief 供条目和详情控件隔离旧手势. 同一份目录在失焦期间也可能连续换代.
        [[nodiscard]] unsigned Epoch() const noexcept { return m_Epoch; }
        [[nodiscard]] const std::filesystem::path &Directory() const noexcept { return m_Directory; }
        /// @brief 收集浏览意图. 文件被激活时按值交回 UTF-8 项目相对路径, 由调用方区分打开和指派.
        /// @pre 在 ImGui 帧内调用, state 提供同一项目的场景, 资产服务和浏览器.
        /// @param height 可用逻辑高度. 非正时仍更新结果供详情核对, 不绘制条目或申请预览.
        /// @param canOpen 打开资格, 与能否在目录中选择文件分开判断.
        /// @param deferred 如后续还有大图需求, 由调用方在完成收集后显示提示. 缺省在目录绘制结束时显示.
        [[nodiscard]] std::optional<std::string> Draw(const WorkspaceState &state, WorkspaceFrame &frame,
            float height, bool canOpen, DirectoryHint *deferred = nullptr);
        /// @brief 仅在当前结果中查询场景选择或指定资产. 滚动裁剪不改变结果成员.
        /// @note 返回指针借用当前索引, 换代或重置后失效. 过滤或导航后须重新查询资格.
        [[nodiscard]] const BrowserEntry *SelectedScene() const;
        [[nodiscard]] const BrowserEntry *Visible(const BrowserAsset &target) const;
        /// @brief 封存后在同一 UI 帧检查资产动作. 目录的刷新和取消无需已有条目.
        /// @note 取消模型采用只核对在途计划. 确认或准备重新实例化还需要本轮能定位到原来源.
        /// @pre 会话已核实输入资格和文档身份. 实际登记及候选阶段由各自的持有者检查.
        [[nodiscard]] bool Accepts(const AssetBrowser &browser, const AssetBrowserIntent &intent) const;

    private:
        void Navigate(const std::filesystem::path &path);
        void Bind(const AssetBrowser &browser, const Asset::CatalogSnapshot *snapshot);
        void Filter();
        void Toolbar(const WorkspaceState &state, WorkspaceFrame &frame);
        void Tree(const WorkspaceState &state);
        void Breadcrumbs(float width);
        void Entries(const WorkspaceState &state, WorkspaceFrame &frame, bool canOpen, DirectoryHint &hint);
        void Item(const WorkspaceState &state, WorkspaceFrame &frame, const BrowserEntry &entry,
                  float width, float height, bool canOpen, DirectoryHint &hint);

        std::filesystem::path m_Directory;
        bool m_Chooser{};
        std::filesystem::path m_Root{"Assets"};
        std::optional<Asset::CatalogKind> m_Category;
        bool m_Tree = true;
        bool m_Grid{};
        float m_Zoom = 7.f; ///< 网格预览边长, 以当前字号为单位.
        int m_Type{};
        std::array<char, 256> m_Query{};
        std::shared_ptr<const BrowserIndex> m_Index;
        std::vector<std::size_t> m_Results; ///< 本轮结果顺序, 每项是 m_Index->items 的下标.
        std::optional<BrowserAsset> m_Locate;
        std::optional<std::filesystem::path> m_Enter; ///< 遍历结束后再进入的目录.
        std::optional<std::filesystem::path> m_Scene; ///< 底区的场景或选择器内的文件, 与会话的资产选择分开保存.
        std::optional<std::string> m_Opened; ///< 本次 Draw 返回时取走, 保留完整路径.
        std::string m_Notice;
        // Assets 和选择器各自跟踪工具栏. 请求号只在所属项目内有效, 非扫描状态用零号表示刷新入口.
        Scene::SceneId m_ScanDocument;
        Asset::RequestId m_ScanRequest;
        PanelUi::ActivationBoundary m_ScanInput;
        bool m_Dirty = true;
        bool m_Scroll = true;
        bool m_RevealTree = true;
        std::size_t m_First{}; ///< 上次布局首行的起点, 按 m_Results 中的位置计.
        std::size_t m_Reveal{}; ///< 待滚入的结果位置, 列数确定后换算成行.
        int m_Columns{};
        int m_LastFrame{};
        unsigned m_Epoch{};
        unsigned m_Clicked{};
        unsigned m_Pressed{};
        bool m_Double{};
        bool m_OpenPress{}; ///< 不让禁用期间的第一次按下参与后来的双击.
    };
}
