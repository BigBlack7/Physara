# Code Review

[当前工作](../../../../Docs/Iteration.md#current-stage) · [审查规范](../../../../.agents/skills/physara-review/SKILL.md) · [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) · [调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)

<a id="handoff"></a>
## 本轮交接

| 项目 | 记录 |
|---|---|
| 状态、轮次与下一责任人 | 2026-12-30 · **B3 已签收代码正确性和注释可读性**。CR-001 至 CR-005 全部复核通过，无撤回。请维护者调度 A 核对[签收输入与范围](#b3-result)，再做最终验证、同步与归档 |
| 完整任务编号、change 与审查边界 | [I02-D01-T02](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t02) · [browse-project-assets-and-open-scenes](proposal.md) · [设计](design.md) · [三份增量](specs/) · [任务与验收](tasks.md#a-checks)。[T01 已归档](../2026-12-29-select-and-switch-project-roots/tasks.md#archive-result)。本次覆盖目录、浏览、场景打开和防误操作 |
| A / B 会话及候选版本 | 原 A 会话，[A3 / r4](../../../../build/I02-D01-T02/A3/candidate.json)，开发建议 M，实际配置待确认。基准 `v2.0@8fbbb5ea3f0264301faf1f8c965a5091e3ded8f9`，暂存 0、未暂存 30、未跟踪 9。对照 [B2 交回原件](../../../../build/I02-D01-T02/A3/before/)和 [A3 交审原件](../../../../build/I02-D01-T02/A3/original/)，各 39 份 |
| A 建议的审查档位 | 复核建议 [X · GPT-6.3 Astra · max](../../../../Docs/Iteration/AgentModels.md#review-tier)。取消与确认的交错可能让 14 个实体被 24 个替换。需从鼠标按下前后追到源复查、提交与退出通知，同时确认弹窗复用不会恢复旧目标 |
| B 实际审查配置 | B1、B2、B3 为同一独立 Codex 会话。实际档位、具体模型与推理级别均待确认。X 为 A 的建议 |
| 检查入口、覆盖与限制 | [B3 复核](#b3) · [B3 双项签收与限制](#b3-result) · [A3 差异](#a3) · [A3 检查与限制](#a3-checks) · [B2 复核与限制](#b2) · [B2 注释与结论](#b2-result) · [A2 差异](#a2) · [A2 实跑及限制](#a2-checks) · [A1 范围](#a1) · [A1 入口](#a1-checks) · [自检与限制](tasks.md#a-checks) · [B1 实跑与复用](#b1) · [正式问题](#问题与整改) · [注释覆盖](#b1-comments) |

<a id="b3"></a>
### B3 · 独立复核 A3 / r4

- **现场**　注释前从仓库根实跑 [A3 两项核对](#a3-checks)。[A3 交审原单](../../../../build/I02-D01-T02/A3/original/Docs/CodeReview.md)、39 份输入、正式与搬移版 exe、26 个库、10 个对象、439 份安装件和 191 项证据匹配。清单 SHA-256 为 `5020a1b6bd700e8ec97ce0f2ef3cae1269c9b77ecdcf7aef2eabc2263c8b29e6`。相对 B2 的实际差异为 [A3 所列四项产品输入](#a3)、本单与 tasks。B2 的 82 项证据保留。
- **独立重放**　Windows x64，VS 2022、MSVC 19.44、Release 静态 CRT，正式 ImGui，字号 16 px。用 [run.ps1](../../../../build/I02-D01-T02/B3/run.ps1) 与 [link.ps1](../../../../build/I02-D01-T02/B3/link.ps1) 链接 A3/q 库。B2 的 `boundary race held refresh pop state partial input decision edge` 仅替换输出目录校验。另测 `slots history report`，共 13 个有效驱动。使用独立项目和用户目录。初版 [commitcheck](../../../../build/I02-D01-T02/B3/commitcheck.log)误把悬停 ID 当成激活，[ImGui 在禁用时也记录悬停](../../../../ThirdParty/imgui/imgui.cpp#L5277)。改为检查按下、释放、意图和实际提交，结果见 history。
- **窗口**　[B3 驱动](../../../../build/I02-D01-T02/B3/live.py)从独立工作目录运行 r4 默认 OpenGL，1280 × 720、96 DPI。[实录](../../../../build/I02-D01-T02/B3/gl/actions.json)含 14 张截图，核对原始 RGB、模型两次修改、场景文件与最近记录，退出 0。另复用 A3 的两端 21 张回执及源输入，复看 [GL 加载后详情](../../../../build/I02-D01-T02/A3/r4-gl/loaded.png)、[VK 就绪](../../../../build/I02-D01-T02/A3/r4-vk/candidate.png)、[部分目录](../../../../build/I02-D01-T02/A3/r4-vk/partial.png)与[取消后的文档](../../../../build/I02-D01-T02/A3/r4-vk/document.png)。
- **交回核对**　签收文件与本轮 84 项证据见 [B3 清单](../../../../build/I02-D01-T02/B3/inputs.json)。收尾改动前，在仓库根执行 `python -X utf8 -B build/I02-D01-T02/B3/verify.py`。[脚本](../../../../build/I02-D01-T02/B3/verify.py)按清单检查工作区、注释差异、任务、链接与原始观测。A3 的原始脚本要求交审时的文件，留存原件供差异核对。

<a id="a3"></a>
### A3 · 复核候选与差异

- **接手**　先从仓库根实跑 [B2 核对](../../../../build/I02-D01-T02/B2/verify.py)。A2 产物、B2 的 9 份纯注释变化、[原单](../../../../build/I02-D01-T02/A3/before/Docs/CodeReview.md)与 82 项证据匹配。[B2 清单](../../../../build/I02-D01-T02/B2/inputs.json) SHA-256 为 `e721d1960f31925925d82aef7374a577ca9204a61a014ad25e9235d89cec9d21`。在 [A3 隔离副本](../../../../build/I02-D01-T02/A3/B2/)中重新运行原版五个驱动。两项退回都有反例，原注释和历史回执保留。
- **相对 B2**　未暂存中改了 [AssetPanel.cpp](../../../../Editor/Panels/AssetPanel.cpp#L388)、[PanelUi.cpp](../../../../Editor/Panels/PanelUi.cpp#L141)、[PanelUi.hpp](../../../../Editor/Panels/PanelUi.hpp#L22)、[随包指南](../../../../Runtime/Runtime.md#L72)和本单。未跟踪中仅在 [tasks](tasks.md#a3-checks) 追加 A 自检。沿用 [A2 清单](#a2)其余差异，包括 DirectoryView 两份源文件及提案、设计、三份增量和配置。构建指令、素材、文档状态机和主规格未变。
- **输入身份**　[清单](../../../../build/I02-D01-T02/A3/candidate.json)有 26 项产品、构建及随包输入，`productKey` 为 `4bf4c7c11e042683c5c6b4f49c50fb0eb9d330b8780874fa258721c10ff1e513`。[构建树](../../../../build/I02-D01-T02/A3/q/bin/Release/)与[搬移版](../../../../build/I02-D01-T02/A3/搬移%20安装/r4/bin/Release/) exe SHA-256 均为 `dc6a227c727fd068a91428426b1f7a33b8cc87ab226f24d2f83520809f45fbfa`。另列 26 个链接库、10 个 Runtime 对象、439 份安装文件和 191 项检查输入与证据。4096 个同内容容量夹具由脚本逐件核对。

<a id="a3-checks"></a>
### A3 · 复核入口、结果及限制

在 B 继续改注释前，从仓库根运行下列只读检查。第一条比对当前源码与候选，第二条核对历史和本轮观测。重放时另设独立项目、用户目录及输出路径，避免覆盖证据。

```powershell
python -X utf8 -B build/I02-D01-T02/A3/candidate.py
python -X utf8 -B build/I02-D01-T02/A3/audit.py
```

- **构建**　按[安装说明](../../../../Docs/Build.md#runtime-install)配置 [VS 2022 x64、MSVC 19.44、静态 CRT](../../../../build/I02-D01-T02/A3/configure.log)。首次构建在 Editor 编译期间遇到 [C1001](../../../../build/I02-D01-T02/A3/package.log#L1637)，日志指向 `optional<GraphUploadSource>`。保留日志，未归因。同树、同源码、同命令 `cmake --build build/I02-D01-T02/A3/q --config Release --target Physara --parallel 12 -- /nr:false` [重试通过](../../../../build/I02-D01-T02/A3/retry.log)，未放宽检查。[安装后搬移](../../../../build/I02-D01-T02/A3/install-r4.log)，指南与包内 Readme 一致。
- **定向检查**　[run.ps1](../../../../build/I02-D01-T02/A3/run.ps1) 接收 `-Names` 数组，[link.ps1](../../../../build/I02-D01-T02/A3/link.ps1) 从 q 树取 Release 库。[11 组回归](../../../../build/I02-D01-T02/A3/checks.log)传入 `boundary race held refresh pop partial controls state input decision rows`，其中前五份仅改 B2 驱动的工作目录校验。另测 [timing](../../../../build/I02-D01-T02/A3/timing.log) 和 [owner](../../../../build/I02-D01-T02/A3/owner.log)。后者初次把悬停提示当成预览，[点击未命中](../../../../build/I02-D01-T02/A3/trace.log)。限定真实预览子窗口后[重跑通过](../../../../build/I02-D01-T02/A3/owner-2.log)。相邻回归包括输入 10 组、确认换版 4 组、目录与卸载、草稿及窗口寿命。未变的长路径处理沿用 [B2 边界证据](../../../../build/I02-D01-T02/B2/edge.log)。
- **静态核对**　Git 暂存与未暂存差异检查通过。OpenSpec 单项严格校验无问题，全量 58/58 通过。任务保持 19/23，B 复核及签收、A 收尾仍未勾选。
- **实际窗口**　[驱动](../../../../build/I02-D01-T02/A3/window.py)从无关目录运行 r4，1280 × 720、96 DPI。[默认 GL](../../../../build/I02-D01-T02/A3/r4-gl/actions.json) 与[显式 VK](../../../../build/I02-D01-T02/A3/r4-vk/actions.json) 均只改隔离模型副本，在正式窗口打开详情、准备重新实例化并保留旧版。两次退出 0，[核对](../../../../build/I02-D01-T02/A3/audit.log) 21 张原始截图、场景、模型与最近记录。就绪、取消前后受光区域像素一致。
- **限制**　按下前后精确的 GPU 回执到达帧由 CPU 驱动控制，实际设备只检查自然就绪与可见结果。窗口数量按 ImGui 对象统计，未测进程内存或性能。未重跑 A1 的设备退休序列、Debug、其他设备及原生大小写敏感目录。先前观察的 Hierarchy 独立树仍在本项范围外。未签收。

### B2 · 交回时的记录

| 项目 | 记录 |
|---|---|
| 状态、轮次与下一责任人 | 2026-12-30 · **B2 复核未通过，退回 A 整改**。通过 [CR-001](#cr-001)、[CR-002](#cr-002)、[CR-005](#cr-005)。[CR-004](#cr-004) 就绪时可能误确认重新实例化，P1。[CR-003](#cr-003) 反复展开同一详情仍累积窗口，P2。请维护者调度 A 沿原编号整改、自检并交回，双项未签收 |
| 完整任务编号、change 与审查边界 | [I02-D01-T02](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t02) · [browse-project-assets-and-open-scenes](proposal.md) · [设计](design.md) · [三份增量](specs/) · [任务与验收](tasks.md#a-checks)。[T01 已归档](../2026-12-29-select-and-switch-project-roots/tasks.md#archive-result)。本次覆盖目录、浏览、场景打开和防误操作 |
| A / B 会话及候选版本 | 原 A 会话，候选 [A2 / r3](../../../../build/I02-D01-T02/A2/candidate.json)，开发建议 M，实际配置待确认。基准 `v2.0@8fbbb5ea3f0264301faf1f8c965a5091e3ded8f9`，暂存 0、未暂存 30、未跟踪 9。对照 [B1 交回的 34 份原件](../../../../build/I02-D01-T02/A2/before/) 与 [A2 的 39 份原件](../../../../build/I02-D01-T02/A2/original/) |
| A 建议的审查档位 | 复核建议沿用 [X · GPT-6.3 Astra · max](../../../../Docs/Iteration/AgentModels.md#review-tier)。两条误开可能绕过取消，需联合核对输入归属、文档替换、保存后继续和最近记录。固定窗口身份后还须排除过期释放，核对部分目录中原候选退出及共享版本 |
| B 实际审查配置 | B1、B2 为同一独立 Codex 会话。B2 实际档位、具体模型及推理级别待确认。X 为 A 的建议 |
| 检查入口、覆盖与限制 | [B2 复核与限制](#b2) · [B2 注释与结论](#b2-result) · [A2 差异](#a2) · [A2 实跑及限制](#a2-checks) · [A1 范围](#a1) · [A1 入口](#a1-checks) · [自检与限制](tasks.md#a-checks) · [B1 实跑与复用](#b1) · [正式问题](#问题与整改) · [注释覆盖](#b1-comments) |

<a id="b2"></a>
### B2 · 独立复核 A2 / r3

- **输入**　注释前在仓库根实跑[两项 A2 核对](#a2-checks)。分支、HEAD、暂存 0、未暂存 30、未跟踪 9 及 39 份原件匹配。A2 清单 SHA-256 为 `63a2043628fa6b4f1289d672dd6e6c4dc3ff9f9a642e8b9063b447b2ca233bfb`。核实下列 26 项产品输入、两处 exe、库、Runtime 对象、安装文件和 421 项证据。对照 B1 原件及 HEAD 检查 13 份产品差异，另核三处交接、迭代与任务记录。[A2 交审原单](../../../../build/I02-D01-T02/A2/original/Docs/CodeReview.md)保留原行号。
- **B 实跑**　Windows x64、VS 2022、MSVC 19.44，静态 CRT Release。[run.ps1](../../../../build/I02-D01-T02/B2/run.ps1) 通过 [link.ps1](../../../../build/I02-D01-T02/B2/link.ps1) 从 A2/q 取同版库，分别编译运行 `input decision state partial target held pop edge race boundary refresh`。隔离项目及 LOCALAPPDATA，使用正式 ImGui、面板与会话组件，字号 16 px。受控输入、失焦和 GPU 就绪时点。11 个驱动退出 0，其中观测型驱动仍记录到下列反例。
- **窗口**　用[独立目录的驱动](../../../../build/I02-D01-T02/B2/live.py)交叉重放搬移版 r3，1280 × 720、96 DPI。[显式 Vulkan](../../../../build/I02-D01-T02/B2/cancel/actions.json) 验取消，[默认 OpenGL](../../../../build/I02-D01-T02/B2/focus/actions.json) 验拖出。两次均退出 0。核对 11 张截图的像素、设置中的最近场景、项目副本和程序身份。复用 A2 已核验的 48 张回执与源输入，复看 [Vulkan 漏列](../../../../build/I02-D01-T02/A2/candidate/partial.png)、[取消后画面](../../../../build/I02-D01-T02/A2/candidate/cancelled.png)、[GL 路径末尾](../../../../build/I02-D01-T02/A2/final-long/right-bottom.png)。
- **范围与限制**　旧版材料只用于对照。对未变路径保留 A2 的输入矩阵、过期释放、过滤恢复、文档回归及 A1 的设备退休证据。B2 未在原生 GPU 上控制完成帧，未重跑退休时序、Debug、其他设备和原生大小写敏感目录。弹窗只计 ImGui 对象，未测进程内存和性能。复制按进程内剪贴板回调核对。
- **复核现场**　从仓库根运行 `python -X utf8 -B build/I02-D01-T02/B2/verify.py` 可只读核对[B2 输入及 82 项证据](../../../../build/I02-D01-T02/B2/inputs.json)。[脚本](../../../../build/I02-D01-T02/B2/verify.py)按本轮失败观测核对现场，返回成功仅说明证据匹配。A 下轮在新目录以新候选重放，保留 A2、B2 原件并按各项预期判定。

<a id="a2"></a>
### A2 · 相对 B1 的差异

- 从仓库根先运行 [B1 的 verify.py](../../../../build/I02-D01-T02/B1/verify.py)，核对 A1、B1 注释、任务与现场。按 [B1 输入](../../../../build/I02-D01-T02/B1/inputs.json) 留存[原问题单](../../../../build/I02-D01-T02/A2/before/Docs/CodeReview.md)和源码。再用 A1 的 Release 库在独立目录重现五项。原代码行号参照该副本。B1 的 19 份注释改动和 53 项证据保留，B 的原结论见下文。
- **候选**　[清单](../../../../build/I02-D01-T02/A2/candidate.json)的 `products` 共 26 项，键 `bb8d08afcde12f598aa94e3521c66fe2b257efbee0b582ed8ce0b95f37ace8e6`。[正式构建](../../../../build/I02-D01-T02/A2/q/bin/Release/)与[搬移安装](../../../../build/I02-D01-T02/A2/搬移%20安装/r3/bin/Release/)的 exe SHA-256 均为 `440b9d19c3e00ba568353798c268d97af09bb9fb77601a8702c3810a8e2e4c36`。另核对 26 个链接库、10 个 Runtime 对象、439 份安装文件及 421 项本机检查输入与证据。
- **未暂存**　沿用 [A1 清单](#a1)，新增 [PanelUi 头](../../../../Editor/Panels/PanelUi.hpp)和[实现](../../../../Editor/Panels/PanelUi.cpp)、[WorkspaceFeedback](../../../../Editor/Panels/WorkspaceFeedback.cpp)、[SceneDocumentTypes](../../../../Editor/Session/SceneDocumentTypes.hpp) 与 [SceneDocuments](../../../../Editor/Session/SceneDocuments.cpp)。另改 AssetPanel、AssetBrowser 两对头和实现、Workspace.hpp、[运行指南](../../../../Runtime/Runtime.md#import)、本单和迭代入口。PanelUi 的其他调用者仍走默认预览。文档状态按值交给工作区及 Runtime，长路径只作展示。
- **未跟踪**　仍为 DirectoryView 头和实现、本 change 七份工件。A2 只改前两份和 tasks。相对 B1 的 `deltaProducts` 有 12 份 C++ 文件与随包指南。无新增构建目标。T02 计划状态仍为已交审。

<a id="a2-checks"></a>
### A2 · 复核入口、结果及限制

在 B 再改注释前，从仓库根分别执行下列只读检查。首条按候选清单比对工作区和产物，次条核对原始观测、七次运行的 48 张截图、输入与最近记录。A1 和 B1 的旧脚本要求当时的原工作区。重放编译或窗口操作请另用独立目录，保留原清单、输出和夹具。

```powershell
python -X utf8 -B build/I02-D01-T02/A2/candidate.py
python -X utf8 -B build/I02-D01-T02/A2/audit.py
```

- **构建与重放**　[VS 2022 x64、MSVC 19.44](../../../../build/I02-D01-T02/A2/static.log)，按[安装参数](../../../../Docs/Build.md#runtime-install)用独立 `A2/q` 静态 CRT 树构建 [Release Physara](../../../../build/I02-D01-T02/A2/package.log)，[安装后搬移](../../../../build/I02-D01-T02/A2/install-r3.log)。[check.ps1](../../../../build/I02-D01-T02/A2/check.ps1) 通过 [link.ps1](../../../../build/I02-D01-T02/A2/link.ps1) 链接同树正式库，传入 `-Names` 数组逐项编译并运行同名 cpp。[十组回归](../../../../build/I02-D01-T02/A2/checks.log)和[复制回归](../../../../build/I02-D01-T02/A2/clip.log)均退出 0。含 [rows](../../../../build/I02-D01-T02/A2/rows.log) 99 项、[docs](../../../../build/I02-D01-T02/A2/docs.log) 198 项及 [guard](../../../../build/I02-D01-T02/A2/guard.log) 两种宽度 32 组。只读写入拒绝限[隔离副本](../../../../build/I02-D01-T02/A2/acl.log)。
- **证据区分**　首轮 `A2/p` 为开发用动态 CRT，与旧驱动的静态参数[不匹配](../../../../build/I02-D01-T02/A2/mismatch.log)。改为同配置链接后完成[开发检查](../../../../build/I02-D01-T02/A2/devEvidence/)。曾校正驱动的点击坐标、确认按钮导航和 Esc 预期，复制检查改走正式工作区入口。最终结论使用 q 树的全组重跑。[窗口驱动](../../../../build/I02-D01-T02/A2/live.py)使用隔离项目和用户目录，从无关目录运行 1280 × 720、96 DPI 的正式程序。最初三次的短等待只核对操作。[复跑](../../../../build/I02-D01-T02/A2/audit.log)延长等待后确认受光并滚动长路径详情。操作顺序和程序身份见各目录 actions.json。
- **限制**　CPU 检查用正式 ImGui 与会话，控制输入、失焦及 GPU 就绪回执。复制通过进程内剪贴板回调读回。实际 Vulkan 窗口另核对就绪和取消。未重新测 A1 的 GPU 退休时序、Debug、其它设备或原生大小写敏感目录。无性能结论。Git 暂存与工作区差异检查通过。OpenSpec 单项严格校验通过，全量 58/58 通过。主规格未同步，未签收。

### B1 · 交回时的记录

| 项目 | 记录 |
|---|---|
| 状态、轮次与下一责任人 | 2026-12-29 · **B1 首审未通过**。CR-001 至 CR-005 待整改，P1 三项、P2 两项。待维护者调度 A 整改并自检，尚未复核或签收 |
| 完整任务编号、change 与审查边界 | [I02-D01-T02](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t02) · [browse-project-assets-and-open-scenes](proposal.md) · [设计](design.md) · [三份增量](specs/) · [任务与验收](tasks.md#a-checks)。[T01 已归档](../2026-12-29-select-and-switch-project-roots/tasks.md#archive-result)。本次覆盖目录、浏览、场景打开和防误操作 |
| A / B 会话及候选版本 | A 开发会话，候选 A1，最终实跑版本 r2。开发建议 M，实际配置待确认。B1 独立首审同一候选，基准 `v2.0@8fbbb5ea3f0264301faf1f8c965a5091e3ded8f9`，暂存 0、未暂存 25、未跟踪 9。见[A1 清单](../../../../build/I02-D01-T02/candidate.json)与[B1 核对](#b1) |
| A 建议的审查档位 | [X · GPT-6.3 Astra · max](../../../../Docs/Iteration/AgentModels.md#review-tier)。同一目录同时影响打开、原根保存、模型实例化和候选采用，需组合重放换根、部分刷新、失效手势与在途资源。仅检查界面可见性不能排除误写和旧内容回流 |
| B 实际审查配置 | B1 独立 Codex 会话。首审实际档位、具体模型与推理级别均待确认。复核尚未进行 |
| 检查入口、覆盖与限制 | [A1 范围](#a1) · [A1 入口](#a1-checks) · [自检与限制](tasks.md#a-checks) · [B1 实跑与复用](#b1) · [正式问题](#问题与整改) · [注释覆盖](#b1-comments) |

<a id="a1"></a>
### A1 · 输入与直接消费者

- **版本**　以 [candidate.json](../../../../build/I02-D01-T02/candidate.json) 的 `files` 对照 [34 份原件](../../../../build/I02-D01-T02/original/)，含本单和未跟踪输入。产品、构建、随包文件 21 项，`productKey` 为 `57e259d85e0600f3f78fd4e318213427ab89ea63c3061682fa43aa6d585d1280`。算法见 [candidate.py](../../../../build/I02-D01-T02/candidate.py)。程序 [开发版](../../../../build/I02-D01-T02/p/bin/Release/) 与 [搬移版](../../../../build/I02-D01-T02/搬移%20安装/r2/bin/Release/) 的 exe SHA-256 均为 `baec01388ebe2898303ada285f01c41f48c18d46a5ce7a57c41047de3c1d95ac`。清单另列 26 项链接库、10 个 Runtime 对象、439 份安装文件和 323 项检查输入与证据。两端短采样是功能检查。
- **未暂存**　Core 的 ResourceIO、Asset 的 AssetManager、Editor 的 AssetBrowser、AssetPanel、DocumentPanel、Workspace、AssetThumbnails 各一对头与实现，另有 Editor/CMakeLists.txt、ProjectMenu.cpp、WorkspaceLayout.cpp、EditorSession.cpp、Runtime/Runtime.md。其余为 Assets/README.md、Docs 下的 Architecture/Scene.md、Build.md、Iteration.md、Iteration/Active/I02-ProjectAssets.md 与本单。
- **未跟踪**　[DirectoryView.hpp](../../../../Editor/Panels/DirectoryView.hpp)、[DirectoryView.cpp](../../../../Editor/Panels/DirectoryView.cpp) 及本 change 的配置、提案、设计、三份增量、tasks。无新增产品素材、其它工作包或测试目标。
- **目录**　从 [受控枚举](../../../../Engine/Core/ResourceIO.cpp#L534) 到 [同轮发布](../../../../Engine/Asset/AssetManager.cpp#L207) 与 [浏览索引](../../../../Editor/Session/AssetBrowser.cpp)。重点区分查询未命中、单侧截断、目录树容量和完整缺失。[SceneImport](../../../../Editor/Session/SceneImport.cpp#L65) 在普通浏览器推进之前核对来源，不能用筛选结果或场景侧错误替代。
- **交互**　核查 [详情和候选](../../../../Editor/Panels/AssetPanel.cpp)、[定位](../../../../Editor/Panels/WorkspaceFeedback.cpp#L565)、[会话交接](../../../../Editor/Session/EditorSession.cpp#L1713) 与 [缩略图](../../../../Editor/ImGui/AssetThumbnails.cpp#L250)。换过滤或目录后在原坐标释放，比较真实登记与候选号。另查窄区滚出、末行、切根同名及旧作业完成。
- **文档**　对照 [File 与 Ctrl+O](../../../../Editor/Panels/Workspace.cpp#L1125)、[原文目标](../../../../Editor/Panels/DocumentPanel.cpp#L61)、[最近场景](../../../../Editor/Panels/ProjectMenu.cpp) 与 [保存后继续](../../../../Editor/Session/SceneDocuments.cpp#L492)。核对文件槽占用、双击与 Enter、子弹层 Esc、确认换版、已保存但不能继续、依赖失败及当前路径。实际发布、历史和磁盘结果分别判断。

<a id="a1-checks"></a>
### A1 · 检查入口与限制

仅检查本机 [build/I02-D01-T02](../../../../build/I02-D01-T02/) 下清单列举的输入。建议 B 在写注释前从仓库根运行 `python -X utf8 -B build/I02-D01-T02/candidate.py` 和 `python -X utf8 -B build/I02-D01-T02/audit.py`，前者比对 A1 基准，后者独立读取程序、报告、原输入、最近记录与窗口像素。后续按实际差异判断能否复用，不要覆盖原清单。需要重放时另用隔离目录，脚本有同名输出和可写夹具，命令、配置及复用条件见[自检记录](tasks.md#a-checks)。

| 风险 | 入口与 A 实测 |
|---|---|
| 越界、截断及目录换代 | [scan.cpp](../../../../build/I02-D01-T02/scan.cpp) · [日志](../../../../build/I02-D01-T02/scan.log) · [目录权限](../../../../build/I02-D01-T02/acl.log)。96 项断言通过。真实拒绝列举、只读、联接、别名、目录换向。大小写敏感属性设置被系统拒绝，独立拼写仅验证受控规则 |
| 文件操作与输入资格 | [docs.cpp](../../../../build/I02-D01-T02/docs.cpp) · [文档回执](../../../../build/I02-D01-T02/docs.log) · [rows.cpp](../../../../build/I02-D01-T02/rows.cpp) · [交互结果](../../../../build/I02-D01-T02/rows.log) · [菜单](../../../../build/I02-D01-T02/guard.log)。分别复核长路径、取消和写入，局部控制查询、尺寸、按键与完成时序。模型候选的模拟回执只用于 CPU 处置检查 |
| 实际操作与可见结果 | [finalgl](../../../../build/I02-D01-T02/finalgl/) 和 [finalvk](../../../../build/I02-D01-T02/finalvk/) 的 actions.json、同名截图及用户目录，另见 [Esc 复验](../../../../build/I02-D01-T02/fix/) 和 [操作驱动](../../../../build/I02-D01-T02/journey.py)。r2 有 27 张窗口回执。r1 另有 68 张，修正前后分开记录。原窗口均退出 0 |
| 在途资源和提交 | [临时驱动](../../../../build/I02-D01-T02/thumb.py) · [OpenGL](../../../../build/I02-D01-T02/final-retire-opengl/replay.log) · [Vulkan](../../../../build/I02-D01-T02/final-retire-vulkan/replay.log)。受控切根与短时无目标，真实提交和读回。另核对[正式报告](../../../../build/I02-D01-T02/opengl.json)、[VK 报告](../../../../build/I02-D01-T02/vulkan.json)和[回执汇总](../../../../build/I02-D01-T02/audit.log) |

<a id="b1"></a>
### B1 · 首审输入、独立检查与限制

**结论**　A1 / r2 可复现两条误开路径，失焦时还会持续积累窗口对象。部分目录下取消候选及长路径失败定位也有缺口。下列五项交 A，保留 B 的注释、原编号和回执。仅完成 [5.1、5.2](tasks.md#L67)。

- **身份**　写注释前从仓库根实跑上列 `candidate.py` 与 `audit.py`。分支、HEAD、三类差异、34 份原件、21 项产品输入、两处 exe、26 库、10 对象、439 份安装文件和 323 项证据全部匹配。A1 清单 SHA-256 为 `8ec327c599a36e6d6bd5fe8f95433147ce6408a3afc34b35fdf03d6484dff9c2`。注释后的产品键为 `b53eb2a45103a0644f1fb29f1e4b960a63047d9390d0874d3bbbee8721527152`。本轮程序均对应注释前 A1，未覆盖原清单。
- **B 实跑**　在 [B1](../../../../build/I02-D01-T02/B1/) 内隔离项目、工作目录和 `LOCALAPPDATA`。使用 [VS 2022 x64、MSVC 19.44](../../../../build/I02-D01-T02/configure.log) 和 A1 Release 静态库。用 [link.ps1](../../../../build/I02-D01-T02/B1/link.ps1) 分别编译 `input`、`decision`、`state`、`partial`、`target`，在 B1 中运行同名 exe。正式 ImGui 与面板用 1600 × 1000、16 px、受控输入。另从无关目录运行 r2 搬移版，1280 × 720、96 DPI，默认 OpenGL 和显式 Vulkan 各复现一项，均正常退出。下文链接对应原始操作、截图、磁盘和状态。
- **对照**　[input](../../../../build/I02-D01-T02/B1/input.cpp) 的 [10 组输入](../../../../build/I02-D01-T02/B1/input.log) 中 4–7 失败，退出 1。0–3、8、9 的正常单击再 Enter、鼠标取消、搜索框 Enter、Esc、方向键移焦及仅悬停均符合预期。[decision](../../../../build/I02-D01-T02/B1/decision.cpp) 在未保存确认中按住 Discard，改文档版本或改为窗口关闭后在旧位置及新位置释放，[未交出过期决定](../../../../build/I02-D01-T02/B1/decision.log)，稳定目标仅交出一次。state、partial、target 输出状态对照，退出 0 只表示观测完成。
- **匹配复用**　核对 A 的 scan、rows、docs、guard 和窗口原始回执。覆盖单侧超限与等待实例化、别名、过滤后卸载、末行、保存期间再编辑、文档失败及跨项目同名。复看 [GL 过滤](../../../../build/I02-D01-T02/finalgl/protect.png)、[VK 小窗](../../../../build/I02-D01-T02/finalvk/small.png)和[切根画面](../../../../build/I02-D01-T02/finalvk/switched.png)。核对 95 张登记截图的像素身份，r2 占 27 张。r1 的旧 Esc 行为不作通过依据。按 A1 正式报告及受控读回日志核对 RTX 4080 Laptop 的 GL 202/203、VK 227/228 和预览复制 199/205、231/237，未独立重跑设备退休时序。
- **限制**　B 的窗口复现以文档、层级、操作号和最近记录判定，截图中的等待画面不作为最终受光证明。未重建 Debug、切换设备或验证原生大小写敏感目录。候选就绪通知及失焦批次由局部驱动控制。未据此推断 GPU 实际分配量或帧率。可从仓库根用 `python -X utf8 -B build/I02-D01-T02/B1/verify.py` 对照[首审输入](../../../../build/I02-D01-T02/B1/inputs.json)，[脚本](../../../../build/I02-D01-T02/B1/verify.py)核对原始观测，不判定整改通过。整改重测另用新目录和新版本。

<a id="问题与整改"></a>
## 审查发现与整改

标题保留各项退回时的风险级别。首审位置见 [B1 原单](../../../../build/I02-D01-T02/A2/before/Docs/CodeReview.md#问题与整改)，B2 反例位置见 [B2 原单](../../../../build/I02-D01-T02/A3/before/Docs/CodeReview.md#问题与整改)。各轮按原编号续记，最终处置见 [B3 签收](#b3-result)。

<a id="cr-001"></a>
### CR-001 [P1] 用 Enter 确认 Cancel 会打开弹窗下方的场景

- **位置与依据**　[选择器关闭并清空动作](../../../../Editor/Panels/DocumentPanel.cpp#L215)后，ImGui [恢复原焦点](../../../../ThirdParty/imgui/imgui.cpp#L13386)。[工作区](../../../../Editor/Panels/Workspace.cpp#L2306)此时已看不到模态或文件意图，[条目](../../../../Editor/Panels/DirectoryView.cpp#L631)又直接读同一 Enter。[会话的弹窗占用判断](../../../../Editor/Session/EditorSession.cpp#L1148)晚于该条目处理。违反[取消保持原上下文](specs/editor-session-input/spec.md#L7)和[关闭输入不得穿透](specs/editor-session-input/spec.md#L28)。
- **触发与影响**　干净空文档，在 Assets 搜索并单击参考场景，Ctrl+O，按 End 使 [Cancel 获得焦点](../../../../build/I02-D01-T02/B1/live-1798558041998588600/cancel.png)，再按 Enter。选择器内未选场景，底层却发出 Open，替换了文档。[GL 实跑](../../../../build/I02-D01-T02/B1/live-1798558041998588600/actions.json)显示 [Open #1 complete](../../../../build/I02-D01-T02/B1/live-1798558041998588600/status.png)，最近场景从[空](../../../../build/I02-D01-T02/B1/live-1798558041998588600/before.json)变成[参考场景](../../../../build/I02-D01-T02/B1/live-1798558041998588600/result.json)。[受控输入 4](../../../../build/I02-D01-T02/B1/input.log#L44)同样失败。
- **修正预期与复验**　保留弹层对本批按键的消费事实，恢复焦点不能授权底层再次响应。用 [GL 驱动](../../../../build/I02-D01-T02/B1/live.py)重放，同测小键盘 Enter、Esc、鼠标取消及有修改文档。取消后文件操作数为零，原文档、历史、选择和最近记录不变。下一次独立确认只打开一次。
- **A2 整改与复验**　[整改前输入 4](../../../../build/I02-D01-T02/A2/pre-input.log)在 Cancel 后确实交出 Open。[条目](../../../../Editor/Panels/DirectoryView.cpp#L642)按 NewFrame 分配的激活 ID 和实际命中核对 Enter。焦点恢复不会改投该键。[输入 1–4](../../../../build/I02-D01-T02/A2/input.log)、[补充 20–27](../../../../build/I02-D01-T02/A2/matrix.log)覆盖主键盘与小键盘 Enter、长按、鼠标、Esc、干净与脏文档，未产生文件操作，历史和最近记录保留。[确认换版](../../../../build/I02-D01-T02/A2/decision.log)三次过期释放均未提交，稳定一次提交。默认 GL [Cancel 取得焦点](../../../../build/I02-D01-T02/A2/final-cancel/cancel.png)后仍为[空文档且原行选中](../../../../build/I02-D01-T02/A2/final-cancel/status.png)，[最近记录为空](../../../../build/I02-D01-T02/A2/final-cancel/result.json)。重新操作才有 [Open #1](../../../../build/I02-D01-T02/A2/final-cancel/confirmed.png) 和[参考场景受光](../../../../build/I02-D01-T02/A2/final-cancel/reopened.png)。
- **B2 通过**　[原输入 4](../../../../build/I02-D01-T02/B2/input.log#L44) 无 Open，[换版与关闭](../../../../build/I02-D01-T02/B2/decision.log)三次旧释放均未交出文件或关闭意图，稳定目标只交出一次。Vulkan 中 [Cancel 获焦](../../../../build/I02-D01-T02/B2/cancel/cancel.png)后按 Enter，[文档仍为空且保留原选择](../../../../build/I02-D01-T02/B2/cancel/status.png)，[最近场景为空](../../../../build/I02-D01-T02/B2/cancel/result.json)。再次单独操作才出现 [Open #1 和受光场景](../../../../build/I02-D01-T02/B2/cancel/confirmed.png)。
- **B3 保持通过**　[输入 1–4](../../../../build/I02-D01-T02/B3/input.log#L44)均未启动打开或写入最近场景。[确认换版](../../../../build/I02-D01-T02/B3/decision.log)三次过期释放均无文件或关闭意图，稳定目标仅一次。保留 B2 的 Vulkan 窗口证据。
- [x] A 已整改并自检
- [x] B 已复核通过

<a id="cr-002"></a>
### CR-002 [P1] 取消第二行的按下后，Enter 打开未选中的第二个场景

- **位置与依据**　[Selectable](../../../../Editor/Panels/DirectoryView.cpp#L620)在[鼠标按下时取得焦点](../../../../ThirdParty/imgui/imgui_widgets.cpp#L636)，松开未命中时没有完成选择。后续 [Enter 分支](../../../../Editor/Panels/DirectoryView.cpp#L631)仍以隐藏的导航 ID 生成打开目标。与[明确聚焦及单击选择](specs/editor-session-input/spec.md#L9)、[取消后失效](specs/editor-session-input/spec.md#L28)不符。此例没有弹层关闭或焦点归还。
- **触发与影响**　Ctrl+O，单击 Alpha，在 Beta 按住鼠标，拖至列表空白处松开。[选中时](../../../../build/I02-D01-T02/B1/focus-1798558355618878300/selected.png)和[拖出后](../../../../build/I02-D01-T02/B1/focus-1798558355618878300/aborted.png)的选择器截图逐字节相同，高亮和路径均为 Alpha。按一次 Enter，实际为 [Beta、24 lux、Open #1](../../../../build/I02-D01-T02/B1/focus-1798558355618878300/status.png)，[最近记录](../../../../build/I02-D01-T02/B1/focus-1798558355618878300/result.json)也只有 Beta。[Assets 输入 5–7](../../../../build/I02-D01-T02/B1/input.log#L51)分别在空白处、原行释放及按 Esc 后复现，第二行无可见导航焦点。
- **修正预期与复验**　取消的按下不能成为后续 Enter 的目标。保持可核对的选中项或等待重新明确聚焦。按 [VK 操作](../../../../build/I02-D01-T02/B1/focus-1798558355618878300/actions.json)和[窗口驱动](../../../../build/I02-D01-T02/B1/live-focus.py)复验两处列表及网格，比较选中提示、实际路径和最近记录。对照输入 8、9，方向键明确移到 Beta 后只打开 Beta，单纯悬停 Beta 仍可确认 Alpha。
- **A2 整改与复验**　[原输入 5–7](../../../../build/I02-D01-T02/A2/pre-input.log)松开后隐藏焦点在第二行。[鼠标选择后的 Enter](../../../../Editor/Panels/DirectoryView.cpp#L643)要求已选中且仍聚焦，取消的按下不授予资格。可见键盘导航按当轮激活目标处理。[10 组输入](../../../../build/I02-D01-T02/A2/input.log)和[补充 0–19](../../../../build/I02-D01-T02/A2/matrix.log)覆盖 Assets、选择器、列表与网格。拖至空白或首项松开不打开，Esc 可取消选择器。方向键换项只打开第二项，仅悬停仍打开第一项。Vulkan [拖出前](../../../../build/I02-D01-T02/A2/final-focus/selected.png)与[松开后](../../../../build/I02-D01-T02/A2/final-focus/aborted.png)像素相同，按 Enter [仍在选择器](../../../../build/I02-D01-T02/A2/final-focus/after.png)。重新明确选择后只打开 [Alpha、96 lux、Open #1](../../../../build/I02-D01-T02/A2/final-focus/confirmed.png)，[最近记录](../../../../build/I02-D01-T02/A2/final-focus/opened.json)无 Beta。
- **B2 通过**　[输入 5–7](../../../../build/I02-D01-T02/B2/input.log#L53) 均无文件操作。8、9 分别只打开第二项、第一项。GL 选择器中 [Alpha 已选](../../../../build/I02-D01-T02/B2/focus/selected.png)与 [Beta 按下拖出后](../../../../build/I02-D01-T02/B2/focus/aborted.png)像素一致。按 Enter [仍在选择器](../../../../build/I02-D01-T02/B2/focus/after.png)，[未写最近场景](../../../../build/I02-D01-T02/B2/focus/result.json)。重新明确选择后才有 [Alpha、96 lux、Open #1](../../../../build/I02-D01-T02/B2/focus/confirmed.png)，[记录只有 Alpha](../../../../build/I02-D01-T02/B2/focus/opened.json)。
- **B3 保持通过**　[输入 5–9](../../../../build/I02-D01-T02/B3/input.log#L53)中三次取消均未打开。方向键移焦只打开第二项，单纯悬停只打开首项。保留 B2 的 GL 选择器及磁盘记录。
- [x] A 已整改并自检
- [x] B 已复核通过

<a id="cr-003"></a>
### CR-003 [P2] 资产详情窗口随交互代累积，剩余触发为刷新或失焦恢复后重新展开

- **位置与依据**　[可渲染判定](../../../../Platform/Input.hpp#L50)允许未最小化的失焦窗口继续布局。[会话清理](../../../../Editor/Session/EditorSession.cpp#L1131)和[目录绘制](../../../../Editor/Panels/DirectoryView.cpp#L736)持续推进交互代。[详情](../../../../Editor/Panels/AssetPanel.cpp#L127)把该代放在 [Registered](../../../../Editor/Panels/AssetPanel.cpp#L232) 的 [Preview 子窗口](../../../../Editor/Panels/PanelUi.cpp#L160)外层，导致[窗口名](../../../../ThirdParty/imgui/imgui.cpp#L6972)逐帧不同。[文档代](../../../../Editor/Panels/AssetPanel.cpp#L116)也覆盖多个子窗口。按[临时视图设计](design.md#views)和[资源寿命检查](../../../../.agents/skills/physara-verification/SKILL.md#L33)，失效的手势不应持续增加会话持有的窗口。
- **触发与影响**　打开 Assets，选中一个模型，保持详情可见并切到其他窗口。[受控布局](../../../../build/I02-D01-T02/B1/state.cpp)按上述失焦条件推进。[计数](../../../../build/I02-D01-T02/B1/state.log#L3)显示聚焦 240 帧期间 Assets 子窗口保持 5 个，失焦 120、360 帧后分别为 125、365 个，始终只有 5 个活动。恢复后将 ImGui 时间推进至超过 60 秒的[缓冲整理](../../../../ThirdParty/imgui/imgui.cpp#L4924)阈值，仍有 365 个，另换 20 份文档后增至 465 个。会话持续保留无用窗口并逐帧遍历，不能靠缩略图缓存上限控制。
- **修正预期与复验**　让可复用容器具有稳定且有界的身份，交互失效仍须隔离原控件和旧释放。重复失焦、恢复、筛选、刷新、换文档和切根，观察活动与保留子窗口数应在预热后稳定。核对重新聚焦、滚动、草稿归属及过期卸载均无回归。
- **A2 整改与复验**　[原计数](../../../../build/I02-D01-T02/A2/pre-state.log)能复现 5 → 365 → 465。[固定详情容器](../../../../Editor/Panels/AssetPanel.cpp#L100)与[只读预览](../../../../Editor/Panels/PanelUi.cpp#L160)按父窗口内的用途复用，文档、手势代和来源仍约束控件。[复跑](../../../../build/I02-D01-T02/A2/state.log)失焦 360 帧、恢复、整理、20 次换文档、8 轮过滤刷新、6 次切根，36 处计数均保留 5 个 Assets 子窗口，隐藏详情时活动 4 个。预览改用数字 ID，计数包含全部后代。[控件检查](../../../../build/I02-D01-T02/A2/controls.log)中 5 种旧释放均未卸载，新点击仅一次，旧源 scene 草稿未写入新文档。[展开与滚动](../../../../build/I02-D01-T02/A2/candidate/affected.png)仍可用。另有 26 个未活动的 [Hierarchy 树](../../../../Editor/Panels/Hierarchy.cpp#L482)随文档代保留，原版也有该现象。本轮未改此独立窗口，计数结论限 Assets。
- **B2 退回，剩余 P2**　首审 P1 的逐帧增长已消除。[独立重放](../../../../build/I02-D01-T02/B2/state.log)失焦 360 帧、整理和更换 20 份文档，Assets 子窗口始终 5 个。另查同一详情的展开态。[交互代](../../../../Editor/Panels/AssetPanel.cpp#L139)仍参与 [Registered](../../../../Editor/Panels/AssetPanel.cpp#L244) 的 [Details 弹层](../../../../Editor/Panels/PanelUi.cpp#L146)身份。ImGui [按 ID 命名弹窗](../../../../ThirdParty/imgui/imgui.cpp#L13437)，名称以 `##Popup_` 开头，未计入 Assets 前缀的子窗口。[逐帧整理](../../../../ThirdParty/imgui/imgui.cpp#L6067)只压缩缓冲。
- **反例与影响**　[工作区驱动](../../../../build/I02-D01-T02/B2/refresh.cpp)选中 Reference.gltf，反复点同一个 Registered 的 `...`，Esc 关闭。连续 4 次复用 1 个弹窗。项目、模型、文档不变，每次点 Refresh 并等待新快照后再展开，8 轮后[保留 9 个弹窗](../../../../build/I02-D01-T02/B2/refresh.log#L26)，总窗口 22 → 30，整理后 9 个均已压缩，弹层栈为空。另用[失焦恢复](../../../../build/I02-D01-T02/B2/pop.cpp)代替刷新，12 轮后[保留 13 个](../../../../build/I02-D01-T02/B2/pop.log#L23)。只有重新展开才增长，后续每帧仍遍历已关闭的窗口。
- **修正与复验**　沿用本项的容器复用与手势失效要求。让同一用途的展开窗口也能有界复用，仍隔离旧按钮释放和过期正文。按上述两组重放，分别观察闭合预览、实际展开的窗口、整理后保留量。反复刷新和中断后数量应稳定，新选择显示新正文，旧点击不得重放。保留[旧卸载与草稿检查](../../../../build/I02-D01-T02/A2/controls.log)。
- **A3 整改与复验**　[8 轮刷新](../../../../build/I02-D01-T02/A3/B2/refresh.log)和 [12 轮失焦](../../../../build/I02-D01-T02/A3/B2/pop.log)复现分别留存 9、13 个展开窗口。旧检查只数 Assets 子窗口，漏掉独立的 `##Popup_`。现在 [PanelUi](../../../../Editor/Panels/PanelUi.cpp#L141)按固定槽派生弹窗 ID，展开按钮仍受文档、来源和交互代约束。核对 ImGui 打开时保存的父 ID，换代先收起，重新展开从顶部读取当轮正文。没有分配固定槽的其它报告沿用原弹窗身份。
- **A3 回归**　[refresh](../../../../build/I02-D01-T02/A3/refresh.log)和 [pop](../../../../build/I02-D01-T02/A3/pop.log)使用原驱动。两组预热后各为 22 个窗口，整理后仍为 22 个，Registered 展开窗各 1 个，栈深 0。[换来源复验](../../../../build/I02-D01-T02/A3/owner.log)共展开 18 次，复用同一个对象，已加载贴图和未加载模型的明细可区分，刷新、切文档及旧释放未重开。[跨根及失焦](../../../../build/I02-D01-T02/A3/state.log)仍保留 5 个 Assets 子窗口，[旧卸载和草稿](../../../../build/I02-D01-T02/A3/controls.log)通过。GL [刷新后展开](../../../../build/I02-D01-T02/A3/r4-gl/again1.png)与[加载后展开](../../../../build/I02-D01-T02/A3/r4-gl/loaded.png)显示对应状态。
- **B3 通过**　[失焦 360 帧和 20 份文档](../../../../build/I02-D01-T02/B3/state.log)后资产子窗口维持 5 个。[刷新 8 轮](../../../../build/I02-D01-T02/B3/refresh.log)和[失焦恢复 12 轮](../../../../build/I02-D01-T02/B3/pop.log)后各保留 1 个 Registered 弹窗，总数均从预热到整理保持 22，关闭后栈深 0。[双槽检查](../../../../build/I02-D01-T02/B3/slots.cpp)交替展开登记与候选。长正文滚动后重开回顶，同一候选就绪保持展开，换快照收起。按住候选 2 的展开按钮后换至 3，旧释放未重开。[最终保留两个独立弹窗](../../../../build/I02-D01-T02/B3/slots.log)，未产生场景编辑。[默认入口](../../../../build/I02-D01-T02/B3/report.log)展开、长文更新、Esc、后续字段位置与裁剪需求均正常。
- [x] A 已整改并自检
- [x] B 已复核通过

<a id="cr-004"></a>
### CR-004 [P1] 保留当前版本的操作失效，就绪时可能误确认重新实例化

- **位置与依据**　[候选区](../../../../Editor/Panels/AssetPanel.cpp#L333)在来源不可见时提前返回，跳过 Keep current version。[接收条件](../../../../Editor/Panels/DirectoryView.cpp#L235)也对 Cancel 强制要求来源可见。[已采纳的取消合同](../../../specs/editor-asset-browser/spec.md#L49)与[本轮设计](design.md#L49)要求能按原候选号取消，采用与重新实例化另需核对可见来源。
- **触发与影响**　[驱动](../../../../build/I02-D01-T02/B1/partial.cpp)打开参考场景，改副本模型后刷新，准备重新实例化，用受控回执将候选 2 置为 Ready。在先枚举的目录中放入 4096 个 .bin 文件，刷新。模型仍在磁盘上，快照正确保留待定结论，但 Show source 也找不回条目。[结果](../../../../build/I02-D01-T02/B1/partial.log#L3)从 `confirm=1 cancel=1` 变为 `confirm=0 cancel=0`，候选继续占用计划。单独将原编号交给[会话取消入口](../../../../Editor/Session/AssetBrowser.cpp#L313)能产生一次未采用的退出通知，文档、固定模型和共享 CPU 版本保持原样。
- **修正预期与复验**　对仍在进行的候选保留明确标识来源并绑定原编号的取消入口。继续阻止隐藏来源的确认及重建。复验仅过滤、部分刷新和恢复全量，在可见与不可见时分别取消同一编号并拒绝旧编号，检查共享工作不受影响，[退出通知](../../../../Runtime/Main.cpp#L542)按实际借出情况至多一次。
- **A2 整改与复验**　[原回执](../../../../build/I02-D01-T02/A2/pre-partial.log)显示隐藏来源也挡住了退出。[候选区](../../../../Editor/Panels/AssetPanel.cpp#L397)继续显示来源、源 scene 和编号。[封存复查](../../../../Editor/Panels/DirectoryView.cpp#L234)及[实际处理](../../../../Editor/Session/AssetBrowser.cpp#L320)只让原文档的在途编号取消，确认和重建仍要求可定位。[四组实点](../../../../build/I02-D01-T02/A2/partial.log)覆盖可见、仅过滤、部分刷新、恢复全量。拒绝旧编号和错误文档，重复取消只交付一次已借出计划的未采用通知，文档版本、固定模型和共享 CPU 版本不变。另在 Vulkan 从 [#2 就绪](../../../../build/I02-D01-T02/A2/candidate/ready.png)到[筛选隐藏](../../../../build/I02-D01-T02/A2/candidate/filtered.png)和 [4096 文件导致漏列](../../../../build/I02-D01-T02/A2/candidate/partial.png)，[定位未果](../../../../build/I02-D01-T02/A2/candidate/reason.png)仍可[保留旧版](../../../../build/I02-D01-T02/A2/candidate/cancelled.png)。[原场景仍未修改](../../../../build/I02-D01-T02/A2/candidate/document.png)，受光区域像素一致。
- **B2 退回，剩余 P1**　首审 P2 的部分刷新路径通过。[4096 个文件后定位](../../../../build/I02-D01-T02/B2/partial.log#L5)得到 `visible=0 confirm=0 cancel=1 staleCancel=0`，候选 2 仅交回一次未采用通知，旧固定版本、文档与共享发布未变。复核同一取消入口时发现新的触发时点。来源可见且候选仍可取消时，[就绪回执](../../../../Editor/Session/AssetBrowser.cpp#L613)使[确认按钮](../../../../Editor/Panels/AssetPanel.cpp#L392)插入 [Keep current version](../../../../Editor/Panels/AssetPanel.cpp#L398) 前，抢占上一帧的取消位置。违反[异步反馈下命中位置须稳定](../../../specs/editor-session-input/spec.md#L319)和[采用须明确确认](../../../specs/editor-asset-browser/spec.md#L51)。
- **反例与影响**　[完整目录工作区驱动](../../../../build/I02-D01-T02/B2/boundary.cpp#L110)打开参考场景，在副本模型末尾追加空格，刷新并准备重新实例化。候选 2 处于 Preparing，计划以 24 个实体替换 14 个。1280 × 720，详情滚动量 365，指针停在 Keep 的 (614, 667)。[不变对照](../../../../build/I02-D01-T02/B2/boundary.log#L5)只取消一次。[按下后就绪](../../../../build/I02-D01-T02/B2/boundary.log#L15)时 Keep 移至 y=696，原地释放没有取消。[悬停后、按下帧前就绪](../../../../build/I02-D01-T02/B2/boundary.log#L24)时原位单击交出 Confirm，通过[当帧资格](../../../../Editor/Panels/DirectoryView.cpp#L244)、[磁盘复查](../../../../Editor/Session/AssetBrowser.cpp#L345)和[历史提交](../../../../Editor/Session/AssetBrowser.cpp#L573)，固定模型已换，文档变脏并新增撤销记录。未触发保存。[1600 × 1000](../../../../build/I02-D01-T02/B2/race.log)结果相同。[独立面板](../../../../build/I02-D01-T02/B2/held.log)无滚动也下移 29 px。仅控制[运行时回执](../../../../Runtime/Frame.cpp#L2999)到达时点，未向面板注入 Confirm。
- **修正与复验**　保持同一合格候选的 Keep 位置和命中范围，直到失效或用户改变布局。新出现的确认动作不能占用其原位置。重放上述三种时序，按修后实际按钮位置定位，原位点击应只取消一次，退出通知未采用，文档、固定模型与历史不变。另测明确点击确认只提交一次，以及过滤、漏列、恢复、过期编号和换文档。
- **A3 整改与复验**　[原时序](../../../../build/I02-D01-T02/A3/B2/boundary.log)复现按住时丢失取消，按下前就绪会直接采用新模型。此前只核对了候选号，未保护点击前一帧的取消位置。[处置区](../../../../Editor/Panels/AssetPanel.cpp#L388)在原来源可定位且候选仍可取消时，给准备或确认预留一行。等待与复查期间禁用确认。Keep 不随 GPU 就绪移动，来源不可见时继续只能找回或退出。
- **A3 回归**　[1280 × 720](../../../../build/I02-D01-T02/A3/boundary.log) 和 [1600 × 1000](../../../../build/I02-D01-T02/A3/race.log) 分别在 (614, 667)、(840, 946) 重放未就绪、按下后就绪、悬停后按下前就绪。三种时序各只交出一次取消和一次未采用通知，无文档、固定版本或历史变更。[无滚动](../../../../build/I02-D01-T02/A3/held.log)也无需移位重试。[补充时序](../../../../build/I02-D01-T02/A3/timing.log)核对四角命中、禁用时按下、长等待文本、复查中取消和换文档。两种尺寸明确点击确认各只采用一次，产生可撤销的修改。[部分目录与过期编号](../../../../build/I02-D01-T02/A3/partial.log)四组通过。正式 GL [就绪](../../../../build/I02-D01-T02/A3/r4-gl/ready.png)后取消，[原场景未修改](../../../../build/I02-D01-T02/A3/r4-gl/document.png)。VK [就绪详情](../../../../build/I02-D01-T02/A3/r4-vk/candidate.png)经[过滤](../../../../build/I02-D01-T02/A3/r4-vk/filtered.png)、[部分刷新](../../../../build/I02-D01-T02/A3/r4-vk/partial.png)后仍可取消，[文档和最近记录保留](../../../../build/I02-D01-T02/A3/r4-vk/document.png)。
- **B3 通过**　重放 [1280 × 720](../../../../build/I02-D01-T02/B3/boundary.log) 和 [1600 × 1000](../../../../build/I02-D01-T02/B3/race.log)。等待、按住后就绪、悬停后按下前就绪三种时序下，Keep 均保持在原点击位置。六次各只取消一次，均收到一次未采用通知，无确认、换绑、文档或历史变更。[无滚动](../../../../build/I02-D01-T02/B3/held.log)也无需重试。[4096 文件漏列](../../../../build/I02-D01-T02/B3/partial.log)后拒绝确认和过期取消，原编号可退出，共享发布未变。
- **B3 相邻回归**　[工作区到历史](../../../../build/I02-D01-T02/B3/history.cpp)实点确认。禁用时的旧按下、切换目录快照后的释放均未提交。三次独立的有效确认各提交一次，计划替换 14 个实体为 24 个，整场景 18 → 28。撤销、重做后分别逐项匹配前后快照与固定模型。[源变化对照](../../../../build/I02-D01-T02/B3/history.log)在就绪后再次改动模型，磁盘复查拒绝采用，只交回一次未采用通知。正式 GL 从[就绪](../../../../build/I02-D01-T02/B3/gl/restored.png)到[复查失败](../../../../build/I02-D01-T02/B3/gl/recheck.png)，受光区像素一致，[文档未修改](../../../../build/I02-D01-T02/B3/gl/document.png)，原文件及最近记录保留。
- [x] A 已整改并自检
- [x] B 已复核通过

<a id="cr-005"></a>
### CR-005 [P2] 长路径下的同名场景打开失败后无法辨别本次目标

- **位置与依据**　[操作目标](../../../../Editor/Session/SceneDocuments.cpp#L476)只存 [2048 字节](../../../../Engine/Core/Error.hpp#L15)的有界正文，[PathError](../../../../Editor/Session/SceneDocuments.cpp#L100)空间不足仅留叶名。[Scene status](../../../../Editor/Panels/WorkspaceFeedback.cpp#L551)在操作结束后只能从这两处说明失败目标。违反[打开失败须说明目标与原因](specs/scene-document-persistence/spec.md#L9)。
- **触发与影响**　[长路径对照](../../../../build/I02-D01-T02/B1/target.cpp)在共同的 12 级长目录下放置损坏的 `left/same.scene.json` 和 `right/same.scene.json`，相对路径分别为 2206、2207 字节。先保存后继续打开左侧，再从选择器打开右侧。[两次失败](../../../../build/I02-D01-T02/B1/target.log#L4)的目标前缀及错误文字完全相同，只有操作号不同，用户无法据此定位待修复文件。已保存文件及其路径、文档版本、可撤销历史和最近记录均正确保留。修复左侧后完整路径可成功打开。
- **修正预期与复验**　使失败详情能追溯本次真实相对路径，保留有界摘要与独立错误原因。复验直接打开、保存后继续及目录重排，对比两次失败的完整可查目标、当前路径和最近记录，确认不会误指另一同名文件或刚保存的文件。
- **A2 整改与复验**　[旧回执](../../../../build/I02-D01-T02/A2/pre-target.log)对两份损坏文件只剩相同前缀和原因。[受理前](../../../../Editor/Session/SceneDocuments.cpp#L479)为超限目标留存独立 UTF-8 原文，保存后未能启动的打开另列。[Scene status](../../../../Editor/Panels/WorkspaceFeedback.cpp#L553)先给父目录、叶名与错误，再显示可复制的完整路径。[复验](../../../../build/I02-D01-T02/A2/target.log)保存后继续并重排目录、直接打开、保存中再编辑及修复重开。两次失败保持同一成功保存、文档版本、撤销历史和最近记录。[三次复制](../../../../build/I02-D01-T02/A2/copy.log)回读 2206、2207、2207 字节均匹配。GL 的 [left](../../../../build/I02-D01-T02/A2/long/left-failure.png) 和 [right](../../../../build/I02-D01-T02/A2/long/right-failure.png) 在相同错误下可区分，滚动核对[完整目标入口](../../../../build/I02-D01-T02/A2/final-long/left-details.png)和[路径末尾](../../../../build/I02-D01-T02/A2/final-long/right-bottom.png)。
- **B2 通过**　[原反例](../../../../build/I02-D01-T02/B2/target.log)中两次失败原因相同，完整目标分别精确匹配 2206、2207 字节，保存路径、文档版本、撤销与最近场景保留，修复后可打开。[边界复核](../../../../build/I02-D01-T02/B2/edge.cpp)换用含 `###中文` 的同名路径并在保存后刷新重排。2048 字节未截断，2049 字节另存完整目标。直接打开失败及保存中再次编辑导致未启动的打开均能[原样复制 2049 字节](../../../../build/I02-D01-T02/B2/edge.log)，下次保存清理旧详情。
- **B3 保持通过**　[边界复跑](../../../../build/I02-D01-T02/B3/edge.log)区分含 `###中文` 的 2048 和 2049 字节路径，两次超限目标复制均匹配原文，修复后可打开。文档状态机与复制逻辑未变，保留 B2 的 2206、2207 字节对照。
- [x] A 已整改并自检
- [x] B 已复核通过

<a id="b1-comments"></a>
## B 的注释覆盖

| 文件或模块 | 职责与接口合同 | 流程、失败状态与剩余缺口 |
|---|---|---|
| Core 的 ResourceIO 与 Asset 的 AssetManager，头和实现 | 补充名称观察、文件与目录限额、分类缺席及双侧完整性 | 核对分类与实际根、同轮发布、取消、别名归并和 SceneImport 的缺失判定。保留句柄、提交及失败处理说明 |
| AssetBrowser、DirectoryView，头和实现 | 补充索引借用与失效、目录下标、检索范围、选择与源 scene、裁剪和定位 | 说明索引失败与缺失的区别，查到会话消费。CR-001、CR-002、CR-004 修正后重看按键、选择及取消 |
| AssetPanel、DocumentPanel，头和实现，ProjectMenu.cpp | 补充分区职责、打开资格、手输与目录互斥、自持目标和换版提示。保留最近记录的项目身份说明 | 追至 ActionRouter、WorkspaceFeedback、SceneDocumentPath 和 SceneDocuments 的保存、发布与最近记录。CR-001 至 CR-005 关联说明随整改复核 |
| Workspace 头和实现、WorkspaceLayout.cpp、EditorSession.cpp | 补充首次扫描、模态与文件意图顺序、恢复定位、同根中断与切根重置 | 核对快捷键、失焦、导入及发布顺序。CR-001、CR-002、CR-003 复核时重点检查交互代与窗口寿命 |
| AssetThumbnails 头和实现、Editor/CMakeLists.txt | 补充可见需求、图像借用、排队、登记及退休，校正标点和模块职责 | 核对 UiRenderer、UiTextures、Runtime 提交和退出。沿用既有 64 px、32 项、4 作业上限，未改变构建指令 |
| Runtime/Runtime.md、Assets/README.md、Docs 下本轮 5 份文档、change 的 7 份工件 | 通读指南、构建、架构、计划、交接、提案、设计、三份增量、任务及配置 | 操作步骤结合窗口和真实文件复查。可读性结论限本轮，整改影响的用户说明须再核对 |

### B1 · 首审结论

- **版本与正式问题处置**　B1 首审 A1 / r2，CR-001 至 CR-005 全部待 A 整改。未复核，未签收。
- **代码正确性与证据**　首审未通过。两条误开有正式窗口与磁盘证据，其余见上列定向观测。整改后按原编号回交受影响路径及相邻回归。
- **注释可读性与未覆盖项**　本轮完整第一方文件已核对。18 份 C++ 文件和 1 份 CMake 文件只改注释。对照冻结原件逐行核对非注释内容、指令、续行、编码与行尾，L0 通过。未替 A 修改行为，最终可读性随整改复核。

<a id="b2-result"></a>
## B2 · 注释覆盖与验收结论

复核 A2 相对 B1 的 12 份 C++ 文件、随包指南及交接文档。沿用[B1 未变部分](#b1-comments)的完整文件核对。下列 9 份 C++ 文件只补改注释，逐份对照 A2 原件，非注释内容、宏和预处理指令、续行、UTF-8 与行尾检查通过。未改产品行为。

| 范围 | B2 补写及保留说明 | 消费者与剩余范围 |
|---|---|---|
| DirectoryView 头和实现、AssetPanel.cpp、PanelUi.cpp | 补充手势代、Enter 激活归属、滚动区域与预览 ID。核实 AssetPanel.hpp 的文档滚动语义、PanelUi.hpp 对按钮和弹层作用域的限定 | 对照 DocumentPanel、Workspace、ImGui 输入分配和预览调用方。CR-003 整改后重核展开窗口与旧手势 |
| Workspace.hpp、AssetBrowser.cpp | 说明本帧资格与在途取消的区别，候选号可在结束后留作诊断。保留 AssetBrowser.hpp 的借用、退出和共享工作说明 | 核对 EditorSession 的封存复查、Runtime 的准备与退出、EditHistory 的采用。CR-004 需重核取消与确认的命中条件及[用户指南](../../../../Runtime/Runtime.md#L72) |
| SceneDocumentTypes.hpp、SceneDocuments.cpp、WorkspaceFeedback.cpp | 区分受理目标、拒因长度与跟进打开，补充原文持有、失败退路和路径末尾的展示前提 | 核对文件槽、保存结算、最近记录、工作区复制及 Runtime 的只读状态消费。未改路径准入和写入逻辑 |

- **版本与正式问题**　2026-12-30，I02-D01-T02，A2 / r3 实跑，B2 注释后的产品键为 `8b19adef906df9f1801e06b6c2e13ca050bc112c558a33f4abaa79236ef965d0`。原始程序对应注释前 A2。[现场与限制](#b2)随本单保留。3 项通过，2 项退回，无撤回。
- **代码正确性**　未通过，未签收。A 先消除 CR-004 的取消与确认换位，再处理 CR-003 的弹窗累积，按原编号交回受影响差异与回归证据。
- **注释可读性**　本候选说明已复核，L0 通过。CR-003、CR-004 仍会影响控件和容器的说明，最终可读性未签收。[7.1](tasks.md#L79) 保持未勾选，待新候选复核。

<a id="b3-result"></a>
## B3 · 最终签收

**签收版本**　2026-12-30 · I02-D01-T02 · `browse-project-assets-and-open-scenes` · `v2.0@8fbbb5ea3f0264301faf1f8c965a5091e3ded8f9`，暂存 0、未暂存 30、未跟踪 9。[A3 / r4](#a3) 实跑产品键为 `4bf4c7c11e042683c5c6b4f49c50fb0eb9d330b8780874fa258721c10ff1e513`，exe SHA-256 为 `dc6a227c727fd068a91428426b1f7a33b8cc87ab226f24d2f83520809f45fbfa`。[B3 签收清单](../../../../build/I02-D01-T02/B3/inputs.json)的 26 项产品输入在注释后键为 `ba75ac8406abf98d5d78cc91b4c738d3caa79d1d4f3f1b99ac0787d24b94a6b0`。相对 A3 仅三份 C++ 注释、本单和 [B 的 7.1](tasks.md#L81) 变化。

- **代码正确性**　已签收。CR-001 至 CR-005 全部复核通过，无撤回或新增正式问题。覆盖本 T 的目录与完整性、导航和筛选、资产目标与刷新处置、场景打开和未保存保护、输入归属、缩略图交接及直接消费者。以 [B3 实跑](#b3)、各 CR 的复验及 [B2](#b2)、[B1](#b1) 仍适用的证据为依据。
- **注释可读性**　已签收。沿用 [B1](#b1-comments) 和 [B2](#b2-result) 的完整文件覆盖，复读本轮四项产品差异及交接文档。补充 [AssetPanel](../../../../Editor/Panels/AssetPanel.cpp#L389) 的在途资格、预留行及确认后复查，[PanelUi 头](../../../../Editor/Panels/PanelUi.hpp#L22)与[实现](../../../../Editor/Panels/PanelUi.cpp#L141)的固定槽、弹层深度、目标更替与滚动。核对共用报告的默认调用、会话封存、候选退出及[运行指南](../../../../Runtime/Runtime.md#L72)。相对 A3 原件核对非注释内容、预处理指令、续行、编码与行尾，L0 通过。无待补注释。
- **限制**　实跑使用注释前 r4。精确就绪交错与失焦由驱动控制，B3 设备实跑为默认 GL，Vulkan 核对 A3 实录。未重测 A1 的设备退休时序、Debug、其它设备和原生大小写敏感目录。窗口计数仅覆盖所测资产容器与弹窗，无性能结论。A3 首次编译 C1001 的[原日志](../../../../build/I02-D01-T02/A3/package.log#L1637)和[同配置重试](../../../../build/I02-D01-T02/A3/retry.log)保留，原因待确认。
- **非阻塞建议**　1280 × 720 下 [Affected entities](../../../../build/I02-D01-T02/B3/gl/affected.png) 的长行右端被裁剪。实测按住 Shift 滚轮可[横向查看 ID 与覆盖数量](../../../../build/I02-D01-T02/B3/gl/detailsRight.png)，[滚回后](../../../../build/I02-D01-T02/B3/gl/detailsLeft.png)内容一致。可为横向查看增加提示。

A 将最终验证记入 change tasks，按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)留存签收记录后复位。
