# editor-session-input Specification

## Purpose

定义编辑器会话在主窗口中接收输入、管理停靠面板并生成 CPU UI 帧的合同。界定原生宿主、编辑器动作与后续绘制消费者各自可依赖的行为及数据寿命。

## Requirements

### Requirement: Attach the editor to the live native host

编辑器 SHALL 在现有主线程宿主就绪后接入输入，并维持宿主原有的回调关联和窗口所有权。链上受支持的每次原生输入 SHALL 分别送达平台事件发布与 UI 输入消费一次。编辑器 SHALL 在宿主释放窗口前恢复原回调，启动中途失败时也须解除已经完成的接入。

#### Scenario: Deliver one input to both consumers
- **WHEN** 已接入的主窗口在正常活动期间收到一个按键边沿及其独立字符事件
- **THEN** 平台发布保留二者的实际顺序，UI 分别收到各一次，宿主的原生用户数据关联保持有效

#### Scenario: Detach and attach another session
- **WHEN** 编辑器拆除输入适配后宿主仍存活，随后在同一宿主上启动新的编辑器会话
- **THEN** 拆除后平台可以独立继续发布输入，新会话可重新接入且输入只到达当前会话，宿主仍可按原合同退出

### Requirement: Own a dockable workspace and gate unavailable actions

编辑器会话 SHALL 管理主原生窗口内的停靠区、已注册面板的显隐及可空的类型化选择身份。面板 SHALL 可停靠、组合、隐藏和重新显示。面板通过只读领域数据和受限动作入口访问业务状态。主视口的菜单显隐和面板关闭 SHALL 产生同一会话字段的可撤销编辑。Undo 和 Redo SHALL 依据各自可用记录及活动事务状态启用。领域数据或有效选择缺失时，相关操作 SHALL 显示不可用且不产生领域修改。

#### Scenario: Dock and restore a panel in the same workspace
- **WHEN** 用户在主窗口组合面板，随后通过菜单隐藏并重新打开其中一个面板
- **THEN** 面板保持同一逻辑身份，隐藏时跳过其内容构建，重新打开时回到同一工作区，停靠操作只使用主原生窗口

#### Scenario: Open the workspace without domain data
- **WHEN** 会话没有可用场景、视口输出或有效选择
- **THEN** 相关面板明确显示空状态或准备状态，缺少数据的动作不可用，可用的布局操作仍能执行

#### Scenario: Reopen the viewport with undo
- **WHEN** 用户通过视口关闭按钮隐藏主视口，随后撤销该显隐编辑
- **THEN** 会话重新显示同一停靠面板，视口继续使用原 View 身份和逻辑纹理 token

### Requirement: Dispatch each editor trigger to one eligible action owner

编辑器 SHALL 集中解释当前帧的文本、模态、活动 Gizmo、已捕获相机、视口命中及快捷键作用域。文本或模态消费其拥有的输入，活动 Gizmo 优先于已捕获相机，其余业务输入才进入有资格的视口或快捷键作用域。菜单和快捷键 SHALL 通过同一动作身份执行相同的启用规则。提供快捷键的场景文件、删除、Undo 和 Redo 动作 SHALL 使用这一输入归属及启用合同。对于一次性动作，Repeat SHALL NOT 被解释成新的首次按下。快捷键资格 SHALL 按输入顺序及本轮交互状态判断，以免同一按键既作用于文本、相机或其它控件，又触发文档动作。

#### Scenario: Share a panel action between menu and shortcut
- **WHEN** 可用的面板显隐动作分别由菜单和满足作用域的首次按键触发，按键之后还有原生 Repeat
- **THEN** 两种触发使用同一动作和启用条件，各自只应用一次显隐变更，Repeat 不产生额外变更

#### Scenario: Resolve competing input in the current frame
- **WHEN** 当前文本或模态交互、活动 Gizmo 或已捕获的相机与一个视口或快捷键动作竞争同一输入
- **THEN** 只有按当帧优先级有资格的归属消费该业务输入，一次滚轮输入不会分发给多个业务消费者，上一帧的捕获状态不会单独决定结果

#### Scenario: Route an undo or redo trigger through current input ownership
- **WHEN** Undo 或 Redo 由菜单或快捷键触发，且当前帧可能有文本编辑、活动拖拽或原生 Repeat
- **THEN** 有资格的单次触发应用一次可用历史动作，文本占用的按键和重复事件不改变会话历史，活动事务未结束时历史动作不可用

#### Scenario: Keep destructive shortcuts out of text and modal input
- **WHEN** 用户在路径或 Transform 文本框按 Delete，或在未保存确认期间按文件快捷键，之后在有资格的工作区对有效选择按 Delete
- **THEN** 前两种触发由原 UI 交互消费；最后一次按下只发出一次和菜单 Delete 相同的动作，原生 Repeat 不再删除其它实体

### Requirement: Reset editor interaction when input becomes invalid

编辑器 SHALL 在失焦、窗口暂停或当前捕获失效时取消相关交互。批次内发生失焦或进入暂停时，该批次中会导致旧交互继续的键鼠输入和运动量 SHALL 被丢弃，即使批次结束时窗口已经恢复。恢复处理 SHALL 清除停用期间的待处理交互输入，仅由新有效输入发起捕获。相对光标模式的实际状态 SHALL 以宿主的有效观察为准。

#### Scenario: Lose and regain focus in one publication
- **WHEN** 同一输入批次包含失焦、旧捕获的输入及重新获得焦点
- **THEN** 编辑器终止旧捕获，跳过该批次的旧拖拽和快捷键，后续无新触发时保持释放，首份有效位移以新基线开始

#### Scenario: Restore after accumulating input while suspended
- **WHEN** 窗口最小化或像素范围为零，期间仍有回调，之后恢复可渲染
- **THEN** 恢复后的 UI 帧不重放暂停期间的键鼠或字符，业务输入从新批次继续，捕获需要新的有效触发

#### Scenario: Restore a stationary pointer after deferred cursor release
- **WHEN** 同批进入零像素并恢复为可渲染且聚焦，宿主在会话推进后确认将相对模式归还为普通模式
- **THEN** 即使没有新的移动或进入通知，首个有效按钮输入也按归还后当前的逻辑位置命中 UI，跨过失效边沿的发布不触发旧交互

### Requirement: Publish a borrowed CPU UI frame

在继续运行的可渲染轮次，编辑器 SHALL 基于当前输入和布局封存一个 CPU UI 帧。布局和命中 SHALL 使用逻辑坐标，像素裁剪所需比例 SHALL 来自有效的 framebuffer 和逻辑尺寸，内容缩放保持独立。输入事件只在当前发布借用内消费。UI 帧数据只在当前会话的下一次 UI 帧开始或会话退出前有效，跨该边界的消费者 SHALL 先取得所需数据的独立所有权。暂停轮次 SHALL 明确表示没有新 UI 帧。

