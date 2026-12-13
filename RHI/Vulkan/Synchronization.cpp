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
/// @brief 已提交尾部只在队列接受时替换. 录制内的依赖随操作发出, 跨列表入口由提交顺序决定.
/// 资源保存最近一次接受的访问历史. Packet 在本地收集首用与末态, Prefix 用提交顺序把两者连接.

#include <algorithm>
#include <iterator>
#include "../Common/Transfer.hpp"

namespace Physara::RHI::Vulkan
{
    /// @brief 在请求边界拆分原有区间, 未访问过的部分以空访问表示.
    template <class T> static auto Split(std::map<uint64_t, T> &ranges, uint64_t pos)
    {
        auto it = ranges.lower_bound(pos);
        if (it != ranges.end() && it->first == pos)
        {
            return it;
        }
        return ranges.emplace_hint(it, pos, it == ranges.begin() ? T{} : std::prev(it)->second);
    }
    // 汇总需要覆盖的阶段和访问类型, 保持调用方已选定的布局.
    static void Include(Access &into, const Access &next)
    {
        into.stages |= next.stages;
        into.mask |= next.mask;
        into.writes |= next.writes;
        into.reads = into.reads | next.reads;
    }
    /// @brief 读后读只累加域. 写覆盖此前的访问, 但仍需保留该写供之后不同读取域建立可见性.
    static void Advance(Access &current, const Access &next)
    {
        if (next.writes)
        {
            current = next;
        }
        else
        {
            if (current.layout != next.layout)
            {
                // 旧布局下满足的读域不能直接沿用. 保留写入和阶段历史, 后续仍要处理其它域和读后写.
                current.reads = State::Unknown;
            }
            Include(current, next);
            current.layout = next.layout;
        }
    }

