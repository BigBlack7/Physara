#include "Frame.hpp"
#include "Benchmark.hpp"
#include "PickReadbacks.hpp"
#include "ScreenshotReadbacks.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <charconv>
#include <memory>
#include <new>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

#include <Renderer/RenderGraph/GraphRanges.hpp>
#include <Viewport/ViewportOverlay.hpp>

/// @file
/// @brief 从一次窗口取得组织候选图. Scene 与 View 准备一次, 每次重建都从封存输入重新声明依赖和预算.
/// Open 后只处理本次录制. GL 已发前缀需要保活, Vulkan 确认未提交时可放弃原包并归还取得.
/// 颜色, 上传和历史按各自的图版本及可信提交发布. 原窗口的呈现结果另行记录.

namespace Physara::Runtime
{
    using CpuClock = std::chrono::steady_clock;

    /// @brief 将同一次 CPU 阶段的单调时钟差换成统计快照使用的秒数.
    static double SecondsSince(CpuClock::time_point start) noexcept
    {
        return std::chrono::duration<double>(CpuClock::now() - start).count();
    }

    using namespace Renderer;

    static constexpr std::size_t MainViewIndex = 0;
    static constexpr std::size_t OffscreenViewIndex = 1;

    /// @brief 复制本次 CPU 规划的值摘要. 布局, Scene 相机及 View 文档版本也标记准备拒绝的来源.
    /// 快照可以跨图尝试保留, 不借用槽中的计划和可见索引.
    static Editor::ViewShadowStatistics MeasureShadows(const PreparedView &prepared,
                                                       std::uint64_t sceneCameraRevision) noexcept
    {
        return {prepared.view, prepared.requestRevision, sceneCameraRevision, prepared.documentRevision,
                prepared.reason, prepared.shadowStatistics};
    }

    void CollectSceneChanges(Editor::EditorSession &editor, std::span<FrameSlot, FrameSlotCount> slots) noexcept
    {
        const auto *scene = editor.ActiveScene();
        assert(scene);
        const auto changes = scene->PendingRenderChanges();
        for (auto &slot : slots)
        {
            slot.sceneFrame.Observe(changes);
        }
        // 当前在途的槽也已保留自己的待消费索引, Scene 此时才可清除本次分发的明细.
        editor.AcknowledgeSceneRenderChanges();
    }

    // Retry 只针对当前槽. 遇到挂起, 全窗口等待或失败即返回, 不在同轮反复重建或重新取得.
    Platform::DeviceHost::PresentationAcquire AcquireFrame(Platform::DeviceHost &host, std::size_t &next)
    {
        for (std::size_t offset = 0; offset < FrameSlotCount; ++offset)
        {
            const auto index = (next + offset) % FrameSlotCount;
            auto acquired = host.BeginPresentation(index);
            if (std::holds_alternative<Platform::PresentationFrame>(acquired))
            {
                next = (index + 1) % FrameSlotCount;
                return acquired;
            }
            const auto *status = std::get_if<Platform::PresentationStatus>(&acquired);
            if (!status || *status != Platform::PresentationStatus::Retry)
            {
                return acquired;
            }
        }
        return Platform::PresentationStatus::Retry;
    }

    // 票据只关联已接受工作, 与后续交换及实际完成独立. 事件名称固定, 可截断的原因放在票据之后.
    static void ReportTicket(Core::Diagnostics &diagnostics, std::string_view event, std::uint64_t ticket,
                             std::string_view reason = {}, Core::DiagnosticEvent kind = {}) noexcept
    {
        std::array<char, 24> number{};
        const auto converted = std::to_chars(number.data(), number.data() + number.size(), ticket);
        Core::BoundedText message(event);
        message.Append(", ticket=");
        message.Append({number.data(), static_cast<std::size_t>(converted.ptr - number.data())});
        if (!reason.empty())
        {
            message.Append(", reason=");
            message.Append(reason);
        }
        static_cast<void>(diagnostics.Write(Core::Severity::Info, message.View(), std::source_location::current(),
                                            kind, ticket));
    }

    /// @brief 准备和图编译共用设备缓冲区范围. 整个 UBO 的容量独立于子区间的偏移对齐.
    static GraphBufferSupport FrameBufferSupport(const Platform::HostInfo &info, bool scene, bool structuredUav = false)
        noexcept
    {
        return {.maxBytes = scene ? ForwardBufferLimit : 8 * 1024 * 1024,
                .maxConstantBytes = info.maxUniformBufferBlockBytes,
                .constantOffsetAlignment = info.uniformBufferOffsetAlignmentBytes,
                .maxStructuredBytes = scene ? info.maxStorageBufferBlockBytes : 0,
                .structuredOffsetAlignment = scene ? info.storageBufferOffsetAlignmentBytes : 0,
                .structuredUav = structuredUav};
    }

    EditorGraphProfile::EditorGraphProfile(const Platform::DeviceHost &host, std::size_t sceneViews,
                                            bool diagnostic, std::uint64_t shadowBytes, bool coreGBuffer,
                                            bool depthHierarchy, bool ambientOcclusion, bool contactShadows, bool taa,
                                            bool depthOfField, bool modelAssets, bool selectionCoverage)
    {
        const bool scene = sceneViews != 0;
        const auto info = host.GetInfo();
        constexpr std::array formats{RHI::Format::SRGBA8_UNORM, RHI::Format::RGBA8_UNORM,
                                     RHI::Format::RGBA16_FLOAT, RHI::Format::D32,
                                     RHI::Format::R11G11B10_FLOAT, RHI::Format::R16_UINT};
        std::size_t count = coreGBuffer ? formats.size() : (scene ? 4 : 2);
        for (std::size_t index = 0; index < count; ++index)
        {
            m_Textures[index] = {.format = formats[index], .dimension = RHI::TextureDimension::Texture2D,
                .sampleCount = 1, .maxWidth = info.maxTextureSizePixels, .maxHeight = info.maxTextureSizePixels,
                .maxDepth = 1, .maxLayers = 1,
                .formatSupport = host.GetDevice()->QueryFormatSupport(formats[index]),
                .copySource = true, .copyDestination = true, .clear = true,
                .presentation = formats[index] == RHI::Format::SRGBA8_UNORM};
            m_Textures[index].maxSampledLayers = m_Textures[index].SupportsShaderRead() ? 1u : 0u;
            if (host.HasFatalGraphicsError())
            {
                return;
            }
        }
        if (scene)
        {
            std::uint32_t maxEdge = 0;
            constexpr auto format = RHI::Format::RGBA32_FLOAT;
            const auto support = host.QueryCubeFormatSupport(format, maxEdge);
            if ((support & RHI::FormatSupport::ShaderSample) != 0)
            {
                m_Textures[count++] = {.format = format, .dimension = RHI::TextureDimension::TextureCube,
                    .sampleCount = 1, .maxWidth = maxEdge, .maxHeight = maxEdge, .maxDepth = 1, .maxLayers = 6,
                    .formatSupport = support, .copySource = true, .copyDestination = true, .maxSampledLayers = 6};
            }
        }
        // 普通二维 D32 历史与阴影数组使用同一深度采样状态. 各格式的可读性另由能力表核对.
        m_States[2] = Renderer::Detail::SampledState(TextureAspect::Depth);
        // 先确定是否需要深度采样的复合状态. Present 只追加到纹理表的有效末尾, 缓冲始终只取前两项.
        const bool vulkan = info.backend == Platform::GraphicsBackend::Vulkan;
        const auto boundaries = scene || shadowBytes != 0 ? 3u : 2u;
        if (vulkan)
        {
            m_States[boundaries] = RHI::ResourceStates::Present;
        }
        if (shadowBytes != 0)
        {
            std::uint32_t edge{}, layers{};
            if (host.QueryDepthArrayLimits(ShadowDepthFormat, edge, layers))
            {
                // 按实际数组目标的深度写入及采样能力准入. 下游绑定覆盖本 View 的连续层.
                m_Textures[count++] = {.format = ShadowDepthFormat, .dimension = RHI::TextureDimension::Texture2DArray,
                    .sampleCount = 1, .maxWidth = edge, .maxHeight = edge, .maxDepth = 1, .maxLayers = layers,
                    .formatSupport = RHI::FormatSupport::Texture | RHI::FormatSupport::DepthStencil |
                        RHI::FormatSupport::ShaderLoad | RHI::FormatSupport::ShaderSample,
                    .copySource = true, .copyDestination = true, .clear = true,
                    .maxSampledLayers = std::min(layers, MaxShadowLayers),
                    .layeredReadExport = true};
            }
        }
        const bool structuredUav = scene && host.SupportsDirectCompute();
        const auto addScreenTarget = [&](RHI::Format format) -> GraphTextureSupport &
        {
            auto &row = m_Textures[count++];
            row = {.format = format, .dimension = RHI::TextureDimension::Texture2D,
                .sampleCount = 1, .maxWidth = info.maxTextureSizePixels, .maxHeight = info.maxTextureSizePixels,
                .maxDepth = 1, .maxLayers = 1, .formatSupport = host.GetDevice()->QueryFormatSupport(format),
                .copySource = true, .copyDestination = true, .clear = true};
            row.maxSampledLayers = row.SupportsShaderRead() ? 1u : 0u;
            return row;
        };
        if (scene)
        {
            // 实体 ID 与落点位型共用二维整数附件和复制能力. 同一行的 image 访问位取自该目标的独立查询.
            const auto format = RHI::Format::R32_UINT;
            auto &row = addScreenTarget(format);
            const auto imageBits = RHI::FormatSupport::ShaderUavLoad | RHI::FormatSupport::ShaderUavStore |
                                   RHI::FormatSupport::ShaderAtomic;
            std::uint32_t maxLayers = 0;
            const auto storage = structuredUav ? host.QueryStorageImageFormatSupport(
                format, RHI::TextureDimension::Texture2D, maxLayers) : RHI::FormatSupport::None;
            row.formatSupport = (row.formatSupport & ~imageBits) | (storage & imageBits);
        }
        if (ambientOcclusion)
        {
            addScreenTarget(RHI::Format::R16_FLOAT);
        }
        if (contactShadows || selectionCoverage)
        {
            addScreenTarget(RHI::Format::R8_UNORM);
        }
        if (taa)
        {
            addScreenTarget(RHI::Format::R8_UINT);
        }
        if (depthOfField)
        {
            // 景深用二维 FP32 附件保存半径和 Reverse-Z 顺序. 环境 cube 的能力行独立.
            addScreenTarget(RHI::Format::RG32_FLOAT);
            addScreenTarget(RHI::Format::RGBA32_FLOAT);
        }
        if (depthHierarchy)
        {
            const auto format = RHI::Format::R32_FLOAT;
            std::uint32_t maxLayers = 0;
            const auto storage = structuredUav ? host.QueryStorageImageFormatSupport(
                format, RHI::TextureDimension::Texture2D, maxLayers) : RHI::FormatSupport::None;
            auto &row = m_Textures[count++];
            row = {.format = format, .dimension = RHI::TextureDimension::Texture2D, .sampleCount = 1,
                .maxWidth = info.maxTextureSizePixels, .maxHeight = info.maxTextureSizePixels,
                .maxDepth = 1, .maxLayers = 1, .formatSupport = host.GetDevice()->QueryFormatSupport(format) | storage,
                .copySource = true, .copyDestination = true, .clear = true};
            row.maxSampledLayers = row.SupportsShaderRead() ? 1u : 0u;
        }
        if (structuredUav)
        {
            const auto addStorage = [&](RHI::Format format, RHI::TextureDimension dimension)
            {
                std::uint32_t maxLayers = 0;
                const auto support = host.QueryStorageImageFormatSupport(format, dimension, maxLayers);
                if ((support & RHI::FormatSupport::ShaderUavStore) != RHI::FormatSupport::None)
                {
                    // 逐 target 记录同一设备观察到的能力. 允许创建 storage 的目标才进入场景编译表.
                    auto &row = m_Textures[count++];
                    row = {.format = format, .dimension = dimension, .sampleCount = 1,
                        .maxWidth = info.maxTextureSizePixels, .maxHeight = info.maxTextureSizePixels,
                        .maxDepth = 1, .maxLayers = maxLayers, .formatSupport = support,
                        .copySource = true, .copyDestination = true,
                        .clear = bool(support & RHI::FormatSupport::RenderTarget)};
                    row.maxSampledLayers = row.SupportsShaderRead() ? 1u : 0u;
                }
            };
            // RGBA8, RGBA16F 和 R32_UINT 的 2D 行已登记, 补充 R32_FLOAT 和数组目标.
            if (!depthHierarchy)
            {
                addStorage(RHI::Format::R32_FLOAT, RHI::TextureDimension::Texture2D);
            }
            for (const auto format : {RHI::Format::R32_FLOAT, RHI::Format::R32_UINT,
                                      RHI::Format::RGBA8_UNORM, RHI::Format::RGBA16_FLOAT})
            {
                addStorage(format, RHI::TextureDimension::Texture2DArray);
            }
        }
        // 没有正常场景色的图也可交付模型候选, 此时仍需要几何和材质表的 Buffer 能力.
        m_Options = {.textures = std::span(m_Textures).first(count),
            .buffers = FrameBufferSupport(info, scene || modelAssets, structuredUav),
            .textureBoundaryStates = std::span(m_States).first(boundaries + (vulkan ? 1u : 0u)),
            .bufferBoundaryStates = std::span(m_States).first<2>(),
            .maxColorAttachments = coreGBuffer ? 4u : depthOfField ? 3u : taa ? 2u : 1u,
            .transientByteBudget = sceneViews * ForwardAttachmentBudget + 32 * 1024 * 1024 + 4 +
                shadowBytes + ((!scene || diagnostic) ? DiagnosticUploadBudget : 0),
            .presentationFinalState = vulkan ? RHI::ResourceStates::Present : RHI::ResourceStates::ShaderResource,
            .transientObjectBudget = GraphResourcePool::DefaultLimit.objects};
    }

    /// @brief 一次尝试只返回一种动作. 开放列表前的图拒绝或视口准入失败可重建; 录制后的失败不追加安全图.
    enum class AttemptStatus
    {
        Succeeded,
        RebuildWithoutModelAssets,
        RebuildWithoutSurfacePreview,
        CompareWithoutPreview, ///< 共享容量拒绝, 仅在同组对照成功后给预览归因.
        RebuildWithoutEditorWork,
        RebuildWithoutPick,
        RebuildWithoutScreenshot, ///< 端点或复制声明本身已被拒绝, 结束该请求后重建.
        CompareWithoutScreenshot, ///< 整图被拒绝, 先保留请求, 由下一次同组准入确定归属.
        RebuildWithoutBloom,
        RebuildWithoutAmbientOcclusion,
        RebuildWithoutContactShadows,
        RebuildWithoutReflections,
        RebuildWithMainView,
        RebuildWithoutViewport,
        RebuildWithoutAssetUploads, ///< 同一封存帧只顺延一次新资产预览上传.
        UploadPending,
        GraphRejected,
        Cancelled,
        Stopped
    };

    /// @brief 可独立省去的当前编辑工作. 普通 UI, 预览和场景工作沿原候选继续.
    struct EditorFallback
    {
        bool overlay = false;
        bool gizmo = false;

        [[nodiscard]] bool Any() const noexcept { return overlay || gizmo; }
    };

    /// @brief 一张候选图的最终动作. 票据另记在原帧槽中.
    struct AttemptResult
    {
        AttemptStatus status;
        ViewSettingReason viewportReason = ViewSettingReason::None; ///< 移除视口生产者时传给占位或旧图, 区分等待和硬拒绝.
        bool viewportPublished = false; ///< 正常图实际采样并发布主 View 颜色. 此时窗口可能尚未交换.
        bool swapped = false; ///< 与 viewportPublished 同时成立才交出输入映射, 不代表设备执行完毕.
        bool usedViewport = false; ///< 包括安全 UI 实际采样的只读旧色.
        ViewId rejectedView; ///< 私有 Pass 失败或单路图容量拒绝所对应的 View.
        bool surfacePreviewPublished = false; ///< 仅在匹配普通主 View 的完整正常回执上成立.
        bool overlayPresented = false; ///< 当前正常 UI 实际使用叠加色.
        Editor::GizmoPresentation gizmo = Editor::GizmoPresentation::Absent;
        bool sceneCapacityRejected = false; ///< 仅在 Open 前拒绝了场景图, 资源池或上传容量.
        Editor::SurfacePreviewIssue previewFallback = Editor::SurfacePreviewIssue::None;
        std::size_t effectFallbackView = ForwardViewCount;
        AmbientOcclusionReason effectFallbackReason = AmbientOcclusionReason::None;
        BloomFallbacks bloomFallback;
        EditorFallback editorFallback;
        bool graphAdmitted = false; ///< 正常录制前已通过编译, 上传和图池准入.
        bool hardRejection = false; ///< 普通候选受到固定限制或合同拒绝, 仅在真正退回安全 UI 时影响窗口取源.
    };

    /// @brief 帧循环持有候选一次首错与收拢摘要. 准入分支的返回值只携带动作和状态.
    struct AttemptMessages
    {
        std::optional<Core::BoundedText> error;
        std::optional<Core::BoundedText> additional;
    };

    // 在离开图/准备作用域前复制阶段和原始 RHI 首错, 不让诊断借用图字符串或 arena.
    static Core::BoundedText DescribeFrameFailure(Platform::DeviceHost &host, std::string_view stage,
                                                  std::string_view reason) noexcept
    {
        Core::BoundedText message(stage);
        message.Append(": ");
        message.Append(reason);
        if (auto native = host.FirstGraphicsError(); native && native->View() != reason)
        {
            message.Append(" | RHI: ");
            message.Append(native->View());
        }
        return message;
    }

    /// @brief 在离开候选作用域前复制错误正文. 宿主已失效时禁止按调用方给出的退路重试.
    static AttemptResult Failed(Platform::DeviceHost &host, AttemptMessages &messages, AttemptStatus status,
                                std::string_view stage, std::string_view reason) noexcept
    {
        messages.error = DescribeFrameFailure(host, stage, reason);
        return {host.HasFatalGraphicsError() ? AttemptStatus::Stopped : status};
    }

    /// @brief 保留图硬拒绝的事实. CPU 存储和现有池占用都可能在后续普通帧恢复.
    static AttemptResult RejectFrameGraph(Platform::DeviceHost &host, AttemptMessages &messages, std::string_view stage,
                                          const GraphError &error) noexcept
    {
        auto result = Failed(host, messages, AttemptStatus::GraphRejected, stage, error.description.View());
        using enum GraphErrorCode;
        const auto code = error.code;
        result.hardRejection = code != OutOfStorage && code != PoolInFlight && code != PoolRetained &&
                               code != PoolRecording;
        return result;
    }

    // 只在 Open 前撤掉预览. 拥有型正文在此错误分支构造, 避免占用普通录制的调用栈.
    static AttemptResult RebuildWithoutPreview(Platform::DeviceHost &host, AttemptMessages &messages,
        Editor::SurfacePreviewIssue issue, std::string_view reason, bool compare = false) noexcept
    {
        const auto next = compare ? AttemptStatus::CompareWithoutPreview : AttemptStatus::RebuildWithoutSurfacePreview;
        auto result = Failed(host, messages, next, "Frame.SurfacePreview", reason);
        result.previewFallback = issue;
        return result;
    }

    /// @brief 两种可选屏幕效果共用录制前容量分类, 接触回执保留自己的有效状态.
    static ContactShadowReason ContactCapacityReason(AmbientOcclusionReason reason) noexcept
    {
        switch (reason)
        {
        case AmbientOcclusionReason::GraphStorage: return ContactShadowReason::GraphStorage;
        case AmbientOcclusionReason::GraphTransientCapacity: return ContactShadowReason::GraphTransientCapacity;
        case AmbientOcclusionReason::PoolCapacity: return ContactShadowReason::PoolCapacity;
        case AmbientOcclusionReason::PoolInFlight: return ContactShadowReason::PoolInFlight;
        case AmbientOcclusionReason::PoolRetained: return ContactShadowReason::PoolRetained;
        case AmbientOcclusionReason::PoolRecording: return ContactShadowReason::PoolRecording;
        case AmbientOcclusionReason::UploadPending: return ContactShadowReason::UploadPending;
        case AmbientOcclusionReason::UploadCapacity: return ContactShadowReason::UploadCapacity;
        default:
            assert(false);
            return ContactShadowReason::GraphStorage;
        }
    }

    /// @brief 在当前取得内撤去一路尚未录制的可选屏幕工作. 宿主致命错误仍结束整帧.
    static AttemptResult RebuildWithoutScreenEffect(Platform::DeviceHost &host, AttemptMessages &messages,
        std::size_t index, AmbientOcclusionReason reason, bool contact, bool reflection = false) noexcept
    {
        if (host.HasFatalGraphicsError())
        {
            return Failed(host, messages, AttemptStatus::Stopped, reflection ? "Frame.Reflections" : contact ? "Frame.ContactShadows" : "Frame.ScreenAO",
                reflection ? DescribeReflectionCapacity(reason) : contact ? DescribeContactShadowReason(ContactCapacityReason(reason)) :
                          DescribeAmbientOcclusionReason(reason));
        }
        return {.status = reflection ? AttemptStatus::RebuildWithoutReflections : contact ? AttemptStatus::RebuildWithoutContactShadows :
                                    AttemptStatus::RebuildWithoutAmbientOcclusion,
                .effectFallbackView = index, .effectFallbackReason = reason};
    }

