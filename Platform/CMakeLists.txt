# Platform 统一管理 GLFW 窗口. GL 路径装配 context 和 RHI, Vulkan 路径独立创建原生设备与交换链.
# WindowSettings 在此实现 Win32 标题和 WGL 交换区间的原生确认.
add_library(PhysaraPlatform STATIC
    DeviceHost.hpp
    DeviceHost.cpp
    DeviceHostInternal.hpp
    GraphicsAdapter.hpp
    GraphicsAdapter.cpp
    HostOperation.hpp
    GlfwAccess.hpp
    GlfwWindow.cpp
    OpenGLDeviceHost.cpp
    VulkanLoader.hpp
    VulkanLoader.cpp
    # 原生窗口持有设备, 每代交换链及提交与呈现的独立完成记录.
    VulkanDeviceHost.hpp
    VulkanDeviceHost.cpp
    VulkanHostInternal.hpp
    VulkanSwapchain.cpp
    VulkanPresentation.cpp
    WindowSettings.cpp
    # 目录选择和成品定位共用宿主线程的 COM 初始化, 对外只传路径和操作结果.
    FolderPicker.hpp FolderPicker.cpp
    Presentation.hpp
    Presentation.cpp
    RhiDeviceHost.cpp
    Input.hpp
    InputState.hpp
    InputState.cpp
    GlfwInput.cpp
)
target_include_directories(PhysaraPlatform PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
# 产品宿主接口只公开 Core 值和 RHI 句柄. 原生后端的头和分发宏不传给 Runtime 或 Editor.
# 直接包含 VulkanDeviceHost.hpp 的内部消费者还需显式链接 PhysaraRHIVulkan 取得原生声明.
# 两端共用 DXGI 枚举和进程显存查询. 硬件分类所用的 DXCore 在创建时按需解析, 不链接其导入库.
# FolderPicker 私用 ole32 管理 COM 生命周期, uuid 提供系统对话框类标识, shell32 定位已发布的文件.
target_link_libraries(PhysaraPlatform PUBLIC PhysaraCore PhysaraRHI
    PRIVATE PhysaraRHIOpenGL PhysaraRHIVulkan glfw glad opengl32 gdi32 dxgi ole32 uuid shell32)
# 各后端自行引入对应的原生声明, 避免 GLFW 在 Vulkan 加载单元中隐式引入 OpenGL 头.
target_compile_definitions(PhysaraPlatform PRIVATE GLFW_INCLUDE_NONE)
target_compile_features(PhysaraPlatform PUBLIC cxx_std_20)
set_target_properties(PhysaraPlatform PROPERTIES CXX_EXTENSIONS OFF)
target_compile_options(PhysaraPlatform PRIVATE /W4 /WX /utf-8 /permissive-)
