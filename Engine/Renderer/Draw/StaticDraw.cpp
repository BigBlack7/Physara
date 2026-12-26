#include "../Materials/StaticGpu.hpp"
#include "../Lighting/PunctualLights.hpp"
#include "../Lighting/ShadowSampling.hpp"

#include <algorithm>
#include <bitset>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstring>
#include <limits>
#include <string_view>
#include <variant>

#include <glm/gtc/type_ptr.hpp>

#include <Asset/StaticTangents.hpp>

/// @file
/// @brief 从冻结的 SceneFrame 为不透明表面, 折射, 排序混合及各阴影视图准备 Draw.
/// 模型候选与普通绘制共用几何和材质目录. 各工作集独立排列实例和间接命令, 同槽共用上传批.
/// 已选的行由工作集保活, 目录换代不改变在途批次的页内索引.

namespace Physara::Renderer::Detail
{
    /// @brief 按生成接口的列布局写入矩阵. 任一 double 分量超出有限 float 范围时返回 false.
    template <typename Columns, glm::length_t Size>
    static bool StoreMatrix(Columns &output, const glm::mat<Size, Size, double> &matrix) noexcept
    {
        for (glm::length_t column = 0; column < Size; ++column)
        {
            for (glm::length_t row = 0; row < Size; ++row)
            {
                const auto value = matrix[column][row];
                if (!(std::abs(value) <= (std::numeric_limits<float>::max)()))
                {
                    return false;
                }
                output[column].value[row] = static_cast<float>(value);
            }
        }
        return true;
    }

    /// @brief 比较光栅所用的投影与三段原点. 仅尾数变化也会使安全帧槽中的旧常量失效.
    static bool SameRasterTransform(const StaticAbi::ForwardView &a, const StaticAbi::ForwardView &b) noexcept
    {
        return a.originHigh == b.originHigh && a.originLow == b.originLow && a.originResidual == b.originResidual &&
            std::ranges::equal(a.clipFromOrigin, b.clipFromOrigin,
                               [](const auto &left, const auto &right) { return left.value == right.value; });
    }

    /// @brief 冷对象行与 CPU 体积准入数据, 共同由冻结对象版本产生.
    struct EncodedObject
    {
        StaticAbi::ForwardObject row;
        VolumeTransform volume;
    };

    /// @brief 编码对象与法线矩阵, 以及在图元世界基点附近求光照所需的仿射系数.
    /// @param anchor 已由固定图元的局部范围选出的光照基点.
    /// @return 完整 CPU 对象行或首个失败原因. 调用者可用源图元身份记录被跳过的表面.
    static std::variant<EncodedObject, std::string_view>
    EncodeObject(const SceneObject &object, const std::array<float, 3> &anchor) noexcept
    {
        constexpr std::string_view invalidFrame = "instance transform cannot form a GPU surface frame";
        StaticAbi::ForwardObject row{};
        const auto worldFromLocal = glm::make_mat4(object.worldFromLocal.data());
        if (object.orientation == 0 || !StoreMatrix(row.worldFromLocal, worldFromLocal))
        {
            return invalidFrame;
        }
        // 选取靠近几何的世界基点并窄化一次. 光栅, 眼点和局部灯从同一基点消去世界平移.
        const auto worldAnchor = worldFromLocal * glm::dvec4(anchor[0], anchor[1], anchor[2], 1.0);
        const std::array position{worldAnchor.x, worldAnchor.y, worldAnchor.z};
        if (!StoreGpuVector(row.lightingAnchor, position))
        {
            return "lighting anchor exceeds the GPU position range";
        }

        // A 取对象行里已经舍入的世界基点. 顶点计算 M * p + (T - A), 片元从灯位或眼点减去同一个 A.
        std::array<double, 3> shift{};
        for (std::uint32_t axis = 0; axis < shift.size(); ++axis)
        {
            shift[axis] = worldFromLocal[3][axis] - row.lightingAnchor[axis];
        }
        if (!StoreGpuVector(row.lightingShiftHigh, shift))
        {
            return "lighting translation relative to the anchor exceeds the GPU position range";
        }
        for (std::uint32_t axis = 0; axis < shift.size(); ++axis)
        {
            const auto translation = worldFromLocal[3][axis];
            const auto base = row.lightingAnchor[axis];
            // 低位合并 double 计算 T - A 时的舍入余量, 以及将结果窄化为 FP32 时的余量.
            const auto roundedBase = translation - shift[axis];
            const auto error = (translation - (shift[axis] + roundedBase)) + (roundedBase - base);
            row.lightingShiftLow[axis] =
                static_cast<float>((shift[axis] - row.lightingShiftHigh[axis]) + error);
        }

        // 法线沿用 GPU 矩阵. 光照另存线性系数窄化的余量以恢复仿射顶点位置.
        glm::dmat3 linear(1.0);
        for (std::uint32_t c = 0; c < 3; ++c)
        {
            const auto &column = row.worldFromLocal[c].value;
            linear[c] = glm::dvec3(column[0], column[1], column[2]);
            for (std::uint32_t r = 0; r < 3; ++r)
            {
                row.lightingLinearLow[c].value[r] = static_cast<float>(worldFromLocal[c][r] - linear[c][r]);
            }
        }
        const auto determinant = glm::determinant(linear);
        if (determinant == 0 || (determinant < 0) != (object.orientation < 0))
        {
            return invalidFrame;
        }
        const auto normal = glm::transpose(glm::inverse(linear));
        // 等比缩放法线矩阵保留单位方向.
        double scale = 0.0;
        for (std::uint32_t c = 0; c < 3; ++c)
        {
            for (std::uint32_t r = 0; r < 3; ++r)
            {
                scale = std::max(scale, std::abs(normal[c][r]));
            }
        }
        if (!(scale > 0) || !StoreMatrix(row.normalFromLocal, glm::dmat4(normal / scale)))
        {
            return invalidFrame;
        }
        row.orientation = static_cast<float>(object.orientation);
        const auto volume = EncodeVolumeTransform(glm::dmat3(worldFromLocal));
        row.volumeScale = volume.scale;
        return EncodedObject{row, volume};
    }

    /// @brief 依次表示可复用的 GPU 行, 尚待分配的 CPU 编码, 或该图元的静态拒绝原因.
    using ObjectPreparation = std::variant<std::shared_ptr<ObjectStorage>, EncodedObject, std::string_view>;

    /// @brief 按实体和局部基点定位对象行, 再核对该行的变换代. 命中时取得独立的强引用.
    /// 同一实体可有多个基点. 未命中时先保留 CPU 编码, 几何可绘后才申请页区间.
    static ObjectPreparation ResolveObject(const ForwardDevice &device, const ObjectRowKey &key,
                                           const SceneObject &source, ForwardEncodingCounts &encodings)
    {
        if (const auto found = device.objects.find(key);
            found != device.objects.end() && device.Current(*found->second.resident) &&
            source.transformRevision == found->second.transformRevision)
        {
            return found->second.resident;
        }
        ++encodings.objects;
        const auto encoded = EncodeObject(source, key.second);
        if (const auto *failure = std::get_if<std::string_view>(&encoded))
        {
            return *failure;
        }
        return std::get<EncodedObject>(encoded);
    }

    /// @brief 按未乘厚度纹理的因子检查三个轴向乘积. 缓存命中和新编码对象共用同一准入条件.
    static VolumeFallback CheckVolumePath(const ObjectPreparation &object, float thickness) noexcept
    {
        const auto *resident = std::get_if<std::shared_ptr<ObjectStorage>>(&object);
        const auto &volume = resident ? (*resident)->volume : std::get<EncodedObject>(object).volume;
        return volume.CheckPath(thickness);
    }

    /// @brief 比较实际 ABI 字段, 避免把 padding 或场景全局版本当成材质变化.
    static bool SameMaterial(const StaticAbi::ForwardMaterial &a, const StaticAbi::ForwardMaterial &b) noexcept
    {
        if (a.baseColor != b.baseColor || a.emissive != b.emissive || a.surface != b.surface ||
            a.normalBasis != b.normalBasis || a.alphaCutoff != b.alphaCutoff || a.alphaMode != b.alphaMode ||
            a.unlit != b.unlit || a.ior != b.ior || a.specular != b.specular || a.clearcoat != b.clearcoat ||
            a.coatNormalBasis != b.coatNormalBasis || a.sheen != b.sheen || a.anisotropy != b.anisotropy ||
            a.iridescence != b.iridescence || a.transmissionFactor != b.transmissionFactor ||
            a.thicknessFactor != b.thicknessFactor || a.dispersionIorEndpoints != b.dispersionIorEndpoints ||
            a.volumeAbsorption != b.volumeAbsorption)
        {
            return false;
        }
        for (std::size_t i = 0; i < a.uvX.size(); ++i)
        {
            if (a.uvX[i].value != b.uvX[i].value || a.uvY[i].value != b.uvY[i].value)
            {
                return false;
            }
        }
        return true;
    }

    /// @brief 从已验证的合成材质编码标准因子和每槽 UV 仿射. 缺席用负集合号表示.
    static StaticAbi::ForwardMaterial EncodeMaterial(const Scene::EffectiveMaterial &material) noexcept
    {
        const auto &source = material.values;
        StaticAbi::ForwardMaterial out{};
        out.baseColor = source.baseColor;
        out.emissive = {source.emissive[0], source.emissive[1], source.emissive[2], source.emissiveStrength};
        out.surface = {source.metallic, source.roughness, source.occlusionStrength, source.normalScale};
        out.alphaCutoff = source.alphaCutoff;
        static_assert(std::uint32_t(Asset::ModelAlpha::Opaque) == StaticAbi::AlphaModeOpaque &&
                      std::uint32_t(Asset::ModelAlpha::Mask) == StaticAbi::AlphaModeMask &&
                      std::uint32_t(Asset::ModelAlpha::Blend) == StaticAbi::AlphaModeBlend);
        out.alphaMode = std::uint32_t(source.alphaMode);
        out.unlit = source.unlit ? 1u : 0u;
        out.ior = source.ior;
        out.transmissionFactor = source.transmissionFactor;
        out.thicknessFactor = source.thicknessFactor;
        out.dispersionIorEndpoints = Asset::DispersionIorEndpoints(source.ior, source.dispersion);
        // 无限距离保留零初始化的 RGB, 三个通道在任意光程下均采用单位透过率.
        if (const auto meters = source.attenuationDistance.meters)
        {
            // w 保留世界距离的 log2, 避免很小的正距离进入片元除法后下溢.
            // RGB 为每单位衰减距离的光学厚度. 黑色通道用 -1 表示完全吸收.
            for (std::size_t channel = 0; channel < 3; ++channel)
            {
                const auto color = source.attenuationColor[channel];
                out.volumeAbsorption[channel] = color > 0 ? -std::log(color) : -1.f;
            }
            out.volumeAbsorption[3] = std::log2(*meters);
        }
        out.specular = {source.specularColorFactor[0], source.specularColorFactor[1], source.specularColorFactor[2],
                        source.specularFactor};
        out.clearcoat = {source.clearcoatFactor, source.clearcoatRoughnessFactor, source.clearcoatNormalScale,
                         material.iorSpecular ? 1.f : 0.f};
        out.sheen = {source.sheenColorFactor[0], source.sheenColorFactor[1], source.sheenColorFactor[2],
                     source.sheenRoughnessFactor};
        if (material.anisotropy)
        {
            // 材质行存旋转矩阵的第一列. 片元共享这对 cos/sin, 方向纹理仍按自己的 UV 仿射取样.
            out.anisotropy = {source.anisotropyStrength, std::cos(source.anisotropyRotation),
                              std::sin(source.anisotropyRotation), material.iorSpecular ? 1.f : 0.f};
        }
        if (material.iridescence)
        {
            // 保留源端点顺序. 两个薄膜角色从 clearcoat.w 读取基底类型, 独立薄膜也使用此标记.
            out.iridescence = {source.iridescenceFactor, source.iridescenceIor, source.iridescenceThicknessMinimum,
                               source.iridescenceThicknessMaximum};
        }
        static_assert(out.uvX.size() == Scene::MaterialSlotCount && out.uvY.size() == Scene::MaterialSlotCount);
        for (std::size_t i = 0; i < material.textures.size(); ++i)
        {
            const auto &texture = material.textures[i];
            if (!texture)
            {
                out.uvX[i].value[3] = -1.f;
                continue;
            }
            const auto &slot = texture->slot;
            const auto c = std::cos(slot.rotationRadians);
            const auto s = std::sin(slot.rotationRadians);
            out.uvX[i].value = {c * slot.scale[0], -s * slot.scale[1], slot.offset[0], float(slot.texCoord)};
            out.uvY[i].value = {s * slot.scale[0], c * slot.scale[1], slot.offset[1], 0.f};
            if (i == NormalSlot || i == CoatNormalSlot)
            {
                // 此预览 profile 用 Q=R*diag(signX,signY) 的逆确定框架朝向.
                // scale 的绝对值只改变采样频率, 零轴沿正向作常量坐标采样, 不在此对完整 UV 仿射求逆.
                const auto sx = slot.scale[0] < 0.f ? -1.f : 1.f;
                const auto sy = slot.scale[1] < 0.f ? -1.f : 1.f;
                auto &basis = i == NormalSlot ? out.normalBasis : out.coatNormalBasis;
                basis = {sx * c, -sy * s, sx * sy, 0.f};
            }
        }
        return out;
    }

    /// @brief 内嵌图片由模型及源 image 下标解释, 外置图片按自身固定的身份/版本解释.
    static std::shared_ptr<ResidentTexture> PrepareSlot(ForwardDevice &device, UploadBatch &uploads,
        const AssetVersionKey &model, const Scene::EffectiveTexture &texture, bool mips)
    {
        if (const auto *image = std::get_if<const Asset::ModelImage *>(&texture.image))
        {
            return PrepareTexture(device, uploads, {false, model, (*image)->sourceIndex, texture.slot.domain, mips},
                                  (*image)->pixels);
        }
        const auto &image = *std::get<Asset::ImageVersion>(texture.image);
        return PrepareTexture(device, uploads, {true, Version(image.asset, image.revision), 0, texture.slot.domain, mips},
                              image.image);
    }

    /// @brief 取得能按当前覆盖代直接用于路由和绘制的已准备行.
    static const MaterialEntry *FindMaterial(const ForwardDevice &device, const MaterialKey &key,
                                             std::uint64_t revision) noexcept
    {
        const auto found = device.materials.find(key);
        if (found != device.materials.end() && found->second.revision == revision &&
            device.Current(*found->second.resident))
        {
            return &found->second;
        }
        return nullptr;
    }

    /// @brief 由有效纹理槽一次确定各表面角色所需的属性和双面状态.
    static MaterialGeometry MaterialRequirements(const Scene::EffectiveMaterial &material) noexcept
    {
        MaterialGeometry result{.doubleSided = material.values.doubleSided};
        const bool masked = material.values.alphaMode == Asset::ModelAlpha::Mask;
        const bool coatEnabled = material.values.clearcoatFactor > 0.f;
        for (std::size_t i = 0; i < material.textures.size(); ++i)
        {
            if ((i >= IorSpecularTextureCount && i < ClearcoatTextureCount && !coatEnabled) ||
                (i >= ClearcoatTextureCount && i < SheenTextureCount && !material.sheen) ||
                (i >= SheenTextureCount && i < AnisotropyTextureCount && !material.anisotropy) ||
                (i >= AnisotropyTextureCount && i < StaticAbi::TransmissionTextureIndex && !material.iridescence) ||
                (i == StaticAbi::TransmissionTextureIndex && !material.transmission) ||
                (i == StaticAbi::VolumeThicknessTextureIndex && !material.volume))
            {
                continue;
            }
            if (const auto &slot = material.textures[i])
            {
                const auto uv = slot->slot.texCoord == 0 ? VertexUv0 : VertexUv1;
                auto &attributes = i < CoreMaterialTextureCount ? result.attributes :
                    i < IorSpecularTextureCount ? result.specularAttributes :
                    i < ClearcoatTextureCount ? result.coatAttributes :
                    i < SheenTextureCount ? result.sheenAttributes :
                    i < AnisotropyTextureCount ? result.anisotropyAttributes :
                    i < StaticAbi::TransmissionTextureIndex ? result.iridescenceAttributes :
                    i == StaticAbi::TransmissionTextureIndex ? result.transmissionAttributes :
                    result.volumeAttributes;
                attributes |= uv;
                if (i < AuxSurfaceTextureCount && (i != 0 || masked))
                {
                    result.surfaceAttributes |= uv;
                }
            }
        }
        if (const auto &normal = material.textures[NormalSlot])
        {
            result.attributes |= VertexTangent;
            result.surfaceAttributes |= VertexTangent;
            result.normalUv = static_cast<std::int8_t>(normal->slot.texCoord);
        }
        if (const auto &normal = material.textures[CoatNormalSlot]; coatEnabled && normal)
        {
            result.coatAttributes |= VertexTangent;
            result.coatNormalUv = static_cast<std::int8_t>(normal->slot.texCoord);
            if (result.normalUv >= 0 && result.normalUv != result.coatNormalUv)
            {
                result.coatAttributes |= VertexCoatTangent;
            }
        }
        // 多种颜色角色共用核心和 IOR/specular 两种基底. 单独冻结此位, 使顶点流和颜色回执匹配同一材质.
        result.iorSpecularBase = material.iorSpecular;
        using Color = MaterialColorProfile;
        if (material.anisotropy)
        {
            result.anisotropyAttributes |= VertexTangent;
        }
        result.color = material.transmission ? (material.volume ? Color::Volume : Color::Refractive) :
            material.iridescence ? (material.clearcoat ? Color::IridescenceClearcoat : Color::Iridescence) :
            material.anisotropy ? Color::Anisotropy :
            material.sheen ? (material.clearcoat ? Color::SheenClearcoat : Color::Sheen) :
            material.clearcoat ? Color::Clearcoat : material.iorSpecular ? Color::IorSpecular : Color::Core;
        const auto &baseColor = material.textures.front();
        if (masked && baseColor)
        {
            result.shadowAttributes = baseColor->slot.texCoord == 0 ? VertexUv0 : VertexUv1;
        }
        return result;
    }

