#ifdef PHYSARA_VOLUME
// 返回背景矩形内的连续像素坐标, 负坐标交给环境退路. D32 取样另加矩形偏移以寻址原画布.
vec2 ProjectVolumeExit(LightingSurface surface, VolumePath volume, vec2 extent)
{
    LightingPosition origin = LightingPosition(perView.originHigh, perView.originLow, perView.originResidual);
    vec3 relative = -LightingDelta(origin, VolumeExit(surface, volume), 1.0);
    mat4 projection = perView.clipFromOrigin;
    vec4 clip = projection * vec4(relative, 1.0);
    if (!(clip.w > 0.0) || any(isinf(clip)) || any(isnan(clip)))
    {
        return vec2(-1.0);
    }
    // 按 z/w 行各加数的大小约束矩阵窄化与乘加误差. 远端 z 接近零时仍需保留抵消前的尺度.
    const float rounding = 8.0 / 8388608.0;
    vec2 error = rounding * abs(projection[0].zw * relative.x) + rounding * abs(projection[1].zw * relative.y) +
                 rounding * abs(projection[2].zw * relative.z) + rounding * abs(projection[3].zw);
    if (clip.z < -error.x || clip.z - clip.w > error.x + error.y)
    {
        return vec2(-1.0);
    }
    vec3 ndc = clip.xyz / clip.w;
    ndc.z = clamp(ndc.z, 0.0, 1.0);
    vec2 position = (ndc.xy * vec2(0.5, -0.5) + 0.5) * extent;
    if (!all(greaterThanEqual(position, vec2(0.0))) || !all(lessThan(position, extent)))
    {
        return vec2(-1.0);
    }
    float opaqueDepth = texelFetch(volumeOpaqueDepth, ivec2(perView.refractionRect.xy) + ivec2(position), 0).r;
    // 此处比较已经投影的两个 Reverse-Z 深度. 这一步的相对容差独立于上面的齐次裁剪误差.
    float tolerance = rounding * max(opaqueDepth, ndc.z);
    return opaqueDepth - ndc.z > tolerance ? vec2(-1.0) : position;
}
#endif

// 同点薄壁和估计出口体积使用同一背景 mip 与环境预滤波. 环境只替换缺少的屏幕辐亮度.
vec3 EvaluateIndirectTransmission(PixelParams pixel, vec3 viewDirection, LightingDfgTerms terms
#ifdef PHYSARA_VOLUME
                                  , LightingSurface surface, VolumePath volume
#endif
                                  )
{
    if (pixel.transmission == 0.0)
    {
        return vec3(0.0);
    }

    // CPU 从创建背景的同一矩形派生 mip 范围, 这里沿 GraphicsBaselineV1 只做显式 LOD 取样.
    vec2 position = gl_FragCoord.xy - vec2(perView.refractionRect.xy);
    vec2 extent = vec2(perView.refractionRect.zw);
#ifdef PHYSARA_VOLUME
    if (volume.hasPath)
    {
        position = ProjectVolumeExit(surface, volume, extent);
    }
#endif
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
#ifdef PHYSARA_VOLUME
    budget *= volume.attenuationMantissa;
    vec3 transmitted = ScaleWorkingLight(screenRadiance * (budget * screenWeight), volume.attenuationExponent);
#else
    vec3 transmitted = screenRadiance * (budget * screenWeight);
#endif
    // 屏幕输入已乘当前曝光. 环境仅承担实际边缘 footprint 缺失的份额.
#if PHYSARA_PHYSICAL_LIGHTING == 2
    if (screenWeight < 1.0)
    {
        vec3 direction = environment.environmentFromWorld *
#ifdef PHYSARA_VOLUME
            volume.direction;
#else
            (-viewDirection);
#endif
        vec3 radiance = textureLod(samplerCube(reflectionImage, environmentSampler), direction,
                                   EnvironmentLod(pixel.transmissionRoughness)).rgb;
        ivec3 exponent = ivec3(environment.radianceExponent);
#ifdef PHYSARA_VOLUME
        exponent += volume.attenuationExponent;
#endif
        transmitted += ScaleEnvironmentLight(radiance, budget * (1.0 - screenWeight),
            environment.radianceMantissa, exponent);
    }
#endif
    return transmitted;
}
