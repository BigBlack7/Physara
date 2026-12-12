# Platform 拥有 GLFW 窗口, context, RHI 装配和窗口呈现的寿命.
# WindowSettings 在此实现 Win32 标题和 WGL 交换区间的原生确认.
add_library(PhysaraPlatform STATIC
    DeviceHost.hpp
    DeviceHost.cpp
    DeviceHostInternal.hpp
    GlfwAccess.hpp
    GlfwWindow.cpp
    OpenGLDeviceHost.cpp
    VulkanLoader.hpp
    VulkanLoader.cpp
    WindowSettings.cpp
    Presentation.hpp
    Presentation.cpp
    RhiDeviceHost.cpp
    Input.hpp
    InputState.hpp
    InputState.cpp
    GlfwInput.cpp
)
target_include_directories(PhysaraPlatform PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
# 宿主接口公开 Core 值和 RHI 句柄. GL 后端与 Vulkan 查询入口由实现私用, 原生头和分发宏不传给 Runtime 或 Editor.
target_link_libraries(PhysaraPlatform PUBLIC PhysaraCore PhysaraRHI
    PRIVATE PhysaraRHIOpenGL PhysaraRHIVulkan glfw glad opengl32 gdi32)
# 各后端自行引入对应的原生声明, 避免 GLFW 在 Vulkan 加载单元中隐式引入 OpenGL 头.
target_compile_definitions(PhysaraPlatform PRIVATE GLFW_INCLUDE_NONE)
target_compile_features(PhysaraPlatform PUBLIC cxx_std_20)
set_target_properties(PhysaraPlatform PROPERTIES CXX_EXTENSIONS OFF)
target_compile_options(PhysaraPlatform PRIVATE /W4 /WX /utf-8 /permissive-)