    /// @brief 按表页与实际采样集合共用预解析绑定. 首槽可替换为当前覆盖配方使用的资源.
    static MaterialBinding PrepareMaterialBinding(ForwardDevice &device, const MaterialRow &row,
        const ResidentTexture &base, RHI::Sampler *baseSampler,
        std::string_view failureReason = "Cannot prepare Forward material table binding")
    {
        auto sampling = row.sampling;
        sampling[0] = reinterpret_cast<std::uintptr_t>(&base);
        sampling[1] = reinterpret_cast<std::uintptr_t>(baseSampler);
        auto &cached = device.materialBindings[{row.storage.page->ordinal, sampling}];
        ++device.materialBindingRequests;
        if (auto binding = cached.lock())
        {
            ++device.materialBindingHits;
            return binding;
        }
        // 集合绑定整张材质页. 即使实例的数值行不同, 页和采样组合相同时也可共用该集合.
        // UV 数组按材质槽连续编号. 扩展的图像和 sampler 绑定跳过固定的 t5 材质表.
        RHI::BindingSetDesc bindings;
        bindings.AddItem(RHI::BindingSetItem::StructuredBuffer_SRV(StaticAbi::MaterialTableSlot,
                                                                  row.storage.page->buffer.Get()));
        for (std::uint32_t i = 0; i < row.textures.size(); ++i)
        {
            static_assert(StaticAbi::SpecularTextureSlot == StaticAbi::SpecularTextureIndex + 1 &&
                          StaticAbi::SpecularColorTextureSlot == StaticAbi::SpecularColorTextureIndex + 1 &&
                          StaticAbi::ClearcoatTextureSlot == StaticAbi::ClearcoatTextureIndex + 1 &&
                          StaticAbi::ClearcoatRoughnessTextureSlot == StaticAbi::ClearcoatRoughnessTextureIndex + 1 &&
                          StaticAbi::ClearcoatNormalTextureSlot == StaticAbi::ClearcoatNormalTextureIndex + 1 &&
                          StaticAbi::SheenColorTextureSlot == StaticAbi::SheenColorTextureIndex + 1 &&
                          StaticAbi::SheenRoughnessTextureSlot == StaticAbi::SheenRoughnessTextureIndex + 1 &&
                          StaticAbi::AnisotropyTextureSlot == StaticAbi::AnisotropyTextureIndex + 1 &&
                          StaticAbi::IridescenceTextureSlot == StaticAbi::IridescenceTextureIndex + 1 &&
                          StaticAbi::IridescenceThicknessTextureSlot ==
                              StaticAbi::IridescenceThicknessTextureIndex + 1 &&
                          StaticAbi::TransmissionTextureSlot == StaticAbi::TransmissionTextureIndex + 1 &&
                          StaticAbi::VolumeThicknessTextureSlot == StaticAbi::VolumeThicknessTextureIndex + 1);
            const auto slot = i + (i >= StaticAbi::MaterialTableSlot ? 1u : 0u);
            const auto &texture = i == 0 ? base : *row.textures[i];
            bindings.AddItem(RHI::BindingSetItem::Texture_SRV(slot, texture.texture.Get())
                .SetSubresources(texture.sampling));
            bindings.AddItem(RHI::BindingSetItem::Sampler(slot, i == 0 ? baseSampler : row.samplers[i].Get()));
        }
        auto binding = device.device.CreateBindingSet(bindings, device.activeShaders->programs.layouts[2].Get());
        if (!binding)
        {
            Reject(ViewSettingReason::ScenePreparationFailed, failureReason);
        }
        // 别名指向句柄, 控制块持有计数对象. 缓存里的弱引用失效后, 目录项本身不再占用集合计数.
        auto owner = std::make_shared<ResidentMaterialBinding>(device.capacity, std::move(binding));
        MaterialBinding shared(owner, std::addressof(owner->binding));
        cached = shared;
        ++device.materialBindingGeneration;
        return shared;
    }

    /// @brief 路由只取决于冻结的有效材质, 可以供不同 View 的表面和颜色角色复用.
    static OpaqueSurfaceRoute SurfaceRoute(const Scene::EffectiveMaterial &material) noexcept
    {
        if (material.values.unlit)
        {
            return OpaqueSurfaceRoute::Unlit;
        }
        if (material.transmission)
        {
            return OpaqueSurfaceRoute::Refractive;
        }
        return SupportsSortedAlphaBlend(material) ? OpaqueSurfaceRoute::CoreDeferred :
                                                    OpaqueSurfaceRoute::OpaqueForwardExtension;
    }

    /// @brief 准备新覆盖代或补齐缓存行的实际采样槽. 相同字段及绑定沿用原存储.
    static std::shared_ptr<MaterialRow> PrepareMaterial(ForwardDevice &device, StaticDrawWork &frame,
        const MaterialKey &key, std::uint64_t revision, const Scene::EffectiveMaterial &material,
        const MaterialGeometry &geometry, const MaterialRow *cachedRow, OpaqueSurfaceRoute route,
        std::uint32_t sampledSlots)
    {
        auto &uploads = frame.uploads;
        const auto values = cachedRow ? cachedRow->values : EncodeMaterial(material);
        if (!cachedRow)
        {
            ++frame.encodings.materials;
        }
        // 覆盖行除 ABI 数值外还比较实际纹理代和 sampler, 同一路径的新像素也须建立新行.
        std::array<std::shared_ptr<ResidentTexture>, Scene::MaterialSlotCount> textures;
        std::array<RHI::SamplerHandle, Scene::MaterialSlotCount> samplers;
        const auto first = std::get<4>(key) == MaterialUse::OpaqueAuxiliary ? CoverageTextureCount : 0;
        assert((sampledSlots & (1u << first)) != 0);
        for (std::size_t i = first; i < textures.size(); ++i)
        {
            const bool unusedSpecular = i >= CoreMaterialTextureCount && i < IorSpecularTextureCount &&
                !geometry.iorSpecularBase;
            const bool unusedCoat = i >= IorSpecularTextureCount && i < ClearcoatTextureCount &&
                                    values.clearcoat[0] == 0.f;
            if ((sampledSlots & (1u << i)) == 0 || unusedSpecular || unusedCoat)
            {
                // 实际颜色角色之外的槽及未生效的子层借用本行已有视图, 只补原生集合.
                textures[i] = textures[first];
                samplers[i] = samplers[first];
                continue;
            }
            const auto &active = material.textures[i];
            const auto sampler = EffectiveSampler(active ? active->sampler : Asset::ModelSampler{});
            samplers[i] = PrepareSampler(device, sampler);
            textures[i] = active ? PrepareSlot(device, uploads, std::get<0>(key), *active, sampler[0] >= 9984)
                                 : WhiteTexture(device, uploads);
        }
        // SurfaceAux 的基色绑定服务 MASK 分支. OPAQUE 时借用该行已准备的表面图像,
        // 使原生配方与图读登记同一已准备的资源.
        std::ranges::fill(std::span(textures).first(first), textures[first]);
        std::ranges::fill(std::span(samplers).first(first), samplers[first]);
        if (const auto found = device.materials.find(key);
            found != device.materials.end() && device.Current(*found->second.resident))
        {
            auto &entry = found->second;
            auto &row = *entry.resident;
            if (row.route == route && row.sampledSlots == sampledSlots && SameMaterial(row.values, values) &&
                row.textures == textures && row.samplers == samplers)
            {
                // 这些字段只参与后续准备. 在途 Draw 已保存自己的路由和 Pipeline.
                entry.revision = revision;
                entry.geometry = geometry;
                device.Use(row);
                ++device.materialHits;
                return entry.resident;
            }
        }
        constexpr auto rowBytes = sizeof(StaticAbi::ForwardMaterial);
        device.Reserve(rowBytes, ResidentStorage::PageSlice);
        auto row = std::make_shared<MaterialRow>(device.capacity, rowBytes, true);
        row->values = values;
        row->route = route;
        row->sampledSlots = sampledSlots;
        row->textures = std::move(textures);
        row->samplers = std::move(samplers);
        device.AllocateSlice(row->storage, *row, GraphUsage::ShaderRead, std::uint8_t(TableLayout::Materials),
                             rowBytes, rowBytes, StaticAbi::MaterialRowsCapacity);
        for (std::size_t i = 0; i < row->textures.size(); ++i)
        {
            row->sampling[2 * i] = reinterpret_cast<std::uintptr_t>(row->textures[i].get());
            row->sampling[2 * i + 1] = reinterpret_cast<std::uintptr_t>(row->samplers[i].Get());
        }
        row->binding = PrepareMaterialBinding(device, *row, *row->textures.front(), row->samplers.front().Get());
        device.Use(*row);
        uploads.Add(row, row->storage, std::as_bytes(std::span(&values, 1)));
        if (const auto previous = device.materials.find(key); previous != device.materials.end())
        {
            previous->second.resident->MarkRetiring();
            previous->second.resident->storage.Retire();
        }
        device.materials.insert_or_assign(key, MaterialEntry{revision, geometry, row});
        ++device.materialGeneration;
        return row;
    }

    /// @brief GPU 顶点只打包选中的流. 静态索引的源空间和绕序保持不变.
    static void PackVertices(std::span<std::byte> target, const Asset::ModelPrimitive &primitive,
                             std::uint8_t attributes, const VertexLayout &layout,
                             std::span<const std::array<float, 4>> coatTangents) noexcept
    {
        for (std::size_t i = 0; i < primitive.vertices.size(); ++i)
        {
            const auto &vertex = primitive.vertices[i];
            const auto store = [&](std::size_t slot, const auto &field)
            {
                std::memcpy(target.data() + layout.offsets[slot], field.data(), sizeof(field));
            };
            store(0, vertex.position);
            store(1, vertex.normal);
            store(2, vertex.color);
            if ((attributes & VertexUv0) != 0)
            {
                store(3, vertex.uv[0]);
            }
            if ((attributes & VertexUv1) != 0)
            {
                store(4, vertex.uv[1]);
            }
            if ((attributes & VertexTangent) != 0)
            {
                store(5, vertex.tangent);
            }
            if (!coatTangents.empty())
            {
                store(6, coatTangents[i]);
            }
            target = target.subspan(layout.stride);
        }
    }

    using GeometryResult = std::variant<std::shared_ptr<GeometryRef>, Core::BoundedText>;

    /// @brief 优先重用同版及同布局几何. 有效 normal UV 变化时用共享导入算法生成新的接缝索引.
    static GeometryResult PrepareGeometry(ForwardDevice &device, UploadBatch &uploads, const GeometryKey &key,
                                          const Asset::ModelPrimitive &source, bool primaryIsCoat)
    {
        if (const auto found = device.geometry.find(key);
            found != device.geometry.end() && device.Current(*found->second))
        {
            device.Use(*found->second);
            return found->second;
        }
        std::optional<Asset::NormalUvGeometry> rebuilt;
        const auto primary = static_cast<Asset::TangentSource>(std::get<4>(key));
        const auto secondary = static_cast<Asset::TangentSource>(std::get<5>(key));
        if (primary >= Asset::TangentSource::Uv0 || secondary != Asset::TangentSource::Absent)
        {
            auto result = Asset::BuildNormalUvGeometry(source, primary, secondary, Asset::StaticTangentWorkLimit,
                primaryIsCoat ? "clearcoatNormalTexture.texCoord" : "normalTexture.texCoord");
            if (const auto *error = std::get_if<Asset::AssetFailure>(&result))
            {
                if (error->reason == Asset::AssetError::ModelByteLimit)
                {
                    throw ForwardFailure{ViewSettingReason::SceneResidencyLimit, error->description};
                }
                return error->description;
            }
            rebuilt = std::get<Asset::NormalUvGeometry>(std::move(result));
        }
        const auto &primitive = rebuilt ? rebuilt->primitive : source;
        const auto attributes = std::get<3>(key);
        const auto layout = StaticVertexLayout(attributes);
        const auto indexBytes = std::as_bytes(std::span(primitive.indices));
        if (primitive.vertices.size() > ForwardBufferLimit / layout.stride || indexBytes.size() > ForwardBufferLimit)
        {
            Reject(ViewSettingReason::SceneResidencyLimit, "Primitive vertex or index storage exceeds the buffer limit");
        }
        const auto vertexBytes = primitive.vertices.size() * layout.stride;
        uploads.ReserveWrites(vertexBytes + indexBytes.size(), 2);
        device.Reserve(vertexBytes + indexBytes.size(), ResidentStorage::PageSlice);
        auto geometry = std::make_shared<GeometryRef>(device.capacity, vertexBytes + indexBytes.size(), true);
        geometry->key = key;
        geometry->indexCount = static_cast<std::uint32_t>(primitive.indices.size());
        // 共享顶点绑定取页起点, 页内区间须能换算成整数 baseVertex.
        device.AllocateSlice(geometry->vertices, *geometry, GraphUsage::VertexBuffer, attributes, vertexBytes,
                             layout.stride);
        device.AllocateSlice(geometry->indices, *geometry, GraphUsage::IndexBuffer, 0, indexBytes.size(),
                             sizeof(std::uint32_t));
        std::vector<std::byte> packed(vertexBytes);
        PackVertices(packed, primitive, attributes, layout,
                     rebuilt ? std::span<const std::array<float, 4>>(rebuilt->coatTangents) :
                         std::span<const std::array<float, 4>>{});
        const auto &vertices = geometry->vertices;
        const auto &indices = geometry->indices;
        // 两项写入共用几何代, 各自携带目的页偏移. 确认时须同时找到顶点和索引的生产 Pass.
        uploads.buffers.push_back({geometry, vertices.page->buffer, std::move(packed),
                                   GraphUploadSource::ForwardStatic, vertices.range.byteOffset, vertices.page.get()});
        uploads.buffers.push_back({geometry, indices.page->buffer, {indexBytes.begin(), indexBytes.end()},
                                   GraphUploadSource::ForwardStatic, indices.range.byteOffset, indices.page.get()});
        device.Use(*geometry);
        if (const auto previous = device.geometry.find(key); previous != device.geometry.end())
        {
            previous->second->Retire();
        }
        device.geometry.insert_or_assign(key, geometry);
        return geometry;
    }

    /// @brief 在有界信息中记录跳过项的源身份. 混合 profile 仍可绘制已支持部分.
    static void DescribeSkipped(StaticDrawWork &frame, const Asset::ModelRecord &model, const PrimitiveRef &ref,
                                std::string_view reason)
    {
        if (!frame.degradation)
        {
            frame.degradation.emplace();
        }
        else
        {
            frame.degradation->Append(" | ");
        }
        auto &text = *frame.degradation;
        if (text.WasTruncated())
        {
            return;
        }
        text.Append("Skipped glTF mesh ");
        text.Append(std::to_string(model.meshes[ref.mesh].sourceIndex));
        text.Append(" primitive ");
        text.Append(std::to_string(ref.sourceSlot));
        text.Append(": ");
        text.Append(reason);
    }

