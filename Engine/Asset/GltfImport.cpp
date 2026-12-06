#include "GltfImport.hpp"

/// @file
/// @brief 先收集静态模型全部有效输入并比较指纹, 内容变化后才分配几何和像素候选.

#include <algorithm>
#include <array>
#include <bit>
#include <cstring>
#include <span>
#include <utility>

#include "GltfGeometry.hpp"
#include "GltfScene.hpp"

namespace Physara::Asset
{
    SourceMaterialExtensions SourceExtensions(const ModelRecord &model, std::size_t materialIndex) noexcept
    {
        using Support = SourceExtensionSupport;
        using Extension = ModelExtension;
        using Slot = MaterialSlot;
        const auto &material = model.materials[materialIndex];
        SourceMaterialExtensions result{};
        // 局部回退会清掉保留标记和因子. 先读回退原因, 才能与源材质从未声明该层的情况区分.
        const auto set = [&result](Extension extension, bool present, bool active = true, bool omitted = false)
        {
            result[std::size_t(extension)] = omitted ? Support::Omitted : !present ? Support::Absent :
                active ? Support::Validated : Support::Inactive;
        };
        const auto nonzero = [](float value) { return value > 0; };
        const bool emissiveActive = !material.unlit && material.emissiveStrength > 0 &&
            std::ranges::any_of(material.emissive, nonzero);
        const bool coatActive = material.clearcoatFactor > 0;
        const bool sheenActive = std::ranges::any_of(material.sheenColorFactor, nonzero);
        const bool anisotropyActive = material.anisotropyStrength > 0;
        const bool iridescenceActive = HasIridescenceEffect(material.iridescenceFactor,
            material.iridescenceThicknessMinimum, material.iridescenceThicknessMaximum,
            material.slots[std::size_t(Slot::IridescenceThickness)].has_value());
        const bool transmissionActive = HasTransmissionEffect(material.transmissionFactor, material.metallic,
            material.slots[std::size_t(Slot::MetallicRoughness)].has_value());
        const bool volumeActive = transmissionActive && material.thicknessFactor > 0;

        set(Extension::Unlit, material.unlit);
        set(Extension::EmissiveStrength, material.hasEmissiveStrengthExtension, emissiveActive);
        set(Extension::Ior, material.hasIorExtension);
        set(Extension::Specular, material.hasSpecularExtension);
        set(Extension::Clearcoat, material.hasClearcoatExtension, coatActive);
        set(Extension::Sheen, material.hasSheenExtension, sheenActive);
        set(Extension::Anisotropy, material.hasAnisotropyExtension, anisotropyActive,
            material.anisotropySourceFallback != AnisotropySourceFallback::None);
        set(Extension::Iridescence, material.hasIridescenceExtension, iridescenceActive,
            material.iridescenceSourceFallback != IridescenceSourceFallback::None);
        set(Extension::Transmission, material.hasTransmissionExtension, transmissionActive,
            material.transmissionSourceFallback != TransmissionConflict::None);
        set(Extension::Volume, material.hasVolumeExtension, volumeActive, material.volumeSourceOmitted);
        // 与 GPU 材质行使用同一组 FP32 端点. 源几何能否在某个 View 以体积参绘, 由 Draw 单独判断.
        const auto dispersionIors = DispersionIorEndpoints(material.ior, material.dispersion);
        set(Extension::Dispersion, material.hasDispersionExtension, volumeActive && dispersionIors[0] != dispersionIors[1],
            material.dispersionSourceOmitted);
        if (material.hasSpecularGlossinessExtension)
        {
            result[std::size_t(Extension::SpecularGlossiness)] = Support::Omitted;
        }

        // 槽已在导入时校验. 按各槽的实际通道和源因子判断是否可能影响相应的材质输入或图层.
        const auto responds = [&](Slot slot, const ModelTextureSlot &texture) noexcept
        {
            // 只取 A 的通道在源图无 A 时固定为 1. 判断使用解码记录, 不扫描像素.
            const auto hasSourceAlpha = [&model, &texture]
            {
                const auto image = model.textures[texture.texture].image;
                return model.images[image].pixels.hasSourceAlpha;
            };
            switch (slot)
            {
            case Slot::BaseColor:
            {
                // 纹理和顶点 alpha 都在 [0, 1]. MASK 阈值为零或高于源 alpha 时, 覆盖结果固定.
                const bool maskCoverage = material.alphaMode == ModelAlpha::Mask && material.alphaCutoff > 0 &&
                    material.baseColor[3] >= material.alphaCutoff;
                const bool blendCoverage = material.alphaMode == ModelAlpha::Blend && material.baseColor[3] > 0;
                return std::ranges::any_of(std::span(material.baseColor).first<3>(), nonzero) ||
                    ((maskCoverage || blendCoverage) && hasSourceAlpha());
            }
            case Slot::MetallicRoughness: return material.metallic > 0 || material.roughness > 0;
            // scale 只缩放 XY. 即使为零, 法线的 Z 仍来自图像.
            case Slot::Normal: return true;
            case Slot::Occlusion: return material.occlusionStrength > 0;
            case Slot::Emissive: return emissiveActive;
            case Slot::Specular: return material.specularFactor > 0 && hasSourceAlpha();
            case Slot::SpecularColor:
                return material.specularFactor > 0 && material.ior != 1.f &&
                    std::ranges::any_of(material.specularColorFactor, nonzero);
            case Slot::Clearcoat:
            case Slot::ClearcoatNormal: return coatActive;
            case Slot::ClearcoatRoughness: return coatActive && material.clearcoatRoughnessFactor > 0;
            case Slot::SheenColor: return sheenActive;
            case Slot::SheenRoughness: return sheenActive && material.sheenRoughnessFactor > 0 && hasSourceAlpha();
            case Slot::Anisotropy: return anisotropyActive;
            case Slot::Iridescence: return iridescenceActive;
            case Slot::IridescenceThickness:
                return iridescenceActive && material.iridescenceThicknessMinimum != material.iridescenceThicknessMaximum;
            case Slot::Transmission: return transmissionActive;
            case Slot::VolumeThickness: return volumeActive;
            case Slot::Count: break;
            }
            return false;
        };
        auto &transform = result[std::size_t(Extension::TextureTransform)];
        // 没有声明变换时保留 Absent. 任一活动槽即可确认整份材质, 其余已保留槽仍已完成导入校验.
        for (std::size_t i = 0; i < material.slots.size(); ++i)
        {
            const auto &slot = material.slots[i];
            if (!slot || !slot->hasTransformExtension)
            {
                continue;
            }
            if (responds(static_cast<Slot>(i), *slot))
            {
                transform = Support::Validated;
                break;
            }
            transform = Support::Inactive;
        }
        return result;
    }
}

