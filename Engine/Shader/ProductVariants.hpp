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
    enum class ProductShader : std::uint8_t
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
#define PHYSARA_AO_COLOR(Name, Pass) Name##Ao,
#include "AmbientOcclusionPrograms.inc"
#undef PHYSARA_AO_COLOR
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
    static_assert(std::size_t(ProductShader::Count) - std::size_t(FirstAmbientOcclusionColor) ==
                  AmbientOcclusionColorCount);

    [[nodiscard]] constexpr bool IsAmbientOcclusionColor(ProductShader role) noexcept
    {
        return role >= FirstAmbientOcclusionColor && role < ProductShader::Count;
    }

    [[nodiscard]] constexpr std::size_t AmbientOcclusionColorIndex(ProductShader role) noexcept
    {
        return std::size_t(role) - std::size_t(FirstAmbientOcclusionColor);
    }

    [[nodiscard]] constexpr ProductShader BaseAmbientOcclusionColor(ProductShader role) noexcept
    {
        return IsAmbientOcclusionColor(role) ? AmbientOcclusionBasePrograms[AmbientOcclusionColorIndex(role)] : role;
    }

    /// @brief 返回已登记的 AO 配方. 无配方的角色返回 Count.
    [[nodiscard]] constexpr ProductShader AmbientOcclusionColor(ProductShader base) noexcept
    {
        const auto found = std::ranges::find(AmbientOcclusionBasePrograms, base);
        return static_cast<ProductShader>(std::size_t(FirstAmbientOcclusionColor) +
            static_cast<std::size_t>(found - AmbientOcclusionBasePrograms.begin()));
    }

    inline constexpr std::size_t ProductShaderCount = static_cast<std::size_t>(ProductShader::Count);
    inline constexpr std::string_view PhysicalLightingField = "PHYSARA_PHYSICAL_LIGHTING";
    inline constexpr std::string_view AmbientOcclusionField = "PHYSARA_SCREEN_AO";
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
    };

    /// @brief 返回进程寿命内的只读目录. 两个 Find 重载在角色或名称缺席时返回空指针.
    [[nodiscard]] std::span<const ProductProgram, ProductShaderCount> ProductPrograms() noexcept;
    [[nodiscard]] const ProductProgram *FindProductProgram(ProductShader role) noexcept;
    [[nodiscard]] const ProductProgram *FindProductProgram(std::string_view name) noexcept;
    /// @brief 核对外部字段与该角色的完整组合. 仅返回目录中的键, 拒绝未声明或重复的字段.
    [[nodiscard]] Result<VariantKey> ResolveVariant(
        std::string_view program, std::span<const VariantField> fields) noexcept;
}
