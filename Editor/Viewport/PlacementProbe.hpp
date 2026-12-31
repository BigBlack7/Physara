#pragma once

/// @file
/// @brief 一处逻辑指针位置及其主视图取样. 结果只供本次模型放置, 不涉及实体选择.

#include <Input.hpp>
#include <Renderer/Picking.hpp>

namespace Physara::Editor::Detail
{
    /// @brief 会话持有的一个候选点. request 保留原呈现依据, 读回附带的生产相机可有不同抖动.
    /// @note 只在 point 有值时读取 marker 和 ground. 移到新位置时整体替换此记录.
    struct PlacementProbe
    {
        Platform::LogicalPoint cursor;
        std::optional<Renderer::PickRequest> request;
        bool submitted{};
        std::optional<std::array<double, 3>> point;
        std::array<double, 2> marker{}; ///< 稳定投影的有效图像 UV.
        bool ground{};
        std::optional<Core::BoundedText> error;

        /// @brief 撤回可用点并保留拒因. 取样请求的退役和原生端点的回收分别由会话和 Runtime 决定.
        void Reject(std::string_view reason) noexcept;
        /// @brief 生产帧矩阵和实际渲染像素复原世界点. 只有明确的无覆盖值才尝试地面.
        /// @pre 会话已核对请求号, 原图和当前映射, 此位置尚无结果或拒因. sample 带复制帧的相机.
        void Resolve(const Renderer::PickRequest &sample, std::uint32_t value) noexcept;
    };
}
