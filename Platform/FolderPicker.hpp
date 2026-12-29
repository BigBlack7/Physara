#pragma once

/// @file
/// @brief 主窗口拥有的本机目录选择, 不向业务层泄漏 COM 或窗口句柄.

#include <filesystem>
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
}