    /// @brief 本图颜色版本和实际上传账单. 不保存到跨帧 owner.
    struct FrameDeclaration
    {
        TextureId color;
        bool windowUiComposed = false; ///< 正常窗口截图要求同一图的实际 UI 颜色写入.
        TextureId viewport;
        // viewport 保留同图物理版本供成功回执发布. editorOverlay 有效时仅替代 UI 的采样源.
        TextureId editorOverlay;
        GraphFailure overlayFailure; ///< 来自选择覆盖或最终合成声明. 仅本次尝试使用, 重组后重新判断.
        TextureId surfacePreview;
        Editor::SurfacePreviewIssue surfacePreviewIssue = Editor::SurfacePreviewIssue::Unavailable;
        /// 有正文的候选要么因预览声明失败重建, 要么省去占位并将这份原因写入提交票据.
        std::optional<Core::BoundedText> previewReason;
        std::optional<ForwardGraph> scene;
        PassId diagnosticUpload;
        std::vector<GraphUpload> uploads = std::vector<GraphUpload>(0);
    };

    /// @brief 从失败 Pass 定位私有 View. 容量错误没有私有 Pass 归属, 由准入处按本次选入的 View 判定.
    static ViewId RejectedView(const FrameDeclaration &frame, const GraphError &error) noexcept
    {
        if (frame.scene && error.code != GraphErrorCode::OutOfStorage &&
            error.code != GraphErrorCode::TransientBudgetExceeded)
        {
            return frame.scene->PassOwner(error.pass);
        }
        return {};
    }

    /// @brief 同槽附加请求自己的候选及准备事实. RenderFrame 保有到一次尝试结束.
    struct OffscreenCandidate
    {
        OffscreenViewRequest *request{};
        PreparedView prepared;
        PreparedViewOutput outputs;
        std::optional<Core::BoundedText> error;
        bool planned = false; ///< 当前仍有待收尾的计划. 收尾后由 request 和 outputs 记录实际结果.
        double prepareSeconds{};
    };

    /// @brief 仅主输出被实际采样时进入其 Forward 分支.
    static bool UsesMainScene(const PreparedViewOutput &output, const Editor::PreparedUiFrame *ui,
                              Editor::UiFrameMode mode) noexcept
    {
        return mode == Editor::UiFrameMode::Normal && output.Color() && output.Color()->scene &&
            ui && ui->UsesViewOutput();
    }

    // 占位文字可单独让出上传额度. 实际图像与共享层级的写入经过编译后按存活 Pass 一次准入.
    static bool FitsSurfacePreviewLabelUpload(Platform::DeviceHost &host, std::size_t chunkSize,
        std::span<const GraphUpload> declared, const Editor::PreparedUiFrame &ui,
        Editor::SurfacePreviewIssue issue)
    {
        GraphUploadBudget budget;
        for (const auto &write : declared)
        {
            budget.Append(write, write.bytes);
        }
        const auto geometry = ui.GeometryUploadBytes(issue);
        budget.buffers.insert(budget.buffers.end(), geometry.begin(), geometry.end());
        // UI 几何先按字对齐试算, 不改已有的场景写入条件. 最终准入仍按存活写入的实际对齐条件计算.
        budget.aligned.resize(budget.buffers.size(), 1);
        return host.CheckUploadCapacity(chunkSize, budget.textures, budget.buffers, budget.texels, budget.aligned) ==
                Platform::UploadAdmission::Ready;
    }

    // 主视口按实际 UI 采样选择新生产者或导入旧颜色. 附加 View 通过独立的 ShaderRead 出口保持活性.
    static GraphResult<FrameDeclaration> DeclareFrame(RenderGraph &graph, const Platform::PresentTarget &target,
        PreparedViewOutput &outputs, Editor::PreparedUiFrame *prepared, FrameSlot &slot,
        GraphExecutionDiagnostics diagnostics, const std::array<bool, ForwardViewCount> &selected,
        const PreparedSurfacePreview *preview, Editor::SurfacePreviewIssue previewIssue,
        Platform::DeviceHost &host, std::size_t uploadChunkSize, const std::array<bool, ForwardViewCount> &skipAo,
        const std::array<bool, ForwardViewCount> &skipContact, const std::array<bool, ForwardViewCount> &skipReflection,
        const BloomFallbacks &bloomFallback, bool includeModel, Editor::ViewportOverlay *overlay, PickGraphWork *pick)
    {
        FrameDeclaration declared;
        if (previewIssue != Editor::SurfacePreviewIssue::None)
        {
            declared.surfacePreviewIssue = previewIssue;
        }
        // 外部状态说明如何接入这张图像. 内容每次都从未定义开始, 即使 UI 全被裁剪也保留整幅清除.
        auto imported = graph.ImportTexture(target.texture, {target.entryState, target.finalState, false});
        if (const auto *error = std::get_if<GraphError>(&imported))
        {
            return *error;
        }
        auto cleared = graph.AddPass<TextureId>("Window clear", [&](PassBuilder &builder, auto &data)
        {
            declared.color = data = builder.Write(std::get<TextureId>(imported), GraphUsage::ColorAttachment,
                {.load = LoadOp::Clear, .clearValue = RHI::Color(0.018f, 0.024f, 0.035f, 1.f)});
            return declared.color.IsValid();
        }, +[](PassResources &, const TextureId &, RHI::CommandList &) noexcept -> GraphFailure
        {
            return std::nullopt;
        });
        if (const auto *error = std::get_if<GraphError>(&cleared))
        {
            return *error;
        }
        const auto [main, offscreen] = selected;
        if ((main || offscreen || includeModel) && prepared)
        {
            // 共享写入准入要求 UI 和诊断纹理也先于场景缓冲.
            if (auto error = prepared->DeclareTextureUploads(graph, declared.color, slot.bindings, declared.uploads))
            {
                return *error;
            }
        }
        if (!main && outputs.Color() && prepared && prepared->UsesViewOutput())
        {
            if (!outputs.PrepareUpload(slot.arena))
            {
                return GraphError{GraphErrorCode::OutOfStorage, Core::BoundedText("Cannot prepare diagnostic pixels")};
            }
            auto viewport = outputs.Declare(graph, declared.uploads);
            if (const auto *error = std::get_if<GraphError>(&viewport))
            {
                return *error;
            }
            declared.viewport = std::get<TextureId>(viewport);
            if (outputs.UploadBytes() != 0)
            {
                declared.diagnosticUpload = declared.uploads.back().pass;
            }
        }
        if (main || offscreen || includeModel)
        {
            // UI 几何已准备好, 此时才知道主视口与预览是否都有实际采样. 离屏沿自己的准备值声明.
            auto forward = slot.forward.Declare(graph, declared.uploads, selected, preview, skipAo, skipContact,
                                                skipReflection, bloomFallback, includeModel, main && overlay,
                                                main ? pick : nullptr);
            if (const auto *error = std::get_if<GraphError>(&forward))
            {
                if (error->code != GraphErrorCode::OutOfStorage && !includeModel && preview &&
                    preview->NeedsSurface() && !host.HasFatalGraphicsError())
                {
                    declared.surfacePreviewIssue = Editor::SurfacePreviewIssue::Unavailable;
                    declared.previewReason = error->description;
                    return declared;
                }
                return *error;
            }
            declared.scene = std::get<ForwardGraph>(std::move(forward));
            // 附件拒绝可能只产生部分出口. 拾取失败也可能使图不可继续声明, 此时只能交回拒因.
            if (declared.scene->previewAttachmentFailure || declared.scene->pickFailure)
            {
                return declared;
            }
            if (main)
            {
                const auto &source = *declared.scene->views[MainViewIndex];
                declared.viewport = source.display.Color();
                if (overlay)
                {
                    if (source.editorOverlayFailure)
                    {
                        declared.overlayFailure = source.editorOverlayFailure;
                        return declared;
                    }
                    const auto result = overlay->Declare(graph, source, declared.uploads);
                    if (const auto *error = std::get_if<GraphError>(&result))
                    {
                        declared.overlayFailure = *error;
                        return declared;
                    }
                    declared.editorOverlay = std::get<TextureId>(result);
                    // UI 读取编辑结果. 物理色由本图明确导出, 用于 View 的接受和后续只读回退.
                    if (auto error = graph.Export(declared.viewport, ExportUsage::ShaderRead))
                    {
                        return *error;
                    }
                }
                // 普通视口已有实际绘制, 预览还须有自己的读者. 只把本图结果交给下方的 UI 绑定表.
                if (preview)
                {
                    const auto produced = preview->Declare(graph, source, declared.uploads);
                    if (const auto *error = std::get_if<GraphError>(&produced))
                    {
                        if (error->code == GraphErrorCode::OutOfStorage)
                        {
                            return *error;
                        }
                        declared.surfacePreviewIssue = Editor::SurfacePreviewIssue::Unavailable;
                        declared.previewReason = error->description;
                        return declared;
                    }
                    declared.surfacePreview = std::get<TextureId>(produced);
                    declared.surfacePreviewIssue = Editor::SurfacePreviewIssue::None;
                }
                else if (prepared->SurfacePreviewGeometryRejected(Editor::SurfacePreviewIssue::None))
                {
                    declared.previewReason.emplace("Surface preview UI geometry capacity unavailable");
                    declared.surfacePreviewIssue = Editor::SurfacePreviewIssue::Omitted;
                }
            }
            if (offscreen)
            {
                const auto color = declared.scene->views[OffscreenViewIndex]->display.Color();
                if (auto error = graph.Export(color, ExportUsage::ShaderRead))
                {
                    return *error;
                }
            }
        }
        if (prepared)
        {
            // 标签因几何或上传额度被省略时复制 UI 选定的原因. 提交后 Finish 会先消费 UI 准备值.
            const auto issue = declared.surfacePreviewIssue;
            const auto omitted = Editor::SurfacePreviewIssue::Omitted;
            if (prepared->SurfacePreviewGeometryRejected(issue) ||
                ((main || offscreen) && !declared.surfacePreview.IsValid() &&
                 prepared->GeometryUploadBytes(issue) != prepared->GeometryUploadBytes(omitted) &&
                 !FitsSurfacePreviewLabelUpload(host, uploadChunkSize, declared.uploads, *prepared, issue)))
            {
                declared.previewReason.emplace(prepared->SurfacePreviewLabelReason(issue));
                declared.surfacePreviewIssue = omitted;
            }
            const bool composited = declared.editorOverlay.IsValid();
            const auto viewColor = composited ? declared.editorOverlay : declared.viewport;
            auto composed = prepared->BuildGraph(graph, declared.color, viewColor,
                                                 slot.bindings, declared.uploads, diagnostics, declared.surfacePreview,
                                                 declared.surfacePreviewIssue, composited);
            if (const auto *error = std::get_if<GraphError>(&composed))
            {
                return *error;
            }
            const auto uiColor = std::get<TextureId>(composed);
            declared.windowUiComposed = uiColor != declared.color;
            declared.color = uiColor;
        }
        if (auto error = graph.Export(declared.color, ExportUsage::Presentation))
        {
            return *error;
        }
        if (declared.scene)
        {
            // 主路已接入窗口的 UI 采样, 附加路已导出显示色. 只为这些消费者保留新生产的完整数组.
            for (std::size_t index = 0; index < ForwardViewCount; ++index)
            {
                const auto &output = declared.scene->views[index];
                if (output && output->reflectionCapture)
                {
                    if (auto error = graph.Export(output->reflectionColor, ExportUsage::ShaderRead, TextureRange{}))
                    {
                        return *error;
                    }
                    if (auto error = graph.Export(output->opaqueDepth, ExportUsage::ShaderRead,
                                                  TextureRange{.aspect = TextureAspect::Depth}))
                    {
                        return *error;
                    }
                }
                if (output && output->taaCapture)
                {
                    for (const auto color : {output->taaHdr, output->taaValidity})
                    {
                        if (auto error = graph.Export(color, ExportUsage::ShaderRead, TextureRange{}))
                        {
                            return *error;
                        }
                    }
                    // 无折射时两个历史角色可用同一 D32 出口. 折射写入的后段深度需要单独导出.
                    const auto raw = output->composite->depth;
                    if (!output->reflectionCapture || raw != output->opaqueDepth)
                    {
                        if (auto error = graph.Export(raw, ExportUsage::ShaderRead,
                                                      TextureRange{.aspect = TextureAspect::Depth}))
                        {
                            return *error;
                        }
                    }
                }
                if (!output || !output->shadowDepth.IsValid())
                {
                    continue;
                }
                const auto &depth = *slot.forward.PreparedShadowDepth(index);
                if (depth.retained)
                {
                    continue;
                }
                if (auto error = graph.Export(output->shadowDepth, ExportUsage::ShaderRead,
                    TextureRange{.layerCount = depth.count, .aspect = TextureAspect::Depth}))
                {
                    return *error;
                }
            }
        }
        return declared;
    }

    // GL 已发失败前缀时, 窗口目标可单独换代. 其余持久导入必须在 Close 后仍满足下次入口事实.
    // 不推测未执行到哪个 Pass, 按整个存活计划保守检查可能已消费的导入.
    // 池导入还检查所保留出口是否可读. 该检查会影响本轮能否继续处理后续帧, UI 请求由其 owner 确认.
    static bool ImportsCanRetry(const RenderGraph &graph, const CompiledGraphPlan &plan, RHI::Texture *target) noexcept
    {
        for (const auto &texture : plan.textures)
        {
            const auto &source = graph.Textures()[texture.resource.Identity().index];
            if (texture.importState && source.imported.Get() != target && (source.retained ?
                !source.retained.Readable() :
                (!source.desc.keepInitialState || source.desc.initialState != texture.importState->entry)))
            {
                return false;
            }
        }
        for (const auto &buffer : plan.buffers)
        {
            const auto &source = graph.Buffers()[buffer.resource.Identity().index];
            if (buffer.importState && (source.retained ? !source.retained.Readable() :
                (!source.desc.keepInitialState || source.desc.initialState != buffer.importState->entry)))
            {
                return false;
            }
        }
        return true;
    }

    /// @brief 逐路复制准备时可证明的版本. 无文档时保留 View 身份, 场景身份与内容代留空.
    static Editor::FrameSubject SubjectOf(const Scene::Scene *document, const View &view) noexcept
    {
        const auto settings = view.Settings();
        return {document ? document->Id() : Scene::SceneId{}, view.Id(), document ? document->Versions().renderContent : 0,
                settings.requestRevision, view.CameraRevision(), view.DocumentRevision(), view.ShadowRequestRevision(),
                settings.preview};
    }

    /// @brief 继承本轮 CPU 准备事实. TryFrame 按值接收各段读数, 重组时不累加前次尝试的耗时.
    /// 统计服务和程序表只在本轮借用. viewportRequested 区分没有视口与请求了视口却只能合成占位.
    struct FrameMeasurements
    {
        FrameStatistics &statistics;
        const ForwardRenderer &forward;
        bool viewportRequested{};
        Editor::FrameCpuSeconds cpu;
        ForwardResidencyCounts residency;
        Editor::ScenePreparationStatistics preparation;
    };

    /// @brief 只为完成裁剪的 View 记录候选和选中规模. 输出资格由接受回执单独记录.
    static Editor::ViewCullingStatistics MeasureCulling(const PreparedView &view) noexcept
    {
        if (!view.camera)
        {
            return {};
        }
        return {view.view, view.cullingSeconds, view.scene.primitives.size(), view.primitives.size(),
                view.scene.lights.size(), view.lights.size()};
    }

    /// @brief 按来源区分实际执行的场景行, View 和批次写入, 并读取两份 arena 的累计峰值.
    static void CompletePreparationStatistics(Editor::ScenePreparationStatistics &statistics, const FrameSlot &slot,
        const FrameDeclaration &declared, const CompiledGraphPlan &plan, bool main, bool offscreen) noexcept
    {
        statistics.views[MainViewIndex].accepted = main;
        statistics.views[OffscreenViewIndex].accepted = offscreen;
        for (const auto &upload : declared.uploads)
        {
            // UI 几何仍按 Other 参与准入. 单列已存活的投影, 顶点和索引, 不把纹理写入算成几何.
            if (upload.uiGeometry && IsLivePass(plan, upload.pass))
            {
                ++statistics.uiGeometry.writes;
                statistics.uiGeometry.bytes += upload.bytes;
            }
            if (upload.source == GraphUploadSource::Other || upload.source == GraphUploadSource::EditorOverlay ||
                upload.source == GraphUploadSource::ViewportPick ||
                !IsLivePass(plan, upload.pass))
            {
                continue;
            }
            auto *counts = &statistics.viewUploads;
            if (upload.source == GraphUploadSource::ForwardStatic)
            {
                counts = &statistics.staticUploads;
            }
            else if (upload.source == GraphUploadSource::ForwardDraw)
            {
                counts = &statistics.drawUploads;
            }
            // 分箱是 View 写入的子集. 按准备时的路和块记下源字节与实写字节, 下方总量只累计一次.
            if (const auto &tag = upload.froxel)
            {
                auto &bytes = statistics.froxelWrites[tag->view][tag->block];
                bytes.useful += tag->usefulBytes;
                bytes.written += upload.bytes;
            }
            ++counts->writes;
            counts->bytes += upload.bytes;
        }
        statistics.payload = {slot.arena.Capacity(), slot.arena.HighWater(), slot.arena.GrowthCount()};
        statistics.graph = {slot.graphArena.Capacity(), slot.graphArena.HighWater(), slot.graphArena.GrowthCount()};
        for (std::size_t i = 0; i < statistics.views.size(); ++i)
        {
            statistics.opaqueDraws[i] = slot.forward.OpaqueDrawStorage(i);
            statistics.views[i].drawBuildSeconds = slot.forward.DrawBuildSeconds(i);
        }
    }

    /// @brief 校验存活 Pass 的完整纹理版本及其采样或附件用途.
    static bool UsesDisplayTexture(const PlannedGraphPass &pass, TextureId version, GraphUsage usage) noexcept
    {
        return std::ranges::any_of(pass.uses, [&](const PlannedGraphUse &use)
        {
            const auto *texture = std::get_if<TextureUse>(&use.declaration);
            return texture && texture->access.resource == version && texture->access.usage == usage &&
                texture->write.has_value() == (usage == GraphUsage::ColorAttachment);
        });
    }

    /// @brief 核对本图显示路径与冻结候选. 每级须存活并使用本 View 的确切前驱版本.
    /// 两路可有相同尺寸和提交票据, 需逐级配对 Pass 和纹理版本才能识别自己的终端色.
    static bool MatchesDisplay(const CompiledGraphPlan &plan, const ForwardOutput &output,
                               const RenderedScene &scene, const ViewImageLayout &displayLayout) noexcept
    {
        const auto &display = output.display;
        const bool fxaa = scene.display.antiAliasing == AntiAliasing::Fxaa;
        const bool taa = scene.display.antiAliasing == AntiAliasing::Taa;
        const bool scale = output.source.layout != displayLayout;
        if (output.displaySettings != scene.display ||
            (scene.display.profile == DisplayProfile::AcesSdr) != display.lut.IsValid() ||
            fxaa != display.fxaa.pass.IsValid() || taa != output.taaCapture.has_value() ||
            scale != display.scale.pass.IsValid())
        {
            return false;
        }
        const auto matches = [&](const PostProcess::DisplayPassOutput &stage, TextureId source, TextureId lut = {})
        {
            const auto pass = std::ranges::find(plan.passes, stage.pass, &PlannedGraphPass::id);
            return output.OwnsPass(stage.pass) && pass != plan.passes.end() &&
                UsesDisplayTexture(*pass, source, GraphUsage::Sampled) &&
                UsesDisplayTexture(*pass, stage.color, GraphUsage::ColorAttachment) &&
                (!lut.IsValid() || UsesDisplayTexture(*pass, lut, GraphUsage::Sampled));
        };
        return matches(display.transform, output.displayHdr, display.lut) &&
            (!fxaa || matches(display.fxaa, display.transform.color)) &&
            (!scale || matches(display.scale, fxaa ? display.fxaa.color : display.transform.color));
    }

    /// @brief 活跃 Bloom 必须写出同一 View 的显示 HDR. MatchesDisplay 另核对其确切显示读端.
    static bool MatchesBloom(const CompiledGraphPlan &plan, const ForwardOutput &output) noexcept
    {
        if (!output.bloom.Applied())
        {
            return !output.bloomPass.IsValid();
        }
        if (!output.OwnsPass(output.bloomPass))
        {
            return false;
        }
        const auto producer = std::ranges::find(plan.passes, output.bloomPass, &PlannedGraphPass::id);
        return producer != plan.passes.end() && UsesDisplayTexture(*producer, output.displayHdr,
                                                                  GraphUsage::ColorAttachment);
    }