    /// @brief 以当前眼点为主光栅原点, 编码投影, 模式及活动灯表的两段计数.
    /// 只在槽安全且字段已改变或上传未接受时排入写入.
    static void PrepareViewRow(ForwardDevice &device, ForwardFrameData &frame, const PreparedView &view,
                               PreviewMode mode)
    {
        StaticAbi::ForwardView value{};
        const auto &camera = *view.camera;
        const std::span basis(camera.worldFromView);
        const auto eye = basis.subspan<12, 3>();
        if (!StoreGpuPosition(value.originHigh, value.originLow, value.originResidual, eye))
        {
            Reject(ViewSettingReason::InvalidProjection, "Forward raster origin exceeds the GPU float range");
        }
        // 光栅与屏幕恢复共用这三段眼点. 矩阵只旋转相对位移并应用本次渲染投影, 保留实际抖动.
        const auto viewFromOrigin = glm::dmat4(glm::dmat3(glm::make_mat4(camera.viewFromWorld.data())));
        if (!StoreMatrix(value.clipFromOrigin, glm::make_mat4(camera.renderClipFromView.data()) * viewFromOrigin))
        {
            Reject(ViewSettingReason::InvalidProjection, "Forward clip transform exceeds the GPU float range");
        }
        value.mode = static_cast<std::uint32_t>(mode);
        value.preExposure = camera.exposure.preExposure;
        const auto &rect = frame.source.layout.rect;
        value.renderRect = {rect.x, rect.y, rect.extent.width, rect.extent.height};
        // 尚未准备配对历史的控制量时沿用槽内值. Direct 等模式切换反射请求即可复用已上传的整行.
        const auto &previous = frame.viewValues;
        value.reflectionLodOffset = previous ? previous->reflectionLodOffset : 0.f;
        if (frame.reflectionControls)
        {
            // 为可能追踪的计划按当前栅格更新 LOD. 1 米视深处的像素间距 2/(H*Pyy) 在宽视场仍为正.
            constexpr double sigma = 22.0 / 6.0;
            value.reflectionLodOffset = static_cast<float>(std::log2(double(rect.extent.height)) +
                std::log2(std::abs(camera.renderClipFromView[5])) - std::log2(2.0 * std::sqrt(2.0) * sigma));
        }
        if (!frame.refraction.draws.empty())
        {
            value.refractionMaxMip = RefractionMipCount(rect.extent) - 1;
            // 材质行可供两路 View 共用. 仅本路参绘的 RGB 体积打开开关, 每个片元再检查自己的端点和厚度.
            value.dispersionRgb = std::ranges::any_of(frame.refraction.draws, [](const auto &draw)
            {
                return draw.dispersionQuality == DispersionQuality::Rgb;
            }) ? 1u : 0u;
        }
        if (frame.activeLights)
        {
            value.directionalCount = frame.activeLights->directionalCount;
            value.localCount = frame.activeLights->localCount;
        }
        value.orthographic = camera.orthographic ? 1u : 0u;
        if (camera.orthographic)
        {
            // 正交 BRDF 使用相机世界 +Z. 光栅原点仍为眼点.
            if (!StoreGpuVector(value.orthographicDirection, basis.subspan<8, 3>()))
            {
                Reject(ViewSettingReason::InvalidProjection, "Forward view direction exceeds the GPU float range");
            }
        }
        if (!frame.view)
        {
            frame.view = CreateConstantRow(device, sizeof(value), 0);
        }
        device.Use(*frame.view);
        if (!frame.view->accepted || !previous || previous->mode != value.mode ||
            previous->preExposure != value.preExposure || previous->orthographic != value.orthographic ||
            previous->orthographicDirection != value.orthographicDirection ||
            previous->renderRect != value.renderRect || previous->refractionMaxMip != value.refractionMaxMip ||
            previous->dispersionRgb != value.dispersionRgb || previous->reflectionLodOffset != value.reflectionLodOffset ||
            previous->directionalCount != value.directionalCount || previous->localCount != value.localCount ||
            !SameRasterTransform(value, *previous))
        {
            // 先撤销已上传资格. 图未接受或上传准备失败时保留 false, 本槽安全复用后仍会重试该行.
            frame.view->accepted = false;
            frame.viewValues = value;
            frame.uploads.Add(frame.view, frame.view->buffer, std::as_bytes(std::span(&value, 1)),
                              GraphUploadSource::ForwardView, device.preparingView);
        }
    }

    /// @brief 正常 Draw 和候选预驻留共享布局及切线选择. 额外表面和阴影角色保有自己的需求.
    struct StaticGeometryPlan
    {
        std::uint8_t attributes;
        Asset::TangentSource primary;
        Asset::TangentSource secondary;
        bool primaryIsCoat;
    };

    /// @brief 从实际颜色, 表面或阴影角色选顶点流, 同时确定法线槽需要的切线来源.
    static StaticGeometryPlan PlanStaticGeometry(const Asset::ModelPrimitive &source,
        const Asset::ModelMaterial &sourceMaterial, const MaterialGeometry &requirements,
        MaterialColorProfile color, bool litColor, bool refraction, bool coverageOnly = false,
        bool auxiliaryOnly = false, bool auxiliaryAnisotropy = false)
    {
        const bool coatColor = UsesClearcoat(color);
        const bool anisotropyColor = color == MaterialColorProfile::Anisotropy || auxiliaryAnisotropy;
        auto attributes = std::uint8_t(requirements.attributes |
            (litColor && requirements.iorSpecularBase ? requirements.specularAttributes : 0) |
            (coatColor ? requirements.coatAttributes : 0) |
            (UsesSheen(color) ? requirements.sheenAttributes : 0) |
            (anisotropyColor ? requirements.anisotropyAttributes : 0) |
            (UsesIridescence(color) ? requirements.iridescenceAttributes : 0) |
            (refraction ? requirements.transmissionAttributes : 0) |
            (color == MaterialColorProfile::Volume ? requirements.volumeAttributes : 0));
        if (coverageOnly)
        {
            attributes = requirements.shadowAttributes;
        }
        else if (auxiliaryOnly)
        {
            attributes = requirements.surfaceAttributes |
                (auxiliaryAnisotropy ? requirements.anisotropyAttributes : 0);
        }
        const auto &slots = sourceMaterial.slots;
        const auto &sourceNormal = slots[NormalSlot] ? slots[NormalSlot] : slots[CoatNormalSlot];
        const auto selectTangent = [&](std::int8_t uv)
        {
            return source.hasTangent && sourceNormal && sourceNormal->texCoord == static_cast<std::uint32_t>(uv) ?
                Asset::TangentSource::Original : static_cast<Asset::TangentSource>(uv);
        };
        const bool primaryIsCoat = requirements.normalUv < 0 && coatColor;
        auto primary = Asset::TangentSource::Absent;
        if ((attributes & VertexTangent) != 0)
        {
            // 方向图可用基础的源切线. 清漆独占法线时沿主切线取样.
            primary = anisotropyColor && requirements.normalUv < 0 ? Asset::TangentSource::Original :
                selectTangent(primaryIsCoat ? requirements.coatNormalUv : requirements.normalUv);
        }
        const auto secondary = (attributes & VertexCoatTangent) != 0 ?
            selectTangent(requirements.coatNormalUv) : Asset::TangentSource::Absent;
        return {attributes, primary, secondary, primaryIsCoat};
    }

    /// @brief 主材质的首槽可直接供 MASK 采样. OPAQUE 的覆盖角色只读已准备的白图.
    static bool HasCoverageBinding(const ForwardDevice &device, const UploadBatch &uploads,
                                   const MaterialRow &row) noexcept
    {
        const auto &base = *row.textures.front();
        return (row.values.alphaMode == StaticAbi::AlphaModeMask || &base == device.white.get()) &&
            uploads.HasMaterialTexture(base);
    }

    /// @brief 构建独立覆盖行的输入. MASK 保留基色 alpha 的采样解释, OPAQUE 不取源图.
    static Scene::EffectiveMaterial CoverageMaterial(Scene::EffectiveMaterial material) noexcept
    {
        const auto keep = material.values.alphaMode == Asset::ModelAlpha::Mask ? CoverageTextureCount : 0;
        for (auto &slot : std::span(material.textures).subspan(keep))
        {
            slot.reset();
        }
        return material;
    }

    /// @brief 独立表面读取核心表面槽, 有方向性资格输出时另外读取方向图.
    static std::uint32_t AuxiliaryTextureSlots(bool anisotropy) noexcept
    {
        auto sampled = MaterialTexturePrefix(AuxSurfaceTextureCount);
        if (anisotropy)
        {
            sampled |= 1u << StaticAbi::AnisotropyTextureIndex;
        }
        return sampled;
    }

    // 候选先固定几何和各角色所需的材质与图像. 对象行在采用后由实际 Draw 按实体和基点取得.
    // 准备失败由调用方撤回本次追加的上传, 已冻结的其他工作集仍持有自己的存储代.
    void PrepareModelAssets(ForwardDevice &device, UploadBatch &batch, ForwardEncodingCounts &encodings,
        const Scene::Scene &scene, const Scene::Change &change, const Asset::ModelRecord &model,
        PreparedModelAssets &candidate)
    {
        std::map<std::uint32_t, const Asset::ModelNode *> nodes;
        for (const auto &node : model.nodes)
        {
            nodes.emplace(node.sourceIndex, &node);
        }
        StaticDrawWork work(batch, encodings);
        const auto version = Version(model.asset, model.revision);
        std::map<MaterialKey, std::shared_ptr<MaterialRow>> rows;
        for (const auto &record : change.after)
        {
            if (!record.source || !record.properties.castsShadow)
            {
                continue;
            }
            const auto mesh = *nodes.at(record.source->node)->mesh;
            for (const auto &source : model.meshes[mesh].primitives)
            {
                if (source.indices.empty() || !source.bounds)
                {
                    continue;
                }
                const auto &overrides = record.overrides;
                const auto at = std::ranges::lower_bound(overrides, source.sourceSlot, {}, &Scene::PrimitiveOverride::primitiveSlot);
                const auto *override = at != overrides.end() && at->primitiveSlot == source.sourceSlot ? &*at : nullptr;
                const auto material = Scene::ResolveMaterial(model, source, override);
                const bool blend = material.values.alphaMode == Asset::ModelAlpha::Blend;
                const auto route = SurfaceRoute(material);
                if (blend && route == OpaqueSurfaceRoute::OpaqueForwardExtension)
                {
                    // 普通基础路径也不会绘制这个不受支持的混合组合.
                    continue;
                }
                const bool refraction = route == OpaqueSurfaceRoute::Refractive;
                const auto requirements = MaterialRequirements(material);
                const auto &sourceMaterial = model.materials[source.material];
                const auto pinGeometry = [&](const StaticGeometryPlan &layout)
                {
                    auto geometry = PrepareGeometry(device, batch, {version, mesh, source.sourceSlot, layout.attributes,
                        static_cast<std::int8_t>(layout.primary), static_cast<std::int8_t>(layout.secondary)}, source,
                        layout.primaryIsCoat);
                    if (const auto *error = std::get_if<Core::BoundedText>(&geometry))
                    {
                        throw ForwardFailure{ViewSettingReason::SceneUnsupported, *error};
                    }
                    auto native = std::get<std::shared_ptr<GeometryRef>>(std::move(geometry));
                    if (candidate.required.insert(native.get()).second)
                    {
                        candidate.geometry.push_back(std::move(native));
                    }
                };
                pinGeometry(PlanStaticGeometry(source, sourceMaterial, requirements, requirements.color, true, refraction));
                // 非受光预览及体积退路使用同一材质的槽子集, 顶点布局可能与完整受光不同.
                if (!refraction && requirements.color != MaterialColorProfile::Core)
                {
                    pinGeometry(PlanStaticGeometry(source, sourceMaterial, requirements, MaterialColorProfile::Core,
                                                   false, false));
                }
                if (requirements.color == MaterialColorProfile::Volume)
                {
                    pinGeometry(PlanStaticGeometry(source, sourceMaterial, requirements, MaterialColorProfile::Refractive,
                                                   true, refraction));
                }

                // 保留覆盖的实例沿活动实体代和源槽取键. 重新实例化生成的源记录未带旧覆盖.
                const auto entity = override ? scene.Find(record.id) : std::nullopt;
                const MaterialKey key{version, source.material,
                    entity ? ObjectIdentity(*entity) : ObjectKey{}, override ? source.sourceSlot : 0,
                    MaterialUse::Main};
                const auto existing = entity ? scene.Get(*entity) : std::nullopt;
                const auto revision = existing ? existing->overrideRevisions[std::size_t(at - overrides.begin())] : 0;
                // required 借用下方容器持有的存储. 同图像可跨槽复用, 登记一次即可核对上传和候选持有.
                const auto pinMaterial = [&](MaterialUse use, const Scene::EffectiveMaterial &input,
                                             std::uint32_t sampled) -> const MaterialRow &
                {
                    auto roleKey = key;
                    std::get<4>(roleKey) = use;
                    if (const auto found = rows.find(roleKey); found != rows.end())
                    {
                        return *found->second;
                    }
                    auto row = PrepareMaterial(device, work, roleKey, revision, input, requirements, nullptr, route, sampled);
                    rows.emplace(roleKey, row);
                    candidate.required.insert(row.get());
                    candidate.materials.push_back(row);
                    for (std::size_t slot = 0; slot < row->textures.size(); ++slot)
                    {
                        const auto &texture = row->textures[slot];
                        if ((sampled & (1u << slot)) != 0 && candidate.required.insert(texture.get()).second)
                        {
                            candidate.textures.push_back(texture);
                        }
                    }
                    return *row;
                };
                const auto &main = pinMaterial(MaterialUse::Main, material, ColorTextureSlots(requirements.color));
                if (blend || refraction)
                {
                    continue;
                }
                // 阴影 caster 和阴影诊断都可读取覆盖布局. MASK 沿用主行的 alpha, 有真实基色图的 OPAQUE 用独立行.
                pinGeometry(PlanStaticGeometry(source, sourceMaterial, requirements, MaterialColorProfile::Core,
                                               false, false, true));
                if (!HasCoverageBinding(device, batch, main))
                {
                    pinMaterial(MaterialUse::Coverage, CoverageMaterial(material), MaterialTexturePrefix(CoverageTextureCount));
                }
                if (route != OpaqueSurfaceRoute::CoreDeferred)
                {
                    // 独立表面可选择附带 SSR 资格. 普通颜色, 深度前置和完整表面继续共享主几何.
                    const bool anisotropy = route == OpaqueSurfaceRoute::OpaqueForwardExtension &&
                        requirements.color == MaterialColorProfile::Anisotropy;
                    pinGeometry(PlanStaticGeometry(source, sourceMaterial, requirements, MaterialColorProfile::Core,
                                                   false, false, false, true));
                    if (anisotropy)
                    {
                        pinGeometry(PlanStaticGeometry(source, sourceMaterial, requirements, MaterialColorProfile::Core,
                                                       false, false, false, true, true));
                    }
                    if (material.values.alphaMode != Asset::ModelAlpha::Mask)
                    {
                        pinMaterial(MaterialUse::OpaqueAuxiliary, material, AuxiliaryTextureSlots(anisotropy));
                    }
                }
            }
        }
    }

