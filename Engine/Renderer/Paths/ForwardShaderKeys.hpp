#pragma once

/// @file
/// @brief 当前 Forward profile 的原生准备键和有界需求. 源角色和固定状态选择共同标识一个槽.

#include <array>
#include <bitset>
#include <filesystem>
#include <span>
#include <variant>

#include <Shader/Reload.hpp>
#include <Shader/RhiProgram.hpp>

#include "../View.hpp"

namespace Physara::Renderer::Detail
{
    /// @brief 几何 Pipeline 键的光栅阶段. ReadOnlyDepth 等深重画已有表面, AlphaBlend 以只读深度测试透明颜色.
    enum class SurfacePhase : std::uint8_t { Combined, Depth, ReadOnlyDepth, ShadowDepth, AlphaBlend, Count };

    // 每张表按属性位, 绕序/剔面及表面阶段编址. 两个深度角色共用首张表.
    // 核心及辅助表面各占一阶段. 随后的屏幕照明区以角色为下标, 无顶点布局和绕序变体.
    // 深度, GBuffer 和三种类型化预览各占一个槽. 天空及显示阶段的目标格式另计.
    inline constexpr std::size_t GeometryLayoutCount = 16;
    inline constexpr std::size_t GeometryPhaseSlots = GeometryLayoutCount * 4;
    inline constexpr std::size_t GeometryPipelineSlots = GeometryPhaseSlots * std::size_t(SurfacePhase::Count);
    // 基础颜色表的前九项各有 set 3 配方, 后六项使用 Froxel set 0 并复用对应的 set 3.
    // IOR/specular 另占颜色 Pipeline 槽, 光照绑定仍由相同的灯表, 环境和阴影组合决定.
    inline constexpr std::size_t ForwardPerPassLayouts = 9;
    inline constexpr std::size_t BaseForwardColorPrograms = ForwardPerPassLayouts + 6;
    inline constexpr std::size_t UnmarkedColorPrograms =
        BaseForwardColorPrograms + Shader::IorSpecularProgramCount + Shader::ClearcoatProgramCount +
        Shader::SheenProgramCount + Shader::AnisotropyProgramCount + Shader::IridescenceProgramCount +
        Shader::RefractionProgramCount;
    inline constexpr std::size_t ForwardColorPrograms = UnmarkedColorPrograms + Shader::TaaMarkerBasePrograms.size();
    inline constexpr std::size_t CorePipelineBase = GeometryPipelineSlots * ForwardColorPrograms;
    inline constexpr std::size_t SurfaceAuxPipelineBase = CorePipelineBase + GeometryPhaseSlots;
    inline constexpr std::size_t ScreenGeometryRoleCount = 5;
    inline constexpr std::size_t ScreenGeometryPipelineBase = SurfaceAuxPipelineBase + GeometryPhaseSlots;
    // 只有无资格字段的诊断重画另有只读等深槽. 必需的紧凑表面沿用写深度的原槽.
    inline constexpr std::size_t ReadOnlyCompactPipelineBase =
        ScreenGeometryPipelineBase + ScreenGeometryRoleCount * GeometryPhaseSlots;
    inline constexpr std::size_t ReadOnlyCompactVariant = std::size_t(SurfacePhase::ReadOnlyDepth) * GeometryPhaseSlots;
    inline constexpr std::size_t DeferredPipelineBase = ReadOnlyCompactPipelineBase + GeometryPhaseSlots;
    inline constexpr std::size_t DeferredLightingCount = 6;
    inline constexpr std::size_t SurfacePreviewPipelineBase = DeferredPipelineBase + DeferredLightingCount;
    inline constexpr std::size_t SurfacePreviewRoleCount =
        std::size_t(Shader::ProductShader::ShadowLayerPreview) - std::size_t(Shader::ProductShader::SurfaceDepthPreview) + 1;
    inline constexpr std::size_t ScreenImagePipelineBase = SurfacePreviewPipelineBase + SurfacePreviewRoleCount;
    // 从深度层级到 Bloom 合成的全屏角色按产品枚举连续占槽, 后续透明标记角色使用几何配方.
    inline constexpr auto LastScreenImageRole = Shader::ProductShader::BloomComposite;
    inline constexpr std::size_t ScreenImageRoleCount =
        std::size_t(LastScreenImageRole) - std::size_t(Shader::ProductShader::ScreenDepthBase) + 1;
    inline constexpr std::uint32_t ScreenAoControlSlot = 1;
    inline constexpr std::uint32_t ScreenContactControlSlot = 2;
    inline constexpr std::uint32_t ScreenReflectionControlSlot = 3;
    inline constexpr std::uint32_t ScreenPreviewControlSlot = 4;
    inline constexpr std::size_t ScreenColorPipelineBase = ScreenImagePipelineBase + ScreenImageRoleCount;
    // 选中遮罩与实体拾取各占一组 Combined 光栅变体. 编辑合成, 图标仲裁和落点取样各用一个固定槽.
    inline constexpr std::size_t SelectionPipelineBase =
        ScreenColorPipelineBase + Shader::ScreenColorCount * GeometryPhaseSlots;
    inline constexpr std::size_t OverlayPipelineSlot = SelectionPipelineBase + GeometryPhaseSlots;
    inline constexpr std::size_t PickPipelineBase = OverlayPipelineSlot + 1;
    inline constexpr std::size_t PickIconsPipelineSlot = PickPipelineBase + GeometryPhaseSlots;
    inline constexpr std::size_t PlacementPipelineSlot = PickIconsPipelineSlot + 1;
    inline constexpr std::size_t ScenePipelineCount = PlacementPipelineSlot + 1;

