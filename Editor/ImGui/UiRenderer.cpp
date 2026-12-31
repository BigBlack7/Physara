#include "UiRenderer.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <limits>
#include <new>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

#include <Core/FrameArena.hpp>
#include <DeviceHost.hpp>
#include <EditorUi/Bindings.hpp>
#include <Renderer/FrameGraph.hpp>
#include <Shader/RhiProgram.hpp>

#include "Viewport/Viewport.hpp"

/// @file
/// @brief 准备封存的 UI 值, 声明上传及 Raster, 消费同一次图执行的提交回执.
/// 普通 draw 解析成帧内版本, 执行时按精确权限建立绑定. 纹理请求借用到确认或取消.

namespace Physara::Editor::Detail
{
    namespace UiShader = Shader::Generated::EditorUi;

    static constexpr std::size_t GeometryBudget = 8 * 1024 * 1024;
    static constexpr auto TargetFormat = RHI::Format::SRGBA8_UNORM;
    // 索引按固定 ImGui 编译配置取数. 顶点色的四个字节与 RGBA8 输入顺序一致.
    static constexpr auto IndexFormat = sizeof(ImDrawIdx) == 2 ? RHI::Format::R16_UINT : RHI::Format::R32_UINT;
    static_assert(std::is_unsigned_v<ImDrawIdx> && (sizeof(ImDrawIdx) == 2 || sizeof(ImDrawIdx) == 4));
    static_assert(std::endian::native == std::endian::little);
    static_assert(IM_COL32_R_SHIFT == 0 && IM_COL32_G_SHIFT == 8 && IM_COL32_B_SHIFT == 16 && IM_COL32_A_SHIFT == 24);
    static_assert(sizeof(ImVec2) == 2 * sizeof(float) && sizeof(ImDrawVert::col) == 4);
    static_assert(sizeof(UiShader::UiProjection) <= RHI::ConstantBufferOffsetSizeAlignment);
    using ProjectionBytes = std::array<std::byte, sizeof(UiShader::UiProjection)>;

    /// @brief reset 独立表示状态重建, 普通 draw 从 token 解析到帧内绑定索引.
    struct UiDraw
    {
        RHI::Rect clip;
        RHI::DrawArguments arguments;
        UiTextureId token;
        bool reset = true;
        std::size_t binding = 0;
    };

    /// @brief 几何元素数或已打包区段的起止偏移.
    struct GeometrySize
    {
        std::size_t vertices = 0;
        std::size_t indices = 0;
        std::size_t commands = 0;

        [[nodiscard]] std::size_t Bytes() const noexcept
        {
            return vertices * sizeof(ImDrawVert) + indices * sizeof(ImDrawIdx);
        }
    };

    static constexpr std::size_t PreviewChoices = std::size_t(SurfacePreviewIssue::Omitted);
    using PreviewLists = std::array<std::optional<ImDrawList>, PreviewChoices>;

    /// @brief 单个选择在 CPU 后缀内的范围. 区段共用普通几何的上传前缀.
    struct PreviewGeometry
    {
        GeometrySize begin, end;
        bool drawable = false;
        bool budgetRejected = false; ///< 可见候选无法与普通几何一起满足预算.
    };

    /// @brief 从封存帧提取的一次录制输入. 按 draw 顺序保存 scissor 和绑定.
    /// 顶点和索引借用帧槽区段, 投影字节由批次拥有. 三者在图执行结束前均须保持稳定.
    /// 驻留快照保留准备时的原纹理和导入事实, 注销 registry 不影响本批构图.
    /// 无普通可见 draw 时不声明几何上传和 Raster, 纹理候选由图活性裁剪.
    struct UiBatch
    {
        // MSVC Debug 会为空容器分配代理. 显式 count 构造允许准备入口捕获分配失败.
        UiBatch() : draws(0), residents(0)
        {
        }

        RHI::CommandListHandle recorded; ///< 完整录制使用的列表, 供 Finish 核对回执对象.
        Platform::WindowExtent extent;
        ProjectionBytes projection;
        std::span<std::byte> vertices;
        std::span<std::byte> indices;
        std::vector<UiDraw> draws;
        std::vector<UiResidentSnapshot> residents; ///< 本批普通可见 draw 的外部驻留快照, 按 token 去重.
        UiTextureUploads uploads;
        RHI::BufferHandle vertexBuffer;
        RHI::BufferHandle indexBuffer;
        std::uint64_t uploadsGeneration = 0; ///< 可早于 Raster 声明, 但必须消费同一图和帧槽绑定表.
        std::uint64_t graphGeneration = 0;
        bool hasDraws = false;
        bool usesDiagnosticOutput = false;
        bool usesSurfacePreview = false;
        GizmoPresentation gizmo = GizmoPresentation::Absent;
        std::array<std::size_t, 3> gizmoUploadBytes{}; ///< 投影, 顶点, 索引写入各自包含的手柄字节.
        GeometrySize ordinary;
        std::size_t previewInsert = 0;
        std::array<PreviewGeometry, PreviewChoices> previews;
        std::optional<Core::BoundedText> unavailablePreviewReason; ///< 可见 Unavailable 标签的原始正文.

        [[nodiscard]] PreviewGeometry Preview(SurfacePreviewIssue issue) const noexcept
        {
            return issue == SurfacePreviewIssue::Omitted ? PreviewGeometry{} : previews[std::size_t(issue)];
        }

        // 上传分为投影, 顶点和索引三笔. 手柄共用后两笔, 每笔另记手柄实际贡献供上传试算.
        [[nodiscard]] std::array<std::size_t, 3> GeometryUploadBytes(SurfacePreviewIssue issue) const noexcept
        {
            const auto chosen = Preview(issue);
            if (!hasDraws && !chosen.drawable)
            {
                return {};
            }
            return {projection.size(), (ordinary.vertices + chosen.end.vertices - chosen.begin.vertices) * sizeof(ImDrawVert),
                    (ordinary.indices + chosen.end.indices - chosen.begin.indices) * sizeof(ImDrawIdx)};
        }
    };

    /// @brief 准备值的控制对象. owner 与 batch 一起解除后, 外部句柄可以安全地过期.
    struct UiFrameData
    {
        ~UiFrameData()
        {
            if (owner != nullptr)
            {
                owner->Complete(*this, nullptr);
            }
        }

        UiRenderer *owner = nullptr;
        std::optional<UiBatch> batch{std::in_place};
    };

    /// @brief 先由批次析构结束尾部借用, 再归还本次失败准备所占的空间.
    struct ArenaTail
    {
        Core::FrameArena &arena;
        const std::size_t used = arena.Used();
        bool keep = false;

        ~ArenaTail()
        {
            if (!keep)
            {
                arena.Rewind(used);
            }
        }
    };

    // 固定 ImGui 用函数地址标记 reset. 录制器识别该地址后经公共 RHI 执行重建.
    static void ResetRenderState(const ImDrawList *, const ImDrawCmd *)
    {
    }

    // Pipeline 与目标共享格式和样本合同, 尺寸在每轮准备时单独校验.
    static RHI::FramebufferInfo UiFramebufferInfo()
    {
        return RHI::FramebufferInfo().AddColorFormat(TargetFormat);
    }

    /// @brief 从逻辑左上坐标得到 NDC, 像素比例另用于 scissor.
    static bool PrepareProjection(const ImDrawData &data, UiShader::UiProjection &projection)
    {
        if (!std::isfinite(data.DisplaySize.x) || !std::isfinite(data.DisplaySize.y) ||
            data.DisplaySize.x <= 0.0f || data.DisplaySize.y <= 0.0f ||
            !std::isfinite(data.FramebufferScale.x) || !std::isfinite(data.FramebufferScale.y) ||
            data.FramebufferScale.x <= 0.0f || data.FramebufferScale.y <= 0.0f)
        {
            return false;
        }
        projection.scale = {2.0f / data.DisplaySize.x, -2.0f / data.DisplaySize.y};
        projection.bias = {-1.0f - data.DisplayPos.x * projection.scale[0],
                           1.0f - data.DisplayPos.y * projection.scale[1]};
        return std::ranges::all_of(projection.scale, [](float value) { return std::isfinite(value); }) &&
               std::ranges::all_of(projection.bias, [](float value) { return std::isfinite(value); });
    }

    // 半开裁剪区间按像素中心转换. 在整数转换之前夹取, 保持 RHI 左上行序.
    static int ClipEdge(float coordinate, float origin, float scale, std::uint32_t extent) noexcept
    {
        const double pixel = (static_cast<double>(coordinate) - origin) * scale;
        return static_cast<int>(std::ceil(std::clamp(pixel, 0.0, static_cast<double>(extent)) - 0.5));
    }

    // 将四条逻辑边转换为同一像素范围内的 scissor. 非有限输入由准备阶段拒绝.
    static std::optional<RHI::Rect> ClipRect(const ImVec4 &clip, const ImDrawData &data,
                                            Platform::WindowExtent extent) noexcept
    {
        if (!std::isfinite(clip.x) || !std::isfinite(clip.y) || !std::isfinite(clip.z) || !std::isfinite(clip.w))
        {
            return std::nullopt;
        }
        return RHI::Rect(ClipEdge(clip.x, data.DisplayPos.x, data.FramebufferScale.x, extent.width),
                         ClipEdge(clip.z, data.DisplayPos.x, data.FramebufferScale.x, extent.width),
                         ClipEdge(clip.y, data.DisplayPos.y, data.FramebufferScale.y, extent.height),
                         ClipEdge(clip.w, data.DisplayPos.y, data.FramebufferScale.y, extent.height));
    }

