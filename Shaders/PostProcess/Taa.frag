#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#include <Interface/Fragment.glsl>

// 在稳定栅格重建雾后的预曝光 HDR. 每个整数标记同时描述 raw 深度点及同索引的稳定色 texel.
// 重投影后两者可落在不同位置. 深度点检查低两位, 稳定色双线性抽头分别检查第 2 位.
const uint RawCoverage = 1u;
const uint RawReactive = 2u;
const uint StableReliable = 4u;
const float MaxHdr = 65504.0;

float MaxChannel(vec3 value)
{
    return max(value.r, max(value.g, value.b));
}

bool Finite(vec3 value)
{
    return !(any(isnan(value)) || any(isinf(value)));
}

bool Inside(ivec2 pixel, ivec2 first, ivec2 end)
{
    return all(greaterThanEqual(pixel, first)) && all(lessThan(pixel, end));
}

bool Reactive(ivec2 pixel)
{
#ifdef PHYSARA_TAA_MARKER
    return texelFetch(currentReactive, pixel, 0).r != 0u;
#else
    return false;
#endif
}

#ifdef PHYSARA_TAA_HISTORY
const float FloatUnitRoundoff = 5.9604644775390625e-8;
const float PerspectiveRoundoffScale = 16.0 * FloatUnitRoundoff;
const float DepthSlopeLimit = 0.02;

// 以最亮通道统一缩放 RGB, 供邻域统计和历史混合使用. 结果在写出 HDR 前还原.
vec3 CompressHdr(vec3 value)
{
    return value / (1.0 + MaxChannel(value));
}

// 有覆盖的有限远面可以写出零深度. 天空和 MASK 空孔先由同址覆盖排除.
bool CurrentSurfaceDepth(ivec2 pixel, ivec2 first, ivec2 end, out float depth)
{
    if (!Inside(pixel, first, end) || texelFetch(currentColor, pixel, 0).a <= 0.5 || Reactive(pixel))
    {
        return false;
    }
    depth = texelFetch(currentDepth, pixel, 0).r;
    return depth >= 0.0 && depth <= 1.0 && (depth > 0.0 || taaControls.finiteFar != 0u);
}

// 同一方向两侧的变化需相容. 使用较缓的一侧, 避免让任一侧的前后景阶跃成为容差.
float LocalDepthGradient(ivec2 pixel, ivec2 first, ivec2 end, float center)
{
    const ivec2 directions[4] = ivec2[4](ivec2(1, 0), ivec2(0, 1), ivec2(1, 1), ivec2(1, -1));
    float gradient = 0.0;
    for (int index = 0; index < 4; ++index)
    {
        ivec2 axis = directions[index];
        float low, high;
        if (CurrentSurfaceDepth(pixel - axis, first, end, low) &&
            CurrentSurfaceDepth(pixel + axis, first, end, high))
        {
            float before = center - low;
            float after = high - center;
            if ((before > 0.0 && after > 0.0) || (before < 0.0 && after < 0.0))
            {
                gradient = max(gradient, min(abs(before), abs(after)));
            }
        }
    }
    return gradient;
}

// 双线性足迹的非零抽头均须可读且可靠. 在读 stable RGB 前先核对同一历史版本的有效性.
bool SampleStableHistory(vec2 center, ivec2 first, ivec2 end, out vec3 color)
{
    vec2 lattice = center - 0.5;
    ivec2 base = ivec2(floor(lattice));
    vec2 fractions = fract(lattice);
    color = vec3(0.0);
    for (int y = 0; y < 2; ++y)
    {
        for (int x = 0; x < 2; ++x)
        {
            float weight = (x == 0 ? 1.0 - fractions.x : fractions.x) *
                           (y == 0 ? 1.0 - fractions.y : fractions.y);
            if (weight > 0.0)
            {
                ivec2 tap = base + ivec2(x, y);
                if (!Inside(tap, first, end) || (texelFetch(historyValidity, tap, 0).r & StableReliable) == 0u)
                {
                    return false;
                }
                color += weight * texelFetch(historyColor, tap, 0).rgb;
            }
        }
    }
    return Finite(color);
}

