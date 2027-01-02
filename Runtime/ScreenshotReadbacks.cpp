#include "ScreenshotReadbacks.hpp"

#include <algorithm>
#include <cassert>
#include <cstring>
#include <exception>

#include <FolderPicker.hpp>
#include <Renderer/Paths/Forward.hpp>
#include <Renderer/Prepare/ViewPreparation.hpp>
#include <Scene/Scene.hpp>
#include <Utils.hpp>

/// @file
/// @brief 在宿主线程将截图请求关联到图中的具体颜色版本和提交票据. 复制退休后才向编码队列交付独立像素.

namespace Physara::Runtime
{
    using Editor::ScreenshotPhase;
    using Editor::ScreenshotSource;

    // staging 按已持有的整块计费, CPU 按各请求紧密像素之和计费. 两者各有一份 TotalLimit.
    static constexpr std::size_t ImageLimit = 64u * 1024 * 1024;
    static constexpr std::size_t TotalLimit = 96u * 1024 * 1024;

    // 返回紧密像素的字节数. 原生 staging 可有额外行尾填充, 映射后按设备返回的步长逐行取出.
    static std::size_t PixelBytes(RHI::Format format) noexcept
    {
        return format == RHI::Format::RGBA16_FLOAT ? 8u : 4u;
    }

    ScreenshotReadbacks::ScreenshotReadbacks()
    {
        try
        {
            m_Directory = ScreenshotDirectory();
            const auto utf8 = m_Directory.generic_u8string();
            m_DirectoryText.assign(utf8.begin(), utf8.end());
        }
        catch (const std::exception &)
        {
            // 本机配置不可用时禁用截图并通过菜单说明, 不改用工作目录或阻止编辑器启动.
            m_Directory.clear();
        }
    }

    ScreenshotReadbacks::~ScreenshotReadbacks()
    {
        CancelPendingWrites();
        if (m_Jobs)
        {
            m_Jobs->Shutdown();
        }
        // staging 引用随后随槽释放. 尚未退休的物理读回由原 RHI 包继续持有.
    }

    // 可在其它队列开始等待前单独执行. 这里只竞争文件发布资格, 不交付结果或提前释放 GPU 端点.
    void ScreenshotReadbacks::CancelPendingWrites() noexcept
    {
        for (auto &slot : m_Slots)
        {
            if (slot.commit)
            {
                static_cast<void>(slot.commit->Cancel());
            }
        }
    }

    // 活动项按值复制. 最近结果, 各来源的未解决失败及拒因仍借用本对象, 在推进请求前由 UI 消费.
    Editor::ScreenshotSnapshot ScreenshotReadbacks::Snapshot() const noexcept
    {
        Editor::ScreenshotSnapshot result;
        result.full = true;
        result.measured = m_Measured;
        result.directory = m_DirectoryText;
        result.waitingForMenu = m_FileMenu;
        result.located = m_Located;
        result.locationError = m_LocationError.View();
        for (std::size_t i = 0; i < m_Slots.size(); ++i)
        {
            result.active[i] = m_Slots[i].activity;
            result.full &= result.active[i].id != 0;
        }
        result.recent = std::span(m_Recent).first(m_RecentCount);
        result.rejection = m_Rejection ? &*m_Rejection : nullptr;
        result.rejected = m_Rejected;
        for (std::size_t i = 0; i < m_Latest.size(); ++i)
        {
            if (m_Latest[i].activity.phase == ScreenshotPhase::Failed)
            {
                result.issues[i] = &m_Latest[i];
            }
        }
        return result;
    }

    void ScreenshotReadbacks::ShowRequestedFile() noexcept
    {
        if (!m_ShowFile.empty())
        {
            if (const auto reason = Platform::ShowFileInFolder(m_ShowFile))
            {
                m_LocationError = *reason;
            }
            m_ShowFile.clear(); // 成功和失败都消费这一次操作, 仅保留原编号和独立的定位回执.
        }
    }

