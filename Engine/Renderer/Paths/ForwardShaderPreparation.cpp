#include "ForwardShaderKeys.hpp"

/// @file
/// @brief 推进有限的 Forward 原生候选, 以当前需求选择完整代, 沿实际帧槽保活旧表.
/// 冷包拒绝按角色共享, 原生准备失败可只涉及一个 Pipeline 键. View 按自身所需的键取得原因.

#include <algorithm>
#include <cassert>
#include <chrono>
#include <limits>
#include <span>

#include <Bloom/Data.hpp>
#include <DisplayPost/Data.hpp>
#include <EditorOverlay/Data.hpp>
#include <PickIcons/Data.hpp>
#include <PlacementSample/Data.hpp>
#include <StaticViewportPick/Data.hpp>
#include <ForwardDisplay/Data.hpp>
#include <ForwardSky/Data.hpp>
#include <HeightFog/Data.hpp>
#include <Taa/Data.hpp>
#include <ScreenSpace/Data.hpp>
#include <Shader/Package.hpp>
#include <SurfacePreview/Data.hpp>
#include <TypedPreview/Data.hpp>

#include "../Materials/StaticGpu.hpp"

namespace Physara::Renderer::Detail
{
    using Shader::ProductShader;
    using PrepareClock = std::chrono::steady_clock;

    /// @brief 一次设备准备工作占一个帧前额度, 成功, 拒绝和异常均计入实际耗时.
    class NativePreparationStep final
    {
    public:
        explicit NativePreparationStep(ShaderPreparationStatistics &statistics) noexcept : m_Statistics(statistics)
        {
            ++m_Statistics.started;
        }
        ~NativePreparationStep() noexcept
        {
            m_Statistics.nativeSeconds += std::chrono::duration<double>(PrepareClock::now() - m_Start).count();
        }
        NativePreparationStep(const NativePreparationStep &) = delete;
        NativePreparationStep &operator=(const NativePreparationStep &) = delete;

    private:
        ShaderPreparationStatistics &m_Statistics;
        PrepareClock::time_point m_Start = PrepareClock::now();
    };

    void ShaderDemand::Add(ShaderPipelineRequest key, bool required) noexcept
    {
        assert(key.role < ProductShader::Count && key.variant < GeometryPipelineSlots);
        m_Keys[std::size_t(key.role)][key.variant] = true;
        if (required)
        {
            m_Required[std::size_t(key.role)][key.variant] = true;
        }
    }

    bool ShaderDemand::Required(ShaderPipelineRequest key) const noexcept
    {
        return m_Required[std::size_t(key.role)][key.variant];
    }

    bool ShaderDemand::Contains(ShaderPipelineRequest key) const noexcept
    {
        assert(key.role < ProductShader::Count && key.variant < GeometryPipelineSlots);
        return m_Keys[std::size_t(key.role)][key.variant];
    }

    bool ShaderDemand::ContainsRole(ProductShader role) const noexcept
    {
        assert(role < ProductShader::Count);
        return m_Keys[std::size_t(role)].any();
    }

    std::size_t ShaderDemand::Count() const noexcept
    {
        std::size_t count = 0;
        for (const auto &keys : m_Keys)
        {
            count += keys.count();
        }
        return count;
    }

    static constexpr std::array<std::string_view, 5> FroxelViewResources{
        "perView", "froxelView", "froxelHeaders", "froxelIndices", "froxelGlobalLights"};

    /// @brief 按颜色角色补充实际的屏幕读项. names 借用至本轮反射检查结束.
    static Shader::ExpectedActiveResources ScreenColorResources(Shader::ExpectedActiveResources lighting,
        ProductShader role, std::array<std::string_view, 13> &names) noexcept
    {
        auto end = std::ranges::copy(lighting.names, names.begin()).out;
        if (Shader::IsAmbientOcclusionColor(role))
        {
            *end++ = "screenAo";
        }
        if (Shader::IsReflectionColor(role))
        {
            *end++ = "screenReflection";
        }
        if (Shader::IsContactShadowColor(role))
        {
            *end++ = "screenContact";
        }
        lighting.names = std::span(names).first(static_cast<std::size_t>(end - names.begin()));
        return lighting;
    }

    /// @brief 全屏角色不借用几何 IO, 屏幕表面与 Froxel 及 PerPass 照明各有精确的活动集.
    static std::optional<Shader::Failure> CheckDeferredResources(const Shader::ShaderPackage &package,
                                                                 ProductShader role) noexcept
    {
        using Stage = Shader::Stage;
        static constexpr std::array<std::string_view, 6> Surface{
            "deferredView", "gBufferG0", "gBufferG1", "gBufferG2", "gBufferG3", "gBufferDepth"};
        const auto lighting = OpaqueProgramResources(Shader::BaseOpaqueColor(role)).front();
        std::array<std::string_view, 13> screenResources{};
        const std::array expected{
            Shader::ExpectedActiveResources{Stage::Vertex, 0, {}},
            Shader::ExpectedActiveResources{Stage::Vertex, 1, {}},
            Shader::ExpectedActiveResources{Stage::Vertex, 2, {}},
            Shader::ExpectedActiveResources{Stage::Vertex, 3, {}},
            Shader::ExpectedActiveResources{Stage::Fragment, 0, FroxelViewResources},
            Shader::ExpectedActiveResources{Stage::Fragment, 1, Surface},
            Shader::ExpectedActiveResources{Stage::Fragment, 2, {}},
            Shader::IsScreenColor(role) ? ScreenColorResources(lighting, role, screenResources) : lighting};
        if (const auto failure = Shader::CheckActiveResources(package, expected))
        {
            return failure;
        }
        for (const auto &module : package.modules)
        {
            const bool fragment = module.stage == Stage::Fragment;
            if (!module.inputs.empty() ||
                (fragment ? (module.outputs.size() != 1 || module.outputs.front().location != 0) : !module.outputs.empty()))
            {
                return Shader::Failure{Shader::ErrorCode::InterfaceMismatch, {.description = Core::BoundedText(
                    "DeferredLighting requires fullscreen IO and one working color output at location 0")}};
            }
        }
        return std::nullopt;
    }

    /// @brief 核对必需的活动 IO. 当角色限定完整接口时, 同时拒绝布局未提供的额外属性或插值.
    static std::optional<Shader::Failure> CheckLayerIo(const Shader::ShaderModule &module,
        std::span<const std::string_view> names, std::string_view program, bool input, bool exact = false) noexcept
    {
        const auto &active = input ? module.inputs : module.outputs;
        const auto issue = [&](std::string_view reason, std::string_view name)
        {
            Core::BoundedText text(program);
            text.Append(" - ");
            text.Append(module.sourcePath);
            text.Append(module.stage == Shader::Stage::Vertex ? " [vertex]: " : " [fragment]: ");
            text.Append(reason);
            text.Append(input ? "input: " : "output: ");
            text.Append(name);
            return Shader::Failure{Shader::ErrorCode::InterfaceMismatch, {.description = text}};
        };
        for (const auto name : names)
        {
            if (std::ranges::find(active, name, &Shader::IoReflection::name) == active.end())
            {
                return issue("missing active ", name);
            }
        }
        if (exact)
        {
            for (const auto &value : active)
            {
                if (std::ranges::find(names, std::string_view(value.name)) == names.end())
                {
                    return issue("unexpected active ", value.name);
                }
            }
        }
        return std::nullopt;
    }

    using MaterialSampleNames = std::array<std::string_view, 2>;
    static constexpr std::array SpecularSamples{
        MaterialSampleNames{"specularImage", "specularSampler"},
        MaterialSampleNames{"specularColorImage", "specularColorSampler"}};
    static constexpr std::array IridescenceSamples{
        MaterialSampleNames{"iridescenceImage", "iridescenceSampler"},
        MaterialSampleNames{"iridescenceThicknessImage", "iridescenceThicknessSampler"}};
    static constexpr std::array<MaterialSampleNames, 1> TransmissionSamples{{
        {"transmissionImage", "transmissionSampler"}}};
    static constexpr std::array<MaterialSampleNames, 1> VolumeSamples{{
        {"volumeThicknessImage", "volumeThicknessSampler"}}};
    static constexpr std::array<MaterialSampleNames, 1> RefractionSamples{{
        {"refractionBackground", "refractionSampler"}}};