// 以当前中心深度投到前次稳定栅格. raw 深度另加两帧采样差, 两处边界均以有效矩形为准.
// 成功时返回已换算到当前曝光的历史色与权重, 失败时调用方保留当前重建.
bool ReadHistory(ivec2 pixel, ivec2 first, ivec2 end, out vec3 radiance, out float weight)
{
    float depth;
    if (!CurrentSurfaceDepth(pixel, first, end, depth))
    {
        return false;
    }
    vec2 size = vec2(end - first);
    vec2 local = vec2(pixel - first) + 0.5;
    vec4 samplePosition = vec4(local / size, depth, 1.0);
    mat4 transform = taaControls.previousFromUv;
    vec4 homogeneous = transform * samplePosition;
    if (!Finite(homogeneous.xyz) || isinf(homogeneous.w) || !(homogeneous.w > 0.0))
    {
        return false;
    }
    vec3 ndc = homogeneous.xyz / homogeneous.w;
    if (!Finite(ndc))
    {
        return false;
    }
    vec2 stable = (ndc.xy * vec2(0.5, -0.5) + 0.5) * size;
    vec2 raw = stable + taaControls.jitterDeltaAndExposure.xy;
    if (any(lessThan(stable, vec2(0.0))) || any(greaterThanEqual(stable, size)) ||
        any(lessThan(raw, vec2(0.0))) || any(greaterThanEqual(raw, size)))
    {
        return false;
    }

    ivec2 prior = first + ivec2(raw);
    uint validity = texelFetch(historyValidity, prior, 0).r;
    if ((validity & (RawCoverage | RawReactive)) != RawCoverage)
    {
        return false;
    }
    float measured = texelFetch(historyDepth, prior, 0).r;
    if (measured == 0.0 && taaControls.finiteFar == 0u)
    {
        return false;
    }
    // 以 Z/W 的项幅估算 FP32 舍入, 用其 Z 深度导数把当前 D32 误差换到前次 raw 单位.
    vec2 clipMagnitude = abs(transform[0].zw * samplePosition.x) + abs(transform[1].zw * samplePosition.y) +
                         abs(transform[2].zw * depth) + abs(transform[3].zw);
    float sensitivity = abs(transform[2].z - ndc.z * transform[2].w) / homogeneous.w;
    float scale = max(abs(ndc.z), measured);
    float bias = taaControls.depthCancellation;
    float cancellation = 2.0 * bias;
    float rounding;
    if (taaControls.orthographic != 0u)
    {
        // 正交的 W 恒为 1. 分别估计仿射 Z 点积、以及两端光栅写出 D32 的舍入.
        // Z = bias - d / (far - near), 两个光栅项的绝对值之和为 bias + abs(bias - Z).
        float currentRaster = bias + abs(bias - depth);
        float previousRaster = bias + abs(bias - measured);
        // 点积计入系数、UV 和乘加的误差. 光栅预算含投影、插值和 D32 量化.
        rounding = FloatUnitRoundoff * (6.0 * clipMagnitude.x +
                                       4.0 * (currentRaster * sensitivity + previousRaster));
    }
    else
    {
        // 有限透视在远面可相减. 无限远透视的偏置为零, 容差随深度缩小.
        float projectionMagnitude = dot(clipMagnitude, vec2(1.0, abs(ndc.z))) / homogeneous.w;
        rounding = PerspectiveRoundoffScale * (projectionMagnitude + (depth + cancellation) * sensitivity +
                                                scale + cancellation);
    }
    if (!(rounding <= DepthSlopeLimit * min(1.0, max(scale, cancellation))) ||
        !(ndc.z >= -rounding && ndc.z <= 1.0 + rounding))
    {
        return false;
    }
    float gradient = LocalDepthGradient(pixel, first, end, depth) * sensitivity;
    float tolerance = rounding + min(2.0 * gradient, DepthSlopeLimit * scale);
    float difference = abs(clamp(ndc.z, 0.0, 1.0) - measured);
    if (!(difference <= tolerance) || !SampleStableHistory(vec2(first) + stable, first, end, radiance))
    {
        return false;
    }

    // 先以本帧预曝光重标定, 再进入 HDR 裁剪域. 限制表示范围内的乘法避免溢出.
    float ratio = taaControls.jitterDeltaAndExposure.z;
    radiance = min(max(radiance, vec3(0.0)), vec3(MaxHdr / ratio)) * ratio;
    float confidence = difference > rounding ? 1.0 - 0.5 * (difference - rounding) / tolerance : 1.0;
    weight = confidence * 0.875 / (1.0 + 0.25 * length(stable - local));
    return true;
}
#endif

