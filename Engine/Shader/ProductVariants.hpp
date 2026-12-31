#pragma once

/// @file
/// @brief 产品程序目录涵盖几何, 表面 MRT 及预览, 屏幕照明, 阴影和显示. 构建驱动及热重载共用角色和源入口.

#include <span>
#include <algorithm>
#include <array>

#include "Types.hpp"

namespace Physara::Shader
{
    /// @brief 产品包数组的稳定索引. Count 同时表示诊断尚未定位到某个角色.
    enum class ProductShader : std::uint16_t
    {
        StaticForward,
        StaticDepth,
        ForwardDisplay,
        StaticForwardPhysical,
        StaticForwardIbl,
        ForwardSky,
        DisplayColorGrading,
        DisplayFxaa,
        DisplayScale,
        StaticShadowDepth,
        StaticCascadePreview,
        StaticSpotShadowPreview,
        StaticPointShadowPreview,
        StaticForwardShadows,
        StaticForwardPhysicalShadows,
        StaticForwardIblShadows,
        StaticForwardPlus,
        StaticForwardPlusPhysical,
        StaticForwardPlusIbl,
        StaticForwardPlusShadows,
        StaticForwardPlusPhysicalShadows,
        StaticForwardPlusIblShadows,
        StaticCoreGBuffer,
        StaticSurfaceAux,
        DeferredLighting,
        DeferredLightingPhysical,
        DeferredLightingIbl,
        DeferredLightingShadows,
        DeferredLightingPhysicalShadows,
        DeferredLightingIblShadows,
        SurfaceDepthPreview,
        SurfaceGBufferPreview,
        // 类型化角色在预览表内连续排列, 对应 TypedPreview 的 t0, t1, t2. 面和层由图视图选择.
        TaaValidityPreview,
        EnvironmentFacePreview,
        ShadowLayerPreview,
        StaticSelectionMask,
        EditorOverlay,
        StaticViewportPick,
        PickIcons,
        PlacementSample,
        StaticForwardIorSpecular,
        StaticForwardIorSpecularPhysical,
        StaticForwardIorSpecularIbl,
        StaticForwardIorSpecularShadows,
        StaticForwardIorSpecularPhysicalShadows,
        StaticForwardIorSpecularIblShadows,
        StaticForwardPlusIorSpecular,
        StaticForwardPlusIorSpecularPhysical,
        StaticForwardPlusIorSpecularIbl,
        StaticForwardPlusIorSpecularShadows,
        StaticForwardPlusIorSpecularPhysicalShadows,
        StaticForwardPlusIorSpecularIblShadows,
        StaticForwardClearcoat,
        StaticForwardClearcoatPhysical,
        StaticForwardClearcoatIbl,
        StaticForwardClearcoatShadows,
        StaticForwardClearcoatPhysicalShadows,
        StaticForwardClearcoatIblShadows,
        StaticForwardPlusClearcoat,
        StaticForwardPlusClearcoatPhysical,
        StaticForwardPlusClearcoatIbl,
        StaticForwardPlusClearcoatShadows,
        StaticForwardPlusClearcoatPhysicalShadows,
        StaticForwardPlusClearcoatIblShadows,
        StaticForwardSheen,
        StaticForwardSheenPhysical,
        StaticForwardSheenIbl,
        StaticForwardSheenShadows,
        StaticForwardSheenPhysicalShadows,
        StaticForwardSheenIblShadows,
        StaticForwardPlusSheen,
        StaticForwardPlusSheenPhysical,
        StaticForwardPlusSheenIbl,
        StaticForwardPlusSheenShadows,
        StaticForwardPlusSheenPhysicalShadows,
        StaticForwardPlusSheenIblShadows,
        StaticForwardSheenClearcoat,
        StaticForwardSheenClearcoatPhysical,
        StaticForwardSheenClearcoatIbl,
        StaticForwardSheenClearcoatShadows,
        StaticForwardSheenClearcoatPhysicalShadows,
        StaticForwardSheenClearcoatIblShadows,
        StaticForwardPlusSheenClearcoat,
        StaticForwardPlusSheenClearcoatPhysical,
        StaticForwardPlusSheenClearcoatIbl,
        StaticForwardPlusSheenClearcoatShadows,
        StaticForwardPlusSheenClearcoatPhysicalShadows,
        StaticForwardPlusSheenClearcoatIblShadows,
        StaticForwardAnisotropy,
        StaticForwardAnisotropyPhysical,
        StaticForwardAnisotropyIbl,
        StaticForwardAnisotropyShadows,
        StaticForwardAnisotropyPhysicalShadows,
        StaticForwardAnisotropyIblShadows,
        StaticForwardPlusAnisotropy,
        StaticForwardPlusAnisotropyPhysical,
        StaticForwardPlusAnisotropyIbl,
        StaticForwardPlusAnisotropyShadows,
        StaticForwardPlusAnisotropyPhysicalShadows,
        StaticForwardPlusAnisotropyIblShadows,
        StaticForwardIridescence,
        StaticForwardIridescencePhysical,
        StaticForwardIridescenceIbl,
        StaticForwardIridescenceShadows,
        StaticForwardIridescencePhysicalShadows,
        StaticForwardIridescenceIblShadows,
        StaticForwardPlusIridescence,
        StaticForwardPlusIridescencePhysical,
        StaticForwardPlusIridescenceIbl,
        StaticForwardPlusIridescenceShadows,
        StaticForwardPlusIridescencePhysicalShadows,
        StaticForwardPlusIridescenceIblShadows,
        StaticForwardIridescenceClearcoat,
        StaticForwardIridescenceClearcoatPhysical,
        StaticForwardIridescenceClearcoatIbl,
        StaticForwardIridescenceClearcoatShadows,
        StaticForwardIridescenceClearcoatPhysicalShadows,
        StaticForwardIridescenceClearcoatIblShadows,
        StaticForwardPlusIridescenceClearcoat,
        StaticForwardPlusIridescenceClearcoatPhysical,
        StaticForwardPlusIridescenceClearcoatIbl,
        StaticForwardPlusIridescenceClearcoatShadows,
        StaticForwardPlusIridescenceClearcoatPhysicalShadows,
        StaticForwardPlusIridescenceClearcoatIblShadows,
        StaticForwardRefractivePhysical,
        StaticForwardRefractiveIbl,
        StaticForwardRefractivePhysicalShadows,
        StaticForwardRefractiveIblShadows,
        StaticForwardVolumePhysical,
        StaticForwardVolumeIbl,
        StaticForwardVolumePhysicalShadows,
        StaticForwardVolumeIblShadows,
        StaticForwardSurface,
        StaticForwardSurfaceEligibility,
        StaticForwardSurfaceAnisotropy,
        StaticSurfaceAuxEligibility,
        StaticSurfaceAuxAnisotropy,
        ScreenDepthBase,
        ScreenDepthBaseGBuffer,
        ScreenDepthReduce,
        ScreenDepthMipPreview,
        ScreenSurfacePreview,
        ScreenAmbientOcclusion,
        ScreenAmbientOcclusionFilter,
        ScreenAmbientOcclusionPreview,
        ScreenContactShadow,
        ScreenReflectionTrace,
        ScreenReflectionTraceGBuffer,
        ScreenReflectionGaussian,
        HeightFog,
        TaaPrime,
        TaaPrimeReactive,
        TaaResolve,
        TaaResolveReactive,
        DepthOfFieldCoc,
        DepthOfFieldLayers,
        DepthOfFieldTiles,
        DepthOfFieldDilate,
        DepthOfFieldGather,
        DepthOfFieldComposite,
        BloomPrefilter,
        BloomDownsample,
        BloomUpsample,
        BloomComposite,
#define PHYSARA_TAA_MARKED(Name) Name##TaaMarker,
#include "TaaMarkerPrograms.inc"
#undef PHYSARA_TAA_MARKED
#define PHYSARA_AO_COLOR(Name, Pass) Name##Ao,
#include "AmbientOcclusionPrograms.inc"
#undef PHYSARA_AO_COLOR
#define PHYSARA_CONTACT_COLOR(Name, Pass) Name##Contact,
#define PHYSARA_CONTACT_COLOR_AO(Name, Pass) Name##Contact, Name##AoContact,
#include "ContactShadowPrograms.inc"
#undef PHYSARA_CONTACT_COLOR_AO
#undef PHYSARA_CONTACT_COLOR
#define PHYSARA_REFLECTION_COLOR(Name) Name##Ssr,
#include "ReflectionPrograms.inc"
#undef PHYSARA_REFLECTION_COLOR
        Count
    };

