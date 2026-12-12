# Profile 负责加载与设备创建, Capabilities 按消费者给出的用途核对资源和布局限制.
# 平台提供分发入口, 本目标不链接 SDK 或 GLFW.
add_library(PhysaraRHIVulkan STATIC
    ../Vulkan.hpp
    Profile.cpp
    Capabilities.cpp
)
# Vulkan.hpp 同时暴露 RHI 和 Vulkan 类型. 直接消费者须使用同一份 C 头和 VK_NO_PROTOTYPES.
target_link_libraries(PhysaraRHIVulkan PUBLIC PhysaraRHI physara_vulkan_headers)
target_compile_features(PhysaraRHIVulkan PUBLIC cxx_std_20)
set_target_properties(PhysaraRHIVulkan PROPERTIES CXX_EXTENSIONS OFF)
target_compile_options(PhysaraRHIVulkan PRIVATE /W4 /WX /utf-8 /permissive-)
