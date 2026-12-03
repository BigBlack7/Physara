#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
// 对每个局部接收像素写二值主方向光可见性. 图中的 R8 附件与基础深度共用同一有效宽高.
#include <Interface/Fragment.glsl>
#include <Source/ScreenSpace/Reconstruction.glsl>
#include <Source/ScreenSpace/DepthHierarchy.glsl>

// 算术容差按参与运算的深度差计. D32 存储误差单独取样本位置的实际 FP32 间距.
const float DifferenceRoundoff = 2.0 * 1.1920928955078125e-7;

// 返回该非负深度到下一可表示 FP32 值的间距, 单位是 raw depth.
float DepthSpacing(float depth)
{
    depth = abs(depth);
    return uintBitsToFloat(floatBitsToUint(depth) + 1u) - depth;
}

// 越界与无覆盖均返回层级哨兵. 连续性检查只能使用同一有效矩形内的实测深度.
float ReadNeighborDepth(ivec2 pixel, uvec4 rect)
{
    return ContainsScreenPixel(pixel, rect) ? texelFetch(screenDepth, pixel, 0).r : NoHierarchyDepth;
}

// 投影平面的 raw depth 沿任一直线线性. 三个实覆盖样本用相邻差验证斜率, 并给出舍入上界.
bool TryDepthSlope(float first, float middle, float last, out vec2 slope)
{
    if (!HasHierarchyDepth(first) || !HasHierarchyDepth(middle) || !HasHierarchyDepth(last))
    {
        return false;
    }
    float before = middle - first;
    float after = last - middle;
    float ends = 0.5 * (DepthSpacing(first) + DepthSpacing(last));
    float arithmetic = DifferenceRoundoff * (abs(before) + abs(after));
    slope = vec2(0.5 * (last - first), 0.5 * (ends + arithmetic));
    return abs(before - after) <= ends + DepthSpacing(middle) + arithmetic;
}

// 优先用跨中心的三个样本. 缺一侧或遇到轮廓时, 只有唯一连续的一侧能提供斜率.
bool TryContactDepthSlope(ivec2 pixel, ivec2 axis, float center, uvec4 rect, out vec2 slope)
{
    float before = ReadNeighborDepth(pixel - axis, rect);
    float after = ReadNeighborDepth(pixel + axis, rect);
    if (TryDepthSlope(before, center, after, slope))
    {
        return true;
    }

    vec2 beforeSlope;
    vec2 afterSlope;
    bool beforeContinuous = TryDepthSlope(ReadNeighborDepth(pixel - 2 * axis, rect), before, center, beforeSlope);
    bool afterContinuous = TryDepthSlope(center, after, ReadNeighborDepth(pixel + 2 * axis, rect), afterSlope);
    if (beforeContinuous == afterContinuous)
    {
        return false;
    }
    slope = beforeContinuous ? beforeSlope : afterSlope;
    return true;
}

const int ContactStencilSide = 5;
const int ContactStencilSamples = ContactStencilSide * ContactStencilSide;
const int ContactStencilCenter = ContactStencilSamples / 2;
const float ContactFitSubpixel = 1.0 / 256.0;

ivec2 ContactStencilOffset(int index)
{
    return ivec2(index % ContactStencilSide, index / ContactStencilSide) - ContactStencilSide / 2;
}

// 按候选格的实际齐次深度, 将接触距离与厚度之和投影成两侧的相对 raw depth 范围.
vec2 ContactLayerOffsets(float depth, float surfaceW)
{
    vec4 projection = contactControls.renderClipFromView[2];
    float reach = contactControls.directionDistance.w + contactControls.biasThickness.y;
    float wOffset = projection.w * reach;
    float numerator = reach * fma(-projection.w, depth, projection.z);
    float frontW = surfaceW + wOffset;
    // 接触尺度可越过透视眼平面. 此时整个更近的有效深度区间都有资格进入拟合.
    return vec2(-numerator / (surfaceW - wOffset), frontW > 0.0 ? numerator / frontW : 1.0);
}

