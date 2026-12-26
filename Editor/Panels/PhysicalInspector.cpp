#include "PhysicalInspector.hpp"

/// @file
/// @brief 单字段提交和资源路径输入, 有效值由 Scene 和所选固定资产解析.

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <numbers>
#include <span>
#include <string>
#include <string_view>

#include <glm/gtc/quaternion.hpp>
#include <imgui.h>

#include "ConfirmNumber.hpp"
#include "PanelUi.hpp"
#include "Viewport/Viewport.hpp"
#include "Workspace.hpp"

namespace Physara::Editor::Detail
{
    static constexpr auto Enter = ImGuiInputTextFlags_EnterReturnsTrue;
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

    // 数值用浮点领域类型显示和提交, Enter 之前的文本由 ImGui 保存.
    static bool Input(const char *label, float &value)
    {
        return ImGui::InputFloat(PanelUi::Field(label).c_str(), &value, 0.0f, 0.0f, "%.9g", Enter);
    }

    static bool Input(const char *label, double &value)
    {
        return ImGui::InputDouble(PanelUi::Field(label).c_str(), &value, 0.0, 0.0, "%.17g", Enter);
    }

    static bool Input(const char *label, std::array<float, 2> &value)
    {
        return ImGui::InputFloat2(PanelUi::Field(label, 10.f).c_str(), value.data(), "%.9g", Enter);
    }

    static bool Input(const char *label, std::array<float, 3> &value)
    {
        return ImGui::InputFloat3(PanelUi::Field(label, 15.f).c_str(), value.data(), "%.9g", Enter);
    }

    static bool Input(const char *label, std::array<float, 4> &value)
    {
        return ImGui::InputFloat4(PanelUi::Field(label, 20.f).c_str(), value.data(), "%.9g", Enter);
    }

    static bool Input(const char *label, bool &value)
    {
        return ImGui::Checkbox(label, &value);
    }

    /// @brief 紧随字段调用, 以刚提交的整项右边界判断是否并排显示继承状态或还原按钮.
    /// @return 仅在已有覆盖且用户激活还原按钮时返回 true. 清除哪一项由调用者的字段目标决定.
    static bool RestoreInherited(const char *label, bool overridden)
    {
        const auto &style = ImGui::GetStyle();
        const float edge = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
        const float remaining = edge - ImGui::GetItemRectMax().x - style.ItemSpacing.x;
        const float needed = ImGui::CalcTextSize(overridden ? "Reset override" : "Inherited").x;
        if (remaining >= needed + 2 * style.FramePadding.x)
        {
            ImGui::SameLine();
        }
        if (overridden)
        {
            ImGui::PushID(label);
            const bool clicked = ImGui::SmallButton("Reset override");
            ImGui::PopID();
            return clicked;
        }
        ImGui::TextDisabled("Inherited");
        return false;
    }

    /// @brief 控件显示求值后的因子. 薄膜字段可用 Enter 将继承的同值显式固定到本实例.
    /// 重置提交空成员值, 让该字段继续随源材质解析.
    template <class T>
    static void DrawMaterialField(const char *label, SurfaceTarget target,
        std::optional<T> Scene::MaterialOverride::*field, const Scene::MaterialOverride &overrides,
        T effective, WorkspaceFrame &frame, bool commitInheritedValue = false)
    {
        auto next = effective;
        const bool overridden = (overrides.*field).has_value();
        if (Input(label, next) && (next != effective || (commitInheritedValue && !overridden)))
        {
            frame.physicalEdits.push_back({MaterialEdit{target, MaterialField<T>{field, next}}, label});
        }
        if (RestoreInherited(label, overridden))
        {
            frame.physicalEdits.push_back({MaterialEdit{target, MaterialField<T>{field, std::nullopt}}, label});
        }
    }

    /// @brief 厚度草稿以 mesh-space 单位解析. 可显式固定继承的同值, 包括零.
    static void DrawVolumeThickness(SurfaceTarget target, const Scene::MaterialOverride &overrides,
                                    float effective, WorkspaceFrame &frame)
    {
        constexpr auto label = "Thickness (mesh space)";
        constexpr auto field = &Scene::MaterialOverride::thicknessFactor;
        if (const auto next = ConfirmNumber<float>(label, effective, frame.physicalInputError))
        {
            if (*next < 0.f)
            {
                frame.physicalInputError.emplace(label).Append(" requires a nonnegative number.");
            }
            else if (*next != effective || !overrides.thicknessFactor)
            {
                frame.physicalEdits.push_back({MaterialEdit{target, MaterialField<float>{field, next}}, label});
            }
        }
        if (RestoreInherited(label, overrides.thicknessFactor.has_value()))
        {
            frame.physicalEdits.push_back({MaterialEdit{target, MaterialField<float>{field, std::nullopt}}, label});
        }
    }

