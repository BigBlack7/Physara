#include "PanelUi.hpp"

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <utility>

#include <imgui.h>
#include <imgui_internal.h>

/// @file
/// @brief 按 ImGui 事件顺序判断激活来源, 按剩余宽度排列控件. 外部文本绕开标签解析, 业务值由调用者持有.

namespace Physara::Editor::Detail::PanelUi
{
    // 只看指定前缀中能发起决定的按下. 松开由原控件配对, 不把同轮后续的新按下算进旧前缀.
    static bool HasActivation(const ImVector<ImGuiInputEvent> &events, int count) noexcept
    {
        for (int i = 0; i < count; ++i)
        {
            const auto &event = events[i];
            if (event.Type == ImGuiInputEventType_MouseButton && event.MouseButton.Down &&
                event.MouseButton.Button == ImGuiMouseButton_Left)
            {
                return true;
            }
            if (event.Type == ImGuiInputEventType_Key && event.Key.Down)
            {
                const auto key = event.Key.Key;
                if (key == ImGuiKey_Enter || key == ImGuiKey_KeypadEnter || key == ImGuiKey_Space ||
                    key == ImGuiKey_Escape || key == ImGuiKey_GamepadFaceDown || key == ImGuiKey_GamepadFaceRight)
                {
                    return true;
                }
            }
        }
        return false;
    }

    void RetiredActivations::CaptureQueue(bool targetChanged) noexcept
    {
        if (targetChanged)
        {
            m_Pending = PendingActivationTime(m_PublishedAtChange, m_WaitsAtChange);
        }
        // 未消费的迟到按下已被本次采样的整段队列覆盖.
        m_Late.clear();
        const auto &queue = ImGui::GetCurrentContext()->InputEventsQueue;
        // 视口可能在派发前移除主键事件. 用原事件序号而非队列下标, 无符号差也覆盖队列跨零的情况.
        m_First = queue.empty() ? 0 : queue.front().EventId;
        m_Count = queue.empty() ? 0 : queue.back().EventId - m_First + 1;
    }

    RetiredPress RetiredActivations::Pressed(const ActivationInput &input)
    {
        const auto &context = *ImGui::GetCurrentContext();
        const auto &events = context.InputEventsTrail;
        const auto &queue = context.InputEventsQueue;
        // 新派发的记录只借到本轮. 即使 NewFrame 尚未消费这次按下, 也须先记住落在旧侧的序号.
        for (const auto &press : input.presses)
        {
            // 交接后一次等待即可派发完旧消息, 即使下一次轮询把等待内外的按下一起发布.
            // 回调时任一计数前进即可区分同刻度的新按下. 已在旧前缀中的事件始终按原序号隔离.
            if (press.publishedSequence <= m_PublishedAtChange && press.completedWaits <= m_WaitsAtChange &&
                press.tick < (press.mouse ? m_Pending.mouse : m_Pending.keyboard) &&
                press.eventId - m_First >= m_Count)
            {
                m_Late.push_back(press.eventId);
            }
        }
        RetiredPress blocked;
        if (!m_Count && m_Late.empty())
        {
            return blocked;
        }
        // 迟到的旧按下可能排在新输入之后. 逐个检查本帧消费的事件, 避免把两者之间的输入一并拦截.
        const auto retired = [&](std::uint32_t id)
        {
            return id - m_First < m_Count || std::ranges::find(m_Late, id) != m_Late.end();
        };
        const auto gamepad = context.IO.ConfigNavSwapGamepadButtons ? ImGuiKey_GamepadFaceRight :
                                                                      ImGuiKey_GamepadFaceDown;
        bool freshNavigation = false;
        for (const auto &event : events)
        {
            if (event.Type == ImGuiInputEventType_MouseButton && event.MouseButton.Down &&
                event.MouseButton.Button == ImGuiMouseButton_Left)
            {
                blocked.mouse = retired(event.EventId);
            }
            if (event.Type == ImGuiInputEventType_Key && event.Key.Down &&
                (event.Key.Key == ImGuiKey_Space || event.Key.Key == ImGuiKey_Enter ||
                 event.Key.Key == ImGuiKey_KeypadEnter || event.Key.Key == gamepad))
            {
                const bool old = retired(event.EventId);
                blocked.navigation |= old;
                freshNavigation |= !old;
            }
        }
        // ImGui 将空格和回车归并到同一导航目标. 同时收到有效确认时, 目标仍可激活一次.
        blocked.navigation = blocked.navigation && !freshNavigation;
        if (queue.empty() || queue.front().EventId - m_First >= m_Count)
        {
            m_Count = 0;
        }
        // 用剩余队列的首尾序号判断是否还需追踪. 无符号差允许序号回绕, 中间移除事件留下的空缺不影响范围.
        std::erase_if(m_Late, [&](std::uint32_t id)
        {
            return queue.empty() || id - queue.front().EventId > queue.back().EventId - queue.front().EventId;
        });
        return blocked;
    }

