# Tasks

## 1. A · 核准候选与现有动作

- [x] 1.1 获实施授权后核对 [I01-D01-T04](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01-t04)、[T03 签收](../2026-12-21-integrate-editor-icons/tasks.md#archive-result)、分支和实际输入。在 `build/I01-D01-T04/` 隔离设置、可写场景、脚本和回执。按[试用 16、19](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)记录改前窗口、消息序列、选项位置和两端 Window 行为，未复现项注明条件。旧图只作定位参考。
- [x] 1.2 按[动作设计](design.md#action-routing)核对 File、Edit、View、底栏和变换工具的入口、键位、目标和禁用原因。共用同一动作的资格与执行入口，实点对照 F11、Ctrl+Shift+I、删除、Undo/Redo、打开与保存，记录每次激活的结果及历史变化。另查切页与折叠、重置与视口显隐的差异。同步[运行指南](../../../../Runtime/Runtime.md)。
- [x] 1.3 按[输入场景](specs/editor-session-input/spec.md)验证文本和组合输入、模态、手柄、导航、Repeat、失焦与暂停同批恢复。核对首次按键、焦点与最终目标，确认没有重复执行或穿透拾取。对照打开时冻结、保存中继续编辑以及选中对象失效，检查合法动作未被整批误禁。必要时补[输入归属说明](../../../../Docs/Architecture/Scene.md#editor-input)。

## 2. A · 统一当前状态与可操作详情

- [x] 2.1 按[来源与优先级](design.md#feedback)接入稳定摘要和可展开详情。并发推进保存、导入、视口准备与一项失败，记录各自目标、阶段和摘要选择。确认文件路径、未命名和脏状态可见，CPU 就绪、实例化和实际参绘有区别。收起详情后检查工作继续，隐藏日志、图明细和预览不新增昂贵需求。
- [x] 2.2 为失败提供定位、明确复制及安全重试路径。用无效文件目标、缺失模型和可修复冲突核对实际路径、原有 Assets 定位、含百分号及长文本的复制结果、剪贴板不可用退路、重新确认和成功恢复。再次操作前替换文档，验证旧入口不能越权写入或创建实例。按新入口更新[安装指南](../../../../Docs/Build.md#runtime-install)与[随包说明](../../../../Runtime/Runtime.md)。
- [x] 2.3 按[帧结果归属](design.md#frame-evidence)关联首错、附因、原文档和当前主视口事实。对照正常输出 → 主图失败 → 安全 UI 保留旧图或占位 → 匹配恢复，检查首错可查、恢复后解除报警，旧图没有新交互资格。加一组独立离屏成功、取消或换同名文档后迟到的反例，证明无关结果不能误报恢复。核对无票据和终止边界，不改变提交、发布与退出合同。同步[稳定的帧结果说明](../../../../Docs/Architecture/Lifetime.md#history-commit)。
- [x] 2.4 按[截图场景](specs/editor-screenshot-capture/spec.md)接入统一详情。关闭 File 后跟踪三种来源，核对队满和无来源拒绝、取消等待、文档替换、越过提交边界、实际路径与失败。构造按下取消后原请求结束且同槽复用，松开不取消新任务。对照隐藏主视口时仍合格的窗口截图，检查真实文件和原身份，更新[截图操作说明](../../../../Runtime/Runtime.md)。

## 3. A · 稳定命中与后端设置

- [x] 3.1 按[稳定交互](design.md#stable-targets)处理动态换行、条件行、滚动范围和控件身份。重放试用 16，在 Vulkan 浮动 View Settings 中启用雾、景深、Bloom 与阴影，展开 Shadow diagnostic，固定指针与滚动，反复交替等待、就绪、长错误与恢复。对照同尺度截图、选项矩形、实际选中项及次数，确认消息更新不使弹窗或命中移动。另查底部字段输入、拖动和目标失效。
- [x] 3.2 在停靠、窄栏和专注下复查窗口标题、底栏、资产及详情的长消息。观察草稿、插入点、焦点、按钮位置和禁用语义。切屏与主动调整大小后按新布局再点击，验证没有旧位置命中。核对同状态下的 OpenGL 代表路径，保留英文和 T03 图标退路。
- [x] 3.3 按[同步条件](design.md#window-sync)完成试用 19。Vulkan 实查 FIFO 只读且指针、键盘均无同步意图。对照未确认、重建及既有不支持请求。OpenGL 实切 0/1，比较请求、原生确认、失败后原值及恢复。两端独立提交标题。无法自然触发的无读回和拒绝条件用隔离输入检查，分列实跑证据。更新 `Window` 指引，核对与[原生宿主](../../../specs/native-window-host/spec.md)及 [Vulkan 呈现](../../../specs/vulkan-window-presentation/spec.md)一致。

## 4. A · D01 联验与交审

- [x] 4.1 按[构建与启动说明](../../../../Docs/Build.md#developer-build)构建 Debug / Release，在 OpenGL、Vulkan 上记录程序、包、资源、设置及设备身份。Debug 双端启动，Release 实际窗口覆盖上述跨模块流程。分别登记真实操作、受控故障、可复用的前序回执与缺口，不能以脚本退出码代替可见结果。
- [x] 4.2 对照 [D01 整体验收](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01)，从新配置最大化打开[参考场景](../../../../Assets/Scenes/ForwardReference.scene.json)，不挪面板选灯、改照度、看画面、开资产和诊断。检查还原、缩放、手动停靠、小窗退出后重启最大化及恢复自定义布局。覆盖 1280×720、最大化、小窗和 100% ↔ 150%，实看菜单遮挡、图标、焦点、命中、小窗打开和视口恢复。沿用 [T02 英文决议](../2026-12-21-improve-editor-readability-and-dpi/design.md#scope-decision)，取消的中文专项不计通过。逐项登记 T01–T04 与试用 16、19 的结果。
- [x] 4.3 复查显式尺寸、隐藏和[固定输入](../../../../Docs/Build.md#runtime-benchmark)。沿用 [T03 配方](../2026-12-21-integrate-editor-icons/tasks.md#final-verify)前核对输入和版本。双端用同一参考场景、画质与叠加短跑，记录实际客户区、display/render、有效矩形、工作量、交换条件及布局隔离。条件变化时更新[复测说明](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#replay)，不作性能结论。
- [x] 4.4 核对工作区、未跟踪输入、链接及 change 与全量严格校验。在[问题单](review-signed.md#handoff)登记基准、候选、差异、消费者、入口、证据和限制，按[调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)说明 B 档位建议与风险。更新迭代入口和任务状态，交维护者调度首审。

<a id="a1-checks"></a>
### A1 · 2026-12-22 开发与自检

基准 `v2.0@61bdc377a8529d757d87a04c7111606618b6e1c6`。改前无暂存，迭代入口和活动计划两处未暂存，当前 change 七个未跟踪文件。确认 T03 已归档，唯一活动 change 为本项。[A1 交接](review-signed.md#handoff)登记版本与检查入口。以下路径相对 `build/I01-D01-T04/`，脚本、测试设置、可写资产、改前副本和截图均留在该目录。

**改前**　`stage-before.log` 复算 T03 A3 清单、B3 产品输入、41 项夹具、13 图标和 381 包。`before-vulkan`、`before-opengl` 使用 T03 签收链上的 Release 副本，程序 SHA-256 前缀 `960b7bc3b655`。1280×720、96 DPI，参考场景的普通回执未自然复现试用 16 的跳动。试用 19 复现 Vulkan 可取消勾选但仍 FIFO 并报拒绝，OpenGL 可切换。对照 `window/toggle/open/point/still` 原图，不以历史截图代替重放。

**正式候选**　`cmake --build build --config <配置> --target Physara --parallel 7 -- /nr:false /v:minimal`。统一历史判断后首轮编译发现一处遗留调用（`Release1.log`），修正后 `Release.log`、`Debug.log` 成功。两端使用 `review/bin/<配置>/Physara.exe`，副本与构建输出同字节，保留原包、资源及场景，分例设置 LOCALAPPDATA。`run-<目录>.log` 首行是输入顺序，`state.jsonl` 记录客户区、物理 DPI、最大化和焦点，PNG 按原像素检查。

| 对照 | 结果与复查入口 |
|---|---|
| T01、T02、T03 联验 | `lightflow` 首次可见 2560×1417 最大化。打开 ForwardReference，不移面板切 Direct Lighting，选方向光 96 → 24 lux，`lit/dim` 同区域球面均值 52.77 → 24.10，打开 Assets、Diagnostics。还原 1280×720 后改为 60 lux 并从另存 JSON 复算。`work` 中 HDR 准备阶段的旧色不作照度证据。`vkTitle` 把 View Settings 停靠到 Viewport，740×430 退出，`persist` 重新最大化，同组 DockId 6，Inspector 在 2。`restore` 小窗点 Reset 恢复视口并打开场景。首次窗口被遮挡时先核对初始最大化，再还原、移到可点击区域、回主屏最大化后操作。 |
| 动作及输入 | `gl` 用底栏进入专注、F11 返回，长按 F11 只进入一次，View 返回。View 隐藏 Inspector，Ctrl+Shift+I 恢复。菜单删灯、Ctrl+Z/Y、菜单撤销、Delete 和再撤销逐次对照层级。关闭视口后重置再撤销只隐藏视口，重做恢复。跨 96 → 144 → 96 DPI 复看菜单、图标、窄窗 Details 和返回命中。`vk/held` 路径模态内 F11 未穿透。底区换页、收起与单面板开关分开核对。 |
| 文件及定位 | `recover` 无效另存保留原路径和含 % 的目标，详情重新进入空白确认框，修正后 #2 成功。缺少 `NotFound%##.gltf` 显示导入失败，Ctrl+N 后为未命名、旧重试禁用。`conflict` 仅对隔离模型追加空白制造固定来源冲突，回到原字节后重新另存成功。 |
| 截图和试用 19 | `vk` 在 File 选三种输出，退出菜单看 Capture。`audit.log` 解析实际文件头，SceneHDR 602×451，ViewOutput 602×601，FrameOutput 1280×720，隐藏视口仍可产生第 4 笔窗口截图。`vk/fifo,keyboard` 只读，`vkTitle/titleok,caption` 核对标题。`gl/sync1,sync0,again,titleok,caption` 请求与生效依次 1 → 0 → 1，标题独立生效。 |
| 显式、隐藏及固定输入 | `smoke.py` 沿用 T03 配方并核对旧个人布局。Debug 两端隐藏 10 轮。Release 两端 `--hidden --width=1280 --height=720 --benchmark-scene=Assets/Scenes/ForwardReference.scene.json --benchmark-warmup=3 --benchmark-samples=6 --benchmark-vsync=1`。RTX 4080 Laptop，LUID 87133，OpenGL 4.6 / 621.01，Vulkan driver 2604679168。客户区及帧缓冲 1280×720，display/render 均 602×601，有效矩形 [0,75,602,451]，Forward、无 AA、叠加开启、12 绘制项和 3 灯。GL interval 1 票据 198–203，Vulkan FIFO 229–234。个人 ini 未变。原复测条件不变，无性能结论。 |

**隔离验证**　`probe.py`、`probe.ps1 review` 的改写和编译限于测试副本。`probe-review.log` 逐项记录输入与改写摘要，链接同一轮 Release 库和其余 Runtime 对象。`DiagnosticProbe.exe` 的故障、延时、输入替换和观察记录均不进入产品。核对现有回执与实窗，分别判断业务终态和控件命中。

- **试用 16**　`steady` Vulkan 开启 Physical Lighting、Analytic、Physical 景深、Low Bloom 和 Shadows 后浮动 View Settings。参考场景无雾介质且为正交相机，按实际限制提示。先打开 Shadow diagnostic 再固定指针 (519,660)，交替注入等待、就绪、长错误和恢复正文。扣除弹层首次隐藏量测，Point 行 84 次均从 (472,650) 开始，203 次锚点与滚动范围一致。`point/fixed/fixed2` 同一 197×19 区域逐字节一致，实际只选中一次 Point。Bloom 草稿 0.44 左移插入 2，回车只提交一次 0.424，核对另存结果和 `report` 全文。`flow` 另查 OpenGL 停靠模式，展开后 Point 均在 (1048,583)，选中一次。
- **帧归属**　`frames` 在主路计划处拒绝后走正常退路。`old/causes/still` 安全 UI 显示只读旧色，保留文档、首错、附因和故障首票 220。注入普通完成但显示旧色及无票据取消均不恢复。匹配后 `recovered` 转历史。再禁用保留得到占位，同路径重开 Scene 0:2 → 0:3，旧记录仍属前者，新故障首票 504。独立离屏分支核读真实消费者，并以回执替身验证反例，未额外创建第二路原生提交。停止路径按代码核对，无设备丢失注入。
- **截图**　`slots` 按住 #1 后同槽换成 #4294967297，释放没有取消意图，新点击才发出该编号。延迟文件结果，#4 已提交时取消被拒，最终为 Saved。`backends` 真队列填三槽，第四笔拒绝，暂停轮询确认 #1 Cancelling 后 Cancelled，另两笔保存。无来源拒绝单列。`stale` 等待 GPU 时切同名文档，#1 标记前场景过期，阻塞测试输出目录使 #2 失败，无成功路径。
- **窗口**　`backends` 在未确认、实际调整窗口大小、附有拒因和恢复 FIFO 的快照上试鼠标及键盘，未产生同步意图。`requests` 覆盖 GL 无确认、请求 0 仍确认 1、长拒因和恢复。在标题中移动插入点后输入 X，保留 `New TitlXe` 并独立提交。失败和无读回为界面输入替身，未使真实 WGL 或交换链故障。
- **输入及并行状态**　`requests` 注入 Repeat 和同批失焦、最小化、零帧缓冲及恢复，F11 未重放。暂停文件推进，打开冻结时 Delete 被拦截，Edit 三项变灰。另存 #3 时删除灯，保存完成后仍为 Unsaved changes，撤销后用 Ctrl+S 保存。`owners` 实拖手柄到 0.5449，F11 和 Delete 未穿透，插入中断批次后预览回到 0。`navigation` 选择 Navigation camera，右键捕获期间触发 F11 无切换，释放后可再进入及退出专注。`copy` 在 Assets 路径输入中把组合字符和 F11 送入会话事件序列，草稿仍可插入。未使用系统 IME 候选窗。
- **并发及复制**　`flow` 延时保存和模型推进，叠加准备等待及无截图来源，首项为 Capture issue。Scene 页显示保存 #2 目标、导入 #1 路径及 Loading → CPU ready → Instantiated。关闭详情后作业完成，独立成功不清除截图故障。`locate` 在隔离资产引发的真实冲突详情点击定位，进入 Assets 的固定模型、源 scene 0 和 CPU 版本。实际参绘仍按固定模型与匹配视口判定。`copy` 用隔离平台回调验证 323 字节含 % 和 ### 的原文、不可用及读回不符，核对三个可见结果，未改系统剪贴板。隐藏需求按工作区、缩略图与诊断的直接消费者核读，未做性能推断。

**边界与复查**　`audit.py` 检查像素、事件、另存值、文件头与停靠，`manifest.py check` 复算 A1 全量输入。沿用 T01 布局迁移、T02 英文范围与 T03 已签收的资源授权、安装及图标失败退路，未重新打包、测中文专项、测试所有显示器排列、强制驱动故障或跑长期基准。D01 为 A 联验记录，最终结论等 B 双签和 A 收尾。

**交审校验**　`git diff --check`、`git diff --cached --check` 和 13 份 Markdown 的 355 条本地链接、175 个锚点检查通过。`openspec validate unify-editor-actions-and-feedback --strict --no-interactive` 通过，全量 `--all --strict --no-interactive` 为 58/58。活动列表只含本项。A 已完成 1.1–4.4，待 B 首审。

## 5. B · 首审与注释

- [x] 5.1 B 按[审查规范](../../../../.agents/skills/physara-review/SKILL.md)独立核对候选、配置、动作归属、异步命中、文档与帧身份、截图取消、同步条件及 D01 联验。通读涉及的完整第一方文件并补齐注释。记录实跑、复用、限制和正式 CR 或无发现依据。

## 6. A · 整改与自检

- [x] 6.1 A 保留原编号、B 注释和历史证据。逐项复验触发条件和相邻回归，无需改动时给出依据，误报交 B 核实。更新候选、限制及复核建议，交维护者调度。

## 7. B · 复核与双项签收

- [x] 7.1 B 核对最终差异、所有 CR、受影响的回归与注释。未通过沿原编号退回。全部关闭或有据撤回后记录实际配置、版本和证据，分别签收代码正确性及注释可读性。

## 8. A · 最终验证、同步与归档

- [x] 8.1 A 核实双项签收与实物，产品或构建输入变化交 B 复核。保留签收原件和可追溯的阅读副本，完成最终验证与 OpenSpec verify。在本文件记录实际调度、候选、CR 结论、注释覆盖、各场景、D01 联验依据与验证限制。
- [x] 8.2 A 按验证范围同步三份增量并复算原要求及场景，已同步内容不重复合并。按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)移动后检查工件、链接、活动列表和严格校验，追加结果。核对 T04 全部承接，D01 全部通过才登记整体验收并给出 [I01-D02](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02) 开发档位与理由。I01 保留活动计划，全部成功后按模板复位问题单，交维护者。

<a id="final-verify"></a>
### A · 最终验证与 OpenSpec verify · 2026-12-22

**签收链**　I01-D01-T04 · `unify-editor-actions-and-feedback`。维护者手动调度，按 A1 → B1 → A2 → B2 → A3 → B3 → A4 → B4 → A5 → B5 → A 收尾串行进行，B1 至 B5 为同一独立审查会话。A 最后建议 Y，A、B 的实际模型、推理级别及档位未获确认，记为待确认。B1 登记 11 项。B2 通过 8 项并新增 CR-012，B3 累计通过 11 项并新增 CR-013，B4 累计通过 13 项并新增 CR-014。[B5 双项签收](review-signed.md#b5-acceptance)覆盖 21 份第一方 C++ / CMake 文件及随包说明。2 项 P1、12 项 P2 均通过，无撤回。详见[逐项记录](review-signed.md#问题与整改)。

以下路径相对 `build/I01-D01-T04/`。`v2.0@61bdc377a8529d757d87a04c7111606618b6e1c6` 加空暂存区、27 个未暂存及 8 个未跟踪输入，与 `B5/inputs.json` 的 35 项完全一致。`B5/products.json` 的 22 项产品清单 SHA-256 为 `0a103ad993dd73f2c9f21825155d31d730213c86e3560b9e32afca7a31ea5e41`。B5 相对 A5 只补 Workspace.hpp 与 WorkspaceFeedback.cpp 注释、问题单和 7.1。核对非注释字节、行尾、指令、宏续行和行号依赖后复用 A5 对应构建。

- `final-verify/CodeReview.signed.md` 逐字节保留问题单，SHA-256 为 `3873d5439141a7b099a9a60e62300feed19eb3ed028bd0642b1fb777e9a98533`。[阅读副本](review-signed.md#handoff)仅重定位链接。`final-verify/before/`、`signed.json`、`initial.json` 留存签收输入、原主规格和摘要。`signed.json` SHA-256 为 `5dec2017b15e2428d7f5e647a3310cace4d3abbeae2581ea020613abf46980db`。
- 改动前从根运行 `B5/verify.py final`、`B5/audit.py` 和 `A5/audit.py`，复算 A5 的 1218 项及 B5 的 1111 项证据。B5 的 16 例实窗、92 张前台截图与 A5 有效对照均匹配。按配置核对 27 库、381 个 Shader 包、13 个图标、Debug 4 份及 Release 41 份原夹具。程序 SHA-256 前缀为 Debug `0e3461837415`、Release `6626820f6f9b`，探针为 `41e39b2a1210`。未改产品或重建签收程序。

**核验方法**　按 OpenSpec 1.13.2、`spec-driven` 的 `status` 和 `instructions apply` 读取提案、设计、三份增量和任务。行号以 B5 为准。下表同时核对实现、直接消费者和场景回执。早期回执只沿用未改变的行为，后续修正按对应复核结果判断。

| 维度 | 核对结果 |
|---|---|
| 完整性 | 四类工件就绪，三份增量共 6 项新增要求，无修改、删除或改名。首次任务检查 17/19，8.1 和 8.2 列为两项未完成。8.1 随本节核验补勾。8.2 包含移动后的检查，按工作流在归档后补勾 |
| 正确性 | 6/6 要求、14/14 场景有实现和证据，见下表。没有未覆盖的产品场景。原生故障与受控输入的区别见验证边界 |
| 一致性 | 六项设计决定与会话、面板、窗口宿主和 Runtime 的分工一致。命名、文件归属及借用期沿用既有约定。无新增持久状态机、全局事件总线或测试依赖。未见设计冲突及代码模式偏差 |

| 要求和场景 | 对应实现及验证 |
|---|---|
| [动作一致性](specs/editor-session-input/spec.md) · 文件与历史、面板与工具、输入中断 3 项 | `Workspace.cpp:1023–1145,1489–1573,1793–1824`、`WorkspaceLayout.cpp:253–323,371–504`、`EditorSession.cpp:855–969,1180–1238`。核对统一资格、按键顺序与最终目标。A1 的文本、模态、手柄、导航及暂停，CR-001、009、010 的换版、混合批次、保存后继续编辑和撤销，B3 的返回后续按键均有对照 |
| [稳定命中](specs/editor-session-input/spec.md) · 展开阴影菜单、输入与目标失效 2 项 | `PanelUi.cpp:15–58`、`Workspace.cpp:321–388,649–778`、`PhysicalInspector.cpp:629–676`、`WorkspaceFeedback.cpp:131–464`。试用 16 见 [A1](#a1-checks) 的 steady、flow。B2 核对材质输入位置。CR-007、012、014 覆盖跨组、滚动、换文档和换正文。故障消失不挤走仍有效的手势，失效后旧释放不接管新操作 |
| [摘要和详情](specs/editor-diagnostics/spec.md) · 并发、定位重试、窄窗 3 项 | `WorkspaceFeedback.cpp:478–625,744–969`、`SceneDocuments.cpp:316–341,553–612`、`EditorSession.cpp:196–224,1316–1368`。A1 flow、copy、conflict 与 B5 定位覆盖实际入口。CR-003 区分保存和跟进，CR-011、013 保留极窄入口、选择查询及逐笔阶段。CR-014 另验失败时继续复制和新文档接管 |
| [帧归属](specs/editor-diagnostics/spec.md) · 保留画面与恢复、异文档与后续失败 2 项 | `Runtime/Frame.cpp:1148–1274,2459–2462,3319–3345`、`EditorSession.cpp:196–224,1659–1757`、`WorkspaceFeedback.cpp:628–741`。CR-002、004、005 复核主图、独立出口、交换和交互资格。A1 同名换代、A2/B2 延后拾取及双路，B5 restore、peerinsert、renew 均与首错身份及历史解除条件一致 |
| [窗口同步](specs/editor-diagnostics/spec.md) · Vulkan 确认与只读、OpenGL 请求未确认 2 项 | `Workspace.cpp:933–1021`、`Platform/WindowSettings.cpp:92–195`。试用 19 对照 A1 backends、requests 的确认缺失、拒绝、恢复及标题，实窗复核 FIFO 只读和 GL 请求与实际区间。未从帧时长推断交换策略 |
| [截图跟踪](specs/editor-screenshot-capture/spec.md) · 指名取消、拒绝与旧结果 2 项 | `Runtime/Main.cpp:472–510`、`ScreenshotReadbacks.cpp:55–171,218–273,611–659`、`WorkspaceFeedback.cpp:178–363`。A1 核对三种来源、失效和越过提交边界。CR-007、008、013 对照结果插入、旧故障、同槽高位编号及文件发布。B5 shot 复核换组后仍能复制原文 |

<a id="d01-acceptance"></a>
### D01 整体验收 · 2026-12-22

**结论**　按维护者确认的英文和窗口图标范围通过。承接 [T01 布局](../2026-12-21-establish-default-editor-workspace/tasks.md#final-verify)、[T02 文字与 DPI](../2026-12-21-improve-editor-readability-and-dpi/tasks.md#final-verify)、[T03 图标交付](../2026-12-21-integrate-editor-icons/tasks.md#final-verify)及本项动作与状态。试用 10 由 T01、T02 与本次联验覆盖，T04 直接承接[试用 16、19](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)。试用 21 中文专项已由维护者取消，不计为通过，计划文字待 C 同步。图标限运行中主窗口及工作区，不含 exe 图标，文件夹与场景卡片仍由 I02-D01-T02 承接。

**本轮实跑**　`final-verify/` 使用签收程序、独立设置与可写资产副本。`windows.py`、`cases.json`、`run-<用例>.log`、同名目录的 `state.jsonl` 与 PNG 对应 6 例窗口和 38 张前台截图。`audit.py` 复算以下结果。

- `lightflow` 从全新配置启动 Vulkan，首次可见即最大化 2560×1417。打开 ForwardReference，不拖面板切 Direct Lighting，选方向光 96 → 24 lux，球面选区 (899,486) 172×127 的 RGB 均值 52.77 → 24.10，实看 Assets 和 Diagnostics。还原至 1280×720 改为 60 lux，从另存的场景文件读回一致。
- 首次拖动 `lightflow` 没有改变分组，`persist` 仅作为原布局和 GL 同步对照。另用 `custom` 实际把 View Settings 从右栏拖入 Viewport，740×430 退出。`restart` 用同一布局启动 OpenGL，重新最大化，Viewport 与 View Settings 均为 DockId 6，Inspector 为 2。核对 96 → 144 → 96 DPI 的小窗和恢复。小窗重置、打开与显式单边尺寸分别沿用 A1 restore、T01 正式检查，菜单、图标、焦点与跨屏命中结合 A1 和 B2–B4 记录。
- `custom/fifo` 显示只读 FIFO 及已确认结果。`persist/on,off,again` 操作 GL，实际区间和请求均为 1 → 0 → 1。`parallelvk` 在导入拒因上按住时放行文件失败，原地释放和滚动后另点各复制 91 字节。`replaced` 同样按住但成功换文档，旧释放无复制。两例以同版探针控制回执时机和隔离回调。
- `smokeSeal.py` 双端 Debug 隐藏启动各 10 轮。Release 沿用 1280×720、96 DPI、ForwardReference、预热 3 帧采 6 帧，OpenGL 间隔 1 票据 201–206，Vulkan FIFO 236–241。RTX 4080 Laptop，LUID 87133，显示与渲染均为 602×601，有效区 [0,75,602,451]，Forward、无 AA、12 绘制项、3 灯、叠加开启。采样布局未改写，两端正常退出，原复测条件不变。

**验证边界**　未重跑所有旧布局迁移、安装、资源授权及故障组合。沿用前序未受影响的相应签收。受控故障和快照不能证明真实驱动丢失、交换链过期、系统剪贴板或 IME 候选窗故障。选区比较限同尺度、同一场景，不作全画面或性能结论。D01 通过只解除 I01-D02-T01 的前置，默认受光与后续编辑联动归 I01-D02。I03-D02-T06 仍需在其最终候选上汇合前五个 D 的证据。

**同步复算**　按 `status` 列出的全部路径和一次 `instructions specs` 规则快照，在保留原 Purpose、原要求、原场景及顺序的前提下逐条追加。三份原文均为合并结果的原字节前缀。下表按要求数和场景数分别计数。`final-verify/specmerge.py` 再次比对时无待合并项，`merged.json` 留存同步摘要。

| 主规格 | 要求 | 场景 |
|---|---:|---:|
| [editor-diagnostics](../../../specs/editor-diagnostics/spec.md) | 4 → 7 | 4 → 11 |
| [editor-screenshot-capture](../../../specs/editor-screenshot-capture/spec.md) | 5 → 6 | 11 → 13 |
| [editor-session-input](../../../specs/editor-session-input/spec.md) | 15 → 17 | 41 → 46 |

同步后规格严格校验 57/57，活动 change 单项通过，全量 58/58。归档前进度 18/19，仅 8.2 的归档后检查仍待完成。按维护者本轮授权执行归档，不重复合并。

<a id="archive-result"></a>
### 归档结果 · 2026-12-22

- **移动**　`openspec archive unify-editor-actions-and-feedback --skip-specs --yes --json` 已移至 `openspec/changes/archive/2026-12-22-unify-editor-actions-and-feedback/`。移动前后将元数据、提案、设计、三份增量、任务和签收阅读副本逐一比对。`final-verify/before-move.json` 与 `after-move.json` 一致，8 份原件均无字节差异。移动后仅重定位工件的相对链接并补记收尾结果。[签收阅读副本](review-signed.md#b5-acceptance)按签收原件重算一致，SHA-256 为 `ab7e38ab938ccab298aa82351efe5bf1047f542b2d7a2947ce057b734a918ef5`。
- **承接**　[计划 T04](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01-t04) 仅对应本 change，T03 已归档。[D01 联验](#d01-acceptance)通过，试用 16 和 19 的证据供 [I03-D02-T06](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d02-t06) 最终复查。未纳入的项目切换、目录与场景卡片仍按 I02 计划执行。下一可调度项 [I01-D02-T01](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t01) 等待维护者指定。[D02 建议 M 档](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02)，I01 继续在活动索引中，I02 的前置仍是 D02 整体验收。
- **复核结果**　归档后活动列表为空，三份增量各出现一次，原要求及场景全部保留。主规格和全量严格校验均为 57/57。核对 17 份文档中的 522 条本地链接和 264 个锚点引用，无断链。归档 tasks 共 19/19 完成，原 8.1、8.2 两项待办已按顺序关闭。OpenSpec verify 的完整性、正确性和一致性检查无遗留问题。完成上述核对后按模板复位活动问题单，Git 由维护者提交。
