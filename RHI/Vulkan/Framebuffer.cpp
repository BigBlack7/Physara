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
#include <array>
#include <new>

#include "../Common/Transfer.hpp"
#include "Pipeline.hpp"

/// @file
/// @brief 动态渲染只需附件视图与兼容信息. 先校验整组, 再保活纹理并为这次组合取得独立视图.

namespace Physara::RHI::Vulkan
{
    /// @brief 预检时借用调用方持有的纹理, 保存已确定的单层附件解释. 此时尚未创建视图.
    struct Attachment
    {
        TextureImpl *texture;
        ImageView view;
    };

    /// @brief 颜色按公开顺序在前, 可选深度在最后. 每次调用只接收单 mip 和单层.
    class AttachmentSet
    {
    public:
        explicit AttachmentSet(ResourceDevice &device) : m_Device(device) {}

        /// @brief 将合法附件追加到计划. 第一项确定整组的尺寸和样本, 后续拒绝不匹配或重复的子资源.
        /// @return 失败不改变已接受的前缀, 调用方丢弃整组.
        bool Add(const FramebufferAttachment &input, bool depth)
        {
            auto *texture = dynamic_cast<TextureImpl *>(input.texture);
            if (!texture || texture->storage.device.Get() != &m_Device || !texture->desc.isRenderTarget ||
                (texture->desc.format == Format::D32) != depth || (!depth && input.isReadOnly) ||
                (input.aspects != TextureAspect::All && input.aspects != (depth ? TextureAspect::Depth :
                                                                                TextureAspect::Color)))
            {
                return false;
            }
            const auto &desc = texture->desc;
            const auto dimension = Transfer::Multisample(desc.dimension) ? TextureDimension::Texture2DMS :
                                                                           TextureDimension::Texture2D;
            const VkImageUsageFlags usage = depth ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT :
                                                    VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
            // 附件按实际分量写入或测试, 不继承采样视图的通道重排. 只读意图随公开描述保留.
            ImageView view{input.format, dimension, input.subresources, {}, usage};
            if (!texture->ResolveView(view) || view.range.numMipLevels != 1 || view.range.numArraySlices != 1)
            {
                return false;
            }
            // 此时已核实基础 mip 和具体范围, 可以安全移位. 同一图像的不同层互不覆盖.
            const auto width = (std::max)(1u, desc.width >> view.range.baseMipLevel);
            const auto height = (std::max)(1u, desc.height >> view.range.baseMipLevel);
            if (count && (width != m_Width || height != m_Height || desc.sampleCount != m_Samples))
            {
                return false;
            }
            for (std::size_t i = 0; i < count; ++i)
            {
                if (items[i].texture->image == texture->image && items[i].view.range == view.range)
                {
                    return false;
                }
            }
            m_Width = width;
            m_Height = height;
            m_Samples = desc.sampleCount;
            items[count++] = {texture, view};
            return true;
        }

        std::array<Attachment, MaxRenderTargets + 1> items{};
        std::size_t count{};

    private:
        ResourceDevice &m_Device;
        std::uint32_t m_Width{};
        std::uint32_t m_Height{};
        std::uint32_t m_Samples{};
    };

    /// @brief 持有一次动态渲染的具体附件及其独立视图. 兼容信息按颜色顺序和深度格式提取.
    /// @note 描述中的裸指针由 m_Textures 保活. 每个视图只归本对象, 不占纹理的公开借用缓存.
    class FramebufferImpl final : public RefCounter<Framebuffer>
    {
    public:
        explicit FramebufferImpl(const FramebufferDesc &source) : m_Desc(source), m_Info(source) {}

        ~FramebufferImpl() override
        {
            // 创建到一半失败也只销毁已取得的视图. 强引用数组在析构体之后才释放.
            for (std::size_t i = 0; i < m_Count; ++i)
            {
                const auto &owner = *m_Textures[i]->storage.device;
                owner.vk.destroyImageView(owner.device, m_Views[i], nullptr);
            }
        }

