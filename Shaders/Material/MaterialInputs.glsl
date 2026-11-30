#ifndef PHYSARA_MATERIAL_INPUTS_GLSL
#define PHYSARA_MATERIAL_INPUTS_GLSL

#if defined(PHYSARA_CLEARCOAT) || defined(PHYSARA_SHEEN) || defined(PHYSARA_ANISOTROPY) || \
    defined(PHYSARA_IRIDESCENCE) || defined(PHYSARA_TRANSMISSION)
#define PHYSARA_SELECT_SPECULAR_BASE
#endif
#if defined(PHYSARA_IOR_SPECULAR) || defined(PHYSARA_SELECT_SPECULAR_BASE)
#define PHYSARA_HAS_SPECULAR_INPUTS
#endif

// 取样层交给派生参数层的有效 glTF 通道, 不携带资源绑定, 灯或视向.
// 核心字段在 [0, 1] 内. 扩展 IOR 和线性镜面色保留已验证的标准输入范围.
// baseColor.rgb 为线性颜色, alpha 保留覆盖率; 不预乘 alpha 或曝光.
// perceptualRoughness 保留原始感知粗糙度, 过滤归 PixelParams; occlusion 保留材质 AO, 不烘入其它通道.
struct MaterialInputs
{
    vec4 baseColor;
    float perceptualRoughness;
    float metallic;
    float occlusion;
#ifdef PHYSARA_HAS_SPECULAR_INPUTS
    float ior;
    float specularWeight;
    vec3 specularColor;
#endif
#ifdef PHYSARA_SELECT_SPECULAR_BASE
    bool iorSpecularBase;
#endif
#ifdef PHYSARA_CLEARCOAT
    float coatStrength;
    float coatRoughness;
#endif
#ifdef PHYSARA_SHEEN
    vec3 sheenColor;
    float sheenRoughness;
#endif
#ifdef PHYSARA_ANISOTROPY
    float anisotropyStrength;
    vec2 anisotropyDirection; // 已按材质弧度旋转, 仍在 Primitive 的基础切线空间.
#endif
#ifdef PHYSARA_IRIDESCENCE
    vec3 iridescence; // 取样后的强度, 薄膜 IOR, 厚度 nm.
#endif
#ifdef PHYSARA_TRANSMISSION
    float transmission; // 标准因子乘线性 R, 与覆盖率无关.
#endif
#ifdef PHYSARA_VOLUME
    // G 是线性采样乘数, 缺图为 1. 厚度因子仍为 mesh 空间长度, 实例列长从顶点阶段另行传递.
    float volumeThicknessG;
    float thicknessFactor;
    vec4 volumeAbsorption;
#endif
};

#endif