    // 请求, GPU 复制和 CPU 像素分别结算. 空闲槽保留的 staging 仍占用设备预算.
    Editor::ScreenshotCapacityStatistics ScreenshotReadbacks::Statistics() const noexcept
    {
        Editor::ScreenshotCapacityStatistics result{.requests = {m_Slots.size(), 0, m_Deferred, m_Failed},
                                                       .byteBudget = TotalLimit};
        for (const auto &slot : m_Slots)
        {
            result.requests.inFlight += slot.activity.id != 0;
            result.gpuInFlight += slot.image.submission != 0;
            result.stagingBytes += slot.endpoint.bytes;
            result.rawBytes += slot.rawBytes;
        }
        return result;
    }

    // 菜单测量和主路有效性复查共用当前相机的拟合规则. 文件相机缺失时不代入导航投影.
    static std::optional<Renderer::ViewLayouts> CurrentLayouts(const Scene::Scene &scene,
        const Renderer::View &view, const Renderer::ViewportRequest &area) noexcept
    {
        const auto &cameraId = view.DocumentRequests().cameraEntityId;
        if (!cameraId)
        {
            return Renderer::ResolveViewLayouts(view.NavigationCameraProjection(), area);
        }
        const auto camera = scene.FindCamera(*cameraId);
        return camera ? Renderer::ResolveViewLayouts(camera->projection, area) : std::nullopt;
    }

    // 每轮只接收一批 UI 事实. 本次取得即使多次重建图, 也须使用同一批弹层标记和作品名.
    void ScreenshotReadbacks::Advance(Platform::DeviceHost &host, const Platform::WindowState &window,
        Platform::WindowId windowId, const Scene::Scene *scene, const Renderer::View &view,
        const std::optional<Renderer::ViewportRequest> &area, Editor::ScreenshotActions actions) noexcept
    {
        if (host.HasFatalGraphicsError())
        {
            return;
        }
        m_FileMenu = actions.fileMenu;
        m_Title = actions.title;
        // 当前布局借用的是轮询完成前的列表. 在任何可能移动记录的取消或完成之前按完整编号核对.
        if (actions.locate)
        {
            m_Located = actions.locate;
            m_ShowFile.clear();
            m_LocationError = {};
            const auto recent = std::span(m_Recent).first(m_RecentCount);
            const auto saved = std::ranges::find_if(recent, [&](const auto &result)
            {
                return result.activity.id == actions.locate && result.activity.phase == ScreenshotPhase::Saved;
            });
            if (saved == recent.end() || saved->path.empty())
            {
                m_LocationError.Assign("The saved capture is no longer listed");
            }
            else
            {
                try
                {
                    const auto &path = saved->path;
                    m_ShowFile = std::filesystem::path(std::u8string(path.begin(), path.end()));
                }
                catch (const std::exception &)
                {
                    m_LocationError.Assign("Cannot resolve the saved path");
                }
            }
        }
        const bool needsView = actions.measure || (actions.capture &&
            actions.capture->source != ScreenshotSource::FrameOutput) ||
            std::ranges::any_of(m_Slots, [](const Slot &slot)
            {
                return slot.activity.id && !slot.discarded && slot.activity.source != ScreenshotSource::FrameOutput;
            });
        std::optional<ViewTarget> currentView;
        if (needsView && scene && area && area->view == view.Id() && Renderer::IsLitPreview(view.Preview()))
        {
            if (const auto layouts = CurrentLayouts(*scene, view, *area))
            {
                currentView = ViewTarget{scene->Id(), view.Id(), *layouts};
            }
        }
        const WindowTarget currentWindow{windowId, window.framebufferSizePixels, window.metricsRevision};
        m_Measured.reset(); // 关闭菜单或暂停后清掉旧尺寸. 再次展开时先等下一份可用布局.
        if (actions.measure && window.Renderable())
        {
            m_Measured = Editor::ScreenshotTargets{currentView, currentWindow};
        }
        for (auto &slot : m_Slots)
        {
            if (!slot.activity.id || slot.discarded)
            {
                continue;
            }
            if (slot.activity.id == actions.cancel)
            {
                if (m_Rejected.id == actions.cancel)
                {
                    m_Rejection.reset();
                }
                Cancel(slot, ScreenshotPhase::Cancelled);
                continue;
            }
            if (const auto *target = std::get_if<ViewTarget>(&slot.target))
            {
                // 暂停不产生布局. 文档或 View 仍须匹配, 恢复时重新确认实际像素矩形.
                if (!scene || target->scene != scene->Id() || target->view != view.Id() ||
                    (window.Renderable() && currentView != *target))
                {
                    Cancel(slot, ScreenshotPhase::Stale);
                }
            }
            else if (std::get<WindowTarget>(slot.target) != currentWindow)
            {
                Cancel(slot, ScreenshotPhase::Stale);
            }
        }
        Poll(host);
        if (actions.capture && !host.HasFatalGraphicsError())
        {
            Accept(*actions.capture, currentView, currentWindow);
            // 缺少合格画布时 currentView 可能为空. 即时拒绝仍归属发起操作时的文档.
            if (m_Rejection && m_Rejected.source == actions.capture->source && !m_Rejected.id &&
                actions.capture->source != ScreenshotSource::FrameOutput && scene)
            {
                m_Rejected.scene = scene->Id();
            }
        }
    }