    // Open 后所有失败留在原录制, 依次完成图执行, Close, 提交, 发布资格核对和取得消费.
    // Close/交接区间独立检查, 但不能清除原图的失败结论. 无可靠票据时保持原 owner 等待退出收拢.
    static AttemptResult ExecuteFrame(Platform::DeviceHost &host, Editor::EditorSession &editor,
        View &view, const Platform::PresentationFrame &presentation, FrameSlot &slot, RHI::CommandList &commands,
        Core::Diagnostics &diagnostics, RenderGraph &graph, const CompiledGraphPlan &plan,
        const FrameDeclaration &declared, PreparedViewOutput &outputs, Editor::PreparedUiFrame *prepared,
        Editor::UiFrameMode mode, Platform::RhiErrorScope &errors, GraphExecutionDiagnostics graphErrors,
        bool &opened, FrameMeasurements measurements, OffscreenCandidate *offscreen, GraphPoolReservation &reservation,
        AttemptMessages &messages, ScreenshotCopy &screenshot)
    {
        auto &failure = messages.error;
        const auto stopped = [&](std::string_view stage, std::string_view reason)
        {
            auto &detail = failure ? messages.additional : failure;
            detail = DescribeFrameFailure(host, stage, reason);
            return AttemptResult{AttemptStatus::Stopped};
        };
        GraphExecutionOutputs execution;
        // 此时图和计划同时有效. 明细在 Open 前按需复制, 后续只能用同一图代补上提交结果.
        measurements.statistics.CaptureGraphDetails(graph, plan);
        // 从 Open 开始不再允许重建候选. 即使首次物化失败, 也须按录制或退出合同结束这一尝试.
        slot.diagnosticUploadBytes = IsLivePass(plan, declared.diagnosticUpload) ? outputs.UploadBytes() : 0;
        opened = true;
        screenshot.opened = screenshot.slot.has_value();
        commands.Open();
        if (!errors.IsClear())
        {
            return Failed(host, messages, AttemptStatus::Stopped, "Frame.Open", "Cannot open Graphics list");
        }
        // 物理包在 Open 时才确定. 先把取得绑定到本包, 再允许图接触实际附件或发起窗口复制.
        if (auto error = host.AuthorizePresentation(presentation.token, commands))
        {
            return stopped("Frame.Authorize", Platform::DescribeHostError(*error).View());
        }
        commands.CommitBarriers();
        if (host.HasFatalGraphicsError())
        {
            return Failed(host, messages, AttemptStatus::Stopped, "Frame.Open", "Fatal before graph execution");
        }
        // 以本图实际声明的 Forward 分支界定候选. 计数含场景和 UI, 按后端实际发出命令的边界截取.
        const bool measure = declared.scene.has_value();
        const auto before = measure ? host.ReadGraphicsCounts() : RHI::GraphicsOperationCounts{};
        auto timer = measure && errors.IsClear() ? measurements.statistics.ReserveTimer() :
            FrameStatistics::TimerReservation{};
        std::optional<Core::BoundedText> timerBeginError;
        if (timer.query)
        {
            commands.BeginTimerQuery(timer.query);
            if (!errors.IsClear())
            {
                bool reusable = false;
                if (!host.HasFatalGraphicsError())
                {
                    timerBeginError = host.FirstGraphicsError();
                    // 起点拒绝可发生在时间戳发出前. 由 RHI 确认原查询可重置, 成功则保留池项.
                    const auto reset = host.CaptureRhiErrors();
                    host.GetDevice()->ResetTimerQuery(timer.query);
                    reusable = reset.IsClear();
                }
                if (!reusable)
                {
                    measurements.statistics.FailTimer(timer);
                }
                timer = {.state = Editor::GpuIntervalState::Failed, .reportWhole = timer.reportWhole};
                if (!host.HasFatalGraphicsError())
                {
                    // 计时前区间已干净. 为实际图和其消费者重开同一个诊断对象, 由图接管确认包仍有效.
                    // 原生起点失败已使包或设备失效, 接管仍会拒绝.
                    errors = host.BeginFrameGraphicsDiagnostics();
                }
            }
        }
        // 区间绑定本次已准入的场景和编译计划. 执行器只见 PassId, View 和效果归属留在采集器.
        auto *screen = declared.scene ? measurements.statistics.ScreenTimers() : nullptr;
        if (screen)
        {
            screen->Prepare(*declared.scene, plan);
            graphErrors.timerOwner = screen;
            graphErrors.beginPassTimer = +[](void *owner, PassId pass, RHI::GraphRecording &recording)
            {
                return static_cast<ScreenTiming *>(owner)->Begin(pass, recording);
            };
        }
        // 只在等待恢复凭据时观察存活绘制的实际键. 共享准备表中的键也可能只被离屏 View 使用.
        struct ShaderUse
        {
            const ForwardRenderer &forward;
            const ForwardGraph *scene;
            ShaderFailureKey key;
            bool bound{};
        } use{measurements.forward, declared.scene ? &*declared.scene : nullptr};
        const auto &issue = measurements.statistics.Snapshot().shaderIssue;
        if (use.scene && use.scene->views[MainViewIndex] && issue && !issue->recoveredTicket &&
            !issue->withdrawn && issue->resolvedGeneration && issue->resolvedGeneration == slot.forward.ShaderGeneration() &&
            issue->subject.view == view.Id() && issue->shaderKey.role != Shader::ProductShader::Count)
        {
            use.key = issue->shaderKey;
            // use 只活到本次同步执行结束. 观察回调只记绑定命中, 未接受的前缀不产生恢复凭据.
            graphErrors.pipelineOwner = &use;
            graphErrors.observePipeline = +[](void *owner, PassId pass, const RHI::GraphicsPipeline *pipeline) noexcept
            {
                auto &sample = *static_cast<ShaderUse *>(owner);
                const auto &peer = sample.scene->views[OffscreenViewIndex];
                if (!sample.bound && (!peer || !peer->OwnsPass(pass)))
                {
                    sample.bound = sample.forward.MatchesActiveShader(sample.key, pipeline);
                }
            };
        }
        const auto graphStorageBefore = host.ReadGraphicsCounts();
        const auto graphStart = CpuClock::now();
        auto executed = ExecuteRenderGraph(graph, plan, *host.GetDevice(), commands, graphErrors, &reservation);
        measurements.cpu.graphExecute = SecondsSince(graphStart);
        const auto afterGraph = host.ReadGraphicsCounts();
        measurements.statistics.GraphStorageCreated(afterGraph - graphStorageBefore);
        ViewId rejectedView;
        if (const auto *error = std::get_if<GraphError>(&executed))
        {
            // 接管拒绝时保留可能造成包失效的原始时间戳错误. 图内其余失败使用自己的首错.
            failure = timerBeginError && error->code == GraphErrorCode::InvalidRecording ?
                DescribeFrameFailure(host, "Frame.TimerBegin", timerBeginError->View()) :
                DescribeFrameFailure(host, "Frame.Execute", error->description.View());
            rejectedView = RejectedView(declared, *error);
        }
        else
        {
            execution = std::move(std::get<GraphExecutionOutputs>(executed));
            if (FindTextureOutput(*execution, declared.color) != presentation.target.texture.Get())
            {
                failure.emplace("Graph did not return the acquired window color");
            }
        }
        if (!errors.IsClear() && !failure)
        {
            failure = DescribeFrameFailure(host, "Frame.Execute", "Graphics execution reported an error");
        }
        if (timer.query)
        {
            // 图执行结果已复制. 普通失败仍须配对终点, Fatal 时不再发命令, 未配对的起点随原包收拢.
            // 终点失败只在没有更早图错误时成为主因. 失败区间不发布测量值.
            const auto end = host.CaptureRhiErrors();
            if (!host.HasFatalGraphicsError())
            {
                commands.EndTimerQuery(timer.query);
            }
            if (!end.IsClear())
            {
                if (!failure)
                {
                    failure = DescribeFrameFailure(host, "Frame.TimerEnd", "Cannot finish the whole-frame GPU interval");
                }
                measurements.statistics.FailTimer(timer);
                timer = {.state = Editor::GpuIntervalState::Failed, .reportWhole = timer.reportWhole};
            }
        }
        if (host.HasFatalGraphicsError())
        {
            return {AttemptStatus::Stopped};
        }
        // 图错误已复制到 failure. 单独取样 Close, 允许合法前缀退休而不把原图重新判成成功.
        const auto closeErrors = host.CaptureRhiErrors();
        commands.Close();
        if (!closeErrors.IsClear() && host.HasFatalGraphicsError())
        {
            return stopped("Frame.Close", "Fatal while closing Graphics list");
        }
        // 只有在宿主已接管取消后才调用. 主循环随后释放列表, 让未提交包解除查询, 上传和图池占用.
        const auto discarded = [&]() -> AttemptResult
        {
            slot.discardRecording = true;
            measurements.statistics.GraphReceipt(0, false);
            if (screen)
            {
                screen->Finish(0, {});
            }
            if (!editor.BaseFontReady() && failure)
            {
                return stopped("Frame.InitialUi", "Required base font was not accepted");
            }
            return {.status = AttemptStatus::Cancelled, .rejectedView = rejectedView};
        };
        // Vulkan 的普通录制错误可能连有效关闭包都没有. 只用 token 归还本轮取得, 不走 GL 前缀提交.
        if (presentation.target.finalState == RHI::ResourceStates::Present && (failure || !closeErrors.IsClear()))
        {
            if (!failure)
            {
                failure = DescribeFrameFailure(host, "Frame.Close", "Cannot close Graphics list");
            }
            if (auto error = host.CancelPresentation(presentation.token))
            {
                return stopped("Frame.Cancel", Platform::DescribeHostError(*error).View());
            }
            return discarded();
        }
        if (!closeErrors.IsClear())
        {
            return stopped("Frame.Close", "Cannot close Graphics list");
        }
        const bool recorded = !failure;
        const auto handoffErrors = host.CaptureRhiErrors();
        if (auto error = host.PrepareSubmission(presentation.token, commands, recorded))
        {
            return stopped("Frame.Presentation", Platform::DescribeHostError(*error).View());
        }
        if (!handoffErrors.IsClear())
        {
            return stopped("Frame.Presentation", "Window color handoff failed");
        }
        std::optional<Platform::HostError> hostError;
        // 只测 SubmitPresentation 调用本身. GL 在此登记完成观察, Vulkan 在此处理队列同步.
        // 收到取消或错误时丢弃局部耗时. 后续呈现单独计时, 不回填到本区间.
        const auto submitStart = CpuClock::now();
        const auto receipt = host.SubmitPresentation(presentation.token, hostError);
        measurements.cpu.submit = SecondsSince(submitStart);
        // 原生接受后的保活由宿主负责. 此处只采纳通过当前诊断和持久 Fatal 检查的回执.
        if (hostError || !handoffErrors.IsClear() || host.HasFatalGraphicsError())
        {
            return stopped("Frame.Submit", hostError ? Platform::DescribeHostError(*hostError).View() :
                                                       "Submission diagnostics rejected the result");
        }
        if (receipt.cancelled)
        {
            // 录制成功后仍可能因尺寸变化转为取消. 此时没有图形票据, UI 准备值随候选析构撤销.
            return discarded();
        }
        if (!receipt.ticket)
        {
            return stopped("Frame.Submit", "Submission has no reliable receipt");
        }
        // Vulkan 到提交准备时才录入本批首用屏障. GL 仍在图尾截断, 排除窗口复制.
        const auto graphEnd = measure && presentation.target.finalState == RHI::ResourceStates::Present
            ? host.ReadGraphicsCounts() : afterGraph;
        const auto native = measure ? graphEnd - before : RHI::GraphicsOperationCounts{};
        slot.lastSubmission = receipt.ticket;
        const bool accepted = recorded && receipt.colorValid;
        measurements.statistics.GraphReceipt(receipt.ticket, accepted);
        ReportTicket(diagnostics, "Window Graphics submission accepted", receipt.ticket, {},
                     accepted ? Core::DiagnosticEvent::Submitted : Core::DiagnosticEvent::Message);
        // Finish 会消费 UI 准备值. 先取裁剪后实际读取的角色, 安全图对旧色的读取也计在内.
        const bool usedViewport = prepared && prepared->UsesViewOutput();
        const auto gizmo = prepared ? prepared->Gizmo() : Editor::GizmoPresentation::Absent;
        // 确认只消费当前图实际执行的 UI 请求. 安全图可以确认自己的上传, 但永不发布旧 View 快照.
        if (prepared)
        {
            const bool confirmed = prepared->Finish({commands, plan, execution.get(), receipt.ticket, accepted});
            assert(confirmed == accepted);
            static_cast<void>(confirmed);
        }
        const auto publishView = [&](View &owner, PreparedViewOutput &candidate, TextureId color,
                                     const ForwardOutput *produced)
        {
            // 两路可共用提交票据. 先按本图的显示版本找导出, 再用生产源的渲染栅格核对场景候选.
            // Publish 另查 View 的请求代和导出的显示尺寸. 任一边界拒绝时, 已接受的颜色仍属原票据.
            const auto *output = FindTextureExport(*execution, color);
            const auto *planned = candidate.Color();
            if (planned && planned->scene &&
                (!produced || produced->display.Color() != color ||
                 produced->source.view != owner.Id() || produced->source.scene != planned->scene->scene ||
                 produced->source.contentRevision != planned->scene->contentRevision ||
                 produced->source.layout != planned->scene->renderLayout ||
                 produced->source.camera != planned->scene->camera ||
                 produced->source.opaquePath != planned->scene->opaquePath ||
                 planned->scene->shaderGeneration != slot.forward.ShaderGeneration() ||
                 !MatchesDisplay(plan, *produced, *planned->scene, planned->layout)))
            {
                return false;
            }
            std::optional<ReflectionHistory> history;
            const auto paired = [&](TextureId id, TextureRange range, RHI::Format format)
                -> const GraphRetainedResource *
            {
                const auto *item = FindTextureExport(*execution, TextureExport{id, range, ExportUsage::ShaderRead});
                if (!item || !item->retained)
                {
                    return nullptr;
                }
                const auto extent = produced->source.layout.outputExtent;
                const auto &desc = item->retained.Texture()->GetDesc();
                return desc.width == extent.width && desc.height == extent.height && desc.format == format &&
                    desc.sampleCount == 1 ? &item->retained : nullptr;
            };
            if (produced && produced->reflectionCapture)
            {
                // 同一票据可同时含两路同尺寸 D32, 折射还会产生后段 D32. 此处只取本路透明前的图版本.
                // depth aspect 和 ShaderRead 用途须与导出声明一致. 下方的尺寸和格式检查只核对附件布局.
                const auto *hdr = paired(produced->reflectionColor, {}, RHI::Format::RGBA16_FLOAT);
                const auto *raw = paired(produced->opaqueDepth, {.aspect = TextureAspect::Depth}, RHI::Format::D32);
                if (!hdr || !raw)
                {
                    return false;
                }
                history = *produced->reflectionCapture;
                history->color = *hdr;
                history->depth = *raw;
            }
            std::optional<TaaHistory> taa;
            if (produced && produced->taaCapture)
            {
                // 同一提交可能有两路 TAA, 也可能有同尺寸的透明前 D32. 始终取本路实际合成的版本.
                const auto *hdr = paired(produced->taaHdr, {}, RHI::Format::RGBA16_FLOAT);
                const auto *raw = paired(produced->composite->depth, {.aspect = TextureAspect::Depth},
                                         RHI::Format::D32);
                const auto *validity = paired(produced->taaValidity, {}, RHI::Format::R8_UINT);
                if (!hdr || !raw || !validity || !IsLivePass(plan, produced->taaPass))
                {
                    return false;
                }
                taa = *produced->taaCapture;
                taa->color = *hdr;
                taa->depth = *raw;
                taa->validity = *validity;
            }
            if (output && planned && planned->scene)
            {
                // 导出色与上方的场景候选已配对. 只有编译计划保留了雾 Pass, 其程序和介质才属于这笔提交.
                if (produced->heightFogProduction && !IsLivePass(plan, produced->heightFogPass))
                {
                    return false;
                }
                owner.SetPreparedHeightFog(candidate, produced->heightFogState, produced->heightFogProduction);
                // 镜头状态随本路显示候选发布. 上面配对的 TAA 颜色来自更早的解析 Pass.
                const bool dof = produced->depthOfFieldState == DepthOfFieldState::Physical;
                if (dof != produced->depthOfFieldPass.IsValid() || (dof && !IsLivePass(plan, produced->depthOfFieldPass)))
                {
                    return false;
                }
                owner.SetPreparedDepthOfField(candidate, produced->depthOfFieldState);
                if (!MatchesBloom(plan, *produced))
                {
                    return false;
                }
                owner.SetPreparedBloom(candidate, produced->bloom);
            }
            return output && owner.Publish(std::move(candidate), output->object, output->retained, receipt.ticket,
                history ? &*history : nullptr,
                produced && produced->composite ? &produced->composite->depthInfo : nullptr, taa ? &*taa : nullptr);
        };
        const auto *mainScene = declared.scene && declared.scene->views[MainViewIndex] ?
            &*declared.scene->views[MainViewIndex] : nullptr;
        const bool published = accepted && usedViewport && mode == Editor::UiFrameMode::Normal &&
            publishView(view, outputs, declared.viewport, mainScene);
        // 窗口色按有效 UI 合成提交结算. 两种主路颜色还须由同笔提交发布该次 View 候选.
        screenshot.accepted = accepted && (screenshot.image.presentation.window.IsValid() || published);
        if (accepted && declared.scene)
        {
            // 共享存储按本计划的写入确认. 每路显示色另外用自己的出口查找原生对象, 再核对所属 View 的请求.
            slot.forward.Confirm(*declared.scene, plan);
            if (slot.forward.ModelAssetsReady(declared.scene->modelRequest))
            {
                editor.ReportModelAssets(declared.scene->modelRequest, ViewSettingReason::None);
            }
            const auto confirmDepth = [&](View &owner, std::size_t index)
            {
                // 调用处已确认本路颜色发布成功. 只有新生产的组有深度出口, 只读命中继续沿用原回执.
                const auto depth = declared.scene->views[index]->shadowDepth;
                if (depth.IsValid())
                {
                    if (const auto *output = FindTextureExport(*execution, depth))
                    {
                        slot.forward.ConfirmShadowDepth(owner, index, output->retained, receipt.ticket);
                    }
                }
            };
            if (published && declared.scene->views[MainViewIndex])
            {
                confirmDepth(view, MainViewIndex);
                measurements.statistics.PublishAcceptedShadows(MainViewIndex, view);
            }
            if (offscreen)
            {
                auto &request = *offscreen->request;
                const auto &produced = *declared.scene->views[OffscreenViewIndex];
                if (publishView(request.view, offscreen->outputs, produced.display.Color(), &produced))
                {
                    confirmDepth(request.view, OffscreenViewIndex);
                    measurements.statistics.PublishAcceptedShadows(OffscreenViewIndex, request.view);
                    request.reason = ViewSettingReason::None;
                    request.submission = receipt.ticket;
                }
            }
        }
        if (screen)
        {
            // 同一提交可能只发布一路. 分别按实际颜色回执结算, 另一 View 保留的旧颜色没有本票据的样本.
            const auto *main = published && mainScene ? &*view.LastRenderedScene() : nullptr;
            const auto *peer = offscreen && offscreen->request->submission == receipt.ticket ?
                &*offscreen->request->view.LastRenderedScene() : nullptr;
            screen->Finish(receipt.ticket, {main, peer});
        }
        std::optional<Editor::SceneFrameIdentity> measuredSource;
        const bool measuredMain = published && measure && declared.scene->views[MainViewIndex].has_value();
        const bool measuredOffscreen = offscreen && offscreen->request->submission == receipt.ticket;
        if (measuredMain || measuredOffscreen)
        {
            // 单个统计来源优先保留主 View, 纯离屏正常帧使用实际接受的附加 View.
            const auto &measured = measuredMain ? view : offscreen->request->view;
            const auto retained = measured.LastAcceptedOutput();
            const auto &last = *retained.Color()->scene;
            measuredSource = Editor::SceneFrameIdentity{receipt.ticket, last.scene, measured.Id(), last.contentRevision,
                last.documentRevision, last.mode, last.renderLayout, retained.Color()->layout, last.display,
                last.shaderGeneration, last.directionalCascades, last.localShadow, last.opaquePath};
        }
        // 已发布的场景颜色按本次票据登记整图计时. 只有失败前缀时, 已发查询交回计时池等待回收.
        // Present 失败会直接返回, 所以在交换前完成登记. 交换结果和等待耗时在下方另行发布.
        measurements.statistics.FinishTimer(timer, measuredSource ? &*measuredSource : nullptr);
        // 图形提交已结算. 呈现过期只影响交换和后续重建, 已发布的历史和计时查询继续使用原票据.
        const auto result = host.Present(presentation.token, hostError);
        // 安全 UI 也可能交换窗口. 先登记实际尝试, 只有下方的正常场景才可更新场景统计.
        measurements.statistics.PublishPresent(result);
        if (hostError)
        {
            return stopped("Frame.Present", Platform::DescribeHostError(*hostError).View());
        }
        if (measuredSource)
        {
            // 实际接受的场景图才有这份提交耗时. 固定输入采样还要核对同票据的成功交换.
            // 录制命中, 主路接受和交换属于同一票据时才登记. 是否匹配原失败由统计服务在窗口交接后判断.
            if (measuredMain && result.swapped && use.bound)
            {
                measurements.statistics.RecordShaderUse(receipt.ticket);
            }
            const auto index = measuredMain ? MainViewIndex : OffscreenViewIndex;
            // 上传账单汇总整张正常图. 几何工作量只取所选出口, 用其深度和颜色 Pass 的存活性分别计数.
            CompletePreparationStatistics(measurements.preparation, slot, declared, plan, measuredMain,
                                          measuredOffscreen);
            // 同票据的附加路也能单独成功. 先确认主路发布, 再排除保留受光基础模式的两类阴影诊断.
            // 若诊断未获分配而实际交付普通受光色, 仍按主路的查询表更新, 包括没有影图的结果.
            if (measuredMain && IsLitPreview(measuredSource->preview) && !measuredSource->directionalCascades &&
                !measuredSource->localShadow)
            {
                measurements.statistics.AcceptLight(*measuredSource, slot.forward.PreparedShadows());
            }
            measurements.statistics.Publish({*measuredSource, measurements.cpu, native, host.ReadUploadStorage(),
                slot.forward.ExecutedWorkCounts(index, *declared.scene->views[index], plan),
                measurements.residency, plan.passes.size(), result.swapped,
                result.attempted ? std::optional(result.presentWaitSeconds) : std::nullopt, timer.state,
                measurements.preparation, slot.forward.ExecutedOpaqueWork(index, *declared.scene->views[index],
                    graph, plan, measuredMain ? declared.surfacePreview : TextureId{})});
        }
        if (failure)
        {
            // Present 已消耗无效颜色的取得, 未交换. 能否继续还取决于基础 UI 和其它持久导入.
            if (!editor.BaseFontReady())
            {
                return stopped("Frame.InitialUi", "Required base font was not accepted");
            }
            if (!ImportsCanRetry(graph, plan, presentation.target.texture.Get()))
            {
                return stopped("Frame.Retry", "Persistent import states cannot be re-established");
            }
            return {.status = AttemptStatus::Cancelled, .rejectedView = rejectedView};
        }
        if (result.swapped)
        {
            ReportTicket(diagnostics, "Editor window presented", result.ticket, {}, Core::DiagnosticEvent::Presented);
        }
        if (declared.surfacePreviewIssue == Editor::SurfacePreviewIssue::Omitted && declared.previewReason)
        {
            ReportTicket(diagnostics, "Surface preview omitted", receipt.ticket, declared.previewReason->View());
        }
        if (published && declared.editorOverlay.IsValid())
        {
            const auto &notice = declared.scene->views[MainViewIndex]->selectionCoverageFailure;
            if (notice)
            {
                editor.ReportViewportOverlay(notice);
                ReportTicket(diagnostics, "Selection outline omitted", receipt.ticket, notice->View());
            }
        }
        return {.status = AttemptStatus::Succeeded, .viewportPublished = published,
                .swapped = result.swapped, .usedViewport = usedViewport,
                .surfacePreviewPublished = published && declared.surfacePreview.IsValid(),
                .overlayPresented = published && declared.editorOverlay.IsValid(), .gizmo = gizmo};
    }

