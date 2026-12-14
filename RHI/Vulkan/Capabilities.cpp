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
#include "../Vulkan.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <span>

#include "../Common/Transfer.hpp"
#include "Bindings.hpp"

/// @file
/// @brief 将图像, 缓冲, 绘制和调度请求与单台设备的原生能力比较. 描述符按可见阶段和整条管线分别结算.
/// 格式子集来自固定 NVRHI 的 vulkan-constants.cpp. 映射与支持查询分开, 本文件不分配资源.

namespace Physara::RHI::Vulkan
{
    VkFormat ConvertFormat(Format format) noexcept
    {
        switch (format)
        {
        case Format::R8_UINT: return VK_FORMAT_R8_UINT;
        case Format::R8_UNORM: return VK_FORMAT_R8_UNORM;
        case Format::RGBA8_UNORM: return VK_FORMAT_R8G8B8A8_UNORM;
        case Format::SRGBA8_UNORM: return VK_FORMAT_R8G8B8A8_SRGB;
        case Format::R16_FLOAT: return VK_FORMAT_R16_SFLOAT;
        case Format::R16_UINT: return VK_FORMAT_R16_UINT;
        case Format::R32_UINT: return VK_FORMAT_R32_UINT;
        case Format::R32_FLOAT: return VK_FORMAT_R32_SFLOAT;
        case Format::RG32_FLOAT: return VK_FORMAT_R32G32_SFLOAT;
        case Format::RG32_UINT: return VK_FORMAT_R32G32_UINT;
        case Format::RGB32_FLOAT: return VK_FORMAT_R32G32B32_SFLOAT;
        case Format::RGBA16_FLOAT: return VK_FORMAT_R16G16B16A16_SFLOAT;
        case Format::RGBA32_FLOAT: return VK_FORMAT_R32G32B32A32_SFLOAT;
        case Format::R11G11B10_FLOAT: return VK_FORMAT_B10G11R11_UFLOAT_PACK32;
        case Format::D32: return VK_FORMAT_D32_SFLOAT;
        default: return VK_FORMAT_UNDEFINED;
        }
    }

    static constexpr VkImageUsageFlags Copy = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    static constexpr VkImageUsageFlags Color = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    static constexpr VkImageUsageFlags Depth = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    static constexpr VkImageUsageFlags Sample = VK_IMAGE_USAGE_SAMPLED_BIT;
    static constexpr VkImageUsageFlags Storage = VK_IMAGE_USAGE_STORAGE_BIT;

    /// @brief 先筛选本路径接受的维度, mip 范围和用途组合, 再让驱动回答具体格式的能力.
    static bool ValidUse(const ImageUse &use)
    {
        const bool cube = use.dimension == TextureDimension::TextureCube;
        const bool multisample = Transfer::Multisample(use.dimension);
        const bool array = use.dimension == TextureDimension::Texture2DArray ||
                           use.dimension == TextureDimension::Texture2DMSArray;
        const auto flags = use.usage;
        if ((!array && !cube && !multisample && use.dimension != TextureDimension::Texture2D) ||
            (cube && (use.width != use.height || use.layers != 6)) || (!array && !cube && use.layers != 1) ||
            !use.layers || !use.width || !use.height || !use.mips ||
            use.mips > static_cast<std::uint32_t>(std::bit_width((std::max)(use.width, use.height))) ||
            (!multisample && use.samples != 1) ||
            (multisample && (use.mips != 1 || use.linear || use.filteredBlit || (flags & Storage) ||
                             (use.samples != 2 && use.samples != 4 && use.samples != 8))))
        {
            return false;
        }
        // 附加操作须有对应的创建用途. 例如同图生成 mip 需要同时允许读源级和写目的级.
        const bool depth = use.format == Format::D32;
        return flags && !(flags & ~(Copy | Color | Depth | Sample | Storage)) &&
               !(flags & (depth ? Color | Storage : Depth)) && (!use.blend || (flags & Color)) &&
               (!use.linear || (flags & Sample)) && (!use.filteredBlit || (!depth && (flags & Copy) == Copy)) &&
               (!use.atomic || (flags & Storage));
    }