namespace Physara::Asset::Gltf
{
    /// @brief 在材质和几何全部通过校验后, 为文件声明补充分组概览. 单材质结论由固定材质数据给出.
    static void ReportSelectedSupport(ModelRecord &record)
    {
        using Support = SourceExtensionSupport;
        SourceMaterialExtensions selected{};
        if (!record.lights.empty())
        {
            selected[std::size_t(ModelExtension::PunctualLights)] = Support::Validated;
        }
        for (std::size_t materialIndex = 0; materialIndex < record.materials.size(); ++materialIndex)
        {
            const auto extensions = SourceExtensions(record, materialIndex);
            for (std::size_t i = 0; i < selected.size(); ++i)
            {
                // 枚举顺序使任一保留的输入优先于省略或缺席. 单个材质的回退原因仍随其固定记录查询.
                selected[i] = std::max(selected[i], extensions[i]);
            }
        }
        for (std::size_t i = 0; i < selected.size(); ++i)
        {
            if (selected[i] == Support::Absent && record.declaredExtensions[i] == ModelExtensionDeclaration::Absent)
            {
                continue;
            }
            auto &report = record.supportReport;
            report.Append(report.View().empty() ? "" : "\n");
            switch (selected[i])
            {
            case Support::Validated:
            case Support::Inactive: report.Append("Supported CPU extension: "); break;
            case Support::Omitted:
                report.Append(i == std::size_t(ModelExtension::SpecularGlossiness) ?
                    "Optional extension ignored; using core fallback: " : "No selected material retained extension: ");
                break;
            case Support::Absent: report.Append("Declared extension unused in selected scene: "); break;
            }
            report.Append(ModelExtensionNames[i]);
            if (selected[i] == Support::Inactive)
            {
                report.Append(" (no active effect in selected materials)");
            }
        }
    }

    /// @brief 保有额度跟随实际记录. 逆序析构先释放记录, 再归还该记录占用的几何容量.
    struct GeometryReservation
    {
        std::shared_ptr<ByteBudget> budget;
        std::size_t bytes = 0;