    using Editor::GraphAdmissionStage;
    using Editor::GraphAdmissionStatus;

    // 池容量被包或持有者暂占可在后续阶段恢复. 永久额度不足与图合同拒绝分别显示.
    static GraphAdmissionStatus AdmissionStatus(GraphErrorCode code) noexcept
    {
        using enum GraphErrorCode;
        switch (code)
        {
        case PoolInFlight:
        case PoolRetained:
        case PoolRecording: return GraphAdmissionStatus::Waiting;
        case OutOfStorage:
        case TransientBudgetExceeded:
        case PoolBudgetExceeded:
        case LivePassesRejected: return GraphAdmissionStatus::Capacity;
        default: return GraphAdmissionStatus::Rejected;
        }
    }

    // 编译和图池共用这一入口. 先保存失败阶段和原始原因, 再决定是否可在同一次取得内重建较小的图.
    // 只在准入失败时构造拥有型错误. 常规录制的调用栈无需为两个拒绝分支各保留诊断正文.
    static AttemptResult RejectGraphAdmission(Platform::DeviceHost &host, FrameStatistics &statistics,
        const FrameDeclaration &declared, const GraphError &error, GraphAdmissionStage stage,
        AttemptMessages &messages) noexcept
    {
        const bool pool = stage == GraphAdmissionStage::Pool;
        auto result = RejectFrameGraph(host, messages, pool ? "Frame.GraphPool" : "Frame.Compile", error);
        if (result.status == AttemptStatus::Stopped)
        {
            return result;
        }

        const auto code = error.code;
        // 两处的 OutOfStorage 都来自录制前的合计 CPU 表分配, 没有私有 Pass 归属.
        const auto capacityReason = [code, pool]
        {
            using enum AmbientOcclusionReason;
            if (code == GraphErrorCode::OutOfStorage)
            {
                return GraphStorage;
            }
            if (!pool)
            {
                return code == GraphErrorCode::TransientBudgetExceeded ? GraphTransientCapacity : None;
            }
            switch (code)
            {
            case GraphErrorCode::PoolBudgetExceeded: return PoolCapacity;
            case GraphErrorCode::PoolInFlight: return PoolInFlight;
            case GraphErrorCode::PoolRetained: return PoolRetained;
            case GraphErrorCode::PoolRecording: return PoolRecording;
            default: return None;
            }
        }();
        const bool capacity = capacityReason != AmbientOcclusionReason::None;
        const bool cpuStorage = capacityReason == AmbientOcclusionReason::GraphStorage;
        if (pool || (capacity && !cpuStorage))
        {
            statistics.ReportPoolPressure(error.description);
        }
        const bool main = declared.scene && declared.scene->views[MainViewIndex];
        const bool offscreen = declared.scene && declared.scene->views[OffscreenViewIndex];
        const auto single = main ? MainViewIndex : OffscreenViewIndex;
        const bool soloAo = main != offscreen && declared.scene->views[single]->ambientOcclusion.has_value();
        const bool soloReflection = main != offscreen && declared.scene->views[single]->reflectionCapture.has_value();
        const bool soloContact = main != offscreen && declared.scene->views[single]->contactShadows.IsValid();
        // 先解开可选预览, 再分离场景路. 单路重试均重新编译实际存活的图并向原池准入.
        if (capacity && declared.surfacePreview.IsValid())
        {
            result.status = AttemptStatus::RebuildWithoutSurfacePreview;
            result.previewFallback = cpuStorage ? Editor::SurfacePreviewIssue::Unavailable :
                                                  Editor::SurfacePreviewIssue::PoolCapacity;
        }
        else if (capacity && main && offscreen)
        {
            result.status = AttemptStatus::RebuildWithMainView;
        }
        else if (capacity && (soloReflection || soloContact || soloAo))
        {
            // CPU 存储失败保留原阶段及首因. 其余容量原因写入本次撤去的效果回执.
            if (!cpuStorage)
            {
                messages.error.reset();
            }
            return RebuildWithoutScreenEffect(host, messages, single, capacityReason, soloContact, soloReflection);
        }
        result.sceneCapacityRejected = capacity && (main || offscreen);
        if (pool || capacity)
        {
            result.viewportReason = ViewSettingReason::SceneOutputUnavailable;
            if (capacity && main != offscreen)
            {
                result.rejectedView = declared.scene->views[main ? MainViewIndex : OffscreenViewIndex]->source.view;
            }
        }
        else
        {
            result.rejectedView = RejectedView(declared, error);
        }
        return result;
    }

    /// @brief 容量可随对端计划或票据完成而恢复. 报告本轮路径原因, 保留下轮尝试该路径的资格.
    static void ReportSceneCapacityRejection(View &owner, const PreparedViewOutput &output,
                                             ViewSettingReason reason, const Core::BoundedText *detail) noexcept
    {
        assert(output.Color() && output.Color()->scene && !output.IsRetained());
        const auto &scene = *output.Color()->scene;
        if (scene.opaquePath == owner.RequestedOpaquePath() && IsLitPreview(scene.mode) &&
            !scene.directionalCascades && !scene.localShadow)
        {
            owner.ReportOpaquePreparation(scene.scene, scene.documentRevision, reason, detail);
        }
    }

    /// @brief 离屏请求拒绝时报告当轮状态, 其上一接受版本仍通过 View 借出.
    static void RejectOffscreenOutput(OffscreenViewRequest &request, ViewSettingReason reason) noexcept
    {
        request.reason = reason;
        static_cast<void>(request.view.Unavailable(reason));
    }

    /// @brief 以同 View 的只读接受快照重建 UI. 只在拒绝分支物化旧色, 缩短主帧调用链的栈占用.
    static void UseLastAcceptedViewport(View &view, PreparedViewOutput &outputs, Editor::UiFrameMode &mode,
                                        ViewSettingReason reason) noexcept
    {
        mode = Editor::UiFrameMode::SafeUi;
        if (reason != ViewSettingReason::None)
        {
            static_cast<void>(view.Unavailable(reason));
        }
        outputs = view.LastAcceptedOutput(reason);
    }

    /// @brief 先寻找保留全部物理工作和原读者的编辑回退. 两种单项均可时优先保留手柄.
    /// @pre 全图账单已校验顺序. 试算只用存活写入, 实际提交前以重建图重新准入.
    static EditorFallback EditorUploadFallback(Platform::DeviceHost &host, std::size_t chunkSize,
        const CompiledGraphPlan &plan, std::span<const GraphUpload> uploads, EditorFallback available)
    {
        for (const auto omit : {EditorFallback{true, false}, EditorFallback{false, true}, EditorFallback{true, true}})
        {
            if ((omit.overlay && !available.overlay) || (omit.gizmo && !available.gizmo))
            {
                continue;
            }
            const auto source = omit.overlay ? std::optional{GraphUploadSource::EditorOverlay} : std::nullopt;
            const auto measured = CollectGraphUploads(plan, uploads, source, omit.gizmo);
            const auto &budget = std::get<GraphUploadBudget>(measured);
            if (host.CheckUploadCapacity(chunkSize, budget.textures, budget.buffers, budget.texels, budget.aligned) ==
                Platform::UploadAdmission::Ready)
            {
                return omit;
            }
        }
        return {};
    }

    /// @brief 在全量上传被拒后寻找能交付正常图的 Bloom 旁路组合. 双路优先保留主视口的效果.
    /// @pre 全量账单已按同图存活计划通过顺序校验. 最终上传额度由重建图的实际存活账单决定.
    static BloomFallbacks BloomUploadFallbacks(Platform::DeviceHost &host, std::size_t chunkSize,
        const CompiledGraphPlan &plan, const ForwardGraph &scene, std::span<const GraphUpload> uploads,
        Platform::UploadAdmission admission)
    {
        const auto live = [&](std::size_t index)
        {
            return scene.views[index] && IsLivePass(plan, scene.views[index]->bloomPass);
        };
        const bool main = live(MainViewIndex), peer = live(OffscreenViewIndex);
        if (!main && !peer)
        {
            return {};
        }
        const auto reason = admission == Platform::UploadAdmission::Pending ?
            BloomState::UploadPending : BloomState::UploadCapacity;
        std::vector<GraphUpload> remaining;
        for (const auto omit : {std::array{false, true}, std::array{true, false}, std::array{true, true}})
        {
            if ((omit[MainViewIndex] && !main) || (omit[OffscreenViewIndex] && !peer))
            {
                continue;
            }
            remaining.assign(uploads.begin(), uploads.end());
            std::erase_if(remaining, [&](const GraphUpload &upload)
            {
                return upload.source == GraphUploadSource::ForwardBloom &&
                    ((omit[MainViewIndex] && scene.views[MainViewIndex]->OwnsPass(upload.pass)) ||
                     (omit[OffscreenViewIndex] && scene.views[OffscreenViewIndex]->OwnsPass(upload.pass)));
            });
            // 删除分支内的写入不改变原计划剩余写入的顺序. 重组后仍用新图核对准入, 不消费这里的试算结果.
            const auto measured = CollectGraphUploads(plan, remaining);
            const auto &budget = std::get<GraphUploadBudget>(measured);
            if (host.CheckUploadCapacity(chunkSize, budget.textures, budget.buffers, budget.texels, budget.aligned) ==
                Platform::UploadAdmission::Ready)
            {
                return {omit[MainViewIndex] ? std::optional{reason} : std::nullopt,
                        omit[OffscreenViewIndex] ? std::optional{reason} : std::nullopt};
            }
        }
        return {};
    }

