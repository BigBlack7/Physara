#include <Interface/Fragment.glsl>
#include <Source/Material/OpaqueSurfaceInputs.glsl>

// G1 绑定在位置 0. 幸存片元替换整个 G3, 清除后方位并保留自己的路由.
void main()
{
    MaterialUvGradients gradients = CaptureMaterialUvGradients();
    float kernel = ComputeGeometricRoughnessKernel(GeometricNormal());
    vec3 normal;
    vec3 fields = ReadOpaqueBaseSurface(gradients, kernel, normal);
    outColor = vec4(fields, 0.0);
    outFlags = PHYSARA_FORWARD_MATERIAL.unlit != 0u ? SurfaceUnlit : SurfaceForwardExtension;
#ifdef PHYSARA_SURFACE_SSR
    if (CanTraceOpaqueBase(gradients, normal, fields.z))
    {
        outFlags |= SurfaceSsrEligible;
    }
#endif
}