    // NewFrame 可能把同批按下和松开分到多轮. InputEventsTrail 是已消费的部分,
    // InputEventsQueue 是剩余部分. 按全部事件扣减旧前缀, 只用其中的激活按下阻止当前决定.
    bool ActivationBoundary::PreviousActivation(std::optional<int> queuedAtSwap, const ActivationInput &input,
                                                bool decision) noexcept
    {
        const auto &context = *ImGui::GetCurrentContext();
        const auto &events = context.InputEventsTrail;
        const bool visible = !ImGui::GetCurrentWindow()->Hidden;
        // 上轮的绘制状态只供这次判断. 本轮未调用 Button 时不能向下一轮传递更早的常亮记录.
        const bool drewEnabled = std::exchange(m_DrewEnabled, false);
        // 回执只对应上一轮. 初次测量或中断后的首次布局不能借用别的窗口内容取得资格.
        // 连续可用时保留最初的分界, 后续交换不把积压的新输入重新划为旧输入.
        if (!visible || m_LastLayout != context.FrameCount - 1)
        {
            m_Phase = decision ? Phase::Preview : Phase::Showing;
            m_PreviewTicket = 0;
        }
        else if (decision && Presented() && queuedAtSwap && !drewEnabled)
        {
            // 忙碌或其它输入阻断时也会画出禁用按钮. 恢复后仍须先交付一次可用状态.
            m_Phase = Phase::Showing;
        }
        else if (!Presented() && queuedAtSwap)
        {
            // 首次交换返回时桌面仍可能是旧内容. 同一目标要在预览绘制完成后再交换并通过合成等待.
            // 共用窗口可能先完成另一个面板的旧预览. 零票据的普通交换也不能解除本目标的等待.
            const auto [ticket, completed] = input.decision;
            if (!decision || (m_Phase == Phase::Showing && drewEnabled && ticket > m_PreviewTicket &&
                              !input.waitingForDesktop))
            {
                // 预览的完成值只允许转入 Showing. 决定按钮用随后常亮布局的交换划分输入,
                // 该次交换之前的按下即使晚到也仍属于旧输入. 普通操作只取首次交换.
                m_Phase = Phase::Presented;
                m_QueuedBeforeStep = *queuedAtSwap;
                m_FirstSwap = input.swap;
            }
            else if (!ticket || input.waitingForDesktop)
            {
                m_Phase = Phase::Preview;
                m_PreviewTicket = 0;
            }
            else if (!m_PreviewTicket)
            {
                // 连续的非零票据保留首张, 避免每轮都追赶新提交. 普通交换清除预览, 缺回执则保留.
                m_PreviewTicket = ticket;
            }
            else if (ticket > m_PreviewTicket && completed >= m_PreviewTicket)
            {
                // 此处记录覆盖预览的这次交换, 不能同时把它当作常亮按钮的交换.
                // 本轮允许绘制常亮按钮. 如果仍被禁用或裁掉, 后续布局还要再等有效回执.
                m_Phase = Phase::Showing;
                m_PreviewTicket = ticket;
            }
        }
        m_LastLayout = visible ? context.FrameCount : -1;

        // 隐藏测量, 取得后取消或槽忙仍可推进 UI. 尚无回执时整轮已消费的按下都不能交给新步骤.
        if (!Presented())
        {
            return HasActivation(events, events.Size);
        }
        // 回调可能晚于多次交换. 每个目标都用自己的首次回执判断同一条消息.
        // queued 与旧前缀起点相同, 取较远的位置即可. 两段相加会重复扣除仍在队列中的输入.
        for (const auto &press : input.presses)
        {
            if (press.tick < (press.mouse ? m_FirstSwap.mouse : m_FirstSwap.keyboard))
            {
                m_QueuedBeforeStep = std::max(m_QueuedBeforeStep, press.queued);
            }
        }
        const int count = std::min(m_QueuedBeforeStep, events.Size);
        m_QueuedBeforeStep -= count;
        return HasActivation(events, count);
    }

