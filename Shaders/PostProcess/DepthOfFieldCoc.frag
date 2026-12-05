#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#include <Interface/Fragment.glsl>
#include "DepthOfFieldCommon.glsl"

void main()
{
    // CoC 在有效矩形的局部栅格生产. 用实际采样画布上的同址覆盖和 D32 解释焦距关系.
    ivec2 samplePixel = DofSamplePixel(ivec2(gl_FragCoord.xy));
    if (texelFetch(coverageHdr, samplePixel, 0).a <= 0.5)
    {
        outColor = vec4(dofControls.skyRadius, DofBackground, 0.0, 0.0);
        return;
    }
    float raw = texelFetch(sourceDepth, samplePixel, 0).r;
    if (!(raw >= 0.0 && raw <= 1.0))
    {
        outColor = vec4(0.0, 1.0, 0.0, 0.0);
        return;
    }
    // 有几何覆盖时, 有限投影的 raw 0 能解释为远面. 无限投影的同值缺少有限视深.
    if (raw == 0.0 && dofControls.finiteFar == 0u)
    {
        outColor = vec4(0.0, raw, 0.0, 0.0);
        return;
    }
    outColor = vec4(DofRadiusAtDepth(raw), raw, 0.0, 0.0);
}
