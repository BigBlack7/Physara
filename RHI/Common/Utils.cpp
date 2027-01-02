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

#include "Utils.hpp"

/// @file
/// @brief 固定来源的描述构造, 字符串诊断和固定容量索引分配, 以及本地 staging 行距规划.
/// 附件清除辅助函数借用 Framebuffer 描述并把实际命令交给调用方的列表.

#include <algorithm>
#include <cassert>
#include <limits>
#include <numeric>
#include <sstream>
#include <stdexcept>

namespace Physara::RHI::Utils
{
    // 分配与分配前的额度判断共用同一布局. 宽度为 32 位, 块边长和字节数为 8 位, 用 64 位完成两次上取整.
    std::size_t StagingRowPitch(GraphicsAPI api, Format format, std::uint32_t width) noexcept
    {
        const auto &info = GetFormatInfo(format);
        if (!width || !info.blockSize || !info.bytesPerBlock)
        {
            return 0;
        }
        std::uint64_t alignment;
        if (api == GraphicsAPI::OpenGL)
        {
            alignment = 4; // PBO 以四字节对齐, 压缩格式按完整块行传输.
        }
        else if (api == GraphicsAPI::VULKAN && info.blockSize == 1)
        {
            // Vulkan 只规划未压缩格式. 行距须兼顾 64 字节对齐和整数个纹素, 才能换算为 bufferRowLength.
            alignment = std::lcm(std::uint64_t{64}, info.bytesPerBlock);
        }
        else
        {
            return 0;
        }
        const auto blocks = (std::uint64_t{width} + info.blockSize - 1) / info.blockSize;
        const auto pitch = (blocks * info.bytesPerBlock + alignment - 1) / alignment * alignment;
        return pitch <= (std::numeric_limits<std::size_t>::max)() ? static_cast<std::size_t>(pitch) : 0;
    }

    // 索引接口返回 int, 在实际分配前拒绝无法表示的容量, 避免后续窄化造成身份混淆.
    static size_t CheckedIndexCapacity(size_t capacity)
    {
        if (capacity > static_cast<size_t>(std::numeric_limits<int>::max()))
        {
            throw std::length_error("BitSetAllocator capacity exceeds INT_MAX");
        }
        return capacity;
    }

    BlendState::RenderTarget CreateAddBlendState(BlendFactor srcBlend, BlendFactor dstBlend)
    {
        BlendState::RenderTarget target;
        target.blendEnable = true;
        target.blendOp = BlendOp::Add;
        target.srcBlend = srcBlend;
        target.destBlend = dstBlend;
        target.srcBlendAlpha = BlendFactor::Zero;
        target.destBlendAlpha = BlendFactor::One;
        return target;
    }

    BufferDesc CreateStaticConstantBufferDesc(uint32_t byteSize, const char *debugName)
    {
        BufferDesc constantBufferDesc;
        constantBufferDesc.byteSize = byteSize;
        constantBufferDesc.debugName = debugName;
        constantBufferDesc.isConstantBuffer = true;
        constantBufferDesc.isVolatile = false;
        return constantBufferDesc;
    }

    BufferDesc CreateVolatileConstantBufferDesc(uint32_t byteSize, const char *debugName, uint32_t maxVersions)
    {
        BufferDesc constantBufferDesc;
        constantBufferDesc.byteSize = byteSize;
        constantBufferDesc.debugName = debugName;
        constantBufferDesc.isConstantBuffer = true;
        constantBufferDesc.isVolatile = true;
        constantBufferDesc.maxVersions = maxVersions;
        return constantBufferDesc;
    }

    bool CreateBindingSetAndLayout(Physara::RHI::Device *device, Physara::RHI::ShaderType visibility,
                                   uint32_t registerSpace, const Physara::RHI::BindingSetDesc &bindingSetDesc,
                                   Physara::RHI::BindingLayoutHandle &bindingLayout,
                                   Physara::RHI::BindingSetHandle &bindingSet, bool registerSpaceIsDescriptorSet)
    {
        auto convertSetToLayout =
            [](const std::vector<BindingSetItem> &setDesc, std::vector<BindingLayoutItem> &layoutDesc)
        {
            for (auto &item : setDesc)
            {
                BindingLayoutItem layoutItem{};
                layoutItem.slot = item.slot;
                layoutItem.type = item.type;
                layoutItem.size = 1;
                if (item.type == ResourceType::PushConstants)
                {
                    layoutItem.size = uint32_t(item.range.byteSize);
                }
                layoutDesc.push_back(layoutItem);
            }
        };

        if (!bindingLayout)
        {
            Physara::RHI::BindingLayoutDesc bindingLayoutDesc;
            bindingLayoutDesc.visibility = visibility;
            bindingLayoutDesc.registerSpace = registerSpace;
            bindingLayoutDesc.registerSpaceIsDescriptorSet = registerSpaceIsDescriptorSet;
            convertSetToLayout(bindingSetDesc.bindings, bindingLayoutDesc.bindings);

            bindingLayout = device->CreateBindingLayout(bindingLayoutDesc);

            if (!bindingLayout)
            {
                return false;
            }
        }

        if (!bindingSet)
        {
            bindingSet = device->CreateBindingSet(bindingSetDesc, bindingLayout);

            if (!bindingSet)
            {
                return false;
            }
        }

        return true;
    }

