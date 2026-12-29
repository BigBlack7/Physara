# Code Review

[当前工作](../../../../Docs/Iteration.md#current-stage) · [审查规范](../../../../.agents/skills/physara-review/SKILL.md) · [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) · [调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)

<a id="handoff"></a>
## 本轮交接

| 项目 | 记录 |
|---|---|
| 状态、轮次与下一责任人 | 2026-12-21 · [B3 已签收](#b3-acceptance)，CR-001 至 CR-005 均通过。交 A 最终验证、同步与归档 |
| 完整任务编号、change 与审查边界 | [I01-D01-T03](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01-t03) · [integrate-editor-icons](proposal.md) · [13 项用途与边界](design.md#icon-map) |
| A / B 会话及候选版本 | A1 → 独立 B1 → A2 → B2 → A3 → B3 · `v2.0@5a9991a939501e0bebdf59e9fb1c7e5c86313d32` 加 [A3 工作区输入](#a3)与 [B3 注释及签收清单](#b3) |
| A 建议的审查档位 | **Y · GPT-6.3 Astra · `xhigh`**。P1 涉及初始化、ImGui 借用和托管身份解除。需分别核对原分配反例、首传撤回、后续缩略图和退出，已有探针和真实画面可分项复查 |
| B 实际审查配置 | B1、B2、B3 · Codex 独立会话，GPT-6 系列。具体模型、档位与推理级别待确认 |
| 检查入口、覆盖与限制 | [B3 证据与限制](#b3) · [A3 候选与限制](#a3) · [任务 6.1 续记](tasks.md#a3-checks) · [B2 退回](#b2) · [A2](#a2) · [B1](#b1) · [A1](#a1) · [调度表](../../../../Docs/Iteration/AgentModels.md#review-tier) |

<a id="b3"></a>
### B3 · 2026-12-21 独立复核与签收

**已签收**　[CR-001](#cr-001) 的两个触发点均通过，CR-002 至 CR-005 回归通过，未新增正式问题，无撤回项。[代码正确性与注释可读性](#b3-acceptance)分别签收。交 A 按[任务 8.1](tasks.md#b3-checks)核对实物并完成收尾。

**签收版本**　I01-D01-T03 / `integrate-editor-icons`，基准 `v2.0@5a9991a939501e0bebdf59e9fb1c7e5c86313d32` 加 [A3](#a3) 未提交输入和 B3 注释。补注释前两次运行 `python -X utf8 -B build/I01-D01-T03/A3/manifest.py check`，`A3/handoff.json` SHA-256 为 `7dfb69ede2e9bbb217f92c0a62b9e1a67414127c852437fe68f4273186ad6630`。暂存为空，32 份未暂存、11 份未跟踪。独立对照 B2，确认只改了 `EditorIcons.{hpp,cpp}`、`UiTextures.cpp` 和 A3 列出的四份文档。核对计划、5 份增量、已采纳规格和[架构](../../../../Docs/Architecture/Output.md#imgui-renderer)，确认未改变 T03 的验收范围。

本节与原 CR 下的 B3 路径相对 `build/I01-D01-T03/B3/`。`before/` 留存 A3 输入。**签收清单** `products.json` 包含补注释后 26 份产品与交付输入及 13 张原图，SHA-256 为 `e4e612874253a57bff0cbcee02c7c569208d960a640e3b0f8e4d6acb66a98f82`。`inputs.json` 包含 43 份工作区输入，`evidence.json` 登记 107 份 B3 材料。A 收尾改动前可从仓库根运行 `python -X utf8 -B build/I01-D01-T03/B3/verify.py`。单独核对收尾文档变化，产品或构建输入有变化交回 B 复核。

| 范围 | 实跑、复用与结果 |
|---|---|
| 候选与交付 | `stage.py` 核对程序、库、夹具、包和源码 ZIP 的 3471 个条目，复查 35 份 Assets 的范围、13 张原图与通知、两配置各 438 份搬移文件及 4 份参考输入。复用已核对的 A3 空树双配置构建、缺图拒装、6 组搬移隐藏启动与双端各 6 次固定样本。B3 未重建完整产品 |
| 初始化与提交 | `compile.ps1` 将 B2 原版 `Boundary.cpp` 重链 A3 Release 库。`probe.py memory alloc slots one hold normal` 独立运行 5 组加载及 OpenGL / Vulkan 共 10 组隐藏用例。双端采用核过注入点与摘要的 A3 `DiagnosticProbe.exe`，核对临时身份、字体、上传次数、托管字节与退出。详见 CR-001、002 |
| 实际窗口 | Windows x64，RTX 4080 Laptop，1280×720，96 / 144 DPI。`live.py` 运行 A3 正式 Release `960b7bc3…9db3` 和隔离诊断版各 3 组。`live.log`、`state.jsonl` 与原图核对前台、尺寸、命中与退出，6 组均退出 0。仅改 B3 副本的坏图用例，每组结束核对恢复后的程序与资源 |
| 画面与历史 | 核对 A3 两端原图并重跑 `../A3/compare.ps1` 的 `frame-opengl` 与 `frame-vulkan`。`pixels-gl.log` 和 `pixels-vk.log` 各 112725 个客户区像素与对应 FrameOutput 一致，覆盖菜单、刷新和资产行。A1 / B1 的默认首显、调光重开、视口和 HDR 读回，以及 B2 的截断图和共享解码对照按未变路径保留。历史回执与本轮实跑分列 |

**限制**　故障注入限图集分配、容量、延后与准备取消。缩略图实测正常登记、隐藏再显示和退出，未向无关 ImGui 分配注入故障。未制造真实内存或代号耗尽、驱动故障、迟到作业或旧票据延迟，未测物理释放时刻。选区对照不覆盖完整画面或 EXR 全像素。不作性能结论。真实项目切换、文件夹和场景卡片沿 I02 原计划承接。

**非阻塞观察**　`rows-opengl-keep/confirm.png` 的资产详情显示 `CPU CPU ready`。[AssetPanel.cpp](../../../../Editor/Panels/AssetPanel.cpp) 第 36、315 行重复拼接前缀，已对照基准确认原有文案，状态和选择目标正确。可在后续文案整理时去重。

<a id="a3"></a>
### A3 · 2026-12-21 登记路径整改与自检

**结论**　[B2](#b2) 的 [CR-001](#cr-001) 剩余反例成立。固定图集改由 renderer 直接提供稳定地址，移除了这次 64 B 分配。CR-002 至 CR-005 沿用 B2 通过记录，按受影响路径回归。待 B 复核与双项签收。

**复核入口**　以下路径相对 `build/I01-D01-T03/A3/`。在仓库根先运行 `python -X utf8 -B build/I01-D01-T03/A3/manifest.py check`，再补注释或重建。`handoff.json` 包含基准、工作区文件、差异、原图、库、程序、包、夹具、安装和回执的摘要。另起目录重放，勿覆盖原件。

- 基准与 A2 相同。暂存为空，`git diff HEAD --name-only` 仍为 32 份未暂存，`git ls-files --others --exclude-standard` 仍为 11 份未跟踪。路径见 [A2 清单](#a2)。26 份产品与交付输入中，相对 B2 仅改未跟踪的 [EditorIcons.hpp](../../../../Editor/ImGui/EditorIcons.hpp)、[EditorIcons.cpp](../../../../Editor/ImGui/EditorIcons.cpp) 及未暂存的 [UiTextures.cpp](../../../../Editor/ImGui/UiTextures.cpp)。另更新[输出架构](../../../../Docs/Architecture/Output.md#imgui-renderer)、[设计](design.md)、tasks 和本单。导出后仅这四份文档有差异。未改原图、第三方、主规格或验收边界。
- 改前运行 `../B2/verify.py`，核对 43 份输入、122 份 B2 材料和 392 份 A2 回执。`before/` 保留 B2 交回的全部输入，`history.py docs` 核对 B2 新增的 24 行非空说明、原交接正文和双方勾选。固定 ImGui 的登记顺序说明移到 `Load` 循环前。原 A 自检和 6.1 已勾选，保留原框并续记本次结果。
- 开发版沿用 A2 命令，`--parallel 8`，见 `Release.log` 与 `Debug.log`。`review/bin/` 程序与开发输出一致，`build/lib/` 每配置核对 27 份库，381 个 Shader 包与 A2 相同。Release 程序 SHA-256 为 `960b7bc3b655aec2427c167e5f9ca0024c7dd11a3990bf7ad36387b8c3b79db3`，Debug 为 `9cf54d92deb2054efc6dfc8efd626e9c624d57493572d73c674c0da768c55c62`。Release 41 份资产夹具，Debug 4 份，均核对 13 张程序图。

| 核对路径 | 本轮结果与回执 |
|---|---|
| `compile.ps1` → `checkload.py` | 复制 B2 原版 `Boundary.cpp` 并重链本轮 Release 库。`load-{64,200704,0}/result.log` 三组均正常退出，异常码全零。探针的 `registered` 表示 `Texture() != nullptr`，实际 ImGui 登记看 `user textures`，两者含义见原 CR |
| `probe.ps1`、`diagnose.ps1` → `slots.py`、`live.py` | 隔离副本分别记录上传和会话状态。`slots.log` 双端 8 组通过，满槽时票据 2 先交 108 B 字体更新，票据 4 后腾一槽，主动取消恢复到 262144 B，票据 5 单独确认 200704 B。`interact.log` 对应 `alloc-opengl-ui normal-opengl-ui alloc-vulkan-ui normal-vulkan-ui`。各组 `err.log` 和 `preview2`、`confirm`、`removed`、`tools`、`high` 对照注册、退路、真实预览和退出 |
| `live.py product-opengl product-vulkan frame-opengl frame-vulkan` | Windows x64，正式 Release，1280×720，96 → 144 → 96 DPI。`live.log`、各组 `state.jsonl` 及原图核对菜单、灯、旋转、类型图与实图。`label1`、`icon2`、`preview2`、`confirm`、`removed` 核对从 0 切到 1，加载、反选后点实图仍指向 1，卸载恢复类型图。`compare.ps1 frame-opengl` 与 `frame-vulkan` 各比较同次窗口和 FrameOutput 的菜单、刷新区与资产行 112725 像素，`pixels.log` 各差异 0 |
| `smoke.py` | RTX 4080 Laptop，双端 Debug 隐藏启动和 Release 固定场景通过。`smoke.log` 中 OpenGL 票据 282–287，Vulkan 311–316。各 6 样本，Forward、AA None、12 绘制项、3 灯、叠加开启，显示与渲染均为 602×601，图像矩形 `[0,75,602,451]` |
| `zip.py z`、`install.py z configure Release Debug`、`hidden.py` | 独立索引树 `ba7758580b75a4aea073ed69080f396578093c76`，`z/Physara-source.zip` 摘要 `7232e524ca74ff0b2848f0185a79cb9f753fd3c619e178bab90cd49d1ed1178b`，3471 条目、35 份 Assets。空树静态 CRT 重建，Release 缺 rotation 拒装。`z/{Release,Debug}.json` 核对搬移后每配置 438 文件。`hidden.log` 从无关目录以默认、OpenGL、Vulkan 启动两配置，6 次退出 0 |

**注释留存**　B1 对原登记和注销的四行说明随旧路径移出或改写，原件见 `before/Editor/ImGui/EditorIcons.{cpp,hpp}`。当前 `Load` 和 `Texture` 说明借用与首传，类说明记录先结束借用和托管身份、再释放像素。保留以下旧注释供复核对照。

```cpp
// 两档像素写完才登记稳定地址. 注册使帧能枚举该请求, 首次上传由可见命令触发.
// renderer 已结束待确认批次并解除托管身份. 在成员释放像素前移除上下文中的地址.
/// @note 窗口标志独立设置. 没有可用的控件图时不注册图集.
/// @brief 借出已注册的元数据供本轮准备匹配命令. 返回非空不保证已有可采样的 GPU 纹理.
```

**交接检查**　候选清单登记 323 份材料，产品差异 3 份、说明与记录 4 份。当前 change 与全量严格校验通过，共 58/58。`links.py` 核对 18 份文档、483 条相对链接及 251 处锚点引用，无错误。暂存与未暂存差异检查通过，未跟踪文件另核对摘要和行尾。

**限制**　故障注入仅在探针内。没有模拟整个系统缺内存或向无关 ImGui 分配注入失败。动态缩略图仍使用原有登记路径，实测正常申请、显示和移除。未重跑 B2 的极窄浮窗及坏 PNG 矩阵，两条路径的布局与解码实现未变。安装版只查隐藏启动，像素对照限上述客户区选区，未重跑视口、HDR 及调光重开，不作性能结论。

<a id="b2"></a>
### B2 · 2026-12-21 独立复核

**退回整改**　[CR-001](#cr-001) 的像素分配已能退回文字，随后首次登记图集仍可触发访问冲突。交 A 沿原 P1 处理。[CR-002](#cr-002) 至 [CR-005](#cr-005) 复核通过，无撤回项。代码正确性与注释可读性均未签收，[任务 7.1](tasks.md#b2-checks) 保持未勾选。

**候选**　核对 I01-D01-T03、T02 前置、活动 change 的设计与 5 份增量、已采纳规格和架构。补注释前两次运行 [A2 清单检查](#a2)，`handoff.json` 的 SHA-256 为 `ec02a530fe3907dbf25b33b3a181d49167409ebc1e977422f9c952922d8aa476`。分支和 HEAD 同 A2，暂存为空，32 份未暂存、11 份未跟踪，26 份产品与交付输入、13 张原图与 392 份 A2 回执一致。对照 B1 核清 10 份产品与构建差异及 4 份文档差异，保留 A1 和 B1 的原始证据。

**复查入口**　下文及各 CR 的 B2 路径相对 `build/I01-D01-T03/B2/`。`before/` 保留 43 份 A2 输入原件，`inputs.json` 记录补注释与回填后的 43 份工作区摘要，`evidence.json` 登记本轮探针与回执。重放请使用新目录，按新候选重链探针，勿覆盖原件。

| 范围 | 本轮实查与复用 |
|---|---|
| 交付与身份 | `stage.py` 独立核对 A2 源码 ZIP 的 3471 条目、35 份 Assets、各产品输入、13 项图标与通知、4 份参考输入，以及两配置各 27 份库和 438 份搬移文件。核对每配置 381 个 Shader 包。复用 A2 空树构建、缺图拒装、6 次搬移隐藏启动和固定场景双端各 6 样本，未重建整个产品 |
| 原生交互 | Windows x64，RTX 4080 Laptop，`live.py` 在隔离副本运行 A2 Release `63f5db37…fabc`。1280×720，96 / 144 DPI，`state.jsonl` 记录每次取图的前台与尺寸。双端复验浮窗、选灯和资产行。每组结束核对程序、图标、夹具及包。受损图首次运行 `rows-opengl-crc/` 因前台检查停止，未采用，另起 `rows-opengl-crc-repeat/` 完成 |
| 画面 | `frame/caption.png` 核对 OpenGL 原生标志。`compare.ps1` 对照 `frame/window.png` 和该次 `FrameOutput`，菜单、刷新区与资产行合计 112725 像素，差异为 0，见 `pixels.log`。Vulkan 像素、首显、调光重开及视口与 HDR 读回保留 A1 / B1 历史对照 |
| 故障与恢复 | `compile.ps1` 将 `Boundary.cpp` 直连 A2 Release 库。`probe.py memory alloc slots one normal` 分进程检查 Load 的两处分配，并用 A2 经核验的 `DiagnosticProbe.exe` 重跑双端 8 组隐藏用例。持续延后画面复用 A2 的 `narrow-vulkan-52-hold/`、`delay-ui/` 及对应日志。正常交互用正式程序 |

**交回检查**　从仓库根执行 `python -X utf8 -B build/I01-D01-T03/B2/verify.py` 核对交回版本。对照 A2 的 26 份产品与交付输入，10 份仅改注释，其余逐字节相同。本单和 tasks 共 113 处链接通过，A 的勾选和此前记录保留。暂存、未暂存差异及未跟踪行尾检查通过。当前 change 和全量 OpenSpec 严格校验通过，合计 58/58。

**限制**　分配拒绝、满槽和取消均为受控触发。未制造系统内存耗尽、代号耗尽、驱动失败、worker 迟到或旧票据延迟，未测实际物理释放时刻，未逐像素核对 EXR。短测不作性能结论。真实换项目、文件夹与场景卡片按 I02 原计划承接。

<a id="a2"></a>
### A2 · 2026-12-21 整改与自检

**交接**　[首审](#b1)五项反例均成立。A 已按 [CR-001](#cr-001)、[002](#cr-002)、[003](#cr-003)、[004](#cr-004)、[005](#cr-005) 修正并复验，逐项证据见原编号。待 B 复核。T02 前置、窗口图标范围和 I02 承接不变。

**候选**　下文及各条 A2 证据相对 `build/I01-D01-T03/A2/`。复核前先在仓库根运行 `python -X utf8 -B build/I01-D01-T03/A2/manifest.py check`，再补注释或重建。`handoff.json` 记录基准、各输入 SHA-256、与 B1 的差异、两套程序、库、资源、夹具及回执。重放请另取目录，勿覆盖原件或在原包上制造缺图。

- 基准同 A1。暂存为空，`git diff HEAD --name-only` 共 32 份未暂存，`git ls-files --others --exclude-standard` 共 11 份未跟踪。相对 [A1 清单](#a1)增加 `Engine/Asset/CMakeLists.txt` 和 `Editor/Panels/PanelUi.{hpp,cpp}`，其余路径及未跟踪范围相同。26 份产品与交付输入，13 张既有原图未改。
- 对照 `../B1/inputs.json` 和上述 3 份基准文件，产品与构建差异为 `Editor/ImGui/{EditorIcons.cpp,EditorIcons.hpp,UiTextures.cpp}`、`Editor/Panels/{Workspace.cpp,AssetPanel.cpp,PanelUi.cpp,PanelUi.hpp}` 和 `Engine/Asset/{AssetManager.hpp,ImageDecode.cpp,CMakeLists.txt}`。另更新输出架构、迭代入口、本单和 tasks。导出后只变更这四份文档。
- 改前已核对 B1 的 40 份输入与 A1 的 428 份回执。`before/` 保留 B1 输入原件及原 PanelUi 两文件，`b1.json` 登记 B1 的 72 份检查材料。B 新增的 42 行非空说明中有 41 行保留原文，解码处将“此处不核对 CRC”限定为“项目资产不核对 CRC”，原单图额度说明跟随入口移动。B1 的结论和复核栏留给 B。

**构建与回归**　开发版沿用 A1 构建命令，`release.log`、`debug.log` 与 `review/` 对照。每配置 27 份库和 381 个包。Release 程序 SHA-256 为 `63f5db3762360165e67f16aaa3a2000438f7814756c26c555dc82ab5c844fabc`，Debug 为 `168b68d71fe8104343983a9333f6ea4a3e3c4e81059a668a10d1a33164aa22c0`。Release 保留 28 份 A1 夹具，加项目同名干扰 13 份，工作目录也有 13 份。Debug 使用 4 份参考资源。

| 入口 | A2 实跑与证据 |
|---|---|
| `probe.ps1`、`slots.py`、`diagnose.ps1`、`diagnose.py` | 在隔离副本给 [UI 纹理](../../../../Editor/ImGui/UiTextures.cpp)增加分配、占槽、撤回及延后探针。`PickProbe.exe` 链接本轮 Release 对象。`DiagnosticProbe.exe` 另在 [Load 返回处](../../../../Editor/ImGui/UiRenderer.cpp)读取诊断和可用位。`slots.log`、`diagnose.log` 与各组 `err.log` 对照。正常窗口用正式程序 |
| `replay.py review`、`more.py review`、`scaled2.py review` | Windows x64，1280×720 实际客户区，96 / 144 DPI。`normal-test.log` 对应 `normal narrow-vulkan-76-ok narrow-opengl-52-ok`，`pump.log` 对应 `allocation delayed narrow-vulkan-52-hold`，`loss.log` 对应 `narrow-vulkan-76-missing corrupt truncated clean`。仅在 `review` 副本短暂替换或移开图标，每组恢复并验摘要。`state.jsonl` 留存前台、矩形及 DPI。另用 `contrast.ps1` 直连正式 Release 库对照解码 |
| `smoke.py`、`smoke.log` | RTX 4080 Laptop，OpenGL / Vulkan 的 Debug 隐藏启动及 Release ForwardReference 固定输入通过。各 6 样本，票据 227–232 和 259–264，Forward、AA None、12 绘制项、3 灯、叠加开启，显示与渲染均为 602×601，图像矩形 `[0,75,602,451]`，正常退出 |
| `zip.py z`、`install.py z configure Release Debug`、`hidden.py` | 独立索引树 `6c3368cb04e2cc196a71b41307c7fa2610e9e07c`，`z/Physara-source.zip` 摘要 `4a2da7e41c19655653da49ef11d087fa9ed738b38a598317bf8e81caff969459`，3471 条目、35 份 Assets。解压空树重建静态 CRT 两配置，Release 缺 rotation 时拒装，恢复后两份搬移安装各 438 文件，含 13 图、381 包和 4 份参考输入。`z/{Release,Debug}.json` 逐项对应 `z/移动 副本 <配置>`。无关目录启动默认及双后端共 6 次均退出 0、标准错误为空，复核安装清单 |

**交接检查**　当前 change 严格校验通过，全量严格校验 58/58。`links.py` 核对 18 份文档、447 条相对链接和 226 处锚点引用，无失效项。暂存和未暂存差异检查通过，未跟踪文件另由清单核对。仅 A 6.1 和五项 A 自检新增勾选。

**限制**　分配失败、满槽、取消及持续延后由探针构造，未耗尽系统内存或实际跑满代号。分配失败窗口的日志只拷贝最近 256 条，告警次数取初始化诊断快照。`asset150/` 面板未展开，`scaled/` 点击偏离目标，`normal-ui/rows150.png` 未命中过滤框，150% 命中以 `scaled2/` 为准。搬移版本轮只重跑隐藏启动，真实交互用开发版及标明的探针。A1、B1 的首显、读回像素和调光重开保留作历史对照，未在 A2 重跑。未注入驱动错误、迟到作业和延迟退休，短测不评价性能。

<a id="a1"></a>
### A1 · 2026-12-21 首次交审

**范围**　T02 已归档并进入本次基准。维护者指定标志只用在运行中的窗口，保留系统外框，无 exe 图标。工作区使用另外 12 张。文件夹与场景卡片由 I02-D01-T02 验收。无新快捷键、项目选择、视口内图元或拾取变更。

**工作区**　暂存为空。29 份未暂存，11 份未跟踪。`git diff HEAD` 配合 `git ls-files --others --exclude-standard` 核对，13 张 PNG 是既有输入，无原图变更。

- 未暂存的 21 份产品与交付输入为 `Assets/.gitattributes`、`Editor/CMakeLists.txt`、`Editor/ImGui/{UiRenderer,UiTextures}.{hpp,cpp}`、`Editor/Panels/{AssetPanel,ScenePanels,Workspace}.cpp`、`Editor/Panels/{ScenePanels,Workspace}.hpp`、`Editor/Session/EditorSession.cpp`、`Editor/Session/UiFrame.hpp`、`Engine/Asset/{AssetManager.hpp,ImageDecode.cpp}`、`Platform/DeviceHost.{hpp,cpp}`、`Runtime/{CMakeLists.txt,Main.cpp,Runtime.md,RuntimeNotices.md}`。
- 未暂存文档另有 `Assets/README.md`、`Docs/Architecture/{Output,Scene}.md`、`Docs/Build.md`、`Docs/Performance/OpenGLQualityCostBaseline.md`、`Docs/Iteration.md`、I01 活动计划和本单。未跟踪输入为 `Editor/ImGui/EditorIcons.{hpp,cpp}` 与本 change 下元数据、提案、设计、任务及 5 份增量。主规格未改。
- 下文路径相对 `build/I01-D01-T03/`。从仓库根运行 `python -X utf8 -B build/I01-D01-T03/manifest.py check`，须在补注释和重建前执行。`handoff.json` 记录基准、工作区字节、23 份产品与交付输入、原图、程序、库、包、夹具、安装、源码 ZIP 和回执。勿覆盖原件。`review/` 为开发交审版，`z/移动 副本 Release` 和 `z/移动 副本 Debug` 为安装版。`trial/`、`final/` 属于中间探索。
- 开发版以 `cmake --build build --config Release --target Physara --parallel 6 -- /nr:false /v:minimal` 构建，Debug 同理。`review-Release.log`、`review-Debug.log` 对应程序。SHA-256 分别为 `1a250688381dcdc11bd51cac68ce96f46d3659bade319706bfd6d8ee19c20499` 和 `72d458d9ae7e60c2034d1523701b0f2965978a8a3396b3846997893fec917a7a`。两配置各 27 份库、381 个包。安装版程序各自摘要见 `z/Release.json`、`z/Debug.json`。

| 风险与直接消费者 | 自检与复查入口 |
|---|---|
| [原图授权](../../../../Assets/README.md#distribution) → [部署](../../../../Runtime/CMakeLists.txt) → [产品装配](../../../../Runtime/Main.cpp) | `source.json`、`cma.py`、`zip.py`、`align.py`、`package.py` 和 `resume.py`。`candidate/snapshot.json` 对应独立索引树 `0595c231c8ac7b05539b97b40900127582f4e800`。构建从初版 ZIP 解压的 `z/s` 空树启动，Editor 首次编译前从候选 ZIP 同步 `Workspace.cpp` 和 `EditorIcons.cpp`，`align.log` 逐项核对 3471 个归档条目。此后只有说明、迭代记录、任务和本单调整，交付输入不变 |
| [窗口宿主](../../../../Platform/DeviceHost.cpp)和[图标加载](../../../../Editor/ImGui/EditorIcons.cpp) | `native.py`、`hidden.py`、`installed.py`、`portable.py` 分别查首显再还原、隐藏启动、物理受光编辑与重开。`check-*/` 的 `state.jsonl` 和 `caption.png` 核对实际窗口。`edge.py damaged damage` 对照 `broken/`、`fixed/` 及同名文件干扰。图标警告见 `broken/diagnostic.png` |
| [图集](../../../../Editor/ImGui/EditorIcons.hpp) → [UI 规划](../../../../Editor/ImGui/UiTextures.cpp)与[图执行](../../../../Editor/ImGui/UiRenderer.cpp) | `probe.ps1` 从产品源码生成观测副本并链接 Release 对象。`edge.py review probe` 在 `probe-{opengl,vulkan}/err.log` 记录颜色、解码、裁剪、限额、准备取消及重新提交。注入只限探针，不用它证明正常画面。重点核对首用前身份、撤回、采样导出和退出顺序 |
| [工作区](../../../../Editor/Panels/Workspace.cpp)、[树](../../../../Editor/Panels/ScenePanels.cpp)、[资产](../../../../Editor/Panels/AssetPanel.cpp) | `verifyui.py review opengl <新目录>`，Vulkan 同理。`review-gl/`、`review-vk/` 核对菜单、导航帮助、灯、当前工具与展开项、切屏和窄窗。`deep/`、`asset-check/`、`focus-check/`、`pick-source/` 分别对应 `edge.py review tree`、`asset.py`、`focus.py`、`stale.py`。复查 AssetThumbnails 的版本及取消、ActionRouter 归属、EditorSession 的图像匹配 |
| [窗口与离屏来源](../../../../Runtime/ScreenshotReadbacks.cpp) | `pixels.ps1` 对照客户区、FrameOutput 和 ViewOutput。`installed-{gl,vk}/Physara/Screenshots/` 各有两份 FrameOutput、一份视口 PNG 和一份 EXR。`manifest.py` 核对尺寸、灯值、模型及环境路径、18 个实体和两配置安装原件。`smoke.py` 核对双端启动和 6 样本固定输入 |

**复验注意**　原生脚本使用独立用户设置与可写副本。请在新目录重放，先核对设备、缩放、布局和焦点。改前路线来自 T02。首轮编译遇到面板声明尚未同步，完整候选重建通过。原始导出清单首次按系统编码读取失败，改用 UTF-8。工作区与 ZIP 文本换行不同，安装通知按解压原件比较，正文另按统一换行复查。缺项负例见 `z/missing.log`。

**证据边界**　首次抓取最大化前台失败，首显与恢复以 `native.py` 的 `check-*/` 为准。`review-gl` 和 `review-vk` 切换相机后收到未保存确认，脚本等待超时，`finish.py` 核实进程及窗口后放弃临时修改，`ended8808.log` 和 `ended30920.log` 均退出 0。窄窗第一次卸载点击未中，实际卸载证据用 `asset-check/{unload,restored}.png`。受光准备中的早图不用于调光对比。换项目只用不同副本和同名干扰文件对照。没有强制 worker 迟到、驱动失败或旧票据延迟，未测物理释放时刻，短测不评价性能。

<a id="b1"></a>
### B1 · 2026-12-21 独立首审

**结论**　A1 未通过。1 项 P1、4 项 P2 均待 A 整改和自检。仅完成[任务 5.1](tasks.md#b1-checks)。下列路径相对 `build/I01-D01-T03/`，行号按 B1 补注释后的工作区。

**候选**　已核对 T02 归档、当前计划、5 份增量、已采纳规格、架构与直接消费者。补注释前两次运行 `python -X utf8 -B build/I01-D01-T03/manifest.py check`。分支和 HEAD 与 A1 相同，暂存为空，29 份未暂存、11 份未跟踪、23 份产品与交付输入、13 张原图和 428 份回执一致。`handoff.json` 的 SHA-256 为 `09813a2b073bd1d221b79dce348aad2d9a4aab70a79868bbbbb9b9c767af159f`。原件未覆盖，`B1/before/` 留存 A1 产品与交付输入。首审后的工作区另见 `B1/inputs.json`，含 B 的注释、本单和任务勾选。

| 范围 | 本次检查与证据 |
|---|---|
| 程序与安装 | `B1/check.py stage` 独立核对源码 ZIP 中 35 份 Assets 文件、13 个指定图标与离线通知逐行摘要、4 份原始参考输入、两配置各 27 份库和 438 个安装文件。两配置各 381 个开发包经清单核对。复用 A1 空树构建，核对同步 3471 个条目、增量、缺源件和缺安装输出记录。未重新编译整个产品 |
| 真实窗口 | Windows x64，Release 开发程序摘要 `1a250688…0499`，隔离目录、夹具与用户设置。`B1/interact.py B1 ordinary opengl normal-ui` 实点 Open Scene 图标、取消、Ctrl+O、灯图标、变换与资产行。1280×720 从 96 → 144 → 96 DPI，两个原生图标句柄跨屏保持，点选 96 lux 方向灯与 16 cd 点灯，旋转手柄、F11 提示和菜单勾选可见。Vulkan 与 OpenGL 另查浮窗和缺图，见 CR-003。各轮正常退出 |
| 搬移与隐藏 | `B1/hidden.py` 从清单重新复制两份独立安装到带中文和空格的路径，从含同名坏图的无关目录运行 `--hidden --poll-limit=24`。Release Vulkan 183 次和 Debug OpenGL 231 次窗口观察均为 1280×720、96 DPI、不可见且未最大化，各自保持同一窗口并退出 0。默认首显和还原复用 `check-*/`，改标题分别核对 `review-gl/renamed.png`、`installed-vk/title.png`。`review-vk/renamed.png` 仍显示原名，未用它证明改名 |
| 内容与截图 | 核对 `deep/`、`asset-check/`、`broken/`、导航帮助、安装后调光与重开及读回来源。重跑 `pixels.ps1`，`B1/pixels.log` 两端共 18 处窗口与 FrameOutput 选区均无差异。受光点 RGB 从 (27,49,56) 到 (19,36,40)，自发光对照不变。ViewOutput 602×601，SceneHDR 数据窗口 602×451。主视口、叠加与读回分别追到 `Runtime/Frame.cpp`、`ScreenshotReadbacks.cpp` 和 `EditorSession::MatchImage` |
| 图集与执行 | 核对 `probe.ps1` 及双端原始回执，颜色样本 (188,0,188,128)，全裁剪未首传，字节不足延后，取消撤回，票据 4 首传 200704 B，加入内容预览后托管 471040 B。复用 RTX 4080 Laptop 双端各 6 份固定输入样本。另做分配和注册槽对照，见 CR-001、002。探针与正式画面分开取证 |

**限制**　安装启动仅对上表两组重新观测隐藏状态。默认最大化、其余配置、调光重开、深树、卸载、旧图拾取和采样用匹配的 A1 回执及代码核对。未强制原生图标设置失败、真实系统内存耗尽、worker 迟到、驱动故障或延迟旧票据，未测物理释放时刻或逐像素核对 EXR。短程记录不作性能结论。项目切换及文件夹、场景卡片按计划留给 I02。

<a id="问题与整改"></a>
## 审查发现与整改

<a id="cr-001"></a>
### CR-001 [P1] 可选图集分配失败会在初始化时访问空指针

- **位置与依据**　[EditorIcons.cpp](../../../../Editor/ImGui/EditorIcons.cpp) `Load` 第 210 行，[固定 ImGui](../../../../ThirdParty/imgui/imgui_draw.cpp) 第 3722–3734 行。[设计第 3 节](design.md)要求检查分配结果，整体装饰不可用时保留原控件。
- **触发与影响**　第一张控件图解码成功，随后 448×112×4 的像素分配返回空。`ImTextureData::Create` 仅断言非空，随即在返回前执行 `memset`。`ReadIcon` 的异常边界不覆盖这一步。可选装饰会中断启动，调用后补判空也来不及。
- **证据**　`B1/allocate.ps1` 将独立 CPU 用例链接到候选 Release `imgui.lib`，按产品格式和尺寸调用同一接口。正常分配 200704 B，单独拒绝该大小后捕获访问冲突 `C0000005`，见 `B1/allocate.log`。这是库调用对照，未让正式编辑器耗尽系统内存。
- **修正与复验**　为可选像素提供能在清零和写入前处理分配失败的路径，保持分配与释放配对。失败有界报告，不发布半成品、可用位或注册，基础 UI 仍可工作。用受控失败验证修后的产品接入、文字与退出，再恢复分配核对正常图集。保留基础字体自身的失败合同。
- [x] A 已整改并自检
- A 修正与证据　[A2](#a2) · `AllocateAtlas` 先检查 ImGui 分配，再清零并设置整图元数据，析构沿用 ImGui 的释放路径。`record-alloc-{opengl,vulkan}/err.log` 仅拒绝 200704 B，两端各 1 条警告，注册 0、可用位 0。`alloc-*/` 无图集上传。`alloc-gl/` 和 `alloc-ui/` 实点文字菜单、资产及 Rotate，窗口标志保留，正常退出。恢复后 `record-normal-*/` 为 0 警告、1 注册、12 角色，`normal-*/` 首传一次。
- [x] B 已复核通过
- B 复核、回归与注释结论　[B2](#b2) **未通过，沿原 P1 退回**。`load-200704/result.log` 仅拒绝像素分配，1 条告警、0 注册、0 可用角色，无访问冲突。`alloc-{opengl,vulkan}/result.log` 均保留字体且无图集上传。`load-0/result.log` 正常时登记 1 份、12 个角色，析构释放一次。
- **剩余反例**　[UiRenderer::Create](../../../../Editor/ImGui/UiRenderer.cpp) 540–547 行在默认字体之后、首帧之前调用 [EditorIcons::Load](../../../../Editor/ImGui/EditorIcons.cpp)（A2 第 229–248 行，B2 注册在第 249 行）。此时还没有缩略图，`UserTextures` 为空。沿[设计第 3、4 节](design.md)，可选图集登记失败也须保住基础控件。让 200704 B 成功，仅拒绝紧接着的 64 B。`load-64/result.log` 记录 `exception=C0000005 user textures 0/8 registered=0 roles=12`。访问冲突发生在 Load 返回前，启动不能正常转入文字路径。异常由独立探针拦截，未对正式程序施加内存压力。
- **原因**　[固定 ImGui](../../../../ThirdParty/imgui/imgui.cpp) 9865–9870 行先加引用再追加地址。[ImVector](../../../../ThirdParty/imgui/imgui.h) 2381、2385、2389 行首次扩至 8 个指针，x64 需 64 B。分配返回空后容量已写为 8，`push_back` 随即向空地址复制。此处分配由本次可选图集首次注册引入，发生在 CR-002 的 GPU 身份规划之前。注册返回后再判空已来不及。
- **交 A 修正与复验**　在可选图集入口安全处理或避免这次扩容。失败时有界告警，清除不可用角色，不留下无效列表、引用或纹理身份，保持文字、字体及后续缩略图可用。用新候选在新目录重链 `Boundary.cpp`，配齐 `Resources/Editor` 原图，运行 `.\Boundary.exe 64 .\Resources\Editor`，首参数换成 `0`、`200704` 分别对照正常与拒绝像素。逐组检查异常码与角色数，脚本结束不代表反例已通过。若调整登记方式，按实际分配点注入或证明已移除该次分配。核对后续缩略图注册、首帧、退出及恢复重启。已补初始纹理状态与注册顺序，整改后复读失败分支。
- A 本轮补充与证据　[A3](#a3) · 确认 B2 的访问冲突来自首次追加指针。固定图集无局部更新和 ImGui 销毁队列需求，`UiRenderer::Prepare` 直接传稳定地址，`PlanUploads` 在字体及缩略图后单独准入。由 `Finish` 确认或撤回，`Detach` 解除托管身份，成员析构配对释放像素。B2 原探针重链后，`load-64` 与 `load-0` 均只申请 200704 B，64 B 拒绝点未再触发，`UserTextures` 始终 0/0、12 角色、像素释放一次。`load-200704` 拒绝像素时 1 警告、0 角色、无图集，三组均无异常。双端 `alloc-*-ui` 与 `normal-*-ui` 首票据只交字体，前者保留文字，后者票据 2 确认图集且跨屏不重传。实点 `Small sample 1.png` 后用户列表从 0/0 到 1/8，64×64 缩略图可选，卸载回到 0/8。退出时列表长度、图集引用和逻辑身份均为 0。
- B3 复核　通过并关闭。[B3](#b3) 的 `load-64` 和 `load-0` 均只有 1 次 200704 B 申请，64 B 拒绝点未触发，异常码为 0，12 角色可用，析构释放一次。探针的 `registered=1` 仅指 `Texture()` 非空，`UserTextures` 始终为 0/0。`load-200704` 实际拒绝 1 次，告警 1 次、0 角色、无图集。`load-empty` 全缺时不分配，`load-last` 仅末张有效时生成 1 个角色。`rows-vulkan-alloc` 与 `rows-opengl-keep` 分别在无图集和有图集时显示真实预览，最后一次登记为 1/8，保持可见直接关闭，两端 `detach user=0`、`refs=0 id=0`。核对取消、清理缩略图、解除托管和释放像素的顺序，已补说明。

<a id="cr-002"></a>
### CR-002 [P2] 纹理注册槽用尽时，首次图标上传连带取消字体更新

- **位置与依据**　[UiTextures.cpp](../../../../Editor/ImGui/UiTextures.cpp) 第 84–93、201–211、329–334 行，[UiRenderer.cpp](../../../../Editor/ImGui/UiRenderer.cpp) `Prepare`，[Runtime/Frame.cpp](../../../../Runtime/Frame.cpp) 第 1531–1560 行。[上传中断场景](specs/editor-ui-rendering/spec.md)与[合成合同](../../../../Docs/Architecture/Output.md#imgui-renderer)要求额度不足时只略过装饰。
- **触发与影响**　两个 View 角色和已确认字体占 3 槽，另有 61 个有效驻留别名。字节余量充足，但 64 槽已满。`PlanUploads` 仍安排创建图集，`PrepareUploads` 在 `Register` 失败后退回整批。只要不腾出槽，首用持续重试，连不需新身份的 108 B 字体更新也无法提交。
- **证据**　`B1/slots.ps1` 在候选副本中用 `RegisterResident` 登记已接受纹理的只读别名，沿用真实容量、准备与提交路径。`B1/check.py probe` 双端 `B1/normal-*/err.log` 均连续三次出现 `capacity exhausted: 200704`、空回执和字体待更新。释放一个别名后票据 2 接受 200812 B。`B1/noicons-*/err.log` 对照保持满槽，票据 2 正常接受 108 B。该压力由探针构造，普通面板操作未自然占满注册表。
- **修正与复验**　可选图集首用须计入普通创建之后剩余的身份容量。无槽时跳过图标命令，保留像素待重试，普通请求本身不合法时仍应报告。分别以满槽及空一槽实跑，核对字体能先获有效票据，释放槽后图集只确认一次，取消后无泄漏。复验探针须按轮次主动释放槽，不能再依靠发生三次取消。
- [x] A 已整改并自检
- A 修正与证据　[A2](#a2) · `PlanUploads` 在普通请求后扣除待创建数，注册槽或代号不足只推迟图标。`slots-{opengl,vulkan}/err.log` 以 61 个别名占满 64 槽，普通超额登记仍失败，票据 2 接受字体 108 B，票据 2–4 延后装饰。第 4 次后主动释放一槽，试准备再取消，身份、像素和状态恢复，托管仍为 262144 B。票据 5 仅确认一次 200704 B，托管 462848 B。`one-*/` 留一槽及正常对照均在票据 2 接受 200812 B。
- [x] B 已复核通过
- B 复核、回归与注释结论　[B2](#b2) 通过。`slots-{opengl,vulkan}/result.log` 均在 61 个别名占满余槽后拒绝额外普通登记。票据 2 接受字体 108 B，2–4 延后图标。主动腾出一槽后试准备再取消，临时身份清零，托管保持 262144 B。票据 5 单独接受图集 200704 B，托管 462848 B，随后无重传。`one-*/` 与 `normal-*/` 在票据 2 各接受 200812 B。复读普通创建与更新的计数、代号边界及几何跳过，补齐延后条件。
- B3 复核　回归通过。`slots-{opengl,vulkan}/result.log` 各以 61 个别名填满 64 槽，额外登记被拒。票据 2 先交 108 B 字体更新，2–4 延后装饰。腾一槽试准备并取消，身份清零、像素保留，托管回到 262144 B。票据 5 单独确认 200704 B，随后无重传。`one`、`normal` 均在票据 2 合交 200812 B。`hold` 持续延后，退出无残留身份。

<a id="cr-003"></a>
### CR-003 [P2] 窄浮动视口的变换下拉项失去可读名称

- **位置与依据**　[Workspace.cpp](../../../../Editor/Panels/Workspace.cpp) `ChooseOperation` 第 1382–1436 行、`DrawViewport` 第 1453 行。[图标布局](design.md#icon-map)要求极窄时优先保留文字，[输入增量](specs/editor-session-input/spec.md)要求保留英文标签。
- **触发与影响**　在 1280×720、100% 的工作区还原宽 76 或 52 像素的浮动 Viewport，选灯并展开变换框。`Selectable("##tool")` 未把可见文字计入弹层宽度，而手绘项始终给图标留位。76 像素宽时只能看到部分单词，52 像素宽时只剩首字母残片。缺图仍留空槽，悬停展开项也没有完整提示，用户须选完才知道操作。
- **证据**　`B1/interact.py` 的 `narrowlist`，`B1/narrow-vk/choices.png`、`B1/small-gl/choices.png` 与 `B1/missing-vk/choices.png`。后者仅从 B 副本暂移三张变换图。`tip.png` 与 `focus.png` 对照确认选择仍有效。
- **修正与复验**　让展开项按实际字号和最长文案取得足够宽度，空间不足时优先保留可辨英文。按上述宽度在有图、缺图和上传延后时检查三项，覆盖 100% / 150%、键盘、鼠标、禁用与 F11，确认不推动相邻空间框或改变工具语义。
- [x] A 已整改并自检
- A 修正与证据　[A2](#a2) · 弹层按当帧 Rotate 宽度、图槽与边距独立取宽，空间不足或缺图时优先文字，预览保留原宽。`narrow-opengl-52-ok/`、`narrow-vulkan-76-ok/`、`small-missing/`、`narrow-vulkan-76-missing/`、`narrow-vulkan-52-hold/`、`medium-hold/` 核对两档宽度各自的正常、缺三图和持续延后。`disabled` 未展开，`choices`、`popup150` 三项完整。鼠标选 Rotate，跨屏后方向键及回车选 Scale，`tip`、`keyboard`、`focus`、`focus150` 核对提示、焦点、F11 与 World 邻框。
- [x] B 已复核通过
- B 复核、回归与注释结论　[B2](#b2) 通过。`tool-opengl-52-normal/`、`tool-vulkan-76-normal/`、`tool-vulkan-52-missing/` 从 96 → 144 → 96 DPI，`locked` 禁用未展开，`open` 与 `high` 三项英文完整。鼠标选 Rotate，方向键与回车选 Scale，`focus` 中 F11 专注后仍为 Scale / World。极窄收起预览仍裁剪，可悬停读全名。对照 A2 持续延后画面，补充布局留槽与提交时略过装饰的区别。
- B3 复核　回归通过。`tool-opengl-52-normal` 用正式版，`tool-vulkan-76-hold` 用持续延后探针。96 → 144 → 96 DPI，核对 `locked`、`open`、`rotate`、`high`、`focus` 与 `back`。展开三项完整，鼠标选 Rotate，方向键与回车切换至 Scale，F11 下保留 World。缺三图的窄窗对照沿用 B2。

<a id="cr-004"></a>
### CR-004 [P2] 资产主图与同一行的文字使用不同点击范围

- **位置与依据**　[AssetPanel.cpp](../../../../Editor/Panels/AssetPanel.cpp) 第 224–258、359–370 行，[PanelUi.cpp](../../../../Editor/Panels/PanelUi.cpp) `SelectText` 和 [AssetBrowser.cpp](../../../../Editor/Session/AssetBrowser.cpp) `Handle`。[设计第 1 节](design.md#icon-map)要求图文共用布局、悬停与点击判断，[资产增量](specs/editor-asset-browser/spec.md)要求选择及后续操作指向正确来源。
- **触发与影响**　OpenGL 1280×720、100%，Assets 过滤 `Small sample`。先点第一行文字 (120,615)，再点第二行类型图 (40,660)，仍选中 `Small sample 0.png`。点第二行文字 (130,660) 才切到 `1.png`。主图占位为 `Dummy`，可选范围从其右侧开始。图标点击未发出选择意图，随后 Load / Unload 仍以旧选项为目标。
- **证据**　`B1/normal-ui/{label1,icon2,label2}.png`。主图框沿用了旧占位的命中边界，本次新增的类型图仍未纳入行目标。
- **修正与复验**　每行以同一来源身份处理图文的悬停、选择和焦点。切换为真实预览、文字退路或上传延后时保持命中范围、行高和裁剪。按上述顺序实点并核对详情与加载对象，再检查相邻行、过滤、卸载与隐藏，不新增按钮或额外预览请求。
- [x] A 已整改并自检
- A 修正与证据　[A2](#a2) · `SelectText` 从主图原点提交唯一选择行，文字向右留位。图标、匹配预览或类型字绘在同一背景，沿用原来源、裁剪与请求。OpenGL `normal-ui/{label1,icon2,label2,icon1,target2}.png` 按 B 坐标由 0 切至 1 并反选。`loaded`、`preview2`、`detail2`、`unloaded` 证实对 1 加载、点实图重选和卸载。`clear`、`hidden` 核对过滤与收起。`delay-ui/`、`corrupt-ui/` 查延后与文字，Vulkan 144 DPI `scaled2/{label,icon,target}.png` 点可见的第二行图块，详情为 `Small sample 1.png`。
- [x] B 已复核通过
- B 复核、回归与注释结论　[B2](#b2) 通过。`rows-opengl-normal/{label1,icon2,label2}.png` 按原三坐标实点，选中项依次为 0、1、1。加载后反选第一行，再点第二行真实预览，`preview2`、`confirm` 确认 `Small sample 1.png` 已就绪。卸载恢复类型图，清除过滤与隐藏正常。`highrows/details.png` 核对 Vulkan 144 DPI 点 (56,669) 命中 1。坏图文字退路同样可选。核对相机与阴影选择器沿用默认零偏移，补正文偏移、行高与类型提示说明。
- B3 复核　回归通过。正式版 `rows-vulkan-restored` 按原坐标依次点击第一行文字、第二行主图及文字，选择为 0、1、1。加载后反选，再点第二行真实预览，`confirm` 仍为 `Small sample 1.png`，`removed` 卸载后恢复类型图。两个诊断版 `active` 画面与日志另证滚出再显示只上传一次 64×64 预览。

<a id="cr-005"></a>
### CR-005 [P2] 损坏的 PNG 像素数据仍被采纳，未触发单图退路

- **位置与依据**　[EditorIcons.cpp](../../../../Editor/ImGui/EditorIcons.cpp) `ReadIcon` 第 35–68 行，[ImageDecode.cpp](../../../../Engine/Asset/ImageDecode.cpp) `CheckPngProfile`、`DecodeImage`，[固定 stb](../../../../ThirdParty/stb/stb_image.h) 第 4599、5236、5258 行。[损坏资源场景](specs/runtime-lifecycle/spec.md)要求诊断角色和原因，保留文字或类型提示。
- **触发与影响**　`B1/interact.py B1 damaged opengl damaged-gl` 只改 B 副本 `icon_texture.png` 的零基偏移 33934，将该字节异或 `0x02`。IDAT 校验不符，zlib 报 `incorrect data check`，解压内容也已改变。块长与尺寸仍合法，stb 跳过 CRC，加载端只核对解码结果、编码、尺寸和 alpha，受损像素仍进入图集。
- **证据**　`B1/damaged-gl/test.bin` 保留坏样本，`log.png` 过滤 `icon_` 为 0 条，`icons.png` 仍显示类型图。对照 `B1/normal-ui/label1.png`，首行图框右上 (53,602) 到 (59,602) 从 RGB (34,38,43) 变成 (33,63,42)，出现横线。退出已恢复 B 副本并核对原图摘要。
- **修正与复验**　在程序图标读取边界识别这类像素数据损坏，按角色报告一次并仅撤下受损图，保留同名干扰隔离。以原图、此样本、截断图和恢复后重启对照，实查日志、IMG / EXR 文字退路及其它角色。避免无关改变项目资产导入规则。
- [x] A 已整改并自检
- A 修正与证据　[A2](#a2) · 程序图片按块边界校验类型与载荷 CRC，复用私有 miniz。项目共享额度入口保持原规则。`corrupt-ui/` 用 B1 偏移 33934 样本，`truncated-ui/` 去末 8 字节，各只报一次 texture 警告。`log`、`all`、`fallback2`、`menu` 查 IMG / EXR 文字及模型、菜单保留，项目与工作目录的同名好图均未顶替。`clean-ui/` 恢复后警告为 0、图标重现。`contrast.log` 显示原图两个入口的 6290064 B 像素完全相同，坏图的项目入口仍可解码，程序入口拒绝并报 `PNG chunk CRC mismatch`。
- [x] B 已复核通过
- B 复核、回归与注释结论　[B2](#b2) 通过。`rows-opengl-crc-repeat/` 逐字节复用 B1 坏样本，`rows-vulkan-short/` 去掉末 8 字节，各只报一次 texture 警告，IMG / EXR 文字保留，模型图可见。项目与工作目录同名好图未顶替。`rows-opengl-restored/` 重启后无该警告且图标恢复，见各组 `log` 与 `catalog`。重跑 A2 `Contrast.exe`，`contrast.log` 确认原图两入口 6290064 B 像素相同，坏图项目入口仍解码出变化的像素，程序入口按 CRC 拒绝。核对 AssetManager 与 GltfData 的共享额度调用，补程序图片校验范围与解码职责。
- B3 复核　回归通过。`rows-opengl-crc` 在程序副本重放 B1 偏移 33934 的单比特坏样本，`log` 仅 1 条 texture CRC 警告，`catalog` 与 `icon2` 核对 EXR / IMG 文字、模型图和选中行。`rows-vulkan-restored` 恢复后重启，警告为 0，类型图恢复。项目与工作目录同名文件没有替代受损图。

## B 的注释覆盖

| 文件或模块 | 职责与接口合同 | 流程、失败状态与剩余缺口 |
|---|---|---|
| `Editor/ImGui/EditorIcons.{hpp,cpp}` | 补角色次序、宿主线程和上下文、坐标、返回值及稳定地址借用 | 补线性覆盖率、透明边、两档布局、注册和销毁顺序。B2 复读像素分配与坏图退路，补两档可用位、初始元数据与首次扩容。B3 复核移除登记后的首用识别、无图状态与像素释放，补齐地址借用和返回值说明 |
| `Editor/ImGui/UiRenderer.{hpp,cpp}`、`UiTextures.{hpp,cpp}` | 保留准备、图绑定与回执合同，补首用可见性、延后标记和独立绘制命令 | 核对按版本导出、取消、临时身份与退休。B2 补字节、槽与代号不足的延后说明，核对几何跳过和重试。B3 补独立传入约束，明确取消时的像素所有者及退出时清理托管条目的原因 |
| `Editor/Session/{EditorSession.cpp,UiFrame.hpp}` | 补资源路径、借用和场景拾取边界 | 核对创建失败、会话销毁、封存与旧映射拒绝。无新增注释缺口 |
| `Editor/Panels/{Workspace,ScenePanels}.{hpp,cpp}`、`AssetPanel.cpp`、`PanelUi.{hpp,cpp}` | 保留动作表及快照合同，补菜单测量、焦点、树身份和预览含义 | 已追到 ActionRouter、PanelUi、AssetBrowser、AssetThumbnails 及手柄与视口消费者。B2 补弹层留槽、整行命中与文字偏移，核对缺图、延后和预览替换 |
| `Engine/Asset/{AssetManager.hpp,ImageDecode.cpp,CMakeLists.txt}`、`Platform/DeviceHost.{hpp,cpp}` | 补内存解码、额度、PNG 检查范围和原生设置条件 | 核对 GLFW 复制、宿主线程及错误返回。B2 补 CRC 范围与两入口的额度约定，核对 miniz 私有依赖和项目兼容性 |
| `Editor/CMakeLists.txt`、`Runtime/{CMakeLists.txt,Main.cpp,Runtime.md,RuntimeNotices.md}`、`Assets/.gitattributes` | 补私有依赖与配置部署说明，保留装配、许可及逐名导出说明 | 通读交付输入、配套说明与本轮文档，核对 exe 定位、配置隔离、通知与缺项。无新增注释缺口 |

## B 的验收

<a id="b3-acceptance"></a>
**B3 · 2026-12-21 已签收**

- **代码正确性已签收**　以 [B3 签收清单](#b3)为准，覆盖 13 项程序资源、窗口标志、图集生命周期、现有控件与资产预览、双端合成和交付。CR-001 至 CR-005 全部复核通过，无撤回项。验证与复用边界见上表和原编号。
- **注释可读性已签收**　沿用 B1、B2 已核对的未变部分，通读 A3 改动的三个完整产品文件和关联的 `UiTextures.hpp`，复查 UiRenderer、EditorSession、AssetThumbnails 和固定 ImGui。四份文件补齐注释，`verify.py` 逐行对照 A3，确认未改代码、指令、宏或续行。无遗留注释缺口。
- **实际配置与交接**　Codex 独立 B 会话，GPT-6 系列，具体模型、档位及推理级别待确认。已完成 [7.1](tasks.md#b3-checks)，由 A 负责最终验证、同步和归档。

**B2 · 退回整改**

- 版本与正式问题处置　[A2 候选与 B2 复核记录](#b2)对应本次检查。CR-002 至 CR-005 通过，CR-001 仍开放，无误报撤回。由 A 沿原编号继续整改自检。
- **代码正确性未签收**　可选图集首次登记的 64 B 扩容失败仍触发访问冲突。复核下一候选时重点检查初始化、文字路径、后续缩略图登记和退出。其余已通过项按受影响范围回归。
- **注释可读性未签收**　通读本轮变动的 10 份第一方产品与构建文件，补写并核对上表合同。`verify.py` 对照 A2 字节原件检查注释、宏、续行和构建指令。CR-001 修正后仍需核实最终登记与回退语义。

**B1 · 首审记录**

- 版本与正式问题处置　[B1 首审](#b1)未通过。CR-001 至 CR-005 开放，交 A 执行 6.1。尚未复核或签收。
- 代码正确性与证据　正常工作区和部署对照成立。可选资源失败、窄栏文字和资产命中有上述反例，整改后按原编号复验。
- 注释可读性与未覆盖项　首审已通读 23 份产品与交付输入，在 17 份第一方文件中补写注释。`B1/verify.py` 按 A1 字节副本核对差异、宏、续行及构建指令，仅注释和相邻空行变化。复核时再查整改后的接口和失败状态，本轮不作最终签收。

A 将最终验证记入 change tasks，按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)留存签收记录后复位。
