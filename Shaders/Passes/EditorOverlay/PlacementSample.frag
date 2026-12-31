#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#include <Interface/Fragment.glsl>

// 与透明后代表深度配对的几何覆盖区分天空和有限远面. 两者的 Reverse-Z 都可能为零.
// 0xffffffff 表示无覆盖, 0xfffffffe 表示非法输入. 其它值由主机复核深度范围.
void main()
{
    ivec2 pixel = ivec2(controls.pixel.xy);
    float coverage = texelFetch(sceneColor, pixel, 0).a;
    float z = texelFetch(sceneDepth, pixel, 0).r;
    outSample = coverage == 0.0 ? 0xffffffffu :
        (coverage == 1.0 && z >= 0.0 && z <= 1.0 ? floatBitsToUint(z) : 0xfffffffeu);
}