    // 写入计划和几何准备共用可见性条件, 以同一个像素裁剪判断普通命令是否消费资源.
    static bool HasVisibleIndices(const ImDrawCmd &draw, const RHI::Rect &clip) noexcept
    {
        return draw.ElemCount != 0 && clip.Width() > 0 && clip.Height() > 0;
    }

    // 首次上传前托管图集还没有 token. 按元数据地址找真实读者, 视口则按已有 token 匹配.
    static bool HasTextureSample(const ImDrawData &drawData, Platform::WindowExtent extent,
                                 ImTextureID token, const ImTextureData *managed) noexcept
    {
        for (const auto *list : drawData.CmdLists)
        {
            // 同一视口 token 可被多个 Image 使用. 任一普通绘制有非空像素裁剪, 就应为该 View 保留准备机会.
            for (const auto &draw : list->CmdBuffer)
            {
                const auto &ref = draw.TexRef;
                if (!draw.UserCallback && ref._TexData == managed && (managed || ref._TexID == token))
                {
                    const auto clip = ClipRect(draw.ClipRect, drawData, extent);
                    if (clip && HasVisibleIndices(draw, *clip))
                    {
                        return true;
                    }
                }
            }
        }
        return false;
    }

    bool UiRenderer::HasViewSample(const ImDrawData &drawData, Platform::WindowExtent extent,
                                   ImTextureID token) noexcept
    {
        UiShader::UiProjection projection;
        return token != ImTextureID_Invalid && drawData.Valid &&
            extent.width <= static_cast<std::uint32_t>(std::numeric_limits<int>::max()) &&
            extent.height <= static_cast<std::uint32_t>(std::numeric_limits<int>::max()) &&
            PrepareProjection(drawData, projection) && HasTextureSample(drawData, extent, token, nullptr);
    }

    /// @brief 当前栅格拟合后的逻辑边界及可见裁剪, 两者共用同一次像素判断.
    struct FittedSurfacePreview
    {
        ImVec2 start, end;
        ImVec4 clip;
    };

    // 同一封存画布供需求登记及实际生成. 像素裁剪为空时, 不登记冷态 Pipeline 或预览几何.
    static std::optional<FittedSurfacePreview> FitSurfacePreview(const ViewportImage &layout, const ImDrawData &data,
        Platform::WindowExtent extent, Renderer::ViewExtent raster) noexcept
    {
        if (!layout.list || std::ranges::find(data.CmdLists, layout.list) == data.CmdLists.end())
        {
            return {};
        }
        ImVec2 size = layout.size;
        if (raster.width != 0 && raster.height != 0)
        {
            const auto scale = data.FramebufferScale;
            // 像素宽高比换回逻辑坐标后再适配. 两轴比例可能不同, 放大不改变生产栅格.
            const float aspect = float(raster.width) / float(raster.height) * scale.y / scale.x;
            size.x = std::min(size.x, size.y * aspect);
            size.y = size.x / aspect;
        }
        // 保留完整 UV, 在封存画布内平移放大的图元. 留边只作居中, 避免拖出空白.
        const auto offset = [](float available, float image, float pan)
        {
            return (available - image) * (available > image ? 0.5f : pan);
        };
        size.x *= layout.magnification;
        size.y *= layout.magnification;
        const auto &origin = layout.origin;
        const ImVec2 start{origin.x + offset(layout.size.x, size.x, layout.pan.x),
                           origin.y + offset(layout.size.y, size.y, layout.pan.y)};
        const ImVec2 end{start.x + size.x, start.y + size.y};
        const ImVec4 clip{std::max({origin.x, layout.clip.x, start.x}), std::max({origin.y, layout.clip.y, start.y}),
                          std::min({end.x, layout.clip.z, origin.x + layout.size.x}),
                          std::min({end.y, layout.clip.w, origin.y + layout.size.y})};
        const auto pixels = ClipRect(clip, data, extent);
        return pixels && pixels->Width() > 0 && pixels->Height() > 0 ?
            std::optional(FittedSurfacePreview{start, end, clip}) : std::nullopt;
    }

    // 按本次候选的转换尺寸和 View 颜色代生成图外说明. 历史提交号只由工作区显示.
    static void PreviewCaption(char (&text)[320], const SurfacePreviewInput &surface, std::uint64_t frame) noexcept
    {
        if (const auto &t = surface.typed)
        {
            char resource[128]{};
            if (t->light.generation)
            {
                std::snprintf(resource, sizeof(resource), " C%u L%u Light %u:%llu",
                              t->selection, t->range.firstLayer, t->light.index, t->light.generation);
            }
            else if (t->format != RHI::Format::R8_UINT)
            {
                std::snprintf(resource, sizeof(resource), " Face %u Layer %u", t->selection, t->range.firstLayer);
            }
            std::snprintf(text, sizeof(text), "%ux%u -> %ux%u Rev %llu\nView %llu%s",
                          t->source.width, t->source.height, t->output.width, t->output.height,
                          t->revision, frame, resource);
        }
        else if (const auto &level = surface.level)
        {
            if (level->ambientOcclusion)
            {
                std::snprintf(text, sizeof(text), "AO %ux%u View %llu", level->extent.width, level->extent.height, frame);
            }
            else
            {
                std::snprintf(text, sizeof(text), "Mip %u %ux%u View %llu", level->mip,
                              level->extent.width, level->extent.height, frame);
            }
        }
    }

    bool UiRenderer::HasSurfacePreviewSample(const ImDrawData &data, Platform::WindowExtent extent,
                                              const ViewportImage &preview, Renderer::ViewExtent raster) noexcept
    {
        UiShader::UiProjection projection;
        return raster.width && raster.height && data.Valid &&
            extent.width <= static_cast<std::uint32_t>(std::numeric_limits<int>::max()) &&
            extent.height <= static_cast<std::uint32_t>(std::numeric_limits<int>::max()) &&
            PrepareProjection(data, projection) && FitSurfacePreview(preview, data, extent, raster).has_value();
    }

    // 合成器生成的原因列表和 ImGui 封存列表使用同一总几何预算.
    static bool AddGeometry(const ImDrawList &list, GeometrySize &size) noexcept
    {
        if (list.VtxBuffer.Size < 0 || list.IdxBuffer.Size < 0 || list.CmdBuffer.Size < 0)
        {
            return false;
        }
        size.vertices += static_cast<std::size_t>(list.VtxBuffer.Size);
        size.indices += static_cast<std::size_t>(list.IdxBuffer.Size);
        size.commands += static_cast<std::size_t>(list.CmdBuffer.Size);
        return size.Bytes() <= GeometryBudget && size.commands <= GeometryBudget / sizeof(UiDraw);
    }

    // 在分配和访问列表数据前核对封存的计数. 准备的命令副本也有固定字节预算.
    static std::optional<GeometrySize> MeasureGeometry(const ImDrawData &data)
    {
        if (!data.Valid || data.CmdListsCount < 0 || data.CmdListsCount != data.CmdLists.Size)
        {
            return std::nullopt;
        }
        GeometrySize size;
        for (const auto *list : data.CmdLists)
        {
            if (list == nullptr || !AddGeometry(*list, size))
            {
                return std::nullopt;
            }
        }
        if (size.vertices != static_cast<std::size_t>(data.TotalVtxCount) ||
            size.indices != static_cast<std::size_t>(data.TotalIdxCount))
        {
            return std::nullopt;
        }
        return size;
    }

    // 先核对索引子区间, 再验证它相对于 VtxOffset 的顶点访问. RHI 只看到拼接后的缓冲.
    static bool HasValidDrawRange(const ImDrawList &list, const ImDrawCmd &draw) noexcept
    {
        const auto indexCount = static_cast<std::uint32_t>(list.IdxBuffer.Size);
        const auto vertexCount = static_cast<std::uint32_t>(list.VtxBuffer.Size);
        if (draw.IdxOffset > indexCount || draw.ElemCount > indexCount - draw.IdxOffset ||
            draw.VtxOffset >= vertexCount)
        {
            return false;
        }
        const std::span indices(list.IdxBuffer.Data + draw.IdxOffset, draw.ElemCount);
        return std::ranges::all_of(indices, [&](ImDrawIdx index) { return index < vertexCount - draw.VtxOffset; });
    }

    // 调用方已校验索引范围. 加上命令的分段基址后, 六个索引必须按 PrimRectUV 的顺序指向该行四角.
    // vertices 指向本列表的帧槽副本起点. 完整匹配才替换四个顶点, 同帧重建仍从封存的模型图开始.
    static bool ApplyModelIcon(const ImDrawList &list, const ImDrawCmd &draw, const ModelIconFallback &fallback,
                               std::byte *vertices) noexcept
    {
        constexpr unsigned Corners[]{0, 1, 2, 0, 2, 3};
        if (draw.ElemCount != std::size(Corners) || fallback.firstVertex < 0 ||
            fallback.firstVertex > list.VtxBuffer.Size - 4)
        {
            return false;
        }
        const auto first = static_cast<unsigned>(fallback.firstVertex);
        for (unsigned i = 0; i < draw.ElemCount; ++i)
        {
            if (draw.VtxOffset + list.IdxBuffer.Data[draw.IdxOffset + i] != first + Corners[i])
            {
                return false;
            }
        }
        const auto &icon = fallback.icon;
        const ImDrawVert quad[]{
            {icon.start, icon.uv0, icon.color},
            {{icon.end.x, icon.start.y}, {icon.uv1.x, icon.uv0.y}, icon.color},
            {icon.end, icon.uv1, icon.color},
            {{icon.start.x, icon.end.y}, {icon.uv0.x, icon.uv1.y}, icon.color}};
        std::memcpy(vertices + first * sizeof(ImDrawVert), quad, sizeof(quad));
        return true;
    }

