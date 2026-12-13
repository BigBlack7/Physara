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
#include "Device.hpp"

#include <cstdio>
#include <new>

#include "Dispatch.hpp"
#include "Queue.hpp"
#include "Window.hpp"

/// @file
/// @brief 核对借来的设备记录, 解析资源, 管线和命令入口. 查询只公布已实现的用途.

namespace Physara::RHI::Vulkan
{
    Result<DeviceHandle> CreateResourceDevice(const Adapter &adapter, const CreatedDevice &created,
                                              MessageCallback *messages)
    {
        // 先对照设备创建记录再用句柄查入口. 离屏请求即使曾查询过窗口也不依赖 surface.
        if (!messages || !created.MatchesCreation() || !adapter.physical ||
            created.enabled.physical != adapter.physical ||
            (created.enabled.surface && created.enabled.surface != adapter.window.surface))
        {
            return Failure{"ResourceDevice.environment"};
        }
        if (!adapter.getDeviceProcAddr || !adapter.formatProperties || !adapter.imageProperties ||
            !adapter.maxTimelineDifference || created.enabled.family >= adapter.families.size() ||
            !adapter.maxBufferSize || !adapter.maxAllocationSize || !adapter.memory.memoryTypeCount ||
            adapter.memory.memoryTypeCount > VK_MAX_MEMORY_TYPES)
        {
            return Failure{"ResourceDevice.adapter"};
        }
        // 即使当前首份分配恰好是 coherent, 后续资源也可能选到需要显式维护的类型.
        Issue missing;
        const auto load = ResolveWith(adapter.getDeviceProcAddr, created.device, missing);
        ResourceDispatch entries;
        load(entries.createBuffer, "vkCreateBuffer");
        load(entries.destroyBuffer, "vkDestroyBuffer");
        load(entries.getBufferMemoryRequirements2, "vkGetBufferMemoryRequirements2");
        load(entries.bindBufferMemory, "vkBindBufferMemory");
        load(entries.createImage, "vkCreateImage");
        load(entries.destroyImage, "vkDestroyImage");
        load(entries.getImageMemoryRequirements2, "vkGetImageMemoryRequirements2");
        load(entries.bindImageMemory, "vkBindImageMemory");
        load(entries.allocateMemory, "vkAllocateMemory");
        load(entries.freeMemory, "vkFreeMemory");
        load(entries.mapMemory, "vkMapMemory");
        load(entries.unmapMemory, "vkUnmapMemory");
        load(entries.flushMappedMemoryRanges, "vkFlushMappedMemoryRanges");
        load(entries.invalidateMappedMemoryRanges, "vkInvalidateMappedMemoryRanges");
        load(entries.createImageView, "vkCreateImageView");
        load(entries.destroyImageView, "vkDestroyImageView");
        load(entries.createSampler, "vkCreateSampler");
        load(entries.destroySampler, "vkDestroySampler");
        // 资源设备同时交付管线准备能力. 创建和释放入口成组取得, 描述符集合随独占池一起回收.
        load(entries.createShaderModule, "vkCreateShaderModule");
        load(entries.destroyShaderModule, "vkDestroyShaderModule");
        load(entries.getDescriptorSetLayoutSupport, "vkGetDescriptorSetLayoutSupport");
        load(entries.createDescriptorSetLayout, "vkCreateDescriptorSetLayout");
        load(entries.destroyDescriptorSetLayout, "vkDestroyDescriptorSetLayout");
        load(entries.createDescriptorPool, "vkCreateDescriptorPool");
        load(entries.destroyDescriptorPool, "vkDestroyDescriptorPool");
        load(entries.allocateDescriptorSets, "vkAllocateDescriptorSets");
        load(entries.updateDescriptorSets, "vkUpdateDescriptorSets");
        load(entries.createPipelineLayout, "vkCreatePipelineLayout");
        load(entries.destroyPipelineLayout, "vkDestroyPipelineLayout");
        load(entries.createGraphicsPipelines, "vkCreateGraphicsPipelines");
        load(entries.createComputePipelines, "vkCreateComputePipelines");
        load(entries.destroyPipeline, "vkDestroyPipeline");
        // 命令与时间线是同一组必需入口. 即使宿主已有窗口时间线, 这里仍要创建独立的完成域.
        load(entries.createSemaphore, "vkCreateSemaphore");
        load(entries.destroySemaphore, "vkDestroySemaphore");
        load(entries.getSemaphoreCounterValue, "vkGetSemaphoreCounterValue");
        load(entries.waitSemaphores, "vkWaitSemaphores");
        load(entries.queueSubmit, "vkQueueSubmit");
        load(entries.queueWaitIdle, "vkQueueWaitIdle");
        load(entries.createCommandPool, "vkCreateCommandPool");
        load(entries.destroyCommandPool, "vkDestroyCommandPool");
        load(entries.allocateCommandBuffers, "vkAllocateCommandBuffers");
        load(entries.beginCommandBuffer, "vkBeginCommandBuffer");
        load(entries.endCommandBuffer, "vkEndCommandBuffer");
        load(entries.resetCommandBuffer, "vkResetCommandBuffer");
        load(entries.cmdPipelineBarrier2, "vkCmdPipelineBarrier2");
        load(entries.cmdBeginRendering, "vkCmdBeginRendering");
        load(entries.cmdEndRendering, "vkCmdEndRendering");
        load(entries.cmdCopyBuffer, "vkCmdCopyBuffer");
        load(entries.cmdCopyImage, "vkCmdCopyImage");
        load(entries.cmdCopyBufferToImage, "vkCmdCopyBufferToImage");
        load(entries.cmdCopyImageToBuffer, "vkCmdCopyImageToBuffer");
        load(entries.cmdBlitImage, "vkCmdBlitImage");
        load(entries.cmdClearColorImage, "vkCmdClearColorImage");
        load(entries.cmdClearDepthStencilImage, "vkCmdClearDepthStencilImage");
        load(entries.cmdFillBuffer, "vkCmdFillBuffer");
        load(entries.cmdUpdateBuffer, "vkCmdUpdateBuffer");
        load(entries.cmdBindPipeline, "vkCmdBindPipeline");
        load(entries.cmdBindDescriptorSets, "vkCmdBindDescriptorSets");
        load(entries.cmdBindVertexBuffers, "vkCmdBindVertexBuffers");
        load(entries.cmdBindIndexBuffer, "vkCmdBindIndexBuffer");
        load(entries.cmdSetViewport, "vkCmdSetViewport");
        load(entries.cmdSetScissor, "vkCmdSetScissor");
        load(entries.cmdSetBlendConstants, "vkCmdSetBlendConstants");
        load(entries.cmdPushConstants, "vkCmdPushConstants");
        load(entries.cmdDraw, "vkCmdDraw");
        load(entries.cmdDrawIndexed, "vkCmdDrawIndexed");
        load(entries.cmdDrawIndirect, "vkCmdDrawIndirect");
        load(entries.cmdDrawIndexedIndirect, "vkCmdDrawIndexedIndirect");
        load(entries.cmdDispatch, "vkCmdDispatch");
        load(entries.cmdDispatchIndirect, "vkCmdDispatchIndirect");
        // 计时组只在入口齐备且所选队列支持时间戳时可用, 不阻塞基础提交.
        Issue optional;
        const auto timer = ResolveWith(adapter.getDeviceProcAddr, created.device, optional);
        timer(entries.createQueryPool, "vkCreateQueryPool");
        timer(entries.destroyQueryPool, "vkDestroyQueryPool");
        timer(entries.getQueryPoolResults, "vkGetQueryPoolResults");
        timer(entries.cmdResetQueryPool, "vkCmdResetQueryPool");
        timer(entries.cmdWriteTimestamp2, "vkCmdWriteTimestamp2");
        if (optional)
        {
            entries.cmdWriteTimestamp2 = nullptr;
        }
        if (missing)
        {
            return *missing;
        }
        try
        {
            // 只交付分发完整的设备. 快照复制失败时没有接管过宿主的原生句柄.
            auto owner = std::make_unique<ResourceDevice>(adapter, created, *messages, entries);
            owner->queue = std::make_unique<Queue>(*owner, created.queue);
            // 在装配线程固定队列所有者. Initialize 失败时局部设备回收已取得的 RHI 对象.
            if (auto issue = owner->queue->Initialize())
            {
                return *issue;
            }
            return DeviceHandle::Create(owner.release());
        }
        catch (const std::bad_alloc &)
        {
            return Failure{"ResourceDevice.storage", VK_ERROR_OUT_OF_HOST_MEMORY};
        }
    }

