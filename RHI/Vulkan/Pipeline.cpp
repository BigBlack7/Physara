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
/// @brief 按逻辑位置合并阶段接口, 核对布局占用并在同一设备内查找可复用的原生管线.
/// 管线创建时尚无实际集合. CheckBindings 在两者可见时核对有效范围, 视图与跨集合采样对.

#include <algorithm>
#include <map>
#include <string_view>

#include "Buffer.hpp"
#include "Preparation.hpp"

namespace Physara::RHI::Vulkan
{
    /// @brief 普通布局兼容性按位置比较, 不依赖调用方填充条目的次序.
    static bool SameLayout(const BindingLayoutDesc &a, const BindingLayoutDesc &b)
    {
        return a.visibility == b.visibility && a.registerSpace == b.registerSpace &&
            a.registerSpaceIsDescriptorSet == b.registerSpaceIsDescriptorSet &&
            std::ranges::is_permutation(a.bindings, b.bindings);
    }

    /// @brief 活动位置可接受动态 UBO. 只读存储块也可声明在有明确写授权的 u 槽.
    static bool Matches(const Spirv::ShaderResource &resource, const BindingLayoutItem &item)
    {
        if (item.type == ResourceType::PushConstants)
        {
            return resource.type == item.type && item.size == resource.extent;
        }
        if (resource.key.binding != BindingNumber(item.type, item.slot))
        {
            return false;
        }
        return resource.type == item.type ||
            (resource.type == ResourceType::ConstantBuffer && item.type == ResourceType::VolatileConstantBuffer) ||
            (resource.type == ResourceType::StructuredBuffer_SRV && item.type == ResourceType::StructuredBuffer_UAV);
    }

    /// @brief 单个模块可独立有效, 组合后同一位置必须具有一致的数值布局和图像解释.
    static bool SameResource(const Spirv::ShaderResource &a, const Spirv::ShaderResource &b)
    {
        return a.type == b.type && a.layout == b.layout && a.extent == b.extent &&
            a.recordStride == b.recordStride && a.dimension == b.dimension && a.sampledScalar == b.sampledScalar &&
            a.imageFormat == b.imageFormat && a.access == b.access;
    }

    /// @brief 核对单个阶段的活动需求. 布局占用按整个集合另计, 不用活动资源数代替.
    static void CheckResources(const ResourceDevice &device, const ShaderImpl &stage, const PipelineInterface &plan,
                               const BindingLayoutVector &layouts, const std::optional<LayoutLocation> &push,
                               std::map<Spirv::ShaderBindingKey, const Spirv::ShaderResource *> &used)
    {
        const auto visibility = stage.desc.shaderType;
        const auto &limits = device.adapter.properties.limits;
        // 片元阶段另有存储资源与颜色输出的合计上限. 这里只计活动接口, 不以完整布局的占用代替.
        std::uint64_t outputs = stage.Outputs().size();
        for (const auto &r : stage.Resources())
        {
            const auto key = r.key;
            auto [prior, inserted] = used.emplace(key, &r);
            const bool conflict = !inserted && !SameResource(*prior->second, r);
            if (r.type == ResourceType::PushConstants)
            {
                // push 的反射键只是跨阶段合并标记. 诊断只展示实际声明的布局和逻辑槽.
                if (!push)
                {
                    throw Failure{"layout.missingPush", VK_SUCCESS, 0, 0, visibility};
                }
                if (conflict || r.extent != plan.push.size)
                {
                    throw Failure{conflict ? "layout.pushInterface" : "layout.pushExtent", VK_SUCCESS,
                                  0, 0, visibility, push};
                }
                if (!(plan.push.stageFlags & static_cast<VkShaderStageFlags>(visibility)))
                {
                    throw Failure{"layout.pushVisibility", VK_SUCCESS, 0, 0, visibility, push};
                }
                continue;
            }
            if (conflict)
            {
                RejectBinding("cross-stage resource mismatch", key.set, key.binding, visibility);
            }
            if (key.set >= plan.count || plan.indices[key.set] < 0)
            {
                RejectBinding("missing descriptor set", key.set, key.binding, visibility);
            }
            const auto &layout = *layouts[plan.indices[key.set]]->GetDesc();
            if (!(layout.visibility & visibility))
            {
                RejectBinding("descriptor visibility mismatch", key.set, key.binding, visibility);
            }
            if (!std::ranges::any_of(layout.bindings, [&](auto &item) { return Matches(r, item); }))
            {
                RejectBinding("descriptor type or binding mismatch", key.set, key.binding, visibility);
            }
            if ((r.type == ResourceType::ConstantBuffer && r.extent > limits.maxUniformBufferRange) ||
                (r.recordStride && r.extent > limits.maxStorageBufferRange))
            {
                RejectBinding("shader block exceeds device range", key.set, key.binding, visibility);
            }
            if (r.recordStride || r.type == ResourceType::Texture_UAV)
            {
                ++outputs;
            }
        }
        if (visibility == ShaderType::Pixel && outputs > limits.maxFragmentCombinedOutputResources)
        {
            throw Failure{"maxFragmentCombinedOutputResources", VK_SUCCESS, outputs,
                          limits.maxFragmentCombinedOutputResources, visibility};
        }
    }

