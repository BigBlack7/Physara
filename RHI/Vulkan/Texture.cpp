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
#include "Texture.hpp"

#include <algorithm>
#include <new>

#include "../Common/Transfer.hpp"
#include "Window.hpp"

/// @file
/// @brief 先按真实参数查询图像组合, 再分配和绑定. 借入的窗口图像跳过分配和销毁.

namespace Physara::RHI::Vulkan
{
    TextureImpl::TextureImpl(ResourceDevice &owner, const TextureDesc &source, VkImageUsageFlags uses,
                             VkImage borrowed)
        // MSVC Debug 的默认 vector 构造会在 noexcept 内分配代理, 数量构造允许工厂捕获分配失败.
        : storage(owner), desc(source), state(desc), usage(uses), window(borrowed != nullptr), image(borrowed),
          m_Views(0)
    {
    }

    TextureImpl::~TextureImpl()
    {
        // 附件视图由持有纹理引用的组合对象先行释放. 此处只回收公开借用缓存中的视图.
        const auto &owner = *storage.device;
        for (const auto &view : m_Views)
        {
            owner.vk.destroyImageView(owner.device, view.handle, nullptr);
        }
        if (!window && image)
        {
            owner.vk.destroyImage(owner.device, image, nullptr);
        }
    }

    // 包装保活设备, 原生图像仍归宿主. 按实际图像下标复用包装, 让已接受的布局跨槽延续.
    Result<TextureHandle> BorrowWindowImage(Device &owner, const CreatedDevice &created,
        std::span<const VkImage> images, std::uint32_t index, VkExtent2D extent)
    {
        auto *resource = dynamic_cast<ResourceDevice *>(&owner);
        if (!resource || !resource->Ready() || !created.MatchesCreation() || resource->device != created.device ||
            !created.enabled.surface || index >= images.size() || !images[index] || !extent.width || !extent.height)
        {
            return Failure{"BorrowWindowImage: invalid owner or image"};
        }
        try
        {
            // 图像没有 sampled 用途. Present 是宿主要求的交还状态, 不表示已转换或有可读内容.
            // 直接用文本构造名称, 避开 MSVC Debug 的 string 默认构造在 noexcept 内分配代理.
            TextureDesc desc{.debugName = "Vulkan window"};
            desc.width = extent.width;
            desc.height = extent.height;
            desc.format = Format::SRGBA8_UNORM;
            desc.isShaderResource = false;
            desc.isRenderTarget = true;
            desc.initialState = ResourceStates::Present;
            desc.keepInitialState = true;
            return TextureHandle::Create(new TextureImpl(*resource, desc,
                TransferUsage | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, images[index]));
        }
        catch (const std::bad_alloc &)
        {
            return Failure{"BorrowWindowImage", VK_ERROR_OUT_OF_HOST_MEMORY};
        }
    }

    Object TextureImpl::GetNativeObject(ObjectType type)
    {
        if (type == ObjectTypes::VK_Image)
        {
            return image;
        }
        return type == ObjectTypes::VK_DeviceMemory ? storage.memory : nullptr;
    }

    bool TextureImpl::QueryMemoryRequirements(MemoryRequirements &out)
    {
        if (window)
        {
            return false;
        }
        out = storage.requirements;
        return true;
    }

    MemoryRequirements ResourceDevice::GetTextureMemoryRequirements(Texture *texture)
    {
        auto *own = dynamic_cast<TextureImpl *>(texture);
        if (!own || own->storage.device.Get() != this || own->window)
        {
            Report("GetTextureMemoryRequirements: expected owned texture");
            return {};
        }
        return own->storage.requirements;
    }

    VkImageLayout TextureImpl::CommonLayout(bool retained) const noexcept
    {
        // 已保留的 Common 不能再次降为 UNDEFINED. 窗口图像的进出布局由宿主协议决定.
        if (window)
        {
            return VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        }
        return retained ? VK_IMAGE_LAYOUT_GENERAL : VK_IMAGE_LAYOUT_UNDEFINED;
    }

