#pragma once

/// @file
/// @brief 宿主线程的项目目录选择与成品文件定位. 调用者只交接路径和诊断, 系统对象留在平台层.

#include <filesystem>
#include <optional>
#include <variant>

#include <Core/Error.hpp>

namespace Physara::Platform
{
    class DeviceHost;

    /// @brief 无选择, 自持的目录路径或系统失败原因. 路径只代表用户选择, 不带已确认项目的访问资格.
    using FolderChoice = std::variant<std::monostate, std::filesystem::path, Core::BoundedText>;

    /// @brief 在 owner 线程的两次轮询之间选择目录. 调用时不得借用呈现目标.
    /// @return 用户取消返回 monostate. 成功路径仍需按项目访问规则校验.
    [[nodiscard]] FolderChoice ChooseProjectDirectory(DeviceHost &host);
    /// @brief 尚无可用项目时说明首因. 用户可改选或终止本次启动.
    /// @pre 同 ChooseProjectDirectory 的线程与呈现条件. 确认重试只授权再次询问目录.
    [[nodiscard]] bool RetryProjectDirectory(DeviceHost &host, const Core::BoundedText &reason);

    /// @brief 请求资源管理器选中给定本机绝对路径的普通文件. 不执行文件, 不搜索同名项.
    /// @pre 在宿主线程的两轮呈现之间调用, file 由调用者从成功记录取得, 仅在调用期间借用.
    /// @return 文件不可用或系统拒绝时返回原因. 空值只表示 Shell 接受请求, 不跟踪后续窗口状态.
    [[nodiscard]] std::optional<Core::BoundedText> ShowFileInFolder(const std::filesystem::path &file) noexcept;
}