    /// @brief 容许读取 AO 的颜色角色按产品目录顺序映射到不读 AO 的原配方.
    inline constexpr std::array AmbientOcclusionBasePrograms{
#define PHYSARA_AO_COLOR(Name, Pass) ProductShader::Name,
#include "AmbientOcclusionPrograms.inc"
#undef PHYSARA_AO_COLOR
    };
    inline constexpr std::size_t AmbientOcclusionColorCount = AmbientOcclusionBasePrograms.size();
    inline constexpr auto FirstAmbientOcclusionColor = ProductShader::StaticForwardIblAo;
    inline constexpr auto FirstContactShadowColor = ProductShader::StaticForwardShadowsContact;
    static_assert(std::size_t(FirstContactShadowColor) - std::size_t(FirstAmbientOcclusionColor) ==
                  AmbientOcclusionColorCount);

    /// @brief 接触颜色保留其原颜色配方, 包括金属/环境角色及已存在的 AO 结构位.
    inline constexpr std::array ContactShadowBasePrograms{
#define PHYSARA_CONTACT_COLOR(Name, Pass) ProductShader::Name,
#define PHYSARA_CONTACT_COLOR_AO(Name, Pass) ProductShader::Name, ProductShader::Name##Ao,
#include "ContactShadowPrograms.inc"
#undef PHYSARA_CONTACT_COLOR_AO
#undef PHYSARA_CONTACT_COLOR
    };
    inline constexpr auto FirstReflectionColor = ProductShader::StaticForwardIblSsr;
    inline constexpr std::array ReflectionBasePrograms{
#define PHYSARA_REFLECTION_COLOR(Name) ProductShader::Name,
#include "ReflectionPrograms.inc"
#undef PHYSARA_REFLECTION_COLOR
    };
    static_assert(std::size_t(ProductShader::Count) - std::size_t(FirstReflectionColor) == ReflectionBasePrograms.size());
    static_assert(std::size_t(FirstReflectionColor) - std::size_t(FirstContactShadowColor) ==
        ContactShadowBasePrograms.size());
    inline constexpr std::size_t ScreenColorCount = std::size_t(ProductShader::Count) -
        std::size_t(FirstAmbientOcclusionColor);

