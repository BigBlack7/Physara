# Tasks

仅承接 [I02-D02-T01](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t01)。[I02-D01 已验收](../2026-12-31-place-project-models-and-assign-assets/tasks.md#d01-acceptance)。提案基准 `v2.0@dbfd088`。[A1 实施与自检](#a-checks)完成。[B7 已签收](review-signed.md#b7-acceptance)，[A 已完成最终核对与验证](#final-verify)。见[归档结果](#archive-result)。

复用[项目切换](../2026-12-29-select-and-switch-project-roots/tasks.md#a-checks)和[场景打开](../2026-12-30-browse-project-assets-and-open-scenes/tasks.md#a-checks)的同名项目、文件故障、延迟保存与窗口操作方法。旧结果未覆盖命名、覆盖授权、草稿恢复和提交后的扫描次序。按[验证约定](../../../../.agents/skills/physara-verification/SKILL.md)核对输入身份，分清实跑、复用、受控时序与缺口。所有新测试、临时工程、可写项目及隔离个人设置放在 `build/I02-D02-T01/`，原素材及旧证据只读。

## 1. A · 区分普通保存、新建与确认覆盖

- [x] 1.1 将[写入授权](design.md#overwrite)从文档请求传至实际文件提交。以有标记的已有文件、全新文件和检查后才出现的同名文件验证。对照未确认、独立确认、确认后改名或换版和普通 Save，逐次检查目标字节、路径、操作结果与临时文件清理。
- [x] 1.2 复验[安全写入](specs/scene-document-persistence/spec.md)。覆盖只读或占用、缺目录、越界重定向、模型冲突与外置图像或环境缺失。确认覆盖也不能绕过来源和实际目录校验。对比提交前取消及已进入提交后的真实结果，检查无越界写入、无误报成功。核对受影响的公开声明、注释和本机文件写入消费者。
- [x] 1.3 使保存回执区分同步拒绝、同名冲突、已受理失败、取消、成功与跟进失败。用前一笔成功和后一笔被拒交错，核对操作号、完整目标、原因、最近记录及两项持久化版本。重试重新捕获，受理后的编辑不改已捕获内容。

## 2. A · 命名、确认与失败修正

- [x] 2.1 接入[命名草稿](design.md#draft)和现有场景目录。对照 Assets 收起、筛选、空子目录、同名目录、目录缺失、部分结果与刷新时选择消失。核对首次保存只填名称，另存可改目录，取消不改变底区导航。保留原完整路径方式，确认 Open、最近场景与采样参数仍按原规则验证。
- [x] 2.2 按[输入规格](specs/editor-session-input/spec.md)核对中文、空格、`###`、带或不带规范后缀、仅后缀、后缀大小写错误、非法组件和长路径。核对完整预览、真实落盘名与重开值，重试不追加第二次，拒绝时不交付截短目标。更新并实际照走[参考场景另存步骤](../../../../Runtime/Runtime.md#example)。
- [x] 2.3 接通 Enter、保存按钮与独立的覆盖确认。实测按住 Enter、双击、返回改名、Esc、失焦、换版后释放和占槽时激活，记录动作次数与目标。单次输入不能越过确认，拒绝或取消后旧输入不落入底层工作区。
- [x] 2.4 实现[草稿恢复](design.md#recovery)。分别制造即时拒绝与实际写入失败，核对原处修正、重新确认和重试成功。等待中继续编辑并按号取消，检查错误不会夺取正在使用的控件、复活已取消的动作或改投新文档。核对普通 Save 失败后的改存入口，更新[文件状态与故障恢复说明](../../../../Runtime/Runtime.md#troubleshooting)。

## 3. A · 未保存处置与目录更新

- [x] 3.1 依[跟进规则](design.md#continuation)共享未保存处置。用已命名、未命名文档检查 New、Open、Close Scene、原生关闭和切项目的保存、明确放弃与取消。对照干净文档、放弃后打开或切换失败、取消关闭后再次请求、成功关闭场景和实际退出，核对窗口、文档、选择、历史及文件归属。
- [x] 3.2 经 File、Assets、最近场景和最近项目交叉验证“先保存”。用两个同名异内容项目和独立的保存、打开目标，穿插目录重排、原目标失效、保存失败修正、Open 取消与迟到结果。核对只写原根，仍匹配的原动作最多继续一次，跟进失败不撤销成功保存。
- [x] 3.3 用同批普通保存后再编辑、保存中修改 Scene 或主 View、切项目与窗口关闭竞争，核对快照内容、修改标识、继续资格与再次确认。确认 Open 冻结、文件槽互斥、无可绘帧时的完成处理和退出收拢仍有效。同步[文档提交约定](../../../../Docs/Architecture/Scene.md#asset-persistence)及[先保存的实际操作](../../../../Runtime/Runtime.md#edit)，不引入 T02 的内容保存点。
- [x] 3.4 按[目录设计](design.md#catalog)接入原项目的保存通知。让保存前的扫描迟到，再测连续另存、隐藏后重显、普通保存重建已消失的文件和跟进动作立即替换文档。核对 [Assets 与打开选择器](specs/editor-asset-browser/spec.md)无需手动刷新就能找到并打开实际新文件，未重置查询或误选。
- [x] 3.5 对照保存失败、获准取消、保存成功而扫描失败或截断、旧根结果迟到。确认无虚构条目，状态和恢复入口可见，手动刷新可恢复，最近记录、磁盘结果和新项目互不污染。核对[浏览指南](../../../../Runtime/Runtime.md#browse)与实际反馈一致。

## 4. A · 联合自检与交审

- [x] 4.1 按[构建说明](../../../../Docs/Build.md#developer-build)构建受影响的正式 Release 目标。在可写副本用实际窗口从浏览器打开参考场景、改灯、另存中文名、失败修正、再保存并重开。对照[试用 13](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)记录手输路径次数、窄窗与正常窗口的可见草稿、确认、回执、v1 引用、编辑值及原件字节。复用前述同候选检查，标注配置、后端、实际输入和限制。跨后端作品联合验收仍属 D02。
- [x] 4.2 对照三份增量、设计、实际差异及[安装检查](../../../../Docs/Build.md#scene-files)，核对链接、未跟踪输入和单项及全量 OpenSpec 严格校验。按[审查规范](../../../../.agents/skills/physara-review/SKILL.md)在[本轮交接](review-signed.md#handoff)记录基准、候选、暂存与未暂存差异、检查入口、证据及限制，给出 [B 档位](../../../../Docs/Iteration/AgentModels.md#review-tier)、模型和理由。更新迭代与计划，停在待 B 首审。

<a id="a-checks"></a>
## A1 · 实施与自检

**候选与方法**　基于 `v2.0@dbfd088`，以[本轮交接](review-signed.md#handoff)列出的工作区为准。复用前述 D01 夹具的制作方法和故障输入，以下结果均在本轮候选实跑。证据根为 `build/I02-D02-T01/`，只查下列入口。[清单](../../../../build/I02-D02-T01/candidate.json)按文件记录 SHA-256，含本轮未跟踪源码、文档和原始回执。旧构建、旧截图及单纯的测试占位画面不作通过依据。

### 构建与输入

- Windows x64，VS 2022，MSVC 19.44.35228，SDK 10.0.26100.0，Release 静态运行库。仓库根执行 `cmake -S . -B build/I02-D02-T01/p -G "Visual Studio 17 2022" -A x64 '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded$<$<CONFIG:Debug>:Debug>'`，再执行 `cmake --build build/I02-D02-T01/p --config Release --target Physara --parallel 12 -- /nr:false`。首轮沙箱内 MSBuild 子节点停滞，结束本次构建后在获准环境完成。[配置](../../../../build/I02-D02-T01/config.log)、[最终增量构建](../../../../build/I02-D02-T01/release3.log)和[安装](../../../../build/I02-D02-T01/install.log)均通过。
- `cmake --install build/I02-D02-T01/p --config Release --prefix build/I02-D02-T01/isolated` 后整体搬至同级 `搬移 安装`。开发与安装版 `bin/Release/Physara.exe` 的 SHA-256 均为 `8c4995c6c286f57fec3136c419841c32ba825d0a507a74b984b812552d81fdde`，安装 Readme 与本轮 Runtime 指南相同。
- [制作方法](../../../../build/I02-D02-T01/fixtures.py)和[来源摘要](../../../../build/I02-D02-T01/fixture.json)覆盖同名异内容的甲乙 Studio、只读文件、外置贴图和缺失项。各检查使用独立可写副本，最近记录隔离。用[编译入口](../../../../build/I02-D02-T01/link.ps1)从仓库根传入下表同名参数，在证据根运行对应 exe。复测应另取新目录及输出名，避免改写本次回执。轮询次数随调度变化。

### 文件、输入与时序

| 检查与实际输入 | 判别结果 |
|---|---|
| [files](../../../../build/I02-D02-T01/files.cpp) · [记录](../../../../build/I02-D02-T01/files.log) | 真正的文档作业和项目服务。对已存在、同路径、改名、换版、外部改写、失败或取消后的重放逐次核对标记字节、操作号、路径、保存版本与最近记录。只读、占用、父目录缺失、模型版本冲突、EXR 或贴图缺失均拒写。恢复后另存及普通保存重建成功。2,201 字节相对路径打开、同目录更长名另存再重开通过。 |
| [race](../../../../build/I02-D02-T01/race.cpp) · [记录](../../../../build/I02-D02-T01/race.log) | 仅在检查编译单元拦截重命名入口，在提交开始后创建同名标记，再调用真实 Win32 API。取消已不生效，新建返回 183，标记保留。下一次新建成功，目录仅一个目标。将 `edges/Assets/Scenes/escape` 以 junction 指向同包 `outside`，拒绝越界且外部为空。本机截图所用只新建入口仍拒绝同名。 |
| [panel](../../../../build/I02-D02-T01/panel.cpp) · [记录](../../../../build/I02-D02-T01/panel.log) | 真实 ImGui 帧，受控回执和控件占用。空名、仅后缀、错大小写、非法组件、超长输入不提交。即时拒绝可原处重试，正在编辑时可稍后恢复，旧操作号和取消结果不复活。占槽时 Enter 与按钮均为零次，按住覆盖再换版释放也为零次。原生关闭打断切换后，旧草稿只能独立另存。 |
| [batch](../../../../build/I02-D02-T01/batch.cpp) · [记录](../../../../build/I02-D02-T01/batch.log) | 隐藏原生宿主与真实 EditorSession，受控单批输入 Ctrl+S、Ctrl+S、Ctrl+Z。文件号从 1 到 2，保存一次。最小化期间推进完成，磁盘含撤销前实体，当前为空且有修改。恢复首批无重放，Open 冻结与文件互斥生效，重开还原实体，正常停机。 |
| [catalog](../../../../build/I02-D02-T01/catalog.cpp) · [记录](../../../../build/I02-D02-T01/catalog.log) | 暂缓消费旧扫描，连续保存两个子目录文件。旧请求 2 未见文件，自动合并到请求 3 后两者均可见。隐藏后首次浏览、取消扫描再恢复、失败不造条目、4,100 项触发 4,096 上限后刷新和切根隔离通过。 |
| [命令行](../../../../build/I02-D02-T01/strict-path.log)与直接消费者 | 搬移版 `--hidden --benchmark-scene=Assets/Scenes/NoSuffix` 仍在解析阶段拒绝，退出 2。Open、最近记录、目录识别和命令行共用原严格解析。名称补全仅在保存面板。 |

另用 files 检查 New、Open、Close Scene、关闭窗口和甲乙往返。未命名先保存与跟进打开的路径相互独立。穿插目录重排、目标失效、取消、Scene 或主 View 修改时，已成功的保存仍归原项目，过期动作没有放行。放弃后打开损坏文档、丢失模型或切换到失效根均保留原文档和历史。关闭场景交付新空文档，保存后退出另按窗口决定处理。

### 试用 13 与安装版实操

由[窗口操作入口](../../../../build/I02-D02-T01/journey.py)和[原生输入与取图](../../../../build/I02-D02-T01/win.py)从无关工作目录启动搬移版。各组 `actions.json` 含参数、程序摘要、按键、点击、客户区截图像素摘要和退出码。1280 × 720，96 DPI，另测 686 × 476。四次进程均退出 0。

1. [默认 OpenGL](../../../../build/I02-D02-T01/gl/actions.json)。Assets 收起时选择空目录。移走选中目录后[刷新提示](../../../../build/I02-D02-T01/gl/lost.png)且未改投，恢复后按 Enter 写入 `Empty folder/布光 03.scene.json`。名称相同并按住 Enter 只到[确认](../../../../build/I02-D02-T01/gl/existing.png)，Esc 回到原草稿。Assets 筛选并双击参考场景，96 改为 48 lux，File 另存先试[非法名称](../../../../build/I02-D02-T01/gl/invalid.png)及[只读拒写](../../../../build/I02-D02-T01/gl/blocked.png)，修正为[布光Works](../../../../build/I02-D02-T01/gl/draft.png)。再编辑到 36 lux 并 Ctrl+S。[Assets](../../../../build/I02-D02-T01/gl/listed.png)和[打开选择器](../../../../build/I02-D02-T01/gl/match.png)均可找到，未手动刷新，[重开](../../../../build/I02-D02-T01/gl/reopened.png)为 36 lux。正常另存与重开手输路径 **0 次**。
2. [窄窗](../../../../build/I02-D02-T01/gl/small.png)双击保存、失焦及[恢复](../../../../build/I02-D02-T01/gl/refocus.png)仍未覆盖，单独确认一次后字节与 36 lux 副本一致。经[最近场景](../../../../build/I02-D02-T01/gl/recent.png)保存前先返回改名为 Pending，再[继续原打开](../../../../build/I02-D02-T01/gl/continued.png)。[切项目前保存](../../../../build/I02-D02-T01/gl/savingproject.png)的 ForSwitch 仅写原根，经最近项目返回。关闭场景后原生关闭先[取消](../../../../build/I02-D02-T01/gl/requestexit.png)，再次请求[保存退出](../../../../build/I02-D02-T01/gl/exitgoal.png)，ExitOne 落盘。
3. [显式 Vulkan](../../../../build/I02-D02-T01/vk/actions.json)新进程打开同一中文作品。另存后改至 72 lux，连续保存和撤销，[当前画面](../../../../build/I02-D02-T01/vk/afterburst.png)为 36 lux 且有修改，磁盘为 72 lux。同批顺序另由 batch 验证。专测[完整路径入口](../../../../build/I02-D02-T01/vk/typed.png)手输 **1 次**，目标 `One/VK ### Test.scene.json`。改至 50 lux 后设只读，保存退出和[普通保存](../../../../build/I02-D02-T01/vk/failedsave.png)均未退出或丢失编辑。恢复可写后再次保存退出，文件为 50 lux。
4. [按指南实操](../../../../build/I02-D02-T01/guide/actions.json)与[另起进程](../../../../build/I02-D02-T01/restart/actions.json)。OpenGL 核对 Forward、Forward+ 和 Deferred，返回 Forward。设 48 lux、曝光补偿 +2 EV、天空关且间接照明开，撤销和重做各三次，[另存 MyLighting](../../../../build/I02-D02-T01/guide/dest.png)得到[成功回执](../../../../build/I02-D02-T01/guide/receipt.png)。重启核对[照度](../../../../build/I02-D02-T01/restart/currentlux.png)、[曝光](../../../../build/I02-D02-T01/restart/currentev.png)与[已就绪画面](../../../../build/I02-D02-T01/restart/actual.png)。[保存前](../../../../build/I02-D02-T01/guide/redo.png)与重启后同一 600 × 448 视口区域 RGB 差异 0 字节。从 One/Studio 改选 Two/Studio，仅后者收到 [Lamp ### 2.scene.json](../../../../build/I02-D02-T01/restart/result.png)。增加 4,100 项展示[不完整提示](../../../../build/I02-D02-T01/restart/partial.png)，移出后[刷新恢复](../../../../build/I02-D02-T01/restart/full.png)，目录与草稿原样保留。

**核对与限制**　[核对脚本](../../../../build/I02-D02-T01/audit.py)和[结果](../../../../build/I02-D02-T01/audit.log)核实 76 张截图、v1 实体身份、父子关系、模型版本、来源引用、主 View 和环境，参考场景、glTF、几何和 EXR 在源码、安装和可写副本中字节一致。中文由窗口字符事件输入，现有字体缺字时输入框显示问号，完整预览用 Unicode 转义，磁盘为原名。未覆盖各输入法候选窗口、所有 DPI 或所有文件系统。覆盖前复核已观察到的目标变化，不提供多进程并发编辑合并或跨进程原子比较替换。未作性能结论。内容保存点及 D02 跨后端整体验收仍属后续工作。

**交接校验**　`openspec validate unify-scene-save-workflow --strict` 通过，[全量严格校验](../../../../build/I02-D02-T01/validate-all.json)通过 58/58（1 个活动 change、57 份主规格）。`git diff --check` 与暂存检查通过。另查未跟踪输入、文档跳转和职责勾选。仅本阶段 1.1 至 4.2 完成，后续由维护者按问题单调度。

## 5. B · 独立首审与注释

- [x] 5.1 核实候选和实际调度配置，独立检查规格与直接消费者。优先尝试未经确认覆盖、失败丢稿、旧授权放行退出或切项目及旧目录吞掉新文件。按需实测窗口和文件，在同一问题单登记 CR 编号、依据、复验方法或无发现结论、覆盖与限制。
- [x] 5.2 通读本轮涉及的完整第一方文件，按[注释规范](../../../../.agents/skills/physara-cpp/SKILL.md#annotation)补齐说明，记录核对范围并验证注释差异不改变行为，行为问题交 A。

## 6. A · 整改与自检

- [x] 6.1 保留 B 注释和既有证据，沿原 CR 逐条判断、整改并复验触发条件和相邻消费者。无须修改时说明依据。更新同一问题单的候选、结果、限制与复核建议，交维护者调度 B。

**A2 自检**　[原 CR-001 至 CR-005](review-signed.md#问题与整改)均已复现并修正。用最终 Release 候选重编运行 13 组检查，搬移安装版实测 OpenGL、Vulkan 和窄窗，确认前原件与最近记录不变。保存中关闭、目录换轮和超长项目分别以受控时序核对。保留 B1 注释及历次回执。[输入、结果与限制](review-signed.md#a2) · [候选清单](../../../../build/I02-D02-T01/A2/A2.json)。由 B 独立复验和判定。

**A3 自检**　沿用 6.1 对 [B2 退回](review-signed.md#b2) 的 CR-001、002、003 追加整改，保留另两项通过结论。仅在对应步骤或扫描实际交换后，才接受新的确认或取消输入。19 组检查、两次正式安装版实操、四次受控 Retry 窗口操作完成。原始触发、限制、一次目录拒写及重跑结果见 [A3 交接](review-signed.md#a3) 和[候选清单](../../../../build/I02-D02-T01/A3/A3.json)。本轮仍待 B 复核，不改变 7.1 的归属与状态。

**A4 自检**　沿用 6.1 处理 [B3](review-signed.md#b3) 的 [CR-001](review-signed.md#cr-001)、[CR-002](review-signed.md#cr-002)、[CR-003](review-signed.md#cr-003)。按原生按下与各目标首次显示的先后，隔离迟到的覆盖、关闭和停止扫描操作。新决定首次显示时等待桌面合成，失败时保留确认并重试显示。17 组定向检查和 21 次可见窗口实操通过，含 3 次正式搬移版及 18 次受控时序，核对 125 张取图。原 CR-004、005 保留 B 已通过结论。见 [A4 交接与限制](review-signed.md#a4)、[候选清单](../../../../build/I02-D02-T01/A4/A4.json)和[回执核对](../../../../build/I02-D02-T01/A4/audit.log)。7.1 仍由 B 独立复核签收。

**A5 自检**　沿用 6.1 处理 [B4](review-signed.md#b4) 的 CR-001、CR-002、CR-003 及新增 CR-006。新决定先预览，后续交换核对同一目标先前绘制的完成票据、桌面合成等待及按下时间。失败仍可取消或退回改名，失焦期间的普通交换不能批准新的处置。CR-004、005 回归通过。18 组定向检查和 38 次可见窗口实操通过，含 4 次正式搬移版与 34 次受控窗口，核对 290 张取图。见 [A5 交接与限制](review-signed.md#a5)、[候选清单](../../../../build/I02-D02-T01/A5/A5.json)和[证据核对](../../../../build/I02-D02-T01/A5/audit.log)。保留原勾选，7.1 待 B 复核。

**A6 自检**　沿用 6.1 处理 [B5](review-signed.md#b5) 的 [CR-004](review-signed.md#cr-004) 与 [CR-007](review-signed.md#cr-007)。等待提示移至原标题栏，切换时原地松开仍有效。预览完成后先绘制常亮按钮，以该按钮的交换回执隔离灰态按下。21 组定向检查及 38 次窗口操作完成，含 4 次正式搬移版、34 次受控窗口，核对 357 张取图。交换刚返回时的输入与已观察到常亮后的输入分开判定，见 [A6 交接与限制](review-signed.md#a6)、[候选清单](../../../../build/I02-D02-T01/A6/A6.json)和[回执核对](../../../../build/I02-D02-T01/A6/audit.log)。仅新增 CR-007 的 A 勾选，7.1 待 B 独立复核。

**A7 自检**　沿用 6.1 处理 [B6](review-signed.md#b6) 退回的 [CR-002](review-signed.md#cr-002) 和 [CR-004](review-signed.md#cr-004)。普通保存成功改变处置选项时，新 Close 重新取得显示和输入资格，仍有效的 Cancel 保持位置、焦点和手势。最终候选的 23 组定向程序和 29 次窗口操作通过，含 2 次正式搬移版与 27 次受控窗口，核对 223 张取图。中间键盘导航、同批取消及一次 Esc 后保存复测的记录见 [A7 交接与限制](review-signed.md#a7)、[候选清单](../../../../build/I02-D02-T01/A7/A7.json)和[回执核对](../../../../build/I02-D02-T01/A7/audit.log)。保留 6.1 和原勾选，7.1 仍待 B 独立复核。

## 7. B · 复核与签收

- [x] 7.1 独立核对最新候选、逐项复验、回归及注释。未通过沿原编号退回，误报由 B 有据撤回。正式问题全部关闭或撤回且证据充分后，分别签收代码正确性与注释可读性，标明最终版本、实际配置、覆盖与限制。

## 8. A · 最终验证、规格同步与归档

- [x] 8.1 比对双项签收与实际产品、构建及未跟踪输入。缺签或输入变化时保留现场并确定 B 复核范围。匹配后保留签收原件及仅重定位链接的阅读副本，执行 OpenSpec verify，逐项核对实现、场景和设计，在此记录版本、实际调度、CR 处置、最终验证、证据与限制。
- [x] 8.2 仅同步已验收的三份增量，核对原有场景保留、无漏合或重复，单项和全量严格校验通过后归档本 change。
- [x] 8.3 按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)移后复查工件、链接、活动列表和严格校验，追加收尾结果，更新[迭代入口](../../../../Docs/Iteration.md#current-stage)及 T01 归档链接。全部成功后才按模板复位问题单，失败保留现场。I02-D02-T02 交维护者调度，不自动启动。Git 交维护者。

<a id="final-verify"></a>
## A · 最终验证与 OpenSpec verify · 2026-12-31

**签收与调度**　维护者分别调度 Agent-A 开发、自检及整改和 Agent-B 独立首审、补注与复核。A1–A7、B1–B7 均为各自的 Codex 会话，具体档位、模型及推理级别待确认。X 是 A 的建议。B7 已分别[签收正确性和注释可读性](review-signed.md#b7-acceptance)。[CR-001](review-signed.md#cr-001) 覆盖、[002](review-signed.md#cr-002) 退出、[003](review-signed.md#cr-003) 取消扫描、[004](review-signed.md#cr-004) 位置与手势、[005](review-signed.md#cr-005) 目标区分、[006](review-signed.md#cr-006) 等待失败与返回、[007](review-signed.md#cr-007) 灰态误激活全部关闭，无撤回。

- [签收时的原问题单](../../../../build/I02-D02-T01/final/CodeReview.signed.md) SHA-256 为 `7a5ad6cfcb25fd7b30016345fd60e284e4a5dde8911f799b2297edeb8ca4098c`，[原任务表](../../../../build/I02-D02-T01/final/tasks.signed.md) 为 `70e8935d92beef6141cff15fa55729bf0021d33e276cd3ebb388b62008501a4d`。[原清单](../../../../build/I02-D02-T01/final/signed-inputs.json)为 `6fb8ebefeb50fb5226ee2ca81202b38faa0643e8719855478c3e6976cd6161a6`。[阅读副本](review-signed.md#handoff)由[路径核对](../../../../build/I02-D02-T01/final/paths.py)仅重定位链接。原件、校验脚本、临时工程及原始回执留在本机 `build/I02-D02-T01/`。
- [签收输入复核](../../../../build/I02-D02-T01/final/identity.log)确认 `v2.0@dbfd08871a90e71eed7694d6c80aed209a87775d`，暂存空，28 份未暂存及 9 份未跟踪（含两份源码和七份 change 工件）全部匹配。25 份产品、构建及随包输入合并 SHA-256 为 `40ef270636eea51161d018bbf618550bf1e8da20e0dcf64a489a2b06b9809b2e`。与 A7 相比两份源码仅独立注释变化，逐行核对宏、指令、续行与声明后复用同一 Release 程序和库。A1 至 B7 的 6,292 份证据摘要相符，另[重算 B7 记录](../../../../build/I02-D02-T01/final/b7-recheck.log)，35 次窗口和 338 张截图通过。
- Windows x64、VS 2022、MSVC 19.44、Release /MT。开发和搬移安装版 SHA-256 均为 `656a5ab155b720b3322ea9f6b115d838a810164c6033e23e98bc574b9f64ec25`。从仓库根用[隔离运行入口](../../../../build/I02-D02-T01/final/regress.ps1)与[复测入口](../../../../build/I02-D02-T01/final/rerun.ps1)在新目录实跑 B7 的 9 组程序与 A7 的双后端窗口，见[回执核对](../../../../build/I02-D02-T01/final/regression.log)和[摘要](../../../../build/I02-D02-T01/final/receipts.json)。通过的 8 次窗口包括 3 次正式搬移版、5 次受控时序，共 64 张截图。正式版在独立确认前保留原件 18 个实体与空最近列表，确认后更新一次。
- **单列异常**　首次 Vulkan 回放在再次发送 Ctrl+S 后[未见命名弹窗](../../../../build/I02-D02-T01/final/native-vulkan-1798721776484739800/third.png)，[预期确认位置](../../../../build/I02-D02-T01/final/native-vulkan-1798721776484739800/review.png)也没有覆盖按钮，脚本的[写入断言](../../../../build/I02-D02-T01/final/native-vulkan.log)失败。文件与最近列表未变，未计为有效确认，无法由脚本投递记录判断按键是否被应用接收。相同程序和脚本另开两个新项目，[重放](../../../../build/I02-D02-T01/final/run-native-vulkan.log)与[独立对照](../../../../build/I02-D02-T01/final/control-native-vulkan.log)均看到命名及独立覆盖并写入一次。未复现，首轮原因未确定。A7 早期 Esc 异常见 [B7 复查](review-signed.md#cr-007)，本次[再次核对](../../../../build/I02-D02-T01/final/run-carry-vulkan-close-12.log)也在一次 Esc 后保存成功。

| 增量与场景 | 直接实现及消费者 | 验收依据 |
|---|---|---|
| [选目录与命名](specs/editor-session-input/spec.md#L5) · 3 | [入口](../../../../Editor/Panels/Workspace.cpp#L1127)、[解析](../../../../Editor/Panels/DocumentSave.cpp#L51)、[目录与预览](../../../../Editor/Panels/DocumentSave.cpp#L203) | [A1 试用 13](#a-checks)覆盖收起 Assets、中文名、补一次后缀、原位更新、完整路径、同名子目录、选择消失和截断恢复。正常另存与重开手输路径 0 次，保留严格解析 |
| [失败原处修正](specs/editor-session-input/spec.md#L28) · 3 | [拒绝及恢复](../../../../Editor/Panels/DocumentSave.cpp#L108)、[确认](../../../../Editor/Panels/DocumentSave.cpp#L342)、[延后恢复](../../../../Editor/Panels/WorkspaceFeedback.cpp#L529)、[输入分界](../../../../Editor/Panels/PanelUi.cpp#L42) | [非法名称与占槽](../../../../build/I02-D02-T01/panel.log)、[只读失败](../../../../build/I02-D02-T01/gl/blocked.png)、[延迟恢复与新版本](../../../../build/I02-D02-T01/final/targets.log)、[连按重放](../../../../build/I02-D02-T01/final/replay.log)和[明确确认](../../../../build/I02-D02-T01/final/native-opengl.log)。草稿可修正，旧激活或旧操作号不批准新请求 |
| [快照与安全替换](specs/scene-document-persistence/spec.md#L5) · 5 | [来源](../../../../Editor/Session/SceneDocuments.cpp#L159)、[一次许可](../../../../Editor/Session/SceneDocuments.cpp#L435)、[写入策略](../../../../Editor/Session/SceneDocuments.cpp#L511)、[提交](../../../../Engine/Core/ResourceIO.cpp#L894)及[目标复核](../../../../Engine/Core/ResourceIO.cpp#L913) | 复核[拒写、取消和来源冲突](../../../../build/I02-D02-T01/files.log)、[提交竞争、越界](../../../../build/I02-D02-T01/race.log)。实测同长度替换、改名、过期确认和重新捕获。只新建禁止替换，普通 Save 沿用活动路径 |
| [工作区与后续动作](specs/scene-document-persistence/spec.md#L36) · 11 | [处置与安全返回](../../../../Editor/Panels/DocumentPanel.cpp#L315)、[原目标](../../../../Editor/Panels/DocumentSave.cpp#L172)、[文件及切根](../../../../Editor/Session/SceneDocuments.cpp#L542)、[完成](../../../../Editor/Session/SceneDocuments.cpp#L759)、[退出](../../../../Editor/Session/EditorSession.cpp#L1870) | 复核首次保存重开、目录及手输和最近入口、错误或取消、关闭场景再打开、先保存重试、长目标失效、放弃边界。实跑[保存期间再编辑](../../../../build/I02-D02-T01/final/gate.log)、[同版交错 76 组](../../../../build/I02-D02-T01/final/handover.log)、[决定键 12 组](../../../../build/I02-D02-T01/final/nav.log)和[取消键 16 组](../../../../build/I02-D02-T01/final/keytransfer.log)。[旧按下](../../../../build/I02-D02-T01/final/run-publish-opengl-slotpress.log)与[灰态](../../../../build/I02-D02-T01/final/run-fresh-opengl-gray.log)未退出，[常亮新点击](../../../../build/I02-D02-T01/final/run-fresh-vulkan-lit.log)只退出一次，[按住 Cancel](../../../../build/I02-D02-T01/final/run-publish-vulkan-hold.log)原地释放只关闭弹窗 |
| [保存后的项目目录](specs/editor-asset-browser/spec.md#L5) · 3 | [实际提交](../../../../Editor/Session/SceneDocuments.cpp#L825)、[根归属](../../../../Editor/Session/EditorSession.cpp#L903)、[更新通知](../../../../Editor/Session/AssetBrowser.cpp#L334)及[延后补扫](../../../../Editor/Session/AssetBrowser.cpp#L639) | 对照[旧扫描与截断](../../../../build/I02-D02-T01/catalog.log)和本次的[换轮](../../../../build/I02-D02-T01/final/turn.log)、[换根同号](../../../../build/I02-D02-T01/final/roots.log)、[筛选与打开](../../../../build/I02-D02-T01/final/picker.log)。提交和目录状态分开，旧观察不能吞掉新文件或跨项目污染 |

| 维度 | 结论 |
|---|---|
| 完整性 | [spec-driven 四类工件](../../../../build/I02-D02-T01/final/status.json)齐备，[签收时](../../../../build/I02-D02-T01/final/apply.json) 18/21。8.1 核对双签及终验，8.2 依赖同步与归档，8.3 依赖移后检查和登记。三项按流程逐项完成后解除相应 CRITICAL 提示 |
| 正确性 | [增量对照](../../../../build/I02-D02-T01/final/plan.log)为新增 3 条、修改 2 条，无删除或改名。5/5 条要求、25/25 个场景均有实现及证据，含原有 10 个场景。上述实跑和等效复用分别列出 |
| 一致性 | [五项设计决定](design.md#draft)与工作区持有草稿、按号恢复、提交处判定覆盖、按原意图继续和原项目补扫一致。沿用原有 v1、Scene 与主 View revision、单文件槽、输入及退出边界。正式构建不接入测试，未发现新增行为偏离或代码模式问题 |

未发现未实现的要求、漏验场景或设计偏离，没有跳过的核对项。保留一次未复现的窗口回放限制。可见窗口限本机两后端 1280 × 720、96 DPI。较窄窗口、放大间距与字体参照已签收实测及受控布局。合成故障、失焦和轮询交错受控，截图不证明物理扫描时刻。未覆盖所有驱动、输入法、文件系统或多进程协同写入，无性能结论。仅验收 T01。

<a id="archive-result"></a>
## 归档结果 · 2026-12-31

- [同步记录](../../../../build/I02-D02-T01/final/sync.log)和[逐条回读](../../../../build/I02-D02-T01/final/recheck.log)确认三份增量各合并一次。[项目目录](../../../specs/editor-asset-browser/spec.md)新增 1 条，[会话输入](../../../specs/editor-session-input/spec.md)新增 2 条，[场景文档](../../../specs/scene-document-persistence/spec.md)修改 2 条。新增 15 个场景，修改范围内原有 10 个场景逐字保留，其余要求未变。移前严格校验[单项](../../../../build/I02-D02-T01/final/strict-change.json) 1/1、[主规格](../../../../build/I02-D02-T01/final/strict-specs.json) 57/57、[全量](../../../../build/I02-D02-T01/final/strict-before.json) 58/58。
- [移前清单](../../../../build/I02-D02-T01/final/list-active.json)仅此 change，19/21。两项未完成提示分别对应同步归档和移后核对。按维护者指定顺序运行 `openspec archive unify-scene-save-workflow --skip-specs --yes --json`，[回执](../../../../build/I02-D02-T01/final/archive.json)确认未再次写入主规格。[移前](../../../../build/I02-D02-T01/final/before-move.json)与[移后](../../../../build/I02-D02-T01/final/after-move.json)比对 8 份工件，含元数据、提案、设计、任务、三份增量和签收阅读副本，迁移时逐字节一致。随后[重定位链接](../../../../build/I02-D02-T01/final/relocated.log)。[签收阅读副本](review-signed.md#b7-acceptance) SHA-256 为 `e96c1b9fa1dd85b41fbaee2e35c4b3055a968953a3ea929709dfaf0d25f23aee`，相对原件仅链接目标变化。
- 归档后[重查增量](../../../../build/I02-D02-T01/final/post-sync.log)无待合并，[活动列表](../../../../build/I02-D02-T01/final/list-after.json)为空，[主规格](../../../../build/I02-D02-T01/final/specs-after.json)与[全量](../../../../build/I02-D02-T01/final/strict-after.json)严格校验均通过 57/57，仅有 INFO 提示。
- [I02-D02-T01](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t01) 仅由本 change 承接。[前置 D01](../2026-12-31-place-project-models-and-assign-assets/tasks.md#d01-acceptance)已完成，首次命名、覆盖、失败恢复、五类处置及目录可见性均通过，覆盖[试用 13](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)。[I02-D02-T02](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t02) 可调度，按内容识别保存点。T03 至 T05 依次负责刷新采用、阴影重开与导出。D02 整体验收尚未到期，[I02](../../../../Docs/Iteration.md#i02) 保留在活动计划中。未开始下一项，Git 交维护者。

**最终结论**　[移后核对](../../../../build/I02-D02-T01/final/links-moved.log)通过，17 份文档中 1,626 个本地链接和 356 个锚点均可达。8.1–8.3 已按依赖完成，任务 21/21，OpenSpec verify 的三项收尾提示全部解除，无未关闭的 CR。保留上文单列的首次 Vulkan 回放异常及两次复测。按[复位前检查](../../../../build/I02-D02-T01/final/check.py)核对签收输入、工件、任务、承接关系、规格、迭代入口和链接，全部成功后才按模板复位活动问题单。
