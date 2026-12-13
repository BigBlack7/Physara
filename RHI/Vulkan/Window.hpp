#pragma once

/// @file
/// @brief 原生宿主和 Vulkan 资源后端的私有交接. 外部给出的任意原生句柄不能经公共 Device 导入.

#include "../Vulkan.hpp"

namespace Physara::RHI::Vulkan
{
    /// @brief 由窗口宿主按实际图像下标建立非拥有包装. 纹理保活资源设备, 图像仍归交换链.
    /// @pre 宿主已确认活动取得与代号. images 和 extent 来自该设备与 surface 的同一代,
    /// 图像采用约定的单层 sRGB 颜色附件及双向传输用途. 入口不从裸句柄推断这些事实.
    /// @return 失败不转移取得责任. 成功时宿主保留本代根引用, 销毁交换链前收回全部借用.
    [[nodiscard]] Result<TextureHandle> BorrowWindowImage(Device &owner, const CreatedDevice &created,
        std::span<const VkImage> images, std::uint32_t index, VkExtent2D extent);

    /// @brief 封住创建和新借用, 保留释放路径. 仅宿主确实收到 DEVICE_LOST 时传入该结果.
    /// @pre 停机和收拢均由宿主串行调用, owner 必须是 CreateResourceDevice 返回的直接设备.
    void StopResources(Device &owner, VkResult reason = VK_SUCCESS) noexcept;
    /// @brief 查询任一侧已确认的 DEVICE_LOST. 普通停机仍须按可用设备履行原有的提交与呈现责任.
    [[nodiscard]] bool ResourcesLost(const Device &owner) noexcept;

    /// @brief 新工作停止后收拢通用命令批次. 失败时宿主保留队列和设备以便重试.
    /// @pre owner 为宿主保留的直接设备. 失效时只解除安全销毁所需的占用, 不发布有效读回.
    [[nodiscard]] bool DrainResources(Device &owner) noexcept;
}