    // 顶点按原布局复制到预留区. 仍按封存列表核对每个局部索引和裁剪, 不移动后续文字的基址.
    static std::optional<Core::BoundedText> AppendGeometry(const ImDrawData &data, const ImDrawList &list,
        UiTextures &textures, UiBatch &batch, UiFrameBindings &bindings, GeometrySize &offset, bool &drawable)
    {
        const auto vertexCount = static_cast<std::size_t>(list.VtxBuffer.Size);
        auto *vertices = batch.vertices.subspan(offset.vertices * sizeof(ImDrawVert)).data();
        if (vertexCount)
        {
            std::memcpy(vertices, list.VtxBuffer.Data, vertexCount * sizeof(ImDrawVert));
        }
        for (const auto &draw : list.CmdBuffer)
        {
            if (draw.UserCallback != nullptr)
            {
                if (draw.UserCallback != ImGui::GetPlatformIO().DrawCallback_ResetRenderState)
                {
                    return Core::BoundedText("Editor UI prepare rejected an undeclared draw callback");
                }
                batch.draws.emplace_back();
                continue;
            }
            const auto clip = ClipRect(draw.ClipRect, data, batch.extent);
            if (!clip)
            {
                return Core::BoundedText("Editor UI prepare rejected a non-finite clip rectangle");
            }
            if (!HasVisibleIndices(draw, *clip))
            {
                continue;
            }
            if (!HasValidDrawRange(list, draw))
            {
                return Core::BoundedText("Editor UI prepare rejected an out-of-range indexed draw");
            }
            // 可选预览和图集有独立的纹理命令. 顺延时没有临时身份, 不进入普通的失效占位路径.
            const auto *source = draw.TexRef._TexData;
            if (source && source == batch.uploads.deferredIcons)
            {
                // 这里只跳过采样命令. 为保留后续文字的索引基址, 整张列表的顶点和索引仍计入上传.
                continue;
            }
            const auto &deferred = batch.uploads.deferredPreviews;
            const auto it = std::ranges::find_if(deferred, [&](const auto *item) { return &item->image == source; });
            std::optional<UiTextureId> binding;
            if (it != deferred.end())
            {
                // 只在原列表中替换模型矩形. 缺少标识或图集也被顺延时, 保留独立的文字与命中区.
                // 同键在每份目录列表中至多出现一次. 两窗可共用图像地址, 顶点偏移仅对各自的列表有效.
                const auto &rows = (*it)->modelFallbacks;
                const auto row = std::ranges::find(rows, &list, &ModelIconFallback::list);
                auto *atlas = row == rows.end() ? nullptr : row->icon.atlas;
                if (!atlas || atlas == batch.uploads.deferredIcons)
                {
                    continue;
                }
                if (!ApplyModelIcon(list, draw, *row, vertices))
                {
                    return Core::BoundedText("Editor UI model preview has an invalid image rectangle");
                }
                // 裁剪和索引仍取原命令. 用备用图集重新解析本批身份, 不把它记作模型纹理的读者.
                auto icon = draw;
                icon.TexRef = atlas->GetTexRef();
                binding = textures.Resolve(icon, batch.uploads, bindings);
            }
            else
            {
                binding = textures.Resolve(draw, batch.uploads, bindings);
            }
            if (!binding)
            {
                return Core::BoundedText("Editor UI prepare could not resolve a font or viewport binding");
            }
            // 总几何字节预算保证两个元素基址均能表示为 RHI 的 32 位参数.
            RHI::DrawArguments arguments;
            arguments.SetVertexCount(draw.ElemCount)
                .SetStartIndexLocation(static_cast<std::uint32_t>(offset.indices + draw.IdxOffset))
                .SetStartVertexLocation(static_cast<std::uint32_t>(offset.vertices + draw.VtxOffset));
            batch.draws.push_back({*clip, arguments, *binding, false, 0});
            drawable = true;
        }
        offset.vertices += vertexCount;
        if (!list.IdxBuffer.empty())
        {
            const auto count = static_cast<std::size_t>(list.IdxBuffer.Size);
            std::memcpy(batch.indices.data() + offset.indices * sizeof(ImDrawIdx), list.IdxBuffer.Data,
                        count * sizeof(ImDrawIdx));
            offset.indices += count;
        }
        offset.commands = batch.draws.size();
        return std::nullopt;
    }

    // 普通几何先占据连续前缀. 互斥预览保留在 CPU 后缀, 并记录它们在合成顺序中的插入点.
    static std::optional<Core::BoundedText> PrepareGeometry(const ImDrawData &data, std::span<ImDrawList *const> lists,
        const GeometrySize &size, UiTextures &textures, UiBatch &batch, Core::FrameArena &arena,
        UiFrameBindings &bindings, const ImDrawList *gizmo, const ImDrawList *previewOwner, const PreviewLists &previews)
    {
        batch.vertices = arena.Allocate(size.vertices, sizeof(ImDrawVert), alignof(ImDrawVert));
        batch.indices = arena.Allocate(size.indices, sizeof(ImDrawIdx), alignof(ImDrawIdx));
        if ((size.vertices != 0 && batch.vertices.empty()) || (size.indices != 0 && batch.indices.empty()))
        {
            return Core::BoundedText("Editor UI geometry exceeds the reserved frame storage");
        }
        batch.draws.reserve(size.commands);
        GeometrySize offset;
        for (const auto *list : lists)
        {
            bool drawable = false;
            if (auto error = AppendGeometry(data, *list, textures, batch, bindings, offset, drawable))
            {
                return error;
            }
            batch.hasDraws |= drawable;
            if (list == gizmo)
            {
                // 整份列表已复制, 包括被裁剪命令对应的字节. 输入资格独立取决于实际可见命令.
                batch.gizmoUploadBytes = {0, std::size_t(list->VtxBuffer.Size) * sizeof(ImDrawVert),
                    std::size_t(list->IdxBuffer.Size) * sizeof(ImDrawIdx)};
                if (drawable)
                {
                    batch.gizmo = GizmoPresentation::Drawn;
                }
            }
            if (list == previewOwner)
            {
                batch.previewInsert = offset.commands;
            }
        }
        batch.ordinary = offset;
        for (std::size_t i = 0; i < previews.size(); ++i)
        {
            if (!previews[i])
            {
                continue;
            }
            auto &range = batch.previews[i];
            range.begin = offset;
            if (auto error = AppendGeometry(data, *previews[i], textures, batch, bindings, offset, range.drawable))
            {
                return error;
            }
            range.end = offset;
            if (!range.drawable)
            {
                range = {};
            }
        }
        return std::nullopt;
    }

    // 仅把选中区段紧接普通字节, 同步重定位索引基址. 绘制插回父列表后以维持 ImGui 的覆盖顺序.
    static void SelectGeometry(UiBatch &batch, SurfacePreviewIssue issue) noexcept
    {
        const auto bytes = batch.GeometryUploadBytes(issue);
        const auto chosen = batch.Preview(issue);
        auto commandEnd = batch.ordinary.commands;
        if (chosen.drawable)
        {
            const auto &base = batch.ordinary;
            const auto vertexShift = chosen.begin.vertices - base.vertices;
            const auto indexShift = chosen.begin.indices - base.indices;
            std::memmove(batch.vertices.data() + base.vertices * sizeof(ImDrawVert),
                         batch.vertices.data() + chosen.begin.vertices * sizeof(ImDrawVert),
                         (chosen.end.vertices - chosen.begin.vertices) * sizeof(ImDrawVert));
            std::memmove(batch.indices.data() + base.indices * sizeof(ImDrawIdx),
                         batch.indices.data() + chosen.begin.indices * sizeof(ImDrawIdx),
                         (chosen.end.indices - chosen.begin.indices) * sizeof(ImDrawIdx));
            for (auto i = chosen.begin.commands; i < chosen.end.commands; ++i, ++commandEnd)
            {
                auto draw = batch.draws[i];
                draw.arguments.startVertexLocation -= static_cast<std::uint32_t>(vertexShift);
                draw.arguments.startIndexLocation -= static_cast<std::uint32_t>(indexShift);
                batch.draws[commandEnd] = draw;
            }
            auto first = batch.draws.begin();
            std::rotate(first + batch.previewInsert, first + base.commands, first + commandEnd);
        }
        batch.draws.resize(commandEnd);
        batch.hasDraws |= chosen.drawable;
        batch.vertices = batch.vertices.first(bytes[1]);
        batch.indices = batch.indices.first(bytes[2]);
    }

    UiRenderer::UiRenderer(Platform::DeviceHost &host, RHI::Device &device) noexcept
        : m_Device(device), m_Host(host), m_Textures(device)
    {
    }

