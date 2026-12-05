#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#include <Interface/Fragment.glsl>
#include "DepthOfFieldCommon.glsl"

void main()
{
    // 近远两个上界分别用来裁剪后续 gather. 最右和最下的 tile 可能只有部分 texel.
    ivec2 first = ivec2(gl_FragCoord.xy) * int(DofTileSize);
    ivec2 end = min(first + ivec2(DofTileSize), DofHalfExtent());
    vec2 radius = vec2(0.0);
    for (int y = first.y; y < end.y; ++y)
    {
        for (int x = first.x; x < end.x; ++x)
        {
            radius = max(radius, texelFetch(layerData, ivec2(x, y), 0).xy);
        }
    }
    outColor = vec4(radius, 0.0, 0.0);
}