        ~GeometryReservation() { budget->Release(bytes); }
    };

    /// @brief 别名共享引用的控制块拥有记录及几何额度, 不让读者绕过记录寿命提前归还容量.
    struct ModelStorage
    {
        explicit ModelStorage(const std::shared_ptr<ByteBudget> &budget) : reservation{budget} {}

        GeometryReservation reservation;
        ModelRecord record;
    };

    /// @brief 使用已通过 Document::Parse 的源快照. GLB 首块是已验证长度的 JSON.
    static Core::Sha256Digest DescriptionFingerprint(const Core::ResourceBytes &source)
    {
        constexpr std::array magic{std::byte{'g'}, std::byte{'l'}, std::byte{'T'}, std::byte{'F'}};
        const std::span bytes(source.bytes);
        if (bytes.size() < magic.size() || !std::ranges::equal(bytes.first(magic.size()), magic))
        {
            return source.fingerprint;
        }
        constexpr std::size_t GlbHeaderBytes = 12;
        constexpr std::size_t ChunkHeaderBytes = 8;
        static_assert(std::endian::native == std::endian::little);
        std::uint32_t jsonBytes{};
        std::memcpy(&jsonBytes, bytes.data() + GlbHeaderBytes, sizeof(jsonBytes));
        const auto hash = Core::ComputeSha256(bytes.subspan(GlbHeaderBytes + ChunkHeaderBytes, jsonBytes));
        if (const auto *fingerprint = std::get_if<Core::Sha256Digest>(&hash))
        {
            return *fingerprint;
        }
        Reject(AssetError::HashFailed, "/", "Cannot compute model description fingerprint");
    }

    std::shared_ptr<ModelRecord>
    DecodeModel(const Core::ResourceBytes &source, const std::filesystem::path &root,
                ModelImportOptions options, const ImportLimits &limits,
                const std::optional<Core::Sha256Digest> &previous, const std::shared_ptr<ByteBudget> &pixels,
                const std::shared_ptr<ByteBudget> &geometry, std::stop_token stop)
    {
        Document document;
        document.Parse(source.bytes, limits.modelParseBytes, stop);
        const auto json = document.Root();
        auto storage = std::make_shared<ModelStorage>(geometry);
        auto &record = storage->record;
        record.source = source.source;
        // Scene 比较两份固定记录时需要本次打开文件的拼写, 目录规则和观测时点.
        record.insensitive = source.insensitive;
        record.nameObservedAt = source.nameObservedAt;
        SelectScene(json, options, stop, record);

        // 先固定层级和所有实际引用的资源. Geometry 此时只生成计划, 不展开最终顶点或解码像素.
        Resources resources(document, root, record.source, limits, source.bytes.size(), stop);
        Tables tables(json, resources, record);
        tables.PrepareNodes(stop);
        Geometry mesh(json, resources, tables, record, stop);
        record.inputFiles.push_back({record.source, source.fingerprint, source.bytes.size()});
        resources.AppendInputFiles(record);
        const auto fingerprint = FingerprintSource(record.inputFiles, record.sourceScene, stop);
        CheckStop(stop);
        if (!fingerprint)
        {
            Reject(AssetError::HashFailed, "/", "Cannot compute model sourceVersion");
        }
        record.sourceVersion = *fingerprint;
        if (previous == record.sourceVersion)
        {
            // 只有已选 buffer 和图像快照全部复核后才能复用, 避免重解码占用旧版本容量.
            return {};
        }

        // 完整构建后才交还候选. 任一步抛出时先销毁局部记录, 再退还已取得的几何/像素额度.
        // 依赖已在 Fingerprint 前全部固定, 文档核对信息与内容版本使用同一批真实字节.
        // 描述摘要用于判断映射, 与覆盖主文件和外部依赖的持久化源指纹分别记录.
        record.descriptionFingerprint = DescriptionFingerprint(source);
        mesh.Build(limits.modelGeometryBytes, *geometry, storage->reservation.bytes);
        tables.DecodeImages(limits, pixels, stop);
        // 固定源报告读取原图的通道信息. 解码后的像素统一为 RGBA, 仅凭输出格式无法判断源图是否含 A.
        ReportSelectedSupport(record);
        CheckStop(stop);
        return {std::move(storage), &record};
    }
}
