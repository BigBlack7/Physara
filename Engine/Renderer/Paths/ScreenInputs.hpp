#pragma once

/// @file
/// @brief 声明同图的深度层级, SAO 和类型化预览. 局部纹理通过源矩形与画布上的片元配对.

#include "Forward.hpp"

#include <ScreenSpace/Data.hpp>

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
        TextureId visibility; ///< 过滤或预览实际读取的可见性图版本.
        BufferId aoControls; ///< 求值与过滤共用的 AO 上传. 为空时使用普通屏幕常量.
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

    /// @brief 冻结一组可通过 Shader ABI 表达的实际采样和过滤参数.
    struct AmbientOcclusionPlan
    {
        Shader::Generated::ScreenSpace::AmbientOcclusionControls controls;
        ViewExtent workExtent;
        std::uint32_t highestMip;
    };

    /// @brief 由实际投影限制最高读级, 窄化不可表示的逆投影或半径时返回空.
    /// @pre settings 来自已校验的 View 请求, source 提供同次栅格化的相机和非空有效矩形.
    [[nodiscard]] std::optional<AmbientOcclusionPlan> PlanAmbientOcclusion(
        const AmbientOcclusionSettings &settings, const ForwardWorkingSource &source) noexcept;

    /// @brief 由配对的完整表面及其层级求值和过滤, 交付有效矩形内的 R16F 结果.
    [[nodiscard]] GraphResult<AmbientOcclusionOutput> AddAmbientOcclusion(RenderGraph &graph,
        std::vector<GraphUpload> &uploads, const SurfaceOutput &surface, const DepthHierarchyOutput &hierarchy,
        const AmbientOcclusionPlan &plan, const ForwardPrograms &programs);
}
