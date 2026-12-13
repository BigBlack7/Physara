#include "VulkanHostInternal.hpp"

/// @file
/// @brief 将一次窗口取得交给编辑器图, 独立清色或取消提交. 三条路径只允许一个消费者等待取得信号.
/// 活动凭据控制本轮操作权, 物理包控制录制访问, 槽保留提交和呈现的退休责任. 三者的寿命不同.

#include <chrono>
#include <limits>
#include <utility>

#include <Vulkan/Window.hpp>
#include <Validation/CommandListInterop.hpp>

#include "HostOperation.hpp"

namespace Physara::Platform::Detail
{
    /// @brief 返回可恢复的调用拒绝. 宿主操作边界不会因此停止合法的活动取得.
    static HostError Reject(const VulkanHostState &state, const char *reason)
    {
        return MakeError(&state.host, HostErrorReason::RequestRejected, HostStage::Presentation, reason);
    }

    /// @brief 拒绝迟到凭据后保持当前取得有效. 索引只从已验证的活动取得取回.
    static WindowSlot *CurrentSlot(VulkanHostState &state, PresentationToken token, ImagePhase phase)
    {
        if (!state.active || *state.active != token)
        {
            return nullptr;
        }
        auto &slot = state.chain.slots[state.active->slotIndex];
        return slot.phase == phase ? &slot : nullptr;
    }

    /// @brief 按实际操作选择 fence. 不等未接受提交的编号, 也不等明确未入队呈现的 fence.
    static VkResult WaitSlotFences(const VulkanHostState &state, const WindowSlot &slot, std::uint64_t timeoutNs)
    {
        // 同批 timeline 和 finished 信号无先后保证. 提交 fence 还覆盖未入队呈现时无人等待的 finished.
        // 没有有效票据时这里只等取得 fence. 提交本身报告设备丢失时, DrainLostWindow 还须先收拢队列.
        const VkFence fences[] = {slot.acquired, slot.submitted, slot.presented};
        // 失效发生在呈现调用内时也要覆盖可能已经入队的呈现引用.
        const bool present = slot.phase == ImagePhase::Presented ||
                             (slot.phase == ImagePhase::Uncertain && slot.submission);
        const auto count = present ? 3u : (slot.submission ? 2u : 1u);
        return state.dispatch.waitFences(state.device.device, count, fences, VK_TRUE, timeoutNs);
    }

    /// @brief 检查一个待退休槽. Releasing 包括主动取消及未能入队呈现的图像, 需要显式归还.
    /// @pre 调用方已结束活动取得. timeoutNs 是单次观察的纳秒上限, 零表示仅轮询.
    /// @return 超时不报错也不清槽. 由调用方检查 phase 区分等待中与可复用.
    static WindowError CollectSlot(VulkanHostState &state, WindowSlot &slot, std::uint64_t timeoutNs)
    {
        if (slot.phase == ImagePhase::Free)
        {
            return {};
        }
        if (slot.phase == ImagePhase::Uncertain)
        {
            return VulkanFailure(state, "Unknown presentation ownership");
        }
        const auto &device = state.device;
        if (slot.submission > state.info.completed)
        {
            VkSemaphoreWaitInfo wait{VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO};
            wait.semaphoreCount = 1;
            wait.pSemaphores = &state.timeline;
            wait.pValues = &slot.submission;
            const auto result = device.wait(device.device, &wait, timeoutNs);
            if (result == VK_TIMEOUT)
            {
                return {};
            }
            if (result != VK_SUCCESS)
            {
                return VulkanFailure(state, "vkWaitSemaphores", result);
            }
            // 等待只证明计数至少达到该值. 各槽可按不同于提交的顺序接受检查, 只前移已观察下界.
            state.info.completed = slot.submission;
        }
        const auto result = WaitSlotFences(state, slot, timeoutNs);
        if (result == VK_TIMEOUT)
        {
            return {};
        }
        if (result != VK_SUCCESS)
        {
            return VulkanFailure(state, "vkWaitForFences", result);
        }
        if (slot.phase == ImagePhase::Releasing)
        {
            // 从原槽取回真实图像下标. 归还失败保留记录, 不把仍持有的图像交给下一次取得.
            VkReleaseSwapchainImagesInfoKHR release{VK_STRUCTURE_TYPE_RELEASE_SWAPCHAIN_IMAGES_INFO_KHR};
            release.swapchain = state.chain.handle;
            release.imageIndexCount = 1;
            release.pImageIndices = &slot.imageIndex;
            const auto status = device.releaseImages(device.device, &release);
            if (status != VK_SUCCESS)
            {
                // 已等齐此图像的全部访问. 表面永久丢失时保留未归还事实, 不反复重试或复用.
                if (status == VK_ERROR_SURFACE_LOST_KHR)
                {
                    slot.phase = ImagePhase::RetireWithChain;
                }
                return VulkanFailure(state, "vkReleaseSwapchainImages", status);
            }
            // 实机在连续呈现后显式归还, 再次取得虽已完成, 等待其信号的提交却可能不前进.
            // 停止从该代再次取得. 仍由通常的 fence 与外借检查决定何时销毁, 不阻塞等空闲.
            state.chain.rebuild |= state.chain.presented;
        }
        slot.submission = 0;
        slot.phase = ImagePhase::Free;
        return {};
    }

