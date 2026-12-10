/// @file
/// @brief 唯一产品入口. 先验证启动参数, 再装配诊断, 宿主, CPU 资产及带空 Scene 的 Editor.
/// 会话封存布局后应用领域编辑, 宿主在录制前处理窗口请求.
/// 设备级 Forward 缓存和有界帧槽分别保有驻留代及本帧 Draw, 同图组织场景, 显示转换与 UI.
/// 继续的输入轮次在取得帧槽前发布 CPU 资产, 场景文件和有效模型实例. 退出按依赖顺序收拢作业.

#include <algorithm>
#include <array>
#include <cassert>
#include <charconv>
#include <chrono>
#include <cstdio>
#include <cstdint>
#include <exception>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <utility>
#include <variant>

#include <Asset/AssetManager.hpp>
#include <Core/Diagnostics.hpp>
#include <Core/Error.hpp>
#include <Core/FrameArena.hpp>
#include <DeviceHost.hpp>
#include <Renderer/View.hpp>
#include <Scene/Scene.hpp>
#include <Session/EditorSession.hpp>

#include "Resources.hpp"
#include "Frame.hpp"
#include "PickReadbacks.hpp"
#include "ScreenshotReadbacks.hpp"

namespace Physara::Runtime
{
    static constexpr std::string_view Usage =
        "Physara - native window and RHI editor runtime\n"
        "Usage: Physara [--help] [--hidden] [--width=N] [--height=N] [--poll-limit=N]\n"
        "               [--shader-source-root=<checkout>] [--screen-timing]\n"
        "Dimensions are unsigned 32-bit logical units. Poll limit is a positive unsigned 64-bit value.\n"
        "Visible and hidden modes use the same editor session and require a real graphics context.\n"
        "Renderable frames compose the editor through RHI and present the window color.\n";

    /// @brief 通过语法验证的启动配置. 源码根借用 argv 至装配完成, 窗口尺寸由宿主进一步检查.
    struct StartupOptions
    {
        Platform::HostDesc host{.presentationSlotCount = FrameSlotCount};
        // 按宿主成功发布的输入批次数计数, 与资产发布数量无关; 空值表示由窗口关闭请求决定退出时机.
        std::optional<std::uint64_t> pollLimit;
        std::string_view shaderSourceRoot; ///< 借用本进程入口的参数字节, 仅供冷路径装配.
        bool screenTiming = false; ///< 启用时将分项及整图的带票据记录写入标准输出.
        bool help = false;
    };

    // 必须消费整个十进制字段, 拒绝空值, 符号, 溢出或尾随字符.
    template <typename Integer>
    static bool ParseUnsigned(std::string_view text, Integer &value) noexcept
    {
        if (text.empty())
        {
            return false;
        }
        const auto result = std::from_chars(text.data(), text.data() + text.size(), value, 10);
        return result.ec == std::errc{} && result.ptr == text.data() + text.size();
    }

    // 逐项拒绝未知/重复参数; help 仍须通过整批语法检查, 宿主负责尺寸的原生范围约束.
    static std::variant<StartupOptions, Core::BoundedText> ParseOptions(int argc, char **argv) noexcept
    {
        // 每种选项占一位以拒绝重复; 所有参数都检查完后, main 才解释 help 或创建原生状态.
        StartupOptions options;
        unsigned seen = 0;
        for (int index = 1; index < argc; ++index)
        {
            const std::string_view argument(argv[index]);
            unsigned bit = 0;
            bool valid = true;
            if (argument == "--help")
            {
                bit = 1;
                options.help = true;
            }
            else if (argument == "--hidden")
            {
                bit = 2;
                options.host.visible = false;
            }
            else if (argument.starts_with("--width="))
            {
                bit = 4;
                valid = ParseUnsigned(argument.substr(8), options.host.clientWidthLogical);
            }
            else if (argument.starts_with("--height="))
            {
                bit = 8;
                valid = ParseUnsigned(argument.substr(9), options.host.clientHeightLogical);
            }
            else if (argument.starts_with("--poll-limit="))
            {
                bit = 16;
                std::uint64_t limit = 0;
                valid = ParseUnsigned(argument.substr(13), limit) && limit > 0;
                options.pollLimit = limit;
            }
            else if (argument == "--screen-timing")
            {
                bit = 64;
                options.screenTiming = true;
            }
            else if (argument.starts_with("--shader-source-root="))
            {
                bit = 32;
                options.shaderSourceRoot = argument.substr(std::string_view("--shader-source-root=").size());
                valid = !options.shaderSourceRoot.empty();
            }
            else
            {
                valid = false;
            }
            if (!valid || (seen & bit) != 0)
            {
                Core::BoundedText error("Invalid or duplicate startup option: ");
                error.Append(argument);
                return error;
            }
            seen |= bit;
        }
        return options;
    }

