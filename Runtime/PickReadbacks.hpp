#pragma once

/// @file
/// @brief 产品视口的单像素读回. Runtime 持有轮转位置, EditorSession 保有结果的消费资格.

#include <array>
#include <cstdint>
#include <optional>
#include <variant>
#include <vector>

#include <Core/Diagnostics.hpp>
#include <DeviceHost.hpp>
#include <Renderer/Picking.hpp>
#include <Session/FrameStatistics.hpp>

namespace Physara::Editor
{
    class EditorSession;
}

namespace Physara::Runtime
{
    /// @brief 宿主线程独占的有界读回槽. 帧槽归还与拾取结果轮询各自推进.
    class PickReadbacks final
    {
    public:
        /// @brief ticket 为零时可接受新复制. 非零且无 request 时只等待失败前缀退休.
        struct Slot
        {
            RHI::StagingTextureHandle staging;
            RHI::EventQueryHandle event;
            std::uint64_t ticket{};
            std::optional<Renderer::PickRequest> request;
            std::vector<Scene::EntityHandle> lookup; ///< 仅实体拾取使用. 非零索引 n 对应第 n - 1 项, 放置时为空.
        };

        /// @brief 借用本用途的可写位置并惰性创建端点. 空指针表示该组全忙, 文本表示准备失败.
        /// @note 录制前可放弃借用. 实际发出复制后须在下一笔图形提交前调用 Submitted.
        [[nodiscard]] std::variant<Slot *, Core::BoundedText> Prepare(Platform::DeviceHost &host, bool placement = false);

        /// @brief 仅在本轮确实记录 Copy 后调用. 观察原票据, 即使它只能退休已发前缀.
        /// @pre 还没有后继 Graphics 提交, slot 来自 Prepare 且不可同时用于另一复制.
        void Submitted(Platform::DeviceHost &host, Editor::EditorSession &editor, Core::Diagnostics &log, Slot &slot,
            std::uint64_t ticket, bool accepted, Renderer::PickRequest request,
            std::vector<Scene::EntityHandle> lookup) noexcept;

        /// @brief 后续轮处理输入后轮询. 只有可靠完成的匹配复制可读, 结果仍由会话验证.
        void Poll(Platform::DeviceHost &host, Editor::EditorSession &editor, const Renderer::View &view,
            Core::Diagnostics &log) noexcept;
        /// @brief 统计仍占用端点的提交, 包括只待退休的前缀. 满池暂缓按 Prepare 调用计次.
        [[nodiscard]] Editor::OperationPoolStatistics Statistics() const noexcept;

    private:
        // 最后一个位置只借给放置. 已经取消但尚在途的点不会占用实体拾取的名额.
        std::array<Slot, Platform::MaxPresentationSlots + 1> m_Slots;
        std::uint64_t m_Skipped{}, m_Failed{};
    };
}