    /// @brief 将创建用途和额外操作转换成所需的最优平铺特性位. 只做 texel 读取时不要求线性滤波.
    static VkFormatFeatureFlags2 RequiredFeatures(const ImageUse &use)
    {
        VkFormatFeatureFlags2 bits{};
        const auto add = [&](bool required, VkFormatFeatureFlags2 feature)
        {
            if (required)
            {
                bits |= feature;
            }
        };
        add(use.usage & Sample, VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT);
        add(use.usage & Color, VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT);
        add(use.usage & Depth, VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT);
        add(use.usage & Storage, VK_FORMAT_FEATURE_2_STORAGE_IMAGE_BIT);
        add(use.usage & VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_FORMAT_FEATURE_2_TRANSFER_SRC_BIT);
        add(use.usage & VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT);
        add(use.blend, VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BLEND_BIT);
        add(use.atomic, VK_FORMAT_FEATURE_2_STORAGE_IMAGE_ATOMIC_BIT);
        add(use.linear || use.filteredBlit, VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_LINEAR_BIT);
        add(use.filteredBlit, VK_FORMAT_FEATURE_2_BLIT_SRC_BIT | VK_FORMAT_FEATURE_2_BLIT_DST_BIT);
        return bits;
    }

    /// @brief 按具体组合的图像上限和设备通用限额逐轴检查. 失败时带回请求值和对应上限或样本集合.
    static Issue CheckShape(const ImageUse &use, const VkImageFormatProperties &image,
                            const VkPhysicalDeviceLimits &limits)
    {
        const bool target = (use.usage & (Color | Depth)) != 0;
        const auto edge = use.dimension == TextureDimension::TextureCube ? limits.maxImageDimensionCube :
                                                                         limits.maxImageDimension2D;
        auto width = (std::min)(image.maxExtent.width, edge);
        auto height = (std::min)(image.maxExtent.height, edge);
        if (target)
        {
            width = (std::min)(width, limits.maxFramebufferWidth);
            height = (std::min)(height, limits.maxFramebufferHeight);
        }
        if (use.width > width)
        {
            return Failure::Unsupported("image.width", use.width, width);
        }
        if (use.height > height)
        {
            return Failure::Unsupported("image.height", use.height, height);
        }
        const auto layers = (std::min)(image.maxArrayLayers, limits.maxImageArrayLayers);
        if (use.layers > layers)
        {
            return Failure::Unsupported("image.layers", use.layers, layers);
        }
        if (use.mips > image.maxMipLevels)
        {
            return Failure::Unsupported("image.mips", use.mips, image.maxMipLevels);
        }

        // 同一张图像的所有用途须共享样本数. 逐项求交, 保留整数取样与普通颜色取样的差别.
        auto samples = image.sampleCounts;
        if (use.usage & Color)
        {
            samples &= limits.framebufferColorSampleCounts;
        }
        if (use.usage & Depth)
        {
            samples &= limits.framebufferDepthSampleCounts;
        }
        if (use.usage & Sample)
        {
            const auto kind = GetFormatInfo(use.format).kind;
            samples &= kind == FormatKind::Integer ? limits.sampledImageIntegerSampleCounts :
                       kind == FormatKind::DepthStencil ? limits.sampledImageDepthSampleCounts :
                                                         limits.sampledImageColorSampleCounts;
        }
        if (use.usage & Storage)
        {
            samples &= limits.storageImageSampleCounts;
        }
        if (!(samples & use.samples))
        {
            return Failure::Unsupported("image.sampleCounts", use.samples, samples);
        }
        return {};
    }