#### Scenario: Publish a frame using current window metrics
- **WHEN** 可渲染窗口的逻辑尺寸、像素尺寸或内容缩放发生变化，运行继续生成下一份 UI 数据
- **THEN** 面板在当前逻辑空间生成绘制数据，像素比例与本次观察对应，消费者可在本帧读取 `DrawData`

#### Scenario: Consume consecutive editor frames
- **WHEN** 一份 UI 帧已封存并开始下一份 UI 帧，或会话在此之前结束
- **THEN** 上一份借用到期，后续消费只使用新的数据或自己持有的副本

### Requirement: Navigate the main View through its navigation camera

主 View SHALL 支持 Fly、Orbit 和 Pan。可停靠的 View 面板 SHALL 显示当前相机源、操作说明、requested render scale 和最后接受的输出设置及状态。右键按住进入 Fly，鼠标控制朝向，W/A/S/D 控制前后左右，Q/E 沿世界竖轴下降或上升。Alt 加主键按住进入 Orbit，围绕启动时确定的世界锚点调整相机位置及朝向。中键按住进入 Pan，沿相机平面平移并保持朝向。成功捕获后使用宿主观察到的逻辑运动量，持续键位移 SHALL 使用有界帧时间，操作 SHALL 产出有限且满足 View 合同的导航位姿。

导航开始 SHALL 使用当轮有资格的首个按下及其实际逻辑位置，要求该位置命中当前布局中匹配的有效图像。操作 SHALL 依据宿主已生效的相对光标状态开始消费相对运动。捕获期间允许指针越过图像边界，持续操作可等待其自身相机更新的图输出。释放启动按钮 SHALL 正常结束事务，同批中释放后的运动 SHALL 不再推进该位姿。Esc、输入失效、当前视口布局失去使用资格、当前捕获被更高优先级交互取代，或文档及相机目标失效 SHALL 终止捕获，清理输入并归还相对光标；未结束的位姿编辑遵循相同的事务取消合同。重开面板或恢复焦点后需要新的有效按下。

在主 View 的相机来源控件中明确选择含合法 Camera 的实体时，编辑器 SHALL 经 View 请求启用该实体相机。仅在层级中选中、创建或通过视口拾取相机实体不切换取景来源。绑定期间模型的相机投影和世界位姿由 Scene 提供，工作区 SHALL 标出当前来源并停用导航手势。切回导航相机 SHALL 使用该 View 已保存的导航位姿。

#### Scenario: Fly, orbit and pan without editing scene transforms
- **WHEN** 在当前有效导航图像内分别开始三种手势并释放，选中的实体具有可用的世界范围
- **THEN** Fly 随输入转向和移动，Orbit 在手势内围绕同一锚点并保持眼点到锚点的距离，Pan 保持朝向并沿相机平面移动；Scene 的创作字段及静态内容版本保持原值

#### Scenario: End an interrupted camera interaction
- **WHEN** 相对捕获期间视口隐藏或同一输入批次发生失焦与恢复，随后恢复有效布局
- **THEN** 旧手势取消、光标归还，迟到位移和 Release 不推进位姿，原 View 上后续的新 Press 从新基线开始

#### Scenario: Select a scene camera and return to the navigation pose
- **WHEN** 选择一个受父级缩放影响的固定宽高比场景相机，在其图像区尝试导航，再显式切回导航相机
- **THEN** 实体相机按已支持的投影和世界相机轴显示，尝试导航不改变实体或导航位姿，切回后使用原导航位姿准备相机及新图像

#### Scenario: Select a camera row before using it as the view source

- **WHEN** 用户在已有取景相机时添加另一相机，从层级选中它，再通过相机来源控件明确切换
- **THEN** 新建和选中不更换原取景，显式切换才随主 View 请求改变画面。一次撤销来源切换回到原相机，两台相机仍在场景中

### Requirement: Keep the main viewport usable in the default workspace

单主窗口的默认工作区 SHALL 在常规尺寸同时显示左侧 Hierarchy、中央 Viewport 和右侧 Inspector。View Settings 与 Inspector 在右侧切换。底部 SHALL 提供清晰可见的 Assets 入口和可打开的日志与诊断面板，支持收起、拉高或保持展开。默认分区下切换这些页面 SHALL 保留可见且有内容面积的主视口。用户 SHALL 仍能自由拆分、组合、浮动、隐藏和重新打开面板。

空间不足时默认工作区 SHALL 优先收起底区，再让出左栏，保留视口、当前属性、选中对象名及重新打开各区的入口。小窗口 SHALL 仍能打开场景和恢复视口。临时收起 SHALL NOT 覆盖个人停靠或产生文档编辑。布局及命中 SHALL 使用本轮实际窗口度量，改变布局后只有匹配当前图像的有效区域可用于场景交互。

#### Scenario: Edit a light without arranging panels

- **WHEN** 新配置在 1280×720 或有足够空间的最大化窗口打开已有场景，用户切换受光预览、在层级选灯、回到属性改照度，再打开资产及诊断
- **THEN** 全程无需拖动面板，视口保持可见并可交付更新的画面，切换右侧或底部页面不会令主视口失去布局

#### Scenario: Recover space and interaction after a resize

- **WHEN** 选中实体后缩小默认工作区，打开收起的区域，再扩大窗口并在原图位置尝试拾取
- **THEN** 小窗口可辨认目标并找回面板，空间恢复后可继续并排编辑。旧图、留边和被覆盖区域不接受错误命中，匹配新图后点击位置与可见内容一致

### Requirement: Focus the viewport temporarily and reset docking explicitly

编辑器 SHALL 提供可发现的一键专注和退出专注操作，临时让同一主视口使用工作区，保留退出入口。退出专注 SHALL 恢复原停靠和面板显隐，专注期间正常退出程序也 SHALL 保留普通布局供下次启动。专注本身 SHALL NOT 修改主视口显隐历史或原生窗口状态。

显式重置 SHALL 退出专注并按当前可用空间恢复默认分区与缺省显隐，包含已关闭的主视口。主视口显隐的实际改变 SHALL 沿用现有可撤销编辑。单纯布局操作 SHALL 保持 Scene、当前选择、主 View 身份与持久化请求、文档路径和保存状态。布局动作 SHALL 遵守已有输入归属和交互取消规则。

#### Scenario: Toggle focus on a custom layout

- **WHEN** 用户重新停靠面板并关闭一个辅助面板，专注视口，调整窗口大小，再退出专注
- **THEN** 原分组与显隐在当前尺寸下恢复，同一主视口继续工作，专注切换未添加 Undo 记录。若在专注中退出程序，重启恢复普通停靠并按新会话缺省显隐显示

#### Scenario: Restore a hidden viewport without changing the document

