# Tasks

## 1. 图内颜色传输与范围授权

- [x] 1.1 在现有 Graphics 即时录制中接通受支持的 RGBA16F 二维 mip 生成。复用真实格式能力、`UseTexture` 和逐级 blit。用一个 OpenGL 定向用例验证合法授权的非均匀过滤结果，以少一个目的级的权限和已初始化哨兵确认 Release 同样在首次 blit 前拒绝。抽查一项原有 Automatic 或 Explicit 生成，核对直接路径和后继状态。 [传输增量](specs/opengl-immediate-transfer/spec.md)
- [x] 1.2 用复制基础级、生成后续级、精确采样的图检查版本、读写范围、最终绑定及错误出口。以实际读取未生成 mip 的对照核对编译拒绝，同色采样与附件写入的冲突核对既有检查证据。复用 1.1 的原生用例，通过实际取样和对应提交后的读回，验证传输后的采样及诊断失败时已发前缀的保活。 [图执行增量](specs/render-graph-execution/spec.md)

## 2. 三路径共享的预曝光背景

- [x] 2.1 在 `ForwardFrame` 组图的共享天空后、Blend 前接入只读背景输出，沿冻结 View 取得有效矩形、曝光和层级。复制与生成各声明所用版本和范围。检查 1×1 只保留复制、只读 mip 0 时可裁剪生成，且有无 Blend 时实际最终工作色、配对 D32 和阶段身份仍正确。 [共享设计](design.md#1-在共享天空后建立只读的图内输出)
- [x] 2.2 用同一小型场景走 Forward、Forward+ 和 Deferred 的正式背景生产者，采样并读回。复用 D13-T01 有可辨不透明面、背景和叠色的输入或参考像素，加入最少的扩展色、非对称天空或发射标样，区分遮挡、远平面和无天空底色，并以同一环境独立检查仅天空可见的交付。固定奇数尺寸及非零有效渲染偏移，使留边和显示尺寸区别于输入，核对 mip 0 精确复制及至少一个非零中间级和最末级的独立过滤预期。对同一配置做 +1 EV 比较，记录预先选定的容差、可表示超白样点及最终 HDR/D32 对照。 [背景增量](specs/static-forward-rendering/spec.md) · [D13-T01 签收证据](../2026-11-29-add-sorted-alpha-blend/tasks.md#final-verification)

## 3. View 需求、预算与资源退休

- [x] 3.1 让各路候选只在正常 Physical Lighting 的显式背景需求下声明图局部输出，沿原路径选择交付。编译对比缺省需求、声明但采样无存活出口及一个存活采样 Pass 的计划，记录 Pass、实际槽和字节。确认仅表面或诊断仍沿现有准备合同，普通 Blend 无背景分配，当前图无新增时域历史。 [View 准备增量](specs/view-preparation/spec.md)
- [x] 3.2 用两路 View 的一次组合回放，保留第一个已接受提交的在途背景，再使该路隐藏并按新布局及曝光恢复。另一路以与在途旧链相容的描述请求储存，检查两路各自的采样色、源矩形、槽身份、实际接受和完成票据。用一次真实容量拒绝对照确认失败保持上一接受结果。确认真正完成并释放持有后兼容槽才可再借出，重试按当前输入取得新结果。 [寿命设计](design.md#4-以存活图槽准入以真实完成释放)

## 4. A 本地集成检查与交接

- [x] 4.1 构建 Windows x64 受影响目标并走正式应用的现有隐藏启动检查。前述用例共用一套实际 OpenGL 验证夹具，先取覆盖权限拒绝的 Release 证据，再按 Debug 编译、设备诊断与运行差异补对应检查。开发夹具、Shader、脚本与日志仅放在 `build/d13-t02/`。记录实际命令、驱动、配置、输入和产物身份、图计划、票据及数值结果。同合同且输入匹配的已签收项按来源复用，已覆盖各独立风险后停止扩大矩阵。 [A 本地验证](#a-local-verification)
- [x] 4.2 A 完成本地检查后，在当前问题单登记基准提交、实际差异及未跟踪输入、验证入口、结果和限制。按 mip 范围授权、双 View 在途寿命及失败恢复的实际复核难度建议 B 的 X/Y/Z 档位，写明理由和模型映射，交由维护者调度。 [交审记录](#a-handoff) · [当前问题单](../../../../build/d13-t02/final/review-signed.md) · [模型分级](../../../../Docs/Developments/AgentModels.md#review-tier)

## 5. 独立审查、整改与签收

- [x] 5.1 B 独立核对同一工作树的代码、直接消费者、原生授权、背景数值和票据证据。完善本轮相关完整第一方文件的注释，在问题单记录实际配置、覆盖、结论与稳定 CR 编号。 [B 首审与 CR-001、CR-002](../../../../build/d13-t02/final/review-signed.md#问题与整改)
- [x] 5.2 A 按正式发现整改并回放受影响的最小对照，记录逐项结果和待复核输入。无整改项时据 B 记录注明不适用。A 只登记自身整改、自检结果。 [A 首轮整改](#a-correction-1) · [A 第二轮整改](#a-correction-2)
- [x] 5.3 B 独立复核实际修正和相应回归，更新关联注释并确认最终工作树、核验输入、验收和注释覆盖。只有 B 关闭其条目，未满足的项保留并进入下一轮。 [独立审查闭环](../../../../AGENTS.md#review-loop) · [B 首轮整改复核](#b-recheck-1) · [B 最终签收](#b-recheck-2)

## 6. 最终验证、规格同步与归档

- [x] 6.1 B 最终签收后，A 核对签收源码、相关差异、新增文件、验证夹具与可重放产物。完成签收输入对应的原生最终 verify，重点复核同图采样、确切 mip 权限和恢复票据。记录实跑和可复用证据，必要检查缺失时保持待验收。 [A 最终验证](#final-verification)
- [x] 6.2 A 将建议及实际审查配置、CR 摘要、注释覆盖、最终验证和限制写入本任务清单，留存签收问题单及证据。用 OpenSpec 严格校验并同步四份增量后归档，核对链接和开发计划状态。成功后依空模板重置当前问题单，更新 D13-T03 前置。 [工作包](../../../../Docs/Developments/D12-D13-Materials.md#d13-t02) · [归档记录](#archive-closeout)

<a id="a-local-verification"></a>
## A 本地验证

2026-11-29，Windows x64/MSVC Debug、Release 均构建正式 `Physara` 目标并通过 `--hidden --poll-limit=3`。两配置均运行原生图录制检查，Release 另完成三路径和双 View 回放。设备为 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0 驱动 32.0.101.6129，验证范围为该设备的单样本配置。 [Release 构建](../../../../build/d13-t02/build-Release.log) · [Debug 构建](../../../../build/d13-t02/build-Debug.log) · [Release 退出码](../../../../build/d13-t02/run-Release.log) · [Debug 退出码](../../../../build/d13-t02/run-Debug.log)

| 任务 | 实际结果 |
|---|---|
| 1.1–1.2 图授权与错误 | 图内逐级 Shader 读回 mip 1 的 (0, 2, 4, 6) 和 mip 2 的 (3)。去掉目的 mip 2 的权限后原生生成返回范围诊断，两个目的级的 RGBA 哨兵均保持 `(9,8,7,1)`。失败图无接受票据，已发基础复制随原包退休。Automatic 回放再次得到 (3)。未定义 mip 在声明时拒绝，图无法封存。相同颜色范围的反馈拒绝复用 D05-T02 已验收的图编译检查。 [Release 原生回放](../../../../build/d13-t02/native-Release.log) · [Debug 原生回放](../../../../build/d13-t02/native-Debug.log) · [D05-T02 反馈检查](../2026-11-14-compile-render-graph-plan/tasks.md) |
| 2.1–2.2 生产版本与数值 | 三路径逐像素比对透明前工作色和 mip 0，验证远平面、MASK 孔、扩展发射、透明合成及配对 D32。离屏有效矩形为带偏移的 105×105。以独立线性过滤对照比较实际采样的中间级与末级，最大误差 0.0036304，容差 0.006。仅天空回放的前级和最末级均随 +1 EV 从 (2) 变为 (4)。无天空时沿用底色。1×1 只有基础复制，物理槽为 8 B。 [三路径与曝光回放](../../../../build/d13-t02/scene-Release.log) |
| 3.1–3.2 活性与寿命 | 缺省与死分支均为 4 个槽、9,451,056 B，实际只读 mip 0 时保留复制并裁剪生成。诊断正常交付，显式表面请求与折射背景的冲突被拒绝。隐藏时仍在途的离屏背景未被相同描述的主路借出，随后从票据 30 恢复到 32。真实瞬态容量拒绝保留票据 33，恢复后两路取得 35。原生精确额度对照的 336 B、4 个槽在提交 1 未完成时拒绝重借，完成后于提交 2 复用相同对象。 [View 回放](../../../../build/d13-t02/scene-Release.log) · [原生池回放](../../../../build/d13-t02/native-Release.log) |

三路径场景复用 D13-T01 签收的夹具输入。验证脚本为当前 Runtime 生成隔离副本，仅增加显式背景需求、图内取样和证据采集，Renderer、RenderGraph、RHI 均链接本轮正式库。取样结果经公开 StagingTexture、提交和 Event 完成后读取。原工作色与 D32 的对照另沿用签收夹具的已接受资源观测。 [本地复现入口](../../../../build/d13-t02/Prepare.py) · [编译入口](../../../../build/d13-t02/Compile.ps1) · [运行入口](../../../../build/d13-t02/Run.ps1) · [D13-T01 验收证据](../2026-11-29-add-sorted-alpha-blend/tasks.md#final-verification)

<a id="a-handoff"></a>
## A 交审

建议 B 采用 X 档，GPT-6.2 Astra `xhigh`。复核需把每个 mip 的授权、原生拒绝后的前缀退休、双 View 输出票据和图池再借出对应到同一组实际输入与回放。维护者调度，B 在问题单登记实际配置及结论。 [当前问题单](../../../../build/d13-t02/final/review-signed.md) · [输入和产物清单](../../../../build/d13-t02/handoff.json) · [模型分级](../../../../Docs/Developments/AgentModels.md#review-tier)

<a id="a-correction-1"></a>
## A 首轮整改

2026-11-29，A 纳入 B 首审注释，整改 CR-001 和 CR-002。正式 `Physara` 目标在 Windows x64/MSVC Debug、Release 构建并通过 `--hidden --poll-limit=3`。两配置均完成深度预览和帧槽回放，Release 另完成原生授权、池寿命与三路径场景回归。实际设备为 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0 驱动 32.0.101.6129，回放使用单样本。 [Debug 构建](../../../../build/d13-t02/a-correction-1/build-Debug.log) · [Release 构建](../../../../build/d13-t02/a-correction-1/build-Release.log) · [Debug 退出码](../../../../build/d13-t02/a-correction-1/run-Debug.log) · [Release 退出码](../../../../build/d13-t02/a-correction-1/run-Release.log)

| 问题 | 整改与实测 |
|---|---|
| CR-001 | 以存活计划准入。编译或池容量拒绝时，先销毁候选，再沿用冻结的 View 准备，为预览选择容量占位并重新组图。7 对象上限下，无背景与无存活读者均保留实际预览采样，各为 5 槽、11,813,808 B。背景有读者时，实测图池和编译两类限制均只能移除预览。双 View 编译限额对照由 18,060,480 B 降至 15,697,728 B，背景采样保留，两路从前次票据 10 前进到票据 11。Release 原生对照确认在途容量拒绝和真正完成后再借。 [Debug 预览](../../../../build/d13-t02/a-correction-1/preview-Debug.log) · [Release 预览](../../../../build/d13-t02/a-correction-1/preview-Release.log) · [Release 原生](../../../../build/d13-t02/a-correction-1/native-Release.log) |
| CR-002 | 安全复位清空需求，组图和 CPU 预留共用本轮的 View 选择。覆盖每个帧槽后隐藏离屏 View，两种前史的当前场景估算均为 8,448 B，均包含一笔当前上传。离屏恢复时为 9,216 B，扣除各自上传估算后增加 512 B，复制和 mip 生成各执行一次，背景可采样，两路取得票据 10。 [Debug 帧槽](../../../../build/d13-t02/a-correction-1/slot-Debug.log) · [Release 帧槽](../../../../build/d13-t02/a-correction-1/slot-Release.log) · [Release 三路径场景](../../../../build/d13-t02/a-correction-1/scene-Release.log) |

Debug 整改中间版本的正式程序在首帧 `WriteTexture` 调用进入 Intel OpenGL 驱动时耗尽线程栈。将编译与图池拒绝的诊断正文放入实际拒绝分支调用的函数后，以同一构建设置复测通过。 [溢出栈](../../../../build/d13-t02/a-correction-1/stack-Debug.log) · [修正后同入口退出码](../../../../build/d13-t02/a-correction-1/stack-Debug-after.log)

夹具在活动 Runtime 和 Workspace 的隔离副本中接入显式背景需求、实际预览布局及观测。各路径、图池与 RHI 使用当前正式库。附加取样目标由夹具持有，独立于场景图池。 [准备](../../../../build/d13-t02/a-correction-1/Prepare.py) · [编译](../../../../build/d13-t02/a-correction-1/Compile.ps1) · [运行](../../../../build/d13-t02/a-correction-1/Run.ps1) · [待复核输入与产物](../../../../build/d13-t02/a-correction-1/handoff.json) · [当前问题单](../../../../build/d13-t02/final/review-signed.md)

<a id="b-recheck-1"></a>
## B 首轮整改复核

2026-11-29，B 核对 A 的整改输入，在同一 Intel OpenGL 4.6 设备上独立重跑 Debug 和 Release。无背景与背景读者被裁剪时，实际深度预览均交付；离屏路隐藏后，两种前史的当前场景预留同为 8,448 B。CR-001、CR-002 已关闭。 [B 预览回放](../../../../build/d13-t02/b-recheck-1/preview-Release.log) · [B 帧槽回放](../../../../build/d13-t02/b-recheck-1/slot-Release.log)

新增 CR-003。B 在 Release 先触发带预览图的编译字节限制，再触发去掉预览后的图池硬限制。安全 UI 保留旧 View 票据，帧诊断却只留下第二次拒绝。5.3 等待 A 修正首错传递后继续复核。 [两次拒绝与帧诊断](../../../../build/d13-t02/b-recheck-1/double-rejection.log) · [问题单](../../../../build/d13-t02/final/review-signed.md#问题与整改)

<a id="a-correction-2"></a>
## A 第二轮整改

2026-11-29，A 纳入 B 的复核注释并整改 CR-003。Windows x64/MSVC Debug、Release 正式构建与 `--hidden --poll-limit=3` 均通过。两种配置在 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0 驱动 32.0.101.6129 的单样本环境回放了帧诊断、预览和帧槽。三路径数值、原生 mip 授权与池寿命引用既有证据。 [Debug 构建](../../../../build/d13-t02/a-correction-2/build-Debug.log) · [Release 构建](../../../../build/d13-t02/a-correction-2/build-Release.log) · [Debug 退出码](../../../../build/d13-t02/a-correction-2/run-Debug.log) · [Release 退出码](../../../../build/d13-t02/a-correction-2/run-Release.log) · [B 已复核范围](#b-recheck-1)

预览容量拒绝保留阶段和资源定位。后继候选也失败时，Runtime 将两次错误按发生顺序送入现有帧诊断。保留首错正文，后续原因追加到同一份有界摘要。沿用 B 的 16,000,000 B 编译上限和 15,000,000 B 图池上限，第一张图在 `Surface preview color` 编译拒绝，移除预览后仍需 15,304,512 B 并被图池拒绝。下一次绘制中，帧状态收到编译主错和图池附加原因，诊断环恰有两条对应错误。安全 UI 保留票据 3，恢复正常场景和预览时接受票据 5。 [Debug 帧诊断](../../../../build/d13-t02/a-correction-2/diagnostic-Debug.log) · [Release 帧诊断](../../../../build/d13-t02/a-correction-2/diagnostic-Release.log)

再限制独立安全图的颜色附件数，使 `Window clear` 编译拒绝。帧取消后仍保留旧票据 6 和首个编译主错，安全图错误追加在图池拒绝之后。诊断环有三条顺序一致的错误，解除限额后接受票据 7。两组恢复均清空当帧图压力，并在帧状态中保留历史正文。仅移除预览即可交付的对照仍接受新场景，使用容量占位反馈预览状态，帧诊断环无新增准入错误。 [Debug 预览](../../../../build/d13-t02/a-correction-2/preview-Debug.log) · [Release 预览](../../../../build/d13-t02/a-correction-2/preview-Release.log)

夹具沿用首轮图内取样和预览布局。仅在隔离的 Runtime 与 Workspace 副本配置验证用限额并读取真实帧状态，场景、图池和 RHI 链接正式构建的库。 [准备](../../../../build/d13-t02/a-correction-2/Prepare.py) · [编译](../../../../build/d13-t02/a-correction-2/Compile.ps1) · [回放](../../../../build/d13-t02/a-correction-2/Run.ps1) · [待复核输入与产物](../../../../build/d13-t02/a-correction-2/handoff.json)

<a id="b-recheck-2"></a>
## B 第二轮复核与签收

2026-11-29，B 完成 CR-003 复核，CR-001 至 CR-003 全部关闭，代码和注释验收通过。基准为 `v2.0` 的 `a2895a7487fad9b842bcb411614b52442661d3cf` 加本轮签收工作树。A 建议 X 档，维护者指定独立 B 会话，实际档位、模型子型号与推理级别未获确认。 [签收问题单](../../../../build/d13-t02/final/review-signed.md#本轮验收与留存) · [签收输入](../../../../build/d13-t02/b-recheck-2/signed-inputs.json)

| B 实跑项 | 结果 |
|---|---|
| Debug / Release 连续拒绝与恢复 | 编译拒绝保留预览资源定位，图池拒绝成为附加原因。安全 UI 成功时旧 View 票据保持 3，恢复至 5。安全 UI 也被拒时，第三条错误定位到 `Window clear`，旧票据保持 6，恢复至 7。下一次正常 UI 仍可读取原诊断，日志条数保持稳定。 [Debug](../../../../build/d13-t02/b-recheck-2/diagnostic-Debug.log) · [Release](../../../../build/d13-t02/b-recheck-2/diagnostic-Release.log) |
| Debug / Release 正常预览退路与帧槽 | 去掉预览后两路场景同次接受票据 11，存活背景仍可采样。离屏隐藏后两种前史均预留 8,448 B，恢复后复制与 mip 生成各执行一次。 [Debug 预览](../../../../build/d13-t02/b-recheck-2/preview-Debug.log) · [Release 预览](../../../../build/d13-t02/b-recheck-2/preview-Release.log) · [Debug 帧槽](../../../../build/d13-t02/b-recheck-2/slot-Debug.log) · [Release 帧槽](../../../../build/d13-t02/b-recheck-2/slot-Release.log) |
| 当前正式程序与 Release 渲染回归 | 两种配置均通过隐藏启动。Release 三路径 HDR 和 D32 对照通过，mip 最大误差 0.0036304，容差 0.006。省略目的 mip 权限时两个哨兵保持原值，成功对照在真实完成后重借同一对象。 [Debug 启动](../../../../build/d13-t02/b-recheck-2/hidden-Debug.log) · [Release 启动](../../../../build/d13-t02/b-recheck-2/hidden-Release.log) · [三路径](../../../../build/d13-t02/b-recheck-2/scene-Release.log) · [原生传输](../../../../build/d13-t02/b-recheck-2/native-Release.log) |

验证范围为 Windows x64、Intel OpenGL 4.6 驱动 32.0.101.6129 的单样本配置。本轮签收完成任务 5.3，任务 6.1、6.2 由 A 接续。

<a id="final-verification"></a>
## A 最终验证

2026-11-29，A 核对 B 签收清单中的 387 项 SHA-256。包括 20 项工作区文件、Debug 和 Release 各 158 项产物与记录、A 交接 1 项、A 回放输入 40 项和 B 回放记录 10 项。产品源码与 A 第二轮构建输入一致。B 签收时的工作区文件及两种配置的正式程序和夹具按原字节留存。 [B 签收输入](../../../../build/d13-t02/b-recheck-2/signed-inputs.json) · [留存与输入核对](../../../../build/d13-t02/final/signed-input-audit.json)

使用签收的 Windows x64/MSVC Debug、Release 构建产物完成 10 次实际运行。两种配置均通过 `Physara --hidden --poll-limit=3`、帧诊断、预览及帧槽回放。Release 加跑同图原生 mip 和三路径场景。回放前后核对产物、Shader 包、夹具与源码摘要。 [运行入口](../../../../build/d13-t02/final/Run.ps1) · [验证清单](../../../../build/d13-t02/final/verification-manifest.json) · [Debug 退出码](../../../../build/d13-t02/final/run-Debug.log) · [Release 退出码](../../../../build/d13-t02/final/run-Release.log)

| 能力与覆盖 | 实现和证据 |
|---|---|
| [OpenGL 即时传输](specs/opengl-immediate-transfer/spec.md) · 2 条需求，5 个场景 | 同一 `GenerateMipmaps` 在首个 blit 前核对基础级及所有目的级权限。GraphManaged 实际取样得到 mip 1 的 `(0,2,4,6)` 及 mip 2 的 `(3)`，缺少 mip 2 授权时两个哨兵保留，Automatic 对照得到 `(3)`。cube 偏移、sRGB、混合传输及普通 Draw/上传恢复沿用 D08-T05 的验收证据。 [命令实现](../../../../RHI/OpenGL/CommandListTransfer.cpp#L440) · [原生回放](../../../../build/d13-t02/final/native-Release.log) · [D08-T05](../2026-11-22-complete-opengl-transfer-queries/tasks.md#final-verification) |
| [图执行](specs/render-graph-execution/spec.md) · 1 条需求，5 个场景 | 复制和生成按实际读写范围建立依赖，图内采样获得最新 mip，读取未定义 mip 的对照在执行前拒绝。遗漏权限的失败图未获得票据，已发前缀继续受原包和图池保护。上传、合成、覆写及只读 D32 沿用 D05-T03 的验收证据，Compute 沿用 D08-T04 的验收证据。 [图内生产者](../../../../Engine/Renderer/Paths/Forward.cpp#L2014) · [原生图回放](../../../../build/d13-t02/final/native-Release.log) · [D05-T03](../2026-11-15-execute-render-graph-plan/tasks.md#final-verification) · [D08-T04](../2026-11-21-enable-opengl-compute-synchronization/tasks.md#final-verification) |
| [静态 Forward 渲染](specs/static-forward-rendering/spec.md) · 1 条需求，4 个场景 | Forward、Forward+、Deferred 共用天空后的透明前背景。实际回放覆盖最终 HDR/D32、MASK 孔、远平面和底色。105×105 偏移矩形的 mip 最大误差为 0.0036304，低于 0.006 容差。1×1 执行一次复制、零次生成，物理槽 8 B。仅天空的基础级和末级均在 +1 EV 后从 2 变为 4。 [共享生产位置](../../../../Engine/Renderer/Paths/Forward.cpp#L2417) · [三路径回放](../../../../build/d13-t02/final/scene-Release.log) |
| [View 准备](specs/view-preparation/spec.md) · 1 条需求，3 个场景 | 无存活读者时背景裁剪，实际深度预览仍采样。同描述的主路无法借用仍在途的离屏槽，离屏改尺寸恢复后接受票据从 28 推进到 30。瞬态容量拒绝保留旧票据 31，恢复后两路同次取得 33。离屏隐藏的两组前史均预留 8,448 B。预览重试和安全 UI 失败按顺序报告诊断，保留旧 View 至正常恢复。 [图池准入](../../../../Engine/Renderer/RenderGraph/GraphResourcePool.cpp#L310) · [三路径回放](../../../../build/d13-t02/final/scene-Release.log) · [预览](../../../../build/d13-t02/final/preview-Release.log) · [帧槽](../../../../build/d13-t02/final/slot-Release.log) · [帧诊断](../../../../build/d13-t02/final/diagnostic-Release.log) |

四项能力的 5 条需求和 17 个场景均有签收实现及本轮回放或既有验收证据。共有生产边界、预曝光取样、图授权和实际完成后的资源退休符合设计。OpenSpec 1.13.2 严格校验通过。实际回放限于 Intel RaptorLake-S Mobile OpenGL 4.6.0 驱动 32.0.101.6129 的单样本配置。图池和安全 UI 容量限额由夹具配置。 [设计](design.md) · [严格校验](../../../../build/d13-t02/final/openspec-change-validation.json) · [B 签收](#b-recheck-2)

<a id="archive-closeout"></a>
## 规格同步与归档

- `static-forward-rendering` 和 `view-preparation` 各新增 1 条需求。`opengl-immediate-transfer` 更新 2 条，`render-graph-execution` 更新 1 条。合并逐条核对签收增量的 17 个场景及保留的既有场景。同步及归档后，45 份主规格均通过 OpenSpec 1.13.2 严格校验。 [合并清单](../../../../build/d13-t02/final/spec-merge-apply.json) · [合并核对](../../../../build/d13-t02/final/spec-merge-check.json) · [归档后校验](../../../../build/d13-t02/final/openspec-post-archive-validation.json)
- 2026-11-29 按 `spec-driven` 归档 `add-refraction-background-mips`。B 验收代码及注释，关闭 CR-001 至 CR-003。A 建议 X 档（GPT-6.2 Astra `xhigh`），B 由维护者指定独立会话，实际档位、模型子型号和推理级别未获确认。签收问题单保留原件和重接归档链接的阅读版。 [归档回执](../../../../build/d13-t02/final/openspec-archive.json) · [签收问题单](../../../../build/d13-t02/final/review-signed.md) · [签收原件](../../../../build/d13-t02/final/signed-source/Docs/CodeReview.md)
- 开发计划登记 D13-T02 验收完成，D13-T03 前置已满足。归档后活动 Change 列表为空。 [当前阶段](../../../../Docs/Developments/Developments.md#current-stage) · [D13-T03](../../../../Docs/Developments/D12-D13-Materials.md#d13-t03) · [活动列表](../../../../build/d13-t02/final/openspec-post-archive-list.json)
- 归档和签收链接核验通过，当前问题单已按模板重置。13 项任务全部完成。 [归档链接核验](../../../../build/d13-t02/final/archive-links-checkpoint.json) · [问题单重置记录](../../../../build/d13-t02/final/review-reset.json)