    /// @brief 从片元 IR 的实际采样对核对指定图像使用的 sampler.
    /// @param sharedSampler 为真时其它图像也可使用此 sampler, 例如 DFG 与环境反射共用线性过滤.
    /// @pre 已核对 samples 中标明的资源都是此角色的活动片元资源.
    static std::optional<Shader::Failure> CheckMaterialSamplePairs(const Shader::ShaderModule &fragment,
        std::string_view program, std::span<const MaterialSampleNames> samples, bool sharedSampler = false) noexcept
    {
        const auto address = [&](std::string_view name)
        {
            const auto &resource = *std::ranges::find(fragment.resources, name, &Shader::ResourceReflection::name);
            return Shader::ResourceAddress{resource.set, resource.binding};
        };
        for (const auto &[imageName, samplerName] : samples)
        {
            const auto image = address(imageName);
            const auto sampler = address(samplerName);
            bool found = false;
            for (const auto &pair : fragment.sampledPairs)
            {
                // 正确配对和交叉配对可能同时活跃. 即使已找到本槽, 仍须检查余下的采样操作.
                const bool sameImage = pair.image == image;
                const bool sameSampler = pair.sampler == sampler;
                if ((sameImage && !sameSampler) || (!sharedSampler && sameSampler && !sameImage))
                {
                    found = false;
                    break;
                }
                found |= sameImage;
            }
            if (!found)
            {
                Core::BoundedText issue(program);
                issue.Append(" - ");
                issue.Append(fragment.sourcePath);
                issue.Append(" [fragment]: ");
                issue.Append(imageName);
                issue.Append(" must be sampled exclusively with ");
                issue.Append(samplerName);
                return Shader::Failure{Shader::ErrorCode::InterfaceMismatch, {.description = issue}};
            }
        }
        return std::nullopt;
    }

    // SSR 只可配已有的环境 sampler. DFG 和环境图也使用该 sampler, 须允许这些独立配对.
    static std::optional<Shader::Failure> CheckReflectionSampling(const Shader::ShaderPackage &package, ProductShader role) noexcept
    {
        if (!Shader::IsReflectionColor(role))
        {
            return std::nullopt;
        }
        static constexpr std::array<MaterialSampleNames, 1> samples{{{"screenReflection", "environmentSampler"}}};
        const auto fragment = std::ranges::find(package.modules, Shader::Stage::Fragment, &Shader::ShaderModule::stage);
        return CheckMaterialSamplePairs(*fragment, package.productName, samples, true);
    }

    /// @brief 按已确认的块布局核对两个字段是否经片元输出使用.
    /// @pre 两个资源已由活动绑定及生成 ABI 核对.
    static std::optional<Shader::Failure> CheckDispersionInputs(const Shader::ShaderModule &fragment,
                                                               std::string_view program) noexcept
    {
        static constexpr std::array<std::pair<std::string_view, std::string_view>, 2> Inputs{{
            {"perView", "dispersionRgb"}, {"materialRows", "dispersionIorEndpoints"}}};
        for (const auto &[binding, member] : Inputs)
        {
            const auto &resource = *std::ranges::find(fragment.resources, binding, &Shader::ResourceReflection::name);
            const auto &fields = resource.buffer.fields;
            const auto field = std::ranges::find(fields, member, &Shader::FieldLayout::name);
            if (field != fields.end())
            {
                const Shader::BufferMemberRead read{{resource.set, resource.binding},
                    static_cast<std::uint32_t>(field - fields.begin())};
                if (std::ranges::find(fragment.bufferMemberReads, read) != fragment.bufferMemberReads.end())
                {
                    continue;
                }
            }
            Core::BoundedText issue(program);
            issue.Append(" - ");
            issue.Append(fragment.sourcePath);
            issue.Append(" [fragment]: missing buffer read reaching fragment output: ");
            issue.Append(binding);
            issue.Append(".");
            issue.Append(member);
            return Shader::Failure{Shader::ErrorCode::InterfaceMismatch, {.description = issue}};
        }
        return std::nullopt;
    }