    /// @brief 汇总整代的在途状态. 重建要等全部槽, 普通取得可与其它槽的呈现并行.
    /// @note 待显式归还时暂停下一次取得, 防止超过原生未归还图像上限.
    static WindowError CollectWindow(VulkanHostState &state, bool closing, bool &busy, bool &releasing)
    {
        WindowError first;
        for (std::size_t i = 0; i < state.slotCount; ++i)
        {
            auto &slot = state.chain.slots[i];
            if (slot.phase == ImagePhase::RetireWithChain)
            {
                // 此槽已无待观察的访问, 但不能再取得或重复归还. 继续检查同代其它槽.
                continue;
            }
            if (auto failure = CollectSlot(state, slot, closing ? 1000000u : 0u))
            {
                MergeCleanupError(first, failure);
                if (slot.phase != ImagePhase::RetireWithChain)
                {
                    return first;
                }
                // 归还失败会关闭普通入口. 保留首错的同时继续观察其它槽的呈现.
                continue;
            }
            busy |= slot.phase != ImagePhase::Free;
            releasing |= slot.phase == ImagePhase::Releasing;
        }
        return first;
    }

    WindowError DrainLostWindow(VulkanHostState &state)
    {
        // 设备失效后调用方不再能交接图像. 保留槽内的阶段和票据, 分别确定最后一次可能的访问.
        state.active.reset();
        for (std::size_t i = 0; i < state.slotCount; ++i)
        {
            auto &slot = state.chain.slots[i];
            if (slot.phase == ImagePhase::Free || slot.phase == ImagePhase::RetireWithChain)
            {
                continue;
            }
            if (slot.phase == ImagePhase::Uncertain && !slot.submission)
            {
                // 提交调用本身丢失设备, 可能已经访问了命令池, 却没有可依赖的提交票据.
                // 仅在此退出分支收拢队列. 取得和呈现对象仍按各自的 fence 单独核对.
                const auto result = state.dispatch.waitQueue(state.device.queue);
                if (result != VK_SUCCESS && result != VK_ERROR_DEVICE_LOST)
                {
                    return VulkanFailure(state, "vkQueueWaitIdle(lost submit)", result);
                }
            }
            const auto result = WaitSlotFences(state, slot, 1000000u);
            if (result == VK_TIMEOUT)
            {
                return MakeError(&state.host, HostErrorReason::RhiDrainPending, HostStage::Shutdown,
                                 "Vulkan lost device still has outstanding window references");
            }
            if (result != VK_SUCCESS && result != VK_ERROR_DEVICE_LOST)
            {
                return VulkanFailure(state, "vkWaitForFences(lost device)", result);
            }
            // SUCCESS 或 DEVICE_LOST 只为这次等待覆盖的对象提供销毁依据. 后续重试可跳过此槽,
            // 不推进 completed, 也不把无须再等待解释成归还或呈现成功.
            slot.phase = ImagePhase::RetireWithChain;
        }
        return {};
    }

