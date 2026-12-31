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

# 图标是程序输入, 不进入项目 Assets 目录. 逐项声明让单图变化和缺失输出也能触发复制.
set(iconDirectory "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/$<CONFIG>/Resources/Editor")
set(editorIcons "")
foreach(role IN ITEMS file folder info light mesh panel physara rotation scale scene shortcut texture translate)
    set(original "${PROJECT_SOURCE_DIR}/Assets/Editor/icon_${role}.png")
    set(deployed "${iconDirectory}/icon_${role}.png")
    add_custom_command(OUTPUT "${deployed}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${iconDirectory}"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${original}" "${deployed}"
        DEPENDS "${original}"
        VERBATIM)
    list(APPEND editorIcons "${deployed}")
endforeach()
add_custom_target(PhysaraEditorIcons DEPENDS ${editorIcons})
add_dependencies(Physara PhysaraEditorIcons)

# 开发副本用独立数据文件指向本次配置的源项目, 安装只交付无机器路径的标记.
# 将部署声明为构建输出, 删除目标文件后即使 exe 不需重新链接也能恢复.
set(projectDefaults "${CMAKE_CURRENT_BINARY_DIR}/Private/$<CONFIG>")
set(defaultProject "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/$<CONFIG>/Resources/DefaultProject.txt")
file(GENERATE OUTPUT "${projectDefaults}/Development.txt" CONTENT "development\n${PROJECT_SOURCE_DIR}\n")
file(GENERATE OUTPUT "${projectDefaults}/Installed.txt" CONTENT "installed\n")
add_custom_command(OUTPUT "${defaultProject}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/$<CONFIG>/Resources"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${projectDefaults}/Development.txt" "${defaultProject}"
    DEPENDS "${projectDefaults}/Development.txt"
    VERBATIM)
add_custom_target(PhysaraDefaultProject DEPENDS "${defaultProject}")
add_dependencies(Physara PhysaraDefaultProject)

# 从唯一包 target 取得配置产物, 生成相对实际 exe 目录的路径, 不固化本机绝对资源根.
get_target_property(editorUiPackage PhysaraEditor PHYSARA_UI_PACKAGE)
get_target_property(editorUiPackageTarget PhysaraEditor PHYSARA_UI_PACKAGE_TARGET)
add_dependencies(Physara ${editorUiPackageTarget})
# 构建依赖保证目标先生成包, 安装则消费该目标对应的文件路径. EditorUi 在创建会话时就要读取.
set(runtimePackages "${editorUiPackage}")
# 将 Renderer 登记的全部包纳入产品构建. 帧前按实际受光或诊断角色加载对应包.
# 部分派生角色由 Renderer 在主深度包的同级目录按名查找, 也必须进入清单.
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
        EditorOverlay StaticSelectionMask StaticViewportPick PickIcons PlacementSample
        ${iorSpecularPrograms} ${clearcoatPrograms} ${sheenPrograms} ${anisotropyPrograms} ${iridescencePrograms}
        ${refractionPrograms} ${screenPrograms})
    get_target_property(${program}Package PhysaraRenderer "PHYSARA_${program}_PACKAGE")
    get_target_property(packageTarget PhysaraRenderer "PHYSARA_${program}_TARGET")
    add_dependencies(Physara ${packageTarget})
    list(APPEND runtimePackages "${${program}Package}")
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
# 开发项目路径只随开发目录部署, 不写入生成头.
set(editorUiRelative "$<PATH:RELATIVE_PATH,${editorUiPackage},$<TARGET_FILE_DIR:Physara>>")
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/Private/$<CONFIG>/RuntimeResources.hpp"
    CONTENT "#pragma once\nnamespace Physara::Runtime\n{\n    inline constexpr auto EditorUiPackageRelative = \"${editorUiRelative}\";\n${forwardResourcePaths}    inline constexpr const char *IorSpecularPackageRelatives[]{\n${iorSpecularResourcePaths}    };\n    inline constexpr const char *ClearcoatPackageRelatives[]{\n${clearcoatResourcePaths}    };\n    inline constexpr const char *SheenPackageRelatives[]{\n${sheenResourcePaths}    };\n    inline constexpr const char *AnisotropyPackageRelatives[]{\n${anisotropyResourcePaths}    };\n    inline constexpr const char *IridescencePackageRelatives[]{\n${iridescenceResourcePaths}    };\n    inline constexpr const char *RefractionPackageRelatives[]{\n${refractionResourcePaths}    };\n}\n")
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

