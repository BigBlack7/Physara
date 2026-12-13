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
/// @brief 以调用者的精确图像矩形进行传输. staging 使用独立方向的主机缓冲, 不把行尾填充当像素.

#include <algorithm>
#include <limits>
#include <numeric>

#include "../Common/Transfer.hpp"

namespace Physara::RHI::Vulkan
{
    // 当前格式表只有 D32 使用深度分量, 其它可传输格式均按颜色分量处理.
    static VkImageAspectFlags Aspect(const TextureDesc &d)
    {
        return d.format == Format::D32 ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT;
    }
    /// @brief 在 Resolve 做 mip 位移之前检查索引. 传输区间越界不得被裁短.
    static TextureSlice Resolve(const TextureDesc &d, const TextureSlice &source)
    {
        Require(d.sampleCount == 1 && d.depth == 1 && source.mipLevel < d.mipLevels &&
                    source.arraySlice < d.arraySize && !source.z,
                "invalid copy subresource");
        auto s = source.Resolve(d);
        const auto w = Transfer::MipSize(d.width, s.mipLevel), h = Transfer::MipSize(d.height, s.mipLevel);
        Require(s.depth == 1 && s.width && s.height && s.x < w && s.y < h && s.width <= w - s.x && s.height <= h - s.y,
                "invalid copy rectangle");
        return s;
    }
    // 从已解析的二维切片生成原生单层范围, tracker 单元和层内坐标, 三者共用同一 mip 与层.
    static VkImageSubresourceLayers Layers(const TextureDesc &d, const TextureSlice &s)
    {
        return {Aspect(d), s.mipLevel, s.arraySlice, 1};
    }
    static TextureSubresourceSet Cell(const TextureSlice &s)
    {
        return {s.mipLevel, 1, s.arraySlice, 1};
    }
    static VkOffset3D Origin(const TextureSlice &s)
    {
        return {int32_t(s.x), int32_t(s.y), 0};
    }

