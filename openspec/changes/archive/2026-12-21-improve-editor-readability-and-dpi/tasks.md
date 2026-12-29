# Tasks

## 1. A · 基准与输入范围

- [x] 1.1 实施获授权后，核对 [I01-D01-T02](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01-t02)、[英文验收范围](design.md#scope-decision)、计划衔接与候选基准。沿用 [T01 操作路线](../2026-12-21-establish-default-editor-workspace/tasks.md#a-checks)，核对程序及已有字体来源。使用隔离的 `LOCALAPPDATA` 和可写 [ForwardReference](../../../../Assets/Scenes/ForwardReference.scene.json) 副本，夹具、探针和回执只放 `build/I01-D01-T02/`。
- [x] 1.2 留存改前原生菜单、相近英文名称、窄栏、多轴字段、路径及跨屏表现。记录版本、客户区、帧缓冲与实际缩放，旧截图只供选点参考。在可写副本准备名称仅后缀不同的灯和受支持模型路径，不改参考原件。

## 2. A · 英文文字与现有输入控件

- [x] 2.1 按[文字合成增量](specs/editor-ui-rendering/spec.md)沿用内置字体，核实目标字号的字形清晰度。构建 Debug 与 Release，检查静态会话、产品动态图集、视口提示、基础字体启动及首次上传。确认无需附加字体文件，未改变原有启动失败处理。
- [x] 2.2 在两端通过反复换尺度和并发缩略图检查图集、上传与驻留峰值及退出。核实实际呈现和在途引用，针对发生换代的路径检查取消、未确认内容与完成后退休。复用证据须与本次相关输入和路径一致。
- [x] 2.3 分离标签、原文和稳定身份。在树、详情、相机及阴影选择、标题、路径和日志核对相近英文名称、同名、`##`、`%` 和字面转义。检查可见后缀、缺字退路与实际选取身份，确认原有 UTF-8 数据不被改写。
- [x] 2.4 按[输入增量](specs/editor-session-input/spec.md)实查现有 Assets 和 Log 的英文片段过滤、无结果、类型或级别交集及清除。用标题、过滤和文件框核对粘贴、光标、确认与取消、Delete、Ctrl+Z、F11、模态和失焦恢复。确认无误删、重复动作或把省略文本作为路径提交。层级沿用原有选择入口。

## 3. A · 视觉层次、窄栏与跨屏

- [x] 3.1 从基准样式统一中性面板、正文、辅助值、焦点、间距、警告与错误提示。在高反差背景实开菜单及子菜单，逐项核对遮挡、选中、禁用、键盘焦点和悬停，确认常用操作无需悬停发现。用同尺度改前画面对照。
- [x] 3.2 调整面板宽度、折行和滚动，验证长路径、多轴字段、单位、重置入口、等高列表末项及滚轮归属。对照 1280×720、约 740×430 与恢复，检查底区和左栏收起顺序、所选名称、打开场景、恢复视口、F11 和自定义停靠重启。更新随包操作说明。
- [x] 3.3 分离内容缩放、逻辑命中与像素裁剪。实机往返 100% → 150% → 100%，复查最小化恢复及仅像素比例变化。留存度量和可见落点，对照相邻行、菜单边沿、光标、滚动与有效视口，排除旧图、遮挡、留边误拾取和累计漂移。按实际职责更新[会话](../../../../Docs/Architecture/Scene.md#editor-input)及[合成](../../../../Docs/Architecture/Output.md#imgui-renderer)的长期说明。

## 4. A · 产品联验与交审

- [x] 4.1 在 OpenGL 与 Vulkan 以 1280×720、最大化和两种真实缩放的代表组合复查[试用 10](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)。手动进入 Physical Lighting，不拖面板选灯，将 96 lux 改到 48，观察新受光面，切右页、开 Assets、诊断和菜单。保留原生同尺度图及实际编辑和呈现依据。
- [x] 4.2 在英文样例中选中 `Key Light 01` 和 `Key Light 10`，对照树、详情、模型路径、过滤结果和窗口截图。两端比较原生窗口与对应 `FrameOutput`，确认 `ViewOutput` 无 UI。按合法英文路径另存重开，对照原文、文件与引用。记录试用 21 原中文目标的范围调整，不记为已覆盖。
- [x] 4.3 以[正式入口](../../../../Docs/Build.md#runtime-benchmark)短跑两端固定场景，核对隐藏显式尺寸、采样隔离、实际画布、有效栅格、质量、工作量、UI 叠加与成功呈现。若条件变化，同步[复测说明](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#replay)，保留旧结果，不据此推断性能。
- [x] 4.4 核对差异、链接和严格校验。在[问题单](review-signed.md#handoff)登记基准、候选、相关暂存与未暂存差异、未跟踪输入、消费者、命令、程序和相关资源身份、设备、证据与限制。区分本轮实跑、匹配复用、未覆盖和不适用，缺少必要证明保持待验收。给出 [B 档位及理由](../../../../Docs/Iteration/AgentModels.md#review-tier)，更新迭代入口并交维护者调度。

<a id="a-checks"></a>
### A1 · 2026-12-21 开发自检

基准为 `v2.0@541bdd9`。产品清单、候选和复验入口见[问题单](review-signed.md#a1)。以下均在 Windows x64、VS 2022、RTX 4080 Laptop GPU 上完成。回执路径相对 `build/I01-D01-T02/`。独立测试目录持有可写场景、测试模型、截图和本机布局。未改仓库参考输入、个人配置或系统缩放。

| 范围 | 操作与观察 |
|---|---|
| 1.1–1.2 基准 | `fixtures.py signed` 核对 T01 最终验收的 Release `c730e039…`、381 个包、4 项参考输入。`before.py` 在副本复现菜单透字、资产名在 `##` 处丢后缀、右栏单位被裁、144 DPI 仍沿用小字。最初沙箱并行构建停在文件检查，终止该次构建后使用签收副本作基准，候选在正常 VS 环境重新构建 |
| 2.1–2.2 文字与上传 | [固定 ImGui](../../../../ThirdParty/README.md) 内置 ProggyForever，未增加字库。Debug、Release 均通过，`debugview/` 实际打开场景、相机菜单并切屏。CPU 静态会话在独立像素比 2 时保持 16 的逻辑字号，内容缩放 1.5 时变为 24。双端动态探针观察 512×128 图集，首批 262144 字节，缩略图 8192 字节，首次 24 号更新 126728 字节，托管驻留峰值 270336 字节。每端额外取消 4 次准备，校验未确认的请求、像素、旧身份和驻留量，重新准备后按实际票据确认。重复跨屏不再上传相同内容。切屏未触发物理换代，未注入设备丢失、驱动失败或全新图集的在途替换。基础字体失败退出沿用原有代码路径，核读了 `Runtime/Frame.cpp` 的首次接受检查 |
| 2.3–2.4 身份与输入 | `fields/` 的两个同名行分别进入 Directional 和 Point。相机 `Camera ### 100%`、阴影 `Spot ## 60%` 可核对原文，长名称中的两个未覆盖字符显示不同码点。Assets 输入 `model 1` 得到 10、11、12 后缀，切 Textures 得空集。Log 的 `window presented` 过滤在 Trace 有匹配，Warning 为零。核对清空、Tab 焦点、Delete、Ctrl+Z、F11、Esc、标题 `Review 42` 请求与确认、文件框及模态。实机键鼠配合 WM_CHAR 输入，Ctrl+V 在观测副本从隔离剪贴板回调取固定路径，不读写用户剪贴板 |
| 3.1–3.2 可读性与窄栏 | `fails/` 的负照度和缺文件给出带前缀的错误，旧文档仍在。`narrow/` 拉高底区后滚到资产末行，选择 `model 11`，290 宽的右栏和底部 454 的停靠参考尺寸在另一后端重启后保留。740×430 可打开场景，F11 往返后视口与属性可用。发现底栏缩写晚于左栏折叠后已统一条件，`final-*/scrolled.png` 保留完整灯名，`overrides/` 的 Metallic 从 0 改到 0.5，窄栏点独立一行的 Reset override 后恢复 0 与 Inherited。长数字仍遵循当前精度与输入框滚动方式 |
| 3.3 跨屏 | 双端 96 → 144 → 96 DPI，核对相邻灯、菜单、滚动、最小化恢复和实际 2560×1566 最大化客户区。`stale-*/early.png` 中环境准备期间点击旧色球，选择仍为灯。受光图就绪后同点 (370,311) 才选中 Matte dielectric，另点留边不改选。`final-*/state.jsonl`、`accepted-*/state.jsonl` 登记窗口范围与 DPI |
| 4.1–4.2 试用 10 及英文路线 | `observe.py` 在参考场景等价副本手动选 Physical Lighting，不拖面板选 Key Light 01，将 96 lux 改为 48，切右页、开资产与统计。双端 `FrameOutput` 的 (370,311) 从 RGB (27,49,56) 到 (19,36,40)，自发光点 (550,505) 保持 (247,191,136)。`ViewOutput` 为 602×601，无 UI 和手柄。`accepted-*/before.png` 较早，仍可能显示环境准备时的旧色，照度依据是随后两次真实窗口捕获。菜单打开时另对照原生客户区和第 4 次捕获的菜单、子菜单、选中名称与过滤结果。两端另存含空格的独立文件并重开，`verify.py` 比较 18 项实体身份、父级与名称、模型路径及灯值。按[维护者决定](design.md#scope-decision)取消原中文专项，无中文通过结论 |
| 4.3 固定采样 | `verified.py` 以 `--backend=opengl` 和 `--backend=vulkan` 各跑 `--hidden --width=1280 --height=720 --benchmark-scene=Assets/Scenes/ForwardReference.scene.json --benchmark-warmup=3 --benchmark-samples=6 --benchmark-vsync=1`。Release 各 6 个成功样本，GL 间隔 1、票据 200–205，Vulkan FIFO、票据 236–241。100% 下 display/render 602×601，有效矩形 [0,75,602,451]，Forward、AA None、12 个绘制项、3 盏灯、编辑叠加与正常退出，隔离 ini 未变。Debug 另跑普通隐藏 `--poll-limit=10`，其布局可正常写回。与 T01 实测栅格不同，不推断性能 |

**构建与复用**　从仓库根运行 `cmake --build build --config Release --target Physara --parallel 6 -- /nr:false /v:minimal`，Debug 同命令换配置。`stage.ps1 final Release` 和 Debug 对应命令复制程序、包及参考输入。`final/` 为交审版本。`candidate/` 和 `previous/` 对应上一版 Release `04ddee78…`，仅 `WorkspaceLayout.cpp` 底栏的短标签条件从 44 em 改为复用左栏折叠条件。复用该版未受影响的 `controls/`、`fields/`、`narrow*/`、`smallstart/` 和 `stress-*/` 定向检查。CPU、取消与重试观测使用 `probe.ps1` 链接该版对象和库，产品无测试分支。最终版本重跑两种配置、双端实机切屏、窄窗、实际调灯与文件、窗口截图和固定采样。早期 `bench.log`、`sampling.log` 指向上一版，正式采样只认 `verified.log` 及其匹配的程序摘要。

**4.4 校验**　`git diff --check`、`git diff --cached --check` 和未跟踪输入行尾检查通过。`links.py` 检查 13 份文档的 350 个相对链接、180 个锚点，无断链。单项与全量严格校验通过，1 个 change 与 57 份主规格共 58/58。`accept.ps1` 另核对两端菜单、名称、路径与过滤区域，每端 194658 个像素和对应窗口截图一致。`reset.py` 的初次固定坐标没有命中数值框，材质重置结果以 `overrides.py` 实际命中及 `overrides/` 的前后画面为准。

**交接**　按[审查档位](../../../../Docs/Iteration/AgentModels.md#review-tier)建议 B 用 Y，GPT-6.3 Astra，`xhigh`。重点检查动态字号和命中是否共用当帧度量、原文与标签身份、被裁剪的等高行，以及首次上传和取消后的确认边界。实际调度与结论留给 B。

## 5. B · 独立首审与注释

- [x] 5.1 B 核实候选和实际配置，独立检查英文可读性、输入与路径兼容、图集边界、跨屏误点和实际画面。按[审查规范](../../../../.agents/skills/physara-review/SKILL.md)通读涉及的完整第一方文件与直接消费者，补齐注释，登记覆盖、证据、限制和正式 CR 或无发现结论。

## 6. A · 整改与自检

- [x] 6.1 A 保留 B 的注释及历史证据，按原 CR 编号修正并复查触发场景及受影响回归。无需修改时写明依据，误报交 B 核实。登记候选、差异、结果、限制与复核档位建议，交维护者调度。

<a id="a2-checks"></a>
### A2 · 2026-12-21 整改自检

[A2 候选、各项依据和复核入口](review-signed.md#a2)沿用 `v2.0@541bdd9` 加 B1 注释与本次工作区差异。五项 P2 均成立，A 已按原编号处理，待 B 独立复核。保留 B1 的证据、注释和未通过结论。

- **CR-001、002**　Vulkan 的活动路径框在 96 ↔ 144 DPI 往返后可见首、中、末插入点及原选区，验证两次撤销、打开与取消。OpenGL 同查两种过滤框。16 级父链在默认左栏两种缩放下可展开、收起、选中两盏相邻的灯及滚至末行。极深层级的视觉步长可能小于一个像素，身份与层级关系由原树投影保留。
- **CR-003、004**　贴图槽按宽度折行，核对 416 和 290 宽右栏、第二行点击及相邻槽独立展开。资产区 740×430、144 DPI 下实查未登记、已加载和卸载，宽度变化保留选择，成功卸载按原行为清除选择。订正随包指南中的阴影入口。
- **CR-005**　摘要完整显示。Vulkan 的 `--screen-timing` 实测列表可见和空匹配时刷新，完全剪掉、切页与收起后停止。A1 的普通 Delete 回执不证明清空，改用带扩展标志的 Delete 验证两处过滤及撤销。
- **候选验证**　使用 A1 的构建命令编译 Debug、Release。`build/I01-D01-T02/A2/smoke.py` 实跑 Debug 两端隐藏 10 轮，Release 两端按 4.3 配方各完成 6 个样本。OpenGL 间隔 1，票据 201–206。Vulkan FIFO，票据 232–237。两端 display/render 均为 602×601，有效矩形 [0,75,602,451]，12 个绘制项、3 盏灯、Forward、AA None、叠加开启，固定采样未写入个人布局。短跑仅核对功能。
- **边界与调度**　复用 A1 和 B1 对未改上传合同、图集换代和截图合成的证据及其原有限制。本轮未重新注入上传取消、旧提交延迟或驱动失败。建议 B 维持 Y，GPT-6.3 Astra，`xhigh`，重点检查输入状态寿命、换行后的实际命中及裁剪前后的日志需求。实际调度与签收保留给 B。

<a id="a3-checks"></a>
### A3 · 2026-12-21 CR-005 再整改自检

[交审候选与限制](review-signed.md#a3)沿用 `v2.0@541bdd9` 加 B2 注释和本轮工作区差异。CR-001 至 CR-004 沿用 B2 通过结论。[CR-005 实机对照](review-signed.md#a3-log)确认仅汇总可见时仍需限频请求日志。只改 `DiagnosticsPanels::DrawLog` 的需求判断，保留列表裁剪、过滤与快照失败处理。

- **定向回归**　Windows x64 的 Vulkan Release 从 96 移至 144 DPI。A2 同高度、同查询一直显示 2 条。A3 无需操作便从 2 条变为 0 条，保留量和淘汰量随写入更新。核对过滤焦点、清空与撤销、空匹配、滚到末行，以及只露控件、切页、收起时读取计数不变。
- **构建与运行**　沿用 4.3、4.4 及 A1 构建命令，见 `build/I01-D01-T02/A3/`。Debug 双端隐藏 10 轮正常退出。Release 各完成 6 个样本，OpenGL 间隔 1、票据 219–224，Vulkan FIFO、票据 238–243。两端均为 602×601、有效矩形 [0,75,602,451]、Forward、AA None、12 个绘制项、3 盏灯、叠加开启，固定采样未写入个人布局。仅作功能检查。
- **交审校验**　暂存、未暂存及未跟踪输入的行尾检查通过。13 份文档的 415 个相对链接、219 个锚点无错误。change 单项和全量 OpenSpec 严格校验通过，共 58/58。A3 清单登记 14 份产品输入与 73 项本轮回执，核对 B2 前后保留的注释、历史和勾选。
- **范围**　未注入日志读取失败。未改动的输入、渲染与上传路径保留原验证及限制。建议 B 维持 Y，GPT-6.3 Astra，`xhigh`，复查汇总和列表分别可见时的刷新、完全裁剪时的停读及注释。7.1 待 B。

## 7. B · 复核与签收

- [x] 7.1 B 核对最终输入、全部发现、回归和注释，未通过沿原编号退回。问题关闭或有据撤回且必要证据齐全后，分别签收正确性和可读性，注明实际配置、候选及限制。

## 8. A · 最终验证、同步与归档

- [x] 8.1 A 核对双项签收和实物，产品或构建输入变化交 B 复核。保留签收原件及仅重定位链接的阅读副本。对签收版本执行最终验证与 OpenSpec verify，在此留存实际调度、签收版本、CR 结论、注释覆盖、证据和限制。
- [x] 8.2 A 按已验证范围同步两份增量，核对原有场景和严格校验，避免重复合并。按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)归档，移动后核对工件、链接、活动列表、主规格和全量严格校验，补记结果与 T02 状态。全部成功才按模板复位问题单，失败保留现场。

<a id="final-verify"></a>
### A · 最终验证与 OpenSpec verify · 2026-12-21

**签收与调度**　[I01-D01-T02](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01-t02) 唯一前置 T01 已归档。本项由 `improve-editor-readability-and-dpi` 单独承接。维护者按 A1 → B1 → A2 → B2 → A3 → B3 → A 收尾串行调度。A 建议 B 采用 Y，GPT-6.3 Astra，`xhigh`。B 登记为同一 Codex 会话（GPT-6 系列），具体档位、模型及推理级别未确认。[B3 最终签收](review-signed.md#b3-acceptance)分别确认正确性和 15 份产品文件的注释可读性。五项 P2 均已关闭，无撤回。

**版本与原件**　`v2.0@541bdd9c6362412e2d9eb850df33903d7db0472b` 加 [B3 工作区](review-signed.md#b3)。签收时暂存为空，21 份未暂存、8 份未跟踪。`build/I01-D01-T02/B3/products.json` 的 SHA-256 为 `8c5d395529d82620397f28935b94bc385d63980ec83fb460be3a2f8f2d53f154`。B3 相对 A3 仅替换 `Editor/Diagnostics/Panels.cpp:660` 和 `Panels.hpp:37` 两行独立产品注释，未改可执行语义、宏或行号。保留 A3 正式程序，未重建。

- `build/I01-D01-T02/final-verify/CodeReview.signed.md` 是签收时的逐字节原件，SHA-256 为 `98a643b792a12051a5e742101a0cd6c14343f2082437c1f59d94540461f463ec`。同目录 `before/`、`signed.json` 保存签收输入与 B3 回执摘要。[阅读副本](review-signed.md)仅重定位本地链接。历史路径及各轮勾选保留。
- 留存前运行 `B3/verify.py`，复核 29 份输入及 B3 的 71 张原图状态和逐帧计数。额外核对双配置程序、各 27 份库、381 个包和参考输入。留存后因新增阅读副本，直接再跑 B3 脚本会在原 8 份未跟踪集合断言处停止。`final-verify/audit.py` 以签收快照为基准，单列收尾文档、规格与移动路径，再逐项核对产品、构建实物和回执。其余材料在 `build/I01-D01-T02/`，不参与正式构建。

| Verify 维度 | 核对结果 |
|---|---|
| 完整性 | `spec-driven` 四类工件齐全。`status` 和 `instructions apply` 确认实施及 B 签收 16 项已完成，初查列出 8.1 与 8.2 两项待办。8.1 在本节完成，8.2 依流程须在移动后核对再勾。两份增量共 5 项新增要求、11 个场景，无删除或重命名 |
| 正确性 | 下表逐项核对实现、实际消费者和原始证据。未发现缺失行为或未处理的场景。原生按键、像素对照、观测探针和代码推断各按适用范围使用 |
| 一致性 | 符合[设计取舍](design.md#scope-decision)。平台负责尺度，面板保留原文及稳定身份，`PanelUi` 只服务第一方 Editor，图内上传沿用既有所有权与提交协议。检查 `Editor/CMakeLists.txt:11–72`、文件组织和调用关系，未引入新字体、文件协议或测试依赖 |

| 验证范围 | 直接实现与依据 |
|---|---|
| 输入 · 调灯及窄栏滚动 | `Editor/ImGui/GlfwPlatform.cpp:256–316`、`Editor/Panels/PanelUi.cpp:14–56`、`WorkspaceLayout.cpp:359–449`、`PhysicalInspector.cpp:361–405,761–811`。复查试用 10 的 96 → 48 lux、菜单遮挡和两后端截图。B3 复验 CR-002 深树选择和末行、CR-003 G/B 折行命中、CR-004 资产加载和卸载 |
| 输入 · 过滤与文件编辑 | `AssetPanel.cpp:149–216`、`Editor/Diagnostics/Panels.cpp:661–754`、`Runtime/FrameStatistics.cpp:227–252`、`DocumentPanel.cpp:227–290`。CR-001 跨屏插入点、选区、撤销和取消已复验。CR-005 的 [B3 原图和计数](review-signed.md#b3-log)证明只露摘要时 `ticket=518` 从 2 条降到 0 条，隐藏、切页或全裁剪停止读取。清空按扩展 Delete 证据，Ctrl+V 采用隔离回调。两端另存重开核对 18 个实体和模型引用 |
| 输入 · 跨屏与恢复 | `GlfwPlatform.cpp:415–457`、`Editor/Session/EditorSession.cpp:258–294,796–864,1179`、`UiRenderer.cpp:176–206`。复核 96 ↔ 144 DPI、最小化恢复、自定义停靠、相邻命中和旧图拒绝。独立帧缓冲比例变化为 CPU 观测 |
| 合成 · 名称、菜单与缺字 | `PanelUi.cpp:60–104`、`ScenePanels.cpp:76–188`、`GlfwPlatform.cpp:290`、`Runtime/ScreenshotReadbacks.cpp:309–326`。核对相近灯名、百分号、字面井号、码点转义与原值。[A1](#a-checks) 及 [B1](review-signed.md#b1) 的同帧菜单等选区每端 194658 个像素一致，纯视口不含工作区。调灯前桌面早图的 9340 个比较像素中有 1820 个不同，按实际两次 FrameOutput 判断照度变化 |
| 合成 · 往返缩放与上传中断 | `UiRenderer.cpp:521–535,677–747,1193–1206`、`UiTextures.cpp:159–225,290–325,587–615`。复核 A1 的预算与取消、B1 双端探针从 512×128 到 512×256 的换代、取消时身份撤回、重试获接受及后续复用。未把逻辑驻留量当作物理释放时间 |

**本轮实跑**　从签收副本执行 `final-verify/smoke.py`。Windows x64 下 Debug 双端隐藏 10 轮正常退出。Release 按 4.3 配方各 6 个样本，OpenGL 间隔 1、票据 215–220，Vulkan FIFO、票据 232–237。100% 下 1280×720，display/render 均为 602×601，有效矩形 [0,75,602,451]，Forward、AA None、12 个绘制项、3 盏灯、叠加开启，隔离布局未改写。另运行 `verify.py`、`accept.ps1` 与 `A3/readcounts.py` 重新分析已登记的文件、截图和逐帧记录。关键交互沿用对应版本的实机证据，B3 已用 A3 复跑五项 CR。

**限制**　短测只核对功能。未重新操作全部桌面路径、重建安装包、强制延迟旧票据、量测物理释放或注入日志读取及驱动失败。维护者确认英文工作流，保留 UTF-8。原中文试用 21 已取消，未记通过，计划正文待 C 同步。层级搜索和改名仍属 I01-D02-T02。

**规格同步**　核对状态列出的两个增量路径与主规格。原先均未同步，按新增要求各合并一次，保留原 Purpose、全部既有要求、场景和顺序。[editor-session-input](../../../specs/editor-session-input/spec.md) 新增 3 项、6 个场景，场景 32 → 38。[editor-ui-rendering](../../../specs/editor-ui-rendering/spec.md) 新增 2 项、5 个场景，场景 18 → 23。按原文与新增块复算，两份结果均一致，无待合并项。主规格严格校验 57/57，移动时跳过规格合并。

<a id="archive-result"></a>
### 归档结果 · 2026-12-21

- **移动与留存**　归档前 change 单项和全量严格校验通过（58/58）。主规格已经同步，执行 `openspec archive improve-editor-readability-and-dpi --skip-specs --yes --json`，归档为 `openspec/changes/archive/2026-12-21-improve-editor-readability-and-dpi/`。`final-verify/before-move.json` 与 `after-move.json` 核对元数据、提案、设计、两份增量、任务与签收副本共 7 份工件，移动前后字节一致。随后重定位本地链接并补记收尾。归档内[签收阅读副本](review-signed.md#b3-acceptance)按原件重算一致，SHA-256 为 `4cb1739c413b8b0e8d5977eb3360e100e7907f75788acc27c4f2981688de724b`。
- **承接关系**　[计划 T02](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01-t02) 仅此一项 change，试用 10 与 T01 合验，取消的中文专项由 C 同步计划。[T03](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01-t03) 图标接入前置满足，待维护者指定。T04 仍依赖 T03。D01 尚未到整体验收，D02 未启动，I01 留在活动索引。
- **归档后核对**　活动 change 为 0，主规格逐块复算一致，全量严格校验 57/57。相关文档、主规格、归档工件及复位模板共 18 份，506 个本地引用含 277 个锚点，均可解析。Git 暂存和未暂存差异检查、未跟踪文件行尾与输入清单检查通过。8.2 归档时保留未勾，完成上述核对后补勾。OpenSpec verify 最终复查 18/18，5 项要求及 11 个场景均有实现与验证依据，无未解决的阻塞项、警告或建议。完成复核后按模板复位实时问题单，签收记录以上述副本为准。
