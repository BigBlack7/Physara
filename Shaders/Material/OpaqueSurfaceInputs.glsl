#include <Source/Geometry/SurfaceFrame.glsl>
#include <Source/Material/StaticInputs.glsl>
#include <Source/Material/CoreGBuffer.glsl>

// 紧凑前置表面与 SurfaceAux 共享覆盖及基底字段. 调用方须在 MASK 丢弃前取 UV 梯度和几何粗糙度核.
// 返回编码后的法线 XY 和过滤后的感知粗糙度 Z. normal 保留编码前的方向供当前片元判断波瓣.
vec3 ReadOpaqueBaseSurface(MaterialUvGradients gradients, float kernel, out vec3 normal)
{
    if (IsMaskedCoverage())
    {
        ApplyCoverage(SampleBaseColor(gradients).a);
    }
    bool mapped = HasMaterialTexture(2);
    vec3 tangentNormal = mapped ? SampleTangentNormal(gradients) : vec3(0.0, 0.0, 1.0);
    normal = PrepareSurfaceGeometry(tangentNormal, mapped).shadingNormal;
    return vec3(EncodeCoreNormal(normal), FilterCoreRoughness(SampleRoughnessMetallic(gradients).x, kernel));
}

#ifdef PHYSARA_SURFACE_SSR
// 方向纹素和实际切线框架共同决定波瓣. 即使材质启用了各向异性, 当前片元也可能退回等轴.
bool CanTraceOpaqueBase(MaterialUvGradients gradients, vec3 normal, float roughness)
{
    if (PHYSARA_FORWARD_MATERIAL.unlit != 0u)
    {
        return false;
    }
#ifdef PHYSARA_ANISOTROPY
    float strength;
    vec2 direction;
    SampleMaterialAnisotropy(gradients, strength, direction);
    vec3 axis = ResolveAnisotropyAxis(normal, direction);
    float alpha = roughness * roughness;
    return !HasAnisotropicLobe(alpha, AnisotropicAlpha(alpha, strength), axis);
#else
    return true;
#endif
}
#endif
