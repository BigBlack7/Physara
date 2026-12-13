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

#include "ValidationBackend.hpp"
#include "../Common/Transfer.hpp"

/// @file
/// @brief Device 输入/profile 校验与一次委托, 保留固定来源算法, 项目适配不缓存原生 caps 或地址归属.
/// Input/Profile 处理公共边界, 绑定摘要解释逻辑身份, 工厂完成预检后交给底层处理原生归属和设备限制.
/// 资源描述检查也供命令入口复用. 校验仅借用调用方对象, 列表包装另行持有设备和底层列表.
/// 提交只在整批公开检查通过后交给底层. 物理录制能否保留重试由后端确认.

#include <algorithm>
#include <array>
#include <cassert>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <limits>
#include <new>
#include <optional>
#include <sstream>
#include <stdexcept>

#include "Common/Misc.hpp"
#include "Utils.hpp"

namespace Physara::RHI::Validation
{
    namespace Input
    {
        // 统一给输入拒绝附上调用点和资源名. 文本随同步回调借用, 不将借用地址保存到设备.
        bool Reject(Device *device, const char *reason, const std::string *name, std::source_location location)
        {
            char message[1024];
            const char *prefix = std::string_view(reason).starts_with("Unsupported:") ? "" : "InvalidArgument: ";
            std::snprintf(message, sizeof(message), "%s%s [%s]", prefix, reason,
                          name ? Utils::DebugNameToString(*name) : "<input>");
            Report(device->GetMessageCallback(), MessageSeverity::Error, message, location);
            return false;
        }

        // 公共层只识别已定义的状态位和允许的未知前态, 具体角色组合由实际资源后端判定.
        bool CheckState(Device *device, ResourceStates state, bool allowUnknown, std::source_location location)
        {
            if ((!allowUnknown && !state) || (uint32_t(state) & ~0x03ffffffu) != 0)
            {
                return Reject(device, "Unknown or invalid resource state bits", nullptr, location);
            }
            if ((state & Profile::OpenGLExcludedStates) != 0 && Profile::RejectOpenGL(device, location))
            {
                return false;
            }
            return true;
        }

        bool CheckTextureDesc(Device *device, const TextureDesc &desc, bool querySupport, std::source_location location)
        {
            // 先排除当前 API 禁止的描述. 维度和格式合法后才允许查表, 展开子资源或按 mip 移位.
            if (Profile::IsOpenGL(device) &&
                (desc.isVirtual || desc.isShadingRateSurface || desc.sharedResourceFlags != SharedResourceFlags::None ||
                 desc.sampleQuality != 0 || (desc.initialState & Profile::OpenGLExcludedStates) != 0))
            {
                Profile::RejectOpenGL(device, location);
                return false;
            }
            const auto dimension = desc.dimension;
            if (dimension < TextureDimension::Texture1D || dimension > TextureDimension::Texture3D || desc.width == 0 ||
                desc.height == 0 || desc.depth == 0 || desc.arraySize == 0 || desc.mipLevels == 0 ||
                desc.mipLevels >
                    static_cast<uint32_t>(std::bit_width(std::max({desc.width, desc.height, desc.depth}))) ||
                desc.format == Format::UNKNOWN || desc.format >= Format::COUNT ||
                (uint32_t(desc.sharedResourceFlags) & ~7u) != 0)
            {
                return Reject(device, "invalid texture dimensions, mips, format or flags", &desc.debugName, location);
            }
            // 空间维度、数组层和样本各有形状约束; 最后一项只检查 CPU 子资源表长度的表示能力.
            const bool array =
                dimension == TextureDimension::Texture1DArray || dimension == TextureDimension::Texture2DArray ||
                dimension == TextureDimension::TextureCube || dimension == TextureDimension::TextureCubeArray ||
                dimension == TextureDimension::Texture2DMSArray;
            const bool ms =
                dimension == TextureDimension::Texture2DMS || dimension == TextureDimension::Texture2DMSArray;
            const bool cube =
                dimension == TextureDimension::TextureCube || dimension == TextureDimension::TextureCubeArray;
            // 查询默认分配器和指针差值可表示的元素数, 不为容量检查构造会分配 Debug proxy 的 vector.
            constexpr size_t maxSubresources =
                std::min(size_t(std::numeric_limits<std::ptrdiff_t>::max()),
                         std::numeric_limits<size_t>::max() / sizeof(ResourceStates));
            if ((!array && desc.arraySize != 1) ||
                ((dimension == TextureDimension::Texture1D || dimension == TextureDimension::Texture1DArray) &&
                 desc.height != 1) ||
                (dimension != TextureDimension::Texture3D && desc.depth != 1) ||
                (cube && (desc.width != desc.height || desc.arraySize % 6 != 0)) ||
                (dimension == TextureDimension::TextureCube && desc.arraySize != 6) ||
                (ms && (desc.mipLevels != 1 || desc.isUAV ||
                        (desc.sampleCount != 2 && desc.sampleCount != 4 && desc.sampleCount != 8))) ||
                (!ms && desc.sampleCount != 1) ||
                size_t(desc.arraySize) > maxSubresources / desc.mipLevels)
            {
                return Reject(device, "incompatible texture shape, samples or subresource count", &desc.debugName,
                              location);
            }
            if (!CheckState(device, desc.initialState, !desc.keepInitialState, location))
            {
                return false;
            }
            if (desc.isVirtual && !Profile::QueryFeatureSupport(device, Feature::VirtualResources))
            {
                Report(device->GetMessageCallback(), MessageSeverity::Error, "Unsupported: virtual textures", location);
                return false;
            }
            const auto &format = GetFormatInfo(desc.format);
            if (!Transfer::CompatibleTextureUsage(desc, format))
            {
                return Reject(device, "format is incompatible with texture usage", &desc.debugName, location);
            }
            // querySupport 只控制二维基线查询. 关闭它仍检查形状, 状态, 虚拟资源能力和静态用途冲突.
            if (querySupport)
            {
                const auto support = device->QueryFormatSupport(desc.format);
                FormatSupport required = FormatSupport::Texture;
                if (desc.isRenderTarget)
                {
                    required = required | (format.kind == FormatKind::DepthStencil ? FormatSupport::DepthStencil
                                                                                   : FormatSupport::RenderTarget);
                }
                // 公共格式查询描述 2D 基线. GL 的 image 能力由后端按实际存储目标核对.
                if (desc.isUAV && !Profile::IsOpenGL(device))
                {
                    required = required | FormatSupport::ShaderUavStore;
                }
                if ((support & required) != required ||
                    (desc.isShaderResource && !(support & (FormatSupport::ShaderLoad | FormatSupport::ShaderSample))))
                {
                    return Reject(device, "Unsupported: underlying format query lacks requested texture usage",
                                  &desc.debugName, location);
                }
            }
            return true;
        }

        bool CheckBufferDesc(Device *device, const BufferDesc &desc, bool querySupport, std::source_location location)
        {
            // 此处检查逻辑描述. 实际版本步长, 物理容量和单次绑定上限由掌握设备限制的后端核对.
            if (Profile::IsOpenGL(device) &&
                (desc.isVirtual || desc.isAccelStructBuildInput || desc.isAccelStructStorage ||
                 desc.isShaderBindingTable || desc.sharedResourceFlags != SharedResourceFlags::None ||
                 (desc.initialState & Profile::OpenGLExcludedStates) != 0))
            {
                Profile::RejectOpenGL(device, location);
                return false;
            }
            if (Profile::IsOpenGL(device) && desc.cpuAccess != CpuAccessMode::None && !Transfer::DedicatedBuffer(desc))
            {
                return Reject(device, "OpenGL staging buffers require a dedicated copy direction", &desc.debugName,
                              location);
            }
            if (desc.byteSize == 0 || desc.cpuAccess > CpuAccessMode::Write || desc.format >= Format::COUNT ||
                desc.structStride > desc.byteSize || (uint32_t(desc.sharedResourceFlags) & ~7u) != 0 ||
                (desc.isVolatile &&
                 (!desc.isConstantBuffer || desc.maxVersions == 0 || desc.cpuAccess != CpuAccessMode::None ||
                  desc.isVertexBuffer || desc.isIndexBuffer || desc.isDrawIndirectArgs || desc.canHaveUAVs ||
                  desc.isAccelStructBuildInput || desc.isAccelStructStorage || desc.isShaderBindingTable ||
                  desc.isVirtual)))
            {
                return Reject(device, "invalid buffer size, stride, flags or CPU access", &desc.debugName, location);
            }
            if (!CheckState(device, desc.initialState, !desc.keepInitialState, location))
            {
                return false;
            }
            if (desc.isVirtual && !Profile::QueryFeatureSupport(device, Feature::VirtualResources))
            {
                Report(device->GetMessageCallback(), MessageSeverity::Error, "Unsupported: virtual buffers", location);
                return false;
            }
            if (desc.format != Format::UNKNOWN)
            {
                const auto &format = GetFormatInfo(desc.format);
                if (format.blockSize != 1 || format.kind == FormatKind::DepthStencil || format.bytesPerBlock == 0)
                {
                    return Reject(device, "invalid typed buffer format", &desc.debugName, location);
                }
                if (querySupport && desc.canHaveTypedViews &&
                    !(device->QueryFormatSupport(desc.format) & FormatSupport::Buffer))
                {
                    return Reject(device, "Unsupported: underlying format query lacks buffer support", &desc.debugName,
                                  location);
                }
            }
            return true;
        }

        // 按通用 Resolve 语义确认交集非空. 要求精确子资源的入口还需核对未裁剪的原始范围.
        bool CheckTextureRange(Device *device, Texture *texture, const TextureSubresourceSet &range, bool singleMip,
                               std::source_location location)
        {
            if (!texture)
            {
                return Reject(device, "null required texture", nullptr, location);
            }
            const auto &desc = texture->GetDesc();
            if (!CheckTextureDesc(device, desc, false, location))
            {
                return false;
            }
            // 通用范围按固定来源求有效交集, oversized count 可 clamp. 显式 copy/write 尺寸另行完整校验;
            // 原生附件等更窄入口仍可拒绝本 profile 不支持的范围, 此处不声称它们已能成功创建.
            const auto resolved = range.Resolve(desc, singleMip);
            if (resolved.numMipLevels == 0 || resolved.numArraySlices == 0)
            {
                return Reject(device, "empty or out-of-range texture subresources", &desc.debugName, location);
            }
            return true;
        }

        bool CheckTextureSlice(Device *device, const TextureDesc &desc, const TextureSlice &slice,
                               std::source_location location)
        {
            // 先保护移位和层索引. 块压缩区域仅在抵达该 mip 的右边或下边时允许末块不完整.
            if (!CheckTextureDesc(device, desc, false, location))
            {
                return false;
            }
            if (slice.mipLevel >= desc.mipLevels || slice.mipLevel >= 32 || slice.arraySlice >= desc.arraySize)
            {
                return Reject(device, "out-of-range texture slice mip or layer", &desc.debugName, location);
            }
            const auto resolved = slice.Resolve(desc);
            const auto width = std::max(desc.width >> slice.mipLevel, 1u);
            const auto height = std::max(desc.height >> slice.mipLevel, 1u);
            const auto depth =
                desc.dimension == TextureDimension::Texture3D ? std::max(desc.depth >> slice.mipLevel, 1u) : 1u;
            if (resolved.width == 0 || resolved.height == 0 || resolved.depth == 0 || resolved.x > width ||
                resolved.width > width - resolved.x || resolved.y > height || resolved.height > height - resolved.y ||
                resolved.z > depth || resolved.depth > depth - resolved.z)
            {
                return Reject(device, "texture slice exceeds mip extent", &desc.debugName, location);
            }
            const auto block = GetFormatInfo(desc.format).blockSize;
            if (block > 1 && (resolved.x % block != 0 || resolved.y % block != 0 ||
                              (resolved.width % block != 0 && resolved.width != width - resolved.x) ||
                              (resolved.height % block != 0 && resolved.height != height - resolved.y)))
            {
                return Reject(device, "compressed texture slice is not block-aligned", &desc.debugName, location);
            }
            return true;
        }

        bool CheckTextureCopy(Device *device, const TextureDesc &dest, const TextureSlice &destSlice,
                              const TextureDesc &src, const TextureSlice &srcSlice, TextureCopyEndpoints endpoints,
                              std::source_location location)
        {
            if (!CheckTextureSlice(device, dest, destSlice, location) ||
                !CheckTextureSlice(device, src, srcSlice, location))
            {
                return false;
            }
            // 通用层允许部分等字节布局的复制. OpenGL 公开的普通复制与 staging 复制均要求相同格式和矩形尺寸.
            const auto dst = destSlice.Resolve(dest);
            const auto source = srcSlice.Resolve(src);
            const bool openGL = Profile::IsOpenGL(device);
            if (openGL &&
                (dest.format != src.format || dest.sampleCount != 1 || src.sampleCount != 1 ||
                 !Transfer::Planar(dest.dimension) || !Transfer::Planar(src.dimension) ||
                 dst.width != source.width || dst.height != source.height))
            {
                return Reject(device, "OpenGL texture copy requires equal format and single-sample planar regions",
                              nullptr, location);
            }
            const auto &df = GetFormatInfo(dest.format);
            if (openGL)
            {
                if (endpoints == TextureCopyEndpoints::Staging)
                {
                    if (!Transfer::StagingCopyRegionSupported(df, dest, dst, src, source))
                    {
                        return Reject(device, "OpenGL compressed staging copy requires matching full mips",
                                      nullptr, location);
                    }
                }
                else if (!Transfer::OrdinaryCopyFormat(df))
                {
                    return Reject(device, "OpenGL ordinary texture copy requires an uncompressed format",
                                  nullptr, location);
                }
                else if (endpoints == TextureCopyEndpoints::SameTexture && Transfer::PlanarSlicesOverlap(dst, source))
                {
                    return Reject(device, "overlapping regions in the same texture subresource", nullptr, location);
                }
            }
            const auto &sf = GetFormatInfo(src.format);
            const uint32_t dw = dst.width / df.blockSize + (dst.width % df.blockSize != 0);
            const uint32_t dh = dst.height / df.blockSize + (dst.height % df.blockSize != 0);
            const uint32_t sw = source.width / sf.blockSize + (source.width % sf.blockSize != 0);
            const uint32_t sh = source.height / sf.blockSize + (source.height % sf.blockSize != 0);
            if (dest.sampleCount != src.sampleCount || df.bytesPerBlock != sf.bytesPerBlock || dw != sw || dh != sh ||
                dst.depth != source.depth ||
                ((df.kind == FormatKind::DepthStencil || sf.kind == FormatKind::DepthStencil) &&
                 dest.format != src.format))
            {
                return Reject(device, "incompatible texture copy extents, samples or formats", nullptr, location);
            }
            return true;
        }

        // 末尾允许零长度的定位请求. 先界检起点, 再用剩余容量判断长度.
        bool CheckBufferRange(Device *device, Buffer *buffer, uint64_t offset, uint64_t size,
                              std::source_location location)
        {
            if (!buffer)
            {
                return Reject(device, "null required buffer", nullptr, location);
            }
            const auto &desc = buffer->GetDesc();
            if (!CheckBufferDesc(device, desc, false, location))
            {
                return false;
            }
            if (offset > desc.byteSize || size > desc.byteSize - offset)
            {
                return Reject(device, "buffer interval overflows or exceeds capacity", &desc.debugName, location);
            }
            return true;
        }

        // 展开默认格式后比较视图的块布局和分量, 设备再核对实际图像上的用途.
        bool CheckViewFormat(Device *device, const TextureDesc &desc, Format view, FormatSupport required,
                             std::source_location location)
        {
            if (view == Format::UNKNOWN)
            {
                view = desc.format;
            }
            if (view == Format::UNKNOWN || view >= Format::COUNT)
            {
                return Reject(device, "invalid texture view format", &desc.debugName, location);
            }
            const auto &resource = GetFormatInfo(desc.format);
            const auto &format = GetFormatInfo(view);
            // 来源的 stencil SRV 只选择模板平面, hasDepth 与完整资源不同.
            const bool stencilSrv =
                required == FormatSupport::Texture && ((desc.format == Format::D24S8 && view == Format::X24G8_UINT) ||
                                                       (desc.format == Format::D32S8 && view == Format::X32G8_UINT));
            if ((view != desc.format && !desc.isTypeless) || format.bytesPerBlock != resource.bytesPerBlock ||
                format.blockSize != resource.blockSize ||
                (!stencilSrv && (format.hasDepth != resource.hasDepth || format.hasStencil != resource.hasStencil)))
            {
                return Reject(device, "incompatible texture view format", &desc.debugName, location);
            }
            // Vulkan 在创建图像时已按实际形状检查用途组合. 附件与描述符都保留原始视图请求,
            // 由后端核对具体子资源与格式重解释, 避免此处的二维查询引入无关的探查错误.
            if (device->GetGraphicsAPI() == GraphicsAPI::VULKAN)
            {
                return true;
            }

            // 其它后端视图仍按视图格式取设备能力, 再筛选调用方所需的用途.
            const auto support = device->QueryFormatSupport(view);
            if ((support & required) != required)
            {
                return Reject(device, "Unsupported: underlying format query lacks requested view usage",
                              &desc.debugName, location);
            }
            return true;
        }

