#pragma once

/// @file
/// @brief 窗口目标和单次取得值. Runtime 持有 token, 绘制只消费公共 RHI 目标.

#include <cstddef>
#include <cstdint>
#include <optional>

#include "Input.hpp"

#include <Core/Identity.hpp>
#include <RHI.hpp>

namespace Physara::Platform
{
    struct WindowIdentityTag;
    using WindowId = Core::Identity<WindowIdentityTag>;
    inline constexpr std::size_t MaxPresentationSlots = 3;

    /// @brief 单次窗口取得身份, 由宿主, 槽索引, 目标代和递增的取得号共同确定.
    /// @note 同尺寸复用沿用目标代, 但每次 BeginPresentation 都分配新的取得号.
    struct PresentationToken
    {
        WindowId window;
        std::size_t slotIndex = 0;
        std::uint64_t targetGeneration = 0;
        std::uint64_t acquisition = 0;
        bool operator==(const PresentationToken &) const = default;
    };

    /// @brief 取得时的 RHI 强引用与实际目标像素范围. GL 另持末端复制的 framebuffer, Vulkan 由图创建附件.
    /// @note 纹理为单层, 单 mip, 单样本 SRGBA8_UNORM. 首次入口为 Common, 已用图像按各自的接受状态进入.
    /// 每次合成前完整清除. 未提交的取消不推进布局. 持有快照只延长对象寿命, 操作仍需本次 token.
    /// Vulkan 的额外引用会延迟旧代销毁, 使用完及时归还.
    struct PresentTarget
    {
        RHI::TextureHandle texture;
        RHI::FramebufferHandle framebuffer;
        WindowExtent extentPixels;
        RHI::ResourceStates entryState = RHI::ResourceStates::Common; ///< 本目标代已建立的 RHI 状态事实.
        RHI::ResourceStates finalState = RHI::ResourceStates::ShaderResource; ///< GL 交给末端复制, Vulkan 交回 Present.
    };

    /// @brief 本次取得的目标及凭据. 目标供绘制使用, token 由 Runtime 交回同一宿主.
    struct PresentationFrame
    {
        PresentTarget target;
        PresentationToken token;
    };

    /// @brief 未取得目标时的正常结果. Suspended 等待窗口可绘制, Retry 允许尝试其它槽, WindowPending 等待窗口进展.
    enum class PresentationStatus : std::uint8_t
    {
        Suspended,
        WindowPending, ///< 窗口尚待取得或重建, 不是帧槽全忙.
        Retry
    };

    /// @brief 本次闭合录制的接受票据及颜色资格, 供调用者确认完整录制的结果.
    /// @note 先核对宿主错误和本次图形诊断. 仅有效颜色的非零票据可确认上传, GL 的失败前缀票据只用于保活.
    struct PresentationSubmission
    {
        std::uint64_t ticket = 0;
        bool colorValid = false;
        bool cancelled = false; ///< 未发出渲染, 宿主已接管取得. 不能再次取消或呈现.
    };

    /// @brief 消费取得后的交换结果. ticket 记录设备接受, swapped 记录交换成功.
    /// @note attempted 为 true 时, presentWaitSeconds 记录实际交换调用所在的单调 CPU 秒区间.
    /// GL 可因尺寸过期或颜色无效跳过交换. Vulkan 记录原生呈现结果, GPU 完成另由设备观察.
    struct PresentationResult
    {
        std::uint64_t ticket = 0;
        bool swapped = false;
        bool attempted = false;
        double presentWaitSeconds = 0.0;
        std::optional<std::int32_t> nativeResult; ///< 实际调用后保留 Vulkan 原生结果, GL 不填.
    };
}