- **WHEN** 用户关闭主视口并请求重置，随后对主视口显隐执行 Undo 和 Redo
- **THEN** 重置后主视口在默认中央区域可见，撤销和重做仅重放该显隐变化。场景、选择和未保存判定不变，原生窗口保持用户选择的尺寸和状态

### Requirement: Restore the local workspace docking layout between sessions

已建立工作区布局的交互会话 SHALL 在正常退出时通过本机当前用户的独立设置保存主窗口停靠配置。下一会话 SHALL 在首次绘制工作区前恢复可用的停靠位置、拆分与标签组，唯一的自动升级对象是能可靠识别为未经调整的旧版缺省全叠页布局。文件定位与项目资源根、当前文档和进程工作目录无关。新会话 SHALL 应用面板缺省显隐，使用空选择和空历史，并按产品入口建立空的未命名场景及主 View 缺省请求。当前会话切换、关闭或重新打开场景时 SHALL 保留当前工作区布局。

对仍可用但不能确认来源的布局，编辑器 SHALL 保留用户安排并提供显眼的重置入口。用户在新版主动重组的叠页 SHALL 保持原样。屏幕或客户区变化后，漂出可操作区域的面板 SHALL 可在主窗口内找回，保留其他有效分组。

未取得可用本机布局时 SHALL 采用可继续操作的缺省工作区。失败的布局写入 SHALL 保留已有设置文件。布局读写失败 SHALL 仅影响本机布局恢复，场景文件、文件操作结果及文档的未保存判定按各自合同处理。

#### Scenario: Restore the docking layout while starting a new document session
- **WHEN** 用户改变主窗口内的停靠拆分和面板分组，编辑并保存场景后正常退出，然后从不同的工作目录重新启动编辑器
- **THEN** 同一用户的停靠配置恢复，场景从空的未命名状态启动，选择和历史为空。用户可手动打开保存的场景，重开只恢复文档数据并保留当前布局

#### Scenario: Keep the workspace usable without a local layout
- **WHEN** 编辑器启动时本机布局缺失或不可读取，或者退出时无法保存布局
- **THEN** 工作区仍能以可用的默认或当前布局运行。写入失败时已有设置文件保持原样，已保存场景可用，文档操作仍以实际结果确认

#### Scenario: Upgrade only a recognizable original stacked layout

- **WHEN** 分别读取完整匹配旧缺省的四页叠放配置、保留用户调整痕迹的布局和新版用户主动保存的全叠页
- **THEN** 仅第一份升级为新默认。后两份保留可用的个人安排，无法可靠辨认的有效布局可由用户主动重置

#### Scenario: Recover malformed settings and unreachable panels

- **WHEN** 布局含损坏的停靠关系或缺失定位信息，或原有效浮窗因屏幕变化落在可操作区域外
- **THEN** 可独立恢复的面板继续可用，无有效位置的面板回到可达的默认位置，无法安全恢复的布局回到可操作的默认分区。漂出的面板可找回，无须手工删除配置或改动场景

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

### Requirement: Keep editor controls readable across panel widths

编辑器 SHALL 用中性深灰背景、较亮的面板、分组间距和清楚的字重或明度区分标题、正文、辅助值与禁用内容。青色突出焦点和可交互状态，橙色留给视口选择。键盘焦点、悬停、选中与不可用状态 SHALL 可分辨，警告和错误 SHALL 同时有文字及形状提示。常用操作无需悬停即可发现。

#### Scenario: Adjust a light from the default workspace

- **WHEN** 用户在 1280×720 或有足够空间的最大化窗口打开参考场景，选灯、调整照度、切换 Inspector 与 View Settings，再打开菜单和诊断
- **THEN** 无需拖动面板即可看见视口变化，能辨认当前分组、字段、数值、单位和操作入口。用键盘移动焦点及用鼠标悬停时可辨认各自目标，禁用动作不会被激活

#### Scenario: Read and scroll a narrow panel

- **WHEN** 用户收窄属性栏和底区，在长名称、路径、多轴字段、错误说明和长列表间滚动，再把窗口缩小和恢复
- **THEN** 说明和放不下的操作可折行或分行，输入框及等高列表可滚动或查看完整内容，标签、值和相邻点击区互不遮挡。滚动只作用于有资格的区域，末项可达，小窗口仍能打开场景和恢复视口

### Requirement: Preserve text and focus in existing editor controls

编辑器 SHALL 保持英文界面，已有输入框和过滤框在窄栏及不同缩放下 SHALL 能看清当前编辑位置和匹配结果。显示省略、缺字退路和标签格式 SHALL NOT 改写原始 UTF-8 数据、选择身份或提交的路径。文本、模态和工作区动作保持单次消费。

#### Scenario: Filter similar English paths and messages

- **WHEN** 用户在 Assets 中按英文片段过滤仅后缀不同的模型路径，在 Log 中过滤相应消息，再清空查询
- **THEN** 可辨认当前输入与匹配项的差异，并能查看完整内容。类型或级别限制仍生效，清空后可恢复列表，过滤本身不编辑场景或切换实体选择

#### Scenario: Edit a path without triggering another action

- **WHEN** 用户在文件框输入、粘贴或修正含空格和数字的英文路径，使用编辑键、取消或切换焦点，随后明确另存并重开场景
- **THEN** 光标与可见文字位置一致，按键不会误删实体或触发其它工作区动作，文件操作使用经原有规则校验的原文，原有实体名称和引用能正确恢复

### Requirement: Match workspace scale to current interaction geometry

可渲染主窗口的文字、间距、行高和交互区域 SHALL 随当前内容缩放一起调整。命中使用本轮逻辑坐标，裁剪按独立的帧缓冲比例换算。跨屏、暂停恢复及反复缩放 SHALL NOT 累积放大、重置个人停靠或把旧图映射用于新点击。

#### Scenario: Move between two display scales and return

- **WHEN** 同一窗口从 100% 移至 150% 再移回，用户在各屏点选菜单、相邻列表行、输入框和视口内目标
- **THEN** 字号和控件随屏变化，焦点、插入点、裁剪边缘和可见目标的命中一致，回到相同尺寸和缩放时无累积漂移。菜单覆盖、留边和未匹配的新布局不透传拾取

#### Scenario: Resume with changed framebuffer metrics

- **WHEN** 窗口最小化后在不同缩放下恢复，或帧缓冲比例变化而内容缩放未变
- **THEN** 首个有效界面按新度量布局并裁剪，仅像素比例变化不再次放大逻辑字号或偏移鼠标，已有选择和可用自定义停靠保留

### Requirement: Pair workspace icons with existing actions and targets

