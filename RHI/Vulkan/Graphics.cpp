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
/// @brief 对照当前 VS 和片元输出检查输入与附件, 将固定状态同时交给原生创建和复用判定.
/// 动态渲染只固定格式及样本. 实际附件, 视口和裁剪区由命令提供.

#include <bit>
#include <cmath>

#include "Preparation.hpp"

namespace Physara::RHI::Vulkan
{
    Object GraphicsImpl::GetNativeObject(ObjectType type)
    {
        if (type == ObjectTypes::VK_PipelineLayout)
        {
            return native->layout;
        }
        return type == ObjectTypes::VK_Pipeline ? native->handle : nullptr;
    }

    /// @brief 公共系数的枚举值与 Vulkan 不同. 当前 profile 未启用双源混合.
    static VkBlendFactor Factor(BlendFactor factor)
    {
        switch (factor)
        {
        case BlendFactor::Zero: return VK_BLEND_FACTOR_ZERO;
        case BlendFactor::One: return VK_BLEND_FACTOR_ONE;
        case BlendFactor::SrcColor: return VK_BLEND_FACTOR_SRC_COLOR;
        case BlendFactor::InvSrcColor: return VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR;
        case BlendFactor::DstColor: return VK_BLEND_FACTOR_DST_COLOR;
        case BlendFactor::InvDstColor: return VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR;
        case BlendFactor::SrcAlpha: return VK_BLEND_FACTOR_SRC_ALPHA;
        case BlendFactor::InvSrcAlpha: return VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        case BlendFactor::DstAlpha: return VK_BLEND_FACTOR_DST_ALPHA;
        case BlendFactor::InvDstAlpha: return VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
        case BlendFactor::SrcAlphaSaturate: return VK_BLEND_FACTOR_SRC_ALPHA_SATURATE;
        case BlendFactor::ConstantColor: return VK_BLEND_FACTOR_CONSTANT_COLOR;
        case BlendFactor::InvConstantColor: return VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR;
        default: throw std::invalid_argument("unsupported blend factor");
        }
    }

    /// @brief 两组枚举按相同顺序排列, 公共值从 1 起算.
    static VkBlendOp Operation(BlendOp op)
    {
        Require(op >= BlendOp::Add && op <= BlendOp::Max, "invalid blend operation");
        return static_cast<VkBlendOp>(static_cast<unsigned>(op) - 1);
    }