    /// @brief 用各角色的附件位置与绑定配方核对包中已验证的活动反射.
    /// 冷包在创建设备程序前检查. 热重载在建立候选表前检查全部角色, 包括本帧没有绘制的角色.
    static std::optional<Shader::Failure> CheckStaticForwardResources(const Shader::ShaderPackage &package,
                                                                    ProductShader colorRole) noexcept
    {
        if (IsDeferredLighting(colorRole))
        {
            if (const auto failure = CheckDeferredResources(package, colorRole))
            {
                return failure;
            }
            return CheckReflectionSampling(package, colorRole);
        }
        // 基础角色确定材质与几何接口. 片元的屏幕读项及其 sampler 配对仍用完整颜色角色核对.
        const auto role = Shader::BaseOpaqueColor(colorRole);
        auto groups = OpaqueProgramResources(role);
        std::array<std::string_view, 13> screenResources{};
        Shader::ExpectedActiveResources screenGroup{};
        if (Shader::IsScreenColor(colorRole))
        {
            // 基础角色决定材质与 Froxel 输入. 派生角色另在片元 PerPass 组读取可见性或过滤后的反射.
            screenGroup = ScreenColorResources(groups.front(), colorRole, screenResources);
            groups = std::span(&screenGroup, 1);
        }
        const bool perPass = std::ranges::any_of(groups, [](const auto &group) { return group.set == 3; });
        const bool froxels = IsFroxelProgram(role);
        const bool iorSpecular = Shader::IsIorSpecularProgram(role);
        const bool clearcoat = Shader::UsesClearcoatFrame(role);
        const bool sheen = Shader::IsSheenProgram(role);
        const bool anisotropy = Shader::IsAnisotropyProgram(role);
        const bool iridescence = Shader::IsIridescenceProgram(role);
        const bool refraction = Shader::IsRefractionProgram(role);
        const bool volume = Shader::IsVolumeProgram(role);
        const bool extendedColor = iorSpecular || clearcoat || sheen || anisotropy || iridescence || refraction;
        const bool aux = role == ProductShader::StaticSurfaceAux || IsScreenGeometry(role);
        const auto attachments = SurfaceAttachments(role);
        for (const auto &module : package.modules)
        {
            const bool fragment = module.stage == Shader::Stage::Fragment;
            if (extendedColor)
            {
                // 完整颜色配方保留两套 UV 及表面和照明插值. 清漆传独立切线, 体积传实例的三轴列长.
                static constexpr std::array<std::string_view, 7> Attributes{
                    "aPosition", "aNormal", "aColor", "aUv0", "aUv1", "aTangent", "aCoatTangent"};
                std::array<std::string_view, 10> varyingsForRole{
                    "vColor", "vUv0", "vUv1", "vNormal", "vTangent", "vLightingAnchor", "vLightingOffsetHigh",
                    "vLightingOffsetLow", "vMaterialRow", "vCoatTangent"};
                if (volume)
                {
                    varyingsForRole.back() = "vVolumeScale";
                }
                const auto attributes = std::span(Attributes).first(Attributes.size() - (clearcoat ? 0u : 1u));
                const auto varyings = std::span(varyingsForRole).first(varyingsForRole.size() -
                    (clearcoat || volume ? 0u : 1u));
                if (const auto failure = CheckLayerIo(module, fragment ? varyings : attributes,
                                                      package.productName, true, iridescence || refraction))
                {
                    return failure;
                }
                if (!fragment)
                {
                    // 生成顶点接口还保留未被片元消费的声明. 传递到片元的集合由上方的活动输入检查限定.
                    if (const auto failure = CheckLayerIo(module, varyings, package.productName, false))
                    {
                        return failure;
                    }
                }
                if (anisotropy)
                {
                    // 世界空间两轴由顶点写出并在片元插值. 两端分别检查, 以便将缺项定位到对应阶段.
                    static constexpr std::array<std::string_view, 2> DirectionFrame{
                        "vAnisotropyTangent", "vAnisotropyBitangent"};
                    if (const auto failure = CheckLayerIo(module, DirectionFrame, package.productName, fragment))
                    {
                        return failure;
                    }
                }
            }
            if (fragment)
            {
                // 活动输出按 location 排序且类型已由共享 ABI 核对. 角色决定从 0 开始实际绑定几个附件.
                const std::size_t count = attachments.empty()
                    ? (IsDepthRole(role) ? 0u : 1u + std::size_t(Shader::IsTaaMarker(colorRole))) : attachments.size();
                if (module.outputs.size() != count)
                {
                    return Shader::Failure{Shader::ErrorCode::InterfaceMismatch, {.description = Core::BoundedText(
                        "Active fragment output count conflicts with this role's color attachments")}};
                }
                for (std::size_t location = 0; location < count; ++location)
                {
                    if (module.outputs[location].location != location)
                    {
                        return Shader::Failure{Shader::ErrorCode::InterfaceMismatch, {.description = Core::BoundedText(
                            "Active fragment output location conflicts with this role's color attachments")}};
                    }
                }
            }
            const auto unexpected = std::ranges::find_if(module.resources, [&](const auto &resource)
            {
                // 生成 ABI 已核对各槽的类型和允许阶段. 此处确认此角色确有对应布局及图绑定.
                switch (resource.set)
                {
                case 0:
                    if (aux && fragment)
                    {
                        return true;
                    }
                    return !(froxels && fragment) && (resource.kind != Shader::ResourceKind::ConstantBuffer ||
                                                       resource.slot != 0 || resource.name != "perView");
                case 1: return fragment;
                case 2: return false;
                case 3: return !fragment || !perPass;
                default: return true;
                }
            });
            if (unexpected != module.resources.end())
            {
                Core::BoundedText issue(module.sourcePath);
                issue.Append(": active resource has no binding for this Forward role: ");
                issue.Append(unexpected->name);
                return Shader::Failure{Shader::ErrorCode::InterfaceMismatch, {.description = issue}};
            }
        }
        // 几何位置依赖 View 变换及对象和实例行, 即使冷包从未在当前帧创建原生 Pipeline.
        static constexpr std::array<std::string_view, 1> View{"perView"};
        static constexpr std::array<std::string_view, 2> Renderable{"objectRows", "drawInstances"};
        static constexpr std::array vertex{
            Shader::ExpectedActiveResources{Shader::Stage::Vertex, 0, View},
            Shader::ExpectedActiveResources{Shader::Stage::Vertex, 1, Renderable}};
        if (const auto failure = Shader::CheckActiveResources(package, vertex))
        {
            return failure;
        }
        // 各角色的 set 2 分别核对顶点与片元. Aux 顶点用材质行变换法线贴图的切线框架,
        // 片元只允许覆盖, 粗糙度和法线所用的槽. 完整颜色角色还读取 b0, Froxel 颜色另读四个网格块.
        const bool limitedMaterial = std::ranges::any_of(groups, [](const auto &group) { return group.set == 2; });
        if (!limitedMaterial || aux)
        {
            // 法线 UV 基底由颜色顶点入口从材质行取得, 此处独立于片元的完整材质配方核对.
            static constexpr std::array<std::string_view, 1> VertexMaterial{"materialRows"};
            const Shader::ExpectedActiveResources material{Shader::Stage::Vertex, 2, VertexMaterial};
            if (const auto failure = Shader::CheckActiveResources(package, std::span(&material, 1)))
            {
                return failure;
            }
        }
        if (!limitedMaterial)
        {
            // 完整颜色共用材质诊断及受光入口. 基色的纹理 alpha 与数值因子共同决定 MASK 覆盖.
            static constexpr std::array<std::string_view, 11> ColorMaterial{
                "materialRows", "baseColorImage", "baseColorSampler", "metallicRoughnessImage",
                "metallicRoughnessSampler", "normalImage", "normalSampler", "occlusionImage",
                "occlusionSampler", "emissiveImage", "emissiveSampler"};
            static constexpr auto withSamples = []<std::size_t N, std::size_t M>(
                const std::array<std::string_view, N> &base, const std::array<MaterialSampleNames, M> &samples)
            {
                std::array<std::string_view, N + 2 * M> all{};
                auto next = std::ranges::copy(base, all.begin()).out;
                for (const auto &names : samples)
                {
                    next = std::ranges::copy(names, next).out;
                }
                return all;
            };
            // 扩展颜色片元即使绘制无贴图的实例也使用同一结构角色.
            static constexpr auto IorSpecularMaterial = withSamples(ColorMaterial, SpecularSamples);
            static constexpr auto ClearcoatMaterial = []
            {
                constexpr std::array<std::string_view, 6> extra{"clearcoatImage", "clearcoatSampler",
                    "clearcoatRoughnessImage", "clearcoatRoughnessSampler", "clearcoatNormalImage",
                    "clearcoatNormalSampler"};
                std::array<std::string_view, IorSpecularMaterial.size() + extra.size()> all{};
                std::ranges::copy(IorSpecularMaterial, all.begin());
                std::ranges::copy(extra, all.begin() + IorSpecularMaterial.size());
                return all;
            }();
            static constexpr auto withSheen = []<std::size_t N>(const std::array<std::string_view, N> &base)
            {
                constexpr std::array<std::string_view, 4> extra{
                    "sheenColorImage", "sheenColorSampler", "sheenRoughnessImage", "sheenRoughnessSampler"};
                std::array<std::string_view, N + extra.size()> all{};
                std::ranges::copy(base, all.begin());
                std::ranges::copy(extra, all.begin() + N);
                return all;
            };
            static constexpr auto SheenMaterial = withSheen(IorSpecularMaterial);
            static constexpr auto SheenClearcoatMaterial = withSheen(ClearcoatMaterial);
            static constexpr auto AnisotropyMaterial = []
            {
                std::array<std::string_view, IorSpecularMaterial.size() + 2> all{};
                std::ranges::copy(IorSpecularMaterial, all.begin());
                all[IorSpecularMaterial.size()] = "anisotropyImage";
                all.back() = "anisotropySampler";
                return all;
            }();
            // 薄膜角色可在运行时选择 IOR/specular 基底. 四个薄膜名称对应两个图像和两个 sampler.
            static constexpr auto IridescenceMaterial = withSamples(IorSpecularMaterial, IridescenceSamples);
            static constexpr auto IridescenceClearcoatMaterial = withSamples(ClearcoatMaterial, IridescenceSamples);
            static constexpr auto RefractionMaterial = withSamples(IorSpecularMaterial, TransmissionSamples);
            static constexpr auto VolumeMaterial = withSamples(RefractionMaterial, VolumeSamples);
            std::span<const std::string_view> material = ColorMaterial;
            if (iridescence)
            {
                material = clearcoat ? std::span<const std::string_view>(IridescenceClearcoatMaterial) :
                                       std::span<const std::string_view>(IridescenceMaterial);
            }
            else if (sheen)
            {
                material = clearcoat ? std::span<const std::string_view>(SheenClearcoatMaterial) :
                                       std::span<const std::string_view>(SheenMaterial);
            }
            else if (clearcoat)
            {
                material = ClearcoatMaterial;
            }
            else if (anisotropy)
            {
                material = AnisotropyMaterial;
            }
            else if (iorSpecular)
            {
                material = IorSpecularMaterial;
            }
            else if (refraction)
            {
                material = volume ? std::span<const std::string_view>(VolumeMaterial) :
                                    std::span<const std::string_view>(RefractionMaterial);
            }
            const std::array color{
                Shader::ExpectedActiveResources{Shader::Stage::Fragment, 0,
                    froxels ? std::span<const std::string_view>(FroxelViewResources) :
                              std::span<const std::string_view>(View)},
                Shader::ExpectedActiveResources{Shader::Stage::Fragment, 2, material}};
            if (const auto failure = Shader::CheckActiveResources(package, color))
            {
                return failure;
            }
            if (extendedColor)
            {
                const auto fragment = std::ranges::find(package.modules, Shader::Stage::Fragment,
                                                        &Shader::ShaderModule::stage);
                if (const auto failure = CheckMaterialSamplePairs(*fragment, package.productName, SpecularSamples))
                {
                    return failure;
                }
                if (iridescence)
                {
                    if (const auto failure = CheckMaterialSamplePairs(*fragment, package.productName, IridescenceSamples))
                    {
                        return failure;
                    }
                }
                if (refraction)
                {
                    if (const auto failure = CheckMaterialSamplePairs(*fragment, package.productName, TransmissionSamples))
                    {
                        return failure;
                    }
                }
                if (volume)
                {
                    if (const auto failure = CheckMaterialSamplePairs(*fragment, package.productName, VolumeSamples))
                    {
                        return failure;
                    }
                    if (const auto failure = CheckDispersionInputs(*fragment, package.productName))
                    {
                        return failure;
                    }
                }
            }
        }
        if (const auto failure = Shader::CheckActiveResources(package, groups))
        {
            return failure;
        }
        if (refraction)
        {
            // set 3 的资源名已在上一步核对, 此处再验证背景和专用 sampler 在片元 IR 中成对使用.
            const auto fragment = std::ranges::find(package.modules, Shader::Stage::Fragment,
                                                    &Shader::ShaderModule::stage);
            return CheckMaterialSamplePairs(*fragment, package.productName, RefractionSamples);
        }
        return CheckReflectionSampling(package, colorRole);
    }

