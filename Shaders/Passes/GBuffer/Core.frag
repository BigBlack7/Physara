#version 450 core
#extension GL_GOOGLE_include_directive : require

// Deferred 核心批次在此写入 G0-G3. 输出位置由 StaticForward 接口和 CoreSurfaceAttachments 配对.
// 后续 SurfaceAux 可覆盖法线和路由, DeferredLighting 只解码最终 G3 仍有核心资格的像素.
#include <Interface/Fragment.glsl>
#include <Source/Geometry/SurfaceFrame.glsl>
#include <Source/Material/StaticInputs.glsl>
#include <Source/Material/CoreGBuffer.glsl>
#include <Source/Lighting/WorkingLight.glsl>

// 输入是贴图和面向处理后的世界空间单位法线. 仅在核心 G1 写入处量化有符号八面体坐标,
// 避免附件向零截断引起窄高光偏差. 按分量取最近的 binary16 值, 恰在中点时取偶.
vec2 EncodeG1Normal(vec3 normal)
{
    vec2 encoded = EncodeCoreNormal(normal);
    ivec2 exponent;
    frexp(encoded, exponent);
    // 非零分量的 frexp 尾数绝对值在 [0.5, 1). binary16 含隐含位共 11 位有效精度,
    // 用 2^(e-11) 将相邻值映射到相邻整数. 次正规区的间隔固定为 2^-24, 零缩放后仍为零.
    vec2 spacing = ldexp(vec2(1.0), max(exponent - ivec2(11), ivec2(-24)));
    return roundEven(encoded / spacing) * spacing;
}

// 在 MASK 可能丢弃片元前取得 UV 梯度和几何法线导数. 被丢弃的片元不更新附件和深度.
void main()
{
    MaterialUvGradients gradients = CaptureMaterialUvGradients();
    float kernel = ComputeGeometricRoughnessKernel(GeometricNormal());
    vec4 baseColor = SampleBaseColor(gradients);
    ApplyCoverage(baseColor.a);
    MaterialInputs material = SampleMaterialInputs(baseColor, gradients);
    bool mapped = HasMaterialTexture(2);
    vec3 tangentNormal = mapped ? SampleTangentNormal(gradients) : vec3(0.0, 0.0, 1.0);
    SurfaceGeometry geometry = PrepareSurfaceGeometry(tangentNormal, mapped);
    // G0 的 sRGB 附件只转换 RGB. alpha 留给线性材质 AO, 覆盖 alpha 已完成 MASK 测试.
    outColor = vec4(baseColor.rgb, material.occlusion);
    // G1.z 存已过滤的感知粗糙度, 解码时直接使用. G1.w 保留金属度.
    outNormalMaterial = vec4(EncodeG1Normal(geometry.shadingNormal),
                             FilterCoreRoughness(material.perceptualRoughness, kernel), material.metallic);
    // 共用工作域缩放后按 G2 的 6/6/5 位尾数分别限幅, 单通道饱和不改变另外两路.
    outEmission = min(PreExposeEmission(SampleEmissive(gradients), perView.preExposure),
                      vec3(65024.0, 65024.0, 64512.0));
    outFlags = CoreDeferredEligible;
}
