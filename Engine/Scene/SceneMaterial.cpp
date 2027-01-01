#include "SceneState.hpp"

/// @file
/// @brief 校验实例修改并叠加源材质, 保持模型和外部 CPU 图像的各自所有权.

#include <algorithm>
#include <cassert>
#include <cmath>

#include <Asset/StaticTangents.hpp>
#include <Core/ResourceIO.hpp>

namespace Physara::Scene
{
    /// @brief 各材质槽的采样解释与稳定诊断名称, 顺序对应 MaterialSlot.
    struct TextureSlotInfo
    {
        Asset::ImageUse use;
        std::string_view name;
    };

    static constexpr std::array<TextureSlotInfo, MaterialSlotCount> TextureSlots{{
        {Asset::ImageUse::BaseColor, "Base color"},
        {Asset::ImageUse::OcclusionRoughnessMetallic, "Metallic/roughness"},
        {Asset::ImageUse::Normal, "Normal"},
        {Asset::ImageUse::OcclusionRoughnessMetallic, "Occlusion"},
        {Asset::ImageUse::Emissive, "Emissive"},
        {Asset::ImageUse::Specular, "Specular strength"},
        {Asset::ImageUse::SpecularColor, "Specular color"},
        {Asset::ImageUse::Clearcoat, "Clearcoat strength"},
        {Asset::ImageUse::ClearcoatRoughness, "Clearcoat roughness"},
        {Asset::ImageUse::ClearcoatNormal, "Clearcoat normal"},
        {Asset::ImageUse::SheenColor, "Sheen color"},
        {Asset::ImageUse::SheenRoughness, "Sheen roughness"},
        {Asset::ImageUse::Anisotropy, "Anisotropy"},
        {Asset::ImageUse::Iridescence, "Iridescence strength"},
        {Asset::ImageUse::IridescenceThickness, "Iridescence thickness"},
        {Asset::ImageUse::Transmission, "Transmission"},
        {Asset::ImageUse::VolumeThickness, "Volume thickness"}
    }};

    static constexpr auto Normal = static_cast<std::size_t>(Asset::MaterialSlot::Normal);
    static constexpr auto Coat = static_cast<std::size_t>(Asset::MaterialSlot::Clearcoat);
    static constexpr auto CoatRoughness = static_cast<std::size_t>(Asset::MaterialSlot::ClearcoatRoughness);
    static constexpr auto CoatNormal = static_cast<std::size_t>(Asset::MaterialSlot::ClearcoatNormal);
    static constexpr auto SheenColor = static_cast<std::size_t>(Asset::MaterialSlot::SheenColor);
    static constexpr auto SheenRoughness = static_cast<std::size_t>(Asset::MaterialSlot::SheenRoughness);
    static constexpr auto Anisotropy = static_cast<std::size_t>(Asset::MaterialSlot::Anisotropy);
    static constexpr auto Iridescence = static_cast<std::size_t>(Asset::MaterialSlot::Iridescence);
    static constexpr auto IridescenceThickness = static_cast<std::size_t>(Asset::MaterialSlot::IridescenceThickness);
    static constexpr auto Transmission = static_cast<std::size_t>(Asset::MaterialSlot::Transmission);
    static constexpr auto VolumeThickness = static_cast<std::size_t>(Asset::MaterialSlot::VolumeThickness);

    /// @brief 判断是否有独立的体积创作字段, 数值为零时仍保有该项意图.
    static bool HasVolumeOverride(const PrimitiveOverride &value) noexcept
    {
        return value.material.thicknessFactor || value.material.attenuationColor ||
            value.material.attenuationDistance || value.textures[VolumeThickness];
    }
    static constexpr auto MetallicRoughness = static_cast<std::size_t>(Asset::MaterialSlot::MetallicRoughness);

