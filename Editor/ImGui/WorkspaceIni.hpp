#pragma once

#include <string_view>

/// @file
/// @brief 固定版 ImGui 在构造停靠树前需要的本机输入检查.

namespace Physara::Editor::Detail
{
    /// @brief 在导入前检查节点编号, 父子顺序, 分支数, 深度和几何字段.
    /// 每棵树至多有一个带中央标记的叶节点. 分支节点不能带此标记.
    /// @param ini 借用本次读到的完整文件, 调用方已限制字节数并排除内嵌 NUL.
    /// @return 无停靠节也可通过. 窗口的实际停靠去向须在 ImGui 建树后另行核对.
    [[nodiscard]] bool ValidDockTree(std::string_view ini);

    /// @brief 在结构检查通过的原文上匹配旧版四页缺省布局.
    /// @return 仅匹配时跳过导入. 新版标记或额外记录都会让布局走普通恢复流程.
    [[nodiscard]] bool OriginalWorkspace(std::string_view ini);
}