    /// @brief 将主可见集或当前阴影子视图中的一个 Primitive 加入调用方的批次输入.
    /// 按覆盖, 独立表面或颜色的消费范围准备纹理. Shader 句柄由 View 完成规划后的选代阶段填写.
    /// @param transparent 颜色计划的透明工作集. 仅表面或阴影调用传空, 在准备几何和纹理前排除 BLEND.
    /// @param refractive 只有正常 Physical Lighting 颜色计划传入. 独立表面和影图只准备实际不透明路由.
    /// @param opaque 同时收集这次准备的跳过摘要. 正常受光另记录具体实体代和源槽供 Inspector 查询.
    /// @return 成功进入对应绘制队列时为空. 其余返回该槽退出的原因, 供主相机统计.
    static std::optional<MaterialDrawSkipReason> PrepareDraw(
        ForwardDevice &device, StaticDrawWork &opaque, const PreparedView &view,
        std::uint32_t index, std::map<MaterialRow *, std::size_t> &rows, SurfacePhase phase, bool coverageOnly,
        bool litColor = false, bool surfaceOnly = false, StaticDrawWork *transparent = nullptr,
        StaticDrawWork *refractive = nullptr, bool surfaceEligibility = false)
    {
        const auto &ref = view.scene.primitives[index];
        const auto &model = *view.scene.models[ref.model];
        const auto &source = model.meshes[ref.mesh].primitives[ref.sourceSlot];
        const auto &object = view.scene.objects[ref.object];
        const auto skip = [&](MaterialDrawSkipReason reason, std::string_view detail)
        {
            DescribeSkipped(opaque, model, ref, detail);
            // 整帧文字可能被截断. 正常颜色另存完整目标键, 两个同源实例也能分别查询跳过原因.
            if (litColor)
            {
                opaque.skippedMaterialDraws.push_back({{object.entity, model.asset, model.revision, ref.sourceSlot},
                                                         reason});
            }
        };
        const auto version = Version(model.asset, model.revision);
        const auto entity = ObjectIdentity(object.entity);
        // 实例覆盖须区分实体代与源槽. 无覆盖时使用空对象键, 同版源材质可跨实例和文档命中.
        MaterialKey key{version, ref.material, ref.materialOverride ? entity : ObjectKey{},
                        ref.materialOverride ? ref.sourceSlot : 0,
                        surfaceOnly ? MaterialUse::OpaqueAuxiliary : MaterialUse::Main};
        ++device.materialRequests;
        const auto *cached = FindMaterial(device, key, ref.materialRevision);
        if (surfaceOnly && !cached)
        {
            // 先查独立辅助绑定. 从颜色行可复用有效参数和几何要求, 仍须为 OPAQUE 准备占位绑定.
            std::get<4>(key) = MaterialUse::Main;
            cached = FindMaterial(device, key, ref.materialRevision);
        }
        if (coverageOnly && (!cached || !HasCoverageBinding(device, opaque.uploads, *cached->resident)))
        {
            // MASK 可复用颜色的真实覆盖, OPAQUE 只复用已有的白图绑定.
            std::get<4>(key) = MaterialUse::Coverage;
            cached = FindMaterial(device, key, ref.materialRevision);
        }
        std::optional<Scene::EffectiveMaterial> sourceMaterial;
        const auto resolveMaterial = [&]() -> const Scene::EffectiveMaterial *
        {
            if (ref.materialOverride)
            {
                return &view.scene.materialOverrides[*ref.materialOverride];
            }
            return &sourceMaterial.emplace(Scene::ResolveMaterial(model, source, nullptr));
        };
        const auto *material = cached ? nullptr : resolveMaterial();
        auto row = cached ? cached->resident : nullptr;
        const auto alpha = row ? row->values.alphaMode : std::uint32_t(material->values.alphaMode);
        const bool blend = alpha == StaticAbi::AlphaModeBlend;
        // 阴影诊断和独立深度没有透明后段. 主相机按逐槽返回值统计, 不依赖有界的跳过摘要.
        if (blend && !transparent)
        {
            return MaterialDrawSkipReason::ShadowBlend;
        }
        const auto route = row ? row->route : SurfaceRoute(*material);
        const bool refraction = route == OpaqueSurfaceRoute::Refractive;
        if (refraction && !refractive)
        {
            if (transparent)
            {
                skip(MaterialDrawSkipReason::RequiresPhysicalRefraction,
                     "Transmission requires a normal Physical Lighting view");
            }
            return MaterialDrawSkipReason::RequiresPhysicalRefraction;
        }
        if (blend && route == OpaqueSurfaceRoute::OpaqueForwardExtension)
        {
            skip(MaterialDrawSkipReason::UnsupportedBlend, "BLEND with an extended lighting profile is unsupported");
            return MaterialDrawSkipReason::UnsupportedBlend;
        }
        auto &frame = refraction ? *refractive : blend ? *transparent : opaque;
        const auto drawPhase = refraction ? SurfacePhase::Combined : blend ? SurfacePhase::AlphaBlend : phase;
        const bool auxiliaryOnly = surfaceOnly && route != OpaqueSurfaceRoute::CoreDeferred;
        const bool masked = alpha == StaticAbi::AlphaModeMask;
        const auto cachedUse = std::get<4>(key);
        if (auxiliaryOnly && !masked)
        {
            std::get<4>(key) = MaterialUse::OpaqueAuxiliary;
        }
        // 排序使用双精度局部中心. 着色取窄化后的基点, 兼容换绑保留实体身份时基点仍可能改变.
        assert(source.bounds);
        const PrimitiveCenter center(*source.bounds);
        const ObjectRowKey objectKey{entity, center.anchor};
        auto objectCandidate = ResolveObject(device, objectKey, object, frame.encodings);
        if (const auto *error = std::get_if<std::string_view>(&objectCandidate))
        {
            skip(MaterialDrawSkipReason::ObjectTransform, *error);
            if (phase == SurfacePhase::ShadowDepth)
            {
                throw ForwardFailure{ViewSettingReason::SceneUnsupported, *frame.degradation};
            }
            return MaterialDrawSkipReason::ObjectTransform;
        }
        const auto requirements = cached ? cached->geometry : MaterialRequirements(*material);
        const bool auxiliaryAnisotropy = auxiliaryOnly && surfaceEligibility &&
            route == OpaqueSurfaceRoute::OpaqueForwardExtension && requirements.color == MaterialColorProfile::Anisotropy;
        auto color = litColor ? requirements.color : MaterialColorProfile::Core;
        VolumeFallback volumeFallback{};
        if (color == MaterialColorProfile::Volume)
        {
            volumeFallback = CheckVolumePath(objectCandidate, row ? row->values.thicknessFactor :
                                                                    material->values.thicknessFactor);
            if (volumeFallback != VolumeFallback::None)
            {
                color = MaterialColorProfile::Refractive;
            }
        }
        auto sampled = ColorTextureSlots(color);
        if (coverageOnly)
        {
            sampled = MaterialTexturePrefix(CoverageTextureCount);
        }
        else if (auxiliaryOnly)
        {
            sampled = AuxiliaryTextureSlots(auxiliaryAnisotropy);
        }
        // 仅复用同一用途的有效绑定. 颜色行真实基色与独立 OPAQUE 辅助行的占位各自就绪.
        bool texturesReady = row && cachedUse == std::get<4>(key) && (row->sampledSlots & sampled) == sampled;
        for (std::size_t i = 0; texturesReady && i < row->textures.size(); ++i)
        {
            if ((sampled & (1u << i)) != 0)
            {
                texturesReady = frame.uploads.HasMaterialTexture(*row->textures[i]);
            }
        }
        if (!texturesReady)
        {
            if (!material)
            {
                material = resolveMaterial();
            }
            if (std::get<4>(key) == MaterialUse::Coverage)
            {
                sourceMaterial = CoverageMaterial(*material);
                material = &*sourceMaterial;
            }
        }

        const auto geometryPlan = PlanStaticGeometry(source, model.materials[ref.material], requirements, color,
            litColor, refraction, coverageOnly, auxiliaryOnly, auxiliaryAnisotropy);
        const auto attributes = geometryPlan.attributes;
        auto geometry = PrepareGeometry(device, frame.uploads, {version, ref.mesh, ref.sourceSlot, attributes,
            static_cast<std::int8_t>(geometryPlan.primary), static_cast<std::int8_t>(geometryPlan.secondary)},
            source, geometryPlan.primaryIsCoat);
        if (const auto *error = std::get_if<Core::BoundedText>(&geometry))
        {
            skip(MaterialDrawSkipReason::TangentFrame, error->View());
            if (phase == SurfacePhase::ShadowDepth)
            {
                throw ForwardFailure{ViewSettingReason::SceneUnsupported, *frame.degradation};
            }
            return MaterialDrawSkipReason::TangentFrame;
        }
        std::shared_ptr<ObjectStorage> instance;
        if (auto *resident = std::get_if<std::shared_ptr<ObjectStorage>>(&objectCandidate))
        {
            instance = std::move(*resident);
            device.Use(*instance);
        }
        else
        {
            const auto &candidate = std::get<EncodedObject>(objectCandidate);
            const auto &encoded = candidate.row;
            device.Reserve(sizeof(encoded), ResidentStorage::PageSlice);
            instance = std::make_shared<ObjectStorage>(device.capacity, sizeof(encoded), true);
            instance->volume = candidate.volume;
            device.AllocateSlice(instance->storage, *instance, GraphUsage::ShaderRead,
                std::uint8_t(TableLayout::Objects), sizeof(encoded), sizeof(encoded), StaticAbi::ObjectRowsCapacity);
            device.Use(*instance);
            frame.uploads.Add(instance, instance->storage, std::as_bytes(std::span(&encoded, 1)));
            // 这里只替换同一基点的旧行. 先让上传批取得新行, 再撤销旧行的命中资格.
            if (const auto previous = device.objects.find(objectKey); previous != device.objects.end())
            {
                previous->second.resident->MarkRetiring();
                previous->second.resident->storage.Retire();
            }
            device.objects.insert_or_assign(objectKey, ObjectRow{object.transformRevision, instance});
        }
        if (texturesReady)
        {
            // 缓存行可能含更多纹理. 按当前角色的槽位集合登记驻留, 含原生配方要求的占位.
            ++device.materialHits;
            for (std::size_t i = 0; i < row->textures.size(); ++i)
            {
                if ((sampled & (1u << i)) != 0)
                {
                    device.Use(*row->textures[i]);
                }
            }
            device.Use(*row);
        }
        else
        {
            row = PrepareMaterial(device, frame, key, ref.materialRevision, *material, requirements, row.get(),
                                  route, sampled);
        }
        // 同一驻留行的覆盖模式及表面路由固定, 因此共享索引表中的行号只会在其所属工作集使用.
        const auto [slot, newRow] = rows.try_emplace(row.get(), frame.materialRows.size());
        if (newRow)
        {
            frame.materialRows.push_back(std::move(row));
        }
        const bool mirror = object.orientation < 0;
        const bool doubleSided = color != MaterialColorProfile::Volume && requirements.doubleSided;
        const auto &camera = *view.camera;
        const auto worldFromLocal = glm::make_mat4(object.worldFromLocal.data());
        const auto eye = glm::make_vec3(camera.worldFromView.data() + 12);
        const glm::dvec3 viewZ{camera.viewFromWorld[2], camera.viewFromWorld[6], camera.viewFromWorld[10]};
        // 先消去对象和眼点的共同平移, 再加上线性变换后的局部中心. 不经舍入后的世界包围盒端点.
        const auto eyeRelativeCenter = (glm::dvec3(worldFromLocal[3]) - eye) +
            glm::dmat3(worldFromLocal) * glm::make_vec3(center.local.data());
        const auto z = glm::dot(viewZ, eyeRelativeCenter);
        if (!std::isfinite(z))
        {
            Reject(ViewSettingReason::ScenePreparationFailed, "Forward sort depth is not finite");
        }
        // 此处的颜色角色已处理实例变换退路, 端点取自实际绑定的材质行. 两者共同决定可记录的绘制配方.
        const auto &iors = frame.materialRows[slot->second]->values.dispersionIorEndpoints;
        const auto dispersion = color == MaterialColorProfile::Volume && iors[0] != iors[1] ?
            std::optional{view.requestedDispersion} : std::nullopt;
        const auto capacity = frame.draws.capacity();
        frame.draws.push_back({std::get<std::shared_ptr<GeometryRef>>(std::move(geometry)), std::move(instance),
            slot->second, {}, {}, {}, static_cast<std::uint32_t>(
                GeometryRequest(attributes, mirror, doubleSided, drawPhase, LightingProgram::Legacy).variant +
                std::size_t(color) * GeometryPipelineSlots),
            -z, index, attributes, mirror, doubleSided, color, litColor && requirements.iorSpecularBase,
            volumeFallback, dispersion});
        frame.drawGrowths += frame.draws.capacity() > capacity;
        frame.drawHighWater = std::max(frame.drawHighWater, frame.draws.size());
        return std::nullopt;
    }

    /// @brief 核心和阴影按状态排序, 采样集合按首次可见顺序编号.
    /// 主视图的辅助 Draw 在核心之后按冻结的 Primitive 顺序绘制, 与颜色角色及缓存命中无关.
    static void SortDraws(StaticDrawWork &frame, bool orderAuxiliary = false)
    {
        std::map<SamplingKey, std::size_t> groups;
        std::vector<std::size_t> samplingOrder;
        samplingOrder.reserve(frame.materialRows.size());
        for (const auto &row : frame.materialRows)
        {
            samplingOrder.push_back(groups.try_emplace(row->sampling, groups.size()).first->second);
        }
        const auto order = [&](const DrawRecord &draw)
        {
            return std::tie(draw.pipelineKey, samplingOrder[draw.material], draw.geometry->vertices.page->ordinal,
                            draw.geometry->indices.page->ordinal, draw.viewDepth, draw.source);
        };
        std::ranges::sort(frame.draws, [&](const DrawRecord &a, const DrawRecord &b)
        {
            if (orderAuxiliary)
            {
                const auto auxiliary = [&](const DrawRecord &draw)
                {
                    return frame.materialRows[draw.material]->route != OpaqueSurfaceRoute::CoreDeferred;
                };
                const bool aAux = auxiliary(a);
                const bool bAux = auxiliary(b);
                if (aAux != bAux)
                {
                    return bAux;
                }
                if (aAux)
                {
                    // 辅助表面按冻结源序处理. 折射工作集也沿同一源序混排薄壁与体积, 等深时后画者获胜.
                    return a.source < b.source;
                }
            }
            return order(a) < order(b);
        });
    }

    /// @brief 按当前 View 已记录的深度从远到近排序. 比较值相等时依次使用实体下标, 实体代和源槽.
    static void SortBlendDraws(StaticDrawWork &work, const SceneFrame &scene)
    {
        const auto identity = [&](const DrawRecord &draw)
        {
            const auto &primitive = scene.primitives[draw.source];
            const auto &entity = scene.objects[primitive.object].entity;
            return std::tie(entity.index, entity.generation, primitive.sourceSlot);
        };
        std::ranges::sort(work.draws, [&](const DrawRecord &a, const DrawRecord &b)
        {
            return a.viewDepth != b.viewDepth ? a.viewDepth > b.viewDepth : identity(a) < identity(b);
        });
    }

    /// @brief surface 和 coverage 决定额外 Pass 的绑定兼容性. sortedBlend 要求保留逐 Draw 的间接命令.
    struct BatchPasses
    {
        bool surface = false;
        bool coverage = false;
        bool sortedBlend = false;
        bool surfaceEligibility = false;
        bool operator==(const BatchPasses &) const noexcept = default;
    };

    /// @brief 根据额外表面和覆盖深度的读者确定颜色批次还需满足哪些绑定约束.
    static BatchPasses OpaqueBatchPasses(const ViewResourceNeeds &needs, bool shadowDiagnostic,
                                         ReflectionQuality reflection) noexcept
    {
        return {.surface = needs.NeedsCoreSurface(), .coverage = needs.NeedsEarlyDepth() || shadowDiagnostic,
            .surfaceEligibility = needs.NeedsCoreSurface() && !needs.NeedsForwardSurface() &&
                (needs.screen.ssrEligibility || (needs.deferredLighting && reflection != ReflectionQuality::Off))};
    }

    /// @brief 辅助表面的 OPAQUE 基色占位指向它已读取的粗糙度图. 若已经指向该图, 沿用原集合.
    static bool NeedsAuxiliaryBinding(const MaterialRow &row) noexcept
    {
        return row.route != OpaqueSurfaceRoute::CoreDeferred &&
               row.textures.front() != row.textures[CoverageTextureCount];
    }

    /// @brief 同一 View 和实例块内, 批首须代表实际消费的状态及绑定. 在相邻段上保留等深覆盖顺序.
    static bool SameBatch(const StaticDrawWork &frame, const DrawRecord &a, const DrawRecord &b,
                          BatchPasses passes, const ResidentTexture *white) noexcept
    {
        const auto &aMaterial = *frame.materialRows[a.material];
        const auto &bMaterial = *frame.materialRows[b.material];
        // 色角色以各自的材质行解释 alpha. 只有额外 Pass 会替换实际槽位时, 混合覆盖模式才需要分开.
        const bool coverageMatches = aMaterial.values.alphaMode == bMaterial.values.alphaMode ||
            ((!passes.coverage || aMaterial.textures.front().get() == white) &&
             (!passes.surface || !NeedsAuxiliaryBinding(aMaterial)));
        return a.pipelineKey == b.pipelineKey &&
               (!passes.surface || aMaterial.route == bMaterial.route) &&
               (!passes.surfaceEligibility ||
                (aMaterial.values.anisotropy[0] > 0.f) == (bMaterial.values.anisotropy[0] > 0.f)) &&
               a.geometry->vertices.page == b.geometry->vertices.page &&
               a.geometry->indices.page == b.geometry->indices.page &&
               a.object->storage.page == b.object->storage.page &&
               aMaterial.binding == bMaterial.binding && coverageMatches;
    }

    /// @brief 将已验证的页区间换算为元素单位. 首实例是当前绑定块内的行号.
    RHI::DrawIndexedIndirectArguments EncodeCommand(const GeometryRef &geometry,
        std::uint32_t instance, std::uint32_t count)
    {
        const auto stride = StaticVertexLayout(geometry.vertices.page->layout).stride;
        const auto vertexOffset = geometry.vertices.range.byteOffset;
        const auto indexOffset = geometry.indices.range.byteOffset;
        const auto baseVertex = vertexOffset / stride;
        const auto firstIndex = indexOffset / sizeof(std::uint32_t);
        if (vertexOffset % stride != 0 || indexOffset % sizeof(std::uint32_t) != 0 ||
            baseVertex > std::uint64_t(std::numeric_limits<std::int32_t>::max()) ||
            firstIndex > std::numeric_limits<std::uint32_t>::max())
        {
            Reject(ViewSettingReason::SceneResidencyLimit, "Forward indirect geometry offsets are not representable");
        }
        return {geometry.indexCount, count, static_cast<std::uint32_t>(firstIndex),
                static_cast<std::int32_t>(baseVertex), instance};
    }

    /// @brief 同一设备 owner 和字节数的私有缓冲可复用物理存储.
    static bool FitsDrawBuffer(const ForwardDevice &device, const DrawBuffer *storage, std::size_t bytes) noexcept
    {
        return storage && storage->capacity == device.capacity && storage->bytes == bytes;
    }

    /// @brief 在当前安全 View 槽取得等形缓冲, 按本轮使用登记驻留.
    static void UseDrawBuffer(ForwardDevice &device, std::shared_ptr<DrawBuffer> &storage,
                              GraphUsage usage, std::size_t bytes, std::uint32_t stride = 0)
    {
        if (!FitsDrawBuffer(device, storage.get(), bytes))
        {
            storage.reset();
            device.Reserve(bytes);
            auto next = std::make_shared<DrawBuffer>(device.capacity, bytes);
            next->buffer = AllocateBuffer(device.device, usage, bytes, stride);
            storage = std::move(next);
        }
        device.Use(*storage);
    }

    /// @brief 已接受且字节相同的版本可直接导入后继图.
    static bool HasDrawBufferContents(const DrawBuffer &storage, std::span<const std::byte> values) noexcept
    {
        return storage.accepted && std::ranges::equal(values, storage.contents);
    }

    /// @brief 准备当前安全 View 槽的普通绘制缓冲, 必要时在本图登记写入.
    static void PrepareDrawBuffer(ForwardDevice &device, StaticDrawWork &frame,
        std::shared_ptr<DrawBuffer> &storage, GraphUsage usage, std::span<const std::byte> values,
        std::uint32_t stride = 0, GraphUploadSource source = GraphUploadSource::ForwardDraw)
    {
        UseDrawBuffer(device, storage, usage, values.size(), stride);
        if (!HasDrawBufferContents(*storage, values))
        {
            storage->accepted = false;
            frame.uploads.Add(storage, storage->buffer, values, source, device.preparingView);
            storage->contents.assign(values.begin(), values.end());
        }
    }

    /// @brief 打包最终 D32 所在栅格的逆投影和相机旋转. 屏幕着色另从主光栅的 View 常量取得三段眼点.
    /// renderRect 以渲染画布像素计, 包含留边偏移. 逆矩阵对应实际写深度时带抖动的渲染投影.
    static std::optional<StaticAbi::DeferredView> EncodeDeferredView(const ForwardFrameData &frame,
                                                                     const PreparedView &view) noexcept
    {
        StaticAbi::DeferredView value{};
        const auto &camera = *view.camera;
        if (!StoreMatrix(value.viewFromRenderClip, glm::make_mat4(camera.viewFromRenderClip.data())) ||
            !StoreMatrix(value.worldBasis, glm::dmat3(glm::make_mat4(camera.worldFromView.data()))))
        {
            return std::nullopt;
        }
        const auto &rect = frame.source.layout.rect;
        value.renderRect = {rect.x, rect.y, rect.extent.width, rect.extent.height};
        return value;
    }