    /// @brief 按角色校验深度, 混合 MRT 和类型化预览的活动资源及唯一颜色输出. 热重载也检查未选中的角色.
    static std::optional<Shader::Failure> CheckSurfacePreviewResources(const Shader::ShaderPackage &package,
                                                                       ProductShader role) noexcept
    {
        using Stage = Shader::Stage;
        using Kind = Shader::ResourceKind;
        const bool depth = role == ProductShader::SurfaceDepthPreview;
        // 深度转换也使用范围常量. 活动集校验可在创建原生程序前拒绝只取 D32 的旧配方.
        static constexpr std::array<std::string_view, 2> Depth{"previewDepth", "previewControls"};
        static constexpr std::array<std::string_view, 5> GBuffer{
            "previewG0", "previewG1", "previewG2", "previewG3", "previewControls"};
        // 三种类型化程序共用 ABI, 每个片元入口只应激活映射常量和对应槽的一张纹理.
        constexpr std::array<std::string_view, 3> inputs{"typedValidity", "typedEnvironment", "typedShadow"};
        const bool typed = IsTypedPreview(role);
        const std::array<std::string_view, 2> typedNames{"typedPreviewMapping", typed ? inputs[TypedPreviewSlot(role)] : ""};
        const auto names = typed ? std::span<const std::string_view>(typedNames) :
            depth ? std::span<const std::string_view>(Depth) : std::span<const std::string_view>(GBuffer);
        const std::array expected{Shader::ExpectedActiveResources{Stage::Vertex, 0, {}},
                                  Shader::ExpectedActiveResources{Stage::Fragment, 0, names}};
        if (const auto failure = Shader::CheckActiveResources(package, expected))
        {
            return failure;
        }
        // 两种片元都按像素取数, 全屏顶点无需向片元传插值量. 输出须匹配 UI 颜色目标.
        for (const auto &module : package.modules)
        {
            const bool fragment = module.stage == Stage::Fragment;
            if (!module.inputs.empty() || (fragment ? (module.outputs.size() != 1 ||
                module.outputs.front().location != 0 || module.outputs.front().type != "float4") : !module.outputs.empty()))
            {
                return Shader::Failure{Shader::ErrorCode::InterfaceMismatch, {.description = Core::BoundedText(
                    "Surface preview requires fullscreen IO and one float4 color output at location 0")}};
            }
            for (const auto &resource : module.resources)
            {
                const auto kind = resource.name == "previewG3" || resource.name == "typedValidity" ? Kind::Texture2DUInt :
                    resource.name == "previewControls" || resource.name == "typedPreviewMapping" ? Kind::ConstantBuffer :
                    resource.name == "typedShadow" ? Kind::Texture2DArray : Kind::Texture2D;
                if (resource.kind != kind || resource.set != 0)
                {
                    Core::BoundedText detail("Surface preview has an incompatible active resource: ");
                    detail.Append(resource.name);
                    return Shader::Failure{Shader::ErrorCode::InterfaceMismatch, {.description = detail}};
                }
            }
        }
        return std::nullopt;
    }

    /// @brief 景深的冷包和热重载均核对空间阶段实际使用的输入和颜色附件.
    static std::optional<Shader::Failure> CheckDepthOfFieldResources(const Shader::ShaderPackage &package,
                                                                    ProductShader role) noexcept
    {
        using Shader::Stage;
        const auto &phase = PostProcess::DepthOfFieldPhaseFor(role);
        constexpr auto &textures = PostProcess::DepthOfFieldTextureNames;
        std::array<std::string_view, textures.size() + 1> resources{"dofControls"};
        std::size_t count = 1;
        for (std::uint32_t slot = 0; slot < textures.size(); ++slot)
        {
            if (phase.Reads(slot))
            {
                resources[count++] = textures[slot];
            }
        }
        const std::array expected{Shader::ExpectedActiveResources{Stage::Vertex, 0, {}},
            Shader::ExpectedActiveResources{Stage::Fragment, 0, std::span(resources).first(count)}};
        if (const auto failure = Shader::CheckActiveResources(package, expected))
        {
            return failure;
        }
        const auto targets = std::ranges::count_if(phase.targets,
            [](auto target) { return target.format != RHI::Format::UNKNOWN; });
        for (const auto &module : package.modules)
        {
            const auto outputCount = module.stage == Stage::Fragment ? std::size_t(targets) : 0;
            if (!module.inputs.empty() || module.outputs.size() != outputCount)
            {
                return Shader::Failure{Shader::ErrorCode::InterfaceMismatch,
                    {.description = Core::BoundedText("DoF fullscreen attachment count does not match the role")}};
            }
            for (std::size_t index = 0; index < outputCount; ++index)
            {
                if (module.outputs[index].location != index || module.outputs[index].type != "float4")
                {
                    return Shader::Failure{Shader::ErrorCode::InterfaceMismatch,
                        {.description = Core::BoundedText("DoF requires consecutive float4 fragment outputs")}};
                }
            }
        }
        return std::nullopt;
    }

    /// @brief 按全屏角色核对活动资源及片元输出.
    static std::optional<Shader::Failure> CheckScreenImageResources(const Shader::ShaderPackage &package,
                                                                    ProductShader role) noexcept
    {
        using Stage = Shader::Stage;
        using Kind = Shader::ResourceKind;
        if (Shader::IsDepthOfField(role))
        {
            return CheckDepthOfFieldResources(package, role);
        }
        if (Shader::IsTaaResolve(role))
        {
            constexpr std::array textures{"currentColor", "currentDepth", "currentReactive", "historyColor",
                                          "historyDepth", "historyValidity"};
            std::array<std::string_view, textures.size() + 1> resources{"taaControls"};
            std::size_t count = 1;
            for (std::uint32_t slot = 0; slot < textures.size(); ++slot)
            {
                if (TaaTextureActive(role, slot))
                {
                    resources[count++] = textures[slot];
                }
            }
            const std::array expected{Shader::ExpectedActiveResources{Stage::Vertex, 0, {}},
                Shader::ExpectedActiveResources{Stage::Fragment, 0, std::span(resources).first(count)}};
            if (const auto failure = Shader::CheckActiveResources(package, expected))
            {
                return failure;
            }
            for (const auto &module : package.modules)
            {
                const bool fragment = module.stage == Stage::Fragment;
                if (!module.inputs.empty() || (fragment ? (module.outputs.size() != 2 ||
                    module.outputs[0].location != 0 || module.outputs[0].type != "float4" ||
                    module.outputs[1].location != 1 || module.outputs[1].type != "uint32") : !module.outputs.empty()))
                {
                    return Shader::Failure{Shader::ErrorCode::InterfaceMismatch,
                        {.description = Core::BoundedText("TAA requires fullscreen HDR and integer validity outputs")}};
                }
            }
            return std::nullopt;
        }
        const auto inputs = ScreenImageInputs(role);
        std::array<std::string_view, 10> names{};
        std::size_t size = 0;
        if (Shader::IsBloom(role))
        {
            names[size++] = "bloomControls";
            names[size++] = "sourceColor";
            if (Shader::BloomUsesCoarseColor(role))
            {
                names[size++] = "coarseColor";
            }
        }
        if (inputs.controls)
        {
            names[size++] = "screenControls";
        }
        if (inputs.previewControls)
        {
            names[size++] = "screenPreview";
        }
        if (inputs.depth)
        {
            names[size++] = "screenDepth";
        }
        if (inputs.surface)
        {
            names[size++] = role == ProductShader::HeightFog ? "screenColor" : "screenSurface";
        }
        if (inputs.flags)
        {
            names[size++] = "screenFlags";
        }
        if (inputs.aoControls)
        {
            names[size++] = "aoControls";
        }
        if (inputs.visibility)
        {
            names[size++] = "screenVisibility";
        }
        if (inputs.contactControls)
        {
            names[size++] = "contactControls";
        }
        if (inputs.reflectionHistory)
        {
            names[size++] = "reflectionControls";
            names[size++] = "historyColor";
            names[size++] = "historyDepth";
        }
        const std::array expected{Shader::ExpectedActiveResources{Stage::Vertex, 0, {}},
            Shader::ExpectedActiveResources{Stage::Fragment, 0, std::span(names).first(size)}};
        if (const auto failure = Shader::CheckActiveResources(package, expected))
        {
            return failure;
        }
        for (const auto &module : package.modules)
        {
            const bool fragment = module.stage == Stage::Fragment;
            if (!module.inputs.empty() || (fragment ? (module.outputs.size() != 1 ||
                module.outputs.front().location != 0 || module.outputs.front().type != "float4") : !module.outputs.empty()))
            {
                return Shader::Failure{Shader::ErrorCode::InterfaceMismatch,
                    {.description = Core::BoundedText("Screen input role requires fullscreen IO and one float4 output")}};
            }
            for (const auto &resource : module.resources)
            {
                const auto kind = resource.name == "screenFlags" ? Kind::Texture2DUInt :
                    (resource.name == "bloomControls" || resource.name == "screenControls" ||
                     resource.name == "screenPreview" || resource.name == "aoControls" ||
                     resource.name == "contactControls" || resource.name == "reflectionControls") ?
                        Kind::ConstantBuffer : Kind::Texture2D;
                if (resource.set != 0 || resource.kind != kind)
                {
                    return Shader::Failure{Shader::ErrorCode::InterfaceMismatch,
                        {.description = Core::BoundedText("Screen input role has an incompatible binding")}};
                }
            }
        }
        return std::nullopt;
    }

