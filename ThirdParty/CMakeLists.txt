# 头文件库只提供 include 路径, 不生成 .lib.
# SYSTEM 将上游头文件诊断与第一方代码的警告要求分开.
add_library(glm INTERFACE)
target_include_directories(glm SYSTEM INTERFACE glm)

# Vulkan RHI 与原生窗口共用固定 C 头. VK_NO_PROTOTYPES 随头传播, 原生调用经动态入口解析.
add_library(physara_vulkan_headers INTERFACE)
target_include_directories(physara_vulkan_headers SYSTEM INTERFACE vulkan-headers/include)
target_compile_definitions(physara_vulkan_headers INTERFACE VK_NO_PROTOTYPES)

# 固定 Filament SDR 显示路径只编译标量色调算子和色域映射, 由 Renderer 私有消费.
add_library(filament_display STATIC filament-display/FilamentDisplay.cpp filament-display/FilamentDisplay.hpp)
target_include_directories(filament_display SYSTEM PUBLIC filament-display)
target_link_libraries(filament_display PUBLIC glm)
target_compile_features(filament_display PRIVATE cxx_std_20)
target_compile_options(filament_display PRIVATE /utf-8)
set_target_properties(filament_display PROPERTIES CXX_EXTENSIONS OFF)

add_library(entt INTERFACE)
target_include_directories(entt SYSTEM INTERFACE entt/single_include)

add_library(spdlog INTERFACE)
target_include_directories(spdlog SYSTEM INTERFACE spdlog/include)

add_library(nlohmann_json INTERFACE)
target_include_directories(nlohmann_json SYSTEM INTERFACE json/single_include)

# stb 仅传播头文件路径. 解码和截图编码各在所属实现文件内定义对应的实现宏.
add_library(stb INTERFACE)
target_include_directories(stb SYSTEM INTERFACE stb)

# GLFW 提供窗口, 输入, WGL 上下文和 Vulkan 窗口入口. 保留 Windows 后端及公共和 null 实现.
add_library(glfw STATIC
    glfw/src/context.c
    glfw/src/init.c
    glfw/src/input.c
    glfw/src/monitor.c
    glfw/src/platform.c
    glfw/src/vulkan.c
    glfw/src/window.c
    glfw/src/egl_context.c
    glfw/src/osmesa_context.c
    glfw/src/null_init.c
    glfw/src/null_monitor.c
    glfw/src/null_window.c
    glfw/src/null_joystick.c
    glfw/src/win32_module.c
    glfw/src/win32_time.c
    glfw/src/win32_thread.c
    glfw/src/win32_init.c
    glfw/src/win32_joystick.c
    glfw/src/win32_monitor.c
    glfw/src/win32_window.c
    glfw/src/wgl_context.c
)
target_include_directories(glfw SYSTEM PUBLIC glfw/include)
# 由静态 GLFW 的 Win32 初始化单元向最终 exe 导出 Optimus 与 PowerXpress 偏好.
# 该宏只作用于 GLFW 自身. 系统可能覆盖请求, 宿主仍需核验实际上下文.
target_compile_definitions(glfw PRIVATE _GLFW_WIN32 _GLFW_USE_HYBRID_HPG UNICODE _UNICODE _CRT_SECURE_NO_WARNINGS)
target_link_libraries(glfw PRIVATE gdi32)

# GLAD: 已生成并固定的 OpenGL 4.6 Core 函数加载器, 构建时不运行生成器.
add_library(glad STATIC glad/src/gl.c)
target_include_directories(glad SYSTEM PUBLIC glad/include)

# ImGui 只编译核心和 GLFW 输入适配. 绘制适配由 Editor 通过 RHI 实现.
add_library(imgui STATIC
    imgui/imgui.cpp
    imgui/imgui_draw.cpp
    imgui/imgui_tables.cpp
    imgui/imgui_widgets.cpp
    imgui/backends/imgui_impl_glfw.cpp
)
target_include_directories(imgui SYSTEM PUBLIC imgui imgui/backends)
# 保留原生文本的 Unicode 标量. ImGui 及含其头文件的消费者必须使用同一 ImWchar 布局.
target_compile_definitions(imgui PUBLIC IMGUI_USE_WCHAR32)
target_compile_definitions(imgui PRIVATE GLFW_INCLUDE_NONE)
target_link_libraries(imgui PRIVATE glfw)

# ImGuizmo 的公开头使用 ImGui 类型, 因此将 ImGui 依赖传递给消费者.
add_library(imguizmo STATIC imguizmo/src/ImGuizmo.cpp)
target_include_directories(imguizmo SYSTEM PUBLIC imguizmo/src)
target_link_libraries(imguizmo PUBLIC imgui)

# TinyGLTF 3 使用固定 C11 源码及 Physara 元数据适配; JSON 场景文件由 nlohmann_json 单独处理.
add_library(tinygltf STATIC tinygltf/tiny_gltf_v3.c)
target_include_directories(tinygltf SYSTEM PUBLIC tinygltf)
set_target_properties(tinygltf PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)

# 固定 MikkTSpace 的 C 实现由静态模型导入私有链接, 逐角点返回切线.
add_library(mikktspace STATIC mikktspace/mikktspace.c)
target_include_directories(mikktspace SYSTEM PUBLIC mikktspace)
set_target_properties(mikktspace PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)

# 固定的 miniz 源码由 EXR 读写与 Runtime 的 PNG 压缩共用.
add_library(miniz STATIC tinyexr/deps/miniz/miniz.c)
target_include_directories(miniz SYSTEM PUBLIC tinyexr/deps/miniz)
set_target_properties(miniz PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)

# TinyEXR 使用上游实现文件. miniz 头仅供实现使用.
add_library(tinyexr STATIC tinyexr/tinyexr.cc)
target_include_directories(tinyexr SYSTEM PUBLIC tinyexr)
target_link_libraries(tinyexr PRIVATE miniz)

foreach(target IN ITEMS imgui imguizmo tinyexr)
    target_compile_features(${target} PRIVATE cxx_std_20)
    set_target_properties(${target} PROPERTIES CXX_EXTENSIONS OFF)
endforeach()

# 编译编码仅作用于这些第三方 target, 不设置全局编译选项.
foreach(target IN ITEMS glfw glad imgui imguizmo tinygltf mikktspace miniz tinyexr)
    target_compile_options(${target} PRIVATE /utf-8)
endforeach()

# NVRHI 仅供 RHI 开发参考, 不添加 target, include 路径或链接依赖.

# 固定 Shader 编译/验证/反射依赖以精简源码直接组织, 目标与私有 flags 集中在本子目录.
add_subdirectory(ShaderToolchain)