    /// @brief 每个定长实例块包含一段有序 Draw. 空工作集不占块.
    static std::size_t InstanceBlockCount(std::size_t drawCount) noexcept
    {
        return drawCount == 0 ? 0 : (drawCount - 1) / StaticAbi::DrawInstancesCapacity + 1;
    }

    /// @brief 按实际批次淘汰当前安全槽的不匹配存储. 两个颜色工作集都结算后才分配新块.
    static void TrimDrawBuffers(const ForwardDevice &device, StaticDrawWork &work, std::size_t indirectBytes) noexcept
    {
        const auto blockCount = InstanceBlockCount(work.draws.size());
        if (work.instanceBlocks.size() > blockCount)
        {
            work.instanceBlocks.resize(blockCount);
        }
        constexpr auto blockBytes = StaticAbi::DrawInstancesCapacity * sizeof(StaticAbi::DrawInstanceData);
        for (auto &block : work.instanceBlocks)
        {
            if (!FitsDrawBuffer(device, block.get(), blockBytes))
            {
                block.reset();
            }
        }
        if (!FitsDrawBuffer(device, work.indirect.get(), indirectBytes))
        {
            work.indirect.reset();
        }
    }

    /// @brief 为有序表面分配实例块. 页内行号及顺序在不同的表面路由之间共用.
    static void PrepareInstanceBlocks(ForwardDevice &device, StaticDrawWork &frame)
    {
        constexpr auto blockCapacity = StaticAbi::DrawInstancesCapacity;
        const auto drawCount = frame.draws.size();
        const auto blockCount = InstanceBlockCount(drawCount);
        frame.instanceBlocks.resize(blockCount);
        std::array<StaticAbi::DrawInstanceData, blockCapacity> instances{};
        for (std::size_t block = 0; block < blockCount; ++block)
        {
            const auto first = block * blockCapacity;
            const auto count = std::min(blockCapacity, drawCount - first);
            const auto draws = std::span(frame.draws).subspan(first, count);
            for (std::size_t i = 0; i < draws.size(); ++i)
            {
                const auto &draw = draws[i];
                const auto objectRow = draw.object->storage.range.byteOffset / sizeof(StaticAbi::ForwardObject);
                const auto materialRow = frame.materialRows[draw.material]->storage.range.byteOffset /
                    sizeof(StaticAbi::ForwardMaterial);
                assert(objectRow < StaticAbi::ObjectRowsCapacity && materialRow < StaticAbi::MaterialRowsCapacity);
                instances[i] = {static_cast<std::uint32_t>(objectRow), static_cast<std::uint32_t>(materialRow)};
            }
            // Shader 绑定整个定长块. 末块的尾部也随载荷定义, 只有前 count 行可被命令索引.
            std::fill(instances.begin() + count, instances.end(), StaticAbi::DrawInstanceData{});
            auto &storage = frame.instanceBlocks[block];
            PrepareDrawBuffer(device, frame, storage, GraphUsage::ShaderRead, std::as_bytes(std::span(instances)),
                              sizeof(StaticAbi::DrawInstanceData));
        }
    }

    /// @brief 从有序 Draw 编码批次与精确命令跨度, 供安全槽换形及原生绑定使用.
    static void BuildBatches(const ForwardDevice &device, const StaticDrawWork &frame, BatchPasses passes,
        std::vector<DrawBatch> &batches, std::vector<RHI::DrawIndexedIndirectArguments> &arguments)
    {
        constexpr auto blockCapacity = StaticAbi::DrawInstancesCapacity;
        const auto *white = device.white.get();
        const auto blockCount = InstanceBlockCount(frame.draws.size());
        for (std::size_t block = 0; block < blockCount; ++block)
        {
            const auto first = block * blockCapacity;
            const auto draws = std::span(frame.draws).subspan(first, std::min(blockCapacity, frame.draws.size() - first));
            for (std::size_t begin = 0; begin < draws.size();)
            {
                const auto &head = draws[begin];
                const auto firstCommand = static_cast<std::uint32_t>(arguments.size());
                auto current = begin;
                // 不透明及影图可合并相邻同段几何. 透明合成保留每个排序项的命令.
                do
                {
                    const auto &geometry = draws[current].geometry;
                    auto end = current + 1;
                    while (!passes.sortedBlend && end < draws.size() && draws[end].geometry == geometry &&
                           SameBatch(frame, head, draws[end], passes, white))
                    {
                        ++end;
                    }
                    if (arguments.size() == ForwardBufferLimit / sizeof(RHI::DrawIndexedIndirectArguments))
                    {
                        Reject(ViewSettingReason::SceneUploadLimit, "Forward indirect arguments exceed the buffer limit");
                    }
                    arguments.push_back(EncodeCommand(*geometry, static_cast<std::uint32_t>(current),
                                                     static_cast<std::uint32_t>(end - current)));
                    current = end;
                } while (current < draws.size() && SameBatch(frame, head, draws[current], passes, white));
                batches.push_back({first + begin, block, firstCommand,
                    static_cast<std::uint32_t>(arguments.size()) - firstCommand, {}, {}, {}});
                begin = current;
            }
        }
    }

    /// @brief 实例块物化后, 给已编码的批次绑定对象页和块. 批次边界及间接参数次序在此之前已确定.
    /// @param prior 同一有序工作集的旧批次. 重分批仅沿用同对象页, 实例块及原生布局的集合.
    static void BindBatches(ForwardDevice &device, const StaticDrawWork &frame, std::span<DrawBatch> batches,
                            std::span<const DrawBatch> prior = {})
    {
        auto *layout = device.activeShaders->programs.layouts[1].Get();
        auto previous = prior.begin();
        auto batch = batches.begin();
        while (batch != batches.end())
        {
            const auto block = batch->instanceBlock;
            const auto &storage = frame.instanceBlocks[block];
            std::map<std::uint64_t, RHI::BindingSetHandle> sets;
            for (; previous != prior.end() && previous->instanceBlock == block; ++previous)
            {
                if (previous->renderables->GetLayout() == layout)
                {
                    const auto &objects = frame.draws[previous->firstDraw].object->storage.page;
                    sets.try_emplace(objects->ordinal, previous->renderables);
                }
            }
            for (; batch != batches.end() && batch->instanceBlock == block; ++batch)
            {
                const auto &objects = *frame.draws[batch->firstDraw].object->storage.page;
                auto &renderables = sets[objects.ordinal];
                if (!renderables)
                {
                    RHI::BindingSetDesc bindings;
                    bindings.AddItem(RHI::BindingSetItem::StructuredBuffer_SRV(0, objects.buffer.Get()));
                    bindings.AddItem(RHI::BindingSetItem::StructuredBuffer_SRV(1, storage->buffer.Get()));
                    renderables = device.device.CreateBindingSet(bindings, layout);
                    if (!renderables)
                    {
                        Reject(ViewSettingReason::ScenePreparationFailed, "Cannot prepare Forward instance binding");
                    }
                }
                batch->renderables = renderables;
            }
        }
    }

    /// @brief 物化当前阴影层的实例和命令, 其批次独立于不透明颜色选路.
    static void PackBatches(ForwardDevice &device, StaticDrawWork &work)
    {
        std::vector<RHI::DrawIndexedIndirectArguments> arguments;
        BuildBatches(device, work, {}, work.batches, arguments);
        const auto values = std::as_bytes(std::span(arguments));
        TrimDrawBuffers(device, work, values.size());
        PrepareInstanceBlocks(device, work);
        BindBatches(device, work, work.batches);
        PrepareDrawBuffer(device, work, work.indirect, GraphUsage::IndirectArgument, values);
    }

    /// @brief 从本路表面及环境配置选取程序和光栅状态, 供需求登记与最终绑定共用.
    static ShaderPipelineRequest DrawShader(const ForwardFrameData &frame, const DrawRecord &draw,
                                            SurfacePhase phase) noexcept
    {
        return GeometryRequest(draw.attributes, draw.mirrored, draw.doubleSided, phase, frame.environment.program,
                               draw.color);
    }

    /// @brief 三条路径共用排序混合的全灯配方. 采用 TAA 时选择同时写整数标记的片元程序.
    static ShaderPipelineRequest BlendShader(const ForwardFrameData &frame, const DrawRecord &draw) noexcept
    {
        auto key = GeometryRequest(draw.attributes, draw.mirrored, draw.doubleSided, SurfacePhase::AlphaBlend,
                                   FullListProgram(frame.environment.program), draw.color);
        if (frame.taaSample)
        {
            key.role = Shader::TaaMarkerProgram(key.role);
            assert(key.role != Shader::ProductShader::Count);
        }
        return key;
    }

    /// @brief 根据批首 Draw 的实际薄壁或体积角色选择全灯程序. 两类批次共享可写的后段 D32.
    static ShaderPipelineRequest RefractionShader(const ForwardFrameData &frame, const DrawRecord &draw) noexcept
    {
        auto key = GeometryRequest(draw.attributes, draw.mirrored, draw.doubleSided, SurfacePhase::Combined,
                                   FullListProgram(frame.environment.program), draw.color);
        if (frame.taaSample)
        {
            key.role = Shader::TaaMarkerProgram(key.role);
            assert(key.role != Shader::ProductShader::Count);
        }
        return key;
    }

    /// @brief 按批首材质选择表面写入角色. 取余保留布局, 绕序及剔面, 去掉颜色阶段的等深只读状态.
    ShaderPipelineRequest SurfaceShader(const MaterialRow &material, const DrawRecord &draw, bool eligibility) noexcept
    {
        using Shader::ProductShader;
        auto role = ProductShader::StaticSurfaceAux;
        if (material.route == OpaqueSurfaceRoute::CoreDeferred)
        {
            role = ProductShader::StaticCoreGBuffer;
        }
        else if (eligibility && material.route == OpaqueSurfaceRoute::OpaqueForwardExtension)
        {
            role = material.values.anisotropy[0] > 0.f ?
                ProductShader::StaticSurfaceAuxAnisotropy : ProductShader::StaticSurfaceAuxEligibility;
        }
        return {role, draw.pipelineKey % GeometryPhaseSlots};
    }

    ShaderPipelineRequest CompactSurfaceShader(const DrawRecord &draw, bool eligibility, bool readOnlyDepth) noexcept
    {
        assert(!readOnlyDepth || !eligibility);
        using Shader::ProductShader;
        const auto role = !eligibility ? ProductShader::StaticForwardSurface :
            draw.color == MaterialColorProfile::Anisotropy ? ProductShader::StaticForwardSurfaceAnisotropy :
            ProductShader::StaticForwardSurfaceEligibility;
        return {role, draw.pipelineKey % GeometryPhaseSlots + (readOnlyDepth ? ReadOnlyCompactVariant : 0)};
    }

    /// @brief 前置深度和最终 Deferred 表面均先于几何颜色消费.
    static SurfacePhase ColorPhase(const ViewResourceNeeds &needs) noexcept
    {
        return needs.UsesPreparedDepth() || needs.deferredLighting ? SurfacePhase::ReadOnlyDepth : SurfacePhase::Combined;
    }

    ShaderPipelineRequest OpaqueColorShader(const ForwardFrameData &frame, const DrawRecord &draw) noexcept
    {
        return DrawShader(frame, draw, ColorPhase(frame.needs));
    }

    /// @brief 完整表面已写入主 D32. 保持批首剔面与材质配方, 等深颜色只读该深度.
    static ShaderPipelineRequest ScreenColorShader(const DrawRecord &draw, LightingProgram program,
                                                    bool ao, bool contact, bool reflection = false) noexcept
    {
        auto key = GeometryRequest(draw.attributes, draw.mirrored, draw.doubleSided, SurfacePhase::ReadOnlyDepth,
                                   program, draw.color);
        key.role = ScreenColorRole(key.role, ao, contact, reflection);
        assert(key.role != Shader::ProductShader::Count);
        return key;
    }

    ShaderPipelineRequest ScreenColorShader(const ForwardFrameData &frame, const DrawRecord &draw,
                                            bool ao, bool contact, bool reflection) noexcept
    {
        return ScreenColorShader(draw, frame.environment.program, ao, contact, reflection);
    }

    /// @brief 普通颜色使用所有批次. Deferred 的前向颜色只消费辅助几何. 独立表面没有颜色批次.
    static bool UsesForwardColor(const ViewResourceNeeds &needs, OpaqueSurfaceRoute route) noexcept
    {
        return !needs.surfaceOnly && (!needs.deferredLighting || route != OpaqueSurfaceRoute::CoreDeferred);
    }

    LightingProgram OpaqueColorProgram(const ForwardFrameData &frame, OpaquePath path) noexcept
    {
        const auto program = FullListProgram(frame.environment.program);
        return frame.usesLighting && UsesFroxelCandidates(path) ? WithFroxels(program) : program;
    }

    /// @brief 只有可绘核心材质实际需要屏幕光照程序. 空表面和 Unlit 仍能完成构图.
    static std::optional<ShaderPipelineRequest> DeferredColor(const ForwardFrameData &frame,
        const ViewResourceNeeds &needs, LightingProgram program) noexcept
    {
        if (needs.deferredLighting && frame.usesLighting && std::ranges::any_of(frame.materialRows, [](const auto &row)
            {
                return row->route == OpaqueSurfaceRoute::CoreDeferred;
            }))
        {
            return DeferredLightingRequest(program);
        }
        return std::nullopt;
    }

    /// @brief 同一份表面和颜色配方用于需求登记与就绪判断. 以实际材质路由选择各几何键.
    static void VisitOpaqueDrawShaders(const ForwardFrameData &frame, const DrawRecord &draw,
        const ViewResourceNeeds &needs, LightingProgram program, const auto &visit)
    {
        const auto &material = *frame.materialRows[draw.material];
        if (needs.NeedsCoreSurface())
        {
            visit(SurfaceShader(material, draw, needs.screen.ssrEligibility && !needs.NeedsForwardSurface()));
        }
        if (UsesForwardColor(needs, material.route))
        {
            visit(GeometryRequest(draw.attributes, draw.mirrored, draw.doubleSided, ColorPhase(needs), program,
                                  draw.color));
        }
        if (needs.NeedsEarlyDepth())
        {
            visit(DrawShader(frame, draw, SurfacePhase::Depth));
        }
        if (needs.NeedsForwardSurface())
        {
            visit(CompactSurfaceShader(draw, needs.screen.ssrEligibility));
        }
    }

    /// @brief 按覆盖来源选择深度层级的基础程序. 仅请求 mip 0 时省去降采样程序.
    static void VisitHierarchyShaders(const ViewResourceNeeds &needs, const auto &visit)
    {
        if (needs.screen.highestMip)
        {
            visit(ShaderPipelineRequest{HierarchyBaseRole(needs.deferredLighting || needs.surfaceOnly), 0});
            if (*needs.screen.highestMip != 0)
            {
                visit(ShaderPipelineRequest{Shader::ProductShader::ScreenDepthReduce, 0});
            }
        }
    }

    /// @brief 请求实际屏幕颜色组合, 及它们所需的完整表面和深度前缀.
    static void VisitScreenColorShaders(const ForwardFrameData &frame, const ViewResourceNeeds &needs,
        LightingProgram program, bool ao, bool contact, const auto &visit, bool reflection = false)
    {
        using Shader::ProductShader;
        assert((ao || contact || reflection) && !needs.surfaceOnly);
        if (reflection)
        {
            visit(ShaderPipelineRequest{needs.deferredLighting ? ProductShader::ScreenReflectionTraceGBuffer :
                ProductShader::ScreenReflectionTrace, 0});
            if (ReflectionMipCount(frame.source.layout.rect.extent) > 1)
            {
                visit(ShaderPipelineRequest{ProductShader::ScreenReflectionGaussian, 0});
            }
        }
        if (ao)
        {
            visit(ShaderPipelineRequest{ProductShader::ScreenAmbientOcclusion, 0});
            visit(ShaderPipelineRequest{ProductShader::ScreenAmbientOcclusionFilter, 0});
        }
        if (contact)
        {
            visit(ShaderPipelineRequest{ProductShader::ScreenContactShadow, 0});
        }
        auto surfaceNeeds = WithScreenEffects(needs,
            ao ? std::optional{frame.aoPlan->highestMip} : std::nullopt, contact || reflection);
        surfaceNeeds.screen.ssrEligibility |= reflection;
        VisitHierarchyShaders(surfaceNeeds, visit);
        if (const auto deferred = DeferredColor(frame, needs, program))
        {
            auto key = *deferred;
            key.role = ScreenColorRole(key.role, ao, contact, reflection);
            visit(key);
        }
        // 候选路径可能重新分批, 依据源 Draw 避免漏掉混合路由中的角色.
        for (const auto &draw : frame.draws)
        {
            const auto route = frame.materialRows[draw.material]->route;
            if (UsesForwardColor(needs, route))
            {
                visit(ScreenColorShader(draw, program, ao, contact, reflection));
            }
            if (surfaceNeeds.NeedsForwardSurface())
            {
                visit(CompactSurfaceShader(draw, surfaceNeeds.screen.ssrEligibility));
            }
            else if (reflection && needs.deferredLighting)
            {
                visit(SurfaceShader(*frame.materialRows[draw.material], draw, true));
            }
        }
    }

