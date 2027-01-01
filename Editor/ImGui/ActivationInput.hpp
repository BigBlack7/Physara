#pragma once

/// @file
/// @brief 在窗口交换与 ImGui 分帧之间传递激活按下的来源. 时间均为同一次系统启动后的毫秒数.

#include <cstdint>
#include <span>

namespace Physara::Editor::Detail
{
    /// @brief 交换回执或目标交接允许的最早按下时间, 包含边界值. 键盘和鼠标主键分别判断.
    /// @note 这是窗口线程记录的比较值, 不表示桌面像素实际改变的时刻.
    struct ActivationTime
    {
        std::uint64_t keyboard{}, mouse{};
    };

    /// @brief 记录文档或页面交接时仍待派发的输入时间边界. 未检测到积压的来源返回零.
    /// @pre 在窗口线程上调用. 不提取消息, 不改变宿主轮询和交换的次序.
    /// @param[out] publishedSequence 交接时宿主最后一次成功发布的序号.
    /// @param[out] completedWaits 同一宿主在交接前成功结束的等待次数.
    /// @return 有积压时以交接刻度加一为下界. 固定布局下两个计数和时间下界均为零.
    /// @note 只有回调时两个计数都未越过交接点, 才按对应来源的消息时间判断原生积压.
    [[nodiscard]] ActivationTime PendingActivationTime(std::uint64_t &publishedSequence,
                                                       std::uint64_t &completedWaits) noexcept;

    /// @brief 一次原生按下的消息时间与队列位置. queued 从本轮消费前的队首计数, 包含按下自身.
    /// @note 主键由视口独占时会移除对应记录, 其余位置也随队列压缩. mouse 为假时使用键盘边界.
    struct NativePress
    {
        std::uint64_t tick;
        int queued;
        bool mouse;
        std::uint32_t eventId; ///< 回调末尾的 ImGui 事件序号. 分帧后仍用它匹配事件类型和按下状态.
        std::uint64_t publishedSequence; ///< 回调时最后一次成功发布的序号. 等待和随后的轮询可能读到相同值.
        std::uint64_t completedWaits; ///< 回调开始前已结束的等待次数. 与发布序号一起定位本次派发.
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
