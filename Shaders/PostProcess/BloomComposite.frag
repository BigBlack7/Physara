#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#include <Interface/Fragment.glsl>
#include <Source/Lighting/WorkingLight.glsl>
#include <Source/PostProcess/BloomCommon.glsl>

// 在显示变换前把光晕加到同一预曝光 HDR. 矩形外和所有 alpha 直接继承本次输入.
void main()
{
    ivec2 pixel = ivec2(gl_FragCoord.xy);
    ivec2 local = pixel - ivec2(bloomControls.renderRect.xy);
    vec4 inputColor = texelFetch(sourceColor, pixel, 0);
    if (any(lessThan(local, ivec2(0))) || any(greaterThanEqual(local, BloomRectSize())))
    {
        outColor = inputColor;
        return;
    }
    vec3 bloom = BloomReconstruct(vec2(local) + 0.5, int(bloomControls.levelStep));
    vec3 hdr = BloomFiniteRgb(inputColor.rgb) + bloomControls.intensity * bloom;
    outColor = vec4(clamp(hdr, -MaxWorkingLight, MaxWorkingLight), inputColor.a);
}
