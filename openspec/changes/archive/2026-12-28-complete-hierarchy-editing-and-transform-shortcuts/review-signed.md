# Code Review

[当前工作](../../../../Docs/Iteration.md#current-stage) · [审查规范](../../../../.agents/skills/physara-review/SKILL.md) · [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) · [调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)

<a id="handoff"></a>
## 本轮交接

| 项目 | 记录 |
|---|---|
| 状态、轮次与下一责任人 | 2026-12-28 · **[B12 已签收代码正确性与注释可读性](#b12-result)**。CR-001 至 CR-005 均复核通过。交 A 核对签收输入并做最终验证，8.1、8.2 保留待办。 |
| 完整任务编号、change 与审查边界 | [I01-D02-T02](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t02) · [complete-hierarchy-editing-and-transform-shortcuts](proposal.md) · [设计](design.md) · [层级增量](specs/editor-domain-edits/spec.md) · [输入增量](specs/editor-session-input/spec.md)。仅此 T 的层级操作、显隐与命中寿命、变换及聚焦快捷键。 |
| A / B 会话及候选版本 | Agent-A · **`I01-D02-T02-A12`**。分支 `v2.0`，基准 `05e892e5b61bdf8fa5003ce87f1bac513517d292`，与本地 `origin/v2.0` 相差 0 / 0。产品输入 ID `a2012912fb7b0b1b5136c2ce0ee196fdf3cc833728291ca990d46814df94a324`。接手时 35 份输入与 [B11 验收调整后的清单](#b11-result)一致。B12 签收输入见[补注记录](#b12-comments)。 |
| A 建议的审查档位 | **本次 Y · GPT-6.3 Astra · `xhigh`**。B11 及以前的 X 建议留在下行。当前剩余 P2 可分项验证，重点复核两侧父链的量级检查、常规镜像和非均匀缩放、三轴往返、失败后版本与重做，以及求解器删减后的注释。 |
| B 实际审查配置 | B1 首审、B2 至 B12 复核 · Agent-B 独立于 A。实际档位、具体模型和推理级别待确认。A 本次建议 Y，此前建议 X。 |
| 检查入口、覆盖与限制 | [B12 复验与限制](#b12) · [双项签收](#b12-result) · [A12 候选与复查入口](#a12) · [常规结果与拒绝边界](#a12-evidence) · [CR-001 当前验收](#b11-scope) · [B11 复验与限制](#b11) · [B11 处置](#b11-result) · [A11 候选与复查入口](#a11) · [位移、往返与限制](#a11-evidence) · [B10 实跑与限制](#b10) · [B10 处置](#b10-result) · [A10-R2 候选与复查入口](#a10) · [位移、窗口与限制](#a10-evidence) · [B9 实跑与限制](#b9) · [B9 处置](#b9-result) · [A9-R2 候选与复查入口](#a9) · [原点和缩放复验](#a9-evidence) · [B8 实跑与限制](#b8) · [B8 处置](#b8-result) · [A8 候选与复查入口](#a8) · [跨层复验与限制](#a8-evidence) · [B7 实跑与限制](#b7) · [B7 处置](#b7-result) · [A7 候选与复查入口](#a7) · [回归与限制](#a7-evidence) · [B6](#b6) · [B6 处置](#b6-result) · [A6](#a6) · [任务](tasks.md#a12) · [CR 原记录](#问题与整改) · [B5](#b5) · [B5 处置](#b5-result) · [A5](#a5) · [B4](#b4) · [A4](#a4) · [B3](#b3) · [A3](#a3) · [B2](#b2) · [A2](#a2) · [B1](#b1) · [A1](#a1)。 |

<a id="b12"></a>
### B12 · 最终复验与限制

2026-12-28 · [I01-D02-T02](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t02) · [complete-hierarchy-editing-and-transform-shortcuts](tasks.md#b12)。编辑前运行 [A12 只读核对](#a12)，分支、基准、0 份暂存、26 份未暂存和 9 份未跟踪输入均匹配。对照 B11 调整后的清单，24 份产品与构建输入中仅下述[四份 Scene 文件](#b12-comments)变化。复核架构、迭代入口、计划、tasks 与本单的实际差异。沿用原 CR 证据，按[当前标准](#b11-scope)和[重挂规格](specs/editor-domain-edits/spec.md)判定。

**CR-001**　独立复跑 A12 的四个 Release 程序。主检查、常规场景、身份与历史分别通过 1,153、555、48 次断言。相机专项 2 次通过、6 次按预期拒绝，输出和文件与交接相同。覆盖首审相机偏移、后代放大、成环、零轴、剪切、刚体方向冲突、过期文档和句柄。另用同组 26 份库编译 `branch.cpp`，只让一侧祖先先加再减 3×10⁷ m。两侧父级世界值相同，旧侧或新侧有风险时直接应用和计划提交均明确拒绝。改动祖先后撤销、重做也拒绝，记录、相机、版本和待发渲染变更不动。恢复祖先后可重放。同父、KeepLocal 和无朝向约束的旋转镜像组对照通过。

| 正式编辑器，后端与 A 对调 | B 独立复验 |
|---|---|
| Vulkan `Meter` | 带来源和槽 0 覆盖的 Arm 换入旋转且缩放 (−2, 3, 4) 的 Mirror，再移到根。按 v1 存档从子到父变换原始顶点，最大位移 1.85×10⁻¹⁵ m 以内。 |
| OpenGL `Depth` | 走 (1, 4, 32) m 三轴往返，最大位移 1.48×10⁻¹⁴ m 以内。返回 Anchor 后 X 存为 −1.0000000000000018 m，检查器显示 −1.0000 m。 |
| OpenGL `TrimWide` | 拖到 Mirror，Edit 显示位置精度不足。`Sreason.png` 可见完整原因。Arm 仍在 Anchor 下，局部平移为零。旧重做恢复 Earlier，撤销后与拒绝时的另存均匹配 CPU 重开样本。 |
| Vulkan `Cancel` | 同父、自身、后代、空白、视口、Esc 和失焦均保留原状态，无拾取穿透。重做仍只恢复原改名。 |

前两组各两步，每步一次撤销和重做，重开后继续操作。逐 ID 核对原点、绕序、相机与光源、来源和覆盖。参考模型节点 1 的 2,160 个索引引用 423 个顶点。视线、上方向、方向灯和聚光灯方向差均为 0°。四组共 146 次有坐标记录的按下与释放符合请求，17 份另存与 A 的对应文件同字节，602 × 556 画布共 30 组对照无像素变化。字节和像素相同仅为实测结果。

**其它原例与回归**

- [CR-002](#cr-002)　`rotate`、`scale` 在 359、370 批释放并切工具，旧手柄未绘制，也未获命中资格。新工具显示后 386、399 批才启动手势。`groupId` 的撤销和按下实际分在 372 / 373 批。另在 Vulkan 377、OpenGL 363 批分别将撤销和按下放在同批，均未捕获，重做恢复 X ≈ 1.0631 m。两端等新图后再按均可移至 X ≈ 0.5449 m。
- [CR-003](#cr-003)　正式 OpenGL 持续按住 W，保持焦点跨 720 → 0 → 720。前后场景同字节，撤销直接回到原 camera。
- [CR-004](#cr-004)　普通入口 `held` 和窄栏 `compact` 按住期间，外部编辑将同一实体 A 隐藏，旧释放均报告冲突。句柄保持 0.1，文档代 2 → 2，撤销后立即可见，文档代为 3。后续普通显隐可撤销。
- [CR-005](#cr-005)　正式 Vulkan `long` 和 OpenGL `nullid` 显示 `...[shortened]` 与 `A\x00rm`，`.parent` 和拒因完整。A12 先报精度不足，因而整段提示与旧图不同。身份和字段与 B6 对照，原因按换行与本轮 `TrimWide` 对照。另存保留原 2,050 字节或内嵌零字节的 ID、来源和全部实体值。

**范围与复查**　Windows x64、MSVC 19.44、静态 CRT、Release、1280 × 720、96 DPI。正式窗口 8 个，同版受控观察窗口 9 个，均退出 0。267 张客户区截图、28 份另存，观察程序的 4 次读回均有完成和退休记录。双端设备信息取自已核对的 A12 三帧回执，均为 RTX 4080 Laptop GPU，LUID 相同。未重跑 Debug、其它设备和 DPI、极端浮点排列或全套历史时序。精度检查可能保守拒绝大坐标操作。网格有残差时仍可逐面检查，未测大网格开销。

从仓库根依次运行 `python -X utf8 -B build/I01-D02-T02/A12/final/verify.py --receipts` 核对留存版、`python -X utf8 -B build/I01-D02-T02/B12/evidence.py` 核对实测证据、`python -X utf8 -B build/I01-D02-T02/B12/audit.py` 核对签收工作区。`build/I01-D02-T02/B12/` 下的 `routes.json` 对应各窗口的输入、位置或时序日志、截图和退出记录。`evidence.json` 内 492 项，SHA-256 `ee4ea24577b6b2612d6fb3c2f07c48b46bc0940c5df4b67f7278491ddfccc101`。观察程序首次链接后的校验沿用旧清单字段而停止，按 A12 的 `linked` 逐项核对 26 份库、8 份对象与 4 份观察源码后才运行。

<a id="a12"></a>
### A12 · CR-001 简化整改与复查入口

2026-12-28 · [I01-D02-T02](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t02) 的前置 [T01](../2026-12-26-align-viewport-preview-and-selection/tasks.md#archive-result) 已归档。唯一活动 change 为 [complete-hierarchy-editing-and-transform-shortcuts](tasks.md#a12)。依据[维护者调整的验收表](#b11-scope)、[原设计](design.md#parent)、[重挂增量](specs/editor-domain-edits/spec.md)和[静态场景](../../../specs/static-scene/spec.md)复查。保留原编号、提交和拒绝语义，未改变文档读入范围、v1 格式或其它大世界能力。

**只读复查**　在首次编辑前从仓库根运行 `python -X utf8 -B build/I01-D02-T02/A12/final/verify.py`。加 `--receipts` 可在后续编辑后核对留存版，现场差异另查。下文路径相对 `build/I01-D02-T02/A12/`。复跑请另用独立目录与新保存名。

- **接手**　先核对 `../B11-scope/audit.py`、`../B11/evidence.py` 和 `../A11/final/verify.py --receipts`。`incoming.json` 与 `../B11-scope/inputs.json` 同字节。补注后产品输入 `6c7ebc69dedfb89767f27cd0a5dab5c20f658c7f8b13c465fbf1ec2b6f4659e8`，验收调整仅涉及本单。原 1,334 项 B11 证据、604 份运行输入及 A11 的 4,503 项证据保持不变。
- **差异**　`index.json` 索引 `handoff.json`、`handoff/` 和 `handoff.diff`。相对基准暂存 0、未暂存 26、未跟踪 9。另纳入 `Editor/Commands/HierarchyEdit.cpp`、对应头文件、`Editor/Panels/Hierarchy.cpp` 和 6 份 change 工件。交付的 24 份产品与构建输入与 `revised.json` 一致。`from-B11.diff` 包含下述四份 Scene 文件、[架构](../../../../Docs/Architecture/Scene.md#scene)、迭代入口、计划、tasks 和本单的实际差异。
- **注释**　[B11 补注](#b11-comments)原文完整保存在 `incoming/Engine/Scene/`，由 `../B11/annotations.diff` 与 A11 逐字节验证。保留仍适用的朝向、记录、重放、几何和失败说明。随已删除代码退役的搜索、临时存储和余量说明可从原件复查。未动 B 的历史正文、实际配置与勾选。
- **构建与证据**　独立 `confirm/` 工程，VS 2022、MSVC 19.44.35228、SDK 10.0.26100.0、静态 CRT、x64。`configure.log`、`asset.log`、`scene.log`、`release.log`、`debug.log`。两配置各 27 份库、438 个安装文件，含 381 个 Shader 包和 13 个 PNG。实跑的四个检查程序都使用同一组 26 份 Release 库。Release 与 Debug 主程序 SHA-256 分别为 `f04d44aa1bc1a5410a5f6eb13e78110c376875bf8394ed3bd5c0655fdfc0ddc7`、`3e5f65b8fcfa0bb1b6eb5f0cdbe2ac495586a274d2fe623a27fa057398d496bf`。
- **回执**　`final/products.json`、`final/results.json`、`final/evidence.json` 的 SHA-256 依次为 `61d18ebe972528693c7e82ad6fc6cda82b66d1710fa3b5cbca923e474ef43a2f`、`4c10ccb682cd9f40215f373c5a1d8e5b31603ede8a3c8129baa803328d0a322c`、`8dabf079fde21b6267b1717f201a5072afd5699ca1784df2dbc6a781a75608f7`。登记 256 项证据。`validation.json` 核对进度 20/24、严格校验当前 1/1 和全量 58/58、12 份文件共 1,055 个链接及 544 个锚点，暂存、未暂存差异和 9 份未跟踪文本检查均通过。

<a id="a12-evidence"></a>
### A12 · 常规重挂、精度拒绝与限制

**独立判断**　`before/` 用已核对的 B11 原程序和夹具复跑 `oneSideA11`，日志与 B11 同字节。`SeparateWideX` 在两个已舍入世界原点相同的情况下接受错误局部值，归零后实际网格和镜头偏移约 0.96 m。后置世界矩阵比较无法排除这类误写。[B11 反例](#b11-shift)成立，沿 P2 采用保守拒绝。

**删减和判断位置**　[计划](../../../../Engine/Scene/Scene.cpp)只向[变换求解](../../../../Engine/Scene/SceneTransform.cpp)传入已提交的世界值。[内部声明](../../../../Engine/Scene/SceneState.hpp)明确只给出候选。以新父逆变换换算原点和基列，再分解 TRS。有相机或定向灯时按刚体链限定旋转。删除分支双索引、临时路径、补偿、邻域试算、单轴二分和递归区间搜索。求解函数不再分配，`SceneTransform.cpp` 从 1,405 行减至 565 行。

[事务](../../../../Engine/Scene/SceneTransactions.cpp)只对实际改变父级的 KeepWorld 根检查原路径和新路径，直接应用、计划提交和正反重放共用。在每级逐行累加父平移与基列投影的绝对值，防止大项相消后看不出风险。该量级乘双精度 epsilon 超过已有位置上限 1e−8 m 时明确拒绝，对应单行量级上限约 4.50×10⁷ m。只读两条父链，无全场景、逐帧或额外子树扫描。保留原子树验证和有位移残差时的逐面检查，避免同一图元内的大面掩盖细面。仍按[原层级命令](../../../../Editor/Commands/HierarchyEdit.cpp)和[历史](../../../../Editor/Commands/EditHistory.cpp)成功后提交，不改用 KeepLocal。[写入](../../../../Editor/Session/SceneDocumentWrite.cpp)与[重开](../../../../Editor/Session/SceneDocumentRead.cpp)保留实际父 ID 与双精度局部值。

| `final/` 内的入口 | A12 实测 |
|---|---|
| `current/data/out.log`、`current/world-run/out.log` | 主检查 1,153 次断言，日志与 A11 同字节。含独立旋转基、带符号缩放、成环、零轴、剪切、刚体方向冲突及来源覆盖。相机专项 2 次合法、6 次按预期拒绝，含子级放大误差和原 KeepLocal 对照。 |
| `current/accepted-run/out.log` | 555 次断言。参考模型节点 1 带槽 0 粗糙度覆盖，子树含活动相机、方向灯和聚光灯，树外保留参照球。每步一次文档推进、一次撤销还原、一次重做，保存重开后再操作。检查子树原点、绕序、矩阵、423 个顶点的 2,160 个索引、视线、上方向和灯向。 |
| OpenGL `Meter` | 换入绕 Z 旋转且缩放为 (−2, 3, 4) 的组，再移回根级。原点和实际顶点最大位移约 8.89e−16 m。 |
| Vulkan `Depth` | 普通参考球体走 (1, 4, 32) m 三轴往返。最大位移约 5.50e−15 m。返回 Anchor 时检查器显示 (−1, −4, −32) m，实际 X 为 −1.0000000000000018 m。两组测得最大方向差均为 0°。0.1 mm 和 0.001° 只作本轮常规样例的复验上限。 |
| Vulkan `TrimWide` | (112, 193) → (98, 298)。`Sreason.png` 显示 `Insufficient position precision to reparent at this coordinate scale`。Arm 仍挂 Anchor，局部平移为零。直接事务及编辑器拒绝均保留记录、版本、取景和旧重做。重做恢复 `Earlier`。拒绝后与恢复原名后的另存文件均与 CPU 重开样本同字节。 |
| OpenGL `Cancel`、`current/identity-run/out.log` | 同父、自身、后代、空白、视口、Esc 和失焦后均未改变父链或画布，未穿透拾取，可重做旧改名。另 48 次断言核对删除再恢复的目标句柄、过期文档、同父无操作和旧重做。 |

**画面与限制**　按 `plans.json`、`positions.jsonl`、`exit.json`、截图和 `install/bin/Release/Assets/Scenes/` 互证。4 个正式窗口退出 0，保留 81 张图及 17 份文件。146 次记录的按下与释放位置均相符，取消时分步按住和释放另查操作日志及画面。两组常规路线各 9 个对应阶段的 602 × 556 画布差 0 像素，来源、覆盖、父链及取景与 CPU 重开结果交叉核对。机器为 RTX 4080 Laptop GPU、1280 × 720、96 DPI。双后端另各采三帧，同一适配器，三个帧槽均就绪，正常退出。Debug 只构建安装。未测其它硬件或大场景性能。

量级检查可能拒绝恰好能精确表示的极端换父。按[停止条件](#b11-scope)不再以旧压力排列或逐位相同作为通过条件。CR-002 至 CR-005 保留 [B11 独立结论](#b11)，本轮未重跑这些专项。首次依赖构建的沙箱并行工作节点停滞，停止本轮进程后重建。`prereqs.log` 保留现场。`final/regular.log`、`final/accepted.log` 记录检查脚本同名函数冲突，均在编译前停止。修正导入后以 `checks12.py` 重新编译运行，先行日志均不计入通过结果。

<a id="b11"></a>
### B11 · A11 独立复核

> 以下是调整前的实测记录。后续复验按 [CR-001 当前标准](#b11-scope)执行，现场清单见[最新处置](#b11-result)。

**范围与版本**　2026-12-28 · I01-D02-T02，T01 已归档，唯一活动 change 为 [complete-hierarchy-editing-and-transform-shortcuts](tasks.md#a11)。按 [A11 交接](#a11)在编辑前运行 `python -X utf8 -B build/I01-D02-T02/A11/final/verify.py` 通过。候选 `I01-D02-T02-A11`，产品输入 `6d5d302410d71a5608f8462a353efcc1464ccfb514db9ab1208467d676c6d105`。核对分支 v2.0、基准 `05e892e5b61bdf8fa5003ce87f1bac513517d292`、暂存 0、未暂存 26、未跟踪 9，35 份交接输入均匹配。`A11/incoming.json` 与 `B10/inputs.json` 同字节。相对 B10 只变更[两份产品文件](#b11-comments)及 Scene 架构、迭代入口、计划、tasks 和本单。

**复查入口**　已核对 A11 双配置主程序、库、安装、70 个检查程序与 4,503 项证据。先行版和混合链接不计入。下文相对 `build/I01-D02-T02/B11/`，行号按 `../A11/handoff/`。测试场景在 `runtime/bin/Release/Assets/Scenes/`。从仓库根分别运行 `python -X utf8 -B build/I01-D02-T02/B11/evidence.py` 和同目录 `audit.py`，前者复查原始结果，包含仍能复现的反例，后者核对补注后现场。证据清单 SHA-256 为 `3f2505e2db74b540d77309fa677bbb0a922d75de6fae23bc4bf87d53a6bc5bb0`，共 1,334 项，另核对 604 份运行输入。

| 检查 | 独立结果 |
|---|---|
| CPU 与失败路径 | 1,153 次主断言通过。71 份专项中 69 份日志与 A11 同字节，另两份仅计时不同。B10 的 58 份旧专项中 56 份同字节。`alloc` 和 `pressure` 各测 8 + 10 个分配失败点，含新增的 24 字节临时路径，36 次均保留现场、取景和旧重做并可恢复。 |
| [B10 位移](#b10-shift) | `yawTwins` 15 组与对照一致。`tilted`、`chained`、`twoScale`、`axisOffsets` 分别 36、32、12、630 组，复位无位移。`chained` 与 `axisOffsets` 分别排除 4 和 90 组初始刚体朝向不等的对照。`incompatible`、`masked` 的 8 组真实冲突仍拒绝。 |
| [B10 三轴误拒](#b10-axes) | `spatialPairs` 32 组共 64 步和 64 次独立平移对照均通过。`spatial` 2,880 组、`reach` 96 组、`axisSpan` 与 `decimal` 各 12,312 组通过。另用 `mixed.cpp` 调换大分量所在轴，含零分量和小数，六种旋转共 12,600 组均正确往返。以实际矩阵、顶点、镜头和光向判定，允许等价局部写法。 |
| B10 实窗 | 与 A11 交叉使用 OpenGL 和 Vulkan，8 组核对 348 次按下与释放，34 份另存文件与 A11 同字节。四组 `Yaw` 换父即保留 −1 m，归零重开与各自近处原件差 0 像素。`DepthFlatIn` 为 (−1, −4, −32) m，旧改名不能重做。`DepthFlatOut` 拖出、返回、撤销、重做分别挂在 Mirror、Anchor、Mirror、Anchor。两个方向与分层写法各 8 个对应阶段画布一致。 |
| CR-001 相机与网格 | `mirror`、`surface` 拒绝且原父级不变，拒因区与 B10 一致。`exact`、`control` 可挂到 Mirror。放下、撤销、重做相对原选中画布均差 0 像素，重开与未选中原件也一致。 |
| [CR-002](#cr-002) | `rotate`、`scale` 在第 320、366 批松手换工具，旧箭头未启动。新手势分别在第 346、394 批启动，可撤销、重做。`groupId` 第 335 批撤销并按下，保留旧重做。OpenGL 和 Vulkan 交换后同批撤销并按下分别在第 328、370 批，均未误捕获，重做恢复 X ≈ 1.063123 m。等新图后再次按下分别在第 344、388 批，均移动到 X ≈ 0.544850 m。五张拾取票据各完成并退休一次。 |
| [CR-003](#cr-003) | 正式 OpenGL `realW` 保持 W 按住和窗口焦点，高度 720 → 0 → 720，前后文件同字节，撤销恢复相机绑定。 |
| [CR-004](#cr-004) | `held`、`compact` 两种入口均拒绝覆盖外部隐藏，保留句柄 0.1、文档代 2 和隐藏状态。撤销和新操作有效。 |
| [CR-005](#cr-005) | 正式 Vulkan `long` 和 OpenGL `nullid` 的拒因区与 B6 逐像素一致。保留 2,050 字节和内嵌零字节的 ID、父链及模型来源。 |

**首跑偏差**　`DepthFlatOut` 第一次拖动按下实测 (138, 186)，请求 (113, 193)，仍落在 Arm 行。首跑 `DepthChildIn` 在 (143, 135) 释放，偏离目标 (98, 172)，保留 Mirror 和旧改名。偏差原因待确认。两组原始记录单列，不计入上述数字。相同操作另存 `AgainDepthFlatOut`、`AgainDepthChildIn`，坐标全匹配后才计入。见 `retries.json` 和各窗口的 `positions.jsonl`。

**范围与限制**　本机 MSVC 19.44.35228、静态 CRT、x64 Release，1280 × 720、96 DPI。正式窗口 19 组、观察程序 9 组均退出 0。观察程序单独链接同版 26 份库、8 个目标文件及 4 份带记录点的源码副本。核对 716 张截图的记录和摘要，按关键区域、日志与 67 份另存文件判定。 A11 的其余重挂、主流程、设备及 Debug 记录按同版回执复核，B11 未重跑 Debug、其它设备或 DPI。纯相机和亚像素误差用 CPU 与场景文件判定。联合查找每次最多检查 1,024 个区间，深度上限 64，未穷举浮点组合。`bounds` 和 `jointBounds` 仅计七实体场景 Plan，预热后五批各 512 次，直接写法 Depth、Near、Integer、Fraction 按批均摊的单次中位数约 12.29、1.03、24.60、32.20 微秒。未测大场景与整帧性能。

<a id="a11"></a>
### A11 · CR-001 整改候选与复查入口

2026-12-28 · [I01-D02-T02](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t02)，[T01](../2026-12-26-align-viewport-preview-and-selection/tasks.md#archive-result) 已在基准内。核对[任务 3.1、3.2 和自检](tasks.md#a11)、[重挂设计](design.md#parent)、[层级增量](specs/editor-domain-edits/spec.md)、[静态场景](../../../specs/static-scene/spec.md)与直接消费者。确认 [B10 两项发现](#b10-result)均成立。保留 CR-001 编号、现有验收范围、v1 文件格式及失败行为。

**复查入口**　在仓库根首次编辑前运行 `python -X utf8 -B build/I01-D02-T02/A11/final/verify.py`，核对现场和留存输入、实际链接和安装、测试、画面、另存文件及历史。编辑后加 `--receipts` 可核验留存版本，现场差异另查。下文路径相对 `build/I01-D02-T02/A11/`。复跑请使用独立目录和新保存名。

- **接手**　`incoming.json` 与 `../B10/inputs.json` 同字节，补注后产品 ID `bd792944220579f8d212bf1a37f8232450620b31269115682c91a298b4a1a724`。编辑前 `../B10/audit.py`、`../B10/evidence.py` 和 `../A10-R2/final/verify.py --receipts` 通过，分别核对 B10 现场、2,746 项证据与 580 份运行输入、A10-R2 的 2,517 项证据。`before/` 独立复跑 B10 的四个 A10-R2 程序，日志与原件同字节。
- **交付**　`index.json` 索引回执。`handoff/` 和 `handoff.json` 留存 35 份输入，`revised.json` 中 24 份产品及构建输入与交付一致。暂存 0、未暂存 26、未跟踪 9。`handoff.diff` 含相对基准的已跟踪差异，另纳入 `Editor/Commands/HierarchyEdit.cpp`、同名头文件、`Editor/Panels/Hierarchy.cpp` 及 6 份 change 工件。见 `validation.json`。
- **静态核对**　唯一活动 change 进度 20/24，7.2、7.3、8.1、8.2 未勾。OpenSpec 严格校验当前 1/1、全量 58/58，118 条 INFO。12 份文件的 976 个链接中含 501 个锚点，均有效。暂存和未暂存差异检查及 9 份未跟踪文本检查通过。Git 提示部分工作副本下次写入时将转换换行，未统一改写。
- **相对 B10**　`from-B10.diff` 含 [SceneTransform.cpp](../../../../Engine/Scene/SceneTransform.cpp) 增 225 行、删 66 行，[SceneState.hpp](../../../../Engine/Scene/SceneState.hpp) 增 1 行分配失败说明。保留 [B10 注释](#b10-comments)并补充各步适用范围。[SceneTransactions.cpp](../../../../Engine/Scene/SceneTransactions.cpp) 与 B10 同字节。另更新 [Scene 架构](../../../../Docs/Architecture/Scene.md#scene)、迭代入口、计划、tasks 和本单。
- **构建**　独立静态 CRT 工程 `confirm/`，VS 2022、MSVC 19.44.35228、SDK 10.0.26100.0、x64。见 `configure.log`、`scene-final.log`、`release-final.log`、`debug-final.log`。Release、Debug 各 27 份库、438 个安装文件，含 381 个 Shader 包和 13 个 PNG。含测试输入的资产分别为 170、30 份。70 个正式检查程序均核对源码、编译参数和同一组 26 份 Release 库。
- **回执**　`final/` 中 Release 和 Debug 主程序的 SHA-256 分别为 `d092b7cd290af811fd668510bb7122feeff1b19f4a664930c3682233d8867613`、`4341501ccbd6bfbdb91cb9755efba9d2c323d25424ef9330eb487eff71a04d02`。`products.json`、`results.json`、`evidence.json` 的 SHA-256 依次为 `367e2ec0de603fd5f2611ed2622f4da70e61c181d4a74980abd1121bae082f35`、`8945de8df74a62b20a81dc705258c42dd212d2cd1ae514408191da3e5665a863`、`a36054238f5faacd41f01713664d156c3eb82bf2fe003b61d241aef980dcda20`。共登记 4,503 项证据。

<a id="a11-evidence"></a>
### A11 · 位置求解、实际重挂和限制

**[P1](#b10-shift)**　两支分别旋转包含大 X 和小 Y 的坐标，点积求和时已丢掉一米。原算法只补偿后续父平移加法，自身为零的父平移无法恢复这部分信息，错误的零差又覆盖了正确的局部候选。`RelativeFrame` 从真实共同祖先向下逐级合成，排除祖先本身，先传播基列再投影各段平移。分别保留平移累加与点积求和的余量，先在两支之间相减。点积余量只补回在最终原点仍不可分辨的部分，保留大项抵消后已能精确观察的原点。复用、分支配对和一般分解共用位移约束。

**[P2](#b10-axes)**　原计划的细面位移超过限值，事务拒绝合理。第一次残差校正已命中 Y、Z，第二次又偏离。`RefinePosition` 在世界和共同祖先坐标系共用，首尾候选未命中再补查不同的中间值。若两个轴都偏出相邻值，`JointPosition` 据正向残差、各项量级和逆基估计范围，按三行可达区间排除不可能的子区间。估计值只用于查找。精确候选仍须按真实父链还原世界矩阵、绕序及刚体位姿，位置容差不变。

[拖放](../../../../Editor/Panels/Hierarchy.cpp)经[层级命令](../../../../Editor/Commands/HierarchyEdit.cpp)请求 KeepWorld。[计划](../../../../Engine/Scene/Scene.cpp)只借用当前局部记录，[事务](../../../../Engine/Scene/SceneTransactions.cpp)继续校验新父可逆性、来源、整棵子树、细面与相机和灯的方向。[历史](../../../../Editor/Commands/EditHistory.cpp)仅成功才推进，[保存](../../../../Editor/Session/SceneDocumentWrite.cpp)和[重开](../../../../Editor/Session/SceneDocumentRead.cpp)使用实际接受的父 ID 与局部值。

| `final/current/` | 旧版或先行结果 | A11 正式结果 |
|---|---|---|
| `yawTwins` | A10-R2 漂移 7/15 | 15 组均与独立对照一致，换父即保留补偿。复位后 6 个索引顶点和镜头位移为零，灯向、历史正确。 |
| `spatialPairs` | 8/32 首次或返程误拒 | 32 组 64 步和 64 次只换平移的对照均通过。`Depth` 进入 Anchor 时为 (−1, −4, −32) m，矩阵和顶点差为零。 |
| `spatial`、`reach` | 1/2,880 和 2/96 误拒 | 全部通过，含 (1, −1, 512) 和 (2, −2, 1024)。 |
| `axisSpan`、`decimal` | 已补查中间值的先行版仍误拒 16、87 组 | 整数与小数偏移各 12,312 组均完成往返。分别有 8,115、9,990 组首步局部写法不同，实际世界、顶点与镜头逐值一致。 |
| `tilted`、`chained`、`twoScale`、`farSpace` | 等价分组、多层旋转、两级大平移或三轴复位仍可失准 | 36、32、12、16 组通过。`farSpace` 32 步复位均无偏移，12 步局部值与独立目标不同。`chained` 另 4 组对照自身刚体旋转不等，未计入。 |
| `axisOffsets` | 调换大坐标所在轴，另两轴取不同正负偏移 | 630 组与独立端点一致，380 组局部写法有别。另 90 组矩阵相等但初始刚体朝向不同，排除。`permutation` 在第一个无效对照中止，保留退出码 2 及此前 545 组同字节结果，未计入正式通过数。 |

**回归与失败路径**　1,153 次主断言通过，主日志与 B10 同字节。58 份既有专项日志中 56 份同字节。覆盖 B9 的大位移、细面、镜头和 40,150 组平面往返。`incompatible`、`masked` 的 8 组冲突仍拒绝，真实漂移、剪切、零轴和朝向冲突仍保留失败行为。`alloc`、`pressure` 各两条路径，增加一次共用路径分配，本夹具为 24 字节，索引项从 240 减到 216 字节。两程序各注入 8 + 10 次失败，合计 36 次均保持场景、版本、取景、旧重做并可重试恢复。

**先行失败**　`final/probe-*.log` 和对应子目录留存分阶段诊断。各版 Scene 库搭配 A10-R2 的旧对象或库，未计入正式通过数。`link1` 因缺少可核验的旧目标文件拒绝链接。`t1` 仍有 22 组漂移，`old2` 无条件补回点积余量使平面 40,150 组中 36,836 组失败。`x3`、`d3` 暴露双轴漏解。`m4` 在对照朝向检查处停止，此前已见 0.5376 m 漂移。`old5` 误拒 `JointChildOut`，`z5` 的撤销次数有误，按四次操作重跑的 `z5b` 仍有 11/12 漂移。`old6` 有两次返程多出相邻 Z 值，`f7` 有 24/32 步复位不等。最终 `p9`、`old9` 的 68 份日志另与正式重编结果逐字节对照。

**实窗与保存**　`final/plans.json`、各路线的 `input.json`、截图、`exit.json` 及 `final/install/`、`final/debug/` 下的实际另存文件互证。55 组重挂另核对 `positions.jsonl` 的按下和释放坐标。按 `../B10/scenes.py` 重建的 24 份场景与原件同字节。重挂另存名改用 `A11` 前缀。激活窗口后先按 Esc，防止[前轮详情窗](#a10-evidence)截获打开场景的快捷键。

- **B10 的 8 组**　核对 348 次按下和释放、34 份文件。Vulkan `YawWide` 与 OpenGL `YawUnit` 从 (112, 214) 拖至 (98, 319)，首次另存即为 (−1, 0, 0) m。按稳定 ID 复算父链，保留模型来源、取景绑定、方向灯和镜头。将两支的大 X 归零、撤销两次再重做两次、保存重开。602 × 556 画布与近处原件的差异分别从 27,421 和 25,379 像素降至 0，三角形不再右移 60 像素。`YawShared`、`YawSeparate` 的差异仍为 0。
- **同组内的 Depth**　Vulkan `DepthFlatIn` 撤销改名后，从 (123, 235) 拖至 (98, 172)。层级、属性和重开文件均显示 Arm 挂入 Anchor，平移为 (−1, −4, −32) m，原改名未能重做。OpenGL `DepthFlatOut` 返程成功，拖出、拖回、撤销、重做依次保存为 Mirror、Anchor、Mirror、Anchor。与 `DepthChildIn`、`DepthChildOut` 各自比较，两个方向各 8 个对应阶段的画布均相同。
- **B9 的 11 组**　396 次按下和释放，34 份另存文件与 A10-R2 同字节。`Lift`、`LiftRound` 保住一米补偿，返程回到零，复位重开与近处原件均差 0 像素。`Slide` 和 `Sight` 直接与分层挂入结果一致。`AcrossFlatIn` 的局部 X 与 −1 相差一个浮点间隔，实际投影和顶点一致。
- **较早的 36 组**　1,112 次按下和释放，102 份另存文件与 A10-R2 同字节。含分组切换、缩放、镜头、镜像和旋转往返。18 组单向中 13 组成功，`TiltVK`、`RedoFineTilt`、`RedoFineShift`、`mirror`、`surface` 按预期拒绝。前两者实际按下 (101, 172)、放开 (80, 213)，提示无法保持 Panel 网格位置。`RedoFineShift` 提示无法保持 Arm 世界变换。三者均可重做旧改名。保留 [A7 首跑误选原因未明](#b7)的限制。
- **主流程及合计**　共 58 组窗口，OpenGL 32 组、Vulkan 26 组，进程均退出 0。核对 55 组重挂的 1,856 次按下与释放、全部 173 份另存文件和 1,526 张截图的记录与摘要，按实际操作、关键区域和文件判定。两后端 Release 主流程七阶段画布一致，另存文件同字节。手柄把球体 X 从 −2.4 m 移到约 −2.29852 m，撤销、重做各自与移动前后画布一致。Debug 层级搜索、改名和换父后，`Coat` 保存为 `Key ## Light`，父级 ID 为 `A`，可见。双后端短采样使用同一适配器，三个帧槽均就绪，正常退出。

**查找范围与代价**　`TwoSum` 补偿求和，不恢复任意乘法舍入。单次 `RefinePosition` 最多校正两次、在至多三个不同中心各试 26 个邻点和 27 次单轴求解，追加的联合查找至多访问 1,024 个区间和 64 层。未命中只表示本次未找到精确候选，仍按原有回退及事务检查处理。`bounds` 仅测七实体场景的 Plan，预热后 5 批各 512 次，`DepthFlat`、`NearFlat`、`DepthChild`、`NearChild` 的单次均摊中位数依次为 12.72、1.03、13.00、1.12 μs。另将 `x3`、`d3` 中原先漏解的 (2, −4, 257) 和 (0.1, −0.4, 31) 放入 `jointBounds`。按相同方法核对计划稳定性和计时，直接写法为 25.02、32.14 μs，分层写法为 24.01、32.23 μs。计时外均另验真实提交、矩阵、顶点和镜头。同期有构建和窗口操作，未穷举浮点解，未测大场景或整帧性能。

**覆盖限制**　本机 RTX 4080 Laptop GPU、驱动 621.01、1280 × 720、96 DPI。纯相机、亚像素和退化面以 CPU 及保存值为据。本轮复验 CR-001 影响范围和主流程，CR-002 至 CR-005 沿用 [B10 专项](#b10)，未另跑带观察点的手势、零高窗口、外部显隐冲突和长 ID 专项。

<a id="b10"></a>
### B10 · A10-R2 独立复核

**版本和范围**　2026-12-28 · I01-D02-T02，前置 T01 已归档。唯一活动 change 为 [complete-hierarchy-editing-and-transform-shortcuts](tasks.md#a10)。候选 `I01-D02-T02-A10-R2`，产品输入 `e36da66c3eb76c51709835189ebb8bf31a536884f19a9a3f8878596af11fbb0f`。编辑前运行 `python -X utf8 -B build/I01-D02-T02/A10-R2/final/verify.py` 通过。分支、基准、暂存 0、未暂存 26、未跟踪 9 与 [A10 交接](#a10)一致，35 份输入逐一匹配。核对 B9 清单后的单行补记，剔除该行的副本与原清单一致。相对 B9，24 份产品和构建输入中只变更[下列三份 Scene 文件](#b10-comments)，文档另涉架构、迭代入口、计划、tasks 和本单。

**复验入口**　按交接核验两套主程序、库、安装及资产、57 个检查程序、2,517 项 A10-R2 证据。先行版及混合链接未计入。以下路径相对 `build/I01-D02-T02/B10/`，场景在 `runtime/bin/Release/Assets/Scenes/`，行号按 `../A10-R2/handoff/`。新检查见 `make.py`、`objects/<程序名><候选>/` 和同名日志。MSVC x64 Release 下分别链接对应候选的 26 份库，传入 `dimensions`。窗口使用 A10-R2 正式 Release 和单列的观察程序，核对 580 份安装及运行输入、启动参数、重挂时的实际指针位置、截图和另存文件。只读核验用 `python -X utf8 -B build/I01-D02-T02/B10/evidence.py` 和同目录 `audit.py`。脚本通过表示记录可复查，包含仍能复现的反例。证据清单 SHA-256 为 `42cc263dfbc1c06f1db1203a8004e9532770970bfb914409a270d2a0f6aae535`，共 2,746 项。

| 复验 | 独立结果 |
|---|---|
| 已有 CPU 检查 | 1,153 次断言和 58 份专项日志均与 A10-R2 一致。B9 的 46 份专项中 44 份同字节，`alloc` 和 `pressure` 各 5 个分配值由 216 变为 240 字节，32 次注入仍保留状态并可恢复。 |
| [B9 原例](#b9-result) | `unitDistant` 8 组保留位移且正确返回，`translation` 14 组、`roundLift` 8 组、`twins` 8 组复位后无漂移。2⁵³ m 下两个不等价的原端点仍排除，`incompatible`、`masked` 共 8 组冲突按预期拒绝。 |
| 反解和拒绝 | `axisPair` 84、`plainMesh` 28、`paired` 12、`cancellation` 24 组均完成往返，`plainLens` 16 组镜头位置差为 0。`grid` 平面 40,150 组通过。保留局部表达有别但世界和实际顶点相同的结果。真实漂移、剪切、零轴、朝向冲突仍拒绝。 |
| B9 新增的 11 组实窗 | 与 A10-R2 交叉使用 OpenGL 和 Vulkan，34 份另存文件逐字节一致。`Lift` 和 `LiftRound` 均保存 −1 m，后者返回时恢复零平移。复位重开与原件均差 0 像素。`Slide`、`Sight` 直接和分层写法均通过，`AcrossFlatIn` 相邻的局部值仍保留正确世界结果。 |
| 较早的 36 组重挂 | `Reframe`、`LensReframe`、`Stretch` 和分组前后的 `Live`、`LensLive` 均可撤销、重做。镜像、旋转及往返保留顶点、取景与光向。18 组单向中 13 组通过、5 组应拒且已拒。`TiltVK`、`RedoFineTilt` 均在 (101, 172) 选中 Arm，在 (80, 213) 放下，旧改名可恢复。保留 [A7 首跑误选原因未明](#b7)的限制。连同上述 11 组，47 组交叉使用 OpenGL 和 Vulkan，共核对 1,508 次按下和释放，133 份另存文件同字节，另 3 份只差测试改名。 |
| 本轮新增的 8 组实窗 | 348 次按下和释放坐标与请求一致。34 份场景核对稳定 ID、父链、局部值、来源和取景绑定。两个[位移反例](#b10-shift)、两个[误拒反例](#b10-axes)及四组正确对照均由文件、历史和画面复核。 |
| [CR-002](#cr-002) | OpenGL 旋转与 Vulkan 缩放分别在第 322、372 批松开并切工具，旧手柄均未获准启动。第 348、400 批新手势可撤销重做。同批撤销并按下时 `glBatch` 和 `vkBatch` 在第 331 和 371 批均未启动，重做恢复 X ≈ 1.063123 m。`glSplit` 在第 330 批撤销、第 348 批按下，`vkSplit` 分别为 374 和 394，均在新画面后成功移动到 X ≈ 0.544850 m。五张拾取票据均各完成和退休一次。 |
| [CR-003](#cr-003) | 正式 OpenGL 窗口的客户区高度 720 → 0 → 720，持续按 W 未带动相机，前后文件同字节，撤销恢复相机绑定。 |
| [CR-004](#cr-004) | `held` 和 `compact` 按住期间由外部隐藏，松开均报告冲突，保留句柄 0.1、文档代 2 和隐藏状态。撤销及新编辑有效。 |
| [CR-005](#cr-005) | 正式 Vulkan `long` 和 OpenGL `nullid` 的拒因区与 B6 逐像素一致。另存后保留 2,050 字节及内嵌零字节的 ID、父链与模型来源。 |

**范围限制**　本机 MSVC 19.44.35228、x64 Release、静态 CRT、1280 × 720、96 DPI。正式窗口 59 组、观察程序 9 组，退出码均为 0。核对 1,696 张截图的记录和摘要，结合关键区域、日志和 181 份另存文件判定。观察程序用同版 26 份库、8 个目标文件及 4 份带记录点的源码副本。纯相机和亚像素误差用 CPU 与文件判定。沿用 [A10-R2](#a10-evidence) 的设备与 Debug 回执，保留首次详情窗截获输入及重试记录，B10 未另跑 Debug、其它设备或 DPI。未穷举三轴组合。一次邻域查找最多试 26 个邻点、27 次单轴求解，每次先试估计再至多二分 64 次。`bounds` 在七实体场景预热后计 5 批，每批 512 次只做 Plan，`DepthFlat` 和 `NearFlat` 按批均摊的单次耗时中位数分别约 47 和 1 微秒。仅作此次求解代价参考，未测整帧和大场景。

<a id="a10"></a>
### A10-R2 · CR-001 整改候选与复查入口

2026-12-28 · [I01-D02-T02](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t02) 的前置 [T01](../2026-12-26-align-viewport-preview-and-selection/tasks.md#archive-result) 已在基准内。按[层级增量](specs/editor-domain-edits/spec.md)、[重挂设计](design.md#parent)、[静态场景](../../../specs/static-scene/spec.md)和[任务 3.1、3.2](tasks.md#a10)复查。确认 [B9 两项反馈](#b9-result)均成立，沿用 CR-001。已确认的规格、交互、v1 格式与验收范围不变。

**只读复查**　在仓库根首次编辑前运行 `python -X utf8 -B build/I01-D02-T02/A10-R2/final/verify.py`，核对现场、候选、原始回执、程序、日志、图像、场景和 B9 历史。编辑后加 `--receipts` 可核对保留的候选，现场差异另查。下文未标前缀的路径相对 `build/I01-D02-T02/A10-R2/`。复跑请另用目录与保存名。

- **接手差异**　通过 `../A9-R2/final/verify.py --receipts` 和 `../B9/evidence.py`，核对 1,787 项 A9-R2 证据、2,365 项 B9 证据与 544 份运行输入。接手时 `../B9/audit.py` 在问题单摘要处失败。相对 `../B9/inputs.json`，仅本单 [CR-001](#b9-shift) 多出一行“B9 清单后补记”。保留含补记的 `incoming/Docs/CodeReview.md`、单行 `B9-addendum.txt` 与去除该行后逐字节匹配原清单的 `B9-original.md`。其余字段与文件全部匹配。补注后产品 ID `eb36bff30f399b1bce7cf88c67f38eacd5904b87e4436730a6391ed4bf55afd0`。
- **基准与输入**　`index.json` 索引材料，`handoff.json`、`handoff/` 固定 35 份输入，`revised.json` 固定 24 份产品与构建输入。暂存 0、未暂存 26、未跟踪 9。相对基准的已跟踪差异见 `handoff.diff`。另纳入 `Editor/Commands/HierarchyEdit.cpp`、同名头文件、`Editor/Panels/Hierarchy.cpp` 及 6 份 change 工件。`validation.json` 登记严格校验、任务、链接及差异检查。
- **相对 B9**　`from-B9.diff` 覆盖 [SceneTransform.cpp](../../../../Engine/Scene/SceneTransform.cpp) 增 268 行、删 14 行，[SceneState.hpp](../../../../Engine/Scene/SceneState.hpp) 增 2 行，[SceneTransactions.cpp](../../../../Engine/Scene/SceneTransactions.cpp) 删 3 行。后两处把原有的米制上限及说明移到内部共用声明，数值仍为 1e−8 m。B9 补入的 16 行注释按原顺序保留。另更新 [Scene 架构](../../../../Docs/Architecture/Scene.md#scene)、迭代入口、计划、tasks 和本单。
- **构建与程序**　VS 2022、MSVC 19.44.35228 x64、SDK 10.0.26100.0。独立静态 CRT 工程 `confirm/`，见 `configure.log`、`scene-final.log`、`release-final.log` 和 `debug-final.log`。每套 27 份库、438 个安装文件，含 381 个 Shader 包和 13 个 PNG。计入夹具后 Release 146 份、Debug 30 份资产。核对 57 个检查程序的来源与同一组 26 份 Release 链接库。
- **候选回执在 `final/`**　Release、Debug 主程序 SHA-256 分别为 `036025dfbe470dc3d75399eb11b36c97c50f181b39efcc45d34957e4a406128c`、`215f7d1d2276af516855a3693f94cc8a364a731fc371b0bed6b5ddca8da67e4d`。`products.json`、`results.json`、`evidence.json` 的摘要依次为 `974e713fd0db8e1e2bf56e9125243c5ff0a764120ba9508300ac2b6f916c5bc3`、`e9656d6f79411a4b3c149f1ab7d4a7b109d6f528213408df70479efb42f1a6a9`、`497c92a61fb1527b438e4ab29b0ec05283a27e1a986b03c216d7ec7d1d405ac4`。登记 2517 项证据。

<a id="a10-evidence"></a>
### A10-R2 · 相对位移、多轴平移与复验限制

**独立判断**　在先行目录 `../A10/before/` 复跑 B9 给出的 6 个 A9-R2 程序，日志与 B9 原件同字节。程序、夹具和日志在本候选 `before/` 中另有同字节副本。远处的两个世界原点舍入为同一个值，父轴复用和等价坐标系配对都可能直接接受零补偿。普通坐标下，校正量可能舍入为零，或两轮后回到初值。独立端点和仅换平移的对照能通过同一事务，证明原有的细面和镜头拒绝条件应当保留。

**修正与消费者**　[层级命令](../../../../Editor/Commands/HierarchyEdit.cpp)仍请求 KeepWorld。[重挂计划](../../../../Engine/Scene/Scene.cpp)借用当前父链，[求解](../../../../Engine/Scene/SceneTransform.cpp)将按世界值配对的边界与按节点身份找到的真实共同祖先分开。合成两支时传递外层平移加法的舍入余量，求原点差时计入相减的低位。复用、分支配对和一般分解都要核对相对位移。共同祖先自身的平移不参与换算。不同根且两侧余量相消时仍走原世界检查，保留原拒因。

位置校正至多两轮。仍有残差时，联合试算各轴相邻值。两个大项相消时，小分量可能偏出多个浮点间隔。再依次固定两轴的当前值或相邻值，按三个投影分量随剩余轴变化的单调性，在有限双精度值中二分求能精确还原的最近值。各行要求相反就放弃该组合。精确路径仍要求实际父链的矩阵、绕序和刚体位姿逐值相等。[事务](../../../../Engine/Scene/SceneTransactions.cpp)继续核对新父可逆性、来源、整棵子树、细面位移和刚体方向。[编辑历史](../../../../Editor/Commands/EditHistory.cpp)仅在成功时推进。v1 [写入](../../../../Editor/Session/SceneDocumentWrite.cpp)与[重开](../../../../Editor/Session/SceneDocumentRead.cpp)继续使用实际接受的父 ID 和局部值。

| `final/current/` | A9-R2 复现 | 修订候选 |
|---|---|---|
| `unitDistant` | 8/8 首次写零 | 8/8 保留约 1 m，返程恢复原记录。X、Y 的 4 步局部值与参考分量的差不超过 2⁻⁵² m，世界值及实际顶点一致。 |
| `translation`、`roundLift` | 6/14 和 2/8 复位后偏离 1 m | 14/14 和 8/8 复位后顶点和镜头位移为 0，往返的返回平移为零。原 `translation` 排除的两个 2⁵³ m 端点另作冲突负例。 |
| `axisPair` | 4/84 未完成 | 84/84 完成，168 步的世界矩阵、顶点、相机、方向灯和历史正确。8 步的局部记录与独立端点不同，实际世界结果逐值一致。 |
| `plainMesh` | 4/28 未完成 | 28/28 完成，56 步、56 次独立平移对照。`SimpleFlat` 入 Anchor 为 (−1, −3, 0)。仅按 B9 要求在复跑副本中把旧值定位断言改为目标值检查。`Neighbor` 4 步存在等价局部差。 |
| `plainLens` | 4/16 误拒 | 16/16 通过。`Raised` 入 Anchor 为 (−128, −384, 0)，镜头位置差为 0，近裁面 1e−6 m 的位置限制仍为 1e−14 m。 |

**相邻风险与先行失败**

- `twins` 8 组，两支分别带大平移，有无共同节点均复位到独立目标。`incompatible` 4 组在 2⁵³ m 下按目标平移会改变当前世界位置，`masked` 4 组在 2⁶⁰ m 下无法用一个双精度分量同时抵消 2⁵⁷ m 和保留 1 m。8 组均拒绝，父链、版本、渲染变更、取景和旧 Redo 保留。`paired` 12 组同时改两轴，(−9, −43, 0) 的直接、分层和远处表达均正确往返。
- `../A10/final/additional/cancellation.log` 中先行版虽已通过 B9 原例，24 组量级不同的偏移仍有 10 组误拒。例 (−3, −35, 0) 的局部 X 误差超过一个浮点间隔，细面顶点偏约 7.11e−15 m。修订版 `cancellation` 24/24 完成，48 次独立端点平移对照均通过。16 步局部记录与独立目标有差，世界、顶点和历史正确。
- `grid` 仅对同一平面旋转的直接写法，使用 200 × 200 组整数偏移及 150 组异号或不同量级偏移。40,150 组都从独立目标出发，实际换父、再返回。两步均核对文档代、世界矩阵、相机、灯和实际顶点。首次有 10,631 组局部记录与参考不同，按世界结果判定。此项直接走 Scene，未计作编辑器历史或实窗覆盖。
- `data/out.log` 的 1,153 次断言通过。B9 的 46 份既有专项中 44 份同字节。另两份 `alloc`、`pressure` 各有 5 处索引分配从 216 变为 240 字节，对应三个双精度余量，其余内容同字节。两种近裁面各注入 7 次未分组、9 次分组的计划分配失败，32 次均保留原状态且可恢复。真实网格或相机漂移、剪切、零轴、朝向冲突仍拒绝，旧历史可用。

**实窗和保存结果**　按 B9 的 `scenes.py` 在独立目录重建 36 份同字节场景。47 条重挂路线复用 `../B9/routes.json` 的后端、坐标和动作序列，只替换另存与重开文件前缀。A10 与 A10-R2 各自安装目录内的重挂另存前缀均为 `A10`，按目录和进程摘要区分。以 `final/plans.json`、各窗口目录的 `positions.jsonl`、截图、`exit.json` 和 `final/install/bin/Release/Assets/Scenes/` 的另存文件互证。

- Vulkan `Lift` 与 OpenGL `LiftRound` 均从 (110, 193) 拖至 (96, 256)，Arm 在 Mirror 下局部平移为 (−1, 0, 0) m。后者从 (109, 214) 拖回 (95, 172)，Arm 在 Anchor 下恢复零平移。分别撤销、重做、保存、重开，在 Inspector 将 Frame 的 Y 从 2⁶⁰ m 改为零，再撤销、重做并重开。按稳定 ID 比对记录，用有理数复算父链，六个顶点和 Lens 位移为 0，镜头与灯方向、Viewer 绑定及模型来源不变。两组 `Scenter` 与 `Sreopen` 的 602 × 556 画布差异均由 B9 的 25,379 像素降至 0，三角形横向范围保持 431–670。`LiftWide`、`LiftNear` 两组正例仍通过。
- OpenGL `SlideFlatIn`、`SlideChildIn` 和 Vulkan `SightFlatIn`、`SightChildIn` 在撤销旧改名后，从 (123, 235) 拖至 (98, 172)，首次均能挂入 Anchor，Ctrl+Y 未恢复旧改名。直接写父变换及分层两种表达均可撤销、重做和重开。Vulkan `SlideFlatOut` 与 `SlideChildOut` 的拖出、拖回、撤销、重做各自的父级顺序为 Mirror、Anchor、Mirror、Anchor。网格两种表达在两个方向各八个对应阶段的画布均一致。OpenGL `AcrossFlatIn` 局部 X 与 −1 相差一个浮点间隔，按当前传播次序投影及实际顶点均正确。
- 复跑既有 36 组重挂，102 份文件与 B9 逐字节相同。含五组前轮反例、跨层表达、旋转与往返。18 组单向中 13 组通过、5 组按预期拒绝。`TiltVK`、`RedoFineTilt` 的实际指针和层级结果均复核，保留 [A7 首跑误选原因未明](#b7)的限制。
- 共完成 50 组正式窗口，进程均退出 0。核对重挂的 1508 次按下与释放坐标、这 50 组中的 139 份另存文件和 1249 张截图的记录与摘要。按关键区域与保存结果判定。OpenGL、Vulkan 主路线七阶段画布一致，另存文件同字节。手柄将选中球体的 X 从 −2.4 m 移至约 −2.29852 m，撤销和重做分别恢复移动前后的画面。Debug 中 `Coat` 保存为 `Key ## Light`，父级 ID 为 `A` 且可见。双后端短采样使用同一适配器，三个帧槽均就绪并正常退出。

**Debug 首跑及重试**　`final/debugGUI.log` 中测试脚本为激活 1280 × 720 窗口点击客户区 (448, 9)，打开了 [Frame 详情](../../../../Editor/Panels/Workspace.cpp)。弹层占用输入时，[路由](../../../../Editor/Session/ActionRouter.cpp)拦住 Ctrl+O。`open-Tree.png` 仍是详情窗，场景未打开。脚本等待超时返回 1，应用退出 0。首跑 74 张图另存，不计入上述完成数。在同一 Debug 程序按 `final/debug-retry.json` 重试，先按 Esc，再显式点击同一点复现。两次详情窗的标题和内容上部 560 × 104 区域同像素。再按 Esc 后 Ctrl+O 正常打开场景，原有编辑与保存步骤通过，见 `final/debugRetry/`。保留这一输入归属行为。

**证据与限制**　`../A10/diagnostics.json` 留存先行版 1,634 项材料和 12 组实窗，SHA-256 为 `1dfa1a669084adf06f5e14c889a4b2b229f848dec9356d4c2149d3023ead9c82`。其中 `final/twin1/` 首次只撤销了一次父级移动，改为按两次操作撤销后，`twin2` 仍有 6 组漂移。`mask2` 曾漏掉相减低位。`link3` 曾提前拒绝跨根负例，改变了原提示，`link4` 恢复原拒因。修订目录 `final/p1/`、`final/grid1/` 和 `final/link1/` 的试验使用 A9-R2 的 25 份库与修订中的 Scene 库。所有先行版与混合链接结果均单列，未计入正式通过数。

限本机 RTX 4080 Laptop GPU、1280 × 720、96 DPI。纯相机、亚像素和退化面以 CPU 与场景文件判定。只补偿平移加减的舍入余量，未补偿矩阵乘积内的全部舍入。固定两轴后，第三轴先试估计值，再至多二分 64 次。未穷举三轴浮点组合，也未测大场景耗时、其它设备和 DPI。CR-002 至 CR-005 的实现未改，沿用 [B9 复核](#b9)，未重跑其专门的同批输入、零高度暂停、外部显隐冲突和长 ID 路线。

**交回 B**　建议 [X 档](#handoff)独立复核本候选的 CR-001、相关消费者及三份完整文件的注释。原勾选保留，双项签收待 B。

<a id="b9"></a>
### B9 · A9-R2 独立复核

**待审版本**　2026-12-27，I01-D02-T02，前置 T01 已归档，唯一活动 change 为 [complete-hierarchy-editing-and-transform-shortcuts](tasks.md)。候选 `I01-D02-T02-A9-R2`，产品输入 `f4c19b803225f841d1d9acc8ed2e8e10d3ef8c075fcb3c324bcfe9ccbeb10b27`。编辑前从仓库根运行 `python -X utf8 -B build/I01-D02-T02/A9-R2/final/verify.py` 通过。分支和基准与 [A9-R2 交接](#a9) 一致。暂存 0、未暂存 26、未跟踪 9。核对 35 份输入，含 3 份新增 Editor 文件及 6 份 change 工件。

**实际差异**　`A9-R2/incoming.json` 与 [B8](#b8-comments) 的补注后清单同字节。24 份产品及构建输入中仅 [SceneTransform.cpp](../../../../Engine/Scene/SceneTransform.cpp) 有变化。另核对 Scene 架构、迭代入口、计划、tasks 和本单。按 `A9-R2/index.json` 核实正式构建、双配置安装、45 个检查程序、1,787 项证据和 B8 留存原件。第一版 `A9/` 的结果与 `A9-R2/final/r2/` 的混合链接试验均未计入修订版实跑。下文未标前缀的检查名和窗口目录相对 `build/I01-D02-T02/B9/`，场景在 `runtime/bin/Release/Assets/Scenes/`，源码行号按 `A9-R2/handoff/`。

| 检查 | 结果 |
|---|---|
| 原 CR-001 与回归 | 1,153 次断言通过。主日志及 46 份专项日志与 A9-R2 对应文件同字节。与 B8 共用的 38 份日志同字节。原有相机和网格漂移、剪切、朝向冲突及计划后新父出现零轴的负例仍拒绝。 |
| B8 原例 | `offsetLens` 16/16，`offsetMesh` 20/20，`scaleBranch` 24/24，`repeats` 48/48。104 次独立旋转对照与原判据相容。网格、取景、方向灯、模型来源及撤销重做通过。 |
| A9-R2 补充 | `coupled`、`opposed` 各 24/24，`distant` 8/8。RollFlat 和 EqualFlat 的局部 X 各有两步相差一个浮点间隔，世界值、顶点和历史正确。`alloc`、`pressure` 对两种近裁面各注入 7 次未分组、9 次分组时的分配失败。32 次均由调用方捕获，场景、版本、渲染变更、取景与旧 Redo 不变，恢复后可正常重挂与重放。 |
| 独立反例 | [共同父级下丢失偏移](#b9-shift)与[多轴平移误拒](#b9-axes)在 A8 和 A9-R2 均能复现。临时程序在两版分别链接对应的 26 份 Release 库。`unitDistant`、`translation`、`roundLift`、`plainMesh`、`plainLens` 五组跨版输出同字节。 |

**正式窗口与保存文件**　对照 A9-R2 的运行配置，将 B8 的五条原路线逐组换用另一后端。Vulkan `Reframe`、OpenGL `LensReframe` 和 `Stretch` 首次拖放就能挂到 Anchor，Ctrl+Y 未恢复旧改名。分组前后各次成功均可单独撤销和重做。三组各存八份文件。OpenGL `ShiftOut`、`ChildOut` 拖出、拖回、撤销、重做后，Arm 的父级都依次为 Mirror、Anchor、Mirror、Anchor，八个对应阶段画布逐像素一致。五组实测 246 次按下和释放，32 份文件与 A9-R2 同字节。

**前轮反例与正例**　另 31 组重挂也换后端复跑。合计 36 组正式重挂实测 1,112 次按下和释放，坐标与请求相符。102 份另存文件中 99 份与 A9-R2 同字节，3 份仅测试改名由 `B8Earlier` 换为 `B9Earlier`。其中 18 组单向有 13 组成功、5 组按预期拒绝。`mirror`、`surface`、`RedoFineTilt`、`RedoFineShift` 均保留 Anchor，精确对照可挂到 Mirror。两端 `TiltVK`、`RedoFineTilt` 都在 (101, 172) 选中 Arm，在 (80, 213) 释放，拒绝后可以恢复旧改名。保留 [A7 首跑误选原因未明](#b7)的限制。四组旋转和三组往返的局部记录、顶点及历史正确。B7 网格与纯相机原例分组前后均可提交，`Live` 和 `LensLive` 各七份文件的父级顺序一致，`FolderOut` 与 `LevelOut` 的八个对应阶段画布相同。

**补充实窗**　另用 11 组正式窗口核对 [B9 反例和正例](#b9-shift)，实测 396 次按下和释放坐标。对照稳定 ID、父链、局部值、v1 取景绑定与来源，结合 Inspector、实际按下和释放位置、场景记录与 602 × 556 画布判定。大坐标用有理数重算保存文件的父链、六个顶点、Lens 与灯的方向，再在真实编辑器中将共同父级移回原点检验。普通坐标以两端独立加载后的双精度传播结果和同一事务的对照为准。

**相邻回归**

- [CR-002](#cr-002)　`rotate`、`scale` 分别在第 323、363 批松手并切换工具，均为 `drawn=0 granted=0`。新手势在第 349、391 批启动，可各自撤销、重做。
- **撤销和按下的真实先后**　保留 OpenGL `groupId` 首跑。原检查期待同批，实际第 336 批撤销并呈现 X = 0 的新手柄，第 337 批才收到按下，文档代 16 → 17，正确移动到 X = 0.544850409 m。文件名中的 Zero 来自原脚本，按实际保存内容判定。Vulkan `vkBatch` 第 363 批撤销并按下，未捕获，重做恢复 X = 1.063122749 m，与正式 Vulkan `groupVKId` 另存文件同字节。`vkSplit` 第 364 批撤销，等新图后在第 383 批按下，另存文件与 OpenGL 首跑同字节。以交换时点控制的 OpenGL `glBatch` 在第 323 批撤销并按下，`glSplit` 在第 325 批撤销、第 341 批按下，两者分别与 Vulkan 对应时序的另存文件同字节。四张拾取票据各完成并退休一次。[B6 首跑](#b6)的真实批次仍未知。
- [CR-003](#cr-003)　正式 OpenGL `realW` 的客户区高度 720 → 0 → 720，焦点保持。持续按住 W 未带动相机，前后文件同字节，撤销直接恢复相机绑定。
- [CR-004](#cr-004)　`held`、`compact` 分别在第 279、371 批由外部隐藏 A，第 289、383 批松开时均明确提示冲突。句柄 0.1、文档代 2 和隐藏状态不变，撤销和新操作有效。
- [CR-005](#cr-005)　正式 Vulkan `long`、OpenGL `nullid` 的拒因区与 B6、B8 对照逐像素一致。另存的 2,050 字节长 ID 和内嵌零字节的 ID 均与原场景一致，保留父链及模型来源。

**范围与限制**　本机 x64 Release，MSVC 19.44.35228，静态 CRT，1280 × 720，96 DPI。正式程序 51 组、观察程序 9 组，退出码均为 0。核对 1,430 张截图的记录及摘要，按关键区域、日志和 147 份另存文件判定。观察程序单独链接 A9-R2 的 26 份库、8 个目标文件和 4 份带记录点的源码副本。纯相机、亚像素面及退化面用 CPU 与文件确定几何和取景。沿用 [A9-R2](#a9-evidence) 的双后端设备与 Debug 回执，B9 未重跑设备探测或 Debug。分配试验限计划调用，未制造系统内存耗尽。未穷举浮点解，未测其它设备、DPI 或性能。

**只读复查**　在仓库根运行 `python -X utf8 -B build/I01-D02-T02/B9/audit.py` 核对补注后的现场，运行 `python -X utf8 -B build/I01-D02-T02/B9/evidence.py` 核对原始回执和实际结果。两者均不启动窗口。后者通过表示记录可复查，包含仍然失败的反例。用 `python -X utf8 -B build/I01-D02-T02/A9-R2/final/verify.py --receipts` 核对 A 的原件。`B9/evidence.json` 登记 2,365 项，SHA-256 为 `fc4c8d821668adc17a65386cd242f8cc127c78aa359cd0a4002e313c266289d5`，另核对 `runtime.json` 中的 544 个运行输入。复跑请另用目录与保存名。

<a id="a9"></a>
### A9-R2 · CR-001 整改候选与复查入口

2026-12-27 · [I01-D02-T02](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t02) 的前置 [T01](../2026-12-26-align-viewport-preview-and-selection/tasks.md#archive-result) 已在基准内。按[换父增量](specs/editor-domain-edits/spec.md)、[设计](design.md#parent)、[静态场景](../../../specs/static-scene/spec.md)和任务 3.1、3.2 复查 [B8 反例](#b8-origin)。确认 CR-001 剩余 P2 成立。保持现有规格、文件格式、交互语义和验收范围。

**复查入口**　在仓库根首次编辑前运行 `python -X utf8 -B build/I01-D02-T02/A9-R2/final/verify.py`，只读核对现场、产品、原件、日志、画面和场景。补注后可加 `--receipts` 复查修订版原件，再独立比对新增差异。下文未标前缀的路径相对 `build/I01-D02-T02/A9-R2/`，实际复跑请另用目录与保存名。

- **接手**　通过 B8 的 `audit.py`、`evidence.py` 与 A8 的 `verify.py --receipts`，核对 B8 的 1,816 项证据、528 份运行输入及 A8 的 1,482 项证据。`incoming.json` 与 `../B8/inputs.json` 同字节，补注后产品输入 ID 为 `8dd12b8be99828e05532ae0cd0763f84c0756cc7dec66ff0fe693a8c8fbf3524`。`before/` 从独立副本复跑 B8 的六个 A8 程序，日志与原件同字节。
- **输入**　`index.json` 索引本轮材料，`handoff.json`、`handoff/` 固定 35 份输入，`revised.json` 固定 24 份产品及构建输入。暂存 0、未暂存 26、未跟踪 9。相对基准的已跟踪差异见 `handoff.diff`。另纳入未跟踪的 `Editor/Commands/HierarchyEdit.cpp`、`Editor/Commands/HierarchyEdit.hpp`、`Editor/Panels/Hierarchy.cpp` 和六份 change 工件。验证结果见 `validation.json`。
- **相对 B8**　见 `from-B8.diff`。产品仅 [SceneTransform.cpp](../../../../Engine/Scene/SceneTransform.cpp) 增 66 行、删 13 行。保留 B 补注。另更新 [Scene 架构](../../../../Docs/Architecture/Scene.md#scene)、迭代入口、计划、tasks 和本单。[层级命令](../../../../Editor/Commands/HierarchyEdit.cpp) 仍请求 KeepWorld。[场景计划](../../../../Engine/Scene/Scene.cpp) 提供当前父链，[事务](../../../../Engine/Scene/SceneTransactions.cpp) 核对实际子树与来源，[编辑历史](../../../../Editor/Commands/EditHistory.cpp) 只在成功后推进。这些消费者和 v1 读写器均未改动。
- **构建**　VS 2022、MSVC 19.44.35228 x64、SDK 10.0.26100.0。独立静态 CRT 工程 `confirm/`，见 `configure.log`、`scene-final.log`、`release-final.log` 和 `debug-final.log`。每套 27 份库、438 个安装文件，含 381 个 Shader 包和 13 个 PNG。计入夹具后 Release 110 份、Debug 30 份资产。逐一复核 45 个独立检查程序的源文件和同一组 26 份 Release 链接库。
- **候选回执在 `final/`**　Release、Debug 主程序 SHA-256 分别为 `877c421375b369f00bcb564bc5cb344eb42637e1a9a48ca011ffe6b63e40a6cc`、`fd6a1a57625f39ed22f0035c9ed2ba6e57466ed1cbd0778806495cd92fb1cd50`。`products.json`、`results.json`、`evidence.json` 的摘要依次为 `1d0077469b6b0b365f4820152327c998072ec37a00b541a61a86174cd7ab660b`、`0deec982a35ebeffe11bd3a567a99132d151826c2f80cef6447b115bf94e9213`、`9c507a9c363c71806be162f5926310adb29c6e3dab58f74dcafef63927ba6a93`。登记 1,787 项证据。另由 `diagnostics.json` 核对第一版的 787 项材料。

<a id="a9-evidence"></a>
### A9-R2 · 共用朝向、原点和有符号缩放

**判断与修正**　在 A8 上只把 Anchor 原点移到 Z = 1 m，或只把 Z 缩放从 −1 换成 −2，就会错过和 Frame 相同的刚体朝向。两边都合入这段旋转再反乘会引入舍入差。原计划的平移与缩放已经正确，仅换成独立目标的旋转，104 次对照就能通过同一事务及撤销重做。原有拒绝条件合理，改动集中在求解候选。

**位置和旋转的求解**　按完整世界矩阵和已统一符号的刚体四元数查找共同坐标系，另按朝向查找共同旋转。两个临时索引均按分量逐值比较，重复时只记目标支上最近的一份。若先遇到相同朝向，保留就近求得的相对旋转，继续向上找到完整坐标系后再用分支的仿射关系求原点。先试这一旋转，再试完整分支求得的旋转。分支配对和原汇合处都未能精确还原时，仍可从实际世界位置复试。按世界基列拟合有符号缩放。位置残差最多校正两次，局部值不变即停。所有精确候选仍须逐值还原世界矩阵、绕序与刚体位姿。保留原世界求解、父级可逆性、来源和完整子树检查，不放宽容差，不读历史，不改用 KeepLocal。

| `final/current/` | A8 未完成 | A9-R2 实测 |
|---|---:|---|
| `offsetLens` | 10/16 | 16/16。分组前后、偏移 ±1 m、无镜像、65,536 m 的侧向和纵向相机均保持位置。Close 的最大分量差从约 1.78e−14 m 降至 0，近裁面 1e−6 m 和上限 1e−14 m 不变。文档代 3 → 4，旧 Redo 清除。 |
| `offsetMesh` | 10/20 | 20/20 双向加载，40 步的局部记录、世界矩阵和实际顶点与目标一致。ShiftIn 局部 Z = 1 m，细面位移为 0。 |
| `scaleBranch` | 10/24 | 24/24。原点相同，单轴反号、双轴反号、非均匀和整体缩放均可往返。Z2FlatIn 在 Anchor 下用单位缩放，回到 Mirror 时还原 (1, 2, 1)。 |
| `repeats` | 0/48 | 48/48。保留跨层重复坐标系、相消变换与偏移，96 步均与独立目标逐值一致。 |
| `coupled`、`opposed` | 前者 12/24，后者未跑 A8 | 各 24/24。多轴偏移与有符号缩放同时变化，直接写父变换及分层表达均通过。每组两次提交，文档代 3 → 4 → 5，旧 Redo 清除，撤销重做恢复实际接受的记录。 |

**补测发现和复验**　`final/coupled.cpp` 中 Plane 的参考局部平移为 (−0.5, 0.5, −6)。当偏移和缩放同时写在同一父级上时，先行试验仅校正一次，`../A9/final/mix1/coupled.log` 中 PlaneFlatIn 首次与 PlaneFlatOut 返程仍被拒。引入第二次受限校正后两步都逐值还原。RollFlat 和反向对照 EqualFlat 各有两步的局部 X 与参考值相差一个相邻浮点值，世界矩阵、相机、实际顶点及灯方向逐值一致，历史恢复本次接受值。见 `final/current/coupled.log` 和 `final/current/opposed.log`。

**大坐标回归**　第一版在只共用朝向时先用世界位置之差求平移。`carry` 两步局部 Z 多出约 6.16e−33 m，`branches` 两步及 `ChildOut` 两份文件的平移 X 改为负零。进一步在 `final/distant.cpp` 把共用父级平移到 (2⁶⁰, −2⁶⁰, 2⁶⁰) m。世界值的舍入掩盖了 1 m 局部差值，第一版在八组测试的首次换父中都写入零平移。修订版保留完整共同坐标系内的平移，八组两步重挂、镜头和历史均通过，16 步日志与 A8 同字节。第一版的原始比对保留在 `../A9/final/`，其程序及实窗均未计入修订版验收。

**分配失败**　`alloc` 与 `pressure` 仅在测试线程调用 Scene::Plan 时逐次注入普通分配失败。两种近裁面下，未分组的分配次数均由 5 增为 7，分组后均由 6 增为 9。新增朝向索引的节点随目标分支不同朝向的数量增长。32 次异常均由调用方捕获，场景、版本、渲染变更、取景及旧 Redo 保持，恢复后可正常提交及重放。未模拟整机内存耗尽。

**旧回归**　1,153 次断言及 37 组专项通过，38 份日志与 B8 同字节。含 `depth` 18/18、`grouping` 4/4、`camera` 8/8、`layers` 10/10。相同矩阵而刚体朝向不同的 `framekey` 仍两次接受、两次拒绝。真实漂移、剪切、方向冲突及计划后新父出现零轴仍拒绝，原 Redo 可用。保留 `inner`、`carry` 中独立端点不等的 8 组和 10 组排除，以及 `carry` 两个 Y 偏移的等价局部差。各组覆盖有重叠。

**正式窗口**　`final/authored/` 使用 B8 原版 `scenes.py` 在独立目录生成 16 份场景，均与 B8 同字节。按 `final/plans.json` 对照 `../B8/routes.json`。操作日志及截图位于 `final/` 下对应名称的日志和目录，重挂另存文件位于 `final/install/bin/Release/Assets/Scenes/`。按稳定 ID 核对 v1 内容，用有理数沿保存的父链独立复算 Anchor 的原点、基轴、取景相机位置、视线与上方向，网格例另核对模型来源、六个索引顶点和灯方向。

- OpenGL `Reframe`、Vulkan `LensReframe` 与 `Stretch` 在 (123, 235) 起拖到 (98, 172) 均首次成功。原点例的 Arm 局部 Z 为 1 m，缩放例恢复单位缩放，树行和 Inspector 同步更新。按成功后的历史增加另存和重放。首次、尝试 Ctrl+Y 和撤销后重做三份文件同字节，旧改名未恢复。撤销换父后把 Anchor 挂到 Twin，纯相机例挂到 Frame，再拖、撤销、重做和重开均符合独立端点。每组八份文件，纯相机画布只显示测试图。
- Vulkan `ShiftOut` 与 `ChildOut` 的两次拖放坐标一致。拖出、拖回、撤销、重做各自保存的 Arm 父级均为 Mirror、Anchor、Mirror、Anchor。两组对应的八个阶段逐一对比，602 × 556 画布均相差 0 像素。以上五组共复查 32 份文件和 246 次按下、释放前的坐标。
- 复跑 B8 其余 31 组重挂，70 份另存文件与 B8 原件逐字节一致。`TiltVK`（OpenGL）和 `RedoFineTilt`（Vulkan）均在 (101, 172) 选中 Arm，在 (80, 213) 释放。实际拒因与 B8 对应区域一致，可重做原改名。两端在七个关键阶段的层级区域与 B8 逐像素一致。保留 [A7 首跑误选原因未明](#b7)的限制。

**覆盖与限制**　39 组正式窗口均退出 0。含 36 组 Release 重挂、两组 Release 主路线和一组 Debug 编辑。核对重挂的 1,112 次按下、释放前的坐标，全部窗口的 105 份另存文件和 965 张截图的记录与摘要，按关键区域与文件判定。OpenGL / Vulkan 主路线七个阶段的画布分别相差 0 像素，另存文件同字节。选中球体的 X 坐标从 −2.4 m 移至约 −2.29852 m，撤销和重做恢复相应画面。Debug 的 `Coat` 保存为 `Key ## Light`，父级 ID 为 `A` 且可见。两端短采样选中同一适配器，三个帧槽均就绪并正常退出。限本机 RTX 4080 Laptop GPU、1280 × 720、96 DPI。纯相机、亚像素和退化面以 CPU 和文件为据。未穷举浮点解，未测其它设备、144 DPI 或大场景开销，不作性能结论。

**证据边界**　`../A9/` 保留第一版及此前试验。`final/r2/` 的诊断程序使用 25 份 A8 库和修订中的 Scene 库。这些结果与修订版正式构建分开，不计入本轮通过项。CR-002 至 CR-005 的处理逻辑未改，沿用 [B8 复核及限制](#b8)。本轮未重跑其专门的同批输入、零高度暂停、外部显隐冲突和长 ID 路线。

**交回 B**　建议 [X 档](#handoff)对同一候选复核原 CR-001、局部偏移与真实漂移的区分、取景及历史。仅更新 A 记录，保留原勾选。代码正确性、注释可读性均待 B 独立签收。

<a id="b8"></a>
### B8 · A8 独立复核

**版本与范围**　2026-12-27，I01-D02-T02，前置 T01 已归档。当前唯一 change 为 [complete-hierarchy-editing-and-transform-shortcuts](tasks.md)。首次编辑前在仓库根运行 `python -X utf8 -B build/I01-D02-T02/A8/final/verify.py` 通过。分支和基准与 [A8](#a8) 一致，暂存 0、未暂存 26、未跟踪 9。逐份核对 35 份输入，含新增的 3 份 Editor 文件、6 份 change 工件。相对 [B7 补注后](#b7-comments)，24 份产品及构建输入只改了 [SceneState.hpp](../../../../Engine/Scene/SceneState.hpp) 和 [SceneTransform.cpp](../../../../Engine/Scene/SceneTransform.cpp)。另核对 Scene 架构、迭代入口、计划、tasks 和本单。

候选 `I01-D02-T02-A8`，产品输入 `6dd90027d5f0dfb1b95a662f9b48cfedaf21a1aefadfbf5631902fbdb0cfe510`。核对工作包 `build/I01-D02-T02/` 中 `A8/confirm/` 与 `A8/final/` 的双配置安装、库、36 个独立检查程序及 1,482 项证据，排除先行混合链接。按 B7 的清单比对仍适用的证据。下文未标前缀的检查文件和窗口目录相对 `B8/`，场景位于 `B8/runtime/bin/Release/Assets/Scenes/`。行号对应 `A8/handoff/`。

| 核对项 | 独立结果 |
|---|---|
| CPU 与原 CR-001 | Release 1,153 次断言通过。主日志和 37 份专项日志均与 A8 同字节。与 B7 对照的 33 份中，31 份同字节。`transfer`、`witness` 各四行仅计划平移的零符号不同。复查实际顶点、世界基列、镜头及历史。真实漂移、剪切、方向冲突及计划后新父出现零轴仍拒绝。 |
| B7 触发与 A8 边界 | `depth` 18/18 往返，`grouping` 4/4，`camera` 8/8，`layers` 10/10。跨层与等深均提交。矩阵相同而刚体朝向不同的 `framekey` 中，两次轴置换精确提交，两次斜轴拒绝并保留原 Redo。 |
| 重复坐标系 | `repeats.cpp` 交换两支的深度，在各支插入 0 至 64 个节点，使用反号单位旋转、成对相消的有符号缩放与平移，另取原点差 0、±1 m。48 组双向加载，A8 的 96 步局部记录、实际世界值和六个索引顶点均与独立端点一致。 |
| 计划失败 | `alloc.cpp` 与 `pressure.cpp` 只在调用 `Scene::Plan` 的测试线程中逐次令普通分配抛出异常。两种近裁面各测未分组 5 次、分组 6 次。A8 均能在调用方捕获，场景、版本、渲染变更、取景和旧 Redo 不变。恢复后可提交、撤销及重做。保留 A7 首次严格对照 `allocA7.log` 的退出码 2。其分组后正常提交的世界值未逐值还原，近裁面 0.1 m 允许该残差。换成 1e−6 m 的 `pressureA7.log` 重现 B7 的拒绝。 |
| 仍未通过 | [原点和缩放对照](#b8-origin)在 A7 和 A8 两套 Release 库上均复现。每个专项均核对相应版本的 26 份链接库。 |

**重挂回归**　逐组对调 [A8](#a8-evidence) 的 OpenGL / Vulkan 后端，跑完 `routes.json` 中对应的 31 组正式窗口。866 次按下和释放坐标与请求一致。70 份另存文件中 67 份与 A8 同字节，另 3 份仅旧改名由 `B7Earlier` 换成 `B8Earlier`。

- `Live` 和 `LensLive` 各七份文件。挂入空组、改挂、撤销、重做后 Arm 的父级依次为 Mirror、Anchor、Mirror、Anchor。撤销改挂和分组后，原落点再次成功，两轮撤销、重做写回各自的记录。`FolderOut` 和 `LevelOut` 八个阶段分别对比画布，差异均为 0 像素。`FolderIn` 和 `PlainIn` 的首次拖放成功，旧改名无法再重做。
- 四组旋转、三组往返和其余 18 组单向均符合预期。单向 13 组成功，5 组拒绝。原相机及网格漂移例 `mirror`、`surface` 仍在 Anchor，`exact`、`control` 在 Mirror。微小物体的倾斜和平移例可重做原改名，两个精确对照能改挂。两端的 `TiltVK`、`RedoFineTilt` 均在 (101, 172) 选中 Arm，在 (80, 213) 释放。保留 [A7 首跑选中差异及原因未明的限制](#b7)。

**相邻回归**

- [CR-002](#cr-002)　`rotate`、`scale` 分别在第 327、363 批松手并切换工具，均为 `drawn=0 granted=0`。新手势在 353、391 批启动，可各自撤销重做。OpenGL `groupId` 第 337 批和 Vulkan `vkBatch` 第 366 批同批撤销再按下，均未捕获。后者重做恢复 X = 1.063122749 m，与正式 Vulkan `groupVKId` 保存文件同字节。`vkSplit` 第 366 批撤销，新位置显示后第 386 批才按下，可正常移到 0.544850409 m。4 张拾取票据各完成并退休一次。保留 [B6 首跑批次未知](#b6)的限制。
- [CR-003](#cr-003)　正式 OpenGL `realW` 保持焦点，客户区高度 720 → 0 → 720。持续按住 W 未使飞行相机位移，前后文件同字节，一次撤销恢复相机绑定。
- [CR-004](#cr-004)　`held`、`compact` 分别在第 281、374 批由外部隐藏 A。第 291、386 批松开时均提示冲突，句柄 0.1、文档代 2 和隐藏状态不变。撤销可恢复，新操作可用。
- [CR-005](#cr-005)　正式 Vulkan `long`、OpenGL `nullid` 的 Edit 拒因完整，与 B6 对应区域逐像素相同。另存后 2,050 字节长 ID、内嵌零字节的 ID、父级与实例来源均完整。

**范围与限制**　本机 x64 Release、MSVC 19.44.35228、静态 CRT，1280 × 720、96 DPI。正式程序 40 组、观察程序 7 组，退出码均为 0。后者单独链接 A8 的 26 份库、8 份目标文件及 4 份带记录点的源码副本。核对 1,089 张客户区截图的记录和摘要，按关键区域、日志和 102 份另存文件判定。五组补充重挂另核对 210 次按下和释放坐标。真实几何以 CPU 和实际模型顶点为准，尤其是 `DGeoR` 的亚像素面与 `DFlatR` 的退化面。纯相机画布为测试图。沿用 [A8](#a8-evidence) 的 Debug 与 RTX 4080 Laptop GPU 设备回执，B8 未重跑 Debug 或设备探测。分配试验限计划调用，未制造整机内存耗尽。未穷举浮点输入，未覆盖其它设备、DPI 或性能。

**只读复查**　在仓库根运行 `python -X utf8 -B build/I01-D02-T02/B8/audit.py` 核对补注后现场，运行 `python -X utf8 -B build/I01-D02-T02/B8/evidence.py` 核对原始回执与判据。后者不启动窗口，成功表示观测与记录一致，包含仍然失败的反例。另用 `python -X utf8 -B build/I01-D02-T02/A8/final/verify.py --receipts` 核对 A 的原件。`B8/evidence.json` 登记 1,816 项，SHA-256 为 `063dc74131bb18baf920b30ef87dbc52798bbe5e53acbf160159b950a108ee18`，另核对 `runtime.json` 中的 528 份运行输入。复跑请使用独立目录和保存名。

<a id="a8"></a>
### A8 · CR-001 整改候选与复查入口

2026-12-27 · [I01-D02-T02](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t02) 的前置 [T01](../2026-12-26-align-viewport-preview-and-selection/tasks.md#archive-result) 已在基准内。按[换父要求](specs/editor-domain-edits/spec.md)、[设计](design.md#parent)、[静态场景](../../../specs/static-scene/spec.md)和任务 3.1、3.2 核实 [B7 反例](#b7-depth)。剩余 P2 成立。未变更规格、编辑行为约定或验收范围。

**复查入口**　在仓库根首次编辑前运行 `python -X utf8 -B build/I01-D02-T02/A8/final/verify.py`。默认只读，核对现场、构建输入、结果、保存文件、画面及回执，不启动窗口。补注后可加 `--receipts` 核对原件，另比对新增差异。以下路径相对 `build/I01-D02-T02/A8/`。若另行复跑，请另用目录与保存名。

- **接手**　通过 B7 的 `audit.py`、`evidence.py` 和 A7 的 `verify.py --receipts`。核对 B7 的 1,567 项证据、512 份运行输入和 A7 的 1,383 项证据。`incoming.json` 与 `../B7/inputs.json` 同字节，补注后产品输入 ID 为 `1f5872fbf78ac6f64d77eb2508c68ef60e4d211b8c527d8e899d4d1f3a1342b3`。在 `before/` 独立复跑 B7 的三个 A7 程序，输出与原件同字节。
- **候选**　`index.json` 索引本轮材料，`handoff.json`、`handoff/` 固定全部 35 份输入，`revised.json` 固定 24 份产品及构建输入。暂存 0、未暂存 26、未跟踪 9。相对基准的已跟踪差异见 `handoff.diff`。另含未跟踪的 `Editor/Commands/HierarchyEdit.cpp`、`Editor/Commands/HierarchyEdit.hpp`、`Editor/Panels/Hierarchy.cpp` 及六份 change 工件。严格校验、链接、差异和任务状态见 `validation.json`。
- **本轮差异**　见 `from-B7.diff`。产品仅改 [SceneTransform.cpp](../../../../Engine/Scene/SceneTransform.cpp) 的分支求解和 [SceneState.hpp](../../../../Engine/Scene/SceneState.hpp) 的内部声明。另更新 [Scene 架构](../../../../Docs/Architecture/Scene.md#scene)、迭代入口、计划、tasks 和本单。B7 在三个源文件的注释均保留。[层级命令](../../../../Editor/Commands/HierarchyEdit.cpp) → [场景计划](../../../../Engine/Scene/Scene.cpp) → [子树事务](../../../../Engine/Scene/SceneTransactions.cpp) → [编辑历史](../../../../Editor/Commands/EditHistory.cpp) 的调用和提交规则、公开 API 及文件格式未变。
- **构建与身份**　VS 2022、MSVC 19.44.35228 x64、SDK 10.0.26100.0，独立静态 CRT 工程 `confirm/`。见 `configure.log`、`scene-final.log`、`release-final.log`、`debug-final.log`。每套 27 份库、438 个安装文件，含 381 个 Shader 包和 13 个 PNG。连同夹具核对 Release 94 份、Debug 30 份资产。36 个独立检查程序逐一核对源码及同一组 26 份 Release 链接库。
- **回执在 `final/`**　Release、Debug 主程序 SHA-256 分别为 `02a464c46b19ae48b8f581f63d0e85dd09ebdc1b63cc361aa9fcd3ffe4d4198a`、`1e2b2bd90d7c8eca4e16fe6c1c3c486a53d1cd098252b4701896a532be430b4b`。`products.json`、`results.json`、`evidence.json` 摘要依次为 `4825e1c07b092d03b7a81e3d0dace34d7fece0efac10ad66e2194fcfb2c57647`、`eb44820ada5d95dcfaa6f36cc362061b45e574a53180be09d45bd7a2a81a6e1b`、`4cbbf45bb516efd1032c6c3babf59d728c78145ebe370d3f07a62d9d6f78bc97`。登记 1,482 项证据，含单列的先行试验。

<a id="a8-evidence"></a>
### A8 · 空组前后的换父、历史与取景

**独立判断**　只把 Anchor 挂入单位变换的 AGroup，Frame 和 Anchor 的世界矩阵及刚体朝向仍逐值相同。旧求解对齐深度后错过这对节点，合入两边重复的旋转后再反解。分组后，细面和近裁面很小的相机都暴露了舍入差。仅换成独立目标的局部旋转，同一事务就能保持世界结果。因此保留原拒绝条件，修正局部候选的求解。

**处理**　以原等深汇合处为查找边界。按已提交的世界矩阵与规范化刚体朝向逐值匹配，在新父分支建临时索引，重复时保留最近的一份。从重挂根向上查找，允许两侧深度不同。匹配后在共同坐标系换算原点和朝向，按真实新父和原世界基列拟合有符号缩放。只有正向合成逐值还原世界矩阵、绕序与刚体位姿才采用。否则继续试原汇合处和原世界求解。索引只借用此次计划的场景数据，空间随目标分支长度增长。内部 `RelativeLocal` 可能分配内存，移除其 `noexcept`。保留新父可逆性、完整子树、几何、朝向与来源检查，不依赖历史，不放宽容差或改用 KeepLocal。

| `final/current/` 程序 | A7 未完成 | A8 实测 |
|---|---:|---|
| `depth` | 10/18 | 18/18，从两端分别加载。36 步均与独立目标的局部记录相同，世界矩阵、顶点与细面位移差为零。每组两次提交，文档代 3 → 4 → 5，旧 Redo 清除，撤销与重做还原。另有 36 次只替换旋转的对照。 |
| `grouping` | 分组后 3/4 | 镜像、无镜像、非均匀缩放及对照均通过。分组 1 → 2，换父 2 → 3，撤销两步后在根级再试 5 → 6。实际记录、世界值、取景及历史一致。 |
| `camera` | 3/8 | 8/8。无网格和灯。分组后的 Close 从约 1.78e−14 m 降为 0，近裁面 1e−6 m 与 1e−14 m 上限不变。65,536 m 偏移的两轴用例也为 0。每次只提交一步。 |
| `layers` | 8/10 | 10/10。补测反号单位旋转、相消平移和有符号缩放、64 个中间节点及两支多处等价坐标系。20 步的局部记录和世界结果均逐值还原。 |

**同矩阵、不同刚体朝向**　`framekey` 让新父级绕 X 旋转半周、Y 和 Z 同时取负缩放。它与上级的几何矩阵相同，镜头朝向不同。分组与不分组各做两次。轴置换可以用有符号缩放补偿，两次都精确提交并清除旧 Redo。斜轴需要非对角变换，两次均拒绝，文档代保持 3，原改名仍可重做。四次都核对取景、来源、顶点与历史。

**旧回归**　1,153 次断言及 32 组专项通过，核对 14 份夹具。`turn` 5/5、`minimal` 48/48、`inner` 34/34、`carry` 6/6、`branches` 12/12、`origins` 10/10。各组有重叠。`inner`、`carry` 仍分别排除 8、10 组独立端点不等的输入。`carry` 两次 Y 偏移仍有约 2.22e−16 m 的等价局部差，世界结果相同。真实漂移、剪切、朝向冲突及迟到的零轴仍拒绝，原历史可重做。

**日志差异**　与 B7 对照，33 份旧日志中 31 份同字节。首次全字节比对在 `transfer` 停下，保留 `final/strictlogs.py` 与复现输出 `final/probe-logs.log`。逐行检查 `transfer`、`witness`，各自仅 To5、Large5、Plane5、Lens5 的计划平移 X 从 `-0` 变为 `0`，其余字节一致。同时核对了世界矩阵、顶点、提交次数和历史。

**正式窗口**　用 `final/plans.json` 对照 `../B7/routes.json`，实跑以下重挂。按稳定 ID 比较 v1 文件，补齐读取端默认值。在含细面、灯和取景相机的反例中，另用有理数从局部记录逐级复算六个索引顶点、相机位置、视线、上方向及灯方向。核对来源、取景绑定、层级行和 Inspector。截图与按键记录在 `final/` 下各同名目录及相邻日志，这些重挂的另存文件在 `final/install/bin/Release/Assets/Scenes/`。

- Vulkan `Live` 与 OpenGL `LensLive` 实测从 (123, 235) 放到 (98, 172)。在 B7 被拒的那一步成功后多出一条历史，因此追加保存、撤销、重做和再次撤销，再撤销分组。每组七份文件。分组后的 Arm 依次位于 Mirror、Anchor、Mirror、Anchor 下。撤销分组后依次为 Mirror、Anchor、Anchor。撤销与重做对应文件同字节。纯相机场景的画布是测试图，用实际世界值和文件证明 Lens 取景。
- OpenGL `FolderOut`、`LevelOut` 拖出、拖回、撤销、重做均依次保存于 Mirror、Anchor、Mirror、Anchor 下。两组只改变 Anchor 是否挂在空组下。八个阶段的 602 × 556 画布分别逐像素一致。Vulkan `FolderIn`、OpenGL `PlainIn` 独立加载后首次拖回成功，Ctrl+Y 未恢复旧改名。撤销再重做后重开，仍是 Anchor 下的 Arm。
- 其余重挂包括 B6 的四组旋转、三组往返及 18 组单向。单向 13 组成功、5 组拒绝。Vulkan `TiltVK` 和 OpenGL `RedoFineTilt` 都在 (101, 172) 选中 Arm，放到 (80, 213) 时拒绝，原改名仍可重做。31 组共 866 次按下和释放前的客户区坐标与脚本一致。原有 25 组共保存 46 份文件，均与 B7 原件逐字节相同。保留 [A7 首跑选中差异](#b7)及其原因未明的限制。

**覆盖与限制**　34 组正式程序实跑，含 31 组 Release 重挂、两组 Release 主路线和一组 Debug 编辑。退出码均为 0。共另存 73 份文件。核对 827 张截图的记录和摘要，按关键区域与保存文件判定。OpenGL / Vulkan 主路线七个阶段的画布差异均为 0 像素，另存文件同字节。选中物体 X 坐标从 −2.4 m 移至约 −2.29852 m，撤销与重做恢复相应画面。Debug 中 `Coat` 显示为 `Key ## Light`，保存后父级 ID 为 `A`，可见性为真。两端短采样选中同一适配器，三个帧槽均就绪并正常退出。限本机 RTX 4080 Laptop GPU、1280 × 720、96 DPI。`DGeoR` 的亚像素面和 `DFlatR` 的退化面以 CPU 和文件为据。未穷举浮点解，未测其它设备、144 DPI、内存耗尽或大场景开销，不作性能结论。

**证据边界**　`final/prior` 为 A7 链接输入的补充对照。`final/p1` 和 `final/expanded` 用 25 份 A7 库与先行 Scene 库定位，未计入正式检查。旧输入、程序、日志和源码均留存。CR-002 至 CR-005 的相关处理逻辑未改，保留 [B7 已通过的结论和限制](#b7)，本轮未重跑其专门的同批输入、窗口缩放、外部冲突及长 ID 路线。

**交回 B**　建议 [X 档](#handoff)独立复核跨深度匹配、等价矩阵的刚体约束、来源与历史。仅更新 A 记录，原勾选未动。CR-001 的 B 复核和两项签收仍待完成。

<a id="b7"></a>
### B7 · A7 独立复核

**版本与范围**　2026-12-27，I01-D02-T02 对应唯一活动 change，前置 T01 已归档。首次编辑前在仓库根运行 `python -X utf8 -B build/I01-D02-T02/A7/final/verify.py` 通过。分支、基准与 [A7](#a7) 一致，暂存 0、未暂存 26、未跟踪 9。对照 35 份输入，包含 3 份新增 Editor 文件及 6 份 change 工件。相对 [B6](#b6-comments)，24 份产品和构建输入只有 [Scene.cpp](../../../../Engine/Scene/Scene.cpp)、[SceneState.hpp](../../../../Engine/Scene/SceneState.hpp)、[SceneTransform.cpp](../../../../Engine/Scene/SceneTransform.cpp) 变化。另核对 Scene 架构、迭代入口、计划、tasks 和本单。

待审版本 `I01-D02-T02-A7`，产品输入 `3f354652abf453ffdfc43a6cd17fecf2603274fe4096e1c1dc5a1ef3bc9bd306`。在 `build/I01-D02-T02/` 核对 `A7/revised.json`、`A7/confirm/`、`A7/final/` 的静态 CRT 双配置安装与库、31 个独立检查程序、1,383 项证据和 B6 的 1,394 项证据。排除早期混合链接与中间结果。下文单列的检查名、文件名和窗口目录均在工作包的 `B7/` 中，源码行号对应 `A7/handoff/`。

| 检查 | 本轮观察 |
|---|---|
| 原 CPU 触发 | MSVC 19.44.35228 x64 Release。独立重跑 1,153 次断言及 `runs.json` 的 32 组专项，33 份日志与 A7 同字节。与 B6 重叠的 27 份中 25 份未变，`transfer`、`witness` 各四例只改变计划平移的正负零。剪切、零轴、相机朝向冲突、真实漂移和迟到的不可逆父级仍会触发拒绝，旧 Redo 可用。 |
| [B6 反例](#b6-turn) | `turn` 5/5、`minimal` 48/48、`inner` 34/34、`carry` 6/6，另验 `branches` 12/12 和 `origins` 10/10。各组独立两次换父和历史重放通过，世界矩阵与顶点逐值相同。`inner` 和 `carry` 仍分别排除 8、10 组独立端点不等的输入。各程序覆盖有重叠。`carry` 的两次 Y 偏移在世界结果不变时有约 2.22e−16 m 局部差异。 |
| B7 新触发 | [不同深度的等价坐标系](#b7-depth)。`depth.cpp`、`grouping.cpp`、`camera.cpp` 分别链接 A6 和 A7 对应的 26 份库。先建独立源与目标，再走层级命令、真实事务、撤销和重做。`regroup.cpp` 首次核对 A6 时，在去掉 Frame 旋转的对照中误把整体反号的四元数判为不同。`grouping.cpp` 对独立目标允许整体反号，历史仍与实际接受的记录逐值比较。保留首跑日志。 |
| 重挂与重开 | 调换 OpenGL / Vulkan 后端，复跑 A7 的 24 组重挂。`TurnMirror`、`TurnUnit`、`TurnControl` 均按 Mirror、Anchor、Mirror、Anchor 完成两次拖动、撤销和重做。`TurnDirect` 首次拖回成功且清除原改名分支。另 20 组原有成功和拒绝边界不变。按稳定 ID、v1 默认值与父链复核文件，用有理数独立复算旋转场景的六个索引顶点、相机位置、视线、上方向及灯方向。 |
| [CR-002](#cr-002) | `rotate`、`scale` 在第 321、363 批释放并切换工具，旧手柄未绘制且未获命中资格。第 348、391 批的新手势可独立重放。OpenGL `groupId` 第 342 批、Vulkan `vkBatch` 第 365 批先撤销再按背景，均未捕获。重做恢复 X = 1.063122749 m，正式 Vulkan 文件与同批对照同字节。`vkSplit` 第 364 批撤销，新手柄显示后第 383 批再按，合法移动至 0.544850409 m。4 张拾取票据各完成并退休一次。保留 B6 首跑实际批次未知的限制。 |
| [CR-003](#cr-003)、[CR-004](#cr-004)、[CR-005](#cr-005) | 正式 OpenGL `realW` 在保持焦点时将高度从 720 降至 0 再恢复。持续按住 W 未产生额外位移，前后文件同字节，撤销恢复取景绑定。`held`、`compact` 在第 278、371 批被外部隐藏，第 288、383 批的旧释放均提示冲突，文档代保持 2。撤销和新操作可用。正式 Vulkan `long`、OpenGL `nullid` 的拒因区与 B6 逐像素相同。另存的 2,050 字节和内嵌零 ID、父链与来源均保留。 |

**选中差异**　A7 的 Vulkan `RedoFineTilt` 首跑在重挂前已选中并改名 Anchor，原回执没有实际按下坐标，原因待确认。B7 在 Vulkan `TiltVK` 和 OpenGL `RedoFineTilt` 记录鼠标按下和释放前的客户区坐标。按下和起拖为 (101, 172)，落点为 (80, 213)。两组均选中并改名 Arm。撤销改名后尝试换父，拒绝后仍能重做改名。两次选中行区域与 A7 的 `RepeatTilt`、`PositionTilt` 逐像素相同。B7 未复现误选，保留首跑差异与限制。

**范围与限制**　`runtime.json` 固定 512 份安装及夹具输入，`scenes.json` 和 `cameraScenes.json` 固定新增的 16 份场景。正式 Release 35 组、受控观察 7 组，均退出 0。核对 951 张客户区截图的记录与摘要，比较关键区域和文件。观察程序由 A7 源码副本、8 份运行时对象和 26 份库构建，仅用于时序、拾取及外部显隐冲突。限本机 RTX 4080 Laptop GPU、OpenGL / Vulkan、1280 × 720、96 DPI。复用 A7 双端主路线、Debug 和设备短采样及 B6 未受影响的时序。DGeoR 亚像素与 DFlatR 退化面的几何以 CPU 和文件为据。未穷举浮点输入，未测其它硬件、144 DPI 或大网格性能，不推断实际发生频率。

**复查**　在 `build/I01-D02-T02/` 运行 `python -X utf8 -B B7/evidence.py` 校对 1,567 项观察材料，含已确认的误拒。`B7/evidence.json` 的 SHA-256 为 `4ab559a52d277d01ca0db641a0c6d33c18a8528545500bf6eaa473e3dade4357`。运行 `python -X utf8 -B B7/audit.py` 核对交还现场，`python -X utf8 -B A7/final/verify.py --receipts` 核实原件。窗口记录含输入、截图、日志、状态及退出码。场景在 `B7/runtime/bin/Release/Assets/Scenes/`。整改复跑须另用目录与保存名，按下述修正预期判断结果。

<a id="a7"></a>
### A7 · CR-001 整改候选与复查入口

2026-12-27 · [I01-D02-T02](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t02) 的前置 [T01](../2026-12-26-align-viewport-preview-and-selection/tasks.md#archive-result) 已在基准内。按[层级增量](specs/editor-domain-edits/spec.md) 85–97、[设计](design.md#parent)、[静态场景](../../../specs/static-scene/spec.md)及任务 3.1、3.2 复查 [B6 反例](#b6-turn)。确认剩余 P2 误拒成立。未修改主规格、文件格式、交互语义或验收范围。

**复查入口**　在仓库根首次编辑前运行 `python -X utf8 -B build/I01-D02-T02/A7/final/verify.py`，默认只读核对现场和回执，不启动窗口。补注后可加 `--receipts` 复查原件，再独立比对新差异。下文路径相对 `build/I01-D02-T02/A7/`。另行复跑请使用独立目录和保存名。

- **接手**　B6 的 `audit.py`、`evidence.py` 及 A6 的 `verify.py --receipts` 通过。核对 B6 的 1,394 项证据、504 份运行输入和 A6 的 1,994 项证据。`incoming.json` 与 `../B6/inputs.json` 同字节，补注后的产品输入为 `7f919584ee85ac4c9165a08c396a53602827f7921139634f81ee7a2031e9f2ce`。`before/` 用独立副本复跑 B6 的四个 A6 程序，输出与原件同字节。
- **待审版本**　`index.json`、`handoff.json` 与 `handoff/` 固定 35 份输入。`revised.json` 固定 24 份产品及构建输入。暂存 0、未暂存 26、未跟踪 9。相对基准的已跟踪差异见 `handoff.diff`。未跟踪的 `Editor/Commands/HierarchyEdit.cpp`、`Editor/Commands/HierarchyEdit.hpp`、`Editor/Panels/Hierarchy.cpp` 和六份 change 工件均纳入清单。OpenSpec、链接、差异和任务状态见 `validation.json`。
- **实际差异**　`from-B6.diff` 对照补注后现场。产品只改 [Scene.cpp](../../../../Engine/Scene/Scene.cpp) 的调用、[SceneState.hpp](../../../../Engine/Scene/SceneState.hpp) 的内部声明和 [SceneTransform.cpp](../../../../Engine/Scene/SceneTransform.cpp) 的求解。另更新 [Scene 架构](../../../../Docs/Architecture/Scene.md#scene)、迭代入口、计划、tasks 和本单。保留 B 补注、原问题、证据及勾选。公开 API、[层级命令](../../../../Editor/Commands/HierarchyEdit.cpp)、[子树事务](../../../../Engine/Scene/SceneTransactions.cpp)、[编辑历史](../../../../Editor/Commands/EditHistory.cpp) 及读写器未变。
- **构建与身份**　VS 2022、MSVC 19.44.35228 x64、SDK 10.0.26100.0，独立静态 CRT 工程 `confirm/`。见 `configure.log`、`scene-final.log`、`release-final.log`、`debug-final.log`。每套 27 份库、438 个安装文件，含 381 个 Shader 包和 13 个 PNG。另核含夹具的 Release 78 份、Debug 30 份资产。31 个独立程序逐份核对实际源码及同一组 26 份 Release 链接库。
- **候选回执在 `final/`**　Release、Debug 主程序 SHA-256 分别为 `60e4fa47adf13e85731bdd7d64fd38bcd76729c0d4e1e2a57933b2a68c905d30`、`454ef269ce09138c1eb84e08e437fbf015014453e8bf399a0b2a0d4f21f2dcdf`。`products.json`、`results.json`、`evidence.json` 摘要依次为 `7829155bd3a6d8e423a3c3f0bfeb14d2b540ee3dfddd4a4777f84f391a06829a`、`9a9a68310e1949eb9c10c8ecf049f4bdc084d28cde360fd09cca03d6accb46d2`、`f00f882b69aa771bc01396cc916ebf187864ed98491d2feb0828f0d3d2d08ed9`。共登记 1,383 项证据，含下述早期试验。

<a id="a7-evidence"></a>
### A7 · 两级旋转、直接拖回与失败边界

**独立判断**　共同祖先的旋转参与两次世界朝向合成后，反乘所得四元数与原始记录相差舍入量。旧版 TurnMirror 返程顶点偏差约 8.88e−16 m。直接加载 Mirror 下的 Arm 后首次拖回也失败。仅替换计划中的局部旋转，原 KeepWorld 事务就能按目标通过。因此修正局部求解，保留原逐面位移限制。

**处理**　计划借用同场景的目标节点。先按原判据核对新父可逆性，保留已有局部值的直接换算。需要组合两条分支时，沿当前父链对齐深度，合成到共同祖先或提供逐值相同坐标系的节点。用仿射变换换算原点，用旋转链换算朝向，再按真实新父与既有世界基列求有符号缩放。试算必须逐值还原世界矩阵、绕序和刚体位姿，失败仍可走原世界求解。提交与重放仍检查完整子树和真实来源，局部求解不读取撤销栈，不放宽容差，也不自动改用 KeepLocal。

| `final/current/` 的程序 | A6 未完成 | A7 实测 |
|---|---:|---|
| `turn` | 3/5 | 5/5 往返，含 TurnDirect 首次拖回、TurnWide 去掉细面。十步均与目标原始记录一致，另有十次只替换计划旋转的同事务对照。 |
| `minimal` | 32/48 | 48/48 往返。覆盖父子与同级父链、镜像及无镜像、独立正向与反向加载。 |
| `inner` | 4/34 | 34/34 往返，含非均匀缩放与换轴。按原条件排除 8 组端点不等的输入。 |
| `carry` | 0/6 | 6/6 往返。排除 10 组端点不等的输入。NestedY、PeerY 去程的局部平移与独立目标最大分量差约 2.22e−16 m，世界结果逐值相等，返程还原原始记录。 |

各组有重叠，分开计数。每个纳入的端点先独立创建并比较真实场景。两次换父分别推进一次文档代，旧 Redo 清除，连续撤销、重做各两次，恢复对应记录。Arm、Panel、Lens 的世界矩阵、绕序、位姿、包围盒、取景、灯方向和索引顶点均与起点一致。另用 `branches` 的 12 组和 `origins` 的 10 组覆盖深层父链、不同根下相同的坐标系，以及薄尺度、大平移和局部偏移。22 组均双向到达原始目标。

**原回归**　1,153 次断言与 B6 的 26 组专项通过。27 份日志中 25 份与 B6 同字节。`transfer`、`witness` 在同四例 To5、Large5、Plane5、Lens5 仅 `planT` 的零分量符号变化。逐行比对其余字节，三轴数值、矩阵及顶点差均为零。剪切、真实漂移、不可逆新父和相机朝向冲突仍拒绝，文档及原重做分支保留。复用脚本首次汇总时在本轮目录查找 A5 旧日志，`boundary` 程序已退出 0。按 A6 留存路径和 B6 清单重新比较并再跑，六组结果与两份原件同字节。

**实窗**　沿用 `../B6/routes.json` 中 24 组重挂的操作顺序和后端，A7 使用独立目录和另存名。Vulkan TurnMirror、OpenGL TurnUnit 与 TurnControl 拖出、拖回、撤销、重做的四份文件依次记录 Mirror、Anchor、Mirror、Anchor。第一与第三份、第二与第四份分别同字节。Vulkan TurnDirect 直接加载 Arm 已在 Mirror 下、局部旋转为 (1, 0, 0, 0) 的场景，首次拖回成功，Ctrl+Y 不会恢复已撤销的改名，再撤销重做后重开仍在 Anchor。按稳定 ID 核对 Lens 绑定、局部值和来源，用模型坐标及文件父链独立复算六个顶点、相机位置、视线、上方向与灯方向。另 20 组保留原来的合法换父与拒绝结果。核对层级、Inspector、Edit 拒因和同选择状态的 602 × 556 画布。

**首跑的选中差异**　`final/RedoFineTilt/` 的 `Sarm` 已选中 Anchor，`Snamed` 和另存文件确认改名落在 Anchor。随后拖的是 Arm，漂移被拒绝。已保留这次记录，未将它计入同一实体的重做验证。差异出现在进入重挂求解之前，[树行选择](../../../../Editor/Panels/Hierarchy.cpp)和输入分发均未改动。首跑没有记录实际按下坐标，原因未确定，交 B 留意。相同路线重跑 `RepeatTilt` 计入上述 24 组。附加 `PositionTilt` 在客户区按下和释放前记录光标，选中及起拖为 (101, 172)，落点为 (80, 213)。两次均命中 Arm，拒绝后可重做原改名，另存文件与 B6 同字节。各组拖放前的选中和改名区域已同 B6 逐像素比较。

**主路线与设备**　OpenGL 和 Vulkan 新增 `Key Light`、聚焦并移动 `reference-01`、撤销重做，七处画布和另存文件跨后端相同。Debug 核对 `Key ## Light`、显隐和重挂。计入 27 组正式窗口、648 张客户区截图。含前述首跑与附加复验共 29 组、696 张，均退出 0。`final/` 下每组留有 `input.json`、`state.jsonl`、截图及 `exit.json`，场景在 `final/install/bin/Release/Assets/Scenes/` 与 `final/debug/bin/Debug/Assets/Scenes/`。两端短采样使用同一适配器，无回退。每端三个帧槽均就绪且正常关闭，见 `final/device-opengl/` 和 `final/device-vulkan/`，仅作功能核对。

**试验与限制**　`final/prior/` 用 A6 原库复现。`final/` 下 `p1/`、`p1old/`、`p2/`、`offsets/`、`p3/` 的新 Scene 库搭配 25 份 A6 库，仅用于定位。首版改变了部分单位旋转的原始分量，第二版在非零偏移的三次操作上仍误拒。补正后用完整 A7 重建复测。未穷举浮点局部解。亚像素 DGeoR 和退化面 DFlatR 的几何以 CPU 和文件为据。限本机 RTX 4080 Laptop GPU、1280 × 720、96 DPI。未测其它设备、144 DPI、大网格耗时或重跑全部受控时序。保留 [B6](#b6) 对 CR-002 至 CR-005 的通过结论和 Vulkan 首跑批次未知的限制。代码与注释均待 B 复核。

<a id="b6"></a>
### B6 · A6 独立复核

**候选与差异**　2026-12-27，当前唯一活动 change 对应 I01-D02-T02，T01 已归档。首次编辑前在仓库根运行 `python -X utf8 -B build/I01-D02-T02/A6/final/verify.py` 通过。分支、基准与 [A6](#a6) 一致，暂存 0，未暂存 26，未跟踪 9。核对 35 份输入，含 3 份新增 Editor 源码及 6 份 change 工件。相对 [B5](#b5-comments)，24 份产品与构建输入中仅 SceneTransform.cpp 变化。另核对 Scene 架构、迭代入口、计划、tasks 和本单。

待审产品为 `I01-D02-T02-A6`，输入 ID `364fac64dbf807541e7fc2268950a87be85b54f21be98500f6cb7fe2487280c7`。按 `A6/revised.json`、`A6/confirm/` 和 `A6/final/` 核对静态 CRT 的两套安装、库、程序、夹具与 1,994 项证据。排除先行工程、混合链接和中间窗口结果。以下目录相对 `build/I01-D02-T02/`，本轮检查文件和窗口记录位于 `B6/`，源码行号对应 `A6/handoff/`。B6 窗口使用独立用户配置、回执目录与另存名。

| 检查 | 复验结果 |
|---|---|
| 原 CPU 触发 | MSVC 19.44.35228 x64 Release。重跑 1,153 次断言及 `B6/runs.json` 的 26 组专项，27 份输出与 A6 同字节。含 B4 的 60 次原例及 11 次相邻输入、B5 的 30 次换父、16 组往返 32 步和 3 组列值对照。另验 16 组轴变换、8 组嵌套或同级父链、2 组保留局部缩放的往返。各组有重叠。 |
| [CR-001](#cr-001) 的保护条件 | `boundary.log` 六组与 B5 一致。计划后祖先变零轴、父级删除或压平后子相机朝向改变均拒绝，旧分支可重做。重做时遇到零轴仍拒绝，恢复父链后可重试。另验剪切、反射、手柄求逆边界、迟到变更、原有零轴父级和来源。 |
| B6 新对照 | `carry.cpp`、`inner.cpp`、`minimal.cpp`、`turn.cpp` 分别在 A5、A6 上链接对应版本的 26 份库。先独立创建两个合法端点，比较 Arm、Panel、Lens 的世界矩阵、绕序、位姿、包围盒、方向、取景和索引顶点，再走层级命令与历史。仅计入端点逐值一致的输入，去程失败即停。详见下表及 [TurnMirror](#b6-turn) 的同一事务对照。 |
| B1 至 B5 重挂实窗 | 把 A6 的 20 组 Release 重挂用例调换 OpenGL / Vulkan 后端复跑。Trip90、Plane90、TripControl 两次拖放、撤销、重做依次保存 Mirror、Anchor、Mirror、Anchor。Signed7、Signed5 均达到单位局部值。七组 B4 精确输入到达目标。原相机、远坐标及两组微小尺度漂移留在 Anchor，四组合法对照提交。按稳定 ID 和 v1 默认值核对文件，沿实际父链用模型坐标复算顶点。两组微小尺度例的旧改名可重做。 |
| [CR-002](#cr-002) | `rotate`、`scale` 在批次 322、361 释放并切换工具，旧手柄未绘制且未获命中资格，下一批未捕获。349、389 的新手势可各自撤销和重做。`groupId` 的 336 批先撤销再按上一帧的背景点，文档代仅 15 → 16，Redo 可用。正式 Vulkan 重跑 `groupRetry` 恢复 X = 1.063122749 m，五处画布及 Inspector 变换区与 `groupId` 一致。票据 324、363、337 各退休一次。 |
| [CR-003](#cr-003)、[CR-004](#cr-004) | 正式 OpenGL `realW` 保持焦点，客户区高度 720 → 0 → 720。按住 W 的两次飞行画布及另存文件相同，撤销恢复相机绑定。`held`、`compact` 在 279、371 外部隐藏，289、383 的旧释放提示冲突，文档代仍为 2。332、409 的撤销恢复原值。换选与新操作对照通过。 |
| [CR-005](#cr-005) | 正式 Vulkan `long` 和 OpenGL `nullid` 重放 2,050 字节与内嵌零的 ID。Edit 拒因区与 B5 逐像素一致，另存文件保留原 ID、局部值、父链及来源。 |

**CR-001 新对照**　每组要求两次独立换父。未完成包含去程或返程被拒绝。组间有重复，不合计失败率。

| B6 程序 | 额外检查 | 排除端点不等 | 纳入组数 | A5 未完成 | A6 未完成 |
|---|---|---:|---:|---:|---:|
| `carry` | 保留局部偏移和缩放 | 10 | 6 | 4 | 0 |
| `inner` | 非均匀缩放下组合旋转 | 8 | 34 | 8 | 4 |
| `minimal` | 仅保留旋转及可选镜像，独立构造两向输入 | 0 | 48 | 32 | 32 |
| `turn` | 实窗同构场景、反向直挂、去掉细面等对照 | 0 | 5 | 3 | 3 |

**CR-002 时序与限制**　正式 Vulkan 首跑 `groupVKId` 另存 X = 0.544850409 m。该窗口未记录批次，不能从文件反推按下时已显示的手柄。保留首跑与重跑。复查[启动条件](../../../../Editor/Session/EditorSession.cpp) 1422–1435 和[世界位置核对](../../../../Editor/Viewport/ViewportGizmo.cpp) 145–160，并以同一按下点 (574, 409) 对照实际交换。

- OpenGL `groupId` 第 336 批、Vulkan `groupVKTrace` 第 376 批、固定交换后再投递的 `vkBatch` 第 361 批均确认撤销与按下同批。已交付 X = 1.063122749 m，撤销后 X = 0，旧图上该处是背景。三次均未启动手柄，票据 337、377、362 均按背景完成并退休。两份 Vulkan 重做文件与正式重跑逐字节相同。
- `vkSplit` 第 367 批撤销，第 386 批已交付 X = 0 的手柄，第 387 批再按同一点才开始新手势。文档代 16 → 17，另存与首跑同字节。首跑原因待确认，已知同批的证据支持保留原通过结论。早期 `groupGated`、`groupSplit` 的 Ctrl 晚于 Z 到达，均未执行该次撤销。保留日志并排除这两次时序判断，后用 `pivot.py` 在暂停前按住 Ctrl 并明确投递鼠标位置。

**范围与限制**　`B6/runtime.json` 固定 504 份安装和夹具输入，`B6/scenes.json` 另列 4 对场景。正式 Release 29 组、受控观察 10 组均退出 0，含上述两组无效时序。逐项核对 855 张客户区截图的记录及摘要，比较关键区域和文件。TripControl 初次回放在拖放前失去焦点，保护检查中止，留存于 `TripControlInterrupted/`，计入的是完整重跑。观察程序由 A6 相关源码副本、8 份运行时对象及 26 份库构建，仅用来核对手柄时序、拾取和外部显隐冲突。限本机 RTX 4080 Laptop GPU、OpenGL / Vulkan、1280 × 720、96 DPI。复用 A6 关联的主路线、Debug、设备短采样和前轮未受影响的其它时序。亚像素 DGeoR 和只读测试图 DFlatR 的几何以 CPU 与文件为据。未穷举浮点解，未验证其它硬件、144 DPI 或大网格性能，不推断自然触发频率。

**复查**　在工作包目录执行 `python -X utf8 -B B6/evidence.py` 复核原始证据。清单 `B6/evidence.json` 共 1,394 项，SHA-256 为 `dc911c8917bac9c8649243e26cf69549918b0ef851becffc10bc116f0098da00`。执行 `python -X utf8 -B B6/audit.py` 对照交还现场，`python -X utf8 -B A6/final/verify.py --receipts` 核对 A6 原件。窗口有 `input.json`、`state.jsonl`、截图、日志及 `exit.json`。场景在 `B6/runtime/bin/Release/Assets/Scenes/`。这些只读核对复现的是本轮观察值，退出 0 也包含已确认的拒绝。整改后须在副本上换用新产物和另存名，对照 [CR-001](#b6-turn) 的预期重新判断。

<a id="a6"></a>
### A6 · CR-001 整改候选与复查入口

2026-12-27 · [I01-D02-T02](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t02) 的前置 [T01](../2026-12-26-align-viewport-preview-and-selection/tasks.md#archive-result) 已在基准内。按[重挂增量](specs/editor-domain-edits/spec.md) 85–97、[静态场景](../../../specs/static-scene/spec.md)及任务 3.1、3.2 复验 [B5 退回](#b5-result)。在 A5 上复现了 [CR-001](#cr-001) 的误拒，CR-002 至 CR-005 的实现和相关输入路径未变。未变更主规格、格式、操作语义或验收范围。

**复查入口**　在仓库根首次编辑前运行 `python -X utf8 -B build/I01-D02-T02/A6/final/verify.py`，默认只读核对当前现场、原件及结果，不启动窗口。B 补注后可加 `--receipts` 核对原件，再独立比较新差异。下文相对 `build/I01-D02-T02/A6/`。复跑请另用工作目录和另存名。

- **接手与复现**　接手时核对 A5 的 1,138 项证据、B5 的 1,022 项证据及 494 份运行输入。`incoming.json` 与 `../B5/inputs.json` 同字节，补注后产品输入为 `5af1109d607e024d2ddd4de0bea9fb7818eda878e438e47a6a2e9052ccdf99ea`。在 `before/` 用独立副本重跑 B5 的四个 A5 程序，四份日志与原件相同。
- **待审版本**　`index.json`、`handoff.json` 和 `handoff/` 固定 35 份输入。`revised.json` 固定 24 份产品及构建输入。暂存 0，未暂存 26，未跟踪 9。相对基准的已跟踪差异见 `handoff.diff`。未跟踪的 `Editor/Commands/HierarchyEdit.cpp`、`Editor/Commands/HierarchyEdit.hpp`、`Editor/Panels/Hierarchy.cpp` 和六份 change 工件均纳入清单。OpenSpec、链接、差异与任务核对见 `validation.json`。
- **本轮差异**　`from-B5.diff` 对照交还现场。产品只改 [SceneTransform.cpp](../../../../Engine/Scene/SceneTransform.cpp)，另更新 [Scene 架构](../../../../Docs/Architecture/Scene.md#scene)、迭代入口、计划、tasks 和本单。保留 B 在三份源码所补注释、历次证据及勾选。[层级命令](../../../../Editor/Commands/HierarchyEdit.cpp) → [计划与重放](../../../../Engine/Scene/Scene.cpp) → [子树事务](../../../../Engine/Scene/SceneTransactions.cpp) → [编辑历史](../../../../Editor/Commands/EditHistory.cpp) 均沿原合同。
- **构建与身份**　独立静态 CRT 工程 `confirm/`，VS 2022、MSVC 19.44.35228 x64、SDK 10.0.26100.0。见 `configure-final.log`、`scene-final.log`、`release-final.log` 和 `debug-final.log`。每套 27 份库、438 个安装文件，含 381 个 Shader 包及 13 个 PNG。另核含夹具的 Release 70 份、Debug 30 份资产。25 个独立检查程序逐份核对源码及同一组 26 份 Release 链接库。
- **候选回执在 `final/`**　Release、Debug 主程序 SHA-256 分别为 `1ed90a68ac95b58fe0e70ad1689468b4fc038e8ebd8eb233af959edb44e526d2`、`5584ac9c7dca44b36996fdc8531941856cf81d67c0a678e908ad0682c2e7d1b6`。`products.json`、`results.json`、`evidence.json` 摘要依次为 `e7bd79dbd1cd554cfa8f58bf97d0f83cc9a5044e8c125e4168f75b615936c9e2`、`2163dd763f4f0dfcffcbb639aba83ac2f3e73f74381c19bfcc16e51445da1ea2`、`f34cbe3a1ff6009454fcb7324b842ccef35731853125d6767f6dc5aa0e133a0e`。共登记 1,994 项证据，含下列先行试验。

<a id="a6-evidence"></a>
### A6 · 精确重挂与拒绝边界

**独立判断**　旧解将 90° 旋转的两个基列长度当成缩放值 1.0000000000000002，返程顶点偏差约 4.44e−16 m，超过该细面约 1.49e−16 m 的上限。七倍缩放下，父轴比例回乘本身也有残差。两例都有能逐值重建世界结果的记录。应修正局部求解，保留逐面判据。

**处理**　先检查新父可逆性。保留原父轴换算，允许沿无旋转的子级合成已有创作值，遇到旋转或目标父级即停。必要时按刚体朝向和单位缩放下的世界基列直接求有符号缩放。每轴只试主分量的商及其相邻浮点值，按实际乘法顺序核对整列。精确候选必须经 `ComputeWorld` 逐值还原世界矩阵、绕序及刚体位姿。否则仍走原通用 TRS 分解。最终提交和重放继续检查实际子树，无容差放宽、历史取值或自动 KeepLocal。

| 检查入口 | 本轮候选实测 |
|---|---|
| `final/current/` 的 `transfer`、`witness` | A5 在 B5 的 From2、From4 上误拒，现 30/30 提交。原检查和加强检查对照同一批输入，另核稳定身份、来源记录、子相机、朝向、包围盒、索引顶点及历史。每次文档代只加一，原重做分支清除，撤销重做逐值恢复。 |
| `roundtrip`、`columns` | 原 Signed7 去程和 Mirror90、Plane90、Root90、Mirror60 返程误拒。现 16 组各有两次独立提交，32 步均到达目标，基列和顶点最大差为零。三组列值诊断同结果。与上一行存在重叠，分别计数。 |
| `pairs`、`nested`、`retained` | 16 组含斜轴、反射及有无方向灯，8 组共用旋转和非均匀缩放的父链，2 组保留自身两倍 X 缩放，其中一组还保留局部 Z 偏移。以另建的合法场景为目标。去程、直接拖回、连续两次 Undo 再两次 Redo 均逐值匹配。 |
| `boundary` 与原回归 | 六组迟到变化及对照的日志与 B5 相同。新父链迟到的零轴、目标删除和压平后改变子相机朝向均被拒绝。原文档和重做分支保留，恢复父链后可重做。另跑 1,153 次断言和 18 组专项，19 份输出与 B5 同字节，含 B4 的 60 次、剪切、零轴、真实漂移、来源和手柄求逆边界。 |
| `final/` 中的 20 组 Release 重挂 | 沿用 B5 对应后端与操作，另存名换成 A6。Vulkan 的 Trip90、TripControl 和 OpenGL 的 Plane90，按拖出、拖回、撤销、重做保存四份文件，父级依次为 Mirror、Anchor、Mirror、Anchor。Signed7 与 Signed5 均到达单位局部目标。七组 B4 对照匹配独立场景，四组旧漂移留在 Anchor，四组合法对照提交。核对树、Inspector、拒因和旧改名重做。按稳定 ID 核对文件，用模型坐标和父链独立复算顶点与灯方向。同选择状态的 602 × 556 画布逐像素一致。 |
| 主路线与设备 | 两端新增 `Key Light`、选中并聚焦 `reference-01`，手柄将 X 从 −2.4 m 移至 −2.29852082 m。七处画布与保存文件跨后端相同。Debug 检查 `Key ## Light`、显隐及重挂。23 组正式窗口均退出 0，共 540 张客户区截图。每组保留 `input.json`、`state.jsonl`、截图及 `exit.json`。另存场景在 `final/install/bin/Release/Assets/Scenes/` 和 `final/debug/bin/Debug/Assets/Scenes/`。`device-opengl/` 和 `device-vulkan/` 为同一适配器，均无回退。每端三帧槽就绪，退出及关闭无错。仅作功能核对。 |

**保留子级缩放的对照**　Frame 平移 (12, −4, 1) m，四元数 xyzw 为 (0.6, 0, 0, 0.8)，缩放 (1, 2, −4)。A 在 Frame 下，局部为单位变换。B 和带方向灯及细长面的 Arm 都在 A 下，同为 (2, −3, 0.5) m、绕 Z 旋转 90°。B 为单位缩放，Arm 的 X 缩放为 2。挂到 B 后，Arm 应只剩两倍 X 缩放。直接拖回 A 应复原初值，连续撤销、重做各两次，核对每一步的父级、记录和世界结果。

**先行试验**　`check/p1` 至 `p6` 记录了单位旋转未还原、有符号缩放相邻值、嵌套父链等中间失败与修正。早期 `p2` 的独立端点校验在第 89 行失败，原用例留在 `p2/pairs.cpp`。后续纯缩放对照消除无关位移。`check/probe/retained.log` 又发现，若只允许完全单位的子级，保留两倍 X 缩放时返程仍误拒。现沿无旋转的子级合成变换。先行 `product.json`、`package/`、`check/` 以及混合链接的 `final/preview/` 仅供追溯，均未计入候选结果。

**限制**　每轴只检查有限个值，未穷举浮点局部解。DGeoR 的面小于一个像素，DFlatR 仅显示只读测试图，几何以 CPU 世界值和文件为据。限本机 RTX 4080 Laptop GPU、1280 × 720、96 DPI。未重跑其它硬件、144 DPI、全部受控输入时序或大网格性能。CR-002 至 CR-005 保留 [B5](#b5-result) 的结论。代码正确性和注释可读性均待 B 复核。

<a id="b5"></a>
### B5 · A5 独立复核

**版本与边界**　2026-12-27，当前唯一活动 change 对应 I01-D02-T02，T01 已归档。首次编辑前在仓库根运行 `python -X utf8 -B build/I01-D02-T02/A5/check/verify.py` 通过。基准、暂存 0、未暂存 26、未跟踪 9 与交接一致。核过 35 份现场输入，含 3 份新增 Editor 源码和 6 份 change 工件。对照 [B4](#b4-comments) 和基准，24 份产品及构建输入中仅 Scene.cpp、SceneState.hpp、SceneTransform.cpp 变化。另核对架构、迭代入口、计划、tasks 及本单。

待审产品取 [A5](#a5) 的 `refined.json` 和 `check/`。核对静态 CRT 两配置安装与库、1,138 项证据、B4 输入和既有回执。排除 `product.json`、`recheck/` 及先行的 7 组窗口。下文 B5 行号对应 `build/I01-D02-T02/A5/handoff/`，证据以 `build/I01-D02-T02/B5/` 为根。

| 检查 | 本轮实测 |
|---|---|
| CPU 与旧触发 | MSVC x64 Release。重跑 1,153 次断言和 `runs.json` 的 18 组专项检查，19 份日志与 A5 同字节。含 B4 的 60 次原例、11 次有符号缩放及位移、精确端点与重放、迟到父链、逆基和手柄、42 组尺度及 10 组多面输入。 |
| [CR-001](#cr-001) 新对照 | `transfer.cpp` 和 `roundtrip.cpp` 在 A4 和 A5 上分别链接对应版本的 26 份 Release 库。先独立建两份合法场景，核对真实世界变换、位姿、绕序、包围盒及模型顶点或子相机，再走层级命令和历史。`transfer` 的 30 次包含两个方向和不同子节点，A4、A5 均误拒 2 次。`roundtrip` 的 16 组只在去程成功时尝试返程。A4 有 9 组误拒。A5 修复其中 4 组，剩 1 组去程、4 组返程误拒。两份检查有重叠，不合并计数。另用 `columns.cpp` 读取实际轴值。 |
| 迟到变化及诊断 | `boundaryA5.log` 六组。计划后祖先变零轴、目标父级删除、几何压平但后代相机朝向改变均拒绝，文档代 4 → 4，旧改名可重做。重做前祖先变零轴停在 6 → 6，恢复后重做成功。另核对目标换代、撤销回原零轴父级、无关改名及 KeepLocal。含内嵌零的长 ID 缩短显示后仍可读到实体前缀、字段及原因。 |
| [CR-002](#cr-002) | `rotate`、`scale` 在批次 322、367 释放并切换工具，旧列表均未绘制或授权。下一批未捕获，349、396 的新手势可单次重放。`groupId` 批次 333 先撤销再按背景，只推进文档代 15 → 16，重做可用。`groupVKId` 正式程序重做后另存 X = 1.063122749 m，五处画布及 Inspector 变换区与观察程序一致。票据 324、368、334 各退休一次。 |
| [CR-003](#cr-003)、[CR-004](#cr-004) | 正式 OpenGL `realW` 保持焦点，客户区高度 720 → 0 → 720。持续 W 两次飞行画布与保存文件一致，撤销直接恢复 `camera`。`held` 及 `compact` 在 278、375 外部隐藏，288、386 的旧释放均提示冲突，文档代保持 2。330、414 的撤销恢复原值。换选及新操作对照通过。 |
| [CR-005](#cr-005) | 正式 Vulkan `long` 和 OpenGL `nullid` 复查 2,050 字节与内嵌零的 ID。拒因显示区域与 B4 逐像素相同。按原 ID 核对另存的父链、局部值和来源。 |

**实窗与限制**　核对 `runtime.json` 中 494 份安装及夹具输入，另用 `scenes.json` 固定 5 对源场景和目标。正式 Release 24 组、受控观察 5 组，均退出 0。核对 631 张客户区截图的记录和摘要，对照关键画面、文件、交换及拾取回执。观察程序在 B5 用 A5 源码副本、8 份运行时对象和 26 份库构建，仅用于手柄时序和外部显隐冲突。限本机 RTX 4080 Laptop GPU、OpenGL / Vulkan、1280 × 720、96 DPI。原 15 组重挂调换后端复跑。按稳定 ID 及 v1 省略的默认值核对文件，用实际父链和模型坐标独立复算顶点。亚像素 `DGeoR` 和只读测试图 `DFlatR` 的几何以 CPU 及文件为准。复用 A5 双端主路线、Debug 和设备短采样，以及 B4 未受影响的其余时序。未穷举浮点输入，未验证其它 DPI 或硬件。未测大网格耗时，不推断自然触发频率。

**复查入口**　在工作包目录运行 `python -X utf8 -B B5/evidence.py` 核实本轮观察，包含已确认的误拒。清单 `B5/evidence.json` 共 1,022 项，SHA-256 为 `93d74f0319e6b2ad64b211d94f66a5e4340d3f3dd0eb559dcb8e60c89b38245f`。用 `python -X utf8 -B B5/audit.py` 对照交还现场，`python -X utf8 -B A5/check/verify.py --receipts` 核实 A5 原件。各窗口目录留有 `input.json`、`state.jsonl`、截图、日志及 `exit.json`。场景在 `runtime/bin/Release/Assets/Scenes/`。整改复跑另用副本、输出目录和保存名。

<a id="a5"></a>
### A5 · CR-001 整改候选与复查入口

2026-12-27 · [I01-D02-T02](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t02) 的前置 [T01](../2026-12-26-align-viewport-preview-and-selection/tasks.md#archive-result) 已在基准内。按[重挂增量](specs/editor-domain-edits/spec.md) 85–97、[静态场景](../../../specs/static-scene/spec.md)及任务 3.1、3.2 复验 [B4 退回](#b4-result)。会移动场景的重挂应拒绝，能精确保留世界结果的重挂应提交。未改主规格、提案、文件格式或验收范围。

**首次编辑前**从仓库根运行 `python -X utf8 -B build/I01-D02-T02/A5/check/verify.py`。默认只读核对现场和证据，不启动窗口。补注后可加 `--receipts` 复查原件，再比对实际新差异。以下路径以 `build/I01-D02-T02/A5/` 为根。B 复跑请用独立目录和保存名。OpenSpec 严格校验、活动 change、任务计数、链接及差异检查见 `validation.json`。

- **接手**　B4 的 `audit.py`、`evidence.py` 及 A4 的 `verify.py --receipts` 通过。核对 B4 的 476 份运行输入与 814 项证据。`incoming.json` 与 `../B4/inputs.json` 同字节。`before/` 用独立副本重跑 B4 三份检查，原 60 次中 15 次误拒，三份日志与 B4 相同。
- **待审版本**　以 `index.json`、`handoff.json` 和 `handoff/` 锁定 35 份实际输入，`refined.json` 固定本轮 24 份产品及构建输入。暂存 0、未暂存 26、未跟踪 9。相对 HEAD 见 `handoff.diff`。未跟踪的 `Editor/Commands/HierarchyEdit.cpp`、`Editor/Commands/HierarchyEdit.hpp`、`Editor/Panels/Hierarchy.cpp` 及六份 change 工件全部纳入。相对 B4 的全部差异见 `from-B4.diff`，其中原先干净的两份源码从基准取原文存入 `base/`。
- **实际差异**　只改 [Scene.cpp](../../../../Engine/Scene/Scene.cpp)、[SceneState.hpp](../../../../Engine/Scene/SceneState.hpp)、[SceneTransform.cpp](../../../../Engine/Scene/SceneTransform.cpp) 三份产品文件，另更新 [Scene 架构](../../../../Docs/Architecture/Scene.md#scene)、迭代入口、计划、tasks 及本单。[事务](../../../../Engine/Scene/SceneTransactions.cpp)含 B4 补注，逐字节未变。保留原 B 注释、证据和勾选。
- **构建与身份**　VS 2022、MSVC 19.44.35228 x64，SDK 10.0.26100.0。独立静态 CRT 工程 `package/`，见 `config.log`、`refine-scene.log`、`release-refined.log`、`debug-refined.log`。每套 27 份库、438 个安装文件，含 381 个 Shader 包和 13 个 PNG。另核含夹具的 Release 60 份、Debug 30 份资产。计入结果的 17 个独立程序均核对实际源码和同一组 26 份 Release 链接库。
- **本轮候选实跑在 `check/`**　Release、Debug 主程序 SHA-256 分别为 `65a49a613eff952f58efe0eef53e54528149b94c54ab7b1bf23b5f0e8e276087`、`f66e996647e1975ae8012465b9a96263825561a82fdd73b7bb6d3b4a6fa09820`。`products.json`、`results.json`、`evidence.json` 摘要依次为 `d96dec84dcb665214c2e825bdfd28d1db1db0acb9ba5b5143a18368d34db6260`、`dd5f777d0d6163f2a9650f3da816ba4378bc3b29b6e5bcba668ce5aca9fd3c3d`、`79239eb4264fb98b3e164cf5a2a807fb70f5bc6888d17680f67dc9bf339d40aa`。共登记 1,138 项证据，含下述先行试验。

<a id="a5-evidence"></a>
### A5 · 可表示的换父与必须拒绝的换父

**独立判断**　B4 反例成立。原求解器对本应不变的局部分量也从世界矩阵重新求逆，`DSlenderR` 的 Y 从 −2 m 变成 −1.9999999999999998 m。这个误差足以越过细面的位移上限。独立搭建的目标场景仅改父 ID 和局部 Z，能够逐值保留几何和朝向。

1. [局部求解](../../../../Engine/Scene/SceneTransform.cpp)先验证父级可逆。当新旧父轴对应共线时，按有符号比例换算平移，缩放另用旋转后的局部轴求比例。单轴原点差直接按该轴换算。若正向传播仍有位置差，反解一次差值修正局部平移。只有重算的世界矩阵、绕序和刚体位姿逐值相等才采用此解。否则继续通用逆解及 TRS 分解。
2. [提交与重放](../../../../Engine/Scene/Scene.cpp)保留 `KeepWorld` 和原有整棵子树检查，不放宽容差。子树本来就有零轴时，新父级随后变得不可逆也可能不改变世界值。为此，正向应用计划及重做复查实际新父级。撤销允许恢复原来就有零轴的父级。新父不可逆时沿用实体 ID 与字段的有界诊断，[历史](../../../../Editor/Commands/EditHistory.cpp)保留原分支。

**CPU 与历史**　复跑日志见 `check/current/`。模型、输入脚本与独立对照的来源见 `check/candidate.py`、`check/cpu5.py`、`check/results5.py`。

| 检查 | 本轮结果 |
|---|---|
| B4 原 `equal`、`offset`、`slender` | 各 40、18、2 次，含重复对照。原误拒 5、9、1 次，现 60 次均提交，文档代各加 1，旧分支由该次换父替代。`endpoints` 用同一批目标另查局部记录、稳定身份、来源、矩阵、位姿、方向、包围盒、索引顶点和 Undo / Redo，逐值相同。 |
| `rescale`、`shift` | 8 次有符号缩放或反射，3 次单轴及双轴位移，均匹配精确目标。前一版虽通过 B4 用例，沿旋转后的两轴同时平移仍有 2 例误拒。补上一次残差修正后再重建双配置。先行输入 `first.json`、`product.json`，库和程序 `two-axis-before/` 及 `recheck/` 试跑原件均保留。请勿将 `product.json` 或 `recheck/` 当作待审版本。此前 7 组窗口未计入本轮结果。 |
| `late`、`endpoints`、`inverse` | 计划后才将新父或祖先的一轴缩放改为零。两例在 A4 都会推进文档代（4 → 5）并清除旧 Redo，现均保持 4，能重做旧改名。重做前祖先才变零轴也拒绝，恢复祖先后可再重做。恢复原零轴父级通过。父级基列归一化后，若逆矩阵含非有限值，重挂与手柄均拒绝，有限对照均通过。 |
| 相邻回归 | 原 1,153 次断言与 `world`、`basis`、`geometry`、`precision`、`edges`、`domains`、`scales`、`faces`、`symmetric`、`symmetricStrict` 共 11 份日志与 B4 同字节。覆盖剪切、环、零轴、后代、长 ID、镜像和非均匀缩放、真实漂移、迟到父级及 KeepLocal。 |

**实窗**　按 `check/plans.json` 在正式安装包执行 18 组（OpenGL、Vulkan 各 9 组，Release 17 组、Debug 1 组），核对各自的输入、进程日志、`state.jsonl`、`exit.json`、407 张客户区截图及另存文件。对照区域和稳定 ID 检查见 `check/windows5.py`。

- **精确目标**　`DSlenderR`、`DThinR`、`DGeoR`、`DFlatR` 在 B4 均停在 Anchor。此次四组及 `DNormalR`、`DThinI`、`DSlenderI` 三组对照均挂到 Mirror。Arm 的局部平移为 (1, −2, −2) m。层级和 Inspector 在 Undo 恢复原值、Redo 恢复目标值。四组原误拒在成功换父后不再重做旧改名。按稳定 ID 对照 `*Witness`，局部记录、活动相机、灯、模型版本和来源相同。以文件父链和模型坐标逐顶点复算，差值为 0。
- **保留原判据**　`mirror`、`surface`、`RedoFineTilt`、`RedoFineShift` 仍拒绝，Edit 可查原字段和原因。后两组 Ctrl+Y 仍能恢复旧名 `B4Earlier`，再撤销、重做并保存重开仍在 Anchor。`exact`、`control`、`FineExact`、`FineRepresented` 均成功。以上共 15 组重挂，选中时对照放下、Undo、Redo，无选择时对照原图、可用的独立目标和重开，602 × 556 画布差异均为 0 像素。
- **常规操作**　`mainGL`、`mainVK` 创建并命名 `Key Light`，拾取、聚焦 `reference-01`，用 W 手柄将 X 从 −2.4 m 移到约 −2.29852 m。撤销恢复聚焦画面，重做恢复拖后画面。两端七处画布及另存文件均相同。`debugGUI` 另查 `Key ## Light`、显隐和重挂。

**限制**　`DGeoR` 的细面投影小于一个像素，`DFlatR` 显示只读测试图。这两组的几何结论来自 CPU 世界值和文件顶点，窗口用于核对操作与状态。候选求解没有穷举所有浮点 TRS。非共线或精确重建失败时仍受原有保守判据约束。仅本机 RTX 4080 Laptop GPU、1280 × 720、96 DPI。两端各 3 个短采样，LUID 87164，未回退，三个帧槽均有结果，正常退出。 未重跑其他硬件、144 DPI、全套受控输入时序或大网格性能。CR-002 至 CR-005 的既有结论保留，代码正确性和注释可读性待 B 复核。

<a id="b4"></a>
### B4 · A4 独立复核

**同版核验**　2026-12-27，当前唯一活动 change 与 I01-D02-T02 一致，前置 T01 已在基准内。首次编辑前从仓库根运行 `python -X utf8 -B build/I01-D02-T02/A4/recheck/verify.py` 通过。核对 [A4](#a4) 的基准、33 份现场输入、静态 CRT 两配置安装与库、夹具和 738 项原始证据。暂存 0、未暂存 24、未跟踪 9，含 3 份新增源码及 6 份 change 工件。相对 [B3](#b3-comments)，22 份产品及构建输入中仅 [SceneTransactions.cpp](../../../../Engine/Scene/SceneTransactions.cpp) 变化。另核对 Scene 架构、迭代入口、计划、任务与本单的差异。

下列行号按 `build/I01-D02-T02/A4/handoff/` 补注前原文。B4 证据以 `build/I01-D02-T02/B4/` 为根。

| 本轮检查 | 实际结果 |
|---|---|
| CPU 与文件 | MSVC x64 Release。重跑 1,153 次断言、`world`、`basis`、`geometry`、`precision`、`edges`、`domains`、`scales`、`faces`、`symmetric`、`symmetricStrict`。11 份日志与 A4 同字节。含 42 组尺度、10 组多面、隐藏与空槽、迟到父级、零轴、长 ID、相机与旧 Redo。 |
| [CR-001](#cr-001) 独立反证 | 分别用 A3、A4 的 26 份 Release 链接库编译相同的 `equal.cpp`、`offset.cpp`、`slender.cpp`。每例另建已换父级的合法场景作为精确对照，再走层级命令与历史。共 60 次，含重复对照。A3 全部接受，A4 在三份检查的 40、18、2 次中分别误拒 5、9、1 次。按 `*A4.log` 的 `case` 定位。A3 仅用来定位回归，接受记录不能证明没有误差。 |
| [CR-002](#cr-002) | `rotate`、`scale` 交换 325、368 时旧列表均未绘制或授权。下一批按下没有变换，352、396 的新手势可单次撤销重做。`groupId` 批次 334 先撤销再按背景，只推进文档代 15 → 16，保留重做。票据 327、370、335 各退休一次。`groupVKId` 正式程序重做另存 X = 1.063122749 m，五处画布及 Inspector 与观察程序相同。 |
| [CR-003](#cr-003)、[CR-004](#cr-004) | 正式 OpenGL `realW` 保持焦点，客户区高度 720 → 0 → 720，持续 W 两次飞行画布及另存文件相同，一次撤销恢复 `camera`。`held` 和 `compact` 在 281、373 外部隐藏，291、385 旧释放均提示显隐冲突，文档代保持 2。335、412 撤销恢复原值，普通新操作及换选对照通过。 |
| [CR-005](#cr-005) | 正式 Vulkan `long` 和 OpenGL `nullid` 调换后端，Edit 仍能读到字段和拒因，提示区域与 B3 同像素。按完整 ID 核对另存实体、父链及来源一致。 |

**实窗与限制**　核对 `runtime.json` 的 476 份安装及测试输入。另用 `trials.json`、`needle.json` 登记新增场景和模型。本机 RTX 4080 Laptop GPU，OpenGL / Vulkan，1280 × 720、96 DPI。正式 Release 19 组，受控观察程序 5 组，均退出 0，共核对 496 张客户区截图的记录与摘要，按相同选择状态比较关键画面。观察程序沿用 A3 的记录方式，在 B4 用 A4 源码副本、8 份运行时对象及 26 份库重新编译，仅用于手柄时序和外部显隐编辑。复核 A4 正式双端主路线、Debug、设备回执及 [B3](#b3) 未受影响的剩余输入时序。未重跑全套历史、其它设备或 DPI，不推断触发频率和大网格性能。

**复查**　在工作包目录运行 `python -X utf8 -B B4/evidence.py` 核实观察结果，含已复现的误拒。清单 `B4/evidence.json` 共 814 项，SHA-256 为 `1df783869999ccb04d786232677c7e2bfb3e14bfe85b04ef7379dfc73492f5d6`。运行 `python -X utf8 -B B4/audit.py` 比对交还现场，`python -X utf8 -B A4/recheck/verify.py --receipts` 查 A4 原件。各组留存 `input.json`、`state.jsonl`、客户区 PNG、进程日志及 `exit.json`。场景在 `runtime/bin/Release/Assets/Scenes/`。复跑用独立副本和新保存名。

<a id="a4"></a>
### A4 · CR-001 整改候选与复查入口

2026-12-27 · [I01-D02-T02](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t02) 的前置 [T01](../2026-12-26-align-viewport-preview-and-selection/tasks.md#archive-result) 已在基准内。按[重挂要求](specs/editor-domain-edits/spec.md)和[静态场景](../../../specs/static-scene/spec.md)复验 [B3 退回项](#cr-001)。只收紧 `KeepWorld` 的提交前检查。未改 `KeepLocal`、历史格式、主规格、提案或验收范围。

**首次编辑前**在仓库根运行 `python -X utf8 -B build/I01-D02-T02/A4/recheck/verify.py`。默认只读核对现场、程序和证据，不启动窗口。补注后可加 `--receipts` 复查原件，再单独比对新差异。以下路径以 `build/I01-D02-T02/A4/` 为根。复跑请另用副本、目录和保存名。

- **接手**　B3 的 `audit.py`、`evidence.py` 和 A3 的 `verify.py --receipts` 通过。核对 B3 的 465 份运行输入和 493 份证据。`incoming.json` 与 B3 的 `inputs.json` 同字节。`before/` 用核过的原程序、模型复跑 `precision` 和 `domains`，两份日志与 B3 相同。B3 在五份源码中新增的 24 行注释按原顺序保留。
- **候选**　`index.json` 索引 `handoff.json` 和 `handoff/` 的 33 份输入。暂存 0、未暂存 24、未跟踪 9。相对 HEAD 的已跟踪差异见 `handoff.diff`。未跟踪的 `HierarchyEdit.cpp/.hpp`、`Hierarchy.cpp` 和六份 change 工件均已纳入。相对 B3 的完整差异见 `from-B3.diff`。22 份产品输入中仅 [SceneTransactions.cpp](../../../../Engine/Scene/SceneTransactions.cpp) 变化，另更新 [Scene 架构](../../../../Docs/Architecture/Scene.md#scene)、迭代入口、计划、tasks 和本单。
- **构建**　VS 2022、MSVC 19.44.35228 x64，SDK 10.0.26100.0，独立静态 CRT 工程 `package/`。见 `config.log`、`release.log`、`debug.log`。每配置核对 27 份库和 438 个安装文件，含 381 个 Shader 包、13 个 PNG。另核含夹具的 Release 42 份、Debug 30 份资产。Release、Debug 主程序 SHA-256 分别为 `cb0f409d25657abdcbe14c35002aec3d3507acbda168038c62c5519178d9e45e`、`c3f9c7a111d8dfb125a64a7188fae6c2a6f11d97cb1308574d60b6b56de6cc2e`。九个计入结果的独立程序均核对 26 份 Release 链接库和各自源码。
- **清单**　`recheck/` 下的 `products.json`、`results.json`、`evidence.json` 摘要依次为 `2a5bd2c89fd44726cdb78a17da793b39d67f46ed7a2f9d94d9341ae0c349a326`、`1614abbaae900da2e57469a6719901d255b63f2ba94b55e9806475def2efa3e5`、`9ee314223d1a8c889ddfbeef0f97cbeb7d5e25314fea4f515a943190f37672e2`，证据共 738 项。检查程序、夹具和实跑结果均留在工作包，正式构建没有新增依赖。

<a id="a4-evidence"></a>
### A4 · 尺度判据与实际结果

**判断和取舍**　B3 两例成立。世界位移各分量满足原 1e−8 m 上限时，在宽 29.80 nm 的表面上仍可能横移约 22% 或 25%。保留原上限、基列、绕序及刚体朝向检查，位置另限于自身尺度的 1e−8，一米处与原上限相接，不设绝对下限。

- [事务预检](../../../../Engine/Scene/SceneTransactions.cpp) 827–918、1045–1052 逐个检查重挂根和后代。每列取变换两端分量绝对值的最大值，再用非零列中的最小值限制原点位移。相机还看取景及裁剪范围，点光和聚光还看有限作用距离。远处父级、长轴都不能放宽限值。
- 同文件 920–1003 先按局部盒核对米制上限。对有残差的图元，再按[导入后的有效三角形](../../../../Engine/Asset/GltfGeometry.cpp)逐面求位移上界 `|Δt| + |ΔA|r`。其中 `A` 是线性部分，`t` 是平移，`r` 取该面三顶点的各轴最大绝对坐标。用线性部分变换边向量，按最长边对应的高定标。每个面的位移上界须同时满足变换两端的限制。无法确定非零高度时只接受零位移上界。世界矩阵完全相同时跳过逐面检查。判定在私有候选完成，失败不发布父链、世界值或版本，[历史](../../../../Editor/Commands/EditHistory.cpp)不覆盖旧分支。

**CPU 与文件**　以下检查均为本轮实跑，日志在 `recheck/current/`。重编 B3 原 `precision.cpp`，两反例均保留原父链和局部值，文档代 3 → 3，保留 Redo。精确对照 3 → 4。原 1,153 次断言及 `world`、`basis`、`geometry`、`edges`、`symmetric`、`symmetricStrict`、`domains` 八份日志与前轮一致，覆盖后代相机、长轴、世界盒不变、空槽、隐藏网格、迟到的父级变化及长 ID 拒因。

- `scales.cpp` 共 42 例。按 2⁻⁶⁰、2⁻²⁰、2⁻⁴、1、2⁴、2²⁰ 调整两反例和两精确对照，另测同图元大小面、细长面、纯大面、空组、长轴、正交与透视相机、点光及聚光。20 次拒绝均核对场景快照、版本、渲染增量、世界矩阵、实际索引顶点和取景，再执行旧改名的 Redo 和 Undo。22 次成功均执行 Undo 和 Redo。纯大面对照允许 7.45 nm 的微小误差，加入小面或细长面后同一平移被拒绝。
- `faces.cpp` 另测 10 例。相同图元中的近处小面和远处大面各有约 2.91e−22 m 和 5.15e−9 m 的位移时仍能通过。初次 `islands` 检查把 Z 轴归零误判为三角形退化，原失败日志保留，未计入通过。复算 XY 投影仍有面积。再归零 Y 并核对一条边确已折叠，零残差成功，非零残差拒绝。

**实窗**　按 `recheck/plans.json` 用正式安装程序执行 21 组（Release 20 组、Debug 1 组），核对每组的 `input.json`、`state.jsonl`、客户区 PNG、另存文件、`err.log` 和 `exit.json`。原例、缩至 1/16 和放大到 16 倍共 12 组。缩小组互换后端。按稳定 ID 核对父级、局部值、模型来源、镜头和投影。用保存前后的父链和模型顶点独立重算世界位置。按[读取](../../../../Editor/Session/SceneDocumentRead.cpp)与[写入](../../../../Editor/Session/SceneDocumentWrite.cpp)实现，对齐省略的默认值 `none` 和 `forward`。

| 原尺寸用例 | 实际拖放和文件重开 | 无选择时重开画布差异，B3 → A4 |
|---|---|---|
| OpenGL · `FineTilt` | Edit 显示 Panel 的网格位置无法保留，Arm 留在 Anchor 下 | 8,878 → 0 像素 |
| Vulkan · `FineShift` | Edit 显示 Arm 的世界变换无法保留，仍在 Anchor 下 | 9,919 → 0 像素 |
| `FineExact`、`FineRepresented` | 分别完成精确镜像与平移，Arm 挂到 Mirror | 两组均为 0 → 0 像素 |

`RedoFineTilt` 和 `RedoFineShift` 先改名 `OldRedo` 再撤销。拖放被拒后，Ctrl+Y 恢复旧名称，再撤销、重做并另存重开。两份文件均保留原 ID 和父链。加上 B1 子相机与 B2 远坐标的正反例，共 18 组重挂实窗，OpenGL、Vulkan 各 9 组。10 组保留 Anchor，8 组挂到 Mirror。602 × 556 画布按选中时的 `Sarm` 对 `Sdropped`、`Sundo`、`Sredo`，无选择时的 `Sstart` 对 `Sreopen`，差异均为 0 像素。

`mainGL`、`mainVK` 实跑参考场景，新增并命名 `Key Light`，选中并聚焦 `reference-01`，用 W 手柄将 X 从 −2.4 m 移至约 −2.29852 m。撤销与重做两帧相差 147,877 像素，分别与聚焦、移动后画布相同。两端七处画布和另存文件均相同。`debugGUI` 复验特殊名称、显隐及重挂。共核对 433 张客户区截图。

**限制**　仅本机 RTX 4080 Laptop GPU、1280 × 720 客户区、96 DPI。双后端各 3 个短采样只核设备、帧槽、输出与退出。`recheck/device-opengl` 和 `recheck/device-vulkan` 均命中 LUID 87164，未回退，三个帧槽均有结果，正常退出。未重跑 144 DPI、其他硬件和 A3 全套受控输入时序。变换残差非零时，重挂与重放最坏需要遍历相关三角形。位移取绝对值上界，可能保守拒绝依赖分量相消的候选。未测大网格耗时，无性能结论。

<a id="b3"></a>
### B3 · A3 独立复核

**候选核对**　当前唯一活动 change 与 I01-D02-T02 计划及交接相符，T01 已归档。首次编辑前从仓库根运行 `python -X utf8 -B build/I01-D02-T02/A3/recheck/verify.py` 通过。暂存 0、未暂存 24、未跟踪 9，含三个新增 Editor 文件及六份 change 工件。33 份实际输入与 A3 一致。相对 B2 核实 5 份产品和 5 份文档变化，另 17 份产品与构建输入未变。核对 A3 静态 CRT 安装、库、夹具、原程序与观察程序、880 项证据及 B2 原件，排除动态 CRT 开发树和 [A3](#a3-evidence) 已排除的误选行尝试。

以下 B3 行号对应 `build/I01-D02-T02/A3/handoff/` 补注前原文，证据以 `build/I01-D02-T02/B3/` 为根。

| 检查 | 实测及限制 |
|---|---|
| CPU 与消费者 | MSVC x64 Release，静态 CRT。重跑 A3 的 1,153 次断言及 `world`、`basis`、`geometry`、`edges`、`symmetricStrict`，六份日志与 A3 同字节。另用核过的 26 份链接库编译 `domains.cpp`、`precision.cpp`。经实际 glTF 导入、层级命令、场景预检和历史重放，补测多图元、隐藏网格、外部实例来源、父级在计划后变化及四种尺度输入。首次自建夹具缺少共享顶点步长，导入器已拒绝。修正夹具后才纳入结果。 |
| 实窗 | `runtime.json` 核对 465 份安装及测试输入。11 组正式程序、8 组观察程序均取 [A3](#a3) 同摘要副本，OpenGL / Vulkan，1280 × 720、96 DPI，独立配置目录。19 组均退出 0，留存 280 份客户区图像。各组查 `input.json`、`state.jsonl`、PNG、`err.log`、`exit.json`。手柄时序用定向输入和交换后暂缓轮询分批，5 次实际拾取复制逐票各退休一次。 |
| 已通过项回归 | [CR-003](#cr-003) 正式 Vulkan `realW` 保持前台，客户区高度 720 → 0 → 720，持续 W 的两次飞行画布相同，`B3FlightPre` 与 `B3FlightPost` 文件同字节，撤销直接恢复场景相机。[CR-004](#cr-004) OpenGL `changes` 在 298 同批切换两次，308 拒绝旧释放并停在文档代 3。329 只改 Coat，339 可隐藏 A，`B3TwoFields` 保留两项。 |
| 复用边界 | 沿用 B2 的剩余按键、文本和显隐冲突对照。复核 A3 的相机和单位缩放画面、反序换工具、旧图、World 轴、六轴、删除及文件往返、迟到命中、Debug、双端主路线和 RTX 4080 Laptop GPU 短采样。未重跑全部旧组合、144 DPI 或其他设备，不推断性能或自然触发频率。 |

**复查入口**　在工作包目录运行 `python -X utf8 -B B3/evidence.py` 核验本轮原始观察，包括已复现的失败。`B3/evidence.json` 含 493 项，SHA-256 为 `07e76dbb1e25de58c66ad5f2d055e337a3a1a3f45cff4fd445cab0ca4992c8f6`。`python -X utf8 -B B3/audit.py` 核对交还现场。`python -X utf8 -B A3/recheck/verify.py --receipts` 复查 A3 原件。另存文件与输入场景位于 `runtime/bin/Release/Assets/Scenes/`。整改复走用新副本、输出目录和文件名，按下列预期判定。

<a id="a3"></a>
### A3 · 整改候选与复查入口

2026-12-26 · [I01-D02-T02](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t02)，前置 [T01](../2026-12-26-align-viewport-preview-and-selection/tasks.md#archive-result) 在基准内。复验 B2 所列三项，保留原编号、证据和结论。已确认范围、主规格、提案、增量和文件格式均未改变。

**首次编辑前**从仓库根运行 `python -X utf8 -B build/I01-D02-T02/A3/recheck/verify.py`。默认只读，不启动窗口。补注后可加 `--receipts` 单独核验存档回执，另行比对实际差异。复走用新的可写副本、目录和保存名。以下相对路径以 `build/I01-D02-T02/A3/` 为根。

- **接手**　先通过 B2 的 `audit.py`、`evidence.py` 和 A2 的 `verify.py --receipts`。核对 B2 的 455 份安装与夹具输入、515 份证据。接手副本见 `incoming/`，`incoming.json` 与上一轮的 `build/I01-D02-T02/B2/inputs.json` 同字节。另存 `before/` 重跑 B2 的 world、geometry，结果与原日志相同。B2 对 A2 补写的 30 行注释都在原文件内按原顺序保留。
- **现场**　`index.json`、`handoff.json` 与 `handoff/` 固定 33 份工作区输入及原文。暂存 0、未暂存 24、未跟踪 9。相对 HEAD 的已跟踪差异见 `handoff.diff`，相对 B2 的完整差异见 `from-B2.diff`。未跟踪仍为 [A1 清单](#a1)的三个 Editor 文件和六个 change 工件，均纳入摘要。`product.json` 固定 22 份产品及构建输入。
- **差异**　相对 B2 只改 [SceneTransactions.cpp](../../../../Engine/Scene/SceneTransactions.cpp)、[Scene.cpp](../../../../Engine/Scene/Scene.cpp)、[ViewportGizmo.hpp](../../../../Editor/Viewport/ViewportGizmo.hpp)、[ViewportGizmo.cpp](../../../../Editor/Viewport/ViewportGizmo.cpp) 和 [EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp) 五份产品文件。另改 [Scene 架构](../../../../Docs/Architecture/Scene.md#viewport-input)、迭代入口、计划、tasks 和本单。其余 17 份产品输入保持 B2 原文。
- **构建**　Win32 x64，VS 2022、MSVC 19.44.35228，SDK 10.0.26100.0。开发树 `tree/` 的两配置构建成功，初次安装因动态 CRT 被拒，见 `developer-install.log`。按[安装说明](../../../../Docs/Build.md#runtime-install)另建静态 CRT 的 `package/`，核对两配置实际工程、27 份库和各自的 438 份安装文件（381 个 Shader 包、13 个 PNG），每套另核含夹具的 30 份资产。构建记录见 `package-config.log`、`package-release.log`、`package-debug.log`。A3 窗口和独立程序均使用静态版本。
- **程序与证据**　以下实跑位于 `recheck/`。Release、Debug 主程序 SHA-256 分别为 `2850e144363de3c9abca89dfd098563425eb31b1075a0b43088a50412bd7c1c1` 和 `3caecf36e0d322531ec67b3b36a1c0f66fe403e02ceb6374a295c92871c1db49`。观察程序 `5da3ddb6e53818c740ffd695b8ec2e3fca6811a671d8c564a3216dc363ed9f49` 只在工作包内替换四个翻译单元，入口为 `probe3.py` 和 `current/objects/probe/inputs.json`。`products.json`、`results.json` 和 `evidence.json` 摘要依次为 `a8fdcccc8e01a8867adab8479572efc35c53d617c11612fde23324a7ddae8a82`、`311e32d81ff76882fdcb974638ee3116bf54355169c98c9b8797ba447890971c` 和 `10e29030fb6598824040a5f24afd0bf949775850ad581ef9dcae9bba48353482`。

<a id="a3-evidence"></a>
### A3 · 三项回归与限制

各组核对 `input.json`、`state.jsonl`、客户区 PNG、`err.log`、`exit.json` 与相邻运行日志。按序比较交换时的 READY、按下时的 PRESS3、K/M、DRAW、S 和实际保存文件。以下批次号仅对应本次运行。

**CR-001 · 图元范围和历史**

- [资产边界](../../../../Engine/Asset/ModelAsset.hpp)提供每个非空图元的局部盒。对每个世界坐标分量，先取原点差的绝对值，再逐轴加上基列分量差的绝对值与该轴最大局部绝对坐标的乘积。总和不超过 1e−8 m 才可提交。该判据不依赖不同列的误差相消。每个后代都要满足，反向重放也走同一预检。极端坐标或依赖相消的输入可能保守拒绝，未改局部求解器及 KeepLocal。
- `current/geometry.log` 用 B2 原源码和 glTF。4e−13 rad、Z 缩放 8192 / 1 的两次重挂都拒绝，文档代仍为 3，原 Redo 可用。6e−13 rad 仍由基列检查拒绝，零角通过。新增 `current/symmetricBefore.log` 与 `current/symmetric.log` 对照，正负 Z 坐标使局部盒关于原点对称。B2 在世界 X 边界相同的情况下仍接受了约 0.88 m 的顶点偏移。A3 据 Panel 的实际几何范围拒绝。另用 `current/world.log`、`current/basis.log` 复核 A2 的相机、长轴及精确对照。
- 正式 OpenGL `surface` 显示 `Panel.parent` 拒因。三角形 11,391 个覆盖像素的水平中心保持约 583.5 px，Arm 仍在 Anchor 下。Vulkan `unit` 同样保留原值，`control` 的零角重挂成功，Arm 在 Mirror 下，局部 X 缩放为 −1。分别对照放下、撤销、重做、另存重开，三组原画布均为 0 像素差，来源与相机记录保持。旧 `mirror` 相机例和 `exact` 对照通过。

**CR-002 · 实际交换与新按下**

- `groupId` 在 355 批交付 X = 1.06312275 m 的移动手柄。坐标 (574,409) 周围 9 × 9 像素为背景。356 先 Ctrl+Z 再按下，X 已回到 0。文档代只从 15 到 16，内容代和相机代仍为 1，保留 Redo。正常背景拾取票据 357 清空选择。按稳定 ID 重选后重做恢复原移动，回到起点的新图在 564 批可拖动。正式 Vulkan `groupVKId` 直接 Ctrl+Y，另存 X 为 1.06312275 m。两端五个步骤的画布和 Inspector 变换值区域逐像素一致。
- 用 B2 核过的程序在 `build/I01-D02-T02/A3/explore/axisBefore/` 补测只有轴向变化的反例。空组转 45.272° 后切至 Local 移动，撤销前的轴线不在按下点，原 422 批仍误写 X = 0.54485041 m。A3 `axisId` 的起始画布相同。460 批上屏，461 批撤销后枢轴没动但本地轴已变，不捕获，重做恢复角度，669 批的新手势有效。`worldTurn` 的世界轴与枢轴都没变，436 批同样的按下可以移动。`samples` 含网格后代，351 批撤销使内容换代，旧图无捕获，413 批新图可操作。
- `twoMoves` 的 329–365 跨帧拖动在释放后重画。365 交付的目标与 366 按下一致，继续移动到 X = 1.60797369 m，两次手势可分别撤销重做。`rotate`、`scale` 在 361 / 378 释放后切换，旧列表均未绘制，下一批未编辑，388 / 407 才可按新工具操作。`reverse` 先按 E 再释放，保持 Move。`staleTool` 暂缓新图时无捕获，421 恢复。`axes` 在有旋转父级时核对世界与本地移动、旋转和缩放共六个字段变化，Esc 及失焦均恢复。
- 首次 `group`、`groupVK`、`axis` 脚本在背景拾取后按旧坐标重选到了 Film。保留原记录，排除这三组。上述完整复验用 `entity-1` 定位并检查真正的目标、文件和后续手势。

**CR-005 · 可见拒因**

- 共享的 Scene 错误入口为身份前缀分配 48 个显示字节，超长附缩短标记，对反斜杠和可打印 ASCII 范围外的字节使用 `\xHH`。只影响诊断文本，不限制文档 ID。`current/edges.log` 中 7 组检查覆盖 ID 边界、换行、百分号、非 ASCII、零字节和字面转义。核对正文无截断，拒绝保留世界值、版本、来源及历史，还能实际重做旧分支。
- 正式 `short`、`long`、`nullid` 的 `Sreason.png` 显示无法保持世界变换。2,050 字节 ID 的正文从被截断的 2,048 字节缩至 135 字节，内嵌零显示为 `A\x00rm`。同一长 ID 的 `zero` 明确指出新父链存在零缩放。Edit 直接可见。`longGuide/Sbottom.png` 记录 Guide 保留完整身份时下滚可查。另存的四个文件均可按原始 ID 找回 Arm 及其来源关联。

**相邻回归及证据边界**

- `current/data/out.log` 的 1,153 次 CPU 断言通过。`compound` 第 1180、1246、1287 批分别从层级、菜单和键盘删除同一来源实例，包含重挂在外的源节点与子相机。撤销恢复取景，组合的 23 项与删除后的 10 项分别重开再存字节相同。`late` 票据 317、385 的迟到命中和背景失效，447、517 仍可选中 Coat、Base。`icons` 顺序选中 Base、Coat、A。13 组观察窗口共 12 次复制，逐票各退休一次。
- 正式程序 14 组，含 Debug 的 `debugGUI` 和 Release 的 `mainGL`、`mainVK`。双端 ForwardReference 新建 Key Light、拾取首球、聚焦、拖动、撤销与重做，七处 602 × 556 画布逐像素相同，另存文件相同。纳入 A3 自检的 27 组均退出 0，保留 451 张客户区截图。另查 `device-opengl`、`device-vulkan` 的 `run.json` 和 `stdout.log`，同一 RTX 4080 Laptop GPU、LUID 87164，三槽样本就绪，均正常关闭。
- 复用已核对的原模型、场景副本、操作序列和截图定位参考。CR-003、004 沿用 B2 已通过的结论，这次未改 W/E 暂停归属或 Visible 激活逻辑。本轮实窗为 1280 × 720、96 DPI。定向消息控制同批次序，观察程序可延后下次轮询、图像更新和读回消费。未重跑全部旧组合、144 DPI 或其它设备，不推断自然触发频率和性能。

本 change 严格校验及全量 58/58 通过，12 份文档的 476 条本地链接和 232 处锚点引用可达。暂存与未暂存差异、九个未跟踪文本检查通过。唯一活动 change 进度 20/24，余 7.2、7.3、8.1、8.2。见 `build/I01-D02-T02/A3/validation.json`。

<a id="b2"></a>
### B2 · 独立复验与交还

**核对版本**　前置 T01 已归档，当前唯一活动 change 与 T02 计划、提案、设计和增量一致。补注前从仓库根运行 `python -X utf8 -B build/I01-D02-T02/A2/recheck/verify.py` 通过。相对上列基准，暂存 0、未暂存 24、未跟踪 9。33 份实际输入、22 份产品与构建输入、相对 B1 的 14 份产品差异及 5 份文档差异与 [A2](#a2) 一致。核过原件、构建与安装清单、观察程序、夹具、654 项证据和旧轮记录。下文 B2 行号按 `A2/handoff/` 补注前原件，证据相对 `build/I01-D02-T02/B2/`。

| 范围 | 本次实际检查 |
|---|---|
| 领域与文件 | Windows x64，MSVC Release，静态 CRT。重跑 A2 的 `cpu.exe`，1,153 次断言通过。用同一组 26 份链接库重编 B1 原 `world.cpp` 和 B2 的 `geometry.cpp`。前者复走 6 组原输入，后者经 AssetManager 加载真实 glTF，再经层级命令、场景和编辑历史核对 6 组重挂。库、指令和记录见 `objects/`、`data/run.json`、`world.log`、`geometry.log`。 |
| 正式程序 | `runtime.json` 核对可写副本的 455 份输入，含观察程序。正式 Release 与 [A2](#a2) 同字节。OpenGL 运行 `mirror`、`surface`、`short`、`long`，Vulkan 运行 `exact`、`control`、`nullid`、`groupVK`、`realW`。对照 602 × 556 画布、Inspector、失败提示、历史与 v1 文件。 |
| 受控实窗 | 同摘要 A2 观察程序。OpenGL 运行 `rotate`、`group`、`samples`、`textKeys`、`held`、`changes`，Vulkan 运行 `scale`、`toolKeys`、`compact`、`late`、`icons`。按主窗口实际交换、按键与指针顺序、捕获、文档和内容版本、拾取回写及退休核对。9 次真实复制都按原票据各退休一次。 |
| 边界 | 20 组实窗均退出 0，独立配置目录，1280 × 720、96 DPI，含实际零高度暂停。保留 324 份客户区截图。定向消息用于收紧事件顺序，观察程序另控制交换后轮询、外部编辑和读回时机。首次空组脚本导入失败，尚未启动程序，已纠正并复走。复用 A2 的 Debug、反序与旧图、失焦、六轴、删除与往返、双端主路线和 RTX 4080 Laptop GPU 短采样。未独立重跑全部历史组合、144 DPI、其他设备或性能测试。 |

**复查入口**　在工作包目录运行 `python -X utf8 -B B2/evidence.py` 核验已存回执及反例，`evidence.json` 的 SHA-256 为 `6684ad475e8a84436a3463d5c3601036b1adf977d3d161560479dc27783aa7ad`。`python -X utf8 -B B2/audit.py` 核对交还现场、补注和勾选。A2 原记录可用 `python -X utf8 -B A2/recheck/verify.py --receipts` 复查。各窗口查 `input.json`、`state.jsonl`、PNG、`err.log`、`exit.json`，场景在 `runtime/bin/Release/Assets/Scenes/`。复走用新副本、目录与文件名，按各 CR 预期判定。`evidence.py` 校验的是本轮观察值，包含失败现象。

<a id="a2"></a>
### A2 · 整改候选与复查入口

2026-12-26 · 四项反例均成立。以 [T02 设计](design.md)、两份增量和实际消费者为据修正。前置 [T01](../2026-12-26-align-viewport-preview-and-selection/tasks.md#archive-result) 仍在基准内。范围、文件格式、主规格和原提案均未改动。以下路径以 `build/I01-D02-T02/A2/` 为根。

**建议 B 在首次编辑前从仓库根运行** `python -X utf8 -B build/I01-D02-T02/A2/recheck/verify.py`。默认只读，核对现场、产物、旧记录、实际回执、截图与保存结果，不启动窗口。B 修改现场后可加 `--receipts` 只查所存记录，须另核新增差异。复走使用新的可写副本、目录和文件名。

- **接手**　先核对 [A1](#a1) 的 `I01-D02-T02-A1`（产品输入 `2e5dff0760503cfa91c16afd414e53c8276a371b632c27b9f97a0ecdf9c565e5`）、[B1](#b1) 补注后的 28 份输入及 162 份回执。`incoming.json`、`incoming/` 和 `incoming.diff` 固定 B1 原件。`before-world.log` 是重跑 B1 程序的结果，与原反例逐字节相同。
- **现场**　`index.json` 索引 `handoff.json`、`handoff/`、`handoff-status.txt`、`handoff.diff` 和 `from-B1.diff`。前一份差异相对 HEAD，后一份相对 B1 并包含未跟踪输入的变化。暂存 0，未暂存 24，未跟踪 9。后者仍为 [A1 清单](#a1)的三个 Editor 新文件和六份 change 工件，均按实际字节计入 33 份交接输入。
- **相对 B1**　原有 17 项产品与构建输入中，改动 HierarchyEdit 头与实现、Hierarchy.cpp、ScenePanels.hpp、Workspace.hpp、ActionRouter 头与实现、EditorSession.cpp 和 [Runtime.md](../../../../Runtime/Runtime.md#edit)。新增差异为 [Scene.hpp](../../../../Engine/Scene/Scene.hpp)、[Scene.cpp](../../../../Engine/Scene/Scene.cpp)、[SceneTransactions.cpp](../../../../Engine/Scene/SceneTransactions.cpp)、[ViewportGizmo.hpp](../../../../Editor/Viewport/ViewportGizmo.hpp) 与 [ViewportGizmo.cpp](../../../../Editor/Viewport/ViewportGizmo.cpp)。另改 [Scene 架构](../../../../Docs/Architecture/Scene.md#edits)、迭代入口、计划、本单与 tasks。其余输入沿用 B1。逐行核过 B 在 16 个文件新增的 51 行注释，原文及顺序均保留。
- **构建**　`product.json` 固定 22 项产品输入。独立 `tree/`，Win32 x64、VS 2022、MSVC 19.44.35228、SDK 10.0.26100.0、静态 CRT。重编 Scene，再构建 Physara 和安装两配置。查 `a2-scene-*.log`、`a2-release.log` 和 `a2-debug.log`。每配置核对 27 份库、438 份安装文件（381 个 Shader 包、13 个 PNG）和含夹具的 20 份资产。Release 程序 SHA-256 为 `adcc6920b3fe5e6a49384eeab08d7fcb61c64b17c6cd82841a31b53ec209370a`，Debug 为 `89f9d5b5b4b222566072e5818c161c29419d8361a53fe2da145a4fa0c5dafe2a`。
- **证据版本**　下文实跑均取 `recheck/` 内的同名目录。该目录下 `products.json`、`results.json`、`evidence.json` 的 SHA-256 依次为 `14507c290e2817c8384ea413515d7b7e872d351f0c11ffa39151fef31ef0c78e`、`f5e2b9e36bc85ee3bb79dc739ea89482a39f796038c2c1ea2d6ea5a3a696cf45`、`91100a3d1be94f72b5eca591b541806c0dcdd2a7555083857dd8b0b15bde7cbf`。A2 根下早期 `round1.json`、`exploratory-link/`、`current/basis.log`、`roundTrip/err.log` 保留定位过程。初版仅按相对误差验基列，且只比释放末值，漏掉了下述长轴与显隐改回原值两例。已修正并用最终候选重新运行。

<a id="a2-world"></a>
#### CR-001 · 传播后再判断能否重挂

- `current/world.log` 中，0 rad 的两组镜像通过。0.000006 rad 在局部求解时拒绝。0.000004 rad 的 ±1000、±100000 和新父缩放 500，以及父平移 1e17 m 的反例均在发布前拒绝。另以 4e−14 rad 和距父级 1e13 m 的子相机区分根与后代，只有后代超限时明确指向 entity-4。六次拒绝都保留原文档、相机和 Redo。另查重放及 KeepLocal 对照。
- 按世界位置各分量和一米局部位移的世界偏差取 1e−8 m 上限。三个基列还分别受该列最大分量的 1e−12 约束，绕序一致。相机、方向灯和聚光灯另按四元数同号或整体反号核对朝向，分量容差 1e−12。`current/basis.log` 对照长轴横向分量 −0.4 → +0.4 的放大误差和精确零角。极端尺度下舍入超限会保守拒绝，保留原父链。
- 正式 Release OpenGL `mirror` 用 B1 原场景，`Sreason.png` 可见 Arm 的拒因。`Sarm` 对放下、Undo、Redo、另存重开逐次比较，602 × 556 画布差异均为 0。文件保留 Anchor → Arm → camera 及取景引用。Vulkan `exact` 的零角对照实际挂到 Mirror，局部 X 缩放变为 −1，重放及重开画布也一致。

<a id="a2-input"></a>
#### CR-002 / CR-003 · 交换、捕获和按键

- **换工具**　观察程序只在释放帧实际交换后暂停下一次轮询。按 `err.log` 的 M/K、DRAW、SWAP 和 S 对照。`rotate` 的 OpenGL 363 和 `scale` 的 Vulkan 375 均先释放再换工具，旧列表未画、未授权。紧接的 364、376 在旧箭头位置仅拾取 Base，文档代与内容代仍为 1，Inspector 九个值不变。新工具呈现后 390、404 的独立手势才可修改，旋转 Z 为 −47.265°，两组均可一步撤销、重做。`reverse` 先按 E 再释放，353 仍为 Move，354 可移动。`staleTool` 暂缓新图时没有捕获，恢复后 408 才启动。
- **持续按住**　正式 Vulkan `realW` 保持焦点，Win32 客户区 1280 × 720 → 1280 × 0 → 1280 × 720。BeforeHeight 和 AfterHeight 逐字节相同，导航 Z 保持 3.152592593 m，一次撤销直接恢复场景相机。`toolKeys` 的 W 跨 403–415、E 在 617 同批暂停恢复，重按 500、705 才分别前进和上升。`textKeys` 交换两种暂停次序，W/E 首次位移在重按 497、735。另查 Repeat、失焦、光标归还及撤销。`check.cpp` 还区分未占用和同批释放重按。
- **交 B 复核说明**　[ActionRouter.hpp](../../../../Editor/Session/ActionRouter.hpp) 和 [实现](../../../../Editor/Session/ActionRouter.cpp) 保留 B1 的“清除本地记录”“重置本地占用”原句。整改后清理只针对已结束的按住，见新增注解与宿主末值检查。请 B 复查这两处措辞，并通读本轮新纳入差异的五份文件。

<a id="a2-visible"></a>
#### CR-004 · 显隐意图与在途点击

- 普通 `held` 与窄栏 `compact` 分别在 303 / 381 公开隐藏、313 / 393 松开、357 / 419 撤销。文档代均为 2 → 2 → 3，显隐为关 → 关 → 开。旧释放未再次改动拾取映射，`Sreleased.png` 与日志可查冲突。`roundTrip` 跨批和 `changes` 同批两次切换改回原值，旧释放仍被拒绝。其它实体改值不阻塞当前操作。
- `otherFields` 保存了隐藏的 A、名称 Renamed 和位置 (−2.55, 0.8, 2) m。`cancelVis` 覆盖同对象重选、换选 Coat、失焦、零高度和删除撤销后的 0.1 → 0.19。旧释放未写入，新点击及撤销正常。`late` 的真实复制票据 330、404 对应过期命中与背景，均保留 A。改名后 466 仍选中 Coat，隐藏后 535 选中后方 Base。各票均只退休一次。

#### 联合回归及限制

- `current/data/out.log` 通过 1,153 次 CPU 断言，含独立镜像与刚体方向、历史、来源删除和文件操作。22 组可见窗口均退出 0。正式程序 6 组，含上述 3 组、`debugGUI` 及 `mainGL`、`mainVK`。其余 16 组用临时观察程序，合计 7 次复制逐票匹配退休。每组查 `input.json`、`state.jsonl`、PNG、`err.log`、`exit.json` 与相邻运行日志。
- `axes` 世界及本地轴六次手势只改预期分量，Esc、失焦均恢复。`compound` 的 1192、1256、1297 分别由层级、Edit 菜单及按键删除实例，三次撤销均恢复取景相机。23 项删去含移出源节点与子相机的 13 项，保留其余 10 项。组合与删除文件各自重开再存字节相同。Debug 另存保留 `Key ## Light` 及父级 A。
- 正式双端从 ForwardReference 添加 Key Light、选中 reference-01、聚焦、移动、撤销重做并另存，局部 X 从 −2.4 到约 −2.2985 m。七个对应画布逐像素相同，另存文件相同。独立短采样见 `device-opengl` 和 `device-vulkan` 的 `stdout.log`。同一 RTX 4080 Laptop GPU，LUID 87164，12 个可见图元、3 盏灯及叠加均交付，三槽就绪并正常关闭。
- 工作包根下的 `A2/validation.json` 记录本 change 严格校验与全量 58/58 通过、12 份文档的 424 条本地链接和 206 处锚点引用可达。暂存与未暂存差异检查、9 个未跟踪文本检查通过。活动 change 仅此一项，20/24，余 7.2、7.3、8.1、8.2。
- 本机常规窗口 1280 × 720、96 DPI。按摘要复用 A1 场景与操作路线、B1 反例。未重跑 A1 全部组合、144 DPI 或其它设备。`probe2.py` 仅在工作包副本中替换 Frame、PickReadbacks、EditorSession、ViewportGizmo，38 项输入见 `current/objects/probe/inputs.json`，程序摘要 `527b6d900742441fcc1adfba2e0c152585d8ab9da47aa3bc6b01bda8b09c9bbc`。定向消息、延后轮询和读回消费、外部编辑仅用于复现时序。未模拟设备丢失，不推断自然发生频率或性能。

<a id="a1"></a>
### A1 · 候选与消费者

前置 [I01-D02-T01](../2026-12-26-align-viewport-preview-and-selection/tasks.md#archive-result) 已归档并在基准内。本次只写产品、运行说明、相关架构、迭代状态、本 change 的 tasks 和本问题单。保留已有提案与两份增量，未同步主规格。

以下相对路径以 `build/I01-D02-T02/` 为根。交接前从仓库根运行 `python -X utf8 -B build/I01-D02-T02/verify.py` 可只读核对 A1。它逐一核对当时的工作区、产品、回执和固定输入，不启动窗口。B 开始补注或更新问题单后，整份工作区自然会与 A1 不同。请按 `handoff.json` 逐项分辨新增差异，保留 A1 原件。

- **起点**　`initial/git.txt`、`initial/tracked.diff` 和 `initial/` 中的八个文件是接手时的提案现场。已存在两份未暂存迭代记录和六个未跟踪 change 文件。无暂存改动。问题单当时与模板逐字节一致。
- **交审现场**　`handoff-status.txt`、`handoff.diff`、`handoff.json` 和 `handoff/` 分别保留 Git 状态、相对 HEAD 的已跟踪差异、文件清单与逐文件 SHA-256、工作树原文副本。暂存 0，未暂存 19，未跟踪 9。后两类均纳入核对。清单入口为 `index.json`。
- **未暂存产品与说明**　`Editor/CMakeLists.txt`，`Editor/Commands/EditHistory.{hpp,cpp}`，`Editor/Panels/` 下的 `ScenePanels.{hpp,cpp}`、`Workspace.{hpp,cpp}`、`WorkspaceLayout.cpp`、`ViewportGuide.cpp`，`Editor/Session/` 下的 `ActionRouter.{hpp,cpp}`、`EditorSession.{hpp,cpp}`，以及 [Runtime.md](../../../../Runtime/Runtime.md#edit)。另有 [Scene 架构](../../../../Docs/Architecture/Scene.md#edits)、[构建说明](../../../../Docs/Build.md#runtime-install)、[迭代入口](../../../../Docs/Iteration.md#current-stage)、[I01 计划](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t02)和本问题单。
- **未跟踪输入**　[HierarchyEdit.hpp](../../../../Editor/Commands/HierarchyEdit.hpp)、[HierarchyEdit.cpp](../../../../Editor/Commands/HierarchyEdit.cpp)、[Hierarchy.cpp](../../../../Editor/Panels/Hierarchy.cpp)，以及本 change 的 `.openspec.yaml`、`proposal.md`、`design.md`、`tasks.md`、`specs/editor-domain-edits/spec.md`、`specs/editor-session-input/spec.md`。普通 git diff 看不到这九项。
- **构建身份**　`product.json` 与 `product/` 固定构建前版本。ID 对基准、分支及 17 项产品和构建输入的路径与实际字节摘要计算，包含随包 Readme 的源文件。算法见 `stage.py`。完整现场另外覆盖 Docs 和 OpenSpec。产品清单 `products.json` 的 SHA-256 为 `74cad1f93ab95fae683bca7f81425cd779d24e898f241393a1d39b1a78b77f7d`。回执索引 `evidence.json` 的 SHA-256 为 `64a9dc4c85d4b5e7723b2f89b7b67e35e61d875f6483c5dedc05346c067708ca`。

| 入口 | B 可直接追到的消费者与反例 |
|---|---|
| [层级](../../../../Editor/Panels/Hierarchy.cpp) → [命令](../../../../Editor/Commands/HierarchyEdit.cpp) → [会话](../../../../Editor/Session/EditorSession.cpp) | 过滤、重选、换代、失焦和外部改值时，复核名称、可见性及放下目标。核对 [Inspector 与相机来源](../../../../Editor/Panels/ScenePanels.cpp) 及 [物理编辑](../../../../Editor/Commands/PhysicalEdits.cpp) 的实际末值。 |
| [历史](../../../../Editor/Commands/EditHistory.cpp) → [Scene](../../../../Engine/Scene/Scene.cpp) → [事务](../../../../Engine/Scene/SceneTransactions.cpp)与[变换](../../../../Engine/Scene/SceneTransform.cpp) | 对照镜像下独立刚体朝向与几何矩阵。实例外的源节点、其相机和覆盖要与另一实例区分，核对主 View 回退、撤销的新句柄及场景[写入](../../../../Editor/Session/SceneDocumentWrite.cpp)和[重开](../../../../Editor/Session/SceneDocumentRead.cpp)。 |
| [工作区](../../../../Editor/Panels/Workspace.cpp)与[输入归属](../../../../Editor/Session/ActionRouter.cpp) | 按键批次、实际绘制与捕获顺序对照[手柄](../../../../Editor/Viewport/ViewportGizmo.cpp)及[导航](../../../../Editor/Viewport/ViewportNavigation.cpp)。核对同一按住跨相对光标边界时 W/E 的唯一用途。 |
| 显隐提交与重放 → [场景提取](../../../../Engine/Renderer/Prepare/SceneFrame.cpp)和[图标](../../../../Editor/Viewport/ViewportOverlay.cpp) | 从当前选择、封存面板、[窗口提交](../../../../Runtime/Frame.cpp)追到[单像素读回](../../../../Runtime/PickReadbacks.cpp)。纯相机显隐后内容代和镜头代可完全相同，需分别核对结果失效和提交票据退休。 |

<a id="a1-evidence"></a>
### A1 · 实跑、复用与限制

- **构建**　Windows x64，VS 2022，MSVC 19.44.35228，SDK 10.0.26100.0。工作包内独立 `tree` 使用静态 CRT，Release / Debug 均构建 Physara 并安装至全新 `install` / `debug`。见 `config.log`、`a1-release.log`、`a1-debug.log`、两份 `*-installed.json` 与 `*-assets.json`。各安装包 438 文件，含 381 个程序包、13 个 PNG。Release exe SHA-256 为 `f65a9c9e17dc314b3d8f4dc996bbc5763d646d8073847c27cf529e6f43b22da5`，Debug 为 `87bc92f6f8b02da0fbf4e0a32feddb43b24e1029c04f126a498e22de53a03f81`。正式构建不引用本工作包脚本。
- **CPU 与文件**　`check.cpp`、`current/objects/cpu/{cl,inputs}.json`、`current/data/{out.log,run.json}` 保留 1,116 次断言及独立 v1 副本。覆盖字段合并、过期意图、重放、镜像与旋转方向、来源删除、冻结与保存。安装源模型及参考场景哈希不变。比较原始 JSON 时灯色按 Scene 的 float 精度核对，默认 AA 的 `none` 允许按既有写法省略。重开再保存按字节比较。
- **实窗**　`results.json` 汇总 21 组、417 张客户区截图。每组按 `<目录>/input.json`、`state.jsonl`、PNG、`err.log`、`exit.json` 与相邻 `<目录>.log` 复核。正式安装包为 `mainGL`、`mainVK`、`lights`、`deep` 和 `debugGUI`。同一份 Release 的 `device-opengl`、`device-vulkan` 下另有独立短采样 `run.json` 和 `stdout.log`。RTX 4080 Laptop GPU，LUID 87164，1280 × 720，显示及渲染 602 × 556，正交有效区 [0, 52, 602, 451]。两端均交付 12 个可见图元、3 盏灯及叠加。三槽样本就绪，正常关闭。无耗时或画质优劣结论。
- **受控观察**　`probe2.py` 只在工作包副本中替换 Frame、PickReadbacks、EditorSession 三个翻译单元，另链 `current/probe/bin/Release/DiagnosticProbe.exe`。检查 `current/objects/probe/{cl,inputs}.json` 和各目录原始 `err.log`。`S` 为每批会话结果，`K/M` 为有序键鼠，`F` 为窗口回执，`COPY/DONE/RETIRE` 对应复制、采用判断和退休。`traceGL`、`traceVK` 对照正式程序。`keys`、`nav`、`navheld`、`ownership`、`axes`、`skew` 核对同批与跨批输入。`names`、`drag`、`stale`、`mesh`、`staleClicks`、`diag`、`compound`、`fileJobs` 核对层级、实际输出和往返。20 次复制逐票据匹配退休。完整时序与结果见[自检记录](tasks.md#a1)。
- **复查方法**　`driver.py` 用 Win32 键鼠及定向窗口消息操作前台测试窗口，按组隔离 LOCALAPPDATA。场景从各前缀 `bin/<配置>/Assets/Scenes/` 读取。可据 `input.json` 在另一个可写副本、新目录名中复走，保留原始输出。代表性入口为 `mainGL/Sselect.png`、`mainVK/Sredo.png`、`deep/Sgo.png`、`staleClicks/err.log`、`compound/Sloaded.png` 和 `current/probe/bin/Release/Assets/Scenes/Compound.scene.json`。核验脚本中的批次号和坐标仅对应本候选记录。
- **复用与边界**　`fixtures2.py` 核对前置 Gallery 等输入的 SHA-256 并派生夹具。回执均来自本次运行。测试对文件完成时机、程序等待、保留旧图、公开编辑和已就绪读回暂缓消费做了控制，未模拟真实设备丢失。界面验证使用本机 96 / 144 DPI 的代表布局，未穷举设备、键盘布局、输入法或极端分辨率。未改英文工作区约定，不外推到 T03–T05。
- **非候选记录**　早期沙箱内 MSBuild 工作节点未正常推进，改在宿主完成构建。早期 `combinations2` 复现隐藏相机后手柄仍拦截，已修正并在候选 `staleClicks` 验证。首次 `searchTree` 因前台检查中断，进程退出 0 仍不计完成，完整路线见 `names`。拖放重做后悬停提示覆盖 125 × 50 区域，移开后 `Ssaved` 与 `Sparent` 画布逐像素一致。

<a id="b1"></a>
### B1 · 独立首审

**核对现场**　前置 T01 已归档。补注前从仓库根运行 `python -X utf8 -B build/I01-D02-T02/verify.py` 通过。分支、基准、暂存 0、未暂存 19、未跟踪 9 与 A1 一致，含 3 个新产品文件和 6 个 change 输入。核对 17 项产品输入、两套安装清单、Release 库及程序、夹具、21 组交互和双端设备回执。下列行号以 A1 原文为准，可从工作包的 `handoff/` 对照。B1 相对路径以 `build/I01-D02-T02/B1/` 为根。

| 范围 | 实际检查与结果 |
|---|---|
| 独立实跑 | Windows x64，MSVC Release，静态 CRT。复跑 A1 的 `cpu.exe`，1,116 项断言通过，`data/run.json` 所列文件与 A1 同字节。另以 `make.py` 将 `world.cpp` 链接到核过摘要的 A1 库，检查重挂前后子相机世界位置、历史分支和重放。 |
| 正式程序 | `runtime/` 只复制核过摘要的安装文件与夹具，使用独立 LOCALAPPDATA。Release `Physara.exe` 与 A1 同字节。OpenGL 的 `mirror` 实测重挂、撤销、重做、另存重开。Vulkan 的 `realW` 以 Win32 按住 W、改变实际客户区高度并比较三份另存文件。两组均退出 0。 |
| 受控实窗 | A1 观察程序的独立副本做了 OpenGL `held`、Vulkan `holdW` 和 `late`。另用 `gizmo.py` 在工作包副本记录实际手柄采样和窗口接受值，`route.py` 在交换后暂缓下一轮轮询以分隔输入。OpenGL `switch5` 的程序摘要为 `df5fdcb97949c623994ed5b795de4f657e277e823fd31e3da59fb4a3754073c0`。各组查 `input.json`、`state.jsonl`、`err.log`、PNG 与 `exit.json`。首次 `switch` 启动时误开状态页，未进入场景，排除。中间组只作定位，以 `switch5` 的实际写入为据。 |
| 拾取寿命 | 从 [Scene 提取](../../../../Engine/Renderer/Prepare/SceneFrame.cpp)、[视图筛选](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp)、[图标](../../../../Editor/Viewport/ViewportOverlay.cpp) 追到 [Advance 后轮询](../../../../Runtime/Main.cpp)、[提交与交换](../../../../Runtime/Frame.cpp)和[退休](../../../../Runtime/PickReadbacks.cpp)。`late/err.log` 暂缓消费真实复制。票据 277 的命中和 345 的背景分别经两次显隐和同批 Undo / Redo 失效，选择仍为 A。改名保留 404 的 Coat 命中，隐藏图标后 472 命中后方 Base。四次均按原票据退休。恢复后中心按下由 Base 的可见手柄取得，无遮挡的图标优先另核 A1 `staleClicks` 票据 540。 |
| 删除与文件 | 核对 [GatherRemoval](../../../../Engine/Scene/Scene.cpp)、[事务链接与世界传播](../../../../Engine/Scene/SceneTransactions.cpp)、相机回退、[写出](../../../../Editor/Session/SceneDocumentWrite.cpp)与[恢复](../../../../Editor/Session/SceneDocumentRead.cpp)。交叉比对 A1 `compound` 的 1131、1196、1238 三个删除批次和各次撤销。按 ID 对比 Compound / Removed，各自重开再保存一致。23 条中删除 13 条，包含挂到 comparison 下的 reference-01 及其子相机。另 10 条记录逐项不变，主 View 只清除相机引用。CPU 复跑另核旧句柄失效、覆盖保留、Open 冻结和保存后的继续编辑。 |
| 复用与限制 | A1 的设备短采样为 RTX 4080 Laptop GPU，LUID 87164。复用匹配的 Debug 构建、双端参考路线、深树与窄栏、特殊名称、灯光、轴向、失焦及文件作业回执。B1 常规窗口实跑为 1280 × 720、96 DPI，未重跑全部 21 组、144 DPI 或独立设备采样。受控操作包含外部编辑、定向窗口消息和延后处理，不推断自然发生频率、性能或其他硬件表现。 |

**复查入口**　在工作包目录运行 `python -X utf8 -B B1/receipts.py` 核对原始反例及回执，`python -X utf8 -B B1/audit.py final` 核对 B1 交还现场。前者断言本轮观察到的结果，整改复验须改用各 CR 的预期。B1 `evidence.json` SHA-256 为 `09b83b196b4fa42807d5a066e0cb49b68c011ff73d9d6f097e537014cb70e27e`。复走请用新的可写副本、输出目录与文件名。

<a id="问题与整改"></a>
## 审查发现与整改

<a id="cr-001"></a>
### CR-001 [P2] 保持世界变换的重挂在精度不足时应安全拒绝

<a id="b11-scope"></a>
#### 当前验收标准 · 2026-12-28 维护者调整

首审相机和早期网格反例已通过。[B11 的极端坐标误写](#b11-shift)可以复现，但此前 B 把找到精确解当作必过条件，导致反复扩充求解器。**取消这项要求，剩余风险按 P2 处理。** A11 仍会保存错位，明确拒绝即可解决。下表取代历轮 CR-001 的扩展验收要求。

| 场景 | 通过条件 |
|---|---|
| 常规编辑必须成功 | 用[参考场景](../../../../Assets/Scenes/ForwardReference.scene.json)或同等米级模型，验证换组、移回根、旋转、可表达的镜像与非均匀缩放。另用普通网格走一次 `Depth` 的 (1, 4, 32) m 三轴往返。每步一条历史，撤销、重做和重开后核对父链、模型来源与覆盖、取景和灯光。 |
| 按结果判定 | 上述用例以[检查器](../../../../Editor/Panels/ScenePanels.cpp)末位显示精度为复验尺度。子树实体原点与代表性几何点的世界位移不超过 0.1 mm，相机视线与上方向、方向灯和聚光灯的方向偏差不超过 0.001°。形状、尺度、绕序和画面不得出现可辨跳变。这两个上限只用于上述用例，不作全局运行阈值。允许等价局部写法和渲染噪声，不按显示位数舍入存档。 |
| 非法或精度不足 | 成环、新父不可逆、不可表达的剪切及朝向冲突仍须拒绝。精度不足时允许直接说明原因并拒绝，父链、局部值、取景、版本及旧重做分支均不变。精度边界取一个样例即可，可复用 `TrimWide`。若接受 `TrimWide`，清除两支公共大平移后仍须保住相对位置，不能静默保存错位。 |

**交 A 简化**　沿[原设计](design.md#parent)优先用新父逆变换求局部 TRS，再按实际父链验证子树。可先用一次量级检查识别精度风险，例如相邻可表示坐标的间距已大于需保留的位移。优先删减[单轴二分、联合递归、重复邻域试算、双索引和余量补偿](../../../../Engine/Scene/SceneTransform.cpp)中只服务于极端用例的部分。允许用保守的几何范围检查替代[逐三角形扫描](../../../../Engine/Scene/SceneTransactions.cpp)。避免新增全场景扫描或逐帧检查。自检时简述删去的查找、分配或遍历，按实际实现同步[架构说明](../../../../Docs/Architecture/Scene.md#scene)。

**停止条件**　[任务 3.1、3.2](tasks.md)及上表通过即可结束本项复验。2⁶⁰ m、纳米级薄面、逐个浮点邻值和数万组排列只作诊断。不要求逐位或逐像素相同，无需重跑全部历史组合或为同类极值追加必过项。沿用[重挂规格](specs/editor-domain-edits/spec.md)的提交与拒绝语义，不改变文件格式、读入范围或其它大世界能力。

参考 [Unity SetParent](https://docs.unity3d.com/6000.0/Documentation/ScriptReference/Transform.SetParent.html) 和 [Unreal KeepWorld](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/EAttachmentRule) 的世界变换语义。[Unreal 大世界坐标](https://dev.epicgames.com/documentation/en-us/unreal-engine/large-world-coordinates-in-unreal-engine-5)在引入双精度的同时保留世界边界检查。数值上限和拒绝策略为本次 Physara 复验选择。

#### 历史发现与整改 · 原首审 P1

- **位置与依据**　[层级命令](../../../../Editor/Commands/HierarchyEdit.cpp) 64–75 → [Scene::Prepare(Reparent)](../../../../Engine/Scene/Scene.cpp) 604–625 → [RelativeLocal / FitRotation](../../../../Engine/Scene/SceneTransform.cpp) 139–158、285–309 → [世界传播](../../../../Engine/Scene/SceneTransactions.cpp) 833–858。[重挂增量](specs/editor-domain-edits/spec.md)及[静态场景](../../../specs/static-scene/spec.md)要求同时保持世界几何和刚体朝向，不能表示时拒绝并保留历史。
- **触发与影响**　两个根 Anchor、Mirror 的缩放分别为 (1000, 1, 1) 和 (−1000, 1, 1)。Anchor 下的 Arm 绕 Z 转 0.000004 rad，局部 Y 为 −100 m。取景相机在 Arm 下，局部位置 (0, 100, 8) m。将 Arm 拖到 Mirror。局部单位列的误差约为 0.000008，能通过 0.00001 的容差，但新父缩放和子节点距离放大了误差。子相机世界 X 从 −0.4 变为 +0.4 m。当前检查未用最终世界结果验证整棵子树。
- **证据**　`camera.py` 由 Gallery 生成 `Bmirror.scene.json`。正式程序 `mirror/Sarm.png` 与 `Sdropped.png` 的 602 × 556 画布有 93,029 个像素不同。撤销与原画面一致，重做和另存重开与偏移画面一致。`world.log` 独立复现，文档代 12 → 13，原 Redo 消失。另有新父 X 缩放 500 时偏移 0.2 m，以及父平移为 1e17 m 时世界 X 从 1 变 0 的反例。
- **修正预期与复验**　提交前用候选实际传播值核对目标和后代的世界矩阵、位置及受约束朝向。无法保持时给出拒因，原父链、局部值、相机、版本及 Redo 不变。复跑上述三例和 `world.cpp` 中 0 rad 可精确重挂、0.000006 rad 应拒绝的对照。用相同机位核对画面、重放和重开，保留正常镜像与非均匀缩放能力。
- [x] A 已整改并自检
- A 修正与证据　**成立。** [重挂](../../../../Engine/Scene/Scene.cpp)及反向重放携带 KeepWorld 约束，[事务](../../../../Engine/Scene/SceneTransactions.cpp)在发布前核对受影响的整棵子树。B1 的三种漂移都被拒绝，父链、相机、版本与 Redo 保持不变。原场景重开画布差异从 93,029 像素降至 0，精确镜像对照仍能提交。见[世界值与文件](#a2-world)。
- [x] B 已复核通过
- B 复核、回归与注释结论　**B2 退回。原相机反例已消除，网格仍会位移。** `world.log` 一组精确通过，五组拒绝均保留相机、文档代及 Redo。正式 `mirror` 拒绝后 Arm 仍在 Anchor 下，`exact` 实际挂到 Mirror。两组放下、撤销、重做、重开与各自原画布差异均为 0。已补候选、传播和重放说明。
- **剩余位置与依据**　[重挂增量](specs/editor-domain-edits/spec.md) 85–87 要求保持子树世界几何。[ComputeWorld](../../../../Engine/Scene/SceneTransform.cpp) 493–537 已计算几何范围。[PreservesWorld / PrepareWorld](../../../../Engine/Scene/SceneTransactions.cpp) 823–872、906–918 核对原点、单位基列、绕序和受约束朝向，未计入网格局部坐标对残差的放大。[绘制对象](../../../../Engine/Renderer/Draw/StaticDraw.cpp) 68–110 会使用改变后的矩阵。
- **B2 反例**　`geometry.py`、`far.py` 生成 `B2Panel.gltf` 与 `FarOffset.scene.json`。Anchor 为单位变换，Mirror 的 X 缩放为 −1。带方向灯的实例根 Arm 绕 Y 转 4e−13 rad，Z 缩放 8192、平移 −2⁴⁰ m。子节点 Panel 的三角形局部 Z 为 2²⁷ m。把 Arm 从 Anchor 拖到 Mirror，Z 基列的 X 分量由 +3.2768e−9 变为 −3.2768e−9，误差小于该列阈值 8.192e−9。`geometry.log` 的世界包围盒最小 X 从 −0.56019535 到 −1.43980465 m，整片左移约 0.87961 m，文档代 3 → 4，旧 Redo 被清除。
- **实窗与复验**　正式 OpenGL `surface/Sarm.png` → `Sdropped.png` 改变 15,558 个像素，三角形中心横移约 66 px。撤销还原，重做与 `B2PanelSaved` 重开均复现偏移，镜头和来源未变。A 需在发布前对实际几何覆盖范围内的位移给出可靠约束。无法保持时拒绝并保留原父链、世界值、版本和 Redo。复跑该例、`geometry.cpp` 的单位 Z 缩放和 6e−13 rad 对照、B1 相机案例及零角 `control`。可精确表示的镜像仍应成功，重放和重开几何不漂移。
- A3 修正与证据　**剩余反例成立。** [事务](../../../../Engine/Scene/SceneTransactions.cpp)在已有世界基列和相机、灯朝向检查后，对每个非空图元核对局部范围内的位移上界。原三角形、单位 Z 缩放及世界包围盒不变的对照都保留旧变换和 Redo。OpenGL 原反例放下与重开的画布差异由 15,558 像素降至 0。Vulkan 精确镜像仍能提交。见 [A3](#a3-evidence)。
- **B3 复核退回，仍为 P1。** 原相机、长轴、后代及大坐标网格例均通过。正式 `surface` 拒绝落点并指出 Panel 的网格位移，`control` 零角镜像提交，两组重放及重开均无画布差异。`domains.log` 中，空槽和近处三角形之后的远处图元仍能引发整笔拒绝。隐藏且不投射阴影时同样保留来源、世界值、版本及旧 Redo。剩余问题是绝对误差很小却足以移动物体自身宽度的显著比例。
- **位置与依据**　[重挂增量](specs/editor-domain-edits/spec.md) 85–87 要求保持子树世界几何，不能保留时拒绝并保留历史。[局部求解](../../../../Engine/Scene/SceneTransform.cpp) 139–158、285–309 → [PreservesWorld、PreservesGeometry 与提交前传播](../../../../Engine/Scene/SceneTransactions.cpp) 823–903、934–951。基列另有相对限制，但原点和图元位移共享固定的每分量 1e−8 m 上限。相对物体尺寸已很大的偏移仍能通过。
- **镜像反例**　`sizes.py` 复用 B2 三角形，局部 Z = 2²⁷ m，Panel 仍是带方向灯的 Arm 的子节点。`FineTilt.scene.json` 中 Arm 以 (2⁻²⁶, 2⁻²⁶, 2⁻¹⁴) 缩放，Z 平移 −8192 m，绕 Y 转 4e−13 rad。由单位 Anchor 拖到 X 缩放 −1 的 Mirror。三角形世界宽约 29.80 nm，中心 X 从 +3.2768 到 −3.2768 nm，相当于横移宽度的 21.99%。正交相机 `xmag = 2⁻²⁴` m。正式 OpenGL `FineTilt` 重开后覆盖像素的水平中心由 567 到 534 px，8,878 像素不同。
- **纯平移反例**　`FineShift` 保持同一画幅，Arm 不旋转、各轴均缩放 2⁻²⁶，平移 (2⁻²⁷, 0, −2) m，Mirror 只沿 X 平移 2²⁷ m。局部 X 舍入为 −2²⁷ m，世界 X 由 2⁻²⁷ m 变为 0，丢掉物体宽度的 25%。正式 Vulkan 重开后水平中心 588.06 → 550.50 px，9,919 像素不同。两组均对比无选择的 `Sstart.png` 与 `Sreopen.png` 的 602 × 556 画布，避免选中手柄干扰。拖放前后各自与 Undo、Redo 画布一致。`B3FineTiltSaved`、`B3FineShiftSaved` 已写入 Mirror，取景和来源不变。`precision.log` 另证两例文档代 3 → 4、旧 Redo 消失。
- **交 A 修正与复验**　使位置及顶点位移的判定能识别相对物体尺寸显著的变化。无法保持时须说明原因，保留父链、局部值、世界几何、版本及实际可重做的旧分支。复跑以上两例及同比例缩放的输入，核对真实顶点与取景、撤销重做及文件重开。`FineExact` 仅将镜像例的转角置零，`FineRepresented` 仅将平移例新父 X 改为 2²³ m。两例均可精确重挂，重开画布差异为 0，应继续通过。
- A4 修正与证据　**B3 两例均成立。** [事务](../../../../Engine/Scene/SceneTransactions.cpp)在米制上限内按实体尺度限制平移，按每个有效三角形在两端的最短高限制顶点位移。`FineTilt` 和 `FineShift` 均保留 Anchor、原世界几何和可重做的旧改名，重开画布差异由 8,878 和 9,919 像素分别降为 0。精确镜像、精确平移仍能挂到 Mirror。见 [A4 对照与限制](#a4-evidence)。
- **B4 复核退回。** 保留 CR-001 原 P1 记录。B1 至 B3 的漂移均已消除。本轮剩余影响为 **P2，存在精确局部解的重挂被拒绝**。未发现这次拒绝改写原场景或清除 Redo。沿原编号处理。
- **原触发复验**　正式 Vulkan `mirror`、`surface` 与 OpenGL `exact`、`control` 分别拒绝原相机及远坐标反例、接受零角镜像。交换 B3 反例的后端后，`RedoFineTilt` 和 `RedoFineShift` 保留 Anchor。Ctrl+Y 恢复改名 `B4Earlier`，再撤销、重做、另存重开仍正确。`FineExact`、`FineRepresented` 挂到 Mirror。八组同选择状态的画布对照均相同，按父链与模型重算的网格顶点未移动。
- **位置与依据**　[层级增量](specs/editor-domain-edits/spec.md) 85–97、[静态场景](../../../specs/static-scene/spec.md) 52–53 和[任务 3.1](tasks.md)要求镜像父级下可同时保持几何与朝向的重挂整体提交。[层级命令](../../../../Editor/Commands/HierarchyEdit.cpp) 64–75 → [Prepare](../../../../Engine/Scene/Scene.cpp) 628–657 → [InvertParent / RelativeLocal](../../../../Engine/Scene/SceneTransform.cpp) 245–309 先逆变换全部分量。[事务](../../../../Engine/Scene/SceneTransactions.cpp) 872–901、920–1003、1045–1052 只检查这一份解。其舍入残差超限便拒绝，[历史](../../../../Editor/Commands/EditHistory.cpp) 365–426 不再提交。
- **精确目标**　`DSlenderR.scene.json` 中 Anchor 与 Mirror 都绕 Z 旋转，四元数 (0, 0, 0.6, 0.8)，缩放 (−1, 1, 1)。Mirror 仅多出世界 Z 平移 2 m。带方向灯的实例 Arm 原在 Anchor 下，局部平移 (1, −2, 0) m。Arm 和源节点 Panel 的局部旋转均为单位四元数，缩放均为 1。将 Arm 拖到 Mirror。父级的 XY 变换完全相同，Z 轴保持单位方向，故只须把 Arm 的局部 Z 改为 −2 m。独立构造的 `DSlenderRWitness` 只改父 ID 和这一分量，原样保留 XY、旋转及缩放。对照两份合法场景，子树的世界矩阵、绕序、位姿、方向、包围盒和六个索引顶点逐值相等，无需借助误差相消或放宽阈值。
- **反例与后果**　`slenderA4.log` 中计划给出的局部平移为 (1, −1.9999999999999998, −2) m，重新传播的原点偏差约 2.22e−16 m。A4 自带 `Slender.gltf` 的第二个三角形局部顶点为 (0, 0, 1)、(2, 0, 1)、(1, 2⁻²⁶, 1)，最短高约 1.49e−8 m，容许位移仅约 1.49e−16 m。正式 Vulkan `DSlenderR/Sreason.png` 提示 Panel 网格位置无法保持。源场景和精确目标均能加载，未选中时 602 × 556 画布相同，实际拖放却留在 Anchor。CPU 文档代 3 → 3，旧改名仍可重做。文件与屏幕记录见 [B4](#b4)。
- **边界**　`DNormalR` 仅保留大面可提交，`DSlenderI` 只去掉两个父级的旋转也可提交。换用只有大面的 `LargeOnly.gltf`，将 Arm 的 Z 缩放设为 1e−9，OpenGL `DThinR` 在原点检查即拒绝 Arm。改为仅 Panel 的 Y 缩放 1e−9，Vulkan `DGeoR` 拒绝 Panel 的世界变换。Panel 的 Y 缩放为零时，`DFlatR` 报网格位置无法保留。`DGeoR` 的细面小于一个像素，`DFlatR` 因退化仅显示只读测试图。两例的几何结论取自 CPU 世界值和实际文件，实窗只核对操作、拒因与历史。
- **交 A 修正与复验**　使可精确保留的换父不因重复逆解引入的残差而失败。继续校验实际候选、可逆性、来源、整棵子树几何和朝向，不自动改用 KeepLocal 或普遍放宽限值。复跑 [B4](#b4) 的三份 CPU 检查及上述实窗。用 `*Witness` 和源场景对照，合法例应改到 Mirror，文档代只推进一次，Undo / Redo 及另存重开保持预期世界值和身份。重跑原漂移、剪切、零轴新父和迟到变更，非法例仍须有明确拒因，保留原层级、版本与可重做分支。
- A5 修正与证据　**B4 误拒成立。** [局部求解](../../../../Engine/Scene/SceneTransform.cpp)优先保留能逐值重建世界结果的分量，原有子树判据不变。[正向重放](../../../../Engine/Scene/Scene.cpp)复查新父级可逆性。B4 的 60 次精确对照全部提交、撤销和重做，原 15 次误拒消除。7 组实窗均与独立目标同父链、同局部值、同顶点。原漂移及迟到的不可逆新父仍被拒绝，旧 Redo 可实际执行。见 [A5](#a5-evidence)。
- **B5 复核退回，剩余 P2。** [B4 原例](#b4)的 15 次误拒已消除。七组实窗均能挂到 Mirror 并匹配独立目标，原相机、远坐标及微小尺度的漂移仍会被拒绝。新增往返检查中，已知可精确保留的旋转和缩放仍会触发网格位置错误。失败未改写场景或清除已有 Redo。A4 也能复现，沿 CR-001 处理。
- **位置与依据**　[层级增量](specs/editor-domain-edits/spec.md) 85–97、[静态场景](../../../specs/static-scene/spec.md) 35–53 和[任务 3.1](tasks.md)要求可同时保留几何和朝向的合法重挂提交一次。[层级命令](../../../../Editor/Commands/HierarchyEdit.cpp) 64–75 → [Prepare](../../../../Engine/Scene/Scene.cpp) 635–663 → [AxisFactor / ExactReparent / RelativeLocal](../../../../Engine/Scene/SceneTransform.cpp) 294–407。保留原旋转的尝试失败后，[Decompose / FitRotation](../../../../Engine/Scene/SceneTransform.cpp) 138–225 按列长恢复缩放。求得的候选超出[逐面位移限制](../../../../Engine/Scene/SceneTransactions.cpp) 923–1007、1053–1059，事务拒绝该次拖放。[撤销](../../../../Engine/Scene/Scene.cpp) 784–829 直接重放原记录，仍校验子树。
- **旋转往返**　`Trip90.scene.json` 复用 B4 的方向灯 Arm、子节点 Panel 和 `Slender.gltf`。除取景相机外，所有局部平移为零。Anchor、Mirror 的缩放同为 (1, 1, −1)。Anchor 无旋转，Mirror 和 Anchor 下的 Arm 均绕 Z 转 90°，四元数 (0, 0, √0.5, √0.5)。Arm 与 Panel 均为单位缩放。先把 Arm 拖到 Mirror，局部变换变为单位变换。再拖回 Anchor。目标就是刚才已接受的原始记录，Z 反射和绕 Z 旋转可以交换。
- **结果**　正式 Vulkan `Trip90/Sreason.png` 显示 Panel 网格位置无法保留。按拖出、拖回、撤销、重做顺序，以 `B5Trip90` 开头的四份另存文件分别记录了 Mirror、Mirror、Anchor、Mirror。`Out`、`Back` 和 `Final` 三份文件逐字节相同。一次 Undo 就能恢复原父级、90° 旋转和单位缩放。OpenGL `Plane90` 去掉两处镜像仍复现。Vulkan `TripControl` 只把两个相同的旋转改为 (0, 0, 0.6, 0.8)，两次拖放都成功，Undo 返回 Mirror。各自核对层级、局部值、来源及六个顶点。
- **舍入位置**　`columnsA5.log` 与 `roundtripA5.log` 的 `Mirror90` 显示，拖回时父轴不再对应共线。分解后 X、Y 缩放由应有的 1 变成 1.0000000000000002，试算顶点最大分量差约 4.44e−16 m，超过细面约 1.49e−16 m 的限制。CPU 返程文档代 4 → 4，随后原历史 Undo 逐值恢复。另有 `Root90` 拖回根级、`Mirror60` 拖回原父级。独立建立两个方向的 `transferA5.log` 也复现 60° 和 90° 的误拒，旧改名可实际重做。
- **共线轴反例**　`Signed7.scene.json` 中两父级均绕 Z 转 60°，四元数 (0, 0, 0.5, √0.75)，缩放分别为 (1, 1, −1) 和 (7, 7, −7)。Arm 无旋转，三轴缩放为 7。其世界矩阵与 Mirror 逐值相同，换父后局部取单位变换即可。旧父 X 轴主分量除以新父对应分量再乘回，相差约 1.11e−16，`AxisFactor` 返回空。通用解的 X、Y 缩放又成了 1.0000000000000002。正式 OpenGL `Signed7` 拒绝，Ctrl+Y 恢复 `B5Earlier`，重开仍在 Anchor。独立目标 `Signed7Witness` 保留世界矩阵、位姿、绕序、包围盒和顶点。改用 5 倍的 `Signed5` 可提交。
- **交 A 修正与复验**　让已有精确解的重挂可以双向提交，避免比例回乘或列长舍入排除有效局部值。保持新父可逆性、来源、几何和刚体约束，不普遍放宽容差或改用 KeepLocal。复跑 [B5](#b5) 的 `transfer`、`roundtrip`、`columns` 及上面五组实窗。正向和返程都应各占一条历史，拖回后 Undo 回到 Mirror，Redo 恢复 Anchor。两种缩放均应到达单位局部目标。按稳定 ID 比较另存、重开、真实顶点与灯方向。继续复验 B4 原例、剪切、真实漂移、不可逆新父、迟到变化和旧分支。
- A6 修正与证据　**B5 误拒成立。** [局部求解](../../../../Engine/Scene/SceneTransform.cpp)沿未旋转的子级合成已有平移和有符号缩放，必要时以世界基列求缩放，精确候选必须按实际传播逐值还原。保留新父可逆性、实际来源和子树判据。`transfer` 30 次、`roundtrip` 16 组双向操作均达独立目标。三组实窗拖回后 Undo 回到 Mirror、Redo 恢复 Anchor，两种缩放均到达单位变换。嵌套父级下保留自身缩放的补例也能往返。漂移及迟到的不可逆新父仍拒绝，历史可恢复。见 [A6 自检](#a6-evidence)，交回 B 复核。

- <a id="b6-turn"></a>**B6 复核退回，剩余 P2。** [B5 的五组触发](#b5)均已通过。父子各自带有旋转时，存在无需剪切、可同时保留相机、灯与几何的精确记录，编辑器仍可能拒绝合法拖放。A5 同样复现。拒绝后原父链、世界值和已有 Redo 保持不变。
- **位置与依据**　[重挂增量](specs/editor-domain-edits/spec.md) 85–97、[静态场景](../../../specs/static-scene/spec.md) 35–53 和[任务 3.1](tasks.md)要求可同时保持几何和朝向时整体提交。[层级命令](../../../../Editor/Commands/HierarchyEdit.cpp) 64–75 → [Prepare](../../../../Engine/Scene/Scene.cpp) 635–663 → [ReuseLocal / RelativeLocal](../../../../Engine/Scene/SceneTransform.cpp) 445–533。返程时新旧父级的同名轴不共线，子级也有旋转，无法沿无旋转分支合成。[FromWorldAxes](../../../../Engine/Scene/SceneTransform.cpp) 398–418 只能在给定旋转下求缩放。相对四元数带有舍入差，[通用分解](../../../../Engine/Scene/SceneTransform.cpp) 139–227 仍受同一朝向约束。[事务](../../../../Engine/Scene/SceneTransactions.cpp) 923–1007、1053–1059 在实际子树上拒绝这份候选，[历史](../../../../Editor/Commands/EditHistory.cpp) 365–426 保留原游标。
- **精确目标**　`B6/runtime/bin/Release/Assets/Scenes/TurnMirror.scene.json` 的 Frame 四元数 xyzw 为 (0, 0, 0.6, 0.8)，缩放 (1, 1, −1)。其下 Anchor 为单位变换，Mirror 的旋转 C = (0.5, 0.5, 0.5, 0.5)。带方向灯的实例 Arm 起初在 Anchor 下，旋转 C × H = (0.5, 0.5, −0.5, −0.5)，H = (1, 0, 0, 0)。Arm 下有指向 `Slender.gltf` 源节点 0 的 Panel 和绑定取景的正交相机 Lens，Lens 局部 Z 为 4 m。除此之外平移均为零，除 Frame 外缩放均为 1。将 Arm 拖到 Mirror，局部只需 H。再拖回 Anchor，目标就是原始记录。C 是循环换轴，H 绕 X 转 180°，两者均可精确表示。
- **实测**　`B6/turnA6.log` 中去程文档代 3 → 4，顶点与世界矩阵无差。返程计划给出 (−0.50000000000000011, −0.5, 0.5, 0.50000000000000011)，与原始四元数整体取负后的值仍有两处分量不同。试算六个顶点的最大分量差为 8.88e−16 m，细面单独为 4.44e−16 m，其位移上界 7.22e−16 m，超过约 1.49e−16 m 的限制。Panel 报网格位置无法保持，文档代 4 → 4。另从独立目标直接拖回的 `TurnDirect` 也失败，文档代 3 → 3，原改名可实际重做，排除依赖去程舍入或历史的解释。
- **同一事务对照**　`turn.cpp` 在另建场景的计划副本中仅换用目标局部四元数，保留 `keepWorld`，通过 `ApplyPlannedScene` 走同一提交路径。5 组双向共 10 次，每次均只提交一次，世界矩阵、绕序、刚体位姿、相机与网格逐值相等，撤销、重做通过。只去掉 Frame 镜像的 `TurnUnit` 仍误拒。仅去掉 Frame 旋转的 `TurnControl` 可精确往返。仅移除细面的 `TurnWide` 可提交，返程仍有微小残差。
- **正式窗口**　Vulkan `TurnMirror` 与 OpenGL `TurnUnit` 中，`Sreason.png` 都显示 `Entity Panel.parent: Reparenting cannot preserve mesh positions`。依次拖出、拖回、撤销、重做，四份另存文件记录的父级依次为 Mirror、Mirror、Anchor、Mirror，`Out`、`Back` 与 `Final` 同字节。Vulkan `TurnDirect` 直接加载局部 H，拖到 Anchor 仍拒绝，Ctrl+Y 可恢复 `B6Earlier`。OpenGL `TurnControl` 只去掉共同祖先的旋转，文件依次记录 Mirror、Anchor、Mirror、Anchor。四组均核对 Lens 绑定、来源和六个模型顶点，未选中时源场景、独立目标与最终重开的 602 × 556 画布逐像素一致。
- **交 A 修正与复验**　使这种已有精确局部旋转的换父可以双向提交，含直接加载目标后首次拖回。保留新父可逆性、完整子树、实际来源及逐面判据，不依赖撤销记录或放宽容差。用 `B6/turn.cpp`、`minimal.cpp`、`inner.cpp` 和 `carry.cpp` 中端点一致的输入检查，按 `B6/routes.json` 复跑上述实窗及原例。两次拖放应各占一条历史，拖回后撤销到 Mirror，重做到 Anchor。直接拖回成功应清除旧 Redo。按稳定 ID、父链、局部值、视线和灯方向、实际顶点核对保存重开。保留原漂移、剪切、迟到的不可逆父级和朝向冲突的拒绝与历史检查。
- A7 修正与证据　**确认 B6 误拒成立。** [场景计划](../../../../Engine/Scene/Scene.cpp)将目标节点交给[局部求解](../../../../Engine/Scene/SceneTransform.cpp)。在共同坐标系换算两条分支的原点与旋转，依实际新父和原世界基列求缩放，沿完整父链逐值验证。新父可逆性、实际来源及原有子树判据未变。`turn`、`minimal`、`inner`、`carry` 的等价端点均双向通过。实窗中，拖回后撤销到 Mirror、重做到 Anchor。直接加载 H 首次拖回也成功，原改名的重做分支清除。相机、方向灯及六个顶点不变，见 [A7](#a7-evidence)。交 B 独立复核。

- <a id="b7-depth"></a>**B7 复核退回，剩余 P2。** [B6 的原例](#b6-turn)均已通过。两支中世界矩阵和刚体朝向逐值相同的节点处在不同深度时，编辑器仍可能误拒精确可行的重挂。相同输入在 A6 也能复现。失败保持原记录、取景、版本和已有 Redo。
- **位置与依据**　[重挂增量](specs/editor-domain-edits/spec.md) 85–97、[静态场景](../../../specs/static-scene/spec.md) 35–53 及[任务 3.1](tasks.md)要求能同时保持几何与朝向时整体提交。[层级命令](../../../../Editor/Commands/HierarchyEdit.cpp) 64–75 → [计划](../../../../Engine/Scene/Scene.cpp) 635–663 → [FromBranches](../../../../Engine/Scene/SceneTransform.cpp) 488–551。两支对齐深度后只在同一深度比较坐标系。不同深度的等价节点错过比较，求解时各自合入相同的祖先变换。反乘所得旋转含舍入差，[世界求解](../../../../Engine/Scene/SceneTransform.cpp) 553–617 也没找到精确记录。[事务](../../../../Engine/Scene/SceneTransactions.cpp) 867–920、946–1007、1053–1059 按实际子树拒绝当前候选，[历史](../../../../Editor/Commands/EditHistory.cpp) 365–426 不推进。
- **可独立复现的相机场景**　`LensLevelIn.scene.json` 包含六个实体。`AGroup` 是单位变换空组。根级 Anchor、Frame 的局部四元数 xyzw 均为 (0, 0, 0.6, 0.8)，缩放 (1, 1, −1)。Frame 下的 Mirror 旋转 C = (0.5, 0.5, 0.5, 0.5)，其下 Arm 旋转 H = (1, 0, 0, 0)。Arm 下的取景相机 Lens 局部 Z 为 64 m，透视纵向视角 1 rad，近裁面 1e−6 m，远裁面为 `null`。其它局部值为单位变换。把 Arm 拖到 Anchor，局部旋转取 C × H = (0.5, 0.5, −0.5, −0.5) 即可精确保持。只把 Anchor 挂到 AGroup 得到 `LensFolderIn`，所有世界值不变，仍应可拖到 Anchor。
- **相机反例**　`cameraA7.log` 中等深时四组均提交。多一层空组后，`Close` 试算的相机位移最大分量约 1.78e−14 m，超过 1e−14 m 的上限，拒因指向 Lens。文档代 3 → 3，原改名仍可重做。只改近裁面为 0.1 m 的 `Normal` 接受相同残差。偏移改为 65,536 m、近裁面 0.001 m 的 Z 和 X 对照也误拒。八份计划只换为独立目标的旋转，保留 `keepWorld` 后均可通过同一事务、撤销及重做。该例没有网格或灯。
- **含网格的对照**　`LevelIn` 与 `FolderIn` 只差 Anchor 的父级。换用 B6 的方向灯、源节点 Panel、`Slender.gltf` 和局部 Z = 4 m 的正交相机。等深时 Frame 与 Anchor 直接比较。多一层后先比较 Mirror 和 Anchor，再比较 Frame 和 AGroup，错过了相同的 Frame 和 Anchor。`depthA7.log` 的 `FolderIn` 计划旋转为 (−0.50000000000000011, −0.5, 0.5, 0.50000000000000011)，整体取负后仍有两处分量不同。细面试算顶点最大分量差约 4.44e−16 m，超过约 1.49e−16 m 的限制。首次拖放与往返第二步均被拒绝。只换为目标旋转即逐值还原。
- **边界与同场景复验**　`depth` 从两个方向各自加载，18 组中 A6 有 14 组、A7 有 10 组未完成，36 次独立旋转对照均提交。A7 只在一侧增加空组、换到另一侧、两侧再加共同根、去掉镜像或采用非均匀缩放都可复现。两侧同深、都挂到空组、去掉共同的旋转均可精确提交。去掉细面的 `Wide` 可提交但有微小残差。`groupingA7.log` 在同一活动场景先把 Anchor 挂到 AGroup，再尝试重挂 Arm，拒绝时文档代 2 → 2。只撤销分组后再试，3 → 4，成功恢复精确目标。全程核对实际世界值、相机、来源、句柄及历史。
- **正式窗口**　Vulkan `Live` 从 `LevelIn` 开始，把 Anchor 拖入 Empty Group。再将 Arm 从 (123, 235) 拖到 (98, 172) 的 Anchor，`Live/Sreason.png` 提示 Panel 网格位置无法保持。`B7LiveGrouped` 与 `B7LiveDenied` 同字节。撤销分组后，同一坐标拖放成功，`B7LiveAccepted` 与重做后另存的 `B7LiveFinal` 同字节。OpenGL `LensLive` 从 `LensLevelIn` 做相同操作，`LensLive/Sreason.png` 提示 Lens 世界变换无法保持，撤销分组后成功。两组均核对了按下和释放坐标、五份另存文件、撤销重做与重开。纯相机场景只显示测试图，取景证据来自实际世界值和文件。
- **独立加载与返程**　OpenGL `LevelOut`、`FolderOut` 只差 Anchor 的父级。相同输入下，前者按 Mirror、Anchor、Mirror、Anchor 保存，后者为 Mirror、Mirror、Anchor、Mirror。两组在起点、独立目标、选中、拖出、重开五个阶段分别对比，602 × 556 画布的差异均为 0 像素。Vulkan `FolderIn` 及无镜像的 OpenGL `PlainIn` 首次直接拖放也拒绝，Ctrl+Y 可恢复改名 `B7Earlier`，重开仍在 Mirror 下。
- **交 A 修正与复验**　让保持世界变换的换父不因单位变换空组改变了等价坐标系的深度而失败。保留真实新父可逆性、刚体朝向、来源和完整子树检查，不放宽位移上限或依赖历史。复跑 `B7/` 下的 `depth.cpp`、`grouping.cpp` 和 `camera.cpp`，按 `routes.json` 核对实际操作。分组和未分组时都应能挂到 Anchor，首次与返程各占一条历史，成功清除旧 Redo。核对父链、镜头、灯方向、真实顶点和另存重开。继续复验 B6 原例及漂移、剪切、迟到的零轴与朝向冲突，拒绝后应仍可重做原分支。
- A8 已整改并自检，待 B 复核。确认 [B7 跨层误拒](#b7-depth)。[分支换算](../../../../Engine/Scene/SceneTransform.cpp)在原等深汇合处以内按世界矩阵和刚体朝向查找不同深度的等价坐标系。沿真实新父逐值试算，保持原容差、可逆性及子树检查。`depth` 18/18、`grouping` 4/4、`camera` 8/8，另测 10 组多级与重复坐标系。同一场景分组前后均能挂回 Anchor，独立首次和返程的历史、取景、来源与另存重开通过。见 [A8 证据及限制](#a8-evidence)。

- <a id="b8-origin"></a>**B8 复核退回，剩余 P2。** [B7](#b7-depth) 的跨层原例已通过。两支具有相同刚体朝向，但原点或有符号缩放不同时，仍有可由有限 TRS 精确表示的首次改父和返程被拒绝。A7 也能复现。拒绝没有破坏原场景或历史。
- **位置与依据**　[层级增量](specs/editor-domain-edits/spec.md) 85–97、[静态场景](../../../specs/static-scene/spec.md) 35–53、[任务 3.1、3.2](tasks.md)要求能同时保持几何与刚体朝向时整体提交。[层级命令](../../../../Editor/Commands/HierarchyEdit.cpp) 64–75 → [重挂计划](../../../../Engine/Scene/Scene.cpp) 635–663 → [FrameKey / MatchBranches / RelativeLocal](../../../../Engine/Scene/SceneTransform.cpp) 525–679。匹配要求完整世界矩阵和刚体四元数同时相等。仅改变原点或基列长度也会错过共同的旋转。两边都合入这段旋转再反解，候选出现舍入差。回退未找回精确朝向。[事务](../../../../Engine/Scene/SceneTransactions.cpp) 833–920、923–1007、1053–1059 按实际子树正确否决当前候选，[历史](../../../../Editor/Commands/EditHistory.cpp) 365–426 不推进。
- **一处变动即可复现**　`LensShiftIn.scene.json` 相比 [B7 的 LensLevelIn](#b7-depth) 只将根级 Anchor 的局部 Z 改为 +1 m。Anchor 与 Frame 共用四元数 xyzw = (0, 0, 0.6, 0.8) 和缩放 (1, 1, −1)。父链为 Frame → Mirror → Arm → Lens。Mirror 的旋转 C = (0.5, 0.5, 0.5, 0.5)，Arm 的旋转 H = (1, 0, 0, 0)。将 Arm 拖到 Anchor。Z 轴镜像使 Arm 需要局部 Z = +1 m，旋转仍取 C × H = (0.5, 0.5, −0.5, −0.5)，缩放保持单位。`LensShiftOut` 与原件分别加载时世界矩阵、绕序、刚体位姿、取景和投影逐值相同。
- **相机与历史**　`offsetLensA8.log` 的 `Close` 得到正确的平移和缩放，但旋转为 (−0.50000000000000011, −0.5, 0.5, 0.50000000000000011)，整体取负后仍有两处分量不同。Lens 局部 Z 为 64 m，近裁面 1e−6 m。候选传播后的位置差最大分量约 1.78e−14 m，超过上限 1e−14 m。拒因指向 Lens，文档代 3 → 3，原改名仍可重做。±1 m、去掉镜像、加单位空组和 65,536 m 的远距离变体均可复现。两支原点重合或去掉共同旋转时精确通过。16 组中 A8 拒绝 10 组，A7 还拒绝了 B7 的原点重合分组例。
- **网格与返程**　`offsetMeshA8.log` 的 `ShiftIn` 包含方向灯、正交相机和 `Slender.gltf` 的 Panel。试算细面顶点的分量位移约 4.44e−16 m，位移上界约 7.22e−16 m。按最短高 2⁻²⁶ m 算出的容许位移约 1.49e−16 m。`ShiftOut` 从独立目标出发，首步挂到 Mirror 后世界值仍精确，返回 Anchor 时同样拒绝，文档代 4 → 4。20 组中有 10 组未完成。将 Anchor 的旋转与缩放移到上级，Anchor 只保留局部 Z = −1 m，Anchor 的世界值不变，此时两个方向均可提交。
- **相同原点、不同缩放**　`scaleBranchA8.log` 的 `Z2FlatIn` 中两支的原点重合。Frame 缩放 (1, 1, −1)，Anchor 缩放 (1, 1, −2)。Mirror 下 Arm 取 H 和缩放 (1, 2, 1)，改挂到 Anchor 时取 C × H 和单位缩放。两份独立记录仍精确等价，却因同一旋转残差被拒。把 Anchor 的变换拆成与 Frame 相同的上级和局部缩放 (1, 1, 2) 即通过。24 组中 10 组未完成，含反号与非均匀缩放。A7 和 A8 输出同字节。
- **排除事务误判**　保留原计划的 `keepWorld`、父 ID、平移、缩放和完整校验，仅把计划副本里 Arm 的旋转换为独立目标值。`offsetLens`、`offsetMesh`、`scaleBranch` 在 A8 分别有 16、40、48 次对照。全部通过同一提交入口及撤销重做，核对实际子树世界值、取景、来源与历史。
- **同一窗口内的首次拖放**　OpenGL `Reframe`、Vulkan `LensReframe` 与 `Stretch` 先改名、撤销，再从 (123, 235) 拖到 (98, 172)。各自的 `Sreason.png` 显示 Panel 网格或 Lens 世界变换无法保持，Ctrl+Y 恢复旧改名。撤销改名后，将 Anchor 挂到世界变换与 Frame 相同的 Twin，纯相机例直接挂到 Frame。Anchor 世界变换不变。两个网格例用原坐标重试，纯相机例的 Anchor 行移到 (98, 193)。此时均可提交。每组核对五份另存文件，重挂前与撤销后、重挂后与重做后分别同字节，重开仍为 Anchor 下的 Arm。
- **独立往返**　Vulkan `ShiftOut`、`ChildOut` 的两次拖放坐标相同。前者拖出、拖回、撤销、重做依次保存于 Mirror、Mirror、Anchor、Mirror，后者依次为 Mirror、Anchor、Mirror、Anchor。两组八个对应阶段的 602 × 556 画布差异均为 0 像素。文件与实际父链区分了拖回失败和一次合法提交。
- **交 A 修正与复验**　当两支可以共享旋转时，原点或缩放不同也要能找到上述精确候选。平移仍按完整仿射关系换算，逐轴核对有符号缩放。保留新父可逆性、刚体朝向、来源、几何与整棵子树的实际传播检查，不放宽阈值或依赖历史。用新候选的库重编 `offsetLens.cpp`、`offsetMesh.cpp` 和 `scaleBranch.cpp`。用 `scenes.py` 生成的端点和 `routes.json` 重跑首次拖放与往返。两种等价父链写法均应成功，每步一条历史，清除旧 Redo，撤销、重做、保存重开后仍保留相同取景、灯方向和真实顶点。复跑重复坐标系及前轮漂移、剪切、不可逆和朝向冲突的负例，失败仍可重做旧分支。
- A9 已整改并自检，候选 `I01-D02-T02-A9-R2` 待 B 复核。确认 [B8 退回](#b8-origin) 的原点和缩放误拒。[场景求解](../../../../Engine/Scene/SceneTransform.cpp)将共同朝向和完整坐标系分开匹配，保留大坐标下的局部平移。按原判据核对有符号缩放、世界矩阵、绕序和刚体位姿，不放宽整棵子树的检查。`offsetLens` 16/16、`offsetMesh` 20/20、`scaleBranch` 24/24、`repeats` 48/48，另验多轴偏移、分配失败、同一窗口两种父链写法及往返历史。见 [A9-R2 证据及限制](#a9-evidence)。

- <a id="b9-shift"></a>**B9 复核退回，CR-001 当前按 P1 处理。** [B8](#b8-origin) 的原点与缩放例均通过。A8 和 A9-R2 都会在大坐标下把错误的局部平移写入历史和文件。另有[可精确表示的重挂被误拒](#b9-axes)，影响为 P2。
- **B9 清单后补记，给 A 的修正重点**　历轮扩充了候选解，但各路径仍可能凭舍入后的世界值相等提前返回，漏掉 1 m 偏移。有限次校正失败也不能证明无解。请在复用、分支匹配和回退路径统一核对真实共同祖先下的相对位移，多轴平移有残差时联合试算邻近可表示值，保留整棵子树的原有校验。`LiftRound` 往返后移回原点应无漂移，`SlideFlatIn` 与分层写法都应能提交。
- **位置与依据**　[层级增量](specs/editor-domain-edits/spec.md) 85–97、[静态场景](../../../specs/static-scene/spec.md) 35–53、[重挂设计](design.md#parent)、[任务 3.1、3.2](tasks.md)及 [A9 的大坐标对照](#a9-evidence)。[层级命令](../../../../Editor/Commands/HierarchyEdit.cpp) 64–75 → [计划](../../../../Engine/Scene/Scene.cpp) 635–663 → [RelativeLocal](../../../../Engine/Scene/SceneTransform.cpp) 674–735 → [子树传播](../../../../Engine/Scene/SceneTransactions.cpp) 867–920、946–1007、1047–1059 → [编辑历史](../../../../Editor/Commands/EditHistory.cpp) 365–426。v1 [写入](../../../../Editor/Session/SceneDocumentWrite.cpp)和[读取](../../../../Editor/Session/SceneDocumentRead.cpp)保留实际提交的父 ID 和局部值。
- **P1 · 只改变交接用例的一个缩放分量**　`unitDistant.cpp` 相对 `A9-R2/final/distant.cpp` 仅把两端共用的 Arm 缩放常量从 (2, 1, 1) 改为 (1, 1, 1)。原 8 组首次换父都保留了约 1 m 的局部偏移。变体 8 组均成功却写入 (0, 0, 0)。例如 `PeerExact` 需要 (1, 0, 0)，返回原父后从原来的 (2, −2, 0.5) 变为 (2, −3, 0.5)。世界值在远处逐值相同，无法单凭这项检查区分两份记录。
- **独立端点**　`LiftInput` 的 Frame 只沿 Y 平移 2⁶⁰ m。其下 Anchor 是单位变换，Mirror 沿 Y 平移 1 m，旋转 C 为 xyzw = (0.5, 0.5, 0.5, 0.5)。Anchor 下的 Arm 平移为零，旋转 C，单位缩放，带方向灯、源节点 Panel 和子相机 Lens。C 将局部 X 映射到 Frame 的 Y。将 Arm 拖到 Mirror 时，局部旋转取单位四元数、平移取 (−1, 0, 0) 即可精确抵消这 1 m。原件、独立目标 `LiftGoal` 和把共同父级移到原点的两份对照 `LiftCenter`、`LiftWitness` 分别验证了这组关系。
- **漏检路径**　[FrameKey、MatchBranches](../../../../Engine/Scene/SceneTransform.cpp) 531–560、618–671 在当前世界值中看到 Arm 和 Mirror 的矩阵和刚体朝向相同。2⁶⁰ + 1 已舍入到 2⁶⁰。Arm 和 Mirror 在各自起点就配对，两段分支尚未合入任何局部值，原点差为零。[ExactReparent](../../../../Engine/Scene/SceneTransform.cpp) 434–463 及事务再次比较相同精度的世界值，无法识别丢失的 1 m。父轴平行的 `Aligned` 对照在 [ReuseLocal](../../../../Engine/Scene/SceneTransform.cpp) 357–381、465–498 也能更早接受零补偿。改父提交，文档代 3 → 4，旧 Redo 清除。
- **真实后果与边界**　`translationA9-R2.log` 中同级和嵌套各测 7 组有效输入。14 组有 6 组在只将共同父级移回原点后，六个索引顶点和 Lens 位置偏离独立目标 1 m，方向和取景绑定不变。只替换计划副本中的平移，保留 `keepWorld`，14 组均能通过并在移回后精确还原。`roundLiftA9-R2.log` 另测 8 组，2 组拖回原父时局部 Y 从 0 变成 1 m。近处、2⁵² m 和 Arm X 缩放为 2 的对照正确。保留 `coincideA9-R2.log` 的首次断言失败，2⁵³ m 时目标端点传播后与初始值已相差 1 m，同级和嵌套两种布局均排除，未计入反例。
- **Vulkan 正式程序**　`Lift` 独立加载正确的近处原件和目标，再开远处原件。从 (110, 193) 将 Arm 拖到 (96, 256) 的 Mirror。`B9LiftMoved`、重做另存的 `B9LiftRedo` 同字节，局部平移都是零。重开后只在 Inspector 将 Frame 的 Y 改成 0。Viewer 独立挂在 Frame 下，视线、投影和相对位置未改。近处原件、近处正确目标和初次改挂后在远处重开的画布一致。移回原点后，`Lift/Scenter.png` 与 `Lift/Sreopen.png` 的 602 × 556 画布相差 25,379 像素，三角形横向范围从 431–670 移到 491–730。撤销这次平移就恢复原画面，重做和重开都能看到偏移。按 v1 父链以有理数复算，六个顶点和 Lens 沿 Y 多出 1 m。
- **OpenGL 正式往返**　`LiftRound` 在远处拖出后，从 (109, 214) 拖回 (95, 172) 的 Anchor。`Sback.png` 已显示局部 Y = 1 m。`B9LiftRoundBack` 和 `B9LiftRoundRedo` 同字节，与输入按 ID 比对，只有 Arm 的局部 Y 由 0 变 1。重开并移回原点后，画布同样有 25,379 个像素不同。仅把 Arm 的 X 缩放改为 2 的 OpenGL `LiftWide` 与共同父级在原点的 Vulkan `LiftNear` 均保存了正确的 −1 m，拖回后局部 Y 恢复为零，最终与各自近处原件的画布差异均为 0 像素。
- <a id="b9-axes"></a>**P2 · 普通坐标下的精确平移仍可能被拒**　[平移反解](../../../../Engine/Scene/SceneTransform.cpp) 341–381、[正向校正](../../../../Engine/Scene/SceneTransform.cpp) 434–463、[分支及世界回退](../../../../Engine/Scene/SceneTransform.cpp) 562–735。逆变换和有限次残差校正未命中已有的精确记录，回退得到的局部 Y 差一个浮点间隔。[事务](../../../../Engine/Scene/SceneTransactions.cpp) 833–920、926–1007、1053–1059 对这份候选的拒绝符合原判据。
- **单分量复现**　`SlideFlatIn` 中两个根 Frame、Anchor 都取四元数 (0, 0, 0.6, 0.8)，所有缩放为 1。Frame 位于原点，Anchor 平移 (−2.5999999999999996, 1.8, 0) m。Frame 下的 Mirror 和其下的 Arm 均为单位变换。将 Arm 拖到 Anchor，旋转及缩放均正确，计划平移为 (−1, −2.9999999999999996, 0) m。Panel 的 `Slender.gltf` 细面顶点试算差约 2.22e−16 m，高于最短高 2⁻²⁶ m 对应的约 1.49e−16 m。独立目标 `SlideFlatOut` 只需将候选 Y 改为相邻值 −3，真实子树矩阵、绕序、镜头、光向与顶点逐值相等，原事务、撤销、重做均成功。
- **相机与多轴对照**　`plainLens` 去掉网格和灯，Lens 位于局部 Z = 4 m。`Raised` 在 1e−6 m 近裁面下需要 (−128, −384, 0) m，计划 Y = −383.99999999999994 m，镜头位置差约 2.84e−14 m，高于 1e−14 m。16 组中 4 组误拒。`plainMesh` 28 组中 4 组首次或返程未完成。72 次仅替换局部平移的独立对照全部通过。`axisPair` 另将 A9 的 Plane 参考偏移由 (1, 2, 3) 改为 (1, 3, 3)，同样出现首次及返程误拒。84 组中，A8 有 42 组未完成，A9-R2 降至 4 组，均在直接写父变换时发生。
- **实窗和历史**　`SlideFlatIn` 和 `SlideChildIn` 均用 OpenGL，`SightFlatIn` 和 `SightChildIn` 均用 Vulkan。先改名再撤销，从 (123, 235) 拖到 (98, 172)。根级写法分别提示 Panel 网格或 Lens 世界变换无法保持，Ctrl+Y 能恢复 `B9Earlier`。将共同旋转写在 Twin，Anchor 仅保存局部偏移 (1, 3, 0) 或 (128, 384, 0) m，保持其世界值不变，改挂即成功并清除旧 Redo。Vulkan `SlideFlatOut`、`SlideChildOut` 从另一端出发，拖出、拖回、撤销、重做分别保存于 Mirror、Mirror、Anchor、Mirror 和 Mirror、Anchor、Mirror、Anchor。CPU 首次误拒的文档代为 3 → 3，返程误拒为 4 → 4。OpenGL `AcrossFlatIn` 只把参考偏移改为 (1, 2, 0) m。接受的局部 X 与 −1 相差一个浮点间隔，实际世界与顶点一致，保留为正例。
- **交 A 修正与复验**　从两条实际父链核对共同参考系内仍可表达的位移，避免只凭已舍入相等的世界值接受错误补偿。覆盖父轴复用、完整坐标系与朝向配对。保留实际新父可逆性、刚体方向、来源、整棵子树及细面位移检查。多轴反解遇到残差时应能找到上述已有的精确候选，不放宽阈值或依赖历史。用新候选的库重编 B9 的 `unitDistant`、`translation`、`roundLift`、`axisPair`、`plainMesh` 和 `plainLens`，按 `scenes.py` 和 `routes.json` 从独立端点重跑首次、返程及共同父级复位。`plainMesh.cpp` 的 `SimpleFlat` 定位断言记录了旧候选与 −3 相邻。修正后在复跑副本改验目标值与真实传播结果，保留原始回执。每次净变更只记一条历史，撤销、重做及重开后保持正确取景、方向和实际顶点。继续验证真实漂移、剪切、零轴与朝向冲突仍拒绝并保留旧分支。
- A10 已整改并自检，候选 `I01-D02-T02-A10-R2` 待 B 复核。[P1](#b9-shift) 与 [P2](#b9-axes) 均复现。复用、分支配对和一般分解统一核对真实父链上的相对位移。联合试算相邻值后，固定两轴时还能按单调性求第三轴。保留原有拒绝阈值和子树检查。两组远处实窗复位重开均消除 1 m 漂移，细网格和相机的直接写法与分层写法均可重挂。新增不等量偏移在先行版仍有误拒，修订版 24/24 通过。见[证据、复验入口与限制](#a10-evidence)。

- <a id="b10-shift"></a>**B10 复核退回 · CR-001 仍为 P1。** [B9 两类原例](#b9-result)均已修复。依据[重挂规格](specs/editor-domain-edits/spec.md)、[重挂设计](design.md#parent)和[静态场景](../../../specs/static-scene/spec.md)，有合法局部 TRS 时应能保住整个子树并提交一次，保存重开后仍可继续编辑。
- **给 A 的修正重点**　[分支合成](../../../../Engine/Scene/SceneTransform.cpp)在旋转点积已经丢掉 1 m 之后才补偿加法，又用错误的零差替换了正确候选。请在混合坐标前消去可证明相同的公共大项，或保留乘加中的低位，再统一核对复用、分支和回退结果。[位置搜索](#b10-axes)则只搜索初值和末值，跳过了能命中的第一次校正值。让中间值也参与搜索，继续按原事务核对顶点、镜头和方向，不放宽阈值。
- **P1 · 可保存的错误位置**　`yawTwins.cpp` 的 `CommonWide`。单位根 Common 下的 Frame 和 Twin 变换相同，四元数为 (0, 0, 0.6, 0.8)。Frame 下放 Anchor，Twin 下放 Mirror，局部平移分别为 (2⁶⁰, 0, 0)、(2⁶⁰, 1, 0) m。Mirror 与待移动的 Arm 均取四元数 (0.5, 0.5, 0.5, 0.5)，将 X 映到 Y。Arm 原挂在 Anchor 下，局部平移为零，缩放 (2, 1, 1)，带方向灯、Slender 网格 Panel 和镜头 Lens。改挂 Arm 到 Mirror 时，局部旋转应为单位，平移 (−1, 0, 0) m 正好抵消这一米。A9-R2 保留了 −1，A10-R2 写成零，文档代 3 → 4，撤销再重做仍是零。仅把两支大 X 都改为 0，六个索引顶点和镜头相对独立目标偏移约 (−0.96, 0.28, 0) m，长度 1 m。灯和镜头方向不变。
- **误收路径**　`SceneTransform.cpp` 710–721 的 `inner` 已将小 Y 与大 X 混合舍入，外层平移为零，`SumRemainder` 得不到丢失的 Y。756–797 上移到 Common 时两侧原点之差和余量都为零。554–582、609–612 把这个零差当作约束，较近坐标系给出的 −1 反而不能保留。[事务](../../../../Engine/Scene/SceneTransactions.cpp) 864–901、943–948、1044–1056 所见世界值相同，仍会接受。15 个变体中 A10-R2 有 7 个漂移，含分根、反号和无局部转向。A9-R2 有 9 个漂移，共用同一旋转父级的 3 组在 A10-R2 恢复正确，新增 1 个宽版回归。只替换计划中的平移，15 个独立目标都通过同一事务、历史和复位检查。
- **实窗复现**　Vulkan `YawWide` 与 OpenGL `YawUnit` 从 (112, 214) 拖到 (98, 319)，分别用 X 缩放 2 和 1。另存、撤销、重做并重开，在 Inspector 先后将 Anchor 和 Mirror 的 X 归零，撤销两次再重做两次，另存重开。固定 Viewer 取景，按稳定 ID 和有理数核对父链。与各自近处原件比，`Scenter` 至 `Sreopen` 的 602 × 556 画布分别差 27,421 和 25,379 像素，三角形左缘均右移 60 像素。共用同一旋转父级的 `YawShared` 与去掉 Common 的宽版 `YawSeparate` 都保存 −1 m，均差 0 像素。分根且各轴缩放为 1 时仍有 CPU 反例。
- <a id="b10-axes"></a>**P2 · 三维旋转下首次或返程误拒**　`spatialPairs.cpp` 的 `DepthFlatIn`。Frame、Anchor 两个根都用四元数 (0.2, 0.4, 0.4, 0.8)，缩放全为 1。Frame 位于原点，Anchor 平移 (24.040000000000006, 3.1999999999999997, 21.279999999999998) m。Frame 下 Mirror 和其下 Arm 均为单位变换。将 Arm 拖到 Anchor，候选平移 (−1.0000000000000018, −4.0000000000000018, −32.000000000000007) m。细面位移约 3.55e−15 m，超过约 1.49e−16 m 的限值。[事务](../../../../Engine/Scene/SceneTransactions.cpp) 923–938、980–1006 拒绝该候选合理。只换成 (−1, −4, −32) m 即可逐值恢复矩阵、绕序、六个顶点、相机和光向，且能提交、撤销、重做。
- **漏解位置**　`SceneTransform.cpp` 438–551、583–639、943–962。按实际父基列独立求三个投影行的可行区间，见 `boundsA10-R2.log` 与 `intervals.py`。初值与第二轮末值各试 27 种固定两轴的组合，每组的三行均无公共解。第一轮中间值 (−1.0000000000000004, −4, −32) m 已有正确的 Y、Z，固定它们可得唯一 X = −1。现有搜索只试末值和初值。`spatial` 的四种旋转共 2,880 组有 1 组误拒。围绕该组变号、加倍、减半及往返的 `spatialPairs` 有 8/32 组未完成，64 次仅替换平移的独立对照全部通过。`reach` 再查 96 组，(1, −1, 512) 与 (2, −2, 1024) 同样只在中间值附近找到解。
- **实窗与历史**　Vulkan `DepthFlatIn` 先改名再撤销，从 (123, 235) 拖至 (98, 172)，提示 Panel 无法保持网格位置，重做恢复 `B10Earlier`。将相同旋转放到 Twin，Anchor 写成局部偏移 (1, 4, 32) m，父级世界值逐项相同。`DepthChildIn` 即可提交并清除旧重做。OpenGL `DepthFlatOut` 从另一端拖出、返回、撤销、重做，四份文件依次挂在 Mirror、Mirror、Anchor、Mirror。`DepthChildOut` 则为 Mirror、Anchor、Mirror、Anchor。首次与返程误拒的 CPU 文档代分别保持 3 和 4。
- **复验方法**　用新候选的同版库重编 `yawTwins`、`spatial`、`spatialPairs`、`reach`。基于本轮运行输入，按 `scenes.py`、`routes.json` 在独立目录重建 `Yaw*`、`Depth*`，用新前缀另存。前者换父后即应保留一米补偿，两支复位后与近处原件无漂移。后者直接写父变换和分层写法都应能首次重挂并返回，每步各占一条历史。核对撤销、重做、重开、相机绑定、灯向和来源。继续跑 B9 原例及冲突负例，保持原有精度、可逆性与拒绝时的历史分支。
- A11 已整改并自检，待 B 复核。确认 [P1](#b10-shift) 和 [P2](#b10-axes) 均成立。分别保留两支旋转投影和父平移求和的余量，补查中间校正值及多轴解。原有精度、可逆性、事务与历史规则不变。两组一米补偿均恢复，三轴平移的首次和返程均通过。见[候选与回执](#a11)和[复验及限制](#a11-evidence)。

- <a id="b11-shift"></a>**B11 原判 P1，已按[当前标准](#b11-scope)调整。** [B10 的位移及三轴误拒原例](#b11)通过。依据[重挂规格](specs/editor-domain-edits/spec.md)、[设计](design.md#parent)与[静态场景](../../../specs/static-scene/spec.md)，可用合法局部 TRS 保持世界变换时，换父、重放和保存重开都应保留整个子树的位置和方向。
- **原分析与修正建议，供诊断**　[RelativeFrame](../../../../Engine/Scene/SceneTransform.cpp) 884–910 已算出点积余量，但在两支相减前，按每支的整份余量能否改变本支原点决定是否清零。两支的大部分余量可以相消，清零会连同两者之间的有效差值一起抹掉。请先在可证明相同的参考系中消去公共项，或把两支余量保留到比较相对位移时再取舍。下例中两个根的创作变换完全相同，先算 (X, 16, 0) − (X, 17, 0) = (0, −1, 0)，再经 Mirror 的局部逆旋转就能得到正确补偿。仍要检查真实父链和整棵子树。单纯扩大搜索或放宽容差无法恢复已丢掉的差值。
- **跨根回归**　`oneSide.cpp` 的 `SeparateWideX`，见 `oneSideA10-R2.log` 与 `oneSideA11.log`。设 X = 2⁶⁰ m。两个根 Frame、Twin 平移均为 (−X/4, 0, 0)，四元数均为 (0, 0, 0.6, 0.8)。Frame 下 Anchor 的局部平移是 (X, 16, 0)，Twin 下 Mirror 是 (X, 17, 0)。Mirror 与待移动的 Arm 都用 (0.5, 0.5, 0.5, 0.5)，把局部 X 映到 Y。Arm 原挂在 Anchor 下，局部平移为零，缩放 (2, 1, 1)，含方向灯、网格 Panel 与镜头 Lens。将 Arm 拖到 Mirror，单位旋转、原缩放和 (−1, 0, 0) m 正好抵消差值。A10-R2 提交该解，A11 接受约 (−0.0784, 0, −0.2688) m，文档代 3 → 4，旧重做被清除。撤销再重做仍为错值。
- **为何会接受**　上述 X 投影的间隔为 64 m，Y = 16 和 17 投到第一行的 −15.36、−16.32 m 都被舍去。加上 −X/4 后间隔缩到 4 m，试加两份余量都会改变原点，于是两份都被清掉，丢失 0.96 m 的差。第二行仍保留 0.28 m 的差。[ResolveOffset 和 ExactReparent](../../../../Engine/Scene/SceneTransform.cpp) 930–965、699–733 据此替换正确平移。[事务](../../../../Engine/Scene/SceneTransactions.cpp) 865–901、944–950、1046–1058 只看到已舍入的相同世界矩阵。[历史](../../../../Editor/Commands/EditHistory.cpp)和 [v1 保存](../../../../Editor/Session/SceneDocumentWrite.cpp)按接受的记录写入。将两支 Anchor、Mirror 的 X 及 Frame、Twin 的公共平移归零，保留 Y = 16、17，六个索引顶点和镜头相对独立目标偏移约 (−0.96, 0, 0) m，光向和镜头方向不变。
- **正反对照**　只把根平移改为 (0, −X, 0) 时，`SeparateWideY` 由 A10-R2 正确变为 A11 偏移 0.28 m。加单位根 Common 且两根平移改为 (−X/4, −X, 0)，缩放全为 1 时，`partial.cpp` 的 `CommonBoth` 两行余量均丢失，Arm 写零，偏移长度 1 m。让 Anchor 和 Mirror 共用同一旋转父级，或去掉两根的公共平移，均恢复正确位置。A11 的 `partial` 21 组中 9 组漂移，`oneSide` 4 组均漂移。25 组仅替换计划平移的对照全都通过同一事务、撤销、重做与复位核对。
- **正式窗口**　Vulkan `TrimWide` 从 (112, 193) 拖至 (98, 298)，OpenGL `TrimBoth` 从 (112, 214) 拖至 (98, 319)。首次另存、撤销、重做、重开，按上述方法归零，再撤销和重做全部归零操作并另存重开。固定 Viewer 取景，按稳定 ID 和有理数复算父链、六个顶点、镜头位置与方向。对照近处原件，`Scenter` 与 `Sreopen` 的 602 × 556 画布分别差 25,403、25,379 像素，三角形中心分别右移约 55.5、60 像素。Vulkan `TrimShared` 与 `TrimBoth` 仅改变 Mirror 的归属，两支共用 Frame，局部 X = −1 m，差 0 像素。3 组共核对 200 次按下和释放、18 份文件。
- **原压力复验方法，仅供诊断**　按本轮 `make.py` 的编译参数用新候选同版库重编 `partial`、`oneSide`，按 `scenes.py` 和 `routes.json` 在独立目录重建 `Trim*`。首次保存即核对局部补偿，再验证撤销、重做、重开和复位。以独立端点和固定机位核对来源、取景、顶点与方向。保留 B10 原例、真实冲突和大项已完全抵消的平面 `grid` 40,150 组，防止无条件补回余量导致误拒。
- A12 已按[当前 P2 标准](#b11-scope)整改并自检，待 B 复核。简化为新父逆与 TRS 分解，实际换父时按原路径和新路径检查精度。`TrimWide` 明确拒绝且旧重做可用，常规镜像、非均匀缩放、回根与三轴往返通过。详见[交接](#a12)及[实测与限制](#a12-evidence)。

- **B12 复核通过。** 按[调整后的 P2 标准](#b11-scope)，常规换组、回根和三轴往返均成功。原 `TrimWide` 误写已改为明确拒绝，旧重做保留。单侧祖先相消及正反重放对照通过。[结果与限制](#b12)覆盖原缺口，关闭本项。

<a id="cr-002"></a>
### CR-002 [P1] 松开手柄后同批换工具，旧箭头可启动未显示的旋转

- **位置与依据**　[EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp) 1039–1044、1164–1174、1367–1387、1414–1425、1483–1489、1675–1680 与 [ViewportGizmo.cpp](../../../../Editor/Viewport/ViewportGizmo.cpp) 219、285–308、403–408。[输入增量](specs/editor-session-input/spec.md)和[手柄启动合同](../../../specs/editor-session-input/spec.md)要求新按下匹配实际呈现的工具、轴空间、图像和目标。
- **触发与影响**　在 Gallery 选择 Base，先按 E 再按 W。按住移动箭头，同批先松开主键再按 E。Release 已生成 Move 顶点，后续按键改为 Rotate，`sampledGizmo` 使本轮跳过重绘。Geometry 只核对目标、画幅和相机，SetAcceptedViewport 却登记批末设置。下一批在仍可见的移动箭头上按下，实际会旋转对象。
- **证据**　`switch5/err.log` 票据 312 的 `DRAW phase=3 tool=0`、`SHOWN drawn=0 assigned=1` 与 `Smismatch.png` 的箭头对应。仅在这次实际交换后暂缓轮询。下一批 313 从 (335,348) 按下，移到 (326,373) 并释放，`tool=1 started=1`，文档及内容代从 1 升至 2。`Sfinal.png` 中 Z 轴为 −47.265°，332 批次撤销后 `Sundo.png` 恢复 0°。
- **修正预期与复验**　命中资格随真正交付的手柄几何绑定。采样后若设置已变，须重建匹配几何或撤销本轮相应资格。用相同的 Release → E → 下一批 Press 次序复走，按交换边界分批，勿依赖修正后仍会出现错配才暂停。对照 Move → Scale、先按工具再释放、无新工具回执和新工具已呈现。旧图不得据此启动新工具或写入 TRS，新图上的独立手势仍只记一条历史。
- [x] A 已整改并自检
- A 修正与证据　**成立。** [手柄](../../../../Editor/Viewport/ViewportGizmo.cpp)随绘制列表保存采样工具和轴空间。批末设置不符时跳过旧列表，[会话](../../../../Editor/Session/EditorSession.cpp)仅按实际绘制回执授予命中。交换 363、375 后紧接的按下均未写入 TRS。新工具上屏后的新手势可单次撤销。见[按交换重放](#a2-input)。
- [x] B 已复核通过
- B 复核、回归与注释结论　**B2 退回。换工具的原时序通过，仍能命中未显示的新位置。** `rotate`、`scale` 在 322、369 批次松开 Move 后分别切 E、R。交换记录均为 `drawn=0 granted=0`。紧接的按下未捕获，Inspector 值与文档代不变。新工具显示后 349、398 才开始有效手势，均能一次撤销与重做。已补采样、拖动及列表寿命说明。
- **剩余位置与依据**　[手柄启动合同](../../../specs/editor-session-input/spec.md) 165、179、205 与[输入增量](specs/editor-session-input/spec.md) 57 要求实际命中已呈现的手柄。[世界变更分类](../../../../Engine/Scene/SceneTransactions.cpp) 80–86、796–821 中，移动空组只推进文档和世界更新代。[会话](../../../../Editor/Session/EditorSession.cpp) 78–97、325–370、1407–1432、1684–1691 仍可匹配原图、句柄和设置，[Sample](../../../../Editor/Viewport/ViewportGizmo.cpp) 219–241、288–315 却按撤销后的枢轴重新命中。
- **B2 反例**　Gallery → Add → Empty Group，拖动 Move 从 (574,409) 到 (654,409)。`group/Smoved.png` 中 X 为 1.0631 m，枢轴在 (631,409) 附近，(574,409) 周围 9 × 9 像素均为背景。用 `window.py` 的 `undoStroke` 在同批依次投递 Ctrl+Z、该背景点按下、移至 (615,409) 和释放。`group/err.log` 中 341 已呈现，342 先撤销出 `canRedo=1`，同批却有 `DRAW phase=1 started=1`。文档代和世界更新代 15 → 17，内容代与相机代仍为 1，批末 Redo 消失。
- **实窗与复验**　正式 Vulkan `groupVK` 再尝试 Ctrl+Y 仍未恢复原分支。`B2GroupVK` 和观察程序 `B2Group` 字节相同，X 均为 0.544850409 m。对照 `samples` 对有网格后代的 Samples 做同一输入，326 内容代更新，未捕获，原重做仍可用，匹配画面后 386 的独立手势正常。A 需使新捕获与实际呈现的枢轴及有效轴向一致。复验同批 Undo 和按下时，撤销应留下 X = 0，旧分支可重做至 1.0631 m，背景按下不能产生变换。再查新图、Local 旋转、跨帧活动手势与原 E/R 路线。
- A3 修正与证据　**剩余反例成立。** [手柄](../../../../Editor/Viewport/ViewportGizmo.cpp)从可供新按下的列表记录世界枢轴及实际轴向，[会话](../../../../Editor/Session/EditorSession.cpp)只在实际绘制并交换后采纳。空组撤销后 X 为 0，重做恢复至约 1.0631 m。只改 Local 轴向也阻止误捕获，World 轴未变时仍能开始。见 [A3](#a3-evidence)。
- **B3 复核通过。** `rotate`、`scale` 在 348、371 释放后切 E / R，交换记录均无绘制及授权，下一批按下未启动手势，文档代与 Inspector 不变。新工具显示后 374、400 才取得捕获，单次撤销重做正确。`twoMoves` 的 376 批先结束再重画，377 在已上屏的 X = 1.06312275 m 继续拖到 1.60797369 m，两次历史能独立重放。
- **枢轴与轴向**　`groupId` 的 370 和 `axisId` 的 451 分别交付移动后和 Local 转动后的手柄。下一批撤销再按 (574,409)，两处原画面周围 9 × 9 均为背景。文档代只从 15 到 16，保留 Redo，背景票据 372、453 均清空选择。按 `entity-1` 重选，重做恢复原位置或角度，新按下 575、657 可操作。正式 Vulkan `groupVKId` 重做另存 X = 1.06312275 m，五处画布及 Inspector 变换区与 OpenGL 观察程序一致。
- **新增对照**　`redo` 的 448 批先重做再按下，手柄位置不符，只处理背景拾取，`B3Backward` 保留 X = 0。`same` 的 396 批先撤销再重做，位置及轴向回到已呈现值，新按下有效，`B3SamePosition` 的 X = 0.544850409 m。已核对[手柄采样](../../../../Editor/Viewport/ViewportGizmo.cpp)、[绘制回执](../../../../Editor/ImGui/UiRenderer.cpp)、[窗口交换](../../../../Runtime/Frame.cpp)与[会话采纳](../../../../Editor/Session/EditorSession.cpp)的先后关系并补注。

<a id="cr-003"></a>
### CR-003 [P2] 零高度暂停后同一次 W / E 按住又用于飞行

- **位置与依据**　[FlyKeyClaims::Observe](../../../../Editor/Session/ActionRouter.cpp) 43–68、[会话](../../../../Editor/Session/EditorSession.cpp) 929–933、1019、1051–1054、[宿主输入](../../../../Platform/InputState.cpp) 263–270、282–305 与[飞行](../../../../Editor/Viewport/ViewportNavigation.cpp) 295–308。[快捷键增量](specs/editor-session-input/spec.md)要求已用于工具或文字的按住在重新按下前不能推动相机。
- **触发与影响**　聚焦 Gallery 的 Base，按 R，再按住 W 切换到 Move。右键飞行无位移，松开右键，W 不放。保持焦点，将客户区从 1280 × 720 调到 1280 × 0 再恢复，等新图后再次右键飞行。宿主只在失焦时清除持续键，单独的零像素暂停仍保留 down。会话在 discard 时清空占用，旧 W 现在推动相机并形成可保存的导航历史。
- **证据**　Vulkan 正式程序 `realW` 使用实际按键与客户区尺寸变化。BeforeHeight 和 AfterHeight 只有导航 Z 不同，3.152592593 → −0.732621033 m。一次 Undo 后 UndoHeight 与 BeforeHeight 文件逐字节一致。观察程序 `holdW/state.jsonl` 记录零高度下仍在前台，`err.log` 302–431 仅一次 W 按住，323–337 无位移，398–420 发生位移。另用同批零高度及恢复消息验证 E，Y 从 0.8 升到 4.895999192 m。
- **修正预期与复验**　区分输入暂停与实际释放，恢复时仍按住的已消费键不得成为飞行输入。核对 A1 `check.cpp` 中丢弃后直接期望 down 的断言与真实宿主状态。对 W、E 分别从工具及文本进入，覆盖持续暂停、同批恢复、失焦、Repeat 和松开重按。旧键无位移或新增历史，飞行中新的按下只产生对应位移。
- [x] A 已整改并自检
- A 修正与证据　**成立。** [按键归属](../../../../Editor/Session/ActionRouter.cpp)在失效批次只延续此前已消费、批末仍按住且未经历释放的 W/E。纠正 A1 临时检查对暂停的预期，保留原件。正式 Vulkan 暂停前后另存文件相同，工具和文本两条路径均只在松开重按后产生位移。见[暂停与恢复](#a2-input)。
- [x] B 已复核通过
- B 复核、回归与注释结论　**B2 通过。** 正式 Vulkan `realW` 保持焦点，实测高度 720 → 0 → 720。`B2Pre` 与 `B2Post` 逐字节相同，导航 Z 保持 3.152592593 m，一次撤销后 `B2Undo` 直接恢复 `camera`。`toolKeys` 的 W/E 分别跨 409–422、620，直到重按 508、706 才前移或上升。`textKeys` 交换暂停顺序，390、619–629 中断，重按 473、712 才移动。重复键无位移，重按后的手势可撤销。复核 A2 失焦和同批松开重按对照，已修正两处把暂停写成清空占用的旧注释。
- **复跑提示**　`textKeys` 的 629 已恢复高度，630 又收到相同 720 通知。按首次恢复和宿主可渲染状态判定中断终点，630 正常接收输入，E 仍受占用。复用 A2 临时检查时须区分重复尺寸通知与另一次暂停。

<a id="cr-004"></a>
### CR-004 [P2] Visible 在释放时重取原值，覆盖按住期间的同字段编辑

- **位置与依据**　[Visibility 与两处调用](../../../../Editor/Panels/Hierarchy.cpp) 249–256、374–377、399–403 和 [HierarchyCommand](../../../../Editor/Commands/HierarchyEdit.cpp) 93–99。[字段意图设计](design.md#intent)要求用发起时的字段值阻止过期覆盖，[层级输入增量](specs/editor-session-input/spec.md)要求前提失效后旧释放不能产生编辑。
- **触发与影响**　在 Marker 选择可见相机 A，按下 Visible 不放。通过公开 EditScene 将同一实体隐藏，保持选择与句柄，随后在原勾选框松开。控件每轮都从最新记录取值，释放时对已翻转的副本取反作为 original，命令层看到的是外部修改后的值。旧操作于是重新显示相机，额外写入历史并再次失效拾取。
- **证据**　OpenGL `held/err.log` 的 261 批按下，264 批 `PUBLIC toggle` 后文档代 2、visible 为 0，274 批释放变成代 3、visible 为 1，289 批撤销才回到隐藏。全程 A 的句柄为 0.1。对照 `Sforeign.png`、`Sreleased.png`、`Sundo.png`。另一次按住顶栏 Delete 后换选 Coat，旧释放没有删除新目标。
- **修正预期与复验**　从控件激活开始保留目标及原显隐值，发生冲突时拒绝旧操作并提供可查原因。普通勾选框与窄栏 Edit 内入口都要复走。外部隐藏后旧释放不再推进版本，一次撤销直接撤销外部隐藏。另改名称或位置时仍能正常切换显隐并保留其它字段，重选、换代和失焦不转交激活。
- [x] A 已整改并自检
- A 修正与证据　**成立。** [两处 Visible](../../../../Editor/Panels/Hierarchy.cpp)从控件激活保留实体与原值，每次显隐提交和重放都记录冲突。[命令层](../../../../Editor/Commands/HierarchyEdit.cpp)拒绝过期写入并指出原因。两种入口的旧释放均停在文档代 2，一次撤销直接恢复外部隐藏。见[同字段与其它字段](#a2-visible)。
- [x] B 已复核通过
- B 复核、回归与注释结论　**B2 通过。** 普通栏 `held` 的 277 / 288 / 330、窄栏 `compact` 的 383 / 395 / 422 分别对应外部隐藏、旧释放、撤销。两组均保持 A 的 0.1 句柄，文档代 2 → 2 → 3，显隐关 → 关 → 开，旧释放提示冲突且不再推进拾取映射。`changes` 的 274 同批写回原值，284 仍拒绝旧释放。仅改 Coat 时 315 正常隐藏 A，`TwoFields` 保留两项。复核 A2 的异字段、换选、失焦和换代记录。已补激活原值和逐次观察的说明。
- **拾取回归**　`late` 的 321 命中和 388 背景均失效，保留 A。改名后 451 仍命中 Coat，隐藏后 519 选中 Base。恢复图标后中心按下由 Base 手柄取得，另以 `icons` 移开手柄验证。隐藏时 333 命中 Base，撤销并选中 Coat 后，同一点 416 的图标候选为 1，实际选回 A。

<a id="cr-005"></a>
### CR-005 [P2] 合法实体 ID 会遮掉重挂被拒的原因

- **位置与依据**　[重挂增量](specs/editor-domain-edits/spec.md) 87、102 要求拒绝时有可查原因。[文档读取](../../../../Editor/Session/SceneDocumentRead.cpp) 319–326、772、1097 接受下列非空唯一 ID。[Reject](../../../../Engine/Scene/Scene.cpp) 33–41 先写完整 ID，再追加字段和原因。[BoundedText](../../../../Engine/Core/Error.hpp) 15 与 [Append](../../../../Engine/Core/Error.cpp) 44–73 在 2,048 字节截断后不再追加。[层级反馈](../../../../Editor/Panels/Hierarchy.cpp) 418–423 经 [Issue](../../../../Editor/Panels/PanelUi.cpp) 189–193 格式化时还会在内嵌零字节处停止。
- **触发与影响**　用 `FarShortReason`、`FarLongReason`、`FarNull` 打开同一 6e−13 rad 场景，仅替换 Arm 的稳定 ID 与引用。将 Arm 拖到 Mirror 后打开 Edit → Last edit。正式 `short/Sreason.png` 显示无法保持世界变换。`long/Sreason.png` 的 2,050 个 A 占满错误文本，`geometry.log` 证明原因已被截掉。`nullid/Sreason.png` 的 `A\u0000rm` 只显示到 `Error Entity A`。重挂均被拒绝，但用户无法辨别具体原因。另用零轴父级在 CPU 侧复现相同长 ID 截断。
- **修正预期与复验**　保留可读的失败原因与字段，对显示用身份限定预算并安全呈现特殊字符，原始 ID 和来源不变。用上述三例及零轴父级核对错误正文和实际可见提示，确认能区分失败原因，父链、局部值、版本和原 Redo 不变。
- [x] A 已整改并自检
- A 修正与证据　**成立。** [Reject](../../../../Engine/Scene/Scene.cpp)限制显示用 ID 的字节数，转义特殊字节并保留字段和具体拒因。短 ID、2,050 字节 ID、内嵌零字节、零轴父级四组的 Edit → Last edit 均可直接读到原因。重挂失败后另存按原 ID 复查父链、来源和局部值。见 [A3](#a3-evidence)。
- [x] B 已复核通过
- B 复核、回归与注释结论　B2 新报，待 A 自检后复核。
- **B3 复核通过。** 正式 OpenGL `long`、Vulkan `nullid` 和 `zero` 的 `Sreason.png` 均可直接读到字段与拒因。2,050 字节 ID 缩短后仍能区分世界变换不兼容与父链存在零轴，内嵌零显示为 `A\x00rm`。三份另存按原 ID 比较全部实体均一致。`edges.log` 的七组边界验证截断标记、字面反斜杠、特殊字节、失败原子性和实际重做。`domains.log` 另证网格拒绝也保留具体原因。补注已区分诊断前缀与原始身份。

## B 的注释覆盖

### B1 · 首审记录

| 文件或模块 | 职责与接口合同 | 流程、失败状态与剩余缺口 |
|---|---|---|
| Commands · HierarchyEdit、EditHistory 两组头与实现 | 补根级创建、原名与原值、文档版本及同字段核对，区分面板开关和实体显隐。 | 核对字段手势、重放游标与相机回退。补充实例来源跨父链的删除范围。CR-001、004 整改后重核求解与原值。 |
| Panels · Hierarchy.cpp、ScenePanels 头与实现 | 补投影索引与 ID 借用寿命、展开定位、草稿、根级落点、选择与取景分工。 | 核对过滤路径、裁剪、拖动交付和失效，保留局部轴与曝光单位说明。CR-004 须复核激活寿命。 |
| Panels · Workspace 头与实现、WorkspaceLayout、ViewportGuide | 补工具及聚焦选择器、命令修饰键、不可布局早退、取景相机父链限制。 | 核对动作表、停靠恢复、冻结、诊断和菜单说明，保留现有状态与回执分界。CR-002 须核对实际绘制与工具状态。 |
| Session · ActionRouter、EditorSession 两组头与实现 | 补批次和事件后缀、按键副本借用、选择与叠加差异、创建计划、显隐与迟到背景。 | 核对实际呈现、图标、业务失效和复制退休，标明零像素与失焦差异。CR-002、003 涉及的归属与发布说明待随整改复核。 |
| Editor/CMakeLists.txt | 补层级展示与命令在 PhysaraEditor 中的职责，核对源码登记及依赖可见性。 | 生成接口、着色程序与上游通知不变。无新增依赖。 |

以上 16 个完整第一方文件均已通读。以 A1 原件逐行检查，差异只含独立注释行，新增 51 行、移除 9 行。原非注释字节、换行风格、预处理指令和 CMake 命令一致，无续行、显式行号依赖或宏定义改动。Debug 断言的源码行号可随补注顺移。随包 Runtime.md 及本轮说明已核读。按 L0 核对补注，未重建程序。按 A1 算法，补注后产品输入 ID 为 `84adc99611ea88cb26cc4085adfe2ecbe0abdedd03f7df17f5863e8205224533`，清单见 `B1/inputs.json`。

<a id="b2-comments"></a>
### B2 · 整改影响与补注

通读 A2 相对 B1 的 13 份第一方 C++ 文件与随包 [Runtime.md](../../../../Runtime/Runtime.md#edit)，包括新增纳入的 Scene 三份和 ViewportGizmo 两份。其余 8 份产品与构建输入按字节核对沿用 B1，复查直接消费者及[架构](../../../../Docs/Architecture/Scene.md#edits)。下表仅记本次变化。

| 文件或模块 | 补写、保留及后续复核点 |
|---|---|
| Scene.hpp、Scene.cpp、SceneTransactions.cpp | 区分计划与已提交历史，补反向重放、子树朝向、临时槽回收、基列判据及有界错误的限制。核对几何范围、变更分类与发布顺序。CR-001、005 修正后须更新实际判据和拒因保证。 |
| ViewportGizmo 头与实现、EditorSession.cpp | 区分工具当前值、捕获首值与本轮绘制列表，补父变换、失败预览、实际交付和图像版本边界。核对视口输入、交换与继续拖动。CR-002 修正后须重核新按下的呈现依据。 |
| ActionRouter 头与实现 | 更正 discard 不再无条件清空占用的旧说明。核对宿主末值与释放边沿、同批事件后缀和导航副本。 |
| HierarchyEdit 头与实现、Hierarchy.cpp、ScenePanels.hpp、Workspace.hpp | 补原显隐值、临时 Checkbox 值和会话逐项观察的区别。保留命令合并、激活中止、重选、文档切换和转发说明。核对其它字段及点击退休。 |

**L0 核对**　相对 A2 仅 10 份 C++ 文件的独立注释行变化，新增 30 行、移除 18 行。原非注释字节、换行、预处理指令和宏一致，未触及续行或显式行号依赖。断言位置可随行号移动。补注后未重建，原生结果属于 A2。按 A2 算法，交还产品输入 ID 为 `203b77d2e76ba0690a25030f7153fcad8bf01443d07018d4c0a8347d9f9098cd`，对照 `B2/inputs.json` 及 `B2/annotations.diff`。

<a id="b3-comments"></a>
### B3 · 受影响文件与补注

通读 A3 变动的五份完整第一方文件及受影响的架构说明。其余产品输入与 B2 同字节，保留原覆盖。

| 文件 | 本轮核对与补写 |
|---|---|
| Scene.cpp、SceneTransactions.cpp | 沿[有效表面顶点](../../../../Engine/Asset/GltfGeometry.cpp)、世界传播、[编辑历史](../../../../Editor/Commands/EditHistory.cpp)及反馈显示核对。补显示前缀预算与转义、父链零轴、基列与图元位移、空槽和隐藏网格。当前注释说明实际使用的绝对上限，CR-001 整改后须复查尺度判据。 |
| ViewportGizmo.hpp、ViewportGizmo.cpp、EditorSession.cpp | 补常态列表与拖动反馈的区别、World / Local 轴依据、同批历史重放、释放后重画和交换成功后的命中资格。核过旧图、未绘制及目标失配路径。保留原捕获取消及拾取退休说明。 |

**L0**　相对 A3 仅五份 C++ 文件的独立注释行变化，新增 24、移除 16。非注释字节、原换行及预处理指令一致，无宏续行或显式行号依赖。断言源码位置可随注释顺移。未因纯注释重建，实窗使用 A3 程序，B3 新增 CPU 检查在补注前链接 A3 库。按 A3 算法，补注后产品输入 ID 为 `025b762bdd15fe98e7ec5d288014b25a10407b80ffdcb458e17552e37f7c90e0`，见 `B3/inputs.json` 及 `B3/annotations.diff`。

<a id="b4-comments"></a>
### B4 · 受影响文件与补注

通读 [SceneTransactions.cpp](../../../../Engine/Scene/SceneTransactions.cpp) 全文及 [Scene 架构](../../../../Docs/Architecture/Scene.md#scene) 的变动。复核局部逆解与世界传播、导入器有效索引与空槽、冻结模型及绘制、层级命令、历史与文件读写。其它 21 份产品及构建输入与 B3 同字节，沿用前三轮覆盖。

补写镜头、光源与实体的长度约束，说明如何按局部边求世界最短高、退化面为何要求零位移上界，以及整图元和逐面取值的区别。注明当前检查只能否决传入候选。保留既有隐藏网格、后代传播及失败不发布的说明。局部解的选择及复验依据待 A 整改后复查。

**L0**　相对 A4 仅上述一份 C++ 文件的独立注释行变化，新增 10、移除 2。非注释字节、换行、预处理指令和宏未改，无续行或显式行号依赖。断言位置可随行号移动。未因纯注释重建产品。按 A4 算法，补注后产品输入 ID 为 `9767e31f69a711034cf254671355d52452a893bc0d932f9b47a4f4c2072cd4bc`，见 `B4/inputs.json` 和 `B4/annotations.diff`。

<a id="b5-comments"></a>
### B5 · 受影响文件与补注

通读 A5 变动的三份完整第一方文件及 [Scene 架构](../../../../Docs/Architecture/Scene.md#scene) 的更新。沿 [SceneTransactions.cpp](../../../../Engine/Scene/SceneTransactions.cpp) 复核父级与来源解析、实际传播和失败原子性，追到[历史](../../../../Editor/Commands/EditHistory.cpp)、[手柄](../../../../Editor/Viewport/ViewportGizmo.cpp)、[编辑会话](../../../../Editor/Session/EditorSession.cpp)、场景文件读写与绘制。其它 21 份产品及构建输入与 B4 同字节，沿用前轮覆盖。

- [SceneState.hpp](../../../../Engine/Scene/SceneState.hpp)　补节点与模型的借用期、来源关系、提交失败状态、候选及空父级和空网格的含义。
- [SceneTransform.cpp](../../../../Engine/Scene/SceneTransform.cpp)　区分局部拟合和世界位移的检查，补列长舍入、逆基有限性、有符号比例与零向量、原点换算、试算范围和通用分解的输入。
- [Scene.cpp](../../../../Engine/Scene/Scene.cpp)　补共用诊断、直接提交与分步重放的差异，说明为何记录匹配后仍须检查实际父链，以及父级缺失如何被事务拒绝。

**L0**　相对 A5 仅以上三份文件的独立注释行变化，新增 31、移除 15。非注释字节、换行和预处理指令一致，无宏续行或显式行号依赖。断言源码行号可随补注移动。未因纯注释重建产品。按 A5 算法，补注后产品输入 ID 为 `5af1109d607e024d2ddd4de0bea9fb7818eda878e438e47a6a2e9052ccdf99ea`，见 `B5/inputs.json` 和 `B5/annotations.diff`。局部候选和分解说明待 A 修正后再核。

<a id="b6-comments"></a>
### B6 · 受影响文件与补注

通读 [SceneTransform.cpp](../../../../Engine/Scene/SceneTransform.cpp) 全文及 [Scene 架构](../../../../Docs/Architecture/Scene.md#scene) 更新。复查 [SceneState.hpp](../../../../Engine/Scene/SceneState.hpp)、[层级命令](../../../../Editor/Commands/HierarchyEdit.cpp)、[Scene 计划及重放](../../../../Engine/Scene/Scene.cpp)、[子树事务](../../../../Engine/Scene/SceneTransactions.cpp)、[编辑历史](../../../../Editor/Commands/EditHistory.cpp)、[手柄](../../../../Editor/Viewport/ViewportGizmo.cpp)、[场景读取](../../../../Editor/Session/SceneDocumentRead.cpp)与[保存](../../../../Editor/Session/SceneDocumentWrite.cpp)的直接消费路径。已有说明仍适用。其余 23 份产品及构建输入与 B5 同字节，保留前轮整文件覆盖。

- 更正父轴换算的责任边界。比例成立只生成副本，世界矩阵、绕序和刚体位姿由 ExactReparent 核对。补充绝对值选轴、零向量、原始旋转分量与归一化副本的不同用途。
- 补无旋转的两种四元数编码、沿父链合成时的相对坐标系和停止位置、最终候选的重试范围，区分试算朝向、通用分解约束和最终子树检查。

**L0**　相对 A6 仅上述 cpp 的独立注释行变化，新增 13、移除 10。非注释字节、换行和预处理指令一致，无宏续行及显式行号依赖，断言源码行号可移动。未因补注重建。补注后产品输入 ID 为 `7f919584ee85ac4c9165a08c396a53602827f7921139634f81ee7a2031e9f2ce`，见 `B6/inputs.json` 与 `B6/annotations.diff`。下一轮复查旋转求解及受影响说明。

<a id="b7-comments"></a>
### B7 · 受影响文件与补注

通读 A7 涉及的三份完整第一方文件，核对 [Scene 架构](../../../../Docs/Architecture/Scene.md#scene) 更新。沿[树行与拖放](../../../../Editor/Panels/Hierarchy.cpp)、[会话](../../../../Editor/Session/EditorSession.cpp)、[命令](../../../../Editor/Commands/HierarchyEdit.cpp)、[事务](../../../../Engine/Scene/SceneTransactions.cpp)、[历史](../../../../Editor/Commands/EditHistory.cpp)、[手柄](../../../../Editor/Viewport/ViewportGizmo.cpp)、[读取](../../../../Editor/Session/SceneDocumentRead.cpp)与[保存](../../../../Editor/Session/SceneDocumentWrite.cpp)复查数据传递与失败后的状态。其余 21 份产品及构建输入与 B6 同字节，保留前轮整文件覆盖。

- [Scene.cpp](../../../../Engine/Scene/Scene.cpp)　补计划对已提交节点的借用范围及真正写进变更记录的值。
- [SceneState.hpp](../../../../Engine/Scene/SceneState.hpp)　说明两条父链的生存期、移到根级的空目标、求解失败与环检查的边界。
- [SceneTransform.cpp](../../../../Engine/Scene/SceneTransform.cpp)　补逆基的参考系与平移处理、分支深度、左乘顺序、空指针终止条件、等深比较的限制和试算失败后的求解路径。

**L0**　相对 A7 只增 21 行、移除 7 行独立注释。非注释字节、换行与指令一致，未发现宏续行或显式行号依赖，断言源码行号可移动。未因补注重建产品。补注后产品输入 ID 为 `1f5872fbf78ac6f64d77eb2508c68ef60e4d211b8c527d8e899d4d1f3a1342b3`，见 `B7/inputs.json` 与 `B7/annotations.diff`。

<a id="b8-comments"></a>
### B8 · 受影响文件与补注

通读 A8 改动的两份完整第一方文件，对照 [Scene 架构](../../../../Docs/Architecture/Scene.md#scene) 和[重挂设计](design.md#parent)。沿[树行](../../../../Editor/Panels/Hierarchy.cpp)、[会话](../../../../Editor/Session/EditorSession.cpp)、[命令](../../../../Editor/Commands/HierarchyEdit.cpp)、[计划与重放](../../../../Engine/Scene/Scene.cpp)、[事务](../../../../Engine/Scene/SceneTransactions.cpp)、[历史](../../../../Editor/Commands/EditHistory.cpp)、[手柄](../../../../Editor/Viewport/ViewportGizmo.cpp)及 v1 [读取](../../../../Editor/Session/SceneDocumentRead.cpp)和[保存](../../../../Editor/Session/SceneDocumentWrite.cpp)核对传播、拒绝和持久化。其余 22 份产品及构建输入与 B7 同字节，沿用前轮整文件覆盖和仍适用的说明。

- [SceneState.hpp](../../../../Engine/Scene/SceneState.hpp)　说明临时索引借用两条稳定父链的期限，以及分配异常向调用方传播时场景仍未修改。
- [SceneTransform.cpp](../../../../Engine/Scene/SceneTransform.cpp)　区分等深边界与相对变换求解，补齐有限分量比较、原点参与匹配、两侧边界是否计入、重复键选择、无目标时的处理及试算失败后的顺序。

**L0**　相对 A8 仅新增 11 行、移除 6 行独立注释。非注释行、换行与指令逐字节一致，未发现宏续行或显式行号依赖，断言定位行号可移动。未因补注重建产品。补注后产品输入 ID 为 `8dd12b8be99828e05532ae0cd0763f84c0756cc7dec66ff0fe693a8c8fbf3524`，见 `B8/inputs.json` 及 `B8/annotations.diff`。

<a id="b9-comments"></a>
### B9 · 受影响文件与补注

通读 A9-R2 的完整 [SceneTransform.cpp](../../../../Engine/Scene/SceneTransform.cpp)，对照 [Scene 架构](../../../../Docs/Architecture/Scene.md#scene) 及[设计](design.md#parent)。核对 [SceneState.hpp](../../../../Engine/Scene/SceneState.hpp) 的借用、分配失败约定及[重挂计划与重放](../../../../Engine/Scene/Scene.cpp)、[事务](../../../../Engine/Scene/SceneTransactions.cpp)、[层级](../../../../Editor/Panels/Hierarchy.cpp)、[会话](../../../../Editor/Session/EditorSession.cpp)、[命令](../../../../Editor/Commands/HierarchyEdit.cpp)、[历史](../../../../Editor/Commands/EditHistory.cpp)、[局部字段](../../../../Editor/Panels/ScenePanels.cpp)、[手柄](../../../../Editor/Viewport/ViewportGizmo.cpp)与 v1 [读取](../../../../Editor/Session/SceneDocumentRead.cpp)、[保存](../../../../Editor/Session/SceneDocumentWrite.cpp)时的数据流和失败状态。其余 23 份产品及构建输入与 B8 同字节，保留前轮整文件覆盖。

- [SceneTransform.cpp](../../../../Engine/Scene/SceneTransform.cpp)　说明当前世界值的精度边界、位置残差的换算和停止条件、原点与旋转各自的参考系、两个索引的借用和复制、遇到重复朝向的选择顺序、原汇合处及世界位置的复试条件。区分手柄的局部轴容差与重挂候选的逐值比较。
- **L0**　相对 A9-R2，新增 16 行、移除 11 行独立注释。非注释字节、换行和指令一致，未发现宏续行或显式行号依赖，断言定位行号可移动。未因补注重建产品。补注后产品输入 ID 为 `eb36bff30f399b1bce7cf88c67f38eacd5904b87e4436730a6391ed4bf55afd0`，见 `B9/inputs.json` 与 `B9/annotations.diff`。

<a id="b10-comments"></a>
### B10 · 受影响文件与补注

通读 A10-R2 三份变更的第一方文件，对照 [Scene 架构](../../../../Docs/Architecture/Scene.md#scene)。从[层级拖放](../../../../Editor/Panels/Hierarchy.cpp)经[会话](../../../../Editor/Session/EditorSession.cpp)、[命令](../../../../Editor/Commands/HierarchyEdit.cpp)、[计划和重放](../../../../Engine/Scene/Scene.cpp)追到[历史](../../../../Editor/Commands/EditHistory.cpp)、[手柄](../../../../Editor/Viewport/ViewportGizmo.cpp)与 v1 [保存](../../../../Editor/Session/SceneDocumentWrite.cpp)、[重开](../../../../Editor/Session/SceneDocumentRead.cpp)。其余 21 份产品及构建输入与 B9 一致，沿用原整文件覆盖。

- [SceneState.hpp](../../../../Engine/Scene/SceneState.hpp)　补充米制上限的使用范围和求解失败的含义。
- [SceneTransform.cpp](../../../../Engine/Scene/SceneTransform.cpp)　说明单轴区间、搜索范围、初值与末值、候选替换、分支副本、共同祖先和点积精度边界。
- [SceneTransactions.cpp](../../../../Engine/Scene/SceneTransactions.cpp)　澄清事务比较已传播的世界值，矩阵相等时跳过顶点检查，局部反解由计划承担。
- **L0**　相对候选仅增 22 行、删 9 行独立注释。非注释字节、换行和指令一致，未发现宏续行或显式行号依赖。断言行号可能变化，未因纯注释重建。补注后产品输入 ID 为 `bd792944220579f8d212bf1a37f8232450620b31269115682c91a298b4a1a724`，见 `B10/inputs.json` 和 `B10/annotations.diff`。

<a id="b11-comments"></a>
### B11 · 注释覆盖

通读 [SceneTransform.cpp](../../../../Engine/Scene/SceneTransform.cpp) 与 [SceneState.hpp](../../../../Engine/Scene/SceneState.hpp)，对照 [Scene 架构](../../../../Docs/Architecture/Scene.md#scene)。核对[层级](../../../../Editor/Panels/Hierarchy.cpp)、[会话](../../../../Editor/Session/EditorSession.cpp)、[命令](../../../../Editor/Commands/HierarchyEdit.cpp)、[计划与重放](../../../../Engine/Scene/Scene.cpp)、[事务](../../../../Engine/Scene/SceneTransactions.cpp)、[历史](../../../../Editor/Commands/EditHistory.cpp)、[手柄](../../../../Editor/Viewport/ViewportGizmo.cpp)与 v1 [读取](../../../../Editor/Session/SceneDocumentRead.cpp)和[写入](../../../../Editor/Session/SceneDocumentWrite.cpp)。其余 22 份产品及构建输入与 B10 同字节，保留原整文件覆盖。

- 实现文件纠正中间值搜索和点积补偿的旧说明，补充联合区间的边界、递归预算、借用条件与余量筛选局限。头文件说明两支共用临时路径、分配失败和重放边界。
- L0 核对相对 A11 仅增 19、删 11 行独立注释。非注释字节、换行、指令不变，未发现宏续行或显式行号依赖，断言行号可变化。未因纯注释重建。补注后产品输入 ID `6c7ebc69dedfb89767f27cd0a5dab5c20f658c7f8b13c465fbf1ec2b6f4659e8`，见 `B11/inputs.json` 和 `B11/annotations.diff`。

<a id="b12-comments"></a>
### B12 · 简化后的重挂与提交

通读自 B11 以来改动的四份产品文件。其余 20 份产品和构建输入相同，沿用前轮覆盖。从[层级落点](../../../../Editor/Panels/Hierarchy.cpp)、[会话](../../../../Editor/Session/EditorSession.cpp)、[命令](../../../../Editor/Commands/HierarchyEdit.cpp)追到[历史](../../../../Editor/Commands/EditHistory.cpp)，确认 Scene 成功后才发布 View 和写入历史。另核对[手柄](../../../../Editor/Viewport/ViewportGizmo.cpp)共用的父级逆变换和 [v1 写入](../../../../Editor/Session/SceneDocumentWrite.cpp)与[重开](../../../../Editor/Session/SceneDocumentRead.cpp)对父级 ID、来源及局部值的消费。

- [Scene.cpp](../../../../Engine/Scene/Scene.cpp) 与 [SceneState.hpp](../../../../Engine/Scene/SceneState.hpp) 补明同父无操作、策略随计划传递、候选持有局部值及重放使用已存记录。移除过时的位置搜索表述。
- [SceneTransform.cpp](../../../../Engine/Scene/SceneTransform.cpp) 解释逆基与列长的应用顺序、点和向量的区别、回根仍可能遇到剪切。[SceneTransactions.cpp](../../../../Engine/Scene/SceneTransactions.cpp) 说明各级如何估计平移量、两条路径为何都须检查，以及撤销时如何区分当前记录与候选。

L0 对照 `A12/handoff/`，`B12/annotations.diff` 仅增 12、删 9 行独立说明。其余行逐字节相同，已排查宏、续行、指令、行号依赖和换行差异。实跑程序对应 A12 补注前版本，未因纯说明重编。两项签收共同对应 `B12/inputs.json` 的 35 份输入，补注后产品输入 ID `d5364f7b73f44ad94910cac358be9d601a66fbc1bb4ef9c49bf8406ea7f543bb`。

## B 的验收

### B1 · 首审记录

- 版本与正式问题处置　A1 首审退回，CR-001 至 CR-004 均开放。A 依原编号自检并交新候选。
- 代码正确性与证据　首审未通过。实跑与复用范围见 [B1](#b1)，未签收。
- 注释可读性与未覆盖项　首审补注及 L0 核对完成。整改影响的说明与最终版本待 B 复核，未签收。

<a id="b2-result"></a>
### B2 · 退回整改

- **版本与处置**　[本次核验](#b2)对应 `I01-D02-T02-A2`，以[补注后的输入](#b2-comments)交回 A。CR-003、004 通过。CR-001、002 沿原编号退回，CR-005 新报，无误报撤回。
- **代码正确性未签收**　A 需解决重挂后网格漂移、未显示的手柄取得新捕获、合法 ID 遮掉拒因，复跑原例及上述对照，保留有效回执并登记新候选。
- **注释可读性未签收**　B2 补注与 L0 核对完成。开放项涉及世界误差、手柄呈现和失败提示，待按同一整改候选的实际行为复核。7.2、7.3 及 A 的 8.1、8.2 均保持未勾选。

<a id="b3-result"></a>
### B3 · 退回整改

- **版本与处置**　[本轮复验](#b3)对应 `I01-D02-T02-A3`。CR-002、005 复核通过，CR-003、004 保持通过。无误报撤回，无新增编号。[CR-001](#cr-001) 仍开放。
- **代码正确性未签收**　极小尺度的镜像与纯平移重挂仍能造成明显相对位移并丢失原重做分支。A 沿 CR-001 处理，保留已通过的常规及精确重挂对照，复验后交新候选。
- **注释可读性未签收**　[补注与 L0 核对](#b3-comments)已完成。最终尺度判据及其说明待同版复核。B3 仅新增两处 B 复核勾选，7.2、7.3 和 A 的 8.1、8.2 保持未勾选。

<a id="b4-result"></a>
### B4 · 退回整改

- **版本及正式问题**　[本轮核验](#b4)对应 `I01-D02-T02-A4`，按[补注后输入](#b4-comments)交还。仅 [CR-001](#cr-001) 未关闭。CR-002 至 CR-005 保持通过。无撤回，无新增编号。
- **代码正确性未签收**　原漂移已消除，精确可表示的镜像重挂仍有误拒。A 沿 CR-001 修正并交新候选，保留现有漂移和历史对照。
- **注释可读性未签收**　本轮 L0 已完成。整改后的候选求解及判定说明待同版复核。所有勾选保持不变，7.2、7.3 及 A 的 8.1、8.2 均未勾选。

<a id="b5-result"></a>
### B5 · 退回整改

- **版本与处置**　[本轮复核](#b5)对应 `I01-D02-T02-A5`。按[补注后清单](#b5-comments)交还。仅 [CR-001](#cr-001) 未关闭，剩余 P2。CR-002 至 CR-005 保持通过。无误报撤回，无新增编号。
- **代码正确性未签收**　存在精确局部解时，拖回原父级或把缩放移到新父级仍可能被拒绝。A 沿 CR-001 整改，保留实际世界值及历史分支的检查并复验。
- **注释可读性未签收**　已完成本轮补注与 L0 核对，最终求解路径及说明待同版复核。所有勾选保持原样，7.2、7.3 及 A 的 8.1、8.2 均未勾选。

<a id="b6-result"></a>
### B6 · 退回整改

- **版本与处置**　[本轮复核](#b6)对应 `I01-D02-T02-A6`，按[补注后清单](#b6-comments)交还。保留 [CR-001](#cr-001) 的原 P1 记录，剩余影响 P2。CR-002 至 CR-005 保持通过。无误报撤回，无新增编号。
- **代码正确性未签收**　共同祖先下的两次局部旋转存在精确解，返程及独立单次拖放仍误拒。由 A 沿 CR-001 修正并自检，交回 B 复核。
- **注释可读性未签收**　本轮补注和 L0 核对完成，最终求解路径与说明待同版复核。勾选保持原样，B 的 7.2、7.3 及 A 的 8.1、8.2 均待办。

<a id="b7-result"></a>
### B7 · 退回整改

- **版本与处置**　[本轮复核](#b7)对应 `I01-D02-T02-A7`，按[补注后清单](#b7-comments)交还。保留 [CR-001](#cr-001) 的原 P1 记录，剩余影响 P2。CR-002 至 CR-005 保持通过，无误报撤回，无新增编号。
- **代码正确性未签收**　单位变换的空组只改变父链深度，同一合法重挂仍会误拒。A 沿 [CR-001](#b7-depth) 整改并自检，交回 B 复核。
- **注释可读性未签收**　本轮补注与 L0 核对已完成，最终求解路径与说明待同版复核。勾选保持原样，B 的 7.2、7.3 及 A 的 8.1、8.2 均待办。

<a id="b8-result"></a>
### B8 · 退回整改

- **版本与处置**　[本轮复核](#b8)对应 `I01-D02-T02-A8`，按[补注后清单](#b8-comments)交还。保留 [CR-001](#cr-001) 原 P1 记录，剩余 P2。CR-002 至 CR-005 保持通过。无新增编号，无误报撤回。
- **代码正确性未签收**　原点或缩放不同的两支仍会误拒能同时保持几何与朝向的重挂。A 沿 [CR-001](#b8-origin) 整改并自检，再交 B 复核。
- **注释可读性未签收**　本轮补注与 L0 核对完成，最终求解路径及说明待同版复核。维持现有勾选。B 的 7.2、7.3 及 A 的 8.1、8.2 仍待办。

<a id="b9-result"></a>
### B9 · 退回整改

- **版本与处置**　[本次复核](#b9)对应 `I01-D02-T02-A9-R2`，按[补注后清单](#b9-comments)交还。CR-002 至 CR-005 保持通过。无新增编号，无误报撤回。
- **代码正确性未签收**　[CR-001](#cr-001) 仍有 [P1 局部位移丢失](#b9-shift)和 [P2 合法重挂误拒](#b9-axes)。交 A 沿原编号整改并自检，再交 B 复核。
- **注释可读性未签收**　本轮补注与 L0 核对完成，最终求解路径和说明待同版复核。勾选保持原样，B 的 7.2、7.3 和 A 的 8.1、8.2 均待办。

<a id="b10-result"></a>
### B10 · 退回整改

- **代码正确性未签收**　[本次复核](#b10)对应 `I01-D02-T02-A10-R2`。[CR-001](#cr-001) 仍有 [P1 保存错误位移](#b10-shift)和 [P2 三轴误拒](#b10-axes)。交 A 沿原编号整改并自检。CR-002 至 CR-005 保持通过，无误报撤回，无新增编号。
- **注释可读性未签收**　[本轮补注与 L0 核对](#b10-comments)已完成，待整改后的求解路径与说明同版复核。原勾选不变。B 的 7.2、7.3 和 A 的 8.1、8.2 均待办。

<a id="b11-result"></a>
### B11 · 调整验收后交 A 简化整改

- **代码正确性未签收**　`I01-D02-T02-A11` 已通过上轮原例。[CR-001 当前按 P2 处理](#b11-scope)。A 可通过安全拒绝避免误写，精简求解后按上表自检。CR-002 至 CR-005 保持通过。
- **注释可读性未签收**　[原补注与 L0 核对](#b11-comments)保留，简化后的实现与说明待同版复核。B 的 7.2、7.3 和 A 的 8.1、8.2 保持未勾。
- **交接清单**　本次仅改验收反馈。原 `B11/audit.py` 对应修订前的问题单，原件留在 `B11-scope/before.md`，原实测仍由 `B11/evidence.py` 核验。当前现场用 `python -X utf8 -B build/I01-D02-T02/B11-scope/audit.py` 核对。

<a id="b12-result"></a>
### B12 · 双项签收

2026-12-28 · Agent-B · `I01-D02-T02-A12` 加 [B12 独立注释](#b12-comments)。范围和限制见[本轮复验](#b12)。

- **代码正确性已签收**　CR-001 至 CR-005 全部复核通过，无误报撤回，无新增正式问题。签收覆盖本 T 的层级编辑、显隐与拾取、变换及聚焦输入。
- **注释可读性已签收**　同版流程、调用条件、精度边界、失败状态与消费者说明已核对，无遗留缺口。

只勾本单 CR-001 的 B 项及 [tasks 7.2、7.3](tasks.md#b12)。交 A 核对输入后执行 8.1、8.2。

A 将最终验证记入 change tasks，按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)留存签收记录后复位。
