#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#include <Interface/Fragment.glsl>
#include "DepthOfFieldCommon.glsl"

// 当前全分辨率像素对应的四个半分辨率抽头. first 可落在边界外, 读纹理时才按 last 裁剪.
struct DofReconstruction
{
    ivec2 first;
    ivec2 last;
    vec2 fraction;
};

// 两轴按半分辨率实心格的中心重建, 末尾单像素格的间距较短.
DofReconstruction DofHalfReconstruction(ivec2 local)
{
    vec2 lastCenter = DofLastHalfCenter();
    vec2 center = min((vec2(local) + 0.5) * 0.5 - 0.5, lastCenter);
    ivec2 first = ivec2(floor(center));
    return DofReconstruction(first, DofHalfExtent() - 1,
        fract(center) / clamp(lastCenter - vec2(first), vec2(0.75), vec2(1.0)));
}

// 同一抽头的深度、预乘色与覆盖一起参与插值. 可见色的分母由使用该层的合成分支决定.
vec4 DofReconstructLayer(DofReconstruction footprint, float receiver, bool farLayer)
{
    vec4 color = vec4(0.0);
    for (int y = 0; y < 2; ++y)
    {
        for (int x = 0; x < 2; ++x)
        {
            ivec2 tap = clamp(footprint.first + ivec2(x, y), ivec2(0), footprint.last);
            float weight = (x == 0 ? 1.0 - footprint.fraction.x : footprint.fraction.x) *
                           (y == 0 ? 1.0 - footprint.fraction.y : footprint.fraction.y);
            vec2 depth = texelFetch(gatherDepth, tap, 0).xy;
            if (DofInFront(farLayer ? depth.y : depth.x, receiver))
            {
                color += (farLayer ? texelFetch(farColor, tap, 0) : texelFetch(nearColor, tap, 0)) * weight;
            }
        }
    }
    return color;
}

// 亚半分辨率格的近景按来源中心直接铺到全分辨率 3x3 足迹. 各源以同一核质量分摊色和覆盖.
vec4 DofNearSmall(ivec2 pixel, float receiver, vec2 scale)
{
    ivec2 extent = ivec2(dofControls.renderRect.zw);
    ivec2 origin = ivec2(dofControls.renderRect.xy);
    vec2 inverseScale = 1.0 / scale;
    float maxScale = max(1.0, scale.x);
    float feather = min(inverseScale.x, inverseScale.y);
    vec4 near = vec4(0.0);
    for (int y = -1; y <= 1; ++y)
    {
        for (int x = -1; x <= 1; ++x)
        {
            ivec2 tap = pixel + ivec2(x, y);
            if (!DofInside(tap, extent))
            {
                continue;
            }
            vec2 optics = texelFetch(cocDepth, tap, 0).xy;
            float longest = -optics.x * maxScale;
            if (longest <= DofMinRadius || longest >= DofNearHalfRadius || !DofInFront(optics.y, receiver))
            {
                continue;
            }
            float radius = min(longest, DofNearFullRadius) / maxScale;
            float kernel = DofApertureWeight(radius, length(vec2(x, y) * inverseScale), feather);
            if (kernel > 0.0)
            {
                float share = DofNearBlurWeight(longest) * (1.0 - DofNearHalfWeight(longest));
                float weight = share * kernel / DofApertureMass3x3(radius, inverseScale);
                near += vec4(DofFiniteColor(texelFetch(sourceHdr, origin + tap, 0).rgb), 1.0) * weight;
            }
        }
    }
    return near;
}

const float DofDiagonal = 0.70710678;
const int DofBackdropTangentPixels = 2;
const vec2 DofBackdropDirections[8] = vec2[8](vec2(1, 0), vec2(-1, 0), vec2(0, 1), vec2(0, -1),
    vec2(DofDiagonal), vec2(-DofDiagonal), vec2(-DofDiagonal, DofDiagonal), vec2(DofDiagonal, -DofDiagonal));

// 双向比较沿用 Reverse-Z 容差, 参考值是候选所在位置的表面深度.
bool DofSameRearDepth(float sampleDepth, float rearDepth)
{
    return DofInFront(sampleDepth, rearDepth) && DofInFront(rearDepth, sampleDepth);
}

// raw 和 radius 对应露出像素, slope 的两个分量是每个渲染像素的 raw 深度增量.
struct DofBackdropDepth
{
    ivec2 pixel;
    float raw;
    vec2 slope;
    float radius;
};