    ResourceDevice::ResourceDevice(const Adapter &source, const CreatedDevice &created, MessageCallback &messages,
                                   const ResourceDispatch &entries)
        : adapter(source), device(created.device), enabled(created.enabled), vk(entries), m_Messages(messages)
    {
    }

    ResourceDevice::~ResourceDevice() = default;

    void ResourceDevice::Report(const char *operation, VkResult result) noexcept
    {
        // 回调只在调用期间借用栈上文本. 先记住失效事实, 普通错误不能清除已发生的设备丢失.
        const bool lost = result == VK_ERROR_DEVICE_LOST;
        m_Lost |= lost;
        char text[640];
        if (result != VK_SUCCESS)
        {
            std::snprintf(text, sizeof(text), "Vulkan %s (VkResult %d)", operation, static_cast<int>(result));
        }
        else
        {
            std::snprintf(text, sizeof(text), "Vulkan %s", operation);
        }
        m_Messages.Message(lost ? MessageSeverity::Fatal : MessageSeverity::Error, text);
    }

    void ResourceDevice::Unsupported(const char *operation) const noexcept
    {
        char text[160];
        std::snprintf(text, sizeof(text), "Unsupported: Vulkan %s", operation);
        m_Messages.Message(MessageSeverity::Error, text);
    }

