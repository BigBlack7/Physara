# Tasks

## 1. A 固定基准候选与负载输入

- [x] 1.1 核对候选 commit、实际构建输入与正式 Release exe、Shader 包、选用设备/驱动和当前显示条件。登记 D17-T01 能力表及 D17-T02 采样原始证据的匹配范围。以候选、配置及原始结果能对账为复用前提，旧版本数字作为参考。 [正式运行](../../../../Docs/Build.md#runtime-benchmark) · [支持覆盖](../2026-12-11-verify-opengl-baseline-conformance/coverage.md) · [采样验收](../2026-12-11-complete-runtime-performance-sampling/tasks.md#a-final-verify)
- [x] 1.2 依据负载表冻结七类场景及对照，在 `build/d17-t03/` 建立私有资产树和复现配方。用原生打开核对授权原资产和派生输入的字节标识、实际模型 `sourceVersion`、相机与可见工作。对三路径组核对场景差异仅为路径请求。高分辨率先从正常窗口取得实际有效栅格并固定同屏两档。 [负载矩阵和素材规则](design.md#workloads)
- [x] 1.3 登记各组画质生产阶段、采样点、误差界、预期的尺寸与材质/灯角色及运行顺序。用已有回放或一组正常短跑证明捕获与计时的对账字段可取得。以有效配置、合格预热与固定输入可验证为止，保留预检中的失败与已调整条件。 [画质门槛](design.md#quality-gates) · [统计口径](design.md#sampling-analysis)

## 2. A 验证实际产出的图像和工作量

- [x] 2.1 从符合配置的接受帧取得小场景、多实例、复杂几何和两档分辨率的见证，核对采样所用输入和实际生产者。检查小场景独立标样、实例覆盖和静态剖面深度。高分辨率以有效渲染矩形达到 `1920×1080` 为下限，依据实际布局核对方向、平坦区、FXAA 响应和显示编码。记录匹配复用或补采及误差。 [画质门槛](design.md#quality-gates) · [原生输出合同](../../../specs/editor-screenshot-capture/spec.md)
- [x] 2.2 分别完成有限列表与全表退路、不透明扩展、透明三路的匹配图像审核。核对连续区 HDR、稳定 D32 和指定边界，并查验灯表、溢出与退路、`executedForwardExtension`、BLEND 顺序及体积折射工作。每个角色有一项可区分的图像或工作量见证后停止补测。所需读回与计时独立运行，涉及活性改变时核对无观察图的实际交付。 [对照判据](design.md#quality-gates) · [比较资格](specs/project-baseline/spec.md#requirement-qualify-cost-comparisons-using-matched-production-outputs)
- [x] 2.3 用一份已匹配证据改换 View 或布局身份，再用一份实际执行扩展数不足的报告，检查两种不合格结果都保留不同原因且无法纳入等画质比较。沿用 D17-T02 对实际降档、匹配交换和失败留存的证据。可独立拒绝身份错配及工作减少后停止。 [证据对账](design.md#quality-gates) · [D17-T02 原生回放](../2026-12-11-complete-runtime-performance-sampling/tasks.md#a-final-verify)

## 3. A 采样并定位可复现的成本

- [x] 3.1 在正式 Runtime 采齐计划矩阵和两次小场景复测，保存原样报告、运行命令、退出结果和必要环境字段。核对请求与实际配置、正常 UI、同票据交换、合格预热与样本数，并将每组关联到已通过的画质见证。失败、缺失及实际覆盖同时入表，必需组缺证时仅补相关组。 [固定负载](design.md#workloads) · [采样与分析](design.md#sampling-analysis)
- [x] 3.2 从原始行复算 CPU、有效 GPU、Present 的数量与 median/p95，按 `hostRounds` 复核各阶段等待与原因，并核对原生分配、上传、绑定、Draw/Dispatch、附件与池用量。用既有迟到及缺样回执，或一份能同时检出缺样当零和等待错归的开发对照，验证复算边界。以有效值、缺失状态和各自口径逐项对账为完成条件。 [统计合同](../../../specs/render-frame-statistics/spec.md) · [运行时终态证据](../2026-12-11-complete-runtime-performance-sampling/tasks.md#a-final-verify)
- [x] 3.3 对值得追查的差异选择最小定向对照，在同机上交错复测。按重复波动、实测区间和工作计数定位 owner。只有归因成立才登记后续 change 的实测对象、相同输入及画质门槛、收益目标和资源代价。其余结论保留实际范围和证据缺口。 [分析与停止规则](design.md#sampling-analysis) · [优化立项资格](specs/project-baseline/spec.md#requirement-derive-focused-optimization-candidates-from-measured-bottlenecks)

## 4. A 留存基准并交审

- [x] 4.1 用配方在干净的 staging 路径重建并短跑一组派生负载，核对内容、正式接受结果和有效工作。把可复测步骤、实跑及复用范围、分布、局限和内容标识留入本 change。确有跨 change 或持续比较需求时，将已测摘要归入 `Docs/Performance/OpenGLQualityCostBaseline.md` 并核对链接。原始临时产物放 `build/artifacts/d17-t03/`。 [证据去向](design.md#baseline-record)
- [x] 4.2 汇总基准与精度子 Change 的本地验收，核对实现范围、规格与证据。两者共用当前问题单、候选、夹具、复测入口和 B 档位建议，A 完成本地交接后由维护者统一提交 B。 [当前问题单](review-signed.md) · [审查档位](../../../../Docs/Iteration/AgentModels.md#review-tier)

## 5. B 独立审查、A 整改、B 复核

- [x] 5.1 B 独立核对生产身份和代表夹具、对照资格、数值及成本来源。复算一组原始统计并选择能区分最关键风险的原生回放，优先检查画质与成本错配或工作缩水。补齐本轮涉及的第一方文件职责、接口与流程注释，登记审查范围、实际配置与稳定 CR 编号。 [A/B 审查约定](../../../../AGENTS.md#review-loop) [B 首审记录](review-signed.md#initial-review)
- [x] 5.2 A 按 CR 号逐项整改、自检并对账更新的版本与证据。对受影响的组最小重放，在问题单登记结果，仅处理 A 所属状态。 [整改与复核](review-signed.md#a-correction-1)
- [x] 5.3 B 以实际整改版本和匹配证据逐项复核，确认结论与说明可追溯。由 B 记录签收或保留未闭合问题及复验范围。 [A/B 审查约定](../../../../AGENTS.md#review-loop) [B 第 1 轮复核签收](review-signed.md#b-recheck-1)

## 6. A 最终验证、同步与归档

- [x] 6.1 B 签收后核对签收版本、真实产品、Shader、夹具和原始数据。对已变化的输入或具体缺口补做当前原生验证，复用签收中身份匹配的其余结果。核查七类负载、规格场景和红线条件，保留 B 原始签收、配置、证据与限制。 [最终验证](#a-final-verify) · [合同验收](../../../../Docs/Architecture/Lifetime.md#tests)
- [x] 6.2 将本 change 的增量同步到 `project-baseline`，核对原有要求及场景仍可查，执行严格 OpenSpec 校验。 [主规格同步](#spec-sync) · [文档归属](../../../../Docs/Architecture/Lifetime.md#project-docs)
- [x] 6.3 核对精度子 Change 的归档与共同签收记录，再归档基准并核对工件、任务和链接。登记 D17-T03 的验收状态及下个工作包，最后以空模板恢复当前问题单。 [归档收尾](#archive-closeout) · [当前阶段](../../../../Docs/History/Initial.md#current-stage)

<a id="a-candidate"></a>
## A 候选及设备核对

`v2.0@9cf9d4b1e3b87896def522c43dbb0a6e78d6cffe` 相对 D17-T01 的 29 份生产变更逐字节匹配 D17-T02 签收清单。复用签收 Release，复核 24 个库、381 个 Shader 包、31 个生成头、10 个 Runtime 对象及运行路径头。正式 exe SHA-256 为 `f2b17debba7f9f4a35546566b01cad197f46c17ab0d09ddcf57841baf8138e17`。原版参考短跑返回 4 个预热、6 个接受帧及 6 个有效 GPU 区间，Intel RaptorLake-S Mobile / OpenGL 4.6 Core 驱动 `32.0.101.6129`，实际交换区间为 0。检测到 `2560×1440` 主屏、`1920×1080` 和 `2560×1600` 屏。D17-T01 复用支持覆盖，D17-T02 复用通过内容核对的构建与交付边界，基准成本由本轮固定输入重新采样。 [候选清单](../../../../build/artifacts/d17-t03/candidate.json) · [设备与显示器](../../../../build/artifacts/d17-t03/runs/preflight-reference/run.json) · [正式短跑](../../../../build/artifacts/d17-t03/runs/preflight-reference/report.json)

正式预检 20/20 配置获得合格场景与匹配工作集。以同一程序化配方冻结 7 个 GLB 和 19 个派生文档，三路径组逐项比对文档仅路径请求不同。两档 FXAA 预检均在 `2560×1600` 屏，实际 DPI 144，客户区 `1280×720` 和 `2240×1260`，有效渲染矩形分别为 `1143×643` 与 `2103×1183`。早期参考场景的大窗预检受其 4:3 相机限制，图像宽 `1577`，该票据只用于验证窗口定位。 [夹具生成](../../../../build/d17-t03/Fixtures.py) · [冻结清单](../../../../build/d17-t03/native/fixtures.json) · [预检回执](../../../../build/artifacts/d17-t03/preflight-matrix.json)

画质点与误差界已在读回前单独保存。开发见证沿正式 Main、Renderer、图、DeviceHost 和原生 OpenGL，在正常主 View 的同票据窗口交换后等待一个 Event 完成，以该图保留的精确版本导出原始 HDR/D32/干净视口。参考试跑的票据 263 同时可在开发运行的样本、图出口和视口记录中定位。正式计时仍使用原样 exe。 [预登记判据](../../../../build/artifacts/d17-t03/quality-criteria.json) · [见证生成](../../../../build/d17-t03/PrepareWitness.py) · [原生参考见证](../../../../build/artifacts/d17-t03/capture/reference-a/witness.json)

<a id="a-local-evidence"></a>
## A 首轮画质与采样实测

- 小场景的接收面 D32、768 倍自发光、两枚米制标记及天空方向通过。1/256 实例分别覆盖 388,825/313,236 像素，预定间隙能区别实际实例。两档单 Primitive 实际查得 6,144/393,216 个索引，四个稳定样点符合折线剖面的解析 Reverse-Z。高档 2,103×1,183 的 FXAA 改变 6,355 像素，距预定边缘最远 1.345 像素，未改变上游配对 HDR/D32。低高档的平坦样点一致，匹配滤波前线性色的一次 sRGB 编码误差在 1 色码内。独立曝光按实际 FP32 表示核对，Unlit 颜色对照按各通道的原生半浮点步长验收。 [画质复算](../../../../build/artifacts/d17-t03/quality-audit.json) · [数值口径核对](../../../../build/artifacts/d17-t03/quality-oracle-notes.json) · [高档实际视口](../../../../build/artifacts/d17-t03/capture/display-high/view.png)
- 32 灯三路、扩展三路、透明三路和 83 灯的 Forward/Forward+ 配对已通过画质对照。扩展实际执行 4/12，另有 1 个 Unlit。透明组实际执行 2 个 BLEND 和 1 个体积折射，背景有 10 个 mip。稳定色样符合远到近的 `over`，透明前及代表性 D32 区分遮挡和入口，薄壁控制能区分吸收。 [画质与工作回执](../../../../build/artifacts/d17-t03/quality-audit.json)
- 正式矩阵实跑 20 组，各 120 个合格预热、240 个 CPU/交换/有效 GPU 样本。20 组的候选、场景、实际装载程序和生产回执均已与独立捕获对账，其中 19 组通过画质资格。复算保留 CPU、GPU、交换和宿主等待的各自口径。以 D17-T02 的原生受控报告核对末笔结算缺样和槽忙，另用两个负对照拒绝将缺样写成零及将帧槽等待加到 Present。交换画质证据的 View 和减少已执行扩展项均被比较入口拒绝，保有各自的原因。 [正式采样矩阵](../../../../build/artifacts/d17-t03/timing-matrix.json) · [比较资格与反例](../../../../build/artifacts/d17-t03/comparison-eligibility.json) · [统计复算](../../../../build/artifacts/d17-t03/cost-audit.json)
- 83 灯 Forward 与 Forward+ 以相反顺序追加一组正式复测，两轮准备中位数差均超过 `64 ms`。开发观测核对实际接受票据中的 `BuildFroxelLightLists` 为 `63.9765 ms`，外层准备为 `65.3956 ms`。复测共增加 480 个有效帧区间。记录相同画质和工作量下的聚焦性能目标，并保留单独的消耗边界。 [定向对照](../../../../build/artifacts/d17-t03/focused-evidence.json) · [瓶颈与目标](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#froxel-follow-up)
- 私有暂存目录只从正式资产、匹配的签收构建和程序化配方重建，7 个 GLB 与 19 个派生文档逐字节匹配。`Geometry-32` 的 4 个预热和 6 个原生样本与原画质见证对账。稳定报告用于后续精度修复与性能比较，原始数据仍在 `build/artifacts/d17-t03/`。 [独立暂存复测](../../../../build/artifacts/d17-t03/clean-replay-evidence.json) · [基准报告](../../../../Docs/Performance/OpenGLQualityCostBaseline.md)

<a id="a-quality-gate"></a>
## A 精度修复与基准复验

首轮同输入对照的 537,933 个连续区域像素中有 5 个 HDR 超差。独立补采的三条路径各与原捕获逐字节一致，同样 5 点再次超差。原始 83 灯 Deferred 的相机、覆盖、深度、灯表及成本报告已登记，其画质资格依照该轮 HDR 结果保留。D17-T03 维持 `2^-12 + 0.01 × abs(Forward)`，由精度子 Change 定位及修正核心 G1 法线的写入舍入。 [预登记判据](design.md#quality-gates) · [Deferred 原始报告](../../../../build/artifacts/d17-t03/runs/lights83-deferred/report.json) · [独立原生复现](../../../../build/artifacts/d17-t03/focused-evidence.json) · [精度子 Change](../2026-12-12-correct-deferred-hdr-precision/tasks.md#a-precision-evidence)

修复候选按原矩形、样本和覆盖规则复验 83 灯三路。Forward 与 Forward+ 的 HDR、D32 和显示逐字节相同。Deferred 的 537,933 个连续区像素及原 5 点全部通过，D32 逐字节一致，覆盖变化为 0，稳定区最大显示差为 1 色码。两条 Froxel 路实际交付 83 灯与 82 个局部灯完整表。32 灯有限列表、扩展组的 4/12 项实际 lit 扩展和透明组的 2 项 BLEND、1 项体积折射也按原判据通过。 [画质与工作复算](../../../../build/artifacts/d17-t03/precision-final/quality-audit.json)

正式复采 83 灯三路及 32 灯、扩展、透明的 Deferred 组。20 组主矩阵和 2 组原 Froxel 定向复测合计 5,280 个合格样本，复用的 16 组身份依据为实际装载程序、公共 exe、夹具、布局、画质票据及实际工作量。其中高档有效视口仍是实际 `2103×1183`，采自 `2560×1600` 显示器。新增 32 灯修后对照 240 个合格样本，同时保留同画质的原版对照 480 个样本。旧版 83 灯 Deferred 计时供追溯，矩阵中的 83 灯 Deferred 使用修后的合格样本。 [候选身份](../../../../build/artifacts/d17-t03/precision-final/candidate.json) · [正式成本复算与资格](../../../../build/artifacts/d17-t03/precision-final/cost-audit.json) · [基准报告](../../../../Docs/Performance/OpenGLQualityCostBaseline.md)

两个 Change 的 A 本地工作共用候选清单和问题单。建议 B 档位 Y，GPT-6.2 Astra `high`。审查重点为 G1 精度与图消费者、基准实际工作量以及正式图像与成本的配对。 [共同问题单](review-signed.md) · [交接清单](../../../../build/artifacts/d17-t03/precision-final/handoff.json)

<a id="a-correction-1"></a>
## A 第 1 轮整改

- CR-001、CR-002 的长期索引保留派生模型、场景身份、原始报告身份、配对回执和复用关系。空目录仅按版本化说明重建 Panel、1 实例及 256 实例，三份文件逐字节匹配，两个正式运行各取得 6 个合格样本并对账到原工作。复算保持原 83 灯稳定区和门槛，核对三路透明条纹、双层混合和 32 灯的原点相机、D32 与有限候选。 [基准索引](../../../../Docs/Performance/OpenGLQualityCostBaseline.json) · [重建回执](../../../../build/artifacts/d17-t03/a-correction-1/from-docs-rebuild.json) · [标样复算](../../../../build/artifacts/d17-t03/a-correction-1/quality-oracle-audit.json)
- CR-003 在真实着色分支观测四组受光像素、溢出和无效格。两路的 32 灯各为 0/518,535 次全表退路，83 灯各为 77,079/77,079 次全表退路，且均为溢出。覆盖与 Unlit 分组对账，工作色 RGB、D32 与显示图像匹配对应正常捕获。 [退路范围](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#froxel-pixel-coverage) · [分支复算](../../../../build/artifacts/d17-t03/a-correction-1/route-audit.json)
- CR-004 复算公开表的 22 组正式数据，按原数精度统一显示舍入。CR-005 明确 83 灯的收益门槛与原生资源上限，并登记 32 灯控制及同期 GPU 波动接受条件。 [成本复算](../../../../build/artifacts/d17-t03/a-correction-1/cost-table-audit.json) · [Froxel 优化边界](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#froxel-follow-up)
- 融入 B 注释后的核心包重建及同阶段摘要核对通过。修订候选的短跑用于交付和画质印证，长窗口报告依原实测身份使用。CR-001 至 CR-005 已完成 A 自检，待 B 复核。 [子 Change 整改](../2026-12-12-correct-deferred-hdr-precision/tasks.md#a-correction-1) · [共同问题单](review-signed.md#a-correction-1)

<a id="a-final-verify"></a>
## A 最终验证

2026-12-12，B 对两个 Change 的共同候选签收，CR-001 至 CR-005 全部关闭，核心 Shader 及注释通过。A 建议 Y 档、GPT-6.2 Astra `high`，B 实际调度配置待维护者确认。A 在独立暂存目录验证 24 个已签收库、10 个 Runtime 对象、31 个生成头、381 个 Shader 包和 43 份资产。核心包重编得到签收字节，签收工作树与图像/计时输入准确匹配。 [签收记录](review-signed.md#b-recheck-1) · [签收与交付清单](../../../../build/artifacts/d17-t03/final-verify/signed-intake.json) · [运行文件对账](../../../../build/artifacts/d17-t03/final-verify/delivery.json)

| 规格 | 实现与验收 |
|---|---|
| 可复测的七类基准 | 依据版本化索引核对小场景、实例、几何、多灯、扩展材质、透明与高分辨率。1／256 实例按文档在空目录生成，同字节匹配，沿正式入口交付。沿用签收时 `2560×1600` 显示器上的记录，高档有效栅格 `2103×1183`。 [基准索引](../../../../Docs/Performance/OpenGLQualityCostBaseline.json) · [派生输入重建](../../../../build/artifacts/d17-t03/a-correction-1/from-docs-rebuild.json) |
| 画质和成本的比较资格 | 新跑 83 灯三路及 32 灯 Deferred 匹配读回。83 灯稳定区域的 HDR、D32、覆盖及显示均通过；匹配扩展、透明和显示的签收结果按实际程序、输入和工作复用，错票据与缺扩展反例保留原拒绝理由。 [原生票据](../../../../build/artifacts/d17-t03/final-verify/native.json) · [比较资格对照](../../../../build/artifacts/d17-t03/comparison-eligibility.json) |
| 时长及资源分布 | 正式 32、83 灯 Deferred 各有 4 个合格预热和 12 个 Ready 样本，仅用于当前交付对账。22 组正式基准的 5,280 行按统一舍入复算，另有 240 个修后控制样本及 480 个原版等画质控制样本按签收身份复用。迟到、槽忙与选择性缺样取 D17-T02 已验收的受控记录。 [最终成本复算](../../../../build/artifacts/d17-t03/final-verify/cost-table-audit.json) · [受控等待和缺样](../../../../build/artifacts/d17-t02/final-verify/capture-and-control.json) |
| 优化候选的范围 | 按交错复测和实测 `BuildFroxelLightLists` 归因。两路 83 灯各有 77,079 个溢出全表像素，32 灯为零。已登记准备时间目标、GPU 波动界、32 灯控制与资源代价上限。证据不足的性能差异保留观察值。 [定向证据](../../../../build/artifacts/d17-t03/focused-evidence.json) · [全表与资源验收条件](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#froxel-follow-up) |

4 项增量需求、7 个场景与现有 Runtime、Renderer、RHI 和版控数据的职责一致。验收限定于当前 Intel OpenGL 4.6 环境。高分辨率、扩展和透明使用匹配的签收长窗口，短跑独立进行并保留实际设备与程序身份。 [最终验证清单](../../../../build/artifacts/d17-t03/final-verify/final-verification.json) · [独立画质复算](../../../../build/artifacts/d17-t03/final-verify/quality-oracle-audit.json)

<a id="spec-sync"></a>
## 主规格同步

精度子 Change 先同步两份主规格并完成归档。基准随后向 `project-baseline` 同步 4 项需求、7 个场景，保留原 Purpose 及 7 项既有需求与全部场景正文。独立核对主规格与增量一致，52 份主规格和含基准 Change 的 53 项严格校验均通过。 [精度子 Change 归档](../2026-12-12-correct-deferred-hdr-precision/tasks.md#spec-sync) · [基准主规格](../../../specs/project-baseline/spec.md) · [文本同步核对](../../../../build/artifacts/d17-t03/final-verify/spec-sync-baseline.json) · [归档前校验](../../../../build/artifacts/d17-t03/final-verify/baseline-pre-archive-validate.log)

<a id="archive-closeout"></a>
## 归档收尾

2026-12-12，先归档 Deferred HDR 精度子 Change，再归档 D17-T03 基准。移动前后的 6 份子 Change 工件和 5 份基准工件各自逐字节对账。保留共同签收原件及调整链接后的阅读副本。D17-T03 已验收，开发计划进入 D17-T04 · 完成连续运行与资源压力验收。 [正式归档回执](../../../../build/artifacts/d17-t03/final-verify/openspec-archive-baseline.json) · [归档工件对账](../../../../build/artifacts/d17-t03/final-verify/archive-move-baseline.json) · [签收阅读副本](review-signed.md) · [签收原件](../../../../build/artifacts/d17-t03/final-verify/signed/review-signed-original.md) · [当前阶段](../../../../Docs/History/Initial.md#current-stage)

核对归档与开发计划链接后，活动问题单已按模板逐字节恢复。基准 Change 完成 17/17 项，精度子 Change 完成 13/13 项。活动列表为空，52 份主规格通过归档后严格校验。 [模板对账](../../../../build/artifacts/d17-t03/final-verify/ledger-reset.json) · [归档后严格校验](../../../../build/artifacts/d17-t03/final-verify/post-archive-validate.log)