    [[nodiscard]] constexpr bool IsScreenColor(ProductShader role) noexcept
    {
        return role >= FirstAmbientOcclusionColor && role < ProductShader::Count;
    }

    [[nodiscard]] constexpr std::size_t ScreenColorIndex(ProductShader role) noexcept
    {
        return std::size_t(role) - std::size_t(FirstAmbientOcclusionColor);
    }

    [[nodiscard]] constexpr bool IsContactShadowColor(ProductShader role) noexcept
    {
        if (role >= FirstReflectionColor && role < ProductShader::Count)
        {
            role = ReflectionBasePrograms[std::size_t(role) - std::size_t(FirstReflectionColor)];
        }
        return role >= FirstContactShadowColor && role < FirstReflectionColor;
    }

    [[nodiscard]] constexpr ProductShader BaseContactShadowColor(ProductShader role) noexcept
    {
        if (role >= FirstReflectionColor && role < ProductShader::Count)
        {
            role = ReflectionBasePrograms[std::size_t(role) - std::size_t(FirstReflectionColor)];
        }
        return IsContactShadowColor(role) ?
            ContactShadowBasePrograms[std::size_t(role) - std::size_t(FirstContactShadowColor)] : role;
    }

    /// @brief 查询原配方的已登记接触版本. 无配方时返回 Count.
    [[nodiscard]] constexpr ProductShader ContactShadowColor(ProductShader base) noexcept
    {
        const auto found = std::ranges::find(ContactShadowBasePrograms, base);
        if (found == ContactShadowBasePrograms.end())
        {
            return ProductShader::Count;
        }
        return static_cast<ProductShader>(std::size_t(FirstContactShadowColor) +
            static_cast<std::size_t>(found - ContactShadowBasePrograms.begin()));
    }

