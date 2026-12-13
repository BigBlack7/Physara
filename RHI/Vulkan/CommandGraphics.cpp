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
/// @brief 动态渲染的起止点由实际绘制和域外命令决定. 视口变换与 PSO 的正面定义配对.
/// 绘制前按输入频率核对几何访问. 直接参数确定的范围逐段登记, GPU 选择的元素按授权求交.

#include <algorithm>
#include <array>
#include <bit>
#include <optional>
#include <span>
#include "Pipeline.hpp"
#include "Shader.hpp"

namespace Physara::RHI::Vulkan
{
    // 支持一组动态区域. 分别保留未传入的视口和裁剪, 首次使用所需的值在 Render 检查.
    void Packet::SetRegion(const ViewportState &region)
    {
        Require(region.viewports.size() <= 1 && region.scissorRects.size() <= 1, "multiple viewports unsupported");
        if (!region.viewports.empty())
        {
            const auto &v = region.viewports[0];
            const auto &limits = owner.adapter.properties.limits;
            const auto w = v.maxX - v.minX, h = v.maxY - v.minY;
            Require(w > 0 && h > 0 && w <= float(limits.maxViewportDimensions[0]) &&
                        h <= float(limits.maxViewportDimensions[1]) && v.minX >= limits.viewportBoundsRange[0] &&
                        v.minY >= limits.viewportBoundsRange[0] && v.maxX <= limits.viewportBoundsRange[1] &&
                        v.maxY <= limits.viewportBoundsRange[1] && v.minZ >= 0 && v.minZ <= 1 && v.maxZ >= 0 &&
                        v.maxZ <= 1,
                    "invalid viewport");
            // 公共坐标以左上为原点. 负高度以另一端为起点, 配合管线创建时已转换的正面定义.
            viewport = VkViewport{v.minX, v.maxY, w, -h, v.minZ, v.maxZ};
        }
        if (!region.scissorRects.empty())
        {
            auto r = region.scissorRects[0];
            Require(r.minX >= 0 && r.minY >= 0 && r.maxX >= r.minX && r.maxY >= r.minY, "invalid scissor");
            scissor = VkRect2D{{r.minX, r.minY}, {uint32_t(r.maxX - r.minX), uint32_t(r.maxY - r.minY)}};
        }
    }

    /// @brief LOAD 保留先前清除和同一附件早先的绘制. Store 后传输或依赖可以安全断开作用域.
    void Packet::Render()
    {
        auto &fb = *graphics.framebuffer;
        auto &info = fb.GetFramebufferInfo();
        const auto &raster = graphics.pipeline->GetDesc().renderState.rasterState;
        Require(viewport && (!raster.scissorEnable || scissor), "missing draw viewport or scissor");
        if (!rendering)
        {
            // 视图次序由帧缓冲固定. 尺寸和具体图像取自当前目标, 不从相容管线的首次创建对象取得.
            auto views = AttachmentViews(owner, &fb);
            const auto &desc = fb.GetDesc();
            std::array<VkRenderingAttachmentInfo, MaxRenderTargets + 1> attachments{};
            const auto count = static_cast<uint32_t>(desc.colorAttachments.size());
            for (uint32_t i = 0; i < views.size(); ++i)
            {
                bool depth = i == count;
                auto &item = depth ? desc.depthAttachment : desc.colorAttachments[i];
                auto &t = Owned(item.texture);
                Use(t, item.subresources,
                    !depth            ? State::RenderTarget
                    : item.isReadOnly ? State::DepthRead
                                      : State::DepthWrite);
                auto &out = attachments[i];
                out.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
                out.imageView = views[i];
                out.imageLayout = !depth            ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
                                  : item.isReadOnly ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL
                                                    : VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
                // 合成继续使用先前定义的颜色. 即使首次绘制也需前置写入, 借入窗口还要求本次取得已整幅清除.
                out.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
                // 只读深度没有需要写回的结果. STORE 本身会在晚深度阶段产生写访问,
                // 使同一只读范围的后继布局转换缺少写后写依赖.
                out.storeOp = depth && item.isReadOnly ? VK_ATTACHMENT_STORE_OP_NONE : VK_ATTACHMENT_STORE_OP_STORE;
            }
            VkRenderingInfo area{VK_STRUCTURE_TYPE_RENDERING_INFO};
            area.renderArea.extent = {info.width, info.height};
            area.layerCount = 1;
            area.colorAttachmentCount = count;
            area.pColorAttachments = attachments.data();
            if (desc.depthAttachment.texture)
            {
                area.pDepthAttachment = &attachments[count];
            }
            owner.vk.cmdBeginRendering(cmd, &area);
            rendering = true;
        }
        // 关闭裁剪的管线仍须设置动态 scissor, 此时覆盖当前目标的全部像素.
        VkRect2D clip = {{0, 0}, {info.width, info.height}};
        if (raster.scissorEnable)
        {
            clip = *scissor;
        }
        owner.vk.cmdSetViewport(cmd, 0, 1, &*viewport);
        owner.vk.cmdSetScissor(cmd, 0, 1, &clip);
        if (active->blendConstants)
        {
            auto color = graphics.blendConstantColor;
            const float values[]{color.r, color.g, color.b, color.a};
            owner.vk.cmdSetBlendConstants(cmd, values);
        }
    }

