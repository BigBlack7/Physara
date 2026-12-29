#include "Viewport.hpp"

#include <algorithm>
#include <cfloat>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <limits>

#include <imgui_internal.h>

#include "ImGui/UiTextures.hpp"

/// @file
/// @brief 视口以逻辑坐标布局和命中, 以同批窗口事实计算独立的离屏像素请求.
/// 布局时记录画布, 字体和图像索引. UI 准备时根据实际绑定的颜色补画状态, 不回读新的控件请求.

namespace Physara::Editor::Detail
{
    /// @brief 将合成器给出的等待或拒绝原因映射到短标签. 原因本身不能说明采样了哪一条受光路径.
    static const char *StatusText(UiFallback reason) noexcept
    {
        switch (reason)
        {
        case UiFallback::InvalidIdentity: return "Texture expired";
        case UiFallback::MissingOutput: return "Output unavailable";
        case UiFallback::UploadPending: return "Waiting for upload";
        case UiFallback::InvalidExtent: return "Invalid viewport pixel extent";
        case UiFallback::TextureSizeLimit: return "Device texture size limit";
        case UiFallback::DiagnosticBudget: return "Diagnostic texture budget exceeded";
        case UiFallback::CameraUnavailable: return "Scene camera unavailable";
        case UiFallback::InvalidProjection: return "Invalid camera projection";
        case UiFallback::InvalidImageRect: return "Camera image does not fit the viewport";
        case UiFallback::InvalidSampling: return "Invalid camera sampling profile";
        case UiFallback::ScenePreparationFailed: return "Scene preparation failed";
        case UiFallback::ScenePipelineUnavailable: return "Scene pipeline unavailable";
        case UiFallback::ShaderPending: return "Preparing shaders";
        case UiFallback::SceneResidencyPending: return "Waiting for scene residency";
        case UiFallback::SceneResidencyLimit: return "Scene residency budget exceeded";
        case UiFallback::SceneAttachmentLimit: return "Scene attachment limit exceeded";
        case UiFallback::SceneUnsupported: return "Unsupported scene geometry";
        case UiFallback::SceneUploadLimit: return "Scene upload limit exceeded";
        case UiFallback::SceneLightTableRejected: return "Visible light table rejected";
        case UiFallback::EnvironmentPending: return "Preparing HDR environment or DFG";
        case UiFallback::EnvironmentRejected: return "HDR environment unavailable";
        case UiFallback::DisplayUnavailable: return "Display processing unavailable";
        case UiFallback::RetainedOutput: return "Frame failed";
        case UiFallback::FrameFailed: return "Frame failed";
        case UiFallback::None: return "";
        }
        return "";
    }

    const ImDrawCmd *ViewportImage::FindDraw(const ImDrawData &data) const noexcept
    {
        if (!firstIndex || list == nullptr || std::ranges::find(data.CmdLists, list) == data.CmdLists.end())
        {
            return nullptr;
        }
        // ImGui 可合并相邻命令. 用图像首个索引在封存的绘制区间内定位.
        for (const auto &draw : list->CmdBuffer)
        {
            if (draw.UserCallback == nullptr && draw.IdxOffset <= *firstIndex &&
                *firstIndex - draw.IdxOffset < draw.ElemCount)
            {
                return &draw;
            }
        }
        return nullptr;
    }

    std::optional<ViewportRegion> ViewportImage::Region(const ImDrawData &data) const noexcept
    {
        const auto *draw = FindDraw(data);
        if (!draw)
        {
            return std::nullopt;
        }
        const auto right = origin.x + size.x;
        const auto bottom = origin.y + size.y;
        const ViewportRegion region{{origin.x, origin.y, right, bottom},
            {std::max(origin.x, draw->ClipRect.x), std::max(origin.y, draw->ClipRect.y),
             std::min(right, draw->ClipRect.z), std::min(bottom, draw->ClipRect.w)}};
        return region.clip[0] < region.clip[2] && region.clip[1] < region.clip[3] ?
            std::optional(region) : std::nullopt;
    }

    // 逻辑画布只换算一次, View 的有效像素区域继续负责留边和半开边界.
    std::optional<std::array<double, 2>> ViewportRegion::ImageUv(const Renderer::ViewImageLayout &layout,
        double x, double y) const noexcept
    {
        if (!(x >= clip[0] && x < clip[2] && y >= clip[1] && y < clip[3]))
        {
            return std::nullopt;
        }
        return layout.ImageUv((x - canvas[0]) * layout.outputExtent.width / (canvas[2] - canvas[0]),
                              (y - canvas[1]) * layout.outputExtent.height / (canvas[3] - canvas[1]));
    }

