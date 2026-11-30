#pragma once

/// @file
/// @brief 片元字段使用证据. 分析验证后的 IR, 供需要核对字段消费的产品角色调用.

#include <span>
#include <unordered_map>

#include "Types.hpp"

namespace Physara::Shader
{
    /// @brief 同次反射所得的可达块及后继. 静态分支只保留已选择的边.
    using SpirvSuccessors = std::unordered_map<std::uint32_t, std::vector<std::uint32_t>>;

    /// @brief 沿函数结果、局部内存和控制依赖从实际片元输出找出参与交付的缓冲成员.
    /// @pre 已验证的 Canonical 片元模块. reads 按 Load 的结果 ID 索引, outputs 按 IR 输出变量 ID 给出.
    [[nodiscard]] std::vector<BufferMemberRead> FindLiveBufferReads(const std::vector<std::uint32_t> &words,
        const SpirvSuccessors &successors, std::uint32_t entry, std::span<const std::uint32_t> outputs,
        const std::unordered_map<std::uint32_t, BufferMemberRead> &reads);
}
