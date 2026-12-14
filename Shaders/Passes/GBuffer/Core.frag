#version 450 core
#extension GL_GOOGLE_include_directive : require

// Deferred 核心批次在此写入 G0-G3. 输出位置由 StaticForward 接口和 CoreSurfaceAttachments 配对.
// 后续 SurfaceAux 可覆盖法线和路由, DeferredLighting 只解码最终 G3 仍有核心资格的像素.
#include <Interface/Fragment.glsl>
#include <Source/Geometry/SurfaceFrame.glsl>
#include <Source/Material/StaticInputs.glsl>
#include <Source/Material/CoreGBuffer.glsl>
#include <Source/Lighting/WorkingLight.glsl>

// 每项是越过相邻 sRGB8 码值分界的最小线性 FP32 的位模式. 直接用 pow 求码值时,
// 半码附近的舍入可能随驱动变化. 例如线性 0.5 应选 188, 而非 187.
// 对下码 k 取 s = (k + 0.5) / 255, 用精确有理数比较 x 与 s / 12.92 或
// x^5 与 ((s + 0.055) / 1.055)^12, 在正 FP32 位序上取下界, 相等时选偶数码.
const uint G0SrgbBoundaries[255] = uint[255](
    0x391f22b4u, 0x39eeb40eu, 0x3a46eb61u, 0x3a8b3e5eu, 0x3ab3070bu, 0x3adacfb8u, 0x3b014c33u, 0x3b153089u,
    0x3b2914dfu, 0x3b3cf936u, 0x3b50f2d1u, 0x3b65fb9bu, 0x3b7c3403u, 0x3b89d060u, 0x3b962333u, 0x3ba314bdu,
    0x3bb0a731u, 0x3bbedcb7u, 0x3bcdb76du, 0x3bdd3967u, 0x3bed64afu, 0x3bfe3b46u, 0x3c07df91u, 0x3c10f91bu,
    0x3c1a6b32u, 0x3c2436c8u, 0x3c2e5cc7u, 0x3c38de1au, 0x3c43bba4u, 0x3c4ef648u, 0x3c5a8ee4u, 0x3c668654u,
    0x3c72dd71u, 0x3c7f950fu, 0x3c865702u, 0x3c8d148fu, 0x3c940396u, 0x3c9b247cu, 0x3ca277a6u, 0x3ca9fd78u,
    0x3cb1b653u, 0x3cb9a298u, 0x3cc1c2a9u, 0x3cca16e3u, 0x3cd29fa4u, 0x3cdb5d4bu, 0x3ce45032u, 0x3ced78b5u,
    0x3cf6d72eu, 0x3d0035fcu, 0x3d051bb4u, 0x3d0a1cecu, 0x3d0f39d0u, 0x3d14728au, 0x3d19c745u, 0x3d1f382cu,
    0x3d24c567u, 0x3d2a6f22u, 0x3d303584u, 0x3d3618b7u, 0x3d3c18e4u, 0x3d423632u, 0x3d4870cau, 0x3d4ec8d2u,
    0x3d553e73u, 0x3d5bd1d3u, 0x3d628318u, 0x3d69526au, 0x3d703feeu, 0x3d774bcau, 0x3d7e7624u, 0x3d82df90u,
    0x3d869372u, 0x3d8a56cbu, 0x3d8e29abu, 0x3d920c27u, 0x3d95fe4fu, 0x3d9a0035u, 0x3d9e11ecu, 0x3da23384u,
    0x3da66510u, 0x3daaa6a0u, 0x3daef847u, 0x3db35a15u, 0x3db7cc1bu, 0x3dbc4e6bu, 0x3dc0e114u, 0x3dc58429u,
    0x3dca37b9u, 0x3dcefbd6u, 0x3dd3d08fu, 0x3dd8b5f5u, 0x3dddac19u, 0x3de2b30au, 0x3de7cad9u, 0x3decf395u,
    0x3df22d50u, 0x3df77817u, 0x3dfcd3fcu, 0x3e012087u, 0x3e03dfaeu, 0x3e06a77bu, 0x3e0977f6u, 0x3e0c5126u,
    0x3e0f3314u, 0x3e121dc5u, 0x3e151143u, 0x3e180d95u, 0x3e1b12c2u, 0x3e1e20d1u, 0x3e2137cbu, 0x3e2457b6u,
    0x3e278099u, 0x3e2ab27du, 0x3e2ded68u, 0x3e313161u, 0x3e347e70u, 0x3e37d49cu, 0x3e3b33ecu, 0x3e3e9c67u,
    0x3e420e15u, 0x3e4588fbu, 0x3e490d22u, 0x3e4c9a90u, 0x3e50314cu, 0x3e53d15du, 0x3e577acau, 0x3e5b2d9au,
    0x3e5ee9d4u, 0x3e62af7eu, 0x3e667e9fu, 0x3e6a573eu, 0x3e6e3962u, 0x3e722511u, 0x3e761a52u, 0x3e7a192cu,
    0x3e7e21a5u, 0x3e8119e2u, 0x3e8327c7u, 0x3e853a86u, 0x3e875222u, 0x3e896e9du, 0x3e8b8ffcu, 0x3e8db641u,
    0x3e8fe170u, 0x3e92118bu, 0x3e944696u, 0x3e968095u, 0x3e98bf89u, 0x3e9b0377u, 0x3e9d4c62u, 0x3e9f9a4cu,
    0x3ea1ed38u, 0x3ea4452bu, 0x3ea6a226u, 0x3ea9042eu, 0x3eab6b44u, 0x3eadd76du, 0x3eb048aau, 0x3eb2bf00u,
    0x3eb53a71u, 0x3eb7bb00u, 0x3eba40b1u, 0x3ebccb85u, 0x3ebf5b81u, 0x3ec1f0a7u, 0x3ec48af9u, 0x3ec72a7cu,
    0x3ec9cf32u, 0x3ecc791eu, 0x3ecf2842u, 0x3ed1dca2u, 0x3ed49641u, 0x3ed75521u, 0x3eda1946u, 0x3edce2b2u,
    0x3edfb168u, 0x3ee2856au, 0x3ee55ebdu, 0x3ee83d63u, 0x3eeb215du, 0x3eee0ab1u, 0x3ef0f95fu, 0x3ef3ed6bu,
    0x3ef6e6d8u, 0x3ef9e5a8u, 0x3efce9deu, 0x3efff37eu, 0x3f018145u, 0x3f030b82u, 0x3f049877u, 0x3f062827u,
    0x3f07ba92u, 0x3f094fb9u, 0x3f0ae79fu, 0x3f0c8244u, 0x3f0e1faau, 0x3f0fbfd2u, 0x3f1162beu, 0x3f13086eu,
    0x3f14b0e4u, 0x3f165c22u, 0x3f180a29u, 0x3f19bafau, 0x3f1b6e96u, 0x3f1d24ffu, 0x3f1ede36u, 0x3f209a3cu,
    0x3f225913u, 0x3f241abcu, 0x3f25df38u, 0x3f27a689u, 0x3f2970afu, 0x3f2b3dadu, 0x3f2d0d83u, 0x3f2ee032u,
    0x3f30b5bdu, 0x3f328e24u, 0x3f346968u, 0x3f36478bu, 0x3f38288fu, 0x3f3a0c73u, 0x3f3bf33au, 0x3f3ddce5u,
    0x3f3fc975u, 0x3f41b8ebu, 0x3f43ab48u, 0x3f45a08fu, 0x3f4798bfu, 0x3f4993dbu, 0x3f4b91e3u, 0x3f4d92d8u,
    0x3f4f96bdu, 0x3f519d92u, 0x3f53a758u, 0x3f55b411u, 0x3f57c3beu, 0x3f59d65fu, 0x3f5bebf7u, 0x3f5e0486u,
    0x3f60200eu, 0x3f623e90u, 0x3f64600cu, 0x3f668485u, 0x3f68abfbu, 0x3f6ad670u, 0x3f6d03e5u, 0x3f6f345au,
    0x3f7167d2u, 0x3f739e4du, 0x3f75d7ccu, 0x3f781451u, 0x3f7a53ddu, 0x3f7c9671u, 0x3f7edc0eu);