    // 按事件发生位置查询当轮窗口遮挡. 不复用批末 HoveredWindow, 也不因正在拖窗口强行命中视口.
    bool ViewportLayout::OwnsPointer(Platform::LogicalPoint position) const noexcept
    {
        ImGuiWindow *hovered = nullptr;
        ImGui::FindHoveredWindowEx(ImVec2(static_cast<float>(position.x), static_cast<float>(position.y)),
                                  true, &hovered, nullptr);
        return hovered && hovered->ID == window;
    }

    /// @brief 读取这份颜色实际使用的受光路径名. 材质和阴影诊断返回空指针, 由调用者标明诊断模式.
    /// 阴影诊断可以保留原受光模式, 因此还要检查级联和局部光选择.
    static const char *LightingPathName(const Renderer::RenderedScene &scene) noexcept
    {
        return scene.IsLighting() ? OpaquePathNames[std::size_t(scene.opaquePath)] : nullptr;
    }

    const char *PreviewExclusion(Renderer::MaterialDrawSkipReason reason) noexcept
    {
        using enum Renderer::MaterialDrawSkipReason;
        switch (reason)
        {
        case RequiresPhysicalRefraction: return "Transmission needs Physical Lighting with shadow diagnostics off";
        case UnsupportedBlend: return "Unsupported BLEND material";
        case ShadowBlend: return "No BLEND in shadow diagnostics";
        case ObjectTransform: return "Invalid object transform";
        case TangentFrame: return "Missing tangent frame";
        }
        return "Unknown exclusion";
    }

    // 摘要优先保留缺席对象数. Guide 另列全部原因与槽数, 不把同一对象按原因重复加总.
    static void AppendCoverage(Core::BoundedText &label, const Renderer::PreviewCoverage &coverage, bool compact)
    {
        char line[112];
        std::snprintf(line, sizeof(line), "%u %s%s", coverage.candidates, compact ? "object" : "candidate",
                      coverage.candidates == 1 ? "" : "s");
        label.Append(line);
        if (coverage.missing)
        {
            std::snprintf(line, sizeof(line), " / %u missing", coverage.missing);
            label.Append(line);
        }
        if (coverage.partial)
        {
            std::snprintf(line, sizeof(line), " / %u partial", coverage.partial);
            label.Append(line);
        }
        if (compact)
        {
            return;
        }
        const auto causes = std::ranges::count_if(coverage.excluded, [](const auto &row) { return row.objects != 0; });
        if (causes > 1)
        {
            std::snprintf(line, sizeof(line), " - %u reasons", static_cast<unsigned>(causes));
            label.Append(line);
            return;
        }
        for (std::size_t i = 0; i < coverage.excluded.size(); ++i)
        {
            if (coverage.excluded[i].objects)
            {
                label.Append(" - ");
                const auto reason = static_cast<Renderer::MaterialDrawSkipReason>(i);
                // 透射的完整条件留给可换行的 Guide. 摘要只标类别, 给缺席数量留出空间.
                label.Append(reason == Renderer::MaterialDrawSkipReason::RequiresPhysicalRefraction ?
                    "transmission" : PreviewExclusion(reason));
                break;
            }
        }
    }

