# Spec Delta

## MODIFIED Requirements

### Requirement: Route a gizmo drag in the current viewport

新手势 SHALL 使用当前输入批次中有资格的非 Alt 主键首次按下。按下的逻辑位置须位于当前顶层可交互视口的裁剪区与有效图像的交集，并命中当前选择的手柄。主视口 SHALL 只在与当前 Scene、相机、View 请求和布局匹配的正常受光图上允许启动。该帧须已被主窗口实际采样、接受并成功呈现，且在启用叠加时实际绘出了同一选择、工具和坐标空间的手柄。留边、测试图、材质或阴影诊断、标记为旧色的安全 UI、占位、被控件遮挡的区域以及省去手柄的画面均无 Gizmo 启动资格。

会话 SHALL 沿统一输入归属分配主键、导航按钮及快捷键。Alt 主键仍按 Orbit 归属处理。相机已取得捕获时，新 Gizmo SHALL 等待其释放。活动 Gizmo 在自身归属期间消费拖动和结束，使用逻辑指针和普通光标模式，越过图像边界时保留最近合法预览。仅正常释放结束并提交，释放后的同批移动不属于该事务。文本或模态取得业务输入优先权时 SHALL 结束被取代的手势。

Esc、失焦/暂停、隐藏或全裁剪、View/图像布局或取景依据失效、文档冻结或替换、进入诊断、关闭叠加、选择或原目标失效 SHALL 取消活动手势。取景与布局依据仍有效时，活跃手势 SHALL 能跨自身预览产生的 Scene 版本和暂时的绘制槽等待继续。取消后 SHALL 由下一次有资格且新的按下重新开始。

#### Scenario: Keep navigation and gizmo presses exclusive

- **WHEN** 光标在手柄上，先用 Alt 主键开启 Orbit，在相对光标期间尝试开始 Gizmo，释放后再以普通主键操纵手柄
- **THEN** Orbit 捕获期间只更新导航位姿。其后正常主键只编辑选中实体，活动 Gizmo 期间导航和 Undo/Redo 不会响应同一输入

#### Scenario: Use the eligible press point inside the fitted image

- **WHEN** 固定宽高比的视口有留边，实际窗口像素比例与 render scale 不同，同批按钮坐标和最后的光标坐标不同，或同一位置被上层面板遮挡
- **THEN** 只有来自可见手柄的有资格按下能够开始。留边、遮挡和旧布局不因此命中，手柄位置与可见图像的同一逻辑点相符

#### Scenario: Cancel a drag when input or its viewport becomes invalid

- **WHEN** 活动拖拽收到 Esc、同批失焦后恢复、或因面板隐藏、布局改变或模态接管失去资格，随后输入包含旧移动及释放
- **THEN** 活动编辑按取消合同收束，捕获状态清除。恢复当前匹配图像后须有一次新的合格按下才能编辑

#### Scenario: Continue a drag across a derived culling distance change

- **WHEN** 无限远透视视口接受同一活动手势的新枢轴，场景边界改变了裁剪远面，实际取景及图像布局仍有效
- **THEN** 手柄跟随接受的枢轴，后续移动和释放仍属于同一事务。实际镜头变化仍触发取消

#### Scenario: Keep a selected light safe in diagnostic modes

- **WHEN** 用户在受光图选灯，换到 Base Color 或实际生效的阴影诊断，在原旋转手柄处按下并拖动，再返回物理受光
- **THEN** 诊断图无可操作手柄，原选择、灯方向和历史保持。返回后仅在匹配画面实际绘出该灯手柄后，新的有效按下才可编辑

#### Scenario: Cancel an interrupted manipulation without reusing its release

- **WHEN** 已经预览了一段变换，手势因视口进入诊断或叠加关闭而失去资格，恢复后才收到旧释放
- **THEN** 仍存活的原目标恢复首值，退役目标没有写回，旧释放不提交、不发起拾取且不修改新选择

### Requirement: Route a pick from the accepted main viewport image