    /// @brief 一个索引或属性的取址规则. base 已包含缓冲绑定和属性偏移, 各字段均按字节计.
    struct GeometryElement
    {
        BufferImpl *buffer;
        uint64_t base, stride, width;
    };

    /// @brief 可完整取值的元素编号闭区间. 不同流在同一编号处的字节地址可以不同.
    struct ElementRange
    {
        uint64_t first{}, last = UINT64_MAX;
    };

    /// @brief 在剩余编号中查找单条授权可完整覆盖的最早一段. 图外以缓冲容量为界.
    /// @return 起点相同时选终点最远的一段. 未找到时返回空, 不跨授权空洞拼接属性.
    static std::optional<ElementRange> NextRange(const Packet &p, const GeometryElement &field, State role,
                                                 ElementRange remaining)
    {
        std::optional<ElementRange> next;
        const auto capacity = field.buffer->desc.byteSize;
        auto consider = [&](BufferRange range) {
            Require(range.byteOffset < capacity && range.byteSize <= capacity - range.byteOffset,
                    "invalid geometry grant");
            const auto end = range.byteOffset + range.byteSize;
            if (end <= field.base || field.width > end - field.base)
            {
                return;
            }
            // 授权起点可落在记录内部. 下界向上取整, 上界预留完整属性宽度. 零步长复用同一元素.
            auto span = remaining;
            if (range.byteOffset > field.base)
            {
                if (!field.stride)
                {
                    return;
                }
                const auto skip = range.byteOffset - field.base;
                span.first = (std::max)(span.first, skip / field.stride + (skip % field.stride != 0));
            }
            if (field.stride)
            {
                span.last = (std::min)(span.last, (end - field.base - field.width) / field.stride);
            }
            if (span.first <= span.last && (!next || span.first < next->first ||
                                            (span.first == next->first && span.last > next->last)))
            {
                next = span;
            }
        };
        if (!p.graph)
        {
            consider({0, capacity});
            return next;
        }
        for (const auto &grant : p.buffers)
        {
            if (grant.buffer == field.buffer && (grant.state & role) == role)
            {
                consider(grant.range);
            }
        }
        return next;
    }

    /// @brief 在同一组属性的编号空间求交, 再按各自的步长换回字节区间登记访问.
    /// @param fields 本次共用编号的属性, 或单独的索引流. 交集只覆盖本次传入的字段.
    /// @param remaining 直接索引绘制由基址和索引宽度限定候选范围. 间接绘制的首实例来自 32 位参数.
    /// @note 至少要找到一段交集. 具体使用哪些编号由 GPU 数据决定, 此处不回读记录.
    static void UseGeometry(Packet &p, State role, std::span<const GeometryElement> fields, ElementRange remaining = {})
    {
        bool found = false;
        for (;;)
        {
            auto common = remaining;
            for (const auto &field : fields)
            {
                const auto span = NextRange(p, field, role, remaining);
                if (!span)
                {
                    // 任一属性耗尽后不再有后续交集. 此前已登记的段仍然有效.
                    Require(found, "no common reachable geometry element");
                    return;
                }
                common.first = (std::max)(common.first, span->first);
                common.last = (std::min)(common.last, span->last);
            }
            if (common.first > common.last)
            {
                // 至少一条流的当前段已经结束. 跳到所有流都可能命中的最近编号, 不逐顶点搜索.
                remaining.first = common.first;
                continue;
            }
            for (const auto &field : fields)
            {
                const auto offset = field.base + common.first * field.stride;
                const auto bytes = (common.last - common.first) * field.stride + field.width;
                p.Use(*field.buffer, {offset, bytes}, role);
            }
            found = true;
            if (common.last == remaining.last)
            {
                return;
            }
            // 先判断是否到达闭区间末端再加一. 重叠授权的后半段可能还包含可读编号.
            remaining.first = common.last + 1;
        }
    }