        /// @brief 逐项保活纹理并创建视图. m_Count 只包括已有有效视图的前缀, 失败后销毁本候选.
        /// @pre 整组已经通过校验, 在本次调用内保持原始引用有效.
        bool Prepare(const AttachmentSet &attachments)
        {
            for (; m_Count < attachments.count; ++m_Count)
            {
                const auto &item = attachments.items[m_Count];
                m_Textures[m_Count] = item.texture;
                m_Views[m_Count] = item.texture->CreateView(item.view);
                if (!m_Views[m_Count])
                {
                    return false;
                }
            }
            return true;
        }

        // 仅成功交付的帧缓冲可被查询. 非空与同设备条件已由整组附件检查保证.
        /// @brief 借出当前组合持有的视图序列, 不随管线缓存转移所有权.
        std::span<const VkImageView> Views() const noexcept { return {m_Views.data(), m_Count}; }
        ResourceDevice *Owner() const noexcept { return m_Textures[0]->storage.device.Get(); }
        const FramebufferDesc &GetDesc() const override { return m_Desc; }
        const FramebufferInfoEx &GetFramebufferInfo() const override { return m_Info; }

    private:
        const FramebufferDesc m_Desc;
        const FramebufferInfoEx m_Info;
        std::array<RefCountPtr<TextureImpl>, MaxRenderTargets + 1> m_Textures{};
        std::array<VkImageView, MaxRenderTargets + 1> m_Views{};
        std::size_t m_Count{};
    };

    // 在丢失具体附件身份之前核对设备. 空结果也用于拒绝其它后端的帧缓冲.
    std::span<const VkImageView> AttachmentViews(ResourceDevice &owner, Framebuffer *target)
    {
        auto *fb = dynamic_cast<FramebufferImpl *>(target);
        return fb && fb->Owner() == &owner ? fb->Views() : std::span<const VkImageView>{};
    }

    GraphicsPipelineHandle ResourceDevice::CreateGraphicsPipeline(const GraphicsPipelineDesc &desc, Framebuffer *fb)
    {
        // 转成兼容信息后将丢失设备和附件身份. 先核对归属, 再复用只按格式与样本准备的入口.
        const auto *target = dynamic_cast<FramebufferImpl *>(fb);
        if (!target || target->Owner() != this)
        {
            Report("CreateGraphicsPipeline missing or foreign framebuffer");
            return {};
        }
        return CreateGraphicsPipeline(desc, target->GetFramebufferInfo());
    }

    FramebufferHandle ResourceDevice::CreateFramebuffer(const FramebufferDesc &desc)
    {
        if (!Ready())
        {
            return nullptr;
        }
        if (desc.shadingRateAttachment.texture ||
            desc.colorAttachments.size() > adapter.properties.limits.maxColorAttachments)
        {
            Unsupported("CreateFramebuffer attachment profile");
            return nullptr;
        }
        AttachmentSet attachments(*this);
        for (const auto &color : desc.colorAttachments)
        {
            if (!attachments.Add(color, false))
            {
                Report("InvalidArgument: CreateFramebuffer color attachment");
                return nullptr;
            }
        }
        if ((desc.depthAttachment.texture && !attachments.Add(desc.depthAttachment, true)) || !attachments.count)
        {
            Report("InvalidArgument: CreateFramebuffer depth or empty attachment set");
            return nullptr;
        }
        // 至此每个 mip 均已界检. 现在才允许公共 FramebufferInfoEx 从原描述移位计算选定尺寸.
        auto result = RefCountPtr<FramebufferImpl>::Create(new (std::nothrow) FramebufferImpl(desc));
        if (!result)
        {
            Report("CreateFramebuffer", VK_ERROR_OUT_OF_HOST_MEMORY);
            return nullptr;
        }
        if (!result->Prepare(attachments))
        {
            return nullptr;
        }
        return result;
    }
}