    /// @brief 软件准入完全在 owner 线程, 快速拒绝不分配 staging 或工作文件.
    void ScreenshotReadbacks::Accept(const Editor::ScreenshotSelection &choice, const std::optional<ViewTarget> &view,
                                     const WindowTarget &window) noexcept
    {
        const auto source = choice.source;
        const auto reject = [&](const char *reason)
        {
            m_Rejected = {0, source, ScreenshotPhase::Failed};
            m_Rejection.emplace(reason);
        };
        if (m_Directory.empty())
        {
            reject("The local screenshot directory is unavailable");
            return;
        }
        if (source == ScreenshotSource::FrameOutput ?
            (!window.window.IsValid() || !window.extent.width || !window.extent.height) : !view)
        {
            reject("The requested screenshot source is unavailable");
            return;
        }
        // 展示后可能同轮重排, 切换文档或换窗. 仅比较所选一侧, 新目标必须重新选择.
        if (source == ScreenshotSource::FrameOutput ? choice.shown.window != window : choice.shown.view != view)
        {
            reject("The capture target or size changed. Check the new size and choose again.");
            return;
        }
        auto found = std::ranges::find_if(m_Slots, [](const Slot &slot) { return !slot.activity.id; });
        if (found == m_Slots.end() || !Core::AdvanceGeneration(m_LastId))
        {
            reject("Screenshot queue has no room for a new request");
            return;
        }
        found->activity = {m_LastId, source, ScreenshotPhase::Queued};
        // 从受理起由新编号接管该来源. 此时只用编号排除旧回执, 真正失败时再从槽中取完整文档身份.
        auto &latest = m_Latest[static_cast<std::size_t>(source)];
        latest.activity = found->activity;
        latest.detail = {};
        // 新受理只解除同来源的入队拒因. 另一笔正在提交文件的取消拒因等原请求结束后清理.
        if (m_Rejected.source == source && !m_Rejected.id)
        {
            m_Rejection.reset();
        }
        if (source == ScreenshotSource::FrameOutput)
        {
            found->target = window;
        }
        else
        {
            found->target = *view;
            found->activity.scene = view->scene;
        }
    }

    /// @brief GPU 已录制或 CPU 已排队时撤销发布资格, 仍由相应 owner 完成本次清理.
    void ScreenshotReadbacks::Cancel(Slot &slot, ScreenshotPhase state) noexcept
    {
        const auto reason = state == ScreenshotPhase::Stale ? "Screenshot source expired" : "Screenshot cancelled";
        if (slot.commit && !slot.commit->Cancel())
        {
            if (state == ScreenshotPhase::Cancelled)
            {
                m_Rejection.emplace("The file is already committing");
                m_Rejected = slot.activity;
            }
            return;
        }
        if (slot.image.submission || slot.commit)
        {
            slot.discarded = state;
            slot.reason = Core::BoundedText(reason);
            slot.activity.phase = ScreenshotPhase::Cancelling;
            return;
        }
        Finish(slot, state, Core::BoundedText(reason));
    }

