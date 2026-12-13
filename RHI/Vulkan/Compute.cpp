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
#include "Pipeline.hpp"

/// @file
/// @brief 用单个 CS 的固定工作组与绑定布局准备计算管线, 与图形管线共用接口检查和弱索引.
/// 原生创建不需要帧缓冲. 实际调度规模留给命令入口.

#include "Preparation.hpp"

namespace Physara::RHI::Vulkan
{
    Object ComputeImpl::GetNativeObject(ObjectType type)
    {
        if (type == ObjectTypes::VK_PipelineLayout)
        {
            return native->layout;
        }
        return type == ObjectTypes::VK_Pipeline ? native->handle : nullptr;
    }

    ComputePipelineHandle ResourceDevice::CreateComputePipeline(const ComputePipelineDesc &desc)
    {
        return Prepare(*this, "CreateComputePipeline", [&] {
            auto &shader = Stage(*this, desc.CS.Get(), ShaderType::Compute);
            // 单组只用于分离编译期 local size 检查, 不代表调用方的实际调度.
            if (auto issue = CheckDispatch(adapter.properties.limits, shader.LocalSize(), {1, 1, 1}))
            {
                throw *issue;
            }
            // 共享内存按整个工作组计字节, 与组内调用数是独立限制. 在缓存查找及原生创建前拒绝超限.
            const auto limit = adapter.properties.limits.maxComputeSharedMemorySize;
            if (shader.WorkgroupBytes() > limit)
            {
                throw Failure{"maxComputeSharedMemorySize", VK_SUCCESS, shader.WorkgroupBytes(), limit,
                              ShaderType::Compute};
            }
            // 以独立种类和零颜色附件进入共用规划. 即使缓存命中, 包装仍保留本次 CS 和布局.
            const std::array stages{&shader};
            auto native = PreparePipeline(*this, desc.bindingLayouts, stages, 0, {VK_PIPELINE_BIND_POINT_COMPUTE});
            if (!native->handle)
            {
                VkComputePipelineCreateInfo info{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
                info.layout = native->layout;
                info.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
                info.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
                info.stage.module = shader.module;
                info.stage.pName = shader.desc.entryName.c_str();
                CheckNative(vk.createComputePipelines(device, nullptr, 1, &info, nullptr, &native->handle),
                            "vkCreateComputePipelines");
                // 仅登记完整管线. 原生创建失败时, 局部候选同时收回此次取得的布局.
                Remember(native);
            }
            return ComputePipelineHandle::Create(new ComputeImpl(desc, std::move(native)));
        });
    }
}
