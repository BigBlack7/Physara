#include "VulkanLoader.hpp"

/// @file
/// @brief 复用 GLFW 持有的系统 loader, 避免静态导入 Vulkan 运行时.

#include <bit>
#include <cstdint>
#include <variant>

#include <GLFW/glfw3.h>

namespace Physara::Platform::Detail
{
    RHI::Vulkan::Result<RHI::Vulkan::Loader> LoadWindowVulkan()
    {
        // 先经 GLFW 获取全局分发入口. 此时没有实例, 版本判断仍由 RHI 与其它原生消费者共用.
        const auto address = glfwGetInstanceProcAddress(nullptr, "vkGetInstanceProcAddr");
        const auto loader = RHI::Vulkan::InspectLoader(std::bit_cast<PFN_vkGetInstanceProcAddr>(address));
        if (const auto *error = std::get_if<RHI::Vulkan::Failure>(&loader))
        {
            return *error;
        }
        // 系统有 loader 也可能缺少窗口扩展. 两项都通过后才把 GLFW 的名称数组借给宿主.
        std::uint32_t count{};
        const auto names = glfwGetRequiredInstanceExtensions(&count);
        if (!names || !count)
        {
            return RHI::Vulkan::Failure{"glfwGetRequiredInstanceExtensions"};
        }
        auto result = std::get<RHI::Vulkan::Loader>(loader);
        result.surfaceExtensions = {names, count};
        return result;
    }
}
