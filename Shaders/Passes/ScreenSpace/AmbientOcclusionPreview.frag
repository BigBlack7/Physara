#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#include <Interface/Fragment.glsl>
#include <Source/Passes/SurfacePreview/Gray.glsl>

// 显示本次普通光照使用的线性屏幕可见性. 留边由预览目标清除.
void main()
{
    ivec2 pixel = ivec2(gl_FragCoord.xy) - ivec2(screenPreview.rectMode.xy);
    // b4 的 observation 直接保存 FP32 黑白端点. 先取过滤后的可见性, 再映射诊断灰阶.
    float value = texelFetch(screenVisibility, pixel, 0).r;
    outColor = vec4(vec3(PreviewGray(value, screenPreview.observation)), 1.0);
}
