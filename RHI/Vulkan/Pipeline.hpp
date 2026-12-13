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
/// @brief 管线保留不可变接口和动态状态需求. 仅原生结果共享, 公开对象各自持有本次创建描述.

#include <array>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "Bindings.hpp"
#include "Shader.hpp"

namespace Physara::RHI::Vulkan
{
    /// @brief 仅在调用方持有同设备帧缓冲期间借用, 颜色在前, 可选深度在末尾.
    /// @return 空序列表示无法借用, 绘制时须使用实际目标的视图与尺寸.
    [[nodiscard]] std::span<const VkImageView> AttachmentViews(ResourceDevice &owner, Framebuffer *target);

    /// @brief 原生 set 位置到调用方布局下标的映射. 只遍历前 count 项, 跳过值为 -1 的空位.
    /// 按此顺序访问各集合已排序的动态常量即可取得原生偏移次序. push 独立于这些偏移.
    struct PipelineInterface
    {
        std::array<int, MaxBindingLayouts> indices{};
        std::uint32_t count{}; ///< 最高 set 编号加一, 含空位. 没有布局时为零.
        VkPushConstantRange push{}; ///< 从字节零开始的唯一范围, size 为零表示未声明.
    };

    /// @brief 设备内缓存的比较依据. fields 保存管线种类, 各自的状态字段和布局映射.
    /// stages 保活用于逐字比较的模块. 同一摘要仍需比较字段和各阶段原始字节.
    struct PipelineKey
    {
        std::vector<std::uint32_t> fields;
        std::vector<RefCountPtr<ShaderImpl>> stages;
        std::size_t hash{};

        bool operator==(const PipelineKey &other) const;
    };

    /// @brief 一个设备内可由多个等价请求共享的原生管线. key 和 layouts 固定首次创建的依赖.
    /// 公开包装另存本次请求的描述和引用. 创建失败或最后一份使用者释放时回收已取得的句柄.
    /// @note 最后一个引用可在其它线程释放. 析构只回收自有句柄, 不回写设备的弱引用索引.
    struct NativePipeline
    {
        explicit NativePipeline(ResourceDevice &device) : owner(&device) {}
        ~NativePipeline();

        RefCountPtr<ResourceDevice> owner;
        PipelineKey key;
        PipelineInterface plan;
        BindingLayoutVector layouts;
        VkDescriptorSetLayout empty{}; ///< 同一管线内的所有空位共用, 集合连续时不创建.
        VkPipelineLayout layout{};
        VkPipeline handle{};
        bool blendConstants{}; ///< 图形管线是否额外声明动态混合常量, 不保存命令值.

        /// @brief 按当前 Shader 的实际用途匹配完整的公开集合向量, 不改变资源状态.
        /// @pre 在设备使用线程借用完整集合向量, 顺序与调用方的布局向量一致, 无需传入空位.
        /// @return 不兼容时返回原因. 空值只说明静态实参与接口匹配, 版本选择和状态转换仍由录制方负责.
        [[nodiscard]] std::optional<std::string> CheckBindings(std::span<BindingSet *const> sets) const;
    };

    /// @brief 先验证阶段和布局, 再查本设备的弱引用索引. 异常由外层工厂处理.
    /// @pre stages 按 VS 和可选 FS 或单一 CS 传入. fields 已包含种类和该类管线的状态字段.
    /// @return handle 非空时复用且不可改写. 否则由调用者完成原生创建, 成功后才调用 Remember.
    [[nodiscard]] std::shared_ptr<NativePipeline> PreparePipeline(ResourceDevice &device,
        const BindingLayoutVector &layouts, std::span<ShaderImpl *const> stages,
        std::uint32_t colors, std::vector<std::uint32_t> fields);

    /// @brief 串行登记已创建的管线. 索引满时跳过登记, 调用方仍正常持有该对象.
    void Remember(const std::shared_ptr<NativePipeline> &native);

    /// @brief 图形包装保留本次输入布局, Shader 和绑定布局, 目标只保存兼容字段.
    /// 查询得到的管线和管线布局由 native 持有, 调用方不能单独释放.
    class GraphicsImpl final : public RefCounter<GraphicsPipeline>
    {
    public:
        GraphicsImpl(const GraphicsPipelineDesc &source, const FramebufferInfo &info,
                     std::shared_ptr<NativePipeline> prepared)
            : desc(source), target(info), native(std::move(prepared)) {}
        const GraphicsPipelineDesc &GetDesc() const override { return desc; }
        const FramebufferInfo &GetFramebufferInfo() const override { return target; }
        Object GetNativeObject(ObjectType type) override;

        const GraphicsPipelineDesc desc;
        const FramebufferInfo target;
        const std::shared_ptr<NativePipeline> native;
    };

    /// @brief 计算只需要 CS 及其布局, 不保留图形输入或目标.
    class ComputeImpl final : public RefCounter<ComputePipeline>
    {
    public:
        ComputeImpl(const ComputePipelineDesc &source, std::shared_ptr<NativePipeline> prepared)
            : desc(source), native(std::move(prepared)) {}
        const ComputePipelineDesc &GetDesc() const override { return desc; }
        Object GetNativeObject(ObjectType type) override;

        const ComputePipelineDesc desc;
        const std::shared_ptr<NativePipeline> native;
    };
}
