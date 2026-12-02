#pragma once

/// @file
/// @brief 同一图内的深度层级与类型化屏幕显示, 每个 Pass 只采样已声明的子资源.

#include "Forward.hpp"

namespace Physara::Renderer::Detail
{
    struct ForwardPrograms;

    /// @brief 在实际有效渲染矩形内计算层级尺寸. 有效 mip 受 ScreenMipCount 限定.
    [[nodiscard]] std::uint32_t ScreenMipCount(ViewExtent extent) noexcept;
    [[nodiscard]] ViewExtent ScreenMipExtent(ViewExtent extent, std::uint32_t mip) noexcept;

    /// @brief 同一全屏角色使用的精确图输入及像素范围. depthRange 是原始存储的子资源范围.
    struct ScreenImagePass
    {
        TextureId depth, surface, flags;
        TextureRange depthRange;
        ViewImageRect viewport; ///< 目标附件内的写入矩形. 生成层级时原点为零, 显示预览时保留画布留边.
        ViewImageRect source; ///< 有效源矩形或被采 mip 的范围.
        std::uint32_t control{}; ///< 预览模式或实际 mip.
        RHI::GraphicsPipeline *pipeline{}; ///< 借用本帧冻结的配方, 覆盖声明和录制阶段.
    };

    /// @brief 声明全屏读取及拥有其常量的图上传. 所有输入与 Pipeline 在本次图存活期内有效.
    [[nodiscard]] GraphResult<TextureId> AddScreenImagePass(RenderGraph &graph, std::vector<GraphUpload> &uploads,
        const char *name, ScreenImagePass inputs, TextureId target, TextureRange range, TextureWriteOps ops,
        GraphUploadSource uploadSource);

    /// @brief 从完整表面生成 0..highestMip 代表性深度. 程序和输入格式已在 View 准入时核对.
    /// @param viewMip 普通 View 读者需要的最高级. 超出此前缀的上传只由预览消费.
    [[nodiscard]] GraphResult<DepthHierarchyOutput> AddDepthHierarchy(RenderGraph &graph,
        std::vector<GraphUpload> &uploads, const SurfaceOutput &surface, ViewImageRect rect,
        std::uint32_t highestMip, std::optional<std::uint32_t> viewMip, const ForwardPrograms &programs);
}
