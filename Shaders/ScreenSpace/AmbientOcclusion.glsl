#ifndef PHYSARA_AMBIENT_OCCLUSION_GLSL
#define PHYSARA_AMBIENT_OCCLUSION_GLSL

#include <Source/Material/OctNormal.glsl>
#include <Source/ScreenSpace/DepthHierarchy.glsl>
#include <Source/ScreenSpace/Reconstruction.glsl>

// pixel 位于有效矩形的局部全分辨率栅格. position 和 normal 均在本次采样相机的观察空间.
struct AoSurface
{
    ivec2 pixel;
    vec3 position;
    vec3 normal;
};

// 层级基础级已从透明前的显式覆盖生成. raw zero 保有其原本含义.
bool ReconstructAoPixel(ivec2 pixel, float depth, out vec3 position)
{
    return HasHierarchyDepth(depth) && TryScreenViewPosition(aoControls.viewFromRenderClip *
        ScreenSampleClip(pixel, depth, uvec4(0, 0, aoControls.renderRect.zw)), position);
}

// 深度层级已经移到局部原点, 原始表面仍在画布上. 仅访问法线时加回矩形偏移.
vec3 AoNormal(ivec2 pixel)
{
    vec2 oct = texelFetch(screenSurface, pixel + ivec2(aoControls.renderRect.xy), 0).xy;
    return normalize(aoControls.viewBasis * DecodeCoreNormal(oct));
}

// 半分辨率的每个格保留一个真实前景像素. 上采样重用同一选择以取得原始 AO 的引导面.
bool SelectAoSurface(ivec2 cell, out AoSurface guide)
{
    int stride = int(aoControls.profile.x);
    ivec2 begin = cell * stride;
    ivec2 end = min(begin + stride, ivec2(aoControls.renderRect.zw));
    float bestDepth = NoHierarchyDepth;
    for (int y = begin.y; y < end.y; ++y)
    {
        for (int x = begin.x; x < end.x; ++x)
        {
            ivec2 pixel = ivec2(x, y);
            float depth = texelFetch(screenDepth, pixel, 0).r;
            vec3 position;
            if (depth > bestDepth && ReconstructAoPixel(pixel, depth, position))
            {
                bestDepth = depth;
                guide.pixel = pixel;
                guide.position = position;
            }
        }
    }
    if (!HasHierarchyDepth(bestDepth))
    {
        return false;
    }
    guide.normal = AoNormal(guide.pixel);
    return true;
}

#endif