    // 先准备 UI 并编译图. 按存活上传账单检查设备容量, 再向会话图池预留本计划的物理槽, 两者就绪才 Open.
    // 失败返回按局部对象逆序结束计划, 图和准备值, 调用者随后才可 reset 槽.
    // 宿主首错捕获持续到下一候选或 Shutdown; 本次错误须在返回前复制到帧循环提供的正文存储.
    static AttemptResult TryFrame(Platform::DeviceHost &host, Editor::EditorSession &editor, View &view,
        const Platform::PresentationFrame &presentation, FrameSlot &slot, RHI::CommandList &commands,
        Core::Diagnostics &diagnostics, PreparedViewOutput &outputs, Editor::UiFrameMode mode,
        FrameMeasurements measurements, OffscreenCandidate *offscreen, GraphResourcePool &graphPool,
        const PreparedSurfacePreview *preview, std::string_view previewReason, Editor::SurfacePreviewIssue previewFallback,
        const std::array<AmbientOcclusionReason, ForwardViewCount> &aoFallback,
        const std::array<AmbientOcclusionReason, ForwardViewCount> &contactFallback,
        const std::array<AmbientOcclusionReason, ForwardViewCount> &reflectionFallback,
        const BloomFallbacks &bloomFallback, bool includeModel, Editor::ViewportOverlay *overlay, bool omitGizmo,
        PickGraphWork *pick, ScreenshotReadbacks *screenshots, ScreenshotCopy &screenshot,
        AttemptMessages &messages)
    {
        bool opened = false;
        bool hasPreview = false;
        auto &statistics = measurements.statistics;
        statistics.BeginGraphAttempt();
        auto admissionStage = GraphAdmissionStage::Reserve;
        const auto dropPick = [&](std::string_view reason)
        {
            return Failed(host, messages, AttemptStatus::RebuildWithoutPick, "Frame.ViewportPick", reason);
        };
        const auto dropScreenshot = [&](std::string_view reason,
                                        AttemptStatus status = AttemptStatus::RebuildWithoutScreenshot)
        {
            return Failed(host, messages, status, "Frame.Screenshot", reason);
        };
        const auto dropModel = [&](ViewSettingReason reason, std::string_view detail)
        {
            messages.error.emplace(detail);
            return AttemptResult{.status = AttemptStatus::RebuildWithoutModelAssets, .viewportReason = reason};
        };
        const auto dropOverlay = [&](std::string_view reason, bool dropGizmo = false)
        {
            auto result = Failed(host, messages, AttemptStatus::RebuildWithoutEditorWork, "Frame.EditorOverlay", reason);
            result.editorFallback = {true, dropGizmo};
            return result;
        };
        const auto dropEditorUploads = [&](EditorFallback omit)
        {
            if (omit.overlay)
            {
                return dropOverlay("Editor overlay omitted to fit Graphics upload capacity", omit.gizmo);
            }
            return AttemptResult{.status = AttemptStatus::RebuildWithoutEditorWork, .editorFallback = omit};
        };
        try
        {
            auto errors = host.BeginFrameGraphicsDiagnostics();
            const GraphExecutionDiagnostics graphErrors{&errors, +[](const void *scope) noexcept
            {
                return static_cast<const Platform::RhiErrorScope *>(scope)->IsClear();
            }};
            const auto preparationFailure = editor.BaseFontReady() ? AttemptStatus::Cancelled : AttemptStatus::Stopped;
            const auto uiStart = CpuClock::now();
            const auto *color = outputs.Color();
            const auto raster = mode == Editor::UiFrameMode::Normal && color && color->scene ?
                color->scene->renderLayout.outputExtent : ViewExtent{};
            Editor::SurfacePreviewInput surface{.raster = raster, .reason = previewReason,
                .issue = preview && raster.width != 0 ? previewFallback : Editor::SurfacePreviewIssue::Unavailable};
            if (surface.issue == Editor::SurfacePreviewIssue::None)
            {
                if (const auto &typed = preview->Typed())
                {
                    surface.typed = typed;
                    surface.raster = typed->output;
                }
                else if (const auto mip = preview->HierarchyMip())
                {
                    surface.level = Editor::SurfacePreviewLevel{*mip, preview->MipExtent()};
                }
                else if (preview->ReadsAmbientOcclusion())
                {
                    surface.level = Editor::SurfacePreviewLevel{0, preview->MipExtent(), true};
                }
            }
            auto ui = editor.PrepareUiFrame(presentation.target.extentPixels, slot.arena, outputs, mode, surface, omitGizmo);
            measurements.cpu.ui += SecondsSince(uiStart);
            if (const auto *error = std::get_if<Core::BoundedText>(&ui))
            {
                return Failed(host, messages, preparationFailure, "Frame.UiPrepare", error->View());
            }
            if (!errors.IsClear())
            {
                return Failed(host, messages, preparationFailure, "Frame.UiPrepare", "UI preparation failed");
            }
            auto *prepared = std::get_if<Editor::PreparedUiFrame>(&ui);
            const auto declareStart = CpuClock::now();
            const std::array selected{UsesMainScene(outputs, prepared, mode), offscreen != nullptr};
            const std::array skipAo{aoFallback[MainViewIndex] != AmbientOcclusionReason::None,
                                    aoFallback[OffscreenViewIndex] != AmbientOcclusionReason::None};
            const std::array skipContact{contactFallback[MainViewIndex] != AmbientOcclusionReason::None,
                                         contactFallback[OffscreenViewIndex] != AmbientOcclusionReason::None};
            const auto single = selected[MainViewIndex] ? MainViewIndex : OffscreenViewIndex;
            const bool solo = selected[MainViewIndex] != selected[OffscreenViewIndex];
            const bool soloAo = solo && !skipAo[single] &&
                slot.forward.PreparedAmbientOcclusion(single).settings.has_value();
            const std::array skipReflection{reflectionFallback[MainViewIndex] != AmbientOcclusionReason::None,
                                            reflectionFallback[OffscreenViewIndex] != AmbientOcclusionReason::None};
            const bool soloReflection = solo && !skipReflection[single] && slot.forward.RequestsReflectionCapture(single);
            const bool soloContact = solo && !skipContact[single] &&
                slot.forward.PreparedContactShadows(single).work.has_value();
            const auto *selectedPreview = surface.issue == Editor::SurfacePreviewIssue::None &&
                selected[MainViewIndex] && prepared->UsesSurfacePreview() ? preview : nullptr;
            hasPreview = selectedPreview != nullptr;
            const auto rejectStorage = [&](AttemptStatus status, std::string_view stage, std::string_view reason)
            {
                if (includeModel && !host.HasFatalGraphicsError())
                {
                    return dropModel(ViewSettingReason::ScenePreparationFailed, reason);
                }
                if (selectedPreview)
                {
                    return RebuildWithoutPreview(host, messages, Editor::SurfacePreviewIssue::Unavailable, reason);
                }
                if (soloReflection || soloContact || soloAo)
                {
                    messages.error = DescribeFrameFailure(host, stage, reason);
                    return RebuildWithoutScreenEffect(host, messages, single, AmbientOcclusionReason::GraphStorage,
                                                      soloContact, soloReflection);
                }
                const auto [main, peer] = selected;
                // CPU 图存储拒绝没有私有 Pass 归属. 拆图仍使用同一取得和两路已冻结的输入.
                if (!main && !peer)
                {
                    return Failed(host, messages, status, stage, reason);
                }
                auto result = Failed(host, messages, main && peer ? AttemptStatus::RebuildWithMainView :
                    AttemptStatus::GraphRejected, stage, reason);
                if (result.status != AttemptStatus::Stopped)
                {
                    result.sceneCapacityRejected = true;
                    result.viewportReason = ViewSettingReason::SceneOutputUnavailable;
                    if (main != peer)
                    {
                        result.rejectedView = main ? view.Id() : offscreen->request->view.Id();
                    }
                }
                return result;
            };
            const auto sceneBytes = selected[MainViewIndex] || selected[OffscreenViewIndex] || includeModel ?
                slot.forward.GraphStorageBytes(selected, selectedPreview, skipAo, skipContact, skipReflection,
                                               bloomFallback, includeModel) : 0;
            const auto overlayBytes = selected[MainViewIndex] && overlay ? slot.forward.SelectionGraphBytes() + 4096 : 0;
            auto *activePick = selected[MainViewIndex] ? pick : nullptr;
            // 落点只声明固定的坐标上传, 单点绘制与复制. 只有重画实体 ID 才另按 Draw 数预留.
            const auto pickBytes = !activePick ? 0 : activePick->request.placement ? 4096 :
                4096 + slot.forward.WorkCounts().draws * 256;
            if (!slot.graphArena.Reserve((prepared ? prepared->GraphStorageBytes() : 0) + 1024 +
                sceneBytes + overlayBytes + pickBytes))
            {
                statistics.RejectGraph(admissionStage, GraphAdmissionStatus::Capacity, "Cannot reserve graph storage");
                if (hasPreview)
                {
                    return RebuildWithoutPreview(host, messages, Editor::SurfacePreviewIssue::Unavailable,
                                                 "Cannot reserve graph storage", true);
                }
                if (activePick)
                {
                    return dropPick("Cannot reserve graph memory with viewport picking");
                }
                if (overlayBytes != 0)
                {
                    return dropOverlay("Cannot reserve graph memory with editor overlay");
                }
                // 扩容失败仍保有旧 arena, 此时尚无场景图借用.
                return rejectStorage(preparationFailure, "Frame.Prepare", "Cannot reserve graph storage");
            }
            RenderGraph graph(slot.graphArena, host.GetDevice());
            statistics.SetGraphGeneration(graph.Generation());
            admissionStage = GraphAdmissionStage::Declare;
            auto declaration = DeclareFrame(graph, presentation.target, outputs, prepared, slot, graphErrors,
                selected, selectedPreview, surface.issue, host, commands.GetDesc().uploadChunkSize,
                skipAo, skipContact, skipReflection, bloomFallback, includeModel, overlay, activePick);
            // 其它图消费者的准备也属于此边界, Fatal 不能被编译或安全图覆盖.
            if (const auto *error = std::get_if<GraphError>(&declaration))
            {
                statistics.RejectGraph(admissionStage, AdmissionStatus(error->code), error->description.View());
                if (hasPreview && error->code == GraphErrorCode::OutOfStorage)
                {
                    return RebuildWithoutPreview(host, messages, Editor::SurfacePreviewIssue::Unavailable,
                                                 error->description.View(), true);
                }
                if (includeModel && !host.HasFatalGraphicsError())
                {
                    return dropModel(ViewSettingReason::ScenePreparationFailed, error->description.View());
                }
                if (error->code == GraphErrorCode::OutOfStorage)
                {
                    if (overlayBytes != 0)
                    {
                        return dropOverlay(error->description.View());
                    }
                    return rejectStorage(AttemptStatus::GraphRejected, "Frame.Declare", error->description.View());
                }
                return RejectFrameGraph(host, messages, "Frame.Declare", *error);
            }
            const auto &declared = std::get<FrameDeclaration>(declaration);
            if (declared.scene && declared.scene->previewAttachmentFailure)
            {
                const auto reason = declared.scene->previewAttachmentFailure->View();
                statistics.RejectGraph(GraphAdmissionStage::Attachments, GraphAdmissionStatus::Capacity, reason);
                return RebuildWithoutPreview(host, messages, Editor::SurfacePreviewIssue::Unavailable, reason, true);
            }
            // 预览补画可能已占用共享图存储. 先只撤预览作同组对照, 对照也失败才按原消费者处置.
            // 拾取资格, 截图格式和端点申请等独立拒绝不在此重试, 仍由各自的请求入口结算.
            const auto rejectConsumer = [&](const GraphError &error, const auto &drop)
            {
                const auto reason = error.description.View();
                statistics.RejectGraph(admissionStage, AdmissionStatus(error.code), reason);
                if (hasPreview && error.code == GraphErrorCode::OutOfStorage)
                {
                    return RebuildWithoutPreview(host, messages, Editor::SurfacePreviewIssue::Unavailable,
                                                 reason, true);
                }
                return drop(reason);
            };
            if (declared.overlayFailure)
            {
                return rejectConsumer(*declared.overlayFailure, dropOverlay);
            }
            if (activePick && declared.scene && declared.scene->pickFailure)
            {
                return rejectConsumer(*declared.scene->pickFailure, dropPick);
            }
            if (declared.previewReason && declared.surfacePreviewIssue != Editor::SurfacePreviewIssue::Omitted)
            {
                statistics.RejectGraph(admissionStage, GraphAdmissionStatus::Rejected, declared.previewReason->View());
                return RebuildWithoutPreview(host, messages, declared.surfacePreviewIssue,
                                             declared.previewReason->View());
            }
            if (!errors.IsClear())
            {
                statistics.RejectGraph(admissionStage, GraphAdmissionStatus::Rejected, "Consumer preparation failed");
                return Failed(host, messages, AttemptStatus::GraphRejected, "Frame.Declare", "Consumer preparation failed");
            }
            // 普通 UI 即使只绘制占位也能提供窗口颜色. 安全 UI 只用于回退呈现, 没有截图生产者.
            if (screenshots && mode == Editor::UiFrameMode::Normal)
            {
                const auto *main = declared.scene && declared.scene->views[MainViewIndex] ?
                    &*declared.scene->views[MainViewIndex] : nullptr;
                const auto *output = outputs.Color();
                if (const auto error = screenshots->Declare(host, graph, {main, output ? output->generation : 0,
                        declared.windowUiComposed ? declared.color : TextureId{}, presentation}, screenshot))
                {
                    return rejectConsumer(*error, dropScreenshot);
                }
            }
            admissionStage = GraphAdmissionStage::Seal;
            if (auto error = graph.Seal())
            {
                statistics.RejectGraph(admissionStage, AdmissionStatus(error->code), error->description.View());
                if (screenshot.slot)
                {
                    return dropScreenshot(error->description.View(), AttemptStatus::CompareWithoutScreenshot);
                }
                return RejectFrameGraph(host, messages, "Frame.Seal", *error);
            }
            measurements.cpu.graphDeclare = SecondsSince(declareStart);
            const auto sceneCount = declared.scene ? std::ranges::count_if(declared.scene->views,
                [](const auto &source) { return source.has_value(); }) : 0;
            std::uint64_t shadowBytes = 0;
            bool coreGBuffer = false;
            bool depthHierarchy = false;
            bool ambientOcclusion = false;
            bool contactShadows = false;
            bool taa = false;
            bool depthOfField = false;
            bool selectionCoverage = false;
            if (declared.scene)
            {
                for (const auto &source : declared.scene->views)
                {
                    if (source)
                    {
                        shadowBytes += source->shadowBytes;
                        coreGBuffer |= source->coreGBuffer.has_value();
                        depthHierarchy |= source->depthHierarchy.has_value();
                        ambientOcclusion |= source->ambientOcclusion.has_value();
                        contactShadows |= source->contactShadows.IsValid();
                        taa |= source->taaPass.IsValid();
                        depthOfField |= source->depthOfFieldPass.IsValid();
                        selectionCoverage |= source->selectionCoverage.IsValid();
                    }
                }
            }
            admissionStage = GraphAdmissionStage::Compile;
            EditorGraphProfile profile(host, static_cast<std::size_t>(sceneCount), declared.diagnosticUpload.IsValid(),
                                        shadowBytes, coreGBuffer, depthHierarchy, ambientOcclusion, contactShadows, taa,
                                        depthOfField, includeModel, selectionCoverage);
            if (!errors.IsClear())
            {
                statistics.RejectGraph(admissionStage, GraphAdmissionStatus::Rejected, "Cannot prepare graph capabilities");
                return Failed(host, messages, preparationFailure, "Frame.Profile", "Cannot prepare graph capabilities");
            }
            struct AttachmentAdmission
            {
                const ForwardGraph *scene;
                BloomFallbacks fallback{};
                bool checkPreview{}, previewRejected{};
            } attachments{.scene = declared.scene ? &*declared.scene : nullptr,
                          .checkPreview = hasPreview && declared.surfacePreview.IsValid()};
            GraphLivePassCheck livePassCheck;
            if (declared.scene)
            {
                // 独立背景只有存活时才占附件. 先检查带预览的组合, 再按各路普通预算决定是否撤去 Bloom.
                livePassCheck = {&attachments, +[](void *context, std::span<const PlannedGraphPass> livePasses) noexcept
                {
                    auto &check = *static_cast<AttachmentAdmission *>(context);
                    if (check.checkPreview && check.scene->previewBackgroundFailure)
                    {
                        const auto pass = check.scene->views[MainViewIndex]->refractionBackground->basePass;
                        check.previewRejected = std::ranges::find(livePasses, pass, &PlannedGraphPass::id) != livePasses.end();
                        if (check.previewRejected)
                        {
                            return false;
                        }
                    }
                    bool admitted = true;
                    for (std::size_t index = 0; index < check.fallback.size(); ++index)
                    {
                        const auto &output = check.scene->views[index];
                        if (output && output->BloomExceedsAttachmentBudget(livePasses))
                        {
                            check.fallback[index] = BloomState::AttachmentCapacity;
                            admitted = false;
                        }
                    }
                    return admitted;
                }};
            }
            const auto compileStart = CpuClock::now();
            auto compiled = CompileRenderGraph(graph, profile.Options(), livePassCheck);
            measurements.cpu.graphCompile = SecondsSince(compileStart);
            if (const auto *error = std::get_if<GraphError>(&compiled))
            {
                if (attachments.previewRejected)
                {
                    const auto reason = declared.scene->previewBackgroundFailure->View();
                    statistics.RejectGraph(GraphAdmissionStage::Attachments, GraphAdmissionStatus::Capacity, reason);
                    return RebuildWithoutPreview(host, messages, Editor::SurfacePreviewIssue::Unavailable, reason, true);
                }
                const bool liveAttachments = error->code == GraphErrorCode::LivePassesRejected;
                statistics.RejectGraph(liveAttachments ? GraphAdmissionStage::Attachments : admissionStage,
                    AdmissionStatus(error->code), liveAttachments ?
                        "Live Bloom and refraction background exceed the view attachment byte budget" :
                        error->description.View());
                if (hasPreview && declared.surfacePreview.IsValid() && error->code != GraphErrorCode::LivePassesRejected)
                {
                    return RebuildWithoutPreview(host, messages, Editor::SurfacePreviewIssue::PoolCapacity,
                                                 error->description.View(), true);
                }
                if (screenshot.slot)
                {
                    return dropScreenshot(error->description.View(), AttemptStatus::CompareWithoutScreenshot);
                }
                if (activePick && error->code != GraphErrorCode::LivePassesRejected)
                {
                    return dropPick(error->description.View());
                }
                if (declared.editorOverlay.IsValid() &&
                    (error->code == GraphErrorCode::TransientBudgetExceeded || error->code == GraphErrorCode::OutOfStorage))
                {
                    return dropOverlay(error->description.View());
                }
                if (error->code == GraphErrorCode::LivePassesRejected)
                {
                    return {.status = AttemptStatus::RebuildWithoutBloom, .bloomFallback = attachments.fallback};
                }
                if (includeModel && !host.HasFatalGraphicsError())
                {
                    return dropModel(ViewSettingReason::ScenePreparationFailed, error->description.View());
                }
                return RejectGraphAdmission(host, measurements.statistics, declared, *error, GraphAdmissionStage::Compile, messages);
            }
            const auto &plan = *std::get<std::unique_ptr<const CompiledGraphPlan>>(compiled);
            // 此时可以发布编译规模. 中途取消仍保留这次计划, 原生创建数和提交资格在各自发生时补入.
            const auto imports = [](const auto &resources)
            {
                return static_cast<std::size_t>(std::ranges::count_if(resources,
                    [](const auto &resource) { return resource.importState.has_value(); }));
            };
            measurements.statistics.PublishGraph({.generation = plan.graphGeneration, .plannedBytes = plan.transientBytes,
                .declared = graph.Passes().size(), .live = plan.passes.size(),
                .imports = imports(plan.textures) + imports(plan.buffers), .exports = plan.exports.size(),
                // 主路使用旧色时, 显式离屏出口仍可保住场景生产者. 只有纯 UI 图标为安全图.
                .slots = plan.transientSlots.size(), .safeUi = mode == Editor::UiFrameMode::SafeUi && !declared.scene,
                .safeComposition = mode == Editor::UiFrameMode::SafeUi});
            // 显式记录拒绝发生前的生产者. 失败前缀, 安全重组或不同的预览不能确认原图.
            Editor::UploadTarget target;
            if (prepared && prepared->UsesViewOutput())
            {
                target.image = outputs.IsRetained() ? Editor::FrameImage::Retained :
                    selected[MainViewIndex] ? Editor::FrameImage::Current : Editor::FrameImage::TestPattern;
            }
            else if (measurements.viewportRequested)
            {
                target.image = Editor::FrameImage::Placeholder;
            }
            if (selected[OffscreenViewIndex])
            {
                target.offscreen = SubjectOf(editor.ActiveScene(), offscreen->request->view);
            }
            if (declared.surfacePreview.IsValid())
            {
                target.preview = selectedPreview->Request();
            }
            statistics.SetUploadTarget(target);
            admissionStage = GraphAdmissionStage::Upload;
            auto measured = CollectGraphUploads(plan, declared.uploads);
            if (const auto *error = std::get_if<GraphError>(&measured))
            {
                statistics.RejectGraph(admissionStage, AdmissionStatus(error->code), error->description.View());
                return RejectFrameGraph(host, messages, "Frame.UploadPlan", *error);
            }
            const auto &budget = std::get<GraphUploadBudget>(measured);
            const auto chunkSize = commands.GetDesc().uploadChunkSize;
            const auto admission = host.CheckUploadCapacity(chunkSize, budget.textures, budget.buffers,
                                                            budget.texels, budget.aligned);
            if (!errors.IsClear())
            {
                statistics.RejectGraph(admissionStage, GraphAdmissionStatus::Rejected, "Upload admission failed");
                return Failed(host, messages, preparationFailure, "Frame.UploadAdmission", "Upload admission failed");
            }
            // 先顺延存活的资产预览像素写入. 重建后仍按完整 UI 几何和其余工作核算, 不在此处估减字节.
            // 此时尚未录制, 仅等待和超额可重试. 无效状态或设备错误沿原路径报告.
            const bool canReduceUploads = admission == Platform::UploadAdmission::Pending ||
                admission == Platform::UploadAdmission::ExceedsLimit;
            if (canReduceUploads && prepared && prepared->DeferAssetPreviewUploads(plan))
            {
                return {AttemptStatus::RebuildWithoutAssetUploads};
            }
            switch (admission)
            {
            case Platform::UploadAdmission::Pending:
                statistics.RejectGraph(admissionStage, GraphAdmissionStatus::Waiting,
                                       "Graphics upload capacity is held by unfinished work");
                break;
            case Platform::UploadAdmission::ExceedsLimit:
                statistics.RejectGraph(admissionStage, GraphAdmissionStatus::Capacity,
                                       "Candidate uploads exceed the Graphics list limit");
                break;
            case Platform::UploadAdmission::InvalidState:
                statistics.RejectGraph(admissionStage, GraphAdmissionStatus::Rejected, "Invalid Graphics upload state");
                break;
            case Platform::UploadAdmission::Ready: break;
            }
            if (canReduceUploads)
            {
                // 保存本次拒绝时的池状态. 后续候选的图规模或成功票据都不能说明此前的容量.
                statistics.CaptureUploadBudget(host.ReadUploadStorage(), chunkSize);
            }
            if (hasPreview && declared.surfacePreview.IsValid() && canReduceUploads)
            {
                constexpr auto issue = Editor::SurfacePreviewIssue::UploadCapacity;
                return RebuildWithoutPreview(host, messages, issue, Editor::SurfacePreviewCapacityMessage(issue), true);
            }
            if (activePick && canReduceUploads)
            {
                const auto ordinary = CollectGraphUploads(plan, declared.uploads, GraphUploadSource::ViewportPick);
                if (const auto *withoutPick = std::get_if<GraphUploadBudget>(&ordinary);
                    withoutPick && host.CheckUploadCapacity(chunkSize, withoutPick->textures, withoutPick->buffers,
                                                               withoutPick->texels, withoutPick->aligned) ==
                        Platform::UploadAdmission::Ready)
                {
                    return dropPick("Viewport pick uploads exceed the Graphics list admission");
                }
            }
            EditorFallback liveEditorWork;
            if (canReduceUploads)
            {
                // 合成占用独立写入. 手柄共用 UI 的顶点和索引写入, 分别试算这两笔缩小后的原生容量.
                liveEditorWork.overlay = declared.editorOverlay.IsValid();
                liveEditorWork.gizmo = std::ranges::any_of(declared.uploads, [&](const GraphUpload &upload)
                {
                    return upload.gizmoBytes != 0 && IsLivePass(plan, upload.pass);
                });
                const auto fallback = EditorUploadFallback(host, chunkSize, plan, declared.uploads, liveEditorWork);
                if (!errors.IsClear())
                {
                    return Failed(host, messages, preparationFailure, "Frame.UploadAdmission", "Upload admission failed");
                }
                if (fallback.Any())
                {
                    return dropEditorUploads(fallback);
                }
            }
            if (includeModel && admission != Platform::UploadAdmission::Ready)
            {
                const bool waiting = admission == Platform::UploadAdmission::Pending;
                return dropModel(waiting ? ViewSettingReason::UploadPending : ViewSettingReason::SceneUploadLimit,
                    waiting ? "Candidate upload capacity is occupied by unfinished work" :
                              "The candidate and the current frame exceed the Graphics upload limit");
            }
            if (declared.scene && canReduceUploads)
            {
                const auto fallback = BloomUploadFallbacks(host, chunkSize, plan, *declared.scene, declared.uploads, admission);
                if (!errors.IsClear())
                {
                    return Failed(host, messages, preparationFailure, "Frame.UploadAdmission", "Upload admission failed");
                }
                if (std::ranges::any_of(fallback, [](const auto &state) { return state.has_value(); }))
                {
                    return {.status = AttemptStatus::RebuildWithoutBloom, .bloomFallback = fallback};
                }
            }
            if (liveEditorWork.Any())
            {
                // 预览对照仍未通过时, 再按原顺序让出剩余编辑成本, 检查两路场景可以保留的组合.
                return dropEditorUploads(liveEditorWork);
            }
            const bool liveSceneUpload = declared.scene && std::ranges::any_of(declared.uploads,
                [&](const auto &upload)
                {
                    return upload.source != GraphUploadSource::Other && upload.source != GraphUploadSource::EditorOverlay &&
                        upload.source != GraphUploadSource::ViewportPick &&
                        IsLivePass(plan, upload.pass);
                });
            if ((admission == Platform::UploadAdmission::Pending || admission == Platform::UploadAdmission::ExceedsLimit) &&
                (liveSceneUpload || IsLivePass(plan, declared.diagnosticUpload)))
            {
                if (soloReflection || soloContact || soloAo)
                {
                    const auto reason = admission == Platform::UploadAdmission::Pending ?
                        AmbientOcclusionReason::UploadPending : AmbientOcclusionReason::UploadCapacity;
                    return RebuildWithoutScreenEffect(host, messages, single, reason, soloContact, soloReflection);
                }
                // 合图失败后保留两路准备值. 单路图用写入的真实存活顺序重新计算共享资源和 UI 的额度.
                const bool waiting = admission == Platform::UploadAdmission::Pending;
                const auto reason = waiting ? ViewSettingReason::UploadPending :
                    declared.scene ? ViewSettingReason::SceneUploadLimit : ViewSettingReason::DiagnosticBudget;
                AttemptResult result{
                    .status = sceneCount == ForwardViewCount ? AttemptStatus::RebuildWithMainView :
                                                               AttemptStatus::RebuildWithoutViewport,
                    .viewportReason = reason,
                    .sceneCapacityRejected = liveSceneUpload,
                    .hardRejection = !waiting};
                if (!waiting)
                {
                    messages.error.emplace("Viewport and UI uploads exceed the Graphics list limit");
                }
                if (liveSceneUpload && sceneCount == 1)
                {
                    result.rejectedView = declared.scene->views[selected[MainViewIndex] ? MainViewIndex :
                                                                  OffscreenViewIndex]->source.view;
                }
                return result;
            }
            if (admission == Platform::UploadAdmission::Pending)
            {
                return {AttemptStatus::UploadPending};
            }
            if (admission != Platform::UploadAdmission::Ready)
            {
                return Failed(host, messages, preparationFailure, "Frame.UploadAdmission", "UI upload capacity rejected");
            }
            admissionStage = GraphAdmissionStage::Pool;
            auto reservation = graphPool.Admit(plan);
            if (const auto *error = std::get_if<GraphError>(&reservation))
            {
                statistics.RejectGraph(admissionStage, AdmissionStatus(error->code), error->description.View());
                if (hasPreview && declared.surfacePreview.IsValid())
                {
                    return RebuildWithoutPreview(host, messages, Editor::SurfacePreviewIssue::PoolCapacity,
                                                 error->description.View(), true);
                }
                if (screenshot.slot)
                {
                    return dropScreenshot(error->description.View(), AttemptStatus::CompareWithoutScreenshot);
                }
                if (activePick)
                {
                    return dropPick(error->description.View());
                }
                if (declared.editorOverlay.IsValid() && (error->code == GraphErrorCode::PoolBudgetExceeded ||
                    error->code == GraphErrorCode::PoolInFlight || error->code == GraphErrorCode::PoolRetained ||
                    error->code == GraphErrorCode::PoolRecording))
                {
                    return dropOverlay(error->description.View());
                }
                if (includeModel && !host.HasFatalGraphicsError())
                {
                    const bool waiting = error->code == GraphErrorCode::PoolInFlight || error->code == GraphErrorCode::PoolRecording;
                    return dropModel(waiting ? ViewSettingReason::SceneResidencyPending :
                                              ViewSettingReason::ScenePreparationFailed, error->description.View());
                }
                return RejectGraphAdmission(host, measurements.statistics, declared, *error, GraphAdmissionStage::Pool, messages);
            }
            // 只在本次图准入后封存回执. 两路可能有不同的旁路结果, 按工作集下标取得各自的原因.
            // 即使所有屏幕效果都被撤去, 工作色仍可能带有雾或镜头的拒绝正文. 正常提交后才对外可见.
            const auto sealEffects = [&](std::size_t index, View &owner, PreparedViewOutput &candidate)
            {
                const auto &output = *declared.scene->views[index];
                const auto ao = skipAo[index] ? AmbientOcclusionReceipt{{}, {}, aoFallback[index]} :
                    slot.forward.PreparedAmbientOcclusion(index);
                const auto contact = skipContact[index] ? ContactShadowReceipt{{}, ContactCapacityReason(contactFallback[index])} :
                    slot.forward.PreparedContactShadows(index);
                auto reflection = output.reflections;
                if (skipReflection[index])
                {
                    reflection.capacity = reflectionFallback[index];
                }
                if (output.ambientOcclusion || output.contactShadows.IsValid() || output.reflectionMips.IsValid())
                {
                    const auto production = slot.forward.Production(index, bool(output.ambientOcclusion),
                                                                     output.contactShadows.IsValid(), output.reflectionMips.IsValid());
                    owner.SetPreparedScreenEffects(candidate, ao, contact, &production, reflection,
                                                   output.source.shaderFailures);
                }
                else
                {
                    owner.SetPreparedScreenEffects(candidate, ao, contact, nullptr, reflection,
                                                   output.source.shaderFailures);
                }
            };
            if (selected[MainViewIndex])
            {
                sealEffects(MainViewIndex, view, outputs);
            }
            if (selected[OffscreenViewIndex])
            {
                sealEffects(OffscreenViewIndex, offscreen->request->view, offscreen->outputs);
            }
            auto result = ExecuteFrame(host, editor, view, presentation, slot, commands, diagnostics, graph, plan,
                declared, outputs, prepared, mode, errors, graphErrors, opened, measurements, offscreen,
                *std::get<std::unique_ptr<GraphPoolReservation>>(reservation), messages, screenshot);
            result.graphAdmitted = true;
            return result;
        }
        catch (const std::bad_alloc &)
        {
            if (!opened)
            {
                statistics.RejectGraph(admissionStage, GraphAdmissionStatus::Capacity, "Candidate graph allocation failed");
                if (hasPreview)
                {
                    return RebuildWithoutPreview(host, messages, Editor::SurfacePreviewIssue::Unavailable,
                                                 "Candidate graph allocation failed", true);
                }
            }
            if (screenshot.slot && !opened)
            {
                return dropScreenshot("Candidate graph allocation failed", AttemptStatus::CompareWithoutScreenshot);
            }
            if (includeModel && !opened && !host.HasFatalGraphicsError())
            {
                return dropModel(ViewSettingReason::ScenePreparationFailed, "Candidate graph allocation failed");
            }
            // 异常展开已结束 CPU 借用. Open 后可能有即时前缀, 必须交受控退出而不能退还为无工作取得.
            return Failed(host, messages, opened ? AttemptStatus::Stopped : AttemptStatus::GraphRejected,
                          "Frame.Storage", "Candidate storage allocation failed");
        }
        catch (const std::length_error &)
        {
            if (!opened)
            {
                statistics.RejectGraph(admissionStage, GraphAdmissionStatus::Capacity,
                                       "Candidate graph storage size is not representable");
                if (hasPreview)
                {
                    return RebuildWithoutPreview(host, messages, Editor::SurfacePreviewIssue::Unavailable,
                                                 "Candidate graph storage size is not representable", true);
                }
            }
            if (screenshot.slot && !opened)
            {
                return dropScreenshot("Candidate graph storage size is not representable",
                                      AttemptStatus::CompareWithoutScreenshot);
            }
            return Failed(host, messages, opened ? AttemptStatus::Stopped : AttemptStatus::GraphRejected,
                          "Frame.Storage", "Candidate storage size is not representable");
        }
    }

