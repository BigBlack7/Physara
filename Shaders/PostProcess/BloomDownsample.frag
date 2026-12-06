#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#include <Interface/Fragment.glsl>
#include <Source/PostProcess/BloomCommon.glsl>

// 细层 texel 是其代表面积的平均值. 依实际面积合并, 奇数边缘的小格只承担自己的源像素.
void main()
{
    ivec2 extent = BloomRectSize();
    int step = int(bloomControls.levelStep);
    ivec2 start = 2 * ivec2(gl_FragCoord.xy);
    ivec2 end = min(start + ivec2(2), BloomLevelSize(step));
    vec3 sum = vec3(0.0);
    int area = 0;
    for (int y = start.y; y < end.y; ++y)
    {
        for (int x = start.x; x < end.x; ++x)
        {
            ivec2 pixel = ivec2(x, y);
            ivec2 support = min(ivec2(step), extent - pixel * step);
            int weight = support.x * support.y;
            sum += texelFetch(sourceColor, pixel, 0).rgb * float(weight);
            area += weight;
        }
    }
    outColor = vec4(sum / float(area), 0.0);
}