    /// @brief 单次终态写入有界最近结果. 已完成端点可独立于文件结果留给后继记录.
    void ScreenshotReadbacks::Finish(Slot &slot, Editor::ScreenshotResult result) noexcept
    {
        assert(result.activity.id == slot.activity.id);
        // 终态按文件作业的实际结果报告. 对该编号的晚到取消不再占用当前拒因.
        if (m_Rejected.id == slot.activity.id)
        {
            m_Rejection.reset();
        }
        // 旧任务可迟于重试返回. 无论完成顺序如何, 它只进入历史, 不可恢复已解除的告警.
        auto &latest = m_Latest[static_cast<std::size_t>(result.activity.source)];
        if (result.activity.phase == ScreenshotPhase::Failed && latest.activity.id == result.activity.id)
        {
            latest.activity = result.activity;
            latest.detail = result.detail;
        }
        m_Failed += result.activity.phase == ScreenshotPhase::Failed;
        m_RecentCount = std::min(m_Recent.size(), m_RecentCount + 1);
        std::move_backward(m_Recent.begin(), m_Recent.begin() + m_RecentCount - 1,
                           m_Recent.begin() + m_RecentCount);
        m_Recent.front() = std::move(result);
        auto retained = std::move(slot.endpoint);
        slot = {};
        slot.endpoint = std::move(retained);
    }

    void ScreenshotReadbacks::Finish(Slot &slot, ScreenshotPhase state, Core::BoundedText reason) noexcept
    {
        auto activity = slot.activity;
        activity.phase = state;
        Finish(slot, {activity, {}, reason});
    }

    // 拒绝指定来源尚未录制的请求. 已提交的复制和已排队的写入仍由各自的完成路径结算.
    void ScreenshotReadbacks::RejectQueued(ScreenshotTarget target, std::string_view reason) noexcept
    {
        const bool window = target == ScreenshotTarget::Window;
        for (auto &slot : m_Slots)
        {
            if (slot.activity.id && slot.activity.phase == ScreenshotPhase::Queued &&
                std::holds_alternative<WindowTarget>(slot.target) == window)
            {
                Finish(slot, ScreenshotPhase::Failed, Core::BoundedText(reason));
            }
        }
    }

