/*
 * Copyright (c) 2014-2021, NVIDIA CORPORATION. All rights reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL
 * THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */
#include "CommandList.hpp"

/// @file
/// @brief 绑定当前请求的真实集合. 逻辑状态可重复使用, 版本偏移和访问权限每次重新计算.

#include <algorithm>
#include <array>

#include "Bindings.hpp"
#include "Pipeline.hpp"

namespace Physara::RHI::Vulkan
{
    // 切换执行类型前断开附件并撤销 push. 动态区域可沿用, 早先录制的对象仍由 holds 保活.
    void Packet::ClearExecution() noexcept
    {
        EndRendering();
        graphics = {};
        compute = {};
        active = nullptr;
        pushed = false;
    }

    /// @brief 只有同设备已验证的管线可建立候选. 引用随物理包保留, 切换状态不解除早先命令的依赖.
    static void Select(Packet &p, NativePipeline &pipeline, Resource *object, const BindingSetVector &sets)
    {
        Require(pipeline.owner.Get() == &p.owner, "foreign pipeline");
        if (auto issue = pipeline.CheckBindings({sets.data(), sets.size()}))
        {
            throw std::invalid_argument(*issue);
        }
        // 候选中的管线和集合都是借用指针. 关闭自动保活的集合由调用方另持到真实完成.
        p.holds.emplace_back(object);
        for (auto *set : sets)
        {
            if (set->GetDesc()->trackLiveness)
            {
                p.holds.emplace_back(set);
            }
        }
        p.active = &pipeline;
    }
    // 先撤销旧候选, 再核对计算管线与可选的间接参数缓冲. 此时还不发出调度.
    void Commands::SetComputeState(const ComputeState &state)
    {
        Record("SetComputeState", [&](Packet &p) {
            p.ClearExecution();
            auto *pipeline = dynamic_cast<ComputeImpl *>(state.pipeline);
            Require(pipeline, "missing compute pipeline");
            if (state.indirectParams)
            {
                Require(p.Owned(state.indirectParams).desc.isDrawIndirectArgs, "invalid dispatch arguments");
            }
            Select(p, *pipeline->native, pipeline, state.bindings);
            if (state.indirectParams)
            {
                p.holds.emplace_back(state.indirectParams);
            }
            p.compute = state;
        });
    }
    // 先按当前对象核对附件和深度写权限, 再保存绘制所需的管线, 几何和动态区域.
    // 此处保活 framebuffer. 真正进入动态渲染时再核对其中的窗口附件是否属于当前取得.
    void Commands::SetGraphicsState(const GraphicsState &state)
    {
        Record("SetGraphicsState", [&](Packet &p) {
            p.ClearExecution();
            auto *pipeline = dynamic_cast<GraphicsImpl *>(state.pipeline);
            Require(pipeline && !state.indirectCountBuffer && !state.shadingRateState.enabled,
                    "unsupported graphics state");
            Require(!AttachmentViews(*owner, state.framebuffer).empty() &&
                        pipeline->target == state.framebuffer->GetFramebufferInfo(),
                    "incompatible framebuffer");
            auto &depth = pipeline->desc.renderState.depthStencilState;
            Require(!(depth.depthTestEnable && depth.depthWriteEnable &&
                      state.framebuffer->GetDesc().depthAttachment.isReadOnly),
                    "depth write to read-only attachment");
            Select(p, *pipeline->native, pipeline, state.bindings);
            p.holds.emplace_back(state.framebuffer);
            if (state.indirectParams)
            {
                Require(p.Owned(state.indirectParams).desc.isDrawIndirectArgs, "invalid indirect arguments");
                p.holds.emplace_back(state.indirectParams);
            }
            if (state.indexBuffer.buffer)
            {
                Require(p.Owned(state.indexBuffer.buffer).desc.isIndexBuffer, "invalid index buffer");
                p.holds.emplace_back(state.indexBuffer.buffer);
            }
            // 同一槽只能提供一个绑定起点. 具体属性范围要等绘制参数和输入布局同时可见时计算.
            std::array<bool, MaxVertexAttributes> seen{};
            for (auto &v : state.vertexBuffers)
            {
                auto &b = p.Owned(v.buffer);
                Require(b.desc.isVertexBuffer && v.offset < b.desc.byteSize && v.slot < seen.size() && !seen[v.slot],
                        "invalid vertex stream");
                seen[v.slot] = true;
                p.holds.emplace_back(&b);
            }
            p.SetRegion(state.viewport);
            p.graphics = state;
        });
    }

    // 使用当前布局的声明阶段和完整字节数. 每次重新选择执行候选后须重新提供 push 数据.
    void Commands::SetPushConstants(const void *data, size_t size)
    {
        Record("SetPushConstants", [&](Packet &p) {
            Require(p.active && data && size && size == p.active->plan.push.size, "push range mismatch");
            owner->vk.cmdPushConstants(p.cmd, p.active->layout, p.active->plan.push.stageFlags, 0,
                                       static_cast<uint32_t>(size), data);
            p.pushed = true;
        });
    }