    /// @brief 按本 View 的环境镜面和有效前驱规划反射. 缺少前驱的成功帧仍能导出新历史.
    static void PlanReflectionForView(ForwardDevice &device, ForwardFrameData &frame, const PreparedView &view)
    {
        const auto quality = view.requestedReflections;
        if (quality == ReflectionQuality::Off)
        {
            return;
        }
        const auto &camera = frame.source.camera;
        auto &state = frame.reflectionReceipt.state;
        if (camera.orthographic)
        {
            state = ReflectionState::Orthographic;
            return;
        }
        // 无粗糙度图时几何过滤只会提高粗糙度. 有图或各向异性可按纹素退回等向, 保留逐片元判定.
        const auto mayReflect = [](const auto &row)
        {
            constexpr auto slot = std::size_t(Asset::MaterialSlot::MetallicRoughness);
            return !row->values.unlit && (row->values.uvX[slot].value[3] >= 0.f ||
                                          row->values.surface[1] < std::sqrt(0.5f));
        };
        if (!frame.usesLighting || !frame.environment.reflection || frame.source.mode != PreviewMode::PhysicalLighting ||
            frame.needs.surfaceOnly || IsShadowPreview(frame.environment.program) ||
            !std::ranges::any_of(frame.materialRows, mayReflect))
        {
            state = ReflectionState::NoConsumer;
            return;
        }
        using RHI::FormatSupport;
        const auto image = FormatSupport::Texture | FormatSupport::RenderTarget | FormatSupport::ShaderLoad;
        const auto rgba = image | FormatSupport::ShaderSample;
        const auto d32 = FormatSupport::DepthStencil | FormatSupport::ShaderSample;
        if ((device.device.QueryFormatSupport(RHI::Format::RGBA16_FLOAT) & rgba) != rgba ||
            (device.device.QueryFormatSupport(RHI::Format::R32_FLOAT) & image) != image ||
            (device.device.QueryFormatSupport(RHI::Format::D32) & d32) != d32)
        {
            state = ReflectionState::FormatUnavailable;
            return;
        }
        frame.reflectionReceipt = {ReflectionState::Primed, quality};
        frame.reflectionProfile = {.inputs = view.HistoryInputs(), .path = frame.source.opaquePath,
            .quality = quality, .environment = frame.environment.applied};
        // Primed 已允许本帧捕获. 旧对无法用于重投影时仍保留该状态, 待本路正常提交后建史.
        const auto &old = view.reflectionHistory;
        if (!old || old->profile.inputs != frame.reflectionProfile.inputs || old->profile.quality != quality ||
            !old->color.Readable() || !old->depth.Readable() ||
            old->submission != frame.shadowHistory.compatiblePredecessor)
        {
            return;
        }
        // 先验证栅格和生产相机, 才能打包两帧的相对变换. 路径和实际屏幕效果组合要等选路后才能比较.
        frame.reflectionControls = PlanReflections(frame.source, old->camera, quality);
        if (frame.reflectionControls)
        {
            frame.reflectionHistory = old;
        }
        else
        {
            frame.reflectionReceipt = {ReflectionState::ProjectionRange};
        }
    }

    /// @brief 仅当本轮有实际不透明 IBL 时计算 AO 投影和原生格式需求.
    static void PlanAmbientOcclusionForView(ForwardDevice &device, ForwardFrameData &frame, const PreparedView &view)
    {
        const auto &request = view.requestedAo;
        if (!request.Requested())
        {
            frame.aoReceipt.reason = AmbientOcclusionReason::Disabled;
            return;
        }
        if (!frame.usesLighting || !frame.environment.reflection || frame.source.mode != PreviewMode::PhysicalLighting ||
            frame.needs.surfaceOnly || IsShadowPreview(frame.environment.program))
        {
            frame.aoReceipt.reason = AmbientOcclusionReason::NoConsumer;
            return;
        }
        using RHI::FormatSupport;
        const auto required = FormatSupport::Texture | FormatSupport::RenderTarget | FormatSupport::ShaderLoad;
        if ((device.device.QueryFormatSupport(RHI::Format::R16_FLOAT) & required) != required)
        {
            frame.aoReceipt.reason = AmbientOcclusionReason::FormatUnavailable;
            return;
        }
        frame.aoPlan = PlanAmbientOcclusion(request, frame.source);
        if (!frame.aoPlan)
        {
            frame.aoReceipt.reason = AmbientOcclusionReason::ProjectionRange;
        }
    }

    /// @brief 只有当前普通不透明颜色和真实方向阴影组可共同驱动接触追踪.
    static void PlanContactShadowsForView(const ForwardDevice &device, ForwardFrameData &frame,
                                          const PreparedView &view)
    {
        using enum ContactShadowReason;
        if (view.requestedContactShadows == ContactShadowQuality::Off)
        {
            return;
        }
        if (!frame.usesLighting || frame.needs.surfaceOnly || IsShadowPreview(frame.environment.program))
        {
            frame.contactReceipt.reason = NoConsumer;
            return;
        }
        if (!frame.shadow || frame.shadow->queryRows.front().kind != 0)
        {
            frame.contactReceipt.reason = NoDirectionalGroup;
            return;
        }
        using RHI::FormatSupport;
        const auto required = FormatSupport::Texture | FormatSupport::RenderTarget | FormatSupport::ShaderLoad;
        if ((device.device.QueryFormatSupport(RHI::Format::R8_UNORM) & required) != required ||
            (device.device.QueryFormatSupport(RHI::Format::R32_FLOAT) & required) != required)
        {
            frame.contactReceipt.reason = FormatUnavailable;
            return;
        }
        const auto &shadow = *frame.shadow;
        // 主方向组在实际紧排绑定中居首. 追踪沿用该组已编码的朝光轴.
        frame.contactPlan = PlanContactShadows(view.requestedContactShadows, frame.source,
                                              shadow.queryRows.front().lightDirection);
        if (!frame.contactPlan)
        {
            frame.contactReceipt.reason = ProjectionRange;
            return;
        }
        frame.contactReceipt = {ContactShadowWork{{shadow.depth.layers.front().light, view.requestedContactShadows},
            frame.source.layout.rect.extent, frame.contactPlan->extentSteps[2]}, None};
    }

    /// @brief 在安全槽内复用阴影 View 常量, 修改仅登记本轮的图上传.
    static void PrepareCasterConstants(ForwardDevice &device, StaticDrawWork &work, const auto &value)
    {
        if (!work.view || work.view->capacity != device.capacity)
        {
            work.view = CreateConstantRow(device, sizeof(value), 0);
            work.viewValues.reset();
        }
        device.Use(*work.view);
        const auto &previous = work.viewValues;
        if (!work.view->accepted || !previous || !SameRasterTransform(value, *previous))
        {
            work.view->accepted = false;
            work.uploads.Add(work.view, work.view->buffer, std::as_bytes(std::span(&value, 1)),
                            GraphUploadSource::ForwardView, device.preparingView);
            work.viewValues = value;
        }
    }

    static constexpr auto ShadowVariantBase = std::size_t(SurfacePhase::ShadowDepth) * GeometryPhaseSlots;

    /// @brief 按当前 View 的查询设置更新常量. 过滤切换只改变查询输入.
    static void PrepareShadowConstants(ForwardDevice &device, ForwardFrameData &frame, const PreparedView &view)
    {
        auto &shadow = *frame.shadow;
        StaticAbi::ForwardShadowView value{};
        // 方向光若获准总是首组. 级联选级使用这里的前向和主 View 行的眼点.
        if (shadow.queryRows.front().kind == 0)
        {
            value.directionalGroup = 1;
            const std::span camera(view.camera->worldFromView);
            for (std::size_t axis = 0; axis < 3; ++axis)
            {
                value.cameraForward[axis] = static_cast<float>(-camera[8 + axis]);
            }
        }
        value.edge = shadow.depth.edge;
        value.layerCount = shadow.depth.count;
        value.pcf = shadow.depth.filter == ShadowFilter::Pcf;
        value.innerScale = static_cast<float>(ShadowInnerScale(value.edge));
        static_assert(sizeof(value) <= RHI::ConstantBufferOffsetSizeAlignment);
        if (!shadow.constants || shadow.constants->capacity != device.capacity)
        {
            shadow.constants = CreateConstantRow(device, sizeof(value), std::nullopt);
        }
        device.Use(*shadow.constants);
        const auto &previous = shadow.values;
        if (!shadow.constants->accepted || !previous || previous->cameraForward != value.cameraForward ||
            previous->edge != value.edge || previous->layerCount != value.layerCount || previous->pcf != value.pcf ||
            previous->directionalGroup != value.directionalGroup)
        {
            shadow.constants->accepted = false;
            frame.uploads.Add(shadow.constants, shadow.constants->buffer, std::as_bytes(std::span(&value, 1)),
                              GraphUploadSource::ForwardView, device.preparingView);
            shadow.values = value;
        }
    }

    /// @brief 按物理层顺序保存同次产生的查询行和写深度偏移, 两者沿相同原点与矩阵解释.
    static void PackShadowQuery(ShadowFrame &shadow, std::size_t first, const ShadowLightPlan &light)
    {
        for (std::size_t i = 0; i < light.regionCount; ++i)
        {
            const auto encoded = EncodeShadowLayer(light, i, shadow.depth.edge);
            if (!encoded)
            {
                const auto reason = std::holds_alternative<DirectionalShadowPlan>(light.views) ?
                    "Directional shadow projection exceeds float range" : "Local shadow projection exceeds float range";
                Reject(ViewSettingReason::InvalidProjection, reason);
            }
            shadow.queryRows[first + i] = encoded->query;
            shadow.casterClipZ[first + i] = encoded->casterClipZ;
        }
    }

    /// @brief 深度与查询共用同一编码, 写入沿常规深度方向追加 caster 偏移.
    static StaticAbi::ForwardView ShadowRasterView(const ShadowFrame &shadow, std::size_t first, std::size_t i) noexcept
    {
        const auto &row = shadow.queryRows[first + i];
        StaticAbi::ForwardView raster{};
        const auto &group = shadow.queryRows[first];
        // 级联各有拟合原点, 点光六面共用灯位. 深度写入沿用查询矩阵, 仅替换编码时已舍入的 Z 常量.
        const auto &origin = group.kind == 0 ? row : group;
        raster.originHigh = origin.originHigh;
        raster.originLow = origin.originLow;
        raster.originResidual = origin.originResidual;
        for (std::size_t column = 0; column < row.clipFromOrigin.size(); ++column)
        {
            raster.clipFromOrigin[column].value = row.clipFromOrigin[column].value;
        }
        raster.clipFromOrigin[3].value[2] = shadow.casterClipZ[first + i];
        return raster;
    }

    /// @brief 同一数组需生产时才逐层准备静态 caster. 各层按原计划组顺序编号.
    static void PrepareShadowCasters(ForwardDevice &device, ForwardFrameData &frame, const PreparedView &view,
                                     std::span<const ShadowLightPlan> groups)
    {
        auto &shadow = *frame.shadow;
        auto &depth = shadow.depth;
        depth.variants.reset();
        depth.degradation.reset();
        depth.drawBatches = 0;
        shadow.levels.reserve(depth.count);
        while (shadow.levels.size() < depth.count)
        {
            shadow.levels.emplace_back(frame.uploads, frame.encodings);
        }
        std::size_t first = 0;
        for (const auto &light : groups)
        {
            for (std::size_t i = 0; i < light.regionCount; ++i)
            {
                auto &level = shadow.levels[first + i];
                std::map<MaterialRow *, std::size_t> rows;
                for (const auto index : light.Casters(i))
                {
                    PrepareDraw(device, level, view, index, rows, SurfacePhase::ShadowDepth, true);
                }
                if (level.degradation && !depth.degradation)
                {
                    depth.degradation = level.degradation;
                }
                if (level.draws.empty())
                {
                    continue;
                }
                PrepareCasterConstants(device, level, ShadowRasterView(shadow, first, i));
                SortDraws(level);
                PackBatches(device, level);
                depth.drawBatches += level.batches.size();
                for (const auto &batch : level.batches)
                {
                    const auto key = DrawShader(frame, level.draws[batch.firstDraw], SurfacePhase::ShadowDepth);
                    depth.variants.set(key.variant - ShadowVariantBase);
                }
            }
            first += light.regionCount;
        }
    }

    /// @brief 计划的 lights 顺序源自本次可见集合. 用与灯表相同的分段顺序发布组首层引用.
    static void PrepareShadowReferences(ForwardDevice &device, ForwardFrameData &frame, const PreparedView &view)
    {
        static_assert(StaticAbi::ShadowReferencesCapacity == StaticAbi::LightRowsCapacity);
        StaticAbi::ShadowReferencesData references{};
        std::array<std::uint32_t, MaxShadowLayers> firstReference{};
        const auto &plan = *view.shadows;
        std::uint32_t first = 1;
        for (std::size_t group = 0; group < plan.admitted.size(); ++group)
        {
            firstReference[group] = first;
            first += plan.admitted[group].regionCount;
        }
        // 组引用从 1 起算. 两表使用相同的分段游标, 未准入的灯也推进游标并保留零引用.
        LightRowCursor cursor{.local = frame.activeLights->directionalCount};
        for (const auto &link : plan.lights)
        {
            const auto row = cursor.Next(view.scene.lights[link.sceneLightIndex].light.type);
            if (link.plan)
            {
                references[row].group = firstReference[*link.plan];
            }
        }
        PrepareDrawBuffer(device, frame, frame.shadow->references, GraphUsage::ShaderRead,
                          std::as_bytes(std::span(references)), sizeof(StaticAbi::ForwardShadowReference),
                          GraphUploadSource::ForwardView);
    }

    /// @brief 按组枚举次序紧排物理层, 同步生成查询行. 导入候选须有可读出口且逐层身份和内容代匹配.
    /// 命中时仍登记旧深度使用过的程序键, 待本帧选代后由 ApplyShadowShaders 决定是否补画.
    static void PlanShadowDraws(ForwardDevice &device, ForwardFrameData &frame, const PreparedView &view,
                                 std::span<const ShadowLightPlan> groups)
    {
        if (!frame.shadow)
        {
            frame.shadow.emplace();
        }
        auto &shadow = *frame.shadow;
        auto &depth = shadow.depth;
        const auto &retained = view.acceptedShadowDepth;
        if (retained && retained->device == &device.device && retained->retained.Readable() &&
            retained->Matches(view.view, view.scene.scene, *view.shadows, groups))
        {
            depth = *retained;
        }
        else
        {
            depth = {.view = view.view, .scene = view.scene.scene, .edge = view.shadows->edge,
                     .groups = static_cast<std::uint32_t>(groups.size()), .device = &device.device};
            for (const auto &group : groups)
            {
                for (const auto &region : group.Regions())
                {
                    depth.layers[depth.count++] = {group.light, region};
                }
            }
        }
        depth.drawBatches = 0;
        depth.filter = view.shadowStatistics.filter;
        shadow.queryRows = {};
        std::size_t first = 0;
        for (const auto &group : groups)
        {
            PackShadowQuery(shadow, first, group);
            first += group.regionCount;
        }
        static_assert(StaticAbi::ShadowLayersCapacity == MaxShadowLayers);
        PrepareShadowConstants(device, frame, view);
        PrepareDrawBuffer(device, frame, shadow.layerRows, GraphUsage::ShaderRead,
                          std::as_bytes(std::span(shadow.queryRows)), sizeof(StaticAbi::ForwardShadowLayer),
                          GraphUploadSource::ForwardView);
        if (!depth.retained)
        {
            PrepareShadowCasters(device, frame, view, groups);
        }
        static_assert(decltype(depth.variants){}.size() == GeometryPhaseSlots);
        for (std::size_t slot = 0; slot < depth.variants.size(); ++slot)
        {
            if (depth.variants[slot])
            {
                device.shaderDemand.Add({Shader::ProductShader::StaticShadowDepth, ShadowVariantBase + slot});
            }
        }
    }

    /// @brief 冻结已绑定的阴影查询. 不透明, 折射和受光 BLEND 共用这一份灯组及查询常量.
    static ShadowHistorySampling CaptureShadowSampling(const ShadowFrame &shadow) noexcept
    {
        const auto &depth = shadow.depth;
        ShadowHistorySampling sampling{.edge = depth.edge, .filter = depth.filter};
        // 保留 Shader 所见的精度. 方向光每层都有正远端, 局部灯半径位于组首行.
        for (std::size_t i = 0; i < depth.count; ++i)
        {
            const auto &row = shadow.queryRows[i];
            sampling.layers[i] = {depth.layers[i].light, row.farDepth, row.transition, {row.nearDepth, row.farPlane}};
        }
        return sampling;
    }

    /// @brief SceneFrame 按实体连续写入槽, View 裁剪保留原顺序. 在排序合批前逐组结算,
    /// 每个原因按对象只记一次, 无需持有额外的跨帧实体表或按名称猜测缺席原因.
    struct ObjectCoverage
    {
        std::bitset<PreviewCoverage::ReasonCount> reasons;
        bool drawn = false;

        /// @brief 每个可见源槽调用一次. 空原因说明已经入队, 同一原因可命中多个槽.
        void Add(PreviewCoverage &total, std::optional<MaterialDrawSkipReason> skipped) noexcept
        {
            if (!skipped)
            {
                drawn = true;
                return;
            }
            const auto index = std::size_t(*skipped);
            ++total.excluded[index].slots;
            if (!reasons[index])
            {
                reasons[index] = true;
                ++total.excluded[index].objects;
            }
        }

