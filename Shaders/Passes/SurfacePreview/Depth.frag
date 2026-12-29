#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require

#include <Interface/Fragment.glsl>
#include <Source/Passes/SurfacePreview/Gray.glsl>

// 在有效矩形内逐像素读取 Reverse-Z D32. 近端为 1, 合法的零深度也按同一组黑白端点映射.
void main()
{
    float depth = texelFetch(previewDepth, ivec2(gl_FragCoord.xy), 0).r;
    outColor = vec4(vec3(PreviewGray(depth, previewControls.grayRange.xy)), 1.0);
}
