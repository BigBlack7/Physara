# Code Review

[当前工作](../../../../Docs/Iteration.md#current-stage) · [审查规范](../../../../.agents/skills/physara-review/SKILL.md) · [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) · [调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)

<a id="handoff"></a>
## 本轮交接

| 项目 | 记录 |
|---|---|
| 状态、轮次与下一责任人 | 2026-12-30 · **[B4 已签收](#b4-signoff)**。[A4/r8](#a4) 经复核及 B4 补注，CR-001 至 CR-005 全部关闭，7.1 完成。下一责任人为 A，待核对签收输入、最终验证、同步与归档 |
| 完整任务编号、change 与审查边界 | [I02-D01-T04](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t04) · [render-model-geometry-thumbnails](proposal.md) · [增量](specs/editor-asset-browser/spec.md) · [设计](design.md) · [任务与实测](tasks.md#a1-checks)。仅已就绪模型的源几何卡片、卸载资格与 UI 交付，保留 T03 图像和 EXR。T05 拖放与 I03 原版大模型整图另行调度 |
| A / B 会话及候选版本 | Agent-A · [A4/r8](#a4)，前次 [A3/r6](#a3)、[A2/r4](#a2)、[A1/r3](#a1)。基准 `v2.0@5c4eb80107d01b039aa49853879e0b81ab978c7c`。开发建议 M，实际调度待确认。Agent-B · [B1](#b1) 首审、[B2](#b2)、[B3](#b3)、[B4](#b4) 复核。B1 暂存 0、未暂存 19、未跟踪 7。A2 与 B2 均为暂存 0、未暂存 24、未跟踪 7。A3、B3、A4 与 B4 均为暂存 0、未暂存 26、未跟踪 7 |
| A 建议的审查档位 | 建议 [X · GPT-6.3 Astra · max](../../../../Docs/Iteration/AgentModels.md#review-tier)。P1 可由一行悬停提示引发。需组合核对 ImGui 排字、同帧整图准入、原生回执和已驻留身份，尤其是首显、截短、受限与恢复 |
| B 实际审查配置 | B1 至 B4 · Codex 独立会话。实际调度档位、具体模型、推理级别均待确认。B2 至 B4 使用 Windows x64、VS 2022、Release /MT、原生 OpenGL 与 Vulkan。B4 的测试与复用边界见[本轮复核](#b4) |
| B 最新复查入口 | [B4 签收清单](../../../../build/I02-D01-T04/B4/inputs.json) · [签收原件](../../../../build/I02-D01-T04/B4/original) · [只读核对](../../../../build/I02-D01-T04/B4/check.py) · [CR-001 关闭依据](#b4-rows) |
| B 历史复查入口 | [B3 输入及证据](../../../../build/I02-D01-T04/B3/inputs.json) · [只读核对](../../../../build/I02-D01-T04/B3/check.py) · [列表反例与复验](#b3-rows)。保留 [B2 输入](../../../../build/I02-D01-T04/B2/inputs.json)、[核对脚本](../../../../build/I02-D01-T04/B2/check.py)与[网格反例](#b2-grid) |
| 检查入口、覆盖与限制 | [A4 输入与限制](#a4) · [列表与悬停复验](#a4-rows) · [A3 输入与限制](#a3) · [回归证据](#a3-grid) · A2 [清单](../../../../build/I02-D01-T04/A2/candidate.json) · [产品差异](../../../../build/I02-D01-T04/A2/delta.diff) · [回归核对](../../../../build/I02-D01-T04/A2/verify.log) · [复核入口和限制](#a2)。A1 [清单](../../../../build/I02-D01-T04/candidate.json) · [动作与命令](../../../../build/I02-D01-T04/commands.json) · [复查](../../../../build/I02-D01-T04/verify.py) · [实测摘要](../../../../build/I02-D01-T04/verify.log) · [限制](tasks.md#a1-limits)。B1 [输入及证据](../../../../build/I02-D01-T04/B1/inputs.json) · [只读核对](../../../../build/I02-D01-T04/B1/check.py) · [首审范围与限制](#b1) |

<a id="a1"></a>
### A1 · 2026-12-30 首审输入

**Git 与候选。** 前置 [T03 已归档](../2026-12-30-preview-project-textures-and-exr/tasks.md#archive-result)。开工时已有两份迭代文档和本 change 的五份提案工件，无其它改动。下表按仓库根计，明细与逐文件 SHA-256 见清单。未改主规格、正式导入器、主渲染器、RHI、Shader 和安装素材。

| 范围 | 本轮文件 |
|---|---|
| 未暂存 · 产品与构建 13 | `Editor/CMakeLists.txt`、`Editor/Diagnostics/Panels.cpp`、`Editor/ImGui/{AssetThumbnails,PreviewPixels}.{cpp,hpp}`、`Editor/Panels/{AssetPanel,DirectoryView}.cpp`、`Editor/Session/AssetBrowser.{cpp,hpp}`、`Editor/Session/EditorSession.cpp`、`Editor/Session/SceneImport.hpp`、`Runtime/Runtime.md` |
| 未暂存 · 文档 6 | `Docs/Architecture/{Scene,Output}.md`、`Docs/Build.md`、`Docs/Iteration.md`、`Docs/Iteration/Active/I02-ProjectAssets.md`、本单 |
| 未跟踪 7 | [ModelPreview.hpp](../../../../Editor/ImGui/ModelPreview.hpp)、[ModelPreview.cpp](../../../../Editor/ImGui/ModelPreview.cpp) 与本 change 下 `.openspec.yaml`、`proposal.md`、`design.md`、`tasks.md`、`specs/editor-asset-browser/spec.md` |

**版本身份。** 15 份产品与构建输入的清单键为 `6ba2c9a6126c80d590a06a458225a14a1380c7b2503d4dd8a2e998c25f3e16bd`，Release 两处程序均为 `a2c411233a5be7f215b435032095911c79503f7570400672d1e5b4980bb3c493`。单项严格校验无问题，全量 58/58。Git 两组 `diff --check` 通过。

**复查入口。** 在仓库根、B 写入前运行下面两条只读命令。第一条比较工作树、`original/`、26 库、10 个 Runtime 对象、两处正式程序、439 份安装文件、夹具和限定证据。第二条独立读取日志与像素，核对采样声明、票据和退出。B 写入后按清单及原件区分注释与产品变化，另设复查输出目录。原件和驱动均在本机 `build/I02-D01-T04/`，清理后需重建。不要将 r1、r2 的过程画面作为 r3 依据。

```powershell
python -X utf8 -B build/I02-D01-T04/candidate.py
python -X utf8 -B build/I02-D01-T04/verify.py
```

**直接消费者与反例。** 从 [AssetBrowser](../../../../Editor/Session/AssetBrowser.cpp#L331)、[手动导入](../../../../Editor/Session/EditorSession.cpp#L218) 对照 [FindRegistered](../../../../Engine/Asset/AssetManager.cpp#L949)、[文档的隐式请求](../../../../Editor/Session/SceneDocumentAssets.cpp#L107) 和 [SceneImport](../../../../Editor/Session/SceneImport.cpp#L34)。从[目录行](../../../../Editor/Panels/DirectoryView.cpp#L585)经[队列](../../../../Editor/ImGui/AssetThumbnails.cpp#L501)追到 [UI 顺延](../../../../Editor/ImGui/UiRenderer.cpp#L416)、[纹理确认](../../../../Editor/ImGui/UiTextures.cpp#L727)与[实际提交](../../../../Runtime/Frame.cpp#L1109)。可先看[多场景与换代](../../../../build/I02-D01-T04/integration.log)、[同图异形](../../../../build/I02-D01-T04/ui-r3-gl/zoom.png)、[驻留受限](../../../../build/I02-D01-T04/ui-r3-gatevulkan/reason.png)和[恢复](../../../../build/I02-D01-T04/ui-r3-gatevulkan/restored.png)，再按风险取两端原始回执。

<a id="b1"></a>
### B1 · 2026-12-30 独立首审

**输入与版本。** T03 归档、计划、活动 change、基准和差异范围与 A1 一致。写入前运行上节两条命令，26 份文件与冻结原件逐字节一致，清单 SHA-256 为 `f3c873ebc9167ede6cd6b69b2306922b59e77532d44c0c19feb522f761d3b80f`。两处程序、26 库、10 个 Runtime 对象、439 份安装文件、264 份夹具和 1092 份登记证据匹配。只取本轮登记项和 B1 自建材料。

| 检查 | 结果与边界 |
|---|---|
| B1 实跑 · CPU 和消费者 | VS 2022 x64，Release /MT，链接已核对的正式库。用[自制 glTF](../../../../build/I02-D01-T04/B1/inputs.py)和[降维对照](../../../../build/I02-D01-T04/B1/bounds.py)经过正式导入、发布和源几何绘制。[probe](../../../../build/I02-D01-T04/B1/probe.cpp)另走 SceneImport 受理、浏览器通知、实例提交及 RequestVisible。[bounds](../../../../build/I02-D01-T04/B1/bounds.cpp)比较相同主体在不同变换下的输出。两者退出 1，分别命中下列反例。手输路径从会话调用的接口重放，未操作文件弹窗 |
| B1 实跑 · 正式编辑器 | 搬移后的 A1/r3，独立项目、工作目录和用户设置，1280×720、96 DPI。按[窗口驱动](../../../../build/I02-D01-T04/B1/window.py)实点筛选、网格、Load、缩放、悬停、scene 输入和切换选中行。以 [OpenGL gl2](../../../../build/I02-D01-T04/B1/gl2/actions.json) 和 [Vulkan vk](../../../../build/I02-D01-T04/B1/vk/actions.json) 为准，均退出 0，9 组客户区 RGB 逐字节一致。Plain 从默认 0 的红方片切到[显式 1 的绿三角](../../../../build/I02-D01-T04/B1/vk/explicit.png)，改选其它模型后[恢复默认 0](../../../../build/I02-D01-T04/B1/gl2/default.png)。首次 gl 试定位点在输入框外，未用来证明切换 |
| B1 实跑 · 共享上传 | [诊断驱动](../../../../build/I02-D01-T04/B1/pressure.py)沿用 A1 的参考场景、隐藏窗口和固定前景方法。独立编译 Main、EditorSession 和 Frame 副本，设置操作时序、前景绘制和回执输出，沿用正式库、两端资源和原有额度。两端分别对照有无卡片，四次均退出 0。CR-001 来自真实准入及提交，普通退出不能说明首帧主图也已发布 |
| 匹配复用 · 来源和有界工作 | 回读 [多 scene 与换代](../../../../build/I02-D01-T04/integration.log)、[Vulkan 对照](../../../../build/I02-D01-T04/integration-vk.log)、[卸载](../../../../build/I02-D01-T04/quota.log)、[光栅](../../../../build/I02-D01-T04/r3-raster.log)与[名额换位](../../../../build/I02-D01-T04/r3-boundary.log)。无默认、越界、外部几何及贴图换代、失败保留实例、取消未退保留 8 MiB、图像和 EXR 同时排队、超限保持 120 帧和缩档恢复有对应记录。重算三档角点与留边。4096 节点、16384 槽、262144 面、16777216 次测试的边界及相邻拒绝沿用 r3 |
| 匹配复用 · 原生交付与隔离 | 复查[图标和受限原因](../../../../build/I02-D01-T04/ui-r3-gatevulkan/reason.png)、[恢复](../../../../build/I02-D01-T04/ui-r3-gatevulkan/restored.png)、[GL 前缀](../../../../build/I02-D01-T04/r3-prefix-opengl/receipt.log)票 5 未确认、票 6 接受，[Vulkan](../../../../build/I02-D01-T04/r3-prefix-vulkan/receipt.log)无票丢弃、票 5 接受。换根时旧纹理和拾取未改投，退出前读回结清。重读 [GL](../../../../build/I02-D01-T04/r3-shot-opengl/receipt.log) 与 [Vulkan](../../../../build/I02-D01-T04/r3-shot-vulkan/receipt.log) 的三源截图和票据。正常余量下各端内部 ViewOutput、SceneHDR 不变，FrameOutput 仅显示卡片组变化。另核对 T02 过滤、T03 用途与 EV 复位、Camera 和桌子。r3 列表一次分批交付差异在刷新后收敛 |

**复查。** 从仓库根执行 `python -X utf8 -B build/I02-D01-T04/B1/check.py` 可核对本次身份、注释差异、图像及反例。通过表示保留了本次观察。B1 注释后 15 份输入键为 `f2a25727529080bf002f77f14617f51253956be01688bebfe26316b470eef3c0`。正式程序与诊断均在补注前验证。14 份 Editor 文件的非注释内容、指令、续行和换行风格核对一致，未重编纯说明变更。暂存和未暂存差异检查、未跟踪文本检查、change 单项与全量严格校验（58/58）通过。

**限制。** 设备与驱动沿用同机 A1 短测记录（RTX 4080 Laptop）。B1 没有重新枚举设备。未覆盖 Debug、其它硬件、跨屏 DPI、设备丢失或系统内存耗尽。未对性能、完整受光、T05 放置或 I03 大模型主图作结论。复验用新目录和新候选构建输入，保留 B1 原件。诊断驱动中指向 A1 原件、库和程序的路径须改接待复核版本。

<a id="a2"></a>
### A2 · 2026-12-30 整改交回

**判断。** 五项均可复现或由本轮核对的 B1 原始输入和回执证实。保留 B1 的发现、注释、配置及未签收结论。A1 首审建议同为 X，基于来源资格、几何和交付风险。A2 逐项依据见 [CR-001](#cr-001) 至 [CR-005](#cr-005)，[本轮任务记录](tasks.md#a2-checks)。B 复核及注释事项仍为 7.1，实际配置待维护者确认。

**版本与差异。** 开工前按 B1 原检查核对 26 份输入、14 份仅补注的 Editor 文件与 93 份首审证据。B1 清单 SHA-256 为 `15f9bc17d286bf777ec9001b3f4f2c89f423d8bad11fe1bbf5f147b1e7fe09ce`。A2 单独保存 [B1 输入副本](../../../../build/I02-D01-T04/A2/before)、[新增范围的基准](../../../../build/I02-D01-T04/A2/baseline)和[八份产品差异](../../../../build/I02-D01-T04/A2/delta.diff)。B1 补注行全部保留。

| 范围 | 相对 B1 的变化 |
|---|---|
| 原候选内 3 份产品文件 | `Editor/ImGui/AssetThumbnails.cpp`、`Editor/ImGui/ModelPreview.cpp`、`Editor/Session/AssetBrowser.cpp` |
| 新增 5 份未暂存差异 | `Runtime/Frame.cpp`、`Editor/Session/UiFrame.hpp`、`Editor/ImGui/UiRenderer.cpp`、`Editor/ImGui/UiTextures.{cpp,hpp}`。请 B 连同改变的原文件作完整注释复查 |
| 文档与工件 | 本单、迭代入口与计划、`Docs/Architecture/Output.md`、当前 change 的 design 和 tasks。未跟踪仍是 [A1](#a1) 的 7 项，未新增正式依赖、Shader 或 RHI 改动 |

**核对入口。** 在仓库根、B 再次写入前执行以下只读命令。第一条核对当前 31 项工作树与冻结副本、历史输入、26 库、10 个 Runtime 对象、439 份安装文件、312 个夹具文件和 1511 项登记证据。第二条重算窗口像素、边界和逐项原始回执。后续写入以清单和副本核对，重放请另设输出，避免覆盖本次证据。

```powershell
python -X utf8 -B build/I02-D01-T04/A2/candidate.py
python -X utf8 -B build/I02-D01-T04/A2/verify.py
```

[独立构建与命令](../../../../build/I02-D01-T04/A2/commands.json) · [输入核对脚本](../../../../build/I02-D01-T04/A2/candidate.py) · [证据核对脚本](../../../../build/I02-D01-T04/A2/verify.py)。20 份产品与构建输入键 `5bd2ff5a0d93ad60b766af3417d2015bdacf65900b7e7716444eb3c998862adf`。A2 开发与搬移 Release 程序均为 `f983b48a731555b56f210bde717148f981e259c35c4881bddf5b4ec6152fe0d0`。A1、B1 清单保留各自的历史口径，现版不套用旧程序回执。

**回归与限制。** 本机 Windows x64，VS 2022、MSVC 19.44.35228、Release /MT，RTX 4080 Laptop，GL 4.6 NVIDIA 621.01，Vulkan 驱动值 2604679168。正式程序做窗口实点与参考短测，隔离程序做共享容量、取消、失败前缀、切根和三源对照。GL 真实触发整图超额，Vulkan 同负载直接通过。两端 Pending 由诊断副本注入。首轮 GL 自动点击误落层级搜索，弃用该轮，以 gl2 和 vk 为准。窗口配对比较排除最底两角各 8×7 像素，完整原图和 RGB 摘要保留。未测 Debug、其它显卡、跨屏 DPI、原生设备丢失或系统级耗尽。未评判性能或原版大模型主视口完整出图。

<a id="b2"></a>
### B2 · 2026-12-30 独立复核 A2/r4

**输入。** 核对当前计划、T03 归档、T04 change 和上述 Git 基准。补注前两次核对 [A2 原件](../../../../build/I02-D01-T04/A2/candidate.json)，清单 SHA-256 为 `12935d1aac6e24c0310529c973ff6731dac6ad2160ed290fb6e809ecd9d9c370`。31 份工作树文件、两处 Release 程序、26 库、10 个 Runtime 对象、439 份安装文件、312 份夹具和 1511 份登记证据一致。按 B1 的 26 份原件及另 5 份 Git 基准复算增量，完整核对 8 份变更代码及文档差异。保留 B1 的 93 份证据。程序及补注前产品键见 [A2](#a2)。

| 范围 | 方法与结果 |
|---|---|
| 独立重放 | 新建 [B2](../../../../build/I02-D01-T04/B2/prepare.py)，以 B1 夹具和驱动链接 A2 正式库。[probe](../../../../build/I02-D01-T04/B2/probe.log) 和 [bounds](../../../../build/I02-D01-T04/B2/bounds.log) 均退出 0。复查 64、128、256 档回执与 128 档 RGBA 原始字节。逐项结论见下 |
| 原生单卡 | [独立诊断副本](../../../../build/I02-D01-T04/B2/pressure.py)重编 Main、EditorSession 和 Frame，沿用 r4 资源、原有额度及正式图编译和提交。4096×4080 的 [GL](../../../../build/I02-D01-T04/B2/gl4080-card/receipt.log) 顺延后与[对照](../../../../build/I02-D01-T04/B2/gl4080-control/receipt.log)同帧保留叠加、发布内容代 2 和 13 次绘制。第二帧身份仍为空，第三帧已确认。[Vulkan](../../../../build/I02-D01-T04/B2/vk4080-card/receipt.log) 首帧直接通过。另在 GL 首帧同时请求 [FrameOutput](../../../../build/I02-D01-T04/B2/gl4080shot-card/receipt.log)，撤回时未录制，重建后只录制一次，两组均保存一张，实看新场景与叠加完整 |
| 原生多卡 | 在 1280×720 隐藏窗口固定 4×4 网格。较宽余量下 [GL 4080](../../../../build/I02-D01-T04/B2/grid4080-card/receipt.log) 首帧顺延，第二帧实测 Pending，第三帧接受，第四帧 16 张均驻留。改为 4125×4060 后出现[可重复的主图拒绝](#b2-grid)。[Vulkan 同负载](../../../../build/I02-D01-T04/B2/gridVK-card/receipt.log) 首帧接受 68,158,242 B，第二帧全部驻留 |
| 版本匹配复用 | 重跑 [A2 证据核对](../../../../build/I02-D01-T04/A2/verify.py)，回看[阈值和轮廓](../../../../build/I02-D01-T04/A2/gl2/combined.png)、[手输](../../../../build/I02-D01-T04/A2/fileGL/entered.png)、[恢复](../../../../build/I02-D01-T04/A2/fileVK/resolved.png)、[受限图标](../../../../build/I02-D01-T04/A2/ui-wait-opengl/reason.png)和[重新接受](../../../../build/I02-D01-T04/A2/ui-wait-vulkan/ready.png)。另按完整 RGB 比较，9 对网格、3 对灰阶、5 对注入等待画面每对分别仅 36、22、12 个像素不同，均在底部两角。9 对手输画面仅不同路径的输入帧有差异。复核 4074 / 4075 / 4091 准入、失败前缀与票据、三源截图、换根、取消、图像与 EXR 及有界工作记录 |

**复查与限制。** 仓库根执行 `python -X utf8 -B build/I02-D01-T04/B2/check.py`，通过表示包含反例在内的记录与本轮一致。B2 补注后 20 份产品与构建输入键为 `fbfa717d58f26e998155a7ff3cfc934fb9cfdca74dd3e1fce9a404634cb62062`。[原件](../../../../build/I02-D01-T04/B2/original)与清单只供交接。正式窗口实点与设备驱动信息复用 A2，B2 自跑的是 CPU 驱动和隐藏窗口诊断副本，未重新枚举硬件。多卡布局与动作由驱动固定，未在原版窗口手动撞限。运行均在补注前，纯注释按 L0 核对。未覆盖 Debug、其它设备、跨屏 DPI、设备丢失或系统内存耗尽，不作性能或 I03 原版大模型主图结论。

<a id="a3"></a>
### A3 · 2026-12-30 整改交回 A3/r6

**范围。** 开工先按 [B2 原入口](../../../../build/I02-D01-T04/B2/check.py)核对 31 份输入和 146 份证据。[B2 清单](../../../../build/I02-D01-T04/B2/inputs.json) SHA-256 为 `36f3764e58046deaee789df921ec311fab278cefd469f5bb1643fc98e37d564b`。保留 A2、B2 原件，逐行核对 B2 在 8 个文件中的补注。只处理 [CR-001 的多卡反例](#b2-grid)。CR-002 至 CR-005 已由 B2 关闭，未改光栅化、取景、路径资格和对比度逻辑。无误报申请。

| 对照 | 输入与差异 |
|---|---|
| 相对 B2 | [产品差异](../../../../build/I02-D01-T04/A3-r6/delta.diff)共 8 份。原候选的 `Editor/Panels/DirectoryView.cpp`、`Editor/ImGui/AssetThumbnails.{cpp,hpp}`、`UiTextures.{cpp,hpp}`、`UiRenderer.cpp`，另有相对 [HEAD 副本](../../../../build/I02-D01-T04/A3/baseline/Editor/ImGui)的 `EditorIcons.{cpp,hpp}`。文档只更新本单、[输出架构](../../../../Docs/Architecture/Output.md#imgui-renderer)、该 change 的设计与任务 |
| 相对基准 | 暂存 0，未暂存 26，未跟踪 7。未跟踪仍为 `Editor/ImGui/ModelPreview.{cpp,hpp}`、本 change 的 `.openspec.yaml`、proposal、design、tasks 和 `specs/editor-asset-browser/spec.md`。33 份路径、分类、SHA-256 及[原件](../../../../build/I02-D01-T04/A3-r6/original)见[候选清单](../../../../build/I02-D01-T04/A3-r6/candidate.json)。22 份产品与构建输入键 `8c36b7acca50a4d0904f0259b82869697f40fe24862a679bd60fc6e58331d8a7` |
| 构建 | Windows x64，VS 2022，MSVC 19.44.35228，Release /MT。[专用树](../../../../build/I02-D01-T04/A3/build-r6.log)为 `A3/q`。开发与[搬移安装](../../../../build/I02-D01-T04/A3-r6/install-r6.log)的 Physara.exe 均为 `879b9b7e87067b169739f686564e7fbe16ef9f14375121caeed012d452d0578e`。26 库、10 个 Runtime 对象、439 份安装文件、375 份夹具和 1916 项证据。清单里的 build、linked、objects 相对工作包，其余运行材料在 `A3-r6/`。前期 r5 只作探索，以下结果均来自 r6 |

**复核入口。** 在仓库根、B 再写入前执行。第一条核对当前工作树、冻结输入和证据。第二条重算 [20 组对照](../../../../build/I02-D01-T04/A3-r6/pairs.py)、窗口像素和回执。另见[动作与命令](../../../../build/I02-D01-T04/A3-r6/commands.json)、[自检输出](../../../../build/I02-D01-T04/A3-r6/verify.log)及[任务记录](tasks.md#a3-checks)。重放请另用输出目录。B 写入后以原件为对照。单 change 与全量 OpenSpec 严格校验通过，合计 58/58。Git 暂存、未暂存差异与未跟踪文本核对通过。

```powershell
python -X utf8 -B build/I02-D01-T04/A3-r6/candidate.py
python -X utf8 -B build/I02-D01-T04/A3-r6/verify.py
```

**实测与限制。** RTX 4080 Laptop，OpenGL 4.6 NVIDIA 621.01、Vulkan 驱动值 2604679168。正式搬移程序做 [GL](../../../../build/I02-D01-T04/A3-r6/gl/actions.json) 与 [Vulkan](../../../../build/I02-D01-T04/A3-r6/vk/actions.json) 窗口实点和参考短测。真实容量、截图和失败前缀用 r6 库与独立入口重放，网格由驱动固定，未在正式窗口手动撞限。实际 GL 等待与注入 Pending 分开记录。两端各 19 张客户区图，1280×720、96 DPI，配对核对排除底部两角各 8×7 像素，原图完整保留。未覆盖 Debug、其它设备、跨屏 DPI、设备丢失、系统耗尽和 I03 原版大模型主图，不作性能结论。

<a id="b3"></a>
### B3 · 2026-12-30 独立复核 A3/r6

**版本。** 当前仍为 I02-D01-T04、`render-model-geometry-thumbnails`，T03 已归档。补注前两次核对 [A3/r6 清单](../../../../build/I02-D01-T04/A3-r6/candidate.json)，SHA-256 为 `878f76958d8c1106b1ea4e0cba96d1af45bec4b00b40aeae4c5f3f7c8d36bb4c`。33 项工作树输入、两处程序、26 库、10 个对象、439 份安装文件、375 份夹具与 1916 项证据匹配。以 B2 留存的 31 份输入和 HEAD 的两份 EditorIcons 核对实际差异。完整复读 8 份变更代码，核对输出架构、设计、任务与本单变化。B2 的 146 份证据原样保留。

| 检查 | 结果 |
|---|---|
| B3 独立运行 | [从 B2 重建](../../../../build/I02-D01-T04/B3/prepare.py)，使用 r6 正式库、Runtime 对象和资源。新编译 [probe](../../../../build/I02-D01-T04/B3/probe.log) 与 [bounds](../../../../build/I02-D01-T04/B3/bounds.log) 均退出 0，日志与 B2 逐字节一致。三档覆盖边界、降维取景、四种手输拼写和灰底辨形均保持，CR-002 至 CR-005 无须重开 |
| 单卡与网格 | 隐藏窗口 1280×720，9 组共 18 次，每次跟踪 7 帧。[GL 单卡和同帧截图](../../../../build/I02-D01-T04/B3/gl4080shot-card/receipt.log)及 [Vulkan 单卡](../../../../build/I02-D01-T04/B3/vk4080-card/receipt.log)通过。[GL 网格首次](../../../../build/I02-D01-T04/B3/gridGLshot-card/receipt.log)顺延后为 67,108,194 B，首帧有叠加、内容代 2 和 13 次绘制。次帧实测 Pending，第 4 帧读到 16 个有效身份。顺延帧与图标对照的 PNG 相同，[已驻留](../../../../build/I02-D01-T04/B3/gridGLshothot-card/receipt.log)与 [Vulkan 首次](../../../../build/I02-D01-T04/B3/gridVKshot-card/receipt.log)的 16 张模型画面逐字节相同。列表改变准备时序后仍有[反例](#b3-rows) |
| 匹配复用 | 重跑 [r6 核对](../../../../build/I02-D01-T04/A3-r6/verify.py)，复算 20 组对照和两端各 19 张窗口图。核对[仅露行顶](../../../../build/I02-D01-T04/A3-r6/gridClipEdge-card/receipt.log)、[缺图字体标识](../../../../build/I02-D01-T04/A3-r6/ui-gate-vulkan/text.png)、[等待图标和原因](../../../../build/I02-D01-T04/A3-r6/ui-wait-opengl/reason.png)、4091 真实拒绝、三源截图、换根与失败前缀。GL 票 5 未获确认，票 6 接受。Vulkan 无票丢弃，票 5 接受。对照固定 ImGui 的分段与矩形索引，复核[非零顶点基址、非法索引和唯一图集读者](../../../../build/I02-D01-T04/A3-r6/shape-vk.log) |

**复查与限制。** B3 仅改产品注释和本单。补注后 22 份产品与构建输入键 `589cb16593bd4a4d2c64abe2f77d1130c218ac2adf5626bfd3c07e802240111d`。从仓库根运行 `python -X utf8 -B build/I02-D01-T04/B3/check.py` 核对[原件](../../../../build/I02-D01-T04/B3/original)和回执，预期含下述拒绝。原生测试使用补注前的独立诊断副本，固定窗口布局、加载时序和采样记录。正式窗口实点和设备信息复用 A3，未在正式窗口手动撞限，未重测其它硬件、Debug、跨屏 DPI、设备丢失或系统级耗尽。无性能和 I03 大模型结论。

<a id="a4"></a>
### A4 · 2026-12-30 整改交回 A4/r8

**核对与判断。** 先按 [B3 原入口](../../../../build/I02-D01-T04/B3/check.py)核对 33 份输入、8 份补注和 165 份证据，确认 [CR-001 列表反例](#b3-rows)成立。B3 清单 SHA-256 为 `6422f33099462993d438026179d79b6b2e99438fca68c0c28fc5aea6baaf2e9c`。保留 B 的注释及各轮原件。CR-002 至 CR-005 已由 B 关闭，三角形处理、取景、卸载恢复和灰底对比度实现未变。本轮无误报申请。r7 用于定位同一问题的悬停变体，交回 **r8**。

| 项目 | 复核范围 |
|---|---|
| 相对 B3 | [5 份产品与随包输入差异](../../../../build/I02-D01-T04/A4-r8/delta.diff)涉及 `Editor/Panels/DirectoryView.cpp`、`Editor/ImGui/AssetThumbnails.{cpp,hpp}`、`Editor/ImGui/UiTextures.cpp`、`Runtime/Runtime.md`。另更新本单、[输出架构](../../../../Docs/Architecture/Output.md#imgui-renderer)、[设计](design.md#delivery)及[任务](tasks.md#a4-checks)。无构建规则、主规格、运行时准入或后端变化 |
| 相对基准 | 暂存 0、未暂存 26、未跟踪 7。未跟踪仍为 `Editor/ImGui/ModelPreview.{cpp,hpp}` 和本 change 的 `.openspec.yaml`、proposal、design、tasks、`specs/editor-asset-browser/spec.md`。33 份路径与逐项 SHA-256 见[清单](../../../../build/I02-D01-T04/A4-r8/candidate.json)和[原件](../../../../build/I02-D01-T04/A4-r8/original)。22 份产品和构建输入键 `a366ec72b955dedc06f89f4c0b1b2b92194e8d96deb6b805e8b19f1c8a9bf01b` |
| 构建与证据 | Windows x64、VS 2022、MSVC 19.44.35228、Release /MT。新树 `A4/q` 的[正式程序](../../../../build/I02-D01-T04/A4-r8/build-r8.log)和[搬移安装](../../../../build/I02-D01-T04/A4-r8/install-r8.log)均为 `fc3fe1e6a4d4c3b2e21e60574d7f4db9f82cda0f1eb82a9c21b08a489c073a1b`。核对 26 库、10 个 Runtime 对象、439 份安装文件、357 份夹具与 1979 项证据。清单的 build、linked、objects、regression 相对工作包，regression 单列 r7 复现材料，其余运行证据在 `A4-r8/` |

**只读复查。** 在仓库根、B 写入前运行。第一条核对当前输入和冻结候选，第二条复查[原生对照](../../../../build/I02-D01-T04/A4-r8/cases.json)、[窗口操作](../../../../build/I02-D01-T04/A4-r8/observe.py)和[回执汇总](../../../../build/I02-D01-T04/A4-r8/verify.log)。写入后请用保留原件核对差异。[动作及生成命令](../../../../build/I02-D01-T04/A4-r8/commands.json)供另设目录重放。Git 两组差异与未跟踪文本检查通过，OpenSpec 单项和全量严格校验通过，全量 58/58。

```powershell
python -X utf8 -B build/I02-D01-T04/A4-r8/candidate.py
python -X utf8 -B build/I02-D01-T04/A4-r8/verify.py
```

**覆盖与限制。** RTX 4080 Laptop，GL 4.6 NVIDIA 621.01、Vulkan 驱动值 2604679168。搬移程序实点列表、网格、缩放、滚动、源 scene、PNG 与 EXR。受控窗口另测等待、驻留及缺图标。34 对 1280×720、96 DPI 客户区图，排除底角各 8×7 像素后，只有 EXR 搜索框的闪烁光标差 14 个像素。主图临界量用正式库和独立入口固定布局及读者，未在正式窗口手动撞限。状态行按当前英文字体实测，改文案、换字体或本地化须复测字形和裁剪。未覆盖 Debug、其它设备、跨屏 DPI、系统耗尽或设备丢失，无性能和 I03 大模型结论。

<a id="b4"></a>
### B4 · 2026-12-30 独立复核 A4/r8

**身份与差异。** 复核 I02-D01-T04、`render-model-geometry-thumbnails`，前置 T03 已归档，基准仍为上列 v2.0。补注前两次核对 [r8 冻结清单](../../../../build/I02-D01-T04/A4-r8/candidate.json)，SHA-256 为 `b4e3ad28aa7a4b1bf93022c1d9ebb6985fbfcf85fd65e0391b4058da7618cb44`。33 份工作树输入、两处程序、26 库、10 个对象、439 份安装文件、357 份夹具与 1979 份登记证据匹配。r7 的 24 份复现材料仅用于对照。保留 B3 原件及 165 份证据。相对 B3 的 9 份变化为 4 份 C++、随包说明、输出架构、本单、设计和任务。核对完整文件、直接消费者及[增量规格](specs/editor-asset-browser/spec.md#L65)。

| 检查 | 方法与结果 |
|---|---|
| B4 实跑 | [独立准备](../../../../build/I02-D01-T04/B4/prepare.py)从 B3 反例重建。VS 2022 x64、Release /MT，链接 r8 正式库和匹配对象，复制同版资源。CPU [probe](../../../../build/I02-D01-T04/B4/probe.log) 与 [bounds](../../../../build/I02-D01-T04/B4/bounds.log) 均退出 0，日志与 B3 逐字节相同。三档遮罩阈值与前后层、旋转降维、四种等价路径和灰底辨形保持通过。CR-002 至 CR-005 无须重开 |
| B4 原生对照 | 1280×720 隐藏窗口。[单卡](../../../../build/I02-D01-T04/B4/pressure.py)与[目录行](../../../../build/I02-D01-T04/B4/geometry.py)合计 11 组、22 个进程，每组两侧各 7 帧。全部保留叠加、发布内容代 2 和 13 次绘制，票据逐帧递增。每次显式请求 FrameOutput 只录制并保存一次。详见 [CR-001](#b4-rows) |
| 版本匹配复用 | 重跑 [A4 核对](../../../../build/I02-D01-T04/A4-r8/verify.py)，对照 26 组原生回执和 34 对窗口图。复看[列表](../../../../build/I02-D01-T04/A4-r8/ui-actual-vulkan/info.png)、[网格](../../../../build/I02-D01-T04/A4-r8/ui-actual-opengl/gridinfo.png)、[等待](../../../../build/I02-D01-T04/A4-r8/ui-wait-vulkan/reason.png)及[无样本诊断](../../../../build/I02-D01-T04/A4-r8/ui-failed-opengl/reason.png)。核对窄栏、裁剪、图标缺失、PNG 与 EXR、4091 真实拒绝及三源截图。GL 拒绝票 5 未确认，重发票 6 有效。Vulkan 无票丢弃后票 5 有效。两端同源 ViewOutput 与 SceneHDR 分别保持一致 |

**覆盖限制。** 临界上传用诊断副本固定布局、预热与悬停，保留正式额度、图准入和提交。B4 未在原版窗口手动撞限。正式窗口操作、96 DPI、RTX 4080 Laptop 与驱动信息复用 A4。窗口配对沿用 A4 底角排除及 EXR 光标差异，B4 同组 FrameOutput 比较完整 PNG。未覆盖 Debug、跨屏 DPI、其它设备、系统耗尽或设备丢失。只对当前字体和文案作字形结论。未评价性能、T05 拖放或 I03 原版大模型主图。

<a id="问题与整改"></a>
## 审查发现与整改

首审共 2 项 P1、3 项 P2。首审位置按 B1 补注后的工作树标出，运行输入见 [A1/r3](#a1)。各轮版本、退回与处置按当时记录保留。[B4](#b4-rows) 已复验并关闭最后一项。

<a id="cr-001"></a>
### CR-001 [P1] 一张可选模型卡片让可交付的 OpenGL 主图退到安全 UI

- **位置与依据**　[目录图像命令](../../../../Editor/Panels/DirectoryView.cpp#L612)经 [UiTextures](../../../../Editor/ImGui/UiTextures.cpp#L371) 通过局部额度后，[声明上传](../../../../Editor/ImGui/UiTextures.cpp#L614)进入整图。按[浏览隔离](specs/editor-asset-browser/spec.md#L71)及[设计风险处置](design.md#L87)，同条件下预览不能改变主图预算结论。
- **触发与影响**　固定 ForwardReference、布局和相机，主场景同时首次提交一张 4096×4080、单级 RGBA8 纹理。两组都已准备 Card00 的 256 档 CPU 图，只改变同尺寸前景矩形有无卡片采样。两组缓冲均为 82,658 B。[GL 对照](../../../../build/I02-D01-T04/B1/gl4080-control/receipt.log)合计 66,929,378 B，首帧直接发布内容代 2，13 draws。[加入卡片](../../../../build/I02-D01-T04/B1/gl4080-card/receipt.log)多 262,144 B，合计 67,191,522 B，超过 [64 MiB](../../../../RHI/OpenGL/Upload.hpp#L14)。撤叠加后仍判主图硬拒绝，SafeUi 却上传了卡片。此时最近场景仍是代 1、12 draws，下一帧才恢复。相同字节的 Vulkan [对照](../../../../build/I02-D01-T04/B1/vk4080-control/receipt.log)和[卡片组](../../../../build/I02-D01-T04/B1/vk4080-card/receipt.log)均首帧发布。
- **修正与复验**　[整图上传预检](../../../../Runtime/Frame.cpp#L1959)后，[先行撤去预览的分支](../../../../Runtime/Frame.cpp#L1988)只识别 Surface Preview，资产卡片继续计入[场景容量拒绝](../../../../Runtime/Frame.cpp#L2071)。应先单独顺延可选卡片，重新核对其余工作能否提交，有效重试仍走逐项确认与退休。用 [B1 驱动](../../../../build/I02-D01-T04/B1/pressure.py)的 create 和 [link.ps1](../../../../build/I02-D01-T04/B1/link.ps1) 的 pressure 目标重建副本，按 4080、后端名和新输出前缀重放两端，要求主图与对照同轮通过，必要 UI 和叠加保留，未上传时有退路，余量恢复后卡片再交付。另查去掉卡片仍超限的真实拒绝。不能提额或降画质。若需改变既有跨层合同，按设计先交维护者决定。
- [x] A 已整改并自检
- A 修正与证据　A2/r4 · 确认。UI 局部额度通过后仍会撞到整图上限。[Runtime](../../../../Runtime/Frame.cpp#L1971) 在录制及拒绝归因前只对 Pending / ExceedsLimit 核对[同图存活的资产预览写入](../../../../Editor/ImGui/UiRenderer.cpp#L1321)，放弃旧声明，保留其余组合重建一次。[顺延](../../../../Editor/ImGui/UiTextures.cpp#L380)继续校验协议并保留原图标、文字与已驻留邻项，下轮[重新取得资格](../../../../Editor/ImGui/AssetThumbnails.cpp#L540)。[GL 4080](../../../../build/I02-D01-T04/A2/gl4080-card/receipt.log) 从 67,191,522 B 减至对照的 66,929,378 B，首帧内容代 2、13 draws、无上传拒绝，次帧重发，第三帧读到有效身份。[Vulkan 4080](../../../../build/I02-D01-T04/A2/vk4080-card/receipt.log) 首帧直接满足。GL 4074 直接通过，4075 顺延，[4091](../../../../build/I02-D01-T04/A2/gl4091-card/receipt.log) 两组均保留真实主图拒绝。两端注入等待见[占位](../../../../build/I02-D01-T04/A2/ui-wait-opengl/reason.png)与[恢复](../../../../build/I02-D01-T04/A2/ui-wait-opengl/ready.png)。
- [x] B 已复核通过
- B4 复核、回归与注释结论　**关闭**。单卡、网格、列表、悬停与失败对照均通过。补清提示文本与图位的借用、状态和字形开销，见[复验数据](#b4-rows)。
- B3 当轮结论　**未通过，沿 CR-001 退回 A。** 网格原例成立且已修正。列表中预览就绪引起的文字几何仍改变主图准入。[复验条件及回执](#b3-rows)见下。未撤回或新增编号。
- B 复核、回归与注释结论　**B2 未通过，沿 CR-001 退回 A。** 等量矩形的单卡原例已通过。改用实际目录行后，可选几何仍能改变主图准入。下列新证据与原问题属于同一隔离要求，保留 P1。已补写顺延标记、几何计费和重建时序。

<a id="b2-grid"></a>
#### B2 · 纹理让出额度后仍有 1,472 B 可选几何

- **位置与依据**　[DrawEntry](../../../../Editor/Panels/DirectoryView.cpp#L599) 保留图标后再加图像四边形。[AppendGeometry](../../../../Editor/ImGui/UiRenderer.cpp#L413) 顺延时跳过采样，仍[复制整份顶点和索引](../../../../Editor/ImGui/UiRenderer.cpp#L435)，计入[普通几何](../../../../Editor/ImGui/UiRenderer.cpp#L489)和[实际上传](../../../../Editor/ImGui/UiRenderer.cpp#L1213)。[重建入口](../../../../Runtime/Frame.cpp#L1971)只处理[存活的像素写入](../../../../Editor/ImGui/UiRenderer.cpp#L1321)，已驻留时也没有这笔写入。见[规格](specs/editor-asset-browser/spec.md#L71)、[额外几何开销](design.md#L78)与[主图退化处置](design.md#L88)。
- **隔离方法**　沿用 ForwardReference 和 Plate 首次实例化。单级 RGBA8 为 4125×4060，66,990,000 B。用 [geometry.py](../../../../build/I02-D01-T04/B2/geometry.py) 取 r4 的目录绘制函数，在相同窗口画 16 个独立模型来源。两组均取到 16 张 128 档 CPU 图，保持视口、文案、图标和位置一致。对照仅省去模型的 `AddImage`，不补画等量矩形。顶点 1536 → 1600，索引 2304 → 2400，多出 64 × 20 + 96 × 2 = 1,472 B，与整图缓冲增量吻合。
- **未驻留**　[GL 对照](../../../../build/I02-D01-T04/B2/gridGL-control/receipt.log) 首帧 67,108,194 B，余量 670 B，带叠加发布内容代 2、13 次绘制。[卡片组](../../../../build/I02-D01-T04/B2/gridGL-card/receipt.log) 首次 68,158,242 B。顺延 16 张纹理后仍要 67,109,666 B，超过 64 MiB 上限 802 B。再撤叠加仅减 320 B，仍超 482 B，主图被硬拒绝，退入安全 UI。
- **已驻留及后果**　预先等到 16 张均已确认。[GL 对照](../../../../build/I02-D01-T04/B2/gridGLhot-control/receipt.log) 同样首帧通过。[卡片组](../../../../build/I02-D01-T04/B2/gridGLhot-card/receipt.log) 没有新增卡片纹理上传，仍以相同字节超额。两种卡片组在观察的 7 帧内都未发布新主图，最近场景票据保持不变，仍为内容代 1、12 次绘制。同负载 Vulkan [对照](../../../../build/I02-D01-T04/B2/gridVK-control/receipt.log)与[卡片组](../../../../build/I02-D01-T04/B2/gridVK-card/receipt.log)均首帧发布。
- **修正预期与复验**　让可选卡片增加的实际上传开销也能让出额度，涵盖首次与复用，保留必要 UI、图标或文字、已驻留身份和提交规则。不能只改估算或扩大额度。若涉及[既有跨层合同](../../../../Docs/Architecture/Output.md#L109)，按设计交维护者决定。A 用新候选和新目录重建 [pressure](../../../../build/I02-D01-T04/B2/pressure.py) 与 [edge](../../../../build/I02-D01-T04/B2/geometry-link.ps1) 驱动，按 `geometry.py 4125 4060 gridGL opengl` 和 `gridGLhot` 两组复验。两组应与对照同帧保留主图和叠加，核对实际上传、内容代、票据及正常余量恢复。若布局基数改变，按实测缓冲调整 Plate 尺寸，使对照余量小于卡片净增量减去叠加所占字节。保留 4080 恢复、4091 真实拒绝、Vulkan、截图和失败前缀对照。

<a id="a3-grid"></a>
#### A3 · CR-001 同帧准入与回归

- [x] A 已完成 B2 退回项的整改与自检，交 B 复核。
- **判断与修正**　反例成立。A2 让出了新像素，仍为每个模型多交付 4×20 + 6×2 = 92 B。已驻留时也有这笔开销。[目录行](../../../../Editor/Panels/DirectoryView.cpp#L630)只发一个矩形。顺延时[按退路规划图集](../../../../Editor/ImGui/UiTextures.cpp#L252)，[校验索引并替换帧槽副本](../../../../Editor/ImGui/UiRenderer.cpp#L388)。缺图块时可用字体 M，保留名称和类型文字。[次帧清除标识](../../../../Editor/ImGui/AssetThumbnails.cpp#L399)。未改共享限额、主图质量、已驻留身份、Runtime 或 RHI 合同。
- **同一输入**　[驱动](../../../../build/I02-D01-T04/A3-r6/geometry.py)取 r6 的目录绘制函数，16 个来源与 B2 夹具逐文件一致。对照走原类型标识，卡片组使用主图。两组均 1536 顶点、2304 索引，整图缓冲 118,194 B，实减 1,472 B。[GL 首次上传](../../../../build/I02-D01-T04/A3-r6/gridGL-card/receipt.log)首轮 68,156,770 B，顺延后与[对照](../../../../build/I02-D01-T04/A3-r6/gridGL-control/receipt.log)同为 67,108,194 B，余 670 B，首帧带叠加发布内容代 2、13 draws。第 2 帧实测 Pending，第 3 帧接受，第 4 帧读到全部 16 个身份，7 帧票据从 233 递增到 239。[已驻留组](../../../../build/I02-D01-T04/A3-r6/gridGLhot-card/receipt.log)与[驻留对照](../../../../build/I02-D01-T04/A3-r6/gridGLhot-control/receipt.log)同量首帧直接通过，票 247 至 253，16 个身份全程不变。
- **退路及裁剪**　[无图集首次](../../../../build/I02-D01-T04/A3-r6/gridTextshot-card/receipt.log)和[复用](../../../../build/I02-D01-T04/A3-r6/gridTexthot-card/receipt.log)同样余 670 B。仅露行顶 12 像素时缓冲降至 85,810 B。把 Plate 改为 4127×4060，[首次](../../../../build/I02-D01-T04/A3-r6/gridClipEdge-card/receipt.log)与[复用](../../../../build/I02-D01-T04/A3-r6/gridClipEdgehot-card/receipt.log)和各自对照都为 67,108,290 B，余 574 B。另查[图集唯一读者、额度和索引边界](../../../../build/I02-D01-T04/A3-r6/shape-vk.log)。窗口可见[图标与原因](../../../../build/I02-D01-T04/A3-r6/ui-wait-opengl/reason.png)、[缺图文字](../../../../build/I02-D01-T04/A3-r6/ui-gate-vulkan/text.png)和[恢复](../../../../build/I02-D01-T04/A3-r6/ui-wait-opengl/ready.png)，相邻已驻留图保持。
- **回归**　[GL 4080](../../../../build/I02-D01-T04/A3-r6/grid4080-card/receipt.log)恢复，[4091 单卡](../../../../build/I02-D01-T04/A3-r6/gl4091-card/receipt.log)去掉卡片和叠加仍超 418 B，两组均明确拒绝。[Vulkan 网格](../../../../build/I02-D01-T04/A3-r6/gridVK-card/receipt.log)首次直接接受 68,156,770 B。[同帧截图](../../../../build/I02-D01-T04/A3-r6/gridGLshot-card/receipt.log)只开一次录制，顺延时与图标对照 PNG 完全相同，驻留时与 Vulkan 首帧均为相同的 16 张模型图。[GL 前缀](../../../../build/I02-D01-T04/A3-r6/r6-prefix-opengl/receipt.log)和 [Vulkan 无票丢弃](../../../../build/I02-D01-T04/A3-r6/r6-prefix-vulkan/receipt.log)都未冒认上传，重试有效。

<a id="b3-rows"></a>
#### B3 · CR-001 仍开放，12 行预览标签改变 OpenGL 主图准入

**位置与依据。** [目录行](../../../../Editor/Panels/DirectoryView.cpp#L657)按 `preview.image` 把第二行从 `Model / Models` 改为 `Model / 3D preview / Models`。[排字](../../../../Editor/Panels/DirectoryView.cpp#L676)在整图准入前完成。[顺延替换](../../../../Editor/ImGui/UiRenderer.cpp#L462)只处理图位，文字随[顶点](../../../../Editor/ImGui/UiRenderer.cpp#L420)和[索引](../../../../Editor/ImGui/UiRenderer.cpp#L497)整批[上传](../../../../Editor/ImGui/UiRenderer.cpp#L1265)。已驻留时连[待顺延的像素写入](../../../../Editor/ImGui/UiRenderer.cpp#L1373)也没有。依据[浏览隔离](specs/editor-asset-browser/spec.md#L71)、[预算对照](specs/editor-asset-browser/spec.md#L91)和[主图退化处置](design.md#L88)。

**触发。** 沿用 B2 的 ForwardReference、4125×4060 单级 Plate 和前 12 个模型，列表行宽 600、高 43.2，64 档。只改变触发前有无预热缩略图。对照在触发帧开始请求，卡片组在此前已准备好 CPU 图或已全部驻留。[两组在触发帧](../../../../build/I02-D01-T04/B3/edgeSession.cpp#L1372)均有 12 个就绪来源、12 条需求，走相同的实际目录绘制和调度。16 卡网格对照两侧均有 CPU 图，文字相同，因此只覆盖了图位差额。

| GL 首帧 | 图位顶点 | 文字顶点 | 列表总索引 | 全图缓冲 | 去掉新卡片像素后的总量 | 主图回执 |
|---|---:|---:|---:|---:|---:|---|
| [首次请求](../../../../build/I02-D01-T04/B3/rowsGL-control/receipt.log) | 48 | 1,104 | 1,728 | 109,362 B | 67,099,362 B | 保留叠加，代 2、13 次绘制 |
| [CPU 图就绪](../../../../build/I02-D01-T04/B3/rowsGL-card/receipt.log) | 48 | 1,584 | 2,448 | 120,402 B | 67,110,402 B | 7 帧保持旧票 232 |
| [全部驻留](../../../../build/I02-D01-T04/B3/rowsGLhot-card/receipt.log) | 48 | 1,584 | 2,448 | 120,402 B | 67,110,402 B | 7 帧保持旧票 238，[对照](../../../../build/I02-D01-T04/B3/rowsGLhot-control/receipt.log)首帧通过 |

**影响与交叉验证。** 多出的 480 个顶点和 720 个索引正好是 11,040 B。首次让出 196,608 B 预览像素后仍超过 [64 MiB](../../../../RHI/OpenGL/Upload.hpp#L14) 上限 1,538 B，撤叠加后仍超 1,218 B。两种卡片组均退到安全 UI，活动场景的渲染内容已是代 2，最近主图仍为代 1、12 次绘制。[Vulkan 同负载](../../../../build/I02-D01-T04/B3/rowsVKshot-card/receipt.log)首帧直接通过。GL 只换成 4096×4080 时，[顺延帧](../../../../build/I02-D01-T04/B3/rowsWideGLshot-card/Physara/Screenshots/FrameOutput-17986402508537398-27464-1.png)与[首次请求帧](../../../../build/I02-D01-T04/B3/rowsWideGLshot-control/Physara/Screenshots/FrameOutput-17986402356891255-37900-1.png)均保留图标与新场景。[逐像素比较](../../../../build/I02-D01-T04/B3/pixels.py)共 10,695 个像素不同，全部位于 12 行副标题。顺延组第 3 帧已确认全部 12 张。

**交 A。** 在保留类型、来源、预览用途、受限原因和操作的前提下，消除预览状态切换带来的额外几何对主图的影响。按实际字节验收，不能通过提额、少计或降画质解决。需要改动既有跨层合同时按设计交维护者决定。另设目录，按[生成入口](../../../../build/I02-D01-T04/B3/prepare.py)对接新候选库和源码，重建 [edge](../../../../build/I02-D01-T04/B3/geometry-link.ps1)。用 [geometry.py](../../../../build/I02-D01-T04/B3/geometry.py) 分别传入 `4125 4060 rowsGL opengl`、`4125 4060 rowsGLhot opengl`、`4125 4060 rowsVKshot vulkan` 和 `4096 4080 rowsWideGLshot opengl`。比较首次请求、已出 CPU 图和已驻留，均应和可交付的对照同帧保留主图、叠加与新票据。保留单卡、网格、裁剪、确实超限及正常余量下的恢复对照。

<a id="a4-rows"></a>
#### A4 · CR-001 列表和悬停

- [x] A 已按 B3 反馈完成整改与自检，沿原编号交 B 复核。
- **修正**　[目录行](../../../../Editor/Panels/DirectoryView.cpp#L658)的模型副标题固定为类型和所在目录。用途、简化范围、源 scene 与版本可在[悬停](../../../../build/I02-D01-T04/A4-r8/ui-actual-vulkan/info.png)和选中详情核对。生成失败时用[实际原因及操作提示](../../../../build/I02-D01-T04/A4-r8/ui-failed-opengl/reason.png)替代材质说明。图位、命中、优先级和已发身份不变。
- **B3 同输入**　[重建 edge](../../../../build/I02-D01-T04/A4-r8/geometry.py)。同为 12 个就绪来源、12 条需求，首次请求、已有 CPU 图和全部驻留均为 48 个图位顶点、1104 个文字顶点、1728 个索引。实测缓冲从 120,402 降至 109,362 B。[GL 首次请求](../../../../build/I02-D01-T04/A4-r8/rowsGL-control/receipt.log)和[让出 196,608 B 后](../../../../build/I02-D01-T04/A4-r8/rowsGL-card/receipt.log)均为 67,099,362 B，余 9,502 B，首帧带叠加发布内容代 2、13 draws。后者次帧实测 Pending，第 3 帧接受，第 4 帧全驻留，票 251 至 257。[驻留组](../../../../build/I02-D01-T04/A4-r8/rowsGLhot-card/receipt.log)与[对照](../../../../build/I02-D01-T04/A4-r8/rowsGLhot-control/receipt.log)首帧直接通过，12 个身份不变，票 253 至 259。[Vulkan](../../../../build/I02-D01-T04/A4-r8/rowsVKshot-card/receipt.log)首次接受 67,295,970 B，次帧全驻留。宽余量 GL 的[顺延图](../../../../build/I02-D01-T04/A4-r8/rowsWideGLshot-card/Physara/Screenshots/FrameOutput-17986416898455203-32324-1.png)与[对照](../../../../build/I02-D01-T04/A4-r8/rowsWideGLshot-control/Physara/Screenshots/FrameOutput-17986416740978353-35668-1.png)整图相同，第 3 帧全驻留。
- **悬停变体**　r7 固定第一行提示，仅推迟对照预热作业。4139×4046 的 [r7 对照](../../../../build/I02-D01-T04/A4/rowsHoverEdgehot-control/receipt.log)余 10 B。[r7 驻留](../../../../build/I02-D01-T04/A4/rowsHoverEdgehot-card/receipt.log)多 6 个可见字形，增加 552 B，撤叠加后仍超 222 B，7 帧卡在票 249。r8 [就绪](../../../../Editor/ImGui/AssetThumbnails.cpp#L500)及[受限文案](../../../../Editor/ImGui/UiTextures.cpp#L390)保持信息可辨。[字形实测](../../../../build/I02-D01-T04/A4-r8/shape.log)准备、上传、成功和 4 种受限各 1472 B，未填充占位或扣减估算。固定提示的 [r8 首次](../../../../build/I02-D01-T04/A4-r8/rowsHoverEdge-card/receipt.log)、[驻留](../../../../build/I02-D01-T04/A4-r8/rowsHoverEdgehot-card/receipt.log)及[对照](../../../../build/I02-D01-T04/A4-r8/rowsHoverEdgehot-control/receipt.log)都为 67,108,854 B，首帧保留主图与叠加。
- **回归**　[26 组对照](../../../../build/I02-D01-T04/A4-r8/pairs.py)各跟踪 7 帧，覆盖单卡、同文案与首次请求网格、[窄栏](../../../../build/I02-D01-T04/A4-r8/rowsBriefshot-card/receipt.log)、缺图标、[只露 12 像素且余 158 B](../../../../build/I02-D01-T04/A4-r8/gridClipTight-card/receipt.log)、恢复与[真实拒绝](../../../../build/I02-D01-T04/A4-r8/gl4091-card/receipt.log)。检查两端提交前缀及三源截图，未更改额度、画质和确认规则。

<a id="b4-rows"></a>
#### B4 · CR-001 关闭依据

- **单卡与网格。** GL [4080 单卡](../../../../build/I02-D01-T04/B4/gl4080shot-card/receipt.log)顺延后保留主图和同帧截图，[Vulkan](../../../../build/I02-D01-T04/B4/vk4080-card/receipt.log)首次直接接受。GL 16 卡[首次](../../../../build/I02-D01-T04/B4/gridGLshot-card/receipt.log)与[驻留](../../../../build/I02-D01-T04/B4/gridGLshothot-card/receipt.log)均以 118,194 B 缓冲通过。顺延帧与图标对照、驻留帧与 r8 Vulkan 成功组分别整张 PNG 相同。
- **B3 原例。** 4125×4060 Plate、12 行、600×43.2。GL [首次请求](../../../../build/I02-D01-T04/B4/rowsGL-control/receipt.log)、[CPU 图就绪](../../../../build/I02-D01-T04/B4/rowsGL-card/receipt.log)和[已驻留](../../../../build/I02-D01-T04/B4/rowsGLhot-card/receipt.log)均为 48 个图位顶点、1,104 个文字顶点、1,728 个索引。缓冲由 120,402 B 降至 109,362 B，实减 11,040 B。顺延 196,608 B 后共 67,099,362 B，首帧保留叠加，票 220 至 226。次帧实测 Pending，第 3 帧接受，第 4 帧全部驻留。驻留组票 223 至 229，身份稳定。[Vulkan](../../../../build/I02-D01-T04/B4/rowsVKshot-card/receipt.log)直接接受 67,295,970 B。4096×4080 的 [GL 顺延帧](../../../../build/I02-D01-T04/B4/rowsWideGLshot-card/Physara/Screenshots/FrameOutput-17986424326009337-39564-1.png)与对照整张 PNG 一致，B3 的 10,695 个差异像素全部消除。
- **悬停临界量。** 固定第一行来源与提示，触发前只延迟对照的预览调度。4139×4046 下，[准备](../../../../build/I02-D01-T04/B4/rowsHoverEdge-control/receipt.log)、[首次上传](../../../../build/I02-D01-T04/B4/rowsHoverEdge-card/receipt.log)与[已驻留](../../../../build/I02-D01-T04/B4/rowsHoverEdgehot-card/receipt.log)首帧均为 67,108,854 B，距 64 MiB 上限仅 10 B。图标与受限原因保留，上传确认后才报告就绪。对照 [r7 驻留失败](../../../../build/I02-D01-T04/A4/rowsHoverEdgehot-card/receipt.log)，多出的 552 B 已消除。
- **新增失败对照。** 同一负载仅将首行来源换成 B1 的 Mask203，仍以 Card00 路径加载。[尚在准备](../../../../build/I02-D01-T04/B4/rowsHoverFailshot-control/receipt.log)和[已知无样本](../../../../build/I02-D01-T04/B4/rowsHoverFailshot-card/receipt.log)均首帧发布。后者缓冲降至 120,334 B。[实际截图](../../../../build/I02-D01-T04/B4/rowsHoverFailshot-card/Physara/Screenshots/FrameOutput-17986424458846950-12108-1.png)保留图标、来源、scene 0、版本、失败原因和恢复建议。首行没有误报成功，其余 11 行第 3 帧已全部驻留。

<a id="cr-002"></a>
### CR-002 [P1] MASK 纹理恰在截止值时整片前景消失

- **位置与依据**　[纹素 alpha](../../../../Editor/ImGui/ModelPreview.cpp#L217)用 double 除以 255，[覆盖判定](../../../../Editor/ImGui/ModelPreview.cpp#L239)直接与 float 阈值比较。见[遮罩与遮挡](specs/editor-asset-browser/spec.md#L48)、[材质设计](design.md#material)与[严格小于才丢弃的覆盖语义](../../../specs/static-surface-evaluation/spec.md#L48)。
- **触发与影响**　同一红色前层、最近点恒色纹理、因子和顶点 A 均为 1，cutoff 写入 0.8。令纹理 A 分别为 203、204、205。204/255 在源值和单精度下均与阈值相等，当前 double 的 0.8 却小于提升后的 0.800000011921。[三档实测](../../../../build/I02-D01-T04/B1/probe.log)中，单层 Mask204 返回[无可见样本](../../../../build/I02-D01-T04/B1/gl2/mask.png)。加蓝色后层后，Layer204 与 Layer203 字节相同，错误露出整个后层。正式 [GL](../../../../build/I02-D01-T04/B1/gl2/combined.png) 和 [Vulkan](../../../../build/I02-D01-T04/B1/vk/combined.png) 对应区域的红像素数均为 0、0、7651。
- **修正与复验**　把覆盖值与阈值放在一致的数值域，保留严格小于的边界。重放 [Mask 和 Layer](../../../../build/I02-D01-T04/B1/inputs.py) 两组及 64、128、256 档，203 应透底，204、205 应同样保留前层颜色和深度。同步复查已有 0.499/0.5、顶点 A、纹理孔洞与 BLEND 零覆盖。
- [x] A 已整改并自检
- A 修正与证据　A2/r4 · 确认。按[正式覆盖顺序](../../../../Shaders/Material/StaticCoverage.glsl#L54)以 float 计算[覆盖乘积](../../../../Editor/ImGui/ModelPreview.cpp#L244)，保留严格小于判定。三档 [Mask、Layer](../../../../build/I02-D01-T04/A2/counter.log) 中 203 透底，204 与 205 的 CPU 图逐字节一致。两端[实际网格](../../../../build/I02-D01-T04/A2/gl2/combined.png)的三个前层红像素计数均为 0、7717、7651。不同列采样边缘略有差异，前后层内部色块均核对。另测最近点、双线性、顶点与因子相乘、阈值上调一个 float 间距和透明零覆盖。
- [x] B 已复核通过
- B 复核、回归与注释结论　B2 关闭。[重放](../../../../build/I02-D01-T04/B2/probe.log)三档 Mask203 无样本，Layer203 只见蓝底。两组 204 与各自 205 逐字节相同。两端回读红像素 0 / 7717 / 7651，另核对[截止值高一档、过滤、因子与顶点 A、透明零覆盖](../../../../build/I02-D01-T04/A2/edges.log)。补清插值后转 float 的时点和相乘顺序。

<a id="cr-003"></a>
### CR-003 [P2] 旋转后已压成线段的远处几何仍把主体挤出有效取景

- **位置与依据**　[Walk](../../../../Editor/ImGui/ModelPreview.cpp#L352)先给顶点加相对平移，再作差求叉积，以精确零排除退化面。[取景](../../../../Editor/ImGui/ModelPreview.cpp#L556)沿用这个判定。按[有效几何范围](specs/editor-asset-browser/spec.md#L46)和[变换设计](design.md#framing)，无有效面积的输入不能干扰主体。
- **触发与影响**　在红方片外增加[远处三角形](../../../../build/I02-D01-T04/B1/bounds.py)，平移 (1024,0,0)，缩放 (1,0,0)。只有一根非零基列，旋转不会让线段获得面积。无旋转时三档均与原图完全相同。仅改 xyzw 为 (0,0,0.6,0.8) 后，带平移的位置相减引入舍入残差，退化面进入范围。[实测](../../../../build/I02-D01-T04/B1/bounds.log) 64、128 档均报无样本，256 档主体从 28100 个红像素降为 1 个，仍交付成功。该线段单独作为源时被判无可绘面。
- **修正与复验**　使退化判定不受平移和参考原点影响，取景和绘制共用。重放 [base、flat、rotate、solo](../../../../build/I02-D01-T04/B1/bounds.cpp)，前三者同档应一致，单独线段应明确不可绘制。保留仅压扁一个轴仍有面积的平面和合法薄片，复查镜像和大平移。
- [x] A 已整改并自检
- A 修正与证据　A2/r4 · 确认。按节点[组合有向面积变换](../../../../Editor/ImGui/ModelPreview.cpp#L108)，[局部叉积](../../../../Editor/ImGui/ModelPreview.cpp#L364)先于平移，在取景和绘制共用的 Walk 内排除零面积，不设最小面积阈值。[三档对照](../../../../build/I02-D01-T04/A2/bounds.log)中 base、flat 与 rotate 逐字节相同，红像素 1780 / 7046 / 28100，solo 明确不可绘。另查[零面积父级、根顺序、平面和薄片](../../../../build/I02-D01-T04/A2/edges.log)、镜像及大平移。
- [x] B 已复核通过
- B 复核、回归与注释结论　B2 关闭。[三档重放](../../../../build/I02-D01-T04/B2/bounds.log)中 base、flat、rotate 同档完全相同，solo 明确不可绘。远处仅压扁一轴的 plane 仍参与取景，小档可能无样本。另核对父级降维、薄片、镜像和大平移。保留余子式说明，补清首个有效面如何固定原点和低位余量。

<a id="cr-004"></a>
### CR-004 [P2] 手输等价路径导入成功后卡片仍提示已卸载

- **位置与依据**　[手输入口](../../../../Editor/Session/EditorSession.cpp#L980)在[导入受理后](../../../../Editor/Session/EditorSession.cpp#L226)把原始路径交给浏览器。[资产入口](../../../../Engine/Core/ResourceIO.cpp#L122)先消去点路径，[卸载匹配](../../../../Editor/Session/AssetBrowser.cpp#L143)和[记录解除](../../../../Editor/Session/AssetBrowser.cpp#L215)却沿用原拼写。见[同源重新加载](specs/editor-asset-browser/spec.md#L67)及[明确导入的资格](design.md#eligibility)。
- **触发与影响**　对 Plain.gltf 的默认选项 Load、Unload，让另一消费者先重登记，再明确导入 `Assets/Models/./Plain.gltf` 或 `Assets/Models/U/../Plain.gltf`。[实测](../../../../build/I02-D01-T04/B1/probe.log)服务返回同一完整身份，已就绪且实例化成功，当前行仍被 [PreviewBlock](../../../../Editor/ImGui/AssetThumbnails.cpp#L432) 拦住，显示 `Unloaded. Use Load to resume preview.`，需求数为 0。精确路径与大小写别名均恢复到 1 条需求。
- **修正与复验**　按服务已受理的规范来源、查找规则和原 scene 选项解除对应记录。重放 [4 种拼写](../../../../build/I02-D01-T04/B1/probe.cpp)并核对 File > Import Model 后卡片恢复。没有明确导入、准入被拒、不同 scene、旧槽复用和历史满时不得误放行。默认与显式 0 仍独立。
- [x] A 已整改并自检
- A 修正与证据　A2/r4 · 确认。只在服务受理明确导入后，按[已验证来源的词法规则](../../../../Editor/Session/AssetBrowser.cpp#L389)消去点组件，再沿用目录匹配、原始可选 scene 与完整登记代。路径存储失败保留卸载意图。[四种拼写](../../../../build/I02-D01-T04/A2/counter.log)先由其它消费者登记，明确请求前 0、受理就绪后 1 条需求。实点 File > Import Model，GL [U/../](../../../../build/I02-D01-T04/A2/fileGL/entered.png)、Vulkan [./](../../../../build/I02-D01-T04/A2/fileVK/entered.png) 均从[卸载](../../../../build/I02-D01-T04/A2/fileGL/unloaded.png)恢复到[同一源](../../../../build/I02-D01-T04/A2/fileVK/resolved.png)。[拒绝、别名、不同 scene、槽复用、记录满与换根](../../../../build/I02-D01-T04/A2/quota.log)通过。
- [x] B 已复核通过
- B 复核、回归与注释结论　B2 关闭。[四种拼写](../../../../build/I02-D01-T04/B2/probe.log)均在隐式重登记后保持 0 条需求，明确导入使用同一完整身份，实例提交后为 1 条。显式 0 的固定记录不变。复查两端文件弹窗、[拒绝、历史上限、槽复用和换根](../../../../build/I02-D01-T04/A2/quota.log)。补清手输路径化简与目录大小写匹配各自的前提。

<a id="cr-005"></a>
### CR-005 [P2] 无贴图的不透明灰色模型交付为纯背景

- **位置与依据**　[背景值](../../../../Editor/ImGui/ModelPreview.cpp#L38)与 unlit 源色可完全重合。[交付判断](../../../../Editor/ImGui/ModelPreview.cpp#L596)只检查是否曾写入样本。按[无贴图辨形](specs/editor-asset-browser/spec.md#L58)和[成图风险](design.md#L85)，可绘模型应有可辨轮廓。
- **触发与影响**　[Grey.gltf 的构造](../../../../build/I02-D01-T04/B1/inputs.py)与 Plain 使用相同的两个三角形，无贴图、OPAQUE、unlit，基色 (0.105,0.105,0.105,1)。三档都交付完整 RGBA8，[每档非背景像素为零](../../../../build/I02-D01-T04/B1/probe.log)。两端可见区域均为 RGB (91,91,91)，同时显示 [Loaded source / 3D preview](../../../../build/I02-D01-T04/B1/gl2/blank.png)，连类型图标也被纯灰方块盖住。
- **修正与复验**　在保留源材质和统一中性背景的前提下，让轮廓与底色可辨。无法可靠展示时应保留可解释的类型退路。以 Grey、Plain 及邻近灰值核对三档和两端实际画面，不能把纯背景当作成功，也不能给全透明或遮罩孔洞填入实色。
- [x] A 已整改并自检
- A 修正与证据　A2/r4 · 确认。[解析显示像素](../../../../Editor/ImGui/ModelPreview.cpp#L498)仅给与灰底接近且邻接无覆盖的已命中子样本加中性内沿，保留内部源色、背景和孔洞。若量化后仍是纯底，返回可查原因。[Grey 三档](../../../../build/I02-D01-T04/A2/counter.log)非背景像素为 222 / 594 / 1218。[五个灰值](../../../../build/I02-D01-T04/A2/ui-neutral-vulkan/large.png)在两端的列表和两种网格均核对。另以[逐像素反例](../../../../build/I02-D01-T04/A2/edges.log)检查孔洞、透明、内部原色与覆盖外区域。
- [x] B 已复核通过
- B 复核、回归与注释结论　B2 关闭。[Grey](../../../../build/I02-D01-T04/B2/probe.log) 非背景像素 222 / 594 / 1218，128 档中心仍为 RGBA (91,91,91,255)。复查两端[相邻灰值](../../../../build/I02-D01-T04/A2/ui-neutral-vulkan/large.png)、列表、遮罩孔洞和透明零覆盖。补清四邻子样本的步距、边界短路和量化后无对比时的退路。

## B 的注释覆盖

**B1 首审。** 下表保留首轮的覆盖与当时待复查项。

| 文件或模块 | 职责与接口合同 | 流程、失败状态与剩余缺口 |
|---|---|---|
| `Editor/CMakeLists.txt`、`ImGui/PreviewPixels.{hpp,cpp}` | 核对目标、私有数学依赖、程序包和资源边界。补写模型 CPU 成图归属、显示转换与两种画布宽高 | 保留 2D 面积滤波、覆盖率、HDR 与取消说明。无新依赖或安装项 |
| `ImGui/ModelPreview.{hpp,cpp}` | 补写源记录固定期、三档尺寸、例外和工作区计数、TRS 与相对定位 | 补写寻址、颜色域、透明近似、法线退路、镜像绕序、备用方向与合成。CR-002、003、005 改后重核覆盖、退化与可辨性 |
| `ImGui/AssetThumbnails.{hpp,cpp}`、`Diagnostics/Panels.cpp` | 区分请求选项与发布 scene、作业预留与实际峰值、缓存像素与 UI 逻辑驻留 | 核对队列取消、弱引用退还、延迟重试、旧图借用与收拢。补写顺延状态的时间范围。CR-001 改后复核确认与统计 |
| `Panels/{AssetPanel,DirectoryView}.cpp` | 核对完整检索、选择和候选处置。补写悬停状态寿命、方形画布、发布记录与固定实例 | 保留最后名额换位、图标退路及真实绘制回执说明。CR-001、005 改后复查受限画面和提示 |
| `Session/AssetBrowser.{hpp,cpp}`、`Session/EditorSession.cpp`、`Session/SceneImport.hpp` | 补写受理时机、选择与采用状态借用、历史满及忙时旧意图。核对默认、显式和推断 scene 的范围 | 追到 AssetManager、SceneImport、SceneOpenInputs、提交和换根。CR-004 改后核对实际路径来源及解除条件 |
| `Runtime/Runtime.md`、本轮 6 份 Docs 与 5 份 change 工件 | 全文核对使用、安装、计划、架构与验收边界。保留 A 的交接、设计和历史实测 | 本轮无 Shader 源码差异。仅修改本单和 tasks 的 5.1、5.2。整改后核对用户说明与新行为 |

**B2 复核。** 下表列出本次完整复读和补注的 8 份文件。其余沿用 B1 原件核对结果，未改动第三方、构建和 Shader。

| 文件 | 复查与补注 | 消费者和剩余范围 |
|---|---|---|
| `Editor/ImGui/ModelPreview.cpp`、`Editor/Session/AssetBrowser.cpp` | 核对面积变换与镜像、覆盖和解析、导入与卸载。补写原点、精度、轮廓和路径的边界 | 追到正式覆盖、SceneImport、目录匹配和 RequestVisible。CR-002 至 CR-005 在现版无剩余缺口 |
| `Editor/ImGui/AssetThumbnails.cpp`、`UiTextures.{hpp,cpp}` | 区分上轮提示与同帧重建标记。补写借出、隐藏、请求重算、协议检查和驻留复用 | 核对图像与 EXR 共用路径、优先级、临时身份及回收。CR-001 改后复查显示与重试 |
| `Editor/Session/UiFrame.hpp`、`Editor/ImGui/UiRenderer.cpp`、`Runtime/Frame.cpp` | 补写同代计划、写入存活、返回值、整表复制和重建条件。核对未录制时的放弃与提交后确认 | 追到目录绘制、上传统计、Forward 声明撤回、拾取与截图。CR-001 改后须复核实际几何、索引、控件与主图准入的说明 |

**B3 复核。** 本轮 8 份第一方文件全文复读，变更仅为整行注释。其余沿用 B2 已核对的产品原件。

| 文件 | 复查与补注 | 直接消费者与缺口 |
|---|---|---|
| `Editor/ImGui/EditorIcons.{hpp,cpp}`、`Editor/Panels/DirectoryView.cpp` | 补清逻辑坐标与 UV、图集可用和可见的区别、字体标识、单矩形顶点号和用途文字的封存时机 | 核对树、层级、工作区与目录的占位。CR-001 改后复核列表第二行、截短和悬停 |
| `Editor/ImGui/AssetThumbnails.{hpp,cpp}` | 补写模型行写入备用标识的阶段、借用换位和下帧清除，区分可复用像素与失效的列表位置 | 核对会话先取消再 BeginFrame、Use 与换根收拢。图像和 EXR 不走模型替换 |
| `Editor/ImGui/UiTextures.{hpp,cpp}`、`UiRenderer.cpp` | 补写顺延项借用、首次图集读者、字体与装饰区分、分段索引和只替换帧槽副本的条件 | 追到声明、上传、同图重建和提交撤回。CR-001 改后复核整图实际几何与回执 |

**B4 复核。** 以 B3 已读全文和冻结原件逐文件核对 r8 变化，复查以下消费者。未改动运行行为、随包说明或第三方文件。

| 文件 | 复查和补注 | 消费结果 |
|---|---|---|
| `Editor/ImGui/AssetThumbnails.{hpp,cpp}` | 区分尚无结果、已缓存失败、已有像素等待上传和确认就绪。补写名额换位、原因借用和状态提示的字形约束 | 核对 DirectoryHint 在 Use 前读取结果，普通名额被替换时优先说明可见限制 |
| `Editor/ImGui/UiTextures.cpp` | 补写按本轮模型行识别短提示的依据。核对 4 种受限文案及图集缺失时的选择 | 当前字体下各模型状态实测均为 16 个可见字形。图像和 EXR 保留各自提示 |
| `Editor/Panels/DirectoryView.cpp`、`Runtime/Runtime.md` | 补清模型失败时保留来源、延后确定状态，以及 2D 用途与采样顺延的关系。通读运行指南，核对安装 Readme 同源 | 列表和网格用类型与目录标识来源。悬停及选中详情可查三维用途和简化范围。无剩余注释缺口 |

<a id="b4-signoff"></a>
## B 的验收

**B4 · 2026-12-30 · 已签收**

- **最终版本与范围**　I02-D01-T04，`render-model-geometry-thumbnails`，`v2.0@5c4eb80107d01b039aa49853879e0b81ab978c7c` 加 [A4/r8](#a4) 的工作树及 B4 纯注释。两处 Release 程序 SHA-256 为 `fc3fe1e6a4d4c3b2e21e60574d7f4db9f82cda0f1eb82a9c21b08a489c073a1b`。B4 补注后 22 份产品和构建输入键为 `1846382a76d86bc7719fbe9c178f64b2495688ab3d9ce9d6d2fc8c0549f930bc`。逐文件身份、检查范围与限制见[签收清单](../../../../build/I02-D01-T04/B4/inputs.json)及[B4 记录](#b4)。
- **代码正确性已签收**　CR-001 本轮关闭，CR-002 至 CR-005 保持关闭，无撤回，无新增正式问题。覆盖已就绪模型的源几何成图、来源与卸载资格、可见调度、UI 交付、主图隔离及相邻纹理与 EXR 回归。
- **注释可读性已签收**　B1 至 B4 累计覆盖本轮完整第一方文件。B4 仅增改 4 份 C++ 文件的整行说明。L0 核对非注释字节、指令、续行及原有换行均保持，正式运行在补注前完成。已核对 Git 两组差异、未跟踪文本、链接与 OpenSpec 单项及全量严格校验，全量 58/58。
- **交 A**　7.1 已完成。在改动收尾材料前，从仓库根执行 `python -X utf8 -B build/I02-D01-T04/B4/check.py` 核对签收输入与回执。产品或构建输入变化须交 B 复核受影响范围。8.1 至 8.3 仍由 A 处理。

**B3 · 当轮结论**

- 版本与正式问题处置　[复核 A3/r6](#b3)。**退回 A 整改**。[CR-001](#b3-rows) 仍为 P1，CR-002 至 CR-005 保持关闭。无新增编号或误报撤回，保留本单与本轮原件。
- 代码正确性　**未通过，未签收**。首次上传与复用的图位差额已消除。12 行列表切换预览标签时仍可连续阻断原本可交付的主图。
- 注释可读性　**本轮补注及 L0 核对完成，未最终签收**。逐行比对未改非注释内容、指令、续行和既有换行。待 CR-001 修正后复核受影响说明。7.1 留空。
- 检查　工作树身份、Git 两组差异检查、未跟踪文本和本单链接已核对，单 change 与全量严格校验通过，全量 58/58。

**B2 · 上轮结论**

- 版本与正式问题处置　[复核 A2/r4](#b2)，CR-002 至 CR-005 关闭，无撤回。**CR-001 退回 A 整改**。保留本单与 B2 原件，交新候选时注明差异及[多卡对照](#b2-grid)的实测结果。
- 代码正确性　**未通过，未签收**。两种驻留状态均有 OpenGL 主图预算反例。原例恢复和 Vulkan 对照通过不能覆盖这一缺口。
- 注释可读性　**本轮补注与 L0 已完成，未最终签收**。逐行比对表明只增改整行注释，原指令、续行、非注释字节、原有换行和源位置调用行号均保持。待 CR-001 修正后复核受影响的说明。7.1 保持未勾选，未进入 A 的收尾阶段。
- 复核检查　Git 暂存与未暂存差异检查、未跟踪文本和本单本地路径核对通过。OpenSpec 单 change 和全量严格校验通过，全量 58/58。

**B1 · 首审时的结论**

- 版本与正式问题处置　B1 首审 A1/r3，CR-001 至 CR-005 开放。交 A 按原编号保留注释、整改自检并提交新候选。
- 代码正确性与证据　**首审未通过**。主图隔离、遮罩、取景、等价路径恢复与无贴图辨形各有反例，未签收。
- 注释可读性与未覆盖项　完整文件首审与 L0 已完成，现有说明可供整改。上表所列行为变化和新增消费者待 B 复核，未作最终可读性签收。

A 将最终验证记入 change tasks，按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)留存签收记录后复位。
