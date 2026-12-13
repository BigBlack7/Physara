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
/// @brief 直接状态请求与图接管协议. 两种入口只改变授权来源, 实际访问交给相同的物理录制.

#include "../Common/Transfer.hpp"
#include "Bindings.hpp"
#include "Window.hpp"

namespace Physara::RHI::Vulkan
{
    /// @brief 图内只有执行器持有接管凭据, 防止 Pass 改写同一份已检查的权限.
    static void Direct(Packet &work)
    {
        Require(!work.graph, "graph owns state requests");
    }
    // 开始跟踪只声明给定范围的前态. 用途请求进入 tracker, 永久声明还须留给整批冲突检查.
    static void TextureState(Packet &p, Texture *t, TextureSubresourceSet range, State state, bool begin,
                             bool permanent = false)
    {
        auto &tex = p.Owned(t);
        // 图尾和下次导入按公开状态逐位匹配. 资源角色与跨列表的永久约束只需要实际访问位.
        // Present 只用于本次借入图像的状态交接. 永久声明会跨越取得边界, 因而不能授予窗口图像.
        Require(!tex.window || !permanent, "window state cannot be permanent");
        const auto role = tex.AccessState(state);
        Require(state != State::Unknown && state != State::ResolveDest && state != State::ResolveSource &&
                    (ValidImageState(tex.desc, role) || (tex.window && role == State::Present)),
                "unsupported texture state");
        auto &use = p.Track(tex);
        Require(Transfer::ExactRange(tex.desc, range), "texture tracking range");
        if (begin)
        {
            // 图编译只能核对允许的状态集合. 交接时再与当前借入图像上一次接受的状态核对.
            Require(!tex.window || state == WindowEntry(tex), "window entry disagrees with accepted state");
            p.tracker.BeginTrackingTextureState(&tex.state, range, state);
            return;
        }
        // 本次声明, 本包待发布声明和已接受的永久状态都按实际用途检查. 同批前项的约束留给 Prefix.
        const bool fixed = permanent || use.permanent != State::Unknown || tex.state.permanentState != State::Unknown;
        if (permanent)
        {
            p.tracker.SetPermanentTextureState(&tex.state, range, role);
            use.permanent = role;
        }
        else
        {
            p.tracker.RequireTextureState(&tex.state, range, fixed ? role : state);
        }
        // 永久用途通过包含检查后 Common 不再转换. 同一采样布局下, 仍须按本次请求登记图交接标记.
        // 先验证永久权限, 再只更新所选单元的已知状态, 不为标记变化发出虚假的附件访问.
        if (fixed && !p.tracker.HasErrors() && tex.desc.format == Format::D32 && !tex.desc.isRenderTarget &&
            (role & State::ShaderResource) != 0)
        {
            p.tracker.BeginTrackingTextureState(&tex.state, range, state);
        }
        use.required = use.required | role;
        p.dirty = true;
    }
    // 缓冲在 Common 中按整对象跟踪. 具体消费的字节区间由后续命令另行登记.
    static void BufferState(Packet &p, Buffer *b, State state, bool begin, bool permanent = false)
    {
        auto &buf = p.Owned(b);
        // 显式调用方或图执行器可一次请求联合复制状态. 此例外只适用于普通设备缓冲的本次用途.
        // 前态, 永久声明及下方的顺序请求仍走原有规则. CopyBuffer 另查两端的精确授权和重叠.
        const bool copyPair = !begin && !permanent && state == (State::CopySource | State::CopyDest) &&
                              !buf.desc.isVolatile && buf.desc.cpuAccess == CpuAccessMode::None;
        Require(state != State::Unknown && (copyPair || ValidBufferState(buf.desc, state)), "unsupported buffer state");
        auto &use = p.Track(buf);
        if (begin)
        {
            p.tracker.BeginTrackingBufferState(&buf.state, state);
            // 前态用于比较下一次请求, 不能作为本组并列读取的依据.
            use.bufferGroup = 0;
            return;
        }
        // 只合并本组已请求的相容读. 即使首次请求与原状态相同, 它也须约束后续消费.
        // 写入, Common 和永久声明都是该缓冲自己的顺序边界, 不应提前提交其它资源.
        if (!permanent && use.bufferGroup == p.requestGroup)
        {
            const auto combined = p.tracker.GetBufferState(&buf.state) | state;
            if (ValidBufferState(buf.desc, combined))
            {
                state = combined;
            }
        }
        if (permanent)
        {
            p.tracker.SetPermanentBufferState(&buf.state, state);
            use.permanent = state;
        }
        else
        {
            p.tracker.RequireBufferState(&buf.state, state);
        }
        // Vulkan 缓冲没有待转换的布局. 同步按实际命令的字节区间发出, 不再交给 Common 跨请求合并.
        p.tracker.ClearBufferBarriers();
        use.bufferGroup = p.requestGroup;
        use.required = use.required | state;
        p.dirty = true;
    }
    // 切换用途来源前须处理完原有请求, 图执行期间只允许接管者切换.
    void Commands::SetEnableAutomaticBarriers(bool enable)
    {
        Record("SetEnableAutomaticBarriers", [&](Packet &p) {
            Direct(p);
            Require(!p.dirty, "uncommitted states");
            p.automatic = enable;
        });
    }
    // 分别设置物理排序开关和抽象依赖策略, 开关本身不等同于一次访问.
    void Commands::SetEnableUavBarriersForTexture(Texture *t, bool enable)
    {
        Record("Texture UAV ordering", [&](Packet &p) {
            Direct(p);
            auto &obj = p.Owned(t);
            p.Track(obj).uav = enable;
            p.tracker.SetEnableUavBarriersForTexture(&obj.state, enable);
        });
    }
    void Commands::SetEnableUavBarriersForBuffer(Buffer *b, bool enable)
    {
        Record("Buffer UAV ordering", [&](Packet &p) {
            Direct(p);
            auto &obj = p.Owned(b);
            p.Track(obj).uav = enable;
            p.tracker.SetEnableUavBarriersForBuffer(&obj.state, enable);
        });
    }
    // 已知前态只影响本次跟踪, 不会替代实际命令的访问记录或发布资源状态.
    void Commands::BeginTrackingTextureState(Texture *obj, TextureSubresourceSet range, State state)
    {
        Record("BeginTrackingTextureState", [&](Packet &p) {
            Direct(p);
            TextureState(p, obj, range, state, true);
        });
    }
    void Commands::BeginTrackingBufferState(Buffer *obj, State state)
    {
        Record("BeginTrackingBufferState", [&](Packet &p) {
            Direct(p);
            BufferState(p, obj, state, true);
        });
    }
    // 普通和永久用途共用角色与归属检查. 永久声明只有在队列接受后才能约束后续录制.
    void Commands::SetTextureState(Texture *obj, TextureSubresourceSet range, State state)
    {
        Record("SetTextureState", [&](Packet &p) {
            Direct(p);
            TextureState(p, obj, range, state, false);
        });
    }
    void Commands::SetBufferState(Buffer *obj, State state)
    {
        Record("SetBufferState", [&](Packet &p) {
            Direct(p);
            BufferState(p, obj, state, false);
        });
    }
    void Commands::SetPermanentTextureState(Texture *obj, State state)
    {
        Record("SetPermanentTextureState", [&](Packet &p) {
            Direct(p);
            TextureState(p, obj, AllSubresources, state, false, true);
        });
    }
    void Commands::SetPermanentBufferState(Buffer *obj, State state)
    {
        Record("SetPermanentBufferState", [&](Packet &p) {
            Direct(p);
            BufferState(p, obj, state, false, true);
        });
    }
    // 直接调用与图内提交走同一物理入口. Pass 不能自行刷新执行器的待决表.
    void Commands::CommitBarriers()
    {
        Record("CommitBarriers", [](Packet &p) {
            Direct(p);
            p.Commit();
        });
    }
    // 返回当前录制跟踪到的状态. 查询不建立访问, 也不能证明初始内容可读.
    State Commands::GetTextureSubresourceState(Texture *t, ArraySlice layer, MipLevel mip)
    {
        State state{};
        Record("GetTextureSubresourceState", [&](Packet &p) {
            auto &obj = p.Owned(t);
            state = p.tracker.GetTextureSubresourceState(&obj.state, layer, mip);
        });
        return state;
    }
    State Commands::GetBufferState(Buffer *b)
    {
        State state{};
        Record("GetBufferState", [&](Packet &p) {
            auto &obj = p.Owned(b);
            state = p.tracker.GetBufferState(&obj.state);
        });
        return state;
    }
    /// @brief 依本次绑定角色请求状态. 同一缓冲的其它创建用途不改变当前描述符的读写类型.
    void Commands::SetResourceStatesForBindingSet(BindingSet *set)
    {
        Record("SetResourceStatesForBindingSet", [&](Packet &p) {
            Direct(p);
            auto *own = dynamic_cast<SetImpl *>(set);
            Require(own && own->layout->owner.Get() == owner.Get(), "binding set owner");
            for (const auto &item : own->items)
            {
                if (auto *t = dynamic_cast<TextureImpl *>(item.resource.Get()))
                {
                    TextureState(
                        p, t, item.view.range,
                        item.type == ResourceType::Texture_UAV ? State::UnorderedAccess : State::ShaderResource, false);
                }
                else if (auto *b = dynamic_cast<BufferImpl *>(item.resource.Get()))
                {
                    if (!b->desc.isVolatile)
                    {
                        BufferState(p, b,
                                    item.type == ResourceType::ConstantBuffer         ? State::ConstantBuffer
                                    : item.type == ResourceType::StructuredBuffer_UAV ? State::UnorderedAccess
                                                                                      : State::ShaderResource,
                                    false);
                    }
                }
            }
        });
    }
    /// @brief 每个对象在一份录制中共享同一观察. 先前已接受的快照只补充本次未触及的单元.
    std::shared_ptr<const GraphicsResourceUse> Commands::ObserveResource(Device &device, Resource &resource,
                                                                         const GraphicsResourceUse *prior)
    {
        std::shared_ptr<const GraphicsResourceUse> result;
        Record("ObserveResource", [&](Packet &p) {
            Require(&device == owner.Get() && m_Claim, "observation requires immediate owner");
            auto *t = dynamic_cast<TextureImpl *>(&resource);
            auto &use = t ? p.Track(p.Owned(t)) : p.Track(p.Owned(dynamic_cast<BufferImpl *>(&resource)));
            if (!use.observation)
            {
                auto stamp =
                    std::make_shared<GraphicsResourceUse>(t ? size_t(t->desc.mipLevels) * t->desc.arraySize : 1);
                // 未接受的状态不能作为下次初态. 这里只复制同一存储的旧状态值, 不继承其票据.
                if (prior && prior->ticket && prior->states.size() == stamp->states.size())
                {
                    stamp->states = prior->states;
                }
                stamp->recording = p.recording;
                stamp->hasExternalOwners = [](Resource &obj, unsigned long holds) noexcept {
                    return obj.GetRefCount() > holds;
                };
                use.observation = std::move(stamp);
            }
            result = use.observation;
        });
        return result;
    }
    // 先核对设备, 即时占用和待决用途. 图只借用当前物理录制, 不接管关闭或提交.
    uint64_t Commands::BeginGraphManaged(Device &device)
    {
        if (&device != owner.Get() || !m_Claim || !packet || packet->invalid || packet->dirty || !packet->automatic ||
            !owner->queue->OnThread() || !owner->Ready())
        {
            return 0;
        }
        RevokeGraphPipelineState();
        packet->automatic = false;
        // 同一包可以顺序执行多张图. 记住本图的读回起点, 归还时只处理此后的候选.
        packet->graphBegin = packet->downloads.size();
        packet->graph = true;
        return packet->recording;
    }
    // 先撤销图权限并归还模式, 再判断本图的读回能否进入待完成集合. 归还本身不交付 CPU 数据.
    bool Commands::EndGraphManaged(uint64_t id, bool success) noexcept
    {
        if (!packet || !packet->graph || packet->recording != id || !owner->queue->OnThread())
        {
            return false;
        }
        auto &p = *packet;
        RevokeGraphUses();
        RevokeGraphPipelineState();
        p.graph = false;
        p.automatic = true;
        if (p.dirty || owner->Lost())
        {
            p.invalid = true;
        }
        if (success && !p.invalid)
        {
            for (size_t i = p.graphBegin; i < p.downloads.size(); ++i)
            {
                p.downloads[i].publish = true;
            }
        }
        return !p.invalid && !p.closed && owner->Ready();
    }
    // 以下入口仅由 GraphRecording 借用. 登记前态和请求合并状态沿用直接路径的检查.
    void Commands::TrackGraphTexture(Texture &t, TextureSubresourceSet range, State state)
    {
        Record("TrackGraphTexture", [&](Packet &p) { TextureState(p, &t, range, state, true); });
    }
    void Commands::TrackGraphBuffer(Buffer &b, State state)
    {
        Record("TrackGraphBuffer", [&](Packet &p) { BufferState(p, &b, state, true); });
    }
    void Commands::RequestGraphTexture(Texture &t, TextureSubresourceSet range, State state)
    {
        Record("RequestGraphTexture", [&](Packet &p) { TextureState(p, &t, range, state, false); });
    }
    void Commands::RequestGraphBuffer(Buffer &b, State state)
    {
        Record("RequestGraphBuffer", [&](Packet &p) { BufferState(p, &b, state, false); });
    }
    // 先消费状态请求, 再复制本次消费的精确权限. 合并状态不能代替授权表.
    void Commands::CommitGraphUses(std::span<const GraphTextureUse> images, std::span<const GraphBufferUse> ranges)
    {
        Record("CommitGraphUses", [&](Packet &p) {
            p.Commit();
            // 替换授权本身就是阶段边界, 即使没有布局转换也必须重新核对下一次绘制的附件.
            p.EndRendering();
            p.textures.assign(images.begin(), images.end());
            p.buffers.assign(ranges.begin(), ranges.end());
        });
    }
    // 阶段交界结束可用的渲染域, 保留物理访问历史和已经取得的强引用.
    void Commands::RevokeGraphUses() noexcept
    {
        if (packet)
        {
            if (!packet->invalid && !owner->Lost())
            {
                packet->EndRendering();
            }
            packet->textures.clear();
            packet->buffers.clear();
        }
    }
    // 候选失效独立于阶段授权. 仍可录制时清除执行状态, 失效后不发原生恢复命令.
    void Commands::RevokeGraphPipelineState() noexcept
    {
        if (packet && !packet->invalid && !owner->Lost())
        {
            packet->ClearExecution();
        }
    }
}