    /// @brief 普通属性按分量对齐, 当前支持的打包格式按整个纹素对齐.
    static uint32_t VertexAlignment(const FormatInfo &info)
    {
        if (info.format == Format::R11G11B10_FLOAT)
        {
            return info.bytesPerBlock;
        }
        const auto components = info.hasRed + info.hasGreen + info.hasBlue + info.hasAlpha + info.hasDepth;
        return info.bytesPerBlock / components;
    }

    /// @brief 直接索引绘制已知有符号基址和无符号索引宽度. 先在有符号宽类型中求和,
    /// 再与非负顶点编号相交. 负基址可由较大的索引抵消, 不可直接转成无符号偏移.
    static ElementRange IndexedVertices(const Packet &p, uint32_t startVertex)
    {
        const int64_t vertexOffset = std::bit_cast<int32_t>(startVertex);
        const auto indexLimit = p.graphics.indexBuffer.format == Format::R16_UINT
                                    ? uint32_t(UINT16_MAX)
                                    : p.owner.adapter.properties.limits.maxDrawIndexedIndexValue;
        const auto first = (std::max)(int64_t{0}, vertexOffset);
        const auto last = vertexOffset + indexLimit;
        Require(last >= first, "no reachable indexed vertex");
        return {uint64_t(first), uint64_t(last)};
    }

