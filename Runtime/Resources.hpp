#pragma once

/// @file
/// @brief 从实际产品模块目录定位默认项目配置和同配置 Shader 包.

#include <filesystem>
#include <string_view>
#include <variant>

#include <Core/Error.hpp>
#include <Renderer/Paths/Forward.hpp>

namespace Physara::Runtime
{
    /// @brief 随进程保持不变的程序位置. 切换项目不重新定位程序资源.
    struct ResourceLocations
    {
        std::filesystem::path directory; ///< 该配置的程序目录, 也是开发热重载临时目录的父级.
        std::filesystem::path editorUiPackage; ///< 由 CMake 为当前配置生成的 UI 包位置, 不属于 Assets 输入.
        Renderer::ForwardPackagePaths forward; ///< 同配置的场景包. 路径定位不代表已经准备.
        std::filesystem::path executable; ///< 本进程主模块的完整路径, 供显式采样读取文件摘要.
    };

    /// @brief 默认配置给出的候选路径和来源. 目录是否仍可进入由项目选择入口核实.
    struct DefaultProject
    {
        std::filesystem::path path;
        std::string_view source; ///< 来自静态标识, 不借用文件缓冲区.
    };

    /// @brief 仅在未指定项目时读取本配置的定位信息. 不在目录树中猜测项目.
    /// @return 返回安装副本目录, 开发定位中的路径或配置错误. 不在此处确认目录身份.
    [[nodiscard]] std::variant<DefaultProject, Core::BoundedText> ReadDefaultProject(const ResourceLocations &program);

    /// @brief 由产品目标的私有编译定义提供实际配置名与项目版本. 返回值在进程内有效.
    [[nodiscard]] std::string_view BuildConfiguration() noexcept;
    [[nodiscard]] std::string_view ProductVersion() noexcept;

    /// @brief 定位程序目录并拼接当前配置的生成包路径. 此步骤不打开任何资产.
    /// @return 规范化的位置, 或主模块路径无法取得时的有界原因.
    /// @note 与进程当前工作目录无关. 路径分配异常由 Runtime 冷启动边界处理.
    [[nodiscard]] std::variant<ResourceLocations, Core::BoundedText> LocateResources();
}
