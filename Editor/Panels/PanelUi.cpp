#include "PanelUi.hpp"

#include <algorithm>
#include <charconv>

#include <imgui.h>
#include <imgui_internal.h>

/// @file
/// @brief 面板按剩余宽度排列控件. 外部文本绕开 ImGui 标签解析, 业务值由调用者持有.

namespace Physara::Editor::Detail::PanelUi
{
    // 同一段正文每轮只绘制一次. 展开时改向弹层输出, 预览按钮留在原面板.
    Report::Report(const char *id, int rows)
    {
        ImGui::PushID(id);
        if (ImGui::SmallButton("..."))
        {
            ImGui::OpenPopup("Details");
        }
        Tooltip("Show full status");
        ImGui::SameLine();
        m_Height = ImGui::GetTextLineHeightWithSpacing() * rows - ImGui::GetStyle().ItemSpacing.y;
        const auto em = ImGui::GetFontSize();
        const auto extent = ImGui::GetMainViewport()->Size;
        ImGui::SetNextWindowSize({std::min(27.f * em, extent.x * 0.9f), std::min(13.f * em, extent.y * 0.8f)});
        m_Expanded = ImGui::BeginPopup("Details", ImGuiWindowFlags_NoResize);
        if (!m_Expanded)
        {
            // 预览只裁剪正文. 滚轮和手势仍交给外层面板, 长文在独立弹层内滚动.
            ImGui::BeginChild("Preview", {0.f, m_Height}, 0, ImGuiWindowFlags_NoInputs |
                ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoBackground);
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

    // 弹层有独立的内容区. 按主窗口限制行宽, 避免从被裁剪的窄栏继承可用宽度.
    void Tooltip(std::string_view display)
    {
        if (!display.empty() && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled) && ImGui::BeginTooltip())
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