    UiRenderer::~UiRenderer()
    {
        CancelPending();
        if (m_Attached)
        {
            // 先解除 ImGui 纹理关联, 再清除对当前 context 公布的能力与回调.
            m_Textures.Detach();
            ImGui::GetIO().BackendFlags &=
                ~(ImGuiBackendFlags_RendererHasTextures | ImGuiBackendFlags_RendererHasVtxOffset);
            auto &platform = ImGui::GetPlatformIO();
            platform.DrawCallback_ResetRenderState = nullptr;
            platform.Renderer_TextureMaxWidth = platform.Renderer_TextureMaxHeight = 0;
        }
    }

    // 一个事件足以覆盖同轮所有面板. 只观察已交换的 Graphics 前缀, 不等待整台设备空闲.
    // 此处丢弃事件只撤下 CPU 观察, 不取消已提交的工作或提前释放窗口资源.
    std::optional<std::uint64_t> UiRenderer::ObserveDecision(std::uint64_t ticket) noexcept
    {
        if (!ticket)
        {
            m_DecisionEvent.Reset();
            return 0;
        }
        if (m_Host.GetDevice() != &m_Device || m_Host.HasFatalGraphicsError())
        {
            m_DecisionEvent.Reset();
            return std::nullopt;
        }
        const auto errors = m_Host.CaptureRhiErrors();
        if (!m_DecisionEvent)
        {
            // 在队尾设置事件后才绑定本次票据. 创建或设置失败时不能沿用上次的票据.
            m_DecisionEvent = m_Device.CreateEventQuery();
            if (m_DecisionEvent && errors.IsClear())
            {
                m_Device.SetEventQuery(m_DecisionEvent, RHI::CommandQueue::Graphics);
                if (errors.IsClear())
                {
                    m_DecisionTicket = ticket;
                    return 0;
                }
            }
        }
        else
        {
            // 轮询期间不把事件改挂到最新提交. 较晚出现的面板仍须按自己的预览票据判断覆盖范围.
            const bool complete = m_Device.PollEventQuery(m_DecisionEvent);
            if (errors.IsClear())
            {
                if (!complete)
                {
                    return 0;
                }
                m_DecisionEvent.Reset();
                return m_DecisionTicket;
            }
        }
        // 失败不能伪装成 Pending. 下一次交换重新捕获, 不沿用出错的观察.
        m_DecisionEvent.Reset();
        return std::nullopt;
    }

    // 先验证宿主设备和固定 Shader 接口, 再向当前 ImGui context 发布能力及基础 atlas.
    UiRenderer::CreateResult UiRenderer::Create(Platform::DeviceHost &host, const UiRendererDesc &desc)
    {
        if (host.GetDevice() != &desc.device)
        {
            return Core::BoundedText("UI renderer requires the ready host device");
        }
        auto renderer = std::unique_ptr<UiRenderer>(new UiRenderer(host, desc.device));
        if (auto error = renderer->Initialize(desc.packagePath))
        {
            return *error;
        }
        // 资源完整后才启用动态 atlas. 在 NewFrame 使用字体前确认固定默认字体已装入.
        auto &io = ImGui::GetIO();
        io.Fonts->TexDesiredFormat = ImTextureFormat_Alpha8;
        // 固定版本从 atlas 自身的字段限制增长, 与纹理请求的大小上限一致.
        io.Fonts->TexMaxWidth = io.Fonts->TexMaxHeight = UiTextures::MaxTextureSize;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures | ImGuiBackendFlags_RendererHasVtxOffset;
        auto &platform = ImGui::GetPlatformIO();
        platform.DrawCallback_ResetRenderState = ResetRenderState;
        platform.Renderer_TextureMaxWidth = platform.Renderer_TextureMaxHeight = UiTextures::MaxTextureSize;
        renderer->m_Attached = true;
        // 固定选用内置 ProggyForever, 不让启动字号决定是否使用位图字体.
        // 这里只验证 CPU 图集. 首次成功上传由 Complete 确认, 失败返回时析构会撤回已登记的能力.
        if (io.Fonts->AddFontDefaultVector() == nullptr || io.Fonts->TexData == nullptr ||
            io.Fonts->TexData->Pixels == nullptr)
        {
            return Core::BoundedText("Editor base font initialization failed to create the default atlas");
        }
        if (desc.icons)
        {
            renderer->m_Icons.Load(host, *desc.icons);
        }
        return renderer;
    }

    // 由生成 ABI 校验 Shader, 再建立采样绑定和顶点布局, 最后创建与目标格式兼容的 Pipeline.
    std::optional<Core::BoundedText> UiRenderer::Initialize(const std::filesystem::path &packagePath)
    {
        auto program = Shader::LoadRhiProgram(m_Device, packagePath, UiShader::AbiHash);
        if (const auto *failure = std::get_if<Shader::Failure>(&program))
        {
            Core::BoundedText message("Editor UI Shader package: ");
            message.Append(failure->context.description.View());
            return message;
        }
        const auto layouts = UiShader::MakeBindingLayouts();
        static_assert(std::tuple_size_v<decltype(layouts)> == 1);
        if (auto error = m_Textures.Initialize(layouts.front()))
        {
            return error;
        }
        auto &shaders = std::get<Shader::RhiProgram>(program);
        const std::array attributes{
            RHI::VertexAttributeDesc().SetName("Position").SetFormat(RHI::Format::RG32_FLOAT)
                .SetOffset(offsetof(ImDrawVert, pos)).SetElementStride(sizeof(ImDrawVert)),
            RHI::VertexAttributeDesc().SetName("Uv").SetFormat(RHI::Format::RG32_FLOAT)
                .SetOffset(offsetof(ImDrawVert, uv)).SetElementStride(sizeof(ImDrawVert)),
            RHI::VertexAttributeDesc().SetName("Color").SetFormat(RHI::Format::RGBA8_UNORM)
                .SetOffset(offsetof(ImDrawVert, col)).SetElementStride(sizeof(ImDrawVert))};
        auto input = m_Device.CreateInputLayout(attributes.data(), static_cast<std::uint32_t>(attributes.size()),
                                                shaders.vertex.Get());
        if (!input)
        {
            return Core::BoundedText("Editor UI initialization failed to create the vertex layout");
        }
        RHI::GraphicsPipelineDesc pipeline;
        pipeline.SetVertexShader(shaders.vertex.Get()).SetFragmentShader(shaders.fragment.Get())
            .SetInputLayout(input.Get()).AddBindingLayout(m_Textures.GetLayout());
        pipeline.renderState.depthStencilState.DisableDepthTest().DisableDepthWrite().DisableStencil();
        pipeline.renderState.rasterState.SetCullMode(RHI::RasterCullMode::None).EnableScissor();
        // 源颜色是 straight alpha. RGB 乘一次源 alpha, 输出 alpha 单独做覆盖累积.
        pipeline.renderState.blendState.targets[0].EnableBlend()
            .SetSrcBlend(RHI::BlendFactor::SrcAlpha).SetDestBlend(RHI::BlendFactor::OneMinusSrcAlpha)
            .SetSrcBlendAlpha(RHI::BlendFactor::One).SetDestBlendAlpha(RHI::BlendFactor::OneMinusSrcAlpha);
        m_Pipeline = m_Device.CreateGraphicsPipeline(pipeline, UiFramebufferInfo());
        if (!m_Pipeline)
        {
            return Core::BoundedText("Editor UI initialization failed to create the graphics pipeline");
        }
        // 只在 Pipeline 建立后保留同一次加载的内容身份. 后续查询无需再打开可能已被替换的包.
        m_ProgramContent = std::move(shaders.contentHash);
        return std::nullopt;
    }

    // 同队列有序写入复用普通缓冲. 替换后的旧缓冲仍由已发的 RHI 包持有.
    static RHI::BufferHandle ReserveGeometry(RHI::Device &device, const RHI::BufferHandle &current,
                                             std::size_t capacity, bool vertex)
    {
        if (current && current->GetDesc().byteSize == capacity)
        {
            return current;
        }
        const RHI::BufferDesc desc{
            .byteSize = capacity,
            .debugName = vertex ? "Editor UI vertices" : "Editor UI indices",
            .isVertexBuffer = vertex,
            .isIndexBuffer = !vertex,
            .keepInitialState = true};
        return device.CreateBuffer(desc);
    }

    // 容量按需增长. 两种缓冲都准备成功后才替换 renderer 持有的缓存.
    bool UiRenderer::PrepareBuffers(UiBatch &batch)
    {
        const auto vertexBytes = batch.vertices.size();
        const auto indexBytes = batch.indices.size();
        auto vertexCapacity = std::max(m_VertexBuffer ? m_VertexBuffer->GetDesc().byteSize : 0,
                                       static_cast<std::uint64_t>(std::bit_ceil(vertexBytes)));
        auto indexCapacity = std::max(m_IndexBuffer ? m_IndexBuffer->GetDesc().byteSize : 0,
                                      static_cast<std::uint64_t>(std::bit_ceil(indexBytes)));
        if (vertexCapacity + indexCapacity > GeometryBudget)
        {
            // 两类缓冲的峰值可出现在不同帧. 接受实际预算内的组合, 必要时收缩旧峰值.
            vertexCapacity = vertexBytes;
            indexCapacity = indexBytes;
        }
        batch.vertexBuffer = ReserveGeometry(m_Device, m_VertexBuffer, vertexCapacity, true);
        if (!batch.vertexBuffer || m_Host.HasFatalGraphicsError())
        {
            return false;
        }
        batch.indexBuffer = ReserveGeometry(m_Device, m_IndexBuffer, indexCapacity, false);
        if (!batch.indexBuffer || m_Host.HasFatalGraphicsError())
        {
            return false;
        }
        m_VertexBuffer = batch.vertexBuffer;
        m_IndexBuffer = batch.indexBuffer;
        return true;
    }

