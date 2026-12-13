#pragma once

/// @file
/// @brief 两条窗口路径的所属线程, 重入, 原生错误和输入故障边界.
/// 普通操作经过统一预检. 关闭需要在停止接收工作后重试, 由各宿主自行预检并复用作用域标记.

#include <chrono>
#include <exception>
#include <optional>
#include <thread>

#include "DeviceHostInternal.hpp"

namespace Physara::Platform
{
    /// @brief 已完成线程/重入预检后的作用域标记, 异常退出也恢复 operationActive.
    /// @note stage 保留最近一次操作, 供原生回调和错误归因使用.
    class OperationScope final
    {
    public:
        OperationScope(Detail::DeviceHostState &state, HostStage stage) noexcept : m_State(state)
        {
            m_State.operationActive = true;
            m_State.stage = stage;
        }
        ~OperationScope()
        {
            m_State.operationActive = false;
        }
        OperationScope(const OperationScope &) = delete;
        OperationScope &operator=(const OperationScope &) = delete;
        OperationScope(OperationScope &&) = delete;
        OperationScope &operator=(OperationScope &&) = delete;

    private:
        Detail::DeviceHostState &m_State;
    };

    /// @brief 输入和呈现共用线程及重入检查. 身份或配置拒绝可恢复, 操作故障锁存并解除光标捕获.
    /// @note operation 在当前作用域内同步执行. 可恢复只表示入口仍可用, 已执行的设置按字段记录结果.
    /// 终止故障同步通知已安装的后端停止新工作. 已取得的图像和已接受的票据仍由后端收拢.
    template <typename Operation>
    std::optional<HostError> RunHostOperation(Detail::DeviceHostState &state, HostStage stage,
                                               Operation &&operation) noexcept
    {
        // 先拒绝错误线程/重入/停止状态, 再进入原生边界. 参数预检拒绝可恢复, 输入或原生故障则终止该输入寿命.
        const auto started = std::chrono::steady_clock::now();
        const auto reject = [&](HostErrorReason reason, std::string_view message)
        {
            auto error = Detail::MakeError(&state, reason, stage, message);
            error.elapsedSeconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
            return error;
        };
        if (state.ownerThread != std::this_thread::get_id())
        {
            return reject(HostErrorReason::WrongThread, "Host operation requires the owner thread");
        }
        if (state.operationActive)
        {
            return reject(HostErrorReason::ReentrantCall, "Native host operation is not reentrant");
        }
        if (state.stopped)
        {
            return reject(HostErrorReason::Stopped, "Host operation requires a live host");
        }
        // 普通入口被锁住后仍返回最初的故障, 避免用笼统的未就绪覆盖原生原因.
        if (state.inputFailure)
        {
            return state.inputFailure;
        }
        if (!state.ready)
        {
            return reject(HostErrorReason::Stopped, "Host is not ready for operations");
        }
        OperationScope scope(state, stage);
        std::optional<HostError> error;
        try
        {
            error = operation();
        }
        catch (const std::exception &failure)
        {
            error = Detail::MakeError(&state, HostErrorReason::InternalFailure, stage, failure.what());
        }
        catch (...)
        {
            error =
                Detail::MakeError(&state, HostErrorReason::InternalFailure, stage, "Unknown host operation failure");
        }
        if (!error)
        {
            return std::nullopt;
        }
        // 参数或身份错误只拒绝本次请求. 若同时出现清理错误, 不能继续假定宿主处于可用状态.
        const bool rejected = (error->reason == HostErrorReason::InvalidConfiguration ||
                               error->reason == HostErrorReason::RequestRejected) &&
                              !error->cleanupError;
        if (!rejected)
        {
            // 操作故障关闭就绪入口. 先禁回调写入并保存主错, 再解除光标捕获.
            // 已发图形工作及其引用保留给关闭路径收拢.
            state.ready = false;
            state.inputAccepting = false;
            // 设备可能仍由调用方持有. 只在确定终止时封住新工作, 不把普通故障升级为设备丢失.
            if (state.rawDevice && state.stopResourcesOnFailure)
            {
                state.stopResourcesOnFailure(*state.rawDevice);
            }
            if (error->context.nativeCode)
            {
                if (auto input = Detail::TakeInputFault(state))
                {
                    error->context.description.Append("; ");
                    error->context.description.Append(input->context.description.View());
                }
            }
            state.input.ResetForFailure();
            // 清理也可能同步触发窗口回调; 先停止输入入口, 全局错误捕获仍保持有效.
            state.inputFailure = error;
            try
            {
                if (auto cleanup = Detail::ReleaseRelativeCursor(state))
                {
                    Detail::AttachCleanupFailure(*error, *cleanup);
                }
            }
            catch (...)
            {
                Detail::TerminateForContract("Input failure cleanup synchronization failed");
            }
        }
        error->elapsedSeconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
        if (!rejected)
        {
            state.inputFailure = error;
        }
        Detail::ReportError(state.diagnostics, *error);
        return error;
    }
}
