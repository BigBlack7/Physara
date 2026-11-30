#include "SpirvUsage.hpp"

/// @file
/// @brief 在 Canonical 片元 IR 上反向追踪输出的实际输入. 保持包中的字节码和 ABI 不变.

#include <algorithm>
#include <map>
#include <set>
#include <unordered_set>
#include <utility>

#include <GLSL.std.450.h>
#include <spirv-tools/libspirv.hpp>
#include <spirv_cross.hpp>

#include "BuildSupport.hpp"

namespace Physara::Shader
{
    using SpirvId = std::uint32_t;
    static constexpr auto DynamicComponent = ~std::uint32_t{0};

    /// @brief 子对象下标及可证明的选择值. 枚举动态读取时, 具体位置仍保留本次选择的身份.
    struct ComponentIndex
    {
        std::uint32_t index;
        SpirvId selector = 0; ///< 同次调用内已确认的下标值 ID. 0 表示不能据此判定动态写入覆盖读取.

        ComponentIndex(std::uint32_t index) : index(index) {}
        auto operator<=>(const ComponentIndex &) const = default;
    };

    using ComponentPath = std::vector<ComponentIndex>;

    /// @brief 基变量或 SSA 值及其子对象路径.
    struct SpirvLocation
    {
        SpirvId id = 0;
        ComponentPath path;
        auto operator<=>(const SpirvLocation &) const = default;
    };

    /// @brief 比较同一基变量内的两条路径. 一方包含另一方或下标尚未确定时, 对应读写可能重合.
    static bool Overlap(std::span<const ComponentIndex> a, std::span<const ComponentIndex> b)
    {
        const auto count = std::min(a.size(), b.size());
        return std::ranges::equal(a.first(count), b.first(count), [](auto x, auto y)
        {
            return x.index == y.index || x.index == DynamicComponent || y.index == DynamicComponent;
        });
    }

    static ComponentPath Suffix(const ComponentPath &path, std::size_t prefix)
    {
        return prefix < path.size() ? ComponentPath(path.begin() + prefix, path.end()) : ComponentPath{};
    }

    static ComponentPath Append(ComponentPath a, const ComponentPath &b)
    {
        a.insert(a.end(), b.begin(), b.end());
        return a;
    }

    /// @brief 使用已解析的操作数种类. 值依赖和复合下标分别保存.
    struct UsageInstruction
    {
        spv::Op op;
        SpirvId result;
        std::vector<SpirvId> inputs;
        ComponentPath components;
        GLSLstd450 glsl = GLSLstd450Bad; ///< 仅保存 GLSL.std.450 指令编号.
    };

    /// @brief 用于定位子对象类型. 向量和矩阵有固定分量数, 结构体逐成员记录类型.
    struct UsageComposite
    {
        spv::Op op;
        SpirvId element = 0;
        std::uint32_t count = 0;
        std::vector<SpirvId> members;
    };

    /// @brief 识别可将结果分量下标直接传给同宽输入的操作. 共用的标量影响每个结果分量.
    static bool IsComponentWise(const UsageInstruction &instruction)
    {
        const auto op = instruction.op;
        if (op == spv::OpExtInst)
        {
            const auto glsl = instruction.glsl;
            // 数值按 GLSL.std.450 指令组排列. 打包、归约、归一化等仍需要整个输入.
            return (glsl >= GLSLstd450Round && glsl <= GLSLstd450InverseSqrt) ||
                   (glsl >= GLSLstd450FMin && glsl <= GLSLstd450Fma) || glsl == GLSLstd450Ldexp ||
                   (glsl >= GLSLstd450FindILsb && glsl <= GLSLstd450FindUMsb) ||
                   (glsl >= GLSLstd450NMin && glsl <= GLSLstd450NClamp);
        }
        // 核心指令的对应组依次为数值转换、算术、分量比较与逻辑、位运算.
        return (op >= spv::OpConvertFToU && op <= spv::OpQuantizeToF16) || op == spv::OpBitcast ||
               (op >= spv::OpSNegate && op <= spv::OpVectorTimesScalar) ||
               (op >= spv::OpIsNan && op <= spv::OpFUnordGreaterThanEqual) ||
               (op >= spv::OpShiftRightLogical && op <= spv::OpBitCount);
    }

    /// @brief 块内指令位置. 追踪内存时从 before 之前开始, 以取得该指令执行前的值.
    struct SpirvPoint
    {
        SpirvId block = 0;
        std::size_t before = 0;
        auto operator<=>(const SpirvPoint &) const = default;
    };

    struct UsageBlock
    {
        std::vector<UsageInstruction> instructions;
        std::vector<SpirvId> predecessors;
        std::vector<SpirvId> controls;
    };

    struct UsageFunction
    {
        std::vector<SpirvId> parameters;
        std::vector<SpirvId> blocks;
        std::optional<std::set<SpirvLocation>> writes; ///< 可能由函数传回的存储写入.
    };

