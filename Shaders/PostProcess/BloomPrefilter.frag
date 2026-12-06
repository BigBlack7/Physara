#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#include <Interface/Fragment.glsl>
#include <Source/Lighting/WorkingLight.glsl>
#include <Source/PostProcess/BloomCommon.glsl>

// 提取先于降采样. 单个亮点仍用自己的曝光亮度准入, 相邻暗像素仅影响面积平均.
vec3 BloomHighlight(ivec2 pixel)
{
    vec3 color = max(BloomFiniteRgb(texelFetch(sourceColor, pixel, 0).rgb), vec3(0.0));
    float luma = min(dot(color, vec3(0.2126, 0.7152, 0.0722)), MaxWorkingLight);
    float threshold = bloomControls.threshold;
    return luma > threshold ? color * ((luma - threshold) / luma) : vec3(0.0);
}

void main()
{
    ivec2 start = 2 * ivec2(gl_FragCoord.xy);
    ivec2 end = min(start + ivec2(2), BloomRectSize());
    ivec2 origin = ivec2(bloomControls.renderRect.xy);
    vec3 color = vec3(0.0);
    for (int y = start.y; y < end.y; ++y)
    {
        for (int x = start.x; x < end.x; ++x)
        {
            color += BloomHighlight(origin + ivec2(x, y));
        }
    }
    ivec2 size = end - start;
    outColor = vec4(color / float(size.x * size.y), 0.0);
}