    /// @brief 正常提交和取消都只等待一次 available. clear 为 false 时不录制图像工作, 也不产生呈现信号.
    static WindowError SubmitWindow(VulkanHostState &state, WindowSlot &slot, bool clear);

    /// @brief 只在帧边界收掉旧代. 零尺寸或慢呈现不阻塞事件线程, 再次调用时继续推进.
    static VulkanDeviceHost::AcquireResult AcquireWindow(VulkanHostState &state, std::size_t index)
    {
        if (index >= state.slotCount || state.active)
        {
            return Reject(state, "Invalid slot or active acquisition");
        }
        // 默认是全窗口等待. 仅指定槽仍忙且其它槽可能继续时, 才允许上层在同轮改试另一槽.
        state.windowPending = true;
        bool busy = false;
        bool releasing = false;
        if (auto failure = CollectWindow(state, false, busy, releasing))
        {
            return *failure;
        }
        // 此处借用实时状态以观察同步回调. BuildChain 另存本次协商输入, 返回后才能比较新旧尺寸.
        const auto &window = state.host.input.Window();
        auto &chain = state.chain;
        if (!window.Renderable())
        {
            chain.rebuild = true;
            return PresentationStatus::Suspended;
        }
        if (chain.handle && state.info.requestedPixels != window.framebufferSizePixels)
        {
            chain.rebuild = true;
        }
        // 重建须同时等到槽可退休和外部纹理引用归还. 同代正常取得仍由槽与呈现协议控制.
        // 一次调用至多尝试建立一代, 等待期间可继续处理窗口事件.
        if (releasing || (chain.rebuild && (busy || HasWindowBorrowers(chain))) ||
            chain.slots[index].phase != ImagePhase::Free)
        {
            state.windowPending = releasing || chain.rebuild;
            return PresentationStatus::Retry;
        }
        if (chain.rebuild)
        {
            DestroyChain(state);
        }
        if (!chain.handle)
        {
            if (auto failure = BuildChain(state))
            {
                return *failure;
            }
            // 创建期间窗口回调可能已更新像素或最小化状态. 下一次取得再重建, 不在本帧循环.
            if (!window.Renderable() || (chain.handle && state.info.requestedPixels != window.framebufferSizePixels))
            {
                chain.rebuild = true;
                return window.Renderable() ? PresentationStatus::Retry : PresentationStatus::Suspended;
            }
            if (!chain.handle)
            {
                return chain.rebuild ? PresentationStatus::Retry : PresentationStatus::Suspended;
            }
        }
        // 取得之后即使用户取消也至少需要一笔等待提交. 必须在驱动调用前留出编号.
        if (state.acquisition == (std::numeric_limits<std::uint64_t>::max)() ||
            state.info.submitted == (std::numeric_limits<std::uint64_t>::max)())
        {
            return VulkanFailure(state, "Vulkan acquisition or timeline exhausted");
        }
        auto &slot = chain.slots[index];
        const VkFence fences[] = {slot.acquired, slot.submitted, slot.presented};
        const auto device = state.device.device;
        if (const auto result = state.dispatch.resetFences(device, 3, fences); result != VK_SUCCESS)
        {
            return VulkanFailure(state, "vkResetFences", result);
        }
        std::uint32_t image{};
        const auto result = state.device.acquire(device, chain.handle, 0, slot.available, slot.acquired, &image);
        // 下列返回没有取得图像, 重置过的 fence 也没有对应操作. SUBOPTIMAL 则须走成功登记路径.
        if (result == VK_NOT_READY || result == VK_TIMEOUT || result == VK_ERROR_OUT_OF_DATE_KHR)
        {
            chain.rebuild = result == VK_ERROR_OUT_OF_DATE_KHR;
            return PresentationStatus::Retry;
        }
        if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
        {
            return VulkanFailure(state, "vkAcquireNextImageKHR", result);
        }
        // 成功返回的图像只归此槽的这一次取得持有. 后续交付只复制值, 不再分配.
        slot.ticket = 0;
        slot.imageIndex = image;
        slot.phase = ImagePhase::Acquired;
        chain.rebuild = result == VK_SUBOPTIMAL_KHR;
        state.active = PresentationToken{state.info.identity, index, state.info.generation, ++state.acquisition};
        if (!window.Renderable() || state.info.requestedPixels != window.framebufferSizePixels)
        {
            // 取得本身也能派发消息. 图像已经归宿主, 先接管取消再返回无凭据的状态.
            chain.rebuild = true;
            if (auto failure = SubmitWindow(state, slot, false))
            {
                return *failure;
            }
            return window.Renderable() ? PresentationStatus::Retry : PresentationStatus::Suspended;
        }
        return VulkanFrame{*state.active, state.info.extentPixels, image, chain.rebuild};
    }