    /// @brief 一个函数的返回值或指定存储位置在返回时的内容. id 为零表示值返回.
    struct UsageTarget
    {
        SpirvId function;
        SpirvLocation result;
        auto operator<=>(const UsageTarget &) const = default;
    };

    /// @brief 在同一函数查询值来源. point 为空时沿 SSA 定义, 否则沿该点前的存储定义.
    struct UsageDemand
    {
        SpirvLocation location;
        SpirvPoint point;
        auto operator<=>(const UsageDemand &) const = default;
    };

    /// @brief 对通过校验的逻辑地址和调用图求输出切片. 子函数摘要只在消费该调用结果时展开.
    class FragmentUsage final
    {
    public:
        FragmentUsage(const SpirvSuccessors &successors,
                      const std::unordered_map<SpirvId, BufferMemberRead> &reads)
            : m_Successors(successors), m_Reads(reads)
        {
        }

        /// @brief 解析操作数及类型, 按可达后继补齐前驱, 再为每个函数建立控制依赖.
        void Parse(const std::vector<std::uint32_t> &words)
        {
            spvtools::SpirvTools parser(SPV_ENV_VULKAN_1_1);
            SpirvId function = 0, block = 0;
            const bool parsed = parser.Parse(words,
                [](spv_endianness_t, const spv_parsed_header_t &) { return SPV_SUCCESS; },
                [&](const spv_parsed_instruction_t &info)
                {
                    Record(info, function, block);
                    return SPV_SUCCESS;
                });
            if (!parsed)
            {
                throw BuildError(ErrorCode::ValidationFailed, "Could not parse verified fragment instructions.");
            }
            for (const auto &[from, successors] : m_Successors)
            {
                for (const auto to : successors)
                {
                    m_Blocks.at(to).predecessors.push_back(from);
                }
            }
            for (const auto &[id, info] : m_Functions)
            {
                static_cast<void>(id);
                RecordControls(info);
            }
        }

        /// @brief 分别从入口函数返回时的各输出变量回溯, 将命中的 Load 结果合并为绑定内的字段编号.
        [[nodiscard]] std::vector<BufferMemberRead> FindReads(SpirvId entry, std::span<const SpirvId> outputs)
        {
            std::vector<BufferMemberRead> result;
            for (const auto id : outputs)
            {
                for (const auto &source : Trace({entry, {id, {}}}))
                {
                    if (const auto read = m_Reads.find(source.id); read != m_Reads.end() &&
                        std::ranges::find(result, read->second) == result.end())
                    {
                        result.push_back(read->second);
                    }
                }
            }
            return result;
        }

    private:
        using Sources = std::set<SpirvLocation>;

        /// @brief 单个输出的反向工作表. 同一内存位置可在不同控制流位置取得不同定义.
        struct Slice
        {
            std::vector<UsageDemand> pending;
            std::set<UsageDemand> visited;
            Sources sources;

            void Add(SpirvLocation location, SpirvPoint point = {})
            {
                UsageDemand node{std::move(location), point};
                if (visited.insert(node).second)
                {
                    pending.push_back(std::move(node));
                }
            }
        };