    Result<VkImageFormatProperties> InspectImage(const Adapter &adapter, const ImageUse &use)
    {
        // 无效描述和未接入的格式在调用驱动前拒绝. 换一台物理设备也不能使这种请求成立.
        const auto format = ConvertFormat(use.format);
        if (!ValidUse(use) || format == VK_FORMAT_UNDEFINED)
        {
            return Failure{"image.description"};
        }
        // 先核对过滤, 混合等操作位. 后面的图像组合查询本身不描述这些操作.
        VkFormatProperties3 flags{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_3};
        VkFormatProperties2 properties{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2, &flags};
        adapter.formatProperties(adapter.physical, format, &properties);
        const auto required = RequiredFeatures(use);
        if ((flags.optimalTilingFeatures & required) != required)
        {
            return Failure::Unsupported("image.optimalTilingFeatures", required, flags.optimalTilingFeatures);
        }

        // 原生查询按整组 usage 和 flags 进行. 数组仍查 2D, cube 另需兼容标志, 层数留给 CheckShape.
        VkPhysicalDeviceImageFormatInfo2 info{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_FORMAT_INFO_2};
        info.format = format;
        info.type = VK_IMAGE_TYPE_2D;
        info.tiling = VK_IMAGE_TILING_OPTIMAL;
        info.usage = use.usage;
        // 同一 cube 也可以请求可变格式. 两项都影响本次组合上限, 须与实际图像的创建标志一致.
        if (use.mutableFormat)
        {
            info.flags |= VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT;
        }
        if (use.dimension == TextureDimension::TextureCube)
        {
            info.flags |= VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
        }
        VkImageFormatProperties2 image{VK_STRUCTURE_TYPE_IMAGE_FORMAT_PROPERTIES_2};
        const auto status = adapter.imageProperties(adapter.physical, &info, &image);
        if (status != VK_SUCCESS)
        {
            // 只有不支持该组合能够证明能力不足. 分配失败等查询错误不能据此选择另一台设备.
            return Failure{.operation = "vkGetPhysicalDeviceImageFormatProperties2", .result = status,
                           .unsupported = status == VK_ERROR_FORMAT_NOT_SUPPORTED};
        }
        if (auto issue = CheckShape(use, image.imageFormatProperties, adapter.properties.limits))
        {
            return *issue;
        }
        return image.imageFormatProperties;
    }

    Issue CheckBuffer(const VkPhysicalDeviceLimits &limits, ResourceType type,
                      std::uint64_t capacity, BufferRange range)
    {
        const bool constant = type == ResourceType::ConstantBuffer || type == ResourceType::VolatileConstantBuffer;
        if (!constant && type != ResourceType::StructuredBuffer_SRV && type != ResourceType::StructuredBuffer_UAV)
        {
            return Failure{"buffer.type"};
        }
        const auto offset = range.byteOffset;
        const auto size = range.byteSize;
        if (!size || offset > capacity || size > capacity - offset)
        {
            return Failure{"buffer.range"};
        }
        // 已确认非空且不越界, size 等于容量时偏移必为零. 动态偏移只选择整版, 不允许绑定其中一段.
        if (type == ResourceType::VolatileConstantBuffer && size != capacity)
        {
            return Failure{"buffer.volatileSubrange"};
        }
        // 仅普通常量子区间额外遵守公共 256 字节约束.
        if (constant && size != capacity &&
            (offset % ConstantBufferOffsetSizeAlignment || size % ConstantBufferOffsetSizeAlignment))
        {
            return Failure{"buffer.constantSubrange"};
        }
        // 设备对偏移和单次可见字节数分别设限, 大缓冲也可以只绑定其中一段.
        const auto alignment = constant ? limits.minUniformBufferOffsetAlignment :
                                          limits.minStorageBufferOffsetAlignment;
        if (!alignment || offset % alignment)
        {
            return Failure{"buffer.offsetAlignment", VK_SUCCESS, alignment, offset};
        }
        const auto limit = constant ? limits.maxUniformBufferRange : limits.maxStorageBufferRange;
        if (size > limit)
        {
            return Failure{"buffer.maxRange", VK_SUCCESS, size, limit};
        }
        return {};
    }

    Issue CheckDraw(const Adapter &adapter, std::span<const VertexAttributeDesc> attributes,
                    std::uint32_t indirectCount)
    {
        const auto &limits = adapter.properties.limits;
        if (indirectCount > limits.maxDrawIndirectCount)
        {
            return Failure{"maxDrawIndirectCount", VK_SUCCESS, indirectCount, limits.maxDrawIndirectCount};
        }
        const auto maximum = (std::min)(MaxVertexAttributes, limits.maxVertexInputAttributes);
        if (attributes.size() > maximum)
        {
            return Failure{"maxVertexInputAttributes", VK_SUCCESS, attributes.size(), maximum};
        }
        // 属性位置数和顶点流下标是两项限制. 多个属性可来自同一条流, 实例流也占绑定位置.
        for (const auto &attribute : attributes)
        {
            const auto format = ConvertFormat(attribute.format);
            if (format == VK_FORMAT_UNDEFINED || attribute.arraySize != 1 ||
                attribute.bufferIndex >= limits.maxVertexInputBindings ||
                attribute.offset > limits.maxVertexInputAttributeOffset ||
                attribute.elementStride > limits.maxVertexInputBindingStride)
            {
                return Failure{"vertex.input"};
            }
            // 顶点读取取决于 bufferFeatures, 同格式的图像采样或附件能力不能替代.
            VkFormatProperties2 properties{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2};
            adapter.formatProperties(adapter.physical, format, &properties);
            if (!(properties.formatProperties.bufferFeatures & VK_FORMAT_FEATURE_VERTEX_BUFFER_BIT))
            {
                return Failure{"vertex.bufferFeatures", VK_SUCCESS, VK_FORMAT_FEATURE_VERTEX_BUFFER_BIT,
                               properties.formatProperties.bufferFeatures};
            }
        }
        return {};
    }