    /// @brief 资源分发和窗口分发使用同一逻辑设备. 任一路确认设备丢失后, 禁止另一侧继续工作.
    template<class Operation>
    static WindowError RunPresentation(VulkanHostState &state, Operation operation) noexcept
    {
        // 先由共用入口核对线程与重入, 再读取串行维护的资源状态. 失效后保留槽供关闭路径收拢.
        return RunHostOperation(state.host, HostStage::Presentation, [&]() -> WindowError
        {
            if (state.host.rawDevice && RHI::Vulkan::ResourcesLost(*state.host.rawDevice))
            {
                return VulkanFailure(state, "Vulkan resources lost", VK_ERROR_DEVICE_LOST);
            }
            return operation();
        });
    }

    std::variant<VulkanTarget, HostError> VulkanDeviceHost::BorrowTarget(PresentationToken token) noexcept
    {
        auto &state = *m_State;
        VulkanTarget result;
        auto error = RunPresentation(state, [&]() -> WindowError
        {
            const auto *slot = CurrentSlot(state, token, ImagePhase::Acquired);
            if (!slot)
            {
                return Reject(state, "Window target requires the active acquisition");
            }
            if (auto failure = EnsureResourceDevice(state))
            {
                return failure;
            }
            auto &owner = state.host.rawDevice;
            auto &chain = state.chain;
            if (chain.targets.empty())
            {
                // 分配按驱动实际返回的图像数进行. 此时已经取得图像, 装配失败也要保留 active.
                chain.targets.resize(chain.images.size());
            }
            // 只使用当前凭据对应槽中的图像下标. 同一图像下次可能分配给另一个 CPU 槽.
            auto &target = chain.targets[slot->imageIndex];
            if (!target)
            {
                const auto pixels = state.info.extentPixels;
                auto image = RHI::Vulkan::BorrowWindowImage(*owner, state.device, chain.images, slot->imageIndex,
                                                            {pixels.width, pixels.height});
                if (const auto *failure = std::get_if<RHI::Vulkan::Failure>(&image))
                {
                    return VulkanFailure(state, *failure);
                }
                target = std::move(std::get<RHI::TextureHandle>(image));
            }
            // 交付两个强引用的副本, 宿主分别保留跨代的设备和限本代的纹理.
            result = {owner, target};
            return {};
        });
        if (error)
        {
            return *error;
        }
        return result;
    }