// 窄面可能只沿斜向格点留下覆盖. 以中心格为锚, 先排除接触尺度外的前后层, 再验证局部平面.
// 返回的两个分量分别是亚像素位置的深度修正与估计误差. 深度范围内的点仍须满足拟合残差.
bool TrySparseDepthCorrection(ivec2 pixel, vec2 offset, float depth, float surfaceW, uvec4 rect,
                              out vec2 correction)
{
    vec2 layerOffsets = ContactLayerOffsets(depth, surfaceW);
    float measured[ContactStencilSamples];
    vec3 moments = vec3(0.0);
    vec2 projected = vec2(0.0);
    int covered = 0;
    for (int i = 0; i < ContactStencilSamples; ++i)
    {
        ivec2 delta = ContactStencilOffset(i);
        float sampleDepth = i == ContactStencilCenter ? depth : ReadNeighborDepth(pixel + delta, rect);
        float depthOffset = sampleDepth - depth;
        bool inLayer = HasHierarchyDepth(sampleDepth) && depthOffset >= layerOffsets.x && depthOffset <= layerOffsets.y;
        measured[i] = inLayer ? sampleDepth : NoHierarchyDepth;
        if (inLayer)
        {
            vec2 p = vec2(delta);
            moments += vec3(p.x * p.x, p.x * p.y, p.y * p.y);
            projected += p * depthOffset;
            ++covered;
        }
    }

    float area = moments.x * moments.z - moments.y * moments.y;
    float span = moments.x + moments.z;
    if (covered < (area > 0.0 ? 4 : 3) || span == 0.0)
    {
        return false;
    }
    // 共线支持只能核对位于该线上的投影点. 给投影计算保留 FP32 舍入余量.
    if (area == 0.0)
    {
        mat2 support = mat2(moments.x, moments.y, moments.y, moments.z) / span;
        vec2 supported = support * offset;
        vec2 arithmetic = DifferenceRoundoff * (abs(offset) + abs(supported));
        if (any(greaterThan(abs(offset - supported), arithmetic)))
        {
            return false;
        }
    }
    // 非共线拟合需多于定平面所需的样本数, 以便验证连续性.
    mat2 solve = area > 0.0 ? mat2(moments.z, -moments.y, -moments.y, moments.x) / area : mat2(1.0) / span;
    vec2 gradient = solve * projected;
    vec2 error = vec2(0.0);
    vec2 centerWeights = vec2(0.0);
    for (int i = 0; i < ContactStencilSamples; ++i)
    {
        if (i != ContactStencilCenter && HasHierarchyDepth(measured[i]))
        {
            vec2 weight = solve * vec2(ContactStencilOffset(i));
            error += 0.5 * abs(weight) * DepthSpacing(measured[i]);
            centerWeights += weight;
        }
    }
    float centerError = 0.5 * DepthSpacing(depth);
    error += abs(centerWeights) * centerError;

    // 栅格插值可使同一平面跨三角形有细小偏差. 用斜率把固定屏幕范围换成局部深度余量.
    float rasterAllowance = ContactFitSubpixel * (abs(gradient.x) + abs(gradient.y));
    float fitResidual = 0.0;
    for (int i = 0; i < ContactStencilSamples; ++i)
    {
        if (i != ContactStencilCenter && HasHierarchyDepth(measured[i]))
        {
            vec2 p = vec2(ContactStencilOffset(i));
            float actual = measured[i] - depth;
            float predicted = dot(p, gradient);
            float tolerance = centerError + 0.5 * DepthSpacing(measured[i]) + dot(abs(p), error) +
                DifferenceRoundoff * (abs(actual) + abs(predicted));
            float residual = max(0.0, abs(actual - predicted) - tolerance);
            if (residual > rasterAllowance)
            {
                return false;
            }
            fitResidual = max(fitResidual, residual);
        }
    }
    correction = vec2(dot(offset, gradient), dot(abs(offset), error) + fitResidual);
    return true;
}

// 中心到投影点的位移须有对应方向支持. 无法证明亚像素位置的表面时, 候选保持中性.
bool TryContactDepthCorrection(ivec2 pixel, vec2 offset, float depth, float surfaceW, uvec4 rect,
                               out vec2 correction)
{
    vec2 slopeX = vec2(0.0);
    vec2 slopeY = vec2(0.0);
    bool hasX = offset.x == 0.0 || TryContactDepthSlope(pixel, ivec2(1, 0), depth, rect, slopeX);
    bool hasY = offset.y == 0.0 || TryContactDepthSlope(pixel, ivec2(0, 1), depth, rect, slopeY);
    if (hasX && hasY)
    {
        correction = vec2(dot(offset, vec2(slopeX.x, slopeY.x)), dot(abs(offset), vec2(slopeX.y, slopeY.y)));
        return true;
    }
    return surfaceW > 0.0 && TrySparseDepthCorrection(pixel, offset, depth, surfaceW, rect, correction);
}

