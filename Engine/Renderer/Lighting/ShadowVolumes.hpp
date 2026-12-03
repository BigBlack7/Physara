#pragma once

/// @file
/// @brief Lighting 内部共享的有限接收范围及投射物筛选入口.
/// 局部灯按其有限体积筛选. 方向光在接收切片与发射轴上拟合, 随每级交付独立的世界投影.

#include "ShadowPlan.hpp"
#include "../Prepare/VolumeGeometry.hpp"

namespace Physara::Renderer
{
    struct LightRecord;
}

namespace Physara::Renderer::Detail
{
    /// @brief 用于拟合和缓存匹配的稳定相机几何. worldFromView 是列主序刚体变换.
    /// projectionScale 保存稳定投影的 X/Y 尺度, sideLimit 是含采样余量的 NDC 正侧边界.
    struct ShadowReceiver
    {
        std::array<double, 16> worldFromView;
        std::array<double, 2> projectionScale;
        std::array<double, 2> sideLimit;
        double nearPlane;
        double farPlane;
        bool orthographic;
        std::optional<VolumeExitBounds> volumeExits; ///< 本次 View 的世界空间出口范围, 与常规接收视锥一起进入缓存键.
        bool operator==(const ShadowReceiver &) const = default;
    };

    /// @brief 用有限影体检查接收视锥及可选的体积出口范围, 聚光沿实际外锥判定. planes 使用相机相对坐标.
    /// 成功后由 MakeLocalShadowPlan 按候选层边长编码投影, 此时尚未占用区域.
    [[nodiscard]] std::variant<LocalShadowVolume, ShadowPlanReason> MakeLocalShadowVolume(const ShadowReceiver &receiver,
        std::span<const CullingPlane, 6> planes, const LightRecord &light, double shadowDistance) noexcept;

    /// @brief 在交付精度下拟合局部灯投影, 并从同一冻结场景选取 caster.
    /// @return 横向投影或写入深度不可用时返回空, 该组不会占用层.
    /// @param edge 整层的物理边长. 名义外锥和点光面投到扣除两侧边带的内区.
    /// @note 返回的 receiverOffsetRatio 乘原接收点的面轴深即为米制偏移上限, 已计入透视除法造成的位移.
    [[nodiscard]] std::optional<LocalShadowPlan> MakeLocalShadowPlan(const SceneFrame &scene, LocalShadowVolume volume,
                                                                    std::uint32_t edge);

    /// @brief Shadow 查询使用的 FP32 端点与过渡带. depths[0] 为近平面, 其后依次为每级远端.
    struct CascadeIntervals
    {
        std::array<float, MaxDirectionalCascades + 1> depths{};
        std::array<std::array<float, 2>, MaxDirectionalCascades> transitions{};
    };

    /// @brief 在指定接收段上计算查询端实际使用的分段. FP32 舍入使任一段退化时返回空.
    /// @pre 透视近平面为正, 正交近平面可为零. farPlane 是已按阴影距离截短的有限远端, 大于 nearPlane 且在 FP32 范围内.
    /// settings 来自已校验的 View. 阴影拟合与历史比较共用这组舍入后的边界.
    [[nodiscard]] std::optional<CascadeIntervals> MakeCascadeIntervals(double nearPlane, double farPlane,
        bool orthographic, const ShadowSettings &settings) noexcept;

    /// @brief 按准入边长构造完整方向光组. 返回值持有逐级 caster 下标, 使用它们时须沿用 scene.
    /// 名义切分以米计, 拟合范围包含相邻层的过渡带. 构造失败时返回整组的拒绝原因.
    /// @note 投射物列表的分配失败由计划入口处理.
    [[nodiscard]] std::variant<DirectionalShadowPlan, ShadowPlanReason> MakeDirectionalShadowPlan(
        const SceneFrame &scene, const ShadowReceiver &receiver, const LightRecord &light,
        const ShadowSettings &settings, std::uint32_t edge);
}