        // 逐项核对可见阶段, 槽位唯一性和 push 范围. 多布局合计留到管线入口.
        bool CheckBindingLayoutDesc(Device *device, const BindingLayoutDesc &desc, std::source_location location)
        {
            if (desc.visibility == ShaderType::None || (uint16_t(desc.visibility) & ~uint16_t(ShaderType::All)) != 0 ||
                desc.bindings.size() > std::numeric_limits<uint32_t>::max())
            {
                return Reject(device, "invalid binding layout visibility or count", nullptr, location);
            }
            // 公共槽位先按寄存器类别区分. Vulkan 叠加该类的 binding 偏移时还需防止整数回绕.
            std::set<uint64_t> locations;
            uint32_t volatileCount = 0;
            std::optional<uint32_t> pushSlot;
            for (const auto &item : desc.bindings)
            {
                if (Profile::IsOpenGL(device) && (item.type == ResourceType::RayTracingAccelStruct ||
                                                  item.type == ResourceType::SamplerFeedbackTexture_UAV))
                {
                    Profile::RejectOpenGL(device, location);
                    return false;
                }
                if (item.type == ResourceType::None || item.type >= ResourceType::Count || item.size == 0)
                {
                    return Reject(device, "invalid binding layout type or size", nullptr, location);
                }
                uint32_t group = 0;
                uint32_t offset = 0;
                switch (item.type)
                {
                case ResourceType::Texture_SRV:
                case ResourceType::TypedBuffer_SRV:
                case ResourceType::StructuredBuffer_SRV:
                case ResourceType::RawBuffer_SRV:
                case ResourceType::RayTracingAccelStruct:
                    group = 0;
                    offset = desc.bindingOffsets.shaderResource;
                    break;
                case ResourceType::Texture_UAV:
                case ResourceType::TypedBuffer_UAV:
                case ResourceType::StructuredBuffer_UAV:
                case ResourceType::RawBuffer_UAV:
                case ResourceType::SamplerFeedbackTexture_UAV:
                    group = 1;
                    offset = desc.bindingOffsets.unorderedAccess;
                    break;
                case ResourceType::Sampler:
                    group = 2;
                    offset = desc.bindingOffsets.sampler;
                    break;
                default:
                    group = 3;
                    offset = desc.bindingOffsets.constantBuffer;
                    break;
                }
                // push 与常量共享 b 槽, 但同一布局中即使槽号不同也只能声明一次.
                // 先检查唯一性和字节范围, 再与普通常量一起去重, 让首条诊断保留具体原因.
                if (item.type == ResourceType::PushConstants)
                {
                    char detail[192];
                    if (pushSlot)
                    {
                        std::snprintf(detail, sizeof(detail), "layout.duplicatePush set=%u slot=%u first slot=%u",
                                      desc.registerSpace, item.slot, *pushSlot);
                        return Reject(device, detail, nullptr, location);
                    }
                    if (item.size % 4)
                    {
                        std::snprintf(detail, sizeof(detail), "layout.pushAlignment set=%u slot=%u",
                                      desc.registerSpace, item.slot);
                        return Reject(device, detail, nullptr, location);
                    }
                    if (item.size > MaxPushConstantSize)
                    {
                        std::snprintf(detail, sizeof(detail), "layout.pushSize set=%u slot=%u required=%u available=%u",
                                      desc.registerSpace, item.slot, unsigned(item.size), MaxPushConstantSize);
                        return Reject(device, detail, nullptr, location);
                    }
                    pushSlot = item.slot;
                }
                if (!locations.insert((uint64_t(group) << 32) | item.slot).second)
                {
                    char detail[192];
                    std::snprintf(detail, sizeof(detail), "layout.duplicateBinding set=%u slot=%u stage=%u type=%s",
                                  desc.registerSpace, item.slot, unsigned(desc.visibility),
                                  Utils::ResourceTypeToString(item.type));
                    return Reject(device, detail, nullptr, location);
                }
                if (item.type == ResourceType::VolatileConstantBuffer &&
                    (item.size != 1 || ++volatileCount > MaxVolatileConstantBuffersPerLayout))
                {
                    return Reject(device, "invalid volatile constant buffer array/count", nullptr, location);
                }
                if (device->GetGraphicsAPI() == GraphicsAPI::VULKAN &&
                    item.slot > std::numeric_limits<uint32_t>::max() - offset)
                {
                    return Reject(device, "Vulkan register offset overflows", nullptr, location);
                }
            }
            if (device->GetGraphicsAPI() == GraphicsAPI::VULKAN && desc.registerSpace != 0 &&
                !desc.registerSpaceIsDescriptorSet)
            {
                return Reject(device, "nonzero Vulkan register space requires descriptor-set semantics", nullptr,
                              location);
            }
            return true;
        }
    }
    namespace Profile
    {
        // 既检查新建描述也检查传入的现有布局和管线. 仅检查某个工厂无法覆盖其它入口传来的对象.
        bool HasExcludedShaderExtensions(const ShaderDesc &desc)
        {
            return (desc.shaderType & (ShaderType::AllRayTracing | ShaderType::Mesh | ShaderType::Amplification)) !=
                       0 ||
                   desc.hlslExtensionsUAV >= 0 || desc.useSpecificShaderExt || desc.numCustomSemantics != 0 ||
                   desc.pCustomSemantics != nullptr || desc.fastGSFlags != FastGeometryShaderFlags(0) ||
                   desc.pCoordinateSwizzling != nullptr;
        }

        bool HasExcludedRenderExtensions(const RenderState &state)
        {
            return state.singlePassStereo.enabled || state.rasterState.conservativeRasterEnable ||
                   state.rasterState.forcedSampleCount != 0 || state.rasterState.programmableSamplePositionsEnable ||
                   state.rasterState.quadFillEnable;
        }

        // 入口可能直接收到现有布局或集合. 沿依赖检查 GL 排除项, 不靠工厂曾经检查过的假设.
        bool RejectBindingLayout(Device *device, BindingLayout *layout, std::source_location location)
        {
            if (!IsOpenGL(device) || !layout)
            {
                return false;
            }
            const auto *desc = layout->GetDesc();
            if (!desc)
            {
                return RejectOpenGL(device, location);
            }
            for (const auto &item : desc->bindings)
            {
                if (item.type == ResourceType::RayTracingAccelStruct ||
                    item.type == ResourceType::SamplerFeedbackTexture_UAV)
                {
                    return RejectOpenGL(device, location);
                }
            }
            return false;
        }

        bool RejectBindingSet(Device *device, BindingSet *bindings, std::source_location location)
        {
            if (!IsOpenGL(device) || !bindings)
            {
                return false;
            }
            if (RejectBindingLayout(device, bindings->GetLayout(), location))
            {
                return true;
            }
            const auto *desc = bindings->GetDesc();
            if (!desc)
            {
                return RejectOpenGL(device, location);
            }
            for (const auto &item : desc->bindings)
            {
                if (item.type == ResourceType::RayTracingAccelStruct ||
                    item.type == ResourceType::SamplerFeedbackTexture_UAV)
                {
                    return RejectOpenGL(device, location);
                }
            }
            return false;
        }

        bool RejectGraphicsPipeline(Device *device, const GraphicsPipelineDesc &desc, std::source_location location)
        {
            if (!IsOpenGL(device))
            {
                return false;
            }
            if (desc.shadingRateState.enabled || HasExcludedRenderExtensions(desc.renderState))
            {
                return RejectOpenGL(device, location);
            }
            for (Shader *shader : {desc.VS.Get(), desc.HS.Get(), desc.DS.Get(), desc.GS.Get(), desc.PS.Get()})
            {
                if (shader && HasExcludedShaderExtensions(shader->GetDesc()))
                {
                    return RejectOpenGL(device, location);
                }
            }
            for (const auto &layout : desc.bindingLayouts)
            {
                if (RejectBindingLayout(device, layout, location))
                {
                    return true;
                }
            }
            return false;
        }

        bool RejectComputePipeline(Device *device, const ComputePipelineDesc &desc, std::source_location location)
        {
            if (!IsOpenGL(device))
            {
                return false;
            }
            if (desc.CS && HasExcludedShaderExtensions(desc.CS->GetDesc()))
            {
                return RejectOpenGL(device, location);
            }
            for (const auto &layout : desc.bindingLayouts)
            {
                if (RejectBindingLayout(device, layout, location))
                {
                    return true;
                }
            }
            return false;
        }

        bool IsOpenGL(Device *device)
        {
            return device->GetGraphicsAPI() == GraphicsAPI::OpenGL;
        }

        bool RejectOpenGL(Device *device, std::source_location location)
        {
            if (!IsOpenGL(device))
            {
                return false;
            }
            Report(device->GetMessageCallback(), MessageSeverity::Error,
                   "Unsupported: operation is outside the initial OpenGL policy", location);
            return true;
        }

        // 队列枚举有效不表示存在对应原生队列. 创建和提交入口另查设备支持及列表归属.
        bool CheckQueue(Device *device, CommandQueue queue, std::source_location location)
        {
            if (queue >= CommandQueue::Count)
            {
                Report(device->GetMessageCallback(), MessageSeverity::Error, "InvalidArgument: unknown command queue",
                       location);
                return false;
            }
            if (IsOpenGL(device) && queue != CommandQueue::Graphics)
            {
                RejectOpenGL(device, location);
                return false;
            }
            return true;
        }

        bool QueryFeatureSupport(Device *device, Feature feature, void *info, size_t infoSize,
                                 std::source_location location)
        {
            if (feature > Feature::EnhancedBarriers)
            {
                Report(device->GetMessageCallback(), MessageSeverity::Error, "InvalidArgument: unknown Feature",
                       location);
                return false;
            }
            if (IsOpenGL(device))
            {
                switch (feature)
                {
                case Feature::ConstantBufferRanges:
                    break;
                case Feature::ComputeQueue:
                case Feature::ConservativeRasterization:
                case Feature::CopyQueue:
                case Feature::DeferredCommandLists:
                case Feature::FastGeometryShader:
                case Feature::HeapDirectlyIndexed:
                case Feature::HlslExtensionUAV:
                case Feature::LinearSweptSpheres:
                case Feature::Meshlets:
                case Feature::RayQuery:
                case Feature::RayTracingAccelStruct:
                case Feature::RayTracingClusters:
                case Feature::RayTracingOpacityMicromap:
                case Feature::RayTracingPipeline:
                case Feature::RayTracingPositionFetch:
                case Feature::SamplerFeedback:
                case Feature::ShaderExecutionReordering:
                case Feature::ShaderSpecializations:
                case Feature::SinglePassStereo:
                case Feature::Spheres:
                case Feature::VariableRateShading:
                case Feature::VirtualResources:
                case Feature::WaveLaneCountMinMax:
                case Feature::CooperativeVectorInferencing:
                case Feature::CooperativeVectorTraining:
                case Feature::EnhancedBarriers:
                default:
                    return false;
                }
            }
            return device->QueryFeatureSupport(feature, info, infoSize);
        }
    }
    void Report(MessageCallback *callback, MessageSeverity severity, std::string_view message,
                std::source_location location)
    {
        // 错误路径不分配, 因此也能报告工厂/预检自身的 bad_alloc. 文本只在同步 callback 调用期间借用.
        char text[2048];
        const char *reason = severity == MessageSeverity::Warning ? "Warning" : "InvalidArgument";
        if (message.starts_with("InvalidState:") || message.starts_with("Unsupported:") ||
            message.starts_with("InvalidArgument:"))
        {
            reason = "Validation";
        }
        std::snprintf(text, sizeof(text), "%s: %s: %.*s at %s:%u", reason, location.function_name(),
                      static_cast<int>(std::min(message.size(), size_t{1400})), message.data(), location.file_name(),
                      location.line());
        callback->Message(severity, text);
    }
    // 完整位置集的差集用于区分布局缺项与集合多项, 不以槽范围或元素数量代替身份.
    template <typename T>
    static std::set<T> SetDifference(std::set<T> const &a, std::set<T> const &b)
    {
        std::set<T> result = a;
        for (T const &item : b)
        {
            result.erase(item);
        }
        return result;
    }

    // 跨布局交集只保留完整身份相同的位置, 用于当前 Shader 阶段的重复绑定诊断.
    template <typename T>
    static std::set<T> SetIntersection(std::set<T> const &a, std::set<T> const &b)
    {
        std::set<T> result;
        for (T const &item : a)
        {
            if (b.find(item) != b.end())
            {
                result.insert(item);
            }
        }
        return result;
    }

    // 原地积累已见位置或重复位置, 分配异常按普通 CPU 校验合同向调用方传播.
    template <typename T> static void SetUnionInplace(std::set<T> &a, std::set<T> const &b)
    {
        for (T const &item : b)
        {
            a.insert(item);
        }
    }

    DeviceHandle CreateValidationLayer(Device *underlyingDevice)
    {
        // 包装强持有底层设备, 同步诊断仍借用原回调. 缺失任一依赖时无法建立可用的包装.
        if (!underlyingDevice)
        {
            return nullptr;
        }
        auto *callback = underlyingDevice->GetMessageCallback();
        if (!callback)
        {
            return nullptr;
        }
        switch (underlyingDevice->GetGraphicsAPI())
        {
        case GraphicsAPI::D3D11:
        case GraphicsAPI::D3D12:
        case GraphicsAPI::VULKAN:
        case GraphicsAPI::OpenGL:
            break;
        default:
            Report(callback, MessageSeverity::Error, "InvalidArgument: unknown GraphicsAPI");
            return nullptr;
        }
        try
        {
            return DeviceHandle::Create(new DeviceWrapper(underlyingDevice));
        }
        catch (const std::bad_alloc &)
        {
            Report(callback, MessageSeverity::Error, "CreateValidationLayer: CPU allocation failed");
            return nullptr;
        }
    }

    DeviceWrapper::DeviceWrapper(Device *device) : m_Device(device), m_MessageCallback(device->GetMessageCallback())
    {
    }

    void DeviceWrapper::Error(const std::string &messageText, std::source_location location) const
    {
        Report(m_MessageCallback, MessageSeverity::Error, messageText, location);
    }

    void DeviceWrapper::Warning(const std::string &messageText, std::source_location location) const
    {
        Report(m_MessageCallback, MessageSeverity::Warning, messageText, location);
    }

    Object DeviceWrapper::GetNativeObject(ObjectType objectType)
    {
        return m_Device->GetNativeObject(objectType);
    }

    std::optional<std::string> DeviceWrapper::CheckGraphicsShaderBindings(
        Shader &vertex, Shader &fragment, const BindingLayoutVector &layouts) const
    {
        // Shader 和 BindingLayout 沿原工厂返回底层对象, 原生设备核对阶段和归属.
        return RHI::CheckGraphicsShaderBindings(*m_Device, vertex, fragment, layouts);
    }