void main()
{
    ivec2 pixel = ivec2(gl_FragCoord.xy);
    ivec2 first = ivec2(taaControls.renderRect.xy);
    ivec2 end = first + ivec2(taaControls.renderRect.zw);
    vec4 center = texelFetch(currentColor, pixel, 0);
    outValidity = 0u;
    if (!Inside(pixel, first, end))
    {
        outColor = center;
        return;
    }

    // raw 覆盖取合成色的中心 alpha. 对稳定色另跟踪重建足迹, 供本轮及下一轮的历史判定使用.
    bool covered = center.a > 0.5;
    bool marker = Reactive(pixel);
    bool reliable = covered && !marker;
    vec3 low = vec3(MaxHdr), high = vec3(0.0), current = vec3(0.0);
#ifdef PHYSARA_TAA_HISTORY
    vec3 workLow = vec3(1.0), workHigh = vec3(0.0), sum = vec3(0.0), squares = vec3(0.0);
#endif
    for (int y = 0; y < 3; ++y)
    {
        for (int x = 0; x < 3; ++x)
        {
            ivec2 tap = clamp(pixel + ivec2(x - 1, y - 1), first, end - 1);
            vec3 value = texelFetch(currentColor, tap, 0).rgb;
            bool finite = Finite(value);
            float tapWeight = taaControls.weightsX[x] * taaControls.weightsY[y];
            if (tapWeight != 0.0 && (!finite || Reactive(tap)))
            {
                reliable = false;
            }
            value = finite ? clamp(value, vec3(0.0), vec3(MaxHdr)) : vec3(0.0);
            low = min(low, value);
            high = max(high, value);
            current += value * tapWeight;
#ifdef PHYSARA_TAA_HISTORY
            vec3 compressed = CompressHdr(value);
            workLow = min(workLow, compressed);
            workHigh = max(workHigh, compressed);
            sum += compressed;
            squares += compressed * compressed;
#endif
        }
    }
    current = clamp(current, low, high);
    outValidity = (covered ? RawCoverage : 0u) | (marker ? RawReactive : 0u) | (reliable ? StableReliable : 0u);
#ifdef PHYSARA_TAA_HISTORY
    vec3 history;
    float weight;
    if (reliable && ReadHistory(pixel, first, end, history, weight))
    {
        // 保证均值落在邻域范围内, 避免恒定色上的浮点舍入使裁剪区间反转.
        vec3 mean = clamp(sum / 9.0, workLow, workHigh);
        vec3 sigma = sqrt(max(squares / 9.0 - mean * mean, vec3(0.0)));
        vec3 bounded = clamp(CompressHdr(history), max(workLow, mean - 1.5 * sigma),
                                                   min(workHigh, mean + 1.5 * sigma));
        vec3 mixed = mix(CompressHdr(current), bounded, weight);
        // 压缩域接近 1 时逆变换会放大 FP32 舍入. 恢复线性范围也精确保持恒定的 FP16 通道.
        current = clamp(mixed / max(1.0 - MaxChannel(mixed), 1.0 / (1.0 + MaxHdr)), low, high);
    }
#endif
    // 有效矩形内的稳定色以不透明 alpha 交给显示. 几何覆盖已独立写入 outValidity.
    outColor = vec4(current, 1.0);
}
