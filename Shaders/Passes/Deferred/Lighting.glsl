// Deferred 全屏受光从同一像素的最终 GBuffer 和 D32 还原表面, 写出预曝光 HDR 与几何覆盖.
// Display.vert 只写裁剪位置. 仅在展开共享接口时省去网格插值输入, 保留资源和片元出口.
#define PHYSARA_FRAGMENT_NO_VARYINGS
#include <Interface/Fragment.glsl>
#undef PHYSARA_FRAGMENT_NO_VARYINGS
#include <Source/Material/CoreGBuffer.glsl>
#include <Source/Lighting/OpaqueLighting.glsl>
#include <Source/ScreenSpace/Reconstruction.glsl>

// 从光栅已写的 D32 和像素中心估计逆投影误差. 顶点阶段已在相机相对坐标中生成 clip 位置.
// 分母下界为正时换算为米制误差, 否则返回负哨兵, 调用方改查完整灯表.
float ReconstructionError(vec4 ndc, vec4 homogeneous, vec3 viewPosition)
{
    const float slack = 32.0 * 1.1920928955078125e-7;
    mat4 inverseProjection = deferredView.viewFromRenderClip;
    vec4 magnitude = abs(inverseProjection[0]) * (1.0 + abs(ndc.x)) +
                     abs(inverseProjection[1]) * (1.0 + abs(ndc.y)) +
                     abs(inverseProjection[2]) * abs(ndc.z) + abs(inverseProjection[3]);
    vec4 error = slack * magnitude;
    float w = abs(homogeneous.w) - error.w;
    return w > 0.0 ? dot((error.xyz + abs(viewPosition) * error.w) / w, vec3(1.0)) : -1.0;
}

#ifdef PHYSARA_FORWARD_SHADOWS
// 相邻样点从最终表面取得. 只让有效矩形内的核心几何为本法线提供差分.
bool ReceiverDepth(ivec2 pixel, out float depth)
{
    if (!ContainsScreenPixel(pixel, deferredView.renderRect) ||
        !IsCoreSurface(texelFetch(gBufferG3, pixel, 0).r))
    {
        return false;
    }
    depth = texelFetch(gBufferDepth, pixel, 0).r;
    return true;
}

// 比较中心与同侧两个邻点的 D32 一阶差分. 在满足容差的候选中取残差较小的一侧, 两侧均不可用时返回零.
vec3 ReceiverTangent(ivec2 pixel, ivec2 axis, float centerDepth, vec3 center)
{
    vec3 tangent = vec3(0.0);
    float best = 1.0;
    for (int side = -1; side <= 1; side += 2)
    {
        ivec2 step = side * axis;
        float firstDepth, secondDepth;
        if (!ReceiverDepth(pixel + step, firstDepth) || !ReceiverDepth(pixel + 2 * step, secondDepth))
        {
            continue;
        }
        float residual = abs((secondDepth - firstDepth) - (firstDepth - centerDepth));
        float range = max(centerDepth, max(firstDepth, secondDepth));
        const float tolerance = 8.0 * 1.1920928955078125e-7;
        if (residual <= tolerance * range && residual < best)
        {
            vec4 samplePoint = deferredView.viewFromRenderClip *
                ScreenSampleClip(pixel + step, firstDepth, deferredView.renderRect);
            vec3 position;
            if (TryScreenViewPosition(samplePoint, position))
            {
                tangent = (position - center) * float(side);
                best = residual;
            }
        }
    }
    return tangent;
}

// 在相机空间估算可见平面, 再把法线转到世界空间并朝向观察者. 零向量在阴影查询中只取消法线偏移.
vec3 ReceiverNormal(ivec2 pixel, float depth, vec3 center, vec3 viewDirection)
{
    vec3 dx = ReceiverTangent(pixel, ivec2(1, 0), depth, center);
    vec3 dy = ReceiverTangent(pixel, ivec2(0, 1), depth, center);
    vec3 normal = UnitOr(deferredView.worldBasis * cross(dx, dy), vec3(0.0));
    return dot(normal, viewDirection) < 0.0 ? -normal : normal;
}
#endif

// 先判定核心资格, 再重建相机相对位置. 辅助颜色由后续等深绘制负责.
void main()
{
    ivec2 pixel = ivec2(gl_FragCoord.xy);
    // 有限远面和清除背景都可能读到 D32=0. 只用 G3 区分, 无资格处保留清除色和零覆盖.
    if (!IsCoreSurface(texelFetch(gBufferG3, pixel, 0).r))
    {
        discard;
    }
    CoreSurfaceSample material = DecodeCoreSurface(texelFetch(gBufferG0, pixel, 0),
                                                   texelFetch(gBufferG1, pixel, 0),
                                                   texelFetch(gBufferG2, pixel, 0).rgb);
    float depth = texelFetch(gBufferDepth, pixel, 0).r;
    // 附件用画布坐标读取. 逆投影按本次渲染矩形的像素中心计算, 与写深度时的采样投影配对.
    vec4 ndc = ScreenSampleClip(pixel, depth, deferredView.renderRect);
    vec4 homogeneous = deferredView.viewFromRenderClip * ndc;
    vec3 viewPosition;
    // 无法得到有限位置时跳过依赖位置的受光计算. 覆盖和 G2 中的工作色仍然有效.
    if (!TryScreenViewPosition(homogeneous, viewPosition))
    {
        outColor = vec4(material.preExposedEmission, 1.0);
        return;
    }
    vec3 offset = deferredView.worldBasis * viewPosition;
    if (any(isnan(offset)) || any(isinf(offset)))
    {
        // 无穷远投影的不可表示位置仍保有实际覆盖和已定义的工作域自发光.
        outColor = vec4(material.preExposedEmission, 1.0);
        return;
    }
    // 以写入 D32 的眼点高位为基点. 将重建位移、眼点低位与上传余量分开交给相对作差.
    LightingSurface surface = LightingSurface(perView.originHigh,
        LightingPosition(offset, perView.originLow, perView.originResidual));
    vec3 viewDirection = perView.orthographic != 0u ? perView.orthographicDirection :
        UnitOr(-offset, material.shadingNormal);
    SurfaceGeometry geometry = SurfaceGeometry(vec3(0.0), material.shadingNormal);
#ifdef PHYSARA_FORWARD_SHADOWS
    geometry.geometricNormal = ReceiverNormal(pixel, depth, viewPosition, viewDirection);
#endif
    // 重建误差无法界定时交给完整灯表, 避免取错 Froxel 漏掉本应贡献的灯.
    float positionError = ReconstructionError(ndc, homogeneous, viewPosition);
    uint cell = positionError >= 0.0 ? QuerySurfaceFroxelCell(surface, positionError) : FroxelInvalidCell;
    // 屏幕反射的 LOD 与前向颜色使用同一距离单位, 这里从最终 D32 重建正向视深.
    vec3 color = EvaluateOpaqueLighting(material.pixel, geometry, viewDirection, surface, material.preExposedEmission,
                                        material.occlusion, ReadScreenLighting(gl_FragCoord.xy,
                                            material.pixel.perceptualRoughness, -viewPosition.z), cell);
    outColor = vec4(color, 1.0);
}