    // 通用堆只在描述合法后补齐本次调试名称. 设备仍可拒绝虚拟资源接口.
    HeapHandle DeviceWrapper::CreateHeap(const HeapDesc &d)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return nullptr;
        }
        if (d.type < HeapType::DeviceLocal || d.type > HeapType::Readback)
        {
            Error("InvalidArgument: invalid heap type");
            return nullptr;
        }

        if (d.capacity == 0)
        {
            Error("Cannot create a Heap with capacity = 0");
            return nullptr;
        }

        HeapDesc patchedDesc = d;
        if (patchedDesc.debugName.empty())
        {
            patchedDesc.debugName = Utils::GenerateHeapDebugName(patchedDesc);
        }

        return m_Device->CreateHeap(patchedDesc);
    }

    TextureHandle DeviceWrapper::CreateTexture(const TextureDesc &d)
    {
        // Vulkan 在原生创建前按真实维度和整组用途检查, 包括 storage 能力. 这里仍校验公共描述,
        // 避免用二维汇总位重复探查无关用途, 或把原生查询失败覆盖为通用的格式不支持.
        const bool queryBaseline = m_Device->GetGraphicsAPI() != GraphicsAPI::VULKAN;
        if (!Input::CheckTextureDesc(m_Device, d, queryBaseline))
        {
            return nullptr;
        }
        // 只在本次副本上补名称, 不改写调用方的原始描述. 底层返回空句柄时直接传回.
        TextureDesc patchedDesc = d;
        if (patchedDesc.debugName.empty())
        {
            patchedDesc.debugName = Utils::GenerateTextureDebugName(patchedDesc);
        }
        return m_Device->CreateTexture(patchedDesc);
    }

    void DeviceWrapper::GetTextureTiling(Texture *texture, uint32_t *numTiles, PackedMipDesc *desc,
                                         TileShape *tileShape, uint32_t *subresourceTilingsNum,
                                         SubresourceTiling *subresourceTilings)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return;
        }

        m_Device->GetTextureTiling(texture, numTiles, desc, tileShape, subresourceTilingsNum, subresourceTilings);
    }

    void DeviceWrapper::UpdateTextureTileMappings(Texture *texture, const TextureTilesMapping *tileMappings,
                                                  uint32_t numTileMappings, CommandQueue executionQueue)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return;
        }

        m_Device->UpdateTextureTileMappings(texture, tileMappings, numTileMappings, executionQueue);
    }

    SamplerFeedbackTextureHandle DeviceWrapper::CreateSamplerFeedbackTexture(Texture *pairedTexture,
                                                                             const SamplerFeedbackTextureDesc &desc)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return nullptr;
        }
        if (!pairedTexture)
        {
            Error("InvalidArgument: paired texture is null");
            return nullptr;
        }
        if (!Input::CheckTextureDesc(m_Device, pairedTexture->GetDesc()))
        {
            return nullptr;
        }

        const GraphicsAPI graphicsApi = m_Device->GetGraphicsAPI();
        if (graphicsApi != GraphicsAPI::D3D12)
        {
            std::stringstream ss;
            ss << "The current graphics API (" << Utils::GraphicsAPIToString(m_Device->GetGraphicsAPI())
               << ") "
                  "doesn't support createSamplerFeedbackTexture";
            Error(ss.str());
            return nullptr;
        }

        return m_Device->CreateSamplerFeedbackTexture(pairedTexture, desc);
    }

    SamplerFeedbackTextureHandle DeviceWrapper::CreateSamplerFeedbackForNativeTexture(ObjectType objectType,
                                                                                      Object texture,
                                                                                      Texture *pairedTexture)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return nullptr;
        }
        if (!pairedTexture)
        {
            Error("InvalidArgument: paired texture is null");
            return nullptr;
        }

        const GraphicsAPI graphicsApi = m_Device->GetGraphicsAPI();
        if (graphicsApi != GraphicsAPI::D3D12)
        {
            std::stringstream ss;
            ss << "The current graphics API (" << Utils::GraphicsAPIToString(m_Device->GetGraphicsAPI())
               << ") "
                  "doesn't support createSamplerFeedbackForNativeTexture";
            Error(ss.str());
            return nullptr;
        }

        return m_Device->CreateSamplerFeedbackForNativeTexture(objectType, texture, pairedTexture);
    }

    MemoryRequirements DeviceWrapper::GetTextureMemoryRequirements(Texture *texture)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return {};
        }

        if (texture == nullptr)
        {
            Error("getTextureMemoryRequirements: texture is NULL");
            return MemoryRequirements();
        }

        const MemoryRequirements memReq = m_Device->GetTextureMemoryRequirements(texture);

        if (memReq.size == 0)
        {
            std::stringstream ss;
            ss << "Invalid texture " << Utils::DebugNameToString(texture->GetDesc().debugName)
               << ": "
                  "getTextureMemoryRequirements returned zero size";

            Error(ss.str());
        }

        return memReq;
    }

    bool DeviceWrapper::BindTextureMemory(Texture *texture, Heap *heap, uint64_t offset)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return false;
        }

        if (texture == nullptr)
        {
            Error("bindTextureMemory: texture is NULL");
            return false;
        }

        if (heap == nullptr)
        {
            Error("bindTextureMemory: heap is NULL");
            return false;
        }

        const HeapDesc &heapDesc = heap->GetDesc();
        const TextureDesc &textureDesc = texture->GetDesc();

        if (!textureDesc.isVirtual)
        {
            std::stringstream ss;
            ss << "Cannot perform bindTextureMemory on texture " << Utils::DebugNameToString(textureDesc.debugName)
               << " because it was created with isVirtual = false";

            Error(ss.str());
            return false;
        }

        // 先确认需求可用且起点在堆内, 再按剩余容量核对整个区间. 缓冲和加速结构采用相同顺序.
        MemoryRequirements memReq = m_Device->GetTextureMemoryRequirements(texture);

        if (memReq.size == 0 || memReq.alignment == 0 || offset > heapDesc.capacity ||
            memReq.size > heapDesc.capacity - offset)
        {
            std::stringstream ss;
            ss << "Texture " << Utils::DebugNameToString(textureDesc.debugName) << " does not fit into heap "
               << Utils::DebugNameToString(heapDesc.debugName) << " at offset " << offset << " because it requires "
               << memReq.size << " bytes,"
               << " and the heap capacity is " << heapDesc.capacity << " bytes";

            Error(ss.str());
            return false;
        }

        if (memReq.alignment != 0 && (offset % memReq.alignment) != 0)
        {
            std::stringstream ss;
            ss << "Texture " << Utils::DebugNameToString(textureDesc.debugName) << " is placed in heap "
               << Utils::DebugNameToString(heapDesc.debugName) << " at invalid alignment: required alignment to "
               << memReq.alignment << " bytes,"
               << " actual offset is " << offset << " bytes";

            Error(ss.str());
            return false;
        }

        return m_Device->BindTextureMemory(texture, heap, offset);
    }

    TextureHandle DeviceWrapper::CreateHandleForNativeTexture(ObjectType objectType, Object texture,
                                                              const TextureDesc &desc)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return nullptr;
        }

        return m_Device->CreateHandleForNativeTexture(objectType, texture, desc);
    }

    // staging 按公开纹理形状和 CPU 方向准入. 实际行距和设备存储由后端创建时确定.
    StagingTextureHandle DeviceWrapper::CreateStagingTexture(const TextureDesc &d, CpuAccessMode cpuAccess)
    {
        if (Profile::IsOpenGL(m_Device) &&
            (d.isVirtual || d.isShadingRateSurface || d.sharedResourceFlags != SharedResourceFlags::None ||
             (d.initialState & Profile::OpenGLExcludedStates) != 0))
        {
            Profile::RejectOpenGL(m_Device);
            return nullptr;
        }
        if (!Input::CheckTextureDesc(m_Device, d))
        {
            return nullptr;
        }
        if (Profile::IsOpenGL(m_Device) && !Transfer::StagingTextureShape(d))
        {
            Error("Unsupported: OpenGL staging requires a single-sample planar texture shape");
            return nullptr;
        }
        if (cpuAccess == CpuAccessMode::None || cpuAccess > CpuAccessMode::Write)
        {
            Error("InvalidArgument: staging texture requires Read or Write CPU access");
            return nullptr;
        }

        TextureDesc patchedDesc = d;
        if (patchedDesc.debugName.empty())
        {
            patchedDesc.debugName = Utils::GenerateTextureDebugName(patchedDesc);
        }

        return m_Device->CreateStagingTexture(patchedDesc, cpuAccess);
    }

    // 输出指针和切片先通过公共校验. 不在包装层推算行距或缓存上一次映射结果.
    void *DeviceWrapper::MapStagingTexture(StagingTexture *tex, const TextureSlice &slice, CpuAccessMode cpuAccess,
                                           size_t *outRowPitch)
    {
        if (!tex || !outRowPitch || cpuAccess == CpuAccessMode::None || cpuAccess > CpuAccessMode::Write)
        {
            Error("InvalidArgument: required staging texture/pitch output or CPU access is invalid");
            return nullptr;
        }
        if (!Input::CheckTextureSlice(m_Device, tex->GetDesc(), slice))
        {
            return nullptr;
        }
        if (Profile::IsOpenGL(m_Device) && !Transfer::WholeSlice(tex->GetDesc(), slice.Resolve(tex->GetDesc())))
        {
            Error("InvalidArgument: staging map requires one complete mip/layer");
            return nullptr;
        }

        // pitch 和地址都来自同一次底层 Map. 当前包能否读取由实际设备的完成状态决定.
        return m_Device->MapStagingTexture(tex, slice, cpuAccess, outRowPitch);
    }

    void DeviceWrapper::UnmapStagingTexture(StagingTexture *tex)
    {
        if (!tex)
        {
            Error("InvalidArgument: null staging texture");
            return;
        }

        m_Device->UnmapStagingTexture(tex);
    }

    // 普通缓冲和 volatile 共用逻辑描述检查, 不把后端的多版本容量暴露成公开 byteSize.
    BufferHandle DeviceWrapper::CreateBuffer(const BufferDesc &d)
    {
        if (!Input::CheckBufferDesc(m_Device, d, true))
        {
            return nullptr;
        }
        BufferDesc patchedDesc = d;
        if (patchedDesc.debugName.empty())
        {
            patchedDesc.debugName = Utils::GenerateBufferDebugName(patchedDesc);
        }
        return m_Device->CreateBuffer(patchedDesc);
    }

    void *DeviceWrapper::MapBuffer(Buffer *b, CpuAccessMode mapFlags)
    {
        // 包装只按声明过滤方向. 是否属于当前设备, 是否已有映射和读写能否交接由底层判定.
        if (!b || mapFlags == CpuAccessMode::None || mapFlags > CpuAccessMode::Write)
        {
            Error("InvalidArgument: buffer and Read/Write access are required");
            return nullptr;
        }
        if (!Input::CheckBufferDesc(m_Device, b->GetDesc()))
        {
            return nullptr;
        }
        if (b->GetDesc().cpuAccess != mapFlags)
        {
            Error("InvalidArgument: map access differs from buffer CPU access");
            return nullptr;
        }

        return m_Device->MapBuffer(b, mapFlags);
    }

    void DeviceWrapper::UnmapBuffer(Buffer *b)
    {
        // 已借出的指针必须由原设备回收. 包装不另存映射标记, 也不从 void 返回推定写入成功.
        if (!b || b->GetDesc().cpuAccess == CpuAccessMode::None)
        {
            Error("InvalidArgument: CPU-visible buffer is required");
            return;
        }
        if (!Input::CheckBufferDesc(m_Device, b->GetDesc()))
        {
            return;
        }

        m_Device->UnmapBuffer(b);
    }

    MemoryRequirements DeviceWrapper::GetBufferMemoryRequirements(Buffer *buffer)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return {};
        }

        if (buffer == nullptr)
        {
            Error("getBufferMemoryRequirements: buffer is NULL");
            return MemoryRequirements();
        }

        const MemoryRequirements memReq = m_Device->GetBufferMemoryRequirements(buffer);

        if (memReq.size == 0)
        {
            std::stringstream ss;
            ss << "Invalid buffer " << Utils::DebugNameToString(buffer->GetDesc().debugName)
               << ": "
                  "getBufferMemoryRequirements returned zero size";

            Error(ss.str());
        }

        return memReq;
    }

    bool DeviceWrapper::BindBufferMemory(Buffer *buffer, Heap *heap, uint64_t offset)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return false;
        }

        if (buffer == nullptr)
        {
            Error("bindBufferMemory: texture is NULL");
            return false;
        }

        if (heap == nullptr)
        {
            Error("bindBufferMemory: heap is NULL");
            return false;
        }

        const HeapDesc &heapDesc = heap->GetDesc();
        const BufferDesc &bufferDesc = buffer->GetDesc();

        if (!bufferDesc.isVirtual)
        {
            std::stringstream ss;
            ss << "Cannot perform bindBufferMemory on buffer " << Utils::DebugNameToString(bufferDesc.debugName)
               << " because it was created with isVirtual = false";

            Error(ss.str());
            return false;
        }

        MemoryRequirements memReq = m_Device->GetBufferMemoryRequirements(buffer);

        if (memReq.size == 0 || memReq.alignment == 0 || offset > heapDesc.capacity ||
            memReq.size > heapDesc.capacity - offset)
        {
            std::stringstream ss;
            ss << "Buffer " << Utils::DebugNameToString(bufferDesc.debugName) << " does not fit into heap "
               << Utils::DebugNameToString(heapDesc.debugName) << " at offset " << offset << " because it requires "
               << memReq.size << " bytes,"
               << " and the heap capacity is " << heapDesc.capacity << " bytes";

            Error(ss.str());
            return false;
        }

        if (memReq.alignment != 0 && (offset % memReq.alignment) != 0)
        {
            std::stringstream ss;
            ss << "Buffer " << Utils::DebugNameToString(bufferDesc.debugName) << " is placed in heap "
               << Utils::DebugNameToString(heapDesc.debugName) << " at invalid alignment: required alignment to "
               << memReq.alignment << " bytes,"
               << " actual offset is " << offset << " bytes";

            Error(ss.str());
            return false;
        }

        return m_Device->BindBufferMemory(buffer, heap, offset);
    }

    BufferHandle DeviceWrapper::CreateHandleForNativeBuffer(ObjectType objectType, Object buffer,
                                                            const BufferDesc &desc)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return nullptr;
        }

        return m_Device->CreateHandleForNativeBuffer(objectType, buffer, desc);
    }

    // 只接受单个明确阶段及可读输入. 字节码结构和已启用功能由目标后端核对.
    ShaderHandle DeviceWrapper::CreateShader(const ShaderDesc &d, const void *binary, const size_t binarySize)
    {
        if (Profile::IsOpenGL(m_Device) && Profile::HasExcludedShaderExtensions(d))
        {
            Profile::RejectOpenGL(m_Device);
            return nullptr;
        }
        switch (d.shaderType)
        {
        case ShaderType::Compute:
        case ShaderType::Vertex:
        case ShaderType::Hull:
        case ShaderType::Domain:
        case ShaderType::Geometry:
        case ShaderType::Pixel:
        case ShaderType::Amplification:
        case ShaderType::Mesh:
        case ShaderType::RayGeneration:
        case ShaderType::AnyHit:
        case ShaderType::ClosestHit:
        case ShaderType::Miss:
        case ShaderType::Intersection:
        case ShaderType::Callable:
            break;
        default:
            Error("InvalidArgument: shader creation requires a single valid stage");
            return nullptr;
        }
        if (!binary || binarySize == 0 || (d.numCustomSemantics != 0 && !d.pCustomSemantics))
        {
            Error("InvalidArgument: shader binary/custom semantic storage is missing");
            return nullptr;
        }

        return m_Device->CreateShader(d, binary, binarySize);
    }

    ShaderHandle DeviceWrapper::CreateShaderSpecialization(Shader *baseShader, const ShaderSpecialization *constants,
                                                           uint32_t numConstants)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return nullptr;
        }

        if (!Profile::QueryFeatureSupport(m_Device, Feature::ShaderSpecializations))
        {
            std::stringstream ss;
            ss << "The current graphics API (" << Utils::GraphicsAPIToString(m_Device->GetGraphicsAPI())
               << ") "
                  "doesn't support shader specializations";
            Error(ss.str());
            return nullptr;
        }
        if (!baseShader || !constants || numConstants == 0)
        {
            Error("InvalidArgument: shader and specialization storage are required");
            return nullptr;
        }

        if (constants == nullptr || numConstants == 0)
        {
            Error("Both 'constants' and 'numConstatns' must be non-zero in createShaderSpecialization");
            return nullptr;
        }

        if (baseShader == nullptr)
        {
            Error("baseShader must be non-null in createShaderSpecialization");
            return nullptr;
        }

        return m_Device->CreateShaderSpecialization(baseShader, constants, numConstants);
    }

    Physara::RHI::ShaderLibraryHandle DeviceWrapper::CreateShaderLibrary(const void *binary, const size_t binarySize)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return nullptr;
        }
        if (!binary || binarySize == 0)
        {
            Error("InvalidArgument: shader library binary is required");
            return nullptr;
        }

        return m_Device->CreateShaderLibrary(binary, binarySize);
    }

    // 在委托前排除无效枚举或非有限采样参数. 原生支持范围仍随设备决定.
    SamplerHandle DeviceWrapper::CreateSampler(const SamplerDesc &d)
    {
        if (d.addressU > SamplerAddressMode::MirrorOnce || d.addressV > SamplerAddressMode::MirrorOnce ||
            d.addressW > SamplerAddressMode::MirrorOnce || d.reductionType > SamplerReductionType::Maximum ||
            !std::isfinite(d.maxAnisotropy) || d.maxAnisotropy < 1.f || !std::isfinite(d.mipBias))
        {
            Error("InvalidArgument: sampler enum/anisotropy/bias is invalid");
            return nullptr;
        }

        return m_Device->CreateSampler(d);
    }

    InputLayoutHandle DeviceWrapper::CreateInputLayout(const VertexAttributeDesc *d, uint32_t attributeCount,
                                                       Shader *vertexShader)
    {
        if ((attributeCount != 0 && !d) || attributeCount > MaxVertexAttributes)
        {
            Error("InvalidArgument: vertex attribute storage/count is invalid");
            return nullptr;
        }
        // 一个数组属性占多个输入位置. 按展开后的总量检查容量, 同一缓冲槽还须共享步长和步进频率.
        uint32_t totalAttributes = 0;
        for (uint32_t index = 0; index < attributeCount; ++index)
        {
            const auto &attribute = d[index];
            if (attribute.format == Format::UNKNOWN || attribute.format >= Format::COUNT || attribute.arraySize == 0 ||
                attribute.bufferIndex >= MaxVertexAttributes ||
                attribute.arraySize > MaxVertexAttributes - totalAttributes)
            {
                Error("InvalidArgument: vertex attribute format/array/buffer slot is invalid");
                return nullptr;
            }
            totalAttributes += attribute.arraySize;
            const auto &format = GetFormatInfo(attribute.format);
            if (format.blockSize != 1 || format.kind == FormatKind::DepthStencil || format.bytesPerBlock == 0 ||
                uint64_t(attribute.offset) + uint64_t(attribute.arraySize) * format.bytesPerBlock >
                    std::numeric_limits<uint32_t>::max())
            {
                Error("InvalidArgument: vertex attribute offset/extent is not representable");
                return nullptr;
            }
            if (!(QueryFormatSupport(attribute.format) & FormatSupport::VertexBuffer))
            {
                Error("Unsupported: vertex format");
                return nullptr;
            }
            for (uint32_t prior = 0; prior < index; ++prior)
            {
                if (d[prior].bufferIndex == attribute.bufferIndex &&
                    (d[prior].elementStride != attribute.elementStride ||
                     d[prior].isInstanced != attribute.isInstanced))
                {
                    Error("InvalidArgument: vertex buffer attributes disagree on stride or frequency");
                    return nullptr;
                }
            }
        }
        if (m_Device->GetGraphicsAPI() == GraphicsAPI::D3D11 && !vertexShader)
        {
            Error("InvalidArgument: D3D11 input layout requires a vertex shader");
            return nullptr;
        }
        if (vertexShader && !ValidateShaderType(ShaderType::Vertex, vertexShader->GetDesc(), "CreateInputLayout"))
        {
            return nullptr;
        }

        return m_Device->CreateInputLayout(d, attributeCount, vertexShader);
    }

    // 事件只转交有效的查询和队列参数. 包装不维护独立快照, Poll 与 Wait 观察同一后端.
    EventQueryHandle DeviceWrapper::CreateEventQuery()
    {
        return m_Device->CreateEventQuery();
    }

    void DeviceWrapper::SetEventQuery(EventQuery *query, CommandQueue queue)
    {
        if (!Profile::CheckQueue(m_Device, queue))
        {
            return;
        }
        if (!query)
        {
            Error("InvalidArgument: query is null");
            return;
        }

        m_Device->SetEventQuery(query, queue);
    }

    bool DeviceWrapper::PollEventQuery(EventQuery *query)
    {
        if (!query)
        {
            Error("InvalidArgument: query is null");
            return false;
        }

        return m_Device->PollEventQuery(query);
    }

    void DeviceWrapper::WaitEventQuery(EventQuery *query)
    {
        if (!query)
        {
            Error("InvalidArgument: query is null");
            return;
        }

        m_Device->WaitEventQuery(query);
    }

    void DeviceWrapper::ResetEventQuery(EventQuery *query)
    {
        if (!query)
        {
            Error("InvalidArgument: query is null");
            return;
        }

        m_Device->ResetEventQuery(query);
    }

    // 计时查询的容量, 可用性和取值均由后端管理. 零秒与错误须结合查询状态和诊断区分.
    TimerQueryHandle DeviceWrapper::CreateTimerQuery()
    {
        return m_Device->CreateTimerQuery();
    }

    bool DeviceWrapper::PollTimerQuery(TimerQuery *query)
    {
        if (!query)
        {
            Error("InvalidArgument: query is null");
            return false;
        }

        return m_Device->PollTimerQuery(query);
    }

    float DeviceWrapper::GetTimerQueryTime(TimerQuery *query)
    {
        if (!query)
        {
            Error("InvalidArgument: query is null");
            return 0.f;
        }

        return m_Device->GetTimerQueryTime(query);
    }

    void DeviceWrapper::ResetTimerQuery(TimerQuery *query)
    {
        if (!query)
        {
            Error("InvalidArgument: query is null");
            return;
        }

        return m_Device->ResetTimerQuery(query);
    }

    GraphicsAPI DeviceWrapper::GetGraphicsAPI()
    {
        return m_Device->GetGraphicsAPI();
    }

    FramebufferHandle DeviceWrapper::CreateFramebuffer(const FramebufferDesc &desc)
    {
        // 逐项核对纹理及视图解释后再计算尺寸. 下方的 Resolve 只用于比较, 委托时仍传入原始范围.
        if (desc.shadingRateAttachment.texture && Profile::RejectOpenGL(m_Device))
        {
            return nullptr;
        }
        for (const auto &attachment : desc.colorAttachments)
        {
            if (!Input::CheckTextureRange(m_Device, attachment.texture, attachment.subresources, true))
            {
                return nullptr;
            }
            if (!Input::CheckViewFormat(m_Device, attachment.texture->GetDesc(), attachment.format,
                                        FormatSupport::RenderTarget))
            {
                return nullptr;
            }
        }
        if (desc.depthAttachment.texture &&
            (!Input::CheckTextureRange(m_Device, desc.depthAttachment.texture, desc.depthAttachment.subresources,
                                       true) ||
             !Input::CheckViewFormat(m_Device, desc.depthAttachment.texture->GetDesc(), desc.depthAttachment.format,
                                     FormatSupport::DepthStencil)))
        {
            return nullptr;
        }
        if (desc.shadingRateAttachment.texture &&
            !Input::CheckTextureRange(m_Device, desc.shadingRateAttachment.texture,
                                      desc.shadingRateAttachment.subresources, true))
        {
            return nullptr;
        }

        // 优先以深度附件为基准. 没有深度时由第一项颜色确定整组的尺寸, 层数和样本.
        uint32_t width = 0;
        uint32_t height = 0;
        uint32_t arraySize = 0;
        uint32_t sampleCount = 0;
        uint32_t sampleQuality = 0;

        if (desc.depthAttachment.texture)
        {
            TextureDesc const &d = desc.depthAttachment.texture->GetDesc();

            TextureSubresourceSet const subresources = desc.depthAttachment.subresources.Resolve(d, true);

            uint32_t const mipWidth = std::max(d.width >> subresources.baseMipLevel, 1u);
            uint32_t const mipHeight = std::max(d.height >> subresources.baseMipLevel, 1u);

            width = mipWidth;
            height = mipHeight;
            arraySize = subresources.numArraySlices;
            sampleCount = d.sampleCount;
            sampleQuality = d.sampleQuality;

            if (!d.isRenderTarget)
            {
                std::stringstream ss;
                ss << "Depth attachment texture " << Utils::DebugNameToString(d.debugName)
                   << " must be created with isRenderTarget = true";
                Error(ss.str());
                return nullptr;
            }

            FormatInfo const &formatInfo = GetFormatInfo(d.format);
            if (formatInfo.kind != FormatKind::DepthStencil)
            {
                std::stringstream ss;
                ss << "Depth attachment texture " << Utils::DebugNameToString(d.debugName) << " has a format "
                   << formatInfo.name << " that does not support depth or stencil";
                Error(ss.str());
                return nullptr;
            }
        }

        for (size_t i = 0; i < desc.colorAttachments.size(); ++i)
        {
            FramebufferAttachment const &att = desc.colorAttachments[i];
            if (!att.texture)
            {
                std::stringstream ss;
                ss << "Color attachment " << i << " is NULL";
                Error(ss.str());
                return nullptr;
            }

            TextureDesc const &d = att.texture->GetDesc();
            if (!d.isRenderTarget)
            {
                std::stringstream ss;
                ss << "Color attachment  " << i << " texture " << Utils::DebugNameToString(d.debugName)
                   << " must be created with isRenderTarget = true";
                Error(ss.str());
                return nullptr;
            }

            TextureSubresourceSet const subresources = att.subresources.Resolve(d, true);

            uint32_t const mipWidth = std::max(d.width >> subresources.baseMipLevel, 1u);
            uint32_t const mipHeight = std::max(d.height >> subresources.baseMipLevel, 1u);

            if (!width || !height || !arraySize || !sampleCount)
            {
                width = mipWidth;
                height = mipHeight;
                arraySize = subresources.numArraySlices;
                sampleCount = d.sampleCount;
                sampleQuality = d.sampleQuality;
            }
            else
            {
                if (width != mipWidth || height != mipHeight || arraySize != subresources.numArraySlices ||
                    sampleCount != d.sampleCount || sampleQuality != d.sampleQuality)
                {
                    std::stringstream ss;
                    ss << "Color attachment " << i << " texture " << Utils::DebugNameToString(d.debugName)
                       << " has dimensions " << mipWidth << "x" << mipHeight << " with " << subresources.numArraySlices
                       << " array slice(s) and " << sampleCount
                       << " sample(s), which do not match the dimensions of depth"
                       << " or previous color attachments " << width << "x" << height << " with " << arraySize
                       << " array slice(s) and " << sampleCount << " sample(s)";
                    Error(ss.str());
                    return nullptr;
                }
            }

            FormatInfo const &formatInfo = GetFormatInfo(d.format);
            if (!formatInfo.hasRed)
            {
                std::stringstream ss;
                ss << "Color attachment " << i << " texture " << Utils::DebugNameToString(d.debugName)
                   << " has a format " << formatInfo.name << " that does not have color or alpha channels";
                Error(ss.str());
                return nullptr;
            }

            if (formatInfo.blockSize > 1)
            {
                std::stringstream ss;
                ss << "Color attachment " << i << " texture " << Utils::DebugNameToString(d.debugName)
                   << " has a format " << formatInfo.name
                   << " that is block-compressed. Block-compressed formats are not supported for render targets.";
                Error(ss.str());
                return nullptr;
            }
        }

        if (desc.shadingRateAttachment.texture)
        {
            TextureDesc const &d = desc.shadingRateAttachment.texture->GetDesc();

            // The shading rate attachment must be an R8_UINT format and have a single sample.
            // Its dimensions may be different (smaller) from the color attachments.
            // Not sure about array size or how VRS works with rendering into a texture array.

            if (d.format != Format::R8_UINT)
            {
                FormatInfo const &formatInfo = GetFormatInfo(d.format);

                std::stringstream ss;
                ss << "Shading rate attachment texture " << Utils::DebugNameToString(d.debugName) << " has a format "
                   << formatInfo.name << " that is not R8_UINT";
                Error(ss.str());
                return nullptr;
            }

            if (d.sampleCount != 1)
            {
                std::stringstream ss;
                ss << "Shading rate attachment texture " << Utils::DebugNameToString(d.debugName)
                   << " has a sample count " << d.sampleCount << " that is not 1";
                Error(ss.str());
                return nullptr;
            }

            if (!d.isShadingRateSurface)
            {
                std::stringstream ss;
                ss << "Shading rate attachment texture " << Utils::DebugNameToString(d.debugName)
                   << " must be created with isShadingRateSurface = true";
                Error(ss.str());
                return nullptr;
            }
        }

        // 同一逻辑设备的归属, 实际挂载分量和原生视图寿命由最终组装附件的后端负责.
        return m_Device->CreateFramebuffer(desc);
    }

    // 将资源项映射到完整逻辑身份并累计各类范围, 保留 arrayElement 而非仅按 slot 去重.
    static void UpdateBindingSummaryWithLocation(MessageCallback *messageCallback, ResourceType type,
                                                 BindingLocation location, BindingSummary &bindings,
                                                 BindingLocationSet &duplicates)
    {
        switch (type)
        {
        case ResourceType::Texture_SRV:
        case ResourceType::TypedBuffer_SRV:
        case ResourceType::StructuredBuffer_SRV:
        case ResourceType::RawBuffer_SRV:
        case ResourceType::RayTracingAccelStruct:
            location.type = GraphicsResourceType::SRV;
            bindings.rangeSRV.Add(location.slot);
            break;

        case ResourceType::Texture_UAV:
        case ResourceType::TypedBuffer_UAV:
        case ResourceType::StructuredBuffer_UAV:
        case ResourceType::RawBuffer_UAV:
        case ResourceType::SamplerFeedbackTexture_UAV:
            location.type = GraphicsResourceType::UAV;
            bindings.rangeUAV.Add(location.slot);
            break;

        case ResourceType::ConstantBuffer:
        case ResourceType::VolatileConstantBuffer:
        case ResourceType::PushConstants:
            location.type = GraphicsResourceType::CB;
            bindings.rangeCB.Add(location.slot);
            if (type == ResourceType::VolatileConstantBuffer)
            {
                ++bindings.numVolatileCBs;
            }
            break;

        case ResourceType::Sampler:
            location.type = GraphicsResourceType::Sampler;
            bindings.rangeSampler.Add(location.slot);
            break;

        case ResourceType::None:
        case ResourceType::Count:
        default:
        {
            std::stringstream ss;
            ss << "Invalid layout item type " << (int)type;
            messageCallback->Message(MessageSeverity::Error, ss.str().c_str());
            break;
        }
        }

        if (bindings.locations.find(location) != bindings.locations.end())
        {
            duplicates.insert(location);
        }
        else
        {
            bindings.locations.insert(location);
        }
    }

    // 展开布局中声明的数组元素, registerSpace 已由调用方按当前 API/set 策略解释.
    static void FillBindingLayoutSummary(MessageCallback *messageCallback, BindingLayoutDesc const &desc,
                                         uint32_t registerSpace, BindingSummary &bindings,
                                         BindingLocationSet &duplicates)
    {
        for (const auto &item : desc.bindings)
        {
            BindingLocation location;
            location.registerSpace = registerSpace;
            location.slot = item.slot;
            uint32_t arraySize = item.GetArraySize();
            for (location.arrayElement = 0; location.arrayElement < arraySize; ++location.arrayElement)
            {
                UpdateBindingSummaryWithLocation(messageCallback, item.type, location, bindings, duplicates);
            }
        }
    }

    // 汇总实际 set 项的逻辑位置和 volatile 常量数, 供声明与实参的集合比较.
    static void FillBindingSetSummary(MessageCallback *messageCallback, BindingSetDesc const &desc,
                                      bool ignoreRegisterSpaces, uint32_t registerSpace, BindingSummary &bindings,
                                      BindingLocationSet &duplicates)
    {
        for (const auto &item : desc.bindings)
        {
            BindingLocation location;
            location.registerSpace = ignoreRegisterSpaces ? 0 : registerSpace;
            location.slot = item.slot;
            location.arrayElement = item.arrayElement;
            UpdateBindingSummaryWithLocation(messageCallback, item.type, location, bindings, duplicates);
        }
    }

    template <typename ItemType, typename DescType>
    // 按 ShaderType 从不同 Pipeline 描述中选择当前阶段, 不支持的阶段返回空.
    static const ItemType *SelectShaderStage(const DescType &desc, ShaderType stage)
    {
        switch (stage)
        {
        case ShaderType::Vertex:
            return &desc.VS;
        case ShaderType::Hull:
            return &desc.HS;
        case ShaderType::Domain:
            return &desc.DS;
        case ShaderType::Geometry:
            return &desc.GS;
        case ShaderType::Pixel:
            return &desc.PS;
        case ShaderType::Compute:
            return &desc.CS;
        default:
            Utils::InvalidEnum();
            return nullptr;
        }
    }

    template <typename ItemType, typename DescType>
    // Graphics Pipeline 描述的固定阶段选择器, 与通用布局验证共用阶段遍历.
    static const ItemType *SelectGraphicsShaderStage(const DescType &desc, ShaderType stage)
    {
        switch (stage) // NOLINT(clang-diagnostic-switch-enum)
        {
        case ShaderType::Vertex:
            return &desc.VS;
        case ShaderType::Hull:
            return &desc.HS;
        case ShaderType::Domain:
            return &desc.DS;
        case ShaderType::Geometry:
            return &desc.GS;
        case ShaderType::Pixel:
            return &desc.PS;
        default:
            Utils::InvalidEnum();
            return nullptr;
        }
    }

    template <typename ItemType, typename DescType>
    // Meshlet Pipeline 的阶段选择适配, 保留通用接口但不扩大当前 GL 策略.
    static const ItemType *SelectMeshletShaderStage(const DescType &desc, ShaderType stage)
    {
        switch (stage) // NOLINT(clang-diagnostic-switch-enum)
        {
        case ShaderType::Amplification:
            return &desc.AS;
        case ShaderType::Mesh:
            return &desc.MS;
        case ShaderType::Pixel:
            return &desc.PS;
        default:
            Utils::InvalidEnum();
            return nullptr;
        }
    }

    static const ShaderType GraphicsShaderStages[] = {ShaderType::Vertex, ShaderType::Hull, ShaderType::Domain,
                                                      ShaderType::Geometry, ShaderType::Pixel};

    static const ShaderType MeshletShaderStages[] = {ShaderType::Amplification, ShaderType::Mesh, ShaderType::Pixel};

    bool DeviceWrapper::ValidatePipelineBindingLayouts(
        const StaticVector<BindingLayoutHandle, MaxBindingLayouts> &bindingLayouts,
        const std::vector<Shader *> &shaders) const
    {
        // 先检查可读描述, 模式, set 与唯一 push 声明. 映射有误时不能先按阶段汇总,
        // 否则相同 set 的声明可能被误报为普通槽位重复, 丢失两个布局下标.
        std::array<std::optional<uint32_t>, MaxBindingLayouts> explicitSets{};
        std::optional<uint32_t> firstLayout;
        std::optional<uint32_t> pushLayout;
        uint32_t pushSlot = 0;
        for (uint32_t index = 0; index < bindingLayouts.size(); ++index)
        {
            const auto &layout = bindingLayouts[index];
            if (!layout)
            {
                Error("InvalidArgument: null pipeline binding layout");
                return false;
            }
            if (const auto *desc = layout->GetDesc())
            {
                if (!Input::CheckBindingLayoutDesc(m_Device, *desc))
                {
                    return false;
                }
                if (!firstLayout)
                {
                    firstLayout = index;
                }
                else if (desc->registerSpaceIsDescriptorSet !=
                         bindingLayouts[*firstLayout]->GetDesc()->registerSpaceIsDescriptorSet)
                {
                    Error("layout.mixedSetModes layout=" + std::to_string(index) +
                          " first layout=" + std::to_string(*firstLayout));
                    return false;
                }

                const auto set = desc->registerSpace;
                if (desc->registerSpaceIsDescriptorSet)
                {
                    // 非法 set 不能再用作映射下标; Debug/Release 都在底层 Pipeline 工作前结束校验.
                    if (set >= MaxBindingLayouts)
                    {
                        Error("layout.setPositions layout=" + std::to_string(index) + " set=" + std::to_string(set) +
                              " available=" + std::to_string(MaxBindingLayouts));
                        return false;
                    }
                    if (explicitSets[set])
                    {
                        Error("layout.duplicateSet layout=" + std::to_string(index) + " set=" + std::to_string(set) +
                              " first layout=" + std::to_string(*explicitSets[set]));
                        return false;
                    }
                    explicitSets[set] = index;
                }

                for (const auto &item : desc->bindings)
                {
                    if (item.type != ResourceType::PushConstants)
                    {
                        continue;
                    }
                    if (pushLayout)
                    {
                        Error("layout.duplicatePush layout=" + std::to_string(index) +
                              " slot=" + std::to_string(item.slot) + " first layout=" + std::to_string(*pushLayout) +
                              " slot=" + std::to_string(pushSlot));
                        return false;
                    }
                    pushLayout = index;
                    pushSlot = item.slot;
                }
            }
            else if (Profile::RejectOpenGL(m_Device))
            {
                return false;
            }
        }
        const int numBindingLayouts = int(bindingLayouts.size());
        bool anyErrors = false;
        bool anyDuplicateBindings = false;
        bool anyOverlappingBindings = false;
        std::stringstream ssDuplicateBindings;
        std::stringstream ssOverlappingBindings;

        // 先按 API/set 策略解释有效空间, 再按实际阶段合并可见布局的完整位置身份.
        // 单独 BindingSet 没有 Pipeline 位置, 在其本地声明/实参比较时继续使用自身布局空间.
        bool const ignoreRegisterSpaces = (m_Device->GetGraphicsAPI() == GraphicsAPI::D3D11);

        for (Shader *shader : shaders)
        {
            ShaderType stage = shader->GetDesc().shaderType;

            // 汇总元素拥有会分配的集合; 普通数组构造允许异常传播, 不经 StaticVector 的 noexcept resize.
            std::array<BindingSummary, MaxBindingLayouts> bindingsPerLayout;

            // Accumulate binding information about the stage from all layouts

            for (int layoutIndex = 0; layoutIndex < numBindingLayouts; layoutIndex++)
            {
                if (bindingLayouts[layoutIndex] == nullptr)
                {
                    std::stringstream ss;
                    ss << "Binding layout in slot " << layoutIndex << " is NULL";
                    Error(ss.str());
                    anyErrors = true;
                }
                else
                {
                    const BindingLayoutDesc *layoutDesc = bindingLayouts[layoutIndex]->GetDesc();

                    if (layoutDesc)
                    {
                        if (!(layoutDesc->visibility & stage))
                        {
                            continue;
                        }

                        BindingLocationSet duplicates;
                        // 顺序布局自身的空间都为零. GL 和 Vulkan 须先换成管线下标再求交集,
                        // 否则两个不同集合的 t0 会被判为同一位置. 显式布局仍按声明空间逐一核对.
                        const uint32_t registerSpace =
                            ignoreRegisterSpaces ? 0u
                            : ((Profile::IsOpenGL(m_Device) || m_Device->GetGraphicsAPI() == GraphicsAPI::VULKAN) &&
                               !layoutDesc->registerSpaceIsDescriptorSet)
                                ? uint32_t(layoutIndex)
                                : layoutDesc->registerSpace;
                        FillBindingLayoutSummary(m_MessageCallback, *layoutDesc, registerSpace,
                                                 bindingsPerLayout[layoutIndex], duplicates);

                        // Layouts with duplicates should not have passed validation in createBindingLayout
                        assert(duplicates.empty());
                    }
                }
            }

            // Check for multiple layouts declaring the same bindings

            if (numBindingLayouts > 1)
            {
                BindingSummary bindings = bindingsPerLayout[0];
                BindingSummary duplicates;

                for (int layoutIndex = 1; layoutIndex < numBindingLayouts; layoutIndex++)
                {
                    SetUnionInplace(duplicates.locations,
                                    SetIntersection(bindings.locations, bindingsPerLayout[layoutIndex].locations));
                    SetUnionInplace(bindings.locations, bindingsPerLayout[layoutIndex].locations);
                }

                if (duplicates.Any())
                {
                    if (!anyDuplicateBindings)
                    {
                        ssDuplicateBindings << "Same bindings defined by more than one layout in this pipeline:";
                    }

                    ssDuplicateBindings << std::endl
                                        << Utils::ShaderStageToString(stage) << ": " << duplicates.locations;

                    anyDuplicateBindings = true;
                }
                else if (m_Device->GetGraphicsAPI() == GraphicsAPI::D3D11)
                {
                    // Check for overlapping layouts on DX11, because the backend implements each binding set as a single
                    // call to a function like PSSetShaderResources. If binding sets overlap, a set with higher index
                    // will overwrite bindings from the lower-indexed sets, even if they are on different slots.
                    // Do this only when there are no duplicates, as with duplicates the layouts will always overlap.

                    bool overlapSRV = false;
                    bool overlapSampler = false;
                    bool overlapUAV = false;
                    bool overlapCB = false;

                    for (int i = 0; i < numBindingLayouts - 1; i++)
                    {
                        const BindingSummary &set1 = bindingsPerLayout[i];

                        for (int j = i + 1; j < numBindingLayouts; j++)
                        {
                            const BindingSummary &set2 = bindingsPerLayout[j];

                            overlapSRV = overlapSRV || set1.rangeSRV.OverlapsWith(set2.rangeSRV);
                            overlapSampler = overlapSampler || set1.rangeSampler.OverlapsWith(set2.rangeSampler);
                            overlapUAV = overlapUAV || set1.rangeUAV.OverlapsWith(set2.rangeUAV);
                            overlapCB = overlapCB || set1.rangeCB.OverlapsWith(set2.rangeCB);
                        }
                    }

                    if (overlapSRV || overlapSampler || overlapUAV || overlapCB)
                    {
                        if (!anyOverlappingBindings)
                        {
                            ssOverlappingBindings << "Binding layouts have overlapping register ranges:";
                        }

                        ssOverlappingBindings << std::endl << Utils::ShaderStageToString(stage) << ": ";

                        bool first = true;
                        auto append = [&first, &ssOverlappingBindings](bool value, const char *text)
                        {
                            if (value)
                            {
                                if (!first)
                                {
                                    ssOverlappingBindings << ", ";
                                }
                                ssOverlappingBindings << text;
                                first = false;
                            }
                        };

                        append(overlapSRV, "SRV");
                        append(overlapSampler, "Sampler");
                        append(overlapUAV, "UAV");
                        append(overlapCB, "CB");

                        anyOverlappingBindings = true;
                    }
                }
            }
        }

        if (anyDuplicateBindings)
        {
            Error(ssDuplicateBindings.str());
            anyErrors = true;
        }

        if (anyOverlappingBindings)
        {
            Error(ssOverlappingBindings.str());
            anyErrors = true;
        }

        return !anyErrors;
    }

    bool DeviceWrapper::ValidateShaderType(ShaderType expected, const ShaderDesc &shaderDesc,
                                           const char *function) const
    {
        if (Profile::IsOpenGL(m_Device) && Profile::HasExcludedShaderExtensions(shaderDesc))
        {
            Profile::RejectOpenGL(m_Device);
            return false;
        }
        if (expected == shaderDesc.shaderType)
        {
            return true;
        }

        std::stringstream ss;
        ss << "Unexpected shader type used in " << function
           << ": expected shaderType = " << Utils::ShaderStageToString(expected)
           << ", actual shaderType = " << Utils::ShaderStageToString(shaderDesc.shaderType) << " in "
           << Utils::DebugNameToString(shaderDesc.debugName) << ":" << shaderDesc.entryName;
        Error(ss.str());
        return false;
    }

    bool DeviceWrapper::ValidateRenderState(const RenderState &renderState, FramebufferInfo const &fbinfo) const
    {
        // 此处只有管线兼容信息. 按颜色次序核对每个目标的混合需求, 不依赖某帧的纹理身份.
        if (fbinfo.sampleCount != 1 && fbinfo.sampleCount != 2 && fbinfo.sampleCount != 4 && fbinfo.sampleCount != 8)
        {
            Error("InvalidArgument: invalid framebuffer sample count");
            return false;
        }
        if (Profile::IsOpenGL(m_Device) && fbinfo.sampleQuality != 0)
        {
            Profile::RejectOpenGL(m_Device);
            return false;
        }
        const auto &raster = renderState.rasterState;
        const auto &depth = renderState.depthStencilState;
        if (raster.fillMode > RasterFillMode::Wireframe || raster.cullMode > RasterCullMode::None ||
            !std::isfinite(raster.depthBiasClamp) || !std::isfinite(raster.slopeScaledDepthBias) ||
            depth.depthFunc < ComparisonFunc::Never || depth.depthFunc > ComparisonFunc::Always)
        {
            Error("InvalidArgument: invalid raster/depth state");
            return false;
        }
        for (const auto &face : {depth.frontFaceStencil, depth.backFaceStencil})
        {
            if (face.failOp < StencilOp::Keep || face.failOp > StencilOp::DecrementAndWrap ||
                face.depthFailOp < StencilOp::Keep || face.depthFailOp > StencilOp::DecrementAndWrap ||
                face.passOp < StencilOp::Keep || face.passOp > StencilOp::DecrementAndWrap ||
                face.stencilFunc < ComparisonFunc::Never || face.stencilFunc > ComparisonFunc::Always)
            {
                Error("InvalidArgument: invalid stencil state");
                return false;
            }
        }
        if (fbinfo.depthFormat != Format::UNKNOWN &&
            (fbinfo.depthFormat >= Format::COUNT || GetFormatInfo(fbinfo.depthFormat).kind != FormatKind::DepthStencil))
        {
            Error("InvalidArgument: invalid framebuffer depth format");
            return false;
        }
        auto validFactor = [](BlendFactor factor)
        {
            const auto value = uint8_t(factor);
            return (value >= 1 && value <= 11) || (value >= 14 && value <= 19);
        };
        for (size_t index = 0; index < fbinfo.colorFormats.size(); ++index)
        {
            const auto format = fbinfo.colorFormats[index];
            if (format != Format::UNKNOWN &&
                (format >= Format::COUNT || !GetFormatInfo(format).hasRed || GetFormatInfo(format).blockSize != 1))
            {
                Error("InvalidArgument: invalid framebuffer color format");
                return false;
            }
            const auto &target = renderState.blendState.targets[index];
            if (!validFactor(target.srcBlend) || !validFactor(target.destBlend) || !validFactor(target.srcBlendAlpha) ||
                !validFactor(target.destBlendAlpha) || target.blendOp < BlendOp::Add || target.blendOp > BlendOp::Max ||
                target.blendOpAlpha < BlendOp::Add || target.blendOpAlpha > BlendOp::Max ||
                (uint8_t(target.colorWriteMask) & ~0xfu) != 0)
            {
                Error("InvalidArgument: invalid blend state");
                return false;
            }
            // Vulkan 工厂会将附件格式和本位置的混合需求一起检查. 此处保留公共枚举和写掩码检查.
            if (format != Format::UNKNOWN && m_Device->GetGraphicsAPI() != GraphicsAPI::VULKAN)
            {
                const auto required = target.blendEnable ? (FormatSupport::RenderTarget | FormatSupport::Blendable)
                                                         : FormatSupport::RenderTarget;
                if ((m_Device->QueryFormatSupport(format) & required) != required)
                {
                    Error("Unsupported: framebuffer color/blend format usage");
                    return false;
                }
            }
        }

        if (renderState.depthStencilState.depthTestEnable || renderState.depthStencilState.stencilEnable)
        {
            if (fbinfo.depthFormat == Format::UNKNOWN)
            {
                Error("The depth-stencil state indicates that depth or stencil operations are used, "
                      "but the framebuffer info has no depth format.");
                return false;
            }
        }

        if (renderState.rasterState.conservativeRasterEnable &&
            !Profile::QueryFeatureSupport(m_Device, Feature::ConservativeRasterization))
        {
            Warning("Conservative rasterization is not supported on this device");
            return false;
        }

        return true;
    }

    bool DeviceWrapper::ValidateGraphicsPipelineDesc(const GraphicsPipelineDesc &pipelineDesc,
                                                     FramebufferInfo const &fbinfo) const
    {
        if (pipelineDesc.primType > PrimitiveType::PatchList ||
            (pipelineDesc.primType == PrimitiveType::PatchList && pipelineDesc.patchControlPoints == 0))
        {
            Error("InvalidArgument: invalid primitive/patch count");
            return false;
        }
        if (!pipelineDesc.VS)
        {
            Error("InvalidArgument: graphics pipeline requires a vertex shader");
            return false;
        }
        // 按阶段核对 Shader, 再检查布局和固定状态; 此 helper 不创建 Pipeline 或改写输入.
        // count 构造允许 MSVC Debug proxy 的分配失败沿普通 CPU 异常边界传播.
        std::vector<Shader *> shaders(0);

        for (ShaderType stage : GraphicsShaderStages)
        {
            Shader *shader = *SelectGraphicsShaderStage<ShaderHandle, GraphicsPipelineDesc>(pipelineDesc, stage);
            if (shader)
            {
                shaders.push_back(shader);

                if (!ValidateShaderType(stage, shader->GetDesc(), "createGraphicsPipeline"))
                {
                    return false;
                }
            }
        }

        if (!ValidatePipelineBindingLayouts(pipelineDesc.bindingLayouts, shaders))
        {
            return false;
        }

        return ValidateRenderState(pipelineDesc.renderState, fbinfo);
    }

    GraphicsPipelineHandle DeviceWrapper::CreateGraphicsPipeline(const GraphicsPipelineDesc &pipelineDesc,
                                                                 FramebufferInfo const &fbinfo)
    {
        if (Profile::RejectGraphicsPipeline(m_Device, pipelineDesc) ||
            !ValidateGraphicsPipelineDesc(pipelineDesc, fbinfo))
        {
            return nullptr;
        }

        return m_Device->CreateGraphicsPipeline(pipelineDesc, fbinfo);
    }

    GraphicsPipelineHandle DeviceWrapper::CreateGraphicsPipeline(const GraphicsPipelineDesc &pipelineDesc,
                                                                 Framebuffer *fb)
    {
        if (Profile::RejectGraphicsPipeline(m_Device, pipelineDesc))
        {
            return nullptr;
        }

        if (!fb)
        {
            Error("framebuffer is NULL");
            return nullptr;
        }

        if (!ValidateGraphicsPipelineDesc(pipelineDesc, fb->GetFramebufferInfo()))
        {
            return nullptr;
        }

        // 保留实际对象到原生工厂, 由 owner 检查归属后再提取兼容值, 不在包装层丢失身份.
        // Device 的 framebuffer 重载仍是保留的兼容协议, 这里只抑制适配该已弃用声明的单次 MSVC 警告.
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4996)
#endif
        return m_Device->CreateGraphicsPipeline(pipelineDesc, fb);
