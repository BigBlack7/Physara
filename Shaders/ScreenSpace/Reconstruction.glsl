#ifndef PHYSARA_SCREEN_RECONSTRUCTION_GLSL
#define PHYSARA_SCREEN_RECONSTRUCTION_GLSL

// pixel 是当前渲染画布的整数坐标, rect.zw 是有效宽高. 留边由调用者在读取表面前排除.
bool ContainsScreenPixel(ivec2 pixel, uvec4 rect)
{
    ivec2 local = pixel - ivec2(rect.xy);
    return all(greaterThanEqual(local, ivec2(0))) && all(lessThan(local, ivec2(rect.zw)));
}

// 用实际渲染矩形的像素中心恢复 clip, 深度读值本身已采用 [0,1] Reverse-Z.
vec4 ScreenSampleClip(ivec2 pixel, float depth, uvec4 rect)
{
    vec2 uv = (vec2(pixel) + 0.5 - vec2(rect.xy)) / vec2(rect.zw);
    return vec4(uv * vec2(2.0, -2.0) + vec2(-1.0, 1.0), depth, 1.0);
}

// 仅在像素有真实表面时调用. 正向视深为 -position.z, 以米计.
// 无限投影的 raw zero 可以有覆盖但无可表示的位置. 调用者保留独立覆盖状态.
bool TryScreenViewPosition(vec4 homogeneous, out vec3 position)
{
    if (homogeneous.w == 0.0 || any(isnan(homogeneous)) || any(isinf(homogeneous)))
    {
        return false;
    }
    position = homogeneous.xyz / homogeneous.w;
    return !any(isnan(position)) && !any(isinf(position));
}

#endif