    Issue CheckDispatch(const VkPhysicalDeviceLimits &limits, std::array<std::uint32_t, 3> local,
                        std::array<std::uint32_t, 3> groups)
    {
        // local 决定一组内的调用总数. groups 只和每轴调度上限比较, 不乘入该总数.
        std::uint64_t total = 1;
        for (std::size_t axis = 0; axis < local.size(); ++axis)
        {
            if (!local[axis] || local[axis] > limits.maxComputeWorkGroupSize[axis])
            {
                return Failure{"maxComputeWorkGroupSize", VK_SUCCESS, local[axis],
                               limits.maxComputeWorkGroupSize[axis]};
            }
            if (!groups[axis] || groups[axis] > limits.maxComputeWorkGroupCount[axis])
            {
                return Failure{"maxComputeWorkGroupCount", VK_SUCCESS, groups[axis],
                               limits.maxComputeWorkGroupCount[axis]};
            }
            // 上一轴乘积已不超过 32 位设备上限.
            total *= local[axis];
            if (total > limits.maxComputeWorkGroupInvocations)
            {
                return Failure{"maxComputeWorkGroupInvocations", VK_SUCCESS, total,
                               limits.maxComputeWorkGroupInvocations};
            }
        }
        return {};
    }

    /// @brief 一组普通描述符的分类数量. 采样器和图像分开计, 动态 UBO 单列以便核对专属上限.
    struct DescriptorCounts
    {
        std::uint64_t samplers{};
        std::uint64_t sampled{};
        std::uint64_t images{};
        std::uint64_t uniform{};
        std::uint64_t dynamic{};
        std::uint64_t storage{};

        /// @brief 把整个集合的占用累加到同一阶段或全布局的统计中.
        void Add(const DescriptorCounts &other)
        {
            samplers += other.samplers;
            sampled += other.sampled;
            images += other.images;
            uniform += other.uniform;
            dynamic += other.dynamic;
            storage += other.storage;
        }
    };

    /// @brief 按 t, s, b, u 各 128 个槽检查冲突. push 也占用一个 b 槽, 但不消耗 UBO 额度.
    /// 每项的 size 在非 push 情况下才是数组长度. 遇到非法项时调用方丢弃整个局部计数.
    static Issue CountSet(const BindingLayoutDesc &layout, LayoutLocation position, DescriptorCounts &counts)
    {
        const VulkanBindingOffsets canonical{};
        const auto &offsets = layout.bindingOffsets;
        if (offsets.shaderResource != canonical.shaderResource || offsets.sampler != canonical.sampler ||
            offsets.constantBuffer != canonical.constantBuffer || offsets.unorderedAccess != canonical.unorderedAccess)
        {
            return Failure{"layout.bindingOffsets", VK_SUCCESS, 0, 0, layout.visibility, position};
        }
        std::bitset<512> occupied;
        for (const auto &item : layout.bindings)
        {
            position.slot = item.slot;
            if (!item.size || item.slot >= 128)
            {
                return Failure{"layout.slotOrCount", VK_SUCCESS, 0, 0, layout.visibility, position};
            }
            switch (item.type)
            {
            case ResourceType::Texture_SRV:
                counts.sampled += item.size;
                break;
            case ResourceType::Texture_UAV:
                counts.images += item.size;
                break;
            case ResourceType::Sampler:
                counts.samplers += item.size;
                break;
            case ResourceType::ConstantBuffer:
                counts.uniform += item.size;
                break;
            case ResourceType::VolatileConstantBuffer:
                if (item.size != 1 || counts.dynamic >= MaxVolatileConstantBuffersPerLayout)
                {
                    return Failure{"layout.volatile", VK_SUCCESS, 0, 0, layout.visibility, position};
                }
                ++counts.dynamic;
                break;
            case ResourceType::StructuredBuffer_SRV:
            case ResourceType::StructuredBuffer_UAV:
                counts.storage += item.size;
                break;
            case ResourceType::PushConstants: break;
            default:
                return Failure{"layout.unsupportedResourceType", VK_SUCCESS, 0, 0, layout.visibility, position};
            }
            // 描述符数组的每个元素都占限额, 但整个数组只占一个 binding 编号.
            if (occupied.test(BindingNumber(item.type, item.slot)))
            {
                position.binding = BindingNumber(item.type, item.slot);
                return Failure{"layout.duplicateBinding", VK_SUCCESS, 0, 0, layout.visibility, position};
            }
            occupied.set(BindingNumber(item.type, item.slot));
        }
        return {};
    }

