# Code Review

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查无需关注 build 目录内容，只审核 Spec 实际开发内容。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | 2026-12-10，B 第三次复核通过，CR-001 至 CR-008 全部关闭。签收本轮版本，待 A 最终验证、同步与归档。 |
| 模式 / 关联范围 | D16-T05 `complete-screenshots-and-async-readbacks`。[提案](proposal.md) · [设计](design.md) |
| Agent-A / Agent-B 会话 | A 开发会话已交审。B 由维护者单独调度，本次签收后交回 A。 |
| 首审版本 | `v2.0`，基准 `6b486e8b77cbf5507fb4a1d374dd91528fe6f370`，暂存区为空。B 注释前逐项核对 29 份工作区输入的 SHA-256，与 A 交接一致，含新增源码及 change。[交审清单](../../../../build/d16-t05/a-handoff/handoff.json) |
| A 整改版本 | 同一基准。整改回放重新链接已构建的 Release 对象与库，按需使用定点分配失败和写入门控变体。[整改清单](../../../../build/d16-t05/a-correction-1/handoff.json) · [本轮验证范围](tasks.md#a-corrections) |
| A 第二轮整改版本 | 同一基准。重新构建 Frame 与 Forward 的实际消费者，回放链接本轮 Release 对象和库。[整改清单](../../../../build/d16-t05/a-correction-2/handoff.json) · [验证范围](tasks.md#a-correction-2) |
| A 第三轮整改版本 | 同一基准。更新窗口截图的取源反馈，回放链接本轮 Release 产品对象和库。已取源的 CPU 作业使用本地写入门控复验。[整改清单](../../../../build/d16-t05/a-correction-3/handoff.json) · [验证范围](tasks.md#a-correction-3) |
| A 建议的审查档位 | X。风险在于三个真实生产者、复制所属票据、staging 寿命、取消与文件提交竞争。[审查分级](../../../../Docs/Iteration/AgentModels.md#review-tier) |
| B 实际审查配置 | X，GPT-6.2 Astra，`xhigh`，与 A 建议一致。 |
| 审查覆盖 / 排除项 | 从菜单和主 View 准备沿实际图版本查到正常提交、失败前缀、EventQuery、Map/Unmap、CPU 编码和无覆盖发布。交叉核对窗口呈现、拾取、帧计时和作业关闭的直接消费者。 |
| 首审检查入口与限制 | B 在同一 Intel OpenGL 4.6 设备上复现 CR-001 至 CR-003，回放链接 A 已核对的 Release 产品对象和库。其余三项以源码判定。正常三出口像素、宽 staging、慢 worker、退出和 Debug/Release 启停引用 [A 本地检查](tasks.md#a-local-evidence)。 |
| B 第一次复核 | 修改注释前，A 整改清单登记的 33 份工作区输入、5 个可执行文件、37 份链接输入、21 份回放输入、30 份生成接口、756 个 Shader 包及 39 份证据的 SHA-256 全部相符。B 独立复跑八项交审回放，另用同版 Release 对象和库交叉验证来源缺失及截图拒绝。 |
| B 第二次复核 | 复核前核对 A 第二轮清单，35 份工作区输入、3 个可执行文件、32 份链接输入、14 份回放输入、30 份生成接口、756 个 Shader 包、37 份证据与 4 份原始反例记录均匹配。独立复跑九项交接场景及阴影诊断，用本版 Release 对象与库重链上轮探针。[第二轮清单](../../../../build/d16-t05/a-correction-2/handoff.json) · [B 探针构建](../../../../build/d16-t05/b-recheck-2/Build.cmd) |
| B 第三次复核与签收 | `v2.0` 基准 `6b486e8b77cbf5507fb4a1d374dd91528fe6f370` 加第三轮整改工作区、B 的注释和本轮记录，暂存区为空。交审前后源码差异仅涉及两处注释。签收清单登记最终工作区、匹配产物、探针及证据。[B 签收清单](../../../../build/d16-t05/b-recheck-3/signed-inputs.json) |

## 问题与整改<a id="review-findings"></a>

### CR-001 [P1] 阴影诊断画面可以保存为 SceneHDR 和干净受光视口

- 位置：`Editor/Panels/Workspace.cpp` 的 `DrawScreenshots`，`Runtime/ScreenshotReadbacks.cpp` 的 `Advance` 和 `SelectSource`。对照 `Runtime/Frame.cpp` 的 `PlanOpaqueView` 与 `Engine/Renderer/Paths/Forward.cpp` 的 `PlanView`。
- 依据：两个主 View 动作只接受正常受光生产者。独立诊断仍可进入窗口合成。[帧图来源](specs/editor-frame-graph/spec.md#requirement-route-screenshot-copy-to-the-live-producer-of-the-requested-color)
- 问题：级联诊断生效时，`prepared.previewShadow` 选择诊断着色，`source.mode` 仍为 `PhysicalLighting`。菜单和 Runtime 仅检查模式。B 在级联数为 1 的已接受帧点击实际菜单，票据 25 的诊断合成色保存成带 scene-linear 标记的 EXR，票据 30 的诊断显示色保存成 ViewOutput PNG，两笔均报 Saved。[原生记录](../../../../build/d16-t05/b-review/native-shadow.log)
- 整改与验证要求：用本次候选实际执行的颜色角色判定主路截图资格，同时保留诊断请求未生效、实际仍生成普通受光颜色时的合法路径。复用该场景核对诊断帧两个主路动作的原因、复制次数和文件数，并确认 FrameOutput 能保存当前诊断 UI。
- [x] A 已整改并自检
- A 修正与证据：由当帧 `ForwardWorkingSource` 的实际模式、级数和局部灯身份判定资格。一级级联诊断下两个实际菜单动作均报告诊断原因，零主路复制、零新文件，FrameOutput 完成一次复制并保存。移除方向灯后保留级联诊断请求，实际回到普通受光色，两个动作均保存。 [原生回放](../../../../build/d16-t05/a-correction-1/native-shadow.log)
- [x] B 已复核通过
- B 复核与证据：通过。实际生产者带级联数或局部灯身份时只结束待取主路颜色的请求。级联诊断下两个菜单动作均报告诊断原因，零主路复制，窗口 PNG 保存成功。移除方向灯并保留诊断请求后，EXR 与视口 PNG 都能保存。已核对菜单提示与实际生产角色的区别。[B 诊断回放](../../../../build/d16-t05/b-recheck-1/native-shadow.log)

### CR-002 [P2] 主路来源已确定不可用时，截图请求仍占用队列

- 位置：`Runtime/ScreenshotReadbacks.cpp` 的 `Advance`、`Accept` 和 `Declare`，`Runtime/Frame.cpp` 的 `HasSceneOutput`，`Editor/Panels/Workspace.cpp` 的 `DrawScreenshots`。
- 依据：来源缺失时动作应给出原因。等待用于仍有合格生产者的请求。[截图入口](specs/editor-screenshot-capture/spec.md#requirement-request-a-specific-screenshot-source-from-the-editor)
- 问题：空文档选择 Physical Lighting、有有效布局但没有几何或天空时，帧图持续交付测试图。准入仍从 Scene、View 和布局构造有效目标。B 点击两个主路动作，正常票据从 7 推进到 11，两笔均停在 Queued，零图像复制、无拒绝原因。随后窗口截图正常保存。继续点击可占满三个槽。[原生记录](../../../../build/d16-t05/b-review/native-empty.log)
- 整改与验证要求：区分已确定只有测试图或占位的视口与暂时等待的真实场景。前者应及时给出明确结果并释放请求额度；帧槽暂忙的合格请求仍能继续或取消。用空文档菜单验证两个主路请求及后续窗口截图。
- [x] A 已整改并自检
- A 修正与证据：当前 View 准备已确认空场景或占位时，结束仍待取得主路来源的请求。实际测试图上两个菜单动作均报告缺少几何或天空，两个槽立即释放，随后合成窗口保存。正常回放继续覆盖无录制轮等待、取消及后继交付。 [空场景](../../../../build/d16-t05/a-correction-1/native-empty.log) · [正常回放](../../../../build/d16-t05/a-correction-1/native-normal.log)
- [x] B 已复核通过
- B 第一次复核与证据：**未通过。** 空场景测试图分支已修正，两个请求均归还槽位，窗口截图可保存。相同的来源缺失仍可发生在后续主路准备阶段。5120×2880、渲染比例 1.0 时，`Runtime/Frame.cpp` 的 `mainRequested` 已为真，随后 `PlanOpaqueView` 明确返回 `SceneAttachmentLimit`。此时绕过前面的 `RejectQueuedView`，进入 `viewportFallback`。冷启动只有占位和正常 UI，票据 3 → 16，ViewOutput #1 和 SceneHDR #2 均保持 Queued，无复制、无终态。已有旧图时票据 24 → 46 也仍未结算。[空场景通过](../../../../build/d16-t05/b-recheck-1/native-empty.log) · [冷启动占位](../../../../build/d16-t05/b-recheck-1/native-cold-limit.log) · [保留旧图](../../../../build/d16-t05/b-recheck-1/native-limit.log)
- 第一次退回要求：在实际主路准备确定硬拒绝时，给待取该来源的请求交付具体原因并归还额度。保留帧槽、Shader、环境等临时等待以及已经取得像素的请求。复验上述两条路径、可用来源恢复和原空场景用例。
- A 第二轮修正与证据：主路规划与收尾结束后根据实际原因结算，明确失败只结束仍待取源的主 View 请求，Shader、环境和驻留暂忙继续排队。5120×2880 的冷启动占位和旧图回退各复验两项菜单，均报告 Forward 附件字节预算、零复制。恢复尺寸后两项截图均保存。另观察冷启动 `ShaderPending` 保留 #1，原票据 23 的 EXR 在同布局 TAA 附件硬拒绝新请求后仍按原曝光和四处像素保存。 [冷启动](../../../../build/d16-t05/a-correction-2/native-cold-limit.log) · [旧图回退](../../../../build/d16-t05/a-correction-2/native-retained-limit.log) · [暂等与原复制](../../../../build/d16-t05/a-correction-2/native-pending.log) · [空场景回归](../../../../build/d16-t05/a-correction-2/native-empty.log)
- B 第二次复核与证据：**通过。** 5120×2880、比例 1.0 下，冷启动占位和保留旧色均以具体的 Forward 附件预算原因结束两笔主路请求，零截图复制。恢复后两种截图均能保存。重链上轮原始反例后，两组都已归还槽位。另验证 #1 跨过一次 ShaderPending 后在票据 16 取得复制，同布局 TAA 超限只拒绝 #2，原 EXR 按原曝光和四处标样交付。已核对环境及驻留暂忙分支。[冷启动恢复](../../../../build/d16-t05/b-recheck-2/native-correction-cold-limit.log) · [旧图恢复](../../../../build/d16-t05/b-recheck-2/native-correction-retained-limit.log) · [原复制对照](../../../../build/d16-t05/b-recheck-2/native-correction-pending.log) · [原冷启动反例](../../../../build/d16-t05/b-recheck-2/native-cold-cold-limit.log) · [原回退反例](../../../../build/d16-t05/b-recheck-2/native-boundary-limit.log)

### CR-003 [P2] 拾取引起的图池拒绝会提前终结可交付的窗口截图

- 位置：`Runtime/Frame.cpp` 的 `TryFrame` 在 `graphPool.Admit(plan)` 失败时优先 `dropScreenshot`，`RenderFrame` 的 `RebuildWithoutScreenshot` 分支立即调用 `Reject`。
- 依据：截图专属容量拒绝按请求报告，录制前重建时按实际候选重新匹配来源。设计将先撤去截图的试算用于识别额外读取消费引起的拒绝。[图准入](specs/editor-frame-graph/spec.md#requirement-admit-screenshot-work-separately-from-required-frame-work) · [候选设计](design.md#graph-sources)
- 问题：B 保持同一笔图池预留，同时请求拾取和 FrameOutput。第一次图池拒绝被登记为截图失败；去掉截图后，仍以完全相同的 11 个对象、14,017,892 字节拒绝拾取。去掉拾取后主路和 UI 成功提交票据 23。维持原预留再次申请窗口截图即保存成功。第一笔截图已丢失，其复制未进入录制。[原生记录](../../../../build/d16-t05/b-review/native-pool.log)
- 整改与验证要求：先确定拒绝是否由截图新增的工作造成。如果去掉截图仍遇到相同的基础图拒绝，保留原请求身份，使其可在合格候选或后续正常图完成。复验当前拾取压力对照，并保留 A 已有的截图专属 staging 拒绝用例。
- [x] A 已整改并自检
- A 修正与证据：同次取得先用无截图的同组消费者对照准入，通过后才将原拒绝归到截图。保留 B 的图池预留，拾取候选再次被拒绝，普通 View 和 UI 提交票据 24。原请求 #1 继续排队并在同一预留下保存，整个试验只有一次颜色复制。截图专属 staging 拒绝对照中，同帧普通图与拾取继续，额度归还后新截图保存。 [图池对照](../../../../build/d16-t05/a-correction-1/native-pool.log) · [staging 拒绝](../../../../build/d16-t05/a-correction-1/native-pressure.log)
- [x] B 已复核通过
- B 复核与证据：通过。无截图的同组候选仍遭拾取池拒绝，主路和 UI 在票据 24 交付。保留原预留后 #1 仅复制一次并保存。反向对照中截图 staging 单独被拒，正常图和拾取继续，释放额度后 #2 保存。已补充对照作用域和请求身份说明。无 Forward 数据的独立清理缺陷见 CR-007。[B 图池对照](../../../../build/d16-t05/b-recheck-1/native-pool.log) · [B staging 对照](../../../../build/d16-t05/b-recheck-1/native-pressure.log)

### CR-004 [P1] 合法大图遇到编码内存不足时，worker 可使整个应用退出

- 位置：`Runtime/ScreenshotEncoding.cpp` 的 `EncodeExr`、`EncodePng`，以及实际链接的 `ThirdParty/tinyexr/tinyexr.h` 和 `ThirdParty/stb/stb_image_write.h`。
- 依据：编码失败要归到该请求，普通输入与绘制应能继续，已有文件必须保留。[独立文件交付](specs/editor-screenshot-capture/spec.md#requirement-publish-only-a-completed-independently-owned-screenshot-file)
- 问题：两条运行路径都在 codec 返回后才检查指针与长度。固定版本 TinyEXR 在 9513 行分配完整输出缓冲，9516 行直接写入。stb 的默认压缩器在 `stbiw__sbgrowf` 扩容失败时只断言，`stbiw__sbpush` 仍继续写入。64 MiB 输入限额不能保证这些额外分配成功，`SaveScreenshot` 的 C++ 异常处理也接不到原生非法内存访问。此项依据调用链与固定依赖源码，B 未制造进程内存耗尽。
- 整改与验证要求：让所选编码路径的分配失败能返回可报告的错误并释放中间缓冲。分别在两个已定位的分配边界验证失败处理，确认请求进入 Failed、无新成品、后继小图仍能保存。
- [x] A 已整改并自检
- A 修正与证据：TinyEXR 检查并持有最终输出至组装成功。stb 的 PNG 压缩改用固定 miniz，最终输出分配失败时释放压缩数据。测试专用 codec 副本分别使 20,089 字节 EXR 最终缓冲和 319,352 字节 miniz 压缩状态的实际分配点返回空。两笔请求均 Failed，各自无成品，帧继续提交，同一 worker 后续 EXR、PNG 均保存。 [定点回放](../../../../build/d16-t05/a-correction-1/native-alloc.log) · [依赖适配](../../../../ThirdParty/README.md)
- [x] B 已复核通过
- B 复核与证据：通过。已核对 TinyEXR 缓冲成功后移交、PNG 的 miniz 错误返回、stb 释放压缩数据和两个目标的链接关系。B 复跑定点分配失败变体，20,089 字节 EXR 输出、319,352 字节 PNG 压缩状态各失败一次，均无成品，后续 EXR 和 PNG 均保存。[B 分配失败](../../../../build/d16-t05/b-recheck-1/native-alloc.log) · [产品编码路径](../../../../build/d16-t05/b-recheck-1/native-normal.log)

### CR-005 [P2] 最早请求暂时放不下时，后续能放下的小截图也无法调度

- 位置：`Runtime/ScreenshotReadbacks.cpp` 的 `Declare` 先按 ID 选单笔请求，在 362 行核算原始像素和端点额度，暂忙即返回。
- 依据：每图至多录制一次复制，按最早可用的合格请求调度。GPU 端点和 CPU 原始像素各有 96 MiB 额度。[请求调度](design.md#request-and-identity) · [读回预算](design.md#readback-lifecycle)
- 问题：例如前一张 5120 × 2880 的窗口 PNG 正在写盘，仍占用 56.25 MiB 原始 RGBA 额度。队中先来另一张同尺寸窗口图，再来一张 1024 × 768 的干净视口图。后者只需 3 MiB，来源和端点均可用时，仍会因为每帧只试较早的窗口图而一直等到第一笔写盘结束。此项按预算分支推导。
- 整改与验证要求：在最多三个槽内选择当帧确能准入的最早请求。暂忙项保留 ID 和排队资格，已发端点继续遵守退休边界。用一笔慢写、大请求和可容纳的小请求验证小图先取得复制票据，之后大图仍能完成。
- [x] A 已整改并自检
- A 修正与证据：按请求 ID 检查来源和两个额度，跳过当轮暂忙项。真实 5120×2880 窗口的 58,982,400 字节像素在 worker 写入门控期间继续占用预算。第二张同尺寸窗口图保持排队，18,615,000 字节的 SceneHDR 在票据 53 先录制复制。释放门控后原窗口请求按原 ID 完成，复制顺序为 #1、#3、#2。 [原生调度回放](../../../../build/d16-t05/a-correction-1/native-queue.log)
- [x] B 已复核通过
- B 复核与证据：通过。按 ID 排序只移动槽指针，原始像素或在途端点暂忙时继续检查下一项。B 复跑 5120×2880 门控，#1 占用 58,982,400 字节，票据 49 先复制 18,615,000 字节的 #3，#2 保持排队。三笔按原身份保存，复制顺序 #1、#3、#2。[B 大小请求调度](../../../../build/d16-t05/b-recheck-1/native-queue.log)

### CR-006 [P2] 新增的 Core 发布接口未落实单文件名合同

- 位置：`Engine/Core/ResourceIO.cpp` 的 `WriteNewLocalFile` 和 `IsFileComponent`，公开声明位于 `Engine/Core/ResourceIO.hpp`。
- 依据：公开入口承诺 `leaf` 只有一个文件名，程序在已固定的同目录中执行独占临时写入和无覆盖发布。[文件提交接口](../../../../Engine/Core/ResourceIO.hpp) · [文件发布设计](design.md#encode-and-publish)
- 问题：`IsFileComponent` 原用于逐个检查已拆分的路径组件，字符检查未包含目录分隔符。新入口却把整个 `leaf.native()` 传给它；带父路径的参数可以通过校验并被拼接为重命名目标。当前菜单通过 `destination.filename()` 调用，只传普通文件名。缺口在新增的公共 Core 接口。
- 整改与验证要求：入口先确认参数恰为单个普通文件名，再做组件字符校验；带父路径的值应在临时写入前返回 `InvalidPath`。保留已有单文件名保存、同名拒绝及文档替换行为。
- [x] A 已整改并自检
- A 修正与证据：公开入口在打开目录前拒绝带根或父路径的 `leaf`，沿用现有字符校验。正斜线、反斜线及 `./` 父段都返回 `InvalidPath`，提交门仍可取消。普通文件名保存、截图同名拒绝与场景文档替换均通过。 [文件检查](../../../../build/d16-t05/a-correction-1/native-normal.log)
- [x] B 已复核通过
- B 复核与证据：通过。入口在解析目录前拒绝有根或父路径的参数。B 复跑正反斜线与点父段检查，均返回 InvalidPath 且仍可取消。合法单名发布、同名文件保留、文档替换及临时文件清理均通过。[B 文件交付检查](../../../../build/d16-t05/b-recheck-1/native-normal.log)

### CR-007 [P1] 纯 UI 帧拒绝窗口截图时解引用空的 Forward 存储

- 位置：`Runtime/Frame.cpp` 的 `RenderFrame` 截图重建分支，`Engine/Renderer/Paths/Forward.cpp` 的 `ForwardFrame::AbandonGraphDeclaration`。
- 依据：截图专属硬拒绝应在 Open 前结束该请求，同一次取得的其余正常工作仍可提交。窗口截图允许只有普通 UI 的帧。[截图准入](specs/editor-frame-graph/spec.md#requirement-admit-screenshot-work-separately-from-required-frame-work)
- 问题：空文档首次运行，帧槽没有经过 View 或模型候选规划，`ForwardFrame::m_Data` 仍为空。截图被拒后，两个重建分支共用的清理无条件调用 `slot.forward.AbandonGraphDeclaration()`。该函数断言数据存在，随后访问 `m_Data->uploads`。正常 UI 随回放进程一起退出。
- B 原生证据：空文档、6144×3072 客户区，菜单请求 72 MiB 的 FrameOutput，超过单张 64 MiB 上限。无需额外内存压力，即在 Release 发生 `0xC0000005`，访问地址 `0x50`。另在 1000×640 测试图上保留 133,169,152 字节 staging，点击同一菜单也崩溃。两份链接映射均定位于 `ForwardFrame::AbandonGraphDeclaration+0x1b`。[单张超限](../../../../build/d16-t05/b-recheck-1/native-oversized.log) · [冷启动映射](../../../../build/d16-t05/b-recheck-1/Cold.map) · [空场景 staging 拒绝](../../../../build/d16-t05/b-recheck-1/native-empty-pressure.log) · [压力映射](../../../../build/d16-t05/b-recheck-1/Boundary.map)
- 整改与验证要求：让撤回逻辑能处理没有 Forward 声明的帧槽，并确保已有声明的合并上传仍正确解封。复验这两种拒绝，要求截图失败有明确原因、零复制且同次普通 UI 正常提交。恢复有效尺寸或归还额度后，下一次窗口截图应保存。保留 CR-003 的同帧拾取对照。
- [x] A 已整改并自检
- A 修正与证据：`ForwardFrame::AbandonGraphDeclaration` 在未建立存储时直接结束，已有声明仍清理合并载荷并解封。空文档 6144×3072 的 72 MiB 窗口图触发单图拒绝，1000×640 的测试图在原生 staging 预留触发端点拒绝。两例均零截图复制，当次正常 UI 均由票据 2 确认，恢复后 #2 窗口截图保存。已有 Forward 的同帧拾取和图池对照均通过。 [单图超限](../../../../build/d16-t05/a-correction-2/native-oversized.log) · [纯 UI staging 压力](../../../../build/d16-t05/a-correction-2/native-empty-pressure.log) · [同帧拾取](../../../../build/d16-t05/a-correction-2/native-pressure.log) · [图池对照](../../../../build/d16-t05/a-correction-2/native-pool.log)
- [x] B 已复核通过
- B 复核与证据：**通过。** `AbandonGraphDeclaration` 在空槽可直接结束，已声明的槽仍清理合并页并解封。B 重链两条原崩溃路径，均正常退出。72 MiB 窗口超限和测试图 staging 预留两种拒绝各有明确原因、零复制，当次普通 UI 均接受票据 2，恢复后 #2 均保存。带实际 Forward 声明的拾取及图池对照也通过。[原单图反例](../../../../build/d16-t05/b-recheck-2/native-cold-oversized.log) · [原压力反例](../../../../build/d16-t05/b-recheck-2/native-boundary-empty-pressure.log) · [尺寸恢复](../../../../build/d16-t05/b-recheck-2/native-correction-oversized.log) · [额度恢复](../../../../build/d16-t05/b-recheck-2/native-correction-empty-pressure.log) · [同帧拾取](../../../../build/d16-t05/b-recheck-2/native-correction-pressure.log) · [图池对照](../../../../build/d16-t05/b-recheck-2/native-correction-pool.log)

### CR-008 [P2] 主路硬拒绝后持续显示旧图时，窗口截图无来源反馈并占满队列

- 位置：`Runtime/Frame.cpp` 的 `RenderFrame`、`viewportFallback` 和 `TryFrame`，`Runtime/ScreenshotReadbacks.cpp` 的 `Advance`、`RejectQueuedView`，`Editor/Panels/Workspace.cpp` 的 `DrawScreenshots`。
- 依据：动作在来源不可用时必须给出原因。FrameOutput 只可读取当前正常图实际完成的 UI 合成。[截图入口](specs/editor-screenshot-capture/spec.md#requirement-request-a-specific-screenshot-source-from-the-editor) · [图内生产者](specs/editor-frame-graph/spec.md#requirement-route-screenshot-copy-to-the-live-producer-of-the-requested-color)
- 问题：已有受光画面时，将客户区调到 5120×2880、比例调到 1.0，主路持续报告 `SceneAttachmentLimit`。保留旧色使当前候选进入 `SafeUi`。此时窗口 ID 和尺寸仍有效，菜单可受理 FrameOutput，但 `TryFrame` 只在 Normal 模式选择截图，主路硬拒绝也只结束两种 View 请求。窗口动作看不到本次缺少合格 UI 来源的原因。
- B 原生证据：原输出代 5 保持不变，票据从 22 推进到 39，18 轮后 #1 仍为 Queued。再点两次，到票据 41 时三个槽均被占用，零结果、零复制、零文件。相同尺寸和附件超限条件下，冷启动占位走普通 UI，可一次复制并保存 5120×2880 PNG。[旧图回退](../../../../build/d16-t05/b-recheck-2/native-window-retained.log) · [普通 UI 对照](../../../../build/d16-t05/b-recheck-2/native-window-cold.log) · [对照探针](../../../../build/d16-t05/b-recheck-2/WindowProbe.cpp)
- 整改与验证要求：按本轮窗口实际合成资格区分持续硬拒绝和临时等待。已确定只能显示安全 UI 时，给新动作或仍待取源的窗口请求明确原因，归还相应容量。保留普通 UI 占位截图、临时等待、已有复制及编码作业的交付资格。复验上述对照、恢复后的新截图和三次连续操作，禁止将旧图回退票据用于交付。
- [x] A 已整改并自检
- A 修正与证据：按本次候选是否因明确硬拒绝转为安全 UI 结算仍待取源的 FrameOutput，报告实际原因并归还槽位。5120×2880 的旧图回退连续三次菜单动作均收到附件预算原因，零挂起、零复制、零文件。恢复后 #4 保存，同尺寸冷启动普通 UI 也保存。图池预留可释放时原请求跨安全 UI 等待并保存，空池上限本身放不下正常图时按硬拒绝结束。相同窗口尺寸下，后继 TAA 硬拒绝只结束排队请求。已在 CPU 编码和等待 GPU 完成的两笔截图均保留原身份并保存。 [三次菜单与恢复](../../../../build/d16-t05/a-correction-3/native-window-retained.log) · [普通 UI 占位](../../../../build/d16-t05/a-correction-3/native-window-cold.log) · [图池对照](../../../../build/d16-t05/a-correction-3/native-window-pool.log) · [在途复制和编码](../../../../build/d16-t05/a-correction-3/native-window-inflight.log)
- [x] B 已复核通过
- B 第三次复核与证据：**通过。** 重新编译原始探针后，额外推进 18 轮，#1 已收到结果，挂起与复制均为零。5120×2880 保留旧图时三次实际菜单动作分别返回安全 UI 和附件预算原因，票据从 23 到 26，三个槽均释放，零复制、零成品。恢复到 1000×640 后 #4 保存。同尺寸冷启动占位的普通 UI 独立完成一次窗口 PNG。[原反例](../../../../build/d16-t05/b-recheck-3/native-original-window-retained.log) · [连续操作与恢复](../../../../build/d16-t05/b-recheck-3/native-current-window-retained.log) · [普通 UI 对照](../../../../build/d16-t05/b-recheck-3/native-current-window-cold.log)
- 图池预留暂忙时，#1 保留到票据 28，释放预留后保存。空池硬上限拒绝 #2，未追加复制。另一组在 3600×2200 下确认，票据 30 的 CPU 作业和票据 40 的 GPU 读回均按原 ID 保存，TAA 超限只结束待取源的 #3。已核对菜单逐项展示失败原因、重建对照和排队阶段的注释。[图池归属](../../../../build/d16-t05/b-recheck-3/native-current-window-pool.log) · [在途与编码](../../../../build/d16-t05/b-recheck-3/native-current-window-inflight.log)

## B 的注释覆盖

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| Editor 的 `Workspace.{hpp,cpp}`、`EditorSession.{hpp,cpp}`、`ScreenshotTypes.hpp` | 菜单展示借用快照，会话交出值意图 | 补充空槽、按 ID 取消、快照借用和槽忙时的交付 | 在布局前取快照，领域编辑后按最终状态交给 Runtime | 已核对逐笔结果和忙反馈 |
| Renderer 的 `ViewPreparation.{hpp,cpp}` | 两张栅格共用投影布局计算 | 补充空矩形返回值和成功所证明的范围 | 核对固定比例留边和自适应渲染画布的既有注释 | 当前布局计算说明已核对 |
| Renderer 的 `Paths/Forward.{hpp,cpp}` | 帧槽按需拥有 Forward 声明及合并上传数据 | 已核对空槽允许撤回及旧图借用结束的前提 | 纯 UI 无存储时直接结束，已建槽只丢弃本次合并页并解封 | 已核对 |
| Runtime 的 `Main.cpp`、`Frame.{hpp,cpp}` | 输入轮推进结果，候选图选择生产者和录制复制 | 注明正常主路发布及窗口合成提交各自的接受条件 | 补充录制后设置 Event 的时机，以及无呈现槽时处理完成结果的顺序 | 已核对回退原因和普通 UI 占位资格 |
| Runtime 的 `ScreenshotReadbacks.{hpp,cpp}` | 宿主拥有三个槽、GPU 端点和 CPU 作业交接 | 补充候选与回调寿命、目标身份、紧密像素和整块 staging 的预算 | 说明端点复用、真实行跨度、查询重置及候选选择顺序 | 已核对两类目标的排队和在途隔离 |
| Runtime 的 `ScreenshotEncoding.{hpp,cpp}`，Core 的 `ResourceIO.{hpp,cpp}` | worker 独占像素与路径，通过共享提交门发布文件 | 补充提交资格与实际重命名结果的区别 | 说明 HALF 到 B/G/R FLOAT 平面、PNG 存储码与方向及无覆盖重命名 | 已核对错误回传及文件名限制 |
| Editor、Runtime、ThirdParty 的 `CMakeLists.txt` | Editor 提供值类型，Runtime 私有链接 codec | 已核对可见性及现有构建入口 | 核对共用 miniz 目标，补充 stb 解码与编码实现宏的归属 | 当前目标说明已核对 |

## 本轮验收与留存<a id="review-acceptance"></a>

- **代码正确性**　B 第三次复核确认 CR-008 通过，前七项结论继续有效，8/8 关闭。已完成本轮签收。签收后的行为或构建输入变更须复核相应影响。
- **注释可读性**　通过。补充图池对照后发生硬拒绝时的结算时机，以及 `RejectQueued` 仅处理指定目标排队项的合同。21 份第一方 C++、头文件和 CMake 输入的非注释内容及行序一致。将两处注释恢复为 A 交审文字后，两个文件的 SHA-256 均与原清单匹配。
- **第三次复核范围**　B 复核 A 第三轮清单全部哈希，涵盖 35 份工作区输入、4 个可执行文件、34 份链接输入、30 份生成接口、756 个 Shader 包、18 份回放输入、36 份证据和 2 份原反例记录。Windows x64、Release、Intel OpenGL 4.6（32.0.101.6129）下，8 项交接回放、2 项原始窗口对照、6 项关联回归和 3 项门控或定点分配检查共 19 项全部通过。普通回放中，非紧密行跨度为 5,328 字节，逻辑行 4,000 字节，票据 24 的复制到 25 提交时仍无早期映射，计时归属票据 33。环境、驻留和上传等待按源码核对。Debug/Release 产品构建与启停复用 A 记录。[三出口与计时](../../../../build/d16-t05/b-recheck-3/native-current-normal.log) · [原复制](../../../../build/d16-t05/b-recheck-3/native-current-pending.log) · [拾取对照](../../../../build/d16-t05/b-recheck-3/native-current-pool.log) · [调度](../../../../build/d16-t05/b-recheck-3/native-control-queue.log) · [关闭](../../../../build/d16-t05/b-recheck-3/native-control-worker.log) · [编码失败](../../../../build/d16-t05/b-recheck-3/native-control-alloc.log)
- **第二次复核范围**　Windows x64、Release、Intel OpenGL 4.6（32.0.101.6129）。九项交审回放、阴影诊断、四条上轮原始反例以及重链的大小图调度、worker 退出、定点分配失败共 17 项通过。另加的两组窗口对照中，普通 UI 通过，旧图回退失败。Debug 构建和启停引用 A 记录，环境及驻留等待按源码核对。[正常像素及文件](../../../../build/d16-t05/b-recheck-2/native-correction-normal.log) · [测试图](../../../../build/d16-t05/b-recheck-2/native-correction-empty.log) · [阴影诊断](../../../../build/d16-t05/b-recheck-2/native-correction-shadow.log) · [调度](../../../../build/d16-t05/b-recheck-2/native-gated-queue.log) · [退出](../../../../build/d16-t05/b-recheck-2/native-gated-worker.log) · [分配失败](../../../../build/d16-t05/b-recheck-2/native-fault-alloc.log)
- **第一次复核范围**　Windows x64、Release、Intel OpenGL 4.6（32.0.101.6129）。八项交审回放均退出 0，含非紧密行 5,328 / 4,000 字节、原票据 23 在 24 提交后才映射、独立计时、取消与关闭。B 复用 A 的 Debug/Release 构建和启停记录。[正常读回](../../../../build/d16-t05/b-recheck-1/native-normal.log) · [门控退出](../../../../build/d16-t05/b-recheck-1/native-worker.log)
- **第一次复核新增回放**　以 A 的 `Correction.rsp` 为基础，复用相同的产品对象、库和场景夹具。两个探针分别用 `build/d16-t05` 作首参数，第二参数为 `cold-limit`、`oversized` 或 `limit`、`empty-pressure`。日志保留各进程原始退出码。[冷启动探针](../../../../build/d16-t05/b-recheck-1/ColdProbe.cpp) · [旧图和压力探针](../../../../build/d16-t05/b-recheck-1/BoundaryProbe.cpp)
- **首审复现入口**　初版断言验证缺陷存在。[阴影诊断](../../../../build/d16-t05/b-review/ReviewProbe.cpp) · [空场景](../../../../build/d16-t05/b-review/EmptyProbe.cpp) · [图池预留](../../../../build/d16-t05/b-review/PoolProbe.cpp)
- **A 最终验证**　待 A 核对签收输入，执行最终 verify、同步及归档。本页保留至归档成功。
- **A 首轮整改交回记录**　六项均已本地复验。Debug、Release 构建和启停通过，八项回放在同一 Intel OpenGL 4.6 设备通过。待 B 对照整改源码、回放构建输入和受影响注释逐项复核。 [整改输入](../../../../build/d16-t05/a-correction-1/handoff.json) · [回放入口](../../../../build/d16-t05/a-correction-1/Replay.ps1)
- **A 第二轮整改交回记录**　CR-002、CR-007 的两组原生反例与恢复检查通过。九项 Release 回放使用本机 Intel OpenGL 4.6，代码和注释待 B 复核。 [整改输入](../../../../build/d16-t05/a-correction-2/handoff.json) · [回放入口](../../../../build/d16-t05/a-correction-2/Replay.ps1)
- **A 第三轮整改交回记录**　CR-008 的原始对照、三次菜单操作、恢复和交付资格均已复验。八项 Release 回放使用本机 Intel OpenGL 4.6。B 负责复核此次源码、产物与窗口反馈注释。 [整改输入](../../../../build/d16-t05/a-correction-3/handoff.json) · [回放入口](../../../../build/d16-t05/a-correction-3/Replay.ps1)
