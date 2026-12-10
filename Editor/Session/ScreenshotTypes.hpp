#pragma once

/// @file
/// @brief 截图菜单与 Runtime 之间的值意图及只读状态. 不包含图形对象或作业句柄.

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>

#include <Core/Error.hpp>

namespace Physara::Editor
{
    enum class ScreenshotSource : std::uint8_t { SceneHdr, ViewOutput, FrameOutput };
    enum class ScreenshotPhase : std::uint8_t { Queued, Pending, Writing, Cancelling, Saved, Cancelled, Stale, Failed };

    /// @brief 单次封存 UI 交给 Runtime 的菜单动作. 取消始终引用具体请求.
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
    };

    /// @brief 已结束的请求及拥有型显示文字. 保存成功时 path 是 UTF-8 绝对路径.
    struct ScreenshotResult
    {
        ScreenshotActivity activity;
        std::string path;
        Core::BoundedText detail;
    };

    /// @brief 有界的菜单快照. recent 与 rejection 仅在本次 EditorSession::Advance 期间借用.
    struct ScreenshotSnapshot
    {
        std::array<ScreenshotActivity, 3> active{};
        std::span<const ScreenshotResult> recent;
        const Core::BoundedText *rejection{};
        bool full{};
    };
}
