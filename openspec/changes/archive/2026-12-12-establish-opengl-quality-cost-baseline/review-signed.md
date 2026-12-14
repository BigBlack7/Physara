# Code Review

> 本页为共同签收问题单的归档阅读副本，已调整链接以供回查。原件 SHA-256 为 71d4efab73ba105480fa3ac7b094f097c004bbed979fde752dbe43aa182ce247。 [签收原件](../../../../build/artifacts/d17-t03/final-verify/signed/review-signed-original.md)

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查无需关注 build 目录内容，只审核 Spec 实际开发内容。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | 第 1 轮 B 复核通过，CR-001 至 CR-005 全部关闭。两个 Change 共同签收，交 A 最终验证、同步与归档 |
| 模式 / 关联范围 | D17-T03 联合变更审查，覆盖 [画质与成本基准](tasks.md#a-quality-gate) 及其 [Deferred HDR 精度子 Change](../2026-12-12-correct-deferred-hdr-precision/tasks.md#a-precision-evidence) |
| Agent-A / Agent-B 会话 | A 为原开发会话，B 为维护者调度的本次独立审查会话 |
| 待审版本 | `v2.0@9cf9d4b1e3b87896def522c43dbb0a6e78d6cffe` 加当前工作树，含 B 补齐注释的 [Core.frag](../../../../Shaders/Passes/GBuffer/Core.frag) 与本轮基准记录。见 [整改候选清单](../../../../build/artifacts/d17-t03/a-correction-1/handoff.json) 及 [重建包身份](../../../../build/artifacts/d17-t03/a-correction-1/candidate.json)。[首轮计时身份](../../../../build/artifacts/d17-t03/precision-final/candidate.json) 保持原登记。 |
| A 建议的审查档位 | **Y，GPT-6.2 Astra，`high`**。重点独立核对法线原值、原生附件舍入、全表退路下的窄高光，以及画质、计时与实际图工作跨样本配对。生产修改集中在一处，关键判断可逐项重放。 [审查分级](../../../../Docs/Iteration/AgentModels.md#review-tier) |
| B 实际审查配置 | 维护者已调度 B。实际档位、模型与推理级别待维护者确认，沿用 [调度记录规则](../../../../Docs/Iteration/AgentModels.md#review-tier)。 |
| 审查覆盖 / 排除项 | 核心 G1 的最近 binary16 舍入、原门槛及直接消费者，七类基准的比较资格、分布与 Froxel 归因。覆盖一台 Windows x64 / Intel RaptorLake-S Mobile / OpenGL 4.6 驱动 `32.0.101.6129`，含实际 `2560×1600` 屏的高分辨率对照。其它设备、后端和长时压力按对应工作包验收。 |
| 检查入口、结果与限制 | 下列 A 和 B 记录包含正式计时、开发捕获和被复用的原始样本。A 整改的 Native 短跑用于复核交付、分支范围和画质。 |

### A 交审证据

- 原始 83 灯 Deferred 同一工作集重现 5 点超差。逐字段对照定位核心 G1 法线 XY 的向零舍入，精度修正选择最近的 binary16 坐标，中点取偶。复验沿用原 `2^-12 + 0.01 × abs(Forward)`，537,933 个连续区域像素零超差，D32 逐字节一致、覆盖零变化、显示最大差 1 色码。两条 Froxel 路均实际交付 82 个局部灯完整表。 [精度定位](../2026-12-12-correct-deferred-hdr-precision/tasks.md#a-precision-evidence) · [修后画质](../../../../build/artifacts/d17-t03/precision-final/quality-audit.json)
- Release 的 `StaticCoreGBuffer` 重建及独立输出字节对账通过，2 阶段校验沿用同一 ABI。32 灯、扩展和透明三路的角色与画质均通过。独立 GBuffer 读回与近邻、舍入中点、次正规数对照通过。SAO 和 SSR 同一核心表面及真实前驱完成正常颜色交付。 [包校验](../../../../build/artifacts/d17-t03/precision-final/package-check.log) · [原生消费者复验](../../../../build/artifacts/d17-t03/precision-final/surface-witness/audit.json) · [子 Change 本地验收](../2026-12-12-correct-deferred-hdr-precision/tasks.md#a-release-replay)
- 基准 20 组和两组 Froxel 定向复测共 5,280 个合格样本，其中 6 组实跑复采，16 组按身份复用。修后追加 240 个 32 灯样本。另有 480 个原版 32 灯同画质成本控制，交错配对方向不一致。首轮 83 灯原始读数及画质资格随各自回执留存。 [基准报告](../../../../Docs/Performance/OpenGLQualityCostBaseline.md) · [原始证据复算](../../../../build/artifacts/d17-t03/precision-final/cost-audit.json)
- A 按脚本中的正式 Runtime 参数、开发捕获及原判据运行。B 可核对封存证据，用独立暂存及证据目录复跑原始和修复候选。原夹具及判据由父 Change 登记。 [正式复测入口](../../../../build/d17-t03/PrecisionFinal.py) · [复算入口](../../../../build/d17-t03/PrecisionAudit.py) · [公开复测配方](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#replay)

### B 首审记录<a id="initial-review"></a>

- 审查基线为表中 HEAD，无暂存改动。编辑前按 [A 清单](../../../../build/artifacts/d17-t03/precision-final/handoff.json) 核对 4 份已跟踪修改、12 份未跟踪输入、251 项已登记证据，按候选清单核对正式 exe、捕获程序、381 个包、43 个资产文件和夹具清单。四组三路径场景去掉 `opaquePath` 后分别一致。审查范围限于本轮生产差分、直接消费者和登记的验收依据。
- 核对 [核心批次选择](../../../../Engine/Renderer/Draw/StaticDraw.cpp)、[输出位置](../../../../Engine/Shader/Interface/StaticForward.json)、[附件映射](../../../../Engine/Renderer/Paths/ForwardShaderKeys.hpp) 及 [图写入](../../../../Engine/Renderer/Paths/Forward.cpp)。位置 3 对应逻辑 G1。沿 [八面体编码](../../../../Shaders/Material/OctNormal.glsl)、[核心解码](../../../../Shaders/Material/CoreGBuffer.glsl)、[Deferred 光照](../../../../Shaders/Passes/Deferred/Lighting.glsl)、[SAO](../../../../Shaders/ScreenSpace/AmbientOcclusion.glsl)、[SSR](../../../../Shaders/ScreenSpace/ReflectionTrace.glsl) 和 [GBuffer 预览](../../../../Shaders/Passes/SurfacePreview/GBuffer.frag) 检查。修正限定于核心 G1.xy，辅助路由、G1.zw、深度重建和受光公式未改。用独立 binary16 转换核对 6 个实测点及 6 个边界输入，均与[原生 G1](../../../../build/artifacts/d17-t03/precision-final/surface-witness/audit.json)一致。复查位置、基色、粗糙度和 XY 的单项对照，只有 XY 修正消除 5 点超差。
- B 在上述 Intel 设备以 A 交审包运行 `Lights83-*.scene.json`，客户区 `1280×720`，VSync 0，4 个合格预热、12 个样本，四次均正常退出且各有 12 个 Ready GPU 区间。[正式 Deferred](../../../../build/artifacts/d17-t03/b-review-1/formal/report.json) 的场景、窗口、实际程序和冻结 View 与原正式报告一致。开发捕获按各自的 [Forward 票据 17](../../../../build/artifacts/d17-t03/b-review-1/forward/witness.json)、[Forward+ 票据 15](../../../../build/artifacts/d17-t03/b-review-1/forward-plus/witness.json)、[Deferred 票据 18](../../../../build/artifacts/d17-t03/b-review-1/deferred/witness.json) 核对。三路 HDR、D32、显示分别与 A 修后捕获逐字节一致。
- B 从原始图按有效矩形 `(203,0,857,643)` 去一像素外圈，再剔除 Forward 四邻域中覆盖改变或深度差大于 `0.001` 的像素。537,933 个稳定像素按原 HDR 公式逐 RGB 通道复算，A 旧版 Deferred 恰有原 5 点超差，B 修后重放为 0。三路覆盖及 D32 一致，最大显示差 1 色码。两条 Froxel 路交付 83 灯、262,133 条索引和每次退路 82 条局部灯。
- 按 [Runtime 报告实现](../../../../Runtime/BenchmarkReport.cpp) 独立复算主表 22 组及 3 组追加对照共 6,000 行，包括旧版 32 灯 480 行。逐组核对正式与捕获的场景、设备、程序、窗口、View、原始报告身份和捕获票据。CPU 五段求和、Ready GPU、Present 的 median 和最近秩 p95 及原生计数与 [A 复算](../../../../build/artifacts/d17-t03/precision-final/cost-audit.json) 一致，公开表有 CR-004。另查[首轮交错原始对照](../../../../build/artifacts/d17-t03/focused-evidence.json)与 [列表构建](../../../../Engine/Renderer/Lighting/Froxel.cpp)，复算原两对准备差约 64.476 和 65.348 ms。原交错对照与修后首轮复采分别取数。
- 32 灯、扩展、透明、两档 FXAA 和 SAO/SSR 复用 A 原生记录，抽查接收面深度、条纹底色、材质角色、栅格与屏幕消费者。B 未重新采集长窗口成本、全套图像或跨设备数据。原版精度定位使用 A 原生记录。

<a id="a-correction-1"></a>
### A 第 1 轮整改复验

- 纳入 B 的完整 Shader 注释。正式 Release 目标重新构建，包 SHA-256 为 `bd37403488edb1e1e357688bf65306f1345a16429b60a694a72811827e5b5fdd`。与首轮修后计时包相比，顶点、片元阶段摘要和 ABI 一致。原始报告保留各自的实际包身份。新候选的 32、83 灯 Deferred 各完成 4 个合格预热和 12 个正式样本，独立捕获的 HDR、D32 和显示与原验收逐字节一致。 [本轮候选身份](../../../../build/artifacts/d17-t03/a-correction-1/candidate.json) · [ABI 校验](../../../../build/artifacts/d17-t03/a-correction-1/package-check.log) · [正常采样与观测对账](../../../../build/artifacts/d17-t03/a-correction-1/route-audit.json)
- 基准的 120/240 正式采样继续使用已登记的合格长窗口。本轮新增独立分支观测、发布配方重建与定向验收。每项修正和检查都按原 CR 编号登记。 [整改候选清单](../../../../build/artifacts/d17-t03/a-correction-1/handoff.json) · [B 首审原件](../../../../build/artifacts/d17-t03/a-correction-1/b-first-review.md)

<a id="b-recheck-1"></a>
### B 第 1 轮整改复核与签收

- 签收版本为 `v2.0@9cf9d4b1e3b87896def522c43dbb0a6e78d6cffe` 加 [整改交接清单](../../../../build/artifacts/d17-t03/a-correction-1/handoff.json) 所列工作树。清单 SHA-256 为 `f94791b23b383491ea2427cd6e769266306ca4b3051bd2b6863a3e5be185dd64`。签收前逐项匹配 17 份工作区文件、67 项补充证据及首轮 251 项登记证据。B 本次仅更新问题单和两个 tasks 的复核记录。
- 核对 [候选](../../../../build/artifacts/d17-t03/a-correction-1/candidate.json) 的来源与正式暂存目录 `build/d17-t03/a-correction-1/current`。D17-T02 封存的 Release 程序、24 个库、10 个 Runtime 对象、31 个生成头和原包清单与基准来源一致。整改正式和观测目录的 381 个包及 43 份资产分别匹配清单和已登记的观测替换。用于签收的 exe SHA-256 为 `f2b17debba7f9f4a35546566b01cad197f46c17ab0d09ddcf57841baf8138e17`。通用目录 `build/bin/Release/Physara.exe` 的摘要以 `1535cc3a` 开头，未用于本次结论。A 最终验证按实际候选身份配对。
- 32、83 灯 Deferred 各复用 A 的 4 帧预热、12 个 Ready 样本及配对图像。与原计时配置核对，冻结场景、设备、视图、窗口一致，已加载程序仅核心包内容身份变化。核对首审独立编译包、正式包和阶段摘要后，三份输出 HDR、D32、视口分别逐字节重现。本次 B 直接复算原生读回与逐行报告，复用首审 B 的 83 灯原生捕获，未新增 GPU 采样。结论限于交接设备及场景。

## 问题与整改

### CR-001 [P1] 清理临时产物后无法核对基准输入和原画质判据

- 位置：[基准报告第 3、12–14、64–80 行](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#replay)，[基准 tasks 的输入与验收记录](tasks.md#a-local-evidence)。
- 依据：[可重建基准](specs/project-baseline/spec.md#requirement-publish-a-replayable-opengl-quality-and-cost-baseline)、[画质比较资格](specs/project-baseline/spec.md#requirement-qualify-cost-comparisons-using-matched-production-outputs)、[证据留存设计](design.md#baseline-record)。
- 问题：版本化记录给出了 exe 和核心包摘要，但派生资产、各场景与原始计时报告的标识仅可从临时清单取得。报告要求清理后重新冻结，届时无法判断重建输入和原比较组是否相同。独立暂存复跑仍使用了临时生成器。只查版本化记录也无法还原 537,933 像素的选区，例如有效矩形外圈、四邻域覆盖和 D32 跳变阈值，以及显示允许差。透明混合实测误差约 `0.000315`，临时[判据](../../../../build/artifacts/d17-t03/quality-criteria.json)只列 `stableBlendAbs=0.000008`，[量化说明](../../../../build/artifacts/d17-t03/quality-oracle-notes.json)另计 `0.0006` 存储余量。清理后无法据现有报告复判这项独立标样。三路径 HDR 原门槛的复算通过。
- 整改与验证要求：在版本化报告或 Change 工件保留紧凑的分组索引，列出原输入和报告标识、复用关系及可核验的场景参数或规范化内容身份。补齐原选区、关键样点、量化与容差的来源，区分预登记判据和后续校准。仅使用版本化配方在新目录还原一组派生输入，和原身份、实际工作对账。用保留的原始图独立复算上述选区及混合值。无需提交测试脚本或原图。
- [x] A 已整改并自检
- A 修正与证据见 [版本化基准索引](../../../../Docs/Performance/OpenGLQualityCostBaseline.json) 和 [画质选区与标样](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#quality-oracles)。索引保留 20 个场景、7 个 GLB、报告摘要与复用关系，并分别留存预登记判据及量化校准。从版本化配方在空目录生成 Panel 和两份实例场景，三份文件逐字节匹配原夹具，导入源版本一致。正式 Runtime 各接受 6 帧并交付 1/256 个实际可见 Primitive。在旧版和修后原始图独立复算 537,933 个连续区像素、13,118 个边带像素及混合标样。 [空目录重建](../../../../build/artifacts/d17-t03/a-correction-1/from-docs-rebuild.json) · [独立图像复算](../../../../build/artifacts/d17-t03/a-correction-1/quality-oracle-audit.json)
- [x] B 已复核通过
- B 复核与证据：仅用[发布配方](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#rebuild-instances)和仓库参考曝光在内存重建 Panel、1/256 实例场景，三份 SHA-256 及源版本与[索引](../../../../Docs/Performance/OpenGLQualityCostBaseline.json)一致。核对 A 两组各 6 个 Ready 样本的实际工作，复算 7 个 GLB、20 个场景、25 个计时组、6 个被替换组和 2 个短跑的身份。预登记判据与校准分别匹配原记录。以首审 B 的 Forward 和整改 Deferred 读回复算 537,933 个稳定像素，边带 13,118，旧 5 点超差、现 0 点，覆盖和 D32 一致，最大显示差 1 色码。

### CR-002 [P2] 公开配方会改变透明条纹颜色和 32 灯相机位置

- 位置：[复测步骤 2 和表中 Lights32、Transparency 行，第 67、74、77 行](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#replay)。
- 依据：[冻结负载](design.md#workloads)、[D10 相机和接收面](../../../../Docs/Performance/PathComparisons.md#many-lights-fixture)。
- 问题：按 `i=0..11` 计算中心时，配方写作奇数蓝、偶数橙。实际 GLB 和三路[透明前背景](../../../../build/artifacts/d17-t03/precision-final/capture/transparency-deferred/witness.json)均为偶数蓝、奇数橙。在世界坐标 `(1.03,0.1)` 命中第 7 号橙条纹，红通道约 `0.64990`，最终为 `0.67090`。照文字重建会换成蓝底。另按默认相机 `z=8` 和 32 灯行只改近远面，接收面视深为 13.1 m，D32 为 `0.345`。实际[相机](../../../../build/artifacts/d17-t03/precision-final/runs/lights32-deferred/report.json)在原点，视深 5.1 m，D32 为 `0.745`，会选取不同的 Froxel 层。
- 整改与验证要求：明确零基偶蓝奇橙，写清 32 灯对默认相机的覆盖。按修订配方核对条纹 0、1、7 和双层混合点，以及 32 灯相机、接收面深度和有限列表样点。保持现有夹具和比较域。
- [x] A 已整改并自检
- A 修正与证据见 [复测配方](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#replay) 和 [原始标样复算](../../../../build/artifacts/d17-t03/a-correction-1/quality-oracle-audit.json)。三路透明前条纹 0、1、7 分别为蓝、橙、橙，`(1.03,0.10)` 红通道由 `0.64990234375` 的底色合成为 `0.6708984375`。32 灯组的实际相机在世界原点、视深 5.1 m，读回 D32 约 `0.745`。两条 Froxel 路的代表像素均命中 3889 格的 3 个有限候选。
- [x] B 已复核通过
- B 复核与证据：按[修订配方](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#replay)从三路紧凑背景和工作画布分别取样，条纹 0、1、7 均为蓝、橙、橙。正序混合最大误差约 0.000315，小于 0.000608，反序约 0.09094。三路 32 灯原点相机在像素 (245,602) 读得 D32 约 0.745000005。两条 Froxel 路均为 3889 格、3 个有限候选。

### CR-003 [P2] 多灯组缺少受光像素实际走全表退路的范围

- 位置：[画质与实际工作第 12 行](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#quality-results)，[画质复算](../../../../build/artifacts/d17-t03/precision-final/quality-audit.json) 的 `finite_lights`、`overflow_lights`。
- 依据：[灯与扩展的两种分母](design.md#quality-gates)、[退路范围](specs/project-baseline/spec.md#requirement-qualify-cost-comparisons-using-matched-production-outputs)。
- 问题：`10,340 / 13,608` 是网格溢出比例，`82` 是每次退路的局部灯行数。代表点证明 4352 格溢出、3889 格有 3 个候选，但没有受光像素分母和实际全表次数。[Shader 查询](../../../../Shaders/Lighting/FroxelLighting.glsl)还会在位置误差跨格时返回无效格并走全表，零溢出也不能推出零退路。五点定位只覆盖窄高光，无法判断优化前后受光区域的遍历工作是否保持。
- 整改与验证要求：对 32、83 灯的 Forward+ 和 Deferred 分别给出已界定接收区域内受光像素数、实际全表像素数及比例，区分溢出和无效格，说明覆盖和 Unlit 的处理。可用独立开发观测，核对原接受输入、正常颜色和候选身份，计时继续使用无观测报告。无需添加产品计数器。
- [x] A 已整改并自检
- A 修正与证据见 [受光像素与实际退路](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#froxel-pixel-coverage) 和 [同票据原生分支复算](../../../../build/artifacts/d17-t03/a-correction-1/route-audit.json)。Forward+ 与 Deferred 分别验证。32 灯各有 518,535 个受光像素，全部为有限列表。83 灯各有 77,079 个受光像素，全部因溢出走全表，每像素 82 行。两组两路的无效格退路均为 0。观察排除背景和 Unlit，并逐像素核对覆盖。工作色 RGB、D32 和显示与正常捕获逐字节一致。
- [x] B 已复核通过
- B 复核与证据：检查观测与生产 Shader 差分，标记来自实际受光分支。独立从[四次原生捕获](../../../../build/artifacts/d17-t03/a-correction-1/route-audit.json)的 RGBA16F 原始 alpha 还原分支图，逐像素与登记图、正常覆盖和 83 灯 G3 核对。32 灯 Forward+ / Deferred 票据 20 / 22 各为 0 / 518,535 全表，83 灯票据 17 / 19 各为 77,079 / 77,079 全表，均因溢出，各遍历 6,320,478 行。四组无效格均为 0，RGB、D32、显示与对应正常捕获逐字节一致。

### CR-004 [P2] 扩展 Forward+ 的 Present 中位数与原始行不符

- 位置：[基准报告第 42 行](../../../../Docs/Performance/OpenGLQualityCostBaseline.md)，[原始采样](../../../../build/artifacts/d17-t03/runs/extension-forward-plus/report.json) 的 `samples[].presentWaitMs`。
- 依据：[时长与资源分布](specs/project-baseline/spec.md#requirement-report-attributable-timing-and-resource-distributions)。
- 问题：240 个交换样本升序排列，第 120、121 个分别为 `0.1257` 和 `0.1258` ms，均值 `0.12575` ms 与原始 summary 一致。按表中三位小数应为 `0.126 / 0.155` ms，表中写成 `0.127 / 0.155`。
- 整改与验证要求：修正该行，从已登记的原始行按统一舍入复算表格。保留独立的宿主等待和 Present 口径，无需重新计时。
- [x] A 已整改并自检
- A 修正与证据见 [成本表](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#稳态成本) 和 [22 组原始行复算](../../../../build/artifacts/d17-t03/a-correction-1/cost-table-audit.json)。从原始十进制数计算 median 和最近秩 p95 后统一四舍五入。扩展 Forward+ 的 Present 更正为 `0.126 / 0.155 ms`。同一规则将 32 灯 Deferred 的 CPU p95 更正为 `4.592 ms`。5,280 行通过，宿主等待仍按原口径列账。
- [x] B 已复核通过
- B 复核与证据：按[公开表](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#稳态成本)的十进制规则独立复算 22 组共 5,280 行，CPU、Ready GPU、Present 的 median / p95 及 Draw、绑定、上传中位数全部匹配。Present 中位数 0.12575 ms 显示为 0.126 ms，32 灯 Deferred CPU p95 为 4.5915 ms，显示为 4.592 ms。

### CR-005 [P2] Froxel 优化候选缺少资源代价的接受条件

- 位置：[83 灯 Forward+ 的成本归因第 61 行](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#froxel-follow-up)、[基准任务 3.3](tasks.md)。
- 依据：[聚焦优化候选的资格](specs/project-baseline/spec.md#requirement-derive-focused-optimization-candidates-from-measured-bottlenecks)。
- 问题：准备阶段降低至少 15 ms 有复测依据。当前只要求报告 GPU、上传、绑定和池容量变化，未说明能接受什么代价。例如增加常驻缓存或扩大每帧上传换取 15 ms 后，现有条件无法判定候选是否仍合格。
- 整改与验证要求：基于已有工作量、容量和波动，明确哪些成本允许增加、哪些需保持或超出时另行决策。可用现有 83 灯目标和 32 灯控制说明如何判断。若尚不能定义接受条件，保留热点观察并将优化立项资格标为待定。此项无需实施优化。
- [x] A 已整改并自检
- A 修正与证据见 [Froxel 优化的资源接受条件](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#froxel-follow-up)。为 83 灯主目标和 32 灯有限列表控制登记现有图池、上传池、上传和原生操作上限。允许在同一容量内重排或复用 CPU 临时存储，峰值以同期原版为上限，新增常驻缓存额度为 0。两轮配对均须达到 83 灯准备中位数降低至少 15 ms 的目标，GPU 及 32 灯准备的中位数和 p95 以同期两轮原版上界验收。超过资源界限的方案提交量化代价供维护者决策。 [工作与资源复算](../../../../build/artifacts/d17-t03/a-correction-1/cost-table-audit.json)
- [x] B 已复核通过
- B 复核与证据：逐项核对[接受条件](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#froxel-follow-up)。32 / 83 灯 Forward+ 每帧最大上传分别为 2,181,534 / 2,182,334 B，图池峰值 52,281,172 / 36,026,772 B，上传池峰值 13,531,968 / 12,483,392 B。两组 Draw / Dispatch / 绑定均为 10 / 0 / 55，稳态新增原生存储为 0。两轮收益、同期 GPU 和 32 灯控制、临时峰值、零新增常驻缓存和超限决策均已明确。此处只验收立项条件。

优先级用于排序：P0 紧急阻断，P1 高风险，P2 一般缺陷/规范问题，P3 局部可读性问题。所有正式问题均须关闭或由 B 有依据地撤回；非阻塞建议单独注明。撤回保留理由，不勾选为已修复。

## B 的注释覆盖

本轮唯一修改的生产文件已通读，相关消费者沿用现有合同。

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| [Core.frag](../../../../Shaders/Passes/GBuffer/Core.frag) 全文 | 补充核心批次、输出映射及 SurfaceAux 后继覆盖 | 说明单位世界法线、G3 最终资格、MASK 丢弃和深度，保留 G0 与 G2 说明 | 补充导数先于覆盖分歧、最近偶数舍入和次正规步长、G1.zw 字段 | 注释无已知缺口 |

B 只改注释。独立编译的 [交审包](../../../../build/artifacts/d17-t03/b-review-1/package-input/StaticCoreGBuffer.stamp) 与 A 原包逐字节匹配。[补注释后](../../../../build/artifacts/d17-t03/b-review-1/package-comment/StaticCoreGBuffer.stamp) 两阶段代码摘要相同，ABI 校验通过。源文件 SHA-256 为 `c00743ed10b61b45846a670d735169277549b0f47b834203cacac0fd9f4ff5c6`，独立包 SHA-256 为 `bd37403488edb1e1e357688bf65306f1345a16429b60a694a72811827e5b5fdd`。包身份包含源码，A 再交审时应区分原测量包与补注释后的构建身份，按实际阶段代码和输入核对复用范围。

## 本轮验收与留存

- B 验收版本与结论：按[第 1 轮复核记录](#b-recheck-1)签收 D17-T03 基准和 Deferred 精度共同候选。CR-001 至 CR-005 全部关闭，未发现新增阻塞问题。
- B 确认：核心 Shader 修正及注释均通过。复核时再次通读完整 Core.frag，文件与首审补注释版逐字节一致，无新增生产文件或注释缺口。实际调度配置待维护者确认。
- A 最终验证：尚未执行。填写最终版本的原生 verify 及证据引用。
- A 在两个 Change 的 tasks 留存档位建议、实际审查配置、验收结论和对应证据。开发计划记录 D17-T03 的完成状态及关联工件。
- B 签收共同候选后，A 留存签收原件并执行最终 verify，依次同步和归档子 Change、基准 Change。两者归档完成后恢复空模板。
