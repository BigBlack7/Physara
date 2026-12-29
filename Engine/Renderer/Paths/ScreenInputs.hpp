#pragma once

/// @file
/// @brief 从当前不透明表面声明深度层级, SAO, 接触阴影及表面预览. 透视反射还读取同一 View 的历史配对出口.
/// 局部效果纹理从有效矩形原点寻址, 历史颜色和 D32 则保留完整渲染画布.

#include "Forward.hpp"

#include <ScreenSpace/Data.hpp>

namespace Physara::Renderer::Detail
{
    struct ForwardPrograms;

    /// @brief 在实际有效渲染矩形内计算层级尺寸. 有效 mip 受 ScreenMipCount 限定.
    [[nodiscard]] std::uint32_t ScreenMipCount(ViewExtent extent) noexcept;
    [[nodiscard]] ViewExtent ScreenMipExtent(ViewExtent extent, std::uint32_t mip) noexcept;

    /// @brief 将普通屏幕效果的精确深度前缀合并到已有读者需求.
    /// @param contact 为真时至少保留基础级. 接触追踪与 SSR 都读取这个精确深度.
    [[nodiscard]] ViewResourceNeeds WithScreenEffects(ViewResourceNeeds needs,
        std::optional<std::uint32_t> aoMip, bool contact) noexcept;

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
        /// 已上传的常量与 observation 互斥. 二者均为空时按普通角色的源和目标尺寸生成 b0.
        BufferId uploadedControls; ///< 指定时直接复用该图内缓冲版本.
        std::uint32_t controlSlot{};
        TextureId historyColor, historyDepth; ///< 同一接受票据的透明前颜色与深度.
        std::optional<PreviewRange> observation; ///< 有值时通过独立的预览常量传递灰阶端点.
    };

    /// @brief 声明全屏读取及拥有其常量的图上传. 所有输入与 Pipeline 在本次图存活期内有效.
    /// @pre observation 只供预览角色, 使用本次生成的常量. 传入 uploadedControls 会直接绑定现有版本.
    [[nodiscard]] GraphResult<TextureId> AddScreenImagePass(RenderGraph &graph, std::vector<GraphUpload> &uploads,
        const char *name, ScreenImagePass inputs, TextureId target, TextureRange range, TextureWriteOps ops,
        GraphUploadSource uploadSource);

    /// @brief 从完整表面生成 0..highestMip 代表性深度. 程序和输入格式已在 View 准入时核对.
    /// @param viewMip 普通 View 读者需要的最高级. 超出此前缀的上传只由预览消费.
    [[nodiscard]] GraphResult<DepthHierarchyOutput> AddDepthHierarchy(RenderGraph &graph,
        std::vector<GraphUpload> &uploads, const SurfaceOutput &surface, ViewImageRect rect,
        std::uint32_t highestMip, std::optional<std::uint32_t> viewMip, const ForwardPrograms &programs);

    /// @brief 固定 Gaussian 校准所需的可读层数, 包含局部追踪的基础级.
    [[nodiscard]] std::uint32_t ReflectionMipCount(ViewExtent extent) noexcept;
    /// @brief 编码当前到历史的相对变换和曝光比. 无法以 GPU 精度表示时返回空.
    /// @pre 两个相机来自可配对的透视渲染栅格. 各自的采样投影已经带有生产时的 jitter.
    [[nodiscard]] std::optional<Shader::Generated::ScreenSpace::ReflectionControls> PlanReflections(
        const ForwardWorkingSource &source, const CameraSnapshot &history, ReflectionQuality quality) noexcept;
    /// @brief 显式导入同一 View 的历史并写出当前预乘 RGBA 的基础级.
    /// @pre 当前表面与深度层级配对, 历史颜色和 D32 来自同一已接受提交. 返回的版本属于本图.
    [[nodiscard]] GraphResult<TextureId> AddReflectionTrace(RenderGraph &graph, std::vector<GraphUpload> &uploads,
        const SurfaceOutput &surface, const DepthHierarchyOutput &hierarchy, const ReflectionHistory &history,
        const Shader::Generated::ScreenSpace::ReflectionControls &plan, TextureId target, const ForwardPrograms &programs);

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

    /// @brief 以主方向光朝光单位轴及当前采样投影冻结米制短射线. 无法表达矩阵时返回空.
    /// @pre quality 已通过 View 校验且不是 Off. toLight 来自同轮获准阴影组.
    [[nodiscard]] std::optional<Shader::Generated::ScreenSpace::ContactShadowControls> PlanContactShadows(
        ContactShadowQuality quality, const ForwardWorkingSource &source, const std::array<float, 3> &toLight) noexcept;

    /// @brief 只读基础级, 在有效渲染矩形的局部栅格交付单样本二值可见性.
    /// @pre hierarchy, plan 和 programs 来自同一 View 的当轮准备. 返回的图版本只在当前图中有效.
    [[nodiscard]] GraphResult<TextureId> AddContactShadows(RenderGraph &graph, std::vector<GraphUpload> &uploads,
        const DepthHierarchyOutput &hierarchy, const Shader::Generated::ScreenSpace::ContactShadowControls &plan,
        const ForwardPrograms &programs);
}