# 只为顶层产品安装. 从 bin/<配置> 到 Shaders/<配置> 的相对关系须与生成头一致.
# 安装不触发构建. 缺少任一正式包会中断复制, 已写入的前缀可能不完整.
if(PROJECT_IS_TOP_LEVEL)
    # 配置列表只在生成工程时可知. 此检查不能带生成器表达式, 否则缺失的配置也会跳过检查.
    string(CONFIGURE [[
        set(physaraConfigurations "@CMAKE_CONFIGURATION_TYPES@")
        list(FIND physaraConfigurations "${CMAKE_INSTALL_CONFIG_NAME}" physaraConfigIndex)
        if(physaraConfigIndex EQUAL -1)
            message(FATAL_ERROR "Physara configuration '${CMAKE_INSTALL_CONFIG_NAME}' was not generated in this build tree.")
        endif()
    ]] checkConfiguration @ONLY)
    install(CODE "${checkConfiguration}")

    # 所有角色使用同一包目录. 沿用路径头的 UI 相对路径核对深度, 不改开发者的输出位置.
    install(CODE "
        if(NOT \"${editorUiRelative}\" STREQUAL \"../../Shaders/$<CONFIG>/EditorUi.pshader\")
            message(FATAL_ERROR \"Physara $<CONFIG> output directory changes the installed Shader path. Use the default runtime output layout.\")
        endif()
    ")
    set(runtimeDirectory "bin/$<CONFIG>")
    install(TARGETS Physara RUNTIME DESTINATION "${runtimeDirectory}")
    install(FILES ${runtimePackages} DESTINATION "Shaders/$<CONFIG>")
    # 从所选配置的部署结果安装. 缺图时让安装失败, 不从源码目录补入未经本次构建的副本.
    install(FILES ${editorIcons} DESTINATION "${runtimeDirectory}/Resources/Editor")

    # 随包默认项目与 exe 同级. 只安装已有随项目分发授权的参考文档及其原始依赖.
    install(FILES "${projectDefaults}/Installed.txt" DESTINATION "${runtimeDirectory}/Resources"
        RENAME "DefaultProject.txt")
    set(assets "${PROJECT_SOURCE_DIR}/Assets")
    install(FILES "${assets}/Scenes/ForwardReference.scene.json" DESTINATION "${runtimeDirectory}/Assets/Scenes")
    install(FILES "${assets}/Models/ForwardReference/Reference.gltf" "${assets}/Models/ForwardReference/Geometry.bin"
        DESTINATION "${runtimeDirectory}/Assets/Models/ForwardReference")
    install(FILES "${assets}/Environments/ForwardReference.exr" DESTINATION "${runtimeDirectory}/Assets/Environments")

    # 运行指南改名后位于前缀根目录. 来源索引中的组件路径相对于 Licenses, 同名许可按原目录隔离.
    install(FILES Runtime.md DESTINATION "." RENAME "Readme.md")
    install(FILES RuntimeNotices.md DESTINATION "Licenses")
    foreach(notice IN ITEMS
            entt/LICENSE filament-display/LICENSE glad/LICENSE glfw/LICENSE.md glm/copying.txt glslang/LICENSE.txt
            imgui/LICENSE.txt imguizmo/LICENSE json/LICENSE.MIT nvrhi/LICENSE.txt spdlog/LICENSE
            spdlog/include/spdlog/fmt/bundled/fmt.license.rst spirv-cross/LICENSE spirv-headers/LICENSE
            spirv-tools/LICENSE stb/LICENSE tinyexr/LICENSE tinyexr/NOTICE tinyexr/deps/miniz/LICENSE tinygltf/LICENSE
            vulkan-headers/LICENSE.md)
        get_filename_component(directory "${notice}" DIRECTORY)
        install(FILES "${PROJECT_SOURCE_DIR}/ThirdParty/${notice}" DESTINATION "Licenses/${directory}")
    endforeach()
    # 这些快照还将多份许可正文单独存放在 LICENSES 下, 随各自的总说明一起交付.
    # Vulkan C 头参与编译, 随包保留来源及许可. 设备驱动和系统加载器由运行环境提供.
    foreach(dependency IN ITEMS glad glslang spirv-cross vulkan-headers)
        install(DIRECTORY "${PROJECT_SOURCE_DIR}/ThirdParty/${dependency}/LICENSES"
            DESTINATION "Licenses/${dependency}" FILES_MATCHING PATTERN "*.txt")
    endforeach()
endif()
