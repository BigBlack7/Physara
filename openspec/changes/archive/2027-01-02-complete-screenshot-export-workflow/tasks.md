# Tasks

[I02-D02-T05](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t05) · [提案](proposal.md) · [设计](design.md) · [交接顺序](../../../../Docs/Iteration/Workflow.md#handoff)。本 change 完整承接 T05。[T04](../2027-01-02-persist-main-view-shadow-settings/tasks.md#archive-result) 已归档。已授权 A 实施与自检，各责任会话验收后只勾各自项目。

沿用[三出口与异步读回](../2026-12-10-complete-screenshots-and-async-readbacks/tasks.md#a-final-verify)、[双后端回放](../2026-12-14-verify-opengl-vulkan-rendering-parity/tasks.md#L306)、[详情与指名取消](../2026-12-22-unify-editor-actions-and-feedback/tasks.md#final-verify)的输入及判据。旧回执不能证明本次预计尺寸、菜单消失、文件命名或定位。按[验证规则](../../../../.agents/skills/physara-verification/SKILL.md)核对复用条件，记录命令、程序与输入身份、环境、票据、结果和限制。临时检查、可写项目、隔离用户目录和证据只放在 `build/I02-D02-T05/`，不接入正式构建，不改参考原件或用户作品。

## 1. A · 对照三个选择和实际目标

- [x] 1.1 按[选择设计](design.md#choice)将当前用户输出目录、主路两套布局与窗口度量按需交给菜单。对照固定比例相机、非整数面板尺寸、渲染缩放及窗口 DPI，分别由有效渲染矩形、显示画布和物理客户区核对预计宽高。首次缺测、视口隐藏、全裁剪和目录不可用均有解释。仅打开、浏览及关闭菜单不创建文件、工作目录或截图请求。
- [x] 1.2 让选择带回展示时的目标，受理时对照本轮最终布局和身份。实际按下后改变停靠、切换文档或改变窗口度量，旧释放不得截取新目标，原因可查，下一次有效选择能成功。常规与窄布局核对英文来源、格式、留边、处理边界、位置和忙态，异步反馈不得挪动操作或让点击透传。同步[截图指南](../../../../Runtime/Runtime.md#capture)的三种含义。

## 2. A · 让窗口图等到菜单收起

- [x] 2.1 随本轮封存 UI 交出 File 下拉、截图子菜单及相关提示的绘制事实。按[窗口取源](design.md#capture-frame)在普通候选及同次取得的重建中复查。用真实菜单点击、再次展开和延迟取得窗口目标核对，受理当轮及仍有触发菜单的候选没有该笔复制，原编号保持可查可取消。等待时另一笔合格的主路截图可先交付，空闲时无截图图工作。
- [x] 2.2 对照[图增量](specs/editor-frame-graph/spec.md)检查正常窗口合成、普通占位、安全 UI 暂等与硬拒绝。用隐藏视口、测试图、实际阴影诊断及诊断未获准而仍受光的相邻输入核对两项主路资格。主路失败不连带取消合格窗口图，硬拒绝释放对应排队项，先前已发复制按原接受票据结算。复查截图专属超限与共享压力可区分，帧、拾取和统计继续遵守原资格。
- [x] 2.3 分别在等菜单、GPU 在途和文件提交前后指名取消或令目标过期。核对三槽占满、第四笔拒绝、窗口尺寸或度量代变化、主路换文档、同布局改曝光及在途退出。真实端点按原提交退休，取消和过期不误发文件，已取得提交资格时按实际结果结束。把窗口取源条件及等待、拒绝边界同步到[回读说明](../../../../Docs/Architecture/Lifetime.md#readbacks)。

## 3. A · 从原请求追到成品

- [x] 3.1 按[命名与提交](design.md#file)把作品标签固定到选中生产者。覆盖未命名、中文、空格、内部点号、字面 `##`、长叶名和连续同源截图。用排队中换文档的窗口与取源后另存或换文档的在途作业区分命名时点及主路过期规则。分别在开发和搬移安装环境核对类型、后缀和实际用户目录。隔离制造同名冲突，确认不覆盖已有文件、不误报成功。
- [x] 3.2 验证[文件及状态合同](specs/editor-screenshot-capture/spec.md)。让编码延迟和写入失败，核对输入仍推进、临时输出清理、失败无成功路径、提交时取消被拒及修正后的恢复。复查活动槽、最近三条、各来源未解决失败、入队拒绝和旧文档提示，关闭详情不取消作业，其它来源成功不清除原故障。
- [x] 3.3 按[定位设计](design.md#locate)接通详情、Runtime 和平台层，在正式目标核对系统依赖与编译。关菜单后从 `Details > Capture` 实际选中原文件，核对路径复制原文。按住操作期间让记录换序、淘汰或复用同槽，核对完整编号、目标及滚动位置。另查文件移走、系统或剪贴板不可用，保留保存结论并独立说明原因。核对没有自动打开文件、重复截图、文档修改或历史变化。
- [x] 3.4 更新[使用说明](../../../../Runtime/Runtime.md#capture)和[安装检查](../../../../Docs/Build.md#scene-files)，覆盖菜单等待、名称变化、目录、定位和失败恢复。从无关目录启动搬移后的安装版，实走一次截图和定位，核对随包指南、程序位置、项目根和截图目录相互独立。

<a id="output-checks"></a>
## 4. A · 双端出图、工作包联验与交审

- [x] 4.1 用[正式 Release](../../../../Docs/Build.md#developer-build) 在 OpenGL 与 Vulkan 实窗分别从菜单取得三种实际文件。固定场景、主相机、渲染比例和显示配置，预置非对称色块、中间灰、超白、留边、编辑叠加及菜单后方的可辨标记。把选择前的说明、点击和收起前后的窗口、复制及接受票据、完成结果和解码文件对应起来。窗口 PNG 必须保留原遮挡区的真实内容、其它可见 UI 和叠加，排除触发菜单。视口 PNG 保留留边并排除 UI 与叠加。两者复查首行方向、sRGB 标记和实际存储色码。
- [x] 4.2 同一输入以两档实际预曝光对照 EXR，包含可辨的透明合成及下游雾或镜头变化。按生产帧的有效矩形、FLOAT RGB、色度与曝光元数据核对，在预先说明的源量化容差内还原场景线性值。延迟其中一笔到曝光改变后读取，核对此前的图、错误行距、雾后或显示颜色都无法通过。实际原生观测与受控延迟分别记录。
- [x] 4.3 单列 [I02-D02 整体验收](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02)证据。在可写副本从 Assets 打开参考场景，编辑灯、材质和阴影，另存中文名，继续编辑后撤销回保存点。退出、换后端重开，比较引用、编辑值、匹配受光画面和三类导出。另走保存失败后修正、刷新冲突并取消、确认重建并撤销。复用 [T02 保存点](../2027-01-01-track-scene-savepoints-by-content/tasks.md#final-verify)、[T03 刷新](../2027-01-01-classify-model-refresh-and-preserve-overrides/tasks.md#final-verify)及 [T04 重开](../2027-01-02-persist-main-view-shadow-settings/tasks.md#final-verify)的判据，发现跨项问题记录归属，超出 T05 的修改交维护者决定。
- [x] 4.4 按[审查规则](../../../../.agents/skills/physara-review/SKILL.md)核对增量场景、直接消费者、链接、差异及 OpenSpec 严格校验。更新迭代入口和 T 状态。在[唯一问题单](review-signed.md#handoff)登记基准、候选、相关暂存及未暂存差异、未跟踪输入、检查入口、实跑与复用、缺口及 [B 档位、映射和理由](../../../../Docs/Iteration/AgentModels.md#review-tier)。证据充分才交维护者调度 B。

<a id="a1"></a>
## A1 · 2027-01-02 实施与自检

[本轮交接](review-signed.md#handoff) · [候选清单](../../../../build/I02-D02-T05/A1/candidate.json)。基准 `v2.0@ea76f2b1fbd51ba6544f08886ee3ffdb5713f698`。A 建议 B 首审 X 档，实际配置待确认。以下相对证据路径均以本机 `build/I02-D02-T05/` 为根。只在本工作包使用隔离设置、项目和测试程序。本节记录交审前验证，D02 正式结论留待双签后的收尾。

### 选择、等待与发布

| 任务 | 处理与证据 |
|---|---|
| 1.1、1.2 | [菜单](../../../../Editor/Panels/Workspace.cpp#L1347)按需测量，按下保留选择，受理时[复核目标](../../../../Runtime/ScreenshotReadbacks.cpp#L239)。[菜单实图](../../../../build/I02-D02-T05/FinalGL/menu.png)和[窄窗](../../../../build/I02-D02-T05/FinalMenu/narrow.png)核对范围。按住视口输出后缩窗，[旧目标拒绝](../../../../build/I02-D02-T05/FinalMenu/explain.png)，新选择出图 364 × 309。[隐藏视口](../../../../build/I02-D02-T05/FinalMenu/hidden.png)后窗口仍出图 760 × 473。[按下时重开同名文档](../../../../build/I02-D02-T05/A1/press-uiinput2.log)无新占槽。[队列检查](../../../../build/I02-D02-T05/A1/cpu3-queue5.log)用 150% 的合成度量、非整数面板核对独立取整。实际 ImGui [全裁剪及恢复](../../../../build/I02-D02-T05/A1/clip-uiinput3.log)保留窗口资格 |
| 2.1、2.2 | [当批弹层](../../../../Editor/Panels/Workspace.cpp#L1533)与[选源](../../../../Runtime/ScreenshotReadbacks.cpp#L530)逐候选核对。两端实际点击结果见下。另用 [R2](../../../../build/I02-D02-T05/A1/nativecheck.log)和 [Ext](../../../../build/I02-D02-T05/A1/edgecheck.log) 隔离回放。窗口 #1 等菜单时 #2、#3 主路先复制，窗口在菜单消失后才复制。空场景、实际级联诊断只允许窗口，保留诊断请求而关闭普通阴影后主路恢复。共享暂忙对照保留先前请求，专属拒绝撤去截图并继续正常帧。无槽后遇硬拒绝的 [VK 重建](../../../../build/I02-D02-T05/Extvulkanhard/trace.log)中两次跳过 #2 的窗口复制，安全 UI 没有交付该笔。先前已发的 #1 仍按原票据保存，恢复后 #3 成功 |
| 2.3、3.2 | [三槽和在途](../../../../build/I02-D02-T05/R2openglqueue/trace.log)依次覆盖占满拒绝、取消待取源、取消已提交、窗口度量换代、主路失去布局和后继恢复。已丢弃项退休后不映射。[写入裁决](../../../../build/I02-D02-T05/R2vulkanwrites/trace.log)中 #1 提交前取消，#2 已取得文件资格，晚到取消遭拒并按真实结果保存。[阻断目录](../../../../build/I02-D02-T05/R2openglerror/trace.log)无成品。两端各在 [GPU 在途](../../../../build/I02-D02-T05/R2vulkanexit/trace.log)时正常退出。复核[工作区状态](../../../../Editor/Panels/WorkspaceFeedback.cpp#L234)、[计时](../../../../Runtime/ScreenTiming.cpp)及[拾取回交](../../../../Runtime/Frame.cpp#L3192)，列表关闭不撤销工作，成功不清除其它来源失败 |
| 3.1、3.3、3.4 | [取源帧名](../../../../Editor/Session/EditorSession.cpp#L1270)随复制固定。窗口[排队期间换文档](../../../../build/I02-D02-T05/Extopenglcross/trace.log)按实际 UI 标为 Untitled，取源后改变标签仍按原值发布。[文件实测](../../../../build/I02-D02-T05/A1/cpu3-files5.log)验证中文、长名、叶名、格式错误、提交资格及重名失败保留 81 字节旧文件。[按住定位和复制](../../../../build/I02-D02-T05/A1/input1-uiinput.log)期间换序、淘汰及复用低位相同的 7 与 4294967303，旧点击未转投。隔离剪贴板回调核对原文、不可用和读回不符。搬移安装版用[成功记录](../../../../build/I02-D02-T05/FinalVK/results.png)实际选中[原文件](../../../../build/I02-D02-T05/FinalVK/location.log)。暂时移走自己生成的图片，[定位失败与 Saved 并存](../../../../build/I02-D02-T05/FinalVK/missing.png)，再恢复文件。安装 Readme 与[原文](../../../../Runtime/Runtime.md#capture)字节相同 |

<a id="a1-images"></a>
### 三种成品 · 4.1、4.2

Windows x64，MSVC 19.44，单机 NVIDIA GeForce RTX 4080 Laptop GPU。按[静态安装构建](../../../../Docs/Build.md#runtime-install)独立生成 [Release](../../../../build/I02-D02-T05/A1/product-3.log)，安装至新前缀后整树搬移到 [Package](../../../../build/I02-D02-T05/Package)。从无关目录分别启动 [OpenGL 开发版](../../../../build/I02-D02-T05/FinalGL/actions.json)与 [Vulkan 安装版](../../../../build/I02-D02-T05/FinalVK/actions.json)。均使用 1280 × 720、96 DPI、Forward、正交 8 × 6 m、0.75 缩放、无 AA、解析高度雾。选择左上发光板，保留手柄。从菜单逐次导出，Details 核对实际提交号。

| 成品 | 文件像素 | OpenGL | Vulkan |
|---|---|---|---|
| SceneHDR | 451 × 338 | [126](../../../../build/I02-D02-T05/FinalGL/older.png) | [130](../../../../build/I02-D02-T05/FinalVK/older.png) |
| ViewOutput | 602 × 556 | [158](../../../../build/I02-D02-T05/FinalGL/results.png) | [164](../../../../build/I02-D02-T05/FinalVK/results.png) |
| FrameOutput | 1280 × 720 | [190](../../../../build/I02-D02-T05/FinalGL/settings/Physara/Screenshots/FrameOutput-ForwardReference-20270102T150836-29168-3.png) | [199](../../../../build/I02-D02-T05/FinalVK/settings/Physara/Screenshots/FrameOutput-ForwardReference-20270102T150913-33372-3.png) |

- [解码与窗口对照](../../../../build/I02-D02-T05/A1/verify3.log)同时查请求、屏幕计时票据、文件标记和实际内容。两端整张窗口图逐通道一致。与各自稍后空闲帧对照时，Hierarchy 页签焦点和底栏进度会变化，菜单栏和页签以下到底栏以上全部像素一致。原遮挡区可见层级、选中轮廓和手柄。纯视口保留留边，无工作区。手柄中心 (378,289) 在窗口为白色，视口对应位置为 (50,20,5)。
- [非对称发光标样](../../../../build/I02-D02-T05/samples.py)给出四角色和 50% BLEND 的独立期望。EXR 核对 FLOAT RGB、scene-linear、Rec.709/D65、生产曝光与左上起行。按 HALF 源量化使用逐通道容差 `0.004 × 期望值 + 0.01`。中心预期 (260,64,260)，实测约 (259.95,63.975,259.95)。[VK 受控延迟](../../../../build/I02-D02-T05/R2vulkanpixels/trace.log)中票据 14 先复制，步骤 5 增加 1 EV，步骤 12 才按原曝光读取。两档预曝光约 0.00325521 和 0.00651042。实际行距 3648 字节，逻辑 3608。关闭雾后 EXR 的标样值不变，显示 PNG 中心从 (137,74,139) 变为 (239,165,222)。

<a id="a1-joint"></a>
### I02-D02 联验 · 4.3

从 [Assets](../../../../build/I02-D02-T05/Prepare/scenes.png) 打开可写副本中的参考场景，把 [day](../../../../build/I02-D02-T05/Prepare/lux48.png) 改为 48 lux，[Smooth dielectric](../../../../build/I02-D02-T05/Prepare/edited.png) 粗糙度改为 0.85，启用四级 PCF 512、32 MiB 和 High。[非法名称](../../../../build/I02-D02-T05/Prepare/invalid.png)遭拒后在原对话框[修正](../../../../build/I02-D02-T05/Prepare/name.png)，另存为 `展厅.v2 ## 05`。再关阴影[出现星号](../../../../build/I02-D02-T05/Prepare/dirty.png)，[撤销](../../../../build/I02-D02-T05/Prepare/undo.png)后回到保存点，退出正常。换安装版 Vulkan [重开](../../../../build/I02-D02-T05/Reopen/choose.png)，环境[准备期间](../../../../build/I02-D02-T05/Reopen/joint.png)不认旧色，[票据 608](../../../../build/I02-D02-T05/Reopen/settled.png)确认 11 层与 High。[文件解析](../../../../build/I02-D02-T05/Prepare/saved-copy.json)与两端操作记录对应。模型引用、灯、材质覆盖、阴影和环境与保存结果一致，原参考输入未改。

[保存端](../../../../build/I02-D02-T05/Prepare/receipts.png)和[重开端](../../../../build/I02-D02-T05/Reopen/receipts.png)都导出含原作品名的三份文件。EXR 602 × 451，四处线性样点两端相同。视口 602 × 556，跨端只有 2 个通道相差 1 级，预设容差 2。关闭编辑叠加后各自窗口 1280 × 720 的有效视口和干净 PNG 对应区域一致。英文界面沿用缺字转义，中文文件名按文件系统原文核对。

在另一份无环境副本交换模型节点并改为同名。[刷新冲突](../../../../build/I02-D02-T05/RefreshUI/conflict.png)后放弃候选，[保留当前版](../../../../build/I02-D02-T05/RefreshUI/cancelled.png)，旧版保存被拒。重新刷新、准备并[核对影响](../../../../build/I02-D02-T05/RefreshUI/impact.png)，明确确认后[重建](../../../../build/I02-D02-T05/RefreshUI/replaced.png)，可见候选从 12 变为 22。[撤销](../../../../build/I02-D02-T05/RefreshUI/undo.png)后 314 × 236 的图像与刷新前完全一致。恢复源文件后[保存成功](../../../../build/I02-D02-T05/RefreshUI/status.png)。

### 复验入口与限制

- 4.4 已对照 4 条增量需求，保留 10 个原场景，新增 9 个。两类 `git diff --check` 通过。OpenSpec [严格校验](../../../../build/I02-D02-T05/A1/strict.log)通过单项 1/1、主规格 57/57、全量 58/58，无警告或错误。交接清单生成后可从仓库根运行 `python -X utf8 -B build/I02-D02-T05/links.py` 复核本轮文档链接、增量场景与 A1 勾选范围。
- 仓库根运行 `python -X utf8 -B build/I02-D02-T05/verify.py` 核对正式实窗、成品及联验。用同目录的 [nativecheck.py](../../../../build/I02-D02-T05/nativecheck.py) 与 [edgecheck.py](../../../../build/I02-D02-T05/edgecheck.py) 分别核对 R2、Ext。早期探针目录在本机缺失，复用了历史判据和 T04 的操作辅助，所有当前结论另查本候选或明确标出的隔离程序。
- 两端均用本机 RTX 4080 Laptop GPU，适配器 LUID 84046，见 [GL](../../../../build/I02-D02-T05/A1/opengl.json) 和 [VK](../../../../build/I02-D02-T05/A1/vulkan.json) 固定采样。受控程序由 [探针生成](../../../../build/I02-D02-T05/check/probes.py)及[边界生成](../../../../build/I02-D02-T05/check/edge.py)在隔离副本添加时序、声明及票据观测。R2 使用延后轮询、工作线程门控和合成菜单或窗口变化。Ext 注入无槽与图池拒绝。系统限制超大窗口的实际尺寸，原生试验未直接越过 64 MiB，Ext 只在首轮把单图上限收紧到 1 MiB，复验拒绝与恢复。正式配置未改。
- 初次窗口对照把后续焦点变化也算进差异，复查定位到 Hierarchy 页签。保留完整两端窗口对照，跨时点另比较稳定区域。旧检查脚本及失败尝试不作为结论。未实跑其它物理 DPI、显卡、Debug 或所有路径组合，未注入设备丢失、系统 Shell 故障或编码器内存耗尽，不作性能推断。

## 5. B · 独立首审与注释

- [x] 5.1 独立核对实际候选、三种源、菜单与合成时序、请求和文件资格、定位对象及 4.3 联验。按风险复核真实操作、解码结果和异常路径。在同一问题单登记稳定 CR 或无发现依据、实际调度和限制。
- [x] 5.2 按[注释规范](../../../../.agents/skills/physara-cpp/SKILL.md#annotation)通读涉及的完整第一方文件，补齐状态归属、输入寿命、异步交接、拒绝和恢复说明。登记覆盖与缺口，核对纯注释差异及构建影响，交回 A。

## 6. A · 整改与自检

- [x] 6.1 保留 B 注释与历史证据，按原 CR 逐项独立判断、修正并自检。核对原触发与相邻回归，刷新候选、受影响联验、限制和复核建议。无发现或无需修正时说明依据，误报交 B 核实。

## 7. B · 复核与签收

- [x] 7.1 核对最终差异、原 CR、回归与注释。未通过按原编号退回，误报仅由 B 有据撤回。正式问题全部关闭后分别签收代码正确性和注释可读性，明确候选输入、实际配置、证据与限制。

## 8. A · 最终验证、归档与迭代交接

- [x] 8.1 核对最终双签和实际候选。缺签或产品、构建输入变化时保留现场交 B。保存签收原件及只重定位链接的阅读副本。在签收版本上完成 T05 最终验证及 4.3 联验核对，执行 OpenSpec verify。在本文件留存实际调度、签收版本、CR 结论、注释覆盖、各项证据与限制，缺少必要证明保持待验收。
- [x] 8.2 按验证范围同步两份增量，回读核对旧场景与新增保证，已同步内容不再合并。单项、主规格、全量严格校验通过后归档本 change。
- [x] 8.3 按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)移后核对工件、签收追溯、链接、活动列表及严格校验，追加归档结果，更新 T05 承接和[试用 15](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)依据。核对 T01–T05 和整体验收全部通过才完成 D02，给 [I03-D01](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d01)开发档位建议及理由。I02 两个 D 均完成才移动原计划至 History，更新[原索引](../../../../Docs/Iteration.md#i02)、当前入口和引用，复查旧签收链接。全部成功才按[模板](../../../../Docs/CodeReview.md.tpl)复位，失败保留现场。Git 与下一次调度留给维护者。

<a id="final-verify"></a>
## A · 2027-01-02 最终验证

**签收版本。** [B4 双签](review-signed.md#b4-signoff)与[现场复核](../../../../build/I02-D02-T05/final-verify/guard.log)一致。基准 `v2.0@ea76f2b1fbd51ba6544f08886ee3ffdb5713f698`，接手时暂存 0、未暂存 24、未跟踪 6 件，后者全部为本 change。A4 的 875 件产物、303 件证据及 B4 的 172 件证据均通过摘要核对。相对 [A4](review-signed.md#a4)，B4 仅在三份 Workspace 文件补充说明，核过指令、续行及行号依赖。含注释、构建和随包内容的 [18 件签收输入](../../../../build/I02-D02-T05/final-verify/signed-inputs.json)摘要为 `7b59508792e1570ebfae7884b60186b761f5f1b498fd5f999acde7a73f9a8e12`。收尾未改产品输入。

- [问题单原件](../../../../build/I02-D02-T05/final-verify/CodeReview.signed.md) 72,954 字节，SHA-256 `b3db49036d75225fadc65d4a049fd0fd7b735553bac1f2f7600318620af9b5a7`。[阅读副本](review-signed.md#handoff)从原件[只重定位链接](../../../../build/I02-D02-T05/final-verify/relocate.py)，保留原勾选及历轮结论。[签收时的任务](../../../../build/I02-D02-T05/final-verify/tasks-signed.md)已含 B 的 7.1。
- A1–A4 开发与整改，B1 首审、B2–B4 复核。A 建议 X 档（GPT-6.3 Astra，`max`）。[实际调度](review-signed.md#handoff)未登记具体档位、模型及推理级别。B 核过完整第一方文件与直接消费者，最后补齐交换、输入中断、列表身份与滚动寿命的说明，正确性与可读性均已签收。
- B2 关闭 [CR-001](review-signed.md#cr-001) 旧菜单选择和 [CR-003](review-signed.md#cr-003) 行填充漏计，B3 关闭 [CR-004](review-signed.md#cr-004) 同秒复制按钮冲突，B4 关闭 [CR-002](review-signed.md#cr-002) 连续换序与未交换布局中的误投及漏响应。无撤回、无待复核项。

### 签收版实跑

1. Windows x64、VS 2022 / MSVC 19.44、Release /MT。按[构建与安装](../../../../Docs/Build.md#runtime-install)在 `build/I02-D02-T05/pf` [独立配置](../../../../build/I02-D02-T05/final-verify/configure.log)并[重建 Physara](../../../../build/I02-D02-T05/final-verify/build.log)，[安装](../../../../build/I02-D02-T05/final-verify/install.log)后搬至 `final-verify/Package`。[开发与安装 EXE](../../../../build/I02-D02-T05/final-verify/delivery.log)同为 `60bb262a1ff1a2930a33fc7f6a5435c1cad2873fc39c43cbc58fdf1b21e9cbd0`，另 439 件与 A4 逐字节一致，包括指南、资源与 Shader。
2. 从独立工作目录指定 A4 标样副本，1280 × 720，隐藏窗口，按[采样入口](../../../../Docs/Build.md#runtime-benchmark)各预热和采样 6 帧，同步 1。[开发版 OpenGL](../../../../build/I02-D02-T05/final-verify/opengl.json) 和[安装版 Vulkan](../../../../build/I02-D02-T05/final-verify/vulkan.json)均为 RTX 4080 Laptop、LUID 84046，票据 19–24 全部就绪，正常退出。初次汇总错用 glTF 单文件散列，依[采样字段](../../../../Runtime/Benchmark.cpp#L110)改按[模型版本](../../../../Engine/Asset/GltfResources.cpp#L378)复算源文件、场景号与外部几何依赖，和场景文件各自匹配。
3. 用[既有用例](../../../../build/I02-D02-T05/final-verify/probes.json)改指本次构建，[重新编译链接](../../../../build/I02-D02-T05/final-verify/h/compile.ps1)并运行。[35 个程序、37 组、32,642 项检查通过](../../../../build/I02-D02-T05/final-verify/checked.log)。[度量与文档换代](../../../../build/I02-D02-T05/final-verify/checked-queue5-local.log)、[延迟点击](../../../../build/I02-D02-T05/final-verify/checked-uiinputwinmenu-local.log)、[滚动与换序](../../../../build/I02-D02-T05/final-verify/checked-uiinputwheelvk-local.log)、[键盘](../../../../build/I02-D02-T05/final-verify/checked-uiinputnav-local.log)、[同秒复制](../../../../build/I02-D02-T05/final-verify/checked-uiinputsaved-local.log)及[冲突不覆盖](../../../../build/I02-D02-T05/final-verify/checked-files5-local.log)均符合原编号和发布边界。宽 4094 时，[VK](../../../../build/I02-D02-T05/final-verify/checked-budget-vk.log) 高 3072 的两块正好 96 MiB，3073 仅 VK 顺延，3074 [GL](../../../../build/I02-D02-T05/final-verify/checked-budget-gl.log) 也顺延。[混合尺寸](../../../../build/I02-D02-T05/final-verify/checked-budgetmix-vk.log)验证取消不早退额度、后项可推进、原号恢复及复用按整块计费。

### 实窗证据与限制

[重新核对 A4 实窗](../../../../build/I02-D02-T05/final-verify/windows.log)使用 A4 已封存的开发与安装 EXE `158a60432c251dbcd49fdb5f331fbab56a58dbcc619025745f482f7a868b2bcf` 所产文件。与签收版只差 B4 说明。对照[菜单](../../../../build/I02-D02-T05/A4/FinalGL/menu.png)和成品，GL 票据 120、152、184 与 VK 145、187、233 分别对应 451 × 338 的 EXR、602 × 556 的干净画布和 1280 × 720 的客户区。窗口保留菜单下方层级、选中轮廓与手柄，视口保留留边，无 UI。六份文件与 A3 相同。[滚动后定位](../../../../build/I02-D02-T05/A4/Locate/selection.log)选中 #2 的 ViewOutput，移走 #3 后[定位失败仍保留 Saved](../../../../build/I02-D02-T05/A4/Missing/locateFailed.png)。

[重新解码](../../../../build/I02-D02-T05/final-verify/pixels.log)并回读 A2 [原生](../../../../build/I02-D02-T05/final-verify/native.log)和[异常](../../../../build/I02-D02-T05/final-verify/edge.log)共 24 组隔离回执。A2 后行为修改限工作区手势与结果呈现，取源、编码、场景与读回逻辑未变。曝光、雾、透明、行距、无槽、拒绝与恢复仍符合 [4.1、4.2 判据](#a1-images)。分配失败沿用 [D16-T05 定点注入](../2026-12-10-complete-screenshots-and-async-readbacks/tasks.md#L61)的已签收结论，[复核](../../../../build/I02-D02-T05/final-verify/results.py)两种编码和失败返回段及相关库未变。

本轮重跑隐藏窗口、复读实窗与资源管理器记录。输入、交换回执、剪贴板回调和部分轮询时序受控，预算程序在隔离副本增加行距观测。实窗限本机 96 DPI、Forward。未重做桌面点击或系统剪贴板操作，未覆盖实际跨 DPI、其它显卡、Debug、全部路径组合、真实交换链耗尽、设备丢失、系统 Shell 故障或整机内存耗尽。无性能结论。

<a id="verify"></a>
### OpenSpec verify · complete-screenshot-export-workflow

| 维度 | 核对结果 |
|---|---|
| 完整性 | [spec-driven 状态](../../../../build/I02-D02-T05/final-verify/status.json)四类工件齐备。[签收进度](../../../../build/I02-D02-T05/final-verify/apply.json) 17/20。4 条 MODIFIED 要求、19 个场景均已对照，含原 10 个和新增 9 个 |
| 正确性 | [选择与目标](../../../../Editor/Panels/Workspace.cpp#L1347) 7 个场景按[受理与取消](../../../../Runtime/ScreenshotReadbacks.cpp#L239)核对。[图内取源](../../../../Runtime/Frame.cpp#L1782) 3 个场景核对[菜单等待与重建](../../../../Runtime/ScreenshotReadbacks.cpp#L503)、[安全 UI](../../../../Runtime/Frame.cpp#L2631)及原票据退休。[发布](../../../../Runtime/ScreenshotEncoding.cpp#L287) 5 个场景核对[生产帧作品名](../../../../Editor/Session/EditorSession.cpp#L1283)、延迟、取消、编码失败与冲突。[详情](../../../../Editor/Panels/WorkspaceFeedback.cpp#L234) 4 个场景核对重排、拒因、复制、[定位](../../../../Platform/FolderPicker.cpp#L86)及失效回执。共 4/4 条、19/19 场景有对应消费路径和证据 |
| 一致性 | [设计](design.md#choice)四项决定与实际分工一致。UI 只传值，Runtime 决定取源和提交，[宿主线程](../../../../Runtime/Main.cpp#L398)发起定位。保留图内读回、无覆盖发布和现有编码库，未引入测试构建依赖或场景迁移 |

初查的三项 CRITICAL 均为本节所属清单。8.1 在上述终验与 [4.3 联验](#a1-joint)证据核对后完成。8.2 包含归档动作，8.3 依赖移后复查，按维护者要求依次执行和勾选。未发现产品缺项、设计偏离或未核对维度。警告 0，建议 0。

<a id="archive-result"></a>
## 归档结果 · 2027-01-02

- [主规格同步](../../../../build/I02-D02-T05/final-verify/sync.log)修改[编辑器帧图](../../../specs/editor-frame-graph/spec.md) 1 条、[截图](../../../specs/editor-screenshot-capture/spec.md) 3 条。保留 10 个原场景的文字与顺序，新增 9 个场景，其余 22 条要求不变。[移前](../../../../build/I02-D02-T05/final-verify/readback.log)和[移后](../../../../build/I02-D02-T05/final-verify/post-sync.log)回读均无待合并内容。
- [单项](../../../../build/I02-D02-T05/final-verify/before-change.json) 1/1、[主规格](../../../../build/I02-D02-T05/final-verify/before-specs.json) 57/57、[全量](../../../../build/I02-D02-T05/final-verify/before-all.json) 58/58 严格校验通过。[移前 18/20](../../../../build/I02-D02-T05/final-verify/list-before.json)，8.2、8.3 按实际次序留到移动及复查后勾选。执行 `openspec archive complete-screenshot-export-workflow --skip-specs --yes --json`，[回执](../../../../build/I02-D02-T05/final-verify/archive.json)确认未重复同步。
- 元数据、提案、设计、任务、两份增量和签收阅读副本共 7 件，[移前](../../../../build/I02-D02-T05/final-verify/before-move.json)与[移后](../../../../build/I02-D02-T05/final-verify/after-move.json)逐字节一致。按最终位置[调整链接](../../../../build/I02-D02-T05/final-verify/relocated.log)，[阅读副本](review-signed.md#b4-signoff)从原件直接重算的 SHA-256 为 `4f50e78e3d84b064232d953ff3fbd7a0e5ce5479a1835eb4056680302d0185c1`。[活动列表](../../../../build/I02-D02-T05/final-verify/list-after.json)为空。移后[主规格](../../../../build/I02-D02-T05/final-verify/after-specs.json)及[全量](../../../../build/I02-D02-T05/final-verify/after-all.json)严格校验均通过 57/57。

<a id="d02-acceptance"></a>
### I02-D02 整体验收通过

[计划](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02)的 5 个 T 各对应一份已签收的归档。[T01](../2026-12-31-unify-scene-save-workflow/tasks.md#archive-result)覆盖首次保存、覆盖确认与失败恢复，[T02](../2027-01-01-track-scene-savepoints-by-content/tasks.md#final-verify)覆盖内容保存点、分支和异步编辑，[T03](../2027-01-01-classify-model-refresh-and-preserve-overrides/tasks.md#final-verify)覆盖分级刷新、覆盖保留及重建，[T04](../2027-01-02-persist-main-view-shadow-settings/tasks.md#final-verify)覆盖阴影、预算与跨进程受光。本 change 单独承接 [T05](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t05) 全部出口、等待、回执与定位，无分拆或待补项。试用 15 的依据为[三种成品](#a1-images)及[签收版复核](#final-verify)，编辑器全流程仍由 [I03-D02-T06](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d02-t06) 串联。

- [4.3 实窗联验](#a1-joint)和[原件复算](../../../../build/I02-D02-T05/final-verify/joint.log)确认从 Assets 打开可写副本，编辑灯、材质、普通和接触阴影，非法名称被拒后修正并另存中文作品，再编辑并撤销回保存点。GL 退出、安装版 VK 重开后，模型引用、灯 48 lux、粗糙度 0.85、四级 PCF 512、32 MiB、High 和环境一致。等环境就绪再比较，排除旧图。刷新冲突取消后拒绝旧版保存，确认重建后撤销，画面恢复，源还原后可保存，参考原件未动。
- [复测文件与回执](../../../../build/I02-D02-T05/final-verify/files.log)确认 A1、A2 保存的作品相同。[完整解码](../../../../build/I02-D02-T05/final-verify/pixels.log)核对保存端与重开端。EXR 602 × 451 共 814,506 个 RGB 分量全部一致，视口 602 × 556 仅两个通道值相差 1 级，预设容差 2。关闭叠加后两张 1280 × 720 窗口图的有效视口均与各自干净 PNG 对应区域一致。不同轮次不要求窗口状态文字恒定。

<a id="iteration-result"></a>
### I02 计划与后续调度

[承接核对](../../../../build/I02-D02-T05/final-verify/proof-moved.log)确认 I02 的 10 个 T 均有独立归档和对应双签。[D01 整体验收](../2026-12-31-place-project-models-and-assign-assets/tasks.md#d01-acceptance)与 [D02 整体验收](#d02-acceptance)均通过。[原计划](../../../../Docs/Iteration/History/I02-ProjectAssets.md)移入 History，保留[索引原锚点](../../../../Docs/Iteration.md#i02)和所有 T 的锚点。原版相机和桌子的完整出图仍归 [I03-D02-T01](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d02-t01)。

[迁移清单](../../../../build/I02-D02-T05/final-verify/relocations.json)覆盖 40 份旧文档的 105 个计划链接。旧 tasks 的散列与历史路径文字保留原值。仅将链接中的 `/History/I02-ProjectAssets.md` 还原为 `/Active/I02-ProjectAssets.md`，[9 份旧签收阅读副本](../../../../build/I02-D02-T05/final-verify/history-check.log)均能复算出原记录摘要。[移后链接核查](../../../../build/I02-D02-T05/final-verify/links-moved.log)未新增失效链接。旧文档内 [2,914 处本机临时证据引用](../../../../build/I02-D02-T05/final-verify/preexisting.json)在迁移前已不可达，逐条比对未变。旧项依据版本化签收及归档结论核对，本 T 的签收原件与联验文件在本机可查。

[试用 15](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)已登记依据。下一可调度项为 [I03-D01-T01](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d01-t01)。[I03-D01 建议 M 档](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d01)，需要跨后端核对日盘、直接与间接照明、阴影及环境切换时的版本一致性。未启动下一项，Git 由维护者提交。

**最终结论。** 20/20 项完成，[归档任务严格校验](../../../../build/I02-D02-T05/final-verify/strict-archived.json)通过 126/126。OpenSpec verify 的三项收尾提示已解除。4 条要求、19 个场景及设计一致性已核对，未关闭问题、警告及建议均为 0。保留[验证限制](#final-verify)。[签收输入](../../../../build/I02-D02-T05/final-verify/guard-moved.log)及归档结果复查成功后按[模板](../../../../Docs/CodeReview.md.tpl)复位。
