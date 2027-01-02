#pragma once

/// @file
/// @brief 截图菜单及工作区详情与 Runtime 之间的值意图及只读状态. 不包含图形对象或作业句柄.

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include <Core/Error.hpp>
#include <Presentation.hpp>
#include <Renderer/View.hpp>
#include <Scene/Scene.hpp>

namespace Physara::Editor
{
    /// @brief 依次对应雾前有效渲染矩形, 干净显示画布和 UI 合成后的客户区. 顺序也是每来源故障表的索引.
    enum class ScreenshotSource : std::uint8_t { SceneHdr, ViewOutput, FrameOutput };
    /// @brief Queued 尚待取源, Pending 等待复制完成, Writing 覆盖编码与写盘.
    /// @note Cancelling 仍占槽. 失败前缀也可在 Failed 状态等待退休, 终态以进入结果列表为准.
    enum class ScreenshotPhase : std::uint8_t { Queued, Pending, Writing, Cancelling, Saved, Cancelled, Stale, Failed };

    /// @brief 菜单预计尺寸与受理时共同核对的目标. 普通相机移动不单独改变像素布局.
    struct ScreenshotView
    {
        Scene::SceneId scene;
        Renderer::ViewId view;
        Renderer::ViewLayouts layouts;
        bool operator==(const ScreenshotView &) const = default;
    };

    /// @brief 窗口按身份, 客户区物理像素和度量代跨帧匹配. 具体取得号在选中合成色时才确定.
    struct ScreenshotWindow
    {
        Platform::WindowId window;
        Platform::WindowExtent extent;
        std::uint64_t metricsRevision{};
        bool operator==(const ScreenshotWindow &) const = default;
    };

    /// @brief 上一次按需测量的两个独立目标. 点击只核对所选一侧, 不能替换实际帧的生产者.
    struct ScreenshotTargets
    {
        std::optional<ScreenshotView> view;
        ScreenshotWindow window;
    };

    /// @brief 一次选择与所示尺寸的依据. Runtime 复查所选目标后才分配请求号.
    struct ScreenshotSelection
    {
        ScreenshotSource source;
        ScreenshotTargets shown;
    };

    /// @brief 随 UI 传递的作品标识. 最多 96 个 UTF-16 单元, 尾部留零, 空值表示未命名.
    using ScreenshotTitle = std::array<wchar_t, 97>;

    /// @brief 单次封存 UI 交给 Runtime 的截图动作. 零编号表示没有相应操作.
    struct ScreenshotActions
    {
        std::optional<ScreenshotSelection> capture;
        std::uint64_t cancel{}, locate{}; ///< 分别指向活动槽和最近成功记录的完整请求号, 不传行号或路径.
        bool measure{}; ///< 菜单展开时才要求下一次布局使用的尺寸.
        bool fileMenu{}; ///< 本轮提交过 File 弹层. 点击关闭后本批绘制数据仍可能包含它.
        ScreenshotTitle title{}; ///< 本批布局的作品名. 尚在排队时逐轮更新, 选中生产帧后由复制记录自持.
    };

    /// @brief 同一截图队列内按请求号区分操作. 活动槽 id 为零表示空闲, 槽位可以复用.
    struct ScreenshotActivity
    {
        std::uint64_t id{};
        ScreenshotSource source{};
        ScreenshotPhase phase{};
        Scene::SceneId scene; ///< 仅主 View 请求关联原文档, 窗口截图不随文档切换失效.
    };

    /// @brief 已结束的请求及拥有型显示文字. 保存成功时 path 是 UTF-8 绝对路径.
    struct ScreenshotResult
    {
        ScreenshotActivity activity;
        std::string path;
        Core::BoundedText detail;
        Renderer::ViewExtent pixels; ///< 成品实际宽高. 失败或尚未发布时为空.
        std::uint64_t submission{}; ///< 与该成品配对的复制提交, 不能用最新呈现票据代替.
    };

    /// @brief 菜单与详情共用一次快照. 指针, span 和字符串视图仅在本次 EditorSession::Advance 期间借用.
    /// @note active 按物理槽排列并保留空位, recent 按结束时间从新到旧排列. 仅有拒因时才读 rejected.
    struct ScreenshotSnapshot
    {
        std::array<ScreenshotActivity, 3> active{};
        std::span<const ScreenshotResult> recent;
        // 每种来源至多保留一个待处理失败. 即使从 recent 淘汰, 原因仍可查到同来源再次受理.
        std::array<const ScreenshotResult *, 3> issues{};
        const Core::BoundedText *rejection{};
        ScreenshotActivity rejected; ///< id 为零表示受理前拒绝. 非零表示取消请求遭拒.
        bool full{};
        std::optional<ScreenshotTargets> measured; ///< 上轮未测量时为空. 有值但缺 view 时仍可检查窗口来源.
        std::string_view directory; ///< 借用本机截图目录的原始 UTF-8, 空表示无法解析.
        bool waitingForMenu{}; ///< 只作用于尚未取源的窗口请求.
        std::uint64_t located{}; ///< 最近一次显式定位的编号, 只用于展示反馈.
        std::string_view locationError; ///< 定位失败的独立原因. 空串不能证明资源管理器已显示或选中文件.
    };
}
