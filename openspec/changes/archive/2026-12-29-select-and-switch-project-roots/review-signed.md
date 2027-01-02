# Code Review

[当前工作](../../../../Docs/Iteration.md#current-stage) · [审查规范](../../../../.agents/skills/physara-review/SKILL.md) · [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) · [调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)

<a id="handoff"></a>
## 本轮交接

| 项目 | 记录 |
|---|---|
| 状态、轮次与下一责任人 | **B3 已签收代码正确性和注释可读性** · [双签与版本](#b3-signoff) · [B3 复验](#b3) · [A3 候选](#a3) · [B2 复核](#b2) · [B1 首审](#b1)。CR-001–005 全部关闭，下一责任人为维护者调度的 A，进行最终核对与验证 |
| 完整任务编号、change 与审查边界 | [I02-D01-T01](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t01) · [select-and-switch-project-roots](proposal.md) · [设计](design.md) · [五份增量](specs/) · [任务和检查](tasks.md#a-checks)。仅一个已确认项目的启动、切换、恢复与采样。I01-D02 已通过，T02 及后续工作未启动 |
| A / B 会话及候选版本 | A 开发会话，2026-12-29，候选 A1，开发建议 M，实际调度待维护者确认。B1 独立首审退回，A 同日交回候选 A2。B2 复核退回 CR-004，A 同日交回候选 A3。分支 `v2.0`，基准 `8b4c04707303edd87dad40219dfbc8d557716164`。无暂存，工作树内容与构建身份见下 |
| A 建议的审查档位 | A3 建议 [Y · GPT-6.3 Astra · xhigh](../../../../Docs/Iteration/AgentModels.md#review-tier)。仅最近记录实现变化，需独立组合验证容量、目录身份、文件锁和损坏输入，不涉及设备寿命变更。A2 复核建议 [X · GPT-6.3 Astra · max](../../../../Docs/Iteration/AgentModels.md#review-tier)。同址换根误开作品的后果较重，需跨进程验证目录身份、个人记录合并和异步文件回执交错时的输入有效期。A1 首审建议 [X · GPT-6.3 Astra · max](../../../../Docs/Iteration/AgentModels.md#review-tier)。错误根可能覆盖另一份同名作品。保存与切换是两次独立提交，旧 worker、选择、GPU 读回和已发 UI 纹理在不同边界失效。需要同时核实真实目录、文档版本及两后端的提交和完成 |
| B 实际审查配置 | B1 首审、B2 与 B3 复核由独立的 B 端 Codex 会话执行。实际档位、具体模型和推理级别均待确认。X、X、Y 分别为 A 对这三轮的建议 |
| 检查入口、覆盖与限制 | [B3 实测与限制](#b3) · [B3 证据清单](../../../../build/I02-D01-T01/B3/evidence.json) · [A3 清单](../../../../build/I02-D01-T01/A3/candidate.json) · [A3 实测与限制](#a3) · [B2 实测与限制](#b2) · [B2 证据清单](../../../../build/I02-D01-T01/B2/evidence.json) · [A2 清单](../../../../build/I02-D01-T01/A2/candidate.json) · [A2 实测与限制](#a2) · [A1 实测](tasks.md#a-checks) · [候选清单](../../../../build/I02-D01-T01/candidate.json) · [隔离输入](../../../../build/I02-D01-T01/fixture.json) · [安装原件](../../../../build/I02-D01-T01/installed.json)。下文路径相对 `build/I02-D01-T01/`，只按问题取证 |

### A1 · 差异与身份

- 先核对 `git status --short --branch -uall`、`git diff --cached`、`git diff` 和 `git ls-files --others --exclude-standard`。开工时只有两份迭代文档的提案登记及未跟踪的本 change。现有 **41 份未暂存、16 份未跟踪**。清单用 Git 相对路径和磁盘原始字节 SHA-256，包含问题单和任务的首审前快照。B 写入前可从仓库根运行 `python -X utf8 -B build/I02-D01-T01/candidate.py` 对照。不要重写清单。
- 33 份已跟踪产品与随包文件在 Engine/Core、Engine/Asset、Platform、Editor、Runtime。其余 8 份为 Assets/README、Docs 下的 Build、Architecture/Runtime 与 Scene、Performance/OpenGLQualityCostBaseline、Iteration、Iteration/Active/I02-ProjectAssets 和本问题单。7 份新增产品输入为 `Platform/FolderPicker.{cpp,hpp}`、`Editor/Panels/ProjectMenu.cpp`、`Editor/Session/RecentProjects.{cpp,hpp}`、`Editor/Session/UserSettings.{cpp,hpp}`。另有原 change 的 .openspec.yaml、proposal、design、tasks 和五份 spec，共 9 份。已采纳规格未改动。
- 40 份变动产品和随包输入合计 SHA-256 为 `a99ebe293bc729299b010a22b3b36a82ebcc5d623722c35a5a24d26df8d38316`，算法见 `candidate.py` 的 `digest(product)`。两配置开发与对应搬移安装 exe 一致。Release 为 `d60a68b886e37844d34847c61d7b67225da30ba98876425fdd3999fcaf3280ed`，Debug 为 `9ce7f85d3f12727dc256e5ae1659c5d4f54d88d7d00bdbce60f33b64b859d0d2`。安装清单文件为 `a6bafcdfdc8e9bd07983f34664fcbb4ff5b44614fb3160c04b0695e8b6db9f6a`。所有夹具、命令脚本、临时程序和证据均在忽略的工作包目录。

### A1 · 直接消费者与检查入口

| 建议独立核对 | 本次实跑与可复查材料 |
|---|---|
| [项目目录](../../../../Engine/Core/ResourceIO.cpp) → AssetManager、glTF 外部依赖、VerifySource、SceneDocumentAssets、SceneDocuments | `fixtures.py`、`prep.ps1`、`lock.ps1` 说明输入构造与写权限。测试后已撤销两份副本的临时拒写规则。先读 [checks.log](../../../../build/I02-D01-T01/checks.log) 对照 `checks.cpp`。重点看准备期间目录换向、模型源冲突、写入父目录与固定版本。独立复验另建副本，勿向仓库 Assets 写入 |
| [File](../../../../Editor/Panels/ProjectMenu.cpp) → DocumentPanel、EditorSession、SceneDocuments、RecentProjects、GlfwPlatform | `ui.py`、`win.py`、`cold.py` 只操作自有进程。看 `gl/{cancel,same,rejected,confirm,emptyB,bLit}.png`、`glagain/{reloaded,projects,recentA,aFinal}.png`、`vk/bLit.png`、`vkagain/reloaded.png`、`cold/{cancel,reselect}/`、`stale2/removed.png` 和各自 `actions.json`。取消、同根及失败后核对选择、修改和实际文件 |
| [主循环](../../../../Runtime/Main.cpp) → AssetBrowser、AssetThumbnails、UiRenderer、Forward、帧槽、PickReadbacks 和 ScreenshotReadbacks | `checks.cpp` 控制采用确认及迟到发布。读 `probe.py`、`thumb.py`、`compile.ps1` 与 [GL](../../../../build/I02-D01-T01/thumb-opengl.log)、[VK](../../../../build/I02-D01-T01/thumb-vulkan.log)。临时入口控制点击、可见缩略图需求和各一次 Retry / Suspended，使用实际 RHI、录制、提交、查询、读回、截图和退出。模型确认单测模拟 GPU 准备就绪，核对释放通知。未声称真实设备自然占满三槽或发生设备丢失 |
| [配置](../../../../Runtime/CMakeLists.txt) → Resources、FolderPicker、Editor 图标、Shader 重载、Benchmark 和报告 | `config.log`、`r3.log`、`d4.log`、`stage.ps1`、`install-{Debug,Release}.log`、`verifyinstall.py`。双配置安装位于 `搬移 安装/<配置>/`。查 `source/`、`debugopen/wait2.png`、`rohot/reason.png`、`hot/{refused,published,fixed}.png`。启动命令见 `runs.py`、`guide.py`，`runs/<用例>.meta` 记录 cmd、CWD、用户目录、exe 摘要与退出码，同名 .json 和 .err 分别为 stdout 与 stderr。采样核对见 [reports.log](../../../../build/I02-D01-T01/reports.log)、`reports.py`、`isolation.log`、`guide.log`、`verify.py`、`verify.log` |

本轮只复用旧流程与判据。旧截图、旧 Debug 采样超时及中途构建失败均不作当前通过依据。环境限本机 Windows x64 和 RTX 4080 Laptop。采样只验证功能与来源。以上为 A1 首审前交接，B1 结论见下。

<a id="b1"></a>
### B1 · 独立首审，退回 A

2026-12-29。**A1 未通过首审。** CR-001 涉及另一物理项目的同名作品，优先处理。CR-002–005 分别涉及失效输入、文件菜单定位、个人记录恢复和复测说明。由 A 沿原编号整改、自检并交回，维护者另行调度 B 复核。

**版本与依据**　前置 [I01-D02 整体验收](../2026-12-29-visualize-and-link-editor-diagnostics/tasks.md#d02-acceptance) 已通过。逐项对照 [T01](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t01)、[设计](design.md)、[装配](../../../../Docs/Architecture/Runtime.md#runtime)、[文档](../../../../Docs/Architecture/Scene.md#asset-persistence)、[在途引用](../../../../Docs/Architecture/Lifetime.md#retirement)、主规格及五份增量。首次写产品前再次运行 `candidate.py`，分支、HEAD、0 暂存、41 未暂存、16 未跟踪、57 份原始字节、两配置 exe、25 项链接输入与检查程序均吻合。A1 清单 SHA-256 为 `b15cd877561cf48e4dcb39a66b3fe5345697d41d59f1e65e1112049b517bc7b1`，原件保留。B 新增的证据在本工作包的 [B1](../../../../build/I02-D01-T01/B1/) 下。位置按补注后文件列出。

**B 本轮实跑**　Windows x64，MSVC 19.44，Release 静态 CRT。工作目录、用户文件及写入目标使用隔离副本。[编译脚本](../../../../build/I02-D01-T01/B1/link.ps1)按 A1 Release 目标链接。`cpu`、`menu`、`shift` 和 `settings` 分别用同名 cpp 从 B1 运行。菜单检查驱动正式 ImGui 和 Workspace，控制文件完成落在哪次布局之间。真实窗口检查另列。

- [文档与原根](../../../../build/I02-D01-T01/B1/cpu.log)　原根另存期间只把主 View 的不透明渲染路径切到 Deferred。保存成功，仍标修改，历史可撤销，未切项目。再保存期间将目标换成同路径新目录，原保存仍生效，切换被拒。换掉活动项目本身后再保存，原目录与替换目录均未被改写。原生关闭打断切换的 Discard 按下时，旧释放未批准退出。
- [跨进程窗口](../../../../build/I02-D01-T01/B1/reopen.py)　搬移安装的同一 Release exe，1280 × 720，96 DPI。分别核对 OpenGL 与 Vulkan 的空文档、场景来源、选择、真实受光和退出 0。两次使用同一隔离用户目录，期间更换同一路径的物理项目。见 CR-001。脚本首次运行要求新的隔离目录，复验另建副本。
- [真实模型候选](../../../../build/I02-D01-T01/B1/gpu.py)　A1 的 Main 与 EditorSession 临时副本只控制打开、刷新、确认、切换时序及观测，沿正式 Frame、Forward、GPU 上传与回执推进。测试程序 SHA-256 为 `a1f855c4815f47be8935b120db213f73265ed361157c674ad5ad4719580a301a`。[GL 票据 207](../../../../build/I02-D01-T01/B1/gpu-opengl/run.log) 与 [VK 票据 230](../../../../build/I02-D01-T01/B1/gpu-vulkan/run.log) 确认候选 2 就绪，来源复查期间换根。两端均只交回一次 `adopted=0`，空场景时 206584 B 几何待退休。打开乙后连续八次匹配受光，末票 220 / 243，几何回到 10 项、103292 B，待退休 0，均退出 0。GL 的 `CompletedGraphics()` 为 0，结论取自槽重用、驻留账和退出，未将该值当完成票据。

**核对后复用**　[逐文件检查](../../../../build/I02-D01-T01/B1/base.py)核对 Debug / Release 安装清单各 439 个原件与程序、定位、图标、包、素材及通知。复跑 A 的 `verify.py`、`reports.py` 核对本版夹具、操作回执、12 组安装启动、两份派生场景、11 份成功与 3 份失败采样的项目、正文、依赖、程序、已载入包、票据及未知字段。查看 A 的构建日志、选择与取消画面、[CPU 检查](../../../../build/I02-D01-T01/checks.log)及缩略图、拾取和两类截图的[GL](../../../../build/I02-D01-T01/thumb-opengl.log)与[VK](../../../../build/I02-D01-T01/thumb-vulkan.log)回执。沿实际消费者核对程序资源与热重载位置、真实文件和分类边界、旧作业与图资源退休。A 的 Retry / Suspended 是受控输入。B 未重建全工程，未独立重跑完整安装、权限、热重载或采样矩阵。仅本机 RTX 4080 Laptop，A 报告的 GL 驱动为 621.01。未覆盖自然三槽耗尽、设备丢失或其他机器，不作性能结论。

<a id="a2"></a>
### A2 · 整改自检，交 B 复核

2026-12-29。逐项回看 B1 证据，在独立目录重放原检查。CR-001–005 均成立，A 已按原编号处理。B1 的原结论、问题描述、注释覆盖和验收栏保留，五项均待 B 独立复核。非阻塞的嵌套 Assets 选择规则保持原样，已在[运行说明](../../../../Docs/Build.md#run-options)给出示例。

- **候选**　`v2.0@8b4c04707303edd87dad40219dfbc8d557716164`，0 暂存、41 未暂存、16 未跟踪，路径集合与 B1 相同。开工时比对 B1 清单的 57 份原字节及 A1 的程序和链接输入。B1 补注保留，涉及新合同的文字随实现调整。自检目录 `build/I02-D01-T01/A2/` 中，`before/` 保存 B1 接手快照，`B1/` 为 A 重放旧程序的日志。A1 的清单、B1 的审查原件均未覆盖。
- **本轮差异**　[逐处差异](../../../../build/I02-D01-T01/A2/A2.diff)相对 B1。9 份产品输入为 Core 的 ResourceIO 头与实现、Editor 下 RecentProjects 头与实现、EditorSession.cpp、SceneDocuments.cpp、ProjectMenu.cpp、Workspace 头与实现。另改 Assets/README、Build、OpenGLQualityCostBaseline、两份迭代入口、本单及原 tasks。未跟踪文件中仅 ProjectMenu.cpp、RecentProjects 两份和 tasks 相对 B1 变化。全量 40 项产品和随包输入按 A1 算法为 `59f9cd349caf34ecf5df3b6ad5b15d85db27979a679c66f56acf81d75572f636`。
- **核验入口**　B 写入前从仓库根运行 `python -X utf8 -B build/I02-D01-T01/A2/inputs.py`，对照 [A2 清单](../../../../build/I02-D01-T01/A2/candidate.json)。清单包含首轮原件校验、实际 Git 集合、源码与文档、链接输入、测试驱动、安装及证据摘要。不要使用保存参数。A2 的独立开发与最终安装 Release exe 均为 `1ce457eb7b25a43091e95ebd93172a6244b84192f8877cb0caba958191b8e0e1`。439 份安装文件相对 A1 仅 exe 改变。
- **最终证据**　仅以 [A2/final](../../../../build/I02-D01-T01/A2/final/) 的程序、脚本、原始日志和图像作为本轮通过依据。编译见 A2 下的 `config.log`、`renderer.log`、`release.log`、`final-release.log`，安装见 `final/install.log`。上级同名用例是中间版，`edges-first.log` 记录追加反例。复现操作见下列各 CR 的同名 cpp 或 py。脚本需要新的隔离目录，保留原始夹具与回执。
- **覆盖与限制**　Windows x64、MSVC 19.44、Release 静态 CRT、RTX 4080 Laptop。文件完成时序使用正式 ImGui 与 Workspace 受控推进，正常操作、跨进程目录变化、设置故障和受光另走安装程序。只复用 A1、B1 的检验方式和未变的包、素材身份。此次未重建 Debug，未重跑整套 GPU 在途、热重载和设备故障矩阵。未验证多进程并发写同一用户记录。无性能结论。B 实际配置、CR 处置及双签仍由 B 填写。

<a id="b2"></a>
### B2 · 独立复核，退回 A

2026-12-29。**仅 [CR-004](#cr-004-b2) 未通过。** 两项目原例已修复。满列表重试仍会丢掉刚访问过的项目中的旧场景，损坏记录还可能被当成有效前缀直接写回。请 A 沿原编号处理两种情况并交回新候选。无撤回，未双签，[任务 7.1](tasks.md) 保持未勾。

- **身份**　核对当前 T、前置、change、五份增量、[A2 清单](../../../../build/I02-D01-T01/A2/candidate.json)和 B1 留存。`v2.0@8b4c04707303edd87dad40219dfbc8d557716164`，0 暂存、41 未暂存、16 未跟踪。补注前重跑 `A2/inputs.py`，57 份原件、23 项链接输入、439 份安装文件和 84 项交接证据相符，清单 SHA-256 为 `1578ce11d1e29012ff156b57bf26473a71886ee0a6215c341e915c33983ff3fd`。[独立比对](../../../../build/I02-D01-T01/B2/prep.py)从 B1 原件重建差异，与 `A2.diff` 一致。变化为 9 份产品和 7 份文档。B1 已通读的其余输入逐份确认相同。
- **实跑**　Windows x64，MSVC 19.44，Release 静态 CRT，RTX 4080 Laptop，OpenGL 驱动 621.01。用 [B2 编译入口](../../../../build/I02-D01-T01/B2/link.ps1)链接 A2 Release 库，在 [B2 隔离目录](../../../../build/I02-D01-T01/B2/)运行同名检查。正式窗口及短采样使用 `A2/final/installed`，exe SHA-256 为 `1ce457eb7b25a43091e95ebd93172a6244b84192f8877cb0caba958191b8e0e1`。复现请复制驱动并改用新目录，保留原件。B1 结果只作前后对照。A2 的告警画面和短采样报告核对身份后复用，另有下列 B2 独立实测。
- **回归**　[文件流程](../../../../build/I02-D01-T01/B2/cpu.log)再次确认保存期间的 View 修改阻止后续切换、目标替换不撤销原保存、活动根更换时拒写、关闭打断旧按下不批准退出。[模型切换](../../../../build/I02-D01-T01/B2/gpu.py)只在 A2 的 Main 与 EditorSession 临时副本控制时序并观测。真实 [GL](../../../../build/I02-D01-T01/B2/gpu-opengl/run.log) 与 [VK](../../../../build/I02-D01-T01/B2/gpu-vulkan/run.log) 在票据 198 / 228 后于来源复查阶段换根，旧候选均只释放一次，`adopted=0`。几何待退休从 206584 B 回到 0，乙项目连续八次受光匹配，末票 211 / 241，均退出 0。GL 完成计数为 0，依据槽重用、驻留变化及退出判断。
- **边界**　菜单时序由正式 ImGui 和 Workspace 受控推进至意图交付。另以安装版核实实际选择器、菜单、跨进程重入、损坏设置与受光。限本机 96 DPI，未重建 Debug、重跑全部启动、权限、热重载和设备故障组合，未验证多进程并发写入，不作性能结论。首审位置按 B1 保留，B2 位置按本轮补注后的文件列出。

<a id="a3"></a>
### A3 · CR-004 整改与复核入口

2026-12-29。A 在独立目录复现 B2 的两个反例，沿原 [CR-004](#cr-004-b2) 整改。CR-001、002、003、005 沿用 B2 已通过的结论。B2 复核意见和候选原件保留，尚无最终签收。

- **版本**　`v2.0@8b4c04707303edd87dad40219dfbc8d557716164`。0 暂存、41 未暂存、16 未跟踪，与 B2 路径集合一致。接手前逐份核实 B2 的 57 项工作树字节与 113 项证据以及 A2 的安装、链接和交接清单。相对 B2 仅有两份未跟踪文件和一份已跟踪文件变化，分别是 [RecentProjects.cpp](../../../../Editor/Session/RecentProjects.cpp)、原 change 的 [tasks](tasks.md#a3-checks) 和本单。保留原接口、目录身份及双层八项上限。B2 补注中描述逐项裁剪的一行随新顺序更新。
- **核验**　从仓库根运行 `python -X utf8 -B build/I02-D01-T01/A3/inputs.py`，核对 [A3 清单](../../../../build/I02-D01-T01/A3/candidate.json) 与 [B2 到 A3 的差异](../../../../build/I02-D01-T01/A3/A3.diff)。请在 B 写入前核对，勿重建清单。按 A2 同一算法计算的 40 项产品与随包输入摘要为 `77242e2efa76eaa22a1e62b38ad1e23aa2af1cad6f73f555f3b9fd803ff80e89`。开发与安装 Release exe 的 SHA-256 均为 `cc0df4c3e14ebc2c55d37cabdae799ad800ae2040ce2adb0f24a517983bccdd7`。439 项安装相对 A2 仅 exe 改变。
- **检查**　以下用例位于 `build/I02-D01-T01/A3/`。`before/` 保留接手时的 B2 文件。`repro/B2/` 与 `badprofile-before.log` 是旧版对照。新代码检查入口为 `link.ps1`、同名 cpp 与日志、`badprofile.py`、[原件及回执核对](../../../../build/I02-D01-T01/A3/verify.log)。复跑请另建隔离副本。优先检查最近项目的 Restore、Remember 与 Remove，经文档打开、保存和项目提交到 File 菜单的可见结果，尤其是恢复时最后一项访问和损坏文件修复后的重试。
- **限制**　Windows x64、MSVC 19.44、Release 静态 CRT。只做本次个人记录与相邻文档流程回归。未重新验证 Debug、其他平台或多个进程并发写同一用户文件，未重跑无改动的 GPU 在途与性能矩阵。B2 的其他实测保留原适用版本。

<a id="b3"></a>
### B3 · 独立复核，已签收

2026-12-29。核对 [I02-D01-T01](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t01)、前置和 `select-and-switch-project-roots`。本轮关闭 [CR-004](#cr-004-b2)，未发现新问题。最终版本和双项结论见[签收记录](#b3-signoff)。

- **候选与实际差异**　补注前重跑 `A3/inputs.py` 和 `A3/verify.py`。[独立核对](../../../../build/I02-D01-T01/B3/version.py)确认 0 暂存、41 未暂存、16 未跟踪，57 份原件、23 项链接输入、439 份安装文件及 229 项 A3 证据与清单相符。B2 的 113 项证据未变。从 B2 原件重建的差异与 `A3.diff` 一致。仅 RecentProjects.cpp、原 tasks 和本单变化，产品接口与直接消费者未变。A3 清单 SHA-256 为 `b3722e57128841bee9326bc694a7959ec917c53477044f1394a007dab944e113`。
- **独立实跑**　Windows x64，MSVC 19.44，Release 静态 CRT，RTX 4080 Laptop，1280 × 720、96 DPI。[B3 编译入口](../../../../build/I02-D01-T01/B3/link.ps1)链接 A3 目标库，独立项目、工作目录和用户文件。按 [B3 回执核对](../../../../build/I02-D01-T01/B3/audit.py)复查路径、两级目录身份、场景顺序、原件及结果。窗口与短采样使用 A3 安装程序。复跑应另用隔离副本，保留签收现场。
- **相邻回归**　[文档与目录](../../../../build/I02-D01-T01/B3/cpu.log)、[记录状态](../../../../build/I02-D01-T01/B3/state.log)覆盖原根保存、版本变化、目标和活动根替换、同址换根、仅换 Assets、旧格式与移除。[菜单](../../../../build/I02-D01-T01/B3/guard.log)以正式 ImGui 和 Workspace 在两种尺寸复跑 32 组，24 组失效按下无重放，新点击、键盘各触发一次，六组告警变化时仍只打开 Import Model。
- **固定采样**　从 [Runtime 接入](../../../../Runtime/Main.cpp#L829)核对到 [EditorSession](../../../../Editor/Session/EditorSession.cpp#L585)。以刚恢复的八组记录为对照，[短采样](../../../../build/I02-D01-T01/B3/benchmark.log)的 GL 使用安装默认根，VK 使用显式乙项目 Assets，均未采用最近项目 Station。个人记录和布局内容、修改时间未变。核对程序、场景与依赖、Shader 包、提交票据和退出。画布均为 602 × 556，有效矩形 `[0,52,602,451]`，12 个可见 Primitive、3 盏灯，叠加已呈现。
- **复用与限制**　保留 B1 的完整文件审查与 B2 的同路径跨进程、模型在途退休等结论及其原适用版本。A3 未改动这些流程，记录合并和消费以本轮实跑为准。B3 未重建 Debug，未重跑全部部署、权限、热重载、GPU 在途和故障矩阵，未验证其他设备或多进程同时写同一用户文件。不作性能结论。

<a id="问题与整改"></a>
## 审查发现与整改

### CR-001 [P1] 同路径换成另一物理项目后，旧场景记录可直接打开新项目的同名作品

- **位置与依据**　[RecentProjects.cpp](../../../../Editor/Session/RecentProjects.cpp#L146) 78–100、137–170 按路径恢复并提升整组。[EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp#L587) 587–588 和 [SceneDocuments.cpp](../../../../Editor/Session/SceneDocuments.cpp#L610) 610、736、746 仅登记路径。[ProjectMenu.cpp](../../../../Editor/Panels/ProjectMenu.cpp#L63) 62–96 同样按路径归组。对照[按实际项目分组](design.md#workspace)及[最近场景增量](specs/editor-session-input/spec.md#L19)。
- **触发、实际与影响**　以 `Station` 打开[甲的 96 lux 场景](../../../../build/I02-D01-T01/B1/ui1/view.png)后退出。把甲移到 `Prior`，在原路径放入根及 Assets 身份均不同的乙。显式进入乙，尚未在乙打开或保存任何场景，[Recent Scenes 里已有甲的条目](../../../../build/I02-D01-T01/B1/ui2/recent.png)。点击即打开[乙的 24 lux 同名作品](../../../../build/I02-D01-T01/B1/ui2/view.png)。同进程经 CommitProject 也复现旧列表继承。用户可能据此继续编辑错误的作品。本次两份场景字节未变，实际 Open 遵守乙的文件边界。
- **修正与复验**　最近场景随可核实的项目身份归组。相同路径已换根或换 Assets 时，不能直接继承旧快捷入口。保留失效记录的移除能力。用不同内容、相同相对名分别做同进程切换、跨进程重入和仅替换 Assets，首次进入新项目应无旧场景，成功打开后才登记。重选未变化的项目及其 Assets 仍保留原文档与正确记录。
- [x] A 已整改并自检
- A 修正与证据　用 [ProjectIdentity](../../../../Engine/Core/ResourceIO.hpp) 统一比较卷路径、根及 Assets 两级文件索引与创建时间。进入项目、成功打开和保存均从实际 ProjectRoot 登记，菜单只展示身份相符的场景。路径相同但身份不同会清空旧快捷入口。无身份的旧记录仍可选项目，首次重入不带入场景。该标识只用于比较，不能授权文件操作。[同进程](../../../../build/I02-D01-T01/A2/final/cpu.log)原例由 1 条变为 0 条。[四次独立进程](../../../../build/I02-D01-T01/A2/final/native.log)从 96 lux 项目切至同址 24 lux，再仅换 Assets，进入时均无旧场景。第四次保持身份，从最近场景正常重开 96 lux。重选原 Assets 保留当前选择和文档，原件摘要不变。
- [x] B 已复核通过
- **B2 通过**　[同进程](../../../../build/I02-D01-T01/B2/cpu.log)换根后旧场景数为 0。[安装版四次重入](../../../../build/I02-D01-T01/B2/native.log)分别覆盖初次进入、同路径换根、只换 Assets、身份不变时从 Assets 进入。[换根](../../../../build/I02-D01-T01/B2/ui2/disabled.png)及[只换 Assets](../../../../build/I02-D01-T01/B2/ui3/disabled.png)后点击灰色 Recent Scenes 无动作，实际打开后才登记。重选原 Assets [保留 96 lux 和选择](../../../../build/I02-D01-T01/B2/ui1/same.png)，第四次可从[对应条目](../../../../build/I02-D01-T01/B2/ui4/recent.png)恢复[同一作品](../../../../build/I02-D01-T01/B2/ui4/view.png)。[失效移除与旧格式](../../../../build/I02-D01-T01/B2/state.log)通过。补身份顺序、借用期限及登记时机。

### CR-002 [P2] 在文件槽占用时按下禁用的 Open Project，空闲后松手仍发出选目录请求

- **位置与依据**　[ProjectMenu.cpp](../../../../Editor/Panels/ProjectMenu.cpp#L41) 41–58 按当前帧启用 MenuItem。[EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp#L1765) 1765–1767 交给 [Runtime](../../../../Runtime/Main.cpp#L401) 下一轮执行。固定版 MenuItem 使用释放触发。见[文件操作互斥场景](specs/scene-document-persistence/spec.md#L24)。
- **触发、实际与影响**　[menu.cpp](../../../../build/I02-D01-T01/B1/menu.cpp) 先发起真实 Save As，再展开 File，按住灰色入口，推进保存回执后在原处释放。[mode 2](../../../../build/I02-D01-T01/B1/menu.log) 第 10 轮 `op=1`，第 11 轮 `op=0`，第 13 轮交出 `picker=1`。始终忙为 0，正常点击为 1。Runtime 会据此调用系统选择器。该用例止于工作区交出意图，未操作原生弹窗。
- **修正与复验**　拒绝从无资格阶段延续的激活，保留正常鼠标和键盘操作。覆盖保存、打开和取消收尾跨越按下与释放，均不应交出选择请求。随后一次新的有效操作只打开一次，最近项目不得重放旧操作。
- [x] A 已整改并自检
- A 修正与证据　在 [File 菜单](../../../../Editor/Panels/ProjectMenu.cpp)和[原文件动作](../../../../Editor/Panels/Workspace.cpp)对禁用入口按下的左键单独持有到释放，不改变合格按键与鼠标的触发方式。[原例](../../../../build/I02-D01-T01/A2/final/menu.log) mode 2 与 3 的 picker 均由 1 降为 0。[两种宽度](../../../../build/I02-D01-T01/A2/final/controls.log)覆盖保存、打开换文档、取消收尾、最近项目、直接释放和键盘。追加检查在初次修正中发现从相邻禁用行移入仍能触发，已扩至相关禁用入口。[最终跨行检查](../../../../build/I02-D01-T01/A2/final/edges.log) 6 组均拒绝旧操作，新点击仅产生一次意图。
- [x] B 已复核通过
- **B2 通过**　[原例](../../../../build/I02-D01-T01/B2/menu.log)第 10 轮占用、第 11 轮空闲，mode 2、3 在第 13 轮均为 `picker=0`，正常点击为 1。[两档窗口检查](../../../../build/I02-D01-T01/B2/guard.log)在 1280 × 720 和 656 × 440 下共 24 组旧按下，覆盖保存、打开换文档、取消、立即松手、最近入口及从新建、打开、保存、另存、关闭行移入。旧输入未交出请求，随后新点击和两组键盘激活各交付一次。补明鼠标位置、持有期和 ImGui 上一项的调用条件。

### CR-003 [P2] 最近记录的异步写入告警移动 File 菜单中的操作目标

- **位置与依据**　[ProjectMenu.cpp](../../../../Editor/Panels/ProjectMenu.cpp#L100) 100–105 在[原文件动作列表之前](../../../../Editor/Panels/Workspace.cpp#L1246)按需插入可折行文字。[保存回执](../../../../Editor/Session/SceneDocuments.cpp#L746)可触发该写入。违反[异步反馈期间保持交互目标稳定](../../../specs/editor-session-input/spec.md#L317)。
- **触发、实际与影响**　[shift.cpp](../../../../build/I02-D01-T01/B1/shift.cpp) 在另存期间展开 File，指针停在仍可用的 Import Model。只阻止替换 `RecentProjects.json`，场景保存成功。[mode 2 与 3 对照](../../../../build/I02-D01-T01/B1/shift.log)中窗口及指针不变。告警使菜单内容下缘由 281 移至 318，原坐标 `(98,273)` 点击从 Import Model 变成 Save Scene As。误入的是另存弹窗，未提交第二次写入。
- **修正与复验**　让提示可查且不移动已有操作。固定指针，对照设置可写、拒写和恢复，在普通及窄窗口核对悬停、按住与释放。Import Model 始终保持资格和位置，不应转到另一动作。
- [x] A 已整改并自检
- A 修正与证据　将可变行数的告警移至 Current project 标题旁，固定预留 `[!] Recent` 的位置，悬停查看原因。[原例](../../../../build/I02-D01-T01/A2/final/shift.log)与 [controls](../../../../build/I02-D01-T01/A2/final/controls.log) 的 1280 × 720、656 × 440 均核对可写、拒写及恢复。受控布局的菜单内容下缘始终为 281，指针停在或按住 `(98,273)` 时只进入 Import Model。正式窗口另核对[写入被拒](../../../../build/I02-D01-T01/A2/final/warning/denied.png)及[恢复](../../../../build/I02-D01-T01/A2/final/warning/recovered.png)，提示可查，恢复后撤下。
- [x] B 已复核通过
- **B2 通过**　[原例](../../../../build/I02-D01-T01/B2/shift.log)可写或拒写均进入 Import Model。[两档窗口六组](../../../../build/I02-D01-T01/B2/guard.cpp)覆盖悬停、按住期间提示出现或撤下，菜单下缘均为 281，`(98,273)` 始终只打开导入窗口。核对 A2 安装版[拒写](../../../../build/I02-D01-T01/A2/final/warning/denied.png)和[恢复](../../../../build/I02-D01-T01/A2/final/warning/recovered.png)原图，标记可查且恢复后撤下。固定提示占位的注释与布局一致。

<a id="cr-004-b2"></a>
### CR-004 [P2] 个人记录短暂不可读，恢复后会用残缺列表覆盖原文件

- **位置与依据**　[RecentProjects.cpp](../../../../Editor/Session/RecentProjects.cpp#L41) 41–107、109–135、137–170。Load 失败仍启用写入，后续 Remember 保存整份内存列表。成功后原写入告警也未撤下。依据[跨进程记录与故障隔离](specs/editor-session-input/spec.md#L19)和[设置文件失败保护](design.md#workspace)。
- **触发、实际与影响**　[settings.cpp](../../../../build/I02-D01-T01/B1/settings.cpp) 先存两组有效记录，临时持有文件使读取和替换失败，按接入顺序 Load、Remember。锁定期间原件仍在。解除占用后再登记当前场景，[结果](../../../../build/I02-D01-T01/B1/settings.log)显示磁盘由两组降为一组，重载也仅一组，其他项目的快捷记录丢失。界面仍会显示 `Recent projects are available for this session only`。未删除任何项目或场景。
- **修正与复验**　区分首次无文件与未取得现有完整列表。恢复可写后先保全此前记录，再合入本次变动，或在无法确定基线时保持会话内更新。提示应反映实际持久化状态。重放临时占用、解除、登记和重启，核对未移除的两组均保留，再试主动移除、持续拒写和损坏输入。
- [x] A 已整改并自检
- A 修正与证据　首次确认无文件才允许从空列表写入。已有文件整份解析成功后才发布，暂时不可读时保留会话新增项并在后续操作重试，按物理身份、最近顺序与原件合并。成功写入撤下告警。若尚不能取得原件就主动移除，余下会话只更新内存，避免覆盖未读记录或重新带回已移除项。[原例](../../../../build/I02-D01-T01/A2/final/settings.log)解除锁定后重载保留两组。[扩展检查](../../../../build/I02-D01-T01/A2/final/state.log)核对合并顺序、连续拒写、恢复、移除、损坏及过大输入、旧记录和 8 项上限，原文件未被残缺列表替换。
- [x] B 已复核通过
- **B2 未通过，沿 CR-004 退回 A。** [原两项目案例](../../../../build/I02-D01-T01/B2/cpu.log)解锁后重载保留两组，告警已清。[状态回归](../../../../build/I02-D01-T01/B2/state.log)覆盖拒写恢复、主动移除、旧身份、深层及超大输入。以下两条仍会静默写回不完整的个人记录。依据同上及[现行恢复说明](../../../../Docs/Build.md#run-options)，影响限最近入口与个人记录原件，未见场景正文损失。
  1. **满列表丢场景。** [Restore](../../../../Editor/Session/RecentProjects.cpp#L186)倒序合入已去重的会话列表，每次 [Promote](../../../../Editor/Session/RecentProjects.cpp#L63) 都在第 89 行立即裁剪。[文档级复现](../../../../build/I02-D01-T01/B2/documents.cpp)以正式 Save As 建立 P0…P7 八组，每组含 old，P7 最旧。独占记录后从 P7 启动，依次提交切换到新 P8、回 P7，解锁后在 P7 成功 Open 同目录的 new。合入 P8 时 P7 被提前移出，随后合入 P7 已找不到 old。[实测](../../../../build/I02-D01-T01/B2/documents.log)退出 4。[全程可读](../../../../build/I02-D01-T01/B2/22726895619600/control.json)和[解锁恢复](../../../../build/I02-D01-T01/B2/22726895619600/recovered.json)重载后都是 P7、P8、P0…P5，唯一区别是 P7 从 `[new, old]` 变为 `[new]`。两份场景各 371 B，字节未变。另有[直接调用对照](../../../../build/I02-D01-T01/B2/recovery.log)。
  2. **损坏前缀被写回。** [读取与解析](../../../../Editor/Session/RecentProjects.cpp#L126)把正文直接交给[固定版解析器](../../../../ThirdParty/json/single_include/nlohmann/json.hpp#L8617)，原始 NUL 可提前结束输入。第 193 行接受仅解析出的前缀，[交互启动](../../../../Editor/Session/EditorSession.cpp#L588)随即登记当前项目并[替换原件](../../../../Editor/Session/RecentProjects.cpp#L230)。[安装版复现](../../../../build/I02-D01-T01/B2/badprofile.py)给合法单项数组拼接一个字节和完整八组数组，两个 3144 B 输入仅偏移 350 不同。`x` 触发[告警](../../../../build/I02-D01-T01/B2/invalid-text/issue.png)且保留原件，`0x00` 却在[菜单](../../../../build/I02-D01-T01/B2/invalid-nul/projects.png)发布前缀项目 P0，无告警，[原件变为 648 B](../../../../build/I02-D01-T01/B2/badprofile.log)，只剩当前项目和 P0。两组目录均保留 `original.bin` 与 `observed.bin`。
  3. **修正预期与复验。** 对照同样的成功操作，按身份合并时保全最终留在八组内且未被移除的场景，再执行容量裁剪。整份记录无法确认时不得发布其前缀或覆盖原件，保留会话内操作和可辨提示。以新目录复跑上述对照，核对顺序、身份、场景名、原件字节和重启结果，再查同址换根、旧记录、主动移除和正常写回后的提示。已补注当前合入顺序及读写失败状态，整改后复核。

- **A3 修正与自检，待 B 复核**　B2 两条反例均成立。按同一编号继续，保留 A2 记录。以下路径相对 `build/I02-D01-T01/A3/`。
  1. **满列表**　[最近记录](../../../../Editor/Session/RecentProjects.cpp)先登记触发重试的访问，恢复时把已有的两份有界列表按实际身份合并，整批完成后再裁到八组。最多临时合并十六个项目，单项目保留最近八个不同场景。[旧程序](../../../../build/I02-D01-T01/A3/repro/B2/documents.log)重现 P7 只剩 new，退出 4。A3 [文档级](../../../../build/I02-D01-T01/A3/documents.log)和[直接调用](../../../../build/I02-D01-T01/A3/recovery.log)的锁定恢复与全程可读对照逐字节相同。重载顺序均为 P7、P8、P0…P5，P7 为 new、old，两份 371 B 场景原件未变。[扩展边界](../../../../build/I02-D01-T01/A3/boundary.log)覆盖三个尾部项目交错重访、场景容量、触发恢复的末次访问及十六组互异项目。
  2. **损坏输入**　读取完整字节后、调用 JSON 解析前拒绝原始 NUL。读取失败保持未取得基线的状态，不发布前缀、不覆盖原件。[旧安装](../../../../build/I02-D01-T01/A3/badprofile-before.log)在 NUL 样本上把 3144 B 缩成 648 B。[A3 安装](../../../../build/I02-D01-T01/A3/badprofile-after.log)复用 B2 两个只差一字节的输入，普通非法字符和 NUL 均保持 3144 B 且内容一致。[提示](../../../../build/I02-D01-T01/A3/checked/invalid-nul/issue.png)可查，[菜单](../../../../build/I02-D01-T01/A3/checked/invalid-nul/projects.png)仅显示本次进入的项目，未发布 P0。另测尾部 NUL、空白后 NUL 均拒绝，合法尾部空白仍可读取。
  3. **恢复与回归**　文件受损时仍能打开参考场景并使用[本次会话的场景入口](../../../../build/I02-D01-T01/A3/checked/repair/sessionOnly.png)。在隔离副本恢复八组有效数据后，从菜单重开，Station 与 P0…P6 合入且[告警撤下](../../../../build/I02-D01-T01/A3/checked/repair/restored.png)，[再启动](../../../../build/I02-D01-T01/A3/checked/reopen/recent.png)无重复。[状态检查](../../../../build/I02-D01-T01/A3/state.log)与[文档回归](../../../../build/I02-D01-T01/A3/cpu.log)核对同址换根、只换 Assets、旧记录、移除、持续拒写及恢复。首次附加检查未观察到写回，保留 `badprofile-first.log`。[逐步复跑](../../../../build/I02-D01-T01/A3/shortcut.log)确认指针仍悬停在[已展开的子菜单](../../../../build/I02-D01-T01/A3/shortcut/repair/afterEsc.png)，快捷键没有发出 Open。退出菜单后确认[实际打开对话框](../../../../build/I02-D01-T01/A3/shortcut/repair/retryTyped.png)，提交后正常合并。

- **B3 通过，CR-004 关闭。** [两项目原例](../../../../build/I02-D01-T01/B3/cpu.log)解除占用后保留两组，提示已撤下。下列两条 B2 反例均已修复。
  1. **满列表。** [文档实跑](../../../../build/I02-D01-T01/B3/documents.log)与[直接调用](../../../../build/I02-D01-T01/B3/recovery.log)均重放 P7 → P8 → P7，解锁后打开 new。[全程可读](../../../../build/I02-D01-T01/B3/23822456741300/control.json)与[锁定恢复](../../../../build/I02-D01-T01/B3/23822456741300/recovered.json)逐字节相同，顺序 P7、P8、P0…P5，P7 保留 new、old，两份 371 B 正文未变。
  2. **损坏记录。** [正式窗口](../../../../build/I02-D01-T01/B3/window.log)重放 B2 在偏移 350 分别为 `x`、`0x00` 的两个 3144 B 样本。原件均逐字节保留，NUL [提示可查](../../../../build/I02-D01-T01/B3/invalid-nul/issue.png)，[菜单](../../../../build/I02-D01-T01/B3/invalid-nul/projects.png)未发布前缀项目。重启后仍能打开场景。修复文件后先在[会话列表](../../../../build/I02-D01-T01/B3/repair/session.png)点击移除，[磁盘](../../../../build/I02-D01-T01/B3/repair/post-remove.json)保留 Station 和 P0…P6，Station 场景为空，[告警撤下](../../../../build/I02-D01-T01/B3/repair/restored.png)。重新打开后仅登记一次，再启动可从[唯一入口](../../../../build/I02-D01-T01/B3/reload/recent.png)重开 [96 lux 作品](../../../../build/I02-D01-T01/B3/reload/view.png)，四次退出均为 0。
  3. **交叉检查。** [新增用例](../../../../build/I02-D01-T01/B3/combo.cpp)在记录锁定期间更换 P6 的 Assets，先恢复读权限，以最旧的 P7 触发合并，拒写时移除场景，再恢复写入。[结果](../../../../build/I02-D01-T01/B3/combo.log)显示 P6 只保留新目录的场景，P7 按最近顺序补齐八项，已移除项未复现。恰好 1 MiB 的合法记录可读，多一字节、末尾原始 NUL 及项目、身份、场景字符串中的转义 NUL 均未发布或写回。五组在修复后均恢复写入。

### CR-005 [P2] 当前复测说明与参考场景操作入口仍指向旧布局

- **位置与依据**　[复测步骤](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#L96)第 96 行、[参考场景说明](../../../../Assets/README.md#L52)第 52 行。对照 [A 任务 1.3 和 4.2](tasks.md)、[当前采样口径](../../../../Docs/Build.md#runtime-benchmark)与[随包操作指南](../../../../Runtime/Runtime.md#view)。
- **触发、实际与影响**　按当前默认布局在 1280 × 720、100% 缩放下核对。复测说明仍将 602 × 601、`[0,75,602,451]` 写作当前值，本候选的[双端报告](../../../../build/I02-D01-T01/reports.log)为 602 × 556、`[0,52,602,451]`。资产说明要求在 `View Settings > Preview` 选择物理受光，当前成功 Open 已自动请求，控件位于视口及 `Render > Path & quality`。照旧说明可能误判负载或找不到入口。
- **修正与复验**　保留历史基准，明确区分旧布局与当前复测条件，可链接到单一现行说明。按更新后的操作打开参考场景，对照当前菜单和同配置报告的 display、render、imageRect。无需重测历史性能。
- [x] A 已整改并自检
- A 修正与证据　将[旧复测画布](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#replay)明确标为历史条件，现行口径统一引用[构建说明](../../../../Docs/Build.md#runtime-benchmark)。修正[参考场景](../../../../Assets/README.md#forward-参考场景)打开后的自动受光和切换入口。实看[视口下拉框](../../../../build/I02-D01-T01/A2/final/ui2/preview.png)和 [Render 面板](../../../../build/I02-D01-T01/A2/final/ui1/render.png)。[四份短采样](../../../../build/I02-D01-T01/A2/final/benchmark.log)在 1280 × 720、100% 缩放下均得到 display 和 render 为 602 × 556、imageRect 为 `[0,52,602,451]`，历史计时未改。
- [x] B 已复核通过
- **B2 通过**　实看[受光与 Render 面板](../../../../build/I02-D01-T01/B2/ui1/render.png)、[视口预览入口](../../../../build/I02-D01-T01/B2/ui2/preview.png)。[短采样](../../../../build/I02-D01-T01/B2/benchmark.log)以安装默认根和显式乙项目根分别运行 GL 与 VK，另核对 A2 显式 Assets 的原报告。1280 × 720、100% 下 display 与 render 均为 602 × 556，imageRect 为 `[0,52,602,451]`，叠加已呈现，12 个可见 Primitive、3 盏灯。核对正文、依赖、程序、Shader 包和采样票据，个人记录未改。历史值与现行入口已分清，保留 A 的说明。

### 非阻塞的目录命名歧义

[解析分支](../../../../Engine/Core/ResourceIO.cpp#L292)按设计优先把末级 `Assets` 当作父项目的资源目录。[CPU 对照](../../../../build/I02-D01-T01/B1/cpu.log)中同时存在 `A/Assets/Assets` 时，显式选择 `A/Assets` 和 `A/Assets/Assets` 分别得到 A 和 A/Assets。两种解释各自有依据。建议在使用说明指出同名嵌套时如何选中内层项目，保留当前选择规则供维护者判断。

B2 核对[运行说明](../../../../Docs/Build.md#run-options)与[嵌套目录对照](../../../../build/I02-D01-T01/B2/cpu.log)，选择内层 Assets 的示例与行为一致。该建议已落实。

## B 的注释覆盖

通读 A1 的 40 份产品与随包输入，另核对涉及的计划、说明和增量。32 份第一方代码或构建文件补注，另 7 份代码或构建文件保留现有说明，随包指南按实际操作核对。详见[逐处差异](../../../../build/I02-D01-T01/B1/comments.diff)。

| 文件或模块 | 职责与接口合同 | 流程、失败状态与剩余缺口 |
|---|---|---|
| Core ResourceIO、AssetManager、GltfImport、GltfResources、SourceVerification | 补根快照与句柄寿命、服务内请求号、URI 基准与固定源核对。保留导入计划、摘要和预算说明 | 针对实际读句柄和写入祖先核对边界，沿场景依赖、物理编辑和刷新追到消费者。路径记录不能代替目录身份，见 CR-001 |
| Platform FolderPicker、GlfwPlatform、UserSettings、RecentProjects | 补窗口与 COM 借用、模态返回、用户位置、记录格式和菜单借用期 | 核对取消、独立替换及失败。最近记录身份、恢复后的列表和提示随 CR-001、004 复查 |
| ProjectMenu、DocumentPanel、Workspace | 补 File 入口、固定目标、草稿和文档确认区别，保留完整工作区的路由与布局说明 | 沿 WorkspaceFeedback、PanelUi 和 ImGui 接入核对提示与实际动作。输入有效期和菜单位置见 CR-002、003 |
| EditorSession、SceneDocuments、SceneDocumentAssets、AssetBrowser | 补借用终点、保存后续动作、关闭优先、两阶段提交和候选释放 | 追到 SceneImport、PhysicalEdits、EditHistory、View、缩略图、UI 纹理、Frame、Forward 和两类读回。已发工作按原提交退休 |
| Runtime Main、Resources、Benchmark、BenchmarkReport 及三份 CMakeLists | 补选择与重新借用顺序、默认配置和采样来源、COM 私有依赖。保留现有生成、安装和统计口径说明 | 核对图标、程序包、重载临时目录、套件清单与报告。说明差异见 CR-005。本轮无 Shader 源码改动 |

**B2 增量**　沿 B1 完整文件覆盖逐份核对 A2 九份变化及消费者。[补注差异](../../../../build/I02-D01-T01/B2/comments.diff)覆盖以下三组。

- **ResourceIO 头与实现**　说明两级目录取值次序、时间单位和引用有效期。保留句柄保护与实际读写复验说明。
- **RecentProjects 头与实现、EditorSession、SceneDocuments**　补清菜单借用何时失效、项目进入及原根保存的登记边界、读失败与写失败的差别。按实际行为说明逐次裁剪，CR-004 的恢复及异常输入处理仍需随整改核对。
- **ProjectMenu、Workspace 头与实现**　补禁用行鼠标归属、跨行释放、场景身份筛选。核实图标只追加绘制命令，未替换 ImGui 的上一项，保留固定提示占位说明。

**B3 增量**　通读 [RecentProjects.cpp](../../../../Editor/Session/RecentProjects.cpp) 与头文件，沿用户文件替换、启动登记、项目提交、文档打开与保存、菜单读取和移除追到实际消费者。[本轮补注](../../../../build/I02-D01-T01/B3/comments.diff)说明项目和场景分别何时裁剪、原始与转义 NUL 的检查位置、合并失败保留的会话状态及移除时重新定位的原因。保留头文件的借用和失败合同，其他模块沿用已核对的 B1、B2 说明。无遗留注释缺口。

## B 的验收

### B1 · 首审记录

- **版本与问题处置**　A1 → B1 首审结束，CR-001–005 全部待 A。未复核、未签收。B1 补注后按 A1 相同算法计算的 40 项产品摘要为 `c5c39ae52d36afd66ca9670d008d65e25faa08237d27e66f74fa92ee40c57f0f`。`B1/reviewed.json` 仅供差异核对。
- **代码正确性**　未通过。当前证据支持原根文件保护、保存版本门控和受测设备上的旧候选退休。最近场景归属、文件菜单交互、记录恢复与说明仍需整改。
- **注释可读性**　已完成首审补注。[L0 检查](../../../../build/I02-D01-T01/B1/l0.py)逐份比较 A1 原字节，变动限整行注释，非注释字节、行尾和指令不变，未触及宏续行或行号依赖。工作区差异检查、本单和任务链接检查、OpenSpec 单项及全量严格校验均通过（58/58）。复核时按实际整改同步相关说明，再分别判断正确性和可读性。

### B2 · 复核结论

- **版本与处置**　[候选 A2](#a2) → [B2](#b2)。CR-001、002、003、005 复核通过，CR-004 退回整改。B2 补注后 40 项摘要为 `ceb4ecba36ad89810209fce442c005d9c8bcdc97d196115d3eb32f1e1665e049`，`B2/reviewed.json` 供下一轮核对差异，不作签收凭据。
- **代码正确性**　未通过，未签收。[CR-004](#cr-004-b2) 两条反例均有对照和磁盘结果，交 A 修正后再验。保留本轮已通过的证据，下一轮按实际差异复核。
- **注释可读性**　已完成本轮补注，暂不签收。待 CR-004 合并顺序、损坏输入和恢复后状态确定再审。[L0 核对](../../../../build/I02-D01-T01/B2/l0.py)确认改动仅含整行说明和一处字段尾注，非注释字节、行尾、指令及宏续行未变，无行号依赖。工作区差异检查、问题单及任务链接、OpenSpec 单项和全量严格校验通过（58/58）。仅勾本单四个 B 复核项，任务表未改。

<a id="b3-signoff"></a>
### B3 · 最终双签

- **签收版本**　2026-12-29，`v2.0@8b4c04707303edd87dad40219dfbc8d557716164` 加 A3 工作树和 B3 纯注释。A3 Release exe SHA-256 为 `cc0df4c3e14ebc2c55d37cabdae799ad800ae2040ce2adb0f24a517983bccdd7`。按 A3 算法，补注后 40 项产品与随包输入 SHA-256 为 `4faee3a8f5f8c703b9f39de23aa2422d7bc4727b2e5509f2fd69e2d622789b3b`。逐文件签收清单在 [B3 目录](../../../../build/I02-D01-T01/B3/)的 `signed.json`，含未跟踪输入、程序、链接、安装和实测证据摘要。
- **代码正确性 · 已签收。** 范围为本 T 的项目根选择、文档切换与文件边界、最近入口、用户设置故障隔离及固定采样来源。[B2](#b2) 通过 CR-001、002、003、005，[B3](#b3) 通过 CR-004，五项均已修复，无撤回或未关闭项。证据与限制见各轮实测。
- **注释可读性 · 已签收。** 覆盖本轮涉及的完整第一方文件及整改影响。[L0 核对](../../../../build/I02-D01-T01/B3/l0.py)确认相对 A3 的产品变化仅为 RecentProjects.cpp 的四处整行说明，非注释字节、行尾和指令不变，无宏续行或行号依赖。只勾 CR-004 的 B 栏及 [7.1](tasks.md)。交 A 核对签收输入，产品或构建输入变化时交 B 复核受影响部分。

A 将最终验证记入 change tasks，按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)留存签收记录后复位。