    /// @brief 参数能确定的字节逐项核对授权. 索引和间接内容由生产者保证.
    void Packet::Geometry(bool indexed, const DrawArguments *direct)
    {
        if (indexed)
        {
            auto &idx = graphics.indexBuffer;
            auto &b = Owned(idx.buffer);
            uint32_t width = idx.format == Format::R16_UINT ? 2 : 4;
            Require((idx.format == Format::R16_UINT || idx.format == Format::R32_UINT) && idx.offset % width == 0 &&
                        idx.offset < b.desc.byteSize,
                    "index format or offset");
            // IB 偏移按字节给出. 首索引按元素宽度换算, baseVertex 只参与顶点可达性检查和原生绘制.
            const auto offset = idx.offset + (direct ? uint64_t(direct->startIndexLocation) * width : 0);
            const auto bytes = direct ? uint64_t(direct->vertexCount) * width : b.desc.byteSize - offset;
            Require(offset < b.desc.byteSize && bytes <= b.desc.byteSize - offset, "index range");
            if (direct)
            {
                Use(b, {offset, bytes}, State::IndexBuffer);
            }
            else
            {
                const GeometryElement indices{&b, offset, width, width};
                UseGeometry(*this, State::IndexBuffer, {&indices, 1});
            }
            owner.vk.cmdBindIndexBuffer(cmd, b.buffer, idx.offset,
                                        width == 2 ? VK_INDEX_TYPE_UINT16 : VK_INDEX_TYPE_UINT32);
            ++owner.counts.bindings;
        }
        auto *input = static_cast<InputLayoutImpl *>(graphics.pipeline->GetDesc().inputLayout.Get());
        if (!input)
        {
            return;
        }
        // AppendAttribute 限制展开后的位置总数, 每条原始声明只属于一条流, 在此至多占一项.
        // 顶点属性从前端写入, 实例属性从后端写入. 两端相遇时恰好用满数组.
        std::array<GeometryElement, MaxVertexAttributes> fields;
        size_t vertexEnd = 0;
        size_t instanceBegin = fields.size();
        for (auto &stream : input->streams)
        {
            auto it = std::ranges::find(graphics.vertexBuffers, stream.binding, &VertexBufferBinding::slot);
            Require(it != graphics.vertexBuffers.end(), "missing vertex stream");
            auto &b = Owned(it->buffer);
            auto available = b.desc.byteSize - it->offset;
            for (auto &field : input->source)
            {
                if (field.bufferIndex != stream.binding)
                {
                    continue;
                }
                // 直接绘制的实例和非索引顶点可按首项和数量定位. 直接索引绘制还给出了有符号顶点基址,
                // 具体取址取决于索引值. known 仅表示能否从参数算出完整的连续区间.
                const auto &format = GetFormatInfo(field.format);
                const auto span = uint64_t(field.arraySize) * format.bytesPerBlock;
                const auto alignment = VertexAlignment(format);
                const bool known = direct && (!indexed || field.isInstanced);
                const auto start =
                    known ? (field.isInstanced ? direct->startInstanceLocation : direct->startVertexLocation) : 0;
                const auto count = known ? (field.isInstanced ? direct->instanceCount : direct->vertexCount) : 1u;
                const auto first = uint64_t(start) * stream.stride + field.offset;
                const auto length = uint64_t(count - 1) * stream.stride + span;
                Require(first < available && length <= available - first, "vertex range");
                const auto address = it->offset + first;
                // 未知索引或间接参数可能命中任意后继元素, 因而步长也必须保持对齐.
                Require(address % alignment == 0 && ((known && count == 1) || stream.stride % alignment == 0),
                        "unaligned vertex attribute address or stride");
                if (known)
                {
                    Use(b, {address, length}, State::VertexBuffer);
                }
                else if (field.isInstanced)
                {
                    // 间接记录中的首实例和数量未知, 同一次绘制的所有实例属性必须能读取同一个实例.
                    fields[--instanceBegin] = {&b, address, stream.stride, span};
                }
                else
                {
                    fields[vertexEnd++] = {&b, address, stream.stride, span};
                }
            }
            owner.vk.cmdBindVertexBuffers(cmd, stream.binding, 1, &b.buffer, &it->offset);
            ++owner.counts.bindings;
        }
        // 只传入两端已填充的区间. 同组所有属性须有共同编号, 组间独立, 例如实例 2 可使用顶点 3 到 5.
        const std::span<const GeometryElement> attributes(fields);
        if (vertexEnd)
        {
            const auto candidates = direct ? IndexedVertices(*this, direct->startVertexLocation) : ElementRange{};
            UseGeometry(*this, State::VertexBuffer, attributes.first(vertexEnd), candidates);
        }
        if (instanceBegin < fields.size())
        {
            UseGeometry(*this, State::VertexBuffer, attributes.subspan(instanceBegin), {0, UINT32_MAX});
        }
    }
    // 在开启渲染前准备参数, 几何和集合. 这些访问本身可能要求中断上一个渲染域.
    void Packet::DrawBatch(bool indexed, const DrawArguments *direct, uint32_t offset, uint32_t count)
    {
        Require(active && graphics.pipeline, "draw requires graphics state");
        if (!count || (direct && (!direct->vertexCount || !direct->instanceCount)))
        {
            return;
        }
        const uint32_t stride = indexed ? sizeof(DrawIndexedIndirectArguments) : sizeof(DrawIndirectArguments);
        if (!direct)
        {
            Indirect(graphics.indirectParams, offset, count, stride);
        }
        Geometry(indexed, direct);
        Bind(*active, graphics.bindings, VK_PIPELINE_BIND_POINT_GRAPHICS);
        Render();
        // 每次原生 Draw 只计一次, 间接批次中的参数条数由 Renderer 独立记录.
        ++owner.counts.draws;
        if (direct)
        {
            if (indexed)
            {
                // 公共结构复用 vertexCount 作索引数量. 顶点基址按 Vk 的有符号字段传递.
                owner.vk.cmdDrawIndexed(cmd, direct->vertexCount, direct->instanceCount, direct->startIndexLocation,
                                        std::bit_cast<int32_t>(direct->startVertexLocation),
                                        direct->startInstanceLocation);
            }
            else
            {
                owner.vk.cmdDraw(cmd, direct->vertexCount, direct->instanceCount, direct->startVertexLocation,
                                 direct->startInstanceLocation);
            }
        }
        else
        {
            auto buf = static_cast<BufferImpl *>(graphics.indirectParams)->buffer;
            if (indexed)
            {
                owner.vk.cmdDrawIndexedIndirect(cmd, buf, offset, count, stride);
            }
            else
            {
                owner.vk.cmdDrawIndirect(cmd, buf, offset, count, stride);
            }
        }
    }
    // 四个入口只区分索引方式与参数来源. 直接绘制的参数只在本次同步调用期间借用.
    void Commands::Draw(const DrawArguments &args)
    {
        Record("Draw", [&](Packet &p) { p.DrawBatch(false, &args, 0, 1); });
    }
    void Commands::DrawIndexed(const DrawArguments &args)
    {
        Record("DrawIndexed", [&](Packet &p) { p.DrawBatch(true, &args, 0, 1); });
    }
    void Commands::DrawIndirect(uint32_t offset, uint32_t count)
    {
        Record("DrawIndirect", [&](Packet &p) { p.DrawBatch(false, nullptr, offset, count); });
    }
    void Commands::DrawIndexedIndirect(uint32_t offset, uint32_t count)
    {
        Record("DrawIndexedIndirect", [&](Packet &p) { p.DrawBatch(true, nullptr, offset, count); });
    }
}
