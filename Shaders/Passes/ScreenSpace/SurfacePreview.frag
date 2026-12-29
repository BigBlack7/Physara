#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#include <Interface/Fragment.glsl>
#include <Source/Passes/SurfacePreview/Gray.glsl>
#include <Source/Material/OctNormal.glsl>

// 预览画布与紧凑附件同尺寸. 只在当前片元有覆盖时显示世界法线或感知粗糙度.
void main()
{
    vec4 surface = texelFetch(screenSurface, ivec2(gl_FragCoord.xy), 0);
    if (surface.a == 0.0)
    {
        discard;
    }
    vec3 value = screenPreview.rectMode.z != 0u ?
        vec3(PreviewGray(surface.z, screenPreview.observation)) :
        DecodeCoreNormal(surface.xy) * 0.5 + 0.5;
    outColor = vec4(value, 1.0);
}
