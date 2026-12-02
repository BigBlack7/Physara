#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#include <Interface/Fragment.glsl>
#include <Source/ScreenSpace/AmbientOcclusion.glsl>

// 固定像素起角, 不以帧号扰动. 无时域消费者也可比较连续帧的采样结果.
float SpiralStart(ivec2 pixel)
{
    uvec2 bits = uvec2(pixel);
    uint key = (bits.x * 1664525u + bits.y * 1013904223u);
    key ^= key >> 16u;
    key *= 2246822519u;
    key ^= key >> 13u;
    return float(key & 65535u) * (6.28318530718 / 65536.0);
}

// Filament 式 spiral 屏幕遮蔽. 粗层仅能确认空白, 距离核以基础级真实位置为准.
float TapObscurance(AoSurface center, vec2 offset)
{
    vec2 target = vec2(center.pixel) + 0.5 + offset;
    if (!all(greaterThanEqual(target, vec2(0.0))) ||
        !all(lessThan(target, vec2(aoControls.renderRect.zw))))
    {
        return 0.0;
    }
    ivec2 pixel = ivec2(target);
    float distancePixels = max(abs(offset.x), abs(offset.y));
    int mip = clamp(int(floor(log2(max(1.0, distancePixels)))) - 2, 0, int(aoControls.profile.z));
    ivec2 levelExtent = max(ivec2(1), ivec2(aoControls.renderRect.zw) >> mip);
    if (mip > 0 && !HasHierarchyDepth(texelFetch(screenDepth, HierarchyPixel(pixel, mip, levelExtent), mip).r))
    {
        return 0.0;
    }
    vec3 position;
    if (!ReconstructAoPixel(pixel, texelFetch(screenDepth, pixel, 0).r, position))
    {
        return 0.0;
    }
    vec3 delta = (position - center.position) / aoControls.kernel.x;
    float squared = dot(delta, delta);
    if (!(squared > 0.0 && squared < 1.0))
    {
        return 0.0;
    }
    float falloff = 1.0 - squared;
    float bias = aoControls.kernel.y / aoControls.kernel.x;
    return falloff * falloff * max(0.0, dot(center.normal, delta) - bias) * inversesqrt(squared);
}

void main()
{
    AoSurface guide;
    if (!SelectAoSurface(ivec2(gl_FragCoord.xy), guide))
    {
        outColor = vec4(1.0);
        return;
    }
    float divisor = aoControls.profile.w != 0u ? 1.0 : -guide.position.z;
    if (!(divisor > 0.0))
    {
        outColor = vec4(1.0);
        return;
    }
    vec2 radius = aoControls.projectedRadius / divisor;
    int count = int(aoControls.profile.y);
    float start = SpiralStart(guide.pixel);
    float obscurance = 0.0;
    for (int i = 0; i < count; ++i)
    {
        float radial = (float(i) + 0.5) / float(count);
        float angle = start + radial * (3.0 * 6.28318530718);
        obscurance += TapObscurance(guide, radial * radius * vec2(cos(angle), sin(angle)));
    }
    // 越界及缺少覆盖的候选贡献为零, 分母仍用档位样本数, 以免放大边缘少量有效样本.
    outColor = vec4(clamp(1.0 - aoControls.kernel.z * (obscurance / float(count)), 0.0, 1.0));
}