// 只用有有限视深且位于近层之后的几何拟合平面. CoC 过渡不划分表面.
bool DofRearGeometry(float raw, float receiver)
{
    return raw >= 0.0 && raw <= 1.0 && (raw > 0.0 || dofControls.finiteFar != 0u) &&
           !DofInFront(raw, receiver);
}

float DofRearRaw(ivec2 tap, ivec2 extent, float receiver)
{
    if (!DofInside(tap, extent))
    {
        return DofBackground;
    }
    float raw = texelFetch(cocDepth, tap, 0).y;
    return DofRearGeometry(raw, receiver) ? raw : DofBackground;
}

// 在一条栅格轴上用三个连续几何样点检查 raw 深度的一阶差分. 跨轮廓的居中差分失配时再试单侧.
bool DofRearSlope(ivec2 anchor, ivec2 axis, ivec2 extent, float raw, float receiver, out float slope)
{
    float before = DofRearRaw(anchor - axis, extent, receiver);
    float after = DofRearRaw(anchor + axis, extent, receiver);
    if (before >= 0.0 && after >= 0.0 && DofSameRearDepth(after, 2.0 * raw - before))
    {
        slope = 0.5 * (after - before);
        return true;
    }
    for (int direction = -1; direction <= 1; direction += 2)
    {
        float adjacent = direction < 0 ? before : after;
        if (adjacent < 0.0)
        {
            continue;
        }
        float second = DofRearRaw(anchor + 2 * direction * axis, extent, receiver);
        if (second >= 0.0 && DofSameRearDepth(second, 2.0 * adjacent - raw))
        {
            slope = float(direction) * (adjacent - raw);
            return true;
        }
    }
    slope = 0.0;
    return false;
}

// 透视平面的 raw 深度在栅格上呈仿射变化. 投影成功后重算接收位置的半径, 否则保留抽头的深度和半径.
DofBackdropDepth DofBackdropDepthAtPixel(ivec2 pixel, ivec2 anchor, ivec2 extent, vec2 optics,
                                        float receiver, float focusLimit)
{
    DofBackdropDepth depth = DofBackdropDepth(pixel, optics.y, vec2(0.0), optics.x);
    vec2 slope;
    if (DofRearGeometry(optics.y, receiver) &&
        DofRearSlope(anchor, ivec2(1, 0), extent, optics.y, receiver, slope.x) &&
        DofRearSlope(anchor, ivec2(0, 1), extent, optics.y, receiver, slope.y))
    {
        float projected = optics.y + dot(slope, vec2(pixel - anchor));
        if (DofRearGeometry(projected, receiver))
        {
            float radius = DofRadiusAtDepth(projected);
            if (radius >= -focusLimit)
            {
                depth.raw = projected;
                depth.slope = slope;
                depth.radius = radius;
            }
        }
    }
    return depth;
}

bool DofSameBackdropColor(vec3 first, vec3 second)
{
    // 在同一预曝光域比较完整颜色, 相对容差涵盖工作色的半精度量化.
    const float colorTolerance = 1.0 / 256.0;
    return all(lessThanEqual(abs(first - second), colorTolerance * max(first, second)));
}

// alpha 只标记此样点能否为参考后景提供颜色, 清晰 HDR 自带的覆盖由最终合成处理.
vec4 DofBackdropTap(ivec2 tap, ivec2 extent, ivec2 origin, DofBackdropDepth depth, float receiver)
{
    if (!DofInside(tap, extent))
    {
        return vec4(0.0);
    }
    float expected = depth.raw + dot(depth.slope, vec2(tap - depth.pixel));
    float raw = texelFetch(cocDepth, tap, 0).y;
    if ((depth.raw >= 0.0 && !(expected >= 0.0 && expected <= 1.0)) ||
        !DofSameRearDepth(raw, expected) || DofInFront(raw, receiver))
    {
        return vec4(0.0);
    }
    return vec4(DofFiniteColor(texelFetch(sourceHdr, origin + tap, 0).rgb), 1.0);
}

bool DofBackdropTapsAgree(vec4 first, vec4 second)
{
    return first.a > 0.0 && second.a > 0.0 && DofSameBackdropColor(first.rgb, second.rgb);
}

