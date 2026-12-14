# Code Review

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查无需关注 build 目录内容，只审核 Spec 实际开发内容。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | B 第 1 轮复核已签收，待 A 最终验证 |
| 模式 / 关联范围 | 单个 Change，D15-T07。 [工作包](../../../../Docs/History/Initial.md#d15-t07) · [verify-temporal-lens-and-display-pipeline](proposal.md) |
| Agent-A / Agent-B 会话 | Agent A 为本轮实施会话。Agent B 为维护者本次指定的独立审查会话。 |
| 待审版本 | v2.0 基准 a1d44150bf938c2b63558f3423007f3e6585d366。第 1 轮整改更新开发回放、成本复算、运行说明和 Change 证据，保留 B 对四个第一方文件的注释。清单登记暂存及未暂存差异、未跟踪项、原始样本、修正探针、链接库、Shader 包和各自回执。 [整改清单](../../../../build/d15-t07/a-fix-1/handoff.json) · [首审输入](../../../../build/d15-t07/native/handoff.json) |
| A 建议的审查档位 | X，GPT-6.2 Astra，xhigh。双 View 共用提交票据时须按 generation 区分历史、采集工作和迟到时长。原生在途 resize、换代及交换失败要联合核对已接受图、GPU 完成与资源退休。组合画质门槛及成本样本需要按同相位、实际档位复算。 [审查分级](../../../../Docs/Iteration/AgentModels.md#review-tier) |
| B 实际审查配置 | 维护者已指定本会话承担 B。实际档位、模型与推理级别未提供，保留待确认。 |
| 审查覆盖 / 排除项 | 通读 Forward.hpp、Forward.cpp 和 ScreenTiming.hpp、ScreenTiming.cpp。在 Frame 接受、GraphExecutor 及原生查询已有合同中核对直接消费者、错误分支、分项作用域和注释。按 Change 引用核对开发回放的结果与复算。 [执行与归属设计](design.md#attribution) |
| 检查入口、结果与限制 | 第 1 轮重新构建开发探针，11 项原生回放退出 0。两份分析覆盖最后一笔关闭查询和八组配置匹配的 768 笔原始成本样本。复用身份一致的正式 Debug／Release 构建及原生启动。验证范围为 Intel RaptorLake-S Mobile Graphics Controller、OpenGL 4.6.0 Build 32.0.101.6129 和 SDR sRGB。 [运行入口](../../../../build/d15-t07/a-fix-1/Run.ps1) · [A 整改自检](tasks.md#a-correction-1) · [首轮正式产品回执](../../../../build/d15-t07/native/product-smoke.json) |

## 问题与整改<a id="review-findings"></a>

B 首审提出 8 项。A 已逐项整改并自检，B 在第 1 轮复核关闭全部 8 项。CR-001 至 CR-006 涉及阶段验收回放能够证明的行为，CR-007 和 CR-008 涉及成本统计与运行说明。已核实的计时数值及正向检查见文末。

### CR-001 [P1] 三路径运动序列使用不同的 TAA 相位，终端色也缺少逐事件判据

- 位置：[StageQuality.inc](../../../../build/d15-t07/native/StageQuality.inc) 的 `VerifyMotion`、`TemporalQuality`，以及 [StageControl.inc](../../../../build/d15-t07/native/StageControl.inc) 的 `ViewTransitions`。产品入口是 [View::NextTaaSample](../../../../Engine/Renderer/View.cpp) 和 [共享显示链](../../../../Engine/Renderer/Paths/Forward.cpp)。
- 依据：连续序列按相同输入、生产相机、前驱状态和相位比较各角色，选定的运动、曝光、重置和恢复事件还须核对其实际窗口色。 [显示增量规格](specs/display-post-processing/spec.md) · [序列设计](design.md#sequence)
- 问题：三路在同一个 View 上依次切换，运动起点只等待前驱有效。B 用登记的 `GradeReplay.exe stage-sequence` 独立重放，同一个 +1 EV 事件分别落在相位 **5、11、1**。三路各自同相位的 HDR 红通道均从 17.4062 变为 34.8125，这支持单路曝光结论。运动段的显示样点和窗口红通道仅打印，恢复段也仅打印窗口 RGB。即使呈现上一笔颜色，这些断言仍可通过。静止矩阵在相位 3 的三点比较不能检出运动后的错帧。 [A 的序列](../../../../build/d15-t07/native/stage-sequence.log) · [恢复记录](../../../../build/d15-t07/native/stage-transitions.log)
- 整改与验证要求：对齐三路的起始相位、暖机历史和事件时刻。在匹配的运动帧核对有判别力的上游 HDR、配对 D32、历史及显示输入。至少选择能区分前后帧的运动、曝光和恢复样点，把实际 ViewOutput 按视口坐标映射到同笔窗口，与预登记的 RGB 参考和容差比较。记录相位、票据、坐标和最大误差。
- [x] A 已整改并自检
- A 修正与证据：每条路径先接受 None，再从 TAA 相位 0 开始暖机两个完整周期。两次运动和 +1 EV 事件在三路均落在相位 1、2、3。匹配位置的配对 D32 最大差为 0，HDR 最大差为 0.046875，逐角色通过既定容差。运动、曝光、静态重置和两类恢复读取同票据的 ViewOutput、呈现目标及实际窗口 RGB。选定样点逐通道通过 2 码界，上一笔已接受画面的颜色在同处被拒绝。 [运动与曝光](../../../../build/d15-t07/a-fix-1/stage-sequence.log) · [重置和恢复](../../../../build/d15-t07/a-fix-1/stage-transitions.log)
- [x] B 已复核通过
- B 复核与证据：通过。B 在正式 Release 库上重放三路运动，各路两次移动、+1 EV 均依次落在相位 1、2、3。三条路径配对 D32 的最大差为 0，HDR 最大通道差为 0.046875，各角色均通过预登记容差。运动与曝光的 27 个窗口 RGB 样点、静态重置与两类恢复的 9 个样点均在 2 码内，且能排除旧 ViewOutput。 [B 运动回放](../../../../build/d15-t07/b-recheck-1/stage-sequence.log) · [B 恢复回放](../../../../build/d15-t07/b-recheck-1/stage-transitions.log)

### CR-002 [P1] 运动中的 SSR 环境退路可以在没有有效未命中见证时通过

- 位置：[StageQuality.inc](../../../../build/d15-t07/native/StageQuality.inc) 的 `VerifyMotion`，第 175–178 行。相关生产者是 [Forward.cpp](../../../../Engine/Renderer/Paths/Forward.cpp) 的 `AddReflectionMips` 和透明前反射出口。
- 依据：运动后 SSR 命中须读取匹配的透明前历史，未命中处须得到相应环境光。 [运动场景规格](specs/display-post-processing/spec.md#requirement-preserve-a-comparable-physical-display-sequence-across-render-paths) · [质量判据](design.md#quality)
- 问题：`hits` 只统计置信度大于 0.02 且红通道大于绿通道两倍的像素。一个高置信度的非红命中就能满足 `hits < refl.size()`。即使所有接收面都被当作命中，或者最终着色丢掉环境项，当前计数仍可能通过。该计数也没有把命中色与透明前标记的位置和颜色对应起来。
- 整改与验证要求：沿用运动标样，在有效接收面上选取预期命中和预期未命中的位置。按各自生产栅格检查置信度及透明前标记，再以环境对照检查未命中处的实际受光 HDR。保留原票据、位置和颜色；一组能区分取错历史或丢失环境贡献的代表帧即可。
- [x] A 已整改并自检
- A 修正与证据：用实际接收面 D32 与解析镜面反射确定命中及未命中。代表性 Forward 运动帧的命中接收点为 (382, 221)，上一笔透明前标记位于 (476, 221)。零级原始追踪置信度为 0.259033，按置信度还原的 RGB 通过同位置透明前 HDR 比较，并区分覆盖在标记上的透明合成色。未命中接收点 (402, 255) 置信度为零。相同 D32、姿态及曝光下，实际受光 HDR 与 SSR Off 对照逐通道相等，关闭 IBL 后三通道均显著下降。只在此回放中调整原有透明片的覆盖范围，使投影位置有可区分的历史反向对照。 [SSR 回放](../../../../build/d15-t07/a-fix-1/stage-reflection.log) · [登记输入](../../../../build/d15-t07/a-fix-1/correction-inputs.json)
- [x] B 已复核通过
- B 复核与证据：通过。B 复现了 A 的 Forward／None 对照，并在 Forward、Forward+、Deferred 各以 TAA、Physical DoF、Bloom High 补测同一镜面。相位 0 → 1 时，接收点 (382,221) 命中前帧 (472,221) 的透明前标记，置信度 0.263916，归一 RGB 可区分透明合成色。未命中点 (402,255) 的置信度为 0，三路原生 HDR 与同相位 SSR Off 对照一致，关闭环境后各通道下降。 [B 原对照](../../../../build/d15-t07/b-recheck-1/stage-reflection.log) · [Forward](../../../../build/d15-t07/b-recheck-1/combined-ssr-0.log) · [Forward+](../../../../build/d15-t07/b-recheck-1/combined-ssr-1.log) · [Deferred](../../../../build/d15-t07/b-recheck-1/combined-ssr-2.log)

### CR-003 [P1] 关闭回放在释放应用持有者前主动排空了 GPU

- 位置：[StageTiming.inc](../../../../build/d15-t07/native/StageTiming.inc) 的 `TimerWitness(shutdown)`、[Harness.inc](../../../../build/d15-t07/native/Harness.inc) 的 `Session::~Session` 第 202–208 行、[Runtime/Main.cpp](../../../../Runtime/Main.cpp) 的产品退出顺序。
- 依据：以带在途历史、镜头和分项查询的正常关闭验证最后提交的完成、资源与查询结算。 [任务 4.3、5.2](tasks.md) · [关闭设计](design.md#lifetime)
- 问题：回放在提交钩子观察到票据 868 的 Event 未就绪，记录池中 116726788 字节。随后 `Session` 析构体先执行 `device.WaitForIdle()`，才析构帧槽、统计和图池，最后调用宿主关闭。产品退出会先释放应用侧持有者，由提交包保活在途对象，宿主完成排空。回放的提前等待掩盖了最后一个应用引用释放过早的回归。该关闭日志的 123 个后处理区间均为 ready；交换失败日志另有 90 个 closed。 [关闭日志](../../../../build/d15-t07/native/stage-shutdown.log) · [查询终态](../../../../build/d15-t07/native/timers-summary.json)
- 整改与验证要求：使该入口按产品顺序停止提交、释放应用持有者、结算查询并关闭，在最后一笔真实未完成时进入该顺序。记录同票据完成或排空、查询终态和宿主关闭结果。允许查询在退出期间自然就绪。
- [x] A 已整改并自检
- A 修正与证据：先收妥前序票据的采样槽。最后一笔正常交换后，仍在实际 fence 未完成时释放 FrameStatistics、命令列表、帧槽，再收拢场景、Renderer 和池，由宿主关闭完成原生排空。最终票据 829 在释放应用持有者时有 46,721,644 字节在途。宿主原生排空完成同票据，整图为 closed，79 个分项区间结算为 3 个 ready 和 76 个 closed。 [关闭回执](../../../../build/d15-t07/a-fix-1/stage-shutdown.log) · [终态复算](../../../../build/d15-t07/a-fix-1/timers-summary.json)
- [x] B 已复核通过
- B 复核与证据：通过。B 的最后一笔共享票据为 816。释放应用持有者入口时 fence 仍未完成，池中有 46,721,644 字节在途。宿主排空将完成位置从 815 推进到 816，提前 WaitForIdle 次数为 0。按原票据和两路 View 身份复算，整图与 79 个已借分项均以 closed 结算一次，时长字段为空。 [B 关闭回放](../../../../build/d15-t07/b-recheck-1/stage-shutdown.log)

### CR-004 [P1] Shader 换代只证明旧颜色可读，缺少旧管线随提交退休的证据

- 位置：[StageLifetime.inc](../../../../build/d15-t07/native/StageLifetime.inc) 的 `ExerciseReload` 第 94–171 行；产品侧涉及 [ForwardRenderer 的程序代发布](../../../../Engine/Renderer/Paths/Forward.cpp) 和 [OpenGL 提交包保活](../../../../RHI/OpenGL/CommandListOwnership.cpp)。
- 依据：换代时保留旧图、管线和附件，按真实 GPU 完成与剩余引用退休。 [任务 4.2](tasks.md) · [在途设计](design.md#lifetime)
- 问题：回放保留旧 ViewOutput 和 TAA 附件，在首次换代前同步读取旧色及镜头增量，末尾等待空闲并在仍持有旧引用时复读。新代效果、TAA 重建、SSR 接续和坏候选拒绝均有数值见证。但回放没有把发布边界上的旧代在途提交对应到其管线，也没有观察归还最后引用后的退休。管线过早释放或旧代长期滞留都可能留下相同的旧色读数。 [换代日志](../../../../build/d15-t07/native/stage-reload.log)
- 整改与验证要求：在一次实际发布边界标记最近使用旧代的提交和管线，记录其未完成状态、换代后的保活，以及该提交完成且最后引用归还后的释放或可回收状态。可复用已有能对应同一边界的记录。保留现有镜头和 TAA 换代颜色判据。
- [x] A 已整改并自检
- A 修正与证据：候选准备完成后，在两路正常出图产生的旧代票据仍未完成时观察真实发布。旧 Bloom 程序来自该票据实际执行的主路 Pass，并在 native 提交包内有保活引用。发布后旧 fence 仍 pending 且程序可用。轮转帧槽后核对旧票据 3747 完成、旧 GL 程序 27 删除和新程序 31 继续有效。Bloom 成色、TAA 重建、SSR 接续及坏候选拒绝的原生检查同时通过。 [换代与退休](../../../../build/d15-t07/a-fix-1/stage-reload.log)
- [x] B 已复核通过
- B 复核与证据：通过。B 观察到旧票据 3862 的提交包持有实际执行的 Bloom 程序 27。新代发布后旧 fence 仍 pending、旧程序仍存活；原票据完成并轮转帧槽后程序 27 已删除，新程序 31 有效。镜头换代接续两历史，TAA 换代仅重建自己的历史，不兼容候选保持旧活动代。 [B 原生发布与退休](../../../../build/d15-t07/b-recheck-1/stage-reload.log)

### CR-005 [P2] Bloom 的曝光检查测到了合成总色倍率

- 位置：[StageControl.inc](../../../../build/d15-t07/native/StageControl.inc) 的 `LensQuality` 第 161–173 行；对应 [Bloom 合成](../../../../Engine/Renderer/PostProcess/Bloom.cpp)。
- 依据：选定的孤立超白应产生正光晕，+1 EV 后需要核对曝光归一的 Bloom **增量**。 [镜头判据](design.md#quality)
- 问题：`changed[signal][0] / onlyBloom[signal][0]` 的分子和分母都是含底色的最终 HDR，只在原曝光下做了开关对照。对亮底色而言，光晕误差会被总色稀释。日志里的倍率 2 因此不能直接支持两档曝光的 Bloom 增量等比。 [镜头记录](../../../../build/d15-t07/native/stage-lens.log)
- 整改与验证要求：在两档曝光的同相位分别读取 Bloom 实际输入和输出，求同位置的差，再按预曝光归一比较。选正增量足以区分 FP16 量化误差的光晕位置，记录两组输入、输出和增量。
- [x] A 已整改并自检
- A 修正与证据：在相位 3 的亮片外围 (248, 312) 分别读取两档曝光的实际 Bloom 源色与输出 HDR。预曝光 1 和 2 时，红色源值为 4.22656 和 8.45312，输出为 5.39453 和 10.7891。各自用输出减输入并按各自预曝光归一，增量均为 1.16797，实测差为零，FP16 容差为 0.015625。 [镜头回放](../../../../build/d15-t07/a-fix-1/stage-lens.log)
- [x] B 已复核通过
- B 复核与证据：通过。B 在相位 3、同一光晕位置 (248,312) 重放，票据 912 和 928 分别使用预曝光 1 和 2。按两笔各自的 Bloom 输出减实际输入并除以预曝光，红通道增量均为 1.16797，差值 0 落在 FP16 误差界 0.015625 内。 [B 镜头回放](../../../../build/d15-t07/b-recheck-1/stage-lens.log)

### CR-006 [P1] 成本组画质门槛会接受错误的 HDR 及陈旧的视口颜色

- 位置：[StageTiming.inc](../../../../build/d15-t07/native/StageTiming.inc) 的 `MeasureStage` 第 98–111 行，[GradeReplay.cpp](../../../../build/d15-t07/native/GradeReplay.cpp) 的 `CheckNativeGrade` 及 [ColorChecks.inc](../../../../build/d15-t07/native/ColorChecks.inc) 的 `ReadWindow`。
- 依据：各成本组必须对应已通过同配置 HDR 和最终显示质量检查的普通接受帧。 [成本规格](specs/render-frame-statistics/spec.md#requirement-compare-temporal-and-lens-cost-at-verified-quality) · [采样设计](design.md#sampling)
- 问题：组门槛要求一个 HDR 红通道有限、D32 大于零，并比较呈现目标和窗口的红通道。`CheckNativeGrade` 从被测 HDR 计算调色预期，能发现调色读取错误，却允许上游先给出错误的有限 HDR。名为 `viewportCode` 的样本实际读自已经合成 UI 的 presentation target；它与后缓冲一致也能发生在视口显示旧图时。八组 gate 的窗口红码全部为 **255**。这组数据不能区分部分档位误用或颜色串帧。 [原始 gate 与票据](../../../../build/d15-t07/native/stage-cost.log)
- 整改与验证要求：将各组绑定到可复用的、同有效配置的画质见证；缺少的组补一个可区分其效果的 HDR 区域及未饱和窗口 RGB 对照。串起本次 ViewOutput、视口位置、终端色和接受票据。输入、产品和测量范围一致时可沿用已有成本样本。
- [x] A 已整改并自检
- A 修正与证据：逐一重放八个原成本组的实际配置。用固定 Unlit 底色、解析高度雾积分及投影 D32 核对 HDR，按有效阶段分别检验高频条纹历史贡献、焦面与近远失焦、Bloom 增量和 Low／High 足迹。各组借同票据的真实窗口 RGB 检出旧曝光画面，逐通道通过 2 码界。以路径、有效 AA／镜头、两套布局和核对过的产品及输入身份关联原始 768 笔成本样本。 [八组画质日志](../../../../build/d15-t07/a-fix-1/stage-cost-gates.log) · [成本复算](../../../../build/d15-t07/a-fix-1/cost-summary.json)
- [x] B 已复核通过
- B 复核与证据：通过。B 重放八个实际组合，固定 Unlit 色样、解析雾与投影深度提供上游参考，启用的 TAA、DoF、Bloom 各有条纹、焦面/离焦或光晕对照。24 个未饱和 RGB 样点均按实际 ViewOutput 映射到同票据的呈现目标和窗口，能检出旧曝光画面。B 按档位、SSR 状态、View 与两套布局核对了原成本样本。 [B 八组画质](../../../../build/d15-t07/b-recheck-1/stage-cost-gates.log) · [原始成本样本](../../../../build/d15-t07/a-fix-1/original-stage-cost.log)

### CR-007 [P2] 成本汇总遗漏同批已采样的屏幕效果分项

- 位置：[Analyze.py](../../../../build/d15-t07/native/Analyze.py) 的 `groups`、`validate`、`cost`，以及 [成本结果](../../../../build/d15-t07/native/cost-summary.json)。
- 依据：按正常接受票据报告整图及该 View 已采样的各有效分项的 n、中位数和 p95。 [成本规格](specs/render-frame-statistics/spec.md) · [采样设计](design.md#sampling)
- 问题：复算只对 `post-pass` 分组。以 Forward 组合票据 858 为例，`depth`、`ssr`、`history-copy` 另有 2、22、1 个实测区间。B 按同票据和完整 View 身份复算，该组三项各有 96 笔，SSR 中位数 1.844 ms、p95 5.483 ms。八组都已有这三项完整区间，当前报告漏掉 24 组分布。 [原始样本](../../../../build/d15-t07/native/stage-cost.log)
- 整改与验证要求：从原日志关联 `screen-work` 和 `screen-pass`，补齐实际生效分项及其完整样本数、分布与单位，保留已裁剪和缺样状态。该项可直接复算。
- [x] A 已整改并自检
- A 修正与证据：按提交票据与完整 View 身份关联 screen-work 和 screen-pass，且仅汇总查询完整并全部 ready 的分项。八组 depth、ssr、history-copy 均各有 96 笔，保留 SAO／接触阴影的裁剪状态。Forward 组合的 SSR 中位数 1.844 ms，p95 5.4832 ms。 [成本复算](../../../../build/d15-t07/a-fix-1/cost-summary.json)
- [x] B 已复核通过
- B 复核与证据：通过。B 独立关联 768 笔原始接受票据、完整 View 身份和逐 Pass 终态，复算八组的 n、中位数和最近秩 p95。depth、ssr、history-copy 的 24 组分布每组均为 3 轮 × 32 笔。Forward 组合 SSR 为 1.8440 / 5.4832 ms；SAO 与接触阴影保留 culled 状态。各组已报告的 CPU、等待、整图和有效分项统计均吻合。 [成本汇总](../../../../build/d15-t07/a-fix-1/cost-summary.json) · [B 复算入口](../../../../build/d15-t07/b-recheck-1/CheckCost.py)

### CR-008 [P2] 运行说明中的 HDR 读点和镜头计时范围与实际图不一致

- 位置：[Docs/Build.md](../../../../Docs/Build.md#run-options) 的显示前读回与 `post-work` 说明，[计时归属设计](design.md#attribution)；实现见 [DeclareView](../../../../Engine/Renderer/Paths/Forward.cpp)、[DoF 声明](../../../../Engine/Renderer/PostProcess/DepthOfField.cpp)、[Bloom 声明](../../../../Engine/Renderer/PostProcess/Bloom.cpp) 及 [AddBufferUpload](../../../../Engine/Renderer/FrameGraph.cpp)。
- 依据：显示变换读取最后生效的 HDR 生产版本；分项按实际执行且归属该组的 Pass 计算，消费说明应能由相同票据复算。 [显示源规格](../../../specs/display-post-processing/spec.md#requirement-preserve-the-matching-pre-display-hdr-comparison-source) · [计时增量规格](specs/render-frame-statistics/spec.md)
- 问题：运行说明仍指示显示前比较读取 `composite.hdrColor`。它位于雾、TAA 和镜头之前，显示实际读取 `displayHdr`。说明还把 DoF/Bloom 控制上传描述成计入整图的合批。当前图为 DoF 声明 1 个独占上传加 6 个渲染 Pass，为五层 Bloom 声明 5 个独占上传加 10 个渲染 Pass，全部在各自 `timedPasses` 内。原始分项数正是 7 和 15。组求和也需写明完整性条件；压力票据 851 的主路 DoF 执行 7 个 Pass、只取得 2 个查询，两个 ready 秒数只能作为单 Pass 记录。 [正常样本](../../../../build/d15-t07/native/stage-cost.log) · [部分采样](../../../../build/d15-t07/native/stage-query-pressure.log)
- 整改与验证要求：将运行文档和设计中的生产位置、独占上传范围、完整分项求和条件与已采用的实现对齐。用一笔正常票据和上述部分采样票据核对说明及统计单位。
- [x] A 已整改并自检
- A 修正与证据：运行说明给出实际 displayHdr 及同采样栅格的 preTemporalHdr/D32 配对，设计和说明包含 DoF 的 1 次专属上传及 6 个渲染 Pass，与五层 Bloom 的 5 次上传及 10 个渲染 Pass。原票据 841 的主 View 完整结算 DoF 7 项和 Bloom 15 项。压力票据 851 的主 View DoF 执行 7 项，只有 2 笔 ready，保留单 Pass 秒数，分项总时长留空。 [运行说明](../../../../Docs/Build.md#run-options) · [计时归属设计](design.md#attribution) · [两票据复算](../../../../build/d15-t07/a-fix-1/timing-scope.json)
- [x] B 已复核通过
- B 复核与证据：通过。B 对照 DeclareView 的最后有效 HDR、实际上传声明与 ScreenTiming 的执行计数核实两处文档。完整票据 841 的主路 DoF 为 7/7、Bloom 为 15/15；压力票据 851 的主路 DoF 为 7 个执行、2 个 ready，整组时长留空。 [运行说明](../../../../Docs/Build.md#run-options) · [归属设计](design.md#attribution) · [票据与秒数](../../../../build/d15-t07/a-fix-1/timing-scope.json)

## B 的注释覆盖

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| [Forward.hpp](../../../../Engine/Renderer/Paths/Forward.hpp) | 核对 View 工作集、图输出和帧槽所有权 | 补充显示与渲染的两套布局、`OwnsPass` 的使用顺序 | 声明区间经图编译裁剪，执行点才决定计数 | 本版已核对 |
| [Forward.cpp](../../../../Engine/Renderer/Paths/Forward.cpp) | 核对准备、选路、容量重试、共享上传、三路径汇合及提交确认 | 透明前反射、雾后颜色、稳定 TAA 和镜头显示色各有生产点 | 补充三个后处理分项的起止、独占常量上传与旁路；共享页和下游显示各有独立声明位置 | 已核对，CR-008 关闭 |
| [ScreenTiming.hpp](../../../../Runtime/ScreenTiming.hpp) | 宿主线程持有查询池，异步记录保存值身份 | 补充 `Prepare` 的同图计划前提，`Finish` 的非零票据、槽序和未发布颜色的回收语义 | 声明借用结束后，区间继续按原 View 和提交结算 | 本版已核对 |
| [ScreenTiming.cpp](../../../../Runtime/ScreenTiming.cpp) | 核对逻辑资源首用、开始查询、发布与最后轮询 | 说明 TAA 建史/解析由接受前驱判断，相位可绕回零 | 补充部分查询的组状态与完整求和条件；复核拒绝前缀、迟到读数和关闭终态 | 本版已核对 |

## 本轮验收与留存

- **B 首审结论（2026-12-06）**：D15-T07 待 A 整改，CR-001 至 CR-008 开放。四个第一方文件的注释审查已完成。三路径组合画质、在途退出与换代、同画质成本的阶段验收保持待签。
- **版本**：首审开始时 HEAD 为 `a1d44150bf938c2b63558f3423007f3e6585d366`，暂存差异为空，工作树 diff 的 SHA-256 为 `aa964024ee6a990da6f3e8c782cc330feb6fcee8a4c142c292d55c586ad0b716`。按 A 清单逐项核对 14 个工作树输入、30 个回放输入、748 个 Shader 包、23 个链接库、5 个可执行文件和 29 个证据文件，16 笔运行回执均与登记的程序及日志相符。该清单标识 B 补注前的候选。 [候选清单](../../../../build/d15-t07/native/handoff.json)
- **代码检查**：核对了 Renderer 的 Pass 半开区间、逻辑资源首用去重、执行器起止点、主路与离屏路各自的发布及 OpenGL 的查询保活。实际提交票据与 View generation 能区分共享提交的两路记录。采集压力下仍可发布颜色，部分组有明确缺样。 [图执行](../../../../Engine/Renderer/RenderGraph/GraphExecutor.cpp) · [发布顺序](../../../../Runtime/Frame.cpp) · [查询生命周期](../../../../RHI/OpenGL/CommandListQueries.cpp)
- **B 实际运行**：在 Intel RaptorLake-S Mobile Graphics Controller / OpenGL 4.6.0 Build 32.0.101.6129 的隐藏宿主上运行 `GradeReplay.exe stage-sequence`，退出 0。每条路径两次移动分别检出 42、129 个显露样点，各路径自己的 +1 EV 对照通过。逐行复算 4 份计时日志的分项归属和终态，以及 768 笔成本样本的 CPU 工作、两种等待、整图和有效后处理 GPU 分布，已报告数值吻合。另从同批日志复算了 CR-007 中的屏幕分项。`openspec validate verify-temporal-lens-and-display-pipeline --strict` 通过。
- **复用与限制**：Debug／Release 正式构建、两次产品启动及其余原生入口沿用 A 的匹配回执。B 对四个产品文件只编辑注释，逐文件核对非注释行和预处理指令。当前证据限于上述设备、SDR sRGB 和登记输入。 [A 本地记录](tasks.md#a-local-verification)
- **B 第 1 轮复核签收（2026-12-06）**：CR-001 至 CR-008 全部关闭。D15-T07 本轮实现、验收证据与四个第一方文件的注释通过。B 对照源码确认本轮四份文件与首审补注后逐字节一致，后处理生产点、执行区间和查询回收合同保持准确。
- **签收输入**：基准 `v2.0@a1d44150bf938c2b63558f3423007f3e6585d366`，A 整改清单 SHA-256 为 `248c0f155506d3ea4931c5708d1854bf16acceb4ae1d62fae9adb5abba80c19e`。B 核实全部 14 个工作树输入、35 个回放输入、748 个 Shader 包、23 个链接库、6 个可执行文件、20 个证据文件及 11 笔修正回执。签收清单记录复核回填后的实际工作树及独立回放输入。 [A 交接清单](../../../../build/d15-t07/a-fix-1/handoff.json) · [B 签收清单](../../../../build/d15-t07/b-recheck-1/signed-inputs.json)
- **实跑与复用**：B 在同一 Intel OpenGL 4.6 / SDR sRGB 宿主上重放运动、恢复、反射、镜头、成本画质、在途关闭和换代七个整改入口，另用相同产品代码和库构建三路径 TAA/SSR 组合对照。十次运行均退出 0。768 笔性能样本采用原始测量；B 独立复算分布。正式 Debug／Release 构建及启动、其余原生回放沿用已核对身份的证据。
- **A 最终验证**：8.1 最终 verify 和 8.2 规格同步、归档及 D15 出口仍待 A 执行，归档成功前保留本单。