    // 基础 atlas 尚未获得有效回执时, 用启动阶段保留纹理准备的原始原因.
    static Core::BoundedText TexturePreparationError(const Core::BoundedText &error, bool baseFontReady) noexcept
    {
        if (baseFontReady)
        {
            return error;
        }
        Core::BoundedText detail("Editor base font initialization: ");
        detail.Append(error.View());
        return detail;
    }

    // 将新候选未就绪的原因映射为视口文字. 同一原因可用于无图占位或叠加在实际采样的旧图上.
    static UiFallback MissingViewportOutput(const Renderer::PreparedViewOutput &outputs) noexcept
    {
        switch (outputs.UnavailableReason())
        {
        case Renderer::ViewSettingReason::UploadPending: return UiFallback::UploadPending;
        case Renderer::ViewSettingReason::InvalidExtent: return UiFallback::InvalidExtent;
        case Renderer::ViewSettingReason::TextureSizeLimit: return UiFallback::TextureSizeLimit;
        case Renderer::ViewSettingReason::DiagnosticBudget: return UiFallback::DiagnosticBudget;
        case Renderer::ViewSettingReason::CameraUnavailable: return UiFallback::CameraUnavailable;
        case Renderer::ViewSettingReason::InvalidProjection: return UiFallback::InvalidProjection;
        case Renderer::ViewSettingReason::InvalidImageRect: return UiFallback::InvalidImageRect;
        case Renderer::ViewSettingReason::InvalidSampling: return UiFallback::InvalidSampling;
        case Renderer::ViewSettingReason::ScenePreparationFailed: return UiFallback::ScenePreparationFailed;
        case Renderer::ViewSettingReason::ScenePipelineUnavailable: return UiFallback::ScenePipelineUnavailable;
        case Renderer::ViewSettingReason::ShaderPending: return UiFallback::ShaderPending;
        case Renderer::ViewSettingReason::SceneResidencyPending: return UiFallback::SceneResidencyPending;
        case Renderer::ViewSettingReason::SceneResidencyLimit: return UiFallback::SceneResidencyLimit;
        case Renderer::ViewSettingReason::SceneAttachmentLimit: return UiFallback::SceneAttachmentLimit;
        case Renderer::ViewSettingReason::SceneUnsupported: return UiFallback::SceneUnsupported;
        case Renderer::ViewSettingReason::SceneUploadLimit: return UiFallback::SceneUploadLimit;
        case Renderer::ViewSettingReason::SceneLightTableRejected: return UiFallback::SceneLightTableRejected;
        case Renderer::ViewSettingReason::EnvironmentPending: return UiFallback::EnvironmentPending;
        case Renderer::ViewSettingReason::EnvironmentRejected: return UiFallback::EnvironmentRejected;
        case Renderer::ViewSettingReason::DisplayUnavailable: return UiFallback::DisplayUnavailable;
        default: return UiFallback::MissingOutput;
        }
    }