#if defined(_MSC_VER)
#pragma warning(pop)
#endif
    }

    // 阶段与布局均通过才能委托计算管线. 间接参数和活动集合留待命令录制时检查.
    ComputePipelineHandle DeviceWrapper::CreateComputePipeline(const ComputePipelineDesc &pipelineDesc)
    {
        if (Profile::RejectComputePipeline(m_Device, pipelineDesc))
        {
            return nullptr;
        }
        if (!pipelineDesc.CS)
        {
            Error("createComputePipeline: CS = NULL");
            return nullptr;
        }

        std::vector<Shader *> shaders = {pipelineDesc.CS};

        if (!ValidatePipelineBindingLayouts(pipelineDesc.bindingLayouts, shaders))
        {
            return nullptr;
        }

        if (!ValidateShaderType(ShaderType::Compute, pipelineDesc.CS->GetDesc(), "createComputePipeline"))
        {
            return nullptr;
        }

        return m_Device->CreateComputePipeline(pipelineDesc);
    }

    MeshletPipelineHandle DeviceWrapper::CreateMeshletPipeline(const MeshletPipelineDesc &pipelineDesc,
                                                               FramebufferInfo const &fbinfo)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return nullptr;
        }

        // 与 Graphics 路径一致, 不在 noexcept 默认构造内分配 Debug proxy.
        std::vector<Shader *> shaders(0);

        for (ShaderType stage : MeshletShaderStages)
        {
            Shader *shader = *SelectMeshletShaderStage<ShaderHandle, MeshletPipelineDesc>(pipelineDesc, stage);
            if (shader)
            {
                shaders.push_back(shader);

                if (!ValidateShaderType(stage, shader->GetDesc(), "createMeshletPipeline"))
                {
                    return nullptr;
                }
            }
        }

        if (!ValidatePipelineBindingLayouts(pipelineDesc.bindingLayouts, shaders))
        {
            return nullptr;
        }

        if (!ValidateRenderState(pipelineDesc.renderState, fbinfo))
        {
            return nullptr;
        }

        return m_Device->CreateMeshletPipeline(pipelineDesc, fbinfo);
    }

    MeshletPipelineHandle DeviceWrapper::CreateMeshletPipeline(const MeshletPipelineDesc &pipelineDesc, Framebuffer *fb)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return nullptr;
        }

        if (!fb)
        {
            Error("framebuffer is NULL");
            return nullptr;
        }

        return CreateMeshletPipeline(pipelineDesc, fb->GetFramebufferInfo());
    }

    Physara::RHI::RT::PipelineHandle DeviceWrapper::CreateRayTracingPipeline(const RT::PipelineDesc &desc)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return nullptr;
        }

        return m_Device->CreateRayTracingPipeline(desc);
    }

    BindingLayoutHandle DeviceWrapper::CreateBindingLayout(const BindingLayoutDesc &desc)
    {

        if (!Input::CheckBindingLayoutDesc(m_Device, desc))
        {
            return nullptr;
        }
        return m_Device->CreateBindingLayout(desc);
    }

    BindingLayoutHandle DeviceWrapper::CreateBindlessLayout(const BindlessLayoutDesc &desc)
    {
        // 固定布局逐项声明寄存器空间, 可变布局由其类别限定写入对象. 两类都须给出容量.
        if (Profile::RejectOpenGL(m_Device))
        {
            return nullptr;
        }

        std::stringstream errorStream;
        bool anyErrors = false;

        if (desc.visibility == ShaderType::None)
        {
            errorStream << "Cannot create a bindless layout with visibility = None" << std::endl;
            anyErrors = true;
        }

        if (desc.registerSpaces.empty() && desc.layoutType == BindlessLayoutDesc::LayoutType::Immutable)
        {
            errorStream << "Bindless layout has no register spaces assigned" << std::endl;
            anyErrors = true;
        }

        if (!desc.registerSpaces.empty() && desc.layoutType != BindlessLayoutDesc::LayoutType::Immutable)
        {
            errorStream << "Bindless mutable layout has register spaces assigned" << std::endl;
            anyErrors = true;
        }

        if (desc.maxCapacity == 0)
        {
            errorStream << "Bindless layout has maxCapacity = 0" << std::endl;
            anyErrors = true;
        }

        for (const BindingLayoutItem &item : desc.registerSpaces)
        {
            switch (item.type)
            {
            case ResourceType::Texture_SRV:
            case ResourceType::TypedBuffer_SRV:
            case ResourceType::StructuredBuffer_SRV:
            case ResourceType::RawBuffer_SRV:
            case ResourceType::RayTracingAccelStruct:
            case ResourceType::ConstantBuffer:
            case ResourceType::Texture_UAV:
            case ResourceType::TypedBuffer_UAV:
            case ResourceType::StructuredBuffer_UAV:
            case ResourceType::RawBuffer_UAV:
                continue;
            case ResourceType::VolatileConstantBuffer:
                errorStream << "Volatile CBs cannot be placed into a bindless layout (slot " << item.slot << ")"
                            << std::endl;
                anyErrors = true;
                break;
            case ResourceType::Sampler:
                errorStream << "Bindless samplers are not implemented (slot " << item.slot << ")" << std::endl;
                anyErrors = true;
                break;
            case ResourceType::PushConstants:
                errorStream << "Push constants cannot be placed into a bindless layout (slot " << item.slot << ")"
                            << std::endl;
                anyErrors = true;
                break;

            case ResourceType::None:
            case ResourceType::Count:
            default:
                errorStream << "Invalid resource type " << int(item.type) << " in slot " << item.slot << std::endl;
                anyErrors = true;
                break;
            }
        }

        if (anyErrors)
        {
            Error(errorStream.str());
            return nullptr;
        }

        return m_Device->CreateBindlessLayout(desc);
    }

    // 检查纹理资源维度与 view 维度的来源兼容关系, 不证明原生格式 view class 兼容.
    static bool TextureDimensionsCompatible(TextureDimension resourceDimension, TextureDimension viewDimension)
    {
        if (resourceDimension == viewDimension)
        {
            return true;
        }

        if (resourceDimension == TextureDimension::Texture3D)
        {
            return viewDimension == TextureDimension::Texture2DArray;
        }

        if (resourceDimension == TextureDimension::TextureCube ||
            resourceDimension == TextureDimension::TextureCubeArray)
        {
            return viewDimension == TextureDimension::Texture2DArray;
        }

        return false;
    }

    bool DeviceWrapper::ValidateBindingSetItem(const BindingSetItem &binding, DescriptorTable *pOptDescriptorTable,
                                               std::stringstream &errorStream, std::source_location location)
    {
        // 先校验公共标签, 再按 type 读取 union 和检查活对象类型/用途/范围; 不用未激活载荷或对象 padding.
        // Input 规则已直接报告的错误保留空 errorStream, 调用者据此避免为同一次拒绝重复记录日志.
        if (binding.type >= ResourceType::Count || binding.format >= Format::COUNT ||
            binding.dimension > TextureDimension::Texture3D)
        {
            errorStream << "Invalid binding enum";
            return false;
        }
        if ((binding.overrideComponentMapping & ~uint16_t(ComponentMappingExplicit | 0x0fffu)) != 0)
        {
            errorStream << "Invalid component mapping bits";
            return false;
        }
        if (binding.overrideComponentMapping & ComponentMappingExplicit)
        {
            const auto mapping = ComponentMapping::Unpack(binding.overrideComponentMapping);
            if (mapping.r > ComponentSwizzle::One || mapping.g > ComponentSwizzle::One ||
                mapping.b > ComponentSwizzle::One || mapping.a > ComponentSwizzle::One)
            {
                errorStream << "Invalid component swizzle";
                return false;
            }
        }
        // 标签与分量映射先通过基础校验, 再由普通 set 或可变 descriptor table 的合同决定允许载荷.
        bool isDescriptorTable = pOptDescriptorTable != nullptr;
        BindingLayout *pBindingLayout = pOptDescriptorTable ? pOptDescriptorTable->GetLayout() : nullptr;
        const BindlessLayoutDesc *pBindlessLayoutDesc = pBindingLayout ? pBindingLayout->GetBindlessDesc() : nullptr;

        if (pBindlessLayoutDesc)
        {
            if (pBindlessLayoutDesc->layoutType == BindlessLayoutDesc::LayoutType::MutableSrvUavCbv)
            {
                switch (binding.type)
                {
                case ResourceType::None:
                case ResourceType::Texture_SRV:
                case ResourceType::Texture_UAV:
                case ResourceType::TypedBuffer_SRV:
                case ResourceType::TypedBuffer_UAV:
                case ResourceType::StructuredBuffer_SRV:
                case ResourceType::StructuredBuffer_UAV:
                case ResourceType::RawBuffer_SRV:
                case ResourceType::RawBuffer_UAV:
                case ResourceType::ConstantBuffer:
                    // Valid descriptors
                    break;
                case ResourceType::Sampler:
                    errorStream
                        << "ResourceType::Sampler is not allowed for BindlessLayoutDesc::LayoutType::MutableSrvUavCbv."
                        << std::endl;
                    return false;
                case ResourceType::SamplerFeedbackTexture_UAV:
                    errorStream << "ResourceType::SamplerFeedbackTexture_UAV is not allowed for bindless layouts with "
                                   "LayoutType::MutableSrvUavCbv."
                                << std::endl;
                    return false;
                case ResourceType::VolatileConstantBuffer:
                    errorStream << "ResourceType::VolatileConstantBuffer is not allowed for bindless layouts with "
                                   "LayoutType::MutableSrvUavCbv."
                                << std::endl;
                    return false;
                case ResourceType::PushConstants:
                    errorStream << "ResourceType::PushConstants is not allowed for bindless layouts with "
                                   "LayoutType::MutableSrvUavCbv."
                                << std::endl;
                    return false;
                case ResourceType::RayTracingAccelStruct:
                    errorStream << "ResourceType::RayTracingAccelStruct is not allowed for bindless layouts with "
                                   "LayoutType::MutableSrvUavCbv."
                                << std::endl;
                    return false;
                default:
                    // Invalid resource types will be dealt with later in this function.
                    break;
                }
            }
            else if (pBindlessLayoutDesc->layoutType == BindlessLayoutDesc::LayoutType::MutableCounters)
            {
                if (binding.type != ResourceType::StructuredBuffer_UAV)
                {
                    errorStream << "Only ResourceType::StructuredBuffer_UAV can be used for bindless layouts with "
                                   "LayoutType::MutableCounters."
                                << std::endl;
                    return false;
                }
            }
            else if (pBindlessLayoutDesc->layoutType == BindlessLayoutDesc::LayoutType::MutableSampler)
            {
                if (binding.type != ResourceType::Sampler)
                {
                    errorStream << "Only ResourceType::Sampler can be used for bindless layouts with "
                                   "LayoutType::MutableSampler."
                                << std::endl;
                    return false;
                }
            }
        }

        if ((binding.overrideComponentMapping & ComponentMappingExplicit) && binding.type != ResourceType::Texture_SRV)
        {
            errorStream << "Component mappings are only supported on ResourceType::Texture_SRV bindings." << std::endl;
            return false;
        }

        switch (binding.type)
        {
        case ResourceType::None:
            if (!isDescriptorTable)
            {
                errorStream << "ResourceType::None bindings are not allowed in binding sets." << std::endl;
                return false;
            }
            break;

        case ResourceType::Texture_SRV:
        case ResourceType::Texture_UAV:
        {
            Texture *texture = dynamic_cast<Texture *>(binding.resourceHandle);

            if (texture == nullptr)
            {
                errorStream << "Null resource bindings are not allowed for textures." << std::endl;
                return false;
            }

            if (!Input::CheckTextureRange(m_Device, texture, binding.subresources, false, location))
            {
                return false;
            }
            const auto &textureDesc = texture->GetDesc();
            const bool vulkan = m_Device->GetGraphicsAPI() == GraphicsAPI::VULKAN;
            const bool openGLImage = Profile::IsOpenGL(m_Device) && binding.type == ResourceType::Texture_UAV;
            if (openGLImage || vulkan)
            {
                // 公共范围检查接受与纹理相交的集合. 这里用原始计数区分剩余范围哨兵和显式越界.
                const auto &range = binding.subresources;
                if (range.baseMipLevel >= textureDesc.mipLevels || range.baseArraySlice >= textureDesc.arraySize ||
                    range.numMipLevels == 0 || range.numArraySlices == 0 ||
                    (range.numMipLevels != TextureSubresourceSet::AllMipLevels &&
                     range.numMipLevels > textureDesc.mipLevels - range.baseMipLevel) ||
                    (range.numArraySlices != TextureSubresourceSet::AllArraySlices &&
                     range.numArraySlices > textureDesc.arraySize - range.baseArraySlice))
                {
                    errorStream << "Image binding range exceeds texture subresources";
                    return false;
                }
                // 两种后端的存储图像均保留原格式. 设备按实际维度检查对应的读写能力.
                if (binding.type == ResourceType::Texture_UAV && binding.format != Format::UNKNOWN &&
                    binding.format != textureDesc.format)
                {
                    errorStream << "Storage image requires the original format";
                    return false;
                }
            }
            const auto use = binding.type == ResourceType::Texture_UAV ? FormatSupport::ShaderUavStore
                                                                       : FormatSupport::Texture;
            if (!openGLImage && !Input::CheckViewFormat(m_Device, textureDesc, binding.format, use, location))
            {
                return false;
            }
            if (binding.type == ResourceType::Texture_SRV)
            {
                const Format view = binding.format == Format::UNKNOWN ? textureDesc.format : binding.format;
                if (!textureDesc.isShaderResource ||
                    (!vulkan && !(QueryFormatSupport(view) & (FormatSupport::ShaderLoad | FormatSupport::ShaderSample))))
                {
                    errorStream << "Texture lacks SRV usage/format support";
                    return false;
                }
            }
            if (binding.type == ResourceType::Texture_UAV &&
                binding.subresources.Resolve(textureDesc, false).numMipLevels != 1)
            {
                errorStream << "Texture UAV must select exactly one mip";
                return false;
            }
            const TextureDesc &desc = texture->GetDesc();

            TextureSubresourceSet subresources = binding.subresources.Resolve(desc, false);
            if (subresources.numArraySlices == 0 || subresources.numMipLevels == 0)
            {
                errorStream << "The specified subresource set (BaseMipLevel = " << binding.subresources.baseMipLevel
                            << ", NumMipLevels = " << binding.subresources.numMipLevels
                            << ", BaseArraySlice = " << binding.subresources.baseArraySlice
                            << ", NumArraySlices = " << binding.subresources.numArraySlices
                            << ") does not intersect with the texture being bound ("
                            << Utils::DebugNameToString(desc.debugName) << ", MipLevels = " << desc.mipLevels
                            << ", ArraySize = " << desc.arraySize << ")" << std::endl;

                return false;
            }

            if ((binding.type == ResourceType::Texture_UAV) && !desc.isUAV)
            {
                errorStream << "Texture " << Utils::DebugNameToString(desc.debugName)
                            << " cannot be used as a UAV because it does not have the isUAV flag set." << std::endl;
                return false;
            }

            if (binding.dimension != TextureDimension::Unknown)
            {
                // GL 和 Vulkan 的采样与 storage view 均可选择 2DArray 的单层. cube 单面仅属于采样 profile.
                const bool singleLayerView = (Profile::IsOpenGL(m_Device) || vulkan) &&
                    binding.dimension == TextureDimension::Texture2D && desc.sampleCount == 1 &&
                    subresources.numArraySlices == 1 &&
                    (desc.dimension == TextureDimension::Texture2DArray ||
                     (binding.type == ResourceType::Texture_SRV &&
                      (desc.dimension == TextureDimension::TextureCube ||
                       desc.dimension == TextureDimension::TextureCubeArray)));
                // Vulkan 单层二维图像也能显式给出单层数组视图, 其接口仍按数组解释.
                const bool arrayView = vulkan && desc.dimension == TextureDimension::Texture2D &&
                    binding.dimension == TextureDimension::Texture2DArray;
                if (!singleLayerView && !arrayView && !TextureDimensionsCompatible(desc.dimension, binding.dimension))
                {
                    errorStream << "Requested binding dimension (" << Utils::TextureDimensionToString(binding.dimension)
                                << ") "
                                   "is incompatible with the dimension ("
                                << Utils::TextureDimensionToString(desc.dimension)
                                << ") "
                                   "of texture "
                                << Utils::DebugNameToString(desc.debugName) << std::endl;
                    return false;
                }
            }

            break;
        }

        case ResourceType::SamplerFeedbackTexture_UAV:
            // 来源允许 NULL; 非空对象仍须具有匹配的活对象类型.
            if (binding.resourceHandle && !dynamic_cast<SamplerFeedbackTexture *>(binding.resourceHandle))
            {
                errorStream << "Incompatible sampler feedback resource type";
                return false;
            }
            break;

        case ResourceType::TypedBuffer_SRV:
        case ResourceType::TypedBuffer_UAV:
        case ResourceType::StructuredBuffer_SRV:
        case ResourceType::StructuredBuffer_UAV:
        case ResourceType::RawBuffer_SRV:
        case ResourceType::RawBuffer_UAV:
        case ResourceType::ConstantBuffer:
        case ResourceType::VolatileConstantBuffer:
        {
            Buffer *buffer = dynamic_cast<Buffer *>(binding.resourceHandle);
            if (binding.resourceHandle && !buffer)
            {
                errorStream << "Buffer binding carries an incompatible live resource type";
                return false;
            }
            if (!buffer && (Profile::IsOpenGL(m_Device) || m_Device->GetGraphicsAPI() == GraphicsAPI::VULKAN))
            {
                errorStream << "Buffer binding requires a resource";
                return false;
            }

            if (buffer == nullptr && binding.type != ResourceType::TypedBuffer_SRV &&
                binding.type != ResourceType::TypedBuffer_UAV && m_Device->GetGraphicsAPI() != GraphicsAPI::VULKAN)
            {
                errorStream << "Null resource bindings are not allowed for buffers, unless it's a "
                               "TypedBuffer_SRV or TypedBuffer_UAV type binding on DX11 or DX12."
                            << std::endl;
                return false;
            }

            if (buffer == nullptr)
            {
                return true;
            }

            if (!Input::CheckBufferDesc(m_Device, buffer->GetDesc(), false, location))
            {
                return false;
            }
            const BufferDesc &desc = buffer->GetDesc();

            bool isTypedView =
                (binding.type == ResourceType::TypedBuffer_SRV) || (binding.type == ResourceType::TypedBuffer_UAV);
            bool isStructuredView = (binding.type == ResourceType::StructuredBuffer_SRV) ||
                                    (binding.type == ResourceType::StructuredBuffer_UAV);
            bool isRawView =
                (binding.type == ResourceType::RawBuffer_SRV) || (binding.type == ResourceType::RawBuffer_UAV);
            bool isUAV = (binding.type == ResourceType::TypedBuffer_UAV) ||
                         (binding.type == ResourceType::StructuredBuffer_UAV) ||
                         (binding.type == ResourceType::RawBuffer_UAV);
            bool isConstantView = (binding.type == ResourceType::ConstantBuffer) ||
                                  (binding.type == ResourceType::VolatileConstantBuffer);

            // 常量视图及 GL, Vulkan 的结构化视图都要求精确范围. Resolve 会裁短显式长度,
            // 因而先验证起点和原始长度. 零和全一仅表示从合法起点到逻辑末尾的剩余字节.
            const auto &range = binding.range;
            const bool remaining = range.byteSize == 0 || range.byteSize == ~0ull;
            const bool exactRange = isConstantView || (isStructuredView &&
                (Profile::IsOpenGL(m_Device) || m_Device->GetGraphicsAPI() == GraphicsAPI::VULKAN));
            if (exactRange && (range.byteOffset >= desc.byteSize ||
                (!remaining && range.byteSize > desc.byteSize - range.byteOffset)))
            {
                errorStream << (isConstantView ? "Constant" : "Structured")
                            << " buffer binding range exceeds buffer capacity";
                return false;
            }
            const auto resolvedRange = binding.range.Resolve(desc);
            if (resolvedRange.byteSize == 0)
            {
                errorStream << "Empty buffer view range";
                return false;
            }
            uint64_t alignment = isRawView ? 4u : (isStructuredView ? desc.structStride : 1u);
            if (isTypedView)
            {
                const Format view = binding.format == Format::UNKNOWN ? desc.format : binding.format;
                if (view == Format::UNKNOWN || view >= Format::COUNT)
                {
                    errorStream << "Invalid typed buffer view format";
                    return false;
                }
                const auto &format = GetFormatInfo(view);
                if (format.blockSize != 1 || format.bytesPerBlock == 0 || format.kind == FormatKind::DepthStencil)
                {
                    errorStream << "Incompatible typed buffer view format";
                    return false;
                }
                const auto required =
                    FormatSupport::Buffer | (isUAV ? FormatSupport::ShaderUavStore : FormatSupport::ShaderLoad);
                if ((QueryFormatSupport(view) & required) != required)
                {
                    errorStream << "Typed buffer format lacks required device support";
                    return false;
                }
                alignment = format.bytesPerBlock;
            }
            if (alignment == 0 || resolvedRange.byteOffset % alignment != 0 || resolvedRange.byteSize % alignment != 0)
            {
                errorStream << "Buffer view range is not aligned to its element layout";
                return false;
            }
            if (isTypedView && !desc.canHaveTypedViews)
            {
                errorStream << "Cannot bind buffer " << Utils::DebugNameToString(desc.debugName) << " as "
                            << Utils::ResourceTypeToString(binding.type)
                            << " because it doesn't support typed views (BufferDesc::canHaveTypedViews)." << std::endl;
                return false;
            }

            if (isStructuredView && desc.structStride == 0)
            {
                errorStream << "Cannot bind buffer " << Utils::DebugNameToString(desc.debugName) << " as "
                            << Utils::ResourceTypeToString(binding.type)
                            << " because it doesn't have structStride specified at creation." << std::endl;
                return false;
            }

            if (isRawView && !desc.canHaveRawViews)
            {
                errorStream << "Cannot bind buffer " << Utils::DebugNameToString(desc.debugName) << " as "
                            << Utils::ResourceTypeToString(binding.type)
                            << " because it doesn't support raw views (BufferDesc::canHaveRawViews)." << std::endl;
                return false;
            }

            if (isUAV && !desc.canHaveUAVs)
            {
                errorStream << "Cannot bind buffer " << Utils::DebugNameToString(desc.debugName) << " as "
                            << Utils::ResourceTypeToString(binding.type)
                            << " because it doesn't support unordeded access views (BufferDesc::canHaveUAVs)."
                            << std::endl;
                return false;
            }

            if (isConstantView && !desc.isConstantBuffer)
            {
                errorStream << "Cannot bind buffer " << Utils::DebugNameToString(desc.debugName) << " as "
                            << Utils::ResourceTypeToString(binding.type)
                            << " because it doesn't support constant buffer views (BufferDesc::isConstantBuffer)."
                            << std::endl;
                return false;
            }

            if (binding.type == ResourceType::ConstantBuffer && desc.isVolatile)
            {
                errorStream << "Cannot bind buffer " << Utils::DebugNameToString(desc.debugName)
                            << " as a regular ConstantBuffer because it's a VolatileConstantBuffer." << std::endl;
                return false;
            }

            if (binding.type == ResourceType::VolatileConstantBuffer && !desc.isVolatile)
            {
                errorStream << "Cannot bind buffer " << Utils::DebugNameToString(desc.debugName)
                            << " as a VolatileConstantBuffer because it's a regular ConstantBuffer." << std::endl;
                return false;
            }

            if (isTypedView && (binding.format == Format::UNKNOWN && desc.format == Format::UNKNOWN))
            {
                errorStream << "Both binding for typed buffer " << Utils::DebugNameToString(desc.debugName)
                            << " and its BufferDesc have format == UNKNOWN." << std::endl;
                return false;
            }

            if (binding.type == ResourceType::ConstantBuffer && !resolvedRange.IsEntireBuffer(desc))
            {
                if (!QueryFeatureSupport(Feature::ConstantBufferRanges))
                {
                    errorStream << "Partial binding of constant buffers is not supported by the device (used for "
                                << Utils::DebugNameToString(desc.debugName) << ")";
                    return false;
                }

                if ((resolvedRange.byteOffset % ConstantBufferOffsetSizeAlignment) != 0)
                {
                    errorStream << "Constant buffer offsets must be a multiple of " << ConstantBufferOffsetSizeAlignment
                                << " bytes. Buffer " << Utils::DebugNameToString(desc.debugName)
                                << " is bound with effective byteOffset = " << resolvedRange.byteOffset << ".";
                    return false;
                }

                if ((resolvedRange.byteSize % ConstantBufferOffsetSizeAlignment) != 0)
                {
                    errorStream << "Constant buffer bindings must have nonzero byteSize that is a multiple of "
                                << ConstantBufferOffsetSizeAlignment << " bytes. Buffer "
                                << Utils::DebugNameToString(desc.debugName)
                                << " is bound with effective byteSize = " << resolvedRange.byteSize << ".";
                    return false;
                }
            }

            if (binding.type == ResourceType::VolatileConstantBuffer && !resolvedRange.IsEntireBuffer(desc))
            {
                errorStream << "Volatile constant buffers cannot be partially bound. Buffer "
                            << Utils::DebugNameToString(desc.debugName)
                            << " is bound with effective byteOffset = " << resolvedRange.byteOffset
                            << ", byteSize = " << resolvedRange.byteSize << ".";
                return false;
            }

            break;
        }

        case ResourceType::Sampler:
            if (binding.resourceHandle && !dynamic_cast<Sampler *>(binding.resourceHandle))
            {
                errorStream << "Sampler binding carries an incompatible live resource type";
                return false;
            }
            if (binding.resourceHandle == nullptr)
            {
                errorStream << "Null resource bindings are not allowed for samplers." << std::endl;
                return false;
            }
            break;

        case ResourceType::RayTracingAccelStruct:
            if (binding.resourceHandle && !dynamic_cast<RT::AccelStruct *>(binding.resourceHandle))
            {
                errorStream << "AccelStruct binding carries an incompatible live resource type";
                return false;
            }
            if (binding.resourceHandle == nullptr)
            {
                errorStream << "Null resource bindings are not allowed for ray tracing acceleration structures."
                            << std::endl;
                return false;
            }
            break;

        case ResourceType::PushConstants:
            if (isDescriptorTable)
            {
                errorStream << "Push constants cannot be used in a descriptor table." << std::endl;
                return false;
            }
            if (binding.resourceHandle != nullptr)
            {
                errorStream << "Push constants cannot have a resource specified." << std::endl;
                return false;
            }
            if (binding.range.byteOffset != 0 || binding.range.byteSize == 0 ||
                binding.range.byteSize > MaxPushConstantSize || binding.range.byteSize % 4 != 0)
            {
                errorStream << "Push constants must have nonzero size specified." << std::endl;
                return false;
            }
            break;

        case ResourceType::Count:
        default:
            errorStream << "Unrecognized resourceType = " << uint32_t(binding.type) << std::endl;
            return false;
        }

        return true;
    }

    bool DeviceWrapper::ValidateBindingSetDesc(const BindingSetDesc &desc, BindingLayout *layout,
                                               std::source_location location)
    {
        // 顺序是 profile -> layout -> 单项有效性 -> 完整位置集合. 各 arrayElement 独立, 缺项/重复/多余项均拒绝.
        if (Profile::IsOpenGL(m_Device))
        {
            for (const auto &item : desc.bindings)
            {
                if (item.type == ResourceType::RayTracingAccelStruct ||
                    item.type == ResourceType::SamplerFeedbackTexture_UAV)
                {
                    Profile::RejectOpenGL(m_Device, location);
                    return false;
                }
            }
        }

        if (layout == nullptr)
        {
            Error("Cannot create a binding set without a valid layout", location);
            return false;
        }

        const BindingLayoutDesc *layoutDesc = layout->GetDesc();
        if (!layoutDesc)
        {
            Error("Cannot create a binding set from a bindless layout", location);
            return false;
        }

        std::stringstream errorStream;
        bool anyErrors = false;
        bool const ignoreRegisterSpaces = (m_Device->GetGraphicsAPI() == GraphicsAPI::D3D11);

        if (!Input::CheckBindingLayoutDesc(m_Device, *layoutDesc, location))
        {
            return false;
        }
        for (const auto &binding : desc.bindings)
        {
            if (!ValidateBindingSetItem(binding, nullptr, errorStream, location))
            {
                if (!errorStream.str().empty())
                {
                    Error(errorStream.str(), location);
                }
                return false;
            }
            bool matches = false;
            for (const auto &item : layoutDesc->bindings)
            {
                if (binding.slot == item.slot && binding.type == item.type &&
                    binding.arrayElement < item.GetArraySize())
                {
                    matches = item.type != ResourceType::PushConstants || binding.range.byteSize == item.size;
                    break;
                }
            }
            if (!matches)
            {
                Error("InvalidArgument: binding type/slot/arrayElement/size does not match layout", location);
                return false;
            }
        }
        // 每项有效后再比较完整位置集合; slot、资源类别和 arrayElement 共同标识绑定, 顺序不代替身份检查.
        BindingSummary layoutBindings;
        BindingLocationSet layoutDuplicates;

        FillBindingLayoutSummary(m_MessageCallback, *layoutDesc,
                                 ignoreRegisterSpaces ? 0u : layoutDesc->registerSpace, layoutBindings,
                                 layoutDuplicates);

        BindingSummary setBindings;
        BindingLocationSet setDuplicates;

        FillBindingSetSummary(m_MessageCallback, desc, ignoreRegisterSpaces, layoutDesc->registerSpace, setBindings,
                              setDuplicates);

        BindingLocationSet declaredNotBound;
        BindingLocationSet boundNotDeclared;

        // 双向差集分别指出缺项与额外项, 不能用数量相等或粗粒度槽范围代替完整位置匹配.
        declaredNotBound = SetDifference(layoutBindings.locations, setBindings.locations);
        boundNotDeclared = SetDifference(setBindings.locations, layoutBindings.locations);

        if (!declaredNotBound.empty())
        {
            errorStream << "Bindings declared in the layout are not present in the binding set: " << declaredNotBound
                        << std::endl;
            anyErrors = true;
        }

        if (!boundNotDeclared.empty())
        {
            errorStream << "Bindings in the binding set are not declared in the layout: " << boundNotDeclared
                        << std::endl;
            anyErrors = true;
        }

        if (!setDuplicates.empty())
        {
            errorStream << "Binding set contains duplicate bindings: " << setDuplicates << std::endl;
            anyErrors = true;
        }

        if (anyErrors)
        {
            Error(errorStream.str(), location);
            return false;
        }

        return true;
    }

    BindingSetHandle DeviceWrapper::CreateBindingSet(const BindingSetDesc &desc, BindingLayout *layout)
    {
        if (!ValidateBindingSetDesc(desc, layout))
        {
            return nullptr;
        }
        // Unwrap the resources
        // 只修改本次描述副本, 布局与资源身份继续传到底层, 不把解包视为归属或原生准备成功.
        BindingSetDesc patchedDesc = desc;
        for (auto &binding : patchedDesc.bindings)
        {
            binding.resourceHandle = UnwrapResource(binding.resourceHandle);
        }

        return m_Device->CreateBindingSet(patchedDesc, layout);
    }

    // 可变表要求 bindless 布局, 不能把普通集合当作可更新的描述符存储.
    DescriptorTableHandle DeviceWrapper::CreateDescriptorTable(BindingLayout *layout)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return nullptr;
        }
        if (!layout)
        {
            Error("InvalidArgument: descriptor table layout is null");
            return nullptr;
        }

        if (!layout->GetBindlessDesc())
        {
            Error("Descriptor tables can only be created with bindless layouts");
            return nullptr;
        }

        return m_Device->CreateDescriptorTable(layout);
    }

    void DeviceWrapper::ResizeDescriptorTable(DescriptorTable *descriptorTable, uint32_t newSize, bool keepContents)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return;
        }
        if (!descriptorTable)
        {
            Error("InvalidArgument: descriptor table is null");
            return;
        }

        m_Device->ResizeDescriptorTable(descriptorTable, newSize, keepContents);
    }

    bool DeviceWrapper::WriteDescriptorTable(DescriptorTable *descriptorTable, const BindingSetItem &item)
    {
        // 先按目标表的布局校验活动载荷. 与普通集合一样, 仅在校验通过后解包副本中的资源引用.
        if (Profile::RejectOpenGL(m_Device))
        {
            return false;
        }
        if (!descriptorTable)
        {
            Error("InvalidArgument: descriptor table is null");
            return false;
        }

        std::stringstream errorStream;

        if (!ValidateBindingSetItem(item, descriptorTable, errorStream))
        {
            if (!errorStream.str().empty())
            {
                Error(errorStream.str());
            }
            return false;
        }

        BindingSetItem patchedItem = item;
        patchedItem.resourceHandle = UnwrapResource(patchedItem.resourceHandle);

        return m_Device->WriteDescriptorTable(descriptorTable, patchedItem);
    }

    // 以下扩展工厂保留公共描述校验. 只有底层实际返回的对象才能建立后续构建依赖.
    RT::OpacityMicromapHandle DeviceWrapper::CreateOpacityMicromap(const RT::OpacityMicromapDesc &desc)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return nullptr;
        }

        if (desc.inputBuffer == nullptr)
        {
            Error("OpacityMicromapDesc:inputBuffer is nullptr");
            return nullptr;
        }

        if (desc.perOmmDescs == nullptr)
        {
            Error("OpacityMicromapDesc:perOmmDescs is nullptr");
            return nullptr;
        }

        RT::OpacityMicromapHandle omm = m_Device->CreateOpacityMicromap(desc);
        if (!omm)
        {
            Error("createOpacityMicromap returned nullptr");
            return nullptr;
        }
        return omm;
    }

    RT::AccelStructHandle DeviceWrapper::CreateAccelStruct(const RT::AccelStructDesc &desc)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return nullptr;
        }

        RT::AccelStructHandle as = m_Device->CreateAccelStruct(desc);

        if (!as)
        {
            return nullptr;
        }

        if ((desc.buildFlags & RT::AccelStructBuildFlags::AllowCompaction) != 0 && desc.isTopLevel)
        {
            std::stringstream ss;
            ss << "Cannot create TLAS " << Utils::DebugNameToString(desc.debugName)
               << " with the AllowCompaction flag set: compaction is not supported for TLAS'es";
            Error(ss.str());
            return nullptr;
        }

        if ((desc.buildFlags & RT::AccelStructBuildFlags::AllowUpdate) != 0 &&
            (desc.buildFlags & RT::AccelStructBuildFlags::AllowCompaction) != 0)
        {
            std::stringstream ss;
            ss << "Cannot create AccelStruct " << Utils::DebugNameToString(desc.debugName)
               << " with incompatible flags: AllowUpdate and AllowCompaction";
            Error(ss.str());
            return nullptr;
        }

        // 仅在底层已创建且标志组合合法后发布包装. 后续构建检查需要保留层级, 更新权限及容量.
        AccelStructWrapper *wrapper = new AccelStructWrapper(as);
        wrapper->isTopLevel = desc.isTopLevel;
        wrapper->allowUpdate = !!(desc.buildFlags & RT::AccelStructBuildFlags::AllowUpdate);
        wrapper->allowCompaction = !!(desc.buildFlags & RT::AccelStructBuildFlags::AllowCompaction);
        wrapper->maxInstances = desc.topLevelMaxInstances;

        return RT::AccelStructHandle::Create(wrapper);
    }

    bool DeviceWrapper::QueryTopLevelAccelStructPrebuildInfo(const RT::AccelStructDesc &desc, uint32_t instanceCount,
                                                             RT::AccelStructPrebuildInfo &outInfo)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return false;
        }

        return m_Device->QueryTopLevelAccelStructPrebuildInfo(desc, instanceCount, outInfo);
    }

    MemoryRequirements DeviceWrapper::GetAccelStructMemoryRequirements(RT::AccelStruct *as)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return {};
        }

        if (as == nullptr)
        {
            Error("getAccelStructMemoryRequirements: as is NULL");
            return MemoryRequirements();
        }

        AccelStructWrapper *wrapper = dynamic_cast<AccelStructWrapper *>(as);
        if (wrapper)
        {
            as = wrapper->GetUnderlyingObject();
        }

        const MemoryRequirements memReq = m_Device->GetAccelStructMemoryRequirements(as);

        return memReq;
    }

    static const char *OperationTypeStrings[] = {"Move", "ClasBuild", "ClasBuildTemplates", "ClasInstantiateTemplates",
                                                 "BlasBuild"};
    static_assert(std::size(OperationTypeStrings) == uint32_t(RT::Cluster::OperationType::BlasBuild) + 1);

    bool DeviceWrapper::ValidateClusterOperationParams(const RT::Cluster::OperationParams &params) const
    {
        // 构建或实例化 CLAS 时才核对其顶点格式和容量. 移动与 BLAS 构建使用各自的参数.
        bool isValid = true;

        const char *operationType = "Unknown";
        if (uint32_t(params.type) < std::size(OperationTypeStrings))
        {
            operationType = OperationTypeStrings[uint32_t(params.type)];
        }

        switch (params.mode)
        {
        case RT::Cluster::OperationMode::ImplicitDestinations:
        case RT::Cluster::OperationMode::ExplicitDestinations:
        case RT::Cluster::OperationMode::GetSizes:
            break;
        default:
            isValid = false;
            Error("cluster::OperationParams " + std::string(operationType) + " unknown cluster::OperationMode");
            break;
        }

        bool validateClasParams = false;
        switch (params.type)
        {
        case RT::Cluster::OperationType::Move:
            break;
        case RT::Cluster::OperationType::ClasBuild:
        case RT::Cluster::OperationType::ClasBuildTemplates:
        case RT::Cluster::OperationType::ClasInstantiateTemplates:
            validateClasParams = true;
            break;
        case RT::Cluster::OperationType::BlasBuild:
            break;
        }

        if (validateClasParams)
        {
            Physara::RHI::Format vertexFormat = params.clas.vertexFormat;
            const bool validVertexFormat = (vertexFormat == Physara::RHI::Format::RGBA32_FLOAT) ||
                                           (vertexFormat == Physara::RHI::Format::RGB32_FLOAT) ||
                                           (vertexFormat == Physara::RHI::Format::RG32_FLOAT) ||
                                           (vertexFormat == Physara::RHI::Format::RGBA16_FLOAT) ||
                                           (vertexFormat == Physara::RHI::Format::RG16_FLOAT) ||
                                           (vertexFormat == Physara::RHI::Format::RGBA16_SNORM) ||
                                           (vertexFormat == Physara::RHI::Format::RG16_SNORM) ||
                                           (vertexFormat == Physara::RHI::Format::RGBA8_SNORM) ||
                                           (vertexFormat == Physara::RHI::Format::RG8_SNORM) ||
                                           (vertexFormat == Physara::RHI::Format::RGBA16_UNORM) ||
                                           (vertexFormat == Physara::RHI::Format::RG16_UNORM) ||
                                           (vertexFormat == Physara::RHI::Format::RGBA8_UNORM) ||
                                           (vertexFormat == Physara::RHI::Format::RG8_UNORM) ||
                                           (vertexFormat == Physara::RHI::Format::R10G10B10A2_UNORM);
            if (!validVertexFormat)
            {
                Error("cluster::OperationParams " + std::string(operationType) +
                      " does not have a valid vertex format");
                isValid = false;
            }

            if (params.clas.maxGeometryIndex > Physara::RHI::RT::Cluster::MaxGeometryIndex)
            {
                Error("cluster::OperationParams " + std::string(operationType) + " has a maxGeometryIndex over " +
                      std::to_string(Physara::RHI::RT::Cluster::MaxGeometryIndex));
                isValid = false;
            }

            if (params.clas.minPositionTruncateBitCount > 32)
            {
                Error("cluster::OperationParams " + std::string(operationType) + " minPositionTruncateBitCount over " +
                      std::to_string(32));
                isValid = false;
            }

            if (params.clas.maxTriangleCount > Physara::RHI::RT::Cluster::ClasMaxTriangles)
            {
                Error("cluster::OperationParams " + std::string(operationType) + " maxTriangleCount over " +
                      std::to_string(Physara::RHI::RT::Cluster::ClasMaxTriangles));
                isValid = false;
            }

            if (params.clas.maxVertexCount > Physara::RHI::RT::Cluster::ClasMaxVertices)
            {
                Error("cluster::OperationParams " + std::string(operationType) + " maxVertexCount over " +
                      std::to_string(Physara::RHI::RT::Cluster::ClasMaxVertices));
                isValid = false;
            }

            if (params.clas.maxTriangleCount > params.clas.maxTotalTriangleCount)
            {
                Error("cluster::OperationParams " + std::string(operationType) +
                      " maxTriangleCount over maxTotalTriangleCount. maxTotalTriangleCount must be greater than the "
                      "sum of all triangles in the operation");
                isValid = false;
            }

            if (params.clas.maxVertexCount > params.clas.maxTotalVertexCount)
            {
                Error("cluster::OperationParams " + std::string(operationType) +
                      " maxVertexCount over maxTotalVertexCount. maxTotalVertexCount must be greater than the sum of "
                      "all vertices in the operation");
                isValid = false;
            }

            if (params.clas.maxUniqueGeometryCount > params.clas.maxTriangleCount)
            {
                Error("cluster::OperationParams " + std::string(operationType) +
                      " maxUniqueGeometryCount over maxTriangleCount. Maximum 1 geometry per triangle");
                isValid = false;
            }
        }

        return isValid;
    }

    RT::Cluster::OperationSizeInfo DeviceWrapper::GetClusterOperationSizeInfo(
        const RT::Cluster::OperationParams &params)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return {};
        }

        if (!ValidateClusterOperationParams(params))
        {
            return RT::Cluster::OperationSizeInfo{};
        }

        return m_Device->GetClusterOperationSizeInfo(params);
    }

    bool DeviceWrapper::BindAccelStructMemory(RT::AccelStruct *as, Heap *heap, uint64_t offset)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return false;
        }

        if (as == nullptr)
        {
            Error("bindAccelStructMemory: texture is NULL");
            return false;
        }

        if (heap == nullptr)
        {
            Error("bindAccelStructMemory: heap is NULL");
            return false;
        }

        AccelStructWrapper *wrapper = dynamic_cast<AccelStructWrapper *>(as);
        if (wrapper)
        {
            as = wrapper->GetUnderlyingObject();
        }

        const HeapDesc &heapDesc = heap->GetDesc();
        const RT::AccelStructDesc &asDesc = as->GetDesc();

        if (!asDesc.isVirtual)
        {
            std::stringstream ss;
            ss << "Cannot perform bindAccelStructMemory on AccelStruct " << Utils::DebugNameToString(asDesc.debugName)
               << " because it was created with isVirtual = false";

            Error(ss.str());
            return false;
        }

        MemoryRequirements memReq = m_Device->GetAccelStructMemoryRequirements(as);

        if (memReq.size == 0 || memReq.alignment == 0 || offset > heapDesc.capacity ||
            memReq.size > heapDesc.capacity - offset)
        {
            std::stringstream ss;
            ss << "AccelStruct " << Utils::DebugNameToString(asDesc.debugName) << " does not fit into heap "
               << Utils::DebugNameToString(heapDesc.debugName) << " at offset " << offset << " because it requires "
               << memReq.size << " bytes,"
               << " and the heap capacity is " << heapDesc.capacity << " bytes";

            Error(ss.str());
            return false;
        }

        if (memReq.alignment != 0 && (offset % memReq.alignment) != 0)
        {
            std::stringstream ss;
            ss << "AccelStruct " << Utils::DebugNameToString(asDesc.debugName) << " is placed in heap "
               << Utils::DebugNameToString(heapDesc.debugName) << " at invalid alignment: required alignment to "
               << memReq.alignment << " bytes,"
               << " actual offset is " << offset << " bytes";

            Error(ss.str());
            return false;
        }

        return m_Device->BindAccelStructMemory(as, heap, offset);
    }

    // 队列/profile 预检后取得底层列表, 再分配强持有父设备的包装, 包装分配失败不泄漏底层引用.
    CommandListHandle DeviceWrapper::CreateCommandList(const CommandListParameters &params)
    {
        if (!Profile::CheckQueue(m_Device, params.queueType))
        {
            return nullptr;
        }
        if (!params.enableImmediateExecution && Profile::RejectOpenGL(m_Device))
        {
            return nullptr;
        }

        switch (params.queueType)
        {
        case CommandQueue::Graphics:
            // Assume the graphics queue always exists
            break;

        case CommandQueue::Compute:
            if (!Profile::QueryFeatureSupport(m_Device, Feature::ComputeQueue))
            {
                Error("Compute queue is not supported or initialized in this device");
                return nullptr;
            }
            break;

        case CommandQueue::Copy:
            if (!Profile::QueryFeatureSupport(m_Device, Feature::CopyQueue))
            {
                Error("Copy queue is not supported or initialized in this device");
                return nullptr;
            }
            break;

        case CommandQueue::Count:
        default:
            Utils::InvalidEnum();
            return nullptr;
        }

        CommandListHandle commandList = m_Device->CreateCommandList(params);

        if (commandList == nullptr)
        {
            return nullptr;
        }

        try
        {
            return CommandListHandle::Create(
                new CommandListWrapper(this, commandList, params.enableImmediateExecution, params.queueType));
        }
        catch (const std::bad_alloc &)
        {
            Report(m_MessageCallback, MessageSeverity::Error, "CreateCommandList: CPU wrapper allocation failed");
            return nullptr;
        }
    }

    // 三阶段: 无副作用的整批校验和解包, 消费包装 Closed 状态, 一次委托底层.
    // 已发即时工作不重放. Vulkan 的零返回还须逐项查询关闭包是否仍由原列表持有.
    uint64_t DeviceWrapper::ExecuteCommandLists(CommandList *const *pCommandLists, size_t numCommandLists,
                                                CommandQueue executionQueue)
    {

        if (numCommandLists == 0)
        {
            return 0;
        }
        if (numCommandLists > std::numeric_limits<uint32_t>::max())
        {
            Error("InvalidArgument: command list count exceeds uint32_t");
            return 0;
        }
        if (!Profile::CheckQueue(m_Device, executionQueue))
        {
            return 0;
        }
        if (!pCommandLists)
        {
            Error("InvalidArgument: command list array is null");
            return 0;
        }
        std::optional<std::vector<CommandList *>> unwrappedCommandLists;
        try
        {
            // MSVC Debug 的容器构造也可能分配; 连同构造一起纳入预检失败边界.
            unwrappedCommandLists.emplace(numCommandLists);
            // 与布局去重一致, 预检的工作集合分配失败须进入下方 catch, 不在 STL 内意外终止.
            std::set<CommandList *> unique;
            // 全批只读预检. 输出暂存与去重分配也在任何状态消耗之前完成.
            for (size_t index = 0; index < numCommandLists; ++index)
            {
                auto *wrapper = dynamic_cast<CommandListWrapper *>(pCommandLists[index]);
                if (!wrapper || wrapper->m_Device.Get() != this)
                {
                    Error("InvalidArgument: null, foreign or unwrapped command list");
                    return 0;
                }
                if (wrapper->m_QueueType != executionQueue)
                {
                    Error("InvalidArgument: command list queue does not match execution queue");
                    return 0;
                }
                if (!unique.insert(wrapper).second)
                {
                    Error("InvalidArgument: duplicate command list identity in batch");
                    return 0;
                }
                if (!wrapper->RequireExecuteState())
                {
                    return 0;
                }
                (*unwrappedCommandLists)[index] = wrapper->GetUnderlyingCommandList();
            }
        }
        catch (const std::bad_alloc &)
        {
            Report(m_MessageCallback, MessageSeverity::Error, "ExecuteCommandLists: CPU preflight allocation failed");
            return 0;
        }
        // 到此只完成公开预检. 提前撤销包装的可提交状态, 以免重复消费同一物理工作.
        for (size_t index = 0; index < numCommandLists; ++index)
        {
            static_cast<CommandListWrapper *>(pCommandLists[index])->m_State = CommandListState::Initial;
        }
        // 只有底层确认预检未消费物理批次时才保留重试资格. 不能仅凭返回零重放可能已发的工作.
        const auto result = m_Device->ExecuteCommandLists(unwrappedCommandLists->data(), unwrappedCommandLists->size(),
                                                         executionQueue);
        if (!result && m_Device->GetGraphicsAPI() == GraphicsAPI::VULKAN)
        {
            for (size_t index = 0; index < numCommandLists; ++index)
            {
                auto *recording = dynamic_cast<ImmediateGraphicsRecording *>((*unwrappedCommandLists)[index]);
                if (recording && recording->HasUnsubmittedRecording())
                {
                    static_cast<CommandListWrapper *>(pCommandLists[index])->m_State = CommandListState::Closed;
                }
            }
        }
        return result;
    }

    void DeviceWrapper::QueueWaitForCommandList(CommandQueue waitQueue, CommandQueue executionQueue, uint64_t instance)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return;
        }

        m_Device->QueueWaitForCommandList(waitQueue, executionQueue, instance);
    }

    bool DeviceWrapper::WaitForIdle()
    {
        return m_Device->WaitForIdle();
    }

    CommandListLifetimeTrackerHandle DeviceWrapper::CreateCommandListLifetimeTracker(CommandQueue executionQueue)
    {
        if (!Profile::CheckQueue(m_Device, executionQueue))
        {
            return nullptr;
        }

        return m_Device->CreateCommandListLifetimeTracker(executionQueue);
    }

    void DeviceWrapper::RunGarbageCollection()
    {
        m_Device->RunGarbageCollection();
    }

    bool DeviceWrapper::QueryFeatureSupport(Feature feature, void *pInfo, size_t infoSize)
    {
        return Profile::QueryFeatureSupport(m_Device, feature, pInfo, infoSize);
    }

    FormatSupport DeviceWrapper::QueryFormatSupport(Format format)
    {
        // UNKNOWN 是无格式哨兵, 越界枚举是输入错误. 合法格式透传设备实测位, 不从元数据补能力.
        if (format == Format::UNKNOWN)
        {
            return FormatSupport::None;
        }
        if (format >= Format::COUNT)
        {
            Error("InvalidArgument: unknown format");
            return FormatSupport::None;
        }
        return m_Device->QueryFormatSupport(format);
    }

    CoopVec::DeviceFeatures DeviceWrapper::QueryCoopVecFeatures()
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return {};
        }

        return m_Device->QueryCoopVecFeatures();
    }

    CoopVec::MatMulFormatSupport DeviceWrapper::QueryCoopVecMatMulFormatSupport(
        const CoopVec::MatMulFormatCombo &combination)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return {};
        }

        return m_Device->QueryCoopVecMatMulFormatSupport(combination);
    }

    CoopVec::TrainingFormatSupport DeviceWrapper::QueryCoopVecTrainingFormatSupport(CoopVec::DataType componentType)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return {};
        }

        return m_Device->QueryCoopVecTrainingFormatSupport(componentType);
    }

    size_t DeviceWrapper::GetCoopVecMatrixSize(CoopVec::DataType type, CoopVec::MatrixLayout layout, int rows,
                                               int columns)
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            return {};
        }

        if (!Profile::QueryFeatureSupport(m_Device, Feature::CooperativeVectorInferencing))
        {
            Error("getCoopVecMatrixSize: Cooperative Vectors are not supported by the device");
            return 0;
        }

        if (rows <= 0 || columns <= 0)
        {
            Error("getCoopVecMatrixSize: rows and columns must be positive");
            return 0;
        }

        return m_Device->GetCoopVecMatrixSize(type, layout, rows, columns);
    }

    Object DeviceWrapper::GetNativeQueue(ObjectType objectType, CommandQueue queue)
    {
        if (!Profile::CheckQueue(m_Device, queue))
        {
            return nullptr;
        }

        return m_Device->GetNativeQueue(objectType, queue);
    }

    MessageCallback *DeviceWrapper::GetMessageCallback()
    {
        return m_MessageCallback;
    }

    bool DeviceWrapper::IsAftermathEnabled()
    {
        if (Profile::IsOpenGL(m_Device))
        {
            return false;
        }
        return m_Device->IsAftermathEnabled();
    }

    AftermathCrashDumpHelper &DeviceWrapper::GetAftermathCrashDumpHelper()
    {
        if (Profile::RejectOpenGL(m_Device))
        {
            throw std::logic_error("Unsupported OpenGL Aftermath crash helper");
        }
        return m_Device->GetAftermathCrashDumpHelper();
    }

    void Range::Add(uint32_t item)
    {
        min = std::min(min, item);
        max = std::max(max, item);
    }

    bool Range::Empty() const
    {
        return min > max;
    }

    bool Range::OverlapsWith(const Range &other) const
    {
        return !Empty() && !other.Empty() && max >= other.min && min <= other.max;
    }

    bool BindingSummary::Any() const
    {
        return !locations.empty();
    }

    bool BindingSummary::OverlapsWith(const BindingSummary &other) const
    {
        return rangeSRV.OverlapsWith(other.rangeSRV) || rangeSampler.OverlapsWith(other.rangeSampler) ||
               rangeUAV.OverlapsWith(other.rangeUAV) || rangeCB.OverlapsWith(other.rangeCB);
    }

    // 只剥离本层认识的包装. 返回值仍是借用指针, 原对象的持有者须覆盖本次底层调用.
    Resource *UnwrapResource(Resource *resource)
    {
        if (!resource)
        {
            return nullptr;
        }

        AccelStructWrapper *asWrapper = dynamic_cast<AccelStructWrapper *>(resource);

        if (asWrapper)
        {
            return asWrapper->GetUnderlyingObject();
        }

        // More resource types to be added here when their wrappers are implemented

        return resource;
    }

    // 诊断按空间, 寄存器类别, 槽和数组元素显示实际冲突位置.
    std::ostream &operator<<(std::ostream &os, const BindingLocationSet &set)
    {
        bool first = true;
        for (BindingLocation const &item : set)
        {
            if (!first)
            {
                os << ", ";
            }

            if (item.registerSpace != 0)
            {
                os << "space" << item.registerSpace << ".";
            }

            char const *prefix = "?";
            switch (item.type)
            {
            case GraphicsResourceType::SRV:
                prefix = "t";
                break;
            case GraphicsResourceType::Sampler:
                prefix = "s";
                break;
            case GraphicsResourceType::UAV:
                prefix = "u";
                break;
            case GraphicsResourceType::CB:
                prefix = "b";
                break;
            }
            os << prefix << item.slot;

            if (item.arrayElement != 0)
            {
                os << "[" << item.arrayElement << "]";
            }

            first = false;
        }
        return os;
    }
} // namespace Physara::RHI::Validation