// 每个色块保留实际同色抽头的位置. 中心与切向样点相隔至少两像素, 一个孤立 2x2 亮斑只能命中一点.
vec4 DofBackdropPatch(ivec2 tap, ivec2 tangent, ivec2 extent, ivec2 origin, DofBackdropDepth depth,
                      float receiver, out ivec4 support)
{
    ivec2 offset = tap - depth.pixel;
    vec4 center = DofBackdropTap(tap, extent, origin, depth, receiver);
    vec4 first = DofBackdropTap(tap + tangent, extent, origin, depth, receiver);
    if (DofBackdropTapsAgree(center, first))
    {
        support = ivec4(offset, offset + tangent);
        return 0.5 * (center + first);
    }
    vec4 second = DofBackdropTap(tap - tangent, extent, origin, depth, receiver);
    if (DofBackdropTapsAgree(center, second))
    {
        support = ivec4(offset, offset - tangent);
        return 0.5 * (center + second);
    }
    support = ivec4(offset + tangent, offset - tangent);
    return DofBackdropTapsAgree(first, second) ? 0.5 * (first + second) : vec4(0.0);
}

// 记录穿过露出像素的横轴上能取得的 x, 以及横轴两侧样点的 x/|y| 范围.
void DofAddBackdropSupport(inout vec2 spans[3], ivec2 offset)
{
    int side = sign(offset.y) + 1;
    float x = float(offset.x) / float(max(abs(offset.y), 1));
    spans[side] = vec2(min(spans[side].x, x), max(spans[side].y, x));
}

// 两侧点对与横轴交点的 x 符号由两点的 x/|y| 之和决定. 这里只比较符号, 零也算落在凸包边界上.
bool DofBackdropCoversPixel(vec2 spans[3])
{
    vec2 bounds = spans[1];
    if (spans[0].x <= spans[0].y && spans[2].x <= spans[2].y)
    {
        vec2 crossings = spans[0] + spans[2];
        bounds = vec2(min(bounds.x, crossings.x), max(bounds.y, crossings.y));
    }
    return bounds.x <= 0.0 && bounds.y >= 0.0;
}

// 近景可能正好挡住一侧的环上中心. 用切向查找距离内的同层同色样点补足空间证据.
bool DofConfirmBackdropCoverage(vec2 spans[3], ivec2 pixel, ivec2 extent, ivec2 origin,
                               DofBackdropDepth depth, float receiver, vec3 color)
{
    if (DofBackdropCoversPixel(spans))
    {
        return true;
    }
    for (int y = -DofBackdropTangentPixels; y <= DofBackdropTangentPixels; ++y)
    {
        for (int x = -DofBackdropTangentPixels; x <= DofBackdropTangentPixels; ++x)
        {
            if (x == 0 && y == 0)
            {
                continue;
            }
            ivec2 offset = ivec2(x, y);
            vec4 sampleColor = DofBackdropTap(pixel + offset, extent, origin, depth, receiver);
            if (sampleColor.a > 0.0 && DofSameBackdropColor(color, sampleColor.rgb))
            {
                DofAddBackdropSupport(spans, offset);
                if (DofBackdropCoversPixel(spans))
                {
                    return true;
                }
            }
        }
    }
    return false;
}

