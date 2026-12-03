// 供静态颜色角色共用的逐灯求值. 灯量保留 lux/candela, 距离为米, 输出为当轮预曝光线性工作色.
// 衰减采用项目的四次距离窗和 Khronos 余弦平方角衰减. 各材质波瓣由共享 BRDF 提供.
#include <Source/BRDF/CoreBrdf.glsl>
#include <Source/Geometry/LightingPosition.glsl>
#include <Source/Geometry/SurfaceGeometry.glsl>
#include <Source/Lighting/WorkingLight.glsl>
#ifdef PHYSARA_SHEEN
#include <Source/BRDF/SheenBrdf.glsl>
#endif
#ifdef PHYSARA_FORWARD_SHADOWS
#include <Source/Shadow/Visibility.glsl>
#endif
#ifdef PHYSARA_VOLUME
#include <Source/Common/UnitDirection.glsl>
#include <Source/Lighting/Volume.glsl>
#endif

// 局部灯距离拆成最大轴的尾数和指数. attenuation 已除以缩放向量的长度平方,
// 调用者还需用尾数平方和两倍指数补齐逆平方衰减. 方向灯的距离因子为 1.
struct LightIncident
{
    vec3 direction;
    float attenuation;
    float distanceMantissa;
    int distanceExponent;
};

// 距离按最大分量缩放, 避免 r^2 溢出. 方向从求值位置指向灯.
LightIncident ResolveIncident(ForwardLight light, bool directional, LightingSurface surface)
{
    LightIncident incident = LightIncident(-light.direction, 1.0, 1.0, 0);
    if (!directional)
    {
        // 高位携带灯位符号和指数. 剩余 29 位按 24 位低位和 5 位余量还原, 与高位不重叠.
        const int headDigits = 24;
        const int sourceDigits = 53;
        const int residualDigits = sourceDigits - 2 * headDigits;
        const uint residualMask = (1u << residualDigits) - 1u;
        ivec3 exponent;
        frexp(light.positionHigh, exponent);
        vec3 positionSign = sign(light.positionHigh);
        vec3 low = ldexp(positionSign * vec3(light.positionTail >> residualDigits), exponent - 2 * headDigits);
        vec3 residual = ldexp(positionSign * vec3(light.positionTail & residualMask), exponent - sourceDigits);
        // 三项分别进入与表面的相对作差. 若在世界坐标中先把尾数加回高位, FP32 舍入会丢失这部分位移.
        LightingPosition lightPosition = LightingPosition(light.positionHigh, low, residual);
        vec3 delta = LightingDelta(lightPosition, surface, 1.0);
        int scaleShift = 0;
        if (any(isinf(delta)) || any(isnan(delta)))
        {
            // 各位置项缩小到四分之一后重新相减, 再判断有限范围. 指数补回 2 以恢复米制距离.
            delta = LightingDelta(lightPosition, surface, 0.25);
            scaleShift = 2;
        }
        float scale = max(max(abs(delta.x), abs(delta.y)), abs(delta.z));
        if (!(scale > 0.0))
        {
            incident.attenuation = 0.0;
            return incident;
        }
        // r^2 = scale^2 * dot(scaled, scaled). 非零差向量缩放后最大分量绝对值为 1.
        vec3 scaled = delta / scale;
        float lengthSquared = dot(scaled, scaled);
        incident.direction = scaled * inversesqrt(lengthSquared);
        if (light.range > 0.0)
        {
            float ratio = (scale / light.range) * float(1 << scaleShift);
            if (!(ratio < 1.0))
            {
                incident.attenuation = 0.0;
                return incident;
            }
            float ratioSquared = ratio * ratio * lengthSquared;
            incident.attenuation = max(1.0 - ratioSquared * ratioSquared, 0.0);
        }
        if (light.outerChordSquared > light.innerChordSquared)
        {
            // 点光的弦长端点为零. 两单位方向差的平方等价于 2 * (1 - cos), 保留近轴过渡精度.
            vec3 chord = light.direction + incident.direction;
            float angle = clamp((light.outerChordSquared - dot(chord, chord)) /
                                (light.outerChordSquared - light.innerChordSquared), 0.0, 1.0);
            incident.attenuation *= angle * angle;
        }
        incident.distanceMantissa = frexp(scale, incident.distanceExponent);
        incident.distanceExponent += scaleShift;
        incident.attenuation /= lengthSquared;
    }
    return incident;
}