    [[nodiscard]] constexpr bool IsAmbientOcclusionColor(ProductShader role) noexcept
    {
        role = BaseContactShadowColor(role);
        return role >= FirstAmbientOcclusionColor && role < FirstContactShadowColor;
    }

    /// @brief 共用 TAA 接口的重建/积累程序. 每种按当前透明输入选择活动绑定.
    [[nodiscard]] constexpr bool IsTaaResolve(ProductShader role) noexcept
    {
        return role >= ProductShader::TaaPrime && role <= ProductShader::TaaResolveReactive;
    }

    /// @brief 物理景深共享 ABI 的固定全屏阶段, 镜头参数不进入变体键.
    [[nodiscard]] constexpr bool IsDepthOfField(ProductShader role) noexcept
    {
        return role >= ProductShader::DepthOfFieldCoc && role <= ProductShader::DepthOfFieldComposite;
    }

    /// @brief Bloom 全屏产品角色. 四个程序共用同一布局定义.
    [[nodiscard]] constexpr bool IsBloom(ProductShader role) noexcept
    {
        return role >= ProductShader::BloomPrefilter && role <= ProductShader::BloomComposite;
    }

    /// @brief 重建和合成同时读取自己的源图与更粗一级的颜色.
    [[nodiscard]] constexpr bool BloomUsesCoarseColor(ProductShader role) noexcept
    {
        return role == ProductShader::BloomUpsample || role == ProductShader::BloomComposite;
    }

    inline constexpr auto FirstTaaMarker = ProductShader::StaticForwardPhysicalTaaMarker;
    inline constexpr std::array TaaMarkerBasePrograms{
#define PHYSARA_TAA_MARKED(Name) ProductShader::Name,
#include "TaaMarkerPrograms.inc"
#undef PHYSARA_TAA_MARKED
    };
    static_assert(std::size_t(FirstAmbientOcclusionColor) - std::size_t(FirstTaaMarker) ==
                  TaaMarkerBasePrograms.size());

    [[nodiscard]] constexpr bool IsTaaMarker(ProductShader role) noexcept
    {
        return role >= FirstTaaMarker && role < FirstAmbientOcclusionColor;
    }

    /// @brief 为活跃透明 Draw 找到有整数失效输出的同一光照配方.
    [[nodiscard]] constexpr ProductShader TaaMarkerProgram(ProductShader base) noexcept
    {
        const auto found = std::ranges::find(TaaMarkerBasePrograms, base);
        return found == TaaMarkerBasePrograms.end() ? ProductShader::Count :
            static_cast<ProductShader>(std::size_t(FirstTaaMarker) +
                                       std::size_t(found - TaaMarkerBasePrograms.begin()));
    }

