// Code adapted from McGuire and Mara, Efficient GPU Screen-Space Ray Tracing, Journal of Computer
// Graphics Techniques, 2014.
//
// Copyright (c) 2014, Morgan McGuire and Michael Mara
// All rights reserved.
//
// Redistribution and use in source and binary forms, with or without modification, are permitted
// provided that the following conditions are met:
//
// 1. Redistributions of source code must retain the above copyright notice, this list of
//    conditions and the following disclaimer.
// 2. Redistributions in binary form must reproduce the above copyright notice, this list of
//    conditions and the following disclaimer in the documentation and/or other materials provided
//    with the distribution.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR
// IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY
// AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR
// CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
// CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
// SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
// OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
// POSSIBILITY OF SUCH DAMAGE.

// 投影步进采用 McGuire/Mara 的齐次 Q/k 深度区间思想. 参考 Filament 固定版本
// b4dfdb073d5543d8569d37e0ee26f79cf794db14, shaders/src/surface_light_reflections.fs.
// 本实现使用项目的零一 Reverse-Z, 显式覆盖和同次提交的历史深度.
#include <Source/ScreenSpace/Reconstruction.glsl>
#include <Source/Material/OctNormal.glsl>

// pixel 是完整画布的像素. 用其对应帧的逆采样投影, 将同像素的 raw D32 还原为米制观察空间位置.
bool ReflectionPosition(ivec2 pixel, float depth, mat4 inverseProjection, out vec3 position)
{
    vec4 clip = ScreenSampleClip(pixel, depth, reflectionControls.rect);
    return TryScreenViewPosition(inverseProjection * clip, position);
}

// 局部 UV 的上边界为零. 采样投影已经包含本次 jitter.
vec2 ReflectionUv(vec4 clip)
{
    return clip.xy / clip.w * vec2(0.5, -0.5) + 0.5;
}

// 从真实深度样点找反射目标. 未命中时不读取任何历史颜色.
bool TraceReflection(ivec2 receiver, vec3 position, vec3 direction, out vec3 hit, out ivec2 hitPixel)
{
    vec3 origin = position + 0.01 * direction;
    float distanceLimit = reflectionControls.trace.w;
    float nearZ = -reflectionControls.trace.x;
    if (origin.z > nearZ)
    {
        return false;
    }
    vec3 end = origin + distanceLimit * direction;
    if (direction.z > 0.0 && end.z >= nearZ)
    {
        // 近面交点的 z 已知. 当近面远小于起点视深时, 再由行程回算 z 会相消到零.
        float toNear = (nearZ - origin.z) / direction.z;
        end = vec3(origin.xy + toNear * direction.xy, nearZ);
    }
    // 零长度线段不穿过新像素. 在齐次除法前排除恰在近面向外及端点已舍入重合的情况.
    if (end == origin)
    {
        return false;
    }
    vec4 clip0 = reflectionControls.clipFromView * vec4(origin, 1.0);
    vec4 clip1 = reflectionControls.clipFromView * vec4(end, 1.0);
    if (!(clip0.w > 0.0 && clip1.w > 0.0))
    {
        return false;
    }
    vec2 size = vec2(reflectionControls.rect.zw);
    vec2 startPixel = ReflectionUv(clip0) * size;
    // 用末点 w 缩放屏幕位移. 极小近面的远屏坐标可能溢出, 真正访问的像素仍在当前矩形内.
    vec2 delta = (clip1.xy - (clip0.xy / clip0.w) * clip1.w) * vec2(0.5, -0.5) * size;
    float span = max(abs(delta.x), abs(delta.y));
    if (!(span > 0.0) || isinf(span))
    {
        return false;
    }
    // t 是沿投影线段从 0 到 1 的比例. 取 u=t/w1 与上方位移相配, 末点对应 endU=1/w1.
    // 计算每步两端的 Q/k 时, (endU-u)*w1 恢复起点权重, 末点的 1/w1 已并入 u.
    float endU = 1.0 / clip1.w;
    float dt = reflectionControls.trace.y / span;
    vec2 qk0 = vec2(-origin.z, 1.0) / clip0.w;
    vec2 q1 = vec2(-end.z, 1.0);
    for (int i = 1; i <= int(reflectionControls.trace.z); ++i)
    {
        float center = min(float(i) * dt, endU);
        vec2 samplePixel = startPixel + delta * center;
        if (any(lessThan(samplePixel, vec2(0.0))) || any(greaterThanEqual(samplePixel, size)))
        {
            break;
        }
        ivec2 local = ivec2(samplePixel);
        float raw = texelFetch(screenDepth, local, 0).r;
        if (local != receiver && raw >= 0.0)
        {
            ivec2 pixel = local + ivec2(reflectionControls.rect.xy);
            vec3 candidate;
            if (ReflectionPosition(pixel, raw, reflectionControls.viewFromClip, candidate))
            {
                float u0 = max(0.0, center - 0.5 * dt);
                float u1 = min(endU, center + 0.5 * dt);
                vec2 qa = qk0 * ((endU - u0) * clip1.w) + q1 * u0;
                vec2 qb = qk0 * ((endU - u1) * clip1.w) + q1 * u1;
                float a = qa.x / qa.y;
                float b = qb.x / qb.y;
                if (max(a, b) >= -candidate.z && min(a, b) <= -candidate.z + 0.10)
                {
                    hit = candidate;
                    hitPixel = pixel;
                    return true;
                }
            }
        }
        if (center == endU)
        {
            break;
        }
    }
    return false;
}

