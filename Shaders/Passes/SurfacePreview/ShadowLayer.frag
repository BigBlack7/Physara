#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#include <Interface/Fragment.glsl>
#include <Source/Passes/SurfacePreview/Gray.glsl>
#include <Source/Passes/SurfacePreview/TypedPreview.glsl>

// 视图已定位到级联的实际数组层, texelFetch 用相对层 0. 阴影采用常规深度, 远端和清除值均为白色.
void main()
{
    float depth = texelFetch(typedShadow, ivec3(PreviewSourcePixel(), 0), 0).r;
    outColor = vec4(vec3(PreviewGray(depth, typedPreviewMapping.grayRange.xy)), 1.0);
}