#ifdef PHYSARA_VOLUME
// 非零路径独立从出口检查灯范围、角衰减及可见性. 入口只留给基底反射和漫反射.
vec3 EvaluateVolumeDirectAt(ForwardLight light, uint lightIndex, bool directional, PixelParams pixel,
                            SurfaceGeometry geometry, vec3 viewDirection, LightingSurface exitSurface,
                            float roughness, VolumePaths volume, float exposureMantissa, int exposureExponent)
{
    LightIncident incident = ResolveIncident(light, directional, exitSurface);
    vec3 L = incident.direction;
    float cosine = clamp(-dot(geometry.shadingNormal, L), 0.0, 1.0);
    if (incident.attenuation == 0.0 || cosine == 0.0 || dot(geometry.facingGeometricNormal, L) >= 0.0)
    {
        return vec3(0.0);
    }
#ifdef PHYSARA_FORWARD_SHADOWS
    incident.attenuation *= QueryShadow(shadowReferences.records[lightIndex].group,
                                        exitSurface, geometry.geometricNormal).visibility;
#endif
    int intensityExponent;
    float intensityMantissa = frexp(light.intensity, intensityExponent);
    float weight = (cosine * incident.attenuation) * (intensityMantissa * exposureMantissa) /
        (incident.distanceMantissa * incident.distanceMantissa);
    vec3 btdf = EvaluateThinBtdf(pixel, geometry.shadingNormal, viewDirection, L, cosine, roughness);
    // Beer-Lambert 的指数与灯强、距离和曝光同次交付. 单独生成透过率会丢失强光仍可补偿的值.
    return ScaleWorkingLight(btdf * light.color * weight * volume.attenuationMantissa,
        volume.attenuationExponent + (intensityExponent + exposureExponent - 2 * incident.distanceExponent));
}

// 保留全灯表的一次遍历. 色散只改变该灯的透射出口和粗糙度, 入口反射由外层继续处理.
vec3 EvaluateVolumeDirect(ForwardLight light, uint lightIndex, bool directional, PixelParams pixel,
                          SurfaceGeometry geometry, vec3 viewDirection, LightingSurface surface,
                          VolumePaths volume, float exposureMantissa, int exposureExponent)
{
    if (dot(geometry.facingGeometricNormal, viewDirection) <= 0.0 ||
        dot(geometry.shadingNormal, viewDirection) <= 0.0)
    {
        return vec3(0.0);
    }
    vec3 center = EvaluateVolumeDirectAt(light, lightIndex, directional, pixel, geometry, viewDirection,
        VolumeExit(surface, volume.center), volume.roughness.y, volume, exposureMantissa, exposureExponent);
    if (!volume.dispersive)
    {
        return center;
    }
    float red = EvaluateVolumeDirectAt(light, lightIndex, directional, pixel, geometry, viewDirection,
        VolumeExit(surface, volume.red), volume.roughness.x, volume, exposureMantissa, exposureExponent).r;
    float blue = EvaluateVolumeDirectAt(light, lightIndex, directional, pixel, geometry, viewDirection,
        VolumeExit(surface, volume.blue), volume.roughness.z, volume, exposureMantissa, exposureExponent).b;
    return vec3(red, center.g, blue);
}
#endif

