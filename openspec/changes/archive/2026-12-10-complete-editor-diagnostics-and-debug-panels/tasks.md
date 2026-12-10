# Tasks

## 1. 事实发布与提交身份

- [x] 1.1 从 Runtime 的全槽 `Retry`、有限事件等待和 Platform 的实际呈现回执发布独立时间与轮次。把 UI 构建/准备、Renderer 的提取/View/Draw/图、GPU 区间按真实边界归属。用一次含槽忙、恢复和窗口暂停的现有宿主或定向重放核对状态迁移、时间口径及保留的旧正常票据，实际 PresentWait 只关联对应交换调用。 [帧统计](specs/render-frame-statistics/spec.md)
- [x] 1.2 在同一 RHI 设备采样边界补齐原生 Dispatch，复用现有 Draw/bind/upload/barrier/分配计数和 Renderer 的槽、缓存/驻留、按 View 的路由/Froxel 事实。核对一次含有效调度的直接原生检查与对应空或拒绝命令的取差。用首次分配与暖帧核对有差异的容量/高水位、上传和工作集口径，复用已匹配的缓存、路由和 Froxel 证据。
- [x] 1.3 从计时、拾取和截图 owner 发布实际容量、在途、跳采或延迟。使用一段可控的 OpenGL 完成序列覆盖计时槽满、延迟后就绪和同轮多项完成，核对每个有效结果归原票据、缺样有状态，读取只发生于就绪后，独立读回仍按自己的完成协议推进。

## 2. 模块化面板与刷新预算

- [x] 2.1 通过 Workspace 的固定面板表接入独立 Frame Statistics、Log、Render Graph 和 Resources，复用停靠身份和菜单动作。按展开、选中标签和实际内容裁剪封存刷新需求。用同一工作区重放菜单显隐、折叠及标签切换，核对对应内容构建和刷新计数只在有实际需求及额度时推进，停靠与领域事务顺序正确。 [面板规格](specs/editor-diagnostics/spec.md)
- [x] 2.2 接入 Core 的有限日志快照与级别/文本过滤，裁剪可见行并展示保留、读取失败和截断事实。用一组带不同级别并跨环容量的输入核对过滤、淘汰与每次刷新上限。确认 Log 关闭后生产端仍能写入且展示复制停止，达到该行为即停止增加日志用例。
- [x] 2.3 由编译计划和同图声明按需复制 Pass、Use、资源版本和存活范围。Resources 接入图池、驻留与诊断额度。用一张实际含裁剪和共槽的计划对照明细中的版本、范围、首末使用和图代，跨容量时验证截断，后继拒绝或安全 UI 仍能同时定位当前原因与原快照。 [图明细](specs/render-frame-statistics/spec.md)
- [x] 2.4 接通定频统计文本、有限帧曲线及有界缩略图需求。复用 1.3 的迟到结果核对票据去重、缺样间断及旧点淘汰。使用当前可见条目经换代和隐藏的回归检查确认缩略图请求受额度限制、过期结果不恢复失效图像，新展示工作在隐藏时停止。
- [x] 2.5 在 Inspector 与 View Settings 复用材质、选中灯、相机、实际路径/AA/效果的领域请求、准备原因和接受回执。用一段主 View 编辑重放将有效、等待/失败及历史状态与实际目标和票据配对，并核对一次拒绝与 Undo/Redo 沿已有事务。直接验证最易串错的旧 Scene/View 或目标代，已有字段编辑检查只在同输入合同相符时复用。

## 3. 类型化资源预览与图内准入

- [x] 3.1 扩展当前 Surface Preview 的请求、状态及图内输出，为正常可消费的 TAA 标记、天空 cubemap 面和方向阴影层接入类型化格式和子资源范围。沿现有 Shader 接口、产品包与原生验证装配转换，检查新增程序的反射及实际采样绑定。用一个可区分标记位、非对称环境面及不同阴影层的原生场景核对 UI 像素和方向。 [预览规格](specs/editor-viewport-output/spec.md)
- [x] 3.2 按实际 UI 读门控新增 Preview Pass，借现有 token 只绑定本图版本。用同一原生重放的换源、尺寸或有效层收缩以及关闭/全裁剪步骤核对当前回执、占位和在途退休。以匹配的普通输出像素和存活图证明类型化预览只消费当前真实生产者。 [编辑图规格](specs/editor-frame-graph/spec.md)
- [x] 3.3 在录制前处理明确的预览拒绝及同一候选的容量对照，保留已有的图、拾取和截图归因。验证一个撤去预览后可准入的容量边界，以及一个撤去仍不能准入的必需图拒绝。分别核对共享容量拒绝的归因、同一取得的实际提交及其中读回的独立身份。重复的故障注入按已覆盖风险结束。