    /// @brief 每份 staging 存储共用一个主机缓冲, 每层每级分别登记上传准备情况或读回观察.
    class Staging final : public RefCounter<StagingTexture>
    {
      public:
        /// @brief offset 和 pitch 都以字节计. ready 记录上传切片的写入, download 跟踪读回请求, 接受与完成.
        struct Footprint
        {
            size_t offset, pitch;
            bool ready{};
            Packet::Readback download; ///< 只有最新请求与实际最后写入一致时才能交付.
        };
        explicit Staging(const TextureDesc &src) : desc(src) {}
        const TextureDesc &GetDesc() const override { return desc; }
        Footprint &At(const TextureSlice &s) { return cells[size_t(s.arraySlice) * desc.mipLevels + s.mipLevel]; }
        TextureDesc desc;
        BufferHandle backing;
        std::vector<Footprint> cells;
        Footprint *mapped{};
    };
    // 先查传输所需的格式与形状能力. 按层和 mip 规划缓冲位置, 全部足够才创建主机存储.
    StagingTextureHandle ResourceDevice::CreateStagingTexture(const TextureDesc &desc, CpuAccessMode mode)
    {
        return Prepare(*this, "CreateStagingTexture", [&] {
            Require(queue->OnThread() && Transfer::StagingTextureShape(desc) && desc.depth == 1 &&
                        (mode == CpuAccessMode::Read || mode == CpuAccessMode::Write) &&
                        ConvertFormat(desc.format) != VK_FORMAT_UNDEFINED,
                    "staging shape or direction");
            const auto image = InspectImage(adapter, {.format = desc.format,
                                                      .usage = TransferUsage,
                                                      .width = desc.width,
                                                      .height = desc.height,
                                                      .dimension = desc.dimension,
                                                      .layers = desc.arraySize,
                                                      .mips = desc.mipLevels});
            if (auto *error = std::get_if<Failure>(&image))
            {
                throw *error;
            }
            const auto texel = GetFormatInfo(desc.format).bytesPerBlock;
            // 行起点和下一切片起点同时满足 64 字节及整纹素对齐, 包括 12 字节的 RGB32.
            const auto alignment = std::lcm<size_t, size_t>(64, texel);
            const auto limit = (std::min)(adapter.maxBufferSize, adapter.maxAllocationSize);
            auto candidate = std::make_unique<Staging>(desc);
            BufferDesc buffer;
            buffer.cpuAccess = mode;
            for (uint32_t layer = 0; layer < desc.arraySize; ++layer)
            {
                for (uint32_t m = 0; m < desc.mipLevels; ++m)
                {
                    auto row = size_t(Transfer::MipSize(desc.width, m)) * texel;
                    auto pitch = (row + alignment - 1) / alignment * alignment;
                    auto height = Transfer::MipSize(desc.height, m);
                    // 先按剩余预算检查乘积, 再更新总字节数. 原生行长字段与 CPU 的行距单位不同.
                    Require(pitch && pitch / texel <= UINT32_MAX && height <= (limit - buffer.byteSize) / pitch,
                            "staging footprint exceeds limits");
                    candidate->cells.push_back({buffer.byteSize, pitch});
                    buffer.byteSize += pitch * height;
                }
            }
            candidate->backing = CreateBuffer(buffer);
            if (!candidate->backing)
            {
                return StagingTextureHandle{};
            }
            return StagingTextureHandle::Create(candidate.release());
        });
    }
    // 通过实际 backing 核对设备身份. 公开纹理描述本身不能证明归属和传输方向.
    static Staging &Storage(ResourceDevice &device, StagingTexture *object)
    {
        auto *s = dynamic_cast<Staging *>(object);
        Require(s && static_cast<BufferImpl *>(s->backing.Get())->storage.device.Get() == &device,
                "foreign staging texture");
        return *s;
    }
    // CPU 借用从完整切片起点开始. 先检查读回标记, 再由 MapBuffer 核对整份存储的占用和缓存维护.
    void *ResourceDevice::MapStagingTexture(StagingTexture *object, const TextureSlice &requested, CpuAccessMode mode,
                                            size_t *pitch)
    {
        return Prepare(*this, "MapStagingTexture", [&]() -> void * {
            auto &staging = Storage(*this, object);
            auto slice = Resolve(staging.desc, requested);
            auto &fp = staging.At(slice);
            Require(queue->OnThread() && pitch && !staging.mapped && Transfer::WholeSlice(staging.desc, slice) &&
                        mode == staging.backing->GetDesc().cpuAccess,
                    "staging direction, range or mapping");
            if (mode == CpuAccessMode::Read && !fp.download.ready)
            {
                return nullptr;
            }
            auto *base = static_cast<std::byte *>(MapBuffer(staging.backing, mode));
            if (!base)
            {
                return nullptr;
            }
            // 到此才允许改变输出行距. 部分复制的调用方仍只能读取自己请求的矩形.
            staging.mapped = &fp;
            *pitch = fp.pitch;
            return base + fp.offset;
        });
    }
    // 解除整份 backing 的借用. 只有成功完成写后维护, 该切片才可用作上传源.
    void ResourceDevice::UnmapStagingTexture(StagingTexture *object)
    {
        auto *s = dynamic_cast<Staging *>(object);
        if (!queue->OnThread() || !s || !s->mapped ||
            static_cast<BufferImpl *>(s->backing.Get())->storage.device.Get() != this)
        {
            Report("UnmapStagingTexture owner or mapping");
            return;
        }
        UnmapBuffer(s->backing);
        if (s->backing->GetDesc().cpuAccess == CpuAccessMode::Write)
        {
            s->mapped->ready = static_cast<BufferImpl *>(s->backing.Get())->access == HostAccess::Idle;
        }
        s->mapped = nullptr;
    }

