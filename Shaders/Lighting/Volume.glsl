#ifndef PHYSARA_VOLUME_GLSL
#define PHYSARA_VOLUME_GLSL

// 静态介质的单界面近似. 世界出口与透过率的尾数和指数由逐灯和间接透射共用.
struct VolumePath
{
    vec3 displacement;
    vec3 direction;
    vec3 attenuationMantissa;
    ivec3 attenuationExponent; // 与灯强或环境倍率的指数相加, 最后一次缩放才得到工作色.
    bool hasPath; // 标记有透射的正光程. 即使 displacement 在设备上舍入为零, 吸收仍然生效.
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
VolumePath PrepareVolumePath(PixelParams pixel, SurfaceGeometry geometry, vec3 viewDirection)
{
    VolumePath path = VolumePath(vec3(0.0), -viewDirection, vec3(1.0), ivec3(0), false);
    if (pixel.transmission == 0.0 || pixel.volumeThicknessG == 0.0)
    {
        return path;
    }
    if (pixel.volumeIor > 1.0)
    {
        float eta = 1.0 / pixel.volumeIor;
        vec3 direction = refract(-viewDirection, geometry.shadingNormal, eta);
        if (dot(geometry.shadingNormal, viewDirection) <= 0.0 ||
            dot(direction, geometry.facingGeometricNormal) >= 0.0)
        {
            direction = refract(-viewDirection, geometry.facingGeometricNormal, eta);
        }
        path.direction = UnitOr(direction, -viewDirection);
    }
    // 列长分量近似. CPU 准入保证轴向厚度为正规数. 分解各因子, 使正 G 的光程不会随位移下溢而归零.
    ivec3 axisExponent;
    ivec3 directionExponent;
    int greenExponent;
    vec3 axis = frexp(vVolumeScale * pixel.thicknessFactor, axisExponent);
    vec3 direction = frexp(path.direction, directionExponent);
    float green = frexp(pixel.volumeThicknessG, greenExponent);
    ivec3 normalization;
    vec3 mantissa = frexp((axis * direction) * green, normalization);
    ivec3 exponent = axisExponent + directionExponent + greenExponent + normalization;
    path.displacement = ldexp(mantissa, min(exponent, ivec3(128)));
    path.hasPath = true;

    // 排除值为零的轴后, 使用共同指数把向量缩放到可安全求长度的范围.
    ivec3 activeExponent = mix(ivec3(-1024), exponent, notEqual(mantissa, vec3(0.0)));
    int commonExponent = max(max(activeExponent.x, activeExponent.y), activeExponent.z);
    vec3 scaled = ldexp(mantissa, min(exponent - commonExponent, ivec3(0)));
    float logRatio = (float(commonExponent) - pixel.volumeAbsorption.w) + log2(length(scaled));
    vec3 logT = vec3(LogVolumeTransmittance(pixel.volumeAbsorption.x, logRatio),
                    LogVolumeTransmittance(pixel.volumeAbsorption.y, logRatio),
                    LogVolumeTransmittance(pixel.volumeAbsorption.z, logRatio));
    vec3 integer = floor(logT);
    path.attenuationExponent = ivec3(integer);
    path.attenuationMantissa = mix(exp2(logT - integer), vec3(0.0), lessThan(pixel.volumeAbsorption.rgb, vec3(0.0)));
    return path;
}

// 保留入口的基点和两段插值偏移, 另将世界位移放入第三段. 返回的表面供灯距、影图和屏幕投影查询.
LightingSurface VolumeExit(LightingSurface surface, VolumePath path)
{
    surface.offset.residual += path.displacement;
    return surface;
}

#endif
