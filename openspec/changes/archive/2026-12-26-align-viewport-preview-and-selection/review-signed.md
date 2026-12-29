# Code Review

[当前工作](../../../../Docs/Iteration.md#current-stage) · [审查规范](../../../../.agents/skills/physara-review/SKILL.md) · [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) · [调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)

<a id="handoff"></a>
## 本轮交接

| 项目 | 记录 |
|---|---|
| 状态、轮次与下一责任人 | 2026-12-26 · **B2 已签收代码正确性与注释可读性**。[CR-001](#cr-001) 至 [CR-003](#cr-003) 均已复核关闭。下一步由维护者调度 A 按[任务交接](tasks.md#b2)执行 8.1，核对签收输入并最终验证。 |
| 完整任务编号、change 与审查边界 | [I01-D02-T01](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t01) · [align-viewport-preview-and-selection](proposal.md) 的六份增量。仅主视口预览、图例、命中与选择、叠加和取景。维护者授权 A 决定[冷加载首击的等待行为](design.md#cold-pick)。 |
| A / B 会话及候选版本 | Agent-B · `I01-D02-T01-B2` 签收 [A2 加 B2 注释](#b2-signoff)。Agent-A 本次交回 **`I01-D02-T01-A2`**。前一轮为 Agent-B · `I01-D02-T01-B1` 首审 `I01-D02-T01-A1`。`v2.0` 基准 `cea36c7b8b8b84c8f5f611a74710af771b96f78a`，与本地 `origin/v2.0` 相差 0 / 0。 |
| A 建议的审查档位 | 首审与本次复核均建议 **X · GPT-6.3 Astra · `max`**。需联合核对灯组准入与实际深度、窗口呈现与手柄资格，逐事件区分可保留的点击和必须失效的旧映射，并按原复制票据核对退休。判断出错可能让旧手柄改动另一实体，或让过期背景清空新选择。 |
| B 实际审查配置 | B1 首审与 B2 复核的实际档位、具体模型、推理级别均待确认。上方 X 档为 A 的建议。 |
| 检查入口、覆盖与限制 | [B2 独立复核](#b2) · [补注范围](#b2-comments) · [双项签收](#b2-signoff) · [A2 候选与复现](#a2) · [原 CR 及逐项自检](#问题与整改) · [A2 回归和限制](tasks.md#a2) · [B1 首审记录](#b1) · [A1 原交接](#a1)。 |

<a id="b2"></a>
### B2 · 独立复核

**版本核对。** 2026-12-26，I01-D01 已验收，当前仍为 I01-D02-T01 和上列六份增量。[接手快照](../../../../build/I01-D02-T01/B2/before.json)登记的 44 份文件与 A2 原件的 SHA-256 逐项一致。基准和分支未变，暂存为空，未暂存 33 份，未跟踪 11 份。核对 HEAD 补丁、B1 补注后的 44 份输入及 [B1 至 A2 的差异](../../../../build/I01-D02-T01/A2/handoff-B1.diff)，11 份有变化，其中 5 份 C++。A2 构建与交接的 27 项产品输入一致，`sourceId` 为 `7ea4db68068d67b55d0c89678a9fbface9d79afc82730524742b7cb72203221f`。

按[登记清单复算](../../../../build/I01-D02-T01/B2/before.log) A2 产品 2,263 项、证据 1,190 项、B1 回执 208 项，摘要与原登记相符。核对 [A2](#a2) 三个程序、CPU 与观察版各 27 / 37 项链接输入、每套 381 个 Shader 包和 13 个图标、安装版说明与场景资产。按观察脚本在内存重建三份插桩源码，与实际编译副本核对。只取 A2 的 `current/` 运行结果。B1 先前通读且未变的文件沿用原记录，重新通读整改的五份源码并追到实际消费处。

**本轮实跑。** 在 Windows x64、RTX 4080 Laptop GPU、621.01、1280 × 720 客户区、96 DPI、Forward 上完成 8 组隔离前台操作，均正常退出。静态 Release 安装版 OpenGL、Debug 安装版 Vulkan 各 1 组，独立 Release 观察版各 3 组。取得 164 张操作画面。观察版记录 2,633 条场景帧，其中 2,122 次发布且交换。20 个送到准备阶段的意图中，2 个在等待时失效，18 次复制均按原票据解码并退休，采纳 12 次，舍弃 6 次。另在[隔离目录](../../../../build/I01-D02-T01/B2/cpu_replay.py)用 A2 程序重跑 [560 次 CPU 断言](../../../../build/I01-D02-T01/B2/cpu.log)，输出与 A2、A1 逐行相同，另存与导入的两份场景和 A2 相应文件逐字节一致。

[操作、程序与回执索引](../../../../build/I01-D02-T01/B2/receipts.json)的 SHA-256 为 `6fa3cabcdd7f725eb941757f23beef054fd25d5216968e0127552c5bd458adab`。从 `build/I01-D02-T01/` 按 `cases` 中的 `argv` 运行 Python 驱动，第 4 项改用新目录。用 `python -X utf8 -B B2/readbacks.py` [核对逐票结果](../../../../build/I01-D02-T01/B2/readbacks.log)，用 `python -X utf8 -B B2/images.py` [复算画面及采样](../../../../build/I01-D02-T01/B2/images.log)。不同进程的票据各自解释。

**匹配复用与回归。** B2 未整套重跑 A2 的 32 组窗口。从其原始记录独立核对 840 张画面的窗口状态，23 组观察版有 12,814 条场景帧、10,149 次发布且交换。77 次复制中 74 次正常解码，受控越界与短行跨度未交付选择，连同正常解码共 76 次重置查询。另一次[查询异常](../../../../build/I01-D02-T01/A2/current/runs/errors-probe-GL/err.log)走销毁路径，之后可选 Coat。复查[失焦、更新点击与模式往返](../../../../build/I01-D02-T01/A2/current/runs/life-probe-GL/err.log)、[文档冻结](../../../../build/I01-D02-T01/A2/current/runs/freeze-probe-VK/err.log)和 [TAA](../../../../build/I01-D02-T01/A2/current/runs/taa-probe-GL/err.log) 的有效与失效对照。未改的捕获输出和冷启动证据见 [B1](#b1)，按原版本保留。

- **试用 09**　按层级行复算两端各 28 次结果。Forward、Forward+、Deferred 各含 8 次遮挡选择，覆盖 MASK 孔洞、图标优先、普通 BLEND 穿透及透射入口。再核对后两条路径各 2 次选球和选灯。聚焦、全景及撤销按画布字节对照。
- **试用 25**　从每球偏离中心的 13 × 9 区域与背景比较。两端物理受光可见全部 12 球，其余五种模式各缺 Glass、Prism。核对 [Guide 通道含义](../../../../build/I01-D02-T01/A2/current/runs/modes-install-VK/channelsguide.png)、Unlit 基色、BLEND 穿透说明和截断时的 81 个候选与 80 个缺席。另查[双端固定采样](../../../../build/I01-D02-T01/A2/current/bench/)各 6 次连续呈现，画布 602 × 556、有效区 [0, 52, 602, 451]，Forward、AA None、叠加已交付、12 项绘制与 3 盏灯。固定采样和十二球分开核对。

**限制与例外。** [reuseGL](../../../../build/I01-D02-T01/B2/reuseGL/unchanged.png) 中合成按钮坐标在画布，系统指针仍在 Guide，显隐往返后图例重新打开。下一次按下用于关闭弹层，不能证明选中 Base。保留该记录，按[指针与消息坐标一致的重跑](../../../../build/I01-D02-T01/B2/alignedGL/input.json)判断。程序等待、推迟消费及分批输入为受控条件，复制和轮询在真实设备执行。A2 的故障注入不代表真实设备丢失或耗尽。未导出整幅 D32，不作跨设备、性能或冷启动耗时结论。A1、B1 的首次阻塞、打开和关窗例外保留在原记录。

<a id="a2"></a>
### A2 · 整改候选

**范围。** 基准、分支和工作区路径集沿用 A1。先逐件核对 [B1 补注后输入](../../../../build/I01-D02-T01/B1/after.json)，[接手时的 44 份文件](../../../../build/I01-D02-T01/A2/before.json)全部匹配。暂存为空，未暂存 33 份，未跟踪仍为 `Editor/Panels/ViewportGuide.cpp` 和本 change 的 10 份工件。未改已采纳规格。按[交接快照](../../../../build/I01-D02-T01/A2/handoff.json)、[工作区状态](../../../../build/I01-D02-T01/A2/handoff-status.txt)、[相对 B1 的完整差异](../../../../build/I01-D02-T01/A2/handoff-B1.diff)与[相对 HEAD 的已跟踪差异](../../../../build/I01-D02-T01/A2/handoff-HEAD.diff)复核。新增输入的原始字节也随 [A2 工作区副本](../../../../build/I01-D02-T01/A2/handoff/)保存。

- **图像与交互**　[StaticDraw](../../../../Engine/Renderer/Draw/StaticDraw.cpp) 的主相机候选和实际入队结果决定能否继续准备。[View](../../../../Engine/Renderer/View.cpp) 与 Forward 和 Frame 按同一已准入诊断组解释输出。[Viewport](../../../../Editor/Viewport/Viewport.cpp) 向 Guide 说明透射的可用条件。原[消费顺序](#a1)仍适用。
- **输入与历史**　[EditorSession](../../../../Editor/Session/EditorSession.cpp) 及[接口](../../../../Editor/Session/EditorSession.hpp)分开处理本批事件归属和原请求有效性。追到 [ActionRouter](../../../../Editor/Session/ActionRouter.cpp)、[EditHistory](../../../../Editor/Commands/EditHistory.cpp)、[主循环轮询](../../../../Runtime/Main.cpp)和[原票据退休](../../../../Runtime/PickReadbacks.cpp)。同步[视口映射](../../../../Docs/Architecture/Scene.md#viewport-input)和[操作说明](../../../../Runtime/Runtime.md#edit)。其它变化只有本单、迭代入口、I01 状态与 tasks。
- **身份**　[产品输入](../../../../build/I01-D02-T01/A2/product.json)按 A1 同口径计算 27 项，`sourceId` 为 `7ea4db68068d67b55d0c89678a9fbface9d79afc82730524742b7cb72203221f`。[相对 B1 的实现差异](../../../../build/I01-D02-T01/A2/product-B1.diff)含五份 C++ 文件、运行说明和一份架构文档。原有注释保留。未更改程序预算、Shader、场景文件格式或 GPU 退休方式，正式程序没有测试开关。

**检查入口。** B 补注前可在 `build/I01-D02-T01/` 下用 `python -X utf8 -B A2/verify.py` 核对候选与清单，用 `python -X utf8 -B A2/check.py guide-probe-VK history-probe-VK` 对照具体回执。可见窗口重跑可用 `python -X utf8 -B A2/run.py diag-probe-GL-B2`，每次更换末尾目录名，驱动会占用前台并核对隔离窗口。完整实跑、复用条件和未覆盖项见 [A2 记录](tasks.md#a2)。窗口结果只取 `A2/current/`，前期测试与 A1、B1 的材料各自保留。下方 B1 的退回结论记录当时状态。

| A2 构建与用途 | SHA-256 |
|---|---|
| [静态 Release 安装版](../../../../build/I01-D02-T01/A2/product-Release-install.log)，`current/install/bin/Release/Physara.exe` | `699cbce51d930ba8b322b66b3dd30f2071654f1182dc2fb094c289dbe5499b07` |
| [静态 Debug 安装版](../../../../build/I01-D02-T01/A2/product-Debug-install.log)，`current/debug/bin/Debug/Physara.exe` | `fde68c2a3d03ea2940b7c41c75cf7e393a0a13a65e3dd51eb3fd2edf5c9e9961` |
| [Release 观察副本](../../../../build/I01-D02-T01/A2/probeProduct.py)，`current/probe/bin/Release/DiagnosticProbe.exe` | `ad807f43715ae6df9bf1c5e4df960b29d08c76d3eea1827fd1099ae818ee31d9` |
| [产品清单](../../../../build/I01-D02-T01/A2/products.json)，2,263 项，含构建记录、链接输入和包身份 | `780e88f4132bfae59c54c2fce8ea4a84e483c97435ecda2d2bb16eaa7e7d1e33` |
| [操作、画面与原回执清单](../../../../build/I01-D02-T01/A2/evidence.json)，1,190 项 | `7ae3857802e97b94e1075e750c20d329a2015c751626e3afc34b57ddb9b04f77` |

<a id="a1"></a>
### A1 · 候选与直接消费者

[A1 自检记录](tasks.md#a1) · [A1 输入](../../../../build/I01-D02-T01/handoff-inputs.json) · [产品清单](../../../../build/I01-D02-T01/products.json) · [操作与回执索引](../../../../build/I01-D02-T01/evidence.json)。有一例 OpenGL 首次准备超时，见下。

[实施前](../../../../build/I01-D02-T01/initial.txt)仅有本项两份迭代文档和未跟踪的提案目录。[交接状态](../../../../build/I01-D02-T01/handoff-status.txt)和[相对 HEAD 的补丁](../../../../build/I01-D02-T01/handoff.diff)覆盖已跟踪差异。新增文件另按 `handoff-inputs.json` 的 `untracked` 和 `workingInputs` 核字节。目录均相对仓库根。

- **未暂存**　`Editor` 下 CMake、EditHistory、UiRenderer、PhysicalInspector、ScenePanels、Workspace、EditorSession、SceneDocuments、UiFrame、Viewport 和 ViewportNavigation。另有 `Engine/Renderer` 的 View、StaticDraw、StaticGpu 头和 Forward，`Runtime` 的 Frame、PickReadbacks 和运行说明。文档为架构 Lifetime、Scene、Output，构建说明、迭代入口、I01 计划和本单。头文件与实现逐件列在快照。
- **未跟踪**　[ViewportGuide.cpp](../../../../Editor/Panels/ViewportGuide.cpp) 已接入正式目标。此 change 下 `.openspec.yaml`、proposal、design、tasks 和 `editor-diagnostics`、`editor-domain-edits`、`editor-frame-graph`、`editor-session-input`、`editor-viewport-output`、`static-forward-rendering` 各一份增量。未改已采纳规格。
- **消费顺序**　[主循环](../../../../Runtime/Main.cpp)先执行会话输入再轮询读回。[Frame](../../../../Runtime/Frame.cpp)核对封存选择、[手柄](../../../../Editor/Viewport/ViewportGizmo.cpp)、[图标与轮廓](../../../../Editor/Viewport/ViewportOverlay.cpp)和 UI 合成，发布及交换后才交付命中依据。沿[拾取请求](../../../../Engine/Renderer/Picking.hpp)、[程序准备](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp)到复制及回收。按[视锥候选](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp)、[预览程序](../../../../Shaders/Material/StaticPreview.glsl)和[固定采样](../../../../Runtime/Benchmark.cpp)核对实际图、统计和画幅。

### A1 · 身份与复现

以下本机材料根为 [build/I01-D02-T01/](../../../../build/I01-D02-T01/)。[inputs.py](../../../../build/I01-D02-T01/inputs.py) 对分支、基准和 27 个变动的产品输入（含新增源文件和运行说明）按路径排序，对包含各文件原始 SHA-256 的紧凑 JSON 再求 SHA-256，得到 `sourceId`。与[构建前](../../../../build/I01-D02-T01/before-inputs.json)一致，为 `c70c42fd26a540ba4db0ee637b01a04ac8523c71eb9b3be007b6f03a94bb8825`。Docs 和 change 另随交接快照校对。

| 配置与用途 | 可执行文件 SHA-256 |
|---|---|
| [开发 Debug](../../../../build/I01-D02-T01/A1-debug.log)，仅构建 | `8a852d6efccd849a5c416cca991969e5f0912f14adc0b863deb24969f92e5af6` |
| [开发 Release](../../../../build/I01-D02-T01/A1-release.log)，与 A1dev 的 Physara.exe 相同 | `03d98fcfd100c42e859a83700824e16ce41541054f91c02e9fc38cd538f58a9c` |
| [静态 Release](../../../../build/I01-D02-T01/A1-build.log)，[安装](../../../../build/I01-D02-T01/A1-install.log)到 `A1/bin/Release/Physara.exe` | `b4bc4c51541e1d16ab32a9f3102b8fa46c2fe6753602bac022b75ac2f4434bed` |
| A1dev / A1devMissing · [受控观察](../../../../build/I01-D02-T01/controlled.py) DiagnosticProbe.exe | `97ffd1a2189bbfd5faf7daf973da5f13ed63a253e79520b9a2138fb75cd8799a` |
| A1trace · [独立计时](../../../../build/I01-D02-T01/trace.py) DiagnosticProbe.exe | `64108bed70b882a5ee5a5113ab451c99231dd3391f24de4e34f3d3154b1e7ba8` |

在材料根运行 `python products.py` 核对原清单 1,713 项，摘要 `b05e7f64462077391150e9cb2daaafead6e0aebf8241376448d21e37ef55d5fe`。开发和静态配置各核对 381 个包与 13 个图标，[逐包记录](../../../../build/I01-D02-T01/shader-variants.json)区分编译器指纹和内容标识，载荷、接口与依赖一致。两套观察程序只替换开发 Release 对应对象副本，源码、命令和链接输入见 `objects/A1dev` 与 `objects/A1trace`，正式产品无测试开关。

`python evidence.py` 核对操作证据 978 项，摘要 `60eb9c022b318504206d4d227de4f56bcda5658507863e8a21595048de6bb323`。复查产品目录显示 1,714 项，唯一增项是另存重开测试生成的 [A1ref.scene.json](../../../../build/I01-D02-T01/A1dev/bin/Release/Assets/Scenes/A1ref.scene.json)，按证据清单校对。

- **实跑**　[领域与投影](../../../../build/I01-D02-T01/A1-cpu.log) 560 次断言。[十二球与遮挡输入](../../../../build/I01-D02-T01/fixtures.py)在同一 RTX 4080 Laptop 上跑[安装版两端三路径](../../../../build/I01-D02-T01/A1native.json)，对照[像素与选择](../../../../build/I01-D02-T01/A1-pixels.json)、[取景和读回](../../../../build/I01-D02-T01/A1-assertions.json)、[补充检查](../../../../build/I01-D02-T01/A1-additional.json)和[固定采样](../../../../build/I01-D02-T01/bench-A1.log)。25 组窗口中安装版 6 组、观察版 19 组，24 组正常退出。
- **重放与判读**　Windows 可见前台、1280 × 720、96 DPI 下用新目录名，例如 `python drive.py A1 vulkan B01 'open,Gallery;light,ready;m,303,347;selected'`，检查 Base 的层级、名称和轮廓。完整操作见索引 `cases` 和每组 `<名称>.log`、`<名称>/state.jsonl`、PNG。观察程序的 [A1life/err.log](../../../../build/I01-D02-T01/A1life/err.log) 中同号 PRESS 可跨帧，COPY 只应一次，DONE 区分是否采纳。11 组主观察共核 5,191 帧发布与交换、37 次复制，含 3 次受控读回失败。票据 629 的旧结果未覆盖 641 的新意图，664 的有效背景才清空。
- **首击**　[A1directShadow](../../../../build/I01-D02-T01/A1directShadow/err.log) 的 1 号意图两次等待后在票据 266 完成一次复制并选中 day。[A1missing](../../../../build/I01-D02-T01/A1missing/err.log) 的 2 号意图因缺包直接失败，恢复程序后须新点击。每轮原生准备额度仍为 1。
- **复用与边界**　沿用 I01-D01-T04 的 Win32 操作辅助、试用布景思路与前期画面定位样本（`firstGL`、`nativeGL`、`pathsGL`）。本候选独立重跑操作，按场景输入核对目标及画面。早期 Vulkan 打开失败时未留完整路径，原因未定，A1 另留输入路径图。缺包在隔离副本实测。未交换、延迟交付、容量拒绝及非法读回用受控条件触发。未模拟真实设备丢失或耗尽，未导出整幅原始 D32，仅核对只读声明和深度可见区域。无跨设备或性能结论。
- **保留例外**　[OpenGL 首轮](../../../../build/I01-D02-T01/A1scaled.log)从 Scaled 切至 GalleryP 时等待、关闭均超时，驱动脚本终止该隔离进程。[计时副本](../../../../build/I01-D02-T01/A1timeGL/err.log)同一切换有五次 Forward+ 管线创建合计约 65 秒，票据 327 首次交付。原观察程序[后续复跑](../../../../build/I01-D02-T01/A1scaledRetry.log)成功。首轮阻塞保留，响应性归 [I03-D02-T04](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d02-t04)，本次只调整正常分轮准备时的拾取意图。

<a id="b1"></a>
### B1 · 独立首审

2026-12-26，前置 I01-D01 已整体验收。对照 [I01-D02-T01](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t01)、[试用 09、25](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)、[设计](design.md)、六项增量及对应已采纳要求。**退回 A 整改**，一项 P1、两项 P2。下文源码行号以补注前的 [A1 原件](../../../../build/I01-D02-T01/B1/before/)为准，函数名可定位补注后的代码。

**输入核对。** [独立核验脚本](../../../../build/I01-D02-T01/B1/audit.py)核对分支基准、暂存及未暂存路径，逐字节比对交接补丁，并复算全部 44 份工作区文件的摘要，含 11 份未跟踪输入。[补注前结果](../../../../build/I01-D02-T01/B1/before.log)与上方 A1 一致，构建前及交接时 27 项输入的摘要同为 `c70c42fd…8825`。按登记清单复算 1,713 项产品、978 项证据、A1dev / A1trace / CPU 各 37 / 37 / 27 项源及链接输入，无差异。未遍历构建树。开发和静态安装版分开判读。

**本轮实跑。** Windows x64，RTX 4080 Laptop GPU，驱动 621.01。9 组可见窗口采用隔离配置，客户区 1280 × 720、96 DPI，主画布 602 × 556，Forward。静态 Release 安装版 OpenGL 4 组，开发 Release A1dev 观察版 Vulkan 3 组、OpenGL 1 组，另有 B1 Vulkan 观察副本 1 组。使用交接的 `GlassOnly` 和 `Gallery`，各组命令、程序摘要、客户区 PNG 和原始日志见 [B1 索引](../../../../build/I01-D02-T01/B1/receipts.json)（SHA-256 `4824cd43b0c5e58d356857694161d2fb95c1cb165c550f03bbe844ad37efa32f`）。复跑时在材料根使用 `cases` 中的 `argv`，给第 4 项输出目录换新名。观察版与安装版不混用票据。用[隔离副本](../../../../build/I01-D02-T01/B1/replay.py)重跑已核身份的 CPU 检查，[560 次断言](../../../../build/I01-D02-T01/B1/cpu.log)与 A1 逐行一致。

**复用与独立判读。** [复算脚本](../../../../build/I01-D02-T01/B1/checks.py)和[输出](../../../../build/I01-D02-T01/B1/checks.log)以交接原始记录为输入。下列 A1 窗口和固定采样没有整套重跑。

| 边界 | B1 核对结果 |
|---|---|
| 文档、相机与历史 | 追到 SceneDocuments 安装、主 View 预检发布、EditHistory 正反重放及 ViewPreparation。CPU 重放覆盖取消、错文件、同路径、保存后打开、文档与离屏隔离、世界范围、窄宽投影、父变换、同值、过期代及拒绝。对照 [A1ref](../../../../build/I01-D02-T01/A1ref/err.log) 和[聚焦画面](../../../../build/I01-D02-T01/A1ref/focus.png)，7 次净跳转的首帧前驱均为 0。 |
| 画面、图例与选择 | 另取每球 12 × 10 像素对照背景，双端物理受光 12 球，其余五种预览各 10 球，缺 Glass、Prism。复查 [Unlit 与通道](../../../../build/I01-D02-T01/A1modesVK/channelsguide.png)、[多实例部分缺席](../../../../build/I01-D02-T01/A1counts/multiguide.png)、截断时 81 / 80 及[窄窗](../../../../build/I01-D02-T01/A1tight/guide.png)。用层级高亮行独立核对两端三路径各 8 次选择，含 [MASK 孔洞](../../../../build/I01-D02-T01/A1pathsVK/OverlapDhole.png)、[图标优先](../../../../build/I01-D02-T01/A1pathsGL/OverlapPpoint.png)、遮挡、BLEND 穿透和透射入口。 |
| 交付、叠加与读回 | 沿 Advance → Poll → RenderFrame → View 发布及交换核对 A1 主观察 11 组 5,454 条帧记录，其中 5,191 次发布且交换。37 次复制逐一对应 34 份解码结果和 3 次受控失败。复查冷点击等待、缺包、失焦、未交换、同轮换目标、缩放和浮窗。核对 [TAA](../../../../build/I01-D02-T01/A1taa/err.log) 的 236、255 延续前驱，叠加开关前后 SceneHDR、ViewOutput 各自逐字节相同，FrameOutput 不同。 |
| 固定采样 | 从 Benchmark 的同票呈现条件追到 [GL](../../../../build/I01-D02-T01/bench-A1/opengl.json) 和 [Vulkan](../../../../build/I01-D02-T01/bench-A1/vulkan.json) 原始报告。相同安装程序、适配器、Forward、AA None、画布和有效区 [0, 52, 602, 451]，叠加已交付，12 项绘制、3 盏灯，各 6 份样本，退出成功。 |

**限制与例外。** 8 组窗口正常退出。安装版 [glassDirectGL](../../../../build/I01-D02-T01/B1/glassDirectGL.log) 在已记录误改与撤销之后，返回受光时仍在准备程序，随后取图失焦，自动关闭等待超时。已核对该隔离窗口并放弃测试改动，[确认退出](../../../../build/I01-D02-T01/B1/returnWindow.log)，无可靠退出码。[首次单独返回](../../../../build/I01-D02-T01/B1/glassReturnGL/afterReturn.png)仅证实两球恢复，未证实选中。保留上方 A1 首次 OpenGL 阻塞及早期 Vulkan 打开记录。延迟消费和程序等待为受控条件，未制造真实设备丢失、显存耗尽或导出整幅 D32。Debug 只核构建身份及静态前提，不作异常实跑、跨设备或性能结论。

<a id="问题与整改"></a>
## 审查发现与整改

<a id="cr-001"></a>
### CR-001 [P1] 阴影诊断全部跳过透射槽时，空画面可误改已选灯

- **位置与依据**　[StaticDraw.cpp](../../../../Engine/Renderer/Draw/StaticDraw.cpp) 的 `PrepareDraw` 999–1012、`PlanDraws` 2133–2164、2212–2254。[可见项合同](../../../specs/static-forward-rendering/spec.md)要求仅有不可绘项时返回有原因的不可用结果。[图例](specs/editor-diagnostics/spec.md)要求保留全部跳过的数量和拒因。[输入](specs/editor-session-input/spec.md)与[显示](specs/editor-viewport-output/spec.md)只允许实际交付的普通受光图操作手柄。
- **触发**　打开 [GlassOnly](../../../../build/I01-D02-T01/A1/bin/Release/Assets/Scenes/GlassOnly.scene.json)，从层级选 `day`。View Settings 设阴影 512 texels、32 MiB，选 Directional CSM 后开启 Shadows。保持诊断开启，从 Physical Lighting 换到 Direct Lighting，单击空处 (430, 320)，再把 X 轴从 (573, 408) 拖至 (626, 408)，查看 Inspector 并撤销。[操作序列](../../../../build/I01-D02-T01/B1/glassDirectVK/input.json)
- **实际与影响**　基础为 Physical 时，窗口显示空底和 `Physical Lighting / Forward / Pick`，摘要报 2 个候选全部缺席，[方向光](../../../../build/I01-D02-T01/B1/glassGL/guide.png)与[点光](../../../../build/I01-D02-T01/B1/glassGL/pointGuide.png)的 Guide 却显示本次未确认，旧票据 392 的 2 个候选均已参绘。基础为 Direct 时，空图获普通受光资格，点击停在 [Picking...](../../../../build/I01-D02-T01/B1/glassDirectGL/pending.png)。安装版 OpenGL 实际把灯的 X 从 0 改到 [0.7043 m](../../../../build/I01-D02-T01/B1/glassDirectGL/inspector.png)，产生修改标记和[可撤销历史](../../../../build/I01-D02-T01/B1/glassDirectGL/undo.png)。Vulkan 观察版未开注入，也有[同一误改](../../../../build/I01-D02-T01/B1/glassDirectVK/inspector.png)。[原始回执](../../../../build/I01-D02-T01/B1/glassDirectVK/err.log)第 221–280、355、471–475 行显示票据 403–454 未发布，455 起 2 / 2 缺席却判为受光，456–615 有手柄且无图标合成，拖动进入捕获。期间未向拾取图交接请求或发出 Copy。
- **原因**　[ViewPreparation](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp) 677–694 以非 BLEND 初筛接收者，透射槽可令 `previewShadow` 有值。阴影路没有透明后段，以上两个槽有跳过返回值但未写 `degradation`，`!hasDraws && frame.degradation` 未拦住。计划选了诊断程序又清空 `frame.shadow`。[Forward](../../../../Engine/Renderer/Paths/Forward.cpp) 2087 按程序选线性显示，[View](../../../../Engine/Renderer/View.cpp) 992–996 的深度前提已破坏，Release 依赖深度推断诊断为假。Physical 的显示配置失配，Direct 的线性配置能通过。[Frame](../../../../Runtime/Frame.cpp) 793–805、1064–1074、2562–2576、3341–3370 仍按诊断抑制拾取准备，[会话](../../../../Editor/Session/EditorSession.cpp) 1524–1558、1672–1676 却按受光回执授权。Debug 断言风险由静态链路判断。
- **修正与复验**　按实际候选和入队结果区分视锥为空、全部跳过及混合可绘。完整枚举后全跳过须交付本次拒因、对象和槽数，使用真实只读旧色或占位，禁止空色冒充普通受光、挂起点击和编辑灯。统一生产、发布、图例与输入对诊断深度及实际模式的判断。双端复跑方向光与局部灯、两种基础模式，核对手柄、选择、文档、历史、票据和 Debug 前提。对照无分配时真正交付普通受光、混合场景及全部裁出视锥的正常背景。返回后等匹配图再点，安装版 GL 已另验 [Glass](../../../../build/I01-D02-T01/B1/returnLongGL/settled.png) 与 [Prism](../../../../build/I01-D02-T01/B1/returnLongGL/next.png)，观察版 [GL 664 / 766](../../../../build/I01-D02-T01/B1/returnProbeGL/err.log)、[Vulkan 676](../../../../build/I01-D02-T01/B1/glassVK/err.log) 可作正例。
- [x] A 已整改并自检
- A 修正与证据　A2 已核实。旧代码误用降级文字是否存在来判断全跳过。[绘制准备](../../../../Engine/Renderer/Draw/StaticDraw.cpp)改按裁剪后候选和三个颜色队列判定，完整枚举后全缺席即返回本次统计与拒因。[显示候选](../../../../Engine/Renderer/View.cpp)沿用获准的诊断组，Debug 核对同组深度。保留真正裁空的背景及未分配时的普通受光。
  - 两端安装版按原步骤点空处、拖灯和撤销。[GL Inspector](../../../../build/I01-D02-T01/A2/current/runs/exact-install-GL/inspector.png)与 [Vulkan Inspector](../../../../build/I01-D02-T01/A2/current/runs/exact-install-VK/inspector.png)保留 day 和 X＝0，旧图无手柄。Debug 实跑[方向光](../../../../build/I01-D02-T01/A2/current/runs/diag-debug-GL/directGuide.png)、[局部灯](../../../../build/I01-D02-T01/A2/current/runs/local-debug-VK/pointGuide.png)及[合法混合诊断](../../../../build/I01-D02-T01/A2/current/runs/mixed-debug-VK/guideCSM.png)，正常退出。
  - 两端观察版覆盖三种灯和两种基础模式。全跳过时 2 对象、2 槽，未发布、未捕获、未复制，修改与历史保持。返回受光后依次选中 Glass、Prism，方向光用例 [GL 732、768](../../../../build/I01-D02-T01/A2/current/runs/diag-probe-GL/err.log) 和 [Vulkan 756、794](../../../../build/I01-D02-T01/A2/current/runs/diag-probe-VK/err.log) 均已退休。另验[两种原因](../../../../build/I01-D02-T01/A2/current/runs/blend-probe-VK/csmGuide.png)、[零候选正常背景](../../../../build/I01-D02-T01/A2/current/runs/outside-probe-GL/guide.png)和[无分配时拾取 Coat](../../../../build/I01-D02-T01/A2/current/runs/mixed-probe-VK/directHit.png)。
- [x] B 已复核通过
- B 复核、回归与注释结论　**B2 通过，关闭。** 同序列复验至撤销，OpenGL [Release 安装版](../../../../build/I01-D02-T01/B2/oldGL/inspector.png)的 day 仍为 X＝0，点击、拖动、Inspector 和撤销的画布相同。Vulkan [无故障注入的观察版](../../../../build/I01-D02-T01/B2/shadowVK/err.log)在 406–832 连续 427 次拒绝，2 个对象、2 个透射槽均缺席，只读旧图 405，未发布新色、捕获、复制或写历史。返回受光后 863、901 分别选中 Glass、Prism。
  - [Debug 混合场景](../../../../build/I01-D02-T01/B2/blendDebugVK/pointGuide.png)中方向光与点光诊断均拒绝 3 / 3，分列透射 2 槽和 BLEND 1 槽，旧色 436 单列。复核 A2 两端聚光、合法混合诊断、无分配回退和视锥裁空的有效零索引。已补充全部跳过时的统计交接、深度组和图例说明。

<a id="cr-002"></a>
### CR-002 [P2] 展开只读 Guide 会取消仍然有效的拾取

- **位置与依据**　[Workspace.cpp](../../../../Editor/Panels/Workspace.cpp) 1683–1690 开启 Guide。[EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp) 900–908 把所有弹窗计入 `blockingPopup`，1470–1476 因此调用 243–247 的 `RetirePickImage`，清掉原请求。1583–1604 的完成校验随之失败。[领域增量](specs/editor-domain-edits/spec.md)和[设计第 3 节](design.md)要求依据未变且仍有合格图像时保留当前意图。[输入增量](specs/editor-session-input/spec.md)要求弹层操作不得穿透。
- **触发与证据**　[Gallery 操作](../../../../build/I01-D02-T01/B1/guideVK.log)在 Vulkan 选 `day`，延后真实 Poll 完成结果的消费，点击 Base (303, 348)。同一按下位置和映射代 2，不开 Guide 时来源 250 → 复制 252 → 选中 Base。重新选灯再点，来源 304 → 复制 305。在[仍等待时](../../../../build/I01-D02-T01/B1/guideVK/pendingGuide.png)展开 Guide (721, 68)，不遮住 Base，不按 Esc，解除延后。[相同索引 1 被丢弃](../../../../build/I01-D02-T01/B1/guideVK/err.log)（54–89、131–205、240–243 行），[仍选 day](../../../../build/I01-D02-T01/B1/guideVK/afterGuide.png)。关闭后新点击的复制票据 373 才选中 Base。
- **影响**　查看说明会静默丢失先前合格点击。另在 [B1 观察副本](../../../../build/I01-D02-T01/B1/roundtripVK/err.log)第 666–678 行用 `waitPrograms` 暂停提交复制。第 458 批有图、无失焦、Esc、文件框或冻结，仅 `popup=1`，意图 9 消失，解除等待也无复制。该对照只证明等待期间的意图处理，不代表原生准备耗时。
- **修正与复验**　分开判断本批输入归属和先前意图的有效性。只读图例开合应拦住自身的按下与释放，在图像及映射未失效时保留原请求。分别在等待程序、复制后延迟交付时验证命中和合法背景，保持原来源且只复制一次。对照更新点击、显式重选、真实冻结、失焦、模式或叠加变化仍应撤销，旧复制按原票据退休。
- [x] A 已整改并自检
- A 修正与证据　A2 已核实。[会话](../../../../Editor/Session/EditorSession.cpp)在 ImGui 推进帧前记录弹层占用，开合操作仍由 UI 消费。仅打开图例或用它消费 Esc 不再撤销有效请求。保留普通 Esc、文件模态、实际冻结、失焦和映射变化的撤销条件。
  - Vulkan [B1 原序列重放](../../../../build/I01-D02-T01/A2/current/runs/guideB1-probe-VK/err.log)的两次按下均在映射代 2，同一点分别为来源 261 → 复制 263、来源 315 → 复制 316。两次均选中 Base，第二次交付时 [Guide 仍开着](../../../../build/I01-D02-T01/A2/current/runs/guideB1-probe-VK/afterGuide.png)。
  - [GL](../../../../build/I01-D02-T01/A2/current/runs/guide-probe-GL/err.log) 和 [Vulkan](../../../../build/I01-D02-T01/A2/current/runs/guide-probe-VK/err.log)各验准备等待与延迟消费两阶段的命中和合法背景。原请求身份稳定，各发一次复制。弹层内点击、点外收起和 Esc 关闭均未穿透。无弹层时 Esc 撤销旧点击，随后新点击可选 Coat。 [同路径 Open](../../../../build/I01-D02-T01/A2/current/runs/freeze-probe-VK/err.log)直接触发真实冻结，旧票据 265 失效，新票据 318 选中 Base。另验[重选、模式、叠加、失焦及更新点击](../../../../build/I01-D02-T01/A2/current/runs/life-probe-GL/err.log)。
- [x] B 已复核通过
- B 复核、回归与注释结论　**B2 通过，关闭。** [Vulkan 原序列](../../../../build/I01-D02-T01/B2/guideVK/err.log)映射代 2，来源 262 → 264 与 316 → 317 都选中 Base。后者在第 352 批 [Guide 仍开着](../../../../build/I01-D02-T01/B2/guideVK/afterGuide.png)时生效，先省去不匹配的标记，353 才绘出 Base 手柄。
  - [OpenGL 交叉检查](../../../../build/I01-D02-T01/B2/popupGL/err.log)中，按住 day 的聚焦入口时 266 改选 Base，[旧释放](../../../../build/I01-D02-T01/B2/popupGL/oldRelease.png)未移动相机。重新按下才聚焦，撤销后画布还原。等待期间点到图例外仅收起弹层，原背景 474 清空选择。第一次 Esc 只关图例，第二次取消拾取，511 丢弃、584 新点选中 Coat。对照 A2 两端等待与在途的命中、背景及同路径 Open。已补弹层归属和轮询时点。

<a id="cr-003"></a>
### CR-003 [P2] 同批重做隐藏再撤销，旧命中和旧背景仍能改选择

- **位置与依据**　[EditHistory.cpp](../../../../Editor/Commands/EditHistory.cpp) 238–241 重放显隐。[EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp) 945–953 只预查直接显隐意图，1027–1042、1260–1266 逐个派发历史动作后未处理隐藏边沿，1460–1476 只看到批末已恢复的布局。另需核对 524–540 的 `ReplayEdit` 入口。[领域增量](specs/editor-domain-edits/spec.md)明确隐藏时退役请求，重回相同布局不得复活。[主循环](../../../../Runtime/Main.cpp) 500–501 在该批动作结算后才轮询。
- **触发**　[操作序列](../../../../build/I01-D02-T01/B1/roundtripVK/input.json)打开 Gallery，关闭 Viewport，Ctrl+Z 恢复，使下一次 Redo 将隐藏视口。选 `day`，点 Base (303, 348) 或背景 (460, 248)，让真实单像素复制完成后延迟交付。将 Ctrl+Y、Ctrl+Z 送入同一输入批，再解除延迟。以分批发送同样两个快捷键作对照。
- **实际与影响**　[Vulkan 回执](../../../../build/I01-D02-T01/B1/roundtripVK/err.log)第 107、164–166、224 行显示第 234 批成功将可见状态从 1 改为 0 再改回 1，映射代 3 和意图 2 仍存活，票据 215 [改选 Base](../../../../build/I01-D02-T01/B1/roundtripVK/post.png)。第 423、486–488、546 行显示第 383 批映射代 4 的同样往返让票据 361 的零索引[清空选灯](../../../../build/I01-D02-T01/B1/roundtripVK/bgResult.png)。第 318–400 行的分批对照在第 303 批隐藏、第 325 批恢复，票据 284 被丢弃，[保留 day](../../../../build/I01-D02-T01/B1/roundtripVK/controlResult.png)。
- **观察边界**　[B1 构建](../../../../build/I01-D02-T01/B1/edges.py)沿用 A1dev 已登记命令与输入，只在其会话源码副本增加两处日志，记录实际动作后的显隐、输入批次和轮询前的匹配条件。[输入与产品摘要](../../../../build/I01-D02-T01/B1/edges/obj/identity.json)包含 `d1a4c42e…7bd2` 的 Release 程序。[驱动](../../../../build/I01-D02-T01/B1/edgeDrive.py)用真实 Ctrl 状态与测试窗口的按键消息控制批次。实际顺序以日志为准，未替换动作结果或写入选择。
- **修正与复验**　每次成功隐藏都要立即使旧映射与待处理意图失效，包括历史重放和同批往返。恢复须等新图实际呈现后再接受新点击。按同批及分批两组复验，分别覆盖未提交、已复制的命中及背景，核实旧结果均无作用、原端点正常退休、显隐历史仍可往返。无显隐变化的常规换帧和 TAA 抖动仍须能完成点击。
- [x] A 已整改并自检
- A 修正与证据　A2 已核实。原来只预判直接显隐、再看批末状态，历史重放的中间隐藏没有传给会话。[ApplyEdits](../../../../Editor/Session/EditorSession.cpp)按成功动作检查权威显隐，隐藏立即撤销按下来源、手柄、坐标和拾取。共享历史继续按原顺序重放。恢复只在新图交付后建立新映射。
  - [B1 操作重放](../../../../build/I01-D02-T01/A2/current/runs/edges-probe-VK/err.log)的同批 330、482 分别撤销旧命中 312 和旧背景 462，分批 402 / 425 撤销 382。[选择仍为 day](../../../../build/I01-D02-T01/A2/current/runs/edges-probe-VK/bgResult.png)，全部查询均按原票据退休。恢复后同一会话查看 Guide，等待的点击可通过 567 选中 Base。
  - [GL](../../../../build/I01-D02-T01/A2/current/runs/history-probe-GL/err.log) 和 [Vulkan](../../../../build/I01-D02-T01/A2/current/runs/history-probe-VK/err.log)分别组合等待或在途、命中或背景、同批或分批。每端四个等待意图不复制，四个在途结果不采纳。重显同批的新按下也无旧图资格。另经[公开 ReplayEdit](../../../../build/I01-D02-T01/A2/current/runs/public-probe-VK/err.log)连续重做和撤销，原请求与坐标立即失效，新的呈现后可选中 Coat。 [TAA 对照](../../../../build/I01-D02-T01/A2/current/runs/taa-probe-GL/err.log)中 294 选中 Glass，取景跳转、隐藏和换文档分别使 332、402、459 失效。
- [x] B 已复核通过
- B 复核、回归与注释结论　**B2 通过，关闭。** [Vulkan 原序列](../../../../build/I01-D02-T01/B2/edgesVK/err.log)第 331、482 批及分批 403 / 425 均在隐藏时立即撤销旧映射，恢复后旧命中 311、382 与旧背景 462 全部丢弃，[仍选 day](../../../../build/I01-D02-T01/B2/edgesVK/bgResult.png)。三次复制各自按原票据退休。新图上等待的点击 570 选中 Base。
  - [OpenGL 加 TAA](../../../../build/I01-D02-T01/B2/alignedGL/err.log)第 353 批重做隐藏、撤销并按下，等待的背景没有复制，同批按下也未取旧图。映射代 4 的 389 在抖动并展开图例时仍能选中 Base。第 482 批经公开 `ReplayEdit` 两次返回，坐标和请求均已清空，旧背景 467 无效，映射代 5 的 503 选中 Coat。复算 A2 双端等待和在途、同批和分批的组合。已补显隐生效时点、选择保留与退休责任。

## B 的注释覆盖

B1 已通读本轮完整第一方文件，包括新增的 ViewportGuide、变动的运行说明、架构、构建说明、计划、交接及 change 工件。按模块核对后，26 份 C++ / CMake 文件补注或校正说明，保留已有的有效解释。未改 Shader、已采纳规格和运行说明。

| 文件或模块 | 职责与接口合同 | 流程、失败状态与剩余缺口 |
|---|---|---|
| Editor/CMakeLists、UiRenderer、UiFrame、Viewport 头与实现 | 图例源文件的目标归属，封存字体、裁剪和画布外摘要，当前票据与旧色 | 补充重组绑定、遮挡顺序和拒绝统计来源。CR-001 后重核摘要与窗口分类。 |
| Workspace、ScenePanels 头与实现、ViewportGuide、PhysicalInspector | 控件身份、名称与实体代、图例读数、逐槽材质角色 | 补充行裁剪与一次定位、诊断优先级、同票条件。保留同名区分、宽窄布局和不可用原因。CR-001、CR-002 后重核。 |
| EditorSession、EditHistory 头与实现、SceneDocuments、ViewportNavigation 头与实现 | 请求借用、按下与交付、相机引用和离散跳转 | 补充 Open 失败边界、同值与重放、范围合并及数值精度。保留捕获取消和原目标约束。CR-002、CR-003 后重核撤销时点。 |
| StaticDraw、StaticGpu 头、Forward 和 View 头与实现 | 逐槽计数与去重、程序角色、准备和发布条件 | 补充缓存容量与分轮等待、抖动采样及阴影组配对。保留上传、重画与历史寿命说明。CR-001 的调用前提仍待实现满足。 |
| Runtime/Frame、PickReadbacks | 独立几何需求、提交与交换、单像素捕获表 | 补充复制已发但交换失败时的退休责任、合法背景与失效结果。保留查询、行跨度和失败前缀处理说明。三项整改后复查实际交付链。 |

[逐行差异](../../../../build/I01-D02-T01/B1/annotations.diff)和 [L0 核查](../../../../build/I01-D02-T01/B1/l0.log)确认仅整行注释及行尾说明的标点有变化。核对了指令、宏、续行、行号依赖、编码与换行。补注后 [27 项输入](../../../../build/I01-D02-T01/B1/after.json)的 `sourceId` 为 `f7966d54eca6ddd9bd2cd4c292f7d3eeaeea620e29919b39f20d89e98faa9602`。未为纯注释重建产品，窗口证据对应上列 A1 与注明的观察副本。[补注后复核](../../../../build/I01-D02-T01/B1/after.log)中交接补丁已按预期变化，原产品和证据摘要保持一致。A 整改请保留说明，按改后语义同步并登记新的构建、候选及回归证据。

<a id="b2-comments"></a>
### B2 · 整改后的注释覆盖

| 复核文件 | 补充说明与消费处 |
|---|---|
| [EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp) 和 [EditorSession.hpp](../../../../Editor/Session/EditorSession.hpp) | 区分撤销拾取和整图映射，说明显隐保留选择、单次提交标记的有效期、弹层查询时点和读回顺序。对照 Workspace、平台适配、ActionRouter、EditHistory、Main 与 PickReadbacks，保留 A2 对首错前已生效动作的说明。 |
| [StaticDraw.cpp](../../../../Engine/Renderer/Draw/StaticDraw.cpp) 和 [View.cpp](../../../../Engine/Renderer/View.cpp) | 说明 RejectView 重置前复制统计、诊断接收者与深度组的关系、计划借用何时结束。追到 ViewPreparation、Forward、Frame 和 RenderedScene，核对有效诊断、普通受光与只读旧色。 |
| [Viewport.cpp](../../../../Editor/Viewport/Viewport.cpp) | 说明摘要只写透射类别的原因，核对 ViewportGuide 的条件、对象与源槽说明，以及架构和随包操作指南。保留 B1 其余模块注释。 |

[相对 A2 的差异](../../../../build/I01-D02-T01/B2/annotations.diff)仅增加 10 行独立注释。[L0 核查](../../../../build/I01-D02-T01/B2/l0.log)确认每条原有字节行按原顺序保留，检查指令、宏续行、行号依赖、字符串边界、标点、编码和换行。另 22 项产品输入未动。B1 表内的三项待复核说明已按本轮实现核清，无剩余注释缺口。

## B 的验收

### B1 · 首审结论留存

- 版本与正式问题处置　B1 首审结束，CR-001 至 CR-003 均开放，交 A 按[任务交接](tasks.md#b1)执行 7.1。尚未签收。
- 代码正确性与证据　**首审未通过**。先解决空诊断图误编辑，再核对弹层和历史重放两种相反的意图寿命错误。
- 注释可读性与未覆盖项　首审补注和 L0 核查完成，现有说明可追溯上述边界。整改后按同一新候选复核，最终可读性待签收。

<a id="b2-signoff"></a>
### B2 · 最终候选双签

- **签收版本**　2026-12-26，Agent-B · `I01-D02-T01-B2`。[签收快照](../../../../build/I01-D02-T01/B2/signed.json)含全部 44 份工作区输入。A2 加本轮纯注释后的 27 项 `sourceId` 为 `727952a6fde95cf789e35ccad92a1f38b3eb223d0dbc9b35e8cb28af04e5220c`。二进制及窗口证据对应上列 A2，纯注释按 L0 复用，未重建。其余差异只有本单和 change tasks。
- **代码正确性已签收**　CR-001、CR-002、CR-003 均为确认修复，无撤回、开放项或新增正式问题。覆盖本 T 六份增量和受影响的直接消费者，实跑、复用及限制见 [B2](#b2)。
- **注释可读性已签收**　同一版本，[五份整改文件](#b2-comments)与 B1 其余覆盖合并核对，未发现影响维护的缺口。
- **交 A**　在材料根用 `python -X utf8 -B B2/verify.py` [核对签收输入](../../../../build/I01-D02-T01/B2/verify.log)，[脚本](../../../../build/I01-D02-T01/B2/verify.py)逐项比对后再按 8.1 处理。产品或构建输入变化须交 B 复核。未代做最终验证、规格同步、归档或 Git 提交。

A 将最终验证记入 change tasks，按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)留存签收记录后复位。