    /// @brief 以宽值检查色散草稿. 显式零和还原继承沿同一字段事务提交.
    static void DrawDispersion(SurfaceTarget target, const Scene::MaterialOverride &overrides,
                               float effective, WorkspaceFrame &frame)
    {
        constexpr auto label = "Dispersion (20/Abbe)";
        constexpr auto field = &Scene::MaterialOverride::dispersion;
        if (const auto draft = ConfirmNumber<double>(label, double(effective), frame.physicalInputError))
        {
            const auto next = Asset::NarrowNonnegativeFloat(*draft);
            if (!next)
            {
                frame.physicalInputError.emplace(Asset::DispersionValueReason);
            }
            else if (*next != effective || !overrides.dispersion)
            {
                frame.physicalEdits.push_back({MaterialEdit{target, MaterialField<float>{field, next}}, label});
            }
        }
        if (RestoreInherited(label, overrides.dispersion.has_value()))
        {
            frame.physicalEdits.push_back({MaterialEdit{target, MaterialField<float>{field, std::nullopt}}, label});
        }
    }

    /// @brief 按线性 RGB 确认单通道草稿. 一次编辑提交完整有效颜色, 并可恢复整项继承.
    static void DrawAttenuationColor(SurfaceTarget target, const Scene::MaterialOverride &overrides,
                                     std::array<float, 3> effective, WorkspaceFrame &frame)
    {
        constexpr auto label = "Attenuation color (linear RGB)";
        constexpr auto field = &Scene::MaterialOverride::attenuationColor;
        constexpr std::array channels{"Red", "Green", "Blue"};
        ImGui::TextUnformatted(label);
        if (RestoreInherited(label, overrides.attenuationColor.has_value()))
        {
            frame.physicalEdits.push_back({MaterialEdit{target,
                MaterialField<std::array<float, 3>>{field, std::nullopt}}, label});
        }
        ImGui::PushID(label);
        for (std::size_t channel = 0; channel < channels.size(); ++channel)
        {
            const auto next = ConfirmNumber<float, double>(channels[channel], effective[channel], frame.physicalInputError);
            if (!next)
            {
                continue;
            }
            // 与 Scene v1 一样先检查宽值域. 否则稍大于 1 的草稿可能舍入到合法端点.
            if (*next < 0.0 || *next > 1.0)
            {
                frame.physicalInputError.emplace(label).Append(" requires each channel in [0, 1].");
                continue;
            }
            const auto component = static_cast<float>(*next);
            if (component != effective[channel] || !overrides.attenuationColor)
            {
                auto color = effective;
                color[channel] = component;
                frame.physicalEdits.push_back({MaterialEdit{target,
                    MaterialField<std::array<float, 3>>{field, color}}, label});
            }
        }
        ImGui::PopID();
    }

    /// @brief 三种操作写入同一稀疏距离字段. 数字框接受完整的正米数, 无限值仅作为占位.
    /// 重置发送空字段, 设置无限发送没有有限米数的 VolumeDistance. 两种意图由编辑历史分别保存.
    static void DrawAttenuationDistance(SurfaceTarget target, const Scene::MaterialOverride &overrides,
                                        Asset::VolumeDistance effective, WorkspaceFrame &frame)
    {
        constexpr auto label = "Attenuation distance (m)";
        const auto submit = [&](std::optional<Asset::VolumeDistance> value)
        {
            frame.physicalEdits.push_back({MaterialEdit{target,
                MaterialField<Asset::VolumeDistance>{&Scene::MaterialOverride::attenuationDistance, value}}, label});
        };
        if (const auto meters = ConfirmNumber(label, effective.meters, frame.physicalInputError, "Unlimited"))
        {
            if (*meters > 0.f)
            {
                submit(Asset::VolumeDistance{meters});
            }
            else
            {
                frame.physicalInputError.emplace(label).Append(" requires a positive distance in meters.");
            }
        }
        if (RestoreInherited(label, overrides.attenuationDistance.has_value()))
        {
            submit(std::nullopt);
        }
        if (ImGui::SmallButton("Set unlimited attenuation distance"))
        {
            submit(Asset::VolumeDistance{});
        }
    }

