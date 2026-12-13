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

#include <stdexcept>

/// @file
/// @brief 本阶段只实现资源侧入口. 拒绝未交付操作时不读专用载荷, 不覆写调用方输出, 不发出设备工作.
/// 各组沿用公共 Device 签名. 按操作名同步报告, 句柄和查询值返回空结果, void 操作仅报告.

namespace Physara::RHI::Vulkan
{
    HeapHandle ResourceDevice::CreateHeap(const HeapDesc &)
    {
        Unsupported("CreateHeap");
        return {};
    }

    bool ResourceDevice::QueryTopLevelAccelStructPrebuildInfo(const RT::AccelStructDesc &, uint32_t,
                                                              RT::AccelStructPrebuildInfo &)
    {
        Unsupported("QueryTopLevelAccelStructPrebuildInfo");
        return {};
    }

    bool ResourceDevice::BindTextureMemory(Texture *, Heap *, uint64_t)
    {
        Unsupported("BindTextureMemory");
        return {};
    }

    // 调用方描述不能证明图像属于当前交换链. 窗口借用另由宿主核对取得身份.
    TextureHandle ResourceDevice::CreateHandleForNativeTexture(ObjectType, Object, const TextureDesc &)
    {
        Unsupported("CreateHandleForNativeTexture");
        return {};
    }

    StagingTextureHandle ResourceDevice::CreateStagingTexture(const TextureDesc &, CpuAccessMode)
    {
        Unsupported("CreateStagingTexture");
        return {};
    }

    void *ResourceDevice::MapStagingTexture(StagingTexture *, const TextureSlice &, CpuAccessMode, size_t *)
    {
        Unsupported("MapStagingTexture");
        return nullptr;
    }

    void ResourceDevice::UnmapStagingTexture(StagingTexture *)
    {
        Unsupported("UnmapStagingTexture");
    }

    void ResourceDevice::GetTextureTiling(Texture *, uint32_t *, PackedMipDesc *, TileShape *, uint32_t *,
                                          SubresourceTiling *)
    {
        Unsupported("GetTextureTiling");
    }

    void ResourceDevice::UpdateTextureTileMappings(Texture *, const TextureTilesMapping *, uint32_t, CommandQueue)
    {
        Unsupported("UpdateTextureTileMappings");
    }

    SamplerFeedbackTextureHandle ResourceDevice::CreateSamplerFeedbackTexture(Texture *,
            const SamplerFeedbackTextureDesc &)
    {
        Unsupported("CreateSamplerFeedbackTexture");
        return {};
    }

    SamplerFeedbackTextureHandle ResourceDevice::CreateSamplerFeedbackForNativeTexture(ObjectType, Object, Texture *)
    {
        Unsupported("CreateSamplerFeedbackForNativeTexture");
        return {};
    }

    bool ResourceDevice::BindBufferMemory(Buffer *, Heap *, uint64_t)
    {
        Unsupported("BindBufferMemory");
        return {};
    }

    BufferHandle ResourceDevice::CreateHandleForNativeBuffer(ObjectType, Object, const BufferDesc &)
    {
        Unsupported("CreateHandleForNativeBuffer");
        return {};
    }

    ShaderHandle ResourceDevice::CreateShader(const ShaderDesc &, const void *, size_t)
    {
        Unsupported("CreateShader");
        return {};
    }

    ShaderHandle ResourceDevice::CreateShaderSpecialization(Shader *, const ShaderSpecialization *, uint32_t)
    {
        Unsupported("CreateShaderSpecialization");
        return {};
    }

    ShaderLibraryHandle ResourceDevice::CreateShaderLibrary(const void *, size_t)
    {
        Unsupported("CreateShaderLibrary");
        return {};
    }

    InputLayoutHandle ResourceDevice::CreateInputLayout(const VertexAttributeDesc *, uint32_t, Shader *)
    {
        Unsupported("CreateInputLayout");
        return {};
    }

    EventQueryHandle ResourceDevice::CreateEventQuery()
    {
        Unsupported("CreateEventQuery");
        return {};
    }

    void ResourceDevice::SetEventQuery(EventQuery *, CommandQueue)
    {
        Unsupported("SetEventQuery");
    }

    bool ResourceDevice::PollEventQuery(EventQuery *)
    {
        Unsupported("PollEventQuery");
        return {};
    }

    void ResourceDevice::WaitEventQuery(EventQuery *)
    {
        Unsupported("WaitEventQuery");
    }

    void ResourceDevice::ResetEventQuery(EventQuery *)
    {
        Unsupported("ResetEventQuery");
    }

    TimerQueryHandle ResourceDevice::CreateTimerQuery()
    {
        Unsupported("CreateTimerQuery");
        return {};
    }

    bool ResourceDevice::PollTimerQuery(TimerQuery *)
    {
        Unsupported("PollTimerQuery");
        return {};
    }

    float ResourceDevice::GetTimerQueryTime(TimerQuery *)
    {
        Unsupported("GetTimerQueryTime");
        return {};
    }

    void ResourceDevice::ResetTimerQuery(TimerQuery *)
    {
        Unsupported("ResetTimerQuery");
    }

    GraphicsPipelineHandle ResourceDevice::CreateGraphicsPipeline(const GraphicsPipelineDesc &, FramebufferInfo const &)
    {
        Unsupported("CreateGraphicsPipeline");
        return {};
    }

    GraphicsPipelineHandle ResourceDevice::CreateGraphicsPipeline(const GraphicsPipelineDesc &, Framebuffer *)
    {
        Unsupported("CreateGraphicsPipeline");
        return {};
    }

