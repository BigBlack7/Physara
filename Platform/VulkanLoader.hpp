#pragma once

/// @file
/// @brief GLFW 宿主私有的 Vulkan 加载入口. 不改变现有 GL 窗口创建路径.

#include <Vulkan.hpp>

namespace Physara::Platform::Detail
{
    /// @brief 取得创建窗口实例所需的全局入口和扩展名. 调用方按返回的名称列表启用实例扩展.
    /// @pre 宿主已在主线程初始化 GLFW, 并在该线程完成探查和原生对象的清理.
    /// @return 成功时入口和扩展名借用至本次 GLFW 终止. 失败只返回加载或扩展查询的首个缺项.
    /// @note 本函数不创建实例或窗口, 也不接管 GLFW 的终止责任.
    [[nodiscard]] RHI::Vulkan::Result<RHI::Vulkan::Loader> LoadWindowVulkan();
}