    void ClearColorAttachment(CommandList *commandList, Framebuffer *framebuffer, uint32_t attachmentIndex, Color color)
    {
        const FramebufferAttachment &att = framebuffer->GetDesc().colorAttachments[attachmentIndex];
        if (att.texture)
        {
            commandList->ClearTextureFloat(att.texture, att.subresources, color);
        }
    }

    // 使用附件选定的分量调用 typed clear. 仍使用 All 的描述沿用按纹理格式选择分量的旧入口.
    void ClearDepthStencilAttachment(CommandList *commandList, Framebuffer *framebuffer, float depth, uint32_t stencil)
    {
        const FramebufferAttachment &att = framebuffer->GetDesc().depthAttachment;
        if (att.texture)
        {
            const auto aspects = att.aspects == TextureAspect::All
                ? FormatAspects(GetFormatInfo(att.texture->GetDesc().format)) : att.aspects;
            commandList->ClearDepthStencilTexture(att.texture, att.subresources, (aspects & TextureAspect::Depth) != 0,
                                                  depth, (aspects & TextureAspect::Stencil) != 0, uint8_t(stencil));
        }
    }

    void BuildBottomLevelAccelStruct(CommandList *commandList, RT::AccelStruct *as, const RT::AccelStructDesc &desc)
    {
        commandList->BuildBottomLevelAccelStruct(as, desc.bottomLevelGeometries.data(),
                                                 desc.bottomLevelGeometries.size(), desc.buildFlags);
    }

    void TextureUavBarrier(CommandList *commandList, Texture *texture)
    {
        commandList->SetTextureState(texture, AllSubresources, ResourceStates::UnorderedAccess);
    }

    void BufferUavBarrier(CommandList *commandList, Buffer *buffer)
    {
        commandList->SetBufferState(buffer, ResourceStates::UnorderedAccess);
    }

    Format ChooseFormat(Device *device, Physara::RHI::FormatSupport requiredFeatures,
                        const Physara::RHI::Format *requestedFormats, size_t requestedFormatCount)
    {
        assert(device);
        assert(requestedFormats || requestedFormatCount == 0);

        for (size_t i = 0; i < requestedFormatCount; i++)
        {
            if ((device->QueryFormatSupport(requestedFormats[i]) & requiredFeatures) == requiredFeatures)
            {
                return requestedFormats[i];
            }
        }

        return Format::UNKNOWN;
    }

    const char *GraphicsAPIToString(GraphicsAPI api)
    {
        switch (api)
        {
        case GraphicsAPI::D3D11:
            return "D3D11";
        case GraphicsAPI::D3D12:
            return "D3D12";
        case GraphicsAPI::VULKAN:
            return "Vulkan";
        case GraphicsAPI::OpenGL:
            return "OpenGL";
        default:
            return "<UNKNOWN>";
        }
    }

    const char *TextureDimensionToString(TextureDimension dimension)
    {
        switch (dimension)
        {
        case TextureDimension::Texture1D:
            return "Texture1D";
        case TextureDimension::Texture1DArray:
            return "Texture1DArray";
        case TextureDimension::Texture2D:
            return "Texture2D";
        case TextureDimension::Texture2DArray:
            return "Texture2DArray";
        case TextureDimension::TextureCube:
            return "TextureCube";
        case TextureDimension::TextureCubeArray:
            return "TextureCubeArray";
        case TextureDimension::Texture2DMS:
            return "Texture2DMS";
        case TextureDimension::Texture2DMSArray:
            return "Texture2DMSArray";
        case TextureDimension::Texture3D:
            return "Texture3D";
        case TextureDimension::Unknown:
            return "Unknown";
        default:
            return "<INVALID>";
        }
    }

