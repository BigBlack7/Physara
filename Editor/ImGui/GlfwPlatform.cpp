#include "GlfwPlatform.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <exception>
#include <fstream>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <dwmapi.h>

#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_internal.h>

#include <GlfwAccess.hpp>
#include <Input.hpp>

#include "Session/UserSettings.hpp"
#include "WorkspaceIni.hpp"

/// @file
/// @brief 接合官方 GLFW backend, 同步窗口事实并推进 ImGui 的帧准备.
/// Session 在平台接入后选择字体准备方式. 析构先恢复原生回调, 再销毁借用宿主窗口的 UI context.

namespace Physara::Editor::Detail
{
    static constexpr std::size_t WorkspaceByteLimit = 256 * 1024;

    /// @brief 读取 Pos 的两个坐标, 沿用 ImGui 的整数进制语义并检查短整型表示范围.
    static std::optional<ImVec2ih> ReadWindowPosition(const char *text) noexcept
    {
        char *comma = nullptr;
        const auto x = std::strtol(text, &comma, 0);
        if (comma == text || *comma != ',')
        {
            return std::nullopt;
        }
        const auto *vertical = comma + 1;
        char *end = nullptr;
        const auto y = std::strtol(vertical, &end, 0);
        if (end == vertical || !std::in_range<short>(x) || !std::in_range<short>(y) ||
            std::string_view(end).find_first_not_of(" \t") != std::string_view::npos)
        {
            return std::nullopt;
        }
        return ImVec2ih(static_cast<short>(x), static_cast<short>(y));
    }

    /// @brief 在首次同步导入时记录 Window 节实际提供的有效 Pos.
    /// 分节, 窗口标识和其余值沿用 ImGui 处理器. 标记按窗口 ID 保存到停靠树恢复完成,
    /// 避免后续窗口记录扩容使已借用的条目地址失效. 导入作用域结束即归还原回调.
    class WorkspaceWindowReader final
    {
    public:
        explicit WorkspaceWindowReader(ImGuiSettingsHandler &handler) noexcept
            : m_Handler(handler), m_Original(handler)
        {
            m_Handler.UserData = this;
            m_Handler.ReadOpenFn = ReadOpen;
            m_Handler.ReadLineFn = ReadLine;
        }

        ~WorkspaceWindowReader() { m_Handler = m_Original; }

        WorkspaceWindowReader(const WorkspaceWindowReader &) = delete;
        WorkspaceWindowReader &operator=(const WorkspaceWindowReader &) = delete;

        [[nodiscard]] bool HasPosition(ImGuiID id) const { return m_Positions.GetBool(id); }

    private:
        /// @brief 由 ImGui 按稳定 ID 建立或重置记录, 同步重置坐标来源标记.
        static void *ReadOpen(ImGuiContext *context, ImGuiSettingsHandler *handler, const char *name)
        {
            auto &reader = *static_cast<WorkspaceWindowReader *>(handler->UserData);
            auto *entry = static_cast<ImGuiWindowSettings *>(
                reader.m_Original.ReadOpenFn(context, &reader.m_Original, name));
            reader.m_Positions.SetBool(entry->ID, false);
            return entry;
        }

        /// @brief 在坐标写入 ImGui 的零初始化记录时保存其有效性, 包括显式原点.
        static void ReadLine(ImGuiContext *context, ImGuiSettingsHandler *handler, void *entry, const char *line)
        {
            auto &reader = *static_cast<WorkspaceWindowReader *>(handler->UserData);
            constexpr std::string_view PositionKey = "Pos=";
            if (!std::string_view(line).starts_with(PositionKey))
            {
                reader.m_Original.ReadLineFn(context, &reader.m_Original, entry, line);
                return;
            }
            if (const auto position = ReadWindowPosition(line + PositionKey.size()))
            {
                auto &settings = *static_cast<ImGuiWindowSettings *>(entry);
                settings.Pos = *position;
                reader.m_Positions.SetBool(settings.ID, true);
            }
        }

        ImGuiSettingsHandler &m_Handler;
        ImGuiSettingsHandler m_Original;
        ImGuiStorage m_Positions;
    };

