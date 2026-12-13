cmake_minimum_required(VERSION 3.24)
project(Physara VERSION 2.0.0 LANGUAGES C CXX)

# 当前第三方源码按 Windows x64/MSVC 组织, 其他平台接入时再补齐原生实现.
if(NOT WIN32 OR NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Physara currently supports Windows x64 with MSVC.")
endif()

# 所有编译产物都进入构建目录; Debug/Release 使用生成器的常规配置.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

# 先定义固定第三方源码的 target, 供第一方模块按需链接.
add_subdirectory(ThirdParty)

# 通用 RHI 不配置原生依赖. 各后端分别声明其消费边界.
add_subdirectory(RHI)
# 两个原生后端私用相同的 SPIR-V 接口反射, 通用层保持独立.
add_subdirectory(RHI/Spirv)
add_subdirectory(RHI/OpenGL)
add_subdirectory(RHI/Vulkan)

# Engine 提供 Core 与 Shader. Platform 先建立宿主合同, Editor 再消费其窗口和输入值.
add_subdirectory(Engine)
add_subdirectory(Platform)
add_subdirectory(Editor)

# 交付树显式选择静态 CRT. 只在安装前检查当前配置的实际选择, 不改开发构建或上层工程的默认值.
if(PROJECT_IS_TOP_LEVEL)
    install(CODE [[
        if(NOT CMAKE_INSTALL_CONFIG_NAME MATCHES "^(Debug|Release)$")
            message(FATAL_ERROR "Install Physara with --config Debug or --config Release.")
        endif()
    ]])
    install(CODE [[
        if(NOT "$<TARGET_GENEX_EVAL:Physara,$<TARGET_PROPERTY:Physara,MSVC_RUNTIME_LIBRARY>>"
                STREQUAL "MultiThreaded$<$<CONFIG:Debug>:Debug>")
            message(FATAL_ERROR "Physara packaging requires the static MSVC runtime. Configure a separate build as described in Docs/Build.md.")
        endif()
    ]])
endif()

# 最后由 Runtime 装配各模块的唯一产品入口.
add_subdirectory(Runtime)
