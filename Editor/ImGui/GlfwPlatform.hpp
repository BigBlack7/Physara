#pragma once

/// @file
/// @brief Session 私有的 ImGui context 和 GLFW 输入适配.
/// 适配借用宿主窗口, 管理回调接合和 CPU 帧准备. 只有交互会话读写本机布局.

#include <cstdint>
#include <filesystem>
#include <optional>
#include <vector>

#include <Core/Error.hpp>
#include <GlfwAccess.hpp>

#include "ActivationInput.hpp"

struct ImGuiContext;

namespace Physara::Editor::Detail
{
    /// @brief 拥有会话的 ImGui context, 并在析构时先恢复宿主回调.
    /// @note 在宿主 owner 线程使用. 接入期间保持本 context 为当前 context, 宿主须活到适配析构.
    class GlfwPlatform final
    {
    public:
        GlfwPlatform() = default;
        ~GlfwPlatform();
        GlfwPlatform(const GlfwPlatform &) = delete;
        GlfwPlatform &operator=(const GlfwPlatform &) = delete;

        /// @brief 借用已就绪的宿主窗口, 创建 context 并接入官方 GLFW 回调链.
        /// @param interactive 允许领域动作和本机布局 I/O. 固定布局仍随宿主窗口绘制.
        /// @return 成功返回空值. 失败返回有界正文, 已取得的 UI 资源由适配析构释放.
        [[nodiscard]] std::optional<Core::BoundedText> Attach(Platform::DeviceHost &host, bool interactive);
        [[nodiscard]] bool Interactive() const noexcept { return m_Interactive; }
        /// @brief 在同一借用点取得宿主发布序号, 待发布事件数与等待完成次数.
        /// @pre 已接入交互窗口, 在宿主 owner 线程调用.
        /// @note 可在 GLFW 回调内查询. 只读当前宿主的计数, 不取得事件列表或改变其借用期.
        /// @return 回调期间读到的是本次派发开始前就已完成的发布和等待, 待发布事件数则已包含宿主收到的事件.
        [[nodiscard]] Platform::Detail::GlfwAccess::InputBoundary CurrentInputBoundary() const noexcept;
        /// @brief 记录含当前 UI 的窗口交换. 只在宿主交换成功后, 下一次轮询前调用.
        /// @param firstDecision 本轮仍有目标等待确认资格. 同一窗口只等待一次, 后续交换可能继续请求.
        /// @note 等待失败时只保留安全返回的输入边界. 后续是否等待由该次布局重新决定. 固定会话不记录交互回执.
        void ObserveUiSwap(bool firstDecision) noexcept;
        /// @brief 取走上次回执记录的 ImGui 排队数, 不从队列移除事件.
        /// @return 未交换或已取走时为空. 有值时与同一轮 TakeActivations 的 swap 配对, 另查等待结果.
        [[nodiscard]] std::optional<int> TakeQueuedAtSwap() noexcept;
        /// @brief 取走本轮派发的原生按下, 供各面板比对原始时间. 借用至下次取走或适配析构.
        /// @pre 在 BeginFrame 完成主键隔离后, 布局前调用一次.
        /// @note 此处只提供窗口线程的等待结果. 会话另用同次交换的 Graphics 查询结果补全输入.
        [[nodiscard]] ActivationInput TakeActivations() noexcept;
        /// @brief 从本宿主的发布中借用接入后到达的事件, 保持其顺序与原有借用期.
        /// @pre 已完成接入, input 来自同一宿主的有效发布.
        /// @return 固定会话和接入前已发布的批次均为空. 交互会话的首个新批次略过旧前缀.
        [[nodiscard]] std::span<const Platform::InputEvent> EventsSinceAttach(const Platform::HostFrameInput &input)
            const noexcept;
        /// @brief 暂停接收键鼠和文本, 清理队列, 当前键鼠状态, 点击历史, 活动项及拖放载荷.
        /// @param focused 宿主当前发布的焦点末值, 用于同步 ImGui 焦点状态.
        void DiscardInput(bool focused);
        /// @brief 交互会话取当前窗口逻辑位置并重新开放输入. 固定会话始终保持关闭.
        /// @pre 适配已接入, 宿主已观察到普通模式, 下一批原生事件尚未处理.
        void ResumeInput();
        /// @brief 在已接入的适配上按当前发布开始一帧, 由 Session 构建布局并封存绘制数据.
        /// @param resumed 上一轮因窗口暂停跳过 UI 帧, 此时使用启动步长重建时间基线.
        /// @param reservePrimary 主键归宿主的点选手势独占, 仍向控件发布指针移动与其它输入.
        /// @pre 按布局前的手势状态决定归属. 即使本批会取消点选, 也要在 NewFrame 前隔离主键.
        void BeginFrame(const Platform::WindowState &window, bool resumed, bool reservePrimary);
        /// @brief 正常退出时保存已建立的本机停靠布局, 返回可独立报告的写入失败.
        /// @pre 本会话的 context 仍为当前 context. 未开始首帧时保留上次布局文件.
        [[nodiscard]] std::optional<Core::BoundedText> SaveWorkspaceLayout() const noexcept;

    private:
        /// @brief 官方回调已入队后核对原始按下时刻. 不用派发或 ImGui 消费时刻代替消息时刻.
        void ObservePress(std::uint32_t messageTime, int before, bool mouse) noexcept;

        Platform::DeviceHost *m_Host = nullptr; ///< 与窗口同寿命借用, 只读输入发布边界.
        GLFWwindow *m_Window = nullptr; ///< 借用自宿主, 仅在输入适配寿命内使用.
        ImGuiContext *m_Context = nullptr;
        std::filesystem::path m_WorkspacePath;
        Platform::Detail::GlfwAccess::InputBoundary m_InputBoundary;
        // 只交给紧接的 Advance. display 还会用于诊断, 不可从它推断上一次布局已经交换.
        std::optional<int> m_QueuedAtSwap;
        ActivationTime m_SwapTime;
        bool m_WaitingForDesktop{};
        // 回调只追加, 布局只借用. 两批都在接入时按宿主单批上限预留, 回调中不分配.
        std::vector<NativePress> m_Received, m_Published;
        bool m_Interactive = true;
    };
}