    /// @brief 按当前实例的有效着色家族列出覆盖模式. 恢复继承会清除该源槽上的模式覆盖.
    /// 模式选项描述编辑请求. 实际参与透明合成的程序和票据由 DrawMaterialDelivery 读取.
    static void DrawAlpha(SurfaceTarget target, const Scene::MaterialOverride &overrides,
                          const Scene::EffectiveMaterial &material, WorkspaceFrame &frame)
    {
        using enum Asset::ModelAlpha;
        constexpr auto label = "Alpha mode";
        const auto current = material.values.alphaMode;
        const bool supportsBlend = Renderer::SupportsSortedAlphaBlend(material);
        const auto name = [](Asset::ModelAlpha value)
        {
            return value == Mask ? "MASK" : value == Blend ? "BLEND" : "OPAQUE";
        };
        if (ImGui::BeginCombo(PanelUi::Field(label).c_str(), name(current)))
        {
            for (const auto choice : {Opaque, Mask, Blend})
            {
                if (choice == Blend && !supportsBlend)
                {
                    continue;
                }
                if (ImGui::Selectable(name(choice), current == choice) && current != choice)
                {
                    frame.physicalEdits.push_back({MaterialEdit{target,
                        MaterialField<Asset::ModelAlpha>{&Scene::MaterialOverride::alphaMode, choice}}, label});
                }
            }
            ImGui::EndCombo();
        }
        if (RestoreInherited(label, overrides.alphaMode.has_value()))
        {
            frame.physicalEdits.push_back({MaterialEdit{target,
                MaterialField<Asset::ModelAlpha>{&Scene::MaterialOverride::alphaMode, std::nullopt}}, label});
        }
        if (current == Blend)
        {
            ImGui::TextWrapped("%s", supportsBlend ?
                "BLEND sorts whole primitives. Intersecting or self-overlapping surfaces may composite incorrectly." :
                "BLEND is unavailable for this extended lighting profile.");
        }
    }