        /// @brief 在对象的最后一个槽之后结算一次. 全部缺席和部分缺席互斥.
        void Finish(PreviewCoverage &total) const noexcept
        {
            ++total.candidates;
            if (!drawn)
            {
                ++total.missing;
            }
            else if (reasons.any())
            {
                ++total.partial;
            }
        }
    };

    void PlanDraws(ForwardDevice &device, ForwardFrameData &frame, const PreparedView &view, PreviewMode mode,
                   const ShadowLightPlan *shadowLight, PreviewCoverage *coverage)
    {
        const auto begin = std::chrono::steady_clock::now();
        // 先收集几何和材质写入, 据实际可绘项选择后续灯表和 View 常量. 各路准备结束后统一封存.
        std::map<MaterialRow *, std::size_t> rows;
        const auto phase = ColorPhase(frame.needs);
        const bool needsSurface = frame.needs.NeedsCoreSurface();
        const bool needsColor = !frame.needs.surfaceOnly;
        const bool litColor = needsColor && !shadowLight && IsLitPreview(mode);
        const bool surfaceOnly = needsSurface && (!needsColor || shadowLight);
        auto *blend = needsColor && !shadowLight ? &frame.blend : nullptr;
        auto *refraction = blend && mode == PreviewMode::PhysicalLighting ? &frame.refraction : nullptr;
        {
            // 采集实际 Draw 时只有上次安全槽留下的绘制缓存, 冷分配受阻即可回收. 离开作用域或失败均结束借用.
            struct ClearDrawCacheBorrow
            {
                ForwardDevice &device;
                ~ClearDrawCacheBorrow() { device.reclaimableDrawBuffers = nullptr; }
            } borrow{device};
            assert(!device.reclaimableDrawBuffers);
            device.reclaimableDrawBuffers = &frame;
            // 这里按裁剪后的连续实体分组. 后续材质排序会打散同一实体的源槽, 影图的重复投射也不再计数.
            ObjectCoverage object;
            for (std::size_t i = 0; i < view.primitives.size(); ++i)
            {
                const auto index = view.primitives[i];
                const auto skipped = PrepareDraw(device, frame, view, index, rows, phase,
                    shadowLight != nullptr && !needsSurface, litColor, surfaceOnly, blend, refraction,
                    frame.needs.screen.ssrEligibility);
                if (coverage)
                {
                    object.Add(*coverage, skipped);
                    if (i + 1 == view.primitives.size() ||
                        view.scene.primitives[view.primitives[i + 1]].object != view.scene.primitives[index].object)
                    {
                        object.Finish(*coverage);
                        object = {};
                    }
                }
            }
        }
        const bool hasBlend = !frame.blend.draws.empty();
        const bool hasRefraction = !frame.refraction.draws.empty();
        if (std::ranges::any_of(frame.refraction.draws, [](const auto &draw)
            { return draw.color == MaterialColorProfile::Volume; }) &&
            (device.device.QueryFormatSupport(DepthFormat) & RHI::FormatSupport::ShaderSample) !=
                RHI::FormatSupport::ShaderSample)
        {
            Reject(ViewSettingReason::SceneAttachmentLimit, "Volume refraction requires sampled opaque D32");
        }
        const bool hasDraws = !frame.draws.empty() || hasBlend || hasRefraction;
        if (hasRefraction)
        {
            frame.needs.refractionBackground = true;
            if (frame.alternate)
            {
                frame.alternate->needs.refractionBackground = true;
            }
        }
        if (frame.draws.empty())
        {
            frame.deferredView.reset();
        }
        // 不透明及折射工作集各自确定等深覆盖顺序, BLEND 按当前相机从远到近排列.
        // 间接参数与实例块按各自实际批次计量, 先归还形状不匹配的旧存储再申请本轮资源.
        SortDraws(frame, true);
        BuildBatches(device, frame, OpaqueBatchPasses(frame.needs, shadowLight != nullptr, view.requestedReflections),
                     frame.batches, frame.indirectArguments);
        std::vector<RHI::DrawIndexedIndirectArguments> blendArguments;
        std::vector<RHI::DrawIndexedIndirectArguments> refractionArguments;
        if (hasBlend)
        {
            SortBlendDraws(frame.blend, view.scene);
            BuildBatches(device, frame.blend, {.sortedBlend = true}, frame.blend.batches, blendArguments);
        }
        if (hasRefraction)
        {
            SortDraws(frame.refraction, true);
            BuildBatches(device, frame.refraction, {}, frame.refraction.batches, refractionArguments);
        }
        const auto blendValues = std::as_bytes(std::span(blendArguments));
        const auto refractionValues = std::as_bytes(std::span(refractionArguments));
        TrimDrawBuffers(device, frame, std::span(frame.indirectArguments).size_bytes());
        TrimDrawBuffers(device, frame.blend, blendValues.size());
        TrimDrawBuffers(device, frame.refraction, refractionValues.size());
        // 此处结束三类可见绘制的构建区间. 后续灯表, 环境和阴影 caster 准备仍计入外层场景时间.
        frame.drawBuildSeconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count();
        // 视锥为空仍可交付清屏背景. 有候选却全部跳过时, 颜色和诊断都没有可发布的结果.
        // 例如透射槽不参与阴影诊断, 只记录缺席原因, 未必产生降级文字. 独立表面保留原拒绝条件.
        if (!hasDraws && (needsColor ? !view.primitives.empty() : frame.degradation.has_value()))
        {
            // RejectView 会重置本路的准备数据. 主视口先随失败值复制统计, 无图例的离屏颜色也遵守相同的拒绝条件.
            const auto reason = shadowLight ? "No eligible receivers for the shadow diagnostic" :
                                              "No eligible geometry for the requested preview";
            throw ForwardFailure{ViewSettingReason::SceneUnsupported,
                                 frame.degradation.value_or(Core::BoundedText(reason)),
                                 coverage ? std::optional{*coverage} : std::nullopt};
        }
        // 不透明受光驱动 Froxel. 只要有受光颜色, 就准备本 View 所需的灯表, 阴影及环境.
        const auto lit = [](const auto &row) { return row->values.unlit == 0; };
        frame.usesLighting = litColor && std::ranges::any_of(frame.materialRows, lit);
        const bool usesLighting = frame.usesLighting || hasRefraction ||
            (litColor && std::ranges::any_of(frame.blend.materialRows, lit));
        if (shadowLight)
        {
            if (const auto *local = std::get_if<LocalShadowSelection>(&view.shadowDiagnostic))
            {
                frame.source.localShadow = *local;
                frame.environment.program = local->kind == Asset::ModelLightKind::Spot ?
                    LightingProgram::SpotPreview : LightingProgram::PointPreview;
            }
            else
            {
                frame.source.directionalCascades = shadowLight->regionCount;
                frame.environment.program = LightingProgram::CascadePreview;
            }
        }
        else if (needsColor)
        {
            PrepareEnvironment(device, frame, view, mode, usesLighting);
        }
        // 到这里, 非空 shadowLight 已有可绘接收者. 即使不做普通受光, 也要为该诊断灯准备深度组.
        const auto groups = needsColor ? view.ShadowGroups(usesLighting) : std::span<const ShadowLightPlan>{};
        if (!groups.empty() && hasDraws)
        {
            if (usesLighting)
            {
                // 三个受光布局对应相同顺序的数组变体. 查询档在常量中切换.
                frame.environment.program = static_cast<LightingProgram>(
                    std::size_t(LightingProgram::LegacyShadows) + std::size_t(frame.environment.program));
            }
            PlanShadowDraws(device, frame, view, groups);
        }
        else
        {
            frame.shadow.reset();
        }
        if (litColor)
        {
            auto &history = frame.shadowHistory;
            // 按实际参绘的不透明, 折射及 BLEND 判断接收资格. 即使本轮没有准入影图, 另一套设置仍可能在此位姿产生阴影.
            history.hasReceiver = usesLighting && hasDraws;
            if (frame.shadow)
            {
                history.sampling = CaptureShadowSampling(*frame.shadow);
            }
            history.compatiblePredecessor = view.CompatibleShadowPredecessor(history.sampling, history.hasReceiver);
        }
        frame.environment.program = OpaqueColorProgram(frame, frame.source.opaquePath);
        frame.deferredColor = DeferredColor(frame, frame.needs, frame.environment.program);
        if (frame.deferredColor)
        {
            frame.deferredViewValues = EncodeDeferredView(frame, view);
            device.shaderDemand.Add(*frame.deferredColor);
        }
        PlanReflectionForView(device, frame, view);
        if (hasDraws)
        {
            // 只为实际核心或前向颜色准备灯表, 无光照的前向配方沿用共享零表.
            if (needsColor && !shadowLight)
            {
                PrepareLightTable(device, frame, view, usesLighting);
                if (frame.shadow)
                {
                    PrepareShadowReferences(device, frame, view);
                }
            }
            PrepareViewRow(device, frame, view, mode);
        }
        if (!frame.draws.empty())
        {
            // 实例块供两个策略共用. 选路后才登记所选参数的物理写入.
            PrepareInstanceBlocks(device, frame);
            BindBatches(device, frame, frame.batches);
        }
        const auto preparePostColor = [&](StaticDrawWork &work, std::span<const std::byte> arguments,
                                          auto shader)
        {
            if (arguments.empty())
            {
                return;
            }
            PrepareInstanceBlocks(device, work);
            BindBatches(device, work, work.batches);
            PrepareDrawBuffer(device, work, work.indirect, GraphUsage::IndirectArgument, arguments);
            work.view = frame.view;
            for (const auto &batch : work.batches)
            {
                device.shaderDemand.Add(shader(frame, work.draws[batch.firstDraw]));
            }
        };
        preparePostColor(frame.refraction, refractionValues, RefractionShader);
        preparePostColor(frame.blend, blendValues, BlendShader);
        if (frame.environment.sky)
        {
            device.shaderDemand.Add({Shader::ProductShader::ForwardSky, 0});
        }
        for (const auto &batch : frame.batches)
        {
            VisitOpaqueDrawShaders(frame, frame.draws[batch.firstDraw], frame.needs, frame.environment.program,
                [&](ShaderPipelineRequest key) { device.shaderDemand.Add(key); });
        }
        VisitHierarchyShaders(frame.needs, [&](ShaderPipelineRequest key) { device.shaderDemand.Add(key); });
        PlanAmbientOcclusionForView(device, frame, view);
        PlanContactShadowsForView(device, frame, view);
        const auto addOptional = [&](ShaderPipelineRequest key) { device.shaderDemand.Add(key, false); };
        const auto visitEffects = [&](const ViewResourceNeeds &needs, LightingProgram program)
        {
            if (frame.reflectionReceipt.state == ReflectionState::Primed)
            {
                // 建史帧也要预备下一帧的追踪程序. 缺少配对时, 先按最近普通颜色用过的 AO/接触组合登记需求.
                // ApplyDrawShaders 会等本帧 AO 与接触退路确定后, 再检查实际受光角色能否支持建史.
                const auto &old = frame.reflectionHistory;
                const bool ao = frame.aoPlan && (old ? old->profile.ao.has_value() : view.previousColorUsedAo);
                const bool contact = frame.contactPlan && (old ? old->profile.contact.has_value() : view.previousColorUsedContact);
                VisitScreenColorShaders(frame, needs, program, ao, contact, addOptional, true);
            }
            // 先登记单效果角色. 合图容量或组合 Pipeline 拒绝后, 单效果重试仍能从冻结代取得匹配配方.
            if (frame.aoPlan)
            {
                VisitScreenColorShaders(frame, needs, program, true, false, addOptional);
            }
            if (frame.contactPlan)
            {
                VisitScreenColorShaders(frame, needs, program, false, true, addOptional);
                if (frame.aoPlan)
                {
                    VisitScreenColorShaders(frame, needs, program, true, true, addOptional);
                }
            }
        };
        visitEffects(frame.needs, frame.environment.program);
        if (frame.alternate && !frame.alternate->failure)
        {
            const auto &candidate = *frame.alternate;
            const auto program = OpaqueColorProgram(frame, candidate.path);
            if (const auto core = DeferredColor(frame, candidate.needs, program))
            {
                frame.deferredViewValues = EncodeDeferredView(frame, view);
                device.shaderDemand.Add(*core, false);
            }
            // 有效批次可能混合两种路由. 待选表面角色从其真正会处理的 Draw 收集.
            for (const auto &draw : frame.draws)
            {
                VisitOpaqueDrawShaders(frame, draw, candidate.needs, program,
                    [&](ShaderPipelineRequest key) { device.shaderDemand.Add(key, false); });
            }
            VisitHierarchyShaders(candidate.needs, [&](ShaderPipelineRequest key) { device.shaderDemand.Add(key, false); });
            visitEffects(candidate.needs, program);
        }
    }

    std::optional<ForwardFailure> CheckOpaqueShaders(const ForwardDevice &device,
        const ForwardFrameData &frame, const ViewResourceNeeds &needs, LightingProgram program) noexcept
    {
        ShaderDemand checked;
        std::optional<ForwardFailure> issue;
        const auto visit = [&](ShaderPipelineRequest key)
        {
            if ((issue && issue->reason != ViewSettingReason::ShaderPending) || checked.Contains(key))
            {
                return;
            }
            checked.Add(key);
            if (auto rejected = device.CheckSwitchShader(key))
            {
                issue = std::move(rejected);
            }
        };
        if (const auto core = DeferredColor(frame, needs, program))
        {
            visit(*core);
        }
        VisitHierarchyShaders(needs, visit);
        for (const auto &draw : frame.draws)
        {
            VisitOpaqueDrawShaders(frame, draw, needs, program, visit);
            if (issue && issue->reason != ViewSettingReason::ShaderPending)
            {
                break;
            }
        }
        for (const auto &batch : frame.blend.batches)
        {
            visit(BlendShader(frame, frame.blend.draws[batch.firstDraw]));
        }
        for (const auto &batch : frame.refraction.batches)
        {
            visit(RefractionShader(frame, frame.refraction.draws[batch.firstDraw]));
        }
        return issue;
    }

    /// @brief 计入一个只由所选策略使用的缓冲, 暖槽复用等形存储和已接受的相同字节.
    static void CountOpaqueBuffer(const ForwardDevice &device, const DrawBuffer *buffer,
        std::span<const std::byte> values, OpaqueResourceDemand &demand) noexcept
    {
        const bool resident = FitsDrawBuffer(device, buffer, values.size());
        if (!resident)
        {
            demand.residency.bytes += values.size();
            ++demand.residency.entries;
        }
        if (!resident || !HasDrawBufferContents(*buffer, values))
        {
            demand.uploads.first += values.size();
            ++demand.uploads.second;
        }
    }

    /// @brief 按本策略的实际间接参数和 Pass 计量. 同形缓冲不增加分配额度, 仅在内容改变或未获接受时计入上传.
    static OpaqueResourceDemand MeasureOpaqueResources(const ForwardDevice &device, const ForwardFrameData &frame,
        const PreparedView &view, bool coreLighting, LightingProgram program, BatchPasses passes,
        std::span<const std::byte> indirectValues) noexcept
    {
        const bool froxels = UsesFroxels(program);
        if ((froxels && !view.froxels) || (coreLighting && !frame.deferredViewValues))
        {
            return {};
        }
        OpaqueResourceDemand demand{};
        if (froxels)
        {
            demand.uploads = FroxelUpload::UploadRequirements();
            // 四块 GPU 缓冲共用一个 Allocation, 按合计字节和一个条目计入设备额度.
            demand.residency = {demand.uploads.first, 1};
        }
        if (coreLighting)
        {
            CountOpaqueBuffer(device, frame.deferredView.get(),
                              std::as_bytes(std::span(&*frame.deferredViewValues, 1)), demand);
        }
        if (!indirectValues.empty())
        {
            CountOpaqueBuffer(device, frame.indirect.get(), indirectValues, demand);
        }
        // 覆盖需要尚未接受的白图时, 回退策略也要保有这一笔写入和可能的新存储.
        if (passes.coverage && (!device.white || !frame.uploads.HasMaterialTexture(*device.white)) &&
            std::ranges::any_of(frame.materialRows, [](const auto &row)
            {
                return row->values.alphaMode == StaticAbi::AlphaModeOpaque;
            }))
        {
            demand.uploads.first += CoverageWhiteBytes;
            ++demand.uploads.second;
            demand.residency.coverageWhite = !device.white || device.white->uploadRecorded;
        }
        return demand;
    }

    OpaqueResourceDemand OpaqueRequirements(const ForwardDevice &device, const ForwardFrameData &frame,
        const PreparedView &view, bool coreLighting, LightingProgram program) noexcept
    {
        const auto passes = OpaqueBatchPasses(frame.needs, IsShadowPreview(program), view.requestedReflections);
        return MeasureOpaqueResources(device, frame, view, coreLighting, program, passes,
                                      std::as_bytes(std::span(frame.indirectArguments)));
    }

    /// @brief 候选完成前保有覆盖及辅助集合, 只在路径准备成功后写入批次.
    struct OpaqueRasterBindings
    {
        std::size_t batch;
        MaterialBinding depth;
        MaterialBinding auxiliary;
    };

