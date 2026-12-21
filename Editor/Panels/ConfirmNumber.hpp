#pragma once

/// @file
/// @brief 物理设置的数值草稿只在 Enter 时解析. 值域与事务由对应字段的所有者决定.

#include <array>
#include <charconv>
#include <cmath>
#include <optional>
#include <string_view>

#include <imgui.h>

#include <Core/Error.hpp>

#include "PanelUi.hpp"

namespace Physara::Editor::Detail
{
    /// @brief 确认时消费整个有限数字, 失败写入本轮控件诊断. Parsed 可在窄化前保留更宽的表示.
    /// @param label 当前 ID 作用域内唯一的固定字段名, 也用于标明解析失败的字段.
    /// @param current 已接受的显示单位值. 缺值时 hint 仅作提示, 不作为待解析数字.
    /// @return 尚未确认或解析失败时返回空. 调用方只在有值时提交, 并在本轮显示解析错误.
    template <class Display, class Parsed = Display>
    std::optional<Parsed> ConfirmNumber(const char *label, std::optional<Display> current,
                                        std::optional<Core::BoundedText> &error, const char *hint = nullptr)
    {
        std::array<char, 64> draft{};
        if (current)
        {
            std::to_chars(draft.data(), draft.data() + draft.size() - 1, *current);
        }
        constexpr auto flags = ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll;
        if (!ImGui::InputTextWithHint(PanelUi::Field(label).c_str(), current ? nullptr : hint,
                                      draft.data(), draft.size(), flags))
        {
            return std::nullopt;
        }
        const std::string_view number(draft.data());
        const auto *end = number.data() + number.size();
        const auto *start = number.data() + (number.starts_with('+') ? 1 : 0);
        Parsed value{};
        const auto parsed = std::from_chars(start, end, value);
        // 满缓冲区可能仅保存粘贴内容的前缀. 需要重新确认较短的数字.
        if (number.size() == draft.size() - 1 || number.starts_with("+-") ||
            parsed.ec != std::errc{} || parsed.ptr != end || !std::isfinite(value))
        {
            error.emplace(label).Append(" requires one complete finite number.");
            return std::nullopt;
        }
        return value;
    }
}
