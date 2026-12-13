#pragma once

/// @file
/// @brief 宿主按录制阶段短借验证列表的下一层. Open 时交付访问, Closed 时核对提交, 不跨调用缓存借用.

#include "../RHI.hpp"

namespace Physara::RHI::Validation
{
    /// @brief 仅借出本验证设备已取得即时资格的打开 Graphics 列表. 借用不跨越 Close.
    /// @return 包装, 设备, 队列或阶段不匹配时返回空. 宿主还须通过后端将图像绑定到物理录制.
    [[nodiscard]] CommandList *BorrowOpenCommandList(Device *device, CommandList *commands);

    /// @brief 核对验证设备归属, Graphics 队列及包装列表的 Closed 阶段, 然后借出底层列表.
    /// @return 校验成功返回借用, 拒绝时返回空指针, 有设备时通过其回调报告原因.
    /// @note 由宿主 owner 线程使用. 借用止于包装列表的状态变化或释放, 提交仍使用原包装列表.
    [[nodiscard]] CommandList *BorrowClosedCommandList(Device *device, CommandList *commands);
}