    /// @brief 将正被颜色消费的屏幕输入添加到同一个基础光照角色.
    /// @return 所需派生未登记时返回 ProductShader::Count.
    [[nodiscard]] constexpr Shader::ProductShader ScreenColorRole(Shader::ProductShader role,
                                                                    bool ao, bool contact, bool reflection = false) noexcept
    {
        if (ao)
        {
            role = Shader::AmbientOcclusionColor(role);
        }
        if (contact)
        {
            role = Shader::ContactShadowColor(role);
        }
        return reflection ? Shader::ReflectionColor(role) : role;
    }
    inline constexpr std::size_t ForwardPipelineLimit = ScenePipelineCount + 1 + 8;
    // SurfacePreview 的 set 0 中, 深度使用 t0, GBuffer 使用连续的 t1 至 t4 及通道参数 b0.
    inline constexpr std::uint32_t PreviewControlsSlot = 0;
    inline constexpr std::uint32_t PreviewDepthSlot = 0;
    inline constexpr std::uint32_t PreviewGBufferSlot = 1;

    // Pipeline 准备和 View 回执共用同一组颜色家族, 连续的材质因子仍由材质行提供.
    using Renderer::MaterialColorProfile;
    using Renderer::UsesSheen;
    using Renderer::UsesClearcoat;
    using Renderer::UsesIridescence;

    [[nodiscard]] constexpr bool IsDeferredLighting(Shader::ProductShader role) noexcept
    {
        role = Shader::BaseOpaqueColor(role);
        return role >= Shader::ProductShader::DeferredLighting && role <= Shader::ProductShader::DeferredLightingIblShadows;
    }

    [[nodiscard]] constexpr std::size_t DeferredLightingIndex(Shader::ProductShader role) noexcept
    {
        return std::size_t(Shader::BaseOpaqueColor(role)) - std::size_t(Shader::ProductShader::DeferredLighting);
    }
    static_assert(DeferredLightingIndex(Shader::ProductShader::DeferredLightingIblShadows) + 1 == DeferredLightingCount);

    /// @brief 与包路径表共用连续的预览角色区间. 层级深度和 AO 由 ScreenImage 表管理.
    [[nodiscard]] constexpr bool IsSurfacePreview(Shader::ProductShader role) noexcept
    {
        return role >= Shader::ProductShader::SurfaceDepthPreview && role <= Shader::ProductShader::ShadowLayerPreview;
    }

    [[nodiscard]] constexpr bool IsTypedPreview(Shader::ProductShader role) noexcept
    {
        return role >= Shader::ProductShader::TaaValidityPreview && role <= Shader::ProductShader::ShadowLayerPreview;
    }

    /// @brief 把类型化角色映射到 TypedPreview 接口的纹理槽, 不含前两个普通预览角色.
    /// @pre IsTypedPreview(role) 成立. 映射常量在三个角色中均使用 b0.
    [[nodiscard]] constexpr std::uint32_t TypedPreviewSlot(Shader::ProductShader role) noexcept
    {
        return std::uint32_t(role) - std::uint32_t(Shader::ProductShader::TaaValidityPreview);
    }

    [[nodiscard]] constexpr std::size_t SurfacePreviewIndex(Shader::ProductShader role) noexcept
    {
        return std::size_t(role) - std::size_t(Shader::ProductShader::SurfaceDepthPreview);
    }

