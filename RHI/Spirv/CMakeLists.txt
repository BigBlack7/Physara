# 只为原生后端构建反射. 通用 PhysaraRHI 不链接 SPIRV-Cross 或编译器.
# 反射头仅暴露第一方类型. 解析器留在实现文件中, 两个后端各自负责原生消费.
add_library(PhysaraRHISpirv STATIC Reflection.cpp Reflection.hpp)
target_link_libraries(PhysaraRHISpirv PRIVATE PhysaraRHI spirv-cross-core)
target_compile_features(PhysaraRHISpirv PRIVATE cxx_std_20)
set_target_properties(PhysaraRHISpirv PROPERTIES CXX_EXTENSIONS OFF)
target_compile_options(PhysaraRHISpirv PRIVATE /W4 /WX /utf-8 /permissive-)