    // 先解析视口及状态标签, 再统一预留 arena 并复制数据. GPU 上传准入在编译后进行.
    PrepareUiResult UiRenderer::Prepare(const ImDrawData &drawData,
                                        Platform::WindowExtent extent, Core::FrameArena &arena,
                                        const Renderer::PreparedViewOutput &outputs, const ViewportImage &viewport,
                                        const ViewportImage &displayStatus, UiFrameMode mode,
                                        const ViewportImage &surfaceImage, SurfacePreviewInput surface,
                                        ImDrawList *gizmo, bool omitGizmo)
    {
        if (m_Host.HasFatalGraphicsError())
        {
            return Core::BoundedText("Fatal graphics diagnostic prevents UI preparation");
        }
        if (m_Pending != nullptr)
        {
            return Core::BoundedText("Editor UI prepare requires the previous batch to be finished or cancelled");
        }
        if (extent.width == 0 || extent.height == 0 ||
            extent.width > static_cast<std::uint32_t>(std::numeric_limits<int>::max()) ||
            extent.height > static_cast<std::uint32_t>(std::numeric_limits<int>::max()))
        {
            return Core::BoundedText("Editor UI prepare requires a matching single-sample SRGBA8 2D target");
        }
        auto size = MeasureGeometry(drawData);
        UiShader::UiProjection projection;
        if (!size || !PrepareProjection(drawData, projection))
        {
            return Core::BoundedText("Editor UI prepare rejected frame metadata or geometry budget");
        }

        // 守卫先于批次建立. 失败展开时先结束临时身份及借用, 再退回本次分配的尾部.
        ArenaTail tail{arena};
        try
        {
            // 先绑定取消责任. 提前返回会释放批次引用并撤回已安装的临时 token.
            auto frame = std::make_unique<UiFrameData>();
            frame->owner = this;
            m_Pending = frame.get();
            auto &batch = *frame->batch;
            batch.extent = extent;
            batch.projection = std::bit_cast<ProjectionBytes>(projection);
            const bool hasUnavailableReason = outputs.UnavailableReason() != Renderer::ViewSettingReason::None;
            UiFrameBindings bindings{.output = outputs.Color(),
                                     .missingView = mode == UiFrameMode::SafeUi && !hasUnavailableReason ?
                                         UiFallback::FrameFailed : MissingViewportOutput(outputs),
                                     .viewportDraw = viewport.FindDraw(drawData)};
            if (bindings.viewportDraw)
            {
                // 从封存图像命令读取实际身份. 有效但不属于该视口的 token 也不能绑定.
                const auto &ref = bindings.viewportDraw->TexRef;
                if (ref._TexData != nullptr || ref._TexID != viewport.token)
                {
                    bindings.viewportFallback = UiFallback::InvalidIdentity;
                }
                else if (!bindings.output)
                {
                    bindings.viewportFallback = bindings.missingView;
                }
                else if (mode == UiFrameMode::SafeUi)
                {
                    // 恢复标签与采样资格分开. 旧输出保持原对象及尺寸, 当前面板矩形只决定显示区域.
                    bindings.viewportFallback = UiFallback::RetainedOutput;
                }
            }

            std::span<ImDrawList *const> lists(drawData.CmdLists.Data, drawData.CmdLists.Size);
            // 字形已在布局时请求. 准备期把状态文字放入独立列表, 保持原布局命令的顺序.
            std::optional<ImDrawList> status;
            std::optional<ImDrawList> display;
            std::optional<std::vector<ImDrawList *>> composed;
            PreviewLists previews;
            const auto insertAfter = [&](const ImDrawList *owner, ImDrawList &overlay)
            {
                if (overlay.VtxBuffer.empty())
                {
                    return true;
                }
                auto combined = *size;
                if (!AddGeometry(overlay, combined))
                {
                    return false;
                }
                if (!composed)
                {
                    composed.emplace(lists.begin(), lists.end());
                }
                const auto where = std::ranges::find(*composed, owner);
                assert(where != composed->end());
                composed->insert(where + 1, &overlay);
                lists = *composed;
                *size = combined;
                return true;
            };
            // 每次重组图都重新取这条命令的绑定. 拒绝统计解释本次尝试, 即使实际采样的是旧颜色.
            // 将摘要插在所属窗口后, 使后绘制的菜单和浮窗仍能遮挡它.
            const auto addStatus = [&]
            {
                if (!bindings.viewportDraw)
                {
                    return true;
                }
                status.emplace(ImGui::GetDrawListSharedData());
                // RetainedOutput 仍是实际采样资格. 标签单独消费该候选的等待或失败原因.
                const bool retained = bindings.viewportFallback == UiFallback::RetainedOutput;
                const auto reason = retained && hasUnavailableReason ? MissingViewportOutput(outputs) :
                                                                       bindings.viewportFallback;
                viewport.DrawStatus(*status, *bindings.viewportDraw, reason, bindings.output, retained,
                                    outputs.rejectedCoverage);
                return insertAfter(viewport.list, *status);
            };
            if (!addStatus())
            {
                return Core::BoundedText("Editor UI geometry budget exceeded with the viewport status");
            }
            if (displayStatus.list && std::ranges::find(lists, displayStatus.list) != lists.end())
            {
                // 设置面板可在主视口完全裁掉时仍然可见. 先核对本批的图像命令,
                // 再从它绑定的候选或保留色取配置, 避免把 View 上一笔回执写到新画面旁.
                const auto *draw = bindings.viewportDraw;
                const auto clip = draw ? ClipRect(draw->ClipRect, drawData, extent) : std::nullopt;
                const bool visible = clip && HasVisibleIndices(*draw, *clip);
                const bool retained = visible && bindings.viewportFallback == UiFallback::RetainedOutput;
                const auto reason = visible ? (retained ? bindings.missingView : bindings.viewportFallback) :
                                              UiFallback::None;
                const auto *shown = visible && (retained || reason == UiFallback::None) ? bindings.output : nullptr;
                display.emplace(ImGui::GetDrawListSharedData());
                displayStatus.DrawDisplayStatus(*display, shown, retained, reason);
                if (!insertAfter(displayStatus.list, *display))
                {
                    return Core::BoundedText("Editor UI geometry budget exceeded with the display status");
                }
            }
            // 只缩小本次图像候选的副本. 拒绝标签仍可用原画布, 不把新尺寸写回已封存的控件.
            auto canvas = surfaceImage;
            char sourceLabel[320]{};
            if (canvas.list && surface.issue == SurfacePreviewIssue::None && (surface.typed || surface.level))
            {
                assert(bindings.output && !outputs.IsRetained());
                PreviewCaption(sourceLabel, surface, bindings.output->generation);
                // 长代号需要更多行时从预览画布让出高度, 重新等比适配. 保持文字底边与图例布局不动.
                const auto wrap = std::max(canvas.fontSize, canvas.size.x - 8.f);
                const auto height = canvas.font->CalcTextSizeA(canvas.fontSize, (std::numeric_limits<float>::max)(),
                                                               wrap, sourceLabel).y + 9.f;
                const auto extra = std::max(0.f, height - (canvas.legend.w - canvas.legend.y));
                const auto shrink = std::min(extra, std::max(0.f, canvas.size.y - canvas.fontSize));
                canvas.size.y -= shrink;
                canvas.legend.y -= shrink;
            }
            if (const auto fitted = FitSurfacePreview(canvas, drawData, extent, surface.raster))
            {
                const auto label = [&](SurfacePreviewIssue issue, std::string_view text)
                {
                    auto &list = previews[std::size_t(issue)].emplace(ImGui::GetDrawListSharedData());
                    list._ResetForNewFrame();
                    surfaceImage.DrawLabel(list, surfaceImage.clip, text);
                };
                if (surface.issue == SurfacePreviewIssue::None)
                {
                    auto &image = previews[std::size_t(SurfacePreviewIssue::None)].emplace(ImGui::GetDrawListSharedData());
                    image._ResetForNewFrame();
                    const auto clip = fitted->clip;
                    image.PushClipRect({clip.x, clip.y}, {clip.z, clip.w});
                    image.AddImage(ImTextureRef(surfaceImage.token), fitted->start, fitted->end);
                    image.PopClipRect();
                    // 成功回执写在图外专用行. 失败标签才使用空画布.
                    // 标签和图像放在同一候选列表, 共同参与几何准入. 改写副本的文字范围, 保留原窗口的裁剪.
                    if (sourceLabel[0])
                    {
                        auto caption = canvas;
                        caption.origin = {canvas.legend.x, canvas.legend.y};
                        caption.size = {canvas.legend.z - caption.origin.x, canvas.legend.w - caption.origin.y};
                        caption.DrawLabel(image, canvas.clip, sourceLabel);
                    }
                }
                if (surface.issue == SurfacePreviewIssue::None || surface.issue == SurfacePreviewIssue::Unavailable)
                {
                    // 批次保留会话选定的原文, 即使下方因几何超额丢弃标签, 构图仍可取回同一原因.
                    const auto &reason = batch.unavailablePreviewReason.emplace(surface.reason);
                    const auto printable = SurfacePreviewLabel(reason.View());
                    label(SurfacePreviewIssue::Unavailable, printable.View());
                }
                else if (const auto message = SurfacePreviewCapacityMessage(surface.issue); !message.empty())
                {
                    label(surface.issue, message);
                }
            }
            if (gizmo && !gizmo->VtxBuffer.empty() && bindings.viewportDraw && bindings.viewportFallback == UiFallback::None)
            {
                // 为普通界面及其原有可用的预览选择保留几何. 手柄仍插在视口窗口层, 允许后续浮窗遮挡.
                auto withGizmo = *size;
                const auto preservesPreview = [&](const auto &list)
                {
                    auto base = *size;
                    auto combined = withGizmo;
                    return !list || !AddGeometry(*list, base) || AddGeometry(*list, combined);
                };
                if (omitGizmo)
                {
                    batch.gizmo = GizmoPresentation::UploadCapacity;
                }
                else if (AddGeometry(*gizmo, withGizmo) && std::ranges::all_of(previews, preservesPreview))
                {
                    const bool inserted = insertAfter(viewport.list, *gizmo);
                    assert(inserted);
                    static_cast<void>(inserted);
                }
                else
                {
                    batch.gizmo = GizmoPresentation::GeometryCapacity;
                }
            }
            const auto ordinary = *size;
            // 每个候选分别与普通几何共用 8 MiB 上限. 通过的候选暂存于 CPU, 构图时只打包所选区段.
            for (std::size_t i = 0; i < previews.size(); ++i)
            {
                auto &list = previews[i];
                if (!list)
                {
                    continue;
                }
                auto combined = ordinary;
                if (!AddGeometry(*list, combined))
                {
                    // 释放候选顶点前留下拒绝原因, 使构图时仍能区分额度不足与画布已裁剪.
                    batch.previews[i].budgetRejected = true;
                    list.reset();
                    continue;
                }
                size->vertices += combined.vertices - ordinary.vertices;
                size->indices += combined.indices - ordinary.indices;
                size->commands += combined.commands - ordinary.commands;
            }
            // 生成标签后才读取纹理请求. 路径转义只使用封存前已准备的 ASCII 字形, 不触发 atlas 换代.
            auto *icons = m_Icons.Texture();
            const bool usesIcons = icons && icons->Status == ImTextureStatus_WantCreate &&
                HasTextureSample(drawData, extent, ImTextureID_Invalid, icons);
            // 重建时沿用本次布局的整图顺延标记. 临时身份随旧候选撤销, 本批仍重新规划各项请求.
            if (auto error = m_Textures.PlanUploads(drawData, batch.uploads, icons, usesIcons, m_Previews))
            {
                return TexturePreparationError(*error, m_BaseFontReady);
            }

            // 所有加数来自有界几何/纹理预算. 发布第一段借用前一次预留, 包含准入的诊断像素.
            constexpr auto Padding = alignof(ImDrawVert) + alignof(ImDrawIdx) - 2;
            if (!arena.Reserve(arena.Used() + size->Bytes() + batch.uploads.bytes + outputs.UploadBytes() + Padding))
            {
                return Core::BoundedText("Editor UI prepare could not reserve frame storage");
            }
            if (auto error = m_Textures.PrepareUploads(batch.uploads, arena))
            {
                return TexturePreparationError(*error, m_BaseFontReady);
            }
            // 首次准备须能解析当前 atlas. 此处只检查已建立的关联, 就绪状态留待有效回执置位.
            const auto *baseAtlas = ImGui::GetIO().Fonts->TexData;
            if (!m_BaseFontReady && (!baseAtlas || !m_Textures.HasManagedTexture(*baseAtlas)))
            {
                return Core::BoundedText("Editor base font initialization did not prepare a usable atlas");
            }
            if (auto error = PrepareGeometry(drawData, lists, *size, m_Textures, batch, arena, bindings,
                                             gizmo, surfaceImage.list, previews))
            {
                return *error;
            }
            // 所有 draw 校验后移交强引用. 后续缓冲准备失败仍由 frame 析构一并结束快照和 pending 关系.
            batch.residents = std::move(bindings.residents);
            batch.usesDiagnosticOutput = bindings.usesDiagnostic;
            batch.usesSurfacePreview = bindings.usesSurfacePreview;
            // 普通帧沿用现有缓冲准备. 诊断帧等选定一个后缀后, 再按实际上传范围准备缓冲.
            if (batch.hasDraws && std::ranges::none_of(batch.previews, &PreviewGeometry::drawable) && !PrepareBuffers(batch))
            {
                return Core::BoundedText("Editor UI prepare failed to allocate geometry buffers");
            }
            tail.keep = true;
            return PreparedUiFrame(std::move(frame));
        }
        catch (const std::bad_alloc &)
        {
            return Core::BoundedText("Editor UI prepare ran out of CPU storage");
        }
    }

    /// @brief Raster 拥有绘制值和固定 RHI 对象, 回执地址借用活动批次, 诊断回调借用调用方作用域.
    struct UiRasterData
    {
        std::vector<UiDraw> draws = std::vector<UiDraw>(0);
        std::vector<UiFrameTexture> sampled = std::vector<UiFrameTexture>(0);
        Renderer::BufferId projection;
        Renderer::BufferId vertices;
        Renderer::BufferId indices;
        std::size_t vertexBytes = 0;
        std::size_t indexBytes = 0;
        RHI::GraphicsPipelineHandle pipeline;
        RHI::BindingLayoutHandle layout;
        RHI::SamplerHandle sampler;
        RHI::CommandListHandle *recorded = nullptr;
        Renderer::GraphExecutionDiagnostics diagnostics;
    };
    static_assert(sizeof(UiRasterData) + sizeof(void *) * 2 + Core::FrameArena::MaxAlignment <= 512);