    // 先复用已退休的端点, 再按整块预算分配. 返回 false 且无错误表示暂时被其它复制占用.
    bool ScreenshotReadbacks::PrepareEndpoint(Platform::DeviceHost &host, Slot &slot, RHI::Format format,
        Renderer::ViewExtent extent, std::optional<Core::BoundedText> &error)
    {
        const auto fits = [&](const Endpoint &endpoint)
        {
            if (!endpoint.staging)
            {
                return false;
            }
            const auto &desc = endpoint.staging->GetDesc();
            return desc.format == format && desc.width >= extent.width && desc.height >= extent.height;
        };
        if (fits(slot.endpoint))
        {
            return true;
        }
        // CPU 作业只持有像素. 完成映射的槽即使仍在编码, 其端点也可以借给另一笔请求.
        const auto idle = std::ranges::find_if(m_Slots, [&](const Slot &entry)
        {
            return !entry.image.submission && fits(entry.endpoint);
        });
        if (idle != m_Slots.end())
        {
            std::swap(slot.endpoint, idle->endpoint);
            return true;
        }

        // 单层单级的二维读回按整块缓冲准入. 先用分配端的行距检查独立上限, 不可满足的请求不能永久排队.
        auto &device = *host.GetDevice();
        const auto pitch = RHI::Utils::StagingRowPitch(device.GetGraphicsAPI(), format, extent.width);
        if (!pitch || pitch > TotalLimit / extent.height)
        {
            error.emplace("Screenshot staging layout is unavailable or exceeds the buffer budget");
            return false;
        }
        const auto bytes = pitch * extent.height;
        std::size_t occupied = 0;
        std::size_t inFlight = 0;
        for (const auto &entry : m_Slots)
        {
            occupied += entry.endpoint.bytes;
            if (entry.image.submission)
            {
                inFlight += entry.endpoint.bytes;
            }
        }
        // occupied 包含可淘汰端点, inFlight 只计尚不能回收的整块. 全部淘汰也不够时保留空闲端点供后项复用.
        if (bytes > TotalLimit - inFlight)
        {
            return false;
        }
        for (auto &entry : m_Slots)
        {
            if (!entry.image.submission && (&entry == &slot || bytes > TotalLimit - occupied))
            {
                occupied -= entry.endpoint.bytes;
                entry.endpoint = {};
            }
        }
        const auto errors = host.CaptureRhiErrors();
        auto staging = device.CreateStagingTexture(RHI::TextureDesc().SetFormat(format).SetWidth(extent.width)
            .SetHeight(extent.height), RHI::CpuAccessMode::Read);
        auto event = staging && errors.IsClear() ? device.CreateEventQuery() : RHI::EventQueryHandle{};
        if (!event || !errors.IsClear())
        {
            error.emplace("Cannot reserve screenshot staging and EventQuery");
            return false;
        }
        slot.endpoint = {std::move(staging), std::move(event), bytes};
        return true;
    }

    // 窗口取整张合成色. 主路按输出角色选择雾前有效矩形或带留边的干净显示画布.
    static Renderer::TextureId SelectSource(ScreenshotSource kind, const ScreenshotSources &sources,
                                            ScreenshotImage &image) noexcept
    {
        if (kind == ScreenshotSource::FrameOutput)
        {
            const auto extent = sources.presentation.target.extentPixels;
            image.presentation = sources.presentation.token;
            image.sourceRect.extent = {extent.width, extent.height};
            return sources.window;
        }
        if (!sources.main)
        {
            return {};
        }
        const auto &main = *sources.main;
        image.scene = main.source.scene;
        image.view = main.source.view;
        image.generation = sources.viewGeneration;
        image.preExposure = main.source.camera.exposure.preExposure;
        if (kind == ScreenshotSource::SceneHdr)
        {
            image.sourceRect = main.source.layout.rect;
            return main.composite ? main.composite->hdrColor : Renderer::TextureId{};
        }
        image.sourceRect.extent = main.displayLayout.outputExtent;
        return main.display.Color();
    }

    /// @brief 给已准入端点追加明确的实际源版本和读回根. 录制时才取得图内纹理对象.
    /// @note copy 和 staging 借用至本图执行或撤回. 声明失败保留图错误, 不消费排队项或签发票据.
    static Renderer::GraphFailure DeclareCopy(Renderer::RenderGraph &graph, Renderer::TextureId source,
        RHI::StagingTexture &staging, ScreenshotCopy &copy)
    {
        const auto &rect = copy.image.sourceRect;
        struct PassData
        {
            Renderer::TextureId source;
            RHI::StagingTexture *staging{};
            RHI::TextureSlice from, to;
            ScreenshotCopy *copy{};
        };
        const auto pass = graph.AddPass<PassData>("Screenshot readback", [&](Renderer::PassBuilder &builder, auto &data)
        {
            data = {source, &staging,
                RHI::TextureSlice().SetOrigin(rect.x, rect.y).SetSize(rect.extent.width, rect.extent.height, 1),
                RHI::TextureSlice().SetSize(rect.extent.width, rect.extent.height, 1), &copy};
            constexpr Renderer::TextureRange range{};
            return builder.Read(source, Renderer::GraphUsage::CopySource, range) && builder.MarkReadback(source, range);
        }, +[](Renderer::PassResources &resources, const PassData &data,
              RHI::CommandList &commands) noexcept -> Renderer::GraphFailure
        {
            if (auto *texture = resources.Resolve(data.source, Renderer::GraphUsage::CopySource,
                                                  Renderer::TextureRange{}))
            {
                data.copy->issued = true; // 命令可能发出原生前缀, 是否交付仍取决于完整回执.
                commands.CopyTexture(data.staging, data.to, texture, data.from);
            }
            return {};
        });
        if (const auto *failure = std::get_if<Renderer::GraphError>(&pass))
        {
            return *failure;
        }
        return {};
    }

