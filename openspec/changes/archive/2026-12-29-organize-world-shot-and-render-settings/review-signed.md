# Code Review

[当前工作](../../../../Docs/Iteration.md#current-stage) · [审查规范](../../../../.agents/skills/physara-review/SKILL.md) · [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) · [调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)

<a id="handoff"></a>
## 本轮交接

| 项目 | 记录 |
|---|---|
| 状态、轮次与下一责任人 | 2026-12-29 · [B2 已签收代码正确性和注释可读性](#b2-result)。CR-001 至 CR-007 全部复核通过，待 A 核对签收输入并执行第 8 组 |
| 完整任务编号、change 与审查边界 | [I01-D02-T04](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t04) · [organize-world-shot-and-render-settings](proposal.md) · [设计及四项合同](design.md) · [7.1 至 7.3](tasks.md)。四页属性编辑、请求与画面、逐灯阴影、随包指南 |
| A / B 会话及候选版本 | Agent-A · I01-D02 · [A1 工作树](#a1-inputs)，开发建议 M，实际配置待确认。Agent-B · I01-D02-T04 · [B1 首审输入与注释差异](#b1) → [A2 候选](#a2-inputs) → [B2 最终输入](#b2-inputs) |
| A 建议的审查档位 | [X · GPT-6.3 Astra · `max`](../../../../Docs/Iteration/AgentModels.md#review-tier)。失焦、换文档及迟到来源会交错。需交叉核对准备、UI 实际采样与普通受光发布，防止把诊断、旧图、逻辑地址误认作新目标的物理查询。A2 建议复核沿用 X，GPT-6.3 Astra，`max`。原文粘贴和交互换代横跨输入、历史和异步应用，设备容量与新旧受光票据还要联合重放 |
| B 实际审查配置 | B1、B2 · Agent-B，Codex（基于 GPT-6）。维护者已调度复核，实际档位、具体型号和推理级别待确认 |
| 检查入口、覆盖与限制 | [A2 回归与限制](#a2-checks) · [A1 结果和复走方法](tasks.md#a1) · [本机核对脚本](../../../../build/I01-D02-T04/A1/check.py) · [证据清单](../../../../build/I01-D02-T04/A1/receipts.json) · [限制](#a1-checks) · [B1 复现实验](#b1-checks) · [首审结论](#b1-result) · [B2 实跑、复用和限制](#b2-checks) |

<a id="a1-inputs"></a>
### A1 · 候选与审查边界

- 基准 `v2.0@5eece5eb148637d25fecaa1103a7b14dd22825f1`，跟踪 `origin/v2.0`。[实施前](../../../../build/I01-D02-T04/A1/initial-status.txt)已有两个迭代文件和 T04 提案八件，无其它活动 change。A 未暂存、未提交。当前暂存 0，未暂存 21，未跟踪 10。
- [输入清单](../../../../build/I01-D02-T04/A1/inputs.json)记下 HEAD、三类路径及 2,039 份产品和构建输入的原始 SHA-256。按 [check.py](../../../../build/I01-D02-T04/A1/check.py) 的路径排序和紧凑 JSON 计算 A1 为 `4c66d6b7779c58e1a3d88f8614c23a0d72d26968315dc64dbf3a1f16dc6b0c14`。包括新增两件、CMake 和随包指南。流程记录独立于产品摘要。已跟踪产品的[未暂存补丁](../../../../build/I01-D02-T04/A1/product.patch)不包含新文件，须与清单中两份未跟踪源码一起查。
- A1 本机清单 SHA-256 为 `inputs.json` 的 `b95687932e0b9634fddb8a751a8ccf957096857a4f37911fd00bd68a628372df` 和 `receipts.json` 的 `f9d584b4112a85068df11ee28c2bb7fd8e17883006de5c394de9abac3a588241`。
- **未暂存产品 15 件**　`Editor/CMakeLists.txt`、`Editor/Panels/` 中 `PanelUi`、`PhysicalInspector`、`ScenePanels`、`Workspace` 各自的 `.cpp` 与 `.hpp`，`Editor/Session/Diagnostics.hpp`、`Editor/Session/FrameStatistics.hpp`、`Runtime/Frame.cpp`、`Runtime/FrameStatistics.cpp`、`Runtime/FrameStatistics.hpp`、[Runtime/Runtime.md](../../../../Runtime/Runtime.md#view)。
- **未暂存文档 6 件**　[Scene](../../../../Docs/Architecture/Scene.md#editor-input)、[Lifetime](../../../../Docs/Architecture/Lifetime.md#diagnostics)、[Build](../../../../Docs/Build.md#scene-files)、[迭代入口](../../../../Docs/Iteration.md#current-stage)、[I01](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t04)和本问题单。
- **未跟踪 10 件**　[ShadowInspection.cpp](../../../../Editor/Panels/ShadowInspection.cpp)、[ShadowInspection.hpp](../../../../Editor/Panels/ShadowInspection.hpp)，以及 [活动 change](proposal.md) 的 `.openspec.yaml`、proposal、design、tasks 和 `editor-session-input`、`editor-domain-edits`、`editor-diagnostics`、`render-frame-statistics` 四份增量。无主规格修改。所有临时产物在忽略目录 `build/I01-D02-T04/A1/`，正式构建不读取它们。

<a id="a1-checks"></a>
### A1 · 消费者与验证边界

| 核对目标 | 直接路径和证据 |
|---|---|
| 焦点、资格与编辑结算 | [Workspace](../../../../Editor/Panels/Workspace.cpp) → [EditorSession](../../../../Editor/Session/EditorSession.cpp) → [PhysicalEdits](../../../../Editor/Commands/PhysicalEdits.cpp)、[历史](../../../../Editor/Commands/EditHistory.cpp)。对照 [ObjectFields](../../../../Editor/Panels/ObjectFields.cpp) 和 [布局](../../../../Editor/Panels/WorkspaceLayout.cpp)。[受控输入](../../../../build/I01-D02-T04/A1/input2.log)、[换文档](../../../../build/I01-D02-T04/A1/docinput.log)、[异步与弹窗](../../../../build/I01-D02-T04/A1/worldinput.log)、[贴图与环境](../../../../build/I01-D02-T04/A1/source.log) |
| 请求、准备、最近接受与本次显示 | [View](../../../../Engine/Renderer/View.cpp)、[UI 合成](../../../../Editor/ImGui/UiRenderer.cpp)、[显示信息](../../../../Editor/Viewport/Viewport.cpp)。对照[旧图](../../../../build/I01-D02-T04/A1/World/waiting.png)和[恢复](../../../../build/I01-D02-T04/A1/World/accepted.png)、[路径等待](../../../../build/I01-D02-T04/A1/FXClean/switching.png)与[接受](../../../../build/I01-D02-T04/A1/FXClean/path.png)、[SSR 与后处理逐票记录](../../../../build/I01-D02-T04/A1/Timed/stdout.txt) |
| 准入与实际受光 | [准备](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp) → [计划](../../../../Engine/Renderer/Lighting/ShadowPlan.cpp) → [主路发布](../../../../Runtime/Frame.cpp) → [统计](../../../../Runtime/FrameStatistics.cpp) → [两处逐灯明细](../../../../Editor/Panels/ShadowInspection.cpp)。[受控边界](../../../../build/I01-D02-T04/A1/stats.log)、[点光拒绝](../../../../build/I01-D02-T04/A1/GL/rejection.png)、[紧排](../../../../build/I01-D02-T04/A1/Many/compact.png)、[实际遮挡](../../../../build/I01-D02-T04/A1/TimedCast3/hard.png)、[接触工作](../../../../build/I01-D02-T04/A1/TimedCast3/directional.png) |

仓库根运行 `python -X utf8 -B build/I01-D02-T04/A1/check.py`，在 B 修改前核对路径集、产品、包、程序、场景、回执和像素。B 修改产品或注释后保留 A1 清单另记差异。仅按以上入口读取本机证据。实机为单台 Windows x64、96 DPI、RTX 4080 Laptop GPU，OpenGL 与 Vulkan。固定采样只核身份。失败前缀、安全 UI、另一路成功的发布条件经代码核查，未做硬件故障或双 View 故障注入。辅助 FX、FXClean 仅取失焦前有动作和像素摘要的片段，其余尝试不作通过依据。详见[分项证据和限制](tasks.md#a1)。

<a id="b1"></a>
### B1 · 首审范围与版本

- 2026-12-29 · 对照 [I01-D02-T04](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t04)、已归档前置 T03、试用 12 和 17 的本项范围，核对四份增量、原规格、设计及直接消费者。唯一活动 change 与 A1 一致。普通阴影跨会话保存留给 I02-D02-T04。
- 首审对象为上列 A1。核对分支、HEAD、暂存 0、未暂存 21、未跟踪 10，含两份新源码。补注释前执行 `python -X utf8 -B build/I01-D02-T04/A1/check.py` 通过。两份清单摘要、产品 2,039 件、跟踪补丁、安装 438 件、候选另增 8 份场景、317 件证据相符。[B1 留底](../../../../build/I01-D02-T04/B1/snapshot.py)保留本轮 31 件原文。实跑使用 A1 静态 Release 程序 `c89e64e66f1d4652b6816399262eeff749f3c816bdf808285091dab2d7d7e9e5` 及同次库和统计对象。
- B1 只补 15 份 C++ 的[注释](../../../../build/I01-D02-T04/B1/annotations.patch)。按 A1 口径，注释后产品摘要为 `109c75d88a535dacfad7547ab703fca3089e85109d0e6c6c675059f32d0403b2`。[逐件差异](../../../../build/I01-D02-T04/B1/input-delta.json)与 A1 清单分存。其余产品和构建输入未变。只对注释差异做 L0，未将 A1 程序当作注释后重编产物。

<a id="b1-checks"></a>
### B1 · 覆盖、复现和限制

下列本机材料在 `build/I01-D02-T04/B1/`。根目录运行 `python -X utf8 -B build/I01-D02-T04/B1/audit.py` 核对[输入差异](../../../../build/I01-D02-T04/B1/l0.py)、[证据清单](../../../../build/I01-D02-T04/B1/evidence.json)、动作、图像及票据。复验新候选时另建目录，重编探针并重跑操作，保留原回执。票号和点击坐标以实际布局为准。

| 来源 | 检查与边界 |
|---|---|
| B1 受控输入 | [编译入口](../../../../build/I01-D02-T04/B1/compile.ps1)沿用 A1 的 MSVC x64 Release、C++20、`/MT /O2 /DNDEBUG`，分别传 `events`、`targets`、`demand`、`plan`。在各自独立的 LOCALAPPDATA 下运行同名 exe，前三项传入 `candidate/bin/Release`。用隐藏宿主、真实会话及 ImGui 输入，按需在两次布局间推进公开编辑和文件接口。剪贴板回调只供测试进程使用。日志中的 48、32、11、21 是前置及对照检查计数，反例看实际值 |
| B1 控件和统计 | [可见需求](../../../../build/I01-D02-T04/B1/demand.log)从 Object 单灯到 Shadows 仅总额、滚入两行、切至 Shot 清空。失焦取消诊断菜单，旧释放和 Enter 未选中 CSM。[有界统计](../../../../build/I01-D02-T04/B1/plan2.log)使用实际 View 准备和面板正文，核对六行加独立选灯、同灯合并、仅总额、无需求、缺行、画幅及请求代变化、预览和另一 View。设备上限、票据 70 和 71 的采样表为受控输入 |
| B1 可见窗口 | [驱动](../../../../build/I01-D02-T04/B1/run.py)使用独立可写副本及设置。参数依次为脚本名、后端、记录目录和 `candidate/bin/Release`。运行 [receipts](../../../../build/I01-D02-T04/B1/receipts.txt) / Vulkan / [TimedHidden2](../../../../build/I01-D02-T04/B1/TimedHidden2/actions.json)、[lights](../../../../build/I01-D02-T04/B1/lights.txt) / OpenGL / [TimedMany](../../../../build/I01-D02-T04/B1/TimedMany/actions.json)、[identity](../../../../build/I01-D02-T04/B1/identity.txt) / OpenGL / [TimedIdentity](../../../../build/I01-D02-T04/B1/TimedIdentity/actions.json)。均为 1280×720、96 DPI、`--screen-timing`，共 30 张客户区图，退出 0。首次未取得焦点的尝试排除。TimedMany 的 Delete 键未删除实体，删除和换代只采信 TimedIdentity 的 Edit 菜单操作 |
| B1 设备与 A1 复用 | B1 同一程序用 `--hidden` 和 A1 的参考场景、窗口尺寸、预热 3、采样 3、同步 1 核对 [GL](../../../../build/I01-D02-T04/B1/device-opengl.json) 与 [VK](../../../../build/I01-D02-T04/B1/device-vulkan.json)。Win32 x64，RTX 4080 Laptop，LUID 87235，无回退，三槽均 ready。A1 已匹配复用的内容包括照度、曝光、天空、另存重开、雾、路径等待、六面紧排、接触和遮挡。重算两端 11 组视口，10 组相同，调灯一组最大差 1 码值 |
| 代码核查与未覆盖 | 沿 [View 准备](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp)、[紧排与绑定](../../../../Engine/Renderer/Draw/StaticDraw.cpp)、[UI 实际采样](../../../../Editor/ImGui/UiRenderer.cpp)、[提交与主路发布](../../../../Runtime/Frame.cpp)、[View 历史](../../../../Engine/Renderer/View.cpp)核对。主路须被采样且成功发布，诊断、失败前缀、安全 UI、仅离屏成功不能推进普通受光查询。未在 GPU 注入故障或双路竞争，未跨设备或 DPI 复测，不评估性能 |

<a id="a2-inputs"></a>
### A2 · 整改后候选

2026-12-29 · B1 交回的两个 P1、五个 P2 均成立。下文逐项列出 A 的判断和回放。尚未复核，B1 的原结论、注释和回执均保留。开发建议沿用 M，A 实际配置待确认。

- **基准**　`v2.0@5eece5eb148637d25fecaa1103a7b14dd22825f1`，跟踪 `origin/v2.0`。改前 [工作树](../../../../build/I01-D02-T04/A2/start.txt)与 [B1 复算](../../../../build/I01-D02-T04/A2/audit-before.log)相符。以 B1 注释后产品 `109c75d88a535dacfad7547ab703fca3089e85109d0e6c6c675059f32d0403b2` 为整改起点。保留 15 份注释文件，复核了补丁新加的 58 条注释文字。A 未代签注释。
- **候选**　[A2 输入](../../../../build/I01-D02-T04/A2/inputs.json)仍按 2,039 件产品和构建输入计算，摘要为 `651b403b90697c33cc7fdaa4b2fbf8f5c7d324f6eae98a3c903aa6582bee8d9a`。静态 Release [程序](../../../../build/I01-D02-T04/A2/final/bin/Release/Physara.exe) SHA-256 为 `9556285bee607bec0a6e4d390f5bd42d2697ca7d7d4447a0d33cd2889cabe4bb`。输入清单 SHA-256 为 `bdea9a59c356917c66ecd85ddd3478729b59181ecbb0c16f345e6f95c34ed796`，[回执清单](../../../../build/I01-D02-T04/A2/receipts.json)为 `b192937a89d1f491b4f295de771ee438fe4ef8d176fb5cad7aa107b290c1b750`。
- **相对 HEAD**　暂存 0，未暂存 28，未跟踪 10。未暂存为 [A1](#a1-inputs) 的 15 份产品和 6 份文档，加 `Editor/Panels/ConfirmNumber.hpp`、`Editor/Panels/ObjectFields.cpp`、`Editor/Session/EditorSession.cpp`、`Editor/Viewport/Viewport.cpp` 及 `.hpp`、`Engine/Renderer/Lighting/ShadowPlan.cpp` 及 `.hpp`。未跟踪仍是 ShadowInspection 两件与同一 change 八件。核对[跟踪产品补丁](../../../../build/I01-D02-T04/A2/product.patch)时另查清单内的两份新源码。过程文档不参与产品摘要。
- **相对 B1**　[整改差异](../../../../build/I01-D02-T04/A2/since-B1.patch)含 18 份产品输入，包含未跟踪的 ShadowInspection.cpp。上列新增 7 份以外，还有 `PanelUi`、`PhysicalInspector`、`Workspace` 的实现与头文件，`ScenePanels.cpp`、`ShadowInspection.cpp`、`Editor/Session/FrameStatistics.hpp`、`Runtime/FrameStatistics.cpp`、[随包指南](../../../../Runtime/Runtime.md#shadow-settings)。[核对代码](../../../../build/I01-D02-T04/A2/audit.py)对比的是 B1 的逐件摘要，原先没有改动的 Viewport 两件从 HEAD 取回并验证原始字节。

<a id="a2-checks"></a>
### A2 · 回归入口与限制

在 B 再改动工作树前，从仓库根运行 `python -X utf8 -B build/I01-D02-T04/A2/check.py`。按[复算输出](../../../../build/I01-D02-T04/A2/observations.txt)核对 248 件证据、安装 438 件和运行副本。另有 4 份测试场景、同内容异路径的 Second.exr 和两份另存结果。回放请使用独立副本、设置及新输出目录，保留 A1、B1、A2 原件。详细构建和测试命令见 [7.1 记录](tasks.md#a2)。

| 复核重点 | 本轮实跑和直接消费者 |
|---|---|
| CR-001 至 003 | [会话](../../../../Editor/Session/EditorSession.cpp)逐笔观察冻结、重放与目标，[工作区](../../../../Editor/Panels/Workspace.cpp)区分页面和字段身份。[共用输入](../../../../Editor/Panels/PanelUi.cpp)供对象页、数值确认及环境路径使用。追至[历史](../../../../Editor/Commands/EditHistory.cpp)、[来源任务](../../../../Editor/Commands/PhysicalEdits.cpp)和[文档冻结](../../../../Editor/Session/SceneDocuments.cpp)。[受控编译](../../../../build/I01-D02-T04/A2/compile.ps1)共 12 项程序、386 个断言，含前置及对照。剪贴板仅在进程内替换。跨布局时序由真实会话公开接口驱动 |
| CR-004 至 006 | [Scene 事务](../../../../Engine/Scene/SceneTransactions.cpp)的创建、恢复与灯修订，[计划](../../../../Engine/Renderer/Lighting/ShadowPlan.cpp)的设备与字节约束，经[准备](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp)、[主路发布](../../../../Runtime/Frame.cpp)、[统计](../../../../Runtime/FrameStatistics.cpp)到[两处明细](../../../../Editor/Panels/ShadowInspection.cpp)。[OpenGL 十灯](../../../../build/I01-D02-T04/A2/TimedLighting3/actions.json)含两页、关闭和开启、删除撤销及新灯恢复。[逐票工作](../../../../build/I01-D02-T04/A2/TimedLighting3/stdout.txt)交叉核对实际接触追踪。3、4 层为注入给真实规划器的上限，槽位探针的采样表为受控输入 |
| CR-007 与主线 | [当前采样](../../../../Editor/ImGui/UiRenderer.cpp)和[历史配置](../../../../Editor/Viewport/Viewport.cpp)共用显示文本，数据各自取自对应图像。[Vulkan 隐藏与恢复](../../../../build/I01-D02-T04/A2/TimedReceipt3/actions.json)和[票据](../../../../build/I01-D02-T04/A2/TimedReceipt3/stdout.txt)核查 436 的原画幅。另跑 [GL](../../../../build/I01-D02-T04/A2/GL3/actions.json) 和 [VK](../../../../build/I01-D02-T04/A2/VK3/actions.json) 参考场景，核对 11 组画面、撤销重做、真实层数、照明与另存重开。4 个进程均退出 0，122 张图的像素摘要匹配 |

[OpenGL](../../../../build/I01-D02-T04/A2/sample-opengl.json) 与 [Vulkan](../../../../build/I01-D02-T04/A2/sample-vulkan.json) 在本机 RTX 4080 Laptop GPU，LUID 87235，无设备回退，三槽均 ready。可见窗口 1280×720、96 DPI。未跨设备、DPI 测试，未注入 GPU 故障或双 View 竞争。测试图、无历史、仅离屏和安全 UI 的分支沿代码核查。固定采样核对身份及正常交付，不评估性能。

<a id="b2-inputs"></a>
### B2 · 复核候选与最终输入

- 2026-12-29 · 维护者调度 Agent-B 复核 I01-D02-T04。唯一活动 change 为 `organize-world-shot-and-render-settings`，前置和[本项边界](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t04)未变。沿 [A2 交接](#a2-inputs)核对 `v2.0@5eece5eb148637d25fecaa1103a7b14dd22825f1`。暂存 0、未暂存 28、未跟踪 10，其中 24 份产品或构建输入，含未跟踪的 ShadowInspection 两件。按原始字节[留底](../../../../build/I01-D02-T04/B2/reviewed.json)共 38 件。
- 补注前执行 `python -X utf8 -B build/I01-D02-T04/A2/check.py` 通过。另由 [B2 快照](../../../../build/I01-D02-T04/B2/snapshot.py)用 A1 及 B1 注释差异还原前版，核对 A2 相对 B1 的 18 份输入和实际补丁。A2 摘要 `651b403b90697c33cc7fdaa4b2fbf8f5c7d324f6eae98a3c903aa6582bee8d9a`。实窗与设备核对用独立副本，程序 SHA-256 为 `9556285bee607bec0a6e4d390f5bd42d2697ca7d7d4447a0d33cd2889cabe4bb`。安装 438 件、运行副本 445 件和 A2 证据 248 件均与原清单相符。
- **B2 双签版本**　[最终 2,039 件输入](../../../../build/I01-D02-T04/B2/signed.json)的产品摘要为 `a349b3091ea26e1cb655d71dc75a7b40d2113d578ed115c8a451c1bd5c2f7970`，清单 SHA-256 为 `3b10ea4fb9c484f52aaa3e24e319b4d6117e2f645fc4434c5557ef658c3b89af`。相对 A2 仅有 13 份 C++ [注释补丁](../../../../build/I01-D02-T04/B2/annotations.patch)，见[逐件前后摘要](../../../../build/I01-D02-T04/B2/input-delta.json)。过程文档不计入产品摘要。B2 对说明差异执行 L0，未将 A2 程序标为注释后重编。

<a id="b2-checks"></a>
### B2 · 独立复验和复用范围

在仓库根运行 `python -X utf8 -B build/I01-D02-T04/B2/audit.py` 核对[最终输入与回执](../../../../build/I01-D02-T04/B2/audit.py)。[B2 证据清单](../../../../build/I01-D02-T04/B2/evidence.json)含 78 件，SHA-256 为 `a1bed59bc64519c4a5500ccd44dc3544a76abc6b505c20c2fb54a6c6a837846b`。重放时另建目录并隔离 LOCALAPPDATA，保留现有证据。

| 来源 | 复核范围 |
|---|---|
| B2 受控实跑 | [编译脚本](../../../../build/I01-D02-T04/B2/compile.ps1)按名称重编 [events](../../../../build/I01-D02-T04/B2/events.cpp)、[targets](../../../../build/I01-D02-T04/B2/targets.cpp)、[demand](../../../../build/I01-D02-T04/B2/demand.cpp)、[plan](../../../../build/I01-D02-T04/B2/plan.cpp)，另加 [edges](../../../../build/I01-D02-T04/B2/edges.cpp)、[caps](../../../../build/I01-D02-T04/B2/caps.cpp)。MSVC x64 C++20 静态 Release，`/MT /O2 /DNDEBUG`，链接 A2 同次库及所需统计对象。在 B2 下向同名 exe 传入 `candidate/bin/Release`，plan、caps 不读场景文件。共 181 项含前置和对照，逐条核对实际值。剪贴板仅在测试进程提供原文，设备额度及票据 70、71 的层表由探针给定 |
| B2 原生实跑 | [驱动](../../../../build/I01-D02-T04/B2/run.py)以 [combined](../../../../build/I01-D02-T04/B2/combined.txt) / Vulkan / [TimedLight](../../../../build/I01-D02-T04/B2/TimedLight/actions.json) 和 [receipt3](../../../../build/I01-D02-T04/B2/receipt3.txt) / OpenGL / [TimedReceipt](../../../../build/I01-D02-T04/B2/TimedReceipt/actions.json) 交换 A2 的场景与后端，末参为 `candidate/bin/Release`。1280×720、96 DPI、`--screen-timing`，17 + 13 张图均核对 RGB 摘要，退出 0。按 A2 隐藏参考场景参数取 [GL](../../../../build/I01-D02-T04/B2/device-opengl.json) 和 [VK](../../../../build/I01-D02-T04/B2/device-vulkan.json) 回执。RTX 4080 Laptop，LUID 87235，无回退，三槽均 ready，正常关闭 |
| 画面与回归 | [像素核对](../../../../build/I01-D02-T04/B2/inspect_frames.py)对照 A2 另一后端的 14 处视口。按 602×556 比较，四处弹层覆盖时取左侧 580×556。诊断图一致，九处普通画面各有两个通道值差 1。复用 A2 已配对的合法与非法粘贴、保存、来源取代、对象转字段、光照、雾、另存重开、11 组参考视口及设备回执。B1 仅作为原反例和未变文件的审查依据 |
| 边界 | 对照四份增量及已采纳规格，从会话、历史和来源发布追到 Scene / View，沿准备、统计、正常图发布与 UI 合成核对消费者。测试图、无历史、仅离屏、失败前缀和安全 UI 结合代码核查。未注入 GPU 故障、双 View 竞争，未跨设备或 DPI，未作性能评估。普通阴影跨会话保存仍属 I02-D02-T04 |

<a id="问题与整改"></a>
## 审查发现与整改

<a id="cr-001"></a>
### CR-001 [P1] 两次布局之间失去又恢复写入资格，旧确认仍能修改文档

- **位置与依据**　[Workspace.cpp](../../../../Editor/Panels/Workspace.cpp) 的 `DrawProperties` 只比较相邻布局的可编辑状态。[EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp) 的 `ObserveDocumentReplacement`、`ObserveSceneEdit`、`EditMainView` 未向全局页传递中间失效。对照[输入增量](specs/editor-session-input/spec.md)的失效交互和[领域增量](specs/editor-domain-edits/spec.md)的冻结、镜头及介质合同。
- **触发与影响**　在 Shot 输入 5 EV，未确认时通过会话开始 Open，在下一次 UI 帧前取消或让读取失败。恢复后按 Enter，0 变成 5，文档版本前进。按住 Shadows 跨同一取消过程，放开也会打开阴影。若冻结期间画过只读帧，两项都能正确取消。见[输入次序](../../../../build/I01-D02-T04/B1/events.cpp)和[结果](../../../../build/I01-D02-T04/B1/events.log)。
- **其它失效边界**　在两帧间移除雾介质并装入消光 0.31/m 的新介质，旧稿 0.19/m 覆盖新值。导航焦距输入 65 mm 后绑定场景相机并立即撤销，旧 Enter 把约 20.785 mm 改成 65 mm。两者都可撤销，说明错误写入已经进入历史。见[受控操作](../../../../build/I01-D02-T04/B1/targets.cpp)和[回执](../../../../build/I01-D02-T04/B1/targets4.log)。
- **修正与复验**　在实际失效边界退役受影响的草稿、按下及释放，即使恢复时字段和文档身份看似相同。分别有、无中间布局复放上述顺序。旧输入不得改请求、保存状态或 Undo/Redo 分支。新操作只生效一次。保留无关改选时的有效雾草稿、普通保存及对象页正常转字段。
- [x] A 已整改并自检
- A 修正与证据　A2 · 成立。冻结与换文档立即退役两个属性窗口的交互。按每次写入和撤销观察镜头身份、介质有无、已安装环境及用途资格，保持其它组和普通保存的合法草稿。[Open 取消与失败](../../../../build/I01-D02-T04/A2/events-final.log)无论中间有无布局，迟到 Enter 均保持 0 EV，旧释放不启用阴影。[目标替换](../../../../build/I01-D02-T04/A2/targets-final.log)保留 0.31/m 和原导航焦距，[跨帧回归](../../../../build/I01-D02-T04/A2/retire-final.log)另查普通保存、同源移除再恢复、撤销重做、脏标志和新编辑。
- [x] B 已复核通过
- B 复核、回归与注释结论　B2 · 通过。[冻结重放](../../../../build/I01-D02-T04/B2/events.log)中 Open 取消有无中间布局、读取失败均保持 0 EV 和原版本，迟到释放未开阴影。[新旧手势](../../../../build/I01-D02-T04/B2/edges.log)中按住 CSM 菜单跨冻结取消，旧释放和 Enter 不切诊断，新点击能启用阴影。[目标重放](../../../../build/I01-D02-T04/B2/targets.log)保留新介质 0.31/m 和原导航焦距约 20.785 mm，无关改选后 0.23/m 可确认及撤销。复用 A2 普通保存和重做分支对照。补注冻结、逐笔观察和分组作用域。

<a id="cr-002"></a>
### CR-002 [P1] 单行粘贴丢失制表符后可提交另一数值或加载另一条路径

- **位置与依据**　[ConfirmNumber.hpp](../../../../Editor/Panels/ConfirmNumber.hpp) 的 `ConfirmNumber` 和 [PhysicalInspector.cpp](../../../../Editor/Panels/PhysicalInspector.cpp) 的 `DrawEnvironmentSource` 检查的是 ImGui 处理后的缓冲区。单行粘贴在此前已过滤制表符。见[设计第 2 节](design.md)、[完整数值要求](../../../specs/editor-viewport-output/spec.md)与[原文输入要求](../../../specs/editor-session-input/spec.md)。
- **触发与影响**　Shot 全选曝光补偿，粘贴两格 `2<TAB>0`（中间一个真实制表符），按 Enter 后接受 20 EV 并新增历史，普通后缀 `2x` 能拒绝。World 同样粘贴 `Assets/Environments/Forward<TAB>Reference.exr`，实际安装 `ForwardReference.exr`，文档变脏。见[数值](../../../../build/I01-D02-T04/B1/events.log)与[文件](../../../../build/I01-D02-T04/B1/targets4.log)。夹具提供进程内剪贴板原文，粘贴、解析与提交走正式控件。
- **修正与复验**　按原始单行输入和替换选区后的容量判断整次粘贴，不能把失真文本当作用户确认。可对照[对象页处理](../../../../Editor/Panels/ObjectFields.cpp)的 `FitsPaste`。复放 EV、World 路径及共用数值入口，覆盖制表符、换行、超长、合法单行与选区替换。非法操作给出原因，禁止发起错误加载或改变历史，合法重试一次生效。
- [x] A 已整改并自检
- A 修正与证据　A2 · 成立。将对象页的原文检查移到 [PanelUi](../../../../Editor/Panels/PanelUi.cpp)，按替换选区后的 UTF-8 容量判断整次粘贴。数字和路径沿用原上限。发现[旧稿仍能确认](../../../../build/I01-D02-T04/A2/paste-first.log)和[重试后残留错误](../../../../build/I01-D02-T04/A2/retry-2.log)两个相邻反例，分别改为检查实际字符变动及显式确认。最终[粘贴回归](../../../../build/I01-D02-T04/A2/paste-final.log)覆盖 TAB、CR、LF、非法编码、多字节超长、62 字节选区替换及合法重试。[路径](../../../../build/I01-D02-T04/A2/targets-final.log)未误装 EXR，[诊断正文](../../../../build/I01-D02-T04/A2/retry-final.log)确认正确路径和同值修正能清错并保留原历史。[对象页](../../../../build/I01-D02-T04/A2/source-final.log)的转字段、取消和来源取代仍有效。
- [x] B 已复核通过
- B 复核、回归与注释结论　B2 · 通过。[Shot](../../../../build/I01-D02-T04/B2/events.log)拒绝真实 TAB、换行及后缀，2.5 EV 合法提交。[World](../../../../build/I01-D02-T04/B2/targets.log)未误装 EXR，版本不变。[补充输入](../../../../build/I01-D02-T04/B2/edges.log)中 Shift+Insert 拒绝后移动光标再确认，旧稿未提交，脏标志和 Redo 保留。反向选区替换至 62 字节成功，63 字节整次拒绝。对象页错误粘贴后转字段仍为 96 lux，修正至 150 后可撤销。复用 A2 非法编码、多字节路径和清错对照。补注明确确认与解析的区别以及拒绝标记的寿命。

<a id="cr-003"></a>
### CR-003 [P2] 环境候选发布会清掉正在输入的下一条路径

- **位置与依据**　[PhysicalInspector.cpp](../../../../Editor/Panels/PhysicalInspector.cpp) 的 `DrawWorld` 将整个 `DrawEnvironment` 放进已安装资产代与版本的 ID 作用域，连始终可用的 Source path 也被换代。[来源意图](../../../../Editor/Commands/PhysicalEdits.hpp)的环境目标为 Scene。[输入增量](specs/editor-session-input/spec.md)及[异步输入合同](../../../specs/editor-session-input/spec.md)要求仍有资格的操作保留焦点和有效草稿。
- **触发与影响**　在无环境的同一文档提交 ForwardReference.exr，等待 CPU 发布期间在路径框输入另一份有效的 Second.exr。保持焦点推进前一请求，活动 ID 变为 0，第二份草稿消失，Enter 后仍是第一份。重新输入同一路径可成功切换。见[先后顺序](../../../../build/I01-D02-T04/B1/targets.cpp)和[结果](../../../../build/I01-D02-T04/B1/targets4.log)。第二份文件仅在 B1 副本中由参考 EXR 复制。
- **修正与复验**　区分持续可编辑的 Scene 来源路径与依赖已安装源的控件。前一请求正常发布时保留同页新草稿、插入点及焦点，明确确认后按此刻的 Scene 再提交。分别核对前一请求成功、失败、后者先确认取代、切页和换文档，旧操作不得清除新输入或重复记历史。
- [x] A 已整改并自检
- A 修正与证据　A2 · 成立。将路径框留在当前 Scene 作用域，安装源的变化只让依赖源的设置失效。[发布时保留草稿](../../../../build/I01-D02-T04/A2/targets-final.log)检查活动 ID、选区光标及全文，直接 Enter 后采用 Second.exr。[补充回放](../../../../build/I01-D02-T04/A2/retire-final.log)覆盖先前请求失败、后者先确认取代、切页和换文档。只有明确提交成功才新增对应历史。
- [x] B 已复核通过
- B 复核、回归与注释结论　B2 · 通过。[独立回放](../../../../build/I01-D02-T04/B2/targets.log)在上一请求安装后仍有活动 ID 和完整 Second.exr，首次 Enter 后已采用该路径。[另一草稿](../../../../build/I01-D02-T04/B2/events.log)在发布前后均为 Next.exr。核对 A2 的光标、失败、取代、切页及换文档证据。补注来源路径、已安装环境与用途开关各自的输入身份。

<a id="cr-004"></a>
### CR-004 [P2] 换代后把没有匹配受光回执的灯说成已确认无查询

- **位置与依据**　[ShadowInspection.cpp](../../../../Editor/Panels/ShadowInspection.cpp) 的 `DrawLightReceipt` 只按 Scene 和 View 进入旧票据，物理层里找不到完整灯句柄就给出无查询结论。[统计增量](specs/render-frame-statistics/spec.md)要求区分未确认与匹配普通帧无查询，[逐灯诊断](specs/editor-diagnostics/spec.md)要求旧记录不归给替代灯。
- **触发与影响**　OpenGL 的 Many 场景开启普通阴影和接触 High，切入 CSM。[原灯](../../../../build/I01-D02-T04/B1/TimedIdentity/prior.png)的票据 436 对应物理层 0–3 和 High 上限 16 步。保持诊断，用 Edit > Delete [删除](../../../../build/I01-D02-T04/B1/TimedIdentity/removed.png)后撤销并重选 day。[新灯](../../../../build/I01-D02-T04/B1/TimedIdentity/newContact.png)已是分配代 3，却在 436 下显示 `No shadow lookup for this light on that ticket`。此时没有这代灯的普通结果。[逐票记录](../../../../build/I01-D02-T04/B1/TimedIdentity/stdout.txt)显示返回普通受光后从票据 643 恢复接触追踪，[稍后的明细](../../../../build/I01-D02-T04/B1/TimedIdentity/relit.png)在票据 679 确认新灯的物理层 0–3 和接触 High。
- **独立对照**　[槽位复用](../../../../build/I01-D02-T04/B1/plan.cpp)中点光由 1:2 换为 1:8，旧内容版本 7 的票据 70 与新内容版本 9 真正无查询的票据 71 给出[相同的否定结论](../../../../build/I01-D02-T04/B1/plan2.log)。正向绑定没有串代，缺口在缺席时的推断。
- **修正与复验**　仅对有依据匹配的目标确认无查询。缺少匹配时标为未确认，可单列旧票据和原目标。保留同一存活灯在诊断期间可查的受光历史。按两组操作复测 Object 与 Render，再检查同名替代、无采样表的正常帧、另一 View 和接触中性结果。
- [x] A 已整改并自检
- A 修正与证据　A2 · 成立。沿 [Scene 事务](../../../../Engine/Scene/SceneTransactions.cpp)核对新灯的 lightRevision。旧表有完整句柄才显示绑定层，缺席且当前灯修订晚于票据的内容代时只报未确认。同一存活灯的原绑定仍可用。OpenGL 在 CSM 中删除并撤销 day，[原票据 649](../../../../build/I01-D02-T04/A2/TimedLighting3/prior.png)没有归给新灯，[Object](../../../../build/I01-D02-T04/A2/TimedLighting3/newContact.png)和 [Render](../../../../build/I01-D02-T04/A2/TimedLighting3/newRowInfo.png)都显示未确认。[恢复普通受光](../../../../build/I01-D02-T04/A2/TimedLighting3/relit.png)后票据 990 才有新灯的 0–3 层和 High。[槽位复用](../../../../build/I01-D02-T04/A2/plan-final.log)另查匹配空表、无关灯、另一 View。
- [x] B 已复核通过
- B 复核、回归与注释结论　B2 · 通过。[槽位复用](../../../../build/I01-D02-T04/B2/plan.log)中 1:8 不继承 1:2 的票据 70，匹配空表 71 才确认无查询。Vulkan 在 CSM 内[删灯](../../../../build/I01-D02-T04/B2/TimedLight/removed.png)再撤销，[原灯票据 672](../../../../build/I01-D02-T04/B2/TimedLight/prior.png)的绑定与接触未传给新灯。[Object](../../../../build/I01-D02-T04/B2/TimedLight/newContact.png)与 [Render](../../../../build/I01-D02-T04/B2/TimedLight/newRowInfo.png)均显示未确认。[逐票记录](../../../../build/I01-D02-T04/B2/TimedLight/stdout.txt)在 990 恢复 High，[1028](../../../../build/I01-D02-T04/B2/TimedLight/relit.png)确认新灯层 0–3、上限 16 步。补注灯修订较新且旧表缺席时的判断边界。

<a id="cr-005"></a>
### CR-005 [P2] 普通阴影关闭时，两处逐灯说明都丢失可见性

- **位置与依据**　[ShadowInspection.cpp](../../../../Editor/Panels/ShadowInspection.cpp) 的 `DrawPlanRow` 先按 `!settings.enabled` 返回，掩盖缺行和视野外状态。[已采纳的选灯要求](../../../specs/editor-diagnostics/spec.md)与[逐灯增量](specs/editor-diagnostics/spec.md)均要求说明当前 View 可见准备及阴影资格。
- **触发与影响**　Many 场景中 second-5 位于 X=1000 m，范围 0.5 m。关闭阴影时，[Object](../../../../build/I01-D02-T04/B1/TimedMany/farOff.png)和 [Render 第 2 页](../../../../build/I01-D02-T04/B1/TimedMany/listOff.png)只说明 Shadows off，不能辨别它是否进入灯表。原位开启后，[Object](../../../../build/I01-D02-T04/B1/TimedMany/farOn.png)和 [Render](../../../../build/I01-D02-T04/B1/TimedMany/listOn.png)才显示 Outside prepared View。[受控同轮明细](../../../../build/I01-D02-T04/B1/plan2.log)中远近点灯的 visible 分别为 0、1，关闭时正文相同。
- **修正与复验**　将本地隐藏、可见集结果或尚待准备与阴影开关分别说明。保持同一相机，覆盖远近点光、隐藏灯、缺行和无画布，开关阴影前后均可辨认，不为显示可见性增加阴影生产。
- [x] A 已整改并自检
- A 修正与证据　A2 · 成立。先区分本地隐藏、待匹配、已在可见集、视野外，再单列开关。OpenGL 的 [Object](../../../../build/I01-D02-T04/A2/TimedLighting3/farOff.png) 和 [Render 第 2 页](../../../../build/I01-D02-T04/A2/TimedLighting3/listOff.png)在关闭时均能识别远灯，和[开启后](../../../../build/I01-D02-T04/A2/TimedLighting3/listOn.png)一致。[受控对照](../../../../build/I01-D02-T04/A2/plan-final.log)含近灯、远灯、缺行及无画布。[需求回归](../../../../build/I01-D02-T04/A2/demand-final.log)核对滚入、隐藏与切页，未增加生产请求。
- [x] B 已复核通过
- B 复核、回归与注释结论　B2 · 通过。Vulkan 阴影关闭时，[Object](../../../../build/I01-D02-T04/B2/TimedLight/farOff.png)的 second-5 在准备视野外，[Render 第 2 页](../../../../build/I01-D02-T04/B2/TimedLight/listOff.png)能分辨隐藏、视野外和可见，[开启后](../../../../build/I01-D02-T04/B2/TimedLight/listOn.png)仍对应同一灯。[受控准备](../../../../build/I01-D02-T04/B2/plan.log)核对缺行、错 View 和无画布，[滚动与切页](../../../../build/I01-D02-T04/B2/demand.log)仅在可见时登记明细。原有可见集与影图分配说明准确，保留。

<a id="cr-006"></a>
### CR-006 [P2] 设备层数不足被归入通用预算，拒绝时的限制读不出来

- **位置与依据**　[ShadowPlan.cpp](../../../../Engine/Renderer/Lighting/ShadowPlan.cpp) 的 `ChooseLayout`、`SelectLights` 和 [ShadowInspection.cpp](../../../../Editor/Panels/ShadowInspection.cpp) 的 `DrawBudget`、`DrawPlanRow`。对照[四级请求与三层设备边界](../../../specs/shadow-planning/spec.md)及[设备与预算须可区分](specs/editor-diagnostics/spec.md)。
- **触发与影响**　[受控准备](../../../../build/I01-D02-T04/B1/plan.cpp)限制设备 3 层、最大边长 1024，作者请求 512、32 MiB。四级主灯最先评估，字节足够，设备最多三层。聚光后获一层，[主灯说明](../../../../build/I01-D02-T04/B1/plan2.log)只给出 `Budget: need 4 cascades, 2 layers free`。两层是最终余额，无法说明即使移除聚光或增大预算，设备仍装不下该组。总览只有合并后的层上限。
- **修正与复验**　在同轮规划事实中保留并展示实际限制来源，区分设备层上限、边长、逻辑字节和最终余量。对照设备 3 层与 4 层、1024 请求在 4 MiB 下的降档，以及参考三灯 32 MiB 时需六余三。保持整组准入顺序和物理用量不变。
- [x] A 已整改并自检
- A 修正与证据　A2 · 成立。[规划器](../../../../Engine/Renderer/Lighting/ShadowPlan.cpp)保存拒绝时实际尝试的边长、字节可容纳层数和此前已占区域，面板按同轮设备与引擎上限解释，另列最终余额。保持原优先级、整组分配和降档。受控 [3 层与 4 层设备](../../../../build/I01-D02-T04/A2/plan-final.log)分别拒绝和容纳四级。3 层时明确设备上限，聚光获一层后只余两层。实机[需六余三](../../../../build/I01-D02-T04/A2/GL3/rejection.png)显示字节限制，[4 MiB 降档](../../../../build/I01-D02-T04/A2/GL3/limitDetails.png)仍分别列出请求与实际边长。
- [x] B 已复核通过
- B 复核、回归与注释结论　B2 · 通过。[容量重放](../../../../build/I01-D02-T04/B2/caps.log)中三层设备拒绝四级，准入时余三层，聚光后余两层。四层可准入，零层拒绝深度数组。1024、32 MiB 下点灯需六余三，4 MiB 降至 512。另核对边长 511、255，单独超过引擎 16 层，以及设备、引擎与字节同时超限。切换过滤复用原计划，没有新增脏区域。补注末次评估与整轮结果的区别，保留冻结设备输入的说明。

<a id="cr-007"></a>
### CR-007 [P2] 视口未采样时查不到最近接受的 AA、调色和显示配置

- **位置与依据**　[Workspace.cpp](../../../../Editor/Panels/Workspace.cpp) 的 `DrawRenderGroup`、`DrawOutputReceipt` 与 [Viewport.cpp](../../../../Editor/Viewport/Viewport.cpp) 的 `DrawDisplayStatus`。[视口规格](../../../specs/editor-viewport-output/spec.md)和[设置对照增量](specs/editor-diagnostics/spec.md)要求分列请求、本次采样、最近接受的配置及来源。
- **触发与影响**　Vulkan 加载 Effects，进入 Render > Imaging。[关闭视口前](../../../../build/I01-D02-T04/B1/TimedHidden2/active.png)为 Forward、FXAA、对比度 1.1、饱和度 0.8。关掉 Viewport 后[重置调色](../../../../build/I01-D02-T04/B1/TimedHidden2/neutral.png)，本次采样区正确显示 `Viewport is not sampled`。但[展开的历史回执](../../../../build/I01-D02-T04/B1/TimedHidden2/receipt.png)仅列票据 422、模式、身份与曝光。用户无法核对旧调色、AA、显示 profile 和两种尺寸。[分项回执](../../../../build/I01-D02-T04/B1/TimedHidden2/stdout.txt)仍有 422 的图像布局。两次撤销后[恢复](../../../../build/I01-D02-T04/B1/TimedHidden2/restored.png)的 602×556 视口与原图逐像素一致。
- **修正与复验**　在最近接受详情中按原场景、View 和票据给出对应配置，独立保留实际采样区的候选、旧图、测试图及占位语义。复走隐藏时改调色及 AA、恢复采样、切入诊断和返回受光。首次无记录明示未确认，不能从新请求回填旧票据。
- [x] A 已整改并自检
- A 修正与证据　A2 · 成立。将[显示说明](../../../../Editor/Viewport/Viewport.cpp)提取给两个入口共用。合成器传本次绑定的图，属性页传原票据的 RenderedScene。Vulkan [隐藏后改 AA 与调色](../../../../build/I01-D02-T04/A2/TimedReceipt3/aaOff.png)，[票据 436](../../../../build/I01-D02-T04/A2/TimedReceipt3/receipt.png)仍为 Forward、FXAA、ACES、两种尺寸均 602×556、对比度 1.1、饱和度 0.8。[诊断](../../../../build/I01-D02-T04/A2/TimedReceipt3/diagnosticReceipt.png)另列 AA None 和调色旁路。[恢复受光](../../../../build/I01-D02-T04/A2/TimedReceipt3/recovered.png)与原视口逐像素一致。测试图、无历史和占位仍按各自身份判断。
- [x] B 已复核通过
- B 复核、回归与注释结论　B2 · 通过。OpenGL [隐藏后关闭 AA 并重置调色](../../../../build/I01-D02-T04/B2/TimedReceipt/aaOff.png)显示未采样，[原票据 399](../../../../build/I01-D02-T04/B2/TimedReceipt/receipt.png)仍为 Forward、FXAA、Filament ACES、对比度 1.1、饱和度 0.8，渲染及输出均为 602×556，与[原布局](../../../../build/I01-D02-T04/B2/TimedReceipt/stdout.txt)相符。[诊断票据 662](../../../../build/I01-D02-T04/B2/TimedReceipt/diagnosticReceipt.png)显示 Base Color、AA None 和调色旁路。[撤销后](../../../../build/I01-D02-T04/B2/TimedReceipt/restored.png)及[返回受光](../../../../build/I01-D02-T04/B2/TimedReceipt/recovered.png)的视口与[原图](../../../../build/I01-D02-T04/B2/TimedReceipt/active.png)逐像素一致。补注两处显示说明各自的画幅来源。

## B 的注释覆盖

| 文件或模块 | 职责与接口合同 | 流程、失败状态与剩余缺口 |
|---|---|---|
| PanelUi.cpp / .hpp | 核对文字预览、窄栏及控件身份。补写 Report 的容器可见性与 BeginChild 配对 | 固定占位与弹层独立滚动。可见性只决定需求，不能证明已经交换 |
| Workspace.cpp / .hpp | 核对两窗四页、意图、只读条件及页内状态。补写定位时机、输入身份、滚动与显示区域借用 | 对象区退出会取消未完成操作。跨布局失效及接受配置待 CR-001、007 整改后再核 |
| ScenePanels.cpp / .hpp | 核对局部变换、相机 ID、投影、EV100、mm 与 m。修正同值确认说明，补历史相机来源 | 保留原票据，退役句柄不解析成替代相机。复核 CR-001、002 时回查导航和曝光 |
| PhysicalInspector.cpp / .hpp | 核对灯、材质、贴图、环境、介质全部分支。补写来源作用域、路径交接、取消与对象退出后的回执 | 区分 CPU 版本和画面接受。CR-001 至 003 整改后回查全局草稿及合法转字段 |
| ShadowInspection.cpp / .hpp | 补写调用前提、分页、可见需求、相机匹配、层索引和接触票据 | 当前计划与上次普通受光分开解释。缺席、关闭及设备限额说明随 CR-004 至 006 复核 |
| Editor/Session/Diagnostics.hpp、FrameStatistics.hpp | 补写六行加一选灯的有效前缀、可见性、子视图次序及物理表的证明范围 | 无需求、无行与有行未入可见集有别。历史层表只保留绑定身份 |
| Runtime/Frame.cpp、FrameStatistics.cpp / .hpp | 核对完整候选、重建、提交、交换与查询退休。补写主路准入、复制寿命、索引映射和空查询替换 | 对照正常色、退回基础受光、阴影诊断与附加路。保留失败前缀与安全 UI 的原边界 |
| Editor/CMakeLists.txt、Runtime/Runtime.md 及变更文档 | 通读目标归属、安装指南、架构、计划、交接与 change 八件。已有目标说明保留，核对实际字段、安装副本和保存界限 | 未改构建、指南或主规格。整改时核对逐灯状态和配置名称与入口仍相符 |

<a id="b1-result"></a>
## B 的验收

- **版本与处置**　B1 仅完成首审，CR-001 至 CR-007 全部开放。A 按原编号处理并自检，保留 B 注释及 A1/B1 证据，登记新候选、受影响的回归和复核建议。只勾 A 项。
- **代码正确性**　未通过。优先处理[失效交互](#cr-001)和[粘贴误写](#cr-002)。随后复查[来源草稿](#cr-003)、[灯身份](#cr-004)、[可见准备](#cr-005)、[设备限额](#cr-006)和[接受配置](#cr-007)。本轮没有行为修正。
- **注释可读性**　已通读本轮涉及的完整文件并补注。L0 对照 A1，15 份 C++ 除整行说明和字段尾注外一致，147 条预处理指令相同，无宏续行、行号指令或跨行注释风险。整改后的行为和说明仍须在同一候选上分别复核，本轮两项均未签收。
- **流程核对**　`git diff --check`、`git diff --cached --check`、未跟踪文件行尾与冲突标记检查通过。14 份文档的 576 个本地链接中有 211 个带锚点，均可定位。活动 change 单独严格校验通过，`openspec validate --all --strict --no-interactive` 为 58/58。仅勾选 6.1、6.2。

<a id="b2-coverage"></a>
### B2 · 整改后的注释覆盖

沿用 B1 已通读的未变内容，对照留底复核 18 份变动输入在完整文件中的上下文，通读新增范围七件并检查直接消费者。上方首审表中的待核项均已完成。

| 文件或模块 | 本轮复核与补写 |
|---|---|
| ConfirmNumber.hpp、PanelUi.cpp / .hpp、ObjectFields.cpp | 核对原始 UTF-8、替换选区、回调恢复和合法重试。补写容量余量、确认与解析、对象转字段和全局失活后的拒绝状态 |
| Workspace.cpp / .hpp、EditorSession.cpp、ScenePanels.cpp | 补写两窗冻结换代、Shot 取景切换及撤销顺序。核对相机显示单位、同值确认、只读和取消说明，保留历史与来源合同 |
| PhysicalInspector.cpp / .hpp | 补写安装来源、用途和介质的分组代号。核对异步发布只影响相关控件，来源状态和原请求仍按操作身份解释 |
| ShadowPlan.cpp / .hpp、ShadowInspection.cpp | 补写拒绝时布局与已用区域、灯修订和缺席证据的限制，修正头文件标点。逐灯可见性、逻辑分配与物理查询说明一致 |
| Editor/Session/FrameStatistics.hpp、Runtime/FrameStatistics.cpp | 核对有界前缀、同灯去重、原始限制与整轮统计的复制。补写设备能力来源，保留普通受光空查询替换和诊断隔离说明 |
| Viewport.cpp / .hpp、Runtime/Runtime.md | 补写场景色和测试图的尺寸来源。沿 UI 合成与 View 历史核对配置、票据、旁路和未采样说明。核对安装指南与实际入口、措辞和保存范围一致 |

<a id="b2-result"></a>
### B2 · 最终双项签收

2026-12-29 · Agent-B 复核 [I01-D02-T04](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t04)。两项均签收[同一版本](#b2-inputs) `a349b3091ea26e1cb655d71dc75a7b40d2113d578ed115c8a451c1bd5c2f7970`。

- **代码正确性已签收。** CR-001 至 CR-007 全部复核通过，撤回 0，未发现新的正式问题。覆盖四页输入归属、请求与历史、异步来源、逐灯规划与普通受光、画面配置和随包指南。依据 [B2 独立回放和匹配复用](#b2-checks)，限所列配置和范围。无待补证项。
- **注释可读性已签收。** [本轮覆盖](#b2-coverage)无剩余缺口。[L0](../../../../build/I01-D02-T04/B2/l0.py)确认相对 A2 仅增加 16 行说明并改写 5 行，13 份文件的非注释行逐字节一致，138 条预处理指令一致，无宏续行、行号、跨行注释或原始字符串歧义。B 未改行为、资产或构建输入。
- **交接核对。** `git diff --check`、`git diff --cached --check` 和 10 件未跟踪输入的行尾及冲突标记检查通过。[文档复算](../../../../build/I01-D02-T04/B2/check_docs.py)核对 14 份文档的 726 条本地链接和 237 个锚点，保留 A1、B1、A2 交接及原问题描述。活动 change 单项严格校验通过，全量严格校验 58/58。
- **交回 A。** 只勾选七项 B 复核和 [7.2、7.3](tasks.md#b2)。下一步由 A 核对签收输入，匹配后执行第 8 组。产品或构建输入如有变化，保留现场交 B 复核受影响部分。

A 将最终验证记入 change tasks，按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)留存签收记录后复位。
