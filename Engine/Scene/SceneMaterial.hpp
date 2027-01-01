#pragma once

/// @file
/// @brief 静态实例材质的稀疏创作值和按需解析的只读描述.

#include <array>
#include <cstddef>
#include <optional>
#include <string_view>
#include <variant>

#include <Asset/ModelAsset.hpp>

namespace Physara::Scene
{
    /// @brief 缺席的字段沿用固定模型. 颜色因子在线性域.
    /// 显式扩展字段保留覆盖身份, 即使数值与继承值相等也保留到清除覆盖.
    struct MaterialOverride
    {
        std::optional<std::array<float, 4>> baseColor;
        std::optional<std::array<float, 3>> emissive;
        std::optional<float> metallic;
        std::optional<float> roughness;
        std::optional<float> normalScale;
        std::optional<float> occlusionStrength;
        std::optional<float> emissiveStrength;
        std::optional<Asset::ModelAlpha> alphaMode;
        std::optional<float> alphaCutoff;
        std::optional<bool> doubleSided;
        std::optional<float> ior;
        std::optional<float> specularFactor;
        std::optional<std::array<float, 3>> specularColorFactor;
        std::optional<float> clearcoatFactor;
        std::optional<float> clearcoatRoughnessFactor;
        std::optional<float> clearcoatNormalScale;
        std::optional<std::array<float, 3>> sheenColorFactor;
        std::optional<float> sheenRoughnessFactor;
        std::optional<float> anisotropyStrength; ///< 空值继承源强度, 显式 0 选择等向基底.
        std::optional<float> anisotropyRotation; ///< 弧度, 空值继承源角度.
        std::optional<float> iridescenceFactor;
        std::optional<float> iridescenceIor; ///< 薄膜折射率, 独立于源基底的兼容模式.
        std::optional<float> iridescenceThicknessMinimum; ///< nm, 独立保存两个插值端点.
        std::optional<float> iridescenceThicknessMaximum;
        std::optional<float> transmissionFactor; ///< 显式零关闭光学透射, 空值恢复继承.
        std::optional<float> thicknessFactor; ///< mesh 空间长度, 显式零使用薄壁.
        std::optional<std::array<float, 3>> attenuationColor; ///< 线性透过率.
        std::optional<Asset::VolumeDistance> attenuationDistance; ///< 未设继承源值, 已设的值可表示无限.
        std::optional<float> dispersion; ///< 原始 20/Abbe, 显式零关闭色散.

        bool operator==(const MaterialOverride &) const = default;
    };

    /// @brief 标准 glTF 过滤和环绕枚举. 空值继承现有槽或使用标准缺省.
    struct SamplerOverride
    {
        std::optional<std::uint32_t> minFilter;
        std::optional<std::uint32_t> magFilter;
        std::optional<std::uint32_t> wrapS;
        std::optional<std::uint32_t> wrapT;

        bool operator==(const SamplerOverride &) const = default;
    };

    /// @brief 局部纹理修改. 有 image 时固定项目纹理版本, use 必须与槽的用途一致.
    /// 继承源图像的槽仍可单独覆盖采样器或 UV 变换. 各分量缺省时继续取源槽的有效值.
    struct TextureOverride
    {
        Asset::ImageVersion image;
        std::optional<Asset::ImageUse> use;
        std::optional<std::uint32_t> texCoord;
        SamplerOverride sampler;
        std::optional<std::array<float, 2>> offset;
        std::optional<std::array<float, 2>> scale;
        std::optional<float> rotationRadians;

        bool operator==(const TextureOverride &) const = default;
    };

    inline constexpr std::size_t MaterialSlotCount = static_cast<std::size_t>(Asset::MaterialSlot::Count);

    /// @brief 返回标准材质槽的图像用途, 由实例编辑, 校验和采样解析共用.
    /// @pre slot 是有效的材质槽枚举.
    [[nodiscard]] Asset::ImageUse TextureUse(Asset::MaterialSlot slot) noexcept;

    /// @brief 取得该用途在覆盖诊断与槽明细中的名称, 返回静态文本.
    /// @pre slot 是有效的材质槽枚举.
    [[nodiscard]] std::string_view TextureName(Asset::MaterialSlot slot) noexcept;

    /// @brief 槽位是 glTF 源 Primitive 下标, 由实体固定的模型版本解释.
    struct PrimitiveOverride
    {
        std::uint32_t primitiveSlot{};
        MaterialOverride material;
        std::array<std::optional<TextureOverride>, MaterialSlotCount> textures;

        bool operator==(const PrimitiveOverride &) const = default;
    };

    /// @brief 对既有合法材质预检指派后的槽存在性, UV 与配方. 不生成图像或修改覆盖.
    /// @pre primitive 属于 model, previous 指向当前已验证的覆盖, 无覆盖时传空. slot 为有效枚举.
    /// @param initialUv 仅初建空槽时指定. 未指定则沿用源槽的 UV, 无源槽时用 UV0.
    /// @param verifyFrames 确认指派时检查新增切线框架. 逐帧布局只查声明, 不扫描网格.
    /// @return 有值时为拒因. 通过预检仍须在实际写入时验证图像版本与当时的材质组合.
    [[nodiscard]] std::optional<Core::BoundedText> TextureAssignmentError(const Asset::ModelRecord &model,
        const Asset::ModelPrimitive &primitive, const PrimitiveOverride *previous, Asset::MaterialSlot slot,
        std::optional<std::uint32_t> initialUv, bool verifyFrames);

    /// @brief 只读采样描述. ModelImage 借用模型版本, 其余参数为当前有效值.
    struct EffectiveTexture
    {
        std::variant<const Asset::ModelImage *, Asset::ImageVersion> image;
        Asset::ModelTextureSlot slot;
        Asset::ModelSampler sampler;
    };

    /// @brief 临时解析结果, values 的纹理索引仍描述源记录, 实际采样使用 textures.
    struct EffectiveMaterial
    {
        Asset::ModelMaterial values;
        std::array<std::optional<EffectiveTexture>, MaterialSlotCount> textures;
        std::optional<std::uint32_t> sourceTangentUv; ///< 原切线生成所用 UV, 可能与当前法线槽不同.
        bool iorSpecular{}; ///< 源声明或当前显式覆盖启用扩展模型.
        bool clearcoat{}; ///< 声明或覆盖启用清漆角色, 层强度仍由有效输入决定.
        bool sheen{}; ///< 至少一个有效颜色因子大于零, 当前材质需要 sheen 受光.
        bool anisotropy{}; ///< 采样前强度大于零时选择方向性颜色角色. 无方向图时仍需基础切线.
        bool iridescence{}; ///< 当前有效因子及厚度来源可产生非零薄膜, 需要薄膜颜色角色.
        bool transmission{}; ///< 当前有效材质可能透射, 需要折射后段.
        bool volume{}; ///< 采样前有透射份额且厚度因子为正. Draw 再按世界变换决定实际角色.
        bool volumeRecipe{}; ///< 源保留体积或有合法体积覆盖, 可编辑色散, 含暂时无效果的配方.
    };

    /// @brief 从固定模型解析已验证的稀疏覆盖. value 为空时解析标准源材质.
    /// @pre primitive 属于 model, 非空 value 已按该 Primitive 校验. 本入口只解析, 不重复校验领域输入.
    /// @note 模型图像仍借用 model, 外置图像由返回值保有.
    [[nodiscard]] EffectiveMaterial ResolveMaterial(const Asset::ModelRecord &model,
                                                     const Asset::ModelPrimitive &primitive,
                                                     const PrimitiveOverride *value) noexcept;
}