        /// @brief 建立类型和形参索引, 只为可达块记录可回溯的指令. 复合分量的字面下标与 ID 操作数分别存放.
        void Record(const spv_parsed_instruction_t &info, SpirvId &function, SpirvId &block)
        {
            const auto op = static_cast<spv::Op>(info.opcode);
            if (info.type_id && info.result_id)
            {
                m_ValueTypes.emplace(info.result_id, info.type_id);
            }
            switch (op)
            {
            case spv::OpFunction:
                function = info.result_id;
                block = 0;
                return;
            case spv::OpFunctionEnd:
                function = block = 0;
                return;
            case spv::OpLabel:
                block = info.result_id;
                if (m_Successors.contains(block))
                {
                    m_Functions[function].blocks.push_back(block);
                    m_Blocks.try_emplace(block);
                }
                return;
            case spv::OpTypePointer:
                m_PointeeTypes.emplace(info.result_id, info.words[3]);
                return;
            case spv::OpTypeVector:
            case spv::OpTypeMatrix:
                m_Composites.emplace(info.result_id, UsageComposite{op, info.words[2], info.words[3], {}});
                return;
            case spv::OpTypeArray:
            case spv::OpTypeRuntimeArray:
                m_Composites.emplace(info.result_id, UsageComposite{op, info.words[2], 0, {}});
                return;
            case spv::OpTypeStruct:
                m_Composites.emplace(info.result_id, UsageComposite{op, 0, 0,
                    std::vector<SpirvId>(info.words + 2, info.words + info.num_words)});
                return;
            case spv::OpFunctionParameter:
                m_Functions[function].parameters.push_back(info.result_id);
                m_Parameters.emplace(info.result_id, m_PointeeTypes.contains(info.type_id));
                return;
            case spv::OpConstant:
                m_Constants.emplace(info.result_id, info.words[3]);
                return;
            case spv::OpConstantNull:
                m_Constants.emplace(info.result_id, 0);
                return;
            case spv::OpVariable:
                if (const auto storage = static_cast<spv::StorageClass>(info.words[3]);
                    storage == spv::StorageClassOutput || storage == spv::StorageClassPrivate)
                {
                    m_SharedMemory.insert(info.result_id);
                }
                else if (storage == spv::StorageClassFunction)
                {
                    m_LocalMemory.insert(info.result_id);
                }
                break;
            default:
                break;
            }
            const auto found = m_Blocks.find(block);
            if (found == m_Blocks.end())
            {
                return;
            }
            auto &instructions = found->second.instructions;
            if (info.result_id)
            {
                m_Definitions.emplace(info.result_id, SpirvPoint{block, instructions.size()});
            }
            auto &instruction = instructions.emplace_back(UsageInstruction{op, info.result_id, {}, {}});
            if (op == spv::OpExtInst && info.ext_inst_type == SPV_EXT_INST_TYPE_GLSL_STD_450)
            {
                instruction.glsl = static_cast<GLSLstd450>(info.words[4]);
            }
            for (std::size_t i = 0; i < info.num_operands; ++i)
            {
                const auto &operand = info.operands[i];
                if (operand.type == SPV_OPERAND_TYPE_ID)
                {
                    const auto input = info.words[operand.offset];
                    const bool direct = instruction.inputs.empty() && (op == spv::OpLoad || op == spv::OpStore);
                    // 局部地址若还用于访问链或函数实参, 只枚举以它为目标的直接 Store 就可能漏写.
                    if (!direct && m_LocalMemory.contains(input))
                    {
                        m_IndirectLocals.insert(input);
                    }
                    instruction.inputs.push_back(input);
                }
                else if (operand.type == SPV_OPERAND_TYPE_LITERAL_INTEGER &&
                    (op == spv::OpCompositeExtract || op == spv::OpCompositeInsert || op == spv::OpVectorShuffle))
                {
                    instruction.components.push_back(info.words[operand.offset]);
                }
            }
        }

        /// @brief 在反向 CFG 上建立后支配树. 条件到重新汇合前的可达块之间产生控制依赖.
        void RecordControls(const UsageFunction &function)
        {
            std::vector<SpirvId> exits;
            for (const auto id : function.blocks)
            {
                if (m_Successors.at(id).empty())
                {
                    exits.push_back(id);
                }
            }
            // 0 是所有真实出口的共同后继. 从它在反图上生成逆后序, 供后支配树的父节点迭代使用.
            std::vector<SpirvId> order;
            std::vector<std::pair<SpirvId, bool>> pending{{0, false}};
            std::unordered_set<SpirvId> visited;
            while (!pending.empty())
            {
                const auto [id, complete] = pending.back();
                pending.pop_back();
                if (complete)
                {
                    order.push_back(id);
                }
                else if (visited.insert(id).second)
                {
                    pending.emplace_back(id, true);
                    for (const auto previous : id ? m_Blocks.at(id).predecessors : exits)
                    {
                        pending.emplace_back(previous, false);
                    }
                }
            }
            std::ranges::reverse(order);
            std::unordered_map<SpirvId, std::size_t> index;
            for (std::size_t i = 0; i < order.size(); ++i)
            {
                index.emplace(order[i], i);
            }
            const auto unknown = order.size();
            std::vector<std::size_t> parent(order.size(), unknown);
            parent[0] = 0;
            bool changed;
            do
            {
                changed = false;
                for (std::size_t i = 1; i < order.size(); ++i)
                {
                    const auto &successors = m_Successors.at(order[i]);
                    auto common = successors.empty() ? std::size_t{0} : unknown;
                    for (const auto successor : successors)
                    {
                        const auto found = index.find(successor);
                        auto next = found != index.end() ? found->second : std::size_t{0};
                        if (parent[next] == unknown)
                        {
                            continue;
                        }
                        if (common == unknown)
                        {
                            common = next;
                        }
                        while (common != next)
                        {
                            if (common > next)
                            {
                                common = parent[common];
                            }
                            else
                            {
                                next = parent[next];
                            }
                        }
                    }
                    if (parent[i] != common)
                    {
                        changed = true;
                        parent[i] = common;
                    }
                }
            } while (changed);
            for (std::size_t i = 1; i < order.size(); ++i)
            {
                const auto &successors = m_Successors.at(order[i]);
                if (successors.size() < 2)
                {
                    continue;
                }
                const auto predicate = m_Blocks.at(order[i]).instructions.back().inputs.front();
                for (const auto successor : successors)
                {
                    if (const auto to = index.find(successor); to != index.end())
                    {
                        for (auto node = to->second; node && node != parent[i]; node = parent[node])
                        {
                            m_Blocks.at(order[node]).controls.push_back(predicate);
                        }
                    }
                }
            }
        }

