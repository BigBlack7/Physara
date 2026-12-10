#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#include <Interface/Fragment.glsl>
#include <Source/Passes/SurfacePreview/TypedPreview.glsl>

#include <Source/PostProcess/TaaValidity.glsl>

// 在同一整数 texel 分别读取 raw 覆盖, raw 反应性和稳定色可靠位. 按位展开到 RGB, 零标记为黑色.
void main()
{
    uint bits = texelFetch(typedValidity, PreviewSourcePixel(), 0).r;
    outColor = vec4(vec3((bits & RawCoverage) != 0u, (bits & RawReactive) != 0u,
                         (bits & StableReliable) != 0u), 1.0);
}
