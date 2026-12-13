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
#pragma once

/// @file
/// @brief 资源设备持有创建时的能力副本, 借用原生设备和诊断. 每个子资源强持有该设备.

#include <atomic>

#include "../Vulkan.hpp"

namespace Physara::RHI::Vulkan
{
    inline constexpr VkImageUsageFlags TransferUsage =
        VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;

    /// @brief 当前公共计算合同的同格式图像集合. Shader 使用的额外能力仍由绑定和 Pipeline 核对.
    [[nodiscard]] inline bool StorageFormat(Format format) noexcept
    {
        return format == Format::R32_FLOAT || format == Format::R32_UINT || format == Format::RGBA8_UNORM ||
               format == Format::RGBA16_FLOAT;
    }

    /// @brief 只按所属逻辑设备解析. 销毁设备和队列提交始终归宿主.
    struct ResourceDispatch
    {
        PFN_vkCreateBuffer createBuffer{};
        PFN_vkDestroyBuffer destroyBuffer{};
        PFN_vkGetBufferMemoryRequirements2 getBufferMemoryRequirements2{};
        PFN_vkBindBufferMemory bindBufferMemory{};
        PFN_vkCreateImage createImage{};
        PFN_vkDestroyImage destroyImage{};
        PFN_vkGetImageMemoryRequirements2 getImageMemoryRequirements2{};
        PFN_vkBindImageMemory bindImageMemory{};
        PFN_vkAllocateMemory allocateMemory{};
        PFN_vkFreeMemory freeMemory{};
        PFN_vkMapMemory mapMemory{};
        PFN_vkUnmapMemory unmapMemory{};
        PFN_vkFlushMappedMemoryRanges flushMappedMemoryRanges{};
        PFN_vkInvalidateMappedMemoryRanges invalidateMappedMemoryRanges{};
        PFN_vkCreateImageView createImageView{};
        PFN_vkDestroyImageView destroyImageView{};
        PFN_vkCreateSampler createSampler{};
        PFN_vkDestroySampler destroySampler{};
    };

    /// @brief 代表一个借入的逻辑设备. 直接入口核对资源归属和原生限制, Validation 可在其上叠加公共检查.
    /// @note 宿主串行推进使用和停机. 只有创建方增加占用, 异线程析构在原生释放后减计数.
    /// 设备不持有子资源表, 资源的强引用覆盖其析构期间需要的分发与额度.
    class ResourceDevice final : public RefCounter<Device>
    {
    public:
        ResourceDevice(const Adapter &source, const CreatedDevice &created, MessageCallback &messages,
                       const ResourceDispatch &entries);

        const Adapter adapter; ///< 复制设备能力供资源检查. 窗口重建使用宿主另行刷新的表.
        const VkDevice device;
        const DeviceRequest enabled; ///< 本次实际启用项, 物理支持项另见 adapter.
        const ResourceDispatch vk;
        std::atomic_uint32_t allocations{};
        std::atomic_uint32_t samplers{};

        /// @brief 原生失败保留 VkResult. 设备失效锁存 Fatal, 只允许资源收拢.
        void Report(const char *operation, VkResult result = VK_SUCCESS) noexcept;
        /// @brief 向同一回调报告未提供的操作, 不改变设备健康状态.
        void Unsupported(const char *operation) const noexcept;
        /// @brief 新工作入口检查. 失效或已停止时报告错误, 成对解除映射和析构仍须收回对象.
        [[nodiscard]] bool Ready() const noexcept;
        /// @brief 普通停止仍要完成已有写映射的维护. 窗口侧确认设备丢失时一并锁存, 后续停止不清除.
        void Stop(VkResult reason) noexcept
        {
            m_Stopped = true;
            m_Lost |= reason == VK_ERROR_DEVICE_LOST;
        }
        [[nodiscard]] bool Lost() const noexcept { return m_Lost; }

