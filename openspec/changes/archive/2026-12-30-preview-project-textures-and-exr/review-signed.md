# Code Review

[当前工作](../../../../Docs/Iteration.md#current-stage) · [审查规范](../../../../.agents/skills/physara-review/SKILL.md) · [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) · [调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)

<a id="handoff"></a>
## 本轮交接

| 项目 | 记录 |
|---|---|
| 状态、轮次与下一责任人 | 2026-12-30 · [B3](#b3) 复核 A3/r3 通过，关闭 [CR-004](#cr-004)。CR-001 至 CR-006 全部通过，7.1 和[双项签收](#b3-signoff)完成。交维护者调度 A 核对签收输入并执行 8.1–8.3 |
| 完整任务编号、change 与审查边界 | [I02-D01-T03](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t03) · [preview-project-textures-and-exr](proposal.md) · [规格](specs/) · [设计](design.md) · [任务](tasks.md)。仅项目纹理与 EXR，保留已加载模型材质参考。T04 几何与 T05 指派不在本轮 |
| A / B 会话及候选版本 | 原 A 会话，[A3 / r3](#a3)，开发建议 M，实际配置待确认。基准 `v2.0@92ecbb6e1d5832e004218863c06b8fbe1ac3e30b`。暂存 0、未暂存 26、未跟踪 9。上一候选 [A2 / r2](#a2) |
| A 建议的审查档位 | [Y · GPT-6.3 Astra · xhigh](../../../../Docs/Iteration/AgentModels.md#review-tier)。上轮 X 涉及设备退休和显式卸载。本次只调整提示的取值和绘制时机，需分项核对卡片、大图的最终名额、借用期及共用悬停控件，上传和提交协议保持原样 |
| B 实际审查配置 | B1、B2、B3 同一独立 Codex 会话。实际档位、具体模型和推理级别均待确认。Windows x64，VS 2022 MSVC Release，静态 CRT，默认 OpenGL 与显式 Vulkan，正式窗口 1280 × 720、96 DPI |
| 检查入口、覆盖与限制 | [B3 签收输入](../../../../build/I02-D01-T03/B3/inputs.json) · [复查脚本](../../../../build/I02-D01-T03/B3/verify.py) · [A3 清单](../../../../build/I02-D01-T03/A3/candidate.json) · [B2 至 A3 产品差异](../../../../build/I02-D01-T03/A3/delta.diff) · [A3 自检](#a3-checks) · [A2 历史入口](#a2-checks)。原 A 勾选保留 |

<a id="b3"></a>
### B3 · 2026-12-30 复核 A3/r3

- **候选与实际差异**　核对上表基准、T02 前置、T03 计划、活动 change 及七份工件。写入前运行 [A3 两项核对](#a3-checks)，清单 SHA-256 为 `640ea5409b7045dedccd2bed5a44a213825dc24a39eb8121666873e93d07a8e5`。用 [B2 快照](../../../../build/I02-D01-T03/B2/inputs.json)与新增三份审查文件的 Git 基准[独立重算](../../../../build/I02-D01-T03/B3/prepare.py)，七份产品差异与 delta.diff 一致，其余变化为本单及 tasks。35 份输入、两处程序、26 库、10 个 Runtime 对象、439 份安装文件、27 项夹具及 204 项 A3 证据均匹配。**CR-006** 的三份副本只改错一项，`final-compare`、`I02-D01-T02`、`A2/r2` 均被[拒绝](../../../../build/I02-D01-T03/B3/prepare.log)。
- **CR-001、002、003**　用[独立驱动](../../../../build/I02-D01-T03/B3/review.cpp)和 [A3 正式库](../../../../build/I02-D01-T03/B3/compile.ps1)复跑。[GL](../../../../build/I02-D01-T03/B3/guard-opengl.log) 和 [VK](../../../../build/I02-D01-T03/B3/guard-vulkan.log) 拒绝一次 2 MiB 后恢复 1024 × 512，隐藏后待办及预留归零。两次拒绝的恢复见 CR-004。重新实际卸载 4096 项，换入新来源后外部加载至 CPU 就绪，浏览器[仍为零请求](../../../../build/I02-D01-T03/B3/history.log)，显式 Load 后恢复为一项。两端各重放六组实际设备压力。[最后一槽](../../../../build/I02-D01-T03/B3/slots-opengl.log)及恰缺字节均能回收，多缺 4 B、[旧图被借用](../../../../build/I02-D01-T03/B3/pinned-vulkan.log)与[必要项占满](../../../../build/I02-D01-T03/B3/full-opengl.log)各顺延三轮后恢复，分配失败时[小图与必要项仍有效](../../../../build/I02-D01-T03/B3/alloc-vulkan.log)。
- **正式窗口与 CR-005**　从无关目录启动 r3 搬移版，使用独立设置。[网格操作](../../../../build/I02-D01-T03/B3/wide.py)共 28 张，见 CR-004。[曝光与纹理](../../../../build/I02-D01-T03/B3/native.py)在 [GL](../../../../build/I02-D01-T03/B3/exr-default/actions.json) 与 [VK](../../../../build/I02-D01-T03/B3/exr-vulkan/actions.json) 各 25 张。六组拖动时的读数区域均与 B2 通过样本匹配，[0.5 EV](../../../../build/I02-D01-T03/B3/exr-vulkan/half.png) 和 [2.0 EV](../../../../build/I02-D01-T03/B3/exr-default/cross-held.png) 的单位样本分别为 201 和 231。松开与按住时整幅预览一致，复位与初始一致，Color 和 Data 中灰为 128 和 188。五次启动均正常退出。
- **复查与限制**　在仓库根运行 `python -X utf8 -B build/I02-D01-T03/B3/verify.py`，核对签收输入、236 项 B3 证据、窗口 RGB 和逐项回执。[实际命令](../../../../build/I02-D01-T03/B3/commands.json)仅供复现，另设输出以保留原件。设备据 [A3 正式采样](#a3-checks)为 RTX 4080 Laptop。A3 未改切根、提交、截图和退休路径，保留 [B2](#b2) 对 A2 的切根、失败前缀、三源截图及卸载双限额证据，未在 r3 重跑这些整组检查。未覆盖 Debug、跨屏、其它设备、设备丢失和原生大小写敏感目录，无性能结论。

<a id="a3"></a>
### A3 · 2026-12-30 候选与差异

- 写入前运行 [B2 复查入口](../../../../build/I02-D01-T03/B2/verify.py)，核对 [B2 输入](../../../../build/I02-D01-T03/B2/inputs.json) 的 32 份文件和 168 项证据。清单 SHA-256 为 `64cc1da8ebe4c0f9f84b79541b6dd64581281a3c23417db3f995fb5977ed9f81`。保留 [B2 退回原件](../../../../build/I02-D01-T03/A3/before/)与 [A3 原件](../../../../build/I02-D01-T03/A3/original/)。历史 A2 修正和 B2 反例的源码行链接按对应快照定位，B2 注释表中的行号仍按退回时理解。B 的原注释与通过记录保留。
- **相对基准**　沿用 [A1 文件清单](#a1)的 23 份未暂存和 9 份未跟踪，另有 [DirectoryView.hpp](../../../../Editor/Panels/DirectoryView.hpp)、[PanelUi.hpp](../../../../Editor/Panels/PanelUi.hpp) 和[实现](../../../../Editor/Panels/PanelUi.cpp)三份已跟踪文件。无暂存。合计 35 份差异输入，含 22 份产品与构建输入，键为 `376dd4bc473091abc3dbc1f337cf411ed176123e269484f0078e800adfc444a4`。
- **相对 B2**　上述三份文件与 [AssetThumbnails 头](../../../../Editor/ImGui/AssetThumbnails.hpp#L39)和[实现](../../../../Editor/ImGui/AssetThumbnails.cpp#L395)、[DirectoryView.cpp](../../../../Editor/Panels/DirectoryView.cpp#L641)、[AssetPanel.cpp](../../../../Editor/Panels/AssetPanel.cpp#L172)，共七份产品文件。另更新本单与 [tasks](tasks.md)。未变动构建规则、Shader、规格、名额、优先级、缓存和设备协议。当前入口已指向待 B 复核。
- **实际程序**　独立 [Release 构建](../../../../build/I02-D01-T03/A3/base.log)、[增量复查](../../../../build/I02-D01-T03/A3/final-build.log)和[搬移安装](../../../../build/I02-D01-T03/A3/install-r3.log)。两处 Physara.exe 的 SHA-256 均为 `77cb3ecfcb41bd13047b5b1bd1a150725575e36dec841dcf5f39f245a80ca770`。清单核对 26 库、10 份 Runtime 对象、439 份安装文件、27 份既有夹具和 204 项本轮证据。

<a id="a3-checks"></a>
### A3 · 复验与限制

在仓库根、B 写入前运行。第一条核对差异输入和产物，第二条独立核对完整任务号、change、原始窗口 RGB、压力及设备回执。重放操作另设独立输出，保留已有证据。

```powershell
python -X utf8 -B build/I02-D01-T03/A3/candidate.py
python -X utf8 -B build/I02-D01-T03/A3/verify.py
openspec validate preview-project-textures-and-exr --type change --strict
openspec validate --all --strict
```

- **正式窗口**　[操作脚本](../../../../build/I02-D01-T03/A3/wide.py)使用 B2 留存的浮窗布局。参数为 `default more <新目录>`、`vulkan more <新目录>` 和 `default subset <新目录>`，工作目录和用户设置独立。[GL](../../../../build/I02-D01-T03/A3/gl/actions.json)、[VK](../../../../build/I02-D01-T03/A3/vk/actions.json)各 10 张，[筛选与损坏输入](../../../../build/I02-D01-T03/A3/subset-gl/actions.json) 7 张，均正常退出。核对[截取的提示行](../../../../build/I02-D01-T03/A3/hover-inspection.png)及原图。左列 GL，右列 VK，末两行是筛选和失败对照。
- **受控回归**　[链接脚本](../../../../build/I02-D01-T03/A3/compile.ps1)使用本轮正式库。在 A3 目录分别运行 `grid.exe`、`chooser.exe`、`boundary.exe` 和 `boundary.exe vk`。后两者使用真实宿主，逐项比较收集后的提示、最终需求和注册情况，不以此推断 GPU 上传。[实际设备驱动](../../../../build/I02-D01-T03/A3/budget.py)按 [A2 方式](#a2-checks)改用 A3 路径和 [A3 链接](../../../../build/I02-D01-T03/A3/link-budget.ps1)，两端各六组。全必要项对照改用普通卡片，连续三次 [GL](../../../../build/I02-D01-T03/A3/full-opengl/receipt.log) / [VK](../../../../build/I02-D01-T03/A3/full-vulkan/receipt.log) 保持身份受限与零 token，腾出一槽后正常接受。
- **环境和限制**　Windows x64、VS 2022、静态 CRT Release、1280 × 720、96 DPI、RTX 4080 Laptop。[正式短采样](../../../../build/I02-D01-T03/A3/bench.log)核对 5 份 Shader 包，GL 621.01 票据 230、231，VK 驱动原值 2604679168 票据 256、257。弹层打开时下层卡片受遮挡，双换位读数由受控驱动核验。名额变化、作业和失败重放限本次影响范围。未重跑 A2 的切根、失败前缀和三源截图全套，旧证据仅归属原候选。未覆盖 Debug、跨屏、其它硬件或设备丢失，不作性能结论。

<a id="b2"></a>
### B2 · 2026-12-30 复核 A2/r2，退回 CR-004

**范围与版本**　核对 [I02-D01-T03](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t03)、前置 T02、[活动 change](tasks.md) 与上表基准。写入前在仓库根跑 [A2 两项核对](#a2-checks)。清单 SHA-256 为 `c3205316d792dc3b1a8b59adc54ffe78fa48a83d020cf890f4dd9cb0dda7b945`，19 项输入键和两份程序摘要与 [A2 交接](#a2)相符。暂存 0、未暂存 23、未跟踪 9。逐份比较 B1、A2 原件和工作区，重新计算的产品差异与 delta.diff 一致。[变化清单](../../../../build/I02-D01-T03/B2/prepare.log)只有五份产品文件和三份文档。A2 修正链接的行号按 [A2 原件](../../../../build/I02-D01-T03/A2/original/)理解。

- **独立重放**　[B2 准备脚本](../../../../build/I02-D01-T03/B2/prepare.py)核对冻结输入后从 B1 驱动生成隔离副本，用 [compile.ps1](../../../../build/I02-D01-T03/B2/compile.ps1) 链接 A2/q 正式库。重放 `review.exe history`、`grid.exe`、`review.exe fail` 和补充的 `boundary.exe`，后两者附加 `vk` 切换设备。另从 B2 工作目录复跑 A2 的 `unload.exe` 及 `budget.exe` 六组压力，独立输出。`boundary.exe` 使用真实宿主，直接检查布局交接和作业状态。实际提交由压力驱动核对。
- **正式窗口**　使用[窗口驱动](../../../../build/I02-D01-T03/B2/native.py)启动搬移的 r2，独立设置和工作目录。[默认 GL](../../../../build/I02-D01-T03/B2/gl/actions.json) 与[显式 VK](../../../../build/I02-D01-T03/B2/vk/actions.json) 各 25 次截取，另在 GL 浮动 Assets 检查 [35 项网格](../../../../build/I02-D01-T03/B2/overflow/actions.json) 5 次，均正常退出。两端中灰 Color 128、Data 188，透明处数据可见，Esc 退出后正常加载、卸载、目录刷新仍保留恢复提示。
- **复用与限制**　重新核对 A2 的 26 库、10 个 Runtime 对象、439 份安装文件、27 项夹具和 213 项证据。沿[实际提交](../../../../Runtime/Frame.cpp#L1109)匹配 A2 失败前缀、同名换根、隐藏、退出及三源截图。GL 前缀票据 5 未确认，6 恢复。VK 取消无渲染票据，5 恢复。各端 SceneHDR、ViewOutput 不变，FrameOutput 改变。保留 A1、B1 回执与原结论。设备型号和驱动据本机 A2 正式采样，RTX 4080 Laptop。未重跑全部历史组合，未覆盖 Debug、其它设备、跨屏、设备丢失和原生大小写敏感目录。无性能结论。
- **复查入口**　[当前输入](../../../../build/I02-D01-T03/B2/inputs.json)用 `python -X utf8 -B build/I02-D01-T03/B2/verify.py` 核对。该检查保留 CR-004 失败现场。A2 后只有问题单和五份代码文件的注释发生变化。A 的勾选及 [tasks](tasks.md#L49) 保持原状。新一轮请另存结果。

<a id="a2"></a>
### A2 · 本次候选与 B1 差异

- 写入前核对 [B1 清单](../../../../build/I02-D01-T03/B1/inputs.json) 与全体 32 份输入，保留[退回原件](../../../../build/I02-D01-T03/A2/before/)和[本次原件](../../../../build/I02-D01-T03/A2/original/)。A1 的 264 项、B1 的 77 项证据摘要仍匹配。历史段与 CR 原位置的行号分别指向 A1 和 B1 对应源码快照，原问题单按字节保留。新增的修正链接指向当前源码。旧脚本针对各自交接时的工作区。
- 相对 HEAD 的文件集合与 [A1 清单说明](#a1)相同。相对 B1 仅改 [AssetThumbnails.cpp](../../../../Editor/ImGui/AssetThumbnails.cpp)、[AssetBrowser.cpp](../../../../Editor/Session/AssetBrowser.cpp)、[UiTextures.hpp](../../../../Editor/ImGui/UiTextures.hpp) 和[实现](../../../../Editor/ImGui/UiTextures.cpp)、[AssetPanel.cpp](../../../../Editor/Panels/AssetPanel.cpp)，以及本单、[当前入口](../../../../Docs/Iteration.md#current-stage)和[任务单](tasks.md)。B 的注释行按原顺序保留。A2 未改构建规则、第三方、Shader、主规格或增量。
- 19 项产品与构建输入键为 `9c663fd283c8b9f5009e7ebcc10b6573e38b9564d720bc9810eab640b8f17a21`。独立树 [A2/q](../../../../build/I02-D01-T03/A2/q/Runtime/Physara.vcxproj) 的 [Release 构建](../../../../build/I02-D01-T03/A2/build.log) 和[搬移安装](../../../../build/I02-D01-T03/A2/install-r2.log)中 Physara.exe 的 SHA-256 均为 `18a8d79f9de7bb5772354d42f71fa8ed63a436a9a99c8da6d2bf090fc091014b`。26 库、10 个 Runtime 对象、439 份安装文件、27 个输入夹具与 213 项自检证据见清单。测试脚本和隔离副本仅在本机 A2 目录。
- 直接复核路径为[目录绘制](../../../../build/I02-D01-T03/A2/original/Editor/Panels/DirectoryView.cpp#L574)和[查看弹层](../../../../build/I02-D01-T03/A2/original/Editor/Panels/AssetPanel.cpp#L226) → [收集](../../../../build/I02-D01-T03/A2/original/Editor/ImGui/AssetThumbnails.cpp#L392) → [封存前交接](../../../../build/I02-D01-T03/A2/original/Editor/ImGui/AssetThumbnails.cpp#L457) → [上传规划](../../../../build/I02-D01-T03/A2/original/Editor/ImGui/UiTextures.cpp#L176) → [命令过滤](../../../../build/I02-D01-T03/A2/original/Editor/ImGui/UiRenderer.cpp#L416) → [帧提交](../../../../Runtime/Frame.cpp#L1109)和[逐项确认](../../../../build/I02-D01-T03/A2/original/Editor/ImGui/UiTextures.cpp#L725)。共享登记另查[文档](../../../../Editor/Session/SceneDocumentAssets.cpp#L108)、[属性](../../../../Editor/Commands/PhysicalEdits.cpp#L337)和[受理结果](../../../../build/I02-D01-T03/A2/original/Editor/Session/AssetBrowser.cpp#L560)。

<a id="a2-checks"></a>
### A2 · 复验入口与限制

B 写入前在仓库根执行。第一条核对工作区、原件、安装与证据身份。第二条独立核对任务、名称反例、压力、回执和实际客户区像素。复跑设备检查另用独立输出，避免覆盖原件。

```powershell
python -X utf8 -B build/I02-D01-T03/A2/candidate.py
python -X utf8 -B build/I02-D01-T03/A2/verify.py
openspec validate preview-project-textures-and-exr --type change --strict
openspec validate --all --strict
```

- **正式搬移版**　Windows x64、VS 2022、静态 CRT Release、RTX 4080 Laptop。独立设置、1280 × 720、96 DPI。[默认 GL](../../../../build/I02-D01-T03/A2/native-gl/actions.json) 和[显式 VK](../../../../build/I02-D01-T03/A2/native-vk/actions.json) 各 16 张图，退出码 0。Pattern 的 Color 和 Data 中灰分别为 128、188，[卸载并刷新](../../../../build/I02-D01-T03/A2/native-vk/unloaded.png)后仍显示 Load 提示。[正式短采样](../../../../build/I02-D01-T03/A2/bench.log)按随包参考场景核对程序、5 包和提交，GL 621.01 票据 228、229，VK 驱动原值 2604679168 票据 263、264。
- **隔离驱动**　[链接](../../../../build/I02-D01-T03/A2/link.ps1)读取正式库表。在 A2 根运行 `review.exe history`、`grid.exe`、`unload.exe` 和 `review.exe ok` / `review.exe fail`，后两项附加 `vk` 切换后端。使用[压力驱动](../../../../build/I02-D01-T03/A2/budget.py)及[链接入口](../../../../build/I02-D01-T03/A2/link-budget.ps1)，`T03_MODE` 取 `slots bytes short pinned full alloc` 中一项，`budget.exe --hidden --backend=opengl --width=1280 --height=720 --project=<A2/cards 绝对路径>`，另端用 `vulkan`。正式窗口使用 [interact.py](../../../../build/I02-D01-T03/A2/interact.py) 的 `default` 或 `vulkan` 加全新输出目录名。
- **交错与退出**　[GL](../../../../build/I02-D01-T03/A2/stress-opengl/receipt.log) 与 [VK](../../../../build/I02-D01-T03/A2/stress-vulkan/receipt.log) 对照 47 项滚动、目录换代、隐藏、同名换根和旧拾取。峰值 32 项、4 作业、预留 4,980,736 B。切根时有 2,097,152 B 已驻留和 262,144 B 作业预留，换根后由 1024 × 512 换为 512 × 1024，退出拾取、截图在途均为零。
- **检查边界**　Git 暂存与未暂存差异检查通过，OpenSpec 单项与全量严格校验通过，全量 58/58。卸载历史和 ImGui 网格点击为 CPU 检查。卸载驱动的首版编译日志和移走文件的失败回执仅作排查，修正用例以 [unload.cpp](../../../../build/I02-D01-T03/A2/unload.cpp) 及 unload2.log 为准。隔离网格驱动沿用未调用的重命名入口，保留 C4715，正式构建无该警告。
- **限制**　分配拒绝、登记和 UI 表压力、路径存量、故障前缀、交错时序与截图组合为受控检查。设备消费和提交实跑。GL 完成值字段为 0，核对实际票据、接受结果、槽复用、读回和退出。原生大小写改名实跑，大小写敏感邻项用规则输入。仅本机 Release 与 96 DPI，未跑 Debug、跨屏、原生大小写敏感目录、设备丢失、其它硬件或 A1 全矩阵。无整机内存峰值或性能结论。

<a id="a1"></a>
### A1 · 实际输入与消费者

- [原件](../../../../build/I02-D01-T03/original/)与清单使用相对仓库根的路径，记录 32 份差异输入的原字节 SHA-256。19 项产品和构建输入键为 `dae4ce7997dfb1efbf99965a4197e9628f2eefc3837fb669c4e2f437156e37d6`。开发和搬移 exe SHA-256 为 `54a0769491fbe702ef660c24d81dfa312fcdfee6c02097fd8a2e0be567438ec0`。随包 Readme 与工作区指南一致。
- **未暂存 23**　Engine/Asset 的 AssetManager 头与实现，Editor 下的 CMakeLists.txt、Diagnostics/Panels.cpp、ImGui 的 AssetThumbnails、UiRenderer、UiTextures 三对头和实现、Panels 的 AssetPanel 头与实现、DirectoryView.cpp、Workspace.hpp、Session 的 AssetBrowser 头与实现，另有 Runtime/Runtime.md、Docs 下的 Architecture/Scene.md、Architecture/Output.md、Build.md、Iteration.md、Iteration/Active/I02-ProjectAssets.md 和本单。
- **未跟踪 9**　[PreviewPixels.hpp](../../../../Editor/ImGui/PreviewPixels.hpp) 与[实现](../../../../Editor/ImGui/PreviewPixels.cpp)，以及本 change 的 .openspec.yaml、proposal、design、tasks 和三份增量。无暂存。新源文件已进入 [Editor 目标](../../../../build/I02-D01-T03/original/Editor/CMakeLists.txt#L78)，需连同 change 一起核对。测试材料均在本机 [T03](../../../../build/I02-D01-T03/)。
- **读取与操作**　[实际目录及解码](../../../../build/I02-D01-T03/original/Engine/Asset/AssetManager.cpp#L228)消费 Core 的根、查找规则和字节指纹，复用 ImageDecode、EnvironmentDecode。[卸载意图](../../../../build/I02-D01-T03/original/Editor/Session/AssetBrowser.cpp#L140)与[当前资格](../../../../build/I02-D01-T03/original/Editor/Session/AssetBrowser.cpp#L336)连接[目录](../../../../build/I02-D01-T03/original/Editor/Panels/DirectoryView.cpp#L560)、[大图](../../../../build/I02-D01-T03/original/Editor/Panels/AssetPanel.cpp#L177)及[会话的正式操作](../../../../Editor/Session/EditorSession.cpp#L1713)。注意大小写别名、目录重排、同位置替换及正式加载失败，核对未被选中的来源不能接走旧激活。
- **显示与寿命**　[图像滤波](../../../../build/I02-D01-T03/original/Editor/ImGui/PreviewPixels.cpp#L55)与[需求](../../../../build/I02-D01-T03/original/Editor/ImGui/AssetThumbnails.cpp#L353)交给[作业及缓存](../../../../build/I02-D01-T03/original/Editor/ImGui/AssetThumbnails.cpp#L407)。检查曝光、版本、同名切根、隐藏收拢和 [Resources](../../../../build/I02-D01-T03/original/Editor/Diagnostics/Panels.cpp#L492)。[布局封存](../../../../Editor/Session/EditorSession.cpp#L1156)后由[规划](../../../../build/I02-D01-T03/original/Editor/ImGui/UiTextures.cpp#L171)及[命令过滤](../../../../build/I02-D01-T03/original/Editor/ImGui/UiRenderer.cpp#L416)处理可选额度。沿[实际提交](../../../../Runtime/Frame.cpp#L1109)核对[逐请求确认](../../../../build/I02-D01-T03/original/Editor/ImGui/UiTextures.cpp#L684)、[解除逻辑身份](../../../../build/I02-D01-T03/original/Editor/ImGui/UiTextures.cpp#L159)和[切根清理](../../../../Editor/Session/EditorSession.cpp#L849)。

<a id="a1-checks"></a>
### A1 · 复验入口、证据与限制

从仓库根在写注释或更新交接前运行。第一项对照候选、工作区、26 份链接库、10 份 Runtime 对象、439 份安装文件及登记的证据。第二项核对原始回执、程序身份、窗口像素及截图关系。独立审查另按风险选择操作。变更后用清单和原件核对新增差异，勿重写 A1 快照。

```powershell
python -X utf8 -B build/I02-D01-T03/candidate.py
python -X utf8 -B build/I02-D01-T03/audit.py
openspec validate preview-project-textures-and-exr --type change --strict
openspec validate --all --strict
```

- **对照**　[驱动链接](../../../../build/I02-D01-T03/link.ps1)读取正式目标的库列表。定向输入与输出为 [reader](../../../../build/I02-D01-T03/reader2.log)、[unload](../../../../build/I02-D01-T03/unload.log)、[filter](../../../../build/I02-D01-T03/filter.log)、[rows](../../../../build/I02-D01-T03/rows.log)、[popup](../../../../build/I02-D01-T03/popup.log)、[controls](../../../../build/I02-D01-T03/controls.log)、[slots](../../../../build/I02-D01-T03/slots.log) 和 [history](../../../../build/I02-D01-T03/history.log)。同名 cpp 仅用于开发检查。rows、controls 基于 T02 A3 的输入。正式产品不消费这些文件。另行复跑请使用独立输出与用户目录。
- **实际操作**　[窗口驱动](../../../../build/I02-D01-T03/live.py)逐次记录程序、参数、动作和原始 RGB 摘要。T02 r4 需 Load，A1 未加载即有[网格](../../../../build/I02-D01-T03/gl2/grid.png)、[颜色](../../../../build/I02-D01-T03/gl2/color.png)、[线性数据](../../../../build/I02-D01-T03/vkcolor/data.png)和[独立曝光](../../../../build/I02-D01-T03/vk1/exp.png)。核对[显式恢复](../../../../build/I02-D01-T03/again2/registered.png)、[切根动作](../../../../build/I02-D01-T03/switch1/actions.json)、[窄窗](../../../../build/I02-D01-T03/small3/enlarged.png)和[故障恢复](../../../../build/I02-D01-T03/repair1/fixed.png)。按[指南](../../../../Runtime/Runtime.md#asset-preview)可从任意独立测试项目复验。
- **两端设备**　[上传额度](../../../../build/I02-D01-T03/pressure.hpp)为受控边界。[压力与切根 GL](../../../../build/I02-D01-T03/stress-opengl/receipt.log)和 [VK](../../../../build/I02-D01-T03/stress-vulkan/receipt.log)核对 32 项、4 槽和在途退出。[受控失败 GL](../../../../build/I02-D01-T03/after-opengl/receipt.log) 的票据 5 不确认，6 恢复。[VK](../../../../build/I02-D01-T03/after-vulkan/receipt.log)取消无渲染票据，5 恢复。正式短采样和[三源对照](../../../../build/I02-D01-T03/audit.log)分开记录。按核对实际身份所需读取已登记产物。
- **限制**　单机 RTX 4080 Laptop，Windows x64 静态 CRT Release，96 DPI。受控作业次序、注入失败和截图组合使用隔离副本。正式窗口核对实际操作。未实跑原生大小写敏感目录、Debug、跨屏、设备丢失或其它设备。逻辑额度不代表进程或整卡峰值，无提速结论。T02 的历史证据仅作基线，不替代本轮。

<a id="b1"></a>
### B1 · 2026-12-30 独立首审

**候选**　前置 [T02 已归档](../2026-12-30-browse-project-assets-and-open-scenes/tasks.md#archive-result)。按[计划](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t03)、[试用 23](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)、三份主规格及本 change 增量审查 A1/r1。写入前核对上表 HEAD、分支和全部 32 份差异输入。运行 [A1 两项脚本](#a1-checks)，原件、19 项产品与构建输入键、两份 exe、26 库、10 个 Runtime 对象、439 个安装文件、264 项证据均按字节匹配。清单 SHA-256 为 `ef930648126367f1144ee013ef6796b8f45c80f5a116a7c55014ed6e77b9ac10`。清单内 change 名有误，见 [CR-006](#cr-006)。已按任务入口与实际路径独立定位本轮，保留 A1 原件。

**正式程序实跑**　用 [B1 驱动](../../../../build/I02-D01-T03/B1/interact.py)从无关目录启动搬移版 r1，各自隔离用户目录。对照[默认 OpenGL](../../../../build/I02-D01-T03/B1/native-gl/actions.json)和[显式 Vulkan](../../../../build/I02-D01-T03/B1/native-vk/actions.json)各 8 张客户区 RGB 及退出码 0。甲项目搜索 Range，Preview 拖动、松开、复位、Esc，再搜索 Pattern，选中、Grid、Preview、切换用途、Esc、Load、Unload、重选并刷新。

- 中灰样本 (302,206) 从 [sRGB 128](../../../../build/I02-D01-T03/B1/native-gl/color.png) 到 [Data 188](../../../../build/I02-D01-T03/B1/native-vk/data.png)。透明区域的数据 RGB 为 (182,219,122)，棋盘和上下方向可辨。复位后 912 × 456 全景区域逐字节恢复，拖动中的读数见 CR-005。正常卸载再刷新仍为[类型占位](../../../../build/I02-D01-T03/B1/native-vk/unloaded.png)，有 Load 恢复提示。
- **B1 受控检查**　以[正式链接清单](../../../../build/I02-D01-T03/B1/compile.ps1)构建隔离驱动。读取、作业、分配失败、目录网格、历史容量和共享槽压力见下列条目。[正常 GL](../../../../build/I02-D01-T03/B1/gl-ok.log) 和 [VK](../../../../build/I02-D01-T03/B1/vk-ok.log) 取得 1024 × 512 预览像素，未建立正式登记，空需求后待办与预留均归零。该检查只验证 CPU 交接。槽压力使用[隔离的宿主和会话驱动](../../../../build/I02-D01-T03/B1/budget.py)，实际执行与提交，未改产品源码。
- **匹配复用**　复查 A1 的 12 次运行和 50 张原始截图，含 T02 基线。核对[同名切根操作](../../../../build/I02-D01-T03/switch1/actions.json)及甲乙指纹，失败保留原项，成功显示乙的 128 × 256 图。检查 [GL](../../../../build/I02-D01-T03/stress-opengl/receipt.log) 和 [VK](../../../../build/I02-D01-T03/stress-vulkan/receipt.log) 的目录换代、隐藏、4 槽与改版，核对实际[失败前缀](../../../../build/I02-D01-T03/after-opengl/receipt.log)和[宿主取消](../../../../build/I02-D01-T03/after-vulkan/receipt.log)。GL 票据 5 未获确认，6 恢复。VK 无渲染票据，5 恢复。两端三源对照各自的 SceneHDR 和 ViewOutput 不变，FrameOutput 改变。沿[会话封存](../../../../Editor/Session/EditorSession.cpp#L1156)、[命令过滤](../../../../build/I02-D01-T03/A2/before/Editor/ImGui/UiRenderer.cpp#L416)、[实际提交](../../../../Runtime/Frame.cpp#L1109)和[逐请求确认](../../../../build/I02-D01-T03/A2/before/Editor/ImGui/UiTextures.cpp#L687)核对。设备信息沿用对应[正式采样](tasks.md#a-checks)的 RTX 4080 Laptop 报告。
- **限制**　未重跑 A1 全矩阵，未做 Debug、跨屏、原生大小写敏感目录、设备丢失或其它硬件验证。受控输入和窗口操作分别记录。没有帧率、整卡或进程峰值结论。B1 仅有说明改动和首审记录，未重建正式产品。A1 脚本校验的是写入前状态。当前 [B1 清单](../../../../build/I02-D01-T03/B1/inputs.json) 用 `python -X utf8 -B build/I02-D01-T03/B1/verify.py` 核对输入、回执和 RGB，保留已知反例，不代表签收。A2 请另存新候选及实测结果。

**复验入口**　在仓库根用 [compile.ps1](../../../../build/I02-D01-T03/B1/compile.ps1) 分别编译 `review` 和 `grid`，受控槽位用 [budget.py](../../../../build/I02-D01-T03/B1/budget.py) 生成隔离副本后运行 [link-budget.ps1](../../../../build/I02-D01-T03/B1/link-budget.ps1)。驱动锁定 r1 输入。复验新候选时在独立目录更新库、程序和素材身份，另设用户目录，保留原回执。

- 在 B1 目录中，`review.exe history` 使用新建的测试项目，`review.exe ok` 和 `review.exe fail` 对照单次分配失败，`grid.exe` 使用 cards 目录。历史及正常 GL 检查完成后，仅调整故障探针在截获访问冲突时立即结束。首版[故障后继续执行的结果](../../../../build/I02-D01-T03/B1/gl-fail.log)不作队列泄漏证据。网格驱动复用了该文件的辅助函数，[未调用的重命名入口有 C4715 警告](../../../../build/I02-D01-T03/B1/grid.build.log)。
- `budget.exe --backend=opengl --hidden --width=1280 --height=720 --poll-limit=520 --project=<cards 绝对路径>`，另一端用 `--backend=vulkan`。正式窗口用 `python -X utf8 -B interact.py default <新目录名>`，另一端用 `vulkan`。两种检查均从 B1 目录调用。
- `git diff --check`、暂存差异检查、change 单项与全量 OpenSpec 严格校验通过，全量 58/58。计数仅用于核对工件。

<a id="问题与整改"></a>
## 审查发现与整改

各条先列 B1 对 A1/r1 的发现，随后保留 A2 修正和 B2 对 r2 的复核。B2 新增位置按补注释后的工作区。

<a id="cr-001"></a>
### CR-001 [P1] 预览显示副本分配失败会使编辑器访问空地址

- **位置与依据**　[State::Publish](../../../../build/I02-D01-T03/A2/before/Editor/ImGui/AssetThumbnails.cpp#L302) → [ImTextureData::Create](../../../../ThirdParty/imgui/imgui_draw.cpp#L3732)。按[外部资源申请约定](../../../../.agents/skills/physara-cpp/SKILL.md)和[预览失败退路](specs/editor-asset-browser/spec.md#L11)，可选内容分配失败须保住工作区。已有[图标分配](../../../../Editor/ImGui/EditorIcons.cpp#L174)处理了此版本的限制。
- **触发与影响**　[隔离驱动](../../../../build/I02-D01-T03/B1/review.cpp)对合法 Pattern.png 请求长边 1024 的放大图。只让 ImGui 分配器对 2,097,152 B 返回一次空指针。固定库在断言后直接 `memset`，Release 在 `Use` 内触发 [0xC0000005](../../../../build/I02-D01-T03/B1/gl-guard.log)，到不了后续复制或 C++ 异常退路。可能中断整个编辑会话，丢失未保存工作。正常分配对照成功。故障进程由探针截获后以 10 退出，不据此推断故障后队列状态。
- **修正与复验**　创建显示副本前处理可失败的像素申请，未成功时不登记半成品，保留有界原因与恢复途径。分别重放正常和单次拒绝，核对其它卡片、基本操作和已发引用，确认失败后无假成功、额度可退、后续合法请求能显示。
- [x] A 已整改并自检
- **A2 修正与证据**　确认。固定库在返回前写入分配结果。[先检查再复制](../../../../build/I02-D01-T03/A2/original/Editor/ImGui/AssetThumbnails.cpp#L169)，失败仅留原因，30 次布局帧后仍有需求才重试。[GL](../../../../build/I02-D01-T03/A2/guard-gl-fail.log) 与 [VK](../../../../build/I02-D01-T03/A2/guard-vk-fail.log) 各拒绝一次 2,097,152 B，失败时仅另一图占 8192 B，随后恢复 1024 × 512，隐藏后待办和预留均为零。[正常 GL](../../../../build/I02-D01-T03/A2/guard-gl-ok.log) 与 [VK](../../../../build/I02-D01-T03/A2/guard-vk-ok.log) 无拒绝。[设备 GL](../../../../build/I02-D01-T03/A2/final-alloc-opengl/receipt.log) 和 [VK](../../../../build/I02-D01-T03/A2/final-alloc-vulkan/receipt.log) 确认原小图身份仍有效，正常提交继续，新图重试获有效身份。
- [x] B 已复核通过
- **B2 通过**　[GL](../../../../build/I02-D01-T03/B2/guard-opengl.log) 与 [VK](../../../../build/I02-D01-T03/B2/guard-vulkan.log) 重放原 2 MiB 单次拒绝，均取得完整的 1024 × 512 图像，退出前待办和预留为零。[再连续拒绝两次](../../../../build/I02-D01-T03/B2/boundary-gl.log)，GL 在第 3、35、67 轮申请，[VK](../../../../build/I02-D01-T03/B2/boundary-vk.log) 为 15、59、103，均保留相邻小图并在第三次成功。[OpenGL](../../../../build/I02-D01-T03/B2/alloc-opengl.log) 和 [Vulkan](../../../../build/I02-D01-T03/B2/alloc-vulkan.log) 均继续提交，旧图身份仍有效，重试获新身份。已补充失败所有权及重试计数说明。

<a id="cr-002"></a>
### CR-002 [P2] 卸载历史超限后其它消费者可提前恢复该来源的预览

- **位置与依据**　[RememberUnload](../../../../build/I02-D01-T03/A2/before/Editor/Session/AssetBrowser.cpp#L143)、[PreviewBlock](../../../../build/I02-D01-T03/A2/before/Editor/Session/AssetBrowser.cpp#L340)、[RequestVisible](../../../../build/I02-D01-T03/A2/before/Editor/ImGui/AssetThumbnails.cpp#L382)。[卸载场景](specs/editor-asset-browser/spec.md#L27)和[准入设计](design.md#sources)要求保留主动卸载意图。另有[文档读取](../../../../Editor/Session/SceneDocumentAssets.cpp#L108)和[属性操作](../../../../Editor/Commands/PhysicalEdits.cpp#L337)可请求同一登记。
- **触发与影响**　[实测](../../../../build/I02-D01-T03/B1/history.log)用两次真实目录发布，通过浏览器意图完成 4096 个不同名称的 Load 和 Unload，改名刷新后再卸载新来源。满额时未记住新来源，仅在登记无效时阻止预览。另一个消费者经 `RequestImage` 获得 CpuReady 后，用户尚未再次 Load，浏览器已返回 `Preparing preview` 并收集 1 个需求。未满对照为 0，显式 Load 后两组均为 1。超限后用户意图被共享登记绕过。
- **修正与复验**　对无法记录的卸载也保守判断，区分其它消费者登记与浏览器明确受理的恢复请求。保持条数及路径限额，不影响真实读者。以相邻容量、路径超限、PNG 和 EXR、同源别名及同根换文档验证，明确 Load 或已受理的 Refresh source 前不恢复，拒绝不解禁，切根清空。
- [x] A 已整改并自检
- **A2 修正与证据**　确认。历史达限后只凭[浏览器受理的完整登记身份](../../../../build/I02-D01-T03/A2/original/Editor/Session/AssetBrowser.cpp#L171)恢复，按服务槽限量，换代不可继承，切根清空。[超限退路](../../../../build/I02-D01-T03/A2/original/Editor/Session/AssetBrowser.cpp#L364)对无法判明的来源保守要求 Load，正式读者不受阻。[两次实际目录发布](../../../../build/I02-D01-T03/A2/history.log)覆盖 4096 加 1 个来源，另一读者就绪时需求 0，明确 Load 后为 1。[PNG 与 EXR](../../../../build/I02-D01-T03/A2/unload2.log)覆盖恰好 1 Mi 个 UTF-16 单元及多 1、改名别名、复用槽、同根 New、拒绝和受理两种动作及切根清空。初测[移走文件](../../../../build/I02-D01-T03/A2/unload.log)仍可受理已有登记，改用单槽服务满额制造真实拒绝。
- [x] B 已复核通过
- **B2 通过**　[两次实际目录发布，4096 条记录再加一项](../../../../build/I02-D01-T03/B2/history.log)，超限后共享读者已就绪，浏览器需求仍为 0，明确 Load 后才为 1。[89 项补充检查](../../../../build/I02-D01-T03/B2/unload.log)覆盖 PNG、EXR、路径额度、大小写别名、换代复用、同根换文档、Load 与 Refresh 拒绝和恢复、切根。复查正式登记代与文档、属性消费者，补充历史不完整及保存许可失败的说明。

<a id="cr-003"></a>
### CR-003 [P2] 无需求的旧预览能一直占住新大图所需的最后一个 UI 槽

- **位置与依据**　[缓存未命中本轮需求时仅清提示](../../../../build/I02-D01-T03/A2/before/Editor/ImGui/AssetThumbnails.cpp#L462)，[PlanUploads](../../../../build/I02-D01-T03/A2/before/Editor/ImGui/UiTextures.cpp#L222) 只为必要创建回收，随后[可见预览检查](../../../../build/I02-D01-T03/A2/before/Editor/ImGui/UiTextures.cpp#L358)直接顺延。对照[存量处理和重试设计](design.md#upload)及[局部退路场景](specs/editor-ui-rendering/spec.md#L11)。
- **触发与影响**　先实际上传小图，再受控登记 60 个额外 View 身份占满 64 槽。撤去小图需求，只保留另一来源的放大图。[GL](../../../../build/I02-D01-T03/B1/slots-opengl.log) 与 [VK](../../../../build/I02-D01-T03/B1/slots-vulkan.log) 均连续 9 次读到 `Preview identity limit`，新图 token 为 0，旧图仍驻留 8192 B，普通窗口继续提交。仅让隐藏小图的来源进入正式加载使旧代失效，新图随即在票据 18 后获得有效身份。稳定输入下没有其它回收触发点。额外身份是受控压力，未在缺省布局自然占满。
- **修正与复验**　若当前需求只受闲置预览阻挡，在安全边界回收足够的旧逻辑身份或字节。保留必要资源、已封存和在途的原引用。两端重放最后一槽及驻留字节临界，保持旧来源不变，新图应能推进。全为必要项时仍局部顺延，解除压力后只上传仍可见项，重查取消和失败前缀。
- [x] A 已整改并自检
- **A2 修正与证据**　确认。[试算可回收存量](../../../../build/I02-D01-T03/A2/original/Editor/ImGui/UiTextures.cpp#L298)同时满足槽与字节才解除必要数量的闲置身份，保留本轮借用和在途所有权。末槽 [GL](../../../../build/I02-D01-T03/A2/final-slots-opengl/receipt.log) / [VK](../../../../build/I02-D01-T03/A2/final-slots-vulkan/receipt.log) 和恰差 8192 B [GL](../../../../build/I02-D01-T03/A2/final-bytes-opengl/receipt.log) / [VK](../../../../build/I02-D01-T03/A2/final-bytes-vulkan/receipt.log) 均无需改旧来源就完成。两端再差 [4 B](../../../../build/I02-D01-T03/A2/final-short-vulkan/receipt.log)、[全必要项](../../../../build/I02-D01-T03/A2/final-full-opengl/receipt.log)、[小图仍可见](../../../../build/I02-D01-T03/A2/final-pinned-vulkan/receipt.log)均先顺延三次，解除后仅现有请求取得身份。[首跑](../../../../build/I02-D01-T03/A2/pinned-opengl/receipt.log)驱动将上轮提示算成本轮结果，改为规划前撤去需求，六组均在两端重放。[GL 失败前缀](../../../../build/I02-D01-T03/A2/prefix-opengl/receipt.log)票据 5 未确认，6 重发确认。[VK](../../../../build/I02-D01-T03/A2/prefix-vulkan/receipt.log)取消无渲染票据，重发票据 5 确认，后续完成值 12。
- [x] B 已复核通过
- **B2 通过**　[GL 末槽](../../../../build/I02-D01-T03/B2/slots-opengl.log)和 [VK 末槽](../../../../build/I02-D01-T03/B2/slots-vulkan.log)均保留旧来源不变，新图取得不同代的有效身份。两端恰缺 8192 B 时可回收。[再缺 4 B](../../../../build/I02-D01-T03/B2/short-vulkan.log)、[旧图仍被借用](../../../../build/I02-D01-T03/B2/pinned-opengl.log)及[全为必要项](../../../../build/I02-D01-T03/B2/full-vulkan.log)各连续顺延三次，解除后恢复。核对 A2 失败回执与实际图导出，未见旧代冒领或错误确认。补充试算参数、绘制借用和退休说明。

<a id="cr-004"></a>
### CR-004 [P2] 可见预览名额分配与换位提示（B1 首项挤掉末两图，B2 超额项误报准备中）

- **位置与依据**　[DrawEntry](../../../../build/I02-D01-T03/A2/before/Editor/Panels/DirectoryView.cpp#L574) → [RequestVisible](../../../../build/I02-D01-T03/A2/before/Editor/ImGui/AssetThumbnails.cpp#L392)。对照[可见项推进](specs/editor-asset-browser/spec.md#L25)和[32 项预算](design.md#budget)。只要存在选择，普通项就按 30 个名额判断，计数中已包含前面选中的卡片，未打开放大图也固定扣减。
- **触发与影响**　[ImGui 网格驱动](../../../../build/I02-D01-T03/B1/grid.cpp)设为 Grid、Size 5、隐藏树，32 个有效 PNG 排成两行，滚动范围为 0。鼠标单击首项前收集 32 个需求，点击后[连续 12 帧](../../../../build/I02-D01-T03/B1/grid.log)都只收到 pic00 至 pic29，pic30 和 pic31 仍在结果中。选择末项的[独立计数](../../../../build/I02-D01-T03/B1/slots-opengl.log)为 31。未到实际容量就返回受限提示，已有图也无法命中。全裁剪对照为 0。
- **修正与复验**　按本轮实际需要的选中项和放大图分配名额，避免重复预留和越过借用期换槽。用 31、32 及超额可见项对照无选择、首末选择、选中项被过滤和大图开合。总数未超限时所有合格项可推进，超限时选中项有优先权，隐藏不增发。
- [x] A 已整改并自检
- **A2 修正与证据**　确认。[按实际需求收集](../../../../build/I02-D01-T03/A2/original/Editor/ImGui/AssetThumbnails.cpp#L423)，满 32 项才替换末个普通需求。[已借图](../../../../build/I02-D01-T03/A2/original/Editor/ImGui/AssetThumbnails.cpp#L509)本帧仍登记，下次布局让槽。[ImGui 网格](../../../../build/I02-D01-T03/A2/grid.log)点击首项后连续 12 帧均为 32，含末项，全裁剪为 0。[GL](../../../../build/I02-D01-T03/A2/guard-gl-ok.log) 和 [VK](../../../../build/I02-D01-T03/A2/guard-vk-ok.log) 各覆盖 18 组，31、32、34 项，未选、首末选择、选择在结果外及大图开合，均收满可用名额，选中项可推进。
- [x] B 已复核通过
- **B2 未通过，沿 CR-004 退回 A**　原 32 项反例已修复。[实际 ImGui 点击首项](../../../../build/I02-D01-T03/B2/grid.log)后连续 12 帧均为 32，顺序及末项不变，全裁剪为 0。新增的满额换位逻辑仍会给被替换的条目显示错误的等待状态。
  - **正式窗口反例**　搬移版 r2，默认 OpenGL，1280 × 720、96 DPI。[隔离浮窗布局](../../../../build/I02-D01-T03/B2/overflow/start.ini)下搜索 `pic`，Grid、Size 5、隐藏树，35 张有效 PNG 全部可见。[初始](../../../../build/I02-D01-T03/B2/overflow/initial.png)悬停 pic32 显示容量上限。点击 pic32 后，pic31 让出名额却显示 [Preparing preview](../../../../build/I02-D01-T03/B2/overflow/out.png)，[再等 1.6 秒](../../../../build/I02-D01-T03/B2/overflow/later.png)仍相同。相邻 [pic33](../../../../build/I02-D01-T03/B2/overflow/other.png) 正确提示上限，[重选 pic31](../../../../build/I02-D01-T03/B2/overflow/recover.png) 后可恢复。用户无法从该条目判断继续等候是否有用。
  - **位置与依据**　[收集卡片](../../../../build/I02-D01-T03/A3/before/Editor/Panels/DirectoryView.cpp#L574)时缓存未命中即返回[准备中](../../../../build/I02-D01-T03/A3/before/Editor/ImGui/AssetThumbnails.cpp#L446)，[悬停正文](../../../../build/I02-D01-T03/A3/before/Editor/Panels/DirectoryView.cpp#L627)已生成，后到的选中项或大图[覆盖末个普通需求](../../../../build/I02-D01-T03/A3/before/Editor/ImGui/AssetThumbnails.cpp#L437)。[Use](../../../../build/I02-D01-T03/A3/before/Editor/ImGui/AssetThumbnails.cpp#L460) 只按最终集合调度。全局压力有记录，该项却不能区分未准入与真实等待，违反[状态和可查原因](specs/editor-asset-browser/spec.md#L11)及[超额退路](specs/editor-asset-browser/spec.md#L25)。
  - **交叉验证**　[补充驱动](../../../../build/I02-D01-T03/B2/boundary.cpp)在 [GL](../../../../build/I02-D01-T03/B2/boundary-gl.log) 和 [VK](../../../../build/I02-D01-T03/B2/boundary-vk.log) 各稳定 120 轮，pic31 从未进入最终需求，待办和预留均为 0，另外 32 张已借出。选 pic34 再请求大图，pic30、pic31 均可出现同样误报。换位当帧的旧指针仍可读且仅登记一次，隐藏 80 轮无新增待办。
  - **修正与复验**　使每个受限条目的可见提示反映最终准入结果，能辨认容量限制和选中恢复方式。保留已有指针到本帧结束。用[正式操作](../../../../build/I02-D01-T03/B2/wide.py)与上述驱动复验单项和双项换位、重新选择、大图关闭及缩回 32 项。真实排队、失败和上传受限仍须各自如实显示。继续保留原 32 项通过证据。
- **A3 补充整改与自检**　确认 B2 反例。A2 先显示缓存查询结果，后到的选中卡片和大图才替换普通需求。现于[原控件](../../../../Editor/Panels/DirectoryView.cpp#L641)记录悬停，在[大图收集结束](../../../../Editor/Panels/AssetPanel.cpp#L172)后、Use 前按[最终位置](../../../../Editor/ImGui/AssetThumbnails.cpp#L395)生成提示。只把已让出名额的普通项改为上限及选中恢复说明，保留已借图像到本轮结束。其它拒绝、已准入的等待、失败与上传状态沿用原原因。
  - **逐项复现**　35 张图选中 pic32，pic31 在 [GL](../../../../build/I02-D01-T03/A3/gl/later.png) 和 [VK](../../../../build/I02-D01-T03/A3/vk/later.png) 上等待 1.6 秒后，第二行仍与 [B2 的真实上限提示](../../../../build/I02-D01-T03/B2/overflow/initial.png)逐字节一致。重选后 [pic31 恢复](../../../../build/I02-D01-T03/A3/gl/current.png)。改选 pic34 并[放大](../../../../build/I02-D01-T03/A3/vk/enlarged.png)，Esc 后 [pic30 恢复](../../../../build/I02-D01-T03/A3/vk/closed-30.png)，[pic31 仍受限](../../../../build/I02-D01-T03/A3/vk/closed-31.png)。筛回 [32 项](../../../../build/I02-D01-T03/A3/subset-gl/back32.png)并[选首项](../../../../build/I02-D01-T03/A3/subset-gl/first32.png)，末图仍可用。损坏 PNG 在[网格](../../../../build/I02-D01-T03/A3/subset-gl/failure.png)和[列表](../../../../build/I02-D01-T03/A3/subset-gl/failure-list.png)保留实际解码原因。
  - **相邻回归**　[GL](../../../../build/I02-D01-T03/A3/boundary-gl.log) 与 [VK](../../../../build/I02-D01-T03/A3/boundary-vk.log) 各核对单换、双换各 120 轮。最终集合外无准备中误报，换位当帧旧图仍可读且只登记一次。验证真实排队、两次分配拒绝后恢复、大图关闭、31 加 1、筛选排除当前选择及隐藏 80 轮零待办和预留。[原网格点击](../../../../build/I02-D01-T03/A3/grid.log)连续 12 帧为 32，全裁剪为 0。[场景选择器与共用提示](../../../../build/I02-D01-T03/A3/chooser.log)悬停和移开正常。压力与限制见 [A3 复验](#a3-checks)。保留原 A 勾选，待 B 核实。

- **B3 复核通过，关闭 CR-004**　[32 项原用例](../../../../build/I02-D01-T03/B3/grid.log)实点首项后连续 12 帧保持全部需求及原顺序，末项可见，全裁剪为 0。沿 B2 的同一浮窗布局和同一批 35 张 PNG 复验，未发现新的状态、借用或交互问题。
  - **正式窗口**　选中 pic32，悬停 pic31 后再等 1.6 秒，[GL](../../../../build/I02-D01-T03/B3/gl/later.png) 和 [VK](../../../../build/I02-D01-T03/B3/vk/later.png) 均显示容量上限与选中恢复方式。第二行像素等于 B2 的已知上限提示，区别于旧的准备中提示。[重选](../../../../build/I02-D01-T03/B3/vk/current.png)恢复。选 pic34 并[放大](../../../../build/I02-D01-T03/B3/gl/enlarged.png)，关闭后 [pic30 恢复](../../../../build/I02-D01-T03/B3/gl/closed-30.png)，[pic31 仍受限](../../../../build/I02-D01-T03/B3/gl/closed-31.png)。VK [筛回 32 项](../../../../build/I02-D01-T03/B3/reduced/back32.png)后恢复，损坏 PNG 在[网格](../../../../build/I02-D01-T03/B3/reduced/failure.png)和[列表](../../../../build/I02-D01-T03/B3/reduced/failure-list.png)仍显示同一解码原因。
  - **独立判定**　[另按优先级推导预期集合](../../../../build/I02-D01-T03/B3/matrix.cpp)，覆盖 30 至 35 项、正反序、选择在内或在外、大图和显式卸载。冷缓存只核对收集结果。[1692 组、54990 行](../../../../build/I02-D01-T03/B3/matrix.log)中 1756 行受限，含 520 次让位，840 次卸载拒绝均保留原因。
  - **交接与共用控件**　从 B3 目录重放 A3 [真实宿主驱动](../../../../build/I02-D01-T03/A3/boundary.cpp)。[GL](../../../../build/I02-D01-T03/B3/boundary-opengl.log) 与 [VK](../../../../build/I02-D01-T03/B3/boundary-vulkan.log) 各验证单项及双项换位各 120 帧，借出的旧图本帧只登记一次，稳定后未准入项无准备中提示，待办及预留为零。真实等待、解码失败、连续两次分配拒绝及延迟恢复、隐藏 80 帧均符合预期。实际上传和身份回收另见 [B3 设备压力](#b3)。[场景选择器及普通、禁用控件](../../../../build/I02-D01-T03/B3/chooser.log)悬停和移开正常，选择器未增发预览或操作。

<a id="cr-005"></a>
### CR-005 [P2] EXR 滑块拖动中的曝光读数与实际图像不一致

- **位置与依据**　[DrawPreview](../../../../build/I02-D01-T03/A2/before/Editor/Panels/AssetPanel.cpp#L228) 先以一位小数绘制滑块，再将读数四舍五入到半档交给[滤波](../../../../build/I02-D01-T03/A2/before/Editor/ImGui/PreviewPixels.cpp#L136)。[曝光场景](specs/editor-asset-browser/spec.md#L64)要求当前图与数值匹配。
- **触发与影响**　两端正式窗口用 Range.exr，从 (254,128) 按下拖至 (268,128) 保持不动，等待图像稳定。[GL 按住](../../../../build/I02-D01-T03/B1/native-gl/held.png) 和 [VK 按住](../../../../build/I02-D01-T03/B1/native-vk/held.png) 都显示 1.2 EV，[GL 松开](../../../../build/I02-D01-T03/B1/native-gl/release.png) 和 [VK 松开](../../../../build/I02-D01-T03/B1/native-vk/release.png) 回到 1.0 EV。全景区域逐字节相同，(520,301) 的单位样本一直为 213。按指定高光压缩及 sRGB 编码，1.2 EV 应约为 217。用户会用错误读数判断亮度。
- **修正与复验**　滑块显示、需求键和滤波共用实际生效的 EV。保留半档时在交互期间也显示该档位。两端复验正负非整档、跨档、松开和复位，核对标签、图像、独立曝光和不变的主视图。
- [x] A 已整改并自检
- **A2 修正与证据**　确认。[滑块、读数和滤波](../../../../build/I02-D01-T03/A2/original/Editor/Panels/AssetPanel.cpp#L226)共用半档整数。对照[标签摘录，左 GL 右 VK](../../../../build/I02-D01-T03/A2/labels.png)和[GL](../../../../build/I02-D01-T03/A2/native-gl.log) / [VK](../../../../build/I02-D01-T03/A2/native-vk.log)原始窗口。B1 同位置[按住](../../../../build/I02-D01-T03/A2/native-gl/plus-held.png)和[松开](../../../../build/I02-D01-T03/A2/native-gl/plus-release.png)均为 1.0 EV、213。−1、0、0.5、1.5、2 EV 分别为 156、188、201、223、231。三次拖动的 912 × 456 图像各自按住与松开相同，复位后还原。隔离截图 [GL](../../../../build/I02-D01-T03/A2/shot-opengl/receipt.log) 与 [VK](../../../../build/I02-D01-T03/A2/shot-vulkan/receipt.log) 各六次保存，EXR 前景加入后各端 ViewOutput、SceneHDR 分别逐字节不变，FrameOutput 改变，文档、选择和脏状态不变。
- [x] B 已复核通过
- **B2 通过**　原位置拖动的[按住](../../../../build/I02-D01-T03/B2/vk/plus-held.png)和[松开](../../../../build/I02-D01-T03/B2/gl/plus-release.png)均显示 1.0 EV，单位样本 213。两端各核对六组拖动，含 −1.5 EV、跨半档和正负端点，按住和松开全景逐字节相同，每次复位回到 0 EV、188。[GL 回执](../../../../build/I02-D01-T03/B2/gl.log)和 [VK 回执](../../../../build/I02-D01-T03/B2/vk.log)与正式客户区像素吻合。补充保留控件矩形及复位后绘制读数的原因。

<a id="cr-006"></a>
### CR-006 [P2] A1 候选清单记录了错误的 change 名，原校验仍通过

- **位置与依据**　[清单第 3 行](../../../../build/I02-D01-T03/candidate.json#L3)、[生成脚本](../../../../build/I02-D01-T03/candidate.py#L54)和[当前任务入口](../../../../Docs/Iteration.md#current-stage)。[审查规范](../../../../.agents/skills/physara-review/SKILL.md)要求能追溯候选与对应 change。
- **触发与影响**　`candidate.py` 第 17 行设置 change 名，第 54 行证据循环复用 `name`，第 61 行写入末个目录名 `final-compare`。复验按同一算法比对而通过。清单的路径、程序及原件摘要可独立核对，但按该字段检索会落到错误的 change。
- **修正与复验**　保留 A1 清单、驱动与原件。新候选分开保存 change 和证据目录名，独立对照完整任务编号、当前入口和实际 change 路径。核对新清单明确写出 `preview-project-textures-and-exr`，在副本改错该字段时校验应拒绝。
- [x] A 已整改并自检
- **A2 修正与证据**　确认。A1 的错误字段保留在[原清单](../../../../build/I02-D01-T03/candidate.json#L3)。[新生成器](../../../../build/I02-D01-T03/A2/candidate.py)直接取活动目录名，证据循环使用独立变量。[独立校验](../../../../build/I02-D01-T03/A2/verify.py)核对完整任务号、入口、计划与七份实际工件。[A2 清单](../../../../build/I02-D01-T03/A2/candidate.json#L3)为 `preview-project-textures-and-exr`，仅将副本字段改回 `final-compare` 即拒绝。
- [x] B 已复核通过
- **B2 通过**　从活动入口、计划、七份实际工件与 A2 清单分别核对 change。以[新脚本](../../../../build/I02-D01-T03/A2/verify.py)逐一读取 B2 中仅改错一个字段的独立副本，`final-compare`、`I02-D01-T02`、`A1/r1` 均[拒绝](../../../../build/I02-D01-T03/B2/prepare.log)。A1 原件及其错误字段保留，A2 字段和真实输入一致。无产品注释改动。

## B 的注释覆盖

**B3 最终复核**　通读 A3 变化的七份完整第一方文件，保留 B1、B2 的有效说明。下列补注与实际行为一致，原 CR 涉及的说明缺口均已复查。

- [AssetThumbnails.hpp](../../../../Editor/ImGui/AssetThumbnails.hpp#L42) 和[实现](../../../../Editor/ImGui/AssetThumbnails.cpp#L468)补充同轮需求顺序及失败正文借用期。保留普通卡片只会被原位换成优先项的说明。核对至 [EditorSession](../../../../Editor/Session/EditorSession.cpp#L1156)，布局结束才调用 Use。
- [DirectoryView.hpp](../../../../Editor/Panels/DirectoryView.hpp#L27) 和[实现](../../../../Editor/Panels/DirectoryView.cpp#L777)区分持有的显示路径、借用的状态与全裁剪时的清空。[AssetPanel](../../../../Editor/Panels/AssetPanel.cpp#L290)说明大图可直接显示返回状态。卡片在[大图收集后](../../../../Editor/Panels/AssetPanel.cpp#L174)核对，[场景选择器](../../../../Editor/Panels/DocumentPanel.cpp#L163)在目录内完成。
- [PanelUi.hpp](../../../../Editor/Panels/PanelUi.hpp#L75) 和[实现](../../../../Editor/Panels/PanelUi.cpp#L298)补充提示正文、空文本和禁用项的悬停条件。保留原控件命中判断、显示转义和按主窗口折行的解释。

**B2 复核范围**　通读本次变化的五份完整文件，复查直接消费者。下表保留 B1 覆盖记录，B2 补注及仍需复查处如下。

- [AssetThumbnails.cpp](../../../../Editor/ImGui/AssetThumbnails.cpp#L170) 补齐显示副本失败时的所有权、四项缓存字段、倒计时、末项替换与两轮借用的区别。CR-004 后仍须核对实际调度与条目提示的产生时机。
- [AssetBrowser.cpp](../../../../Editor/Session/AssetBrowser.cpp#L171) 补齐显式许可分配失败和历史不完整的分支。按登记槽与代核对，已有记录仍按来源匹配。
- [UiTextures.hpp](../../../../Editor/ImGui/UiTextures.hpp#L181) 和[实现](../../../../Editor/ImGui/UiTextures.cpp#L299) 说明槽缺口与总字节的区别、不得回收的借用集合和试算生效边界。[AssetPanel.cpp](../../../../Editor/Panels/AssetPanel.cpp#L226) 补充整数滑块与 EV 读数分开绘制的原因。三处未发现新的说明缺口。

### B1 覆盖记录

| 文件或模块 | 职责与接口合同 | 流程、失败状态与剩余缺口 |
|---|---|---|
| [AssetManager.hpp](../../../../Engine/Asset/AssetManager.hpp) 与 [实现](../../../../Engine/Asset/AssetManager.cpp) | 补只读输入的配对、线程、单文件额度、取消与服务寿命。保留正式登记、别名归并与发布说明 | 追到 Core 的实际文件句柄、目录规则、同次读取指纹及 ImageDecode、EnvironmentDecode。正式读者和独立快照分开，当前无说明缺口 |
| [AssetBrowser.hpp](../../../../Editor/Session/AssetBrowser.hpp) 与 [实现](../../../../Editor/Session/AssetBrowser.cpp) | 补成功卸载、双侧名称证据、超限状态和请求受理条件。保留原候选、计划、文档与 GPU 退出说明 | 复核同根文档、切项目和其它消费者。CR-002 修正后复查恢复资格 |
| [AssetPanel.hpp](../../../../Editor/Panels/AssetPanel.hpp) 与 [实现](../../../../Editor/Panels/AssetPanel.cpp)、[DirectoryView.cpp](../../../../Editor/Panels/DirectoryView.cpp)、[Workspace.hpp](../../../../Editor/Panels/Workspace.hpp) | 补弹层作用域、目标换代、半档单位、源比例、当前行拼写和需求封存。保留导航、裁剪、确认与失焦说明 | 追到 Workspace、EditorSession 的弹层输入归属、选择和提交顺序。CR-004、005 后复看名额与曝光 |
| [PreviewPixels.hpp](../../../../Editor/ImGui/PreviewPixels.hpp) 与 [实现](../../../../Editor/ImGui/PreviewPixels.cpp)、[Editor 目标](../../../../Editor/CMakeLists.txt) | 补用途、有效尺寸、行序、边界归一化、覆盖率、sRGB 编解码、单位白和模块归属 | 核对滤波与 UI 采样职责。保留已采纳的线性混合及提交说明。曝光步长若改需同步说明 |
| [AssetThumbnails.hpp](../../../../Editor/ImGui/AssetThumbnails.hpp) 与 [实现](../../../../Editor/ImGui/AssetThumbnails.cpp)、[Panels.cpp](../../../../Editor/Diagnostics/Panels.cpp) | 补状态借用期、作业所有权、迟到包判定、像素与逻辑驻留口径、登记和清理顺序 | 追到 JobQueue 与 Resources 展示。CR-001、003、004 修正后复查分配退路、额度和借用期 |
| [UiTextures.hpp](../../../../Editor/ImGui/UiTextures.hpp) 与 [实现](../../../../Editor/ImGui/UiTextures.cpp)、[UiRenderer.hpp](../../../../Editor/ImGui/UiRenderer.hpp) 与 [实现](../../../../Editor/ImGui/UiRenderer.cpp) | 补可选地址身份、注册和代号预留、顺延返回、同帧重建及失败后状态。保留实际终结写与原生退休说明 | 核对 RenderGraph 活性、导出、颜色交接与两端回执。CR-003 后复查回收与旧引用 |

## B 的验收

<a id="b3-signoff"></a>
### B3 · 2026-12-30 已签收

- **最终版本**　I02-D01-T03，`preview-project-textures-and-exr`，`v2.0@92ecbb6e1d5832e004218863c06b8fbe1ac3e30b` 上的 A3/r3 加 B3 纯注释。相对 A3 另更新本单和 tasks 7.1。暂存 0、未暂存 26、未跟踪 9。[签收清单](../../../../build/I02-D01-T03/B3/inputs.json)记录 35 份输入，22 份产品与构建输入键为 `0bd13caca9c6411201feb660847ab03349f180134689b47eb856ec32de6da46e`。实际程序 SHA-256 为 `77cb3ecfcb41bd13047b5b1bd1a150725575e36dec841dcf5f39f245a80ca770`。实际配置、复验与限制见[交接](#handoff)和 [B3 记录](#b3)。
- **代码正确性已签收**　[CR-004](#cr-004) 两轮反例均已消除，CR-001、002、003、005、006 复验后保留通过。六项全关闭，无撤回、无新增正式问题。范围为项目纹理与 EXR 只读预览、已加载模型材质参考及直接 UI、资产和提交消费路径。T04 几何和 T05 指派不在此结论内。
- **注释可读性已签收**　B1 通读的 18 份 C++ 与 CMake 文件加本轮新增审查的三份，共 21 份。B3 只在七份中新增八行注释。[L0 对照](../../../../build/I02-D01-T03/B3/l0.py)核对 A3 原件、非注释行、宏、指令和续行，10 个 Release 编译单元的 [MSVC /EP 非空行](../../../../build/I02-D01-T03/B3/l0.log)完全一致。沿用 r3 实跑结果，补注后未重建正式程序。

仅勾 B 的 CR-004 和 [7.1](tasks.md#L49)。由 A 执行 8.1–8.3，若产品或构建输入变化，受影响范围交 B 复核。

### B2 · A2/r2 复核未通过

- **版本与处置**　I02-D01-T03，`preview-project-textures-and-exr`，候选 A2/r2。5 项复核通过，CR-004 P2 有稳定反例，退回 A 整改。无误报撤回。保留 A 已勾项、通过证据及 B1/B2 注释。后续复核围绕换位提示、原 32 项可见性、借用期和受影响回归。
- **代码正确性**　未签收。容量分配已改善，被替换的普通项仍将未准入显示成准备中。见 [CR-004](#cr-004) 的正式画面及队列对照。
- **注释可读性**　已补齐本轮说明，待 CR-004 最终版本复查，未签收。[L0](../../../../build/I02-D01-T03/B2/l0.py) 对照 A2 原件，五份文件只有注释变化，指令及续行未改变。首次逐行比较发现四处字段注释前空格保留在 MSVC 输出，限定忽略这四行行尾空格和空行后，9 个 Release 编译单元的[预处理对照](../../../../build/I02-D01-T03/B2/l0.log)一致。未改产品行为，未重建正式程序。

### B1 · A1/r1 首审记录

- **版本与处置**　B1 首审 A1/r1 完成，CR-001 至 CR-006 待 A 逐项整改或说明依据。保留 B 注释及两轮证据，提交新候选交维护者调度复核。
- **代码正确性**　首审未通过。受控分配失败可中断会话，另有卸载、容量、曝光及交接问题。未复核签收。
- **注释可读性**　通读 18 份第一方 C++、CMake 文件及本轮文档、指南和 change。现有流程已补注。[L0 检查](../../../../build/I02-D01-T03/B1/l0.ps1)对照 A1 原件，非注释行、指令、续行及 9 个编译单元的 Release 预处理非空行[相同](../../../../build/I02-D01-T03/B1/l0.log)。未把期望修复写成现状。整改后仍须按表复查，未作最终签收。

A 将最终验证记入 change tasks，按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)留存签收记录后复位。
