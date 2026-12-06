# Tasks

## 1. 冻结阶段回放与观测输入

- [x] 1.1 以已归档的 D14／D15 第一方标样和现有原生回放为基础，形成 `build/d15-t07/` 的可复建静态场景、事件序列与运行入口。记录来源、许可、内容哈希、构建输入、正式 Shader 包及探针链接库身份。验收以实际 GL 宿主能按固定的相机、渲染／显示布局和预曝光取得普通接受回执为准。 [冻结输入方案](design.md#frozen-inputs)
- [x] 1.2 运行前登记角色、取样位置、独立参考、预期变化和容差。通过一笔有非零 jitter、不同两套布局的普通帧验证观察入口能按图版本读出同笔各阶段，再对照无额外导出的正常图、实际档位和接受状态，识别导出对活性和预算的影响。 [观测与比较](design.md#sequence) · [质量判据](design.md#quality)

## 2. 验证三路径和连续帧

- [x] 2.1 完成 Forward、Forward+、Deferred 各自 None／FXAA／TAA 的九项普通接受见证。按相同 AA、栅格、前驱状态和可匹配相位核对 HDR、D32／覆盖、实际 ViewOutput 与窗口色。在有奇数偏移的双布局核对角色和阶段，等布局直写用一项对照。单笔基线允许复用身份和覆盖匹配的 T06 结果。 [连续输出规格](specs/display-post-processing/spec.md#requirement-preserve-a-comparable-physical-display-sequence-across-render-paths)
- [x] 2.2 用同一透视脚本执行三条路径的 TAA 连续段，包含静态细节累积、相机平移和旋转、遮挡显露、折射和 BLEND 足迹、SSR 真实命中及环境退路、独立 +1 EV。以每路实际接受的 HDR 和窗口序列验证正前驱贡献、当前重建、透明前 SSR 读点和一次曝光倍率。用两轮 16 相位核对固定细节收敛、空间误差和显示序列。 [量化判据](design.md#quality)
- [x] 2.3 回放同一工作输入的静态内容编辑、camera cut、单独路径切换、同路径 AA 切换及隐藏／恢复。记录兼容恢复与恢复前已不兼容各一例，读取实际输出、配对历史和 UI effective 回执。以主／离屏各自的接受表核对旧票据、首帧和后继，验证每个事件的影响止于相应角色和 View。 [接受事务](design.md#sequence)

## 3. 验证镜头、调色与真实窗口

- [x] 3.1 相同上游和相位验证 DoF Off／Physical、Bloom Off／Low／High 及二者协作。核对焦平面、近／远层亮点与遮挡、亮度阈值、正光晕、奇数尺寸和 +1 EV 归一增量。开关时同时确认两历史、目前实际显示 HDR、灯集合和分项存活工作，只补局部签收结果缺少的组合对照。 [镜头质量判据](design.md#quality)
- [x] 3.2 用实际 HDR 生产色和独立 SDR 参考核对灰阶、高亮和发生 gamut mapping 的非中性色样，检查调色、FXAA、空间输出及 ViewOutput 的域与栅格。加入已知颜色和覆盖率的实际 UI 叠加，同时读线性合成底色、呈现目标和最终窗口码，按存储量化和一次编码判据核对覆盖处与留白处。 [色彩判据](design.md#quality) · [窗口呈现](../../../../Docs/Architecture.md#present)

## 4. 验证历史和镜头的在途寿命

- [x] 4.1 在主／离屏各有真实历史的序列保持旧输出引用，取得实际在途证据后 resize 一路，构造一个可区分的历史／镜头预算旁路或拒绝并解除。沿同一获得窗口和录制链验证一次真实取消或可恢复失败。比对实际接受／取消／呈现和完成票据、旧版标记与 D32、新版读回、池用量及各自恢复时的前驱。 [双 View 压力序列](design.md#lifetime)
- [x] 4.2 用真实 Shader 组交付验证镜头专用换代和 TAA 生产换代，并用一项不兼容活动绑定证明候选拒绝。逐事件核对完整代发布、两种时域角色和实际颜色读回，记录有旧引用时管线和附件的保活及实际完成后的退休。 [热重载合同](../../../specs/shader-generation-reload/spec.md) · [压力设计](design.md#lifetime)
- [x] 4.3 用带实际在途历史和镜头图的正常关闭验证停止新工作、排空已提交资源、释放旧引用并退出。记录真实完成及原生关闭回执。分项查询的关闭终态复用 5.2 的同类退出见证。 [关闭合同](../../../../Docs/Architecture.md#shutdown)

## 5. 交付分项观测并测量成本

- [x] 5.1 在共享后段声明 TAA、DoF、Bloom 的归属范围，沿现有按需采集按存活 Pass、View 与接受票据输出工作和区间，说明范围、字段及单位。在同图双 View 验证建史／解析、不同档位的实际区间和关闭效果的零专属工作，核对既有 `screen-*` 记录、逻辑与实际存储的口径。 [分项规格](specs/render-frame-statistics/spec.md#requirement-attribute-temporal-and-lens-gpu-work-to-the-accepting-view-and-submission) · [归属设计](design.md#attribution)
- [x] 5.2 用组合图做采集开／关和一次真实计时配额压力的定向对照，核对池满时接受颜色、原历史票据与普通图容量。回放迟到样本、未接受前缀及已接受场景后的窗口交换失败，按原 View 与票据核对每个待结算区间及关闭终态。实际查询就绪和原生退休均由对应票据提供。 [在途压力](design.md#lifetime) · [既有分项签收](../2026-12-03-verify-screen-space-effects-across-paths/tasks.md#final-verification)
- [x] 5.3 在质量门槛通过后测量三路径同档组合及 Forward 的旁路、单开和 Low／High 对照。按冻结窗口留存原始票据、有效档位、逻辑资源、实际原生计数及可重算的 CPU 工作／等待、整图及分项 GPU n、median、p95。对迟到、跳过或区间不完整记录原因。按约定样本和环境限定结论，只补存在实际样本缺口的组。 [采样方案](design.md#sampling) · [成本规格](specs/render-frame-statistics/spec.md#requirement-compare-temporal-and-lens-cost-at-verified-quality)

## 6. A 本地集成与交接

- [x] 6.1 完成受影响的正式 Debug／Release 构建和真实窗口宿主启动检查。用正式 Release 产品、Shader 包及同身份回放确认关键阶段见证和帧统计，核对 OpenSpec、运行文档、样本及源码身份。留存实际跑过、复用且匹配、以及仍未覆盖的范围。三个工作包门槛均有证据、相关缺口已处理时停止追加用例。 [构建入口](../../../../Docs/Build.md) · [验证规范](../../../../.agents/skills/physara-verification/SKILL.md)
- [x] 6.2 在 [当前问题单](review-signed.md) 记录基准提交、暂存与未暂存差异、相关新文件、证据、运行命令和已知限制。按实际组合时域、原生在途寿命与采样归属风险填写 B 审查档位建议。完成本地检查后由维护者调度独立 B，B 的任务保持待办。 [审查分级](../../../../Docs/Developments/AgentModels.md#review-tier) · [独立审查流程](../../../../AGENTS.md#review-loop)

## 7. 独立审查、整改和复核

- [x] 7.1 B 独立核对待审版本与证据，按实际改动审查直接消费者及整个相关第一方文件并补齐注释。在问题单记录覆盖、可触发的缺陷、相关证据、调度与实际配置，以可复现时域、资源寿命和成本归属检查支持结论。2026-12-06 首审完成，CR-001 至 CR-008 待 A 整改。 [B 首审与证据](review-signed.md#问题与整改)
- [x] 7.2 A 按当前问题单的稳定 CR 编号逐项整改，保留 B 注释并自查受影响的接口及回归证据。回交改动身份、修复、实际运行和限制，由 A 勾选本项。没有整改项时按审查规范登记适用性。2026-12-06 完成 CR-001 至 CR-008 第 1 轮整改自检。 [整改证据](#a-correction-1)
- [x] 7.3 B 核对实际整改版本并独立复核证据和注释，按需要继续本轮闭环。B 关闭认可的发现并对最终代码正确性、注释可读性与验收版本签收，记录证据和限制。 [审查和注释](../../../../.agents/skills/physara-review/SKILL.md)

## 8. 最终验证、同步和 D15 归档

- [x] 8.1 B 签收后，A 核对实际工作树、生成包、读回与采样产品和证据的签收身份。在匹配版本上完成 8 项最终原生复验、两次正式产品启动及 768 笔匹配样本复算。 [最终验证](#final-verification) · [验收规范](../../../../Docs/Architecture.md#tests)
- [x] 8.2 已保留签收问题单、审查配置记录和验收证据。两份增量已同步，主规格严格校验通过，Change 已归档。归档链接核对后重置问题单，结算 D15-T07 三项检查及 D15 出口，并更新 D16 入口与 A 开发档位建议。 [归档记录](#archive-closeout) · [开发计划推进](../../../../Docs/Developments/Developments.md#current-stage)

<a id="a-local-verification"></a>
## A 实施与本地验证

在 v2.0@a1d4415 上沿用 ForwardOutput 的声明范围和 Runtime 非阻塞计时池，为 HDR TAA、DoF 与 Bloom 记录实际存活 Pass、首用逻辑字节、实际配置和两个像素布局。按 View index/generation 和原接受票据结算，既有屏幕效果记录仍使用原格式。回放源与 Shader 变体位于工作包的开发目录。 [图声明](../../../../Engine/Renderer/Paths/Forward.cpp) · [采集与结算](../../../../Runtime/ScreenTiming.cpp) · [字段与单位](../../../../Docs/Build.md#运行)

| 验收 | 当前原生证据 |
| --- | --- |
| 同票据生产与额外导出对照 | 在两套布局及非零相位下读取雾后颜色、D32、两种历史、镜头合成、调色与实际窗口码。撤除额外导出后在匹配相位比较同配方输出，原生终端码差在 2 码内。观测导出增加了实际编译图字节，成本样本采用普通导出范围。 [实际生产与读回](../../../../build/d15-t07/native/ownership.log) |
| 三路径和 AA | 三路径各以 None、FXAA、TAA 实际接受。在奇数带偏移渲染矩形上核对同 AA、同相位的 HDR 和 D32，显示终端沿用独立 SDR 参考。代表 FXAA 滤波和空间缩放也从本图源验证，等布局额外检查直写储存。 [三路径矩阵](../../../../build/d15-t07/native/stage-matrix.log) |
| 事务及镜头 | 原生回放分别触发静态内容编辑、camera cut、只切换路径、只切换 AA、隐藏与相容和不相容恢复。DoF/Bloom 组合观察到近／远离焦，焦平面样点保持，镜头切换时两种历史接续，预曝光加一档的 Bloom HDR 比为 2。 [逐事件票据](../../../../build/d15-t07/native/stage-transitions.log) · [镜头与曝光](../../../../build/d15-t07/native/stage-lens.log) |
| SDR 和 UI | 零饱和度标样的视口码为 (173,173,173)，相邻微量饱和度的结果为 (173,173,171)。高光与色域边界的非中性色样按固定参考核对。sRGB UI 覆盖标样实际窗口码为 (208,178,209)，与独立解码、线性混合和一次窗口编码相符。 [灰阶](../../../../build/d15-t07/native/cell-gray.log) · [色域边界内](../../../../build/d15-t07/native/neighbor-upper-inside.log) · [色域边界外](../../../../build/d15-t07/native/neighbor-upper-outside.log) · [窗口读回](../../../../build/d15-t07/native/stage-matrix.log) |


双 View resize 前观测到原呈现槽的真实 Event 未就绪。本轮旧票据 859、新票据 860。17 MiB 的实际图编译额度使主路保留旧票据，离屏路继续交付。解除额度后，取消的录制前缀 863 保有退休票据，864 从两路各自的 862 恢复。旧 RGB 和 D32 在跨布局、拒绝及恢复后逐像素相等。关闭回放观察到在途 Event 和图池占用，原生宿主完成关闭。 [容量与取消](../../../../build/d15-t07/native/stage-lifetime.log) · [在途关闭](../../../../build/d15-t07/native/stage-shutdown.log)

文件观察、CPU 编译及原生 Pipeline 采用现有 Shader reload 路径。Bloom 专用代 1 → 2 后实际 HDR 光晕增量比为 0.493333，两种前驱均接续。TAA 专用代 2 → 3 后，独立重建 R 为 17.4531，新包实际读回为 16.9219，TAA 重新建史而反射沿原前驱执行。请求 7 缺失活动资源绑定而被拒绝，活动代及旧保留颜色仍可核对。 [真实候选与读回](../../../../build/d15-t07/native/stage-reload.log)


### 连续帧与相位对照

同一透视序列在三条路径分别验证两次平移和旋转。独立含遮挡表面的 D32 重投影分别识别出 42 和 129 个显露样点，当前重建比较均位于 2 FP16 ULP 内。三个路径均观察到透明反应区退回当前重建、可靠区域的可辨历史贡献、带颜色的 SSR 命中与环境退路。曝光阶段固定姿态并匹配相位，比较受光自发光标样的实际历史 HDR，三条路径从 17.4062 变为 34.8125。Unlit 基色属于独立生产合同，作为另外的几何与时域对照。 [相位与实际色码](../../../../build/d15-t07/native/stage-sequence.log)

两轮 16 相位后，Forward、Forward+、Deferred 的亮度时域 RMS 对仅当前重建的比值约 0.112、0.111、0.110。对几何条纹 128 子像素空间参考的 MSE 比约 0.108、0.126、0.124。记录同笔显示输出的码值波动。 [收敛与空间参考](../../../../build/d15-t07/native/stage-stability.log) · [冻结输入和容差](../../../../build/d15-t07/native/frozen-inputs.json)

### 计时的接受与终态

两路 View 的 index 均为 0，generation 分别为 1 和 2。回放按完整身份核对同票据的独立布局、景深和 Bloom 档位。主路出现建史、带前驱解析和有效旁路。旁路的三个分项均是零 Pass、零查询和零专属逻辑字节。采用 248 对真实原生查询占用制造压力后，发生 15 个分项容量缺样，采集开关前后正常颜色和时域前驱均继续推进。录制失败前缀只留下废弃记录。实际接受后注入一次 Win32 交换失败，原场景票据的整图区间与各 View 分项以原身份结算。关闭的分项终态时长为空，正常关闭的可用区间继续回收。CSV 校验逐项核对唯一终态和既有屏幕效果行。 [常规与失败前缀](../../../../build/d15-t07/native/stage-timers.log) · [原生查询压力](../../../../build/d15-t07/native/stage-query-pressure.log) · [交换失败](../../../../build/d15-t07/native/stage-swap-error.log) · [终态复算](../../../../build/d15-t07/native/timers-summary.json)

### 固定输入成本

Release 实测使用 Intel RaptorLake-S Mobile Graphics Controller、OpenGL 4.6.0 Build 32.0.101.6129、实际交换间隔 0、760×443 渲染及 1007×587 显示画布。三轮交错采样，每组 96 笔正常接受，共 768 笔。时域组每轮先暖机 16 笔，其余组暖机 6 笔。画质检查有独立 HDR/D32 和窗口读回。计时窗口使用正常产品图、实际编辑器 UI 和按需采集；观察读回及额外导出位于质量检查阶段。各列为毫秒中位数／p95。全部启用区间各有 96 笔有效样本。计数、等待、尺寸、档位、逻辑与实际存储和帧身份均可由日志复算。 [采样及画质门槛](../../../../build/d15-t07/native/stage-cost.log) · [分布与有效数](../../../../build/d15-t07/native/cost-summary.json) · [复算脚本](../../../../build/d15-t07/native/Analyze.py)

| 实际组合 | CPU 工作 | 帧槽等待 | 交换等待 | 整图 GPU | TAA GPU | DoF GPU | Bloom GPU |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Forward 组合 | 3.316 / 4.113 | 6.994 / 22.962 | 0.050 / 0.063 | 7.310 / 19.107 | 0.829 / 1.825 | 2.158 / 4.976 | 0.267 / 1.040 |
| Forward+ 组合 | 4.141 / 4.681 | 6.745 / 15.616 | 0.053 / 0.072 | 10.187 / 12.009 | 0.815 / 0.835 | 2.138 / 2.181 | 0.263 / 0.997 |
| Deferred 组合 | 4.264 / 4.860 | 6.226 / 16.886 | 0.053 / 0.076 | 10.409 / 11.686 | 0.817 / 1.387 | 2.136 / 2.245 | 0.263 / 0.958 |
| Forward 旁路 | 2.671 / 3.197 | 0.000 / 11.759 | 0.045 / 0.068 | 3.432 / 4.730 | — | — | — |
| Forward TAA | 2.805 / 3.555 | 0.000 / 11.026 | 0.045 / 0.056 | 4.300 / 5.542 | 0.807 / 1.377 | — | — |
| Forward DoF Physical | 2.930 / 3.511 | 0.000 / 15.193 | 0.048 / 0.060 | 5.798 / 6.727 | — | 2.161 / 2.204 | — |
| Forward Bloom Low | 2.871 / 3.762 | 0.000 / 8.029 | 0.046 / 0.070 | 3.682 / 4.744 | — | — | 0.239 / 0.251 |
| Forward Bloom High | 2.902 / 3.388 | 0.000 / 6.844 | 0.046 / 0.060 | 3.685 / 4.598 | — | — | 0.264 / 0.287 |


### 构建、复验与 A 交接

正式 Debug 与 Release 目标 Physara 构建通过。两次原生隐藏宿主启动均退出 0，实际参数和产品哈希随回执留存。16 个原生回放入口通过。开发探针以相同正式 Release 库和 Shader 包链接，后续只更新测光对照及计时检查的接受条件。各入口采用实际运行的可执行程序和结果哈希，成本复算沿用前批同输入、同产品的 768 笔样本。覆盖范围是记录的 Windows x64／Intel OpenGL 4.6／SDR sRGB 自动原生回放。 [Debug 构建](../../../../build/d15-t07/native/product-Debug.log) · [Release 构建](../../../../build/d15-t07/native/product-Release.log) · [产品启动](../../../../build/d15-t07/native/product-smoke.json) · [严格规格校验](../../../../build/d15-t07/native/openspec-validation.json) · [原生重放入口](../../../../build/d15-t07/native/Run.ps1) · [候选与结果清单](../../../../build/d15-t07/native/handoff.json)

A 建议 B 采用 X 档，GPT-6.2 Astra，xhigh。复核重点为两种前驱、整图和分项异步计时在共享票据上的归属，以及预算压力、换代和交换失败时的实际资源保活。实际审查配置待维护者调度后由 B 填写。 [本轮问题单](review-signed.md) · [档位映射](../../../../Docs/Developments/AgentModels.md#model-mapping)

<a id="a-correction-1"></a>
## A 第 1 轮整改自检

- CR-001、CR-002、CR-005。三路径在相位 1、2、3 比较运动、曝光和配对历史，实测窗口 RGB 以旧帧对照检出错帧。代表性 SSR 回放扩大了原有透明片的覆盖范围，依据实际 D32 投影对上透明前标记。有效未命中处的受光 HDR 与同栅格 SSR Off 对照一致，并区分 IBL Off 对照。Bloom 在同相位直接测量实际输入与输出的差值，经预曝光归一前后两笔均为 1.16797。 [时域](../../../../build/d15-t07/a-fix-1/stage-sequence.log) · [恢复](../../../../build/d15-t07/a-fix-1/stage-transitions.log) · [SSR](../../../../build/d15-t07/a-fix-1/stage-reflection.log) · [镜头](../../../../build/d15-t07/a-fix-1/stage-lens.log)
- CR-003、CR-004。最后一笔正常交换的票据 829 在释放应用持有者时仍未完成，由宿主原生排空完成。同票据整图为 closed，79 个分项区间分别结算为 3 个 ready、76 个 closed。真实 Shader 换代时旧票据 3747 持有旧 Bloom GL 程序，发布后旧 fence 仍未完成且程序仍有效。轮转帧槽后观察到同票据完成和旧程序删除，新的 Bloom 增益、TAA 重建、SSR 接续及坏候选拒绝也有实际读回。 [在途关闭](../../../../build/d15-t07/a-fix-1/stage-shutdown.log) · [换代](../../../../build/d15-t07/a-fix-1/stage-reload.log) · [查询复算](../../../../build/d15-t07/a-fix-1/timers-summary.json)
- CR-006 至 CR-008。八个成本组匹配实际档位和两套布局，分别核对独立 HDR 样点、相关效果和未饱和窗口 RGB。沿用身份一致的 768 笔原始成本样本，按同票据、同 View 复算完整查询。各组的 depth、ssr、history-copy 各有 96 笔，保留裁剪与缺样状态。运行说明和计时设计用完整票据 841 及部分采样票据 851 核对显示读点、DoF 与 Bloom 的专属上传及有效区间。 [画质门槛](../../../../build/d15-t07/a-fix-1/stage-cost-gates.log) · [成本复算](../../../../build/d15-t07/a-fix-1/cost-summary.json) · [计时范围](../../../../build/d15-t07/a-fix-1/timing-scope.json)

本轮重新构建开发探针并重放 11 项受影响的原生检查。正式 Debug／Release 产品、748 个 Shader 包、23 个 Release 链接库及原始样本的身份与首审记录匹配，沿用正式启动回执。运行范围为本机 Intel OpenGL 4.6 和 SDR sRGB。A 保留 B 注释和复核项，当前待 B 独立复核。 [输入与证据清单](../../../../build/d15-t07/a-fix-1/handoff.json) · [登记判据](../../../../build/d15-t07/a-fix-1/correction-inputs.json) · [运行入口](../../../../build/d15-t07/a-fix-1/Run.ps1) · [复核问题单](review-signed.md)

<a id="b-recheck-1"></a>
## B 第 1 轮独立复核签收

2026-12-06，B 签收 `v2.0@a1d4415` 的本轮候选。CR-001 至 CR-008 均由 B 复核关闭。四个第一方文件含注释的 SHA-256 与首审补注后的版本一致。A 建议 X 档，维护者指定了本次 B 会话，实际档位、模型和推理级别未提供。 [逐项结论与注释覆盖](review-signed.md#问题与整改) · [B 签收清单](../../../../build/d15-t07/b-recheck-1/signed-inputs.json)

B 复跑七个整改入口，并将 A 的几何命中和环境退路判据用于三条路径的 TAA 相位 0 → 1 运动帧，启用 Physical DoF 与 Bloom High。三路各自的有效命中可区分透明前标记和透明合成色，未命中处通过 SSR Off 及环境关闭的对照。关闭票据 816 在释放应用持有者时仍未完成，最终由宿主排空。换代票据 3862 的旧 GL 程序在发布后存活，原提交完成及帧槽轮转后删除。八个质量组的窗口样点能区分旧画面，768 笔同配置原始样本的全部已报告分布复算吻合。证据范围为本机 Intel OpenGL 4.6 / SDR sRGB，正式产品构建及启动沿用匹配回执。 [三路径补测输入](../../../../build/d15-t07/b-recheck-1/StageReflection.inc) · [在途关闭](../../../../build/d15-t07/b-recheck-1/stage-shutdown.log) · [换代退休](../../../../build/d15-t07/b-recheck-1/stage-reload.log) · [成本复算](../../../../build/d15-t07/b-recheck-1/CheckCost.py)

<a id="final-verification"></a>
## A 最终验证

2026-12-06，A 在运行前后核对 B 签收的 v2.0 基准 a1d44150bf938c2b63558f3423007f3e6585d366，暂存及工作树差异，14 个工作树输入及 925 个不同文件的指纹。签收范围包括 748 个 Shader 包、23 个 Release 链接库、两个会话的探针输入及原生回执。四个第一方实现文件及 B 补充的注释符合签收清单。B 已关闭 CR-001 至 CR-008。A 建议 B 按 X 档使用 GPT-6.2 Astra、xhigh，维护者指定独立会话，实际档位、模型和推理级别未登记。 [签收问题单原件](../../../../build/d15-t07/final-verify/signed-snapshot/CodeReview.md) · [B 签收清单](../../../../build/d15-t07/final-verify/signed-snapshot/signed-inputs.json) · [签收核对](../../../../build/d15-t07/final-verify/signed-match.json)

| 验收项 | 运行与结果 |
| --- | --- |
| 三路径连续帧、配对历史与实际显示 | 重放同相位运动、显露、+1 EV 及双 View 的静态重置、路径／AA 切换和两类恢复。三路事件相位为 1、2、3，配对 D32 最大差为 0，HDR 通过逐角色容差，实际窗口样点通过两码界并排除旧画面。重放 Deferred 的 TAA／Physical DoF／Bloom High 代表帧，SSR 命中读取匹配的透明前标记，未命中等于 SSR Off 对照且能区分关闭环境光。首轮九组合、固定细节收敛、SDR 色样及 UI 线性混合，沿用同身份读回。 [连续帧](../../../../build/d15-t07/final-verify/stage-sequence.log) · [恢复](../../../../build/d15-t07/final-verify/stage-transitions.log) · [SSR](../../../../build/d15-t07/final-verify/combined-ssr-2.log) · [九组合与颜色](../../../../build/d15-t07/native/stage-matrix.log) · [静态收敛](../../../../build/d15-t07/native/stage-stability.log) |
| 镜头与在途寿命 | 重放同档 HDR 和窗口门槛，核对近远失焦与焦面、Low／High 光晕足迹。签收版 Bloom 增量归一、resize 后旧图及配对深度、真实换代与旧程序删除沿用对应原生回执。最终关闭票据 882 在释放应用持有者时仍有 46,721,644 字节在途，宿主完成该票据，79 个分项及整图均按原身份结算为 closed。 [画质门槛](../../../../build/d15-t07/final-verify/stage-cost-gates.log) · [Bloom 归一](../../../../build/d15-t07/b-recheck-1/stage-lens.log) · [在途 resize](../../../../build/d15-t07/a-fix-1/stage-lifetime.log) · [Shader 换代](../../../../build/d15-t07/b-recheck-1/stage-reload.log) · [关闭回执](../../../../build/d15-t07/final-verify/stage-shutdown.log) |
| 接受统计与成本 | 重放同票据双 View 的建史、解析与旁路，原生查询配额压力、拒绝前缀和成功接受后的交换失败。末笔及迟到查询按原票据和完整 View 身份复算。八组重新通过同配置画质门槛，复用原始 768 笔成本样本。完整分项、缺样、单位、CPU／等待／整图和分项的 n、中位数及 p95，与签收分布一致。 [分项回放](../../../../build/d15-t07/final-verify/stage-timers.log) · [配额](../../../../build/d15-t07/final-verify/stage-query-pressure.log) · [交换失败](../../../../build/d15-t07/final-verify/stage-swap-error.log) · [终态](../../../../build/d15-t07/final-verify/timers-summary.json) · [成本复算](../../../../build/d15-t07/final-verify/cost-summary.json) |

共享 Renderer 后段按实际生产者交付历史和显示输入。计时只确认普通接受颜色对应的 View 与存活 Pass，保持整图范围、原生非阻塞轮询及完成后退休合同。两份增量的三条需求、七个场景均可由该实现和签收证据核对。 [HDR 生产与分项声明](../../../../Engine/Renderer/Paths/Forward.cpp) · [接受与交换](../../../../Runtime/Frame.cpp) · [查询归属](../../../../Runtime/ScreenTiming.cpp)

本轮实跑签收版 Debug、Release 各一次隐藏启动及 8 项原生回放，均退出 0。正式构建沿用匹配产品，性能沿用冻结样本。结论范围为 Windows x64、Intel RaptorLake-S Mobile Graphics Controller、OpenGL 4.6.0 Build 32.0.101.6129 与 SDR sRGB 的自动回放。 [实际命令及程序指纹](../../../../build/d15-t07/final-verify/run-receipts.json) · [验证汇总](../../../../build/d15-t07/final-verify/verification.json)

<a id="archive-closeout"></a>
## 规格同步与归档

- 以 OpenSpec 1.13.2 核对两份已签收增量。Display Post Processing 同步 1 条需求和 4 个场景，Render Frame Statistics 同步 2 条需求和 3 个场景。主规格原有需求全部保留。活动 Change 与 49 份主规格的严格校验均通过。 [显示主规格](../../../specs/display-post-processing/spec.md#requirement-preserve-a-comparable-physical-display-sequence-across-render-paths) · [统计主规格](../../../specs/render-frame-statistics/spec.md#requirement-attribute-temporal-and-lens-gpu-work-to-the-accepting-view-and-submission) · [同步记录](../../../../build/d15-t07/final-verify/spec-sync.json) · [Change 校验](../../../../build/d15-t07/final-verify/openspec-validate-change.json) · [主规格校验](../../../../build/d15-t07/final-verify/openspec-validate-specs.json)
- 2026-12-06 归档。B 的签收原件 SHA-256 为 77e79fb2a6d26eb0a322a6d9d6780141135e7ef37d78d14c5af5d15d5488d971，可读副本仅重定位 Markdown 链接。核对归档路径、签收内容及引用后，从模板重置当前问题单，并结算归档任务。 [签收问题单](review-signed.md) · [签收原件](../../../../build/d15-t07/final-verify/signed-snapshot/CodeReview.md) · [归档回执](../../../../build/d15-t07/final-verify/openspec-archive.log) · [重置前的归档核对](../../../../build/d15-t07/final-verify/archive-rewritten.json)
- D15-T07 的时域序列、镜头与显示、在途寿命与成本三项检查均结算，[D15 阶段出口](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d15-exit) 已通过。D16-T01 进入待规划，D16 的 A 开发档位建议为 M（GPT-6.2 Astra，high）。 [下一阶段入口及档位](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-development-tier)