    /// @brief 同 ABI, 源和活动绑定可对应不同结构值. 产品名来自编译前已核对的目录项.
    static std::optional<Shader::Failure> CheckProductRole(const Shader::ShaderPackage &package,
                                                          const Shader::ProductProgram &program) noexcept
    {
        if (package.productName == program.name)
        {
            return std::nullopt;
        }
        Core::BoundedText issue("Package product role mismatch. Expected ");
        issue.Append(program.name);
        issue.Append(", found ");
        issue.Append(package.productName.empty() ? std::string_view("no product identity") : package.productName);
        return Shader::Failure{Shader::ErrorCode::InterfaceMismatch, {.description = issue}};
    }

    ProductProgramResult LoadProductProgram(RHI::Device &device, ProductShader role,
        const std::filesystem::path &path, const Shader::ProductPackages &packages, std::string_view abi,
        std::span<const Shader::ExpectedActiveResources> expected)
    {
        const auto *program = Shader::FindProductProgram(role);
        assert(program);
        const auto vertex = "Source/" + std::string(program->vertex);
        const auto fragment = "Source/" + std::string(program->fragment);
        using Shader::ErrorCode;
        const auto create = [&](const Shader::ShaderPackage &package) -> ProductProgramResult
        {
            if (const auto failure = CheckProductRole(package, *program))
            {
                return ProductProgramFailure{*failure, true};
            }
            if (abi == StaticAbi::AbiHash && package.abiHash == abi)
            {
                if (const auto failure = CheckStaticForwardResources(package, role))
                {
                    return ProductProgramFailure{*failure, true};
                }
            }
            if (IsSurfacePreview(role) && package.abiHash == abi)
            {
                if (const auto failure = CheckSurfacePreviewResources(package, role))
                {
                    return ProductProgramFailure{*failure, true};
                }
            }
            if (IsScreenImage(role) && package.abiHash == abi)
            {
                if (const auto failure = CheckScreenImageResources(package, role))
                {
                    return ProductProgramFailure{*failure, true};
                }
            }
            auto created = Shader::CreateRhiProgram(device, package, abi, expected, fragment, vertex);
            if (const auto *failure = std::get_if<Shader::Failure>(&created))
            {
                // 阶段, 源入口和接口的核对先于原生创建. 设备或资源失败仍交推进边界处理.
                const bool rejectsRole = failure->code == ErrorCode::InterfaceMismatch ||
                                         failure->code == ErrorCode::UnsupportedProfile;
                return ProductProgramFailure{*failure, rejectsRole};
            }
            return std::get<Shader::RhiProgram>(std::move(created));
        };
        if (const auto &package = packages[std::size_t(role)]; package)
        {
            return create(*package);
        }
        const auto loaded = Shader::ReadPackage(path, abi);
        if (const auto *failure = std::get_if<Shader::Failure>(&loaded))
        {
            // 打开, 长度和包内容检查针对该角色共用的磁盘输入. 内存不足和系统失败仍结束本次推进.
            const bool rejectsRole = failure->code != ErrorCode::OutOfMemory && failure->code != ErrorCode::SystemFailure;
            return ProductProgramFailure{*failure, rejectsRole, rejectsRole ? path : std::filesystem::path{}};
        }
        auto result = create(std::get<Shader::ShaderPackage>(loaded));
        if (auto *failure = std::get_if<ProductProgramFailure>(&result); failure && failure->rejectsRole)
        {
            failure->coldFile = path;
        }
        return result;
    }

    /// @brief CPU 包级准入已拒绝该角色的程序. 更换固定状态槽无法修复同一个包.
    struct ShaderPackageRejection
    {
        Core::BoundedText description;
        std::filesystem::path coldFile;
    };

    void RejectProductProgram(std::string_view roleName, const ProductProgramFailure &failure)
    {
        Core::BoundedText description(roleName);
        description.Append(": ");
        description.Append(failure.cause.context.description.View());
        if (failure.rejectsRole)
        {
            throw ShaderPackageRejection{description, failure.coldFile};
        }
        throw ForwardFailure{ViewSettingReason::ScenePipelineUnavailable, description};
    }

    // 只查询指定代已有的句柄. 显示槽按目标格式选择, 几何槽按阶段和固定状态选择.
    static RHI::GraphicsPipelineHandle FindPipeline(const ForwardShaderGeneration &generation,
                                                    ShaderPipelineRequest key) noexcept
    {
        if (PostProcess::DisplayDevice::IsRole(key.role))
        {
            return generation.display[PostProcess::DisplayDevice::ProgramIndex(key.role)].variants[key.variant];
        }
        return generation.programs.FindPipeline(key);
    }

    // 失败记录已经按本帧需求裁剪. 包级拒绝覆盖同角色的所有槽, 其它失败匹配对应原生键.
    static const ShaderPreparationFailure *FindFailure(std::span<const ShaderPreparationFailure> failures,
                                                       ShaderPipelineRequest key) noexcept
    {
        const auto found = std::ranges::find_if(failures, [key](const auto &failure) {
            return failure.role == key.role && (!failure.variant || failure.variant == key.variant);
        });
        return found == failures.end() ? nullptr : &*found;
    }

    RHI::GraphicsPipelineHandle ForwardDevice::RequestShader(ShaderPipelineRequest key)
    {
        shaderDemand.Add(key);
        if (auto handle = FindPipeline(*activeShaders, key))
        {
            ++shaderStatistics.nativeHits;
            return handle;
        }
        if (const auto *failure = FindFailure(activeFailures, key))
        {
            Reject(ViewSettingReason::ScenePipelineUnavailable, failure->text.View());
        }
        return {};
    }

    // 路径切换和可选效果都按请求键查询. 先看当前源码修订, 再查活动代的拒绝和 Pipeline.
    // 返回值自持角色和正文, 后续重试即使移除设备端的失败记录, 已交付的原因仍可独立读取.
    std::optional<ForwardFailure> ForwardDevice::CheckSwitchShader(ShaderPipelineRequest key) const noexcept
    {
        const std::span<const ShaderPreparationFailure> source = sourceFailure
            ? std::span(&*sourceFailure, 1) : std::span<const ShaderPreparationFailure>{};
        const auto describe = [&](ViewSettingReason reason, std::string_view message)
        {
            const auto *program = Shader::FindProductProgram(key.role);
            Core::BoundedText text(program->name);
            text.Append(": ");
            // 冷包拒绝可能已由 RejectProductProgram 带上同名角色, 原生或源码失败则可能只有正文.
            if (message.starts_with(text.View()))
            {
                text.Assign(message);
            }
            else
            {
                text.Append(message);
            }
            return ForwardFailure{reason, text};
        };
        if (const auto *failure = FindFailure(source, key))
        {
            return describe(ViewSettingReason::ScenePipelineUnavailable, failure->text.View());
        }
        if (sourcePending && (!candidateShaders ||
            candidateInput->packages[std::size_t(key.role)]->contentHash !=
                activeShaders->programs.ProgramContent(key.role)))
        {
            // 只约束实际要切入的程序. 已接受策略仍可从活动表直接取句柄.
            return describe(ViewSettingReason::ShaderPending, "Waiting for the current Shader source");
        }
        if (const auto *failure = FindFailure(activeFailures, key))
        {
            return describe(ViewSettingReason::ScenePipelineUnavailable, failure->text.View());
        }
        if (!FindPipeline(*activeShaders, key))
        {
            return describe(ViewSettingReason::ShaderPending, "Waiting for the prepared pipeline variant");
        }
        return std::nullopt;
    }

    bool ForwardDevice::RequestDisplay(const ViewLayouts &layouts, DisplaySettings settings)
    {
        const auto requests = PostProcess::DisplayDevice::SelectStages(layouts, settings);
        for (const auto key : requests.Stages())
        {
            shaderDemand.Add(key);
        }
        bool ready = true;
        for (const auto key : requests.Stages())
        {
            if (FindPipeline(*activeShaders, key))
            {
                ++shaderStatistics.nativeHits;
            }
            else if (const auto *failure = FindFailure(activeFailures, key))
            {
                Reject(ViewSettingReason::ScenePipelineUnavailable, failure->text.View());
            }
            else
            {
                ready = false;
            }
        }
        return ready;
    }