    /// @brief 有源几何的场景始终可输出已清除附件. 仅天空的物理 View 也有实际生产者.
    static bool HasSceneOutput(const PreparedView &prepared) noexcept
    {
        const bool sky = prepared.preview == PreviewMode::PhysicalLighting && prepared.scene.environment &&
            prepared.scene.environment->settings.sky;
        return prepared.reason == ViewSettingReason::None && prepared.camera && (prepared.scene.hasGeometry || sky);
    }

    void AdvanceFrameShaders(Platform::DeviceHost &host, ForwardRenderer &forward, FrameStatistics &statistics,
        Shader::SourceReload *reload, std::optional<Shader::Failure> startupFailure, bool hasFramePlan) noexcept
    {
        auto result = reload ? reload->Poll() : std::nullopt;
        if (startupFailure)
        {
            assert(!reload);
            result.emplace(Shader::ReloadResult{.failure = std::move(startupFailure)});
        }
        const auto errors = host.BeginFrameGraphicsDiagnostics();
        forward.AdvanceShaderPreparation(reload ? reload->Requested() : 0, std::move(result));
        if (!errors.IsClear())
        {
            if (const auto error = host.FirstGraphicsError())
            {
                forward.RecordShaderDiagnostic(*error);
            }
        }
        if (hasFramePlan && !host.HasFatalGraphicsError() && forward.ShaderCandidateReady())
        {
            // 原生 link 期间仍可保存. 在提交前以零超时读已到达的通知, 之后只切换拥有关系.
            result = reload ? reload->Poll() : std::nullopt;
            forward.PublishShaderPreparation(reload ? reload->Requested() : 0, std::move(result));
        }
        statistics.PublishShaders(forward.ShaderStatistics(), reload ? reload->Statistics() : Shader::ReloadStatistics{});
    }

    /// @brief 将本路准备阶段的原生错误转为明确的 View 结果, 保留已有的具体失败.
    static std::optional<ForwardFailure> PrepareForwardView(Platform::DeviceHost &host, const auto &prepare)
    {
        const auto errors = host.BeginFrameGraphicsDiagnostics();
        auto failure = prepare();
        if (!errors.IsClear() && (!failure || failure->reason == ViewSettingReason::EnvironmentPending ||
                                  failure->reason == ViewSettingReason::ShaderPending))
        {
            return ForwardFailure{ViewSettingReason::ScenePreparationFailed,
                                  Core::BoundedText("Forward resource preparation failed")};
        }
        return failure;
    }

    /// @brief 当轮共用工作优先按有效策略取得资源, 同时收集当前请求的表面及颜色需求.
    static std::optional<ForwardFailure> PlanOpaqueView(Platform::DeviceHost &host, ForwardRenderer &forward,
        ForwardFrame &frame, View &owner, PreparedView &prepared, std::size_t index)
    {
        const auto scene = prepared.scene.scene;
        const auto settings = owner.OpaqueSettings(scene);
        const bool lit = IsLitPreview(prepared.preview) && !prepared.previewShadow;
        prepared.opaquePath = settings.requested;
        std::optional<OpaquePath> candidate;
        if (lit && settings.effective && *settings.effective != settings.requested)
        {
            prepared.opaquePath = *settings.effective;
            candidate = settings.requested;
        }
        auto failure = PrepareForwardView(host, [&] {
            return forward.PlanView(frame, prepared, prepared.preview, {}, index, candidate,
                                    settings.effective.has_value());
        });
        if (lit && failure)
        {
            owner.ReportOpaquePreparation(scene, prepared.documentRevision, failure->reason, &failure->description);
        }
        return failure;
    }

    /// @brief 可选资源与选定计划的收尾各有原生错误边界. Fatal 从任何阶段都交给宿主退出.
    static std::optional<ForwardFailure> FinishOpaqueView(Platform::DeviceHost &host, ForwardRenderer &forward,
        ForwardFrame &frame, View &owner, PreparedView &prepared, std::size_t index, const GraphBufferSupport &buffers)
    {
        const auto scene = prepared.scene.scene;
        const auto effective = owner.OpaqueSettings(scene).effective;
        const auto selectionErrors = host.BeginFrameGraphicsDiagnostics();
        auto failure = forward.SelectOpaquePath(frame, prepared, owner, index, buffers);
        const bool selectedRequest = prepared.opaquePath == owner.RequestedOpaquePath();
        const bool fatal = host.HasFatalGraphicsError();
        if (fatal || !selectionErrors.IsClear())
        {
            const auto native = host.FirstGraphicsError();
            if (fatal || selectedRequest)
            {
                if (!failure)
                {
                    failure = ForwardFailure{ViewSettingReason::ScenePreparationFailed,
                        native.value_or(Core::BoundedText("Opaque path preparation failed"))};
                }
            }
            else
            {
                // 可选资源已回滚. 复制本路候选的首因, 再为有效方案单独捕获收尾诊断.
                const auto status = owner.OpaqueSettings(scene);
                auto detail = status.detail ? *status.detail : Core::BoundedText("Opaque candidate preparation failed");
                if (native && detail.View() != native->View())
                {
                    detail.Append(" | RHI: ");
                    detail.Append(native->View());
                }
                owner.ReportOpaquePreparation(scene, prepared.documentRevision, status.reason, &detail);
            }
        }
        if (failure)
        {
            forward.CancelPlannedView(frame, index);
        }
        else
        {
            failure = PrepareForwardView(host, [&] { return forward.FinishView(frame, prepared, index, buffers); });
        }
        if (selectedRequest && IsLitPreview(prepared.preview) && !prepared.previewShadow)
        {
            if (failure)
            {
                owner.ReportOpaquePreparation(scene, prepared.documentRevision, failure->reason, &failure->description);
            }
            else if (effective != prepared.opaquePath)
            {
                owner.ReportOpaquePreparation(scene, prepared.documentRevision, ViewSettingReason::SubmissionPending);
            }
        }
        return failure;
    }

    /// @brief 消费冻结的附加 View 工作集. 重试沿用原相机, 可见集及布局, 成功规划后由 FinishOffscreen 接续.
    static void PlanOffscreenDraws(Platform::DeviceHost &host, ForwardRenderer &forward, FrameSlot &slot,
                                   OffscreenCandidate &candidate)
    {
        auto &request = *candidate.request;
        const auto failure = PlanOpaqueView(host, forward, slot.forward, request.view, candidate.prepared,
                                            OffscreenViewIndex);
        candidate.error.reset();
        candidate.planned = !failure;
        if (failure)
        {
            request.reason = failure->reason;
            candidate.outputs = request.view.Unavailable(request.reason);
            if (request.reason != ViewSettingReason::EnvironmentPending)
            {
                candidate.error = DescribeFrameFailure(host, "Frame.OffscreenPlan", failure->description.View());
            }
        }
    }

    /// @brief 附加 View 在主 View 后独立校验和规划, 局部失败只对对应请求报告结果.
    static OffscreenCandidate PlanOffscreen(Platform::DeviceHost &host, ForwardRenderer &forward,
        FrameSlot &slot, SceneFramePreparation &scene, const View &main,
        std::span<OffscreenViewRequest> requests, const ShadowPlanningLimits &shadowLimits)
    {
        OffscreenCandidate candidate;
        if (requests.size() != 1)
        {
            for (auto &request : requests)
            {
                request.reason = ViewSettingReason::ViewCapacityLimit;
            }
            return candidate;
        }
        auto &request = requests.front();
        auto &view = request.view;
        if (view.Id() == main.Id() || (request.layout && request.layout->view != view.Id()))
        {
            // 外来布局或重复主 View 没有结算该 View 缓存的资格.
            request.reason = ViewSettingReason::InvalidViewRequest;
            return candidate;
        }
        // 已确认这一路的 View 身份. 即使其布局过期, Runtime 也可发布归属于它的拒绝摘要.
        candidate.request = &request;
        view.BeginScenePreparation(scene.Source().Id());
        std::optional<ForwardFailure> ordinaryAttachmentFailure;
        if (request.layout)
        {
            const auto &layout = *request.layout;
            auto layoutReason = ViewSettingReason::InvalidViewRequest;
            if (layout.requestRevision == view.Settings().requestRevision)
            {
                // 同一相机在同尺寸画布上的有效矩形相同. 用尺寸先核对必需附件, 再核对普通预览的 AA.
                const bool resample = layout.renderExtent != layout.outputExtent;
                const auto display = ResolveDisplaySettings(view.Preview(), view.DocumentRequests().antiAliasing);
                const bool diagnosticCanAvoidAa = !std::holds_alternative<std::monostate>(
                    view.RequestedShadowDiagnostic()) &&
                    display.antiAliasing != AntiAliasing::None;
                const auto requiredDisplay = diagnosticCanAvoidAa ? DisplaySettings{} : display;
                const auto failure = forward.CheckAttachments(layout.renderExtent, layout.outputExtent,
                                                              requiredDisplay, resample);
                layoutReason = failure ? failure->reason : ViewSettingReason::None;
                if (failure)
                {
                    candidate.error = failure->description;
                }
                else if (diagnosticCanAvoidAa)
                {
                    // 线性路径已通过预检. 普通路径若超限, 先确认所选阴影组可供诊断消费.
                    ordinaryAttachmentFailure = forward.CheckAttachments(layout.renderExtent, layout.outputExtent,
                                                                         display, resample);
                }
            }
            if (layoutReason != ViewSettingReason::None)
            {
                request.reason = layoutReason;
                candidate.outputs = view.Unavailable(request.reason);
                if (layoutReason != ViewSettingReason::InvalidViewRequest && IsLitPreview(view.Preview()))
                {
                    view.ReportOpaquePreparation(scene.Source().Id(), view.DocumentRevision(), layoutReason,
                        candidate.error ? &*candidate.error : nullptr);
                }
                candidate.prepared.view = view.Id();
                candidate.prepared.requestRevision = layout.requestRevision;
                candidate.prepared.documentRevision = view.DocumentRevision();
                candidate.prepared.reason = layoutReason;
                candidate.prepared.shadowStatistics = slot.offscreenView.UnavailableShadows(scene.Source(), view,
                                                                                              shadowLimits);
                return candidate;
            }
        }
        const auto begin = CpuClock::now();
        candidate.prepared = slot.offscreenView.Prepare(scene, view, request.layout, {}, ViewportUse::DisplayOutput,
                                                        shadowLimits, ordinaryAttachmentFailure.has_value());
        candidate.prepareSeconds = SecondsSince(begin);
        if (!HasSceneOutput(candidate.prepared))
        {
            request.reason = candidate.prepared.reason != ViewSettingReason::None ?
                candidate.prepared.reason : ViewSettingReason::SceneOutputUnavailable;
            candidate.outputs = view.Unavailable(request.reason);
            candidate.error = ordinaryAttachmentFailure && request.reason == ordinaryAttachmentFailure->reason ?
                std::optional{ordinaryAttachmentFailure->description} : candidate.prepared.failure;
            if (IsLitPreview(candidate.prepared.preview) && !candidate.prepared.previewShadow)
            {
                view.ReportOpaquePreparation(scene.Source().Id(), candidate.prepared.documentRevision, request.reason,
                    candidate.error ? &*candidate.error : nullptr);
            }
            return candidate;
        }

        PlanOffscreenDraws(host, forward, slot, candidate);
        return candidate;
    }

    /// @brief 取走附加路当前待收尾的计划. 提前收尾成功后, 主路收尾后的再次调用会直接返回.
    /// 容量失败时在 request 和 outputs 留下结果. 同帧重新规划成功才会产生下一次收尾.
    static void FinishOffscreen(Platform::DeviceHost &host, ForwardRenderer &forward, FrameSlot &slot,
                                OffscreenCandidate &candidate, const GraphBufferSupport &buffers)
    {
        if (!std::exchange(candidate.planned, false))
        {
            return;
        }
        auto &request = *candidate.request;
        auto &view = request.view;
        auto &prepared = candidate.prepared;
        const auto failure = FinishOpaqueView(host, forward, slot.forward, view, prepared, OffscreenViewIndex, buffers);
        if (failure)
        {
            request.reason = failure->reason;
            candidate.outputs = view.Unavailable(request.reason);
            if (request.reason != ViewSettingReason::EnvironmentPending &&
                request.reason != ViewSettingReason::ShaderPending)
            {
                candidate.error = DescribeFrameFailure(host, "Frame.OffscreenPrepare", failure->description.View());
            }
            return;
        }
        const auto production = slot.forward.Production(OffscreenViewIndex);
        auto output = view.PreparePreview(prepared, slot.forward.Degradation(OffscreenViewIndex),
            slot.forward.Environment(OffscreenViewIndex), slot.forward.ShaderGeneration(),
            slot.forward.PreparedShadowDepth(OffscreenViewIndex), production,
            slot.forward.LayerDraws(OffscreenViewIndex), slot.forward.PreparedShadows(OffscreenViewIndex));
        if (const auto *error = std::get_if<Core::BoundedText>(&output))
        {
            request.reason = ViewSettingReason::ScenePreparationFailed;
            candidate.outputs = view.Unavailable(request.reason);
            candidate.error = *error;
            return;
        }
        candidate.outputs = std::get<PreparedViewOutput>(std::move(output));
        request.reason = ViewSettingReason::SubmissionPending;
    }