    /// @brief 按打开时的长度读取本机设置, 在首帧创建窗口前筛选 ImGui 导入的记录.
    /// 短读, 文件增长或内嵌 NUL 时跳过导入.
    static void LoadWorkspaceLayout(const std::filesystem::path &path)
    {
        if (path.empty())
        {
            return;
        }
        std::ifstream input(path, std::ios::binary | std::ios::ate);
        const auto size = static_cast<std::streamoff>(input.tellg());
        if (size <= 0 || size > static_cast<std::streamoff>(WorkspaceByteLimit))
        {
            return;
        }
        std::string bytes(static_cast<std::size_t>(size), '\0');
        input.seekg(0);
        if (!input.read(bytes.data(), size) || input.peek() != std::char_traits<char>::eof() ||
            bytes.find('\0') != std::string::npos)
        {
            return;
        }
        // ImGui 会在导入时直接链接并裁剪节点. 在此之前区分损坏的树和完整旧缺省,
        // 两者都留给 Workspace 首次分区, 文件本身直到正常退出才可能被替换.
        if (!ValidDockTree(bytes) || OriginalWorkspace(bytes))
        {
            return;
        }
        auto *windowHandler = ImGui::FindSettingsHandler("Window");
        assert(windowHandler);
        WorkspaceWindowReader reader(*windowHandler);
        ImGui::LoadIniSettingsFromMemory(bytes.data(), bytes.size());
        // 已恢复的叶节点可接纳面板. 清理失效的停靠引用, 避免 ImGui 为残缺记录再建浮动节点.
        // 既无节点也无显式位置时标记删除, 使 BuildLayout 查不到这条记录并尝试补位.
        auto &windows = ImGui::GetCurrentContext()->SettingsWindows;
        for (auto *settings = windows.begin(); settings; settings = windows.next_chunk(settings))
        {
            const auto *dock = ImGui::DockBuilderGetNode(settings->DockId);
            if (dock && dock->IsLeafNode())
            {
                continue;
            }
            settings->DockId = 0;
            settings->DockOrder = -1;
            if (!reader.HasPosition(settings->ID))
            {
                settings->WantDelete = true;
            }
        }
    }

    std::optional<Core::BoundedText> GlfwPlatform::SaveWorkspaceLayout() const noexcept
    {
        if (m_WorkspacePath.empty() || ImGui::GetFrameCount() == 0)
        {
            return std::nullopt;
        }
        assert(ImGui::GetCurrentContext() == m_Context);
        try
        {
            std::size_t size = 0;
            // 返回的字节借自当前 context. 先在独立副本中追加版本节, 写入上限覆盖完整文件.
            const auto *data = ImGui::SaveIniSettingsToMemory(&size);
            // 布局版本和 ImGui 记录一起发布. 用户再次主动叠放四页也不会被当成旧缺省.
            constexpr std::string_view marker = "[Physara][Workspace]\nVersion=1\n";
            if (size > 0 && size <= WorkspaceByteLimit - marker.size() &&
                WriteUserSettings(m_WorkspacePath, std::string(data, size).append(marker)))
            {
                return std::nullopt;
            }
        }
        catch (const std::exception &error)
        {
            return Core::BoundedText(error.what());
        }
        return Core::BoundedText("Could not save the local Physara workspace layout");
    }

    GlfwPlatform::~GlfwPlatform()
    {
        if (m_Context != nullptr)
        {
            assert(ImGui::GetCurrentContext() == m_Context);
            // 创建失败可能只留下 context. 已建立的平台适配先恢复 GLFW 回调及 Win32 窗口过程.
            if (ImGui::GetIO().BackendPlatformUserData != nullptr)
            {
                // 官方 backend 仍持有接入前的宿主回调, 在这里一并撤下本会话的键鼠转发.
                ImGui_ImplGlfw_Shutdown();
            }
            ImGui::GetIO().UserData = nullptr;
            ImGui::DestroyContext(m_Context);
        }
    }