        /// @brief 只借出已核对的物理或逻辑设备. 不交付队列或实例的操作权.
        Object GetNativeObject(ObjectType type) override;
        HeapHandle CreateHeap(const HeapDesc &) override;
        bool QueryTopLevelAccelStructPrebuildInfo(const RT::AccelStructDesc &, uint32_t,
                                                  RT::AccelStructPrebuildInfo &) override;
        /// @brief 创建自有图像. 组合用途须一起通过检查, 绑定完成后才返回句柄.
        /// 初态和清除值只保留在描述中, 创建不定义像素内容.
        TextureHandle CreateTexture(const TextureDesc &d) override;
        /// @brief 只查询本设备的自有图像. 异设备对象或借入图像返回空需求并报告原因.
        MemoryRequirements GetTextureMemoryRequirements(Texture *texture) override;
        bool BindTextureMemory(Texture *, Heap *, uint64_t) override;
        TextureHandle CreateHandleForNativeTexture(ObjectType, Object, const TextureDesc &) override;
        StagingTextureHandle CreateStagingTexture(const TextureDesc &, CpuAccessMode) override;
        void *MapStagingTexture(StagingTexture *, const TextureSlice &, CpuAccessMode, size_t *) override;
        void UnmapStagingTexture(StagingTexture *) override;
        void GetTextureTiling(Texture *, uint32_t *, PackedMipDesc *, TileShape *, uint32_t *,
                              SubresourceTiling *) override;
        void UpdateTextureTileMappings(Texture *, const TextureTilesMapping *, uint32_t, CommandQueue) override;
        SamplerFeedbackTextureHandle CreateSamplerFeedbackTexture(Texture *,
                                                                  const SamplerFeedbackTextureDesc &) override;
        SamplerFeedbackTextureHandle CreateSamplerFeedbackForNativeTexture(ObjectType, Object, Texture *) override;
        /// @brief 按角色分配并绑定缓冲. volatile 的多版物理存储不改变描述中的逻辑容量.
        BufferHandle CreateBuffer(const BufferDesc &d) override;
        /// @brief 按声明的 Read 或 Write 方向独占专用主机缓冲. 空指针表示未取得访问权.
        /// @pre 成功后持有缓冲至配对解除, 仅可访问从返回地址起的 byteSize 字节.
        void *MapBuffer(Buffer *buffer, CpuAccessMode cpuAccess) override;
        /// @brief 结束本设备上已交付的映射. 停止新工作后仍可解除, 设备丢失时跳过缓存维护.
        /// @note 写后刷新失败由回调报告. 刷新失败或已丢失设备时, 仍收回指针并封锁存储.
        void UnmapBuffer(Buffer *buffer) override;
        /// @brief 返回原生需求字节及对齐, 包含版本与填充. 空指针或异设备缓冲返回空需求.
        MemoryRequirements GetBufferMemoryRequirements(Buffer *buffer) override;
        bool BindBufferMemory(Buffer *, Heap *, uint64_t) override;
        BufferHandle CreateHandleForNativeBuffer(ObjectType, Object, const BufferDesc &) override;
        ShaderHandle CreateShader(const ShaderDesc &, const void *, size_t) override;
        ShaderHandle CreateShaderSpecialization(Shader *, const ShaderSpecialization *, uint32_t) override;
        ShaderLibraryHandle CreateShaderLibrary(const void *, size_t) override;
        /// @brief 独立创建标准或 LESS 比较采样器. 参数无法准确表达或额度不足时拒绝创建.
        SamplerHandle CreateSampler(const SamplerDesc &d) override;
        InputLayoutHandle CreateInputLayout(const VertexAttributeDesc *, uint32_t, Shader *) override;
        EventQueryHandle CreateEventQuery() override;
        void SetEventQuery(EventQuery *, CommandQueue) override;
        bool PollEventQuery(EventQuery *) override;
        void WaitEventQuery(EventQuery *) override;
        void ResetEventQuery(EventQuery *) override;
        TimerQueryHandle CreateTimerQuery() override;
        bool PollTimerQuery(TimerQuery *) override;
        float GetTimerQueryTime(TimerQuery *) override;
        void ResetTimerQuery(TimerQuery *) override;
        GraphicsAPI GetGraphicsAPI() override;
        /// @brief 为同设备的单层单级附件建立动态渲染视图. 调用期间由传入方持有纹理.
        /// @return 成功后组合对象保活全部附件. 中途失败撤销本次视图和引用, 返回空句柄.
        FramebufferHandle CreateFramebuffer(const FramebufferDesc &desc) override;
        GraphicsPipelineHandle CreateGraphicsPipeline(const GraphicsPipelineDesc &, FramebufferInfo const &) override;
        GraphicsPipelineHandle CreateGraphicsPipeline(const GraphicsPipelineDesc &, Framebuffer *) override;
        ComputePipelineHandle CreateComputePipeline(const ComputePipelineDesc &) override;
        MeshletPipelineHandle CreateMeshletPipeline(const MeshletPipelineDesc &, FramebufferInfo const &) override;
        MeshletPipelineHandle CreateMeshletPipeline(const MeshletPipelineDesc &, Framebuffer *) override;
        RT::PipelineHandle CreateRayTracingPipeline(const RT::PipelineDesc &) override;
        BindingLayoutHandle CreateBindingLayout(const BindingLayoutDesc &) override;
        BindingLayoutHandle CreateBindlessLayout(const BindlessLayoutDesc &) override;
        BindingSetHandle CreateBindingSet(const BindingSetDesc &, BindingLayout *) override;
        DescriptorTableHandle CreateDescriptorTable(BindingLayout *) override;
        void ResizeDescriptorTable(DescriptorTable *, uint32_t, bool) override;
        bool WriteDescriptorTable(DescriptorTable *, const BindingSetItem &) override;
        RT::OpacityMicromapHandle CreateOpacityMicromap(const RT::OpacityMicromapDesc &) override;
        RT::AccelStructHandle CreateAccelStruct(const RT::AccelStructDesc &) override;
        MemoryRequirements GetAccelStructMemoryRequirements(RT::AccelStruct *) override;
        RT::Cluster::OperationSizeInfo GetClusterOperationSizeInfo(const RT::Cluster::OperationParams &) override;
        bool BindAccelStructMemory(RT::AccelStruct *, Heap *, uint64_t) override;
        CommandListHandle CreateCommandList(const CommandListParameters &) override;
        uint64_t ExecuteCommandLists(CommandList *const *, size_t, CommandQueue) override;
        void QueueWaitForCommandList(CommandQueue, CommandQueue, uint64_t) override;
        bool WaitForIdle() override;
        CommandListLifetimeTrackerHandle CreateCommandListLifetimeTracker(CommandQueue) override;
        void RunGarbageCollection() override;
        /// @brief 当前资源设备不公布扩展操作, 返回 false 并保留调用方输出.
        bool QueryFeatureSupport(Feature feature, void *pInfo, size_t infoSize) override;
        /// @brief 返回单样本二维资源各用途的能力位. 创建时须另查实际形状和全部用途的组合.
        /// @note 未支持的组合不置位. 原生探查故障另报首错, 其它已证实的独立用途仍可查询.
        FormatSupport QueryFormatSupport(Format format) override;
        CoopVec::DeviceFeatures QueryCoopVecFeatures() override;
        CoopVec::MatMulFormatSupport QueryCoopVecMatMulFormatSupport(const CoopVec::MatMulFormatCombo &) override;
        CoopVec::TrainingFormatSupport QueryCoopVecTrainingFormatSupport(CoopVec::DataType) override;
        size_t GetCoopVecMatrixSize(CoopVec::DataType, CoopVec::MatrixLayout, int, int) override;
        Object GetNativeQueue(ObjectType, CommandQueue) override;
        MessageCallback *GetMessageCallback() override;
        bool IsAftermathEnabled() override;
        AftermathCrashDumpHelper &GetAftermathCrashDumpHelper() override;

    private:
        MessageCallback &m_Messages;
        bool m_Lost{}; ///< 资源或宿主操作已收到原生设备丢失结果, 供宿主选择失效退出路径.
        bool m_Stopped{}; ///< 宿主已要求停止新工作, 设备仍可能可用.
    };
}