// 多个方向均有局部同色证据时才估计共有底色, 避免一组离散高亮占据方向中心.
vec4 DofBackdropBase(ivec2 pixel, vec2 axes, DofBackdropDepth depth, float receiver)
{
    const int directionCount = DofBackdropDirections.length();
    const int sampleLimit = 2 * directionCount;
    ivec2 extent = ivec2(dofControls.renderRect.zw);
    ivec2 origin = ivec2(dofControls.renderRect.xy);
    vec3 colors[sampleLimit];
    ivec4 supports[sampleLimit];
    uint present = 0u;
    vec3 candidate = vec3(0.0);
    int votes = 0;
    for (int i = 0; i < sampleLimit; ++i)
    {
        int direction = i % directionCount;
        vec2 radial = DofBackdropDirections[direction] * axes;
        bool inner = i < directionCount;
        ivec2 offset = ivec2(round(radial * (inner ? 0.5 : 1.0)));
        // 略过中心、压成轴向的对角抽头及两圈舍入到同一像素的重复抽头.
        if (all(equal(offset, ivec2(0))) || (direction >= 4 && any(equal(offset, ivec2(0)))) ||
            (inner && all(equal(offset, ivec2(round(radial))))))
        {
            continue;
        }
        ivec2 tangent = DofBackdropTangentPixels * ivec2(-sign(offset.y), sign(offset.x));
        ivec4 support;
        vec4 backdrop = DofBackdropPatch(pixel + offset, tangent, extent, origin, depth, receiver, support);
        if (backdrop.a == 0.0)
        {
            continue;
        }
        present |= 1u << i;
        colors[i] = backdrop.rgb;
        supports[i] = support;
        // 抵消不同颜色的票数只产生候选, 颜色相似性有容差, 须再用实际样点确认.
        if (votes == 0)
        {
            candidate = backdrop.rgb;
        }
        votes += DofSameBackdropColor(candidate, backdrop.rgb) ? 1 : -1;
    }

    vec3 sum = vec3(0.0);
    int matches = 0;
    uint directions = 0u;
    const vec2 emptySpan = vec2(1.0, -1.0) * (float(DofMaxRadiusPixels) + float(DofBackdropTangentPixels + 1));
    vec2 spans[3] = vec2[3](emptySpan, emptySpan, emptySpan);
    for (int i = 0; i < sampleLimit; ++i)
    {
        if ((present & (1u << i)) != 0u && DofSameBackdropColor(candidate, colors[i]))
        {
            sum += colors[i];
            ++matches;
            directions |= 1u << (i % directionCount);
            DofAddBackdropSupport(spans, supports[i].xy);
            DofAddBackdropSupport(spans, supports[i].zw);
        }
    }
    // 两圈的同向色块只计一个方向. 同色抽头还须围住露出位置, 才能跨轮廓恢复共有底色.
    return 2 * matches > bitCount(present) && bitCount(directions) >= 3 &&
        DofConfirmBackdropCoverage(spans, pixel, extent, origin, depth, receiver, candidate)
        ? vec4(sum / float(matches), 1.0) : vec4(0.0);
}

float DofFarBlurWeight(float radius)
{
    return smoothstep(DofMinRadius, 1.5, radius);
}

// far.rgb 已乘覆盖. 接收位置的 CoC 决定 weight, 底色只填充 1 - weight * far.a 的份额.
vec3 DofBlendFar(vec3 base, vec4 far, float weight)
{
    return base * (1.0 - weight * far.a) + far.rgb * weight;
}

