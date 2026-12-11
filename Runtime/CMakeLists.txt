# 唯一产品入口装配诊断, CPU 资产, Scene, 原生宿主, View 和 Editor, 并按提交完成调度帧槽.
# Runtime 通过各模块的公开接口装配. GLFW 和 ImGui 头留在各自的私有实现.
# Frame 负责一次取得内的正常/安全图和取消, Main 负责输入与有界槽调度.
# PickReadbacks 随宿主跨帧保有 staging 和查询, 使用实际提交的完成状态交付单像素.
# ScreenshotReadbacks 在同一宿主上轮询图像, 固定编码库只由产品的 CPU 截图实现消费.
# FrameStatistics 随产品编译, 在录制及后续查询轮询处为 Editor 填充带票据的统计值.
# ScreenTiming 复用产品的 RHI 设备. 开启采集时输出宿主等待, 正常图样本及各 View 的分项区间.
# Benchmark 从同一帧循环取样. 只有退出时的 BenchmarkReport 使用 JSON 库, 接口不向其它目标传播.
add_executable(Physara Main.cpp Frame.hpp Frame.cpp FrameStatistics.hpp FrameStatistics.cpp ScreenTiming.hpp ScreenTiming.cpp
    Resources.hpp Resources.cpp PickReadbacks.hpp PickReadbacks.cpp
    ScreenshotReadbacks.hpp ScreenshotReadbacks.cpp ScreenshotEncoding.hpp ScreenshotEncoding.cpp
    Benchmark.hpp Benchmark.cpp BenchmarkReport.cpp)

# 从唯一包 target 取得配置产物, 生成相对实际 exe 目录的路径, 不固化本机绝对资源根.
get_target_property(editorUiPackage PhysaraEditor PHYSARA_UI_PACKAGE)
get_target_property(editorUiPackageTarget PhysaraEditor PHYSARA_UI_PACKAGE_TARGET)
add_dependencies(Physara ${editorUiPackageTarget})
# 将 Renderer 登记的全部包纳入产品构建. 帧前按实际受光或诊断角色加载对应包.
set(forwardResourcePaths "")
get_target_property(iorSpecularPrograms PhysaraRenderer PHYSARA_IOR_SPECULAR_PROGRAMS)
get_target_property(clearcoatPrograms PhysaraRenderer PHYSARA_CLEARCOAT_PROGRAMS)
get_target_property(sheenPrograms PhysaraRenderer PHYSARA_SHEEN_PROGRAMS)
get_target_property(anisotropyPrograms PhysaraRenderer PHYSARA_ANISOTROPY_PROGRAMS)
get_target_property(iridescencePrograms PhysaraRenderer PHYSARA_IRIDESCENCE_PROGRAMS)
get_target_property(refractionPrograms PhysaraRenderer PHYSARA_REFRACTION_PROGRAMS)
get_target_property(screenPrograms PhysaraRenderer PHYSARA_SCREEN_PROGRAMS)
foreach(program StaticForward StaticCoreGBuffer StaticSurfaceAux StaticDepth ForwardDisplay StaticForwardPhysical StaticForwardIbl ForwardSky
        DisplayColorGrading DisplayFxaa DisplayScale StaticShadowDepth StaticCascadePreview
        StaticSpotShadowPreview StaticPointShadowPreview StaticForwardShadows StaticForwardPhysicalShadows
        StaticForwardIblShadows StaticForwardPlus StaticForwardPlusPhysical StaticForwardPlusIbl
        StaticForwardPlusShadows StaticForwardPlusPhysicalShadows StaticForwardPlusIblShadows
        DeferredLighting DeferredLightingPhysical DeferredLightingIbl DeferredLightingShadows
        DeferredLightingPhysicalShadows DeferredLightingIblShadows SurfaceDepthPreview SurfaceGBufferPreview
        TaaValidityPreview EnvironmentFacePreview ShadowLayerPreview
        EditorOverlay StaticSelectionMask StaticViewportPick PickIcons
        ${iorSpecularPrograms} ${clearcoatPrograms} ${sheenPrograms} ${anisotropyPrograms} ${iridescencePrograms}
        ${refractionPrograms} ${screenPrograms})
    get_target_property(${program}Package PhysaraRenderer "PHYSARA_${program}_PACKAGE")
    get_target_property(packageTarget PhysaraRenderer "PHYSARA_${program}_TARGET")
    add_dependencies(Physara ${packageTarget})
    string(APPEND forwardResourcePaths
        "    inline constexpr auto ${program}PackageRelative = \"$<PATH:RELATIVE_PATH,${${program}Package},$<TARGET_FILE_DIR:Physara>>\";\n")
