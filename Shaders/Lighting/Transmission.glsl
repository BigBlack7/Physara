// 以 D13-T02 的透明前辐亮度和同代照明环境求薄壁间接透射.
// 两个界面采用同点平均方向, 角度扩散用背景 mip 和环境预滤波近似.
vec3 EvaluateThinIndirect(PixelParams pixel, vec3 viewDirection, LightingDfgTerms terms)
{
    if (pixel.transmission == 0.0)
    {
        return vec3(0.0);
    }

    // CPU 从创建背景的同一矩形派生 mip 范围, 这里沿 GraphicsBaselineV1 只做显式 LOD 取样.
    vec2 position = gl_FragCoord.xy - vec2(perView.refractionRect.xy);
    vec2 extent = vec2(perView.refractionRect.zw);
    float screenWeight = 0.0;
    vec3 screenRadiance = vec3(0.0);
    if (all(greaterThanEqual(position, vec2(0.0))) && all(lessThan(position, extent)))
    {
        float lod = pixel.transmissionRoughness * float(perView.refractionMaxMip);
        // 三线性过滤可能读相邻两级. 取较粗一级的实际整数尺寸, 将半个 texel 换回源矩形的像素单位.
        uvec2 coarse = max(uvec2(1), perView.refractionRect.zw >> uint(ceil(lod)));
        vec2 halfTexel = 0.5 * extent / vec2(coarse);
        vec2 edge = min(position, extent - position) / halfTexel;
        screenWeight = clamp(min(edge.x, edge.y), 0.0, 1.0);
        screenRadiance = textureLod(sampler2D(refractionBackground, refractionSampler), position / extent, lod).rgb;
    }
    vec3 budget = pixel.baseColor * terms.indirectDiffuseBudget * (pixel.transmission * (1.0 - pixel.metallic));
    // 屏幕输入已乘当前曝光. 环境仅承担实际边缘 footprint 缺失的份额.
    vec3 transmitted = screenRadiance * (budget * screenWeight);
#if PHYSARA_PHYSICAL_LIGHTING == 2
    if (screenWeight < 1.0)
    {
        vec3 direction = environment.environmentFromWorld * (-viewDirection);
        vec3 radiance = textureLod(samplerCube(reflectionImage, environmentSampler), direction,
                                   EnvironmentLod(pixel.transmissionRoughness)).rgb;
        transmitted += ScaleEnvironmentLight(radiance, budget * (1.0 - screenWeight),
            environment.radianceMantissa, ivec3(environment.radianceExponent));
    }
#endif
    return transmitted;
}
