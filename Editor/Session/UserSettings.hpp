#pragma once

/// @file
/// @brief 当前用户的独立本机设置. 无法取得目录时不回退到项目或工作目录.

#include <filesystem>
#include <string_view>

namespace Physara::Editor::Detail
{
    /// @brief 定位当前用户的 Physara 设置文件. 环境变量缺失或并非绝对路径时返回空路径.
    /// @param name 来自调用方的固定叶名, 不接受项目输入.
    [[nodiscard]] std::filesystem::path UserSettingsPath(const wchar_t *name);
    /// @brief 独占创建同目录临时文件, 写完关闭后替换. 失败保留现有设置.
    /// @pre path 来自 UserSettingsPath, 调用方已检查格式和大小. bytes 只在调用期间借用.
    /// @note 同步写入, 路径构造等异常由布局或最近记录的调用边界处理.
    [[nodiscard]] bool WriteUserSettings(const std::filesystem::path &path, std::string_view bytes);
}
