#pragma once

/// @file
/// @brief 由实例与设备分别解析分发入口, 不缓存跨设备的函数指针.

#include <bit>
#include <type_traits>

#include "../Vulkan.hpp"

namespace Physara::RHI::Vulkan
{
    /// @brief 按目标函数指针的原型解析同一 owner 的入口. 整组只保留第一个缺项.
    /// @pre resolve 已在上一层装配成功. 每个静态入口名须与接收它的函数指针类型对应.
    /// @note 闭包借用 missing, 仅供当前调用栈内组装分发表.
    /// 解析会继续填写后续项, 调用方在使用任何入口前须确认整组没有缺项.
    template<class Resolver, class Owner>
    static auto ResolveWith(Resolver resolve, Owner owner, Issue &missing)
    {
        return [resolve, owner, &missing](auto &entry, const char *name)
        {
            entry = std::bit_cast<std::remove_reference_t<decltype(entry)>>(resolve(owner, name));
            if (!entry && !missing)
            {
                missing = Failure{name};
            }
        };
    }
}
