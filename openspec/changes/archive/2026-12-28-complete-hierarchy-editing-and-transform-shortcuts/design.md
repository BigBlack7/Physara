# Design

## Context

[I01-D02-T02](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t02) 只改[层级操作](specs/editor-domain-edits/spec.md)和[输入归属](specs/editor-session-input/spec.md)。基准 `v2.0@05e892e` 已含 [T01](../2026-12-26-align-viewport-preview-and-selection/tasks.md#final-verify)。目前分界如下。

| 位置 | 已有行为与缺口 |
|---|---|
| [ScenePanels](../../../../Editor/Panels/ScenePanels.cpp)、[PanelUi](../../../../Editor/Panels/PanelUi.cpp) | 按 Scene 身份和文档版本缓存父子树，保留存活行的展开状态，用等高裁剪和一次性定位展示选择。空树会提前返回。层级能选行，尚无查找和结构编辑入口 |
| [Workspace](../../../../Editor/Panels/Workspace.cpp)、[ActionRouter](../../../../Editor/Session/ActionRouter.cpp)、[EditorSession](../../../../Editor/Session/EditorSession.cpp) | 层级收到 `allowActions`，文档编辑还需检查冻结、手势等条件。Delete 已路由到选择对象。工具和取景意图在会话的逐事件快捷键循环之前消费 |
| [Scene](../../../../Engine/Scene/Scene.hpp)、[EditHistory](../../../../Editor/Commands/EditHistory.cpp) | 已有创建、属性替换、重挂、子树删除、跨 Scene 与主 View 的提交和 64 条共享历史。底层属性命令接收整组值，面板持有的旧副本可能覆盖同轮较早的编辑 |
| [视口手柄](../../../../Editor/Viewport/ViewportGizmo.cpp)、[导航](../../../../Editor/Viewport/ViewportNavigation.cpp) | 已有 World / Local 移动、旋转和缩放。右键飞行从持续键状态读取 W 和 E。取景复用主 View 编辑并记录镜头跳转 |

## Goals / Non-Goals

一次操作从可见目标追到实际提交、画面、重放和重开。面板只拥有查询、草稿和拖动等临时状态。[场景](../../../../Docs/Architecture/Scene.md#scene)持有实体和来源，[会话](../../../../Docs/Architecture/Scene.md#edits)持有选择与历史，主 View 持有相机请求。仅凭树上出现一行不能确认它已进入画面。

保持单选。没有同级排序、多选、批处理、任意组件拼装、继承显隐、变换吸附或保留局部变换的第二个拖放模式。不重写手柄数学、渲染路径、拾取读回或文件格式。沿用[英文工作区决定](../2026-12-21-improve-editor-readability-and-dpi/design.md#scope-decision)，保留合法 UTF-8 原值。T03 的属性草稿、T04 的分栏、T05 的诊断及后续项目、放置与保存策略各自独立。

## Decisions

<a id="tree"></a>
### 1. 在同一棵树中检索和定位

在裁剪列表上方保留 Find、清空、Add 与选择操作，空场景仍能 Add。窄栏将次要动作收入有名称的菜单，滚动只作用于树。名称、稳定 ID 与可见状态可查。保留灯图标和原有折叠箭头的作用。选中行提供 Rename、Visible 和 Delete，动作区明确显示目标。没有可操作选择时禁用，避免过滤后对看不见的旧目标误操作。

沿用 `RefreshHierarchy` 和 `RebuildVisibleRows` 的迭代遍历。先按未省略的名称与 ID 匹配，再从子到父汇总保留路径，最后按原顺序生成等高行。按 ASCII 字母折叠大小写，其它 UTF-8 原文匹配。只在树、查询或展开变化时重做相关投影，避免每帧对每个匹配项遍历深层父链。标明哪些行仅提供祖先上下文。临时展开不回写用户的折叠偏好。

选择由 `Select` 唯一发布。当前选择不匹配时显示其名称、ID 和定位入口，明确定位再清空过滤、展开必要祖先并滚动一次。清空查询仍保留当前选择。沿用裁剪器纳入目标行的办法，不持续强制滚动。只展示匹配名称的平面列表会丢失同名对象的父链。异步拾取不能清空正在输入的查询。文档替换时清掉旧文档检索与编辑状态。

<a id="intent"></a>
### 2. 封存操作目标，提交时只合并所改字段

行与动作使用 Scene 和实体完整运行期身份，显示文字单独绘制。名称包含 `##`、空名、缺字或省略都不改变控件身份。改名草稿保存原始字符串和起始名称。Enter 或确认只提交一次，Esc、取消、切换目标、失去操作资格或移走编辑控件时结束未提交输入。正常业务反馈保持草稿和光标。原始空名用展示占位，重名仍合法。输入须能无损表示，无法在单行控件中编辑的原值不得截短后自动提交，拒因可见。

[WorkspaceFrame](../../../../Editor/Panels/Workspace.hpp) 传递带身份和值的离散意图。当前选择的动作绑定发起目标，改父级另带原父和明确落点。只读借用不跨帧，原文档失效或目标换代立即作废。提交前重新判断文档、选择、当前字段和操作资格。若同一字段已被外部修改则拒绝过期覆盖。不同字段的变化从最新实体记录保留。改名和显隐在此时才复制最新属性、替换目标字段，经 `EditScene` 和 [PhysicalEdits](../../../../Editor/Commands/PhysicalEdits.cpp) 交给原事务。回写整份面板快照会撤销刚接受的 TRS、灯参数或网格设置。

先按既有[手势交接](../../../../Docs/Architecture/Scene.md#editor-input)收束上一个合法控件的末值，未结束的排他手势阻止结构编辑。面板封存后按实际动作逐项提交。刷新历史、文档、可用性和存活选择后再解释后续输入。Open 冻结时不提交，普通保存只固定当时版本。失败给本次操作可查的原因，保留较早已接受的编辑和原有重做分支，不把后续成功当成本项成功。

<a id="create"></a>
### 3. Add 明确创建根实体，选中与取景分开

Add 创建普通实体，旧选择可能是导入节点或零缩放对象，不作为隐含父级。创建后可再用一次独立的拖放组织层级。以下初值用于得到合法、可继续编辑的结果，保留现有[投影和单位](../../../../Docs/Architecture/Scene.md#physical-inputs)。

| 创建项 | 建议初值 |
|---|---|
| Empty Group | 原点、单位旋转和缩放，无模型、灯或相机 |
| Camera | 复制当前主 View 保存的导航位姿及 `NavigationCameraProjection()` 透视投影，独立保存。即使正从正交相机取景也不改写它 |
| Directional Light、Point Light、Spot Light | 白色、单位旋转、单位缩放，方向灯在原点，局部灯从 (0, 0, 2) m 起步。沿用现有强度初值 1，方向灯为 lux，局部灯为 cd，不设 range。聚光内角 0、外角 π/4 弧度，避免缺省零外角被拒绝 |

默认名取对应英文项名，以稳定 ID 区分重复项。先用 [Scene::Plan](../../../../Engine/Scene/Scene.cpp) 得到本次普通创建的唯一记录，在提交前保有其 ID。只把这一份计划交给 `ApplyPlannedScene`，成功后从同一 Scene 解析新句柄并经 `Select` 发布。保留来源状态刷新与退役检查。避免先执行一遍再靠名称、最后一行或槽号猜测新对象。创建失败不改选，Undo / Redo 不重复执行首次创建的选中动作。原模型导入完成时的选择策略留给 I02。

[导航规格](../../../specs/editor-session-input/spec.md)中的相机选择指 [DrawCamera](../../../../Editor/Panels/ScenePanels.cpp) 的取景来源控件。T01 已保证普通选择不改主 View。若层级选行自动绑定相机，就会产生额外文档修改并使正在编辑的相机无法用手柄调整。增量明确这两个动作，沿用现有相机来源选择、导航位姿和重放结果。

<a id="parent"></a>
### 4. 拖放只改变父链，删除仍由 Scene 决定完整范围

以选中行发起拖动，名称区、展开箭头与动作控件各自消费输入。有效目标是另一条真实行或独立标识的根级落点。给出目标反馈，拖过画布、裁剪空白或失焦都不能触发拾取或被当成移到根。释放时检查原 Scene、存活源和落点、原父关系及拖动依赖。失效即丢弃，过滤和排序不能把原行换成另一个目标。只在明确放下时提交一次。

复用 [Reparent](../../../../Engine/Scene/Scene.hpp) 的 `KeepWorld` 和[变换求解](../../../../Engine/Scene/SceneTransform.cpp)。以已提交层级的世界矩阵求新父逆和候选 local TRS，核对重组结果。子树含相机、方向灯或聚光灯时还要保持独立刚体朝向。仅保住几何矩阵可能令灯翻转。保留原有 `KeepLocal` 调用者，拖放失败不自动使用它。[事务提交](../../../../Engine/Scene/SceneTransactions.cpp)仍负责父链接、环、来源、派生值、版本与失败原子性，面板预判和 Plan 成功都不能替代实际提交。

层级删除复用 `DeleteSelection`，明确目标及子树语义。删除实例根会连带移到其它分支的源节点及其后代，入口提示该影响，不按当前过滤结果推断删除集合。沿用 `GatherRemoval`、`EraseSubtree` 与 `EditHistory` 的相机回退。先预检主 View，Scene 接受后发布 View 并记录一次。重放恢复原 ID 的相机引用和持久化请求，旧句柄不复活。新父不接管来源，另一实例的同源节点和覆盖独立。

<a id="visibility"></a>
### 5. 保留本地显隐，按实际命中条件撤销旧点击

`Visible` 展示单个实体的本地值，提示只影响自身。把父级开关改成继承或批量覆盖子节点会改变已有作品和重开结果。空组仅保存自身标志。网格和灯分别通过 [SceneFrame](../../../../Engine/Renderer/Prepare/SceneFrame.cpp) 的图元标志与灯记录送入[视图准备](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp)。相机和灯图标由 [ViewportOverlay](../../../../Editor/Viewport/ViewportOverlay.cpp) 根据同一实体值产生。相机仍由有效引用、投影与位姿决定。不得以隐藏代替删除或退役选择。

**纯相机是必要反例。** 它只切换 `visible` 时，文档版本可变而渲染内容与相机位姿版本都不变。会话目前匹配的图像版本和叠加开关不足以识别其图标集合变化。只在完成时检查命中实体可见性也挡不住早先的背景或隐藏再恢复。

让历史应用和重放在成功时从本条 Scene 变更前后值识别影响命中的显隐变化，将结果同步交给会话。包括面板、公开编辑、菜单、快捷键和 `ReplayEdit`。按每条实际接受的动作调用现有拾取映射退役路径，在 [Runtime 轮询前](../../../../Runtime/Main.cpp)生效。相同批次改回原值也不能沿用旧图。保留[原复制票据](../../../../Runtime/PickReadbacks.cpp)直至安全完成。只为下一幅正常采样、发布并交换的受光图重新赋予命中资格。改名、查找、同值与拒绝不应靠全局文档代撤销有效拾取。沿用 T01 封存面板与选中标记的配对规则，避免新旧目标混显。

<a id="shortcuts"></a>
### 6. 工具栏和键盘共用动作，在事件到达处执行

沿用 [Workspace 动作表](../../../../Editor/Panels/Workspace.cpp)和 `DisabledReason`，保留面板索引区间。把工具、轴向、Frame Selection 的目标、启用判定和消费路径抽成现有工作区能共用的动作。显示真实键名，窄布局仍可从 Tools / View 操作。F 复用 `FramingIntent` 和 [FrameViewport](../../../../Editor/Viewport/ViewportNavigation.cpp)，无选择时不构造空目标，空目标只留给 Frame All。在绑定相机的状态下，视口内能在按 F 前看到会切到 Navigation 的提示，避免仅打开 Frame 弹层才知道副作用。

当前 `workspace.gizmo` 和 `workspace.framing` 在逐键循环之前已结算。仅扩充 `ApplyShortcut` 的键表会漏掉后写的意图。将共用消费步骤用于封存面板动作和每次有效按键，逐条取当前快照，执行后更新工具、选择、取景和历史资格。F 的相机切换与镜头跳转沿 T01 一条 View 历史，F11 只切布局。按住旧控件后换目标不能转交释放。变换工具保留轴向。新手柄按下仍核对实际绘制的目标、工具和轴空间，未呈现的新工具不能借旧图启动。

[有序事件](../../../specs/window-input/spec.md)中的无修饰首次按下才能发起命令。文本与弹层优先，保留层级拖动对指针及释放的占用。有效手柄和导航从取得捕获开始排他，包括宿主尚未切入相对模式的间隔。右键飞行仍读取 W/A/S/D、Q/E 持续状态。W/E 的命令看首次按下，导航位移看持续状态，两者跨批也须互斥。会话记住已被工具或文本消费且尚未释放的 W/E，在导航读取持续状态时排除这次按住，按序处理释放和再次按下。失焦、暂停时随输入一起清理，恢复后不把余下的 Repeat 当作工具命令。宿主继续保留原始事件与按键事实。Orbit、Pan 和手柄继续使用各自的启动按钮与终止边沿。失焦、暂停和换文档清掉相应交互，恢复需要新按下。

## Risks / Trade-offs

- **同名、深树、窄栏及异步变化** → 在同源实例中加入长名和空名，跨滚动、重命名及删除恢复核对真实 ID、焦点和可见目标。仅确认检索与编辑正确性，不以界面响应印象作性能结论。
- **引用越过层级、拖放失败和历史分叉** → 用移出实例的源节点和有效相机检查完整删除及单步恢复。每个非法落点都对照变更前后的局部值、世界矩阵、方向和可重做性。
- **旧图在新动作之后返回** → 对照有无显隐变化、同批重放与改名，分别延迟命中和背景。观察真实窗口、回执和下一次可用点击，不能只比对树上的勾选。
- **输入互抢** → 对照相反按下顺序、同批释放、重复键、弹层关闭、最小化恢复。可见窗口核对工具、位姿和历史，逐项标明受控输入与未覆盖手势。

## Migration Plan

保留 [Scene 合同](../../../specs/static-scene/spec.md)和 [v1 的既有字段](../../../specs/scene-document-persistence/spec.md)。[写入](../../../../Editor/Session/SceneDocumentWrite.cpp)与[恢复](../../../../Editor/Session/SceneDocumentRead.cpp)均以实际实体、父 ID、局部值、来源及主 View 引用为准。检索、重命名草稿、工具、轴空间和选择不进文件。既有文档无需转换，回退版本可读相同记录。实施时同步[运行指南](../../../../Runtime/Runtime.md#edit)与受影响的长期说明，回退时一并撤下新增入口、快捷键及相应说明。