// 同一点的反射与薄壁透射沿原位置求值. 活动体积另外计算背侧的出口贡献.
vec3 EvaluateDirect(ForwardLight light, uint lightIndex, bool directional, PixelParams pixel,
                    SurfaceGeometry geometry, vec3 viewDirection, LightingSurface surface,
                    float exposureMantissa, int exposureExponent, SpecularCompensation specularCompensation
#ifdef PHYSARA_VOLUME
                    , VolumePaths volume
#endif
                    )
{
    if (light.intensity == 0.0)
    {
        return vec3(0.0);
    }
    vec3 exitRadiance = vec3(0.0);
#ifdef PHYSARA_VOLUME
    if (volume.hasPath)
    {
        exitRadiance = EvaluateVolumeDirect(light, lightIndex, directional, pixel, geometry, viewDirection,
            surface, volume, exposureMantissa, exposureExponent);
    }
#endif
    LightIncident incident = ResolveIncident(light, directional, surface);
    if (incident.attenuation == 0.0)
    {
        return exitRadiance;
    }
    vec3 L = incident.direction;
    float attenuation = incident.attenuation;
    float distanceMantissa = incident.distanceMantissa;
    int distanceExponent = incident.distanceExponent;
    float shadingNoL = dot(geometry.shadingNormal, L);
    float noL = clamp(shadingNoL, 0.0, 1.0);
#ifdef PHYSARA_TRANSMISSION
    float backCosine = 0.0;
    bool transmitted = false;
    if (pixel.transmission > 0.0)
    {
        // 两个直接波瓣都需要可见的出射方向. Smith 的余弦下限只处理已选中波瓣的数值边界.
        if (dot(geometry.facingGeometricNormal, viewDirection) <= 0.0 ||
            dot(geometry.shadingNormal, viewDirection) <= 0.0)
        {
            return vec3(0.0);
        }
        float geometricNoL = dot(geometry.facingGeometricNormal, L);
        if (geometricNoL <= 0.0)
        {
            noL = 0.0;
            backCosine = clamp(-shadingNoL, 0.0, 1.0);
            transmitted = geometricNoL < 0.0 && backCosine > 0.0;
#ifdef PHYSARA_VOLUME
            transmitted = transmitted && !volume.hasPath;
#endif
        }
    }
#endif
#ifdef PHYSARA_CLEARCOAT
    float coatNoL = 0.0;
    if (pixel.coatWeight > 0.0 && CoatFacesView(geometry, viewDirection) &&
        dot(geometry.facingGeometricNormal, L) > 0.0)
    {
        coatNoL = clamp(dot(geometry.coatNormal, L), 0.0, 1.0);
    }
    if ((noL == 0.0 && coatNoL == 0.0) || attenuation == 0.0)
#else
#ifdef PHYSARA_TRANSMISSION
    if ((!transmitted && noL == 0.0) || attenuation == 0.0)
#else
    if (noL == 0.0 || attenuation == 0.0)
#endif
#endif
    {
        return exitRadiance;
    }
#ifdef PHYSARA_FORWARD_SHADOWS
    // 同点薄壁的两侧共用此位置. 查询按实际指向灯的方向确定偏移侧, 本灯只在所属半球内加权.
    uint group = shadowReferences.records[lightIndex].group;
    ShadowResult shadow = QueryShadow(group, surface, geometry.geometricNormal);
#ifdef PHYSARA_SCREEN_CONTACT
    if (directional && group == shadowView.directionalGroup && shadow.subview >= 0)
    {
        // 已过滤的阴影图只和同组、同一不透明胜出像素的可见性相乘一次.
        ivec2 pixel = ivec2(gl_FragCoord.xy) - ivec2(perView.renderRect.xy);
        shadow.visibility *= texelFetch(screenContact, pixel, 0).r;
    }
#endif
    attenuation *= shadow.visibility;
#endif
    // BRDF 波瓣按 sr^-1 返回. NoL 在权重中乘一次, 强度, 曝光和距离尺度的指数在最后合并.
    int intensityExponent;
    float intensityMantissa = frexp(light.intensity, intensityExponent);
    float cosine = noL;
#ifdef PHYSARA_TRANSMISSION
    cosine = transmitted ? backCosine : noL;
#endif
    float weight = (cosine * attenuation) * (intensityMantissa * exposureMantissa) /
                   (distanceMantissa * distanceMantissa);
#ifdef PHYSARA_TRANSMISSION
    if (transmitted)
    {
        vec3 btdf = EvaluateThinBtdf(pixel, geometry.shadingNormal, viewDirection, L, backCosine,
                                     pixel.transmissionRoughness);
        return ScaleWorkingLight(btdf * light.color * weight,
                                 intensityExponent + exposureExponent - 2 * distanceExponent);
    }
#endif
    CoreBrdfLobes lobes = EvaluateCoreBrdf(pixel, geometry.shadingNormal, viewDirection, L);
#ifdef PHYSARA_TRANSMISSION
    lobes.diffuse *= 1.0 - pixel.transmission;
#endif
    vec3 specular = lobes.specular * specularCompensation.base;
    if (UsesIorSpecular(pixel))
    {
        specular += lobes.metalSpecular * specularCompensation.metal;
    }
#ifdef PHYSARA_IRIDESCENCE
    if (pixel.iridescence.x > 0.0)
    {
        // 两个薄膜端点已经按金属度分配. 各自应用视向补偿后才与无膜镜面按片元强度混合.
        vec3 film = lobes.filmSpecular.dielectric * specularCompensation.film.dielectric +
                    lobes.filmSpecular.metal * specularCompensation.film.metal;
        specular = mix(specular, film, pixel.iridescence.x);
    }
#endif
    vec3 response = (lobes.diffuse + specular) * light.color * weight;
#ifdef PHYSARA_SHEEN
    // weight 已含基底法线的 NoL, sheen 共用此余弦. 清漆随后衰减这两个已合成的下层波瓣.
    response *= SheenBaseTransmission(pixel);
    if (pixel.sheenScale > 0.0 && noL > 0.0 && dot(geometry.facingGeometricNormal, L) > 0.0)
    {
        float sheen = EvaluateSheenBrdf(pixel, geometry.shadingNormal, viewDirection, L, noL);
        response += light.color * pixel.sheenColor * (sheen * weight);
    }
#endif
#ifdef PHYSARA_CLEARCOAT
    response *= 1.0 - pixel.coatWeight;
    if (coatNoL > 0.0)
    {
        float coat = EvaluateCoatBrdf(pixel, geometry.coatNormal, viewDirection, L, coatNoL);
        float coatIncident = (coatNoL * attenuation) * (intensityMantissa * exposureMantissa) /
                             (distanceMantissa * distanceMantissa);
        response += light.color * (coat * specularCompensation.coat * pixel.coatWeight * coatIncident);
    }
#endif
    return exitRadiance + ScaleWorkingLight(response, intensityExponent + exposureExponent - 2 * distanceExponent);
}