    /// @brief sheen 是否需要颜色角色只由采样前的有效因子决定.
    static bool HasSheenColor(const std::array<float, 3> &color) noexcept
    {
        return std::ranges::any_of(color, [](float component) { return component > 0; });
    }

    /// @brief 采用扩展字段或槽的存在性, 保留显式零值的覆盖身份.
    static bool HasClearcoatOverride(const PrimitiveOverride &value) noexcept
    {
        return value.material.clearcoatFactor || value.material.clearcoatRoughnessFactor ||
            value.material.clearcoatNormalScale || value.textures[Coat] || value.textures[CoatRoughness] ||
            value.textures[CoatNormal];
    }

    /// @brief 稀疏方向输入也有身份, 显式零强度不会清除其它字段.
    static bool HasAnisotropyOverride(const PrimitiveOverride &value) noexcept
    {
        return value.material.anisotropyStrength || value.material.anisotropyRotation || value.textures[Anisotropy];
    }

    /// @brief 源切线属于基底法线槽的 UV, 只有独立清漆槽时取该槽的 UV.
    static std::optional<std::uint32_t> SourceTangentUv(const Asset::ModelMaterial &base,
                                                        const Asset::ModelPrimitive &primitive) noexcept
    {
        const auto &slot = base.slots[Normal] ? base.slots[Normal] : base.slots[CoatNormal];
        return primitive.hasTangent && slot ? std::optional(slot->texCoord) : std::nullopt;
    }

    Asset::ImageUse TextureUse(Asset::MaterialSlot slot) noexcept
    {
        const auto index = static_cast<std::size_t>(slot);
        assert(index < TextureSlots.size());
        return TextureSlots[index].use;
    }

    std::string_view TextureName(Asset::MaterialSlot slot) noexcept
    {
        const auto index = static_cast<std::size_t>(slot);
        assert(index < TextureSlots.size());
        return TextureSlots[index].name;
    }

    const Asset::ModelPrimitive *FindPrimitive(const Asset::ModelMesh &mesh, std::uint32_t slot) noexcept
    {
        // 导入为每个源 Primitive 保留一个有序槽, 包括无有效三角形的槽.
        return slot < mesh.primitives.size() ? &mesh.primitives[slot] : nullptr;
    }