    // 预览遇到共享容量拒绝时, 每个组合先用相同的两路输入及其他消费者做一次无预览对照.
    // 容量拒绝可改用单路场景图. 主路无新颜色时用占位或在 SafeUi 合成旧色, 按存活的场景出口上传.
    // 可恢复分支在此消费取得或沿已提交前缀返回; Stopped 将尚未收拢的 owner 留给主循环退出.
    std::variant<FrameStatus, Core::BoundedText> RenderFrame(
        Platform::DeviceHost &host, Editor::EditorSession &editor, View &view, ForwardRenderer &forward,
        const Editor::EditorFrame &editorFrame, const Platform::PresentationFrame &presentation, FrameSlot &slot,
        std::size_t remainingDiagnosticBytes, RHI::CommandList &commands, Core::Diagnostics &diagnostics,
        FrameStatistics &statistics, GraphResourcePool &graphPool, double editorSeconds,
        std::span<OffscreenViewRequest> offscreenRequests, Shader::SourceReload *reload,
        std::optional<Shader::Failure> startupShaderFailure, PickReadbacks *picks, ScreenshotReadbacks *screenshots,
        Benchmark *benchmark)
    {
        const auto *document = editor.ActiveScene();
        statistics.BeginGraphFrame(SubjectOf(document, view));
        // 即使候选在准备前终止, 复用的请求也不能带回上一帧的接受票据.
        for (auto &request : offscreenRequests)
        {
            request.submission = 0;
            request.reason = ViewSettingReason::ScenePreparationFailed;
        }
        std::optional<Core::BoundedText> primary;
        std::optional<Core::BoundedText> additional;
        using FailureSource = Editor::FrameFailureSource;
        auto recoverySource = FailureSource::Window;
        // 首个错误单独持有, 后续原因按出现顺序纳入一个有界摘要. 日志各记一条.
        const auto remember = [&](const std::optional<Core::BoundedText> &error,
                                  FailureSource source = FailureSource::Window)
        {
            if (error)
            {
                // 同轮还有真实主图错误时, 即使首因属于 UI, 也必须等待匹配画面.
                if (source == FailureSource::Viewport)
                {
                    recoverySource = source;
                }
                if (additional)
                {
                    additional->Append("\n");
                    additional->Append(error->View());
                }
                else
                {
                    (primary ? additional : primary) = *error;
                }
                static_cast<void>(diagnostics.Write(Core::Severity::Error, error->View()));
            }
        };
        // 只有通过身份校验的独立出口才能报告目标. 其拒因仍写日志, 不并入窗口首错或附因.
        const OffscreenViewRequest *peer = nullptr;
        std::optional<Core::BoundedText> peerFailure;
        const auto rememberPeer = [&](const std::optional<Core::BoundedText> &error)
        {
            if (error)
            {
                if (!peerFailure)
                {
                    peerFailure = error;
                }
                static_cast<void>(diagnostics.Write(Core::Severity::Error, error->View()));
            }
        };
        const auto report = [&](Editor::FrameRecovery recovery, Editor::FrameDisplay display)
        {
            editor.ReportOffscreenOutcome(view, peer && peer->layout ? &*peer->layout : nullptr,
                peer ? peer->submission : 0, peerFailure);
            statistics.FinishDiagnostics(recovery, display, primary, additional);
            editor.ReportFrameOutcome(view, recovery, display, primary, additional, recoverySource);
        };
        // 有些准备阶段只通过宿主回调报告错误. 没有已保存的主因时, 在关闭重开捕获前取走当前正文.
        // 此处撤销交互映射, 已经接受的 View 颜色和在途包仍归各自的持有者.
        const auto stop = [&]() -> std::variant<FrameStatus, Core::BoundedText>
        {
            if (!primary)
            {
                remember(host.FirstGraphicsError());
            }
            editor.SetAcceptedViewport(nullptr, view);
            report(Editor::FrameRecovery::Stopped, {});
            if (!primary && peerFailure)
            {
                return *peerFailure;
            }
            return primary.value_or(Core::BoundedText("Graphics work requires controlled shutdown"));
        };
        if (host.HasFatalGraphicsError())
        {
            return stop();
        }
        // 本轮事务已提交且同槽已 Ready. 在图尝试外准备, 安全 UI 和上传重试不再读取 Scene.
        const auto sceneStart = CpuClock::now();
        slot.forward.Reset();
        forward.BeginShaderRequests();
        const auto *scene = editor.ActiveScene();
        assert(scene);
        // 主 View 从这里开始记录本轮的普通受光状态. 附加 View 在 PlanOffscreen 确认请求归属后单独开始.
        view.BeginScenePreparation(scene->Id());
        const auto sceneCameraRevision = scene->Versions().camera;
        const auto &environment = scene->Environment();
        forward.BeginEnvironmentRequests(environment ? environment->source : nullptr);
        // 同帧各路共用 D32 数组的设备上限, 预算与层地址则按各自的 View 计算.
        ShadowPlanningLimits shadowLimits;
        static_cast<void>(host.QueryDepthArrayLimits(ShadowDepthFormat, shadowLimits.maxEdge, shadowLimits.maxLayers));
        SceneFramePreparation shared(slot.sceneFrame, *scene);
        const auto prepareStart = CpuClock::now();
        auto prepared = slot.mainView.Prepare(shared, view, editorFrame.viewport, {}, ViewportUse::EditorViewport,
                                              shadowLimits);
        const auto mainPrepareSeconds = SecondsSince(prepareStart);
        editor.SetPreparedViewport(&prepared);
        // 局部 View 失败仍进入诊断占位和基础 UI, 这里记录原因而不撤销其它可用 UI.
        remember(prepared.failure, FailureSource::Viewport);
        std::variant<PreparedViewOutput, Core::BoundedText> candidate;
        const bool physical = prepared.preview == PreviewMode::PhysicalLighting;
        const bool hasScene = HasSceneOutput(prepared);
        const auto active = view.OpaqueSettings(scene->Id()).effective;
        const bool changingPath = active && *active != prepared.opaquePath;
        // 路径切换及现有可恢复配置失败时, 可读旧色仍能由安全 UI 显示.
        const bool retainOnFailure = physical || (hasScene &&
            (changingPath || UsesFroxelCandidates(prepared.opaquePath) ||
             !std::holds_alternative<std::monostate>(prepared.shadowDiagnostic) ||
             (prepared.preview == PreviewMode::DirectLighting && prepared.shadowStatistics.enabled) ||
             prepared.layouts.render != prepared.layouts.display));
        auto mode = Editor::UiFrameMode::Normal;
        const auto rejectWindowOnSafeUi = [&](const Core::BoundedText *hardFailure) noexcept
        {
            if (screenshots && mode == Editor::UiFrameMode::SafeUi && hardFailure)
            {
                Core::BoundedText reason("FrameOutput requires normal UI. Safe UI fallback. ");
                reason.Append(hardFailure->View());
                screenshots->RejectQueued(ScreenshotTarget::Window, reason.View());
            }
        };
        const auto viewportFallback = [&](ViewSettingReason reason, bool canRetain)
        {
            auto output = view.Unavailable(reason);
            if (canRetain)
            {
                auto retained = view.LastAcceptedOutput(reason);
                if (retained.Color())
                {
                    mode = Editor::UiFrameMode::SafeUi;
                    return retained;
                }
            }
            return output;
        };
        // 先封存两路的实际计划. 能消费场景的主路才登记驻留和上传, 离屏继续独立声明自己的需求.
        const bool mainRequested = hasScene && editor.HasViewportSample(presentation.target.extentPixels);
        if (screenshots && editorFrame.viewport && !mainRequested && prepared.reason != ViewSettingReason::LayoutPending)
        {
            // 已有当前准备结果时可断定测试图或占位. 帧槽, Shader 和环境准备的等待仍由后继图推进.
            const auto reason = prepared.failure ? prepared.failure->View() :
                prepared.reason != ViewSettingReason::None ? "The main viewport cannot prepare a lighting source" :
                hasScene ? "The main viewport has no visible lighting image" :
                           "The current scene has no renderable geometry or enabled sky";
            screenshots->RejectQueued(ScreenshotTarget::MainView, reason);
        }
        const auto previewMode = editorFrame.surfacePreview;
        // 天空面和级联都是正方形, 可先用单位正方形判断裁剪. 真实像素尺寸由选路后的源给出.
        const auto previewRaster = previewMode && (previewMode->mode == SurfacePreviewMode::EnvironmentFace ||
            previewMode->mode == SurfacePreviewMode::DirectionalShadowLayer) ? ViewExtent{1, 1} :
            prepared.layouts.render.outputExtent;
        const bool previewVisible = previewMode && editor.HasSurfacePreviewSample(presentation.target.extentPixels, previewRaster);
        const bool previewRequested = mainRequested && previewVisible;
        std::optional<ForwardFailure> mainFailure;
        // 读回可能在面板封存后改变选择. 统计跟随会话, 选中标记只跟随仍和面板一致的身份.
        statistics.PublishLight(prepared, editor.Selection());
        const auto selection = editor.OverlaySelection();
        const bool requestOverlay = editorFrame.showOverlays && IsLitPreview(prepared.preview) &&
                                    !prepared.previewShadow;
        std::optional<PickRequest> pickRequest;
        PickReadbacks::Slot *pickSlot = nullptr;
        if (mainRequested)
        {
            mainFailure = PlanOpaqueView(host, forward, slot.forward, view, prepared, MainViewIndex);
            if (!mainFailure)
            {
                if (requestOverlay)
                {
                    forward.RequestEditorOverlay(slot.forward, prepared, selection);
                }
                // 关闭叠加仍可取几何 ID 或落点. 按原请求的用途借端点, 忙时会话保留尚未提交的意图.
                if (const auto *request = picks ? editor.PendingPick() : nullptr; request && !prepared.previewShadow &&
                    IsLitPreview(prepared.preview))
                {
                    auto ready = picks->Prepare(host, request->placement);
                    if (const auto *reason = std::get_if<Core::BoundedText>(&ready))
                    {
                        editor.DiscardPick(request->id, reason->View());
                        remember(*reason);
                    }
                    else if ((pickSlot = std::get<PickReadbacks::Slot *>(ready)))
                    {
                        try
                        {
                            pickRequest.emplace(*request);
                            forward.RequestViewportPick(slot.forward, !request->icons.empty(), request->placement);
                        }
                        catch (const std::bad_alloc &)
                        {
                            editor.DiscardPick(request->id, "Cannot freeze viewport pick request");
                            remember(Core::BoundedText("Cannot freeze viewport pick request"));
                            pickSlot = nullptr;
                        }
                    }
                }
                if (previewRequested && IsLitPreview(prepared.preview) && !prepared.previewShadow)
                {
                    forward.RequestSurfacePreview(slot.forward, *previewMode);
                }
            }
        }
        if (host.HasFatalGraphicsError())
        {
            statistics.PublishShadows(MeasureShadows(prepared, sceneCameraRevision));
            statistics.PublishFroxels(MainViewIndex, &prepared);
            statistics.PublishFroxels(OffscreenViewIndex, nullptr);
            remember(host.FirstGraphicsError());
            return stop();
        }
        auto offscreen = PlanOffscreen(host, forward, slot, shared, view, offscreenRequests, shadowLimits);
        peer = offscreen.request;
        if (offscreen.request)
        {
            // 附加路可能换成另一 View. 先从其 owner 读取自己的接受历史, 即使本轮布局已被拒绝.
            statistics.PublishAcceptedShadows(OffscreenViewIndex, offscreen.request->view);
        }
        // 在图编译和可能的安全 UI 重试之前发布. 此后的接受票据只确认实际提交的场景颜色.
        statistics.PublishShadows(MeasureShadows(prepared, sceneCameraRevision),
            offscreen.request ? std::optional(MeasureShadows(offscreen.prepared, sceneCameraRevision)) : std::nullopt);
        statistics.PublishFroxels(MainViewIndex, &prepared);
        statistics.PublishFroxels(OffscreenViewIndex, offscreen.request ? &offscreen.prepared : nullptr);
        forward.EndEnvironmentRequests();
        if (!host.HasFatalGraphicsError())
        {
            AdvanceFrameShaders(host, forward, statistics, reload, std::move(startupShaderFailure), true);
        }
        if (host.HasFatalGraphicsError())
        {
            remember(host.FirstGraphicsError());
            return stop();
        }

        // 两路从本帧同一程序代取句柄. Froxel 的范围准入取自场景图使用的设备上限.
        // 主视口的旧色可交给安全 UI 采样, 离屏请求另按自己的准备及导出结果确认.
        const auto sceneBuffers = FrameBufferSupport(host.GetInfo(), true);
        // 设备容量随各路收尾的实际分配结算. 无论哪路先收尾, 候选为其它有效策略尚需的私有分配留出余量.
        const bool mainAddsResources = mainRequested && !mainFailure &&
            slot.forward.AddsOpaqueResources(MainViewIndex, active);
        const auto offscreenActive = offscreen.planned
            ? offscreen.request->view.OpaqueSettings(scene->Id()).effective : std::optional<OpaquePath>{};
        const bool finishOffscreenFirst = mainAddsResources && offscreenActive &&
            UsesFroxelCandidates(*offscreenActive) && slot.forward.UsesFroxels(OffscreenViewIndex);
        if (finishOffscreenFirst)
        {
            FinishOffscreen(host, forward, slot, offscreen, sceneBuffers);
            if (host.HasFatalGraphicsError())
            {
                rememberPeer(offscreen.error);
                return stop();
            }
        }
        const auto mainHeldDemand = slot.forward.UploadDemand();
        // 首次规划和离屏先收尾都可能因主路仍持有预留而退出.
        const bool retryOffscreenResidency = offscreen.request && !offscreen.planned &&
            offscreen.request->reason == ViewSettingReason::SceneResidencyPending &&
            slot.forward.HoldsOpaqueResidency(MainViewIndex);
        const auto offscreenCapacityBeforeMain = retryOffscreenResidency
            ? forward.AvailableResidency(slot.forward, OffscreenViewIndex) : std::pair<std::size_t, std::size_t>{};
        if (mainRequested)
        {
            if (!mainFailure)
            {
                mainFailure = FinishOpaqueView(host, forward, slot.forward, view, prepared, MainViewIndex, sceneBuffers);
            }
            if (const auto &failure = mainFailure)
            {
                const auto reason = failure->reason;
                candidate = viewportFallback(reason, retainOnFailure ||
                    reason == ViewSettingReason::ScenePreparationFailed ||
                    reason == ViewSettingReason::SceneLightTableRejected ||
                    reason == ViewSettingReason::ShaderPending ||
                    reason == ViewSettingReason::ScenePipelineUnavailable);
                std::get<PreparedViewOutput>(candidate).rejectedCoverage = failure->rejectedCoverage;
                // 环境烘焙和 Shader 准备的正常等待只更新 View 原因, 实际拒绝仍写入本次帧诊断.
                if (reason != ViewSettingReason::EnvironmentPending && reason != ViewSettingReason::ShaderPending)
                {
                    statistics.PublishFroxels(MainViewIndex, &prepared, failure->description);
                    remember(DescribeFrameFailure(host, "Frame.ScenePrepare", failure->description.View()),
                             FailureSource::Viewport);
                    // 驻留暂忙也有帧诊断, 已受理的截图仍可等旧资源退休后再取源.
                    if (screenshots && reason != ViewSettingReason::SceneResidencyPending)
                    {
                        screenshots->RejectQueued(ScreenshotTarget::MainView, failure->description.View());
                        rejectWindowOnSafeUi(&failure->description);
                    }
                }
            }
            else
            {
                const auto production = slot.forward.Production();
                candidate = view.PreparePreview(prepared, slot.forward.Degradation(), slot.forward.Environment(),
                    slot.forward.ShaderGeneration(), slot.forward.PreparedShadowDepth(), production,
                    slot.forward.LayerDraws(), slot.forward.PreparedShadows(), slot.forward.Coverage());
            }
            if (host.HasFatalGraphicsError())
            {
                return stop();
            }
        }
        else if (hasScene)
        {
            // 封存命令不采样时没有本轮颜色回执. 保留上次显示代, 仅更新当前请求的等待原因.
            candidate = view.Unavailable(ViewSettingReason::ViewportSamplingPending);
            if (IsLitPreview(prepared.preview) && !prepared.previewShadow)
            {
                view.ReportOpaquePreparation(scene->Id(), prepared.documentRevision,
                                             ViewSettingReason::ViewportSamplingPending);
            }
        }
        else
        {
            candidate = view.PrepareDiagnostic(prepared, remainingDiagnosticBytes);
            if (IsLitPreview(prepared.preview))
            {
                const auto reason = prepared.reason != ViewSettingReason::None ?
                    prepared.reason : ViewSettingReason::SceneOutputUnavailable;
                view.ReportOpaquePreparation(scene->Id(), prepared.documentRevision, reason,
                    prepared.failure ? &*prepared.failure : nullptr);
            }
        }
        if (const auto *error = std::get_if<Core::BoundedText>(&candidate))
        {
            remember(*error);
            return stop();
        }
        auto outputs = std::move(std::get<PreparedViewOutput>(candidate));
        std::optional<PreparedSurfacePreview> surfacePreview;
        std::optional<Core::BoundedText> previewUnavailable;
        const auto preparationReason = mainFailure ? mainFailure->reason : prepared.reason;
        if (preparationReason == ViewSettingReason::UploadPending ||
            preparationReason == ViewSettingReason::SceneUploadLimit)
        {
            const auto *detail = mainFailure ? &mainFailure->description : prepared.failure ? &*prepared.failure : nullptr;
            statistics.RecordUpload(preparationReason == ViewSettingReason::UploadPending,
                                    detail ? detail->View() : "Scene upload unavailable");
        }
        if (previewVisible)
        {
            // 主路准备失败会跳过预览准备器. 此处只复制已有的错误正文, 图准入阶段的拒绝在放弃主路时另取.
            const auto *failure = mainFailure ? &mainFailure->description : prepared.failure ? &*prepared.failure : nullptr;
            if (failure)
            {
                const auto reason = mainFailure ? mainFailure->reason : prepared.reason;
                const bool pending = reason == ViewSettingReason::EnvironmentPending ||
                    reason == ViewSettingReason::ShaderPending || reason == ViewSettingReason::SceneResidencyPending;
                previewUnavailable.emplace(pending ? "Pending - " : "Failed - ");
                previewUnavailable->Append(failure->View());
            }
        }
        const auto rejectPreviewSource = [&](const AttemptMessages &messages) noexcept
        {
            // 只在本次放弃普通主路时替换占位. 安全 UI 和独立离屏的后继失败保留主路首因.
            const auto *color = outputs.Color();
            if (!previewVisible || mode != Editor::UiFrameMode::Normal || !color || !color->scene)
            {
                return;
            }
            if (const auto *rejection = statistics.CurrentGraphRejection())
            {
                previewUnavailable.emplace(rejection->status == GraphAdmissionStatus::Waiting ?
                    "Pending - scene viewport: " : "Failed - scene viewport: ");
                previewUnavailable->Append(rejection->reason.View());
            }
            else if (messages.error)
            {
                previewUnavailable.emplace("Failed - scene viewport: ");
                previewUnavailable->Append(messages.error->View());
            }
        };
        const bool canPreparePreview = previewRequested && !mainFailure &&
            mode == Editor::UiFrameMode::Normal && outputs.Color();
        const auto preparePreview = [&](AmbientOcclusionReason aoFallback, bool skipContact = false, bool skipReflection = false)
        {
            surfacePreview.reset();
            previewUnavailable.reset();
            const auto errors = host.BeginFrameGraphicsDiagnostics();
            const auto priorDemand = forward.ShaderStatistics().demand;
            auto preview = forward.PrepareSurfacePreview(slot.forward, prepared, *previewMode, aoFallback, skipContact, skipReflection);
            if (!errors.IsClear())
            {
                if (const auto native = host.FirstGraphicsError())
                {
                    forward.RecordShaderDiagnostic(*native);
                    previewUnavailable = *native;
                }
            }
            const auto shaders = forward.ShaderStatistics();
            if (shaders.demand != priorDemand)
            {
                statistics.PublishShaders(shaders, reload ? reload->Statistics() : Shader::ReloadStatistics{});
            }
            if (auto *ready = std::get_if<PreparedSurfacePreview>(&preview))
            {
                if (errors.IsClear())
                {
                    surfacePreview = std::move(*ready);
                }
            }
            else
            {
                previewUnavailable = std::get<ForwardFailure>(preview).description;
            }
        };
        if (canPreparePreview)
        {
            preparePreview(AmbientOcclusionReason::None);
            if (host.HasFatalGraphicsError())
            {
                remember(previewUnavailable);
                return stop();
            }
        }
        if (mainRequested && offscreen.request && !offscreen.planned)
        {
            const auto reason = offscreen.request->reason;
            const auto remaining = slot.forward.UploadDemand();
            const bool releasedUploads = !finishOffscreenFirst && reason == ViewSettingReason::SceneUploadLimit &&
                (remaining.first < mainHeldDemand.first || remaining.second < mainHeldDemand.second);
            const auto offscreenCapacity = retryOffscreenResidency
                ? forward.AvailableResidency(slot.forward, OffscreenViewIndex) : offscreenCapacityBeforeMain;
            // 旧预留被实际分配结算时, 可用容量保持不变. 撤回或成功切到较轻的路径都可能让离屏获得余量.
            const bool releasedResidency = offscreenCapacity.first > offscreenCapacityBeforeMain.first ||
                                           offscreenCapacity.second > offscreenCapacityBeforeMain.second;
            if (releasedUploads || releasedResidency)
            {
                // 离屏沿用本帧冻结的相机和可见集重试一次. 下方补备 Shader 时继续沿用本帧已计费的原生创建次数.
                forward.BeginEnvironmentRequests(environment ? environment->source : nullptr);
                PlanOffscreenDraws(host, forward, slot, offscreen);
                forward.EndEnvironmentRequests();
                if (offscreen.planned && !host.HasFatalGraphicsError())
                {
                    const auto errors = host.BeginFrameGraphicsDiagnostics();
                    forward.ContinueShaderPreparation();
                    if (!errors.IsClear())
                    {
                        if (const auto error = host.FirstGraphicsError())
                        {
                            forward.RecordShaderDiagnostic(*error);
                        }
                    }
                    statistics.PublishShaders(forward.ShaderStatistics(),
                                              reload ? reload->Statistics() : Shader::ReloadStatistics{});
                }
            }
        }
        if (host.HasFatalGraphicsError())
        {
            remember(host.FirstGraphicsError());
            return stop();
        }
        FinishOffscreen(host, forward, slot, offscreen, sceneBuffers);
        if (offscreen.error)
        {
            statistics.PublishFroxels(OffscreenViewIndex, &offscreen.prepared, offscreen.error);
        }
        rememberPeer(offscreen.error);
        if (host.HasFatalGraphicsError())
        {
            return stop();
        }
        // 只有准备出本轮颜色候选的附加路才进入图. 响应对象即使被拒绝也保留原因供调用方读取.
        auto *selectedOffscreen = offscreen.outputs.Color() ? &offscreen : nullptr;
        const auto *extracted = shared.Result();
        // 两路 View 准备结束后交付成功提取的模型表. 诊断帧据此退休旧代, 常规 Forward 已观察的同一版本可直接复用.
        if (extracted)
        {
            if (const auto failure = forward.ObserveModelTable(*extracted))
            {
                remember(DescribeFrameFailure(host, "Frame.SceneResidency", failure->description.View()),
                             FailureSource::Viewport);
            }
        }
        // 正常 View 已冻结. 候选只追加静态上传, 等图获接受后才交回驻留资格.
        const auto model = editor.AcquireModelAssets();
        bool includeModel = false;
        if (model)
        {
            auto errors = host.BeginFrameGraphicsDiagnostics();
            const auto result = forward.PrepareModelCandidate(slot.forward, model->request, *scene, *model->change,
                                                               *model->model);
            if (host.HasFatalGraphicsError())
            {
                return stop();
            }
            if (!errors.IsClear())
            {
                editor.ReportModelAssets(model->request, ViewSettingReason::ScenePreparationFailed,
                    host.FirstGraphicsError().value_or(Core::BoundedText("Cannot prepare model storage")));
            }
            else if (const auto *failure = std::get_if<ForwardFailure>(&result))
            {
                editor.ReportModelAssets(model->request, failure->reason, failure->description);
            }
            else if (std::get<bool>(result))
            {
                editor.ReportModelAssets(model->request, ViewSettingReason::None);
            }
            else
            {
                includeModel = true;
            }
        }
        std::optional<Editor::ViewportOverlay> overlay;
        std::optional<ForwardFailure> overlayFailure;
        // 编辑器显示有界原因. 采样还需区分 Shader 仍在准备与实际省去了正常合成.
        const auto overlayReason = [&]() -> std::optional<Core::BoundedText>
        {
            return overlayFailure ? std::optional(overlayFailure->description) : std::nullopt;
        };
        if (requestOverlay && mainRequested && !mainFailure && mode == Editor::UiFrameMode::Normal &&
            outputs.Color() && outputs.Color()->scene && outputs.Color()->scene->IsLighting())
        {
            const auto graphics = host.BeginFrameGraphicsDiagnostics();
            try
            {
                auto program = forward.PrepareEditorOverlay(slot.forward, prepared, selection);
                if (!graphics.IsClear())
                {
                    overlayFailure = ForwardFailure{ViewSettingReason::ScenePipelineUnavailable,
                        host.FirstGraphicsError().value_or(Core::BoundedText("Editor overlay Shader failed"))};
                }
                else if (const auto *failure = std::get_if<ForwardFailure>(&program))
                {
                    overlayFailure = *failure;
                }
                else
                {
                    auto result = Editor::ViewportOverlay::Prepare(*scene, *outputs.Color(), selection,
                        std::get<RHI::GraphicsPipelineHandle>(std::move(program)));
                    if (auto *ready = std::get_if<Editor::ViewportOverlay>(&result))
                    {
                        overlay = std::move(*ready);
                    }
                    else
                    {
                        overlayFailure = ForwardFailure{ViewSettingReason::ScenePreparationFailed,
                            std::get<Core::BoundedText>(result)};
                    }
                }
            }
            catch (const std::bad_alloc &)
            {
                overlayFailure = ForwardFailure{ViewSettingReason::ScenePreparationFailed,
                    Core::BoundedText("Editor overlay ran out of CPU storage")};
            }
            if (host.HasFatalGraphicsError())
            {
                remember(overlayReason());
                return stop();
            }
        }
        editor.ReportViewportOverlay(overlayReason());
        // 驻留按准备轮次发布. 即使两路都因额度退出, 也能将本轮占用与此前接受的缓存样本分开查看.
        statistics.PublishResidencyBudget(forward.ResidencyBudget(slot.forward));
        // 在构图合并及裁剪前取准备需求. ExecuteFrame 只在场景出口获接受后随对应票据发布这些值.
        const auto [requestedWrites, requestedBytes] = slot.forward.UploadDemand();
        std::array culling{MeasureCulling(prepared), MeasureCulling(offscreen.prepared)};
        culling[MainViewIndex].prepareSeconds = mainPrepareSeconds;
        culling[OffscreenViewIndex].prepareSeconds = offscreen.prepareSeconds;
        const FrameMeasurements measurements{statistics, forward, editorFrame.viewport.has_value(),
            {.ui = editorSeconds, .scenePreparation = SecondsSince(sceneStart), .uiAdvance = editorSeconds},
            forward.ResidencyCounts(),
            {.slot = presentation.token.slotIndex, .structureRevision = extracted ? extracted->structureRevision : 0,
             .extraction = extracted ? extracted->extraction : SceneExtractionStatistics{},
             .encodings = slot.forward.EncodingCounts(), .views = culling,
             .uploadDemand = {requestedWrites, requestedBytes}}};
        // 取得证明同槽上次工作已安全结束. 本次提交票据和弃包标志分别记录, 零票据本身不授权再次取消.
        slot.discardRecording = false;
        slot.lastSubmission = 0;
        slot.diagnosticUploadBytes = 0;
        auto combinedAdmissionReason = ViewSettingReason::None;
        // 预览拒绝只对当前选中的 View 和屏幕效果组合有效. 组合变化后允许重新准入预览.
        std::optional<Core::BoundedText> previewAdmissionError;
        auto previewFallback = Editor::SurfacePreviewIssue::None;
        std::array<AmbientOcclusionReason, ForwardViewCount> aoFallback{}, contactFallback{}, reflectionFallback{};
        BloomFallbacks bloomFallback;
        bool omitGizmo = false;
        bool omitScreenshot = false;
        // 这里只保存一次对照所需的原始拒因. 对照期间不传预览准备值, 后续候选再按自己的组合决定.
        std::optional<Editor::GraphAdmissionRejection> previewComparison;
        // 图及其诊断借用在尝试结束时销毁. 同次取得内没有新输入轮, 槽索引仍指向原排队项.
        struct ScreenshotComparison
        {
            std::size_t slot;
            Core::BoundedText reason;
        };
        std::optional<ScreenshotComparison> screenshotComparison;
        std::optional<PickGraphWork> pickWork;
        if (pickSlot && !mainFailure && mode == Editor::UiFrameMode::Normal &&
            outputs.Color() && outputs.Color()->scene)
        {
            // 仅为本次拾取或落点检查所需的程序. 冷变体分帧准备时仍交付正常主色,
            // 不录制复制或占用在途槽. 下一轮从会话重取最新请求, 重验图像映射.
            if (const auto failure = forward.CheckViewportPick(slot.forward))
            {
                if (failure->reason != ViewSettingReason::ShaderPending)
                {
                    editor.DiscardPick(pickRequest->id, failure->description.View());
                    remember(failure->description);
                }
            }
            else
            {
                pickWork.emplace(*pickRequest, prepared, *pickSlot->staging);
            }
        }
        for (;;)
        {
            // 首轮已由同槽 Ready 证明安全; 后继候选只会在无录制且旧尝试完全析构后到达.
            // 图 arena 已由 RenderGraph 析构回退; 这里重置独立载荷区和仅属于旧图的 token 绑定.
            slot.arena.Reset();
            slot.bindings.Reset();
            AttemptMessages messages;
            const auto *previewOutput = surfacePreview ? outputs.Color() : nullptr;
            const auto previewGeneration = previewOutput ? previewOutput->generation : 0;
            // 没有专属正文时保留空值. Editor 同时持有已封存的绘制命令和候选状态, 可区分不可见与准备失败.
            auto previewReason = previewUnavailable ? previewUnavailable->View() : std::string_view{};
            // 对照的原始拒因只供正在尝试的普通主路使用. 切到旧颜色后, 占位应沿用放弃主路时保存的原因.
            if (mode == Editor::UiFrameMode::Normal && outputs.Color() && outputs.Color()->scene)
            {
                if (previewComparison)
                {
                    previewReason = previewComparison->reason.View();
                }
                else if (previewFallback == Editor::SurfacePreviewIssue::Unavailable && previewAdmissionError)
                {
                    previewReason = previewAdmissionError->View();
                }
            }
            ScreenshotCopy screenshot;
            const auto attempt = TryFrame(host, editor, view, presentation, slot, commands, diagnostics, outputs, mode,
                measurements, selectedOffscreen, graphPool, surfacePreview && !previewComparison ? &*surfacePreview : nullptr,
                previewReason, previewFallback, aoFallback, contactFallback, reflectionFallback, bloomFallback,
                includeModel, overlay ? &*overlay : nullptr, omitGizmo, pickWork ? &*pickWork : nullptr,
                omitScreenshot ? nullptr : screenshots, screenshot, messages);
            if (attempt.status == AttemptStatus::RebuildWithoutAssetUploads)
            {
                // 本次只撤回图声明. 预览标记保留在布局借出的图像上, 重建后不会再声明这批写入.
                // 保持表面预览与截图的对照条件. 拾取和读回均未录制, 留给后继候选结算.
                assert(!slot.lastSubmission && !screenshot.opened);
                slot.forward.AbandonGraphDeclaration();
                continue;
            }
            // 已进入安全 UI 后, 独立离屏候选的失败不改变窗口等待原普通来源的原因.
            assert(!attempt.hardRejection || messages.error);
            const auto *hardFailure = attempt.hardRejection && mode == Editor::UiFrameMode::Normal ?
                &*messages.error : nullptr;
            if (previewComparison)
            {
                // 对照失败时照常处理本次必需图首因. 只有完整准入才把共享压力归到预览.
                statistics.ComparePreview(*previewComparison, attempt.graphAdmitted, slot.lastSubmission);
                if (attempt.graphAdmitted)
                {
                    ReportTicket(diagnostics, "Preview omitted after admission comparison", slot.lastSubmission,
                                 previewComparison->reason.View());
                }
                previewComparison.reset();
            }
            // 截图对照也可能触发预览对照. 先完成内层比较, 避免用尚未准入的中间图结算截图请求.
            if (attempt.status == AttemptStatus::CompareWithoutPreview)
            {
                const auto *rejection = statistics.CurrentGraphRejection();
                assert(!slot.lastSubmission && messages.error && rejection);
                previewComparison = *rejection;
                slot.forward.AbandonGraphDeclaration();
                continue;
            }
            if (screenshotComparison)
            {
                // 对照图也被拒绝时先保留请求. 若硬拒绝最终迫使窗口退回安全 UI, 再按窗口来源结算.
                if (attempt.graphAdmitted)
                {
                    screenshots->Reject(screenshotComparison->slot, screenshotComparison->reason);
                }
                screenshotComparison.reset();
            }
            // 回交实际开始录制的截图候选. 取得取消没有图形票据, 不能借最近一次成功提交交付本次复制.
            if (screenshot.opened)
            {
                screenshots->Submitted(host, screenshot, slot.lastSubmission);
            }
            // 此处仍是原复制之后的最近一次提交. 在重组或退回旧图之前, 将成功结果或失败前缀交回读回槽.
            // 窗口交换另行结算. 未交换会撤销选择和放置资格, 但不能提前复用已送到队列的复制端点.
            if (pickWork && pickWork->copyRecorded)
            {
                if (pickWork->sampleCamera)
                {
                    // 请求保留原画面的代与票据, 反投影必须使用实际复制这一轮的生产相机.
                    pickRequest->camera = *pickWork->sampleCamera;
                }
                picks->Submitted(host, editor, diagnostics, *pickSlot, slot.lastSubmission,
                    attempt.status == AttemptStatus::Succeeded && attempt.viewportPublished,
                    std::move(*pickRequest), std::move(pickWork->lookup));
                pickWork.reset();
            }
            if (attempt.status == AttemptStatus::RebuildWithoutScreenshot ||
                attempt.status == AttemptStatus::CompareWithoutScreenshot)
            {
                assert(screenshot.slot && slot.lastSubmission == 0 && messages.error);
                if (attempt.status == AttemptStatus::CompareWithoutScreenshot)
                {
                    screenshotComparison = ScreenshotComparison{*screenshot.slot, *messages.error};
                }
                else
                {
                    screenshots->Reject(*screenshot.slot, *messages.error);
                }
                slot.forward.AbandonGraphDeclaration();
                // 本次取得只做一次截图对照. 其余工作还可按原顺序继续缩减, 这些重试都省去截图.
                omitScreenshot = true;
                continue;
            }
            // 准入拒绝发生在录制前, 可丢弃候选声明并沿同一帧槽重建正常图.
            if (attempt.status == AttemptStatus::RebuildWithoutPick)
            {
                assert(pickWork && slot.lastSubmission == 0 && messages.error);
                editor.DiscardPick(pickRequest->id, messages.error->View());
                pickWork.reset();
                remember(messages.error);
                slot.forward.AbandonGraphDeclaration();
                continue;
            }
            if (attempt.status == AttemptStatus::RebuildWithoutModelAssets)
            {
                assert(includeModel && model && slot.lastSubmission == 0 && messages.error);
                editor.ReportModelAssets(model->request, attempt.viewportReason, *messages.error);
                includeModel = false;
                slot.forward.AbandonGraphDeclaration();
                continue;
            }
            if (attempt.status == AttemptStatus::RebuildWithoutEditorWork)
            {
                assert(attempt.editorFallback.Any() && slot.lastSubmission == 0);
                if (attempt.editorFallback.overlay)
                {
                    assert(overlay && messages.error);
                    overlayFailure = ForwardFailure{ViewSettingReason::ScenePreparationFailed, *messages.error};
                    editor.ReportViewportOverlay(overlayReason());
                    overlay.reset();
                }
                // 同一次取得内只撤去已选工作. 新候选从封存的 DrawData 再次准备, 由其正常票据确认手柄资格.
                if (attempt.editorFallback.gizmo)
                {
                    assert(!omitGizmo);
                    omitGizmo = true;
                }
                slot.forward.AbandonGraphDeclaration();
                continue;
            }
            if (attempt.status == AttemptStatus::RebuildWithoutBloom)
            {
                assert(slot.lastSubmission == 0);
                for (std::size_t index = 0; index < bloomFallback.size(); ++index)
                {
                    if (attempt.bloomFallback[index])
                    {
                        assert(!bloomFallback[index]);
                        bloomFallback[index] = attempt.bloomFallback[index];
                    }
                }
                slot.forward.AbandonGraphDeclaration();
                continue;
            }
            const bool dropContact = attempt.status == AttemptStatus::RebuildWithoutContactShadows;
            const bool dropReflection = attempt.status == AttemptStatus::RebuildWithoutReflections;
            if (dropReflection || dropContact || attempt.status == AttemptStatus::RebuildWithoutAmbientOcclusion)
            {
                const auto index = attempt.effectFallbackView;
                auto &fallback = dropReflection ? reflectionFallback : dropContact ? contactFallback : aoFallback;
                assert(index < fallback.size() && fallback[index] == AmbientOcclusionReason::None &&
                       slot.lastSubmission == 0 && attempt.effectFallbackReason != AmbientOcclusionReason::None);
                if (index == OffscreenViewIndex)
                {
                    rememberPeer(messages.error);
                }
                else
                {
                    remember(messages.error, FailureSource::Viewport);
                }
                fallback[index] = attempt.effectFallbackReason;
                bloomFallback = {};
                slot.forward.AbandonGraphDeclaration();
                if (index == MainViewIndex && canPreparePreview)
                {
                    // 中性方案重新核对普通表面, 重画配方和附件. 新图根据新的活跃 UI 读取计量上传.
                    previewAdmissionError.reset();
                    previewFallback = Editor::SurfacePreviewIssue::None;
                    preparePreview(aoFallback[index], contactFallback[index] != AmbientOcclusionReason::None,
                                   reflectionFallback[index] != AmbientOcclusionReason::None);
                    if (host.HasFatalGraphicsError())
                    {
                        remember(previewUnavailable);
                        return stop();
                    }
                }
                continue;
            }
            if (attempt.status == AttemptStatus::RebuildWithoutSurfacePreview)
            {
                assert(!previewAdmissionError && slot.lastSubmission == 0 && messages.error);
                // 保留当前组合的 View 准备值. 下次按本次首因绘制占位, 即使图 arena 在声明前已拒绝扩容.
                previewAdmissionError = messages.error;
                previewFallback = attempt.previewFallback;
                bloomFallback = {};
                slot.forward.AbandonGraphDeclaration();
                continue;
            }
            if (attempt.status == AttemptStatus::RebuildWithMainView)
            {
                assert(selectedOffscreen && attempt.viewportReason != ViewSettingReason::None && slot.lastSubmission == 0);
                // 保留合图拒绝顺序和离屏准备. 去掉离屏后, 主路以自己的图重新核对可选预览.
                remember(previewAdmissionError);
                previewAdmissionError.reset();
                previewFallback = Editor::SurfacePreviewIssue::None;
                aoFallback = {};
                contactFallback = {};
                reflectionFallback = {};
                bloomFallback = {};
                offscreen.error = messages.error;
                rememberPeer(offscreen.error);
                selectedOffscreen = nullptr;
                combinedAdmissionReason = attempt.viewportReason;
                slot.forward.AbandonGraphDeclaration();
                continue;
            }
            // 主路的预览和 AO 重试均已结束. 此处只消费一次合图拒因, 决定离屏是保留旧票据还是独立试图.
            if (const auto peerReason = std::exchange(combinedAdmissionReason, ViewSettingReason::None);
                peerReason != ViewSettingReason::None)
            {
                if (attempt.sceneCapacityRejected)
                {
                    // 主路单独仍无法准入时, 保留它的旧色和原因. 离屏以冻结输入和实际共享生产者再尝试一次.
                    assert(slot.lastSubmission == 0 && attempt.viewportReason != ViewSettingReason::None);
                    ReportSceneCapacityRejection(view, outputs, attempt.viewportReason,
                                                 messages.error ? &*messages.error : nullptr);
                    remember(previewAdmissionError);
                    previewAdmissionError.reset();
                    previewFallback = Editor::SurfacePreviewIssue::None;
                    aoFallback = {};
                    contactFallback = {};
                    reflectionFallback = {};
                    bloomFallback = {};
                    remember(messages.error, FailureSource::Viewport);
                    rejectPreviewSource(messages);
                    UseLastAcceptedViewport(view, outputs, mode, attempt.viewportReason);
                    rejectWindowOnSafeUi(hardFailure);
                    selectedOffscreen = &offscreen;
                    slot.forward.AbandonGraphDeclaration();
                    continue;
                }
                ReportSceneCapacityRejection(offscreen.request->view, offscreen.outputs, peerReason,
                                             offscreen.error ? &*offscreen.error : nullptr);
                RejectOffscreenOutput(*offscreen.request, peerReason);
            }
            if (attempt.surfacePreviewPublished)
            {
                assert(previewGeneration != 0);
                const auto &sceneOutput = *view.LastRenderedScene();
                editor.ReportSurfacePreview({previewMode->mode, sceneOutput.opaquePath, sceneOutput.submission,
                    previewMode->mip, surfacePreview->MipExtent(), previewGeneration, sceneOutput.scene, view.Id(),
                    surfacePreview->Typed(), previewMode->range});
            }
            statistics.PublishPool(graphPool.Statistics());
            const bool attemptedOffscreen = selectedOffscreen != nullptr;
            selectedOffscreen = nullptr;
            const auto reportUnaccepted = [&](View &owner, const PreparedViewOutput &output)
            {
                if (!output.IsRetained() && output.Color() && output.Color()->scene)
                {
                    const auto &candidateScene = *output.Color()->scene;
                    if (attempt.status == AttemptStatus::Succeeded)
                    {
                        if (candidateScene.opaquePath == owner.RequestedOpaquePath() &&
                            IsLitPreview(candidateScene.mode) && !candidateScene.directionalCascades &&
                            !candidateScene.localShadow)
                        {
                            owner.ReportOpaquePreparation(candidateScene.scene, candidateScene.documentRevision,
                                                          ViewSettingReason::ViewportSamplingPending);
                        }
                    }
                    else if (attempt.rejectedView == owner.Id())
                    {
                        const auto reason = attempt.viewportReason != ViewSettingReason::None ?
                            attempt.viewportReason : ViewSettingReason::ScenePreparationFailed;
                        const auto *detail = messages.error ? &*messages.error : nullptr;
                        if (attempt.sceneCapacityRejected)
                        {
                            ReportSceneCapacityRejection(owner, output, reason, detail);
                        }
                        else
                        {
                            owner.RejectOpaqueSubmission(output, reason, detail);
                        }
                    }
                }
            };
            if (!attempt.viewportPublished && mode == Editor::UiFrameMode::Normal)
            {
                reportUnaccepted(view, outputs);
            }
            if (attemptedOffscreen && offscreen.request->submission == 0)
            {
                reportUnaccepted(offscreen.request->view, offscreen.outputs);
                const auto reason = attempt.viewportReason != ViewSettingReason::None ? attempt.viewportReason :
                    ViewSettingReason::ScenePreparationFailed;
                RejectOffscreenOutput(*offscreen.request, reason);
            }
            // 需要保留场景生产者的重试已在上方处理. Draw 强引用仍由本槽持有到完成.
            slot.forward.ReleasePayload();
            if (messages.error)
            {
                // 只有后继候选也失败, 才把预览拒绝并入帧诊断, 且先于本次错误上报.
                remember(previewAdmissionError);
                previewAdmissionError.reset();
                previewFallback = Editor::SurfacePreviewIssue::None;
            }
            if (peer && attempt.rejectedView == peer->view.Id())
            {
                rememberPeer(messages.error);
                rememberPeer(messages.additional);
            }
            else
            {
                // 纯 UI 准备和窗口合成与实际的主图拒绝分开, 即使此时恰好存在画布请求.
                const bool mainRejected = attempt.rejectedView == view.Id() ||
                    attempt.status == AttemptStatus::RebuildWithoutViewport;
                remember(messages.error, mainRejected ? FailureSource::Viewport : FailureSource::Window);
                remember(messages.additional);
            }
            if (attempt.status == AttemptStatus::Stopped || host.HasFatalGraphicsError())
            {
                return stop();
            }
            if (attempt.status == AttemptStatus::GraphRejected &&
                (mode != Editor::UiFrameMode::SafeUi || attemptedOffscreen))
            {
                rejectPreviewSource(messages);
                UseLastAcceptedViewport(view, outputs, mode, attempt.viewportReason);
                rejectWindowOnSafeUi(hardFailure);
                continue;
            }
            if (attempt.status == AttemptStatus::RebuildWithoutViewport)
            {
                // 解除本轮场景生产者, 保留准入原因及按同一规则可读的旧图.
                if (mode == Editor::UiFrameMode::Normal)
                {
                    rejectPreviewSource(messages);
                    outputs = viewportFallback(attempt.viewportReason, retainOnFailure);
                    rejectWindowOnSafeUi(hardFailure);
                }
                continue;
            }
            if (attempt.status == AttemptStatus::Succeeded)
            {
                const bool safe = mode == Editor::UiFrameMode::SafeUi &&
                    (!offscreen.request || offscreen.request->submission == 0);
                // 准备值可用不等于已显示. 只有正常合成实际采样且 View 已接受, 才交回导航命中依据.
                // 交换链过期时 View 可已发布. 保留渲染历史, 同时撤销未显示画面及旧映射的交互资格.
                const bool interactive = attempt.viewportPublished && attempt.swapped;
                editor.SetAcceptedViewport(interactive ? &prepared : nullptr, view, attempt.gizmo,
                    interactive && attempt.overlayPresented ? std::optional(overlay->TakePickIcons()) : std::nullopt);
                if (attempt.viewportPublished && overlayFailure)
                {
                    ReportTicket(diagnostics, "Editor overlay omitted", slot.lastSubmission,
                                 overlayFailure->description.View());
                }
                const auto gizmoCapacity = Editor::GizmoCapacityMessage(attempt.gizmo);
                if (attempt.viewportPublished && !gizmoCapacity.empty())
                {
                    ReportTicket(diagnostics, "Viewport gizmo omitted", slot.lastSubmission, gizmoCapacity);
                }
                // 离屏提交可以使本轮不计为纯安全图. 工作区只关心主窗口实际消费的颜色.
                // 主图发布先于呈现. 未交换时不向工作区交出窗口票据, 保留 View 自身的提交记录.
                Editor::FrameDisplay display;
                if (attempt.swapped)
                {
                    using enum Editor::FrameImage;
                    display.ticket = slot.lastSubmission;
                    display.image = attempt.viewportPublished ? (view.HasAcceptedTestPattern() ? TestPattern : Current) :
                        attempt.usedViewport ? Retained : editorFrame.viewport ? Placeholder : NoViewport;
                    // 连同交换事实冻结旧色来源. 后续布局时 View 可能已经切换文档或失去这份输出.
                    if (display.image == Retained)
                    {
                        if (const auto *source = view.AcceptedScenePreview())
                        {
                            display.retainedScene = source->submission;
                        }
                    }
                    // 已完成的拒绝统计只描述本轮主图请求.
                    if (mainFailure)
                    {
                        display.rejectedCoverage = mainFailure->rejectedCoverage;
                    }
                    if (display.image == Current && !prepared.previewShadow &&
                        !std::holds_alternative<std::monostate>(prepared.shadowDiagnostic))
                    {
                        display.shadowFallback = prepared.shadowStatistics.diagnosticReason;
                    }
                }
                report(mode == Editor::UiFrameMode::SafeUi ? Editor::FrameRecovery::SafeUi :
                    Editor::FrameRecovery::Normal, display);
                if (benchmark && attempt.viewportPublished)
                {
                    // 此时图已交回提交和交换结果, ReleasePayload 只结束上传等临时借用.
                    // 在帧槽复用前交付程序表和可见集. 图重建可能撤下已准备的叠加, 以最终合成回执和旁路原因为准.
                    benchmark->ObserveFrame(statistics.Snapshot(), graphPool.Statistics(), view, prepared,
                        slot.forward, *editor.ActiveScene(), presentation.target.extentPixels, slot.lastSubmission,
                        attempt.overlayPresented, overlayFailure);
                }
                return safe ? FrameStatus::SafeUi : FrameStatus::Rendered;
            }
            editor.SetAcceptedViewport(nullptr, view);
            // GL 前缀由宿主跟踪. Vulkan 未提交取消已消费取得, 不可再次归还.
            if (slot.lastSubmission == 0 && !slot.discardRecording)
            {
                if (auto error = host.CancelPresentation(presentation.token))
                {
                    remember(Platform::DescribeHostError(*error));
                    return stop();
                }
            }
            report(Editor::FrameRecovery::Cancelled, {});
            return attempt.status == AttemptStatus::UploadPending ? FrameStatus::UploadPending : FrameStatus::Cancelled;
        }
    }
}