// 消去两点共有的投影常量. 度量差为 (dSurface - dRay) * wRay / (Pzz - Pwz * dSurface).
// 对正交是深度差乘远近面跨度, 对透视保留实际齐次分母. 无法重建时返回无命中哨兵.
float ContactGapMeters(float depth, float depthGap, float rayW)
{
    vec4 depthProjection = contactControls.renderClipFromView[2];
    float scale = fma(-depthProjection.w, depth, depthProjection.z);
    return scale > 0.0 ? (depthGap / scale) * rayW : -1.0;
}

bool InContactThickness(float gapMeters)
{
    return gapMeters > 0.0 && gapMeters <= contactControls.biasThickness.y;
}

// 中心候选进入米制厚度带后才读取邻格. 先减接收格深度, 避免在接近 1 的 raw depth 上丢失步进差.
bool MatchesContact(ivec2 pixel, vec2 texel, float receiverDepth, float rayDelta, float rayW, uvec4 rect)
{
    float depth = texelFetch(screenDepth, pixel, 0).r;
    precise float sampleDelta = depth - receiverDepth;
    precise float centerGap = sampleDelta - rayDelta;
    float centerGapMeters = HasHierarchyDepth(depth) ? ContactGapMeters(depth, centerGap, rayW) : -1.0;
    if (!InContactThickness(centerGapMeters))
    {
        return false;
    }

    vec2 offset = texel - (vec2(pixel) + 0.5);
    float surfaceW = fma(contactControls.renderClipFromView[2].w, centerGapMeters, rayW);
    vec2 correction;
    if (!TryContactDepthCorrection(pixel, offset, depth, surfaceW, rect, correction))
    {
        return false;
    }
    float alignedDepth = depth + correction.x;
    precise float alignedGap = centerGap + correction.x;
    float quantization = 0.5 * (DepthSpacing(receiverDepth) + DepthSpacing(depth)) + correction.y;
    float arithmetic = DifferenceRoundoff * (abs(sampleDelta) + abs(rayDelta) + abs(correction.x));
    return alignedDepth >= 0.0 && alignedDepth <= 1.0 && alignedGap > quantization + arithmetic &&
        InContactThickness(ContactGapMeters(alignedDepth, alignedGap, rayW));
}

// 像素与基础级都从有效矩形起点计. 用当前采样投影测试半开图像边界和 Reverse-Z 裁剪体.
float TraceContact(ivec2 origin)
{
    uvec4 rect = uvec4(0u, 0u, contactControls.extentSteps.xy);
    float receiverDepth = texelFetch(screenDepth, origin, 0).r;
    vec3 receiver;
    if (!HasHierarchyDepth(receiverDepth) ||
        !TryScreenViewPosition(contactControls.viewFromRenderClip * ScreenSampleClip(origin, receiverDepth, rect), receiver))
    {
        return 1.0;
    }
    vec4 receiverClip = contactControls.renderClipFromView * vec4(receiver, 1.0);
    // 以实际 D32 样本固定起点的 z/w. 每步从齐次位移算深度增量, 避免相近的绝对投影深度再次相减.
    receiverClip.z = receiverDepth * receiverClip.w;
    vec4 lightClip = contactControls.renderClipFromView * vec4(contactControls.directionDistance.xyz, 0.0);
    uint steps = contactControls.extentSteps.z;
    // 取偏移至最大距离之间各段的右端点. 离开裁剪体或有效矩形后, 余下直线段不再取样.
    for (uint step = 1u; step <= steps; ++step)
    {
        float distanceMeters =
            mix(contactControls.biasThickness.x, contactControls.directionDistance.w, float(step) / float(steps));
        vec4 move = lightClip * distanceMeters;
        vec4 clip = receiverClip + move;
        if (!(clip.w > 0.0 && clip.z >= 0.0 && clip.z <= clip.w) || any(isnan(clip)) || any(isinf(clip)))
        {
            break;
        }
        vec2 uv = (clip.xy / clip.w) * vec2(0.5, -0.5) + vec2(0.5);
        vec2 texel = uv * vec2(rect.zw);
        if (!all(greaterThanEqual(texel, vec2(0.0))) || !all(lessThan(texel, vec2(rect.zw))))
        {
            break;
        }
        ivec2 samplePixel = ivec2(texel);
        float rayDelta = fma(-receiverDepth, move.w, move.z) / clip.w;
        if (samplePixel != origin && MatchesContact(samplePixel, texel, receiverDepth, rayDelta, clip.w, rect))
        {
            return 0.0;
        }
    }
    return 1.0;
}

void main()
{
    outColor = vec4(TraceContact(ivec2(gl_FragCoord.xy)));
}
