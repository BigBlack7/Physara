# Tasks

## 1. v1 场景和主 View 字段往返

- [x] 1.1 依据设计中的字段表对齐 v1 读写与 Scene 领域校验，修正可复现的遗漏。用同一份有独立预期的组合场景 Save As 并重开，以实体 ID 与 Primitive 槽逐项比对持久化及有效值。夹具合计覆盖实例层级及删除结果、网格标志、三类灯、两类投影、每种已支持的材质字段与纹理槽，以及环境与雾。独立实例分布合法材质配方，区分继承、显式零或 false、有限／无限、外置图及源槽采样编辑。核对依赖文件哈希和场景编码内的相对路径。 [字段表](design.md#1-沿现有领域记录补齐-v1-往返) · [文档增量](specs/scene-document-persistence/spec.md)
- [x] 1.2 沿现有 `physicalCamera` 契约核对主 View 的全部持久请求及其默认值。保存非默认组合，比较文件值、重开后的类型化请求和首个匹配已接受结果，区分请求、实际旁路和 GPU 待就绪。至少一次使用实体相机，随后切到保存的导航，再各改一项 Scene 与主 View、保存重开，核对修改及其余字段。用一份已发布的 v1 旧输入核对省略字段的默认读取和可再保存。随本组更新 `Docs/Build.md` 的 v1 及主 View 字段说明。 [旧版参考场景](../../../../Assets/Scenes/ForwardReference.scene.json) · [构建与操作](../../../../Docs/Build.md)

## 2. 项目根引用与真实文件边界

- [x] 2.1 在既有 SaveSnapshot 路径中校验外置纹理和环境能从项目根定位，复用模型实际依赖的固定版本核对。对快照中仍存活而磁盘已缺失的外置纹理和环境各取代表例，分别经 Save 或 Save As 核对失败指向具体来源，检查旧文件字节、当前路径、保存基线及活动版本。修复后确认保存和重开。对 T01 模型源冲突使用匹配的既有证据，保存路径改动时复播一次未采用候选拒绝及实际采用后可重开的案例。 [D16-T01 签收验证](../2026-12-07-complete-editor-asset-lifecycle/tasks.md#a-final-verify)
- [x] 2.2 从非项目当前目录及场景子目录走普通入口，核对版本、坏引用、逻辑／实际位置越界及必要资产失败的拒绝边界。以不同拒绝阶段的代表输入证明未知版本、悬空相机或实体引用和缺失／不可解码资产均保留已打开的 Scene、View、路径、选择、历史与未保存修改。复用相同输入的独立目录、结构预算及 T01 冷／热资产证据，补查本轮新路径受实际目录联接约束的分支。 [既有 v1 验证](../2026-11-16-add-static-scene-documents/tasks.md#a-local-verification) · [文件接口](../../../../Engine/Core/ResourceIO.hpp)

## 3. Close Scene 与文档动作串行化

- [x] 3.1 将 File 菜单、文件面板、会话替换意图和空文档安装接入 Close Scene。由同一工作区操作检查干净关闭、脏关闭的取消与放弃、未命名文档 Save and Continue 的目标提示及实际成功后关闭。比较 Scene 身份、路径、两个保存版本、View 请求、布局、选择、历史与关联的文件诊断。重开已保存路径后继续编辑。把实际菜单入口、关闭结果和未保存提示写入 `Docs/Build.md`。 [工作区文档合同](specs/scene-document-persistence/spec.md) · [编辑状态退役](specs/editor-domain-edits/spec.md)
- [x] 3.2 收拢直接替换与保存后继续的资格判断，保持保存快照与后续编辑独立。分别推进一项快照捕获后的 Scene 编辑和一项 View 编辑，验证成功另存只登记捕获的版本与路径、实际落盘值可重开、继续关闭仍待处理。对现存目标构造一个可达的原生提交失败或提交前取消，验证原字节、路径和保存基线有效。另一个提交边界分支沿已有证据，触及其实现时复播对应分支。 [安全写入与继续设计](design.md#3-复用单文档准入继续和退役路径) · [既有文件回执](../2026-11-16-add-static-scene-documents/tasks.md#a-local-verification)
- [x] 3.3 核对 Open 冻结期间第二个文件动作与文档重放失去资格，UI、布局和取消仍可用。用受控时序分别见证取消后晚到的 Open 候选及 Close Scene 成功后晚到的待实例化结果，确认它们失去发布资格且共享 Asset 消费者仍取得结果。沿 Runtime 停机入口核对在途作业的取消或提交收拢，验证真实文件结果以及销毁后的发布隔离。 [会话合同](specs/editor-domain-edits/spec.md) · [受控退出](../../../../Docs/Architecture.md#shutdown)

## 4. 本机工作区布局

- [x] 4.1 复用 ImGui 设置恢复并保存主窗口停靠。使用隔离本机设置位置，通过实际工作区拆分并停靠面板，正常退出，再从另一当前目录启动。比较恢复前后的父停靠节点、标签组和可用面板，核对新会话独立的选择、显隐缺省、历史和空场景。手动重开刚保存的场景确认布局、场景文件键和文档路径各归其 owner。记录实际布局文件位置及生效时机。 [布局增量](specs/editor-session-input/spec.md) · [产品操作文档](../../../../Docs/Build.md)
- [x] 4.2 验证缺失布局的首次启动及一次本机布局写入失败。检查可继续使用缺省工作区，未完成替换保留已存在的布局文件，已保存场景及 Dirty 判定按文件回执，不受本机布局失败影响。随本组记录用户可观察的回退行为。 [本机布局设计](design.md#4-在-imgui-接入边界恢复本机停靠布局)

## 5. A 本地集成与交审

- [x] 5.1 用当前输入构建正式 Windows x64 Debug 和 Release `Physara`，通过两种配置的隐藏启动与受控退出。用正式工作区复核保存或另存、关闭、重开、继续编辑和文件失败恢复的跨模块链，依据前四组证据合并同风险检查。记录版本、输入、二进制、实际设备与退出结果，区分已运行、复用与未覆盖的检查。开发验证用资源、日志及临时工程放入 `build/d16-t02/`。每项改变的合同均有代表性证据且通过严格 OpenSpec、使用文档链接和差异检查后结束本地验证。 [构建说明](../../../../Docs/Build.md) · [验证范围](../../../../.agents/skills/physara-verification/SKILL.md)
- [x] 5.2 A 完成本地检查后，在活页问题单登记基准提交、影响文件及本轮 diff、复核所需夹具／程序和产物、实际命令和限制。依据文件替换、Scene/View 快照与本机 UI 状态隔离的实际影响给出 B 审查档位建议及理由。后续审查项交由各自会话完成。 [当前问题单](review-signed.md) · [B 档位](../../../../Docs/Developments/AgentModels.md#review-tier)

## 6. 独立审查、整改与复核

- [x] 6.1 B 按变更、直接消费者及对应证据独立审查，核对 v1 兼容、文件真实失败、关闭时的迟到工作和本机布局隔离。补齐本轮第一方文件的职责、接口与流程注释，在活页登记稳定 CR、覆盖、证据和实际配置或待确认状态。 [独立审查与注释](../../../../.agents/skills/physara-review/SKILL.md)
  - 2026-12-07 B 首审登记 CR-001 至 CR-006，待 A 整改。两次原生工作区运行记录了数值读取、导入诊断退役、长路径诊断和缺省停靠的实际结果；操作说明另有一处路径错误。实际审查配置待维护者确认。 [当前问题单](review-signed.md) · [缺失布局对照](../../../../build/d16-t02/b-review/fresh-profile.log) · [残缺布局](../../../../build/d16-t02/b-review/partial-profile.log)
- [x] 6.2 A 按同一问题单的 CR 整改，使用区分错误结果的定向复现与回归证据自检，提交可复核版本，注明不适用项并勾选 A 的任务。 [A 首轮整改](#a-correction-1) · [A 第二轮整改](#a-correction-2)
- [x] 6.3 B 复核整改与最终注释，独立签收实际版本、有效证据和可读性。仍有问题时沿原 CR 编号往返至验收。 [交接责任](../../../../AGENTS.md#review-loop)

## 7. A 最终验证、同步与归档

- [x] 7.1 B 验收后，A 核对签收版本与实际代码、构建配置、夹具及原生程序身份，复用相同输入的已核验证据，在签收版本上完成最终原生文档及工作区回放。记录实际验证命令、结果、限制及签收信息。 [A 最终验证](#a-final-verify)
- [x] 7.2 最终验证通过后同步三份已验收增量，严格校验主规格并按 OpenSpec 归档。留存签收问题单、建议与实际审查配置、验证证据及限制，更新 D16-T02 状态和下一阶段内工作包引用。归档成功后按模板重置活页问题单。 [归档记录](#archive-closeout) · [当前阶段](../../../../Docs/Developments/Developments.md#current-stage)

<a id="a-local-verification"></a>
## A 本地验证与交审

2026-12-07，Windows x64 的正式 Debug 和 Release 产品均完成构建，并在独立当前目录以 `--hidden --poll-limit=12` 运行后退出 0。两种配置都经正常退出流程写出各自隔离的本机布局。原生验证程序链接本轮正式 Release 库及 Runtime 对象，在 Intel RaptorLake-S Mobile Graphics Controller、OpenGL 4.6.0 Build 32.0.101.6129 下运行。 [构建日志 Release](../../../../build/d16-t02/a-local/release-build.log) · [构建日志 Debug](../../../../build/d16-t02/a-local/debug-build.log) · [运行回执](../../../../build/d16-t02/a-local/native-receipt.json)

| 任务 | 本轮验证 |
| --- | --- |
| 1.1–1.2 | 组合场景逐实体 ID 比较 v1 输出，覆盖两类模型容器、重挂层级和源节点删除结果、三类灯、两类相机、各支持材质覆盖和 17 个纹理槽。核对有效覆盖、环境、零高度衰减及全部主 View 请求，重开后切回导航并继续编辑两个 owner。真实正交帧确认 Forward+ 与 TAA，景深和 SSR 报告正交旁路。已发布的旧 v1 场景在独立资源根下打开、另存和重开。11 份依赖和旧输入的前后 SHA-256 均一致。 |
| 2.1–2.2 | 分别移走活动内容引用的 PNG 与 EXR。Save 和 Save As 均报告来源，保留旧字节、路径、保存基线与活动固定内容。Win32 目录联接实际落在允许目录外时保存被拒。未知版本、悬空相机、缺失环境和词法越界均定位错误，保留旧视图、选择、编辑和历史。实际更换 glTF 外部 buffer 后，新 CpuReady 候选无法代替原固定版本，明确换绑后可保存和重开。D16-T01 的签收记录提供浏览器采用及大小写规则的原生前置证据。 |
| 3.1–3.3 | 程序经正式 File 菜单和模态操作 Close Scene，验证干净关闭、脏关闭取消和放弃、未命名 Save and Continue 及重开。分别在另存快照之后修改 Scene 或 View，回执只确认捕获版本，未自动关闭。实际锁定目标文件使 Win32 提交失败，保留旧目标和修改。Open 冻结时另一文件操作和文档 Undo 失去资格，布局动作可用。取消候选、关闭前的待实例化结果和终止后的文件结果均无法发布，共享资产请求继续取得 CPU 版本。 |
| 4.1–4.2 | 从缺失布局启动，通过实际 ImGui 工作区调整停靠。第二进程从不同当前目录恢复同一拆分及标签组，启动仍为空文档，手动打开场景后同一布局可用。锁定旧 ini 使其原生替换失败，原 ini 字节、场景文件和 Dirty 基线均保留，暂存文件已回收。 |

[原生文件与场景回放](../../../../build/d16-t02/a-local/workflow.log) · [第二进程布局回放](../../../../build/d16-t02/a-local/restore.log) · [回放脚本](../../../../build/d16-t02/a-local/RunNative.ps1) · [探针编译入口](../../../../build/d16-t02/a-local/Compile.cmd)

正式构建使用 `cmake --build build --config <Debug|Release> --target Physara --parallel 4`，指定已安装的 Windows SDK 10.0.26100.0。默认沙箱的一次 MSBuild SDK 枚举产生 MSB4184，授权后用原目标和 SDK 完成两种配置。该轮以程序输入触发菜单和停靠，覆盖一台原生设备；手工鼠标操作、其它驱动及后续阶段的完整图形组合未在本轮运行。 [初次 SDK 枚举日志](../../../../build/d16-t02/a-local/release-sdk-sandbox.log)

OpenSpec 1.13.2 严格校验通过本 change 和 50 份主规格。已核对文档链接、锚点和工作区差异。A 建议 B 使用 Y 档，主要风险是文件替换失败、双 owner 回执和本机布局隔离。实际审查配置待维护者确认。 [严格校验](../../../../build/d16-t02/a-local/openspec-change.json) · [主规格校验](../../../../build/d16-t02/a-local/openspec-main.json) · [交审清单](../../../../build/d16-t02/a-local/review-inputs.json) · [当前问题单](review-signed.md)

<a id="a-correction-1"></a>
## A 首轮整改与复核交接

2026-12-07，基准 `895030f44652d2358ea4abb99487cca32f6fdc9e` 加当前工作区，完成 CR-001 至 CR-006 的 A 方自检，各项均适用。保留 B 首审及注释记录，新增触及的场景解码、导入状态与诊断及布局实现交 B 核对职责和失败边界。 [问题单](review-signed.md) · [B 首审快照](../../../../build/d16-t02/a-fix-1/b-first-review.md) · [整改输入与产物清单](../../../../build/d16-t02/a-fix-1/review-inputs.json)

| CR | 整改后的检查 |
| --- | --- |
| CR-001、CR-002 | Open 分别拒绝 `renderScale=1.00000001` 和 `thicknessFactor=-1e-999`、`1e-50`，返回字段路径并保留原活动版本、View、选择与 Undo。合法端点 `1.0` 及显式零、继承 `0.625` 的两种厚度经 Save As 后重开，稀疏字段及有效值一致。 |
| CR-003 | 源文件缺失导致的导入错误与同源版本冲突的恢复项均在同一文档可见。经实际 File 菜单关闭后，空文档的状态中无旧路径、原因或恢复项。挂起导入失去发布资格时，已有共享请求仍以原请求代和有效 CPU 版本完成。 |
| CR-004 | 在合法的 2039 字节 UTF-8 场景路径另存，再移走贴图尝试同一目标。确认实际状态菜单同时保留 `Assets/Textures/Swap/paint.png` 与读取失败原因，目标字节、路径与保存基线有效，活动修改仍待保存。较长的外层路径以带省略标志的文件名显示。 |
| CR-005、CR-006 | 缺失 ini 和只有 Viewport 节标题的 ini 均得到默认主节点。跨当前目录重启恢复已有拆分节点 `146626941 2 1`、标签组及浮动 View Settings 的位置和尺寸。实际配置落在隔离用户目录的 `Physara\imgui.ini`，与操作说明一致。 |

用 SDK 10.0.26100.0 增量构建正式 Debug 和 Release 的 `Physara`，两者在独立当前目录以 `--hidden --poll-limit=12` 正常退出。原生探针以当前 Release 库及 Runtime 对象重链接后运行，在 Intel RaptorLake-S、OpenGL 4.6.0 Build 32.0.101.6129 上实测；同一次回放也覆盖 v1 组合往返与旧版默认值、资源定位、关闭继续、保存期间编辑、实际写入失败和停机收拢。程序驱动 ImGui 输入与停靠。手工鼠标拖拽及其它 GPU/驱动未覆盖。 [Release 构建](../../../../build/d16-t02/a-fix-1/release-build.log) · [Debug 构建](../../../../build/d16-t02/a-fix-1/debug-build.log) · [探针编译](../../../../build/d16-t02/a-fix-1/Compile.cmd) · [回放命令](../../../../build/d16-t02/a-fix-1/RunNative.ps1) · [原生回执](../../../../build/d16-t02/a-fix-1/native-receipt.json)

[场景与菜单回放](../../../../build/d16-t02/a-fix-1/workflow.log) · [有效布局回放](../../../../build/d16-t02/a-fix-1/restore.log) · [残缺布局回放](../../../../build/d16-t02/a-fix-1/partial-profile.log) · [Change 严格校验](../../../../build/d16-t02/a-fix-1/openspec-change.json) · [主规格严格校验](../../../../build/d16-t02/a-fix-1/openspec-main.json)

<a id="b-recheck-1"></a>
## B 第一次整改复核

2026-12-07，CR-001、CR-002、CR-003、CR-004、CR-006 的修正与注释复核通过。CR-005 仍开放。仅含尺寸的 Viewport 记录会错误浮动，仅含显式原点的位置记录会被默认停靠覆盖。B 已在同一问题单记录四组输入及实际 DockId，6.3 待 A 再整改后签收。 [复核问题单](review-signed.md) · [B 原生回放](../../../../build/d16-t02/b-recheck-1/workflow.log) · [布局输入与对照](../../../../build/d16-t02/b-recheck-1/docking-observations.json)

<a id="a-correction-2"></a>
## A 第二轮整改与复核交接

2026-12-07，A 按 CR-005 修正 `GlfwPlatform` 的恢复资格。临时接入 ImGui 的 Window 设置处理器，在数字进入位置记录时保留显式坐标有效性。原生分节、停靠树和其余设置沿用 ImGui，完成读取后还原处理器。记录提供有效位置或有效停靠叶节点即可恢复。悬空的停靠引用随导入清除。CR-001、CR-002、CR-003、CR-004、CR-006 沿用 B 第一次复核证据。 [当前问题单](review-signed.md) · [本轮平台差异](../../../../build/d16-t02/a-fix-2/layout-correction.diff) · [待复核输入](../../../../build/d16-t02/a-fix-2/review-inputs.json)

在隔离用户目录及实际 GLFW 工作区回放 B 的四组输入。仅尺寸的 Viewport 随 Hierarchy 进入默认主节点 `146626941`。仅 `Pos=0,0` 的记录在创建窗口前保留原点，开窗后仍浮动，ImGui 可见区域约束将自动尺寸的小窗口放在 `(0,3)`。显式原点加尺寸保持 `(0,0)` 和 `410×280`，非原点保持 `(168,106)`。缺失 ini、仅节标题和坐标超出表示范围均回到默认停靠，带有效位置的悬空停靠引用回退为浮窗。 [B 原始对照](../../../../build/d16-t02/a-fix-2/b-docking-observations.json) · [原生回执](../../../../build/d16-t02/a-fix-2/native-receipt.json)

使用首轮已登记且 SHA-256 匹配的有效布局，以及删除已停靠 Viewport 的 `Pos` 行的对照，分别重启确认拆分节点 `146626941 2 1`、标签组与浮窗。重开场景及原生布局替换失败后，场景、ini 原字节和保存状态仍有效。SDK 10.0.26100.0 增量构建正式 Debug、Release 并以 `--hidden --poll-limit=12` 正常退出。回放以当前 Release 链接输入在 Intel RaptorLake-S、OpenGL 4.6.0 Build 32.0.101.6129 运行，由程序驱动工作区。此次运行范围为布局与受控退出，已通过的场景回归依照 B 第一次复核留存。 [完整布局](../../../../build/d16-t02/a-fix-2/restore.log) · [保留停靠关系的对照](../../../../build/d16-t02/a-fix-2/dock-only-restore.log) · [编译入口](../../../../build/d16-t02/a-fix-2/Compile.cmd) · [回放入口](../../../../build/d16-t02/a-fix-2/RunLayouts.ps1)

[Release 构建](../../../../build/d16-t02/a-fix-2/release-build.log) · [Debug 构建](../../../../build/d16-t02/a-fix-2/debug-build.log) · [Change 严格校验](../../../../build/d16-t02/a-fix-2/openspec-change.json) · [主规格严格校验](../../../../build/d16-t02/a-fix-2/openspec-main.json)

<a id="b-recheck-2"></a>
## B 第二次复核与签收

2026-12-07，B 签收基准 `895030f44652d2358ea4abb99487cca32f6fdc9e` 加清单所列工作区输入。CR-005 的仅尺寸、显式原点、非原点及原点加尺寸四组原生回放均符合预期，完整布局和只依靠有效叶节点的布局均可恢复。其余五项沿用第一次复核。六项问题已关闭，行为和最终注释均通过。A 建议 Y 档，维护者已指定 B 会话，实际模型配置待维护者确认。最终 verify、同步及归档由 A 执行。 [活页结论](review-signed.md) · [签收清单](../../../../build/d16-t02/b-recheck-2/signed-inputs.json) · [B 原生回执及设备](../../../../build/d16-t02/b-recheck-2/native-receipt.json)

<a id="a-final-verify"></a>
## A 最终验证

2026-12-07，原生回放前后核对 `v2.0` 基准 `895030f44652d2358ea4abb99487cca32f6fdc9e`、空暂存区、18 个已跟踪变更文件、7 个 change 输入、2 个正式程序、748 个 Shader 包及登记的链接材料、夹具和 A/B 证据，共 841 个唯一签收文件。与第二轮整改构建的源码比较，B 的最后一处实现文件变更仅补充 `GlfwPlatform.cpp` 的声明注释。复用签收的正式构建和 Shader，以相同 Release 库及 Runtime 对象重编探针。12 份场景依赖和旧输入的哈希与 B 的场景回放相符，执行后仍匹配。 [签收核对](../../../../build/d16-t02/final-verify/signed-intake.json) · [回放后核对](../../../../build/d16-t02/final-verify/signed-after-replay.json) · [探针编译](../../../../build/d16-t02/final-verify/Compile.cmd) · [回放入口](../../../../build/d16-t02/final-verify/RunNative.ps1)

| 验证维度 | 结果 |
| --- | --- |
| 完整性 | 7 条增量需求与 32 个场景均核对实现或已有验收证据。B 已关闭 6 项问题并验收注释。7.1 完成后为 15/16，7.2 负责规格同步及归档收尾。 |
| 正确性 | 以当前签收产物实测 v1 组合场景、文档事务、文件错误及跨进程布局。已有 Undo/Redo 和 Windows 模型别名场景沿前置回放，与当前直接消费者对照。 |
| 一致性 | v1 编解码留在 Editor 文件边界，Scene 与主 View 由其现有所有者管理。文件事务先核对对应版本与实际结果。ImGui 接入管理独立的用户设置，Runtime 依次收拢文档作业和布局写入。 |

| 能力 | 实现及最终证据 |
| --- | --- |
| `scene-document-persistence` | 保存重开覆盖稳定层级、三类灯、两类投影、17 个纹理槽、两种模型容器、材质覆盖、环境、雾及非默认主 View 请求。合法端点和继承值可往返，非法渲染比例与厚度被拒绝。实际帧以票据 879 接受当前正交相机，Forward+ 和 TAA 有效，景深及 SSR 按正交合同旁路。实测缺图、缺 EXR、目录联接越界、2039 字节长目标、固定源冲突与采用、Win32 替换失败和保存期间两个版本独立推进。 [v1 解码](../../../../Editor/Session/SceneDocumentRead.cpp) · [文件事务](../../../../Editor/Session/SceneDocuments.cpp) · [原生场景回放](../../../../build/d16-t02/final-verify/workflow.log) · [模型来源前置验证](../2026-12-07-complete-editor-asset-lifecycle/tasks.md#a-final-verify) |
| `editor-domain-edits` | File 菜单在清理旧文档身份、选择、历史、诊断和实例资格后交付空文档。历史可用于同一文档的继续编辑，取消、迟到文件候选与待实例化导入无法污染新文档，共享资产请求取得原请求代的 CPU 结果。 [会话边界](../../../../Editor/Session/EditorSession.cpp) · [导入意图](../../../../Editor/Session/SceneImport.cpp) · [本轮关闭及导入回放](../../../../build/d16-t02/final-verify/workflow.log) · [Undo/Redo 前置验证](../2026-11-12-establish-editor-commands-and-render-requests/tasks.md#final-verification) · [场景编辑前置验证](../2026-11-17-edit-static-scenes/tasks.md#final-verification) |
| `editor-session-input` | 从不同当前目录恢复同一拆分、标签组和浮窗。缺失、仅节标题及仅尺寸均回到缺省停靠，显式原点以浮窗恢复。真实锁定旧布局时保留旧 ini 和场景文件，当前文档保存判定仍有效。 [布局实现](../../../../Editor/ImGui/GlfwPlatform.cpp) · [完整恢复与写入失败](../../../../build/d16-t02/final-verify/restore.log) · [仅尺寸](../../../../build/d16-t02/final-verify/size-only.log) · [显式原点](../../../../build/d16-t02/final-verify/origin-only.log) · [其它布局对照](../../../../build/d16-t02/b-recheck-2/native-receipt.json) |

正式 Debug、Release 在独立当前目录以 `--hidden --poll-limit=12` 正常退出并写出各自隔离的工作区设置。最终原生回放使用 Windows x64、Intel RaptorLake-S OpenGL 4.6.0 Build 32.0.101.6129 和程序驱动的 ImGui，范围限于本轮工作包。用户手工拖拽及其他 GPU 驱动未覆盖。 [最终回执](../../../../build/d16-t02/final-verify/native-receipt.json) · [同步前严格校验](../../../../build/d16-t02/final-verify/openspec-before-sync.json)

<a id="archive-closeout"></a>
## 规格同步与归档

2026-12-07，同步 `scene-document-persistence`、`editor-domain-edits` 和 `editor-session-input` 三份增量，共修改 6 条需求并追加 1 条工作区布局需求。保留未涉及的场景和需求。OpenSpec 1.13.2 对本 change 和 50 份主规格严格校验通过，逐条比对确认主规格已包含全部增量。 [同步清单](../../../../build/d16-t02/final-verify/spec-sync-plan.json) · [主规格校验](../../../../build/d16-t02/final-verify/openspec-validate-specs.json) · [Change 校验](../../../../build/d16-t02/final-verify/openspec-validate-change.json)

B 签收问题单原件 SHA-256 为 `0a0a9c6490320c4233230bcff90e84e9d8db9ac157e47e58d2d61a9121685a12`。归档阅读副本保留审核正文，相对链接随归档位置更新。归档核对通过后按模板重置活页问题单。开发计划已登记 D16-T02 完成，并指向待提案的 D16-T03。 [签收问题单](review-signed.md) · [签收原件](../../../../build/d16-t02/final-verify/CodeReview.signed.md) · [OpenSpec 归档回执](../../../../build/d16-t02/final-verify/openspec-archive.json) · [开发计划](../../../../Docs/Developments/Developments.md#current-stage)
