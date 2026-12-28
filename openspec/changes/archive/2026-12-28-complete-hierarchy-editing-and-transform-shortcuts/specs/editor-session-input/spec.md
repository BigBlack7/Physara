# Spec Delta

## MODIFIED Requirements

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

## ADDED Requirements

### Requirement: Keep hierarchy interactions bound to their original targets

工作区 SHALL 在普通和窄栏布局中保留检索、添加、改名、显隐、拖放和删除入口。可编辑内容为空、无匹配、不可用或被拒时有可辨反馈。控件、草稿与拖动 SHALL 绑定发起时的文档和实际目标，不能用名称、可见行号或释放时的新选择替代。只有明确放到当前合法目标才可重挂。操作搜索框、编辑名称、点击行内动作、拖放及取消的输入不得穿透到下方视口。

改名 SHALL 可通过 Enter 或明确的确认动作提交一次，Esc 或取消放弃。目标或必要前提失效、文档冻结或替换、失焦或暂停 SHALL 结束相应未提交操作。恢复后旧释放、旧确认和同位置替代控件不能产生编辑。无关异步反馈不得重置正在编辑的文字、焦点或当前目标。普通保存进行中允许继续合法编辑，原保存结果只确认其捕获版本。

#### Scenario: Edit a name while the tree updates

- **WHEN** 在窄栏给一个长名称对象改名，期间收到异步反馈，用户输入 W、E、R、F 和 Delete 再确认，另在搜索框执行同类输入并取消
- **THEN** 输入仅交给文本控件。原目标收到一次确认的完整名称，检索没有改变文档，选择和取景未被快捷键改变

#### Scenario: Lose a drop target or a draft while its row is recycled

- **WHEN** 拖动或改名期间，目标因删除后撤销、切换文档、失焦或暂停而失效，列表原位置又显示同名行。另将一行释放在视口或空白区
- **THEN** 旧操作结束，迟到的确认或释放不能写入恢复后的对象或另一文档。没有明确落点的释放不改父级，不发起拾取或导航

#### Scenario: Distinguish an open freeze from a save in progress

- **WHEN** 打开场景冻结原文档时尝试新增、改名、显隐、拖放与删除，另在正常保存捕获快照后提交一次改名
- **THEN** 冻结期间无文档修改，恢复后须重新操作。后一次改名可正常接受且保留未保存提示，直到新版本被保存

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