    /// @brief 从当前来源初始化路径草稿. 激活期间 ImGui 保存未确认的输入.
    /// 悬停预览取已应用的来源. 只有确认非空草稿才交给会话校验路径和目标, 此处不启动加载.
    static void DrawSource(const char *hint, const std::filesystem::path *source, PhysicalResourceTarget target,
                           WorkspaceFrame &frame, std::optional<std::uint32_t> initialUv = {})
    {
        std::array<char, 2048> text{};
        if (source)
        {
            const auto utf8 = source->generic_u8string();
            if (utf8.size() < text.size())
            {
                std::copy(utf8.begin(), utf8.end(), text.begin());
            }
        }
        if (ImGui::InputTextWithHint(PanelUi::Field("Source path", 20.f).c_str(), hint, text.data(), text.size(),
                                     Enter) && text[0] != '\0')
        {
            frame.physicalSource = PhysicalResourceIntent{target, text.data(), initialUv};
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
        std::optional<std::uint32_t> override, WorkspaceFrame &frame)
    {
        const auto active = std::ranges::find(choices, effective.value_or(0), &SamplerChoice::value);
        if (ImGui::BeginCombo(PanelUi::Field(label).c_str(), active == choices.end() ? "glTF default" : active->name))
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
    }

    /// @brief 从有效 UV 变换开始编辑, 确认时只记录所选向量或角度成员.
    template <class T>
    static void DrawTextureValue(const char *label, TextureTarget target, T effective,
        std::optional<T> Scene::TextureOverride::*field, WorkspaceFrame &frame)
    {
        auto next = effective;
        if (Input(label, next) && next != effective)
        {
            frame.physicalEdits.push_back({TextureEdit{target,
                SetField<Scene::TextureOverride, std::optional<T>>{field, next}}, label});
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

    /// @brief 只有源 Primitive 的实际 UV 可供选择. 继承图像也能保留自己的 sampler 和变换覆盖.
    static void DrawTexture(TextureTarget target, const Asset::ModelPrimitive &primitive,
        const std::optional<Scene::EffectiveTexture> &effective, const std::optional<Scene::TextureOverride> &sparse,
        WorkspaceFrame &frame)
    {
        const auto index = static_cast<std::size_t>(target.slot);
        if (!TextureNode(TextureNames[index]))
        {
            return;
        }
        const auto *source = sparse && sparse->image ? &sparse->image->source : nullptr;
        ImGui::TextUnformatted(source ? "Project image override" : effective ? "Inherited glTF image" : "No image");
        if (primitive.hasUv[0] || primitive.hasUv[1])
        {
            const auto initialUv = !effective && !primitive.hasUv[0] ? std::optional<std::uint32_t>(1) : std::nullopt;
            DrawSource("Assets/Textures/...", source, target, frame, initialUv);
        }
        else
        {
            ImGui::TextDisabled("This Primitive has no supported UV set.");
        }
        if (sparse && ImGui::SmallButton("Reset texture slot"))
        {
            frame.physicalEdits.push_back({TextureEdit{target, std::monostate{}}, TextureNames[index]});
        }
        if (effective)
        {
            const auto &slot = effective->slot;
            if (ImGui::BeginCombo(PanelUi::Field("UV set").c_str(), slot.texCoord == 0 ? "UV0" : "UV1"))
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
            const auto sampler = sparse ? sparse->sampler : Scene::SamplerOverride{};
            const auto &active = effective->sampler;
            DrawSampler("Min filter", target, MinFilters, &Scene::SamplerOverride::minFilter,
                        active.minFilter, sampler.minFilter, frame);
            DrawSampler("Mag filter", target, std::span(MinFilters).first(2), &Scene::SamplerOverride::magFilter,
                        active.magFilter, sampler.magFilter, frame);
            DrawSampler("Wrap S", target, WrapModes, &Scene::SamplerOverride::wrapS,
                        active.wrapS, sampler.wrapS, frame);
            DrawSampler("Wrap T", target, WrapModes, &Scene::SamplerOverride::wrapT,
                        active.wrapT, sampler.wrapT, frame);
            DrawTextureValue("UV offset", target, slot.offset, &Scene::TextureOverride::offset, frame);
            DrawTextureValue("UV scale", target, slot.scale, &Scene::TextureOverride::scale, frame);
            DrawTextureValue("UV rotation (rad)", target, slot.rotationRadians,
                             &Scene::TextureOverride::rotationRadians, frame);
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
    static void DrawMaterialDelivery(const Scene::Scene &scene, const Renderer::View &view,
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

    /// @brief 逐槽读取有效表面, 同源的其它实例不参与本次意图构建.
    static void DrawSurface(const Scene::Scene &scene, SurfaceTarget target, const Scene::EntityRecord &record,
                            const Asset::ModelPrimitive &primitive, const Asset::ModelRecord &model,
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
        using Material = Scene::MaterialOverride;
        constexpr auto DirectionSlot = std::size_t(Asset::MaterialSlot::Anisotropy);
        constexpr auto NormalSlot = std::size_t(Asset::MaterialSlot::Normal);
        constexpr auto TransmissionSlot = std::size_t(Asset::MaterialSlot::Transmission);
        constexpr auto VolumeSlot = std::size_t(Asset::MaterialSlot::VolumeThickness);
        // 源状态取自固定模型. 请求使用当前实例合成值, 最近颜色以同一实体及源槽向 View 查询.
        DrawSourceExtensions(model, primitive.material);
        ImGui::Text("Requested material: %s%s%s%s%s%s",
            value.unlit ? "Unlit base" : (effective->iorSpecular ? "IOR/specular base" : "Metallic-roughness base"),
            effective->sheen ? " + sheen" : "", effective->anisotropy ? " + anisotropy" : "",
            effective->iridescence ? " + iridescence" : "", effective->clearcoat ? " + clearcoat" : "",
            effective->volume ? " + volume transmission" : effective->transmission ? " + thin transmission" : "");
        if (view)
        {
            // 等待, 跳过和上次接受的颜色共用固定高度, 完整票据和原因由同一处展开查看.
            PanelUi::Report report("MaterialDelivery", 3);
            DrawMaterialDelivery(scene, *view, {target.entity, target.model, target.revision, target.primitive});
        }
        // 零强度也可有独立的旋转或槽覆盖. 保留这些编辑入口, 以便用户逐项清除并恢复继承.
        const bool hasAnisotropy = value.hasAnisotropyExtension || sparse.anisotropyStrength ||
            sparse.anisotropyRotation || (over && over->textures[DirectionSlot]);
        const bool editIridescence = !value.unlit && !value.hasSpecularGlossinessExtension &&
            value.alphaMode != Asset::ModelAlpha::Blend;
        const bool editAnisotropy = editIridescence &&
            (hasAnisotropy || (!effective->clearcoat && !effective->sheen && !effective->iridescence &&
                (primitive.hasSourceTangent || effective->textures[NormalSlot])));
        // 仍展示无效果的源字段和已有覆盖, 使每个独立字段都能恢复继承.
        const bool hasTransmission = value.hasTransmissionExtension || sparse.transmissionFactor ||
            (over && over->textures[TransmissionSlot]);
        const bool editTransmission = hasTransmission || (editIridescence && value.clearcoatFactor == 0 &&
            !effective->sheen && !effective->anisotropy && !effective->iridescence);
        const bool editVolume = hasTransmission || value.hasVolumeExtension;
        if (effective->transmission)
        {
            ImGui::TextWrapped("Transmission samples the opaque scene and sky. The lighting environment fills "
                               "missing screen coverage. Overlapping layers share one background.");
            if (view && view->Preview() != Renderer::PreviewMode::PhysicalLighting)
            {
                ImGui::TextUnformatted("Transmission requires Physical Lighting.");
            }
        }
        DrawMaterialField("Base color (linear RGBA)", target, &Material::baseColor, sparse, value.baseColor, frame);
        if (!value.unlit)
        {
            DrawMaterialField("Metallic", target, &Material::metallic, sparse, value.metallic, frame);
            DrawMaterialField("Roughness", target, &Material::roughness, sparse, value.roughness, frame);
            DrawMaterialField("Normal scale", target, &Material::normalScale, sparse, value.normalScale, frame);
            DrawMaterialField("Occlusion strength", target, &Material::occlusionStrength, sparse,
                              value.occlusionStrength, frame);
            DrawMaterialField("Emission (linear RGB)", target, &Material::emissive, sparse, value.emissive, frame);
            DrawMaterialField("Emissive strength", target, &Material::emissiveStrength, sparse,
                              value.emissiveStrength, frame);
            if (value.ior == 0)
            {
                ImGui::TextDisabled("IOR 0 (inherited compatibility mode)");
            }
            else
            {
                DrawMaterialField("Index of refraction", target, &Material::ior, sparse, value.ior, frame);
            }
            DrawMaterialField("Specular factor", target, &Material::specularFactor, sparse, value.specularFactor, frame);
            DrawMaterialField("Specular color (linear RGB)", target, &Material::specularColorFactor, sparse,
                              value.specularColorFactor, frame);
            if (!value.hasSpecularGlossinessExtension)
            {
                if (editTransmission)
                {
                    DrawMaterialField("Transmission factor", target, &Material::transmissionFactor, sparse,
                                      value.transmissionFactor, frame, true);
                }
                if (editVolume)
                {
                    DrawVolumeThickness(target, sparse, value.thicknessFactor, frame);
                    DrawAttenuationColor(target, sparse, value.attenuationColor, frame);
                    DrawAttenuationDistance(target, sparse, value.attenuationDistance, frame);
                    if (effective->volumeRecipe)
                    {
                        DrawDispersion(target, sparse, value.dispersion, frame);
                    }
                    ImGui::TextWrapped("Volume approximates the world path through a closed mesh. "
                                       "Nonuniform scale uses an approximation.");
                    if (!effective->volume)
                    {
                        ImGui::TextUnformatted("This material has no active volume.");
                    }
                }
                DrawMaterialField("Clearcoat factor", target, &Material::clearcoatFactor, sparse,
                                  value.clearcoatFactor, frame);
                DrawMaterialField("Clearcoat roughness", target, &Material::clearcoatRoughnessFactor, sparse,
                                  value.clearcoatRoughnessFactor, frame);
                DrawMaterialField("Clearcoat normal scale", target, &Material::clearcoatNormalScale, sparse,
                                  value.clearcoatNormalScale, frame);
                DrawMaterialField("Sheen color (linear RGB)", target, &Material::sheenColorFactor, sparse,
                                  value.sheenColorFactor, frame);
                DrawMaterialField("Sheen roughness", target, &Material::sheenRoughnessFactor, sparse,
                                  value.sheenRoughnessFactor, frame);
                if (editAnisotropy)
                {
                    DrawMaterialField("Anisotropy strength", target, &Material::anisotropyStrength, sparse,
                                      value.anisotropyStrength, frame);
                    DrawMaterialField("Anisotropy rotation (rad)", target, &Material::anisotropyRotation, sparse,
                                      value.anisotropyRotation, frame);
                }
                if (editIridescence)
                {
                    DrawMaterialField("Iridescence factor", target, &Material::iridescenceFactor, sparse,
                                      value.iridescenceFactor, frame, true);
                    DrawMaterialField("Film index of refraction", target, &Material::iridescenceIor, sparse,
                                      value.iridescenceIor, frame, true);
                    DrawMaterialField("Film minimum thickness (nm)", target, &Material::iridescenceThicknessMinimum,
                                      sparse, value.iridescenceThicknessMinimum, frame, true);
                    DrawMaterialField("Film maximum thickness (nm)", target, &Material::iridescenceThicknessMaximum,
                                      sparse, value.iridescenceThicknessMaximum, frame, true);
                }
            }
        }
        DrawAlpha(target, sparse, *effective, frame);
        if (value.alphaMode == Asset::ModelAlpha::Mask)
        {
            DrawMaterialField("Alpha cutoff", target, &Material::alphaCutoff, sparse, value.alphaCutoff, frame);
        }
        DrawMaterialField("Double sided", target, &Material::doubleSided, sparse, value.doubleSided, frame);
        const auto textures = value.unlit ? 1 : value.hasSpecularGlossinessExtension ?
            static_cast<std::size_t>(Asset::MaterialSlot::Clearcoat) :
            editIridescence ? TransmissionSlot : DirectionSlot;
        for (std::size_t i = 0; i < textures; ++i)
        {
            if (i == DirectionSlot && !editAnisotropy)
            {
                continue;
            }
            DrawTexture({target, static_cast<Asset::MaterialSlot>(i)}, primitive, effective->textures[i],
                        over ? over->textures[i] : std::nullopt, frame);
        }
        if (editTransmission)
        {
            DrawTexture({target, Asset::MaterialSlot::Transmission}, primitive,
                        effective->textures[TransmissionSlot], over ? over->textures[TransmissionSlot] : std::nullopt,
                        frame);
        }
        if (editVolume)
        {
            DrawTexture({target, Asset::MaterialSlot::VolumeThickness}, primitive, effective->textures[VolumeSlot],
                        over ? over->textures[VolumeSlot] : std::nullopt, frame);
        }
    }

    /// @brief 确认光度字段的完整数值草稿, 并以控件的单位标注解析失败.
    /// @return 有实际变化的显示单位值. 范围缺席时显示占位, 领域值域仍由 Scene 校验.
    static std::optional<double> DrawLightNumber(const char *label, std::optional<double> current,
                                                  WorkspaceFrame &frame)
    {
        const auto value = ConfirmNumber(label, current, frame.physicalInputError, "Unbounded range");
        return value == current ? std::nullopt : value;
    }

    /// @brief 有限范围与清除范围分别提交, 无截断由空值表达.
    static void DrawLightRange(Scene::EntityHandle target, std::optional<double> range, WorkspaceFrame &frame)
    {
        constexpr auto label = "Range (m)";
        if (const auto value = DrawLightNumber(label, range, frame))
        {
            frame.physicalEdits.push_back({LightEdit{target, SetField{&Scene::Light::range, value}}, label});
        }
        if (range && ImGui::SmallButton("Use unbounded range"))
        {
            frame.physicalEdits.push_back({LightEdit{target,
                SetField{&Scene::Light::range, std::optional<double>{}}}, label});
        }
    }

    /// @brief 按光型选择单位和适用字段. 锥角在控件边界从度换回弧度.
    static void DrawLight(Scene::EntityHandle target, const Scene::Light &light, WorkspaceFrame &frame)
    {
        using Kind = Asset::ModelLightKind;
        PanelUi::Section("Punctual light");
        const bool directional = light.type == Kind::Directional;
        const bool spot = light.type == Kind::Spot;
        ImGui::TextUnformatted(directional ? "Directional" : spot ? "Spot" : "Point");
        auto color = light.color;
        constexpr auto colorLabel = "Light color (linear RGB)";
        if (Input(colorLabel, color) && color != light.color)
        {
            frame.physicalEdits.push_back({LightEdit{target, SetField{&Scene::Light::color, color}}, colorLabel});
        }
        const auto editDouble = [&](const char *label, double Scene::Light::*field, double displayScale)
        {
            if (const auto value = DrawLightNumber(label, light.*field * displayScale, frame))
            {
                frame.physicalEdits.push_back({LightEdit{target, SetField{field, *value / displayScale}}, label});
            }
        };
        editDouble(directional ? "Intensity (lux)" : "Intensity (cd)", &Scene::Light::intensity, 1.0);
        if (!directional)
        {
            DrawLightRange(target, light.range, frame);
            if (spot)
            {
                editDouble("Inner cone (deg)", &Scene::Light::innerConeAngle, DegreesPerRadian);
                editDouble("Outer cone (deg)", &Scene::Light::outerConeAngle, DegreesPerRadian);
            }
        }
    }

    /// @brief 环境与所选实体独立. 角度转为环境到世界的单位旋转, 灯光与天空单独提交.
    static void DrawEnvironment(const Scene::Scene &scene, WorkspaceFrame &frame)
    {
        PanelUi::Section("Scene environment");
        const auto &current = scene.Environment();
        DrawSource("Assets/Environments/...exr", current ? &current->source->source : nullptr, scene.Id(), frame);
        if (!current)
        {
            ImGui::TextDisabled("No environment configured");
            return;
        }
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
        auto angles = previous;
        if (ImGui::InputScalarN(PanelUi::Field("Environment rotation (deg)", 15.f).c_str(),
                                ImGuiDataType_Double, angles.data(), 3,
                                nullptr, nullptr, "%.17g", Enter) && angles != previous)
        {
            const glm::dquat rotation(glm::radians(glm::dvec3(angles[0], angles[1], angles[2])));
            frame.physicalEdits.push_back({EnvironmentEdit{scene.Id(), SetField{&Settings::rotation,
                std::array{rotation.x, rotation.y, rotation.z, rotation.w}}}, "Environment rotation"});
        }
        auto intensity = settings.intensity;
        if (Input("Environment intensity", intensity) && intensity != settings.intensity)
        {
            frame.physicalEdits.push_back({EnvironmentEdit{scene.Id(), SetField{&Settings::intensity, intensity}},
                                           "Environment intensity"});
        }
        bool lighting = settings.lighting;
        bool sky = settings.sky;
        if (ImGui::Checkbox("Indirect lighting", &lighting))
        {
            frame.physicalEdits.push_back({EnvironmentEdit{scene.Id(), SetField{&Settings::lighting, lighting}},
                                           "Indirect lighting"});
        }
        if (ImGui::Checkbox("Sky background", &sky))
        {
            frame.physicalEdits.push_back({EnvironmentEdit{scene.Id(), SetField{&Settings::sky, sky}},
                                           "Sky background"});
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
            if (const auto value = ConfirmNumber<double>(label, previous, frame.physicalInputError);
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
            if (const auto value = ConfirmNumber<double>(label, previous, frame.physicalInputError);
                value && *value != previous)
            {
                auto scatter = current->scatterRadiance;
                scatter[channel] = *value;
                frame.physicalEdits.push_back({HeightFogEdit{scene.Id(), SetField{&Medium::scatterRadiance, scatter}},
                                               label});
            }
        }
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
        ImGui::BeginDisabled(resource.phase != Pending);
        if (ImGui::SmallButton("Cancel source edit"))
        {
            frame.cancelPhysicalSource = true;
        }
        ImGui::EndDisabled();
    }

    /// @brief 将当前选择交给下一次灯光准备. 本轮读取已发布的 CPU 结果和同一实体的最近受光回执.
    static void DrawLightInspection(const Scene::Scene &scene, Scene::EntityHandle light, const Renderer::View &view,
                                    const FrameStatistics &statistics, WorkspaceFrame &frame,
                                    const std::optional<Renderer::ViewportRequest> &viewport)
    {
        frame.diagnostics.light = light;
        const auto matches = [&](const LightInspection &status)
        {
            return status.scene == scene.Id() && status.view == view.Id() && status.light == light;
        };
        // 相机实体的世界变换可只推进 Scene 相机代. 空相机请求表示导航, 与找不到所请求的实体分开判断.
        const auto cameraSource = view.DocumentRequests().cameraEntityId;
        const auto camera = cameraSource ? scene.Find(*cameraSource) : std::nullopt;
        const auto &current = statistics.light;
        const bool sameLight = current && matches(*current);
        // 显示画布决定自适应宽高比. 渲染像素范围和会话模式也会改变相机的稳定裁剪边界.
        // View Settings 在本轮先写入意图, 会话要等布局结束才更新 View. 选中当帧就按新模式判断旧结果.
        const auto preview = frame.preview.value_or(view.Preview());
        const bool samePreparation = sameLight && viewport && current->preview == preview &&
            current->renderExtent == viewport->renderExtent && current->outputExtent == viewport->outputExtent &&
            current->contentRevision == scene.Versions().renderContent &&
            current->documentRevision == view.DocumentRevision() &&
            current->sceneCameraRevision == scene.Versions().camera && current->cameraRevision == view.CameraRevision() &&
            current->camera == camera && (!cameraSource || camera) &&
            current->shadowRevision == view.ShadowRequestRevision();
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        if (samePreparation && current->visible)
        {
            if (*current->visible)
            {
                ImGui::Text("Light prepared / shadows %s / host round %llu", ShadowStatus(current->shadowReason),
                            current->sequence);
            }
            else
            {
                ImGui::Text("Light outside the prepared View / host round %llu", current->sequence);
            }
        }
        else
        {
            // 旧可见集的输入已失效时, 等待与当前请求匹配的准备. 历史票据单独展示.
            const auto reason = sameLight && current->visible ? Renderer::ViewSettingReason::None :
                                view.Settings().reason;
            ImGui::TextWrapped("Light prep - %s", reason == Renderer::ViewSettingReason::None ?
                               "Pending - matching owner snapshot" : ViewStatus(reason));
        }
        // 同一实体的新请求可能尚未提交. 历史行保留其自己的票据, 只说明当时是否绑定了该灯的影图.
        if (const auto &accepted = statistics.acceptedLight; accepted && matches(*accepted))
        {
            ImGui::Text("Last accepted light / ticket %llu / %s", accepted->ticket,
                        accepted->sampledShadow ? "shadow lookup bound" : "no shadow lookup for this light");
        }
        ImGui::PopStyleColor();
    }

    // 实体控件嵌在文档作用域内, 表面再按固定模型版本和源槽区分.
    // 离开实体作用域后再画场景级字段, 切换选择不会改变环境和介质的控件身份.
    void DrawPhysicalInspector(const Scene::Scene &scene, std::optional<Scene::EntityHandle> selected,
                               const PhysicalResourceStatus &resource, bool allowEdits, WorkspaceFrame &frame,
                               const Renderer::View *view, const FrameStatistics *statistics,
                               const std::optional<Renderer::ViewportRequest> &viewport)
    {
        PushIdentity(scene.Id().generation);
        ImGui::BeginDisabled(!allowEdits);
        if (const auto entity = selected ? scene.Get(*selected) : std::nullopt)
        {
            PushIdentity(selected->generation);
            if (entity->record.properties.light)
            {
                DrawLight(*selected, *entity->record.properties.light, frame);
                PanelUi::Report report("Light", 3);
                // 在回执自己的裁剪区检查可见性. 展开时由弹层决定是否请求下一轮灯光明细.
                if (view && statistics && ImGui::IsRectVisible({1.f, ImGui::GetTextLineHeightWithSpacing()}))
                {
                    DrawLightInspection(scene, *selected, *view, *statistics, frame, viewport);
                }
            }
            if (entity->model)
            {
                const auto &model = **entity->model;
                const auto report = model.supportReport.View();
                ImGui::TextWrapped("Model revision %llu: %s", static_cast<unsigned long long>(model.revision.value),
                                   report.empty() ? "Static core profile" : report.data());
                if (entity->record.properties.castsShadow.has_value() && entity->sourceNode && entity->sourceNode->mesh)
                {
                    PushIdentity(model.asset.generation);
                    PushIdentity(model.revision.value);
                    PanelUi::Section("Instance surfaces");
                    for (const auto &primitive : model.meshes[*entity->sourceNode->mesh].primitives)
                    {
                        ImGui::PushID(static_cast<int>(primitive.sourceSlot));
                        if (ImGui::TreeNode("Surface", "Primitive %u", primitive.sourceSlot))
                        {
                            DrawSurface(scene, {*selected, model.asset, model.revision, primitive.sourceSlot},
                                        entity->record, primitive, model, frame, view);
                            ImGui::TreePop();
                        }
                        ImGui::PopID();
                    }
                    PopIdentity();
                    PopIdentity();
                }
            }
            PopIdentity();
        }
        DrawEnvironment(scene, frame);
        DrawHeightFogMedium(scene, frame);
        DrawResourceStatus(scene, resource, frame);
        ImGui::EndDisabled();
        PopIdentity();
    }
}