    // 按整数逻辑字号复用样式. 字号和间距都从 100% 基准计算, 不累乘跨屏比例.
    // ImGui 另按帧缓冲密度栅格化字形. 此处只缩放布局, 不变换 GLFW 的指针位置.
    static void ApplyWorkspaceStyle(float contentScale)
    {
        constexpr float BaseSize = 16.f;
        auto &style = ImGui::GetStyle();
        const float size = std::round(BaseSize * std::clamp(contentScale, 0.75f, 5.f));
        if (size == style.FontSizeBase)
        {
            return;
        }
        style = ImGuiStyle{};
        style.FontSizeBase = size;
        style.WindowPadding = {10, 9};
        style.FramePadding = {6, 4};
        style.ItemSpacing = {8, 5};
        style.ItemInnerSpacing = {5, 4};
        style.IndentSpacing = 16;
        style.FrameRounding = style.GrabRounding = style.TabRounding = 3;
        style.PopupRounding = 4;
        style.ScrollbarSize = 13;
        style.ScrollbarRounding = 4;
        style.SeparatorTextPadding = {0, 5};
        style.SeparatorTextBorderSize = 1;
        style.TabBarOverlineSize = 2;
        style.DisabledAlpha = 0.54f;
        style.ScaleAllSizes(size / BaseSize);

        // 颜色由 UI Shader 作一次 sRGB 解码. 弹层使用实底, 保留字形自身的覆盖率.
        auto &c = style.Colors;
        const ImVec4 accent{0.27f, 0.82f, 0.88f, 1};
        const ImVec4 hover{0.17f, 0.31f, 0.35f, 1};
        const ImVec4 down{0.10f, 0.38f, 0.44f, 1};
        c[ImGuiCol_Text] = {0.91f, 0.93f, 0.95f, 1};
        c[ImGuiCol_TextDisabled] = {0.61f, 0.66f, 0.70f, 1};
        c[ImGuiCol_WindowBg] = {0.135f, 0.15f, 0.17f, 1};
        c[ImGuiCol_PopupBg] = {0.17f, 0.19f, 0.215f, 1};
        c[ImGuiCol_TitleBg] = c[ImGuiCol_MenuBarBg] = c[ImGuiCol_Tab] = c[ImGuiCol_TabDimmed] =
            c[ImGuiCol_TitleBgCollapsed] = {0.085f, 0.098f, 0.115f, 1};
        c[ImGuiCol_TabDimmedSelected] = c[ImGuiCol_TabSelected] = c[ImGuiCol_TitleBgActive] =
            {0.20f, 0.23f, 0.26f, 1};
        c[ImGuiCol_TabSelectedOverline] = c[ImGuiCol_NavCursor] = c[ImGuiCol_InputTextCursor] =
            c[ImGuiCol_CheckMark] = c[ImGuiCol_SliderGrabActive] = c[ImGuiCol_SeparatorActive] = accent;
        c[ImGuiCol_FrameBg] = c[ImGuiCol_ScrollbarBg] = {0.078f, 0.09f, 0.106f, 1};
        c[ImGuiCol_Button] = {0.22f, 0.27f, 0.31f, 1};
        c[ImGuiCol_Border] = c[ImGuiCol_Separator] = {0.26f, 0.29f, 0.33f, 1};
        c[ImGuiCol_ScrollbarGrab] = {0.34f, 0.38f, 0.42f, 1};
        c[ImGuiCol_Header] = {0.10f, 0.32f, 0.37f, 1};
        c[ImGuiCol_FrameBgHovered] = c[ImGuiCol_ButtonHovered] = c[ImGuiCol_HeaderHovered] =
            c[ImGuiCol_TabHovered] = hover;
        c[ImGuiCol_HeaderActive] = c[ImGuiCol_ButtonActive] = c[ImGuiCol_FrameBgActive] = down;
        c[ImGuiCol_SeparatorHovered] = c[ImGuiCol_SliderGrab] = c[ImGuiCol_ScrollbarGrabHovered] =
            c[ImGuiCol_TabDimmedSelectedOverline] = {0.28f, 0.61f, 0.67f, 1};
        c[ImGuiCol_ScrollbarGrabActive] = accent;
        c[ImGuiCol_TextSelectedBg] = c[ImGuiCol_DockingPreview] = {0.12f, 0.62f, 0.70f, 0.5f};
    }