    [[nodiscard]] constexpr bool IsScreenGeometry(Shader::ProductShader role) noexcept
    {
        return role >= Shader::ProductShader::StaticForwardSurface &&
            role <= Shader::ProductShader::StaticSurfaceAuxAnisotropy;
    }

    [[nodiscard]] constexpr std::size_t ScreenGeometryIndex(Shader::ProductShader role) noexcept
    {
        return std::size_t(role) - std::size_t(Shader::ProductShader::StaticForwardSurface);
    }
    static_assert(ScreenGeometryIndex(Shader::ProductShader::StaticSurfaceAuxAnisotropy) + 1 == ScreenGeometryRoleCount);

    [[nodiscard]] constexpr bool IsCompactSurface(Shader::ProductShader role) noexcept
    {
        return role >= Shader::ProductShader::StaticForwardSurface &&
            role <= Shader::ProductShader::StaticForwardSurfaceAnisotropy;
    }

    [[nodiscard]] constexpr bool UsesSurfaceAnisotropy(Shader::ProductShader role) noexcept
    {
        return role == Shader::ProductShader::StaticForwardSurfaceAnisotropy ||
            role == Shader::ProductShader::StaticSurfaceAuxAnisotropy;
    }

    [[nodiscard]] constexpr bool IsScreenImage(Shader::ProductShader role) noexcept
    {
        return role >= Shader::ProductShader::ScreenDepthBase &&
            role <= LastScreenImageRole;
    }

    [[nodiscard]] constexpr std::size_t ScreenImageIndex(Shader::ProductShader role) noexcept
    {
        return std::size_t(role) - std::size_t(Shader::ProductShader::ScreenDepthBase);
    }
    /// @brief TAA 按前驱及透明读项选择活动布局. 冷帧不存在旧色或深度绑定.
    [[nodiscard]] constexpr Shader::ProductShader TaaProgram(bool history, bool reactive) noexcept
    {
        using Shader::ProductShader;
        return history ? (reactive ? ProductShader::TaaResolveReactive : ProductShader::TaaResolve) :
            (reactive ? ProductShader::TaaPrimeReactive : ProductShader::TaaPrime);
    }

    /// @brief 从 Taa 接口的纹理槽选出本角色需要的项. 槽 0 总是当前色, 槽 2 随透明标记启用.
    /// @pre role 是四个全屏 TAA 程序之一, slot 来自该接口的纹理声明.
    [[nodiscard]] constexpr bool TaaTextureActive(Shader::ProductShader role, std::uint32_t slot) noexcept
    {
        using Shader::ProductShader;
        const bool history = role >= ProductShader::TaaResolve;
        const bool reactive = role == ProductShader::TaaPrimeReactive || role == ProductShader::TaaResolveReactive;
        return slot == 0 || (slot == 2 ? reactive : history);
    }

    [[nodiscard]] constexpr Shader::ProductShader HierarchyBaseRole(bool gbuffer) noexcept
    {
        return gbuffer ? Shader::ProductShader::ScreenDepthBaseGBuffer : Shader::ProductShader::ScreenDepthBase;
    }

    /// @brief 全屏角色实际使用的采样与常量槽. 包级准入和原生布局采用同一配方.
    struct ScreenImageBindings
    {
        bool controls{};
        bool previewControls{}; ///< 诊断独占 b4. 旧程序的 b0 只表示普通屏幕尺寸.
        bool depth{};
        bool surface{}; ///< 纹理槽 1. 表面角色绑定法线等表面数据, 高度雾在此绑定透明后 HDR.
        bool flags{};
        bool aoControls{};
        bool visibility{};
        bool contactControls{};
        bool reflectionHistory{}; ///< 历史颜色, 深度与两帧变换始终成组绑定.
    };