    /// @brief 专用于一次同步创建的状态存储. input 借用调用方描述持有的布局.
    /// fields 从管线种类开始按检查顺序追加数值字段, 避免把指针和原生结构填充写入复用键.
    struct GraphicsStateInfo
    {
        std::array<VkFormat, MaxRenderTargets> formats{};
        std::array<VkPipelineColorBlendAttachmentState, MaxRenderTargets> attachments{};
        VkPipelineRasterizationStateCreateInfo raster{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
        VkPipelineDepthStencilStateCreateInfo depth{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
        const InputLayoutImpl *input{};
        std::vector<std::uint32_t> fields{VK_PIPELINE_BIND_POINT_GRAPHICS};
    };

    /// @brief 布局可跨程序复用. 顶点入口声明的位置都要有同类数值属性, 布局可含额外属性.
    static void VertexInput(GraphicsStateInfo &state, const ShaderImpl &vs, InputLayout *layout)
    {
        const auto *input = dynamic_cast<InputLayoutImpl *>(layout);
        Require(!layout || (input && input->owner.Get() == vs.owner.Get()), "foreign input layout");
        // 布局把数组属性展开到连续位置, VS 声明可以跳号. 用声明的 location 查表, 不能按遍历次序配对.
        for (const auto &field : vs.Inputs())
        {
            if (!input || field.location >= input->scalars.size())
            {
                throw std::invalid_argument("missing vertex attribute location=" + std::to_string(field.location));
            }
            if (input->scalars[field.location] != field.scalar)
            {
                throw std::invalid_argument("vertex attribute numeric mismatch location=" +
                                            std::to_string(field.location));
            }
        }
        // 数组在输入工厂中已展开为连续位置. 键用属性顺序表达位置, 另存每个流的步长和步进频率.
        state.input = input;
        state.fields.push_back(input ? static_cast<unsigned>(input->attributes.size()) : 0u);
        if (input && !input->attributes.empty())
        {
            for (const auto &item : input->attributes)
            {
                state.fields.insert(state.fields.end(),
                                    {item.binding, static_cast<unsigned>(item.format), item.offset});
            }
            state.fields.push_back(static_cast<unsigned>(input->streams.size()));
            for (const auto &stream : input->streams)
            {
                state.fields.insert(state.fields.end(),
                                    {stream.binding, stream.stride, static_cast<unsigned>(stream.inputRate)});
            }
        }
    }

    /// @brief 只支持当前实心三角形状态. 深度裁剪开关由显式启用的核心 clamp 对应.
    static void Raster(GraphicsStateInfo &state, const GraphicsPipelineDesc &desc, const DeviceRequest &enabled)
    {
        const auto &source = desc.renderState.rasterState;
        Require(desc.primType == PrimitiveType::TriangleList && !desc.patchControlPoints &&
                    !desc.shadingRateState.enabled && !desc.renderState.singlePassStereo.enabled &&
                    !source.antialiasedLineEnable && !source.conservativeRasterEnable &&
                    !source.programmableSamplePositionsEnable && !source.forcedSampleCount && !source.quadFillEnable &&
                    source.fillMode == RasterFillMode::Solid && source.cullMode <= RasterCullMode::None &&
                    !source.multisampleEnable && !desc.renderState.blendState.alphaToCoverageEnable,
                "unsupported raster state or topology");
        Require(source.depthClipEnable || enabled.depthClamp, "depthClamp not enabled");
        Require(std::isfinite(source.slopeScaledDepthBias) && source.depthBiasClamp == 0.f,
                "invalid slope or unsupported bias clamp");
        auto &raster = state.raster;
        // 禁用深度裁剪会要求原生 clamp, 不等同于关闭深度测试. 裁剪矩形另由动态状态提供.
        raster.depthClampEnable = !source.depthClipEnable;
        raster.polygonMode = VK_POLYGON_MODE_FILL;
        raster.cullMode = source.cullMode == RasterCullMode::Back ? VK_CULL_MODE_BACK_BIT :
            source.cullMode == RasterCullMode::Front ? VK_CULL_MODE_FRONT_BIT : VK_CULL_MODE_NONE;
        // 公共绕序以左上目标坐标表示. 负高度视口下 Vulkan 按帧缓冲有向面积判定正面,
        // 两种约定的枚举相反. 模型镜像已由调用方编码在 frontCounterClockwise 中.
        raster.frontFace = source.frontCounterClockwise ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE;
        // 阴影使用纯斜率偏移, 常量已在投影中处理. 两项任一非零均须启用.
        raster.depthBiasEnable = source.depthBias != 0 || source.slopeScaledDepthBias != 0.f;
        raster.depthBiasConstantFactor = static_cast<float>(source.depthBias);
        raster.depthBiasSlopeFactor = source.slopeScaledDepthBias;
        raster.lineWidth = 1.f;
        state.fields.insert(
            state.fields.end(),
            {source.depthClipEnable, source.scissorEnable, static_cast<unsigned>(source.cullMode),
             source.frontCounterClockwise, static_cast<unsigned>(source.depthBias),
             std::bit_cast<unsigned>(source.slopeScaledDepthBias == 0.f ? 0.f : source.slopeScaledDepthBias)});
    }

    /// @brief 只查当前目标需要的附件与混合能力, 不用其它用途的探查结果覆盖首错.
    static void CheckTarget(const ResourceDevice &owner, Format format, bool depth, bool blend)
    {
        const auto usage = depth ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT : VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        const auto result = InspectImage(owner.adapter, {.format = format, .usage = TransferUsage | usage,
            .width = 1, .height = 1, .blend = blend});
        if (const auto *failure = std::get_if<Failure>(&result))
        {
            throw *failure;
        }
    }

    /// @brief 单独核对每个附件的实际用途, 整数输出不能参与颜色混合.
    static void Targets(GraphicsStateInfo &state, ResourceDevice &owner, const RenderState &render,
                        const FramebufferInfo &target, const ShaderImpl *ps)
    {
        const auto count = static_cast<unsigned>(target.colorFormats.size());
        const auto &depth = render.depthStencilState;
        const bool hasDepth = target.depthFormat != Format::UNKNOWN;
        Require(target.sampleCount == 1 && target.sampleQuality == 0 && (count || hasDepth),
                "unsupported sample or empty target");
        Require(!depth.stencilEnable && !depth.dynamicStencilRef && depth.depthFunc >= ComparisonFunc::Never &&
                    depth.depthFunc <= ComparisonFunc::Always && (!depth.depthTestEnable || hasDepth),
                "invalid depth or stencil state");
        if (hasDepth)
        {
            Require(target.depthFormat == Format::D32, "unsupported depth format");
            CheckTarget(owner, target.depthFormat, true, false);
        }
        state.depth.depthTestEnable = depth.depthTestEnable;
        state.depth.depthWriteEnable = depth.depthWriteEnable;
        state.depth.depthCompareOp = static_cast<VkCompareOp>(static_cast<unsigned>(depth.depthFunc) - 1);
        state.fields.insert(state.fields.end(),
                            {count, static_cast<unsigned>(target.depthFormat), target.sampleCount, target.sampleQuality,
                             depth.depthTestEnable, depth.depthWriteEnable, static_cast<unsigned>(depth.depthFunc)});
        // 颜色格式和混合状态都按附件位置索引. 同一管线可以同时写混合颜色和不混合的整数标记.
        for (std::uint32_t i = 0; i < count; ++i)
        {
            const auto format = target.colorFormats[i];
            const auto &b = render.blendState.targets[i];
            CheckTarget(owner, format, false, b.blendEnable);
            Require((!b.blendEnable || GetFormatInfo(format).kind != FormatKind::Integer) &&
                        static_cast<unsigned>(b.colorWriteMask) <= 15, "invalid color format, blend or mask");
            state.formats[i] = ConvertFormat(format);
            state.attachments[i] = {b.blendEnable, Factor(b.srcBlend), Factor(b.destBlend), Operation(b.blendOp),
                Factor(b.srcBlendAlpha), Factor(b.destBlendAlpha), Operation(b.blendOpAlpha),
                static_cast<VkColorComponentFlags>(b.colorWriteMask)};
            state.fields.insert(state.fields.end(), {static_cast<unsigned>(format), b.blendEnable,
                static_cast<unsigned>(b.srcBlend), static_cast<unsigned>(b.destBlend), static_cast<unsigned>(b.blendOp),
                static_cast<unsigned>(b.srcBlendAlpha), static_cast<unsigned>(b.destBlendAlpha),
                static_cast<unsigned>(b.blendOpAlpha), static_cast<unsigned>(b.colorWriteMask)});
        }
        if (ps)
        {
            // Stage 已核对所有声明的位置上限. 这里只按活动输出索引实际附件, 不为未写入的声明补槽.
            for (const auto &output : ps->Outputs())
            {
                if (output.location >= count ||
                    Spirv::FormatNumeric(GetFormatInfo(target.colorFormats[output.location])) != output.scalar)
                {
                    throw std::invalid_argument("fragment output mismatch location=" + std::to_string(output.location));
                }
            }
        }
    }

    /// @brief 所有指针引用本次调用栈或候选强持有的数据, 创建结束后仅保存动态状态需求.
    static void CreateGraphics(NativePipeline &native, const GraphicsStateInfo &state, const FramebufferInfo &target)
    {
        std::array<VkPipelineShaderStageCreateInfo, 2> stages{};
        for (std::size_t i = 0; i < native.key.stages.size(); ++i)
        {
            const auto &shader = *native.key.stages[i];
            stages[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
            stages[i].stage = static_cast<VkShaderStageFlagBits>(shader.desc.shaderType);
            stages[i].module = shader.module;
            stages[i].pName = shader.desc.entryName.c_str();
        }
        VkPipelineVertexInputStateCreateInfo vertex{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        if (state.input)
        {
            vertex.vertexBindingDescriptionCount = static_cast<unsigned>(state.input->streams.size());
            vertex.pVertexBindingDescriptions = state.input->streams.data();
            vertex.vertexAttributeDescriptionCount = static_cast<unsigned>(state.input->attributes.size());
            vertex.pVertexAttributeDescriptions = state.input->attributes.data();
        }
        VkPipelineInputAssemblyStateCreateInfo assembly{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
        assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo viewport{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
        viewport.viewportCount = viewport.scissorCount = 1;
        VkPipelineMultisampleStateCreateInfo samples{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
        samples.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        // 动态渲染通过 pNext 提供附件签名, renderPass 保持空. 这里没有纹理身份和目标尺寸.
        VkPipelineRenderingCreateInfo rendering{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
        rendering.colorAttachmentCount = static_cast<unsigned>(target.colorFormats.size());
        rendering.pColorAttachmentFormats = state.formats.data();
        rendering.depthAttachmentFormat = ConvertFormat(target.depthFormat);
        VkPipelineColorBlendStateCreateInfo blend{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
        blend.attachmentCount = rendering.colorAttachmentCount;
        blend.pAttachments = state.attachments.data();
        // 视口和裁剪区始终动态. 只有声明了常量混合因子时才把第三项加入原生状态表.
        constexpr VkDynamicState states[]{VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR,
                                           VK_DYNAMIC_STATE_BLEND_CONSTANTS};
        VkPipelineDynamicStateCreateInfo dynamic{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
        dynamic.dynamicStateCount = native.blendConstants ? 3u : 2u;
        dynamic.pDynamicStates = states;
        VkGraphicsPipelineCreateInfo info{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, &rendering};
        info.stageCount = static_cast<unsigned>(native.key.stages.size());
        info.pStages = stages.data();
        info.pVertexInputState = &vertex;
        info.pInputAssemblyState = &assembly;
        info.pViewportState = &viewport;
        info.pRasterizationState = &state.raster;
        info.pMultisampleState = &samples;
        info.pDepthStencilState = &state.depth;
        info.pColorBlendState = &blend;
        info.pDynamicState = &dynamic;
        info.layout = native.layout;
        auto &owner = *native.owner;
        CheckNative(owner.vk.createGraphicsPipelines(owner.device, nullptr, 1, &info, nullptr, &native.handle),
                    "vkCreateGraphicsPipelines");
    }

    GraphicsPipelineHandle ResourceDevice::CreateGraphicsPipeline(const GraphicsPipelineDesc &desc,
                                                                 const FramebufferInfo &target)
    {
        return Prepare(*this, "CreateGraphicsPipeline", [&] {
            Require(!desc.HS && !desc.DS && !desc.GS && (desc.PS || target.colorFormats.empty()),
                    "unsupported stages or missing fragment shader");
            auto &vs = Stage(*this, desc.VS.Get(), ShaderType::Vertex);
            auto *ps = desc.PS ? &Stage(*this, desc.PS.Get(), ShaderType::Pixel) : nullptr;
            const std::array stages{&vs, ps};
            // 先检查本次对象和目标, 再查复用键. 另一个等价目标的成功记录不能代替这些检查.
            GraphicsStateInfo state;
            VertexInput(state, vs, desc.inputLayout.Get());
            Raster(state, desc, enabled);
            Targets(state, *this, desc.renderState, target, ps);
            const auto colors = static_cast<unsigned>(target.colorFormats.size());
            auto native = PreparePipeline(*this, desc.bindingLayouts, std::span(stages).first(ps ? 2 : 1),
                                          colors, std::move(state.fields));
            if (!native->handle)
            {
                native->blendConstants = desc.renderState.blendState.UsesConstantColor(colors);
                CreateGraphics(*native, state, target);
                Remember(native);
            }
            // 命中时也返回本次描述和输入引用, 不向调用方暴露首次请求的包装.
            return GraphicsPipelineHandle::Create(new GraphicsImpl(desc, target, std::move(native)));
        });
    }
}