    /// @brief stage 为 None 时使用跨集合的布局限额, 其它情况只比较当前阶段可见的描述符.
    static Issue CheckCounts(const VkPhysicalDeviceLimits &limits, const DescriptorCounts &counts,
                             ShaderType stage, std::uint32_t colors)
    {
        const bool all = stage == ShaderType::None;
        const auto samplers = all ? limits.maxDescriptorSetSamplers : limits.maxPerStageDescriptorSamplers;
        const auto sampled = all ? limits.maxDescriptorSetSampledImages : limits.maxPerStageDescriptorSampledImages;
        const auto images = all ? limits.maxDescriptorSetStorageImages : limits.maxPerStageDescriptorStorageImages;
        const auto uniform = all ? limits.maxDescriptorSetUniformBuffers : limits.maxPerStageDescriptorUniformBuffers;
        const auto storage = all ? limits.maxDescriptorSetStorageBuffers : limits.maxPerStageDescriptorStorageBuffers;
        if (counts.samplers > samplers)
        {
            return Failure{"layout.samplers", VK_SUCCESS, counts.samplers, samplers, stage};
        }
        if (counts.sampled > sampled)
        {
            return Failure{"layout.sampledImages", VK_SUCCESS, counts.sampled, sampled, stage};
        }
        if (counts.images > images)
        {
            return Failure{"layout.storageImages", VK_SUCCESS, counts.images, images, stage};
        }
        if (counts.storage > storage)
        {
            return Failure{"layout.storageBuffers", VK_SUCCESS, counts.storage, storage, stage};
        }
        const auto buffers = counts.uniform + counts.dynamic;
        // 每阶段普通和动态 UBO 合计, 跨集合的两项总额度分开比较.
        const auto uniformCount = all ? counts.uniform : buffers;
        if (uniformCount > uniform)
        {
            return Failure{"layout.uniformBuffers", VK_SUCCESS, uniformCount, uniform, stage};
        }
        const auto dynamic = (std::min)(MaxVolatileConstantBuffers, limits.maxDescriptorSetUniformBuffersDynamic);
        if (all && counts.dynamic > dynamic)
        {
            return Failure{"layout.dynamic", VK_SUCCESS, counts.dynamic, dynamic};
        }
        // 独立 sampler 有自己的上限, 不占 maxPerStageResources. 片元阶段还要给颜色附件计数.
        const auto total = buffers + counts.sampled + counts.images + counts.storage + colors;
        if (!all && total > limits.maxPerStageResources)
        {
            return Failure{"maxPerStageResources", VK_SUCCESS, total, limits.maxPerStageResources, stage};
        }
        return {};
    }

