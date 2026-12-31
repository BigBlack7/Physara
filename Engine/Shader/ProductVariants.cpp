#include "ProductVariants.hpp"

/// @file
/// @brief 把产品程序名和结构字段解析为唯一的目录项, 为离线打包和重载提供相同的阶段入口.

#include <algorithm>
#include <charconv>

#include "BuildSupport.hpp"

namespace Physara::Shader
{
    // 角色值也是包数组下标. Direct, DFG 和 IBL 按候选来源及是否读取阴影数组选择片元入口.
    // 三种诊断共用数组查询, 以入口决定配色. Hard/PCF 和级联数量均随本帧数据传入.
    static constexpr std::array<ProductProgram, std::size_t(FirstTaaMarker)> BasePrograms{{
        {{ProductShader::StaticForward}, "StaticForward", "StaticForward",
         "Passes/Forward/StaticForward.json", "Passes/Forward/Static.vert", "Passes/Forward/Color.frag"},
        {{ProductShader::StaticDepth}, "StaticDepth", "StaticForward",
         "Passes/Forward/StaticDepth.json", "Passes/Forward/Static.vert", "Passes/Forward/Depth.frag"},
        {{ProductShader::ForwardDisplay}, "ForwardDisplay", "ForwardDisplay",
         "Passes/Forward/ForwardDisplay.json", "Passes/Forward/Display.vert", "Passes/Forward/Display.frag"},
        {{ProductShader::StaticForwardPhysical, 1}, "StaticForwardPhysical", "StaticForward",
         "Passes/Forward/StaticForwardPhysical.json", "Passes/Forward/Static.vert", "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardIbl, 2}, "StaticForwardIbl", "StaticForward",
         "Passes/Forward/StaticForwardIbl.json", "Passes/Forward/Static.vert", "Passes/Forward/Color.frag"},
        {{ProductShader::ForwardSky}, "ForwardSky", "ForwardSky",
         "Passes/Forward/ForwardSky.json", "Passes/Forward/Sky.vert", "Passes/Forward/Sky.frag"},
        {{ProductShader::DisplayColorGrading}, "DisplayColorGrading", "DisplayPost",
         "PostProcess/DisplayColorGrading.json", "Passes/Forward/Display.vert", "PostProcess/DisplayColorGrading.frag"},
        {{ProductShader::DisplayFxaa}, "DisplayFxaa", "DisplayPost",
         "PostProcess/DisplayFxaa.json", "Passes/Forward/Display.vert", "PostProcess/DisplayFxaa.frag"},
        {{ProductShader::DisplayScale}, "DisplayScale", "DisplayPost",
         "PostProcess/DisplayScale.json", "Passes/Forward/Display.vert", "PostProcess/DisplayScale.frag"},
        {{ProductShader::StaticShadowDepth}, "StaticShadowDepth", "StaticForward",
         "Passes/Shadow/StaticShadowDepth.json", "Passes/Shadow/Depth.vert", "Passes/Forward/Depth.frag"},
        {{ProductShader::StaticCascadePreview}, "StaticCascadePreview", "StaticForward",
         "Passes/Shadow/StaticCascadePreview.json", "Passes/Forward/Static.vert", "Passes/Shadow/CascadePreview.frag"},
        {{ProductShader::StaticSpotShadowPreview}, "StaticSpotShadowPreview", "StaticForward",
         "Passes/Shadow/StaticSpotShadowPreview.json", "Passes/Forward/Static.vert", "Passes/Shadow/SpotPreview.frag"},
        {{ProductShader::StaticPointShadowPreview}, "StaticPointShadowPreview", "StaticForward",
         "Passes/Shadow/StaticPointShadowPreview.json", "Passes/Forward/Static.vert", "Passes/Shadow/PointPreview.frag"},
        {{ProductShader::StaticForwardShadows}, "StaticForwardShadows", "StaticForward",
         "Passes/Forward/StaticForwardShadows.json", "Passes/Forward/Static.vert", "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardPhysicalShadows, 1}, "StaticForwardPhysicalShadows", "StaticForward",
         "Passes/Forward/StaticForwardPhysicalShadows.json", "Passes/Forward/Static.vert", "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardIblShadows, 2}, "StaticForwardIblShadows", "StaticForward",
         "Passes/Forward/StaticForwardIblShadows.json", "Passes/Forward/Static.vert", "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardPlus}, "StaticForwardPlus", "StaticForward",
         "Passes/Forward/StaticForwardPlus.json", "Passes/Forward/Static.vert", "Passes/Forward/FroxelColor.frag"},
        {{ProductShader::StaticForwardPlusPhysical, 1}, "StaticForwardPlusPhysical", "StaticForward",
         "Passes/Forward/StaticForwardPlusPhysical.json", "Passes/Forward/Static.vert", "Passes/Forward/FroxelColor.frag"},
        {{ProductShader::StaticForwardPlusIbl, 2}, "StaticForwardPlusIbl", "StaticForward",
         "Passes/Forward/StaticForwardPlusIbl.json", "Passes/Forward/Static.vert", "Passes/Forward/FroxelColor.frag"},
        {{ProductShader::StaticForwardPlusShadows}, "StaticForwardPlusShadows", "StaticForward",
         "Passes/Forward/StaticForwardPlusShadows.json", "Passes/Forward/Static.vert",
         "Passes/Forward/FroxelShadowColor.frag"},
        {{ProductShader::StaticForwardPlusPhysicalShadows, 1}, "StaticForwardPlusPhysicalShadows", "StaticForward",
         "Passes/Forward/StaticForwardPlusPhysicalShadows.json", "Passes/Forward/Static.vert",
         "Passes/Forward/FroxelShadowColor.frag"},
        {{ProductShader::StaticForwardPlusIblShadows, 2}, "StaticForwardPlusIblShadows", "StaticForward",
         "Passes/Forward/StaticForwardPlusIblShadows.json", "Passes/Forward/Static.vert",
         "Passes/Forward/FroxelShadowColor.frag"},
        {{ProductShader::StaticCoreGBuffer}, "StaticCoreGBuffer", "StaticForward",
         "Passes/GBuffer/StaticCoreGBuffer.json", "Passes/Forward/Static.vert", "Passes/GBuffer/Core.frag"},
        {{ProductShader::StaticSurfaceAux}, "StaticSurfaceAux", "StaticForward",
         "Passes/GBuffer/StaticSurfaceAux.json", "Passes/Forward/Static.vert", "Passes/GBuffer/SurfaceAux.frag"},
        {{ProductShader::DeferredLighting}, "DeferredLighting", "StaticForward",
         "Passes/Deferred/DeferredLighting.json", "Passes/Forward/Display.vert", "Passes/Deferred/Lighting.frag"},
        {{ProductShader::DeferredLightingPhysical, 1}, "DeferredLightingPhysical", "StaticForward",
         "Passes/Deferred/DeferredLightingPhysical.json", "Passes/Forward/Display.vert", "Passes/Deferred/Lighting.frag"},
        {{ProductShader::DeferredLightingIbl, 2}, "DeferredLightingIbl", "StaticForward",
         "Passes/Deferred/DeferredLightingIbl.json", "Passes/Forward/Display.vert", "Passes/Deferred/Lighting.frag"},
        {{ProductShader::DeferredLightingShadows}, "DeferredLightingShadows", "StaticForward",
         "Passes/Deferred/DeferredLightingShadows.json", "Passes/Forward/Display.vert",
         "Passes/Deferred/LightingShadows.frag"},
        {{ProductShader::DeferredLightingPhysicalShadows, 1}, "DeferredLightingPhysicalShadows", "StaticForward",
         "Passes/Deferred/DeferredLightingPhysicalShadows.json", "Passes/Forward/Display.vert",
         "Passes/Deferred/LightingShadows.frag"},
        {{ProductShader::DeferredLightingIblShadows, 2}, "DeferredLightingIblShadows", "StaticForward",
         "Passes/Deferred/DeferredLightingIblShadows.json", "Passes/Forward/Display.vert",
         "Passes/Deferred/LightingShadows.frag"},
        {{ProductShader::SurfaceDepthPreview}, "SurfaceDepthPreview", "SurfacePreview",
         "Passes/SurfacePreview/SurfaceDepthPreview.json", "Passes/Forward/Display.vert",
         "Passes/SurfacePreview/Depth.frag"},
        {{ProductShader::SurfaceGBufferPreview}, "SurfaceGBufferPreview", "SurfacePreview",
         "Passes/SurfacePreview/SurfaceGBufferPreview.json", "Passes/Forward/Display.vert",
         "Passes/SurfacePreview/GBuffer.frag"},
        {{ProductShader::TaaValidityPreview}, "TaaValidityPreview", "TypedPreview",
         "Passes/SurfacePreview/TaaValidityPreview.json", "Passes/Forward/Display.vert",
         "Passes/SurfacePreview/Validity.frag"},
        {{ProductShader::EnvironmentFacePreview}, "EnvironmentFacePreview", "TypedPreview",
         "Passes/SurfacePreview/EnvironmentFacePreview.json", "Passes/Forward/Display.vert",
         "Passes/SurfacePreview/EnvironmentFace.frag"},
        {{ProductShader::ShadowLayerPreview}, "ShadowLayerPreview", "TypedPreview",
         "Passes/SurfacePreview/ShadowLayerPreview.json", "Passes/Forward/Display.vert",
         "Passes/SurfacePreview/ShadowLayer.frag"},
        {{ProductShader::StaticSelectionMask}, "StaticSelectionMask", "StaticForward",
         "Passes/EditorOverlay/StaticSelectionMask.json", "Passes/Forward/Static.vert",
         "Passes/EditorOverlay/Selection.frag"},
        {{ProductShader::EditorOverlay}, "EditorOverlay", "EditorOverlay",
         "Passes/EditorOverlay/EditorOverlay.json", "Passes/EditorOverlay/Overlay.vert",
         "Passes/EditorOverlay/Overlay.frag"},
        {{ProductShader::StaticViewportPick}, "StaticViewportPick", "StaticViewportPick",
         "Passes/EditorOverlay/StaticViewportPick.json", "Passes/EditorOverlay/Pick.vert",
         "Passes/EditorOverlay/Pick.frag", "StaticForward"},
        {{ProductShader::PickIcons}, "PickIcons", "PickIcons", "Passes/EditorOverlay/PickIcons.json",
         "Passes/EditorOverlay/PickIcons.vert", "Passes/EditorOverlay/PickIcons.frag"},
        {{ProductShader::PlacementSample}, "PlacementSample", "PlacementSample",
         "Passes/EditorOverlay/PlacementSample.json", "Passes/Forward/Display.vert",
         "Passes/EditorOverlay/PlacementSample.frag"},
        {{ProductShader::StaticForwardIorSpecular, 0, 1}, "StaticForwardIorSpecular", "StaticForward",
         "Passes/Forward/StaticForwardIorSpecular.json", "Passes/Forward/Static.vert",
         "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardIorSpecularPhysical, 1, 1}, "StaticForwardIorSpecularPhysical", "StaticForward",
         "Passes/Forward/StaticForwardIorSpecularPhysical.json", "Passes/Forward/Static.vert",
         "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardIorSpecularIbl, 2, 1}, "StaticForwardIorSpecularIbl", "StaticForward",
         "Passes/Forward/StaticForwardIorSpecularIbl.json", "Passes/Forward/Static.vert",
         "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardIorSpecularShadows, 0, 1}, "StaticForwardIorSpecularShadows", "StaticForward",
         "Passes/Forward/StaticForwardIorSpecularShadows.json", "Passes/Forward/Static.vert",
         "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardIorSpecularPhysicalShadows, 1, 1}, "StaticForwardIorSpecularPhysicalShadows", "StaticForward",
         "Passes/Forward/StaticForwardIorSpecularPhysicalShadows.json", "Passes/Forward/Static.vert",
         "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardIorSpecularIblShadows, 2, 1}, "StaticForwardIorSpecularIblShadows", "StaticForward",
         "Passes/Forward/StaticForwardIorSpecularIblShadows.json", "Passes/Forward/Static.vert",
         "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardPlusIorSpecular, 0, 1}, "StaticForwardPlusIorSpecular", "StaticForward",
         "Passes/Forward/StaticForwardPlusIorSpecular.json", "Passes/Forward/Static.vert",
         "Passes/Forward/FroxelColor.frag"},
        {{ProductShader::StaticForwardPlusIorSpecularPhysical, 1, 1}, "StaticForwardPlusIorSpecularPhysical", "StaticForward",
         "Passes/Forward/StaticForwardPlusIorSpecularPhysical.json", "Passes/Forward/Static.vert",
         "Passes/Forward/FroxelColor.frag"},
        {{ProductShader::StaticForwardPlusIorSpecularIbl, 2, 1}, "StaticForwardPlusIorSpecularIbl", "StaticForward",
         "Passes/Forward/StaticForwardPlusIorSpecularIbl.json", "Passes/Forward/Static.vert",
         "Passes/Forward/FroxelColor.frag"},
        {{ProductShader::StaticForwardPlusIorSpecularShadows, 0, 1}, "StaticForwardPlusIorSpecularShadows", "StaticForward",
         "Passes/Forward/StaticForwardPlusIorSpecularShadows.json", "Passes/Forward/Static.vert",
         "Passes/Forward/FroxelShadowColor.frag"},
        {{ProductShader::StaticForwardPlusIorSpecularPhysicalShadows, 1, 1}, "StaticForwardPlusIorSpecularPhysicalShadows", "StaticForward",
         "Passes/Forward/StaticForwardPlusIorSpecularPhysicalShadows.json", "Passes/Forward/Static.vert",
         "Passes/Forward/FroxelShadowColor.frag"},
        {{ProductShader::StaticForwardPlusIorSpecularIblShadows, 2, 1}, "StaticForwardPlusIorSpecularIblShadows", "StaticForward",
         "Passes/Forward/StaticForwardPlusIorSpecularIblShadows.json", "Passes/Forward/Static.vert",
         "Passes/Forward/FroxelShadowColor.frag"},
        {{ProductShader::StaticForwardClearcoat, 0, 0, 1}, "StaticForwardClearcoat", "StaticForward",
         "Passes/Forward/StaticForwardClearcoat.json", "Passes/Forward/Static.vert",
         "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardClearcoatPhysical, 1, 0, 1}, "StaticForwardClearcoatPhysical", "StaticForward",
         "Passes/Forward/StaticForwardClearcoatPhysical.json", "Passes/Forward/Static.vert",
         "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardClearcoatIbl, 2, 0, 1}, "StaticForwardClearcoatIbl", "StaticForward",
         "Passes/Forward/StaticForwardClearcoatIbl.json", "Passes/Forward/Static.vert",
         "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardClearcoatShadows, 0, 0, 1}, "StaticForwardClearcoatShadows", "StaticForward",
         "Passes/Forward/StaticForwardClearcoatShadows.json", "Passes/Forward/Static.vert",
         "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardClearcoatPhysicalShadows, 1, 0, 1}, "StaticForwardClearcoatPhysicalShadows", "StaticForward",
         "Passes/Forward/StaticForwardClearcoatPhysicalShadows.json", "Passes/Forward/Static.vert",
         "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardClearcoatIblShadows, 2, 0, 1}, "StaticForwardClearcoatIblShadows", "StaticForward",
         "Passes/Forward/StaticForwardClearcoatIblShadows.json", "Passes/Forward/Static.vert",
         "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardPlusClearcoat, 0, 0, 1}, "StaticForwardPlusClearcoat", "StaticForward",
         "Passes/Forward/StaticForwardPlusClearcoat.json", "Passes/Forward/Static.vert",
         "Passes/Forward/FroxelColor.frag"},
        {{ProductShader::StaticForwardPlusClearcoatPhysical, 1, 0, 1}, "StaticForwardPlusClearcoatPhysical", "StaticForward",
         "Passes/Forward/StaticForwardPlusClearcoatPhysical.json", "Passes/Forward/Static.vert",
         "Passes/Forward/FroxelColor.frag"},
        {{ProductShader::StaticForwardPlusClearcoatIbl, 2, 0, 1}, "StaticForwardPlusClearcoatIbl", "StaticForward",
         "Passes/Forward/StaticForwardPlusClearcoatIbl.json", "Passes/Forward/Static.vert",
         "Passes/Forward/FroxelColor.frag"},
        {{ProductShader::StaticForwardPlusClearcoatShadows, 0, 0, 1}, "StaticForwardPlusClearcoatShadows", "StaticForward",
         "Passes/Forward/StaticForwardPlusClearcoatShadows.json", "Passes/Forward/Static.vert",
         "Passes/Forward/FroxelShadowColor.frag"},
        {{ProductShader::StaticForwardPlusClearcoatPhysicalShadows, 1, 0, 1}, "StaticForwardPlusClearcoatPhysicalShadows", "StaticForward",
         "Passes/Forward/StaticForwardPlusClearcoatPhysicalShadows.json", "Passes/Forward/Static.vert",
         "Passes/Forward/FroxelShadowColor.frag"},
        {{ProductShader::StaticForwardPlusClearcoatIblShadows, 2, 0, 1}, "StaticForwardPlusClearcoatIblShadows", "StaticForward",
         "Passes/Forward/StaticForwardPlusClearcoatIblShadows.json", "Passes/Forward/Static.vert",
         "Passes/Forward/FroxelShadowColor.frag"},
        {{ProductShader::StaticForwardSheen, 0, 0, 0, 1},
         "StaticForwardSheen", "StaticForward", "Passes/Forward/StaticForwardSheen.json",
         "Passes/Forward/Static.vert", "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardSheenPhysical, 1, 0, 0, 1},
         "StaticForwardSheenPhysical", "StaticForward", "Passes/Forward/StaticForwardSheenPhysical.json",
         "Passes/Forward/Static.vert", "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardSheenIbl, 2, 0, 0, 1},
         "StaticForwardSheenIbl", "StaticForward", "Passes/Forward/StaticForwardSheenIbl.json",
         "Passes/Forward/Static.vert", "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardSheenShadows, 0, 0, 0, 1},
         "StaticForwardSheenShadows", "StaticForward", "Passes/Forward/StaticForwardSheenShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardSheenPhysicalShadows, 1, 0, 0, 1},
         "StaticForwardSheenPhysicalShadows", "StaticForward", "Passes/Forward/StaticForwardSheenPhysicalShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardSheenIblShadows, 2, 0, 0, 1},
         "StaticForwardSheenIblShadows", "StaticForward", "Passes/Forward/StaticForwardSheenIblShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardPlusSheen, 0, 0, 0, 1},
         "StaticForwardPlusSheen", "StaticForward", "Passes/Forward/StaticForwardPlusSheen.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelColor.frag"},
        {{ProductShader::StaticForwardPlusSheenPhysical, 1, 0, 0, 1},
         "StaticForwardPlusSheenPhysical", "StaticForward", "Passes/Forward/StaticForwardPlusSheenPhysical.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelColor.frag"},
        {{ProductShader::StaticForwardPlusSheenIbl, 2, 0, 0, 1},
         "StaticForwardPlusSheenIbl", "StaticForward", "Passes/Forward/StaticForwardPlusSheenIbl.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelColor.frag"},
        {{ProductShader::StaticForwardPlusSheenShadows, 0, 0, 0, 1},
         "StaticForwardPlusSheenShadows", "StaticForward", "Passes/Forward/StaticForwardPlusSheenShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelShadowColor.frag"},
        {{ProductShader::StaticForwardPlusSheenPhysicalShadows, 1, 0, 0, 1},
         "StaticForwardPlusSheenPhysicalShadows", "StaticForward", "Passes/Forward/StaticForwardPlusSheenPhysicalShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelShadowColor.frag"},
        {{ProductShader::StaticForwardPlusSheenIblShadows, 2, 0, 0, 1},
         "StaticForwardPlusSheenIblShadows", "StaticForward", "Passes/Forward/StaticForwardPlusSheenIblShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelShadowColor.frag"},
        {{ProductShader::StaticForwardSheenClearcoat, 0, 0, 1, 1},
         "StaticForwardSheenClearcoat", "StaticForward", "Passes/Forward/StaticForwardSheenClearcoat.json",
         "Passes/Forward/Static.vert", "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardSheenClearcoatPhysical, 1, 0, 1, 1},
         "StaticForwardSheenClearcoatPhysical", "StaticForward", "Passes/Forward/StaticForwardSheenClearcoatPhysical.json",
         "Passes/Forward/Static.vert", "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardSheenClearcoatIbl, 2, 0, 1, 1},
         "StaticForwardSheenClearcoatIbl", "StaticForward", "Passes/Forward/StaticForwardSheenClearcoatIbl.json",
         "Passes/Forward/Static.vert", "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardSheenClearcoatShadows, 0, 0, 1, 1},
         "StaticForwardSheenClearcoatShadows", "StaticForward", "Passes/Forward/StaticForwardSheenClearcoatShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardSheenClearcoatPhysicalShadows, 1, 0, 1, 1},
         "StaticForwardSheenClearcoatPhysicalShadows", "StaticForward", "Passes/Forward/StaticForwardSheenClearcoatPhysicalShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardSheenClearcoatIblShadows, 2, 0, 1, 1},
         "StaticForwardSheenClearcoatIblShadows", "StaticForward", "Passes/Forward/StaticForwardSheenClearcoatIblShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardPlusSheenClearcoat, 0, 0, 1, 1},
         "StaticForwardPlusSheenClearcoat", "StaticForward", "Passes/Forward/StaticForwardPlusSheenClearcoat.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelColor.frag"},
        {{ProductShader::StaticForwardPlusSheenClearcoatPhysical, 1, 0, 1, 1},
         "StaticForwardPlusSheenClearcoatPhysical", "StaticForward", "Passes/Forward/StaticForwardPlusSheenClearcoatPhysical.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelColor.frag"},
        {{ProductShader::StaticForwardPlusSheenClearcoatIbl, 2, 0, 1, 1},
         "StaticForwardPlusSheenClearcoatIbl", "StaticForward", "Passes/Forward/StaticForwardPlusSheenClearcoatIbl.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelColor.frag"},
        {{ProductShader::StaticForwardPlusSheenClearcoatShadows, 0, 0, 1, 1},
         "StaticForwardPlusSheenClearcoatShadows", "StaticForward", "Passes/Forward/StaticForwardPlusSheenClearcoatShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelShadowColor.frag"},
        {{ProductShader::StaticForwardPlusSheenClearcoatPhysicalShadows, 1, 0, 1, 1},
         "StaticForwardPlusSheenClearcoatPhysicalShadows", "StaticForward", "Passes/Forward/StaticForwardPlusSheenClearcoatPhysicalShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelShadowColor.frag"},
        {{ProductShader::StaticForwardPlusSheenClearcoatIblShadows, 2, 0, 1, 1},
         "StaticForwardPlusSheenClearcoatIblShadows", "StaticForward", "Passes/Forward/StaticForwardPlusSheenClearcoatIblShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelShadowColor.frag"},
        {{ProductShader::StaticForwardAnisotropy, 0, 0, 0, 0, 1},
         "StaticForwardAnisotropy", "StaticForward", "Passes/Forward/StaticForwardAnisotropy.json",
         "Passes/Forward/Static.vert", "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardAnisotropyPhysical, 1, 0, 0, 0, 1},
         "StaticForwardAnisotropyPhysical", "StaticForward", "Passes/Forward/StaticForwardAnisotropyPhysical.json",
         "Passes/Forward/Static.vert", "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardAnisotropyIbl, 2, 0, 0, 0, 1},
         "StaticForwardAnisotropyIbl", "StaticForward", "Passes/Forward/StaticForwardAnisotropyIbl.json",
         "Passes/Forward/Static.vert", "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardAnisotropyShadows, 0, 0, 0, 0, 1},
         "StaticForwardAnisotropyShadows", "StaticForward", "Passes/Forward/StaticForwardAnisotropyShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardAnisotropyPhysicalShadows, 1, 0, 0, 0, 1},
         "StaticForwardAnisotropyPhysicalShadows", "StaticForward", "Passes/Forward/StaticForwardAnisotropyPhysicalShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardAnisotropyIblShadows, 2, 0, 0, 0, 1},
         "StaticForwardAnisotropyIblShadows", "StaticForward", "Passes/Forward/StaticForwardAnisotropyIblShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardPlusAnisotropy, 0, 0, 0, 0, 1},
         "StaticForwardPlusAnisotropy", "StaticForward", "Passes/Forward/StaticForwardPlusAnisotropy.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelColor.frag"},
        {{ProductShader::StaticForwardPlusAnisotropyPhysical, 1, 0, 0, 0, 1},
         "StaticForwardPlusAnisotropyPhysical", "StaticForward", "Passes/Forward/StaticForwardPlusAnisotropyPhysical.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelColor.frag"},
        {{ProductShader::StaticForwardPlusAnisotropyIbl, 2, 0, 0, 0, 1},
         "StaticForwardPlusAnisotropyIbl", "StaticForward", "Passes/Forward/StaticForwardPlusAnisotropyIbl.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelColor.frag"},
        {{ProductShader::StaticForwardPlusAnisotropyShadows, 0, 0, 0, 0, 1},
         "StaticForwardPlusAnisotropyShadows", "StaticForward", "Passes/Forward/StaticForwardPlusAnisotropyShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelShadowColor.frag"},
        {{ProductShader::StaticForwardPlusAnisotropyPhysicalShadows, 1, 0, 0, 0, 1},
         "StaticForwardPlusAnisotropyPhysicalShadows", "StaticForward", "Passes/Forward/StaticForwardPlusAnisotropyPhysicalShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelShadowColor.frag"},
        {{ProductShader::StaticForwardPlusAnisotropyIblShadows, 2, 0, 0, 0, 1},
         "StaticForwardPlusAnisotropyIblShadows", "StaticForward", "Passes/Forward/StaticForwardPlusAnisotropyIblShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelShadowColor.frag"},
        {{ProductShader::StaticForwardIridescence, 0, 0, 0, 0, 0, 1},
         "StaticForwardIridescence", "StaticForward",
         "Passes/Forward/StaticForwardIridescence.json",
         "Passes/Forward/Static.vert", "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardIridescencePhysical, 1, 0, 0, 0, 0, 1},
         "StaticForwardIridescencePhysical", "StaticForward",
         "Passes/Forward/StaticForwardIridescencePhysical.json",
         "Passes/Forward/Static.vert", "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardIridescenceIbl, 2, 0, 0, 0, 0, 1},
         "StaticForwardIridescenceIbl", "StaticForward",
         "Passes/Forward/StaticForwardIridescenceIbl.json",
         "Passes/Forward/Static.vert", "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardIridescenceShadows, 0, 0, 0, 0, 0, 1},
         "StaticForwardIridescenceShadows", "StaticForward",
         "Passes/Forward/StaticForwardIridescenceShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardIridescencePhysicalShadows, 1, 0, 0, 0, 0, 1},
         "StaticForwardIridescencePhysicalShadows", "StaticForward",
         "Passes/Forward/StaticForwardIridescencePhysicalShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardIridescenceIblShadows, 2, 0, 0, 0, 0, 1},
         "StaticForwardIridescenceIblShadows", "StaticForward",
         "Passes/Forward/StaticForwardIridescenceIblShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardPlusIridescence, 0, 0, 0, 0, 0, 1},
         "StaticForwardPlusIridescence", "StaticForward",
         "Passes/Forward/StaticForwardPlusIridescence.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelColor.frag"},
        {{ProductShader::StaticForwardPlusIridescencePhysical, 1, 0, 0, 0, 0, 1},
         "StaticForwardPlusIridescencePhysical", "StaticForward",
         "Passes/Forward/StaticForwardPlusIridescencePhysical.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelColor.frag"},
        {{ProductShader::StaticForwardPlusIridescenceIbl, 2, 0, 0, 0, 0, 1},
         "StaticForwardPlusIridescenceIbl", "StaticForward",
         "Passes/Forward/StaticForwardPlusIridescenceIbl.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelColor.frag"},
        {{ProductShader::StaticForwardPlusIridescenceShadows, 0, 0, 0, 0, 0, 1},
         "StaticForwardPlusIridescenceShadows", "StaticForward",
         "Passes/Forward/StaticForwardPlusIridescenceShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelShadowColor.frag"},
        {{ProductShader::StaticForwardPlusIridescencePhysicalShadows, 1, 0, 0, 0, 0, 1},
         "StaticForwardPlusIridescencePhysicalShadows", "StaticForward",
         "Passes/Forward/StaticForwardPlusIridescencePhysicalShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelShadowColor.frag"},
        {{ProductShader::StaticForwardPlusIridescenceIblShadows, 2, 0, 0, 0, 0, 1},
         "StaticForwardPlusIridescenceIblShadows", "StaticForward",
         "Passes/Forward/StaticForwardPlusIridescenceIblShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelShadowColor.frag"},
        {{ProductShader::StaticForwardIridescenceClearcoat, 0, 0, 1, 0, 0, 1},
         "StaticForwardIridescenceClearcoat", "StaticForward",
         "Passes/Forward/StaticForwardIridescenceClearcoat.json",
         "Passes/Forward/Static.vert", "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardIridescenceClearcoatPhysical, 1, 0, 1, 0, 0, 1},
         "StaticForwardIridescenceClearcoatPhysical", "StaticForward",
         "Passes/Forward/StaticForwardIridescenceClearcoatPhysical.json",
         "Passes/Forward/Static.vert", "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardIridescenceClearcoatIbl, 2, 0, 1, 0, 0, 1},
         "StaticForwardIridescenceClearcoatIbl", "StaticForward",
         "Passes/Forward/StaticForwardIridescenceClearcoatIbl.json",
         "Passes/Forward/Static.vert", "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardIridescenceClearcoatShadows, 0, 0, 1, 0, 0, 1},
         "StaticForwardIridescenceClearcoatShadows", "StaticForward",
         "Passes/Forward/StaticForwardIridescenceClearcoatShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardIridescenceClearcoatPhysicalShadows, 1, 0, 1, 0, 0, 1},
         "StaticForwardIridescenceClearcoatPhysicalShadows", "StaticForward",
         "Passes/Forward/StaticForwardIridescenceClearcoatPhysicalShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardIridescenceClearcoatIblShadows, 2, 0, 1, 0, 0, 1},
         "StaticForwardIridescenceClearcoatIblShadows", "StaticForward",
         "Passes/Forward/StaticForwardIridescenceClearcoatIblShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardPlusIridescenceClearcoat, 0, 0, 1, 0, 0, 1},
         "StaticForwardPlusIridescenceClearcoat", "StaticForward",
         "Passes/Forward/StaticForwardPlusIridescenceClearcoat.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelColor.frag"},
        {{ProductShader::StaticForwardPlusIridescenceClearcoatPhysical, 1, 0, 1, 0, 0, 1},
         "StaticForwardPlusIridescenceClearcoatPhysical", "StaticForward",
         "Passes/Forward/StaticForwardPlusIridescenceClearcoatPhysical.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelColor.frag"},
        {{ProductShader::StaticForwardPlusIridescenceClearcoatIbl, 2, 0, 1, 0, 0, 1},
         "StaticForwardPlusIridescenceClearcoatIbl", "StaticForward",
         "Passes/Forward/StaticForwardPlusIridescenceClearcoatIbl.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelColor.frag"},
        {{ProductShader::StaticForwardPlusIridescenceClearcoatShadows, 0, 0, 1, 0, 0, 1},
         "StaticForwardPlusIridescenceClearcoatShadows", "StaticForward",
         "Passes/Forward/StaticForwardPlusIridescenceClearcoatShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelShadowColor.frag"},
        {{ProductShader::StaticForwardPlusIridescenceClearcoatPhysicalShadows, 1, 0, 1, 0, 0, 1},
         "StaticForwardPlusIridescenceClearcoatPhysicalShadows", "StaticForward",
         "Passes/Forward/StaticForwardPlusIridescenceClearcoatPhysicalShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelShadowColor.frag"},
        {{ProductShader::StaticForwardPlusIridescenceClearcoatIblShadows, 2, 0, 1, 0, 0, 1},
         "StaticForwardPlusIridescenceClearcoatIblShadows", "StaticForward",
         "Passes/Forward/StaticForwardPlusIridescenceClearcoatIblShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/FroxelShadowColor.frag"},
        {{ProductShader::StaticForwardRefractivePhysical, 1, 0, 0, 0, 0, 0, 1},
         "StaticForwardRefractivePhysical", "StaticForward", "Passes/Forward/StaticForwardRefractivePhysical.json",
         "Passes/Forward/Static.vert", "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardRefractiveIbl, 2, 0, 0, 0, 0, 0, 1},
         "StaticForwardRefractiveIbl", "StaticForward", "Passes/Forward/StaticForwardRefractiveIbl.json",
         "Passes/Forward/Static.vert", "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardRefractivePhysicalShadows, 1, 0, 0, 0, 0, 0, 1},
         "StaticForwardRefractivePhysicalShadows", "StaticForward", "Passes/Forward/StaticForwardRefractivePhysicalShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardRefractiveIblShadows, 2, 0, 0, 0, 0, 0, 1},
         "StaticForwardRefractiveIblShadows", "StaticForward", "Passes/Forward/StaticForwardRefractiveIblShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardVolumePhysical, 1, 0, 0, 0, 0, 0, 1, 1},
         "StaticForwardVolumePhysical", "StaticForward", "Passes/Forward/StaticForwardVolumePhysical.json",
         "Passes/Forward/Static.vert", "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardVolumeIbl, 2, 0, 0, 0, 0, 0, 1, 1},
         "StaticForwardVolumeIbl", "StaticForward", "Passes/Forward/StaticForwardVolumeIbl.json",
         "Passes/Forward/Static.vert", "Passes/Forward/Color.frag"},
        {{ProductShader::StaticForwardVolumePhysicalShadows, 1, 0, 0, 0, 0, 0, 1, 1},
         "StaticForwardVolumePhysicalShadows", "StaticForward", "Passes/Forward/StaticForwardVolumePhysicalShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardVolumeIblShadows, 2, 0, 0, 0, 0, 0, 1, 1},
         "StaticForwardVolumeIblShadows", "StaticForward", "Passes/Forward/StaticForwardVolumeIblShadows.json",
         "Passes/Forward/Static.vert", "Passes/Forward/ShadowColor.frag"},
        {{ProductShader::StaticForwardSurface}, "StaticForwardSurface", "StaticForward",
         "Passes/Forward/StaticForwardSurface.json", "Passes/Forward/Static.vert", "Passes/Forward/Surface.frag"},
        {{ProductShader::StaticForwardSurfaceEligibility}, "StaticForwardSurfaceEligibility", "StaticForward",
         "Passes/Forward/StaticForwardSurfaceEligibility.json", "Passes/Forward/Static.vert", "Passes/Forward/SurfaceEligibility.frag"},
        {{.role = ProductShader::StaticForwardSurfaceAnisotropy, .anisotropy = 1}, "StaticForwardSurfaceAnisotropy", "StaticForward",
         "Passes/Forward/StaticForwardSurfaceAnisotropy.json", "Passes/Forward/Static.vert", "Passes/Forward/SurfaceEligibility.frag"},
        {{ProductShader::StaticSurfaceAuxEligibility}, "StaticSurfaceAuxEligibility", "StaticForward",
         "Passes/GBuffer/StaticSurfaceAuxEligibility.json", "Passes/Forward/Static.vert", "Passes/GBuffer/SurfaceAuxEligibility.frag"},
        {{.role = ProductShader::StaticSurfaceAuxAnisotropy, .anisotropy = 1}, "StaticSurfaceAuxAnisotropy", "StaticForward",
         "Passes/GBuffer/StaticSurfaceAuxAnisotropy.json", "Passes/Forward/Static.vert", "Passes/GBuffer/SurfaceAuxEligibility.frag"},
        {{ProductShader::ScreenDepthBase}, "ScreenDepthBase", "ScreenSpace",
         "Passes/ScreenSpace/ScreenDepthBase.json", "Passes/Forward/Display.vert", "Passes/ScreenSpace/DepthBase.frag"},
        {{ProductShader::ScreenDepthBaseGBuffer}, "ScreenDepthBaseGBuffer", "ScreenSpace",
         "Passes/ScreenSpace/ScreenDepthBaseGBuffer.json", "Passes/Forward/Display.vert", "Passes/ScreenSpace/DepthBaseGBuffer.frag"},
        {{ProductShader::ScreenDepthReduce}, "ScreenDepthReduce", "ScreenSpace",
         "Passes/ScreenSpace/ScreenDepthReduce.json", "Passes/Forward/Display.vert", "Passes/ScreenSpace/DepthReduce.frag"},
        {{ProductShader::ScreenDepthMipPreview}, "ScreenDepthMipPreview", "ScreenSpace",
         "Passes/ScreenSpace/ScreenDepthMipPreview.json", "Passes/Forward/Display.vert", "Passes/ScreenSpace/DepthMipPreview.frag"},
        {{ProductShader::ScreenSurfacePreview}, "ScreenSurfacePreview", "ScreenSpace",
         "Passes/ScreenSpace/ScreenSurfacePreview.json", "Passes/Forward/Display.vert", "Passes/ScreenSpace/SurfacePreview.frag"},
        {{ProductShader::ScreenAmbientOcclusion}, "ScreenAmbientOcclusion", "ScreenSpace",
         "Passes/ScreenSpace/ScreenAmbientOcclusion.json", "Passes/Forward/Display.vert", "Passes/ScreenSpace/AmbientOcclusion.frag"},
        {{ProductShader::ScreenAmbientOcclusionFilter}, "ScreenAmbientOcclusionFilter", "ScreenSpace",
         "Passes/ScreenSpace/ScreenAmbientOcclusionFilter.json", "Passes/Forward/Display.vert", "Passes/ScreenSpace/AmbientOcclusionFilter.frag"},
        {{ProductShader::ScreenAmbientOcclusionPreview}, "ScreenAmbientOcclusionPreview", "ScreenSpace",
         "Passes/ScreenSpace/ScreenAmbientOcclusionPreview.json", "Passes/Forward/Display.vert", "Passes/ScreenSpace/AmbientOcclusionPreview.frag"},
        {{ProductShader::ScreenContactShadow}, "ScreenContactShadow", "ScreenSpace", "Passes/ScreenSpace/ScreenContactShadow.json",
         "Passes/Forward/Display.vert", "Passes/ScreenSpace/ContactShadow.frag"},
        {{ProductShader::ScreenReflectionTrace}, "ScreenReflectionTrace", "ScreenSpace",
         "Passes/ScreenSpace/ScreenReflectionTrace.json", "Passes/Forward/Display.vert", "Passes/ScreenSpace/ReflectionTrace.frag"},
        {{ProductShader::ScreenReflectionTraceGBuffer}, "ScreenReflectionTraceGBuffer", "ScreenSpace",
         "Passes/ScreenSpace/ScreenReflectionTraceGBuffer.json", "Passes/Forward/Display.vert", "Passes/ScreenSpace/ReflectionTraceGBuffer.frag"},
        {{ProductShader::ScreenReflectionGaussian}, "ScreenReflectionGaussian", "ScreenSpace",
         "Passes/ScreenSpace/ScreenReflectionGaussian.json", "Passes/Forward/Display.vert", "Passes/ScreenSpace/ReflectionGaussian.frag"},
        {{ProductShader::HeightFog}, "HeightFog", "HeightFog",
         "PostProcess/HeightFog.json", "Passes/Forward/Display.vert", "PostProcess/HeightFog.frag"},
        {{.role = ProductShader::TaaPrime}, "TaaPrime", "Taa",
         "PostProcess/TaaPrime.json", "Passes/Forward/Display.vert", "PostProcess/Taa.frag"},
        {{.role = ProductShader::TaaPrimeReactive, .taaMarker = 1}, "TaaPrimeReactive", "Taa",
         "PostProcess/TaaPrime.json", "Passes/Forward/Display.vert", "PostProcess/Taa.frag"},
        {{.role = ProductShader::TaaResolve, .taaHistory = 1}, "TaaResolve", "Taa",
         "PostProcess/TaaPrime.json", "Passes/Forward/Display.vert", "PostProcess/Taa.frag"},
        {{.role = ProductShader::TaaResolveReactive, .taaMarker = 1, .taaHistory = 1},
         "TaaResolveReactive", "Taa", "PostProcess/TaaPrime.json", "Passes/Forward/Display.vert", "PostProcess/Taa.frag"},
        {{ProductShader::DepthOfFieldCoc}, "DepthOfFieldCoc", "DepthOfField",
         "PostProcess/DepthOfFieldCoc.json", "Passes/Forward/Display.vert", "PostProcess/DepthOfFieldCoc.frag"},
        {{ProductShader::DepthOfFieldLayers}, "DepthOfFieldLayers", "DepthOfField",
         "PostProcess/DepthOfFieldLayers.json", "Passes/Forward/Display.vert", "PostProcess/DepthOfFieldLayers.frag"},
        {{ProductShader::DepthOfFieldTiles}, "DepthOfFieldTiles", "DepthOfField",
         "PostProcess/DepthOfFieldTiles.json", "Passes/Forward/Display.vert", "PostProcess/DepthOfFieldTiles.frag"},
        {{ProductShader::DepthOfFieldDilate}, "DepthOfFieldDilate", "DepthOfField",
         "PostProcess/DepthOfFieldDilate.json", "Passes/Forward/Display.vert", "PostProcess/DepthOfFieldDilate.frag"},
        {{ProductShader::DepthOfFieldGather}, "DepthOfFieldGather", "DepthOfField",
         "PostProcess/DepthOfFieldGather.json", "Passes/Forward/Display.vert", "PostProcess/DepthOfFieldGather.frag"},
        {{ProductShader::DepthOfFieldComposite}, "DepthOfFieldComposite", "DepthOfField",
         "PostProcess/DepthOfFieldComposite.json", "Passes/Forward/Display.vert", "PostProcess/DepthOfFieldComposite.frag"},
        {{ProductShader::BloomPrefilter}, "BloomPrefilter", "Bloom",
         "PostProcess/BloomPrefilter.json", "Passes/Forward/Display.vert", "PostProcess/BloomPrefilter.frag"},
        {{ProductShader::BloomDownsample}, "BloomDownsample", "Bloom",
         "PostProcess/BloomDownsample.json", "Passes/Forward/Display.vert", "PostProcess/BloomDownsample.frag"},
        {{ProductShader::BloomUpsample}, "BloomUpsample", "Bloom",
         "PostProcess/BloomUpsample.json", "Passes/Forward/Display.vert", "PostProcess/BloomUpsample.frag"},
        {{ProductShader::BloomComposite}, "BloomComposite", "Bloom",
         "PostProcess/BloomComposite.json", "Passes/Forward/Display.vert", "PostProcess/BloomComposite.frag"},
    }};

