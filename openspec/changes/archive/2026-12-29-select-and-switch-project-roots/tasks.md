# Tasks

[I02-D01-T01](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t01) · [提案](proposal.md) · [设计](design.md) · [前置验收](../2026-12-29-visualize-and-link-editor-diagnostics/tasks.md#d02-acceptance)

2026-12-29 提案基线 `v2.0@8b4c04707303edd87dad40219dfbc8d557716164`，起始工作区干净，无活动 change。此 change 单独承接 T01。各阶段由责任会话取得相应证据后勾选。

复用[参考输入](../../../../Assets/README.md#forward-参考场景)、[图标搬移与采样检查](../2026-12-21-integrate-editor-icons/tasks.md#a-checks)、[已有交互验收](../2026-12-29-visualize-and-link-editor-diagnostics/tasks.md#d02-acceptance)的操作和判据。旧版未覆盖真实切根，旧截图和报告不能证明新候选。测试、故障副本和临时证据只放在 `build/I02-D01-T01/`，隔离用户设置和工作目录，仓库素材只读。按[验证规则](../../../../.agents/skills/physara-verification/SKILL.md)记录版本、命令、配置、输入身份、实际输出与限制，区分实跑、等效复用、未覆盖和不适用。

## 1. A · 默认项目与程序资源

- [x] 1.1 按[构建增量](specs/project-baseline/spec.md)生成分配置的开发定位和独立安装标记。用空构建目录离线生成 Debug、Release，核对配置内容、缺件重建和安装清单，确认无编入的绝对项目根、无开发定位泄入安装、无新增随包素材。
- [x] 1.2 按[位置归属](design.md#locations)分离 exe、默认项目和用户目录。用只读的开发项目副本及同名干扰资源验证图标、基础 UI、按需 Shader 仍来自当前程序。显式启用开发源，核对正常重载和临时目录不可写时的诊断与随包退路，素材目录内无临时产物。
- [x] 1.3 同步[构建与安装](../../../../Docs/Build.md#runtime-install)及[资产目录](../../../../Assets/README.md)对开发、安装和旧 exe 同级项目的说明。按文档核对两份实际输出的位置、四项参考输入、13 项图标、程序包及通知。

## 2. A · 启动选择与项目文件边界

- [x] 2.1 按[运行增量](specs/runtime-lifecycle/spec.md)接入 `--project`、帮助和目录解析。核对有无显式根、直接选择 `Assets`、空值、重复、相对及不支持的路径。合法帮助退出 0 且不访问根和设备，语法错误即使与帮助混用也退出 2。
- [x] 2.2 按[目录确认](design.md#resolve)验证实际根与 `Assets`，绑定项目身份，接入冷启动重选所需的系统文件夹选择器。用含空格和中文、只读、缺少分类及同名干扰路径确认选择结果。对失效根、非法重定向及损坏默认配置，核对可见重选、取消退出与隐藏或限轮运行失败退出 1，无暗中回退或创建目录。
- [x] 2.3 将确认结果贯穿目录扫描、图像、EXR、模型及相对依赖、源刷新核对和场景文件。以同名异内容项目核对实际来源和指纹。测试选定后目标换向、分类越界、模型外部依赖越界、保存目录越界及只读保存，核对原文件、路径、固定版本和范围外无写入。
- [x] 2.4 同步[装配说明](../../../../Docs/Architecture/Runtime.md#runtime)与[运行参数](../../../../Docs/Build.md#run-options)，按示例从无关工作目录启动开发版，直接打开仓库参考场景并核对桌子、相机、纹理、EXR 的真实来源，无复制到 exe 旁的步骤。

## 3. A · 工作区选择与原子切换

- [x] 3.1 按[工作区增量](specs/editor-session-input/spec.md)让 File 菜单复用文件夹选择器并展示完整根路径。可见窗口实点菜单，核对选择项目、直接选 `Assets`、取消、失焦、同根、拒绝及重试。检查弹窗关闭没有点击穿透或快捷键重放，窗口及布局保持可用。
- [x] 3.2 按[文档增量](specs/scene-document-persistence/spec.md)接入未保存确认和专用保存后续动作。在已命名与未命名文档覆盖取消、放弃后切换失败、原根保存后继续、保存取消或失败、期间再编辑和保存后目标失效。核对磁盘、当前版本、路径、历史及两步回执。
- [x] 3.3 按[切换设计](design.md#switch)预建候选并在 CPU 边界整体发布。实际检查甲到乙再回甲、准备中途失败、在途文件操作与关闭互斥。成功时只有新根、空文档、默认主 View 文档请求和空选择历史，失败时原会话仍可编辑和撤销。
- [x] 3.4 退役旧项目的登记与作业。用受控迟到结果覆盖目录与缩略图、实例化或资源编辑、刷新候选及拾取，核对旧结果不污染同名目标、原模型候选释放和已发纹理保活。检查在途截图、槽忙或暂停、切换后退出，按实际提交及完成证据核对。
- [x] 3.5 实现分项目的最近入口。用隔离的用户目录跨进程重开甲乙同名场景，核对成功登记、失败不抢占、移除失效项、损坏或不可写时可继续编辑，最近记录不覆盖启动选择，布局和截图位置不变。
- [x] 3.6 更新[文档提交](../../../../Docs/Architecture/Scene.md#asset-persistence)与[随包指南](../../../../Runtime/Runtime.md#start)。照指南走一次选项目、打开、另存和重开，核对实际菜单、可读路径、失败恢复及 v1 引用不含绝对根。

## 4. A · 采样与联合自检

- [x] 4.1 按[采样增量](specs/render-frame-statistics/spec.md)记录请求、确认根和来源。对两个同名项目分别短跑，独立核对报告的实际场景与依赖、exe、Shader 和配置。分别让根无法解析、场景缺失，检查退出 1、单份 UTF-8 失败报告、首因与未知字段，不虚构样本。
- [x] 4.2 更新[固定输入命令](../../../../Docs/Build.md#runtime-benchmark)、[当前复测说明](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#replay)与随包示例。照原安装命令和显式项目命令在两后端短跑，对照可见与隐藏、默认布局、合格票据、实际工作量及个人记录隔离，保留原参数互斥和计数规则。只验功能。
- [x] 4.3 搬移两配置的独立安装，隔离源码和旧构建，从有同名干扰项的无关目录核对默认及显式 OpenGL、显式 Vulkan 的可见与隐藏启动、呈现和退出。Release 两端在可写随包副本打开参考场景、改灯、另存、重启并重开。切到同名异内容的另一项目，核对真实根、画面、引用和程序图标，原件未变。复用前述检查的同版证据，不重复相同条件。
- [x] 4.4 对照五份增量核查覆盖、实际差异、链接与 OpenSpec 严格校验。按[审查规范](../../../../.agents/skills/physara-review/SKILL.md)在[问题单](review-signed.md#handoff)登记基准、暂存与未暂存、未跟踪输入、候选身份、消费者、检查入口与限制，按[调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)建议 B 档位、模型及原因。更新迭代与计划为待首审，交维护者。

<a id="a-checks"></a>
## A1 · 开发自检

2026-12-29，A 按维护者本次实施指令复核分支、I01-D02 归档和唯一活动 change。延续原提案，未扩大范围。候选、分工和入口见[本轮交接](review-signed.md#handoff)。下列相对路径在本机 `build/I02-D01-T01/`。安装与测试文件均不进入正式工程。旧工作包仅提供操作与判据，实测均在本 T 完成。

### 装配、目录和保存

- **1.1–1.3**　空树执行 `cmake -S . -B build/I02-D01-T01/p -G "Visual Studio 17 2022" -A x64 '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded$<$<CONFIG:Debug>:Debug>'`，本地 MSVC 19.44.35228、SDK 10.0.26100。对两配置执行 `cmake --build build/I02-D01-T01/p --target Physara --config <配置> --parallel 10 -- /nr:false`。开发定位随配置生成，移出 Release 定位后重建恢复与原件同摘要。检查项目根只写入外置配置。按 `stage.ps1` 安装到各自空前缀，再搬至 `搬移 安装/<配置>`。安装标记仅为 `installed`。每配置 439 个文件，含 381 包、13 图标、4 参考输入、38 通知与许可、exe、指南和标记。逐文件核对，缺失外部 buffer 或程序 UI 包的对照副本均退出 1，未从开发树补读。
- **程序归属**　`locked` 和测试程序目录分别拒绝写入，项目与 CWD 放置异内容同名干扰项。只读项目能打开场景并呈现。显式开发源指向 `dev` 的 Shader 与接口副本，临时目录只出现在 exe 旁。故意破坏 DisplayColorGrading 后保留代 1，修正并改变亮度后代 2 生效，恢复原输入后代 3 还原。只读程序目录报创建临时目录被拒，仍有随包代 1 和完整受光图。见 `hot/`、`rohot/`。
- **2.1–2.4**　`runs.py cli` 的合法帮助返回 0，14 个非法组合随帮助返回 2。根失效、非目录、无 Assets、Assets 联接、坏配置或缺省标记的自动启动返回 1。不访问其它项目补齐缺类。可见启动显示目标与原因，取消退出 1，重选甲后退出 0。开发 exe 旁另放乙，CWD 为 `unrelated`。最终 Debug 在 `debugopen/wait2.png` 确认 Forward 受光与窗口同票据 3599，随后退出 0。Release 通过 File、打开正文和 `source/` 中的 Assets 搜索核对仓库参考场景、Gallinera Table、Camera、brain 贴图与 EXR。显式选 exe 旁的项目可恢复乙。
- **2.3、3.2–3.3**　`checks.cpp` 链接候选 Release 库。甲乙末级均为 Studio，模型、外部 bin、纹理、测试 EXR 与场景同名异内容。目录与解码命中本根，反向核对源有差异。调换 Assets 身份、跨目录纹理、外部 buffer 和另存联接均拒绝，外部空目录没有文件。未命名另存和已有路径保存只写原根。缺目录、只读、取消、放弃后目标失效保留文档与历史。保存后编辑或目标消失保留实际保存路径，分别保留修改或干净状态并报告未继续。文件槽占用拒绝新请求，撤销后续动作不撤销实际保存。成功甲乙往返后重置文档、选择、主 View 请求、历史和预览。

### 工作区、提交与采样

- **3.1、3.5–3.6、4.3**　`runs.py install` 在两个搬移配置分别跑默认、显式 OpenGL 和 Vulkan，各有界可见及隐藏 32 轮，共 12 组退出 0。Release 另行实点 1280 × 720 菜单和系统选择器，在修改后取消、失焦返回、选同根、无效目录、重试、取消保存决定，检查器仍为 48 lux，选择和历史可用。选乙的 Assets 后先显示空文档，再打开乙的 24 lux。切回甲并最小化恢复。重启从安装项目开始，最近项目先进入甲的空文档，再以甲的最近场景重开。移除失效项保留其他文件与记录。损坏及拒写的个人记录不阻止打开。GL / Vulkan 修改另存、退出重开分别显示 48 / 36 lux。两份 v1 文件的两处模型和环境均为相对引用，原始四项和另一项目未被改写。
- **3.4**　同版 `checks.log` 记录旧服务有 3 项发布后切换，实例不落入新文档。模型组重新实例化候选 2 在源核对期间撤销，仅交回一次未采用的释放通知，原固定内容不变。另用 `probe.py`、`thumb.py` 在临时源码副本控制点击、缩略图需求、无目标轮次和截图意图，链接同版 Runtime 对象及库。GL 票据 211、VK 239 有真实拾取与文档复制，切换时各有一项缩略图缓存和一项待办。旧拾取无效、截图标为过期，同名缩略像素不同。GL 217、VK 245 发出的窗口复制在回切后仍保存到各自用户目录。最终两端拾取错误、在途拾取和截图均为零，继续呈现并退出 0。槽忙及暂停返回值为受控输入，实际设备完成由原查询与回收路径观察。未把模型候选模拟回执当成实际 GPU 上传。
- **4.1–4.2**　Windows x64，RTX 4080 Laptop，NVIDIA 621.01。1280 × 720，vsync 1，预热 2、样本 2。独立核对 11 次成功的实际项目、请求原文、场景、模型及外部依赖、EXR、exe、配置和 5 个已加载包的内容身份。默认布局可见与隐藏均有 602 × 556 画布、602 × 451 有效图像、12 项绘制及 3 灯，有效票据递增。根不存在、场景缺失、默认配置损坏各有一份 UTF-8 失败报告、首因与零样本，已知根仅在场景缺失时保留。个人布局和最近记录哨兵未变。另按随包指南 656 × 440、预热 2、样本 1 的命令在两端分别使用默认根和显式乙，4 组均完成。未做性能结论。
- **4.4**　以 [A1 交接](review-signed.md#handoff)登记基准、候选身份、变动输入、检查与限制。逐项对照五份增量，检查 Git 差异、新文件编码与本地链接。执行 `openspec validate select-and-switch-project-roots --strict --json` 和 `openspec validate --all --strict --json`，单项通过，全量 58/58 通过。建议 B 用 X 档首审，实际配置由维护者调度。A 停在交审。

### 适用范围与中途失败

开发中间版本遇到并行构建节点通信、接口更新期间链接、Windows 头宏及 Debug 被旧进程占用的问题。以修正后成功的 `r3.log` 和 `d4.log` 对应二进制为准。旧 Debug 的 `runs/debugRepo` 在环境烘焙触发原有 60 秒无进展门限，未调低要求或改变采样行为。最终 Debug 由可见场景实测核实受光，固定采样结论仅覆盖 Release。首次乙夹具遗漏第二处模型引用，产品正确拒绝不一致版本，修正测试输入后重跑。屏幕沿用既定英文字库的缺字转义，目录和报告保留原文。无其他驱动、网络目录支持或性能保证。

## 5. B · 独立首审与注释

- [x] 5.1 锁定实际候选及本轮配置，独立核对五份增量和直接消费者。按风险选择能推翻结论的检查，优先核实跨项目误写、保存后继续、旧作业和设备引用、搬移与采样身份。只取交接登记的必要证据，在原问题单记录实测及缺口。
- [x] 5.2 通读涉及的完整第一方文件，按[注释约定](../../../../.agents/skills/physara-cpp/SKILL.md#annotation)补齐说明并登记覆盖。按稳定 CR 编号列明问题、触发、影响、预期和复验方法，无发现也写结论和限制。行为问题交 A。

## 6. A · 整改与自检

- [x] 6.1 保留 B 的注释和证据，按原编号整改并复测触发条件和受影响消费者。无需整改时说明依据。只勾自己的项，更新原问题单中的候选、回归与复核档位建议，交维护者安排复核。

<a id="a2-checks"></a>
### A2 · 2026-12-29 整改自检

- 沿 [B1 原编号](review-signed.md#问题与整改)处理 CR-001–005，均可复现。保留 B1 补注和证据，按新接口更新相关说明。候选清单、与 B1 的逐处差异和复核建议见 [A2 交接](review-signed.md#a2)。本阶段只勾 6.1，未作 B 的复核判断。
- **构建**　独立目录 `build/I02-D01-T01/A2/`，按 A1 的 VS 2022 x64 静态 CRT 配置改用 `A2/p`。执行 `cmake --build build/I02-D01-T01/A2/p --target Physara --config Release --parallel 12 -- /nr:false`，按 `final/install.ps1` 安装。由 `final/link.ps1` 链接同版库，运行 `cpu`、`settings`、`state`、`menu`、`shift`、`controls`、`edges`。原程序复现与最终检查分目录保留。
- **结果**　同址换根或只换 Assets 后新项目场景数为 0，身份未变的重入保留有效场景。记录锁定后重试合并保留两组，原件不可确认时不覆盖。首次修正遗漏跨行释放，补齐后两档窗口的 18 组菜单时序及 6 组跨行操作均通过。拒写告警不再移动导入入口。正式安装的 `native.py`、`warning.py` 验证两后端共四次重入与独立告警恢复，均退出 0。`benchmark.py` 核对默认安装根和显式乙共四份报告，两后端均为 602 × 556、有效矩形 `[0,52,602,451]`。同步修订参考场景与历史布局说明，保留历史计时和原选择规则。
- **限制**　本轮以 Release 定向回归，未重新构建 Debug 或重跑与整改无关的全套图形验收。受控菜单时序只证明意图交付，实际窗口另行检查。无法取得完整记录且用户已移除条目时保留会话内结果，重启以原文件为准。待维护者调度 B 复核。

<a id="a3-checks"></a>
### A3 · 2026-12-29 再次整改自检

- B2 通过 CR-001、002、003、005，沿 [CR-004](review-signed.md#cr-004-b2) 退回两个反例。A 复现后仅调整 RecentProjects 的合并裁剪时机和完整输入校验。原 6.1 继续适用。[候选与限制](review-signed.md#a3)已交回 B，7.1 仍待 B。
- 新目录 `build/I02-D01-T01/A3/`，沿用 A2 的 VS 2022 x64 静态 CRT 配置。执行 `cmake --build build/I02-D01-T01/A3/p --target Physara --config Release --parallel 12 -- /nr:false`，安装至 `A3/installed`。用 `A3/link.ps1` 链接候选库，运行 `documents`、`recovery`、`boundary`、`state`、`cpu`。四份 B2 驱动仅调整隔离目录名。八组恢复对照的顺序、身份、场景和磁盘字节相同，P7 的旧场景保留。超限、旧记录、移除、锁定和损坏后恢复已回归。
- 正式程序用 `badprofile.py checked` 及 `shortcut.py` 核对 OpenGL / Vulkan 窗口与个人文件。两个 3144 B 受损样本均未被替换，重启不发布前缀，修复后实际打开场景才写回合并结果。快捷键补测中菜单仍打开的一轮未触发 Open，确认退出菜单后重试通过。`verify.py` 独立核对回执与原件。此次未重建 Debug 或重测性能。

## 7. B · 复核与签收

- [x] 7.1 核对最新候选和实际差异，按原编号独立复验、检查回归并更新注释。未通过退回 A，误报由 B 有据撤回。正式问题全部关闭或撤回且证据充分后，在原问题单分别签收正确性和注释可读性，注明版本、实际配置、覆盖与限制。

## 8. A · 双签后最终验证、同步与归档

- [x] 8.1 对照签收候选与当前产品、构建及未跟踪输入，缺签或输入变化时保留现场交 B。匹配时保留签收原件与仅重定位链接的阅读副本，在此留存实际调度、最终身份、CR 结论、复验及证据限制。
- [x] 8.2 执行 OpenSpec verify，逐项核对实现、场景、设计和 T01 验收。按验证范围同步五份增量，保留原要求和场景，避免重复合并。核对单项、全量严格校验及待合入内容后归档本 change。
- [x] 8.3 按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)核对移动后工件、阅读副本、链接、活动列表和严格校验，在此补记结果并更新 T01 与[迭代入口](../../../../Docs/Iteration.md#current-stage)。全部成功后才复位问题单，失败保留现场。T02 留待维护者调度，不标记 D01 整体验收，不提交 Git。

<a id="final-verification"></a>
## A · 2026-12-29 最终验证

### 签收与输入

- 维护者分别调度 A1 开发、B1 首审、A2 整改、B2 复核、A3 再整改、B3 签收，A 负责本次收尾。建议开发 M、三轮审查 X / X / Y。实际档位、具体模型与推理级别未确认，保留[调度原文](review-signed.md#handoff)。
- [B3 双签](review-signed.md#b3-signoff)覆盖代码正确性和注释可读性。B2 通过同址换根的场景归属 CR-001、失效按下 CR-002、告警移位 CR-003 和复测说明 CR-005。B3 通过[恢复合并与损坏输入 CR-004](review-signed.md#cr-004-b2)。5 项均已修复，未关闭 0，撤回 0。
- 收尾前核对 `v2.0@8b4c04707303edd87dad40219dfbc8d557716164`，暂存 0、未暂存 41、未跟踪 16。57 份原始输入逐份匹配，含 7 个未跟踪产品文件。40 项产品、构建及随包输入 SHA-256 为 `4faee3a8f5f8c703b9f39de23aa2422d7bc4727b2e5509f2fd69e2d622789b3b`。[B3 确认清单副本](../../../../build/I02-D01-T01/Final/signed-inputs.json)与原清单均为 `6bb09ef5553ca73d4f1eac194d1dbd3c947034b80531df63538f0e357fdb519f`。
- [签收原件](../../../../build/I02-D01-T01/Final/CodeReview.signed.md)按字节保存，共 50,099 B，SHA-256 为 `9b2cef19504b8f47df1b8d203a2a2dc49d92ec2e8adf490c2f3f7d3abf315c7d`。[阅读副本](review-signed.md)随 change 留存。[核对脚本](../../../../build/I02-D01-T01/Final/paths.py)从原件按目标目录重新定位 224 个链接，生成结果与副本逐字节比较。测试文件和原始回执只在本机工作包下。
- 复查 B3 与 A3 的差异和 L0 结果。产品仅 [RecentProjects.cpp](../../../../Editor/Session/RecentProjects.cpp) 四处整行说明变化，非注释字节和指令相同，无续行或行号依赖。核实 A3 的 23 项链接输入、439 份安装文件、229 项证据及 B3 的 90 项证据。沿用 A3 的 Release 程序与库，开发及安装 exe 均为 `cc0df4c3e14ebc2c55d37cabdae799ad800ae2040ce2adb0f24a517983bccdd7`。

### 本次复跑与限制

Windows x64，MSVC 19.44 静态 CRT，RTX 4080 Laptop，OpenGL 621.01，Vulkan 驱动原值 2604679168。下列相对路径以 [Final](../../../../build/I02-D01-T01/Final/) 为准。[68 项证据清单](../../../../build/I02-D01-T01/Final/evidence.json) SHA-256 为 `69589a57353b7f02615f23cac7ff802b716e7f7989d5e8bf5534d9e6b56db2cf`。

- 以 [Final/B3](../../../../build/I02-D01-T01/Final/B3/) 为工作目录，运行签收目录的 `documents`、`recovery`、`cpu`、`state`、`combo`、`guard` 六个检查程序，均退出 0。保存期间改变主 View、替换目标或原根时均未误切或误写。锁定恢复后八组记录与正常顺序相同，P7 保留 new、old。损坏输入不发布，五组修复重试通过。两种宽度下 24 组失效按下未重放，新点击与两组键盘操作各生效一次，六组告警切换时 Import Model 仍在 y=281。
- 以无关目录为工作目录，在含中文与空格的搬移副本执行 [native.py](../../../../build/I02-D01-T01/Final/native.py) 与 [selected.py](../../../../build/I02-D01-T01/Final/selected.py)。隐藏运行 1280 × 720、缩放 1、vsync 1、预热 3、样本 2，场景均为 `Assets/Scenes/ForwardReference.scene.json`。GL 安装默认根票据 212、213，VK 显式甲根 234、235，VK 显式乙的 Assets 236、237。安装与甲的场景摘要前缀 `da5a26a3e365d3e9`，乙为 `f0ccbedc176cf33a`。分别核对请求、实际根、场景、模型与外部二进制、EXR、程序和五个已加载 Shader 包。三次均呈现叠加与受光，12 个可见图元、3 盏灯，画布 602 × 556，有效矩形 `[0,52,602,451]`。个人记录和布局的内容与修改时间均未变。
- 合法帮助退出 0。相对或重复项目、非法后端与格式等十组语法错误退出 2。零宽及超出宿主范围的高度由宿主拒绝并退出 1。失效项目限轮启动退出 1。VK 采样分别给出[根不存在](../../../../build/I02-D01-T01/Final/unresolved.out)与[场景缺失](../../../../build/I02-D01-T01/Final/missingScene.out)的首因，前者根未知，后者保留确认根。各退出 1，均无已打开场景和样本。
- 复用[A1](#a-checks)的两配置开发与安装、权限、热重载、原生窗口操作及受控在途检查，[A2](#a2-checks)与[B2](review-signed.md#b2)的跨进程重入、布局和真实设备候选退休，[A3](#a3-checks)与[B3](review-signed.md#b3)的损坏记录、实际窗口和复核结果。仅沿用未受后续改动影响的结论。菜单时序检查止于意图交付，实际选择器、画面和重开另有上述原生证据。本次未重建 Debug 或重跑可见窗口全矩阵。早期 Debug 采样超时记录保留，短采样只覆盖 Release。GL 默认入口复查了 [宿主分派](../../../../Platform/DeviceHost.cpp#L350)及 exe 导入表，未在移除 Vulkan 加载器的环境实跑。未测其他设备或多进程并发写同一用户文件，不作性能结论。

### OpenSpec verify · select-and-switch-project-roots

按 `spec-driven` 的 status、apply 跟踪清单和八份上下文核对提案、设计、任务、五份增量及直接消费者。下表场景数含三条修改要求中保留的十个原场景。

| 增量 | 要求 / 场景 | 实现与验收依据 |
|---|---|---|
| [project-baseline](specs/project-baseline/spec.md) | 1 / 2 | [开发定位生成](../../../../Runtime/CMakeLists.txt#L33)、[安装标记](../../../../Runtime/CMakeLists.txt#L147)与[读取](../../../../Runtime/Resources.cpp#L107)。1.1–1.3、2.4、4.3 核对两配置的缺件恢复、仓库素材、搬移和工具来源 |
| [runtime-lifecycle](specs/runtime-lifecycle/spec.md) | 5 / 18 | [参数](../../../../Runtime/Main.cpp#L180)、[选择与重选](../../../../Runtime/Main.cpp#L728)、[目录身份](../../../../Engine/Core/ResourceIO.cpp#L283)、[模型依赖](../../../../Engine/Asset/GltfResources.cpp#L167)、[源复核](../../../../Engine/Asset/SourceVerification.cpp#L28)、[浏览器重置](../../../../Editor/Session/AssetBrowser.cpp#L227)。1.2、2.1–2.4、3.3–3.4、4.1–4.3 与本次复跑覆盖默认和显式根、缺类、拒绝、迟到结果、固定采样与搬移 |
| [editor-session-input](specs/editor-session-input/spec.md) | 2 / 4 | [菜单](../../../../Editor/Panels/ProjectMenu.cpp#L49)、[选择器](../../../../Platform/FolderPicker.cpp#L47)、[回交](../../../../Runtime/Main.cpp#L398)、[最近记录](../../../../Editor/Session/RecentProjects.cpp#L113)。3.1、3.5–3.6 与 CR-001–004 复验核对同根、取消、失焦、重开、移除及故障恢复 |
| [scene-document-persistence](specs/scene-document-persistence/spec.md) | 2 / 6 | [请求](../../../../Editor/Session/SceneDocuments.cpp#L527)、[保存后提交](../../../../Editor/Session/SceneDocuments.cpp#L567)、[会话交接](../../../../Editor/Session/EditorSession.cpp#L846)、[落盘复查](../../../../Engine/Core/ResourceIO.cpp#L852)。2.3、3.2–3.4、4.3 和文档复跑覆盖放弃、保存、取消、期间修改、互斥、只读及越界 |
| [render-frame-statistics](specs/render-frame-statistics/spec.md) | 1 / 2 | [采样来源](../../../../Runtime/Benchmark.cpp#L68)与[报告](../../../../Runtime/BenchmarkReport.cpp#L488)。4.1–4.2、CR-005 和同版双项目对照核对内容身份、有效布局、失败字段与零样本 |

**完整性**　四类工件齐全。8 条新增、3 条修改，无移除或重命名。**正确性**　11/11 条要求均有实现依据，32 个场景逐项核对，实际运行、复用和静态核对范围如上。**一致性**　[五项设计决定](design.md#locations)与实际所有权、失败回退、文档交接和采样报告一致。开发默认项目改变，旧 exe 同级项目可显式选择。安装默认、场景 v1 引用及原采样条件保留。

归档前任务检查有两项未完成提示。8.2 要执行归档，8.3 要在移动后核对。按维护者指定的[收尾顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)分别完成后再勾选。未发现缺失实现、场景遗漏、设计偏差或额外改进项。

<a id="archive-result"></a>
## 归档结果 · 2026-12-29

- **规格同步**　按 status 列出的五份增量逐项对照原文，均需同步。编辑器与文档各新增 2 条要求，构建与采样各新增 1 条，运行入口新增 2 条并原位修改 3 条。五份主规格合计从 120 条要求、313 个场景变为 128 条、335 个场景。原有 Purpose、未修改的要求和原场景均保留。[回读对照](../../../../build/I02-D01-T01/Final/specs-check.json)确认 11 个目标正文及场景各匹配一次，待合入 0。单项 change、五份主规格分别通过严格校验，主规格 57/57，[归档前全量](../../../../build/I02-D01-T01/Final/synced-all.json) 58/58。
- **归档**　[移动前跟踪](../../../../build/I02-D01-T01/Final/synced-progress.json)为 22/24，仅余 8.2 与 8.3。执行 `openspec archive select-and-switch-project-roots --skip-specs --yes --json`，[回执](../../../../build/I02-D01-T01/Final/archive.json)确认 `specsUpdated=false`。[移动前](../../../../build/I02-D01-T01/Final/before-move.json)与[移动后](../../../../build/I02-D01-T01/Final/after-move.json)的 10 份工件逐字节一致，含配置、提案、设计、任务、五份增量及阅读副本。随后只重定位文内链接与追加本次收尾记录。归档[双签副本](review-signed.md#b3-signoff) SHA-256 为 `1d0e02ab9641336274226bda79819dc906f462a7d1543c7b005a93d5e4811042`。
- **承接**　[计划 T01](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t01)仅由本 change 承接。[I01-D02 前置](../2026-12-29-visualize-and-link-editor-diagnostics/tasks.md#d02-acceptance)已通过。[I01-D01-T03 留下的跨项目核对](../2026-12-21-integrate-editor-icons/tasks.md#archive-result)已用工作区实际切根补齐，程序图标与项目素材来源分开。[I02-D01-T02](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t02)可由维护者调度，承接场景浏览、检索筛选及打开入口。T03–T05 的预览、放置和指派仍待前置，D01 未到整体验收，I02 保留在活动计划。
- **移后复核**　[活动列表](../../../../build/I02-D01-T01/Final/archived-list.json)为空，[全量严格校验](../../../../build/I02-D01-T01/Final/archived-all.json) 57/57 通过。五份主规格和五份增量再次逐条匹配。已更新[当前工作](../../../../Docs/Iteration.md#current-stage)与 T01 计划行。[迭代更新后的检查](../../../../build/I02-D01-T01/Final/links-iteration.json)覆盖 23 份工件、说明及模板，725 处本地链接含 325 处锚点，未发现失效目标。迭代索引与后续任务状态不变。
- **完成情况**　移后完成 8.2、8.3，24/24 项均有责任方记录。OpenSpec verify 的两项未完成提示已解除，未留阻断项、警告或建议。复位前再核对签收原件、产品与构建输入、Git 差异、工件、链接、任务数和严格校验。通过后用[模板](../../../../Docs/CodeReview.md.tpl)复位，Git 交维护者提交。
