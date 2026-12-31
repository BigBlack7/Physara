#include "Resources.hpp"

/// @file
/// @brief Windows 主模块路径的冷启动查询, 定位程序包和本副本的默认项目配置.

#include <array>
#include <fstream>
#include <string>
#include <string_view>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>

#include "RuntimeResources.hpp"

namespace Physara::Runtime
{
    std::variant<ResourceLocations, Core::BoundedText> LocateResources()
    {
        // 用宽字符保留 Windows 主模块路径. 缓冲区填满按截断处理, 防止从不完整目录解析包.
        std::array<wchar_t, 32768> module{};
        const auto length = GetModuleFileNameW(nullptr, module.data(), static_cast<DWORD>(module.size()));
        if (length == 0 || length >= module.size())
        {
            return Core::BoundedText("Cannot locate the product executable directory");
        }
        const std::filesystem::path executable(std::wstring_view(module.data(), length));
        // 各配置相对 exe 定位包, Renderer 按实际表面和受光角色加载.
        const auto directory = executable.parent_path();
        ResourceLocations result{directory, (directory / EditorUiPackageRelative).lexically_normal(),
                                {(directory / StaticForwardPackageRelative).lexically_normal(),
                                 (directory / StaticDepthPackageRelative).lexically_normal(),
                                 (directory / ForwardDisplayPackageRelative).lexically_normal(),
                                 (directory / StaticForwardPhysicalPackageRelative).lexically_normal(),
                                 (directory / StaticForwardIblPackageRelative).lexically_normal(),
                                 (directory / ForwardSkyPackageRelative).lexically_normal(),
                                 (directory / DisplayColorGradingPackageRelative).lexically_normal(),
                                 (directory / DisplayFxaaPackageRelative).lexically_normal(),
                                 (directory / DisplayScalePackageRelative).lexically_normal(),
                                 (directory / StaticShadowDepthPackageRelative).lexically_normal(),
                                 (directory / StaticCascadePreviewPackageRelative).lexically_normal(),
                                 (directory / StaticSpotShadowPreviewPackageRelative).lexically_normal(),
                                 (directory / StaticPointShadowPreviewPackageRelative).lexically_normal(),
                                 (directory / StaticForwardShadowsPackageRelative).lexically_normal(),
                                 (directory / StaticForwardPhysicalShadowsPackageRelative).lexically_normal(),
                                 (directory / StaticForwardIblShadowsPackageRelative).lexically_normal(),
                                 {(directory / StaticForwardPlusPackageRelative).lexically_normal(),
                                  (directory / StaticForwardPlusPhysicalPackageRelative).lexically_normal(),
                                  (directory / StaticForwardPlusIblPackageRelative).lexically_normal(),
                                  (directory / StaticForwardPlusShadowsPackageRelative).lexically_normal(),
                                  (directory / StaticForwardPlusPhysicalShadowsPackageRelative).lexically_normal(),
                                  (directory / StaticForwardPlusIblShadowsPackageRelative).lexically_normal()},
                                 (directory / StaticCoreGBufferPackageRelative).lexically_normal(),
                                 (directory / StaticSurfaceAuxPackageRelative).lexically_normal(),
                                 {(directory / DeferredLightingPackageRelative).lexically_normal(),
                                  (directory / DeferredLightingPhysicalPackageRelative).lexically_normal(),
                                  (directory / DeferredLightingIblPackageRelative).lexically_normal(),
                                  (directory / DeferredLightingShadowsPackageRelative).lexically_normal(),
                                  (directory / DeferredLightingPhysicalShadowsPackageRelative).lexically_normal(),
                                  (directory / DeferredLightingIblShadowsPackageRelative).lexically_normal()},
                                 // 顺序与 SurfacePreviewIndex 一致. 类型化通道各有独立的片元程序包.
                                 {(directory / SurfaceDepthPreviewPackageRelative).lexically_normal(),
                                  (directory / SurfaceGBufferPreviewPackageRelative).lexically_normal(),
                                  (directory / TaaValidityPreviewPackageRelative).lexically_normal(),
                                  (directory / EnvironmentFacePreviewPackageRelative).lexically_normal(),
                                  (directory / ShadowLayerPreviewPackageRelative).lexically_normal()}}};
        static_assert(std::size(IorSpecularPackageRelatives) == Shader::IorSpecularProgramCount);
        for (std::size_t i = 0; i < result.forward.iorSpecularColors.size(); ++i)
        {
            result.forward.iorSpecularColors[i] = (directory / IorSpecularPackageRelatives[i]).lexically_normal();
        }
        static_assert(std::size(ClearcoatPackageRelatives) == Shader::ClearcoatProgramCount);
        for (std::size_t i = 0; i < result.forward.clearcoatColors.size(); ++i)
        {
            result.forward.clearcoatColors[i] = (directory / ClearcoatPackageRelatives[i]).lexically_normal();
        }
        static_assert(std::size(SheenPackageRelatives) == Shader::SheenProgramCount);
        for (std::size_t i = 0; i < result.forward.sheenColors.size(); ++i)
        {
            result.forward.sheenColors[i] = (directory / SheenPackageRelatives[i]).lexically_normal();
        }
        static_assert(std::size(AnisotropyPackageRelatives) == Shader::AnisotropyProgramCount);
        for (std::size_t i = 0; i < result.forward.anisotropyColors.size(); ++i)
        {
            result.forward.anisotropyColors[i] = (directory / AnisotropyPackageRelatives[i]).lexically_normal();
        }
        static_assert(std::size(IridescencePackageRelatives) == Shader::IridescenceProgramCount);
        for (std::size_t i = 0; i < result.forward.iridescenceColors.size(); ++i)
        {
            result.forward.iridescenceColors[i] = (directory / IridescencePackageRelatives[i]).lexically_normal();
        }
        static_assert(std::size(RefractionPackageRelatives) == Shader::RefractionProgramCount);
        for (std::size_t i = 0; i < result.forward.refractionColors.size(); ++i)
        {
            result.forward.refractionColors[i] = (directory / RefractionPackageRelatives[i]).lexically_normal();
        }
        result.forward.editorOverlay = (directory / EditorOverlayPackageRelative).lexically_normal();
        result.forward.selectionMask = (directory / StaticSelectionMaskPackageRelative).lexically_normal();
        result.forward.staticViewportPick = (directory / StaticViewportPickPackageRelative).lexically_normal();
        result.forward.pickIcons = (directory / PickIconsPackageRelative).lexically_normal();
        result.forward.placementSample = (directory / PlacementSamplePackageRelative).lexically_normal();
        // 供采样器在启动阶段核对主模块, 与程序包共用同一次 Windows 路径查询.
        result.executable = executable;
        return result;
    }