        [[nodiscard]] const UsageInstruction &Instruction(SpirvPoint point) const
        {
            return m_Blocks.at(point.block).instructions[point.before];
        }

        [[nodiscard]] const UsageComposite *CompositeType(SpirvId type) const
        {
            const auto shape = m_Composites.find(type);
            return shape != m_Composites.end() ? &shape->second : nullptr;
        }

        /// @brief 在指定路径深度为各分量建立独立需求, 供整对象读取或动态取分量使用.
        /// 各需求保留同一指令位置和其余下标. 数组只沿已有下标定位, 展开限于向量、矩阵和结构体.
        bool RefineDemand(Slice &slice, const SpirvLocation &read, std::size_t depth, SpirvPoint point = {}) const
        {
            auto type = m_ValueTypes.at(read.id);
            if (const auto pointer = m_PointeeTypes.find(type); pointer != m_PointeeTypes.end())
            {
                type = pointer->second;
            }
            for (const auto component : std::span(read.path).first(depth))
            {
                const auto *shape = CompositeType(type);
                if (!shape || (shape->op == spv::OpTypeStruct && component.index >= shape->members.size()))
                {
                    return false;
                }
                type = shape->op == spv::OpTypeStruct ? shape->members[component.index] : shape->element;
            }
            const auto *shape = CompositeType(type);
            if (!shape)
            {
                return false;
            }
            const auto count = shape->op == spv::OpTypeStruct ? shape->members.size() : shape->count;
            for (std::uint32_t component = 0; component < count; ++component)
            {
                auto child = read;
                if (depth == read.path.size())
                {
                    child.path.push_back(component);
                }
                else
                {
                    child.path[depth].index = component;
                }
                slice.Add(std::move(child), point);
            }
            return count != 0;
        }

        /// @brief 一个能回到自身的块可能在同次调用产生多个实例, 其中的 SSA ID 不能代表固定选择值.
        [[nodiscard]] bool CanRepeat(SpirvId block)
        {
            const auto [cached, inserted] = m_RepeatingBlocks.try_emplace(block, false);
            if (inserted)
            {
                std::vector<SpirvId> pending{block};
                std::unordered_set<SpirvId> visited{block};
                for (std::size_t i = 0; i < pending.size(); ++i)
                {
                    for (const auto successor : m_Successors.at(pending[i]))
                    {
                        if (successor == block)
                        {
                            cached->second = true;
                            return true;
                        }
                        if (visited.insert(successor).second)
                        {
                            pending.push_back(successor);
                        }
                    }
                }
            }
            return cached->second;
        }

        /// @brief 从直接读写的局部变量求下标值. 给定 earlierLoad 时, 每条路径须先遇到该读取再遇到写入.
        /// @return 各路径共同到达的存储值 ID 或 earlierLoad. 返回 0 表示未取得统一来源.
        [[nodiscard]] SpirvId StoredSelector(SpirvId local, SpirvPoint point, SpirvId earlierLoad = 0) const
        {
            std::vector<SpirvPoint> pending{point};
            std::set<SpirvPoint> visited{point};
            SpirvId value = 0;
            while (!pending.empty())
            {
                const auto current = pending.back();
                pending.pop_back();
                const auto &block = m_Blocks.at(current.block);
                SpirvId stored = 0;
                for (auto before = current.before; before > 0; --before)
                {
                    const auto &instruction = block.instructions[before - 1];
                    if (earlierLoad && instruction.result == earlierLoad)
                    {
                        stored = earlierLoad;
                        break;
                    }
                    if (instruction.op == spv::OpStore && instruction.inputs.front() == local)
                    {
                        if (earlierLoad)
                        {
                            return 0;
                        }
                        stored = instruction.inputs[1];
                        break;
                    }
                    if (instruction.op == spv::OpVariable && instruction.result == local)
                    {
                        stored = instruction.inputs.empty() ? 0 : instruction.inputs.front();
                        break;
                    }
                }
                if (stored)
                {
                    if (value && value != stored)
                    {
                        return 0;
                    }
                    value = stored;
                    continue;
                }
                if (block.predecessors.empty())
                {
                    return 0;
                }
                for (const auto predecessor : block.predecessors)
                {
                    const SpirvPoint prior{predecessor, m_Blocks.at(predecessor).instructions.size()};
                    if (visited.insert(prior).second)
                    {
                        pending.push_back(prior);
                    }
                }
            }
            return value;
        }

        /// @brief 分支汇合前可有多个定义. 若两次直接读取间的所有路径均保留局部值, 它们选择同一分量.
        [[nodiscard]] bool SameSelector(SpirvId a, SpirvId b)
        {
            if (!a || !b || a == b)
            {
                return a && a == b;
            }
            const auto pointA = m_Definitions.at(a);
            const auto pointB = m_Definitions.at(b);
            const auto &loadA = Instruction(pointA);
            const auto &loadB = Instruction(pointB);
            if (loadA.op != spv::OpLoad || loadB.op != spv::OpLoad)
            {
                return false;
            }
            const auto local = loadA.inputs.front();
            if (local != loadB.inputs.front() || !m_LocalMemory.contains(local) || m_IndirectLocals.contains(local))
            {
                return false;
            }
            const auto [first, second] = std::minmax(a, b);
            const auto [cached, inserted] = m_SelectorMatches.try_emplace({first, second}, false);
            if (inserted)
            {
                cached->second = StoredSelector(local, pointB, a) == a || StoredSelector(local, pointA, b) == b;
            }
            return cached->second;
        }