    /// @brief 移除屏幕读项或透明标记派生层, 取得拥有源程序清单和材质接口的基础角色.
    [[nodiscard]] constexpr ProductShader BaseOpaqueColor(ProductShader role) noexcept
    {
        if (IsTaaMarker(role))
        {
            return TaaMarkerBasePrograms[std::size_t(role) - std::size_t(FirstTaaMarker)];
        }
        role = BaseContactShadowColor(role);
        return IsAmbientOcclusionColor(role) ? AmbientOcclusionBasePrograms[ScreenColorIndex(role)] : role;
    }

    /// @brief 返回已登记的 AO 配方. 无配方的角色返回 Count.
    [[nodiscard]] constexpr ProductShader AmbientOcclusionColor(ProductShader base) noexcept
    {
        const auto found = std::ranges::find(AmbientOcclusionBasePrograms, base);
        if (found == AmbientOcclusionBasePrograms.end())
        {
            return ProductShader::Count;
        }
        return static_cast<ProductShader>(std::size_t(FirstAmbientOcclusionColor) +
            static_cast<std::size_t>(found - AmbientOcclusionBasePrograms.begin()));
    }

    /// @brief 派生自实际 IBL 颜色角色, 包含已经获准的 AO 和接触分支.
    [[nodiscard]] constexpr ProductShader ReflectionColor(ProductShader base) noexcept
    {
        const auto found = std::ranges::find(ReflectionBasePrograms, base);
        return found == ReflectionBasePrograms.end() ? ProductShader::Count :
            static_cast<ProductShader>(std::size_t(FirstReflectionColor) + std::size_t(found - ReflectionBasePrograms.begin()));
    }

    [[nodiscard]] constexpr bool IsReflectionColor(ProductShader role) noexcept
    {
        return role >= FirstReflectionColor && role < ProductShader::Count;
    }

    inline constexpr std::size_t ProductShaderCount = static_cast<std::size_t>(ProductShader::Count);
    inline constexpr std::string_view PhysicalLightingField = "PHYSARA_PHYSICAL_LIGHTING";
    inline constexpr std::string_view AmbientOcclusionField = "PHYSARA_SCREEN_AO";
    inline constexpr std::string_view ContactShadowField = "PHYSARA_SCREEN_CONTACT";
    inline constexpr std::string_view ReflectionField = "PHYSARA_SCREEN_REFLECTION";
    inline constexpr std::string_view TaaMarkerField = "PHYSARA_TAA_MARKER";
    inline constexpr std::string_view TaaHistoryField = "PHYSARA_TAA_HISTORY";
    inline constexpr std::string_view IorSpecularField = "PHYSARA_IOR_SPECULAR";
    inline constexpr std::string_view ClearcoatField = "PHYSARA_CLEARCOAT";
    inline constexpr std::string_view SheenField = "PHYSARA_SHEEN";
    inline constexpr std::string_view AnisotropyField = "PHYSARA_ANISOTROPY";
    inline constexpr std::string_view IridescenceField = "PHYSARA_IRIDESCENCE";
    inline constexpr std::string_view TransmissionField = "PHYSARA_TRANSMISSION";
    inline constexpr std::string_view VolumeField = "PHYSARA_VOLUME";
    inline constexpr std::size_t IorSpecularProgramCount =
        std::size_t(ProductShader::StaticForwardPlusIorSpecularIblShadows) -
        std::size_t(ProductShader::StaticForwardIorSpecular) + 1;

    [[nodiscard]] constexpr bool IsIorSpecularProgram(ProductShader role) noexcept
    {
        return role >= ProductShader::StaticForwardIorSpecular &&
            role <= ProductShader::StaticForwardPlusIorSpecularIblShadows;
    }

    /// @brief 角色按全灯/Froxel 分组, 每组为 Direct/Physical/IBL 及同序三个带阴影角色.
    /// @pre IsIorSpecularProgram(role) 成立. 返回值用于对应组的产品路径和原生颜色程序表.
    [[nodiscard]] constexpr std::size_t IorSpecularProgramIndex(ProductShader role) noexcept
    {
        return std::size_t(role) - std::size_t(ProductShader::StaticForwardIorSpecular);
    }

