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
/// @brief 资源设备持有创建时的能力副本, 借用原生设备和诊断. 每个子资源直接或间接持有该设备.
/// 资源, 管线与命令共用一次创建的分发和停机状态, 未交付的操作统一由 Unsupported.cpp 拒绝.

#include <atomic>
#include <memory>
#include <vector>

#include "../Vulkan.hpp"
#include "../GraphicsShaderBindings.hpp"
#include "../GraphicsStatistics.hpp"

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

    /// @brief 只按所属逻辑设备解析. 原生设备由宿主销毁, 命令提交借用同一队列.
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
        PFN_vkCreateShaderModule createShaderModule{};
        PFN_vkDestroyShaderModule destroyShaderModule{};
        PFN_vkGetDescriptorSetLayoutSupport getDescriptorSetLayoutSupport{};
        PFN_vkCreateDescriptorSetLayout createDescriptorSetLayout{};
        PFN_vkDestroyDescriptorSetLayout destroyDescriptorSetLayout{};
        PFN_vkCreateDescriptorPool createDescriptorPool{};
        PFN_vkDestroyDescriptorPool destroyDescriptorPool{};
        PFN_vkAllocateDescriptorSets allocateDescriptorSets{};
        PFN_vkUpdateDescriptorSets updateDescriptorSets{};
        PFN_vkCreatePipelineLayout createPipelineLayout{};
        PFN_vkDestroyPipelineLayout destroyPipelineLayout{};
        PFN_vkCreateGraphicsPipelines createGraphicsPipelines{};
        PFN_vkCreateComputePipelines createComputePipelines{};
        PFN_vkDestroyPipeline destroyPipeline{};
        // 录制与完成观察共用同一设备分发. 查询池和时间戳作为可选组单独准入.
        PFN_vkCreateSemaphore createSemaphore{};
        PFN_vkDestroySemaphore destroySemaphore{};
        PFN_vkGetSemaphoreCounterValue getSemaphoreCounterValue{};
        PFN_vkWaitSemaphores waitSemaphores{};
        PFN_vkQueueSubmit queueSubmit{};
        PFN_vkQueueWaitIdle queueWaitIdle{};
        PFN_vkCreateCommandPool createCommandPool{};
        PFN_vkDestroyCommandPool destroyCommandPool{};
        PFN_vkAllocateCommandBuffers allocateCommandBuffers{};
        PFN_vkBeginCommandBuffer beginCommandBuffer{};
        PFN_vkEndCommandBuffer endCommandBuffer{};
        PFN_vkResetCommandBuffer resetCommandBuffer{};
        PFN_vkCmdPipelineBarrier2 cmdPipelineBarrier2{};
        PFN_vkCmdBeginRendering cmdBeginRendering{};
        PFN_vkCmdEndRendering cmdEndRendering{};
        PFN_vkCmdCopyBuffer cmdCopyBuffer{};
        PFN_vkCmdCopyImage cmdCopyImage{};
        PFN_vkCmdCopyBufferToImage cmdCopyBufferToImage{};
        PFN_vkCmdCopyImageToBuffer cmdCopyImageToBuffer{};
        PFN_vkCmdBlitImage cmdBlitImage{};
        PFN_vkCmdClearColorImage cmdClearColorImage{};
        PFN_vkCmdClearDepthStencilImage cmdClearDepthStencilImage{};
        PFN_vkCmdFillBuffer cmdFillBuffer{};
        PFN_vkCmdUpdateBuffer cmdUpdateBuffer{};
        PFN_vkCmdBindPipeline cmdBindPipeline{};
        PFN_vkCmdBindDescriptorSets cmdBindDescriptorSets{};
        PFN_vkCmdBindVertexBuffers cmdBindVertexBuffers{};
        PFN_vkCmdBindIndexBuffer cmdBindIndexBuffer{};
        PFN_vkCmdSetViewport cmdSetViewport{};
        PFN_vkCmdSetScissor cmdSetScissor{};
        PFN_vkCmdSetBlendConstants cmdSetBlendConstants{};
        PFN_vkCmdPushConstants cmdPushConstants{};
        PFN_vkCmdDraw cmdDraw{};
        PFN_vkCmdDrawIndexed cmdDrawIndexed{};
        PFN_vkCmdDrawIndirect cmdDrawIndirect{};
        PFN_vkCmdDrawIndexedIndirect cmdDrawIndexedIndirect{};
        PFN_vkCmdDispatch cmdDispatch{};
        PFN_vkCmdDispatchIndirect cmdDispatchIndirect{};
        PFN_vkCreateQueryPool createQueryPool{};
        PFN_vkDestroyQueryPool destroyQueryPool{};
        PFN_vkGetQueryPoolResults getQueryPoolResults{};
        PFN_vkCmdResetQueryPool cmdResetQueryPool{};
        PFN_vkCmdWriteTimestamp2 cmdWriteTimestamp2{};
    };

    struct Queue;
    struct NativePipeline;

    /// @brief 代表一个借入的逻辑设备. 直接入口核对资源归属和原生限制, Validation 可在其上叠加公共检查.
    /// @note 宿主串行推进使用和停机. 只有创建方增加占用, 异线程析构在原生释放后减计数.
    /// 设备只弱索引活跃管线, 子对象强引用覆盖其析构期间需要的分发与额度.
    class ResourceDevice final : public RefCounter<Device>, public GraphicsShaderBindingPreparation
    {
    public:
        ResourceDevice(const Adapter &source, const CreatedDevice &created, MessageCallback &messages,
                       const ResourceDispatch &entries);

        ~ResourceDevice() override;
        std::unique_ptr<Queue> queue; ///< 命令完成域, 与窗口信号分离.
        const Adapter adapter; ///< 复制设备能力供资源检查. 窗口重建使用宿主另行刷新的表.
        const VkDevice device;
        const DeviceRequest enabled; ///< 本次实际启用项, 物理支持项另见 adapter.
        const ResourceDispatch vk;
        GraphicsOperationCounts counts{}; ///< 所属线程累计实际录制和创建调用, 包括提交前录入的首用屏障.
        uint64_t uploadHighWater{}; ///< 同时占用的上传块总容量峰值, 单位为字节.
        std::atomic_uint64_t volatileBytes{}; ///< 存活的 volatile 物理版本总字节, 允许在最后释放线程扣减.
        std::atomic_uint32_t allocations{};
        std::atomic_uint32_t samplers{};

        /// @brief 产品候选代与管线工厂共用活动绑定校验, 此入口不创建原生对象.
        /// @return 不匹配时返回首个原因. 空值不证明实际顶点输入, 目标格式或固定状态已通过检查.
        std::optional<std::string> CheckGraphicsShaderBindings(Shader &vertex, Shader &fragment,
            const BindingLayoutVector &layouts) const override;

        /// @brief 仅在串行准备时查询和清理弱索引. 索引满时新对象仍可独立创建.
        std::vector<std::weak_ptr<NativePipeline>> pipelines;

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
        /// @brief 按固定主机方向创建分层传输存储. Map 仅在完整切片可用时更新字节行距.
        StagingTextureHandle CreateStagingTexture(const TextureDesc &, CpuAccessMode) override;
        /// @brief 按创建方向借用一个完整切片. 读回尚未交付或底层分配仍被占用时返回空且不改写行距.
        /// @pre 非空行距输出指针. 成功后保持 staging 引用到配对 Unmap, 按返回行距定位已复制的矩形.
        void *MapStagingTexture(StagingTexture *, const TextureSlice &, CpuAccessMode, size_t *) override;
        /// @brief 结束本次借用, 写入方向须在解除映射并完成必要刷新后才可用于复制.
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
        /// @brief 接收独立 canonical 模块, 返回前完成复制, 指令检查, 反射与原生创建.
        /// @pre 调用期间可读的字节区间, 长度以字节计. 包的程序身份和预期 ABI 由包消费者核对.
        /// @return 失败时报告阶段及原因并返回空句柄. 成功对象不借用传入的字节存储.
        ShaderHandle CreateShader(const ShaderDesc &, const void *, size_t) override;
        ShaderHandle CreateShaderSpecialization(Shader *, const ShaderSpecialization *, uint32_t) override;
        ShaderLibraryHandle CreateShaderLibrary(const void *, size_t) override;
        /// @brief 独立创建标准或 LESS 比较采样器. 参数无法准确表达或额度不足时拒绝创建.
        SamplerHandle CreateSampler(const SamplerDesc &d) override;
        /// @brief 保留原属性及展开后的顶点位置. 可选 VS 只在调用期间借用并核对阶段和归属.
        /// 零属性时允许空指针. 创建管线时再与当前 VS 声明的全部用户输入匹配.
        InputLayoutHandle CreateInputLayout(const VertexAttributeDesc *, uint32_t, Shader *) override;
        /// @brief 事件快照捕获设置时的接受前缀, 不包含随后提交或未关闭的录制.
        EventQueryHandle CreateEventQuery() override;
        /// @brief 非零快照须复位后才能重设. 空快照轮询即满足, 不包含尚未提交的工作.
        void SetEventQuery(EventQuery *, CommandQueue) override;
        bool PollEventQuery(EventQuery *) override;
        /// @brief 只等待设置时捕获的值. 超时经回调报告, 可保留快照继续观察.
        void WaitEventQuery(EventQuery *) override;
        void ResetEventQuery(EventQuery *) override;
        /// @brief 时间戳能力可选. 同一物理录制内成对使用, 直到本代结果已解析才可复位.
        TimerQueryHandle CreateTimerQuery() override;
        /// @brief 非阻塞检查本代完成与两个时间戳的可用性, 成功时缓存秒数.
        bool PollTimerQuery(TimerQuery *) override;
        /// @brief 必要时有限等待. 错误通过回调报告, 返回的零值不能单独用来判断是否就绪.
        float GetTimerQueryTime(TimerQuery *) override;
        void ResetTimerQuery(TimerQuery *) override;
        GraphicsAPI GetGraphicsAPI() override;
        /// @brief 为同设备的单层单级附件建立动态渲染视图. 调用期间由传入方持有纹理.
        /// @return 成功后组合对象保活全部附件. 中途失败撤销本次视图和引用, 返回空句柄.
        FramebufferHandle CreateFramebuffer(const FramebufferDesc &desc) override;
        /// @brief 两种图形入口共用目标兼容检查. 实际帧缓冲只在调用期间借用.
        /// 成功时包装持有本次描述依赖, 仅同设备等价请求可共享原生结果. 失败不替换既有管线.
        GraphicsPipelineHandle CreateGraphicsPipeline(const GraphicsPipelineDesc &, FramebufferInfo const &) override;
        GraphicsPipelineHandle CreateGraphicsPipeline(const GraphicsPipelineDesc &, Framebuffer *) override;
        /// @brief 检查 CS 和静态工作组, 仅在管线和布局全部就绪后交付.
        ComputePipelineHandle CreateComputePipeline(const ComputePipelineDesc &) override;
        MeshletPipelineHandle CreateMeshletPipeline(const MeshletPipelineDesc &, FramebufferInfo const &) override;
        MeshletPipelineHandle CreateMeshletPipeline(const MeshletPipelineDesc &, Framebuffer *) override;
        RT::PipelineHandle CreateRayTracingPipeline(const RT::PipelineDesc &) override;
        /// @brief 从普通逻辑槽建立不可变描述符布局. 顺序集合位置在组装管线时确定.
        /// 单个布局通过后仍须在管线工厂检查所有布局的合计额度和阶段可见性.
        BindingLayoutHandle CreateBindingLayout(const BindingLayoutDesc &) override;
        BindingLayoutHandle CreateBindlessLayout(const BindlessLayoutDesc &) override;
        /// @brief 写入完整独立集合并保活实参, 不隐式转换图像或选定 volatile 版本.
        /// @pre 调用期间持有布局和实参资源. 数组按元素给齐, push 只提交槽和字节数.
        /// @return 失败回收本次取得的池与视图, 返回空句柄, 已发布集合不变.
        BindingSetHandle CreateBindingSet(const BindingSetDesc &, BindingLayout *) override;
        DescriptorTableHandle CreateDescriptorTable(BindingLayout *) override;
        void ResizeDescriptorTable(DescriptorTable *, uint32_t, bool) override;
        bool WriteDescriptorTable(DescriptorTable *, const BindingSetItem &) override;
        RT::OpacityMicromapHandle CreateOpacityMicromap(const RT::OpacityMicromapDesc &) override;
        RT::AccelStructHandle CreateAccelStruct(const RT::AccelStructDesc &) override;
        MemoryRequirements GetAccelStructMemoryRequirements(RT::AccelStruct *) override;
        RT::Cluster::OperationSizeInfo GetClusterOperationSizeInfo(const RT::Cluster::OperationParams &) override;
        bool BindAccelStructMemory(RT::AccelStruct *, Heap *, uint64_t) override;
        /// @brief 串行录制并向同一 Graphics 队列提交. 回收由宿主在设备有效时显式推进.
        CommandListHandle CreateCommandList(const CommandListParameters &) override;
        /// @brief 整批按数组顺序提交, 仅接受本设备已关闭且有效的物理录制. 空批或失败返回零.
        /// @note 调用方采纳票据前须检查本次诊断与持续失效状态. 接受不等于完成.
        uint64_t ExecuteCommandLists(CommandList *const *, size_t, CommandQueue) override;
        /// @brief 只接受本设备同一 Graphics 队列已接受的非零前序值, 不阻塞 CPU.
        void QueueWaitForCommandList(CommandQueue, CommandQueue, uint64_t) override;
        /// @brief 对最后已接受的 RHI 值做有限等待, 不证明窗口提交或呈现退休.
        bool WaitForIdle() override;
        CommandListLifetimeTrackerHandle CreateCommandListLifetimeTracker(CommandQueue) override;
        /// @brief 正常按时间线前缀回收. 设备丢失时只收拢引用, 不发布正常完成.
        void RunGarbageCollection() override;
        /// @brief 仅支持普通常量子范围查询. 未支持项返回 false 并保留调用方输出.
        bool QueryFeatureSupport(Feature feature, void *pInfo, size_t infoSize) override;
        /// @brief 独立报告顶点和单样本二维图像能力. 创建时须另查实际形状和全部用途的组合.
        /// @note 未支持的组合不置位. 原生探查故障另报首错, 其它已证实的独立用途仍可查询.
        FormatSupport QueryFormatSupport(Format format) override;
        CoopVec::DeviceFeatures QueryCoopVecFeatures() override;
        CoopVec::MatMulFormatSupport QueryCoopVecMatMulFormatSupport(const CoopVec::MatMulFormatCombo &) override;
        CoopVec::TrainingFormatSupport QueryCoopVecTrainingFormatSupport(CoopVec::DataType) override;
        size_t GetCoopVecMatrixSize(CoopVec::DataType, CoopVec::MatrixLayout, int, int) override;
        /// @brief 借用本设备的 Graphics 队列, 操作仍须服从装配线程的串行提交协议.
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