编辑器 SHALL 用 `translate`、`rotation`、`scale` 分别标识 Move、Rotate、Scale，用 `light` 标识层级中的灯光实体。`folder`、`file`、`scene` SHALL 分别提示已有资产目录、文件写入和场景打开入口，`panel`、`shortcut`、`info` 分别提示面板入口、快捷键与操作帮助。图标 SHALL 保留英文标签、实际键名、提示、焦点、禁用及选中状态。装饰图形 SHALL NOT 引入新的焦点停靠点、命令或选择身份。

#### Scenario: Switch transform modes on the selected entity

- **WHEN** 用户从层级选灯，依次切换三种变换工具及可用的坐标空间，再清空选择或开始手柄操作
- **THEN** 当前项和选项的图文匹配，空间设置和视口手柄对应原动作。无合格目标或操作锁定时不能经图标绕开启用条件。切换工具本身不编辑实体

#### Scenario: Read and activate a decorated command

- **WHEN** 用户打开资产区和 File、View 菜单，用键盘与鼠标操作带图标的行，并查看导航帮助
- **THEN** 目录、文件、场景、面板、快捷键及帮助可按图文辨认。Ctrl、F11 等仍按实际绑定显示。单次激活只触发原动作一次，勾选、禁用与弹层遮挡保持有效，图形不会伪装成独立操作

#### Scenario: Keep light rows selectable in a narrow hierarchy

- **WHEN** 用户收窄层级，在含同名或相近名称的灯与非灯行之间滚动，展开深层节点并选取末项
- **THEN** 灯标识与真实组件一致，展开箭头和行选择各自可用，文字可辨或可查看完整值，整行点击与详情仍指向同一实体。图标不可用时也保留原操作

### Requirement: Keep existing workspace action entry points consistent

同一工作区动作通过菜单、现有工具栏、底栏或已绑定快捷键触发时，编辑器 SHALL 对同一目标使用一致的操作资格、当前选择和结果反馈。入口 SHALL 保留原英文名称、实际键名、勾选与禁用语义。无资格的操作 SHALL 可查原因，不发出修改。每次有效激活只执行一次，用户独立进行的后续有效操作仍可执行。

#### Scenario: Compare menu and keyboard actions during document work

- **WHEN** 在可编辑场景、打开文档冻结期间及保存进行中，对照 File、Edit 与相应快捷键
- **THEN** 文件操作占用时不能再启动冲突的文件操作。打开冻结期间不能通过另一入口删除或改写场景。保存期间仍可进行合法编辑，更新不被先前保存结果误清。Undo 和 Redo 各自遵循历史及活动事务的资格

#### Scenario: Compare focus, panel and tool controls

- **WHEN** 从 View、底栏及 F11 切换视口专注，从 View 和 Ctrl+Shift+I 切换 Inspector，再对照有无选择及手柄活动时的变换工具
- **THEN** 同一动作的可用性、目标和生效结果对应。退出专注恢复原停靠。底栏切页或收起底区仍与隐藏单个面板可区分。工具选项不能绕过目标或手势限制，切换工具本身不新增场景历史

#### Scenario: Respect input ownership through interruption

- **WHEN** 路径或数值输入、组合输入、模态确认、手柄拖动或相机导航期间收到与工作区动作重合的输入，随后发生重复按键、失焦或暂停再恢复
- **THEN** 事件只归有资格的消费者，未提交的文字不触发命令。失效手势停止，不重放旧输入。关闭弹层的操作不透传给下面的视口，恢复后一次新的合格操作只产生一次意图

### Requirement: Keep interactive targets stationary through asynchronous feedback

在用户未改变窗口、布局、缩放、滚动或目标且控件仍有资格时，仅由异步反馈的出现、消失、长度或严重度变化 SHALL NOT 改变正在操作的字段、菜单项或工具的屏幕位置和命中范围，也不得重置焦点、草稿、插入点、展开状态或活动手势。内容更新 SHALL 保持可查。目标确实失效时 SHALL 安全终止或禁用相关操作，不将输入转交给替补项。

#### Scenario: Change shadow preparation while a popup is open

- **WHEN** 在展开的阴影下拉列表中将指针停在一项上，反复经历等待、成功、带长原因的失败与恢复
- **THEN** 同一项仍在原位置，指针无需移动即可选中预期值一次。当前准备结果仍可查，菜单遮挡区内的点击不触发其它编辑或拾取

#### Scenario: Preserve active input and discard invalid targets

- **WHEN** 在常规或窄布局中编辑字段或拖动控件，同时发生文件、导入、截图或帧状态更新，随后原对象或请求失效
- **THEN** 仅状态更新时仍能在原处继续并按既有规则提交或取消。目标失效后，旧按下、松开或确认不会提交到新对象、新请求或同位置的其他控件

### Requirement: Operate preview and framing controls in the main viewport

主视口 SHALL 提供可发现的预览选择、返回物理受光、聚焦选择、全场景取景和编辑叠加开关。已有 View Settings 与视口入口 SHALL 共用预览请求和当前资格。窄视口及专注布局仍可访问这些操作、当前选择和不可用原因。进入和退出布局专注 SHALL 保持原相机与文档。仅凭层级选择不触发取景。

操作 SHALL 遵守文本、模态、捕获及文档冻结的既有输入归属。动作失去目标时不得对替代目标执行。仅有异步状态变化时，活动控件的命中位置、展开状态及手势保持稳定。

#### Scenario: Reach framing and recovery without moving panels

- **WHEN** 用户在窄工作区选取实体，进入视口专注并从材质诊断返回受光，再显式聚焦并选择全场景取景
- **THEN** 不用拖面板即可操作。专注只改变布局，两次取景各作用于操作时的有效目标，现有预览入口显示同一请求

#### Scenario: Keep a control activation with its original target

- **WHEN** 用户按住聚焦选择入口，期间状态刷新，或目标退役且同位置显示另一个可用动作
- **THEN** 仅刷新时可在原处完成一次操作。目标退役时原释放不能转交新动作、另一个对象或下方视口

### Requirement: Keep hierarchy interactions bound to their original targets

工作区 SHALL 在普通和窄栏布局中保留检索、添加、改名、显隐、拖放和删除入口。可编辑内容为空、无匹配、不可用或被拒时有可辨反馈。控件、草稿与拖动 SHALL 绑定发起时的文档和实际目标，不能用名称、可见行号或释放时的新选择替代。只有明确放到当前合法目标才可重挂。操作搜索框、编辑名称、点击行内动作、拖放及取消的输入不得穿透到下方视口。

改名 SHALL 可通过 Enter 或明确的确认动作提交一次，Esc 或取消放弃。目标或必要前提失效、文档冻结或替换、失焦或暂停 SHALL 结束相应未提交操作。恢复后旧释放、旧确认和同位置替代控件不能产生编辑。无关异步反馈不得重置正在编辑的文字、焦点或当前目标。普通保存进行中允许继续合法编辑，原保存结果只确认其捕获版本。改名后的未保存提示 SHALL 与当前文档的内容判定一致，保留该改名期间的其它修改。

