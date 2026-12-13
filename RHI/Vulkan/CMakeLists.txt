# Profile 负责加载与设备创建, Capabilities 按消费者给出的用途核对资源和布局限制.
# Device 借用原生设备. Memory 统一管理自有分配, Window.hpp 供 Platform 交接交换链图像.
# 资源, 绑定, 管线及未支持操作的拒绝入口同属一个静态库, 私有定义不进入通用 RHI.
# 平台提供分发入口, 本目标不链接 SDK 或 GLFW.
add_library(PhysaraRHIVulkan STATIC
    ../Vulkan.hpp
    Profile.cpp
    Capabilities.cpp
    Dispatch.hpp
    Device.hpp
    Device.cpp
    Memory.hpp
    Memory.cpp
    Buffer.hpp
    Buffer.cpp
    Texture.hpp
    Window.hpp
    Texture.cpp
    Sampler.cpp
    Framebuffer.cpp
    Preparation.hpp
    Shader.hpp
    Shader.cpp
    Bindings.hpp
    Bindings.cpp
    # 图形与计算共用管线接口和设备内复用索引, 只在原生创建时组装各自状态.
    Pipeline.hpp
    Pipeline.cpp
    Graphics.cpp
    Compute.cpp
    # 逻辑命令列表与实际飞行批次分离. 只有队列接受和完成能推进在途责任.
    Access.hpp
    # Synchronization 只在后端内解释访问范围. Queue 和 Queries 共用设备分发, 不引入额外加载库.
    Synchronization.cpp
    CommandStates.cpp
    CommandBuffers.cpp
    CommandTextures.cpp
    CommandBindings.cpp
    CommandGraphics.cpp
    Queue.hpp
    Queue.cpp
    Queries.cpp
    CommandList.hpp
    CommandList.cpp
    CommandListExtra.cpp
    Unsupported.cpp
)
# Vulkan.hpp 同时暴露 RHI 和 Vulkan 类型. 直接消费者须使用同一份 C 头和 VK_NO_PROTOTYPES.
# SPIRV-Tools-static 按目标环境验证直接输入, PhysaraRHISpirv 提取接口. 两项私有依赖都不要求 GL 转译.
target_link_libraries(PhysaraRHIVulkan PUBLIC PhysaraRHI physara_vulkan_headers
    PRIVATE PhysaraRHISpirv SPIRV-Tools-static)
target_compile_features(PhysaraRHIVulkan PUBLIC cxx_std_20)
set_target_properties(PhysaraRHIVulkan PROPERTIES CXX_EXTENSIONS OFF)
target_compile_options(PhysaraRHIVulkan PRIVATE /W4 /WX /utf-8 /permissive-)
