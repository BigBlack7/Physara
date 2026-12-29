# 本目录的静态库负责 CPU 构图, 编译及即时录制执行.
# 编译器输出有序用途和物理槽映射. 执行器沿公共 RHI 首用物化, 准备附件和绑定, 再执行计划.
# 同一 target 内的图池共用这些存储描述, 通过公共录制观察取得退休事实.
# GraphInspection 复用编译器的范围运算. 调用方持有展示快照, 图模块不链接 Editor.
# 公开声明使用 Core 的身份和帧内存, 以及通用 RHI 的描述和句柄, 因此传播这两个目标.
add_library(PhysaraRenderGraph STATIC
    GraphResources.hpp
    GraphRanges.hpp
    GraphContent.hpp
    GraphInspection.hpp
    GraphCompiler.hpp
    GraphCompilerInternal.hpp
    GraphCompiler.cpp
    GraphPlanStorage.cpp
    GraphPlanUses.cpp
    GraphResourcePool.hpp
    GraphResourcePool.cpp
    GraphPoolInternal.hpp
    RenderGraph.hpp
    RenderGraph.cpp
    PassResources.cpp
    GraphExecutor.hpp
    GraphExecutor.cpp
    GraphExecutionStates.hpp
    GraphExecutionStates.cpp
    PassPreparation.cpp
)
target_link_libraries(PhysaraRenderGraph PUBLIC PhysaraCore PhysaraRHI)
target_compile_features(PhysaraRenderGraph PUBLIC cxx_std_20)
set_target_properties(PhysaraRenderGraph PROPERTIES CXX_EXTENSIONS OFF)
target_compile_options(PhysaraRenderGraph PRIVATE /W4 /WX /utf-8 /permissive-)
