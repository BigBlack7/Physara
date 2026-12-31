# Engine 在此装配 Core, CPU Asset 和 Scene, 独立 RenderGraph, View 和 Shader 目标.
# Core 提供 CPU 基础机制. FrameArena 的复用时机由 Runtime 决定, 日志和 CNG 后端私有链接.
add_library(PhysaraCore STATIC
    Core/Identity.hpp
    Core/Jobs.hpp
    Core/ContentHash.hpp
    Core/ContentHash.cpp
    Core/ResourceIO.hpp
    Core/ResourceIO.cpp
    Core/FrameArena.hpp
    Core/FrameArena.cpp
    Core/Error.hpp
    Core/Error.cpp
    Core/Diagnostics.hpp
    Core/Diagnostics.cpp
)
target_include_directories(PhysaraCore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(PhysaraCore PRIVATE spdlog bcrypt)
target_compile_features(PhysaraCore PUBLIC cxx_std_20)
set_target_properties(PhysaraCore PROPERTIES CXX_EXTENSIONS OFF)
target_compile_options(PhysaraCore PRIVATE /W4 /WX /utf-8 /permissive-)

# Asset 在 Core 的受控快照上执行图像, EXR 和模型导入. 解码依赖由资产目标私有链接.
add_subdirectory(Asset)
add_subdirectory(Scene)

# 独立图目标提供 CPU 声明和计划, 并通过公共 RHI 在借用的即时录制中执行.
add_subdirectory(Renderer/RenderGraph)

# PRODUCT 将目录角色传给打包驱动, 与热重载共用同一组阶段和结构值检查.
# 常规 Forward 颜色和主深度共享静态顶点入口. 受光角色按 DFG 和环境采样需求分别打包.
# 天空混入工作色. 显示分级, FXAA 和缩放各自生成包; 后两者共用 DisplayPost 的同一组活动绑定.
add_subdirectory(Shader)
physara_add_shader_interface(StaticForward Shader/Interface/StaticForward.json)
physara_add_shader_interface(ForwardDisplay Shader/Interface/ForwardDisplay.json)
physara_add_shader_interface(ForwardSky Shader/Interface/ForwardSky.json)
physara_add_shader_interface(DisplayPost Shader/Interface/DisplayPost.json)
physara_add_shader_interface(EditorOverlay Shader/Interface/EditorOverlay.json)
physara_add_shader_interface(PickIcons Shader/Interface/PickIcons.json)
physara_add_shader_interface(PlacementSample Shader/Interface/PlacementSample.json)

# 拾取沿用静态资源布局. 此规则与源码热重载都选择同一源 schema 中的拾取 IO 派生项.
physara_add_shader_interface(StaticViewportPick Shader/Interface/StaticForward.json DERIVED)
physara_add_shader_interface(HeightFog Shader/Interface/HeightFog.json)
physara_add_shader_interface(Taa Shader/Interface/Taa.json)
physara_add_shader_interface(DepthOfField Shader/Interface/DepthOfField.json)
physara_add_shader_interface(Bloom Shader/Interface/Bloom.json)
physara_add_shader_interface(SurfacePreview Shader/Interface/SurfacePreview.json)
physara_add_shader_interface(TypedPreview Shader/Interface/TypedPreview.json)
physara_add_shader_program(StaticForward StaticForward ../Shaders/Passes/Forward/StaticForward.json ../Shaders PRODUCT)
# 核心表面共用现有顶点和材质 ABI, 片元入口写四个固定类型附件.
physara_add_shader_program(StaticCoreGBuffer StaticForward ../Shaders/Passes/GBuffer/StaticCoreGBuffer.json ../Shaders PRODUCT)
# 辅助表面共用静态顶点接口, 仅向 G1 和 G3 写颜色附件.
physara_add_shader_program(StaticSurfaceAux StaticForward ../Shaders/Passes/GBuffer/StaticSurfaceAux.json ../Shaders PRODUCT)
set(screenSurfacePrograms StaticForwardSurface StaticForwardSurfaceEligibility StaticForwardSurfaceAnisotropy
    StaticSurfaceAuxEligibility StaticSurfaceAuxAnisotropy)
# 前向紧凑表面和辅助资格按实际波瓣选择片元配方, 共用静态 Draw 顶点接口.
foreach(program IN ITEMS StaticForwardSurface StaticForwardSurfaceEligibility StaticForwardSurfaceAnisotropy)
    physara_add_shader_program(${program} StaticForward ../Shaders/Passes/Forward/${program}.json ../Shaders PRODUCT)
endforeach()
foreach(program IN ITEMS StaticSurfaceAuxEligibility StaticSurfaceAuxAnisotropy)
    physara_add_shader_program(${program} StaticForward ../Shaders/Passes/GBuffer/${program}.json ../Shaders PRODUCT)
endforeach()
physara_add_shader_program(StaticDepth StaticForward ../Shaders/Passes/Forward/StaticDepth.json ../Shaders PRODUCT)
# 阴影深度使用专用投影顶点和共享 MASK 片元. 各诊断包复用数组查询, 以各自的入口呈现级联或灯面.
physara_add_shader_program(StaticShadowDepth StaticForward ../Shaders/Passes/Shadow/StaticShadowDepth.json ../Shaders PRODUCT)
physara_add_shader_program(StaticCascadePreview StaticForward ../Shaders/Passes/Shadow/StaticCascadePreview.json ../Shaders PRODUCT)
physara_add_shader_program(StaticSpotShadowPreview StaticForward ../Shaders/Passes/Shadow/StaticSpotShadowPreview.json ../Shaders PRODUCT)
physara_add_shader_program(StaticPointShadowPreview StaticForward ../Shaders/Passes/Shadow/StaticPointShadowPreview.json ../Shaders PRODUCT)
physara_add_shader_program(StaticForwardPhysical StaticForward ../Shaders/Passes/Forward/StaticForwardPhysical.json ../Shaders PRODUCT)
physara_add_shader_program(StaticForwardIbl StaticForward ../Shaders/Passes/Forward/StaticForwardIbl.json ../Shaders PRODUCT)
# 受光 Pass 读取数组时使用独立活动绑定, Hard 和 PCF 共用同一程序.
physara_add_shader_program(StaticForwardShadows StaticForward ../Shaders/Passes/Forward/StaticForwardShadows.json ../Shaders PRODUCT)
physara_add_shader_program(StaticForwardPhysicalShadows StaticForward ../Shaders/Passes/Forward/StaticForwardPhysicalShadows.json ../Shaders PRODUCT)
physara_add_shader_program(StaticForwardIblShadows StaticForward ../Shaders/Passes/Forward/StaticForwardIblShadows.json ../Shaders PRODUCT)
# Froxel 只扩展不透明颜色角色, 资源合同沿用 StaticForward 结构定义.
physara_add_shader_program(StaticForwardPlus StaticForward ../Shaders/Passes/Forward/StaticForwardPlus.json ../Shaders PRODUCT)
physara_add_shader_program(StaticForwardPlusPhysical StaticForward ../Shaders/Passes/Forward/StaticForwardPlusPhysical.json ../Shaders PRODUCT)
physara_add_shader_program(StaticForwardPlusIbl StaticForward ../Shaders/Passes/Forward/StaticForwardPlusIbl.json ../Shaders PRODUCT)
physara_add_shader_program(StaticForwardPlusShadows StaticForward ../Shaders/Passes/Forward/StaticForwardPlusShadows.json ../Shaders PRODUCT)
physara_add_shader_program(StaticForwardPlusPhysicalShadows StaticForward ../Shaders/Passes/Forward/StaticForwardPlusPhysicalShadows.json ../Shaders PRODUCT)
physara_add_shader_program(StaticForwardPlusIblShadows StaticForward ../Shaders/Passes/Forward/StaticForwardPlusIblShadows.json ../Shaders PRODUCT)
# IOR/specular 只为受光颜色生成包. 顺序对应 ProductShader 的全灯与 Froxel 角色.
set(iorSpecularPrograms
    StaticForwardIorSpecular StaticForwardIorSpecularPhysical StaticForwardIorSpecularIbl
    StaticForwardIorSpecularShadows StaticForwardIorSpecularPhysicalShadows StaticForwardIorSpecularIblShadows
    StaticForwardPlusIorSpecular StaticForwardPlusIorSpecularPhysical StaticForwardPlusIorSpecularIbl
    StaticForwardPlusIorSpecularShadows StaticForwardPlusIorSpecularPhysicalShadows StaticForwardPlusIorSpecularIblShadows
)
# 同一组清漆颜色角色同时接收核心及 IOR/specular 基底, 仅受光路径引用这些包.
set(clearcoatPrograms
    StaticForwardClearcoat StaticForwardClearcoatPhysical StaticForwardClearcoatIbl
    StaticForwardClearcoatShadows StaticForwardClearcoatPhysicalShadows StaticForwardClearcoatIblShadows
    StaticForwardPlusClearcoat StaticForwardPlusClearcoatPhysical StaticForwardPlusClearcoatIbl
    StaticForwardPlusClearcoatShadows StaticForwardPlusClearcoatPhysicalShadows StaticForwardPlusClearcoatIblShadows
)
# 独立 sheen 和叠加清漆各自拥有全灯/Froxel 颜色族, 共用受光及阴影次序.
set(sheenPrograms
    StaticForwardSheen StaticForwardSheenPhysical StaticForwardSheenIbl
    StaticForwardSheenShadows StaticForwardSheenPhysicalShadows StaticForwardSheenIblShadows
    StaticForwardPlusSheen StaticForwardPlusSheenPhysical StaticForwardPlusSheenIbl
    StaticForwardPlusSheenShadows StaticForwardPlusSheenPhysicalShadows StaticForwardPlusSheenIblShadows
    StaticForwardSheenClearcoat StaticForwardSheenClearcoatPhysical StaticForwardSheenClearcoatIbl
    StaticForwardSheenClearcoatShadows StaticForwardSheenClearcoatPhysicalShadows StaticForwardSheenClearcoatIblShadows
    StaticForwardPlusSheenClearcoat StaticForwardPlusSheenClearcoatPhysical StaticForwardPlusSheenClearcoatIbl
    StaticForwardPlusSheenClearcoatShadows StaticForwardPlusSheenClearcoatPhysicalShadows StaticForwardPlusSheenClearcoatIblShadows
)
# 各向异性共用核心和 IOR/specular 基底, 只新增一组全灯/Froxel 颜色包.
set(anisotropyPrograms
    StaticForwardAnisotropy StaticForwardAnisotropyPhysical StaticForwardAnisotropyIbl
    StaticForwardAnisotropyShadows StaticForwardAnisotropyPhysicalShadows StaticForwardAnisotropyIblShadows
    StaticForwardPlusAnisotropy StaticForwardPlusAnisotropyPhysical StaticForwardPlusAnisotropyIbl
    StaticForwardPlusAnisotropyShadows StaticForwardPlusAnisotropyPhysicalShadows StaticForwardPlusAnisotropyIblShadows
)
# 薄膜独立和清漆组合各有一组受光包, 基底及连续薄膜参数由同一材质行提供.
set(iridescencePrograms
    StaticForwardIridescence StaticForwardIridescencePhysical StaticForwardIridescenceIbl
    StaticForwardIridescenceShadows StaticForwardIridescencePhysicalShadows StaticForwardIridescenceIblShadows
    StaticForwardPlusIridescence StaticForwardPlusIridescencePhysical StaticForwardPlusIridescenceIbl
    StaticForwardPlusIridescenceShadows StaticForwardPlusIridescencePhysicalShadows StaticForwardPlusIridescenceIblShadows
    StaticForwardIridescenceClearcoat StaticForwardIridescenceClearcoatPhysical StaticForwardIridescenceClearcoatIbl
    StaticForwardIridescenceClearcoatShadows StaticForwardIridescenceClearcoatPhysicalShadows StaticForwardIridescenceClearcoatIblShadows
    StaticForwardPlusIridescenceClearcoat StaticForwardPlusIridescenceClearcoatPhysical StaticForwardPlusIridescenceClearcoatIbl
    StaticForwardPlusIridescenceClearcoatShadows StaticForwardPlusIridescenceClearcoatPhysicalShadows StaticForwardPlusIridescenceClearcoatIblShadows
)
# 薄壁和体积共用全灯表. 体积角色额外消费厚度与透明前深度, 各按实际 DFG、环境和阴影组合生成.
set(refractionPrograms StaticForwardRefractivePhysical StaticForwardRefractiveIbl
    StaticForwardRefractivePhysicalShadows StaticForwardRefractiveIblShadows
    StaticForwardVolumePhysical StaticForwardVolumeIbl StaticForwardVolumePhysicalShadows StaticForwardVolumeIblShadows)
foreach(program IN LISTS iorSpecularPrograms clearcoatPrograms sheenPrograms anisotropyPrograms iridescencePrograms
        refractionPrograms)
    physara_add_shader_program(${program} StaticForward ../Shaders/Passes/Forward/${program}.json ../Shaders PRODUCT)
endforeach()
# 核心屏幕光照使用相同的灯光 ABI. 每个 role 只建立一个 RGBA16F 全屏 Pipeline.
set(deferredPrograms DeferredLighting DeferredLightingPhysical DeferredLightingIbl DeferredLightingShadows
    DeferredLightingPhysicalShadows DeferredLightingIblShadows)
foreach(program IN LISTS deferredPrograms)
    physara_add_shader_program(${program} StaticForward ../Shaders/Passes/Deferred/${program}.json ../Shaders PRODUCT)
endforeach()
physara_add_shader_program(ForwardSky ForwardSky ../Shaders/Passes/Forward/ForwardSky.json ../Shaders PRODUCT)
physara_add_shader_program(ForwardDisplay ForwardDisplay ../Shaders/Passes/Forward/ForwardDisplay.json ../Shaders PRODUCT)
# 编辑显示和覆盖重画纳入产品包. 只有主视口的实际编辑消费者登记原生需求.
physara_add_shader_program(EditorOverlay EditorOverlay ../Shaders/Passes/EditorOverlay/EditorOverlay.json ../Shaders PRODUCT)
physara_add_shader_program(StaticSelectionMask StaticForward
    ../Shaders/Passes/EditorOverlay/StaticSelectionMask.json ../Shaders PRODUCT)
physara_add_shader_program(StaticViewportPick StaticViewportPick
    ../Shaders/Passes/EditorOverlay/StaticViewportPick.json ../Shaders PRODUCT)
physara_add_shader_program(PickIcons PickIcons ../Shaders/Passes/EditorOverlay/PickIcons.json ../Shaders PRODUCT)
# 落点在主路最终合成后单点取样. 与随包接口配对, 修改取样语义须同步主机解码.
physara_add_shader_program(PlacementSample PlacementSample
    ../Shaders/Passes/EditorOverlay/PlacementSample.json ../Shaders PRODUCT)
set_property(DIRECTORY APPEND PROPERTY PHYSARA_STATIC_COVERAGE_ROLES StaticViewportPick PickIcons EditorOverlay PlacementSample)
foreach(program DisplayColorGrading DisplayFxaa DisplayScale)
    physara_add_shader_program(${program} DisplayPost ../Shaders/PostProcess/${program}.json ../Shaders PRODUCT)
endforeach()
# 高度雾独立生成 ABI, 只在物理颜色需要时准备原生程序.
physara_add_shader_program(HeightFog HeightFog ../Shaders/PostProcess/HeightFog.json ../Shaders PRODUCT)
# TAA 冷帧不绑定历史. 活跃透明通过基础材质包派生的整数第二输出来报失效.
set(taaPrograms TaaPrime TaaPrimeReactive TaaResolve TaaResolveReactive)
foreach(program IN LISTS taaPrograms)
    physara_add_shader_program(${program} Taa ../Shaders/PostProcess/TaaPrime.json ../Shaders PRODUCT)
endforeach()

# 景深的完整空间链作为固定产品程序交付. 运行期按活跃透视 View 准备.
set(depthOfFieldPrograms DepthOfFieldCoc DepthOfFieldLayers DepthOfFieldTiles
    DepthOfFieldDilate DepthOfFieldGather DepthOfFieldComposite)
foreach(program IN LISTS depthOfFieldPrograms)
    physara_add_shader_program(${program} DepthOfField ../Shaders/PostProcess/${program}.json ../Shaders PRODUCT)
endforeach()

# Bloom 各级复用四个固定全屏程序. 档位只限制图层数, 阈值和增益作为帧数据.
set(bloomPrograms BloomPrefilter BloomDownsample BloomUpsample BloomComposite)
foreach(program IN LISTS bloomPrograms)
    physara_add_shader_program(${program} Bloom ../Shaders/PostProcess/${program}.json ../Shaders PRODUCT)
endforeach()
set(taaMarkerSource "${CMAKE_CURRENT_SOURCE_DIR}/Shader/TaaMarkerPrograms.inc")
# 枚举与包 target 共用这份透明角色清单. 清单增删会重新配置, 随后由各包规则追踪自己的 Shader 依赖.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${taaMarkerSource}")
file(STRINGS "${taaMarkerSource}" taaMarkerRows REGEX "^PHYSARA_TAA_MARKED")
foreach(row IN LISTS taaMarkerRows)
    string(REGEX MATCH "^PHYSARA_TAA_MARKED[(]([A-Za-z]+)[)]$" entry "${row}")
    if(NOT entry)
        message(FATAL_ERROR "Invalid TAA transparent product entry: ${row}")
    endif()
    set(baseProgram "${CMAKE_MATCH_1}")
    set(program "${baseProgram}TaaMarker")
    physara_add_shader_program(${program} StaticForward ../Shaders/Passes/Forward/${baseProgram}.json ../Shaders PRODUCT)
    list(APPEND taaPrograms ${program})
endforeach()
# 表面诊断按深度或混合颜色类型准备原生配方, 共用一张普通 UI 颜色目标.
set(surfacePreviewPrograms SurfaceDepthPreview SurfaceGBufferPreview)
foreach(program IN LISTS surfacePreviewPrograms)
    physara_add_shader_program(${program} SurfacePreview ../Shaders/Passes/SurfacePreview/${program}.json ../Shaders PRODUCT)
endforeach()
# 资源预览各自声明原生产资源的采样类型, 共享图内线性颜色转换接口.
set(typedPreviewPrograms TaaValidityPreview EnvironmentFacePreview ShadowLayerPreview)
foreach(program IN LISTS typedPreviewPrograms)
    physara_add_shader_program(${program} TypedPreview ../Shaders/Passes/SurfacePreview/${program}.json ../Shaders PRODUCT)
endforeach()
physara_add_shader_interface(ScreenSpace Shader/Interface/ScreenSpace.json)
# 全屏角色共用 ScreenSpace 接口. SSR 的两种追踪入口分别读取紧凑表面或 GBuffer, 并共用 Gaussian 程序.
set(screenImagePrograms ScreenDepthBase ScreenDepthBaseGBuffer ScreenDepthReduce ScreenDepthMipPreview ScreenSurfacePreview
    ScreenAmbientOcclusion ScreenAmbientOcclusionFilter ScreenAmbientOcclusionPreview ScreenContactShadow
    ScreenReflectionTrace ScreenReflectionTraceGBuffer ScreenReflectionGaussian)
foreach(program IN LISTS screenImagePrograms)
    physara_add_shader_program(${program} ScreenSpace ../Shaders/Passes/ScreenSpace/${program}.json ../Shaders PRODUCT)
endforeach()

# 仅从可受光的不透明 IBL 配方派生 AO 包. 源码换代也用同一角色清单和源请求.
set(aoProgramsSource "${CMAKE_CURRENT_SOURCE_DIR}/Shader/AmbientOcclusionPrograms.inc")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${aoProgramsSource}")
file(STRINGS "${aoProgramsSource}" aoProgramRows REGEX "^PHYSARA_AO_COLOR")
set(aoColorPrograms)
set(reflectionColorPrograms)
foreach(row IN LISTS aoProgramRows)
    string(REGEX MATCH "^PHYSARA_AO_COLOR[(]([A-Za-z]+), (Forward|Deferred)[)]$" entry "${row}")
    if(NOT entry)
        message(FATAL_ERROR "Invalid ambient occlusion product entry: ${row}")
    endif()
    set(baseProgram "${CMAKE_MATCH_1}")
    set(basePass "${CMAKE_MATCH_2}")
    set(program "${baseProgram}Ao")
    physara_add_shader_program(${program} StaticForward
        ../Shaders/Passes/${basePass}/${baseProgram}.json ../Shaders PRODUCT)
    list(APPEND aoColorPrograms ${program})
    # 相同的不透明 IBL 清单也提供独立反射与 AO 加反射, 连续档位使用同一程序.
    foreach(reflection IN ITEMS ${baseProgram}Ssr ${program}Ssr)
        physara_add_shader_program(${reflection} StaticForward
            ../Shaders/Passes/${basePass}/${baseProgram}.json ../Shaders PRODUCT)
        list(APPEND reflectionColorPrograms ${reflection})
    endforeach()
endforeach()

# 接触读项只派生自普通不透明阴影角色. 共用 AO 的配方保留原有间接光结构位.
set(contactProgramsSource "${CMAKE_CURRENT_SOURCE_DIR}/Shader/ContactShadowPrograms.inc")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${contactProgramsSource}")
file(STRINGS "${contactProgramsSource}" contactProgramRows REGEX "^PHYSARA_CONTACT_COLOR")
set(contactColorPrograms)
foreach(row IN LISTS contactProgramRows)
    string(REGEX MATCH "^PHYSARA_CONTACT_COLOR(_AO)?[(]([A-Za-z]+), (Forward|Deferred)[)]$" entry "${row}")
    if(NOT entry)
        message(FATAL_ERROR "Invalid contact shadow product entry: ${row}")
    endif()
    set(baseProgram "${CMAKE_MATCH_2}")
    set(basePass "${CMAKE_MATCH_3}")
    set(suffixes Contact)
    if(CMAKE_MATCH_1 STREQUAL "_AO")
        list(APPEND suffixes AoContact ContactSsr AoContactSsr)
    endif()
    foreach(suffix IN LISTS suffixes)
        set(program "${baseProgram}${suffix}")
        physara_add_shader_program(${program} StaticForward
            ../Shaders/Passes/${basePass}/${baseProgram}.json ../Shaders PRODUCT)
        list(APPEND contactColorPrograms ${program})
    endforeach()
endforeach()

# Renderer 管理只读 Scene/View 工作集、生效颜色代及静态 Forward 准备与图声明.
# 公开头使用 Scene 的位姿/身份和图值, 因此传播 Scene 与 RenderGraph 依赖.
# 主视锥和阴影体在 Renderer 内共享 GLM 运算. 阴影规划接收设备上限的值, 无需链接具体后端.
# View 准备头以前置声明借出 Froxel 载荷. Renderer 的 Lighting 头在模块内包含当前配置生成的数据布局.
# Editor 与 Runtime 经此依赖消费公共图接口; Renderer 本身不反向依赖窗口或 UI.
add_library(PhysaraRenderer STATIC
    Renderer/View.hpp Renderer/View.cpp
    Renderer/FrameGraph.hpp Renderer/FrameGraph.cpp
    Renderer/Prepare/SceneFrame.hpp Renderer/Prepare/SceneFrame.cpp
    Renderer/Prepare/CameraSnapshot.hpp
    Renderer/Prepare/ViewFrustum.hpp
    Renderer/Prepare/ViewPreparation.hpp Renderer/Prepare/ViewPreparation.cpp
    Renderer/Lighting/PunctualLights.hpp Renderer/Lighting/PunctualLights.cpp
    Renderer/Lighting/Froxel.hpp Renderer/Lighting/Froxel.cpp
    Renderer/Lighting/FroxelGpu.hpp Renderer/Lighting/FroxelGpu.cpp
    Renderer/Lighting/LightVolume.hpp
    Renderer/Lighting/ShadowPlan.hpp Renderer/Lighting/ShadowPlan.cpp
    Renderer/Lighting/ShadowSampling.hpp Renderer/Lighting/ShadowSampling.cpp
    Renderer/Lighting/ShadowVolumes.hpp Renderer/Lighting/ShadowVolumes.cpp
    Renderer/Lighting/EnvironmentBake.hpp Renderer/Lighting/EnvironmentBake.cpp
    Renderer/Lighting/EnvironmentCache.hpp Renderer/Lighting/EnvironmentCache.cpp
    Renderer/Lighting/EnvironmentGpu.cpp
    Renderer/Materials/StaticGpu.hpp Renderer/Materials/StaticGpu.cpp Renderer/Materials/StaticTextures.cpp
    Renderer/Draw/StaticDraw.cpp
    Renderer/PostProcess/ColorLut.hpp Renderer/PostProcess/ColorLut.cpp
    Renderer/PostProcess/Display.hpp Renderer/PostProcess/Display.cpp Renderer/PostProcess/DisplayOutput.hpp
    Renderer/PostProcess/HeightFog.hpp Renderer/PostProcess/HeightFog.cpp
    Renderer/PostProcess/Taa.hpp Renderer/PostProcess/Taa.cpp
    Renderer/PostProcess/DepthOfField.hpp Renderer/PostProcess/DepthOfField.cpp
    Renderer/PostProcess/Bloom.hpp Renderer/PostProcess/Bloom.cpp
    Renderer/Paths/Forward.hpp Renderer/Paths/Forward.cpp
    Renderer/Paths/ForwardShaderKeys.hpp Renderer/Paths/ForwardShaderPreparation.cpp
    Renderer/Paths/SurfacePreview.cpp
    Renderer/Paths/ScreenInputs.hpp Renderer/Paths/ScreenInputs.cpp
)
target_link_libraries(PhysaraRenderer PUBLIC PhysaraCore PhysaraScene PhysaraRHI PhysaraRenderGraph
    PRIVATE PhysaraShader glm filament_display)
target_include_directories(PhysaraRenderer PRIVATE "${PROJECT_BINARY_DIR}/Generated/Shader/$<CONFIG>")

# 轮廓与拾取重画对照本配置的程序摘要. 图标还要配对显示和拾取的遮挡程序, 参照表随 Renderer 编译.
get_property(staticCoverageRoles DIRECTORY PROPERTY PHYSARA_STATIC_COVERAGE_ROLES)
list(SORT staticCoverageRoles)
set(coverageRoot "${PROJECT_BINARY_DIR}/Generated/Shader/$<CONFIG>")
set(coverageRoster "${coverageRoot}/SelectionCoverageRoles.txt")
set(coverageHeader "${coverageRoot}/SelectionCoveragePrograms.hpp")
set(coveragePackages "${PROJECT_BINARY_DIR}/Shaders/$<CONFIG>")
set(coverageInputs)
foreach(program IN LISTS staticCoverageRoles)
    list(APPEND coverageInputs "${${program}PackageTarget}" "${${program}Package}" "${coveragePackages}/${program}.stamp")
endforeach()
string(JOIN "\n" coverageRoles ${staticCoverageRoles})
file(GENERATE OUTPUT "${coverageRoster}" CONTENT "${coverageRoles}\n")
add_custom_command(OUTPUT "${coverageHeader}"
    COMMAND "${CMAKE_COMMAND}" "-DcoverageRoster=${coverageRoster}" "-DcoveragePackages=${coveragePackages}"
        "-DcoverageHeader=${coverageHeader}" -P "${CMAKE_CURRENT_SOURCE_DIR}/Shader/SelectionCoverage.cmake"
    DEPENDS "${coverageRoster}" "${CMAKE_CURRENT_SOURCE_DIR}/Shader/SelectionCoverage.cmake" ${coverageInputs}
    COMMENT "Recording static coverage Shader identities"
    VERBATIM)
add_custom_target(PhysaraSelectionCoverage DEPENDS "${coverageHeader}")
add_dependencies(PhysaraRenderer PhysaraSelectionCoverage)

add_dependencies(PhysaraRenderer PhysaraShaderInterfaceStaticForward PhysaraShaderInterfaceForwardDisplay
    PhysaraShaderInterfaceForwardSky PhysaraShaderInterfaceDisplayPost PhysaraShaderInterfaceSurfacePreview
    PhysaraShaderInterfaceTypedPreview
    PhysaraShaderInterfaceScreenSpace PhysaraShaderInterfaceHeightFog PhysaraShaderInterfaceTaa
    PhysaraShaderInterfaceDepthOfField PhysaraShaderInterfaceBloom PhysaraShaderInterfaceEditorOverlay
    PhysaraShaderInterfaceStaticViewportPick PhysaraShaderInterfacePickIcons PhysaraShaderInterfacePlacementSample)
target_compile_features(PhysaraRenderer PUBLIC cxx_std_20)
set_target_properties(PhysaraRenderer PROPERTIES CXX_EXTENSIONS OFF)
target_compile_options(PhysaraRenderer PRIVATE /W4 /WX /utf-8 /permissive-)

# Runtime 通过同一生成目标定位配置包. Renderer 使用接口及静态覆盖程序摘要.
set_property(TARGET PhysaraRenderer PROPERTY PHYSARA_IOR_SPECULAR_PROGRAMS "${iorSpecularPrograms}")
set_property(TARGET PhysaraRenderer PROPERTY PHYSARA_CLEARCOAT_PROGRAMS "${clearcoatPrograms}")
set_property(TARGET PhysaraRenderer PROPERTY PHYSARA_SHEEN_PROGRAMS "${sheenPrograms}")
set_property(TARGET PhysaraRenderer PROPERTY PHYSARA_ANISOTROPY_PROGRAMS "${anisotropyPrograms}")
set_property(TARGET PhysaraRenderer PROPERTY PHYSARA_IRIDESCENCE_PROGRAMS "${iridescencePrograms}")
set_property(TARGET PhysaraRenderer PROPERTY PHYSARA_REFRACTION_PROGRAMS "${refractionPrograms}")
set_property(TARGET PhysaraRenderer PROPERTY PHYSARA_SCREEN_PROGRAMS
    "${screenSurfacePrograms};${screenImagePrograms};HeightFog;${aoColorPrograms};${contactColorPrograms};${reflectionColorPrograms};${taaPrograms};${depthOfFieldPrograms};${bloomPrograms}")
foreach(program StaticForward StaticCoreGBuffer StaticSurfaceAux StaticDepth ForwardDisplay StaticForwardPhysical StaticForwardIbl ForwardSky
        DisplayColorGrading DisplayFxaa DisplayScale StaticShadowDepth StaticCascadePreview
        StaticSpotShadowPreview StaticPointShadowPreview StaticForwardShadows StaticForwardPhysicalShadows
        StaticForwardIblShadows StaticForwardPlus StaticForwardPlusPhysical StaticForwardPlusIbl
        StaticForwardPlusShadows StaticForwardPlusPhysicalShadows StaticForwardPlusIblShadows ${deferredPrograms}
        ${surfacePreviewPrograms} ${typedPreviewPrograms} EditorOverlay StaticSelectionMask StaticViewportPick PickIcons PlacementSample
        ${iorSpecularPrograms} ${clearcoatPrograms} ${sheenPrograms} ${anisotropyPrograms}
         ${iridescencePrograms} ${refractionPrograms} ${screenSurfacePrograms} ${screenImagePrograms} ${aoColorPrograms}
         ${contactColorPrograms} ${reflectionColorPrograms} HeightFog ${taaPrograms} ${depthOfFieldPrograms} ${bloomPrograms})
    set_property(TARGET PhysaraRenderer PROPERTY "PHYSARA_${program}_PACKAGE" "${${program}Package}")
    set_property(TARGET PhysaraRenderer PROPERTY "PHYSARA_${program}_TARGET" "${${program}PackageTarget}")
endforeach()