    /// @brief 给出每种全屏程序真正读取的资源子集, 用来裁剪共享接口中的未使用绑定.
    [[nodiscard]] constexpr ScreenImageBindings ScreenImageInputs(Shader::ProductShader role) noexcept
    {
        using Shader::ProductShader;
        switch (role)
        {
        case ProductShader::ScreenDepthBase: return {.controls = true, .depth = true, .surface = true};
        case ProductShader::ScreenDepthBaseGBuffer: return {.controls = true, .depth = true, .flags = true};
        case ProductShader::ScreenDepthReduce: return {.controls = true, .depth = true};
        case ProductShader::ScreenDepthMipPreview: return {.previewControls = true, .depth = true};
        case ProductShader::ScreenSurfacePreview: return {.previewControls = true, .surface = true};
        case ProductShader::ScreenAmbientOcclusion: return {.depth = true, .surface = true, .aoControls = true};
        case ProductShader::ScreenAmbientOcclusionFilter:
            return {.depth = true, .surface = true, .aoControls = true, .visibility = true};
        case ProductShader::ScreenAmbientOcclusionPreview: return {.previewControls = true, .visibility = true};
        case ProductShader::ScreenContactShadow: return {.depth = true, .contactControls = true};
        case ProductShader::ScreenReflectionTrace: return {.depth = true, .surface = true, .reflectionHistory = true};
        case ProductShader::ScreenReflectionTraceGBuffer:
            return {.depth = true, .surface = true, .flags = true, .reflectionHistory = true};
        case ProductShader::ScreenReflectionGaussian: return {.controls = true, .depth = true};
        case ProductShader::HeightFog: return {.controls = true, .depth = true, .surface = true};
        default: return {};
        }
    }

    /// @brief 各表面角色按物理颜色位置列出逻辑 GBuffer 下标. 图写入及目标配方沿用同一顺序.
    inline constexpr std::array<std::size_t, 4> CoreSurfaceAttachments{0, 3, 2, 1};
    inline constexpr std::array<std::size_t, 2> AuxSurfaceAttachments{1, 3};

    /// @brief 返回按原生输出位置排列的逻辑附件下标. 空范围表示该角色使用自身的普通颜色或深度配方.
    [[nodiscard]] constexpr std::span<const std::size_t> SurfaceAttachments(Shader::ProductShader role) noexcept
    {
        switch (role)
        {
        case Shader::ProductShader::StaticCoreGBuffer: return CoreSurfaceAttachments;
        case Shader::ProductShader::StaticSurfaceAux:
        case Shader::ProductShader::StaticSurfaceAuxEligibility:
        case Shader::ProductShader::StaticSurfaceAuxAnisotropy: return AuxSurfaceAttachments;
        default: return {};
        }
    }

    /// @brief role 选择程序, variant 选择该程序的固定状态. 天空用槽零, 显示用线性或 sRGB 附件槽.
    struct ShaderPipelineRequest
    {
        Shader::ProductShader role;
        std::size_t variant;
    };

    /// @brief 用位集汇总各 View 所需的不同原生键. 同一键可由多个 Draw 或 View 重复登记.
    class ShaderDemand final
    {
    public:
        /// @brief 仍可执行的计划优先于待选颜色. 同一键也被有效计划要求时保留其优先级.
        void Add(ShaderPipelineRequest key, bool required = true) noexcept;
        [[nodiscard]] bool Contains(ShaderPipelineRequest key) const noexcept;
        [[nodiscard]] bool Required(ShaderPipelineRequest key) const noexcept;
        /// @brief 该角色还有任一固定状态键被请求时, 准备器可继续保留这份包的拒绝原因.
        [[nodiscard]] bool ContainsRole(Shader::ProductShader role) const noexcept;
        [[nodiscard]] std::size_t Count() const noexcept;
    private:
        // m_Keys 用于整代就绪判断, m_Required 是其中享有本轮原生创建优先级的子集.
        std::array<std::bitset<GeometryPipelineSlots>, Shader::ProductShaderCount> m_Keys;
        std::array<std::bitset<GeometryPipelineSlots>, Shader::ProductShaderCount> m_Required;
    };

    /// @brief 保有读包, 接口校验或设备创建的首因. 失败处同时决定它对其它准备工作的影响.
    struct ProductProgramFailure
    {
        Shader::Failure cause;
        bool rejectsRole; ///< 为真时活动代跳过同包的所有固定状态键, 继续准备其它角色. 为假时结束本次推进.
        std::filesystem::path coldFile; ///< 仅磁盘包级拒绝持有实际读取的路径, 供原代重试.
    };
    using ProductProgramResult = std::variant<Shader::RhiProgram, ProductProgramFailure>;

    /// @brief 按已知产品角色消费打包或后台已验证的包, 两条路径使用同一 ABI 和阶段检查.
    [[nodiscard]] ProductProgramResult LoadProductProgram(RHI::Device &device,
        Shader::ProductShader role, const std::filesystem::path &path, const Shader::ProductPackages &packages,
        std::string_view abi, std::span<const Shader::ExpectedActiveResources> expected = {});

    /// @brief 保留产品角色与加载首因. 包级准入拒绝可由活动代跳过整个角色, 设备错误结束本次推进.
    [[noreturn]] void RejectProductProgram(std::string_view roleName, const ProductProgramFailure &failure);
}