    ComputePipelineHandle ResourceDevice::CreateComputePipeline(const ComputePipelineDesc &)
    {
        Unsupported("CreateComputePipeline");
        return {};
    }

    MeshletPipelineHandle ResourceDevice::CreateMeshletPipeline(const MeshletPipelineDesc &, FramebufferInfo const &)
    {
        Unsupported("CreateMeshletPipeline");
        return {};
    }

    MeshletPipelineHandle ResourceDevice::CreateMeshletPipeline(const MeshletPipelineDesc &, Framebuffer *)
    {
        Unsupported("CreateMeshletPipeline");
        return {};
    }

    RT::PipelineHandle ResourceDevice::CreateRayTracingPipeline(const RT::PipelineDesc &)
    {
        Unsupported("CreateRayTracingPipeline");
        return {};
    }

    BindingLayoutHandle ResourceDevice::CreateBindingLayout(const BindingLayoutDesc &)
    {
        Unsupported("CreateBindingLayout");
        return {};
    }

    BindingLayoutHandle ResourceDevice::CreateBindlessLayout(const BindlessLayoutDesc &)
    {
        Unsupported("CreateBindlessLayout");
        return {};
    }

    BindingSetHandle ResourceDevice::CreateBindingSet(const BindingSetDesc &, BindingLayout *)
    {
        Unsupported("CreateBindingSet");
        return {};
    }

    DescriptorTableHandle ResourceDevice::CreateDescriptorTable(BindingLayout *)
    {
        Unsupported("CreateDescriptorTable");
        return {};
    }

    void ResourceDevice::ResizeDescriptorTable(DescriptorTable *, uint32_t, bool)
    {
        Unsupported("ResizeDescriptorTable");
    }

    bool ResourceDevice::WriteDescriptorTable(DescriptorTable *, const BindingSetItem &)
    {
        Unsupported("WriteDescriptorTable");
        return {};
    }

    RT::OpacityMicromapHandle ResourceDevice::CreateOpacityMicromap(const RT::OpacityMicromapDesc &)
    {
        Unsupported("CreateOpacityMicromap");
        return {};
    }

    RT::AccelStructHandle ResourceDevice::CreateAccelStruct(const RT::AccelStructDesc &)
    {
        Unsupported("CreateAccelStruct");
        return {};
    }

    MemoryRequirements ResourceDevice::GetAccelStructMemoryRequirements(RT::AccelStruct *)
    {
        Unsupported("GetAccelStructMemoryRequirements");
        return {};
    }

    RT::Cluster::OperationSizeInfo ResourceDevice::GetClusterOperationSizeInfo(const RT::Cluster::OperationParams &)
    {
        Unsupported("GetClusterOperationSizeInfo");
        return {};
    }

    bool ResourceDevice::BindAccelStructMemory(RT::AccelStruct *, Heap *, uint64_t)
    {
        Unsupported("BindAccelStructMemory");
        return {};
    }

    // 宿主可为窗口提交清色命令, 资源设备自身没有公共命令列表或可供等待的提交编号.
    CommandListHandle ResourceDevice::CreateCommandList(const CommandListParameters &)
    {
        Unsupported("CreateCommandList");
        return {};
    }

    uint64_t ResourceDevice::ExecuteCommandLists(CommandList *const *, size_t, CommandQueue)
    {
        Unsupported("ExecuteCommandLists");
        return {};
    }

    void ResourceDevice::QueueWaitForCommandList(CommandQueue, CommandQueue, uint64_t)
    {
        Unsupported("QueueWaitForCommandList");
    }

    bool ResourceDevice::WaitForIdle()
    {
        Unsupported("WaitForIdle");
        return {};
    }

    CommandListLifetimeTrackerHandle ResourceDevice::CreateCommandListLifetimeTracker(CommandQueue)
    {
        Unsupported("CreateCommandListLifetimeTracker");
        return {};
    }

    void ResourceDevice::RunGarbageCollection()
    {
        Unsupported("RunGarbageCollection");
    }

    CoopVec::DeviceFeatures ResourceDevice::QueryCoopVecFeatures()
    {
        Unsupported("QueryCoopVecFeatures");
        return {};
    }

    CoopVec::MatMulFormatSupport ResourceDevice::QueryCoopVecMatMulFormatSupport(const CoopVec::MatMulFormatCombo &)
    {
        Unsupported("QueryCoopVecMatMulFormatSupport");
        return {};
    }

    CoopVec::TrainingFormatSupport ResourceDevice::QueryCoopVecTrainingFormatSupport(CoopVec::DataType)
    {
        Unsupported("QueryCoopVecTrainingFormatSupport");
        return {};
    }

    size_t ResourceDevice::GetCoopVecMatrixSize(CoopVec::DataType, CoopVec::MatrixLayout, int, int)
    {
        Unsupported("GetCoopVecMatrixSize");
        return {};
    }

    Object ResourceDevice::GetNativeQueue(ObjectType, CommandQueue)
    {
        Unsupported("GetNativeQueue");
        return nullptr;
    }

    // 引用返回值没有空结果, 按公共拒绝约定先诊断再抛出逻辑错误.
    AftermathCrashDumpHelper &ResourceDevice::GetAftermathCrashDumpHelper()
    {
        Unsupported("GetAftermathCrashDumpHelper");
        throw std::logic_error("Vulkan crash helper unavailable");
    }
}
