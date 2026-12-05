#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#include <Interface/Fragment.glsl>
#include "DepthOfFieldCommon.glsl"

void main()
{
    // 在渲染栅格两轴分别覆盖最大半径及重建邻域. 半分辨率的边缘和部分格共预留两格.
    ivec2 reach = ivec2(ceil((0.5 * dofControls.maxRadius + 2.0) / float(DofTileSize)));
    ivec2 pixel = ivec2(gl_FragCoord.xy);
    ivec2 first = max(ivec2(0), pixel - reach);
    ivec2 last = min(DofTileExtent() - 1, pixel + reach);
    vec2 radius = vec2(0.0);
    for (int y = first.y; y <= last.y; ++y)
    {
        for (int x = first.x; x <= last.x; ++x)
        {
            radius = max(radius, texelFetch(tileRanges, ivec2(x, y), 0).xy);
        }
    }
    outColor = vec4(radius, 0.0, 0.0);
}