    std::optional<Core::BoundedText> GlfwPlatform::Attach(Platform::DeviceHost &host, bool interactive)
    {
        // 借用时记录宿主发布边界, 之后才创建 context 并将新回调接入本会话.
        auto *window = Platform::Detail::GlfwAccess::Borrow(host, &m_InputBoundary);
        if (window == nullptr)
        {
            return Core::BoundedText("Editor initialization requires a ready host on its owner thread");
        }
        if (ImGui::GetCurrentContext() != nullptr)
        {
            return Core::BoundedText("Editor initialization found an active ImGui context");
        }
        if (!IMGUI_CHECKVERSION())
        {
            return Core::BoundedText("Editor ImGui version or data layout mismatch");
        }

        m_Context = ImGui::CreateContext();
        auto &io = ImGui::GetIO();
        // 布局和面板停靠限于主窗口. 禁用 ImGui 的当前目录读写, 由本机设置路径提供布局.
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable | ImGuiConfigFlags_NavEnableKeyboard;
        // 会话自行跟随宿主发布的内容缩放. 关闭 ImGui 的第二次缩放, 首次有效观察前使用基准样式.
        io.ConfigDpiScaleFonts = false;
        ApplyWorkspaceStyle(1.f);
        io.IniFilename = nullptr;

        // 宿主回调已安装. 官方 backend 负责串接和恢复, 保留宿主 user pointer.
        if (!ImGui_ImplGlfw_InitForOther(window, true))
        {
            return Core::BoundedText("Editor GLFW input adapter initialization failed");
        }
        m_Host = &host;
        m_Window = window;
        m_Interactive = interactive;
        if (!m_Interactive)
        {
            // 在查询本机布局路径前返回, 使保存入口也保持空路径. 宿主仍接收尺寸与关闭通知.
            // 此处关闭 ImGui 的交互事件, EventsSinceAttach 另行隔离领域快捷键和视口手势.
            io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
            io.SetAppAcceptingEvents(false);
            return std::nullopt;
        }
        // 当前会话独占 ImGui context, GLFW 的 user pointer 仍归宿主. 在官方回调之前取原生消息时间,
        // 避免处理按键或鼠标时的其它窗口调用改变观察值. 官方回调照常先转给宿主, 再写入 ImGui.
        m_Received.reserve(Platform::InputEventCapacity);
        m_Published.reserve(Platform::InputEventCapacity);
        io.UserData = this;
        glfwSetKeyCallback(window, [](GLFWwindow *source, int key, int scan, int action, int mods)
        {
            const auto time = static_cast<std::uint32_t>(GetMessageTime());
            const int before = ImGui::GetCurrentContext()->InputEventsQueue.Size;
            ImGui_ImplGlfw_KeyCallback(source, key, scan, action, mods);
            if (action == GLFW_PRESS && (key == GLFW_KEY_ENTER || key == GLFW_KEY_KP_ENTER ||
                                         key == GLFW_KEY_SPACE || key == GLFW_KEY_ESCAPE))
            {
                static_cast<GlfwPlatform *>(ImGui::GetIO().UserData)->ObservePress(time, before, false);
            }
        });
        glfwSetMouseButtonCallback(window, [](GLFWwindow *source, int button, int action, int mods)
        {
            const auto time = static_cast<std::uint32_t>(GetMessageTime());
            const int before = ImGui::GetCurrentContext()->InputEventsQueue.Size;
            ImGui_ImplGlfw_MouseButtonCallback(source, button, action, mods);
            if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
            {
                static_cast<GlfwPlatform *>(ImGui::GetIO().UserData)->ObservePress(time, before, true);
            }
        });
        try
        {
            // 布局只与最近项目共用目录定位和文件替换流程, 各自的读取上限及失败处理相互独立.
            m_WorkspacePath = UserSettingsPath(L"imgui.ini");
            LoadWorkspaceLayout(m_WorkspacePath);
        }
        catch (const std::exception &)
        {
            // 布局路径及读取只影响本机设置, 默认布局仍可用于本次会话.
        }
        return std::nullopt;
    }