    VulkanDeviceHost::AcquireResult VulkanDeviceHost::BeginPresentation(std::size_t slotIndex) noexcept
    {
        AcquireResult result = PresentationStatus::Retry;
        auto error = RunPresentation(*m_State, [&]() -> WindowError
        {
            result = AcquireWindow(*m_State, slotIndex);
            if (auto *failure = std::get_if<HostError>(&result))
            {
                return *failure;
            }
            return {};
        });
        return error ? AcquireResult{*error} : result;
    }

    /// @brief 宿主首个写入覆盖整张图像, 允许丢弃旧内容. 等待阶段同时覆盖首次布局转换.
    static WindowError RecordClear(VulkanHostState &state, const WindowSlot &slot)
    {
        const auto command = slot.commands;
        const auto &table = state.dispatch;
        if (const auto status = table.reset(command, 0); status != VK_SUCCESS)
        {
            return VulkanFailure(state, "vkResetCommandBuffer", status);
        }
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        if (const auto status = table.begin(command, &begin); status != VK_SUCCESS)
        {
            return VulkanFailure(state, "vkBeginCommandBuffer", status);
        }
        VkImageMemoryBarrier2 image{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
        image.image = state.chain.images[slot.imageIndex];
        image.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        image.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        image.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        image.srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
        image.dstStageMask = VK_PIPELINE_STAGE_2_CLEAR_BIT;
        image.dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        image.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        image.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        dependency.imageMemoryBarrierCount = 1;
        dependency.pImageMemoryBarriers = &image;
        state.device.barrier(command, &dependency);

        // 清色覆盖单层单级的全部像素. 第二个屏障把传输写交回呈现布局, 后续呈现等待本批的 finished.
        const VkClearColorValue black{{0.0f, 0.0f, 0.0f, 1.0f}};
        table.clear(command, image.image, image.newLayout, &black, 1, &image.subresourceRange);
        image.srcStageMask = VK_PIPELINE_STAGE_2_CLEAR_BIT;
        image.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        image.dstStageMask = VK_PIPELINE_STAGE_2_NONE;
        image.dstAccessMask = 0;
        image.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        image.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        state.device.barrier(command, &dependency);
        if (const auto status = table.end(command); status != VK_SUCCESS)
        {
            return VulkanFailure(state, "vkEndCommandBuffer", status);
        }
        return {};
    }

    static WindowError SubmitWindow(VulkanHostState &state, WindowSlot &slot, bool clear)
    {
        if (clear)
        {
            if (auto failure = RecordClear(state, slot))
            {
                // 录制尚未提交, 关闭仍可接管这次取得.
                return failure;
            }
        }
        // 时间线值与提交中的信号量按下标配对. 二进制信号量也占一个位置, 对应的零只作占位.
        const std::uint64_t waitValue = 0;
        const std::uint64_t values[] = {state.info.submitted + 1, 0};
        const VkSemaphore signals[] = {state.timeline, slot.finished};
        const VkPipelineStageFlags stage = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
        VkTimelineSemaphoreSubmitInfo timeline{VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO};
        timeline.waitSemaphoreValueCount = 1;
        timeline.pWaitSemaphoreValues = &waitValue;
        timeline.signalSemaphoreValueCount = clear ? 2u : 1u;
        timeline.pSignalSemaphoreValues = values;
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO, &timeline};
        submit.waitSemaphoreCount = 1;
        submit.pWaitSemaphores = &slot.available;
        submit.pWaitDstStageMask = &stage;
        submit.commandBufferCount = clear ? 1u : 0u;
        submit.pCommandBuffers = clear ? &slot.commands : nullptr;
        submit.signalSemaphoreCount = timeline.signalSemaphoreValueCount;
        submit.pSignalSemaphores = signals;
        const auto status = state.device.submit(state.device.queue, 1, &submit, slot.submitted);
        if (status != VK_SUCCESS)
        {
            state.active.reset();
            // 内存错误未接受等待, 退出时只认取得 fence. 其它不明确的结果禁止推定已归还.
            slot.phase = status == VK_ERROR_OUT_OF_HOST_MEMORY || status == VK_ERROR_OUT_OF_DEVICE_MEMORY ?
                ImagePhase::Releasing : ImagePhase::Uncertain;
            return VulkanFailure(state, "vkQueueSubmit", status);
        }
        // 只有队列接受后才发布预留值. 取消提交只用于退休, 不向调用方发放有效颜色票据.
        slot.submission = ++state.info.submitted;
        slot.phase = clear ? ImagePhase::Submitted : ImagePhase::Releasing;
        if (!clear)
        {
            state.active.reset();
        }
        return {};
    }