    inline constexpr std::size_t ClearcoatProgramCount =
        std::size_t(ProductShader::StaticForwardPlusClearcoatIblShadows) -
        std::size_t(ProductShader::StaticForwardClearcoat) + 1;
    static_assert(ClearcoatProgramCount == IorSpecularProgramCount);

    [[nodiscard]] constexpr bool IsClearcoatProgram(ProductShader role) noexcept
    {
        return role >= ProductShader::StaticForwardClearcoat && role <= ProductShader::StaticForwardPlusClearcoatIblShadows;
    }

    /// @brief 按与 IOR/specular 相同的全灯/Froxel 受光顺序索引清漆颜色程序.
    /// @pre IsClearcoatProgram(role) 成立.
    [[nodiscard]] constexpr std::size_t ClearcoatProgramIndex(ProductShader role) noexcept
    {
        return std::size_t(role) - std::size_t(ProductShader::StaticForwardClearcoat);
    }

    inline constexpr std::size_t SheenProgramCount = std::size_t(ProductShader::StaticForwardPlusSheenClearcoatIblShadows) -
        std::size_t(ProductShader::StaticForwardSheen) + 1;
    static_assert(SheenProgramCount == 2 * ClearcoatProgramCount);

    [[nodiscard]] constexpr bool IsSheenProgram(ProductShader role) noexcept
    {
        return role >= ProductShader::StaticForwardSheen && role <= ProductShader::StaticForwardPlusSheenClearcoatIblShadows;
    }

    /// @brief 独立清漆和含清漆的组合角色消费清漆框架.
    [[nodiscard]] constexpr bool UsesClearcoatFrame(ProductShader role) noexcept
    {
        return IsClearcoatProgram(role) ||
            (IsSheenProgram(role) && role >= ProductShader::StaticForwardSheenClearcoat) ||
            (role >= ProductShader::StaticForwardIridescenceClearcoat &&
             role <= ProductShader::StaticForwardPlusIridescenceClearcoatIblShadows);
    }

    /// @pre IsSheenProgram(role) 成立.
    [[nodiscard]] constexpr std::size_t SheenProgramIndex(ProductShader role) noexcept
    {
        return std::size_t(role) - std::size_t(ProductShader::StaticForwardSheen);
    }

    inline constexpr std::size_t AnisotropyProgramCount =
        std::size_t(ProductShader::StaticForwardPlusAnisotropyIblShadows) -
        std::size_t(ProductShader::StaticForwardAnisotropy) + 1;
    static_assert(AnisotropyProgramCount == IorSpecularProgramCount);

    [[nodiscard]] constexpr bool IsAnisotropyProgram(ProductShader role) noexcept
    {
        return role >= ProductShader::StaticForwardAnisotropy && role <= ProductShader::StaticForwardPlusAnisotropyIblShadows;
    }

    /// @brief 全灯及 Froxel 角色沿原有三种光照模式和阴影组合顺序.
    /// @pre IsAnisotropyProgram(role) 成立.
    [[nodiscard]] constexpr std::size_t AnisotropyProgramIndex(ProductShader role) noexcept
    {
        return std::size_t(role) - std::size_t(ProductShader::StaticForwardAnisotropy);
    }

    inline constexpr std::size_t IridescenceProgramCount =
        std::size_t(ProductShader::StaticForwardPlusIridescenceClearcoatIblShadows) -
        std::size_t(ProductShader::StaticForwardIridescence) + 1;
    static_assert(IridescenceProgramCount == 2 * ClearcoatProgramCount);

    [[nodiscard]] constexpr bool IsIridescenceProgram(ProductShader role) noexcept
    {
        return role >= ProductShader::StaticForwardIridescence &&
            role <= ProductShader::StaticForwardPlusIridescenceClearcoatIblShadows;
    }