    const char *DebugNameToString(const std::string &debugName)
    {
        return debugName.empty() ? "<UNNAMED>" : debugName.c_str();
    }

    const char *ShaderStageToString(ShaderType stage)
    {
        switch (stage)
        {
        case ShaderType::None:
            return "None";
        case ShaderType::Compute:
            return "Compute";
        case ShaderType::Vertex:
            return "Vertex";
        case ShaderType::Hull:
            return "Hull";
        case ShaderType::Domain:
            return "Domain";
        case ShaderType::Geometry:
            return "Geometry";
        case ShaderType::Pixel:
            return "Pixel";
        case ShaderType::Amplification:
            return "Amplification";
        case ShaderType::Mesh:
            return "Mesh";
        case ShaderType::AllGraphics:
            return "AllGraphics";
        case ShaderType::RayGeneration:
            return "RayGeneration";
        case ShaderType::AnyHit:
            return "AnyHit";
        case ShaderType::ClosestHit:
            return "ClosestHit";
        case ShaderType::Miss:
            return "Miss";
        case ShaderType::Intersection:
            return "Intersection";
        case ShaderType::Callable:
            return "Callable";
        case ShaderType::AllRayTracing:
            return "AllRayTracing";
        case ShaderType::All:
            return "All";
        default:
            return "<INVALID>";
        }
    }

    const char *ResourceTypeToString(ResourceType type)
    {
        switch (type)
        {
        case ResourceType::None:
            return "None";
        case ResourceType::Texture_SRV:
            return "Texture_SRV";
        case ResourceType::Texture_UAV:
            return "Texture_UAV";
        case ResourceType::TypedBuffer_SRV:
            return "Buffer_SRV";
        case ResourceType::TypedBuffer_UAV:
            return "Buffer_UAV";
        case ResourceType::StructuredBuffer_SRV:
            return "StructuredBuffer_SRV";
        case ResourceType::StructuredBuffer_UAV:
            return "StructuredBuffer_UAV";
        case ResourceType::RawBuffer_SRV:
            return "RawBuffer_SRV";
        case ResourceType::RawBuffer_UAV:
            return "RawBuffer_UAV";
        case ResourceType::ConstantBuffer:
            return "ConstantBuffer";
        case ResourceType::VolatileConstantBuffer:
            return "VolatileConstantBuffer";
        case ResourceType::Sampler:
            return "Sampler";
        case ResourceType::RayTracingAccelStruct:
            return "RayTracingAccelStruct";
        case ResourceType::PushConstants:
            return "PushConstants";
        case ResourceType::Count:
        default:
            return "<INVALID>";
        }
    }

    const char *FormatToString(Format format)
    {
        return GetFormatInfo(format).name;
    }

    const char *CommandQueueToString(CommandQueue queue)
    {
        switch (queue)
        {
        case CommandQueue::Graphics:
            return "Graphics";
        case CommandQueue::Compute:
            return "Compute";
        case CommandQueue::Copy:
            return "Copy";
        case CommandQueue::Count:
        default:
            return "<INVALID>";
        }
    }

    std::string GenerateHeapDebugName(const HeapDesc &desc)
    {
        std::stringstream ss;

        ss << "Unnamed ";

        switch (desc.type)
        {
        case HeapType::DeviceLocal:
            ss << "DeviceLocal";
            break;
        case HeapType::Upload:
            ss << "Upload";
            break;
        case HeapType::Readback:
            ss << "Readback";
            break;
        default:
            ss << "Invalid-Type";
            break;
        }

        ss << " Heap (" << desc.capacity << " bytes)";

        return ss.str();
    }