    Platform::Detail::GlfwAccess::InputBoundary GlfwPlatform::CurrentInputBoundary() const noexcept
    {
        // 接入时保存的 m_InputBoundary 用于排除旧会话事件. 此处另读当前值, 保留接入时的分界.
        Platform::Detail::GlfwAccess::InputBoundary boundary;
        [[maybe_unused]] const auto *window = Platform::Detail::GlfwAccess::Borrow(*m_Host, &boundary);
        assert(window == m_Window);
        return boundary;
    }

    ActivationTime PendingActivationTime(std::uint64_t &publishedSequence, std::uint64_t &completedWaits) noexcept
    {
        // 只有交互会话安装输入回调. 固定布局不接收原生按下, 也不借用别的窗口的排队状态.
        const auto *platform = static_cast<const GlfwPlatform *>(ImGui::GetIO().UserData);
        if (!platform)
        {
            publishedSequence = completedWaits = 0;
            return {};
        }
        const auto boundary = platform->CurrentInputBoundary();
        publishedSequence = boundary.publishedSequence;
        completedWaits = boundary.completedWaits;
        // 键盘和鼠标独立交接. 无关的投递消息也会置 QS_POSTMESSAGE, 不能据此拒绝同刻度的新点击.
        constexpr auto posted = QS_POSTMESSAGE | QS_ALLPOSTMESSAGE;
        const auto tick = GetTickCount64();
        const auto pending = HIWORD(GetQueueStatus(QS_KEY | QS_MOUSEBUTTON | posted));
        const auto waiting = [pending](UINT message)
        {
            // 仅查看指定类别的投递消息. 不取走事件, 不请求分派同步发送的窗口消息.
            MSG item{};
            return (pending & posted) && PeekMessageW(&item, nullptr, message, message,
                                                      PM_NOREMOVE | PM_NOYIELD | PM_QS_POSTMESSAGE);
        };
        const bool key = (pending & QS_KEY) || waiting(WM_KEYDOWN) || waiting(WM_SYSKEYDOWN);
        const bool mouse = (pending & QS_MOUSEBUTTON) || waiting(WM_LBUTTONDOWN) || waiting(WM_LBUTTONDBLCLK);
        // GetQueueStatus 给出类别, 不提供积压消息的数量与先后. 有积压时将整个交接刻度划入旧侧.
        // 已派发到 ImGui 的按下另按事件序号识别, 即使这里采到空队列也要保留其归属.
        return {key ? tick + 1 : 0, mouse ? tick + 1 : 0};
    }

    // 消息时间和系统计数同用启动后的毫秒数. 取高字中的待派发类别, 用于区分同一刻度内的输入.
    // 不在呈现回执中泵消息, 宿主的下一批输入仍由原轮询或等待收集.
    void GlfwPlatform::ObserveUiSwap(bool firstDecision) noexcept
    {
        if (m_Interactive)
        {
            // 新决定请求等待时才调用 DwmFlush. 返回后采样的是线程时钟和消息队列,
            // 没有将桌面上某个按钮的可见时刻与本次窗口票据配对.
            m_WaitingForDesktop = firstDecision && FAILED(DwmFlush());
            // 交换本身仍然成立. 保留其输入边界供安全返回, 合成失败另行阻止批准决定.
            constexpr auto types = QS_KEY | QS_MOUSEBUTTON | QS_POSTMESSAGE | QS_ALLPOSTMESSAGE;
            const auto tick = GetTickCount64();
            const auto pending = HIWORD(GetQueueStatus(types));
            // 投递消息可能承载键盘或鼠标输入. 无法区分时两类都跳过本刻度, 不改动宿主的消息顺序.
            constexpr auto posted = QS_POSTMESSAGE | QS_ALLPOSTMESSAGE;
            // 新决定还要排除与交接同刻度的按下. 加一只提高可接受的最早消息时间, 不阻塞线程.
            // 即使队列此刻为空, 同一毫秒内已取走的消息与本次交接也无法按时间排序.
            m_SwapTime.keyboard = tick + (firstDecision || (pending & (posted | QS_KEY)) != 0);
            m_SwapTime.mouse = tick + (firstDecision || (pending & (posted | QS_MOUSEBUTTON)) != 0);
            m_QueuedAtSwap = m_Context->InputEventsQueue.Size;
        }
    }