    /// @brief 基底和清漆组合族各自沿同一全灯/Froxel 受光顺序.
    /// @pre IsIridescenceProgram(role) 成立.
    [[nodiscard]] constexpr std::size_t IridescenceProgramIndex(ProductShader role) noexcept
    {
        return std::size_t(role) - std::size_t(ProductShader::StaticForwardIridescence);
    }

    /// @brief 薄壁与体积各占四个连续角色. 两组使用相同的照明顺序, 连续材质参数由材质行传递.
    inline constexpr std::size_t RefractionLightingCount = 4;
    inline constexpr std::size_t RefractionProgramCount = 2 * RefractionLightingCount;

    [[nodiscard]] constexpr bool IsRefractionProgram(ProductShader role) noexcept
    {
        return role >= ProductShader::StaticForwardRefractivePhysical &&
            role <= ProductShader::StaticForwardVolumeIblShadows;
    }

    [[nodiscard]] constexpr bool IsVolumeProgram(ProductShader role) noexcept
    {
        return role >= ProductShader::StaticForwardVolumePhysical && role <= ProductShader::StaticForwardVolumeIblShadows;
    }

    /// @brief 薄壁和体积各按 DFG-only、IBL 及带阴影的同序配方排列.
    /// @pre IsRefractionProgram(role) 成立.
    [[nodiscard]] constexpr std::size_t RefractionProgramIndex(ProductShader role) noexcept
    {
        return std::size_t(role) - std::size_t(ProductShader::StaticForwardRefractivePhysical);
    }
    static_assert(RefractionProgramIndex(ProductShader::StaticForwardVolumePhysical) == RefractionLightingCount &&
                  RefractionProgramIndex(ProductShader::StaticForwardVolumeIblShadows) + 1 == RefractionProgramCount);

    /// @brief 固定产品角色及获准的结构值. 零表示相应 define 缺席.
    struct VariantKey
    {
        ProductShader role = ProductShader::Count;
        std::uint32_t physicalLighting = 0;
        std::uint32_t iorSpecular = 0;
        std::uint32_t clearcoat = 0;
        std::uint32_t sheen = 0;
        std::uint32_t anisotropy = 0;
        std::uint32_t iridescence = 0;
        std::uint32_t transmission = 0;
        std::uint32_t volume = 0;
        std::uint32_t ambientOcclusion = 0;
        std::uint32_t contactShadow = 0;
        std::uint32_t screenReflection = 0;
        std::uint32_t taaMarker = 0;
        std::uint32_t taaHistory = 0;
        bool operator==(const VariantKey &) const noexcept = default;
    };

    struct VariantField
    {
        std::string_view name;
        std::uint32_t value = 0;
    };

    /// @brief 路径均为 Shaders 根下的相对路径. 两个图形阶段沿公开 canonical profile 的 main 入口.
    struct ProductProgram
    {
        VariantKey key;
        std::string_view name;
        std::string_view interfaceName;
        std::string_view request;
        std::string_view vertex;
        std::string_view fragment;
        std::string_view interfaceSchema{}; ///< 派生角色的源 schema 名, 缺省使用 interfaceName.
    };

    /// @brief 返回进程寿命内的只读目录. 两个 Find 重载在角色或名称缺席时返回空指针.
    [[nodiscard]] std::span<const ProductProgram, ProductShaderCount> ProductPrograms() noexcept;
    [[nodiscard]] const ProductProgram *FindProductProgram(ProductShader role) noexcept;
    [[nodiscard]] const ProductProgram *FindProductProgram(std::string_view name) noexcept;
    /// @brief 核对外部字段与该角色的完整组合. 仅返回目录中的键, 拒绝未声明或重复的字段.
    [[nodiscard]] Result<VariantKey> ResolveVariant(
        std::string_view program, std::span<const VariantField> fields) noexcept;
}