    /// @brief 检查显式字段并返回它的值域约束. 缺席值由已经验证的源材质提供.
    static const char *MaterialError(const MaterialOverride &v, const Asset::ModelMaterial &source) noexcept
    {
        const auto unit = [](float value) { return value >= 0 && value <= 1; };
        const auto nonnegative = [](float value) { return std::isfinite(value) && value >= 0; };
        if (v.baseColor && !std::ranges::all_of(*v.baseColor, unit))
        {
            return "Linear base color RGBA must have finite components in [0, 1]";
        }
        if (v.emissive && !std::ranges::all_of(*v.emissive, unit))
        {
            return "Linear emissive RGB must have finite components in [0, 1]";
        }
        if (v.metallic && !unit(*v.metallic))
        {
            return "Metallic must be finite and in [0, 1]";
        }
        if (v.roughness && !unit(*v.roughness))
        {
            return "Roughness must be finite and in [0, 1]";
        }
        if (v.normalScale && !std::isfinite(*v.normalScale))
        {
            return "Normal scale must be finite";
        }
        if (v.occlusionStrength && !unit(*v.occlusionStrength))
        {
            return "Occlusion strength must be finite and in [0, 1]";
        }
        if (v.emissiveStrength && !nonnegative(*v.emissiveStrength))
        {
            return "Emissive strength must be finite and nonnegative";
        }
        if (v.alphaCutoff && !nonnegative(*v.alphaCutoff))
        {
            return "Alpha cutoff must be finite and nonnegative";
        }
        if (source.unlit && (v.ior || v.specularFactor || v.specularColorFactor))
        {
            return "IOR and specular overrides require a lit material";
        }
        if (v.ior)
        {
            if (source.ior == 0)
            {
                return "IOR is read-only for a source in compatibility mode";
            }
            if (!std::isfinite(*v.ior) || *v.ior < 1)
            {
                return "IOR override must be finite and greater than or equal to 1";
            }
        }
        if (v.specularFactor && !unit(*v.specularFactor))
        {
            return "Specular factor must be finite and in [0, 1]";
        }
        if (v.specularColorFactor && !std::ranges::all_of(*v.specularColorFactor, nonnegative))
        {
            return "Linear specular color must have finite, nonnegative RGB components";
        }
        if (v.clearcoatFactor && !unit(*v.clearcoatFactor))
        {
            return "Clearcoat factor must be finite and in [0, 1]";
        }
        if (v.clearcoatRoughnessFactor && !unit(*v.clearcoatRoughnessFactor))
        {
            return "Clearcoat roughness factor must be finite and in [0, 1]";
        }
        if (v.clearcoatNormalScale && !std::isfinite(*v.clearcoatNormalScale))
        {
            return "Clearcoat normal scale must be finite";
        }
        if (v.sheenColorFactor && !std::ranges::all_of(*v.sheenColorFactor, unit))
        {
            return "Linear sheen color must have finite RGB components in [0, 1]";
        }
        if (v.sheenRoughnessFactor && !unit(*v.sheenRoughnessFactor))
        {
            return "Sheen roughness factor must be finite and in [0, 1]";
        }
        if (v.anisotropyStrength && !unit(*v.anisotropyStrength))
        {
            return "Anisotropy strength must be finite and in [0, 1]";
        }
        if (v.anisotropyRotation && !std::isfinite(*v.anisotropyRotation))
        {
            return "Anisotropy rotation must be finite radians";
        }
        if (v.iridescenceFactor && !unit(*v.iridescenceFactor))
        {
            return "Iridescence factor must be finite and in [0, 1]";
        }
        if (v.iridescenceIor && (!std::isfinite(*v.iridescenceIor) || *v.iridescenceIor < 1))
        {
            return "Iridescence IOR must be finite and greater than or equal to 1";
        }
        if (v.iridescenceThicknessMinimum && !nonnegative(*v.iridescenceThicknessMinimum))
        {
            return "Iridescence minimum thickness must be finite and nonnegative (nm)";
        }
        if (v.iridescenceThicknessMaximum && !nonnegative(*v.iridescenceThicknessMaximum))
        {
            return "Iridescence maximum thickness must be finite and nonnegative (nm)";
        }
        if (v.transmissionFactor && !unit(*v.transmissionFactor))
        {
            return "Transmission factor must be finite and in [0, 1]";
        }
        if (v.thicknessFactor && !nonnegative(*v.thicknessFactor))
        {
            return "Volume thickness must be finite and nonnegative";
        }
        if (v.dispersion && !nonnegative(*v.dispersion))
        {
            return Asset::DispersionValueReason;
        }
        if (v.attenuationColor && !std::ranges::all_of(*v.attenuationColor, unit))
        {
            return "Volume attenuation color must have finite linear RGB components in [0, 1]";
        }
        if (v.attenuationDistance && v.attenuationDistance->meters &&
            (!std::isfinite(*v.attenuationDistance->meters) || *v.attenuationDistance->meters <= 0))
        {
            return "Volume attenuation distance must be positive in meters or unlimited";
        }
        using Alpha = Asset::ModelAlpha;
        if (v.alphaMode && *v.alphaMode != Alpha::Opaque && *v.alphaMode != Alpha::Mask && *v.alphaMode != Alpha::Blend)
        {
            return "Alpha mode must be OPAQUE, MASK or BLEND";
        }
        return nullptr;
    }

