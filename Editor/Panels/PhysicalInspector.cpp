#include "PhysicalInspector.hpp"

/// @file
/// @brief 单字段提交和资源路径输入, 有效值由 Scene 和所选固定资产解析.

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <limits>
#include <numbers>
#include <type_traits>
#include <span>
#include <string>
#include <string_view>

#include <glm/gtc/quaternion.hpp>
#include <imgui.h>

#include "ConfirmNumber.hpp"
#include "PanelUi.hpp"
#include "ShadowInspection.hpp"
#include "Viewport/Viewport.hpp"
#include "Workspace.hpp"

namespace Physara::Editor::Detail
{
    static constexpr std::array TextureNames{"Base color texture [sRGB]", "Texture [Roughness = G, Metallic = B]",
        "Normal texture [linear]", "Occlusion texture [R]", "Emissive texture [sRGB]",
        "Specular strength texture [A]", "Specular color texture [sRGB]", "Clearcoat strength texture [R]",
        "Clearcoat roughness texture [G]", "Clearcoat normal texture [linear]", "Sheen color texture [sRGB]",
        "Sheen roughness texture [A]", "Anisotropy texture [linear RGB]",
        "Iridescence strength texture [linear R]", "Iridescence thickness texture [linear G]",
        "Transmission texture [linear R]", "Volume thickness texture [linear G]"};
    static_assert(TextureNames.size() == Scene::MaterialSlotCount);
    static constexpr double DegreesPerRadian = 180.0 / std::numbers::pi;

    /// @brief 每个文档/源版本拆成两个 ID, 防止延续上一目标的 ImGui 草稿.
    static void PushIdentity(std::uint64_t value)
    {
        ImGui::PushID(static_cast<int>(value));
        ImGui::PushID(static_cast<int>(value >> 32));
    }

    static void PopIdentity()
    {
        ImGui::PopID();
        ImGui::PopID();
    }

    // 状态和重置共用固定宽度. 值改变后的第一帧不能把下一项从指针下挤走.
    template <class T>
    static bool RestoreInherited(const char *label, const std::optional<T> &value, ObjectFields &fields)
    {
        const auto &style = ImGui::GetStyle();
        const auto right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
        const float width = ImGui::CalcTextSize("Reset override").x + style.FramePadding.x * 2.f;
        if (right - ImGui::GetItemRectMax().x >= width + style.ItemSpacing.x)
        {
            ImGui::SameLine();
        }
        ImGui::PushID(label);
        bool reset = false;
        if (value)
        {
            reset = fields.ResetButton(ImGui::GetContentRegionAvail().x >= width ? "Reset override" : "Reset");
            PanelUi::Tooltip("Override - restore inherited value");
        }
        else
        {
            ImGui::TextDisabled("Inherited");
        }
        ImGui::PopID();
        return reset;
    }

    using Material = Scene::MaterialOverride;

    // 以实际成员而非标签重读稀疏值. 继承和显式同值控制不同的恢复入口.
    template <class T>
    static void BindMaterial(ObjectFields &fields, std::optional<T> Material::*member)
    {
        fields.Bind([member](const Scene::EntityRecord &, const Scene::PrimitiveOverride *sparse)
            -> ObjectFields::InputValue
        {
            if (sparse && (sparse->material.*member))
            {
                return *(sparse->material.*member);
            }
            return {};
        });
    }

    // 图像发布与采样器, UV 各有独立寿命. 单项编辑仅比较对应的稀疏成员.
    // 缺少整个槽和仅缺少该成员都返回空值. 采样入口是否可用由 DrawTexture 依据有效图像判断.
    template <class Owner, class T>
    static void BindSampling(ObjectFields &fields, TextureTarget target, std::optional<T> Owner::*member)
    {
        fields.Bind([index = static_cast<std::size_t>(target.slot), member](
            const Scene::EntityRecord &, const Scene::PrimitiveOverride *sparse) -> ObjectFields::InputValue
        {
            if (!sparse || !sparse->textures[index])
            {
                return {};
            }
            const auto &slot = *sparse->textures[index];
            const auto &owner = [&]() -> const Owner &
            {
                if constexpr (std::is_same_v<Owner, Scene::SamplerOverride>)
                {
                    return slot.sampler;
                }
                else
                {
                    return slot;
                }
            }();
            const auto &value = owner.*member;
            return value ? ObjectFields::InputValue{*value} : ObjectFields::InputValue{};
        }, target.slot);
    }

    // 灯类型决定可用字段和光度单位. 类型变化时即使读数相同, 原稿也不能延续.
    template <class T>
    static void BindLight(ObjectFields &fields, const Scene::Light &light, T Scene::Light::*member)
    {
        fields.Bind([type = light.type, member](const Scene::EntityRecord &entity,
            const Scene::PrimitiveOverride *) -> ObjectFields::InputValue
        {
            const auto &current = entity.properties.light;
            if (!current || current->type != type)
            {
                return {};
            }
            return (*current).*member;
        });
    }

    constexpr auto FloatMax = std::numeric_limits<float>::max();
    constexpr NumericDomain Unit{.005, 0., 1.};
    constexpr NumericDomain Positive{.01, 0., FloatMax};

    // 这里检查窄化前的宽值. 有效材质的依赖关系在合入目标实例后统一由 Scene 判定.
    static NumericDomain Limits(std::optional<float> Material::*field)
    {
        if (field == &Material::ior || field == &Material::iridescenceIor)
        {
            return {.01, 1., FloatMax};
        }
        if (field == &Material::iridescenceThicknessMinimum || field == &Material::iridescenceThicknessMaximum)
        {
            return {1., 0., FloatMax};
        }
        if (field == &Material::normalScale || field == &Material::clearcoatNormalScale ||
            field == &Material::anisotropyRotation)
        {
            return {};
        }
        if (field == &Material::emissiveStrength || field == &Material::alphaCutoff ||
            field == &Material::thicknessFactor || field == &Material::dispersion)
        {
            return Positive;
        }
        return Unit;
    }

    // 先交出分量的独立确认, 再以更新后的向量开始选色. RGB 采样不会把刚确认的 alpha 并入同一条历史.
    // value 是本轮副本. 两次 Emit 各自保存提交值, Scene 在封存后按顺序校验.
    template <class Color, class MakeEdit>
    static void DrawColor(ObjectFields &fields, const char *label, Color value, NumericDomain domain,
                          bool pin, MakeEdit edit)
    {
        if (const auto next = fields.Vector(label, value, domain, true, pin))
        {
            value = *next;
            fields.Emit(edit(value));
        }
        ImGui::PushID(label);
        if (fields.Pick(value.data()))
        {
            fields.Emit(edit(value));
        }
        ImGui::PopID();
    }

    // 有效值决定读数, 可选成员是否存在决定重置资格. pin 允许把继承值显式固定到实例.
    // 数值和选色经过字段交接, 复选框与单项重置沿离散命令提交.
    template <class T>
    static void DrawMaterialField(const char *label, SurfaceTarget target, std::optional<T> Material::*field,
        const Material &overrides, T effective, ObjectFields &fields, WorkspaceFrame &frame, bool pin = false)
    {
        const bool overridden = (overrides.*field).has_value();
        BindMaterial(fields, field);
        if constexpr (std::is_same_v<T, bool>)
        {
            PanelUi::Label(label, 2.f);
            if (fields.Checkbox("##doubleSided", effective))
            {
                frame.physicalEdits.push_back({MaterialEdit{target, MaterialField<T>{field, effective}}, label});
            }
        }
        else if constexpr (std::is_same_v<T, float>)
        {
            if (auto next = fields.Number(label, effective, Limits(field), pin && !overridden))
            {
                fields.Emit({MaterialEdit{target, MaterialField<T>{field, static_cast<float>(*next)}}, label});
            }
        }
        else
        {
            auto domain = Unit;
            if constexpr (std::is_same_v<T, std::array<float, 3>>)
            {
                if (field == &Material::specularColorFactor)
                {
                    domain = Positive;
                }
            }
            DrawColor(fields, label, effective, domain, pin && !overridden, [&](T next)
            {
                return PhysicalEdit{MaterialEdit{target, MaterialField<T>{field, next}}, label};
            });
        }
        if (RestoreInherited(label, overrides.*field, fields))
        {
            frame.physicalEdits.push_back({MaterialEdit{target, MaterialField<T>{field, std::nullopt}}, label});
        }
    }