    std::variant<DefaultProject, Core::BoundedText> ReadDefaultProject(const ResourceLocations &program)
    {
        // 安装标记没有路径. 二进制模式下同时接受 LF 和 CRLF, 只认一条完整配置.
        std::ifstream input(program.directory / "Resources/DefaultProject.txt", std::ios::binary | std::ios::ate);
        const auto length = static_cast<std::streamoff>(input.tellg());
        if (length <= 0 || length > 128 * 1024)
        {
            return Core::BoundedText("Missing or invalid Resources/DefaultProject.txt");
        }
        std::string bytes(static_cast<std::size_t>(length), '\0');
        if (!input.seekg(0) || !input.read(bytes.data(), length))
        {
            return Core::BoundedText("Cannot read Resources/DefaultProject.txt");
        }
        std::string_view text(bytes);
        const auto line = [&text]()
        {
            const auto end = text.find('\n');
            auto result = text.substr(0, end);
            text = end == text.npos ? std::string_view{} : text.substr(end + 1);
            if (result.ends_with('\r'))
            {
                result.remove_suffix(1);
            }
            return result;
        };
        // 安装标记后不得附带路径. 开发模式另读一行并严格解码, 最终都交由项目入口检查目录.
        const auto mode = line();
        if (mode == "installed" && text.empty())
        {
            return DefaultProject{program.directory, "installed"};
        }
        const auto path = line();
        if (mode != "development" || !text.empty() || path.empty() || path.find('\0') != path.npos)
        {
            return Core::BoundedText("Invalid project setting in Resources/DefaultProject.txt");
        }
        std::wstring wide(path.size(), L'\0');
        const auto count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path.data(),
            static_cast<int>(path.size()), wide.data(), static_cast<int>(wide.size()));
        if (count == 0)
        {
            return Core::BoundedText("Invalid UTF-8 in Resources/DefaultProject.txt");
        }
        wide.resize(count);
        return DefaultProject{std::filesystem::path(std::move(wide)), "development"};
    }

    std::string_view BuildConfiguration() noexcept { return PHYSARA_BUILD_CONFIG; }
    std::string_view ProductVersion() noexcept { return PHYSARA_PRODUCT_VERSION; }
}