    /// @brief 采样可以与只读深度组合, 写状态独占. ClearValue 和保持初态都不触发设备转换.
    /// 创建检查传入初态, 录制阶段对每次声明和请求使用同一套角色检查.
    bool ValidImageState(const TextureDesc &d, ResourceStates state)
    {
        using S = ResourceStates;
        const bool depth = d.format == Format::D32;
        switch (state)
        {
        case S::Unknown: return !d.keepInitialState;
        case S::Common:
        case S::CopyDest:
        case S::CopySource: return true;
        case S::RenderTarget: return d.isRenderTarget && !depth;
        case S::DepthWrite: return d.isRenderTarget && depth;
        case S::UnorderedAccess: return d.isUAV;
        case S::ResolveSource: return !depth && d.sampleCount > 1;
        case S::ResolveDest: return !depth && d.sampleCount == 1;
        default:
            const auto reads = (d.isShaderResource ? S::ShaderResource : S::Unknown) |
                               (d.isRenderTarget && depth ? S::DepthRead : S::Unknown);
            return (reads & state) == state;
        }
    }

    /// @brief 逐通道检查可表示的来源, 保证创建视图时可安全索引原生分量表.
    static bool ValidMapping(ComponentMapping map) noexcept
    {
        return map.r <= ComponentSwizzle::One && map.g <= ComponentSwizzle::One &&
               map.b <= ComponentSwizzle::One && map.a <= ComponentSwizzle::One;
    }

    /// @brief 可变格式仅开放同一 RGBA8 存储的线性和 sRGB 解释.
    static bool MutableColor(Format format) noexcept
    {
        return format == Format::RGBA8_UNORM || format == Format::SRGBA8_UNORM;
    }

    /// @brief 检查物理描述并生成与查询相同的最优平铺创建参数. Cube 使用二维图像的六层.
    static Issue DescribeImage(const Adapter &adapter, const TextureDesc &d, VkImageCreateInfo &info)
    {
        if (d.depth != 1 || d.sampleQuality || !ValidMapping(d.defaultComponentMapping) || !ValidImageState(d, d.initialState))
        {
            return Failure{"InvalidArgument: CreateTexture shape, mapping or state"};
        }
        if (d.isVirtual || d.isTiled || d.isShadingRateSurface || d.sharedResourceFlags != SharedResourceFlags::None ||
            (d.isTypeless && !MutableColor(d.format)) ||
            (d.isUAV && (!StorageFormat(d.format) || (d.dimension != TextureDimension::Texture2D &&
                                                      d.dimension != TextureDimension::Texture2DArray))))
        {
            return Failure{"Unsupported: CreateTexture profile"};
        }
        info.imageType = VK_IMAGE_TYPE_2D;
        info.format = ConvertFormat(d.format);
        info.extent = {d.width, d.height, 1};
        info.mipLevels = d.mipLevels;
        info.arrayLayers = d.arraySize;
        info.usage = TransferUsage;
        info.tiling = VK_IMAGE_TILING_OPTIMAL;
        info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        if (d.isShaderResource)
        {
            info.usage |= VK_IMAGE_USAGE_SAMPLED_BIT;
        }
        if (d.isRenderTarget)
        {
            info.usage |= d.format == Format::D32 ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT :
                                                   VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        }
        if (d.isUAV)
        {
            info.usage |= VK_IMAGE_USAGE_STORAGE_BIT;
        }
        if (d.dimension == TextureDimension::TextureCube)
        {
            info.flags |= VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
        }
        if (d.isTypeless)
        {
            info.flags |= VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT;
        }
        // 同一份描述既用于能力查询也用于原生创建. 预检不改变格式, 样本数或任何请求用途.
        const auto result = InspectImage(adapter, {.format = d.format, .usage = info.usage, .width = d.width,
            .height = d.height, .dimension = d.dimension, .layers = d.arraySize, .mips = d.mipLevels,
            .samples = d.sampleCount, .mutableFormat = d.isTypeless});
        if (auto *issue = std::get_if<Failure>(&result))
        {
            return *issue;
        }
        // 等到样本值和维度均已通过 InspectImage, 再将公共整数转换为原生枚举.
        info.samples = static_cast<VkSampleCountFlagBits>(d.sampleCount);
        return {};
    }