    // 衰减距离有三态. 只有显式动作会设置无限, 缺席的覆盖继续继承源值.
    static void DrawAttenuationDistance(SurfaceTarget target, const Material &overrides,
        Asset::VolumeDistance effective, ObjectFields &fields, WorkspaceFrame &frame)
    {
        constexpr auto label = "Attenuation distance (m)";
        constexpr auto field = &Material::attenuationDistance;
        BindMaterial(fields, field);
        const auto edit = [&](std::optional<Asset::VolumeDistance> distance)
        {
            return PhysicalEdit{MaterialEdit{target, MaterialField<Asset::VolumeDistance>{field, distance}}, label};
        };
        if (auto meters = fields.Number(label, effective.meters, Positive, !overrides.attenuationDistance, "Unlimited"))
        {
            fields.Emit(edit(Asset::VolumeDistance{static_cast<float>(*meters)}));
        }
        if (RestoreInherited(label, overrides.attenuationDistance, fields))
        {
            frame.physicalEdits.push_back(edit(std::nullopt));
        }
        if (fields.ResetButton("Set unlimited"))
        {
            frame.physicalEdits.push_back(edit(Asset::VolumeDistance{}));
        }
    }

    /// @brief 按当前实例的有效着色家族列出覆盖模式. 恢复继承会清除该源槽上的模式覆盖.
    /// 模式选项描述编辑请求. 实际参与透明合成的程序和票据由 DrawMaterialDelivery 读取.
    static void DrawAlpha(SurfaceTarget target, const Scene::MaterialOverride &overrides,
                          const Scene::EffectiveMaterial &material, ObjectFields &fields, WorkspaceFrame &frame)
    {
        using enum Asset::ModelAlpha;
        constexpr auto label = "Alpha mode";
        const auto current = material.values.alphaMode;
        BindMaterial(fields, &Material::alphaMode);
        const bool supportsBlend = Renderer::SupportsSortedAlphaBlend(material);
        const auto name = [](Asset::ModelAlpha value)
        {
            return value == Mask ? "MASK" : value == Blend ? "BLEND" : "OPAQUE";
        };
        if (fields.BeginCombo(PanelUi::Field(label).c_str(), name(current)))
        {
            for (const auto choice : {Opaque, Mask, Blend})
            {
                if (choice == Blend && !supportsBlend)
                {
                    continue;
                }
                // BLEND 可能在模式不变时因着色家族改变而暂时不可选.
                const auto eligible = choice == Blend ? Renderer::SupportsSortedAlphaBlend : nullptr;
                if (fields.SelectOption(name(choice), current == choice, eligible) && current != choice)
                {
                    frame.physicalEdits.push_back({MaterialEdit{target,
                        MaterialField<Asset::ModelAlpha>{&Scene::MaterialOverride::alphaMode, choice}}, label});
                }
            }
            ImGui::EndCombo();
        }
        fields.VisitControl();
        if (RestoreInherited(label, overrides.alphaMode, fields))
        {
            frame.physicalEdits.push_back({MaterialEdit{target,
                MaterialField<Asset::ModelAlpha>{&Scene::MaterialOverride::alphaMode, std::nullopt}}, label});
        }
        if (current == Blend || !supportsBlend)
        {
            ImGui::TextWrapped("%s", supportsBlend ?
                "BLEND sorts whole primitives. Intersecting or self-overlapping surfaces may composite incorrectly." :
                "BLEND is unavailable for this extended lighting profile.");
        }
    }

