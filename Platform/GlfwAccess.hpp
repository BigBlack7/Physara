#pragma once

/// @file
/// @brief 原生适配层对宿主窗口的受限借用入口, 不向 Engine 暴露 GLFW 类型.

#include "DeviceHost.hpp"

#include <cstddef>
#include <cstdint>

struct GLFWwindow;

namespace Physara::Platform::Detail
{
    /// @brief 供原生消费者或 Editor 私有适配访问窗口, 不转移窗口或 GLFW 生命周期所有权.
    struct GlfwAccess
    {
        /// @brief 同一宿主的发布序号, 当前待发布的事件前缀长度及已完成的等待次数.
        /// @note 按值读取. 成功轮询才切换输入 bank, 同一发布区间内可以完成多次等待.
        struct InputBoundary
        {
            std::uint64_t publishedSequence = 0;
            std::size_t pendingCount = 0;
            std::uint64_t completedWaits = 0; ///< 等待中的回调仍读到上一次完成值. 只在同一宿主寿命内比较.
        };

        /// @brief Ready 且在 owner 线程时返回非拥有指针, 否则为空. 关闭或回滚结束借用.
        /// @param[out] inputBoundary 可空. 成功时复制上述三项, 失败时保留调用方原值.
        [[nodiscard]] static GLFWwindow *Borrow(DeviceHost &host, InputBoundary *inputBoundary = nullptr) noexcept;
    };
}