endforeach()
# 扩展路径数组沿用 Renderer 的枚举顺序. Runtime 按族内下标装配路径, 此处须保留登记次序.
set(iorSpecularResourcePaths "")
foreach(program IN LISTS iorSpecularPrograms)
    string(APPEND iorSpecularResourcePaths "        ${program}PackageRelative,\n")
endforeach()
set(clearcoatResourcePaths "")
foreach(program IN LISTS clearcoatPrograms)
    string(APPEND clearcoatResourcePaths "        ${program}PackageRelative,\n")
endforeach()
set(sheenResourcePaths "")
foreach(program IN LISTS sheenPrograms)
    string(APPEND sheenResourcePaths "        ${program}PackageRelative,\n")
endforeach()
set(anisotropyResourcePaths "")
foreach(program IN LISTS anisotropyPrograms)
    string(APPEND anisotropyResourcePaths "        ${program}PackageRelative,\n")
endforeach()
# 按 Renderer 发布的角色次序生成相对路径数组, 运行时以同一下标选择当前光照和阴影配方.
set(refractionResourcePaths "")
foreach(program IN LISTS refractionPrograms)
    string(APPEND refractionResourcePaths "        ${program}PackageRelative,\n")
endforeach()
set(iridescenceResourcePaths "")
foreach(program IN LISTS iridescencePrograms)
    string(APPEND iridescenceResourcePaths "        ${program}PackageRelative,\n")
endforeach()
# 每个构建配置生成自己的私有路径头. Resources.cpp 以 Win32 查询到的 exe 目录为基准拼接.
# CPU 资产根直接使用该 exe 目录, 不把开发机的项目源目录写入产品.
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/Private/$<CONFIG>/RuntimeResources.hpp"
    CONTENT "#pragma once\nnamespace Physara::Runtime\n{\n    inline constexpr auto EditorUiPackageRelative = \"$<PATH:RELATIVE_PATH,${editorUiPackage},$<TARGET_FILE_DIR:Physara>>\";\n${forwardResourcePaths}    inline constexpr const char *IorSpecularPackageRelatives[]{\n${iorSpecularResourcePaths}    };\n    inline constexpr const char *ClearcoatPackageRelatives[]{\n${clearcoatResourcePaths}    };\n    inline constexpr const char *SheenPackageRelatives[]{\n${sheenResourcePaths}    };\n    inline constexpr const char *AnisotropyPackageRelatives[]{\n${anisotropyResourcePaths}    };\n    inline constexpr const char *IridescencePackageRelatives[]{\n${iridescenceResourcePaths}    };\n    inline constexpr const char *RefractionPackageRelatives[]{\n${refractionResourcePaths}    };\n}\n")
target_include_directories(Physara PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/Private/$<CONFIG>")
# Runtime 装配开发会话的 Shader 源观察, 编译依赖保持在 Shader 模块中.
# 截图的 TinyEXR 与 stb 编码仅供 Runtime 使用, PNG 压缩复用固定的 miniz.
target_link_libraries(Physara PRIVATE PhysaraPlatform PhysaraCore PhysaraAsset PhysaraScene PhysaraEditor PhysaraRenderer
    PhysaraShader stb tinyexr miniz nlohmann_json)
# 采样输出记录生成器实际选择的配置, 多配置构建不依赖工作树或外部命令标注版本.
target_compile_definitions(Physara PRIVATE PHYSARA_BUILD_CONFIG="$<CONFIG>" PHYSARA_PRODUCT_VERSION="${PROJECT_VERSION}")
target_compile_features(Physara PRIVATE cxx_std_20)
set_target_properties(Physara PROPERTIES CXX_EXTENSIONS OFF)
target_compile_options(Physara PRIVATE /W4 /WX /utf-8 /permissive-)