    TextureHandle ResourceDevice::CreateTexture(const TextureDesc &desc)
    {
        if (!Ready())
        {
            return nullptr;
        }
        VkImageCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        if (auto issue = DescribeImage(adapter, desc, info))
        {
            // 单组创建请求的格式拒绝须可定位, 与查询自身失败区分. 两种情况都保留原生返回码.
            if (issue->result == VK_ERROR_FORMAT_NOT_SUPPORTED)
            {
                Report("Unsupported: vkGetPhysicalDeviceImageFormatProperties2", issue->result);
            }
            else
            {
                Report(issue->operation, issue->result);
            }
            return nullptr;
        }
        try
        {
            auto result = RefCountPtr<TextureImpl>::Create(new TextureImpl(*this, desc, info.usage));
            VkImage image{};
            if (auto status = vk.createImage(device, &info, nullptr, &image); status != VK_SUCCESS)
            {
                Report("vkCreateImage", status);
                return nullptr;
            }
            // 仅登记已成功创建的句柄. 分配或绑定中途失败时先销毁图像, 再释放已取得的分配.
            // 计数点是原生图像创建成功. 显存绑定另有失败出口, 借入的窗口包装不经过这里.
            ++counts.textureStorages;
            result->image = image;
            if (!result->storage.Bind(image))
            {
                return nullptr;
            }
            return result;
        }
        catch (const std::bad_alloc &)
        {
            Report("CreateTexture", VK_ERROR_OUT_OF_HOST_MEMORY);
            return nullptr;
        }
    }

    /// @brief 只展开公开的全剩余哨兵. 显式区间超出末尾时, Resolve 的交集语义不适用.
    static bool Expand(std::uint32_t base, std::uint32_t &count, std::uint32_t capacity)
    {
        if (base >= capacity)
        {
            return false;
        }
        if (count == UINT32_MAX)
        {
            count = capacity - base;
        }
        return count && count <= capacity - base;
    }

    /// @brief 一层可以作为二维附件. 整个 cube 只接受六面齐全的非多样本图像.
    static VkImageViewType ViewType(TextureDimension dimension)
    {
        switch (dimension)
        {
        case TextureDimension::Texture2D:
        case TextureDimension::Texture2DMS: return VK_IMAGE_VIEW_TYPE_2D;
        case TextureDimension::Texture2DArray:
        case TextureDimension::Texture2DMSArray: return VK_IMAGE_VIEW_TYPE_2D_ARRAY;
        case TextureDimension::TextureCube: return VK_IMAGE_VIEW_TYPE_CUBE;
        default: return VK_IMAGE_VIEW_TYPE_MAX_ENUM;
        }
    }

    bool TextureImpl::ResolveView(ImageView &view) const
    {
        // 以原始请求校验两个轴. 只有采样视图允许重排分量, 其它用途保留恒等映射.
        auto &range = view.range;
        if (!Expand(range.baseMipLevel, range.numMipLevels, desc.mipLevels) ||
            !Expand(range.baseArraySlice, range.numArraySlices, desc.arraySize) ||
            !view.usage || (view.usage & usage) != view.usage || !ValidMapping(view.mapping) ||
            (!view.mapping.IsIdentity() && view.usage != VK_IMAGE_USAGE_SAMPLED_BIT))
        {
            return false;
        }
        if (view.dimension == TextureDimension::Unknown)
        {
            view.dimension = desc.dimension;
        }
        // 原生 2D 枚举不能区分单样本和多样本, 还须核对公共维度. cube 面可单独作为 2D 层.
        const auto type = ViewType(view.dimension);
        if (type == VK_IMAGE_VIEW_TYPE_MAX_ENUM ||
            Transfer::Multisample(desc.dimension) != Transfer::Multisample(view.dimension) ||
            (type == VK_IMAGE_VIEW_TYPE_2D && range.numArraySlices != 1) ||
            (type == VK_IMAGE_VIEW_TYPE_CUBE &&
             (desc.dimension != TextureDimension::TextureCube || range.numArraySlices != 6)))
        {
            return false;
        }
        if (view.format == Format::UNKNOWN)
        {
            view.format = desc.format;
        }
        if (view.format == desc.format)
        {
            return true;
        }

        // 仅允许已启用 mutable 的 RGBA8 线性和 sRGB 对. 目标格式必须独立支持本视图用途.
        if (!desc.isTypeless || !MutableColor(view.format) || (view.usage & VK_IMAGE_USAGE_STORAGE_BIT))
        {
            return false;
        }
        const auto &adapter = storage.device->adapter;
        VkFormatProperties2 properties{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2};
        adapter.formatProperties(adapter.physical, ConvertFormat(view.format), &properties);
        const auto features = properties.formatProperties.optimalTilingFeatures;
        return (!(view.usage & VK_IMAGE_USAGE_SAMPLED_BIT) || (features & VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT)) &&
               (!(view.usage & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT) ||
                (features & VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT));
    }