#### Scenario: Edit a name while the tree updates

- **WHEN** 在窄栏给一个长名称对象改名，期间收到异步反馈，用户输入 W、E、R、F 和 Delete 再确认，另在搜索框执行同类输入并取消
- **THEN** 输入仅交给文本控件。原目标收到一次确认的完整名称，检索没有改变文档，选择和取景未被快捷键改变

#### Scenario: Lose a drop target or a draft while its row is recycled

- **WHEN** 拖动或改名期间，目标因删除后撤销、切换文档、失焦或暂停而失效，列表原位置又显示同名行。另将一行释放在视口或空白区
- **THEN** 旧操作结束，迟到的确认或释放不能写入恢复后的对象或另一文档。没有明确落点的释放不改父级，不发起拾取或导航

#### Scenario: Distinguish an open freeze from a save in progress

- **WHEN** 打开场景冻结原文档时尝试新增、改名、显隐、拖放与删除，另在正常保存捕获快照后提交一次改名
- **THEN** 冻结期间无文档修改，恢复后须重新操作。后一次改名可正常接受，保存成功后仍与捕获内容不同的名称保持未保存提示。仅撤销该改名且其它内容均已匹配时提示消失

#### Scenario: Keep a remaining View edit visible after undoing a rename

- **WHEN** 在已保存文档改主 View 曝光再改名，按 Ctrl+Z 撤销改名、再次撤销曝光，再用 Ctrl+Y 重做
- **THEN** 改名撤销后星号仍在，曝光也恢复后才消失。重做后再次出现，文件与活动路径均未改变

### Requirement: Share transform and frame-selection shortcuts with viewport controls

编辑器 SHALL 在可用工作区提供无修饰键的 W、E、R，分别选择 Move、Rotate、Scale，F 执行 Frame Selection。快捷键与视口工具控件 SHALL 对同一有效选择共享动作身份、启用规则、当前状态和失败原因。界面应能查到实际绑定。仅首次按下可触发，重复、释放及带有其它命令修饰键的输入不得触发这些动作。

变换工具 SHALL 保留 World / Local 选择及现有单次拖动事务。仅切换工具和轴空间不建立文档历史。新手势必须匹配实际显示的工具、轴空间、选择和图像，不得借用旧手柄取得新捕获。选中取景相机或含它的祖先时，手柄仍须遵守相机来源限制。F 与显式聚焦一样，在绑定相机时须事先可知会切换到导航，来源和位姿一次提交，无有效目标时不得替换为全景。F11 保留布局专注语义。

快捷键 SHALL 按事件顺序及当前输入归属判断。文本、模态、弹层、层级拖动、活动手柄、相机捕获或输入失效期间，同一输入不得另行切换工具或取景。飞行保留 W 前进和 E 上升。已用于切换工具或文本编辑的同一次 W / E 按住不得再推动相机。按住、捕获交接、恢复和相对光标归还均不得补发一次性动作。

#### Scenario: Change tools and confirm a new handle before dragging

- **WHEN** 在受光图中选择带旋转父级的对象，分别用工具栏和 W、E、R 切换工具，在 World 与 Local 下操作，并在切换后新手柄尚未呈现时尝试按旧手柄
- **THEN** 工具栏显示与实际工具相同，新拖动沿正确空间的轴生效。旧手柄不能取得新捕获。每次有效手势仅产生一条可重放历史，单独切换不增加历史

#### Scenario: Frame the selected object without changing layout focus

- **WHEN** 在绑定场景相机时对同一球体分别使用 F 和 Frame Selection，对照撤销后的画布与相机来源，再按 F11。清空选择后再按 F
- **THEN** 两种聚焦结果和单次撤销一致。F11 只改变布局，空选择时 F 不改相机和历史。重复按键不会额外提交

#### Scenario: Reserve fly keys and avoid delayed tool changes

- **WHEN** 在可导航的窗口里先按住右键再按 W、E，跨越进入与退出相对光标的边界，期间还有 Repeat 和释放。另在 Orbit、Pan 及活动手柄期间尝试 R 和 F
- **THEN** 飞行只按有效捕获更新导航位置，其余手势不被工具或聚焦抢占。结束后仍按住的键不触发动作，下一次新的合格按下可正常执行

#### Scenario: Keep a held tool key from becoming a flight command

- **WHEN** W 或 E 的按下已切换工具，用户保持该键按下并在有效图像内按住右键，进入飞行后再释放并重新按下同一键
- **THEN** 第一次按下只切换一次工具，捕获后无来自该次按住的位移。第二次按下在飞行期间只产生相应导航位移，工具保持原值

#### Scenario: Use the current owner and target for each event in a batch

- **WHEN** 同批依次收到一次合格的工具切换、开始导航的按下和新的工具键，另一次同批先删除选中对象再按 F，或失焦再恢复后交回旧输入
- **THEN** 首次切换只执行一次，导航取得输入后不再切换。删除后的 F 不能使用删除前的选择，失效批次不补发命令或延续捕获

### Requirement: Present the selected object and its current surface in the Inspector

Inspector 的对象页 SHALL 标明所选实体及可辨身份，按实际组件展示本地变换、灯光及模型表面。网格有多个源 Primitive 时 SHALL 能逐个识别和切换，当前编辑的源槽明确。粗糙度、金属度、基色等常用字段无需展开扩展列表，扩展材质和贴图槽按用途分组。没有选择或没有对应组件时 SHALL 不沿用上个对象的操作。

字段名 SHALL 在值之前，单位、颜色域、继承或覆盖状态及适用的重置动作可见。数值宽度适合读写短数，窄栏可分行，分量、路径、错误与操作仍可辨认和命中。切换实体时 SHALL 从标明新对象的位置开始，切换 Primitive 时定位到其标识和常用属性。相同目标不会因普通刷新、编辑回执或无关异步进度反复跳回起点。

#### Scenario: Edit a common value and reach its reset in a narrow panel

- **WHEN** 用户在默认工作区选择有扩展的受光球体，再收窄 Inspector，查看粗糙度、基色各通道、较长的槽名与路径，并重置一个覆盖
- **THEN** 视口仍可见，常用项独立可达，标签、单位、分量、覆盖提示与重置不互相遮挡。扩展和贴图可展开查看完整内容，操作命中对应项

#### Scenario: Change objects or primitives from deep in a material group

- **WHEN** 用户滚至一个 Primitive 的贴图末项，切到另一 Primitive，再依次选择同名的另一实例、灯和空选择
- **THEN** 每次都能直接辨认新目标或空状态，无需从上一对象的滚动深处寻找。灯只提供适用的对象字段，旧槽不能操作。手动滚动后无关回执不改变当前位置或焦点

### Requirement: Confirm an object draft once when moving between fields

