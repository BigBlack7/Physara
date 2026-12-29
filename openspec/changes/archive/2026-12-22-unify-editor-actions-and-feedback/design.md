# Design

## Context

[I01-D01-T04](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01-t04) 基准 `v2.0@61bdc377a8529d757d87a04c7111606618b6e1c6`。[T03 签收](../2026-12-21-integrate-editor-icons/review-signed.md#b3-acceptance)覆盖图标及命中。[试用 16、19](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)要求消息变化时仍点中原选项，并能分清同步请求和生效值。下表记录提案时的实际路径。

| 现有来源 | 消费者与缺口 |
|---|---|
| [Workspace](../../../../Editor/Panels/Workspace.cpp) 的 FileItems、EditItems、CanActivate、Activate | File / Edit 已共用表。F11 和 Ctrl+Shift+I 另行匹配，[底栏](../../../../Editor/Panels/WorkspaceLayout.cpp)有独立切页逻辑，视口工具和截图各自判断资格 |
| [DocumentPanel](../../../../Editor/Panels/DocumentPanel.cpp)、[SceneDocuments](../../../../Editor/Session/SceneDocuments.cpp)、[SceneImport](../../../../Editor/Session/SceneImport.cpp) | Scene status 消费文件阶段、最近失败、模型冲突与导入。文件快照的 path 是活动路径，正在打开或另存的目标在作业内，不能从 path 反推 |
| [EditorSession](../../../../Editor/Session/EditorSession.cpp)、[Runtime 帧结果](../../../../Runtime/Frame.cpp) | Frame status 按条件出现。[FrameDiagnostic](../../../../Editor/Session/UiFrame.hpp)只有主因、附因和恢复枚举。换文档会清选择和部分错误，首错没有记录原文档。安全图伴随独立离屏提交时，外层可走 Normal 分支 |
| [截图回读](../../../../Runtime/ScreenshotReadbacks.cpp)、[截图快照](../../../../Editor/Session/ScreenshotTypes.hpp) | File 子菜单内列出三槽活动项、最近结果和拒因。当前取消传请求号，但界面用槽下标作 ID，槽复用时需要防止旧按下落在新请求上 |
| [窗口设置](../../../../Platform/WindowSettings.cpp)、[交换链](../../../../Platform/VulkanSwapchain.cpp) | Window 先按请求显示可点击 VSync，再检查 fifo。无链时 fifo 也为假，不能用它判断后端。OpenGL 保留上次确认值，失败时另有拒因 |

## Goals / Non-Goals

让[动作与命中](specs/editor-session-input/spec.md)、[状态与窗口设置](specs/editor-diagnostics/spec.md)、[截图反馈](specs/editor-screenshot-capture/spec.md)共享本轮已有事实。保留[会话和编辑边界](../../../../Docs/Architecture/Scene.md#editor-input)、[历史发布](../../../../Docs/Architecture/Lifetime.md#history-commit)与[呈现合同](../../../../Docs/Architecture/Output.md#present)。不创建全局事件总线、持久通知库或第二套文件与渲染状态机。

工具栏指现有 Viewport 工具和底栏。保持菜单、变换方式、快捷键、T03 图文及英文显示。W/E/R、F、新建与改名、属性分页、诊断面板重做留给 [D02](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02)。不改变保存草稿、后缀、脏判定、导出菜单入图规则、模型实例化或选中策略。沿用 [I02](../../../../Docs/Iteration.md#i02) 和 [I03](../../../../Docs/Iteration.md#i03) 对这些工作的分工。

## Decisions

<a id="action-routing"></a>
### 1. 共用操作资格，保留各入口的输入归属

- 复用 [WorkspaceState 和 WorkspaceFrame](../../../../Editor/Panels/Workspace.hpp)。匹配同一动作时从同一描述取得英文名、已有键位、可用性和原因，点击与按键交给相同意图入口。把特殊键位和菜单提示放回同一声明。无资格时菜单和工具呈禁用，原因能从相邻说明或详情读到。文本已消费的按键不报警。保持[一次输入一个消费者](../../../specs/editor-session-input/spec.md)。
- [ActionRouter](../../../../Editor/Session/ActionRouter.cpp) 继续判断文本、弹层、手柄、捕获与命中。[Advance](../../../../Editor/Session/EditorSession.cpp) 保留批次前后占用、首次按下、输入顺序、中断清理和最终目标复验。禁止把整帧合并为一次动作或把全部控件全局锁死。打开冻结、保存允许继续编辑、历史事务、当前实体、有效 View、导航及手柄各按原条件判断。失效时不沿用旧选择或把释放事件交给新目标。
- 切换底区活动页、收起底区、隐藏单个面板各有既有语义。共用同一动作的判断，保留不同操作的差别。F11 不写历史，实际改变主视口显隐仍经可撤销编辑。变换工具继续提交带上下文的选择意图，截图沿用独立来源及取消资格。把所有值强塞进同一个无参数枚举会丢失来源，故仅对真正相同的动作合并。

<a id="feedback"></a>
### 2. 一条稳定摘要，详情按来源分组

复用常驻 LayoutBar 的高度。保留原动作区，预留短摘要与 Details，按可用宽度切换短标签，窄窗优先保证恢复入口、选中对象和状态可查，专注时保留退出与详情。详情使用独立、宽高受限且可滚动的弹层。保留 Scene status、Frame status 的英文分组，原菜单入口可直达同一数据。避免新增整行反复改变主视口尺寸。弹层只在主动打开后占用输入，不因到达一条消息主动弹出或抢焦点。

- 每次布局从已有只读快照取当前事实。选择顺序为当前失败、旧图或缺图及降级、进行中的操作、就绪。并列时按固定来源顺序，保留其余工作或问题计数，不能让每帧刷新的消息遮住持久问题。文档名、未保存标识与状态分开。宽度足够时显示有效路径和尺寸，缺少匹配值时标为未确认。详情按文档、导入、主视口、截图和窗口分组，保留字段旁的简短原因。
- [文件](../../../specs/scene-document-persistence/spec.md)保留操作号、原 Scene 和实际目标。打开、另存失败的目标不能冒充当前路径。立即拒绝没有受理号时保留动作及已知目标，勿编造编号。失败在同一来源开始新的有效尝试、被解决或原目标退役时退出活动提示，旧记录明确标记结果。保存期间的新编辑仍受保护。导入的 Loading、CpuReady、Instantiated 分别显示，不能代替 GPU 或显示回执。
- 保留现有模型冲突及失败来源跳到 Assets 的能力。详情指出动作、文档、来源或阶段，能安全定位时返回原入口。复制用户选定的原始诊断文本，包含已有定位和可用附因。使用明确长度的自持文本，保留 UTF-8、百分号及已有截断提示。仅在用户请求时通过现有平台剪贴板适配写入，校验可用性和结果，失败或无法确认时说明并保留可读正文。
- 重试经原动作重新打开确认或输入流程，重新取得权限和目标。既有自动重试的帧只展示进展和处理路径，需修资源或重启时明确告知。不得重放放弃修改、关闭、保存覆盖、实例化或截图的旧授权。查历史不消费编辑历史。复用每个来源的有界当前值与有限最近记录，不把日志扫描作为状态来源。详情关闭停止昂贵格式化，原作业照常推进。

<a id="stable-targets"></a>
### 3. 消息变化与控件排版分开

[View Settings](../../../../Editor/Panels/Workspace.cpp) 在 DrawViewShadows 之前依次绘制路径、效果、环境、视图和光学设置。景深、雾与 Bloom 等准备结果会改变正文行数，单独固定 Shadow diagnostic 的弹窗宽度无法稳定其锚点。

- 将可变长诊断移入同源详情，相关控件旁保留固定行数的状态与原因入口。按当前字号预留更新区与滚动条空间，空闲时也保持占位。菜单、标题、[资产](../../../../Editor/Panels/AssetPanel.cpp)、[字段](../../../../Editor/Panels/PanelUi.cpp)和截图列表一并检查。进度、计数和翻译后的展示文字不参与交互身份。
- 限制异步内容引起的换行、自动尺寸、滚动范围及列表重排。对正在按下或展开的动态行，保留原位置与身份直到交互结束，消失时就地禁用或取消。维持现有长文查看、裁剪与焦点导航。只冻结必要的布局，不冻结消息、真实资格及取消结果。用户滚动、改布局、切屏或主动改变配置可重新量测，仍须核对命中和手势失效。
- 详情本身遵守相同规则。避免仅把跳动转移到错误、取消或重试按钮。先固定短状态和操作位置，再在独立区域滚动长正文。

<a id="frame-evidence"></a>
### 4. 明确哪次主视口输出解决了哪次问题

[帧错误](../../../specs/editor-frame-graph/spec.md)由 Runtime 记主因与附因，EditorSession 在报告时保留有界值。补齐原 Scene 完整身份、当时的路径或未命名标记、主 View 与可用的请求版本和票据。未提交时不制造票据。重名、另存、重开和空白文档不能靠路径判等。会话只保留最近故障所需的首因、附因及处置结果，不跨会话保存。

[Frame](../../../../Runtime/Frame.cpp) 在实际结果边界区分主视口的生产、正常采样、保留旧色、测试图、占位及未呈现。当前回执不足时补传最小的拥有型结果。已有 View 状态提供请求、匹配输出与准备原因。[视口映射](../../../../Docs/Architecture/Scene.md#viewport-input)仍以匹配图像为准，界面显示历史不会使旧图可编辑。不要以 `Normal`、一次图提交、离屏成功、最近可用像素或交换耗时单独推断主画面已恢复。

窗口合成故障和主视口请求分别按匹配的成功事实解除。主图失败后仅安全 UI 成功、画布隐藏、独立离屏成功或其它文档输出均不能确认原主视口请求。新的有效请求替代旧请求时保留原失败归属，区分已替代、已切离和同目标已恢复。原候选仍失败。首错最迟随下一次可绘制 UI 提供。致命路径沿用停止和清理，不为展示详情继续渲染。

<a id="capture"></a>
### 5. 截图使用操作号，取消不依赖槽位置

[Main](../../../../Runtime/Main.cpp) 在本轮编辑前取 Snapshot，随后 [ScreenshotReadbacks](../../../../Runtime/ScreenshotReadbacks.cpp) 处理取消、失效、轮询和受理。摘要、详情与 File 子菜单共享该轮数据。近期结果与拒因是借用，跨帧仅保存必要的有界值。保留原容量。无受理号的拒绝与已受理终态分开，必要时由原持有者附上被拒来源。

按钮身份覆盖完整请求号，释放时核对同一请求仍存在且可取消，最终由 Runtime 和文件提交许可判断。槽复用、排队顺序变化和迟到结果不得令旧点击取消另一项。取消请求不等于文件未发布。继续区分主 View 的两种输出和窗口截图，不改冻结的读回、编码、提交或文件路径规则。

<a id="window-sync"></a>
### 6. 后端能力与实际交换结果分开

[DeviceHost](../../../../Platform/DeviceHost.hpp) 的 HostInfo.backend 标识实际后端。创建会话时从现有宿主取得并随只读状态交给 Window。当前确认仍取同一窗口的 WindowSettings，缺失时不给出虚假确认或可执行请求。保留 [Main 的应用边界](../../../../Runtime/Main.cpp) 与标题草稿、有效值和拒因。

- Vulkan 显示固定 FIFO 和只读原因。`fifo` 仅描述当前链是否已确认。未建链或重建时另示尚未确认，禁止指针、键盘或其它 UI 路径产生同步请求。[宿主](../../../specs/vulkan-window-presentation/spec.md)仍处理来自其它既有入口的不支持请求并说明拒因。
- OpenGL 的 VSync 勾选表示请求，Effective interval 取 [WGL 实际读回](../../../../Platform/WindowSettings.cpp)。失败时保留上次确认值及未生效原因，无确认显示不可用。可以经现有入口重新请求。保留[原生窗口](../../../specs/native-window-host/spec.md)和固定采样的独立约束，不从 `fifo == false` 推断后端。

## Risks / Trade-offs

- **窄窗空间有限** → 以 100% 和 150% 实测固定区域、层级和信息密度。保留主要操作，不让长路径、滚动条或详情顶走控件。沿用[字体与合成](../../../../Docs/Architecture/Output.md#imgui-renderer)。
- **把最后一次结果误当当前状态** → 同名跨文档、同槽重用、正常与安全图交错验证。显示过期时仍由动作持有者拒绝失效请求，保持失败与恢复证据。
- **展示成本进入采样** → 保留正式 UI 和输入隔离，核对同场景、同后端、同画质的实际画布、有效栅格、叠加和工作量。若有变化更新[复测说明](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#replay)，短测不作性能结论。

## Migration Plan

随程序更新英文说明和原操作入口指引。保留配置、停靠身份、场景格式、启动参数、键位和既有 API 的行为。旧布局无需重置。回退时成套恢复会话、展示、Runtime 交接和配套指南，无文件转换。