    Issue CheckLayout(const VkPhysicalDeviceLimits &limits, std::span<const BindingLayoutDesc> layouts,
                      std::uint32_t colorAttachments)
    {
        const auto colors = (std::min)({MaxRenderTargets, limits.maxColorAttachments,
                                        limits.maxFragmentOutputAttachments});
        if (colorAttachments > colors)
        {
            return Failure{"layout.colorAttachments", VK_SUCCESS, colorAttachments, colors};
        }
        constexpr std::array stages{ShaderType::Vertex, ShaderType::Pixel, ShaderType::Compute};
        const auto supported = ShaderType::Vertex | ShaderType::Pixel | ShaderType::Compute;
        const auto sets = (std::min)(MaxBindingLayouts, limits.maxBoundDescriptorSets);
        std::array<std::optional<LayoutLocation>, MaxBindingLayouts> occupied{};
        std::array<DescriptorCounts, stages.size()> visible{};
        DescriptorCounts total;
        // 首个布局决定整条管线的位置解释. 顺序模式下单独创建的布局尚不知道最终下标,
        // 因而组合后还要按完整列表重新检查 set 上限, 可见占用和唯一 push 范围.
        const bool explicitSets = !layouts.empty() && layouts.front().registerSpaceIsDescriptorSet;
        std::optional<LayoutLocation> push;
        for (std::uint32_t index = 0; index < layouts.size(); ++index)
        {
            const auto &layout = layouts[index];
            const auto set = layout.registerSpaceIsDescriptorSet ? layout.registerSpace : index;
            const LayoutLocation here{index, set};
            if (layout.registerSpaceIsDescriptorSet != explicitSets)
            {
                const LayoutLocation first{0, explicitSets ? layouts.front().registerSpace : 0u};
                return Failure{"layout.mixedSetModes", VK_SUCCESS, 0, 0, layout.visibility, here, first};
            }
            if (!explicitSets && layout.registerSpace)
            {
                return Failure{"layout.sequentialRegisterSpace", VK_SUCCESS, 0, 0, layout.visibility, here};
            }
            // 位置由逻辑 set 决定. 即使只有 set 3, 原生布局也要容纳前面的三个空位.
            if (set >= sets)
            {
                return Failure{"layout.setPositions", VK_SUCCESS, std::uint64_t(set) + 1, sets,
                               layout.visibility, here};
            }
            // 表按有效 set 索引, 值保留调用方下标. 逆序交付或稀疏集合发生冲突时能指出两处声明.
            if (occupied[set])
            {
                return Failure{"layout.duplicateSet", VK_SUCCESS, 0, 0, layout.visibility, here, occupied[set]};
            }
            if (layout.visibility == ShaderType::None || (layout.visibility & ~supported) != ShaderType::None)
            {
                return Failure{"layout.visibility", VK_SUCCESS, 0, 0, layout.visibility, here};
            }
            occupied[set] = here;
            for (const auto &item : layout.bindings)
            {
                if (item.type == ResourceType::PushConstants)
                {
                    // push 在整条管线内唯一, 不按集合或可见阶段拆分. 重复声明与单个范围超限分别报告.
                    const LayoutLocation declaration{index, set, item.slot};
                    if (push)
                    {
                        return Failure{"layout.duplicatePush", VK_SUCCESS, 0, 0, layout.visibility, declaration, push};
                    }
                    if (!item.size || item.size % 4)
                    {
                        return Failure{"layout.pushAlignment", VK_SUCCESS, 0, 0, layout.visibility, declaration};
                    }
                    const auto limit = (std::min)(MaxPushConstantSize, limits.maxPushConstantsSize);
                    if (item.size > limit)
                    {
                        return Failure{"layout.pushSize", VK_SUCCESS, item.size, limit, layout.visibility, declaration};
                    }
                    push = declaration;
                }
                if ((item.type == ResourceType::StructuredBuffer_UAV || item.type == ResourceType::Texture_UAV) &&
                    layout.visibility != ShaderType::Compute)
                {
                    return Failure{"layout.storageVisibility", VK_SUCCESS, 0, 0, layout.visibility,
                                   LayoutLocation{index, set, item.slot, BindingNumber(item.type, item.slot)}};
                }
            }
            DescriptorCounts local;
            if (auto error = CountSet(layout, here, local))
            {
                return error;
            }
            // 全布局只计一次. 每个可见阶段都计入整套布局, 不能按某个 Shader 实际读取的子集裁减.
            total.Add(local);
            for (std::size_t i = 0; i < stages.size(); ++i)
            {
                if ((layout.visibility & stages[i]) != ShaderType::None)
                {
                    visible[i].Add(local);
                }
            }
        }
        // 阶段按可见性累加, 全布局按集合累加. 多阶段共享的绑定不能把各阶段小计相加后再算总额.
        for (std::size_t i = 0; i < stages.size(); ++i)
        {
            const auto count = stages[i] == ShaderType::Pixel ? colorAttachments : 0u;
            if (auto issue = CheckCounts(limits, visible[i], stages[i], count))
            {
                return issue;
            }
        }
        return CheckCounts(limits, total, ShaderType::None, 0);
    }
}