    // 绑定条目来自当前 Pass 的精确读取权限, 采样去重顺序就是 execute 使用的集合索引.
    static Renderer::GraphFailure PrepareRaster(Renderer::PassPreparation &preparation, const UiRasterData &data)
    {
        for (const auto &sample : data.sampled)
        {
            std::vector<RHI::BindingSetItem> items(0);
            for (const auto &item : data.layout->GetDesc()->bindings)
            {
                std::optional<RHI::BindingSetItem> resource;
                switch (item.type)
                {
                case RHI::ResourceType::ConstantBuffer:
                    resource = preparation.ReadBuffer(item.slot, data.projection, Renderer::GraphUsage::ConstantBuffer,
                                                       RHI::BufferRange(0, sizeof(UiShader::UiProjection)));
                    break;
                case RHI::ResourceType::Texture_SRV:
                    resource = preparation.SampledTexture(item.slot, sample.texture, sample.range);
                    break;
                case RHI::ResourceType::Sampler:
                    resource = RHI::BindingSetItem::Sampler(item.slot, data.sampler.Get());
                    break;
                default:
                    assert(false && "Unexpected generated UI layout");
                    break;
                }
                if (!resource)
                {
                    return Renderer::GraphError{Renderer::GraphErrorCode::AccessDenied,
                        Core::BoundedText("UI graph binding preparation failed")};
                }
                items.push_back(*resource);
            }
            if (!preparation.CreateBindingSet(*data.layout, items))
            {
                return Renderer::GraphError{Renderer::GraphErrorCode::ExecutionFailed,
                    Core::BoundedText("UI graph binding creation failed")};
            }
        }
        return std::nullopt;
    }

    // 每条状态/绘制后观察同一错误区间. 状态拒绝不能继续沿用前一 draw 的候选.
    static Renderer::GraphFailure ExecuteRaster(Renderer::PassResources &resources, const UiRasterData &data,
                                                 RHI::CommandList &commands) noexcept
    {
        using namespace Renderer;
        auto *vertices = resources.Resolve(data.vertices, GraphUsage::VertexBuffer,
                                           RHI::BufferRange(0, data.vertexBytes));
        auto *indices = resources.Resolve(data.indices, GraphUsage::IndexBuffer, RHI::BufferRange(0, data.indexBytes));
        if (!vertices || !indices)
        {
            return std::nullopt;
        }
        RHI::GraphicsState state;
        state.SetPipeline(data.pipeline.Get()).SetFramebuffer(resources.Framebuffer())
            .AddVertexBuffer(RHI::VertexBufferBinding().SetBuffer(vertices))
            .SetIndexBuffer(RHI::IndexBufferBinding().SetBuffer(indices).SetFormat(IndexFormat));
        state.viewport.AddViewport(resources.Framebuffer()->GetFramebufferInfo().GetViewport());
        state.viewport.scissorRects.resize(1);
        state.bindings.resize(1);
        for (const auto &draw : data.draws)
        {
            if (draw.reset)
            {
                commands.ClearState();
            }
            else
            {
                auto *binding = resources.BindingSet(draw.binding);
                if (!binding)
                {
                    return std::nullopt;
                }
                state.bindings[0] = binding;
                state.viewport.scissorRects[0] = draw.clip;
                commands.SetGraphicsState(state);
                if (data.diagnostics.IsClear())
                {
                    commands.DrawIndexed(draw.arguments);
                }
            }
            if (!data.diagnostics.IsClear())
            {
                return GraphError{GraphErrorCode::ExecutionFailed,
                    Core::BoundedText("UI graph Raster stopped on RHI error")};
            }
        }
        *data.recorded = &commands;
        return std::nullopt;
    }

    // 纹理生产者已由公共准备值声明, 此处核对目标, 去重采样, 导出并追加几何上传和 Raster.
    // 场景路径可提前声明 UI 纹理, 保证所有纹理写先于场景及 UI 缓冲写; 不取得瞬态物理纹理.
    Renderer::GraphResult<Renderer::TextureId> UiRenderer::BuildGraph(UiBatch &batch,
        Renderer::RenderGraph &graph, Renderer::TextureId color, Renderer::TextureId diagnostic,
        Renderer::TextureId surfacePreview, SurfacePreviewIssue previewIssue,
        FrameSlotUiFrameBindings &bindings, std::vector<Renderer::GraphUpload> &uploads,
        Renderer::GraphExecutionDiagnostics diagnostics, bool transientViewport)
    {
        using namespace Renderer;
        if (!color.IsValid() || color.Identity().index >= graph.Textures().size())
        {
            return GraphError{GraphErrorCode::InvalidResource, Core::BoundedText("UI graph target is invalid")};
        }
        const auto &target = graph.Textures()[color.Identity().index];
        if (target.desc.width != batch.extent.width || target.desc.height != batch.extent.height ||
            target.desc.dimension != RHI::TextureDimension::Texture2D || target.desc.sampleCount != 1 ||
            target.desc.format != TargetFormat || !target.desc.isRenderTarget || target.range != TextureRange{})
        {
            return GraphError{GraphErrorCode::IncompatibleAttachments,
                Core::BoundedText("UI graph requires the sealed frame's single-sample SRGBA8 2D target")};
        }
        // 一旦开始声明便消费该准备值的构图机会. 后续失败由调用方丢弃整张候选图并取消准备值.
        batch.graphGeneration = color.Identity().generation;
        const auto selected = surfacePreview.IsValid() ? SurfacePreviewIssue::None : previewIssue;
        SelectGeometry(batch, selected);
        if (batch.hasDraws && !batch.vertexBuffer && !PrepareBuffers(batch))
        {
            return GraphError{GraphErrorCode::OutOfStorage, Core::BoundedText("Editor UI failed to allocate geometry buffers")};
        }
        for (auto &draw : batch.draws)
        {
            if (draw.reset)
            {
                continue;
            }
            auto resolved = m_Textures.ResolveGraph(graph, draw.token, diagnostic, surfacePreview, bindings, batch.residents);
            if (const auto *error = std::get_if<GraphError>(&resolved))
            {
                return *error;
            }
            const auto sample = std::get<UiFrameTexture>(resolved);
            auto found = std::ranges::find_if(bindings.sampled, [&](const auto &item)
            {
                return item.texture == sample.texture && item.range == sample.range;
            });
            draw.binding = static_cast<std::size_t>(found - bindings.sampled.begin());
            if (found == bindings.sampled.end())
            {
                bindings.sampled.push_back(sample);
            }
        }
        // 只为实际采样者导出. 新建的托管纹理保留后继区域更新权限, 视口和占位的出口只供读取.
        for (const auto &sample : bindings.sampled)
        {
            const auto created = std::ranges::find_if(batch.uploads.items, [&](const auto &upload)
            {
                return upload.created.IsValid() && upload.written.texture == sample.texture;
            });
            const bool publishManaged = created != batch.uploads.items.end();
            if (publishManaged || (!transientViewport && sample.texture == diagnostic) ||
                sample.texture == batch.uploads.placeholder.texture)
            {
                // 托管更新权限来自上传生产者. 采样引用只能导出只读版本.
                const auto output = publishManaged ? created->written.texture : sample.texture;
                if (auto error = graph.Export(output, ExportUsage::ShaderRead, sample.range, publishManaged))
                {
                    return *error;
                }
            }
        }
        if (!batch.hasDraws)
        {
            // 空 UI 沿用已初始化颜色, 不制造几何依赖或通过副作用保留未使用上传.
            return color;
        }
        UiRasterData raster;
        raster.draws = batch.draws;
        raster.sampled = bindings.sampled;
        raster.vertexBytes = batch.vertices.size();
        raster.indexBytes = batch.indices.size();
        raster.pipeline = m_Pipeline;
        raster.layout = m_Textures.GetLayout();
        raster.sampler = m_Textures.GetSampler();
        raster.recorded = std::addressof(batch.recorded);
        raster.diagnostics = diagnostics;
        const std::array<RHI::BufferHandle, 3> buffers{RHI::BufferHandle(m_Textures.GetProjectionBuffer()),
                                                       batch.vertexBuffer, batch.indexBuffer};
        const std::array<std::span<const std::byte>, 3> bytes{batch.projection, batch.vertices, batch.indices};
        const std::array ids{&raster.projection, &raster.vertices, &raster.indices};
        // 纹理上传都已声明. 产品拓扑中这些 Buffer 写入位于其后, 与设备容量预检的分组次序一致.
        for (std::size_t index = 0; index < buffers.size(); ++index)
        {
            auto imported = graph.ImportBuffer(buffers[index],
                {RHI::ResourceStates::Common, RHI::ResourceStates::Common, false});
            if (const auto *error = std::get_if<GraphError>(&imported))
            {
                return *error;
            }
            auto written = AddBufferUpload(graph, std::get<BufferId>(imported), bytes[index], uploads);
            if (const auto *error = std::get_if<GraphError>(&written))
            {
                return *error;
            }
            uploads.back().gizmoBytes = batch.gizmoUploadBytes[index];
            uploads.back().uiGeometry = true;
            *ids[index] = std::get<BufferId>(written);
        }
        TextureId composed;
        auto pass = graph.AddPass<UiRasterData>("Editor UI Raster", [&](PassBuilder &builder, auto &data)
        {
            data = std::move(raster);
            for (const auto &sample : data.sampled)
            {
                if (!builder.Read(sample.texture, GraphUsage::Sampled, sample.range))
                {
                    return false;
                }
            }
            composed = builder.Write(color, GraphUsage::ColorAttachment, {.load = LoadOp::Load});
            return composed.IsValid() &&
                builder.Read(data.projection, GraphUsage::ConstantBuffer,
                             RHI::BufferRange(0, sizeof(UiShader::UiProjection))) &&
                builder.Read(data.vertices, GraphUsage::VertexBuffer, RHI::BufferRange(0, data.vertexBytes)) &&
                builder.Read(data.indices, GraphUsage::IndexBuffer, RHI::BufferRange(0, data.indexBytes));
        }, ExecuteRaster, PrepareRaster);
        if (const auto *error = std::get_if<GraphError>(&pass))
        {
            return *error;
        }
        return composed;
    }

