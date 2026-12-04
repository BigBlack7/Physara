#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require

// 透明后代表深度只定义一段视线. 雾积分改写预曝光 RGB, 几何覆盖仍由上游提供.
#include <Interface/Fragment.glsl>
#include <Source/Common/SumRemainder.glsl>
#include <Source/ScreenSpace/Reconstruction.glsl>

const float HalfMax = 65504.0;

// q 为两端的指数差的绝对值. 小 q 使用连续展开, 大 q 的分子已收敛到 1.
float LogMeanDensity(float logQ)
{
    if (logQ < -4.0)
    {
        float q = exp(logQ);
        return q * (-0.5 + q / 24.0);
    }
    return log(1.0 - exp(-exp(min(logQ, 4.0)))) - logQ;
}

// 两分量分别存储 FP32 主值和同单位的余量. 归并后可按主值和余量比较两个行程.
vec2 NormalizeFogParts(float high, float low)
{
    precise float sum = high + low;
    if (isinf(sum))
    {
        // 指数积分可饱和处理无限大的端点高度. TwoSum 只接收有限和.
        return vec2(sum, 0.0);
    }
    precise float remainder = SumRemainder(vec3(high), vec3(low), vec3(sum)).x;
    return vec2(sum, remainder);
}

// 同时保留本次主值相加的舍入误差与两个输入原有的余量.
vec2 AddFogParts(vec2 a, vec2 b)
{
    precise float sum = a.x + b.x;
    if (isinf(sum))
    {
        return vec2(sum, 0.0);
    }
    precise float remainder = SumRemainder(vec3(a.x), vec3(b.x), vec3(sum)).x;
    precise float low = remainder + (a.y + b.y);
    return NormalizeFogParts(sum, low);
}

// 与顶点仿射变换相同的 Dekker 拆分. 主值乘积单独舍入, 再用子乘积和输入低位恢复余量.
vec2 MultiplyFogParts(vec2 a, vec2 b)
{
    precise float product = a.x * b.x;
    const uint highMask = 0xfffff000u;
    float aHigh = uintBitsToFloat(floatBitsToUint(a.x) & highMask);
    float bHigh = uintBitsToFloat(floatBitsToUint(b.x) & highMask);
    precise float aTail = a.x - aHigh;
    precise float bTail = b.x - bHigh;
    precise float remainder =
        aTail * bTail - (((product - aHigh * bHigh) - aTail * bHigh) - aHigh * bTail);
    precise float low = remainder + (a.x * b.y + a.y * b.x);
    return NormalizeFogParts(product, low);
}

// 用首个商的回乘余量做一次修正. 调用者已取得正分母, 不可表示的行程由雾程上限接管.
vec2 DivideFogParts(vec2 numerator, vec2 denominator)
{
    precise float quotient = numerator.x / denominator.x;
    if (isinf(quotient))
    {
        return vec2(quotient, 0.0);
    }
    vec2 remainder = AddFogParts(numerator, -MultiplyFogParts(vec2(quotient, 0.0), denominator));
    return NormalizeFogParts(quotient, remainder.x / denominator.x);
}

// 视线已按最大轴缩放, 平方和为正且有界. 用平方余量恢复开方的低位.
vec2 SqrtFogParts(vec2 squared)
{
    precise float root = sqrt(squared.x);
    vec2 head = vec2(root, 0.0);
    vec2 remainder = AddFogParts(squared, -MultiplyFogParts(head, head));
    return NormalizeFogParts(root, (0.5 * remainder.x) / root);
}

struct PerspectiveFogRay
{
    vec2 scaledLength;
    vec2 rise;
    int scaleExponent;
};

// 从实际逆投影派生的两轴和像素中心求齐次视线分子. 按二的幂缩放后保留长度及竖直投影的低位.
bool PreparePerspectiveFogRay(ivec2 offset, out PerspectiveFogRay ray)
{
    vec2 x = AddFogParts(screenControls.rayCenterX,
                         MultiplyFogParts(vec2(float(offset.x), 0.0), screenControls.rayStepX));
    vec2 y = AddFogParts(screenControls.rayCenterY,
                         MultiplyFogParts(vec2(float(offset.y), 0.0), screenControls.rayStepY));
    float largest = max(1.0, max(abs(x.x), abs(y.x)));
    if (isinf(largest))
    {
        return false;
    }
    frexp(largest, ray.scaleExponent);
    ivec2 exponent = ivec2(-ray.scaleExponent);
    x = ldexp(x, exponent);
    y = ldexp(y, exponent);
    vec2 z = vec2(ldexp(-1.0, -ray.scaleExponent), 0.0);

    vec2 squared = AddFogParts(MultiplyFogParts(x, x), MultiplyFogParts(y, y));
    ray.scaledLength = SqrtFogParts(AddFogParts(squared, MultiplyFogParts(z, z)));
    vec3 up = screenControls.worldUpAndLogBaseDensity.xyz;
    vec3 upLow = screenControls.worldUpLow;
    vec2 height = AddFogParts(MultiplyFogParts(x, vec2(up.x, upLow.x)),
                             MultiplyFogParts(y, vec2(up.y, upLow.y)));
    height = AddFogParts(height, MultiplyFogParts(z, vec2(up.z, upLow.z)));
    ray.rise = DivideFogParts(height, ray.scaledLength);
    return true;
}