// 外圈只提供参照. 所有候选都先投到同一露出位置, 再按该处的 Reverse-Z 深度判断前后.
vec3 DofNearBackdrop(ivec2 pixel, DofReconstruction footprint, vec2 receiver, vec2 scale, vec3 fallback)
{
    const int directionCount = DofBackdropDirections.length();
    const float noDepth = DofBackground - 1.0;
    ivec2 extent = ivec2(dofControls.renderRect.zw);
    // 后景深度和底色在每轴至少查找一格. 近源颜色和覆盖的散开范围仍由实际 CoC 决定.
    vec2 axes = max(-receiver.x * scale, vec2(1.0));
    float maxScale = max(1.0, scale.x);
    float focusLimit = DofMinRadius / maxScale;
    DofBackdropDepth candidates[directionCount];
    int candidateCount = 0;
    int nearestIndex = 0;
    float nearestRaw = noDepth;
    for (int i = 0; i < directionCount; ++i)
    {
        ivec2 tap = pixel + ivec2(round(DofBackdropDirections[i] * axes));
        if (!DofInside(tap, extent))
        {
            continue;
        }
        vec2 optics = texelFetch(cocDepth, tap, 0).xy;
        if (optics.x >= -focusLimit && !DofInFront(optics.y, receiver.y))
        {
            DofBackdropDepth depth = DofBackdropDepthAtPixel(pixel, tap, extent, optics, receiver.y, focusLimit);
            if (depth.raw > nearestRaw)
            {
                nearestIndex = candidateCount;
                nearestRaw = depth.raw;
            }
            candidates[candidateCount++] = depth;
        }
    }
    if (candidateCount == 0)
    {
        return fallback;
    }

    DofBackdropDepth nearestDepth = candidates[nearestIndex];
    float nearestBlend = DofFarBlurWeight(nearestDepth.radius * maxScale);
    vec4 nearestFar = nearestBlend > 0.0 ? DofReconstructLayer(footprint, nearestDepth.raw, true) : vec4(0.0);
    // 只有露出位置最前的候选能用满覆盖的局部远层直接结算. 部分覆盖仍须确认底色.
    if (nearestBlend == 1.0 && nearestFar.a >= 1.0)
    {
        return DofFiniteColor(nearestFar.rgb / nearestFar.a);
    }

    vec4 backdrop = DofBackdropBase(pixel, axes, nearestDepth, receiver.y);
    if (backdrop.a > 0.0)
    {
        return DofBlendFar(backdrop.rgb, nearestFar, nearestBlend);
    }

    // 部分覆盖的局部远层不能确认清晰底色. 继续按露出位置的深度比较有空间支持的表面.
    vec3 tried[directionCount];
    tried[0] = vec3(nearestDepth.raw, nearestDepth.slope);
    int triedCount = 1;
    float bestDepth = noDepth;
    float bestBlend = 0.0;
    for (int i = 0; i < candidateCount; ++i)
    {
        DofBackdropDepth depth = candidates[i];
        if (i == nearestIndex || depth.raw <= bestDepth)
        {
            continue;
        }
        vec3 model = vec3(depth.raw, depth.slope);
        bool duplicate = false;
        for (int j = 0; j < triedCount; ++j)
        {
            if (all(equal(model, tried[j])))
            {
                duplicate = true;
                break;
            }
        }
        if (duplicate)
        {
            continue;
        }
        tried[triedCount++] = model;
        vec4 candidate = DofBackdropBase(pixel, axes, depth, receiver.y);
        if (candidate.a > 0.0)
        {
            bestDepth = depth.raw;
            bestBlend = DofFarBlurWeight(depth.radius * maxScale);
            backdrop = candidate;
        }
    }
    if (backdrop.a > 0.0)
    {
        // 用露出位置已确认的后景决定接收深度及过渡权重. 同一组局部远层抽头只合成一次.
        vec4 far = bestBlend > 0.0 ? DofReconstructLayer(footprint, bestDepth, true) : vec4(0.0);
        return DofBlendFar(backdrop.rgb, far, bestBlend);
    }

    // 底色搜索无结果时, 按局部覆盖归一估计远层颜色. 过渡的其余份额取调用方传入的原位色.
    float filteredDepth = nearestFar.a > 0.0 ? nearestDepth.raw : noDepth;
    vec4 filtered = nearestFar;
    float blend = nearestBlend;
    for (int i = 0; i < candidateCount; ++i)
    {
        DofBackdropDepth depth = candidates[i];
        float weight = DofFarBlurWeight(depth.radius * maxScale);
        if (i == nearestIndex || depth.raw <= filteredDepth || weight <= 0.0)
        {
            continue;
        }
        vec4 far = DofReconstructLayer(footprint, depth.raw, true);
        if (far.a > 0.0)
        {
            filteredDepth = depth.raw;
            filtered = far;
            blend = weight;
        }
    }
    return filtered.a > 0.0 ? mix(fallback, DofFiniteColor(filtered.rgb / filtered.a), blend) : fallback;
}

void main()
{
    ivec2 pixel = ivec2(gl_FragCoord.xy);
    vec4 sharp = texelFetch(sourceHdr, pixel, 0);
    ivec2 local = pixel - ivec2(dofControls.renderRect.xy);
    if (!DofInside(local, ivec2(dofControls.renderRect.zw)))
    {
        outColor = sharp;
        return;
    }
    vec2 optics = texelFetch(cocDepth, local, 0).xy;
    DofReconstruction footprint = DofHalfReconstruction(local);
    vec2 radiusScale = DofRadiusScale();
    float signedRadius = optics.x * max(1.0, radiusScale.x);
    vec4 near = DofReconstructLayer(footprint, optics.y, false) + DofNearSmall(local, optics.y, radiusScale);
    near /= max(1.0, near.a);

    float farBlend = DofFarBlurWeight(signedRadius);
    vec4 far = farBlend > 0.0 ? DofReconstructLayer(footprint, optics.y, true) : vec4(0.0);
    vec3 base = DofBlendFar(DofFiniteColor(sharp.rgb), far, farBlend);
    // 清晰份额与散开的份额来自同一近源权重. 后景只进入实际透出的部分, 重叠时近层先占覆盖.
    float revealed = max(0.0, DofNearBlurWeight(-signedRadius) - near.a);
    vec3 color = base * (1.0 - near.a - revealed) + near.rgb;
    if (revealed > 0.0)
    {
        // 当前像素属于近表面时, 传入的备用底色仍是该表面的清晰色.
        color += DofNearBackdrop(local, footprint, optics, radiusScale, base) * revealed;
    }
    // alpha 使用 CoC 所配对的当前合成覆盖.
    float coverage = texelFetch(coverageHdr, DofSamplePixel(local), 0).a;
    outColor = vec4(min(color, vec3(DofMaxHdr)), coverage);
}