    // 最后退路只向 stderr 写有界正文, 不依赖诊断设施已成功构造.
    static void PrintError(const Core::BoundedText &text) noexcept
    {
        // 输出不是错误形成的前置; stderr 失败时仍保留原来的进程结果.
        static_cast<void>(std::fwrite(text.View().data(), 1, text.View().size(), stderr));
        static_cast<void>(std::fwrite("\n", 1, 1, stderr));
    }

    // 标题与 VSync 在同一 CPU 边界各自应用. 字段拒绝保留原因并继续尝试另一字段.
    // 宿主生命周期错误结束运行, 由调用者归还尚未录制的窗口取得.
    static std::optional<Platform::HostError> ApplyWindowSettings(Platform::DeviceHost &host,
                                                                  const Editor::EditorFrame &frame) noexcept
    {
        if (frame.titleRequest)
        {
            if (auto error = host.ApplyWindowTitle(*frame.titleRequest);
                error && error->reason != Platform::HostErrorReason::RequestRejected)
            {
                return error;
            }
        }
        if (frame.vsyncRequest)
        {
            if (auto error = host.ApplyWindowVSync(*frame.vsyncRequest);
                error && error->reason != Platform::HostErrorReason::RequestRejected)
            {
                return error;
            }
        }
        return std::nullopt;
    }

    /// @brief 退出时先撤销文档和截图尚未取得的提交资格. 两个借用对象都须活到本守卫析构.
    struct StopFileWritesOnExit
    {
        Editor::EditorSession &editor;
        ScreenshotReadbacks &screenshots;

        /// @brief 放弃修改时在归还窗口目标前主动调用. 正常返回或异常展开时可重复调用.
        void Stop() const noexcept
        {
            editor.StopSceneFilePublication();
            screenshots.CancelPendingWrites();
        }

        ~StopFileWritesOnExit() { Stop(); }
    };