    // 摘要按同轮合成器实际选择生成. 旧图的标签与本次失败分开, 不借用上一受光图补本次统计.
    void ViewportImage::DrawStatus(ImDrawList &status, const ImDrawCmd &draw, UiFallback reason,
        const Renderer::ViewOutput *output, bool retained,
        const std::optional<Renderer::PreviewCoverage> &rejected) const
    {
        Core::BoundedText label;
        const bool compact = legend.z - legend.x < 26.f * fontSize;
        if (retained || reason != UiFallback::None || !output)
        {
            if (retained && output)
            {
                label.Assign("Read-only ");
                label.Append(output->scene ? ScenePreviewName(*output->scene) : "Test image");
            }
            else
            {
                label.Assign("Placeholder");
            }
            if (!compact || rejected)
            {
                label.Append(" / ");
                label.Append(StatusText(reason));
            }
            label.Append("\n");
            if (rejected)
            {
                AppendCoverage(label, *rejected, compact);
            }
            else
            {
                label.Append(compact ? StatusText(reason) : "No picks or handles / Counts unconfirmed");
            }
        }
        else if (output->scene)
        {
            const auto &scene = *output->scene;
            label.Assign(ScenePreviewName(scene));
            if (const auto *path = LightingPathName(scene))
            {
                if (!compact)
                {
                    label.Append(" / ");
                    label.Append(path);
                }
                label.Append(pickPending ? " / Picking..." : pickFailed ? " / Pick failed" : " / Pick");
            }
            else
            {
                label.Append(compact ? " / No picks" : " / No picks or handles");
            }
            if (scene.degradation && !scene.coverage.missing && !scene.coverage.partial)
            {
                label.Append(" / Limited");
            }
            label.Append("\n");
            AppendCoverage(label, scene.coverage, compact);
            if (!compact && !scene.coverage.missing && !scene.coverage.partial && scene.IsLighting())
            {
                label.Append(" / Click through BLEND");
            }
        }
        else
        {
            label.Assign("Test image / No picks\nOpen a scene to preview geometry");
        }
        status._ResetForNewFrame();
        auto band = *this;
        band.origin = {legend.x, legend.y};
        band.size = {legend.z - legend.x, legend.w - legend.y};
        // 字形来自封存时的 atlas. 对极窄栏和长数值只在完整字符后省略, 详情入口始终在上方.
        Core::BoundedText fitted;
        const auto text = label.View();
        // 按两行各自的可用宽度截短. 禁用自动换行, 以免第一行的余文占用第二行的数量位置.
        const auto split = text.find('\n');
        for (auto row : {text.substr(0, split), text.substr(split + 1)})
        {
            const auto width = band.size.x - 8.f;
            const auto *end = row.data() + row.size();
            if (font->CalcTextSizeA(fontSize, FLT_MAX, 0, row.data(), end).x > width)
            {
                const auto remaining = std::max(0.f, width - font->CalcTextSizeA(fontSize, FLT_MAX, 0, "...").x);
                const char *cut = nullptr;
                font->CalcTextSizeA(fontSize, remaining, 0, row.data(), end, &cut);
                fitted.Append(row.substr(0, static_cast<std::size_t>(cut - row.data())));
                fitted.Append("...");
            }
            else
            {
                fitted.Append(row);
            }
            if (row.data() == text.data())
            {
                fitted.Append("\n");
            }
        }
        band.DrawLabel(status, draw.ClipRect, fitted.View(), false);
    }

    void ViewportImage::DrawLabel(ImDrawList &status, ImVec4 clipRect, std::string_view label, bool wrap) const
    {
        const ImVec2 min(std::max(origin.x, clipRect.x), std::max(origin.y, clipRect.y));
        const ImVec2 max(std::min(origin.x + size.x, clipRect.z), std::min(origin.y + size.y, clipRect.w));
        if (min.x >= max.x || min.y >= max.y || label.empty())
        {
            return;
        }
        constexpr float Inset = 4.0f;
        // 标签沿用封存图像的裁剪, 字号与 atlas. 布局阶段已为固定的 ASCII 状态文字预备字形.
        status.PushClipRect(min, max);
        status.PushTexture(font->OwnerAtlas->TexRef);
        const auto wrapWidth = wrap ? std::max(fontSize, max.x - min.x - 2 * Inset) : 0.f;
        const auto height = 2 * Inset + (wrap ? font->CalcTextSizeA(fontSize, (std::numeric_limits<float>::max)(),
            wrapWidth, label.data(), label.data() + label.size()).y :
            fontSize * static_cast<float>(1 + std::ranges::count(label, '\n')));
        status.AddRectFilled(min, ImVec2(max.x, std::min(max.y, min.y + height)),
                             IM_COL32(30, 24, 32, 255));
        status.AddText(font, fontSize, ImVec2(min.x + Inset, min.y + Inset), IM_COL32_WHITE,
                       label.data(), label.data() + label.size(), wrapWidth);
        status.PopTexture();
        status.PopClipRect();
    }

    // 两个入口各自传入对应颜色的输出画幅. 场景色可先按另一尺寸渲染, 测试图只用一套栅格.
    Core::BoundedText DisplayDescription(const Renderer::RenderedScene *scene, Renderer::ViewExtent display) noexcept
    {
        Core::BoundedText label;
        char line[128];
        const bool physical = scene && scene->display.profile == Renderer::DisplayProfile::AcesSdr;
        if (scene)
        {
            const auto *path = LightingPathName(*scene);
            std::snprintf(line, sizeof(line), "%s / %s / AA %s", path ? path : ScenePreviewName(*scene),
                          physical ? "Filament ACES" : "Linear clamp",
                          AaNames[std::size_t(scene->display.antiAliasing)]);
            label.Append(line);
        }
        else
        {
            label.Append("Test image / AA None");
        }
        const auto render = scene ? scene->renderLayout.outputExtent : display;
        std::snprintf(line, sizeof(line), "\nRender %u x %u / Output %u x %u",
                      render.width, render.height, display.width, display.height);
        label.Append(line);
        if (physical)
        {
            const auto &grade = scene->display.colorGrading;
            std::snprintf(line, sizeof(line), "\nTemperature %.6g / Tint %.6g\nContrast %.6g / Saturation %.6g",
                          grade.temperature, grade.tint, grade.contrast, grade.saturation);
            label.Append("\nSDR sRGB / 1 sample");
            label.Append(line);
        }
        else
        {
            label.Append("\nColor grading bypassed for this preview");
        }
        return label;
    }