    /// @brief 在切换路径前暂存 OPAQUE 的替代采样集合. MASK 沿用真实覆盖纹理, 成功后才更新批次.
    static std::vector<OpaqueRasterBindings> PrepareOpaqueRasterBindings(ForwardDevice &device,
        const StaticDrawWork &work, std::span<const DrawBatch> batches, BatchPasses passes,
        std::shared_ptr<ResidentTexture> &depthTexture)
    {
        std::vector<OpaqueRasterBindings> bindings;
        if (!passes.coverage && !passes.surface)
        {
            return bindings;
        }
        for (std::size_t i = 0; i < batches.size(); ++i)
        {
            const auto &row = *work.materialRows[work.draws[batches[i].firstDraw].material];
            if (row.values.alphaMode == StaticAbi::AlphaModeMask)
            {
                continue;
            }
            MaterialBinding depth, auxiliary;
            if (passes.coverage)
            {
                if (!depthTexture)
                {
                    depthTexture = WhiteTexture(device, work.uploads);
                }
                if (row.textures.front() != depthTexture)
                {
                    const auto sampler = PrepareSampler(device, EffectiveSampler(Asset::ModelSampler{}));
                    depth = PrepareMaterialBinding(device, row, *depthTexture, sampler.Get(),
                                                   "Cannot prepare OPAQUE depth material binding");
                }
            }
            // 辅助表面已消费粗糙度图. 将覆盖绑定指向同一资源, 无需额外上传或依赖.
            if (passes.surface && NeedsAuxiliaryBinding(row))
            {
                auxiliary = PrepareMaterialBinding(device, row,
                    *row.textures[CoverageTextureCount], row.samplers[CoverageTextureCount].Get(),
                    "Cannot prepare SurfaceAux material binding");
            }
            if (depth || auxiliary)
            {
                bindings.push_back({i, std::move(depth), std::move(auxiliary)});
            }
        }
        return bindings;
    }

    void PrepareOpaqueResources(ForwardDevice &device, ForwardFrameData &frame, const PreparedView &view,
        const ViewResourceNeeds &needs, LightingProgram program, const GraphBufferSupport &buffers)
    {
        const auto core = DeferredColor(frame, needs, program);
        const auto passes = OpaqueBatchPasses(needs, IsShadowPreview(program), view.requestedReflections);
        const auto effectivePasses = OpaqueBatchPasses(frame.needs, IsShadowPreview(frame.environment.program),
                                                     view.requestedReflections);
        const bool rebatch = !frame.draws.empty() && passes != effectivePasses;
        std::vector<DrawBatch> batches;
        std::vector<RHI::DrawIndexedIndirectArguments> arguments;
        if (rebatch)
        {
            BuildBatches(device, frame, passes, batches, arguments);
        }
        // 实例块的顺序已冻结. 重分批可以改变间接命令条数, 后续预算和上传都取选中批次的参数跨度.
        const auto &selectedBatches = rebatch ? batches : frame.batches;
        const auto indirectValues = std::as_bytes(std::span(rebatch ? arguments : frame.indirectArguments));
        if (device.HasProtectedResidency())
        {
            // 选路失败还要恢复有效策略. 先按同一设备规则核对整组容量, 再尝试物化.
            device.CheckDeviceResidency(MeasureOpaqueResources(device, frame, view, core.has_value(), program,
                                                               passes, indirectValues).residency);
        }
        if (rebatch)
        {
            BindBatches(device, frame, batches, frame.batches);
        }
        auto &uploads = frame.uploads;
        const auto index = device.preparingView;
        const auto savedBudget = device.viewBudgets[index];
        const auto savedBytes = uploads.bytes;
        const auto savedWrites = uploads.writes;
        const auto savedBuffers = uploads.buffers.size();
        const auto savedTextures = uploads.textures.size();
        const auto savedWhite = device.white;
        const auto savedWhiteUse = savedWhite ? savedWhite->lastUse[index] : 0;
        const auto savedScreenUse = frame.deferredView ? frame.deferredView->lastUse[index] : 0;
        const auto savedIndirectUse = frame.indirect ? frame.indirect->lastUse[index] : 0;

        // 使用不同批次时仍索引同一有序实例块. 候选写入由上传批暂持, 完成前不替换有效策略的内容和绑定.
        auto indirect = frame.indirect;
        bool indirectWrite = false;
        auto screen = frame.deferredView;
        std::optional<FroxelUpload> froxels;
        std::shared_ptr<ResidentTexture> depthTexture;
        std::vector<OpaqueRasterBindings> rasterBindings;
        try
        {
            const auto [bytes, writes] = frame.opaqueUploadReservation;
            uploads.ReleaseWrites(bytes, writes);
            if (!indirectValues.empty())
            {
                UseDrawBuffer(device, indirect, GraphUsage::IndirectArgument, indirectValues.size());
                indirectWrite = !HasDrawBufferContents(*indirect, indirectValues);
                if (indirectWrite)
                {
                    indirect->contents.reserve(indirectValues.size());
                    uploads.Add(indirect, indirect->buffer, indirectValues, GraphUploadSource::ForwardDraw, index);
                }
            }
            if (core)
            {
                if (!frame.deferredViewValues)
                {
                    Reject(ViewSettingReason::InvalidProjection,
                           "DeferredLighting inverse projection exceeds the GPU float range");
                }
                const auto values = std::as_bytes(std::span(&*frame.deferredViewValues, 1));
                UseDrawBuffer(device, screen, GraphUsage::ConstantBuffer, values.size());
                if (!HasDrawBufferContents(*screen, values))
                {
                    // 为正常回执预留 CPU 字节空间, 使确认阶段只需复制实际接受的行.
                    screen->contents.reserve(values.size());
                    uploads.Add(screen, screen->buffer, values, GraphUploadSource::ForwardView, index);
                }
            }
            if (UsesFroxels(program))
            {
                if (!view.froxels)
                {
                    Core::BoundedText issue("Cannot prepare Froxel grid: ");
                    issue.Append(FroxelStatusName(view.froxelStatus));
                    Reject(ViewSettingReason::ScenePreparationFailed, issue.View());
                }
                froxels = FroxelUpload::Prepare(device, uploads, view, buffers);
            }
            rasterBindings = PrepareOpaqueRasterBindings(device, frame, selectedBatches, passes, depthTexture);
        }
        catch (...)
        {
            // 撤回私有写入和使用证据. 缓存仍描述尝试前的内容及接受状态.
            uploads.buffers.resize(savedBuffers);
            uploads.textures.resize(savedTextures);
            uploads.bytes = savedBytes;
            uploads.writes = savedWrites;
            device.viewBudgets[index] = savedBudget;
            if (frame.deferredView)
            {
                frame.deferredView->lastUse[index] = savedScreenUse;
            }
            if (frame.indirect)
            {
                frame.indirect->lastUse[index] = savedIndirectUse;
            }
            device.white = savedWhite;
            if (savedWhite)
            {
                savedWhite->lastUse[index] = savedWhiteUse;
            }
            throw;
        }
        if (indirectWrite)
        {
            // 物化前已预留字节空间. 只有完整准备成功才替换参数快照, 图确认其写入后可供下次复用.
            indirect->accepted = false;
            indirect->contents.resize(indirectValues.size());
            std::ranges::copy(indirectValues, indirect->contents.begin());
        }
        if (rebatch)
        {
            frame.batches = std::move(batches);
        }
        for (auto &bindings : rasterBindings)
        {
            auto &batch = frame.batches[bindings.batch];
            batch.opaqueDepthMaterial = std::move(bindings.depth);
            batch.opaqueAuxiliaryMaterial = std::move(bindings.auxiliary);
        }
        frame.indirect = std::move(indirect);
        frame.opaqueDepthTexture = std::move(depthTexture);
        frame.indirectArguments.clear();
        frame.needs = needs;
        frame.environment.program = program;
        frame.deferredColor = core;
        frame.deferredView = std::move(screen);
        frame.froxelUpload = std::move(froxels);
        frame.opaqueUploadReservation = {};
        frame.opaqueResourcesReady = true;
    }

    /// @brief 从冻结代确认只读导入. 程序变化时才为原计划补办重绘, 沿用该 View 的准备预算.
    static void ApplyShadowShaders(ForwardDevice &device, ForwardFrameData &frame, const PreparedView &view)
    {
        auto &shadow = *frame.shadow;
        auto &depth = shadow.depth;
        // 仅清除的层组与深度程序独立. 含绘制的组用该角色的包摘要识别会改变阴影写入的换代.
        const auto program = depth.variants.any() ?
            device.activeShaders->programs.ProgramContent(Shader::ProductShader::StaticShadowDepth) : std::string_view{};
        if (depth.retained)
        {
            if (depth.program.View() == program)
            {
                return;
            }
            depth.retained = {};
            PrepareShadowCasters(device, frame, view, view.ShadowGroups(true));
        }
        for (auto &level : std::span(shadow.levels).first(depth.count))
        {
            for (const auto &batch : level.batches)
            {
                auto &draw = level.draws[batch.firstDraw];
                draw.depthPipeline = device.RequestShader(DrawShader(frame, draw, SurfacePhase::ShadowDepth));
                if (!draw.depthPipeline)
                {
                    Reject(ViewSettingReason::ShaderPending, "Waiting for prepared shadow depth pipelines");
                }
            }
        }
        depth.program.Assign(program);
    }

    /// @brief 检查本路的屏幕颜色组合. 未就绪时仍可用本轮基础着色交付颜色.
    /// 同一键仅检查一次. 遇到等待仍继续查找硬拒绝, 避免把缺包一直显示为预热.
    static std::optional<ForwardFailure> CheckScreenColorShaders(const ForwardDevice &device,
        const ForwardFrameData &frame, bool ao, bool contact, bool reflection = false) noexcept
    {
        std::optional<ForwardFailure> failure;
        ShaderDemand checked;
        VisitScreenColorShaders(frame, frame.needs, frame.environment.program, ao, contact,
            [&](ShaderPipelineRequest key)
        {
            if (!checked.Contains(key) && (!failure || failure->reason == ViewSettingReason::ShaderPending))
            {
                checked.Add(key);
                if (!device.activeShaders->programs.FindPipeline(key))
                {
                    failure = device.CheckSwitchShader(key);
                    assert(failure);
                }
            }
        }, reflection);
        return failure;
    }

    /// @brief 分别结算 AO 和接触组合. 录制前候选可单独撤去接触并继续使用 AO.
    static void FinishScreenColorShaders(const ForwardDevice &device, ForwardFrameData &frame,
                                          const PreparedView &view)
    {
        const auto program = FullListProgram(frame.environment.program);
        const auto base = LightLayoutIndex(program, false);
        const auto sheen = LightLayoutIndex(program, true);
        if (frame.aoPlan)
        {
            if (const auto failure = CheckScreenColorShaders(device, frame, true, false))
            {
                frame.source.shaderFailures.ambientOcclusion = failure->ShaderRejection();
                frame.aoReceipt.reason = failure->reason == ViewSettingReason::ShaderPending ?
                    AmbientOcclusionReason::ShaderPending : AmbientOcclusionReason::ShaderUnavailable;
                frame.aoPlan.reset();
            }
            else
            {
                frame.aoLightLayout = device.aoLightLayouts[base];
                frame.aoSheenLayout = device.aoLightLayouts[sheen];
                frame.aoReceipt = {view.requestedAo, frame.aoPlan->workExtent, {}};
            }
        }
        if (frame.contactPlan)
        {
            // 组图时可能只撤去 AO, 先保证单独的接触着色可用. 组合键失败只撤去接触, 保留已就绪的 AO.
            auto failure = CheckScreenColorShaders(device, frame, false, true);
            if (!failure && frame.aoPlan)
            {
                failure = CheckScreenColorShaders(device, frame, true, true);
            }
            if (failure)
            {
                frame.source.shaderFailures.contactShadows = failure->ShaderRejection();
                frame.contactReceipt = {{}, failure->reason == ViewSettingReason::ShaderPending ?
                    ContactShadowReason::ShaderPending : ContactShadowReason::ShaderUnavailable};
                frame.contactPlan.reset();
                return;
            }
            for (std::size_t ao = 0; ao < frame.contactLightLayouts.size(); ++ao)
            {
                frame.contactLightLayouts[ao] = device.contactLightLayouts[ao][base];
                frame.contactSheenLayouts[ao] = device.contactLightLayouts[ao][sheen];
            }
        }
    }

    void ApplyDrawShaders(ForwardDevice &device, ForwardFrameData &frame, const PreparedView &view)
    {
        bool shaderReady = true;
        if (frame.environment.sky)
        {
            frame.environment.skyPipeline = device.RequestShader({Shader::ProductShader::ForwardSky, 0});
            frame.environment.skyLayout = device.activeShaders->programs.skyLayout;
            shaderReady = bool(frame.environment.skyPipeline);
        }
        if (frame.deferredColor)
        {
            frame.deferredPipeline = device.RequestShader(*frame.deferredColor);
            frame.deferredSurfaceLayout = device.deferredSurfaceLayout;
            shaderReady &= bool(frame.deferredPipeline);
        }
        VisitHierarchyShaders(frame.needs, [&](ShaderPipelineRequest key)
        {
            shaderReady &= bool(device.RequestShader(key));
        });
        // 本帧只从已选代取得各批次使用的句柄. 实例及间接参数已按固定状态分组.
        for (const auto &batch : frame.batches)
        {
            auto &draw = frame.draws[batch.firstDraw];
            const auto &material = *frame.materialRows[draw.material];
            if (UsesForwardColor(frame.needs, material.route))
            {
                draw.pipeline = device.RequestShader(OpaqueColorShader(frame, draw));
                shaderReady &= bool(draw.pipeline);
            }
            if (frame.needs.NeedsCoreSurface())
            {
                draw.surfacePipeline = device.RequestShader(SurfaceShader(material, draw,
                    frame.needs.screen.ssrEligibility && !frame.needs.NeedsForwardSurface()));
                shaderReady &= bool(draw.surfacePipeline);
            }
            if (frame.needs.NeedsForwardSurface())
            {
                shaderReady &= bool(device.RequestShader(CompactSurfaceShader(draw, frame.needs.screen.ssrEligibility)));
            }
            if (frame.needs.NeedsEarlyDepth())
            {
                draw.depthPipeline = device.RequestShader(DrawShader(frame, draw, SurfacePhase::Depth));
                shaderReady &= bool(draw.depthPipeline);
            }
        }
        for (const auto &batch : frame.blend.batches)
        {
            auto &draw = frame.blend.draws[batch.firstDraw];
            draw.pipeline = device.RequestShader(BlendShader(frame, draw));
            shaderReady &= bool(draw.pipeline);
        }
        for (const auto &batch : frame.refraction.batches)
        {
            auto &draw = frame.refraction.draws[batch.firstDraw];
            draw.pipeline = device.RequestShader(RefractionShader(frame, draw));
            shaderReady &= bool(draw.pipeline);
        }
        if (!shaderReady)
        {
            Reject(ViewSettingReason::ShaderPending, "Waiting for prepared Forward pipelines");
        }
        // 必需的绘制角色已经齐备. 可选效果分别记录旁路原因, 后继反射只检查实际保留的组合.
        FinishScreenColorShaders(device, frame, view);
        // 在实际受光组合上核对程序. 即使没有旧对, 已拒绝的角色也不能获准捕获新历史.
        if (frame.reflectionReceipt.state == ReflectionState::Primed)
        {
            const bool ao = frame.aoPlan.has_value();
            const bool contact = frame.contactPlan.has_value();
            if (const auto issue = CheckScreenColorShaders(device, frame, ao, contact, true))
            {
                frame.reflectionControls.reset();
                frame.source.shaderFailures.reflections = issue->ShaderRejection();
                frame.reflectionReceipt = {issue->reason == ViewSettingReason::ShaderPending ?
                    ReflectionState::ShaderPending : ReflectionState::ShaderUnavailable};
            }
            else if (frame.reflectionControls)
            {
                const auto index = 2 * std::size_t(contact) + std::size_t(ao);
                frame.reflectionLightLayouts[index] = device.reflectionLightLayouts[index][LightLayoutIndex(frame.environment.program)];
                frame.reflectionSheenLayouts[index] = device.reflectionLightLayouts[index][LightLayoutIndex(frame.environment.program, true)];
            }
        }
        if (frame.shadow)
        {
            ApplyShadowShaders(device, frame, view);
            if (const auto &skipped = frame.shadow->depth.degradation)
            {
                // 新产出与只读导入都取该深度组的实际跳过摘要. 主表面的摘要来自本轮绘制准备.
                if (frame.degradation)
                {
                    frame.degradation->Append(" | Shadow casters - ");
                    frame.degradation->Append(skipped->View());
                }
                else
                {
                    frame.degradation = skipped;
                }
            }
        }
        if (!frame.needs.surfaceOnly)
        {
            const auto program = frame.environment.program;
            frame.lightLayout = device.lightLayouts[LightLayoutIndex(program)];
            frame.sheenLightLayout = device.lightLayouts[LightLayoutIndex(program, true)];
            const auto fullList = FullListProgram(program);
            for (const auto &batch : frame.refraction.batches)
            {
                const bool volume = frame.refraction.draws[batch.firstDraw].color == MaterialColorProfile::Volume;
                auto &layout = volume ? frame.volumeLightLayout : frame.refractionLightLayout;
                layout = device.refractionLightLayouts[RefractionLayoutIndex(fullList, volume)];
            }
            if (UsesFroxels(program))
            {
                assert(device.froxelViewLayout);
                frame.froxelViewLayout = device.froxelViewLayout;
            }
        }
    }
}
