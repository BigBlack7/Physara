#pragma once

/// @file
/// @brief 两条窗口路径共用的冷启动硬件清单和排序规则.
/// 候选只保存值. 后端验证窗口资格后才把所选项写进 HostInfo, 原生句柄留在各自的宿主中.

#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "DeviceHost.hpp"

namespace Physara::Platform::Detail
{
    /// @brief 清单或身份检查的首个失败操作. 名称指向静态文本, 原生接口未提供数值时保留空值.
    struct AdapterIssue
    {
        const char *operation = "Unconfirmed adapter class";
        std::optional<Core::NativeErrorCode> code;
    };

    /// @brief 一次枚举中的候选. 系统清单使用 DXGI 原下标, Vulkan 另建以物理设备为索引的表.
    /// 跨表用 LUID 关联. 名称用于诊断和 GL 的受限匹配, 不能代替排序依据.
    struct AdapterCandidate
    {
        std::uint32_t index{}; ///< 原枚举下标, 重排后仍能找回原生句柄.
        AdapterKind kind{};
        std::optional<std::uint64_t> luid;
        std::uint32_t nodeMask{}; ///< 系统清单不推断执行节点, 由实际后端提供.
        std::optional<std::uint32_t> rank; ///< 同类中的系统偏好按数值升序排列, 0 有效, 缺席表示无可靠名次.
        std::string name;
        AdapterIssue classification; ///< 系统清单用此字段解释 Unknown. Vulkan 按原编号另存双方的分类冲突.
    };

    /// @brief 排除已知软件, 远程和非硬件条目. DXCore 无法确认硬件类别时保留 Unknown 及失败位置.
    /// @return 空表表示未留下候选. 枚举失败或快照过期返回具体原因, 两者都不能证明存在合格核显.
    [[nodiscard]] std::variant<std::vector<AdapterCandidate>, AdapterIssue> EnumerateHardware();

    /// @brief 先独显后核显, Unknown 留在末尾. 组内有缺项就清空该组排名, 同级保持输入顺序.
    /// @pre 调用方按原枚举次序提供候选. 排序不决定设备是否可用.
    void OrderHardware(std::vector<AdapterCandidate> &devices);

    /// @brief 核对未分类候选能否改变当前首选. 同时考虑组内名次和整组恢复原序的可能.
    /// @pre ordered 是 OrderHardware 排序后尚未尝试的非空区间. GL 检查整个清单, Vulkan 排除已拒绝的前缀.
    /// @return 可能改变首选的条目, 仅借用至清单修改或销毁. nullptr 只表示没有此类阻塞项.
    [[nodiscard]] const AdapterCandidate *UnresolvedPreference(std::span<const AdapterCandidate> ordered) noexcept;

    /// @brief 将候选编号, 设备属性或能力差值按十进制追加到自持诊断, 不借用转换缓冲.
    void AppendAdapterValue(Core::BoundedText &text, std::string_view label, std::uint64_t value) noexcept;

    /// @brief 从完整有序表复制首选和当前项的原编号. 保留已拒绝的前缀, 才能用 position + 1 表示尝试序号.
    /// @pre position 指向表中已分类的硬件. GL 还须核对上下文并填入实际匹配方式和节点.
    [[nodiscard]] AdapterSelection Selection(const std::vector<AdapterCandidate> &devices, std::size_t position) noexcept;

    /// @brief 格式化已选硬件的排序和回退摘要. 各次准入拒因由尝试该设备的宿主单独记录.
    [[nodiscard]] Core::BoundedText DescribeSelection(const AdapterSelection &selection) noexcept;
}
