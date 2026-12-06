#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#include <Interface/Fragment.glsl>
#include <Source/PostProcess/BloomCommon.glsl>

// 将粗层重建到当前细层的实际格心. 两路权重之和恒为 1, 增加尺度不提高均匀亮区的增益.
void main()
{
    ivec2 pixel = ivec2(gl_FragCoord.xy);
    ivec2 extent = BloomRectSize();
    int step = int(bloomControls.levelStep);
    vec2 center = vec2(BloomCenter(pixel.x, step / 2, extent.x), BloomCenter(pixel.y, step / 2, extent.y));
    vec3 bloom = BloomReconstruct(center, step);
    outColor = vec4(mix(texelFetch(sourceColor, pixel, 0).rgb, bloom, 0.5), 0.0);
}
