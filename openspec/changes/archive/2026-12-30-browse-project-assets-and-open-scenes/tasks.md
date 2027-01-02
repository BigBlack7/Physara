# Tasks

[I02-D01-T02](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t02) · [前置验收](../2026-12-29-select-and-switch-project-roots/tasks.md#archive-result) · [提案](proposal.md) · [设计](design.md)

2026-12-29 提案基线 `v2.0@8fbbb5ea3f0264301faf1f8c965a5091e3ded8f9`。创建前工作区干净，活动 change 为空。本 change 单独承接 T02。提案后维护者已另行授权实施，A 本次止于交审。下列各项由相应会话取得证据后勾选。

复用 [I01 图标检查](../2026-12-21-integrate-editor-icons/tasks.md#a-checks)的过滤、末行和两端观察方法，以及 [T01](../2026-12-29-select-and-switch-project-roots/tasks.md#final-verification) 的项目、菜单、同名来源与未保存检查方法。旧证据未覆盖新增目录、场景卡片和选择器。按[验证规则](../../../../.agents/skills/physara-verification/SKILL.md)核对输入身份及复用范围，关联候选、命令、配置、目标路径、画面与操作结果。新增测试、临时程序、故障副本和隔离的个人设置只放在 `build/I02-D01-T02/`，仓库素材只读。相同版本和条件下的一次操作可同时证明多项要求。

## 1. A · 发布当前项目的浏览目录

- [x] 1.1 按[扫描设计](design.md#catalog)扩展受控枚举与名称快照。用非项目工作目录、只读项目、合法空目录、缺类、嵌套同名文件、仅后缀大小写不同、无主名或后缀错误的文件、普通 JSON、模型外部依赖、工具输入与重定向项对照。核对真实项目和名称规则，损坏正文仍按合法名称可见，浏览未读正文、加载依赖或写入项目。
- [x] 1.2 分离场景和原资源的完整性证据。分别让一侧超量，另测不可读子目录、导航记录截断和原路径换向。记录实际边界和原因，核对[部分结果](specs/editor-asset-browser/spec.md)不误报缺失。保持完整资源刷新对已消失模型、等待实例化及固定版本的原判定。对照原纹理与环境仅改大小写、同一来源不同拼写先失败后恢复、大小写敏感目录的独立文件，检查登记复用、选择与一次卸载。
- [x] 1.3 接入当前项目的一次扫描、取消与发布。控制重复刷新、旧结果迟到、停机和切根。核对取消或失败后仍能分辨旧快照并重试，切换失败不丢原目录，成功切换后同名目标不继承旧结果。按实际变化补充公开声明及[资产归属](../../../../Docs/Architecture/Scene.md#asset-types)的长期说明。

## 2. A · 查找、排布与安全操作

- [x] 2.1 按[导航设计](design.md#views)实现项目入口、目录树、面包屑、原文搜索与类型交集。实点多层目录及祖先，检查四类、空结果、逐项清空和回退。用同名、长名、空格、中文与 `###` 对照名称、父目录线索和完整原始路径，确认无实体选择、历史或文档变化。
- [x] 2.2 按[显示设计](design.md#layout)完成列表、可缩放网格与文件夹、场景标识。常规及窄窗口实际拖动底区、切页、改变缩放并滚到末尾。用足以超过五行、末行不足整行的集合核对行列、裁剪、焦点和真实命中。图标未就绪时可凭文字操作，反馈长短变化不移动操作目标。
- [x] 2.3 复用版本化缩略图。用已加载模型、图片与 EXR，混入目录、场景和未加载项，检查放大缩小、超过预算、滚出、全裁剪、隐藏、卸载及旧结果迟到。记录可见范围、作业和缓存，核对比例与类型退路、无自动加载、无旧像素错配。两端实际图标和已发引用的证据可与 4.2 共用。
- [x] 2.4 按[目标资格](design.md#eligibility)约束选择、详情、Load、Refresh source、Unload、Instantiate 和模型候选按钮。先选已加载贴图再筛模型，检查当轮不可误卸载。按下后换目录、重排、同位置换项再释放，确认登记、源 scene、候选号与场景未被误用。清空过滤后一次新操作只命中明确来源。
- [x] 2.5 回归已接纳的独立导入和刷新候选，区分过滤与完整刷新确认删除。用 Scene status 的冲突和导入失败入口定位被过滤的模型，核对父目录、滚动位置、源 scene、仍待扫描与无法定位的提示。按[用户指南](../../../../Runtime/Runtime.md#import)补充实际导航、搜索、缩放和恢复步骤，照文档完成一次找回。

## 3. A · 选择并打开场景

- [x] 3.1 按[输入增量](specs/editor-session-input/spec.md)接入同一目录与场景选择器。分别以底区收起且无快照、Assets 过滤模型、已在场景子目录为起点，用 File、Ctrl+O 与 Open 重试检查一致范围和导航。取消后核对停靠与原查询，刷新失败或截断时核对原因、手输兼容和重试。
- [x] 3.2 按[打开设计](design.md#open-scene)接入单击、双击、Open 按钮和 Enter。列表与网格各实点场景，观察实际操作号与打开次数。覆盖搜索中 Enter、Repeat、双击中换项、弹层关闭、失焦、文件占用期间按下后松开、活动手柄及相机捕获。确认无穿透或重放，文件夹和非场景类型不触发 Open。
- [x] 3.3 让已选路径、粘贴或输入的相对路径与最近场景共用[文档打开](specs/scene-document-persistence/spec.md)。用同名异内容、含空格或中文的目录及超过原输入框容量的合法路径核对目录选择结果，确认无截短、无误开。对照已有的取消、进度、路径和最近记录。越界、目标消失、损坏正文或缺依赖时原文档、选择、主 View 和历史仍可用，修复后可重试。
- [x] 3.4 在已命名与未命名脏文档核对保存后继续、放弃和取消。令确认期间目录重排或版本变化，复验保存失败、保存期间再编辑、保存成功后打开失败。逐一核对真实保存文件、原件、确认版本、活动路径及两步回执，未成功打开不登记，旧决定不改投另一文件。
- [x] 3.5 更新[随包打开步骤](../../../../Runtime/Runtime.md#example)、故障恢复和受影响的[安装检查](../../../../Docs/Build.md#scene-files)及[参考场景说明](../../../../Assets/README.md#forward-参考场景)。照指南从菜单和浏览器分别免输路径打开并核对实际来源。确认 Save As、Import Model、最近入口和手输场景路径仍可用。

## 4. A · 联合自检与交审

- [x] 4.1 按[构建说明](../../../../Docs/Build.md#developer-build)构建受影响的正式目标，记录配置与产物身份。在无关工作目录启动开发版，实际找到 ForwardReference、Gallinera Table、Camera、brain 纹理和 EXR，双击打开参考场景。对照基线记录打开所需操作、手输路径次数、当前路径、实际受光及错误反馈，不以旧截图或按钮存在代替结果。
- [x] 4.2 在[搬移后的 Release](../../../../Docs/Build.md#runtime-install)用默认 OpenGL 与显式 Vulkan 核对实际窗口，覆盖含中文和空格的两个同名异内容项目。结合 2、3 组操作，记录配置、设备、缩放、窗口与面板尺寸、选定文件、合成画面和匹配的呈现。滚动、隐藏、换根及退出时核对在途引用安全与同名来源隔离。只验功能，不评价提速。
- [x] 4.3 对照三份增量和[试用 08、23](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)中 T02 的部分，核对实际差异、未跟踪输入、链接与 OpenSpec 单项和全量严格校验。按[审查规范](../../../../.agents/skills/physara-review/SKILL.md)在[问题单](review-signed.md#handoff)登记基准、候选、暂存与未暂存变动、消费者、检查入口、结果及限制，按[调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)建议 B 档位、模型与理由。更新计划和迭代入口，停在待 B 首审。

<a id="a-checks"></a>
## A1 · 2026-12-29 实施与自检

维护者单独授权 A 实施 T02。A 实际模型与推理级别待确认，B 尚未调度。见[本轮交接](review-signed.md#handoff)和[候选清单](../../../../build/I02-D01-T02/candidate.json)。本节路径以本机 [build/I02-D01-T02](../../../../build/I02-D01-T02/) 为准。检查文件均独立于产品工程。

### 身份与复跑

- **构建**　Windows x64，VS 2022，MSVC 19.44，Release 静态 CRT。从空目录执行 `cmake -S . -B build/I02-D01-T02/p -G "Visual Studio 17 2022" -A x64 '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded$<$<CONFIG:Debug>:Debug>'`，再执行 `cmake --build build/I02-D01-T02/p --config Release --target Physara --parallel 12 -- /nr:false`。以 [ui4.log](../../../../build/I02-D01-T02/ui4.log) 对应的程序和库为准。安装至独立空前缀后整体搬到 `搬移 安装/r2`，439 份文件。开发与安装 exe SHA-256 同为 `baec01388ebe2898303ada285f01c41f48c18d46a5ce7a57c41047de3c1d95ac`，两处默认来源分别为开发树和随包项目。
- **输入**　使用[参考输入](../../../../Assets/README.md#forward-参考场景)和 [fixtures.py](../../../../build/I02-D01-T02/fixtures.py) 的隔离项目。甲、乙末级均为 Studio，场景同名，摘要前缀分别为 `da5a26a3e365d3e9` 与 `f0ccbedc176cf33a`，乙含不同几何来源、贴图和 24 lux 灯。另置同名干扰工作目录。复跑写入场景请新建同等副本并隔离 LOCALAPPDATA，不在留证目录直接覆盖。原始字节与 [fixture.json](../../../../build/I02-D01-T02/fixture.json) 对照未变。
- **版本区分**　界面第一轮编译发现 ImStristr 的参数个数和变量遮蔽问题，已修正。窗口版 r1 的 exe 摘要前缀为 `0ae778e4a6f2ba28`。发现 [Esc 同时关闭两层](../../../../build/I02-D01-T02/partial/afteresc.png) 后，调整 DocumentPanel 的子弹层按键归属及手输窗口尺寸。保留 [修正前输入](../../../../build/I02-D01-T02/pre-escape/)和回执。后文 r1 只复用未受影响的流程。最终版 r2 已重新构建、搬移、链接检查程序并回归两后端。
- **复核命令**　在仓库根执行 `python -X utf8 -B build/I02-D01-T02/candidate.py` 比对 A1 原件及清单，`python -X utf8 -B build/I02-D01-T02/audit.py` 核对输出。独立的 [regress.ps1](../../../../build/I02-D01-T02/regress.ps1) 和 [link.ps1](../../../../build/I02-D01-T02/link.ps1) 说明检查程序如何链接到同版库。复现实跑需使用独立输出目录，保留 A1 的原始日志与个人记录。

### 实测与适用范围

| 任务 | 检查与结果 |
|---|---|
| 1.1–1.3 | [scan](../../../../build/I02-D01-T02/scan.log) 96 项断言通过。独占打开一个场景正文期间仍可观察名称。甲项目列出 51 项资源，从 Scenes 内 14 个普通文件中识别 11 个场景。核对缺类、空目录、只读、拒绝列举、重定向、替换 Assets、取消及重扫。场景或纹理一侧单独超出 4096 个文件时另一侧保持完整。目录记录达到 4096 后仍发布文件。完整刷新证实缺失时，等待实例化失去提交资格，固定模型仍可读 |
| 2.1–2.2 | 从 [r1 目录树](../../../../build/I02-D01-T02/gl1/two.png) 选择 Two，Ctrl+O 和 File 都从该层进入。面包屑回上级后可区分三个同名结果，取消返回原目录。网格缩放从两列变三列，[最后一行](../../../../build/I02-D01-T02/vk1/lastpick.png)可选 Tiny 46。r2 复核[同名路径](../../../../build/I02-D01-T02/finalgl/entries.png)、[网格](../../../../build/I02-D01-T02/finalvk/grid.png)和 [686 × 476 窗口](../../../../build/I02-D01-T02/finalvk/small.png) |
| 2.3–2.5 | [rows](../../../../build/I02-D01-T02/rows.log) 99 项断言通过。用正式 ImGui 和会话库控制查询、裁剪、换代与输入，47 张已加载图片最多登记 32 项需求，列表可见 18 行。无图集时操作仍有效。定位、独立实例化、候选编号及完整刷新后固定内容符合原判据。r2 的 [已加载](../../../../build/I02-D01-T02/finalgl/loaded.png) → [筛选模型后点击旧卸载位置](../../../../build/I02-D01-T02/finalgl/protect.png) → [恢复](../../../../build/I02-D01-T02/finalgl/return.png) 保留同一贴图、CPU 代与像素。r1 另核对实际卸载、模型状态、EXR 比例和隐藏 |
| 3.1–3.2 | [guard](../../../../build/I02-D01-T02/guard.log) 复跑两种宽度的菜单时序，24 组失效按下无重放、2 组键盘各触发一次、6 组告警变动不移动入口。另测被阻断的 Ctrl+O、搜索输入、行重排、受控输入失效与恢复、长按 Enter。r2 [目录超限](../../../../build/I02-D01-T02/fix/notice.png)后[一次 Esc](../../../../build/I02-D01-T02/fix/once.png)只关闭状态层，刷新后通过 [Enter path](../../../../build/I02-D01-T02/fix/path.png) 打开不在结果中的合法 ZZZ 文件 |
| 3.3–3.5 | [docs](../../../../build/I02-D01-T02/docs.log) 覆盖取消、放弃、复核失败、保存中再编辑、先保存后目标丢失、损坏正文、缺依赖、2201 字节路径与原项目写入边界。r1 从 [失败详情](../../../../build/I02-D01-T02/gl1/fail.png) 重试后打开中文目录和含 `###` 的名称，最近场景重开恢复独立保存的实体。r2 实际双击后只进入一次[未保存确认](../../../../build/I02-D01-T02/finalvk/target.png)，VKCheck 文件只含原 Empty Group，随后 [Open #2](../../../../build/I02-D01-T02/finalvk/status.png) 恢复参考场景。Save As 与 Import Model 对话框仍可进入 |
| 4.1–4.2 | r1 开发版在无关目录直接找到 [Gallinera Table](../../../../build/I02-D01-T02/dev1/table.png)、[Camera](../../../../build/I02-D01-T02/dev1/camera.png)、[brain 贴图](../../../../build/I02-D01-T02/dev1/brain.png)和 [EXR](../../../../build/I02-D01-T02/dev1/exr.png)。原流程需填写场景相对路径，现在从搜索结果双击或 File 选择后确认，均免输路径，各交付一次打开。r2 搬移版默认 GL 与显式 VK 在 1280 × 720、96 DPI 观察选择和受光。VK 从[乙 24 lux](../../../../build/I02-D01-T02/finalvk/blit.png)经实际目录选择到[清空浏览状态](../../../../build/I02-D01-T02/finalvk/root.png)，再双击打开[甲 96 lux](../../../../build/I02-D01-T02/finalvk/switched.png) |
| 4.3 | 按三份增量核对 7 条要求与 30 个场景。试用 08 的免输路径与 Enter、23 的筛选安全由本项覆盖。首屏与后续预览、拖放和指派仍按原计划。Git 暂存与工作区差异检查、新文件编码和本地链接检查通过。`openspec validate browse-project-assets-and-open-scenes --strict --json` 单项通过，`openspec validate --all --strict --json` 全量 58/58 通过。仅 A 交审，待 B 独立结论 |

### 设备回执与限制

- RTX 4080 Laptop，GL 621.01、VK 驱动原值 2604679168。正式 r2 从无关目录运行 `--hidden --width=1280 --height=720 --benchmark-scene=Assets/Scenes/ForwardReference.scene.json --benchmark-warmup=3 --benchmark-samples=2 --benchmark-vsync=1`，分别指定 `--backend=opengl` 和 `--backend=vulkan`。[GL](../../../../build/I02-D01-T02/opengl.json) 票据 202、203，[VK](../../../../build/I02-D01-T02/vulkan.json) 227、228。安装默认项目、实际场景与模型依赖、EXR、exe 和五个已加载包均匹配。画布 602 × 556，有效矩形 `[0,52,602,451]`，12 个可见图元、3 盏灯，有受光及 UI 呈现。只验证功能。
- [probe.py](../../../../build/I02-D01-T02/probe.py) 与 [thumb.py](../../../../build/I02-D01-T02/thumb.py) 在隔离的 Main 和 EditorSession 副本中控制预览需求、切换时机与暂时无目标，链接本轮 Runtime 对象和库。实际 [GL](../../../../build/I02-D01-T02/final-retire-opengl/replay.log) 199、205 与 [VK](../../../../build/I02-D01-T02/final-retire-vulkan/replay.log) 231、237 有提交与复制。首次切根各有一缓存和一待办，同名预览像素不同。旧文档读回过期、窗口读回完成，退出无在途拾取、错误或截图。GL 完成值为 0，依据槽复用、真实回执和退出判断。控制输入仅验证该时序，正式窗口另测。
- [回执核对](../../../../build/I02-D01-T02/audit.log)通过。七次可见运行共 95 张已登记窗口截图，r2 占 27 张。按实际后端、路径与回执区分复跑和复用。大小写改名、失败别名恢复有真实文件结果。系统拒绝为夹具开启大小写敏感属性，独立拼写只用了受控目录规则，未在原生大小写敏感目录重放。长路径经目录索引和文档入口核对，未逐字符手输。界面检查限本机，未重建 Debug、未测其它驱动或声明性能变化。

## 5. B · 独立首审与注释

- [x] 5.1 核对实际候选、规格和直接消费者。独立选择可推翻结论的检查，优先覆盖截断导致错误缺失、过滤后误操作、重复打开与未保存保护。记录实际配置、操作、画面、证据及限制，按原问题单登记正式编号或无发现依据。
- [x] 5.2 通读本轮涉及的完整第一方文件，按[注释约定](../../../../.agents/skills/physara-cpp/SKILL.md#annotation)补齐说明，记录文件范围和核对结果。验证注释差异不改变行为，行为问题交 A。

## 6. A · 整改与自检

- [x] 6.1 保留 B 注释与历史证据，按原编号独立判断、修正并重测触发路径及相邻消费者。无须修正时说明依据。更新候选、限制、回归结果与复核建议，交维护者调度 B。

- <a id="a-recheck"></a>**2026-12-30 · A2 自检**　[候选与限制](review-signed.md#a2) · [逐项复现、修正与回归](review-signed.md#问题与整改) · [复核入口](review-signed.md#a2-checks)。以正式 Release 重放取消、拖出与重新确认，检查窗口复用、候选退出、同名长路径的失败和保存后继续。11 组定向检查、默认 OpenGL 与显式 Vulkan 的窗口操作及原始回执核对通过。初次短等待的画面只用于判定操作，受光另经延长等待确认。等待 B 独立复核与双项结论。
- <a id="a3-checks"></a>**2026-12-30 · A3 自检**　[候选与复验入口](review-signed.md#a3) · [CR-004](review-signed.md#cr-004) · [CR-003](review-signed.md#cr-003)。两种窗口尺寸复验取消与确认，核对展开窗保留量、旧手势与目标正文。静态 CRT Release 同配置重试后通过，13 个驱动及两端搬移版回执核对通过。GPU 就绪交错由受控回执覆盖，设备实跑核对实际操作、画面与文件。未改验收范围，待 B 复核。

## 7. B · 复核与签收

- [x] 7.1 按最新差异逐项复核问题、回归及受影响注释。未通过沿原编号退回，误报由 B 有据撤回。问题关闭或撤回且证据充分后，对实际最终版本分别签收代码正确性和注释可读性，列明覆盖和限制。

## 8. A · 最终验证、规格同步与归档

- [x] 8.1 核对签收与产品、构建和未跟踪输入。缺签或输入变化时保留现场，交 B 复核。匹配后保留签收原件与只重定位链接的阅读副本，在本文件记录实际调度、候选身份、CR 处置、最终验证及限制。
- [x] 8.2 执行 OpenSpec verify，逐项核对实现、场景和设计。按已验证范围同步三份增量，保留原场景，核对没有遗漏或重复。单项及全量严格校验通过后归档此 change。
- [x] 8.3 按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)复查工件、链接、活动列表与严格校验，追加结果并更新计划与[当前工作](../../../../Docs/Iteration.md#current-stage)。全部成功才按模板复位问题单，失败保留现场。T03 交维护者调度，D01 和 I02 仍在进行，Git 由维护者提交。

<a id="final-verification"></a>
## A · 2026-12-30 最终验证

### 签收与候选

- 维护者调度原 A 会话实施、两轮整改及收尾。B1–B3 由同一独立会话完成。[建议档位](../../../../Docs/Iteration/AgentModels.md#review-tier)为开发 M（GPT-6.3 Astra，`xhigh`）、审查与复核 X（GPT-6.3 Astra，`max`）。双方实际档位、模型和推理级别待确认。以 [B3 正确性及可读性双签](review-signed.md#b3-result)为准。
- [CR-001](review-signed.md#cr-001) 取消穿透、[CR-002](review-signed.md#cr-002) 拖出后误开、[CR-005](review-signed.md#cr-005) 长路径失败目标由 B2 通过。[CR-003](review-signed.md#cr-003) 重开详情累积与 [CR-004](review-signed.md#cr-004) 就绪时取消误投确认经再次整改，B3 复核通过。五项均已关闭，无撤回或新增。
- 写入收尾记录前执行 [B3 核对](../../../../build/I02-D01-T02/B3/verify.py)。分支、基准与提案相同，暂存 0、未暂存 30、未跟踪 9。[签收清单](../../../../build/I02-D01-T02/Final/signed-inputs.json)的 39 份输入逐字节匹配，26 项产品和构建输入键 `ba75ac8406abf98d5d78cc91b4c738d3caa79d1d4f3f1b99ac0787d24b94a6b0`。与 [A3 / r4](review-signed.md#a3) 相比，产品仅 AssetPanel.cpp、PanelUi.cpp 与头文件 PanelUi.hpp 的注释变化。非注释内容、宏、续行、行号依赖、编码及行尾复查通过。另两份差异为问题单和 B 勾选 7.1 的[原任务](../../../../build/I02-D01-T02/Final/tasks.signed.md)。
- [问题单原件](../../../../build/I02-D01-T02/Final/CodeReview.signed.md)保留 61925 字节，SHA-256 为 `82af3b5f51f2e34fd95f256ffb77b683bf027114ccd24dbc95631ac39cca0938`。[阅读副本](review-signed.md#handoff)只按位置重写 417 个链接。[路径检查](../../../../build/I02-D01-T02/Final/paths.py)从原件重新生成期望内容逐字节比较。原件、命令和实测文件在本机 [Final](../../../../build/I02-D01-T02/Final/) 留存，不随产品交付。

### 本次复跑与复用范围

- 使用 B3 核对过的注释前 r4，未重新编译。Windows x64，VS 2022、MSVC 19.44，Release 静态 CRT。核对 26 份库、10 份对象、439 份安装文件和隔离副本。exe SHA-256 为 `dc6a227c727fd068a91428426b1f7a33b8cc87ab226f24d2f83520809f45fbfa`。首次构建 C1001、同配置重试成功的记录见 [B3 限制](review-signed.md#b3-result)，原因未确定。
- [隔离重跑](../../../../build/I02-D01-T02/Final/replay.json) B3 的 13 个检查程序和 A3 的 rows、controls、timing，16/16 退出 0。复核 [10 组打开结果](../../../../build/I02-D01-T02/Final/B3/input.log)、[4 组未保存决定](../../../../build/I02-D01-T02/Final/B3/decision.log)、[2048 / 2049 字节与修复重试](../../../../build/I02-D01-T02/Final/B3/edge.log)。[两处展开槽](../../../../build/I02-D01-T02/Final/B3/slots.log)隔离复用。[常规](../../../../build/I02-D01-T02/Final/B3/race.log)与[边界](../../../../build/I02-D01-T02/Final/B3/boundary.log)尺寸各三组只取消，旧版本、文档和历史未变。[主动确认](../../../../build/I02-D01-T02/Final/B3/history.log)三组各一次，18 → 28 条实体记录，撤销、重做及固定版本一致，依赖再改后拒绝采用。[排布](../../../../build/I02-D01-T02/Final/A3/rows.log) 99 项、[控件](../../../../build/I02-D01-T02/Final/A3/controls.log) 434 项与[时序](../../../../build/I02-D01-T02/Final/A3/timing.log) 9 组通过。
- [实际窗口](../../../../build/I02-D01-T02/Final/live.py)使用无关工作目录、独立项目和个人设置，1280 × 720、96 DPI。默认 OpenGL 中选中参考场景，Ctrl+O 后用 End、Enter [取消](../../../../build/I02-D01-T02/Final/cancel/cancel.png)，[仍为未命名](../../../../build/I02-D01-T02/Final/cancel/status.png)且选择保留。独立双击才[打开参考场景](../../../../build/I02-D01-T02/Final/cancel/confirmed.png)。显式 Vulkan 选中 Alpha，在 Beta 按下并拖出释放，按 Enter 后[选择器仍停在 Alpha](../../../../build/I02-D01-T02/Final/focus/after.png)。重新明确选择才[打开 Alpha](../../../../build/I02-D01-T02/Final/focus/confirmed.png)。两端均显示受光、Open #1 完成，操作前和中断后最近场景为空，仅成功后各登记对应文件，11 张截图原始像素与操作回执一致，退出 0。
- RTX 4080 Laptop，GL 621.01、VK 驱动原值 2604679168。沿用 4.2 的固定短采样参数。[GL 随包项目](../../../../build/I02-D01-T02/Final/bench-opengl-default.json)票据 208、209，[VK 显式乙项目](../../../../build/I02-D01-T02/Final/bench-vulkan-B.json)票据 233、234。同名场景的两份摘要、模型依赖、EXR 和五个 Shader 包各自匹配。画布 602 × 556，有效矩形 `[0,52,602,451]`，12 个可见图元、3 盏灯，受光和 UI 已呈现，个人设置未变。[74 份回执与输入](../../../../build/I02-D01-T02/Final/evidence.json)可用 [verify.py](../../../../build/I02-D01-T02/Final/verify.py) 从仓库根复查，问题单复位后加 `--reset`。
- [A1](#a-checks) 的目录、切根、图标及退休时序沿用原版证据。A1 旧脚本直接比较当前指南与 r2 会失配。[按版本复查](../../../../build/I02-D01-T02/Final/historical.py)仅将该指南输入定位到 A1 原件，r2 与 r4 分别匹配本版安装指南，[原有回执](../../../../build/I02-D01-T02/Final/historical.log)通过。另复查 [A2](#a-recheck)、[A3](#a3-checks) 对应版本的输入和回执。精确就绪交错及失焦用驱动控制，设备退休时序取 A1 隔离副本。系统拒绝开启原生大小写敏感目录，独立拼写仅验证了受控规则，大小写改名及别名失败恢复有真实文件证据。未测 Debug、其它设备，不作性能结论。

### OpenSpec verify · browse-project-assets-and-open-scenes

按 [status](../../../../build/I02-D01-T02/Final/verify-status.json) 和 [apply](../../../../build/I02-D01-T02/Final/verify-apply.json) 的 `spec-driven` 跟踪结果通读提案、设计、任务及三份增量。逐项对照主规格、实际消费者与回执。下表含修改要求中原有的 13 个场景。

| 增量与要求 | 场景 | 实现与证据 |
|---|---:|---|
| [editor-asset-browser](specs/editor-asset-browser/spec.md) · 导航与搜索 | 2 | [绑定与筛选](../../../../Editor/Panels/DirectoryView.cpp#L72)、[面包屑](../../../../Editor/Panels/DirectoryView.cpp#L256)、[树](../../../../Editor/Panels/DirectoryView.cpp#L498)及[行列裁剪](../../../../Editor/Panels/DirectoryView.cpp#L688)。2.1、2.2 和 rows 核对同名、交集、窄窗、缩放及末行 |
| 同上 · 当前结果的操作资格 | 3 | [来源资格](../../../../Editor/Panels/DirectoryView.cpp#L220)、[诊断定位](../../../../Editor/Panels/WorkspaceLayout.cpp#L271)、[候选处置](../../../../Editor/Panels/AssetPanel.cpp#L389)、[详情槽](../../../../Editor/Panels/PanelUi.cpp#L141)和[封存复查](../../../../Editor/Session/EditorSession.cpp#L1713)。2.4、2.5、CR-003、004 及 history 覆盖隐藏旧纹理、行重排、恢复来源、取消与明确确认 |
| 同上 · 有界目录 | 9 | [枚举](../../../../Engine/Core/ResourceIO.cpp#L535)、[分类缺失与发布](../../../../Engine/Asset/AssetManager.cpp#L198)、[场景名](../../../../Editor/Session/AssetBrowser.cpp#L49)、[换根](../../../../Editor/Session/AssetBrowser.cpp#L281)和[已受理工作](../../../../Editor/Session/AssetBrowser.cpp#L470)。1.1–1.3、2.5 和 partial 覆盖列名、独立截断、刷新与切根、完整缺失、固定版本、等待实例化、大小写与别名恢复 |
| 同上 · 图标与内容 | 3 | [可见条目](../../../../Editor/Panels/DirectoryView.cpp#L560)和[缩略图请求及消费](../../../../Editor/ImGui/AssetThumbnails.cpp#L250)。2.2、2.3、4.2 及 rows 覆盖文件夹与场景、已有预览优先、类型退路、裁剪、隐藏与预算 |
| [editor-session-input](specs/editor-session-input/spec.md) · 统一打开 | 3 | [命令](../../../../Editor/Panels/Workspace.cpp#L46)、[分派](../../../../Editor/Panels/Workspace.cpp#L1125)、[重试](../../../../Editor/Panels/WorkspaceFeedback.cpp#L528)与[选择器](../../../../Editor/Panels/DocumentPanel.cpp#L118)。3.1、3.2、4.1 及两端窗口确认底区收起、子目录、单次提交、部分结果与手输退路 |
| 同上 · 输入归属 | 2 | [激活目标](../../../../Editor/Panels/DirectoryView.cpp#L642)与[中断](../../../../Editor/Session/EditorSession.cpp#L1131)。3.2、CR-001、002、input 和 controls 覆盖文字、取消、失焦、换代、长按与文件占用期间的旧输入 |
| [scene-document-persistence](specs/scene-document-persistence/spec.md) · 工作区文档操作 | 8 | [原路径](../../../../Editor/Panels/DocumentPanel.cpp#L61)、[最近入口](../../../../Editor/Panels/ProjectMenu.cpp#L55)、[开始](../../../../Editor/Session/SceneDocuments.cpp#L402)、[保存后继续](../../../../Editor/Session/SceneDocuments.cpp#L508)、[发布](../../../../Editor/Session/SceneDocuments.cpp#L755)及[失败详情](../../../../Editor/Panels/WorkspaceFeedback.cpp#L605)。3.3–3.5、CR-005、decision 和 edge 覆盖保存与再编辑、关闭重开、取消、目标失效、可恢复失败及长路径 |

| 维度 | 结论 |
|---|---|
| 完整性 | 四类工件齐备。21/23 项完成，余下两项见下。新增 4 条要求、修改 3 条，无移除或重命名 |
| 正确性 | 7/7 条要求、30/30 个场景均有依据。实跑、历史复用及受控输入的界限见上 |
| 一致性 | [五项设计决定](design.md#catalog)与实际扫描责任、两份视图、目标复查、文档交接及布局相符。沿用 v1、相对路径、最近记录与停靠身份，无数据迁移 |

**归档前跟踪**　两项 CRITICAL 均为收尾步骤。[8.2](#L86) 在规格同步、严格校验与归档成功后勾选。[8.3](#L87) 在移动后核对工件、链接、活动列表、严格校验与迭代记录后勾选。无实现缺口或 WARNING。保留一项 SUGGESTION，窄窗下可在 Affected entities 增加 Shift 加滚轮横向查看提示，已有操作和实测见 [B3](review-signed.md#b3-result)。

<a id="archive-result"></a>
## 归档结果 · 2026-12-30

- **规格同步**　以 [status 列表](../../../../build/I02-D01-T02/Final/synced-status.json)中的三份增量为范围。[合并前](../../../../build/I02-D01-T02/Final/specs-plan.json) 7 条均待合入。[资产浏览](../../../specs/editor-asset-browser/spec.md)新增 2 条、原位修改 2 条，[工作区输入](../../../specs/editor-session-input/spec.md)新增 2 条，[场景文档](../../../specs/scene-document-persistence/spec.md)原位修改 1 条。合计 58 条要求、166 个场景变为 62 条、183 个场景。原 Purpose、未涉及的要求和全部原场景保留。[逐条回读](../../../../build/I02-D01-T02/Final/specs-check.json)确认 7 条正文与场景各匹配一次，待合入 0。change 和三份主规格分别通过严格校验，主规格 57/57，[归档前全量](../../../../build/I02-D01-T02/Final/synced-all.json) 58/58。
- **归档**　[移动前进度](../../../../build/I02-D01-T02/Final/synced-progress.json) 21/23，仅余 8.2、8.3。执行 `openspec archive browse-project-assets-and-open-scenes --skip-specs --yes --json`，[回执](../../../../build/I02-D01-T02/Final/archive.json)中 `archive.specsUpdated=false`。[移动前](../../../../build/I02-D01-T02/Final/before-move.json)与[移动后](../../../../build/I02-D01-T02/Final/after-move.json)的配置、提案、设计、任务、三份增量及阅读副本共 8 份，逐字节一致。随后重定位相对路径，按[源码行号核对](../../../../build/I02-D01-T02/Final/anchors.py)校正设计中的 25 个跳转，并补记本次收尾。保留[双签副本](review-signed.md#b3-result)的历史行号，归档版 SHA-256 为 `389e0297a380a0d40ba4060ecb39c31e4b490956eeee35ee3fbb772f463c26ba`。
- **承接**　[计划 T02](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t02)仅由本 change 承接，[T01](../2026-12-29-select-and-switch-project-roots/tasks.md#archive-result)已归档。[I01-D01-T03](../2026-12-21-integrate-editor-icons/tasks.md#archive-result) 与 [T04](../2026-12-22-unify-editor-actions-and-feedback/tasks.md#d01-acceptance)留下的文件夹与场景卡片已核对。[试用 08、23](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)本次完成免输路径、Enter 和过滤防误操作。首屏留给 I03-D01-T04。[I02-D01-T03](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t03) 纹理与 EXR 预览已具备前置，待维护者调度。模型预览、放置与指派按 T04、T05 顺序承接。D01 尚未到整体验收，D02 等待 D01，I02 保留在活动计划。

- **移后复核**　[活动列表](../../../../build/I02-D01-T02/Final/archived-list.json)为空，三份主规格分别通过严格校验，[全量](../../../../build/I02-D01-T02/Final/archived-all.json) 57/57 通过。[移后比对](../../../../build/I02-D01-T02/Final/archived-specs-check.json)确认三份增量均已合入，无需再次同步。更新[当前工作](../../../../Docs/Iteration.md#current-stage)与 T02 计划行，保持后续任务和迭代索引不变。[迭代更新后的检查](../../../../build/I02-D01-T02/Final/links-iteration.json)覆盖 19 份工件、主规格、说明与模板，933 处本地链接含 458 处锚点，未发现失效目标。
- **最终结论**　8.2、8.3 已按顺序完成，23/23 项均有责任方记录。OpenSpec verify 的两项收尾提示已解除，7 条要求、30 个场景与五项设计决定核对通过。无未关闭问题或警告，保留 B 的一项非阻塞建议。复位前复查签收原件、产品与构建输入、差异、归档、链接、活动列表及严格校验，全部成功后用[模板](../../../../Docs/CodeReview.md.tpl)复位。由维护者提交 Git。