    // 预览时仍由同一按钮占位. 移除导航候选会让默认焦点落到改名或取消上, 改变 Enter 的目标.
    // 降低亮度只影响本轮绘制. 在绘制按钮前取得的预览回执, 不表示常亮画面已显示.
    bool ActivationBoundary::Button(const char *label, float width)
    {
        const bool enabled = !(ImGui::GetCurrentContext()->CurrentItemFlags & ImGuiItemFlags_Disabled);
        const bool dim = m_Phase == Phase::Preview && enabled;
        if (dim)
        {
            const auto &style = ImGui::GetStyle();
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, style.Alpha * style.DisabledAlpha);
        }
        const bool pressed = ImGui::Button(label, {width, 0.f});
        if (dim)
        {
            ImGui::PopStyleVar();
        }
        m_DrewEnabled = enabled && !dim && ImGui::IsItemVisible();
        return Presented() && pressed;
    }

    // 单行 InputText 在字符回调之前就会丢弃制表符, 替换换行, 插入时还可能截短 UTF-8.
    // 在控件实际读取时只取一次原文, 按替换选区后的字节数和原始字符判断整次粘贴能否无损完成.
    static bool FitsPaste(const ImGuiInputTextState &state, const char *text, int limit)
    {
        // 此版本的选区端点和 TextLen 都以 UTF-8 字节计. 反向选区也会被整段替换.
        const int selected = std::abs(state.GetSelectionEnd() - state.GetSelectionStart());
        const int available = limit - (state.TextLen - selected);
        const std::string_view value(text);
        if (available < 0 || value.size() > static_cast<std::size_t>(available))
        {
            return false;
        }
        const auto *end = text + value.size();
        while (text < end)
        {
            unsigned int code{};
            const int count = ImTextCharFromUtf8(&code, text, end);
            // 解码器可能用替代字符消费坏字节. 回编码后还须与原始字节相同.
            char encoded[5]{};
            if (code < 0x20 || code == 0x7f || count <= 0 || ImTextCharToUtf8(encoded, code) != count ||
                !std::equal(text, text + count, encoded))
            {
                return false;
            }
            text += count;
        }
        return true;
    }

    // 仅在一个同步 InputText 调用内接管剪贴板. 读写共用平台上下文, 转给原回调之前即恢复全部入口.
    class LineClipboard final
    {
    public:
        explicit LineClipboard(int limit) : m_Limit(limit)
        {
            m_IO.Platform_ClipboardUserData = this;
            m_IO.Platform_GetClipboardTextFn = [](ImGuiContext *context) -> const char *
            {
                auto &guard = Restore(context);
                const char *value = guard.m_Read ? guard.m_Read(context) : nullptr;
                if (value && *value)
                {
                    guard.accepted = FitsPaste(context->InputTextState, value, guard.m_Limit);
                    if (!*guard.accepted)
                    {
                        return nullptr;
                    }
                }
                return value;
            };
            if (m_Write)
            {
                m_IO.Platform_SetClipboardTextFn = [](ImGuiContext *context, const char *value)
                {
                    Restore(context).m_Write(context, value);
                };
            }
        }

        ~LineClipboard() { Reset(); }
        LineClipboard(const LineClipboard &) = delete;
        LineClipboard &operator=(const LineClipboard &) = delete;

        std::optional<bool> accepted; ///< 没有实际读取非空文字时为空.

    private:
        // 原回调可能读取自己的用户数据. 在转发前撤下临时入口, 局部 guard 仍存活到同步调用结束.
        static LineClipboard &Restore(ImGuiContext *context)
        {
            auto &guard = *static_cast<LineClipboard *>(context->PlatformIO.Platform_ClipboardUserData);
            guard.Reset();
            return guard;
        }

        void Reset() noexcept
        {
            m_IO.Platform_GetClipboardTextFn = m_Read;
            m_IO.Platform_SetClipboardTextFn = m_Write;
            m_IO.Platform_ClipboardUserData = m_Data;
        }

        ImGuiPlatformIO &m_IO = ImGui::GetPlatformIO();
        decltype(ImGuiPlatformIO::Platform_GetClipboardTextFn) m_Read = m_IO.Platform_GetClipboardTextFn;
        decltype(ImGuiPlatformIO::Platform_SetClipboardTextFn) m_Write = m_IO.Platform_SetClipboardTextFn;
        void *m_Data = m_IO.Platform_ClipboardUserData;
        int m_Limit;
    };

    bool InputLine(const char *id, const char *hint, std::span<char> buffer, bool &rejected, bool selectAll)
    {
        const auto flags = ImGuiInputTextFlags_EnterReturnsTrue | (selectAll ? ImGuiInputTextFlags_AutoSelectAll : 0);
        // 只有实际消费粘贴时才读平台原文. 也覆盖同轮激活并立即粘贴的控件.
        LineClipboard clipboard(static_cast<int>(buffer.size()) - 5);
        const bool enter = ImGui::InputTextWithHint(id, hint, buffer.data(), buffer.size(), flags);
        // 全局框每帧由已接受值初始化. ImGui 仅回写旧稿也会标记 IsItemEdited,
        // 只有输入状态中的实际增删才能解除拒绝, 否则 Enter 会误交粘贴前的草稿.
        const auto *input = ImGui::GetInputTextState(ImGui::GetItemID());
        rejected = clipboard.accepted ? !*clipboard.accepted : rejected && !(input && input->EditedThisFrame);
        return enter;
    }

    bool ConfirmLine(const char *id, const char *hint, std::span<char> buffer,
                     LineConfirmation &result, bool selectAll)
    {
        // 每个正文窗口至多有一个活动草稿. 只保留一个拒绝标记, 不为历次文档和资产代累积条目.
        auto &storage = *ImGui::GetStateStorage();
        const auto key = ImHashStr("Physara.RejectedPaste");
        const auto field = ImGui::GetID(id);
        const auto previous = static_cast<ImGuiID>(storage.GetInt(key));
        // 离开全局字段即放弃未确认的输入. 同名字段再次激活时, 旧拒因不能锁住新稿.
        bool rejected = previous == field && ImGui::GetActiveID() == field;
        const bool enter = InputLine(id, hint, buffer, rejected, selectAll);
        if (rejected || previous == field)
        {
            storage.SetInt(key, rejected && ImGui::IsItemActive() ? static_cast<int>(field) : 0);
        }
        if (rejected)
        {
            result.error.emplace("Paste rejected. Use one complete line within the field limit.");
            return false;
        }
        result.entered |= enter;
        return enter;
    }

    // 详情按钮仍按完整控件栈配对按下和释放. 指定固定槽时, 弹窗只按用途复用, 不为每次刷新新建窗口.
    static bool BeginReportDetails(unsigned previewId, bool clicked)
    {
        if (!previewId)
        {
            if (clicked)
            {
                ImGui::OpenPopup("Details");
            }
            return ImGui::BeginPopup("Details", ImGuiWindowFlags_NoResize);
        }

        const auto popup = ImHashStr("Details", 0, previewId);
        const auto &context = *ImGui::GetCurrentContext();
        const int level = context.BeginPopupStack.Size;
        // 先确认当前层确有这个弹窗, 再按深度读取打开记录. 其它层和同层的其它弹窗由各自的入口管理.
        // OpenPopup 保存了原按钮所在的 ID 栈顶. 文档, 来源或手势换代后先收起旧正文, 等待新的点击.
        if (ImGui::IsPopupOpen(popup, ImGuiPopupFlags_None) &&
            context.OpenPopupStack[level].OpenParentId != ImGui::GetCurrentWindow()->IDStack.back())
        {
            ImGui::ClosePopupToLevel(level, true);
        }
        if (clicked)
        {
            ImGui::OpenPopup(popup);
            // 复用窗口可能还记着上次的滚动位置. 只在打开时回顶, 正文更新时由 ImGui 按可滚动范围约束.
            ImGui::SetNextWindowScroll({0.f, 0.f});
        }
        // 数字 ID 入口需要显式带上 BeginPopup 的默认标志.
        return ImGui::BeginPopupEx(popup, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_AlwaysAutoResize |
                                          ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings);
    }

    // 同一段正文每轮只绘制一次. 展开时改向弹层输出, 预览按钮留在原面板.
    Report::Report(const char *id, int rows, unsigned previewId)
    {
        ImGui::PushID(id);
        const bool clicked = ImGui::SmallButton("...");
        Tooltip("Show full status");
        ImGui::SameLine();
        m_Height = ImGui::GetTextLineHeightWithSpacing() * rows - ImGui::GetStyle().ItemSpacing.y;
        const auto em = ImGui::GetFontSize();
        const auto extent = ImGui::GetMainViewport()->Size;
        ImGui::SetNextWindowSize({std::min(27.f * em, extent.x * 0.9f), std::min(13.f * em, extent.y * 0.8f)});
        m_Expanded = BeginReportDetails(previewId, clicked);
        m_Visible = m_Expanded;
        if (!m_Expanded)
        {
            // 预览只裁剪正文. 滚轮和手势仍交给外层面板, 长文在独立弹层内滚动.
            // BeginChild 返回 false 也要在析构时结束子窗口, 让外层仍按预留高度排版.
            constexpr auto flags = ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoScrollbar |
                                   ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoBackground;
            // 数字 ID 由调用方按父窗口分配. 字符串形式还会混入当前控件栈, 适用于作用域稳定的面板.
            m_Visible = previewId ? ImGui::BeginChild(previewId, {0.f, m_Height}, 0, flags) :
                                    ImGui::BeginChild("Preview", {0.f, m_Height}, 0, flags);
        }
        ImGui::PushTextWrapPos(0.f);
    }

    Report::~Report()
    {
        ImGui::PopTextWrapPos();
        if (m_Expanded)
        {
            ImGui::EndPopup();
            // 弹层有独立的布局光标. 在外层补回预览所占的高度, 防止后续字段上移.
            ImGui::Dummy({0.f, m_Height});
        }
        else
        {
            ImGui::EndChild();
        }
        ImGui::PopID();
    }

    // 带文字的分隔线只排一行. 标题过长时让普通文本负责折行, 保留相同的分组颜色.
    void Section(const char *label)
    {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4{0.60f, 0.86f, 0.89f, 1.f});
        if (ImGui::CalcTextSize(label).x <= ImGui::GetContentRegionAvail().x)
        {
            ImGui::SeparatorText(label);
        }
        else
        {
            ImGui::Separator();
            ImGui::TextWrapped("%s", label);
        }
        ImGui::PopStyleColor();
    }

    // 让同组短标签共用一列. 窄栏或长标签移到控件上方, 给输入和下拉箭头留出完整宽度.
    void Label(const char *label, float minEm)
    {
        const float width = ImGui::GetContentRegionAvail().x;
        const float column = std::min(width * 0.44f, 14.f * ImGui::GetFontSize());
        const bool inlineLabel = ImGui::CalcTextSize(label).x + ImGui::GetStyle().ItemSpacing.x <= column &&
                                 width - column >= minEm * ImGui::GetFontSize();
        const float start = ImGui::GetCursorPosX();
        if (inlineLabel)
        {
            ImGui::AlignTextToFramePadding();
        }
        ImGui::PushTextWrapPos(0.f);
        ImGui::TextUnformatted(label);
        ImGui::PopTextWrapPos();
        if (inlineLabel)
        {
            ImGui::SameLine(start + column);
        }
    }

    // 可见标签已单独排版. 宽度和换行不参与下一个控件的 ID, 跨帧仍能找到同一份草稿.
    std::string Field(const char *label, float minEm)
    {
        Label(label, minEm);
        ImGui::SetNextItemWidth(-1.f);
        return std::string("##") + label;
    }

    // 转义字面反斜杠, 避免原文与缺字或控制码的十六进制表示混淆.
    std::string Display(std::string_view text)
    {
        if (text.empty())
        {
            return {};
        }
        std::string display;
        display.reserve(text.size());
        auto *font = ImGui::GetFont();
        for (auto it = text.data(), end = it + text.size(); it != end;)
        {
            unsigned int codepoint = 0;
            const auto bytes = ImTextCharFromUtf8(&codepoint, it, end);
            if (codepoint == '\\')
            {
                display += "\\\\";
            }
            else if (codepoint >= 0x20 && !(codepoint >= 0x7f && codepoint <= 0x9f) &&
                     font->IsGlyphInFont(static_cast<ImWchar>(codepoint)))
            {
                display.append(it, bytes);
            }
            else
            {
                char digits[6]; // Unicode 标量至多需要六位十六进制数字.
                const auto converted = std::to_chars(digits, digits + sizeof(digits), codepoint, 16);
                display += "\\u{";
                display.append(digits, converted.ptr);
                display += '}';
            }
            it += bytes;
        }
        return display;
    }

    void Tooltip(std::string_view display)
    {
        // 禁用项也能解释不可用的原因. 延后显示的调用方需在原控件处自行选择悬停条件.
        if (!display.empty() && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        {
            ShowTooltip(display);
        }
    }

    // 弹层有独立的内容区. 按主窗口限制行宽, 避免从被裁剪的窄栏继承可用宽度.
    void ShowTooltip(std::string_view display)
    {
        if (!display.empty() && ImGui::BeginTooltip())
        {
            const float limit = std::min(36.f * ImGui::GetFontSize(), ImGui::GetMainViewport()->WorkSize.x * 0.8f);
            ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + limit);
            ImGui::TextUnformatted(display.data(), display.data() + display.size());
            ImGui::PopTextWrapPos();
            ImGui::EndTooltip();
        }
    }

    // 选择和键盘定位都由原控件处理, 单独绘制标签以保留字面后缀和稳定行高.
    bool SelectText(std::string_view display, bool selected, float height, float leadingWidth)
    {
        // 只偏移正文的绘制起点. 保留布局光标, 让 Selectable 从前置图像左侧开始命中.
        auto pos = ImGui::GetCursorScreenPos();
        pos.x += leadingWidth;
        const float line = ImGui::GetTextLineHeight();
        height = std::max(height, line);
        const bool clicked = ImGui::Selectable("##row", selected, 0, {0, height});
        if (ImGui::IsItemVisible() && !display.empty())
        {
            ImGui::GetWindowDrawList()->AddText({pos.x, pos.y + (height - line) * 0.5f},
                ImGui::GetColorU32(ImGuiCol_Text), display.data(), display.data() + display.size());
            const float width = ImGui::CalcTextSize(display.data(), display.data() + display.size()).x;
            if (width > ImGui::GetItemRectMax().x - pos.x)
            {
                Tooltip(display);
            }
        }
        return clicked;
    }

    // 预览区要扣除箭头和内边距. 先按组合框本身判断悬停, 再提交会替换上一项的文字.
    void ComboPreview(std::string_view display)
    {
        const auto width = ImGui::GetItemRectSize().x - ImGui::GetFrameHeight() - 2 * ImGui::GetStyle().FramePadding.x;
        if (ImGui::CalcTextSize(display.data(), display.data() + display.size()).x > width)
        {
            Tooltip(display);
        }
        if (ImGui::BeginComboPreview())
        {
            // 外层详情页允许折行. 预览只占控件的一行, 超出部分由预览矩形裁剪.
            ImGui::PushTextWrapPos(-1.f);
            ImGui::TextUnformatted(display.data(), display.data() + display.size());
            ImGui::PopTextWrapPos();
            ImGui::EndComboPreview();
        }
    }

    // 前缀保留可独立辨读的严重级别. 正文只按传入长度读取, 其中的百分号不参与格式化.
    void Issue(std::string_view text, bool warning)
    {
        ImGui::PushStyleColor(ImGuiCol_Text, warning ? ImVec4{0.97f, 0.86f, 0.46f, 1} : ImVec4{1, 0.56f, 0.60f, 1});
        const char *label = warning ? "[!] Warning" : "[x] Error";
        ImGui::TextWrapped("%s %.*s", label, static_cast<int>(text.size()), text.data());
        ImGui::PopStyleColor();
    }
}
