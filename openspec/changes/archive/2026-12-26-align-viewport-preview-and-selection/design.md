# Design

## Context

[I01-D02-T01 的动机与范围](proposal.md)来自[试用 09、25](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)。现有实现有三处需要协调。

- [SceneDocuments](../../../../Editor/Session/SceneDocuments.cpp) 在 CPU 边界安装文档，复用主 [View](../../../../Engine/Renderer/View.hpp)。预览和阴影诊断独立于 `ViewDocumentRequests`。[固定采样入口](../../../../Runtime/Main.cpp)会主动请求 Physical Lighting，普通 Open 沿用原会话模式。
- [EditorSession](../../../../Editor/Session/EditorSession.cpp) 先用快照绘制面板，再应用本批编辑。[主循环](../../../../Runtime/Main.cpp) 随后轮询拾取，[Frame](../../../../Runtime/Frame.cpp) 还会读取此时的选择。图像输入要等正常提交和窗口交换均成功。现有 `MatchGizmo` 与建立 `PickImage` 的条件不同。
- [静态绘制准备](../../../../Engine/Renderer/Draw/StaticDraw.cpp) 已能判别透射与受限组合。整帧降级文字有长度上限，逐目标的 [CollectLayerDraws](../../../../Engine/Renderer/Paths/Forward.cpp) 只记录正常受光。仅凭现有文字或上一次受光记录无法回答本张诊断图缺少几件物体。

## Goals / Non-Goals

