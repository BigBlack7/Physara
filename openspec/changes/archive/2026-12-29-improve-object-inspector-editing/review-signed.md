# Code Review

[当前工作](../../../../Docs/Iteration.md#current-stage) · [审查规范](../../../../.agents/skills/physara-review/SKILL.md) · [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) · [调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)

<a id="handoff"></a>
## 本轮交接

| 项目 | 记录 |
|---|---|
| 状态、轮次与下一责任人 | 2026-12-28 · **[B4 已分别签收代码正确性与注释可读性](#b4-result)**。CR-001 至 CR-009 全部通过，无撤回。待维护者调度 A 核对签收输入并执行 8.1、8.2，未归档 |
| 完整任务编号、change 与审查边界 | [I01-D02-T03](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t03) · [improve-object-inspector-editing](proposal.md) · [设计](design.md) · [输入](specs/editor-session-input/spec.md) · [领域](specs/editor-domain-edits/spec.md)。对象页和试用 11，不含全局分页、资产选择器或新渲染能力 |
| A / B 会话及候选版本 | Agent-A · A1 → Agent-B · B1 → Agent-A · [A2](../../../../build/I01-D02-T03/A2/inputs.json)（`8d85ffd8e91e`）→ Agent-B · [B2 补注和回执](../../../../build/I01-D02-T03/B2/review-inputs.json) → Agent-A · [A3](../../../../build/I01-D02-T03/A3/inputs.json)（`100026f4caff`）→ Agent-B · [B3 补注和回执](../../../../build/I01-D02-T03/B3/review-inputs.json) → Agent-A · [A4](../../../../build/I01-D02-T03/A4/inputs.json)（`6f8f3e6a247f`）→ Agent-B · [B4 签收输入](../../../../build/I01-D02-T03/B4/signed-inputs.json)（`33bf74584ae8`）。分支 `v2.0`，基准 `113e57a3e1ea4823739e54235c3d944718bf2ec8`，[A1 实际输入](../../../../build/I01-D02-T03/A1/inputs.json) · [差异范围](#a1-inputs) · [B1 补注及证据身份](../../../../build/I01-D02-T03/B1/review-inputs.json) |
| A 建议的审查档位 | A4 复核建议 **X · GPT-6.3 Astra · max**。P1 跨字段重置需核对正反向移焦、取消与两笔历史。还需构造两次布局之间的条件失效和恢复，区分真正过期的操作与仍可用的邻项，追到保存和重做分支。A1 至 A3 同为 X 档建议 |
| B 实际审查配置 | B1 首审、B2 至 B4 复核均为 Agent-B · Codex。实际档位、具体模型及推理级别待确认。A 的 X 档建议单列 |
| 检查入口、覆盖与限制 | [B4 覆盖和限制](#b4) · [B4 补注](#b4-annotation) · [签收结论](#b4-result) · [A4 复查入口](#a4-checks) · [B3 至 A4](../../../../build/I01-D02-T03/A4/b3-to-a4.diff) · [B3 实跑与限制](#b3) · [B3 补注](#b3-annotation) · [A3 复查入口](#a3-checks) · [B2 至 A3](../../../../build/I01-D02-T03/A3/b2-to-a3.diff) · [B2 实跑与限制](#b2) · [A2 复查入口](#a2-checks) · [相对 B1 差异](../../../../build/I01-D02-T03/A2/b1-to-a2.diff) · [A1 自检](tasks.md#a1) · [复查入口](#a1-checks) · [A1 证据清单](../../../../build/I01-D02-T03/A1/evidence.json) · [B1 实跑与限制](#b1-checks) |

<a id="b4"></a>
## B4 · A4 独立复核

**通过。** [CR-005](#cr-005) 的旧操作在字段失效又恢复后不再写入，[CR-009](#cr-009) 的跨字段重置能按先后顺序撤销。其余七项回归通过。本轮未新增正式问题，无误报撤回。

### 版本与复查

- [I01-D02-T03](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t03) 对象页与[试用 11](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)，前置 T02 已归档，change 为 `improve-object-inspector-editing`。核对[交接](#a4-inputs)、分支 `v2.0`、HEAD `113e57a3e1ea4823739e54235c3d944718bf2ec8`、暂存 0、未暂存 19、未跟踪 8 项，含两个未跟踪对象控件文件和六份 change 工件。补注前按[独立脚本](../../../../build/I01-D02-T03/B4/freeze.py)核对 2,037 份产品与构建输入和 16 份产品差异副本。[B4 起点](../../../../build/I01-D02-T03/B4/baseline.json)与 A4 的 `6f8f3e6a247f1226fe5d78725aab21d4142dea937cc3da845ba63a20f3324893` 一致，相对 B3 仅三个文件变化。
- 补注前运行 [A4 检查](#a4-checks)，补注后用 `python -X utf8 -B build/I01-D02-T03/A4/check.py --receipts` 复算原记录。核实 1,139 份回执与相关输入、438 份安装文件和 B3 的 87 份证据。原 17 组受控检查、6 个窗口 82 张截图及双端各 3 帧 ready 属于 A4。设备身份沿用同程序的 RTX 4080 Laptop 采样，两端均无回退。
- B4 使用独立副本和设置目录，沿用已核对的 A4 Release 程序、库、资源和 6 份夹具。程序 SHA-256 为 `ba917301b3f92697f0860b8c9a436ff56df31e20b9126239a211bc2bf6c511ce`。仓库根运行 `python -X utf8 -B build/I01-D02-T03/B4/audit.py` 复查源码与[106 份记录](../../../../build/I01-D02-T03/B4/review-inputs.json)，清单 SHA-256 为 `86ecbe2a24721a696b064a21300a7eb1a07723b0011754d8c5c412eb7dd57f0a`。另用 `python -X utf8 -B build/I01-D02-T03/B4/panel.py` 复算[窄栏 25 份记录](../../../../build/I01-D02-T03/B4/narrow-inputs.json)，清单 SHA-256 为 `a01eaa5616a8288494fe663c2b2b5e3d65ed2c91da1171b44d1e2554de0b8e08`。

### 独立实跑与限制

1. [编译](../../../../build/I01-D02-T03/B4/compile.ps1)和[回放](../../../../build/I01-D02-T03/B4/test.ps1)使用 MSVC x64、C++20、/O2、/MT、NDEBUG。原样重编 B3 的 11 组，另加[条件切换](../../../../build/I01-D02-T03/B4/gate.cpp)、[同槽字段](../../../../build/I01-D02-T03/B4/scope.cpp)、[交接途中失效](../../../../build/I01-D02-T03/B4/overlap.cpp)，共 14 组。除核对退出和前提，另读实际记录、版本、重做分支和序列化值。新增组及原失败值见 CR-005、CR-009。
2. [实窗操作](../../../../build/I01-D02-T03/B4/review.py)与[窄栏](../../../../build/I01-D02-T03/B4/narrow.py)均使用 1280×720、96 DPI、Physical Lighting / Forward。三个窗口均退出 0，共 61 张截图。正反两条路线与 A4 交换后端，逐条核对保存的 v1 字节一致。按选择、原值、草稿、按下、释放、两次撤销和重做、保存与重开各取 11 个 602×556 视口对照点，正向最大差 1 个 8 位码值，反向为 0。三组各自保存与重开视口逐字节一致。
3. 试用 11 在 OpenGL 收窄 Inspector 后，[直接移焦](../../../../build/I01-D02-T03/B4/Narrow/transfer.png)保留 0.85。[重置](../../../../build/I01-D02-T03/B4/Narrow/reset.png)和两次重放仍可达。深处滚动后[切灯](../../../../build/I01-D02-T03/B4/Narrow/lamp.png)再[切回](../../../../build/I01-D02-T03/B4/Narrow/returned.png)能看到对象标题。另输入 0.99 不确认，改选 [Matte dielectric](../../../../build/I01-D02-T03/B4/Narrow/other.png) 后[返回](../../../../build/I01-D02-T03/B4/Narrow/noCarry.png)仍是 0.68，文件与默认宽度反向组相同。窄栏[按住](../../../../build/I01-D02-T03/B4/Narrow/down.png)与第一次撤销的视口差异恰在提示框覆盖处（x 951–1011，y 584–617），球体区域一致。保存与重开比较完整的 762×556 视口。
4. 两次布局间的编辑和重放使用公开会话入口。失焦和暂停用事件注入，粘贴用进程内回调，未据此推断原生系统快捷键和剪贴板行为。未另建产品，未重跑 Debug、跨屏 DPI、其它设备、全部材质组合或所有异步排列，不作性能结论。未变化的多槽、文档与渲染消费者沿用前轮审读和对应证据。

<a id="a4-inputs"></a>
## A4 · 整改候选

2026-12-28 · [B3 退回](#b3)的两项均成立。按 [CR-005](#cr-005) 处理两次布局之间失去资格的输入，按 [CR-009](#cr-009) 处理鼠标按下重置时的移焦。其余七项保留 B3 结论。见[退回时问题单](../../../../build/I01-D02-T03/A4/before-review.md)和[原任务记录](../../../../build/I01-D02-T03/A4/before-tasks.md)。

- 分支 `v2.0`，基准 `113e57a3e1ea4823739e54235c3d944718bf2ec8`。[候选清单](../../../../build/I01-D02-T03/A4/inputs.json)核对 2,037 份产品与构建输入，`sourceId` 为 `6f8f3e6a247f1226fe5d78725aab21d4142dea937cc3da845ba63a20f3324893`。清单 SHA-256 为 `c1ce08ff625b2004e0a38262d41d6819b05532222231eaf86e4309959e2e65fc`。
- 相对基准的[路径范围](#a1-inputs)未变。暂存 0，未暂存 19 份（产品与构建 14、文档 5），未跟踪 8 份（[ObjectFields.hpp](../../../../Editor/Panels/ObjectFields.hpp)、[ObjectFields.cpp](../../../../Editor/Panels/ObjectFields.cpp)及本 change 六份工件）。[B3 补注后](#b3-annotation)只有上述两份对象控件文件和 [PhysicalInspector.cpp](../../../../Editor/Panels/PhysicalInspector.cpp) 的产品内容变化。对照 [B3 副本](../../../../build/I01-D02-T03/A4/b3/)、[A4 副本](../../../../build/I01-D02-T03/A4/product/)及[三份差异](../../../../build/I01-D02-T03/A4/b3-to-a4.diff)，保留 B3 的 25 行补注和历轮证据。未改构建输入、主规格或验收范围。
- 复核请从 [EditorSession](../../../../Editor/Session/EditorSession.cpp) 的编辑、逐笔回放和发布追到 ObserveSceneEdit。比较 [Scene 有效材质](../../../../Engine/Scene/Scene.hpp)与原稀疏成员，注意有效图像与偏移覆盖可以分别缺席。鼠标移焦从 Text 和 ResetButton 追到 End，再核对封存后的 CanApplyButton、[来源申请](../../../../Editor/Commands/PhysicalEdits.cpp)、[两笔历史](../../../../Editor/Commands/EditHistory.cpp)与 [v1 写出](../../../../Editor/Session/SceneDocumentWrite.cpp)。

<a id="a4-checks"></a>
### A4 · 复查入口与限制

仓库根运行 `python -X utf8 -B build/I01-D02-T03/A4/check.py` 核对分支、原始输入、[相对 B3 差异](../../../../build/I01-D02-T03/A4/delta.py)、[1,139 份回执及相关输入](../../../../build/I01-D02-T03/A4/evidence.json)和[画面对照](../../../../build/I01-D02-T03/A4/observations.json)。补注后用 `--receipts` 复算原记录，另查实际差异。复跑另用独立目录。另有[文档与勾选检查](../../../../build/I01-D02-T03/A4/links.py)和 [A4 任务记录](tasks.md#a4)。

- [配置](../../../../build/I01-D02-T03/A4/configure.log) · [Release 构建](../../../../build/I01-D02-T03/A4/build2.log) · [安装](../../../../build/I01-D02-T03/A4/install-package.log) · [操作副本](../../../../build/I01-D02-T03/A4/candidate/bin/Release/Physara.exe)。三处程序 SHA-256 均为 `ba917301b3f92697f0860b8c9a436ff56df31e20b9126239a211bc2bf6c511ce`。438 份安装文件相对 A3 仅程序变化。RTX 4080 Laptop 上 [OpenGL](../../../../build/I01-D02-T03/A4/sample-opengl.json) 及 [Vulkan](../../../../build/I01-D02-T03/A4/sample-vulkan.json) 各采 3 帧均 ready，无回退。只用于身份与可运行性核对。
- [实窗操作](../../../../build/I01-D02-T03/A4/review.py)使用 Win32 x64 Release、1280×720、96 DPI、Physical Lighting / Forward。OpenGL [正向](../../../../build/I01-D02-T03/A4/Forward/actions.json)、[取消与纠错](../../../../build/I01-D02-T03/A4/Limits/actions.json)、[选色](../../../../build/I01-D02-T03/A4/Controls/actions.json)、[贴图](../../../../build/I01-D02-T03/A4/Texture/actions.json)，Vulkan [反向](../../../../build/I01-D02-T03/A4/Reverse/actions.json)、[MASK](../../../../build/I01-D02-T03/A4/Mask/actions.json)。6 个窗口退出 0，82 张截图。每组核对另存的 v1 和重开的 602×556 视口，组内保存与重开像素一致。另查按下、释放、两次撤销与两次重做的读数和画面。
- [受控输入](../../../../build/I01-D02-T03/A4/compile.ps1)链接同次 Release 库，17 组通过。两次布局间的修改、重放与迟到释放采用公开会话入口和受控 ImGui 输入。系统失焦由事件注入，粘贴用进程内回调。未把这些记录当作原生系统快捷键或剪贴板覆盖。本轮未重跑跨屏 DPI、Debug、其它设备、全路径图像对照或所有异步排列。

<a id="b3"></a>
## B3 · A3 独立复核

**退回整改。** [CR-008](#cr-008) 通过，保留 CR-001 至 CR-004、CR-006、CR-007 的通过结论。原 [CR-005](#cr-005) 中直接改值、同值覆盖、重放和同源重新申请的反例均已通过。但决定控件是否可用的条件在两次布局之间消失又恢复时，旧操作仍能写入。新增 [CR-009](#cr-009)，鼠标转到另一字段的重置按钮会丢失合法输入。无撤回。

- **候选与实际差异**　当前 I01-D02-T03，前置 T02 已归档，活动 change 为 `improve-object-inspector-editing`。[A3](#a3-inputs) 的分支、基准、暂存 0、未暂存 19 和未跟踪 8 项吻合。按[独立核对脚本](../../../../build/I01-D02-T03/B3/freeze.py)逐字节核对 2,037 份产品与构建输入，复查 16 份产品副本及 B2 后变动的 8 份 C++ 文件。补注前运行 A3 的 check.py，核对 1,096 份回执及相关输入、438 份安装文件和 B2 的 108 份记录。保留[补注前状态](../../../../build/I01-D02-T03/B3/baseline.json)及历史材料。
- **窗口实跑**　复制已核实的 A3 安装包与 6 份夹具，独立设置目录和场景，程序 SHA-256 为 `f9824b6ffcdf9ff1bd4724b175c20e58fe557b2c186298ec3c90060b28f7a11a`。[窗口驱动](../../../../build/I01-D02-T03/B3/review.py)运行 Win32 x64 Release、1280×720、96 DPI、Physical Lighting / Forward。[Vulkan 旋转](../../../../build/I01-D02-T03/B3/Angles/actions.json) 14 张、[OpenGL 字段交接](../../../../build/I01-D02-T03/B3/Controls/actions.json) 19 张，两窗口均退出 0。各自保存与重开后的 602×556 视口逐字节一致。检查输入框时单独区分焦点选区与实际读数。
- **独立会话**　[编译](../../../../build/I01-D02-T03/B3/compile.ps1)使用 MSVC x64、C++20、/O2、/MT、NDEBUG 和 A3 Release 库。按[入口](../../../../build/I01-D02-T03/B3/test.ps1)运行 11 组。B2 的 session、resource、more、cycles 和 targets 原样重编，held 仅适配新的字段绑定和操作号。另测 [MASK](../../../../build/I01-D02-T03/B3/qualify.cpp)、[UV](../../../../build/I01-D02-T03/B3/uv.cpp)、[跨字段重置](../../../../build/I01-D02-T03/B3/transfer.cpp)、[旋转换算](../../../../build/I01-D02-T03/B3/precision.cpp)和[相邻输入](../../../../build/I01-D02-T03/B3/adjacent.cpp)。首次定位阈值时未命中，已按实际布局校正坐标。正式记录核对激活、原值和对照操作。
- **已通过项的回归**　[CR-001](#cr-001) 在 OpenGL 从 alpha 0.37 直点中灰，撤销一次保留 alpha，再撤销恢复原色，重做并[重开](../../../../build/I01-D02-T03/B3/candidate/bin/Release/Assets/Scenes/Controls.scene.json)得线性灰 0.21404114、alpha 0.37。[原会话](../../../../build/I01-D02-T03/B3/session.log)及[边界](../../../../build/I01-D02-T03/B3/more.log)复验 CR-002 越界首样时重放与导入等待、CR-003 数值粘贴、CR-004 换轴与外部替换、CR-006 聚光锥角。另查[路径粘贴及图像合并](../../../../build/I01-D02-T03/B3/resource.log)、[反向选色及多字节边界](../../../../build/I01-D02-T03/B3/held.log)。[CR-007 与相邻项](../../../../build/I01-D02-T03/B3/adjacent.log)复验 Unlit 单项清除、重放、按住时替换及同源实例隔离。原字段被替换再恢复会关闭 Alpha 下拉。只改邻项和普通保存不夺取焦点，[保存时粗糙度](../../../../build/I01-D02-T03/B3/candidate/bin/Release/Assets/Scenes/Still.scene.json)仍为 0.47，之后确认才写 0.71。
- **复查与限制**　仓库根运行 `python -X utf8 -B build/I01-D02-T03/B3/audit.py`，复算[87 份 B3 证据](../../../../build/I01-D02-T03/B3/review-inputs.json)、画面、v1 和补注。脚本同时核对已复现的失败，成功退出仅表示记录吻合。补注后用 A3 的 `check.py --receipts` 复查原证据。两次布局间用公开会话入口控制编辑与重放，同源重新申请用控件与资产服务，粘贴用进程内回调。未据此推断原生快捷键穿透。沿用 A3 同程序的双端设备采样与其余窗口回执，未另建产品、重做全路径画面对比或覆盖系统剪贴板、跨屏 DPI、Debug、其他设备及全部异步时序。

**交接核验**　OpenSpec 单项及全量严格校验通过 1/1、58/58，差异检查无异常。[文档和勾选检查](../../../../build/I01-D02-T03/B3/links.py)核对 11 份文档、未跟踪文本、原 A 栏和历史结论。只新增 CR-008 的 B 复核勾选，任务仍为 19/23。

<a id="a3-inputs"></a>
## A3 · 整改候选

2026-12-28 · 按 [B2 退回](#b2)复查，两项均成立。A2 逐帧比较只覆盖了部分失效场景。[CR-005](#cr-005)沿原号追加，[CR-008](#cr-008)单独记录四元数转换。其余六项保留 B2 结论。B1、B2 的注释和历史回执均保留，B 仍需独立核对本次差异与说明。

- 分支 `v2.0`，基准 `113e57a3e1ea4823739e54235c3d944718bf2ec8`。[原始输入清单](../../../../build/I01-D02-T03/A3/inputs.json)登记 2,037 份，`sourceId` 为 `100026f4caff132ad823cede77b0b47e03cd5d6bdb5deaed71d62642d68f1acb`。清单 SHA-256 为 `cbb952f4f15f68b691a30c2c73169cc22011b0e7215fca8b70e9c8d60273e598`。
- 相对基准的[路径范围](#a1-inputs)不变。`git diff --cached` 为空，`git diff` 涉及 19 份，含产品及构建 14 份、文档 5 份。`git status --short -uall` 另有 8 份未跟踪，含 [ObjectFields.hpp](../../../../Editor/Panels/ObjectFields.hpp)、[ObjectFields.cpp](../../../../Editor/Panels/ObjectFields.cpp)及本 change 六份工件。工作树原始字节为准。
- 相对 [B2 补注后](#b2-annotation)，仅 `Editor/Commands/PhysicalEdits.{hpp,cpp}`、`Editor/Panels/ObjectFields.{hpp,cpp}`、`Editor/Panels/{PhysicalInspector,ScenePanels}.cpp`、`Editor/Panels/Workspace.hpp` 和 `Editor/Session/EditorSession.cpp` 有变化。见 [B2 到 A3 差异](../../../../build/I01-D02-T03/A3/b2-to-a3.diff)、[B2 起点副本](../../../../build/I01-D02-T03/A3/b2/)和 [A3 产品副本](../../../../build/I01-D02-T03/A3/product/)。两次补注分别新增的 89 行和 22 行说明都在。本轮未改变构建、依赖、随包指南或已采纳规格。
- 复核请沿 [EditorSession](../../../../Editor/Session/EditorSession.cpp) 的 EditScene、ApplyEdits 和 AdvanceSceneDocument 追到 [对象控件](../../../../Editor/Panels/ObjectFields.cpp)的失效记录及[实体属性和覆盖](../../../../Engine/Scene/Scene.hpp)。再查[物理面板](../../../../Editor/Panels/PhysicalInspector.cpp)的分量、按钮、弹层和释放，区分[来源意图](../../../../Editor/Commands/PhysicalEdits.cpp)与[资产服务](../../../../Engine/Asset/AssetManager.cpp)允许复用的加载请求。旋转追到 [LocalEdit](../../../../Editor/Panels/ScenePanels.cpp)、[历史](../../../../Editor/Commands/EditHistory.cpp)和 [v1 写出](../../../../Editor/Session/SceneDocumentWrite.cpp)，核对只读查看、可表示输入和无效输入。

<a id="a3-checks"></a>
### A3 · 复查入口与限制

从仓库根运行 `python -X utf8 -B build/I01-D02-T03/A3/check.py`，核对分支、产品输入、[差异与历史](../../../../build/I01-D02-T03/A3/delta.py)、[证据身份](../../../../build/I01-D02-T03/A3/evidence.json)与[实际结果](../../../../build/I01-D02-T03/A3/observations.json)。补注后用 `--receipts` 仅复算原记录，另查实际差异。复跑使用独立目录和场景副本。[A3 测试步骤](tasks.md#a3)与[退回时原始问题单](../../../../build/I01-D02-T03/A3/before-review.md)分别用于复测和历史比对。

- [配置](../../../../build/I01-D02-T03/A3/configure.log) · [Release 构建](../../../../build/I01-D02-T03/A3/build3.log) · [干净安装](../../../../build/I01-D02-T03/A3/install-package.log) · [操作副本](../../../../build/I01-D02-T03/A3/candidate/bin/Release/Physara.exe)。三处程序 SHA-256 均为 `f9824b6ffcdf9ff1bd4724b175c20e58fe557b2c186298ec3c90060b28f7a11a`。438 份安装文件相对 A2 仅程序不同。
- [编译入口](../../../../build/I01-D02-T03/A3/compile.ps1)链接本轮 Release 库。两项重点检查见下方原编号。另复跑 [B2 邻近输入](../../../../build/I01-D02-T03/A3/moreFinal.log)、[会话](../../../../build/I01-D02-T03/A3/sessionFinal.log)、[同批中断](../../../../build/I01-D02-T03/A3/edgesFinal.log)、[领域与保存](../../../../build/I01-D02-T03/A3/probeFinal.log)、[图像发布](../../../../build/I01-D02-T03/A3/resourceFinal.log)。共 9 组，断言全部通过。
- [窗口操作](../../../../build/I01-D02-T03/A3/review.py)使用 Win32 x64 Release、1280×720、96 DPI、Physical Lighting / Forward。OpenGL 覆盖旋转下溢、选色、Unlit 与贴图，Vulkan 覆盖多轴交接。五个窗口均退出 0，79 张截图，五组保存和重开视口各自逐字节一致。[OpenGL](../../../../build/I01-D02-T03/A3/sample-opengl.json) 和 [Vulkan](../../../../build/I01-D02-T03/A3/sample-vulkan.json) 固定采样各 3 帧 ready，均为 RTX 4080 Laptop GPU，无回退。
- 两次布局之间的修改、请求重用、迟到输入和剪贴板采用受控会话、ImGui 或领域回放。未据此推断原生快捷键穿透。未操作系统剪贴板，未覆盖其它设备、跨屏 DPI、Debug、所有材质组合和异步时序。两端分项实跑，未重做 A2 两端共同路径的 19 处对比，不作性能结论。

<a id="b2"></a>
## B2 · A2 独立复核

**退回整改。** CR-001 至 CR-004、CR-006、CR-007 复核通过。CR-005 的原例已通过，但字段在两次布局之间失效又恢复、继承值被同值覆盖或离散控件的目标被替换时，旧操作仍会错写。聚光内锥的原例通过，另在本地旋转的四元数转换中发现 CR-008。无误报撤回。

- **核对版本**　按[本轮 A2 交接](#a2-inputs)复查当前 T、前置、change 与工作树。分支、HEAD、暂存 0、未暂存 19、未跟踪 8 一致，含 ObjectFields 两文件。逐字节核对 2,037 份输入、10 份相对 B1 的产品差异及 A2 的 1,088 份回执和相关输入。[B2 起点](../../../../build/I01-D02-T03/B2/baseline.json)记录补注前的差异摘要。A2 的 438 份安装文件、程序、Release 库、着色包、资产和指南均已核对。原双端 19 处画面对照和设备报告仅按 A2 回执复算，B1 的 68 份原证据保留。
- **独立实跑**　按 A2 清单复制已核实的安装包与夹具到 B2，使用相同的 `a43955917fc2…` 程序，另设项目、场景及布局。Win32 x64 Release、1280×720、96 DPI、Physical Lighting / Forward。[窗口脚本](../../../../build/I01-D02-T03/B2/review.py)实跑 OpenGL 的 [Colors](../../../../build/I01-D02-T03/B2/Colors/actions.json)、[Unlit](../../../../build/I01-D02-T03/B2/Unlit/actions.json)、[Tiny](../../../../build/I01-D02-T03/B2/Tiny/actions.json) 及 Vulkan 的 [Axis](../../../../build/I01-D02-T03/B2/Axis/actions.json)。4 个窗口均退出 0，62 张截图，各组另存与重开的 602×556 视口分别逐字节一致。
- **交错输入**　[独立编译](../../../../build/I01-D02-T03/B2/compile.ps1)使用 A2 的 x64 Release 库。原样重编 B1 [会话](../../../../build/I01-D02-T03/B2/session.cpp)和[来源](../../../../build/I01-D02-T03/B2/resource.cpp)，增加[邻近边界](../../../../build/I01-D02-T03/B2/more.cpp)、[两次布局之间的操作](../../../../build/I01-D02-T03/B2/cycles.cpp)、[字段替换](../../../../build/I01-D02-T03/B2/targets.cpp)和[整槽与粘贴](../../../../build/I01-D02-T03/B2/held.cpp)。具体反例和对照见原编号。早期 cycles 夹具只清粗糙度，上一组留下的金属度使下一组空槽前提失败。改为各组开始前清空测试槽，正式结果见 cycles2.log。
- **复查和限制**　仓库根执行 `python -X utf8 -B build/I01-D02-T03/B2/audit.py`，复算当前补注、四组画面、v1 文件及 108 份 B2 证据身份。A2 补注前完整运行 check.py，补注后使用 `--receipts`。审查脚本通过只说明实测可复查。剪贴板用进程内回调，重放与替换用公开会话或控件入口，未改系统剪贴板，未据此推断原生快捷键穿透。未另建产品程序，未做其它设备、跨屏 DPI、Debug、全材质路径或所有异步时序。实际 GPU 身份依据 A2 同程序的双端固定采样，未作性能判断。

- **交接核验**　OpenSpec 严格校验通过 58/58，暂存与未暂存差异检查通过。[文档与勾选核对](../../../../build/I01-D02-T03/B2/links.py)覆盖 11 份文档的本地链接与锚点、未跟踪文本、A 的历史记录和随包指南。仅勾选原问题单中 6 项 B 复核框，change 仍为 19/23。

<a id="a2-inputs"></a>
## A2 · 整改候选与差异

2026-12-28 · 7.1 完成，CR-001 至 CR-007 均有据成立。各项自检见[原编号](#问题与整改)，仅 A 栏更新。B1 退回时的[原始问题单](../../../../build/I01-D02-T03/A2/before-review.md)用于字节核对，阅读以本页为准。A1 与 B1 的测试材料留在各自目录。

- 基准、工作树路径和暂存状态沿用 [A1 范围](#a1-inputs)。`git diff --cached` 为空，`git diff` 有 19 份，`git status --short -uall` 另有 8 份未跟踪。未跟踪产品是 [ObjectFields.cpp](../../../../Editor/Panels/ObjectFields.cpp) 和[头文件](../../../../Editor/Panels/ObjectFields.hpp)，其它 6 份为本 change。产品与构建共 16 份，另列的 5 份文档仍按原路径核对。主规格和构建依赖未变。
- [原始输入](../../../../build/I01-D02-T03/A2/inputs.json)共 2,037 份，`sourceId` 为 `8d85ffd8e91e092f0443067ba7866b423c913f246210f4129d7ac777e10cd1ea`。清单 SHA-256 为 `fcaf0990b042f70183f0eadbbb8ef7d585fa766b21da5f042595f543272ce7dd`。以[补注后 B1](#b1-annotation)为起点，仅 10 份产品输入不同。见[逐行差异](../../../../build/I01-D02-T03/A2/b1-to-a2.diff)与[本轮 16 份原始副本](../../../../build/I01-D02-T03/A2/product/)。
- 其中 9 份 C++ 为 `Editor/Commands/{EditHistory,PhysicalEdits}.{hpp,cpp}`、`Editor/Panels/ObjectFields.{hpp,cpp}`、`Editor/Panels/{PhysicalInspector,ScenePanels}.cpp`、`Editor/Session/EditorSession.cpp`。第 10 份是[随包指南](../../../../Runtime/Runtime.md#object-fields)。[差异核对](../../../../build/I01-D02-T03/A2/delta.py)用 A1 冻结副本与 B1 原注释差异还原并比对 B1 文件哈希，89 行新增说明均保留。注释可读性仍由 B 判定。
- 重点复查文字与选择器前后绘制、旋转分支与真实外部替换、原始剪贴板与选区、按下至释放的覆盖及请求身份。沿 [EditorSession](../../../../Editor/Session/EditorSession.cpp) 的 ApplyObject、ReplayEdit、AdvanceSceneDocument 追到 [EditHistory](../../../../Editor/Commands/EditHistory.cpp)、[图像发布](../../../../Editor/Commands/PhysicalEdits.cpp)、[模型导入](../../../../Editor/Session/SceneImport.cpp)和[模型采用](../../../../Editor/Session/AssetBrowser.cpp)。画面与 v1 沿 [A1 消费链](#a1-inputs)核对，不以控件数字代替实际接受结果。

<a id="a2-checks"></a>
### A2 · 复查入口和限制

在仓库根运行 `python -X utf8 -B build/I01-D02-T03/A2/check.py`。先比对实际源码与差异路径，再复算 [1,088 份回执及相关输入](../../../../build/I01-D02-T03/A2/evidence.json)、截图、文件、库和安装输入。B 补注后可用 `--receipts` 只查历史材料，另对照新增差异。复跑用独立目录，不覆盖本轮或前轮证据。

- [构建](../../../../build/I01-D02-T03/A2/build3.log) · [干净安装](../../../../build/I01-D02-T03/A2/install-package.log) · [操作副本](../../../../build/I01-D02-T03/A2/candidate/bin/Release/Physara.exe) · [自检记录](tasks.md#a2)。三处 Release 程序 SHA-256 一致，为 `a43955917fc27a9de18ac46dc9ba12e17a47d90153a7c6e87a89b171f98c3d7e`。核对 438 份安装文件，A1 以来仅程序和指南不同。
- [独立编译入口](../../../../build/I01-D02-T03/A2/compile.ps1)链接本轮库。[会话](../../../../build/I01-D02-T03/A2/sessionFinal.log) 101 项、[来源](../../../../build/I01-D02-T03/A2/resourceFinal.log) 69 项、[反向移焦及整槽](../../../../build/I01-D02-T03/A2/controlsFinal.log) 23 项、[领域与持久化](../../../../build/I01-D02-T03/A2/probeFinal.log)本次 154 项、[同批中断](../../../../build/I01-D02-T03/A2/edgesFinal.log) 27 项通过。计数含前提与轮询，复核看操作和断言。
- [专项脚本](../../../../build/I01-D02-T03/A2/review.py) · [共同路径](../../../../build/I01-D02-T03/A2/native.py) · [窗口与文件对照](../../../../build/I01-D02-T03/A2/observations.json)。Win32 x64 Release，1280×720，96 DPI，Physical Lighting / Forward。五个正式窗口共 101 张截图，均退出 0。OpenGL 和 Vulkan 共同路径 19 处视口逐通道最大差 1 个 8 位码值，文件相同。三组专项的保存和重开视口分别逐字节一致。
- [OpenGL](../../../../build/I01-D02-T03/A2/sample-opengl.json) 与 [Vulkan](../../../../build/I01-D02-T03/A2/sample-vulkan.json) 同程序固定采样各 3 帧 ready，RTX 4080 Laptop GPU，无回退。粘贴通过 ImGui 进程内回调和键盘事件检验，未改系统剪贴板。替换、首样和发布竞态用受控会话或领域入口，不推断原生快捷键穿透。未做 Debug、其它设备、跨屏 DPI、全材质组合、全部异步交错或性能比较。

<a id="a1-inputs"></a>
## A1 · 待审输入

以工作树原始字节为准。[清单](../../../../build/I01-D02-T03/A1/inputs.json)登记 2,037 份输入，`sourceId` 为 `dcb4dc797318cef80e96d7d102c89221fc62833e1d1c471afc282b5aeebd4de0`。覆盖根 CMake、Assets、Editor、Engine、Platform、RHI、Runtime、Shaders、ThirdParty，含安装用文档。交接文档和 OpenSpec 另列。未变更已采纳规格、第三方、依赖或源资产。

- 暂存差异为零。用 `git diff --cached`、`git diff` 和 `git status --short -uall` 对照清单。未暂存 19 份，未跟踪 8 份。以下路径均从仓库根算起。
- 未暂存产品和构建输入 14 份。包括 `Editor/CMakeLists.txt`，`Editor/Commands/{EditHistory,PhysicalEdits}.{hpp,cpp}`，`Editor/Panels/{PhysicalInspector,ScenePanels,Workspace}.{hpp,cpp}`，`Editor/Panels/WorkspaceLayout.cpp`，`Editor/Session/EditorSession.cpp` 和随包发布的 [Runtime/Runtime.md](../../../../Runtime/Runtime.md#object-fields)。
- 未跟踪的产品输入是 [ObjectFields.hpp](../../../../Editor/Panels/ObjectFields.hpp) 与 [ObjectFields.cpp](../../../../Editor/Panels/ObjectFields.cpp)。请纳入完整文件审读、构建与注释覆盖。其余 6 份未跟踪输入为本 change 的 `.openspec.yaml`、proposal、design、tasks 以及两份增量规格。
- 另有 5 份未暂存文档，分别是 [Scene](../../../../Docs/Architecture/Scene.md#edits)、[Build](../../../../Docs/Build.md#scene-files)、[迭代入口](../../../../Docs/Iteration.md#current-stage)、[I01 计划](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t03)与本问题单。

从 [Workspace](../../../../Editor/Panels/Workspace.cpp) 的控件交接到 [EditorSession](../../../../Editor/Session/EditorSession.cpp) 的输入中断与选择，再到 [PhysicalEdits](../../../../Editor/Commands/PhysicalEdits.cpp) 及 [EditHistory](../../../../Editor/Commands/EditHistory.cpp)。直接核对 [Scene 事务](../../../../Engine/Scene/Scene.cpp)、[稀疏求值](../../../../Engine/Scene/SceneMaterial.cpp)、[场景帧](../../../../Engine/Renderer/Prepare/SceneFrame.cpp)、[实际颜色](../../../../Engine/Renderer/View.cpp)、[UI 顶点色](../../../../Shaders/UI/EditorUi.vert)、[文档](../../../../Editor/Session/SceneDocuments.cpp)、[导入](../../../../Editor/Session/SceneImport.cpp)与[换源](../../../../Editor/Session/AssetBrowser.cpp)的目标和寿命。特别检查反向移焦、受限材质、颜色分量、取消后 Redo、已确认请求换对象与未确认草稿换对象的差异。

<a id="a1-checks"></a>
## A1 · 复查入口

从仓库根运行 `python -X utf8 -B build/I01-D02-T03/A1/check.py`。脚本复核产品源身份、已登记文件、截图样点和场景结果。B 补注后可用 `--receipts` 只复算原回执，仍需核对实际差异和新候选。不要重新生成 A 的清单。开发材料只在 `build/I01-D02-T03/A1/`。复跑用独立输出与可写场景副本。

- [Release 构建](../../../../build/I01-D02-T03/A1/build5.log) · [安装](../../../../build/I01-D02-T03/A1/install-candidate.log) · [程序](../../../../build/I01-D02-T03/A1/candidate/bin/Release/Physara.exe) SHA-256 `221758221e476a171b41a817142c3c62d4429beba5b02d52ff2bfd48d49933a6`。清单中安装文件 438 份，与前置基线相差程序及随包指南。
- [领域及控件](../../../../build/I01-D02-T03/A1/probe.log) · [会话中断](../../../../build/I01-D02-T03/A1/edges.log) · [窗口操作](../../../../build/I01-D02-T03/A1/native.py) · [两端画面对照](../../../../build/I01-D02-T03/A1/observations.json)。[原问题](../../../../build/I01-D02-T03/A1/baseline-edit/switch.png) · [转字段](../../../../build/I01-D02-T03/A1/GL5/switch.png) · [拖动中](../../../../build/I01-D02-T03/A1/VK5/preview.png) · [另存重开](../../../../build/I01-D02-T03/A1/VK5/reopened.png)。
- 真实窗口覆盖 Win32 x64 Release，RTX 4080 Laptop GPU，1280×720，100% 缩放。OpenGL 与 Vulkan 各复测主路径，其余专项用 OpenGL 或受控 CPU 输入。未做 Debug、其它设备、跨屏 DPI、全材质全路径笛卡尔积或性能比较。未把 CPU 回放当作 GPU 交付，未把历史验收当作本轮实跑。

<a id="b1"></a>
## B1 · 独立首审

**退回 A。** 3 项 P1、4 项 P2。普通粗糙度转金属度通过，但转入选色器会丢输入或合并两次修改，粘贴可能提交被截短或拼接的内容，首次拖动越界时历史和异步提交仍能进入。另有旋转换轴、旧重置释放、锥角下溢和 Unlit 覆盖可达性问题。逐项整改后需重新交审。

<a id="b1-checks"></a>
### 实跑与限制

- **输入与复用**　核对 T02 归档、工作包、试用 11、设计、两份增量及现行输入、领域、静态场景和 v1 规格。补注前独立比对分支、HEAD、暂存 0、未暂存 19、未跟踪 8 和 2,037 份原始输入，均与 A1 一致。[冻结记录](../../../../build/I01-D02-T03/B1/baseline.json)留存最初 27 份差异的摘要。复算 A1 的 657 份回执及相关输入，核对安装程序与构建程序、Release 库、包、模型、指南、双端设备报告、窄栏与多槽截图和文件。A1 的两端 19 个对照点最大差 1 码值，属于 A1 复查。
- **B1 可见窗口**　从 A1 清单逐文件校验后复制安装包及必要夹具，另设可写项目和布局。沿用 A1 的 Win32 窗口驱动，另写[操作顺序](../../../../build/I01-D02-T03/B1/review.py)。程序为上列 A1 Release，1280×720、96 DPI，Physical Lighting / Forward。实跑 OpenGL [Picker](../../../../build/I01-D02-T03/B1/Picker/actions.json)、[Edges](../../../../build/I01-D02-T03/B1/Edges/actions.json) 与 Vulkan [Rot](../../../../build/I01-D02-T03/B1/Rot/actions.json)，共 39 张客户区截图，均退出 0。每组[保存](../../../../build/I01-D02-T03/B1/Edges/saved.png)与[重开](../../../../build/I01-D02-T03/B1/Edges/reopened.png)的 602×556 视口逐字节一致。文件中的错误也随之保留。
- **正向对照**　Edges 在 `reference-02` 从继承 0.24 输入 0.85，直接点金属度并确认 0.36。两次撤销、重做、[拖动预览](../../../../build/I01-D02-T03/B1/Edges/preview.png)和 [Esc](../../../../build/I01-D02-T03/B1/Edges/cancel.png) 的受光区域与相应状态匹配。Picker 的 sRGB 0.5 色块实测 RGB 均为 128，文件线性 RGB 均约 0.21404114。颜色转换本身通过，交接见 CR-001。
- **B1 受控输入**　[编译入口](../../../../build/I01-D02-T03/B1/compile.ps1)链接 A1 已核对的 x64 Release 库。[会话测试](../../../../build/I01-D02-T03/B1/session.cpp)沿用 A1 的[场景与宿主初始化](../../../../build/I01-D02-T03/B1/setup.inl)，驱动实际 EditorSession。继承起点往返、同批失焦恢复、暂停后的旧 Enter、换对象后释放重置、保留 Redo 均通过。[来源测试](../../../../build/I01-D02-T03/B1/resource.cpp)从 ImGui 底层输入追至实际图像发布与 v1 编解码。未确认换对象无请求，转字段仅一次，已确认再换对象只写原实例原槽，等待时修改的 UV 保留。合法手势结束前不发布，重置空槽、取代、删除再撤销均未迟到回填。[会话日志](../../../../build/I01-D02-T03/B1/session3.log)与[来源日志](../../../../build/I01-D02-T03/B1/resource.log)同时记录通过的前提及失败的实测值，进程成功不表示所有行为通过。
- **复查与边界**　从仓库根运行 `python -X utf8 -B build/I01-D02-T03/B1/audit.py` 核对本轮补注、回执、文件、截图和已观察的反例。脚本固定 B1 输入，整改后需沿下列预期在新候选复测。A1 补注前用完整检查，补注后只复算 `--receipts`。B1 未另建产品二进制，GPU 和交互结论限上述实跑，设备型号沿用 A1 两端固定采样的 RTX 4080 Laptop 记录。未重做跨屏、高 DPI、Debug、全路径材质组合、原生剪贴板或所有换源时序。受控发布、暂停和粘贴只证明各自的边界，未作性能结论。

<a id="问题与整改"></a>
## 审查发现与整改

以下行号按 B1 补注后的工作树记录，均可用函数名定位。每项只列本轮实际观察到的行为及相应复验要求。

<a id="cr-001"></a>
### CR-001 [P1] 从文字框直接进入已展开的选色器会漏交或合并修改

- **位置与依据**　[ObjectFields.cpp](../../../../Editor/Panels/ObjectFields.cpp) 的 End 91–97、Pick 414–462、Vector 与 Emit 492–535。[转字段合同](specs/editor-session-input/spec.md)要求先确认原字段，[颜色与历史合同](specs/editor-domain-edits/spec.md)要求 alpha 独立、一次手势只产生一条记录。
- **触发与实测**　在 Smooth dielectric 展开基色色块，粗糙度[输入 0.85](../../../../build/I01-D02-T03/B1/Picker/roughTyped.png)，不按 Enter，直接点色板左侧中灰。[粗糙度退回继承的 0.24](../../../../build/I01-D02-T03/B1/Picker/transfer.png)。撤销颜色后，在 [A 分量输入 0.37](../../../../build/I01-D02-T03/B1/Picker/alphaTyped.png)，再直接点同一中灰。[两项一起生效](../../../../build/I01-D02-T03/B1/Picker/alphaPick.png)，[一次撤销](../../../../build/I01-D02-T03/B1/Picker/undoColor.png)同时恢复 RGB 和 alpha 1。重做后[文件](../../../../build/I01-D02-T03/B1/candidate/bin/Release/Assets/Scenes/Picker.scene.json)只有颜色覆盖，缺少粗糙度。
- **原因与影响**　VisitControl 记录了色块，未记录展开后色板本身的激活。End 清掉独立文字确认。同一向量又在 Pick 后用统一的连续编辑标志整项发出，alpha 被包含进颜色手势。用户不能单独撤销选色，换到另一字段还会静默丢值。
- **修正预期与复验**　分别结算文字和色板操作，新采样取刚接受的分量。按两组步骤各从干净原值复测，第一次撤销只还原 RGB，保留 0.85 或 0.37，再次撤销才恢复原字段。另查拖动后 Esc、非法文字、反向移焦与另存重开。
- [x] A 已整改并自检
- A 修正与证据　A2 成立。[文字与选色](../../../../Editor/Panels/PhysicalInspector.cpp)分别发出分量确认与 RGB 预览，色板激活也是移焦。颜色按新向量采样，后绘制的旧框仍交文字确认。独立起点下，选灰再撤销一次分别保留[粗糙度 0.85](../../../../build/I01-D02-T03/A2/PickerFinal/undoTransfer.png)与 [alpha 0.37](../../../../build/I01-D02-T03/A2/PickerFinal/undoColor.png)，再撤销恢复[继承](../../../../build/I01-D02-T03/A2/PickerFinal/undoRoughness.png)与 [alpha 1](../../../../build/I01-D02-T03/A2/PickerFinal/undoAlpha.png)。续测[拖动中 Esc](../../../../build/I01-D02-T03/A2/PickerFinal/cancelColor.png)仅撤去选色，重开保留 0.85、0.37 和线性灰约 0.21404114。[反向绘制](../../../../build/I01-D02-T03/A2/controlsFinal.log)与[非法文字后纠正](../../../../build/I01-D02-T03/A2/sessionFinal.log)通过。
- [x] B 已复核通过
- B 复核、回归与注释结论　B2 通过。OpenGL [直接点中灰后撤销一次](../../../../build/I01-D02-T03/B2/Colors/undoTransfer.png)保留 0.85，再撤销恢复 0.24。重做粗糙度后输入 alpha 0.37 并直接选色，[一次撤销](../../../../build/I01-D02-T03/B2/Colors/undoColor.png)保留 0.37，第二次恢复 1。另输入 0.51 后拖色，[Esc](../../../../build/I01-D02-T03/B2/Colors/escape.png)只撤选色。撤销这次文字修改后[重开](../../../../build/I01-D02-T03/B2/Colors/reopened.png)保留 0.85、0.37 和线性中灰约 0.21404114，色块实测 128。[先画选色器的反向对照](../../../../build/I01-D02-T03/B2/held.log)也分两条历史。补注已区分面板副本、确认与采样。

<a id="cr-002"></a>
### CR-002 [P1] 首次拖动越界时未占用历史，撤销和模型发布能插入手势

- **位置与依据**　[Scalar 340–365](../../../../Editor/Panels/ObjectFields.cpp)、[ApplyObject 412–423](../../../../Editor/Session/EditorSession.cpp)、[PreviewObject 61–86](../../../../Editor/Commands/EditHistory.cpp)及 [SceneImport 99–110](../../../../Editor/Session/SceneImport.cpp)。[单手势设计](design.md#history)与[领域增量](specs/editor-domain-edits/spec.md)要求活动期间暂停重放，等待中的提交在结束后重新核对。
- **触发与实测**　[会话测试末段](../../../../build/I01-D02-T03/B1/session.cpp)先将粗糙度从 0.41 改到 0.85。按住框，第一步右移 60 逻辑像素，候选 1.15 越界。控件仍活动时调用公开 ReplayEdit 撤销，值退到 0.41。继续拖到相对起点 +10 像素并释放，旧起点又算出约 0.90。独立重复越界首样并推进就绪导入，按住期间新增 12 个实体。首样合法的对照阻止了撤销，新增 0 个实体且导入仍等待。[实测日志](../../../../build/I01-D02-T03/B1/session3.log)
- **原因与影响**　面板已设置 dragging，范围拒绝时没有 preview。会话只在收到 preview 后才经历史占用手势，导致真实场景和历史可以在拖动中改变。公开重放入口和发布边界可复现，未声称原生快捷键穿透。
- **修正预期与复验**　从拖动取得资格开始，历史和异步提交就应识别该手势，直到释放或中断。分别测首样越界、首样无变化、合法再越界、恢复合法及 Esc。按住期间检查 Undo、Redo、已就绪导入及贴图，确认无合法变化释放时保留原分支，结束后才允许有效候选发布。
- [x] A 已整改并自检
- A 修正与证据　A2 成立。[会话](../../../../Editor/Session/EditorSession.cpp)先确认旧框，在拖动取得输入时调用 [BeginObject](../../../../Editor/Commands/EditHistory.cpp)，尚无合法值也独占历史，不制造空记录。[会话回放](../../../../build/I01-D02-T03/A2/sessionFinal.log)首样 1.15 被拒，按住时重放不动 0.85，改至 +10 像素后释放为约 0.90。无变化、全拒绝、合法后越界、Esc 与 Redo 通过。模型等待时新增 0 个实体，释放后新增 12 个。[图像就绪](../../../../build/I01-D02-T03/A2/resourceFinal.log)在无采样的手势中保持待发，结束后才合入并可撤销。
- [x] B 已复核通过
- B 复核、回归与注释结论　B2 通过。[原反例](../../../../build/I01-D02-T03/B2/session.log)首样 1.15 被拒时，Undo 未移动 0.85，按住期间导入新增 0、保持等待，恢复合法值后释放约 0.90。[追加回放](../../../../build/I01-D02-T03/B2/more.log)全拒绝保留原 Redo，另一轮从越界回到 0.94 再越界，释放保留 0.94。已就绪模型在下一次发布增加 12 个实体，分两次撤销导入和拖动。[来源](../../../../build/I01-D02-T03/B2/resource.log)等待及取消合并通过。核对历史与导入、图像、模型采用消费者，补充无合法值也需结束占用的说明。

<a id="cr-003"></a>
### CR-003 [P1] 粘贴内容被截短或拼接后仍会写入数值或加载另一条路径

- **位置与依据**　[ObjectFields.cpp](../../../../Editor/Panels/ObjectFields.cpp) 的 Text 215–259、Scalar 294–318 和 Source 576–585。固定版 [ImGui 输入](../../../../ThirdParty/imgui/imgui_widgets.cpp) 4304–4316、4530–4549、5340–5366。对照[完整输入与原位拒绝](specs/editor-session-input/spec.md)和[数值、路径设计](design.md#precision)。
- **触发与实测**　用进程内剪贴板回调和 ImGui 的 Ctrl+V 输入事件驱动粘贴。全选粗糙度 0.47，粘贴 `0.74` 后接 90 个 ASCII 零和一个 `中`，再按 Enter。97 字节只剩 94 字节，接受为 0.74 并改变版本。另测 `0.8<TAB>5` 被接受为 0.85，普通全 ASCII 超长输入能被拒绝。[数字日志](../../../../build/I01-D02-T03/B1/session3.log) 中的多字节输入只用于检测截断。
- **影响**　`<TAB>` 表示一个实际制表符。将 `Assets/Textures/re<TAB>d.png` 粘贴到空基色槽，实际[提交一次并采用 red.png](../../../../build/I01-D02-T03/B1/resource.log)。ImGui 在 UTF-8 边界截短或滤掉制表符后，长度可能小于容量减一。只校验此时的文本无法识别原稿损失。
- **修正预期与复验**　确认前识别不完整插入或会拼接不同输入的过滤，拒绝该草稿并允许原位纠正。回放上述三例及路径缓冲区的多字节边界，断言没有请求、版本或历史变化。完整合法的数字和 red.png 仍能通过 Enter、转字段各提交一次。
- [x] A 已整改并自检
- A 修正与证据　A2 成立。[ObjectClipboard](../../../../Editor/Panels/ObjectFields.cpp)在活动输入框实际读剪贴板时核对原始单行、UTF-8 和替换选区后的容量，整段拒绝保留粘贴前的草稿，重新编辑前不能确认。合法粘贴后 Tab 到已有的重置按钮也正常确认且不执行按钮。[数字](../../../../build/I01-D02-T03/A2/sessionFinal.log)重放制表符、150 字节追加及 97 字节反例，原值和版本不动。[来源](../../../../build/I01-D02-T03/A2/resourceFinal.log)含制表符、CR、LF 与 3/4 字节字符越界均零请求。改正后 Enter 和转字段各一次，可撤销。[Shift+Insert](../../../../build/I01-D02-T03/A2/controlsFinal.log)另查完整 UTF-8 路径意图、原剪贴板回调和用户数据。
- [x] B 已复核通过
- B 复核、回归与注释结论　B2 通过。[B1 数字反例](../../../../build/I01-D02-T03/B2/session.log)中制表符、150 字节追加、97 字节跨码点均无错误写入，97 字节时缓冲仍是原 4 字节。[路径反例](../../../../build/I01-D02-T03/B2/resource.log)零请求、无图像。另验[有效草稿后非法粘贴再 Tab、94/95 字节数字](../../../../build/I01-D02-T03/B2/more.log)及 [Shift+Insert、含四字节字符的 2045/2046/2047 字节路径](../../../../build/I01-D02-T03/B2/held.log)，路径意图次数为 1/1/0，读写回调及用户数据恢复。补选区字节、回编码和回调寿命说明。

<a id="cr-004"></a>
### CR-004 [P2] 连续修改旋转轴时把自身的四元数往返误判为外部改值

- **位置与依据**　[ObjectFields.cpp](../../../../Editor/Panels/ObjectFields.cpp) 111–118、229–240、539–553 和 [ScenePanels.cpp](../../../../Editor/Panels/ScenePanels.cpp) 42–51、81–84。[草稿交接](design.md#draft)要求同一向量换分量时，新框从刚接受的值开始，只有真实失效才撤销输入。
- **触发与实测**　Vulkan 选 Smooth dielectric，旋转 X 输入 12.5，直接点 Y 输入 17.25 并按 Enter。再将 X 输入为 34.5，直接点 Y。[新框失去激活并报值已改变](../../../../build/I01-D02-T03/B1/Rot/again.png)。按 Ctrl+A、输入 27、Enter，[Y 仍是 17.25](../../../../build/I01-D02-T03/B1/Rot/changeY.png)。[文件](../../../../build/I01-D02-T03/B1/candidate/bin/Release/Assets/Scenes/Rot.scene.json)的四元数独立反算为 (34.5, 17.25, 0) 度，[重开一致](../../../../build/I01-D02-T03/B1/Rot/reopened.png)。CPU 会话也测得新框活动 ID 为 0。
- **原因与影响**　新框激活时读取了 X 提交前的向量。文字切换未保留角度分支，下一轮从四元数反解，逐字比较长精度原文会使未改轴失去资格。没有其它编辑者也会漏掉第二项。
- **修正预期与复验**　识别本轮已接受的相邻轴提交，保证新框能继续输入并基于正确的旋转分支。复测正反顺序、Tab 和鼠标移焦，核对最终姿态等价于 (34.5, 27, 0) 度，两次撤销顺序正确。真实外部改值仍应退役旧稿，原样聚焦不得改写四元数。
- [x] A 已整改并自检
- A 修正与证据　A2 成立。[Rotation](../../../../Editor/Panels/ObjectFields.cpp)将活动轴的欧拉角绑定到原四元数或刚发出的 xyzw，下一轮精确匹配才续用。Vulkan 第二次 [X → Y](../../../../build/I01-D02-T03/A2/RotFinal/again.png) 后 Y 仍激活，[确认 27°](../../../../build/I01-D02-T03/A2/RotFinal/changeY.png)，两次撤销回到 [34.5° / 17.25°](../../../../build/I01-D02-T03/A2/RotFinal/undoY.png) 和 [12.5° / 17.25°](../../../../build/I01-D02-T03/A2/RotFinal/undoX.png)。重做后从文件反算与 (34.5, 27, 0)° 的各轴差小于 1e-11°。Z 显示约 -1.78e-15°，未将尾差写回。[受控会话](../../../../build/I01-D02-T03/A2/sessionFinal.log)另验反向点击、Tab、Shift+Tab、原样聚焦及真实外部替换。
- [x] B 已复核通过
- B 复核、回归与注释结论　B2 通过。Vulkan 按原顺序 [34.5° 转 Y](../../../../build/I01-D02-T03/B2/Axis/again.png)仍可输入 27°，依次撤销回 [34.5° / 17.25°](../../../../build/I01-D02-T03/B2/Axis/undoY.png) 和 [12.5° / 17.25°](../../../../build/I01-D02-T03/B2/Axis/undoX.png)。重做及[重开](../../../../build/I01-D02-T03/B2/Axis/reopened.png)后从文件独立反算 (34.5, 27, 0)°，逐轴误差小于 1e-10°。[受控回放](../../../../build/I01-D02-T03/B2/more.log)另验正反 Tab、未改值、真实外部替换。补活动轴与旋转依据的说明。极小角度可表示性单列 CR-008。

<a id="cr-005"></a>
### CR-005 [P2] 按住重置期间同一字段被替换，旧释放仍清除了新覆盖

- **位置与依据**　[RestoreInherited 52–74 与 DrawMaterialField 143–146](../../../../Editor/Panels/PhysicalInspector.cpp)、[离散派发 1405–1418](../../../../Editor/Session/EditorSession.cpp)、[WriteSurface 50–66](../../../../Editor/Commands/PhysicalEdits.cpp)。[操作失效合同](specs/editor-session-input/spec.md)与[设计第 2 节](design.md#draft)要求从按下到释放核对资格，原字段已被替换时撤销旧操作。
- **触发与实测**　用[受控会话](../../../../build/I01-D02-T03/B1/session.cpp)按住粗糙度约 0.39 旁的 Reset override。通过同一会话公开 EditScene 将原实体原槽的粗糙度改为 0.76，推进布局并核对新值后松开。[实测](../../../../build/I01-D02-T03/B1/session3.log)回到继承的 0.24。换实体后释放、文字编辑中被替换两项对照均能阻止旧输入。
- **影响与复验**　同名按钮及当前选择仍匹配，释放时用最新记录清除字段，覆盖了按下之后的合法编辑。应核对按下时所指的字段及其覆盖状态，失效后保留 0.76 并提示重新操作。复查同项被改、只改邻项、切实体、同槽清除待发请求和撤销，不能用任意文档变动无条件中断输入。
- [x] A 已整改并自检
- A 修正与证据　A2 成立。[重置控件](../../../../Editor/Panels/ObjectFields.cpp)从按下到释放核对原字段的稀疏值，整槽另核对[待发来源身份](../../../../Editor/Commands/PhysicalEdits.hpp)。同项变化提示重试，邻项变化保留资格。[原会话输入](../../../../build/I01-D02-T03/A2/sessionFinal.log)中 0.39 被替换为 0.76 后松开仍为 0.76。只改金属度至 0.25 后松开，粗糙度回到继承 0.24，撤销只恢复该项，换对象不误写。[整槽](../../../../build/I01-D02-T03/A2/controlsFinal.log)旧释放不取消后来的红图，匹配的空槽待发请求可清除，另验撤销与重做。
- [x] B 已复核通过
- B 复核、回归与注释结论　B2 **未通过，沿原编号退回 A。** [原例](../../../../build/I01-D02-T03/B2/session.log)中约 0.39 被替换为 0.76，松开已保住 0.76，转选也安全。只改邻项仍允许重置。以下反例仍能用旧操作改写新状态，均为受控输入。补注已明确每轮快照和资产请求号的限制。
  - **同批失效又恢复**　[cycles.cpp](../../../../build/I01-D02-T03/B2/cycles.cpp) 从继承 0.24 依次写 0.76、0.82，撤销至 0.76。按住重置，连续调用两次公开 ReplayEdit，先撤销到无覆盖，随即重做回 0.76，中间不绘制面板。松开变成 0.24，Redo 不再恢复 0.82。文字框输入 0.58 后执行同一序列，旧 Enter 也写入了 0.58。两次重放之间绘制面板的对照都保留 0.76，Redo 仍能到 0.82。[日志 mode 1/2、3/4](../../../../build/I01-D02-T03/B2/cycles2.log)
  - **同值和离散项**　[targets.cpp](../../../../build/I01-D02-T03/B2/targets.cpp) 在继承 0.24 上暂存 0.57，外部 EditScene 写入显式 0.24 后已推进布局，旧 Enter 仍改成 0.57。按住 Double sided 期间外部写 true，旧释放翻回 false。按住 Set unlimited 期间将有限距离从 2 改为 5 m，旧释放覆盖为无限。[三项实测](../../../../build/I01-D02-T03/B2/targets.log)
  - **同槽重新申请**　[held.cpp](../../../../build/I01-D02-T03/B2/held.cpp) 在无覆盖、红图待发时按住整槽重置，取消该意图并在下一次布局前重新申请同一红图。两次共用资产请求 3，旧释放取消新意图。取消后先绘制一次则旧释放无效，新图正常发布。[日志](../../../../build/I01-D02-T03/B2/held.log)
  - **位置与修正预期**　B2 补注后 [ObjectFields.cpp](../../../../Editor/Panels/ObjectFields.cpp) 92–95、182–202、394–398 只观察绘制时的值或原文，[EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp) 192–210、274–289、661–675 逐次重放时没有向对象输入保留这些失效事实。[PhysicalInspector.cpp](../../../../Editor/Panels/PhysicalInspector.cpp) 136、188、393 的离散项及整槽还需区分原激活与新操作，[资产服务](../../../../Engine/Asset/AssetManager.cpp) 517–520 会复用加载票据。按[同批失效合同](specs/editor-session-input/spec.md)复验上述各组。字段被替换或操作被撤销后，旧确认和释放不得写入、取消新请求或截断 Redo。无关字段和普通保存仍应保留操作资格。
- A 追加整改与证据　**A3，成立。** A2 保留了按下时的读数与资产票据，漏掉布局间的失效、继承状态和共享加载下的新意图。现在按实际领域成员绑定输入。在公开修改、逐笔回放、发布及布局时检查原目标和覆盖状态，失效后不因值恢复而复活。分量输入只核对原分量和稀疏身份，旋转按完整四元数核对。移焦时原框成功提交后，新框接续已接受值。离散控件在触发与封存后派发时均检查资格，来源重置和取消按会话操作号识别。
  - [重置和文字回放](../../../../build/I01-D02-T03/A3/cyclesFinal.log)在有、无中间布局两组都保留 0.76，旧释放与 Enter 不推进版本，Redo 都回到 0.82。只改金属度仍可重置粗糙度。[同值与离散项](../../../../build/I01-D02-T03/A3/targetsFinal.log)确认显式 0.24 不被草稿 0.57 覆盖，Double sided 保持 true，有限距离保持 5 m。
  - [同槽重申](../../../../build/I01-D02-T03/A3/heldFinal.log)两组均复用加载票据 3。取消再申请时操作号分别从 4 到 5、6 到 7。旧释放均未取消新图，红图实际发布。相同待发意图仍可重置，清空后无迟到回填。
  - [相邻输入与保存](../../../../build/I01-D02-T03/A3/neighborsFinal.log)确认 Save As、普通 Save 和邻项重放不夺走输入。平移 X 可与外部 Y 合并，G 框可与外部 B 合并。Alpha 下拉按下或展开期间字段被替换再恢复，旧选择退役，重新选择及撤销正常。
- B3 复核、回归与注释结论　**仍未通过，沿 CR-005 退回 A。** [原例](../../../../build/I01-D02-T03/B3/session.log)和[原重放组](../../../../build/I01-D02-T03/B3/cycles.log)保留 0.76，旧操作不推进版本，重做回到 0.82。只改金属度可正常清除粗糙度。[显式同值、双面与无限距离](../../../../build/I01-D02-T03/B3/targets.log)均保住新状态。[同槽待发](../../../../build/I01-D02-T03/B3/held.log)两次复用加载票据 3，旧释放均未取消新图。剩余缺口是字段值相同、编辑入口的适用条件曾经失效。
  - **MASK 阈值**　[受控会话](../../../../build/I01-D02-T03/B3/qualify.cpp)在 MASK 和显式阈值 0.42 下，输入 0.61 暂不确认，或按住阈值的 Reset override。通过 EditScene 将模式切到 OPAQUE，保留阈值，马上 ReplayEdit 撤销至 MASK。两次调用之间不绘制面板。下一轮按 Enter 写入 0.61，旧释放则清除 0.42，均推进文档版本，重做不能再回到 OPAQUE。[日志 2、5](../../../../build/I01-D02-T03/B3/qualify.log)对应两项失败。对照 1、4 在 OPAQUE 期间绘制面板，旧操作均无效，原阈值和重做完好。0、3 验证不中断时确能修改和清除。
  - **UV 偏移**　[受控会话](../../../../build/I01-D02-T03/B3/uv.cpp)选无继承图像的球体，给基色槽设置 red.png，偏移保持缺席。在 UV offset X 输入 0.375，移除整槽并确认有效纹理已缺席，下一次布局前撤销恢复图像。旧 Enter 写入 0.375 并截断移除整槽的重做。[日志 2](../../../../build/I01-D02-T03/B3/uv.log)与 1 对照，后者在无图像时绘制过面板，偏移仍缺席，重做正确移除图像。3 只改 Wrap T 时可正常提交且保留该采样设置。
  - **位置与依据**　按[输入增量](specs/editor-session-input/spec.md)中同批失效后恢复的约束和[设计第 2 节](design.md#draft)，须逐笔判定字段资格。[EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp) 192–198、279–290、623、682 已通知变化，但 [ObjectFields.cpp](../../../../Editor/Panels/ObjectFields.cpp) 60–80、94–135 只比较读取函数返回的值。[PhysicalInspector.cpp](../../../../Editor/Panels/PhysicalInspector.cpp) 81–120 读取单项，759–765 的模式与 470、505 的有效图像条件仅在绘制时检查。两次操作之间可出现相同稀疏值、不同编辑资格。
  - **修正预期与复验**　使原输入的资格随其依赖的模式或有效槽一同失效，恢复后必须重新操作。对上述两组分别有、无中间布局复验，旧确认和释放均不得修改记录、版本或重做分支。另查相邻采样项、普通保存、控件始终可用及恢复后新操作。补注已区分稀疏成员和有效入口，随整改复核。

- A 追加整改与证据　**A4，成立。** A3 逐笔比较了原字段和覆盖状态，却只在布局时知道控件能否出现。现在[面板](../../../../Editor/Panels/PhysicalInspector.cpp)把模式、扩展分组和有效图像条件同时用于显示及[逐笔检查](../../../../Editor/Panels/ObjectFields.cpp)。原表面、字段或按住的选项在中间一步失效，即使下次布局前撤销也不会恢复旧交互。只修改无关项仍能确认。
  - [MASK 文字与重置](../../../../build/I01-D02-T03/A4/qualifyFinal.log)在 OPAQUE 期间有、无布局均保留 0.42，旧 Enter 和释放都不推进版本，重做回到 OPAQUE。重新输入 0.59 或重新重置可生效。[非 MASK 清除](../../../../build/I01-D02-T03/A4/resetFinal.log)也核对了相反方向。
  - [UV 偏移](../../../../build/I01-D02-T03/A4/uvFinal.log)中间移除图像再撤销，两组均保留偏移缺席和移除的重做。新输入 0.25 生效。只改 Wrap T 时 0.375 成功且保留 Wrap T。[普通保存与相邻输入](../../../../build/I01-D02-T03/A4/neighborsFinal.log)不夺焦。[同源重申](../../../../build/I01-D02-T03/A4/heldFinal.log)复用请求 3，两次旧释放均未取消新操作。
  - A4 还发现[早期构建](../../../../build/I01-D02-T03/A4/conditions1.log)按住 BLEND 时加入清漆再撤销，原模式未变，旧释放仍改写。补上选项条件后，[同组复测](../../../../build/I01-D02-T03/A4/conditionsFinal.log)保持原版本和清漆重做，始终可选的 MASK 仍能提交。移除网格组件再撤销也不会接收旧输入。
- B4 复核、回归与注释结论　**通过。** [原 MASK 组](../../../../build/I01-D02-T03/B4/qualify.log)有、无中间布局均维持阈值 0.42，旧 Enter 和重置释放不推进版本，仍能重做到 OPAQUE。[原 UV 组](../../../../build/I01-D02-T03/B4/uv.log)在有效图像移除再恢复后偏移仍缺席，重做可移除图像。只改 Wrap T 时可写 0.375 且保留新采样设置。
  - [条件切换](../../../../build/I01-D02-T03/B4/gate.log)中去掉透射或体积配方再撤销，厚度或色散草稿已失效，重做保留。只换仍符合条件的邻值则允许提交。切换是否投射阴影仍可重置，移除网格再恢复则旧释放无效。另用 sheen 使按住的 BLEND 暂时不可用，旧释放未改模式，同组 MASK 仍可选。
  - [原重放](../../../../build/I01-D02-T03/B4/cycles.log)保留 0.76 和重做到 0.82 的分支。[同值、双面与无限距离](../../../../build/I01-D02-T03/B4/targets.log)保住替换后的状态。[同源新申请](../../../../build/I01-D02-T03/B4/held.log)两组均复用加载票据 3，旧释放未取消新图。[与 CR-009 交错](../../../../build/I01-D02-T03/B4/overlap.log)时先前确认的 0.68 保留，阈值模式失效、失焦或换选择均中止重置。只改双面并撤销不妨碍重置。已补逐笔条件与选项生效范围。

<a id="cr-006"></a>
### CR-006 [P2] 非零聚光内锥角换算后静默写成零

- **位置与依据**　[Scalar 299–317](../../../../Editor/Panels/ObjectFields.cpp)、[DrawLight 764–771、793](../../../../Editor/Panels/PhysicalInspector.cpp)及 [LightError 79–81](../../../../Engine/Scene/SceneTransform.cpp)。[数值精度](design.md#precision)与[领域增量](specs/editor-domain-edits/spec.md)要求检查单位换算和目标类型可表示性。
- **触发与实测**　在 `spot` 的 Inner cone (deg) 从 15 输入 `1e-322` 并按 Enter。[操作记录](../../../../build/I01-D02-T03/B1/Edges/actions.json)与[窗口](../../../../build/I01-D02-T03/B1/Edges/coneAccepted.png)显示编辑被接受，[文件](../../../../build/I01-D02-T03/B1/candidate/bin/Release/Assets/Scenes/Edges.scene.json)及[重开](../../../../build/I01-D02-T03/B1/Edges/spotReload.png)均为 0，外锥仍为 25°。[受控对照](../../../../build/I01-D02-T03/B1/session3.log)中 10° 正常，极小非零输入使版本发生变化。
- **影响与复验**　该正数能解析为 double，除以每弧度的度数后下溢。Scene 收到的是合法的零，无法还原原意。需在显示单位转领域值处拒绝这种丢失，保留原文、原值、版本与历史。复查极小非零、主动输入 0、正常小数和内外锥相等四种情况，覆盖 Enter 与移焦。
- [x] A 已整改并自检
- A 修正与证据　A2 成立。[DrawLight](../../../../Editor/Panels/PhysicalInspector.cpp)在度转弧度时检查非零变零，按原字段拒绝。OpenGL 输入 [1e-322](../../../../build/I01-D02-T03/A2/RecoverFinal/coneCheck.png) 后保留原稿、原因与已接受的 15°，[重开](../../../../build/I01-D02-T03/A2/RecoverFinal/spotReload.png)仍为 15° / 25°。[会话](../../../../build/I01-D02-T03/A2/sessionFinal.log)以 Enter 和 Tab 检查极小非零均不推进版本，主动输入 0 及 12.25° 有效，内外相等被拒，历史顺序正确。
- [x] B 已复核通过
- B 复核、回归与注释结论　B2 原聚光灯问题通过。OpenGL 输入 [1e-322°](../../../../build/I01-D02-T03/B2/Unlit/coneRejected.png) 保留草稿和 15°，纠正到 [12.25°](../../../../build/I01-D02-T03/B2/Unlit/fraction.png) 后一次撤销恢复 15°，[重开](../../../../build/I01-D02-T03/B2/Unlit/spotReload.png)为 15° / 25°。[受控对照](../../../../build/I01-D02-T03/B2/more.log)另测 Tab、显式零、小数、内外相等拒绝及历史。核对 DrawLight 的度转弧度拒因，补 Reject 的两种反馈时机。本地旋转由另一转换入口处理，见 CR-008。

<a id="cr-007"></a>
### CR-007 [P2] Unlit 实例已有的非活动材质覆盖无法查看或重置

- **位置与依据**　[DrawSurface 618–644](../../../../Editor/Panels/PhysicalInspector.cpp)、[Scene 材质校验](../../../../Engine/Scene/SceneMaterial.cpp)、[v1 读取](../../../../Editor/Session/SceneDocumentRead.cpp)与[写出](../../../../Editor/Session/SceneDocumentWrite.cpp)。[分组设计](design.md#surface)要求已有覆盖即使暂不生效也能找到，[领域增量](specs/editor-domain-edits/spec.md)要求保留合法恢复入口。
- **触发与实测**　在参考场景的 Unlit 标记 `reference-06` 的槽 0 放入[合法 v1 覆盖](../../../../build/I01-D02-T03/B1/candidate/bin/Release/Assets/Scenes/UnlitInput.scene.json)，包括粗糙度 0.31、金属度 0.18、自发光强度 5 及未使用的 MASK 阈值。选择该标记并[展开 Surface & coverage](../../../../build/I01-D02-T03/B1/Edges/expanded.png)，只有未使用阈值能重置，其余三项被 `!value.unlit` 分支隐藏。[另存](../../../../build/I01-D02-T03/B1/candidate/bin/Release/Assets/Scenes/Edges.scene.json)仍保留四项，[重开](../../../../build/I01-D02-T03/B1/Edges/markerReload.png)仍为 Unlit。
- **影响与复验**　作者无法在对象页辨认和清理已保存的非活动覆盖。应按稀疏记录列出现有项，明确当前不参与受光并允许逐项恢复继承。复测清除其中一项、撤销、重做、重开及无覆盖的 Unlit 对照。保持其它项和模型源不变，无须新增着色能力。
- [x] A 已整改并自检
- A 修正与证据　A2 成立。[DrawInactiveLighting](../../../../Editor/Panels/PhysicalInspector.cpp)在 Surface & coverage 只列已保存的非活动受光字段，显示原值并允许单项恢复。沿用 B1 四项 v1 输入，[展开](../../../../build/I01-D02-T03/A2/RecoverFinal/expanded.png)后[只清金属度](../../../../build/I01-D02-T03/A2/RecoverFinal/removed.png)，[撤销](../../../../build/I01-D02-T03/A2/RecoverFinal/undoRemoval.png)、[重做](../../../../build/I01-D02-T03/A2/RecoverFinal/redoRemoval.png)和[重开](../../../../build/I01-D02-T03/A2/RecoverFinal/reloadDetails.png)均对应，文件保留粗糙度 0.31、自发光强度 5、阈值 0.25。受光区域不变，[无覆盖对照](../../../../build/I01-D02-T03/A2/RecoverFinal/clean.png)无残留行。
- [x] B 已复核通过
- B 复核、回归与注释结论　B2 通过。OpenGL 用原四项输入，[展开](../../../../build/I01-D02-T03/B2/Unlit/expanded.png)后本轮改为[只清粗糙度](../../../../build/I01-D02-T03/B2/Unlit/onlyRoughness.png)，撤销、重做和[重开](../../../../build/I01-D02-T03/B2/Unlit/markerReload.png)均匹配。[v1](../../../../build/I01-D02-T03/B2/candidate/bin/Release/Assets/Scenes/Unlit.scene.json)保留金属度 0.18、自发光强度 5、阈值 0.25。重置与重放时视口逐字节一致。之后单独改动球体，重开与最初画面仅该球范围不同，Unlit 标记不变。结合 A2 清金属度及无覆盖对照，核对全部六个非活动字段并补分组说明。

<a id="cr-008"></a>
### CR-008 [P2] 本地旋转将无法表示的非零角度确认成零

- **位置与依据**　B2 补注后 [ObjectFields.cpp](../../../../Editor/Panels/ObjectFields.cpp) 的 EncodeRotation 714–723、Rotation 749–765，[ScenePanels.cpp](../../../../Editor/Panels/ScenePanels.cpp) 66–71。按[领域增量第 7 行](specs/editor-domain-edits/spec.md)和[数值设计](design.md#precision)，本地变换也要检查单位换算和目标类型可表示性。CR-006 的 DrawLight 已能拒绝非零变零，这里走独立的四元数构造路径。
- **触发、实测与影响**　OpenGL 选 Smooth dielectric，将 [X 旋转改为 35°](../../../../build/I01-D02-T03/B2/Tiny/control.png)，Y、Z 均为 0。再[输入 `1e-322` 并按 Enter](../../../../build/I01-D02-T03/B2/Tiny/actions.json)，[无拒因，X 变为 0](../../../../build/I01-D02-T03/B2/Tiny/result.png)。[另存](../../../../build/I01-D02-T03/B2/candidate/bin/Release/Assets/Scenes/Tiny.scene.json)为单位四元数 `[0,0,0,1]`，[重开](../../../../build/I01-D02-T03/B2/Tiny/reopened.png)仍为零。[受控会话](../../../../build/I01-D02-T03/B2/cycles2.log)中 `1e-322`、`2e-322` 均使版本变化，原姿态被替换。前者在[度转弧度](../../../../ThirdParty/glm/glm/detail/func_trigonometric.inl)时下溢，后者仍会在[构造四元数取半角](../../../../ThirdParty/glm/glm/detail/type_quat.inl)时丢成零。
- **修正预期与复验**　对本次编辑的角度检查到四元数所用的半角，发现非零信息丢失时在原轴拒绝，保留草稿、精确原姿态、版本和历史。按上述两个数及其负值分别测试 Enter、Tab 和点击换轴。主动输入 0、能表示的 `0.000001`°、普通多轴编辑及只读查看仍须正常，复查撤销和重开。
- [x] A 已整改并自检
- A 修正与证据　**A3，成立。** [Rotation](../../../../Editor/Panels/ObjectFields.cpp)按 GLM 的弧度转换和取半角顺序仅检查改动轴。非零半角丢成零时向原框报告拒因，保留原文，不产生四元数命令。[会话回放](../../../../build/I01-D02-T03/A3/cyclesFinal.log)正负 `1e-322`、`2e-322` 分别用 Enter、Tab 和点击换轴，12 组均保留精确 35° 姿态、版本与草稿，可重做至 48°。另验原样聚焦、就地改正和正负 `0.000001`°。OpenGL [确认](../../../../build/I01-D02-T03/A3/TinyA/result.png)、[Tab](../../../../build/I01-D02-T03/A3/TinyA/halfTab.png)、[点击](../../../../build/I01-D02-T03/A3/TinyA/halfClick.png)均显示拒因与 Accepted 35。改为 [1e-6°](../../../../build/I01-D02-T03/A3/TinyA/small.png) 或 [0°](../../../../build/I01-D02-T03/A3/TinyA/zero.png)可提交并撤销，最后再次拒绝后[文件](../../../../build/I01-D02-T03/A3/candidate/bin/Release/Assets/Scenes/TinyA.scene.json)与[重开](../../../../build/I01-D02-T03/A3/TinyA/reopened.png)仍为 35°。Vulkan [多轴重开](../../../../build/I01-D02-T03/A3/AxisA/reopened.png)保持 (34.5, 27, 0)°，按四元数反算仅浮点尾差。
- [x] B 已复核通过
- B 复核、回归与注释结论　B3 通过。原 [B2 输入复跑](../../../../build/I01-D02-T03/B3/cycles.log)中 35° 输入两种极小角度后四元数与版本未变。[X、Z 两轴的 24 组](../../../../build/I01-D02-T03/B3/precision.log)分别输入正负 `1e-322` 和 `2e-322`，用 Enter、Tab、点击换轴确认。拒绝均保留原文、精确姿态、版本和重做至 63° 的历史。原样查看不写入，改成零或正负 `0.000001`° 可提交并重放。Vulkan [直接确认](../../../../build/I01-D02-T03/B3/Angles/result.png)、[Tab](../../../../build/I01-D02-T03/B3/Angles/negativeTab.png)和[点击换轴](../../../../build/I01-D02-T03/B3/Angles/halfClick.png)均报告拒因并保留 35°。[文件](../../../../build/I01-D02-T03/B3/candidate/bin/Release/Assets/Scenes/Angles.scene.json)与 A3 OpenGL 对照逐字节相同，[重开](../../../../build/I01-D02-T03/B3/Angles/reopened.png)仍是原姿态。已补半角拒绝与相邻轴交接说明。

<a id="cr-009"></a>
### CR-009 [P1] 鼠标转到另一字段的重置按钮会丢弃有效输入

- **位置与依据**　[输入增量](specs/editor-session-input/spec.md)与[草稿交接设计](design.md#draft)要求主动转到另一字段时先结算原框，鼠标与键盘一致。B3 补注后 [PhysicalInspector.cpp](../../../../Editor/Panels/PhysicalInspector.cpp) 52–74、224 将单项重置交给 [ObjectFields.cpp](../../../../Editor/Panels/ObjectFields.cpp) 298–328。AcceptPress 只用 TabbedToItem 登记转字段。鼠标按下虽取得按钮焦点，却没有走 289–295 的 VisitControl，End 213–219 清除了原框待提交值。CR-001 的选色器路径本轮仍通过。
- **触发、实测与影响**　OpenGL 选 Smooth dielectric，已确认 Roughness 0.85、Metallic 0.36。[输入粗糙度 0.68](../../../../build/I01-D02-T03/B3/Controls/draft.png)，直接点击金属度行的 Reset override。[结果](../../../../build/I01-D02-T03/B3/Controls/resetMetal.png)金属度回到继承 0，粗糙度退回 0.85，无拒因。[撤销一次](../../../../build/I01-D02-T03/B3/Controls/undoReset.png)只恢复 0.85 和 0.36，[再次撤销](../../../../build/I01-D02-T03/B3/Controls/undoPrior.png)已撤到输入金属度之前。未保存的 0.68 已丢失。
- **独立对照**　[会话输入](../../../../build/I01-D02-T03/B3/transfer.cpp)固定两项覆盖，[日志 0、2](../../../../build/I01-D02-T03/B3/transfer.log)交换方向仍复现。鼠标按下时已获得按钮焦点，文档未变，释放只增加一笔。1、3 先按 Enter 再重置，4 从金属度用 Shift+Tab 转到粗糙度重置按钮再按空格，均增加两笔，第一次撤销保留 0.68，第二次才恢复原值。
- **修正预期与复验**　目标有效时，鼠标明确转到另一字段的重置入口也应先确认原框一次，再按自身资格执行重置。正反向复测，核对两次撤销、重做与另存重开。按下后移出取消按钮不得误重置。另查无效输入的原位拒因、原字段自身重置、换对象或失焦及 CR-005 的迟到释放，避免把普通失活当成确认。
- [x] A 已整改并自检
- A 修正与证据　**A4，成立。** 鼠标按下重置会激活按钮，原实现只识别到按钮的键盘移焦。[ObjectFields](../../../../Editor/Panels/ObjectFields.cpp)在本轮两项都绘制后比较原框与按钮的作用范围。按下另一字段重置时先确认原框一次，释放时仍须通过原目标和操作资格检查。自身重置直接取代草稿，整槽重置涵盖该槽路径和采样项。普通失活不提交。
  - [受控正反向](../../../../build/I01-D02-T03/A4/transferFinal.log)与先 Enter、Shift+Tab 后空格的结果一致。OpenGL [按下](../../../../build/I01-D02-T03/A4/Forward/down.png)已接受粗糙度 0.68，[释放](../../../../build/I01-D02-T03/A4/Forward/reset.png)才重置金属度。[撤销一次](../../../../build/I01-D02-T03/A4/Forward/undoReset.png)恢复金属度 0.36，[再撤销](../../../../build/I01-D02-T03/A4/Forward/undoPrior.png)恢复粗糙度 0.85。Vulkan [反向释放](../../../../build/I01-D02-T03/A4/Reverse/reset.png)只重置粗糙度。各自两次重做并另存重开，[正向](../../../../build/I01-D02-T03/A4/candidate/bin/Release/Assets/Scenes/Forward.scene.json)仅粗糙度 0.68，[反向](../../../../build/I01-D02-T03/A4/candidate/bin/Release/Assets/Scenes/Reverse.scene.json)仅金属度 0.68。
  - [非法输入](../../../../build/I01-D02-T03/A4/Limits/invalid.png)保留 2-3、拒因与已接受的 0.36，可[改成 0.55](../../../../build/I01-D02-T03/A4/Limits/corrected.png)。[移出再释放](../../../../build/I01-D02-T03/A4/Limits/outside.png)只保留原框确认。[中断和自身重置](../../../../build/I01-D02-T03/A4/resetFinal.log)核对换对象、失焦、仅点标签、按住后替换再撤销与单笔恢复。[整槽重置](../../../../build/I01-D02-T03/A4/slotresetFinal.log)不会先写入同槽 UV 或启动新来源，移出取消后原图不变。
- [x] B 已复核通过
- B 复核、回归与注释结论　**B4 通过。** [B3 的原正反向及键盘回放](../../../../build/I01-D02-T03/B4/transfer.log)中，鼠标按下后文档只增加一笔，释放后共两笔，第一次撤销保留 0.68。Vulkan [正向按下](../../../../build/I01-D02-T03/B4/Forward/down.png)粗糙度已是 0.68，金属度仍为 0.36，[释放](../../../../build/I01-D02-T03/B4/Forward/reset.png)才恢复金属度继承。OpenGL [反向](../../../../build/I01-D02-T03/B4/Reverse/reset.png)只保留金属度覆盖 0.68。两个方向均核对两次撤销、两次重做、[移出取消](../../../../build/I01-D02-T03/B4/Reverse/outside.png)、[自身重置后撤销](../../../../build/I01-D02-T03/B4/Forward/undoOwn.png)及各自的[正向](../../../../build/I01-D02-T03/B4/Forward/reopened.png)和[反向重开](../../../../build/I01-D02-T03/B4/Reverse/reopened.png)。
  - [跨字段中断与纠错](../../../../build/I01-D02-T03/B4/overlap.log)确认非法文字 2-3 未提交，重置另一项后原框仍可改为 0.54，两项可分别撤销。[同槽范围](../../../../build/I01-D02-T03/B4/scope.log)中，UV 偏移 X 与缩放 Y 相互转到另一项的重置，按下先确认，释放再清目标。自身重置及整槽重置不提前提交相应草稿，路径无迟到回填。按住整槽重置后移出释放保留原记录。已补同轮序号、整槽范围与按下移焦说明。

<a id="b1-annotation"></a>
## B 的注释覆盖

通读 A1 清单中的 16 份产品与构建输入及相关文档。下表的成对文件均含完整头和实现。[逐文件差异](../../../../build/I01-D02-T03/B1/annotations.diff)仅含 13 份 C++ 文件及 1 份 CMake 的注释。补注后按 A1 相同口径计算的 `sourceId` 为 `4a9d6f4c5686f6f1e585a4ae20c153a50e4a3994f53912d97ab8ce0acaea4b19`，用于交接差异，不作签收版本。

| 文件或模块 | 职责与接口合同 | 流程、失败状态与剩余缺口 |
|---|---|---|
| [ObjectFields.hpp](../../../../Editor/Panels/ObjectFields.hpp) 与 [实现](../../../../Editor/Panels/ObjectFields.cpp) | 补 Begin/End 配对、草稿寿命、显示单位、显式固定、分量和路径借用 | 补移焦、拒因、拖动起点、sRGB 边界和旋转分支。CR-001 至 CR-004、CR-006 整改后重看 |
| [PhysicalInspector](../../../../Editor/Panels/PhysicalInspector.cpp) 与 [接口](../../../../Editor/Panels/PhysicalInspector.hpp)、[ScenePanels](../../../../Editor/Panels/ScenePanels.cpp) 与 [接口](../../../../Editor/Panels/ScenePanels.hpp) | 补选择、局部 TRS、灯单位、稀疏值与有效值、来源和采样的区别 | 保留正常受光与诊断票据、曝光共用、组合限制及贴图资格说明。复查颜色、旋转、重置及非活动字段 |
| [Workspace](../../../../Editor/Panels/Workspace.cpp) 与 [接口](../../../../Editor/Panels/Workspace.hpp)、[WorkspaceLayout.cpp](../../../../Editor/Panels/WorkspaceLayout.cpp) | 补工作区持有输入状态及未绘制页的取消边界 | 保留停靠、专注、窗口恢复和极小尺寸早退已有说明。复查中断与移焦 |
| [EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp) | 补封存后结算、选择退役、资源确认与恢复失败边界 | 追到 ActionRouter、拾取回执、文档冻结与安装、导入和换源。复查 CR-001、CR-002、CR-005 |
| [PhysicalEdits](../../../../Editor/Commands/PhysicalEdits.cpp) 与 [接口](../../../../Editor/Commands/PhysicalEdits.hpp)、[EditHistory](../../../../Editor/Commands/EditHistory.cpp) 与 [接口](../../../../Editor/Commands/EditHistory.hpp) | 补整向量、单项与整槽、固定来源、首末记录、运行期与重放身份 | 更正取消时先释放记录的笼统说明，明确对象恢复失败保留记录。追到 Scene 事务、SceneFrame、StaticDraw、View 及 v1。首样占用与离散资格待改 |
| [Editor/CMakeLists.txt](../../../../Editor/CMakeLists.txt) 与 [Runtime 指南](../../../../Runtime/Runtime.md#object-fields) | 补 ObjectFields 的编译归属，核对根工程、Runtime 链接与安装。指南保留原文 | 核对安装指南与源码字节一致。按操作说明实跑转字段、选色与重开，例外见上述 CR |

L0 将 A1 冻结副本与当前输入逐文件比对。去除本轮涉及的整行说明和行末字段说明后，代码、原有换行、宏和预处理指令字节一致，改动文件无反斜杠续行，CMake 参数未变。未修改第三方、Shader、Runtime 指南、架构、计划或主规格。整改后仍须针对新行为更新说明。

<a id="b2-annotation"></a>
### B2 · 整改影响与补注

以 B1 完整文件审读为基础，逐项核对 A2 的 16 份产品副本、相对 B1 的全部差异和直接消费者。未变部分沿用上表。补注后 `sourceId` 为 `d5d381d91797e2bf3e7bdd9a877fedef261f42e06a82e1adc1630c41bd0e32ed`，仅用于交接。[注释差异](../../../../build/I01-D02-T03/B2/annotations.diff)和[核对结果](../../../../build/I01-D02-T03/B2/review-inputs.json)覆盖 9 份 C++ 文件，L0 对比确认其余字节、行尾格式、宏和预处理指令未变，无反斜杠续行。随包指南仅核对 A2 修改与安装副本。

| 文件 | B2 核对与补写 | 仍需复核 |
|---|---|---|
| ObjectFields.hpp / .cpp | 选区字节、UTF-8 回编码、剪贴板回调和用户数据寿命、拒绝反馈、旋转分支、重置副本与失活 | CR-005 的中间失效和显式同值，CR-008 的转换拒绝 |
| PhysicalInspector.cpp、ScenePanels.cpp | 确认和预览的独立值、Unlit 零值与单项清除、xyzw 接口 | 离散按钮资格及旋转错误呈现 |
| EditHistory.hpp / .cpp、EditorSession.cpp | 首次有效采样前的占用、开始被拒、无净变化释放、重放与发布次序 | 每次操作后对原字段失效的处理 |
| PhysicalEdits.hpp / .cpp | 资产服务的加载号可复用，保留与 Scene 发布、等待和取消的寿命说明 | 区分同源新意图与旧释放 |

<a id="b3-annotation"></a>
### B3 · A3 影响范围与补注

以 B1 和 B2 的完整覆盖为基础，核对 B2 补注版至 A3 的实际差异，通读本次变动的 8 份第一方文件，未变文件沿用前轮核对。按[注释差异](../../../../build/I01-D02-T03/B3/annotations.diff)进行 L0 复算。除整行说明和行末字段说明外，原始字节、行尾、宏和预处理指令一致，无反斜杠续行。补注后 `sourceId` 为 `a54673b2d62238ce0f4a8dd7af72f79a02274aeb219adc8743f77a82063db374`，只作下一轮交接。

| 文件 | B3 核对与补注 | 后续关注 |
|---|---|---|
| ObjectFields.hpp / .cpp | 绑定和记录借用期、整项与分量、失效后允许接手的文字框、弹层与释放、路径版本和半角拒绝 | CR-005 的适用条件与 CR-009 的鼠标转字段 |
| PhysicalInspector.cpp、ScenePanels.cpp | 整槽与采样单项的区别、模式与阈值、局部平移和缩放按轴合入。追到 Scene 的有效材质与 v1 写出 | 条件变化与旧按钮、草稿的关系 |
| PhysicalEdits.hpp / .cpp | 按 A3 修订前轮的票据说明。资产请求用于核对加载结果，会话操作号用于重置与取消。核实失败、取消及源引用寿命 | 同源共享加载的原对照保留 |
| Workspace.hpp、EditorSession.cpp | 布局与派发的资格、成功交接和过期取消。追到 Workspace 隐藏、逐笔编辑和重放、文档及资产发布、EditHistory 的撤销与分支 | 原操作失效和先确认后重置的顺序 |

<a id="b4-annotation"></a>
### B4 · 最终注释覆盖

对照 B3 完整文件及[本轮差异](../../../../build/I01-D02-T03/A4/b3-to-a4.diff)，复核三份第一方文件和直接消费者。其余输入未变，保留 B1 至 B3 的核对结果。[本轮补注](../../../../build/I01-D02-T03/B4/annotations.diff)按 L0 去除整行注释和行末字段说明后与 A4 的代码字节、原换行及预处理指令一致。无反斜杠续行、行号依赖或构建参数变化。

| 文件 | 核对与补注 | 消费者及失败结果 |
|---|---|---|
| [ObjectFields.hpp](../../../../Editor/Panels/ObjectFields.hpp) | 区分表面和选项条件、借用期、无异常约束、同轮序号与整槽范围 | 绑定不跨轮比较，原操作保留自持条件。单项重置不取代同槽其它项 |
| [ObjectFields.cpp](../../../../Editor/Panels/ObjectFields.cpp) | 有效材质按需取值、网格缺席与关闭投射阴影、下拉项按住与选择、反向绘制及按下移焦 | 追到 [EditorSession](../../../../Editor/Session/EditorSession.cpp) 的逐笔通知、ApplyObject 和 CanApplyButton。失效不复活，移出释放不回滚已确认的另一字段 |
| [PhysicalInspector.cpp](../../../../Editor/Panels/PhysicalInspector.cpp) | 槽枚举范围、薄膜恢复、MASK 两种入口及解除条件 | 追到 [Scene 求值](../../../../Engine/Scene/SceneMaterial.cpp)、[BLEND 准入](../../../../Engine/Renderer/View.hpp)、[图像合入](../../../../Editor/Commands/PhysicalEdits.cpp)、[历史](../../../../Editor/Commands/EditHistory.cpp)及 [v1 写出](../../../../Editor/Session/SceneDocumentWrite.cpp)。已有覆盖可清除，采样项需持续存在有效图像 |

## B 的验收

- 版本与正式问题处置　B1 首审 A1，CR-001 至 CR-007 均开放。请 A 保留本轮注释和证据，逐项自检并登记新候选，交维护者调度 B 复核。
- 代码正确性与证据　首审未通过。上列正常对照仅覆盖相应操作，未签收。
- 注释可读性与未覆盖项　本轮完整文件核对与补注完成。整改后的输入资格、提交时序、数值转换和恢复入口待复核，未签收。

**B2 复核 A2**　CR-001 至 CR-004、CR-006、CR-007 通过。CR-005 退回，新增 CR-008。无撤回。请 A 保留历轮证据和注释，沿两项编号整改、自检并登记新候选。

- 代码正确性　未通过，7.2 未签收。
- 注释可读性　B2 补注完成，待随整改核实输入失效、请求身份与旋转拒绝，7.3 未签收。

**B3 复核 A3**　[候选及覆盖](#b3) · [本轮补注](#b3-annotation)。CR-001 至 CR-004、CR-006 至 CR-008 通过。CR-005 沿原编号退回，新增 CR-009，无撤回。请 A 保留原证据和补注，分别处理条件失效与跨字段移焦，完成自检并登记新候选。

- 代码正确性　有可复现的错写与漏交，退回整改，7.2 未签收。
- 注释可读性　已核对并补注 A3，整改后的字段资格、重置与确认时序尚待复核，7.3 未签收。

<a id="b4-result"></a>
### B4 · 2026-12-28 双项签收

**签收版本**　I01-D02-T03 · `improve-object-inspector-editing`，分支 `v2.0`，基准 `113e57a3e1ea4823739e54235c3d944718bf2ec8`。两项均签收 A4 加 B4 纯注释后的同一工作树。[最终 2,037 份输入](../../../../build/I01-D02-T03/B4/signed-inputs.json)的 `sourceId` 为 `33bf74584ae8109f1ec329a71f045977d71885edb214c1712b03a2955d7c64fb`，清单 SHA-256 为 `33cc1974b4668ca364cd2cfeb8942c2282b5663b5216c0d2e935e697bf17d45d`。程序、证据与限制见 [B4 实跑](#b4)。

- **7.2 代码正确性　已签收。** CR-001 至 CR-009 均已修正并复核通过，无撤回、无遗留正式问题。除上述 CR-005、CR-009 外，[反向选色与历史](../../../../build/I01-D02-T03/B4/held.log)覆盖 CR-001，[会话](../../../../build/I01-D02-T03/B4/session.log)、[邻近边界](../../../../build/I01-D02-T03/B4/more.log)和[来源](../../../../build/I01-D02-T03/B4/resource.log)覆盖 CR-002、CR-003、CR-004、CR-006 的首样拒绝与发布、完整粘贴、换轴及锥角。[非活动覆盖](../../../../build/I01-D02-T03/B4/adjacent.log)复验 CR-007 单项清除、重放与实例隔离，同时核对相邻输入、保存期间草稿和过期下拉。[旋转](../../../../build/I01-D02-T03/B4/precision.log)复验 CR-008 两轴 24 组下溢、草稿与精确姿态、修正和重做。
- **7.3 注释可读性　已签收。** [完整文件覆盖](#b1-annotation)、[B2](#b2-annotation)、[B3](#b3-annotation)与[本轮补注](#b4-annotation)覆盖本 change 的第一方文件及直接消费边界。已核实使用条件、提交和失效顺序、拒绝后状态，无未补的正式说明项。第三方及生成物仅核对接入和证据身份。

OpenSpec 严格校验通过 1/1 和 58/58。已核对暂存与未暂存差异、未跟踪文本及 [11 份文档的链接与勾选](../../../../build/I01-D02-T03/B4/links.py)。仅新增 CR-005、CR-009 的 B 复核勾选和 7.2、7.3，任务进度 21/23。

待维护者调度 A 执行 8.1、8.2。产品或构建输入若变化，保留现场并将受影响范围交 B 复核。本次未执行最终验证、规格同步、归档或 Git 提交。

A 将最终验证记入 change tasks，按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)留存签收记录后复位。