    /// @brief 受支持的模块只使用每个 binding 的首元素. 不活动的动态位置也需要一个合法偏移.
    static const Spirv::ShaderResource *ActiveResource(const NativePipeline &pipeline, uint32_t set,
                                                       const BoundItem &item)
    {
        if (item.element || item.type == ResourceType::PushConstants)
        {
            return nullptr;
        }
        for (auto &stage : pipeline.key.stages)
        {
            for (auto &r : stage->Resources())
            {
                if (r.key.set == set && r.key.binding == item.binding)
                {
                    return &r;
                }
            }
        }
        return nullptr;
    }
    // 两个视图的 mip 和层区间均相交才可能访问同一单元. 输入已展开全剩余哨兵.
    static bool Overlaps(const TextureSubresourceSet &a, const TextureSubresourceSet &b)
    {
        return a.baseMipLevel < b.baseMipLevel + b.numMipLevels && b.baseMipLevel < a.baseMipLevel + a.numMipLevels &&
               a.baseArraySlice < b.baseArraySlice + b.numArraySlices &&
               b.baseArraySlice < a.baseArraySlice + a.numArraySlices;
    }
    /// @brief 检查同次调用的别名. 同一子资源的只读采样可叠加, 不让单独的状态转换掩盖写反馈.
    static void CheckImageAlias(const Packet &p, const BoundItem &item, std::span<const BoundItem *const> used)
    {
        auto *t = static_cast<TextureImpl *>(item.resource.Get());
        if (auto *fb = p.graphics.framebuffer)
        {
            auto conflict = [&](const FramebufferAttachment &a) {
                return a.texture == t && Overlaps(item.view.range, a.subresources.Resolve(t->desc, true)) &&
                       (!a.isReadOnly || item.type == ResourceType::Texture_UAV);
            };
            auto &attachments = fb->GetDesc();
            for (auto &a : attachments.colorAttachments)
            {
                Require(!conflict(a), "color attachment feedback");
            }
            Require(!conflict(attachments.depthAttachment), "depth attachment feedback");
        }
        for (auto *r : used)
        {
            if (r->resource.Get() == t && Overlaps(item.view.range, r->view.range))
            {
                Require(item.type == ResourceType::Texture_SRV && r->type == ResourceType::Texture_SRV,
                        "conflicting image bindings");
            }
        }
    }
    /// @brief 索引表的描述符必须匹配绑定范围, 顶点/片元或计算读取只为执行器声明的各行建立依赖.
    static void ReadStructured(Packet &p, BufferImpl &b, BufferRange binding, State state)
    {
        bool indexed = false;
        bool ordinary = false;
        for (const auto &grant : p.buffers)
        {
            if (grant.buffer != &b || (grant.state & state) != state)
            {
                continue;
            }
            const auto row = grant.range;
            if (!grant.indexedBinding)
            {
                ordinary |= binding.byteOffset >= row.byteOffset && binding.byteSize <= row.byteSize &&
                            binding.byteOffset - row.byteOffset <= row.byteSize - binding.byteSize;
                continue;
            }
            if (*grant.indexedBinding != binding)
            {
                continue;
            }
            // 行偏移以缓冲起点计, 结构化元素的边界则相对本次描述符起点计算.
            Require(row.byteOffset >= binding.byteOffset && row.byteSize <= binding.byteSize &&
                        row.byteOffset - binding.byteOffset <= binding.byteSize - row.byteSize &&
                        (row.byteOffset - binding.byteOffset) % b.desc.structStride == 0 &&
                        row.byteSize % b.desc.structStride == 0,
                    "invalid indexed rows");
            p.Use(b, row, state);
            indexed = true;
        }
        if (ordinary)
        {
            // 普通授权可以直接覆盖整段. 索引行本身不能替另一张表的描述符授权.
            p.Use(b, binding, state);
        }
        else
        {
            Require(indexed, "missing graph structured binding");
        }
    }

