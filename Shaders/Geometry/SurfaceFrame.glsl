// 静态片元的世界空间框架与几何镜面过滤入口, 消费 StaticVertexFetch 的插值结果.
// 材质层负责 normal 取样及解码; 本文件只准备方向和光栅像素尺度的方差项.
#include <Source/Common/UnitDirection.glsl>
#include <Source/Geometry/SurfaceGeometry.glsl>

// 未使用材质贴图或面向条件的几何法线, 也供一致控制流中的粗糙度求导使用.
vec3 GeometricNormal()
{
    return UnitOr(vNormal, vec3(0.0, 0.0, 1.0));
}

// 使用独立槽提供的切线和手性, 避免把一个槽的法线扰动传给另一个槽.
vec3 ApplyMappedNormal(vec3 geometricNormal, vec4 frameTangent, vec3 tangentNormal)
{
    vec3 tangent = UnitOr(frameTangent.xyz, vec3(0.0));
    tangent = UnitOr(tangent - geometricNormal * dot(geometricNormal, tangent), vec3(0.0));
    vec3 bitangent = cross(geometricNormal, tangent) * (frameTangent.w < 0.0 ? -1.0 : 1.0);
    return UnitOr(mat3(tangent, bitangent, geometricNormal) * tangentNormal, geometricNormal);
}

// 先用未扰动的几何法线构造贴图框架, 再沿 gl_FrontFacing 定向着色法线. Pipeline 的绕序已计入实例镜像.
SurfaceGeometry PrepareSurfaceGeometry(vec3 tangentNormal, bool usesNormalMap)
{
    vec3 geometricNormal = GeometricNormal();
    vec3 shadingNormal = geometricNormal;
    if (usesNormalMap)
    {
        shadingNormal = ApplyMappedNormal(geometricNormal, vTangent, tangentNormal);
    }
    // 有效正面已考虑实例绕序. 双面翻转在完成贴图求值后作用于着色法线一次.
    return SurfaceGeometry(geometricNormal, gl_FrontFacing ? shadingNormal : -shadingNormal
#ifdef PHYSARA_CLEARCOAT
        , gl_FrontFacing ? geometricNormal : -geometricNormal
#endif
#if defined(PHYSARA_CLEARCOAT) || defined(PHYSARA_SHEEN) || defined(PHYSARA_TRANSMISSION)
        , gl_FrontFacing ? geometricNormal : -geometricNormal
#endif
    );
}

#ifdef PHYSARA_ANISOTROPY
// 在面向和贴图处理后正交化方向. 局部退化的投影用零轴标识, 由参数层选择等向波瓣.
vec3 ResolveAnisotropyAxis(vec3 normal, vec2 direction)
{
    vec3 axis = UnitOr(vAnisotropyTangent * direction.x + vAnisotropyBitangent * direction.y, vec3(0.0));
    vec3 projected = axis - normal * dot(normal, axis);
    return dot(projected, projected) > 1e-10 ? UnitOr(projected, vec3(0.0)) : vec3(0.0);
}
#endif

// 输入为 PrepareSurfaceGeometry 的单位 geometricNormal, 返回 [0, 0.04] 的 alpha 平方域增量.
// 片元调用方须在 discard 及非一致控制流前取得导数, 再将结果交给 BuildPixelParams 一次.
// 采用固定 Filament 的 variance=0.15 与 threshold=0.2, 阈值先平方; 当前 footprint 为一个光栅像素.
// 过滤模型及近似来源见 Docs/Reference/Filament/Lighting.md 的 11.2 节.
float ComputeGeometricRoughnessKernel(vec3 geometricNormal)
{
    vec3 dx = dFdx(geometricNormal);
    vec3 dy = dFdy(geometricNormal);
    float variance = 0.15 * (dot(dx, dx) + dot(dy, dy));
    return min(2.0 * variance, 0.2 * 0.2);
}