对象页 SHALL 允许用 Enter 或在目标仍有效时主动转到另一字段确认合法输入。鼠标点击、键盘移焦及同一向量内换分量均适用。一次确认只交付一次，原字段先结算，新字段从最新接受值开始。重复按键或随后的控件失活 SHALL NOT 重送。仅查看、聚焦、重新排版、滚动或刷新时不得产生编辑。

不完整、超出可表示范围、被截断或被领域拒绝的输入 SHALL 在原字段附近保留可修正的草稿和具体原因，区分草稿与已接受值。用户能在原处修改后重新确认或按 Esc 放弃，无需重选对象。异步失败归属原请求，不能覆盖后续输入。文字、选色和拖动占用的输入 SHALL 不同时触发工作区快捷键、手柄、导航或拾取。

#### Scenario: Switch from roughness to metallic without pressing Enter

- **WHEN** 用户把当前球体的粗糙度从 `0.24` 输入为 `0.85`，直接点击金属度，随后修改金属度并按 Enter，再切走
- **THEN** 粗糙度回看为 `0.85`，金属度为其新值。撤销一次只恢复金属度，再撤销才恢复粗糙度，重做顺序相反

#### Scenario: Move backwards across fields or channels

- **WHEN** 用户在线性颜色的 G 通道输入新值，用 Shift+Tab 转到 R 通道输入另一合法值，期间状态回执更新
- **THEN** 先编辑的分量保留，第二次确认不覆盖它，未编辑分量保持原精度。回执更新不移动操作目标、丢失文字或产生额外确认

#### Scenario: Repair a rejected value at its source

- **WHEN** 用户在数值框输入 `2-3` 后转字段，或在聚光灯上用 Enter 提交不合法的锥角关系，随后就地修正再确认
- **THEN** 错误定位到原字段，拒绝时没有提交有效前缀或改动历史。修正被接受后错误消退，只记录有效改动。输入中使用的删除键或工具键不会同时作用于场景

### Requirement: Retire unfinished object input at its original target

对象页 SHALL 将未确认的文字、拖动、选色、重置及其释放绑定到开始时的文档、存活实体、相关固定源版本、Primitive、槽和字段。Esc、系统失焦、暂停、操作入口消失、文档冻结或替换、切换实体或编辑的 Primitive、目标或字段资格失效时 SHALL 结束受影响的未完成操作。不得把这些中断当作主动转字段。已确认的来源请求按自身的发布条件处理。

输入在同批内失效又恢复时 SHALL 丢弃旧交互。重新出现的同名对象、同位置控件、同一稳定 ID 恢复的实体或重新绑定的模型都不能继承旧输入。目标未变时，普通保存或反馈更新本身不会取消编辑。

#### Scenario: Lose focus during an edit and resume over the same control

- **WHEN** 文字尚未确认或颜色正在拖动时窗口失焦又恢复，或经过零尺寸暂停，随后出现旧 Enter、移动和释放
- **THEN** 未确认的文字没有提交，活动预览按取消处理，恢复后必须重新操作。Esc 取消选色也不触发下方视口的动作

#### Scenario: Retire a field before delayed input arrives

- **WHEN** 贴图路径尚未确认或重置按钮仍按住时，用户通过层级或拾取改选对象，或切换 Primitive、采用新模型版本、删除再撤销或打开另一文档
- **THEN** 新目标不显示旧草稿、错误或活动选色，迟到确认与释放既不启动加载也不更改旧目标或替代目标，原有已完成编辑按自身合同保留或退役

### Requirement: Navigate to one editor for each property scope

默认工作区右侧 SHALL 清楚标明 Object、World、Shot、Render，保持视口可见，一次展示一页。Inspector 提供 Object 和 World，View Settings 提供 Shot 和 Render。Object SHALL 聚焦所选实体及其组件、材质和纹理，不附带环境、介质或主 View 曝光编辑。全局页 SHALL 在没有实体选择时仍服务当前 Scene 或主 View。已有停靠、显隐、重开、专注与自定义拆分能力保持有效。

用户 SHALL 能直接回到当前对象，或从快捷入口定位到同一全局编辑区，即使目标面板已隐藏。跳转只改变工作区展示，不创建第二套可写字段，不重设停靠、选择、取景、文档或历史。异步选择、准备及保存反馈 SHALL NOT 使全局页换页、丢失合法输入或挪动活动控件。

#### Scenario: Move between a light and global settings without arranging panels

- **WHEN** 在默认 1280×720 工作区选中方向灯，依次到 World、Shot、Render，再回到 Object，最后清空选择
- **THEN** 全程可见视口和当前页。灯和主 View 曝光分开，返回对象可直接核对同一灯的名称、身份与照度。空选择时 Object 有明确空状态，三个全局页入口仍可用

#### Scenario: Reveal a hidden destination in a custom workspace

- **WHEN** 用户将两个属性窗口分开停靠，隐藏 View Settings，从 Inspector 前往曝光，又从 Render 的景深说明前往对焦
- **THEN** 原窗口在自己的位置打开并显示同一个 Shot 的相应字段。用户的分组不被重排，重复定位不切换显隐、不提交编辑。原面板菜单和 Ctrl+Shift+I 仍按各自的显隐语义工作

#### Scenario: Keep focus through delayed selection and status changes

- **WHEN** 用户正在 World 输入倍率或在 Shot 输入快门，此前的有效拾取完成，或在窄栏展开阴影菜单后准备状态多次变化
- **THEN** 当前页、焦点、插入点、有效草稿和操作位置保持。选择按其自身规则更新，回到 Object 才查看新的编辑目标。菜单点击只命中原项一次

### Requirement: Gate unavailable operations without discarding valid requests

World、Shot 和 Render SHALL 在字段旁标明作用范围、单位或颜色域，窄栏可读且可操作。缺少必要目标、文档冻结、字段只读或操作本身不受支持时，相关写入 SHALL 停用并给出具体原因，鼠标、键盘及其它入口遵守同一资格。当前模式、投影、依赖或额度只限制画面消费时，仍可编辑已有合同允许的请求并看到未生效原因及恢复途径。

未确认的输入 SHALL 只对开始时的文档、目标与字段有效。切离编辑区、失焦、冻结或资格失效时，不得将旧草稿、按下或释放交给下一页或恢复后的同名目标。已确认的异步请求继续按原目标与操作身份结算。原有对象字段切换与连续手势的提交或取消规则保持有效。

#### Scenario: Disable an impossible write but allow a future image setting

- **WHEN** 正交相机取景时尝试修改导航焦距，请求 Physical 景深与 High SSR，再查看窄栏里的限制说明
- **THEN** 导航焦距只读且可知如何切回导航。两项合法请求都能保留，当前投影不支持的原因可查。切入满足条件的透视画面后，按实际结果更新，无需重填请求

#### Scenario: Retire an old interaction before the target is replaced

