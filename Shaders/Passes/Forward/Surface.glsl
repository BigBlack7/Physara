#include <Interface/Fragment.glsl>
#include <Source/Material/OpaqueSurfaceInputs.glsl>

// A 中只存小整数. 有覆盖的远面与无覆盖背景即使写出相同 D32, 仍可分别读取.
void main()
{
    MaterialUvGradients gradients = CaptureMaterialUvGradients();
    float kernel = ComputeGeometricRoughnessKernel(GeometricNormal());
    vec3 normal;
    vec3 fields = ReadOpaqueBaseSurface(gradients, kernel, normal);
    uint flags = PackedSurfaceCovered;
#ifdef PHYSARA_SURFACE_SSR
    if (CanTraceOpaqueBase(gradients, normal, fields.z))
    {
        flags |= PackedSurfaceSsrEligible;
    }
#endif
    outColor = vec4(fields, float(flags));
}