    // 将用途翻译成同步 2 的阶段, 访问掩码和布局. 存储读写方向由活动接口补充.
    static Access Describe(State state, TextureImpl *image, StorageAccess storage)
    {
        Access out;
        auto add = [&](State bit, VkPipelineStageFlags2 stage, VkAccessFlags2 mask, bool write = false) {
            if ((state & bit) != 0)
            {
                out.stages |= stage;
                out.mask |= mask;
                out.writes |= write;
            }
        };
        constexpr auto shaders = VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT |
                                 VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        constexpr auto depth =
            VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        add(State::CopySource, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
        add(State::CopyDest, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, true);
        add(State::RenderTarget, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, true);
        add(State::DepthRead, depth, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT);
        add(State::DepthWrite, depth,
            VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, true);
        add(State::VertexBuffer, VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT, VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT);
        add(State::IndexBuffer, VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT, VK_ACCESS_2_INDEX_READ_BIT);
        add(State::IndirectArgument, VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT, VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT);
        add(State::ConstantBuffer, shaders, VK_ACCESS_2_UNIFORM_READ_BIT);
        add(State::PixelShaderResource, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_READ_BIT);
        add(State::NonPixelShaderResource,
            VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
            VK_ACCESS_2_SHADER_READ_BIT);
        VkAccessFlags2 access = storage == StorageAccess::Write ? 0 : VK_ACCESS_2_SHADER_STORAGE_READ_BIT;
        if (storage != StorageAccess::Read)
        {
            access |= VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        }
        add(State::UnorderedAccess, shaders, access, storage != StorageAccess::Read);
        add(State::Common, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
            VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT, true);
        // 呈现是外部消费. 图尾在此交回布局, 窗口等待由整批提交承担.
        // Present 不产生着色器读权限. 保留交回的布局, 后继取得由提交等待与首用前缀衔接.
        if (image && image->window && state == State::Present)
        {
            out.stages = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
            out.layout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
            out.reads = state;
            return out;
        }
        Require(out.stages != 0, "unsupported resource state");
        if (!out.writes)
        {
            out.reads = state;
        }
        // 布局须和视图的描述符或附件解释一致. 仅采样的 D32 没有深度附件用途.
        if (image)
        {
            if (state == State::Common)
            {
                out.layout = image->CommonLayout(true);
            }
            else if (state == State::CopyDest)
            {
                out.layout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
            }
            else if (state == State::CopySource)
            {
                out.layout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
            }
            else if (state == State::UnorderedAccess)
            {
                out.layout = VK_IMAGE_LAYOUT_GENERAL;
            }
            else if (state == State::RenderTarget)
            {
                out.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            }
            else if (state == State::DepthWrite)
            {
                out.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
            }
            else
            {
                Require(!(state & ~(State::DepthRead | State::ShaderResource)), "invalid image state combination");
                out.layout = image->desc.format == Format::D32 && image->desc.isRenderTarget
                                 ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL
                                 : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            }
        }
        return out;
    }

    /// @brief 一个物理范围的依赖. 前序没有写且布局相同的纯读不产生屏障.
    static void Emit(Packet &work, VkCommandBuffer cmd, const Usage &use, uint64_t begin, uint64_t end,
                     const Access &before, const Access &after)
    {
        const bool transition = use.texture && before.layout != after.layout;
        // 只有本次要求的全部读域都已满足时才可省去重复依赖. 布局转换与后写仍需单独排序.
        const bool visible = after.reads != State::Unknown && (before.reads & after.reads) == after.reads;
        if (!transition && (!before.stages || (!after.writes && (!before.writes || visible))))
        {
            return;
        }
        // 主缓冲可能正在绘制, 入口缓冲只记录衔接依赖. 两者共用范围和掩码规则.
        if (cmd == work.cmd)
        {
            work.EndRendering();
        }
        VkDependencyInfo info{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        VkImageMemoryBarrier2 image{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
        VkBufferMemoryBarrier2 buffer{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2};
        auto setup = [&](auto &b) {
            b.srcStageMask = before.stages;
            b.srcAccessMask = before.mask;
            b.dstStageMask = after.stages;
            b.dstAccessMask = after.mask;
            b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        };
        if (auto *t = use.texture)
        {
            setup(image);
            image.oldLayout = before.layout;
            image.newLayout = after.layout;
            image.image = t->image;
            // 录制端逐个子资源登记. 此处把线性编号还原为图像原生的层和 mip.
            const auto levels = t->desc.mipLevels;
            image.subresourceRange = {VkImageAspectFlags(t->desc.format == Format::D32 ? VK_IMAGE_ASPECT_DEPTH_BIT
                                                                                       : VK_IMAGE_ASPECT_COLOR_BIT),
                                      static_cast<uint32_t>(begin % levels), 1, static_cast<uint32_t>(begin / levels),
                                      1};
            info.imageMemoryBarrierCount = 1;
            info.pImageMemoryBarriers = &image;
        }
        else
        {
            setup(buffer);
            buffer.buffer = use.buffer->buffer;
            buffer.offset = begin;
            buffer.size = end - begin;
            info.bufferMemoryBarrierCount = 1;
            info.pBufferMemoryBarriers = &buffer;
        }
        work.owner.vk.cmdPipelineBarrier2(cmd, &info);
        ++work.owner.counts.barriers;
    }
    // 按两个端点切开已有区间. 每段的第一道依赖留到提交, 后续访问之间的依赖放在当前命令之前.
    void Packet::AccessRange(Usage &use, uint64_t start, uint64_t size, Access access)
    {
        auto &spans = use.ranges;
        auto first = Split(spans, start);
        auto end = Split(spans, start + size);
        for (auto i = first; i != end; ++i)
        {
            auto &cell = i->second;
            auto next = access;
            if (!cell.first.stages)
            {
                cell.first = next;
            }
            else
            {
                const auto uav = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT;
                // 开关只豁免纯 UAV 间的排序. 累计域中仍有复制读取时, 后写必须等待读取结束.
                const bool independent = !use.uav && cell.last.mask && !(cell.last.mask & ~uav) &&
                                         (next.mask & uav) && cell.last.layout == next.layout;
                if (independent)
                {
                    // 未建立可见性, 恢复排序后同一读域仍须看到先前写入.
                    next.reads = State::Unknown;
                }
                else
                {
                    Emit(*this, cmd, use, i->first, std::next(i)->first, cell.last, next);
                }
                // 入口还要覆盖本包内后续消费者, 但必须保留首用布局.
                Include(cell.first, next);
            }
            cell.replaced |= next.writes;
            Advance(cell.last, next);
        }
    }

    /// @brief 按真实提交顺序将首用与前序尾部衔接. 所有分配和冲突检查都在提交之前.
    /// @note 窗口的历史按实际图像保存. 首次转换可丢弃旧内容, 换槽再次取得时仍须接续已接受的布局.
    void Packet::Prefix(Transitions &batch)
    {
        // 上次准备可能因批内后项失败而中止. 重试时前序列表或已接受历史都可能改变, 须重算入口.
        if (prefixUsed)
        {
            CheckNative(owner.vk.resetCommandBuffer(prefix, 0), "vkResetCommandBuffer");
        }
        prefixUsed = true;
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        CheckNative(owner.vk.beginCommandBuffer(prefix, &begin), "vkBeginCommandBuffer(prefix)");
        for (auto &[resource, use] : uses)
        {
            auto &current = use.texture ? use.texture->history : use.buffer->history;
            auto [it, added] = batch.try_emplace(&current);
            auto &tail = it->second;
            // 后项继承前项推演出的结果. 只有本批首次见到该资源时才复制设备上的已接受历史.
            if (added)
            {
                tail.access = current;
                tail.permanent = use.texture ? use.texture->state.permanentState : use.buffer->state.permanentState;
            }
            if (tail.permanent != State::Unknown)
            {
                // 前项可能刚在本批声明永久用途. required 累计实际访问位, 不含仅供图交接的深度采样标记.
                Require((tail.permanent & use.required) == use.required &&
                            (use.permanent == State::Unknown || use.permanent == tail.permanent),
                        "permanent state conflict before submission");
            }
            if (use.permanent != State::Unknown)
            {
                tail.permanent = use.permanent;
            }
            if (use.buffer)
            {
                Require(use.buffer->access == HostAccess::Idle, "buffer unavailable at submit");
            }
            for (auto at = use.ranges.begin(); at != use.ranges.end(); ++at)
            {
                auto &cell = at->second;
                if (!cell.first.stages)
                {
                    continue;
                }
                // 当前录制的一段范围可能覆盖多个不同的前序访问, 须在前序的每个边界分别衔接.
                auto i = Split(tail.access, at->first), end = Split(tail.access, std::next(at)->first);
                for (; i != end; ++i)
                {
                    Emit(*this, prefix, use, i->first, std::next(i)->first, i->second, cell.first);
                    if (cell.replaced)
                    {
                        i->second = cell.last;
                    }
                    else
                    {
                        // 本包只读时保留此前写入, 供后继包中其它读取域建立可见性.
                        Advance(i->second, cell.last);
                    }
                }
            }
        }
        CheckNative(owner.vk.endCommandBuffer(prefix), "vkEndCommandBuffer(prefix)");
    }

    // 核对缓冲类型, 设备和主机占用. 提交边界还要确认存储能否交给设备.
    BufferImpl &Packet::Owned(Buffer *b)
    {
        auto *impl = dynamic_cast<BufferImpl *>(b);
        Require(impl && impl->storage.device.Get() == &owner && impl->access == HostAccess::Idle,
                "invalid buffer owner or host access");
        return *impl;
    }
    // 持有包装本身不能获得窗口访问权. 同一图像再次取得时序号已经不同.
    TextureImpl &Packet::Owned(Texture *t)
    {
        auto *impl = dynamic_cast<TextureImpl *>(t);
        Require(impl && impl->storage.device.Get() == &owner &&
                    (!impl->window || (windowTarget.Get() == impl && acquisition && impl->acquisition == acquisition)),
                "invalid texture owner or acquired image");
        return *impl;
    }
    // 按资源身份去重. 每包只占一次映射互斥计数, 在弃用或完成后独立归还.
    Usage &Packet::Track(BufferImpl &b)
    {
        auto [it, fresh] = uses.try_emplace(&b);
        if (fresh)
        {
            it->second.buffer = &b;
            it->second.hold = &b;
            ++b.reservations;
        }
        return it->second;
    }
    // 纹理引用覆盖历史中借用的原生身份, 同包多个子资源共享一个登记项.
    Usage &Packet::Track(TextureImpl &t)
    {
        // 登记附件访问或状态请求时也要核对授权. 即使本包已登记过该纹理, 宿主也可能已经撤权.
        if (t.window)
        {
            Owned(&t);
        }
        auto &item = uses[&t];
        item.texture = &t;
        item.hold = &t;
        return item;
    }

    /// @brief 整缓冲状态不扩大图授权. 结构化表也只在这里核对实际读取行.
    void Packet::Authorize(BufferImpl &b, BufferRange range, State state, StorageAccess storage)
    {
        if (!graph)
        {
            return;
        }
        for (const auto &grant : buffers)
        {
            if (grant.buffer != &b || (grant.state & state) != state || !CoversStorageAccess(grant.storage, storage))
            {
                continue;
            }
            if (range.byteOffset >= grant.range.byteOffset &&
                range.byteOffset + range.byteSize <= grant.range.byteOffset + grant.range.byteSize)
            {
                return;
            }
        }
        throw std::invalid_argument("missing graph buffer range or direction");
    }
    // 逐层逐级查找授权. 状态相容仍需匹配实际 aspect 和存储方向, 可由多条授权分别覆盖.
    void Packet::Authorize(TextureImpl &t, TextureSubresourceSet range, State state, StorageAccess storage)
    {
        if (!graph)
        {
            return;
        }
        for (uint32_t layer = range.baseArraySlice; layer < range.baseArraySlice + range.numArraySlices; ++layer)
        {
            for (uint32_t m = range.baseMipLevel; m < range.baseMipLevel + range.numMipLevels; ++m)
            {
                bool allowed = false;
                for (const auto &grant : textures)
                {
                    const auto &r = grant.range;
                    if (grant.texture == &t && (grant.state & state) == state &&
                        CoversStorageAccess(grant.storage, storage) &&
                        (grant.aspect == TextureAspect::All ||
                         grant.aspect ==
                             (t.desc.format == Format::D32 ? TextureAspect::Depth : TextureAspect::Color)) &&
                        m >= r.baseMipLevel && m - r.baseMipLevel < r.numMipLevels && layer >= r.baseArraySlice &&
                        layer - r.baseArraySlice < r.numArraySlices)
                    {
                        allowed = true;
                        break;
                    }
                }
                Require(allowed, "missing graph texture range, aspect or direction");
            }
        }
    }
    // 图授权和同步都使用本次访问的物理字节区间.
    void Packet::Use(BufferImpl &b, BufferRange range, State state, StorageAccess storage, bool internal)
    {
        Require(range.byteSize && range.byteOffset < b.desc.byteSize &&
                    range.byteSize <= b.desc.byteSize - range.byteOffset,
                "buffer use exceeds logical size");
        auto &use = Track(b);
        if (!internal)
        {
            if (automatic && dirty)
            {
                Commit();
            }
            Authorize(b, range, state, storage);
        }
        // 专用主机缓冲有固定传输方向, volatile 由版本槽负责. 普通缓冲另核对 Common 的整对象状态.
        if (!internal && !b.desc.isVolatile && b.desc.cpuAccess == CpuAccessMode::None)
        {
            if (automatic)
            {
                tracker.RequireBufferState(&b.state, state);
            }
            else
            {
                const auto current = use.permanent != State::Unknown         ? use.permanent
                                     : b.state.permanentState != State::Unknown ? b.state.permanentState
                                                                                : tracker.GetBufferState(&b.state);
                Require(!dirty && (current & state) == state, "explicit buffer state not committed");
            }
            Require(!tracker.HasErrors(), "buffer tracking failed");
            tracker.ClearBarriers();
        }
        use.required = use.required | state;
        AccessRange(use, range.byteOffset, range.byteSize, Describe(state, nullptr, storage));
    }
    // 先排除可能被 Resolve 裁短的越界. 外部操作检查权限, 内部转换只消费已确定的范围.
    void Packet::Use(TextureImpl &t, TextureSubresourceSet range, State state, StorageAccess storage, bool internal)
    {
        Require(Transfer::ExactRange(t.desc, range), "texture range out of bounds");
        range = range.Resolve(t.desc, false);
        if (!internal)
        {
            if (automatic && dirty)
            {
                Commit();
            }
            // 内部布局切换不读取颜色. 实际复制源和动态渲染 LOAD 必须看到本次取得的完整清除.
            Require(!t.window || windowCleared || state == State::CopyDest,
                    "window image read before full clear");
            Authorize(t, range, state, storage);
        }
        auto &use = Track(t);
        if (!internal && automatic)
        {
            tracker.RequireTextureState(&t.state, range, state);
        }
        Require(!tracker.HasErrors(), "texture tracking failed");
        // tracker 保留图尾查询所需的完整状态. 批次冲突检查和屏障使用同一份实际用途,
        // 包括 Commit 在没有绘制命令时兑现的纹理布局转换.
        const auto role = t.AccessState(state);
        use.required = use.required | role;
        const auto access = Describe(role, &t, storage);
        for (uint32_t layer = range.baseArraySlice; layer < range.baseArraySlice + range.numArraySlices; ++layer)
        {
            for (uint32_t m = range.baseMipLevel; m < range.baseMipLevel + range.numMipLevels; ++m)
            {
                if (!internal && !automatic)
                {
                    auto current = t.state.permanentState != State::Unknown
                                       ? t.state.permanentState
                                       : tracker.GetTextureSubresourceState(&t.state, layer, m);
                    Require(!dirty && (current & state) == state, "explicit image state not committed");
                }
                AccessRange(use, uint64_t(layer) * t.desc.mipLevels + m, 1, access);
            }
        }
        if (!internal)
        {
            tracker.ClearBarriers();
        }
    }

    /// @brief 显式提交与关闭恢复必须兑现图像布局. 缓冲依赖按实际使用的字节区间消费.
    void Packet::Commit()
    {
        Require(!tracker.HasErrors(), "invalid tracking");
        // 在清除待决表之前逐项解析纹理. 内部 Use 不得递归消费同一份待决表.
        for (const auto &change : tracker.GetTextureBarriers())
        {
            auto it = std::find_if(uses.begin(), uses.end(), [&](auto &pair) {
                auto *t = pair.second.texture;
                return t && &t->state == change.texture;
            });
            Require(it != uses.end(), "missing tracked image");
            auto range = change.entireTexture ? AllSubresources
                                              : TextureSubresourceSet(change.mipLevel, 1, change.arraySlice, 1);
            Use(*it->second.texture, range, change.stateAfter, StorageAccess::None, true);
        }
        tracker.ClearBarriers();
        // 即使没有纹理转换也要结束缓冲请求组. 下组首个读请求只继承前态, 不继承上组的并列读位.
        ++requestGroup;
        dirty = false;
    }
}
