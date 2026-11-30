#ifndef PHYSARA_VOLUME_GLSL
#define PHYSARA_VOLUME_GLSL

// 单个 IOR 的世界位移和折射方向. 光程用对数长度比传递, 小位移舍入为零时仍可计算吸收.
struct VolumePath
{
    vec3 displacement;
    vec3 direction;
    float logPathRatio;
};

// 中心路径在单 IOR 模式覆盖全色. RGB 模式使用红、绿、蓝的路径和同分量透过率.
struct VolumePaths
{
    VolumePath center;
    VolumePath red;
    VolumePath blue;
    vec3 roughness;
    vec3 attenuationMantissa;
    ivec3 attenuationExponent; // 与灯强或环境倍率的指数相加, 最后一次缩放才得到工作色.
    bool hasPath; // 标记有透射的正光程. 即使 displacement 在设备上舍入为零, 吸收仍然生效.
    bool dispersive;
};

// 返回 log2(T). tau 为一个衰减距离的光学厚度, 非正值的黑色和单位透过率由尾数单独表达.
float LogVolumeTransmittance(float opticalDepthAtDistance, float logPathRatio)
{
    if (opticalDepthAtDistance <= 0.0)
    {
        return 0.0;
    }
    // exp(-1024) 乘上可交付的灯强、曝光和逆平方衰减仍低于工作域下限.
    float magnitude = min(log2(opticalDepthAtDistance) + logPathRatio, 10.0);
    return -exp2(magnitude) * 1.44269504089;
}

// 光线从外部进入. 法线图给出无效几何侧时采用面向视线的几何法线.
VolumePath TraceVolumePath(SurfaceGeometry geometry, vec3 viewDirection, float ior,
                           vec3 axis, ivec3 axisExponent, float green, int greenExponent, float logDistance)
{
    VolumePath path = VolumePath(vec3(0.0), -viewDirection, 0.0);
    if (ior > 1.0)
    {
        float eta = 1.0 / ior;
        vec3 direction = refract(-viewDirection, geometry.shadingNormal, eta);
        if (dot(geometry.shadingNormal, viewDirection) <= 0.0 ||
            dot(direction, geometry.facingGeometricNormal) >= 0.0)
        {
            direction = refract(-viewDirection, geometry.facingGeometricNormal, eta);
        }
        path.direction = UnitOr(direction, -viewDirection);
    }
    // 方向使用独立指数. 正 G 的光程不会随位移下溢而归零.
    ivec3 directionExponent;
    vec3 direction = frexp(path.direction, directionExponent);
    ivec3 normalization;
    vec3 mantissa = frexp((axis * direction) * green, normalization);
    ivec3 exponent = axisExponent + directionExponent + greenExponent + normalization;
    path.displacement = ldexp(mantissa, min(exponent, ivec3(128)));

    // 排除值为零的轴后, 使用共同指数把向量缩放到可安全求长度的范围.
    ivec3 activeExponent = mix(ivec3(-1024), exponent, notEqual(mantissa, vec3(0.0)));
    int commonExponent = max(max(activeExponent.x, activeExponent.y), activeExponent.z);
    vec3 scaled = ldexp(mantissa, min(exponent - commonExponent, ivec3(0)));
    path.logPathRatio = (float(commonExponent) - logDistance) + log2(length(scaled));
    return path;
}

// 各波段只求一次, 逐灯和间接透射共用同一光程与吸收.
VolumePaths PrepareVolumePaths(PixelParams pixel, SurfaceGeometry geometry, vec3 viewDirection)
{
    VolumePath thin = VolumePath(vec3(0.0), -viewDirection, 0.0);
    VolumePaths paths = VolumePaths(thin, thin, thin, vec3(pixel.transmissionRoughness),
                                   vec3(1.0), ivec3(0), false, false);
    if (pixel.transmission == 0.0 || pixel.volumeThicknessG == 0.0)
    {
        return paths;
    }
    // CPU 准入保证轴向厚度为正规数. 实例尺度和 G 的分解由各方向共用.
    ivec3 axisExponent;
    int greenExponent;
    vec3 axis = frexp(vVolumeScale * pixel.thicknessFactor, axisExponent);
    float green = frexp(pixel.volumeThicknessG, greenExponent);
    float logDistance = pixel.volumeAbsorption.w;
    paths.center = TraceVolumePath(geometry, viewDirection, pixel.volumeIor,
                                   axis, axisExponent, green, greenExponent, logDistance);
    paths.hasPath = true;
    // 单 IOR 时三通道共用中心光程, 但仍分别使用自己的衰减色. RGB 只替换红蓝的光程和粗糙度.
    vec3 logRatio = vec3(paths.center.logPathRatio);
    vec2 iors = perView.dispersionRgb != 0u ? ReadDispersionIorEndpoints() : vec2(pixel.volumeIor);
    if (iors.x != iors.y)
    {
        paths.dispersive = true;
        paths.red = TraceVolumePath(geometry, viewDirection, iors.x,
                                    axis, axisExponent, green, greenExponent, logDistance);
        paths.blue = TraceVolumePath(geometry, viewDirection, iors.y,
                                     axis, axisExponent, green, greenExponent, logDistance);
        logRatio.xz = vec2(paths.red.logPathRatio, paths.blue.logPathRatio);
        paths.roughness.x = TransmissionRoughness(pixel.perceptualRoughness, iors.x);
        paths.roughness.z = TransmissionRoughness(pixel.perceptualRoughness, iors.y);
    }
    vec3 logT = vec3(LogVolumeTransmittance(pixel.volumeAbsorption.x, logRatio.x),
                    LogVolumeTransmittance(pixel.volumeAbsorption.y, logRatio.y),
                    LogVolumeTransmittance(pixel.volumeAbsorption.z, logRatio.z));
    vec3 integer = floor(logT);
    paths.attenuationExponent = ivec3(integer);
    paths.attenuationMantissa = mix(exp2(logT - integer), vec3(0.0), lessThan(pixel.volumeAbsorption.rgb, vec3(0.0)));
    return paths;
}

// 保留入口的基点和两段插值偏移, 另将世界位移放入第三段. 返回的表面供灯距、影图和屏幕投影查询.
LightingSurface VolumeExit(LightingSurface surface, VolumePath path)
{
    surface.offset.residual += path.displacement;
    return surface;
}

#endif
