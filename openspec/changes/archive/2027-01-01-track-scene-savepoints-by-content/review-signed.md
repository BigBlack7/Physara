# Code Review

[当前工作](../../../../Docs/Iteration.md#current-stage) · [审查规范](../../../../.agents/skills/physara-review/SKILL.md) · [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) · [调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)

<a id="handoff"></a>
## 本轮交接

| 项目 | 记录 |
|---|---|
| 状态、轮次与下一责任人 | [B2 已签收](#b2-signoff)。[CR-001](#cr-001)、[CR-002](#cr-002) 均已复核通过。待维护者调度 Agent-A 核对签收输入并执行任务 8.1–8.3 |
| 完整任务编号、change 与审查边界 | [I02-D02-T02](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t02) · [track-scene-savepoints-by-content](proposal.md) · [设计](design.md) · [任务](tasks.md)。仅内容保存点、其实际消费者及原版本保护 |
| A / B 会话及候选版本 | Agent-A · [A2](#a2)，`v2.0@5e5ef4aacf47daf04950720e46187f80a4f5edb4` 上的[实际候选](../../../../build/I02-D02-T02/A2/candidate.json)。Agent-B · B1 首审 [A1](#a1)，B2 复核 A2。签收 [A2 加 B2 注释的工作区](../../../../build/I02-D02-T02/B2/signed-inputs.json)。A 实际档位、模型与推理级别待确认 |
| A 建议的审查档位 | **X · GPT-6.3 Astra · max**。复核沿用首审建议。一次输入可能跨过保存回执，或在手势释放后立即请求替换场景。需组合重放按钮命中、交换资格、内容保存点和旧版本授权，防止误退或误放弃编辑 |
| B 实际审查配置 | B1 首审、B2 复核均为本 Codex 会话，实际档位、具体模型及推理级别待确认。X 为 A 的建议 |
| 检查入口、覆盖与限制 | [B2 独立复验](#b2) · [签收核对](../../../../build/I02-D02-T02/B2/verify.py) · [A2 复核入口](#a2) · [回归汇总](../../../../build/I02-D02-T02/A2/audit.log) · [A1 输入及复测](#a1) · [A1 自检](tasks.md#a-checks) · [原始清单](../../../../build/I02-D02-T02/candidate.json) · [B1 实跑与限制](#b1) · [B1 输入与证据](../../../../build/I02-D02-T02/B1/review-inputs.json) |

<a id="b2"></a>
## B2 · 2027-01-01 · 独立复验

**实际差异**　核对当前 T、前置 T01、change 和唯一工作树。改动前运行 `python -X utf8 -B build/I02-D02-T02/A2/manifest.py` 与同目录的 `audit.py`。A2 清单 SHA-256 为 `76fb0a1393f719ca1526d8334fa408fb307d58cbef6d7676af8252cc0fc4f596`。暂存 0、未暂存 14、未跟踪 8。对照 B1 留存的完整文件，产品仅改关窗提示宽度和两条手柄释放路径，其余差异限交接、计划和任务状态。A1、B1、A2 的 218、39、234 份登记证据均匹配。保留 B1 的逐文件审查、保存点比较、文件保护与版本准入证据。

**独立实跑**　Windows x64，MSVC 19.44、C++20、Release /MT。在 [B2](../../../../build/I02-D02-T02/B2/) 将[首审用例](../../../../build/I02-D02-T02/B2/setup.py)重新[链接](../../../../build/I02-D02-T02/B2/compile.ps1)到 A2 正式编辑器库。用隔离项目和用户设置复跑[内容与文件](../../../../build/I02-D02-T02/B2/content.log)、[关窗和五种手柄顺序](../../../../build/I02-D02-T02/B2/replay.log)，核对 5 张 FrameOutput。两项处置见下方原编号。

**组合回归**　[输入及断言](../../../../build/I02-D02-T02/B2/joint.hpp)与[磁盘核对](../../../../build/I02-D02-T02/B2/joint-run.py)。[OpenGL 跨轮拖动](../../../../build/I02-D02-T02/B2/chain/window.log)与 [Vulkan 同批按下和释放](../../../../build/I02-D02-T02/B2/vkChain/window.log)均在释放前插入 Ctrl+N，释放后同批 Ctrl+S、Ctrl+Z、Ctrl+N。活动手势和保存占槽期间均未误新建。当前 X 回到 0，连续两次关窗只出现一个等待弹窗。按住 Cancel 跨成功回执，原位松开即取消，星号保留。两份文件的 X 均为 0.5182723999023438，重做后无星号，新的关窗请求获准。[另一组](../../../../build/I02-D02-T02/B2/ev/window.log)先改曝光至 +2 EV，再将手柄拖回原位并同批新建。仍提示一次，取消后选择保留，撤销曝光并同批新建才直接切换，原文件未写入。

**限制**　B2 的原生重放使用隐藏窗口、受控焦点和输入。手柄使用实际受光画面与命中，取图使用实际合成和读回。需要可控保存时点时沿用 A2 的第二次编码前等待，未引入产品开关。会话级关窗用例控制取回时点及交换回报。可见窗口复用 [A2 四次回放](#a2-close)，已复算 32 张截图及各次保存文件。双倍缩放使用逻辑输入，未验证跨屏 DPI、全部驱动、性能或 D02 整体验收。

<a id="a2"></a>
## A2 · 2027-01-01 · 整改自检后交回复核

**候选核对**　整改前[核对 B1](../../../../build/I02-D02-T02/A2/initial.log)并保留[当时 22 份输入](../../../../build/I02-D02-T02/A2/before/)。基准、暂存 0、未暂存 14 和未跟踪 8 的路径与 [A1 清单](#a1)一致，含两份 SceneSavepoint 源文件和 6 份 change 工件。相对 B1 只改 [DocumentPanel](../../../../Editor/Panels/DocumentPanel.cpp#L302)、[EditorSession](../../../../Editor/Session/EditorSession.cpp#L1377)、[迭代入口](../../../../Docs/Iteration.md#current-stage)、[计划状态](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t02)、[任务](tasks.md)与本单。B1 在 9 份文件补写的注释均保留。12 份产品、构建及随包输入 SHA-256 为 `6eb57553d317175935be2c22d90fdcfa8085af04b26e474359d8bcf7797f35bc`。

**复核入口**　在仓库根、改动 A2 前运行 `python -X utf8 -B build/I02-D02-T02/A2/manifest.py`，核对[候选清单](../../../../build/I02-D02-T02/A2/candidate.json)、A1 的 218 份与 B1 的 39 份证据。仅复算行为记录用 `python -X utf8 -B build/I02-D02-T02/A2/audit.py`，见[结果](../../../../build/I02-D02-T02/A2/audit.log)。复演请另用隔离目录。[独立配置](../../../../build/I02-D02-T02/A2/config.log)和 [Release 构建](../../../../build/I02-D02-T02/A2/release.log)使用 VS 2022、x64、/MT，[再次构建](../../../../build/I02-D02-T02/A2/release2.log)后程序及编辑器库摘要不变。正式程序 SHA-256 为 `144ca2cd8bcb87dc39a82c43124f653f085240e5db06b991341dba6941e96513`。临时[编译](../../../../build/I02-D02-T02/A2/checks/compile.ps1)及[运行入口](../../../../build/I02-D02-T02/A2/checks/run.py)只在 A2 目录。

**交接检查**　OpenSpec 本 change 与全量严格校验通过（58/58），当前唯一活动 change，进度 15/19。本轮只勾原两项 A 整改框及任务 6.1。B 的 7.1 与最终验证、同步、归档均保留待办。

<a id="a2-close"></a>
### CR-001 · 取消命中与保存结果

- 用 B1 原程序复现[窄窗与右缘 2 次](../../../../build/I02-D02-T02/A2/before-owner.log)、[双倍缩放 1 次](../../../../build/I02-D02-T02/A2/before-extra.log)丢失。改后正式会话[原 12 组](../../../../build/I02-D02-T02/A2/checks/owner.log)和[补查 4 组](../../../../build/I02-D02-T02/A2/checks/ownerextra.log)无丢失。[增测 30 组](../../../../build/I02-D02-T02/A2/checks/edges.log)用[同一会话入口](../../../../build/I02-D02-T02/A2/checks/edges.cpp)在 390 宽、1280 宽拖至右缘、750 宽两倍逻辑缩放下分别验证成功和拒写。按住中心或距两侧各 1.5 像素、Tab 后 Enter、Esc 均一次取消。回执前后核对弹窗边界、按下和悬停身份或键盘焦点、文件内容、恢复后再次关窗。窄窗[帧记录](../../../../build/I02-D02-T02/A2/checks/pic10/window.log)中，等待和成功均为左 14、宽 362，按新布局在 (313, 382) 原位松开后弹窗消失，星号保留。
- [可见窗口回放](../../../../build/I02-D02-T02/A2/checks/close.py)在[仅延迟第二次编码的副本](../../../../build/I02-D02-T02/A2/controlled.cpp)中实际保存、添加组、再保存、撤销、重复请求关窗。对照 OpenGL 窄窗[按住](../../../../build/I02-D02-T02/A2/checks/narrow-opengl-1798734983947203300/held.png)、[成功](../../../../build/I02-D02-T02/A2/checks/narrow-opengl-1798734983947203300/settled.png)、[松开](../../../../build/I02-D02-T02/A2/checks/narrow-opengl-1798734983947203300/released.png)与右缘[成功](../../../../build/I02-D02-T02/A2/checks/moved-opengl-1798735011092386700/settled.png)、[拒写](../../../../build/I02-D02-T02/A2/checks/movedfail-opengl-1798735033646934100/settled.png)，另验 Vulkan [窄窗拒写](../../../../build/I02-D02-T02/A2/checks/fail-vulkan-1798735022946887300/settled.png)。[复算](../../../../build/I02-D02-T02/A2/audit.py)4 次共 32 张客户区截图，按住期间 Cancel 的 66 × 24 区域逐像素相同。松开后均在 Esc 前消窗，保存成功落一组，拒写仍为空且显示错误。再次关窗均正常退出。
- [原独立面板探测](../../../../build/I02-D02-T02/A2/checks/modal.log)在 750 宽、字号 32 仍有 2 例异常，保留给 B 核实。[不取回保存结果的对照](../../../../build/I02-D02-T02/A2/checks/modalcontrol.log)同样在松开前由帧外测宽引发 CPU 字体图集烘焙尺寸从 13 变 32，按钮右界 618 变 610。只将测宽移入帧内，[同样按下](../../../../build/I02-D02-T02/A2/checks/modalpaired.log)即生效。[帧内 CPU](../../../../build/I02-D02-T02/A2/checks/modalcpu.log)及[按编辑器配置动态字体](../../../../build/I02-D02-T02/A2/checks/modalvector.log)各 20 组通过，含等待页空白旧按下无效、新按下仅触发一次。见[对照生成方法](../../../../build/I02-D02-T02/A2/checks/paired.py)。不为探测造成的字体变化增加产品补偿，原 CR 仍交 B 复核。

<a id="a2-gizmo"></a>
### CR-002 · 手柄与同批快捷键

- 原程序在[释放后新建](../../../../build/I02-D02-T02/A2/before-gizmo0.log)、[回到保存点后新建](../../../../build/I02-D02-T02/A2/before-gizmo1.log)、[按下至新建全同批](../../../../build/I02-D02-T02/A2/before-gizmo4.log)分别漏提示、多提示、漏提示。按 [B1 顺序](../../../../build/I02-D02-T02/A2/checks/steps.hpp)复跑[五组](../../../../build/I02-D02-T02/A2/frames.log)。核对 FrameOutput，[移动到 X=0.518272](../../../../build/I02-D02-T02/A2/checks/pic0/Physara/Screenshots/FrameOutput-17987347358992723-4568-1.png)显示星号及 New Scene 的三项选择，[移回 X=0](../../../../build/I02-D02-T02/A2/checks/pic1/Physara/Screenshots/FrameOutput-17987347502957586-12264-1.png)直接进入新空场景。
- [追加计数和后续输入](../../../../build/I02-D02-T02/A2/checks/more.hpp)共 9 组。[有修改](../../../../build/I02-D02-T02/A2/combos.log)三种顺序均只提示一次，取消后原选择保留且能撤销。[无修改](../../../../build/I02-D02-T02/A2/clean.log)同批和分批均只换一次场景。两条路径中，提前按 Ctrl+N 均未越过活动手势。释放后同批 Ctrl+S、Ctrl+Z 分别核对[跨轮按住](../../../../build/I02-D02-T02/A2/checks/c12/window.log)及[本轮按下](../../../../build/I02-D02-T02/A2/checks/c13/window.log)，磁盘 X=0.5182723999023438，当前 X=0，保存结算后显示有修改。

**相邻回归与限制**　复跑[按下跨步骤](../../../../build/I02-D02-T02/A2/checks/handover.log)、[导航](../../../../build/I02-D02-T02/A2/checks/nav.log)、[键盘焦点](../../../../build/I02-D02-T02/A2/checks/keytransfer.log)、[旧按下及新授权](../../../../build/I02-D02-T02/A2/checks/gate.log)、[版本与目标变化](../../../../build/I02-D02-T02/A2/checks/targets.log)、[文件与项目入口](../../../../build/I02-D02-T02/A2/checks/routes.log)。未改保存点比较、文件提交和版本准入，其他覆盖沿用 A1 与 B1。手柄用[临时 Runtime](../../../../build/I02-D02-T02/A2/checks/runtime.py)向隐藏 OpenGL 窗口按序送入事件，使用[正式编辑器库](../../../../build/I02-D02-T02/A2/checks/runtime-inputs.json)、真实受光结果和手柄命中。可见窗口限本机 96 DPI，双倍缩放为受控逻辑输入。未验证跨屏 DPI、全部驱动或性能，不代替 D02 整体验收。

<a id="a1"></a>
## A1 · 2027-01-01 · 待首审

**版本**　基准为维护者已提交的 [T01](../2026-12-31-unify-scene-save-workflow/tasks.md#archive-result)。本次核对 `git diff --cached --name-only` 为空，`git diff --name-only` 有 14 份，`git ls-files --others --exclude-standard` 有 8 份，均属本 T。由[清单脚本](../../../../build/I02-D02-T02/manifest.py)按仓库相对路径和实际字节记录 SHA-256。首审修改前可在仓库根运行 `python -B build/I02-D02-T02/manifest.py` 比对 A1。仅核对产品用末尾参数 `product`，12 份变动的产品、构建及随包输入合计 `7f8d70e08d9f1e995ec76a87c8296dcc9e8a1ef06ac864b2105e6b9db3a9563a`。

| 差异 | 范围及用途 |
|---|---|
| 未暂存 · 编辑器 9 份 | [构建声明](../../../../Editor/CMakeLists.txt)，[EditHistory](../../../../Editor/Commands/EditHistory.hpp) 与[预览](../../../../Editor/Commands/EditHistory.cpp)，[关闭弹窗](../../../../Editor/Panels/DocumentPanel.cpp)，[状态](../../../../Editor/Session/SceneDocumentTypes.hpp)，[文档入口](../../../../Editor/Session/SceneDocuments.hpp)与[实现](../../../../Editor/Session/SceneDocuments.cpp)，[会话入口](../../../../Editor/Session/EditorSession.hpp)与[实现](../../../../Editor/Session/EditorSession.cpp) |
| 未暂存 · 文档 5 份 | [随包指南](../../../../Runtime/Runtime.md#edit)、[长期设计](../../../../Docs/Architecture/Scene.md#asset-persistence)、[迭代入口](../../../../Docs/Iteration.md#current-stage)、[计划](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t02)和本问题单 |
| 未跟踪 · 产品 2 份 | [SceneSavepoint.hpp](../../../../Editor/Session/SceneSavepoint.hpp) 和 [SceneSavepoint.cpp](../../../../Editor/Session/SceneSavepoint.cpp) 均须纳入候选 |
| 未跟踪 · change 6 份 | [.openspec.yaml](.openspec.yaml)、上表的提案、设计和任务，以及[文档增量](specs/scene-document-persistence/spec.md)和[改名增量](specs/editor-session-input/spec.md) |

**审查路径**　从 [v1 写出](../../../../Editor/Session/SceneDocumentWrite.cpp)、[打开候选](../../../../Editor/Session/SceneDocumentAssets.cpp)、[实体事务](../../../../Engine/Scene/SceneTransactions.cpp)与[主 View](../../../../Engine/Renderer/View.hpp)核对保存点。追到 [Workspace 顶栏与动作](../../../../Editor/Panels/Workspace.cpp)、[详情](../../../../Editor/Panels/WorkspaceFeedback.cpp)、[草稿恢复](../../../../Editor/Panels/DocumentSave.cpp)、[输入边界](../../../../Editor/Panels/PanelUi.cpp)、[运行循环的关窗和回执顺序](../../../../Runtime/Main.cpp)、[采样身份](../../../../Runtime/Benchmark.cpp)。文件发布和取消仍用 [ResourceIO](../../../../Engine/Core/ResourceIO.cpp)。

**复测入口**　仅查 `build/I02-D02-T02/` 清单中的必要材料。正式 [Release](../../../../build/I02-D02-T02/release2.log) 程序 SHA-256 为 `893fd94c9b16e4fd4ce3595469b84c9ef23a05efb8c8e082f4e149dead44dd06`。[回执脚本](../../../../build/I02-D02-T02/audit.py) 可直接用 `python -B build/I02-D02-T02/audit.py` 只读复算。复演另建目录、同样配置和夹具，勿覆盖 A1。优先核对下列反例。

1. [历史](../../../../build/I02-D02-T02/history.cpp)、[资源](../../../../build/I02-D02-T02/references.cpp)和[未结束手势](../../../../build/I02-D02-T02/gesture.cpp)。改名与 View 交错、显式零与继承、同路径源代、恢复稳定 ID、临时预览掩盖首值。见[正式窗口](../../../../build/I02-D02-T02/drag/protected.png)。
2. [五种动作的四种时序](../../../../build/I02-D02-T02/decisions.cpp)及[结果](../../../../build/I02-D02-T02/final-decisions.log)。成功前后活动版本不变但内容基线改变，或版本已变而内容恢复，分别核实文件和跟进次数。文件夹具原有并发移动顺序不稳定，分别看[固定目录失败](../../../../build/I02-D02-T02/final-pin.log)和[提交后目标失效](../../../../build/I02-D02-T02/final-ordered.log)。
3. [基准](../../../../build/I02-D02-T02/before/false-warning.png)与[正式候选](../../../../build/I02-D02-T02/candidate/details.png)实操对照。受控作业另查[等待](../../../../build/I02-D02-T02/finalhold/waiting.png)、[按住取消](../../../../build/I02-D02-T02/finalhold/beforeup.png)、[过期输入](../../../../build/I02-D02-T02/finalstale/result.png)、[拒写](../../../../build/I02-D02-T02/finalreject/result.png)。正式场景实操为 OpenGL。可见等待由临时程序延迟编码，覆盖 OpenGL 和显式 Vulkan，另有正式库与隐藏原生宿主定向验证。仅本机 1280 × 720、96 DPI，不代表所有桌面、驱动或性能，不替代 D02 整体验收。

<a id="b1"></a>
## B1 · 2027-01-01 · 独立首审未通过

**核对版本**　[I02-D02-T01 已归档](../2026-12-31-unify-scene-save-workflow/tasks.md#archive-result)。首审前在唯一工作树执行 `python -X utf8 -B build/I02-D02-T02/manifest.py`，HEAD、暂存 0、未暂存 14、未跟踪 8、22 份输入、218 份登记证据均与 [A1](#a1) 相同，含两份新源文件。清单 SHA-256 为 `41df0380b7b4491a156b604c9e0f0e3326be6522d180130e146a3d9d6df1ade0`。核对过正式程序和编辑器库。除 B 的注释、原问题单和任务 5.1、5.2 外，不改候选。

**实跑**　Windows x64、VS 2022 MSVC 19.44、C++20、Release /MT。临时程序在 [B1](../../../../build/I02-D02-T02/B1/) 用[编译脚本](../../../../build/I02-D02-T02/B1/compile.ps1)链接 A1 正式库。文件和用户设置均用隔离副本。下列源码行号按 B1 注释后工作区。

| 检查 | 直接观察与限制 |
|---|---|
| [内容与磁盘](../../../../build/I02-D02-T02/B1/content.cpp) · [回执](../../../../build/I02-D02-T02/B1/content.log) | 将实际 v1 写出值和保存文件按稳定 ID 对齐，并独立检查字段、版本、路径和动作。相机删除与恢复、绑定时的导航位姿、显式 false、零密度雾、关闭的 AO 预设、写入中连撤三步、仅 View 推进第二次保存点、分支改回、预览遮住修改、66 次改名及重开通过。同值新版本未复活旧 Open、放弃或覆盖许可。 |
| [关闭与回执](../../../../build/I02-D02-T02/B1/owner.cpp) · [12 组](../../../../build/I02-D02-T02/B1/owner.log) · [补查](../../../../build/I02-D02-T02/B1/ownerextra.log) | 隐藏 OpenGL 宿主，真实文件和会话，控制取回时点、输入、尺寸和交换回报。12 组中 2 组取消丢失，补查 750 × 720、2 倍逻辑缩放另 1/4 丢失，均见 CR-001。拒写、键盘取消、提前取消、重复关闭及恢复后的新请求按预期。独立面板[探测](../../../../build/I02-D02-T02/B1/modal2.log)还覆盖空白处按下和新按钮另行激活。其 750 宽拒写异常未在[会话对照](../../../../build/I02-D02-T02/B1/ownerextra.cpp)重现，不据此推断拒写也有缺陷。 |
| [手柄和新建](../../../../build/I02-D02-T02/B1/steps.hpp) · [运行入口生成方法](../../../../build/I02-D02-T02/B1/runtime.py) · [链接输入](../../../../build/I02-D02-T02/B1/runtime-inputs.json) | 隐藏 OpenGL，1280 × 720。仅在临时 Runtime 副本指定程序资源、注入焦点和有序输入、记录结果。正式编辑器与呈现路径取得实际受光图、手柄命中与提交票据。对照同批与分批，见 CR-002。 |
| [窗口取图](../../../../build/I02-D02-T02/B1/pictures.hpp) · [生成方法](../../../../build/I02-D02-T02/B1/picture.py) | 用真实图合成并读回 FrameOutput，复查下列两项。关窗例沿用 [A1 受控作业](../../../../build/I02-D02-T02/controlled.cpp)，核对过仅在第二次保存编码前等待。手柄例只打开场景。两次可见窗口启动均未取得前台焦点，未投入键鼠，未作 B1 可见实操结论。隐藏窗口输入及逻辑缩放受控，不能证明桌面焦点、实际跨屏 DPI 或所有驱动的表现。 |

**匹配复用**　重跑 `python -X utf8 -B build/I02-D02-T02/audit.py`，核对 9 次运行、78 张 RGB 图、场景正文和 4 份原件。对照基准误报、正式候选详情、拖动中关窗、等待及拒写截图。复查 [A1 五种动作](../../../../build/I02-D02-T02/final-decisions.log)、[资源代与稀疏覆盖](../../../../build/I02-D02-T02/final-references.log)、[比较计数和分配失败](../../../../build/I02-D02-T02/final-count.log)、[固定目录失败](../../../../build/I02-D02-T02/final-pin.log)和[保存成功后打开失败](../../../../build/I02-D02-T02/final-ordered.log)等原始结果。Vulkan 仅复用 A1 受控窗口记录。B1 未重跑 A 的全套程序、测试性能或作 D02 整体验收。

<a id="问题与整改"></a>
## 审查发现与整改

<a id="cr-001"></a>
### CR-001 [P2] 保存成功使关闭弹窗移位，按住的 Cancel 原处松开无效

- **位置与依据**　[DocumentPanel.cpp](../../../../Editor/Panels/DocumentPanel.cpp#L274) 274–305、436–448、527–531。对照[等待时取消关闭](specs/scene-document-persistence/spec.md#requirement-operate-scene-documents-from-the-product-workspace)和[异步反馈下保持交互目标](../../../specs/editor-session-input/spec.md#requirement-keep-interactive-targets-stationary-through-asynchronous-feedback)。占位只固定按钮相对正文的偏移。新提示更宽，自动扩宽后越出工作区，下一轮又触发居中。
- **触发与后果**　390 × 720，保存空场景，将关闭的 Bloom 阈值从 1 改到 3，普通保存未结算时撤销回 1，请求关窗。在等待页按住 `Cancel` 的 (336, 382)，等保存成功后原地松开。主 View 版本始终为 2，[磁盘](../../../../build/I02-D02-T02/B1/pic10/Assets/Scenes/Work.scene.json)为 3，星号正确重现。但弹窗左边从 37 移到 14，宽从 315 变 362。第 29 轮仍有原激活，已失去悬停，第 43 轮松开后弹窗仍在。用户需再次取消。未误退出或放弃。1280 × 720 预先把等待弹窗移至右边缘，按住按钮中心也可复现。
- **证据**　[时序](../../../../build/I02-D02-T02/B1/pic10/window.log) · [按住](../../../../build/I02-D02-T02/B1/pic10/Physara/Screenshots/FrameOutput-17987337329576173-10272-1.png) · [成功后](../../../../build/I02-D02-T02/B1/pic10/Physara/Screenshots/FrameOutput-17987337338162247-10272-2.png) · [原处松开](../../../../build/I02-D02-T02/B1/pic10/Physara/Screenshots/FrameOutput-17987337342766075-10272-3.png)。
- **修正与复验要求**　同一步骤、版本和外部布局不变时，保持有效取消的屏幕命中范围和焦点。以窄窗及拖至右缘两例分别验证成功、拒写，在按钮边缘和中心按住跨回执再松开，均应一次取消关窗，文件照常结算。另验 Esc、键盘取消、等待页空白处旧按下、新按钮重新激活及再次关窗，不能误放弃或误退。
- [x] A 已整改并自检
- A 修正与证据　[A2 复现及回归](#a2-close)。确认原占位只固定行内位置。[关窗步骤](../../../../Editor/Panels/DocumentPanel.cpp#L302)从首轮按当前字体和内边距预留三种提示的最大宽度，并限制到可用工作区。保留拖动、原有返回焦点和新决定的交换条件。取消仅撤销关窗。
- [x] B 已复核通过
- **B2 复核通过**　[原 12 组](../../../../build/I02-D02-T02/B2/owner.log)与[双倍缩放 4 组](../../../../build/I02-D02-T02/B2/ownerextra.log)无丢失，含窄窗、拖至右缘、成功、拒写及回执前取消。按实际按钮边缘重放，390 × 720 下[等待按住](../../../../build/I02-D02-T02/B2/wait/Physara/Screenshots/FrameOutput-17987354151871805-22708-1.png)与[保存成功](../../../../build/I02-D02-T02/B2/wait/Physara/Screenshots/FrameOutput-17987354160763000-22708-2.png)均为左 14、宽 362，[同一按下仍命中](../../../../build/I02-D02-T02/B2/wait/window.log)，[松开后](../../../../build/I02-D02-T02/B2/wait/Physara/Screenshots/FrameOutput-17987354165522535-22708-3.png)弹窗消失，星号仍在。核对并补充最小宽度、行内占位和拒写后明确关闭的说明。
- **区分探测异常**　[旧 CPU 探测](../../../../build/I02-D02-T02/B2/modal.log)在 750 宽仍有两例失败。[推迟取回执至松开后](../../../../build/I02-D02-T02/B2/modalcontrol.log)仍在第 37 帧发生字体烘焙尺寸 13 → 32、按钮右界 618 → 610。仅把测宽移入帧内，[相同按下](../../../../build/I02-D02-T02/B2/modalpaired.log)即能取消。[帧内 CPU](../../../../build/I02-D02-T02/B2/modalcpu.log)与[正式动态字体配置](../../../../build/I02-D02-T02/B2/modalvector.log)各 20 组通过，旧空白按下均无权退出，新点击只触发一次。帧外测宽造成的偏差不计为产品缺陷。B1 原生移位已由 A2 修复，保留原发现。

<a id="cr-002"></a>
### CR-002 [P2] 手柄释放后同批 Ctrl+N 仍按释放前的修改状态处理

- **位置与依据**　[EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp#L1376) 1365–1390、[1694](../../../../Editor/Session/EditorSession.cpp#L1694)、[1749–1756](../../../../Editor/Session/EditorSession.cpp#L1749) → [Workspace.cpp](../../../../Editor/Panels/Workspace.cpp#L1124) → [DocumentPanel.cpp](../../../../Editor/Panels/DocumentPanel.cpp#L39) 39–50。两条释放路径刷新撤销资格，却沿用布局时的 `snapshot.document`。[新请求应按当前内容处理](specs/scene-document-persistence/spec.md#requirement-operate-scene-documents-from-the-product-workspace)，[快捷键按事件顺序判断](../../../specs/editor-session-input/spec.md#requirement-dispatch-each-editor-trigger-to-one-eligible-action-owner)。
- **触发与后果**　打开参考场景，选 `day`，在可命中的 X 轴上按下 (580, 409)，在同一批依次送入移动至 (619, 409)、松开、Ctrl+N。X 变为 0.518272，已有星号，工作区却直接请求新建。[文档层](../../../../Editor/Session/SceneDocuments.cpp#L453)拦下替换，显示 `Scene file error`，未提供保存、放弃或取消。反向先预览到 0.518272，再同批移回按下点、松开、Ctrl+N。X 已为 0，星号已消失，仍要求再次确认 New。两次都保留原场景，未发现数据丢失。
- **证据**　[新增差异](../../../../build/I02-D02-T02/B1/gizmo-opengl-0.log)及[文件错误画面](../../../../build/I02-D02-T02/B1/pic0/Physara/Screenshots/FrameOutput-17987337660957242-7708-1.png)，[回到保存点](../../../../build/I02-D02-T02/B1/gizmo-opengl-1.log)及[多余确认](../../../../build/I02-D02-T02/B1/pic1/Physara/Screenshots/FrameOutput-17987337514496696-4056-1.png)。仅把 Ctrl+N 留到后续轮次，[有差异时正常提示](../../../../build/I02-D02-T02/B1/gizmo-opengl-2.log)，[无差异时直接新建](../../../../build/I02-D02-T02/B1/gizmo-opengl-3.log)。[按下至新建全部同批](../../../../build/I02-D02-T02/B1/gizmo-opengl-4.log)也漏提示。
- **修正与复验要求**　正常结束手势后，后续快捷键须读到刚提交的内容状态和版本。保留文档层的独立准入及旧授权检查。复跑上述五种顺序，新增修改时恰好提示一次，取消后原编辑可撤销。精确回到保存点时只新建一次。再验释放前的快捷键仍归活动手势，释放后 Ctrl+S 与撤销仍按顺序处理。
- [x] A 已整改并自检
- A 修正与证据　[A2 复现及回归](#a2-gizmo)。确认两条路径只更新历史资格，文件快捷键读到布局时的文档状态。[原手势结束](../../../../Editor/Session/EditorSession.cpp#L1384)和[本批按下再释放](../../../../Editor/Session/EditorSession.cpp#L1753)结算后复用同一快照刷新逻辑，带回内容状态、版本、选择和历史资格。未提前派发快捷键，文档层继续独立核对替换和旧授权。
- [x] B 已复核通过
- **B2 复核通过**　按 B1 原坐标及[事件顺序](../../../../build/I02-D02-T02/B2/steps.hpp)实跑 OpenGL 五组。[产生差异](../../../../build/I02-D02-T02/B2/edit/Physara/Screenshots/FrameOutput-17987354317483414-18388-1.png)时星号和三项处置同时可见，[移回起点](../../../../build/I02-D02-T02/B2/back/Physara/Screenshots/FrameOutput-17987354465948846-36044-1.png)直接进入新空场景。与分批的[修改](../../../../build/I02-D02-T02/B2/splitEdit/window.log)、[还原](../../../../build/I02-D02-T02/B2/splitBack/window.log)一致。[全部同批](../../../../build/I02-D02-T02/B2/oneBatch/window.log)仍只出现一次新建提示。核对 A2 取消后撤销和[跨后端组合回归](#b2)。补明快照借用及释放后处理范围，未放宽既有决定的版本检查。

## B 的注释覆盖

| 文件或模块 | 职责与接口合同 | 流程、失败状态与剩余缺口 |
|---|---|---|
| [SceneSavepoint.hpp](../../../../Editor/Session/SceneSavepoint.hpp) / [cpp](../../../../Editor/Session/SceneSavepoint.cpp) | 补完整快照、唯一 ID、构造失败时点、稳定引用和缓存有效期 | 对照 v1 写出、打开恢复、Scene 校验及主 View 请求。补非聚光灯锥角前提、同步借用、View 提前返回后仍需核对 Scene 的原因 |
| [SceneDocumentTypes](../../../../Editor/Session/SceneDocumentTypes.hpp)、[SceneDocuments.hpp](../../../../Editor/Session/SceneDocuments.hpp) / [cpp](../../../../Editor/Session/SceneDocuments.cpp) | 补状态重取、活动引用失效和保存版本与内容基线的分工 | 核对安装、同次捕获、文件槽、取消竞争及跟进失败。补在途标记成立条件及成功后保留的基线 |
| [EditHistory.hpp](../../../../Editor/Commands/EditHistory.hpp) / [cpp](../../../../Editor/Commands/EditHistory.cpp) | 补手势占用与可恢复差异的区别，保留首末值、单实体采样、清理和重放说明 | 核对拖回起点、拒绝、恢复失败和相机回退。快捷键重新取值见 CR-002 |
| [EditorSession.hpp](../../../../Editor/Session/EditorSession.hpp) / [cpp](../../../../Editor/Session/EditorSession.cpp) | 补状态副本的观察时点、关窗入口与布局前回执顺序 | 核对切项目、暂停、手势、关闭重入与 Runtime 退出。CR-002 修正后须重核两处交接说明 |
| [DocumentPanel](../../../../Editor/Panels/DocumentPanel.cpp) | 补取消关窗与取消写入的区别、等待页为何逐轮撤销决定资格 | 将占位说明限定为行内偏移。核对草稿恢复、决定和返回输入分界。CR-001 修正后须再核对弹窗定位 |
| [Editor 构建](../../../../Editor/CMakeLists.txt)与[随包指南](../../../../Runtime/Runtime.md#edit) | 保留目标和依赖说明。新增两份源文件均已纳入正式库 | 通读本轮产品文件及文档和 change，核对架构、操作说明、顶栏与详情、采样摘要及文件提交边界。未改构建、指南或规格 |

**注释验证**　[逐行核对](../../../../build/I02-D02-T02/B1/verify.py)以 A1 原字节为基准，9 份 C++ 文件仅行注释变化，未触及宏、续行、指令或生成输入。按 `manifest.py product` 的 12 份输入口径，B1 注释后 SHA-256 为 `e590fe3f58ce1462f467d54f30534118f225ae8ee7bdb00b0d4289366632fde7`。行为证据使用 A1 正式库，B1 未重建正式程序。仅在整改前可用 `python -X utf8 -B build/I02-D02-T02/B1/verify.py` 校对本轮快照。

**B2 注释复核**　上表保留首审覆盖。[DocumentPanel](../../../../Editor/Panels/DocumentPanel.cpp#L302) 核对从动作时点的内容判断到本帧测宽、按下与松开、拒写后明确选择 Close。[EditorSession](../../../../Editor/Session/EditorSession.cpp#L1376) 核对状态副本、释放后剩余事件及[同批完成](../../../../Editor/Session/EditorSession.cpp#L1753)后的动作资格。与 A2 比较，仅这两份源文件的行注释变化，宏、续行、指令、构建与随包输入未变。

<a id="b2-signoff"></a>
## B 的验收

- **签收版本**　2027-01-01，Agent-B · B2。I02-D02-T02 · `track-scene-savepoints-by-content`，`v2.0@5e5ef4aacf47daf04950720e46187f80a4f5edb4` 上 A2 加 B2 注释。12 份产品、构建及随包输入 SHA-256 为 `8bc25c9c4a0301c0f35007ecdf96a9803720f8d23fead549662da76b0b750ff5`。详见[签收清单](../../../../build/I02-D02-T02/B2/signed-inputs.json)。收尾改动前用 `python -X utf8 -B build/I02-D02-T02/B2/verify.py` 核对，末尾加 `product` 仅核对登记的产品输入。
- **代码正确性已签收**　CR-001、CR-002 均已整改并独立复验通过，无撤回、未关闭项或新增正式问题。范围为[本轮保存点、实际消费者及原版本保护](#b2)。行为证据来自 A2 构建及上述受控复演，B2 纯注释按 L0 验证，未重新构建正式程序。
- **注释可读性已签收**　首审覆盖及两处整改说明均已核对，未遗留已知注释缺口。后续产品或构建输入变化须交回 B 核对受影响范围。

A 将最终验证记入 change tasks，按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)留存签收记录后复位。