## 4. A 集成测量与交审

- [x] 4.1 按设计在同一 Windows x64 Release/OpenGL 产品工作区测隐藏和可见组，以 `ForwardReference` 或其固定工作包样例作为输入，记录实际打开的面板、同口径正常输出、待测源与完整输入 hash。保存可复算的 CPU/等待/GPU 样本数、median/p95、缺样、原生计数及诊断刷新记录。确认隐藏组零新增对应的昂贵展示工作，可见组受预算约束。差异解释仅基于实际匹配样本。 [测量合同](../../../../Docs/Architecture.md#benchmark) · [构建与运行](../../../../Docs/Build.md)
- [x] 4.2 构建受影响的 Debug/Release 产品和 Shader 包并检查常规启动，完成 1–3 所涉的最小原生组合检查。登记实际源码、包和执行身份、设备/驱动、重放入口、结果、复用范围和未覆盖项。检查与临时输入置于 `build/d16-t06/`，能够区分本轮新增回归后停止扩展矩阵。 [验证规则](../../../../.agents/skills/physara-verification/SKILL.md)
- [x] 4.3 A 完成实现和本地检查后填写问题单的待审范围、版本和核对证据，按实际诊断归属、跨帧预览寿命及同口径测量风险建议 B 审查档位 X/Y/Z 和对应配置，记录理由。交接后由维护者调度 B，B 的任务保留待执行。 [问题单](review-signed.md) · [审查分级](../../../../Docs/Developments/AgentModels.md#review-tier)

## 5. 独立审查、整改与复核

- [x] 5.1 B 按实际范围、版本、消费者及验证输入审查 owner、预览子资源/提交寿命和隐藏成本，通读并补齐涉及的第一方文件注释。填写实际配置、覆盖、稳定问题编号与验收要求，交 A 整改。 [审查闭环](../../../../.agents/skills/physara-review/SKILL.md) · [当前问题单](review-signed.md)
- [x] 5.2 A 逐项修正并自检，按真实风险引用原检查或定向回归证据，更新交接版本和对应 A 项。 [第一轮整改](#a-correction-1) · [第二轮整改](#a-correction-2) · [第三轮整改](#a-correction-3)
- [x] 5.3 B 复核最后一次修正、证据和受影响注释，关闭或说明撤回各项，确认最终版本的代码与注释结论。保留未验收问题和未覆盖范围供下一轮处理。 [B 第三轮复核与签收](#b-recheck-3)

## 6. A 最终验证、同步与归档

- [x] 6.1 B 签收后核对签收版本的源码、包、原生构建与验收输入，完成匹配版本的最终原生验证。保留实际复用、重放、限制和同口径显示成本证据，并记录最终 verify 结论。 [A 最终验证](#a-final-verify)
- [x] 6.2 同步四份规格增量并严格验证，保留 B 配置、签收问题单、关键整改、复核和验收证据后归档。核对归档引用并更新开发计划，按模板复原问题单，再进入 D16-T07。 [规格同步与归档](#archive-closeout) · [当前阶段](../../../../Docs/Developments/Developments.md#current-stage) · [D16-T06](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t06) · [问题单模板](../../../../Docs/CodeReview.md.tpl)

<a id="a-local-verification"></a>

## A 本地验证

2026-12-10 在 `v2.0` 的 `b4847f9ccd702ad6cad50746023fe49296a9e556` 上实现并验证。源码集合 SHA-256 为 `b38a50b3498a7b5f4a10484981a0d38f07babfe08c865cfd85b1f5a39de1991a`。本地 `build/d16-t06/a-local-evidence.json` 记录实际改动和新增源码、两套产品与 Shader 包、生成接口、链接单元、回放及其输入的 SHA-256。测量和诊断回放共用该 Release 产品链，各自的可执行文件、生成源码和原始记录均在清单中。

- Debug 和 Release 的 `Physara` 目标及三个类型化 Shader 包构建通过。Windows x64 使用 MSVC 19.44、SDK 10.0.26100.0。两套产品以 `--hidden --poll-limit=32 --width=1000 --height=640 --screen-timing` 启动并正常退出。构建和运行记录为 `Debug-product.log`、`Release-product.log`、`Debug-smoke.log`、`Release-smoke.log`。先前 MSVC C1001 记于 `Release-build-pass2.log` 和 `Replay-C1001.log`，同配置重试后以新对象重新链接。
- `build/d16-t06/native/Replay.exe build/d16-t06 diagnostics` 退出 0。实际设备为 NVIDIA GeForce RTX 4080 Laptop GPU，OpenGL 4.6.0 NVIDIA 621.01。测试在 GLFW 线程注入有限的轮询延迟与暂停输入，记录全槽忙、原票据保留和恢复交换。三条整图查询同轮按票据 26、27、28 发布，跳采保留曲线空位。计时池满时实际拾取独立完成。合法 Dispatch 取差 1，空 Dispatch 取差 0。首次上传 3,817,306 B，暖帧 19,574 B，Opaque Draw 存储为 4 个记录，复用时增长计数稳定。
- 用真实 ImGui 菜单、停靠标签和折叠动作核对刷新门控。Core 环保留 1,024 条，单次复制 256 条，筛选结果 116 条。明细测试使用实际编译计划核对裁剪、逻辑版本、子资源范围和非重叠资源共用物理槽，超量图返回 64 条 Pass 并标记截断。曲线按票据填入迟到值并保留跳采间断，隐藏期间继续结算已有点。隐藏 Assets 后旧缩略图撤下，重新登记的版本等到条目可见才重新生成。所选灯在真实接受时更新对应票据，曝光回放覆盖无效光圈拒绝、历史投影/曝光、有效回执及菜单 Undo/Redo。
- 通过 OpenGL 活动程序、真实采样绑定及转换附件像素核对 TAA 整数位、天空面 0/5、方向阴影物理层 0/1。覆盖停用 TAA、选择源或层、收缩级联及折叠。共同容量对照在撤去预览后接受票据 69，同图 FrameOutput 截图请求 1 独立到达 Saved。进一步收紧池余量后只接受安全 UI 票据 70，场景统计保留票据 69，并发布必需图的容量原因。完整证据位于 `build/d16-t06/diagnostics.log`。
- 材质请求和模型内容的既有证据沿 D16-T01 的固定资产版本合同复用。Froxel 溢出与上传口径沿 D10-T02 的所有者发布接口复用。拾取和截图的编码、取消和退休依据各自已签收的工作包。本轮复查了诊断接入处的原生领取、轮询和回执身份。 [资产生命周期](../2026-12-07-complete-editor-asset-lifecycle/tasks.md) · [Froxel](../2026-11-25-add-froxel-overflow-and-graph-uploads/tasks.md) · [拾取](../2026-12-09-complete-async-gpu-picking/tasks.md) · [截图](../2026-12-10-complete-screenshots-and-async-readbacks/tasks.md)

### 配对测量

`build/d16-t06/native/Benchmark.exe build/d16-t06 benchmark` 对同一固定四面片场景、`ForwardReference.exr` 天空、相机及物理 Forward 设置测量。两组使用 1,000 × 640 原生窗口、785 × 441 正常深度画布、981 × 551 正常显示出口、无 AA，VSync 关闭，保持相同显式计时设置。环境只启用天空，采样使用同一普通图的颜色和 Reverse-Z 深度。可见组实际绘制 Frame Statistics、Log、Render Graph、Resources 和 Environment Face 预览。每组按 120 帧预热及 240 个接受帧采样。两组颜色和 D32 深度逐字节一致。

| 指标 | 隐藏组 | 可见组 |
| --- | ---: | ---: |
| CPU 区间合计 ms，中位数 / p95 | 3.917 / 5.935 | 4.695 / 6.479 |
| UI CPU ms，中位数 / p95 | 0.193 / 0.488 | 0.301 / 0.501 |
| 面板构建 CPU ms，中位数 / p95 | 0 / 0 | 0.036 / 0.127 |
| 有限事件等待 ms，中位数 / p95 | 53.520 / 63.754 | 54.964 / 63.603 |
| PresentWait ms，中位数 / p95 | 0.029 / 0.038 | 0.028 / 0.034 |
| 整图 GPU ms，中位数 / p95 | 0.805 / 7.140 | 1.054 / 7.800 |
| 整图 GPU 有效 / 缺样 | 240 / 0 | 240 / 0 |
| 原生 Draw / 绑定，中位数 | 12 / 61 | 25 / 68 |
| 上传 B / 新建纹理存储，中位数 | 19,638 / 5 | 161,156 / 6 |
| 诊断文本刷新 / 日志读取 / 图明细采样 | 0 / 0 / 0 | 183 / 61 / 61 |

两组 CPU、宿主节奏等待及实际 Present 各有 240 个有效样本，测量段中均为零槽忙轮次。可见组每帧新增两项存活 Pass，对应预览常量上传与转换，UI 行和图像也贡献 Draw 与上传。可见帧历史在 240 点处淘汰最旧数据。原始 `benchmark.log`、两组普通输出像素、`Measure.py` 和 `benchmark-summary.json` 保存在同一目录。测量条件限于这台设备及这组固定输入，较广驱动、效果交叉组合与端到端关闭留待后续阶段。

已更新当前问题单。建议 B 按 X 档使用 GPT-6.2 Astra `xhigh`。审查重点为跨帧计时归属、类型化预览的图代与退休、容量比较对读回的影响，以及配对采样的有效性。 [当前问题单](review-signed.md) · [调度映射](../../../../Docs/Developments/AgentModels.md#model-mapping)

<a id="a-correction-1"></a>

## A 第一轮整改与自检

2026-12-10 从 B 首审的源码集合 SHA-256 `3e13d8694bebf7761ecd00d7787c0b40c896e2604691d496a842f9c5e9d4f6f1` 开始整改。同一 `v2.0` 基准 `b4847f9ccd702ad6cad50746023fe49296a9e556` 的整改后集合为 `df0477655ee9feabc59c622352db896b4dc33b531533a7b47c5fe25aa73c616e`。问题单保留 8 项首审发现及各自证据，当前版本待 B 独立复核。 [当前问题单](review-signed.md)

- 本地证据位于 `build/d16-t06/a-correction-1/`。`a-correction-evidence.json` 登记源码、两套产品和 Shader 产物、TypedPreview 生成接口、回放的实际链接输入、fixture、日志及配对样本。Windows x64 的 MSVC 19.44 与 SDK 10.0.26100.0 重建 Debug、Release 的 `Physara` 目标，包含 B 补注释后的 Shader 源和传递 include。两套产品的常规启动和计时模式退出 0，证据为 `*-product.log` 与 `*-smoke.log`。
- `Boundary.exe build/d16-t06/a-correction-1 diagnostics` 使用 Intel RaptorLake-S Mobile、OpenGL 4.6、驱动 32.0.101.6129。`Boundary.log` 在 3661×1224 画布比较预览开关，票据 29、32 均有三级 Bloom，普通颜色和 D32 逐字节相同，票据 36、39 的同点拾取均选中实体 4。正交相机横向半幅增至 2.38 后，固定画布内的有效区使组合超过附件上限。票据 44 撤去实际占用 262,144 B 的预览，保留常规效果和像素，覆盖 CR-001。
- `Replay.exe build/d16-t06/a-correction-1 diagnostics` 使用 NVIDIA GeForce RTX 4080 Laptop GPU、OpenGL 4.6、驱动 621.01。`Replay.log` 核对场景相机独立换代和灯光历史、只露控件及滚动/折叠、在途计时回填、图池两种对照与同图截图保存，以及安全 UI 后历史创建数、Froxel 真实零值和布局早退，覆盖 CR-002 至 CR-004、CR-006。两条图池对照分别保留票据 82 的正常提交与票据 83 的安全 UI，当前准入记录和采样图明细可分别读取。
- CR-005 使用同页同采样的两个材质行，验证绑定请求和命中各增加 2 且集合数不增。实际准备超出单 View 的 2,048 条目限额后，面板显示当前额度拒绝，保留场景票据 130。CR-007 使用真实天空换源和一次受控的环境烘焙内存申请失败，核对实际 UI 从 Pending 进入 Failed，并在有效输入恢复后核对新像素。CR-008 用有反应性且覆盖与可靠性可分离的 TAA 输入和两层有非清除值的阴影输入，逐项比对真实绑定、转换附件及每次 63 个最终 UI 色样。面、层和环境切换使用实际场景的当前生产者。

### 整改版本配对测量

在同一 NVIDIA 设备，以 `Replay.exe build/d16-t06/a-correction-1 benchmark` 复用四面片和 `ForwardReference.exr` 的固定设置。延续 1,000 × 640 窗口、785 × 441 深度画布、981 × 551 显示出口和无 AA 的物理 Forward 条件。隐藏和可见组各预热 120 帧，再分别采集票据 147–386、510–749 的 240 个接受帧。普通颜色和 D32 深度在两组间逐字节一致。可见组实际绘制四个诊断面板及 Environment Face 预览。

| 指标 | 隐藏组 | 可见组 |
| --- | ---: | ---: |
| CPU 已记录区间合计 ms，中位数 / p95 | 4.890 / 6.950 | 5.631 / 8.784 |
| 面板构建 ms，中位数 / p95 | 0 / 0 | 0.036 / 0.131 |
| 有限事件等待 ms，中位数 / p95 | 55.948 / 63.893 | 55.959 / 64.578 |
| PresentWait ms，中位数 / p95 | 0.028 / 0.045 | 0.028 / 0.036 |
| 整图 GPU ms，中位数 / p95 | 0.802 / 0.824 | 1.060 / 8.238 |
| 整图 GPU 有效 / 缺样 | 240 / 0 | 240 / 0 |
| 原生 Draw / 绑定，中位数 | 12 / 61 | 25 / 68 |
| 上传 B / 新建纹理存储，中位数 | 19,638 / 5 | 161,156 / 6 |
| 文本刷新 / 日志读取 / 图明细采样 | 0 / 0 / 0 | 183 / 61 / 61 |

复算脚本 `Measure.py`、原始 `benchmark.log`、`benchmark-summary.json` 及两组颜色和深度文件随清单登记。两组均有 240 个实际交换样本，采样段内零槽忙、暂停或上传等待轮次。测量限于本机 NVIDIA 和固定工作区。Intel 回放用于大画布行为核对。D16-T07 的端到端流程及 D17 的跨驱动矩阵留给各自工作包。

<a id="a-correction-2"></a>

## A 第二轮整改与自检

2026-12-10 复算 B 第一轮复核并补注释后的 55 个输入，结果匹配 `449846f74a83bcd3c270a182dc626245fc9ec9814b97e0a4ca3384829d9f0a43`。在同一 `v2.0` 基准 `b4847f9ccd702ad6cad50746023fe49296a9e556` 修正 CR-002、CR-007，共修改 9 个输入，交回源码集合 SHA-256 `65869308b6b4cecfd8561fda2691181fc68e510be60c7f741a83887636cb2596`。B 已通过的 6 项保留原记录，两项整改待 B 再次复核。 [当前问题单](review-signed.md)

- 本地 `build/d16-t06/a-correction-2/a-correction-evidence.json` 登记当前源码、实际产品和 Release 回放的链接单元、B 原始回放及实际复制的输入、生成接口、Shader 包和各检查记录。用 MSVC 19.44、Windows SDK 10.0.26100.0 重建 Debug 和 Release 产品，两套均以 `--hidden --poll-limit=32 --width=1000 --height=640 --screen-timing` 正常启动和退出。Shader 包和生成接口与第一轮逐项核对字节相同。
- `More.exe build/d16-t06/a-correction-2 diagnostics` 运行在 Intel RaptorLake-S Mobile 32.0.101.6129，`Replay.exe build/d16-t06/a-correction-2 diagnostics` 运行在 NVIDIA RTX 4080 Laptop 621.01，两份可执行文件来自同一 Release 链接。两侧 `LIGHT_ASPECT_WAIT`、`LIGHT_ASPECT_READY` 核对 724×256 → 212×474 → 724×256。相机、内容、View 文档和请求代保持不变，两次各读两轮无准备期间的 Pending 与历史票据，重新准备后窄幅出界、宽幅恢复。独立改变相机位姿的原用例在两侧仍通过。
- 两侧原生回放核对了预览撤去后仍可准入的组合、必需图因共享池暂占而进入安全 UI、主动隐藏视口及恢复。`More.log` 的比较场景和暂占时的安全 UI 分别为票据 89、90，恢复票据为 93。`Replay.log` 对应票据 93、94、97。在实际预览区读取了池拒因、Pending 和缺少可见视口三种字形，退路下转换数为零，旧场景颜色与预览历史票据保留。恢复重新核对了环境面实际采样的最终 UI 像素，环境换源的烘焙 Pending、Failed 与恢复回放也通过。
- `More.exe build/d16-t06/a-correction-2 hard` 在同一 Intel 设备使用独立的 6 MiB 池。先接受小画布的场景票据 27，再扩大画布使普通图无预览也需要 8,815,148 B，超过固定上限。安全 UI 票据 28 保留旧色、实际显示 Failed 和图池硬限额原因，本轮无转换。恢复小画布后的票据 29 重新匹配实际预览像素。原始记录为 `More-hard.log`。

第二轮按两项保留问题重放。第一轮配对测量仍对应第一轮源码及原固定工作区，本轮使用的证据支持布局匹配、准入状态和预览恢复。

<a id="a-correction-3"></a>

## A 第三轮整改与自检

2026-12-10 在 `v2.0` 的 `b4847f9ccd702ad6cad50746023fe49296a9e556` 上复算 B 第二轮补注释后的全部 55 个输入，集合 SHA-256 匹配 `3a424955e32b01b7f26310c1778de5fcfed54311370cda213b8a56a7aa6be0f1`。CR-002、CR-007 第三轮相对该版本共修改 6 个文件。交回源码集合 SHA-256 `229f9b46c4cd8905f74bd194fe1ed5fa21b339c57ca108ea89a068b74bb2d12e`，两项待 B 再次复核。 [当前问题单](review-signed.md)

- 本地清单 `build/d16-t06/a-correction-3/a-correction-evidence.json` 登记源码、两套产品、Release 回放实际链接单元、B 原始回放、场景输入和检查记录。Windows x64 用 MSVC 19.44 和 Windows SDK 10.0.26100.0 重建 Debug、Release，并各用 `--hidden --poll-limit=32 --width=1000 --height=640 --screen-timing` 验证启动与退出。762 个 Shader 包和 14 个生成接口文件与原登记输入逐项匹配。
- CR-002 使用 `More.exe build/d16-t06/a-correction-3 diagnostics` 和同一链接的 `Replay.exe build/d16-t06/a-correction-3 diagnostics`，分别在 Intel RaptorLake-S Mobile 32.0.101.6129 和 NVIDIA RTX 4080 Laptop 621.01 上复放。冻结实体、相机、画布及相关版本，使用实际 View 模式请求在 TAA 的 Physical Lighting 和 Direct Lighting 之间切换。每次请求后两轮只推进 UI，显示 Pending 与原票据。匹配准备到达后，点灯实际由可见变为出界并恢复。Intel 对应正常票据 144、146、147，NVIDIA 对应 141、143、144。两套回放保留并通过场景相机独立换代和 724×256 → 212×474 → 724×256 的回归。
- CR-007 在 NVIDIA 使用 `Layout.exe build/d16-t06/a-correction-3 hard`。视口显示画布为 290×154，渲染宽为 232 px，正交宽高比为 261∶1。`Layout-hard.log` 的 `PREVIEW_FIT_FAILED_UI` 确认窗口票据 31 在转换为零时显示拟合失败，历史场景票据 30 保持。相机保持原请求并关闭视口时，标签报告缺少可见视口。恢复视口及相机后在正常票据 33 核对实际预览的 63 个最终 UI 色样。
- 两套 `diagnostics` 回放仍通过共享池对照、池暂占安全 UI、环境烘焙正文和重新采样，并登记独立截图请求 1 的保存结果。Intel 的 `More.exe build/d16-t06/a-correction-3 hard` 保留固定池上限和附加 View 的两种结局。主路显示本轮 8,815,148 B 拒因，附加 View 在票据 38 交付或在下一轮以 13,189,280 B 被拒时，主路标签与历史场景票据 37 都保持对应。NVIDIA 的 Layout 回放也通过固定上限及恢复。

第三轮定向核对模式身份、状态枚举回退及直接消费者，第一轮配对性能记录继续对应原实际输入。

<a id="b-recheck-3"></a>

## B 第三轮复核与签收

2026-12-10，B 已复核第三轮修正，CR-001 至 CR-008 全部通过。基准为 `v2.0` 的 `b4847f9ccd702ad6cad50746023fe49296a9e556`。实际原生回放对应 A 第三轮的 `229f9b46c4cd8905f74bd194fe1ed5fa21b339c57ca108ea89a068b74bb2d12e`。B 仅在 4 个文件完善注释，核对非注释内容、预处理指令及续行不变。签收的 55 项源码及构建输入集合为 `88ec56d4e94236dcf89fcdac38ddeb09f055c9aca11914e0957f872a97ecbe1d`。本地清单为 `build/d16-t06/b-recheck-3/signed-inputs.json`。

- CR-002 的模式、场景相机代与宽高比往返在 Intel 和 NVIDIA 均通过。另用真实 View Settings 下拉框核对选择当帧，Inspector 显示等待和历史，后继主路按实际模式及画布确认可见性。
- CR-007 在拟合失败时显示当前原因，隐藏视口后不再沿用该原因。池暂占、6 MiB 硬上限、附加路接受或被拒及环境恢复均按各自来源交付。原六项沿用已通过结论，复跑了受影响的 UI、统计和预览组合。
- B 用第三轮 Release 在 NVIDIA RTX 4080 Laptop / 621.01 重测四面板及 Environment Face。隐藏组 154–393、可见组 517–756 各 240 帧，颜色和 D32 逐字节一致，整图 GPU 无缺样。CPU 已记录区间中位数 / p95 为 4.733 / 10.125 ms 和 5.560 / 10.475 ms，整图 GPU 为 0.110 / 0.117 ms 和 0.148 / 0.155 ms。文本、日志、图明细增量为 0 / 0 / 0 和 184 / 61 / 61。计量范围及其它指标见本轮问题单和 `metrics.json`。

复用 A 的构建与启动记录，B 未重建注释后的产品。实际审查配置按维护者确认情况留存。6.1 与 6.2 由 A 继续。

<a id="a-final-verify"></a>

## A 最终验证

2026-12-10，独立核对 `v2.0` 基准 `b4847f9ccd702ad6cad50746023fe49296a9e556`、B 的 55 项签收源码与文档、A 已测输入、真实链接单元、产品及 Shader。反向复算 B 的四个注释差异后，逐文件得到第三轮 A 实跑版本的哈希，签收源码集合 SHA-256 为 `88ec56d4e94236dcf89fcdac38ddeb09f055c9aca11914e0957f872a97ecbe1d`。B 已关闭 CR-001 至 CR-008，代码正确性与注释可读性均通过。B 实际模型、档位及推理级别待维护者确认。 [签收输入](../../../../build/d16-t06/final-verify/signed-inputs-original.json) · [签收核对](../../../../build/d16-t06/final-verify/signed-intake.json) · [签收问题单](review-signed.md)

使用 MSVC 19.44 和 Windows SDK 10.0.26100.0 从补注释后的签收源码重建 Debug、Release。两配置的常规隐藏启动及计时退出 0。762 个 Shader 包和 14 个接口生成文件与签收清单逐项相同。重新链接原测试代码到当前 Release 产品链，实跑五份功能回放、两套启动和一份配对测量，全部退出 0。旧链接输入和旧产品已留存，当前输出另有哈希清单。 [回放入口](../../../../build/d16-t06/final-verify/Replay.ps1) · [最终证据清单](../../../../build/d16-t06/final-verify/a-final-evidence.json)

按四份规格逐条对照 11 项需求及 17 个场景。统计和容量数据仍从各自 owner 发布，面板沿封存可见需求取有界快照。图内预览使用当前生产者精确子资源，保活与读回交付按实际提交执行。对应的实现、当前回放及复用证据如下。

| 范围 | 核对结果 |
| --- | --- |
| `editor-diagnostics` | 菜单和停靠、裁剪后的日志、曲线、图明细及缩略图仍按可见范围更新。Inspector 实际选择当帧显示等待并保有历史，独立相机换代、模式和画布往返后更新可见性。绑定复用和驻留额度复用匹配的 CR-005 原生证据，归属由实际资源 owner 发布。 [面板实现](../../../../Editor/Diagnostics/Panels.cpp) · [工作区](../../../../Editor/Panels/Workspace.cpp) · [诊断回放](../../../../build/d16-t06/final-verify/More-diagnostics.log) · [实际选择回放](../../../../build/d16-t06/final-verify/Selector-diagnostics.log) · [驻留证据](../../../../build/d16-t06/a-correction-1/Replay.log) |
| `render-frame-statistics` | 核对首次与暖帧上传、合法调度取差 1 和空调度取差 0、FrameSlot 背压与窗口交换归属、计时缺样和迟到回填。后继安全 UI 保留正常场景票据和实际创建计数。随新准入与安全图保留原采样图代，复制出的 Pass、Use、存活范围和上限匹配实际计划。 [统计实现](../../../../Runtime/FrameStatistics.cpp) · [诊断回放](../../../../build/d16-t06/final-verify/More-diagnostics.log) |
| `editor-frame-graph` | 3661×1224 画布仍保有三级 Bloom、相同正常颜色与深度，并在开关预览两侧选中同一实体。实际附件边界优先撤去预览。共享池暂占、6 MiB 硬上限、附加路独立接受或失败及窗口截图保存各沿自己的准入原因和回执。 [准入实现](../../../../Runtime/Frame.cpp) · [大画布回放](../../../../build/d16-t06/final-verify/Boundary-diagnostics.log) · [固定上限和离屏回放](../../../../build/d16-t06/final-verify/More-hard.log) |
| `editor-viewport-output` | 原生检查 TAA 位、天空面和不同方向阴影层的源、转换与 UI 像素，换代和全裁剪沿图绑定处理。相机拟合失败只带状态枚举时，窗口票据 22 的预览显示拟合失败，保留场景票据 21 且无转换。隐藏视口显示缺少视口，恢复后的票据 24 核对实际 UI 色样。 [转换实现](../../../../Engine/Renderer/Paths/SurfacePreview.cpp) · [UI 入口](../../../../Editor/Session/EditorSession.cpp) · [拟合与恢复回放](../../../../build/d16-t06/final-verify/Layout-hard.log) |

### 签收版本配对测量

在 NVIDIA GeForce RTX 4080 Laptop GPU、OpenGL 4.6、621.01 驱动上，使用固定四面片、`ForwardReference.exr`、相机、1000×640 窗口、785×441 渲染画布和 981×551 显示画布。实际路径为 Forward，无 AA，VSync 关闭，保持同一计时选择。可见组绘制四个诊断面板及 Environment Face。两组各预热 120 帧，再取接受票据 153–392 和 516–755，每组 240 帧。普通颜色和 D32 逐字节相同。CPU、整图 GPU 和实际 PresentWait 均各有 240 个有效样本，缺样为 0。有限事件等待在采样段内均为普通节奏等待。耗时列为中位数 / p95。

| 指标 | 隐藏组 | 可见组 |
| --- | ---: | ---: |
| CPU 已记录区间合计 ms | 4.765 / 11.947 | 5.493 / 7.427 |
| 面板构建 ms | 0 / 0 | 0.082 / 0.180 |
| 有限事件等待 ms | 53.780 / 63.135 | 52.553 / 62.969 |
| PresentWait ms | 0.037 / 0.378 | 0.037 / 0.082 |
| 整图 GPU ms | 0.110 / 0.117 | 0.148 / 0.156 |
| 原生 Draw / 绑定，中位数 | 12 / 61 | 25 / 68 |
| 上传 B / 新建纹理存储，中位数 | 19,638 / 5 | 161,156 / 6 |
| 文本刷新 / 日志读取 / 图明细采样 | 0 / 0 / 0 | 180 / 60 / 60 |

最终 verify 通过。原生证据覆盖 Windows x64 的 Intel RaptorLake-S Mobile 32.0.101.6129 和 NVIDIA RTX 4080 Laptop 621.01。配对量测限于 NVIDIA 的固定工作区，延迟和跳采由功能回放的可控时序核对。D16-T07 负责端到端编辑和关闭验收。 [配对原始记录](../../../../build/d16-t06/final-verify/benchmark.log) · [复算结果](../../../../build/d16-t06/final-verify/benchmark-summary.json)

<a id="archive-closeout"></a>

## 规格同步与归档

2026-12-10，新增 `editor-diagnostics` 主规格，并将 `editor-frame-graph`、`editor-viewport-output` 和 `render-frame-statistics` 的增量合并至现行主规格。合计新增 10 条需求、修改 1 条需求，覆盖 17 个场景。保留其它需求和场景，包括已有的计时与截图独立交付。OpenSpec 1.13.2 严格校验本 change 和全部 52 份主规格通过。 [合并对照](../../../../build/d16-t06/final-verify/spec-sync-verify.json) · [主规格校验](../../../../build/d16-t06/final-verify/openspec-validate-specs.json) · [Change 校验](../../../../build/d16-t06/final-verify/openspec-validate-change.json)

B 签收问题单原件 SHA-256 为 `796172734f3efe5f3901441edc6c476f55536147a5cd64cd6fe14a8ea3ec75c2`。归档阅读副本仅调整相对链接，保留 B 的签收、注释覆盖及实际配置记录。 [归档问题单](review-signed.md) · [签收原件](../../../../build/d16-t06/final-verify/review-signed-original.md)

归档任务为 19/19，开发计划进入待提案的 D16-T07。 [归档回执](../../../../build/d16-t06/final-verify/openspec-archive.json) · [活动列表](../../../../build/d16-t06/final-verify/post-archive-list.json) · [开发计划](../../../../Docs/Developments/Developments.md#current-stage)

核对归档与开发计划引用后，`Docs/CodeReview.md` 已按模板逐字节复原。OpenSpec 活动 Change 列表为空。 [归档链接核对](../../../../build/d16-t06/final-verify/archive-links-before-reset.log) · [问题单复原记录](../../../../build/d16-t06/final-verify/ledger-reset.json)
