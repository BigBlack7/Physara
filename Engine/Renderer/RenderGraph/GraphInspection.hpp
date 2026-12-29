#pragma once

/// @file
/// @brief 只为已通过编译的存活读取枚举实际内容来源. 不使用按 Pass 对去重的排序边.
/// 调用方在图有效期内提供同步回调, 预算耗尽或回调返回 false 时保留已发出的部分.

#include <cstddef>
#include <optional>
#include <type_traits>
#include <variant>
#include <vector>

#include "GraphContent.hpp"
#include "RenderGraph.hpp"

namespace Physara::Renderer
{
    namespace Detail
    {
        /// @brief 按编译器的范围扣除规则从新到旧枚举贡献. 只剩已验证的版本零初始内容时报告导入.
        /// @param steps 同一次采样的剩余额度, 每次写入与未决分片的求交和每段导入各消耗一步.
        /// @param emit 依次接收写者, 读者, 贡献版本, 请求版本和交集. 范围引用只在本次回调中有效.
        /// @return false 表示追溯提前停止. 临时分片或回调分配失败由快照所有者处理.
        template <typename Id, typename Range, typename Emit>
        bool InspectSources(const RenderGraph &graph, std::optional<std::size_t> consumer, Id read, Range range,
                            std::size_t &steps, const Emit &emit)
        {
            constexpr bool texture = std::is_same_v<Id, TextureId>;
            using Use = std::conditional_t<texture, TextureUse, BufferUse>;
            const auto &resource = [&]() -> const auto &
            {
                if constexpr (texture)
                {
                    return graph.Textures()[read.Identity().index];
                }
                else
                {
                    return graph.Buffers()[read.Identity().index];
                }
            }();
            std::vector<Range> remaining{range};
            auto id = read;
            while (!remaining.empty() && id.version)
            {
                const auto &origin = resource.writes[id.version - 1];
                const auto &use = std::get<Use>(graph.Passes()[origin.pass.index].uses[origin.useIndex]);
                // 倒序遍历进入本版本时的分片. 尾部移入项和新拆出的余段都已排除本次覆盖.
                for (auto i = remaining.size(); i != 0;)
                {
                    if (!steps)
                    {
                        return false;
                    }
                    --steps;
                    const auto current = remaining[--i];
                    if (const auto cut = Intersect(current, use.access.range))
                    {
                        if (!emit(origin.pass.index, consumer, id, read, *cut))
                        {
                            return false;
                        }
                        remaining[i] = remaining.back();
                        remaining.pop_back();
                        AppendRemainder(current, *cut, remaining);
                    }
                }
                id = use.write->previous;
            }
            for (const auto &part : remaining)
            {
                if (!steps || !emit(std::nullopt, consumer, id, read, part))
                {
                    return false;
                }
                --steps;
            }
            return true;
        }
    }

    /// @brief 读改写仅对前版建立内容依赖, 纯写不产生读取边. 传入同图的已编译用途.
    /// @pre pass 为存活 Pass 的声明下标, declaration 来自其已编译用途. 只追溯访问范围, 不扩到索引绑定整页.
    template <typename Emit>
    bool InspectGraphRead(const RenderGraph &graph, std::size_t pass, const PassUse &declaration,
                          std::size_t &steps, const Emit &emit)
    {
        return std::visit([&](const auto &use)
        {
            auto read = use.access.resource;
            if (use.write)
            {
                if constexpr (std::is_same_v<std::decay_t<decltype(use)>, TextureUse>)
                {
                    if (use.write->ops.load != LoadOp::Load)
                    {
                        return true;
                    }
                }
                else if (use.access.usage != GraphUsage::StorageReadWrite)
                {
                    return true;
                }
                read = use.write->previous;
            }
            return Detail::InspectSources(graph, pass, read, use.access.range, steps, emit);
        }, declaration);
    }

    /// @brief 图尾出口读取也可能保住多个写入. 不为出口虚构执行位置.
    /// @pre output 属于同图代的编译计划. 与图内读取共用追溯额度和回调约定.
    template <typename Emit>
    bool InspectGraphExport(const RenderGraph &graph, const GraphExport &output, std::size_t &steps, const Emit &emit)
    {
        return std::visit([&](const auto &entry)
        {
            return Detail::InspectSources(graph, std::nullopt, entry.resource, entry.range, steps, emit);
        }, output);
    }
}
