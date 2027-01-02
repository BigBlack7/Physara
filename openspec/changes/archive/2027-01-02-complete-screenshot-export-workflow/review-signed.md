# Code Review

[当前工作](../../../../Docs/Iteration.md#current-stage) · [审查规范](../../../../.agents/skills/physara-review/SKILL.md) · [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) · [调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)

<a id="handoff"></a>
## 本轮交接

| 项目 | 记录 |
|---|---|
| 状态、轮次与下一责任人 | [B4 已签收代码正确性和注释可读性](#b4-signoff)。CR-001 至 CR-004 全部复核通过。交维护者调度 Agent-A 核对签收输入并做最终验证，尚未归档 |
| 完整任务编号、change 与审查边界 | [I02-D02-T05](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t05) · [complete-screenshot-export-workflow](proposal.md) · [设计](design.md)。三种截图的选择、取源、发布与定位，核对 D02 联验。无新渲染算法、导出格式或项目写入策略 |
| A / B 会话及候选版本 | Agent-A · A4，实际调度待确认。基准 `v2.0@ea76f2b1fbd51ba6544f08886ee3ffdb5713f698`。18 件产品、随包与构建输入 SHA-256 为 `c341601b7986e0360803bee260bf83b5535cf1d17fb42b74f241eb24882a54c3`。[A4 候选](../../../../build/I02-D02-T05/A4/candidate.json) · [A3](../../../../build/I02-D02-T05/A3/candidate.json) · [A2](../../../../build/I02-D02-T05/A2/candidate.json) · [A1](../../../../build/I02-D02-T05/A1/candidate.json) |
| A 建议的审查档位 | 复核建议沿用 [X 档](../../../../Docs/Iteration/AgentModels.md#review-tier) · GPT-6.3 Astra，`max`。需联合检查交换回执、ImGui 子窗口开始布局的时机、排队边沿和主动滚动。重点验证短列表未显示时原目标仍可操作，滚动或失效后不能重放 |
| B 实际审查配置 | 2027-01-02 Agent-B · B1 至 B4 的实际档位、模型、推理级别均待确认。X 为 A 建议。Windows x64，VS 2022 / MSVC 19.44，Release /MT，RTX 4080 Laptop，OpenGL 4.6 NVIDIA 621.01 与 Vulkan。B2 至 B4 的 Vulkan 回报 `driver=2604679168 api=4211045` |
| 检查入口、覆盖与限制 | [B4 复核](#b4) · [签收输入](../../../../build/I02-D02-T05/B4/signed-inputs.json) · [A4 核对与限制](#a4) · [B3 复核](#b3) · [A3 输入、复验与限制](#a3) · [A1 自检](tasks.md#a1) · [双端成品](tasks.md#a1-images) · [I02-D02 联验](tasks.md#a1-joint) · [B1 独立检查](#b1) · [A2 复验入口](#a2) · [B2 复核](#b2) · [问题处置](#问题与整改) |

<a id="a1"></a>
### A1 · 2027-01-02 交审

A1 的 14 件产品、随包及构建输入 SHA-256 为 `62f09a98560a1653ed6a8beab0b7422f6a148138b336dfe722e066395a380012`。首审建议 X 档，核对菜单释放、同次取得重建、复制退休、文件提交及旧请求误投。

**核对候选。** 从仓库根在补注释前运行 `python -X utf8 -B build/I02-D02-T05/handoff.py`。默认[只读检查](../../../../build/I02-D02-T05/handoff.py)核对 HEAD、两类补丁、未跟踪工件、原始文件字节、产物与证据。产品摘要按相对路径排序，对每一项依次拼接路径、零字节、十六进制原始文件 SHA-256、换行，再算 SHA-256。请保留 A1 现场，B 另记自己的差异和复验结果。

- [暂存差异](../../../../build/I02-D02-T05/A1/staged.patch)为空。[未暂存差异](../../../../build/I02-D02-T05/A1/working.patch)共 19 件。Editor 包含 [Workspace.cpp](../../../../Editor/Panels/Workspace.cpp#L1343)、[Workspace.hpp](../../../../Editor/Panels/Workspace.hpp)、[WorkspaceFeedback.cpp](../../../../Editor/Panels/WorkspaceFeedback.cpp#L185)、[EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp#L1270) 和 [ScreenshotTypes.hpp](../../../../Editor/Session/ScreenshotTypes.hpp)。
- Runtime 包含 [Main.cpp](../../../../Runtime/Main.cpp#L398)、[ScreenshotReadbacks.cpp](../../../../Runtime/ScreenshotReadbacks.cpp#L138) 与[声明](../../../../Runtime/ScreenshotReadbacks.hpp)、[ScreenshotEncoding.cpp](../../../../Runtime/ScreenshotEncoding.cpp#L72) 与[声明](../../../../Runtime/ScreenshotEncoding.hpp)、[随包指南](../../../../Runtime/Runtime.md#capture)。Platform 包含 [FolderPicker.cpp](../../../../Platform/FolderPicker.cpp#L61) 与[声明](../../../../Platform/FolderPicker.hpp)、[CMakeLists.txt](../../../../Platform/CMakeLists.txt)。其余是本单、[回读说明](../../../../Docs/Architecture/Lifetime.md#readbacks)、[安装检查](../../../../Docs/Build.md#scene-files)、[迭代入口](../../../../Docs/Iteration.md#current-stage)及 [I02 计划](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02)。
- 未跟踪 6 件，均在[本 change](.)下，含 `.openspec.yaml`、proposal、design、tasks、[截图增量](specs/editor-screenshot-capture/spec.md)和[帧图增量](specs/editor-frame-graph/spec.md)。无新增产品或生成输入。下文相对证据路径均在被忽略的 [build/I02-D02-T05](../../../../build/I02-D02-T05) 下，正式构建无测试依赖。

**检查顺序。** 先核选择前的两套 [View 布局](../../../../Editor/Viewport/Viewport.cpp#L432)和[固定相机拟合](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp#L113)，再对照 [EditorFrame](../../../../Editor/Session/EditorSession.hpp#L31) 与[正常图](../../../../Runtime/Frame.cpp#L1782)的实际生产者。窗口排队时 File 弹层仍可能出现在封存列表。重建、窗口失效、硬拒绝、同一源跨帧和主视口过期要分开判断。继续追到[提交与查询](../../../../Runtime/ScreenshotReadbacks.cpp#L610)、[实际行距](../../../../Runtime/ScreenshotReadbacks.cpp#L646)、[无覆盖提交](../../../../Engine/Core/ResourceIO.cpp#L954)和[按号定位](../../../../Runtime/ScreenshotReadbacks.cpp#L97)。

| 本轮证据 | 核对内容 |
|---|---|
| [构建](../../../../build/I02-D02-T05/A1/product-3.log) · [安装](../../../../build/I02-D02-T05/A1/install-Package.log) | VS 2022 x64 Release，静态 CRT，`p/bin/Release/Physara.exe` 与搬移后的 `Package/bin/Release/Physara.exe` 均为 `e6ebaf51ebab5f62af2d6a5a54a1bd103769f778682c5c0291d9a3f8972bd016`。正式 [GL](../../../../build/I02-D02-T05/A1/opengl.json) 与 [VK](../../../../build/I02-D02-T05/A1/vulkan.json) 采样均完成并正常关闭 |
| [实窗结果](../../../../build/I02-D02-T05/A1/verify3.log) · [解码入口](../../../../build/I02-D02-T05/verify.py) | 从仓库根运行 `python -X utf8 -B build/I02-D02-T05/verify.py`。对照 `FinalGL`、`FinalVK` 的 actions、实窗和菜单截图以及三个文件，另见 [按住缩窗](../../../../build/I02-D02-T05/FinalMenu/explain.png)、[隐藏视口](../../../../build/I02-D02-T05/FinalMenu/hidden.png)、[资源管理器选中项](../../../../build/I02-D02-T05/FinalVK/location.log)、[移走成品](../../../../build/I02-D02-T05/FinalVK/missing.png)。联验看 `Prepare`、`Reopen`、`RefreshUI`。原生操作脚本只向隔离测试窗口发送输入。复跑实窗须换新输出名和项目副本 |
| [队列](../../../../build/I02-D02-T05/A1/cpu3-queue5.log) · [文件](../../../../build/I02-D02-T05/A1/cpu3-files5.log) · [控件](../../../../build/I02-D02-T05/A1/input1-uiinput.log) · [按下中重开](../../../../build/I02-D02-T05/A1/press-uiinput2.log) · [裁剪](../../../../build/I02-D02-T05/A1/clip-uiinput3.log) | [编译入口](../../../../build/I02-D02-T05/check/compile.ps1)对应 `check/` 下的 queue5、files5、uiinput、uiinput2、uiinput3。五组共 545 次断言。录入、列表换序与剪贴板使用受控窗口和回调，检查复制原文不改系统剪贴板 |
| [R2](../../../../build/I02-D02-T05/A1/nativecheck.log) · [Ext](../../../../build/I02-D02-T05/A1/edgecheck.log) | 同上方式运行 [nativecheck.py](../../../../build/I02-D02-T05/nativecheck.py) 和 [edgecheck.py](../../../../build/I02-D02-T05/edgecheck.py)。两端共 24 次隔离进程，按需查各目录的 command.json 和 trace.log。例如 [延迟、曝光](../../../../build/I02-D02-T05/R2vulkanpixels/trace.log)、[排队取消](../../../../build/I02-D02-T05/R2openglqueue/trace.log)、[文件资格](../../../../build/I02-D02-T05/R2vulkanwrites/trace.log)、[共享压力](../../../../build/I02-D02-T05/Extopenglshared/trace.log)、[专属对照](../../../../build/I02-D02-T05/Extvulkancompare/trace.log)、[硬拒绝](../../../../build/I02-D02-T05/Extvulkanhard/trace.log)和[排队换作品](../../../../build/I02-D02-T05/Extopenglcross/trace.log) |

**限制。** 实跑单机 RTX 4080 Laptop GPU，96 DPI，Forward。150% 使用合成度量。隔离程序由 [R2](../../../../build/I02-D02-T05/check/probes.py) 与 [Ext](../../../../build/I02-D02-T05/check/edge.py) 生成，控制请求、查询轮询、工作线程、窗口度量、无槽、图池拒绝或单图额度，实际复制及回收使用原生后端。超大窗口实际被限尺寸，单图拒绝用独立程序一轮收紧到 1 MiB 验证。旧 D16 探针目录缺失，未以旧回执代替本次出图。未覆盖其它 GPU、真实跨 DPI、Debug、全路径、设备丢失或分配耗尽。无性能结论。

<a id="b1"></a>
### B1 · 2027-01-02 独立首审

**未通过，交 A 整改。** 已核对 [T04 归档及 T05 边界](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t05)。补注释前两次从仓库根运行 `python -X utf8 -B build/I02-D02-T05/handoff.py`。分支、HEAD、暂存 0、未暂存 19、未跟踪 6、两份补丁和原始字节与 A1 相符，14 件摘要见表。候选清单 SHA-256 为 `eddcee79db66e6c8db0dae7e8528b5a2891835d34334dfa735d30d1fe9787c4f`。实测均针对 A1 或注明的隔离输入。B1 留存于 [本工作包](../../../../build/I02-D02-T05/B1)。

| 检查 | 观察与边界 |
|---|---|
| 输入及选择，B 实跑 | [隐藏窗口探针](../../../../build/I02-D02-T05/B1/native.py)链接 A1 的 Editor、Platform、RHI 和截图对象。Win32 仅向本进程隐藏窗口投递滚轮、主键消息，经 GLFW、宿主轮询和实际 ImGui 分帧。焦点、指针预置、交换回执和结果列表受控。核对交出的定位编号及隔离剪贴板原文，未启动 Shell 或写系统剪贴板。下列日志的 `PASS checks` 只表示探针走完，误投看 `WRONG_TARGET`，超限看 `OVER_BUDGET` |
| 读回与预算，B 实跑 | [双端边界程序](../../../../build/I02-D02-T05/B1/budget.cpp)用受控窗口身份与等尺寸清色附件，连续执行两张图后再轮询。使用原截图队列，[隔离副本](../../../../build/I02-D02-T05/B1/observe.py)仅在 Map 后记录票据、行距和高度。图执行、提交、EventQuery、Map 与 Unmap 均走原生设备。测试在收取结果前等待完成，仅观察容量，不代表真实桌面尺寸或产品时延 |
| 回归与联验，B 重跑 | 在 B1 目录运行 A1 的 `../check/{queue5,files5,uiinput,uiinput2,uiinput3}.exe`，共 545 次断言通过，覆盖裁剪、缩放、已激活后换代、同名不覆盖、拒绝及取消。仓库根重跑 [verify](../../../../build/I02-D02-T05/B1/verify.log)、[nativecheck](../../../../build/I02-D02-T05/B1/nativecheck.log)、[edgecheck](../../../../build/I02-D02-T05/B1/edgecheck.log) 三份 Python 检查。后两者复核 A1 的 24 次隔离进程记录。抽查实际轨迹，菜单仍在时主路可先交付，同次取得重建两次跳过窗口源，安全 UI 只终结待取源的硬拒绝。另核过期、在途取消、晚到取消、延后读出原曝光、共享压力、专属拒绝、换作品命名及退出 |
| 成品，B 独立解码 | 从仓库根运行 `python -X utf8 -B build/I02-D02-T05/B1/pixels.py`，以 [TinyEXR 和 stb](../../../../build/I02-D02-T05/B1/pixels.cpp)重读已核实的 12 份成品。[全图对照](../../../../build/I02-D02-T05/B1/pixels.log)中标样 EXR 451 × 338、视口 602 × 556、窗口 1280 × 720 跨端逐通道相等。两端菜单遮挡区各与收起后窗口一致，和展开时各有 455852 个通道值不同。EXR 峰值约 259.95，复查两档预曝光和透明中心样点，视口有留边且不带手柄 |
| [4.3 联验](tasks.md#a1-joint)，匹配复用 | 核对开发版 GL、搬移版 VK 的程序、启动项目、设置、同卡 LUID 84046、操作记录、截图及保存副本。非法名后修正，中文作品重开，引用、48 lux、粗糙度 0.85、PCF 512 和 High 与回执一致。602 × 451 的 EXR 全部 814506 个 RGB 分量相同，视口仅两处分量差 1 级。撤销恢复保存点，刷新放弃、保存受阻、确认重建与撤销画面符合预期。另查实际资源管理器[选中路径](../../../../build/I02-D02-T05/FinalVK/location.log)和[移走后拒因](../../../../build/I02-D02-T05/FinalVK/cause.png)。这些记录不覆盖下列竞态 |

**复现与限制。** 从仓库根运行 `.\build\I02-D02-T05\B1\compile.ps1 'uiinputwinmenu,uiinputwindoc,uiinputwinlist,budget,pixels'` 可在原 A1 构建环境链接探针。进入 B1 目录依次运行 `.\uiinputwinmenu.exe`、`.\uiinputwindoc.exe`、`.\uiinputwinlist.exe`、`.\budget.exe vk`、`.\budget.exe`。整改后请在新目录改用新候选的库、对象、头和回读观测副本，保留 A1/B1。B 未重跑 A 的可见桌面全过程、资源管理器或 24 次故障注入，未验证真实跨 DPI、其它设备、Debug、全部路径、设备丢失和内存耗尽。无性能或 D02 最终验收结论。

<a id="a2"></a>
### A2 · 2027-01-02 整改交回

**待 B 复核 [CR-001](#cr-001)、[CR-002](#cr-002)、[CR-003](#cr-003)。** 三项均有复现依据。未改变已确认的选择、发布和容量合同。首审行号见 [A1 源码](../../../../build/I02-D02-T05/B1/before)和 [B1 交回副本](../../../../build/I02-D02-T05/A2/before)，另存有[原问题单](../../../../build/I02-D02-T05/A2/before/Docs/CodeReview.md)及 [B 的原注释补丁](../../../../build/I02-D02-T05/B1/annotations.patch)。只随被替换的状态和算法更新分帧及计费说明。B 的原发现、注释覆盖和首审结论保留在下方。

**版本核对。** 修改前以 [B1 检查](../../../../build/I02-D02-T05/A2/input.log)核对 14 件摘要 `a336f5e30ae6ef883faac8c926ede427ddc847f614157b5ec3286d8b4c515c24`。补注释前从仓库根运行 `python -X utf8 -B build/I02-D02-T05/A2/handoff.py`，默认[只读复查](../../../../build/I02-D02-T05/A2/handoff.py)本次清单与旧证据。产品摘要算法同 A1，新增 4 件 RHI 代码。登记范围如下。

- [暂存](../../../../build/I02-D02-T05/A2/staged.patch)为空。[相对 HEAD 的未暂存差异](../../../../build/I02-D02-T05/A2/working.patch)共 24 件，沿用 A1 的 19 件，增加 [Utils 声明](../../../../RHI/Utils.hpp)、[通用实现](../../../../RHI/Common/Utils.cpp)、[GL staging](../../../../RHI/OpenGL/Staging.cpp)、[VK 复制](../../../../RHI/Vulkan/CommandTextures.cpp)及[适配说明](../../../../RHI/README.md#adaptations)。
- [相对 B1 的差异](../../../../build/I02-D02-T05/A2/from-b1.patch)含上述 5 件、Workspace.cpp / .hpp、WorkspaceFeedback.cpp、ScreenshotReadbacks.cpp / .hpp、回读说明、迭代入口、本单及 change 的三份文档。6 件未跟踪均为 A1 同一 change，proposal 和 design 同步影响面及说明，tasks 更新链接及 A 的 6.1。两份规格增量及元数据原样保留。无新增未跟踪产品或构建输入。以下本机回执均在 [A2](../../../../build/I02-D02-T05/A2) 下。
- 复核建议仍为 **X 档**。重点查原输入与实际交换的先后、列表换序时的原操作、[验证包装层](../../../../RHI/Validation/ValidationDevice.cpp#L1510)交回的设备类型及两端的实际分配、复用和退休。新增 RHI 范围也请纳入完整文件与注释复核。

| 复验入口 | A2 实跑结果 |
|---|---|
| [正式构建](../../../../build/I02-D02-T05/A2/release2.log) · [安装](../../../../build/I02-D02-T05/A2/install.log) | VS 2022 x64 静态 CRT，`cmake --build build/I02-D02-T05/p2 --config Release --target Physara --parallel 10 -- /nr:false`。开发版及搬移后安装版 SHA-256 均为 `fbb0f7c996d3c2cb18a10f38f4a43a9c18bd6cde924226b7bed4f4c78c032a5f` |
| [复现入口](../../../../build/I02-D02-T05/A2/h/compile.ps1) · [输入与预算](../../../../build/I02-D02-T05/A2/setup.py) · [扩展输入](../../../../build/I02-D02-T05/A2/more.py) · [边界](../../../../build/I02-D02-T05/A2/boundaries.py) | 由 A1、B1 输入重新链接 A2 的库与对象。各 CR 日志对应 h 下同名 exe，运行目录另取本工作包副本，保留相对 Sample、p2 路径。budget 和 budgetmix 分别无参数跑 GL、传 `vk` 跑 VK。隐藏窗口投递 Win32 消息，指针、焦点、交换回执和结果列表受控，旧控件探针补交 ReportFrameOutcome。容量探针使用受控附件、实际提交、事件查询与映射，混合组另延后轮询。逐项结果见原 CR |
| [实窗操作](../../../../build/I02-D02-T05/A2/ui.log) · [GL](../../../../build/I02-D02-T05/A2/FinalGL/results.png) · [VK](../../../../build/I02-D02-T05/A2/FinalVK/results.png) · [成品复查](../../../../build/I02-D02-T05/A2/verify.log) · [全图比较](../../../../build/I02-D02-T05/A2/pixels.log) | 从无关目录启动，实点菜单，按 SceneHDR、ViewOutput、FrameOutput 次序，GL 票据 147、180、214，VK 票据 132、166、203。标样三图跨端逐分量一致，原遮挡区与收起后实窗相符。两端重开 [A1 保存的作品副本](../../../../build/I02-D02-T05/A2/Joint/Assets/Scenes)，[GL](../../../../build/I02-D02-T05/A2/Prepare/receipts2.png) 和 [VK](../../../../build/I02-D02-T05/A2/Reopen/receipts.png) 的 EXR 全部 814506 个分量一致，视口仅 2 个分量差 1 级。各端窗口与本端有效区域一致 |
| [R2](../../../../build/I02-D02-T05/A2/nativecheck.log) · [Ext](../../../../build/I02-D02-T05/A2/edgecheck.log) · [严格校验](../../../../build/I02-D02-T05/A2/strict.log) | 以 A2 输入重建两套隔离程序并完成 24 次运行。交叉验证菜单延迟、同次取得重建、原曝光、在途取消、硬拒绝、共享压力、失败恢复和退出。只读核对可从仓库根用 `python -X utf8 -B` 分别运行本目录的 verify.py、h/pixels.py、nativecheck.py、edgecheck.py、links.py |

**限制与复用。** 单机 RTX 4080 Laptop，Release，实窗 96 DPI、Forward。输入探针的原生消息投向隐藏测试窗口，窄窗另行预置滚动和水平滚轮，剪贴板用隔离回调。实际导出和定位另走正式实窗。探针持有查询结果用于复现，整块计量不含驱动分配器开销，单图拒绝仍用独立程序首轮收紧上限。编辑、另存、撤销及刷新沿用 [A1 联验](tasks.md#a1-joint)的操作记录，相关业务实现未改，本轮重开及出图另测。未实跑跨 DPI、其它显卡、Debug、所有路径、设备丢失或耗尽。无性能或最终签收结论。

<a id="b2"></a>
### B2 · 2027-01-02 独立复核

**退回整改。** 当前工作仍为 I02-D02-T05，前置 T04 已归档。补注释前两次从仓库根运行 `python -X utf8 -B build/I02-D02-T05/A2/handoff.py`。[核对结果](../../../../build/I02-D02-T05/B2/handoff.log)与表中基准、change、18 件摘要及 A2 开发版和安装版一致。暂存 0、未暂存 24、未跟踪 6，后者仅含本 change。对照 [A2 原件](../../../../build/I02-D02-T05/B2/before)和 [B1 以来的差异](../../../../build/I02-D02-T05/A2/from-b1.patch)，16 件变化中 9 件为产品输入。A2 清单 SHA-256 为 `4ffd340fc0398fc191eb819df8a8f1e407af57c295a91b10b364778e43eb22ea`。按清单核对 875 件产物、455 件证据和此前 A1、B1 留存。

| 检查 | 本轮依据与边界 |
|---|---|
| 原例与回归，B 实跑 | [重放脚本](../../../../build/I02-D02-T05/B2/replay.py)先验程序摘要，再在隔离目录运行 A2 的 15 个程序共 17 次，均通过。另将 B1 的变宽、重开和列表三组原例只调整着色器位置后重新链接 A2，对照交出的身份、实际占槽、定位号和复制原文。新增无交换回执、连续操作、同秒成品与行距检查，结果见各 CR |
| 成品与联验，B 重读 | 在仓库根用 `python -X utf8 -B` 分别重跑 A2 的 [verify.py](../../../../build/I02-D02-T05/B2/verify.log)、[h/pixels.py](../../../../build/I02-D02-T05/B2/pixels.log)、[nativecheck.py](../../../../build/I02-D02-T05/B2/nativecheck.log) 和 [edgecheck.py](../../../../build/I02-D02-T05/B2/edgecheck.log)。复查 12 份成品，双端标样三图逐通道一致。Joint 与 A1 保存副本一致，重开 EXR 的 814506 个分量相同，视口仅 2 个分量差 1 级。原编辑、撤销和刷新沿用 B1 核过的 4.3 记录，相关实现未改 |
| 复用与限制 | 复核 A2 已存的 24 次隔离进程记录、实窗结果、[定位选中项](../../../../build/I02-D02-T05/A2/Locate/selection.log)和[移走文件后的回执](../../../../build/I02-D02-T05/A2/Missing/locateFailed.png)。B2 未重跑整套桌面和 Shell 流程。新增交互检查向本进程隐藏窗口投递 Win32 消息，经宿主、GLFW 与 ImGui，预置指针和焦点，控制交换回执及结果到达顺序，检查隔离剪贴板回调和定位请求。容量检查使用受控附件与原生设备。未覆盖真实跨 DPI、其它显卡、Debug、全路径、设备丢失或耗尽。无性能或 D02 整体验收结论 |

**反例入口。** [编译脚本](../../../../build/I02-D02-T05/B2/h/compile.ps1)从仓库根运行，参数为 `'uiinputnext,uiinputsaved'`。两份源码直接链接 A2 的库和对象。在 `build/I02-D02-T05/B2/h` 运行 `.\uiinputnext.exe` 和 `.\uiinputsaved.exe`，两轮分别退出 3 和 4。前者使用时间不同的路径，后者使用稳定列表，两个反例可独立触发。复验新候选时请在新目录匹配新库、对象、头文件、着色器和 Sample 副本，保留 [B2 证据清单](../../../../build/I02-D02-T05/B2/evidence.json)所列原件。

<a id="a3"></a>
### A3 · 2027-01-02 整改交回

**待 B 复核 [CR-002](#cr-002) 与 [CR-004](#cr-004)。** 原例在 B2 交回现场均可复现。保留 B2 对 CR-001、003 的通过结论、原发现、[注释补丁](../../../../build/I02-D02-T05/B2/annotations.patch)及[原问题单](../../../../build/I02-D02-T05/A3/before/Docs/CodeReview.md)。B2 所指行号见[交回的实现](../../../../build/I02-D02-T05/A3/before/Editor/Panels/WorkspaceFeedback.cpp)，新增行和正文身份说明已随实现更新。

**输入核对。** B2 实测的 A2 产品摘要为 `a4f71b90daeafd4dd2a1ebc3876be2047af8ceba677759e3c514b519797acc7c`。修改前 [B2 审计](../../../../build/I02-D02-T05/A3/input.log)通过，18 件产品摘要为 `d9ee4c958a211e60d9a47b8f022cfa06b7468de322a4ec90d118b3e4009f89f1`。复核补注释前可从仓库根运行 `python -X utf8 -B build/I02-D02-T05/A3/handoff.py`，默认[只读核对](../../../../build/I02-D02-T05/A3/handoff.py)。本轮沿用 A2 摘要算法，原始证据按各轮清单核对。

- [暂存差异](../../../../build/I02-D02-T05/A3/staged.patch)为空。[相对 HEAD 未暂存](../../../../build/I02-D02-T05/A3/working.patch)24 件，6 件未跟踪仍全部属于[同一 change](.)。无新增未跟踪产品或构建输入。
- [相对 B2](../../../../build/I02-D02-T05/A3/from-b2.patch)只改 [Workspace.hpp](../../../../Editor/Panels/Workspace.hpp#L479)、[WorkspaceFeedback.cpp](../../../../Editor/Panels/WorkspaceFeedback.cpp#L192)、本单及 change 的 proposal、design、tasks。文档同步[行序与身份](design.md#locate)和链接。两份增量未改，6.1 维持已勾选，7.1 留给 B。直接检查[交换和分帧](../../../../Editor/Panels/Workspace.cpp#L1230)、[控件复核](../../../../Editor/Panels/Workspace.cpp#L1318)、[定位核号](../../../../Runtime/ScreenshotReadbacks.cpp#L138)及[完成列表](../../../../Runtime/ScreenshotReadbacks.cpp#L315)。

| A3 检查入口 | 结果与边界 |
|---|---|
| [Release 构建](../../../../build/I02-D02-T05/A3/release.log) · [搬移安装](../../../../build/I02-D02-T05/A3/install.log) | Windows x64，VS 2022，静态 CRT。`cmake --build build/I02-D02-T05/p3 --config Release --target Physara --parallel 10 -- /nr:false`。开发版与安装版 SHA-256 均为 `5a15cd90517135290095ec4231b9169b5bddfb5a6e9ab0fcf9ee4af4b4e88609` |
| [复现与相邻用例](../../../../build/I02-D02-T05/A3/h) · [编译入口](../../../../build/I02-D02-T05/A3/h/compile.ps1) | 23 个探针共运行 25 次，14448 次检查通过，含两个原例各复跑一次。B2 的 uiinputnext、uiinputsaved、uiinputslot 仅调整着色器目录，重新链接 p3 的库和对象。复跑请在同级独立工作目录使用 h 与 Sample 的副本，从仓库根调用副本的 compile.ps1，参数 `'uiinputnext,uiinputsaved'`，进入副本 h 运行同名 exe。Win32 投递给测试进程隐藏窗口，经过宿主、GLFW 和 ImGui。指针、焦点、交换及到达顺序受控，隔离剪贴板检查原文及次数 |
| [实窗](../../../../build/I02-D02-T05/A3/native.log) · [解码结果](../../../../build/I02-D02-T05/A3/verify.log) · [连续三笔](../../../../build/I02-D02-T05/A3/burst.log) | 从无关目录分别运行 [GL 开发版](../../../../build/I02-D02-T05/A3/FinalGL/results.png)和 [VK 安装版](../../../../build/I02-D02-T05/A3/FinalVK/results.png)。SceneHDR、ViewOutput、FrameOutput 票据分别为 142、175、208 和 134、167、201。六份标样各自与 A2 成品字节一致。安装版另从真实菜单连续导出三笔，核对[同秒的两行](../../../../build/I02-D02-T05/A3/Burst/older.png)。[定位选中](../../../../build/I02-D02-T05/A3/Locate/selection.log)与[不存在时保留 Saved](../../../../build/I02-D02-T05/A3/Missing/locateFailed.png)分别实跑，已恢复临时移走的测试图 |
| [原件核对](../../../../build/I02-D02-T05/A3/verify.py) · [文档与勾选](../../../../build/I02-D02-T05/A3/links.py) · [严格校验](../../../../build/I02-D02-T05/A3/strict.log) | 前两项可在根目录用 `python -X utf8 -B` 运行。单项、主规格、全量严格校验通过。任务进度 16/20，未代签 |

**限制与复用。** 本机 RTX 4080 Laptop，实窗 96 DPI、Forward。剪贴板使用受控回调，未写系统剪贴板。同秒 ViewOutput、SceneHDR 使用真实命名和写盘函数配合受控 2 × 2 像素。已复跑[变宽](../../../../build/I02-D02-T05/A3/initial-uiinputwinmenu-local.log)、[重开](../../../../build/I02-D02-T05/A3/initial-uiinputwindoc-local.log)与[延迟确认](../../../../build/I02-D02-T05/A3/initial-uiinputwinkey-local.log)。相对 B2 未改 Runtime、RHI、场景编辑或文件提交，容量和退休沿用 [CR-003](#cr-003) 的已核记录，未重跑 A2 的 24 组注入或全套 [4.3 联验](tasks.md#a1-joint)。未实测其它 GPU、跨 DPI 或 Debug，不作性能或 D02 最终验收结论。

<a id="b3"></a>
### B3 · 2027-01-02 独立复核

**退回整改，仅 CR-002 仍开放。** [当前 T05 及前置 T04](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t05)、change、基准及候选均与表中一致。补注释前两次在根目录运行 `python -X utf8 -B build/I02-D02-T05/A3/handoff.py`。[核对回执](../../../../build/I02-D02-T05/B3/pre-comment.log)确认暂存 0、未暂存 24、未跟踪 6 件均属本轮，未跟踪仅含 change。相对 B2 的 6 件差异与交接一致，仅两件产品代码变化。开发版、搬移安装版均与 [A3](#a3) 的程序摘要一致。按清单核对 875 件产物及 259 件证据，A1 至 B2 原件完整。A3 清单 SHA-256 为 `2e1f78770ee0f7d07340250a8803d1a0feca34bd4bda5212523da6b7324868e4`。

| 覆盖 | 结果与限制 |
|---|---|
| B 实跑输入和队列 | [按程序摘要重放](../../../../build/I02-D02-T05/B3/replay.py) A3 的 23 个检查程序，[均通过](../../../../build/I02-D02-T05/B3/replay.log)。另从 B2 原件调整着色器目录，重链 A3 的 Editor、Platform、RHI 和截图对象，复跑连续操作、同秒复制与无交换原例。CR-001 的[变宽](../../../../build/I02-D02-T05/B3/uiinputwinmenu.log)、[重开](../../../../build/I02-D02-T05/B3/uiinputwindoc.log)、[延迟确认](../../../../build/I02-D02-T05/B3/uiinputwinkey.log)仍拒绝旧目标，新操作一次受理 |
| B 实跑读回 | 用 [A3 源码与既有观测点](../../../../build/I02-D02-T05/B3/budget.py)复跑 CR-003。[GL](../../../../build/I02-D02-T05/B3/budget-gl.log) 和 [VK](../../../../build/I02-D02-T05/B3/budget-vk.log) 的 4094 × 3072 至 3074 统计与映射行距乘完整高度一致。3073 时仅 VK 顺延第二笔，3074 时两端都顺延，退休后原号恢复。[GL](../../../../build/I02-D02-T05/B3/budgetmix-gl.log) 和 [VK](../../../../build/I02-D02-T05/B3/budgetmix-vk.log) 混合请求取消、后项先行和复用通过。使用受控附件与真实提交和映射，混合组延后轮询 |
| 画面及联验 | 重跑 A3 的 [verify.py](../../../../build/I02-D02-T05/B3/verify.log)，核对原生票据、解码及窗口遮挡区。六份标样与 B2 核过的 A2 成品逐字节相同。回看[同秒两行](../../../../build/I02-D02-T05/A3/Burst/older.png)、[实际选中](../../../../build/I02-D02-T05/A3/Locate/selection.log)和[文件移走后的独立拒因](../../../../build/I02-D02-T05/A3/Missing/locateFailed.png)。场景、读回和文件提交未改，沿用 B1、B2 的 4.3 联验与 A2 的 24 次隔离记录。未重跑整套可见桌面或资源管理器操作，未测其它显卡、真实跨 DPI、Debug、设备丢失或耗尽。无性能或 D02 最终验收结论 |

**本轮反例的边界。** [GL](../../../../build/I02-D02-T05/B3/h/uiinputwheel.cpp) 与 [VK](../../../../build/I02-D02-T05/B3/h/uiinputwheelvk.cpp) 各向本进程 1280 × 720 的隐藏窗口投递 Win32 滚轮和主键消息，经过宿主、GLFW、实际会话与 ImGui。用 2 × 2 受控像素调用正式命名、编码和写盘函数。预置焦点及指针，按完成顺序提供快照，控制是否回传窗口交换。定位只观察会话交出的编号，复制检查隔离回调次数和原文。未强制真实交换链耗尽，未写系统剪贴板。原件见 [B3 清单](../../../../build/I02-D02-T05/B3/evidence.json)。

<a id="a4"></a>
### A4 · 2027-01-02 整改交回

**待 B 复核 [CR-002](#cr-002)。** [B3 原记录](#b3)实测 A3 的产品摘要 `843923a0f1116e426840cfe21a152c248768b0a572a6a94ec09d4c54800a9ef5`。修改前在仓库根运行 [B3 审计](../../../../build/I02-D02-T05/A4/input.log)，补注释后 18 件摘要 `ec1c42360af416756d930dd1e5b185f28405a5e351b77e4f16fca77d5a29a0aa` 与现场相符。保留[交回原件](../../../../build/I02-D02-T05/A4/before/Docs/CodeReview.md)、[注释补丁](../../../../build/I02-D02-T05/B3/annotations.patch)和[当时的实现](../../../../build/I02-D02-T05/A4/before/Editor/Panels/WorkspaceFeedback.cpp)。本轮只随滚动处理补充说明，保留 B 的原发现和复核记录。

**核对版本。** B 补注释前从根目录运行 `python -X utf8 -B build/I02-D02-T05/A4/handoff.py`。[默认只读](../../../../build/I02-D02-T05/A4/handoff.py)，摘要算法同 A3。[暂存差异](../../../../build/I02-D02-T05/A4/staged.patch)为空，[相对 HEAD 未暂存](../../../../build/I02-D02-T05/A4/working.patch)24 件，6 件未跟踪仍为同一 change 的工件。无新增未跟踪产品或构建输入。

[相对 B3 差异](../../../../build/I02-D02-T05/A4/from-b3.patch)共 7 件。产品只改 [Workspace.hpp](../../../../Editor/Panels/Workspace.hpp#L516)、[Workspace.cpp](../../../../Editor/Panels/Workspace.cpp#L1230) 与 [WorkspaceFeedback.cpp](../../../../Editor/Panels/WorkspaceFeedback.cpp#L202)。另改本单和 change 的 proposal、design、tasks，更新[设计说明](design.md#locate)及代码跳转。两份规格增量未改，任务仍为 16/20。保留 B 对 CR-001、003、004 的复核结果，7.1 未勾选。

| 本轮检查 | 证据和边界 |
|---|---|
| [构建](../../../../build/I02-D02-T05/A4/release-final.log) · [安装](../../../../build/I02-D02-T05/A4/install.log) | VS 2022 x64 静态 CRT，`cmake --build build/I02-D02-T05/p4 --config Release --target Physara --parallel 10 -- /nr:false`。开发版与搬移安装版程序均为 `158a60432c251dbcd49fdb5f331fbab56a58dbcc619025745f482f7a868b2bcf` |
| [原例 GL](../../../../build/I02-D02-T05/A4/h/uiinputwheel.cpp) · [原例 VK](../../../../build/I02-D02-T05/A4/h/uiinputwheelvk.cpp) · [扩展输入](../../../../build/I02-D02-T05/A4/extend.py) | 原例仅调整着色器路径，重新链接 p4 的库与对象。[编译](../../../../build/I02-D02-T05/A4/final-build.log)后共 25 个程序，另测[拖动滚动条](../../../../build/I02-D02-T05/A4/h/uiinputbar.cpp)，最终 26 个程序共 27946 次检查通过。复跑可在 A4 的同级隔离目录放置 [h](../../../../build/I02-D02-T05/A4/h) 中的源码、头、[编译脚本](../../../../build/I02-D02-T05/A4/h/compile.ps1)及与 h 平级的 [Sample](../../../../build/I02-D02-T05/A4/Sample) 副本。从仓库根调副本的 compile.ps1，参数 `'uiinputwheel,uiinputwheelvk,uiinputend'`，再进副本 h 执行同名 exe。核对退出 0、每次仅命中原请求一次及 `misses=0` |
| [正式实窗](../../../../build/I02-D02-T05/A4/native.log) · [解码核对](../../../../build/I02-D02-T05/A4/verify.log) | 单机 RTX 4080 Laptop，96 DPI、Forward。从无关目录启动 [GL 开发版](../../../../build/I02-D02-T05/A4/FinalGL/older.png)与 [VK 安装版](../../../../build/I02-D02-T05/A4/FinalVK/older.png)。SceneHDR、ViewOutput、FrameOutput 票据依次为 120、152、184 和 145、187、233。六份标样与 A3 对应文件逐字节一致。另测[滚到底后的 #2](../../../../build/I02-D02-T05/A4/Locate/older.png)，[界面回执](../../../../build/I02-D02-T05/A4/Locate/back.png)与[资源管理器实际选中路径](../../../../build/I02-D02-T05/A4/Locate/selection.log)均指向 ViewOutput。另一次临时移走 #3 后[拒因和 Saved 并存](../../../../build/I02-D02-T05/A4/Missing/locateFailed.png)，已恢复该测试文件 |
| [严格校验](../../../../build/I02-D02-T05/A4/strict.log) · [文档及勾选](../../../../build/I02-D02-T05/A4/links.py) | 从根目录用 `python -X utf8 -B` 运行 A4 的 [verify.py](../../../../build/I02-D02-T05/A4/verify.py) 和 links.py 可分别复查实窗记录与链接、增量场景、B 的历史记录和任务归属 |

**限制。** 原例用隐藏窗口投递 Win32 输入、正式命名和编码函数、2 × 2 受控像素与隔离剪贴板。控制交换回执与结果到达次序，未强制真实交换链耗尽。拖动初测遇到隐藏窗口移出消息，改用原生按下、释放与逐帧核对的预置中间坐标。未操作系统剪贴板。未测其它 GPU、真实跨 DPI 或 Debug。Runtime、RHI 和作品读写未改，沿用 [B3](#b3) 核过的容量、退休、原 24 组故障注入和 [4.3 联验](tasks.md#a1-joint)记录。无性能或最终验收结论。

<a id="b4"></a>
### B4 · 2027-01-02 独立复核

**[CR-002](#cr-002) 复核通过。** 当前 [I02-D02-T05](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t05) 的前置 T04 已归档，活动 change 为 `complete-screenshot-export-workflow`。补注释前两次从仓库根运行 `python -X utf8 -B build/I02-D02-T05/A4/handoff.py`。[实际输入](../../../../build/I02-D02-T05/B4/pre-comments.log)与 A4 一致，暂存 0 件、未暂存 24 件，6 件未跟踪文件均为本 change 工件。对照 [B3 以来的 7 件差异](../../../../build/I02-D02-T05/A4/from-b3.patch)，产品仅改 Workspace.hpp、Workspace.cpp 和 WorkspaceFeedback.cpp，其余为本单与 proposal、design、tasks。两份增量未改。A4 清单 SHA-256 为 `ab44fd7e95689525d8d9b83f57cecdb06f5fe1a1f76f92784c31232f979181c0`，按清单核对 875 件产物、303 件证据及 A1 至 B3 原件。

| B4 实跑 | 结果 |
|---|---|
| [核对程序后重放](../../../../build/I02-D02-T05/B4/replay.py) · [结果](../../../../build/I02-D02-T05/B4/replay.log) | A4 的 26 个程序在隔离目录共 27946 次检查通过。另用[原例准备脚本](../../../../build/I02-D02-T05/B4/original.py)和[编译入口](../../../../build/I02-D02-T05/B4/h/compile.ps1)重新链接 p4 的库和对象。B3 两端滚轮原例、边界及[裁剪恢复](../../../../build/I02-D02-T05/B4/uiinput3-local.log)、[队列](../../../../build/I02-D02-T05/B4/queue5-local.log)、[文件提交](../../../../build/I02-D02-T05/B4/files5-local.log)均通过 |
| CR-001 | [变宽](../../../../build/I02-D02-T05/B4/reg-uiinputwinmenu.log)仍按 1280、度量代 1 拒绝旧操作，[重开](../../../../build/I02-D02-T05/B4/reg-uiinputwindoc.log)后代 2 的选择未占用代 3 的槽。核对[按住后换代](../../../../build/I02-D02-T05/B4/uiinput2-local.log)、[延迟 Enter](../../../../build/I02-D02-T05/B4/reg-uiinputwinkey.log)和[重新测量](../../../../build/I02-D02-T05/B4/reg-uiinputwinmeasure.log)，恢复后新选择只受理一次 |
| CR-003 | 以相同的读回实现和既有观测点重跑 [GL](../../../../build/I02-D02-T05/B4/budget-gl.log) 和 [VK](../../../../build/I02-D02-T05/B4/budget-vk.log)。宽 4094、高 3072 时 VK 两块恰为 100663296 B。高 3073 仅 VK 顺延，高 3074 两端均顺延，统计与映射行距乘创建高度一致。[GL](../../../../build/I02-D02-T05/B4/budgetmix-gl.log) 与 [VK](../../../../build/I02-D02-T05/B4/budgetmix-vk.log) 均保持取消计费、后项推进、原号恢复和宽端点复用。混合组受控延后轮询 |
| CR-004 | [同秒和跨秒](../../../../build/I02-D02-T05/B4/reg-uiinputsaved.log)、[视口](../../../../build/I02-D02-T05/B4/reg-uiinputview.log)、[HDR](../../../../build/I02-D02-T05/B4/reg-uiinputhdr.log) 和[相同低位编号](../../../../build/I02-D02-T05/B4/reg-uiinputlow.log)均取得所选原文，两个按钮 ID 互异。另验[正文替换](../../../../build/I02-D02-T05/B4/reg-uiinputraw.log)、[未解决详情与拒因](../../../../build/I02-D02-T05/B4/reg-uiinputdetails.log)、[剪贴板不可用或读回不符](../../../../build/I02-D02-T05/B4/uiinput-local.log) |

**实窗、画面与复用。** 从仓库根重跑 A4 的 [verify.py](../../../../build/I02-D02-T05/B4/verify.log)。开发及安装程序均为 `158a60432c251dbcd49fdb5f331fbab56a58dbcc619025745f482f7a868b2bcf`。对应三出口的 GL 票据 120、152、184 与 VK 票据 145、187、233 可追到实际出图。核对 EXR 451 × 338、视口 602 × 556 和窗口 1280 × 720 的样点、留边、叠加与菜单遮挡区，六份标样与 A3 逐字节相同。回看[滚动后的 #2](../../../../build/I02-D02-T05/A4/Locate/older.png)、[返回回执](../../../../build/I02-D02-T05/A4/Locate/back.png)与[实际选中路径](../../../../build/I02-D02-T05/A4/Locate/selection.log)，均对应 ViewOutput。移走 #3 后[定位失败与 Saved 并存](../../../../build/I02-D02-T05/A4/Missing/locateFailed.png)。场景编辑、读回生产与文件提交未变，沿用 B1、B2 已核的 [4.3 联验](tasks.md#a1-joint)、A2 的 24 组隔离记录与多级行距检查。

**限制。** B4 重新运行隐藏窗口和原生后端检查，复查 A4 留存的桌面、安装版及资源管理器回执。输入投向本进程测试窗口，经过 Win32、GLFW、会话和 ImGui，预置指针及焦点，控制结果到达与交换回执，按需延迟边沿。路径由正式命名和编码函数写入隔离目录，用受控像素和剪贴板回调查原文，定位检查会话交出的编号。未操作系统剪贴板，未强制真实交换链耗尽。单机实窗 96 DPI、Forward，未实测跨 DPI、其它显卡、Debug、所有路径、设备丢失或内存耗尽。无性能或 D02 整体验收结论。

<a id="问题与整改"></a>
## 审查发现与整改

<a id="cr-001"></a>
### CR-001 [P1] 分帧处理的旧菜单点击可以截取新尺寸或新文档

- **位置与依据**　[DrawScreenshots](../../../../Editor/Panels/Workspace.cpp#L1185) 在 [ImGui 识别按下](../../../../Editor/Panels/Workspace.cpp#L1209)时才取当轮目标。滚轮可使[主键事件留在队列](../../../../ThirdParty/imgui/imgui.cpp#L11424)。此时 [Accept](../../../../Runtime/ScreenshotReadbacks.cpp#L259) 比较的是新快照和新目标，无法发现替换。违反[受理前复核](specs/editor-screenshot-capture/spec.md#L17)与[旧输入不得转交](../../../specs/editor-session-input/spec.md#L329)。
- **触发与影响**　1280 × 720 展开子菜单，滚轮、横移 1 像素、滚轮、主键按下与释放同批到达。两个主键边沿都已到宿主但还未激活控件。其间将客户区改为 1288 × 720，[旧窗口点击](../../../../build/I02-D02-T05/B1/winmenu.log#L8)被按宽 1288、度量代 3 受理。改点 ViewOutput 并在分帧期间重开相同文件，[Scene 代 2 的点击](../../../../build/I02-D02-T05/B1/windoc.log#L7)占用代 3 的一个槽且无拒因。用户未重新选择就可启动另一目标的导出。观察到受理，未将探针视作已写出文件。
- **修正与复验**　从原输入对应的可见选择核对来源和目标，覆盖尚未派发的按下及确认。目标不符时给出重选原因，不占槽、不复制。分别重放[变宽](../../../../build/I02-D02-T05/B1/uiinputwinmenu.cpp)和[重开](../../../../build/I02-D02-T05/B1/uiinputwindoc.cpp)，补验延迟但目标未变、正常按住后变更、键盘确认及恢复后新点击。合格操作只产生一笔，窗口仅换文档仍按窗口资格判断。
- [x] A 已整改并自检
- **A2 判断与修正**　成立。先前在控件激活时才读取尺寸，错过了分帧前的目标。[工作区](../../../../Editor/Panels/Workspace.cpp#L1230)按原始序号处理本轮已消费和剩余事件，按[交换过的布局](../../../../Editor/Panels/Workspace.cpp#L1166)核对可见命中范围或导航焦点，另查迟到原生消息的时间。按下只保留值，实际触发仍须[匹配控件及来源](../../../../Editor/Panels/Workspace.cpp#L1318)。重新测量时的旧确认只给出拒因，[受理](../../../../Runtime/ScreenshotReadbacks.cpp#L239)继续按主路与窗口各自目标核对。
- **A2 自检**　[变宽](../../../../build/I02-D02-T05/A2/full-uiinputwinmenu-local.log)仍指向 1280、度量代 1，1288 的窗口未获旧请求。重新点击才受理 #1。[重开](../../../../build/I02-D02-T05/A2/full-uiinputwindoc-local.log)保留 Scene 代 2，代 3 拒绝，不占槽。同窗口仅换文档仍能截窗口图。[按住后更换](../../../../build/I02-D02-T05/A2/full-uiinput2-local.log)、[延迟 Enter](../../../../build/I02-D02-T05/A2/full-uiinputwinkey-local.log)及[重新测量当轮确认](../../../../build/I02-D02-T05/A2/full-uiinputwinmeasure-local.log)均通过。仅悬停时无键盘确认，正式对照用方向键建立可见焦点。实窗[重选提示](../../../../build/I02-D02-T05/A2/FinalMenu/explain.png)与[恢复出图](../../../../build/I02-D02-T05/A2/edgecheck.log)相符。
- [x] B 已复核通过
- **B2 复核**　[原变宽](../../../../build/I02-D02-T05/B2/uiinputoldmenu.log)的两个边沿分帧后仍选择 1280、度量代 1，1288 下无占槽。[原重开](../../../../build/I02-D02-T05/B2/uiinputolddoc.log)仍交出 Scene 代 2，代 3 拒绝且无占槽。另验[重选才受理 #1](../../../../build/I02-D02-T05/B2/uiinputwinmenu.log)、[同窗口只换文档](../../../../build/I02-D02-T05/B2/uiinputwindoc.log)、[按住换代](../../../../build/I02-D02-T05/B2/uiinput2.log)、[延迟 Enter](../../../../build/I02-D02-T05/B2/uiinputwinkey.log)和[重新测量](../../../../build/I02-D02-T05/B2/uiinputwinmeasure.log)。旧选择未转交，新确认只产生一笔。已补交换、焦点、事件序号及目标副本的说明。

<a id="cr-002"></a>
### CR-002 [P1] 成品换序早于按钮激活时，定位和路径复制误投到新首行

- **位置与依据**　[DrawCaptureFeedback](../../../../Editor/Panels/WorkspaceFeedback.cpp#L246) 依赖已有 ActiveId 固定行序，[按钮](../../../../Editor/Panels/WorkspaceFeedback.cpp#L301)在本轮列表上才取得编号或路径。[运行时核号](../../../../Runtime/ScreenshotReadbacks.cpp#L154)只能验证传来的记录仍成功，无法还原原选项。见[成品定位](specs/editor-screenshot-capture/spec.md#L94)和[异步反馈期间的操作](../../../specs/editor-session-input/spec.md#L319)。
- **触发与影响**　Details > Capture 顶部已显示 #7，#8 仍在写入。滚轮向上与一次完整点击同批到达，滚动量始终为 0。按下尚在排队时 #8 成功并插到 #7 之前。[定位](../../../../build/I02-D02-T05/B1/winlist.log#L17)交出了 8，[复制](../../../../build/I02-D02-T05/B1/winlist.log#L33)取得 `D:/b/reuse.png`，均非原来点选的 #7。若先激活再换序，或同样延迟但不换序，两按钮均命中 #7。用户可能交付错误作品的路径。
- **修正与复验**　让操作从原交互开始就绑定原请求、动作及正文，覆盖分帧前缀。目标仍有效时保持原操作，淘汰或中断后撤销，不得重定向。重跑[列表对照](../../../../build/I02-D02-T05/B1/uiinputwinlist.cpp)，核对定位号和隔离复制原文。再测窄窗滚动、旧项淘汰、低 32 位相同、按号取消、恢复后的新点击及定位失败保留 Saved。
- [x] A 已整改并自检
- **A2 判断与修正**　成立。原先固定行序晚于输入到达，Runtime 无法判断 UI 是否交错编号。[列表](../../../../Editor/Panels/WorkspaceFeedback.cpp#L185)从按下排队起保留行序、空位与滚动范围。仅发起操作的子窗口中同一动作、完整编号及来源可继续。复制还按原文字节参与的控件身份核对，实际内容取当轮匹配记录。淘汰、入口中断或失焦后不能转投。指名取消也经同一检查。
- **A2 自检**　[原六组对照](../../../../build/I02-D02-T05/A2/full-uiinputwinlist-local.log)中三次定位都交出 7，三次复制均得到含中文、`###` 和百分号的原路径。[同帧插入、淘汰、失焦和低位相同](../../../../build/I02-D02-T05/A2/full-uiinputwinextra-local.log)均通过，恢复后新点击命中 4294967303。[410 像素窄窗](../../../../build/I02-D02-T05/A2/narrow-uiinputwinnarrow-local.log)在滚动量 94、两边沿待消费时换序，原 #7 的定位和复制保持有效。[取消](../../../../build/I02-D02-T05/A2/full-uiinputwincancel-local.log)不会交给新占槽项。[安装版选中路径](../../../../build/I02-D02-T05/A2/Locate/selection.log)是原文件，另一次临时移走 #3 后[定位失败与 Saved 同时可见](../../../../build/I02-D02-T05/A2/Missing/locateFailed.png)，随后恢复测试文件。
- [x] B 已复核通过
- **B2 复核未通过，沿原编号退回**　[原六组](../../../../build/I02-D02-T05/B2/uiinputoldlist.log)均落在 #7，误投已消除。[窄窗滚动](../../../../build/I02-D02-T05/B2/uiinputwinnarrow.log)、[淘汰、失焦及同低位编号](../../../../build/I02-D02-T05/B2/uiinputwinextra.log)、[指名取消](../../../../build/I02-D02-T05/B2/uiinputwincancel.log)通过。另让 #8 排到首行后连续四轮不给交换回执，[旧按下仍命中 #7，恢复后新点击命中 #8](../../../../build/I02-D02-T05/B2/uiinputslot.log)。
- **剩余反例**　按住 #7 的复制，#8 在此期间完成并显示在其下方。释放成功，紧接的下一轮按住可见的 #8。若此时 #9 完成，#8 仍在最近三项内，按下到释放坐标不动、滚动量为 0，却既不能[定位 #8](../../../../build/I02-D02-T05/B2/uiinputnext.log#L28)，也不能[复制 #8](../../../../build/I02-D02-T05/B2/uiinputnext.log#L56)。两种操作分别独立运行，未投给 #9。省去 #9 完成后两者均成功。[第二轮](../../../../build/I02-D02-T05/B2/uiinputnext-repeat.log)同样漏两次。用户必须重新点击仍有效的成品。
- **位置、依据与复验**　[沿用上次行序](../../../../Editor/Panels/WorkspaceFeedback.cpp#L252)时，[新增行只绘制未登记](../../../../Editor/Panels/WorkspaceFeedback.cpp#L337)。没有空闲布局重收行序，下一次按下只固定 #7，#9 能挤到 #8 前面。#8 离开裁剪区后[手势被清除](../../../../Editor/Panels/Workspace.cpp#L1252)。依[换序期间保留原操作](specs/editor-screenshot-capture/spec.md#L94)，已交换且可点的新增行也应能承接下一次操作。请保留淘汰和中断保护，重跑[连续操作](../../../../build/I02-D02-T05/B2/h/uiinputnext.cpp)，有无第三笔完成都应仅交出一次 #8 或其完整路径，`misses=0`。再验窄窗、排队边沿和失效取消。已按当前行为说明行序收集边界，整改后需复核。
- **A3 判断与修正**　反例成立。#8 在前次按住期间已绘制，却没有写入下一次交换可用的行序。现在[按实际顺序登记](../../../../Editor/Panels/WorkspaceFeedback.cpp#L318)每一行，包含按住和释放当轮的新结果。交换前保留原布局，交换后从最新可见记录认领下一次按下。[前项淘汰](../../../../Editor/Panels/WorkspaceFeedback.cpp#L407)只为仍有效行保留必要的内容坐标，不继续登记失效项。
- **A3 自检**　[旧程序复现](../../../../build/I02-D02-T05/A3/reproduce-uiinputnext.log)漏两次，退出 3。A3 [原例](../../../../build/I02-D02-T05/A3/initial-uiinputnext-local.log)和[复跑](../../../../build/I02-D02-T05/A3/repeat-uiinputnext-local.log)均为 `misses=0`，有无 #9 完成均取得 #8 的定位号或原路径。另验[延后两边沿](../../../../build/I02-D02-T05/A3/initial-uiinputchainkeys-local.log)、[前项淘汰](../../../../build/I02-D02-T05/A3/initial-uiinputprefix-local.log)、[无交换回执](../../../../build/I02-D02-T05/A3/initial-uiinputslot-local.log)、[窄窗滚动](../../../../build/I02-D02-T05/A3/initial-uiinputwinnarrow-local.log)、[失焦及目标淘汰](../../../../build/I02-D02-T05/A3/initial-uiinputwinextra-local.log)和[指名取消](../../../../build/I02-D02-T05/A3/initial-uiinputwincancel-local.log)，均通过。

- **B3 复核未通过，沿 CR-002 退回**　[首审六组](../../../../build/I02-D02-T05/B3/uiinputwinlist.log)仍命中 #7。[B2 连续操作](../../../../build/I02-D02-T05/B3/uiinputnext.log)四组均命中 #8，`misses=0`。[延迟边沿](../../../../build/I02-D02-T05/B3/uiinputchainkeys.log)、[前项淘汰](../../../../build/I02-D02-T05/B3/uiinputprefix.log)、[窄窗](../../../../build/I02-D02-T05/B3/uiinputwinnarrow.log)、[无交换但滚动量为零](../../../../build/I02-D02-T05/B3/uiinputslot.log)、[失焦和目标淘汰](../../../../build/I02-D02-T05/B3/uiinputwinextra.log)及[取消](../../../../build/I02-D02-T05/B3/uiinputwincancel.log)通过。剩余缺口是未交换时列表变短，影响原可见目标。
- **反例与影响**　详情已有 #8、#7、#6，#6 的长文件名多占一行。用滚轮到底，指向 #7。#9 完成并挤出 #6，CPU 布局一次但窗口没有交换。没有继续滚动或移动指针，在上次显示的 #7 按下并释放。[GL 定位](../../../../build/I02-D02-T05/B3/uiinputwheel.log#L11)在 (770, 464) 未交出编号，[VK 复制](../../../../build/I02-D02-T05/B3/uiinputwheelvk.log#L11)在 (895, 464) 未调用剪贴板。两端滚动量均从 219 被限制到 203，#7 仍有效。未交换一轮、[再延迟两个边沿](../../../../build/I02-D02-T05/B3/uiinputwheel.log#L39)及未交换三轮，各测定位和复制，两端各漏 6 次。未误投给替补行。[同轮到达](../../../../build/I02-D02-T05/B3/uiinputwheel.log#L25)、[滚动未触及新上限](../../../../build/I02-D02-T05/B3/uiinputend.log)及换序后重新点击均成功。
- **位置与依据**　[槽忙时仍推进 UI](../../../../Runtime/Main.cpp#L497)及[截图完成](../../../../Runtime/Main.cpp#L534)。[原按下](../../../../Editor/Panels/Workspace.cpp#L1244)沿用最后一次已交换的布局，但 [ImGui 在子窗口开始时](../../../../ThirdParty/imgui/imgui.cpp#L8661)用上轮内容尺寸限制滚动。[固定行首](../../../../Editor/Panels/WorkspaceFeedback.cpp#L424)只保留内容坐标，[维持下沿](../../../../Editor/Panels/WorkspaceFeedback.cpp#L400)此时已晚。参见[异步反馈中的命中范围](../../../specs/editor-session-input/spec.md#L317)、[原目标](design.md#locate)与[成品操作](specs/editor-screenshot-capture/spec.md#L94)。
- **修正预期及复验**　用户未滚动时，未呈现的中间布局不能改变原有效操作的命中位置。保留用户主动滚动、失焦、入口中断及目标淘汰规则。用匹配新候选的独立副本从仓库根调用[编译入口](../../../../build/I02-D02-T05/B3/h/compile.ps1)，参数 `'uiinputwheel,uiinputwheelvk'`，在副本 h 依次执行两份同名 exe。当前均退出 3，期望均退出 0、`misses=0`，每次只交出一次 7 或 #7 的完整原文。保留前述各组成功对照，并确认释放后可自然滚动及重新选中。
- **A4 判断与修正**　反例成立。[旧 GL](../../../../build/I02-D02-T05/A4/before-uiinputwheel.log) 与 [旧 VK](../../../../build/I02-D02-T05/A4/before-uiinputwheelvk.log) 各漏 6 次。ImGui 在开始子窗口时采用上一轮 CPU 布局的内容尺寸，原来只延续行首和绘制后的下沿，无法阻止此前的滚动收缩。现随交换记录同一子窗口的滚动量、内容高度和窗口度量。[详情](../../../../Editor/Panels/WorkspaceFeedback.cpp#L1192)与[菜单](../../../../Editor/Panels/Workspace.cpp#L1456)都在 BeginChild 前[保护原可见范围](../../../../Editor/Panels/WorkspaceFeedback.cpp#L202)。未交换的布局或待完成的操作仍使用已显示的范围。原偏移若已自动缩减，只有未收到主动滚动时才恢复。确认交换且没有待完成操作后按自然高度滚动。原有请求、原文、失焦及淘汰核对保留。
- **A4 原例**　[GL](../../../../build/I02-D02-T05/A4/final-uiinputwheel-local.log) 和 [VK](../../../../build/I02-D02-T05/A4/final-uiinputwheelvk-local.log) 各 8 组，均退出 0、`misses=0`。#7 在滚动量 219 的原位置只定位一次或复制一次完整路径。释放后自然收至 203，重新点击仍只命中 #7。[未触新上限](../../../../build/I02-D02-T05/A4/final-uiinputend-local.log)和[短列表已显示、自动收紧未交换](../../../../build/I02-D02-T05/A4/final-uiinputscrollmore-local.log)均通过，后者原位置已是 #8，只命中 #8。
- **A4 相邻回归**　[主动滚轮](../../../../build/I02-D02-T05/A4/final-uiinputmanual-local.log)从 219 到 139，[拖动滚动条](../../../../build/I02-D02-T05/A4/drag-uiinputbar-local.log)到 146，恢复交换后均保留用户位置，新点击命中 #9。[淘汰或失焦](../../../../build/I02-D02-T05/A4/final-uiinputclipwheel-local.log)未执行旧操作。[菜单历史](../../../../build/I02-D02-T05/A4/final-uiinputhistory-local.log)在未交换四轮后仍只复制 #7 原拒因一次。另验[连续操作](../../../../build/I02-D02-T05/A4/final-uiinputnext-local.log)、[两边沿延迟](../../../../build/I02-D02-T05/A4/final-uiinputchainkeys-local.log)、[窄窗](../../../../build/I02-D02-T05/A4/final-uiinputwinnarrow-local.log)、[指名取消](../../../../build/I02-D02-T05/A4/final-uiinputwincancel-local.log)、[同秒复制](../../../../build/I02-D02-T05/A4/final-uiinputsaved-local.log)和[旧菜单点击](../../../../build/I02-D02-T05/A4/final-uiinputwinmenu-local.log)，均通过。

- **B4 原例通过**　[首审六组](../../../../build/I02-D02-T05/B4/reg-uiinputwinlist.log)保持 #7，[B2 连续点击](../../../../build/I02-D02-T05/B4/reg-uiinputnext.log)四组均命中 #8。B3 原程序只改着色器目录后重链，在 [GL](../../../../build/I02-D02-T05/B4/uiinputwheel-local.log) 与 [VK](../../../../build/I02-D02-T05/B4/uiinputwheelvk-local.log) 各测 8 组。长尾 #6 淘汰后，未交换一轮、三轮及边沿延迟时均在滚动量 219 的原位置只操作一次 #7，`misses=0`。自然收紧后 8 次新点击也逐一命中。[边界](../../../../build/I02-D02-T05/B4/uiinputend-local.log)通过。[短列表先交换](../../../../build/I02-D02-T05/B4/reg-uiinputscrollmore.log)时原位置已显示 #8，只能操作 #8，随后自然收至 203。
- **B4 独立组合**　从[原例扩展](../../../../build/I02-D02-T05/B4/additional.py)两组各四次。[VK 连续操作](../../../../build/I02-D02-T05/B4/uiinputcarry.log)在 #7 释放后立即按下新显示的 #9，中间 #10 完成淘汰 #7，直接按下及两边沿排队都仅取得一次 #9 或其原路径。[GL 键盘](../../../../build/I02-D02-T05/B4/uiinputnav.log)用方向键建立焦点，未交换期间以 Enter 或延迟的空格确认，定位和复制均只作用于原 #7。复验时在 B4 同级隔离目录放置 h 和 Sample 副本。从仓库根调用副本中的 [compile.ps1](../../../../build/I02-D02-T05/B4/h/compile.ps1)，参数 `'uiinputwheel,uiinputwheelvk,uiinputcarry,uiinputnav'`，在副本 h 运行同名 exe。
- **B4 回归与判断**　[滚轮](../../../../build/I02-D02-T05/B4/reg-uiinputmanual.log)从 219 至 139，[拖动](../../../../build/I02-D02-T05/B4/reg-uiinputbar.log)至 146，恢复交换后用户位置保留，未重放原点击。[淘汰和失焦](../../../../build/I02-D02-T05/B4/reg-uiinputclipwheel.log)、[菜单历史](../../../../build/I02-D02-T05/B4/reg-uiinputhistory.log)、[窄窗](../../../../build/I02-D02-T05/B4/reg-uiinputwinnarrow.log)和[指名取消](../../../../build/I02-D02-T05/B4/reg-uiinputwincancel.log)通过。已核对[交换回执](../../../../Editor/Session/EditorSession.cpp#L2370)、[开始子窗口前的范围处理](../../../../Editor/Panels/WorkspaceFeedback.cpp#L202)及[实际定位核号](../../../../Runtime/ScreenshotReadbacks.cpp#L154)，原误投和两次漏响应均关闭。

<a id="cr-003"></a>
### CR-003 [P2] Vulkan 截图 staging 未计入行填充，允许越过 96 MiB

- **位置与依据**　[声明](../../../../Runtime/ScreenshotReadbacks.cpp#L571)同时用紧密像素数核算 CPU 和 staging，[端点](../../../../Runtime/ScreenshotReadbacks.cpp#L422)保存该数供后续准入及[统计](../../../../Runtime/ScreenshotReadbacks.cpp#L117)。[Vulkan](../../../../RHI/Vulkan/CommandTextures.cpp#L116)实际按对齐行距乘高度建缓冲。基准版已有此差异，本次[明确沿用整块额度](design.md#L37)，见[原设计](../2026-12-10-complete-screenshots-and-async-readbacks/design.md#L53)和[可准入调度](../../../specs/editor-frame-graph/spec.md#L374)。
- **触发与影响**　两笔 4094 × 3073 的 FrameOutput 同时占用端点。[Vulkan 票据 3、4](../../../../build/I02-D02-T05/B1/budget-vk.log#L8)均已复制，行距 16384 B，紧密行 16376 B。统计 100646896 B，两个缓冲实际 100696064 B，比 100663296 B 多 32768 B。[OpenGL](../../../../build/I02-D02-T05/B1/budget-gl.log#L8)紧密行与实际相等。这里只计算 staging 缓冲字节，不含设备分配器开销，未观察到解码损坏。
- **修正与复验**　准入、淘汰和统计须覆盖完整端点行布局，CPU 原始像素继续按有效矩形计。复跑双端[相邻高度](../../../../build/I02-D02-T05/B1/budget.cpp)。宽 4094、高 3072 时 Vulkan 两块恰好合限。高 3073 时 Vulkan 第二笔须顺延，GL 仍可容纳。高 3074 时两端均应顺延。检查早项保号、其它合格请求可推进、退休后恢复、较宽端点复用和取消不提前释放额度。如需调整已确认的额度含义，交维护者决定。
- [x] A 已整改并自检
- **A2 判断与修正**　成立。原整块 staging 合同已覆盖行尾填充。沿用单图 64 MiB，staging 和 CPU 紧密像素各 96 MiB。[公共行距计算](../../../../RHI/Common/Utils.cpp#L39)供 [GL 分配](../../../../RHI/OpenGL/Staging.cpp#L109)、[VK 分配](../../../../RHI/Vulkan/CommandTextures.cpp#L114)及[端点准入](../../../../Runtime/ScreenshotReadbacks.cpp#L392)共用。无效或独占也超限的布局明确拒绝。在途、淘汰和统计均用创建行距乘完整高度，复用窄矩形不缩减。紧密像素只计当前有效区域，映射仍按实际返回的步长取行并核对边界。
- **A2 自检**　[VK](../../../../build/I02-D02-T05/A2/full-budget-vk.log) 和 [GL](../../../../build/I02-D02-T05/A2/full-budget-gl.log) 分别实测 16384 与 16376 B 行距。宽 4094、高 3072 的两块 VK 正好 100663296 B。高 3073 时 VK 第二笔顺延，GL 两块共 100646896 B。高 3074 时两端都顺延，随后 #2 原号恢复。各次报告值与映射行距乘完整高度相符。[VK 混合请求](../../../../build/I02-D02-T05/A2/full-budgetmix-vk.log)及 [GL 对照](../../../../build/I02-D02-T05/A2/full-budgetmix-gl.log)中 #1 取消后仍计费，#3 小图先行，#1 退休后 #2 恢复。#4 用原宽端点读出 301 × 83，CPU 只计 99932 B。
- [x] B 已复核通过
- **B2 复核**　原生 [VK](../../../../build/I02-D02-T05/B2/budget-vk.log) 与 [GL](../../../../build/I02-D02-T05/B2/budget-gl.log) 重跑宽 4094 的三个相邻高度。3072 时 VK 两块恰占 100663296 B。3073 时 VK 行距 16384 B、第二笔等待，GL 行距 16376 B、两块 100646896 B。3074 时两端均顺延，退休后 #2 原号恢复。统计均等于实际行距乘创建高度之和。[VK 混合](../../../../build/I02-D02-T05/B2/budgetmix-vk.log)和 [GL 混合](../../../../build/I02-D02-T05/B2/budgetmix-gl.log)中取消不提前释放，#3 先行，#4 复用宽端点时 CPU 只计 99932 B。
- **B2 相邻回归**　另用[独立布局检查](../../../../build/I02-D02-T05/B2/h/pitch.cpp)比较手算、公共函数与实际写映射。17 × 9 的 R8、SRGBA8、RGBA16_FLOAT 两层三级在 [GL](../../../../build/I02-D02-T05/B2/pitch2-gl.log) 和 [VK](../../../../build/I02-D02-T05/B2/pitch2-vk.log) 一致。另验 GL 单层 BC5、零宽、无效格式和最大宽度计算。GL 的 BC5 数组和本机 VK 的 RGB32_FLOAT 传输创建被拒，后者只验证行距计算。已补整块与紧密像素、映射失败清理和各层偏移说明。

<a id="cr-004"></a>
### CR-004 [P2] 同秒命名的两笔成品共用复制按钮 ID，第二行无法复制

- **位置与依据**　[文件名](../../../../Runtime/ScreenshotEncoding.cpp#L103)含秒级时间、进程号和请求号。[结果行](../../../../Editor/Panels/WorkspaceFeedback.cpp#L282)以请求号建作用域，[Copy path](../../../../Editor/Panels/WorkspaceFeedback.cpp#L315)又以字段名和[路径正文摘要](../../../../Editor/Panels/WorkspaceFeedback.cpp#L139)组成控件 ID。以下两项最终 ID 相同。释放时先绘制的按钮按[同一 ActiveId](../../../../ThirdParty/imgui/imgui_widgets.cpp#L731)处理并[清除激活](../../../../ThirdParty/imgui/imgui_widgets.cpp#L761)，后一项到达[完整请求核对](../../../../Editor/Panels/Workspace.cpp#L1338)时已无按钮信号。违反[每笔成功结果都可复制实际路径](specs/editor-screenshot-capture/spec.md#L82)。
- **触发与影响**　用实际命名与写出函数在隔离目录保存同一进程、同作品、同秒命名的 FrameOutput #7 和 #8。两个 PNG 均存在。详情依次展示 #8、#7，列表保持静止，滚动量固定 80。[两项复制 ID 同为 2116547272](../../../../build/I02-D02-T05/B2/uiinputsaved.log#L27)，上行复制正确，下行点击未写入隔离剪贴板，同行定位仍交出 7。仅将 #8 换成下一秒命名的文件，[两个按钮均可复制](../../../../build/I02-D02-T05/B2/uiinputsaved.log#L9)。[另一进程复跑](../../../../build/I02-D02-T05/B2/uiinputsaved-repeat.log)仍共用 ID，漏一次。用户可能继续粘贴此前路径。未观察到文件覆盖或路径写错。
- **修正与复验**　使同时可见的各笔成品能独立激活复制，继续核对原请求、动作及原文，正文变更时不得转交。请重跑[同秒与跨秒对照](../../../../build/I02-D02-T05/B2/h/uiinputsaved.cpp)，两个 ID 应可区分，每次取得所点记录的完整原文，`copy failures=0`。再验同秒 ViewOutput 和 SceneHDR、相同低 32 位编号、含中文及 `###` 的路径、按住时换序与淘汰。保留独立的定位和保存回执。
- **A3 判断与修正**　成立。两个同秒路径只有编号不同，先前把正文摘要再次叠加到含编号的作用域，导致按钮在核对完整请求前共用了激活状态。[截图结果行](../../../../Editor/Panels/WorkspaceFeedback.cpp#L407)按原编号及完整正文逐字节核对，稳定记录延续控件作用域，新行避开前后两次布局中已分配的作用域。[复制](../../../../Editor/Panels/WorkspaceFeedback.cpp#L131)仍读当前快照，另核请求、来源和动作。普通诊断的字段与摘要规则未改。
- [x] A 已整改并自检
- **A3 自检**　[旧程序](../../../../build/I02-D02-T05/A3/reproduce-uiinputsaved.log)同秒漏一次，退出 4。新候选 [FrameOutput](../../../../build/I02-D02-T05/A3/initial-uiinputsaved-local.log) 同秒 #8、#7 分别为 3686616878、1685387152，跨秒及[再跑](../../../../build/I02-D02-T05/A3/repeat-uiinputsaved-local.log)均 `copy failures=0`。另验 [ViewOutput](../../../../build/I02-D02-T05/A3/initial-uiinputview-local.log)、[SceneHDR](../../../../build/I02-D02-T05/A3/initial-uiinputhdr-local.log)、[7 与 4294967303](../../../../build/I02-D02-T05/A3/initial-uiinputlow-local.log)，含中文、空格、`###` 与百分号。每次只复制对应原文一次，定位仍命中 7。[同号正文替换](../../../../build/I02-D02-T05/A3/initial-uiinputraw-local.log)使原点击失效，新点击恢复。[失败详情](../../../../build/I02-D02-T05/A3/details-uiinputdetails-local.log)从最近转入未解决后仍能复制，变更后的拒因不会接收旧释放。
- [x] B 已复核通过
- **B3 复核通过**　重新链接的[同秒与跨秒原例](../../../../build/I02-D02-T05/B3/uiinputsaved.log#L27)中，同秒 #8、#7 分别为 3686616878 和 1685387152，四次复制均取得所选 PNG 路径，定位原号正确。另跑 [ViewOutput](../../../../build/I02-D02-T05/B3/uiinputview.log)、[SceneHDR](../../../../build/I02-D02-T05/B3/uiinputhdr.log)、[低 32 位相同](../../../../build/I02-D02-T05/B3/uiinputlow.log)及中文、空格、`###`、百分号。每次只复制所选原文一次。[正文替换](../../../../build/I02-D02-T05/B3/uiinputraw.log)不接收旧释放，[未解决详情及拒因](../../../../build/I02-D02-T05/B3/uiinputdetails.log)保持正确归属。已补控件作用域与原文寿命说明。CR-002 的滚动反例中两个控件 ID 仍有区分。

## B 的注释覆盖

| 文件或模块 | 职责与接口合同 | 流程、失败状态与剩余缺口 |
|---|---|---|
| [Workspace](../../../../Editor/Panels/Workspace.hpp)、[实现](../../../../Editor/Panels/Workspace.cpp)、[反馈](../../../../Editor/Panels/WorkspaceFeedback.cpp) | 补测量返回、菜单激活、显示与原文、按键和列表借用 | 核对禁用输入、File 遮挡、固定槽、淘汰与滚动范围。CR-001、002 修正后需同步分帧说明 |
| [会话](../../../../Editor/Session/EditorSession.cpp)、[截图类型](../../../../Editor/Session/ScreenshotTypes.hpp) | 补双目标、值交接、阶段、视图借用、UTF-16 截断和名称时点 | 核对布局后编辑、文档换代、指针与发布顺序，保留其它面板和既有文档合同 |
| [入口](../../../../Runtime/Main.cpp)、[读回声明](../../../../Runtime/ScreenshotReadbacks.hpp)和[实现](../../../../Runtime/ScreenshotReadbacks.cpp) | 补定位时机、候选借用、在途退休、文件提交资格与端点复用 | 核对无槽、重建、前缀、轮询、解除映射与退出。CR-003 修正后再核对字节口径 |
| [编码声明](../../../../Runtime/ScreenshotEncoding.hpp)和[实现](../../../../Runtime/ScreenshotEncoding.cpp) | 补原图矩形、预曝光、名称片段、目录创建及发布失败 | 核对两编码器、色度、无覆盖提交和终态。保留原库接入与宏 |
| [平台声明](../../../../Platform/FolderPicker.hpp)、[实现](../../../../Platform/FolderPicker.cpp)、[构建](../../../../Platform/CMakeLists.txt) | 补调用线程、路径借用、叶项检查和 Shell 结果 | 核对 COM 配对、标识释放、私有系统依赖及最终链接 |

通读交接的完整第一方文件，核对随包指南、相关文档及六件 change 输入。B1 对上述 13 件仅补说明。[纯注释差异](../../../../build/I02-D02-T05/B1/annotations.patch)经 [L0 检查](../../../../build/I02-D02-T05/B1/audit.py)和人工回读，非注释内容、指令、续行、构建依赖和随包输入不变。按 A1 算法，补注释后 14 件摘要为 `a336f5e30ae6ef883faac8c926ede427ddc847f614157b5ec3286d8b4c515c24`。从仓库根运行 `python -X utf8 -B build/I02-D02-T05/B1/audit.py --ledger` 可核对本次交回状态。

### B2 · 整改影响范围

| 完整文件 | 注释与直接消费者复核 |
|---|---|
| Workspace.hpp、Workspace.cpp、WorkspaceFeedback.cpp | 对照宿主事件、会话布局和交换回执，补候选与已呈现布局、鼠标范围与导航焦点、事件和请求身份、行序留存边界。CR-002、004 后续需再核对行序和复制按钮说明 |
| ScreenshotReadbacks.hpp、ScreenshotReadbacks.cpp | 补有效范围前提、端点准入失败、在途与可淘汰字节、紧密像素和映射清理。复核声明、提交、查询、编码交接及统计 |
| RHI/Utils.hpp、Common/Utils.cpp、OpenGL/Staging.cpp、Vulkan/CommandTextures.cpp | 补按级规划、块行、整纹素行长和末行偏移。核对格式与设备能力、验证包装层、分配和映射。保留上游通知与原有接入说明 |

其余沿用 B1 覆盖。新增 RHI 文件与适配说明已通读，对照计划、架构、两份规格增量及直接消费者。[B2 注释补丁](../../../../build/I02-D02-T05/B2/annotations.patch)经人工回读及 [L0 核对](../../../../build/I02-D02-T05/B2/audit.py)。9 件仅改注释，宏、续行、指令、非注释内容、构建和随包输入不变。交回时从仓库根运行 `python -X utf8 -B build/I02-D02-T05/B2/audit.py --ledger` 可核对当前版本和原件。

### B3 · 整改影响范围

通读 [Workspace.hpp](../../../../Editor/Panels/Workspace.hpp#L479) 和 [WorkspaceFeedback.cpp](../../../../Editor/Panels/WorkspaceFeedback.cpp#L407)，复核输入分帧、菜单和详情、会话交换回执、Runtime 近期记录与定位消费者。补充行首与屏幕坐标、原文自持、控件作用域、两阶段登记及滚动范围的实际来源。其它文件沿用 B1、B2 覆盖。[纯注释差异](../../../../build/I02-D02-T05/B3/annotations.patch)经人工回读和 [L0 检查](../../../../build/I02-D02-T05/B3/audit.py)，非注释内容、宏、指令、续行、构建及随包输入不变。交回时可在仓库根运行 `python -X utf8 -B build/I02-D02-T05/B3/audit.py --ledger`。

### B4 · 交换与滚动

在前轮完整文件审查基础上逐件核对 A4 差异与直接消费者。[Workspace.hpp](../../../../Editor/Panels/Workspace.hpp#L516) 补列表身份、偏移与高度的有效期、父窗口及 ID 栈前提。[Workspace.cpp](../../../../Editor/Panels/Workspace.cpp#L1230) 补零积压回执和主动滚动记录的重置边界。[WorkspaceFeedback.cpp](../../../../Editor/Panels/WorkspaceFeedback.cpp#L177) 区分开始布局前恢复滚动、绘制后补齐下沿和用户主动滚动。复核菜单与详情两处调用及保留的输入、终态、定位和读回说明。其余沿用 B1 至 B3 的覆盖，未发现新的注释缺口。

## B 的验收

<a id="b4-signoff"></a>
### B4 · 2027-01-02 双项签收

- **最终版本**　Agent-B 签收 I02-D02-T05 · `complete-screenshot-export-workflow`，基准 `v2.0@ea76f2b1fbd51ba6544f08886ee3ffdb5713f698`。实测 A4 的 18 件摘要为 `c341601b7986e0360803bee260bf83b5535cf1d17fb42b74f241eb24882a54c3`。加上 [B4 纯注释补丁](../../../../build/I02-D02-T05/B4/annotations.patch)后，[签收的 18 件输入](../../../../build/I02-D02-T05/B4/signed-inputs.json) SHA-256 为 `7b59508792e1570ebfae7884b60186b761f5f1b498fd5f999acde7a73f9a8e12`。
- **代码正确性已签收。** 范围包括三个出口的说明、目标复核与取源，窗口菜单避让，读回额度与退休，文件命名发布，按号取消、定位、路径复制及其错误与恢复。CR-001、003 于 B2 通过，CR-004 于 B3 通过，CR-002 于 B4 通过。本轮回归未见新问题，无撤回或未关闭项。实际配置见[交接表](#handoff)，实跑、复用及限制见 [B4](#b4)。
- **注释可读性已签收。** 核对完整第一方文件及直接消费者，B4 三件代码只补注释。人工回读及 [L0 审计](../../../../build/I02-D02-T05/B4/audit.py)确认非注释内容、预处理指令、续行、构建和随包输入不变。补注释后未重建程序，行为证据来自 A4。
- **交回 A。** 交接时从仓库根运行 `python -X utf8 -B build/I02-D02-T05/B4/audit.py --ledger` 可核对签收状态及[本轮证据](../../../../build/I02-D02-T05/B4/evidence.json)。本次只勾 CR-002 的 B 复核项及 [7.1](tasks.md#L88)。最终验证、同步、归档和迭代交接仍由 A 处理。产品或构建输入变化时按受影响范围交回 B。

### B3 · 退回整改

- **版本与问题**　实测 [A3](#a3)，基准与摘要见表。B3 补注释后 18 件摘要为 `ec1c42360af416756d930dd1e5b185f28405a5e351b77e4f16fca77d5a29a0aa`，供 A 接续核对。CR-001、003 保持通过，CR-004 本轮通过，CR-002 沿原编号退回。无新增编号或撤回。
- **代码正确性**　未通过，未签收。请 A 修正 CR-002 中未交换布局收缩滚动范围导致的漏响应，并交回新候选和回归证据。
- **注释可读性**　本轮说明已核对并补齐。滚动与交换处理仍需随整改复核，未签收。[7.1](tasks.md#L88) 保持未勾选。

### B2 · 退回整改

- **版本与问题**　实测 A2，基准与产品摘要见表。B2 补注释后 18 件摘要为 `d9ee4c958a211e60d9a47b8f022cfa06b7468de322a4ec90d118b3e4009f89f1`，供 A 接续核对。CR-001、003 复核通过，CR-002 未关闭，新增 CR-004，未撤回任何项。
- **代码正确性**　未通过，未签收。请 A 沿 CR-002、004 处理连续换序和同秒复制，保留原例并补新候选、交互回归与自检证据。
- **注释可读性**　当前范围已补核。行序与控件身份仍将受整改影响，未签收。保留 [7.1](tasks.md#L88) 未勾选。

### B1 · 首审记录

- 版本与正式问题处置　B1 首审结束，CR-001–003 均待 A 处理。未签收。
- 代码正确性与证据　未通过。请 A 保留 B1 注释与回执，按原编号登记整改、自检及新候选，补测受影响的交互、两端容量与出图。
- 注释可读性与未覆盖项　首审范围已核对并补齐，整改影响的输入和容量说明待 B 复核。未作最终签收。

A 将最终验证记入 change tasks，按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)留存签收记录后复位。
