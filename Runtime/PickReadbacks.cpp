#include "PickReadbacks.hpp"

#include <algorithm>
#include <cassert>
#include <cstring>
#include <utility>

#include <Session/EditorSession.hpp>

/// @file
/// @brief 按复制票据轮询单像素结果. 实体索引配对捕获表, 放置原样交回深度位型或标志, 会话复核消费资格.

namespace Physara::Runtime
{
    // 只按未退休的复制计占用. 已撤销交付资格的失败前缀仍会占用端点.
    Editor::OperationPoolStatistics PickReadbacks::Statistics() const noexcept
    {
        const auto inFlight = std::ranges::count_if(m_Slots, [](const Slot &slot) { return slot.ticket != 0; });
        return {m_Slots.size(), static_cast<std::size_t>(inFlight), m_Skipped, m_Failed};
    }

    // 两组互不借位. 空闲槽首次使用时成对建立单像素存储与观察者, 失败不留下半个端点.
    std::variant<PickReadbacks::Slot *, Core::BoundedText> PickReadbacks::Prepare(
        Platform::DeviceHost &host, bool placement)
    {
        const auto slots = placement ? std::span(m_Slots).last(1) : std::span(m_Slots).first(m_Slots.size() - 1);
        const auto found = std::ranges::find(slots, std::uint64_t{}, &Slot::ticket);
        if (found == slots.end())
        {
            ++m_Skipped;
            return static_cast<Slot *>(nullptr);
        }
        auto &slot = *found;
        if (!slot.staging)
        {
            auto &device = *host.GetDevice();
            const auto errors = host.CaptureRhiErrors();
            auto staging = device.CreateStagingTexture(RHI::TextureDesc()
                .SetWidth(1).SetHeight(1).SetFormat(RHI::Format::R32_UINT), RHI::CpuAccessMode::Read);
            auto event = staging && errors.IsClear() ? device.CreateEventQuery() : RHI::EventQueryHandle{};
            if (!event || !errors.IsClear())
            {
                ++m_Failed;
                return Core::BoundedText("Cannot prepare viewport pick staging and EventQuery");
            }
            slot.staging = std::move(staging);
            slot.event = std::move(event);
        }
        return &slot;
    }

    // 在后继 Graphics 提交前结算本次复制. 只有业务接受时才把身份表留给轮询.
    void PickReadbacks::Submitted(Platform::DeviceHost &host, Editor::EditorSession &editor, Core::Diagnostics &log,
        Slot &slot, std::uint64_t ticket, bool accepted, Renderer::PickRequest request,
        std::vector<Scene::EntityHandle> lookup) noexcept
    {
        assert(slot.ticket == 0 && slot.staging && slot.event);
        // 票据证明已提交, 不保证呈现后仍能借用设备. 表面丢失可以撤销借用而没有 RHI Fatal.
        if (auto *device = host.GetDevice(); ticket && device && !host.HasFatalGraphicsError())
        {
            const auto errors = host.CaptureRhiErrors();
            // Event 捕获此刻队列最后一次提交. 失败前缀也要等它完成, 此时不移交身份表.
            device->SetEventQuery(slot.event, RHI::CommandQueue::Graphics);
            if (errors.IsClear())
            {
                slot.ticket = ticket;
                if (accepted)
                {
                    editor.ObservePickSubmission(request.id);
                    slot.request.emplace(std::move(request));
                    slot.lookup = std::move(lookup);
                    return;
                }
            }
        }
        editor.DiscardPick(request.id, "Viewport pick copy has no accepted result");
        ++m_Failed;
        if (!slot.ticket)
        {
            // 可能已经发出原生 Copy. 旧端点交由原包或受控退出收拢, 下一次只能取得新端点.
            slot = {};
        }
        static_cast<void>(log.Write(Core::Severity::Error, "Viewport pick copy has no accepted result"));
    }

    // 后续轮只在宿主仍就绪时进入. 普通失败撤销对应请求, Fatal 后跳过其余槽, 由 Runtime 保留首错.
    void PickReadbacks::Poll(Platform::DeviceHost &host, Editor::EditorSession &editor, const Renderer::View &view,
        Core::Diagnostics &log) noexcept
    {
        auto &device = *host.GetDevice();
        for (auto &slot : m_Slots)
        {
            if (!slot.ticket || host.HasFatalGraphicsError())
            {
                continue;
            }
            // 错误和 Pending 都可能返回 false. 先核对本次诊断, 只有无错的 Pending 能保留观察资格.
            const auto errors = host.BeginFrameGraphicsDiagnostics();
            const bool ready = device.PollEventQuery(slot.event);
            if (!errors.IsClear())
            {
                ++m_Failed;
                if (slot.request)
                {
                    editor.DiscardPick(slot.request->id, "Viewport pick completion query failed");
                }
                slot = {};
                static_cast<void>(log.Write(Core::Severity::Error, "Viewport pick completion query failed"));
                continue;
            }
            if (!ready)
            {
                continue;
            }
            // 仅供退休的槽已无请求. 有结果的槽先结束映射并检查整段诊断, 再按原请求解释四字节.
            if (slot.request)
            {
                std::size_t pitch = 0;
                std::uint32_t index = 0;
                const auto *bytes = device.MapStagingTexture(slot.staging, RHI::TextureSlice().SetSize(1, 1, 1),
                    RHI::CpuAccessMode::Read, &pitch);
                if (bytes)
                {
                    if (pitch >= sizeof(index))
                    {
                        std::memcpy(&index, bytes, sizeof(index));
                    }
                    device.UnmapStagingTexture(slot.staging);
                }
                if (!bytes || pitch < sizeof(index) || !errors.IsClear())
                {
                    ++m_Failed;
                    editor.DiscardPick(slot.request->id, "Viewport pick staging read failed");
                    static_cast<void>(log.Write(Core::Severity::Error, "Viewport pick staging read failed"));
                }
                else if (slot.request->placement)
                {
                    // 放置的零值可以是有限远面. 背景标志和非法深度由落点解码器区分.
                    editor.CompletePlacement(*slot.request, index, view);
                }
                else if (index > slot.lookup.size())
                {
                    ++m_Failed;
                    editor.DiscardPick(slot.request->id, "Viewport pick index is outside its captured table");
                    static_cast<void>(log.Write(Core::Severity::Error, "Viewport pick index is outside its captured table"));
                }
                else
                {
                    // 捕获表从零存放实体, ID 从一开始. 只有通过查询, 映射和范围检查后的零值才代表背景.
                    const auto entity = index == 0 ? std::nullopt : std::optional{slot.lookup[index - 1]};
                    static_cast<void>(editor.CompletePick(*slot.request, entity, view));
                }
            }
            // 即使会话已丢弃迟到结果, 完成的复制仍要在原槽结束查询并释放捕获表.
            device.ResetEventQuery(slot.event);
            slot.request.reset();
            slot.lookup.clear();
            slot.ticket = 0;
            if (!errors.IsClear())
            {
                slot = {};
            }
        }
    }
}