    static constexpr auto Programs = []
    {
        std::array<ProductProgram, ProductShaderCount> programs{};
        std::ranges::copy(BasePrograms, programs.begin());
        // 透明标记仅改变片元第二输出. 按白名单沿用源程序, 材质结构和作用域.
#define PHYSARA_TAA_MARKED(Name)                                                             \
        {                                                                                   \
            auto program = BasePrograms[std::size_t(ProductShader::Name)];                    \
            program.key.role = ProductShader::Name##TaaMarker;                               \
            program.key.taaMarker = 1;                                                       \
            program.name = #Name "TaaMarker";                                                \
            programs[std::size_t(program.key.role)] = program;                               \
        }
#include "TaaMarkerPrograms.inc"
#undef PHYSARA_TAA_MARKED
        // AO 只改变屏幕输入与间接光采样. 原配方继续拥有源入口和材质结构值.
#define PHYSARA_AO_COLOR(Name, Pass)                                                           \
        {                                                                                     \
            auto program = BasePrograms[std::size_t(ProductShader::Name)];                      \
            program.key.role = ProductShader::Name##Ao;                                       \
            program.key.ambientOcclusion = 1;                                                  \
            program.name = #Name "Ao";                                                         \
            programs[std::size_t(program.key.role)] = program;                                 \
        }
#include "AmbientOcclusionPrograms.inc"
#undef PHYSARA_AO_COLOR
        // 共用 AO 的接触角色从上面刚生成的 AO 项复制, 保留间接光结构位及原材质入口.
        const auto addContact = [&](ProductShader role, ProductShader base, std::string_view name)
        {
            auto program = programs[std::size_t(base)];
            program.key.role = role;
            program.key.contactShadow = 1;
            program.name = name;
            programs[std::size_t(role)] = program;
        };
#define PHYSARA_CONTACT_COLOR(Name, Pass) \
        addContact(ProductShader::Name##Contact, ProductShader::Name, #Name "Contact");
#define PHYSARA_CONTACT_COLOR_AO(Name, Pass) \
        PHYSARA_CONTACT_COLOR(Name, Pass) \
        addContact(ProductShader::Name##AoContact, ProductShader::Name##Ao, #Name "AoContact");
#include "ContactShadowPrograms.inc"
#undef PHYSARA_CONTACT_COLOR_AO
#undef PHYSARA_CONTACT_COLOR
        // 从已经登记的颜色角色复制完整配方, 保留其材质, Froxel, AO 和接触位.
        const auto addReflection = [&](ProductShader role, ProductShader base, std::string_view name)
        {
            auto program = programs[std::size_t(base)];
            program.key.role = role;
            program.key.screenReflection = 1;
            program.name = name;
            programs[std::size_t(role)] = program;
        };
#define PHYSARA_REFLECTION_COLOR(Name) addReflection(ProductShader::Name##Ssr, ProductShader::Name, #Name "Ssr");
#include "ReflectionPrograms.inc"
#undef PHYSARA_REFLECTION_COLOR
        return programs;
    }();

    // 名称查找和按枚举索引须落在同一项, 重名或错位在构建目录时就会报错.
    static_assert([]
    {
        std::array<std::string_view, ProductShaderCount> names;
        for (std::size_t index = 0; index < Programs.size(); ++index)
        {
            if (static_cast<std::size_t>(Programs[index].key.role) != index)
            {
                return false;
            }
            names[index] = Programs[index].name;
        }
        std::ranges::sort(names);
        return std::ranges::adjacent_find(names) == names.end();
    }());

    std::span<const ProductProgram, ProductShaderCount> ProductPrograms() noexcept
    {
        return Programs;
    }

    const ProductProgram *FindProductProgram(ProductShader role) noexcept
    {
        const auto index = static_cast<std::size_t>(role);
        return index < Programs.size() ? &Programs[index] : nullptr;
    }

    const ProductProgram *FindProductProgram(std::string_view name) noexcept
    {
        const auto found = std::ranges::find(Programs, name, &ProductProgram::name);
        return found == Programs.end() ? nullptr : &*found;
    }

    // 结构值为 uint32_t, 固定缓冲可容纳全部十进制位. 错误路径无需分配.
    static void AppendValue(Core::BoundedText &description, std::uint32_t value) noexcept
    {
        std::array<char, 10> digits;
        const auto result = std::to_chars(digits.data(), digits.data() + digits.size(), value);
        description.Append({digits.data(), static_cast<std::size_t>(result.ptr - digits.data())});
    }

    Result<VariantKey> ResolveVariant(std::string_view name, std::span<const VariantField> fields) noexcept
    {
        const auto *program = FindProductProgram(name);
        if (!program)
        {
            return MakeFailure(ErrorCode::UnsupportedProfile, "Unknown product Shader role.");
        }
        VariantKey key{program->key.role};
        constexpr std::array members{
            std::pair{PhysicalLightingField, &VariantKey::physicalLighting},
            std::pair{AmbientOcclusionField, &VariantKey::ambientOcclusion},
            std::pair{ContactShadowField, &VariantKey::contactShadow},
            std::pair{ReflectionField, &VariantKey::screenReflection},
            std::pair{TaaMarkerField, &VariantKey::taaMarker},
            std::pair{TaaHistoryField, &VariantKey::taaHistory},
            std::pair{IorSpecularField, &VariantKey::iorSpecular},
            std::pair{ClearcoatField, &VariantKey::clearcoat},
            std::pair{SheenField, &VariantKey::sheen}, std::pair{AnisotropyField, &VariantKey::anisotropy},
            std::pair{IridescenceField, &VariantKey::iridescence},
            std::pair{TransmissionField, &VariantKey::transmission}, std::pair{VolumeField, &VariantKey::volume}};
        for (const auto &field : fields)
        {
            const auto found = std::ranges::find_if(members, [&](const auto &entry) { return entry.first == field.name; });
            const auto member = found == members.end() ? nullptr : found->second;
            if (!member || key.*member != 0 || field.value != program->key.*member || field.value == 0)
            {
                Core::BoundedText reason("/program/defines: ");
                reason.Append(field.name);
                reason.Append("=");
                AppendValue(reason, field.value);
                if (member && key.*member != 0)
                {
                    reason.Append(" duplicates this field in the product variant.");
                }
                else
                {
                    reason.Append(" is not allowed for ");
                    reason.Append(program->name);
                    if (member && program->key.*member != 0)
                    {
                        reason.Append(". The approved combination requires ");
                        reason.Append(found->first);
                        reason.Append("=");
                        AppendValue(reason, program->key.*member);
                        reason.Append(".");
                    }
                    else
                    {
                        reason.Append(". This field is outside the role's declared variant.");
                    }
                }
                return MakeFailure(ErrorCode::UnsupportedProfile, reason.View());
            }
            key.*member = field.value;
        }
        for (const auto &[fieldName, member] : members)
        {
            if (key.*member != program->key.*member)
            {
                Core::BoundedText reason("/program/defines: missing required ");
                reason.Append(fieldName);
                reason.Append(" field.");
                return MakeFailure(ErrorCode::UnsupportedProfile, reason.View());
            }
        }
        return key;
    }
}