    // 按请求顺序寻找本图能交付的一项. 选定的 slot 也用于回交准入错误, 尚未执行复制时不消费票据.
    Renderer::GraphFailure ScreenshotReadbacks::Declare(Platform::DeviceHost &host,
        Renderer::RenderGraph &graph, const ScreenshotSources &sources, ScreenshotCopy &copy)
    {
        if (sources.main && (!Renderer::IsLitPreview(sources.main->source.mode) ||
            sources.main->source.directionalCascades || sources.main->source.localShadow))
        {
            // 诊断随实际着色角色交付. 尚未生效的诊断请求仍可能生成合格的受光颜色.
            RejectQueued(ScreenshotTarget::MainView, "The current viewport produces a diagnostic image");
        }

        std::array<Slot *, Capacity> queued{};
        std::size_t count = 0;
        std::size_t reserved = 0;
        for (auto &slot : m_Slots)
        {
            if (slot.activity.id && slot.activity.phase == ScreenshotPhase::Queued)
            {
                queued[count++] = &slot;
            }
            reserved += slot.rawBytes;
        }
        // 完成顺序可能打乱槽位和请求 ID 的对应顺序. 只排序指针, 保持每个端点和提交票据的归属.
        const auto pending = std::span(queued).first(count);
        std::ranges::sort(pending, {}, [](const Slot *slot) { return slot->activity.id; });
        for (auto *slot : pending)
        {
            // 点击关闭时弹层仍在本批绘制数据中. 只跳过窗口请求, 不占端点, 不妨碍其它来源.
            if (m_FileMenu && slot->activity.source == ScreenshotSource::FrameOutput)
            {
                continue;
            }
            ScreenshotImage image;
            const auto source = SelectSource(slot->activity.source, sources, image);
            if (!source.IsValid())
            {
                continue;
            }
            if (const auto *target = std::get_if<ViewTarget>(&slot->target))
            {
                assert(sources.main);
                if (target->view != image.view || target->scene != image.scene ||
                    target->layouts.render != sources.main->source.layout ||
                    target->layouts.display != sources.main->displayLayout)
                {
                    continue;
                }
            }
            else
            {
                const auto &window = std::get<WindowTarget>(slot->target);
                if (window.window != image.presentation.window ||
                    window.extent != sources.presentation.target.extentPixels)
                {
                    continue;
                }
            }

            copy.slot = static_cast<std::size_t>(slot - m_Slots.data());
            const auto &rect = image.sourceRect;
            const auto &desc = graph.Textures()[source.Identity().index].desc;
            const auto expected = slot->activity.source == ScreenshotSource::SceneHdr ?
                RHI::Format::RGBA16_FLOAT : RHI::Format::SRGBA8_UNORM;
            if (desc.format != expected || desc.dimension != RHI::TextureDimension::Texture2D ||
                desc.sampleCount != 1 || rect.x > desc.width || rect.y > desc.height ||
                rect.extent.width > desc.width - rect.x || rect.extent.height > desc.height - rect.y)
            {
                return Renderer::GraphError{Renderer::GraphErrorCode::InvalidResource,
                    Core::BoundedText("Screenshot source does not match its capture format or pixel range")};
            }
            image.format = desc.format;
            image.title = m_Title; // 名称随本次生产者进入候选. 等待映射期间另存也不会重命名原图.
            const auto bpp = PixelBytes(desc.format);
            if (!rect.extent.width || !rect.extent.height || rect.extent.width > ImageLimit / bpp / rect.extent.height)
            {
                return Renderer::GraphError{Renderer::GraphErrorCode::InvalidRange,
                    Core::BoundedText("Screenshot exceeds the per-image pixel budget")};
            }
            const auto bytes = std::size_t(rect.extent.width) * rect.extent.height * bpp;
            std::optional<Core::BoundedText> error;
            if (bytes <= TotalLimit - reserved && PrepareEndpoint(host, *slot, desc.format, rect.extent, error))
            {
                copy.image = image;
                copy.bytes = bytes;
                return DeclareCopy(graph, source, *slot->endpoint.staging, copy);
            }
            // reserved 只统计已预留的 CPU 紧密像素. 行尾填充在端点额度内单独计算, 端点被拒时不能进入录制.
            if (error)
            {
                return Renderer::GraphError{Renderer::GraphErrorCode::SetupFailed, *error};
            }
            // 暂忙只跳过这笔. 保留身份和端点寿命, 继续核对后面的合格请求.
            // 按实际遇到额度不足的尝试计数. 同一请求在重建候选时仍可能再次等待.
            ++m_Deferred;
            copy.slot.reset();
        }
        return {};
    }