        /// @brief 单次写入覆盖所需的完整路径时, 停止沿该控制流查找更早的定义.
        [[nodiscard]] bool Covers(std::span<const ComponentIndex> write, std::span<const ComponentIndex> read)
        {
            return write.size() <= read.size() &&
                std::ranges::equal(write, read.first(write.size()), [this](auto a, auto b)
                {
                    return a.index != DynamicComponent ? a.index == b.index : SameSelector(a.selector, b.selector);
                });
        }

        /// @brief 保留字面下标, 或为单次执行的 SSA 值及取到同一局部定义的加载保留下标身份.
        [[nodiscard]] ComponentIndex ResolveIndex(SpirvId id)
        {
            const auto [cached, inserted] = m_Indices.try_emplace(id, DynamicComponent);
            if (!inserted)
            {
                return cached->second;
            }
            auto &index = cached->second;
            for (;;)
            {
                if (const auto constant = m_Constants.find(id); constant != m_Constants.end())
                {
                    index = constant->second;
                    break;
                }
                const auto definition = m_Definitions.find(id);
                if (definition == m_Definitions.end() || CanRepeat(definition->second.block))
                {
                    break;
                }
                index.selector = id;
                const auto &instruction = Instruction(definition->second);
                if (instruction.op == spv::OpCopyObject)
                {
                    id = instruction.inputs.front();
                    continue;
                }
                if (instruction.op == spv::OpLoad)
                {
                    const auto local = instruction.inputs.front();
                    if (m_LocalMemory.contains(local) && !m_IndirectLocals.contains(local))
                    {
                        if (const auto value = StoredSelector(local, definition->second))
                        {
                            id = value;
                            continue;
                        }
                    }
                }
                break;
            }
            return index;
        }

        /// @brief 将访问链还原为基变量与子对象路径, 同时保留可证明的下标身份.
        [[nodiscard]] SpirvLocation Address(SpirvId id)
        {
            if (const auto cached = m_Addresses.find(id); cached != m_Addresses.end())
            {
                return cached->second;
            }
            SpirvLocation address{id, {}};
            if (const auto definition = m_Definitions.find(id); definition != m_Definitions.end())
            {
                const auto &instruction = Instruction(definition->second);
                if (instruction.op == spv::OpAccessChain || instruction.op == spv::OpInBoundsAccessChain ||
                    instruction.op == spv::OpCopyObject)
                {
                    address = Address(instruction.inputs.front());
                    for (std::size_t i = 1; i < instruction.inputs.size(); ++i)
                    {
                        address.path.push_back(ResolveIndex(instruction.inputs[i]));
                    }
                }
            }
            m_Addresses.emplace(id, address);
            return address;
        }

        /// @brief 将子函数摘要中的形参映射至本次调用的实参, 指针实参还需拼接实际子对象路径.
        [[nodiscard]] SpirvLocation MapArgument(const UsageInstruction &call, SpirvLocation location)
        {
            // 被调函数可执行多次. 调用者只继承实际地址的下标身份和被调摘要中的分量范围.
            for (auto &component : location.path)
            {
                component.selector = 0;
            }
            const auto &parameters = m_Functions.at(call.inputs.front()).parameters;
            const auto parameter = std::ranges::find(parameters, location.id);
            if (parameter != parameters.end())
            {
                const auto actual = call.inputs[1 + static_cast<std::size_t>(parameter - parameters.begin())];
                if (m_Parameters.at(location.id))
                {
                    auto address = Address(actual);
                    address.path = Append(std::move(address.path), location.path);
                    return address;
                }
                location.id = actual;
            }
            return location;
        }

        /// @brief 只为输出或活跃的局部读查找跨调用写入. 纯返回函数的局部写入留在其调用内部.
        [[nodiscard]] const Sources &Writes(SpirvId id)
        {
            auto &function = m_Functions.at(id);
            if (function.writes)
            {
                return *function.writes;
            }
            auto &writes = function.writes.emplace();
            const auto outward = [&](SpirvLocation location)
            {
                if (m_SharedMemory.contains(location.id) || m_Parameters.contains(location.id))
                {
                    writes.insert(std::move(location));
                }
            };
            for (const auto block : function.blocks)
            {
                for (const auto &instruction : m_Blocks.at(block).instructions)
                {
                    if (instruction.op == spv::OpStore || instruction.op == spv::OpCopyMemory)
                    {
                        outward(Address(instruction.inputs.front()));
                    }
                    else if (instruction.op == spv::OpFunctionCall)
                    {
                        for (const auto &write : Writes(instruction.inputs.front()))
                        {
                            outward(MapArgument(instruction, write));
                        }
                    }
                }
            }
            return writes;
        }