    // 原生消息有时晚几轮才派发. 用 32 位无符号差还原本次按下的系统时间, 跨越低位回绕仍有效.
    // 每次按下也交给宿主. 超过单批容量时宿主会拒绝发布, 不扩容或保留不完整的下一批.
    void GlfwPlatform::ObservePress(std::uint32_t messageTime, int before, bool mouse) noexcept
    {
        const int queued = m_Context->InputEventsQueue.Size;
        if (queued <= before || m_Received.size() >= Platform::InputEventCapacity)
        {
            return;
        }
        const auto now = GetTickCount64();
        const auto age = static_cast<std::uint32_t>(now) - messageTime;
        // 官方回调先同步修饰键, 最后提交本次按下. 若只更新了修饰键, 仍保留原有排队位置给交换回执.
        // 两个计数都按回调时刻保存. 布局前等待可能已经结束, 多次派发的按下也可能只借给同一轮布局.
        const auto boundary = CurrentInputBoundary();
        m_Received.push_back({age <= now ? now - age : 0, queued, mouse, m_Context->InputEventsQueue.back().EventId,
                              boundary.publishedSequence, boundary.completedWaits});
    }

    std::optional<int> GlfwPlatform::TakeQueuedAtSwap() noexcept
    {
        return std::exchange(m_QueuedAtSwap, std::nullopt);
    }

    ActivationInput GlfwPlatform::TakeActivations() noexcept
    {
        // 归还上次借出的存储后交换两批. 后续回调只追加到接收区, 不会改变面板正借读的记录.
        m_Published.clear();
        m_Published.swap(m_Received);
        return {m_SwapTime, m_Published, m_WaitingForDesktop};
    }

    std::span<const Platform::InputEvent>
    GlfwPlatform::EventsSinceAttach(const Platform::HostFrameInput &input) const noexcept
    {
        // 已在接入前发布的批次可能仍被调用者借用, 其中没有本会话的动作输入.
        if (!m_Interactive || input.sequence <= m_InputBoundary.publishedSequence)
        {
            return {};
        }
        if (input.sequence - m_InputBoundary.publishedSequence == 1)
        {
            // 首次发布可能同时含旧会话在 Wait 中积累的事件和新回调. 仅略过接入前的前缀.
            return input.events.subspan(std::min(m_InputBoundary.pendingCount, input.events.size()));
        }
        return input.events;
    }

    void GlfwPlatform::DiscardInput(bool focused)
    {
        // 先关闭交互事件入队, 再清掉旧队列和已应用的键鼠状态.
        auto &io = ImGui::GetIO();
        io.SetAppAcceptingEvents(false);
        io.ClearEventsQueue();
        m_Received.clear();
        io.ClearInputKeys();
        io.ClearInputMouse();
        // 固定版本的 ClearInputMouse 保留点击历史. 中断多击序列, 独立于恢复帧的时间步长.
        constexpr double expiredClickTime = -std::numeric_limits<double>::infinity();
        std::ranges::fill(io.MouseClickedTime, expiredClickTime);
        std::ranges::fill(io.MouseReleasedTime, expiredClickTime);
        std::ranges::fill(io.MouseClickedLastCount, 0);
        // 活动项和拖放载荷由 context 单独维护, 随输入失效一起清理.
        ImGui::ClearActiveID();
        ImGui::ClearDragDrop();
        // 焦点通知独立于键鼠入队开关, 用发布末值重建当前焦点事实.
        io.AddFocusEvent(focused);
    }