    bool ResourceDevice::Ready() const noexcept
    {
        if (m_Lost || m_Stopped)
        {
            m_Messages.Message(MessageSeverity::Error, "Vulkan resource device stopped");
        }
        return !m_Lost && !m_Stopped;
    }

    Object ResourceDevice::GetNativeObject(ObjectType type)
    {
        if (type == ObjectTypes::VK_PhysicalDevice)
        {
            return adapter.physical;
        }
        return type == ObjectTypes::VK_Device ? device : nullptr;
    }

    GraphicsAPI ResourceDevice::GetGraphicsAPI()
    {
        return GraphicsAPI::VULKAN;
    }

    void StopResources(Device &owner, VkResult reason) noexcept
    {
        static_cast<ResourceDevice &>(owner).Stop(reason);
    }

    bool ResourcesLost(const Device &owner) noexcept
    {
        return static_cast<const ResourceDevice &>(owner).Lost();
    }

    MessageCallback *ResourceDevice::GetMessageCallback()
    {
        return &m_Messages;
    }

    bool ResourceDevice::IsAftermathEnabled()
    {
        return false;
    }

    bool ResourceDevice::QueryFeatureSupport(Feature feature, void *, size_t)
    {
        // 只有普通常量子区间已经接入原生描述符. 没有独立的 Compute 或 Copy 队列.
        // 本查询描述公开可选特性, Graphics 队列上的计算执行不依赖独立计算队列能力.
        return feature == Feature::ConstantBufferRanges && Ready();
    }

    FormatSupport ResourceDevice::QueryFormatSupport(Format format)
    {
        if (!Ready() || ConvertFormat(format) == VK_FORMAT_UNDEFINED)
        {
            return FormatSupport::None;
        }
        // 公共查询以单样本二维为基准. 每项都需满足实际存储的传输条件, 组合由创建入口再核对.
        bool reported = false;
        const auto supports = [&](VkImageUsageFlags usage, bool blend = false, bool linear = false)
        {
            const auto result = InspectImage(adapter, {.format = format, .usage = TransferUsage | usage,
                .width = 1, .height = 1, .blend = blend, .linear = linear});
            if (const auto *failure = std::get_if<Failure>(&result))
            {
                // 能力位不足或组合不支持是正常探查结果. 原生查询故障只报告首次, 仍保留其它已证实用途.
                if (!reported && failure->result != VK_SUCCESS && failure->result != VK_ERROR_FORMAT_NOT_SUPPORTED)
                {
                    Report(failure->operation, failure->result);
                    reported = true;
                }
                return false;
            }
            return true;
        };
        // 顶点读取与最优图像布局无关. 即使二维存储不可用也保留已证实的流格式能力.
        VkFormatProperties2 properties{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2};
        adapter.formatProperties(adapter.physical, ConvertFormat(format), &properties);
        const auto &info = GetFormatInfo(format);
        auto flags = info.kind != FormatKind::DepthStencil &&
                     (properties.formatProperties.bufferFeatures & VK_FORMAT_FEATURE_VERTEX_BUFFER_BIT)
                         ? FormatSupport::VertexBuffer : FormatSupport::None;
        if (!supports(0))
        {
            return flags;
        }
        flags = flags | FormatSupport::Texture;
        // 逐 texel 读取不要求线性过滤. 深度只读与采样共用一张图像时还须验证两种用途的交集.
        if (supports(VK_IMAGE_USAGE_SAMPLED_BIT))
        {
            flags = flags | FormatSupport::ShaderLoad;
            if (supports(VK_IMAGE_USAGE_SAMPLED_BIT, false, true))
            {
                flags = flags | FormatSupport::ShaderSample;
            }
        }
        if (format == Format::D32)
        {
            if (supports(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT))
            {
                flags = flags | FormatSupport::DepthStencil;
                if (supports(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT))
                {
                    flags = flags | FormatSupport::ReadOnlyDepthSampling;
                }
            }
            return flags;
        }
        if (supports(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT))
        {
            flags = flags | FormatSupport::RenderTarget;
            if (supports(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, true))
            {
                flags = flags | FormatSupport::Blendable;
            }
        }
        if (StorageFormat(format) && supports(VK_IMAGE_USAGE_STORAGE_BIT))
        {
            flags = flags | FormatSupport::ShaderUavLoad | FormatSupport::ShaderUavStore;
        }
        return flags;
    }
}