        /// @brief 把决定当前块是否执行的谓词加入工作表, 随后按值依赖继续回溯.
        void AddControls(Slice &slice, SpirvId block) const
        {
            for (const auto predicate : m_Blocks.at(block).controls)
            {
                slice.Add({predicate, {}});
            }
        }

        /// @brief 指针的动态下标能选择值. 形参指针身份本身没有读取其指向的对象内容.
        void AddAddressInputs(Slice &slice, SpirvId id) const
        {
            for (auto definition = m_Definitions.find(id); definition != m_Definitions.end();
                definition = m_Definitions.find(id))
            {
                const auto &instruction = Instruction(definition->second);
                if (instruction.op != spv::OpAccessChain && instruction.op != spv::OpInBoundsAccessChain &&
                    instruction.op != spv::OpCopyObject)
                {
                    break;
                }
                for (std::size_t i = 1; i < instruction.inputs.size(); ++i)
                {
                    slice.Add({instruction.inputs[i], {}});
                }
                id = instruction.inputs.front();
            }
        }

        /// @brief 复用被调用函数对指定结果的来源摘要, 在调用点继续解析实参值或调用前的内存内容.
        void ApplyCall(Slice &slice, const UsageInstruction &call, SpirvPoint point, SpirvLocation result)
        {
            for (const auto &source : Trace({call.inputs.front(), std::move(result)}))
            {
                if (m_Reads.contains(source.id))
                {
                    slice.sources.insert(source);
                }
                else
                {
                    const auto formal = m_Parameters.find(source.id);
                    const bool throughMemory = formal == m_Parameters.end() || formal->second;
                    slice.Add(MapArgument(call, source), throughMemory ? point : SpirvPoint{});
                }
            }
        }

        /// @brief 对读前状态逐路径寻找最近定义. 完整覆盖结束该路径, 部分写入保留其它分量的来源.
        void TraceMemory(Slice &slice, const UsageDemand &demand)
        {
            const auto &read = demand.location;
            if (!m_LocalMemory.contains(read.id) && !m_Parameters.contains(read.id) &&
                !m_SharedMemory.contains(read.id))
            {
                return;
            }
            // 动态读展开后仍保留选择值. 各位置遇到字面覆盖或同一次选择的写入才停止.
            for (std::size_t depth = 0; depth < read.path.size(); ++depth)
            {
                if (read.path[depth].index == DynamicComponent && RefineDemand(slice, read, depth, demand.point))
                {
                    return;
                }
            }
            const auto block = demand.point.block;
            const auto &data = m_Blocks.at(block);
            for (auto before = demand.point.before; before > 0; --before)
            {
                const SpirvPoint point{block, before - 1};
                const auto &instruction = Instruction(point);
                if (instruction.op == spv::OpStore || instruction.op == spv::OpCopyMemory)
                {
                    const auto write = Address(instruction.inputs.front());
                    if (write.id != read.id || !Overlap(write.path, read.path))
                    {
                        continue;
                    }
                    // 子需求重新经过本次写入, 让每个分量各自停在覆盖它的定义处.
                    if (write.path.size() > read.path.size() &&
                        RefineDemand(slice, read, read.path.size(), {block, before}))
                    {
                        return;
                    }
                    AddControls(slice, block);
                    AddAddressInputs(slice, instruction.inputs.front());
                    auto path = Suffix(read.path, write.path.size());
                    if (instruction.op == spv::OpStore)
                    {
                        slice.Add({instruction.inputs[1], std::move(path)});
                    }
                    else
                    {
                        auto source = Address(instruction.inputs[1]);
                        source.path = Append(std::move(source.path), path);
                        AddAddressInputs(slice, instruction.inputs[1]);
                        slice.Add(std::move(source), point);
                    }
                    if (Covers(write.path, read.path))
                    {
                        return;
                    }
                }
                else if (instruction.op == spv::OpFunctionCall)
                {
                    const auto function = instruction.inputs.front();
                    const auto &parameters = m_Functions.at(function).parameters;
                    bool covered = false;
                    // 摘要以形参或共享存储为起点, 保留调用点实际地址与读前状态.
                    for (const auto &write : Writes(function))
                    {
                        auto actual = MapArgument(instruction, write);
                        if (actual.id != read.id || !Overlap(actual.path, read.path))
                        {
                            continue;
                        }
                        if (actual.path.size() > read.path.size() &&
                            RefineDemand(slice, read, read.path.size(), {block, before}))
                        {
                            return;
                        }
                        AddControls(slice, block);
                        auto target = write;
                        target.path = Append(std::move(target.path), Suffix(read.path, actual.path.size()));
                        ApplyCall(slice, instruction, point, std::move(target));
                        const auto parameter = std::ranges::find(parameters, write.id);
                        const auto argumentBase = parameter == parameters.end() ? SpirvLocation{write.id, {}} :
                            Address(instruction.inputs[1 + static_cast<std::size_t>(parameter - parameters.begin())]);
                        // 子函数摘要也包含没有写入时的原形参值, 因而可以接管完整的读需求.
                        covered |= Covers(argumentBase.path, read.path) && Covers(actual.path, read.path);
                    }
                    if (covered)
                    {
                        return;
                    }
                }
            }
            for (const auto predecessor : data.predecessors)
            {
                slice.Add(read, {predecessor, m_Blocks.at(predecessor).instructions.size()});
            }
            if (data.predecessors.empty() && (m_Parameters.contains(read.id) || m_SharedMemory.contains(read.id)))
            {
                slice.sources.insert(read);
            }
        }