- **WHEN** 曝光文字还未确认或阴影选择尚未释放时切页、失焦或开始 Open，随后恢复或换入另一份同名文档并收到旧确认
- **THEN** 失效输入不改任何请求、历史或保存状态。冻结时有说明，恢复后重新发起的合法操作只生效一次，已确认的旧文档操作不能污染新文档

### Requirement: Choose and identify the active project in the workspace

可见交互工作区 SHALL 提供 `File > Open Project` 目录选择入口。用户可选含 `Assets` 的项目或直接选中其 `Assets`，无需键入路径。工作区 SHALL 能查看当前实际项目根的完整路径，与待选目标、场景相对路径及错误信息明确区分。含空格和中文的合法路径使用原值，显示缩略或缺字退路不得改变选择结果。

选择操作 SHALL 遵守模态、输入归属和文件操作互斥规则。取消选择、选择同一已确认项目或候选被拒不得重置当前文档。失败时用户能看到原因并重试。完成、失焦或取消后，选择器中的输入不得触发底层快捷键、拾取或拖动。切换成功 SHALL 保留窗口、后端与用户停靠布局。

#### Scenario: Select the Assets folder and recognize the resulting project

- **WHEN** 用户从菜单直接选择另一项目的 `Assets`，两项目末级目录同名，父路径包含空格、中文或较长的共同前缀
- **THEN** 界面能完整辨认实际生效的父目录。根与该项目的空文档一起出现。再次选择同一项目本身保留当前文档、选择和历史

#### Scenario: Cancel or reject a folder choice without leaking input

- **WHEN** 用户在原文档有选择和未保存修改时取消目录选择，随后选择无效目录，再次打开选择器
- **THEN** 原项目和编辑状态仍可用，未产生文件写入、意外命令或视口点击。无效选择有可区分的原因，重试不需要重启

### Requirement: Reopen recent projects and their own recent scenes

工作区 SHALL 为当前用户保留有界的最近项目及各项目的最近场景入口，跨进程可用。项目只在成功进入后登记，场景只在该项目实际打开或成功保存后登记。最近项目须经同一项目切换确认，最近场景只从其所属的当前项目按现有打开流程恢复，使用同一未保存保护和资产校验。记录不得成为自动启动或缺文件时的替代来源。

用户 SHALL 能移除失效的记录而不删除项目或场景。记录不可读、损坏或不可写时 SHALL 保留既有项目与文档结果，提供可辨的提示或空列表，不以项目、程序或当前目录代写个人设置。记录读写独立于停靠布局和截图，浏览缓存不得写入素材目录。

#### Scenario: Reopen two projects containing the same scene name

- **WHEN** 用户在甲、乙分别打开同一相对路径下的不同场景，重启后先从最近项目进入甲，再从甲的最近场景进入作品
- **THEN** 冷启动仍按显式或默认根开始。进入甲时先显示空文档，场景入口只展示甲的记录，重开后内容和来源均属于甲。乙的同名记录仍归乙

#### Scenario: Remove a stale shortcut and keep editing with unavailable settings

- **WHEN** 记录中的目录或场景失效，用户尝试重开并移除该项。另一次会话中个人记录损坏或写入失败
- **THEN** 失效项有可定位的失败原因，可单独移除，其他文件和活动文档不受影响。记录故障不阻止正常选项目、打开或保存，不撤销已成功的操作

### Requirement: Choose a project scene through the shared Open Scene action

`File > Open Scene` 与 Ctrl+O SHALL 进入同一场景选择界面。即使 Assets 被隐藏、折叠或正筛选其它类型，用户仍能在当前项目中查找、选择并确认场景，不必填写路径或先展开底区。选择界面 SHALL 和 Assets 使用同一目录快照、场景范围、路径匹配和刷新结果。若 Assets 正浏览有效的场景子目录则从该处进入，否则从项目的 Scenes 开始。用户能返回场景根。取消选择不得改变原浏览上下文、文档或最近记录。

Assets 和选择界面 SHALL 允许单击选择场景、双击同一场景打开，或在已明确聚焦的场景条目上以 Enter 确认。选择界面还提供可见的 Open 操作。单击、仅有一条结果、输入搜索文字或切换显示方式不得发起打开。目录的激活只做导航，模型、纹理与环境保留各自操作。所有场景入口 SHALL 遵守 Open 的操作资格、未保存保护和反馈，一次激活最多提交一次。无资格时能查明原因。

#### Scenario: Open from the menu or keyboard with Assets unavailable on screen

- **WHEN** 用户收起底区后用 File 打开场景选择器，取消，再从模型筛选状态按 Ctrl+O。另一次从已进入的场景子目录调用这两个入口
- **THEN** 两个入口按同一规则显示当前项目的场景，提供相同的导航、搜索和刷新结果。尚无快照时会启动扫描，完成后可直接选取目标。取消不破坏原过滤、停靠或选中项

#### Scenario: Activate a scene once without typing a path

- **WHEN** 分别在列表和网格单击文件夹、双击目标场景，另在场景选择界面选中目标后按住 Enter 或点击 Open
- **THEN** 文件夹不产生文档请求。每次合格的场景激活只打开所选来源一次或进入一次未保存确认。第二次点击与按键重复均不额外提交，也不替用户批准新弹层的默认选项

#### Scenario: Preserve the available action when a scene scan is incomplete

- **WHEN** 目录尚未就绪、为空、刷新失败或被截断，用户尝试查找场景
- **THEN** 用户能区分等待、没有匹配项和不完整结果，可取消、刷新或使用原有项目相对路径入口。已列出的合法目标可重新核验，不能将旧选择或其它项目中的同名文件当作缺省目标

### Requirement: Keep browser and scene chooser input with its current owner

搜索和路径编辑、模态、活动手柄、相机捕获与文件占用 SHALL 遵守当前工作区的输入优先级与禁用规则。编辑搜索文字的 Enter 不得打开搜索结果，路径编辑只可确认其明确的路径目标。取消、失焦、隐藏、文档换代、切换项目或目标重排后，旧激活不得重放。关闭弹层的输入 SHALL NOT 穿透到底层工作区或视口。

#### Scenario: Interrupt a gesture or consume a key in text

- **WHEN** 在搜索框中按 Enter、Delete 或 Ctrl+O，取消选择器或在一次点击中途失焦，恢复后再对另一行发出新操作
- **THEN** 输入框不启动文档动作或删除实体，旧输入不触发拾取、拖动、打开或卸载。新操作仅作用于新目标

#### Scenario: Hold Open until a file operation finishes

- **WHEN** 文件槽占用期间尝试用菜单、快捷键和场景条目打开，等原操作结束后才松开。另在导航、活动手柄或未保存弹层占用时触发
- **THEN** 原工作按自身状态结束，无冲突打开或延迟激活。恢复可用后一次新的合格操作只提交一个目标

