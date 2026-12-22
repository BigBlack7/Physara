#pragma once

/// @file
/// @brief 截图菜单及工作区详情与 Runtime 之间的值意图及只读状态. 不包含图形对象或作业句柄.

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>

#include <Core/Error.hpp>
#include <Scene/Scene.hpp>

namespace Physara::Editor
{
    enum class ScreenshotSource : std::uint8_t { SceneHdr, ViewOutput, FrameOutput };
    enum class ScreenshotPhase : std::uint8_t { Queued, Pending, Writing, Cancelling, Saved, Cancelled, Stale, Failed };

    /// @brief 单次封存 UI 交给 Runtime 的截图动作. 取消始终引用具体请求, 零表示未请求取消.
    struct ScreenshotActions
    {
        std::optional<ScreenshotSource> capture;
        std::uint64_t cancel{};
    };

    /// @brief id 为零表示空槽. 用户动作按此身份取消, 菜单中的行位置可以复用.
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
    };

    /// @brief 菜单与详情共用一次快照. recent, issues 与 rejection 仅在本次 EditorSession::Advance 期间借用.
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
    };
}
