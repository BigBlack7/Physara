# Tasks

## 1. A · 核对范围与程序资源

- [x] 1.1 获实施授权后复核 [I01-D01-T03](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01-t03)、T02 归档、实际基准与[图标落点](design.md#icon-map)。对照授权清单逐张记录原图、尺寸和摘要。复用 [T02 路线](../2026-12-21-improve-editor-readability-and-dpi/tasks.md#final-verify)前核对夹具及环境，记录改前窗口、菜单、树与占位，旧图不能证明本次结果。临时输入、脚本和回执只放 `build/I01-D01-T03/`。
- [x] 1.2 按[交付增量](specs/project-baseline/spec.md)逐名维护源码导出与配置专属部署、安装清单。核对开发版两配置的 13 项来源和字节，隔离副本检查单图变更、删除输出再构建、缺原件及无变化构建，确保依赖完整、配置互不补位。同步 [Assets 说明](../../../../Assets/README.md#distribution)、[构建说明](../../../../Docs/Build.md#runtime-install)和[离线通知](../../../../Runtime/RuntimeNotices.md)。
- [x] 1.3 按[运行增量](specs/runtime-lifecycle/spec.md)从实际程序位置定位图标，复用已有解码能力，逐项校验文件、像素与额度。用隔离的缺图、损坏、超限和同名干扰输入核对诊断、文字退路及其它图标，确认未进入项目资产服务。恢复正常文件重启后可用。更新[运行指南](../../../../Runtime/Runtime.md)。

## 2. A · 窗口标识和工作区合成

- [x] 2.1 在宿主线程为运行中的主窗口设置 `physara`。在两后端查看原生标题栏并核对还原、改标题、切屏和缺图退路，检查默认首显、显式尺寸与隐藏窗口。不能以客户区截图代替系统装饰证据。无 exe 图标任务。
- [x] 2.2 按[渲染增量](specs/editor-ui-rendering/spec.md)准备其余 12 个角色的有界尺寸和透明边。核对原图方向、半透明边缘、邻图隔离、小图及较大占位。以小型明暗对照和透明像素样例检查颜色域与覆盖率。记录解码次数、大小档和峰值，确认没有逐帧原图处理。
- [x] 2.3 将可选图集接入会话和已有 UI 上传。以实际可见、全裁剪、额度不足、取消及重试对照绘制、图中读取和有效提交，核对临时身份、旧引用退休与退出。重复引用和跨屏不重复上传已接受内容，基础字体和缩略图仍能使用。受控探针须与产品实跑分开，记录未触发的失败分支。更新[合成说明](../../../../Docs/Architecture/Output.md#imgui-renderer)中的稳定约定。

## 3. A · 现有控件和占位

- [x] 3.1 对照[输入增量](specs/editor-session-input/spec.md)接入目录刷新、另存、打开场景、面板项、F11 说明及导航帮助。逐项核验图文、键名、提示、勾选、禁用和焦点，实点并用键盘复查单次触发、弹层遮挡、取消与恢复。保留现有英文标签和快捷键规则。
- [x] 3.2 在普通及专注视口逐项切换 Move、Rotate、Scale 与可用坐标空间，对照工具图、手柄和锁定条件。核对层级的灯组件、非灯、同名、深树、箭头和相邻选择，滚至末行并查看详情。比较窄栏前后点击位置、视口留边和旧图拒绝，必要时更新[输入说明](../../../../Docs/Architecture/Scene.md#editor-input)。
- [x] 3.3 按[资产增量](specs/editor-asset-browser/spec.md)在模型、图像及 EXR 的现有方框补图。核对无预览、匹配预览、失败、卸载和旧结果迟到，确认预览不被遮挡、类型和状态可辨。复查过滤、清空、末项、Load / Unload 和隐藏停工，确认图标未触发项目解码或改动选择。记录文件夹及场景卡片后续由 I02-D01-T02 验收。

## 4. A · 联验与交审

- [x] 4.1 在 OpenGL 和 Vulkan 以 1280×720、最大化、小窗及 100% → 150% → 100% 代表组合实查全部 13 个角色。留存同尺度原生图，核对菜单、悬停、选中、禁用、透明边及相邻命中。复查选灯调光、切页、最小化恢复、竖向空间和打开文件。比较同一画面的客户区与 FrameOutput，确认 ViewOutput 和 SceneHDR 来源未混入 UI。记录图集、字体和可见缩略图并存时的预算和退出。
- [x] 4.2 按[源码导出规则](../../../../Docs/Build.md#source-archive)验证含当前未提交输入的真实源码归档。使用隔离快照和独立索引，核对候选身份、13 项白名单、额外文件排除及原有许可范围。不能用旧 HEAD 冒充候选，也不改用户索引或提交 Git。从解压副本按[安装配方](../../../../Docs/Build.md#runtime-install)空树离线构建两配置，核验安装缺项拒绝、通知、同配置程序和资源。
- [x] 4.3 搬移独立安装到含空格及中文的路径，从有同名干扰文件的无关目录运行。两配置核对默认及显式后端、可见和隐藏启动、呈现与退出。Release 双端在可写副本打开参考场景、调灯、另存并重开，核对原 4 项输入不变。更换隔离副本的项目内容验证工具来源，项目选择界面留给 I02-D01-T01。
- [x] 4.4 沿[正式采样入口](../../../../Docs/Build.md#runtime-benchmark)在固定场景、相同尺寸和质量下双端短跑。核对个人布局隔离、实际 display/render、有效栅格、叠加及工作量，记录图标初次上传与复用。条件变化时更新[复测说明](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#replay)，不下性能结论。
- [x] 4.5 检查工作区差异、未跟踪输入、链接、change 及全量严格校验。在[问题单](review-signed.md#handoff)登记基准、候选、清单、脚本入口、程序和资产身份、原始证据、复用条件、限制、[B 档位建议](../../../../Docs/Iteration/AgentModels.md#review-tier)与理由，更新迭代入口，交维护者调度。

<a id="a-checks"></a>
### A1 · 2026-12-21 开发与自检

[I01-D01-T03](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01-t03) 以 `v2.0@5a9991a` 为基准。见[交审清单和复查说明](review-signed.md#a1)。下列路径相对 `build/I01-D01-T03/`，实跑环境为 Windows x64、VS 2022、RTX 4080 Laptop GPU、96 与 144 DPI。工作目录、场景和 `LOCALAPPDATA` 均隔离。

| 工作 | 自检与结果 |
|---|---|
| 1.1–1.2 来源与构建 | `base.py` 核对 T02 的签收输入、程序、包及夹具，`baseline/` 保留改前画面。`source.json` 登记 13 张 1254² RGBA 原图。`cma.py` 实测两配置、无变化、删除输出补建、单图更新、缺源件拒绝与额外文件排除。已更新导出、安装清单、通知和指南 |
| 1.3、2.1 程序资源 | `broken/` 中标志、灯缺失，模型图损坏，旋转图超限，场景图尺寸不符。项目和当前目录有同名好图，仍报告 5 项警告并保留文字。`fixed/` 恢复正常。双端核对运行中主窗口标识、首显、标题变更、还原及跨屏，无 exe 图标改动 |
| 2.2–2.3 图集与回执 | `probe.ps1` 对透明绿、透明白与不透明红蓝等面积缩图得到直通 RGBA (188,0,188,128)。两端各解码 13 次，单张大图的 RGBA 输出上界 6,290,064 字节。裁剪、限额及取消对照后，图集在票据 4 确认，448×112 共 200704 字节。字体、图标与缩略图同时在场时观测托管量 471040 字节。跨屏往返未重传图标 |
| 3.1–3.2 工具与灯 | `review-gl/`、`review-vk/` 核对菜单、快捷键、焦点、禁用、导航说明和两种空间。专注视口见 `focus-check/`。`asset-check/` 同名两灯分别为 96 lux 和 16 cd。`deep/` 验证 16 级树。`pick-source/` 等待期间点 (370,311) 仍选灯，受光就绪后同点选中 Matte dielectric，点击留边不改选 |
| 3.3 类型和预览 | 实测 IMG 图标 → 真实渐变 → 卸载后恢复，错误 PNG 有失败原因，模型类型图与 EXR 预览可并存。检查过滤、隐藏和末项选择。迟到结果核读 `AssetThumbnails::BeginFrame/Use` 的请求序号、版本与取消条件，未强制调度迟到 worker。文件夹和场景卡片留给 I02-D01-T02 |
| 4.1 画面 | 双端覆盖 1280×720、740×430、最大化、暂停恢复和 100% ↔ 150%。`pixels.ps1` 对照菜单、目录和资产区，每端 112725 像素与 FrameOutput 一致。两次 FrameOutput 中受光点 RGB 从 (27,49,56) 变为 (19,36,40)，自发光对照不变。ViewOutput 为 602×601，SceneHDR 的 EXR 数据窗口为 602×451。核对来源与范围，未做 EXR 全像素比较 |
| 4.2–4.3 源码和搬移 | `candidate/Physara-source.zip` 含 35 份 Assets 文件，图标逐名匹配。解压副本从空树按静态 CRT 配方离线构建，两种配置各核对 438 个安装文件。缺旋转图时安装失败。两配置均在无关目录运行默认及显式后端、隐藏与可见入口。Release 两端编辑另存再重开，核对 48 lux、18 项实体身份及引用，原 4 项参考输入不变。用隔离副本更换项目内容，实际项目切换留给 I02-D01-T01 |
| 4.4 采样 | `smoke.py` 实跑 Debug 双端隐藏 10 轮。Release 固定参考场景、1280×720、100%、预热 3、采样 6，OpenGL 间隔 1、票据 261–266，Vulkan FIFO、票据 294–299。两端 display/render 均为 602×601，有效矩形 [0,75,602,451]，Forward、AA None、12 个绘制项、3 盏灯、叠加开启，采样未改个人布局。已更新[复测说明](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#replay) |
| 4.5 交审 | 单项与全量 OpenSpec 严格校验通过，共 58/58。暂存、未暂存差异及未跟踪行尾检查通过。18 份文档中 405 个本地链接、203 个锚点均可解析。交审清单为 `build/I01-D01-T03/handoff.json`，复核请在改动前运行同目录 `manifest.py check` |

**限制与调度**　短测只核对功能。预算和取消为独立探针。未做驱动丢失、强制延迟旧票据、物理释放时刻或无 SDK 第二台机器验证。建议 B 用 [Y 档](../../../../Docs/Iteration/AgentModels.md#review-tier)，GPT-6.3 Astra，`xhigh`，复查跨模块资源准入、命中和安装隔离。实际配置及双项签收待 B。

## 5. B · 独立首审与注释

- [x] 5.1 B 按[审查规范](../../../../.agents/skills/physara-review/SKILL.md)核对实际候选与配置，独立检查图标角色、输入、跨屏、上传寿命、源码与搬移安装边界。通读受影响的完整第一方文件，补齐注释，在原问题单登记覆盖、限制、证据与 CR 或无发现结论。

<a id="b1-checks"></a>
**B1 · 2026-12-21**　[独立首审未通过](review-signed.md#b1)。Codex 独立会话，GPT-6 系列，具体模型、档位与推理级别待确认。已核对 A1 清单及两种安装，实跑双端交互、隐藏窗口和隔离探针，重算截图选区，完成注释差异核对。CR-001 至 CR-005 待 A 整改自检。实跑、复用、限制和复验方法见原问题单。

## 6. A · 整改与自检

- [x] 6.1 A 保留 B 注释与历史，沿原 CR 编号修正并复验触发及相邻回归。无需修改时说明依据，误报交 B 核实。记录候选、差异、限制及复核档位建议，交维护者调度。

<a id="a2-checks"></a>
**A2 · 2026-12-21**　[五项整改与复验](review-signed.md#a2)均沿 B1 原编号。图集分配失败保留文字，注册满槽先交字体，释放一槽后撤回和重试通过。52 / 76 像素浮窗在 96 / 144 DPI 可读，资产主图与文字共用选择行。原坏图和截断图仅撤下 texture，项目图像的共享解码入口保持原行为。开发版双配置、双后端、固定场景及独立源码 ZIP 重建搬移安装通过。隔离探针覆盖分配、满槽和延后，未制造系统内存耗尽。安装实跑限隐藏启动，交互使用开发版，未重跑 A1 调光与截图像素对照。

候选以 `build/I01-D01-T03/A2/handoff.json` 为准。复核前在仓库根运行 `python -X utf8 -B build/I01-D01-T03/A2/manifest.py check`。建议 [Y 档](../../../../Docs/Iteration/AgentModels.md#review-tier) GPT-6.3 Astra `xhigh`，复查共享上传、实际命中和程序图片的校验边界。B 复核与双项签收待办。

<a id="a3-checks"></a>
**A3 · 2026-12-21**　[CR-001 补充整改](review-signed.md#cr-001)。去掉固定图集在 ImGui 用户纹理列表的重复登记，直接复用 renderer 已有的托管准入和撤回。B2 原探针重链后，64 B 扩容不再发生。正常、拒绝像素和恢复重启均通过。双端实点文字退路与真实缩略图，核对登记、卸载、跨屏、退出、满槽重试和客户区读回。故障由隔离探针注入，未制造系统内存耗尽。B2 已通过的其余四项按影响回归，保留原勾选。

[A3 候选、回执与限制](review-signed.md#a3)以 `build/I01-D01-T03/A3/handoff.json` 为准。复核前在仓库根运行 `python -X utf8 -B build/I01-D01-T03/A3/manifest.py check`。建议 [Y 档](../../../../Docs/Iteration/AgentModels.md#review-tier) GPT-6.3 Astra `xhigh`，重点复核图集直接借用、缩略图登记和退出顺序。待 B 复核和双项签收。

## 7. B · 复核与签收

- [x] 7.1 B 核对最终输入、CR、回归和注释，未通过按原编号退回。问题已关闭或有据撤回且必要证据齐全后，注明实际配置与候选，分别签收代码正确性和注释可读性。

<a id="b2-checks"></a>
**B2 · 2026-12-21**　[独立复核退回整改](review-signed.md#b2)。核对 A2 候选和实际差异，复验原五项及相邻失败路径。CR-002 至 CR-005 通过。[CR-001](review-signed.md#cr-001) 的像素分配已能退回文字，但首次登记图集的 64 B 分配失败仍触发访问冲突，交 A 沿原编号整改自检。已补注释，代码与注释均未签收。实际配置、实跑、复用及限制见[问题单](review-signed.md#handoff)。

<a id="b3-checks"></a>
**B3 · 2026-12-21**　[代码正确性与注释可读性均已签收](review-signed.md#b3-acceptance)。`v2.0@5a9991a` 加 A3 工作区及 B3 注释，以 `build/I01-D01-T03/B3/products.json` 为准。CR-001 的 64 B 登记扩容已移除，拒绝像素分配仍可用文字及缩略图。CR-002 至 CR-005 回归通过，无撤回项。实跑双端容量、取消、跨屏、命中、损坏恢复及预览可见时退出，复算两端读回选区。复用 A3 构建与搬移回执，未制造系统内存耗尽或驱动故障。Codex 独立 B 会话，GPT-6 系列，具体模型、档位与推理级别待确认。[候选、证据和限制](review-signed.md#b3)见问题单。

## 8. A · 最终验证、同步与归档

- [x] 8.1 A 核对签收实物，产品或构建输入变化交 B 复核。保留签收原件和仅调整链接的阅读副本，完成最终验证与 OpenSpec verify。在本文件留存签收版本、实际调度、CR 处置、注释覆盖、证据与限制。
- [x] 8.2 A 按已验证范围同步 5 份增量，核对原场景并避免重复合并。按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)归档，移动后复查工件、链接、活动列表、主规格与严格校验，补记结果、T03 承接和 T04 前置。全部成功后按模板复位问题单。

<a id="final-verify"></a>
### A · 最终验证与 OpenSpec verify · 2026-12-21

**签收与调度**　[独立 B3 双项签收](review-signed.md#b3-acceptance)对应 `v2.0@5a9991a939501e0bebdf59e9fb1c7e5c86313d32` 加 [A3 未提交输入](review-signed.md#a3)及 [B3 注释](review-signed.md#b3)。A1 → B1 → A2 → B2 → A3 → B3 → A 收尾。A 建议 Y 档 GPT-6.3 Astra `xhigh`。B 三轮实记 Codex 独立会话、GPT-6 系列，具体模型、档位与推理级别未确认。签收前暂存为空，32 份未暂存、11 份未跟踪。以下验证路径相对 `build/I01-D01-T03/`。

- 改动前运行 `B3/verify.py`，逐项核实 `B3/inputs.json` 的 43 份工作区输入、`B3/evidence.json` 的 107 份材料和 A3 的 323 份回执。`B3/products.json` 覆盖 26 份产品及交付输入与 13 张原图，SHA-256 为 `e4e612874253a57bff0cbcee02c7c569208d960a640e3b0f8e4d6acb66a98f82`。
- `final-verify/CodeReview.signed.md` 为原问题单的逐字节副本，SHA-256 为 `d2b0c973f310e2c3bbcb12eca4dd073a720e7e0949957eb0330e49656e439bfd`。`final-verify/before/` 和 `signed.json` 保留签收输入及摘要。[签收阅读副本](review-signed.md#b3-acceptance)只重定位本地链接，保留原轮次、原勾选和历史路径。
- [CR-001](review-signed.md#cr-001) 先修复像素分配退路，再移除 ImGui 重复登记引发的扩容。[CR-002](review-signed.md#cr-002) 保留普通纹理身份和额度，[CR-003](review-signed.md#cr-003) 修复窄弹层，[CR-004](review-signed.md#cr-004) 统一主图与文字命中，[CR-005](review-signed.md#cr-005) 校验程序 PNG 块。五项均经 B 复核通过，无撤回。B1、B2 核对接入和消费者，B3 复读 `EditorIcons` 与 `UiTextures` 两对头、实现，补充可用性、直接借用、撤回与退出说明。四份文件差异均是独立注释行，部分行号顺延，未改宏、指令、续行或代码。B3 观察的既有 `CPU CPU ready` 文案重复不影响状态或选择，保留原状。
- `final-verify/export.py` 用独立索引从签收时的 43 份输入生成树 `277f2850ad52032b9da1777a7fb6f1f3baa6c2eb`。`signed-source/Physara-source.zip` 摘要 `98e1357ec4ecafab6a41544c58c2d0f682c7cd799e1f8755b597817065f98236`。对照 A3 已空树构建的源码 ZIP，3471 条目逐项相符或仅有上述四份源码注释和四份 Markdown 变化。复用 A3 程序和安装，未重新编译。开发版 Release / Debug 摘要分别为 `960b7bc3…b79db3` 和 `9cf54d92…c55c62`，安装版为 `8d9d05b6…7abd8f` 和 `3aea515c…cac80d`。每配置核对库 27 份、包 381 份、搬移安装 438 份。完整摘要见 `A3/handoff.json`。

**验证方法**　用 OpenSpec 1.13.2 的 `status`、`instructions apply` 及 `spec-driven` 工件核对完整性、正确性和设计一致性。以下行号按 B3 源码。对照五项新增要求及全部 12 个场景，入口覆盖提案中的 13 个角色。窗口标志限运行中的主窗口，工作区 12 个角色沿用现有英文操作、真实内容预览与上传协议，无 exe 图标或新命令。

| 增量及场景 | 实现、直接消费者和证据 |
|---|---|
| [资产](specs/editor-asset-browser/spec.md) · 内容替换、过滤和有界工作 | `AssetPanel.cpp:124–134,224–258`、`PanelUi.cpp:109–127` 和 `AssetThumbnails.cpp:236–363`。按来源、版本与可见需求登记，先取实图，再用类型图或文字。核对 A3 双端选 1、加载、点实图、卸载与隐藏，B3 复验文字退路及有预览时退出。迟到结果按请求、版本与取消分支核读 |
| [输入](specs/editor-session-input/spec.md) · 变换、命令、窄树 | `Workspace.cpp:1199–1273,1382–1468,1680`、`AssetPanel.cpp:125–133`、`ScenePanels.cpp:175–202`。菜单、树与工具沿用原动作、启用条件和选择身份。对照 A1 深树、同名灯、菜单与导航，B2 及 B3 复验窄浮窗、禁用、键盘、F11、跨屏与缺图 |
| [合成](specs/editor-ui-rendering/spec.md) · 尺度与截图、复用、上传中断 | `EditorIcons.cpp:85–193,208–268`、`UiRenderer.cpp:370,922–946`、`UiTextures.cpp:171–219,312–348,609–661`、`ScreenshotReadbacks.cpp:312–328`。核对直通色、两档选图、可见命令、身份优先级、撤回及受控退出。本轮复算双端客户区读回并重放满槽与延后。透明边、明暗对照、暂停恢复、干净视口与 HDR 来源沿用 A1、B1 记录及未变的读回路径 |
| [交付](specs/project-baseline/spec.md) · 源码及增量、搬移与缺项 | `Assets/.gitattributes`、`Runtime/CMakeLists.txt:15–28,129` 和离线通知。源码仅导出已列的 35 份 Assets，核对 13 图与四项参考输入的字节。单图更新、无变化、缺源与补输出见 A1，A3 验证缺 rotation 拒装。本轮重跑两配置搬移启动 |
| [运行](specs/runtime-lifecycle/spec.md) · 原生身份、资源缺失与恢复 | `Main.cpp:726` 从程序模块定位，`DeviceHost.cpp:764` 在原宿主设置标志，`EditorIcons.cpp:35–68,208–248`、`ImageDecode.cpp:109–143` 核对边界。对照 A1、B1 的首显、改标题与缺标志，B2、B3 的同名干扰、损坏诊断和恢复。重跑无图、末项可用、正常和分配负例 |

**收尾实跑**　以下文件在 `final-verify/`。Windows x64，RTX 4080 Laptop。`smoke.py` 对签收副本运行双端 Debug 隐藏各 10 轮。Release 用 ForwardReference、1280×720、100%、预热 3、采样 6，OpenGL 间隔 1、票据 216–221，Vulkan FIFO、票据 230–235。显示与渲染均 602×601，图像矩形 `[0,75,602,451]`，Forward、AA None、12 绘制项、3 灯、叠加启用，隔离采样布局未改写。`hidden.py` 从无关目录运行两个搬移安装的默认、OpenGL、Vulkan，六次正常退出、标准错误为空。

`probe.py memory alloc slots one hold normal` 重放 B3 五组加载和双端十组隐藏探针。拒绝 200704 B 仅一条告警、零角色，64 B 追加不再发生。满槽时票据 2 先接受字体 108 B，腾出一槽并主动撤回一次后，票据 5 确认图集 200704 B。持续延后不传图集，退出无遗留身份。重跑 `A3/compare.ps1` 比较已核验的同次窗口与 FrameOutput，`frame-opengl.log` 和 `frame-vulkan.log` 各 112725 个像素差异为零。

**边界与结论**　未重新操作全部桌面路线，画面证据复用相应轮次的匹配输入，选区结果不外推到整帧或 EXR 全像素。故障限受控分配、容量、延后与取消，未强制全系统内存或代号耗尽、驱动故障、迟到 worker 或旧票据延迟，未测物理释放时间，不作性能结论。验证与设计一致。1.1 至 7.1 的 17 项均已完成，8.1 随本次核验完成。8.2 须在移动后核对，留待归档后补勾。

**规格同步**　按 `status` 列出的五份增量和 `instructions specs` 规则核对，均为新增，每份只合并一次。保留原 Purpose、要求、场景与顺序。[editor-asset-browser](../../../specs/editor-asset-browser/spec.md) 场景 9 → 11，[editor-session-input](../../../specs/editor-session-input/spec.md) 38 → 41，[editor-ui-rendering](../../../specs/editor-ui-rendering/spec.md) 23 → 26，[project-baseline](../../../specs/project-baseline/spec.md) 58 → 60，[runtime-lifecycle](../../../specs/runtime-lifecycle/spec.md) 54 → 56。合计新增 5 项要求、12 个场景。与签收时主规格和增量逐块复算一致，待合并项为零，主规格严格校验 57/57。

<a id="archive-result"></a>
### 归档结果 · 2026-12-21

- **移动与阅读副本**　移动前单项和全量严格校验通过，全量 58/58。主规格已同步，执行 `openspec archive integrate-editor-icons --skip-specs --yes --json`，归档到 `openspec/changes/archive/2026-12-21-integrate-editor-icons/`。`final-verify/before-move.json` 与 `after-move.json` 对照元数据、提案、设计、五份增量、任务和签收阅读副本，10 份工件移动前后字节一致。随后重定位链接。[阅读副本](review-signed.md#b3-acceptance)按签收原件重算一致，SHA-256 为 `a1aefe9a2cef0817edeab98892bb20bd40e6a8f74ad0bc45392a50f803e5f360`。
- **承接**　[计划 T03](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01-t03) 只对应本 change，T02 已归档。交付已授权的 13 图、运行窗口标志、现有工具与菜单、灯行、资产占位及安装。程序资源与项目内容隔离已用独立副本核对，真实项目切换由 [I02-D01-T01](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t01) 联验，目录与场景卡片由 [I02-D01-T02](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t02) 验收。后续预览改造沿用 I02 计划。[I01-D01-T04](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01-t04) 前置满足，菜单、工具栏和快捷键反馈仍待维护者调度。D01 未到整体验收，I01 保留在活动索引。
- **移动后复查**　活动 change 为零，严格校验 57/57。五份主规格按签收时原文与增量逐块复算一致，无重复合并。27 份相关文档和模板的 607 个相对引用、328 处锚点引用均可解析。产品和构建输入仍与 B3 相同，暂存、未暂存差异和未跟踪文件行尾检查通过。移动时仅 8.2 待核，完成上述检查后补勾。OpenSpec verify 最终复查 19/19，5 项要求与 12 个场景均有实现与验证依据，未发现影响本次验收的缺口。问题单在检查全部通过后按模板复位。