    /// @brief 生成显式与顺序布局的统一位置表. 空洞以 -1 表达, 保留调用方下标.
    static PipelineInterface Plan(const ResourceDevice &device, const BindingLayoutVector &layouts,
                                  std::span<ShaderImpl *const> stages, std::uint32_t colors)
    {
        std::vector<BindingLayoutDesc> sources;
        for (const auto &layout : layouts)
        {
            const auto *own = dynamic_cast<LayoutImpl *>(layout.Get());
            Require(own && own->owner.Get() == &device, "missing or foreign pipeline layout");
            sources.push_back(own->desc);
        }
        if (auto issue = CheckLayout(device.adapter.properties.limits, sources, colors))
        {
            throw *issue;
        }
        // CheckLayout 已检查位置上限, 唯一性和全管线的 push 数量. 通过后才能以 set 直接索引.
        PipelineInterface plan;
        // 原生范围只含阶段和字节区间. 规划期间另记逻辑位置, 以便区分声明缺失, 大小或可见性冲突.
        std::optional<LayoutLocation> push;
        plan.indices.fill(-1);
        for (std::uint32_t i = 0; i < sources.size(); ++i)
        {
            const auto &desc = sources[i];
            const auto set = desc.registerSpaceIsDescriptorSet ? desc.registerSpace : i;
            plan.indices[set] = static_cast<int>(i);
            plan.count = (std::max)(plan.count, set + 1);
            for (const auto &item : desc.bindings)
            {
                if (item.type == ResourceType::PushConstants)
                {
                    push = LayoutLocation{i, set, item.slot};
                    plan.push = {static_cast<VkShaderStageFlags>(desc.visibility), 0, item.size};
                }
            }
        }
        // 以首个使用该位置的阶段为比较基准. 指针只借用本次调用持有的模块, 不随计划返回.
        std::map<Spirv::ShaderBindingKey, const Spirv::ShaderResource *> used;
        for (const auto *stage : stages)
        {
            CheckResources(device, *stage, plan, layouts, push, used);
        }
        if (stages.size() == 2)
        {
            // Vulkan 的跨阶段集合包括入口列出但函数体未读取的片元输入. 两个入口都在此核对.
            for (const auto &input : stages[1]->Inputs())
            {
                if (std::ranges::find(stages[0]->Outputs(), input) == stages[0]->Outputs().end())
                {
                    throw std::invalid_argument("vertex/fragment IO mismatch location=" +
                                                std::to_string(input.location));
                }
            }
        }
        return plan;
    }

    std::optional<std::string> ResourceDevice::CheckGraphicsShaderBindings(
        Shader &vertex, Shader &fragment, const BindingLayoutVector &layouts) const
    {
        if (!Ready())
        {
            return "Vulkan device stopped";
        }
        try
        {
            const std::array stages{&Stage(*this, &vertex, ShaderType::Vertex),
                                    &Stage(*this, &fragment, ShaderType::Pixel)};
            // Stage 已核对声明的位置上限. 这里只用活动输出估算所需附件数, 工厂另查实际附件.
            const auto &outputs = stages[1]->Outputs();
            const auto count = outputs.empty() ? 0u : outputs.back().location + 1;
            (void)Plan(*this, layouts, stages, count);
            return {};
        }
        catch (const Failure &error)
        {
            return DescribeFailure(error).data();
        }
        catch (const std::exception &error)
        {
            return error.what();
        }
    }

