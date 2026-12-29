#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#include <Interface/Fragment.glsl>
#include <Source/Passes/SurfacePreview/Gray.glsl>
#include <Source/ScreenSpace/DepthHierarchy.glsl>

// 按原栅格的局部像素找到代表格. SRV 只暴露选定 mip, 所以 texelFetch 的级号固定为 0.
// 空格保留附件的灰色清除值, 有覆盖的远面写出黑色.
void main()
{
    ivec2 localPixel = ivec2(gl_FragCoord.xy) - ivec2(screenPreview.rectMode.xy);
    ivec2 pixel = HierarchyPixel(localPixel, int(screenPreview.rectMode.z), ivec2(screenPreview.extent.xy));
    float depth = texelFetch(screenDepth, pixel, 0).r;
    if (!HasHierarchyDepth(depth))
    {
        discard;
    }
    outColor = vec4(vec3(PreviewGray(depth, screenPreview.observation)), 1.0);
}