// 将曝光比的指数最后并入. 合法极端曝光下也能保留最终可表示的半精度结果.
float ReflectionExposure(float value, float weight)
{
    if (value <= 0.0)
    {
        return 0.0;
    }
    int colorExponent, weightExponent, productExponent;
    float color = frexp(value, colorExponent);
    float confidence = frexp(weight, weightExponent);
    float mantissa = frexp(color * confidence * reflectionControls.exposure.x, productExponent);
    int exponent = colorExponent + weightExponent + productExponent + int(reflectionControls.exposure.y);
    if (exponent > 16)
    {
        return 65504.0;
    }
    return exponent < -24 ? 0.0 : min(65504.0, ldexp(mantissa, exponent));
}

void main()
{
    outColor = vec4(0.0);
    ivec2 local = ivec2(gl_FragCoord.xy);
    ivec2 pixel = local + ivec2(reflectionControls.rect.xy);
    vec4 surface = texelFetch(screenSurface, pixel, 0);
#ifdef PHYSARA_REFLECTION_GBUFFER
    uint flags = texelFetch(screenFlags, pixel, 0).r;
    bool eligible = (flags & 9u) != 0u;
#else
    bool eligible = (uint(surface.a) & 2u) != 0u;
#endif
    float raw = texelFetch(screenDepth, local, 0).r;
    vec3 position;
    if (!eligible || raw < 0.0 || surface.z >= sqrt(0.5) ||
        !ReflectionPosition(pixel, raw, reflectionControls.viewFromClip, position))
    {
        return;
    }
    vec3 n = normalize(reflectionControls.viewBasis * DecodeCoreNormal(surface.xy));
    vec3 ray = reflect(normalize(position), n);
    vec3 hit;
    ivec2 hitPixel;
    if (!TraceReflection(local, position, ray, hit, hitPixel))
    {
        return;
    }
    // 追踪返回当前命中像素的实际表面位置. 用历史生产相机重投影, 再到同一历史像素核对遮挡与覆盖.
    vec3 previous = (reflectionControls.historyFromView * vec4(hit, 1.0)).xyz;
    vec4 clip = reflectionControls.historyClip * vec4(previous, 1.0);
    if (!(clip.w > 0.0 && clip.z >= 0.0 && clip.z <= clip.w))
    {
        return;
    }
    vec2 uv = ReflectionUv(clip);
    if (!all(greaterThanEqual(uv, vec2(0.0))) || !all(lessThan(uv, vec2(1.0))))
    {
        return;
    }
    ivec2 samplePixel = ivec2(uv * vec2(reflectionControls.rect.zw)) + ivec2(reflectionControls.rect.xy);
    vec3 oldPosition;
    if (!ReflectionPosition(samplePixel, texelFetch(historyDepth, samplePixel, 0).r,
                            reflectionControls.historyFromClip, oldPosition) || abs(previous.z - oldPosition.z) > 0.10)
    {
        return;
    }
    vec4 radiance = texelFetch(historyColor, samplePixel, 0);
    if (radiance.a == 0.0)
    {
        return;
    }
    vec3 hitNormal = normalize(reflectionControls.viewBasis * DecodeCoreNormal(texelFetch(screenSurface, hitPixel, 0).xy));
    vec2 edge = min(uv, vec2(1.0) - uv);
    float weight = smoothstep(0.0, 0.08, min(edge.x, edge.y)) *
        (1.0 - smoothstep(0.75, 1.0, distance(position, hit) / reflectionControls.trace.w)) *
        smoothstep(0.0, 0.2, dot(hitNormal, -ray));
    if (weight > 0.0)
    {
        outColor = vec4(ReflectionExposure(radiance.r, weight), ReflectionExposure(radiance.g, weight),
                        ReflectionExposure(radiance.b, weight), weight);
    }
}
