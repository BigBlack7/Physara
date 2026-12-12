# Tasks

## 1. A 固定候选、回放输入和验收口径

- [x] 1.1 构建并启动正式 Release 编辑器，核对实际装载的 Shader 与资产。记录源及未提交的有效输入、构建/链接产物、场景/模型/Shader 内容、OS、GPU/驱动、GL、窗口与诊断开关。准备两个可区分的第一方派生场景、独立可卸载的模型路径及可恢复的 Shader 副本，核对其内容身份和正式加载入口。 [候选与证据](design.md#evidence) · [第一方参考资产](../../../../Assets/README.md#forward-参考场景) · [构建说明](../../../../Docs/Build.md#构建)
- [x] 1.2 预登记每轮操作、接受条件、有效尺寸、上限和释放时机，建立用例到证据的对应表。核对 T01 的能力和 DPI 回放、T02 的统计口径、T03 的固定输入、D16-T07 的退出回放的适用范围。复用时同时核对有效源码、产物、实际输入和环境，原始证据无法核实时为该边界安排补验。 [循环方案](design.md#replay) · [T01 覆盖表](../2026-12-11-verify-opengl-baseline-conformance/coverage.md) · [T02 最终验证](../2026-12-11-complete-runtime-performance-sampling/tasks.md#a-final-verify) · [T03 基准](../../../../Docs/Performance/OpenGLQualityCostBaseline.md) · [D16-T07 最终验证](../2026-12-11-verify-editor-workflow-and-shutdown/tasks.md#a-final-verify)

## 2. A 核对资源观测、环回和预算耗尽

- [x] 2.1 从现有统计和各 owner 取只读快照，核对帧槽、arena、Graph 池、Renderer 驻留与绑定、Shader/Pipeline、RHI 异步工作、UI 缓存和进程内存/句柄的计量边界。用一个已接受正常帧及其完成记录反查占用和高水位来源。观测缺口仅补本工作包需要的状态和原生事件，核对观察没有额外保活或改变所测回收顺序。 [资源检查点](design.md#resource-checkpoints)
- [x] 2.2 在真实 GL 上让已占 query 和上传资源达到容量，记录忙时的旧票据/区段、因容量跳采或暂缓及继续处理事件的结果。放开后由真实完成推进，核对同槽或同块再次使用、计时归原身份、两代上传使用可辨内容的实际读回。分别标明自然状态和受控完成观察，只针对未有证据的环回重放。 [Query 退休](../../../specs/opengl-completion-queries/spec.md#requirement-bound-and-retire-query-ownership-before-destructive-reuse) · [上传退休](../../../specs/opengl-resource-uploads/spec.md#requirement-reclaim-only-proven-completed-work)
- [x] 2.3 用一组暂时容量占用和一组确定超限对照验证预算。让旧输出保留且相关 GPU 工作仍在途，核对图池拒因、无多计和无未结预留，分别解除 GPU 和外部持有后确认安全回收及准入。再从空闲条件触发实际硬限入口，核对请求量、上限和拒绝前后的分配/输出身份。登记图池或上传预算及其相应真实生产边界。 [预算与退休规格](specs/project-baseline/spec.md#requirement-qualify-bounded-resource-pressure-and-real-retirement)

## 3. A 完成同进程编辑循环和多 View 压力

- [x] 3.1 通过正式 Runtime 执行两轮完整热身，之后同一进程内测量至少 20 分钟并完成至少 12 轮。逐轮核对导入/卸载、场景切换、三路径及 AA/效果、有效 Shader 代、跨 100%/150% DPI、实际 resize、最小化停止普通提交及恢复后的新交换。至少一次观察到进入暂停时仍有已发工作并在暂停中推进退休。保存输出、事件与窗口像素对账，核对等工作集下前四轮和末四轮的内存、对象、缓存高水位和旧代退休。达到持续时间、轮次、覆盖及限额判据后结束。 [循环方案](design.md#replay) · [容量判据](design.md#resource-checkpoints)
- [x] 3.2 在真实帧入口完成三轮双 View 接受、单路被拒与恢复，并看到全部帧槽轮转。核对区分得出的两路颜色/深度、各自矩形、TAA 样本及适用的 SSR 前驱，同时验证最近有效回执在该路不接受时保留、兼容或失效按各自实际状态恢复。 [多 View 入口](design.md#peer-views) · [连续运行规格](specs/project-baseline/spec.md#requirement-qualify-sustained-operation-of-the-opengl-editor)

## 4. A 验收图、Shader 和资产失败后的恢复

- [x] 4.1 核对一次已经有旧输出的录制前图拒绝和一次已经发出工作后的执行失败。对应候选只允许既有的取消/安全 UI 或前缀退休，确认首因、无失败输出发布、无历史误推进，合法输入恢复后实际接受新图。已证明的回放仅在匹配后复用，缺口补一个能分辨阶段的证据。 [失败判据](design.md#failure-and-exit) · [图执行合同](../../../specs/render-graph-execution/spec.md)
- [x] 4.2 分别触发实际参与 Shader 的候选失败和已加载模型的坏候选。记录错误位置、有效身份和旧画面、失败请求终态，恢复输入后核对新的采用、对应正常输出及旧代退休。 [恢复规格](specs/project-baseline/spec.md#requirement-qualify-bounded-failure-recovery-on-the-opengl-product-chain)

## 5. A 验收在途关闭和逐阶段启动回滚

- [x] 5.1 在已发 GPU 工作与 CPU 作业同时在途时关闭会话，核对停止发布、作业终态/合流、回调恢复和真实收拢后的原生删除顺序。另核对运行时已观察到完成失败、关闭中首次等待失败、context 不可用三条证据，区分真实票据、首因、可用 context 收拢及失效后的停止。每个缺口最多选一条能区分相应控制流的回放。 [退出判据](design.md#failure-and-exit) · [已有退出复验](../2026-12-11-verify-editor-workflow-and-shutdown/tasks.md#a-final-verify)
- [x] 5.2 完成诊断创建、宿主配置与 claim、GLFW/WGL、Device、交换间隔和输入安装的失败位置清单。从真实可失败返回验证各点对已取得资源的逆序释放，记录旧回调、claim 及原生句柄状态，并在取得过宿主占用的用例中证明同进程再创建、正常退出和重复清理。复用时逐点标明相同清理边界。 [启动回滚清单](design.md#failure-and-exit) · [宿主合同](../../../specs/native-window-host/spec.md)
- [x] 5.3 核对宿主之后的产品装配和首帧必需资源失败点。覆盖资源定位、资产服务、Scene/View、Editor/文档、列表和字体链路的实际失败交接，核对 worker、UI、Device、context 的实际释放顺序及同进程再次启动。首帧已发出的原生工作须有收拢和资源保护证据。基础字体未生效时正常编辑器交换为零。 [退出规格](specs/project-baseline/spec.md#requirement-qualify-in-flight-shutdown-and-partial-initialization-rollback) · [Runtime 合同](../../../specs/runtime-lifecycle/spec.md)

## 6. A 完成本地交付并进入独立审查

- [x] 6.1 在直接 owner 修复已复现的缺口，复验该缺陷及受影响消费者。核对本地候选的四条需求、临时证据摘要、可重建输入、实跑/复用/欠缺清单和受影响正式配置。验证 OpenSpec 与链接。完成实现和本地检查后在当前问题单登记候选、证据和建议 B 档位，按跨 owner 的 GPU 寿命、View 发布与启动/退出证据配对说明实际风险，由维护者调度 B。 [问题单](review-signed.md) · [模型档位](../../../../Docs/Developments/AgentModels.md#review-tier)
- [x] 6.2 B 在独立会话复核登记候选，抽查关键证据能否复算或实际复现，审查运行寿命和关闭排序，按约定完善涉及文件注释，在当前问题单登记其实际配置、结论和待整改项。 [独立审查约定](../../../../AGENTS.md#review-loop)
- [x] 6.3 A 按问题单整改并定向复测受影响合同，登记新候选及与原证据的关系，确认自己的整改项。 [首轮整改](#a1-correction) · [首轮交接](#a1-soak) · [第二轮整改](#a2-correction) · [第二轮交接](#a2-soak)
- [x] 6.4 B 独立复核修正、注释与受影响证据，记录覆盖限制并签收明确的最终版本。A、B 各在对应会话确认自己的项。 [第一次复核](#b1-recheck) · [第二次复核与签收](#b2-recheck)

## 7. A 进行最终验证、同步和归档

- [x] 7.1 验证签收源码与实际构建、Shader、资产及回放证据相符，执行最终 OpenSpec verify，并对变化或缺证的原生边界做定向复验。核对每项交付要求、长时及资源判据、实际支持环境和未覆盖内容，记录最终结论与停止条件。 [验收规格](specs/project-baseline/spec.md) · [D17-T04 完成条件](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d17-t04) · [最终验证](#a-final-verify)
- [x] 7.2 签收且最终验证通过后，同步该增量到 `project-baseline` 主规格，核对原 Requirement 和新增场景均保留在应有位置并严格校验。 [同步结果](#spec-sync)
- [x] 7.3 留存签收问题单原件与可查副本、B 档位建议及实际配置、验收摘要及复测入口。归档 Change 后核对归档链接和任务，更新工作包与开发计划并按模板复原实时问题单。 [当前阶段](../../../../Docs/Developments/Developments.md#current-stage) · [当前问题单模板](../../../../Docs/CodeReview.md.tpl) · [归档收尾](#archive-closeout)

<a id="a-intake"></a>
## A 实施记录

2026-12-12。基准 `v2.0@696d7da`，初始变动限开发计划、档位文档和本 Change。Windows x64 10.0.26300.10251，Intel RaptorLake-S Mobile，4.6 Core，驱动 32.0.101.6129，双缓冲，非 debug context。并行 MSBuild 节点无进展，结束本次构建后用 `cmake --build build --config Release --target Physara --parallel 1 -- /nr:false` 成功。当前正式程序 SHA-256 为 `72095f01b7c4a67ee9a9c609da8439af7af41ac24778818cd0a91175a4166347`。与 T03 exe 不同，381 份同配置包与 T03 最终清单一致。[构建日志](../../../../build/d17-t04/build.log) · [初始输入](../../../../build/artifacts/d17-t04/candidate.json)

在仓库根运行 `python build/d17-t04/stage.py stage` 后用 `check` 模式验证正式程序。以第一方 ForwardReference 为 A，曝光补偿改为 +0.25 EV。B 沿用 A，将场景相机改为有限透视 yfov 0.80，near/far 0.1/25，X 为 0.24，隐藏 receiver。独立模型复制 Reference.gltf 与 Geometry.bin 到 Assets/Models/Soak。热源复制 Shaders 及 Engine/Shader/Interface，另存原 DisplayColorGrading 及输出乘 (0.25,1,0.5) 的版本。所有副本仅在 build/d17-t04。两次正式 --hidden 固定输入运行均用 880×600，VSync 0，3 帧预热后各取得 4 帧。实际打开路径与文档哈希匹配，环境、模型及 EditorUi、EditorOverlay、StaticForwardIbl、ForwardSky、DisplayColorGrading 的内容身份见报告。[入口](../../../../build/d17-t04/stage.py) · [场景 A](../../../../build/artifacts/d17-t04/formal-A.log) · [场景 B](../../../../build/artifacts/d17-t04/formal-B.log)

<a id="preregister"></a>
### 测前登记与停止条件

- 3.1 在可见普通 RunEditor 中借 EditorSession 接受输入的边界驱动操作，独立链接的 Release 观测副本只在 build 内，逐项登记与原程序的差异。每轮按 A/Forward/None、独立路径实例导入、打开 B 解除旧场景与历史、浏览器 Unload、Forward+/FXAA、Deferred/TAA 和 SSR、Bloom 实际启停、两代显示程序交替、跨屏 96/144 DPI、resize、最小化恢复、回到 A 的顺序。窗口以 880×600 为基准，2560×1600 屏使用不同客户区，要求实际有效矩形随之变化，记录真实 framebuffer、稳定后接受票据、画面及窗口交换。相同设备与 context。暂停零新提交且可推进已发工作。各步无对应进展 60 s 失败。2 轮完整热身后连续主动运行 ≥1200 s 且 ≥12 个完整测量轮次，不计脚本停止后的静置。3.2 单独在 RenderFrame 以不同布局、相机执行三轮双路、一路拒绝、双路恢复，按各路正常颜色、D32、TAA 与 SSR 生产票据结算。
- 2.1 比较热身后、前四与末四轮同布局、同采集条件的 A 锚点。每槽两份 arena 各 ≤64 MiB，3 槽按实际完成复用。图池总量 ≤768 MiB/256，空闲 ≤128 MiB/64，四种互斥占用合计为 used。驻留设备 ≤256 MiB/4096，单 View ≤128 MiB/2048，旧页区间随槽释放，空闲页按容量需要淘汰。Shader worker ≤112 MiB/两套角色数，原生键按实际 cacheLimit。上传 ≤64 MiB/4096 笔，volatile ≤16 MiB，整图计时 ≤3，拾取、截图、日志、明细、曲线和缩略图按 owner 声明上限。检查旧登记、未结作业、缓存命中/高水位、Private Bytes 和句柄变化。可重用保留量需说明来源，无法归因的持续增长阻止通过。
- 2.2–2.3 真实查询与映射块占满后延迟完成观察，检查事件、跳采或 Pending、旧票据及再次使用的内容。图池按在途、外部持有、解除和空池超限分开核对。4.1–4.2 定点图拒绝与实发前缀、坏模型和坏 Shader，要求保留首因及原有效代，恢复用新正常票据。5.1–5.3 按[退出清单](design.md#failure-and-exit)逐点核对 CPU/GPU 同时在途、完成故障和初始化失败后的回滚、同进程重建。
- T01 混合 DPI、图恢复、drain 和 WGL 失效日志仍可查，T02 已证明统计口径，T03 供固定场景及包身份对照。D16-T07 原始本地目录已清理，T02 改过 Runtime，T03 改过 GBuffer，当前 exe 与旧签收件不能直接等同。上述历史记录仅作设计对照，当前交付所需动态边界以本轮回放取证，不沿用旧运行的通过计数。按任务编号在下方关联原始回执。

### 2.1 观测对照

Release 短回放只核对观测，未计入持续时长。以正式链接输入中的全部 Runtime 对象（含 Main、Frame）启动，测试专用 EditorSession 副本在 Advance 输入边界传递领域操作并读取已有快照。Submission 副本只记录实发与真实完成号，并在最小化前暂缓非阻塞完成观察，恢复后仍由原生 fence 决定。观察只存数值和模型 weak_ptr，读取颜色时临时借用 View 出口，立即释放；显式 GL 读回有额外同步开销，数据不用于性能结论。观察在下一次 Advance 读取前次正常提交，取 sent 等于该路 submission 且实际交换、内容与文档代相符的结果。图池在上次 GC 后更新，驻留和上传按接受帧口径，非同一瞬间的物理显存总和。

短回放主 A 票据 896，导入 902（12 到 23 项），场景 B 卸载 909。旧 CPU 版本解除，重复绘制 914 时完成已到 913。Deferred 942 的 TAA 和 SSR 同读 941。调整尺寸后 1099 的图池占用 98,749,376 字节，随后的提交 1100 在暂停期间由已完成 1098 推进至 1100，期间无新提交。回到 A 时读回摘要同初始 A，三个槽有独立的 arena 高水位及增长次数。观测关闭的诊断项只确认实际零开销范围。 [短回放](../../../../build/artifacts/d17-t04/smoke.log) · [退出](../../../../build/artifacts/d17-t04/smoke.exit.json)

### 2.2–2.3 容量、回绕与对照

用 `python build/d17-t04/compile.py Pressure Pressure` 链接当前 Release 对象及库。以 UploadRing.exe 同字节副本在 Intel 运行。初次 Pressure.exe 在 NVIDIA RTX 4080 Laptop 621.01 上运行，两份退出码均为 0，后者只作这组操作的额外观察。未改设备选择或系统设置。[回放源码](../../../../build/d17-t04/Pressure.cpp) · [Intel](../../../../build/artifacts/d17-t04/uploadRing.log) · [额外观察](../../../../build/artifacts/d17-t04/pressure.log)

通过延后主动 Poll/GC 控制完成观察。实际计时池前三项占用，票据 4 跳采，三轮正常 PollEvents 继续。按 1/2/3 结算真实非阻塞时间戳，5 复用 1 的查询并读到自己的结果。使用公开列表的 64 MiB 最小块，空闲时 64 MiB 可准入，增加 1 字节明确 ExceedsLimit，未分配。已借完后下一笔 1 MiB 返回 Pending，Event 确认及 GC 后可用 64 MiB。同一原生源块 2、偏移 0，向目标 1 两次实写 1 MiB，完整读回分别全 53 和全 171。测试末端显式等待仅用于核对回收。

图池用 4×3 R32_UINT 实际 48 字节输出。47 字节受控空池拒绝，创建与预留均为零。48 字节池票据 6 的同一对象同时有在途访问与出口持有，先计在途后计外部，拒因均为 PoolRetained。释放后 7 命中原物理对象，先放开出口仅余在途时返回 PoolInFlight，完成后恢复空闲。拒绝前后占用和创建不变，无残余预留。

### 3.2、4.1 双 View 与图失败

[初次回放](../../../../build/artifacts/d17-t04/dual.log)中离屏路 resize 后 SSR 由建史转追踪，TAA 的实际生产配方随之改变。最初把两种历史错误地要求同时接续，修正回放预期，保持投影稳定时的相位和前驱断言。修前候选[双路记录](../../../../build/artifacts/d17-t04/dual2.log)中 220–228 覆盖三轮，离屏零宽时只由主路推进，两个同尺寸恢复从本路旧票据接续，第三轮 436×284 改 464×284 后从无前驱开始。逐次读取 TaaHdr、ReflectionHdr 和各自 D32。故意撤去正常图的纹理边界状态支持，229 仅安全 UI，230 恢复。在首个真实 Draw 后向图诊断回调交回错误，231 无交换，旧历史与读回未变，232 从 230 接续。231 的 Event 独立确认完成。 [回放入口](../../../../build/d17-t04/peer.py) · [判据](../../../../build/d17-t04/Peer.hpp)

### 修后产品、双 View 与 4.2 恢复

修后[Release 程序与输入](../../../../build/artifacts/d17-t04/candidate-Release.json)的 exe SHA-256 为 `453693919f21434c7c6bbd56dc88c2359e376ba21729fcce0dcc95b702faa3ce`。[Debug](../../../../build/artifacts/d17-t04/fixed-Debug.exit.json) 隐藏 12 轮含分项采集正常退出。[A](../../../../build/artifacts/d17-t04/fixed-A.log) 与 [B](../../../../build/artifacts/d17-t04/fixed-B.log) 各 4 次 GPU ready，实际场景、Shader 清单及设备与初次固定对照相同。[修后双路](../../../../build/artifacts/d17-t04/fixed-dual.log) 三轮均覆盖，264 仅安全 UI，265 恢复，266 有实发 Draw 且无交换，267 从 265 继续。2.2–2.3 的独立 RHI、Graph 与统计入口没有消费此次变更的对象行。

[恢复回放](../../../../build/artifacts/d17-t04/replacement.log) 使用独立资源树。无效 JSON 在根路径失败，864/865 仍是相同旧模型和颜色。恢复输入把第 0 材质改为 (0.02,0.9,0.1,1)。[首轮](../../../../build/artifacts/d17-t04/candidateRecovery.log) 对源映射冲突只等待就绪而超时。按真实冲突入口选择重新实例化，867 时 CPU 已至版本 2，确认前仍绘制版本 1。876 已固定新版，实际颜色改变。DisplayColorGrading 片元第 36 行 INVALID_42 定位编译失败，880 仍使用第 2 代与原色。919/953 切换至第 3/4 代并还原原色。New 清除文档及历史后旧弱引用失效，交换 963 时待退条目为零。 [回放构建](../../../../build/d17-t04/recovery.py) · [操作和判据](../../../../build/d17-t04/Recovery.hpp)

<a id="shutdown-replay"></a>
### 5.1–5.3 在途关闭与启动回滚

[生命周期构建](../../../../build/d17-t04/lifecycle.py)按当前源码生成最小控错副本。[原生观察](../../../../build/d17-t04/Audit.cpp)记录 Win32 HWND、WGL current、回调、实际 Buffer/Texture 名和 fence 的创建/删除。在同一进程运行下表 27 个场景，每次随后以合法参数重新创建、首次正常交换并退出。27 次对照成功。失败位置见 [stderr](../../../../build/artifacts/d17-t04/life2.err)，顺序与明确标记的注入见 [逐笔日志](../../../../build/artifacts/d17-t04/life2.log)，[进程结果](../../../../build/artifacts/d17-t04/life2.exit.json)。首次探针错误地以 GL_RED 判断 atlas。实际 UI 扩为 sRGBA8，已按 ImGui 当前尺寸与实际 GL_RGBA 调用辨识并重跑。[初次记录](../../../../build/artifacts/d17-t04/life1.log)

| 场景 | 触发与验收 |
| --- | --- |
| diagnostics、config、claim | 受控诊断分配异常、零宽度、真实二次 claim。前两项启动返回 1。重复 claim 在原宿主已 Ready 时被拒绝，原 Device 与 context 不变，完成交换和退出。 |
| glfw、window、context、loader、caps | 控制初始化返回、窗口创建返回、激活、入口结果和实测版本观察值。按实际已取得边界回滚。窗口存在时核对销毁后原 HWND 无效，回调恢复至测试预装的进程回调。 |
| raw、validation、vsync、input | 缺 context 查询、已有 raw 后 Validation 拒绝空输入、无当前 context 申请间隔、安装回调后传入非法模式。后两项收到真实 GLFW 65538/65539。检查输入解绑及 Device 释放先于窗口销毁。 |
| resources、asset、scene、view、imgui、package、atlas、document、list、prepare、upload | 资源定位失败、非法资产根、两类身份分配失败、ImGui 平台失败、必需包缺失、字体创建失败、文档目录拒绝、Graphics 列表为空、基础 atlas 未准备、首个实发上传后的诊断拒绝。均返回 1 且无正常交换。末项确认 512×128 atlas 的实际写入，前缀 1 按真实 fence 完成并删除一次。正常构造的宿主在退出后重复 Shutdown 成功。 |
| both | 第一次交换后暂缓非阻塞完成观察。真实 Save As 在取得 ResourceCommit 后受控停留，原生关闭意图得到批准时 CPU 作业和票据 1 都待结算。停止发布后同目录重命名成功，文档作业 join、UI 回调恢复、实际 fence 信号、原生删除、Validation/raw 释放、窗口销毁、GLFW 结束顺序可查。 [写入结果](../../../../build/d17-t04/bin/life2/Assets/Scenes/Commit.scene.json) |
| poll、wait、loss | 分开控制运行期轮询失败、退出等待首次失败、真实解绑后阻止重绑。前两项在退出时各 glFinish 一次，保留原诊断及票据 1，完成值仍为零，六个跟踪对象均删除。第三项按 context 不可用退出，无后续被监测的 GL 等待、删除或全流收拢，保留无完成事实，原生环境由宿主销毁。三项均返回 1。 |

这里的错误来自指定分支的受控输入或故障注入。未模拟自然设备重置，未修改生产故障处理或添加测试入口。

<a id="row-retirement"></a>
### 3.1 发现与修复

[修前回放](../../../../build/artifacts/d17-t04/sustained.log)在相同 A 锚点的设备驻留条目依次为 89、123、157、191、225、259、293，单轮多 34。固定页容量掩盖了失去命中机会的行。两轮热身和五轮测量后主动关闭该测试窗口。[进程正常退出](../../../../build/artifacts/d17-t04/sustained.exit.json)不改变本次失败判定。

- [StaticDraw.cpp](../../../../Engine/Renderer/Draw/StaticDraw.cpp) 以 Scene 与实体的槽和代标识对象行，实例覆盖也包含该身份。原 [ForwardDevice::ObserveGeometry](../../../../Engine/Renderer/Materials/StaticGpu.cpp) 仅在模型表退出时撤销相应几何、材质和纹理，旧对象行依赖容量不足时的淘汰，模型相同的覆盖还可能继续留在表内。每轮 A 12 行、独立导入 11 行与 B 11 行正好对应增量。
- 在接到不同 Scene 的成功快照时撤销过时对象行及实例覆盖的目录引用。无覆盖的模型材质保留原有复用条件。沿用 Allocation 和 PageSlice 的待退记账，由在途槽释放最后持有，保留原有模型候选和物理页所有权。未改变 View 选择、图同步、设备等待或容量阈值。
- [同模型覆盖对照](../../../../build/artifacts/d17-t04/row-owner.log) 在有效场景 A 和仅修改 receiver 槽 0 基色的副本之间交替打开五次，延迟最新票据的完成观察。换入覆盖版时 12 个旧对象行共 3,072 字节待退，编码 1 行材质。返回时 13 行共 3,824 字节待退，无新增材质编码。换场景后的第三个接受帧旧条目与待退区间均归零。几何始终 103,292 字节，普通与覆盖场景稳定为 52 和 53 项，显示哈希各自复现。[构建](../../../../build/d17-t04/row.py) · [判据](../../../../build/d17-t04/Override.hpp)
- 修后[首次热身](../../../../build/artifacts/d17-t04/corrected.log)出现脚本预期外的内容变化，第二轮内容代到 106 且视图编辑被拒绝，未查明具体输入来源。该次中断不计入持续时间。后续仅在测试窗口隔离键鼠与激活，真实窗口仍可见，事件、跨屏、resize、最小化、原生交换和普通编辑器循环仍启用。
- 旧 T01 程序不等同于新候选。除长测的三组切换，对 B 用修后正式 Release 补测 Forward 的 FXAA/TAA、Forward+ 的 None/TAA、Deferred 的 None/FXAA。每组 2 个合格预热和 3 个样本，确认实际配置、相同工作项、匹配交换、TAA 解析及全部 18 个 GPU 回执。只验证交付身份，未做成本比较。[复测入口](../../../../build/d17-t04/matrix.py) · [六组索引](../../../../build/artifacts/d17-t04/remaining-combinations.json)

<a id="reproduce"></a>
### 本地复测方法与证据边界

全部命令以仓库根目录为当前目录。临时脚本、探针、测试程序和日志只存在本机 build 下。复测前另存当前证据，使用独立工作包目录或新运行名，避免覆盖交接件。清理 build 后正式工程只依赖版本库输入。未在生产程序增加测试开关。

1. 按[构建说明](../../../../Docs/Build.md#构建)配置。对 Debug 和 Release 各执行一次 `cmake --build build --config <配置> --target Physara --parallel 1 -- /nr:false`。测试副本由 [compile.py](../../../../build/d17-t04/compile.py) 按当前 Runtime 链接输入和本机 VS2022 工具生成，核对 vcvars64 路径。 [Release 构建](../../../../build/d17-t04/product-release.log) · [Debug 构建](../../../../build/d17-t04/product-debug.log) · [正式产品对照](../../../../build/d17-t04/official.py)
2. 按上文还原两个文档和独立模型。可见长测用 `python build/d17-t04/compile.py Soak`，再用 `python build/d17-t04/stage.py <新运行名> Soak --width=880 --height=600 --shader-source-root=<本机绝对路径>/build/d17-t04/source`。进程使用独立 LOCALAPPDATA，不开分项采集。以原 Main.obj、Frame.obj、统计与读回对象、正式 Renderer 和配置包链接。EditorSession.cpp 副本在 Advance 开头增加[驱动及数值快照](../../../../build/d17-t04/Driver.hpp)，调用文档、编辑、模型导入和 AssetBrowser 的真实意图入口，未模拟鼠标点击面板。Submission.cpp 的[观测副本](../../../../build/d17-t04/SubmissionObserver.cpp)记实发号和真实完成号，唯独暂停对照短时推迟完成观察。显式读回只核对画面。不能用该观察程序的时长推断正式程序的帧成本。
3. 一轮按 A、导入、B、卸载、FXAA、TAA 加低档 SSR/Bloom、关闭效果、恢复 Forward、着色调整及恢复、移至 144 DPI、960×660、暂停和恢复、返回 96 DPI、880×600、重开 A 推进。热身同路径，缩短各状态的连续合格帧数。正式轮次按相同次序检查新接受、实际交换和输出。着色变化取 DisplayColorGrading 角色，输出 FNV-1a 64 只用于同机同输入判等。每次打开和修改只在测试副本进行。导入使用新登记代，解除后检查失效和弱引用到期。RELEASE 第一个值为卸载前保守覆盖旧场景最后使用的队列界，包含文档回切期间可能已发的新工作。实际旧行及页区间另由逐帧切换对照核对。
4. 独立回放以对应脚本构建后，经 stage.py 的新运行名和程序名启动。Views 用 B、880×600、隐藏窗口；Row、Recovery 和 Lifecycle 分别使用独立的 bin 同级子目录和各自所需 Assets。Recovery 的 --shader-source-root 单独指向 fault-source。Lifecycle 由主入口顺序跑各组及同进程合法对照。实际命令、exe 摘要和退出状态见同名 .exit.json。 [图与多 View](../../../../build/artifacts/d17-t04/fixed-dual.exit.json) · [行退休](../../../../build/artifacts/d17-t04/row-owner.exit.json) · [版本失败恢复](../../../../build/artifacts/d17-t04/replacement.exit.json) · [容量](../../../../build/artifacts/d17-t04/uploadRing.exit.json)

<a id="soak-result"></a>
### 3.1 修后连续运行结果

2026-12-12，Intel OpenGL 4.6 驱动 32.0.101.6129。可见 Release 观测副本同进程 2 轮完整热身，随后 19 轮连续测量，共 1,261.25 秒。最后一次正常锚点为 poll 24,388、票据 24,261。进程退出 0，stderr 为空。以热身结束与最终完整轮次的单调时刻之差复算，事件轮号与提交号严格递增。文本时间按六位有效数字输出，相邻帧允许同一显示时间。没有用结束后静置补时。 [候选与程序](../../../../build/artifacts/d17-t04/isolated-start.json) · [原始日志](../../../../build/artifacts/d17-t04/isolated.log) · [退出与摘要](../../../../build/artifacts/d17-t04/isolated.exit.json) · [逐轮复算](../../../../build/artifacts/d17-t04/soak-audit.json) · [核对脚本](../../../../build/d17-t04/audit.py)

| A 锚点计量 | 前四轮 | 末四轮 |
| --- | --- | --- |
| 设备驻留字节 / 条目 / 待退 | 23,722,412 / 55 / 0 | 23,722,412 / 55 / 0 |
| 图池字节 / 对象 | 90,092,480–91,911,680 / 66 | 87,372,704–94,178,528 / 66 |
| 其中空闲字节 | 80,792,416–82,611,616 | 78,072,640–84,878,464 |
| CPU 包条目 / 字节 | 381 / 58,033,808 | 381 / 58,033,808 |
| 原生 Pipeline 存量 | 23–24 | 24 |
| 映射上传池高水位字节 | 21,197,952 | 21,197,952 |
| Private Bytes / 句柄 | 553,533,440–556,843,008 / 411–413 | 556,048,384–562,270,208 / 413 |

- 所有测量锚点驻留均为 55 项，三槽 arena 各自容量和增长次数稳定。图池高水位达到 124,107,648 字节和 100 个对象后稳定。跨尺寸换代至末尾累计创建 477、淘汰 411、命中 247,123，对应最后存量 66。热点切换持续创建原生程序，最后锚点累计创建 87、命中 87,855，当前 24。进程私有字节在锚点 549,175,296–572,100,608 间波动，有回落，未出现逐轮累积。以上容量各自核算。
- 每轮均确认独立登记的模型实际使参绘数由 12 增至 23，回切 B 后为 11。已卸载登记无法查回，旧模型弱引用过期且覆盖其使用的队列界完成。每轮均核对三条实际路径与 AA，TAA 建史、接续、SSR 及 Bloom 工作与关闭后的重新建史。每次修改显示程序都有新活跃代和变化的显示摘要，恢复原源后摘要回到修改前，A 锚点始终为 `893804716924534352`。
- 每轮均有 96/144 DPI 原生往返和 2560×1600 屏参与，B 有效矩形从 864×523 到 944×583。暂停对照暂缓完成观察，实际例为 poll 2579 时票据 2565 尚只完成至 2563，poll 2583 时仍只提交到 2565 且已真实完成至 2565。恢复用同一 context、更新后的矩形和新交换回执。各轮的事件、在途、释放与画面身份见逐轮复算。
- 范围限当前设备及上述操作。普通循环没有主动发起拾取或截图，缩略图、曲线和日志明细按本次布局实际可见范围取值，未将空闲观察计作满载压力。Query 与上传耗尽见 2.2。未覆盖自然 GPU reset、其他设备完整矩阵、T05 部署或性能收益。

<a id="a-handoff"></a>
### 6.1 A 本地检查与交接

四项需求分别由[连续运行](#soak-result)及双路回放、容量环回和[行退休](#row-retirement)、图与版本失败恢复、[在途与回滚](#shutdown-replay)覆盖。A 已登记[当前问题单](review-signed.md)，建议 B 采用 X 档（GPT-6.2 Astra，xhigh），重点核查文档换代后目录引用、真实帧槽完成和 View 历史的交界，以及多组受控失败与实际退出回执的一致性。B 实际配置和结论待维护者及 B 登记。

本地 OpenSpec 1.13.2 严格校验 53/53 通过。两配置各核对 423 项候选输入与产物，检查当前回放程序、原始输出和退出记录。变更内文档链接与本轮 diff 检查通过。全仓 git diff --check 另报此前已有的 AgentModels.md 第 1、2 行尾随空格，本轮保留原样。 [交接清单](../../../../build/artifacts/d17-t04/handoff.json) · [本地复算入口](../../../../build/d17-t04/verify.py)

A 交接时尚未执行独立审查、整改与复核、签收后的最终 verify、主规格同步或归档。

### 6.2 B 独立首审

2026-12-12，维护者确认 X 档（GPT-6.3 Astra，`xhigh`）。已复算登记长测并核对双路、容量、失败与退出证据。B 定向回放复现[旧实体行累积](review-signed.md#cr-001)及[外置图像卸载后旧纹理累积](review-signed.md#cr-002)。首审注释已完成，代码暂不验收，交 A 处理 6.3。 [B 核验记录](review-signed.md#b-evidence)

<a id="a1-correction"></a>
### 6.3 A 首轮整改

2026-12-12，基准仍为 `v2.0@696d7da`。整改前核对原交接清单的 129 项材料、B 的 26 项输入以及两配置各 423 项清单。与首轮 A 输入相比，清单内的 StaticGpu.cpp 已由 B 补注释，三份注释稿均匹配 B 登记摘要。保留[首审现场](../../../../build/artifacts/d17-t04/a1-intake.json)及旧库和 Runtime 对象副本。未修改 B 的档位映射、首审意见及复核项。

<a id="a1-rows"></a>
#### CR-001 · 按成功提取的完整实体身份退休

[对象取键](../../../../Engine/Renderer/Materials/StaticGpu.hpp)由绘制、模型候选和目录共用。实体句柄已含 Scene 的槽和代。[ObserveGeometry](../../../../Engine/Renderer/Materials/StaticGpu.cpp) 在 Scene 或结构代变化时从完整 `SceneFrame.objects` 取得存活键，先撤下失效对象及所有源槽和用途的实例行，再清理已退出模型。无实例键的共享行仍按模型处理。已发工作保有原行和区间，目录退出仅登记一次，无新增 GPU 等待。

- [同文档回放](../../../../build/artifacts/d17-t04/a1-rows.log)复用 B 的 Override 输入，先清除再撤销覆盖，随后四轮删除和撤销。Scene 代 2，票据 252、266、280、294、308 对应实体代 5、19、20、21、22，均为 53 项、9 行、12 项绘制、103,292 字节几何，显示摘要均为 `11257286126938263293`。每次删除后前两帧留 2 项、1,008 字节页区间待退，第三帧回到 51 项、8 行。每次重建只编码一个对象和一个实例材质。新建空场景后 16 项，待退为零。
- [跨文档对照](../../../../build/artifacts/d17-t04/a1-cross.log)按 A、覆盖、A、覆盖、A 打开，稳定条目为 52、53、52、53、52。换入覆盖只编码一个材质，返回 A 无新材质编码，旧行分别为 12 项 / 3,072 字节和 13 项 / 3,824 字节，第三个接受帧归零。
- [同文档重新实例化与恢复](../../../../build/artifacts/d17-t04/a1-replace.log)沿原 4.2 操作。827 为原色，828 拒绝无效 JSON，830 待确认时仍画旧版。832 采用新版后 Scene 代仍为 2，结构代 1 → 2，22 个新对象复用候选已准备的材质，无重复材质编码。30 项旧存储共 112,380 页内字节，834 时归零，839 仅有一份 103,292 字节几何。坏 Shader 定位片元第 36 行，843 保持原有效色，883 变色，931 恢复。新建空场景后 941 确认旧 CPU 弱引用到期。

<a id="a1-images"></a>
#### CR-002 · 按固定图像版本及候选持有退休

外置纹理由 [PrepareSlot](../../../../Engine/Renderer/Draw/StaticDraw.cpp) 按图像自身的槽、分配代、内容版本以及采样解释取键。只在观察发生变化且目录存在外置图像时收集完整覆盖表固定的图像版本。保留同版本的各类采样解释及候选所需存储，撤销其余外置键及引用待退图像的旧实例行。撤销或准备失败后在下一份成功快照重查归属。所有临时表在撤销前建成。CPU 登记、编辑历史与 GPU 驻留各有寿命，历史可在撤销操作时重新提供固定像素。

- [原卸载序列](../../../../build/artifacts/d17-t04/a1-image.log)沿用 B 的 128×128 RGBA8 单层图和两个文档。登记代 3、4、5 均出现相同外置颜色 `16052965549491197106`。返回 A 后 231、254、277 各撤下 12 个对象、一个覆盖行及一张图。负担先保留 65,540 字节，第三个接受帧降至 4 字节。稳定票据 216、239、262、285 的目录均只有一张白图，显示摘要 `893804716924534352`。首次外置图后设备总额保留可复用的几何页，后三次 A 均为 53 项、27,916,332 字节。纹理计量与页容量分开核对。
- [共享及在途对照](../../../../build/artifacts/d17-t04/a1-shared.log)让 receiver 和 receiver-copy 使用同一图，暂缓最新两笔非阻塞完成观察。卸载登记后颜色未变。隐藏副本并删除原实体，232 时仅完成至 230，231 引用的两行仍计入 1,008 页内字节，234 时归零。恢复副本无需重新编码对象或材质，绑定代未变。清除最后一处覆盖，246 时完成至 244，245 使用的一个 752 字节区间和一张 65,536 字节图仍计入预算，248 时释放。撤销后 259 颜色回到 245，重做后 262 又仅余白图。275 时新建空场景已清除历史，图像弱引用到期。
- [兼容模型候选](../../../../build/artifacts/d17-t04/a1-candidate.log)保持 glTF 描述不变，仅将 Geometry.bin 的首顶点 X 从 −0.5 分别改为 −0.25 和 0.1。第一候选就绪后卸载图像登记并取消候选，224 时 78 项回落至 55，仍取原色。第二候选确认后 228 使用版本 3，230 已无待退项。实体代保持 5，换版未重编对象或材质，纹理始终两张共 65,540 字节，绑定代保持 2。243 时空文档释放旧引用。

<a id="a1-replay"></a>
#### 新候选与复测方法

从仓库根沿 [6.1 构建命令](#reproduce)生成 [Release](../../../../build/d17-t04/a1-Release.log) 和 [Debug](../../../../build/d17-t04/a1-Debug.log)。两份清单各 426 项，含四份第一方 C++、实际链接库、Runtime 对象、资源头、两份场景、模型和环境、程序及各 381 份 Shader 包。各配置包与首审一致。Release exe 和渲染库 SHA-256 前缀分别为 `0c0448bc6fde`、`f27035011f1d`。重新编译过的库和 Runtime 对象按新摘要登记。 [Release 清单](../../../../build/artifacts/d17-t04/a1-candidate-Release.json) · [Debug 清单](../../../../build/artifacts/d17-t04/a1-candidate-Debug.json)

1. [正式程序](../../../../build/d17-t04/a1_product.py)只在独立的 A1Final 和 A1Debug 资源目录启动。Release [A](../../../../build/artifacts/d17-t04/a1-official-A.log) 和 [B](../../../../build/artifacts/d17-t04/a1-official-B.log) 各 3 帧预热、4 次 GPU ready。场景、已加载 Shader 内容及设备与原对照一致。[Debug](../../../../build/artifacts/d17-t04/a1-official-Debug.exit.json) 隐藏窗口 12 轮，分项计时启用，正常退出。
2. 本机临时回放材料在 build 下。保留已登记文件，复现时另取运行名及输出目录。[批量入口](../../../../build/d17-t04/a1_run.py) 的调用参数依次为 `Rows Image Shared Cross Replace`。[生成脚本](../../../../build/d17-t04/a1_probe.py)沿用 B 的操作和原命令，增加逐帧读数。Shared 使用[双实例操作](../../../../build/d17-t04/a1_share.hpp)，Replace 独立使用 a1-source。除 Shared 保留最新两笔观察，其余延迟最新一笔非阻塞观察。GPU 完成值均由真实 fence 给出，颜色由实际 GL 读回，仅作同机同配置判等。
3. [兼容换版构建](../../../../build/d17-t04/a1_model.py)从 BImage 派生两份二进制输入。[操作](../../../../build/d17-t04/A1Candidate.hpp)在 A1Candidate 私有目录发出刷新、取消、确认和 New。编译后将同名 exe 复制至该目录，通过 stage.py 的新运行名和 `../A1Candidate/A1Candidate --hidden --width=880 --height=600 --poll-limit=1350` 启动。原资料保留初值，末态 Geometry.bin 是第二次采用的内容。
4. [连续回放](../../../../build/d17-t04/a1_soak.py)沿用原 3.1 的完整门槛、内容和驱动，仅重定向到独立的 A1Soak 和 a1-hot。按 `prepare`、`run`、`--complete` 三步编译、执行和逐轮复算。检查[启动输入](../../../../build/artifacts/d17-t04/a1-start.json)与结束时的内容一致。可见观测副本使用新 Release 正式库及 Runtime 对象，EditorSession 和 Submission 的观测差异同 [6.1](#reproduce)。[只读复算](../../../../build/d17-t04/a1_verify.py)不带参数，按交接时输入和回执核对。初次操作与后续 B 独立复验使用各自目录，避免覆盖证据。

<a id="a1-soak"></a>
#### 整改后连续运行与交接范围

本轮每次导入均会更新同文档结构代，因此在同一 Intel GL 4.6 环境重新运行 3.1。启动与结束核对 729 项输入和产物，观测 exe 的 SHA-256 前缀为 `01e9150435b2`。2 轮完整热身后，在同一进程测量 **19 轮、1,255.64 秒**，共 441 个观察点（含热身）。末次锚点为 poll 23,657、票据 23,530，退出码 0，stderr 为空。[原始日志](../../../../build/artifacts/d17-t04/a1-soak.log) · [退出](../../../../build/artifacts/d17-t04/a1-soak.exit.json) · [复算](../../../../build/artifacts/d17-t04/a1-soak-audit.json)

| A 锚点 | 前四个测量轮次 | 末四个测量轮次 |
| --- | --- | --- |
| 驻留字节 / 条目 / 待退 | 23,722,412 / 55 / 0 | 23,722,412 / 55 / 0 |
| 几何使用字节 / 材质绑定数 | 103,292 / 1 | 103,292 / 1 |
| 图池字节 / 对象 | 85,572,128–94,536,048 / 66 | 88,285,408–94,904,128 / 66 |
| CPU Shader 包 / 字节 | 381 / 58,033,808 | 381 / 58,033,808 |
| 原生 Pipeline / 上传高水位字节 | 23–24 / 21,197,952 | 24 / 21,197,952 |
| 进程 Private Bytes / 句柄 | 588,009,472–593,440,768 / 414–416 | 586,596,352–592,175,104 / 416 |

每轮检查实际导入及卸载、两文档、三路径及 AA、SSR/Bloom、Shader 变更和还原、96/144 DPI 往返、resize、三槽、停交和恢复。21 次暂停期间无新提交且有完成进展。末次暂停时提交号保持 23,374，完成号 23,372 → 23,374。图池高水位至 100,556,896 字节、76 对象，19 次 A 锚点均为同一显示摘要和相同驻留量，无未退条目。另一个兼容候选检查在首个测量轮次的一段时间内以独立隐藏进程运行，未共用资产目录或设备对象。这里仅检查资源和正确性。

两路共享同一 Scene 提取结果，另用[原双路方案重建](../../../../build/d17-t04/a1_views.py)复测 3.2、4.1。219、222、225 仅主路推进，226 离屏调整尺寸后重建历史，227 仅安全 UI。229 已实发一次 Draw 后失败，无交换，两路均从 228 接续到 230，前缀 Event 完成，三槽均覆盖。 [双路回放](../../../../build/artifacts/d17-t04/a1-views.log) · [运行参数](../../../../build/artifacts/d17-t04/a1-views.exit.json)

沿用 6.1 的 2.2–2.3 独立 query、映射上传和图池压力，以及 5.1–5.3 退出和启动回滚的原回执。这些操作未消费本次对象和外置图像目录变更，RHI、图池、宿主及关闭源码未改。原六组附加 AA 组合仅作路径对照。上述旧回执对应原链接件，本次未重跑这些组，未扩展设备范围、自然重置或性能结论。[新交接清单](../../../../build/artifacts/d17-t04/a1-handoff.json)和[当前问题单](review-signed.md)留给 B 复核。B 的签收和后续 7.1–7.3 仍待完成。

<a id="b1-recheck"></a>
### 6.4 B 第一次复核，待继续整改

2026-12-12，沿用 X 档（GPT-6.3 Astra，`xhigh`）。B 重新链接首审回放，确认 [CR-001](review-signed.md#cr-001) 的删除撤销和 [CR-002](review-signed.md#cr-002) 的外置图像卸载均已修复。兼容换版后恢复原模型并撤销位移，局部中心曾改变的两实例使驻留条目逐轮增至 60、62、64，固定中心对照恒为 58。新增 [CR-003](review-signed.md#cr-003)，交 A 整改。已复核注释并补充两处实现文件说明。6.4 保持未勾选，尚未签收。[复核及限制](review-signed.md#b1-evidence) · [输入和产物](../../../../build/artifacts/d17-t04/b1-recheck.json)

<a id="a2-correction"></a>
### 6.3 A 第二轮整改 · CR-003

2026-12-12，基准仍为 `v2.0@696d7da`。核对首轮整改的 182 项交接件、B 的 78 项复核材料及两配置各 426 项清单。两份实现文件与首轮 A 输入的差异匹配 B 补注释后的 SHA-256，保留[复核现场](../../../../build/artifacts/d17-t04/a2-intake.json)。沿用 CR-001、CR-002 的 B 结论。

[PrepareDraw](../../../../Engine/Renderer/Draw/StaticDraw.cpp) 和 [ReferencedObjectRows](../../../../Engine/Renderer/Materials/StaticGpu.cpp) 共用 [PrimitiveCenter](../../../../Engine/Renderer/Materials/StaticGpu.hpp)。按同一固定源的有效三角形局部范围取双精度中点，排序保留该精度，光照和对象行键取 FP32 基点。同文档结构变化时检查完整图元表，跳过无源范围的空表面，保留包括隐藏、被剔除和其他源槽在内仍使用的组合。临时集合只收录命中设备目录的键，所有旧键都已找到即可停止。跨文档不复用对象行。实例材质按实体代，变换代按原绘制入口判断。建表在目录撤销前完成，旧行及页区间只登记一次待退。

| 复测 | 实际结果 |
| --- | --- |
| [变中心](../../../../build/artifacts/d17-t04/a2-anchor.log)和[固定中心](../../../../build/artifacts/d17-t04/a2-control.log) | 两组输入逐字节匹配 B 的场景、模型和四份几何。三轮变体中心 X 依次为 0.125、0.25、0.375，对照恒为 0。恢复原文件，再分别移动两实例及撤销。两组各自的 SAME 票据 243、274、305 均为 58 项、12 行材质、103,508 字节几何、65,540 字节纹理、待退 0。变换代为 7/6、13/12、19/18。各步颜色摘要分别匹配 B 的变体与对照，恢复色均为 `16052965549491197106`。固定中心六次换绑均无对象重编码。 |
| [最后使用与退休](../../../../build/artifacts/d17-t04/a2-edge.log) | 将最新两笔非阻塞完成观察延后，在场景内容代改变时额外记录上一正常画面。216 仍显示原中心，217 使用变体时仅完成至 215。原模型换出时两组同为 110,276 页内字节，变中心额外待退两行共 512 字节，总计 22 项、110,788 字节。219 时完成至 217，待退归零。恢复时 226 仍使用变体，227 时完成至 225，229 时待退归零。 |
| [同实体两个图元](../../../../build/artifacts/d17-t04/a2-multi.log) | 把原两组三角形索引分别交给两个图元，按实际文件重算场景引用的源摘要。只改变首顶点 X，第二个图元的中心始终为 0。换入变体时两实例各新增一行，回切均为零对象编码，旧中心仍被第二个图元使用。三次恢复 14 项绘制、59 项驻留，颜色均与该组初值相同。 |
| [删除撤销](../../../../build/artifacts/d17-t04/a2-rows.log)、[隐藏共享](../../../../build/artifacts/d17-t04/a2-shared.log)、[兼容候选](../../../../build/artifacts/d17-t04/a2-candidate.log)、[跨文档](../../../../build/artifacts/d17-t04/a2-cross.log) | 四次删除回到 51 项，撤销后均回到 53 项、9 行。隐藏副本经过同伴删除后再显示，未重编对象或材质。兼容候选取消后 55 项，采用时基点未变，对象编码 0、绑定代 2。跨文档交替稳定在 52 和 53 项。 |

按 [6.1 构建命令](#reproduce)生成 [Release](../../../../build/d17-t04/a2-Release.log) 和 [Debug](../../../../build/d17-t04/a2-Debug.log)。[Release 清单](../../../../build/artifacts/d17-t04/a2-candidate-Release.json)和 [Debug 清单](../../../../build/artifacts/d17-t04/a2-candidate-Debug.json)各 426 项。两配置各 381 份包、Runtime 对象及非 Renderer 库匹配上轮。正式 Release 程序 `ba8f1e519340` 在 [A](../../../../build/artifacts/d17-t04/a2-official-A.log) 和 [B](../../../../build/artifacts/d17-t04/a2-official-B.log) 各取得四次 GPU ready，场景、设备、已用程序内容与原固定输入相符。[Debug](../../../../build/artifacts/d17-t04/a2-official-Debug.exit.json) 隐藏 12 轮正常退出。

所有临时输入均在 build 下。保留交接件并使用独立目录和新运行名。仓库根执行 `python -B build/d17-t04/a2_run.py Anchor Control Multi Rows Candidate Shared Cross`，另以 `Products` 启动正式程序。前三组调用 [生成脚本](../../../../build/d17-t04/a2_probe.py)，保留最新两笔完成观察，其余沿用上轮操作。[在途补录](../../../../build/d17-t04/a2_edge.py)编译后将 A2Edge.exe 复制到同级 A2Edge 资产目录，按[退出回执](../../../../build/artifacts/d17-t04/a2-edge.exit.json)所列参数经 stage.py 启动。真实 fence 推进完成，颜色用 GL 读回作同机比较。[只读复算](../../../../build/d17-t04/a2_verify.py)核对回执、输入、各次稳定值及旧证据的适用范围。

<a id="a2-soak"></a>
#### 第二轮连续运行与交接

同文档导入会触发完整行键核对。沿用 3.1 原操作和门槛，在独立 A2Soak 目录执行 [a2_soak.py](../../../../build/d17-t04/a2_soak.py) 的 `prepare`、`run`、`--complete`。Intel GL 4.6，32.0.101.6129，可见 Release 观测副本 `0457276fcf7f`，与正式程序的差异沿用[回放约定](#reproduce)。[启动前](../../../../build/artifacts/d17-t04/a2-start.json)与结束时 729 项一致。2 轮热身后连续测量 **18 轮、约 1,214.38 秒**，含热身共 420 个观察点。最后一次锚点为 poll 22,464、票据 22,343，退出 0，stderr 为空。[逐帧观察](../../../../build/artifacts/d17-t04/a2-soak.log) · [退出回执](../../../../build/artifacts/d17-t04/a2-soak.exit.json) · [逐轮复算](../../../../build/artifacts/d17-t04/a2-soak-audit.json)

| A 锚点 | 前四轮测量 | 末四轮测量 |
| --- | --- | --- |
| 驻留字节 / 条目 / 待退 | 23,722,412 / 55 / 0 | 23,722,412 / 55 / 0 |
| 几何使用字节 / 材质绑定数 | 103,292 / 1 | 103,292 / 1 |
| 图池字节 / 对象 | 85,572,128–96,428,640 / 66 | 87,042,656–97,334,080 / 66 |
| CPU Shader 包 / 字节 | 381 / 58,033,808 | 381 / 58,033,808 |
| 原生 Pipeline / 上传高水位字节 | 23–24 / 21,197,952 | 24 / 21,197,952 |
| 进程 Private Bytes / 句柄 | 584,740,864–587,087,872 / 414–416 | 581,844,992–587,841,536 / 416 |

18 次测量锚点的驻留量和颜色均一致。20 次暂停均无新提交且完成推进，最后一次提交号保持 22,187，完成号从 22,185 到 22,187。图池高水位为 100,556,896 字节、76 对象。三槽、导入卸载、跨文档、三路径、AA 和效果、热重载、跨屏及尺寸恢复均有对应接受回执。

本次未改变双路共享快照的交付时机、图执行、查询和上传、启动或退出协议。双路及失败前缀沿用[首轮 3.2 和 4.1](#a1-soak)，重新实例化与坏候选恢复沿用[首轮 4.2](#a1-rows)，独立容量与关闭组的适用边界沿用 6.1。保留原链接件及运行身份，这些组未在第二轮重跑。未扩展设备范围或性能结论。建议 B 维持 X 档，按[第二轮清单](../../../../build/artifacts/d17-t04/a2-handoff.json)复核 [CR-003](review-signed.md#cr-003) 和注释，6.4 及 7.1–7.3 仍待完成。

<a id="b2-recheck"></a>
### 6.4 B 第二次复核与签收

2026-12-12，B 沿用维护者确认的 X 档（GPT-6.3 Astra，`xhigh`）。签收 `v2.0@696d7da7a5a086dee93db8a73b3d2d5cf5f97247` 加[第二轮交接清单](../../../../build/artifacts/d17-t04/a2-handoff.json)中的实际源码。StaticDraw.cpp、StaticGpu.cpp、StaticGpu.hpp、Forward.hpp 的 SHA-256 前缀依次为 `7beefab30f0e`、`a6707861df74`、`787e7062a616`、`3d0f7f07538f`。B 核对双精度排序、FP32 取键、同实体多图元及在途区间的说明，保留原注释。代码与注释均通过，CR-001 至 CR-003 已关闭。

用 Release 渲染库 `85166e15d5bf` 重新链接并独立复跑[变中心](../../../../build/artifacts/d17-t04/b2-anchor.log)与[固定中心](../../../../build/artifacts/d17-t04/b2-control.log)两组，三轮恢复均为 58 项、待退 0，画面逐步匹配各自原回放。[删除撤销](../../../../build/artifacts/d17-t04/b2-rows.log)恢复至 53 项、9 行，[外置图像卸载](../../../../build/artifacts/d17-t04/b2-image.log)恢复至 1 张、4 字节。另复算 A 的 18 轮长测和定向回执。复用范围及限制沿用[第二轮交接](#a2-soak)，未重跑完整矩阵。[B 复核记录](review-signed.md#b2-evidence) · [签收输入与回放摘要](../../../../build/artifacts/d17-t04/b2-recheck.json)

交由 A 执行 7.1–7.3。最终验证、主规格同步和归档均未执行。

<a id="a-final-verify"></a>
## 7.1 A 最终验证

2026-12-12，OpenSpec 1.13.2，spec-driven。核对 [B 签收输入](../../../../build/artifacts/d17-t04/final-verify/signed/b2-recheck.json) 与实际工作树。基准 `696d7da`，暂存区为空，13 项工作区输入含 5 项未跟踪工件。四份源码、Release 渲染库 `85166e15d5bf` 和正式程序 `ba8f1e519340` 均匹配。核过 A 各轮 129、182、214 项和 B 各轮 26、78、83 项登记材料。Debug 和 Release 各 426 项构建清单、各 381 份 Shader 包及 729 项长测输入一致。保留 B 签收时的问题单与任务原件。[交接对账](../../../../build/artifacts/d17-t04/final-verify/signed-intake.json) · [最终验证清单](../../../../build/artifacts/d17-t04/final-verify/final-verification.json)

| 验证维度 | 结论 |
| --- | --- |
| 完整性 | 初次检查为 16/19。实施、整改、B 独立审查和签收完成。余下三项依序为 7.1 登记本次验证、7.2 同步并核对主规格、7.3 归档与恢复问题单。 |
| 正确性 | 4/4 项新增需求、8/8 个场景有对应实现和原生证据。三项 P1 关闭，无遗漏场景。 |
| 一致性 | 对照设计的连续操作、独立 View、资源所有权、失败退出和候选固定五项决定。复用原有场景提取、设备目录及真实完成协议，未改变预算、提交或测试入口。无设计偏差、注释或代码风格待改项。 |

| 需求和场景 | 实现与最终证据 |
| --- | --- |
| 连续编辑、暂停恢复与两路独立历史 | [Runtime/Main.cpp](../../../../Runtime/Main.cpp) 332–622 与 [Runtime/Frame.cpp](../../../../Runtime/Frame.cpp) 996–1152、2326 起。匹配复用[签收长测](#a2-soak)，从原始记录复算 420 个观察点、20 次暂停，2 轮热身后 18 轮 1,214.384 秒，稳定驻留均 55 项、23,722,412 字节、待退 0。用签收程序补跑[其它六种组合](../../../../build/artifacts/d17-t04/v7-combinations.json)，18 个 GPU 样本全部就绪。[双路补验](../../../../build/artifacts/d17-t04/v7-views.log)中 214、217、220 仅主路推进，221 离屏调整尺寸后重建，核过独立 HDR、深度、TAA、SSR 及三槽。 |
| 容量环回、预算与旧代退休 | [StaticGpu.cpp](../../../../Engine/Renderer/Materials/StaticGpu.cpp) 1816–1963、[图池](../../../../Engine/Renderer/RenderGraph/GraphResourcePool.cpp) 297–415、[映射上传](../../../../RHI/OpenGL/Upload.cpp) 165 起及 [Submission.cpp](../../../../RHI/OpenGL/Submission.cpp) 300–367。复算 [CR-003 及原回归](#a2-correction)和 B 四组重放。[容量补验](../../../../build/artifacts/d17-t04/v7-uploadring.log)第 4 笔跳采，5 复用 1 的查询。64 MiB 块忙时保留，空闲超 1 字节拒绝，原块同偏移两次 1 MiB 读回全 53、全 171。48 字节图池区分在途、出口保留及空池 47 字节硬限，票据 7 复用 6 的纹理。 |
| 图拒绝、实发前缀及资产与 Shader 候选恢复 | [帧执行](../../../../Runtime/Frame.cpp) 901、1734、2069、2748–2776。[双路回执](../../../../build/artifacts/d17-t04/v7-views.log)中 222 只呈现安全 UI。224 实发一次 Draw 后拒绝，无交换，前缀完成，225 两路均从 223 继续。[候选补验](../../../../build/artifacts/d17-t04/v7-replace.log)在 738 拒绝坏模型，740 确认前仍取旧色，749 已采用新版。片元第 36 行编译失败后 753 仍保留有效颜色，789 变色，829 恢复。839 确认旧 CPU 引用到期且待退为零。 |
| 在途关闭、分段回滚与同进程再建 | [Runtime/Main.cpp](../../../../Runtime/Main.cpp) 732–746、858–879，[宿主](../../../../Platform/DeviceHost.cpp) 308 起和 [OpenGL 收拢](../../../../RHI/OpenGL/Submission.cpp) 414–565。[生命周期补验](../../../../build/artifacts/d17-t04/v7-lifecycle.log)覆盖[原清单](#shutdown-replay)的 27 组及 27 次同进程正常对照。关闭批准时提交 1 与文件提交均在途，[文件](../../../../build/d17-t04/bin/V7Lifecycle/Assets/Scenes/Commit.scene.json)落地、文档合流、回调恢复和原生清理均先于窗口销毁。轮询与等待故障各收拢一次，完成值均保持 0。context 不可用时停止监测范围内的原生删除。[预期故障诊断](../../../../build/artifacts/d17-t04/v7-lifecycle.err) |

最终补验使用工作包下独立的 V7 输出。仓库根以 `python -B` 执行 [close_native.py](../../../../build/d17-t04/close_native.py) 和 [close_delivery.py](../../../../build/d17-t04/close_delivery.py)，分别由签收的输入重建双路、换版、容量与生命周期观测副本，六种组合直接用正式 Release 程序。按原方法保留故障注入、额外读回及非阻塞完成观察的差异。[复算入口](../../../../build/d17-t04/close_verify.py)检查各次回执与长测原始数据。验收限 Windows x64、Intel RaptorLake-S Mobile、OpenGL 4.6 Core、驱动 32.0.101.6129。未将受控故障扩展为自然设备重置，未声明其它设备完整覆盖、部署包或性能收益。所有必需场景具备对应证据，停止扩大原生检查。

<a id="spec-sync"></a>
## 7.2 主规格同步

仅向 [project-baseline](../../../specs/project-baseline/spec.md) 追加 4 项需求和 8 个场景。原 Purpose 与 11 项需求、24 个场景逐字节保留。同步后合计 15 项需求、32 个场景，新增正文与已签收增量逐项一致。52 份主规格严格校验全部通过。[同步对账](../../../../build/artifacts/d17-t04/final-verify/spec-sync.json) · [严格校验](../../../../build/artifacts/d17-t04/final-verify/spec-validation.json)

<a id="archive-closeout"></a>
## 7.3 归档收尾

2026-12-12，A 首审建议 X 档（当时映射为 GPT-6.2 Astra，`xhigh`），维护者确认 B 使用 X 档（GPT-6.3 Astra，`xhigh`）。独立首审及两次复核分别覆盖完整文件职责、接口、流程和整改差异。B 已确认 CR-001 实体代、CR-002 外置纹理、CR-003 局部基点三项 P1 全部关闭，代码正确性和注释可读性均通过。[签收阅读副本](review-signed.md) · [签收原件](../../../../build/artifacts/d17-t04/final-verify/signed/review-signed-original.md) · [B 签收时任务原件](../../../../build/artifacts/d17-t04/final-verify/signed/tasks-signed-original.md)

主规格已在 7.2 同步。归档前 53 项严格校验通过，唯一未完成项是包含归档后核对的 7.3。使用 OpenSpec 1.13.2 归档时跳过重复写入主规格。六份工件在移动前后逐字节相同。随后把相对链接调整到归档目录，历史问题单链接指向签收阅读副本。开发计划进入 [D17-T05](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d17-t05)，D17 阶段出口仍待完成。[归档前校验](../../../../build/artifacts/d17-t04/final-verify/pre-archive-validate.json) · [归档回执](../../../../build/artifacts/d17-t04/final-verify/openspec-archive.json) · [工件对账](../../../../build/artifacts/d17-t04/final-verify/archive-move.json) · [当前阶段](../../../../Docs/Developments/Developments.md#current-stage)

问题单已在归档、签收留存和链接核对后按模板逐字节恢复。19/19 项完成，活动列表为空，归档后 52 份主规格严格校验通过。 [模板对账](../../../../build/artifacts/d17-t04/final-verify/ledger-reset.json) · [活动列表](../../../../build/artifacts/d17-t04/final-verify/active.json) · [归档后校验](../../../../build/artifacts/d17-t04/final-verify/post-archive-validate.json)
