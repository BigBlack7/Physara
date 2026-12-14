# Tasks

## 1. 截图入口与请求身份

- [x] 1.1 在 Workspace/EditorSession 接入三个明确的截图动作、按请求显示状态与取消。用一段编辑器交互核对正常主视口可选三个来源，隐藏或独立诊断时可从普通 UI 捕获窗口，来源缺失和满额均有反馈。核对截图过程中合格的编辑与选择可继续。记录产品菜单入口及默认目录。 [请求设计](design.md#request-and-identity) · [用户规格](specs/editor-screenshot-capture/spec.md) · [构建与操作说明](../../../../Docs/Build.md)
- [x] 1.2 绑定截图的文档、主 View 和布局，或窗口取得与像素配置。在受控时序下连续受理两个请求，处理其中的取消或来源失效。核对文档或像素布局变更会淘汰不再匹配的请求，正常同尺寸逐帧输出和曝光变化仍保留已捕获的原像素与元数据，关闭截图状态面板后已受理请求继续推进。 [请求来源](design.md#request-and-identity) · [取消规格](specs/editor-screenshot-capture/spec.md#requirement-preserve-request-identity-through-cancellation-and-target-changes)

## 2. 生产者、图依赖与准入

- [x] 2.1 接入 SceneHDR 合成色有效矩形、ViewOutput 全画布和 UI 合成帧的显式 CopySource/Readback Pass，保留窗口颜色的呈现交接。用同一非对称场景检查空闲场景，以及三个出口各自的实际存活 Pass、写后读次序、纹理版本和范围，核对主视口消失时不会借用旧颜色或离屏 View。查三种受光路径的直接消费者是否共享这些出口，存在路径专属行为时补其代表性检查。 [三种来源](design.md#graph-sources) · [图合同](specs/editor-frame-graph/spec.md)
- [x] 2.2 将截图端点和复制额外活性接到现有的有界准备、上传/图准入与 Open 前回退。用一次可恢复的截图专属准入拒绝证明正常 View、UI 和同时已准入的拾取仍提交，窗口合成仍按正常图交接，且可再次受理一次合法截图。核对无请求帧缺席截图 GPU 准备。 [准入设计](design.md#graph-sources) · [帧准入规格](specs/editor-frame-graph/spec.md#requirement-admit-screenshot-work-separately-from-required-frame-work)

## 3. 完成查询、行跨度与在途退休

- [x] 3.1 在 Runtime 轮转 EventQuery 和 Read staging。记录实际 Copy、Close 与非零接受票据、Set、后续 Poll 和 Map/Unmap，用一次可观测的原生 Pending 和后继正常提交验证原票据仍是唯一的结果来源。用同格式已退休的较宽 staging 承接较窄的真实复制，在至少两个不同行检查实际 pitch、逻辑行字节数和重新获得的像素，覆盖 `rowPitch > logicalRowBytes`。 [读回设计](design.md#readback-lifecycle) · [原生传输](../../../specs/opengl-immediate-transfer/spec.md)
- [x] 3.2 验证在途容量、取消与失败前缀。用延迟完成占满可用额度，确认新请求得到忙反馈，已受理请求等待调度，取消不提前借回已发端点，正常帧仍推进。使一次已发复制所在图只得到退休回执，核对缺少正常结果、后继图票据不会被借用、真实退休后能继续捕获。查询或 Map/Unmap 错误沿各自已有 RHI 错误边界收束，新增定向注入只用于尚无等价证据的改动。 [图完成合同](specs/editor-frame-graph/spec.md#requirement-consume-screenshot-pixels-only-after-their-own-accepted-copy-completes)
- [x] 3.3 复用整图/可选 Pass 计时的轮转与身份。检查一笔含真实截图复制的正常图，整图区间包含 Copy，编码和交换在区间外。用计时延迟或跳采证明原区间只读 available 值，同一截图仍能按 Event 交付，正常场景无等待。复用当前实现已覆盖的 Timer 原生容量和失败退休证据。 [计时增量](specs/render-frame-statistics/spec.md) · [原生查询](../../../specs/opengl-completion-queries/spec.md)

## 4. CPU 编码、文件交付与关闭

- [x] 4.1 接入已固定 TinyEXR 的内存编码，保存 scene-linear FLOAT RGB、Rec.709/D65 色度和来源曝光元数据。沿 2.1 的夹具比较两个实际生产曝光下的同一个超白标样，允许第一笔读回跨曝光延后。用独立期望对比解码 RGB、有效矩形范围与两个输入曝光，开启一个可辨别的下游效果来区分 SceneHDR 与显示输入。 [编码设计](design.md#encode-and-publish) · [EXR 规格](specs/editor-screenshot-capture/spec.md#requirement-export-the-main-scene-composite-as-scene-linear-exr)
- [x] 4.2 接入 stb PNG 内存编码及 sRGB 标记。用同一夹具核对干净视口的完整画布与留边、窗口客户区与实际 UI、两张文件的四角和内部中间色。以原生产版本的已知存储码及独立的一次 sRGB 编码预期判定，包含能发现二次编码的中间值，复用 3.1 的非紧密行取证。 [PNG 规格](specs/editor-screenshot-capture/spec.md#requirement-export-viewport-and-composed-window-png-in-display-encoding)
- [x] 4.3 作业仅接收已 Unmap 的独立拥有数据，使用通过提交裁决的无覆盖文件发布。用一次受控慢编码验证期间普通帧仍提交且状态可见，以提交资格两侧的取消以及一次真实写入拒绝核对终态、同目录临时文件清理、已存在文件保留及成功路径。编译产品实际使用的 codec 路径。 [文件发布设计](design.md#encode-and-publish) · [文件交付规格](specs/editor-screenshot-capture/spec.md#requirement-publish-only-a-completed-independently-owned-screenshot-file)
- [x] 4.4 在输入循环停止后撤销待处理截图、取消并 join CPU 作业，释放外部端点并沿宿主合同收拢设备。同一次真实关闭同时保留一笔 GPU 在途和一笔 CPU 作业，检查收拢顺序、文件提交资格对应的结果及无重复发布。异常退出用同一所有权路径，沿与当前输入相符的宿主合同证据核对。 [截图关闭设计](design.md#capture-shutdown) · [宿主关闭](../../../../Docs/Architecture/Lifetime.md#shutdown)

## 5. A 集成检查与交审

- [x] 5.1 构建实际受影响的 Windows x64 OpenGL 产品，运行既有启动检查和产品截图联测。复用以上夹具串联 3 个文件的解码、普通窗口交接、有界连续请求及同时发生的拾取或计时。把开发探针、临时工程、截图和脚本留在 `build/d16-t05/`，记录实际命令、配置、设备、源码/产物身份、运行与复用证据及未覆盖范围。已有匹配证据覆盖所有独立风险便停止。 [本地证据](#a-local-evidence) · [验证约定](../../../../.agents/skills/physara-verification/SKILL.md)
- [x] 5.2 A 本地通过后交独立 B。在本清单及当前问题单关联源、产物、资源、夹具与可复验结果，按分级记录建议档位和具体风险，覆盖实际源版本和色域、提交与 staging 寿命、取消/写盘裁决。交接时独立审查与签收项由其责任会话推进。 [问题单](review-signed.md) · [审查分级](../../../../Docs/Iteration/AgentModels.md#review-tier)

## 6. 独立审查、整改与复核

- [x] 6.1 B 核对 A 交接输入，独立检查三个真实生产者、GPU 可用性与行跨度、编码和文件发布边界及退出。补齐本轮第一方注释，在活页登记发现和可复核证据，并在清单登记实际调度配置。 [审查约定](../../../../AGENTS.md#review-loop) · [当前问题单](review-signed.md)
  - 2026-12-09 B 首审使用 X（GPT-6.2 Astra，`xhigh`）。已核对交审输入，CR-001 至 CR-006 待 A 整改。阴影诊断误导出、空场景请求占槽及拾取池压力误归因经独立 Release/OpenGL 回放确认，另外三项依据源码。逐项依据、检查边界及注释覆盖见[首审问题单](review-signed.md#review-findings)。
- [x] 6.2 A 按问题单完成整改和本地复验，逐项记录实际产物、证据及需 B 复核的风险。 [首轮整改证据](#a-corrections) · [第二轮整改证据](#a-correction-2) · [第三轮整改证据](#a-correction-3)
- [x] 6.3 B 在匹配整改产物上逐项复核行为和注释，记录通过的范围并签收同一最终输入。 [当前问题单](review-signed.md)
  - 2026-12-10 B 第一次复核沿用 X（GPT-6.2 Astra，`xhigh`）。整改清单哈希匹配，独立复跑八项 Release/OpenGL 回放通过，确认 CR-001、003、004、005、006。追加回放确认主路附件硬拒绝仍让请求排队，CR-002 保持开放。纯 UI 图撤回超预算截图时发生访问冲突，新增 CR-007。待 A 整改后继续复核。[问题单及复现条件](review-signed.md#review-findings) · [冷启动占位](../../../../build/d16-t05/b-recheck-1/native-cold-limit.log) · [空文档窗口截图](../../../../build/d16-t05/b-recheck-1/native-oversized.log)
  - 2026-12-10 B 第二次复核沿用 X（GPT-6.2 Astra，`xhigh`）。第二轮清单哈希匹配，九项交审场景、阴影诊断、四条原始反例和三个重链的回归场景通过。CR-002、007 复核通过，前七项已关闭。新增 CR-008，主路持续硬拒绝且安全 UI 显示旧图时，窗口截图无来源反馈，三次请求占满队列。普通 UI 占位同尺寸可保存。待 A 整改后复核。[当前问题单](review-signed.md#review-findings) · [旧图回退](../../../../build/d16-t05/b-recheck-2/native-window-retained.log) · [普通 UI 对照](../../../../build/d16-t05/b-recheck-2/native-window-cold.log)
  - 2026-12-10 B 第三次复核通过。签收 `v2.0` 基准 `6b486e8b77cbf5507fb4a1d374dd91528fe6f370` 加第三轮整改及 B 注释与记录。A 建议 X，B 实际 X（GPT-6.2 Astra，`xhigh`）。CR-008 关闭，CR-001 至 CR-007 继续通过。已核对注释、签收输入及 Release 原生回放。 [签收输入](../../../../build/d16-t05/b-recheck-3/signed-inputs.json) · [B 验收记录](review-signed.md#review-acceptance)
  - B 在 Intel OpenGL 4.6（32.0.101.6129）上完成 19 项回放。旧图硬回退时连续三次窗口请求均报告实际原因并释放槽位，恢复后 #4 保存。同尺寸普通 UI 占位可截图。暂时池预留保留请求，硬上限按原因结束，已获票据 30、40 的两笔图像继续保存。复用 A 的产品构建与启停记录，环境、驻留和上传等待按实现核对。 [原始反例](../../../../build/d16-t05/b-recheck-3/native-original-window-retained.log) · [连续操作与恢复](../../../../build/d16-t05/b-recheck-3/native-current-window-retained.log) · [普通 UI](../../../../build/d16-t05/b-recheck-3/native-current-window-cold.log) · [图池](../../../../build/d16-t05/b-recheck-3/native-current-window-pool.log) · [在途作业](../../../../build/d16-t05/b-recheck-3/native-current-window-inflight.log)

## 7. A 最终验证、同步与归档

- [x] 7.1 A 核对 B 签收版本与实际产品、源码、资源、夹具一致，在相符输入上完成归档前原生验证，确认三个出口、非紧密行、异步进展与退出的实际证据，注明复用以及设备覆盖边界。 [最终验证](#a-final-verify)
- [x] 7.2 同步三份规格增量并校验变更和主规格。保留签收问题单、实际审查配置和验收证据，归档后核对引用、更新开发计划当前入口并按模板复原活页。 [工作包](../../../../Docs/History/Initial.md#d16-t05) · [当前阶段](../../../../Docs/History/Initial.md#current-stage) · [问题单模板](../../../../Docs/CodeReview.md.tpl)

<a id="a-local-evidence"></a>
### A 本地验证与交审输入

- 2026-12-09 在 Windows x64 以 MSVC 17.14、Windows SDK 10.0.26100.0 构建 Debug/Release 产品。使用 `cmake --build build --config <配置> --target Physara --parallel 4` 及本机 SDK 属性。两个产品均用 `--hidden --poll-limit=32 --width=1000 --height=640` 启停，退出码均为 0。 [Debug 构建](../../../../build/d16-t05/Debug-build.log) · [Release 构建](../../../../build/d16-t05/Release-final-build.log) · [Debug 启停](../../../../build/d16-t05/Debug-smoke.log) · [Release 启停](../../../../build/d16-t05/Release-smoke.log)
- 正常回放链接 Release 产品对象与库，在 Intel RaptorLake-S Mobile、OpenGL 4.6（32.0.101.6129）通过三个实际菜单动作。两档曝光的四处非对称 HDR 标样保留场景线性超白，EXR 的尺寸、色度及原曝光匹配；第二笔 500 像素宽的 HDR 使用 5328 字节原生行跨度，文件只保存 4000 字节逻辑像素对应的每行数据。视口和窗口 PNG 全像素匹配各自原生参考，窗口已知 UI 中间色为 RGB 128、64、191。隐藏主视口仍能保存普通 UI 合成，文档替换、布局变更及在途取消分别交付过期或取消状态。 [原生回放](../../../../build/d16-t05/native-normal.log)
- 截图票据 24 等待时正常图接受票据 25，早期图像映射为零；12 次受控未就绪观察使用零超时。独立 Timer 在原图票据 35 上可用才读取，图内复制位于计时区间内。真实 staging 预算不足时，普通呈现与同帧拾取成功，预算归还后截图恢复。已发复制的失败前缀只用于退休。 [计时与前缀](../../../../build/d16-t05/native-normal.log) · [staging 压力](../../../../build/d16-t05/native-pressure.log)
- 普通回放用实际文件 API 验证提交前取消、已提交文件的迟到取消以及同名文件写入被拒时原文件及临时文件处理。另构建测试专用 worker 门控回放，只在 encoder 调用共享文件写入入口前停住 worker。门控期间正常图继续提交，退出时同时持有一笔 GPU 在途和一笔 CPU 作业，worker 收拢后才归还截图对象，设备继续收拢实际提交。 [文件校验](../../../../build/d16-t05/native-normal.log) · [worker 与退出](../../../../build/d16-t05/native-worker.log) · [重放入口](../../../../build/d16-t05/RunNative.ps1)
- 三条正常受光路径共享 `ForwardOutput` 的合成及显示出口。本轮完整像素回放为 Release 的 Physical Lighting/Forward，Debug 宿主启停单独验证。计时复用已有 D14 和 RHI 的容量与退休合同。本轮设备证据覆盖上述 Intel OpenGL 环境。A 建议独立审查档位 X（GPT-6.2 Astra，xhigh），重点核验原生复制所属图与票据、失效到文件提交的裁决和失败前缀退休。 [交审清单](../../../../build/d16-t05/a-handoff/handoff.json) · [当前问题单](review-signed.md)

<a id="a-corrections"></a>
### A 首轮整改验证

- CR-001、CR-002。生效的级联诊断及空场景测试图分别用实际菜单复验。每组主路动作各归还请求槽，零颜色复制，FrameOutput 仍保存。保留级联诊断请求并移除其光源后，实际恢复普通受光图并保存两种主路输出。 [阴影诊断](../../../../build/d16-t05/a-correction-1/native-shadow.log) · [空场景](../../../../build/d16-t05/a-correction-1/native-empty.log)
- CR-003。复用 B 的真实图池预留，去掉截图后仍因拾取的 11 个对象、14,017,892 字节拒绝准入。普通图提交后原截图 #1 在相同预留中完成。截图专用 staging 的独立压力对照继续保留普通 View、UI 和同帧拾取。 [图池对照](../../../../build/d16-t05/a-correction-1/native-pool.log) · [原生 staging 压力](../../../../build/d16-t05/a-correction-1/native-pressure.log)
- CR-004。保留固定的 TinyEXR EXR、stb PNG，使用配套 miniz 提供可报告的 PNG 压缩失败。定点分配回放使用产品 encoder 及只在两处分配点返回空的 codec 副本。EXR 输出缓冲和 PNG 压缩状态分别失败后，没有新成品，后续普通帧推进并保存一张 EXR 和一张 PNG。 [分配失败](../../../../build/d16-t05/a-correction-1/native-alloc.log) · [依赖来源与本地适配](../../../../ThirdParty/README.md)
- CR-005。用真实 5120×2880 窗口和测试写入门控，占住 58,982,400 字节原始额度。第二笔同尺寸窗口截图等待时，18,615,000 字节的 SceneHDR 先在票据 53 复制。门控释放后两张窗口截图和 SceneHDR 均按原身份发布。相同门控回放验证一笔 CPU 写入及一笔 GPU 在途时的退出。 [大小请求调度](../../../../build/d16-t05/a-correction-1/native-queue.log) · [worker 与宿主退出](../../../../build/d16-t05/a-correction-1/native-worker.log)
- CR-006。使用实际 Core 写入 API 验证父路径输入返回 `InvalidPath`，普通文件可以提交，同名拒绝保留旧截图，文档保存仍能替换已有文件。正常原生回放同时核对三个出图像素、首行方向、原生 5,328 字节与逻辑 4,000 字节行、原提交计时以及失败前缀和迟到结果。 [正常回放与文件检查](../../../../build/d16-t05/a-correction-1/native-normal.log)
- 2026-12-09。使用 MSVC 17.14 和 SDK 10.0.26100.0 构建实际 Debug、Release 产品，两种配置的原生启停退出码均为 0。八项 Release 回放使用本机 Intel RaptorLake-S Mobile OpenGL 4.6（32.0.101.6129），完整像素对照使用 Physical Lighting/Forward。定点分配和慢写报告分别来自两种本地探针变体。复验需核对 SHA-256 对应的源码、构建产物、重放链接输入、生成包和夹具。 [Debug 构建](../../../../build/d16-t05/a-correction-1/Debug-build.log) · [Release 构建](../../../../build/d16-t05/a-correction-1/Release-rebuild.log) · [输入清单](../../../../build/d16-t05/a-correction-1/handoff.json) · [当前问题单](review-signed.md)

<a id="a-correction-2"></a>
### A 第二轮整改验证

- CR-002。复用 B 的 5120×2880、比例 1.0 附件拒绝条件。冷启动占位与保留旧图各验证两项菜单请求及时 Failed，回报具体附件预算原因，槽归还且无截图复制，随后恢复尺寸并保存两项新截图。原空场景的两个动作仍拒绝，窗口截图保存。 [冷启动](../../../../build/d16-t05/a-correction-2/native-cold-limit.log) · [旧图回退](../../../../build/d16-t05/a-correction-2/native-retained-limit.log) · [空场景](../../../../build/d16-t05/a-correction-2/native-empty.log)
- CR-002 等待与原票据对照。无录制轮和一次原生 `ShaderPending` 帧均保留 #1，随后在票据 23 发出同一 SceneHDR 复制。相同布局开启 TAA 后的新 ViewOutput 请求因附件超额失败，延迟的原 EXR 仍保存并与四处场景线性标样和原曝光匹配。环境与驻留等待沿主路准备的现有状态核对。 [Shader 等待和原复制](../../../../build/d16-t05/a-correction-2/native-pending.log)
- CR-007。6144×3072 的 72 MiB 窗口图超过单图限额，1000×640 的空场景测试图另使用 133,169,152 字节原生 staging 预留触发端点拒绝。两个回放均在拒绝当次接受正常 UI，截图复制为零。缩回有效尺寸或释放预留后，真实窗口 PNG 保存。已有 Forward 声明的截图专属回退继续保留同帧拾取，图池拒绝对照仍交付原请求。 [单图超限](../../../../build/d16-t05/a-correction-2/native-oversized.log) · [纯 UI staging 压力](../../../../build/d16-t05/a-correction-2/native-empty-pressure.log) · [同帧拾取](../../../../build/d16-t05/a-correction-2/native-pressure.log) · [图池对照](../../../../build/d16-t05/a-correction-2/native-pool.log)
- 2026-12-10。MSVC 17.14 与 SDK 10.0.26100.0 构建实际 Debug、Release 产品，两个配置原生启停通过。九项本地回放重新链接本轮 Release 产品对象和库，在 Intel RaptorLake-S Mobile OpenGL 4.6（32.0.101.6129）通过。正常对照复验三个出口、真实行跨度、票据 26 的延迟读回与原区间计时。B 已复核的编码分配、大小请求调度及 worker 收拢沿用第一次复核证据。下一轮独立复核关注硬拒绝的主路归属、已接受复制及纯 UI 撤回。 [Debug 构建](../../../../build/d16-t05/a-correction-2/Debug-build.log) · [Release 构建](../../../../build/d16-t05/a-correction-2/Release-build.log) · [Debug 启停](../../../../build/d16-t05/a-correction-2/Debug-smoke.log) · [Release 启停](../../../../build/d16-t05/a-correction-2/Release-smoke.log) · [正常回放](../../../../build/d16-t05/a-correction-2/native-normal.log) · [输入清单](../../../../build/d16-t05/a-correction-2/handoff.json) · [问题单](review-signed.md)

<a id="a-correction-3"></a>
### A 第三轮整改验证

- CR-008。复用 B 的 5120×2880、比例 1.0 的真实窗口对照。旧色回退时三次 `FrameOutput` 菜单点击均报告 Forward 附件预算，三笔槽位归还，零复制、零成品，安全 UI 继续提交。恢复到 1000×640 后 #4 保存。相同硬拒绝条件下，冷启动普通 UI 占位保存一次 5120×2880 RGB PNG。 [旧色与恢复](../../../../build/d16-t05/a-correction-3/native-window-retained.log) · [普通 UI 占位](../../../../build/d16-t05/a-correction-3/native-window-cold.log)
- 图池对照使用真实资源池。已有预留暂时阻塞普通图时，#1 在安全 UI 期间保留身份并在释放后保存。放大视口使需要 36,355,716 字节的普通图超出 16 MiB 空池上限后，#2 报告实际图池原因，未追加复制。原拾取压力下的同取得对照继续保留截图身份。 [窗口图池对照](../../../../build/d16-t05/a-correction-3/native-window-pool.log) · [拾取图池对照](../../../../build/d16-t05/a-correction-3/native-pool.log)
- 在相同 3600×2200 窗口配置下先获得两笔普通图复制。写入门控延迟 #1 的发布，原生观察延迟 #2 的 GPU 完成。TAA 附件超限后仅 #3 的待取源请求 Failed，#1 和 #2 都按各自身份保存，回放总计只有原两次颜色复制。 [窗口在途与编码](../../../../build/d16-t05/a-correction-3/native-window-inflight.log)
- 2026-12-10。Debug 与 Release 产品构建及启停通过。八项 Release 回放使用本机 Intel RaptorLake-S Mobile OpenGL 4.6（32.0.101.6129），窗口在途用例使用本地写入门控。正常回放复验三个出图点、原票据与非紧密行，另外复验主路 Shader 等待和纯 UI staging 拒绝。其它等待类型按实际准备及图准入分支核对。 [Debug 构建](../../../../build/d16-t05/a-correction-3/Debug-rebuild.log) · [Release 构建](../../../../build/d16-t05/a-correction-3/Release-rebuild.log) · [Debug 启停](../../../../build/d16-t05/a-correction-3/Debug-smoke.log) · [Release 启停](../../../../build/d16-t05/a-correction-3/Release-smoke.log) · [正常回放](../../../../build/d16-t05/a-correction-3/native-normal.log) · [输入清单](../../../../build/d16-t05/a-correction-3/handoff.json) · [问题单](review-signed.md)

<a id="a-final-verify"></a>
### A 最终验证

2026-12-10，已核对 B 签收的 `v2.0` 基准 `6b486e8b77cbf5507fb4a1d374dd91528fe6f370` 和空暂存区。回放前后 991 项签收路径摘要均一致，包含 35 个工作区文件、7 个产品及探针、39 个链接输入、30 个生成接口、756 个 Shader 包和 31 个回放输入。CR-001 至 CR-008 以及注释由 B 签收，建议与实际审查档位均为 X，B 使用 GPT-6.2 Astra、`xhigh`。 [签收清单](../../../../build/d16-t05/b-recheck-3/signed-inputs.json) · [回放后身份核对](../../../../build/d16-t05/final-verify/signed-inputs-after-replay.log) · [签收问题单](review-signed.md#review-acceptance)

| 验证维度 | 结果 |
| --- | --- |
| 完整性 | 核对三份增量的 9 条需求和 21 个场景。签收和本轮原生验证完成时任务为 17/18，7.2 随后执行。 |
| 正确性 | 最终运行覆盖三种颜色出口、两档曝光、真实非紧密行、在途取消、后继提交和编码退出。B 已签收的 19 项原生证据补充覆盖图池、拾取、纯 UI 拒绝、调度及分配失败。 |
| 一致性 | Editor 会话保留类型化请求与状态，Runtime 按实际生产版本和已接受票据管理读回，Core 作业持有独立像素并沿原子提交裁决发布文件。现有图依赖、RHI 完成查询及宿主逆依赖退出符合架构和设计。 |

| 能力 | 实现与证据 |
| --- | --- |
| `editor-screenshot-capture` | 正常回放解码两档曝光的 EXR 四角、干净视口及含 UI 的 PNG，UI 中间色为 RGB 128、64、191。旧图安全 UI 连续三次报告附件预算，零挂起、零复制、零成品，随后恢复保存。已获票据 30、40 的两笔在后继硬拒绝后仍保存。关闭回放验证编码收拢和 GPU 退休。取消、原名文件保留与编码分配失败另有已签收对照。 [菜单与状态](../../../../Editor/Panels/Workspace.cpp) · [编码](../../../../Runtime/ScreenshotEncoding.cpp) · [正常回放](../../../../build/d16-t05/final-verify/native-normal.log) · [三次窗口操作](../../../../build/d16-t05/final-verify/native-window-retained.log) · [原在途票据](../../../../build/d16-t05/final-verify/native-window-inflight.log) · [退出](../../../../build/d16-t05/final-verify/native-worker.log) · [B 分配失败回放](../../../../build/d16-t05/b-recheck-3/native-control-alloc.log) |
| `editor-frame-graph` | 正常图从实际合成色、干净显示色和当前 UI 合成版本各自录制复制。票据 22 等待期间接受后续票据 23，早期 Map 为零。500 像素场景复制按 5,328 字节原生步进读取 4,000 字节逻辑行；失败前缀、显式取消及十二次零超时观察均走原退休路径。准入与容量复用 B 的图池、暂忙调度和空场景回放。 [图编排](../../../../Runtime/Frame.cpp) · [读回](../../../../Runtime/ScreenshotReadbacks.cpp) · [原始窗口反例复跑](../../../../build/d16-t05/final-verify/native-original-window-retained.log) · [B 窗口图池](../../../../build/d16-t05/b-recheck-3/native-current-window-pool.log) · [B 纯 UI 拒绝](../../../../build/d16-t05/b-recheck-3/native-current-empty-pressure.log) · [B 调度](../../../../build/d16-t05/b-recheck-3/native-control-queue.log) |
| `render-frame-statistics` | 真实复制位于整图区间内。计时回放只在原票据 31 可用时交付，截图按自身 Event 进展。计时池满、能力缺席和仅退休区间按现有统计与完成查询合同核对，CPU 编码和交换各按实际阶段计量。 [统计实现](../../../../Runtime/FrameStatistics.cpp) · [完成查询规格](../../../specs/opengl-completion-queries/spec.md) · [计时回放](../../../../build/d16-t05/final-verify/native-normal.log) |

复用与签收输入一致的 Debug、Release 产品构建记录，重新运行两配置 `--hidden --poll-limit=32 --width=1000 --height=640` 及五项 Release 原生回放，合计七项均退出 0。像素验证覆盖 Windows x64、Intel RaptorLake-S Mobile、OpenGL 4.6（32.0.101.6129）上的 Physical Lighting/Forward。三条受光路径共用出口按代码核对，环境、驻留和上传等待按实现核对。完成延迟、文件写入门控及定点分配来自已签收夹具。 [回放入口](../../../../build/d16-t05/final-verify/Replay.ps1) · [Debug 启停](../../../../build/d16-t05/final-verify/Debug-smoke.log) · [Release 启停](../../../../build/d16-t05/final-verify/Release-smoke.log)

<a id="archive-closeout"></a>
### 规格同步与归档

2026-12-10，新增 `editor-screenshot-capture` 主规格，合并 `editor-frame-graph` 和 `render-frame-statistics` 增量。共新增 8 条需求，修改 1 条需求，核对 21 个场景。OpenSpec 1.13.2 严格校验本 Change 与全部 51 份主规格通过。 [合并核对](../../../../build/d16-t05/final-verify/spec-sync-verify.json) · [主规格校验](../../../../build/d16-t05/final-verify/openspec-validate-specs.json) · [Change 校验](../../../../build/d16-t05/final-verify/openspec-validate-change.json)

B 签收问题单原件 SHA-256 为 `02d6f6fcdb0406c071f2490ca4197939307c3ddeeac2f13a7e7d77f0281bbbc0`。归档阅读副本按新位置调整相对链接，保留八项问题、复核结论和注释覆盖。OpenSpec 活动 Change 列表为空，开发计划进入待提案的 D16-T06。 [签收问题单](review-signed.md) · [签收原件](../../../../build/d16-t05/final-verify/review-signed-original.md) · [归档回执](../../../../build/d16-t05/final-verify/openspec-archive.json) · [活动列表](../../../../build/d16-t05/final-verify/post-archive-list.json) · [开发计划](../../../../Docs/History/Initial.md#current-stage)

核对归档和工作包链接后，`Docs/CodeReview.md` 已按模板逐字节复原，归档任务完成 18/18。 [归档链接核对](../../../../build/d16-t05/final-verify/archive-links-before-reset.log)