    // 同时校验继承后采样所需的图像, 用途和 UV, 以及可独立修改的参数.
    static const char *TextureError(const TextureOverride &value, const std::optional<Asset::ModelTextureSlot> &base,
                                    const Asset::ModelPrimitive &primitive, Asset::ImageUse use)
    {
        const auto wrap = [](auto field) { return !field || *field == 10497 || *field == 33071 || *field == 33648; };
        const auto filter = [](auto field) { return !field || *field == 9728 || *field == 9729; };
        const auto finite = [](const auto &field)
        {
            return !field || std::ranges::all_of(*field, [](float v) { return std::isfinite(v); });
        };
        const auto min = value.sampler.minFilter;
        // 替换图像可继续使用原槽的 UV. 新槽才从 glTF 缺省的 UV0 起算.
        const auto uv = value.texCoord.value_or(base ? base->texCoord : 0);
        if ((!base && !value.image) || static_cast<bool>(value.image) != value.use.has_value() ||
            (value.use && *value.use != use))
        {
            return "Texture slot requires a compatible source image and usage";
        }
        if (uv >= primitive.hasUv.size() || !primitive.hasUv[uv])
        {
            return "Texture UV set is missing from this Primitive";
        }
        if (!wrap(value.sampler.wrapS) || !wrap(value.sampler.wrapT) || !filter(value.sampler.magFilter) ||
            (!filter(min) && (*min < 9984 || *min > 9987)))
        {
            return "Texture sampler must use standard glTF filters and wrap modes";
        }
        if (!finite(value.offset) || !finite(value.scale) ||
            (value.rotationRadians && !std::isfinite(*value.rotationRadians)))
        {
            return "Texture UV transform must be finite";
        }
        if (value.image)
        {
            constexpr std::array<std::wstring_view, 1> Directories{L"Textures"};
            if (!value.image->asset.IsValid() || value.image->revision.value == 0 ||
                !std::holds_alternative<Core::ResourcePath>(
                    Core::ResourcePath::Parse(value.image->source, Directories)))
            {
                return "Texture override requires a published Assets/Textures image";
            }
        }
        return nullptr;
    }

    /// @brief 取得法线槽的有效 UV. 新建槽沿用 glTF 的 UV0 缺省, 空槽没有坐标需求.
    static std::optional<std::uint32_t> NormalUv(const Asset::ModelMaterial &base,
                                                const PrimitiveOverride *value, std::size_t slot) noexcept
    {
        const auto source = base.slots[slot] ? std::optional(base.slots[slot]->texCoord) : std::nullopt;
        if (value && value->textures[slot])
        {
            return value->textures[slot]->texCoord.value_or(source.value_or(0));
        }
        return source;
    }

    // 只复用同一几何上已确认的 UV 框架. 其余有效 UV 交给角点生成器验证, 失败定位到实际法线槽.
    static std::optional<Core::BoundedText> NormalFrameError(const Asset::ModelPrimitive &primitive,
        const Asset::ModelMaterial &base, std::size_t slot, std::optional<std::uint32_t> uv,
        const PrimitiveOverride *previous, ModelConflict *rebind)
    {
        if (!uv || (previous && uv == NormalUv(base, previous, slot)) || uv == NormalUv(base, nullptr, slot) ||
            uv == SourceTangentUv(base, primitive))
        {
            return std::nullopt;
        }
        const auto location = slot == CoatNormal ? "clearcoatNormalTexture.texCoord" : "normalTexture.texCoord";
        if (const auto error = Asset::ValidateNormalUvFrame(primitive, *uv, location))
        {
            // 只有实际几何不能生成该框架才说明覆盖不再可用. 资源失败不能授权重建.
            if (rebind && error->reason != Asset::AssetError::UnsupportedModel)
            {
                *rebind = ModelConflict::None;
            }
            return error->description;
        }
        return std::nullopt;
    }

    // 预检只把即将加入的槽计入配方. 完整事务仍校验所有覆盖和真实图像, 不接收占位版本.
    enum class MaterialCheck { Layout, Assignment, Commit };

