# Code Review

[当前工作](../../../../Docs/Iteration.md#current-stage) · [审查规范](../../../../.agents/skills/physara-review/SKILL.md) · [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) · [调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)

<a id="handoff"></a>
## 本轮交接

| 项目 | 记录 |
|---|---|
| 状态、轮次与下一责任人 | 2027-01-02 · [B5 代码正确性与注释可读性均已签收](#b5-signoff)。[CR-001](#cr-001)、[CR-002](#cr-002)、[CR-003](#cr-003) 全部关闭。待维护者调度 A 核对签收输入并完成收尾 |
| 完整任务编号、change 与审查边界 | [I02-D02-T04](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t04) · [persist-main-view-shadow-settings](proposal.md) · [设计](design.md)。主 View 普通阴影请求的持久化、编辑、重开与逐灯结果。排除导出、新算法及 D02 整体验收 |
| A / B 会话及候选版本 | Agent-A · A5，实际调度待确认。基准 `v2.0@8a17b15e78822576a84aa66efe341e95c3f4257a`。暂存 0、未暂存 30、未跟踪 7。25 件产品与随包输入 SHA-256 为 `d7ca8b23473a6bd1f2ca8d0006182c85b29738d5df69b0e185dbdf67d7736cb0`。[新候选](../../../../build/I02-D02-T04/A5/candidate.json) |
| B 签收版本 | Agent-B · B5 签收 [A5](#a5) 加 B5 注释的版本。25 件产品与随包输入 SHA-256 为 `35506095913aaf8ef2811158352fdf1f0ec3f55472062a6352c30b65cd63b974`。详见[签收记录](#b5-signoff) |
| A4 候选 | Agent-A · A4，实际调度待确认。基准 `v2.0@8a17b15e78822576a84aa66efe341e95c3f4257a`。暂存 0、未暂存 26、未跟踪 7。21 件产品与随包输入 SHA-256 为 `d87c5c3779e8edcc01ac2fa1ff237fa81f65354983e295ae930f51f60a6f3c1e`。[A4 候选](../../../../build/I02-D02-T04/A4/candidate.json) |
| A3 候选 | Agent-A · A3，实际调度待确认。基准 `v2.0@8a17b15e78822576a84aa66efe341e95c3f4257a`。暂存 0、未暂存 25、未跟踪 7。20 件产品与随包输入 SHA-256 为 `449a370a1c02c8f7f96bee5279a0e5d5b0cb453a1ea0ac3232acdc7f45090930`。[A3 候选](../../../../build/I02-D02-T04/A3/candidate.json) |
| A2 候选 | Agent-A · A2，实际调度待确认。基准 `v2.0@8a17b15e78822576a84aa66efe341e95c3f4257a`。暂存 0、未暂存 23、未跟踪 7。18 件产品与随包输入 SHA-256 为 `1a86c0437ff04b563054fb899ce3cd37c76be03fc15b3593a6cd6e665d18b71d`。[A2 候选](../../../../build/I02-D02-T04/A2/candidate.json) |
| 原首审候选 | Agent-A · A1，实际调度待确认。基准 `v2.0@8a17b15e78822576a84aa66efe341e95c3f4257a`，暂存 0，未暂存 20，未跟踪 7。16 件产品及随包输入 SHA-256 为 `573eee067f2373e5b3e5554093ec57fba57644ccd4a70261abf620ab0ed80364`。[候选清单](../../../../build/I02-D02-T04/A1/candidate.json) |
| A 建议的复核档位 | [X · GPT-6.3 Astra · max](../../../../Docs/Iteration/AgentModels.md#review-tier)。等待与轮询可能在同一次发布前分别派发按下。需跨宿主、原生回调和 ImGui 分帧核对失效输入、新确认与历史，另查两端等待失败及计数耗尽。实际调度由维护者决定 |
| A4 复核建议 | [X · GPT-6.3 Astra · max](../../../../Docs/Iteration/AgentModels.md#review-tier)。同一时间戳可能对应两个宿主发布批次，或两批按下在一次布局中消费。需组合核实交接、等待、轮询及 ImGui 事件归属，兼顾旧误写和新点击丢失。实际调度由维护者决定 |
| A3 复核建议 | [X · GPT-6.3 Astra · max](../../../../Docs/Iteration/AgentModels.md#review-tier)。同一轮询可能混入交接两侧的按下。需联合复核原生消息、ImGui 分帧、同帧不同来源、撤销历史及非文档控件。实际调度由维护者决定 |
| A2 复核建议 | [X · GPT-6.3 Astra · max](../../../../Docs/Iteration/AgentModels.md#review-tier)。仍需组合复核两条输入队列与异步安装、首帧质量拒绝与合法裁剪、完整错误文本和文件事务，建议沿用首审建议。实际调度由维护者决定 |
| A 建议的审查档位 | [X · GPT-6.3 Astra · max](../../../../Docs/Iteration/AgentModels.md#review-tier)。打开同时恢复请求和退出诊断共用一次阴影代，保存点相同也可能已有过期关闭授权。建议把文档更换、版本上界、交错编辑及真实受光票据组合复核，防止丢编辑或误认降档输出 |
| B 实际审查配置 | Agent-B · [B1 独立首审](#b1)、[B2](#b2)、[B3](#b3)、[B4](#b4) 与 [B5](#b5) 独立复核。实际档位、具体模型和推理级别均待确认。X 为 A 建议 |
| 检查入口、覆盖与限制 | [B5 复验与限制](#b5) · [A5 输入、回归与限制](#a5) · [B4 复验与限制](#b4) · [A4 输入、回归与限制](#a4) · [B3 复验与限制](#b3) · [A3 输入、回归与限制](#a3) · [B2 复验与限制](#b2) · [A2 整改自检](#a2) · [输入队列](#cr-001) · [固定采样](#cr-002) · [长键诊断](#cr-003) |
| 原首审入口 | [检查与证据](tasks.md#a1) · [窗口与逐灯](tasks.md#a1-images) · [复验和限制](tasks.md#a1-replay)。下列路径均按本轮登记取用 |

<a id="a1"></a>
### A1 · 审查输入与复验

- **版本**　从仓库根执行 `python -X utf8 -B build/I02-D02-T04/candidate.py`，在补注释前核对基准、[暂存差异](../../../../build/I02-D02-T04/A1/staged.patch)（空）、[未暂存差异](../../../../build/I02-D02-T04/A1/working.patch)、7 件新增工件、构建产物及证据。摘要由相对路径、零字节、原始文件 SHA-256 和换行按路径排序计算。未跟踪项只有本 change 的元数据、提案、设计、任务及三份增量，无新增产品或构建源。被忽略的 [T04 本地材料](../../../../build/I02-D02-T04) 仅供验证，未接入产品。
- **未暂存产品**　Engine 的 [ShadowPlan.hpp](../../../../Engine/Renderer/Lighting/ShadowPlan.hpp)、[View.hpp](../../../../Engine/Renderer/View.hpp)、[View.cpp](../../../../Engine/Renderer/View.cpp)、[ViewPreparation.cpp](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp)。Editor 的 [SceneDocument.hpp](../../../../Editor/Session/SceneDocument.hpp)、[读取](../../../../Editor/Session/SceneDocumentRead.cpp)、[写出](../../../../Editor/Session/SceneDocumentWrite.cpp)、[安装](../../../../Editor/Session/SceneDocuments.cpp)、[Workspace.hpp](../../../../Editor/Panels/Workspace.hpp)、[Workspace.cpp](../../../../Editor/Panels/Workspace.cpp)、[EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp)、[FrameStatistics.hpp](../../../../Editor/Session/FrameStatistics.hpp)。Runtime 的 [Benchmark.hpp](../../../../Runtime/Benchmark.hpp)、[Benchmark.cpp](../../../../Runtime/Benchmark.cpp)、[BenchmarkReport.cpp](../../../../Runtime/BenchmarkReport.cpp)、[随包指南](../../../../Runtime/Runtime.md#shadow-settings)。另有本单、[迭代入口](../../../../Docs/Iteration.md#current-stage)、[I02 计划](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t04)和[场景架构](../../../../Docs/Architecture/Scene.md#asset-persistence)。
- **直接消费者**　用[文件规格](specs/scene-document-persistence/spec.md)对照 [EditHistory](../../../../Editor/Commands/EditHistory.cpp)、[SceneSavepoint](../../../../Editor/Session/SceneSavepoint.cpp)、冻结与文件回执。用[准备规格](specs/view-preparation/spec.md)对照[规划](../../../../Engine/Renderer/Lighting/ShadowPlan.cpp)、[投影](../../../../Engine/Renderer/Lighting/ShadowVolumes.cpp)、[接触准入](../../../../Engine/Renderer/Draw/StaticDraw.cpp)、[实际着色](../../../../Engine/Renderer/Paths/Forward.cpp)和[提交](../../../../Runtime/Frame.cpp)。按[诊断规格](specs/editor-diagnostics/spec.md)核对[逐灯面板](../../../../Editor/Panels/ShadowInspection.cpp)的当前计划与上次受光来源。
- **本次实跑**　Release 开发与静态安装。开发 EXE SHA-256 为 `86f3ac364567e2f02076a105daf553722943b3a14f03e3d3ece417d4e8c1f2ff`，安装 EXE 为 `ae42a48a64755b7a028524275fde9575cd80c0544a6f57ac0cdfe1b5e4969f60`。重编的 [View 169](../../../../build/I02-D02-T04/A1/views-final.log)、[文件 341](../../../../build/I02-D02-T04/A1/files-final.log)、[输入 174](../../../../build/I02-D02-T04/A1/inputs-final.log) 项通过。[五次采样与跨端画面](../../../../build/I02-D02-T04/A1/observe.log)可从 [observe.py](../../../../build/I02-D02-T04/observe.py) 核对。另见当前程序的[逻辑跨度](../../../../build/I02-D02-T04/Gaps/hole.png)、[物理层](../../../../build/I02-D02-T04/Gaps/layers.png)和[八 MiB 重开](../../../../build/I02-D02-T04/Gaps/reopen8.png)。
- **复用与限制**　五组实窗取自 A1 最后两处折行前的同一实现。[identity.py](../../../../build/I02-D02-T04/identity.py) 已[核对](../../../../build/I02-D02-T04/A1/identity.log)源差异和二进制仅时间戳不同。未沿用历史任务的验收结果。单机 RTX 4080 Laptop GPU、96 DPI、Forward，真实 OpenGL / Vulkan。未覆盖其它设备、DPI、Debug、全路径组合、GPU 故障注入。未改 Shader、RHI、文件替换协议或构建规则，未作性能结论。

<a id="b1"></a>
### B1 · 2027-01-01 独立首审

- **范围与版本**　[前置 T03](../2027-01-01-classify-model-refresh-and-preserve-overrides/tasks.md#archive-result) 已归档。本轮只审 T04。补注释前两次运行 A1 的 `candidate.py`，[核对通过](../../../../build/I02-D02-T04/B1/candidate.log)。分支、HEAD、暂存及未暂存补丁、7 件新增工件、27 件工作区输入、852 件构建产物和 239 件证据均匹配。清单 SHA-256 为 `23a9d302b24f881f3575204fb4fcb45c8bd701b109fd2fcc70b0c543bc8a1436`。
- **文件与交互实跑**　用 [B1 编译入口](../../../../build/I02-D02-T04/B1/compile.ps1) 链接 A1 开发树 x64 Release 库，MSVC、C++20、`/O2 /MD /DNDEBUG`。从仓库根可用 `./build/I02-D02-T04/B1/compile.ps1 'queued,callback,fileprobe'` 编译，在 `build/I02-D02-T04/B1/` 下运行三个同名 exe。每次复制隔离项目。[文件作业](../../../../build/I02-D02-T04/B1/fileprobe.cpp) 验证关闭状态带 PCF 256、三级及 High、双精度最小正次正规数与最大有限距离、比例上界相邻值、超大整数、诊断中拒绝替换及旧 v1 重置。先保存再切项目时改开关并撤销，磁盘和基线更新，旧切换被拒，Redo 仍可用。[回执](../../../../build/I02-D02-T04/B1/fileprobe.log)。两组输入探针控制隐藏窗口的焦点、坐标和文件完成时机，见 CR-001。探针末尾的 PASS 表示对照断言完成，缺陷以逐轮状态判定。
- **正常受光实跑**　用 [native.py](../../../../build/I02-D02-T04/B1/native.py) 和 [sun.py](../../../../build/I02-D02-T04/B1/sun.py) 在独立副本跑 11 个隐藏窗口进程，参数为 `--hidden --width=1280 --height=720 --benchmark-warmup=3 --benchmark-samples=3 --benchmark-vsync=1` 加对应项目、场景和后端。RTX 4080 Laptop GPU，LUID 88455，缩放 1，Forward，Physical Lighting，AA None。开发 OpenGL 4.6 间隔 1，静态安装 Vulkan FIFO。原遮挡副本 SHA-256 为 `520831a2be498ca2b9b8d84733f8fb8804a1ec0f75646626d509e3c02cb5c312`。[GL 17–19](../../../../build/I02-D02-T04/B1/opengl-ForwardReference.json) 和 [VK 18–20](../../../../build/I02-D02-T04/B1/vulkan-ForwardReference.json) 都交付三灯三组、PCF 512、11 层及 High。8 MiB 时两组五层、三灯仍在。关闭普通阴影保留 High 时，无主组，采样拒绝且零样本。[原生结果](../../../../build/I02-D02-T04/B1/native.log)。分辨率降档另见 CR-002。
- **复用与画面**　复读 A1 三组探针源码与回执，复用其版号上界、两路 View、锁定目标、源冲突、冻结前已按下的控件在重开后释放和历史分叉检查。重新核对两处折行、两对 EXE 仅时间戳不同和安装指南一致的[证据](../../../../build/I02-D02-T04/B1/before.log)。重跑 `observe.py`，[七组有效区 RGB 对照](../../../../build/I02-D02-T04/B1/replay.log) 在 602 × 451 内最大通道差 0，容差 2。核对 y=408 投影内外、PCF 边缘及薄片接触命中与未命中，见 [GL 保存](../../../../build/I02-D02-T04/CastGL/saved.png) 与 [VK 重开](../../../../build/I02-D02-T04/CastVK/settled.png)。查读[窄栏](../../../../build/I02-D02-T04/VK/narrow.png)、[接触回执](../../../../build/I02-D02-T04/VK/confirmedtrace.png)、[六面缺三层](../../../../build/I02-D02-T04/Limited/reason.png)、[十区跨十一层](../../../../build/I02-D02-T04/Gaps/layers.png)及[诊断 783 与受光 769](../../../../build/I02-D02-T04/Gaps/admitted.png)。实窗图来自 A1，B1 未重拍。未测其它设备、跨屏 DPI、Debug、全路径、迟到 GPU 提交或设备故障。无性能结论。

[B1 探针和回执摘要](../../../../build/I02-D02-T04/B1/observations.json)共 53 项。[核验脚本](../../../../build/I02-D02-T04/B1/check.py)对照原始报告、链接和勾选归属。单项 OpenSpec 严格校验、暂存与未暂存差异检查通过。复验时在本 T 下另用空目录留存新结果，按新候选更新库、程序与输入摘要。采样脚本按独占创建写入报告。A1 清单对应补注释前的输入。

<a id="a2"></a>
### A2 · 2027-01-01 整改自检，待 B 复核

- **核对范围**　[前置与 T04](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t04)未变。对照 B1 注释后产品摘要 `10ca3c343eceb818c01f9e40dea80c5fe222f0a94b5cb8600512391f3e758f64` 及[原证据核验](../../../../build/I02-D02-T04/A2/intake.log)，保留 A1、B1 的原输入与回执。A2 复验基准为 `v2.0@8a17b15e78822576a84aa66efe341e95c3f4257a`，A 实际配置待确认。A2 独立判断三条 P2 均成立，正文按各自原编号追加。
- **候选与差异**　[对 B1 的增量](../../../../build/I02-D02-T04/A2/changes.diff)含 [PanelUi.hpp](../../../../Editor/Panels/PanelUi.hpp) / [.cpp](../../../../Editor/Panels/PanelUi.cpp)、[Workspace.hpp](../../../../Editor/Panels/Workspace.hpp) / [.cpp](../../../../Editor/Panels/Workspace.cpp)、[EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp)、[Benchmark.cpp](../../../../Runtime/Benchmark.cpp)、[SceneDocumentRead.cpp](../../../../Editor/Session/SceneDocumentRead.cpp) 共 7 件实现与接口，以及[采样说明](../../../../Docs/Build.md#runtime-benchmark)、交接、迭代入口、计划与 tasks。已逐行对照 B1 的 41 行注释增量。相对 HEAD 的[暂存差异](../../../../build/I02-D02-T04/A2/staged.patch)为空，[未暂存差异](../../../../build/I02-D02-T04/A2/working.patch)共 23 件，未跟踪 7 件仍只含本 change。未产生新产品或构建源文件。
- **复核入口**　补注释前从仓库根运行 `python -X utf8 -B build/I02-D02-T04/A2/verify.py`，核对[清单](../../../../build/I02-D02-T04/A2/candidate.json)与[复验结果](../../../../build/I02-D02-T04/A2/verified.log)。产品摘要沿用 A1 算法。所有检查材料在 `build/I02-D02-T04/A2/`。复跑请用独立输出保留原件。VS 2022 x64、C++20、静态 CRT、[Release 构建](../../../../build/I02-D02-T04/A2/release2.log)和[独立安装](../../../../build/I02-D02-T04/A2/install.log)。开发与安装 EXE 的 SHA-256 同为 `88e7a23c4a2890771feebca1c6245062afd47312ab9a5fa5b88b45b449526413`。首次构建读到补丁中断时的重复声明，已清理并重编，未采用中间结果。
- **回放方法**　从仓库根用 [check/compile.ps1](../../../../build/I02-D02-T04/A2/check/compile.ps1) 编译下方同名探针，参数为逗号分隔的程序名，工作目录切至 `A2/check/` 执行，临时工程、用户设置和场景与正式项目隔离。原序列对照 [B1 回调](../../../../build/I02-D02-T04/B1/callback.cpp)、[排队](../../../../build/I02-D02-T04/B1/queued.cpp)和[文件边界](../../../../build/I02-D02-T04/B1/fileprobe.cpp)，仅调整接入路径与 CRT。按 `python -X utf8 -B build/I02-D02-T04/A2/native.py <新目录名>` 复跑固定采样。脚本按成功取 `fixed`、拒绝取 `lastObserved`，最初只取后者导致检查在首个正例中断，以下采用完整重跑。未沿用 A1 对降档采样成功的判定。
- **范围与限制**　九组探针共 1704 次断言，含循环中的帧状态检查。另有两端 20 次固定采样及 OpenGL 实窗。单机 RTX 4080 Laptop GPU、Forward、缩放 1，窗口 1280 × 720。未测其它设备、Debug、全路径、跨 DPI 或 GPU 故障注入，未人为制造错误过滤器的 GPU 回执。原七组跨端图像对照保留为 A1 历史，A2 未重拍该矩阵。内置字库缺字的界面限制见 CR-003。无性能结论。

<a id="b2"></a>
### B2 · 2027-01-01 独立复核，退回 A

- **输入**　当前仍为 I02-D02-T04，前置和 change 未变。补注释前重跑 A2 的 `verify.py`，[核验](../../../../build/I02-D02-T04/B2/intake.log)分支、HEAD、暂存 0、未暂存 23、未跟踪 7，30 件工作区输入、844 件登记产物和 166 件证据均匹配。A2 清单 SHA-256 为 `0c150fa0318c0f354f2bfbb55e0c733b319e30e641f617d6893c6ee78a875bd7`。另对照 B1 至 A2 增量和 HEAD，保留 A1、B1 记录。A2 开发与安装程序同为上列 `88e7a23c…6413`。
- **实跑**　从仓库根用 [B2 编译入口](../../../../build/I02-D02-T04/B2/compile.ps1) 加参数 `'callback,queued,late,edges,mixed,pair,fileprobe,keys'`，链接 A2 静态库，VS 2022 x64 Release、C++20、`/O2 /MT /DNDEBUG`。切入 `build/I02-D02-T04/B2/` 运行同名程序。各次独立复制项目，隐藏编辑器固定焦点与 1280 × 720 布局，ImGui 分帧消费开启。窗口消息只投递给探针自己的 HWND。输入探针末尾 PASS 表示对照和清理断言执行完毕，是否误写或漏写看各轮状态。另用 [native.py](../../../../build/I02-D02-T04/B2/native.py) 在隔离项目跑两端各 11 次，沿用 B1 预热 3、采样 3、同步 1。复跑请另用同级空目录并按候选更新路径，保留原回执。
- **复用与限制**　核对 A2 失焦、切页、序号回绕和非文档操作回执，复看其 OpenGL [票据 282](../../../../build/I02-D02-T04/A2/Window/editor.png)、[失败详情](../../../../build/I02-D02-T04/A2/Window/detail.png)、[关闭](../../../../build/I02-D02-T04/A2/Window/off.png)和[撤销 658](../../../../build/I02-D02-T04/A2/Window/undo.png)。B1 的投影和接触像素对照保留为原版证据。B2 未重拍实窗，未测自然触发频率、其它 GPU、跨 DPI、Debug、全渲染路径或故障注入。无性能结论。
- **留存**　[97 项探针、输入和回执](../../../../build/I02-D02-T04/B2/observations.json)及[复核脚本](../../../../build/I02-D02-T04/B2/check.py)校验逐轮状态、报告与文件摘要、链接及勾选归属。B2 的 `review-inputs.json` 记录本次退回时的工作区。A2 原清单仍对应补注释前，未生成签收版本。

<a id="a3"></a>
### A3 · 2027-01-01 复核后整改，待 B 复核

- **范围与基准**　复核[任务与前置](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t04)及[活动 change](tasks.md#a3)，只处理 [CR-001](#cr-001) 的两条反例。更改前重跑 B2 的 `check.py`，[回读](../../../../build/I02-D02-T04/A3/intake.log)匹配 A2 的 30 件工作区输入、844 件构建产物、166 件证据与 B2 的 97 项记录。[退回清单](../../../../build/I02-D02-T04/B2/review-inputs.json)的 SHA-256 为 `41714b607cd683df0fd9b935862be15efc8b65976c201619244b2454f73f0467`。A3 保留原各轮记录和 B1、B2 新增的 41、14 行注释，补充按来源隔离的说明。CR-002 和 CR-003 的采样、解析及文件事务代码与 B2 相同，保留两项复核通过的记录。
- **候选与消费者**　[相对 B2 的增量](../../../../build/I02-D02-T04/A3/changes.diff)涉及 [ActivationInput.hpp](../../../../Editor/ImGui/ActivationInput.hpp)、[GlfwPlatform.cpp](../../../../Editor/ImGui/GlfwPlatform.cpp)、[PanelUi.hpp](../../../../Editor/Panels/PanelUi.hpp) / [.cpp](../../../../Editor/Panels/PanelUi.cpp)、[Workspace.cpp](../../../../Editor/Panels/Workspace.cpp)，另有本单及 tasks。沿 [EditorSession](../../../../Editor/Session/EditorSession.cpp) 的文件结算、输入快照到阴影控件和编辑历史核对。文件、目录和资产确认仍按原交换时间与排队数判断。相对 HEAD [暂存](../../../../build/I02-D02-T04/A3/staged.patch)为空，[未暂存](../../../../build/I02-D02-T04/A3/working.patch) 25 件，未跟踪 7 件仅本 change。补注释前在仓库根运行 `python -X utf8 -B build/I02-D02-T04/A3/verify.py` 核对[候选清单](../../../../build/I02-D02-T04/A3/candidate.json)和[复验回执](../../../../build/I02-D02-T04/A3/verified.log)。
- **构建与回放**　以下入口相对 `build/I02-D02-T04/A3/`。VS 2022 x64，C++20 静态 CRT。沙箱内首轮 MSBuild 工作进程连接停滞，停止该次自启构建后在沙箱外[重试依赖](../../../../build/I02-D02-T04/A3/deps2.log)。[Release](../../../../build/I02-D02-T04/A3/release3.log) 与[独立安装](../../../../build/I02-D02-T04/A3/install.log)的 EXE 同为 `b2026ce21bc7835ee8a90dc5e181b9782835d46a562e54fd51e1a6a3035c1e11`。复跑用独立目录保留原件。从仓库根给 [check/compile.ps1](../../../../build/I02-D02-T04/A3/check/compile.ps1) 传 `'callback,queued,late,edges,mixed,pair,adjacent,inputs,other,consecutive,nav,atthaw'`，[编译](../../../../build/I02-D02-T04/A3/r3-build.log)后在 `check/` 逐个启动同名程序。12 组共 2766 次断言，含帧循环。另核对每轮请求、版本及历史。首次 [late](../../../../build/I02-D02-T04/A3/r3-late.log) 和 [nav](../../../../build/I02-D02-T04/A3/r3-nav.log) 在注入前轮询包非空，未计入，用相同二进制重跑。
- **实窗**　[操作序列](../../../../build/I02-D02-T04/A3/actions.json)和[运行记录](../../../../build/I02-D02-T04/A3/Window/actions.json)由 [window.py](../../../../build/I02-D02-T04/A3/window.py) 在隔离项目执行。OpenGL Forward，1280 × 720，96 DPI。[首次打开](../../../../build/I02-D02-T04/A3/Window/ready.png)和[同名重开](../../../../build/I02-D02-T04/A3/Window/reopened.png)均无星号，PCF 请求 1024，4 MiB 实得 512 四层，接触 High。[单击关闭](../../../../build/I02-D02-T04/A3/Window/off.png)出现星号，投影消失，接触请求仍为 High、实得 Off。[撤销](../../../../build/I02-D02-T04/A3/Window/undo.png)、[重做](../../../../build/I02-D02-T04/A3/Window/redo.png)、[再撤销](../../../../build/I02-D02-T04/A3/Window/clean.png)时勾选、投影、星号与接触结果一致。文件字节未变，退出 0。
- **限制与复核重点**　仅单机 Windows x64 Release。迟到次序由隐藏窗口向自有 HWND 投递消息，固定焦点和布局，未测自然发生频率。相同输入来源仍有积压时，交接刻度内无法区分先后的按下按旧输入隔离。请 B 重点检查同刻度边界、跨帧事件与局部输入恢复。未测其它设备、跨 DPI、Debug 或全部渲染路径，未重跑 B2 的双后端采样矩阵。不作性能结论。

<a id="b3"></a>
### B3 · 2027-01-01 独立复核，退回 A

- **版本**　当前为 I02-D02-T04，前置 T03 和 change 未变。补注释前两次运行 A3 的 `verify.py`，[核对](../../../../build/I02-D02-T04/B3/intake.log)基准、暂存 0、未暂存 25、未跟踪 7、32 件工作区输入、846 件登记产物及 115 件证据。A3 清单 SHA-256 为 `2ba21c0e5a988df6e555fdfb368e2fa07fefa875be1dedeaa7ec2283b26d5eb7`。与 B2 退回清单逐项比对，产品差异限于 A3 列明的 5 件输入处理文件。前两轮证据完整。
- **输入实跑**　从仓库根运行 [compile.ps1](../../../../build/I02-D02-T04/B3/compile.ps1) 加参数 `'callback,queued,late,edges,mixed,pair,drained,longpress,combo,keys'`，在 `build/I02-D02-T04/B3/` 运行同名程序。链接 A3 开发库，VS 2022 x64 Release、C++20、`/O2 /MT /DNDEBUG`。每次使用隔离副本，1280 × 720 隐藏编辑器固定焦点，保留 ImGui 分帧消费，Win32 消息仅投递给自有窗口。探针 PASS 表示观测和对照断言执行完成，漏写按各轮的 `submitted`、`active` 和 `popup` 判断。
- **已通过项回归**　[CR-002](#cr-002) 用 [native.py](../../../../build/I02-D02-T04/B3/native.py) 对照 B2 场景字节，以 A3 开发 OpenGL 4.6 间隔 1、安装 Vulkan FIFO 分别跑 11 次。RTX 4080 Laptop GPU，LUID 88455，Forward，缩放 1，预热和采样各 3。[14 次合格、8 次预期拒绝](../../../../build/I02-D02-T04/B3/native.log)，含 6 次降档与 2 次 High 无主组，拒绝均零预热、零样本，全部正常关闭。[CR-003](#cr-003) 重编 [keys.cpp](../../../../build/I02-D02-T04/B3/keys.cpp)，[236 次断言](../../../../build/I02-D02-T04/B3/keys.log)通过。2080 个 Q 仍保留字段、拒因及文件名，223 字节。复查多字节边界、重复、数值拒绝、保存点和旧 v1 重置。保留两项 B2 结论。
- **复用与限制**　核对 A3 的导航、滚轮、切页、取消和非文档控件回执。复看[实窗序列](../../../../build/I02-D02-T04/A3/Window/actions.json)及六张原图，打开和重开分别为受光 162、231，关闭和重做时出现星号且接触中性，撤销 266、297 恢复投影和 High。B3 未重拍实窗。下述时序由探针控制，未测自然发生概率、实际桌面可见时刻、其它设备、跨 DPI 或 Debug。无性能结论。
- **留存**　[101 项输入与回执](../../../../build/I02-D02-T04/B3/observations.json)和[核验脚本](../../../../build/I02-D02-T04/B3/check.py)供复查。B3 的 `review-inputs.json` 为退回时的工作区记录。复跑请在本 T 独立目录换用本次候选路径，保留原件。

<a id="a4"></a>
### A4 · 2027-01-02 复核后整改，待 B 复核

- **输入与范围**　[当前 T04 和前置](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t04)与[活动 change](tasks.md#a4)一致。修改前重跑 [B3 检查](../../../../build/I02-D02-T04/B3/check.py)，[核验](../../../../build/I02-D02-T04/A4/intake.log) A3 的 32 件工作区输入、846 件产物、115 件证据及 B3 的 101 项回执。[B3 退回清单](../../../../build/I02-D02-T04/B3/review-inputs.json) SHA-256 为 `82515d247bc3b7b175814ef671a6865aa96f2ef5d6139f1c5e441fd13ac3848f`。只整改 [CR-001](#cr-001)。保留 B3 工作区的注释和各轮原件。CR-002 与 CR-003 对应的采样、解析及文档事务均未修改，保持 B 的通过记录。
- **候选与检查入口**　[相对 B3 的差异](../../../../build/I02-D02-T04/A4/changes.diff)仅含 [ActivationInput.hpp](../../../../Editor/ImGui/ActivationInput.hpp)、[GlfwPlatform.hpp](../../../../Editor/ImGui/GlfwPlatform.hpp) / [.cpp](../../../../Editor/ImGui/GlfwPlatform.cpp)、[PanelUi.hpp](../../../../Editor/Panels/PanelUi.hpp) / [.cpp](../../../../Editor/Panels/PanelUi.cpp)、本单与 tasks。相对 HEAD [暂存](../../../../build/I02-D02-T04/A4/staged.patch)为空，[未暂存](../../../../build/I02-D02-T04/A4/working.patch) 26 件，未跟踪 7 件均为本 change。补注释前从仓库根运行 `python -X utf8 -B build/I02-D02-T04/A4/verify.py`，核对[清单](../../../../build/I02-D02-T04/A4/candidate.json)、[回读](../../../../build/I02-D02-T04/A4/verified.log)和原始回执。
- **构建和重放**　以下相对 `build/I02-D02-T04/A4/`。VS 2022 x64、C++20 静态 CRT，[Release](../../../../build/I02-D02-T04/A4/release.log) 与[独立安装](../../../../build/I02-D02-T04/A4/install.log) EXE 同为 `8816038febf1a29241782bf43b0c71ffde6a08de8918aeab463855d1264a069d`。复跑请用独立输出并保留原件。从仓库根给 [check/compile.ps1](../../../../build/I02-D02-T04/A4/check/compile.ps1) 传 `'drained,longpress,combo,postpoll,navdrain,callback,queued,late,edges,mixed,pair,adjacent,inputs,other,consecutive,nav,atthaw'`，[编译](../../../../build/I02-D02-T04/A4/r1-build.log)后切至 `check/` 启动同名程序。17 组共 4839 次断言，含帧循环。逐组另查时钟、消息次序、请求、版本和撤销。长按取 r3，其余取 r1，重跑不重复计数。
- **实窗**　[操作](../../../../build/I02-D02-T04/A4/actions4.json)及[运行记录](../../../../build/I02-D02-T04/A4/Window/actions.json)对应 [window.py](../../../../build/I02-D02-T04/A4/window.py) 的 OpenGL 隔离项目，1280 × 720，96 DPI。[打开](../../../../build/I02-D02-T04/A4/Window/ready.png)、[同名重开](../../../../build/I02-D02-T04/A4/Window/reopened.png)无星号。[过滤](../../../../build/I02-D02-T04/A4/Window/filter.png)可选 Hard 和 PCF 3x3，[分辨率](../../../../build/I02-D02-T04/A4/Window/resolution.png)可选 1024、512、256，Esc 收起不写入。[关闭](../../../../build/I02-D02-T04/A4/Window/off.png)与[重做](../../../../build/I02-D02-T04/A4/Window/redo.png)出现星号、投影消失、接触请求 High 实得 Off。[撤销 270](../../../../build/I02-D02-T04/A4/Window/undo.png)和[再次撤销 302](../../../../build/I02-D02-T04/A4/Window/clean.png)恢复 512 四层、投影和 High，星号清除。文件字节不变，退出 0。
- **固定布局与限制**　固定布局不安装交互回调。[native.py](../../../../build/I02-D02-T04/A4/native.py)复用 B3 同字节场景，[实跑](../../../../build/I02-D02-T04/A4/native.log)开发 OpenGL 和安装 Vulkan 各两次。ForwardReference 各 3 次预热、3 次采样，short 均因请求 1024 实得 512 拒绝，零预热、零样本，四次均正常关闭。单机 Windows x64 Release、RTX 4080 Laptop GPU、Forward。隐藏窗口以自有 HWND 和受控时序验证，未测自然触发概率、真实桌面呈现时点、跨 DPI、Debug 或其它设备。未重跑全部采样矩阵和长键套件，不作性能结论。

<a id="b4"></a>
### B4 · 2027-01-02 独立复核，退回 A

- **候选**　仍为 I02-D02-T04，前置 T03 和 change 未变。补注释前两次运行 A4 的 `verify.py`，[核对](../../../../build/I02-D02-T04/B4/intake.log)基准、暂存 0、未暂存 26、未跟踪 7。33 件工作区输入、846 件登记产物和 148 件证据均匹配。A4 清单 SHA-256 为 `b675a3e32a6de174c7a5958b9e453d759b9d6412e70508694c857e906410d071`。相对 B3，产品仅改动上述 5 件输入处理文件。A1 至 B3 原证据保留。
- **复验配置**　VS 2022 x64 Release、C++20、`/O2 /MT /DNDEBUG`，链接 A4 开发库。从仓库根给 [compile.ps1](../../../../build/I02-D02-T04/B4/compile.ps1) 传 `'drained,longpress,combo,callback,queued,late,edges,mixed,pair,keys,waitsplit,twopumps'`，进入 `build/I02-D02-T04/B4/` 运行同名程序。首版 twopumps 探针引用了两个未声明变量，修正探针后[重新编译](../../../../build/I02-D02-T04/B4/compile-twopumps2.log)。各次用独立副本。隐藏编辑器固定焦点与 1280 × 720 布局，消息只投递给自有窗口。输入探针 PASS 表示对照和状态断言执行完毕，按各模式的 `active`、`submitted`、`popup` 判定编辑结果。
- **已通过项**　[CR-002](#cr-002) 以 [native.py](../../../../build/I02-D02-T04/B4/native.py) 核对 B3 同字节场景及 A4 程序。RTX 4080 Laptop GPU、LUID 88455、Forward、缩放 1，开发 OpenGL 4.6 间隔 1、安装 Vulkan FIFO。[22 次实跑](../../../../build/I02-D02-T04/B4/native.log)中 14 次合格，6 次降档、2 次 High 无主组均拒绝，零预热、零样本，全部正常关闭。[CR-003](#cr-003) 重编 [keys.cpp](../../../../build/I02-D02-T04/B4/keys.cpp)，[236 次断言](../../../../build/I02-D02-T04/B4/keys.log)通过，2080 个 Q 仍得到含字段、拒因和文件名的 223 字节消息，另查 UTF-8、重复、数值和文档事务。两项保持通过。
- **复用与限制**　复核 A4 等待后发布、导航、滚轮、失焦和取消操作的回执。复看[重开 194](../../../../build/I02-D02-T04/A4/Window/reopened.png)、[过滤](../../../../build/I02-D02-T04/A4/Window/filter.png)、[分辨率](../../../../build/I02-D02-T04/A4/Window/resolution.png)、[关闭](../../../../build/I02-D02-T04/A4/Window/off.png)与[再撤销 302](../../../../build/I02-D02-T04/A4/Window/clean.png)，星号、投影和接触结果吻合。B4 未重拍实窗，未测反例的自然发生率、桌面实际呈现时刻、跨 DPI、其它设备或 Debug。无性能结论。
- **留存**　[108 项输入与回执](../../../../build/I02-D02-T04/B4/observations.json)及[核验脚本](../../../../build/I02-D02-T04/B4/check.py)保留本轮逐例状态。B4 的 `review-inputs.json` 记录退回时的工作区。复跑用本 T 下的独立输出并更新候选路径。

<a id="a5"></a>
### A5 · 2027-01-02 复核后整改，待 B 复核

- **范围和输入**　[当前任务及前置](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t04)、[change](tasks.md#a5)与 B4 一致。更改前重跑 [B4 检查](../../../../build/I02-D02-T04/B4/check.py)，[核验](../../../../build/I02-D02-T04/A5/intake.log) A4 的 33 件工作区输入、846 件产物和 148 件证据，以及 B4 的 108 项记录。[退回清单](../../../../build/I02-D02-T04/B4/review-inputs.json) SHA-256 为 `e019ac2f1fddde3b5dbcfa52e2ca1a3e76a35a97ecf8f931b9df7c9f04d0bcea`。只处理 [CR-001](#cr-001)。保留 B4 注释及历史原件。CR-002、CR-003 的固定质量判定、文件解析及文档事务代码未变，保留 B 的通过记录。
- **候选**　[相对 B4 的改动](../../../../build/I02-D02-T04/A5/changes.diff)为 4 件 Platform 文件、5 件 Editor 文件、本单与 tasks。新增审查范围为 [DeviceHostInternal.hpp](../../../../Platform/DeviceHostInternal.hpp)、[GlfwInput.cpp](../../../../Platform/GlfwInput.cpp)、[GlfwAccess.hpp](../../../../Platform/GlfwAccess.hpp)、[DeviceHost.cpp](../../../../Platform/DeviceHost.cpp)。相对 HEAD [暂存差异](../../../../build/I02-D02-T04/A5/staged.patch)为空，[未暂存差异](../../../../build/I02-D02-T04/A5/working.patch) 30 件，未跟踪 7 件仍仅本 change。补注释前在仓库根运行 `python -X utf8 -B build/I02-D02-T04/A5/verify.py` 核对[候选清单](../../../../build/I02-D02-T04/A5/candidate.json)和[回读记录](../../../../build/I02-D02-T04/A5/verified.log)。
- **回放**　以下相对 `build/I02-D02-T04/A5/`。VS 2022 x64、C++20、静态 CRT，[Release](../../../../build/I02-D02-T04/A5/release.log) 和[独立安装](../../../../build/I02-D02-T04/A5/install.log)的 EXE SHA-256 同为 `ee197a3d54f854295d91a4d254d0ad4c4212182884f80359df3ad5e10982b4b3`。从仓库根给 [check/compile.ps1](../../../../build/I02-D02-T04/A5/check/compile.ps1) 传 `'waitsplit,twopumps,waitagain,waitkeys,waitlimit,drained,longpress,combo,postpoll,navdrain,callback,queued,late,edges,mixed,pair,adjacent,inputs,other,consecutive,nav,atthaw'`，切到 `check/` 逐个运行[编译](../../../../build/I02-D02-T04/A5/r1-build.log)出的同名程序。复跑用独立输出保留原件。22 组共 6845 次断言，含帧循环。按每组一份结果统计，longpress、postpoll 取 r2，其余取 r1。另查逐次时间、边沿和历史。
- **实窗和固定布局**　[操作序列](../../../../build/I02-D02-T04/A5/actions4.json)及[记录](../../../../build/I02-D02-T04/A5/Window/actions.json)来自 OpenGL 1280 × 720、96 DPI 隔离项目。[打开 124](../../../../build/I02-D02-T04/A5/Window/ready.png)与[重开 193](../../../../build/I02-D02-T04/A5/Window/reopened.png)无星号，[过滤](../../../../build/I02-D02-T04/A5/Window/filter.png)和[分辨率](../../../../build/I02-D02-T04/A5/Window/resolution.png)菜单可展开并取消。[关闭](../../../../build/I02-D02-T04/A5/Window/off.png)、[重做](../../../../build/I02-D02-T04/A5/Window/redo.png)有星号、投影消失、接触实得 Off。[撤销 269](../../../../build/I02-D02-T04/A5/Window/undo.png)和[再撤销 301](../../../../build/I02-D02-T04/A5/Window/clean.png)恢复 512 四层、投影和 High，星号清除。文件字节未变，退出 0。[固定布局](../../../../build/I02-D02-T04/A5/native.py)用 B4 同字节场景，[开发 OpenGL 与安装 Vulkan](../../../../build/I02-D02-T04/A5/native.log)的 ForwardReference 各完成三次预热和三次采样，short 均因 1024 降到 512 在预热前拒绝，四次正常关闭。
- **限制**　单机 Windows x64 Release、RTX 4080 Laptop GPU、Forward。输入时序由探针向自有隐藏窗口投递消息，另用实窗观察正常操作。未测自然发生率、桌面实际呈现时点、其它设备、跨 DPI 或 Debug，未重跑 B4 全部采样矩阵与长键套件。同一次原生派发中，同来源积压且同刻度仍无法判断先后时保留原隔离。无性能结论。

<a id="b5"></a>
### B5 · 2027-01-02 独立复核 A5

- **基准与差异**　[前置 T03](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t03) 已归档，当前仍为 I02-D02-T04。补注释前两次运行 A5 的 `verify.py`。[复验](../../../../build/I02-D02-T04/B5/intake.log)匹配分支、HEAD、暂存 0、未暂存 30、未跟踪 7、37 件工作区输入、847 件登记产物、165 件证据。A5 清单 SHA-256 为 `75363eb68d6efc0aec28fe64711e768af20f78a4dd6e2f3b2bb406f29ceb8c20`。对照 B4 退回清单和 HEAD，产品只改动上述 9 件 Editor 与 Platform 文件。保留 A1 至 B4 原始回执。
- **本轮实跑**　Windows x64、VS 2022、C++20、Release、`/O2 /MT /DNDEBUG`，链接 A5 开发库。在仓库根给 [compile.ps1](../../../../build/I02-D02-T04/B5/compile.ps1) 传 `'waitsplit,twopumps,drained,longpress,combo,callback,queued,late,edges,mixed,pair,keys,hostedge,waitlimit,rollmenu,vkwaitsplit,vktwopumps'`。切到 `build/I02-D02-T04/B5/` 执行同名程序。隐藏编辑器固定 1280 × 720 布局及焦点，保留 ImGui 分帧消费，消息只投递给探针自己的窗口。实测以各轮宿主边沿、控件命中、请求、两代和历史判定。GPU 采样另用 [native.py](../../../../build/I02-D02-T04/B5/native.py)。复跑请另用同级独立目录保留原件。
- **宿主与失败回归**　[独立宿主探针](../../../../build/I02-D02-T04/B5/hostedge.cpp)在[两端](../../../../build/I02-D02-T04/B5/hostedge.log)核对 NaN、错误线程和回调内重入均拒绝。两次等待和一次轮询中的字符回调读到发布序号 1、1、1，等待完成数 0、1、2，原借用内容不变。下一批以序号 2 顺序发布 ABC 一次。向容量 4096 的队列投入 4097 个字符，等待报溢出，计数仍为 2，旧批次可读，后续轮询保持首错且无部分发布，关闭重建后计数从零开始。另重编 [waitlimit](../../../../build/I02-D02-T04/B5/waitlimit.cpp)，[两端](../../../../build/I02-D02-T04/B5/waitlimit.log)均在隔离宿主的计数上界拒绝回绕、锁存错误并正常关闭。对照[窗口输入合同](../../../specs/window-input/spec.md)。
- **实窗与画面复用**　核对 A5 实窗操作、程序及场景摘要，复看八张原图。用 [rgb.py](../../../../build/I02-D02-T04/B5/rgb.py) 按原坐标读 602 × 451 有效区。[逐通道结果](../../../../build/I02-D02-T04/B5/rgb.log)中，重开 193、两次菜单及撤销 269、301 与打开 124 的最大差为 0，重做与关闭相同。关闭前后共 22144 个通道改变。y=408 时投影内 x=428 从 (1,1,1) 变为 (26,26,26)，外部 x=350 未变，接触位置 x=595 从 (0,0,0) 变为 (25,25,26)。打开与重开仍请求 1024，4 MiB 下实得 PCF 512 四层，接触 High。关闭后有星号，High 保留、实得 Off。按 B1 的单独开关和跨端样点区分作用来源。
- **范围与限制**　沿用前轮对旧 v1、版本上界、保存授权、逐灯分配、诊断及跨端画面的有效证据。相关发布、存储、着色和逐灯路径本轮未变，输入消费与固定布局已重验。B5 未重拍实窗或整套跨端图像。单机 RTX 4080 Laptop GPU、Forward、缩放 1，未测自然发生率、桌面呈现时点、跨 DPI、其它设备、Debug、全部路径或 GPU 失效。没有性能结论。同次原生派发中同一来源已有积压且同刻度仍无法确定先后时，保守隔离该按下。等待或轮询已经返回、可区分先后的情况见 [CR-001](#cr-001)。
- **留存**　[130 项 B5 输入与回执](../../../../build/I02-D02-T04/B5/observations.json)及[核验脚本](../../../../build/I02-D02-T04/B5/check.py)记录本轮状态。先前各轮结论按当时版本保留，当前处置见[双项签收](#b5-signoff)。

<a id="问题与整改"></a>
## 审查发现与整改

首审位置按补注释后的 B1 工作区，B2 复核位置按本轮补注释后的工作区。沿原编号保留各轮依据及回执。

<a id="cr-001"></a>
### CR-001 [P2] Open 冻结期间排队的点击会修改恢复后的普通阴影

- **位置与依据**　[EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp) 275–310、1238、1524–1537，[Workspace.cpp](../../../../Editor/Panels/Workspace.cpp) 156–190、2096–2101、2120 起。[输入规格](../../../specs/editor-session-input/spec.md) 的 `Retire an old interaction before the target is replaced` 与[字段事务设计](design.md#edit)要求旧按下和释放不能在恢复后提交。
- **触发与结果**　在 1280 × 720 的 `Render > Shadows`，开关关闭，同名 Open 冻结后，在 (885,219) 同批送入向上滚轮及主键按下、松开。ImGui 分批处理，旧布局结束仍排着两个按钮事件。安装后不再输入，Scene 2 换到 3，队列从 2 降到 0，开关自行变为开，文档代 3 → 4，阴影代 2 → 3，出现星号且可撤销。[GLFW 回调探针](../../../../build/I02-D02-T04/B1/callback.cpp)的 [CASE 0、2](../../../../build/I02-D02-T04/B1/callback.log) 分别覆盖队列积压及宿主轮询后、布局前安装。只有旧释放的 CASE 1 没有误写。[另一路受控输入](../../../../build/I02-D02-T04/B1/queued.cpp)在[取消 Open 后](../../../../build/I02-D02-T04/B1/queued.log)也误改原文档。
- **原因与影响**　[主循环](../../../../Runtime/Main.cpp) 先轮询，再结算文件，最后布局。正文 ID 换代可以隔离已激活的控件，尚未派发的按下却会在新布局首次命中，并携带新 Scene 身份通过 `EditMainView`。用户没有重新确认，后续保存也会带入这笔修改。
- **修正与复验**　按输入发起时的编辑资格隔离冻结期和换文档前的待派发输入，兼顾当前轮询和 ImGui 积压。重放成功、取消、失败、仅旧释放和切页，核对请求、两个版本、星号、Undo/Redo 均无额外变化。恢复后的新点击只提交一次，并保留正常文件取消和其它非文档交互。
- [x] A 已整改并自检
- **A2 修正与自检**　确认旧按下尚未取得控件 ID，先前只更新正文 ID 无法阻止首次命中。现在在文档冻结、安装、恢复及同步取消时更新资格，切换页面和只读布局同时记录已排队事件的原序号范围。只在[阴影区](../../../../Editor/Panels/Workspace.cpp)绘制前核对[本轮实际消费的旧按下](../../../../Editor/Panels/PanelUi.cpp)，不清除共享队列、滚轮或其它控件的操作。
- **回归**　[GLFW 3 组](../../../../build/I02-D02-T04/A2/r1-callback.log)和[排队 4 组](../../../../build/I02-D02-T04/A2/r1-queued.log)逐轮核对，无隐式变更或补偿撤销。CASE 0 安装后从队列 2 到 0，开关保持关，文档代 3、阴影代 2、无星号。[相邻输入](../../../../build/I02-D02-T04/A2/r1-adjacent.log)覆盖坏文件、同步取消、序号跨零、切页、旧释放紧接新点击及历史，恢复后每次新编辑两代各增一。[文件取消与非文档点击](../../../../build/I02-D02-T04/A2/r6-other.log)从详情明确选 Scene，再按实际内容区命中 Cancel file。首轮坐标未命中不计。另查[失焦、换文档及手势](../../../../build/I02-D02-T04/A2/r1-inputs.log)。
- [x] B 已复核通过
- **B2 原例**　[回调三组](../../../../build/I02-D02-T04/B2/callback.log)与[排队四组](../../../../build/I02-D02-T04/B2/queued.log)均已修正。旧按下已经进 ImGui 时，成功安装、取消、仅旧释放及轮询后同轮安装都未多写，后续点击及撤销正常。
- **B2 反例一，迟到误写**　[窗口探针](../../../../build/I02-D02-T04/B2/late.cpp) [TIMING 1](../../../../build/I02-D02-T04/B2/late.log)。在原坐标 (885,219) 同名 Open，Validating 时先取空轮询包，再向自有窗口投递完整主键点击。用 `PeekMessageW` 确认按下已排队且冻结仍在，ImGui 队列为空。延迟 40 ms 后用旧包结算安装，Scene 3 → 4，开关仍关。未再输入，下一轮才派发两条按钮边沿，开关变开，文档代 3 → 4，阴影代 2 → 3，出现星号，可撤销。TIMING 0 在轮询前投递被正确拦截，TIMING 2 恢复后新点击正常。
- **相邻路径**　[同坐标复验](../../../../build/I02-D02-T04/B2/edges.cpp)逐边沿断言实际宿主坐标。[模式 0–3](../../../../build/I02-D02-T04/B2/edges.log)分别为冻结时按下且安装后才释放、取消 Open、坏文件退回、成功换入。四组均有 `STALE WRITE`，误写各增加一笔可撤销编辑。随后新点击均只改一次。先期跨轮释放落在别处、轮询有额外消息的尝试不计，采用排空无关消息且核对坐标的结果。
- **B2 反例二，新点击丢失**　[原生键鼠](../../../../build/I02-D02-T04/B2/pair.cpp) [MIXED 1](../../../../build/I02-D02-T04/B2/pair.log) 在冻结末轮送入空格按、松、按，首次可写布局消费旧释放。恢复后再等待 45 ms 才点击同一开关。旧空格按下 23 和新主键按下 26 同帧消费，释放 27 后请求未变，文档代 7、阴影代 6。无第二次空格或把它移到恢复后，点击均提交一次。另一路 [ImGui 与 GLFW 回调](../../../../build/I02-D02-T04/B2/mixed.cpp) 的[三组变化](../../../../build/I02-D02-T04/B2/mixed.log)同为 1、0、1。
- **定位与退回要求**　[主循环](../../../../Runtime/Main.cpp) 403、447、500 之间存在轮询后仍冻结的区间。[会话](../../../../Editor/Session/EditorSession.cpp) 275–284、826–839、943 和[工作区](../../../../Editor/Panels/Workspace.cpp) 2098–2104、2372–2376 只记下已入 ImGui 的序号。[PanelUi](../../../../Editor/Panels/PanelUi.cpp) 40–67 无法识别晚到的原生按下。[GLFW](../../../../Editor/ImGui/GlfwPlatform.cpp) 321–327、366–391 已记录消息时间，会话 1255 行的快照将其交给面板。另一方面，工作区 2060–2062 用一个布尔值禁用本轮整组控件，旧键也挡住新鼠标。两例均违反原输入规格，仍属 **CR-001 P2，退回 A**。按输入发起时的资格隔离迟到按下，保留同帧独立新点击。复跑上述对照，旧输入不得改变请求、两代、保存点或历史，新点击只提交一次且可撤销重做。保留切页、失焦、滚轮与文件取消回归。

- **A3 判断与修正**　两例均成立。用 B2 程序在新副本复现[四种误写](../../../../build/I02-D02-T04/A3/original-edges.log)与[新点击 1、0、1](../../../../build/I02-D02-T04/A3/original-pair.log)。文档或页面交接时分开记录仍在窗口队列的键鼠输入时间边界。GLFW 派发后按具体 ImGui 序号追踪迟到按下，跨帧仍有效。普通阴影、诊断和接触控件绘制期间分别隔离旧主键与旧导航激活，离开后恢复原输入归属，不清空队列。早期只按投递消息大类判断会误拦[直接回调](../../../../build/I02-D02-T04/A3/r1-mixed.log)及[同刻度新点击](../../../../build/I02-D02-T04/A3/r1-atthaw.log)，已改为逐类查看待派发的按下。
- **A3 原例回归**　[GLFW 回调](../../../../build/I02-D02-T04/A3/r3-callback.log)和[已入队](../../../../build/I02-D02-T04/A3/r3-queued.log)七组均无额外编辑。[迟到 TIMING 1](../../../../build/I02-D02-T04/A3/r4-late.log)在 Scene 3 → 4 后才交付旧点击，文档代 3、阴影代 2、开关关、无星号。[四种边沿](../../../../build/I02-D02-T04/A3/r3-edges.log)逐个核对坐标，跨轮释放、取消、坏文件及成功安装均无误写，随后各一次新点击可撤销。[原生键鼠](../../../../build/I02-D02-T04/A3/r3-pair.log)和[混合回调](../../../../build/I02-D02-T04/A3/r3-mixed.log)三组均为 1、1、1。MIXED 1 的旧空格 23 与新按下 26 同帧，释放 27 后两代从 7、6 变为 8、7。
- **A3 相邻回归**　[同批两次点击](../../../../build/I02-D02-T04/A3/r3-consecutive.log)含滚轮分帧，旧点击不改请求和历史，新点击只改一次，撤销、重做及再次撤销正确。[导航](../../../../build/I02-D02-T04/A3/r4-nav.log)在开关取得焦点后显式显示导航光标，核对空格、回车迟到及新键确认。[恢复当刻](../../../../build/I02-D02-T04/A3/r3-atthaw.log)有空消息或旧按键时新鼠标仍可提交。复跑[切页、序号回绕与同步取消](../../../../build/I02-D02-T04/A3/r3-adjacent.log)、[失焦与编辑合并](../../../../build/I02-D02-T04/A3/r3-inputs.log)、[取消文件与状态入口](../../../../build/I02-D02-T04/A3/r3-other.log)。仍待 B 复核本项。

- **B3 原例已通过**　[回调](../../../../build/I02-D02-T04/B3/callback.log)和[排队](../../../../build/I02-D02-T04/B3/queued.log)七组均无多写。[迟到点击](../../../../build/I02-D02-T04/B3/late.log)只在恢复后重新输入时提交，[四组边沿](../../../../build/I02-D02-T04/B3/edges.log)均拒绝旧按下，随后可编辑和撤销。混合输入的[原生消息](../../../../build/I02-D02-T04/B3/pair.log)与[直接回调](../../../../build/I02-D02-T04/B3/mixed.log)三组均为 1、1、1，旧空格 23 与新主键 26 同帧时点击已生效。
- **B3 剩余反例，P2 退回**　[原输入规格](../../../specs/editor-session-input/spec.md) 484、494 要求恢复后重新发起的合法操作只生效一次。[分开按下与释放](../../../../build/I02-D02-T04/B3/longpress.cpp)的 [CASE 1](../../../../build/I02-D02-T04/B3/longpress.log) 在同名 Open 的 Validating 阶段向 (885,219) 投递旧点击，时间 40657031。40657125 安装 Scene 4 后，处理完旧按下和释放，确认鼠标抬起、无活动控件、ImGui 队列为空。再完成一次空宿主轮询，检查窗口无待派发主键，随后才发起同坐标新按下。系统计数仍为 40657125。ImGui 收到按下，`held=1`，控件未激活，`active=0`。40657187 释放后开关仍关，文档代 9、阴影代 8、无星号。下次点击才切换到开，版本为 10、9。这里有空轮询证明两次操作的先后，不存在同批积压消息顺序不明的前提。
- **对照与影响**　[完整点击](../../../../build/I02-D02-T04/B3/drained.cpp)的[六组结果](../../../../build/I02-D02-T04/B3/drained.log)和分开释放的结果同为 1、0、1、0、0、1。前者三次同刻度漏写。后者还覆盖取消 Open 和将新按下延迟 40 ms 才派发。交接时无旧主键，或把新按下移至下一刻度，均能提交一次并撤销。另在[过滤和分辨率](../../../../build/I02-D02-T04/B3/combo.cpp)上核对，清空后同刻度的点击[均未展开菜单](../../../../build/I02-D02-T04/B3/combo.log)，下一刻度可展开。A3 的 [atthaw](../../../../build/I02-D02-T04/A3/r3-atthaw.log)交接时积压的是空消息或键盘，[consecutive](../../../../build/I02-D02-T04/A3/check/consecutive.cpp)等了 40 ms 才投递新点击，未覆盖本例。
- **定位与复验要求**　按 B3 补注释后行号，[PendingActivationTime](../../../../Editor/ImGui/GlfwPlatform.cpp) 344–361 在主键积压时返回交接刻度加一。[RetiredActivations](../../../../Editor/Panels/PanelUi.cpp) 40–108 只在目标变化时更新 `m_Pending`，清除旧事件后仍用这个下界分类后续轮询。新按下被纳入 `m_Late`，[ShadowActivationScope](../../../../Editor/Panels/Workspace.cpp) 2044–2077、2109–2113 临时锁住主键，合法点击丢失。请 A 沿 CR-001 区分同批先后不明与已有排空证据的后续输入。后者在同一刻度也应命中一次。复跑上述三组探针，核对新旧按下时间、空轮询、开关两代各增一、撤销重做及两个菜单的展开。保留旧按下拒绝和同帧独立键鼠回归，避免放行真正迟到的旧操作。

- **A4 判断**　B3 反例成立。在 A4 新副本运行 B3 原二进制，[完整点击](../../../../build/I02-D02-T04/A4/original-drained.log)与[长按](../../../../build/I02-D02-T04/A4/original2-longpress.log)均为 1、0、1、0、0、1，[菜单](../../../../build/I02-D02-T04/A4/original-combo.log)为 1、0、1、0。[第一次长按](../../../../build/I02-D02-T04/A4/original-longpress.log)未满足空轮询前提，另存原件。[输入规格](../../../specs/editor-session-input/spec.md)要求重新发起的合法操作生效。旧消息已排空后仍用交接刻度拒绝后续点击，上一轮的时间判断缺少终止条件。
- **A4 修正**　[GLFW 轮询](../../../../ThirdParty/glfw/src/win32_window.c)排空窗口消息后，[宿主](../../../../Platform/DeviceHost.cpp)才经 [InputState](../../../../Platform/InputState.cpp) 发布并推进序号。交接与原生按下回调各自通过 [GlfwAccess](../../../../Platform/GlfwAccess.hpp) 取当时最后一次成功发布的序号。只在按下时尚无交接后的成功发布时使用原有时间下界。已经进 ImGui 的旧按下仍由原事件序号隔离，[面板](../../../../Editor/Panels/Workspace.cpp)分开判断主键和导航。等待回调、布局次数或 ImGui 队列暂空都不代表宿主完成发布。同一未发布批次内，同来源仍有积压且同刻度无法排序的按下继续保守隔离。
- **原例回归**　[完整点击](../../../../build/I02-D02-T04/A4/r1-drained.log)与[分开按下和释放](../../../../build/I02-D02-T04/A4/r3-longpress.log)六组均为 1、1、1、1、1、1。长按 CASE 1 在 41419484 安装、空轮询并重新按下，控件当即激活，41419546 松开后文档代 9 → 10、阴影代 8 → 9。取消及延迟派发也只提交一次。[首跑](../../../../build/I02-D02-T04/A4/r1-longpress.log)取消组新按下跨刻度，[第二次](../../../../build/I02-D02-T04/A4/r2-longpress.log)空轮询条件未满足，故取第三次同一程序的完整结果。[两个菜单](../../../../build/I02-D02-T04/A4/r1-combo.log)同刻度、下一刻度均展开，未引入额外编辑。
- **相邻回归**　[跨轮询探针](../../../../build/I02-D02-T04/A4/check/postpoll.cpp)刻意让旧点击、交接和新点击同刻度，旧输入仍在 ImGui 时发起新点击。[四组](../../../../build/I02-D02-T04/A4/r1-postpoll.log)覆盖先投递后布局、两次轮询共用一次布局、等待回调并入发布及两次旧点击，逐帧确认仅新释放改动两代且只需撤销一次，重做及再次撤销均正确。[空格与回车](../../../../build/I02-D02-T04/A4/r1-navdrain.log)在开关已聚焦且显式显示导航光标时验证。复跑[原生迟到](../../../../build/I02-D02-T04/A4/r1-late.log)、[四种边沿](../../../../build/I02-D02-T04/A4/r1-edges.log)、[原生键鼠](../../../../build/I02-D02-T04/A4/r1-pair.log)、[混合回调](../../../../build/I02-D02-T04/A4/r1-mixed.log)、[滚轮分帧](../../../../build/I02-D02-T04/A4/r1-consecutive.log)、[切页与回绕](../../../../build/I02-D02-T04/A4/r1-adjacent.log)、[失焦](../../../../build/I02-D02-T04/A4/r1-inputs.log)和[文件取消](../../../../build/I02-D02-T04/A4/r1-other.log)。待 B 沿原编号复核。

- **B4 原例通过**　[完整点击](../../../../build/I02-D02-T04/B4/drained.log)、[分开按下和释放](../../../../build/I02-D02-T04/B4/longpress.log)各六组都只提交一次，[两个菜单](../../../../build/I02-D02-T04/B4/combo.log)四组均展开。长按首轮无积压的模式 0 跨刻度，[同一程序复跑](../../../../build/I02-D02-T04/B4/longpress-repeat.log)补齐该组同刻度对照。首审[回调](../../../../build/I02-D02-T04/B4/callback.log)与[排队](../../../../build/I02-D02-T04/B4/queued.log)七组、[迟到](../../../../build/I02-D02-T04/B4/late.log)和[四类边沿](../../../../build/I02-D02-T04/B4/edges.log)无误写。[原生键鼠](../../../../build/I02-D02-T04/B4/pair.log)和[混合回调](../../../../build/I02-D02-T04/B4/mixed.log)的新点击均为 1、1、1。
- **B4 剩余反例，P2 退回**　[等待前后对照](../../../../build/I02-D02-T04/B4/waitsplit.cpp) [模式 1](../../../../build/I02-D02-T04/B4/waitsplit.log) 在同名 Open 冻结期投递旧点击，安装 Scene 4 后用空消息唤醒 `WaitForEvents(0.05)`。它返回时窗口主键队列已空，旧按下、释放已进入 ImGui，宿主尚未发布。此时才在 (885,219) 重新按下，随后轮询。旧边沿 24、25 正确失效，新按下 28 也被拦截，释放 31 后开关仍关，文档代 9、阴影代 8，需再点一次。取消 Open 和延后 35 ms 才轮询也会漏写。六组应全为 1，实得 **1、0、1、1、0、0**。
- **排除同刻度歧义**　[第二组探针](../../../../build/I02-D02-T04/B4/twopumps.cpp)在原 GLFW 回调入口记录消息时间并转发。[模式 1](../../../../build/I02-D02-T04/B4/twopumps.log) 的第一次按下为 42196859。安装和第二次按下均为 42196968，等待返回时只有第一次按下和释放已派发，第二次按下在下一次轮询才派发，42197015 释放。两次按下都读到发布序号 17，宿主随后发布 18。模式 0、5 将第二次按下提前到冻结期，等待返回时已派发三条边沿，应全部拦截。模式 2 在新按下前多发布一次，模式 3 移至下一刻度，都能提交。模式 4 延迟派发仍漏写。按模式 0–5 应为 **0、1、1、1、1、0**，实得 **0、0、1、1、0、0**。
- **依据与定位**　[输入规格](../../../specs/editor-session-input/spec.md) 484、494 要求恢复后新操作生效一次。[主循环](../../../../Runtime/Main.cpp) 403、447、500、714 在两次轮询间推进文档、布局并等待。[等待](../../../../Platform/GlfwInput.cpp)与[轮询](../../../../Platform/DeviceHost.cpp)都经 [GLFW](../../../../ThirdParty/glfw/src/win32_window.c) 2101–2108、2191–2196 派发窗口消息，仅轮询推进[发布序号](../../../../Platform/InputState.cpp)。按 B4 注释后行号，[GlfwPlatform](../../../../Editor/ImGui/GlfwPlatform.cpp) 345–359、412–418 与 [PanelUi](../../../../Editor/Panels/PanelUi.cpp) 40–69 用上次发布序号和时间分类。等待结束后才发起的按下仍会落入旧范围。A4 的 [postpoll 模式 2](../../../../build/I02-D02-T04/A4/check/postpoll.cpp)先轮询发布才发起新点击，未覆盖此间隔。
- **交回 A**　沿 CR-001 区分交接后已完成的原生消息派发与宿主发布，保留等待期间只累积、下次轮询统一发布的合同。等待返回并排空旧消息后新发起的按下应能提交一次，即使和旧点击一起发布。重跑两组对照及各轮原例，逐边沿核对旧操作不改请求、保存点或历史，新操作使两代各增一且可撤销重做。对同次原生派发内确实无法排序的按下保留原隔离，不要按第几次点击放行。

- **A5 判断**　独立运行 B4 原程序，[等待后点击](../../../../build/I02-D02-T04/A5/original-waitsplit.log)复现 1、0、1、1、0、0，[两次派发](../../../../build/I02-D02-T04/A5/original-twopumps.log)复现 0、0、1、1、0、0。反例成立。[Win32 等待](../../../../ThirdParty/glfw/src/win32_window.c)返回前会派发窗口消息。[宿主](../../../../Platform/DeviceHost.cpp)随后可在同一次轮询中发布来自不同派发的输入。A4 只比较发布序号和时间，遗漏了等待成功返回这个已经发生的分界。
- **A5 修正**　[原生等待](../../../../Platform/GlfwInput.cpp)完成事件派发和错误检查后才推进宿主的等待完成次数，失败不推进，耗尽沿原输入故障路径终止，禁止回绕。[适配](../../../../Editor/ImGui/GlfwPlatform.hpp)在交接和[每次按下回调](../../../../Editor/ImGui/GlfwPlatform.cpp)同时取得完成次数与发布序号。[输入记录](../../../../Editor/ImGui/ActivationInput.hpp)和[面板](../../../../Editor/Panels/PanelUi.hpp)各保存当时的值。[判断](../../../../Editor/Panels/PanelUi.cpp)只在两者都未推进时才对该回调应用旧时间下界。等待内的多个按下按原规则隔离，进入 ImGui 的旧事件继续按序号跟踪。[窗口输入](../../../specs/window-input/spec.md)要求的事件顺序、借用期和一次发布行为未变。
- **原例回归**　[waitsplit](../../../../build/I02-D02-T04/A5/r1-waitsplit.log) 六组均为 1。模式 1 的旧边沿 24、25 未提交，等待后同刻度的新按下 28 激活开关，释放 31 后文档代 9 → 10、阴影代 8 → 9，出现星号。[twopumps](../../../../build/I02-D02-T04/A5/r1-twopumps.log) 为 0、1、1、1、1、0，模式 0 和 5 的第二次按下已经在冻结期发起，均未改动请求或历史。新点击均只提交一次并可撤销重做。
- **相邻回归**　[连续等待](../../../../build/I02-D02-T04/A5/r1-waitagain.log)也为 0、1、1、1、1、0。模式 1 的等待完成数依次为 4、5、6，发布序号始终为 17，下一次轮询发布 18。[空格和回车](../../../../build/I02-D02-T04/A5/r1-waitkeys.log)各在两次等待中派发，聚焦后显式显示导航光标，仅新确认生效。[宿主探针](../../../../build/I02-D02-T04/A5/check/waitlimit.cpp)在[两端](../../../../build/I02-D02-T04/A5/r1-waitlimit.log)核对非法超时拒绝、三次等待仍可读原批次、后续轮询只交付一次完整按松序列。仅在探针的独立宿主内把计数置于上界前一位，确认耗尽时锁存错误且无部分发布，可正常关闭。
- **前轮回归**　[完整点击](../../../../build/I02-D02-T04/A5/r1-drained.log)、[长按](../../../../build/I02-D02-T04/A5/r2-longpress.log)、[菜单](../../../../build/I02-D02-T04/A5/r1-combo.log)、[跨轮询](../../../../build/I02-D02-T04/A5/r2-postpoll.log)、[迟到](../../../../build/I02-D02-T04/A5/r1-late.log)、[四种边沿](../../../../build/I02-D02-T04/A5/r1-edges.log)及[独立键鼠](../../../../build/I02-D02-T04/A5/r1-pair.log)均符合预期。[长按首跑](../../../../build/I02-D02-T04/A5/r1-longpress.log)模式 1、3 和[跨轮询首跑](../../../../build/I02-D02-T04/A5/r1-postpoll.log)模式 2 跨时钟刻度，以同程序复跑补齐，长按模式 0 的同刻度对照取首跑。仍待 B 沿本编号复核。

- **B5 复核通过**　[waitsplit](../../../../build/I02-D02-T04/B5/waitsplit.cpp) 在 [GL](../../../../build/I02-D02-T04/B5/waitsplit.log) 与 [VK](../../../../build/I02-D02-T04/B5/vkwaitsplit.log) 的六组均只提交一次。[twopumps](../../../../build/I02-D02-T04/B5/twopumps.cpp) 在 [GL](../../../../build/I02-D02-T04/B5/twopumps.log) 与 [VK](../../../../build/I02-D02-T04/B5/vktwopumps.log) 均得 0、1、1、1、1、0，第二个按下仍在冻结期的模式 0、5 被拒。GL 模式 1 的等待和下一次轮询共用发布前序号 17，等待返回后在交接刻度 45279359 重新按下，控件已激活，45279421 释放后只改一次，可撤销、重做和再次撤销。
- **原因与判定**　[等待收尾](../../../../Platform/GlfwInput.cpp) 545–570 在派发、补查和故障处理成功后才推进等待次数。[回调](../../../../Editor/ImGui/GlfwPlatform.cpp) 345–365、417–422 记录每次按下当时的两个计数。[面板](../../../../Editor/Panels/PanelUi.cpp) 40–109 仅在两个计数都未越过交接点时用原生时间判断积压，已进 ImGui 的旧按下仍按序号隔离。等待单独完成即可识别其后的新输入，不改变宿主统一发布和借用期。满足[输入退役规格](../../../specs/editor-session-input/spec.md) 484、494 与[字段事务设计](design.md#edit)。
- **组合回归**　[跨零菜单探针](../../../../build/I02-D02-T04/B5/rollmenu.cpp)在两次点击间插入一次或两次成功等待及无效等待。四组交接与新按下同刻度，按钮序号跨零，旧按下未展开菜单，新点击展开一次。改到 PCF 或 512 后两代各增一，撤销、重复撤销、重做和再撤销均符合预期。[最终回执](../../../../build/I02-D02-T04/B5/rollmenu.log)。初版[未证实跨零](../../../../build/I02-D02-T04/B5/cross-run.log)，仅调整探针中的序号起点后逐边沿核实。另核对 A5 连续等待和键盘确认回执。
- **早期反例**　[回调](../../../../build/I02-D02-T04/B5/callback.log)、[排队](../../../../build/I02-D02-T04/B5/queued.log)、[迟到](../../../../build/I02-D02-T04/B5/late.log)及[四种边沿](../../../../build/I02-D02-T04/B5/edges.log)均无误写。[原生键鼠](../../../../build/I02-D02-T04/B5/pair.log)和[混合回调](../../../../build/I02-D02-T04/B5/mixed.log)均为 1、1、1。[排空后点击](../../../../build/I02-D02-T04/B5/drained.log)、[长按](../../../../build/I02-D02-T04/B5/longpress-cancel.log)各六组只提交一次，[两个菜单](../../../../build/I02-D02-T04/B5/combo.log)四组均能展开。[长按首跑](../../../../build/I02-D02-T04/B5/longpress.log)与[第一次复跑](../../../../build/I02-D02-T04/B5/longpress-run.log)部分模式跨刻度，最终用同一程序补齐全部时序。原问题关闭。

<a id="cr-002"></a>
### CR-002 [P2] 固定采样把首帧已经降至 512 的 1024 请求计为合格

- **位置与依据**　[Benchmark.cpp](../../../../Runtime/Benchmark.cpp) 238–307、437、509、542–573。[运行时规格](../../../specs/runtime-lifecycle/spec.md) 的 `Count only current matching scene presentations` 要求未满足请求画质而缩减工作时明确判无效。[规划规格](../../../specs/shadow-planning/spec.md) 允许编辑器在容量不足时降档，[本次准备增量](specs/view-preparation/spec.md) 要求保留原请求。两项要求同时适用。
- **触发与结果**　以四级 PCF、1024、4 MiB 重开。[GL](../../../../build/I02-D02-T04/B1/opengl-short.json) 和 [VK](../../../../build/I02-D02-T04/B1/vulkan-short.json) 都报告请求 1024、实得 512，仍返回 0，`complete`，票据 18–20 入样。再隐藏两盏局部灯，关闭接触，固定一个方向组四层。[单灯对照](../../../../build/I02-D02-T04/B1/sun.log)中，[1024 / 4 MiB](../../../../build/I02-D02-T04/B1/sun-limited.json) 与 [512 / 4 MiB](../../../../build/I02-D02-T04/B1/sun-fit.json) 均为 512，4194304 B。[1024 / 16 MiB](../../../../build/I02-D02-T04/B1/sun-full.json) 才交付 1024，16777216 B。三者都计满三帧。
- **原因与影响**　`CheckQuality` 核对接触档位时没有核对普通阴影的请求边长与实得边长。`ShadowQuality` 只比较后续帧与首笔实得结果，稳定的降档也能成为固定质量基准，导致采样成功状态失真。文件保留请求及普通编辑器降档均符合预期。
- **修正与复验**　在冻结首笔合格交换前检查实际消费的影图与明确请求的质量差异。上述降档应保留请求、实际交付和可定位原因，拒绝进入预热和采样，正常收拢并返回失败。复验两端及单灯对照，两种边长相符的单灯组应通过。保留无受光消费者与合法裁剪的区别，勿改写文件或提高编辑器预算。
- [x] A 已整改并自检
- **A2 修正与自检**　确认仅与首帧比稳定性会采纳错误基线。[CheckQuality](../../../../Runtime/Benchmark.cpp) 现在用同票据实际影图与冻结请求比较边长和过滤。差异沿已有拒绝路径记录实际工作，不能进入预热。无影图时不虚构边长差异，仍保留接触请求等原资格检查。普通编辑器预算与文件内容不变。
- **回归**　[两端 20 次实跑](../../../../build/I02-D02-T04/A2/round2.log)共 14 次合格、6 次预期拒绝。[GL 三灯](../../../../build/I02-D02-T04/A2/round2/opengl-short.json)、[VK 三灯](../../../../build/I02-D02-T04/A2/round2/vulkan-short.json)和[单灯 GL](../../../../build/I02-D02-T04/A2/round2/opengl-sun-limited.json)、[单灯 VK](../../../../build/I02-D02-T04/A2/round2/vulkan-sun-limited.json)均保留请求 1024、实得 512、首因和最近交换，退出 1，预热及样本皆为 0，正常关闭。另两次因 High 缺主组拒绝。512 / 4 MiB、1024 / 16 MiB 单灯对照、三灯 4、5、11 层、无接收区和无受光绘制均完成三次预热及三次采样。[实窗 282](../../../../build/I02-D02-T04/A2/Window/editor.png)仍能以 512 四层及 High 交付。
- [x] B 已复核通过
- **B2 通过**　[采样回放](../../../../build/I02-D02-T04/B2/native.log)使用 RTX 4080 Laptop GPU，LUID 88455，缩放 1，Forward，开发 OpenGL 4.6 间隔 1，安装 Vulkan FIFO。两端共 14 次合格、8 次预期拒绝。原 [GL 三灯](../../../../build/I02-D02-T04/B2/gpu/opengl-short.json)、[VK 三灯](../../../../build/I02-D02-T04/B2/gpu/vulkan-short.json)及[单灯 GL](../../../../build/I02-D02-T04/B2/gpu/opengl-sun-limited.json)、[单灯 VK](../../../../build/I02-D02-T04/B2/gpu/vulkan-sun-limited.json)均保留请求 1024、实际 512、四层、同票据输入及首因。另加 Hard、TAA、两级方向光，[GL](../../../../build/I02-D02-T04/B2/gpu/opengl-hard-limit.json) 与 [VK](../../../../build/I02-D02-T04/B2/gpu/vulkan-hard-limit.json) 在 4 MiB 同样降档拒绝，8 MiB 均交付 1024。六次降档均无固定基准、零预热、零样本，退出 1 并正常关闭。另两次为关闭普通阴影仍请求 High 的预期拒绝。
- **相邻路径**　两端 512 / 4 MiB、1024 / 16 MiB 单灯对照、三灯 11 层与裁剪后 5 层、无受光绘制及无接收区均通过。裁剪到两组后仍交付三灯直接光。对照 [Benchmark.cpp](../../../../Runtime/Benchmark.cpp) 238–279、448–467、516–523，边长和过滤在建立基准前核对，后续仍检查稳定性。未人为构造过滤不一致的 GPU 回执。
- **B5 保持通过**　[两端 22 次回放](../../../../build/I02-D02-T04/B5/native.log)核对 A5 开发 OpenGL 4.6 间隔 1 与安装 Vulkan FIFO，LUID 88455。沿用 B4 同字节场景，14 次合格，6 次 1024 降至 512 和 2 次 High 缺主组均保留同票据拒因、零预热、零样本，退出 1。原三灯降档见 [GL](../../../../build/I02-D02-T04/B5/gpu/opengl-short.json)、[VK](../../../../build/I02-D02-T04/B5/gpu/vulkan-short.json)。两端正常三灯均以票据 18–20 交付 PCF 512、11 层及 High，另查合法裁剪五层、Hard 配 TAA、无绘制和无接收区。全部正常关闭。

<a id="cr-003"></a>
### CR-003 [P2] 超长未知阴影键占满错误文本，丢失拒绝原因

- **位置与依据**　[SceneDocumentRead.cpp](../../../../Editor/Session/SceneDocumentRead.cpp) 261–284、896–901，[SceneDocuments.cpp](../../../../Editor/Session/SceneDocuments.cpp) 的 `PathError` 和 [BoundedText::Append](../../../../Engine/Core/Error.cpp)。[本次 v1 增量](specs/scene-document-persistence/spec.md)及[文件规格](../../../specs/scene-document-persistence/spec.md)要求未知键拒绝可定位，并给出原因。
- **触发与结果**　[文件探针](../../../../build/I02-D02-T04/B1/fileprobe.cpp) 给合法、关闭的 `shadows` 加一个由 2080 个 ASCII `Q` 组成的键，值为 0。与短键 `extra` 对照，[longKey 回执](../../../../build/I02-D02-T04/B1/fileprobe.log) 的 `lastFailure` 只有路径前缀、键片段及 `...[truncated]`，占满 2048 字节，`Unknown v1 field` 和附加文件名都消失。操作目标另有独立记录，候选确已被拒，原文档、诊断和历史未被替换。
- **影响与修正**　通用字段错误先复制未限长的键路径，截断后已不能追加原因。[详情](../../../../Editor/Panels/WorkspaceFeedback.cpp) 展示和复制这段文字时无法解释拒绝类型。为固定原因和字段路径留足空间，限制并安全显示外来键名，保持文件目标可查。
- **复验**　对照短键、超长 ASCII 及跨截断位置的多字节键，确认原因和 `shadows` 位置仍可辨，UTF-8 完整，活动文件、保存点和历史不变。回归缺键、重复键和数值拒绝。
- [x] A 已整改并自检
- **A2 修正与自检**　确认外来键名可先用完固定错误缓冲，内嵌零还会截断显示。[字段诊断](../../../../Editor/Session/SceneDocumentRead.cpp)只在错误路径取至多 128 字节的 UTF-8 完整前缀，转义控制字符并标明省略。未知键、重复键及数值上溢定位共用这一处理。原始键仍按完整值校验。
- **回归**　[原文件探针](../../../../build/I02-D02-T04/A2/r2-fileprobe.log)中 2080 个 Q 从 2048 字节无拒因变为 223 字节，短键不变。[扩展检查](../../../../build/I02-D02-T04/A2/r2-diagnostics.log)覆盖三、四字节字符跨界、零字节、控制字符、长键重复和上溢，检查 UTF-8、字段、拒因和目标。原路径、诊断、历史和保存点保留。[实窗详情](../../../../build/I02-D02-T04/A2/Window/detail.png)仍标明已打开作品未修改、失败文件、shadows 和 Unknown v1 field，内置字库把部分汉字显示为问号，原始消息仍为有效 UTF-8。[新点击](../../../../build/I02-D02-T04/A2/Window/off.png)和[撤销](../../../../build/I02-D02-T04/A2/Window/undo.png)可用。另复跑[文件与保存点](../../../../build/I02-D02-T04/A2/r1-files.log)和[View](../../../../build/I02-D02-T04/A2/r1-views.log)。
- [x] B 已复核通过
- **B2 通过**　[原文件探针](../../../../build/I02-D02-T04/B2/fileprobe.log) 87 项及[扩展探针](../../../../build/I02-D02-T04/B2/keys.cpp) [236 项](../../../../build/I02-D02-T04/B2/keys.log)含循环断言。2080 个 Q 的错误文本为 223 字节，含 `shadows`、`Unknown v1 field` 和文件名。复验 127、128、129 字节，二至四字节码点跨界、内嵌零及 3000 个控制字符，均保留有效 UTF-8 和拒因。前 2100 字节相同、尾字不同仍报未知字段，完整同键才报重复。原文档、请求、诊断、历史及保存点保持正常，另查同值撤销后旧切项目授权失效和旧 v1 重置。
- **依据与限制**　[读取路径](../../../../Editor/Session/SceneDocumentRead.cpp) 65–91、244–258、309–312、1247–1256 仅缩短错误展示。初次扩展断言把未知键的非零下溢也预期成数值拒绝。复查解析顺序后区分了上溢在建树前拒绝、下溢标记留给字段解码两条路径。未知键先报字段，已知 `splitLambda` 下溢报数值范围，均拒绝且可定位。A2 实窗内置字库缺字仍可能显示问号，原始文本校验通过。
- **B5 保持通过**　以 A5 库重编[长键与事务探针](../../../../build/I02-D02-T04/B5/keys.cpp)，[236 次断言](../../../../build/I02-D02-T04/B5/keys.log)通过。2080 个 Q 的拒绝文本仍为 223 字节，保留字段、原因与文件名。UTF-8 跨界、内嵌零、完整同键与仅前缀相同的不同键、数值上下溢及拒绝后的原文档与历史均符合 B2 判定。保留内置字库缺字的显示限制。

## B 的注释覆盖

| 文件或模块 | 职责与接口合同 | 流程、失败状态与剩余缺口 |
|---|---|---|
| Engine · ShadowPlan.hpp、View.hpp / .cpp、ViewPreparation.cpp | 补齐旧 v1 初值、独立 View、请求与内容版本、逻辑层跨度和深度借用。更正显式返回受光入口的用途 | 说明先判断文档净变化再写普通设置、合并退出诊断、关闭及无画幅时释放复用引用。保留颜色、时域历史和票据合同 |
| Editor · SceneDocument.hpp、SceneDocumentRead / Write、SceneDocuments | 补齐合法快照、非零下溢、旧文件缺省及接触独立省略，校正中文标点 | 核对候选、版本预检、预览与保存点一次安装，保留取消、来源与提交失败说明。CR-003 修正时复看错误边界 |
| Editor · Workspace.hpp / .cpp、EditorSession.cpp、FrameStatistics.hpp | 补齐可选字段、关闭意图、单位、最新值合并与两种请求代 | 保留输入、命中和逐灯快照寿命说明。CR-001 修正后需复看排队输入失效范围 |
| Runtime · Benchmark.hpp / .cpp、BenchmarkReport.cpp、Runtime.md | 补齐打开时冻结的值、独立诊断版本、报告字段、紧排物理层与复用成本 | 核对采样及失败路径，保留随包指南。CR-002 修正后复看初次资格与后续稳定性 |

完整通读本轮 15 件第一方 C++ 文件、随包指南、变更文档和增量。沿文件候选、保存点、历史、[阴影比较](../../../../Shaders/Shadow/Visibility.glsl)、[主灯接触](../../../../Shaders/Lighting/Punctual.glsl)、[票据与逐灯记录](../../../../Runtime/FrameStatistics.cpp)追到实际消费者。[B1 注释差异](../../../../build/I02-D02-T04/B1/comments.diff) 和 [L0 检查](../../../../build/I02-D02-T04/B1/annotations.log) 对照 A1，仅说明有变，指令与非注释内容一致，无宏续行影响。注释后 16 件产品及随包输入摘要 `10ca3c343eceb818c01f9e40dea80c5fe222f0a94b5cb8600512391f3e758f64`。未重编纯注释版本，实跑对应 A1。

### B2 注释复核

在 B1 完整文件覆盖上通读新增的 PanelUi.hpp / .cpp，对照其余五份 C++ 全文的 A2 增量及直接消费者。核对 [Build.md](../../../../Docs/Build.md#runtime-benchmark)、未改的随包指南和三份增量规格。

- **PanelUi、Workspace、EditorSession**　补清 ImGui 序号范围、分帧消费、已激活输入与排队输入的区别，以及取消时文件槽和冻结状态的变化。说明整组禁用的实际范围。CR-001 整改后须再核对原生消息边界和新旧输入同帧的说明。
- **SceneDocumentRead、Benchmark**　补清完整键比较与 UTF-8 显示边界、部分灯组裁剪与完全未查询的区别，以及建立基准前拒绝与后续稳定性核对。
- **纯注释核验**　[差异](../../../../build/I02-D02-T04/B2/comments.diff)及 [L0 检查](../../../../build/I02-D02-T04/B2/annotations.log)确认仅 7 份文件的注释改变，非注释内容、指令及换行格式一致，无宏续行影响。补注释后 18 件产品和随包输入 SHA-256 为 `e70a2ed137caa0ae2281f3390d19904105fab6b10af8f27edefdb979b17bb7f4`。实跑对应 A2，未重编纯注释版本。

### B3 注释复核

- 通读本次新增覆盖的 ActivationInput.hpp、GlfwPlatform.cpp，结合前两轮完整文件和 A3 增量复核 PanelUi.hpp / .cpp、Workspace.hpp / .cpp。沿宿主轮询、EditorSession 快照、ImGui 事件消费与主键所有权追至开关、下拉框和编辑历史。
- 补明原生时间下界、消息序号与压缩后位置、旧事件跨帧保留及作用域恢复。更新 `Pressed` 返回说明，移除旧版遇到新输入即停止检查及整组禁用的过期描述。CR-001 整改后仍须复查时间下界何时失效。
- [B3 注释差异](../../../../build/I02-D02-T04/B3/comments.diff)与 [L0 核验](../../../../build/I02-D02-T04/B3/annotations.log)确认上述 6 件仅注释变化，非注释内容、指令及换行格式一致，无宏续行影响。20 件产品及随包输入 SHA-256 为 `7c94ffdfa2c8f7c0f104da624d9086f20a26b421cbfef32ac410e3f8ed6bd5d5`。实跑对应 A3，未重编纯注释版本。

### B4 注释复核

通读新纳入的 GlfwPlatform.hpp，结合前三轮完整文件核对其余四份文件的全部增量。沿 GlfwAccess、InputState、等待与轮询、会话快照追到控件激活。补明宿主借用、当前与接入时的两种序号、固定布局的零值，以及原生回调可能共享一次发布、ImGui 消费可跨多次发布。CR-001 整改后需复核等待返回处的归属说明。

[注释差异](../../../../build/I02-D02-T04/B4/comments.diff)和 [L0 检查](../../../../build/I02-D02-T04/B4/annotations.log)确认 5 份文件仅改注释，非注释内容、预处理指令和换行格式一致，无宏续行影响。21 件产品及随包输入 SHA-256 为 `a013dce63d47fc21a7873456da52a61170fb570885127299ffb099f2e6102b8a`。实跑对应 A4，未重编纯注释版本。

### B5 注释复核

- **Platform**　完整通读本轮纳入的 DeviceHost.cpp、DeviceHostInternal.hpp、GlfwAccess.hpp、GlfwInput.cpp。补清同一宿主的发布、积压、等待三项读数，回调内借用、等待完成与计数耗尽后的状态。沿 [RunHostOperation](../../../../Platform/HostOperation.hpp)、[InputState](../../../../Platform/InputState.cpp)、[AdvanceGeneration](../../../../Engine/Core/Identity.hpp) 和 [Vulkan 宿主](../../../../Platform/VulkanDeviceHost.cpp)核对失败、关闭和重建边界。
- **Editor**　对照前轮完整文件与 A5 增量，复核 ActivationInput.hpp、GlfwPlatform.hpp / .cpp 和 PanelUi.hpp / .cpp。补明原生时间下界与两个计数的适用条件、固定布局零值、回调读数及保留旧前缀的原因。复看[会话接入](../../../../Editor/Session/EditorSession.cpp)、[控件激活](../../../../Editor/Panels/Workspace.cpp)与[编辑历史](../../../../Editor/Commands/EditHistory.cpp)。
- **覆盖及差异**　累计覆盖本 T 的 24 件第一方 C++ 文件、随包指南、相关文档和增量规格。本轮 [9 件注释差异](../../../../build/I02-D02-T04/B5/comments.diff)及 [L0 验证](../../../../build/I02-D02-T04/B5/annotations.log)确认非注释内容、预处理指令和换行格式一致，无宏续行影响。实跑针对 A5，未重编 B5 纯注释版本。

## B 的验收

- 版本与正式问题处置　B1 首审结束，CR-001 至 CR-003 均开放，待 A 整改和自检。
- 代码正确性与证据　首审未通过。普通阴影保存重开和正常受光有匹配证据，冻结输入、固定质量采样和未知键诊断仍需整改。
- 注释可读性与未覆盖项　本轮注释核对与补写完成，整改影响范围待复查。两项最终签收均留给 B 复核。

### B2 复核结论

- **版本与处置**　按 [A2 候选](#a2)及 [B2 留存](#b2)退回 A 继续整改 CR-001。CR-002、CR-003 已复核通过，无误报撤回。
- **代码正确性**　未通过，未签收。迟到输入仍可误改文档，同帧的新点击也可能丢失。A 自检后按原编号交回 B。
- **注释可读性**　本次补写及 L0 验证完成。CR-001 的行为边界待修正后复核，未签收。[7.1](tasks.md#b2) 保持未勾选。

### B3 复核结论

- **版本与处置**　[A3 候选](#a3)经 [B3 复核](#b3)退回 A。CR-001 仍开放，CR-002、CR-003 保持通过。无误报撤回。
- **代码正确性**　未通过，未签收。旧输入已经排空后，同刻度新点击仍会丢失。请 A 沿原编号整改、自检并交回 B。
- **注释可读性**　本轮补写及 L0 核验完成。时间边界的最终行为仍待复核，未签收。[7.1](tasks.md#b3) 保持未勾选。

### B4 复核结论

- **版本与处置**　[A4 候选](#a4)经 [B4 复核](#b4)退回 A。CR-001 仍开放，CR-002、CR-003 保持通过。无误报撤回。
- **代码正确性**　未通过，未签收。等待已派发旧按下、宿主尚未发布时，同刻度新点击仍可能被拒。待 A 沿原编号修正并自检。
- **注释可读性**　本轮补写及 L0 核验完成，待复核剩余输入边界，未签收。[7.1](tasks.md#b4) 保持未勾选。

<a id="b5-signoff"></a>
### B5 · 2027-01-02 最终签收

- **版本与正式问题处置**　Agent-B 签收 I02-D02-T04 的 `persist-main-view-shadow-settings`。基准 `v2.0@8a17b15e78822576a84aa66efe341e95c3f4257a`，A5 加 B5 注释后 25 件产品与随包输入 SHA-256 为 `35506095913aaf8ef2811158352fdf1f0ec3f55472062a6352c30b65cd63b974`。实跑的 A5 开发与安装 EXE 同为 `ee197a3d54f854295d91a4d254d0ad4c4212182884f80359df3ad5e10982b4b3`。实际档位、具体模型和推理级别均待确认。CR-001 至 CR-003 全部复核通过，无误报撤回，未发现新增正式问题。
- **代码正确性 · 已签收**　范围包括主 View 普通阴影八字段与接触请求、旧文件缺省、事务与保存点、输入退役、重开、逐灯受光、诊断与固定采样的直接消费路径。依据[本轮实跑、复用和限制](#b5)及各 CR 回执。范围止于 T04，未扩展到导出、新算法或 D02 整体验收。
- **注释可读性 · 已签收**　按分轮覆盖核对完整第一方文件、接口约束、输入归属、版本与资源寿命、失败及恢复路径。本轮无待补注释项。
- **交给 A**　[任务 7.1](tasks.md#b5) 已勾。签收输入在 `build/I02-D02-T04/B5/review-inputs.json`。写入收尾记录前，从仓库根运行 `python -X utf8 -B build/I02-D02-T04/B5/check.py` 可只读核对签收现场。若产品或构建输入有变化，保留原件并将受影响范围交 B 复核。最终验证、规格同步和归档由维护者调度 A。

A 将最终验证记入 change tasks，按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)留存签收记录后复位。
