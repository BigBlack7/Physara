# Code Review

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查无需关注 build 目录内容，只审核 Spec 实际开发内容。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | 2026-12-11 · B 第二次复核通过。CR-001 至 CR-006 全部关闭，已签收，交 A 最终验证 |
| 模式 / 关联范围 | D16-T07 · 验证编辑全流程与关闭完整性。 [Change](proposal.md) · [工作包](../../../../Docs/History/Initial.md#d16-t07) |
| Agent-A / Agent-B 会话 | A 为 D16-T07 开发会话。B 为维护者调度的本次独立审查会话。 |
| B 签收版本 | `v2.0@9771a9d474bc`，暂存区为空。本轮候选包含 B 第一次复核的注释和 CR-006 对 OpenGL 退出收拢的修正，以及文档与 OpenSpec change。逐文件 SHA-256、产品、Shader 包、链接输入和回放证据见本轮清单。 [第二轮整改清单](../../../../build/d16-t07/a-correction-2/handoff.json) · [第一轮整改清单](../../../../build/d16-t07/a-correction-1/handoff.json) · [首审前清单](../../../../build/d16-t07/handoff.json) |
| A 建议的审查档位 | X（GPT-6.2 Astra，`xhigh`）。核对窗口关闭授权是否绑定实际保存和版本，确认后是否停止录制及发布，并联查帧票据、原生完成与 context 可用性对资源退出顺序的影响。实际配置由维护者确认。 [审查分级](../../../../Docs/Iteration/AgentModels.md#review-tier) |
| B 实际审查配置 | 实际档位、模型和推理级别待维护者确认。 |
| 审查覆盖 / 排除项 | 本轮复核 OpenGL 退出等待失败、成功收拢后排空原生删除、保留原始错误及清理中新失败的传播。CR-001 至 CR-005 保留 B 第一次复核结论。构建目录按登记的证据引用。D17 的设备矩阵、长时运行和运行包验收留在其对应工作包。 [设计](design.md#shutdown-order) |
| 检查入口、结果与限制 | A 已完成 Debug、Release 重建和正式启动、票据观察及产品退出回放。B 独立重编并运行三组原生删除检查，全部通过。环境为 Windows x64 与 Intel OpenGL 4.6 单机，等待和清理错误定点控制，WGL 不可用由实际原生绑定失败证实。 [第二轮复验](tasks.md#a-correction-2) · [回放命令](../../../../build/d16-t07/a-correction-2/Replay.ps1) |

## 问题与整改<a id="review-findings"></a>

**6 项全部关闭。** CR-001 至 CR-005 在第一次复核通过，[CR-006](#cr-006) 在第二次复核通过。下文保留各项发现时的位置和复现结果，最终版本及证据见[本轮验收与留存](#review-acceptance)。

### CR-001 [P1] 按下 Discard 后到达的新编辑被一并放弃

- **位置**　[EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp) 554–566、588–592、1281–1296， [DocumentPanel.cpp](../../../../Editor/Panels/DocumentPanel.cpp) 49–56、170–172、247–251， [Main.cpp](../../../../Runtime/Main.cpp) 222–256。
- **依据**　[窗口关闭授权](specs/runtime-lifecycle/spec.md#requirement-separate-event-decisions-from-idle-waiting) 和 [关闭意图设计](design.md#close-intent) 要求放弃只覆盖用户确认的文档及持久化版本。
- **问题**　待定提示只记 SceneId。用户在旧画面按下并释放按钮后，Runtime 先发布资产并推进 [模型实例化](../../../../Editor/Session/SceneImport.cpp)，才让 ImGui 消费释放事件。若同一 Scene 的版本在此期间递增，按钮直接复制新版本，随后会话用同一新版本复查并允许退出。用户没有看到新实例就丢掉了它。[面板回放](../../../../build/d16-t07/b-close-input/CloseProbe.log) 中按下时为 17，释放轮传入 18，实际得到 `close=1 version=18 discard=1 stale=0`。未改版本正常确认，换 Scene 正确失效。
- **整改与验证要求**　将确认交互绑定完整的 SceneDocumentVersion。版本变化时撤销旧按下的资格，保留会话并让用户重新确认。用同一 Scene 的延迟实例化跨过按下和释放，确认旧释放不退出、不写盘，新版本再次明确放弃才退出。保留换文档和未变化对照。
- [x] A 已整改并自检
- **A 修正与证据**　提示持有完整 `SceneDocumentVersion`。版本更新撤销旧确认控件的按下状态，保留路径草稿并显示重新确认提示，Session 在当轮编辑之后复查版本。同一 Scene 的实载模型让版本从 2 递增到 3，旧释放没有退出或写盘，重新按下并释放才获得关闭授权。相同版本接受原释放，替换 Scene 后拒绝。 [同一 Scene](../../../../build/d16-t07/a-correction-1/close-late-model.log) · [未变版本](../../../../build/d16-t07/a-correction-1/close-unchanged.log) · [替换 Scene](../../../../build/d16-t07/a-correction-1/close-replaced.log)
- [x] B 已复核通过
- **B 复核与证据**　核对面板持有的 Scene 身份、文档版本和主 View 版本，以及会话应用前的二次检查。[B 的 ImGui 回放](../../../../build/d16-t07/b-recheck-1/CloseProbe.log) 复现了旧输入序列，只有未变版本允许退出。首次刷新后再单独递增 View 版本，Discard 和 Save and Close 的旧释放都无效。A 的真实模型回放另确认重新点击可退出，文件原字节未变。

### CR-002 [P1] 退出时先等待其他作业，未提交的保存仍可覆盖场景文件

- **位置**　[Main.cpp](../../../../Runtime/Main.cpp) 173–187、256–272、496–501， [ScreenshotReadbacks.cpp](../../../../Runtime/ScreenshotReadbacks.cpp) 31–44， [EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp) 615–625， [SceneDocuments.cpp](../../../../Editor/Session/SceneDocuments.cpp) 602–615。
- **依据**　[退出顺序](design.md#shutdown-order) 和 [架构 11.5](../../../../Docs/Architecture/Lifetime.md#shutdown) 要求先停止发布，再取消和等待作业。已经取得文件提交资格的写入按实际结果收束。
- **问题**　普通 Save 尚在写临时文件时，窗口提示允许 Discard。退出决定生效后，RunEditor 先析构截图队列并等待 worker，RunProduct 随后销毁 Shader 重载器，会话还会先停用资产浏览器。直到这些等待结束，文档才调用 `commit->Cancel()`。若任一等待阻塞，保存线程仍能在这段时间通过 [ResourceCommit::Begin](../../../../Engine/Core/ResourceIO.cpp)（389、767–781）并重命名。此时取消已无法保留原文件。只在文档自身收到取消时检查提交资格，覆盖不到这个交错。
- **整改与验证要求**　将撤销尚未取得的文件发布资格与阻塞等待分开，在首个可能的 join 之前处理文档和截图。让普通保存停在 Begin 前，同时延迟另一作业退出。确认 Discard 后先释放保存线程，原文件应逐字节不变且临时文件清理。另保留已进入提交的对照，确保真实成功或失败得到收束。
- [x] A 已整改并自检
- **A 修正与证据**　Runtime 在退出边界停止文档发布，并在等待 worker 前撤销文档与截图的可取消写入。真实 `WM_CLOSE` 后选择 Discard，普通 Save 卡在 `ResourceCommit::Begin` 之前时，Shader worker 仍被阻塞，释放保存后原文件逐字节一致，临时文件已清理。已取得提交资格时，隔着同样的 Shader 等待仍完成真实替换。 [提交前](../../../../build/d16-t07/a-correction-1/close-before.log) · [提交后](../../../../build/d16-t07/a-correction-1/close-after.log) · [截图 worker](../../../../build/d16-t07/a-correction-1/gated-screenshot.log)
- [x] B 已复核通过
- **B 复核与证据**　核对 RunEditor 的退出守卫先于统计对象和截图队列析构，放弃分支在归还 token 前主动撤销写入。SceneDocuments::Stop 与截图的取消操作均可重复调用。复核 A 的提交前后门控和两份日志，Shader 尚未退出时分别得到原文件不变、已提交文件实际替换，均清理临时文件。复用 A 的磁盘验证。

### CR-003 [P1] 拾取或截图先观察到 fence 失败时，主循环仍能继续等待

- **位置**　[PickReadbacks.cpp](../../../../Runtime/PickReadbacks.cpp) 86–102， [ScreenshotReadbacks.cpp](../../../../Runtime/ScreenshotReadbacks.cpp) 578–597， [Main.cpp](../../../../Runtime/Main.cpp) 279–296、383–419， [Submission.cpp](../../../../RHI/OpenGL/Submission.cpp) 310–320、364–373。
- **依据**　[完成与退休](../../../../Docs/Architecture/Lifetime.md#retirement) 和 [运行时退出合同](specs/runtime-lifecycle/spec.md#requirement-exit-in-ownership-order-with-meaningful-results) 要求失去可靠完成证明时停止新渲染并受控退出。
- **问题**　帧槽与读回的 Event 都轮询同一提交队列。`GL_WAIT_FAILED` 使后端进入 Faulted 并置 m_WorkFailed， [Device.cpp](../../../../RHI/OpenGL/Device.cpp) 35–42 只报告 Error。读回方结束单个请求，Runtime 只检查 Fatal。暂停时仍推进 Shader，随后重开诊断，回收跳过已失败的队列，主循环可再次等待。若随即达到 poll limit，原故障还可能被当成正常退出。[原生回放](../../../../build/d16-t07/b-close-input/RetireProbe.log) mode 2 由拾取先观察失败，实测 `fatal=0`、`gc-clear=1`、`shutdown-error=0`，退出收拢执行一次 glFinish。
- **整改与验证要求**　让实际丢失完成证明的状态传到 Runtime，在继续准备、发布或等待前保留首错并退出 1。保留普通单请求失败的恢复能力。用已有在途复制在暂停轮次触发首次失败，检查无后续录制、等待或假完成，引用保留至合法收拢。对照正常 Pending 可继续轮询。
- [x] A 已整改并自检
- **A 修正与证据**　OpenGL 已进入停止状态的原生失败通过既有 Fatal 报告传给宿主，原生可用性继续按实际 health 状态判断。Runtime 在各读回之后检查终止信号，保留该请求的首错。窗口真实最小化后，截图 Event 首次 Pending，第二次定点失败后退出 1，无后续事件等待、录制和映射。原生 PBO 保活到一次退出专用收拢。Pending 对照可继续轮询并实际映射，拾取组件回放也观察到 Fatal。 [暂停故障](../../../../build/d16-t07/a-correction-1/native-screenshot-fail.log) · [Pending 对照](../../../../build/d16-t07/a-correction-1/native-screenshot-pending.log) · [拾取组件](../../../../build/d16-t07/a-correction-1/retire-component.log)
- [x] B 已复核通过
- **B 复核与证据**　核对错误码和无错误码的完成故障均会锁存 Fatal，读回循环保留当次首错，主循环在继续准备和等待前退出。[B 的原生回放](../../../../build/d16-t07/b-recheck-1/RetireProbe.log) mode 2–4 分别观察无错误码、0x502 和模拟 0x507，后续等待均为零，可用 context 各收拢一次，失效分支没有 glFinish。复用 A 的最小化截图失败和 Pending 对照。首次在退出等待中失败另见 CR-006。

### CR-004 [P2] 帧槽重新取得失败时，退出诊断丢失原生首错

- **位置**　[Presentation.cpp](../../../../Platform/Presentation.cpp) 90–101， [Frame.cpp](../../../../Runtime/Frame.cpp) 64–80， [Main.cpp](../../../../Runtime/Main.cpp) 229–235， [RhiDeviceHost.cpp](../../../../Platform/RhiDeviceHost.cpp) 88–94、161–163。
- **依据**　[固定槽复用](../../../specs/frame-slot-lifecycle/spec.md#requirement-reuse-a-fixed-number-of-slots-after-real-completion) 和 [查询首错](../../../specs/opengl-completion-queries/spec.md#requirement-validate-query-inputs-and-preserve-primary-failures) 要求保留首次失败的操作及原因。
- **问题**　槽的 PollEventQuery 失败后确实停止取得，但 HostError 只有 `Presentation completion observation failed`。Main 只打印该值。回调原文留在即将销毁的内存诊断环和当前捕获中，Shutdown 重新捕获后无法补回。[原生回放](../../../../build/d16-t07/b-close-input/RetireProbe.log) mode 1 同时读到上述宿主文本和独立的 `OpenGL.RunGarbageCollection.Poll` 首错。帧尾回收的修正没有覆盖此入口。
- **整改与验证要求**　为取得操作保留独立的首错来源，在返回或打印宿主失败时携带同次失败的原生操作与原因。将首次查询失败延后到同槽再次取得，核对产品退出 1、可观察诊断包含原始定位，且不会混入前一轮的可恢复错误。
- [x] A 已整改并自检
- **A 修正与证据**　槽取得为上笔 Event 轮询单独开始诊断捕获，把本次原始回调携带到 `HostError`。真实复制前缀已接受票据 1，第一次重新取得时退出 1，输出包含 `OpenGL.RunGarbageCollection.Poll` 与 `completion poll failed`。此前刻意触发的可恢复 `ResetEventQuery` 参数错误只出现在起测记录。 [首次槽复用](../../../../build/d16-t07/a-correction-1/native-acquire.log)
- [x] B 已复核通过
- **B 复核与证据**　在同一宿主先触发可恢复的 ResetEventQuery 参数错误，再令同槽重新取得时的观察失败。[B 的原生回放](../../../../build/d16-t07/b-recheck-1/RetireProbe.log) mode 1 的 HostError 保留 OpenGL.RunGarbageCollection.Poll 和 completion poll failed，未混入先前错误。A 的运行循环记录退出 1。

### CR-005 [P2] 整图计时结束失败时，通用错误占据首错位置

- **位置**　[Frame.cpp](../../../../Runtime/Frame.cpp) 905–945、2353–2362、3142–3146， [CommandListQueries.cpp](../../../../RHI/OpenGL/CommandListQueries.cpp) 104–117。
- **依据**　[产品帧失败归因](../../../specs/editor-frame-graph/spec.md#requirement-classify-frame-failures-with-owned-diagnostics) 要求首错携带已有的失败阶段和 RHI 操作定位，收尾错误只能作为附加原因。
- **问题**　图已成功执行而整图 EndTimerQuery 的时间戳写入失败时，后端报告 `EndTimerQuery.Timestamp` 并将包标为无效。FailTimer 只回收统计项，随后 `!errors.IsClear()` 写入 `Graphics execution reported an error`。关闭或提交再失败时，具体正文最多进入附加诊断。stop 仅在 primary 为空时取宿主首错，最终返回给 Main 的仍是通用文本。
- **整改与验证要求**　在整图结束点失败时保存相应阶段和回调正文，保留可能更早的图失败。只让本次整图结束时间戳失败，核对退出诊断能定位该操作、无成功时长或颜色发布，已发前缀按真实设备状态退出。
- [x] A 已整改并自检
- **A 修正与证据**　先保存图执行失败正文，再配对结束整图计时。图执行成功而结束查询失败时，保存 `Frame.TimerEnd` 和 `OpenGL.EndTimerQuery.Timestamp` 原因。首个整图终点的定点错误报告了 `0x502`，没有发布成功时长或场景色，已发工作按健康 context 的退出收拢处理。安全 UI、双图拒绝和已发前缀的后续恢复通过原生回放。 [整图终点](../../../../build/d16-t07/a-correction-1/native-timer-end.log) · [图失败回归](../../../../build/d16-t07/a-correction-1/graph.log)
- [x] B 已复核通过
- **B 复核与证据**　核对 ExecuteFrame 先保存图失败，再处理整图结束点。已有 Fatal 时跳过新时间戳，单独终点失败不会进入颜色发布。复核 A 的时间戳控制位置和原生日志，首条错误含 Frame.TimerEnd、OpenGL.EndTimerQuery.Timestamp 和 0x502，normalColor=0。另核对安全图、双图拒绝与失败前缀恢复记录。

<a id="cr-006"></a>
### CR-006 [P2] 首次在退出等待中遇到 fence 失败，收拢成功后仍跳过纹理删除

- **位置**　[Submission.cpp](../../../../RHI/OpenGL/Submission.cpp) 23–28、258–279、470–493、508–531 的 FailCompletion、WaitSync 和 DrainWork， [Device.cpp](../../../../RHI/OpenGL/Device.cpp) 341–370 的 Drain。
- **依据**　[运行时退出合同](specs/runtime-lifecycle/spec.md#requirement-exit-in-ownership-order-with-meaningful-results) 和 [架构 11.5](../../../../Docs/Architecture/Lifetime.md#shutdown) 要求可用 context 完成退出收拢后，在销毁 context 前排空原生删除队列。
- **问题**　进入 DrainWork 时尚无错误，设备先切到 Draining。首个阻塞等待返回 `GL_WAIT_FAILED` 后，FailCompletion 又把阶段改为 Faulted。即使随后 `glFinish` 成功且 context 仍可用，首个包退休后第 513 行仍按该 Faulted 值将 `nativeAvailable` 清为 false。后续 Drain 释放 CPU 节点，却跳过对应的原生删除。运行中已经失败再进入关闭时，阶段会先重设为 Draining，所以 CR-003 的回放不会触发这个分支。
- **B 复现**　[检查源码](../../../../build/d16-t07/b-recheck-1/DrainProbe.cpp) · [三组原生结果](../../../../build/d16-t07/b-recheck-1/DrainProbe.log)。隐藏窗口实际提交 R32_UINT 纹理到 staging 的复制，跟踪同一源纹理的创建、收拢后存活和删除。正常退出与运行中先失败的对照各删除一次。仅让退出时首次非零超时等待失败，mode 2 保留了 `OpenGL.WaitForCompletion` 错误，`glFinish=1 aliveAfterFinish=1 deletedSync=1 tex=2 deletes=0`。确认缺少显式删除，未据此推断 context 销毁后仍泄漏。
- **整改与验证要求**　区分已由退出收拢处理的等待故障与后续清理中新发生的错误。收拢成功且 context 可用时继续原生清理，保留原始失败及非零退出结果，不推进虚假完成。重放上述三组，故障组要求纹理保持到收拢后且只删除一次。复核已确认失效时仍不发 GL 调用。
- [x] A 已整改并自检
- **A 修正与证据**　`DrainWork` 在退出专用 `glFinish` 成功且 context 仍可用时进入 `Draining` 的删除阶段，保留失败锁存及首错。后续清理若再报故障，剩余原生对象由 context 销毁回收。重放 B 的原检查，退出等待故障组从 `deletes=0` 变为 `deletes=1`，纹理在 `glFinish` 返回时仍存活。追加观察确认原票据仍为 1，故障分支保持 `complete=0`，正常 fence 退休为 `complete=1`。产品回放保留 `OpenGL.WaitForCompletion` 并得到退出 1。后续清理错误与设备不可用两组均停止后续原生删除，实际 WGL 绑定失败组没有再调用受监测的 GL 入口。 [修正位置](../../../../RHI/OpenGL/Submission.cpp) · [修正前](../../../../build/d16-t07/a-correction-2/drain-before.log) · [B 原场景重放](../../../../build/d16-t07/a-correction-2/drain-b-three.log) · [实际票据与清理](../../../../build/d16-t07/a-correction-2/drain-cases.log) · [产品退出](../../../../build/d16-t07/a-correction-2/product-shutdown-first-wait.log) · [WGL 不可用](../../../../build/d16-t07/a-correction-2/product-unavailable.log)
- [x] B 已复核通过
- **B 复核与证据**　2026-12-11 核对 [DrainWork](../../../../RHI/OpenGL/Submission.cpp) 486–537。成功收拢后恢复 Draining，只允许继续清理，仍保留失败锁存和原票据。清理阶段再次失败时，设备阶段与 context 健康共同决定是否继续删除。用本轮 Release 库重编首轮 [DrainProbe](../../../../build/d16-t07/b-recheck-1/DrainProbe.cpp)，[三组独立回放](../../../../build/d16-t07/b-recheck-2/DrainProbe.log) 均只删除源纹理一次。退出等待首次失败时，纹理在 glFinish 返回后仍存活，随后删除，无提前释放，Shutdown 保留 OpenGL.WaitForCompletion。核对 A 的票据与产品回放，故障票据 1 未标为完成，产品退出 1。

## B 的注释覆盖

首审 9 个第一方文件，整改新增 7 个。核对全部 16 个文件的职责、使用前提、失败状态和直接消费者，保留已准确的说明。

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| [DocumentPanel.hpp](../../../../Editor/Panels/DocumentPanel.hpp) / [cpp](../../../../Editor/Panels/DocumentPanel.cpp)、[Workspace.hpp](../../../../Editor/Panels/Workspace.hpp) | 文件、导入和窗口提示共用展示状态 | 区分取消、放弃、空路径和实际保存请求 | 登记弹窗、识别文档替换、协调文件忙与快捷键 | 已说明换版撤销、草稿保留与重新确认 |
| [EditorSession.hpp](../../../../Editor/Session/EditorSession.hpp) / [cpp](../../../../Editor/Session/EditorSession.cpp) | 输入、文档、历史和视口的会话边界 | 区分立即退出、等待保存和 UI 返回的退出决定 | 封存后复查版本，替换后重取 Scene，保留既有拾取和视口资格说明 | 已核对提示和保存的交接、停止发布与等待分离 |
| [SceneDocuments.hpp](../../../../Editor/Session/SceneDocuments.hpp) / [cpp](../../../../Editor/Session/SceneDocuments.cpp) | 单文件操作、快照与跟进动作 | 准入、取消竞争、保存基线与实际磁盘结果 | 先移出跟进动作再释放操作，版本改变只终止跟进 | 已核对 Stop 和 Shutdown 的顺序 |
| [Main.cpp](../../../../Runtime/Main.cpp) | 输入决策、帧槽与退出编排 | 原生标记、无录制取得归还、Fatal 交接 | 三处正常退出边界、回收诊断与作业寿命 | 已说明守卫析构顺序和读回首错边界 |
| [Frame.cpp](../../../../Runtime/Frame.cpp) | 候选图、原列表执行与窗口交接 | 取得失败、已接受票据、首错与映射退出 | 保留 Open 前重建和失败前缀说明，补充交换前计时登记与停止路径 | 已核对图首错与计时配对 |
| [PickReadbacks.cpp](../../../../Runtime/PickReadbacks.cpp)、[ScreenshotReadbacks.hpp](../../../../Runtime/ScreenshotReadbacks.hpp) / [cpp](../../../../Runtime/ScreenshotReadbacks.cpp) | 读回、映射和编码交接 | 区分 Pending、请求失败、停止信号和文件提交 | 每次观察独立捕获，退出先撤销可取消写入再等待 | 已核对端点寿命和首错交接 |
| [Presentation.cpp](../../../../Platform/Presentation.cpp) | 窗口目标与单次取得 | 观察失败停止取得，Pending 保留原票据 | 在宿主重开诊断前复制本次首错 | 已核对 |
| [Backend.hpp](../../../../RHI/OpenGL/Backend.hpp)、[Device.cpp](../../../../RHI/OpenGL/Device.cpp)、[Submission.cpp](../../../../RHI/OpenGL/Submission.cpp) | 设备阶段、提交队列与原生删除 | 区分停止信号、完成证明与 context 健康 | 注明错误码、无错误码故障及阻塞等待的不同入口 | 已核对成功收拢、继续删除和清理新故障的阶段说明 |

## 本轮验收与留存<a id="review-acceptance"></a>

- **B 首审版本与结论**　基准 `9771a9d474bc3e57f2e90fb860af14777a6ca58d`。补注释前 13 个未暂存文件和 7 个新增 change 文件与 A 清单逐项匹配，暂存区为空。首审时 5 项均交 A 整改。
- **B 首审独立检查**　对照 Release 清单核对 24 个库。用交审的 DocumentPanel.cpp 与 ImGui 运行 [关闭输入检查](../../../../build/d16-t07/b-close-input/CloseProbe.cpp)。用 [读回检查](../../../../build/d16-t07/b-close-input/RetireProbe.cpp) 在 Intel OpenGL 隐藏窗口实际提交 R32_UINT 复制前缀，分别在同槽取得和拾取轮询时定点返回一次 GL_WAIT_FAILED。无注入对照无报错，两次失败各在关闭时调用一次 glFinish。以上为组件回放，未实测完整产品退出码，截图同类路径及 CR-002、005 为源码推导。
- **B 首审注释检查**　当前实现的职责、用法和流程可读。9 个文件补注释前后去掉独立注释行的内容逐文件一致，核对了预处理指令、续行与问题单链接。
- **证据范围**　A 的产品启动、编辑重开、原生故障和面板测量见 [本地记录](tasks.md#a-local-verification)。B 未重跑整套产品回放、性能配对或自然设备失效。临时检查放在本工作包目录，删除 build 后以本单记录的触发条件和判据复验。
- **B 第一次复核**　同一基准，暂存区为空。补注释前 20 个未暂存文件和 7 个未跟踪文件均匹配 [整改清单](../../../../build/d16-t07/a-correction-1/handoff.json)。Debug、Release 分别核对正式和回放程序、381 个 Shader 包、24 个库、8 个 Runtime 对象、4 项参考资产。9 个回放程序、10 项本轮检查输入、30 项复用输入、8 项样例和 54 项结果文件均匹配。
- **B 第一次复核实跑与限制**　用匹配的 Release 输入重新编译并运行 [ImGui 输入](../../../../build/d16-t07/b-recheck-1/CloseProbe.cpp)、[完成观察](../../../../build/d16-t07/b-recheck-1/RetireProbe.cpp) 和 [退出等待](../../../../build/d16-t07/b-recheck-1/DrainProbe.cpp) 检查。GL 失败返回值由定点控制，实际复制、提交、收拢与删除由 Intel OpenGL 执行。复用 A 的文件交错、整图计时、截图暂停及 [WGL 绑定失败](../../../../build/d16-t07/a-correction-1/exit-unavailable.log) 证据，未重跑完整产品矩阵或自然 GPU reset。
- **B 第一次复核结论**　CR-001 至 CR-005 通过，新增 CR-006 后交回 A。核对 16 个第一方文件，补注释前后去掉独立注释行的内容逐文件一致，预处理指令与续行未变。
- **B 第二次复核与签收**　2026-12-11，基准仍为 `v2.0@9771a9d474bc`，暂存区为空。签收前 27 个候选文件与[第二轮整改清单](../../../../build/d16-t07/a-correction-2/handoff.json) 逐项一致。与第一次复核交回的 16 个第一方文件相比，仅 Submission.cpp 的退出阶段恢复及清理后检查改变，另 15 个文件逐字节一致。签收的 Submission.cpp SHA-256 为 `358fa3ac36ab8b10a01a7a476b12569f16884b92b3813c8488349870444b98bd`。本次只更新问题单和 change 中 B 负责的验收记录。
- **证据与限制**　两配置各核对正式和回放程序、381 个 Shader 包、24 个库、8 个 Runtime 对象及 4 项参考资产。3 个检查程序、7 项本轮输入、5 项复用输入及 24 项结果文件均与清单一致。B 实跑正常关闭、运行中先失败和退出等待首次失败。复用 A 的[票据、清理新故障与模拟失效](../../../../build/d16-t07/a-correction-2/drain-cases.log)、[产品退出](../../../../build/d16-t07/a-correction-2/product-shutdown-first-wait.log)及 [WGL 绑定失败](../../../../build/d16-t07/a-correction-2/product-unavailable.log)证据。仅覆盖 Windows x64 和 Intel OpenGL 4.6 单机，等待故障为定点控制，未测自然 GPU reset。编辑和配对测量沿用第一轮结果。
- **B 验收结论**　CR-001 至 CR-006 全部关闭，无新增问题。代码正确性和注释可读性均通过。关闭阶段的现有注释与本次修正一致，保留原文。实际档位、模型与推理级别待维护者确认。
- **A 最终验证**　两轮本地复验已登记，A 最终验证尚未执行。 [第一轮](tasks.md#a-correction-1) · [第二轮](tasks.md#a-correction-2)
- 交回 A 在对应 change 的 tasks 留存档位建议、实际配置、结论和证据，完成最终 verify、规格同步与归档。归档成功后按模板重置本单。
