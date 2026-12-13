/*
* Copyright (c) 2014-2021, NVIDIA CORPORATION. All rights reserved.
*
* Permission is hereby granted, free of charge, to any person obtaining a
* copy of this software and associated documentation files (the "Software"),
* to deal in the Software without restriction, including without limitation
* the rights to use, copy, modify, merge, publish, distribute, sublicense,
* and/or sell copies of the Software, and to permit persons to whom the
* Software is furnished to do so, subject to the following conditions:
*
* The above copyright notice and this permission notice shall be included in
* all copies or substantial portions of the Software.
*
* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
* IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
* FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL
* THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
* LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
* FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
* DEALINGS IN THE SOFTWARE.
*/
#pragma once

/// @file
/// @brief 原生准备的统一失败边界. 未发布的资源由局部对象回收, 首错通过设备回调交还调用方.

#include <array>
#include <cstdio>
#include <stdexcept>
#include <string>

#include "Device.hpp"

namespace Physara::RHI::Vulkan
{
    /// @brief 准备阶段无法继续时展开未发布对象, 由最外层工厂生成一次诊断.
    inline void Require(bool accepted, const char *reason)
    {
        if (!accepted)
        {
            throw std::invalid_argument(reason);
        }
    }

    /// @brief 用 set 和已含寄存器类别偏移的 binding 标识冲突. 不把 binding 当作原始 slot.
    [[noreturn]] inline void RejectBinding(const char *reason, std::uint32_t set, std::uint32_t binding,
                                           ShaderType stage = ShaderType::None)
    {
        std::string message = std::string(reason) + " set=" + std::to_string(set) +
                              " binding=" + std::to_string(binding);
        if (stage != ShaderType::None)
        {
            message += " stage=" + std::to_string(static_cast<unsigned>(stage));
        }
        throw std::invalid_argument(message);
    }

    /// @brief 只输出已知的坐标. push 使用公开槽, 不虚构原生 binding.
    inline std::array<char, 96> DescribeLocation(const std::optional<LayoutLocation> &location,
                                                  const char *prefix) noexcept
    {
        std::array<char, 96> text{};
        if (location)
        {
            char slot[24]{};
            char binding[24]{};
            if (location->slot)
            {
                std::snprintf(slot, sizeof(slot), " slot=%u", *location->slot);
            }
            if (location->binding)
            {
                std::snprintf(binding, sizeof(binding), " binding=%u", *location->binding);
            }
            std::snprintf(text.data(), text.size(), "%s layout=%u set=%u%s%s", prefix, location->index,
                          location->set, slot, binding);
        }
        return text;
    }

    /// @brief 候选预检和原生工厂共用首错文本. 先列当前冲突位置, 再按需列首次声明位置.
    /// 仅在提供数值依据时追加需求与设备值. 原生结果码由工厂交给设备单独报告.
    inline std::array<char, 384> DescribeFailure(const Failure &error) noexcept
    {
        std::array<char, 384> text{};
        char stage[24]{};
        char limit[72]{};
        if (error.stage != ShaderType::None)
        {
            std::snprintf(stage, sizeof(stage), " stage=%u", static_cast<unsigned>(error.stage));
        }
        if (error.required || error.available)
        {
            std::snprintf(limit, sizeof(limit), " required=%llu available=%llu",
                          static_cast<unsigned long long>(error.required),
                          static_cast<unsigned long long>(error.available));
        }
        std::snprintf(text.data(), text.size(), "%s%s%s%s%s", error.operation, stage,
                      DescribeLocation(error.location, "").data(), DescribeLocation(error.first, " first").data(),
                      limit);
        return text;
    }

    /// @brief 将原生错误码随操作名传到工厂边界, 供 Report 区分普通失败和设备丢失.
    /// @pre operation 是展开调用栈后仍有效的静态字符串.
    inline void CheckNative(VkResult result, const char *operation)
    {
        if (result != VK_SUCCESS)
        {
            throw Failure{operation, result};
        }
    }

    /// @brief 串行工厂先检查设备状态, 再同步执行 create. 停机或准备异常均返回空句柄.
    /// create 用局部持有者管理尚未发布的对象. 子入口已报告的错误直接返回空, 避免覆盖原始诊断.
    /// @note 异常展开先释放本次候选. 回调只在 Report 期间借用栈上文本, 不得重入设备.
    template<class Function>
    auto Prepare(ResourceDevice &owner, const char *operation, Function create) -> decltype(create())
    {
        if (!owner.Ready())
        {
            return {};
        }
        char message[512];
        try
        {
            return create();
        }
        catch (const Failure &error)
        {
            std::snprintf(message, sizeof(message), "%s %s", operation, DescribeFailure(error).data());
            owner.Report(message, error.result);
        }
        catch (const std::exception &error)
        {
            std::snprintf(message, sizeof(message), "%s %s", operation, error.what());
            owner.Report(message);
        }
        return {};
    }
}