    void ViewportImage::DrawDisplayStatus(ImDrawList &status, const Renderer::ViewOutput *output,
                                          bool retained, UiFallback reason) const
    {
        using namespace Renderer;
        const ImVec2 min(std::max(origin.x, clip.x), std::max(origin.y, clip.y));
        const ImVec2 max(std::min(origin.x + size.x, clip.z), std::min(origin.y + size.y, clip.w));
        if (min.x >= max.x || min.y >= max.y)
        {
            return;
        }

        Core::BoundedText label;
        char line[128];
        if (output)
        {
            // 旧场景色已有提交票据. 尚待接受的候选与没有场景回执的测试图只能标注 View 输出代.
            const auto *scene = output->scene ? &*output->scene : nullptr;
            if (retained && scene)
            {
                std::snprintf(line, sizeof(line), "Previous accepted / ticket %llu",
                              static_cast<unsigned long long>(scene->submission));
            }
            else
            {
                std::snprintf(line, sizeof(line), "%s / View frame %llu",
                              retained ? "Previous accepted" : "Pending acceptance",
                              static_cast<unsigned long long>(output->generation));
            }
            label.Assign(line);
            label.Append("\n");
            label.Append(DisplayDescription(scene, output->layout.outputExtent).View());
        }
        else
        {
            label.Assign(reason == UiFallback::None ? "Viewport is not sampled" : "Viewport output unconfirmed");
        }
        if (reason != UiFallback::None)
        {
            label.Append("\n");
            label.Append(StatusText(reason));
        }

        // 保持文字的原始滚动位置. 列表插入原窗口之后, 仍被更高层窗口的绘制覆盖.
        const auto body = label.View();
        status._ResetForNewFrame();
        status.PushClipRect(min, max);
        status.PushTexture(font->OwnerAtlas->TexRef);
        status.AddText(font, fontSize, origin, ImGui::GetColorU32(ImGuiCol_Text),
                       body.data(), body.data() + body.size(), size.x);
        status.PopTexture();
        status.PopClipRect();
    }

    Core::BoundedText SurfacePreviewLabel(std::string_view text) noexcept
    {
        // 诊断路径到准备阶段才确定. 逐码点转义, 避免在封存后向字体图集请求新字形.
        Core::BoundedText label;
        while (!text.empty() && !label.WasTruncated())
        {
            unsigned codepoint = static_cast<unsigned char>(text.front());
            const auto bytes = codepoint < 128 ? 1 :
                ImTextCharFromUtf8(&codepoint, text.data(), text.data() + text.size());
            if (codepoint >= 32 && codepoint <= 126)
            {
                label.Append(text.substr(0, 1));
            }
            else
            {
                char digits[8];
                const auto written = std::to_chars(digits, digits + sizeof(digits), codepoint, 16);
                label.Append("\\u{");
                label.Append({digits, static_cast<std::size_t>(written.ptr - digits)});
                label.Append("}");
            }
            text.remove_prefix(static_cast<std::size_t>(bytes));
        }
        return label;
    }