主视口 SHALL 将当前输入批次中未被消费的非 Alt 主键首次按下解释为一次单选替换请求。按下的实际逻辑位置 SHALL 命中当前顶层可交互视口及裁剪后的有效图像，图像来自与当前 Scene、View、取景和布局匹配且已在主窗口实际采样、接受并成功呈现的普通 Direct Lighting 或 Physical Lighting。有效阴影诊断优先于基础模式判定。阴影诊断不可用而实际交付匹配普通受光时，按普通画面判断。文本、模态、其它拥有输入的控件、活动相机或 Gizmo 捕获及可启动的 Gizmo 手柄 SHALL 沿统一输入归属优先。Alt 主键、导航按钮和单独的移动或释放 SHALL 由原有路由处理。同批的正常按下与释放 SHALL 仍能产生一次拾取。

请求 SHALL 从已接受图像的有效显示矩形得到稳定归一化位置，使用匹配的有效渲染矩形与生产相机映射到一个左上原点整数像素。窗口逻辑坐标只转换一次，实际渲染 jitter 只在渲染像素空间应用一次。留边、全裁剪、占位、测试图、诊断输出、只读旧色和文档冻结时的按下均无拾取资格。未交付的图标与手柄不能拦截有效几何点击。操作图例、菜单或视口工具的按下和释放 SHALL 不穿透到场景。输入处理 SHALL 只产生意图和 CPU 图标候选，完成结果由后续帧交付。

#### Scenario: Give the press to one current input owner

- **WHEN** 用户依次在当前 Gizmo 手柄、被浮动面板盖住的图像和可交互图像内按主键，最后一次按下与释放同批到达且后续事件移动了光标
- **THEN** 手柄和浮动面板按现有归属消费各自事件，只有最后一次按下产生拾取，位置使用该按下事件

#### Scenario: Reserve modified and captured input for navigation

- **WHEN** Alt 主键、已捕获相机的输入和普通无捕获主键依次落在同一有效位置
- **THEN** 只有普通无捕获主键产生拾取，相机、Gizmo 和文本各按当帧资格处理自己的输入

#### Scenario: Map the accepted image through fit, scale and clipping

- **WHEN** 带留边及裁剪的主视口采用非整数窗口比例、非满 render scale 和带偏移的采样矩形，点击一个有效标记及其旁边的留边
- **THEN** 有效点落到该标记对应的一个渲染像素，留边无请求。仅显示旧安全图像或诊断图像时，曾经有效的位置也无请求

#### Scenario: Authorize the image that reached the window

- **WHEN** 用户请求物理受光后仍看见诊断图或旧图，或者图已提交但窗口未成功交换，随后匹配画面成功呈现
- **THEN** 前三种状态不能发起拾取或启动手柄。后续可交互画面允许新按下，原位置上一次无资格的按下不会重放

#### Scenario: Allow geometry when an unavailable diagnostic falls back to lighting

- **WHEN** 选中的阴影组未获准入，实际显示匹配的 Direct Lighting，用户先操作解释入口再在未遮挡的模型上单击
- **THEN** 解释入口只消费自己的操作，后一次点击可以拾取。该组随后真正交付诊断画面时，同一位置失去拾取资格

## ADDED Requirements

### Requirement: Operate preview and framing controls in the main viewport

主视口 SHALL 提供可发现的预览选择、返回物理受光、聚焦选择、全场景取景和编辑叠加开关。已有 View Settings 与视口入口 SHALL 共用预览请求和当前资格。窄视口及专注布局仍可访问这些操作、当前选择和不可用原因。进入和退出布局专注 SHALL 保持原相机与文档。仅凭层级选择不触发取景。

操作 SHALL 遵守文本、模态、捕获及文档冻结的既有输入归属。动作失去目标时不得对替代目标执行。仅有异步状态变化时，活动控件的命中位置、展开状态及手势保持稳定。

#### Scenario: Reach framing and recovery without moving panels

- **WHEN** 用户在窄工作区选取实体，进入视口专注并从材质诊断返回受光，再显式聚焦并选择全场景取景
- **THEN** 不用拖面板即可操作。专注只改变布局，两次取景各作用于操作时的有效目标，现有预览入口显示同一请求

#### Scenario: Keep a control activation with its original target

- **WHEN** 用户按住聚焦选择入口，期间状态刷新，或目标退役且同位置显示另一个可用动作
- **THEN** 仅刷新时可在原处完成一次操作。目标退役时原释放不能转交新动作、另一个对象或下方视口