    /// @brief 从当前来源初始化路径草稿. 激活期间 ImGui 保存未确认的输入.
    /// 悬停预览取已应用的来源. 只有确认非空草稿才交给会话校验路径和目标, 此处不启动加载.
    static void DrawEnvironmentSource(const std::filesystem::path *source, Scene::SceneId target,
                                      WorkspaceFrame &frame)
    {
        constexpr std::size_t limit = 2046;
        std::array<char, limit + 5> text{};
        if (source)
        {
            const auto utf8 = source->generic_u8string();
            if (utf8.size() < text.size())
            {
                std::copy(utf8.begin(), utf8.end(), text.begin());
            }
        }
        if (PanelUi::ConfirmLine(PanelUi::Field("Source path", 20.f).c_str(), "Assets/Environments/...exr",
                                 text, frame.physicalInput, false) && text[0] != '\0')
        {
            if (std::char_traits<char>::length(text.data()) > limit)
            {
                frame.physicalInput.error.emplace("Environment path too long. Shorten and confirm it again.");
            }
            else
            {
                frame.physicalSource = PhysicalResourceIntent{target, text.data()};
            }
        }
        if (source && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        {
            const auto path = source->generic_u8string();
            PanelUi::Tooltip(PanelUi::Display(reinterpret_cast<const char *>(path.c_str())));
        }
    }

    /// @brief 选项的数值沿用 glTF sampler 枚举, 展示文字只用于本面板.
    struct SamplerChoice
    {
        std::uint32_t value;
        const char *name;
    };

    static constexpr std::array MinFilters{SamplerChoice{9728, "Nearest"}, SamplerChoice{9729, "Linear"},
        SamplerChoice{9984, "Nearest / nearest mip"}, SamplerChoice{9985, "Linear / nearest mip"},
        SamplerChoice{9986, "Nearest / linear mip"}, SamplerChoice{9987, "Linear / linear mip"}};
    static constexpr std::array WrapModes{SamplerChoice{10497, "Repeat"}, SamplerChoice{33071, "Clamp to edge"},
        SamplerChoice{33648, "Mirrored repeat"}};

    /// @brief sampler 的可选成员继承源设置, 选择表与 Scene 使用相同的 glTF 数值.
    static void DrawSampler(const char *label, TextureTarget target, std::span<const SamplerChoice> choices,
        std::optional<std::uint32_t> Scene::SamplerOverride::*field, std::optional<std::uint32_t> effective,
        std::optional<std::uint32_t> override, ObjectFields &fields, WorkspaceFrame &frame)
    {
        const auto active = std::ranges::find(choices, effective.value_or(0), &SamplerChoice::value);
        BindSampling(fields, target, field);
        if (fields.BeginCombo(PanelUi::Field(label).c_str(), active == choices.end() ? "glTF default" : active->name))
        {
            if (ImGui::Selectable("Inherit sampler field", !override) && override)
            {
                frame.physicalEdits.push_back({TextureEdit{target,
                    SetField<Scene::SamplerOverride, std::optional<std::uint32_t>>{field, std::nullopt}}, label});
            }
            for (const auto &choice : choices)
            {
                if (ImGui::Selectable(choice.name, effective == choice.value) && effective != choice.value)
                {
                    frame.physicalEdits.push_back({TextureEdit{target,
                        SetField<Scene::SamplerOverride, std::optional<std::uint32_t>>{field, choice.value}}, label});
                }
            }
            ImGui::EndCombo();
        }
        fields.VisitControl();
        if (RestoreInherited(label, override, fields))
        {
            frame.physicalEdits.push_back({TextureEdit{target,
                SetField<Scene::SamplerOverride, std::optional<std::uint32_t>>{field, std::nullopt}}, label});
        }
    }

    /// @brief 从有效 UV 变换开始编辑, 确认时只记录所选向量或角度成员.
    template <class T>
    static void DrawTextureValue(const char *label, TextureTarget target, T effective,
        std::optional<T> Scene::TextureOverride::*field, const std::optional<Scene::TextureOverride> &sparse,
        ObjectFields &fields, WorkspaceFrame &frame)
    {
        std::optional<T> next;
        BindSampling(fields, target, field);
        if constexpr (std::is_same_v<T, float>)
        {
            if (auto value = fields.Number(label, effective, {}))
            {
                next = static_cast<float>(*value);
            }
        }
        else
        {
            next = fields.Vector(label, effective, {}, false);
        }
        if (next)
        {
            fields.Emit({TextureEdit{target, SetField<Scene::TextureOverride, std::optional<T>>{field, next}}, label});
        }
        if (RestoreInherited(label, sparse ? (*sparse).*field : std::nullopt, fields))
        {
            frame.physicalEdits.push_back({TextureEdit{target,
                SetField<Scene::TextureOverride, std::optional<T>>{field, std::nullopt}}, label});
        }
    }

    // TreeNode 不继承普通正文的换行. 在固定槽名中按当前字号插入换行, 让同一树项负责整块命中.
    // 两个分支都用原槽名生成 ID. 返回 true 时已进入该槽的子作用域, 由 DrawTexture 配对 TreePop.
    static bool TextureNode(const char *label)
    {
        const float width = ImGui::GetContentRegionAvail().x - ImGui::GetTreeNodeToLabelSpacing();
        if (ImGui::CalcTextSize(label).x <= width)
        {
            return ImGui::TreeNode(label);
        }
        const float size = ImGui::GetFontSize();
        const auto text = std::string_view(label);
        const char *end = label + text.size();
        std::string wrapped;
        for (const char *start = label; start < end;)
        {
            // 给断行器至少一个字号的宽度. 原槽名使用 ASCII, 换行处跳过分隔空格, 不修改源标签.
            const char *next = ImGui::GetFont()->CalcWordWrapPosition(size, start, end, std::max(width, size));
            if (!wrapped.empty())
            {
                wrapped.push_back('\n');
            }
            wrapped.append(start, next);
            start = next;
            while (start < end && *start == ' ')
            {
                ++start;
            }
        }
        return ImGui::TreeNodeEx(label, ImGuiTreeNodeFlags_SpanAvailWidth, "%s", wrapped.c_str());
    }

    // 布局和两轮布局之间的逐笔检查共用入口条件. 恢复已保存覆盖与新增字段的资格可以不同.
    struct SurfaceAccess
    {
        bool mask;
        bool extensions;
        bool editIridescence;
        bool film;
        bool anisotropy;
        bool transmission;
        bool volume;
        bool dispersion;
        std::size_t textureCount; ///< 按 MaterialSlot 顺序列出的候选槽数, 另查受限槽和已有覆盖.

        // 先按 MaterialSlot 顺序划分可新增的槽, 再补回已有覆盖, 让受限组合仍可逐槽清除.
        [[nodiscard]] bool ShowsSlot(std::size_t index, const Scene::PrimitiveOverride *over) const noexcept
        {
            using Slot = Asset::MaterialSlot;
            return (over && over->textures[index]) ||
                (index < textureCount && (index != std::size_t(Slot::Anisotropy) || anisotropy)) ||
                (index == std::size_t(Slot::Transmission) && transmission) ||
                (index == std::size_t(Slot::VolumeThickness) && volume);
        }
    };

    // 源切线属于固定模型版本, 其余依据从本次 Scene 解析值和当前稀疏记录取得.
    static SurfaceAccess AccessFor(const Scene::EffectiveMaterial &effective, const Scene::PrimitiveOverride *over,
                                    bool hasSourceTangent) noexcept
    {
        const auto &value = effective.values;
        static constexpr Material Empty{};
        const auto &sparse = over ? over->material : Empty;
        constexpr auto DirectionSlot = std::size_t(Asset::MaterialSlot::Anisotropy);
        constexpr auto NormalSlot = std::size_t(Asset::MaterialSlot::Normal);
        constexpr auto TransmissionSlot = std::size_t(Asset::MaterialSlot::Transmission);
        // 分组同时考虑层的声明和当前效果. 例如零因子的透射仍可为体积字段提供配方依据.
        const bool hasAnisotropy = value.hasAnisotropyExtension || sparse.anisotropyStrength ||
            sparse.anisotropyRotation || (over && over->textures[DirectionSlot]);
        const bool extensions = !value.unlit && !value.hasSpecularGlossinessExtension;
        const bool editIridescence = extensions && value.alphaMode != Asset::ModelAlpha::Blend;
        const bool editAnisotropy = extensions && (hasAnisotropy || (editIridescence && !effective.clearcoat &&
            !effective.sheen && !effective.iridescence && (hasSourceTangent || effective.textures[NormalSlot])));
        const bool hasTransmission = value.hasTransmissionExtension || sparse.transmissionFactor ||
            (over && over->textures[TransmissionSlot]);
        const bool editTransmission = extensions && (hasTransmission || (editIridescence &&
            value.clearcoatFactor == 0 && !effective.sheen && !effective.anisotropy && !effective.iridescence));
        const bool editVolume = extensions && (hasTransmission || value.hasVolumeExtension || effective.volumeRecipe);
        const bool hasFilm = value.hasIridescenceExtension || sparse.iridescenceFactor || sparse.iridescenceIor ||
            sparse.iridescenceThicknessMinimum || sparse.iridescenceThicknessMaximum ||
            (over && (over->textures[std::size_t(Asset::MaterialSlot::Iridescence)] ||
                      over->textures[std::size_t(Asset::MaterialSlot::IridescenceThickness)]));
        const bool film = editIridescence || hasFilm;
        // 薄膜覆盖即使暂时不生效也要能恢复. 透射和体积槽由 ShowsSlot 分别检查配方.
        const auto textures = value.unlit ? 1 : value.hasSpecularGlossinessExtension ?
            static_cast<std::size_t>(Asset::MaterialSlot::Clearcoat) : film ? TransmissionSlot : DirectionSlot;
        return {value.alphaMode == Asset::ModelAlpha::Mask, extensions, editIridescence, film, editAnisotropy,
                editTransmission, editVolume, editVolume && effective.volumeRecipe, textures};
    }

    /// @brief 只有源 Primitive 的实际 UV 可供选择. 继承图像也能保留自己的 sampler 和变换覆盖.
    static void DrawTexture(TextureTarget target, const Asset::ModelPrimitive &primitive,
        const std::optional<Scene::EffectiveTexture> &effective, const std::optional<Scene::TextureOverride> &sparse,
        ObjectFields &fields, const PhysicalResourceStatus &resource, WorkspaceFrame &frame,
        std::optional<std::uint32_t> initialUv, const char *rejection)
    {
        const auto index = static_cast<std::size_t>(target.slot);
        const auto *source = sparse && sparse->image ? &sparse->image->source : nullptr;
        // 折叠时标题仍能接收拖放. 展开后的路径入口和选择器沿用同一初建 UV.
        const bool expanded = TextureNode(TextureNames[index]);
        if (frame.use)
        {
            const auto uv = effective ? effective->slot.texCoord : initialUv.value_or(0);
            const auto hint = std::string(TextureNames[index]) + " / UV" + std::to_string(uv);
            frame.use->Field(frame, target, initialUv, hint.c_str(), rejection, expanded, source,
                source ? sparse->image->asset : Asset::AssetId{}, source ? sparse->image->revision : Asset::ContentRevision{});
        }
        if (!expanded)
        {
            return;
        }
        // 槽可接受新图像时可能尚无有效图像. 采样操作还要求图像在此期间始终可用, 包括继承图像.
        const auto slotAvailable = [index, tangent = primitive.hasSourceTangent](
            const Scene::EffectiveMaterial &material, const Scene::PrimitiveOverride *over)
        {
            return AccessFor(material, over, tangent).ShowsSlot(index, over);
        };
        fields.RequireSurface(slotAvailable);
        // 路径框只承载外部图像. 继承模型图像时仍可从有效槽读到采样器及 UV 变换.
        const bool pending = resource.phase == PhysicalResourcePhase::Pending &&
            resource.target == PhysicalResourceTarget{target};
        ImGui::TextDisabled("%s", source ? "Project image" : effective ? "Inherited" : "No image");
        if (!rejection && (primitive.hasUv[0] || primitive.hasUv[1]))
        {
            fields.Source(target, source, initialUv, resource);
        }
        // 尚未写入覆盖也可以重置同槽请求. 路径回执变化时保留按钮位置, 采样参数仅由用户展开.
        // 整槽重置还会清除采样覆盖, 因此这里要重新绑定整个槽, 不能沿用路径框的图像身份.
        fields.Bind([index](const Scene::EntityRecord &, const Scene::PrimitiveOverride *record)
        {
            return record ? record->textures[index] : std::nullopt;
        });
        ImGui::BeginDisabled(!sparse && !pending);
        if (fields.ResetButton("Reset texture slot", pending ? resource.operation : 0, target.slot))
        {
            frame.physicalEdits.push_back({TextureEdit{target, std::monostate{}}, TextureNames[index]});
        }
        ImGui::EndDisabled();
        ImGui::BeginDisabled(!effective);
        const bool sampling = TextureNode("Sampling & UV");
        ImGui::EndDisabled();
        if (sampling && effective)
        {
            fields.RequireSurface([slotAvailable, index](const Scene::EffectiveMaterial &material,
                                                        const Scene::PrimitiveOverride *over)
            {
                return material.textures[index].has_value() && slotAvailable(material, over);
            });
            const auto &slot = effective->slot;
            BindSampling(fields, target, &Scene::TextureOverride::texCoord);
            if (fields.BeginCombo(PanelUi::Field("UV set").c_str(), slot.texCoord == 0 ? "UV0" : "UV1"))
            {
                for (std::uint32_t i = 0; i < primitive.hasUv.size(); ++i)
                {
                    if (primitive.hasUv[i] && ImGui::Selectable(i == 0 ? "UV0" : "UV1", slot.texCoord == i) &&
                        slot.texCoord != i)
                    {
                        frame.physicalEdits.push_back({TextureEdit{target,
                            SetField<Scene::TextureOverride, std::optional<std::uint32_t>>{
                                &Scene::TextureOverride::texCoord, i}}, "UV set"});
                    }
                }
                ImGui::EndCombo();
            }
            fields.VisitControl();
            if (RestoreInherited("UV set", sparse ? sparse->texCoord : std::nullopt, fields))
            {
                frame.physicalEdits.push_back({TextureEdit{target,
                    SetField<Scene::TextureOverride, std::optional<std::uint32_t>>{
                        &Scene::TextureOverride::texCoord, std::nullopt}}, "UV set"});
            }
            const auto sampler = sparse ? sparse->sampler : Scene::SamplerOverride{};
            const auto &active = effective->sampler;
            DrawSampler("Min filter", target, MinFilters, &Scene::SamplerOverride::minFilter,
                        active.minFilter, sampler.minFilter, fields, frame);
            DrawSampler("Mag filter", target, std::span(MinFilters).first(2), &Scene::SamplerOverride::magFilter,
                        active.magFilter, sampler.magFilter, fields, frame);
            DrawSampler("Wrap S", target, WrapModes, &Scene::SamplerOverride::wrapS,
                        active.wrapS, sampler.wrapS, fields, frame);
            DrawSampler("Wrap T", target, WrapModes, &Scene::SamplerOverride::wrapT,
                        active.wrapT, sampler.wrapT, fields, frame);
            DrawTextureValue("UV offset", target, slot.offset, &Scene::TextureOverride::offset, sparse, fields, frame);
            DrawTextureValue("UV scale", target, slot.scale, &Scene::TextureOverride::scale, sparse, fields, frame);
            DrawTextureValue("UV rotation (rad)", target, slot.rotationRadians,
                             &Scene::TextureOverride::rotationRadians, sparse, fields, frame);
        }
        if (sampling)
        {
            ImGui::TreePop();
        }
        ImGui::TreePop();
    }

    /// @brief 读取固定源材质的 CPU 事实. 实例后来启用的同名层不覆盖导入时的降级.
    static void DrawSourceExtensions(const Asset::ModelRecord &model, std::uint32_t materialIndex)
    {
        using Support = Asset::SourceExtensionSupport;
        const auto &material = model.materials[materialIndex];
        const auto extensions = Asset::SourceExtensions(model, materialIndex);
        for (std::size_t i = 0; i < extensions.size(); ++i)
        {
            const auto support = extensions[i];
            if (support == Support::Absent)
            {
                continue;
            }
            const auto name = Asset::ModelExtensionNames[i];
            const bool legacy = i == std::size_t(Asset::ModelExtension::SpecularGlossiness);
            const char *status = legacy ? "Optional source profile omitted (using core glTF inputs)" :
                support == Support::Validated ? "CPU validated" :
                (support == Support::Inactive ? "No active source effect" : "Optional source layer omitted");
            ImGui::TextWrapped("%.*s - %s", static_cast<int>(name.size()), name.data(), status);
        }
        using Fallback = Asset::AnisotropySourceFallback;
        if (material.anisotropySourceFallback != Fallback::None)
        {
            const char *layer = material.anisotropySourceFallback == Fallback::Clearcoat ? "clearcoat" : "active sheen";
            ImGui::TextWrapped("Source anisotropy omitted because this material combines it with %s.", layer);
        }
        if (const auto *reason = Asset::IridescenceConflictReason(material.iridescenceSourceFallback))
        {
            ImGui::TextWrapped("Source iridescence omitted. %s.", reason);
        }
        if (const auto *reason = Asset::TransmissionConflictReason(material.transmissionSourceFallback))
        {
            ImGui::TextWrapped("Source transmission omitted. %s.", reason);
        }
        if (material.volumeSourceOmitted)
        {
            ImGui::TextWrapped("Source volume omitted. %s.", Asset::VolumeDependencyReason);
        }
        if (material.dispersionSourceOmitted)
        {
            ImGui::TextWrapped("Source dispersion omitted. %s.", Asset::DispersionDependencyReason);
        }
    }

    /// @brief 同时展示已接受的视口输出, 当前 View 的准备状态和选中目标的正常颜色回执.
    void DrawMaterialDelivery(const Scene::Scene &scene, const Renderer::View &view,
                                     const Renderer::RenderedMaterialTarget &target)
    {
        static constexpr std::array Profiles{"core", "IOR/specular", "clearcoat", "sheen", "sheen + clearcoat",
            "anisotropy", "iridescence", "iridescence + clearcoat", "thin transmission", "volume transmission"};
        static constexpr std::array Paths{"Forward", "Forward+", "Deferred"};
        const auto preview = view.Preview();
        const bool litPreview = Renderer::IsLitPreview(preview);
        const auto *current = view.AcceptedScenePreview();
        const auto last = view.LastLayerColor(target);
        const bool sameScene = current && current->scene == scene.Id();
        const bool matchesRequest = view.CurrentScenePreview(scene) != nullptr;
        const bool displaysShadow = sameScene && (current->directionalCascades || current->localShadow);
        const bool displaysDiagnostic = sameScene && (displaysShadow || !Renderer::IsLitPreview(current->mode));
        // 回退路径也能为当前文档代提交正常颜色. 查询目标参绘结果时使用回执中的路径和票据.
        const bool matchesColorPlan = matchesRequest && litPreview && !displaysShadow;
        const bool requestsShadow = !std::holds_alternative<std::monostate>(view.RequestedShadowDiagnostic());
        // 只显示本轮普通受光实际报告的状态. 已接受的诊断及历史颜色有各自的票据.
        const auto status = view.OpaqueSettings(scene.Id());
        if (view.HasAcceptedTestPattern())
        {
            ImGui::TextUnformatted("Accepted viewport output - test pattern");
        }
        else if (displaysDiagnostic)
        {
            ImGui::TextWrapped("Accepted viewport preview - %s (frame %llu)", ScenePreviewName(*current),
                               static_cast<unsigned long long>(current->submission));
            ImGui::TextUnformatted(last ? "Regular material color is reported from the last lighting frame." :
                                           "No accepted normal lighting color for this primitive.");
        }

        // 阴影诊断不可用时, Runtime 仍可准备常规受光. 两条状态分别读取各自的事实.
        if (requestsShadow && !(matchesRequest && displaysShadow))
        {
            ImGui::TextUnformatted(view.RequestedShadows().enabled ? "Waiting for the requested shadow diagnostic." :
                                   "Shadow diagnostic unavailable - shadows are disabled.");
        }
        if (status.HasPreparationIssue())
        {
            ImGui::TextWrapped("View color preparation (%s) - %s", Paths[std::size_t(status.requested)],
                               ViewStatus(status.reason));
            if (status.detail)
            {
                ImGui::TextWrapped("View detail - %s", status.detail->View().data());
            }
        }
        else if (litPreview && !requestsShadow && (!matchesColorPlan || current->opaquePath != status.requested))
        {
            const auto reason = view.Settings().reason;
            if (reason == Renderer::ViewSettingReason::None)
            {
                ImGui::TextUnformatted("Waiting for a matching normal color frame.");
            }
            else
            {
                ImGui::TextWrapped("View color preparation - %s", ViewStatus(reason));
            }
        }

        // 跳过项属于实际接受的颜色计划. 路径请求的失败不改变它的目标, 路径或票据归属.
        if (matchesColorPlan && (!last || last->submission != current->submission))
        {
            ImGui::TextWrapped("This primitive did not participate in the accepted color plan. %s, frame %llu.",
                               Paths[std::size_t(current->opaquePath)],
                               static_cast<unsigned long long>(current->submission));
            // 按实例和源槽查这次正常受光记录. 视口图例的对象计数没有足够信息确认某个材质角色.
            if (const auto reason = current->layerColors.SkipReason(target))
            {
                using enum Renderer::MaterialDrawSkipReason;
                switch (*reason)
                {
                case UnsupportedBlend: ImGui::TextUnformatted("BLEND with an extended lighting profile is unsupported"); break;
                case ShadowBlend: ImGui::TextUnformatted("Shadow diagnostics omit BLEND surfaces"); break;
                case ObjectTransform: ImGui::TextUnformatted("Object transform is unsupported"); break;
                case TangentFrame: ImGui::TextUnformatted("Required tangent frame is unavailable"); break;
                case RequiresPhysicalRefraction:
                    ImGui::TextUnformatted("Transmission requires a normal Physical Lighting view");
                    break;
                }
            }
        }
        if (last)
        {
            const auto *profile = last->unlit ? "Unlit base" : Profiles[std::size_t(last->profile)];
            ImGui::Text("Last %s%s color: %.12s (frame %llu)", profile,
                        last->sortedAlphaBlend ? " / Sorted Alpha Blend" : "", last->program.data(),
                        static_cast<unsigned long long>(last->submission));
            ImGui::Text("%s / Shader generation %llu%s", Paths[std::size_t(last->path)],
                        static_cast<unsigned long long>(last->shaderGeneration),
                        last->iorSpecularBase && last->profile != Renderer::MaterialColorProfile::IorSpecular ?
                            " / IOR/specular base" : "");
            if (last->volumeFallback == Renderer::VolumeFallback::Shear)
            {
                ImGui::TextUnformatted("Volume fell back to thin transmission because the world transform has shear.");
            }
            if (last->volumeFallback == Renderer::VolumeFallback::PathRange)
            {
                ImGui::TextUnformatted("Volume fell back to thin transmission because the world path is out of range.");
            }
            if (last->dispersionQuality)
            {
                const bool currentDispersion = matchesColorPlan && last->submission == current->submission;
                ImGui::Text("%s dispersion - %s", currentDispersion ? "Effective" : "Last accepted",
                    *last->dispersionQuality == Renderer::DispersionQuality::Rgb ? "RGB" : "Single IOR");
            }
        }
    }

    // Unlit 文件仍可保留核心受光参数. 只展示实际存在的覆盖, 允许单项恢复, 不提供新增入口.
    static void DrawInactiveLighting(SurfaceTarget target, const Material &sparse, ObjectFields &fields,
                                     WorkspaceFrame &frame)
    {
        // 仅在出现第一项时显示分组. 显式零同样有重置资格, 清空最后一项后分组随之消失.
        bool first = true;
        const auto show = [&]<class T>(const char *label, std::optional<T> Material::*member)
        {
            const auto &value = sparse.*member;
            if (!value)
            {
                return;
            }
            if (first)
            {
                ImGui::TextWrapped("Saved overrides - inactive on Unlit");
                first = false;
            }
            if constexpr (std::is_same_v<T, float>)
            {
                ImGui::TextWrapped("%s  %.6g", label, *value);
            }
            else
            {
                ImGui::TextWrapped("%s  %.6g, %.6g, %.6g", label, (*value)[0], (*value)[1], (*value)[2]);
            }
            BindMaterial(fields, member);
            if (RestoreInherited(label, value, fields))
            {
                frame.physicalEdits.push_back({MaterialEdit{target, MaterialField<T>{member, std::nullopt}}, label});
            }
        };
        show("Roughness", &Material::roughness);
        show("Metallic", &Material::metallic);
        show("Normal scale", &Material::normalScale);
        show("Occlusion strength", &Material::occlusionStrength);
        show("Emission (linear RGB)", &Material::emissive);
        show("Emissive strength", &Material::emissiveStrength);
    }

    // 只展开当前实例选定的源 Primitive. 稀疏字段, 有效配方与实际受光回执分别取自记录, Scene 和 View.
    static void DrawSurface(const Scene::Scene &scene, SurfaceTarget target, const Scene::EntityRecord &record,
                            const Asset::ModelPrimitive &primitive, const Asset::ModelRecord &model,
                            ObjectFields &fields, const PhysicalResourceStatus &resource,
                            WorkspaceFrame &frame, const Renderer::View *view)
    {
        const auto effective = scene.Material(target.entity, target.primitive);
        if (!effective)
        {
            return;
        }
        const auto *over = FindSurfaceOverride(record, target.primitive);
        const auto &value = effective->values;
        const auto sparse = over ? over->material : Scene::MaterialOverride{};
        const auto access = AccessFor(*effective, over, primitive.hasSourceTangent);
        // 只绑定本组依赖的条件. 同一材质上其它组的变化不应夺走仍有资格的输入.
        const auto require = [&](bool SurfaceAccess::*member, bool expected = true)
        {
            fields.RequireSurface([member, expected, tangent = primitive.hasSourceTangent](
                const Scene::EffectiveMaterial &material, const Scene::PrimitiveOverride *current)
            {
                return (AccessFor(material, current, tangent).*member) == expected;
            });
        };
        fields.RequireSurface();
        const auto field = [&](const char *label, auto member, auto current, bool pin = false)
        {
            DrawMaterialField(label, target, member, sparse, current, fields, frame, pin);
        };
        PanelUi::Section(value.unlit ? "Unlit / base color only" : "Material");
        if (!value.unlit)
        {
            field("Roughness", &Material::roughness, value.roughness);
            field("Metallic", &Material::metallic, value.metallic);
        }
        field("Base color (linear RGBA)", &Material::baseColor, value.baseColor);
        if (ImGui::CollapsingHeader("Surface & coverage"))
        {
            DrawAlpha(target, sparse, *effective, fields, frame);
            // 阈值覆盖可跨模式保留. MASK 下可编辑, 其它模式仅提供清除已有覆盖的入口.
            // 两种入口互斥, 都要记住激活时所在的分支. 切走再恢复不能延续原来的输入.
            require(&SurfaceAccess::mask, access.mask);
            BindMaterial(fields, &Material::alphaCutoff);
            if (access.mask)
            {
                field("Alpha cutoff", &Material::alphaCutoff, value.alphaCutoff);
            }
            else if (sparse.alphaCutoff && fields.ResetButton("Reset unused MASK cutoff"))
            {
                frame.physicalEdits.push_back({MaterialEdit{target,
                    MaterialField<float>{&Material::alphaCutoff, std::nullopt}}, "Alpha cutoff"});
            }
            // 双面及后续常用字段与覆盖模式无关, 从这里解除阈值的模式条件.
            fields.RequireSurface();
            field("Double sided", &Material::doubleSided, value.doubleSided);
            if (!value.unlit)
            {
                field("Normal scale", &Material::normalScale, value.normalScale);
                field("Occlusion strength", &Material::occlusionStrength, value.occlusionStrength);
                field("Emission (linear RGB)", &Material::emissive, value.emissive);
                field("Emissive strength", &Material::emissiveStrength, value.emissiveStrength);
            }
            else
            {
                DrawInactiveLighting(target, sparse, fields, frame);
            }
        }
        if (!value.unlit && ImGui::CollapsingHeader("IOR & specular"))
        {
            if (value.ior == 0)
            {
                ImGui::TextDisabled("IOR 0 (inherited compatibility mode)");
            }
            else
            {
                field("Index of refraction", &Material::ior, value.ior);
            }
            field("Specular factor", &Material::specularFactor, value.specularFactor);
            field("Specular color (linear RGB)", &Material::specularColorFactor, value.specularColorFactor);
        }
        if (access.extensions && ImGui::CollapsingHeader("Coating & fabric"))
        {
            field("Clearcoat factor", &Material::clearcoatFactor, value.clearcoatFactor);
            field("Clearcoat roughness", &Material::clearcoatRoughnessFactor, value.clearcoatRoughnessFactor);
            field("Clearcoat normal scale", &Material::clearcoatNormalScale, value.clearcoatNormalScale);
            field("Sheen color (linear RGB)", &Material::sheenColorFactor, value.sheenColorFactor);
            field("Sheen roughness", &Material::sheenRoughnessFactor, value.sheenRoughnessFactor);
            if (access.anisotropy)
            {
                require(&SurfaceAccess::anisotropy);
                field("Anisotropy strength", &Material::anisotropyStrength, value.anisotropyStrength);
                field("Anisotropy rotation (rad)", &Material::anisotropyRotation, value.anisotropyRotation);
            }
            else
            {
                ImGui::TextDisabled("Anisotropy needs compatible layers and a tangent frame.");
            }
        }
        if (access.extensions && !access.editIridescence)
        {
            ImGui::TextDisabled("BLEND limits iridescence, anisotropy and transmission.");
        }
        else if (access.editIridescence && !access.transmission)
        {
            ImGui::TextDisabled("Transmission conflicts with active surface layers.");
        }
        if (access.film && ImGui::CollapsingHeader("Iridescence"))
        {
            require(&SurfaceAccess::film);
            field("Iridescence factor", &Material::iridescenceFactor, value.iridescenceFactor, true);
            field("Film index of refraction", &Material::iridescenceIor, value.iridescenceIor, true);
            field("Film minimum thickness (nm)", &Material::iridescenceThicknessMinimum,
                  value.iridescenceThicknessMinimum, true);
            field("Film maximum thickness (nm)", &Material::iridescenceThicknessMaximum,
                  value.iridescenceThicknessMaximum, true);
        }
        if ((access.transmission || access.volume) && ImGui::CollapsingHeader("Transmission & volume"))
        {
            if (access.transmission)
            {
                require(&SurfaceAccess::transmission);
                field("Transmission factor", &Material::transmissionFactor, value.transmissionFactor, true);
            }
            if (access.volume)
            {
                require(&SurfaceAccess::volume);
                field("Thickness (mesh space)", &Material::thicknessFactor, value.thicknessFactor, true);
                field("Attenuation color (linear RGB)", &Material::attenuationColor, value.attenuationColor, true);
                DrawAttenuationDistance(target, sparse, value.attenuationDistance, fields, frame);
                if (access.dispersion)
                {
                    require(&SurfaceAccess::dispersion);
                    field("Dispersion (20/Abbe)", &Material::dispersion, value.dispersion, true);
                }
                ImGui::TextWrapped("Volume approximates the world path through a closed mesh. "
                                   "Nonuniform scale uses an approximation.");
                if (!effective->volume)
                {
                    ImGui::TextUnformatted("This material has no active volume.");
                }
            }
        }
        if (ImGui::CollapsingHeader("Texture slots"))
        {
            for (std::size_t i = 0; i < Scene::MaterialSlotCount; ++i)
            {
                const auto &slot = over ? over->textures[i] : std::nullopt;
                if (access.ShowsSlot(i, over))
                {
                    const auto channel = static_cast<Asset::MaterialSlot>(i);
                    // 与手输和拖放提交共用配方判定. 布局只检查槽与声明, 不在每帧生成切线.
                    const auto uv = !effective->textures[i] && !primitive.hasUv[0] ?
                        std::optional<std::uint32_t>(1) : std::nullopt;
                    const auto error = Scene::TextureAssignmentError(model, primitive, over, channel, uv, false);
                    const auto *reason = !access.ShowsSlot(i, nullptr) ? "This combination only supports reset." :
                        error ? error->View().data() : nullptr;
                    DrawTexture({target, channel}, primitive, effective->textures[i], slot, fields, resource,
                                frame, uv, reason);
                }
            }
        }
        DrawSourceExtensions(model, primitive.material);
        ImGui::Text("Requested material: %s%s%s%s%s%s",
            value.unlit ? "Unlit base" : (effective->iorSpecular ? "IOR/specular base" : "Metallic-roughness base"),
            effective->sheen ? " + sheen" : "", effective->anisotropy ? " + anisotropy" : "",
            effective->iridescence ? " + iridescence" : "", effective->clearcoat ? " + clearcoat" : "",
            effective->volume ? " + volume transmission" : effective->transmission ? " + thin transmission" : "");
        if (effective->transmission)
        {
            ImGui::TextWrapped("Transmission samples the opaque scene and sky. The lighting environment fills "
                               "missing screen coverage. Overlapping layers share one background.");
            if (view && view->Preview() != Renderer::PreviewMode::PhysicalLighting)
            {
                ImGui::TextUnformatted("Transmission requires Physical Lighting.");
            }
        }
        if (view)
        {
            PanelUi::Report report("MaterialDelivery", 3);
            DrawMaterialDelivery(scene, *view, {target.entity, target.model, target.revision, target.primitive});
        }
    }

    // 方向灯用 lux, 点光和聚光用 cd. 颜色独立于强度, 锥角由度转为弧度后交 Scene 核对内外关系.
    static void DrawLight(Scene::EntityHandle target, const Scene::Light &light, ObjectFields &fields,
                          WorkspaceFrame &frame)
    {
        using Kind = Asset::ModelLightKind;
        const bool directional = light.type == Kind::Directional;
        const bool spot = light.type == Kind::Spot;
        PanelUi::Section(directional ? "Directional light" : spot ? "Spot light" : "Point light");
        constexpr auto max = std::numeric_limits<double>::max();
        const auto number = [&](const char *label, double Scene::Light::*field, double scale)
        {
            const bool cone = scale != 1.;
            BindLight(fields, light, field);
            const NumericDomain domain{cone ? .25 : .5, 0., cone ? 90. : max, false};
            if (const auto next = fields.Number(label, light.*field * scale, domain))
            {
                const double stored = *next / scale;
                // 内锥允许主动设为零. 非零度数在换算为弧度时丢失则必须留在原框纠正.
                if (*next != 0. && stored == 0.)
                {
                    fields.Reject(Core::BoundedText("Angle is too small to store in radians."));
                    return;
                }
                fields.Emit({LightEdit{target, SetField{field, stored}}, label});
            }
        };
        number(directional ? "Intensity (lux)" : "Intensity (cd)", &Scene::Light::intensity, 1.);
        constexpr auto color = "Light color (linear RGB)";
        BindLight(fields, light, &Scene::Light::color);
        DrawColor(fields, color, light.color, Unit, false, [&](auto next)
        {
            return PhysicalEdit{LightEdit{target, SetField{&Scene::Light::color, next}}, color};
        });
        if (!directional)
        {
            constexpr auto label = "Range (m)";
            BindLight(fields, light, &Scene::Light::range);
            if (auto value = fields.Number(label, light.range, {.02, 0., max, false}, false, "Unbounded"))
            {
                fields.Emit({LightEdit{target, SetField{&Scene::Light::range, value}}, label});
            }
            if (light.range && fields.ResetButton("Use unbounded range"))
            {
                frame.physicalEdits.push_back({LightEdit{target,
                    SetField{&Scene::Light::range, std::optional<double>{}}}, label});
            }
            if (spot)
            {
                number("Inner cone (deg)", &Scene::Light::innerConeAngle, DegreesPerRadian);
                number("Outer cone (deg)", &Scene::Light::outerConeAngle, DegreesPerRadian);
            }
        }
    }

    /// @brief 环境与所选实体独立. 角度转为环境到世界的单位旋转, 灯光与天空单独提交.
    static void DrawEnvironment(const Scene::Scene &scene, const WorldInput &input, WorkspaceFrame &frame)
    {
        PanelUi::Section("Scene environment");
        const auto &current = scene.Environment();
        // 先提交固定投放区. 后面的用途和旋转控件只在已有环境时出现.
        ImGui::TextWrapped("Drop EXR here / Sky and lighting");
        if (frame.use)
        {
            frame.use->Field(frame, scene.Id(), {}, "World / EXR environment", nullptr, true,
                current ? &current->source->source : nullptr, current ? current->source->asset : Asset::AssetId{},
                current ? current->source->revision : Asset::ContentRevision{});
        }
        // 来源框始终属于 Scene. 上一请求成功安装时, 不能丢掉正在输入的下一条路径及选区.
        DrawEnvironmentSource(current ? &current->source->source : nullptr, scene.Id(), frame);
        if (!current)
        {
            ImGui::TextDisabled("No environment configured");
            return;
        }
        // 这里按已安装的资产代和内容版本划分控件作用域. 尚在加载的候选不替换当前读数.
        ImGui::PushID(static_cast<int>(input.source));
        if (ImGui::SmallButton("Remove environment"))
        {
            frame.physicalEdits.push_back({EnvironmentEdit{scene.Id(), std::monostate{}}, "Environment"});
        }
        // 尺寸和单位白来自已接受的 EXR 版本. 候选文件路径在独立的来源状态区展示.
        const auto &image = current->source->image;
        if (const auto white = image.whiteLuminance)
        {
            ImGui::Text("EXR %ux%u, source white %.6g cd/m2", image.width, image.height, static_cast<double>(*white));
        }
        else
        {
            ImGui::Text("EXR %ux%u, relative radiance", image.width, image.height);
        }
        using Settings = Scene::EnvironmentSettings;
        const auto &settings = current->settings;
        const auto &q = settings.rotation;
        const auto euler = glm::degrees(glm::eulerAngles(glm::dquat(q[3], q[0], q[1], q[2])));
        const std::array previous{euler.x, euler.y, euler.z};
        constexpr std::array labels{"Rotation X (deg)", "Rotation Y (deg)", "Rotation Z (deg)"};
        for (std::size_t axis = 0; axis < labels.size(); ++axis)
        {
            const auto next = ConfirmNumber<double>(labels[axis], previous[axis], frame.physicalInput);
            if (next && *next != previous[axis])
            {
                auto angles = previous;
                angles[axis] = *next;
                const glm::dquat rotation(glm::radians(glm::dvec3(angles[0], angles[1], angles[2])));
                frame.physicalEdits.push_back({EnvironmentEdit{scene.Id(), SetField{&Settings::rotation,
                    std::array{rotation.x, rotation.y, rotation.z, rotation.w}}}, "Environment rotation"});
            }
        }
        const auto intensity = ConfirmNumber<double>("Intensity (x)", settings.intensity, frame.physicalInput);
        if (intensity && *intensity != settings.intensity)
        {
            frame.physicalEdits.push_back({EnvironmentEdit{scene.Id(), SetField{&Settings::intensity, *intensity}},
                                           "Environment intensity"});
        }
        // 不能以取消最后一个用途来隐式卸载来源. 整体移除有独立可重放的动作.
        const auto role = [&](const char *label, bool Settings::*field, bool other)
        {
            bool value = settings.*field;
            ImGui::BeginDisabled(!other);
            if (ImGui::Checkbox(label, &value) && other)
            {
                frame.physicalEdits.push_back({EnvironmentEdit{scene.Id(), SetField{field, value}}, label});
            }
            ImGui::EndDisabled();
        };
        ImGui::PushID(static_cast<int>(input.roles));
        role("Indirect lighting", &Settings::lighting, settings.sky);
        role("Sky background", &Settings::sky, settings.lighting);
        ImGui::PopID();
        ImGui::PopID();
        if (!settings.lighting || !settings.sky)
        {
            ImGui::TextWrapped("Keep one use enabled or choose Remove environment.");
        }
    }

    /// @brief 介质独立于环境贴图. 完整确认字段草稿后按原始单位提交, RGB 每次提交完整颜色.
    static void DrawHeightFogMedium(const Scene::Scene &scene, WorkspaceFrame &frame)
    {
        using Medium = Scene::HeightFogMedium;
        PanelUi::Section("Height fog medium");
        const auto &current = scene.HeightFog();
        if (!current)
        {
            if (ImGui::SmallButton("Add height fog medium"))
            {
                frame.physicalEdits.push_back({HeightFogEdit{scene.Id(), std::optional{Medium{}}}, "Height fog"});
            }
            return;
        }
        if (ImGui::SmallButton("Remove height fog medium"))
        {
            frame.physicalEdits.push_back({HeightFogEdit{scene.Id(), std::optional<Medium>{}}, "Height fog"});
            return;
        }
        const auto draw = [&](const char *label, double Medium::*field)
        {
            const auto previous = (*current).*field;
            if (const auto value = ConfirmNumber<double>(label, previous, frame.physicalInput);
                value && *value != previous)
            {
                frame.physicalEdits.push_back({HeightFogEdit{scene.Id(), SetField{field, *value}}, label});
            }
        };
        draw("Base height (m)", &Medium::baseHeightMeters);
        draw("Base extinction (1/m)", &Medium::densityPerMeter);
        draw("Height falloff (1/m)", &Medium::heightFalloffPerMeter);
        draw("Maximum fog distance (m)", &Medium::maxDistanceMeters);
        constexpr std::array channels{"Scatter R", "Scatter G", "Scatter B"};
        ImGui::TextUnformatted("Relative scatter radiance (linear Rec.709 RGB)");
        for (std::size_t channel = 0; channel < channels.size(); ++channel)
        {
            const auto previous = current->scatterRadiance[channel];
            const auto label = channels[channel];
            if (const auto value = ConfirmNumber<double>(label, previous, frame.physicalInput);
                value && *value != previous)
            {
                auto scatter = current->scatterRadiance;
                scatter[channel] = *value;
                frame.physicalEdits.push_back({HeightFogEdit{scene.Id(), SetField{&Medium::scatterRadiance, scatter}},
                                               label});
            }
        }
    }

    // 分开显示仍在结算的操作和被拒的新尝试. 跨页时拒因跟随其目标, 不借用旧请求的取消按钮.
    static void DrawSourceRejection(const Scene::Scene &scene, const SourceRejection &attempt)
    {
        PanelUi::Report report("Rejected source", 3);
        if (const auto *texture = std::get_if<TextureTarget>(&attempt.target))
        {
            const auto entity = scene.Get(texture->surface.entity);
            ImGui::TextWrapped("Rejected: %s / Primitive %u / %s",
                entity ? entity->record.id.c_str() : "Retired entity", texture->surface.primitive,
                TextureNames[static_cast<std::size_t>(texture->slot)]);
        }
        else
        {
            ImGui::TextUnformatted("Rejected: World environment");
        }
        ImGui::TextWrapped("%s", PanelUi::Display(attempt.path.View()).c_str());
        PanelUi::Issue(attempt.reason.View());
    }

    /// @brief 请求状态属于当前会话, 即使用户已经查看其它实体也标出它的原目标.
    static void DrawResourceStatus(const Scene::Scene &scene, const PhysicalResourceStatus &resource,
                                   WorkspaceFrame &frame)
    {
        using enum PhysicalResourcePhase;
        const char *phase = nullptr;
        switch (resource.phase)
        {
        case Idle: phase = "No source edit"; break;
        case Pending: phase = "Pending CPU asset"; break;
        case Applied: phase = "CPU asset applied to Scene"; break;
        case Inactive: phase = "Previous source edit (inactive)"; break;
        case Failed: phase = "Failed"; break;
        case Cancelled: phase = "Cancelled"; break;
        }
        {
            PanelUi::Report report("Source", 2);
            ImGui::TextWrapped("%s - %s", phase, resource.path.View().data());
            if (const auto *texture = std::get_if<TextureTarget>(&resource.target))
            {
                const auto entity = scene.Get(texture->surface.entity);
                ImGui::TextWrapped("%s / Primitive %u / %s", entity ? entity->record.id.c_str() : "Retired entity",
                                   texture->surface.primitive, TextureNames[static_cast<std::size_t>(texture->slot)]);
            }
            if (resource.phase == Failed)
            {
                PanelUi::Issue(resource.reason.View());
            }
        }
        // 取消入口始终占位, 仅在来源请求仍待应用时向会话交出取消意图.
        PushIdentity(resource.operation);
        ImGui::BeginDisabled(resource.phase != Pending);
        if (ImGui::SmallButton("Cancel source edit"))
        {
            frame.cancelPhysicalSource = resource.operation;
        }
        ImGui::EndDisabled();
        PopIdentity();
    }

    // 只比较已安装的目标. 移除后即使撤销到相同版本, 旧按下和输入仍属于移除前的控件.
    void WorldInput::Observe(const Scene::Scene &scene) noexcept
    {
        const auto &current = scene.Environment();
        const auto asset = current ? current->source->asset : Asset::AssetId{};
        const auto revision = current ? current->source->revision : Asset::ContentRevision{};
        if (m_Asset != asset || m_Revision != revision)
        {
            ++source;
            m_Asset = asset;
            m_Revision = revision;
        }
        // 最后一个用途变为只读时只取消用途按钮. 同源的旋转和倍率仍然可编辑.
        const bool lighting = current && current->settings.lighting;
        const bool sky = current && current->settings.sky;
        if (m_Lighting != lighting || m_Sky != sky)
        {
            ++roles;
            m_Lighting = lighting;
            m_Sky = sky;
        }
        if (m_Medium != scene.HeightFog().has_value())
        {
            ++medium;
            m_Medium = scene.HeightFog().has_value();
        }
    }

    // 环境和贴图共用一份来源状态, 按目标类型分别展示. 切页不改变已确认请求的投递目标.
    void DrawWorld(const Scene::Scene &scene, const PhysicalResourceStatus &resource,
                   const WorldInput &input, bool medium, bool allowEdits, WorkspaceFrame &frame)
    {
        ImGui::BeginDisabled(!allowEdits);
        if (medium)
        {
            ImGui::PushID(static_cast<int>(input.medium));
            DrawHeightFogMedium(scene, frame);
            ImGui::PopID();
        }
        else
        {
            DrawEnvironment(scene, input, frame);
            if (std::holds_alternative<Scene::SceneId>(resource.target) && resource.phase != PhysicalResourcePhase::Idle)
            {
                DrawResourceStatus(scene, resource, frame);
            }
            if (resource.rejected && std::holds_alternative<Scene::SceneId>(resource.rejected->target))
            {
                DrawSourceRejection(scene, *resource.rejected);
            }
        }
        ImGui::EndDisabled();
    }

    // 实体控件嵌在文档作用域内, 表面再按固定模型版本和源槽区分.
    void DrawPhysicalInspector(const Scene::Scene &scene, std::optional<Scene::EntityHandle> selected,
                               const PhysicalResourceStatus &resource, bool allowEdits, WorkspaceFrame &frame,
                               ObjectFields &fields, const Renderer::View *view, const FrameStatistics *statistics,
                               const std::optional<Renderer::ViewportRequest> &viewport)
    {
        fields.Begin(scene, selected, allowEdits);
        ImGui::BeginDisabled(!allowEdits);
        ScenePanels::DrawInspector(&scene, selected, fields);
        PushIdentity(scene.Id().generation);
        if (const auto entity = selected ? scene.Get(*selected) : std::nullopt)
        {
            PushIdentity(selected->generation);
            if (entity->record.properties.light)
            {
                DrawLight(*selected, *entity->record.properties.light, fields, frame);
                PanelUi::Report report("Light", 4);
                // 在回执自己的裁剪区检查可见性. 展开时由弹层决定是否请求下一轮灯光明细.
                if (view && statistics && report.Visible())
                {
                    DrawSelectedLight(scene, *selected, *view, *statistics, frame, viewport);
                }
            }
            if (entity->model)
            {
                const auto &model = **entity->model;
                if (entity->record.properties.castsShadow.has_value() && entity->sourceNode && entity->sourceNode->mesh)
                {
                    PushIdentity(model.asset.generation);
                    PushIdentity(model.revision.value);
                    const auto &mesh = model.meshes[*entity->sourceNode->mesh];
                    if (!mesh.primitives.empty())
                    {
                        const auto slot = fields.Primitive(mesh);
                        ImGui::PushID(static_cast<int>(slot));
                        DrawSurface(scene, {*selected, model.asset, model.revision, slot},
                                    entity->record, mesh.primitives[slot], model, fields, resource, frame, view);
                        ImGui::PopID();
                    }
                    PopIdentity();
                    PopIdentity();
                }
                if (ImGui::SmallButton("Show model source"))
                {
                    frame.locate = BrowserAsset{model.source, Asset::CatalogKind::Model, model.sourceScene};
                }
                const auto report = model.supportReport.View();
                ImGui::TextWrapped("Model revision %llu: %s", static_cast<unsigned long long>(model.revision.value),
                                   report.empty() ? "Static core profile" : report.data());
            }
            PopIdentity();
        }
        PopIdentity();
        fields.End(frame.object);
        // 已确认的贴图操作可晚于选择切换. 将回执放在对象输入区之外, 取消仍指向回执里的原操作.
        if (std::holds_alternative<TextureTarget>(resource.target))
        {
            DrawResourceStatus(scene, resource, frame);
        }
        if (resource.rejected && std::holds_alternative<TextureTarget>(resource.rejected->target))
        {
            DrawSourceRejection(scene, *resource.rejected);
        }
        ImGui::EndDisabled();
    }
}