    // 终结尚未提交复制的排队请求, 保留端点供后续截图复用.
    void ScreenshotReadbacks::Reject(std::size_t slot, Core::BoundedText reason) noexcept
    {
        auto &request = m_Slots[slot];
        assert(request.activity.id && request.activity.phase == ScreenshotPhase::Queued);
        Finish(request, ScreenshotPhase::Failed, reason);
    }

    // 每次越过 Open 的截图候选都从这里结算. 区分未发出复制, 只能退休的前缀和可交付的整帧结果.
    void ScreenshotReadbacks::Submitted(Platform::DeviceHost &host, const ScreenshotCopy &copy,
                                        std::uint64_t ticket) noexcept
    {
        assert(copy.slot && copy.opened);
        auto &slot = m_Slots[*copy.slot];
        if (!copy.issued)
        {
            Finish(slot, ScreenshotPhase::Failed, Core::BoundedText("Screenshot copy did not execute"));
            return;
        }
        // 提交有效时, 后续呈现失败仍可能撤销设备借用. 此时放弃本次端点, 由原提交包保活已发出的复制.
        if (auto *device = host.GetDevice(); ticket && device && !host.HasFatalGraphicsError())
        {
            const auto errors = host.CaptureRhiErrors();
            // 捕获此次最近接受的提交. 失败前缀只能用相同观察者退休, 不具备交付资格.
            device->SetEventQuery(slot.endpoint.event, RHI::CommandQueue::Graphics);
            if (errors.IsClear())
            {
                slot.image = copy.image;
                slot.image.submission = ticket;
                slot.rawBytes = copy.accepted ? copy.bytes : 0;
                slot.activity.phase = ScreenshotPhase::Pending;
                if (!copy.accepted)
                {
                    slot.activity.phase = ScreenshotPhase::Failed;
                    slot.discarded = ScreenshotPhase::Failed;
                    slot.reason = Core::BoundedText("Screenshot copy belongs to a failed frame");
                }
                return;
            }
        }
        slot.endpoint = {}; // 原包保活, 此位置以后只可取得另一端点.
        Finish(slot, ScreenshotPhase::Failed, Core::BoundedText("Screenshot has no usable completion observation"));
    }