        /// @brief 展开 SSA 定义. Load 转为指令执行前的内存需求, 复合值按指令语义传递所需分量.
        void TraceValue(Slice &slice, const SpirvLocation &read)
        {
            if (m_Reads.contains(read.id))
            {
                slice.sources.insert(read);
            }
            if (m_Parameters.contains(read.id))
            {
                slice.sources.insert(read);
                return;
            }
            const auto definition = m_Definitions.find(read.id);
            if (definition == m_Definitions.end())
            {
                return;
            }
            const auto point = definition->second;
            const auto &instruction = Instruction(point);
            AddControls(slice, point.block);
            // 两个结果成员都逐分量取自同一个操作数. 移除成员下标后保留成员内的分量路径.
            if (instruction.glsl == GLSLstd450FrexpStruct || instruction.glsl == GLSLstd450ModfStruct)
            {
                slice.Add({instruction.inputs.back(), Suffix(read.path, 1)});
                return;
            }
            switch (instruction.op)
            {
            case spv::OpLoad:
            {
                auto address = Address(instruction.inputs.front());
                address.path = Append(std::move(address.path), read.path);
                slice.Add(std::move(address), point);
                AddAddressInputs(slice, instruction.inputs.front());
                break;
            }
            case spv::OpFunctionCall:
                ApplyCall(slice, instruction, point, {0, read.path});
                break;
            case spv::OpCompositeExtract:
                slice.Add({instruction.inputs.front(), Append(instruction.components, read.path)});
                break;
            case spv::OpCompositeConstruct:
                TraceConstruct(slice, instruction, read.path);
                break;
            case spv::OpCompositeInsert:
                if (Overlap(instruction.components, read.path))
                {
                    if (instruction.components.size() > read.path.size() &&
                        RefineDemand(slice, read, read.path.size()))
                    {
                        break;
                    }
                    slice.Add({instruction.inputs[0], Suffix(read.path, instruction.components.size())});
                }
                if (!Covers(instruction.components, read.path))
                {
                    slice.Add({instruction.inputs[1], read.path});
                }
                break;
            case spv::OpCopyObject:
                slice.Add({instruction.inputs.front(), read.path});
                break;
            case spv::OpVectorShuffle:
                TraceShuffle(slice, instruction, read.path);
                break;
            case spv::OpPhi:
                for (std::size_t i = 0; i < instruction.inputs.size(); i += 2)
                {
                    const auto predecessor = instruction.inputs[i + 1];
                    if (const auto edges = m_Successors.find(predecessor); edges != m_Successors.end() &&
                        std::ranges::find(edges->second, point.block) != edges->second.end())
                    {
                        AddControls(slice, predecessor);
                        if (edges->second.size() > 1)
                        {
                            slice.Add({m_Blocks.at(predecessor).instructions.back().inputs.front(), {}});
                        }
                        slice.Add({instruction.inputs[i], read.path});
                    }
                }
                break;
            case spv::OpSelect:
                if (instruction.inputs[1] != instruction.inputs[2])
                {
                    slice.Add({instruction.inputs[0], OperandLane(instruction.inputs[0],
                        VectorWidth(read.id), read.path)});
                }
                slice.Add({instruction.inputs[1], read.path});
                slice.Add({instruction.inputs[2], read.path});
                break;
            default:
            {
                // 空路径会把整个操作数加入工作表. 同宽向量使用已识别的逐分量指令时才沿用所需下标.
                const auto width = read.path.empty() || !IsComponentWise(instruction) ? 1 : VectorWidth(read.id);
                for (const auto input : instruction.inputs)
                {
                    slice.Add({input, OperandLane(input, width, read.path)});
                }
                break;
            }
            }
        }

        /// @brief 对已知结果分量保留同宽向量操作数的分量, 标量参数仍整体使用.
        [[nodiscard]] ComponentPath OperandLane(SpirvId input, std::uint32_t width, const ComponentPath &path) const
        {
            return width > 1 && path.size() == 1 && path.front().index < width && VectorWidth(input) == width ?
                path : ComponentPath{};
        }