    std::uint64_t VulkanDeviceHost::SubmitClear(PresentationToken token, WindowError &error) noexcept
    {
        std::uint64_t ticket{};
        error = RunPresentation(*m_State, [&]() -> WindowError
        {
            auto *slot = CurrentSlot(*m_State, token, ImagePhase::Acquired);
            if (!slot)
            {
                return Reject(*m_State, "Clear requires the active acquisition");
            }
            const auto &window = m_State->host.input.Window();
            if (!window.Renderable() || window.framebufferSizePixels != m_State->info.requestedPixels)
            {
                // 已取得但尚未提交. 消费取得信号, 不将这笔取消工作的内部编号作为清色结果返回.
                m_State->chain.rebuild = true;
                return SubmitWindow(*m_State, *slot, false);
            }
            auto failure = SubmitWindow(*m_State, *slot, true);
            ticket = slot->submission;
            return failure;
        });
        return ticket;
    }

    // 对未提交的包撤权不依赖帧槽的存储. 已接受的包自己保留图像至真实完成.
    void ReleaseEditorRecording(VulkanHostState &state) noexcept
    {
        if (state.recording && state.active)
        {
            const auto &slot = state.chain.slots[state.active->slotIndex];
            RHI::Vulkan::RevokeWindow(*state.chain.targets[slot.imageIndex]);
        }
        state.recording = 0;
        state.prepared.Reset();
        state.discard = false;
    }

    WindowError AuthorizeEditor(VulkanHostState &state, PresentationToken token, RHI::CommandList &commands)
    {
        const auto *slot = CurrentSlot(state, token, ImagePhase::Acquired);
        if (!slot || state.recording || slot->imageIndex >= state.chain.targets.size() ||
            !state.chain.targets[slot->imageIndex])
        {
            return Reject(state, "Window recording requires a new current target");
        }
        // 校验层只借出当前列表. 后端再按实际图像和取得序号登记访问, 返回值标识这一份物理包.
        auto *native = RHI::Validation::BorrowOpenCommandList(state.host.validatedDevice.Get(), &commands);
        state.recording = RHI::Vulkan::AuthorizeWindow(native, *state.chain.targets[slot->imageIndex], token.acquisition);
        return state.recording ? WindowError{} : Reject(state, "Window recording owner or stage mismatch");
    }

    WindowError PrepareEditorSubmission(VulkanHostState &state, PresentationToken token,
                                        RHI::CommandList &commands, bool valid)
    {
        const auto *slot = CurrentSlot(state, token, ImagePhase::Acquired);
        if (!slot || !state.recording || state.prepared)
        {
            return Reject(state, "Missing or repeated window preparation");
        }
        auto *native = RHI::Validation::BorrowClosedCommandList(state.host.validatedDevice.Get(), &commands);
        if (!RHI::Vulkan::WindowReady(native, *state.chain.targets[slot->imageIndex], token.acquisition,
                                       state.recording, valid))
        {
            return Reject(state, "Window image, recording or terminal layout mismatch");
        }
        // 从此处到提交由宿主持有包装. 即使调用者释放引用, 提交时仍用原验证设备并复核同一包.
        state.prepared = &commands;
        state.discard = !valid;
        return {};
    }

