#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#include <Interface/Fragment.glsl>
#include <Source/ScreenSpace/DepthHierarchy.glsl>

void main()
{
    ivec2 target = ivec2(gl_FragCoord.xy);
    ivec2 sourceExtent = ivec2(screenControls.extent.xy);
    ivec2 targetExtent = max(ivec2(1), sourceExtent / 2);
    ivec2 begin = 2 * target;
    // 每轴末格收进奇数尾边. 已缩到 1 的轴取唯一源格, 保持窄图中的覆盖.
    ivec2 end = mix(begin + 2, sourceExtent, equal(target, targetExtent - 1));
    ivec2 extent = end - begin;
    ivec2 offset = min(target & 1, extent - 1);
    int start = offset.y * extent.x + offset.x;
    int count = extent.x * extent.y;
    float depth = NoHierarchyDepth;
    // 旋转首样点, 循环寻找实际覆盖. 边缘最多包含 3x3 个前级格.
    for (int i = 0; i < count; ++i)
    {
        int cell = (start + i) % count;
        float sampleDepth = texelFetch(screenDepth, begin + ivec2(cell % extent.x, cell / extent.x), 0).r;
        if (HasHierarchyDepth(sampleDepth))
        {
            depth = sampleDepth;
            break;
        }
    }
    outColor = vec4(depth);
}
