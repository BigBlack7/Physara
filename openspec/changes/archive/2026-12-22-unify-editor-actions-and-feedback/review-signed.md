# Code Review

[当前工作](../../../../Docs/Iteration.md#current-stage) · [审查规范](../../../../.agents/skills/physara-review/SKILL.md) · [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) · [调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)

<a id="handoff"></a>
## 本轮交接

| 项目 | 记录 |
|---|---|
| 状态、轮次与下一责任人 | [B5 已分别签收代码正确性和注释可读性](#b5-acceptance)。CR-001 至 014 全部通过，交 A 核对签收输入并完成 8.1、8.2。D01 待收尾。 |
| 完整任务编号、change 与审查边界 | [I01-D01-T04](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01-t04) · [unify-editor-actions-and-feedback](proposal.md) · [设计](design.md)及三份增量。核对动作资格、异步反馈、帧归属、截图、Window 和 D01 联验。保留英文决议及原键位，不含 D02 功能、平台策略或场景格式变化。 |
| A / B 会话及候选版本 | Agent-A 开发会话，Agent-B 独立审查会话。`v2.0@61bdc377a8529d757d87a04c7111606618b6e1c6` 加下列工作区，A1 产品清单 `products.json` 的 SHA-256 为 `9f184554e3904ed58ee3a54e9853924d67d0cce079910273152eb70ed52d6ed8`。前轮受审 [A2](#a2) 产品摘要前缀 `6b590bc325e7`，[B2](#b2) 补注释后为 `5e88870b56fa`。[A3](#a3) 交审产品摘要前缀 `13a801edd997`，[B3](#b3) 补注释后为 `d1a0f857ddbd`。[A4](#a4) 交审产品摘要前缀 `636e4e3294c9`，[B4](#b4) 补注释后为 `2de70b7ff457`。[A5](#a5) 交审产品摘要前缀 `0b678722028d`。[B5](#b5) 签收产品摘要前缀 `0a103ad993dd`。 |
| A 建议的审查档位 | **Y · GPT-6.3 Astra · xhigh**。本轮只有一项 P2，场景和帧共用定位代码。建议分别反查文件失败与成功换代、同文替换、主动滚动和两路帧恢复，确认只对仍有效的目标保留命中，复核相关注释。 |
| B 实际审查配置 | B1 至 B5 为同一独立 Codex 会话。实际调度档位、具体模型及推理级别待确认。B4 实跑 Release 双后端，Debug 复用 A4 对应候选证据。B5 实跑 Release 双后端，Debug 复用 A5 对应候选证据。 |
| 检查入口、覆盖与限制 | [B5 签收输入及限制](#b5) · [A5 候选与复核入口](#a5) · [B4 复核与限制](#b4) · [A4 候选与自检](#a4) · [B3 复核与限制](#b3) · [A3 候选及复核入口](#a3) · [B2 实测与限制](#b2) · [A2 复核入口](#a2) · [A1 自检及分项结果](tasks.md#a1-checks) · [B1 证据与边界](#b1) · [D01 整体验收](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01) · [档位](../../../../Docs/Iteration/AgentModels.md#review-tier)。只核对本节登记的 build 输入。 |

<a id="a1"></a>
### A1 · 2026-12-22 待审输入

- **工作区**　`git diff --cached --name-only` 为空。`git diff --name-only` 共 27 个文件。下列 21 个产品文件加 `Docs/Architecture/{Lifetime,Scene}.md`、`Docs/Build.md`、`Docs/Iteration.md`、`Docs/Iteration/Active/I01-EditorWorkspace.md` 和本单。入口与活动计划含提案时的修改，原工作区见 `proposal/`。
- **未暂存产品**　`Editor/CMakeLists.txt`。`Editor/Panels/` 下 DocumentPanel、PanelUi、Workspace 各 .cpp 和 .hpp，以及 AssetPanel、PhysicalInspector、ScenePanels、WorkspaceLayout 各 .cpp。`Editor/Session/` 下 EditorSession.cpp/.hpp、SceneDocuments.cpp、SceneDocumentTypes.hpp、ScreenshotTypes.hpp、UiFrame.hpp。`Runtime/` 下 Frame.cpp、ScreenshotReadbacks.cpp/.hpp 和随包 Runtime.md。
- **未跟踪输入**　`git ls-files --others --exclude-standard` 共 8 个。新增 [WorkspaceFeedback.cpp](../../../../Editor/Panels/WorkspaceFeedback.cpp) 已入正式 Editor 目标。`openspec/changes/unify-editor-actions-and-feedback/` 下 .openspec.yaml、proposal.md、design.md、tasks.md 和 [editor-session-input](specs/editor-session-input/spec.md)、[editor-diagnostics](specs/editor-diagnostics/spec.md)、[editor-screenshot-capture](specs/editor-screenshot-capture/spec.md) 三个 spec.md。测试材料均在忽略目录，无正式构建依赖。
- **直接消费者**　从 [Main](../../../../Runtime/Main.cpp) 沿输入批次、[ActionRouter](../../../../Editor/Session/ActionRouter.cpp)、[会话](../../../../Editor/Session/EditorSession.cpp)、[工作区](../../../../Editor/Panels/Workspace.cpp) 与 EditHistory 核对资格和最终目标。沿 SceneDocuments、SceneImport、AssetBrowser 追确认和文档换代。沿 [Frame](../../../../Runtime/Frame.cpp)、[View](../../../../Engine/Renderer/View.cpp)、UiRenderer 查安全图和交互映射。沿 [截图回读](../../../../Runtime/ScreenshotReadbacks.cpp) 到 [文件发布](../../../../Runtime/ScreenshotEncoding.cpp) 查取消边界。沿 [窗口设置](../../../../Platform/WindowSettings.cpp) 和 VulkanSwapchain 查实际确认。
- **候选核对**　以下相对 `build/I01-D01-T04/`。在仓库根目录执行 `python -X utf8 -B build/I01-D01-T04/manifest.py check`，改注释或问题单前核对 `A1.json` 的有序路径及 SHA-256。`products` 子命令可在仅修改记录后核对原产品及证据。B 注释改变产品字节后保留 A1，另记差异。`review/bin/{Debug,Release}/Physara.exe` 与实际构建同字节，摘要前缀分别 `d172b8426cd2`、`5dab8dec6b64`。每配置 27 库、381 Shader 包、13 图标，Debug 4 / Release 41 项原夹具。`review/bin/Release/DiagnosticProbe.exe` 前缀 `882c10a6d176`，仅作隔离输入验证。
- **实跑及复查**　`evidence.txt` 列明原图、状态、日志与脚本所在目录。`python -X utf8 -B build/I01-D01-T04/audit.py` 复算画面、菜单行、操作和输出。`lightflow, vkTitle, persist, restore, gl, vk, recover, conflict, locate` 是产品实窗。`steady, frames, slots, stale, backends, requests, flow, copy, owners, navigation` 是探针。各例有 `run-<目录>.log` 和原生截图。独立复跑另取新目录与可写副本，保留原证据。`smoke.log` 与 `smoke-*/out.log` 给出两配置、两后端及固定输入实测。
- **限制**　试用 16 原生普通场景未稳定复现跳动，交替长短回执、部分停顿和故障为受控输入。剪贴板用独立回调，组合输入在事件层验证。未制造真实驱动丢失、无读回、系统剪贴板故障或第二路离屏同轮成功。T01–T03 的旧配置迁移、授权和搬移安装沿用归档证据。中文专项已取消，短跑只核对负载。未做最终 verify、规格同步和归档。

<a id="b1"></a>
### B1 · 2026-12-22 独立首审

**结论为退回 A。** 两项 P1 涉及未确认的文档版本和未显示的拾取目标。另有九项 P2。保留 [A1 输入](#a1)、本轮注释和以下编号，下一步由 A 逐项整改、自检后交审。只勾了 [5.1](tasks.md)，未做复核、双签或归档。

**候选核对**　T03 已归档，活动 change 只有本项，沿用 [T02 英文范围](../2026-12-21-improve-editor-readability-and-dpi/design.md#scope-decision)。分支、HEAD、空暂存区、27 个未暂存和 8 个未跟踪文件与交接一致。以下材料均相对 `build/I01-D01-T04/`，仅使用 A1 登记的输入及本轮新建的 `B1/`。

- 补注释前两次运行 `python -X utf8 -B build/I01-D01-T04/manifest.py check`，`A1.json` 摘要为 `0656b4b9bedfcc5288091d3e180e200842a55624a37d9d06deda0c7eed990aa1`。逐项核对 22 个产品文件、两配置各 27 库、381 包、13 图标、4 / 41 份夹具、两个程序、探针及 416 项证据。`B1/source/` 保存修改前的 35 份工作区输入。
- `B1/stageB.py` 准备可写副本。`B1/run-<用例>.log` 首行是输入顺序，次行为程序 SHA-256。对应目录保留 `state.jsonl`、原生客户区 PNG 和 `err.log`。各例隔离本机设置和输出，12 例均正常退出。复跑时另取新副本和用例目录，沿用 `B1/drive.py <副本> <后端> <用例> <输入序列>`，只有探针追加 `probe`。测试前核对 DPI、控件位置和前台窗口。
- `B1/products.json` 记录注释后产品，SHA-256 为 `8e0d5934de288234f10dff346bf30077e2e469befd5c371af50d8dfb3836a9d9`。`B1/inputs.json` 记录首审后工作区，`B1/evidence.json` 记录首审材料。仓库根执行 `python -X utf8 -B build/I01-D01-T04/B1/verify.py final` 重核本轮快照、原始回执、文件和像素。脚本复算的是 A1 现象，整改后的预期见各 CR。L0 对照原始字节检查 21 份 C++ / CMake 的注释差异、指令、续行及行尾，随包指南未再修改。

| 来源与实际配置 | 观察与限制 |
|---|---|
| B1 正式程序 · Release `5dab8dec6b64` | OpenGL 的 `savefollow`、`narrow` 与 Vulkan 的 `capture`、`empty`。实际点击、按键、文件核对、截图和跨屏查看。默认对照 1280 × 720、96 DPI，窄窗 740 × 430、500 × 420 和 540 × 430 用 144 DPI。试用 19 看到 GL 请求和读回 1 → 0 → 1，Vulkan 明示只读 FIFO。 |
| B1 复跑 A1 探针 · Release `882c10a6d176` | `discard`、`ownership`、`material`、`fields`、`draft`、`copyrow`。分别控制导入推进、主图准备和 GPU 轮询，使用实际窗口与隔离剪贴板回调。试用 16 的阴影弹层有通过证据，材质字段与详情仍会移动。 |
| B1 新探针 · Release `8a323f22d35c` | `peer.py`、`peer.ps1` 和 `build-peer.log` 在 B1 目录编译 Main、Frame、EditorSession 测试副本，沿 A1 探针配方链接同轮库与其余 Runtime 对象。`peerGL` 注入事件序列。`peerVK` 向 RenderFrame 提交真实的第二路 View，正式 Main 默认传空。主路故障下，298–350 共 53 笔窗口票据均有离屏接受、旧色采样且无主路 UV。交换为假仅在回执处模拟，390 恢复正常，原首错 298 转历史。 |
| 复算和抽查 A1 | 重跑 `audit.py`。`steady` 浮窗 Point 行 84 次稳定、只选中一次。`lightflow` 最大化选灯后同区域均值 52.77 → 24.10，还原后保存 60 lux。核对 `vkTitle/persist` 的停靠和重启、`restore` 的小窗打开、专注及恢复。三种截图和隐藏视口的窗口截图文件头与尺寸相符。核对 `slots` 跨 32 位编号复用和晚取消、`frames` 同名换代、`requests/backends` 未确认与拒因。冻结、手柄与导航、组合输入、标题及冲突定位复用 A1 对应用例。 |
| 覆盖边界 | 复用 Debug 双端隐藏启动与 Release 双端短采样，RTX 4080 Laptop、LUID 87133、602 × 601、有效区 [0,75,602,451]、12 绘制项、3 灯、叠加开启，GL 间隔 1、Vulkan FIFO。未重建正式程序、重做旧布局迁移、安装及授权验证，未制造真实驱动故障、交换过期、WGL 无读回、系统剪贴板故障或系统 IME 候选。本次只对选定区域作像素比较，不作性能结论，取消的中文专项不计通过。 |

<a id="a2"></a>
### A2 · 2026-12-22 整改交回复核

**范围和结论**　I01-D01-T04 仍是唯一活动 change，前置 T03 已归档。A 复算 B1 后确认 CR-001 至 CR-011 的反例均成立，逐项修正并自检，未申请撤回。下文只登记 A 结论。B1 的独立审查、注释覆盖和退回结论保留，双签待 B。

**实际候选**　基准和 A1 文件集合不变，`git diff --cached --name-only` 为空，27 个未暂存、8 个未跟踪输入，未新增产品文件。以下相对 `build/I01-D01-T04/A2/`。`before/` 是 B1 注释后原始 35 项，`products.json` 是本轮 22 项产品清单，SHA-256 为 `6b590bc325e70b58e60a2e10011b59acfa35eafb59e379113ae694ac8795c3d3`。`handoff.json` 分列暂存、未暂存、未跟踪、相对 B1 的差异、构建资产和证据。

- 对 B1 的产品改动为 Panels 下 DocumentPanel、Workspace 两对文件及 PhysicalInspector、WorkspaceLayout、未跟踪的 WorkspaceFeedback.cpp，Session 下 EditorSession 两文件、SceneDocumentTypes.hpp、SceneDocuments.cpp、ScreenshotTypes.hpp、UiFrame.hpp，以及 Runtime 下 Frame.cpp、ScreenshotReadbacks 两文件和随包 Runtime.md。另更新 Lifetime、Scene 架构说明、迭代入口、本单和 tasks。保留 B1 注释，随受影响的版本、交接和快照合同调整说明。未改主规格、平台交换策略或资源发布协议。
- 从仓库根执行 `python -X utf8 -B build/I01-D01-T04/A2/verify.py check` 复算原候选、A1/B1 证据、A2 输入与实物。编辑记录前先做全量检查。只变记录后可用 `products` 参数，产品注释改变后另记差异。`python -X utf8 -B build/I01-D01-T04/A2/auditA2.py` 对照关键像素、文件、身份和票据。B1 的 `verify.py final` 针对旧工作区和原失败现象，已在整改前执行，勿用它覆盖原证据。
- 交审程序为 `final/bin/<配置>/Physara.exe`，与新构建逐字节一致。Release `d06c7872833a`、Debug `11ca3ded0533`。构建见 `ReleaseFinal.log`、`DebugFinal.log`。每配置 27 库、381 个 Shader 包、13 个图标，原夹具 Debug 4 项、Release 41 项。`smokeFinal.log` 记录 Debug 两后端隐藏启动、Release 两端同场景及同画质固定短跑。1280×720，display/render 602×601，有效区 [0,75,602,451]，Forward、无 AA、12 绘制项、3 灯和叠加开启，GL interval 1 票据 197–202，Vulkan FIFO 228–233。RTX 4080 Laptop，LUID 87133。布局隔离与正常退出均复算，不作性能结论。

**复核入口**　以下 CR 的 A 用例名均在本目录。`run-<用例>.log` 首行是操作序列，次行为程序摘要，同名目录保留 `state.jsonl`、原生截图和日志。复跑请另取隔离副本及新用例名，`drive.py <副本> <后端> <用例> "<操作序列>"`，探针才追加 `probe`。不要让用例名与故障标记重名。

- 以 F 结尾的用例使用本次交审构建。`saveF, barsF, captureF` 为正式程序实测。`discardF, dualF, inputsF, copyF, copyRejectF, matF, bareF` 使用同轮 `final/bin/Release/DiagnosticProbe.exe`（`c38ff5c9eb34`），保留 B1 双路输入并组合 A1 的按需控制，改写与链接见 `probeFinal.py, probeFinal.ps1, build-finalprobe.log`。`delayed` 另用 `late`（`1fc9eac4833d`）延时实际拾取轮询，见 `late.py, late.ps1, build-late.log`。
- 其它用例用本轮首版 `review/`，Release `77f45a3e2841`、探针 `c9d8e7192420`。`first/first.json` 和 `first/` 保留其身份及相对 B1 的产品文件。到交审版的差异限于主图和 UI 连续故障的恢复条件、跟进拒绝的辅助提示、两处换行及随包说明。`dualF, saveF` 复跑变化分支，其余按原输入或同条件对照。首版的 `narrow, savefollow, empty, native, crowded, retry, good` 是正式程序，其余是隔离探针。
- 限制包括按帧控制的异步时机、交换返回值替换、隔离剪贴板及特定设备窗口布局。第二路 View 由测试入口提供，实际在原生设备提交。未诱发真实交换链过期、设备丢失、系统剪贴板和 IME 故障。保留前序安装、授权及旧配置覆盖，没有重新验收已取消的中文专项。D01 最终结论待复核与收尾。

**复核建议**　维持 **X · GPT-6.3 Astra · max**。重点反查有效确认和文件快照落点、未交换但已发布时的在途拾取、独立出口及安全 UI 的恢复边界，以及复制手势与按来源告警跨代的组合。实际调度由维护者确认。

<a id="b2"></a>
### B2 · 2026-12-22 独立复核

**退回 A 整改。** 两项 P1 均通过。原 11 项通过 8 项，CR-007、009、011 沿原编号保留，新增 CR-012，四项均为 P2。没有撤回。请 A 保留本轮记录和注释，按四项反例更新修正、自检及候选清单，再交维护者调度。双签和 [7.1](tasks.md) 保持待办。

**核对版本**　I01-D01-T04 为当前 T，前置 T03 已归档，活动 change 只有 `unify-editor-actions-and-feedback`。分支和基准同上，空暂存区、27 个未暂存及 8 个未跟踪输入与 A2 一致。相对 B1 变化 22 项，含 16 份 C++、Runtime.md、两份架构说明、迭代入口、本单和 tasks。沿 B1 全文审查核读变更、三份增量及直接消费者。以下路径相对 `build/I01-D01-T04/`。

- 改注释前两次执行 `python -X utf8 -B build/I01-D01-T04/A2/verify.py check`。A2 的 `handoff.json` SHA-256 为 `6e1a9e14ecd59ed50ef969afd1f6b463b80796479ffdeec15c6bef95881d7152`。核对 35 份工作区输入、22 项产品、Debug / Release 程序、各 27 库、381 包、13 图标、4 / 41 份夹具及 2696 项证据。复算 `A2/auditA2.py`，首版与最终程序分开看待。
- `B2/source/` 是 A2 的 35 项原件。经 `B2/freeze.py` 隔离程序、资源、设置及可写场景。B2 独立跑了 33 例 Release 实窗，均退出 0。输入、程序摘要、后端在 `B2/run-<用例>.log`，同名目录保留 `state.jsonl`、PNG 和 `err.log`。按用例核对前台、客户区、DPI、关键像素、文件与事件。复跑用新目录和可写副本，保留原证据。
- `B2/products.json` 为补注释后 22 项，SHA-256 为 `5e88870b56fa1a9a3f6c801c0e2d69f9515ca1427dd581165ddafdc06be294b6`。在仓库根执行 `python -X utf8 -B build/I01-D01-T04/B2/verify.py final` 复核整改前的工作区、产物和 `B2/inputs.json`、`B2/evidence.json`。`python -X utf8 -B build/I01-D01-T04/B2/audit.py` 复算本轮实测，含未通过现象。下一版按下列修正预期判断。

| 来源 | 复验范围与限制 |
|---|---|
| B2 正式程序 10 例 · Release `d06c7872833a` | OpenGL、Vulkan。默认 1280 × 720、96 DPI。跨屏用 144 DPI。文件替换与关闭、跟进拒绝、截图实际发布、选中与窄窗见各 CR。`glsync` 请求及读回为 1 → 0 → 1，`small/syncOn` 为只读 FIFO。 |
| B2 使用 A2 最终探针 18 例及延时拾取 1 例 | `c38ff5c9eb34`、`1fc9eac4833d`。控制异步推进、输入批次、主图准备和交换回执，提交实际第二路 View，正式 Main 默认无附加请求。交换回执为假时驱动仍完成呈现。复制使用隔离回调。 |
| B2 混合快捷键 4 例 · Release `ee11d6c4a9fc` | `mix.py`、`mix.ps1`、`build-mix.log`。核对 A2 的 10 份最终探针源码、7 个 Runtime 对象和 Release 库，再仅在测试副本的事件入口增加两种按键序列。用同一程序对照分批实按。`replay.py` 和 `extra.py` 列出全部用例及输入来源。 |
| 复用及边界 | 复用 A2 双端 Debug 隐藏启动和 Release 固定短跑，RTX 4080 Laptop、LUID 87133、602 × 601、有效区 [0,75,602,451]、Forward、无 AA、12 绘制项、3 灯、叠加开启。保留 B1、A2 未受影响的试用 16、安装、授权、迁移及输入证据。未重建正式程序，未制造真实交换链过期、设备丢失、系统剪贴板或 IME 故障，未重验取消的中文专项，不作性能结论。 |

<a id="a3"></a>
### A3 · 2026-12-22 再次整改交回复核

**范围**　I01-D01-T04 及唯一活动 change 不变，前置 T03 已归档。改动前复算 B2 的 `verify.py final` 与 `audit.py`。四个 P2 均有可重放反例，逐项修正，无撤回申请。下文只登记 A 自检。保留 B2 的 8 项复核通过、4 项待复核、历次注释与退回记录。待 B 独立核对正确性和注释可读性。

**输入**　仍为上述 `v2.0` 基准。暂存为空，27 项未暂存、8 项未跟踪，路径集与 B2 一致。以下相对 `build/I01-D01-T04/A3/`。`before/` 为 B2 补注释后的 35 项原件。`products.json` 含 22 项，SHA-256 为 `13a801edd997b8c95f3cf6c63c4fbf12fdafd35a5b8c04a3cc778e11245dc00d`。`handoff.json` 分列工作区输入、相对 B2 的变动、两配置构建、用例与证据摘要。

- 相对 B2 改动未暂存的 Workspace.cpp / .hpp、WorkspaceLayout.cpp、EditorSession.cpp、UiFrame.hpp、Runtime.md 及本单，未跟踪的 WorkspaceFeedback.cpp。另 7 项未跟踪为原 change 工件，均未变。沿用 B 的说明，只随行为更新字段身份、专注与选页约定。核对入口包括 Workspace 的键盘和菜单动作、停靠与底栏、File 菜单和详情共用的截图列表，以及 EditorSession 提供给帧详情的两路诊断。未改构建规则、主规格或验收范围。
- 在仓库根先执行 `python -X utf8 -B build/I01-D01-T04/A3/verify.py check` 核对本轮输入、产品和实物，含 A2 的 2696 项及 B2 的 1808 项证据。只变记录后可用 `products` 参数。`python -X utf8 -B build/I01-D01-T04/A3/audit.py` 复算按键顺序、选定像素、复制与票据、前台及文件结果。B2 的校验针对旧候选。复测另取隔离副本与新用例名，保留原件。
- 交审程序为 `delivered/bin/<配置>/Physara.exe`。按 A1 构建命令重建，见 `DebugHandoff.log` 和 `ReleaseHandoff.log`。Debug `2b67887d5de3`、Release `dd134fe54e17`，均与正式输出一致。每配置 27 库中相对 A2 只变 PhysaraEditor，381 个 Shader 包、13 个图标及 Debug 4 / Release 41 份原夹具均匹配。`smokeSeal.log` 记录双后端 Debug 隐藏启动、Release 参考场景预热 3 帧后采 6 帧。RTX 4080 Laptop，LUID 87133，1280×720，显示和渲染均 602×601，有效区 [0,75,602,451]，Forward、无 AA、12 绘制项、3 灯、叠加开启。GL 间隔 1 票据 210–215，Vulkan FIFO 票据 232–237。隔离布局不变，正常退出。

**实窗证据**　`cases.json` 列输入、后端及是否使用探针。`run-<用例>-<后缀>.log` 首两行是操作与程序摘要，同名目录有 `state.jsonl`、原生 PNG 和 `err.log`。探针链接同轮 Release 库与 7 个 Runtime 对象，10 份源及插桩副本的摘要见相应构建日志。

| 批次 | 来源和限制 |
|---|---|
| `-seal` 交审版 | `handoffReplay.py` 复跑 10 例，64 张前台截图。`thin` 为正式程序，其余 9 例用 `delivered/bin/Release/DiagnosticProbe.exe`（`9adf403478ef`），见 `probeHandoff.py`、`probeHandoff.ps1` 和 `build-handoff.log`。原先名为 `smokeHandoff` 的短跑实际指向中间版，核对摘要发现后保留原记录，交审版只采用加启动前校验的 `smokeSeal`。 |
| `-current` 中间版 | `checked/` 正式程序 `2e56b3cdfaf5` 4 例，探针 `94de63bdcfe9` 20 例，共 157 张前台截图，见 `replay.py`、`probeCurrent.py`、`probeCurrent.ps1`。`build-current.log` 记录临时插桩匹配失败，修正后见 `build-current2.log`。`interim/` 保留清单、两份原文件和编辑器库。到交审版只改 Workspace.hpp 与 WorkspaceFeedback.cpp 的帧复制定位，追加来源组占位。该变化由 `peerhold` 反例触发，三例帧手势均在交审版复跑。 |
| 无后缀开发试验 | `final/`、`first/` 是早期版本。`combo` 返回后曾选中 View Settings，之后推迟显式选页。早期结果不计入交审版通过数。 |
| 验证边界 | 使用隔离设置和实际窗口。按需控制输入批次、异步推进、主图失败和交换返回，第二路 View 由测试入口提供。复制用隔离回调。未制造真实交换链过期、设备丢失、系统剪贴板或 IME 故障。未重跑不受影响的安装、授权、旧布局迁移和完整 D01 联验。沿用已确认的英文范围，不作性能结论。 |

**交接检查**　工作区与暂存差异检查通过。13 份文档、456 条本地链接、222 个锚点无错误。change 和全量 OpenSpec 严格校验通过（58/58，见 `strict.log`）。任务仍为 16/19，7.1 及 8.1、8.2 留待签收与收尾。本轮建议从 X 调至 Y，理由见交接表。

<a id="b3"></a>
### B3 · 2026-12-22 独立复核

**退回 A 整改。** 原 12 项中 CR-001 至 011 通过。CR-012 原触发已修复，但滚动后的恢复仍会挪走按钮，沿原号退回。新增 CR-013 记录截图详情中看不到活动阶段的问题。两项均为 P2，无撤回。请 A 保留已过项和注释，修正后交新候选、自检及对应回执，再由维护者调度。未签收，保留 [7.1](tasks.md) 待办。

**核对输入**　I01-D01-T04、前置 T03 已归档及唯一活动 change 与交接相符。下述路径相对 `build/I01-D01-T04/`。分支、HEAD 同上，暂存为空，27 项未暂存、8 项未跟踪。逐项对照 `A3/before/` 与 B2 清单，差异限于 Workspace.cpp / .hpp、WorkspaceLayout.cpp、WorkspaceFeedback.cpp、EditorSession.cpp、UiFrame.hpp、Runtime.md 和本单。三份增量、tasks 与其余输入未变。

- 改注释前两次执行 `python -X utf8 -B build/I01-D01-T04/A3/verify.py check`。A3 的 `handoff.json` SHA-256 为 `a794635a4926641377606c2fcee0622bd575d6e03d8957289a760c37bad97f6f`。核对 35 份输入、22 项产品、两配置各 27 库、381 包、13 图标、4 / 41 份夹具和 3256 项证据。复算 `A3/audit.py`，保留 A2、B2 的 2696、1808 项证据。两配置相对 A2 仅编辑器库改变。
- `B3/freeze.py` 保留 A3 原件至 `B3/source/`，取 `delivered/` 隔离副本。独立运行 Release 两后端 22 例，退出均为 0，核对 140 张前台截图的尺寸和 DPI。正式程序 `dd134fe54e17` 跑 `thin, brink, status` 三例，其余 19 例为同版探针 `9adf403478ef`。默认 1280 × 720、96 DPI，另测 1280 × 370 和 96 / 144 DPI 窄窗。新输入及与 A3 对调的后端见 `B3/replay.py`。每例 `B3/run-<用例>.log` 列明输入、程序摘要和后端，同名目录含原图、`state.jsonl`、`err.log` 和隔离输出。复跑须另取副本与用例目录。
- 补注释后的 `B3/products.json` SHA-256 为 `d1a0f857ddbd2b257785fc7d785b18ad4a4979db4d1aa34878e2e73bb84590bf`。整改前在仓库根运行 `python -X utf8 -B build/I01-D01-T04/B3/verify.py final` 复核本轮输入、实物和证据清单，`python -X utf8 -B build/I01-D01-T04/B3/audit.py` 复算事件、文件、按钮 ID、记录号及选定区域的像素。脚本包含本次失败现象，新版按各 CR 修正预期复验。
- **复用与限制**　交审版只采用 `smokeSeal`。Debug `2b67887d5de3` 双端隐藏启动及 Release 两端短跑复用 A3。RTX 4080 Laptop、LUID 87133，602 × 601、有效区 [0,75,602,451]、Forward、无 AA、12 绘制项、3 灯、叠加开启。GL 间隔 1 票据 210–215，Vulkan FIFO 232–237。保留 B2 已过项的版本确认、迟到拾取、保存、故障归属、材质和截图历史证据，按本轮改动复查直接消费者。未重建正式程序或重跑安装、授权、迁移及完整 D01 联验。探针按需控制事件批次、失败、异步推进和交换返回，第二路由测试入口提交，剪贴板用隔离回调。未制造真实设备丢失、交换链过期、系统剪贴板或 IME 故障。沿用英文范围，不作性能结论。

<a id="a4"></a>
### A4 · 2026-12-22 再次整改交回复核

**范围和判断**　前置 T03 已归档，I01-D01-T04 仍为当前任务，唯一活动 change 是 `unify-editor-actions-and-feedback`。改动前复算 `B3/verify.py final` 和 `B3/audit.py`，核读 ImGui 子窗口的内容高度、滚动限制，跟到两个截图入口、Runtime 请求快照与取消消费。CR-012 和 CR-013 均成立。保留 CR-001 至 011 的 B 勾选、B3 注释与历次证据。仅新增 CR-013 的 A 勾选，CR-012 续记于原号。两项待 B 复核。

**候选**　基准和输入路径同 B3。暂存为空，27 项未暂存，8 项未跟踪。相对 B3 只改未跟踪的 WorkspaceFeedback.cpp 及未暂存的 Runtime.md、本单，另 7 项未跟踪 change 工件未变。以下路径相对 `build/I01-D01-T04/A4/`。`before/` 保留 B3 的 35 份原件。`products.json` 为 22 项产品清单，SHA-256 为 `636e4e3294c9dc43af16205baaa9f9ea5f2b5c279563ac072e2768332847ede3`。`handoff.json` 分列输入、差异、构建及证据。

- 从仓库根执行 `python -X utf8 -B build/I01-D01-T04/A4/verify.py check` 核对本版工作区、产物、A3 的 3256 项及 B3 的 770 项历史证据。只变记录后可用 `products` 参数。`python -X utf8 -B build/I01-D01-T04/A4/audit.py` 复算前台、尺寸、DPI、关键像素、滚动、按钮身份和文件结果。B3 脚本含原失败预期，仅用于整改前核对。
- 按 A1 命令重建 Physara，见 `Debug.log`、`Release.log`。`delivered/bin/<配置>/Physara.exe` 与正式输出一致，Debug `f533303c1c82`，Release `58ef30cd7cb1`。两配置各 27 库中仅 PhysaraEditor 相对 A3 改变。381 个 Shader 包、13 个图标、Debug 4 份及 Release 41 份原夹具匹配。`smokeSeal.log` 记录双端 Debug 隐藏启动、Release ForwardReference 固定短跑，预热 3 帧采 6 帧。RTX 4080 Laptop，LUID 87133，1280×720，显示与渲染均 602×601，有效区 [0,75,602,451]，Forward、无 AA、12 绘制项、3 灯及叠加开启。GL 间隔 1 票据 205–210，Vulkan FIFO 236–241，正常退出，隔离布局未变。
- Release 双后端 18 例实窗、127 张前台截图。`status` 用正式程序，其余 17 例用同版 `DiagnosticProbe.exe`（`07393f82347c`）。`probeHandoff.py`、`probeHandoff.ps1` 和 `build-probe.log` 记录 10 份源、插桩副本及 7 个 Runtime 对象。`run.py`、`cases.json` 列出输入与后端，`run-<用例>.log` 首两行是操作序列和程序摘要，同名目录保留 `state.jsonl`、截图、`err.log` 和隔离输出。复跑用新目录、新用例名及可写副本。
- **限制**　异步时机、主图失败、交换返回和双路输入按需控制，复制用隔离回调。高位请求号、旧文档和三来源同屏用快照注入，只证明界面绑定。实际受理、取消与发布另查文件和回执。未制造真实设备丢失、交换链过期、系统剪贴板或 IME 故障。沿用 B3 未受影响的回归，未重跑安装、授权、迁移及完整 D01 联验，不作性能结论。
- **交接检查**　工作区与暂存差异检查、本地链接、change 与全量 OpenSpec 严格校验通过（58/58）。保留 16/19 进度，7.1 与 8.1、8.2 待签收和收尾。建议维持 Y，理由见交接表。

<a id="b4"></a>
### B4 · 2026-12-22 独立复核

**退回 A 整改。** 本轮 CR-012、013 复核通过，保留 CR-001 至 011 的通过记录，无撤回。新发现 CR-014（P2）涉及 Scene 页的导入错误复制。请 A 保留既有修正、注释和证据，按 CR-014 处理并交回新候选。未双签，[7.1](tasks.md) 仍待办。

**实际输入**　I01-D01-T04，T03 已归档，唯一活动 change 为 `unify-editor-actions-and-feedback`。分支及基准同上，暂存为空，27 个未暂存、8 个未跟踪输入。逐项核对 B3 后的 35 份原件和实际工作区，仅 WorkspaceFeedback.cpp、Runtime.md、本单变化。通读两个产品文件，核对计划、三份增量、停靠与交互、截图状态、文件回执及直接消费者。以下路径相对 `build/I01-D01-T04/`。

- 补注释前两次执行 `python -X utf8 -B build/I01-D01-T04/A4/verify.py check`。A4 的 `handoff.json` SHA-256 为 `44f58f1eee7fe4ffa3d6479e3553481b4a3b6b9c70e75c7c15dc06f6b303e28a`。核对 22 项产品、两配置各 27 库、381 个 Shader 包、13 个图标以及 Debug 4 / Release 41 份夹具，仅编辑器库相对 A3 变化。复算 `A4/audit.py`，核实 A4 的 1171 项证据和 A3、B3 历史清单。
- B4 独立运行 18 例 Release 实窗，均退出 0，校验 127 张前台客户区截图的尺寸和 DPI。Vulkan `normal` 为正式程序 `58ef30cd7cb1`，核对目录故障、320 × 420 详情、专注往返及重试发布。其余 17 例使用同版探针 `07393f82347c`，OpenGL 6 例、Vulkan 11 例。默认 1280 × 720、96 DPI，另测 1280 × 370 及 144 DPI 窄窗。Vulkan `shot` 核对三个窗口结果发布后旧视口故障仍可在 y=519 复制一次 59 字节。其余逐项见下。
- `B4/freeze.py` 保留修改前的 A4 输入至 `B4/source/` 并准备隔离程序与资产。`B4/replay.py` 列出相对 A4 的后端、时序和新增输入。`sceneDrive.py` 仅在 CR-014 按探针报告的位置执行按下和独立新点击。各例的 `run-<用例>.log` 首两行是操作顺序和程序摘要，同名目录保存原图、`state.jsonl`、`err.log` 和隔离输出。复跑用新副本与目录。
- `B4/products.json` 为补注释后 22 项清单，SHA-256 为 `2de70b7ff45734c03e676fae04beb0f1246e005686c60b60dc4f606dca3ad41e`。整改前在仓库根运行 `python -X utf8 -B build/I01-D01-T04/B4/verify.py final` 检查工作区、实物及证据，`python -X utf8 -B build/I01-D01-T04/B4/audit.py` 复算关键区域、操作号、滚动量、回调与文件。脚本包含 CR-014 失败现象，下一版按下列预期判断。
- **复用与限制**　沿用 B3 未受影响的文档、拾取、输入、材质、窗口及 D01 检查。复用 A4 的 `smokeSeal.log` 与回执，Debug `f533303c1c82` 双端隐藏启动，Release RTX 4080 Laptop、LUID 87133，602 × 601、有效区 [0,75,602,451]、Forward、无 AA、12 绘制项、3 灯、叠加开启。GL 间隔 1 票据 205–210，Vulkan FIFO 236–241。探针控制故障和异步推进，交换返回为替身，第二路由测试入口提交，复制走隔离回调。未制造真实设备丢失、交换链过期、系统剪贴板或 IME 故障，未重建正式程序或重跑安装、授权、迁移和完整 D01 联验。沿用英文范围，不作性能结论。

<a id="a5"></a>
### A5 · 2026-12-22 整改交回复核

**范围与判断**　I01-D01-T04，前置 T03 已归档，唯一活动 change 仍为 `unify-editor-actions-and-feedback`。整改前复算 `B4/verify.py final` 和 `B4/audit.py`。核对 SceneDocuments 的失败结算、EditorSession 文档换代、导入拒因的保留及 Workspace 详情的实际命中。CR-014 成立，无撤回申请。保留 CR-001 至 013 通过记录和 B 的注释，仅勾 CR-014 的 A 项。待 B 独立复核。

**候选**　沿用上表基准，暂存为空，27 项未暂存、8 项未跟踪。相对 B4 仅改未暂存的 Workspace.hpp、本单及未跟踪的 WorkspaceFeedback.cpp。另 7 项未跟踪 change 输入未变。以下路径相对 `build/I01-D01-T04/A5/`。`before/` 保留 B4 注释后 35 项原件。`products.json` 为 22 项产品清单，SHA-256 为 `0b678722028d2cf1bc70b952157b77211a84f30bd22c82bbeb7e65021cc50a8c`。`handoff.json` 分列输入、差异、实物及证据。未改文件或导入流程、帧提交、截图协议、构建规则及验收范围。

- 仓库根执行 `python -X utf8 -B build/I01-D01-T04/A5/verify.py check` 复算候选、产物及历史证据。仅记录变动后可用 `products` 参数。`python -X utf8 -B build/I01-D01-T04/A5/audit.py` 检查输入、前台、DPI、关键像素、身份、回调、滚动及文件结果。B4 的原脚本包含旧失败预期。
- 按 A1 命令重建两配置，见 `Debug.log`、`Release.log`。`delivered/bin/<配置>/Physara.exe` 与正式输出一致，Debug `0e3461837415`、Release `6626820f6f9b`。各 27 库仅 PhysaraEditor 相对 A4 改变，381 个 Shader 包、13 个图标、Debug 4 份和 Release 41 份原夹具均匹配。`smokeSeal.log` 记录双端 Debug 隐藏启动及 Release 参考场景预热 3 帧采 6 帧。RTX 4080 Laptop，LUID 87133，1280×720，显示及渲染 602×601，有效区 [0,75,602,451]，Forward、无 AA、12 绘制项、3 灯、叠加开启。GL 间隔 1 票据 212–217，Vulkan FIFO 236–241，布局不变，正常退出。
- **复测入口**　Release 两端共 23 次实窗尝试，22 次完整退出，核对 145 张前台截图。排除未命中目标的 `detail`、`ticket` 和中断的 `narrow`，20 例作为正反对照。`live`、`normal` 使用 Vulkan 正式程序。其余实测使用同版 `DiagnosticProbe.exe`（`41e39b2a1210`）。`probeHandoff.py`、`probeHandoff.ps1` 和 `build-a5.log` 登记 10 份源及插桩副本、7 个 Runtime 对象。输入见 `cases.json`、`run.py`、`sceneDrive.py`、`drive.py`。`run-<用例>.log` 前两行是操作和程序摘要，同名目录有 `state.jsonl`、截图、`err.log` 及隔离输出。复跑另取副本与目录。
- **证据校正**　首次准备探针时误写 A4 两份临时脚本和 `delivered/WorkspaceFeedback.cpp`，导致 A5 编译找不到源文件（`build-probe.log`）。用先前留存脚本及 B4 保存的 A4 源重建，逐项比对 A4 原摘要后恢复。`preserved/` 和 `restore.py` 留作核查，不需重执行。A4 的 1171 项、B4 的 730 项原证据已全部匹配。A5 入口改用脚本自身目录，后续实测只用新构建。
- **边界与状态**　探针控制文件交付、异步推进、主图故障、交换回执及第二路输入，复制走隔离回调。未诱发真实设备丢失、交换链过期、系统剪贴板或 IME 故障。沿用未受影响的既有检查，未重复安装、迁移、授权和完整 D01 联验，不作性能结论。工作区与暂存差异检查、本地链接、change 及全量严格校验通过（58/58）。仍为 16/19，7.1、8.1、8.2 留待复核和收尾。建议维持 Y，理由见交接表。

<a id="b5"></a>
### B5 · 2026-12-22 独立复核

**已签收。** I01-D01-T04，T03 已归档，唯一活动 change 为 `unify-editor-actions-and-feedback`。CR-014 通过。CR-001 至 013 保留各自最后一次复验结论，没有撤回或新增问题。[双项签收与交接](#b5-acceptance)。

**版本与证据**　分支和基准见交接表。暂存为空，27 个未暂存、8 个未跟踪输入。相对 B4，A5 仅改 Workspace.hpp、未跟踪的 WorkspaceFeedback.cpp 和本单。以下路径相对 `build/I01-D01-T04/`。

- 补注释前两次核对 `A5/verify.py check`，复算 `A5/audit.py`。A5 的 `handoff.json` SHA-256 为 `0a82bd637d67fa8704bee1da8a69119982b296468e92ba975c685c4a0db91191`。35 份输入、22 项产品、1218 项证据及两配置程序、库、Shader、图标与夹具匹配。核对 A5 误写后恢复的三份临时文件和留存副本，A4 的 1171 项及 B4 的 730 项仍符合原摘要。
- B5 独立运行 Release 实窗 16 例，全部退出 0。检查 92 张前台客户区截图的尺寸、DPI 及相关区域，默认 1280 × 720、96 DPI，另测 1280 × 370。OpenGL 正式程序 `6626820f6f9b` 两例。另用同版探针 `41e39b2a1210` 跑 OpenGL 6 例、Vulkan 8 例。详见 CR-014。探针控制部分回执时序、替换快照或注入帧故障，复制使用隔离回调。
- **共用帧布局**　Vulkan `restore` 在滚到底按住首错后恢复，票据 308 的按钮保持 y=256，释放复制 39 字节一次，滚动上限才由 66 降至 29，新点击在 y=293 生效。`peerinsert` 在离屏故障上方新增主图首错，离屏组仍在原位，y=589 仅复制原 43 字节。`renew` 同文故障换记录及票据（287 → 357），旧释放未复制。CR-012、005 结论保持。
- **复用与边界**　核对 A5 双端 Debug 启动、Release 参考场景、Vulkan 正式程序及 `cause`、`ticketlit`、`shot`、`narrowagain` 等回归。排除 A5 登记的未命中和中断样本。未变的确认、拾取、编辑、截图、布局和 D01 联验沿用 B1 至 B4 与对应 A 轮记录。B5 未重跑完整联验、安装或迁移，未制造真实驱动、系统剪贴板或 IME 故障，不作性能结论。
- **复核入口**　`B5/freeze.py` 留存 A5 输入至 `B5/source/` 并准备隔离副本。`B5/replay.py`、`B5/locate.py` 记录操作和后端，`run-<用例>.log` 头两行是实际序列及程序摘要，同名目录有原图、`state.jsonl`、`err.log`。复跑另用新目录。A 收尾改动前在仓库根执行 `python -X utf8 -B build/I01-D01-T04/B5/verify.py final` 核对签收输入、实物及证据，`python -X utf8 -B build/I01-D01-T04/B5/audit.py` 复算回调、滚动、像素及文件结果。

<a id="问题与整改"></a>
## 审查发现与整改

原发现行号取 B1 注释后版本，B2 追加行号取本轮补注释后版本。用例均相对 `build/I01-D01-T04/` 下同名轮次目录。A 整改与 B 复核分别记录。
B3 追加行号取本轮补注释后版本，B3 用例相对 `build/I01-D01-T04/B3/`。
B4 追加行号取 B4 补注释后版本，B4 用例相对 `build/I01-D01-T04/B4/`。

### CR-001 [P1] 按住 Discard 时文档换版，松开会丢弃新增编辑

- **位置与依据**　[DocumentPanel.cpp](../../../../Editor/Panels/DocumentPanel.cpp) 126–139、199–212 的换版保护仅覆盖关闭窗口。普通替换在松开时直接采用当前 `document->version`。[EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp) 588–615 会在弹窗期间推进实例化。[文件规格](../../../specs/scene-document-persistence/spec.md)规定放弃只授权已确认版本，[交互增量](specs/editor-session-input/spec.md)要求失效确认终止。
- **触发与后果**　Vulkan `discard/held → changed → target`。打开 Revision，删除方向光，暂缓模型导入。Ctrl+O 输入 Replaced，按住 Discard，放行导入。层级新增 Reference 实例，按钮仍处于按下状态。松开即显示 `Open #2 complete`，未再确认更新后的文档，新增内容随替换丢失。探针只控制导入时机，两个文件使用相同初始字节。
- **修正与复验**　让 New、Open、Close Scene 的放弃手势绑定用户确认的版本。换版时撤销旧激活，保留路径并说明需要重新确认。重放按住期间实例化、松开及键盘确认，检查旧文档和新增实例仍在，新的独立确认才可替换。对照版本未变及原生关闭。
- [x] A 已整改并自检
- A 修正与证据　[A2](#a2) [DocumentPanel](../../../../Editor/Panels/DocumentPanel.cpp) 让 New、Open、Close Scene 和关闭窗口都记住确认版本。换版清除原确认的激活并禁用当轮提交，保留路径，提示重新确认。`discardF/held → changed → released` 中新增实例仍在，旧释放未替换，重新单击才在 `target` 看到 Replaced。`reconfirm` 的 Tab、Enter 独立确认生效。`native` 对照不换版的正常替换，`inputsF/close-prompt` 走原生关闭确认。
- [x] B 已复核通过
- B 复核、回归与注释结论　[B2](#b2) 通过。OpenGL `discard` 按住时推进导入，`changed → released` 原路径、换版提示和新增实例均保留，另一点击才完成 Open #2。Vulkan `keyboard` 同样拦下旧松开，Tab、Enter 另行确认后成功。正式程序 `newclose`、`openclose` 在按住 New / Open 的 Discard 时发送原生关闭请求，松开后仍停在 Close Window，未转交授权。`native` 对照正常放弃。补齐所有替换动作的换版与换文档合同。

### CR-002 [P1] 主图已接受但窗口未交换，仍会启用新图拾取

- **位置与依据**　[Frame.cpp](../../../../Runtime/Frame.cpp) 1148、1273、3265–3288 在检查 `swapped` 前仅按 `viewportPublished` 授予映射。[EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp) 1193–1249、1424–1471 用它生成拾取。[呈现结果](../../../../Platform/DeviceHost.cpp) 670–679 允许 Vulkan 过期时无宿主错误且未交换。[帧归属设计](design.md#frame-evidence)和[输入规格](../../../specs/editor-session-input/spec.md)要求旧图只读。
- **触发与后果**　`peerVK/err.log` 先确认旧色无 UV，再对票据 351–389 仅把返回给调用方的交换标记置假。374 显示 `publish=1 swap=0 pixels=0`，却有 `uv=1`。点击 (610,310) 产生 `PICK id=1 ticket=374`，`unswappedpick.png` 已选择 Matte copper。若窗口仍显示上次只读画面，点击会落到未见的新图。本例验证回执消费，实际驱动仍执行了呈现。
- **修正与复验**　将允许新交互的条件与成功窗口交接对齐，保留 View 已接受的渲染历史。复放旧色 → 正常提交但未交换 → 成功交换，检查中段不能从未呈现图启动拾取、手柄或导航，迟到结果也不能改选择。恢复后仅新点击生效，离屏票据正常结算。
- [x] A 已整改并自检
- A 修正与证据　[A2](#a2) [Frame](../../../../Runtime/Frame.cpp) 同时要求主图已发布和窗口已交换才交出命中映射，失配时走既有空映射撤销路径，保留已接受的 View 历史。[会话](../../../../Editor/Session/EditorSession.cpp) 的新拾取、手柄和导航均先查同一映射。`dualF` 的 54 次只读旧色及票据 465–531 共 67 次已发布但未交换均无 UV，独立出口仍有自己的票据。点击未见画面没有 PICK，恢复后只有票据 580 的新点击选中 Matte copper。`delayed` 暂缓实际 GPU 拾取轮询，撤销映射后 #1 返回 index=5、accepted=0，重新交换后 #2 同对象 accepted=1。交换失败由回执替身产生。
- [x] B 已复核通过
- B 复核、回归与注释结论　[B2](#b2) 通过。`dual` 主图首错 379 后，379–431 为只读旧色，432–473 为占位，474–538 发布但交换回执为假。160 笔均有独立出口票据且无主路 UV，中段点击、右键均未恢复旧图交互，唯一 PICK 来自恢复后的 588。`latepick` 的同一实体 index=5，#1 在映射撤销后回到 CPU，accepted=0，#2 新点击 accepted=1。核对空映射到 RetirePickImage、MatchImage、CompletePick，补正发布、交换和迟到选择的说明。

### CR-003 [P2] 保存成功后继续打开被拒，详情误报保存失败

- **位置与依据**　[SceneDocuments.cpp](../../../../Editor/Session/SceneDocuments.cpp) 587–610 已确认保存，再把继续失败写回 `state.failure`。[WorkspaceFeedback.cpp](../../../../Editor/Panels/WorkspaceFeedback.cpp) 309–324 依据 `lastFailure` 解释上一次 `activity`。[反馈设计](design.md#feedback)要求分清受理号、真实目标及立即拒绝。
- **触发与后果**　OpenGL 正式程序 `savefollow/draft → status`。从 Review 删除方向光，打开 `Assets/Other/Invalid%.scene.json`，选 Save and Continue。磁盘 Review 的实体从 18 个降为 17 个，`day` 已删除，界面显示 Unmodified，却把 Review 列成 `Save #2 failed`。用户看不到真正被拒的 Open 目标，容易误判源文件是否已写入。
- **修正与复验**　保留保存的真实终态、路径和编号，分列未受理的后续动作、目标及拒因，不为拒绝编造操作号。复验非法打开路径、保存中再编辑阻止继续、实际写入失败和正常继续，对照磁盘、脏状态、活动路径及下一次确认。
- [x] A 已整改并自检
- A 修正与证据　[A2](#a2) [SceneDocuments](../../../../Editor/Session/SceneDocuments.cpp) 在确认保存后单独标记跟进未受理，保留动作、目标与原因。[详情](../../../../Editor/Panels/WorkspaceFeedback.cpp) 分列完成的 Save 和 After save，不分配虚假打开号。`saveF/status` 保存 #2 成功，Review 为 17 个实体且无 day，Open 的 Invalid% 路径及拒因可查。`versions` 中保存时再删一项，磁盘 17、活动文档 16 且脏，未继续打开。`native/failed` 真实写入失败仍显示 failed，`good/success` 正常继续到 Open #4。
- [x] B 已复核通过
- B 复核、回归与注释结论　[B2](#b2) 通过。正式程序 `savefollow/status` 显示 Save #2 complete、Unmodified，After save 才列拒因和 Invalid% 目标，无虚构打开号。磁盘 Review 由 18 减为 17 个实体且无 day。`version/after` 在保存期间再次编辑，原文件 17 个，活动场景另存 16 个，仍脏并要求重新确认。`native/failed` 真实写入失败为 Save As #3 failed，`good/success` 正常继续至 Open #4。核对 Finish、Begin 及跟进失败，补充 lastFailure 的解释条件。

### CR-004 [P2] 纯 UI 故障在正常窗口恢复后仍持续报警

- **位置与依据**　[EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp) 1641–1666、1686–1689 用 `viewportRequest.has_value()` 推断故障必须等待场景色。窗口合成与主图的恢复依据在[帧归属设计](design.md#frame-evidence)中分开规定。
- **触发与后果**　`peerVK/testpattern.png` 与 `err.log`。空文档正常显示测试图时短暂注入 `Frame.UiPrepare` 失败，撤去后普通 UI 已连续成功交换，票据 80 为 `publish=1 swap=1 pixels=4`。旧失败仍是 `Frame cancelled` 和活动 `Frame issue`。此时并无待恢复的场景色。
- **修正与复验**　按错误来源确定恢复条件。正常窗口合成和交换后将纯 UI 首错转入已恢复历史。复验空文档、隐藏视口和有场景时的 UI 故障，另证测试图、占位与仅安全 UI 成功不会误解除真正的主图故障。
- [x] A 已整改并自检
- A 修正与证据　[A2](#a2) Runtime 按错误所属阶段传递恢复条件，UI 单独失败只等正常窗口交换，不从画布是否存在推断。相同目标的主图条件不会被后到的 UI 错误降低。`dualF/testpattern` 空场景及 `uiwin/visible,restored` 有场景、隐藏视口均转 Recovered。`dualF` 主图首票 369 后又注入 UI 取消，随后 42 次占位均保留同一主因和主图条件。安全 UI 与未交换也不解除，正常交换后转历史。
- [x] B 已复核通过
- B 复核、回归与注释结论　[B2](#b2) 通过。`dual/testpattern` 注入并撤去 Frame.UiPrepare 后，测试图上显示 Frame history / Recovered。`uiwin` 有场景和隐藏视口各有 62、56 次正常窗口回执带已恢复记录。反向对照主图首票 379 遇后续 UI 取消、占位和未交换，needs=1 未被解除，`restored` 才标恢复并保留原票与附因。已补 UI 和主图并发时的恢复条件。

### CR-005 [P2] 独立离屏请求失败被记在正常主视口名下

- **位置与依据**　[Frame.cpp](../../../../Runtime/Frame.cpp) 2290–2328、2811、3287 把 `offscreen.error` 合入传给主 View 的首错。[EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp) 1620–1666 只从主 View 组装目标。[帧图规格](../../../specs/editor-frame-graph/spec.md)与[诊断增量](specs/editor-diagnostics/spec.md)要求保留实际失败目标及匹配的恢复事实。
- **触发与后果**　`peerVK/offerror.png`、`err.log`。主视口保持 602 × 601，仅把第二路 0:2 的 192 × 128 请求改为超限的 999999 × 128。436 起第二路未受理，468 仍为主路正常显示、离屏 `peer=0 reason=17`。详情却把附件超限归给 View 0:1。撤去第二路后还会由主路成功标成已恢复。
- **修正与复验**　保留离屏错误的实际 View 和请求来源，避免其占用主图故障或被主路替它确认恢复。分别复验单独超限、撤去、修正后接受，以及主路故障与正常离屏同轮的情况。正式 Main 当前没有附加请求，本项由 RenderFrame 的实际双路调用触发。
- [x] A 已整改并自检
- A 修正与证据　[A2](#a2) 把独立出口错误从主图首因与附因中分离，保留日志，按原文档、View、请求代及渲染与输出范围结算。[离屏结果](../../../../Editor/Session/EditorSession.cpp) 独立记录接受票据，换请求或撤回只转历史。`dualF/offerror` 主图 0:1 正常，超限归于 0:2 的 999999×128，60 次拒绝未污染主图。改回 192×128 并实际接受，原超限请求标为替换。再次超限后撤去，`withdrawn` 未冒认恢复。该探针向 RenderFrame 提交真实第二路，普通 Main 默认无附加请求。
- [x] B 已复核通过
- B 复核、回归与注释结论　[B2](#b2) 通过。`dual/offerror` 中 61 次独立出口超限，0:2 的 999999 × 128 单列，0:1 仍为 602 × 601、可交互且无新主因。`fixed` 改回 192 × 128 后有实际离屏提交，原错误标为替换。`withdrawn` 撤回同样未冒认恢复。反查 53 笔安全 UI 与第二路成功并行时主图仍只读。补明像素范围参与匹配及请求借用期。主路与离屏同时报错见 `framecopy/both`。帧详情的独立命中问题见 CR-012。

### CR-006 [P2] 材质回执改变正在输入的 Roughness 位置

- **位置与依据**　[PhysicalInspector.cpp](../../../../Editor/Panels/PhysicalInspector.cpp) 495–552、626–657 在材质编辑项上方直接插入可变高度的准备正文。[稳定命中设计](design.md#stable-targets)和[试用 16](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)同样覆盖活动字段。
- **触发与后果**　固定 Direct Lighting、Matte copper、Primitive 0 和滚动位置。Vulkan `draft/ready → waiting → insert → fault → recovered` 中仅切换准备结果，输入框上沿从 y=596 移至 633 再回到 596，原指针 (1123,608) 已离开输入框。OpenGL `fields` 同样移动 37 像素。插入点仍有效，另存值约 0.694，未观察到草稿丢失。
- **修正与复验**　使准备、跳过原因和上次颜色等动态正文不改变后续编辑区的布局。复验活动输入、固定指针和滚动下的准备等待、失败与恢复，对照字段矩形、插入点、提交次数和另存值。保留可查的上次票据和失败原因。
- [x] A 已整改并自检
- A 修正与证据　[A2](#a2) [PhysicalInspector](../../../../Editor/Panels/PhysicalInspector.cpp) 在材质控件前为整段交付结果预留三行，原票据、跳过和准备正文用同一 `...` 展开。`draft` Vulkan、`surfaces` 和 `matF` OpenGL 的活动 Roughness 都在 y=601，滚动量为 0，指针 (1123,608) 仍在框内。等待、长错误与恢复期间 0.64 左移插入 9，一次确认后另存读回 0.6940000057。对照五张原图和各自 err.log。
- [x] B 已复核通过
- B 复核、回归与注释结论　[B2](#b2) 通过。Vulkan `mat` 的 ready、waiting、insert、fault、recovered 五图中输入区均为 y=601–624。129 条记录滚动量均为 0，字段 ID 相同，原指针 (1123,608) 在框内。左移后插入 9，确认一次后另存读回 0.6940000057。核对 MaterialDelivery 及 PanelUi::Report 展开后的外层占位，保留现有说明。

### CR-007 [P2] 截图结果插到列表首部时，按住的 Copy 被挤走

- **位置与依据**　[WorkspaceFeedback.cpp](../../../../Editor/Panels/WorkspaceFeedback.cpp) 146–174、231–246 直接按完成顺序重排带按钮的结果。[稳定命中设计](design.md#stable-targets)要求详情内仍有资格的目标在操作期间保留位置和身份。
- **触发与后果**　Vulkan `copyrow/held → moved → after`。阻挡隔离目录写入，#1 失败后让 #2 等待 GPU。按住 #1 的 Copy (727,526)，恢复轮询使 #2 也失败。#1 仍可复制，但按钮上沿从 y=519 移到 582，原处变为 #2。松开后隔离回调没有收到 COPY，未误复制 #2。
- **修正与复验**　在交互结束前稳定原结果及其操作位置，正文和业务仍可更新。复验菜单和详情两个入口，覆盖另一笔完成、拒因出现或消失、原记录退役。仍有效时只复制原文一次，失效时不转交新行。
- [x] A 已整改并自检
- A 修正与证据　[A2](#a2) [截图详情](../../../../Editor/Panels/WorkspaceFeedback.cpp) 在按住 Copy 期间按请求号重排本轮结果，只保留到活动行的顺序和占高。新增行排在后面，退役只留空位。`copyF` 详情 y=519、`menu` 子菜单 y=361，#2 结束时 #1 保持位置，松开各一次复制原 45 字节。`copyRejectF` 追加无来源拒因时同样保持，`retire` 三笔结束淘汰原条目，松开无 COPY。剪贴板为隔离回调。
- [x] B 已复核通过
- B 复核、回归与注释结论　[B2](#b2) **未通过，P2 退回。** `row`、`menu` 中另一笔完成，`deny` 中拒因出现，按住位置分别保持 y=519、361、519，均复制一次原 45 字节。`retirement` 原记录真正淘汰，未复制替补项。新增 `pin`（Vulkan）与 `repin`（OpenGL）从空场景 Direct Lighting 的 ViewOutput #1 失败开始，延迟三笔 FrameOutput。在 (726,526) 按住 #1 的 Copy，放行 #2–#4 后松开。原请求、原因及 y=519 不变，ID 却从 1365574979 变为 2389196377。松开无 COPY，`repin/fresh` 原位新点击才复制 59 字节。
- **B2 剩余缺口与复验**　[WorkspaceFeedback.cpp](../../../../Editor/Panels/WorkspaceFeedback.cpp) 137–139、240、273–290。#1 从 recent 转入 issues 仍有效，但 Explain 把从 Capture details 变为 Unresolved capture 的展示标签压入 ID 栈。已补行前缀、占高及身份说明。按[稳定命中设计](design.md#stable-targets)，同一请求及原文换组须保留活动身份，仍只复制一次。复验两个入口的跨组、插入和真实退役，原文被替换时不能复制新消息。
- A 再次修正与证据　[A3](#a3)　截图 Copy 使用请求号、固定字段及原文摘要，换组只换显示标题。`pin-seal` 在 Vulkan 详情按住 #1，#2–#4 完成后仍为 ID 1365574979、y=519，松开复制一次原 59 字节。`repin-seal` 是 OpenGL File 菜单对照，ID 3145941893、y=361，原释放和新点击各复制一次。B2 同名详情输入另见 `detailagain-current`。`row-current`、`menu-current`、`deny-current` 遇插入或拒绝仍只复制原 45 字节。`retirement-current`、`newbody-current` 分别退役或替换正文，均无 COPY。
- **B3 复核**　通过。OpenGL `pin` 详情按住 #1 后完成三张真实窗口图，原故障转入未解决组，ID 1365574979 及 y=519 不变，松开一次复制原 59 字节。Vulkan `repin` 菜单 ID 3145941893、y=361，释放及新点击各一次。`retirement` 和 `newbody` 分别让原记录退役、原文改变，均未复制。核对两个入口、固定字段和独立标题。活动阶段的可读性另见 CR-013。

### CR-008 [P2] 三个窗口截图成功会清除仍未解决的视口截图故障

- **位置与依据**　[ScreenshotReadbacks.cpp](../../../../Runtime/ScreenshotReadbacks.cpp) 231–246 只保留三笔终态，[WorkspaceFeedback.cpp](../../../../Editor/Panels/WorkspaceFeedback.cpp) 119–144 直接用这段历史判断活动失败。[诊断增量](specs/editor-diagnostics/spec.md)要求独立成功不能清除未解决故障，[截图增量](specs/editor-screenshot-capture/spec.md)允许有界历史。
- **触发与后果**　Vulkan 正式程序 `empty/failure → one → two → three → gone`。空场景切 Direct Lighting，ViewOutput #1 因无几何和天空失败。保持同一文档和来源条件，连续保存 FrameOutput #2–#4。第三笔窗口成功后 `Capture issue` 和 #1 原因一起消失。`capture` 另用目录故障复现同样的三笔淘汰边界。
- **修正与复验**　区分按来源仍需处置的失败和最近完成列表，保持有界。复验超过三笔无关成功后仍可看到 ViewOutput 问题。同来源有效重试、问题解决或文档退役后解除相应提示，旧失败不得遮盖新结果。
- [x] A 已整改并自检
- A 修正与证据　[A2](#a2) [ScreenshotReadbacks](../../../../Runtime/ScreenshotReadbacks.cpp) 在三条最近结果外按来源跟踪最后受理号及对应失败。旧号迟到不覆盖新请求，新受理只清本来源，视口故障还核对 Scene。`empty` 无场景输出与 `captureF` 目录写入失败后，#2–#4 均保存真实窗口文件，摘要仍为 Capture issue，#1 的原因仍在 Unresolved capture。`captureF/success` 同来源 #5 重试成功并解除。
- [x] B 已复核通过
- B 复核、回归与注释结论　[B2](#b2) 通过。`pin` 的无几何场景与 `shots` 的目录失败均在 #2–#4 三张 1280 × 720 窗口图发布后保留 #1 的失败、来源及原文。`shots/success` 的同来源 #5 真正保存，摘要回到 Ready。核对受理、异步完成、文档身份和最近三条去重，补快照寿命及迟到编号说明。按住复制时换组的独立缺口仍计 CR-007。

### CR-009 [P2] 同批两次独立 F11 只切换一次专注

- **位置与依据**　[Workspace.cpp](../../../../Editor/Panels/Workspace.cpp) 1115–1117 每次都置 `m_ToggleFocus = true`，[WorkspaceLayout.cpp](../../../../Editor/Panels/WorkspaceLayout.cpp) 383–391 仅消费一次。[动作设计](design.md#action-routing)区分首次按下和 Repeat，禁止合并有效激活。
- **触发与后果**　Vulkan 正式程序 `capture/double → single` 中连续投递两组按下和释放，结果进入专注，再按一次返回。OpenGL `peerGL/err.log` 第 1–5 行明确锁定同一批 Press、Release、Press、Release，四个事件均无文本或弹层占用，`after.png` 仍只切一次。
- **修正与复验**　按顺序保留每次合格激活的效果。对照同批两次、三次 F11，跨批两次，长按 Repeat 和中断恢复。检查最终布局、专注状态与历史游标，单次菜单和底栏行为保持一致。
- [x] A 已整改并自检
- A 修正与证据　[A2](#a2) [Workspace](../../../../Editor/Panels/Workspace.cpp) 逐次反转待处理切换，保留原 Press 过滤和布局边界。`inputsF` 同批两组 F11 回原布局，三组后进入专注，一次 Press 加 Repeat 只退出一次，失焦与暂停批次无再激活。`crowded` 另查底栏专注和返回。未新增历史动作，保存后删除仍可一次撤销。
- [x] B 已复核通过
- B 复核、回归与注释结论　[B2](#b2) **未通过，P2 退回。** `actions` 的 2 次、3 次 F11、Press 加 Repeat、失焦暂停均符合预期。另从相同的 Inspector 关闭状态对照 `combo` 和 `split`。前者同批送 Ctrl+Shift+I、F11 两对按下释放，四事件均 allow=1、ui=0、popup=0，动作依次为 1、9。最终画面与后者仅重开 Inspector 时一致，未进入专注。分批按两键则进入专注，再按 F11 能回到已打开 Inspector 的布局。
- **B2 剩余缺口与复验**　[Workspace.cpp](../../../../Editor/Panels/Workspace.cpp) 1029–1042、1113–1117 将显示面板和专注分别记录，[WorkspaceLayout.cpp](../../../../Editor/Panels/WorkspaceLayout.cpp) 313–330、383–391 先反转专注，再因较早的 m_Reveal 强制退出，丢失后一个合格动作。Vulkan `two` 从专注同批触发两次 Inspector 后仍显示该面板，分批 `twosplit` 已关闭。同批第二次判断仍读旧的专注状态。按[动作增量](specs/editor-session-input/spec.md)保留激活顺序和每步更新后的资格。复验上述混合顺序及逆序、两次 Inspector 与分批结果、退出专注后的停靠、重复与中断，不能额外写历史。
- A 再次修正与证据　[A3](#a3)　以顺序更新的目标专注状态判断下一动作，实际停靠容器在布局时切换。关闭面板撤销其待选页请求。退出专注先恢复普通停靠树，再消费仍有效的选页。`combo-seal`、`split-seal` 均为 1、1、9、9，进入专注时画面一致，再按 F11 均显示 Inspector，`final.ini` 完全一致，选中 0xA1253392。返回后标题栏焦点高亮有别，同批的显式选页延至返回后生效，分批已先选页。正文与停靠相同，未额外强制移焦，请 B 核对。`two-seal`、`twosplit-seal` 均为 9、1、1，最终均关闭 Inspector。`reversecombo-current`、`reversekeys-current` 逆序均为 9、1，结果一致。`actions-current` 验双按、三按、Repeat、中断及保存并行删除撤销，未多写历史。`menuactions-current`、`returnmix-current` 对照菜单、底栏与实键长按。
- **B3 复核**　通过。Vulkan `combo / split` 同批与分批均按 1、1、9、9 执行。专注画面一致，退出均为 Inspector，正文和停靠文件相同。返回后标题栏高亮有别，核对显式选页的时机，`postkey` 再次专注、退出、关闭和重开均有效。OpenGL `two / twosplit` 均为 9、1、1，最后 Inspector 已关闭。`actions` 双按、三按、Repeat 和中断符合预期，先保存后删灯的文件保留 18 个实体和 day，一次撤销恢复。保留 A3 逆序对照。补明目标状态、容器状态和待选页失效条件。

### CR-010 [P2] 普通保存会截断同批后续的合法编辑

- **位置与依据**　[EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp) 1172–1186 在 `workspace.file` 有值时退出整个事件循环，到 1338 后才受理文件动作。[动作增量](specs/editor-session-input/spec.md)与[文件规格](../../../specs/scene-document-persistence/spec.md)要求按序消费有效动作，保存快照允许后续编辑。
- **触发与后果**　OpenGL `peerGL` 在已有路径且选中方向光时送入 Ctrl+S 和 Delete 两组按下、释放。`err.log` 第 101 行起四事件只访问 i=0，`afterSave.png` 显示 Save #3 完成、灯仍在、文档干净。下一批单独 Delete 能删除同一目标。普通保存无需模态，未出现输入占用。
- **修正与复验**　先按 Ctrl+S 时的内容捕获保存，再让后续独立按键按最新资格处理。复验保存后删除应留下含灯的文件、已删灯的脏文档和一次可撤销编辑。倒序则保存删灯结果。另查未命名保存和打开确认仍能拦截穿透，文件忙时不重复受理。
- [x] A 已整改并自检
- A 修正与证据　[A2](#a2) [EditorSession](../../../../Editor/Session/EditorSession.cpp) 在普通 Save 到达时立即捕获已命名文档，刷新槽状态，再按序处理后续输入。`inputsF` 同批先保存再删除，文件 18 个实体含 day，活动场景已删灯且脏，一次撤销恢复。`ordered` 反向保存 17 个且无 day、文档干净。`busycase` 两次存盘加删除只受理一次保存，删除仍生效。`dialog` 未命名保存和打开继续阻断穿透。
- [x] B 已复核通过
- B 复核、回归与注释结论　[B2](#b2) 通过。`actions` 同批先保存后删除的四个事件均被处理，Save #3 的文件含 day 共 18 个实体，当前场景已删灯且脏，一次撤销恢复。`order` 倒序为 17 个且无 day，界面干净。`busytest` 两次保存加删除只产生一次保存和一次删除，`through` 未命名保存及打开模态未穿透。核对立即捕获后的槽资格刷新、延后替换及历史游标，保留相关注释。

### CR-011 [P2] 高 DPI 窄窗裁掉当前故障摘要和底栏详情入口

- **位置与依据**　[WorkspaceLayout.cpp](../../../../Editor/Panels/WorkspaceLayout.cpp) 402–462 先排完所有操作，[WorkspaceFeedback.cpp](../../../../Editor/Panels/WorkspaceFeedback.cpp) 548–608 才分配详情、选择和摘要。[受限工作区场景](specs/editor-diagnostics/spec.md)要求不开菜单也能识别状态并查看详情。
- **触发与后果**　OpenGL 正式程序 `narrow` 选灯后打开缺失的 MissingB1。144 DPI、740 × 430 的 `small.png` 只剩 `Di` 和残缺的错误标记，无法分辨故障来源。500 × 420 的 `tight.png` 连底栏详情按钮和摘要都在可见范围外。顶栏 Scene status 仍可打开，恢复 1280 × 720 后能读到 Open #2 失败。Vulkan `capture/tight.png` 也有右端裁剪。
- **修正与复验**　分配操作区之前为可辨认的状态、详情和当前选择留出空间，拥挤时保留文件及布局恢复入口。用上述尺寸、96 与 144 DPI、有无选择、专注往返重放。切换等待、长错误和恢复，核对来源可辨、入口可点、选中名称可查且没有旧位置命中。
- [x] A 已整改并自检
- A 修正与证据　[A2](#a2) [底栏](../../../../Editor/Panels/WorkspaceLayout.cpp) 按可用字号宽度先收拢面板操作，保留 Reset、Details 或 `...`、短名称及有来源的故障摘要。`barsF` 144 DPI 的 740×430 可见 [x] File error，500×420 可见 [x] File，点击打开 Scene 详情。`crowded` Vulkan 同尺寸悬停显示 Directional 96 lux，专注、返回、重置、转 96 DPI 后按新位置可打开详情。`captureF` 对照 540×430，`bareF` 无选择时从 Reading scene 切换为文件故障，进出专注、跨屏后仍可查看，再次打开成功回到 Ready。
- [x] B 已复核通过
- B 复核、回归与注释结论　[B2](#b2) **未通过，P2 退回。** `edge` 在 144 DPI 选灯、打开 MissingB1 后，740 × 430 能读 [x] File error，专注往返和 Details 正常。500 × 420 能读 [x] File，悬停可见 Directional 96 lux，`...` 打开 Scene。`bare` 无选择时能从 Reading scene 转为文件错误，跨屏后仍可查看。Vulkan `small` 仅作无选择对照。
- **B2 剩余缺口与复验**　OpenGL 正式程序 `thin` 保持同一选择与错误，只改变客户区宽度。144 DPI、高 420 时，416 只露 [x] F，392 仅余 [x]，320 连故障标记也消失，底部 32 像素内原告警色像素由 500 宽的 140 降至 0。此时仍能点击 (225,403) 打开 Scene，移到 96 DPI 后标记重现。[WorkspaceLayout.cpp](../../../../Editor/Panels/WorkspaceLayout.cpp) 423–478 收拢操作后仍固定排 Panels、Reset，[WorkspaceFeedback.cpp](../../../../Editor/Panels/WorkspaceFeedback.cpp) 650–712 从剩余宽度再扣名称和间距，摘要可被完全裁掉。按[受限工作区要求](specs/editor-diagnostics/spec.md)继续收拢低优先级操作，保留能辨来源的短摘要、选择查询及恢复入口。复验 `edge`、`thin` 两种 DPI 和有无选择，检查等待、故障、恢复和详情命中。
- A 再次修正与证据　[A3](#a3)　极窄时将面板和重置收进 UI，保留完整的故障标记和来源。可从 UI 或详情悬停查选择。详情页签及 Scene 操作按宽度换行。`thin-seal` 实际选灯并打开 MissingB1，在 144 DPI、高 420、宽 500 / 416 / 392 / 360 / 320 时均读到 [x] File，底部 32 像素内原告警色各 140 点。320 宽点 (86,404) 开 Scene，UI 内可查 Directional 96 lux 并重置。移回 96 DPI 仍可见，重开参考场景后告警消失。`edge-current`、`smallest-current`、`bare-current` 对照宽度阈值、Vulkan 有无选择、Reading scene → 故障 → 恢复和专注往返。极窄时详情仍需纵向滚动，未承诺所有菜单和字段都能单行展开。
- **B3 复核**　通过。Vulkan 正式程序 `thin` 选灯后打开缺失场景，144 DPI、高 420、宽 500 / 416 / 392 / 360 / 320，底栏均可读 [x] File，底部 32 像素告警色各 140 点。320 宽悬停和 UI 菜单能查全名，点击 (86,404) 能开 Scene，重置可用。回到 96 DPI 后仍有提示，正常打开后解除。OpenGL `brink` 核对 492 / 491 和 328 / 327 的收拢边界及专注往返，`status` 核对 320 宽的 [x] Capture、失败正文和重试。补明短标题与名称分配。活动截图行另见 CR-013。

### CR-012 [P2] 按住帧首错的 Copy 时，窗口票据行消失会挪走按钮

- **位置与依据**　[WorkspaceFeedback.cpp](../../../../Editor/Panels/WorkspaceFeedback.cpp) 458–465、529–548 在主因上方按本轮窗口票据有无增减一行。[交互增量](specs/editor-session-input/spec.md)和[详情设计](design.md#stable-targets)要求异步正文变化时保留仍有资格的命中区域。此处与 CR-007 的截图身份变化分开处理。
- **触发与后果**　Vulkan `framecopy/held → missing → after`。主图准备失败，首票 288。按住 Primary failure 的 Copy (727,618)，保持主图故障、指针和滚动不变，仅把交换回执置假。最近窗口票据行撤下，首错与按钮 ID 2841030822 不变，按钮上沿却从 y=610 移到 589。原处松开未复制，`fresh` 在 (727,596) 新点击才收到 39 字节原文。未模拟真实驱动故障。
- **修正与复验**　使回执有无及上方诊断变化不挤走活动按钮。窗口交接仍须如实显示未确认，不能保留假票据。重放票据消失和重现、离屏问题并发，仍有效的同一首错应在原处复制一次，目标替换时终止旧手势且不得误复制。
- [x] A 已整改并自检
- A 修正与证据　[A3](#a3)　当前回执缺失时原位显示 Window ticket unconfirmed。主图与离屏新故障各取会话内独立记录号，恢复沿用原号。按住时保留所属记录组和字段的内容坐标，不借存正文，不改变提交及交互资格。`framecopy-seal` 首票 282，按住 (727,618) 让回执消失，第二次按住时恢复回执并加入离屏故障。两次均在 y=610 原位各复制一次 39 字节。`framechange-seal` 相同正文从记录 1（票 280）换至 2（票 345），旧释放无 COPY。反向 `peerhold-current` 暴露离屏按钮上方短暂出现主图来源，补齐组定位后 `peerhold-seal` 在 y=589 按住，离屏来源、View 0:2、正文和按钮不变，松开仅复制原 43 字节，随后正常排版至 y=783。
- [x] B 已复核通过
- B 复核、回归与注释结论　B3 退回后由 A4 再次修正，B4 复核结果见下。
- **B3 复核**　**未通过，P2 沿原号退回。** OpenGL `framecopy` 首票 274，交换回执撤下、恢复及并发离屏失败时两次均在 y=610 复制一次 39 字节。Vulkan `framechange` 首票 291 → 361，同一正文换到新记录，旧释放无复制。`peerhold` 反向插入主因时离屏来源与 y=589 不变，复制一次 43 字节，释放后正常排到 y=783。
- **B3 反例**　`recover` 在 1280 × 370、96 DPI 的 OpenGL 窗口，主图故障后打开 Frame 详情，先滚到底并停止，再在 (726,264) 按住 Primary failure 的 Copy。仅让同目标主图恢复。记录 1、首票 306、原文和 ID 4035354652 均未变，按钮上沿从 y=256 移至 293。原处松开无复制，(726,301) 新点击才复制。完全相同的滚动与按下保持故障不恢复，`recoverstill` 在 y=256 释放成功。Vulkan `recovervk` 在常规 1280 × 720 增加一次 UI 错误作为附因后同样滚到底，首票 285，按住时 y=564 → 601，原处松开同样失效。
- **B3 位置、依据及复验**　[WorkspaceFeedback.cpp](../../../../Editor/Panels/WorkspaceFeedback.cpp) 477–516、600–603、847 只保持内容坐标。转历史时下方恢复指引消失，滚动上限变小。[ImGui](../../../../ThirdParty/imgui/imgui.cpp) 8661–8664、12505–12510、12819 先限制滚动量，再将内容坐标换回屏幕位置。按[稳定命中要求](specs/editor-session-input/spec.md)在手势结束前保持有效目标的屏幕命中范围，允许用户自行滚动。复跑上述三例和原换票、换记录、双路顺序，仍有效时原位释放应只复制一次，失效时不得转交。
- A 再次修正与证据　[A4](#a4)　保留组和字段定位。有效 Copy 按住且列表已滚动时，若正文变短，在子窗口末尾补至上轮内容高度，不回写滚动量，不保留过期正文。松开或目标失效后撤去占位。截图列表的 Copy 和 Cancel 复用相同保护。
- A 回归　`recover`（OpenGL，1280×370，首票 305）和 `recovervk`（Vulkan，1280×720，首票 277，含附因）在同一首错转历史时，按钮分别保持 y=256、564，滚动上限分别保留 66、46，原位释放各复制一次原 39 字节。释放后上限缩到 29、9，移到 y=293、601 新点击再各复制一次。`recoverstill` 故障持续时一次复制。`wheel` 主动上滚使按钮从 y=256 移至 322，原位释放无复制。`framecopy` 消失和重现各一次复制，`framechange` 同文换记录无复制，`peerhold` 主图故障插入后仍复制一次原 43 字节。
- **B4 复核**　通过。OpenGL `short`（1280 × 370、首票 307）和 Vulkan `cause`（1280 × 720、首票 284，含 UI 附因）先滚到底再按住 Copy，恢复后都显示 Recovered，记录 1、按钮 ID 4035354652 和原文未变。按住时上沿分别保持 y=256、564，滚动上限保持 66、46，原位松开各复制一次 39 字节。释放后上限降到 29、9，新点击才再复制。Vulkan `constant` 不恢复时一次复制。`move` 先恢复再主动上滚到 0，按钮移至 y=322，旧位置释放无复制。
- **B4 回归**　`ticket` 首票 281，交换回执撤下和重现、离屏故障插入时保持 y=610，两次各复制一次。`replace` 首票 280 → 344，同文换记录后旧释放无复制。`peer` 按住离屏故障时插入主因，来源不变，在 y=589 复制一次 43 字节，松开后回到 y=783。补齐滚动范围和布局占位的说明。

### CR-013 [P2] 极窄窗口的截图详情无法查看每笔活动请求的阶段

- **位置与依据**　[WorkspaceFeedback.cpp](../../../../Editor/Panels/WorkspaceFeedback.cpp) 171–195、847–855 在 Cancel 右侧禁用换行，超宽时没有完整行提示或横向查看入口。[Workspace.cpp](../../../../Editor/Panels/Workspace.cpp) 1177–1184 的 File 子菜单也复用此列表。[截图增量](specs/editor-screenshot-capture/spec.md)要求详情能分清各笔的来源、编号和阶段，[诊断增量](specs/editor-diagnostics/spec.md)要求窄窗长内容可查。CR-011 已解决底栏入口，这里是打开详情后的活动行。
- **触发与后果**　144 DPI、320 × 420。Vulkan `queue` 暂缓 GPU 轮询并连续请求四次 FrameOutput，三笔受理、一笔队满拒绝。底栏能看到 [x] Capture，详情仅露出 `#1 FrameOut` 等前缀。悬停无全文，滚到底能读拒因，不能读各笔阶段。点第一笔取消，仅该按钮变灰，右侧文字区域不变。OpenGL `writing` 从 File 连续截图两次，暂缓接收文件完成结果，500 宽可见 Encoding，320 宽 `pair` 前两行文字与 `queue/rows` 的 (132,181) 起 140 × 80 区域逐像素相同。用户无法逐笔区分等待读回、写入和取消中。两例均核对磁盘结果，`queue` 只有 #1 取消，#2、#3 各发布一次，`writing` 两笔均保存。
- **修正与复验**　保持取消按钮位置和完整编号绑定，为裁剪的活动行提供可达的完整来源、阶段和原文档提示。复跑两例，检查详情和 File 两入口、不同来源并发、阶段切换、取消中及槽复用。可在不放大窗口的情况下逐笔查阅，旧释放不得影响替补项。
- [x] A 已整改并自检
- A 修正与证据　[A4](#a4)　File 与详情共享固定槽行。保留完整请求号作 ID，按按钮右侧实际余宽选择长文或编号加短阶段。裁剪时悬停文字或按钮（含禁用）可查完整编号、来源、阶段及 previous scene。同步随包指南。`queue`、`changed`、`writing` 在 144 DPI、320×420 验证 GPU 等待、取消中及编码写入。`changed` 中三行按钮在主动滚动前保持 y=180、223、266，取消 #1 后其余两笔各发布一次。`writing` 两笔均保存。
- A 回归　`tip` 与 `filemix` 分别用详情和 File，`filetiny` 另查跨行悬停。ViewOutput、FrameOutput、SceneHDR 同屏可查。按住 #1 换为同槽 #4294967297，旧释放没有发出取消，只有随后新点击发出高位编号。`mixed` 空场景 ViewOutput 失败时 FrameOutput 仍保存。`pairreal` 在参考场景以 File 同时观察 #1 ViewOutput 和 #2 FrameOutput，从等待 GPU 转入编码写入后切到详情，按原号分别落盘 602×601 和 1280×720 各一份。`pin`、`repin` 回归换组后复制。正式程序 `status` 核对失败、窄窗详情、退出专注和恢复后再次发布。
- [x] B 已复核通过
- **B4 复核**　通过。Vulkan `narrow` 在 144 DPI、320 × 420 连续申请四次，三笔受理。前三行在主动滚动前保持 y=180、223、266。取消 #1 后可从短行及禁用按钮读到 Cancelling，#2、#3 仍为 GPU wait，分别保存 320 × 420。Vulkan `pending` 的两笔 Writing 在 500 和 320 宽时均可查，悬停显示 FrameOutput 和完整阶段，最终各保存 1280 × 720。
- **B4 回归**　OpenGL 详情 `highid`、Vulkan File 菜单 `fileid` 对照三个来源、旧文档和同槽换号。长号或较长阶段在极窄行仍有裁剪，文字和按钮悬停可查全文。#1 换为 #4294967297，旧释放不发取消，独立新点击才发出高位号。此组为快照输入。Vulkan `inflight` 用真实申请核对 File 等待、写入及详情，#1 ViewOutput 和 #2 FrameOutput 各落盘一次，分别为 602 × 601 和 1280 × 720。补高位编号的查阅入口和列表占位条件。

### CR-014 [P2] Scene 页新增文件错误会挪走正在复制的导入拒因

- **位置与依据**　[WorkspaceFeedback.cpp](../../../../Editor/Panels/WorkspaceFeedback.cpp) 425–487 在 Model import 之前按 `doc.lastFailure` 插入文件错误及恢复提示。打开失败由 [SceneDocuments.cpp](../../../../Editor/Session/SceneDocuments.cpp) 579–582 结算，未安装新文档，[EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp) 194–224、1356–1365 保留原导入拒因。按[交互增量](specs/editor-session-input/spec.md)和[详情设计](design.md#stable-targets)，同一有效字段须在异步更新中保留位置和手势。本项发生在 Scene 页，区别于已关闭的截图和帧详情问题。
- **触发与证据**　OpenGL `parallel` 与 Vulkan `parallelvk`。在空文档用 File > Import Model 输入 `Assets/Other/Bad%.gltf` 触发拒绝。暂缓文件回执，打开缺失的 `Assets/Scenes/MissingB1.scene.json`，进入 Scene status，在 (727,592) 按住 Import request declined 的 Copy。指针不动，不滚动，仅放行 Open #1 失败回执。对照 `held → changed → after`，原按钮 ID 537282909 和待复制内容未变，上沿由 y=584 移至 679，松开未复制。随后主动滚动，单独点击 (727,514) 才收到含原路径的 91 字节。未误复制新增文件错误。
- **对照及影响**　同后端 `fixedgl`、`fixed` 保持回执暂停，按下时的正文区域与对应反例相同。按钮保持 y=584，原位释放和滚动后新点击均各复制一次。四例都通过真实路径校验和文件请求，探针控制文件结果交付时间。现场可丢失一次合法复制，需要重新定位并点击。
- **修正与复验**　让同一导入诊断在文件错误到达时保持来源、命中位置及复制资格，文件作业和反馈继续推进。重放上述四例，原位释放应只复制原文一次。另验原文档换代或目标确实失效时终止手势，不能把旧释放转给替补按钮。保留主动滚动及已通过的帧、截图对照。
- [x] A 已整改并自检
- A 修正与证据　[A5](#a5)　将原帧详情的分组和字段定位提取为 FeedbackLayout，场景和帧详情共用。固定按钮只保留滚动范围，正文操作另保留分组与字段坐标。文件回执照常更新，按住时仅限制前文占高，松开恢复自然布局。Scene 操作绑定文档槽及代号，已受理任务的诊断另带操作号，Copy 沿用原文字节摘要。不缓存正文或授权。保留 B4 注释，头文件说明随共用范围调整。
- A 原例　`parallel`、`parallelvk` 和 `fixedgl`、`fixed` 四例重放。Open #1 失败后同一文档仍为 0:1，Reading scene 转为 Idle，Open #1 failed 和重试资格及时出现。与持续暂停对照，Model import 标题、原拒因和按钮位置一致。原位 y=584 释放仅复制一次含 `Assets/Other/Bad%.gltf` 的原 91 字节。松开可读文件错误，主动滚动后在 y=506 新点击再复制一次。`live` 正式程序的失败页及滚动后正文与 Vulkan 探针关键区域一致。
- A 失效与边界　`success` 实际打开 ForwardReference，文档 0:1 → 0:2，旧拒因清除，无复制。`same`、`text` 分别在测试副本换文档代号但保留同文、保留文档但换正文，旧释放均无效，仅新点击复制新目标。`wheel` 主动滚出原位置不复制。`detail` 首次点在第二个按钮下方，未命中，不计成功手势。`modeldetail` 改在 (727,614) 按住 Import details，按钮保持 y=606，释放一次复制 53 字节。`retry` 仅重开 Open Scene 草稿。
- A 回归　`short`、`cause` 对照滚到底的两端恢复，`move` 主动上滚，`ticketlit`、`replace`、`peer` 核对窗口票据、换记录和离屏并发，`shot`、`narrowagain`、`normal` 对照截图换组、窄窗取消及正式程序目录故障恢复。 初次 `ticket` 仍是空场景测试图，未命中主图故障按钮，不计通过。另用 `ticketlit` 记录打开场景与视图选择，按实测位置按下。 `narrow` 在取消后失去前台，自动检查中断，保留日志，仅计完整重跑。
- [x] B 已复核通过
- B 复核、回归与注释结论　[B5](#b5) 通过。OpenGL `bparallel`、Vulkan `bparallelvk` 重放原例，`bfixedgl`、`bfixed` 持续暂停文件回执对照。两组均等待 1.1 秒。按住期间，失败组的 Open #1 已结算，文档仍为 0:1，导入拒因仍有效。四例的标题、按钮和正文区域像素一致，ID 875518617 保持 y=584，原位释放只复制一次含 `Bad%.gltf` 的原 91 字节。主动滚到底后 y=506 新点击才产生第二次复制。正式程序 `native` 的失败正文与滚动后区域分别与两端探针松开后的画面匹配。
- B 失效与相邻字段　`install` 打开 ForwardReference 后文档换为 0:2，旧拒因清除，未复制。`oldkey` 换代保留同文、`newreason` 同文档换正文，均只在新点击时分别复制 91 和 11 字节。`roll` 按住时主动滚走，原位松开未复制。`second` 在底部按住 Import details，文件失败后仍在 y=606，释放仅复制该字段的 53 字节。
- B 取消、重试与定位　新增 `cancelended`，在 (754,392) 按住 Cancel file，再放行失败回执。按钮失去资格，旧释放未触发取消。与 `retryopen` 一样，单独点击 Open 只打开新草稿，没有第二笔文件操作。正式程序 `locate` 在隔离副本更改模型源触发 Save As #2 失败，按住并释放定位按钮可打开 Assets，源 scene 为 0。恢复原文件后重新另存，读回两份 Reference.gltf 实例，均保留源版本。补齐文档内的诊断分组和操作号说明。

## B 的注释覆盖

### B1 · 首审

已通读 A1 的 21 份第一方 C++ / CMake 文件，逐份补写或更正说明。同步核对随包指南、六份变更文档、change 的全部工件与直接消费位置。表中成对文件包括 .cpp 和 .hpp。

| 文件或模块 | 职责与接口合同 | 流程、失败状态与剩余缺口 |
|---|---|---|
| Editor/CMakeLists.txt，Workspace 两文件、WorkspaceLayout.cpp、WorkspaceFeedback.cpp | 补正式目标归属、跨帧动作、禁用原因的寿命、页签打开作用域和状态来源。核读 ActionRouter、EditHistory、窗口设置和交换链 | 补请求与确认分列、消息优先级、读回复制和槽位占位。输入顺序、详情命中、窄窗及错误归属待按 CR 复核 |
| PanelUi 两文件、AssetPanel.cpp、PhysicalInspector.cpp、ScenePanels.cpp | 补 Report 生命周期、展开与预览的高度、目录和源 scene 身份、灯光明细裁剪、相机回执占位。核读 AssetBrowser 及资产需求交接 | 保留显示转义、数值单位、匹配提交与图标命中说明。材质区布局待 CR-006 |
| DocumentPanel 两文件、SceneDocumentTypes.hpp、SceneDocuments.cpp | 补模态输入前提、文件槽与最近受理号的区别、路径转换失败边界和取消收束。核读 SceneImport 与文档发布 | 保留确认、捕获、冻结和提交顺序。版本失效与保存跟进待 CR-001、003、010 |
| EditorSession 两文件、UiFrame.hpp、Runtime/Frame.cpp | 补后端来源、原文档退役、回执时机、版本字段、票据与实际采样。追到 Main、View、UiRenderer、原生 Present 和拾取消费 | 保留图重建、提交与退休约束。交换前后交互、错误目标和恢复待 CR-002、004、005 |
| ScreenshotTypes.hpp、ScreenshotReadbacks 两文件 | 补活动槽与最近结果的顺序、拒绝身份及快照借用期。核读 ScreenshotEncoding 的文件发布边界 | 补缺少来源及晚取消的处理说明。重排和故障保留待 CR-007、008 |

### B2 · 整改复核

- **文件与确认**　补 [DocumentPanel.hpp](../../../../Editor/Panels/DocumentPanel.hpp) 的替换确认版本及关闭失效通知、[SceneDocumentTypes.hpp](../../../../Editor/Session/SceneDocumentTypes.hpp) 和 WorkspaceFeedback.cpp 的保存跟进说明。核对 DocumentPanel.cpp、SceneDocuments.cpp、SceneImport、普通保存捕获、EditHistory 与 Main 的退出边界。
- **图像和会话**　补 EditorSession.cpp / .hpp、UiFrame.hpp、Runtime/Frame.cpp 的独立请求范围、借用、故障来源及迟到拾取。区分窗口票据、View 生产票据、交换和命中资格。核对 View、UiRenderer、DeviceHost 和 PickReadbacks。保留 PhysicalInspector.cpp 的固定占高及 PanelUi 弹层说明。帧详情排版待 CR-012。
- **截图与布局**　补 Runtime/ScreenshotReadbacks.cpp 的快照及接管时机、Workspace.hpp 和 WorkspaceFeedback.cpp 的行高、作用域及去重。核对 ScreenshotReadbacks.hpp、ScreenshotTypes.hpp、ScreenshotEncoding 与两个入口。保留 Workspace.cpp、WorkspaceLayout.cpp 的布局和激活说明，CR-007、009、011 整改后须复核对应身份、顺序和窄窗规则。未变化的 B1 覆盖继续有效。

### B3 · 整改复核

- **动作和停靠**　核对 Workspace.cpp / .hpp、WorkspaceLayout.cpp 到 ActionRouter、会话批次和 DrawPanels。补取消待选页、当前容器与后续动作目标的区别，保留延后选页和窄窗菜单说明。核对 Runtime.md 的 UI、Reset 和悬停指引。
- **状态与复制**　核对 EditorSession.cpp、UiFrame.hpp、WorkspaceFeedback.cpp 到 Runtime 帧回执、ScreenshotReadbacks、PanelUi 和 ImGui 子窗口。补两路共用序号、字段键、内容坐标、裁剪和摘要分配，保留 UiFrame.hpp 的身份及恢复说明。CR-012 的滚动范围和 CR-013 的逐笔查看待整改后再核。其余沿用 B1、B2 全文覆盖。

### B4 · 整改复核

- 通读 WorkspaceFeedback.cpp 和 Runtime.md。补明 PreserveScrollRange 的调用时机、内容尺寸与屏幕坐标、占位及主动滚动，核对帧与截图两条调用路径。补高位编号的完整提示及按住时的逐行匹配，保留原请求身份、同文换代和取消边界说明。
- 从 Workspace 两入口追到 PanelUi::Tooltip、ImGui 子窗口滚动与裁剪，从 EditorSession、Main 追到 ScreenshotReadbacks 和文件发布。核对 SceneDocuments、SceneImport 和 Scene 页的独立消息来源。CR-014 整改后须复查 Scene 页说明，未变部分沿用前轮全文覆盖。

### B5 · 最终复核

- 通读 [Workspace.hpp](../../../../Editor/Panels/Workspace.hpp) 和 [WorkspaceFeedback.cpp](../../../../Editor/Panels/WorkspaceFeedback.cpp)。补明正文子窗口的作用域、旧锚点的消费与续存、分组和字段的匹配顺序，以及字段消失时如何结束裁剪。区分已结算文件的回执号、未受理的导入拒因和已受理任务的身份。
- 核对 SceneDocuments、SceneImport、EditorSession、Workspace 动作与弹层、资产定位及 ImGui 按钮的直接消费路径。保留固定操作行、正文摘要、滚动范围与主动滚动说明。其余文件沿用前轮全文覆盖，未发现待澄清的接口或失败状态。

## B 的验收

### B1 · 首审结论

- **版本与处置**　B1 只完成首审。11 项均待 A 处理，无撤回、无复核勾选。工作区与暂存区差异检查、本地链接及 change 严格校验通过，全量 OpenSpec 严格校验 58/58。
- **代码正确性**　首审未通过。保留上述反例及已通过的对照项，整改后核对新的工作区、程序、资源和受影响路径。
- **注释可读性**　本轮注释覆盖和 L0 检查完成。行为整改可能改变所列合同与失败路径，待 B 复核最终实现后单独签收。

### B2 · 本轮结论

- **版本与处置**　[本轮候选与证据](#b2)。已勾 CR-001 至 006、008、010 的 B 复核项。CR-007、009、011、012 交 A。A 原勾选与证据保留，未做 Git 提交、规格同步或归档。
- **代码正确性**　未通过，退回整改。两处 Copy、同批布局动作和窄窗摘要有可重放反例。需提交修正后的候选并复验，当前不能签收。
- **注释可读性**　未签收。9 份产品文件仅修改注释。L0 核对去除注释后的代码、指令、宏续行和行尾，工作区与暂存差异、本地跳转及 change 严格校验通过，全量严格校验 58/58。待四项行为确定后核对最终实现和说明。

### B3 · 本轮结论

- **版本与处置**　[受审输入及实测](#b3)。本轮只新增 CR-007、009、011 的 B 勾选，保留 B2 通过的 8 项和 A 的记录。未勾 7.1，未提交 Git 或归档。
- **代码正确性**　未通过，退回整改。CR-012 仍能使有效复制手势失效，新增 CR-013 使活动截图阶段不可查。无误报撤回，待 A 交回新候选。
- **注释可读性**　未签收。5 份 C++ 文件仅改注释，L0 核对去注释后的原始字节、行尾、指令和续行。差异、链接、change 与全量严格校验通过（58/58）。两项修正后的交互说明仍需核对。

### B4 · 本轮结论

- **版本与处置**　[候选与独立实测](#b4)。仅新增 CR-012、013 的 B 勾选。CR-014 交 A，保留既有 A 勾选和历史证据。未勾 7.1，未提交 Git、同步或归档。
- **代码正确性**　未通过，退回整改。两端均复现 CR-014，原导入拒因仍有效时文件失败回执挪走活动按钮。无误报撤回。
- **注释可读性**　未签收。本轮产品差异仅为 WorkspaceFeedback.cpp 注释，L0 已核对非注释字节、行尾、指令和续行。工作区和暂存差异、链接、change 与全量严格校验通过（58/58）。待 CR-014 修正后核对最终版本及说明。

<a id="b5-acceptance"></a>
### B5 · 2026-12-22 最终签收

- **签收版本**　[上表基准](#handoff) 加 B5 工作区。`build/I01-D01-T04/B5/products.json` 的 22 项产品清单 SHA-256 为 `0a103ad993dd73f2c9f21825155d31d730213c86e3560b9e32afca7a31ea5e41`。同目录 `inputs.json` 登记 35 项签收输入，`evidence.json` 登记独立证据。相对 A5，仅两份产品文件的注释、本单和 [tasks 7.1](tasks.md) 变化。
- **代码正确性　已签收。** 依据本单历轮实测、[B5 回归与限制](#b5)，T04 约定范围内动作资格、异步反馈、帧与截图归属、窗口和工作区交互通过。CR-001 至 014 全部复核通过，零撤回，无待补证项。
- **注释可读性　已签收。** 覆盖本轮 21 份第一方 C++ / CMake 文件及随包说明。B5 以 L0 核对两份变更源码，除独立注释行外字节及行尾一致，指令和宏续行未变。未为纯注释重建，实跑版本为 A5。工作区与暂存差异检查、本地链接、change 和全量严格校验通过（58/58）。
- **交接**　仅新增 CR-014 的 B 通过勾选及 7.1。交 A 核对签收输入并执行 8.1、8.2。产品或构建输入改变时交 B 复核相应范围。D01 整体验收登记仍待 A 收尾。未提交 Git、同步主规格或归档。

A 将最终验证记入 change tasks，按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)留存签收记录后复位。