    VkImageView TextureImpl::CreateView(const ImageView &view) const
    {
        // 明确限制视图用途, 防止重解释后的格式继承父图像上只给其它视图使用的权限.
        VkImageViewUsageCreateInfo uses{VK_STRUCTURE_TYPE_IMAGE_VIEW_USAGE_CREATE_INFO, nullptr, view.usage};
        VkImageViewCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, &uses};
        info.image = image;
        info.format = ConvertFormat(view.format);
        info.viewType = ViewType(view.dimension);
        if (!view.mapping.IsIdentity())
        {
            static constexpr VkComponentSwizzle Swizzles[] = {VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_G,
                VK_COMPONENT_SWIZZLE_B, VK_COMPONENT_SWIZZLE_A, VK_COMPONENT_SWIZZLE_ZERO, VK_COMPONENT_SWIZZLE_ONE};
            const auto swizzle = [](ComponentSwizzle value) { return Swizzles[static_cast<unsigned>(value)]; };
            const auto &map = view.mapping;
            info.components = {swizzle(map.r), swizzle(map.g), swizzle(map.b), swizzle(map.a)};
        }
        const VkImageAspectFlags aspect = view.format == Format::D32 ? VK_IMAGE_ASPECT_DEPTH_BIT :
                                                                       VK_IMAGE_ASPECT_COLOR_BIT;
        const auto &r = view.range;
        info.subresourceRange = {aspect, r.baseMipLevel, r.numMipLevels, r.baseArraySlice, r.numArraySlices};
        auto &owner = *storage.device;
        VkImageView result{};
        if (auto status = owner.vk.createImageView(owner.device, &info, nullptr, &result); status != VK_SUCCESS)
        {
            owner.Report("vkCreateImageView", status);
            return nullptr;
        }
        return result;
    }

    Object TextureImpl::GetNativeView(ObjectType type, Format format, TextureSubresourceSet range,
                                      TextureDimension dimension, bool readOnly,
                                      std::optional<ComponentMapping> mapping)
    {
        auto &owner = *storage.device;
        if (type != ObjectTypes::VK_ImageView || !owner.Ready())
        {
            return nullptr;
        }
        // 公共入口没有 usage 参数. 普通采样使用默认分量映射, 显式只读深度选附件用途.
        VkImageUsageFlags uses = usage & ~TransferUsage;
        if (readOnly)
        {
            uses = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
        }
        else if (desc.isShaderResource)
        {
            uses = VK_IMAGE_USAGE_SAMPLED_BIT;
        }
        else if (desc.isUAV)
        {
            uses = VK_IMAGE_USAGE_STORAGE_BIT;
        }
        // 默认分量映射只描述采样. 附件与存储缺省为恒等, 显式的非恒等覆盖仍交给 ResolveView 拒绝.
        const auto defaults = uses == VK_IMAGE_USAGE_SAMPLED_BIT ? desc.defaultComponentMapping : ComponentMapping{};
        ImageView view{format, dimension, range, mapping.value_or(defaults), uses};
        if (!ResolveView(view))
        {
            owner.Report("InvalidArgument: GetNativeView interpretation");
            return nullptr;
        }
        // 先查已解析的完整键. 即使缓存已满, 显式区间与等价哨兵仍能复用现有项.
        for (const auto &cached : m_Views)
        {
            if (cached.key == view)
            {
                return cached.handle;
            }
        }

        // 裸借用没有归还通知, 不驱逐已交付项. 先准备 CPU 槽, 原生创建失败时撤回空位.
        constexpr std::size_t MaxBorrowedViews = 256;
        if (m_Views.size() == MaxBorrowedViews)
        {
            owner.Report("GetNativeView capacity");
            return nullptr;
        }
        try
        {
            m_Views.push_back({view, nullptr});
        }
        catch (const std::bad_alloc &)
        {
            owner.Report("GetNativeView", VK_ERROR_OUT_OF_HOST_MEMORY);
            return nullptr;
        }
        const auto result = CreateView(view);
        if (!result)
        {
            m_Views.pop_back();
            return nullptr;
        }
        m_Views.back().handle = result;
        return result;
    }
}