    /// @brief 定位活动资源的首元素. 当前 canonical 模块只接受非数组描述符, 数组布局允许额外元素.
    static const BoundItem &Lookup(const PipelineInterface &plan, std::span<BindingSet *const> sets,
                                   Spirv::ShaderBindingKey key)
    {
        if (key.set >= plan.count || plan.indices[key.set] < 0)
        {
            RejectBinding("unknown active set", key.set, key.binding);
        }
        const auto &set = *static_cast<SetImpl *>(sets[plan.indices[key.set]]);
        const auto item = std::ranges::find(set.items, key.binding, &BoundItem::binding);
        if (item == set.items.end())
        {
            RejectBinding("missing active descriptor", key.set, key.binding);
        }
        return *item;
    }

    /// @brief 比对只有同时给出集合和管线时才能确定的有效字节及视图类型.
    static void MatchItem(const BoundItem &item, const Spirv::ShaderResource &r)
    {
        if (r.extent && (item.buffer.range < r.extent ||
            (r.recordStride && static_cast<BufferImpl *>(item.resource.Get())->desc.structStride != r.recordStride)))
        {
            RejectBinding("incompatible buffer extent or stride", r.key.set, r.key.binding);
        }
        if (r.dimension != TextureDimension::Unknown &&
            (item.view.dimension != r.dimension ||
             (r.type == ResourceType::Texture_UAV ? item.view.format != r.imageFormat :
               Spirv::FormatNumeric(GetFormatInfo(item.view.format)) != r.sampledScalar)))
        {
            RejectBinding("incompatible image dimension or format", r.key.set, r.key.binding);
        }
    }

    std::optional<std::string> NativePipeline::CheckBindings(std::span<BindingSet *const> sets) const
    {
        if (sets.size() != layouts.size())
        {
            return "binding set count mismatch";
        }
        // 先检查所有集合, 包括没有活动资源的集合. 通过后 Lookup 才能按原生位置取具体实现.
        for (std::size_t i = 0; i < sets.size(); ++i)
        {
            const auto *set = dynamic_cast<SetImpl *>(sets[i]);
            if (!set || set->layout->owner.Get() != owner.Get() ||
                !SameLayout(set->layout->desc, *layouts[i]->GetDesc()))
            {
                return "incompatible set at layout index=" + std::to_string(i);
            }
        }
        try
        {
            for (const auto &stage : key.stages)
            {
                for (const auto &resource : stage->Resources())
                {
                    if (resource.type != ResourceType::PushConstants)
                    {
                        MatchItem(Lookup(plan, sets, resource.key), resource);
                    }
                }
                // 图像和采样器可能分属两个 set. 过滤能力由实参视图的格式决定, 纯 texel 读取没有采样器.
                for (const auto &pair : stage->Pairs())
                {
                    if (pair.dummy)
                    {
                        continue;
                    }
                    const auto &image = Lookup(plan, sets, pair.texture);
                    const auto &sampler = Lookup(plan, sets, pair.sampler);
                    const auto &desc = static_cast<Sampler *>(sampler.resource.Get())->GetDesc();
                    if (desc.reductionType != SamplerReductionType::Standard)
                    {
                        RejectBinding("non-comparison sampling required", pair.sampler.set, pair.sampler.binding);
                    }
                    if (desc.minFilter || desc.magFilter || desc.mipFilter)
                    {
                        VkFormatProperties2 props{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2};
                        owner->adapter.formatProperties(owner->adapter.physical, ConvertFormat(image.view.format),
                                                        &props);
                        if (!(props.formatProperties.optimalTilingFeatures &
                              VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT))
                        {
                            RejectBinding("linear filter unavailable", pair.texture.set, pair.texture.binding);
                        }
                    }
                }
            }
            return {};
        }
        catch (const std::invalid_argument &error)
        {
            return error.what();
        }
    }

    bool PipelineKey::operator==(const PipelineKey &other) const
    {
        if (hash != other.hash || fields != other.fields || stages.size() != other.stages.size())
        {
            return false;
        }
        // 每个模块只有一个 main 入口, 相同模块字节唯一决定活动接口及入口.
        for (std::size_t i = 0; i < stages.size(); ++i)
        {
            if (stages[i].Get() != other.stages[i].Get() && stages[i]->Words() != other.stages[i]->Words())
            {
                return false;
            }
        }
        return true;
    }