    /// @brief 主机行距用字节, 原生 bufferRowLength 用 texel. 两端按自己的切片原点定位.
    static void StagingCopy(Packet &p, Texture *target, const TextureSlice &gpuSlice, StagingTexture *host,
                            const TextureSlice &cpuSlice, bool read)
    {
        auto &t = p.Owned(target);
        auto &s = Storage(p.owner, host);
        auto &b = p.Owned(s.backing);
        const auto dst = Resolve(t.desc, gpuSlice), src = Resolve(s.desc, cpuSlice);
        Require(b.desc.cpuAccess == (read ? CpuAccessMode::Read : CpuAccessMode::Write) &&
                    t.desc.format == s.desc.format && dst.width == src.width && dst.height == src.height,
                "staging copy endpoints");
        // dst 固定指图像侧, src 固定指主机侧. read 决定实际复制方向, 两个原点互不替代.
        auto &fp = s.At(src);
        Require(read || fp.ready, "uninitialized staging upload");
        auto texel = GetFormatInfo(t.desc.format).bytesPerBlock;
        VkBufferImageCopy region{};
        region.bufferOffset = fp.offset + src.y * fp.pitch + size_t(src.x) * texel;
        region.bufferRowLength = uint32_t(fp.pitch / texel);
        region.imageSubresource = Layers(t.desc, dst);
        region.imageOffset = Origin(dst);
        region.imageExtent = {dst.width, dst.height, 1};
        // 原生复制借用底层缓冲. 切片表在创建后固定, 持有 staging 也让下载记录中的切片指针保持有效.
        p.holds.emplace_back(&s);
        p.Use(t, Cell(dst), read ? State::CopySource : State::CopyDest);
        p.Use(b, {region.bufferOffset, (src.height - 1) * fp.pitch + src.width * size_t(texel)},
              read ? State::CopyDest : State::CopySource, StorageAccess::None, true);
        p.EndRendering();
        if (read)
        {
            // 图内读回先保持禁止交付. 执行器归还成功后还须由队列证明确已完成.
            auto &slice = fp.download;
            Require(slice.requested != UINT64_MAX, "staging generation exhausted");
            p.downloads.push_back({&slice, slice.requested + 1, !p.graph});
            ++slice.requested;
            slice.ready = false;
            p.owner.vk.cmdCopyImageToBuffer(p.cmd, t.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, b.buffer, 1, &region);
        }
        else
        {
            p.owner.vk.cmdCopyBufferToImage(p.cmd, b.buffer, t.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
        }
    }
    // 两个 staging 重载仅交换公开的端点位置, 方向检查由共同入口处理.
    void Commands::CopyTexture(StagingTexture *dest, const TextureSlice &ds, Texture *source, const TextureSlice &ss)
    {
        Record("CopyTexture(read)", [&](Packet &p) { StagingCopy(p, source, ss, dest, ds, true); });
    }
    void Commands::CopyTexture(Texture *dest, const TextureSlice &ds, StagingTexture *source, const TextureSlice &ss)
    {
        Record("CopyTexture(upload)", [&](Packet &p) { StagingCopy(p, dest, ds, source, ss, false); });
    }
    // 图像间复制分别选择源和目标布局. 同图只允许不同子资源, 不在此路径切换为共享布局.
    void Commands::CopyTexture(Texture *dest, const TextureSlice &ds, Texture *source, const TextureSlice &ss)
    {
        Record("CopyTexture", [&](Packet &p) {
            auto &dst = p.Owned(dest);
            auto &src = p.Owned(source);
            auto a = Resolve(dst.desc, ds), b = Resolve(src.desc, ss);
            Require(dst.desc.format == src.desc.format && a.width == b.width && a.height == b.height &&
                        (&src != &dst || a.mipLevel != b.mipLevel || a.arraySlice != b.arraySlice),
                    "image copy endpoints or same subresource");
            p.Use(src, Cell(b), State::CopySource);
            p.Use(dst, Cell(a), State::CopyDest);
            p.EndRendering();
            VkImageCopy region{Layers(src.desc, b), Origin(b), Layers(dst.desc, a), Origin(a), {a.width, a.height, 1}};
            owner->vk.cmdCopyImage(p.cmd, src.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, dst.image,
                                   VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
        });
    }
    // 每次上传一个完整二维 mip. 按源行距取有效像素, 上传块中的紧排行不再含源填充.
    void Commands::WriteTexture(Texture *dest, uint32_t layer, uint32_t mip, const void *data, size_t pitch,
                                size_t depthPitch)
    {
        Record("WriteTexture", [&](Packet &p) {
            auto &t = p.Owned(dest);
            TextureSlice input;
            input.arraySlice = layer;
            input.mipLevel = mip;
            const auto s = Resolve(t.desc, input);
            const auto texel = GetFormatInfo(t.desc.format).bytesPerBlock;
            const auto row = size_t(s.width) * texel;
            if (!pitch && s.height == 1)
            {
                pitch = row;
            }
            Require(data && pitch >= row && (s.height - 1) <= (SIZE_MAX - row) / pitch &&
                        (!depthPitch || depthPitch >= (s.height - 1) * pitch + row),
                    "invalid upload stride");
            p.Use(t, Cell(s), State::CopyDest);
            auto upload = p.Upload(data, pitch, row, s.height, texel);
            VkBufferImageCopy region{};
            region.bufferOffset = upload.offset;
            region.imageSubresource = Layers(t.desc, s);
            region.imageExtent = {s.width, s.height, 1};
            p.EndRendering();
            // 统计复制到图像的有效纹素字节. 源行尾填充和上传块预留空间不属于传输量.
            ++owner->counts.uploads;
            owner->counts.uploadBytes += row * s.height;
            owner->vk.cmdCopyBufferToImage(p.cmd, upload.buffer, t.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1,
                                           &region);
        });
    }

    /// @brief 类型化清除完整子资源, 不继承图形管线的裁剪和颜色掩码.
    static void Clear(Packet &p, Texture *target, TextureSubresourceSet range, const VkClearColorValue *color,
                      bool integer, float depth)
    {
        auto &t = p.Owned(target);
        const auto &info = GetFormatInfo(t.desc.format);
        Require(t.desc.sampleCount == 1 && t.desc.depth == 1, "clear requires a single-sample image");
        Require(t.desc.isRenderTarget || (color && t.desc.isUAV), "missing clear target usage");
        Require(color ? (!info.hasDepth && ((info.kind == FormatKind::Integer) == integer)) : info.hasDepth,
                "clear type mismatch");
        p.Use(t, range, State::CopyDest);
        p.EndRendering();
        auto r = range.Resolve(t.desc, false);
        VkImageSubresourceRange affected{Aspect(t.desc), r.baseMipLevel, r.numMipLevels, r.baseArraySlice,
                                         r.numArraySlices};
        if (color)
        {
            p.owner.vk.cmdClearColorImage(p.cmd, t.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, color, 1, &affected);
            // 单层单级窗口的合法范围覆盖整张图像. 只标记当前包, 不向下一次取得继承内容有效性.
            p.windowCleared |= t.window;
        }
        else
        {
            VkClearDepthStencilValue clear{depth, 0};
            p.owner.vk.cmdClearDepthStencilImage(p.cmd, t.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &clear, 1,
                                                 &affected);
        }
    }
    // 颜色入口按对应的联合体成员提供清除值. 深度入口不接收 stencil 请求.
    void Commands::ClearTextureFloat(Texture *t, TextureSubresourceSet range, const Color &color)
    {
        Record("ClearTextureFloat", [&](Packet &p) {
            VkClearColorValue value{{color.r, color.g, color.b, color.a}};
            Clear(p, t, range, &value, false, 0);
        });
    }
    void Commands::ClearTextureUInt(Texture *t, TextureSubresourceSet range, uint32_t color)
    {
        Record("ClearTextureUInt", [&](Packet &p) {
            VkClearColorValue value{};
            for (auto &v : value.uint32)
            {
                v = color;
            }
            Clear(p, t, range, &value, true, 0);
        });
    }
    void Commands::ClearDepthStencilTexture(Texture *t, TextureSubresourceSet range, bool clearDepth, float depth,
                                            bool clearStencil, uint8_t)
    {
        Record("ClearDepthStencilTexture", [&](Packet &p) {
            Require(clearDepth && !clearStencil && depth >= 0 && depth <= 1, "D32 depth clear");
            Clear(p, t, range, nullptr, false, depth);
        });
    }
    // 单级范围直接结束. 多级先查当前用途下的线性过滤和双向 blit 能力, 首次写入前检查整链权限.
    bool Commands::GenerateMipmaps(Texture *texture, TextureSubresourceSet requested)
    {
        return Record("GenerateMipmaps", [&](Packet &p) {
            auto &t = p.Owned(texture);
            const auto &d = t.desc;
            Require(d.sampleCount == 1 && d.dimension == TextureDimension::Texture2D &&
                        d.format == Format::RGBA16_FLOAT && d.isRenderTarget && Transfer::ExactRange(d, requested),
                    "unsupported color mip chain");
            auto range = requested.Resolve(d, false);
            if (range.numMipLevels == 1)
            {
                return;
            }
            auto support = InspectImage(owner->adapter, {.format = d.format,
                                                         .usage = t.usage,
                                                         .width = d.width,
                                                         .height = d.height,
                                                         .mips = d.mipLevels,
                                                         .filteredBlit = true});
            if (auto *error = std::get_if<Failure>(&support))
            {
                throw *error;
            }
            auto first = range.baseMipLevel;
            // 只有基础级是外部源. 其余各级先按目标请求, 中间读转换由循环管理.
            p.Use(t, {first, 1, 0, 1}, State::CopySource);
            p.Use(t, {first + 1, range.numMipLevels - 1, 0, 1}, State::CopyDest);
            p.EndRendering();
            // 中间级临时作为源. 每次内部读取后恢复调用者承诺的目标状态.
            for (uint32_t m = first + 1; m < first + range.numMipLevels; ++m)
            {
                if (m > first + 1)
                {
                    p.Use(t, {m - 1, 1, 0, 1}, State::CopySource, StorageAccess::None, true);
                }
                VkImageBlit blit{};
                blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, m - 1, 0, 1};
                blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, m, 0, 1};
                blit.srcOffsets[1] = {int32_t(Transfer::MipSize(d.width, m - 1)),
                                      int32_t(Transfer::MipSize(d.height, m - 1)), 1};
                blit.dstOffsets[1] = {int32_t(Transfer::MipSize(d.width, m)), int32_t(Transfer::MipSize(d.height, m)),
                                      1};
                owner->vk.cmdBlitImage(p.cmd, t.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, t.image,
                                       VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit, VK_FILTER_LINEAR);
                if (m > first + 1)
                {
                    p.Use(t, {m - 1, 1, 0, 1}, State::CopyDest, StorageAccess::None, true);
                }
            }
        });
    }
}
