/// @file
/// @brief 唯一产品入口. 先验证全部参数, 再为选定后端装配诊断, 宿主和带空 Scene 的 Editor.
/// 默认 OpenGL. 两个后端共用轮询, UI 封存与事务边界, 显式请求失败时按原后端报告.
/// 设备级 Forward 缓存和有界帧槽分别保有驻留代及本帧 Draw, 同图组织场景, 显示转换与 UI.
/// 继续的输入轮次在取得帧槽前发布 CPU 资产, 场景文件和有效模型实例. 退出按依赖顺序收拢作业.
/// 显式采样复用此循环. 最后一笔合格交换后只轮询在途计时, 宿主关闭后才输出报告.

#include <algorithm>
#include <array>
#include <cassert>
#include <charconv>
#include <chrono>
#include <cstdio>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>

#include <Asset/AssetManager.hpp>
#include <Core/Diagnostics.hpp>
#include <Core/Error.hpp>
#include <Core/FrameArena.hpp>
#include <DeviceHost.hpp>
#include <FolderPicker.hpp>
#include <Renderer/View.hpp>
#include <Scene/Scene.hpp>
#include <Session/EditorSession.hpp>

#include "Resources.hpp"
#include "Benchmark.hpp"
#include "Frame.hpp"
#include "PickReadbacks.hpp"
#include "ScreenshotReadbacks.hpp"

namespace Physara::Runtime
{
    static constexpr std::string_view Usage =
        "Physara - native window and RHI editor runtime\n"
        "Usage: Physara [--help] [--backend=opengl|vulkan] [--hidden] [--width=N] [--height=N] [--poll-limit=N]\n"
        "               [--project=<directory>] [--shader-source-root=<checkout>] [--screen-timing]\n"
        "       Physara [--hidden] [--width=N] [--height=N] --benchmark-scene=Assets/Scenes/<name>.scene.json\n"
        "               --benchmark-warmup=N --benchmark-samples=N --benchmark-vsync=0|1\n"
        "Both modes accept --project=<absolute local project directory or its Assets folder>.\n"
        "Default: source project for development builds, bundled project for installations.\n"
        "Project selection is independent of --shader-source-root.\n"
        "Benchmark frame counts are 1..10000. Reports use UTF-8 JSON on stdout.\n"
        "Dimensions are unsigned 32-bit logical units. Poll limit is a positive unsigned 64-bit value.\n"
        "OpenGL is the default. Vulkan requires a compatible device and presentation surface.\n"
        "Visible editors start maximized unless --width or --height is supplied.\n"
        "Hidden and benchmark runs keep windowed sizing. Omitted dimensions default to 1280 x 720.\n"
        "Visible and hidden modes use the same editor session and selected graphics device.\n"
        "Renderable frames compose the editor through RHI and present the window color.\n";

    /// @brief 通过语法验证的启动配置. 源码根借用 argv 至装配完成, 窗口尺寸由宿主进一步检查.
    struct StartupOptions
    {
        Platform::HostDesc host{.presentationSlotCount = FrameSlotCount};
        // 按宿主成功发布的输入批次数计数, 与资产发布数量无关; 空值表示由窗口关闭请求决定退出时机.
        std::optional<std::uint64_t> pollLimit;
        std::wstring_view shaderSourceRoot; ///< 借用 Windows 原生参数, 仅供冷路径装配.
        // 仅保留语法合法的显式目录. 请求帮助时不解析默认项目或核对实际目录.
        std::optional<std::filesystem::path> project;
        std::optional<BenchmarkOptions> benchmark;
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