        [[nodiscard]] std::uint32_t VectorWidth(SpirvId value) const
        {
            const auto type = m_ValueTypes.find(value);
            if (type != m_ValueTypes.end())
            {
                const auto *shape = CompositeType(type->second);
                if (shape && shape->op == spv::OpTypeVector)
                {
                    return shape->count;
                }
            }
            return 1;
        }

        /// @brief 复合值的单个成员只需求其来源. 向量构造允许一个参数提供多个连续分量.
        void TraceConstruct(Slice &slice, const UsageInstruction &instruction, const ComponentPath &path) const
        {
            if (path.empty() || path.front().index == DynamicComponent)
            {
                for (const auto input : instruction.inputs)
                {
                    slice.Add({input, {}});
                }
                return;
            }
            const bool vector = VectorWidth(instruction.result) > 1;
            auto component = path.front().index;
            for (const auto input : instruction.inputs)
            {
                const auto width = vector ? VectorWidth(input) : 1;
                if (component < width)
                {
                    slice.Add({input, width > 1 ? ComponentPath{component} : Suffix(path, 1)});
                    return;
                }
                component -= width;
            }
        }

        /// @brief 按重排后的分量确定来源, 跳过 SPIR-V 中明确为 undef 的分量.
        void TraceShuffle(Slice &slice, const UsageInstruction &instruction, const ComponentPath &path) const
        {
            const auto first = VectorWidth(instruction.inputs[0]);
            const auto add = [&](std::uint32_t component)
            {
                if (component != DynamicComponent)
                {
                    slice.Add(component < first ? SpirvLocation{instruction.inputs[0], {component}} :
                        SpirvLocation{instruction.inputs[1], {component - first}});
                }
            };
            if (path.empty() || path.front().index == DynamicComponent)
            {
                for (const auto component : instruction.components)
                {
                    add(component.index);
                }
            }
            else if (path.front().index < instruction.components.size())
            {
                add(instruction.components[path.front().index].index);
            }
        }

        /// @brief 从可达返回点追踪一个函数结果, 按函数与所需子对象缓存来源, 供多个调用点复用.
        [[nodiscard]] const Sources &Trace(const UsageTarget &target)
        {
            const auto [cached, inserted] = m_Summaries.try_emplace(target);
            if (!inserted)
            {
                return cached->second;
            }
            Slice slice;
            for (const auto block : m_Functions.at(target.function).blocks)
            {
                const auto &instructions = m_Blocks.at(block).instructions;
                const auto &terminator = instructions.back();
                if (terminator.op == spv::OpReturn || terminator.op == spv::OpReturnValue)
                {
                    if (target.result.id)
                    {
                        slice.Add(target.result, {block, instructions.size() - 1});
                    }
                    else if (terminator.op == spv::OpReturnValue)
                    {
                        slice.Add({terminator.inputs.front(), target.result.path});
                        AddControls(slice, block);
                    }
                }
            }
            while (!slice.pending.empty())
            {
                auto demand = std::move(slice.pending.back());
                slice.pending.pop_back();
                if (demand.point.block)
                {
                    TraceMemory(slice, demand);
                }
                else
                {
                    TraceValue(slice, demand.location);
                }
            }
            cached->second = std::move(slice.sources);
            return cached->second;
        }

        const SpirvSuccessors &m_Successors;
        const std::unordered_map<SpirvId, BufferMemberRead> &m_Reads;
        std::unordered_map<SpirvId, UsageBlock> m_Blocks;
        std::unordered_map<SpirvId, UsageFunction> m_Functions;
        std::unordered_map<SpirvId, SpirvPoint> m_Definitions;
        std::unordered_map<SpirvId, std::uint32_t> m_Constants;
        std::unordered_map<SpirvId, SpirvId> m_ValueTypes;
        std::unordered_map<SpirvId, UsageComposite> m_Composites;
        std::unordered_map<SpirvId, SpirvId> m_PointeeTypes;
        std::unordered_map<SpirvId, bool> m_Parameters;
        std::unordered_set<SpirvId> m_LocalMemory, m_SharedMemory, m_IndirectLocals;
        std::unordered_map<SpirvId, bool> m_RepeatingBlocks;
        std::unordered_map<SpirvId, ComponentIndex> m_Indices;
        std::map<std::pair<SpirvId, SpirvId>, bool> m_SelectorMatches;
        std::unordered_map<SpirvId, SpirvLocation> m_Addresses;
        std::map<UsageTarget, Sources> m_Summaries;
    };

    std::vector<BufferMemberRead> FindLiveBufferReads(const std::vector<std::uint32_t> &words,
        const SpirvSuccessors &successors, std::uint32_t entry, std::span<const std::uint32_t> outputs,
        const std::unordered_map<std::uint32_t, BufferMemberRead> &reads)
    {
        if (reads.empty() || outputs.empty())
        {
            return {};
        }
        FragmentUsage usage(successors, reads);
        usage.Parse(words);
        return usage.FindReads(entry, outputs);
    }
}