    // 三个阶段共用继承后的扩展依赖和冲突规则. 布局只查声明, 确认时再验新增的切线框架.
    // 只有提交阶段具备真实图像, 此时逐槽复查来源和采样, 不能沿用发起加载时的结论.
    static std::optional<Core::BoundedText> CheckOverride(const Asset::ModelMaterial &base,
        const Asset::ModelPrimitive &primitive, const PrimitiveOverride &value, const PrimitiveOverride *previous,
        MaterialCheck check, ModelConflict *rebind = nullptr)
    {
        const bool coatOverride = HasClearcoatOverride(value);
        if (coatOverride && (base.unlit || base.hasSpecularGlossinessExtension))
        {
            return Core::BoundedText("Clearcoat overrides require a compatible lit metallic-roughness material");
        }
        const bool sheenOverride = value.material.sheenColorFactor || value.material.sheenRoughnessFactor ||
                                   value.textures[SheenColor] || value.textures[SheenRoughness];
        if (sheenOverride && (base.unlit || base.hasSpecularGlossinessExtension))
        {
            return Core::BoundedText("Sheen overrides require a compatible lit metallic-roughness material");
        }
        const bool anisotropyOverride = HasAnisotropyOverride(value);
        if (anisotropyOverride && (base.unlit || base.hasSpecularGlossinessExtension))
        {
            return Core::BoundedText("Anisotropy overrides require a compatible lit metallic-roughness material");
        }
        const auto &film = value.material;
        const bool iridescenceOverride = film.iridescenceFactor || film.iridescenceIor ||
            film.iridescenceThicknessMinimum || film.iridescenceThicknessMaximum ||
            value.textures[Iridescence] || value.textures[IridescenceThickness];
        if (iridescenceOverride && (base.unlit || base.hasSpecularGlossinessExtension))
        {
            return Core::BoundedText("Iridescence overrides require a compatible lit metallic-roughness material");
        }
        const bool transmissionOverride = value.material.transmissionFactor || value.textures[Transmission];
        if (transmissionOverride && (base.unlit || base.hasSpecularGlossinessExtension))
        {
            return Core::BoundedText("Transmission overrides require a compatible lit metallic-roughness material");
        }
        const bool volumeOverride = HasVolumeOverride(value);
        if (volumeOverride && !(base.hasTransmissionExtension || transmissionOverride))
        {
            return Core::BoundedText(Asset::VolumeDependencyReason);
        }
        if (value.material.dispersion &&
            (base.unlit || base.hasSpecularGlossinessExtension || !(base.hasVolumeExtension || volumeOverride)))
        {
            return Core::BoundedText(Asset::DispersionDependencyReason);
        }
        if (check == MaterialCheck::Commit)
        {
            for (std::size_t i = 0; i < value.textures.size(); ++i)
            {
                if (!value.textures[i])
                {
                    continue;
                }
                const auto &slot = TextureSlots[i];
                const auto *error = base.unlit && i != static_cast<std::size_t>(Asset::MaterialSlot::BaseColor) ?
                    "Unlit supports only a base color texture" :
                    TextureError(*value.textures[i], base.slots[i], primitive, slot.use);
                if (error)
                {
                    Core::BoundedText detail(slot.name);
                    detail.Append(" texture: ");
                    detail.Append(error);
                    return detail;
                }
            }
        }
        const bool clearcoat = base.hasClearcoatExtension || coatOverride;
        const bool anisotropy = base.hasAnisotropyExtension || anisotropyOverride;
        const auto strength = value.material.anisotropyStrength.value_or(base.anisotropyStrength);
        const bool sheen = HasSheenColor(value.material.sheenColorFactor.value_or(base.sheenColorFactor));
        if (strength > 0 && (clearcoat || sheen))
        {
            return Core::BoundedText("Anisotropy combined with clearcoat or active sheen is unsupported");
        }
        // 厚度图会改变薄膜是否生效. 即使薄膜本身未改, 也要核对新的 sheen 和各向异性强度.
        const bool filmActive = Asset::HasIridescenceEffect(film.iridescenceFactor.value_or(base.iridescenceFactor),
                film.iridescenceThicknessMinimum.value_or(base.iridescenceThicknessMinimum),
                film.iridescenceThicknessMaximum.value_or(base.iridescenceThicknessMaximum),
                base.slots[IridescenceThickness] || value.textures[IridescenceThickness]);
        if (filmActive)
        {
            if (const auto *reason = Asset::IridescenceConflictReason(Asset::IridescenceConflict(sheen, strength)))
            {
                return Core::BoundedText(reason);
            }
        }
        if (Asset::HasTransmissionEffect(value.material.transmissionFactor.value_or(base.transmissionFactor),
                value.material.metallic.value_or(base.metallic),
                base.slots[MetallicRoughness] || value.textures[MetallicRoughness]))
        {
            const auto conflict = Asset::ThinTransmissionConflict(value.material.alphaMode.value_or(base.alphaMode),
                value.material.clearcoatFactor.value_or(base.clearcoatFactor) > 0 || sheen || strength > 0 ||
                filmActive);
            if (const auto *reason = Asset::TransmissionConflictReason(conflict))
            {
                return Core::BoundedText(reason);
            }
        }
        // 清漆和各向异性均未启用时, 仅换绑复查普通法线覆盖. 规划, 提交和重放都按两端各自的几何校验.
        if (clearcoat || anisotropy || (rebind && value.textures[Normal]))
        {
            const auto baseUv = NormalUv(base, &value, Normal);
            const auto coatUv = clearcoat ? NormalUv(base, &value, CoatNormal) : std::nullopt;
            if (!baseUv && !primitive.hasSourceTangent && (anisotropy || coatUv))
            {
                return Core::BoundedText(anisotropy ? "Anisotropy requires source tangents or a usable base normal frame" :
                    "Clearcoat normal texture requires source tangents or a usable base normal frame");
            }
            if (check == MaterialCheck::Layout)
            {
                return std::nullopt;
            }
            // 核心覆盖可能只校验过 UV 存在性. 曾由扩展确认的基础框架, 可由同一 UV 继续使用.
            const auto *confirmed = previous && (base.hasClearcoatExtension || HasClearcoatOverride(*previous) ||
                base.hasAnisotropyExtension || HasAnisotropyOverride(*previous)) ? previous : nullptr;
            if (auto error = NormalFrameError(primitive, base, Normal, baseUv, confirmed, rebind))
            {
                return error;
            }
            // 同一 UV 的两槽共用未变换切线. 各自的采样变换在着色时应用, 此处只需校验一次角点框架.
            if (coatUv && coatUv != baseUv)
            {
                return NormalFrameError(primitive, base, CoatNormal, coatUv, confirmed, rebind);
            }
        }
        return std::nullopt;
    }

