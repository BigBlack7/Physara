# Code Review

[当前工作](../../../../Docs/Iteration.md#current-stage) · [审查规范](../../../../.agents/skills/physara-review/SKILL.md) · [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) · [调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)

<a id="handoff"></a>
## 本轮交接

| 项目 | 记录 |
|---|---|
| 状态、轮次与下一责任人 | 2026-12-21 · [B3 已分别签收代码和注释](#b3-acceptance)，五项 P2 全部关闭。待维护者调度 A 最终验证、同步与归档 |
| 完整任务编号、change 与审查边界 | [I01-D01-T02](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01-t02) · [improve-editor-readability-and-dpi](proposal.md) · [输入与布局](specs/editor-session-input/spec.md)及[文字合成](specs/editor-ui-rendering/spec.md) |
| A / B 会话及候选版本 | [A1](#a1) → [B1](#b1) → [A2](#a2) → [B2](#b2) → [A3 候选](#a3) → [B3 签收版](#b3) |
| A 建议的审查档位 | **Y · GPT-6.3 Astra · `xhigh`**。核对跨 DPI 折行后的实际可见区域、过滤结果与 Runtime 限频读取。可用同一查询、原图和逐帧读数分别验证 |
| B 实际审查配置 | B1、B2、B3 · 同一 Codex 会话（GPT-6 系列），具体模型、档位和推理级别待确认 |
| 检查入口、覆盖与限制 | [B3 输入与复跑](#b3) · [CR-005 复验](#b3-log) · [A3 候选与限制](#a3) · [CR-005 对照](#a3-log) · [A3 自检](tasks.md#a3-checks) · [B2 反例](#b2-log) · [B2 正文](#b2) · [B1](#b1) |

<a id="b3"></a>
### B3 · 2026-12-21 独立复核

**已签收。** [CR-005 的过期查询](#b3-log)已通过，CR-001 至 CR-004 在 A3 上复跑通过。无新增正式问题，无撤回。沿用 [T01 前置和英文范围](#b1)，中文试用 21 已取消，不计通过，计划正文待 C 同步。

**签收版本**　`I01-D01-T02` · `improve-editor-readability-and-dpi` · `v2.0@541bdd9c6362412e2d9eb850df33903d7db0472b` 加 [A3](#a3) 工作区和 B3 两行注释。以下路径相对 `build/I01-D01-T02/`。

- 补注释前运行 `A3/manifest.py` 和 `A3/readcounts.py`。核对 `A3/handoff.json` 的 SHA-256 为 `9f42294c1605411138bdfadc655b13e91e2422a8ccad9458016be94a1b5636f9`。空暂存、20 份未暂存、8 份未跟踪，含 14 份产品输入。核对双配置程序、各 27 份库、381 个包、登记夹具和 73 项本轮回执。对照 B2，只有 `DrawLog` 的需求判断、问题单与 tasks 有变化。
- `B3/before/` 留存上述 28 份文件及与 HEAD 一致的 `Editor/Diagnostics/Panels.hpp`。B3 补写该头和同名实现各一行说明，另更新本单与 B 任务。最终空暂存、21 份未暂存、8 份未跟踪。15 份产品文件逐份摘要见 `B3/products.json`，清单 SHA-256 为 `8c5d395529d82620397f28935b94bc385d63980ec83fb460be3a2f8f2d53f154`。从仓库根执行 `python -B build/I01-D01-T02/B3/verify.py` 核对签收输入、历史、原图状态及逐帧读数。A3 原清单保留用于核对补注释前的版本。

**独立复跑**　Windows x64，96 和 144 DPI。按清单复制并校验 A3 Release 程序、381 个包和 23 份夹具，各用独立设置目录。运行 `B3/replay.py candidate log path tree slots asset`，五次均正常退出。各目录保留 `state.jsonl`、客户区原图和原始输出。重放需核对显示器位置、DPI 和前台焦点，另用新输出目录。

| 原编号 | A3 实机结果与 B3 原图 |
|---|---|
| CR-001 · Vulkan | 740×430 跨屏，输入前可见路径末尾和插入点。选区替换后两步撤销，打开原场景并取消下一次打开，仍为 48 lux。见 `path/{end,selection,undo,read,cancel}.png` |
| CR-002 · OpenGL | 16 级树在默认宽度可展开、收起，原空白处选中 01，邻行 10 为 16 cd，滚至末行点中 Spot。见 `tree/{first,second150,fold150,unfold150,lastHit}.png` |
| CR-003 · OpenGL | 416 与 290 宽右栏均能读全 G/B，点击折行只收起目标槽，Normal 保持展开。见 `slots/{large,neighbor,tiny,toggle}.png` |
| CR-004 · OpenGL | 740×430 下 Unload 完整可见，禁用点击无效，加载后可卸载，重选模型 10 显示 Unloaded。见 `asset/{small,disabled,loadedWide,beforeUnload,afterUnload,reselected}.png` |
| CR-005 · Vulkan | [汇总、过滤、末行与隐藏状态](#b3-log)均通过。见 `log/` |

**复用及限制**　复核 A3 的双配置构建日志、双端启动记录及 Release 原始样本。OpenGL 票据 219–224，Vulkan 238–243，均为 602×601、有效矩形 [0,75,602,451]、Forward、AA None、叠加开启、12 个绘制项及 3 盏灯。仅作功能证据。未改的图集、拾取与截图路径沿用 [B1](#b1) 证据和限制。B3 未重跑 Debug、安装、图集换代或长基准，未注入日志读取或驱动失败。

<a id="a3"></a>
### A3 · 2026-12-21 再交复核

**交审范围**　[CR-005](#a3-log) 的剩余反例成立。保留 B2 的六份产品注释、四项通过记录和退回依据。CR-001 至 CR-004 的输入框、树投影、贴图槽和资产操作未再改变，沿用 [B2 实跑](#b2)。本轮只调整 Log 的快照需求，未改验收范围。

**候选**　`v2.0@541bdd9c6362412e2d9eb850df33903d7db0472b` 加工作区。暂存为空，20 份未暂存、8 份未跟踪，文件集合沿用 [A2](#a2) 和 [A1 明细](#a1)。14 份产品输入含未跟踪的 `Editor/Panels/PanelUi.{cpp,hpp}`。相对 B2 落盘版本，仅 [Editor/Diagnostics/Panels.cpp](../../../../Editor/Diagnostics/Panels.cpp)、本问题单及未跟踪的 [tasks.md](tasks.md#a3-checks) 有变化。构建输入中的 CMake、依赖与着色器未另改。

**核对入口**　以下相对 `build/I01-D01-T02/A3/`。动手前已跑 `../B2/verify.py`，核对 A2 清单、B2 注释与原始回执。`before/` 和 `b2.json` 保存 B2 的 28 份交审输入及 113 项脚本和证据的摘要。`handoff.json` 登记本轮 `base / staged / tracked / extra / products / deltaFromB2 / build / evidence`。B 补注释或重建前，从仓库根运行 `python -B build/I01-D01-T02/A3/manifest.py` 核对实物，再运行 `python -B build/I01-D01-T02/A3/readcounts.py` 复查逐帧计数。请保留原清单和回执。

- `release.log`、`debug.log` 和 `final/` 对应正式构建，两配置各 27 份库和 381 个包。Release 程序 SHA-256 为 `1e11fe617bb165eff657ea10292bcc33bc38428ec33701c9323f4692067eecc9`，Debug 为 `dab8d483d3dbe75c9976863d6bbdd13c4a475d3dd61e976c74078f465a8d5929`。
- `log.py control log-control` 和 `log.py final log-final` 分别运行 A2、A3 的隔离副本。`state.jsonl`、原图、`marks.jsonl` 与 `out.log` 一起看。标记记录截图附近最近一条完整输出，按宿主序号关联，票据单独核对。重跑请用新输出目录，先确认屏幕位置、缩放与焦点。
- 本轮 Log 实操限 Windows x64、Vulkan Release、96 → 144 DPI。`smoke.py` 另查双端两配置，见[自检](tasks.md#a3-checks)。未注入日志读取失败，未重跑安装、图集换代或性能长测。建议维持 [Y 档](../../../../Docs/Iteration/AgentModels.md#review-tier)，请 B 核对可见性、限频、裁剪注释及最终候选，双项签收待 B。

<a id="b2"></a>
### B2 · 2026-12-21 独立复核

**退回 A 整改 CR-005。** 汇总折行已能读全，但只露出汇总时，匹配数和保留量会停在旧快照。已用两版正式程序对照复现。[原编号](#b2-log)下保留 A2 已通过的部分。其余四项通过，无撤回，未签收。

**候选核对**　`I01-D01-T02`，前置 T01 已归档，change 为 `improve-editor-readability-and-dpi`。按[英文范围](design.md#scope-decision)复核。以下本地路径相对 `build/I01-D01-T02/`。补注释前执行 `python -B build/I01-D01-T02/A2/manifest.py`，清单 SHA-256 为 `fa24f8b64678c3388b22af3efc23280cb03d31a4c2856a92f0675dfb0b94c815`。另核对 [A2](#a2) 的分支、完整 HEAD、空暂存、20 份未暂存及 8 份未跟踪文件的集合和字节、14 份产品输入、两配置程序、各 27 份库和 381 个包、夹具及 208 项登记证据。与 `A2/before/` 和基准比对，实际变动为 6 份产品文件、5 份文档，无额外输入。`B2/before/` 留存本轮注释前的 28 份交审文件。

**实跑**　Windows x64，独立设置目录，96 和 144 DPI。按清单从 `A2/final/` 复制并校验 Release 程序、包和夹具。运行 `B2/replay.py candidate log path tree slots asset`，Vulkan 验证日志和文件框，OpenGL 验证深层级、贴图槽与资产。另用 `B2/compare.py` 在相同的客户区、底区高度和缩放下对照 A1、A2。七次均正常退出。下方 B2 证据相对 `B2/`，各组保留 `state.jsonl`、客户区原图及原始输出。重放需另设输出目录并确认屏幕位置、焦点和 DPI。

**复用与限制**　核对 A2 两套构建日志、长过滤框跨屏图、`readcounts.py` 和 `smoke-Release-*/out.log`。双端各 6 个成功样本，画布 602×601，有效矩形 [0,75,602,451]，Forward、AA None、叠加开启、12 个绘制项及 3 盏灯。复查随包指南已改为 View Settings 下的 Shadows。保留 B1 对未改的图集上传、截图来源及拾取资格的证据和限制。未重跑 Debug、安装、性能长测或图集换代，不将历史画面当作 A2 变更区域的复验依据。

<a id="a2"></a>
### A2 · 2026-12-21 整改后交复核

**判断与范围**　[本次任务](tasks.md#a2-checks)的五项 P2 均成立，按[原编号](#问题与整改)分别记录自检。未撤回发现，未改英语界面及输入范围。额外核对非阻塞建议，已把[运行指南](../../../../Runtime/Runtime.md#view)的阴影入口订正为 `View Settings > Shadows`。不改变阴影设置行为。C 同步计划正文仍待办。

**候选输入**　`v2.0@541bdd9c6362412e2d9eb850df33903d7db0472b` 加本次工作区。暂存为空，20 份未暂存与 8 份未跟踪。相对 [A1 输入清单](#a1)，新增一份未暂存的 `Editor/Panels/ScenePanels.hpp`，未跟踪输入集合不变。B1 注释已保留。相对 B1 实际落盘的产品差异仅以下 6 份。

- `Editor/ImGui/GlfwPlatform.cpp`，复核活动单行框与宿主度量，兼查文件、Assets 和 Log。
- `Editor/Panels/ScenePanels.hpp`、`Editor/Panels/ScenePanels.cpp`，复核深度投影、箭头与相邻选择。`Editor/Panels/PhysicalInspector.cpp`，复核材质贴图槽的稳定身份和实际命中。
- `Editor/Panels/AssetPanel.cpp`，复核加载、刷新和卸载的排版与既有意图。`Editor/Diagnostics/Panels.cpp`，追到 `Runtime/FrameStatistics.cpp` 的日志快照请求与限频。
- 本轮文档增量为 `Runtime/Runtime.md`、本问题单、迭代入口及 I01 任务状态、本 change 的 `tasks.md`。B1 的 5.1 保持原样，A 本轮只勾选 6.1 和各 CR 的 A 栏。

**复验入口**　以下路径相对 `build/I01-D01-T02/A2/`。每条 A 修正记录中的脚本和证据子目录均在此处。`before/` 与 `b1.json` 留存整改前的 27 份输入。`handoff.json` 登记 `base / staged / tracked / extra / products / deltaFromB1 / build / evidence`。从仓库根运行 `python -B build/I01-D01-T02/A2/manifest.py` 只读复查。B 补注释前先核对真实工作区，勿重建这份清单。A1 及 B1 原件保留。

- `finalRelease.log`、`finalDebug.log` 和 `final/` 对应交审程序。Release SHA-256 为 `efdc2828745c36fe75044f289ed5df5870be42c3ae3b46947cfc20d0d8269597`，Debug 为 `0f343437d92553abdd45fd8aa8c6a325024c3b5f57cc2ce0e400596bf1ed0e1e`。两配置各 381 个包与 A1 相同。`prepare.py final` 按 B1 清单准备可写副本。
- Release 实机脚本使用 `common.py`、`operate.py`、`ui.py`。从隔离副本以 `python -B <脚本>.py final` 运行，复验时请用新目录并核准窗口坐标、缩放及焦点。`*-final/` 及 `smoke-*/` 为交审版回执。`*-run/` 只保留探索痕迹，首版的深度缩进上限已改为全树统一分配。
- **证据更正**　A1 的普通 Delete 脚本没有设置扩展键，`controls/restored.png` 仅显示选中文本，不证明清空。按 B1 指出的问题用扩展扫描码复查，见 `log-final/{assetsClear,assetsUndo,logClear,logUndo}.png`。当前切屏验证限于这台 Windows x64 的 96/144 DPI，两台不同缩放显示器的实际结果见 `state.jsonl`。不把短采样用于性能结论。未复跑未改动的安装、驱动异常及完整图集寿命矩阵，既有图集换代的观测和限制见 [B1](#b1)。

**复核建议**　[维持 Y](../../../../Docs/Iteration/AgentModels.md#review-tier)，GPT-6.3 Astra，`xhigh`。插入点随动依赖固定 ImGui 的编辑状态，缩进与多行命中要实点，日志刷新需区分可见摘要、列表和完全裁剪。可分项交叉验证，未改变图执行及资源寿命。请 B 复核原五项、注释和相邻回归，双项签收仍待 B。

<a id="a1"></a>
### A1 · 初次交审

**范围**　维护者已确认个人英文工作流并授权本 change。依据[决定](design.md#scope-decision)核对英文名称、路径、已有过滤与 UTF-8 原值。中文显示、输入法、字库交付不在本轮，原试用 21 不计通过。C 尚需同步计划正文。Hierarchy 搜索留在 I01-D02-T02。

**候选**　暂存区为空。`git diff HEAD` 加 `git ls-files --others --exclude-standard` 对照本项。目录均相对仓库根，下面列全交审时的相关输入。

- 未暂存产品 11 份。`Editor/CMakeLists.txt`，`Editor/ImGui/{GlfwPlatform,UiRenderer}.cpp`，`Editor/Diagnostics/Panels.cpp`，`Editor/Panels/{AssetPanel,DocumentPanel,PhysicalInspector,ScenePanels,Workspace,WorkspaceLayout}.cpp` 和 `Editor/Panels/ConfirmNumber.hpp`。
- 未跟踪产品 2 份。`Editor/Panels/PanelUi.hpp`、`Editor/Panels/PanelUi.cpp`。新文件是构建输入，初审请一并通读。
- 未暂存文档 8 份。`Docs/Architecture/{Scene,Output}.md`、`Docs/Build.md`、`Docs/Performance/OpenGLQualityCostBaseline.md`、`Runtime/Runtime.md`、`Docs/Iteration.md`、`Docs/Iteration/Active/I01-EditorWorkspace.md`、本问题单。
- 未跟踪规划 6 份。本 change 下 `.openspec.yaml`、`proposal.md`、`design.md`、`tasks.md` 及 `specs/{editor-session-input,editor-ui-rendering}/spec.md`。主规格无修改。`build/` 中测试文件仅为本地证据。
- `build/I01-D01-T02/handoff.json` 按工作区字节登记 `base / staged / tracked / extra / products / build / evidence`。可从仓库根运行 `python -B build/I01-D01-T02/manifest.py` 只读核对产品和登记证据。B 写注释前核对，保留原清单。Release exe SHA-256 为 `42d9972ffba8829d7b533012976250ca77a761453533845c522629a22ba1fb32`，Debug 为 `0a996533b8f86412d714e75dc0b98ebda695a59a0e124bfd3fdd503273fd1aa2`。

**直接消费者与检查入口**　以下相对 `build/I01-D01-T02/`。GUI 脚本使用本机桌面坐标和独立 `LOCALAPPDATA`，重跑请另设证据目录并确认窗口位置、DPI 及程序身份，勿覆盖 A1 的回执。

| 关注点 | 调用链与证据 |
|---|---|
| 逻辑坐标、字号与实际点击 | `Platform/GlfwInput.cpp` → `GlfwPlatform::BeginFrame` → `EditorSession::Advance`、`ActionRouter` 和 `ViewportImage` → `Runtime/PickReadbacks.cpp`。`last.py`、`observe.py`、`checks.py`、`overrides.py`，对应 `final-*`、`accepted-*`、`read-*`、`checks`、`overrides`、`stale-*` 和 `fails` 的原生图及 `state.jsonl` |
| 身份、窄栏、滚动与文件 | `PanelUi`、层级、属性、窗口菜单、Assets 和 Log → `Session/AssetBrowser.cpp`、`SceneDocuments.cpp`、`Commands/EditHistory.cpp`。`fixtures.py`、`details.py`、`fields/`、`controls/`、`narrow*/`、`smallstart/`，核对同名、字面井号、缺字、过滤和选择。`verify.py` 比较另存的名称、引用和照度 |
| 画面与上传 | `UiRenderer::Create/Complete` → `UiTextures::PlanUploads/PrepareUploads/Finish`、`Runtime/Frame.cpp` 及截图消费者。`accepted-*/Physara/Screenshots/`、`accept.ps1`、`accept.log`，另查 `probe.ps1`、`TextureProbe.cpp`、`cpu.cpp`、`cpu.log`、`stress.py` 和 `stress-*/err.log`。探针在本地副本追加取消后重试和观测，未进入正式程序 |
| 构建与短采样 | `finalRelease.log`、`finalDebug.log`、`stage.ps1`、`final/` 为交审构建，`verified.py`、`verified.log`、`verified-*/out.log` 核对正式固定采样、退出、画布与工作量。`previous/WorkspaceLayout.cpp` 可直接比对最后一次窄栏调整前后的复用范围 |

**限制**　主机为 Windows x64、RTX 4080 Laptop GPU。实际 96/144 DPI。仅改变帧缓冲比例的场景由 CPU 会话控制输入。双端切屏未发生物理图集换代，未注入驱动提交失败。只做短采样。两端旧版布局证据没有用作新版验收。无安装规则、Shader 或外部字体变动，未重做发布安装矩阵。

<a id="b1"></a>
### B1 · 2026-12-21 独立首审

**结论**　退回 A 整改 CR-001 至 CR-005。前置 [T01 已归档](../2026-12-21-establish-default-editor-workspace/tasks.md#archive-result)。按[维护者确认的英文范围](design.md#scope-decision)检查，试用 21 不计通过，计划正文仍待 C 同步。未启动复核。

**输入**　注释前运行 `python -B build/I01-D01-T02/manifest.py`，另逐项比较 Git 和文件字节。分支及 HEAD 与 A1 相符，暂存为空，19 份未暂存和 8 份未跟踪输入全部匹配。清单 SHA-256 为 `6b2262c08cebf870a9292c303a078ddecf807adde53bfa56ac114f7dd6aaa474`。核对两套 exe、库、各 381 个包、夹具和 419 项登记证据。下列路径相对 `build/I01-D01-T02/`。原清单保留，注释前的交审文件留在 `B1/A1/`。

**独立实跑**　Windows x64，96/144 DPI，独立 `LOCALAPPDATA`。按清单逐文件复制并校验 `final/` 的 Release 程序、包和资源到 `B1/`。正式程序的 4 组 OpenGL、2 组 Vulkan 操作均退出 0。见 `B1/replay.py`、`B1/caret.py`、`B1/filter.py` 及各目录的 `state.jsonl` 和原生客户区图。脚本使用本机坐标，重放时另设目录并核对窗口、焦点和 DPI。

- **过滤与按键**　`controls/restored.png` 仍选中查询文字。固定 GLFW 在 Win32 将 0x053 识别为小键盘小数点，Delete 需要 0x153。B 在已选灯时对两处查询使用 Ctrl+A 和扩展 Delete，Assets 恢复目录，Log 从零匹配恢复 256 行。Ctrl+Z 分别恢复 `model 1` 和 `NoSuchMessage`，F11 未进入专注，灯仍为 Key Light 01。见 `B1/filter-vulkan/{assetsClear,assetsUndo,logClear,logUndo}.png`。文件模态取消及重开另见 CR-001。
- **图集换代**　另用 A1 登记的 `PickProbe.exe`（SHA-256 前缀 `58232c7e5ff4`）和 `B1/growth.py`。核对 `TextureProbe.cpp` 与正式上传代码的差异、上一版底栏短标签差异。探针只用于上传协议观测。用扩展拉丁字符增加字形需求，带缩略图切屏，双端均从 512×128 扩至 512×256。取消准备后新图集仍为 WantCreate 且 token 为 0，重试在 GL 票据 207、Vulkan 票据 169 获得新身份和 OK。该批上传 628328 B，托管逻辑驻留从 270336 B 升到 794624 B，后续为 532480 B。往返及最小化恢复沿用新身份，未重复上传，均正常退出。见 `B1/growth-{opengl,vulkan}/{err.log,large.png,resume.png,again.png}`。

**复用及限制**　核对 `GlfwInput`、`EditorSession::Advance/MatchImage`、`ActionRouter`、`ViewportImage` 与 `PickReadbacks` 的输入归属、度量代和实际图像，核对 `AssetBrowser`、`SceneDocuments`、`EditHistory` 与诊断快照消费者。对照 `UiTextures`、`Frame.cpp`、UI Shader 和 `ScreenshotReadbacks` 核实上传确认及截图来源。

- 重跑只读的 `verify.py` 和 `accept.ps1`。双端另存的 18 个实体身份、名称、父级与模型引用相符，方向灯 96 → 48 lux。两次 FrameOutput 的受光点从 (27,49,56) 变为 (19,36,40)，自发光对照不变。调灯前桌面图较早，9340 个比较像素中 1820 个不同，该图不作同帧依据。调灯后选区一致，菜单、名称和过滤区每端 194658 个像素一致。ViewOutput 为 602×601，无工作区。复查旧图点选、就绪后同点选中及留边保持选择，见 `stale-*/` 与 `accepted-*/`。
- 复核 A1 构建日志、同名行和焦点图、窄栏重启布局及两份 `verified-Release-*/out.log`。RTX 4080 Laptop GPU，GL 间隔 1、Vulkan FIFO，各 6 个样本，画布 602×601、有效矩形 [0,75,602,451]，与复测说明一致。未重跑 Debug、安装或长基准，不作性能结论。独立帧缓冲比例仅有 CPU 证据。换代观测覆盖准备取消与有效重试，未注入驱动失败，未强制延迟旧票据或直接量测物理释放时刻。

<a id="问题与整改"></a>
## 审查发现与整改

以下位置按 B1 补注释后的行号，证据相对 `build/I01-D01-T02/B1/`。A 请保留注释、原编号和证据，并登记新候选及触发场景的复验结果。

### CR-001 [P2] 文件框跨屏后看不到活动插入点

- **位置与依据**　[DocumentPanel.cpp](../../../../Editor/Panels/DocumentPanel.cpp) 189–193、231–254，[GlfwPlatform.cpp](../../../../Editor/ImGui/GlfwPlatform.cpp) 415–431。见[输入增量](specs/editor-session-input/spec.md)的路径编辑和跨屏场景。
- **触发与影响**　在 Open Scene 输入 `Assets/Scenes/Light Final vulkan.scene.json`，插入点留在末尾。保持 740×430 客户区从 96 移到 144 DPI。原来可见的末尾被裁到 `Light Final v`，输入 Z 后才滚到 `.jsonZ`。焦点仍在，用户看不到下一字符将落在哪里。删除 Z 后能打开原文件。见 `caret-vulkan/{sameScale,newScale,edit,confirmedDraft,opened}.png`，另见 `input-opengl/{input,dpi}.png`。
- **修正与复验**　字号和框宽已改变，活动输入的横向滚动仍沿用旧位置。固定 ImGui 的 `InputTextEx` 仅在 `CursorFollow` 生效时跟随插入点。请让度量变化后立即看见当前编辑位置，保留原文、选择范围和撤销状态。按上述路线往返，未再按键前检查首尾和中间插入点，再验证插入、删除、取消和打开。兼查共用输入的过滤框。
- [x] A 已整改并自检
- A 修正与证据　成立。`GlfwPlatform::BeginFrame` 在窗口逻辑尺寸、像素比或基准字号变化后，仅对当前活动的单行输入重置横向显示偏移，按新控件宽度跟随插入点并重启闪烁。不重载草稿。`A2/again.py` 在 Vulkan 740×430、96 ↔ 144 DPI 复查首、中、末与跨屏选区，见 `caret-final/{newScale,first144,middle144,selection144}.png`。插入 Z 后退格，选区替换 Q 后分别撤销插入与删除两步，恢复 `.scene.json` 原路径并成功打开，下一次取消保留原场景。首次只撤销一步，仍缺 `lkan`，`caret-run/opened.png` 不作成功依据。`active.py` 的 OpenGL 1660×1030 连续编辑 Assets、Log，`active-final/{cross,logCross}.png` 在输入新字符前可见末尾 `END` 和插入点。
- [x] B 已复核通过
- **B2 通过**　Vulkan 740×430 从 96 移至 144 DPI，未再输入前已看见末尾及插入点。复查行首、中间、反向选区、替换与两步撤销，打开原文件后为 48 lux，另开模态按 F11 和 Esc 后选择及文档不变。见 `path/{same,end,home,middle,selection,change,undo,opened,read,cancel}.png`。另查 A2 的 `active-final/{cross,logCross}.png`，两过滤框长串末尾均可见。核对固定 ImGui 的活动 ID、失焦清理和单行滚动时机，已补说明。

### CR-002 [P2] 深层级缩进占满左栏，实体整行不可见也无法点击

- **位置与依据**　[ScenePanels.cpp](../../../../Editor/Panels/ScenePanels.cpp) 140–187，[WorkspaceLayout.cpp](../../../../Editor/Panels/WorkspaceLayout.cpp) 94–99。见[层级选择](../../../specs/editor-domain-edits/spec.md)、[窄栏与滚动](specs/editor-session-input/spec.md)和[运行指南](../../../../Runtime/Runtime.md#view)。
- **触发与影响**　`bin/Release/Assets/Scenes/Tree.scene.json` 在 Light Test 中增加 16 级单位变换父链，两灯同挂末级。OpenGL 1280×720、96 DPI，默认左栏宽 238，深度 16 的缩进已达 256。箭头和正文都移出裁剪区，行间只剩空白。悬停并点击 (196,405) 后仍选中 Depth-00。纵向滚动无效，拖宽左栏才看到两灯。见 `tree-opengl/{top,deep,click,last,wide}.png`。
- **修正与复验**　让深层可见行仍有可达的展开、名称预览和选择区域，保留等高裁剪及完整实体身份。不拖宽左栏，在两种 DPI 下展开、折叠并分别选择相邻的 01、10，核对 Inspector 灯型和末项，不能误选父级。无需新增层级搜索。
- [x] A 已整改并自检
- A 修正与证据　成立。`ScenePanels::RebuildVisibleRows` 同步记录展开行的最大深度，绘制时按可用宽度统一压缩缩进步长。保留原有层级关系、句柄、等高裁剪及悬停全文。在 1280×720 默认左栏打开 B1 的 16 级树，原空白点 (196,405) 选中 01。96 和 144 DPI 下，末级父节点可折叠和展开，连续选 01、10 分别显示 Directional 96 lux 和 Point 16 cd，滚动到最后一项仍见 Spot。见 `A2/tree.py`、`tree-final/{dir,point,closed,open,hover,dir150,point150,closed150,open150,last150}.png`。高缩放下较长行的后缀可由悬停和详情核对。
- [x] B 已复核通过
- **B2 通过**　原 16 级树、默认 238 宽左栏，(196,405) 选中 01，相邻行选中 10。两种 DPI 的末级父节点均可收放，反向选灯核对 16 cd 和 96 lux，悬停可读后缀，滚到末行实际点中 `Spot ## 60%`。见 `tree/{first,second,fold,unfold,hover,second150,first150,fold150,unfold150,lastHit}.png`。核对投影深度随展开范围重算，注释补明零缩进与本轮裁剪边界。

### CR-003 [P2] 材质贴图槽的通道说明在常规栏宽下被截断

- **位置与依据**　[PhysicalInspector.cpp](../../../../Editor/Panels/PhysicalInspector.cpp) 24–30、362–370，[Workspace.cpp](../../../../Editor/Panels/Workspace.cpp) 的 Inspector 折行作用域。见[控件可读性](specs/editor-session-input/spec.md)及[纹理用途](../../../../Docs/Architecture/Scene.md#asset-images)。
- **触发与影响**　OpenGL 1280×720，选 Matte dielectric，展开 Primitive 0 并向下滚动。96 DPI 可见 `Texture [Roughness = G, Metallic = B]`，移到 144 DPI，右栏仍为 416 宽，后半段金属度通道消失。普通正文折行没有覆盖单行 `TreeNode`，也没有完整说明入口。见 `material-opengl/{slots,more150}.png`。
- **修正与复验**　按实际可用宽度保留槽名、用途和通道信息，保证展开命中及槽身份。按上述步骤并在 290 宽右栏复查长标签、展开和相邻槽，核对 G/B、线性与 sRGB 标注能完整辨认。
- [x] A 已整改并自检
- A 修正与证据　成立。`TextureNode` 扣除箭头占用后用当前字体分行，交同一 TreeNode 绘制并命中多行。控件 ID 仍用原槽名。`A2/slots.py`、`adjacent.py` 核对 96/144 DPI 与 416、290 宽右栏。点击 Metallic 所在的第二行可展开 G/B 槽，Normal 同时独立展开，收窄再切屏后两者状态保持。见 `slots-final/{slots96,slots150,opened,content,thin3}.png`、`adjacent-final/{neighbor,thin4,thin5}.png`，线性与 sRGB 用途完整。
- [x] B 已复核通过
- **B2 通过**　416 宽右栏跨屏后 G/B 标签完整，点第二行展开该槽，再展开 Normal。收窄至 290 后两者保持展开，点击 G/B 的第四行只收起该槽，Normal 仍打开。见 `slots/{base,large,gb,neighbor,tiny,toggle}.png` 与 `slots/final.ini`。核对单行与多行使用同一 ID，补明折行输入和 TreePop 配对责任。

### CR-004 [P2] 窄窗资产操作固定同行，Unload 被滚动条裁掉

- **位置与依据**　[AssetPanel.cpp](../../../../Editor/Panels/AssetPanel.cpp) 321–338。见[窄栏操作](specs/editor-session-input/spec.md)和[资产操作](../../../specs/editor-asset-browser/spec.md)。
- **触发与影响**　OpenGL 过滤 `model 1`，点选后缀 10 的模型，缩至 740×430、144 DPI，重新打开 Assets 并滚到详情底部。`Load` 和 `Refresh source` 后无条件同行，第三个按钮只剩 `Unlo`，无法完整辨认禁用操作。见 `assets-opengl/{choice,detail,small}.png`。本次未据此推断卸载执行失败。
- **修正与复验**　按本轮剩余宽度和按钮占用安排换行。对同一模型核对未登记与已加载时的完整文案、禁用态和有效点击范围，滚到底仍可操作，恢复宽窗后选择不变。
- [x] A 已整改并自检
- A 修正与证据　成立。`AssetPanel` 根据本轮内容右边界、上一项末端、间距和下一按钮实宽决定同行或另起一行，保留原动作、启用和登记判定。`A2/returnasset.py` 在 OpenGL 740×430、144 DPI 选用 `Lamp ## 50% model 10.gltf`，初始完整显示禁用的 Unload，点击无动作。滚到 Load 并点击，恢复宽窗仍是同一路径，显示 CPU ready。再次缩窄，在最下方点击可用的 Unload 后按原 `AssetBrowser` 规则清除选择，重选同源显示 Unloaded。见 `return-final/{small,disabled,loadButton,loaded,source,beforeUnload,afterUnload,reselected}.png`。初次 `asset.py` 的坐标落在状态行，未用作加载依据。
- [x] B 已复核通过
- **B2 通过**　按原路径过滤和选中模型 10，740×430、144 DPI 下 Unload 整行可见，禁用时点击不改变状态。点击 Load 后宽窗显示同源 CPU ready，回窄窗实际卸载清除资产选择，重选原路径为 Unloaded，场景仍选 Key Light 01。见 `asset/{small,disabled,loadButton,loaded,source,beforeUnload,afterUnload,reselected}.png`。核对 AssetBrowser 的卸载与选择规则，补明同行量测的调用条件。

### CR-005 [P2] Log 汇总超出底区，截断和写入失败统计无法读全

- **位置与依据**　[Diagnostics/Panels.cpp](../../../../Editor/Diagnostics/Panels.cpp) 668–716。见[诊断刷新与可见内容](../../../specs/editor-diagnostics/spec.md)和[过滤及窄栏增量](specs/editor-session-input/spec.md)。
- **触发与影响**　Vulkan 1280×720，Log 清空过滤，移到 144 DPI 后重新打开 Log。单行摘要在 `truncated` 附近被裁掉，`write failures` 完全不可见。悬停摘要无完整预览，消息行的提示只提供消息正文。见 `filter-vulkan/{logClear,logHigh,logTip}.png`。用户无法判断日志是否有写入丢失。
- **修正与复验**　让完整计数可查。若摘要折行，列表可见性和裁剪起点也须按实际摘要高度计算。按原路线复查有匹配、无匹配和清空，核对末行可达、可见时刷新、完全裁掉或切走后停止请求。
- [x] A 已整改并自检
- A 修正与证据　成立。`DrawLog` 在摘要实际折行后才取首行位置和等高裁剪范围，空匹配保留一行。`A2/logs.py` 通过 Vulkan `--screen-timing` 检查 `log-final/`。`window presented` 匹配 128 条，`NoSuchMessage` 为零，扩展 Delete 恢复 256 条，Ctrl+Z 恢复查询。`clearHigh.png` 显示全部计数，`last.png` 可滚至末行。`readcounts.py` 复查原始 `scene-frame` 记录，完全裁剪区间 1303–1322 的 `logReads` 恒为 138，露出后 1361–1399 从 140 增至 148，切走和收起后 1458–1498 恒为 152。初次 `logtest.py` 拖动未命中分隔线，裁剪依据采用修正坐标后的 `logs.py`。
- [x] B 已复核通过
- **B2 未通过，沿 CR-005 退回。** 原截断已修正。匹配、无匹配、清空、撤销、滚至末行、完全裁剪及收起均有有效证据。见 `log/{match,none,clear,undo,full1,last,clipped1,hidden1}.png`。以下为剩余缺口。

<a id="b2-log"></a>
#### B2 反例 · 消息行刚好被裁掉时，可见的 Log 汇总停止刷新

- **位置与依据**　[DrawLog](../../../../Editor/Diagnostics/Panels.cpp) 681–710、751 在摘要折行后仅把列表的 `listVisible` 交给 [Runtime](../../../../Runtime/FrameStatistics.cpp) 227–252。筛选能重新计算，但一直读同一批记录。[诊断规格](../../../specs/editor-diagnostics/spec.md)要求可见内容限频更新，全裁剪时停止对应工作。
- **触发**　Vulkan Release，`--width=1280 --backend=vulkan --screen-timing`，打开 Light Test。在 144 DPI 的 1280×720 客户区重新打开 Log，清空查询，将底区分隔线从 (470,482) 下移到 (470,496)。两行汇总仍完整可见，首条消息恰好被裁掉。`log/summary0.png` 和 `summary1.png` 均显示 964 retained、0 evicted，宿主 513–553 的 `logReads` 停在 44。拉高后 672–712 从 48 增到 56。只露控件和收起时则正确停止。
- **实际影响与对照**　`compare-candidate/` 的 `marks.jsonl` 和 `out.log` 显示，分隔线下移后票据 244–384 共 141 次连续提交，`logReads` 始终为 10。查询 `ticket=185`，`query.png` 和 `wait1.png` 仍为 2 shown、426 retained。[每次提交与呈现](../../../../Runtime/Frame.cpp)持续写入日志，票据 185 的两条记录早已移出[最新 256 条](../../../../Engine/Core/Diagnostics.cpp)。不改查询，只拉高底区，`after.png` 即恢复为 0 shown、896 retained。A1 同高度仍露出首行，`compare-control/{query,wait1}.png` 的对应查询自行从 2 降至 0。
- **A 再整改与复验**　让可见的匹配数和保留、淘汰等统计按限频更新。复查汇总单独可见、只露控件、列表可见、无匹配、切页及收起。用持续写入下会移出最近 256 条的票据验证，不改变查询和面板高度就应从 2 变 0。保持全裁剪时无额外读取、末行可达和过滤焦点。保留 A2 记录，在本项追加新候选和自检。

<a id="a3-log"></a>
#### A3 · CR-005 再整改与自检

- **判断与修正**　已复现。A2 只在已收到的快照上重算过滤，列表被裁掉后不再请求新快照。[DrawLog](../../../../Editor/Diagnostics/Panels.cpp) 现在紧跟折行汇总读取 `IsItemVisible()`，避免 `Dummy` 覆盖该状态。汇总或列表任一可见即报告需求，只露过滤控件时不请求。空匹配保留原占位，列表仍按可见行绘制。[Runtime](../../../../Runtime/FrameStatistics.cpp) 继续按 250 毫秒间隔读取最近 256 条，失败保留上批记录。
- **同条件对照**　沿 [B2 路线](#b2-log)打开 Light Test，1280×720、144 DPI，分隔线从 (470,482) 拖至 (470,496)。两版都输入 `ticket=238`，不改高度或查询。对照 [A3 目录](#a3) 下 `log-control/` 和 `log-final/` 的 `query.png`、`wait2.png`。A2 始终显示 2 条、保留 506 条，宿主 278–437 的 `logReads` 恒为 10，拉高后 `after.png` 才归零。A3 的匹配数从 2 变 0，保留量从 670 增到 890，宿主 278–436 的读取数从 14 增到 43。两段均有超过 128 次连续提交和呈现，原票据两条记录已移出最近 256 条。
- **相邻回归**　`log-final/` 中不重新点击过滤框，按 F11 后仍可用扩展 Delete 清空和 Ctrl+Z 恢复，见 `clear/undo` 两图。汇总单独可见时 `summaryClear0/1` 显示保留 1024 条，淘汰量从 83 增到 143。`match/none1/restored` 依次为 128、0、256 条。滚到末行仍更新，返回顶部后可见完整汇总。
- **按宿主序号复核**　`controls0/1` 仅控件可见，635–655 的读取数恒为 68。`list0/1` 露出列表，715–735 从 75 增至 79。无匹配 814–854 从 90 增至 98。仅末行附近可见 1107–1145 从 125 增至 133。切到 Assets 并收起底区，`inactive0` 至 `closed1` 的 1396–1496 恒为 159。待 B 复核原编号。

<a id="b3-log"></a>
#### B3 · CR-005 复验通过

- **原反例**　复查 A3 的 A2/A3 对照图和读数，再按 [B2 路线](#b2-log)独立运行。Vulkan Release、`--screen-timing`、Light Test、1280×720，从 96 移至 144 DPI。分隔线从 (470,482) 下移至 (470,496)。只露两行汇总，截断和写入失败计数完整。此时才取票据 518，在保留量已达 1024 的条件下输入 `ticket=518`。不再改变查询或高度，匹配数从 2 自动降至 0，淘汰量从 138 增至 468。见 `B3/log/{summary,query,wait3}.png`。
- **读数**　按 [ScreenTiming](../../../../Runtime/ScreenTiming.cpp) 的宿主序号关联 `marks.jsonl` 与 `out.log`，标记取截图附近最近完整输出。宿主 518–737 提交票据连续且均有交换记录，`logReads` 从 48 增至 89。每轮提交和呈现各写一条，票据 518 已离开最新 256 条。核对 [DrawLog](../../../../Editor/Diagnostics/Panels.cpp) 取折行文本的实际裁剪结果，列表单独可见时也会请求。[Runtime](../../../../Runtime/FrameStatistics.cpp) 在本轮借用结束后按 250 毫秒间隔读取，失败保留上批记录。
- **边界与回归**　F11 后无需重新点选，扩展 Delete 清空至 256 条，Ctrl+Z 恢复原查询，见 `clearHigh/undoHigh`。只露控件时宿主 954–974 读取数恒为 118。露出列表时 1033–1071 从 124 增至 132，零匹配时 1110–1149 从 137 增至 145。滚至末行时 1418–1457 从 175 增至 183。切到 Assets 再收起底区，1476–1576 恒为 186。见 `B3/log/{clipped1,visible1,zero1,last1,inactive0,hidden1}.png`。原截断与 B2 剩余缺口均关闭。

**B1 非阻塞建议，B2 已核实**　[运行指南](../../../../Runtime/Runtime.md#view)的阴影入口已从 `Renderer` 订正为 `View Settings` 中的 `Shadows`。

## B 的注释覆盖

**B3 增量**　复核 [Panels.cpp](../../../../Editor/Diagnostics/Panels.cpp) 的折行、空列表占位、可见性和读取失败路径，保留 A3 在 `Dummy` 前取可见状态的说明。通读 [Panels.hpp](../../../../Editor/Diagnostics/Panels.hpp)，补明等待提示、摘要或列表任一可见时的返回约定。实现补明同批快照的借用与限频更新顺序。核对 [Main](../../../../Runtime/Main.cpp) 与 [FrameStatistics](../../../../Runtime/FrameStatistics.cpp) 的实际调用时机。其余 13 份产品输入逐份核对未变，保留 B1、B2 全文审查结果。

**B2 增量**　对照 B1 通读结果核对 A2 全部产品差异，新增审查文件为 `Panels/ScenePanels.hpp`。该头及 `ScenePanels.cpp` 补展开投影的索引、深度与失效时机。`GlfwPlatform.cpp`、`PhysicalInspector.cpp`、`AssetPanel.cpp` 分别补活动输入、树项作用域及按钮量测条件。`Diagnostics/Panels.cpp` 区分已有快照的筛选和向 Runtime 请求新快照，CR-005 整改后仍须复查刷新与裁剪的说明。下表保留首审覆盖。

| 文件或模块 | 职责与接口合同 | 流程、失败状态与剩余缺口 |
|---|---|---|
| `Editor/CMakeLists.txt`、`ImGui/GlfwPlatform.cpp` | 补 PanelUi 私有依赖、逻辑字号与像素密度分工 | 核对回调及设置寿命、无效缩放保留与恢复。活动输入见 CR-001 |
| `ImGui/UiRenderer.cpp` | 补内置字体建立与首次接受的区别、后续更新确认 | 核对投影、裁剪、批次取消、图代与票据，保留在途引用说明。物理退休观测限制见 B1 |
| `Panels/PanelUi.hpp`、`PanelUi.cpp` | 补借用期、固定标签、同行宽度单位、行高、激活结果和组合框前提 | 核对码点转义、隐藏 ID、预览裁剪与提示，保留原文只供业务消费的边界 |
| `Panels/Workspace.cpp`、`WorkspaceLayout.cpp` | 补滑块末值身份、组合框及分区折叠条件 | 核对菜单、动作、主视口、专注、重置与临时尺寸恢复，左栏见 CR-002 |
| `Panels/ScenePanels.cpp`、`PhysicalInspector.cpp`、`ConfirmNumber.hpp` | 补实体与名称分离、相机回显、覆盖还原、路径和数值草稿 | 核对变换手势、单位换算、字段目标及拒绝状态，见 CR-002、CR-003 |
| `Panels/AssetPanel.cpp`、`DocumentPanel.cpp`、`Diagnostics/Panels.cpp` | 补过滤与选择分工、预览步长、路径原值、日志失败与换行预览 | 核对目录和日志快照、模态处置、文件及缩略图意图，见 CR-001、CR-004、CR-005 |

## B 的验收

<a id="b3-acceptance"></a>
### B3 · 2026-12-21 最终签收

- **代码正确性已签收。** 适用 [B3 签收版本、范围与限制](#b3)。CR-001 至 CR-005 均由 A 整改并经 B 独立复验关闭，无撤回，无待补证项。实机使用 A3 正式程序，B3 后续仅补注释和登记结果。
- **注释可读性已签收。** 同一版本的 15 份产品文件均已核对，覆盖职责、调用条件、关键流程与失败状态。相对 A3 仅替换两行独立注释，行数、宏、续行、指令和行为均未变化，按 L0 核验。
- **交接**　仅新增勾选 CR-005 的 B 栏及 [任务 7.1](tasks.md)。A 的 8.1、8.2 留待维护者调度。产品或构建输入有变须交 B 复核。

### B2 · 退回整改

- **版本与处置**　[A2 候选](#a2)的 CR-001 至 CR-004 复核通过，仅勾选这四个 B 栏。CR-005 仍为 P2，保留 A 的自检记录。[任务 7.1](tasks.md)待完成。
- **代码正确性**　未签收。[可见汇总过期](#b2-log)已实机复现，交 A 沿原编号再整改、自检并登记新候选。其余通过项按后续实际影响复查。
- **注释可读性**　六份受影响文件已补说明，相对 A2 仅独立注释行变化。CR-005 仍需跟随最终行为复核，未作最终签收。

### B1 · 首审记录

- 版本与正式问题处置　A1 首审完成，5 项 P2 开放。只勾选 [tasks 5.1](tasks.md)，下步为 A 的 6.1。
- 代码正确性与证据　首审未通过。原生回执及限制见 [B1](#b1)，待新候选复核。
- 注释可读性与未覆盖项　已通读本轮 13 份完整产品文件并补注释。`B1/verify_b1.py` 对照注释前副本逐行核对，仅改变独立注释行，无宏、续行、构建指令或行为变化。整改涉及的说明随复核再查，未签收。

A 将最终验证记入 change tasks，按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)留存签收记录后复位。