    // 以正在运行的 C++ 消费者所编入的接口为准, 相同接口名的多个程序角色共用这一项检查.
    static std::string_view ConsumerAbi(ProductShader role) noexcept
    {
        namespace Generated = Shader::Generated;
        if (role == ProductShader::HeightFog)
        {
            return Generated::HeightFog::AbiHash;
        }
        if (Shader::IsTaaResolve(role))
        {
            return Generated::Taa::AbiHash;
        }
        if (Shader::IsDepthOfField(role))
        {
            return Generated::DepthOfField::AbiHash;
        }
        if (Shader::IsBloom(role))
        {
            return Generated::Bloom::AbiHash;
        }
        if (IsScreenImage(role))
        {
            return Generated::ScreenSpace::AbiHash;
        }
        switch (role)
        {
        case ProductShader::ForwardSky: return Generated::ForwardSky::AbiHash;
        case ProductShader::ForwardDisplay: return Generated::ForwardDisplay::AbiHash;
        case ProductShader::EditorOverlay: return Generated::EditorOverlay::AbiHash;
        case ProductShader::StaticViewportPick: return Generated::StaticViewportPick::AbiHash;
        case ProductShader::PickIcons: return Generated::PickIcons::AbiHash;
        case ProductShader::PlacementSample: return Generated::PlacementSample::AbiHash;
        case ProductShader::DisplayColorGrading:
        case ProductShader::DisplayFxaa:
        case ProductShader::DisplayScale: return Generated::DisplayPost::AbiHash;
        case ProductShader::SurfaceDepthPreview:
        case ProductShader::SurfaceGBufferPreview: return Generated::SurfacePreview::AbiHash;
        case ProductShader::TaaValidityPreview:
        case ProductShader::EnvironmentFacePreview:
        case ProductShader::ShadowLayerPreview: return Generated::TypedPreview::AbiHash;
        default: return StaticAbi::AbiHash;
        }
    }

    // 按目录顺序寻找需求中的下一个缺口. 活动代跳过已拒的角色或单键, 候选代按自己的包和表重新核对.
    static std::optional<ShaderPipelineRequest> NextMissing(const ShaderDemand &demand,
        const ForwardShaderGeneration &generation, std::span<const ShaderPreparationFailure> rejected = {}) noexcept
    {
        std::optional<ShaderPipelineRequest> optional, retry;
        for (const auto &program : Shader::ProductPrograms())
        {
            for (std::size_t variant = 0; variant < GeometryPipelineSlots; ++variant)
            {
                const ShaderPipelineRequest key{program.key.role, variant};
                if (demand.Contains(key) && !FindPipeline(generation, key))
                {
                    if (const auto *failure = FindFailure(rejected, key))
                    {
                        // 冷包复探使用其它新需求满足后的剩余额度, 等待期间继续交付原拒绝原因.
                        if (!retry && failure->file && failure->file->retry)
                        {
                            retry = key;
                        }
                        continue;
                    }
                    if (demand.Required(key))
                    {
                        return key;
                    }
                    if (!optional)
                    {
                        optional = key;
                    }
                }
            }
        }
        return optional ? optional : retry;
    }

    // 按 RHI Pipeline 句柄指向的对象去重, 将 Active, 候选及仍被帧持有的旧代合计为设备占用.
    static std::size_t CountPipelines(ForwardDevice &device) noexcept
    {
        // 同一句柄可在多张表中出现. 装配时按所有表的槽数预留, 收集完成后才按唯一对象计费.
        auto &handles = device.countedPipelines;
        handles.clear();
        const auto add = [&](const ForwardShaderGeneration &generation) {
            const auto insert = [&](const auto &handle) {
                if (handle)
                {
                    assert(handles.size() < handles.capacity());
                    handles.push_back(handle.Get());
                }
            };
            for (const auto &pipeline : generation.programs.pipelines)
            {
                insert(pipeline);
            }
            insert(generation.programs.skyPipeline);
            for (const auto &stage : generation.display)
            {
                for (const auto &pipeline : stage.variants)
                {
                    insert(pipeline);
                }
            }
        };
        add(*device.activeShaders);
        if (device.candidateShaders)
        {
            add(*device.candidateShaders);
        }
        for (const auto &entry : device.retiredShaders)
        {
            if (const auto generation = entry.lock())
            {
                add(*generation);
            }
        }
        std::ranges::sort(handles, std::less{});
        const auto count = static_cast<std::size_t>(std::ranges::unique(handles).begin() - handles.begin());
        handles.clear();
        return count;
    }

    /// @brief 用包摘要和角色的固定配方确定原生对象身份. 两张表共享设备的固定绑定布局.
    static bool ReusePipeline(ForwardShaderGeneration &target, const ForwardShaderGeneration &source,
                              const Shader::ProductPackages &packages, ShaderPipelineRequest key)
    {
        assert(target.device == source.device && target.driver.View() == source.driver.View());
        const auto &package = packages[std::size_t(key.role)];
        if (!PostProcess::DisplayDevice::IsRole(key.role))
        {
            const auto content = package ? std::string_view(package->contentHash)
                                        : target.programs.ProgramContent(key.role);
            return !content.empty() && target.programs.ReusePipeline(source.programs, key, content);
        }
        const auto index = PostProcess::DisplayDevice::ProgramIndex(key.role);
        auto &next = target.display[index];
        const auto &current = source.display[index];
        const auto content = package ? std::string_view(package->contentHash) : std::string_view(next.shaders.contentHash);
        const auto &pipeline = current.variants[key.variant];
        if (!pipeline || current.shaders.contentHash != content)
        {
            return false;
        }
        if (!next.shaders.vertex)
        {
            auto shaders = current.shaders;
            next.shaders = std::move(shaders);
        }
        next.variants[key.variant] = pipeline;
        return true;
    }

    // 先查本轮另一张表, 再借用仍由帧持有的旧表. 只接续兼容对象, 不延长旧表的寿命.
    static bool ReuseLivePipeline(const ForwardDevice &device, ForwardShaderGeneration &target,
        const Shader::ProductPackages &packages, const ForwardShaderGeneration *other, ShaderPipelineRequest key)
    {
        if (other && ReusePipeline(target, *other, packages, key))
        {
            return true;
        }
        for (const auto &entry : device.retiredShaders)
        {
            if (const auto retired = entry.lock(); retired && ReusePipeline(target, *retired, packages, key))
            {
                return true;
            }
        }
        return false;
    }

    /// @brief 在跨帧设备预检前核对所有包的 CPU 合同和设备表归属.
    static void CheckCandidatePackages(const ForwardDevice &device, std::optional<ShaderPipelineRequest> &checking)
    {
        const auto &result = *device.candidateInput;
        const auto &active = *device.activeShaders;
        for (const auto &program : Shader::ProductPrograms())
        {
            const auto role = program.key.role;
            const auto &package = result.packages[std::size_t(role)];
            const auto abi = ConsumerAbi(role);
            if (!package || package->abiHash != abi)
            {
                checking = ShaderPipelineRequest{role, 0};
                Reject(ViewSettingReason::ScenePipelineUnavailable,
                       "Candidate Shader ABI does not match the interface compiled into the running renderer");
            }
            if (const auto failure = CheckProductRole(*package, program))
            {
                checking = ShaderPipelineRequest{role, 0};
                Reject(ViewSettingReason::ScenePipelineUnavailable, failure->context.description.View());
            }
            if (role == ProductShader::EditorOverlay || role == ProductShader::PickIcons ||
                role == ProductShader::PlacementSample)
            {
                const auto expected = role == ProductShader::EditorOverlay ? EditorOverlayResources() :
                    role == ProductShader::PickIcons ? PickIconResources() : PlacementResources();
                if (const auto failure = Shader::CheckActiveResources(*package, expected))
                {
                    checking = ShaderPipelineRequest{role, 0};
                    Reject(ViewSettingReason::ScenePipelineUnavailable, failure->context.description.View());
                }
            }
            if (abi == StaticAbi::AbiHash || role == ProductShader::StaticViewportPick)
            {
                if (const auto failure = CheckStaticForwardResources(*package, role))
                {
                    checking = ShaderPipelineRequest{role, 0};
                    Reject(ViewSettingReason::ScenePipelineUnavailable, failure->context.description.View());
                }
            }
            if (IsSurfacePreview(role))
            {
                if (const auto failure = CheckSurfacePreviewResources(*package, role))
                {
                    checking = ShaderPipelineRequest{role, 0};
                    Reject(ViewSettingReason::ScenePipelineUnavailable, failure->context.description.View());
                }
            }
            if (IsScreenImage(role))
            {
                if (const auto failure = CheckScreenImageResources(*package, role))
                {
                    checking = ShaderPipelineRequest{role, 0};
                    Reject(ViewSettingReason::ScenePipelineUnavailable, failure->context.description.View());
                }
            }
        }
        // 原生表只可在同一设备及驱动身份接续. 角色对应的包内容, ABI 与固定描述确定表中各槽.
        if (active.device != &device.device || active.driver.View() != device.shaderDevice.View())
        {
            Reject(ViewSettingReason::ScenePipelineUnavailable, "Native Shader table belongs to a different device or driver");
        }
    }