    std::optional<Core::BoundedText> TextureAssignmentError(const Asset::ModelRecord &model,
        const Asset::ModelPrimitive &primitive, const PrimitiveOverride *previous, Asset::MaterialSlot slot,
        std::optional<std::uint32_t> initialUv, bool verifyFrames)
    {
        const auto &base = model.materials[primitive.material];
        const auto index = static_cast<std::size_t>(slot);
        if (base.unlit && index != static_cast<std::size_t>(Asset::MaterialSlot::BaseColor))
        {
            return Core::BoundedText("Unlit supports only a base color texture");
        }
        // 仅替换图像不会改变已验证的槽组合或采样. 新槽则按实际提交时使用的起始 UV 预检.
        if (previous && previous->textures[index])
        {
            return std::nullopt;
        }
        const auto uv = initialUv.value_or(base.slots[index] ? base.slots[index]->texCoord : 0);
        if (uv >= primitive.hasUv.size() || !primitive.hasUv[uv])
        {
            return Core::BoundedText("Texture UV set is missing from this Primitive");
        }
        auto candidate = previous ? *previous : PrimitiveOverride{};
        candidate.textures[index].emplace().texCoord = initialUv;
        return CheckOverride(base, primitive, candidate, previous,
                             verifyFrames ? MaterialCheck::Assignment : MaterialCheck::Layout);
    }