    // 先记原生接受事实, 再核对包装返回值和诊断. 失败时不能交出业务票据.
    WindowError SubmitEditor(VulkanHostState &state, PresentationToken token, PresentationSubmission &receipt)
    {
        auto *slot = CurrentSlot(state, token, ImagePhase::Acquired);
        if (!slot || !state.prepared)
        {
            return Reject(state, "Editor submission requires prepared window commands");
        }
        const auto &window = state.host.input.Window();
        const bool stale = !window.Renderable() || window.framebufferSizePixels != state.info.requestedPixels;
        if (stale || state.discard)
        {
            state.chain.rebuild |= stale;
            // 归还只借用槽内同步对象. 先撤权再消费 available, 失败时也不能把录制改交普通队列.
            ReleaseEditorRecording(state);
            receipt.cancelled = true;
            return SubmitWindow(state, *slot, false);
        }
        auto &host = state.host;
        auto *native = RHI::Validation::BorrowClosedCommandList(host.validatedDevice.Get(), state.prepared.Get());
        auto &target = *state.chain.targets[slot->imageIndex];
        if (!RHI::Vulkan::WindowReady(native, target, token.acquisition, state.recording))
        {
            return Reject(state, "Prepared window recording changed");
        }
        const auto errors = host.rhiMessages.ErrorCount().load();
        if (host.rhiMessages.FatalSeen() || errors == (std::numeric_limits<std::uint64_t>::max)())
        {
            return VulkanFailure(state, "Stopped before editor submission");
        }
        // 同一次 Execute 给宿主和 RHI 各留一条时间线. 取消也推进宿主序号, 不能按两个数值相等配对.
        RHI::Vulkan::WindowSubmission sync{slot->available, slot->finished, state.timeline,
                                           state.info.submitted + 1, slot->submitted};
        const auto ticket = RHI::Vulkan::ExecuteWindow(*host.validatedDevice, *state.prepared, *native, sync);
        if (sync.result == VK_NOT_READY)
        {
            // 尚无原生提交结果. 不动 active, 让关闭路径按未提交取得处理.
            return VulkanFailure(state, "Window submission preflight failed");
        }
        ReleaseEditorRecording(state);
        if (sync.result != VK_SUCCESS)
        {
            state.active.reset();
            slot->phase = sync.result == VK_ERROR_DEVICE_LOST ? ImagePhase::Uncertain : ImagePhase::Releasing;
            return VulkanFailure(state, "vkQueueSubmit(editor)", sync.result);
        }
        // 此时 available 已被消费. 即使后续诊断拒绝业务回执, 仍要按真实提交等待槽的信号操作.
        slot->submission = ++state.info.submitted;
        slot->ticket = sync.accepted;
        if (host.rhiMessages.FatalSeen() || host.rhiMessages.ErrorCount() != errors ||
            !ticket || ticket != sync.accepted)
        {
            // 已消费取得, 不能再次取消. 提交 fence 证明未被呈现等待的信号可以回收.
            slot->phase = ImagePhase::Releasing;
            state.active.reset();
            return VulkanFailure(state, "Window submission diagnostic after acceptance");
        }
        slot->phase = ImagePhase::Submitted;
        receipt = {ticket, true};
        return {};
    }

    WindowError VulkanDeviceHost::CancelPresentation(PresentationToken token) noexcept
    {
        return RunPresentation(*m_State, [&]() -> WindowError
        {
            auto *slot = CurrentSlot(*m_State, token, ImagePhase::Acquired);
            if (!slot)
            {
                return Reject(*m_State, "Cancel requires the active unsubmitted acquisition");
            }
            ReleaseEditorRecording(*m_State);
            return SubmitWindow(*m_State, *slot, false);
        });
    }