    // 按原生 set 次序遍历, 从调用方集合向量取得实参. 每次消费都重新选择版本并登记实际读写.
    void Packet::Bind(NativePipeline &pipeline, const BindingSetVector &sets, VkPipelineBindPoint point)
    {
        Require(!pipeline.plan.push.size || pushed, "missing push constants");
        const State read =
            point == VK_PIPELINE_BIND_POINT_COMPUTE ? State::NonPixelShaderResource : State::ShaderResource;
        std::vector<const BoundItem *> used;
        for (uint32_t set = 0; set < pipeline.plan.count; ++set)
        {
            auto idx = pipeline.plan.indices[set];
            if (idx < 0)
            {
                continue;
            }
            // 每个非空 set 单独绑定, 空洞不消耗动态偏移. 集合内部已按 binding 和数组元素排好序.
            auto &bound = *static_cast<SetImpl *>(sets[idx]);
            std::array<uint32_t, MaxVolatileConstantBuffers> offsets{};
            uint32_t count = 0;
            for (auto &item : bound.items)
            {
                const auto *r = ActiveResource(pipeline, set, item);
                if (item.versionStride)
                {
                    Require(count < offsets.size(), "too many dynamic offsets");
                    auto &value = offsets[count++];
                    if (r)
                    {
                        auto &b = Owned(static_cast<BufferImpl *>(item.resource.Get()));
                        // 槽零是有效的首版. 只检查最新一次写入的有效前缀, 不允许用较早的长版本补足.
                        auto latest =
                            std::find_if(versions.rbegin(), versions.rend(), [&](auto &v) { return v.object == &b; });
                        Require(latest != versions.rend() && latest->size >= r->extent,
                                "missing volatile version or short prefix");
                        value = static_cast<uint32_t>(latest->slot * item.versionStride);
                        Authorize(b, {0, b.desc.byteSize}, State::ConstantBuffer, StorageAccess::None);
                    }
                    continue;
                }
                if (!r || item.type == ResourceType::Sampler)
                {
                    continue;
                }
                if (auto *t = dynamic_cast<TextureImpl *>(item.resource.Get()))
                {
                    CheckImageAlias(*this, item, used);
                    const bool storage = item.type == ResourceType::Texture_UAV;
                    Use(Owned(t), item.view.range, storage ? State::UnorderedAccess : read,
                        storage ? r->access : StorageAccess::None);
                }
                else
                {
                    auto &b = Owned(dynamic_cast<BufferImpl *>(item.resource.Get()));
                    const bool storage = item.type == ResourceType::StructuredBuffer_UAV;
                    // 同一缓冲可承载多个不相交的描述符. 同次执行的重叠存储访问不能靠命令间屏障解决.
                    for (auto *old : used)
                    {
                        if (old->resource.Get() == &b && (storage || old->type == ResourceType::StructuredBuffer_UAV))
                        {
                            auto &x = old->buffer;
                            auto &y = item.buffer;
                            Require(x.offset + x.range <= y.offset || y.offset + y.range <= x.offset,
                                    "conflicting storage intervals");
                        }
                    }
                    const BufferRange range{item.buffer.offset, item.buffer.range};
                    if (graph && item.type == ResourceType::StructuredBuffer_SRV)
                    {
                        ReadStructured(*this, b, range, read);
                    }
                    else
                    {
                        const auto state = storage ? State::UnorderedAccess
                                         : item.type == ResourceType::ConstantBuffer ? State::ConstantBuffer
                                                                                     : read;
                        Use(b, range, state, storage ? r->access : StorageAccess::None);
                    }
                }
                used.push_back(&item);
            }
            // 按实际发出的集合绑定计数. 一个集合可以包含多种资源和多个动态偏移.
            ++owner.counts.bindings;
            owner.vk.cmdBindDescriptorSets(cmd, point, pipeline.layout, set, 1, &bound.handle, count, offsets.data());
        }
        ++owner.counts.bindings;
        owner.vk.cmdBindPipeline(cmd, point, pipeline.handle);
    }

    // stride 是单条原生记录的字节数. 先扩宽再计算本次读取总长, 偏移不按元素换算.
    void Packet::Indirect(Buffer *params, uint32_t offset, uint32_t count, uint32_t stride)
    {
        auto &b = Owned(params);
        Require(b.desc.isDrawIndirectArgs && offset % 4 == 0 &&
                    count <= owner.adapter.properties.limits.maxDrawIndirectCount,
                "indirect offset, role or count");
        Use(b, {offset, uint64_t(count) * stride}, State::IndirectArgument);
    }
    // 直接调度按设备上限检查每轴. 间接调度只能核对记录的位置, 记录内容由生产者保证.
    void Packet::RunCompute(bool indirect, uint32_t x, uint32_t y, uint32_t z)
    {
        Require(active && compute.pipeline, "dispatch requires compute state");
        if (indirect)
        {
            Indirect(compute.indirectParams, x, 1, sizeof(DispatchIndirectArguments));
        }
        else
        {
            const auto &maxGroups = owner.adapter.properties.limits.maxComputeWorkGroupCount;
            Require(x <= maxGroups[0] && y <= maxGroups[1] && z <= maxGroups[2], "dispatch group count");
            if (!x || !y || !z)
            {
                return;
            }
        }
        // 即使绑定无需新依赖, 计算也必须在动态渲染域外进行.
        EndRendering();
        Bind(*active, compute.bindings, VK_PIPELINE_BIND_POINT_COMPUTE);
        // 只有准备成功且确实要发出的调度计一次. 间接参数对应的工作组数留在设备端.
        ++owner.counts.dispatches;
        if (indirect)
        {
            owner.vk.cmdDispatchIndirect(cmd, Owned(compute.indirectParams).buffer, x);
        }
        else
        {
            owner.vk.cmdDispatch(cmd, x, y, z);
        }
    }
    // 两种调度共用状态与绑定检查, 间接入口只提供参数缓冲内的字节起点.
    void Commands::Dispatch(uint32_t x, uint32_t y, uint32_t z)
    {
        Record("Dispatch", [&](Packet &p) { p.RunCompute(false, x, y, z); });
    }
    void Commands::DispatchIndirect(uint32_t offset)
    {
        Record("DispatchIndirect", [&](Packet &p) { p.RunCompute(true, offset, 0, 0); });
    }
}
