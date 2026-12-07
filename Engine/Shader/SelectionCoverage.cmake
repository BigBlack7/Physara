# 由正式包规则提供最终模块字节摘要. 一张每配置的表随 Renderer 编译并独立于部署位置.
file(STRINGS "${coverageRoster}" roles)
list(LENGTH roles count)
set(entries "")
foreach(role IN LISTS roles)
    file(STRINGS "${coveragePackages}/${role}.stamp" identities)
    list(LENGTH identities lines)
    if(NOT lines EQUAL 2)
        message(FATAL_ERROR "Missing coverage Shader identity for ${role}")
    endif()
    # stamp 首行是编译输入身份, 第二行依次拼接 VS 和 PS 的字节摘要, 与运行时比较的顺序相同.
    list(GET identities 1 identity)
    string(LENGTH "${identity}" length)
    if(NOT length EQUAL 128 OR NOT identity MATCHES "^[0-9a-f]+$")
        message(FATAL_ERROR "Invalid coverage Shader identity for ${role}")
    endif()
    string(APPEND entries "        {\"${role}\", \"${identity}\"},\n")
endforeach()
file(CONFIGURE OUTPUT "${coverageHeader}" CONTENT [=[#pragma once
#include <array>
#include <string_view>
#include <utility>

namespace Physara::Shader::Generated
{
    inline constexpr std::array<std::pair<std::string_view, std::string_view>, @count@> SelectionCoveragePrograms{{
@entries@    }};
}
]=] @ONLY)
# 包重新求值后字节可能不变. 刷新规则输出时间, 避免后续每次构建重新读取全部依赖.
file(TOUCH_NOCREATE "${coverageHeader}")