// 逐位确定不大于输入的边界数. 第一步试探 128, 最后一步最大试探 255.
// 小于首界或大于末界的输入分别得到 0 与 255. 负零与正零相同.
float G0SrgbCode(float linear)
{
    uint code = 0u;
    for (uint bit = 128u; bit != 0u; bit >>= 1u)
    {
        uint next = code + bit;
        if (linear >= uintBitsToFloat(G0SrgbBoundaries[next - 1u]))
        {
            code = next;
        }
    }
    return float(code) / 255.0;
}

// 只把已选码值的中心还原到线性域, 幂运算不再决定选码. G0 仍由附件编码一次, AO 单独线性写入.
vec3 QuantizeG0BaseColor(vec3 baseColor)
{
    vec3 code = vec3(G0SrgbCode(baseColor.r), G0SrgbCode(baseColor.g), G0SrgbCode(baseColor.b));
    return mix(pow((code + 0.055) / 1.055, vec3(2.4)), code / 12.92, lessThanEqual(code, vec3(0.04045)));
}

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
    outColor = vec4(QuantizeG0BaseColor(baseColor.rgb), material.occlusion);
    // G1.z 存已过滤的感知粗糙度, 解码时直接使用. G1.w 保留金属度.
    outNormalMaterial = vec4(EncodeG1Normal(geometry.shadingNormal),
                             FilterCoreRoughness(material.perceptualRoughness, kernel), material.metallic);
    // 共用工作域缩放后按 G2 的 6/6/5 位尾数分别限幅, 单通道饱和不改变另外两路.
    outEmission = min(PreExposeEmission(SampleEmissive(gradients), perView.preExposure),
                      vec3(65024.0, 65024.0, 64512.0));
    // 路由与材质在同一次深度测试中写入. 位于有限远面的核心片元也有资格参加后续受光.
    outFlags = CoreDeferredEligible;
}