    // 一轮有三个正常退出点. 轮询上限和干净文档在发布前结束, 匹配的保存回执在取得前结束,
    // 放弃修改由 UI 返回, 此时可能已取得窗口目标. 暂停和槽忙仍推进文件作业及非阻塞回收.
    static int RunEditor(Platform::DeviceHost &host, Editor::EditorSession &editor, Renderer::View &view,
                         Renderer::ForwardRenderer &forward, Asset::AssetManager &assets, Core::Diagnostics &diagnostics,
                         Renderer::GraphResourcePool &graphPool, std::optional<std::uint64_t> pollLimit,
                         Shader::SourceReload *reload, std::optional<Shader::Failure> startupShaderFailure, bool screenTiming)
    {
        std::optional<bool> previousFrame;
        std::array<FrameSlot, FrameSlotCount> slots;
        PickReadbacks picks;
        ScreenshotReadbacks screenshots;
        std::size_t nextSlot = 0;
        bool wasSlotBusy = false;
        bool wasUploadPending = false;
        // 跨帧重用逻辑列表. 每次 Open 分配本轮物理包, 由已接受的提交接管在途引用.
        auto &device = *host.GetDevice();
        static_cast<void>(host.BeginFrameGraphicsDiagnostics());
        auto commands = device.CreateCommandList();
        if (!commands)
        {
            PrintError(Core::BoundedText("Cannot create the product Graphics list"));
            return 1;
        }
        FrameStatistics statistics(host, screenTiming ? stdout : nullptr);
        // 守卫最后构造, 先于计时器的末次轮询和截图队列的阻塞析构执行.
        const StopFileWritesOnExit stopFileWrites{editor, screenshots};
        for (;;)
        {
            if (host.HasFatalGraphicsError())
            {
                PrintError(host.FirstGraphicsError().value_or(Core::BoundedText("Fatal graphics diagnostic")));
                return 1;
            }
            auto polled = host.PollEvents();
            if (const auto *error = std::get_if<Platform::HostError>(&polled))
            {
                PrintError(Platform::DescribeHostError(*error));
                return 1;
            }
            // 计数取自宿主发布, Wait 中到达的回调并入下一批. 先判退出可避免额外推进一帧.
            const auto &input = std::get<Platform::HostFrameInput>(polled);
            if (pollLimit && input.sequence >= *pollLimit)
            {
                return 0;
            }
            if (input.window.closeRequested)
            {
                if (editor.RequestWindowClose(view))
                {
                    return 0;
                }
                // 末端复制和交换会重查 GLFW 的关闭标记. 清除它才能继续呈现提示, 本批输入快照仍是原值.
                const Platform::HostRequest clearClose = Platform::SetCloseRequested{false};
                if (const auto error = host.ApplyDeferredRequests(std::span(&clearClose, 1)))
                {
                    PrintError(Platform::DescribeHostError(*error));
                    return 1;
                }
            }
            // 此时持有宿主 context 且还未打开录制. 上一提交的计时若已可读, 本轮布局即可显示.
            static_cast<void>(host.BeginFrameGraphicsDiagnostics());
            statistics.Poll(host);
            if (host.HasFatalGraphicsError())
            {
                PrintError(host.FirstGraphicsError().value_or(Core::BoundedText("Fatal timing query")));
                return 1;
            }
            // 打开文档可能依赖本轮就绪的资产. 文件回执若批准退出, 后面不再取得目标或等待事件.
            assets.PublishCompleted();
            if (editor.AdvanceSceneDocument(assets, view))
            {
                return 0;
            }
            auto acquired = input.window.Renderable() ? AcquireFrame(host, nextSlot) :
                            Platform::DeviceHost::PresentationAcquire{Platform::PresentationStatus::Suspended};
            if (const auto *error = std::get_if<Platform::HostError>(&acquired))
            {
                PrintError(Platform::DescribeHostError(*error));
                return 1;
            }
            const auto *status = std::get_if<Platform::PresentationStatus>(&acquired);
            const bool slotBusy = status && *status == Platform::PresentationStatus::Retry;
            if (slotBusy && !wasSlotBusy)
            {
                static_cast<void>(diagnostics.Write(Core::Severity::Info, "FrameSlot backpressure: all 3 slots pending"));
            }
            wasSlotBusy = slotBusy;
            const auto *presentation = std::get_if<Platform::PresentationFrame>(&acquired);
            using Editor::HostWaitKind;
            auto waitKind = presentation ? HostWaitKind::Pacing :
                slotBusy ? HostWaitKind::SlotBusy : HostWaitKind::Suspended;
            statistics.BeginIteration(input.sequence, waitKind);
            statistics.PublishReadbacks(picks.Statistics(), screenshots.Statistics());

            // CPU 仍在槽忙时推进. Advance 封存 UI 并应用领域编辑, 窗口请求随后在录制前处理.
            const auto screenshotStatus = screenshots.Snapshot();
            const auto *windowSettings = host.GetWindowSettings();
            const auto startUi = std::chrono::steady_clock::now();
            static_cast<void>(host.BeginFrameGraphicsDiagnostics());
            const auto frame = editor.Advance(input, &view, windowSettings, &assets, &statistics.Snapshot(),
                                              &screenshotStatus);
            if (host.HasFatalGraphicsError())
            {
                PrintError(host.FirstGraphicsError().value_or(Core::BoundedText("Fatal UI preparation")));
                return 1;
            }
            if (frame.closeWindow)
            {
                // 已接受放弃, 先撤销可取消写入. 尚未打开列表, 正常取得可直接归还, 槽忙时没有 token.
                stopFileWrites.Stop();
                if (presentation)
                {
                    if (const auto error = host.CancelPresentation(presentation->token))
                    {
                        PrintError(Platform::DescribeHostError(*error));
                        return 1;
                    }
                }
                return 0;
            }
            const auto editorElapsed = std::chrono::steady_clock::now() - startUi;
            const auto editorSeconds = std::chrono::duration<double>(editorElapsed).count();
            // Advance 已结束对上一批快照的借用. 展示复制另计耗时, 不并入编辑和 DrawData 封存.
            statistics.UpdateDiagnostics(frame.diagnostics, diagnostics);
            // 本轮显式选择和文档事务已经生效. 即使本轮没有可用帧槽, 也可在这里消费旧复制.
            picks.Poll(host, editor, view, diagnostics);
            // 两类读回都可能最先发现同一队列的完成故障. 在下一类请求重开诊断捕获前取走首错.
            if (host.HasFatalGraphicsError())
            {
                PrintError(host.FirstGraphicsError().value_or(Core::BoundedText("Fatal viewport pick readback")));
                return 1;
            }
            // 已发布的取消及布局变化先于 Map 生效. 即使本轮没有呈现槽, 旧事件和文件结果也可推进.
            screenshots.Advance(host, input.window, windowSettings ? windowSettings->window : Platform::WindowId{},
                                editor.ActiveScene(), view, frame.viewport, frame.screenshots);
            if (host.HasFatalGraphicsError())
            {
                PrintError(host.FirstGraphicsError().value_or(Core::BoundedText("Fatal screenshot readback")));
                return 1;
            }
            // 在下一次图准备前交接采用或取消产生的候选退出通知.
            if (const auto released = editor.TakeReleasedModelAssets())
            {
                forward.ReleaseModelCandidate(released->request, released->adopted);
            }
            // 面板显隐不改变采集. 只有本轮明确交回开关值时才更新, 同轮后续录制读取新状态.
            if (frame.screenTiming)
            {
                static_cast<void>(host.BeginFrameGraphicsDiagnostics());
                statistics.SetScreenTiming(device, *frame.screenTiming);
                if (host.HasFatalGraphicsError())
                {
                    PrintError(host.FirstGraphicsError().value_or(Core::BoundedText("Fatal timing preparation")));
                    return 1;
                }
            }
            // Advance 内的编辑也已提交. 槽忙或窗口暂停时仍分发这批变更, 让各槽在自己的 Ready 轮次追赶.
            CollectSceneChanges(editor, slots);
            if (frame.hostRequest)
            {
                const auto *cursor = std::get_if<Platform::SetCursorMode>(&*frame.hostRequest);
                const std::span requests(&*frame.hostRequest, 1);
                if (auto error = host.ApplyDeferredRequests(requests))
                {
                    // 焦点可在输入发布后、捕获生效前丢失. 已收拢光标时由下一次输入发布终止手势.
                    const bool rejectedCapture = cursor && cursor->mode == Platform::CursorMode::Relative &&
                        error->reason == Platform::HostErrorReason::RequestRejected && !error->cleanupError;
                    if (!rejectedCapture)
                    {
                        if (presentation)
                        {
                            static_cast<void>(host.CancelPresentation(presentation->token));
                        }
                        PrintError(Platform::DescribeHostError(*error));
                        return 1;
                    }
                    static_cast<void>(diagnostics.Write(Core::Severity::Info, Platform::DescribeHostError(*error).View()));
                }
                else if (cursor && cursor->mode == Platform::CursorMode::Normal)
                {
                    // 只有真实归还后才重建 ImGui 逻辑指针, 相对捕获成功不能触发这条恢复路径.
                    editor.CompleteCursorRelease();
                }
            }
            if (auto error = ApplyWindowSettings(host, frame))
            {
                if (presentation)
                {
                    static_cast<void>(host.CancelPresentation(presentation->token));
                }
                PrintError(Platform::DescribeHostError(*error));
                return 1;
            }
            // 只记录 CPU 帧就绪状态的变化. 日志写入结果独立于本轮窗口推进结果.
            if (!previousFrame || *previousFrame != frame.hasDrawData)
            {
                static_cast<void>(diagnostics.Write(Core::Severity::Info,
                                                    frame.hasDrawData ? "Editor CPU frame ready" : "Window suspended"));
                previousFrame = frame.hasDrawData;
            }
            if (presentation)
            {
                if (!frame.hasDrawData)
                {
                    static_cast<void>(host.CancelPresentation(presentation->token));
                    PrintError(Core::BoundedText("Editor did not seal a CPU frame for the acquired window target"));
                    return 1;
                }
                // Ready 已证明这一个槽可以覆写. Pending 或失败从未取得以下存储的使用权.
                auto &slot = slots[presentation->token.slotIndex];
                // 这里只应用诊断图的独立预算. 实际共享上传区段由准备阶段向设备预检.
                auto remaining = Renderer::DiagnosticUploadBudget;
                for (const auto &pending : slots)
                {
                    if (&pending != &slot)
                    {
                        remaining -= pending.diagnosticUploadBytes;
                    }
                }
                const auto rendered =
                    RenderFrame(host, editor, view, forward, frame, *presentation, slot, remaining, *commands,
                                diagnostics, statistics, graphPool, editorSeconds, {}, reload,
                                std::exchange(startupShaderFailure, std::nullopt), &picks, &screenshots);
                if (const auto *error = std::get_if<Core::BoundedText>(&rendered))
                {
                    PrintError(*error);
                    return 1;
                }
                // SafeUi 和 Cancelled 都已处理本次取得. 保持同一事件/退休节奏, 不把已处理帧错误当成退出失败.
                const bool uploadPending = std::get<FrameStatus>(rendered) == FrameStatus::UploadPending;
                if (uploadPending)
                {
                    waitKind = HostWaitKind::UploadPending;
                }
                if (uploadPending && !wasUploadPending)
                {
                    static_cast<void>(diagnostics.Write(Core::Severity::Info,
                                                        "Graphics upload backpressure: waiting for retired storage"));
                }
                wasUploadPending = uploadPending;
            }
            else
            {
                // 没有帧槽时仍可推进通知和预热. 有本轮 View 计划后才有完整的发布条件.
                AdvanceFrameShaders(host, forward, statistics, reload, std::exchange(startupShaderFailure, std::nullopt),
                                    false);
                if (host.HasFatalGraphicsError())
                {
                    PrintError(host.FirstGraphicsError().value_or(Core::BoundedText("Fatal Shader preparation")));
                    return 1;
                }
                view.Defer(slotBusy && frame.viewport ? Renderer::ViewSettingReason::SlotPending :
                                                         Renderer::ViewSettingReason::LayoutPending);
            }
            // 帧快照持有的 framebuffer 在原生回收前释放, 以便及时排空被替换目标的删除记录.
            acquired = Platform::PresentationStatus::Suspended;
            // Event 证明槽可复用. 帧临时引用释放后, 在 owner context 零超时收集并排空原生删除队列.
            // 窗口暂停, 槽忙和上传背压都推进回收. 完成观察或删除失败后交显式关闭收拢.
            if (host.HasFatalGraphicsError())
            {
                PrintError(host.FirstGraphicsError().value_or(Core::BoundedText("Fatal after frame submission")));
                return 1;
            }
            // 帧结果已交回. 为本次退休单独捕获首错, 使此前已处理的帧失败不会占用回收诊断.
            const auto errors = host.BeginFrameGraphicsDiagnostics();
            device.RunGarbageCollection();
            if (!errors.IsClear())
            {
                PrintError(host.FirstGraphicsError().value_or(Core::BoundedText("Window Graphics retirement failed")));
                return 1;
            }
            // 包退休后它持有的 FBO 和纹理已可释放, 此时按空闲上限整理池并发布新的占用值.
            graphPool.Collect();
            statistics.PublishPool(graphPool.Statistics());
            // 有限等待把收到的回调留给下一次 poll. 正常, 槽忙及暂停轮次共用这条入口.
            // 记录调用的实际时长. 事件可以提前唤醒宿主, 不能用传入的超时时间代替读数.
            const auto waitStart = std::chrono::steady_clock::now();
            if (auto error = host.WaitForEvents(0.05))
            {
                PrintError(Platform::DescribeHostError(*error));
                return 1;
            }
            statistics.FinishWait(waitKind,
                std::chrono::duration<double>(std::chrono::steady_clock::now() - waitStart).count());
        }
    }

