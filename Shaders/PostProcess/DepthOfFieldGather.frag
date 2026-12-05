#version 450 core
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_samplerless_texture_functions : require
#include <Interface/Fragment.glsl>
#include "DepthOfFieldCommon.glsl"

void main()
{
    const int radiusLimit = int(DofMaxRadiusPixels / 2u);
    ivec2 pixel = ivec2(gl_FragCoord.xy);
    ivec2 extent = DofHalfExtent();
    vec2 bounds = texelFetch(tileRanges, pixel / int(DofTileSize), 0).xy;
    vec4 center = texelFetch(layerData, pixel, 0);
    float receiver = center.x > 0.0 ? center.z : center.y > 0.0 ? center.w : DofBackground;
    vec2 radiusScale = DofRadiusScale();
    vec2 inverseScale = 1.0 / radiusScale;
    float feather = min(inverseScale.x, inverseScale.y);
    vec2 lastCenter = DofLastHalfCenter();
    vec2 centerPosition = min(vec2(pixel), lastCenter);
    vec4 nearSum = vec4(0.0);
    float nearDepth = 1.0;
    if (bounds.x > 0.0)
    {
        // 近层按来源半径散布. 穷尽该 tile 可到达的半分辨率格, 孤立来源不会落入稀疏抽头的空档.
        // 先按椭圆两轴约束循环, 再用同一显示尺度比较来源半径. 部分格可使中心靠近至多四分之一格.
        float limit = bounds.x + 0.5 * feather;
        ivec2 reach = ivec2(min(vec2(radiusLimit), ceil(limit * radiusScale + 0.25)));
        ivec2 first = max(ivec2(0), pixel - reach);
        ivec2 last = min(extent - 1, pixel + reach);
        for (int y = first.y; y <= last.y; ++y)
        {
            for (int x = first.x; x <= last.x; ++x)
            {
                ivec2 tap = ivec2(x, y);
                vec2 delta = (min(vec2(tap), lastCenter) - centerPosition) * inverseScale;
                float distance = length(delta);
                if (distance >= limit)
                {
                    continue;
                }
                vec4 layer = texelFetch(layerData, tap, 0);
                float weight = DofApertureWeight(layer.x, distance, feather);
                if (layer.x > 0.0 && weight > 0.0 && DofInFront(layer.z, receiver))
                {
                    nearSum += texelFetch(nearColor, tap, 0) * weight;
                    nearDepth = min(nearDepth, layer.z);
                }
            }
        }
    }

    vec4 farSum = vec4(0.0);
    float farWeight = 0.0;
    float farDepth = 1.0;
    if (bounds.y > 0.0 && center.y > 0.0)
    {
        // 远层候选代表预过滤的面积. 将最多 7x7 个不同中心铺在接收 CoC 内, 留出相邻格的覆盖.
        vec2 axes = center.y * radiusScale;
        ivec2 span = ivec2(round(axes - DofFarPrefilterBorder(axes)));
        ivec2 count = min(span, ivec2(3));
        vec2 step = vec2(span) / vec2(max(count, ivec2(1)));
        for (int y = -count.y; y <= count.y; ++y)
        {
            for (int x = -count.x; x <= count.x; ++x)
            {
                ivec2 tap = pixel + ivec2(round(vec2(x, y) * step));
                if (!DofInside(tap, extent))
                {
                    continue;
                }
                float distance = length((min(vec2(tap), lastCenter) - centerPosition) * inverseScale);
                float weight = DofApertureWeight(center.y, distance, feather);
                if (weight > 0.0)
                {
                    vec4 layer = texelFetch(layerData, tap, 0);
                    if (layer.y > 0.0 && DofInFront(layer.w, center.w))
                    {
                        farSum += texelFetch(farColor, tap, 0) * weight;
                        farWeight += weight;
                        farDepth = min(farDepth, layer.w);
                    }
                }
            }
        }
    }
    // 近层按来源面积累加等权预乘色和覆盖, 重叠超出全覆盖时等比归一. 远层以入选区域的权重平均预乘色.
    // 返回每层贡献中最远的深度, 供最终重建逐抽头判断遮挡.
    outColor = nearSum / max(1.0, nearSum.a);
    outFar = farWeight > 0.0 ? farSum / farWeight : vec4(0.0);
    outLayers = vec4(nearDepth, farDepth, 0.0, 0.0);
}
