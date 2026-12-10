# Tasks

## 1. 固定产品编辑回放

- [x] 1.1 冻结 `build/d16-t07/` 的 ForwardReference 副本、项目根、隔离的本机数据、事件序列和预先选定的判据。登记来源许可、资产、产品、匹配的链接库和 Shader 包身份，以及设备、驱动、尺寸和有效 View 配置。以实际产品能打开副本、接受正常受光色及回放能区分旧帧为起测条件。先核对 D05、D06、D15 与 D16 已有入口及证据，缺少匹配回放时补当前独立风险所需的最小用例。 [冻结与回放](design.md#editor-replay)
- [x] 1.2 执行正常工作区的打开、导航、材质及灯编辑、Gizmo 平移、撤销与重做、三路径切换和 Bloom、拾取、ViewOutput 截图、另存和关闭场景后重开。按输入及接受票据核对分步像素、所选实体、截图解码结果、磁盘字段及重开后重新生效的请求。判据须能排除占位、旧帧、同源覆盖串用和误把成功保存当成成功重开。记录已覆盖的帧及可重放序列。 [组合规格](specs/scene-document-persistence/spec.md) · [回放顺序](design.md#editor-replay)
- [x] 1.3 在副本上走一次兼容重导入及采用，以真实候选、在途时继续输入、采用前后的模型版本及画面核对发布。布置一笔未消费拾取与一笔尚未取得文件提交资格的旧主 View 截图，随代表性重开观察迟到结果无选择或文件发布资格，原 GPU 资源按真实退休。以能区分有效与失效的回执为止，图像源格式及其余字段沿用已覆盖的 T01、T04、T05 证据。 [资产与迟到结果](design.md#editor-replay)
- [x] 1.4 用当前会话的已接受画面和票据定位 Frame Statistics、Log、Render Graph 或 Resources 的状态及预算。将已签收的 T06 隐藏/显示成本证据与受影响输入核对。可复用时登记原设备、工作量和局限，相关行为变化或证据不匹配时只补这一组同画质配对，比较实际 CPU、GPU 和刷新/缺样计数。 [T06 签收测量](../2026-12-10-complete-editor-diagnostics-and-debug-panels/tasks.md#签收版本配对测量)

## 2. 处理原生关闭与未保存确认

- [x] 2.1 在真实产品关闭入口连接 Runtime、EditorSession 和工作区的版本化关闭意图。复验干净窗口可直接退出、未保存时取消后仍可编辑与重放、再次请求后放弃当前版本才退出。验证一个暂停或槽忙的待定轮次仍按原帧槽与有限等待协议推进，取消后没有原生 close 标记导致重复弹窗或持续拒绝呈现。核对放弃前后的场景文件字节和原生窗口寿命。 [关闭意图](design.md#close-intent) · [帧槽合同](specs/frame-slot-lifecycle/spec.md)
- [x] 2.2 将 Save and Close 绑定串行文件操作、捕获版本及实际提交结果。覆盖失败或取消、保存中又有编辑导致版本失配、匹配 Save/Save As 后完成关闭。核对文件和路径只在实际成功后确认，新版本保持未保存；成功关闭的文件在独立启动后能重开。观察获准退出后不再录制或等待下一轮，确认 poll limit 与 Fatal 沿原终止入口。同步更新运行说明中的窗口关闭语义。 [保存与退出合同](specs/runtime-lifecycle/spec.md#requirement-separate-event-decisions-from-idle-waiting) · [运行说明](../../../../Docs/Build.md)

## 3. 验证在途关闭与原生失败

- [x] 3.1 用受控时序证明资产加载或刷新、文档文件工作、Shader 重载、截图编码及实际 GPU 读回或计时在退出决定时尚在途。观测停止接单与发布先于取消及 join，检查写入取得提交资格前后各一例的真实文件结果，确认没有迟到发布和未退出 worker。确认物理包、原生资源和回调在合法时点释放，Host 可在同进程重建。收齐各 owner 的状态转换和实际释放证据即止。 [收拢顺序](design.md#shutdown-order)
- [x] 3.2 在匹配产品副本制造一次宿主创建后的必需 UI 初始化失败，核对有界首错、退出码 1、取得资源的逆序释放和同进程原生宿主重新创建。核对已有首次字体上传失败证据，输入变化或证据缺失时复跑该代表用例。 [初始化判据](design.md#failure-replay)
- [x] 3.3 在有接受旧色的真实帧中让主图执行前失败，再复验安全 UI 成功和安全图也拒绝。记录实际尝试、票据、公开状态、旧色及下一次正常接受。对已发命令的失败核对没有追加 fallback，合法前缀仅按实际票据保活。证实 token 只结算一次、取消帧未复制或交换无效色且后续正常关闭为 0 后停止。 [图失败判据](design.md#failure-replay)
- [x] 3.4 对已发原生工作各触发一次 fence 创建和完成查询失败，记录是否获得接受票据、引用保活、首错和实际 context 状态。核对可用 context 下 Fatal 进入关闭收拢，可靠 fence 按真实结果退休，丢失证明时沿退出专用收拢，无正常运行时全流等待或提前复用。以原生操作与引用释放有序、原错误仍可定位且退出 1 为验收。 [关闭合同](specs/runtime-lifecycle/spec.md#requirement-exit-in-ownership-order-with-meaningful-results)
- [x] 3.5 在一笔真实接受后的窗口交换失败中核对 View 和已登记查询仍按原票据结算。以一个待完成区间验证 `closed` 的空时长、唯一终态及现有首错和退出码。若当前接受与退休路径的输入符合既有签收证据，可据此复用这一个故障用例。 [D15 同类验收](../2026-12-06-verify-temporal-lens-and-display-pipeline/tasks.md#final-verification)
- [x] 3.6 在隔离原生回放复验 owning context 确实不能恢复或后端已确认不可用时的退出，记录可定位的原生事实、后续 GL 调用和等待已停止、CPU 所有者及窗口/context 释放，并验证退出 1。注入结果单列其覆盖范围。环境缺少实际不可用证据时留待验收并记录限制。按前述可用与不可用的不同原生行为分别核对，证据齐备即止。 [原生不可用判据](design.md#failure-replay)

## 4. A 集成与交审

- [x] 4.1 构建并启动受影响的正式 Debug、Release 产品，使用与本轮输入匹配的 Shader 包。汇总实际编辑回放和原生退出验收的命令、环境、已复用和未覆盖项，严格验证 OpenSpec 及链接。若本地执行发现合同缺口，在对应 owner 完成修正并复验独立回归，登记实际代码范围与证据。 [验证范围](../../../../.agents/skills/physara-verification/SKILL.md) · [构建说明](../../../../Docs/Build.md)
- [x] 4.2 A 在当前问题单登记基准 commit、实际暂存/未暂存及新增文件、产品和回放输入身份、实际结果和限制。按跨模块高风险点提出 B 的 X/Y/Z 建议与具体理由，重点说明文档修订、票据与实际完成和关闭顺序。交付 B 独立核对的入口，审查与复核状态由后续责任会话记录。 [当前问题单](review-signed.md) · [分级与调度](../../../../Docs/Developments/AgentModels.md#review-tier)

## 5. 独立审查、整改与复核

- [x] 5.1 B 对实际交接版本、规格、所有权、原生结果与证据独立审查，验证输入身份，补齐涉及的第一方文件职责、接口合同和实现注释。以稳定 CR 编号登记问题，或记录通过的覆盖和注释结论。 [审查闭环](../../../../.agents/skills/physara-review/SKILL.md)
- [x] 5.2 A 按 CR 修正实际问题，在各自告警、确认、提交或退出边界复验，登记改动及本地结果。无整改时按 B 结论登记适用性。 [当前问题单](review-signed.md)
- [x] 5.3 B 独立复核最终实际版本、各 CR 及受影响的注释，记录覆盖、限制与本轮的实际审查配置。完成最终签收后交回 A。 [独立复核](../../../../AGENTS.md#review-loop)

## 6. A 最终验证、同步及 D16 阶段收尾

- [x] 6.1 B 签收后，A 核对源码差异、生成与链接输入、场景和回放证据均与签收版本一致，完成实际 OpenSpec verify。复验受影响的原生编辑、关闭和恢复边界，登记匹配复用或实跑证据。按 D16 出口核对保存重开、异步失效、面板隐藏成本和统计预算，记录限制及最终结论。 [D16 出口](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t07)
- [x] 6.2 按核实的规格增量同步三份主规格，严格验证后归档。保留 B 建议档位、实际配置、签收问题单及验证证据，核对归档链接后从模板重置活动问题单。更新 D16-T07 和阶段出口状态，给出 D17 入口的 A 开发档位建议。 [阶段接续](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#dev-d17) · [开发档位](../../../../Docs/Developments/AgentModels.md#development-tier)

<a id="a-local-verification"></a>
## A 本地验证

使用 Windows x64、MSVC 19.44、SDK 10.0.26100.0、Intel RaptorLake-S Mobile Graphics Controller 和 OpenGL 4.6.0 驱动 32.0.101.6129。本轮从 `v2.0@9771a9d474bc` 在当前工作树构建受影响的 PhysaraEditor 与 Physara 目标。并行 CMake 构建在生成文件检查阶段未完成，随后用既有 Visual Studio 项目标依次构建 Debug 与 Release，沿用本工作包其余生产构建输入。两配置正式程序均以 `--hidden --poll-limit=12 --screen-timing` 退出 0。每配置核对 381 个匹配 Shader 包、24 个链接库及 4 份参考资产的原件和隔离副本。 [Debug 构建](../../../../build/d16-t07/final-Debug-build.log) · [Release 构建](../../../../build/d16-t07/final-Release-build.log) · [Debug 配置输入](../../../../build/d16-t07/inputs-Debug.json) · [Release 配置输入](../../../../build/d16-t07/inputs-Release.json) · [失败构建日志](../../../../build/d16-t07/product-Release.log)

| 边界 | 结果 |
| --- | --- |
| 编辑与保存 | ForwardReference 从工作区打开，轨道导航改变接受画面。同源接收面的一项基色色道改为 0.12，副实例仍继承。方向光 96 → 48 lux。正 X 操纵器提交后，撤销和重做分别重现前后两份原生颜色。依次确认 Forward、Forward+、Deferred 和实际 Bloom Low，从视口选中预期实体，解码 ViewOutput PNG 对应接受颜色。另存并重开核对稳定引用、变换、材质、灯、主 View 请求和重建的输出，原历史退役。 [完整回放](../../../../build/d16-t07/workflow-integrated.log) |
| 兼容重导入 | 在隔离副本仅将外部几何的一个顶点 X 从 −0.5 改为 −0.25，保留 glTF JSON 的原字节。`Refresh source` 后通过层级面板选择比较实体，票据 826 仍用旧指纹且颜色与起测帧逐字节相同。候选显示 GPU 就绪后，`Adopt candidate` 使同源双实例共同固定新指纹，票据 831 的同尺寸接受颜色发生变化。改变 JSON 的对照回放遇到源映射冲突。 [兼容刷新](../../../../build/d16-t07/reimport.log) · [不兼容对照](../../../../build/d16-t07/reimport-description-conflict.log) |
| 过期拾取和截图 | 在接受的旧文档提交留存待消费拾取及待完成 ViewOutput。关闭场景后拾取未改变新文档选择，截图 #2 为 `Stale` 且无成功路径。原始请求 #1 的 PNG 保留。 [同一回放](../../../../build/d16-t07/workflow-integrated.log) |
| 应用关闭 | 真窗口 `WM_CLOSE` 覆盖干净文档直接退出、未保存取消后继续、再次放弃及保存后退出。模拟延后查询观察时三个帧槽保持各自票据，界面可继续确认。无效 Save As 保持未命名文档，新修改阻止旧保存跟进关闭。匹配保存后在新原生会话恢复实际文件。 [取消与放弃](../../../../build/d16-t07/verified-exit-dirty-close.log) · [匹配保存](../../../../build/d16-t07/verified-exit-dirty-save.log) · [版本失配](../../../../build/d16-t07/close-document-current.log) |
| 在途工作 | 文件写入在取得提交资格之前取消，原字节保留。取得后继续真实重命名。真实资产、文档、Shader worker 的退出用 Windows 线程句柄确认，终止输入轮次无结果发布。单独留存同时存在编码 worker 与真实 GPU 截图待完成的关闭回放。 [提交前](../../../../build/d16-t07/workers-before.log) · [提交后](../../../../build/d16-t07/workers-after.log) · [截图](../../../../build/d16-t07/run-GatedCaptures.log) |
| 初始化与图失败 | 缺失 UI 包与实际原生字体上传的定点错误均保留首因，退出 1 且无交换。编图结果定点拒绝后，安全图仅一次提交并保留旧视口。双图拒绝无提交、复制或交换，随后恢复。真实已发前缀仅形成退休票据，后续正常场景接受。 [缺失包](../../../../build/d16-t07/verified-exit-startup.log) · [字体上传](../../../../build/d16-t07/verified-exit-font.log) · [图回放](../../../../build/d16-t07/run-Graph.log) |
| 退出收拢与首错 | 定点拒绝一次 fence 创建和一次完成查询，两例都保活原生颜色，退出时各完成一次全流收拢才删除。另在可用 context 的真实已接受提交后注入 Fatal，按有效 fence 完成且保留回调正文。接受票据 3 的交换失败后整图查询恰好一次 `closed`，时长留空。解除并撤销测试专属 context 后，原生 WGL 恢复返回无效句柄，宿主释放且受监测的后续 GL 调用为零。 [创建失败](../../../../build/d16-t07/verified-exit-fence-create.log) · [查询失败](../../../../build/d16-t07/verified-exit-fence-query.log) · [可用 context](../../../../build/d16-t07/verified-exit-fatal-live.log) · [交换失败](../../../../build/d16-t07/verified-exit-swap.log) · [不可用 context](../../../../build/d16-t07/verified-exit-unavailable.log) |

诊断面板配对使用固定 Forward 场景、无 AA 和相同 981×551 显示画布。隐藏与显示各预热 120 帧，实收 240 帧，票据分别为 147–386 和 510–749。普通颜色与 D32 逐字节一致，实际交换和 GPU 整图计时均无缺样。文本、日志和图明细刷新由 0/0/0 变为 180/60/60。记录的 CPU 中位数与 p95 分别为隐藏 2.454 / 3.585 ms、显示 2.131 / 2.608 ms，GPU 分别为 1.708 / 3.895 ms 和 1.935 / 3.969 ms。两组都保持可见性以外的质量输入，分场景与宿主等待字段见原始日志。 [配对采样](../../../../build/d16-t07/benchmark.log) · [复算](../../../../build/d16-t07/benchmark-summary.json)

故障回放采用开发目录中的编图、GL dispatch、文件提交和交换边界定点控制。WGL 不可用由真实绑定失败证实，关闭前设备有效的 Fatal、fence 与交换失败采用定点结果。交互回放使用正式控件、可控逻辑输入与真实原生绘制。其它设备、自然 GPU reset、D17 长时压力与可交付运行包留待其对应验收。 [回放入口](../../../../build/d16-t07/Replay.ps1)

A 已运行 `openspec validate verify-editor-workflow-and-shutdown --type change --strict`、文档链接检查和 `git diff --check`。审查覆盖产品改动及直接消费者，回放仅引用登记的构建输入与证据。兼容刷新和重开核对组合边界，其他输入格式、保存字段和读回出口沿用 T01、T02、T04、T05 已验收范围。 [交审版本与档位](review-signed.md) · [输入及证据清单](../../../../build/d16-t07/handoff.json)

<a id="a-correction-1"></a>
## A 首轮整改与复验

在 `v2.0@9771a9d474bc` 的未暂存工作树保留 B 注释并完成 CR-001 至 CR-005 的 A 整改。当前复核对象包括 Editor、Runtime、Platform 和 OpenGL。在生成的 Visual Studio 目标中重建 PhysaraRHIOpenGL、PhysaraPlatform、PhysaraEditor 与 Physara，Debug、Release 均成功。两配置正式程序使用匹配的 381 个 Shader 包，以 `--hidden --poll-limit=12 --screen-timing` 退出 0。 [问题及逐项证据](review-signed.md#问题与整改) · [整改版本](../../../../build/d16-t07/a-correction-1/handoff.json) · [正式启动结果](../../../../build/d16-t07/a-correction-1/results-Products.txt)

| CR | 本轮复验 |
| --- | --- |
| CR-001 | 在鼠标按下与释放之间让同一 Scene 的真实模型导入提交。旧释放被拒绝，新版本的再次选择有效，保存文件保持原字节。未变版本和替换文档作对照。 [版本回放](../../../../build/d16-t07/a-correction-1/close-late-model.log) |
| CR-002 | 真实窗口确认放弃时，原生文件写入在提交边界前后的两种交错均在 Shader worker 仍阻塞时收束。提交前保留原文件，提交后完成替换，两例均清理临时文件。 [未取得提交资格](../../../../build/d16-t07/a-correction-1/close-before.log) · [已取得提交资格](../../../../build/d16-t07/a-correction-1/close-after.log) |
| CR-003 | 真实最小化后有一笔截图复制待完成。首次 Pending 保留资格，第二次失败触发退出 1，无后续事件等待、映射或新提交，PBO 保活至退出专用收拢。正常 Pending 对照可完成映射，拾取组件检查也收到停止信号。 [截图故障](../../../../build/d16-t07/a-correction-1/native-screenshot-fail.log) · [Pending 对照](../../../../build/d16-t07/a-correction-1/native-screenshot-pending.log) · [拾取组件](../../../../build/d16-t07/a-correction-1/retire-component.log) |
| CR-004 | 持真实复制前缀重新取得槽时注入完成查询失败。产品报告该次原生首错并退出 1。 [槽取得](../../../../build/d16-t07/a-correction-1/native-acquire.log) |
| CR-005 | 首个整图区间的结束时间戳定点失败。产品保留操作及原生码，退出 1，无新场景色和成功时长。普通图失败恢复检查通过。 [整图计时](../../../../build/d16-t07/a-correction-1/native-timer-end.log) · [图失败回归](../../../../build/d16-t07/a-correction-1/graph.log) |

复跑编辑、兼容重导入、旧结果失效、版本化保存、真实关闭、原生失败和在途截图编码。另重测诊断面板各 240 个接受帧，981×551 普通颜色和 D32 一致，GPU 整图计时和交换均无缺样。样本仍来自 Windows x64 与 Intel OpenGL 4.6 单机，失败回放为定点控制，WGL 不可用由实际绑定失败观测。 [本轮回归结果](../../../../build/d16-t07/a-correction-1/results-Existing.txt) · [同画质配对](../../../../build/d16-t07/a-correction-1/benchmark-summary.json) · [回放入口](../../../../build/d16-t07/a-correction-1/Replay.ps1)

<a id="a-correction-2"></a>
## A 第二轮整改与复验

B 第一次复核通过 CR-001 至 CR-005。本轮修正 CR-006。退出等待首次丢失完成证明时，成功的 `glFinish` 允许在当前 context 上继续清理。原首错及失败返回保留，清理中发生的新错误会停止后续原生删除。 [CR-006](review-signed.md#cr-006) · [退出合同](design.md#shutdown-order)

用同一真实 R32_UINT 复制前缀重放 B 的三组检查。正常关闭按 fence 退休，运行中先发生完成故障时在退出收拢一次，两组均删除源纹理一次。首次在退出阻塞等待失败的用例，修正前的 `deletes=0` 变为 `deletes=1`，纹理在 `glFinish` 返回时仍存在。追加的实际观察值证明原票据保持 1，失败后没有标记成功完成。单独注入后续 VAO 清理错误与 `GL_CONTEXT_LOST`，确认保留等待首错且后续受监测的删除停止。 [修正前](../../../../build/d16-t07/a-correction-2/drain-before.log) · [B 三组重放](../../../../build/d16-t07/a-correction-2/drain-b-three.log) · [票据和清理新故障](../../../../build/d16-t07/a-correction-2/drain-cases.log)

重建 Debug 和 Release 的 OpenGL、Platform、Editor、Runtime 目标，正式程序均以 `--hidden --poll-limit=12 --screen-timing` 退出 0。产品关闭回放在正常运行返回 0 后触发一次退出等待故障，最终结果为 1，明确报告 `OpenGL.WaitForCompletion`，源纹理收拢后删除一次。实际撤销隔离 WGL context 后重绑失败，受监测的 GL 调用与全流等待均为零。运行环境为 Windows x64、Intel RaptorLake-S Mobile OpenGL 4.6 驱动 32.0.101.6129，等待和删除错误采用定点控制。编辑及同画质配对沿用首轮已登记证据，本轮集中复验退出边界。 [产品退出回放](../../../../build/d16-t07/a-correction-2/product-shutdown-first-wait.log) · [WGL 不可用回放](../../../../build/d16-t07/a-correction-2/product-unavailable.log) · [复验清单](../../../../build/d16-t07/a-correction-2/results.txt) · [回放命令](../../../../build/d16-t07/a-correction-2/Replay.ps1) · [版本及输入](../../../../build/d16-t07/a-correction-2/handoff.json)

<a id="b-review"></a>
## B 独立复核与签收

2026-12-11，B 签收 `v2.0@9771a9d474bc` 上[第二轮整改清单](../../../../build/d16-t07/a-correction-2/handoff.json)登记的实现。首轮复核关闭 CR-001 至 CR-005，第二轮关闭 CR-006。16 个第一方文件的实现与注释均通过。A 建议 X，实际档位、模型和推理级别待维护者确认。 [问题单及逐项证据](review-signed.md#本轮验收与留存)

B 使用匹配的 Release 库重编上轮检查程序。正常关闭、运行中轮询失败和退出等待首次失败三组均只删除源纹理一次。两组故障均在成功收拢后删除，退出等待故障保留原始原因。票据没有虚假完成、清理再次失败及 WGL 不可用的检查复用 A 第二轮证据。环境和故障控制范围同上，未测自然 GPU reset。 [B 独立回放](../../../../build/d16-t07/b-recheck-2/DrainProbe.log) · [A 第二轮复验](#a-correction-2)

<a id="a-final-verify"></a>
## A 最终验证

2026-12-11，基准为 `v2.0@9771a9d474bc3e57f2e90fb860af14777a6ca58d`，暂存区为空。核对 B 签收的 27 个候选文件，第二轮整改清单之后的变化仅为 B 的问题单与 tasks 签收记录。两配置的正式程序及各 381 个 Shader 包、24 个库、8 个 Runtime 对象和 4 项参考资产均与签收输入匹配。B 已关闭 CR-001 至 CR-006，签收代码正确性及注释可读性。A 建议 B 采用 X（GPT-6.2 Astra，`xhigh`），B 的实际档位、模型及推理级别仍待维护者确认。 [签收输入核验](../../../../build/d16-t07/final-verify/signed-intake.json) · [B 签收留存](review-signed.md#本轮验收与留存)

独立目录中复跑签收哈希对应的 Debug、Release 正式启动和 Release 退出回放。编辑、重导入及诊断回放使用签收的库与 Runtime 对象重新链接。17 项最终回放通过。编辑回放首轮在 20 秒内未取得受光接受结果，状态为 `ShaderPending`。相同可执行文件与输入在独立本机数据目录重跑后取得当前画面并完成后续操作。 [复跑清单](../../../../build/d16-t07/final-verify/results.txt) · [首次等待超时](../../../../build/d16-t07/final-verify/workflow-first-timeout.log) · [最终证据哈希](../../../../build/d16-t07/final-verify/a-final-evidence.json)

核对三份规格的 4 项需求和 20 个场景。关闭决定由 EditorSession 基于文档及 View 版本生成，Runtime 截断接单和新录制，呈现槽、完成证明及原生清理由 Host 与 RHI 的现有 owner 推进。原生检查及复用范围如下。

| 需求 | 实现与验收 |
| --- | --- |
| 场景编辑往返（3 个场景） | 从工作区打开参考场景，完成导航、实例材质和灯编辑、Gizmo 平移及撤销重做。按实际接受的三条渲染路径和 Bloom 核对输出，GPU 拾取命中 `receiver-copy`，PNG 解码与原接受颜色匹配。重开在票据 1297 重现保存画面、实体数据和主 View 请求。旧选择和历史退役，旧截图为 `Stale`，原参考文件字节一致。兼容候选就绪前保留旧固定版本，采用后双实例共同更新。 [编辑回放](../../../../build/d16-t07/final-verify/workflow.log) · [重导入回放](../../../../build/d16-t07/final-verify/reimport.log) |
| 输入决策与等待（5 个场景） | 复跑干净窗口关闭、三槽待定时取消后再次放弃、实际 Save and Close 和有界 poll。版本失配和保存提交前后的交错复用已核验的首轮证据。最小化期间的异步轮询和恢复尺寸分别由本工作包首轮原生回放及已签收的帧槽回放覆盖，按现行 `RunEditor` 及宿主取得顺序核对。 [运行循环](../../../../Runtime/Main.cpp) · [文档确认](../../../../Editor/Session/EditorSession.cpp) · [取消后关闭](../../../../build/d16-t07/final-verify/exit-dirty-close.log) · [保存后关闭](../../../../build/d16-t07/final-verify/exit-dirty-save.log) · [首轮整改](#a-correction-1) · [暂停及恢复](../2026-11-11-establish-frame-slots-and-viewport-output/tasks.md#final-verification) |
| 退出所有权与结果（9 个场景） | 重放部分初始化、fence 创建和观察失败、健康 context 上 Fatal、退出等待首次失败、接受后交换失败及真实 WGL 重绑失败。退出等待故障保留票据事实，`glFinish` 后显式删除一次并返回 1。交换失败终态仍归票据 3，唯一 `closed` 行无时长。已处理图失败、准备期 Fatal 和并行 worker 的提交边界复用先前验收，核对停止发布在等待 worker 前，原生收拢依据设备健康。 [退出回放](../../../../build/d16-t07/final-verify/exit-shutdown-first-wait.log) · [票据与清理](../../../../build/d16-t07/final-verify/drain-cases.log) · [交换失败](../../../../build/d16-t07/final-verify/exit-swap.log) · [WGL 失效](../../../../build/d16-t07/final-verify/exit-unavailable.log) · [图失败回放](../../../../build/d16-t07/a-correction-1/graph.log) · [准备期 Fatal](../2026-11-15-handle-frame-graph-failures/tasks.md#final-verification) |
| 帧槽暂停及退出（3 个场景） | `AcquireFrame` 只考虑有界槽，宿主观察实际完成后才复用。未保存确认期间观察到 6 次 Pending，取消后继续呈现。签收版仍能在最后提交未完成时按可靠 fence 或退出专用收拢结束。恢复后的新像素范围复用既有签收证据。 [帧槽取得](../../../../Runtime/Frame.cpp) · [原生观察](../../../../Platform/Presentation.cpp) · [在途取消](../../../../build/d16-t07/final-verify/exit-dirty-close.log) · [原生退出观察](../../../../build/d16-t07/final-verify/drain-cases.log) · [恢复尺寸](../2026-11-11-establish-frame-slots-and-viewport-output/tasks.md#final-verification) |

签收版同画质对照保持 Forward、无 AA 和 981×551 显示画布。隐藏与显示四个诊断面板各取 240 个接受帧，票据为 151–390 和 514–753。普通颜色与 D32 逐字节一致，实际交换和整图 GPU 计时均无缺样。文本、日志与图明细刷新由 0/0/0 变为 180/60/60。下表为本次中位数 / p95，单位 ms。 [配对测量及复算](../../../../build/d16-t07/final-verify/benchmark-summary.json)

| 指标 | 隐藏 | 显示 |
| --- | --- | --- |
| 记录的 CPU 帧时间 | 1.732 / 2.163 | 2.033 / 2.665 |
| 整图 GPU 时间 | 1.705 / 1.718 | 1.925 / 1.946 |
| 窗口交换 | 0.048 / 0.067 | 0.048 / 0.057 |

D16 出口的编辑保存重开、异步资格失效、面板隐藏成本与统计预算均有对应证据。最终复跑范围为 Windows x64、Intel RaptorLake-S Mobile、OpenGL 4.6 驱动 32.0.101.6129。等待、时间戳及清理故障为定点控制，WGL 无法重新绑定为实际原生结果。其它设备、自然 GPU reset、长时压力与可重建运行包属于后续对应验收范围。 [D16 出口](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t07)

<a id="archive-closeout"></a>
## 规格同步与归档

2026-12-11，`scene-document-persistence` 新增 1 项需求，`runtime-lifecycle` 和 `frame-slot-lifecycle` 合计修改 3 项需求。变更后的 4 项需求覆盖 20 个场景，其中保留 10 个既有场景，新增 10 个场景。其余需求和主规格 Purpose 保留。OpenSpec 1.13.2 严格校验本 change 及全部 52 份主规格通过。 [同步对照](../../../../build/d16-t07/final-verify/spec-sync-verify.json) · [主规格校验](../../../../build/d16-t07/final-verify/openspec-validate-specs.json) · [Change 校验](../../../../build/d16-t07/final-verify/openspec-validate-change.json)

B 签收问题单原件 SHA-256 为 `9d914b22d7e7fe2553512e7d28347bf5be13a6a283184b17180d4052230b7d9b`。归档阅读副本仅调整相对链接。OpenSpec 移动归档时为 18/19，剩余任务为本次归档及归档后的核对。移动前后 7 份文件摘要一致。 [签收问题单](review-signed.md) · [签收原件](../../../../build/d16-t07/final-verify/review-signed-original.md) · [归档回执](../../../../build/d16-t07/final-verify/openspec-archive.json) · [移动核对](../../../../build/d16-t07/final-verify/archive-move-check.json)

归档及开发计划链接核对通过后，活动问题单按空模板逐字节复原。归档任务为 19/19，OpenSpec 活动列表为空，归档后严格校验 52/52 通过。D16 出口已通过，D17-T01 待提案，下一阶段 A 建议档位为 M。 [归档链接核对](../../../../build/d16-t07/final-verify/archive-links-before-reset.json) · [问题单复原](../../../../build/d16-t07/final-verify/ledger-reset.json) · [归档后校验](../../../../build/d16-t07/final-verify/post-archive-validate.json) · [D17 入口](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d17-development-tier)