    /// @brief 仅在所有角色完成准入后建立候选表, 继承同一身份的兼容固定状态槽.
    static void CreateCandidateTable(ForwardDevice &device)
    {
        const auto &result = *device.candidateInput;
        const auto &active = *device.activeShaders;
        auto candidate = std::make_shared<ForwardShaderGeneration>(active);
        for (const auto &program : Shader::ProductPrograms())
        {
            const auto role = program.key.role;
            const auto &hash = result.packages[std::size_t(role)]->contentHash;
            if (PostProcess::DisplayDevice::IsRole(role))
            {
                auto &display = candidate->display[PostProcess::DisplayDevice::ProgramIndex(role)];
                if (display.shaders.contentHash != hash)
                {
                    display = {};
                }
            }
            else if (candidate->programs.ProgramContent(role) != hash)
            {
                const auto &previous = device.activePackages[std::size_t(role)];
                if (!previous || previous->contentHash != hash)
                {
                    candidate->changedAt[std::size_t(role)] = active.generation + 1;
                }
                candidate->programs.ReplaceProgram(role);
            }
        }
        if (candidate->generation == (std::numeric_limits<std::uint64_t>::max)())
        {
            Reject(ViewSettingReason::ScenePipelineUnavailable, "Shader generation identities exhausted");
        }
        ++candidate->generation;
        device.candidateShaders = std::move(candidate);
    }

    /// @brief 用本轮剩余额度验证变化的叠加包及扩展受光包, 包括未选角色.
    /// 临时阶段对象在每次预检结束时释放.
    static void AdvanceCandidateAdmission(ForwardDevice &device, std::optional<ShaderPipelineRequest> &checking)
    {
        auto &input = *device.candidateInput;
        if (!input.nextBinding)
        {
            CheckCandidatePackages(device, checking);
            // 目录从叠加开始依次包含拾取及扩展颜色角色. 预算耗尽时保留当前包的游标.
            input.nextBinding = std::size_t(ProductShader::EditorOverlay);
        }

        const auto programs = Shader::ProductPrograms();
        for (auto &index = *input.nextBinding; index < programs.size(); ++index)
        {
            const auto &program = programs[index];
            if (program.key.role < ProductShader::EditorOverlay || IsScreenImage(program.key.role))
            {
                continue;
            }
            const auto &package = input.packages[index];
            const auto &previous = device.activePackages[index];
            if (previous && previous->contentHash == package->contentHash)
            {
                continue;
            }
            if (device.shaderStatistics.started >= device.shaderStatistics.budget)
            {
                // 游标仍指向尚未检查的包. 下个帧前轮次从同一角色接续.
                return;
            }

            checking = ShaderPipelineRequest{program.key.role, 0};
            const NativePreparationStep step(device.shaderStatistics);
            auto shaders = Shader::CreateRhiProgram(device.device, *package, ConsumerAbi(program.key.role), {},
                "Source/" + std::string(program.fragment), "Source/" + std::string(program.vertex));
            if (const auto *failure = std::get_if<Shader::Failure>(&shaders))
            {
                Reject(ViewSettingReason::ScenePipelineUnavailable, failure->context.description.View());
            }
            device.activeShaders->programs.CheckLightingBindings(device, program.key.role,
                                                                 std::get<Shader::RhiProgram>(shaders));
            checking.reset();
        }
        CreateCandidateTable(device);
    }

    // 只归还候选表的原生句柄. 是否保留已编译的 CPU 包, 由取消或失败的调用方决定.
    static void ReleaseCandidateTable(ForwardDevice &device) noexcept
    {
        device.shaderCacheDirty |= bool(device.candidateShaders);
        device.candidateShaders.reset();
    }

    // CPU 回执和发布前通知使用同一入口. 新修订使旧候选及旧请求的失败去重记录同时失效.
    static void ObserveShaderRequest(ForwardDevice &device, std::uint64_t request,
                                     std::optional<Shader::ReloadResult> result) noexcept
    {
        if (device.shaderStatistics.request != request)
        {
            device.shaderStatistics.request = request;
            device.sourcePending = request != 0;
            device.sourceFailure.reset();
            device.activeFailures.clear();
            device.candidateInput.reset();
            device.retryOnReselection = false;
            ReleaseCandidateTable(device);
        }
        if (result && result->request == request)
        {
            if (result->failure)
            {
                device.sourceFailure = ShaderPreparationFailure{result->failedRole, result->failure->context.description};
                device.sourceFailure->stage = ShaderFailureStage::Source;
                device.sourceFailure->report = result->failure->report;
                device.sourcePending = false;
                device.candidateInput.reset();
                device.retryOnReselection = false;
                ReleaseCandidateTable(device);
            }
            else if (device.sourcePending && !device.candidateInput)
            {
                // 每个请求只接纳一次完整输入. 重复交付同一回执会保留原生失败键的重试状态.
                const auto matched = std::ranges::equal(device.activePackages, result->packages,
                    [](const auto &current, const auto &next) {
                        return current && next && current->contentHash == next->contentHash;
                    });
                if (!matched)
                {
                    device.candidateInput.emplace(ForwardDevice::ShaderCandidateInput{std::move(result->packages), {}});
                }
                device.sourcePending = !matched;
            }
        }
    }

    // 更新面板事实时只读取准备器的表. 就绪代与最新请求的失败状态可以同时有效.
    static void UpdateShaderStatus(ForwardDevice &device) noexcept
    {
        auto &statistics = device.shaderStatistics;
        if (device.shaderCacheDirty)
        {
            statistics.inCache = CountPipelines(device);
            device.shaderCacheDirty = false;
        }
        const auto missing = NextMissing(device.shaderDemand, *device.activeShaders);
        if (statistics.demand && !missing)
        {
            statistics.active = device.activeShaders->generation;
        }
        const auto *failure = device.sourceFailure ? &*device.sourceFailure :
            device.activeFailures.empty() ? nullptr : &device.activeFailures.back();
        // 报告与本次选中的失败同源. 原生失败可能只有正文, 不能借用上一个源码请求的编译日志.
        statistics.report = failure ? failure->report : nullptr;
        if (failure)
        {
            statistics.state = ShaderPreparationState::Failed;
            statistics.role = failure->role;
            statistics.lastFailure = {failure->role, failure->variant, failure->stage};
            statistics.reason = failure->text;
        }
        else if (device.sourcePending || missing || !statistics.active)
        {
            statistics.state = ShaderPreparationState::Pending;
            const auto candidateMissing = device.candidateShaders
                ? NextMissing(device.shaderDemand, *device.candidateShaders) : std::nullopt;
            statistics.role = candidateMissing ? candidateMissing->role : missing ? missing->role : ProductShader::Count;
            if (device.candidateShaders && !candidateMissing)
            {
                statistics.reason = Core::BoundedText("Waiting for an eligible frame boundary");
            }
            else if (candidateMissing || missing)
            {
                statistics.reason = Core::BoundedText(statistics.inCache >= statistics.cacheLimit
                    ? "Waiting for native Shader cache capacity" : "Waiting for frame preparation budget");
            }
            else if (device.candidateInput)
            {
                const auto next = device.candidateInput->nextBinding;
                if (next && *next < Shader::ProductShaderCount)
                {
                    statistics.role = Shader::ProductPrograms()[*next].key.role;
                    statistics.reason = Core::BoundedText("Waiting for frame preparation budget for Shader bindings");
                }
                else
                {
                    statistics.reason = Core::BoundedText("Waiting for Shader candidate admission");
                }
            }
            else
            {
                statistics.reason = Core::BoundedText("Waiting for Shader inputs");
            }
        }
        else
        {
            statistics.state = ShaderPreparationState::Active;
            statistics.role = ProductShader::Count;
            statistics.reason.reset();
        }
        // 成功或等待会清空当前错误, 但仍要按上次的失败键判断需求, 避免把切走通道当成修复.
        const auto &last = statistics.lastFailure;
        statistics.demanded = last.role != ProductShader::Count && (last.variant ?
            device.shaderDemand.Contains({last.role, *last.variant}) : device.shaderDemand.ContainsRole(last.role));
    }