    std::optional<Core::BoundedText> ValidateOverride(const Asset::ModelRecord &model,
                                                     const Asset::ModelPrimitive &primitive,
                                                     const PrimitiveOverride &value,
                                                     const PrimitiveOverride *previous, ModelConflict *rebind)
    {
        const auto &base = model.materials[primitive.material];
        if (const auto *error = MaterialError(value.material, base))
        {
            return Core::BoundedText(error);
        }
        return CheckOverride(base, primitive, value, previous, MaterialCheck::Commit, rebind);
    }

    /// @brief 对临时材质描述叠加已验证的实例字段. 源材质本身只读.
    static void ApplyMaterial(Asset::ModelMaterial &out, const MaterialOverride &value) noexcept
    {
        out.baseColor = value.baseColor.value_or(out.baseColor);
        out.emissive = value.emissive.value_or(out.emissive);
        out.metallic = value.metallic.value_or(out.metallic);
        out.roughness = value.roughness.value_or(out.roughness);
        out.normalScale = value.normalScale.value_or(out.normalScale);
        out.occlusionStrength = value.occlusionStrength.value_or(out.occlusionStrength);
        out.emissiveStrength = value.emissiveStrength.value_or(out.emissiveStrength);
        out.alphaMode = value.alphaMode.value_or(out.alphaMode);
        out.alphaCutoff = value.alphaCutoff.value_or(out.alphaCutoff);
        out.doubleSided = value.doubleSided.value_or(out.doubleSided);
        out.ior = value.ior.value_or(out.ior);
        out.specularFactor = value.specularFactor.value_or(out.specularFactor);
        out.specularColorFactor = value.specularColorFactor.value_or(out.specularColorFactor);
        out.clearcoatFactor = value.clearcoatFactor.value_or(out.clearcoatFactor);
        out.clearcoatRoughnessFactor = value.clearcoatRoughnessFactor.value_or(out.clearcoatRoughnessFactor);
        out.clearcoatNormalScale = value.clearcoatNormalScale.value_or(out.clearcoatNormalScale);
        out.sheenColorFactor = value.sheenColorFactor.value_or(out.sheenColorFactor);
        out.sheenRoughnessFactor = value.sheenRoughnessFactor.value_or(out.sheenRoughnessFactor);
        out.anisotropyStrength = value.anisotropyStrength.value_or(out.anisotropyStrength);
        out.anisotropyRotation = value.anisotropyRotation.value_or(out.anisotropyRotation);
        out.iridescenceFactor = value.iridescenceFactor.value_or(out.iridescenceFactor);
        out.iridescenceIor = value.iridescenceIor.value_or(out.iridescenceIor);
        out.iridescenceThicknessMinimum = value.iridescenceThicknessMinimum.value_or(out.iridescenceThicknessMinimum);
        out.iridescenceThicknessMaximum = value.iridescenceThicknessMaximum.value_or(out.iridescenceThicknessMaximum);
        out.transmissionFactor = value.transmissionFactor.value_or(out.transmissionFactor);
        out.thicknessFactor = value.thicknessFactor.value_or(out.thicknessFactor);
        out.attenuationColor = value.attenuationColor.value_or(out.attenuationColor);
        out.attenuationDistance = value.attenuationDistance.value_or(out.attenuationDistance);
        out.dispersion = value.dispersion.value_or(out.dispersion);
    }

