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

#include <vector>

#include "Access.hpp"
#include "Memory.hpp"
#include "../Common/StateTracking.hpp"

/// @file
/// @brief 图像存储与视图分离. 公开借用的视图随纹理存活, 附件短期视图由 Framebuffer 自己持有.

namespace Physara::RHI::Vulkan
{
    /// @brief 同一图像上的视图键. 只比较已解析的范围与维度, 当前格式唯一决定颜色或深度 aspect.
    struct ImageView
    {
        Format format;
        TextureDimension dimension;
        TextureSubresourceSet range;
        ComponentMapping mapping;
        VkImageUsageFlags usage; ///< 本视图实际允许的用途子集, 同一范围可分别建立采样与附件视图.
        bool operator==(const ImageView &) const = default;
    };

    /// @brief 自有图像从未定义布局起步, 窗口图像只借用宿主提供的原生身份.
    /// @note state 借用本对象的 desc. 两类图像均由 storage 保活设备, 只有自有图像绑定内存.
    class TextureImpl final : public RefCounter<Texture>
    {
    public:
        TextureImpl(ResourceDevice &owner, const TextureDesc &source, VkImageUsageFlags uses,
                    VkImage borrowed = nullptr);
        ~TextureImpl() override;

        const TextureDesc &GetDesc() const override { return desc; }
        /// @brief 借出图像或自有内存. 窗口图像没有可交给调用方的内存句柄.
        Object GetNativeObject(ObjectType type) override;
        /// @brief 按请求借用 VkImageView. readOnly 选择深度附件, 其余按采样, 存储, 附件的顺序选择用途.
        /// 省略分量映射时仅采样继承纹理默认值, 附件和存储要求恒等映射.
        /// @return 解释不合法, 新键超过容量或创建失败时返回空. 已返回的视图由纹理持有至析构.
        /// @note 使用者须持有纹理, 不单独销毁视图. 窗口图像仍须遵守对应取得的使用期限.
        Object GetNativeView(ObjectType type, Format format, TextureSubresourceSet range, TextureDimension dimension,
                             bool readOnly, std::optional<ComponentMapping> mapping) override;
        /// @brief 仅自有图像返回实际分配需求. 窗口图像返回 false 并保持 out 不变.
        bool QueryMemoryRequirements(MemoryRequirements &out) override;

        /// @brief 在调用方的局部副本中展开默认范围, 维度和格式, 核对视图解释. 不分配原生视图.
        /// @note 失败时部分字段可能已展开, 调用方应丢弃这份副本.
        [[nodiscard]] bool ResolveView(ImageView &view) const;
        /// @brief 创建用途受限的独立原生视图. 失败时报告原生结果并返回空句柄.
        /// @pre view 已由本纹理的 ResolveView 核实. 成功时调用者须在图像释放前销毁视图.
        [[nodiscard]] VkImageView CreateView(const ImageView &view) const;
        /// @brief 仅针对 Common 边界. 由调用方提供实际子资源是否已有保留布局, 不推断内容覆盖.
        [[nodiscard]] VkImageLayout CommonLayout(bool retained) const noexcept;

        /// @brief 从公开跟踪状态提取实际访问位, 供创建角色检查, 永久约束及原生依赖共用.
        /// @note 仅采样 D32 可在图交接时附带 DepthRead. 单独请求 DepthRead 时保留该位,
        /// 让角色检查拒绝缺少附件用途的访问. 本函数不修改跟踪状态或图授权.
        [[nodiscard]] ResourceStates AccessState(ResourceStates requested) const noexcept
        {
            if (desc.format == Format::D32 && !desc.isRenderTarget && (requested & ResourceStates::ShaderResource) != 0)
            {
                return requested & ~ResourceStates::DepthRead;
            }
            return requested;
        }

        Allocation storage;
        const TextureDesc desc;
        TextureStateExtension state;
        // 访问历史按层和 mip 分开, 不从整图的 stateInitialized 推断单元内容.
        History history; ///< 最近一次已接受提交留下的物理访问, 不代表已完成.
        const VkImageUsageFlags usage;
        const bool window;
        uint64_t acquisition{}; ///< 当前获权录制的取得序号. 撤权时清零, 与保留到下一次取得的 history 独立.
        VkImage image{};

    private:
        /// @brief 缓存按值保存原生句柄. 对外不借出容器元素地址, 扩容不影响先前的借用.
        struct BorrowedView
        {
            ImageView key;
            VkImageView handle;
        };
        std::vector<BorrowedView> m_Views;
    };
}