    /// @brief 将 Windows 参数严格转换为 UTF-8, 供选项解析, 诊断和报告. 文件路径继续使用原生宽字符.
    static std::optional<std::string> Utf8Argument(std::wstring_view argument)
    {
        if (argument.empty())
        {
            return std::string{};
        }
        // Win32 整条命令行最多 32,767 个 UTF-16 单元.
        const auto size = static_cast<int>(argument.size());
        const auto bytes = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, argument.data(), size,
                                               nullptr, 0, nullptr, nullptr);
        if (bytes == 0)
        {
            return std::nullopt;
        }
        std::string text(bytes, '\0');
        if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, argument.data(), size, text.data(), bytes,
                                nullptr, nullptr) != bytes)
        {
            return std::nullopt;
        }
        return text;
    }

    // 逐项拒绝未知/重复参数; help 仍须通过整批语法检查, 宿主负责尺寸的原生范围约束.
    static std::variant<StartupOptions, Core::BoundedText> ParseOptions(int argc, wchar_t **argv)
    {
        // 每种选项占一位以拒绝重复. wmain 在整批参数通过后才解释 help 或创建原生状态.
        StartupOptions options;
        std::optional<Editor::SceneDocumentPath> scene;
        std::string requestedScene;
        std::optional<std::string> requestedProject;
        std::uint32_t warmup = 0, samples = 0;
        bool vsync = false;
        constexpr unsigned sceneOption = 1u << 7, warmupOption = 1u << 8;
        constexpr unsigned samplesOption = 1u << 9, vsyncOption = 1u << 10;
        constexpr auto benchmarkOptions = sceneOption | warmupOption | samplesOption | vsyncOption;
        constexpr unsigned widthOption = 4, heightOption = 8;
        unsigned seen = 0;
        for (int index = 1; index < argc; ++index)
        {
            const std::wstring_view native(argv[index]);
            const auto utf8 = Utf8Argument(native);
            if (!utf8)
            {
                return Core::BoundedText("Startup option contains invalid UTF-16");
            }
            const std::string_view argument(*utf8);
            unsigned bit = 0;
            bool valid = true;
            if (argument == "--help")
            {
                bit = 1;
                options.help = true;
            }
            else if (argument.starts_with("--backend="))
            {
                bit = 1u << 11;
                const auto backend = argument.substr(10);
                valid = backend == "opengl" || backend == "vulkan";
                options.host.backend = backend == "vulkan" ? Platform::GraphicsBackend::Vulkan :
                                                              Platform::GraphicsBackend::OpenGL;
            }
            else if (argument == "--hidden")
            {
                bit = 2;
                options.host.visible = false;
            }
            else if (argument.starts_with("--width="))
            {
                bit = widthOption;
                valid = ParseUnsigned(argument.substr(8), options.host.clientWidthLogical);
            }
            else if (argument.starts_with("--height="))
            {
                bit = heightOption;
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
            else if (argument.starts_with("--project="))
            {
                bit = 1u << 12;
                constexpr auto prefix = std::string_view("--project=");
                options.project.emplace(native.substr(prefix.size()));
                valid = Core::ProjectRoot::ValidPath(*options.project);
                requestedProject.emplace(argument.substr(prefix.size()));
            }
            else if (argument.starts_with("--shader-source-root="))
            {
                bit = 32;
                options.shaderSourceRoot = native.substr(std::string_view("--shader-source-root=").size());
                valid = !options.shaderSourceRoot.empty();
            }
            else if (argument.starts_with("--benchmark-scene="))
            {
                bit = sceneOption;
                // 选项前缀只含 ASCII, 在两种编码中的长度相同. 文件名取原生宽字符, 报告自持 UTF-8 原文.
                constexpr auto prefix = std::string_view("--benchmark-scene=");
                auto path = Editor::SceneDocumentPath::Parse(std::filesystem::path(native.substr(prefix.size())));
                if (const auto *failure = std::get_if<Core::ResourceFailure>(&path))
                {
                    Core::BoundedText error("Invalid --benchmark-scene: ");
                    error.Append(failure->description.View());
                    return error;
                }
                scene.emplace(std::get<Editor::SceneDocumentPath>(std::move(path)));
                requestedScene.assign(argument.substr(prefix.size()));
            }
            else if (argument.starts_with("--benchmark-warmup="))
            {
                bit = warmupOption;
                valid = ParseUnsigned(argument.substr(std::string_view("--benchmark-warmup=").size()), warmup)
                    && warmup >= 1 && warmup <= MaxBenchmarkFrames;
            }
            else if (argument.starts_with("--benchmark-samples="))
            {
                bit = samplesOption;
                valid = ParseUnsigned(argument.substr(std::string_view("--benchmark-samples=").size()), samples)
                    && samples >= 1 && samples <= MaxBenchmarkFrames;
            }
            else if (argument.starts_with("--benchmark-vsync="))
            {
                bit = vsyncOption;
                const auto value = argument.substr(std::string_view("--benchmark-vsync=").size());
                valid = value == "0" || value == "1";
                vsync = value == "1";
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
        if ((seen & benchmarkOptions) != 0)
        {
            // 整组生效后才修改宿主设置. 测量会话独占停止条件和标准输出, 并固定使用已部署的包.
            if ((seen & benchmarkOptions) != benchmarkOptions)
            {
                return Core::BoundedText("Benchmark requires scene, warmup, samples and VSync options together");
            }
            if (options.pollLimit || options.screenTiming || !options.shaderSourceRoot.empty())
            {
                return Core::BoundedText("Benchmark cannot be combined with poll-limit, screen-timing or shader-source-root");
            }
            options.host.vsync = vsync;
            options.benchmark.emplace(BenchmarkOptions{std::move(*scene), std::move(requestedScene), warmup, samples,
                                                        vsync, std::move(requestedProject)});
        }
        // 显式传入缺省宽或高也表示窗口化. 采样有独立的停止条件和固定的尺寸语义.
        options.host.startMaximized = options.host.visible && !options.benchmark &&
                                      (seen & (widthOption | heightOption)) == 0;
        return options;
    }

    // 最后退路只向 stderr 写有界正文, 不依赖诊断设施已成功构造.
    static void PrintError(const Core::BoundedText &text) noexcept
    {
        // 输出不是错误形成的前置; stderr 失败时仍保留原来的进程结果.
        static_cast<void>(std::fwrite(text.View().data(), 1, text.View().size(), stderr));
        static_cast<void>(std::fwrite("\n", 1, 1, stderr));
    }

    /// @brief 诊断保留运行期首错, 再沿产品原有 stderr 和退出码路径交付.
    static int RuntimeFailure(Benchmark *benchmark, const Core::BoundedText &error) noexcept
    {
        if (benchmark)
        {
            benchmark->Fail(error);
        }
        PrintError(error);
        return 1;
    }

    /// @brief 仅轮询已登记的测量区间. 在宿主仍有效时保持有限事件等待, 由正常关闭处理剩余 GPU 寿命.
    static int SettleBenchmark(Platform::DeviceHost &host, FrameStatistics &statistics, Benchmark &benchmark)
    {
        benchmark.BeginSettlement();
        // 此后不再取得呈现目标. 时限只约束测量结果的等待, GPU 资源退休仍须遵守宿主关闭协议.
        using Clock = std::chrono::steady_clock;
        const auto deadline = Clock::now() + std::chrono::seconds(2);
        while (benchmark.HasPendingGpu() && Clock::now() < deadline)
        {
            const auto polled = host.PollEvents();
            if (const auto *error = std::get_if<Platform::HostError>(&polled))
            {
                return RuntimeFailure(&benchmark, Platform::DescribeHostError(*error));
            }
            if (std::get<Platform::HostFrameInput>(polled).window.closeRequested)
            {
                return RuntimeFailure(&benchmark, Core::BoundedText("Benchmark window was closed during GPU settlement"));
            }
            static_cast<void>(host.BeginFrameGraphicsDiagnostics());
            statistics.Poll(host);
            benchmark.ResolveGpu(statistics);
            if (host.HasFatalGraphicsError())
            {
                return RuntimeFailure(&benchmark,
                    host.FirstGraphicsError().value_or(Core::BoundedText("Fatal benchmark timing query")));
            }
            const auto remaining = std::chrono::duration<double>(deadline - Clock::now()).count();
            if (benchmark.HasPendingGpu() && remaining > 0)
            {
                if (const auto error = host.WaitForEvents(std::min(remaining, 0.005)))
                {
                    return RuntimeFailure(&benchmark, Platform::DescribeHostError(*error));
                }
            }
        }
        benchmark.CompleteSettlement();
        return 0;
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

    // 交互模式下, 轮询上限和干净文档在发布前结束, 匹配的保存回执在取得前结束,
    // 放弃修改由 UI 返回, 此时可能已取得窗口目标. 暂停和槽忙仍推进文件作业及非阻塞回收.
    // 固定采样在文件发布后检查本轮条件, 由主路实际交换推进进度. 关闭请求会中断采样.
    static int RunEditor(Platform::DeviceHost &host, Editor::EditorSession &editor, Renderer::View &view,
                         Renderer::ForwardRenderer &forward, std::unique_ptr<Asset::AssetManager> &assets,
                         Core::Diagnostics &diagnostics,
                         Renderer::GraphResourcePool &graphPool, std::optional<std::uint64_t> pollLimit,
                         Shader::SourceReload *reload, std::optional<Shader::Failure> startupShaderFailure, bool screenTiming,
                         Benchmark *benchmark)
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
            return RuntimeFailure(benchmark, Core::BoundedText("Cannot create the product Graphics list"));
        }
        // 统计跨轮持有有界快照与查询. Debug 构图的临时值另用当前线程栈.
        const auto statisticsOwner = std::make_unique<FrameStatistics>(host, screenTiming ? stdout : nullptr);
        auto &statistics = *statisticsOwner;
        // 守卫最后构造, 先于计时器的末次轮询和截图队列的阻塞析构执行.
        const StopFileWritesOnExit stopFileWrites{editor, screenshots};
        bool pickProject = false;
        for (;;)
        {
            if (host.HasFatalGraphicsError())
            {
                return RuntimeFailure(benchmark,
                    host.FirstGraphicsError().value_or(Core::BoundedText("Fatal graphics diagnostic")));
            }
            // 上轮已交还呈现目标. 在新输入借用前消费定位路径, 避免 Shell 操作打断录制或重复执行.
            screenshots.ShowRequestedFile();
            if (std::exchange(pickProject, false))
            {
                // 弹窗中收到的回调留给随后一次轮询. 取消和失败同样要让会话丢弃这批交互.
                editor.ReceiveProjectChoice(Platform::ChooseProjectDirectory(host), view);
            }
            auto polled = host.PollEvents();
            if (const auto *error = std::get_if<Platform::HostError>(&polled))
            {
                return RuntimeFailure(benchmark, Platform::DescribeHostError(*error));
            }
            // 计数取自宿主发布, Wait 中到达的回调并入下一批. 先判退出可避免额外推进一帧.
            const auto &input = std::get<Platform::HostFrameInput>(polled);
            if (pollLimit && input.sequence >= *pollLimit)
            {
                return 0;
            }
            if (input.window.closeRequested)
            {
                if (benchmark)
                {
                    return RuntimeFailure(benchmark, Core::BoundedText("Benchmark window was closed before completion"));
                }
                if (editor.RequestWindowClose(view))
                {
                    return 0;
                }
                // 未保存的文档还要显示关闭提示. 撤销当前原生关闭标记, 保留本批输入快照中的原始意图.
                const Platform::HostRequest clearClose = Platform::SetCloseRequested{false};
                if (const auto error = host.ApplyDeferredRequests(std::span(&clearClose, 1)))
                {
                    return RuntimeFailure(benchmark, Platform::DescribeHostError(*error));
                }
            }
            // 此时设备仍可借用且尚未打开新录制. 上一提交的计时若已可读, 本轮布局即可显示.
            static_cast<void>(host.BeginFrameGraphicsDiagnostics());
            statistics.Poll(host);
            if (benchmark)
            {
                // 新一轮可能一次交回多笔旧票据, 在下一次 Poll 重用回执区之前逐项配对.
                benchmark->ResolveGpu(statistics);
            }
            if (host.HasFatalGraphicsError())
            {
                return RuntimeFailure(benchmark,
                    host.FirstGraphicsError().value_or(Core::BoundedText("Fatal timing query")));
            }
            // 打开文档可能依赖本轮就绪的资产. 文件回执若批准退出, 后面不再取得目标或等待事件.
            // 先结算原服务的完成包. 文档推进可同时换掉 Scene 和资产服务, 后续消费者须重取借用.
            assets->PublishCompleted();
            if (editor.AdvanceSceneDocument(assets, view))
            {
                return 0;
            }
            // 挂起时宿主仍需非阻塞回收已提交和已取消的窗口槽. 取得也可能重建交换链, 随后再核对模式.
            auto acquired = AcquireFrame(host, nextSlot);
            if (const auto *error = std::get_if<Platform::HostError>(&acquired))
            {
                return RuntimeFailure(benchmark, Platform::DescribeHostError(*error));
            }
            const auto *presentation = std::get_if<Platform::PresentationFrame>(&acquired);
            if (benchmark)
            {
                // AdvanceSceneDocument 可以整体替换 Scene. 在发布后重取借用, 使摘要与活动文档配对.
                const auto &scene = *editor.ActiveScene();
                benchmark->BeginRound(input, host.GetWindowSettings(), scene, view);
                if (!benchmark->Failure() && !benchmark->HasDocument())
                {
                    const auto document = editor.SceneStatus(view);
                    assert(document);
                    benchmark->ObserveDocument(*document, scene, view, editor.UiProgramContent());
                }
                if (benchmark->Failure())
                {
                    if (presentation)
                    {
                        static_cast<void>(host.CancelPresentation(presentation->token));
                    }
                    return RuntimeFailure(benchmark, *benchmark->Failure());
                }
            }
            const auto *status = std::get_if<Platform::PresentationStatus>(&acquired);
            const bool slotBusy = status && *status == Platform::PresentationStatus::Retry;
            if (slotBusy && !wasSlotBusy)
            {
                static_cast<void>(diagnostics.Write(Core::Severity::Info, "FrameSlot backpressure: all 3 slots pending"));
            }
            wasSlotBusy = slotBusy;
            using Editor::HostWaitKind;
            // 无目标时区分整窗等待, 三槽繁忙与挂起. 取得后的上传背压另在 RenderFrame 返回时登记.
            auto waitKind = presentation ? HostWaitKind::Pacing :
                slotBusy ? HostWaitKind::SlotBusy :
                status && *status == Platform::PresentationStatus::WindowPending ? HostWaitKind::WindowPending :
                                                                                   HostWaitKind::Suspended;
            statistics.BeginIteration(input.sequence, waitKind);
            std::optional<FrameStatus> frameResult;
            statistics.PublishReadbacks(picks.Statistics(), screenshots.Statistics());

            // CPU 仍在槽忙时推进. Advance 封存 UI 并应用领域编辑, 窗口请求随后在录制前处理.
            const auto screenshotStatus = screenshots.Snapshot();
            const auto *windowSettings = host.GetWindowSettings();
            const auto startUi = std::chrono::steady_clock::now();
            static_cast<void>(host.BeginFrameGraphicsDiagnostics());
            const auto frame = editor.Advance(input, &view, windowSettings, assets.get(), &statistics.Snapshot(),
                                              &screenshotStatus);
            if (host.HasFatalGraphicsError())
            {
                return RuntimeFailure(benchmark,
                    host.FirstGraphicsError().value_or(Core::BoundedText("Fatal UI preparation")));
            }
            pickProject = frame.pickProject;
            if (frame.closeWindow)
            {
                // 已接受放弃, 先撤销可取消写入. 尚未打开列表, 正常取得可直接归还, 槽忙时没有 token.
                stopFileWrites.Stop();
                if (presentation)
                {
                    if (const auto error = host.CancelPresentation(presentation->token))
                    {
                        return RuntimeFailure(benchmark, Platform::DescribeHostError(*error));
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
                return RuntimeFailure(benchmark,
                    host.FirstGraphicsError().value_or(Core::BoundedText("Fatal viewport pick readback")));
            }
            // 先核对旧列表上的定位和取消, 再推进读回. 无槽时仍处理失效和完成, 有槽时才会实际选源.
            screenshots.Advance(host, input.window, windowSettings ? windowSettings->window : Platform::WindowId{},
                                editor.ActiveScene(), view, frame.viewport, frame.screenshots);
            if (host.HasFatalGraphicsError())
            {
                return RuntimeFailure(benchmark,
                    host.FirstGraphicsError().value_or(Core::BoundedText("Fatal screenshot readback")));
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
                    return RuntimeFailure(benchmark,
                        host.FirstGraphicsError().value_or(Core::BoundedText("Fatal timing preparation")));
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
                    // 输入发布后到捕获生效前可能失焦. 已收拢光标时由下一次输入发布终止手势.
                    const bool rejectedCapture = cursor && cursor->mode == Platform::CursorMode::Relative &&
                        error->reason == Platform::HostErrorReason::RequestRejected && !error->cleanupError;
                    if (!rejectedCapture)
                    {
                        if (presentation)
                        {
                            static_cast<void>(host.CancelPresentation(presentation->token));
                        }
                        return RuntimeFailure(benchmark, Platform::DescribeHostError(*error));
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
                return RuntimeFailure(benchmark, Platform::DescribeHostError(*error));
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
                    return RuntimeFailure(benchmark,
                        Core::BoundedText("Editor did not seal a CPU frame for the acquired window target"));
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
                                std::exchange(startupShaderFailure, std::nullopt), benchmark ? nullptr : &picks,
                                benchmark ? nullptr : &screenshots, benchmark);
                if (const auto *error = std::get_if<Core::BoundedText>(&rendered))
                {
                    return RuntimeFailure(benchmark, *error);
                }
                // SafeUi 和 Cancelled 都已处理本次取得. 保持同一事件/退休节奏, 不把已处理帧错误当成退出失败.
                if (slot.discardRecording)
                {
                    // 取消只归还窗口取得. 先销毁旧验证列表和未提交包, 再为下一帧申请新的即时列表.
                    commands.Reset();
                    commands = device.CreateCommandList();
                    slot.diagnosticUploadBytes = 0;
                    slot.bindings.Reset();
                    if (!commands || host.HasFatalGraphicsError())
                    {
                        return RuntimeFailure(benchmark, Core::BoundedText("Cannot replace discarded recording"));
                    }
                }
                frameResult = std::get<FrameStatus>(rendered);
                const bool uploadPending = frameResult == FrameStatus::UploadPending;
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
                if (benchmark)
                {
                    benchmark->ObserveRejection(view, statistics.Snapshot());
                }
            }
            else
            {
                // 没有帧槽时仍可推进通知和预热. 有本轮 View 计划后才有完整的发布条件.
                AdvanceFrameShaders(host, forward, statistics, reload, std::exchange(startupShaderFailure, std::nullopt),
                                    false);
                if (host.HasFatalGraphicsError())
                {
                    return RuntimeFailure(benchmark,
                        host.FirstGraphicsError().value_or(Core::BoundedText("Fatal Shader preparation")));
                }
                view.Defer(slotBusy && frame.viewport ? Renderer::ViewSettingReason::SlotPending :
                                                         Renderer::ViewSettingReason::LayoutPending);
            }
            // 先释放本轮取得快照持有的纹理和可选 framebuffer. 在途原生访问仍由提交包和宿主各自保护.
            acquired = Platform::PresentationStatus::Suspended;
            // 无法绘制时也轮询 RHI 完成. 完成观察或删除失败后停止分配, 由显式关闭继续收拢.
            if (host.HasFatalGraphicsError())
            {
                return RuntimeFailure(benchmark,
                    host.FirstGraphicsError().value_or(Core::BoundedText("Fatal after frame submission")));
            }
            // 帧结果已交回. 为本次退休单独捕获首错, 使此前已处理的帧失败不会占用回收诊断.
            const auto errors = host.BeginFrameGraphicsDiagnostics();
            device.RunGarbageCollection();
            if (!errors.IsClear())
            {
                return RuntimeFailure(benchmark,
                    host.FirstGraphicsError().value_or(Core::BoundedText("Window Graphics retirement failed")));
            }
            // Vulkan 按已观察的渲染前缀解除短期引用, 不依赖重新取得旧代. 呈现同步对象仍由宿主保管.
            // GL 继续由同槽取得时的 Event 查询确认复用, 此处没有可用的完成前缀.
            const auto completed = host.CompletedGraphics();
            for (auto &slot : slots)
            {
                if (slot.lastSubmission && slot.lastSubmission <= completed)
                {
                    slot.bindings.Reset();
                    slot.arena.Reset();
                    slot.diagnosticUploadBytes = 0;
                    slot.lastSubmission = 0;
                }
            }
            graphPool.Collect();
            statistics.PublishPool(graphPool.Statistics());
            if (benchmark && (benchmark->Failure() || benchmark->ReadyToSettle()))
            {
                // 末轮也保留取得和呈现结果. 它没有执行下方的节奏等待, 不应添加零秒等待样本.
                benchmark->FinishRound(frameResult, waitKind, std::nullopt);
                if (benchmark->Failure())
                {
                    return RuntimeFailure(benchmark, *benchmark->Failure());
                }
                return SettleBenchmark(host, statistics, *benchmark);
            }
            // 有限等待把收到的回调留给下一次 poll. 正常, 槽忙及暂停轮次共用这条入口.
            // 记录调用的实际时长. 事件可以提前唤醒宿主, 不能用传入的超时时间代替读数.
            const auto waitStart = std::chrono::steady_clock::now();
            if (auto error = host.WaitForEvents(0.05))
            {
                return RuntimeFailure(benchmark, Platform::DescribeHostError(*error));
            }
            const auto waited = std::chrono::duration<double>(std::chrono::steady_clock::now() - waitStart).count();
            statistics.FinishWait(waitKind, waited);
            if (benchmark)
            {
                benchmark->FinishRound(frameResult, waitKind, waited);
            }
        }
    }

    /// @brief 先解析唯一请求, 无默认项目时仍允许可见用户主动重选. 自动运行不会等待原生对话框.
    static std::variant<Core::ProjectRoot, Core::BoundedText>
    OpenStartupProject(Platform::DeviceHost &host, const ResourceLocations &resources,
                       const StartupOptions &options, Benchmark *benchmark)
    {
        // 默认信息只描述项目根. 仅用户显式提供的路径允许按直属 Assets 解释.
        auto path = options.project;
        std::string_view source = "explicit";
        bool selection = path.has_value();
        Core::BoundedText reason;
        if (!path)
        {
            auto result = ReadDefaultProject(resources);
            if (auto *config = std::get_if<DefaultProject>(&result))
            {
                path = std::move(config->path);
                source = config->source;
            }
            else
            {
                reason = std::get<Core::BoundedText>(result);
            }
        }
        for (;;)
        {
            if (path)
            {
                auto opened = Core::ProjectRoot::Open(*path, selection);
                auto *root = std::get_if<Core::ProjectRoot>(&opened);
                if (benchmark)
                {
                    // 此时来源已知. 根未通过核对时仍保留请求, 不把它当作本次实际访问的目录.
                    benchmark->IdentifyProject(source, root);
                }
                if (root)
                {
                    return std::move(*root);
                }
                reason = std::get<Core::ResourceFailure>(opened).description;
                reason.Append(": ");
                reason.Append(Utf8Argument(path->native()).value_or("invalid directory"));
            }
            if (benchmark || !options.host.visible || options.pollLimit ||
                !Platform::RetryProjectDirectory(host, reason))
            {
                return reason;
            }
            auto picked = Platform::ChooseProjectDirectory(host);
            if (auto *directory = std::get_if<std::filesystem::path>(&picked))
            {
                path = std::move(*directory);
                selection = true;
            }
            else
            {
                if (const auto *failure = std::get_if<Core::BoundedText>(&picked))
                {
                    return *failure;
                }
                return reason;
            }
        }
    }

    /// @brief 装配场景和会话. 异常退出也先收拢文档 worker, 再释放资产服务和原生宿主.
    static int RunProduct(Platform::DeviceHost &host, const ResourceLocations &resources,
                          Core::Diagnostics &diagnostics, const StartupOptions &options, Benchmark *benchmark)
    {
        // 所有帧槽和两种图候选共享一本设备账. View 和 UI 先析构以归还持有, 池随后在宿主关闭前释放.
        Renderer::GraphResourcePool graphPool(*host.GetDevice());
        auto project = OpenStartupProject(host, resources, options, benchmark);
        if (const auto *error = std::get_if<Core::BoundedText>(&project))
        {
            return RuntimeFailure(benchmark, *error);
        }
        auto assets = Asset::AssetManager::Create(std::get<Core::ProjectRoot>(std::move(project)));
        if (const auto *error = std::get_if<Asset::AssetFailure>(&assets))
        {
            return RuntimeFailure(benchmark, error->description);
        }
        auto scene = Scene::Scene::Create();
        if (const auto *error = std::get_if<Core::BoundedText>(&scene))
        {
            return RuntimeFailure(benchmark, *error);
        }
        auto view = Renderer::View::Create(host.GetInfo().maxTextureSizePixels);
        if (!view)
        {
            return RuntimeFailure(benchmark, Core::BoundedText("Cannot allocate the main view identity"));
        }
        // 隐藏只改变窗口可见性. 只有固定采样才隔离本机布局和交互输入, 两种模式都走正式合成.
        const auto mode = benchmark ? Editor::WorkspaceMode::Fixed : Editor::WorkspaceMode::Interactive;
        // 图标属于当前程序副本, 其查找独立于可编辑文档的项目根.
        const Editor::UiIconSource icons{resources.directory / "Resources/Editor", diagnostics};
        auto created = Editor::EditorSession::Create(
            host, {*host.GetDevice(), resources.editorUiPackage, view->Id(), &icons}, mode);
        if (const auto *error = std::get_if<Core::BoundedText>(&created))
        {
            return RuntimeFailure(benchmark, *error);
        }
        auto &editor = *std::get<std::unique_ptr<Editor::EditorSession>>(created);
        auto &manager = std::get<std::unique_ptr<Asset::AssetManager>>(assets);
        if (auto error = editor.AttachSceneDocument(manager->Root(),
                                                   std::get<std::unique_ptr<Scene::Scene>>(std::move(scene)), *view,
                                                   options.host.visible && !benchmark))
        {
            return RuntimeFailure(benchmark, *error);
        }
        if (benchmark)
        {
            // 沿编辑器的异步 Open 入口恢复相机和画质. 此处只提交意图, 完成由 RunEditor 观察.
            view->RequestPreview(Renderer::PreviewMode::PhysicalLighting);
            const Editor::SceneFileRequest request{Editor::SceneFileAction::Open, editor.ActiveScene()->Id(),
                benchmark->Options().scene, std::nullopt};
            if (const auto error = editor.RequestSceneFile(request, *view))
            {
                return RuntimeFailure(benchmark, *error);
            }
        }
        const auto info = host.GetInfo();
        // 场景包延迟到首次真实预览才消费. forward 和帧槽在宿主关闭前释放, 已发引用由 RHI 收拢.
        // 设备级 Renderer 保有完整包路径表, 与单帧构图的临时存储各有寿命.
        auto forward = std::make_unique<Renderer::ForwardRenderer>(*host.GetDevice(),
            resources.forward,
            info.maxTextureSizePixels, std::min(info.maxTextureSizePixels, info.maxRenderbufferSizePixels),
            info.uniformBufferOffsetAlignmentBytes);
        Core::BoundedText shaderDevice(info.vendor.View());
        for (const auto component : {info.renderer.View(), info.version.View(), info.shadingLanguageVersion.View()})
        {
            shaderDevice.Append("\n");
            shaderDevice.Append(component);
        }
        forward->SetShaderPreparationLimits(shaderDevice, {.frames = FrameSlotCount});
        std::unique_ptr<Shader::SourceReload> reload;
        // 启动失败只携带诊断. 包集合留在实际推进 Shader 的调用内, 不随渲染循环层层传递.
        std::optional<Shader::Failure> startupShaderFailure;
        if (!options.shaderSourceRoot.empty())
        {
            auto source = Shader::SourceReload::Create(std::filesystem::path(options.shaderSourceRoot),
                                                        resources.directory);
            if (const auto *failure = std::get_if<Shader::Failure>(&source))
            {
                startupShaderFailure = *failure;
            }
            else
            {
                reload = std::get<std::unique_ptr<Shader::SourceReload>>(std::move(source));
            }
        }
        const auto result = RunEditor(host, editor, *view, *forward, manager, diagnostics, graphPool, options.pollLimit,
                                      reload.get(), std::move(startupShaderFailure), options.screenTiming, benchmark);
        // RunEditor 已取消未提交写入, 局部读回和计时对象已析构. 此处收拢源重载和文档, 再停用资产服务.
        // 逻辑引用随后随作用域释放, 未完成的原生访问仍由 RHI 物理包保活到宿主关闭.
        reload.reset();
        editor.ShutdownSceneDocument();
        // 文件作业已收拢, ImGui context 仍然有效. 正常退出时单独报告本机布局的写入结果.
        if (result == 0 && !benchmark)
        {
            if (const auto failure = editor.SaveWorkspaceLayout())
            {
                static_cast<void>(diagnostics.Write(Core::Severity::Warning, failure->View()));
            }
        }
        manager->Shutdown();
        return result;
    }

    /// @brief 进程完成原 owner 退出后才写一份报告. 输出错误沿 stderr 交付.
    static int FinishRun(Benchmark *benchmark, int exitCode) noexcept
    {
        if (!benchmark)
        {
            return exitCode;
        }
        if (exitCode == 0 && !benchmark->Succeeded())
        {
            exitCode = RuntimeFailure(benchmark, Core::BoundedText("Benchmark exited before completing its samples"));
        }
        try
        {
            if (const auto failure = benchmark->WriteReport())
            {
                return RuntimeFailure(benchmark, *failure);
            }
        }
        catch (const std::exception &error)
        {
            return RuntimeFailure(benchmark, Core::BoundedText(error.what()));
        }
        return exitCode;
    }
}

// MSVC CRT 使用 wmain 交付原生 UTF-16 参数. 参数错误为 2, 运行或关闭失败为 1, 成功为 0.
int wmain(int argc, wchar_t **argv)
{
    using namespace Physara;
    std::variant<Runtime::StartupOptions, Core::BoundedText> parsed;
    try
    {
        parsed = Runtime::ParseOptions(argc, argv);
    }
    catch (const std::exception &error)
    {
        return Runtime::RuntimeFailure(nullptr, Core::BoundedText(error.what()));
    }
    if (const auto *error = std::get_if<Core::BoundedText>(&parsed))
    {
        Runtime::PrintError(*error);
        return 2;
    }
    auto &options = std::get<Runtime::StartupOptions>(parsed);
    if (options.help)
    {
        static_cast<void>(std::fwrite(Runtime::Usage.data(), 1, Runtime::Usage.size(), stdout));
        return 0;
    }
    std::unique_ptr<Runtime::Benchmark> sampling;
    if (options.benchmark)
    {
        try
        {
            sampling = std::make_unique<Runtime::Benchmark>(std::move(*options.benchmark), options.host);
        }
        catch (const std::exception &error)
        {
            return Runtime::RuntimeFailure(nullptr, Core::BoundedText(error.what()));
        }
    }
    auto *benchmark = sampling.get();
    auto diagnosticsResult = Core::Diagnostics::Create();
    if (const auto *error = std::get_if<Core::DiagnosticFailure>(&diagnosticsResult))
    {
        return Runtime::FinishRun(benchmark, Runtime::RuntimeFailure(benchmark, error->context.description));
    }
    auto diagnostics = std::move(std::get<std::unique_ptr<Core::Diagnostics>>(diagnosticsResult));
    static_cast<void>(diagnostics->Write(Core::Severity::Info,
        options.host.backend == Platform::GraphicsBackend::Vulkan ? "Selected backend: Vulkan" :
                                                                   "Selected backend: OpenGL"));
    auto creation = Platform::DeviceHost::Create(options.host, *diagnostics);
    if (const auto *error = std::get_if<Platform::HostError>(&creation))
    {
        Core::BoundedText reason(options.host.backend == Platform::GraphicsBackend::Vulkan ? "Vulkan: " : "OpenGL: ");
        reason.Append(Platform::DescribeHostError(*error).View());
        return Runtime::FinishRun(benchmark, Runtime::RuntimeFailure(benchmark, reason));
    }
    auto host = std::move(std::get<std::unique_ptr<Platform::DeviceHost>>(creation));
    // Editor, View 和逻辑列表在宿主关闭前释放. 已发 GPU 工作由原物理包保留到设备收拢.
    int exitCode = 0;
    try
    {
        if (benchmark)
        {
            benchmark->IdentifyHost(host->GetInfo());
        }
        auto located = Runtime::LocateResources();
        if (const auto *error = std::get_if<Core::BoundedText>(&located))
        {
            exitCode = Runtime::RuntimeFailure(benchmark, *error);
        }
        else
        {
            const auto &resources = std::get<Runtime::ResourceLocations>(located);
            if (benchmark)
            {
                benchmark->IdentifyBuild(resources);
            }
            exitCode = benchmark && benchmark->Failure() ? Runtime::RuntimeFailure(benchmark, *benchmark->Failure()) :
                Runtime::RunProduct(*host, resources, *diagnostics, options, benchmark);
        }
    }
    catch (const std::exception &error)
    {
        exitCode = Runtime::RuntimeFailure(benchmark, Core::BoundedText(error.what()));
    }
    catch (...)
    {
        exitCode = Runtime::RuntimeFailure(benchmark, Core::BoundedText("Unknown runtime failure"));
    }
    // 关闭可能需要多次收拢. 在 IsStopped 前保留宿主与诊断, 防止原生环境先于仍被引用的对象销毁.
    auto shutdown = host->Shutdown();
    if (shutdown && !host->IsStopped())
    {
        do
        {
            if (options.host.backend != Platform::GraphicsBackend::Vulkan ||
                shutdown->reason != Platform::HostErrorReason::RhiDrainPending || shutdown->cleanupError)
            {
                exitCode = Runtime::RuntimeFailure(benchmark, Platform::DescribeHostError(*shutdown));
            }
            if (benchmark)
            {
                benchmark->CountShutdownRetry();
            }
            shutdown = host->Shutdown();
        }
        while (shutdown && !host->IsStopped());
    }
    if (shutdown)
    {
        exitCode = Runtime::RuntimeFailure(benchmark, Platform::DescribeHostError(*shutdown));
    }
    if (benchmark)
    {
        // 运行首因已由 RuntimeFailure 保留. 此处同时报告宿主终态和最后一次关闭的结果.
        benchmark->ObserveShutdown(host->IsStopped(), shutdown);
    }
    return Runtime::FinishRun(benchmark, exitCode);
}