    /// @brief 即使窗口已变化, 已接受的提交也必须明确处理 finished 的唯一消费者.
    static WindowError PresentWindow(VulkanHostState &state, WindowSlot &slot, VulkanPresentResult &receipt)
    {
        // fence 对应这一张图像的呈现引用. 它与同槽命令提交的 fence 分别保护不同的最后一次使用.
        VkSwapchainPresentFenceInfoKHR fence{VK_STRUCTURE_TYPE_SWAPCHAIN_PRESENT_FENCE_INFO_KHR};
        fence.swapchainCount = 1;
        fence.pFences = &slot.presented;
        VkPresentInfoKHR present{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR, &fence};
        present.waitSemaphoreCount = 1;
        present.pWaitSemaphores = &slot.finished;
        present.swapchainCount = 1;
        present.pSwapchains = &state.chain.handle;
        present.pImageIndices = &slot.imageIndex;
        receipt.token = *state.active;
        receipt.imageIndex = slot.imageIndex;
        // 两种提交共用呈现入口. 编辑器保留图形票据, 只有独立清色才以窗口提交号作为回执.
        receipt.ticket = slot.ticket ? slot.ticket : slot.submission;
        receipt.attempted = true;
        const auto start = std::chrono::steady_clock::now();
        receipt.result = state.device.present(state.device.queue, &present);
        receipt.waitSeconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        // 已实际尝试呈现. 即使返回失败也不再允许调用方重发或取消, 余下责任转入槽记录.
        state.active.reset();

        // surface 丢失或过期仍会排入等待. 只有明确未入队时才保留图像给退出路径显式归还.
        switch (receipt.result)
        {
        case VK_SUCCESS:
        case VK_SUBOPTIMAL_KHR:
        case VK_ERROR_OUT_OF_DATE_KHR:
            slot.phase = ImagePhase::Presented;
            state.chain.presented = true;
            state.chain.rebuild |= receipt.result != VK_SUCCESS;
            return {};
        case VK_ERROR_SURFACE_LOST_KHR:
            slot.phase = ImagePhase::Presented;
            break;
        case VK_ERROR_OUT_OF_HOST_MEMORY:
        case VK_ERROR_OUT_OF_DEVICE_MEMORY:
            slot.phase = ImagePhase::Releasing;
            break;
        default:
            slot.phase = ImagePhase::Uncertain;
            break;
        }
        return VulkanFailure(state, "vkQueuePresentKHR", receipt.result);
    }

    VulkanPresentResult VulkanDeviceHost::Present(PresentationToken token, WindowError &error) noexcept
    {
        VulkanPresentResult result;
        error = RunPresentation(*m_State, [&]() -> WindowError
        {
            auto *slot = CurrentSlot(*m_State, token, ImagePhase::Submitted);
            if (!slot)
            {
                return Reject(*m_State, "Present requires the submitted acquisition");
            }
            return PresentWindow(*m_State, *slot, result);
        });
        return result;
    }

    WindowError DrainWindow(VulkanHostState &state)
    {
        // 关闭可在取得和提交之后的任一边界进入. 尚未提交只消费 available, 已提交则完成唯一一次呈现尝试.
        if (state.active)
        {
            auto &slot = state.chain.slots[state.active->slotIndex];
            // 仅实际接管呈现才创建回执. PresentWindow 在调用后撤销 active, 关闭重试不会覆盖原结果.
            auto failure = slot.phase == ImagePhase::Submitted ?
                PresentWindow(state, slot, state.shutdownPresentation.emplace()) : SubmitWindow(state, slot, false);
            if (failure)
            {
                return failure;
            }
        }
        // 后续关闭重试只需继续观察已交接的槽, 无须重复提交或呈现.
        bool busy = false;
        bool releasing = false;
        if (auto failure = CollectWindow(state, true, busy, releasing))
        {
            return failure;
        }
        if (busy)
        {
            return MakeError(&state.host, HostErrorReason::RhiDrainPending, HostStage::Shutdown,
                             "Vulkan window still has outstanding queue or presentation operations");
        }
        return {};
    }
}