// 给 D32 恢复的齐次 W 使用同一个尺度. W 为零的无限远沿用有限雾程.
vec2 PerspectiveSurfaceDistance(float depth, PerspectiveFogRay ray, vec2 maxDistance)
{
    ivec2 exponent = ivec2(-ray.scaleExponent);
    vec2 scale = ldexp(screenControls.inverseDepthScale, exponent);
    vec2 bias = ldexp(screenControls.inverseDepthBias, exponent);
    vec2 inverseDepth = AddFogParts(MultiplyFogParts(vec2(depth, 0.0), scale), bias);
    return inverseDepth.x > 0.0 ? DivideFogParts(ray.scaledLength, inverseDepth) : maxDistance;
}

// 横向高度和下降位移都可能抵消参考高度. 从像素中心到相消完成均保留乘积和累加的余量.
float DenseEndpointHeight(ivec2 offset, vec2 distance, vec2 rise)
{
    vec2 height = screenControls.referenceHeight;
    if (screenControls.orthographic != 0u)
    {
        height = AddFogParts(height, MultiplyFogParts(vec2(float(offset.x), 0.0), screenControls.orthoHeightStepX));
        height = AddFogParts(height, MultiplyFogParts(vec2(float(offset.y), 0.0), screenControls.orthoHeightStepY));
    }
    if (rise.x < 0.0)
    {
        height = AddFogParts(height, MultiplyFogParts(distance, rise));
    }
    return height.x;
}

// 从更稠密端积分, 上行与下行使用同一非负的 q. 对数域避免指数密度与短雾程相乘时溢出.
vec3 ScatterInFog(vec3 source, ivec2 offset, vec2 distance, vec2 rise)
{
    float k = screenControls.heightFalloff;
    float logDistance = log(distance.x);
    float logBaseDensity = screenControls.worldUpAndLogBaseDensity.w;
    float logTau = logBaseDensity + logDistance;
    if (k > 0.0)
    {
        float denseHeight = DenseEndpointHeight(offset, distance, rise);
        float logMean = rise.x == 0.0 ? 0.0 : LogMeanDensity(log(k) + log(abs(rise.x)) + logDistance);
        logTau = fma(-k, denseHeight, logBaseDensity) + (logDistance + logMean);
    }
    // exp(4) 的光学厚度已使最大半精度表面色低于最小可表示贡献.
    float tau = exp(min(logTau, 4.0));
    float transmission = exp(-tau);
    // 极薄雾避免用 1 减近 1 的值. 即使很小的散射权重在高曝光时也可能可见.
    float logWeight = logTau < -8.0 ? logTau - 0.5 * tau : log(1.0 - transmission);
    vec3 scatter = exp(min(screenControls.logScatterAndDistance.xyz + logWeight, vec3(log(2.0 * HalfMax))));
    vec3 finiteSource = mix(clamp(source, -HalfMax, HalfMax), vec3(0.0), isnan(source));
    return clamp(transmission * finiteSource + scatter, -HalfMax, HalfMax);
}

void main()
{
    ivec2 pixel = ivec2(gl_FragCoord.xy);
    vec4 surface = texelFetch(screenColor, pixel, 0);
    outColor = surface;
    uvec4 rect = screenControls.renderRect;
    if (!ContainsScreenPixel(pixel, rect))
    {
        return;
    }

    // 像素中心到矩形中心的半像素整数差, XY 符号与偏移已经编码在实际投影系数中.
    ivec2 offset = 2 * (pixel - ivec2(rect.xy)) + 1 - ivec2(rect.zw);
    bool ortho = screenControls.orthographic != 0u;
    vec2 rise = -vec2(screenControls.worldUpAndLogBaseDensity.z, screenControls.worldUpLow.z);
    PerspectiveFogRay ray;
    if (!ortho)
    {
        if (!PreparePerspectiveFogRay(offset, ray))
        {
            return;
        }
        rise = ray.rise;
    }
    vec2 distance = vec2(screenControls.logScatterAndDistance.w, screenControls.maxDistanceLow);
    // alpha 区分背景和同为 raw zero 的有效有限远面. 无限远点不可重建时沿同一视线取最大雾程.
    if (surface.a > 0.0)
    {
        float depth = texelFetch(screenDepth, pixel, 0).r;
        vec2 surfaceDistance;
        if (ortho)
        {
            // Reverse-Z 的 1 为近面. 在原深度与跨度上直接计算相对近面的行程及余量.
            vec2 fractionalDistance = AddFogParts(vec2(1.0, 0.0), vec2(-depth, 0.0));
            surfaceDistance = MultiplyFogParts(fractionalDistance, screenControls.orthoSpan);
        }
        else
        {
            surfaceDistance = PerspectiveSurfaceDistance(depth, ray, distance);
        }
        if (surfaceDistance.x < distance.x || (surfaceDistance.x == distance.x && surfaceDistance.y < distance.y))
        {
            distance = surfaceDistance;
        }
    }
    if (distance.x > 0.0)
    {
        outColor.rgb = ScatterInFog(surface.rgb, offset, distance, rise);
    }
}