    /// @brief 布局按调用方位置写入键. 单个布局内部按 binding 排序, 忽略输入容器排列.
    static PipelineKey MakeKey(const BindingLayoutVector &layouts, std::span<ShaderImpl *const> stages,
                               std::vector<std::uint32_t> values)
    {
        PipelineKey key;
        values.push_back(static_cast<std::uint32_t>(layouts.size()));
        for (const auto &layout : layouts)
        {
            const auto &desc = *layout->GetDesc();
            values.insert(values.end(), {desc.registerSpace, desc.registerSpaceIsDescriptorSet,
                static_cast<unsigned>(desc.visibility), static_cast<unsigned>(desc.bindings.size())});
            auto bindings = desc.bindings;
            std::ranges::sort(bindings, {}, [](auto &item) { return BindingNumber(item.type, item.slot); });
            for (const auto &item : bindings)
            {
                values.insert(values.end(), {item.slot, static_cast<unsigned>(item.type), item.size});
            }
        }
        for (auto *stage : stages)
        {
            key.stages.emplace_back(stage);
            const auto &words = stage->Words();
            HashCombine(key.hash, std::string_view(reinterpret_cast<const char *>(words.data()), words.size() * 4));
        }
        for (auto value : values)
        {
            HashCombine(key.hash, value);
        }
        key.fields = std::move(values);
        return key;
    }

    NativePipeline::~NativePipeline()
    {
        // 析构体结束后才释放模块, 业务布局和设备引用. 部分构造的候选也按同一顺序回收.
        if (handle)
        {
            owner->vk.destroyPipeline(owner->device, handle, nullptr);
        }
        if (layout)
        {
            owner->vk.destroyPipelineLayout(owner->device, layout, nullptr);
        }
        if (empty)
        {
            owner->vk.destroyDescriptorSetLayout(owner->device, empty, nullptr);
        }
    }

    /// @brief 空位共用同一个空布局, 不向上层索取额外的绑定集.
    static void CreateLayout(NativePipeline &native)
    {
        const auto &device = *native.owner;
        const auto &plan = native.plan;
        std::array<VkDescriptorSetLayout, MaxBindingLayouts> handles{};
        for (std::uint32_t i = 0; i < plan.count; ++i)
        {
            if (plan.indices[i] >= 0)
            {
                handles[i] = static_cast<LayoutImpl *>(native.layouts[plan.indices[i]].Get())->handle;
                continue;
            }
            if (!native.empty)
            {
                VkDescriptorSetLayoutCreateInfo info{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
                VkDescriptorSetLayout empty{};
                CheckNative(device.vk.createDescriptorSetLayout(device.device, &info, nullptr, &empty),
                            "vkCreateDescriptorSetLayout(empty)");
                native.empty = empty;
            }
            handles[i] = native.empty;
        }
        VkPipelineLayoutCreateInfo info{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        info.setLayoutCount = plan.count;
        info.pSetLayouts = handles.data();
        info.pushConstantRangeCount = plan.push.size ? 1u : 0u;
        info.pPushConstantRanges = &plan.push;
        VkPipelineLayout layout{};
        CheckNative(device.vk.createPipelineLayout(device.device, &info, nullptr, &layout), "vkCreatePipelineLayout");
        native.layout = layout;
    }

    std::shared_ptr<NativePipeline> PreparePipeline(ResourceDevice &device, const BindingLayoutVector &layouts,
        std::span<ShaderImpl *const> stages, std::uint32_t colors, std::vector<std::uint32_t> fields)
    {
        auto plan = Plan(device, layouts, stages, colors);
        auto key = MakeKey(layouts, stages, std::move(fields));
        // 清理与查询之间仍可能发生异线程终释. 必须先取得强引用再读键, 不能依赖刚才的存活判断.
        std::erase_if(device.pipelines, [](const auto &weak) { return weak.expired(); });
        for (const auto &weak : device.pipelines)
        {
            if (auto native = weak.lock(); native && native->key == key)
            {
                return native;
            }
        }
        // 先将依赖交给候选再创建原生布局. 此时尚未登记, 失败不会影响已有管线.
        auto result = std::make_shared<NativePipeline>(device);
        result->key = std::move(key);
        result->plan = plan;
        result->layouts = layouts;
        CreateLayout(*result);
        return result;
    }

    void Remember(const std::shared_ptr<NativePipeline> &native)
    {
        // 串行创建, 只有存活对象参与查找. 饱和时当前结果仍归其调用方, 不持有额外强引用.
        constexpr std::size_t MaxEntries = 256;
        auto &index = native->owner->pipelines;
        if (index.size() < MaxEntries)
        {
            index.emplace_back(native);
        }
    }
}