    // 先处理借用的纹理请求, 再解除批次关系并释放准备数据与 CPU 持有的 RHI 引用.
    // 取消不会回滚已发像素写入, 也不会确认请求; 下一次 Prepare 从仍 pending 的元数据重新复制载荷.
    void UiRenderer::Complete(UiFrameData &frame, const UiSubmission *submission) noexcept
    {
        assert(m_Pending == &frame && frame.batch);
        m_Textures.Finish(frame.batch->uploads, submission);
        // 只记住会话曾接受基础字体. 后续字号触发的局部更新或换代仍逐请求确认, 取消后可重新准备.
        const auto *atlas = ImGui::GetIO().Fonts->TexData;
        m_BaseFontReady |= atlas && atlas->Status == ImTextureStatus_OK && m_Textures.HasManagedTexture(*atlas);
        m_Pending = nullptr;
        frame.owner = nullptr;
        frame.batch.reset();
    }

    void UiRenderer::CancelPending() noexcept
    {
        if (m_Pending != nullptr)
        {
            Complete(*m_Pending, nullptr);
        }
    }

    UiTextureResult UiRenderer::RegisterResident(RHI::Texture &texture, UiTextureImport imported)
    {
        return m_Textures.RegisterResident(texture, imported);
    }

    bool UiRenderer::UnregisterResident(UiTextureId id) noexcept
    {
        return m_Textures.UnregisterResident(id);
    }

    UiTextureResult UiRenderer::RegisterView(Renderer::ViewId view, Renderer::ViewOutputRole role)
    {
        return m_Textures.RegisterView(view, role);
    }
}

namespace Physara::Editor
{
    PreparedUiFrame::PreparedUiFrame(std::unique_ptr<Detail::UiFrameData> data) noexcept : m_Data(std::move(data))
    {
    }

    PreparedUiFrame::~PreparedUiFrame() = default;
    PreparedUiFrame::PreparedUiFrame(PreparedUiFrame &&) noexcept = default;
    PreparedUiFrame &PreparedUiFrame::operator=(PreparedUiFrame &&) noexcept = default;

    bool PreparedUiFrame::UsesViewOutput() const noexcept
    {
        return m_Data && m_Data->batch && m_Data->batch->usesDiagnosticOutput;
    }

    GizmoPresentation PreparedUiFrame::Gizmo() const noexcept
    {
        return m_Data && m_Data->batch ? m_Data->batch->gizmo : GizmoPresentation::Absent;
    }

    bool PreparedUiFrame::UsesSurfacePreview() const noexcept
    {
        return m_Data && m_Data->batch && m_Data->batch->usesSurfacePreview;
    }

    bool PreparedUiFrame::DeferAssetPreviewUploads(const Renderer::CompiledGraphPlan &plan) noexcept
    {
        if (!m_Data || !m_Data->owner || !m_Data->batch || !plan.graphGeneration ||
            m_Data->batch->graphGeneration != plan.graphGeneration)
        {
            return false;
        }
        // 未采样的创建可能已被图裁剪. 仅采样旧纹理也没有可撤去的像素写入.
        const auto &items = m_Data->batch->uploads.items;
        if (!std::ranges::any_of(items, [&](const auto &item)
            {
                return item.preview && Renderer::IsLivePass(plan, item.written.pass);
            }))
        {
            return false;
        }
        // 只对当前布局借用的集合生效. 连同此前因局部额度未排入的请求一起顺延,
        // 避免后继候选用另一张新图补回同一压力. 原准备值析构仍逐项撤回临时身份.
        for (auto *preview : m_Data->owner->m_Previews)
        {
            preview->deferUpload = true;
        }
        return true;
    }

    bool PreparedUiFrame::SurfacePreviewGeometryRejected(SurfacePreviewIssue issue) const noexcept
    {
        return m_Data && m_Data->batch && m_Data->batch->Preview(issue).budgetRejected;
    }

    std::string_view PreparedUiFrame::SurfacePreviewLabelReason(SurfacePreviewIssue issue) const noexcept
    {
        if (issue == SurfacePreviewIssue::Unavailable && m_Data && m_Data->batch &&
            m_Data->batch->unavailablePreviewReason)
        {
            return m_Data->batch->unavailablePreviewReason->View();
        }
        return SurfacePreviewCapacityMessage(issue);
    }

    std::array<std::size_t, 3> PreparedUiFrame::GeometryUploadBytes(SurfacePreviewIssue issue) const noexcept
    {
        return m_Data && m_Data->batch ? m_Data->batch->GeometryUploadBytes(issue) : std::array<std::size_t, 3>{};
    }

    std::size_t PreparedUiFrame::GraphStorageBytes() const noexcept
    {
        // 每个请求最多两条上传/复制, 其余为占位, 三个缓冲及 Raster. 每条 recipe 上界 512 字节.
        return m_Data && m_Data->batch ? (m_Data->batch->uploads.items.size() * 2 + 6) * 512 : 0;
    }

    Renderer::GraphFailure PreparedUiFrame::DeclareTextureUploads(Renderer::RenderGraph &graph,
        Renderer::TextureId target, FrameSlotUiFrameBindings &bindings, std::vector<Renderer::GraphUpload> &uploads)
    try
    {
        if (!target.IsValid() || !m_Data || !m_Data->owner || m_Data->batch->uploadsGeneration ||
            bindings.graphGeneration != 0)
        {
            return Renderer::GraphError{Renderer::GraphErrorCode::InvalidPhase,
                Core::BoundedText("UI texture declaration requires a live preparation and empty frame bindings")};
        }
        auto &batch = *m_Data->batch;
        batch.uploadsGeneration = bindings.graphGeneration = target.Identity().generation;
        return m_Data->owner->m_Textures.DeclareUploads(graph, batch.uploads, bindings, uploads);
    }
    catch (const std::bad_alloc &)
    {
        return Renderer::GraphError{Renderer::GraphErrorCode::OutOfStorage,
            Core::BoundedText("UI texture declaration ran out of CPU storage")};
    }

    // 活动准备值只构图一次. 错误转换为有界诊断, 但已建立的图声明仍由候选图析构收拢.
    Renderer::GraphResult<Renderer::TextureId> PreparedUiFrame::BuildGraph(
        Renderer::RenderGraph &graph, Renderer::TextureId color, Renderer::TextureId diagnostic,
        FrameSlotUiFrameBindings &bindings, std::vector<Renderer::GraphUpload> &uploads,
        Renderer::GraphExecutionDiagnostics diagnostics, Renderer::TextureId surfacePreview,
        SurfacePreviewIssue previewIssue, bool transientViewport)
    {
        if (!m_Data || !m_Data->owner || m_Data->batch->graphGeneration != 0)
        {
            return Renderer::GraphError{Renderer::GraphErrorCode::InvalidPhase,
                Core::BoundedText("UI graph build requires a live unused preparation")};
        }
        if (m_Data->batch->uploadsGeneration == 0)
        {
            if (auto failure = DeclareTextureUploads(graph, color, bindings, uploads))
            {
                return *failure;
            }
        }
        if (m_Data->batch->uploadsGeneration != color.Identity().generation ||
            bindings.graphGeneration != color.Identity().generation)
        {
            return Renderer::GraphError{Renderer::GraphErrorCode::InvalidPhase,
                Core::BoundedText("UI raster and texture uploads must belong to the same graph")};
        }
        try
        {
            return m_Data->owner->BuildGraph(*m_Data->batch, graph, color, diagnostic, surfacePreview, previewIssue,
                                            bindings, uploads, diagnostics, transientViewport);
        }
        catch (const std::bad_alloc &)
        {
            return Renderer::GraphError{Renderer::GraphErrorCode::OutOfStorage,
                Core::BoundedText("UI graph build ran out of CPU storage")};
        }
    }

    // 图代阻止跨图确认, Raster 写回的列表阻止错配录制. 票据与同次提交的关联由调用者保证.
    // 无论回执是否接受都结束 CPU 协议借用, GPU 引用仍由已发包持有.
    bool PreparedUiFrame::Finish(const UiSubmission &submission) noexcept
    {
        if (!m_Data || m_Data->owner == nullptr)
        {
            return false;
        }
        const auto &batch = *m_Data->batch;
        const bool accepted = batch.graphGeneration != 0 && batch.graphGeneration == submission.plan.graphGeneration &&
            (!batch.hasDraws || batch.recorded.Get() == &submission.commands) && submission.outputs &&
            submission.executedWithoutErrors && submission.ticket != 0;
        m_Data->owner->Complete(*m_Data, accepted ? &submission : nullptr);
        m_Data.reset();
        return accepted;
    }

    void FrameSlotUiFrameBindings::Reset() noexcept
    {
        graphGeneration = 0;
        tokens.clear();
        sampled.clear();
    }

    const UiFrameTexture *FrameSlotUiFrameBindings::Find(std::uint64_t generation, std::size_t index) const noexcept
    {
        return generation != 0 && generation == graphGeneration && index < sampled.size() ? &sampled[index] : nullptr;
    }

    void PreparedUiFrame::Cancel() noexcept
    {
        m_Data.reset();
    }
}