    // 查询已就绪. 先分配独立路径和缓冲再映射, 保持借用区间内只有无分配的拷行与解除映射.
    void ScreenshotReadbacks::CopyToJob(Platform::DeviceHost &host, Slot &slot) noexcept
    {
        try
        {
            auto job = std::make_unique<ScreenshotJob>();
            job->request = slot.activity;
            job->image = slot.image;
            job->destination = ScreenshotDestination(m_Directory, slot.activity, job->image.title);
            job->commit = std::make_shared<Core::ResourceCommit>();
            job->pixels.resize(slot.rawBytes);

            const auto errors = host.CaptureRhiErrors();
            auto &device = *host.GetDevice();
            std::size_t pitch{};
            const auto *rows = static_cast<const std::byte *>(device.MapStagingTexture(
                slot.endpoint.staging, RHI::TextureSlice{}, RHI::CpuAccessMode::Read, &pitch));
            const auto &extent = slot.image.sourceRect.extent;
            const auto rowBytes = std::size_t(extent.width) * PixelBytes(slot.image.format);
            const bool readable = rows && pitch >= rowBytes && pitch <= slot.endpoint.bytes / extent.height;
            if (readable)
            {
                // 复用宽端点时实际行距可大于本次有效行宽. 从端点原点逐行取像素, 跳过行尾填充与未复制区域.
                for (std::size_t y = 0; y < extent.height; ++y)
                {
                    std::memcpy(job->pixels.data() + y * rowBytes, rows + y * pitch, rowBytes);
                }
            }
            if (rows)
            {
                device.UnmapStagingTexture(slot.endpoint.staging); // 行距校验失败也须先结束成功的映射.
            }
            slot.image = {}; // 复制已退休. CPU 像素仍占额度, 直到作业返回或本轮交接失败.
            if (!readable || !errors.IsClear())
            {
                slot.endpoint = {};
                Finish(slot, ScreenshotPhase::Failed, Core::BoundedText("Screenshot staging map, pitch or unmap failed"));
                return;
            }
            if (!m_Jobs)
            {
                m_Jobs = std::make_unique<Queue>(Capacity, 1, &SaveScreenshot);
            }
            auto commit = job->commit;
            if (std::holds_alternative<Core::JobRejection>(m_Jobs->TrySubmit(std::move(job))))
            {
                Finish(slot, ScreenshotPhase::Failed, Core::BoundedText("Screenshot encoder could not accept the job"));
                return;
            }
            slot.commit = std::move(commit);
            slot.activity.phase = ScreenshotPhase::Writing;
        }
        catch (const std::exception &error)
        {
            Finish(slot, ScreenshotPhase::Failed, Core::BoundedText(error.what()));
        }
    }

    /// @brief 每轮最多移交一份已就绪图像. 其它查询和 CPU 完成不会因呈现槽不可用而停滞.
    void ScreenshotReadbacks::Poll(Platform::DeviceHost &host) noexcept
    {
        if (m_Jobs)
        {
            while (auto result = m_Jobs->TakeCompleted())
            {
                const auto active = std::ranges::find_if(m_Slots, [&](const Slot &slot)
                {
                    return slot.activity.id == result->activity.id;
                });
                assert(active != m_Slots.end() && active->commit);
                if (active->discarded)
                {
                    Finish(*active, *active->discarded, active->reason);
                }
                else
                {
                    Finish(*active, std::move(*result));
                }
            }
        }
        bool transferred = false;
        auto &device = *host.GetDevice();
        for (auto &slot : m_Slots)
        {
            if (!slot.image.submission || host.HasFatalGraphicsError() || (transferred && !slot.discarded))
            {
                continue;
            }
            // 区分本次完成故障和前一个已结束的截图请求, 保留触发退出的原生原因.
            const auto errors = host.BeginFrameGraphicsDiagnostics();
            const bool ready = device.PollEventQuery(slot.endpoint.event);
            if (ready && errors.IsClear())
            {
                // 事件只观察这一次提交. 先重置观察者, 再按请求资格决定是否映射已退休的端点.
                device.ResetEventQuery(slot.endpoint.event);
            }
            if (!errors.IsClear())
            {
                slot.endpoint = {};
                Finish(slot, slot.discarded.value_or(ScreenshotPhase::Failed),
                    Core::BoundedText("Screenshot completion query failed"));
            }
            else if (ready && slot.discarded)
            {
                Finish(slot, *slot.discarded, slot.reason);
            }
            else if (ready)
            {
                transferred = true;
                CopyToJob(host, slot);
            }
        }
    }
}