// 以预曝光自发光为起值, 按完整灯表的前缀顺序累加. 完整模式使用两个有效段, Froxel 使用方向灯段.
// count 是从第零行起读取的条目数. 返回累加值及预曝光的尾数和指数, 供调用方继续逐行累加后限幅.
vec3 EvaluateLightingPrefix(PixelParams pixel, SurfaceGeometry geometry, vec3 viewDirection,
                            LightingSurface surface, vec3 preExposedEmission, SpecularCompensation specularCompensation,
                            uint count, out float exposure, out int exponent
#ifdef PHYSARA_VOLUME
                            , VolumePaths volume
#endif
                            )
{
    exposure = frexp(perView.preExposure, exponent);
    vec3 result = preExposedEmission;
    for (uint index = 0u; index < count; ++index)
    {
        result += EvaluateDirect(lightRows.records[index], index, index < perView.directionalCount, pixel, geometry,
                                 viewDirection, surface,
                                 exposure, exponent, specularCompensation
#ifdef PHYSARA_VOLUME
                                 , volume
#endif
                                 );
    }
    return result;
}

// 完整灯模式也是 Froxel 不可查询或溢出时的着色入口. 自发光以工作域值进入累加.
vec3 EvaluateLighting(PixelParams pixel, SurfaceGeometry geometry, vec3 viewDirection, LightingSurface surface,
                      vec3 preExposedEmission, SpecularCompensation specularCompensation
#ifdef PHYSARA_VOLUME
                      , VolumePaths volume
#endif
                      )
{
    float exposure;
    int exponent;
    return min(EvaluateLightingPrefix(pixel, geometry, viewDirection, surface, preExposedEmission, specularCompensation,
                                      perView.directionalCount + perView.localCount, exposure, exponent
#ifdef PHYSARA_VOLUME
                                      , volume
#endif
                                      ),
               vec3(MaxWorkingLight));
}