    std::string GenerateTextureDebugName(const TextureDesc &desc)
    {
        std::stringstream ss;

        ss << "Unnamed " << TextureDimensionToString(desc.dimension);
        ss << " (" << GetFormatInfo(desc.format).name;
        ss << ", Width = " << desc.width;

        if (desc.dimension >= TextureDimension::Texture2D)
        {
            ss << ", Height = " << desc.height;
        }

        if (desc.dimension == TextureDimension::Texture3D)
        {
            ss << ", Depth = " << desc.depth;
        }

        if (desc.dimension == TextureDimension::Texture1DArray || desc.dimension == TextureDimension::Texture2DArray ||
            desc.dimension == TextureDimension::TextureCubeArray ||
            desc.dimension == TextureDimension::Texture2DMSArray)
        {
            ss << ", ArraySize = " << desc.arraySize;
        }

        if (desc.dimension == TextureDimension::Texture1D || desc.dimension == TextureDimension::Texture1DArray ||
            desc.dimension == TextureDimension::Texture2D || desc.dimension == TextureDimension::Texture2DArray ||
            desc.dimension == TextureDimension::TextureCube || desc.dimension == TextureDimension::TextureCubeArray)
        {
            ss << ", MipLevels = " << desc.mipLevels;
        }

        if (desc.dimension == TextureDimension::Texture2DMS || desc.dimension == TextureDimension::Texture2DMSArray)
        {
            ss << ", SampleCount = " << desc.sampleCount << ", SampleQuality = " << desc.sampleQuality;
        }

        if (desc.isRenderTarget)
        {
            ss << ", IsRenderTarget";
        }
        if (desc.isUAV)
        {
            ss << ", IsUAV";
        }
        if (desc.isTypeless)
        {
            ss << ", IsTypeless";
        }

        ss << ")";

        return ss.str();
    }

    std::string GenerateBufferDebugName(const BufferDesc &desc)
    {
        std::stringstream ss;

        ss << "Unnamed Buffer (ByteSize = " << desc.byteSize;

        if (desc.format != Format::UNKNOWN)
        {
            ss << ", Format = " << GetFormatInfo(desc.format).name;
        }

        if (desc.structStride > 0)
        {
            ss << ", StructStride = " << desc.structStride;
        }

        if (desc.isVolatile)
        {
            ss << ", IsVolatile, MaxVersions = " << desc.maxVersions;
        }

        if (desc.canHaveUAVs)
        {
            ss << ", CanHaveUAVs";
        }
        if (desc.canHaveTypedViews)
        {
            ss << ", CanHaveTypedViews";
        }
        if (desc.canHaveRawViews)
        {
            ss << ", CanHaveRawViews";
        }
        if (desc.isVertexBuffer)
        {
            ss << ", IsVertexBuffer";
        }
        if (desc.isIndexBuffer)
        {
            ss << ", IsIndexBuffer";
        }
        if (desc.isConstantBuffer)
        {
            ss << ", IsConstantBuffer";
        }
        if (desc.isDrawIndirectArgs)
        {
            ss << ", IsDrawIndirectArgs";
        }
        if (desc.isAccelStructBuildInput)
        {
            ss << ", IsAccelStructBuildInput";
        }
        if (desc.isAccelStructStorage)
        {
            ss << ", IsAccelStructStorage";
        }
        if (desc.isShaderBindingTable)
        {
            ss << ", IsShaderBindingTable";
        }

        ss << ")";

        return ss.str();
    }

    void NotImplemented()
    {
        assert(!"Not Implemented"); // NOLINT(clang-diagnostic-string-conversion)
    }

    void NotSupported()
    {
        assert(!"Not Supported"); // NOLINT(clang-diagnostic-string-conversion)
    }

    void InvalidEnum()
    {
        assert(!"Invalid Enumeration Value"); // NOLINT(clang-diagnostic-string-conversion)
    }

    BitSetAllocator::BitSetAllocator(const size_t capacity, bool multithreaded)
        : m_Allocated(CheckedIndexCapacity(capacity)), m_MultiThreaded(multithreaded)
    {
    }

    int BitSetAllocator::Allocate()
    {
        // 从上次候选开始至多检查 capacity 个位置; 零容量直接耗尽, 只有找到空位才推进下次候选.
        std::unique_lock lock(m_Mutex, std::defer_lock);
        if (m_MultiThreaded)
        {
            lock.lock();
        }

        int result = -1;

        const size_t capacity = m_Allocated.size();
        for (size_t i = 0; i < capacity; i++)
        {
            const size_t ii = (static_cast<size_t>(m_NextAvailable) + i) % capacity;

            if (!m_Allocated[ii])
            {
                result = static_cast<int>(ii);
                m_NextAvailable = static_cast<int>((ii + 1) % capacity);
                m_Allocated[ii] = true;
                break;
            }
        }

        return result;
    }

    void BitSetAllocator::Release(const int index)
    {
        if (index >= 0 && index < static_cast<int>(m_Allocated.size()))
        {
            std::unique_lock lock(m_Mutex, std::defer_lock);
            if (m_MultiThreaded)
            {
                lock.lock();
            }

            m_Allocated[index] = false;
            m_NextAvailable = std::min(m_NextAvailable, index);
        }
    }

}
