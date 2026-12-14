# Design

## Context

提案基准为 `v2.0@a1d4415`。三条不透明路径已在 `ForwardFrame` 的公共后段进入透明、雾、TAA、DoF、Bloom 与显示链。`ForwardOutput` 区分当前合成对、各历史生产点和实际显示输入，`DisplayOutput` 区分调色、FXAA、缩放与终端输出。Runtime 以实际存活生产者、图导出和接受票据确认各 View。T06 已签收九种路径／AA 的静态输出。T07 以这些生产入口验证跨帧组合、窗口颜色与在途变化。 [提案](proposal.md) · [共享图](../../../../Engine/Renderer/Paths/Forward.cpp) · [显示出口](../../../../Engine/Renderer/PostProcess/DisplayOutput.hpp) · [帧编排](../../../../Runtime/Frame.cpp) · [T06 验收](../2026-12-06-complete-color-grading-and-display-output/tasks.md#final-verification)

`ScreenTiming` 已根据 Renderer 声明范围和图执行器实际进入的 Pass 分项采集，并按 `RenderedScene` 发布情况结算。现有范围到 SSR 及其独占历史复制为止。整图计时覆盖场景和 UI，CPU 阶段及 Present 等待已有各自口径。T07 的增量是为现有采集补足时域与镜头的可归属区间。 [分项入口](../../../../Runtime/ScreenTiming.cpp) · [整图统计](../../../../Runtime/FrameStatistics.cpp) · [D14 签收证据](../2026-12-03-verify-screen-space-effects-across-paths/tasks.md#final-verification)

## Goals / Non-Goals

**Goals**

- 从同一套产品帧序列建立可复算的画质、生产身份、生命周期与成本证据。选择能区分错误与正确行为的代表输入，局部精度沿用相应已签收的检查。
- Renderer 声明分项范围，Runtime 维护有界观测与原票据，编辑器沿现有可读统计和视口链消费。原生语义通过相同真实 Windows x64／OpenGL 4.6 宿主验证。

**Non-Goals**

- 新的渲染和输出 profile、动态对象速度链及多采样兼容化各属独立工作。文件截图、资产再导入和更完整的编辑工作流按 D16 计划交付。 [基线范围](../../../../Docs/History/Initial.md#dev-d15) · [D16](../../../../Docs/History/Initial.md#dev-d16)
- 交付使用产品 Runtime 和实际渲染图。自动化回放、原生读取和分析脚本是本地开发材料，限于 `build/d15-t07/`。性能结论限于实际同口径样本。 [验证边界](../../../../.agents/skills/physara-verification/SKILL.md) · [性能边界](../../../../Docs/Architecture/Lifetime.md#benchmark)

## Decisions

<a id="frozen-inputs"></a>
### 冻结一个可重放的组合场景

以 D14 组合标样、T03 时域细节和 T06 色样的既有第一方生成输入为起点。旧 `build/` 已清理时，可按归档中的输入定义重建具有同类判别力的标样。使用能实际命中 SSR 的透视 View、静态前后挡板、折射与 BLEND、稳定高频细节、已知视深的焦平面和离焦亮点，以及含灰阶、不同超白级和非对称饱和色的区域。保留一处已知灯和材质的受光见证、独立反射命中与环境退路，以及显示阶段的 UI 覆盖见证。压力序列另开不同相机或布局的离屏 View。 [D14 组合标样](../2026-12-03-verify-screen-space-effects-across-paths/design.md#quality) · [T03 验收](../2026-12-04-add-hdr-taa/tasks.md#final-verification) · [T06 色样](../2026-12-06-complete-color-grading-and-display-output/tasks.md#final-verification)

沿正常 Scene 编辑命令、View 请求、RenderGraph 和 Editor/RHI 宿主驱动回放。观测导出和读回复用既有开发入口，只注册验收所需角色。凡可能延长图资源寿命的额外读者，用同状态无观察导出的编译图／回执确认本来的活性和实际有效配置。活动阶段由真实接受事件推进，失败、暂停与等待步骤单独留痕。运行前冻结标样来源及许可、场景和脚本哈希、相机与事件序列、灯光与环境、有效画质、投影、两套实际画布与有效矩形、预曝光、比较区域及容差。保存源码和相关脏输入、正式产品和 Shader 包、探针的链接库与输入身份。散装生产阶段回放适合复用局部边界证据，跨帧结论需要同次回放的生产者与接受关系。 [架构验证](../../../../Docs/Architecture/Lifetime.md#tests) · [构建和运行](../../../../Docs/Build.md)

<a id="sequence"></a>
### 将路径等价与接受事务放在相同输入上验证

从各自相同初态运行 Forward、Forward+、Deferred。每条路径的 None、FXAA、TAA 都有匹配普通颜色见证，同一 AA、同一相位及匹配的建史或累积状态才作路径比较。三条路径共用一次脚本定义的 TAA 移动段，覆盖平移和旋转、同表面接续、显露、透明足迹、SSR 命中和退路、单独 +1 EV。用一条主／离屏的可区分事务序列补齐静态编辑、显式 camera cut、纯路径切换、同路径 AA 切换、暂停及相容和不相容恢复。切换状态由实际接受的配置确认，记录有合格前驱和仅建史各自的后继帧。逐路径重复所有失败顺序只在证据发现路径特有差异时需要。正交投影及极端深度精度的独立覆盖复用相应已签收输入。 [历史准入](../../../specs/view-preparation/spec.md#requirement-invalidate-view-history-from-the-accepted-plan-compatibility) · [TAA 采样](../../../specs/view-preparation/spec.md#requirement-admit-and-publish-a-per-view-taa-sample-and-history) · [SSR 生产](../../../specs/screen-space-reflections/spec.md)

逐事件标注两种前驱是否合格及原因，分别登记 View 和 Scene 代号、实际配置、生产相机及 cut／内容版本、实际布局、jitter 相位、曝光、Shader 代、颜色／深度图版本和原接受票据。以采样栅格成对读时域前 HDR、代表性 D32 及覆盖，并把稳定 TAA、透明前 SSR 和真正送入调色的 HDR 各按自己的栅格和生产点读取。在选择的曝光、运动、重置和恢复事件同时读 ViewOutput 与真实窗口末端。窗口未交换或一路无新正常颜色时记录原回执及实际呈现结果。 [显示输入源](../../../specs/display-post-processing/spec.md#requirement-preserve-the-matching-pre-display-hdr-comparison-source) · [呈现合同](../../../../Docs/Architecture/Output.md#present)

<a id="quality"></a>
### 先登记可区分错误的量化判据

| 见证 | 判据 |
| --- | --- |
| 三路径的生产和等价 | 对实际获接受的各阶段核对版本、覆盖分类、AA、生产矩形与票据。对预定共同表面比较解析 D32 及生产栅格内的代表样点。相同 D32 版本的传递和保留读回逐像素精确相等。连续受光区的匹配预展示 HDR 对照以 D11 的逐通道 `2^-12 + 0.01 × abs(Forward)` 为起点。阶段量化和输入误差传播可给出预先登记的界。预先划定的硬边、反射命中转换及留边分别对照几何覆盖、取样足迹和实际退路。报告比较像素数、最大差、越界位置及两栅格。 [三路径画质参考](../../../../Docs/Performance/PathComparisons.md#quality) |
| 时域收敛与显露 | 在固定细节区取两个 16 相位周期，用第二周期对照同批抖动输入的仅当前重建和独立空间超采样。时域亮度标准差 RMS 比 ≤0.8，空间 MSE 不增加。按 T03 的 2 FP16 ULP 门槛比较已知可靠回退、可表示的恒定色及区别一次曝光倍率的样点。干净同表面另设可辨历史贡献的正对照，并量化显示序列的像素波动。让前次透明污染区和当前遮挡区有可辨颜色，SSR 用非零置信度和有色命中标记区分环境；固定输入的 +1 EV 比较各自的生产域。 [T03 门槛](../2026-12-04-add-hdr-taa/design.md#temporal-risks) |
| DoF 与 Bloom | 同采样相位及固定上游先后旁路 DoF、Bloom，再观测二者有效时的生产关系。焦平面保持清晰，选定近、远层和接收面能区分物理失焦、前景覆盖与远层错误泄漏。已有独立薄透镜半径参考以 0.05 渲染像素为未限幅容差。Bloom 用均匀阈值内外、相位匹配的孤立超白及 +1 EV 对照，核对正光晕、有效层数、Low／High 足迹和曝光归一后的增量。在镜头开关对照中核对上游两种历史与实际灯集合。 [T04 镜头](../2026-12-06-add-physical-depth-of-field/tasks.md#final-verification) · [T05 亮度](../2026-12-06-add-hdr-bloom/tasks.md#final-verification) |
| 显示与窗口 | 从实际 HDR 样点用独立固定 SDR 参考计算黑、灰阶、高亮压缩及超色域的目标色。着重复用可区分色域映射与通道裁剪的色样。适用的 T06 界为逐通道 display-linear 误差 ≤0.02，原生 SRGBA8 终端码与匹配求值参考差 ≤2 码。选定稳定色样核对最终窗口码差，受光输入间允许的色差通过同一参考向显示阶段传播。已知 sRGB UI 顶点色、图标和覆盖率，以视口量化后解码的色为底，按直通 alpha 在线性域混合并编码到窗口。检查覆盖和未覆盖样点，实际窗口末端复制须观测真实 framebuffer 及其交换回执。分别使用实际调色、FXAA、缩放和 ViewOutput 版本核对非对称角向和留边，并用等布局一次验证直写。 [T06 色彩门槛](../2026-12-06-complete-color-grading-and-display-output/tasks.md#verification-scope) · [UI 合同](../../../specs/editor-ui-rendering/spec.md#requirement-composite-straight-alpha-ui-in-the-linear-display-domain) |

固定检测值及参考后再读取被测序列。整帧平均差容易稀释一处错误前驱或错误色域样点，因此用可定位的区域和具体数值判断。若参考无法区分相邻结果，改进标样并留存原比较。仅变更受影响的组。单项公式和全量 LUT 扫描已有签收依据。同身份及覆盖重合的结果可复用。 [验证规模](../../../../.agents/skills/physara-verification/SKILL.md)

<a id="lifetime"></a>
### 使用两路 View 分辨在途保持与新版本发布

1. 在不同栅格取得两路可区分的历史和镜头输出，持有仍可由正常消费者保留的旧版本。在有真实未完成票据时变更一路渲染比例和输出矩形。覆盖一处历史／镜头容量压力，使当轮确实执行旁路或拒绝。记录哪路实际接受、原因、池容量及在途／保留状态。解除压力后读取旧版和新版的标记像素及 D32，核对旧引用的有效期和恢复后的独立前驱。
2. 在同一序列触发一次已取得窗口且场景工作取消的真实边界，选用既有可恢复的图拒绝或失败前缀。检查取得状态、实际呈现结果和可用的完成票据。失败前缀用于退休。若旧场景仍缺新正常颜色，只有保留票据继续显示。验证恢复帧产生新接受回执，以及非受影响 View 的推进。采集启用时检查已经接受场景而窗口交换失败的原票据结算。
3. 在旧图仍可访问期间，用现有 Shader reload 流程施加一项仅影响镜头的兼容更新和一项有可辨解析生产差异的 TAA 专用更新。另用缺失活动绑定的候选证明真实拒绝。候选 Pending／Failed 期间可用旧代仍出图，工件以完整代发布。镜头更新接续两历史，TAA 生产更新令该角色重新建史，兼容的反射仍接续。持有的旧图、管线和附件由完成与引用退休。 [热重载规格](../../../specs/shader-generation-reload/spec.md)
4. 带有真实在途镜头／历史及尚待结算的计时关闭宿主。核对最后已接受图、实际完成、资源和查询的最终结算以及退出。观察用例可控制已有队列时序和请求额度。CPU 替身可复用作调度对照，完成与在途内容检查使用实际 OpenGL 证据。 [池与跨帧资源](../../../../Docs/Architecture/Frame.md#graph-resources) · [帧槽及历史](../../../../Docs/Architecture/Lifetime.md#history-commit) · [退出](../../../../Docs/Architecture/Lifetime.md#shutdown)

<a id="attribution"></a>
### 复用现有图分项区间和有界查询

在 `ForwardOutput` 中沿用现有 `PassRange` 表意，于共享后段声明 TAA、DoF 与 Bloom 的范围。`ScreenTiming` 按已编译的实际 `PassId`、图代、View 和范围归属，利用已有 `GraphExecutor` 诊断回调采时间戳。以实际生产和接受状态区别 TAA 建史及解析。DoF 的 1 次控制上传及 6 个渲染 Pass、Bloom 各层的独占控制上传及渲染 Pass 均在各自声明范围内。五层 Bloom 有 5 次上传及 10 个渲染 Pass。逻辑瞬态量沿存活资源的 first-use 口径，逻辑对象、历史保留引用与池的实际存储另有各自证据。分项累计要求同一 View 和票据下每个执行 Pass 都恰有一个 ready 查询。部分区间留作单 Pass 证据。 [共享出图](../../../../Engine/Renderer/Paths/Forward.hpp) · [执行回调](../../../../Engine/Renderer/RenderGraph/GraphExecutor.cpp) · [统计规格](specs/render-frame-statistics/spec.md)

复用启动参数 `--screen-timing` 和统计面板的采集入口，为新增范围交付可区分的 View／工作／Pass 记录。既有 `screen-*` 项的行布局和整图范围属于兼容约定。接受按 View 分别确认，即使同图共享票据也以带代号的 View 身份和原 Pass 区间结算。整图先登记，分项沿现有独立可选计时额度借用，关闭、池满或设备能力不足均按真实状态处理。先核对活跃组合对查询容量的实际需求，并通过原生开关对照确认观测不影响图准入、有效画质及历史发布。用已有分项路径清理部分成功的记录，终态随原票据结算。 [运行参数](../../../../Docs/Build.md#run-options) · [查询保活](../../../../RHI/OpenGL/CommandListOwnership.cpp) · [接收与交换顺序](../../../../Runtime/Frame.cpp)

<a id="sampling"></a>
### 用通过画质门槛的配置测量成本

在 Release 和同一真实 OpenGL 设备测三条路径的同档组合（TAA、Physical、Bloom High）。在 Forward 用五个对照组观察 TAA／镜头全旁路、仅 TAA、仅 DoF、仅 Bloom Low、仅 Bloom High。场景、相机、曝光、两套布局、UI、着色和其他屏幕效果固定，接受的 SSR 阶段、有效配置与建史状态必须符合分组。每组先通过对应的 HDR 和窗口画质见证。质量读回、额外观察导出、故障注入和冷启动置于计时窗口外。 [运行时测量](../../../../Docs/Architecture/Lifetime.md#benchmark) · [既有采样口径](../../../../Docs/Performance/PathComparisons.md#cost)

三个交错轮次，每轮在实际档位稳定后暖机至少 6 帧，TAA 至少暖机一个完整的 16 相位周期。每轮取 32 笔正常接受的候选采样帧，让两个周期都参与。记录设备、驱动、交换间隔、场景与包身份、热状态及采样范围。每组分列 CPU 工作阶段及合计、FrameSlot 获取等待、Present 等待、整图 GPU 和该 View 有效分项 GPU 的 n、median 和 p95，并附档位、层数、存活 Pass、两套栅格、ForwardExtension 占比、实际 Froxel 工作情况、逻辑字节和池／原生分配、Draw、绑定及上传。每笔分项仅用同票据内完整就绪的区间求和。整图和实际执行的分项各以 72 笔有效样本为起点，每个轮次至少 24 笔，低于此数只补有缺口的组。固定路径的少量质量对照提供各档的基线与增量。保留原始样本、缺样状态和复算方法。验收以实际画质、样本身份和可复算性为准。 [成本规格](specs/render-frame-statistics/spec.md#requirement-compare-temporal-and-lens-cost-at-verified-quality)

## Risks / Trade-offs

- 相位、旧 ViewOutput 或不同预曝光可能伪造时域误差 → 固定输入和事件边界，比较对应生产者及实际接受相位，同时使用正确前驱与仅当前帧的对照。
- 观测读者和计时容量可能改变图活性 → 以正常无额外读者的受影响图对照生产范围，检查可选查询额度下仍能交付。把采样开销计入所报告的 CPU 测量条件。
- 异步数据可能落在另一 View、档位或最后一个窗口状态上 → 按原图票据和 View 关联，有效区间的状态和缺口可复算，关闭及失败边界沿原生完成关系验证。
- 中间存储量化可能掩盖错误的 gamma 合成 → 使用对双重编码、gamma 域混合和错误图像来源均敏感的色样，同时读 ViewOutput、UI 合成和窗口末端。

## Migration Plan

沿用现有产品构建及采集入口，新增观测随采集开关启用。场景回放、原生读回和分析脚本按工作包保存在本地 `build/`，交接时提供冻结输入和可执行复现命令。独立 B 签收后用匹配的正式产品完成最终 verify，将确认的增量同步到主规格，归档并结算 D15 阶段出口。 [交付流程](../../../../AGENTS.md#review-loop) · [工作清单](tasks.md)
