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

// 取一个出口的屏幕及环境份额. budget 在体积角色已含透过率尾数, 指数分别与两种辐亮度合并.
// 单 IOR 保留返回的全色, RGB 调用者从每个出口只取其所属通道.
vec3 SampleTransmission(vec2 position, vec2 extent, vec3 ray, float roughness, vec3 budget
#ifdef PHYSARA_VOLUME
                        , ivec3 attenuationExponent
#endif
                        )
{
    float screenWeight = 0.0;
    vec3 screenRadiance = vec3(0.0);
    if (all(greaterThanEqual(position, vec2(0.0))) && all(lessThan(position, extent)))
    {
        // mip 范围来自创建背景的同一矩形, 这里沿 GraphicsBaselineV1 显式查询 LOD.
        float lod = roughness * float(perView.refractionMaxMip);
        // 三线性过滤可能读相邻两级. 取较粗一级的实际整数尺寸, 将半个 texel 换回源矩形的像素单位.
        uvec2 coarse = max(uvec2(1), perView.refractionRect.zw >> uint(ceil(lod)));
        vec2 halfTexel = 0.5 * extent / vec2(coarse);
        vec2 edge = min(position, extent - position) / halfTexel;
        screenWeight = clamp(min(edge.x, edge.y), 0.0, 1.0);
        screenRadiance = textureLod(sampler2D(refractionBackground, refractionSampler), position / extent, lod).rgb;
    }
#ifdef PHYSARA_VOLUME
    vec3 transmitted = ScaleWorkingLight(screenRadiance * (budget * screenWeight), attenuationExponent);
#else
    vec3 transmitted = screenRadiance * (budget * screenWeight);
#endif
    // 屏幕输入已乘当前曝光. 环境仅承担实际边缘 footprint 缺失的份额.
#if PHYSARA_PHYSICAL_LIGHTING == 2
    if (screenWeight < 1.0)
    {
        vec3 direction = environment.environmentFromWorld * ray;
        vec3 radiance = textureLod(samplerCube(reflectionImage, environmentSampler), direction,
                                   EnvironmentLod(roughness)).rgb;
        ivec3 exponent = ivec3(environment.radianceExponent);
#ifdef PHYSARA_VOLUME
        exponent += attenuationExponent;
#endif
        transmitted += ScaleEnvironmentLight(radiance, budget * (1.0 - screenWeight),
            environment.radianceMantissa, exponent);
    }
#endif
    return transmitted;
}

// 同点薄壁和体积的每个波段使用同一背景 mip 链及基底预算.
vec3 EvaluateIndirectTransmission(PixelParams pixel, vec3 viewDirection, LightingDfgTerms terms
#ifdef PHYSARA_VOLUME
                                  , LightingSurface surface, VolumePaths volume
#endif
                                  )
{
    if (pixel.transmission == 0.0)
    {
        return vec3(0.0);
    }
    vec2 position = gl_FragCoord.xy - vec2(perView.refractionRect.xy);
    vec2 extent = vec2(perView.refractionRect.zw);
    vec3 budget = pixel.baseColor * terms.indirectDiffuseBudget * (pixel.transmission * (1.0 - pixel.metallic));
#ifdef PHYSARA_VOLUME
    budget *= volume.attenuationMantissa;
    if (volume.hasPath)
    {
        position = ProjectVolumeExit(surface, volume.center, extent);
    }
    vec3 center = SampleTransmission(position, extent, volume.center.direction, volume.roughness.y, budget,
                                     volume.attenuationExponent);
    if (!volume.dispersive)
    {
        return center;
    }
    float red = SampleTransmission(ProjectVolumeExit(surface, volume.red, extent), extent, volume.red.direction,
                                   volume.roughness.x, budget, volume.attenuationExponent).r;
    float blue = SampleTransmission(ProjectVolumeExit(surface, volume.blue, extent), extent, volume.blue.direction,
                                    volume.roughness.z, budget, volume.attenuationExponent).b;
    return vec3(red, center.g, blue);
#else
    return SampleTransmission(position, extent, -viewDirection, pixel.transmissionRoughness, budget);
#endif
}
