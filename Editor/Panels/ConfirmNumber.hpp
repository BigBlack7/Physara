#pragma once

/// @file
/// @brief 物理设置的数值草稿只在 Enter 时解析. 值域与事务由对应字段的所有者决定.

#include <array>
#include <charconv>
#include <cmath>
#include <optional>
#include <string_view>

#include "PanelUi.hpp"

namespace Physara::Editor::Detail
{
    /// @brief 确认时消费整个有限数字, 失败写入本轮控件诊断. Parsed 可在窄化前保留更宽的表示.
    /// @param label 当前 ID 作用域内唯一的固定字段名, 也用于标明解析失败的字段.
    /// @param current 已接受的显示单位值. 缺值时 hint 仅作提示, 不作为待解析数字.
    /// @param input 本轮全局字段共用的回执. Enter 只结束文字输入, 解析和领域校验仍可拒绝.
    /// @return 尚未确认或解析失败时返回空. 调用方只在有值时提交, 并在本轮显示解析错误.
    template <class Display, class Parsed = Display>
    std::optional<Parsed> ConfirmNumber(const char *label, std::optional<Display> current,
                                        PanelUi::LineConfirmation &input, const char *hint = nullptr)
    {
        constexpr std::size_t limit = 62;
        // 与单行粘贴共用字节上限. 留出的一个码点可使键入过长时的缓冲仍能被下方长度检查拒绝.
        std::array<char, limit + 5> draft{};
        if (current)
        {
            std::to_chars(draft.data(), draft.data() + draft.size() - 1, *current);
        }
        if (!PanelUi::ConfirmLine(PanelUi::Field(label).c_str(), current ? nullptr : hint, draft, input))
        {
            return std::nullopt;
        }
        const std::string_view number(draft.data());
        const auto *end = number.data() + number.size();
        const auto *start = number.data() + (number.starts_with('+') ? 1 : 0);
        Parsed value{};
        const auto parsed = std::from_chars(start, end, value);
        if (number.size() > limit || number.starts_with("+-") ||
            parsed.ec != std::errc{} || parsed.ptr != end || !std::isfinite(value))
        {
            input.error.emplace(label).Append(" requires one complete finite number.");
            return std::nullopt;
        }
        return value;
    }
}
