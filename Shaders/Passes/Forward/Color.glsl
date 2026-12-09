// 静态 Forward 的颜色入口. Direct Lighting 求单次散射直接光, Physical Lighting 用 DFG 补偿并按变体加入 IBL.
// 各模式共享基色与覆盖. 不透明 alpha 标记几何覆盖, BLEND 的 alpha 供固定功能合成使用.
#include <Interface/Fragment.glsl>
#include <Source/Material/StaticPreview.glsl>
#include <Source/Lighting/OpaqueLighting.glsl>

// 输入 RGB 已完成当前预览或受光求值. BLEND 在输出处预乘一次, 源 A 供混合器计算目的 RGB 的权重.
vec4 EncodeColor(vec3 color, float coverage)
{
    bool blend = PHYSARA_FORWARD_MATERIAL.alphaMode == AlphaModeBlend;
#ifdef PHYSARA_TAA_MARKER
    // 零覆盖的 BLEND 无颜色贡献, 也不能覆盖前序透明片元已写入的整数标记.
    if (!HasBlendCoverage(coverage))
    {
        discard;
    }
    outFlags = 1u;
#endif
    if (blend)
    {
        return vec4(color * coverage, coverage);
    }
    return vec4(color, 1.0);
}

// 颜色与深度使用同一实例的材质行判断覆盖. 预览和受光路径共用覆盖前取得的梯度.
void main()
{
    MaterialUvGradients gradients = CaptureMaterialUvGradients();
    // 模式在 View 内一致. 几何导数须在每实例的 Unlit 分歧和任何 discard 之前求出.
#ifdef PHYSARA_PHYSICAL_LIGHTING
    bool lightingMode = perView.mode == 5u;
#else
    bool lightingMode = perView.mode == 4u;
#endif
    float kernel = lightingMode ? ComputeGeometricRoughnessKernel(GeometricNormal()) : 0.0;
    vec4 baseColor = SampleBaseColor(gradients);
    if (lightingMode && PHYSARA_FORWARD_MATERIAL.unlit == 0u)
    {
        bool mapped = HasMaterialTexture(2);
        vec3 tangentNormal = mapped ? SampleTangentNormal(gradients) : vec3(0.0, 0.0, 1.0);
        SurfaceGeometry geometry = PrepareSurfaceGeometry(tangentNormal, mapped);
        MaterialInputs inputs = SampleMaterialInputs(baseColor, gradients);
        vec3 emission = SampleEmissive(gradients);
#ifdef PHYSARA_CLEARCOAT
        if (inputs.coatStrength > 0.0 && HasMaterialTexture(int(ClearcoatNormalTextureIndex)))
        {
            vec3 normal = ApplyMappedNormal(geometry.geometricNormal, vCoatTangent, SampleCoatTangentNormal(gradients));
            geometry.coatNormal = gl_FrontFacing ? normal : -normal;
        }
#endif
        ApplyCoverage(baseColor.a);

        // 保留的片元只构造一份表面参数. 正交相机共用反视线方向, 透视相机从当前片元指向眼点.
        PixelParams pixel = BuildPixelParams(inputs, kernel);
#ifdef PHYSARA_ANISOTROPY
        vec3 axis = ResolveAnisotropyAxis(geometry.shadingNormal, inputs.anisotropyDirection);
        PrepareAnisotropy(pixel, inputs.anisotropyStrength, geometry.shadingNormal, axis);
#endif
        // 基点按实例平坦传递, 相对偏移的高低位分别插值. 同一表面位置供观察向量和每盏局部灯使用.
        LightingSurface surface = LightingSurface(vLightingAnchor,
            LightingPosition(vLightingOffsetHigh, vLightingOffsetLow, vec3(0.0)));
        LightingPosition eye = LightingPosition(perView.originHigh, perView.originLow, perView.originResidual);
        // 透视分支只取眼点与表面之差的方向. 三项同时缩小到四分之一, 归一化后比例抵消.
        vec3 viewDirection = perView.orthographic != 0u ? perView.orthographicDirection :
            UnitOr(LightingDelta(eye, surface, 0.25), geometry.shadingNormal);
#ifdef PHYSARA_CLEARCOAT
        PrepareClearcoatWeight(pixel, geometry.coatNormal, viewDirection);
        // 基底发射先经过与光照相同的出射透过率, 再进入预曝光累加. 下方材质预览仍读取原始发射.
        emission *= 1.0 - pixel.coatWeight;
#endif
        // 透视栅格的 clip.w 等于正视深. 反射 LOD 取此轴向距离, 两条前向路径共用它.
        vec3 result = EvaluateOpaqueLighting(pixel, geometry, viewDirection, surface,
                                             PreExposeEmission(emission, perView.preExposure), inputs.occlusion,
                                             ReadScreenLighting(gl_FragCoord.xy, pixel.perceptualRoughness, 1.0 / gl_FragCoord.w)
#ifdef PHYSARA_FORWARD_FROXELS
                                             , QuerySurfaceFroxelCell(surface)
#endif
                                             );
        outColor = EncodeColor(result, baseColor.a);
        return;
    }
    ApplyCoverage(baseColor.a);
    outColor = EncodeColor(EvaluatePreview(baseColor, gradients), baseColor.a);
}