### Requirement: Route project asset gestures to one current destination

工作区 SHALL 让一次双击、拖放、菜单或选择器确认只归属一个合格动作。拖动从实际按下的条目开始，允许直接拖动尚未单击选中的资源。来源 SHALL 绑定当前项目、活动文档、原路径、类型、适用的源 scene 和有效结果，目标须在当时可操作且未被遮挡。拖动时 SHALL 明示资源及可接收目标或拒因。视口点选放置与拖放使用实际确认事件的位置，不能顺带拾取、拖手柄、导航、移动层级或激活脚下控件。

文本、模态、相机捕获、活动手柄及冻结遵守原优先级。选择器须支持显式确认和取消。Esc、失焦、暂停、来源被过滤、视图或目标被替换、项目或文档失效时 SHALL 退役受影响的未完成交互。同批恢复、目标重排或异步反馈不得使旧输入命中替补项或将取消变成确认。已确认请求按原操作与目标结算，过滤、普通切页不撤销其资格。失效、取消或拒绝不提交领域修改，不改变场景选择、取景或历史。

#### Scenario: Drag an unselected row over competing controls

- **WHEN** 选中 A 后直接从 B 拖到合格视口或属性目标，再在被浮窗盖住的目标、错误类型、层级拖动和相机捕获期间尝试相同操作
- **THEN** 合格手势只交付 B 一次，无额外双击、实体拾取、变换或改父级。被占用或不匹配时没有领域请求，可核对原因

#### Scenario: Keep a release with its original target

- **WHEN** 拖动或等待确认时过滤、重排、换源 scene、改选 Primitive、隐藏目标或切换文档，或者失焦后同批恢复再松开
- **THEN** 旧输入不产生请求。原处出现同名项或相同稳定 ID 也不继承手势。仅滚出可见区不视作来源删除，重新明确发起的合格动作可用

#### Scenario: Keep cancellation and confirmation separate

- **WHEN** 在选择器搜索时按 Enter，按住取消时列表或落点就绪，或在视口点选模式按 Esc 后释放鼠标
- **THEN** 文本输入未提交资源，取消入口保持可用，旧按下与释放不能交给确认、视口或底层工作区。新的一次明确确认才产生一次动作

### Requirement: Name a scene in an existing project directory

在未命名文档上使用 `File > Save Scene`、Ctrl+S 或未保存提示中的保存，以及对任一文档使用 `File > Save Scene As`、Ctrl+Shift+S，工作区 SHALL 提供同一命名方式。用户可在当前项目 `Assets/Scenes` 及其已观察到的合法子目录中选择已有目录，包括空目录，只填作品名即可。即使 Assets 收起或筛选其它类型，仍可选目录。已有路径的普通保存 SHALL 直接使用该路径。

工作区 SHALL 在确认前展示实际项目根与完整目标路径。作品名是单个非空文件名。名称框缺少 `.scene.json` 时自动补全一次，已有规范后缀时保留，仅后缀大小写不符时提示修正，反复预览和重试不得重复追加。空主名、路径分隔符、非法组件或不能原样提交的名称 SHALL 明确拒绝。工作区 SHALL 保留手输或粘贴完整 UTF-8 项目相对路径的入口，按既有场景路径规则校验。两种输入方式只提交当前明确确认的目标。

目录正在加载、缺失、不可读或枚举不完整时 SHALL 能辨认状态并重试。刷新不得将原选择改投同名目录或上级目录。缺少目录不得自动创建或改写到其它位置。只浏览或取消不改变文档、历史、最近记录及 Assets 的浏览位置。

#### Scenario: Save a new work by name and update it in place

- **WHEN** 用户收起 Assets 后首次按 Ctrl+S，选中空子目录，输入 `布光 01` 并按 Enter，成功后再编辑并按 Ctrl+S
- **THEN** 首次确认前可核对所选项目下该目录的 `布光 01.scene.json`，无需手输目录或后缀。第二次原位更新同一文件，不再要求命名或确认另存覆盖。重开恢复第二次保存的编辑

#### Scenario: Keep the exact target across naming modes

- **WHEN** 用户分别通过菜单和 Ctrl+Shift+S 另存，在同名子目录间切换，输入 `Lamp ### 2.scene.json`，再切换到完整项目相对路径方式并确认另一合法目标
- **THEN** 两入口能核对相同的完整预览，特殊字符不改变文件名，已有后缀不重复。只有最终所选方式对应的目标收到保存，不误写同名目录或原文档

#### Scenario: Handle missing or incomplete directory choices

- **WHEN** 场景目录缺失、不可读取、结果截断或选中后刷新发现目录已经消失
- **THEN** 用户能看到原因或范围，可刷新、改选或显式输入合法路径。未确认其它目标前不改投、不建目录。取消后仍能在原浏览上下文继续工作

### Requirement: Correct a failed scene save in the original draft

命名步骤 SHALL 支持明确的保存按钮和输入完成后的 Enter。一次激活最多提交当前步骤一次。与文本组合、重复按键、失焦或弹层切换有关的输入不得批准后续覆盖、放弃修改、触发底层快捷键或操作视口。发现已有目标时 SHALL 显示完整目标并提供独立的覆盖确认、返回改名和取消途径。

输入或准入被拒时 SHALL 在原处显示原因并保留目录、名称或路径原文。受理后 SHALL 允许继续编辑、查看进度并在可取消时取消原操作。若写入失败且项目与文档仍匹配，工作区 SHALL 让用户在原命名步骤直接修改原草稿，看到对应目标、原因及待继续的动作，无须重新操作原入口或重填。普通保存失败时可重试或改为另存。重试须重新确认当前有效决定，过期回执不得抢占其它输入或恢复旧授权。

#### Scenario: Correct invalid input without losing the selected folder

- **WHEN** 用户在场景子目录先提交空名称、仅 `.scene.json` 或含路径分隔符的作品名，随后在同一位置修正名称并确认
- **THEN** 错误可见，所选目录和原输入仍可编辑，原文件、路径和修改状态不变。修正后只保存一次且后缀正确

#### Scenario: Return to the same draft after a write failure

- **WHEN** 另存已受理后遇到拒写或依赖丢失，用户在等待中继续编辑，修复条件或改选可用目标后重试
- **THEN** 工作区区分当前文件和失败目标，保留完整草稿和新编辑。用户能直接修正并重新确认，成功文件包含重试时捕获的内容。旧失败通知不能覆盖新结果

#### Scenario: Do not carry an activation into a destructive choice

- **WHEN** 用户按住 Enter 提交同名作品、双击提交按钮，或在确认期间失焦、换版再恢复
- **THEN** 原输入不能触发覆盖或放弃。返回改名保留原文，取消不写入。必须重新作出对应当前目标的决定，操作不穿透到工作区
