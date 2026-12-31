#pragma once

/// @file
/// @brief 在窗口交换与 ImGui 分帧之间传递激活按下的来源. 时间均为同一次系统启动后的毫秒数.

#include <cstdint>
#include <span>

namespace Physara::Editor::Detail
{
    /// @brief 当前交换回执允许的最早按下时间, 包含边界值. 同刻度的键盘和鼠标主键分别判断.
    /// @note 这是窗口线程记录的比较值, 不表示桌面像素实际改变的时刻.
    struct ActivationTime
    {
        std::uint64_t keyboard{}, mouse{};
    };

    /// @brief 一次原生按下的消息时间与队列位置. queued 从本轮消费前的队首计数, 包含按下自身.
    /// @note 主键由视口独占时会移除对应记录, 其余位置也随队列压缩. mouse 为假时使用键盘边界.
    struct NativePress
    {
        std::uint64_t tick;
        int queued;
        bool mouse;
    };

    /// @brief 同一窗口的决定预览. ticket 属于本次交换, completed 是本次查到的较早 Graphics 票据.
    /// @note 零票据表示普通交换. completed 为零表示本次没有新的完成值, 不表示先前的完成进度倒退.
    /// 由各目标对照自己的首次预览票据. 完成值不代表呈现引擎退休或桌面像素可见.
    struct DecisionProgress
    {
        std::uint64_t ticket{}, completed{};
    };

    /// @brief 各面板只借用本轮新派发的按下, 各自保留首次适用的交换时间.
    /// @note 仅在上一轮有排队数回执时读取 swap. 即使没有新回执, presses 也可能含迟到的旧按下.
    struct ActivationInput
    {
        ActivationTime swap;
        std::span<const NativePress> presses;
        bool waitingForDesktop{}; ///< 合成等待或绘制完成查询失败. 不撤销安全返回所用的交换回执.
        DecisionProgress decision; ///< 会话随排队数回执交付. 普通交换也交付零票据, 以便撤销旧预览.
    };
}
