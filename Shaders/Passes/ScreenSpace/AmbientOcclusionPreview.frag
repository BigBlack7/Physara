#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#include <Interface/Fragment.glsl>

// 显示本次普通光照使用的线性屏幕可见性. 留边由预览目标清除.
void main()
{
    ivec2 pixel = ivec2(gl_FragCoord.xy) - ivec2(screenControls.rectMode.xy);
    outColor = vec4(vec3(texelFetch(screenVisibility, pixel, 0).r), 1.0);
}
