# Tasks

仅承接 [I02-D02-T02](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t02) 与[试用 14](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)。提案基准 `v2.0@5e5ef4a`，[D01 整体验收](../2026-12-31-place-project-models-and-assign-assets/tasks.md#d01-acceptance)与 [T01 归档](../2026-12-31-unify-scene-save-workflow/tasks.md#archive-result)已核对。[A1 开发与自检](#a-checks)已完成。见[双项签收](review-signed.md#b2-signoff)、[最终验证](#final-verify)和[归档结果](#archive-result)。按[分工](../../../../Docs/Iteration/Workflow.md#handoff)由各自会话验收后勾选。

沿用 [T01 文件、批次与窗口检查](../2026-12-31-unify-scene-save-workflow/tasks.md#a-checks)的 `files`、`batch`、`panel`、可写副本及[最终回放](../2026-12-31-unify-scene-save-workflow/tasks.md#final-verify)方法。旧证据不能证明内容回返、历史淘汰或旧基线暂时匹配时的关窗安全。按[验证约定](../../../../.agents/skills/physara-verification/SKILL.md)先核对复用条件，区分本次实跑、等效复用、受控时序、缺口和不适用项。新夹具、程序、脚本、隔离设置与证据只放在 `build/I02-D02-T02/`，原件与旧证据只读，正式构建不接入测试开关。

## 1. A · 定义和安装内容基线

- [x] 1.1 按[内容范围](design.md#content)从 v1 快照提取独立保存记录。对照真实文件与恢复值，验证稳定 ID、父级、实体显隐、灯、环境和雾、主 View 相机与请求。用显式同值覆盖与继承、同路径新资源记录与改变模型 sourceVersion 的对照捕捉漏判，确认基线不长期固定模型或图像。
- [x] 1.2 在挂接及[文档安装](design.md#publish)边界建立基线。检查空文档、旧 v1 缺省、相同 ID 不同内容的重开、新建、关闭场景和切根。对照失败或取消的 Open，验证原保存点、路径、选择和历史未被替换，成功才切换身份。核对打开摘要仍指向真实输入。
- [x] 1.3 实现[内容比较与失效](design.md#comparison)，让状态与无放弃授权的替换共用结果。检查重复取状态、只改 View、连续修改 Scene 和取消预览，确认无逐帧全量编码、静止时不重复遍历、无文件访问。基线准备失败须在发布前拒绝，不能确认相等时不得误放行。在[架构分卷](../../../../Docs/Architecture/Scene.md#asset-persistence)说明所有权与比较边界。

## 2. A · 发布保存结果并验证历史回放

- [x] 2.1 从同一 Save / Save As 快照预备待确认内容，只在[有效成功回执](specs/scene-document-persistence/spec.md#requirement-acknowledge-only-the-saved-document-and-operation)到达时更新基线并失效旧比较结果。用真实文件作业控制取回时刻，覆盖同批保存后修改 Scene 或主 View、撤销至旧保存点、改回捕获值，逐行核对[时序表](design.md#authority)的前后状态、活动路径、文件正文、重开结果和操作号。
- [x] 2.2 针对误推进基线，复验同名冲突、固定源不符、写入失败、提交前获准取消及提交后才取消。核对原字节、最近记录、保存点及重试，保留 T01 的目录更新和目标保护。用待取回执停止会话，核对文件实际结算且不再发布。补齐快照、回执和失败路径的接口说明。
- [x] 2.3 按[保存点场景](specs/scene-document-persistence/spec.md#requirement-identify-unsaved-changes-by-persistent-scene-and-main-view-content)验证改灯保存、改曝光、两次撤销和两次重做。检查星号依次消失、出现、消失、出现，版本仍按实际编辑前进。补一次删除绑定相机和撤销，核对恢复的稳定 ID、主 View 引用与失效旧句柄。
- [x] 2.4 验证同深度异值分支、直接改回、越过 64 条历史容量后重新还原，核对内容、Redo 资格与保存点。交错面板显隐、切页、布局、选择、诊断、同值或拒绝、手势取消与一次异步来源编辑，确认仅实际持久化差异影响星号。

## 3. A · 统一工作区、替换与关闭决定

- [x] 3.1 接通顶栏、详情、菜单、快捷键和弹窗。按[改名场景](specs/editor-session-input/spec.md#requirement-keep-hierarchy-interactions-bound-to-their-original-targets)检查先改曝光再改名、逐步撤销重做、Open 冻结和保存期间改名。分别从干净和有差异的文档请求 New、Open、Close Scene、切项目、关闭窗口，核对是否提示、取消后再请求及无授权替换的实际结果。
- [x] 3.2 保留[文件及退出](specs/scene-document-persistence/spec.md#requirement-operate-scene-documents-from-the-product-workspace)和[切项目](specs/scene-document-persistence/spec.md#requirement-replace-the-active-project-only-after-the-document-decision-succeeds)的独立版本检查。对照未改、改后有差异、改后又恢复时的先保存决定，核对原目标、成功保存、跟进次数与拒因。另以过期放弃和覆盖决定、跟进目标失效验证无误写、误换或误退。
- [x] 3.3 保护普通保存乙、撤销至甲、原生关闭先于回执的交错。比较保存成功与失败，取消关闭早于或晚于回执，观察等待提示、旧按下、仍有效的 Cancel、重复关闭、再次编辑和全新退出请求。回归原有 Discard 转 Close 及先保存再退出，核对暂停期间仍推进结果。按实操更新[保存与关闭指南](../../../../Runtime/Runtime.md#edit)和版本保护说明。

## 4. A · 联合自检与交审

- [x] 4.1 按[构建说明](../../../../Docs/Build.md#developer-build)验证受影响的正式 Release 目标。在独立可写项目实操打开参考场景、编辑灯光、另存中文名、继续编辑、撤销、重做、分叉、取消关闭和重开。对照基准与候选的 `Scene status *`、详情、可见选项、窗口是否退出及真实文件。记录命令、输入身份、后端、取图与限制，原件字节不变。受控时序不能代替正式窗口，跨后端整体验收留在 D02。
- [x] 4.2 对照增量逐项登记覆盖，执行差异、链接与严格校验。在[问题单](review-signed.md#handoff)登记基准、候选、相关暂存及未暂存差异、未跟踪输入、消费者、检查入口、证据与限制，按[调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)给出 B 建议档位、模型及原因。更新迭代状态，停在待 B 首审。

<a id="a-checks"></a>
## A1 · 开发与自检

**候选**　`v2.0@5e5ef4a` 上的 A1 工作区，完整路径、差异类别、逐文件 SHA-256 与复测入口见[交接](review-signed.md#handoff)及[清单](../../../../build/I02-D02-T02/candidate.json)。建议 B 首审采用 [X 档](../../../../Docs/Iteration/AgentModels.md#review-tier)，重点核对手势、回执和退出交错下的误放行。A 的实际模型与推理级别待确认。以下为本轮结果，尚无 B 结论。

### 构建与复现

- Windows x64、VS 2022、MSVC 19.44.35228、SDK 10.0.26100.0、Release /MT。仓库根执行 `cmake -S . -B build/I02-D02-T02/p -G "Visual Studio 17 2022" -A x64 '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded$<$<CONFIG:Debug>:Debug>'` 和 `cmake --build build/I02-D02-T02/p --config Release --target Physara --parallel 12 -- /nr:false`。见[配置](../../../../build/I02-D02-T02/config.log)、[未改产品的基准](../../../../build/I02-D02-T02/baseline.log)、[首次接入](../../../../build/I02-D02-T02/release1.log)和[补齐手势保护后的构建](../../../../build/I02-D02-T02/release2.log)。最终正式程序 SHA-256 为 `893fd94c9b16e4fd4ce3595469b84c9ef23a05efb8c8e082f4e149dead44dd06`。
- 证据根 `build/I02-D02-T02/`。按[可写项目](../../../../build/I02-D02-T02/fixtures.py)和[临时检查生成方法](../../../../build/I02-D02-T02/makechecks.py)在新的同级工作目录复测。仓库根用 [compile.ps1](../../../../build/I02-D02-T02/compile.ps1) 传入逗号分隔的程序名，进入检查目录运行同名 exe。见[最终编译](../../../../build/I02-D02-T02/compilefinal.log)与[两种目录时序](../../../../build/I02-D02-T02/compileordered.log)。本轮共 19 组定向检查通过，详见下表与清单的 tests 字段。原始回执保留，复测使用新输出。T01 的 `batch`、文件夹具和 B7 面板、输入用例重新链接本轮库，`gate` 指向本次 Shader 包。计数、分配故障和延迟写入只在临时编译单元内。未复用旧版本通过结论。

### 增量与证据

| 行为与判据 | 最终候选结果 |
|---|---|
| [内容保存点](specs/scene-document-persistence/spec.md#requirement-identify-unsaved-changes-by-persistent-scene-and-main-view-content) | [history](../../../../build/I02-D02-T02/final-history.log) 通过灯光、曝光、删除并恢复相机、父级、显隐、雾、同深度分叉、单个浮点步长、历史淘汰与手动改回。[references](../../../../build/I02-D02-T02/final-references.log) 核对显式同值覆盖、纹理 UV 和来源、同路径不同字节的图像和环境、模型实际依赖改变、异步来源与往返。保存点未增加固定资源引用。 |
| 基线准备、失效与预览 | [count](../../../../build/I02-D02-T02/final-count.log) 每个状态连读 500 次，累计 8 次 Scene 内容比较，三次保存编码三次。静止、单独修改 View 不重复遍历。模拟分配失败后 Save As、New、Close、Open 均未发布部分结果。发现[预览暂时相等时 Open 能带走原修改](../../../../build/I02-D02-T02/probe-gesture.log)，补查手势是否有待恢复的变化。[gesture](../../../../build/I02-D02-T02/final-gesture.log) 覆盖实体和 View 两种预览下的三种替换，结束手势并撤销回原值后新请求正常。 |
| [回执](specs/scene-document-persistence/spec.md#requirement-acknowledge-only-the-saved-document-and-operation)与[切项目](specs/scene-document-persistence/spec.md#requirement-replace-the-active-project-only-after-the-document-decision-succeeds) | [decisions](../../../../build/I02-D02-T02/final-decisions.log) 的 target 0–4 依次为 New、Open、Close Scene、窗口、项目，mode 0–3 对应[时序表](design.md#authority)四行。20 组均只在版本仍匹配时继续一次。另验未确认覆盖、目标占用、过提交边界的取消及停机前已写未取。[batch](../../../../build/I02-D02-T02/final-batch.log) 同批两次保存和撤销只接受一次保存，暂停仍结算，恢复不重放。 |
| [改名与输入](specs/editor-session-input/spec.md)及[工作区](specs/scene-document-persistence/spec.md#requirement-operate-scene-documents-from-the-product-workspace) | [session](../../../../build/I02-D02-T02/final-session.log) 和 [routes](../../../../build/I02-D02-T02/final-routes.log) 核对冻结、失败、取消与选择、回放、仅改名撤销后仍有 View 差异，以及新请求共用星号与提示。[gate](../../../../build/I02-D02-T02/final-gate.log) 保存后新编辑不自动退出，再明确保存退出一次。[handover](../../../../build/I02-D02-T02/final-handover.log) 76 组、[nav](../../../../build/I02-D02-T02/final-nav.log) 12 组、[keytransfer](../../../../build/I02-D02-T02/final-keytransfer.log) 16 组覆盖处置选项切换、旧按下与取消。另复跑 [targets](../../../../build/I02-D02-T02/final-targets.log)、[replay](../../../../build/I02-D02-T02/final-replay.log)、[picker](../../../../build/I02-D02-T02/final-picker.log)、[roots](../../../../build/I02-D02-T02/final-roots.log)、[turn](../../../../build/I02-D02-T02/final-turn.log) 的重复输入、目录刷新、切根与旧操作号。 |
| 文件拒绝与跟进失败 | [pin](../../../../build/I02-D02-T02/final-pin.log) 单独占用目录，保存被拒，旧字节及基线不变，未执行 Open。解除后重试成功。[ordered](../../../../build/I02-D02-T02/final-ordered.log) 在文件已发布、回执未取时移走待打开目标，保存成立、跟进失败。同步核对重名、只读、源失配、获准取消、重试、长路径、最近记录与项目归属。 |

### 实际窗口和限制

- 在隔离设置及带中文、空格的可写副本中，用[原生操作](../../../../build/I02-D02-T02/operate.py)对照 [OpenGL 基准](../../../../build/I02-D02-T02/before/actions.json)和[正式候选](../../../../build/I02-D02-T02/candidate/actions.json)。打开参考场景，将 96 lux 改为 48，另存 `布光48.scene.json`，再改为 36。撤销后[基准仍提示丢失修改](../../../../build/I02-D02-T02/before/false-warning.png)，候选[星号消失且详情为 Unmodified](../../../../build/I02-D02-T02/candidate/details.png)。切页、查看诊断与 F11 不改变判定。重做后[关闭有提示](../../../../build/I02-D02-T02/candidate/warning.png)，取消后可编辑。分支改为 60 仍有星号，改回 48 清除，新建后[重开](../../../../build/I02-D02-T02/candidate/reopened.png)为 48，关闭正常。另用[正式程序拖动比例](../../../../build/I02-D02-T02/drag/actions.json)，从 0.75 暂时拖到 1 时请求关窗，[恢复 0.75 并要求确认](../../../../build/I02-D02-T02/drag/protected.png)，取消、撤销后可退出。
- [受控窗口](../../../../build/I02-D02-T02/wait.py)仅将第二次保存停在编码前，使用独立的 `p/bin/Control/Physara.exe`。保存空文档、加组、保存、撤销、重复请求关闭。核对[先取消](../../../../build/I02-D02-T02/finalearly/actions.json)、[后取消](../../../../build/I02-D02-T02/finallate/actions.json)、[按住 Cancel](../../../../build/I02-D02-T02/finalhold/beforeup.png)、[旧按下不放弃](../../../../build/I02-D02-T02/finalstale/result.png)、[只读失败](../../../../build/I02-D02-T02/finalreject/result.png)与[失败期间仍可取消](../../../../build/I02-D02-T02/finalfailhold/beforeup.png)。后两种拒写保留原空场景，其余仅写入一组。按住取消在原位松开仍有效。旧按下和失败中按住取消用 Vulkan，其余用 OpenGL。
- [回执核对](../../../../build/I02-D02-T02/audit.log)按[脚本](../../../../build/I02-D02-T02/audit.py)复查 9 个进程退出 0、78 张 RGB 截图、星号和字段区域、18 个实体、引用、环境、主 View 与四份原件。10 张为基准，28 张为两次正式候选，40 张为受控窗口。可见实操限本机 1280 × 720、96 DPI，中文以窗口字符事件输入，详情沿用 Unicode 转义。无跨驱动、全 DPI、输入法、性能或 D02 整体验收结论。
- **保留的中间结果**　[基准首次尝试](../../../../build/I02-D02-T02/baselinegl/48.png)在 HDR 准备时仍为 96，未计入对照，延长等待后在新副本重跑。[图像同字节重载](../../../../build/I02-D02-T02/references.log)未证明新记录，改用同路径不同字节并核对实际指纹。[冻结用例](../../../../build/I02-D02-T02/session.log)最初误把无操作返回空当成错误，按 [ReplayEdit 合同](../../../../Editor/Session/EditorSession.hpp)改验字段、版本、选择和解冻后的游标。文件比对按 v1 的灯色 float 和缺省 AA 解释。原 [files](../../../../build/I02-D02-T02/files.cpp) 不等待写入即移动跟进目标，在同一候选[首次](../../../../build/I02-D02-T02/final-files.log)和[第三次](../../../../build/I02-D02-T02/third-files.log)先遇目录固定失败，[第二次](../../../../build/I02-D02-T02/second-files.log)通过。未将其视为稳定顺序，分用 [pin](../../../../build/I02-D02-T02/pin.cpp) 与 [ordered](../../../../build/I02-D02-T02/ordered.cpp) 证明两种结果。

## 5. B · 独立首审与注释

- [x] 5.1 对照实际候选、规格和消费者独立选取反例，优先检验误清星号、同内容复活旧授权和关闭早于保存回执。按需重放真实窗口与文件时序。登记实际配置、覆盖、限制和 CR 编号、依据、影响与复验方法，无发现也记录结论。
- [x] 5.2 通读本轮涉及的完整第一方文件，按[注释规范](../../../../.agents/skills/physara-cpp/SKILL.md#annotation)核对并补齐说明。记录逐文件或模块覆盖及注释差异验证，行为问题交 A。

## 6. A · 整改与自检

- [x] 6.1 保留 B 注释与历次证据，沿原 CR 逐项判断、修正并回归触发输入与受影响消费者。无须修改时说明依据，疑似误报交 B。更新同一问题单中的候选、证据、限制和复核档位建议，交维护者调度 B。

## 7. B · 独立复核与签收

- [x] 7.1 比对最终差异，复验原 CR、相邻回归与注释。未通过沿原编号退回，误报由 B 有据撤回。正式问题均关闭或撤回且证据充分后，分别签收代码正确性与注释可读性，注明签收版本、实际配置、范围及限制。

## 8. A · 最终验证、规格同步与归档

- [x] 8.1 核对双项签收及实际产品、构建和未跟踪输入。缺签或输入变化则保留现场交 B 复核。匹配后保留签收原件与仅重定位链接的阅读副本，执行最终验证和 OpenSpec verify，在此记录签收版本、实际调度、CR 结论、逐项覆盖、证据和限制。
- [x] 8.2 按已验证范围同步两份增量，核对原场景保留、无漏合或重复。单项与全量严格校验通过后归档本 change，跳过已同步部分。
- [x] 8.3 按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)移后核对工件、链接、活动列表和严格校验，追加结果并更新[迭代入口](../../../../Docs/Iteration.md#current-stage)及 T02 承接关系。全部成功才按模板复位问题单，失败保留现场。[T03](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t03) 待维护者调度，试用 14 供 [I03-D02-T06](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d02-t06) 串联。Git 交维护者。

<a id="final-verify"></a>
## A · 最终验证与 OpenSpec verify · 2027-01-01

**签收范围**　维护者分别调度 A1 开发、B1 首审、A2 整改、B2 独立复核。A、B 实际档位、具体模型与推理级别待确认，X 是 A 的两次建议。[B2 双项签收](review-signed.md#b2-signoff)涵盖内容保存点、相关消费者与过期授权保护。[CR-001](review-signed.md#cr-001) 关窗取消移位、[CR-002](review-signed.md#cr-002) 手柄松开后使用旧文档状态均已关闭，无撤回或遗留项。

- [收尾前核对](../../../../build/I02-D02-T02/final-verify/signed.log)通过。基准 `v2.0@5e5ef4aacf47daf04950720e46187f80a4f5edb4`，暂存 0、未暂存 14、未跟踪 8，22 份输入全部匹配。12 份产品、构建及随包输入 SHA-256 为 `8bc25c9c4a0301c0f35007ecdf96a9803720f8d23fead549662da76b0b750ff5`。含 [SceneSavepoint 两份源文件](../../../../Editor/CMakeLists.txt#L45)。签收版本为 A2 加 B2 注释，只有 DocumentPanel.cpp 和 EditorSession.cpp 的独立行注释与 A2 不同，未影响宏、指令、行号依赖或构建输入。按 L0 核对后复用 A2 的 Release 程序和库。
- [问题单原件](../../../../build/I02-D02-T02/final-verify/CodeReview.signed.md) SHA-256 为 `fe20e30ee361201947f81edcf8350568f121f02b8157c5de0b01f6986cd6a181`，[原任务表](../../../../build/I02-D02-T02/final-verify/tasks.signed.md)为 `3bd23b69df0992153dd1f24348db20c4f0bbc69605b9e7f69921ddc1916e4ed8`，[签收清单](../../../../build/I02-D02-T02/final-verify/signed-inputs.json)为 `e32a098ff68c25426d9a22cf2732c3eb199b203ae54ddb3adb04642673ddcf39`。[阅读副本](review-signed.md#handoff)由[链接核对脚本](../../../../build/I02-D02-T02/final-verify/paths.py)从签收原件生成，只重定位链接。[输入复查](../../../../build/I02-D02-T02/final-verify/identity.log)逐一核对 A1、B1、A2、B2 的 218、39、234、72 份登记证据及[本次程序和回执](../../../../build/I02-D02-T02/final-verify/runs.json)。临时文件留在本机 `build/I02-D02-T02/final-verify/`。

### 本次实跑与复用

- Windows x64、VS 2022、MSVC 19.44、Release /MT。用 [A2 正式构建](../../../../build/I02-D02-T02/A2/release2.log)，程序 SHA-256 为 `144ca2cd8bcb87dc39a82c43124f653f085240e5db06b991341dba6941e96513`。从无关目录分别用 [OpenGL](../../../../build/I02-D02-T02/final-verify/runs/opengl/receipt.json) 和 [Vulkan](../../../../build/I02-D02-T02/final-verify/runs/vulkan/receipt.json) 隐藏启动并在 8 次轮询后退出。两端均为退出码 0。
- [重建隔离副本](../../../../build/I02-D02-T02/final-verify/prepare.py)后，用[编译入口](../../../../build/I02-D02-T02/final-verify/compile.ps1)将 8 个既有检查[重链](../../../../build/I02-D02-T02/final-verify/link.log)到 A2 库。再用 B2 的 content、owner、ownerextra 和 A2 的 edges、routes、targets、gate。见[执行参数与身份检查](../../../../build/I02-D02-T02/final-verify/run-final.py)及[17 次结果](../../../../build/I02-D02-T02/final-verify/cases.log)。对照真实文件、活动路径、操作号、是否替换和能否退出。未修改产品或引入产品测试开关。
- 在新副本按 [B2 事件](../../../../build/I02-D02-T02/B2/joint.hpp)运行 `python -X utf8 -B joint-run.py joint.0.opengl.chain joint.4.vulkan.vkChain joint.1.opengl.ev`。[OpenGL 跨轮](../../../../build/I02-D02-T02/final-verify/chain/window.log)与 [Vulkan 同批](../../../../build/I02-D02-T02/final-verify/vkChain/window.log)均在手柄释放前按 Ctrl+N，释放后依次保存、撤销、新建。未误换场景。两次关窗只出现一次等待，原位松开 Cancel 后星号仍在，重做才清除。[落盘](../../../../build/I02-D02-T02/final-verify/joint.log)的 X 均为 0.5182723999023438，撤销后的当前值为 0。[保留另一项曝光差异](../../../../build/I02-D02-T02/final-verify/ev/window.log)时，拖回原位仍只提示一次，取消再撤销曝光后新建成功。
- 另用 `python -X utf8 -B run.py picture.10.opengl.wait` 复核[窄窗时序](../../../../build/I02-D02-T02/final-verify/wait/window.log)。390 × 720 的[按住](../../../../build/I02-D02-T02/final-verify/wait/Physara/Screenshots/FrameOutput-17987359715678050-16732-1.png)与[成功](../../../../build/I02-D02-T02/final-verify/wait/Physara/Screenshots/FrameOutput-17987359724371766-16732-2.png)均为左 14、宽 362，按钮身份和悬停一致。[松开](../../../../build/I02-D02-T02/final-verify/wait/Physara/Screenshots/FrameOutput-17987359728922243-16732-3.png)后保留窗口和星号，写入的 Bloom 阈值为 3。
- [重算 A1](../../../../build/I02-D02-T02/final-verify/a1-audit.log)的 9 次运行、78 张截图和磁盘，保留基准误报与正式窗口 `96 → 48 → 36 → 撤销` 及中文名重开对照。复核 A2 只改变关窗几何和手柄结束后的事件状态，受影响处以[重算 A2](../../../../build/I02-D02-T02/final-verify/a2-audit.log)的 4 次可见操作、32 张截图及本次重放为准。成功和拒写时按住期间的按钮区域逐像素相同。A1 的[遍历与分配故障](../../../../build/I02-D02-T02/final-count.log)覆盖未再改动行为的基线与缓存，500 次连读不重复扫描，三次保存编码三次，不作提速推断。

### 按要求核对场景

| 要求与场景数 | 实现及消费者 | 验证依据 |
|---|---|---|
| [保存点](specs/scene-document-persistence/spec.md#L5) · 6 | [写出](../../../../Editor/Session/SceneDocumentWrite.cpp#L253)、[稳定实体与稀疏引用](../../../../Editor/Session/SceneSavepoint.cpp#L20)、[比较缓存](../../../../Editor/Session/SceneSavepoint.cpp#L128)、[安装](../../../../Editor/Session/SceneDocuments.cpp#L338)、[首值保护](../../../../Editor/Commands/EditHistory.cpp#L34) | [历史](../../../../build/I02-D02-T02/final-verify/history.log)覆盖灯与曝光双向重放、同深度异值、淘汰后还原、相机绑定、UI 与重开。[引用](../../../../build/I02-D02-T02/final-verify/references.log)覆盖显式同值、同路径新资源、源版本及异步编辑。[内容与 v1 文件](../../../../build/I02-D02-T02/final-verify/content.log)核对 1,130 项，[手势](../../../../build/I02-D02-T02/final-verify/gesture.log)验证不能用暂时相等的预览替换文档 |
| [保存回执](specs/scene-document-persistence/spec.md#L45) · 4 | [快照](../../../../Editor/Session/SceneDocuments.cpp#L541)、[操作身份](../../../../Editor/Session/SceneDocuments.cpp#L796)、[发布](../../../../Editor/Session/SceneDocuments.cpp#L853) | [四种时序](../../../../build/I02-D02-T02/final-verify/decisions.log)、[暂停与同批两次保存](../../../../build/I02-D02-T02/final-verify/batch.log)、[目录占用](../../../../build/I02-D02-T02/final-verify/pin.log)、[提交后跟进失败](../../../../build/I02-D02-T02/final-verify/ordered.log)。另存后新编辑、撤销跨成功回执、冲突、源失配、获准取消、取消晚于提交与停机各按真实文件结果处理 |
| [工作区](specs/scene-document-persistence/spec.md#L67) · 14 | [状态](../../../../Editor/Session/SceneDocuments.cpp#L417)、[顶栏](../../../../Editor/Panels/Workspace.cpp#L1900)和[详情](../../../../Editor/Panels/WorkspaceFeedback.cpp#L556)、[处置](../../../../Editor/Panels/DocumentPanel.cpp#L341)、[快捷键](../../../../Editor/Session/EditorSession.cpp#L1378)、[同批释放](../../../../Editor/Session/EditorSession.cpp#L1758)、[原生关闭](../../../../Runtime/Main.cpp#L420) | [新请求与取消](../../../../build/I02-D02-T02/final-verify/routes.log)、[原目标和旧授权](../../../../build/I02-D02-T02/final-verify/targets.log)、[关闭后重试](../../../../build/I02-D02-T02/final-verify/gate.log)、[窄窗与右缘](../../../../build/I02-D02-T02/final-verify/edges.log)及 [B2 原例](../../../../build/I02-D02-T02/final-verify/owner.log)和[双倍缩放](../../../../build/I02-D02-T02/final-verify/ownerextra.log)共 46 组关窗检查无丢失。重开、失败及取消见上两行。目录、手输、最近场景、同名与重排沿用[原入口验收](../2026-12-31-unify-scene-save-workflow/tasks.md#final-verify)，对照 [A1 选择器](../../../../build/I02-D02-T02/final-picker.log)及[旧扫描](../../../../build/I02-D02-T02/final-roots.log) |
| [换项目](specs/scene-document-persistence/spec.md#L148) · 5 | [申请](../../../../Editor/Session/SceneDocuments.cpp#L602)、[再次核对目标及版本](../../../../Editor/Session/SceneDocuments.cpp#L641)、[消费](../../../../Editor/Session/EditorSession.cpp#L907) | [目标 4 的四种顺序](../../../../build/I02-D02-T02/final-verify/decisions.log)及[项目保护](../../../../build/I02-D02-T02/final-verify/ordered.log)验证占槽、原根保存、取消或目标失效、同内容旧决定无效。新请求才换根，空文档独立建基线 |
| [层级改名](specs/editor-session-input/spec.md#L5) · 4 | [草稿确认](../../../../Editor/Panels/Hierarchy.cpp#L190)、[目标与冻结](../../../../Editor/Panels/Hierarchy.cpp#L455)、[事件后刷新](../../../../Editor/Session/EditorSession.cpp#L1391) | [会话](../../../../build/I02-D02-T02/final-verify/session.log)实跑打开冻结、取消与保存中改名，[交错操作](../../../../build/I02-D02-T02/final-verify/routes.log)实跑改名撤销后保留曝光差异。前两个沿用场景核对未变的层级输入实现及[原验收](../2026-12-28-complete-hierarchy-editing-and-transform-shortcuts/tasks.md#final-verify)，本轮未重跑完整窄栏文本与拖放矩阵 |

| OpenSpec verify 维度 | 结论 |
|---|---|
| 完整性 | [spec-driven 四类工件](../../../../build/I02-D02-T02/final-verify/status.json)齐备。[签收时](../../../../build/I02-D02-T02/final-verify/apply.json)为 16/19，仅 8.1–8.3 尚待 A 收尾。三项 CRITICAL 分别在完成终验、同步归档及移后核对时解除，不能用 CLI 完成度替代双签 |
| 正确性 | [两份增量](../../../../build/I02-D02-T02/final-verify/plan.log)共新增 1 条、修改 4 条，无删除或改名。5/5 条要求、33/33 个场景均有实现和依据，实跑与复用见上表 |
| 一致性 | [四项设计决定](design.md#content)分别对应独立值记录、成功发布、按版本复用比较和新旧请求分开判断。符合文档层所有权与输入分界，未改变 v1、历史容量、资产来源校验、文件保护或正式构建边界 |

未发现缺失实现、遗漏场景、设计偏离或代码模式问题，无未核对的维度。两例 CPU 帧外测宽异常经[B2 对照](review-signed.md#cr-001)确认由探测改变字体烘焙尺寸引起。原失败记录保留。终验原生回放使用隐藏窗口、事件注入和受控焦点，按需在第二次保存编码前等待。可见证据限本机 96 DPI，双倍缩放为逻辑输入。未覆盖跨屏 DPI、全部驱动和输入法，不作性能或 D02 整体验收结论。

<a id="archive-result"></a>
## 归档结果 · 2027-01-01

- **主规格**　[合并记录](../../../../build/I02-D02-T02/final-verify/sync.log)和[逐项回读](../../../../build/I02-D02-T02/final-verify/readback.log)确认两份增量各合并一次。[场景文档](../../../specs/scene-document-persistence/spec.md)新增保存点要求，修改回执、工作区和切项目 3 条。[编辑器输入](../../../specs/editor-session-input/spec.md)修改层级改名 1 条。原有 20 个相关场景保留原名及顺序，其中 15 个未改、5 个按增量修订，另增 13 个。两份规格的用途和其余 55 条要求未变。移前严格校验[单项](../../../../build/I02-D02-T02/final-verify/before-change.json) 1/1、[主规格](../../../../build/I02-D02-T02/final-verify/before-specs.json) 57/57、[全量](../../../../build/I02-D02-T02/final-verify/before-all.json) 58/58。
- **归档**　[移前列表](../../../../build/I02-D02-T02/final-verify/list-active.json)仅此 change，17/19。8.2 包含归档，8.3 依赖移后核对，按维护者指定顺序执行 `openspec archive track-scene-savepoints-by-content --skip-specs --yes --json`。[回执](../../../../build/I02-D02-T02/final-verify/archive.json)确认未再次写规格。[移前](../../../../build/I02-D02-T02/final-verify/before-move.json)和[移后](../../../../build/I02-D02-T02/final-verify/after-move.json)的元数据、提案、设计、任务、两份增量和签收阅读副本共 7 份，逐字节一致。
- **追溯**　[重定位](../../../../build/I02-D02-T02/final-verify/relocated.log)后，[签收阅读副本](review-signed.md#b2-signoff) SHA-256 为 `5cd6f6ae1b6c61e0b03f7ddfb5ff32349f600d92d668b6d05c3e2dab61351e9c`。仅链接路径与签收原件不同。首次[移后核对](../../../../build/I02-D02-T02/final-verify/identity-before.py)直接比较已调整链接的设计与移前摘要，因路径变化报差异。保留快照，改为先核对移前原字节，再逐一比对重定位后的链接及全文，[重查](../../../../build/I02-D02-T02/final-verify/identity-rechecked.log)通过，产品与构建输入始终匹配。
- **移后检查**　[两份规格](../../../../build/I02-D02-T02/final-verify/post-sync.log)无待合并内容，[活动列表](../../../../build/I02-D02-T02/final-verify/list-after.json)为空，[主规格](../../../../build/I02-D02-T02/final-verify/after-specs.json)与[全量](../../../../build/I02-D02-T02/final-verify/after-all.json)严格校验均通过 57/57。
- **承接关系**　[I02-D02-T02](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t02) 由本 change 完整承接。[前置 T01](../2026-12-31-unify-scene-save-workflow/tasks.md#archive-result)已归档。保存点、历史分支、保存中编辑及关闭取消覆盖[试用 14](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)，留给 [I03-D02-T06](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d02-t06) 串联。下一项 [I02-D02-T03](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t03) 可由维护者调度。T03 模型刷新、T04 阴影重开、T05 导出和 [D02 整体验收](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02)仍待完成。[I02](../../../../Docs/Iteration.md#i02) 保留在活动计划，未启动下一项。

**最终结论**　[移后核对](../../../../build/I02-D02-T02/final-verify/links-moved.log)和[复位前检查](../../../../build/I02-D02-T02/final-verify/check.py)覆盖归档工件、签收版本、证据、承接关系、迭代入口及链接。任务 19/19，OpenSpec verify 的三项收尾提示已解除，无未关闭的 CR、警告、建议或未核对项。保留上述终验限制。全部检查通过后才用[模板](../../../../Docs/CodeReview.md.tpl)复位问题单。Git 由维护者提交。
