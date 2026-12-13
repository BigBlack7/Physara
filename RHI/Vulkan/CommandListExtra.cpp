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
/// @brief 明确拒绝首发设备没有启用的扩展命令, 不探查未支持的调用参数.
/// 扩展阶段, 计数缓冲绘制, resolve 和调试标记共用设备诊断. 这些入口均不向队列提交工作.

namespace Physara::RHI::Vulkan
{

    void Commands::ResolveTexture(Texture *, const TextureSubresourceSet &, Texture *, const TextureSubresourceSet &)
    {
        owner->Unsupported("ResolveTexture");
    }

    void Commands::ClearSamplerFeedbackTexture(SamplerFeedbackTexture *)
    {
        owner->Unsupported("ClearSamplerFeedbackTexture");
    }
    void Commands::DecodeSamplerFeedbackTexture(Buffer *, SamplerFeedbackTexture *, Physara::RHI::Format)
    {
        owner->Unsupported("DecodeSamplerFeedbackTexture");
    }
    void Commands::SetSamplerFeedbackTextureState(SamplerFeedbackTexture *, ResourceStates)
    {
        owner->Unsupported("SetSamplerFeedbackTextureState");
    }

    void Commands::DrawIndexedIndirectCount(uint32_t, uint32_t, uint32_t)
    {
        owner->Unsupported("DrawIndexedIndirectCount");
    }

    void Commands::SetMeshletState(const MeshletState &)
    {
        owner->Unsupported("SetMeshletState");
    }
    void Commands::DispatchMesh(uint32_t, uint32_t, uint32_t)
    {
        owner->Unsupported("DispatchMesh");
    }
    void Commands::DispatchMeshIndirect(uint32_t, uint32_t)
    {
        owner->Unsupported("DispatchMeshIndirect");
    }
    void Commands::DispatchMeshIndirectCount(uint32_t, uint32_t, uint32_t)
    {
        owner->Unsupported("DispatchMeshIndirectCount");
    }
    void Commands::SetRayTracingState(const RT::State &)
    {
        owner->Unsupported("SetRayTracingState");
    }
    void Commands::DispatchRays(const RT::DispatchRaysArguments &)
    {
        owner->Unsupported("DispatchRays");
    }
    void Commands::BuildOpacityMicromap(RT::OpacityMicromap *, const RT::OpacityMicromapDesc &)
    {
        owner->Unsupported("BuildOpacityMicromap");
    }
    void Commands::BuildBottomLevelAccelStruct(RT::AccelStruct *, const RT::GeometryDesc *, size_t,
                                               RT::AccelStructBuildFlags)
    {
        owner->Unsupported("BuildBottomLevelAccelStruct");
    }
    void Commands::CompactBottomLevelAccelStructs()
    {
        owner->Unsupported("CompactBottomLevelAccelStructs");
    }
    void Commands::CopyRaytracingAccelerationStructure(RT::AccelStruct *, RT::AccelStruct *)
    {
        owner->Unsupported("CopyRaytracingAccelerationStructure");
    }
    void Commands::BuildTopLevelAccelStruct(RT::AccelStruct *, const RT::InstanceDesc *, size_t,
                                            RT::AccelStructBuildFlags)
    {
        owner->Unsupported("BuildTopLevelAccelStruct");
    }
    void Commands::ExecuteMultiIndirectClusterOperation(const RT::Cluster::OperationDesc &)
    {
        owner->Unsupported("ExecuteMultiIndirectClusterOperation");
    }
    void Commands::BuildTopLevelAccelStructFromBuffer(RT::AccelStruct *, Physara::RHI::Buffer *, uint64_t, size_t,
                                                      RT::AccelStructBuildFlags)
    {
        owner->Unsupported("BuildTopLevelAccelStructFromBuffer");
    }
    void Commands::ConvertCoopVecMatrices(CoopVec::ConvertMatrixLayoutDesc const *, size_t)
    {
        owner->Unsupported("ConvertCoopVecMatrices");
    }

    void Commands::BeginMarker(const char *)
    {
        owner->Unsupported("BeginMarker");
    }
    void Commands::EndMarker()
    {
        owner->Unsupported("EndMarker");
    }

    void Commands::SetAccelStructState(RT::AccelStruct *, ResourceStates)
    {
        owner->Unsupported("SetAccelStructState");
    }

}