    /// @brief 装配场景和会话. 异常退出也先收拢文档 worker, 再释放资产服务和原生宿主.
    static int RunProduct(Platform::DeviceHost &host, const ResourceLocations &resources,
                          Core::Diagnostics &diagnostics, const StartupOptions &options)
    {
        // 所有帧槽和两种图候选共享一本设备账. View 和 UI 先析构以归还持有, 池随后在宿主关闭前释放.
        Renderer::GraphResourcePool graphPool(*host.GetDevice());
        auto assets = Asset::AssetManager::Create(resources.projectRoot);
        if (const auto *error = std::get_if<Asset::AssetFailure>(&assets))
        {
            PrintError(error->description);
            return 1;
        }
        auto scene = Scene::Scene::Create();
        if (const auto *error = std::get_if<Core::BoundedText>(&scene))
        {
            PrintError(*error);
            return 1;
        }
        auto view = Renderer::View::Create(host.GetInfo().maxTextureSizePixels);
        if (!view)
        {
            PrintError(Core::BoundedText("Cannot allocate the main view identity"));
            return 1;
        }
        auto created = Editor::EditorSession::Create(host, {*host.GetDevice(), resources.editorUiPackage, view->Id()});
        if (const auto *error = std::get_if<Core::BoundedText>(&created))
        {
            PrintError(*error);
            return 1;
        }
        auto &editor = *std::get<std::unique_ptr<Editor::EditorSession>>(created);
        if (auto error = editor.AttachSceneDocument(resources.projectRoot,
                                                   std::get<std::unique_ptr<Scene::Scene>>(std::move(scene)), *view))
        {
            PrintError(*error);
            return 1;
        }
        auto &manager = *std::get<std::unique_ptr<Asset::AssetManager>>(assets);
        const auto info = host.GetInfo();
        // 场景包延迟到首次真实预览才消费. forward 和帧槽在宿主关闭前释放, 已发引用由 RHI 收拢.
        Renderer::ForwardRenderer forward(*host.GetDevice(),
            resources.forward,
            info.maxTextureSizePixels, std::min(info.maxTextureSizePixels, info.maxRenderbufferSizePixels),
            info.uniformBufferOffsetAlignmentBytes);
        Core::BoundedText shaderDevice(info.vendor.View());
        for (const auto component : {info.renderer.View(), info.version.View(), info.shadingLanguageVersion.View()})
        {
            shaderDevice.Append("\n");
            shaderDevice.Append(component);
        }
        forward.SetShaderPreparationLimits(shaderDevice, {.frames = FrameSlotCount});
        std::unique_ptr<Shader::SourceReload> reload;
        // 启动失败只携带诊断. 包集合留在实际推进 Shader 的调用内, 不随渲染循环层层传递.
        std::optional<Shader::Failure> startupShaderFailure;
        if (!options.shaderSourceRoot.empty())
        {
            auto source = Shader::SourceReload::Create(std::filesystem::path(options.shaderSourceRoot),
                                                        resources.projectRoot);
            if (const auto *failure = std::get_if<Shader::Failure>(&source))
            {
                startupShaderFailure = *failure;
            }
            else
            {
                reload = std::get<std::unique_ptr<Shader::SourceReload>>(std::move(source));
            }
        }
        const auto result = RunEditor(host, editor, *view, forward, manager, diagnostics, graphPool, options.pollLimit,
                                      reload.get(), std::move(startupShaderFailure), options.screenTiming);
        // RunEditor 已取消未提交写入, 局部读回和计时对象已析构. 此处收拢源重载和文档, 再停用资产服务.
        // 逻辑引用随后随作用域释放, 未完成的原生访问仍由 RHI 物理包保活到宿主关闭.
        reload.reset();
        editor.ShutdownSceneDocument();
        // 文件作业已收拢, ImGui context 仍然有效. 正常退出时单独报告本机布局的写入结果.
        if (result == 0)
        {
            if (const auto failure = editor.SaveWorkspaceLayout())
            {
                static_cast<void>(diagnostics.Write(Core::Severity::Warning, failure->View()));
            }
        }
        manager.Shutdown();
        return result;
    }
}