    void GlfwPlatform::ResumeInput()
    {
        if (!m_Interactive)
        {
            return;
        }
        // 归还可能把指针移回捕获前的位置, GLFW 可以过滤重复坐标通知.
        // 在下一批事件前采样一次实际逻辑位置, 专供 ImGui 建立命中基线.
        Platform::LogicalPoint position;
        glfwGetCursorPos(m_Window, &position.x, &position.y);
        auto &io = ImGui::GetIO();
        io.SetAppAcceptingEvents(true);
        io.AddMousePosEvent(static_cast<float>(position.x), static_cast<float>(position.y));
    }

    void GlfwPlatform::BeginFrame(const Platform::WindowState &window, bool resumed, bool reservePrimary)
    {
        // GLFW backend 会覆盖 IO 中的尺寸与像素比. 先保留上一帧布局的度量,
        // 再让 backend 更新时间和窗口状态, 本轮布局最终采用宿主发布的值.
        auto &io = ImGui::GetIO();
        const auto previousSize = io.DisplaySize;
        const auto previousPixels = io.DisplayFramebufferScale;
        const float previousFont = ImGui::GetStyle().FontSizeBase;
        ImGui_ImplGlfw_NewFrame();
        const auto width = static_cast<float>(window.clientSizeLogical.width);
        const auto height = static_cast<float>(window.clientSizeLogical.height);
        // 以纵向内容缩放决定行高和统一字号. 无效观察保留上次样式, 两轴像素比例仍按本轮尺寸更新.
        const auto scale = window.contentScale.y;
        if (std::isfinite(scale) && scale > 0)
        {
            ApplyWorkspaceStyle(scale);
        }
        io.DisplaySize = {width, height};
        io.DisplayFramebufferScale = {
            width > 0.0f ? static_cast<float>(window.framebufferSizePixels.width) / width : 1.0f,
            height > 0.0f ? static_cast<float>(window.framebufferSizePixels.height) / height : 1.0f};
        if (resumed)
        {
            // backend 已更新自己的时钟, 恢复首帧沿用它的启动步长.
            io.DeltaTime = 1.0f / 60.0f;
        }
        // GLFW 已把同一次按下送给两条队列. 点选只用宿主的事件坐标, 在 NewFrame 分批消费前
        // 去掉 ImGui 的主键边沿, 否则画布外取消仍会激活原处控件. 跨帧松开时按钮一直为抬起态,
        // AddMouseButtonEvent 会过滤重复的抬起, 不影响下一次独立按下.
        auto &queue = m_Context->InputEventsQueue;
        if (reservePrimary && !queue.empty())
        {
            // 主键边沿连同它的原生记录一并移除, 其后的键盘按下仍要指向压缩后的相同事件.
            std::erase_if(m_Received, [](const NativePress &press) { return press.mouse; });
            auto next = m_Received.begin();
            int retained = 0;
            for (int i = 0; i < queue.Size; ++i)
            {
                const auto &event = queue[i];
                if (event.Type != ImGuiInputEventType_MouseButton || event.MouseButton.Button != ImGuiMouseButton_Left)
                {
                    queue[retained++] = event;
                }
                if (next != m_Received.end() && next->queued == i + 1)
                {
                    next->queued = retained;
                    ++next;
                }
            }
            queue.resize(retained);
        }
        // 使用 Session 已选定的 atlas 模式, 在布局之前推进固定 ImGui 的帧内状态.
        ImGui::NewFrame();

        // 单行框保留的横向偏移按旧字号和框宽计算. 只在度量变化时从行首重新跟随插入点,
        // 让 InputTextEx 用本轮实际框宽调整滚动, 保留字符, 选择方向和撤销栈.
        if (previousFont != ImGui::GetStyle().FontSizeBase || previousSize.x != width || previousSize.y != height ||
            previousPixels.x != io.DisplayFramebufferScale.x || previousPixels.y != io.DisplayFramebufferScale.y)
        {
            // NewFrame 已处理输入失效. 只借用仍与活动 ID 匹配的编辑状态, 不重新激活失焦的控件.
            auto *input = ImGui::GetInputTextState(ImGui::GetActiveID());
            if (input && !(input->Flags & ImGuiInputTextFlags_Multiline))
            {
                input->Scroll.x = 0.f;
                input->CursorFollow = true;
                input->CursorAnimReset();
            }
        }
    }
}