**目标**　让作者从主窗口实际看到的图像判断下一次点击的作用，并使取景、选择、图例、图标与手柄使用可追溯的同一份依据。保留[输入顺序与编辑事务](../../../../Docs/Architecture/Scene.md#edits)、[干净输出](../../../../Docs/Architecture/Output.md#editor-output)和[异步读回](../../../../Docs/Architecture/Lifetime.md#readbacks)。

**边界**　不扩展可渲染或可拾取材质，不引入诊断专用拾取管线、永久相机、场景字段或第二套选择历史。不改变现有快捷键、导航按键、F11 布局专注、表面预览、截图协议或底层提交与回收。后续 T 仍独立调度。

## Decisions

### 1. 成功 Open 是默认模式的切换点

保留 [基础预览初值](../../../specs/static-forward-rendering/spec.md) 和[空文档启动](../../../specs/runtime-lifecycle/spec.md)。交互主 View 仅在 Open 成功安装文档时自动选 Physical Lighting 并清除先前的阴影诊断选择。共用 `Install` 的 New 和 Close 保留原行为。保存后继续打开也以实际安装为准。单改 View 构造初值无法处理同会话换文档，还会波及离屏 View。每帧强制模式会覆盖作者主动选择。

文件候选通过校验且仍有效后，先完成 View 文档预检及可能失败的诊断代号检查，再一起发布。复用 View 对模式、阴影选择及版本的校验。不能在打开请求发出时先清掉旧诊断，或在已替换 Scene 后留下可失败的半步。失败保留原文档与会话选择，已安装而 GPU 暂不可用则保留新请求。不同阶段的拒因分别显示。

[Workspace](../../../../Editor/Panels/Workspace.cpp) 的视口与 View Settings 提交同一基础模式意图。保留现有关闭阴影诊断后恢复基础模式的操作。另设明确的 `Return to Physical Lighting`，一次退出阴影诊断并选择物理受光，保留阴影质量。在只剩占位时仍可返回。参见[预览增量](specs/static-forward-rendering/spec.md)。

### 2. 分开判断图像、输入和当前选择

由会话保存实际呈现的主视口值记录。准备阶段只形成候选，UI 采样匹配、View 正常发布且窗口已交换后才由 `SetAcceptedViewport` 接受命中依据。以实际级联、局部灯及基础模式判定输出。仅依据 `IsLitPreview` 会把保留受光请求的阴影图算成普通颜色。诊断未获准入而实际交付普通受光时，保留诊断原因，按交付图判断。[视口映射](../../../../Docs/Architecture/Scene.md#viewport-input)仍分别服务导航、拾取与手柄。

| 已呈现内容 | 主键拾取 | 手柄与标记 |
|---|---|---|
| 匹配的 Direct / Physical，叠加开启 | 可见手柄先消费，随后实际交付的可见图标优先于几何 | 各自按该次合成结果及目标资格启用 |
| 匹配的普通受光，叠加关闭 | 保留几何与背景 | 全部隐藏，无残余热点 |
| 四种材质诊断或实际阴影诊断 | 无 | 保留层级选择、模式说明及返回动作 |
| 旧色、测试图、占位、未交换或失配 | 无 | 无新捕获，旧请求失效 |

[ActionRouter](../../../../Editor/Session/ActionRouter.cpp) 先处理文本、模态和捕获。使用按下事件位置核对顶层窗口、控件遮挡、裁剪和有效图像，按实际显示矩形换算一次。图例与操作区独立于场景命中区，包含同窗覆盖及弹窗关闭那次输入。新手柄必须匹配已绘出的目标、工具和轴空间。活动手势保留[稳定取景合同](../../../specs/editor-session-input/spec.md)，允许自身预览和槽忙，失焦、冻结、换目标或失去操作资格时通过原事务取消。诊断屏蔽场景主键操作，导航和层级仍按各自合同工作。

`Select` 继续是唯一选择入口，重选同一行与清空均替代旧意图。[层级](../../../../Editor/Panels/ScenePanels.cpp)、名称、Inspector 和视口共用带代句柄。显示当前对象名，保留重名区分和缺字退路。拾取改变选择后，层级可见时按身份一次展开必要祖先并定位该行，不持续抢滚动或切走其它页。

选择反馈以本批面板读取的目标为准，封存后在应用输入、[轮询读回](../../../../Runtime/PickReadbacks.cpp)及构图前核对。若选择已变，已封存文字只代表原快照，本轮撤下不配对的轮廓、图标选中态与手柄，下一次有效布局统一显示最新选择。若目标已退役，旧控件意图作废。保留单次 UI 求值，避免用新选择给旧控件重新赋义或二次执行输入。参见[选择增量](specs/editor-domain-edits/spec.md)。

### 3. 拾取跨帧，交互资格随依据失效

[PickRequest](../../../../Engine/Renderer/Picking.hpp) 区分按下时的图像代与来源票据、映射代、后续 ID 复制的提交和完成。保留 [AddPickReadback](../../../../Engine/Renderer/Paths/Forward.cpp) 对实际路径、覆盖程序、Scene 内容、相机与两套布局的核对。图标仅取原呈现叠加的候选，按配对代表深度判遮挡。几何沿三路径共用的 MASK、深度、透射入口和 BLEND 穿透规则，延续一次单像素异步复制。不得靠投影包围盒选中实体。

在轮询前和结果应用时核对最新意图与当前映射。预览或阴影诊断切换、叠加命中条件变化、显隐、失焦、取景跳转和文档冻结或替换主动撤销资格，切回也不恢复旧代。程序与布局匹配、同取景连续帧只换颜色票据或 jitter 时允许继续，若要求当前颜色代始终等于按下时的代，下一次正常呈现就会使合法的跨帧结果失效。有效非零索引再核对捕获表与实体代，只有当前合法背景清空选择。取消不提前复用已发复制的资源。[原图提交与退休合同](../../../specs/editor-frame-graph/spec.md)继续有效。

<a id="cold-pick"></a>
#### 试用 09 · 冷启动的首次点击

2026-12-26 维护者授权 A 在两个已说明的方案中选择。十二球原生窗口复现首击丢失，隔离的观察构建记录到不同拾取变体在复制前先后被拒绝。现行每轮准备额度为 1，首次点击可能需要多个布局或图标程序。选择在**正常分帧准备**期间保留唯一最新请求，界面标明等待。沿用原程序代、额度、拾取身份和正常主色。候选选代后先核对全部需要的变体，未齐时本图不声明 ID 和 Copy，也不在空闲帧预热。准备失败、硬容量、覆盖不匹配仍按原拒绝处理。选择、取景、命中或呈现资格失效即撤销。相比要求作者反复点击，这能让一次合格操作在原条件持续满足时自行完成。相应调整仅限[帧图增量](specs/editor-frame-graph/spec.md)。

### 4. 按主图实际绘制集合生成图例

[预览图例与统计](specs/editor-diagnostics/spec.md)取自本次主 View 的最终候选。按 [StaticPreview](../../../../Shaders/Material/StaticPreview.glsl) 解释法线、原始感知粗糙度和 Unlit 基色等语义。[ViewportImage](../../../../Editor/Viewport/Viewport.cpp) 已可在 UI 准备时按实际绑定补画状态。沿用固定高度摘要和可展开详情，模式、限制、缺席数量与短原因靠近画面，宽度不足时保留入口。区分本次请求和实际颜色，不用当前菜单覆盖旧图标签。

- 以 [PreparedView](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp) 的主视锥候选为基数，按实体代、固定模型版本和源 Primitive 槽识别单项。在实际颜色或诊断路由做决定时，记录参与、参与颜色但普通 BLEND 穿透、需要物理透射、阴影诊断排除及其它已有跳过原因。覆盖静默退出分支。整图禁拾取的诊断直接说明候选对象均不可拾取，并另报缺席。无需 GPU 遮挡计数。
- 按实体合并各槽的参与与跳过，分别统计全部缺席、部分缺席、每种原因涉及的对象数与槽数。多种原因可涉及同一实体，不能累加当作对象总数。只统计该次主视口，排除阴影投射者、表面重画、ID 重画及离屏工作。重试或换路径时以最后所用候选为准，避免重复累计。
- 用帧内工作区聚合，只把有界数值和原因随 [ForwardFrame](../../../../Engine/Renderer/Paths/Forward.cpp) 交给 [View 输出](../../../../Engine/Renderer/View.cpp) 与实际合成。完整枚举后全部跳过的失败沿当前准备拒因交付已知数，提前失败或统计不完整标明不可用。旧图携带原来源，不能冒充当次统计。不要从可能截断的 `degradation` 反推数量，也不把诊断写进 Inspector 正常受光记录。

### 5. 聚焦与全场景复用一次 View 事务

[参考场景](../../../../Assets/Scenes/ForwardReference.scene.json) 绑定正交相机。单改导航位置看不到结果，改写相机实体又会破坏原构图。用 `Frame Selection` / `Frame All` 明确发起取景，绑定时在操作前注明切换到 Navigation。保留 [F11 布局专注](../../../../Runtime/Runtime.md#edit) 和相机选择器。先按当前 Scene、View、选择、镜头和有效画幅验证目标，活动手势或冻结期间拒绝。无需先命中几何。

按动作读取 [Scene](../../../../Engine/Scene/Scene.hpp) 的世界范围。单体取自身有界几何，组汇总其有界子树，无几何时以该实体的世界位置（局部原点经完整父子变换得到）为中心，沿当前视线取有限观察距离。全景汇总所有可见有界几何，不能只遍历本次视锥内的 Draw。无几何时可使用可见灯和相机位置。用当前观察方向、[导航镜头](../../../../Editor/Viewport/ViewportNavigation.cpp)及切换后有效画幅的宽高比拟合世界包围盒。以中心为观察目标，按包围盒八个角点在相机空间的横向、纵向和深度偏移，求满足水平与垂直视场、近面和留边约束的最小观察距离。对点、极窄画幅及大坐标检查有限性和可表示性。聚焦不会取消隐藏、改变材质或绕过近处遮挡。

只把相机引用和导航位姿合入最新主 View 请求，经 `EditMainView` 与 [EditHistory](../../../../Editor/Commands/EditHistory.cpp) 一次预检、发布及记录。离散跳转与重放将 camera cut 意图随此次编辑交给 View，在同一次预检中确保相机代与跳转可发布，避免写入请求后再调用可失败的独立跳转。无净变化不推进，Undo / Redo 恢复对应来源与位姿。沿用 [v1 请求](../../../specs/scene-document-persistence/spec.md)和[历史失效规则](../../../../Docs/Architecture/Output.md#temporal-contract)。取景改变可保存请求，选择、预览和叠加不改变它。

### 6. 叠加开关控制生产与命中

会话持有单个默认开启的 `Overlays` 请求。实际受光、开关、当前目标和有效 UI 消费决定 [Frame](../../../../Runtime/Frame.cpp) 是否请求和准备 [ViewportOverlay](../../../../Editor/Viewport/ViewportOverlay.cpp) 与选择覆盖，同时约束 [ViewportGizmo](../../../../Editor/Viewport/ViewportGizmo.cpp) 的绘制和 [UI 合成](../../../../Editor/ImGui/UiRenderer.cpp)。只在末端隐藏图像会留下无效命中、上传与额度占用。不要用关闭整个视口或清空选择代替。

开关关闭时跳过专属工作，保留合格几何的独立拾取。手柄几何与图标叠加可被分别省去，实际接受结果还须分别记录。预算或程序不满足时保留可用正常颜色、其它读者和具体原因。重试复用同一批封存 UI。旧图和诊断没有可操作标记。干净 ViewOutput、场景 HDR 和时域历史仍取原生产版本，FrameOutput 对应实际窗口合成。参见[视口输出](specs/editor-viewport-output/spec.md)与[帧图增量](specs/editor-frame-graph/spec.md)。

## Risks / Trade-offs

- **工具栏占用画布** → 优先使用现有工具栏与紧凑入口，核对窄窗、专注、DPI、裁剪和控件遮挡。[固定采样](../../../../Docs/Build.md#runtime-benchmark)继续走正式布局，核对实际尺寸、叠加、工作量和票据，尺寸变更需更新复测说明。
- **冷启动尚无可交互颜色** → 等待和拒绝可查，可退出诊断，首张匹配图到达前不授予命中。十二球首开受阻保留原始证据，不能以热启动覆盖，也不在本项调整渲染质量、缓存或超时。
- **图已发布但窗口未交换** → 保护原 View 历史，撤下交互资格。以真实窗口和原生回执验证双后端，不能可靠重现的部分记录缺口，详见[任务](tasks.md)。

## Migration Plan

仅改变交互主视口行为。保留六种模式、既有命令与存档格式，更新运行说明及受影响的长期架构说明。撤回时一并还原入口、输入判断、输出说明与开关，旧程序可按现有 v1 字段读取已保存的导航请求。无需转换场景、布局或模型。