    std::optional<Renderer::ViewExtent> MeasureViewport(double width, double height,
                                                        const Platform::WindowState &window, float renderScale) noexcept
    {
        const auto logical = window.clientSizeLogical;
        const auto framebuffer = window.framebufferSizePixels;
        if (logical.width == 0 || logical.height == 0)
        {
            return std::nullopt;
        }
        // 内容缩放已用于 UI 样式, 这里仅使用实际 framebuffer 与逻辑窗口的比例.
        const double x = std::floor(width * framebuffer.width / logical.width * renderScale);
        const double y = std::floor(height * framebuffer.height / logical.height * renderScale);
        constexpr auto MaxDimension = static_cast<double>(std::numeric_limits<std::uint32_t>::max());
        if (!std::isfinite(x) || !std::isfinite(y) || x < 1 || y < 1 || x > MaxDimension || y > MaxDimension)
        {
            return std::nullopt;
        }
        return Renderer::ViewExtent{static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y)};
    }

    // 两套尺寸从同一未取整的逻辑范围独立换算, 不能把已取整的显示宽高再乘比例.
    // 换算失败仍封存请求身份, 由 View 报告原因.
    std::optional<Renderer::ViewportRequest> Viewport::Request(const ViewportLayout &layout,
                                                                 const Platform::WindowState &window,
                                                                 const Renderer::ViewSettings &settings) const noexcept
    {
        if (!layout.image.list || settings.view != m_View)
        {
            return std::nullopt;
        }
        const auto extent = MeasureViewport(layout.image.size.x, layout.image.size.y, window, settings.requestedScale);
        const auto output = settings.requestedScale == 1.0f ? extent :
            MeasureViewport(layout.image.size.x, layout.image.size.y, window, 1.0f);
        return Renderer::ViewportRequest{m_View, extent.value_or(Renderer::ViewExtent{}),
                                         output.value_or(Renderer::ViewExtent{}), settings.requestRevision};
    }

    // 只封存逻辑图像和状态文字需要的字形. 正常候选与安全 UI 随后可在同一布局上分别解析.
    ViewportLayout Viewport::Draw() const
    {
        const auto size = ImGui::GetContentRegionAvail();
        ViewportLayout result;
        if (!m_View.IsValid() || size.x <= 0 || size.y <= 0)
        {
            return result;
        }
        // 先封存逻辑图像. 比例应用后, 本轮准备会解析实际颜色或在同一位置合成原因.
        result.image = ViewportImage::Draw(EncodeUiTexture(m_Texture), size);
        if (result.image.list)
        {
            result.window = ImGui::GetCurrentWindowRead()->ID;
        }
        return result;
    }

    /// @brief 在当前 ImGui 窗口借用列表和字体, 记录插入图像或占位项之前的逻辑原点与裁剪.
    /// 返回值仅供本轮使用. 普通图像随后补首索引, 诊断画布的顶点由合成器生成.
    static ViewportImage CaptureCanvas(ImTextureID token, ImVec2 size)
    {
        const auto min = ImGui::GetCursorScreenPos();
        const auto *list = ImGui::GetWindowDrawList();
        const auto clipMin = list->GetClipRectMin();
        const auto clipMax = list->GetClipRectMax();
        // 预备状态正文和路径转义需要的 ASCII 字形, 保持封存后的 atlas 集合稳定.
        auto *baked = ImGui::GetFontBaked();
        for (ImWchar character = 32; character <= 126; ++character)
        {
            static_cast<void>(baked->FindGlyph(character));
        }
        return {list, {}, token, min, size, {clipMin.x, clipMin.y, clipMax.x, clipMax.y},
                ImGui::GetFont(), ImGui::GetFontSize()};
    }

    ViewportImage ViewportImage::Draw(ImTextureID token, ImVec2 size)
    {
        auto image = CaptureCanvas(token, size);
        const auto first = image.list->IdxBuffer.Size;
        ImGui::Image(ImTextureRef(token), size);
        if (image.list->IdxBuffer.Size == first)
        {
            // 完全裁掉的 Image 不产生索引, 不能把后续控件的首个绘制命令当成视口.
            return {};
        }
        image.firstIndex = static_cast<unsigned>(first);
        return image;
    }

    ViewportImage ViewportImage::Reserve(ImTextureID token, ImVec2 size)
    {
        auto image = CaptureCanvas(token, size);
        // 先让本窗口取得控件的命中区域. 即使布局留下了位置, 合成器仍按拟合后的像素裁剪决定是否采样.
        ImGui::InvisibleButton("##InspectSurface", size);
        return image;
    }

    ViewportImage ViewportImage::ReserveDisplayStatus()
    {
        const float width = std::max(ImGui::GetContentRegionAvail().x, ImGui::GetFontSize());
        // 同一封存位置可显示旧图或新候选. 按各行宽引用完整格式的最长常见标签, 预留窄面板的换行空间.
        constexpr const char *example = "Previous accepted / ticket 18446744073709551615\n"
            "Directional CSM / Filament ACES / AA None\nRender 16384 x 16384 / Output 16384 x 16384\n"
            "SDR sRGB / 1 sample\nTemperature -0.123456 / Tint -0.123456\n"
            "Contrast 0.123456 / Saturation 0.123456\nScene attachment limit exceeded";
        return Reserve(ImTextureID_Invalid, {width, ImGui::CalcTextSize(example, nullptr, false, width).y});
    }
}
