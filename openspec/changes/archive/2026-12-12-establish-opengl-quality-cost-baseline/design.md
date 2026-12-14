# Design

## Context

提案基于 `v2.0@9cf9d4b1e3b87896def522c43dbb0a6e78d6cffe`。Runtime 已有同入口的 `--benchmark-*` 选项与 JSON v1。报告含接受提交、实际显示与工作集、整图 GPU、CPU 各段、交换和宿主等待。编辑器的 `SceneHDR` 为从合成工作色还原的 scene-linear EXR，`ViewOutput` 为干净的 SDR 视口。Reverse-Z D32、覆盖及必要中间角色可由已有图导出和有完成凭据的原生读回取得。 [提案](proposal.md) · [运行说明](../../../../Docs/Build.md#runtime-benchmark) · [截图规格](../../../specs/editor-screenshot-capture/spec.md) · [统计规格](../../../specs/render-frame-statistics/spec.md)

D17-T01 的支持矩阵和 D17-T02 的采样验收可提供已验证的环境、准入、等待和读回边界。D09 至 D15 的对照提供独立验收判据。历史读数的可复用性取决于候选、夹具、有效设置及原始证据。D17-T02 在 `2560×1600` 显示器上观察到混合 DPI 与尺寸变化，当次最后 framebuffer 为 `1408×720`。本包需要该类显示条件下的稳定高分辨率场景读数。 [D17-T01 覆盖](../2026-12-11-verify-opengl-baseline-conformance/coverage.md) · [D17-T02 原生结果](../2026-12-11-complete-runtime-performance-sampling/tasks.md#a-final-verify) · [三路径画质参考](../../../../Docs/Performance/PathComparisons.md#quality)

## Goals / Non-Goals

**Goals**　用一套版本化配方将正常编辑器成本、实际参绘工作和匹配的 OpenGL 画质证据连起来，能重放会影响后续决策的负载，并能定位需要优化的 owner。 [基准规格](specs/project-baseline/spec.md) · [架构 11.4](../../../../Docs/Architecture/Lifetime.md#diagnostics) · [架构 12.2](../../../../Docs/Architecture/Lifetime.md#benchmark)

**Non-Goals**　具体优化的接口、算法与代码落在后续聚焦 change。连续运行、资源压力、安装和其它后端各有独立工作包。 [阶段边界](../../../../Docs/History/Initial.md#d17-t04) · [后续阶段](../../../../Docs/History/Initial.md#legacy)

## Decisions

<a id="workloads"></a>
### 冻结正式产品上的代表负载

以正式 Release `Physara.exe` 为测量对象，首轮目标是 D17 已验收的 Windows x64/MSVC、Intel RaptorLake-S Mobile / OpenGL 4.6 Core 系统，记录此次实际版本、驱动和屏幕。默认保留可见窗口、正常工作区和叠加，使用 `--benchmark-vsync=0` 并核对实际交换区间。默认窗口请求为 `1280×720`，运行以真实客户区、缩放、View 画布和有效矩形入表。每组以 120 个合格预热帧、240 个合格采样帧为共同起点。若预检显示预热不足，登记原因并统一调整受影响的比较组后再冻结。按活跃角色选取以下各行，避免为所有负载逐项组合 AA、画质档和效果。 [当前支持范围](../2026-12-11-verify-opengl-baseline-conformance/tasks.md#a-final-verify) · [正式采样命令](../../../../Docs/Build.md#runtime-benchmark)

| 负载 | 输入与最小对照 | 入表时需验证的实际工作 |
|---|---|---|
| 小场景 | 原版 `ForwardReference.scene.json`，Forward、None，保留原相机、曝光、环境和灯。相同设置两次独立运行，用于量化常态波动。 | 原资产与环境角色、三个实际灯、正常编辑器全链。用已知接收面、标尺和环境方向核对画质。 |
| 多实例 | 用同一个索引四边形和核心材质，在固定相机与光照下对照 1 个和 `16×16` 个同源可见实例。多实例均匀布置在同一取景范围，保留可辨的格间与角部标样。使用 Forward、None。 | 对应实例和表面实际参绘。登记像素覆盖变化，区分可绘项、间接记录和实际原生 Draw。用准备、图声明、绑定和上传验证成本归属。 |
| 多灯 | 用 D10 的相机前 5.1 m 接收面和前 32 个点光生成有限列表组。溢出组由原版参考场景移除环境，保留原三灯，再加入 80 个白色点光，均位于 `(-2.5,-1.2,2)` m、`0.01 cd`、`40 m`，复用 D17-T02 的真实全表退路输入。每组分别跑 Forward、Forward+、Deferred，None。 | 有限列表组的两条 Froxel 路径实际使用有限列表。溢出组的总灯数为 83，完整局部灯表为 82，实测 overflow 及受光接收区域的退路。两组按各自工作集比较，场景与灯分布差异随结果记录。 |
| 复杂静态几何 | 单个索引 Primitive 表示有起伏的连续表面。用固定折线剖面和同一边界生成 `32×32` 与 `256×256` 四边形网格，折线转折落在两种格点上。每格两个三角形，保持同一 32 位索引格式、材质和相机。使用 Forward、None。 | 在实际可见、材质与 Draw 拓扑接近的条件下对照 `2,048` 与 `131,072` 个提交三角形。以接受的索引范围、代表深度和覆盖检查输入，计数口径是提交的几何量。 |
| 不透明扩展 | 采用可辨方向且无遮挡的 12 个不透明表面，7 个核心受光、4 个 lit clearcoat、1 个 Unlit。固定可辨高光的点光和相机，三路均用 None。 | 实测 `ForwardExtension` 分子为 4，分母为 12，Unlit 单列。核对实际执行覆盖、各路行数和 clearcoat 高光标样，记录 GBuffer 与逻辑附件读写。 |
| 透明 | 小型程序化场景中布置条纹不透明背景、有效厚度和无剪切变换的 OPAQUE transmission/volume，以及顺序可辨的两层 BLEND。保留折射前后受遮挡和可见区域。三路均用 None。 | 透明前背景及实际 mip、折射和有序混合均参与。采集代表性深度及稳定区域的不同颜色，区分只有不透明、退成薄壁或较近透明层顺序改变的结果。 |
| 高分辨率 | 固定 16:9 正交相机、核心受光面与方向明确的斜边，Forward、FXAA、请求及有效比例 1.0。同一显示器及 DPI 使用默认尺寸和较大窗口，优先选用用户提供的 `2560×1600` 屏幕。 | 高档有效场景渲染矩形至少 `1920×1080`，并记录显示画布及图像矩形、客户区、缩放和实际 FXAA。大窗从品质冻结前保持稳定。尺寸间的对照说明像素规模与成本。 |

小场景直接使用已有第一方授权资产。多灯按已记录的参数重建，其余负载用简单程序化几何和固定材质。对多实例、几何、扩展、透明和高分辨率组，配方登记实际 TRS、材质、光照、曝光、关键样点和编码规则，锁定后生成固定字节。派生输入、生成脚本和回放工具放 `build/d17-t03/`，按原路径布置到 exe 同级的 `Assets` 私有树。场景沿原生导入和文档合约取得真实模型 `sourceVersion`，版本与实际加载依赖一同核对。三路径文档只改变路径请求，其余场景内容要能逐项对账。第一方资产和程序化夹具使复测能以可追溯的授权输入完成。 [参考资产与许可](../../../../Assets/README.md#forward-参考场景) · [32 灯配方](../../../../Docs/Performance/PathComparisons.md#many-lights-fixture) · [实际全表退路](../2026-12-11-complete-runtime-performance-sampling/tasks.md#a-final-verify) · [文档持久化规格](../../../specs/scene-document-persistence/spec.md)

<a id="quality-gates"></a>
### 按生产阶段和有效输入确认画质

原生计时在正式产品的固定输入运行内完成。每组的画质证据可来自已匹配且可核验的既有回执，或同配置单独捕获。捕获时用编辑器截图或开发副本的既有图导出、异步读回及完成凭据。以同次捕获的正常主 View 和接受提交定位真实图像，以候选、有效文档、资产与实际程序、相机/曝光、画布/矩形、品质、灯和参绘角色把它和计时配置对账。票据只在各自运行内标识生产者。对会延长资源活性或改变图计划的读回，另核对无读回的正常接受工作、有效品质和消费者。这样保留了正式采样的成本口径，也能补到 PNG 无法显示的深度和光学语义。 [渲染与显示阶段](../../../../Docs/Architecture/Frame.md#paths) · [截图来源](../../../specs/editor-screenshot-capture/spec.md) · [显示与读回合同](../../../specs/display-post-processing/spec.md)

| 画质门槛 | 判定口径 |
|---|---|
| 固定参考与三路径 | 小场景用既有参考样点的独立物理和显示预期。三路径组从自身匹配的 Forward 接受输出建立同栅格参照，连续受光区按预曝光线性 HDR 逐通道 `2^-12 + 0.01 × abs(Forward)`，稳定 D32 样点按解析深度绝对误差 `2e-6`，覆盖、正常生产角色和可见轮廓按已登记的分类核对。背景或边缘带先按几何和取样足迹登记，保留最大误差、越界坐标和归因。`SceneHDR` EXR 已去除预曝光，比较时按实际元数据换算到判据域。 |
| 多实例与几何 | 覆盖落在已登记的格区或轮廓内，近角、远角及接收面采样符合独立几何预期。细化组沿原剖面核对相同位置的 D32 和表面响应，检查没有错版本或拿错实例。 |
| 灯与扩展 | 两档多灯各用自身完整输入的 Forward 作为对照。有限列表与全表路径有实际接收面样点及对应的灯工作，格溢出比与受光像素退路比例使用各自可观测的分母。扩展组验证指定标样的 clearcoat 受光响应，分子/分母、Unlit 与 `executedForwardExtension` 同时核对。不同路径允许使用包中各自的真实程序，保存程序清单并核对同一 Shader 构建输入。 |
| 折射与排序混合 | 按 D13 核对透明前背景、最终合成、透明前及代表性 Reverse-Z D32 的正确阶段。用预定的条纹折射、前后层和遮挡样点，加上独立 `over` 预期证明实际贡献。稳定区域采用 D13 的 HDR 与深度量化界。 |
| 高分辨率与显示 | 两档按实际有效矩形投影到同一场景位置，核对边缘方向、平坦区的色值、FXAA 边缘足迹、留边及一次显示编码。使用 ViewOutput 和实际渲染布局验收，记录两档的空间采样差异。高档的边缘响应采用匹配的滤波前颜色或同栅格 None 捕获作对照。 |

登记样点及允许误差先于结果。旧报告的数值界须有相同的颜色阶段、域和量化条件。D11 的阴影和 IBL 判据、D13 透明判据、D14 屏幕效果和 D15 时域、镜头与显示判据各按相关负载适用。D17-T01 九组合继续承担对应支持覆盖。若引用带历史的观察组，须核对已进入对应稳定历史阶段以及匹配相位。出现失配时留存原门槛和失败证据，输入修正后复测受影响组。 [参考场景规格](../../../specs/forward-reference-scene/spec.md) · [三路径门槛](../../../../Docs/Performance/PathComparisons.md#quality) · [D13 最终回放](../2026-12-01-integrate-static-transparency/tasks.md#final-verification) · [D14 判据](../2026-12-03-verify-screen-space-effects-across-paths/design.md#quality) · [D15 判据](../2026-12-06-verify-temporal-lens-and-display-pipeline/design.md#quality)

<a id="sampling-analysis"></a>
### 复算分布并验证成本归属

固定清单包括源码 commit 与相关工作树内容、exe、Shader 包与实际装载程序、资产与可见工作集、OS/驱动、当前显示连接与 DPI、UI 范围、VSync、采样数、运行顺序及预热条件。用正式 Runtime 的原样 JSON v1 保存行级证据和状态。按每次运行的接受票据、View、栅格及宿主轮次重算。CPU 工作采用 `ui + scenePreparation + graphDeclare + graphCompile + graphExecute`，已嵌套的时间单列。CPU 工作、Ready GPU 和 PresentWait 分别计算样本数、median 与最近秩 p95。宿主等待使用 `hostRounds` 的阶段、轮次和总时长，槽忙包括当轮没有合格交换的等待。GPU 缺样保有原因和空数值，Ready 子集随其覆盖提交。采用 GPU 分布做对比决策时补足受影响组的可比区间。原生绑定、Draw/Dispatch、分配、上传及资源范围各按当前报告口径记录，逻辑附件、池和估计驻留明确标明来源。 [Runtime 采样报告](../../../../Runtime/BenchmarkReport.cpp) · [统计合同](../../../specs/render-frame-statistics/spec.md)

先用实例、几何、集光、扩展、透明和有效像素的受控负载变化解释具体阶段。优先基于既有 CPU 分段、整图 GPU、宿主等待和实际计数，出现归因缺口时只对一个相关组补采既有 Graph/片段区间，记录观察工作增加的成本和范围。D08 的执行链证据用于对照准备与图声明口径。某个阶段只能观察到整图增量时，结论限定在整图，具体阶段归因待直接证据。缺少物理显存或实际带宽时保留不可用字段。 [统计与查询](../../../../Docs/Architecture/Lifetime.md#diagnostics) · [D08 对照协议](../2026-11-23-verify-execution-chain-and-idle-cost/design.md#benchmark-protocol)

先以重复的小场景核对稳定性。若某项差异值得优化，锁定能定位 owner 的最小对照，以交错顺序重复两轮并记录各轮分布。主指标的差应方向一致，幅度能超过同条件复测的波动，且有相应阶段或工作计数能解释。候选记录目标机、相关代码 owner、实际成本、预计验证指标及资源代价。后续 before/after 重新锁定相同场景与工作量，沿用明确的画质门槛并同时报告收益及代价。瓶颈无法定位或重复时，保留观察值与原因。 [性能报告边界](../../../../Docs/Architecture/Lifetime.md#benchmark)

<a id="baseline-record"></a>
### 保存可重建的基准证据

用 `build/artifacts/d17-t03/` 保存原始 JSON、标准错误、像素证据及摘要。记录可以随 build 清理后重建的配方、命令和结果索引。归档以相对的产物标识和内容摘要登记临时数据，永久链接指向版本化工件和有意义的原有规格。确定多个后续 change 或持续回归会消费实测结果时，整理一个 `Docs/Performance/OpenGLQualityCostBaseline.md`，保留必要配置、数据、局限和可复测步骤。其余结果与复核依据写入本 change 的 tasks。 [文档职责](../../../../Docs/Architecture/Lifetime.md#project-docs) · [既有报告先例](../../../../Docs/Performance/PathComparisons.md#three)

基准记录同时保留输入的字节与规范化内容身份、正式报告与画质回执的摘要和原预登记判据。对存储量化的标样校准单独记录。按实际受光分支核验 Froxel 退路范围，正式计时使用无额外观测的运行。后续性能候选的资源与 GPU 波动验收条件随测量报告登记。 [基准索引](../../../../Docs/Performance/OpenGLQualityCostBaseline.json) · [画质选区](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#quality-oracles) · [Froxel 优化边界](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#froxel-follow-up)

## Risks / Trade-offs

| 风险 | 核查方式 |
|---|---|
| 用屏幕或窗口请求值代替实际 View 尺寸 | 保存实际 framebuffer、缩放和两套 View 矩形。高档未达到有效栅格下限时保留相关结果与缺口。 |
| 画质与计时使用错场景/旧票据，或减少实际工作 | 核对跨运行输入清单及运行内生产凭据，用一项布局或 View 失配和一项丢扩展的反例检查比较资格。 |
| 捕获读回或细分计时改变图活性和等待 | 用独立的无观察正式采样，核对两边常规生产角色与提交结果。独立观测保留自己的区间范围。 |
| 多灯、材质或片元规模变化被解释为代码优化 | 将实际路径、输入及期望变化登记在比较组，复算 CPU/GPU/等待并保留归因证据。不同规模留下各自覆盖和成本。 |
| 缺样或系统抖动产生偶然的尾部结论 | 核对样本资格、GPU 终态和目标硬件复测。仅补采受影响的组，仍无法归因时明确适用限制。 |
| 临时夹具清理后只能找到旧读数 | 从原资产、配方与构建身份在新 staging 目录重建代表性派生输入并核对内容，稳定报告保存配方与原始产物身份。 |