    void ForwardDevice::AdvanceShaders(std::uint64_t request, std::optional<Shader::ReloadResult> result,
                                       bool continueActive) noexcept
    {
        auto &statistics = shaderStatistics;
        if (request < statistics.request)
        {
            return;
        }
        lastShaderFailure.reset();
        statistics.started = continueActive ? statistics.started : 0;
        statistics.demand = shaderDemand.Count();
        if (!continueActive)
        {
            ObserveShaderRequest(*this, request, std::move(result));
            // 只在新的帧前轮次重算退出计划的错误. 同帧的补备不撤销首轮失败的键或额度.
            std::erase_if(activeFailures, [&](const auto &failure) {
                const bool demanded = failure.variant ? shaderDemand.Contains({failure.role, *failure.variant}) :
                                                        shaderDemand.ContainsRole(failure.role);
                if (demanded && failure.file)
                {
                    // 文件写入时间改变可提前重读. 保留时间戳的包替换由单调时钟触发重试, 等待期间沿用已有拒绝.
                    std::error_code error;
                    failure.file->retry = std::filesystem::last_write_time(failure.file->path, error) != failure.file->written ||
                                          PrepareClock::now() >= failure.file->retryAfter;
                }
                return !demanded;
            });
            if (candidateInput && sourceFailure && sourceFailure->variant)
            {
                // 先观察到失败键离开计划, 再观察到同一键重新出现, 才用保留的包重建原生表.
                const bool requested = shaderDemand.Contains({sourceFailure->role, *sourceFailure->variant});
                if (requested && retryOnReselection)
                {
                    sourceFailure.reset();
                    sourcePending = true;
                }
                retryOnReselection = !requested;
            }
        }
        if (std::erase_if(retiredShaders, [](const auto &entry) { return entry.expired(); }) || shaderCacheDirty)
        {
            statistics.inCache = CountPipelines(*this);
            shaderCacheDirty = false;
        }

        auto phase = ShaderPreparationPhase::Active;
        std::optional<ShaderPipelineRequest> key;
        const auto fail = [&](const Core::BoundedText &description) {
            lastShaderFailure = phase;
            if (phase == ShaderPreparationPhase::Active)
            {
                assert(key && activeFailures.size() < activeFailures.capacity());
                activeFailures.push_back({key->role, description, key->variant});
                return;
            }
            // 释放失败候选的原生对象. 原生键可在同一源码修订内重选, 继续借用原 CPU 结果.
            ReleaseCandidateTable(*this);
            const auto role = key ? key->role : ProductShader::Count;
            sourceFailure = ShaderPreparationFailure{role, description};
            sourceFailure->stage = phase == ShaderPreparationPhase::Candidate ?
                ShaderFailureStage::Candidate : ShaderFailureStage::Admission;
            sourcePending = false;
            if (phase == ShaderPreparationPhase::Candidate)
            {
                assert(key);
                sourceFailure->variant = key->variant;
            }
            else
            {
                candidateInput.reset();
            }
        };
        try
        {
            // 共享键优先接续仍有效的 Pipeline, 只为实际开始的准备计入额度.
            const auto advance = [&](ForwardShaderGeneration &generation, const Shader::ProductPackages &packages,
                                     const ForwardShaderGeneration *other) {
                const bool active = phase == ShaderPreparationPhase::Active;
                using Failures = std::span<const ShaderPreparationFailure>;
                while ((key = NextMissing(shaderDemand, generation, active ? Failures{activeFailures} : Failures{})))
                {
                    const bool reused = ReuseLivePipeline(*this, generation, packages, other, *key);
                    if (!reused && (statistics.started >= statistics.budget || statistics.inCache >= statistics.cacheLimit))
                    {
                        return;
                    }
                    // 接续已有 Pipeline 也可能带入新程序. 即使创建 Pipeline 失败, 已装载的阶段程序也可能留在表中.
                    // 两条路径都推进本表的进度, 仅因预算不足而等待的键不推进.
                    ++generation.preparationRevision;
                    if (active && !activeFailures.empty())
                    {
                        // 只有真正重试这一角色才替换旧首因. 额度耗尽时下帧仍能查询同一拒绝.
                        std::erase_if(activeFailures, [&](const auto &failure) { return failure.role == key->role && failure.file; });
                    }
                    if (reused)
                    {
                        ++statistics.nativeHits;
                        continue;
                    }
                    const NativePreparationStep step(statistics);
                    try
                    {
                        if (PostProcess::DisplayDevice::IsRole(key->role))
                        {
                            display.PrepareStage(generation.display, *key, packages);
                        }
                        else
                        {
                            generation.programs.PreparePipeline(*this, *key, packages);
                        }
                    }
                    catch (const ShaderPackageRejection &error)
                    {
                        if (!active)
                        {
                            throw;
                        }
                        // 包准入失败发生在原生创建前. 记录角色首因后, 剩余额度继续服务其它角色.
                        assert(activeFailures.size() < activeFailures.capacity());
                        std::unique_ptr<RejectedShaderFile> file;
                        if (!error.coldFile.empty())
                        {
                            std::error_code ec;
                            file = std::make_unique<RejectedShaderFile>(error.coldFile,
                                std::filesystem::last_write_time(error.coldFile, ec), PrepareClock::now() + std::chrono::seconds{1});
                        }
                        activeFailures.push_back({key->role, error.description, std::nullopt, std::move(file)});
                        continue;
                    }
                    ++statistics.nativeCreated;
                    ++statistics.inCache;
                }
            };

            // 先服务活动代, 剩余额度依次用于候选绑定预检和实际需要的 Pipeline.
            advance(*activeShaders, activePackages, candidateShaders.get());
            if (!continueActive && candidateInput && !candidateShaders && !sourceFailure &&
                retiredShaders.size() <= shaderLimits.frames)
            {
                phase = ShaderPreparationPhase::Admission;
                AdvanceCandidateAdmission(*this, key);
            }
            phase = ShaderPreparationPhase::Candidate;
            if (!continueActive && candidateShaders)
            {
                advance(*candidateShaders, candidateInput->packages, activeShaders.get());
            }
        }
        catch (const ShaderPackageRejection &error)
        {
            fail(error.description);
        }
        catch (const ForwardFailure &error)
        {
            fail(error.description);
        }
        catch (const Core::BoundedText &error)
        {
            fail(error);
        }
        catch (const std::exception &error)
        {
            fail(Core::BoundedText(error.what()));
        }
        UpdateShaderStatus(*this);
    }

    bool ForwardDevice::ShaderCandidateReady() const noexcept
    {
        return candidateShaders && shaderDemand.Count() != 0 &&
               retiredShaders.size() <= shaderLimits.frames && !NextMissing(shaderDemand, *candidateShaders);
    }

    void ForwardDevice::RecordShaderDiagnostic(const Core::BoundedText &reason) noexcept
    {
        if (lastShaderFailure)
        {
            auto &failure = *lastShaderFailure == ShaderPreparationPhase::Active
                ? activeFailures.back() : *sourceFailure;
            failure.text.Append("\n");
            failure.text.Append(reason.View());
            lastShaderFailure.reset();
            UpdateShaderStatus(*this);
        }
    }

    void ForwardDevice::PublishShaders(std::uint64_t request, std::optional<Shader::ReloadResult> result) noexcept
    {
        if (request < shaderStatistics.request)
        {
            return;
        }
        lastShaderFailure.reset();
        ObserveShaderRequest(*this, request, std::move(result));
        if (ShaderCandidateReady())
        {
            // 退休槽和计数空间已预留. 从决定切换到交付新统计, 无分配或原生准备可能拆开事务.
            if (activeShaders.use_count() > 1)
            {
                retiredShaders.push_back(activeShaders);
            }
            activeShaders = std::move(candidateShaders);
            activePackages = std::move(candidateInput->packages);
            candidateInput.reset();
            activeFailures.clear();
            sourcePending = false;
            shaderStatistics.active = activeShaders->generation;
            shaderCacheDirty = true;
        }
        UpdateShaderStatus(*this);
    }
}

namespace Physara::Renderer
{
    // 对照本设备冻结代的实际 Pipeline 对象. 角色名或变体下标相同不足以确认当前命令绑定了它.
    bool ForwardRenderer::MatchesActiveShader(ShaderFailureKey key, const RHI::GraphicsPipeline *pipeline) const noexcept
    {
        if (!m_Resources || !pipeline || key.role == Shader::ProductShader::Count)
        {
            return false;
        }
        // 只有实际需求表里的键才有合法的角色内索引. 包级失败允许同角色任一在用槽证明包已通过.
        const auto &device = *m_Resources;
        const auto matches = [&](std::size_t variant)
        {
            const Detail::ShaderPipelineRequest request{key.role, variant};
            return device.shaderDemand.Contains(request) &&
                   Detail::FindPipeline(*device.activeShaders, request).Get() == pipeline;
        };
        if (key.variant)
        {
            return *key.variant < Detail::GeometryPipelineSlots && matches(*key.variant);
        }
        for (std::size_t i = 0; i < Detail::GeometryPipelineSlots; ++i)
        {
            if (matches(i))
            {
                return true;
            }
        }
        return false;
    }
}
