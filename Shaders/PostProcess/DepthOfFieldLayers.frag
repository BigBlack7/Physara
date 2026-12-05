#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#include <Interface/Fragment.glsl>
#include "DepthOfFieldCommon.glsl"

// 将宽 CoC 的远层候选预过滤成至多 3x3 个半分辨率格的面积, 只合入与中心层相容的远色.
// 分母覆盖有效图像内的整个候选区域, alpha 随可见远层的实际占比变化.
vec4 DofFarLayer(ivec2 first, ivec2 extent, float minRadius, vec2 border,
                 vec4 sum, float area, inout float depth)
{
    if (any(greaterThan(border, vec2(0.0))))
    {
        const float centerDepth = depth;
        ivec2 grow = 2 * ivec2(ceil(border));
        ivec2 lo = max(first - grow, ivec2(0));
        ivec2 hi = min(first + 2 + grow, extent);
        for (int y = lo.y; y < hi.y; ++y)
        {
            float wy = y < first.y || y >= first.y + 2 ? border.y : 1.0;
            for (int x = lo.x; x < hi.x; ++x)
            {
                bool outerX = x < first.x || x >= first.x + 2;
                if (!outerX && y >= first.y && y < first.y + 2)
                {
                    continue;
                }
                float weight = (outerX ? border.x : 1.0) * wy;
                area += weight;
                ivec2 p = ivec2(x, y);
                vec2 optics = texelFetch(cocDepth, p, 0).xy;
                if (optics.x > minRadius && DofInFront(optics.y, centerDepth))
                {
                    vec3 color = DofFiniteColor(texelFetch(sourceHdr, p + ivec2(dofControls.renderRect.xy), 0).rgb);
                    sum += vec4(color, 1.0) * weight;
                    depth = min(depth, optics.y);
                }
            }
        }
    }
    return sum / area;
}

void main()
{
    // 先从实际 2x2 足迹择取两层各自最前的样点, 再累积同层可相容的颜色和覆盖.
    ivec2 first = 2 * ivec2(gl_FragCoord.xy);
    ivec2 extent = ivec2(dofControls.renderRect.zw);
    // 远层沿用可见尺度. 近源进入半分辨率层后, 按最长轴半径分配这一层的色和覆盖.
    vec2 radiusScale = DofRadiusScale();
    float maxScale = max(1.0, radiusScale.x);
    float minRadius = DofMinRadius / maxScale;
    float halfNearStart = DofNearFullRadius / maxScale;
    vec2 points[4];
    vec2 nearAnchor = vec2(0.0, DofBackground);
    vec2 farAnchor = nearAnchor;
    float sampleCount = 0.0;
    for (int i = 0; i < 4; ++i)
    {
        ivec2 p = first + ivec2(i % 2, i / 2);
        points[i] = vec2(0.0, DofBackground);
        if (DofInside(p, extent))
        {
            ++sampleCount;
            vec2 value = texelFetch(cocDepth, p, 0).xy;
            points[i] = value;
            if (value.x < -halfNearStart && value.y >= nearAnchor.y)
            {
                nearAnchor = value;
            }
            if (value.x > minRadius && value.y >= farAnchor.y)
            {
                farAnchor = value;
            }
        }
    }
    vec4 nearSum = vec4(0.0), farSum = vec4(0.0);
    float nearRadius = 0.0, farRadius = 0.0;
    float nearDepth = 1.0, farDepth = 1.0;
    for (int i = 0; i < 4; ++i)
    {
        vec2 value = points[i];
        bool near = value.x < -halfNearStart && DofInFront(value.y, nearAnchor.y);
        bool far = value.x > minRadius && DofInFront(value.y, farAnchor.y);
        if (near || far)
        {
            ivec2 p = first + ivec2(i % 2, i / 2) + ivec2(dofControls.renderRect.xy);
            vec4 contribution = vec4(DofFiniteColor(texelFetch(sourceHdr, p, 0).rgb), 1.0);
            if (near)
            {
                nearSum += contribution * DofNearHalfWeight(-value.x * maxScale);
                nearRadius = max(nearRadius, -0.5 * value.x);
                nearDepth = min(nearDepth, value.y);
            }
            else
            {
                farSum += contribution;
                farRadius = max(farRadius, 0.5 * value.x);
                farDepth = min(farDepth, value.y);
            }
        }
    }
    // 近层每个有效源像素占半分辨率格的四分之一, 再按该来源的孔径面积分摊 RGB 和覆盖.
    // 元数据 xy 是两层的半分辨率纵向半径, zw 是各层实际混入颜色中最远的 Reverse-Z.
    outColor = nearSum / (4.0 * DofNearApertureArea(nearRadius, radiusScale));
    outFar = DofFarLayer(first, extent, minRadius, DofFarPrefilterBorder(farRadius * radiusScale),
                         farSum, sampleCount, farDepth);
    outLayers = vec4(nearRadius, farRadius, nearDepth, farDepth);
}
