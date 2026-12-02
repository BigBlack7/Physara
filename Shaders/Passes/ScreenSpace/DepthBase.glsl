#include <Interface/Fragment.glsl>
#include <Source/ScreenSpace/DepthHierarchy.glsl>

// 层级从有效矩形的内部开始计数. 有覆盖的零深度原样复制, 无覆盖格使用独立哨兵.
void main()
{
    ivec2 source = ivec2(gl_FragCoord.xy) + ivec2(screenControls.rectMode.xy);
#ifdef PHYSARA_GBUFFER_COVERAGE
    bool covered = texelFetch(screenFlags, source, 0).r != 0u;
#else
    bool covered = texelFetch(screenSurface, source, 0).a != 0.0;
#endif
    outColor = vec4(covered ? texelFetch(screenDepth, source, 0).r : NoHierarchyDepth);
}
