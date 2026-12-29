# Code Review

[当前工作](../../../../Docs/Iteration.md#current-stage) · [审查规范](../../../../.agents/skills/physara-review/SKILL.md) · [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) · [调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)

<a id="handoff"></a>
## 本轮交接

| 项目 | 记录 |
|---|---|
| 状态、轮次与下一责任人 | 2026-12-29 · **[B4 已分别签收代码正确性和注释可读性](#b4-result)**。[CR-001](#cr-001) 本轮通过，CR-002–010 保留原结论，十项均关闭。由 A 核对最终输入并完成第 8 组，D02 尚未验收 |
| 完整任务编号、change 与审查边界 | [I01-D02-T05](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t05) · [visualize-and-link-editor-diagnostics](proposal.md) · [设计](design.md) · [任务](tasks.md#a1)。试用 05、06、18、27、28 和 D02 预演 |
| A / B 会话及候选版本 | A1 为 Agent-A 开发会话，B1 为独立 Agent-B 首审会话。基准 `v2.0@3053485c9990a91916231a98cd6f4df825b245c6`，T04 已归档提交。A1 输入 `2ee001adaee964cd3acf771ccbf16190eb6d401bf41d89f86c100645fd00c674`，见[差异和安装身份](#a1-inputs)，B 补注释后输入 `9b6338d9…`。同一 A 会话交 [A2](#a2)，输入 `4a4f245b…`、正式程序 `b2354c4d…`。B2 补注释后交回 [`b7476d6d…`](#b2-notes)。同一 A 会话交 [A3](#a3)，输入 `230a6ab2…`、正式程序 `c6c79b61…`。B3 补注释后交回 [`fddaa177…`](#b3-notes)。本轮同一 A 会话交 [A4](#a4)，输入 `c4bb29e8…`、正式程序 `2ac3e97b…`。独立 B 会话复核并补注释后签收 [B4 `10206f82…`](#b4-result) |
| A 建议的审查档位 | **X · GPT-6.3 Astra · `max`**。沿用 X。重点复核主路声明失败后保留首错、双路同次重建、拾取单次复制与持续拒绝。需区分轮次、图代、两路接受和实际选择 |
| B 实际审查配置 | B1 首审、B2、B3 和 B4 复核均由独立 Agent-B 在 Codex 执行。实际档位、精确模型与推理级别待确认。A 的 X 为建议 |
| 检查入口、覆盖与限制 | [B4 复验与限制](#b4) · [最终注释](#b4-notes) · [双项签收](#b4-result) · [A4 输入](#a4) · [实测与限制](#a4-checks) · [B3 范围与限制](#b3) · [A3 输入及命令](#a3) · [声明与交付](#a3-regression) · [程序、票据及限制](#a3-shader) · [B2 复核与限制](#b2) · [A2 差异及自检](#a2) · [回归与限制](#a2-shader) · [A1 自检](#a1-checks) · [A1 范围与缺口](#a1-limits) · [A1 证据散列](../../../../build/I01-D02-T05/A1/evidence.json) · [B1 覆盖与限制](#b1) · [问题单](#问题与整改) |

<a id="a1-inputs"></a>
### A1 · 输入与复核方法

从仓库根工作。下文 `$a` 为 `build/I01-D02-T05/A1`。该目录只放开发证据。B 如需重跑请用自己的目录和独立配置，保留 A 的原件。

- 开工时没有暂存，未暂存为迭代入口和 I01 计划，未跟踪为本 change 的 7 份工件。交审时[工作区清单](../../../../build/I01-D02-T05/A1/handoff.json)含 **0 暂存、52 未暂存、12 未跟踪**。未暂存含 46 项产品与构建输入、两份迭代文件、本单、Build 和架构 Lifetime、Output。未跟踪含原 change 七件及 [Explorer.cpp](../../../../Editor/Diagnostics/Explorer.cpp)、[Issues.cpp](../../../../Editor/Diagnostics/Issues.cpp)、[Overview.cpp](../../../../Editor/Diagnostics/Overview.cpp)、[GraphInspection.hpp](../../../../Engine/Renderer/RenderGraph/GraphInspection.hpp)、[Gray.glsl](../../../../Shaders/Passes/SurfacePreview/Gray.glsl)。随包 `Runtime/Runtime.md` 计入产品。
- [精确文件及 SHA-256](../../../../build/I01-D02-T05/A1/inputs.json)覆盖根 CMakeLists、Assets、Editor、Engine、Platform、RHI、Runtime、Shaders、ThirdParty 的 Git 跟踪与未忽略输入，共 2,047 项。按相对路径排序的紧凑 JSON 再取 SHA-256 得候选编号。[已跟踪产品补丁](../../../../build/I01-D02-T05/A1/product.patch)外还需上述五个新文件。[候选留底](../../../../build/I01-D02-T05/A1/source/)含 51 项变更原文。问题单随交接流转，不参与候选散列。
- [编译](../../../../build/I01-D02-T05/A1/candidate.log)及[安装](../../../../build/I01-D02-T05/A1/install-A1.log)使用 VS 2022 x64、MSVC 19.44、静态运行库 Release。[原安装](../../../../build/I01-D02-T05/A1/A1/)与搬移副本 `current` 共 438 项原件相同，`Physara.exe` 为 `7fa531c4b195bd9c6fa3557a4f94c20fe2698e796e20216f0c2d9ad0da4a4086`。[包清单](../../../../build/I01-D02-T05/A1/package.json)含编译器、三组生成接口、381 个程序包和副本追加的 24 个场景。六份 `*Preview.d` 引用 Gray.glsl。R4 变动编译器后重建全套包，后续 C++ 增量未重制程序包，安装内容已逐项核对。
- Win32，RTX 4080 Laptop GPU，LUID 87515，OpenGL 4.6 驱动 621.01，Vulkan 原始驱动号 2604679168。按[构建说明](../../../../Docs/Build.md#runtime-install)新前缀安装。原生命令见 [05、06](../../../../build/I01-D02-T05/A1/official.log)及各窗口 `actions.json`。以下只读核对用于 B 首次改动前。

```powershell
$a = 'build/I01-D02-T05/A1'
git status --short --branch --untracked-files=all
git diff --cached --name-status
git diff --name-status
git diff --check
python "$a/audit.py" --handoff
python "$a/evidence.py"
openspec validate visualize-and-link-editor-diagnostics --strict
openspec validate --all --strict
```

<a id="a1-checks"></a>
### A1 · 按消费者复查

**图与选择。** [帧提交](../../../../Runtime/Frame.cpp) → [统计](../../../../Runtime/FrameStatistics.cpp) → [会话](../../../../Editor/Session/EditorSession.cpp)与 [Graph](../../../../Editor/Diagnostics/Explorer.cpp)。对照 [GraphContent](../../../../Engine/Renderer/RenderGraph/GraphContent.hpp)、[对象字段](../../../../Editor/Panels/ObjectFields.hpp)、[材质回执](../../../../Editor/Panels/PhysicalInspector.cpp)和[灯的读取](../../../../Editor/Panels/ShadowInspection.cpp)。

- [小图和发布夹具](../../../../build/I01-D02-T05/A1/checks.cpp)及[结果](../../../../build/I01-D02-T05/A1/checks-final.log)覆盖接受未交换、仅离屏、仅 UI、无票据、失败前缀、环满、复制失败和节流。部分覆盖的缓冲读取为 [0,32)、[32,64)、[64,128)，首末来自同一写者。第二图中完全覆盖切断前版，Load 只有一条输入，另有导入和 70 段共用两个槽，64 行截断可辨。首个上传拒因、附因、同轮缩减、中断重现和目标切换分开核对。
- [受控 UI](../../../../build/I01-D02-T05/A1/session-g.log)核对同名对象、暂停、换标签、底栏折叠、专注、收窄与重开。原生 [操作路径](../../../../build/I01-D02-T05/A1/tour.txt)从统计切到图，锁定窗口清除，沿 [PresentColor](../../../../build/I01-D02-T05/A1/TimedTourGL/users.png) 回到 [UI 消费者](../../../../build/I01-D02-T05/A1/TimedTourGL/back.png)。再查[灯](../../../../build/I01-D02-T05/A1/TimedTourVK/lamp.png)、[实例槽](../../../../build/I01-D02-T05/A1/TimedTourVK/mesh.png)、[隐藏主视口](../../../../build/I01-D02-T05/A1/TimedTourGL/uiOnly.png)及[重新出现](../../../../build/I01-D02-T05/A1/TimedTourVK/resumed.png)。[显式分项计时](../../../../build/I01-D02-T05/A1/ui-checks.log)中 GL 1,400 和 VK 1,502 个场景整图区间均 ready，GL 有一条在退出时 closed 的分项，未补零。

**分箱与上传。** [准备](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp) → [四块写入](../../../../Engine/Renderer/Lighting/FroxelGpu.cpp) → [Forward](../../../../Engine/Renderer/Paths/Forward.cpp) → 存活上传与[面板](../../../../Editor/Diagnostics/Overview.cpp)。[场景构造](../../../../build/I01-D02-T05/A1/fixtures.py)、[正式程序](../../../../build/I01-D02-T05/A1/Official-measures.json)、[分块和像素复算](../../../../build/I01-D02-T05/A1/witness.py)、[逐组结果](../../../../build/I01-D02-T05/A1/readings.log)。

- 双后端各三路径，正式 `--hidden --benchmark-vsync=1`，每组预热 4、取 6 次。83、256 灯有效画面 857×643。高重叠组 262,133 / 262,144 个索引，10,340 / 13,608 格溢出，每次退回查 82 行局部灯。分散组 30,906 索引、0 溢出，全局行有效 0 B 仍写 65,536 B。[画质核对](../../../../build/I01-D02-T05/A1/pixels-qc.log)按有效像素比较，两组 Forward+ 与 Forward 的 HDR 相同，Deferred 满足既有阈值，覆盖与 D32 匹配。
- 三灯导航透视 1920×1080，Forward 82,028 B，Forward+、Deferred 都是 2,245,616 B。差额 2,163,588 B 由四块 720 + 1,048,572 + 1,048,576 + 65,536 B 及 UI 多 184 B 构成。旧 2,163,496 B 扣除四块剩 92 B，与一个 UI 字形相符，未取得旧逐笔回执。[宽窗实看](../../../../build/I01-D02-T05/A1/WideGL/blocks.png)另有栅格，不拿它替代固定输入。双 View 经 [RenderFrame 附加请求](../../../../build/I01-D02-T05/A1/peer.py)实跑，查 [GL 仅离屏分箱](../../../../build/I01-D02-T05/A1/dual4/opengl-N3P0.err)与 [VK 双路分箱](../../../../build/I01-D02-T05/A1/dual4/vulkan-N3P1.err)，两路有效索引各 2,352、300 B。

**预览与成本。** [工作区](../../../../Editor/Panels/Workspace.cpp) → [可采样区域](../../../../Editor/ImGui/UiRenderer.cpp) → [预览准入](../../../../Engine/Renderer/Paths/SurfacePreview.cpp)、[共用屏幕常量](../../../../Engine/Renderer/Paths/ScreenInputs.cpp)、[程序校验](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp)及六个片元入口。

- [改前](../../../../build/I01-D02-T05/A1/Before/preview.png)、[改后](../../../../build/I01-D02-T05/A1/FinalGL/magnified.png)、[1580×880](../../../../build/I01-D02-T05/A1/WideGL/wideLegend.png)、[360×320 自定义布局](../../../../build/I01-D02-T05/A1/FloatVK/legend.png)、[级联](../../../../build/I01-D02-T05/A1/FloatVK/cascade.png)、[AO](../../../../build/I01-D02-T05/A1/FloatVK/ao.png)。查[灰阶输入与定位](../../../../build/I01-D02-T05/A1/narrow.txt)、[越界级联](../../../../build/I01-D02-T05/A1/TimedTourVK/outside.png)、[面](../../../../build/I01-D02-T05/A1/TimedTourGL/face2.png)、[mip](../../../../build/I01-D02-T05/A1/TimedTourGL/level1.png)和[无效输入](../../../../build/I01-D02-T05/A1/TimedTourVK/nan.png)。[旧包与标量](../../../../build/I01-D02-T05/A1/gray.log)、[深度编码](../../../../build/I01-D02-T05/A1/depth-final-qc.log)、[AO 稳定帧](../../../../build/I01-D02-T05/A1/readcompare.log)分开对照。实际 602×556 视图内，Screen AO 从默认切至 [0.95,1] 后改变 79 个显示样点，普通输出未变。
- [正式截图步骤](../../../../build/I01-D02-T05/A1/shot.txt)及[六份产物](../../../../build/I01-D02-T05/A1/ShotVK/settings/Physara/Screenshots/)。同栅格 SceneHDR 和 ViewOutput 各自逐字节一致，含 UI 的 FrameOutput 变化。[TAA 对照](../../../../build/I01-D02-T05/A1/aligned.log)两端同为 T30、相位 3，预览目标 512×472，普通 HDR、D32 与显示色相同，四次正常排空。首次夹具误用 602×556，超范围读回造成夹具重试及退出失败，停止旧进程并保留 `taa10` 负例。只采信[按真实描述取样](../../../../build/I01-D02-T05/A1/typed.py)的重跑。
- [受控拒绝](../../../../build/I01-D02-T05/A1/edges.log)包括旧深度包、恢复、全裁剪和共享额度。非类型化深度组故意拒绝后出现 EditorOverlay 降级，正式采样拒绝该工作量。类型化环境面检查同一候选撤预览，[能准入](../../../../build/I01-D02-T05/A1/continued/vulkan-ScreenP0.err)的 29 次缩减保留同一编号，[仍拒绝](../../../../build/I01-D02-T05/A1/rejected/vulkan-ScreenP0.err)的对照没有票据，保留必需工作首因。
- [计量入口](../../../../build/I01-D02-T05/A1/costs.py)按 [脚本](../../../../build/I01-D02-T05/A1/meter.py)先以 `f-match*` 确认六组同图，再以 `f-meter*` 无读回测量。窗口 1280×720，Forward 三灯有效 602×556，配置、设备、同步和内容按后端固定。12 次预热后取 36 次。None 隐藏，13 历史、14 图、15 日志、16 资源、0 深度。见[原始分布](../../../../build/I01-D02-T05/A1/f-meter-measures.json)及[简表](../../../../build/I01-D02-T05/A1/f-meter-measures.log)，每列为有效数、中位数、最近秩 p95，时间单位 ms。CPU 工作包含 UI，Panel 只计诊断面板，Surface 控件计入 UI。槽忙等待次数均为 0。两端 GPU 各组均有 36 个有效样本。历史各增 36 点，图分别采 8、7 批，Log 各读 7 批，深度从 11 增至 13 Pass。[只留标题](../../../../build/I01-D02-T05/A1/f-title-measures.log)、[折叠](../../../../build/I01-D02-T05/A1/f-fold-measures.log)回到 11 Pass 且上述活动为零。首轮夹具用 FirstUseEver 未强制缩窗，已按实际高度重跑。

**问题、恢复与联验。** [首错](../../../../Engine/Shader/Compiler.cpp) → [热重载](../../../../Engine/Shader/Reload.cpp) → [状态入口](../../../../Editor/Panels/WorkspaceFeedback.cpp) → [问题详情](../../../../Editor/Diagnostics/Issues.cpp)。日志从 [Core](../../../../Engine/Core/Diagnostics.cpp) 按事件种类取值。

- [故障脚本](../../../../build/I01-D02-T05/A1/recheck.txt)只改隔离源根。`DisplayColorGrading.frag` 第 49 行报错时 [请求 5 失败、活动代 2 继续](../../../../build/I01-D02-T05/A1/ReloadFinal/copied.png)，[复制正文](../../../../build/I01-D02-T05/A1/ReloadFinal/clipboard.txt)含四条 include，修回原内容后 [T1153 恢复](../../../../build/I01-D02-T05/A1/ReloadFinal/matched.png)，受光区域与失败时相同。另查 [GL 新内容换代](../../../../build/I01-D02-T05/A1/ReloadAGL/changed.png)、[VK 复用代 3](../../../../build/I01-D02-T05/A1/ReloadAVK/reusedTicket.png)、[原文与剪贴板失败夹具](../../../../build/I01-D02-T05/A1/controls-a.log)。两种正常事件各 [128 条](../../../../build/I01-D02-T05/A1/FloatVK/groups.png)，[展开原序](../../../../build/I01-D02-T05/A1/FloatVK/chronological.png)后可按[正文](../../../../build/I01-D02-T05/A1/FloatVK/filter.png)筛选。
- [D02 预演](../../../../build/I01-D02-T05/A1/flow.txt)由 [GL](../../../../build/I01-D02-T05/A1/FinalGL/actions.json)、[VK](../../../../build/I01-D02-T05/A1/FinalVK/actions.json)各留 28 张客户区画面。新增 Key Light，点选并聚焦 Smooth dielectric，粗糙度 0.85、灯 48 lux、曝光补偿 2 EV，查级联与图，撤销重做。飞行、环绕、平移、捕获中最小化恢复后，取景区域均回到原图。手柄拖动两端各变化 68,597 像素，撤销后差异为零。另在混合与透射同屏时由[测试副本](../../../../build/I01-D02-T05/A1/faults.py)延迟首次单像素读取 3.2 秒，后选点光保留。[GL T154](../../../../build/I01-D02-T05/A1/DelayGL/stderr.txt) 和 [VK T213](../../../../build/I01-D02-T05/A1/DelayVK/stderr.txt) 的旧命中均被拒绝。

**A1 交审检查。** `git diff --check` 通过。13 份改动文档的 465 个本地链接及其中 182 个锚点均可达。OpenSpec 单项严格校验通过，全量 58/58，唯一活动项为本 change。只勾 1.1–5.4，共 21/29。输入与包清单复算一致，1,105 项证据的清单 SHA-256 为 `44e584e52456ce36841bb1fd31f199c609e0cff1f935349f61b163aa48a4f83c`。

<a id="a1-limits"></a>
### A1 · 证据边界

- 正式包、仪表副本和故障注入分开记录。`Official`、`FinalGL/VK`、`ShotVK`、`WideGL`、`FloatVK`、`ReloadFinal` 用 A1 安装程序。`Pixels`、双 View、延迟、压力、TAA 与显隐组基于产品代码另行编译。原始图像通过额外图读取取得，GL 深度用测试副本的 `glGetTextureSubImage`。这些读回不计性能。CPU 乱序、失败、首错超长和剪贴板不可用用[提取的实现与受控回执](../../../../build/I01-D02-T05/A1/proofs.py)验证。
- 同轮 `9a61dde9…` 的 TimedTour、ReloadA 与部分边界读回复用了原生证据。后续仅改连续缩减的记录身份、窄窗及日志展开，381 包一致，分别以连续压力、FloatVK 和最终开窗重验。基准[同路径对照](../../../../build/I01-D02-T05/A1/baseline-qc.log)用 HEAD 源码与 T04 留存库另行链接。把多灯阈值额外用于试用 06，三灯透视的 Deferred 对 Forward 各端有 9 个超限像素。各路径均与改前逐字节一致。结论限此设备和输入，无跨路径等质或提速结论。
- 未制造真实设备丢失、驱动永不完成、系统剪贴板被占或真实显存耗尽。未覆盖全部 DPI、多屏、手势设备、多槽组合与所有故障交错。保留 T01–T04 既有资格和失效规则，未修改同步、拾取或场景行为。交审不替代 B 的正确性、注释签收或签收后复验。

<a id="b1"></a>
### B1 · 独立首审 · 2026-12-29

**退回 A 整改。** 共 10 项，P1 两项，P2 八项。先处理[普通成像受预览影响](#cr-001)和[缺包误报恢复](#cr-002)。其余涉及来源、兼容性和展示。沿原编号逐项回应并保留注释。第 7 组仍待执行，D02 只做过预演。

**候选与检查环境。** 开始时按 [A1 清单](#a1-inputs)逐项重算。分支、HEAD、0 暂存、52 未暂存、12 未跟踪以及 2,047 项输入、51 项产品差异留底和五个新文件均匹配。核对 A1 安装及搬移的 438 项、381 个程序包、三组 21 项生成文件、24 个场景和 1,105 项证据。输入 `2ee001ad…`、安装 `c85c01b9…`、着色程序集 `660cf037…`。A1 原件保留。

- 下文 B1 位于 `build/I01-D02-T05/B1`。独立 [VS 2022 x64 Release 构建](../../../../build/I01-D02-T05/B1/build-release.log)，MSVC 19.44、静态运行库，安装到 B1/stage。[安装清单](../../../../build/I01-D02-T05/B1/products.json)中除 exe 外的 437 项与 A1 相同，B1 原程序为 `80ad667a1632f7902b46afa70ba24f2f9af92ab3b398e1be1ff81885ac57745a`。Win32 x64、RTX 4080 Laptop GPU、LUID 87515、OpenGL 4.6 / 621.01、Vulkan 驱动号 2604679168。实际 B 调度见表首。
- **原生窗口。** 用 A1 的 `7fa531c4…` 程序、按清单建立独立配置与隔离副本。两端各开 1280×720、96 DPI，按[操作脚本](../../../../build/I01-D02-T05/B1/cold.py)查缺包、状态定位、再次需求、原包恢复与退出。VK 另查换图选行。核对 [GL](../../../../build/I01-D02-T05/B1/cold-opengl/actions.json) 与 [VK](../../../../build/I01-D02-T05/B1/cold-vulkan/actions.json) 共 26 张客户区图和文件在位状态。两端退出 0。窗口 T701 仅 UI、最近场景 T668 和采样 G697 可分开辨认，跨页选择另有 CR-005。
- **固定输入。** 在 [B1 搬移副本](../../../../build/I01-D02-T05/B1/prepare.py)以自身正式程序运行 [cases.py lights](../../../../build/I01-D02-T05/B1/cases.py)，`--hidden --benchmark-warmup=4 --benchmark-samples=6 --benchmark-vsync=1`。两端各五组，60 个 GPU 样本均 ready，逐组[原始报告](../../../../build/I01-D02-T05/B1/lights/)及[复算](../../../../build/I01-D02-T05/B1/qc.log)。有效 857×643 的 83 灯 Forward+ 为 262,133 个索引，10,340 / 13,608 格溢出，每次退路查 82 行。256 灯 Deferred 为 30,906 个索引、0 溢出。1920×1080 三灯三路径整图上传依次 82,028、2,245,616、2,245,616 B。差额 2,163,588 B 与 A1 四块实写 2,163,404 B 加 UI 184 B 对上。旧差额多出的 92 B 仍缺历史逐笔凭据。
- **受控检查。** 用 [B1 编译入口](../../../../build/I01-D02-T05/B1/compile.ps1)重编小图及状态夹具。[1,472 项断言](../../../../build/I01-D02-T05/B1/checks.log)及[编译文本、剪贴板失败与计时乱序](../../../../build/I01-D02-T05/B1/controls.log)通过。另以真实统计服务和编辑器布局输入构造 [interleave](../../../../build/I01-D02-T05/B1/interleave.cpp) 与[仅 UI 序列](../../../../build/I01-D02-T05/B1/graph.cpp)。日志的 checks 只断言前置条件与回执路径，反例取实际输出。无槽、上传等待和未交换使用受控回执，未强制驱动故障。
- **仪表副本。** [probe.cpp](../../../../build/I01-D02-T05/B1/probe.cpp)、[读回](../../../../build/I01-D02-T05/B1/probe.inl)与[浮窗控制](../../../../build/I01-D02-T05/B1/testWorkspace.cpp)另行编译，exe `e321a1d5…`。固定预览和范围，记录实际 Bloom、预览及叠加。按 `cases.py bloom`、`B1_AFTER=7` 下的 `pressure.py` 和 `picture.py` 取对照。无读回与取像分跑，读回包含额外图工作，GL 深度用测试读取。CR-001 和 CR-004 的像素只用于同后端对照。Fast 无实际 Screen AO 消费者，未将其当成增强成功样本。VK 的相邻端点鼠标操作未命中输入框，CR-006 采用可读取请求的受控操作。
- **核对后复用。** 见 [A1 原始入口](#a1-checks)。复查多写者与导入、双 View 归属、18 组负载、深度与 AO、TAA 同相位、三种截图、热重载原文和同内容复用、布局及 D02 预演。两端最终窗口各 28 张，核对放大、图、编辑及撤销重做与手势记录。显隐组按相同栅格各 36 样本，历史各增 36，图采集 GL 8 / VK 7，日志各 7，深度 11 → 13 Pass。只露标题或折叠的已测组恢复 11 Pass，对应采集停止。未重跑整套 D02 手势、双 View、计时和热重载，早期 `9a61dde9…` 结果仅作辅助。保留 [A1 限制](#a1-limits)，未扩展为跨路径等质、性能或其他设备结论。
- [B1 证据清单](../../../../build/I01-D02-T05/B1/observations.json)共 213 项，SHA-256 为 `cfc67ce1b9dc012606e458195d447be96f9b05d46d3f80711ae5de58964ec801`。从仓库根可用 `python -X utf8 -B build/I01-D02-T05/B1/verify.py source cases post` 核对本轮输入、差异及对照，用同目录 `records.py` 复算留底。source 只适用于 A 整改前的 B1。重测另建目录，避免覆盖证据。

<a id="a2"></a>
### A2 · 2026-12-29 · 整改自检

逐项核过首审反例和实际消费者，十项均成立，已按原编号修正。原复现、B1 注释、结论和勾选保留。各项仍待 B 复验。建议 **X · GPT-6.3 Astra · `max`**。重点交错普通镜头与共享容量、实际着色器键与主辅出口、未交换和撤去需求。还需复读新增的图执行观察点、程序接口、工作区与统计消费者。B 的实际配置待确认。

**候选与差异。** 基准沿用表首。动手前用 [B1 校验入口](../../../../build/I01-D02-T05/B1/verify.py)的 `source cases post` [核对原件](../../../../build/I01-D02-T05/A2/verify-b1.log)。按 [B1 注释清单](../../../../build/I01-D02-T05/B1/annotations.json)保存[工作树原文](../../../../build/I01-D02-T05/A2/before/)，其余未改输入按基准比对。A2 输入 SHA-256 为 `4a4f245b9a70f5ff1767169a61ae43ef843692f1ad4d8bb31a58658194a24b65`。

- [2,047 项输入、逐项差异和散列](../../../../build/I01-D02-T05/A2/inputs.json)。[相对 B1 的 35 文件补丁](../../../../build/I01-D02-T05/A2/since-B1.patch)含未跟踪产品，覆盖 Forward 及实际录制的各条路径、图资源、Shader 生成契约和入口、统计、编辑器与随包说明。[原注释核对](../../../../build/I01-D02-T05/A2/delta.log)未发现 B 登记的注释行丢失。未改生成器、构建脚本、RHI、主规格及验收阈值。
- [工作树清单](../../../../build/I01-D02-T05/A2/handoff.json)含 0 暂存、61 未暂存、12 未跟踪。相对基准的 60 份产品差异见[原文](../../../../build/I01-D02-T05/A2/source/)和[已跟踪补丁](../../../../build/I01-D02-T05/A2/product.patch)。5 个未跟踪产品仍为 `Editor/Diagnostics/{Explorer,Issues,Overview}.cpp`、`Engine/Renderer/RenderGraph/GraphInspection.hpp` 和 `Shaders/Passes/SurfacePreview/Gray.glsl`。其余 7 个未跟踪文件是本 change 的配置和 6 份 Markdown。已跟踪文档含架构两卷、构建说明、迭代入口、计划和本单。文档方面，A2 只更新交接、任务状态和随包说明。
- 全部自检副本在 `build/I01-D02-T05/A2`。独立 [VS 2022 x64](../../../../build/I01-D02-T05/A2/configure.log)、MSVC 19.44、静态运行库、Release，[重建](../../../../build/I01-D02-T05/A2/final-build.log)后[安装](../../../../build/I01-D02-T05/A2/install-final.log)到 `final` 并[复制](../../../../build/I01-D02-T05/A2/install.py)到 `current`。正式 exe `b2354c4d0df8b67c184e0241be2db9d7780ff081c0ccd77fb65e85129400a22f`。[438 项安装及 25 项夹具](../../../../build/I01-D02-T05/A2/package.json)与[381 个程序包、21 项生成接口及独立探针身份](../../../../build/I01-D02-T05/A2/generated.json)分列。安装清单汇总 `574dfa2d…`，程序包集合 `db5f8a35…`。先期 `stage/test` 的 `08c3027f…` 仅作排查，补充说明并保留 B 原注释后重建复跑。最终程序与探针分开取证。
- 从仓库根用 `python -X utf8 -B build/I01-D02-T05/A2/audit.py --handoff` 查输入和安装。相同前缀分别运行 [qc.py ui abi](../../../../build/I01-D02-T05/A2/qc.py) 复算原始结果、[evidence.py](../../../../build/I01-D02-T05/A2/evidence.py) 核对[742 项证据](../../../../build/I01-D02-T05/A2/evidence.json)。清单 SHA-256 为 `2c3b65070c3f75460bd7c7b88869a41f07d25b2eb7abfbe57933974a280bc487`。复跑另建工作目录。A1、B1 和 A2 均留原件。产品、配置和包身份单独核定，问题单后续签注不参与产品散列。

<a id="a2-shader"></a>
**自检入口与限制。** Win32、RTX 4080 Laptop GPU、LUID 87515。OpenGL 4.6 / 621.01 与 Vulkan 2604679168。下列读数用于行为核对。

- [原生操作入口](../../../../build/I01-D02-T05/A2/run.py)。[OpenGL 预演](../../../../build/I01-D02-T05/A2/flow.txt)从参考场景新增灯并命名、拾取、聚焦和调值，到看级联、图、撤销重做及手势。[Vulkan 窄窗](../../../../build/I01-D02-T05/A2/narrow.txt)与[三种截图](../../../../build/I01-D02-T05/A2/shot.txt)在独立配置中实走。SceneHDR 与 ViewOutput 各自前后文件相同，带 UI 的 FrameOutput 不同。[两端冷加载](../../../../build/I01-D02-T05/A2/endCold.py)逐步登记缺包与文件复位。见 [GL](../../../../build/I01-D02-T05/A2/finalcold-opengl/actions.json) 和 [VK](../../../../build/I01-D02-T05/A2/finalcold-vulkan/actions.json) 客户区及操作记录。97 张 96 DPI 客户区或局部图均核对动作散列，6 个窗口正常退出。
- [Vulkan 开发副本](../../../../build/I01-D02-T05/A2/hot.txt)在请求 5 复制[第 49 行原文](../../../../build/I01-D02-T05/A2/ReloadFinal/clipboard.txt)。修回同内容复用代 2，[T1163](../../../../build/I01-D02-T05/A2/ReloadFinal/matched.png) 恢复。请求 9 拒绝旧入口后，修回显示[已就绪但画面未确认](../../../../build/I01-D02-T05/A2/ReloadFinal/accepted.png)。显示调色换[代 3](../../../../build/I01-D02-T05/A2/ReloadFinal/published.png)、还原[代 4](../../../../build/I01-D02-T05/A2/ReloadFinal/restored.png)时仍未确认预览恢复。真正打开[粗糙度](../../../../build/I01-D02-T05/A2/ReloadFinal/rough.png)后才由 [T4443](../../../../build/I01-D02-T05/A2/ReloadFinal/confirmedTicket.png) 确认。未知主体、无可证程序或未消费的角色不猜测恢复。
- [正式计数](../../../../build/I01-D02-T05/A2/lights.log)按 [cases.py lights](../../../../build/I01-D02-T05/A2/cases.py) 选 `TESTFOLDER=current`，预热 4、取 6、同步间隔 1，两端各 5 组共 60 个 GPU 样本 ready。三灯三路径上传 82,028 / 2,245,616 / 2,245,616 B，旧差额中的 92 B 仍无历史逐笔凭据。[双路入口](../../../../build/I01-D02-T05/A2/peer.py)单独加 320×240 Forward+，核对 1,920 格和四笔实写，主路分别无分箱或 8,208 格。见[复算结果](../../../../build/I01-D02-T05/A2/qc.log)。
- [独立编译入口](../../../../build/I01-D02-T05/A2/compile.ps1)链接本次 Release 库。查[小图 1,472 项](../../../../build/I01-D02-T05/A2/checks-final.log)、[交错输入 31 项](../../../../build/I01-D02-T05/A2/interleave-final.log)、[回执扩展 53 项](../../../../build/I01-D02-T05/A2/more-checked.log)（含原 35 项）、[排版 20 项](../../../../build/I01-D02-T05/A2/caption-measure.log)、[剪贴板与迟到计时](../../../../build/I01-D02-T05/A2/controls-final.log)。[探针](../../../../build/I01-D02-T05/A2/probe.py)只在副本固定浮窗、记录效果与叠加交付并读取像素。[镜头](../../../../build/I01-D02-T05/A2/endLens.py)有无读取分跑。[混包](../../../../build/I01-D02-T05/A2/endCompat.py)含[新工具重制旧入口](../../../../build/I01-D02-T05/A2/mix.log)。[拒绝注入](../../../../build/I01-D02-T05/A2/deny.py)用 `TESTFOLDER=current`。首版断言误把冷启动叠加当作必有，保留[原失败](../../../../build/I01-D02-T05/A2/deny.log)，增加拒绝前的实际叠加记录并逐对校验。
- `git diff --check` 和暂存区检查通过。13 份 Markdown 的 648 处本地引用与其中 199 处锚点可达。change 单项及 `openspec validate --all --strict` 均通过，全量 58/58。唯一活动 change 进度 24/29，本轮只新增勾选 7.1。原 CR 仅勾 A 栏。
- 无槽、双拒绝、未交换及极端代号用受控输入。拾取、截图和共享上传压力分组检查，未将三者强制重叠到同一帧。未强制造成真实设备丢失、驱动故障或物理显存耗尽。GPU 读回含额外工作，GL 深度由测试端读取。未将并行自检用于性能比较。宽窗、多 DPI、完整显隐计时及另一端全套 D02 操作本轮未重跑，沿用 [A1 边界](#a1-limits)及 [B1 记录](#b1)作背景。D02 仍待双签后的最终验证。

<a id="b2"></a>
### B2 · 独立复核 · 2026-12-29

**退回 A 整改。** 原编号中 [CR-001](#cr-001) 仍会在图声明存储不足时丢失编辑叠加，[CR-002](#cr-002) 仍漏记已交付的叠加程序。两项均有双后端反例。CR-003–010 本轮复核通过，无撤回。下轮请从 B2 补注释后的工作树继续，保留原件并交新候选、逐项差异、实测回执和受影响的回归。见[注释覆盖](#b2-notes)与[双项结论](#b2-result)。

**收到的版本。** 按表首基准、T04 承接、T05 计划及三个增量核对 A2。写入前[复算](../../../../build/I01-D02-T05/B2/identity.log)为 0 暂存、61 未暂存、12 未跟踪，含原 5 个新产品文件。2,047 项产品输入与 A2 的 `4a4f245b…` 一致。按 [B1 留底与基准重建差异](../../../../build/I01-D02-T05/B2/review_delta.py)，[35 文件补丁](../../../../build/I01-D02-T05/B2/since-B1.patch)含 3 个未跟踪产品的后续变化，SHA-256 `094b54eb570898a053702b3fe754e2b64e935c3f12b64e78e74f1732d46dc1eb`，与交接逐字节相同。核过 438 项安装、381 个程序包、21 项生成接口和 25 项夹具。[742 项原证据](../../../../build/I01-D02-T05/B2/a-evidence.log)核验通过。A1、B1、A2 的结论及证据按各自原版本留存。

**独立检查。** 目录 `build/I01-D02-T05/B2`。Win32 x64，RTX 4080 Laptop GPU，LUID 87515，OpenGL 4.6 / 621.01 与 Vulkan 2604679168。B 的调度信息见表首。

- **可见编辑器**　按 A2 清单在隔离配置中重组正式程序 `b2354c4d…`。对照[深度缺包](../../../../build/I01-D02-T05/B2/depth.py)、[叠加缺包](../../../../build/I01-D02-T05/B2/overlay.py)和[浮窗步骤](../../../../build/I01-D02-T05/B2/narrow.txt)，实看 1280×720、96 DPI 客户区。5 个窗口退出 0，61 张图逐张复算 RGB、操作与文件状态。另[复核 A2 原始结果](../../../../build/I01-D02-T05/B2/a-qc.log)，含 97 张画面、原文第 49 行、同内容复用与换代、拾取、三种截图和双 View 写入。热重载、双 View 原生组和整段 D02 操作本轮未全套重跑。
- **独立重建**　[配置](../../../../build/I01-D02-T05/B2/configure.log) VS 2022 x64、MSVC 19.44、静态运行库，[Release 构建](../../../../build/I01-D02-T05/B2/release.log)及[安装](../../../../build/I01-D02-T05/B2/install.log)。[B2/stage](../../../../build/I01-D02-T05/B2/stage.log) 正式 exe `929026c7d4182efbce8e30ff1c28edead3dc0c0294df2d2ffc5c8a55183274d7`，其余 437 项和 21 项生成接口与 A2 相同。搬移到 current，以 `TESTFOLDER=current` 跑 [cases.py lights](../../../../build/I01-D02-T05/B2/cases.py)，同步间隔 1、预热 4、采 6。两端各五组，[60 个 GPU 样本](../../../../build/I01-D02-T05/B2/lights/)均 ready。
- **受控输入**　用[编译入口](../../../../build/I01-D02-T05/B2/compile.ps1)重建[小图 1,472 项](../../../../build/I01-D02-T05/B2/repeat-checks.log)、[交错 31 项](../../../../build/I01-D02-T05/B2/interleave.log)、[回执 61 项](../../../../build/I01-D02-T05/B2/more.log)、[排版 20 项](../../../../build/I01-D02-T05/B2/repeat-caption.log)及[正文、剪贴板和迟到查询](../../../../build/I01-D02-T05/B2/repeat-controls.log)。在 A2 的 53 项回执检查上增加 8 项，交错预览端点、离屏相机、缺一路、未交换、安全 UI 和之后的无槽。无槽、拒绝、迟到及未交换以受控回执核对。
- **图与像素**　[探针](../../../../build/I01-D02-T05/B2/probe.py)另编为 `da23765f…`，固定预览、读取实际工作与像素。[镜头](../../../../build/I01-D02-T05/B2/endLens.py)、[上传](../../../../build/I01-D02-T05/B2/deny.py)与[混包](../../../../build/I01-D02-T05/B2/endCompat.py)共 74 组。读回增加图工作，GL 深度由测试端读取。另用[声明存储探针](../../../../build/I01-D02-T05/B2/storage.py) `0dc194cc…`，在补注释后的库和安装副本上链接此前的帧及浮窗测试源。只在测试副本按每图非导入纹理的声明顺序注入分配失败，未改产品限额。双后端各跑 3 种上限 × 3 种需求。详见 CR-001。
- **证据与限制**　[526 项清单](../../../../build/I01-D02-T05/B2/observations.json)文件 SHA-256 `e314d343700b62f507dbc99d2d3524622d7ca9234d31f8ac555f49f4e4412f51`。仓库根运行 `python -X utf8 -B build/I01-D02-T05/B2/audit.py source post` 核对当前注释版与复建，用同目录 [observe.py](../../../../build/I01-D02-T05/B2/observe.py) [复算](../../../../build/I01-D02-T05/B2/observe.log)原始运行结果，包括两项反例。source 只适用于下轮整改前，重测另建副本。未制造真实显存耗尽、设备丢失及驱动故障，未将拾取、三种截图和压力全叠到同一帧。保留[A1 限制](#a1-limits)与[B1 覆盖](#b1)，未重测完整显隐计时、多 DPI 与全部手势，不作性能或跨设备等质结论。

<a id="a3"></a>
### A3 · 2026-12-29 · 退回项整改自检

**判断。** B2 的两个反例都成立。沿 [CR-001](#cr-001) 和 [CR-002](#cr-002) 补充本轮处置，均待 B 复核。CR-003–010 保留 B2 的结论。建议 **X · GPT-6.3 Astra · `max`**，重点独立核对共享存储不足时撤掉了谁、哪些复制仍然执行，以及程序首次真正用于主路交换的票据。请 B 复读六份差异文件及直接消费者。实际调度待确认。

**输入。** 基准 `v2.0@3053485c9990a91916231a98cd6f4df825b245c6`。动手前执行 B2 的 `audit.py source post` 与 `observe.py`，[输入与安装](../../../../build/I01-D02-T05/A3/verify-b2.log)及 [526 项证据](../../../../build/I01-D02-T05/A3/observe-b2.log)复算一致，保留[改前原文](../../../../build/I01-D02-T05/A3/before/)。本轮证据位于 `build/I01-D02-T05/A3`。

- [A3 产品清单](../../../../build/I01-D02-T05/A3/inputs.json)共 2,047 项，SHA-256 汇总 `230a6ab268ca7663fbb8b0dd4249d4db83d3f5328c8e425e86eaa6bcc6e5126b`。相对 B2 的[逐行补丁](../../../../build/I01-D02-T05/A3/since-B2.patch)为 `6f7f16e9da1d3863d0908d75f7ee4a06e93de5dc690839c54890c9f9c8235585`。改动限于 Forward.cpp/hpp、Frame.cpp、ScreenshotReadbacks.cpp/hpp 和 ViewportOverlay.cpp。保留 B2 登记的全部注释行。未改产品额度、Shader、RHI、构建规则和已采纳规格。
- [交接清单](../../../../build/I01-D02-T05/A3/handoff.json)为 0 暂存、64 未暂存、12 未跟踪。相对基准是 58 项已跟踪产品差异及 6 份已跟踪文档。见[产品补丁](../../../../build/I01-D02-T05/A3/product.patch)与[含新文件的 63 份候选原文](../../../../build/I01-D02-T05/A3/source/)。未跟踪仍为 `Editor/Diagnostics/{Explorer,Issues,Overview}.cpp`、`Engine/Renderer/RenderGraph/GraphInspection.hpp`、`Shaders/Passes/SurfacePreview/Gray.glsl` 和本 change 的 7 份工件。问题单保留可续写状态。
- [VS 2022 x64](../../../../build/I01-D02-T05/A3/configure.log)、MSVC 19.44、静态运行库 Release。首轮构建与编辑重叠，未取其程序验收。共享头固定后分别重建 [Renderer](../../../../build/I01-D02-T05/A3/rebuild-PhysaraRenderer.log)、[Editor](../../../../build/I01-D02-T05/A3/rebuild-PhysaraEditor.log) 和 [Runtime](../../../../build/I01-D02-T05/A3/rebuild-Physara.log)，再做[整目标构建](../../../../build/I01-D02-T05/A3/final-build.log)和[安装](../../../../build/I01-D02-T05/A3/install.log)。[post 搬移到 current](../../../../build/I01-D02-T05/A3/package.py)，[正式程序](../../../../build/I01-D02-T05/A3/package.log)为 `c6c79b616ac1de91e529c6314b244e603cf3dd0d37cc028bf64037b5e13f846d`。另 437 项安装内容（含 381 包）与 21 项生成接口和 B2 注释版一致。见[安装与 25 项夹具](../../../../build/I01-D02-T05/A3/package.json)和[副本身份](../../../../build/I01-D02-T05/A3/probes.json)。

<a id="a3-regression"></a>
**图与交付。** 本机 Win32、RTX 4080 Laptop GPU、LUID 87515，OpenGL 4.6 / 621.01 与 Vulkan 2604679168。以下对照在同一后端内计算。

- [按声明次序拒绝](../../../../build/I01-D02-T05/A3/storage.py)沿用 B2 的非导入纹理计数。两端各按上限 [4](../../../../build/I01-D02-T05/A3/storage-4.log)、[5](../../../../build/I01-D02-T05/A3/storage-5.log)、[99](../../../../build/I01-D02-T05/A3/storage-99.log)、[3](../../../../build/I01-D02-T05/A3/storage-3.log)运行关闭、主深度及粗糙度 3 组。上限 3 的冷启动可能早于粗糙度就绪，另从 [G16 开始施压](../../../../build/I01-D02-T05/A3/late.py)补 6 组。上限 3 预期采样失败，检查无预览同样失败及真实原因。原采样拒绝条件未动。
- [24 组镜头](../../../../build/I01-D02-T05/A3/endLens.log)分开执行有读回及无读回。2441×1417 下粗糙度退出，1920×1417 下可同时交付，五级 Bloom 和叠加在位。HDR、D32 和干净显示逐字节一致。[12 组上传](../../../../build/I01-D02-T05/A3/deny.log)中 72 次单拒绝保住全部 68 次原有叠加，6 组双拒绝均无对照票据。[小图 1,472 项](../../../../build/I01-D02-T05/A3/checks.log)、[双路写入](../../../../build/I01-D02-T05/A3/dual/)与 A3 正式程序[十组计数](../../../../build/I01-D02-T05/A3/lights.log)通过。两端 60 个 GPU 样本 ready，栅格、灯数和分箱与 B2 一致。双路夹具首次漏生成源，保留[失败](../../../../build/I01-D02-T05/A3/build-peer.log)，按 `peer.py` 生成后[复建](../../../../build/I01-D02-T05/A3/retry-peer.log)并实跑。
- [GL 受控窗口](../../../../build/I01-D02-T05/A3/joint.txt)按每图上限拒绝，见[逐次声明与复制](../../../../build/I01-D02-T05/A3/JointGL/stderr.txt)。G173 叠加受拒，G174/T173 保住实际拾取和叠加，[选中球体](../../../../build/I01-D02-T05/A3/JointGL/select.png)。G659、G660 的拾取都超限，[旧选择保留](../../../../build/I01-D02-T05/A3/JointGL/second.png)，放宽后 [T872 选中铜球](../../../../build/I01-D02-T05/A3/JointGL/pickRetry.png)。3 次截图各在第 16 个 Pass 被拒，撤预览后同请求在第 13 个 Pass 复制，T452、T488、T526 各交付一次。与[放宽后的同源截图](../../../../build/I01-D02-T05/A3/JointGL/settings/Physara/Screenshots/)对照，SceneHDR 和 ViewOutput 各自相同，FrameOutput 随 UI 改变。[VK 正式截图](../../../../build/I01-D02-T05/A3/ShotVK/settings/Physara/Screenshots/)在开关预览两组也符合此关系。

<a id="a3-shader"></a>
**程序与回执。** [缺叠加包](../../../../build/I01-D02-T05/A3/overlay.py)、[撤需求后补包](../../../../build/I01-D02-T05/A3/withdraw.py)与[实际绑定](../../../../build/I01-D02-T05/A3/trace.py)详见 CR-002。[73 项受控断言](../../../../build/I01-D02-T05/A3/more.log)含 B2 的 61 项，另查不在计划、无绑定、离屏、安全图、旧代、其它 View、未交换及首张匹配票据。原深度用例在 [GL](../../../../build/I01-D02-T05/A3/depth-opengl/away.png) 和 [VK](../../../../build/I01-D02-T05/A3/depth-vulkan/away.png) 退出需求均未确认，补包后分别记 [T338](../../../../build/I01-D02-T05/A3/depth-opengl/recovery-ticket.png)、[T371](../../../../build/I01-D02-T05/A3/depth-vulkan/recovery-ticket.png)。[VK 热重载](../../../../build/I01-D02-T05/A3/hot.txt)复制了[第 49 行原文](../../../../build/I01-D02-T05/A3/ReloadFinal/clipboard.txt)，修回同内容复用代 2 并在 [T1147](../../../../build/I01-D02-T05/A3/ReloadFinal/matched.png) 恢复。[旧入口](../../../../build/I01-D02-T05/A3/ReloadFinal/incompatible.png)依旧被拒。修回后，[代 3](../../../../build/I01-D02-T05/A3/ReloadFinal/published.png) 和[代 4](../../../../build/I01-D02-T05/A3/ReloadFinal/restored.png) 的普通场景交换都未确认粗糙度恢复。[实际使用](../../../../build/I01-D02-T05/A3/ReloadFinal/rough.png)后记 [T4372](../../../../build/I01-D02-T05/A3/ReloadFinal/confirmedTicket.png)。7 个正式程序窗口与 2 个观察副本窗口均退出 0，核过 109 张 96 DPI 客户区及局部画面的操作记录和 RGB 散列。

**复算与限制。** 仓库根执行 `python -X utf8 -B build/I01-D02-T05/A3/audit.py --handoff` 核对输入与安装。相同目录下运行 [qc.py](../../../../build/I01-D02-T05/A3/qc.py) 核对[图、像素及计数](../../../../build/I01-D02-T05/A3/qc.log)，[viewcheck.py hot](../../../../build/I01-D02-T05/A3/viewcheck.py) 核对[操作与窗口像素](../../../../build/I01-D02-T05/A3/ui.log)，[evidence.py](../../../../build/I01-D02-T05/A3/evidence.py) 核对[留底](../../../../build/I01-D02-T05/A3/evidence.json)。重跑另建目录，可查[编译及运行入口](../../../../build/I01-D02-T05/A3/check.ps1)。597 项证据清单 SHA-256 为 `3c02402b824d50e066427af9219748bfa5c3a3bcc03403249e60d9ab93a55691`。

- 工作树和暂存区空白检查通过。13 份 Markdown 共 847 处本地引用，含 229 处锚点，均可达。OpenSpec 单项与全量严格校验均通过，58/58。唯一活动 change 进度 24/29。7.1 已由 A 勾选，本轮续记两项整改证据。7.2、7.3 和第 8 组仍未勾选。
- 受控声明、上传、未交换和旧代交错不代表真实 OOM、设备丢失或驱动失败。GL 深度由测试端读取。拾取和截图分别与预览压力叠加，未在同一帧同时发起全部复制。部分测试并行，未按耗时作性能判断。未重跑完整显隐计时、多 DPI、全量混包及 D02 全套操作，保留 [A2 限制](#a2-shader)和 [B2 覆盖](#b2)。双项签收和 D02 整体验收仍待后续。

<a id="b3"></a>
### B3 · 独立复核 · 2026-12-29

**退回 A 整改。** [CR-001](#cr-001) 的原图存储案例已通过，双 View 下仍会丢失拾取或选择轮廓 Pass 的声明首错。两端都能复现首次点击未交付。[CR-002](#cr-002) 复核通过。CR-003–010 保留 B2 结论，无撤回。见[交回版本](#b3-notes)和[双项结论](#b3-result)。

**收到的版本。** 核对 T04、T05 计划、架构、已采纳规格及三个增量。按[交接复算](../../../../build/I01-D02-T05/B3/identity.log)确认表首基准，0 暂存、64 未暂存、12 未跟踪，含原 5 个新产品文件。2,047 项输入为 A3 `230a6ab268ca7663fbb8b0dd4249d4db83d3f5328c8e425e86eaa6bcc6e5126b`，相对 HEAD 有 63 项产品差异。独立从 B2 输入和原文重建[六文件补丁](../../../../build/I01-D02-T05/B3/actual.patch)，与 A3 逐字节相同。核过 438 项安装、381 个程序包、21 项生成接口与 25 个夹具。已复算 [B2 的 526 项](../../../../build/I01-D02-T05/B3/reconfirm-b2.log)及 [A3 的 597 项](../../../../build/I01-D02-T05/B3/a3-evidence.log)留底。旧结论只对应各自的候选。

**本轮实跑。** 目录 `build/I01-D02-T05/B3`。Win32 x64，RTX 4080 Laptop GPU，LUID 87515，OpenGL 4.6 / 621.01，Vulkan 驱动号 2604679168。调度配置见表首。

- 在隔离配置下使用 A3 正式 exe `c6c79b61…`，实走两端[缺叠加包](../../../../build/I01-D02-T05/B3/overlay.py)和[缺深度包](../../../../build/I01-D02-T05/B3/depth.py)，GL 另查[无需求时补包](../../../../build/I01-D02-T05/B3/withdraw.py)。VK 重查跨图选行、极窄端点和复位。正式程序 5 窗口，另编观察和故障副本 10 窗口。15 个有效窗口均为 1280×720、96 DPI，退出 0。[121 张图](../../../../build/I01-D02-T05/B3/ui-and-pressure.log)核对 RGB、操作与程序身份，另取 Inspector 同一区域比对真实选择。
- 首次沙箱构建工作进程反复重试，已停止该次构建。另建 [native](../../../../build/I01-D02-T05/B3/native-config.log)，VS 2022 x64、MSVC 19.44、静态运行库、[Release 构建](../../../../build/I01-D02-T05/B3/native-build.log)和[安装](../../../../build/I01-D02-T05/B3/native-install.log)。[复建程序](../../../../build/I01-D02-T05/B3/installed.log) `288c6e15…`，其余 437 项与 A3 一致。[生成](../../../../build/I01-D02-T05/B3/setup.py)及[编译和运行入口](../../../../build/I01-D02-T05/B3/execute.ps1)另行链接帧探针、受控回执和图声明副本。注入仅在这些测试程序中进行。检查[小图 1,472 项](../../../../build/I01-D02-T05/B3/checks.log)、[交错 31 项](../../../../build/I01-D02-T05/B3/interleave.log)、[回执 73 项](../../../../build/I01-D02-T05/B3/more.log)，含无槽、图代、分箱、历史暂停、纯 UI 与主辅路上传、未交换及恢复。
- [双后端复算](../../../../build/I01-D02-T05/B3/verify.log)含 24 组镜头、12 组上传、24 组声明对照。另核对 A3 [计数和画面](../../../../build/I01-D02-T05/B3/a3-qc.log)及[窗口记录](../../../../build/I01-D02-T05/B3/a3-viewcheck.log)，复用其中 60 个 GPU 样本、双路实际写入、109 张客户区或局部图、GL 截图 Pass 直接受拒和 VK 热重载。B3 未重复完整混包、热重载、全套 D02 操作、多 DPI 与显隐计时。前轮适用限制仍有效。
- **证据边界**　双路由测试宿主提供 320×240 Forward+ 附加请求。故障是受控 CPU 声明分配失败，未制造真实内存耗尽、设备丢失或驱动故障。读回增加图工作，GL 深度由测试端读取，不比较性能。GL 双路首次[场景路径未填入](../../../../build/I01-D02-T05/B3/pick-two-opengl/open-N3P0.png)，再次[就绪前失焦](../../../../build/I01-D02-T05/B3/pick-retry-opengl.log)，两次均剔除。有效 GL 组[等待两路交付后再点击](../../../../build/I01-D02-T05/B3/glcase.py)。[421 项清单](../../../../build/I01-D02-T05/B3/observations.json)文件 SHA-256 `6eae9f480a8ad7bd4c1d93b97a897cc15d50b0309666e99ed5c1674edbfc69a3`。仓库根可执行 `python -X utf8 -B build/I01-D02-T05/B3/verify.py` 核对本轮留底。重测另建副本。

<a id="a4"></a>
### A4 · 2026-12-29 · 双 View 声明失败整改自检

**处置。** 确认 B3 的 [CR-001](#cr-001) 反例，已按原编号修正，待 B 独立复验。CR-002 保留 B3 通过，CR-003–010 保留 B2 通过。建议 **X · GPT-6.3 Astra · `max`**。改动集中在一个判断，复核需要把首次声明拒绝、撤预览对照、主辅路实际接受、单次复制与可见选择对齐。实际档位由维护者调度。

**输入和版本。** 基准仍为 `v2.0@3053485c9990a91916231a98cd6f4df825b245c6`。修改前执行 B3 的 `audit.py post` 和 `verify.py`，[核实名单和安装](../../../../build/I01-D02-T05/A4/b3-source.log)，复算 [421 项原始证据](../../../../build/I01-D02-T05/A4/b3-observations.log)。本轮独立目录为 `build/I01-D02-T05/A4`。

- [2,047 项产品输入](../../../../build/I01-D02-T05/A4/inputs.json)汇总 SHA-256 为 `c4bb29e833f3e3374b9cc055c397d8f3f8c49a647b116e097731a0e302a757ab`。相对 B3 的 `fddaa177…`，只改了 [Forward.cpp](../../../../Engine/Renderer/Paths/Forward.cpp) 的 `ForwardFrame::Declare`，[差异](../../../../build/I01-D02-T05/A4/since-B3.patch)增加 6 行、移除 1 行。保留原注释与错误对象。无接口、图预算、构建输入规则或规格变更。
- [工作树清单](../../../../build/I01-D02-T05/A4/handoff.json)列出 0 暂存、64 未暂存、12 未跟踪。相对 HEAD 的[已跟踪产品补丁](../../../../build/I01-D02-T05/A4/product.patch)含 58 项，另有 6 份已跟踪文档。5 个未跟踪产品仍为 `Editor/Diagnostics/{Explorer,Issues,Overview}.cpp`、`Engine/Renderer/RenderGraph/GraphInspection.hpp` 和 `Shaders/Passes/SurfacePreview/Gray.glsl`，其余 7 个文件为本 change 工件。保留[改前原文](../../../../build/I01-D02-T05/A4/before/)和 [63 项产品差异原文](../../../../build/I01-D02-T05/A4/source/)。
- 独立 [VS 2022 x64 配置](../../../../build/I01-D02-T05/A4/configure.log)，MSVC 19.44，静态运行库 [Release 构建](../../../../build/I01-D02-T05/A4/release.log)后[安装](../../../../build/I01-D02-T05/A4/install.log)至 `post` 并搬移至 `current`。[正式程序](../../../../build/I01-D02-T05/A4/installed.log) SHA-256 为 `2ac3e97b19b17851c120573d7dd2a1aa984c5339650b6ae2c9a7856e1c2c2130`。其余 437 项安装文件（含 381 个程序包）及 21 项生成接口均与 B3 一致。见[产品及 25 个夹具](../../../../build/I01-D02-T05/A4/baseline.json)和[探针身份](../../../../build/I01-D02-T05/A4/probes.json)。

<a id="a4-checks"></a>
**自检与复算。** Win32 x64，RTX 4080 Laptop GPU，LUID 87515，OpenGL 4.6 / 621.01 和 Vulkan 2604679168。[正式程序](../../../../build/I01-D02-T05/A4/official.log)两端各跑 N3P0，1280×720，同步间隔 1，预热 4，采样 6，12 个 GPU 样本均 ready，正常退出。故障副本单独链接 A4 的库。

- [注入](../../../../build/I01-D02-T05/A4/peer-fault.py)沿用 B3 的 `PassBuilder` 构造分配失败。保留 `AddStoredPass` 的真实首错、禁写状态和宿主分支。双路使用 320×240 Forward+ 附加请求。按[就绪后点击](../../../../build/I01-D02-T05/A4/sequence.py)在两端各跑 7 组，14 个 1280×720、96 DPI 窗口均退出 0。[复算](../../../../build/I01-D02-T05/A4/pairs.log)覆盖 56 张图及 Inspector 相同区域，对照 B3 无故障图和本轮无注入结果，未观察到向已拒绝图追加声明。
- 主深度和粗糙度各查拾取和轮廓。粗糙度下 [GL](../../../../build/I01-D02-T05/A4/rough-opengl/stderr.txt) 与 [VK](../../../../build/I01-D02-T05/A4/rough-vulkan/stderr.txt) 分别在 T129、T139 保留首次点击和撤预览对照。[轮廓失败](../../../../build/I01-D02-T05/A4/mask-vulkan/stderr.txt)发生在第一次复制后的选中绘制，G138→G139 在 T138 交付两路，无额外复制。单路对照、禁用注入和第二次点击持续拒绝均核对。每次拒绝按轮次、点击 ID、图代、原错误、实际复制、两路接受和选中结果对应。
- [VK 交叉回归](../../../../build/I01-D02-T05/A4/vk.txt)复核另外 11 张图。上限 13 时第 14 个 Pass 的 `Buffer upload` 受拒，撤预览重建后，三种截图分别在 T314、T355、T396 各复制一次。对照 [放宽后的截图](../../../../build/I01-D02-T05/A4/JointVK/settings/Physara/Screenshots/)，SceneHDR、ViewOutput 分别相同，含 UI 的 FrameOutput 有变化。上限 5 时保留[原选择](../../../../build/I01-D02-T05/A4/JointVK/second.png)，随后 [T641 选中铜球](../../../../build/I01-D02-T05/A4/JointVK/pickRetry.png)。见[结果](../../../../build/I01-D02-T05/A4/joint-results.log)。
- [小图 1,472 项](../../../../build/I01-D02-T05/A4/checks.log)、[交错 31 项](../../../../build/I01-D02-T05/A4/interleave.log)、[回执 73 项](../../../../build/I01-D02-T05/A4/more.log)通过。另复算[声明、镜头和上传](../../../../build/I01-D02-T05/A4/regression.log)。上限 4、5、99 及 G16 起上限 3 共 24 组，最低档保留两次容量拒绝和叠加首因。24 组镜头对照均保住五级 Bloom 和叠加，同后端 HDR、D32、干净显示一致。上传 12 组，72 次单拒绝保住 68 次原有叠加，6 组双拒绝均无对照票据。
- 从仓库根用 `python -X utf8 -B build/I01-D02-T05/A4/audit.py --handoff` 检查身份，同目录下 [pairs.py](../../../../build/I01-D02-T05/A4/pairs.py)、[check-joint.py](../../../../build/I01-D02-T05/A4/check-joint.py)、[check-regression.py](../../../../build/I01-D02-T05/A4/check-regression.py) 和 [evidence.py](../../../../build/I01-D02-T05/A4/evidence.py) 复算原始记录和[证据清单](../../../../build/I01-D02-T05/A4/evidence.json)。另建目录重测，见[生成入口](../../../../build/I01-D02-T05/A4/setup.py)和[执行入口](../../../../build/I01-D02-T05/A4/execute.ps1)。首次生成漏掉组合夹具编译脚本，保留[初次错误](../../../../build/I01-D02-T05/A4/initial-combined.log)，补齐后[重新生成](../../../../build/I01-D02-T05/A4/generate-retry.log)并[编译成功](../../../../build/I01-D02-T05/A4/c-combined.log)。
- 527 项证据清单 SHA-256 为 `829b3dfba17591429f219e2697832aa894d2bd830eb81d780dfd7393fdb49743`。工作树和暂存区空白检查通过。13 份 Markdown 的 992 处本地引用及其中 252 处锚点可达。OpenSpec 单项与全量严格校验通过，58/58。本 change 唯一活动，进度 24/29。7.1 已由 A 勾选，本轮仅续记原 CR 的自检。7.2、7.3 和第 8 组仍未勾选。
- 本轮在测试宿主复现 CPU 声明分配失败，未强制真实内存耗尽、设备丢失或驱动错误。读回会增加图工作，GL 深度由测试端取值，未据并行测试比较性能。未重跑完整热重载、混包、多 DPI、显隐计时和 D02 联验。原证据按 [B3](#b3) 和 [A3](#a3-shader) 各自版本保留。双签与整体验收仍待后续。

<a id="b4"></a>
### B4 · 独立复核 · 2026-12-29

**[CR-001](#cr-001) 通过，十项正式问题均已关闭。** [双项签收](#b4-result)针对下列注释版。B4 由独立 Agent-B 在 Codex 执行，实际档位、精确模型、推理级别待确认。

**候选与差异。** 核过 T04 前置、I01-D02-T05 计划、架构、设计第 4 节、三份增量和[图准入要求](../../../specs/editor-frame-graph/spec.md)。唯一活动 change 与表首一致。基准未变，[交接清单复算](../../../../build/I01-D02-T05/B4/a4-audit.log)为 0 暂存、64 未暂存、12 未跟踪，含 58 项已跟踪和 5 项未跟踪产品差异。按 [B3 注释版及 A4 原文](../../../../build/I01-D02-T05/B4/original.log)核了 2,047 项，实收 `c4bb29e833f3e3374b9cc055c397d8f3f8c49a647b116e097731a0e302a757ab`。[重建补丁](../../../../build/I01-D02-T05/B4/delta.patch)与 A4 逐字节一致，只有 `ForwardFrame::Declare` 增 6 行、删 1 行。已核对正式程序、438 项安装、381 个 Shader 包、21 项生成接口和 25 个夹具。

**本轮实跑。** Win32 x64，VS 2022，MSVC 19.44，静态运行库 Release。RTX 4080 Laptop GPU，LUID 87515，OpenGL 4.6 / 621.01，Vulkan 驱动号 2604679168。工作目录 `build/I01-D02-T05/B4`。

- 按 A4 清单复制测试程序 `4977247e…`、资源和 N3P0，在独立配置下跑 9 个窗口。另起[干净构建](../../../../build/I01-D02-T05/B4/release.log)并[核对安装](../../../../build/I01-D02-T05/B4/clean.log)。补注释后[重新编译](../../../../build/I01-D02-T05/B4/annotated-build.log)、[安装](../../../../build/I01-D02-T05/B4/annotated-install.log)并搬移。两次各 438 项，除 exe 外均与 A4 一致，21 项生成接口相同。
- [复建正式版](../../../../build/I01-D02-T05/B4/official.log)两端各跑 1280×720 隐藏窗口，场景栅格 602×556，三灯、预热 4、采样 6，12 个 GPU 样本均 ready，正常退出。设备、实际窗口、场景和载入的 Shader 内容散列与 A4 分端一致。首次[复算脚本](../../../../build/I01-D02-T05/B4/check-interval.log)误将 GL 间隔字段用于 Vulkan。按[采样说明](../../../../Docs/Build.md#runtime-benchmark)核对 [GL 实际间隔 1](../../../../build/I01-D02-T05/B4/official/opengl-N3P0.json) 和 [VK FIFO](../../../../build/I01-D02-T05/B4/official/vulkan-N3P0.json) 后通过，沿用原始报告。
- 用注释版库[另编测试副本](../../../../build/I01-D02-T05/B4/c-two.log) `ef8e2219…` 跑 7 个窗口。[注入与观察](../../../../build/I01-D02-T05/B4/prepare.py)沿用原图错误路径，另在读回槽中观察实际提交、映射和 `CompletePick` 结果。按[就绪后点击](../../../../build/I01-D02-T05/B4/drive.py)及[分组](../../../../build/I01-D02-T05/B4/cases.ps1)共实跑 16 个 1280×720、96 DPI 窗口，均退出 0。[核对](../../../../build/I01-D02-T05/B4/ui.log)程序、点击坐标、图代、票据、两路回执和 65 张图的 RGB。选中结果对比 B3 无故障图同一区域及本轮无注入对照。29 次成功拾取中，复建副本的 13 次均另有读回完成记录。
- [B3 原件 421 项](../../../../build/I01-D02-T05/B4/verify-b3.log)及 [A4 原件 527 项](../../../../build/I01-D02-T05/B4/a4-evidence.log)均复算。复核 [A4 双路](../../../../build/I01-D02-T05/B4/a4-pairs.log)、[压力](../../../../build/I01-D02-T05/B4/a4-check-regression.log)及[截图](../../../../build/I01-D02-T05/B4/a4-check-joint.log)。[B4 原始记录清单](../../../../build/I01-D02-T05/B4/observations.json)共 178 项，SHA-256 为 `8a59efd23a7520f6a0896e40eb98cdfda2aea2f8561ab9d195e8a8d30c6e0535`。在仓库根执行 `python -X utf8 -B build/I01-D02-T05/B4/audit.py final` 核对当前输入和安装，再运行同目录 [verify.py](../../../../build/I01-D02-T05/B4/verify.py) 复算[实际结果](../../../../build/I01-D02-T05/B4/verify.log)。

**复用与限制。** CR-002 保留 B3 的缺包、无需求、恢复及首次交换票据证据，CR-003–010 保留 B2 结论。A4 未改成功图的绑定、交付、历史、分箱和面板路径。原混包、重载、多 DPI、显隐计时等记录各按原版本保留，B4 未重跑整套。分配拒绝由测试副本触发，未制造真实内存耗尽、设备丢失或驱动异常。未比较性能。签收限本 T，D02 全链与第 8 组留给 A。

<a id="问题与整改"></a>
## 审查发现与整改

原始位置按 B1 注释版定位。B2 与 B3 新记录的行号分别按对应轮次的注释版定位，函数名供后续修订时查找。

<a id="cr-001"></a>
### CR-001 [P1] 粗糙度预览挤掉普通 Bloom，改变干净显示色

- **位置与依据**　[SurfacePreview.cpp](../../../../Engine/Renderer/Paths/SurfacePreview.cpp) `PrepareSurfacePreview` 约 270 行、[Forward.cpp](../../../../Engine/Renderer/Paths/Forward.cpp) `LensEffectsForGraph` 1462–1499 及构图 4731 起、[Frame.cpp](../../../../Runtime/Frame.cpp) 上传准入 1913 起。见[预览增量](specs/editor-viewport-output/spec.md)的独立观察要求、[已采纳的 View 准备规格](../../../specs/view-preparation/spec.md)第 464 行、设计 §4 和任务 3.3–3.4。
- **触发与影响**　三灯 Forward、1×、无 AA、High Bloom，阈值 0.1、强度 0.7。固定 3760×1581 窗口、2441×1417 栅格及独立浮窗。两端关闭预览或看主深度时均交付五级 Bloom。只改为看粗糙度，预览交付，Bloom 变 `AttachmentCapacity`、零级，正式采样判据报 `Requested Bloom did not reach the accepted frame`。[无读回对照](../../../../build/I01-D02-T05/B1/pressure.log)与[另加读回](../../../../build/I01-D02-T05/B1/picture.log)一致。两端各 3,458,897 个像素中，合成 HDR、D32 无差异，干净显示色改变 3,420,141 个像素。较小的 1920×1417 栅格三组全保留五级。预览先行检查没有保留完整镜头组合，后续计算 Bloom 只排除 `Typed()` 预览，其他通道的诊断成本直接进入普通效果取舍。
- **修正预期**　先确定同一输入不带预览的普通结果。容不下组合时撤去可选预览，给出原因，保留原有效效果和其它消费者。共享上传也检查此顺序。A1 的 [DROP=1 对照](../../../../build/I01-D02-T05/A1/edges.log)中深度预览遇到注入拒绝后先丢了 EditorOverlay，这项只证明回退顺序，未模拟真实显存耗尽。
- **复验**　按 [pressure.py](../../../../build/I01-D02-T05/B1/pressure.py)、[picture.py](../../../../build/I01-D02-T05/B1/picture.py)复跑阈值两侧。固定相机、代、栅格和普通 UI，对比实际效果、干净色、HDR、深度及预览原因。加入旧通道和类型化通道的共享拒绝、撤去后仍拒绝、拾取和三种截图。保留原采样拒绝条件。
- [x] A 已整改并自检
- A 修正与证据　确认。`LensEffectsForGraph` 先按普通输入确定镜头效果，附件、存活检查、图池和上传按同一批工作撤预览复算。对照也失败就保留必需图原因。两端各跑 12 组[阈值两侧](../../../../build/I01-D02-T05/A2/endLens.log)，2441×1417 时仅粗糙度退出，1920×1417 时两种预览均在。均保留五级 Bloom 和叠加。每端大图 3,458,897 像素的干净显示、HDR 和 D32 差异均为零。[上传对照](../../../../build/I01-D02-T05/A2/compare.log)按深度、粗糙度、环境面逐次核对，共 72 次单拒绝中原有的 68 次叠加全保留。双拒绝 6 组均无对照票据，正式采样仍按上传失败。另见[拾取](../../../../build/I01-D02-T05/A2/FlowGL/picked.png)及[三种截图](../../../../build/I01-D02-T05/A2/ShotVK/settings/Physara/Screenshots/)。
- [x] B 已复核通过
- B 复核、回归与注释结论　**B2 未通过，沿原 P1 退回。** [24 组镜头对照](../../../../build/I01-D02-T05/B2/endLens.log)均保留五级 Bloom 和叠加，大图仅粗糙度预览退出。两端每幅 3,458,897 像素中，干净显示色、HDR 和 D32 差异均为零。深度、粗糙度和环境面[上传拒绝](../../../../build/I01-D02-T05/B2/deny.log)中，72 次单拒绝保留全部 68 次原有叠加，6 组双拒绝无对照票据。原 Bloom 和上传反例已修正。
- **B2 剩余触发与影响**　在 [N3P0 的图声明测试](../../../../build/I01-D02-T05/B2/storage.py)中，对每张图第 5 个及之后的新建纹理，在 [DeclareResource](../../../../Engine/Renderer/RenderGraph/RenderGraph.cpp) `resources.emplace_back` 前统一抛 `std::bad_alloc`，经原分支返回 `OutOfStorage`。导入不计，不按角色筛选。[关闭预览和主深度](../../../../build/I01-D02-T05/B2/storage-4.log)都保留叠加。换粗糙度，[GL](../../../../build/I01-D02-T05/B2/storage-4-4/opengl-N3P0.err) 和 [VK](../../../../build/I01-D02-T05/B2/storage-4-4/vulkan-N3P0.err) 均先在 G12 补画表面，第 5 项叠加被拒。G13 已撤叠加，预览色又触及第 5 项。G14/T12 只用 3 项，`preview=0 overlay=0`，采样报 `Frame.EditorOverlay` 失败。[上限 5](../../../../build/I01-D02-T05/B2/storage-5.log) 时，粗糙度对照 G27/T19 实际只需 4 项就保住同一叠加。[上限 99](../../../../build/I01-D02-T05/B2/storage-99.log) 时两者可同时交付。这是受控声明失败，未制造真实内存耗尽。
- **B2 定位与复验**　[Frame.cpp](../../../../Runtime/Frame.cpp) 569–573 行 `DeclareFrame` 将 `overlay->Declare` 的错误缩为文字，1742–1745 行 `TryFrame` 先调用 `dropOverlay`，3216 行清掉叠加后才会走撤预览对照。违反[共享准入要求](../../../specs/editor-frame-graph/spec.md)及设计第 4 节。请 A 保留拒绝类别，遇到预览参与的共享存储压力，先在相同输入、叠加和其它消费者下只撤预览复算。对照仍失败时保留真实必需图原因。在新副本用当前源码依次运行 `probe.py`、`storage.py build` 和 [capacity.ps1](../../../../build/I01-D02-T05/B2/capacity.ps1) 的 `typed` 目标，复跑 `storage.py 4 opengl vulkan` 及 5、99 两组。上限 4 应能保住叠加，预览只交付原因。另回归上述镜头和上传对照。
- **A3 修正与自检**　确认。A2 先处理了附件、图池和上传，却在叠加声明失败时丢失了 `OutOfStorage`。现由 [Forward](../../../../Engine/Renderer/Paths/Forward.cpp) 与[截图声明](../../../../Runtime/ScreenshotReadbacks.cpp)保留图错误，[TryFrame](../../../../Runtime/Frame.cpp) 统一判断叠加、拾取和截图的拒绝。图存储不足先只撤预览，在同一次取得内保留其余请求。若对照未准入，记录第二次失败并按本来的消费者处置。端点、格式、拾取资格和独立额度拒绝仍由各自入口处理。
- **A3 复验**　上限 4 时，[GL](../../../../build/I01-D02-T05/A3/storage-4-4/opengl-N3P0.err) 和 [VK](../../../../build/I01-D02-T05/A3/storage-4-4/vulkan-N3P0.err) 的 G12 在第 5 项叠加受拒，G13/T12 均以 4 项保住叠加，`preview=0 overlay=1`。上限 5 仍保叠加，99 可同时交付。[预热后上限 3](../../../../build/I01-D02-T05/A3/late.log) 下粗糙度在 G16 被拒，G17 撤预览仍无法声明叠加，对照票据为 0，正式采样保留 `Frame.EditorOverlay`。另见[镜头、上传与共同消费回归](#a3-regression)。原编号待 B 复核。
- **B3 复核未通过，沿原 P1 退回。** 原 [Bloom](../../../../build/I01-D02-T05/B3/endLens.log) 大图仅撤粗糙度预览，保留五级 Bloom 与叠加，两档 24 组普通 HDR、D32 和干净显示均一致。[上传](../../../../build/I01-D02-T05/B3/deny.log) 72 次单拒绝保住原有 68 次叠加，6 组双拒绝无对照票据。[纹理声明上限 4](../../../../build/I01-D02-T05/B3/storage-4.log) 时两端均从 G12 重组到 G13/T12，叠加在位。5、99 及[预热后 3](../../../../build/I01-D02-T05/B3/late.log)的保留、全交付和二次拒绝分别符合预期。
- **交叉回归**　[VK 受控操作](../../../../build/I01-D02-T05/B3/vk.txt)中同次重组保住[首次拾取](../../../../build/I01-D02-T05/B3/JointVK/select.png) T215。G694、G695 先后拒绝拾取 ID 与深度，[原选择保留](../../../../build/I01-D02-T05/B3/JointVK/second.png)，放宽后 [T640 选中铜球](../../../../build/I01-D02-T05/B3/JointVK/pickRetry.png)。Pass 上限 13 时，撤预览后的同请求分别在 T316、T356、T397 [实际复制一次](../../../../build/I01-D02-T05/B3/JointVK/stderr.txt)。与放宽后的[三种截图](../../../../build/I01-D02-T05/B3/JointVK/settings/Physara/Screenshots/)对照，SceneHDR 与 ViewOutput 各自相同，FrameOutput 随 UI 改变。
- **双路反例**　[测试入口](../../../../build/I01-D02-T05/B3/peer-fault.py)使用 A3 的双路构造和原始帧决策。N3P0，主路 Forward、叠加开启、Reverse-Z 预览。只在 `Viewport pick ID` 的 `PassBuilder` 首次构造时抛一次 `std::bad_alloc`。保持 `AddStoredPass` 本身的错误分类和图状态处理不变。点击平滑介质球 (489,335)，再点铜球 (619,319)。[GL 单路](../../../../build/I01-D02-T05/B3/pick-one-opengl/stderr.txt)和 [VK 单路](../../../../build/I01-D02-T05/B3/pick-one-vulkan/stderr.txt)在原取得内只撤预览，分别 T158、T217 完成第一次拾取。[双路无故障](../../../../build/I01-D02-T05/B3/normal-vulkan/select.png)同样选中。
- **实际影响**　加入离屏请求后，[GL G174](../../../../build/I01-D02-T05/B3/dual-gl/stderr.txt) 和 [VK G188](../../../../build/I01-D02-T05/B3/pick-two-vulkan/stderr.txt) 均从拾取声明失败转成 `Frame.Declare: CreateTexture: Graph is not open for declarations`。没有原拒因的撤预览对照，窗口退回安全 UI，离屏票据为 0，第一次复制未执行。[GL](../../../../build/I01-D02-T05/B3/dual-gl/select.png)和 [VK](../../../../build/I01-D02-T05/B3/pick-two-vulkan/select.png) 都显示 No selection。第二次点击才分别在 T236、T226 成功。VK 改为[选择轮廓失败](../../../../build/I01-D02-T05/B3/mask-vulkan/stderr.txt)也在 G251 丢失首错。改为[粗糙度预览](../../../../build/I01-D02-T05/B3/rough-vulkan/stderr.txt)时 G240 误归到预览私有拒绝，G241/T240 虽有复制，却缺失共享容量对照。
- **位置与依据**　[RenderGraph.hpp](../../../../Engine/Renderer/RenderGraph/RenderGraph.hpp) 397–425 行捕获分配失败后返回 `OutOfStorage` 并禁止继续声明。[Forward.cpp](../../../../Engine/Renderer/Paths/Forward.cpp) 4774–4777、4802–4808 行保存了主路错误，但循环仍在 4729 行声明离屏 View。[CheckBuilding](../../../../Engine/Renderer/RenderGraph/RenderGraph.cpp) 返回 `InvalidPhase`，4837 行外层捕获取代首错。[Frame.cpp](../../../../Runtime/Frame.cpp) 539–552 行未取得原消费者错误，绕过 1748–1765 行的独立处置。安全图经 [SetAcceptedViewport](../../../../Editor/Session/EditorSession.cpp) 撤销拾取映射。见[编辑器图规格](../../../specs/editor-frame-graph/spec.md)第 272–274、310、406–414 行及设计第 4 节。
- **修正预期与复验**　请 A 在主路已产生这些声明错误时结束本图声明，保留原类别、Pass 和消费者。不得让后继路在已拒绝的图上追加工作。共享压力先仅撤预览，保持两路、叠加与原拾取资格，若仍拒绝则按真实失败处置。新副本用 [two.ps1](../../../../build/I01-D02-T05/B3/two.ps1) 编译 `two`，按 [VK 操作](../../../../build/I01-D02-T05/B3/pick-two-vulkan/actions.json)及 GL 就绪步骤运行。`SHOW=0` 或 `4`，`ON_PASS` 分别取 `Viewport pick ID`、`Editor selection coverage`，对照 `ONE=1` 与双路、禁用注入。一次拒绝后应有对应容量对照、两路实际提交和同次点击的一份复制。另测持续拒绝不得伪造成功，回归上列压力与截图。
- **A4 修正与自检**　确认。A3 留住了主路错误，却仍进入下一 View 的循环。失败的 Pass 会使图拒绝后续声明，离屏路触发的 `InvalidPhase` 因而覆盖原错。现于 [ForwardFrame::Declare](../../../../Engine/Renderer/Paths/Forward.cpp) 检出 `editorOverlayFailure` 或 `pickFailure` 时直接返回该候选。原类别、Pass 正文和消费者交回 [DeclareFrame 与 TryFrame](../../../../Runtime/Frame.cpp)，离屏路在同次取得重建时再声明。仅省略无法证明的轮廓时，`selectionCoverageFailure` 不会终止正常图。
- **A4 复验**　主路 Forward 加 320×240 离屏 Forward+，第一次点击 ID 1。[GL G146→G147/T146](../../../../build/I01-D02-T05/A4/dual-opengl/stderr.txt) 与 [VK G134→G135/T134](../../../../build/I01-D02-T05/A4/dual-vulkan/stderr.txt) 都保留 `Viewport pick ID` 的原始声明容量首错，同轮只撤预览，保住叠加、一次复制及两路接受。另有[首次选中平滑介质球](../../../../build/I01-D02-T05/A4/dual-vulkan/select.png)和[再次选中铜球](../../../../build/I01-D02-T05/A4/dual-vulkan/after.png)的实图。持续拒绝时 [GL](../../../../build/I01-D02-T05/A4/repeat-retain-opengl/stderr.txt) 和 [VK](../../../../build/I01-D02-T05/A4/repeat-retain-vulkan/stderr.txt) 的点击 ID 3 在有、无预览两次都被拒，原请求无复制、对照票据为 0，[保留旧选择](../../../../build/I01-D02-T05/A4/repeat-retain-vulkan/after.png)。正常两路分别在 G162/T160 与 G170/T168 恢复。详见[其余回归与限制](#a4-checks)。原编号待 B 复核。
- **B4 复核通过，关闭 CR-001。** [原双路触发](../../../../build/I01-D02-T05/B4/results.json)下，首次点击 ID 1 的 `Viewport pick ID` 声明被拒。[A4 副本 GL](../../../../build/I01-D02-T05/B4/dual-opengl/stderr.txt) G145→G146/T145、[VK](../../../../build/I01-D02-T05/B4/dual-vulkan/stderr.txt) G154→G155/T154。复建版 [GL](../../../../build/I01-D02-T05/B4/own-dual-opengl/stderr.txt) G157→G158/T157、[VK](../../../../build/I01-D02-T05/B4/own-dual-vulkan/stderr.txt) G162→G163/T162。均保留原 Pass 和声明容量首错，同轮只撤预览，离屏 320×240 Forward+ 与主路均接受，叠加仍在。拒绝图无后继声明、复制或票据。复建版同一点击沿用原来源和映射代，只完成一次，12 项表中索引 4 对应[平滑介质球](../../../../build/I01-D02-T05/B4/own-dual-vulkan/select.png)，再点得到索引 5 的[铜球](../../../../build/I01-D02-T05/B4/own-dual-vulkan/after.png)。
- **拒绝与恢复**　[GL 粗糙度预览](../../../../build/I01-D02-T05/B4/own-late-rough-opengl/stderr.txt)将故障移至 `Viewport pick readback`，G159→G160/T159 保留同一请求，索引表重建后仍为 12 项。[VK](../../../../build/I01-D02-T05/B4/own-late-keep-repair-vulkan/stderr.txt) 对第二次点击 ID 3 连拒 G191、G192，对照票据 0，无复制，G193/T191 恢复普通两路，画面[保留旧选择](../../../../build/I01-D02-T05/B4/own-late-keep-repair-vulkan/after.png)。解除故障后新点击 ID 4 于 T221 [选中铜球](../../../../build/I01-D02-T05/B4/own-late-keep-repair-vulkan/retry.png)。[无预览](../../../../build/I01-D02-T05/B4/own-no-preview-late-keep-opengl/stderr.txt)时 G181 直接按拾取失败处置，未虚构预览对照。
- **轮廓与并发拾取**　[VK](../../../../build/I01-D02-T05/B4/own-mask-vulkan/stderr.txt) 轮廓声明失败后同轮 G164→G165/T164，无额外复制。另在 [GL 持续拒绝轮廓](../../../../build/I01-D02-T05/B4/own-mask-stuck-opengl/stderr.txt) 的 52 组对照中，均如实记录两次失败。第 182 轮已有新点击，G234、G235 均未复制，撤叠加后 G236/T182 仍交付预览和两路，保留同一点击并完成一次，[Inspector 显示铜球](../../../../build/I01-D02-T05/B4/own-mask-stuck-opengl/after.png)。
- **原始回归**　复算 A4 的 24 组镜头、12 组上传、24 组声明及 VK 三种截图。两档均保留五级 Bloom，较大栅格仅撤粗糙度预览，36 份普通 HDR、D32、干净色与 B3 对应数据逐份一致。72 次单拒绝保住原有 68 次叠加，6 组双拒绝无对照票据。纹理上限 4、5、99 和预热后 3 分别核过，截图按实际来源各复制一次。未发现新问题。见[实跑、复用和限制](#b4)及[注释核对](#b4-notes)。

<a id="cr-002"></a>
### CR-002 [P1] 定位 Shader 问题时，未修复的缺包被标为已恢复

- **位置与依据**　[ForwardShaderPreparation.cpp](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp) `UpdateShaderStatus`、`AdvanceShaders` 1357–1447，[FrameStatistics.cpp](../../../../Runtime/FrameStatistics.cpp) `PublishShaders`、`FinishDiagnostics` 281–346 及 [Issues.cpp](../../../../Editor/Diagnostics/Issues.cpp) `DrawIssues`。见[帧统计增量](specs/render-frame-statistics/spec.md)故障主体与恢复、设计 §5、任务 4.1、4.3–4.4。
- **触发与影响**　在隔离的 A1 安装副本启动前只缺 `SurfaceDepthPreview.pshader`，打开 Fast 场景和 Reverse-Z，再点底栏 Details → Shader。定位动作使预览页隐藏，该键退出需求。错误从活动集合移除后，全局 Active 及同场景同代的普通帧就足以生成恢复票据。[GL 显示 Recovered #1](../../../../build/I01-D02-T05/B1/cold-opengl/away.png)，[GL T267](../../../../build/I01-D02-T05/B1/cold-opengl/away-ticket.png)、[VK T284](../../../../build/I01-D02-T05/B1/cold-vulkan/away-ticket.png) 时文件仍缺失，[回到预览即再次失败](../../../../build/I01-D02-T05/B1/cold-opengl/again.png)。用户查看问题本身就能消掉报警。`ShaderPreparationFailure.variant` 也未随统计传给记录，无法按原生失败键核对。
- **修正预期**　保留实际请求、角色、可得变体和阶段。区分退出需求、替换、重新准备成功与对应消费者成功交付。无需求可撤销当前告警，但不得标记修复。按原失败类型核对请求及实际使用的代、角色、目标与回执，保留合法同内容复用。
- **复验**　用 [cold.py](../../../../build/I01-D02-T05/B1/cold.py) 在新目录重做两端缺包、定位、返回和补包。核对缺包期间无恢复票据，实际补齐后再看[恢复画面](../../../../build/I01-D02-T05/B1/cold-vulkan/restored.png)及对应票据。交错同角色不同变体、旧代继续、修回同内容、换代和未交换。
- [x] A 已整改并自检
- A 修正与证据　确认。按请求、角色、可用变体和阶段记录，退出需求只撤下当前告警。等待核实时观察图中实际绑定，排除离屏专属 Pass，以主路同场景、View、代和交换票据确认。[GL](../../../../build/I01-D02-T05/A2/finalcold-opengl/away.png)和 [VK](../../../../build/I01-D02-T05/A2/finalcold-vulkan/away.png) 都在文件仍缺时显示 `Outside plan / unconfirmed`，回到预览仍失败。补包后才有 [GL T329](../../../../build/I01-D02-T05/A2/finalcold-opengl/recovery-ticket.png) 和 [VK T365](../../../../build/I01-D02-T05/A2/finalcold-vulkan/recovery-ticket.png)。[变体与未交换](../../../../build/I01-D02-T05/A2/graph-final.log)及[开发重载](#a2-shader)另查。
- [x] B 已复核通过
- B 复核、回归与注释结论　**B2 未通过，沿原 P1 退回。** [原缺深度包步骤](../../../../build/I01-D02-T05/B2/depth.py)下，[GL](../../../../build/I01-D02-T05/B2/depth-opengl/away.png) 和 [VK](../../../../build/I01-D02-T05/B2/depth-vulkan/away.png) 离开需求都未确认，返回预览[仍失败](../../../../build/I01-D02-T05/B2/depth-vulkan/again.png)。补回原包才在 [GL T348](../../../../build/I01-D02-T05/B2/depth-opengl/recovery-ticket.png)、[VK T362](../../../../build/I01-D02-T05/B2/depth-vulkan/recovery-ticket.png) 恢复。另查[异槽、撤销、未绑定及未交换](../../../../build/I01-D02-T05/B2/more.log)和 [A2 重载证据](#a2-shader)。深度缺包时误判恢复的现象已消除。
- **B2 剩余触发与影响**　按 [overlay.py](../../../../build/I01-D02-T05/B2/overlay.py) 在正式 A2 安装副本只缺 `EditorOverlay.pshader`。打开 Fast、保持 Overlays 开启，从 Details 看 Shader。两端均有 Failure #1，见 [GL T245](../../../../build/I01-D02-T05/B2/overlay-opengl/issue.png)、[VK T252](../../../../build/I01-D02-T05/B2/overlay-vulkan/issue.png)。补回清单原包后，[GL T300](../../../../build/I01-D02-T05/B2/overlay-opengl/restored.png)、[VK T313](../../../../build/I01-D02-T05/B2/overlay-vulkan/restored.png) 可见三个灯标。再[关闭](../../../../build/I01-D02-T05/B2/overlay-opengl/off.png)并打开，[GL T436](../../../../build/I01-D02-T05/B2/overlay-opengl/on.png)、[VK T455](../../../../build/I01-D02-T05/B2/overlay-vulkan/on.png) 仍报 `Ready / image unconfirmed #1`。两端 470×353 视口开关差异都是 187 像素，全部位于三处灯标。补包后的画面与再开一致，缺包画面与关闭一致。[GL T475](../../../../build/I01-D02-T05/B2/overlay-opengl/receipt-again.png)、[VK T495](../../../../build/I01-D02-T05/B2/overlay-vulkan/receipt-again.png) 仍无恢复票据。已修复且实际交换的画面不能确认原记录。
- **B2 定位与复验**　[Forward.cpp](../../../../Engine/Renderer/Paths/Forward.cpp) 3235、3285 行需求和准备的是 `EditorOverlayPipeline`。[ViewportOverlay.cpp](../../../../Editor/Viewport/ViewportOverlay.cpp) 232 行直接调用 `commands.SetGraphicsState`，绕过 [PassResources](../../../../Engine/Renderer/RenderGraph/RenderGraph.hpp) 79–85 行的绑定观察。[Frame.cpp](../../../../Runtime/Frame.cpp) 947–969、1278 行得不到命中，[FinishDiagnostics](../../../../Runtime/FrameStatistics.cpp) 366–378 行无法配对使用票据。按[恢复约定](specs/render-frame-statistics/spec.md)和设计第 5 节，请 A 将实际存活的叠加绑定纳入同一主路观察。复跑 [GL 操作](../../../../build/I01-D02-T05/B2/overlay-opengl/actions.json) 和 [VK 操作](../../../../build/I01-D02-T05/B2/overlay-vulkan/actions.json)，核对首次匹配键、有效代、主体与已交换主路的恢复票据。关叠加、仅离屏、安全图和未交换都不能提前恢复。保留原深度缺包及重载回归。
- **A3 修正与自检**　确认。[ViewportOverlay](../../../../Editor/Viewport/ViewportOverlay.cpp) 原来直接设置图形状态，图观察者看不到此绘制。改为从同一 `PassResources::SetGraphicsState` 透传，保留原管线、绘制次数和交换判据。另核对 ImGui 的独立 UI 程序，无需把它当作 Forward 角色的使用凭据。
- **A3 复验**　补回原包后 [GL T242](../../../../build/I01-D02-T05/A3/overlay-opengl/receipt.png)、[VK T257](../../../../build/I01-D02-T05/A3/overlay-vulkan/receipt.png) 确认原记录，关开叠加后仍为首次票据。两端缺包图与关闭图一致，补包图与重开图一致。470×353 视口各差 187 像素，三处灯标占 72、48、67。VK 另测[关叠加时补包](../../../../build/I01-D02-T05/A3/withdraw-vulkan/noConsumer.png)保持未确认，重开才在 [T409](../../../../build/I01-D02-T05/A3/withdraw-vulkan/receipt.png) 恢复。[独立观察](../../../../build/I01-D02-T05/A3/trace-vulkan/stderr.txt)中 T394 无需求，G395 的 Pass 6 首次绑定角色 36（活动包级，未指定单槽），代 1、Scene 2、View 1 的主路交换在 T395 确认同一编号。见[冷包、热重载和反向用例](#a3-shader)。原编号待 B 复核。
- **B3 复核通过。** 正式 A3 程序两端按原步骤缺包、定位、返回、修回。深度键退出需求[未确认](../../../../build/I01-D02-T05/B3/depth-vulkan/away.png)，回到预览[仍失败](../../../../build/I01-D02-T05/B3/depth-opengl/again.png)，补包才在 [GL T355](../../../../build/I01-D02-T05/B3/depth-opengl/recovery-ticket.png)、[VK T361](../../../../build/I01-D02-T05/B3/depth-vulkan/recovery-ticket.png) 恢复。叠加恢复见 [GL T253](../../../../build/I01-D02-T05/B3/overlay-opengl/receipt.png)、[VK T257](../../../../build/I01-D02-T05/B3/overlay-vulkan/receipt.png)。关开后保留同一张首次票据，470×353 视口差异 187 像素仅在三个灯标。GL [关闭叠加后补包](../../../../build/I01-D02-T05/B3/withdraw-opengl/noConsumer.png)仍未确认，重新启用才记 [T381](../../../../build/I01-D02-T05/B3/withdraw-opengl/receipt.png)。
- **独立反向检查**　[交错入口](../../../../build/I01-D02-T05/B3/combo.py)保持叠加需求，补回原包，但把每图新建纹理上限压至 3。两端[角色已就绪](../../../../build/I01-D02-T05/B3/combo-opengl/waiting.png)，实际未画叠加，普通场景持续交换仍无恢复。放宽到 4 后，[GL G422/T325](../../../../build/I01-D02-T05/B3/combo-opengl/stderr.txt)、[VK G494/T387](../../../../build/I01-D02-T05/B3/combo-vulkan/stderr.txt) 的 Pass 6 首次匹配角色 36，代 1、Scene 2、View 1，主路交换确认原编号。图代与提交号不同亦能配对。另查[无绑定、旧代、不同 View、安全图、未交换](../../../../build/I01-D02-T05/B3/more.log)及 [A3 开发重载](#a3-shader)。保留原失败与重载证据。

<a id="cr-003"></a>
### CR-003 [P2] 无帧槽时首次收到的 Shader 错误继承上轮图

- **位置与依据**　[Main.cpp](../../../../Runtime/Main.cpp) 467、594、635 行，[Frame.cpp](../../../../Runtime/Frame.cpp) `AdvanceFrameShaders`、`RenderFrame` 2433 行和 [FrameStatistics.cpp](../../../../Runtime/FrameStatistics.cpp) 77、208、281 行。帧统计增量要求每项仅带当时可证明的轮次、尝试和图代，任务 1.1、4.1。
- **触发与影响**　第 30 轮已经交换 G130，31 轮 `SlotBusy` 时新请求 7 首报失败。`BeginIteration` 更新了 host，未取得目标的分支仍 Poll 并发布 Shader，无本轮 `BeginGraphFrame`。记录复制了上轮的 `m_GraphAttempt` 和 `m_Subject`。[实测输出](../../../../build/I01-D02-T05/B1/interleave.log)为第 30 轮、尝试 1、G130。定位会指向早已成功的图，换文档时还可能错挂场景。
- **修正预期**　通知到达轮次独立取值。没有构图就将尝试和图代标为未建立，缺少可证目标就留空。保留上轮实际图摘要，避免编造一次取得。
- **复验**　用 [interleave.cpp](../../../../build/I01-D02-T05/B1/interleave.cpp) 重排成功帧、连续槽忙和新编译失败，再测首次取得前、无槽换文档、随后正常取得。原记录不能被补挂到前后任一图。
- [x] A 已整改并自检
- A 修正与证据　确认。`BeginIteration` 仅给新临时记录设置本轮序号，清除主体、尝试、图代和用键票据，最近已交换摘要不动。[第 31 轮](../../../../build/I01-D02-T05/A2/interleave-final.log)尝试和图代都未建立，G130 仍是上一轮摘要。[连续无槽](../../../../build/I01-D02-T05/A2/more-checked.log)含首次取得前、换请求及随后不同文档，原记录无目标且未被倒填。
- [x] B 已复核通过
- B 复核、回归与注释结论　**B2 通过。** [第 31 轮槽忙](../../../../build/I01-D02-T05/B2/interleave.log)首报的尝试和图代均为 0，上一交换仍为 G130。[首次取得前、连续槽忙、换请求及换文档](../../../../build/I01-D02-T05/B2/more.cpp)下原记录不倒填，T1066 后又测一次无槽。已补新轮临时主体和已发布摘要的不同寿命。

<a id="cr-004"></a>
### CR-004 [P2] 屏幕预览常量改变语义后仍会接受旧入口

- **位置与依据**　[ScreenInputs.cpp](../../../../Engine/Renderer/Paths/ScreenInputs.cpp) `AddScreenImagePass` 131–136 行、[程序校验](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp) `CheckScreenImageResources`、`ConsumerAbi` 与 [ScreenSpace 片元入口](../../../../Shaders/Passes/ScreenSpace/SurfacePreview.frag)。依据设计 §4、Migration Plan 和任务 3.3 的不兼容包拒绝与恢复。
- **触发与影响**　预览把 `extent.zw` 从目标尺寸改为黑白端点位型，共用 ScreenSpace 的 ABI 和活动资源仍能通过。用[当前工具和基准提交的三个旧片元入口制包](../../../../build/I01-D02-T05/B1/prepare.py)，三包通过检查，ABI 同为 `7bf2fc1b…`。实际只替换 `ScreenSurfacePreview.pshader`，两端 Forward 粗糙度预览均成功交付，但 `[0.8,1]` 与默认图逐字节一致。当前包与恢复包相对默认各改变 35,040 个像素，两者完全相同。[诊断图与普通输出复算](../../../../build/I01-D02-T05/B1/qc.log)表明用户会静默读到错误灰阶。此为隔离混包对照，正常成套安装未发现该现象。
- **修正预期**　为改变语义的预览角色建立可验证的兼容边界。部署包和开发候选都应能识别旧约定，保留普通屏幕角色原有语义和合法热重载。拒绝时显示对应原因，不交付错误预览。
- **复验**　用旧入口与新入口分别检验粗糙度、层级深度和有实际消费者的 Screen AO。双后端检查拒绝、恢复、已知标量、灰阶增强和普通效果对照，并保留独立深度包的原有负例。
- [x] A 已整改并自检
- A 修正与证据　确认。三种屏幕预览改用独立 `ScreenPreviewControls` 和 `b4`，普通屏幕效果仍用 `b0`。共享 ScreenSpace ABI 更新，需要成套生成。部署与候选均校验角色活动资源和常量类型。[旧包与旧入口复装](../../../../build/I01-D02-T05/A2/endCompat.log)分别命中 ABI 和 `screenControls` 拒绝。两端粗糙度、层级深度、实际 Screen AO 及独立深度各改变 35,040、60,465、79、60,465 像素。修回包与增强结果逐字节相同，所有组普通三路输出未变。[候选拒绝](../../../../build/I01-D02-T05/A2/ReloadFinal/incompatible.png)保留活动代。
- [x] B 已复核通过
- B 复核、回归与注释结论　**B2 通过。** [当前工具重制旧片元入口](../../../../build/I01-D02-T05/B2/mix.log)后，即使 ABI 为 `45f6832e…`，旧 `screenControls` 也被活动资源检查拒绝。上一版包触发 ABI 拒绝。双后端 [38 组对照](../../../../build/I01-D02-T05/B2/endCompat.log)中，粗糙度、层级深度、实际 Screen AO 和独立深度每端依次改变 35,040、60,465、79、60,465 像素。拒绝组无诊断图，恢复与增强结果逐字节一致，普通三路结果不变。已改正 b4 传参与 b0 复用说明。

<a id="cr-005"></a>
### CR-005 [P2] 重新固定另一张图时复用了未显示页的资源行号

- **位置与依据**　[Explorer.cpp](../../../../Editor/Diagnostics/Explorer.cpp) `DrawGraph` 125–178、208–214、281–291 行。[诊断增量](specs/editor-diagnostics/spec.md)禁止以行号替代同图身份，设计 §2、任务 1.3。
- **触发与影响**　Vulkan 可见窗口在 Resources 选中 [G621 的 T1 调色 LUT](../../../../build/I01-D02-T05/B1/cold-vulkan/selected-resource.png)。到 Passes 取消 Hold，隐藏主视口，[等待仅 UI 图](../../../../build/I01-D02-T05/B1/cold-vulkan/ui-graph.png)，在 Passes 重新 Hold，再回 Resources。没有点过新图资源，[G702 的 T1 Editor UI texture](../../../../build/I01-D02-T05/B1/cold-vulkan/reheld-resource.png)已被选中并展开。解除固定时只重置当前页，新图行数足够就继承另一页的索引。
- **修正预期**　选择、跟随滚动和跨页跳转绑定明细图代。切换或解除来源时一起失效，保留同一固定批次内双向跳转。新图允许明确的初始展示，不能沿用旧选择。
- **复验**　按 [VK 操作记录](../../../../build/I01-D02-T05/B1/cold-vulkan/actions.json)复走并反向测试。交替 Hold、Last sampled scene、刷新和隐藏，覆盖同名同下标、短表和跨换图按下释放。
- [x] A 已整改并自检
- A 修正与证据　确认。`DrawGraph` 将两页选择及待跳转绑在同一固定图代，解除固定、换源和无样本时一起清空。在 [VK 选 T1](../../../../build/I01-D02-T05/A2/finalcold-vulkan/selected-resource.png)后从 Passes 解除并固定仅 UI 图，[资源回到 T0](../../../../build/I01-D02-T05/A2/finalcold-vulkan/reheld-resource.png)。反向先在 [G714 选 P1](../../../../build/I01-D02-T05/A2/finalcold-vulkan/selected-pass.png)，从资源页切换到最近采样场景，再固定 [G674 回到 P0](../../../../build/I01-D02-T05/A2/finalcold-vulkan/reheld-pass.png)。
- [x] B 已复核通过
- B 复核、回归与注释结论　**B2 通过。** VK [G627 选 T1](../../../../build/I01-D02-T05/B2/depth-vulkan/selected-resource.png)后从另一页解锁，隐藏主视口并再固定，[仅 UI 的 G706](../../../../build/I01-D02-T05/B2/depth-vulkan/reheld-resource.png)回到 T0。反向从[选 P1](../../../../build/I01-D02-T05/B2/depth-vulkan/selected-pass.png)切换至[最近场景 G673](../../../../build/I01-D02-T05/B2/depth-vulkan/reheld-pass.png)，回到 P0。核过两页共用的代号和待跳转清理，已补行号有效期。

<a id="cr-006"></a>
### CR-006 [P2] 灰阶复位当帧图例和请求不一致，窄范围端点显示成相同值

- **位置与依据**　[Workspace.cpp](../../../../Editor/Panels/Workspace.cpp) `DrawSurfacePreview` 1366、1382、1425、1496–1533 行及 [PreviewRange](../../../../Engine/Renderer/View.hpp)。预览增量要求图例、回执和实际观察范围对应，任务 3.2。
- **触发与影响**　确认 `[0.8,1]` 后点 Reset。`shownRange` 先于按钮取值，复位立即更改文字及缩放，本轮请求和历史筛选仍用复位前端点。[逐轮读取](../../../../build/I01-D02-T05/B1/interleave.log)显示释放轮 86 请求 low 仍为 0.8，第 87 轮才为 0。另输入合法的 `0.9999999`，请求 low 为 `0.99999988079071045`，以代码中的 `%.5g` 格式化后摘要为 `Black 1 / White 1`。收起图例会失去实际范围，容易误判图像。
- **修正预期**　一次绘制以同一组生效端点生成摘要、候选和票据筛选。草稿与生效值分开。紧凑标签也需区分不同的合法 FP32 端点，尤其是接近 1 的窄区间。
- **复验**　复跑受控输入，逐轮比对 Reset 按下、释放和下一帧的控件、请求、已接受状态及样点。查极窄合法范围、窄化后相等、倒置、非有限、切换通道和关闭图例。
- [x] A 已整改并自检
- A 修正与证据　确认。复位先于本轮取值。摘要、请求和旧票据筛选共用同一快照，草稿独立，端点采用可往返的短浮点文本。[第 85–87 轮](../../../../build/I01-D02-T05/A2/interleave-final.log)黑点为 0.8、0、0。窄化后相等、非数和倒置保留前值。[收起图例](../../../../build/I01-D02-T05/A2/finalcold-vulkan/adjacent-compact.png)仍为 `Black 0.9999999 / White 1`，并查[复位画面](../../../../build/I01-D02-T05/A2/finalcold-vulkan/reset.png)。
- [x] B 已复核通过
- B 复核、回归与注释结论　**B2 通过。** [真实控件逐轮输入](../../../../build/I01-D02-T05/B2/interleave.log)中，85 轮按下黑点为 0.8，释放轮 86 和 87 均为 0。窄化后相等、非有限与倒置输入未覆盖前值。VK [收起图例](../../../../build/I01-D02-T05/B2/depth-vulkan/adjacent-compact.png)可区分 0.9999999 与 1，[复位](../../../../build/I01-D02-T05/B2/depth-vulkan/reset.png)恢复 0 与 1。核过草稿、请求、摘要与旧票据筛选的读取顺序。

<a id="cr-007"></a>
### CR-007 [P2] 历史曲线跨主预览来源连线，点选暂停仍多请求一轮

- **位置与依据**　[FrameStatistics.cpp](../../../../Runtime/FrameStatistics.cpp) `Publish` 389–414 行、[DiagnosticHistory](../../../../Editor/Session/Diagnostics.hpp) `Point`、[Panels.cpp](../../../../Editor/Diagnostics/Panels.cpp) `DrawHistory` 612–703 行。诊断增量历史要求、设计 §3、任务 2.1、5.2。
- **触发与影响**　同 Scene、View、内容代和 Forward 路径，连续发布 T44 物理受光、T45 Base Color。发布者已提供实际模式，历史只保存并比较场景、View、内容代和路径。[第二点 resumes=0](../../../../build/I01-D02-T05/B1/interleave.log)，两种工作被画成连续负载，选点也看不到模式。此外曲线鼠标按下先登记需求再复制暂停快照，实测按下轮需求为 1，下一轮才为 0。若该轮接受场景，将追加一个冻结副本里看不到的点。
- **修正预期**　按实际来源标明主预览和适用的阴影诊断，来源切换断线。等本轮暂停决定确定再发采样需求，保持已登记 GPU 查询的独立结算。
- **复验**　复走 T44/T45 并交错主路、离屏、受光与阴影诊断。比较按钮及直接点曲线两种暂停的当轮需求、环大小、选点和恢复后第一点。查环满、迟到、失败和有效零值。
- [x] A 已整改并自检
- A 修正与证据　确认。历史点保留实际模式、方向级联或局部光源和主路或离屏归属。来源变化断线，点击处理后才登记本轮需求。[交错回归](../../../../build/I01-D02-T05/A2/interleave-final.log)中 T44 到 T45 标记断线，阴影、主辅切换与连续同源分别核对，点曲线按下轮和次轮需求均为 0。[环满、迟到、失败和有效零值](../../../../build/I01-D02-T05/A2/controls-final.log)独立结算。
- [x] B 已复核通过
- B 复核、回归与注释结论　**B2 通过。** [T44 物理受光到 T45 Base Color](../../../../build/I01-D02-T05/B2/interleave.log)的 `resumes=1`。主辅路、级联和局部光源切换断开，同源连续。点曲线按下轮与下一轮需求均为 0。[环满、迟到乱序、有效零、失败和淘汰](../../../../build/I01-D02-T05/B2/repeat-controls.log)未串入新点。补充实际阴影来源的标识依据。

<a id="cr-008"></a>
### CR-008 [P2] 分箱准备未完成时把未知项报成了零

- **位置与依据**　[ViewPreparation.cpp](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp) 538、669、738–756 行，[FrameStatistics.cpp](../../../../Runtime/FrameStatistics.cpp) `PublishFroxels`、`Publish`，[Panels.cpp](../../../../Editor/Diagnostics/Panels.cpp) `DrawFroxelStatistics` 334–364 行和 [Overview.cpp](../../../../Editor/Diagnostics/Overview.cpp) `DrawWork`。帧统计增量的分箱核对场景及任务 2.3 明确要求早退不补零。
- **触发与影响**　向 `ViewWork::Prepare` 传真实 `FroxelRequest`、空布局请求，发布后用原格式化函数取行。[实际正文](../../../../build/I01-D02-T05/B1/interleave.log)同时出现 `View unavailable`、`Pending - waiting for viewport layout` 和 `0 of 262144 index entries / 0 overflow of 0 cells`。此时格头和列表都未构造。即使分箱调用失败也只有 Ready 才填三项计数。当前详情只对退路行数判未知，单独的构造用时只在最近接受页读取。使用者无法判断本轮没算、构造失败或确实零溢出。
- **修正预期**　按状态区分已知预算、已取得的可见灯及局部行数、已执行的构造时间和只有成功才有的列表统计。当前准备和接受样本各有来源及失败原因，未知不补值、不画比例。
- **复验**　依次测无布局、已知灯数后分箱失败、Ready 且零索引、有效零溢出和大量溢出。交错两路、主路回退和失败前缀，查当前行、最近正常票据及四块实写不串用。
- [x] A 已整改并自检
- A 修正与证据　确认。裁剪完成后才有灯数，执行构造才有用时，Ready 才能显示列表、溢出及比例。接受样本按轮次、View、Scene 内容及文档代取对应准备。[无布局、无效格与空列表](../../../../build/I01-D02-T05/A2/interleave-final.log)分别为灯数未知、已知 2 灯且有用时但无列表、0 索引且 7,200 格零溢出。[两端 83 灯](../../../../build/I01-D02-T05/A2/qc.log)均 10,340 / 13,608 格溢出，256 灯均零溢出。另查[双 View 四块写入](../../../../build/I01-D02-T05/A2/dual/)与[旧批次和错代](../../../../build/I01-D02-T05/A2/more-checked.log)。
- [x] B 已复核通过
- B 复核、回归与注释结论　**B2 通过。** [早退正文](../../../../build/I01-D02-T05/B2/interleave.log)给出灯数未知和未执行。无效格已知 2 灯和耗时，列表未知。成功空表才报 0 索引、7,200 格零溢出。[双后端复算](../../../../build/I01-D02-T05/B2/observe.log)中，83 灯有 262,133 个索引，10,340 / 13,608 格溢出，退路查 82 行。256 灯 30,906 个索引，零溢出。三灯三路径上传 82,028 / 2,245,616 / 2,245,616 B。已查[双 View 实写](../../../../build/I01-D02-T05/B2/a-qc.log)、错代及迟到，补充按票据取准备值的条件。历史 92 B 差额仍无逐笔凭据。

<a id="cr-009"></a>
### CR-009 [P2] 仅 UI 的上传等待在同类图成功交换后仍持续报警

- **位置与依据**　[Frame.cpp](../../../../Runtime/Frame.cpp) `TryFrame` 上传准入 1875–2021、窗口结果 3393–3442 行，[FrameStatistics.cpp](../../../../Runtime/FrameStatistics.cpp) `RecordUpload`、`FinishDiagnostics` 和[底栏](../../../../Editor/Panels/WorkspaceFeedback.cpp) 786–790 行。帧统计增量要求按原操作确认恢复，任务 4.1。
- **触发与影响**　隐藏主视口且没有离屏请求，仅 UI 图上传池返回 Pending，取消该次取得。随后同一主体的 UI 图正常提交并交换。[受控回执](../../../../build/I01-D02-T05/B1/graph.cpp)连续交付 G111–114、T51–54，`FrameImage::NoViewport`，[每轮仍为 Current、Waiting，恢复票据为 0](../../../../build/I01-D02-T05/B1/graph.log)。上传拒绝不区分需要哪个出口，恢复却统一要求 `FrameImage::Current`，底栏长驻 Upload pending。
- **修正预期**　保留原上传操作所需的生产者或出口范围。纯 UI 上传成功后可按匹配窗口回执解除。需要场景、离屏或预览的失败须按各自目标判断，不能放宽为任一成功提交。
- **复验**　复跑仅 UI 等待与恢复，再测测试图、主场景拒绝后仅 UI 成功、旧图、安全图、仅离屏及未交换。核对原问题编号、等待、缩减、被替换及真实恢复票据。
- [x] A 已整改并自检
- A 修正与证据　确认。上传记录保存原图出口、离屏目标和预览请求。按相同主体、目标和当次正常交换确认，跨主体另标替换。[纯 UI](../../../../build/I01-D02-T05/A2/graph-final.log)在首个成功交换 T51 恢复原编号，后续仍记 T51，`waiting` 保留原拒绝类别，`Current()` 为假。测试图、主路、旧色、安全图、离屏、不同预览及未交换交错均核对，[换文档](../../../../build/I01-D02-T05/A2/more-checked.log)无错误恢复。
- [x] B 已复核通过
- B 复核、回归与注释结论　**B2 通过。** [纯 UI 等待及交错序列](../../../../build/I01-D02-T05/B2/more.log)中，G111/T51 首次正常交换恢复原编号，至 T54 均保留 T51 且 `Current()` 为假。`waiting` 只保留原拒绝类别。另在[主路、离屏和粗糙度共同请求](../../../../build/I01-D02-T05/B2/more.cpp)中依次改变端点、撤去离屏、换离屏相机、取消交换和使用安全图，均不恢复，全部匹配时才记 T1066。补充出口和拒绝状态说明。

<a id="cr-010"></a>
### CR-010 [P2] 紧凑预览截掉了本次来源，历史行无法替代

- **位置与依据**　[Workspace.cpp](../../../../Editor/Panels/Workspace.cpp) `DrawSurfacePreview` 1436–1464、1506–1528 行，[UiRenderer.cpp](../../../../Editor/ImGui/UiRenderer.cpp) 844–880 行及 [Viewport.cpp](../../../../Editor/Viewport/Viewport.cpp) `DrawLabel`。见预览增量的紧凑级联场景、设计 §4、任务 3.1 和[随包读图说明](../../../../Runtime/Runtime.md#diagnostics)。
- **触发与影响**　用 A1 交接的原生画面复核。[360×320 级联](../../../../build/I01-D02-T05/A1/FloatVK/cascade.png)在 `source rev` 后截掉代号和 View 帧号，[默认底区放大并展开图例](../../../../build/I01-D02-T05/A1/FinalGL/magnified.png)停在 `View frame`，[紧凑 Screen AO](../../../../build/I01-D02-T05/A1/FloatVK/ao.png)帧号末位被裁。成功标签只留一行并禁用换行。实际层和灯只在 `Last accepted` 的旧票据里列出，切换瞬间不能由它证明当前候选。
- **修正预期**　在约定尺寸下让当前候选的来源、尺寸、帧号和所选子资源可读，方向层能核对实际层与光源。可用紧凑排版或图外可展开说明，始终和本轮图像一起选择。保留历史票据的独立标识。
- **复验**　按 [D02 操作](../../../../build/I01-D02-T05/A1/flow.txt)复查默认底区及 360×320 浮窗。用长代号、不同级联、AO、切源和失效层，收展图例、放大和拖动后逐帧核对当前来源完整、旧票据分离、有效画面无文字遮挡。
- [x] A 已整改并自检
- A 修正与证据　确认。图外文字随当前图像候选一起选择。按实际字体留行，长号换行时给文字让出高度并重新适配画面。[默认底区 2×](../../../../build/I01-D02-T05/A2/FlowGL/magnified.png)可读 Rev 2、View 597、C1 L1、Light 2:3。[360×320 级联](../../../../build/I01-D02-T05/A2/FloatVK/cascade.png)为 Rev 1、View 419、C2 L2、Light 2:3，[AO](../../../../build/I01-D02-T05/A2/FloatVK/ao.png)为 470×353、View 320。用同一格式化和测量代码核对[长代号](../../../../build/I01-D02-T05/A2/caption-measure.log)，320 像素宽时极值需要 89 像素文字区，最小画布仍剩 16 像素。
- [x] B 已复核通过
- B 复核、回归与注释结论　**B2 通过。** 在 360×320 浮窗复走 GL [级联](../../../../build/I01-D02-T05/B2/float-gl/cascade.png)和 [AO](../../../../build/I01-D02-T05/B2/float-gl/ao.png)，分别可读 1024→512、Rev 1、View 380、C2 L2、Light 2:3 和 470×353、View 290。复核 [A2 窄窗](../../../../build/I01-D02-T05/A2/FloatVK/cascade.png)及[默认底区 2×](../../../../build/I01-D02-T05/A2/FlowGL/magnified.png)。[极值测量](../../../../build/I01-D02-T05/B2/repeat-caption.log)宽 320 时文字区 89 像素，最小画布保留 16 像素。补充长标签换行及候选副本的裁剪范围。

## B 的注释覆盖

通读[原候选 51 项](../../../../build/I01-D02-T05/A1/inputs.json)的完整第一方文件，另核对计划、架构改动、Build、随包指南、三份增量与相关已采纳规格。下表按模块登记，逐文件原行与新行见 [B1 注释差异](../../../../build/I01-D02-T05/B1/annotations.json)。保留原通知和已有合格说明。

| 文件或模块 | 职责与接口合同 | 流程、失败状态与剩余缺口 |
|---|---|---|
| Runtime/Frame、FrameStatistics，Editor/Session 的 Diagnostics、FrameStatistics、UiFrame | 补充宿主、图、原提交与后续交换、快照借用和读者寿命。追到 Main、DeviceHost、Presentation、EditorSession、ScreenTiming、BenchmarkReport | 补充存活上传、失败处置、部分采样和原查询结算。CR-002、003、007–009 改后重查主体、时序和来源 |
| Editor/Diagnostics 全部五项，Workspace、WorkspaceFeedback，Editor/CMakeLists | 补充采样表边界、固定副本、跨页定位、原始正文复制、事件分组及构建归属。核对面板可见性、滚动与底栏入口 | 显隐和异步结算分开。复核时按 CR-002、003、005–009 更新切页、暂停、灰阶及恢复说明 |
| ObjectFields、PhysicalInspector，Viewport、UiRenderer | 补充源槽与固定模型、图外标签、命中及像素裁剪。保留 PhysicalInspector.cpp 已有参绘解释。追到 ObjectFields.cpp、ShadowInspection、View 的接受和历史查询、UiTextures | 核对空选择、失效目标、实际消费、几何后缀与取消。CR-006、010 修正后核对文字、图像和原票据 |
| RenderGraph 的 GraphInspection、CMake，FrameGraph、FroxelGpu、StaticGpu、ViewPreparation | 补充范围扣除、共享步数、同步回调、私有块标签和构造时间。对照 GraphContent、GraphCompiler、上传声明及最终统计 | 区分导入、Load、裁剪、共槽和完整绑定。CR-008 需同步未知量的真实可用条件 |
| Forward、ForwardShaderPreparation、View.hpp、ScreenInputs、SurfacePreview | 补充 FP32 端点、常量绑定、同图借用、失败报告与重组。保留 ScreenInputs.cpp 现有解释，核对镜头、曝光、附件及准入读者 | CR-001、002、004 需随整改核对优先次序、失败键和兼容约定 |
| Core/Diagnostics，Shader 的 BuildSupport、Types、Compiler、Reload | 补充事件含义、报告所有权、UTF-8 截断、过期作业和失败交付。保留 Core/Diagnostics.cpp 现有环及失败说明 | 核对源错误到会话的传递、日志截断和退出。CR-002、003 需按原生失败和无图时机复看 |
| 两份接口 JSON、六个预览片元入口与 Gray.glsl，Runtime.md | 复核绑定、传参、默认值、有效矩形和背景。补充深度、AO、GBuffer 与共用灰阶，保留其余三个片元入口现有说明。JSON 和用户指南保持原文 | 核对生成、反射、旧包、预览图例与操作路径。CR-004、006、010 修正后按实际入口复走 |

**说明性差异。** B1 相对 A1 仅 42 项产品文件的独立注释行变化。逐字节比较其余行，核对宏、预处理指令、续行和未跟踪文件空白。2,047 项产品输入为 `9b6338d9b18faa9a4e852065e27877be55ea12527c72153284c32d29e703f45e`。注释会改变源码行号及 Shader 工具输入指纹，不能沿用 A1 的二进制身份。

**复建。** 在独立 B1/static 对 Physara 执行 [Release 增量构建](../../../../build/I01-D02-T05/B1/annotated-build.log)并[安装到新前缀](../../../../build/I01-D02-T05/B1/annotated-install.log)。[复建清单](../../../../build/I01-D02-T05/B1/rebuilt.json)共 438 项，exe `7b0924f1e882cebb3ecc7aa265b4fb3756705770ebd197904b8788f7c41fc174`。按包格式重验摘要和长度，381 个包文件散列变化，逐包程序载荷、ABI、模块及反射相同，21 项生成接口相同，除 exe 与程序包外其余安装项相同。[复算](../../../../build/I01-D02-T05/B1/post.log)后两端各用 `--hidden --poll-limit=12` 启动退出，均返回 0。复建检查只覆盖注释影响。

<a id="b2-notes"></a>
### B2 · 整改后的注释复核

以 B1 全文和 A2 [逐文件差异](../../../../build/I01-D02-T05/B2/delta.log)核对 60 份产品文件，补读本轮新增涉及的 StaticGpu.cpp、ForwardShaderKeys.hpp、Bloom、DepthOfField、Display、HeightFog、Taa、RenderGraph.hpp 和 ScreenSpace.json 全文。沿实际调用追到图执行、叠加绘制、窗口交换、历史、选行和 UI 合成。保留合格说明、原通知和 JSON 格式。[逐文件注释范围](../../../../build/I01-D02-T05/B2/annotations.json)及[补写内容](../../../../build/I01-D02-T05/B2/notes.json)可查。

| 范围 | 本轮补写与保留 |
|---|---|
| Runtime 的 Frame、FrameStatistics.cpp/hpp，Editor/Session 的 Diagnostics、FrameStatistics | 纠正测量说明所属结构，区分通知、目标、上传出口、实际绑定和恢复票据。补充同轮分箱、阴影来源及退需求条件。核对历史和上传读者 |
| RenderGraph.hpp、Forward.hpp、ForwardShaderPreparation.cpp | 说明同步观察者寿命、显式绑定入口、槽零与未定位变体、需求和命中的区别。保留图执行、各录制点已有说明。CR-001、002 整改后须再查拒因传递、执行入口及成功确认 |
| StaticGpu.cpp、ScreenInputs.hpp、ScreenSpace/AmbientOcclusionPreview.frag、Display.cpp、DepthOfField.cpp | 更正旧 `extent.zw` 注释，说明 b4 端点、普通 b0、已上传版本及 t4 的区别，统一涉及的标点。复核三入口、生成声明与真实布局，保留其余后处理和接口说明 |
| Editor 的 Panels.hpp、Overview.cpp、UiRenderer.cpp、Viewport.hpp | 补充固定图代、可用分箱项、长标签及封存几何。核过 Explorer、Issues、Workspace、Panels 和随包说明的实际操作、切源与失败状态 |

**交回版本。** 相对 A2 仅上述 17 个文件的注释变化，含 ScreenInputs.hpp 一处行尾说明。其余行逐字节相同，检查了 194 行指令、宏、续行及未跟踪输入空白。2,047 项产品输入 SHA-256 为 `b7476d6dce397e93d3481a2d23cf93708dc670b3d9200e90d1fe1f3adb6f8600`。[增量复建](../../../../build/I01-D02-T05/B2/post-build.log)并[另行安装](../../../../build/I01-D02-T05/B2/post-install.log)后，[清单](../../../../build/I01-D02-T05/B2/rebuilt.json)中 exe 为 `1440924c9d8022d3bb4dd858d2ff2a0288b68261c9afb6eba3c97073db16dbcb`。438 项中除 exe 外仅 ScreenAmbientOcclusionPreview 包散列变化。[逐包核验](../../../../build/I01-D02-T05/B2/post.log)的 381 份程序载荷、ABI、模块及反射相同，21 项生成接口相同。两端 [隐藏启动](../../../../build/I01-D02-T05/B2/smoke.log) `--poll-limit=12` 均退出 0。此为交回 A 的注释版，尚未签收。

<a id="b3-notes"></a>
### B3 · 六份整改文件及交回版本

通读本轮六份完整文件。沿声明、实际绑定和回执追到 RenderGraph、GraphExecutor、ForwardShaderPreparation、FrameStatistics、PickReadbacks、EditorSession 和截图编码交接。其余产品输入与 B2 相同，保留前轮已核过的说明。按[逐文件差异](../../../../build/I01-D02-T05/B3/annotations.patch)复查了以下内容。

- **Forward.cpp/hpp**　补充重组时拾取索引表的生成时机，纠正把声明错误直接写成终止请求的旧说明。区分本次声明失败和原点击资格。CR-001 修正后还须核对主路错误返回与后续 View 的声明边界。
- **Frame.cpp、ViewportOverlay.cpp**　补充叠加错误的归属、部分出口、独立拒绝、图内版本与上传借用。保留实际绑定观察和窗口交换判据。
- **ScreenshotReadbacks.cpp/hpp**　补充每次重建重新匹配来源、复用排队项和端点、复制回调的借用期，区分独立预算和图声明拒绝。核过实际发出、前缀退休、转交编码和取消。统一涉及的标点。

相对 A3 只改六份文件的注释，包括三处行尾说明。逐字节核对其余内容、67 行指令、宏、续行和未跟踪输入空白。[交回 A 的 2,047 项输入](../../../../build/I01-D02-T05/B3/annotations.json)为 `fddaa17738e2f50d8ea621215d4105d287d40466ef70f9ef657e1b4dbf1be7c7`。[增量复建](../../../../build/I01-D02-T05/B3/notes-build.log)并[另行安装](../../../../build/I01-D02-T05/B3/notes-install.log)后，[清单](../../../../build/I01-D02-T05/B3/rebuilt.json)中 exe 为 `2a04ed0b3d076bc89f7d9e40e51b5480dd095da54cb36f2ee78c7280a8444b07`。其余 437 项含 381 个程序包、另 21 项生成接口均与 A3 相同。双后端[隐藏启动](../../../../build/I01-D02-T05/B3/smoke.log)各 12 轮退出 0。仓库根执行 `python -X utf8 -B build/I01-D02-T05/B3/audit.py post` 可核对[注释版与安装](../../../../build/I01-D02-T05/B3/rebuilt.log)，适用于下轮整改前。

<a id="b4-notes"></a>
### B4 · 声明失败与离屏出口

- 按 B3 已通读的 [Forward.cpp](../../../../Engine/Renderer/Paths/Forward.cpp) 全文与本次完整差异核对 A4 的 4,939 行。保留 A4 对首错和重建顺序的说明。[补写两行](../../../../build/I01-D02-T05/B4/annotations.patch)分别说明覆盖校验失败只省轮廓，以及主路声明失败时离屏出口尚未填充。注释版第 4751、4817 行。与 [Forward.hpp](../../../../Engine/Renderer/Paths/Forward.hpp) 的声明和重试条件一致。
- 从 [AddStoredPass](../../../../Engine/Renderer/RenderGraph/RenderGraph.hpp) 追到 [DeclareFrame、TryFrame](../../../../Runtime/Frame.cpp) 的返回顺序、同次重建和撤掉消费者的分支，再核过 [PickReadbacks](../../../../Runtime/PickReadbacks.cpp) 的票据、映射、退休与 [EditorSession](../../../../Editor/Session/EditorSession.cpp) 的选择资格。主路错误先于离屏出口读取。其余第一方文件沿用前三轮逐模块记录，无新增说明缺口。
- [逐字节核对](../../../../build/I01-D02-T05/B4/notes.log)仅增加两行独立中文注释，13 行预处理指令不变，均不涉及宏或续行，未跟踪文件空白通过。[注释版输入](../../../../build/I01-D02-T05/B4/annotations.json)和[复建安装清单](../../../../build/I01-D02-T05/B4/rebuilt.json)对应同一来源，保留 [B4 复建记录](../../../../build/I01-D02-T05/B4/rebuild.log)。

## B 的验收

### B1 · 首审结论 · 2026-12-29

- **首审检查**　`git diff --check` 通过，Git 提示部分 LF 将在后续操作时转 CRLF。问题单与 change 的 tasks 共 251 个本地链接、其中 42 处锚点可达。单项严格校验通过，全量 58/58。唯一活动项为本 change，23/29，仅新增勾选 6.1、6.2。
- **版本与处置**　B1 首审完成。CR-001–010 全部开放，下一责任人为 A。以本轮补注释后的工作树继续整改，提交新候选和逐项回归后由维护者调度 B 复核。
- **代码正确性**　不通过，未签收。普通画面变化和未修复故障被报为恢复是本轮最高风险。
- **注释可读性**　本轮通读与补写完成。整改后的实现、涉及接口和说明仍须同版复核，未签收。

<a id="b2-result"></a>
### B2 · 复核结论 · 2026-12-29

- **处置**　退回 A 整改。CR-003–010 勾选 B 复核通过。CR-001、002 均有明确反例，继续开放。原 A 自检和 B1 证据保留。下一轮按[本轮覆盖与限制](#b2)核对新候选和回归。
- **收尾核对**　问题单与 tasks 共 456 个本地引用、69 处锚点可达。工作树和暂存区空白检查通过。OpenSpec 单项及全量严格校验通过，58/58。仅本 change 活动，进度 24/29。
- **代码正确性**　未通过，未签收。共享图存储拒绝会先撤掉可交付的编辑叠加，实际恢复的叠加程序也未被记录。
- **注释可读性**　[本轮覆盖与补写](#b2-notes)完成，未签收。两处行为整改后须复核同一最终版本的实现与说明。任务 7.2、7.3 及 8 组均保持未勾，D02 未验收。

<a id="b3-result"></a>
### B3 · 复核结论 · 2026-12-29

- **处置**　退回 A 整改。仅 [CR-001](#cr-001) 仍开放。[CR-002](#cr-002) 本轮通过，CR-003–010 保留前轮通过。A 自检、历次反例及有效证据均保留。下一轮请按[本轮范围](#b3)提交新候选、差异与双路声明失败的对照回执。
- **收尾核对**　问题单与 tasks 共 627 处本地引用，含 95 处锚点，均可达。工作树和暂存区空白检查通过。OpenSpec 单项及全量严格校验通过，58/58。唯一活动 change 进度 24/29。本轮仅新增 CR-002 的 B 复核勾选。
- **代码正确性**　未通过，未签收。两路同图时，后继声明覆盖了可恢复的首错，导致主路点击丢失、离屏也未交付。
- **注释可读性**　[本轮核对和补写](#b3-notes)完成，未签收。待 CR-001 整改后复核同一最终版本。7.2、7.3 和第 8 组均未勾，D02 未验收。

<a id="b4-result"></a>
### B4 · 最终签收 · 2026-12-29

- **版本与处置**　Agent-B 对 I01-D02-T05 的 [B4 最终输入](../../../../build/I01-D02-T05/B4/annotations.json) 签收。基准 `v2.0@3053485c9990a91916231a98cd6f4df825b245c6`，2,047 项输入 SHA-256 为 `10206f8272637eb19db81da2e32e50dc520ce98e9ac4934513b456c78cba413a`，复建正式 exe 为 `9923bfcbc4a372892f3c9adcfdd8e803b66dc821184299e620898b8d76d445fc`。CR-001 本轮通过，CR-002 保留 B3 通过，CR-003–010 保留 B2 通过。无撤回、无新增正式问题。
- **代码正确性 · 已签收。** 覆盖 T05 试用 05、06、18、27、28 及本轮[双路声明、重建与真实拾取](#cr-001)。同一 B4 输入，按[实测与复用边界](#b4)签收。D02 联验、最终验证和归档仍由 A 负责。
- **注释可读性 · 已签收。** 同一 B4 输入，覆盖累计 63 项产品差异中的第一方说明及受影响消费者。保留前轮覆盖，补齐[何时仅省去轮廓、何时终止本图声明](#b4-notes)，未发现剩余注释缺口。
- **签收核对**　问题单与 tasks 共 751 处本地引用，其中 117 处锚点均可达。工作树和暂存区空白检查通过。OpenSpec 单项与全量严格校验通过，58/58。唯一活动 change 进度 26/29。
- **交接**　本轮仅勾 CR-001 的 B 复核和 tasks 7.2、7.3。下一责任人为 A。收尾前须核对签收输入，产品或构建输入变化时交 B 复核受影响范围。

A 将最终验证记入 change tasks，按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)留存签收记录后复位。