// 退出码: 参数错误为 2, 初始化/运行/关闭失败为 1, 帮助或完整正常关闭为 0.
int main(int argc, char **argv)
{
    using namespace Physara;
    auto parsed = Runtime::ParseOptions(argc, argv);
    if (const auto *error = std::get_if<Core::BoundedText>(&parsed))
    {
        Runtime::PrintError(*error);
        return 2;
    }
    const auto &options = std::get<Runtime::StartupOptions>(parsed);
    if (options.help)
    {
        static_cast<void>(std::fwrite(Runtime::Usage.data(), 1, Runtime::Usage.size(), stdout));
        return 0;
    }
    auto diagnosticsResult = Core::Diagnostics::Create();
    if (const auto *error = std::get_if<Core::DiagnosticFailure>(&diagnosticsResult))
    {
        Runtime::PrintError(error->context.description);
        return 1;
    }
    auto diagnostics = std::move(std::get<std::unique_ptr<Core::Diagnostics>>(diagnosticsResult));
    auto creation = Platform::DeviceHost::Create(options.host, *diagnostics);
    if (const auto *error = std::get_if<Platform::HostError>(&creation))
    {
        Runtime::PrintError(Platform::DescribeHostError(*error));
        return 1;
    }
    auto host = std::move(std::get<std::unique_ptr<Platform::DeviceHost>>(creation));
    // Editor, View 和逻辑列表在宿主关闭前释放. 已发 GPU 工作由原物理包保留到设备收拢.
    int exitCode = 0;
    try
    {
        auto located = Runtime::LocateResources();
        if (const auto *error = std::get_if<Core::BoundedText>(&located))
        {
            Runtime::PrintError(*error);
            exitCode = 1;
        }
        else
        {
            exitCode = Runtime::RunProduct(*host, std::get<Runtime::ResourceLocations>(located), *diagnostics, options);
        }
    }
    catch (const std::exception &error)
    {
        Runtime::PrintError(Core::BoundedText(error.what()));
        exitCode = 1;
    }
    catch (...)
    {
        Runtime::PrintError(Core::BoundedText("Unknown runtime failure"));
        exitCode = 1;
    }
    // 诊断 owner 在宿主关闭期间仍可用. 运行错误已先报告, 此处单独记录关闭错误.
    if (auto error = host->Shutdown())
    {
        Runtime::PrintError(Platform::DescribeHostError(*error));
        exitCode = 1;
        // 排空未完成时 owner 和 context 仍存活. 沿宿主协议重试, 保留第一次关闭失败的结果.
        while (error && error->reason == Platform::HostErrorReason::RhiDrainPending)
        {
            error = host->Shutdown();
        }
    }
    return exitCode;
}