    /// @brief 解析源图像和 sampler, 可分别以实例值替换.
    static EffectiveTexture ResolveTexture(const Asset::ModelRecord &model,
                                           const std::optional<Asset::ModelTextureSlot> &source,
                                           const TextureOverride *over, Asset::ImageUse use) noexcept
    {
        EffectiveTexture out;
        if (source)
        {
            out.slot = *source;
            const auto &texture = model.textures[source->texture];
            out.sampler = model.samplers[texture.sampler];
            out.image = &model.images[texture.image];
        }
        if (over)
        {
            if (over->image)
            {
                auto image = Asset::DescribeImage(over->image, use);
                assert(image);
                out.image = std::move(image->image);
                out.slot.use = use;
                out.slot.domain = image->domain;
                out.slot.alpha = image->alpha;
            }
            out.slot.texCoord = over->texCoord.value_or(out.slot.texCoord);
            out.slot.offset = over->offset.value_or(out.slot.offset);
            out.slot.scale = over->scale.value_or(out.slot.scale);
            out.slot.rotationRadians = over->rotationRadians.value_or(out.slot.rotationRadians);
            if (over->sampler != SamplerOverride{})
            {
                out.sampler.sourceIndex.reset();
                if (over->sampler.minFilter)
                {
                    out.sampler.minFilter = over->sampler.minFilter;
                }
                if (over->sampler.magFilter)
                {
                    out.sampler.magFilter = over->sampler.magFilter;
                }
                out.sampler.wrapS = over->sampler.wrapS.value_or(out.sampler.wrapS);
                out.sampler.wrapT = over->sampler.wrapT.value_or(out.sampler.wrapT);
            }
        }
        return out;
    }

    EffectiveMaterial ResolveMaterial(const Asset::ModelRecord &model, const Asset::ModelPrimitive &primitive,
                                      const PrimitiveOverride *value) noexcept
    {
        EffectiveMaterial result{model.materials[primitive.material], {}, {}};
        const auto &base = result.values.slots;
        result.iorSpecular = result.values.hasIorExtension || result.values.hasSpecularExtension;
        result.clearcoat = result.values.hasClearcoatExtension || (value && HasClearcoatOverride(*value));
        if (value)
        {
            ApplyMaterial(result.values, value->material);
            constexpr auto Specular = static_cast<std::size_t>(Asset::MaterialSlot::Specular);
            constexpr auto SpecularColor = static_cast<std::size_t>(Asset::MaterialSlot::SpecularColor);
            result.iorSpecular = result.iorSpecular || value->material.ior || value->material.specularFactor ||
                                 value->material.specularColorFactor || value->textures[Specular] ||
                                 value->textures[SpecularColor];
        }
        // 显式零值先覆盖源因子, Draw 再从有效颜色和强度选角色. 方向图 B 只影响单个片元.
        result.sheen = HasSheenColor(result.values.sheenColorFactor);
        result.anisotropy = result.values.anisotropyStrength > 0;
        result.sourceTangentUv = SourceTangentUv(result.values, primitive);
        for (std::size_t i = 0; i < base.size(); ++i)
        {
            const auto *over = value && value->textures[i] ? &*value->textures[i] : nullptr;
            if (base[i] || over)
            {
                result.textures[i] = ResolveTexture(model, base[i], over, TextureSlots[i].use);
            }
        }
        // 实例可只添加厚度图. 此时即使 maximum 为零, 非零 minimum 也可让部分片元参与薄膜颜色.
        result.iridescence = Asset::HasIridescenceEffect(result.values.iridescenceFactor,
            result.values.iridescenceThicknessMinimum, result.values.iridescenceThicknessMaximum,
            bool(result.textures[IridescenceThickness]));
        result.transmission = Asset::HasTransmissionEffect(result.values.transmissionFactor, result.values.metallic,
            bool(result.textures[MetallicRoughness]));
        result.volume = result.transmission && result.values.thicknessFactor > 0;
        result.volumeRecipe = result.values.hasVolumeExtension || (value && HasVolumeOverride(*value));
        return result;
    }
}
