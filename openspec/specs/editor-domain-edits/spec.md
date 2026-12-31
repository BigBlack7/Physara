# editor-domain-edits Specification

## Purpose

规定编辑器会话如何把控件和快捷键产生的领域意图应用到实际 View 和工作区状态，并定义连续编辑、撤销重做、失败及会话结束时可观察的行为。

## Requirements

### Requirement: Apply field-level editor commands at a frame boundary

编辑器会话 SHALL 在封存 CPU UI 后、视口准备和录制前应用当前批次的有效编辑。View SHALL 持有主视口请求渲染比例及持久化相机请求，Scene SHALL 持有实体、层级及实例创作值，EditorSession SHALL 持有主视口显隐状态、选择和会话编辑历史。面板 SHALL 读取相应 owner 的快照并提交字段级意图。应用入口 SHALL 校验目标身份和字段值。渲染比例 SHALL 为 `[0.5, 1.0]` 内的有限值，初始请求为 `1.0`，主视口初始可见。用户发起的离散编辑实际改变字段时 SHALL 形成一条历史。Open 冻结期间 SHALL 拒绝文档字段的新编辑和相应重放，仍处理非文档动作。CPU UI 在槽忙时仍可推进，已经封存并进入录制的工作只消费属于自己的准备结果。

#### Scenario: Apply edits to separate owners
- **WHEN** 用户改变主 View 比例，或通过工作区动作改变主视口显隐
- **THEN** 相应 owner 在帧边界接收字段变化，后续快照反映新的请求比例或显隐状态，两个字段及窗口原生设置各自独立

#### Scenario: Reject an invalid or expired edit
- **WHEN** 编辑目标属于失效 View、Scene 或会话，或比例为非有限值或越界值
- **THEN** 应用入口返回有界拒绝原因，已接受的请求、有效输出和撤销重做历史保持有效

#### Scenario: Retire selection and camera references with a deleted entity
- **WHEN** 一项有效 Scene 事务删除当前选中的实体或主 View 引用的相机
- **THEN** 当前选择与旧运行期请求身份失效，受影响主 View 同一编辑边界回到导航相机，场景快照与 View 请求保持可一起保存

### Requirement: Coalesce one continuous viewport edit

一次渲染比例拖拽或导航位姿手势 SHALL 从同一目标和字段的首个原值开始。Inspector 的本地 Transform 手势和主视口 Gizmo 拖拽 SHALL 遵循同一事务协议。每次有效的 CPU 帧边界 SHALL 应用该帧最后一个合法预览值。正常结束 SHALL 在末值与原值不同的情况下形成一条可撤销记录。取消 SHALL 通过同一字段入口恢复原值并结束本次事务。目标已退役时 SHALL 结束事务且不得向新目标写入首值。会话 SHALL 在一次活动事务结束前暂停历史重放。同一事务修改的字段之外的独立值 SHALL 保持有效。

Gizmo SHALL 在同一 Scene 和运行期实体代上连续预览。正常释放使用最后接受的本地值。保存、脏标记、受影响的世界变换及静态内容版本 SHALL 沿 Scene 已有事务合同响应实际值变化。仅改变工具、轴空间或选择时 SHALL 只更新相应会话状态。

#### Scenario: Preview several values and finish once
- **WHEN** 用户在同一滑块上完成跨数帧的拖拽，中间给出多个比例
- **THEN** owner 收到各有效帧最后的比例，释放后一次 Undo 恢复拖拽前的请求，一次 Redo 恢复最终请求

#### Scenario: Cancel an interrupted edit
- **WHEN** 活动拖拽收到取消输入，或输入失效边沿使活动交互终止
- **THEN** 该事务恢复首个请求值并丢弃未提交记录，迟到的拖拽或释放事件无法再次应用旧编辑，既有撤销重做记录保持有效

#### Scenario: Complete an edit with no net change
- **WHEN** 用户结束拖拽时比例已回到开始时的值，或离散操作提交当前值
- **THEN** 历史条数和可重做分支保持原状

#### Scenario: Commit an Inspector value when switching controls
- **WHEN** 用户在 Inspector 的一个轴输入有效数值，点击另一个字段或同一向量的另一轴，并修改该新控件
- **THEN** 旧控件的末值先完成提交，新手势从已接受的状态开始，两次有净变化的编辑按各自完成顺序撤销和重做

#### Scenario: Replay a completed navigation gesture
- **WHEN** 一次已捕获的导航手势连续更新主 View 位姿并正常结束，随后执行 Undo 和 Redo
- **THEN** 一条历史通过 View 请求分别恢复起始和最终位姿，Scene 文档和静态内容版本保持原值，变化由 View 的相机及持久化 revision 表达

#### Scenario: Replay a gizmo drag with a rejected final sample

- **WHEN** 同一拖拽在多次 CPU 帧边界应用合法变换，中途暂缺可用绘制槽，最后一个预览被拒绝，随后用户正常释放
- **THEN** 手势在可交互期间仍逐帧结算，释放使用最后接受值，只增加一个有净变化的历史条目。Undo/Redo 通过 Scene 分别恢复首值和该末值，静态内容改变按现有规则影响历史

#### Scenario: Retire an interrupted gizmo without writing to a replacement

- **WHEN** 拖拽开始后选择、目标或文档生命周期改变，随后收到旧目标的拖动与释放
- **THEN** 对仍有效的原目标按取消合同恢复首值。被删除或替换的目标只退役手势，迟到事件不能编辑新选择或复用槽中的实体，也不形成历史条目

### Requirement: Replay completed edits with undo and redo

会话 SHALL 在有界历史中按完成顺序保存实际编辑及其可重放的原值和末值。Undo 和 Redo SHALL 通过原字段或 Scene 领域事务入口重放，并在该请求被 owner 接受后移动历史记录。恢复实体时 SHALL 重建运行期身份，通过稳定 ID 复原本条记录负责的领域引用，包括受该事务影响的主 View 相机请求。新完成的有效编辑 SHALL 清除被分叉的 Redo 记录。成功切换或关闭文档 SHALL 退役旧编辑历史及选择，保留会话实际布局。输出准备结果和窗口原生设置 SHALL 各自管理其状态。

#### Scenario: Undo and redo an interleaved sequence
- **WHEN** 比例和主视口显隐分别完成有效编辑，用户连续执行 Undo 再执行 Redo
- **THEN** 两个 owner 按反序撤销和原序重做，每次仅修改对应字段，视口有效输出继续按当前比例请求的实际准备和接受结果发布

#### Scenario: Replace the redo branch with a new edit
- **WHEN** Undo 后存在可重做记录，用户完成另一项实际改变字段的编辑
- **THEN** 新编辑成为最新可撤销记录，原分支的 Redo 不再可用

#### Scenario: Replay a scene edit after restoring its target
- **WHEN** 实体被编辑后删除，用户撤销删除再撤销该字段编辑，然后依次重做
- **THEN** 恢复的实体取得新 handle，历史在同一文档按稳定 ID 通过相同领域入口应用，删除和对应相机引用处理随重放保持一致

#### Scenario: Expire the previous document's edit history
- **WHEN** 编辑记录、选择或旧文档请求仍存在，另一文档成功打开或新建，或者当前文档成功关闭后重新打开
- **THEN** 旧记录与身份无法作用于新文档，即使新文档恰好含同名或同 ID 实体，当前工作区布局保持原状

### Requirement: Retire editor edits on session shutdown

结束会话 SHALL 停止产生和消费该会话的编辑意图，并丢弃未完成事务、未消费请求及会话历史。新会话 SHALL 建立独立的编辑状态。已经提交的图形工作继续由其原票据和依赖保活合同管理。

#### Scenario: Close a session during an unfinished edit
- **WHEN** 关闭意图或有界运行结束发生在事务未提交时，随后建立另一编辑器会话
- **THEN** 关闭后无旧会话编辑或原生请求被应用，重新接入后的 Undo 和 Redo 从空历史开始，旧输入不能命中新会话的动作

### Requirement: Select and edit entities in the active hierarchy

层级树 SHALL 展示活动 Scene 已提交的父子关系，并以独立于显示名称的身份区分每一行。选择一行 SHALL 解析为当前 Scene 的存活实体。Transform Inspector SHALL 读取和编辑选中实体的本地平移、旋转及有符号缩放。编辑 SHALL 通过 Scene 事务更新指定的本地字段，保留其它创作值，并按当前父变换传播世界数据。拒绝输入 SHALL 显示原因并保留最近接受的字段值。Inspector 的连续操作 SHALL 遵循视口字段编辑的单次手势、取消及撤销重做合同。

层级中的删除入口、Edit 菜单和 Delete 键 SHALL 对当前有效选择执行同一子树删除，遵守相同的启用规则和输入归属。删除范围 SHALL 包含被删实例根关联的已移出源节点及其后代，不因过滤、折叠或隐藏而漏删，也不得波及仅因同名或同源而相似的另一实例。成功后 SHALL 在同一编辑边界更新层级并退役无效的选择和相机引用。Undo 和 Redo SHALL 通过现有领域事务恢复与删除相应场景记录。恢复实体后的选择 SHALL 由一次新的有效选择意图建立。

#### Scenario: Inspect either of two equally named entities
- **WHEN** 两个实体显示名称相同，其中一个位于父实体下，用户通过层级树依次选择它们
- **THEN** 每次 Inspector 显示相应实体的本地字段，选择不推进文档或渲染内容版本

#### Scenario: Edit and replay a transform under a scaled parent
- **WHEN** 用户连续拖动带非均匀负缩放父级下的子实体局部轴，随后执行 Undo 和 Redo
- **THEN** 父实体和子实体其他本地字段保持原值，世界变换和可见几何随有效预览及每次重放改变，一次 Undo 恢复开始值，一次 Redo 恢复末值

#### Scenario: Delete the selection and retire references
- **WHEN** 用户通过删除动作移除当前选择的子树，其中包括主 View 使用的场景相机，随后撤销并重做
- **THEN** 删除时 Inspector 清空且 View 回退到自己的导航位姿；撤销恢复实体及相机引用并使用新的运行期实体身份，选择保持空；重做再次移除相应实体和引用

#### Scenario: Delete a filtered instance with an external source branch

- **WHEN** 同一模型有两个实例，第一个实例的源节点已重挂到实例外并带有相机子节点。该相机正在取景，用户从只显示部分树的层级删除第一个实例根
- **THEN** 原实例、移出分支及其后代同时退役，另一个实例和外部父级保留，主 View 使用原导航位姿。一次撤销恢复原稳定身份、重挂关系及相机引用，旧选择和旧输入仍失效。重做后可保存并重开删除结果

### Requirement: Instantiate models from an eligible editor import

工作区 SHALL 从资源根下的 `Assets/Models` 接受只读 glTF/GLB 路径与可选的源 scene 下标，通过共享资产服务请求模型。会话 SHALL 至多持有一个待实例化的导入意图，提交时同时核对操作、活动 Scene 和准确的资产请求身份。只有匹配的已发布 CPU 版本且文档可编辑时，才 SHALL 在可提交的编辑边界原子创建一棵独立实例子树，作为一笔可撤销编辑。模型导入 SHALL 显示正在加载、CPU 就绪待提交、已实例化、失败或取消的实际进度与可用诊断。已实例化状态 SHALL 与视口的 GPU 等待、拒绝和实际输出确认独立。

取消导入、已接受的 New/Open/Close Scene 或会话终止 SHALL 撤销该导入意图的实例发布资格，保留其它消费者的共享资产请求。准入失败、模型加载失败、请求代失效或实例化失败 SHALL 显示有界原因，活动 Scene 和历史保持有效。正常再次导入同一源可复用不可变记录并创建新的独立实例。

双击、拖放、选择器和原导入操作 SHALL 使用同一实例化规则。活动项目和文档、对应源 scene、来源版本、已确认位置及操作须保持有效。创建成功后 SHALL 报告实例名称和可定位的根，能展开并编辑源子节点。没有更新选择意图时会话须选中新根，层级、对象属性、名称和合格的变换手柄指向同一个根。旧拾取、旧手柄和同名实体不得改变这一结果。加载期间的新选择、显式清空、重选同项或新拾取优先于自动选择，不影响其它条件仍满足的实例提交。用户可随即对新根显式聚焦，不自动切相机、切全局属性页或添加取景历史。

#### Scenario: Import a project model into the active scene
- **WHEN** 用户导入一个有效模型，CPU 记录发布后正有一项尚未结束的领域手势
- **THEN** 会话显示 CPU 就绪且等待实例化，手势结束后的有效编辑边界只提交一棵完整实例，导入报告可查看，一次 Undo 移除该实例，视口颜色仍须经自己的接受回执确认

#### Scenario: Reuse the same asset for two imports
- **WHEN** 用户完成一次导入后，再明确导入同一路径和源 scene
- **THEN** 两次各创建独立实体和各自的历史，选中并修改其中一个实例的创作值只改变该实例

#### Scenario: Discard a cancelled or superseded import
- **WHEN** 用户取消一个待实例化导入或已接受 New/Open/Close Scene，之后原模型的 CPU 结果仍到达
- **THEN** 原请求无法向任何活动文档添加实例或历史，其它使用同一资产请求的消费者仍可按原合同取得结果

#### Scenario: Report a rejected model without a partial instance
- **WHEN** 导入路径越界、模型无法加载，或该请求因其它资产操作推进源代而失效
- **THEN** 导入显示对应的失败原因，已有实体和选择保持有效，失败请求留下的旧 CPU 版本不能成为本次实例

#### Scenario: Rotate the new instance after selecting a light

- **WHEN** 先选中灯，另有更早的拾取尚未返回，在灯附近放置模型，随后旧命中或背景到达，再操作已显示的旋转手柄
- **THEN** 层级、Object 和手柄均指向新根，旋转仅改变该实例。撤销旋转后再撤销一次移除完整实例，灯保持原值。重做不复活旧手柄

#### Scenario: Respect a later selection while loading

- **WHEN** 加载期间另选实体、重选原灯、清空或发起更新的合格拾取，模型随后在视野外提交
- **THEN** 实例仅增加一次，完成反馈可以定位它，自动选择不覆盖更新的意图。新拾取仍按自身资格结算。显式选中新根后可用 F 聚焦整个子树，取景净变化独立可撤销

#### Scenario: Keep accepted placement separate from browsing

- **WHEN** 已接受模型导入后仅清空搜索或收起 Assets，另一次在提交前完整刷新确认来源缺失，或成功切换至同名项目
- **THEN** 仅改变浏览状态的导入仍按原来源与位置完成。缺失和换根的旧导入均不提交，不改选择或历史

### Requirement: Edit physical camera fields through the main View transaction

View Settings 的 Shot 页 SHALL 集中提供主 View 的取景来源、光圈 f 数、快门（秒）、ISO、曝光补偿（EV）、传感器高度、导航焦距与对焦距离输入。Inspector 的曝光入口 SHALL 定位到同一 Shot 编辑区。主 View 只有这一组可写曝光字段，所有入口共用同一请求、字段事务和历史。Shot SHALL 显示当前 EV100、请求预曝光与最后正常接受的场景曝光。切页不得带入退役文档的输入草稿。

当前来源 SHALL 标明导航或可辨认的场景相机及投影类型。传感器高度和焦距 SHALL 以毫米显示和编辑，对焦距离 SHALL 以米显示和编辑。场景透视 Camera SHALL 可读回源垂直 FOV（度）与按传感器推得的有效焦距，导航焦距输入只在导航相机生效。正交 Camera SHALL 展示其投影类型并继续允许 View 曝光设置。

编辑器 SHALL 在已有编辑边界向当前 Scene/View 所属的 View 事务提交相应字段。成功的有净变化提交 SHALL 形成一条可撤销重做的记录。冻结、目标过期或非法输入 SHALL 通过现有诊断报告原因，保留此前接受的请求和历史。

#### Scenario: Edit, undo and redo physical camera controls

- **WHEN** 用户在主 View 中提交新的镜头或曝光值，随后执行 Undo 和 Redo
- **THEN** View 请求和对应的派生值随每次成功重放恢复，保存状态记录主 View 的请求变化，活动 Scene 的创作参数和其他 View 各自保持原值

#### Scenario: Keep accepted controls after a rejected physical camera edit

- **WHEN** 用户提交零快门，或打开场景文件期间尝试提交物理相机文档编辑
- **THEN** 会话报告拒绝原因，已接受参数、最后成功渲染值和 Undo/Redo 记录保持有效

#### Scenario: Share exposure across both main View entry points

- **WHEN** 选灯后从 Inspector 跳到 Shot，提交 +1 EV，改选另一个实体，再从 View Settings 查看并撤销
- **THEN** 两条路径定位同一组字段，预曝光请求翻倍，最后正常接受的值独立确认。一次撤销恢复原请求。选择不修改曝光、灯或 glTF 相机参数

#### Scenario: Distinguish the selected camera from the active lens

- **WHEN** 用正交相机取景，在层级选中另一台同名透视相机，再在 Shot 明确启用它并切回导航
- **THEN** 选择本身不切镜头。正交时可改曝光，透视场景相机显示源视角及换算的焦距，二者均不能编辑导航焦距并给出原因。回到导航后原位姿及焦距仍可用

### Requirement: Edit surface fields on the selected model instance

Inspector SHALL 按选中实体的固定源版本列出可编辑的源 Primitive 槽，并区分继承值与实例覆盖。编辑 SHALL 支持线性 base color RGBA、metallic、roughness、normal scale、occlusion strength、线性 emissive 和 emissive strength，以及当前表面 profile 的 alpha 和 double-sided 字段。对于使用 metallic-roughness 的 Primitive，Inspector SHALL 提供 IOR、specular 强度和线性 RGB 颜色，以及 specular 强度与颜色槽。每个被支持的纹理槽 SHALL 可选用 `Assets/Textures` 下的项目图像并编辑适用的 sampler、已有 UV 集和 UV 变换，色彩和通道解释 SHALL 由槽用途决定。Inspector SHALL 允许清除单个材质字段或纹理槽的覆盖并显示继承后的有效值。已导入材质的预览限制 SHALL 与可创作字段分开显示。

离散提交、清除、Undo 和 Redo SHALL 通过同一 Scene 编辑边界更新目标实例的稀疏覆盖。请求 SHALL 绑定文档、实体代、固定模型版本及源 Primitive 和字段或纹理槽。其它字段、其它实例与共享 glTF/GLB SHALL 保持原值。字段或采样组合无效时 SHALL 报告被拒绝的目标及原因。

从源 glTF 继承 IOR=0 的材质 SHALL 显示兼容模式，其源 IOR 字段为只读，specular 强度、颜色和纹理可按标准编辑。普通实例 IOR 覆盖 SHALL 使用有限可表示的 `ior >= 1`。声明或编辑扩展字段之后，界面 SHALL 可辨认继承或覆盖、当前准备状态及最后正常接受的着色结果。改变有效材质的编辑 SHALL 沿静态内容版本合同使相关 View 的不兼容历史失效。

Inspector SHALL 为当前 lit metallic-roughness 实例提供 clearcoat 强度、感知粗糙度和独立清漆 normal scale，以及强度、粗糙度、清漆法线三个槽的继承值和稀疏编辑。提交、清除和恢复 SHALL 使用同一个有效材质校验，按目标 Primitive 检查槽用途、UV、切线空间、因子与材质组合。清漆与基底法线的字段和纹理 SHALL 可独立编辑。已声明或覆盖的清漆 SHALL 在 Inspector 中显示对应实际准备状态及最后正常接受的颜色身份。

Inspector SHALL 对兼容的 lit metallic-roughness 实例提供 sheen 线性 RGB、感知粗糙度、颜色槽和粗糙度槽的继承或稀疏编辑。有效零颜色、继承值和已有独立槽 SHALL 可辨认。提交、清除与恢复 SHALL 经同一材质校验。面板 SHALL 根据当前请求、实际准备和最后接受的正常受光帧显示 sheen 状态。

#### Scenario: Edit and reset one inherited surface field
- **WHEN** 同一模型被实例化两次，用户在其中一个 Primitive 上写入 roughness 覆盖、清除该字段，然后撤销清除
- **THEN** 该实例后续被接受的帧先使用覆盖，再使用源 roughness，最后恢复覆盖；该 Primitive 的其它覆盖、另一实例及共享源保持原值

#### Scenario: Bind a valid texture to its slot and reject an incompatible edit
- **WHEN** 用户将项目纹理用于支持该采样组合的 base color 槽，然后为该槽提交目标 Primitive 缺失的 UV 集
- **THEN** 成功项以 sRGB 颜色语义采样，拒绝项指出有效 UV 的限制，已接受纹理、Scene 版本和历史保持有效。线性数据槽沿自身的用途解释图像

#### Scenario: Edit, clear and undo one instance of an extended material
- **WHEN** 两个实例共用同一固定源，用户修改一个实例的 specular 颜色和图像槽，清除覆盖，再撤销清除
- **THEN** 该实例在随后各次正常接受的帧使用当前有效参数与纹理解释，各次有效内容变化按 Scene 合同失效相关历史，另一实例和源模型仍按各自数据渲染

#### Scenario: Inspect compatibility IOR and reject an invalid override
- **WHEN** 一个源材质使用 IOR=0，随后通过实例编辑尝试改变其 IOR，或者在普通实例上提交显式零 IOR
- **THEN** 兼容材质显示源模式，越过规则的请求交付定位到字段的原因，现有实例覆盖和有效渲染版本保有原来的资格

#### Scenario: Apply and clear clearcoat on one instance with an existing base profile
- **WHEN** 两个实例共享固定的无清漆源，用户在一个实例上设置清漆因子和贴图，清除覆盖，随后 Undo 和 Redo
- **THEN** 该实例的颜色和路由跟随清漆或继承的基底，各次有效内容变更使相关 View 的不兼容历史失效，另一个实例和共享源按自己的材质渲染

#### Scenario: Retain the current clearcoat edit when the target cannot use its normal slot
- **WHEN** 用户为现有 lit 实例提交使用不可用 UV 或无法取得切线框架的清漆法线覆盖
- **THEN** 面板定位被拒绝的槽和原因，原来接受的稀疏覆盖、场景修订、历史及可读帧保有资格

#### Scenario: Edit and restore sheen for only one instance

- **WHEN** 两实例固定同一源模型，用户为一实例编辑 sheen 颜色与粗糙度槽、提交显式零、清除单项覆盖并撤销或重做
- **THEN** 后续正常受光帧和面板对应目标实例的当前有效数据及色角色，相关内容变化使该 View 的不兼容历史失效。另一实例继承其源数据，诊断或准备中的预览保有上一份已接受受光身份

#### Scenario: Keep the last compatible state after an invalid sheen edit

- **WHEN** 用户提交与目标 sheen 槽用途不兼容的图像或该 Primitive 缺席的有效 UV
- **THEN** 诊断定位至该槽和原因，以前接受的实例覆盖、场景版本、历史和可读结果保有资格

### Requirement: Edit punctual light parameters with explicit units

Inspector SHALL 依据现有灯的类型展示并编辑线性颜色和强度，Directional 的强度标记为 lux，Point 和 Spot 标记为 candela。局部灯 SHALL 支持显式有限正 range 或继承无截断语义，Spot SHALL 展示内外锥角并明确角度单位。灯的创作值 SHALL 由 Scene 校验并通过现有事务更新。有效灯 SHALL 通过后续帧的灯列表影响像素，照明求值继续遵循该灯类型的物理单位和曝光合同。

#### Scenario: Edit and replay a localized light
- **WHEN** 用户为一个已有 Spot 设置有效强度、有限范围和锥角，随后清除 range 并重放该变更
- **THEN** 各次有效提交进入同一历史并更新 Scene，后续正常帧使用实际接受的 candela、无截断或对应的有限范围和内外锥角

#### Scenario: Reject invalid photometric parameters
- **WHEN** 提交非有限强度或非法 Spot 锥角关系
- **THEN** Inspector 报告字段及约束，保留原灯、版本、历史和现有有效照明

### Requirement: Edit the current scene environment from the Inspector

Inspector 的 World 页 SHALL 在有无选择时都提供当前 Scene 环境的设置和移除入口。用户 SHALL 能选择 `Assets/Environments` 下的受支持 HDR 源，编辑以度呈现的朝向（提交单位旋转）、有限非负倍率，以及独立的照明和天空用途。配置存在时至少 SHALL 启用一个用途，无环境由移除表达。路径有效且产生当前请求所需的 CPU 版本后，编辑 SHALL 通过同一 Scene 边界提交，并与数值或用途编辑使用同一撤销历史。面板 SHALL 显示源的相对或绝对标定、实际元数据、当前用途和正常画面采用的用途，旋转、倍率与 View 曝光按各自合同消费。

#### Scenario: Apply and undo an environment settings edit
- **WHEN** 已接受环境 A，用户保留源并改变环境朝向、倍率或用途，再 Undo 与 Redo
- **THEN** Scene 通过相应字段事务恢复和重放请求。匹配的正常帧显示实际接受的环境状态，查询空间修改复用匹配的同源预计算资源

#### Scenario: Remove a configured environment
- **WHEN** 用户明确移除环境并再次获得正常 Physical Lighting 帧
- **THEN** Scene 和随后保存的 v1 文档均无环境请求，当前帧沿已有无环境合同显示核心直接光及自发光，Undo 可恢复原环境请求

#### Scenario: Change only the sky and retire an environment candidate

- **WHEN** 用户在 World 关闭天空并保留环境照明，再提交另一环境源，切换查看对象并在发布前取消请求
- **THEN** 只关天空产生一次 Scene 编辑，未改动所选灯或 View 曝光。候选的原目标、等待与取消可查，迟到结果不替换当前环境或产生历史。最后一个用途不能直接关掉，有原因和移除入口

### Requirement: Report source support and distinguish requested resources from accepted rendering

编辑器 SHALL 显示当前选中实例固定模型版本的导入支持报告，覆盖被忽略的 optional 扩展及动画初始状态等实际降级。失败的导入和资源编辑 SHALL 提供可定位的资源或字段原因。纹理或环境源候选等待时 SHALL 显示 Pending；只有仍匹配当前文档、原目标及请求代的成功候选 SHALL 提交创作值。拒绝、取消、过期或被替代的候选 SHALL 保留此前接受的字段与历史。

CPU 资产可用、Scene 或 View 已接受请求、正常帧最后接受的实际输出 SHALL 在界面可辨认。环境新请求尚未完成 GPU 准备时 SHALL 沿既有环境和视口合同保留可用旧结果并显示原因。打开场景时的文档冻结 SHALL 涵盖候选编辑和历史重放；成功切换文档后，旧候选和草稿 SHALL 失去发布资格。

对选中实例和 Primitive，Inspector SHALL 一起显示该固定源的扩展组合、局部降级、当前实例请求及其在当前 View 的颜色准备状态。受支持、已省略、无效果或仍需准备的输入 SHALL 有可辨认的原因或状态。实际已交付颜色 SHALL 由该目标在本 View 最后一次匹配的正常提交确认，附实际不透明路径、组合角色、Shader 代及票据。同一 Draw 中数个参与层 SHALL 指向同一实际角色。目标在新正常帧未参与该色角色时，当前状态 SHALL 明确反映该结果，保留的先前记录只表示其原票据。Unlit SHALL 按其实际基色角色和作用范围展示。受支持的 BLEND SHALL 在匹配的正常色回执中标明排序混合，无法交付的 BLEND 扩展组合 SHALL 给出对应目标与原因。

Inspector SHALL 在当前受光请求等待或拒绝时显示所请求路径和状态原因，有独立详情时附上详情。诊断请求及常规受光准备的状态 SHALL 可同时查看。当前显示为已接受的测试图时，SHALL 保留测试图的身份。当前显示为已接受的诊断帧时，SHALL 保留实际预览名和票据，并指出该目标的正常颜色仍无可用回执或引用已接受的照明帧。选中目标的正常颜色跳过原因 SHALL 来自同一接受计划中匹配的实体代、固定模型版本和源槽。若请求失败而有效路径继续接受匹配的正常帧，SHALL 同时显示请求状态与该目标的参绘或跳过结果，按实际路径和票据标识接受计划。整帧摘要按 View 显示。

视口普通受光准备原因 SHALL 来自本轮实际报告。仅准备阴影诊断时，路径初始化值或此前的失败只保留在各自的计划状态，面板的普通受光原因须以本轮报告为准。阴影诊断不可用且 Runtime 实际准备普通受光时，当前普通受光结果 SHALL 仍可查看。

现有 Renderer 诊断 SHALL 让用户对应当前能力目录和设备准备结果，显示 Active 代、候选 Pending 或 Failed 及可得原因。仅有导入许可、表面或诊断提交、可读历史帧，或其他 View、Scene 与实例的接受记录时，当前请求的颜色 SHALL 仍待匹配结果。面板读取只读事实并遵循既有编辑边界。

#### Scenario: Show support for the pinned model after opening a scene
- **WHEN** 用户打开已有场景并选择一个模型实例，该版本保留核心回退并带有导入降级说明
- **THEN** Inspector 显示该选中版本的实际说明，已有预览仍按当前渲染 profile 报告自身的限制

#### Scenario: Leave accepted state intact after a failed or stale load
- **WHEN** 用户申请一个项目资源替换，解码失败，或另一次替换在切换文档、目标退役或被新请求替代后才完成
- **THEN** 可用时先显示对应 Pending 或失败原因，迟到结果不更新活动文档、未保存状态或历史，先前已接受的资源保持有效

#### Scenario: Distinguish a pending environment request from the last drawn environment
- **WHEN** CPU 已发布的新环境成为 Scene 请求，主 View 仍在准备该环境的实际图资源
- **THEN** 面板分别显示新请求、准备状态及最后已经正常绘制的环境，只有匹配的正常帧才能确认新环境为当前输出

#### Scenario: Inspect source and delivered layers for the selected primitive

- **WHEN** 用户先后选中不同源材质或同源的两个实例，其中一个当前显示清漆加薄膜且含 IOR/specular，另一个有 optional 省略或显式零覆盖
- **THEN** 面板分别展示选中源的报告、当前有效输入与实际接受的颜色角色。组合参与层引用同一正常票据和 Shader 代，无效果或省略原因仍可辨认

#### Scenario: Display a failed candidate beside an accepted combination

- **WHEN** 最近已有组合颜色接受票据，新代缺包或候选失败，用户切到表面诊断，或者另一 View 接受了新画面
- **THEN** 面板显示适用的准备或诊断状态及失败原因，已接受色角色仍归属于本 View 原目标和票据。仅在本 View 的目标随正常帧确认后更新其已交付状态

#### Scenario: Distinguish a sampling wait and per-instance skips in one View

- **WHEN** 同源三实例分别正常参绘、因有效 BLEND 与不透明扩展着色家族联用被跳过和位于视锥外，随后 View 报告没有附加详情的等待视口采样
- **THEN** 正常帧的选中实例分别显示已接受色、BLEND 组合跳过原因及未参绘。等待期间显示 View 的等待原因和仍可读颜色的原票据，恢复正常接受后显示新票据

#### Scenario: Show a requested path failure with retained or fallback output

- **WHEN** Forward+ 颜色角色拒绝，View 保留已接受的测试图。使用 Forward 接受首个正常颜色后，再次请求失败的 Forward+，原 Forward 路径继续接受同源实例的正常帧
- **THEN** Inspector 在测试图期间标明测试图及路径拒绝，直到首个正常帧才确认材质颜色。回退接受后，同时显示 Forward+ 拒绝以及新 Forward 票据下的实际颜色或未参绘状态。BLEND 组合跳过原因归属于本票据中被拒绝的实例，视锥外实例只显示未参绘

#### Scenario: Report a disabled shadow diagnostic alongside a rejected normal color plan

- **WHEN** View 首次接受 Base Color 帧，随后请求 Directional CSM 和 Forward+ 直接照明。阴影处于关闭状态，常规 Forward+ 路径准备发生角色拒绝
- **THEN** Inspector 标明已接受的 Base Color 及其票据，说明目标尚无正常颜色。阴影诊断不可用与实际的受光路径拒绝、原因和角色详情同时呈现。匹配的正常颜色随后由接受票据确认

#### Scenario: Report a successful CSM preview using the actual preparation for the View

- **WHEN** View 仅用实际 Directional CSM 计划连续接受诊断帧，或在上次普通受光准备拒绝后交付实际 CSM 诊断
- **THEN** 面板显示该诊断的票据及目标的正常颜色历史。只有本轮普通受光实际报告等待或拒绝时，才显示路径准备原因。退出 CSM 后可用同一布局接受正常颜色

### Requirement: Edit and inspect the main View opaque strategy

View Settings SHALL 提供 Forward、Forward+ 和 Deferred 三种主 View 路径请求。选择、Undo 和 Redo SHALL 通过同一当前文档、Scene 和 View 作用域的字段事务生效。每次接受有净变化的请求 SHALL 形成一条可重放编辑，并更新主 View 的持久化 revision。重复同值、目标失效、文档冻结或字段非法 SHALL 保持原请求和历史。渲染计划的确认或拒绝 SHALL 独立于该字段编辑。

View Settings SHALL 同时呈现主 View 的当前请求、有效路径及准备原因。有效路径 SHALL 来自当前 Scene 已接受的受光计划，首次确认前显示尚未确认。等待或拒绝时 SHALL 保留实际仍有效的路径及当前候选原因，按实际情况显示准备等待、角色失败或不支持的路径配置。合法请求和实际显示配置 SHALL 可分别读取。若某种预览或诊断只渲染与路径无关的输出，界面 SHALL 表明路径请求应用于受光输出。

#### Scenario: Apply and replay an opaque path edit

- **WHEN** 用户从 View Settings 选择另一条不透明路径，然后 Undo 和 Redo
- **THEN** 各次操作通过当前文档的 View 请求生效，能读取实际请求与其最新准备状态。有效路径随匹配的受光帧确认，选择、重放和渲染确认使用各自的真实结果

#### Scenario: Keep the independently confirmed path visible during preparation

- **WHEN** 启用了普通受光预览，Forward+ 请求正在等待或被编译拒绝，Forward 仍能执行
- **THEN** 控件显示 Forward+ 请求和原因，标明实际有效路径仍为 Forward。候选被正常接受后，面板显示对应的 Forward+ 生效状态

#### Scenario: Respect frozen or replaced documents

- **WHEN** 用户尝试在 Open 冻结期间编辑或重放路径字段，或旧文档提交的意图在替换后才到达
- **THEN** 原意图无法改变当前请求和编辑历史，旧计划回执无法为另一 Scene 确认路径

#### Scenario: Keep a deferred request visible without confirming an unsupported configuration

- **WHEN** 主 View 编辑为 Deferred，其当前附件配置被拒绝，随后查看诊断输出并返回可正常受光的布局
- **THEN** 面板保留 Deferred 请求并显示适用范围和对应原因。已确认路径仍来自最近的正常受光提交。恢复后面板只按实际接受的 Deferred 帧更新有效路径和画质

### Requirement: Author and inspect anisotropy on a compatible static instance

Inspector SHALL 为兼容 lit OPAQUE/MASK Primitive 提供 [0,1] 强度、弧度旋转和线性 RGB 方向纹理槽的继承值与稀疏编辑。纹理槽 SHALL 复用项目图像、sampler、有效 UV 和 UV 变换编辑。显式零强度 SHALL 可区别于继承，清除单项 SHALL 恢复对应源值。正常提交、清除、撤销及重做 SHALL 通过同一有效材质边界校验，包括基底 normal 有效 UV 或框架来源发生改变的情况。超出支持的材质组合或无法交付所需切线空间的请求 SHALL 明确拒绝，原实例状态、历史和可用帧保有资格。

Inspector SHALL 区分固定源的支持或降级说明、当前请求的有效因子、颜色等待或拒绝，以及该 View 对应实例和 Primitive 最后一次实际接受的各向异性受光。仅有表面或诊断输出时 SHALL 保留最后有效颜色身份。有效内容改变 SHALL 沿 Scene 版本合同失效不兼容的 View 历史。

#### Scenario: Set explicit zero, restore inheritance and replay the instance edit

- **WHEN** 两个实例固定同一模型，用户为一个目标改变旋转和方向槽，提交显式零强度，再清除强度覆盖、撤销及重做
- **THEN** 目标实例的继承/覆盖和后来接受的颜色与当前有效材质相符，相关有效内容变化失效不兼容历史。另一实例和源记录继续按各自的固定值使用

#### Scenario: Reject incompatible frame edits and report actual color delivery

- **WHEN** 已正常交付各向异性颜色的实例申请不可用的基底 normal UV 或混层编辑，随后 View 交付表面诊断或等待颜色资源
- **THEN** 非法编辑显示目标及原因并保有有效 Scene 状态。诊断或等待状态与最后正常接受的实际受光身份均可辨认

### Requirement: Author and inspect iridescence on the selected static instance

Inspector SHALL 为兼容的 lit OPAQUE/MASK Primitive 提供薄膜因子、独立薄膜 IOR、以 nm 表达的两个厚度端点及两个线性数据纹理槽。用户 SHALL 能独立编辑、清除、撤销和重做单项覆盖，显式零可与继承值区分。提交与恢复 SHALL 用同一有效材质边界核对数值、纹理用途、有效 UV 和当前组合，包含能从任何参与层触发的组合冲突。失败 SHALL 定位到目标及原因，并保留当前已接受的实例状态、历史和可用帧。有效材质变化 SHALL 沿现有静态内容版本使相关不兼容历史失效。

Inspector SHALL 对照固定源版本及源 Primitive 显示实际导入支持或降级原因、当前有效薄膜输入和颜色等待或拒绝，并以该 View 的匹配正常受光票据确认实际薄膜颜色。联用颜色 SHALL 如实显示薄膜和清漆实际使用的组合角色。表面或诊断提交不得冒充新的受光交付。

#### Scenario: Edit sparse film properties and restore the same target

- **WHEN** 两个实例固定同一源模型，用户只在一个目标上更换薄膜槽、反向厚度端点和显式零因子，再逐项清除并撤销或重做
- **THEN** 目标的有效字段、颜色角色与接受票据跟随合法变更，不兼容历史按有效内容失效。另一实例和共享源使用各自原来的数据

#### Scenario: Keep accepted state when a film edit or a color request cannot be delivered

- **WHEN** 对已正常交付薄膜颜色的实例提交不兼容的槽或叠层变更，并在另一合法准备中等待颜色或交付独立诊断
- **THEN** 非法编辑保留已接受的覆盖和相关状态。等待或诊断可辨认，界面仍以最后匹配的正常颜色记录表示已交付的薄膜配置，固定源报告仍归属原模型版本

### Requirement: Edit and inspect core alpha blend coverage

对兼容的静态实例 Primitive，Inspector SHALL 提供 BLEND 模式及现有线性 RGBA、双面和继承编辑。模式选择及恢复 SHALL 通过当前文档的实例材质事务，沿用撤销、重做、稀疏覆盖和场景 v1 读写。cutoff 在 MASK 时编辑。源材质或已有覆盖为受限 BLEND 组合时，Inspector SHALL 展示其当前请求及原因，并保留切换到可用模式或恢复继承的入口。

Inspector SHALL 说明按 Primitive 排序的合成限制，区分当前模式请求和当前 View 中与选中目标匹配的正常帧回执。受支持的 BLEND 与不透明表面诊断的参绘事实各按实际用途显示，覆盖参数保持 glTF alpha 语义。

#### Scenario: Edit, replay and reopen one core blend instance

- **WHEN** 用户对同源两实例中的一个选择 BLEND，修改覆盖 alpha，随后撤销、重做、保存并重新打开
- **THEN** 只有被编辑实例的模式及覆盖发生相应变化，省略字段继承固定源值。重开恢复这些覆盖，所选实例在匹配的正常帧中获得自己的排序混合角色与票据，另一个实例继续按其有效模式交付

### Requirement: Author and inspect thin transmission independently of alpha coverage

物理 Inspector SHALL 在兼容静态实例上提供 transmission 因子和线性纹理槽的稀疏编辑及继承恢复。编辑 SHALL 与基色 alpha、alphaMode、cutoff 及现有 IOR/specular 分字段表达。字段、纹理、覆盖或其它材质层的编辑使活动组合超出交付范围时 SHALL 沿已有事务报告对应原因，保有上一个有效实例状态。显式零、取消、撤销、重做及来源继承沿现有编辑合同。

Inspector SHALL 按当前选择目标区分固定源支持/省略、有效实例值和这路 View 的当前准备状态。实际提交的 Refractive 角色 SHALL 对应选中实体、Primitive、固定源、当轮正常工作色、实际 Shader 代和接受票据。较早输出和诊断各标其实际身份。面板 SHALL 显示该薄壁 profile 的屏幕背景、环境退路和有限多层能力。

#### Scenario: Edit coverage and transmission with different effects

- **WHEN** 两个实例共用固定材质，选中其中一个为透射设置显式零、合法纹理、恢复继承并撤销重做，另对活动透射尝试不兼容的 BLEND/层编辑
- **THEN** 只有所选实例的合法覆盖值生效，透明覆盖仍沿该实例独立的 alpha 设定。非法组合明确失败，重新选择目标仍读到各自的固定源及有效值

#### Scenario: Show the role of the matching accepted view and target

- **WHEN** 带透射的当前目标曾有正常 Refractive 颜色，之后发生待准备、失败、有效诊断或切换选择，最终本 View 接受新的正常计划
- **THEN** 面板能追溯旧与新正常票据及当前原因，显示的已交付角色来自匹配目标在对应正常工作颜色的实际 Shader。无活动透射或当前有效模式超出范围时按实际情况报告

### Requirement: Author volume and inspect the matching effective profile

物理 Inspector SHALL 在兼容静态实例上提供 mesh 空间厚度、线性 RGB 衰减色、世界衰减距离（米）及线性 G 厚度槽的稀疏编辑。距离 SHALL 支持继承、有限值和显式无限。厚度与 optical transmission、base alpha、alphaMode 和 cutoff SHALL 各按独立字段表达。撤销重做、恢复继承、取消及非法配方拒绝沿现有编辑事务，仅合法更改推进相关实例。

Inspector SHALL 分别显示源支持或省略原因、当前有效值及选中目标在本 View 的实际角色。正常提交的体积角色 SHALL 匹配实体、Primitive、固定源、Scene 内容、Shader 代、工作色和票据。受限时 SHALL 区分剪切后的薄壁回退、无活动体积、待准备、诊断和旧接受状态。支持范围说明 SHALL 表明世界光程及屏幕退路为静态闭合介质近似。

#### Scenario: Edit and restore volume without changing the shared source

- **WHEN** 通过 Inspector 为两个同源静态实例中的一个编辑厚度、颜色、有限/无限距离和厚度槽，恢复继承并撤销重做，另尝试非法距离或不兼容的材质组合
- **THEN** 合法编辑与接受记录对应选中实例，继承恢复固定源，覆盖和另一个实例各沿自己的配方。非法命令保留前一可用状态。面板按目标回执显示体积、薄壁或具体受限原因

#### Scenario: Confirm a complete numeric draft before creating a volume edit

- **WHEN** 继承无限距离的实例在距离输入框确认单独的负号或零，随后确认合法的 1 m 并撤销，厚度与线性颜色分别确认一次不完整草稿
- **THEN** 每次非法确认提交诊断并保留稀疏值与编辑历史。合法距离经同一事务固定到实例，撤销恢复继承无限

#### Scenario: Check attenuation color bounds before narrowing

- **WHEN** 继承红色分量 0.5 的实例依次确认略大于合法上界且会舍入成 float 1 的草稿，以及合法值 1
- **THEN** 第一次保留实例覆盖和编辑历史并报告输入范围诊断。第二次提交红色分量 1，沿同一事务撤销后恢复继承颜色

### Requirement: Author and inspect dispersion with the matching view quality

物理 Inspector SHALL 对具有受支持体积配方的静态实例提供原始无量纲 `20/Abbe` 数字编辑、显式零和恢复继承。提交 SHALL 匹配当前文档、实例和源 Primitive，通过与 Scene 恢复相同的数值及最终配方验证。合法修改、撤销和重做沿现有事务。非法草稿或依赖不成立的最终配方 SHALL 提供原因并保有已接受的值和编辑历史。

View Settings SHALL 提供 `Single IOR` 和 `RGB` 两项质量选择，沿主 View 的字段事务及撤销重做生效。面板 SHALL 同时显示最新合法请求、匹配的有效质量或其不可用状态及原因。Inspector SHALL 区分固定源支持、实例原始值和当前目标实际接受的配方。目标色散记录 SHALL 与该 View 的 Scene 内容、固定模型版本、实体代、Primitive、受光路径、Shader 代和提交票据对应。薄壁退路、无适用 Draw、待确认和诊断输出各显示实际状态。上次可读普通帧可按其原身份显示。

#### Scenario: Override a positive source without losing inheritance or history

- **WHEN** 两个实例共用正色散体积，编辑其中一个为 0、恢复继承并撤销重做，随后确认不能交付的数字草稿
- **THEN** 编辑只影响指定实例，合法操作各自恢复其稀疏状态和受光请求。非法输入保有先前实例值和历史并报告原因

#### Scenario: Show the requested quality and the matching accepted draw

- **WHEN** 所选目标已有 RGB 正常受光输出，用户切换 Single IOR 后进入待准备或诊断，另一路 View 先接受新的质量，再恢复本路正常受光
- **THEN** View Settings 显示本路当前请求及实际状态，旧画面仍带原档位和票据。另一 View 的结果不确认本路目标，本路匹配的正常输出确认其新档位和实际 Draw

### Requirement: Author the scene medium and request per-view height fog

Inspector 的 World 页 SHALL 在场景环境创作区允许添加、移除及编辑高度雾介质，并标出高度、消光、高度衰减、最大雾程和相对散射辐亮度的单位或颜色域。无环境贴图时该入口仍可用。View Settings 的 Render 页 SHALL 提供 Off 和 Analytic 的主 View 档位。两页 SHALL 能定位到对方的对应设置，不替对方创建、清除或重写请求。Scene 介质编辑与主 View 档位 SHALL 分别提交给其 owner，沿用当前文档与目标身份、冻结和 Undo/Redo 的检查。有效离散编辑 SHALL 以实际字段变化形成一条历史。校验拒绝与同值输入沿现有编辑合同处理。

面板 SHALL 区分请求、目前准备状态和最近一次正常物理场景所接受的有效档位。尚无有效记录、关闭、缺介质、零密度、诊断范围、等待和准备失败 SHALL 以与本轮实际状态匹配的说明显示。界面 SHALL 明示该 profile 使用有限背景雾程和透明代表性深度近似。

#### Scenario: Edit fog from the current document and see the actual quality

- **WHEN** 用户在无环境贴图的活动 Scene 编辑有效介质、从 Render 请求 Analytic，在新色尚未被正常图接受时查看状态，并撤销和重做一次设置
- **THEN** 两项编辑各按所属文档请求重放，请求与已接受档位可辨。成功提交后面板才确认本次有效结果，界面给出当前限制。被冻结或过期的编辑沿原合同拒绝。

#### Scenario: Keep the fog request when its medium is absent

- **WHEN** 主 View 请求 Analytic，用户从 Render 前往 World 移除介质，随后撤销
- **THEN** 无介质期间 Render 仍显示 Analytic 请求和缺少介质的原因，前一次有雾画面保留原身份。一次撤销恢复介质，实际雾效等匹配画面确认

### Requirement: Manipulate the selected entity in world or local space

主视口 SHALL 为当前有效选择提供移动、旋转、缩放及 World/Local 控件。Gizmo 的枢轴在目标世界原点，World 轴使用场景坐标轴，Local 轴使用目标开始拖拽时的世界刚体朝向。旋转和缩放围绕该枢轴，拖拽使用开始时的操作与轴。目标或其子树包含当前取景相机时，界面 SHALL 说明须先切换取景来源。

候选世界变换 SHALL 经当前有效父变换换算为 Scene 可表达的本地 TRS。移动只写本地平移，旋转保留本地平移与有符号缩放，缩放保留本地平移、朝向与已有轴符号。旋转涉及 Camera 或定向灯子树时，其世界刚体朝向也 SHALL 符合本次操作。Scene SHALL 只接受能重组为所需变换的有限候选。父变换不可逆、目标失效或候选含不可表示的 shear 时，编辑器 SHALL 显示原因，保留该采样前最后接受的值与历史状态。

#### Scenario: Move a child along the axis indicated by the gizmo

- **WHEN** 用户在一个旋转且带负/非均匀缩放的父级下，对同一子实体分别沿 World 轴和 Local 轴执行移动
- **THEN** 世界位移沿相应手柄显示的轴，数值经完整父逆变换换算到本地，子实体原朝向、符号缩放和其它领域字段得到保留

#### Scenario: Accept representable rotation and scaling while rejecting shear

- **WHEN** 用户旋转带镜像缩放的实体，再对一个局部轴与 World 轴对齐的实体作非均匀缩放，随后在斜交的父子缩放组合中尝试产生 shear 的操作
- **THEN** 先前合法操作得到对应世界旋转与尺度变化，枢轴、独立字段和已有轴符号得到保留。不能表达的操作显示原因，既有 TRS、文档版及历史仍对应最后接受的值

#### Scenario: Edit a camera or light from an independent camera

- **WHEN** 主视口使用某个场景相机，用户先选中它的祖先，再切到导航相机并选择一个有合法刚体朝向的相机或灯
- **THEN** 前一次显示取景来源限制，后一次合法旋转通过 Scene 更新目标的实际方向，图标和 Scene 的相机或灯贡献使用已提交的世界数据

### Requirement: Apply a viewport pick only for the latest matching selection intent

会话 SHALL 为合格拾取和显式选择共用新旧顺序。后续合格视口点击、层级树选择和显式清空 SHALL 取代先前拾取，即使选择值相同。完成结果 SHALL 在本轮文档、输入与选择意图更新后验证，再经会话选择入口应用。选择 SHALL 保持为会话状态。

请求及其完成结果 SHALL 匹配原请求身份、活动 Scene 及渲染内容版本、View 身份与有效映射代、目标 extent、取景相机版本和当前有效图像。按下来源须能追溯到确切的已呈现颜色代与提交，拾取复制须独立匹配自己的接受和完成结果。映射代覆盖影响命中的布局、窗口度量、取景配置、实际预览、渲染路径、覆盖程序代与叠加命中条件。普通帧在这些依据相同且仍有合格图像时更替颜色产物或采样 jitter，SHALL 允许未完成的当前请求继续。冻结、换场景、隐藏、失焦、取景或命中依据失效、切入诊断、切换叠加或丧失匹配的已呈现图像 SHALL 退役相应请求。重新回到相同模式或布局不能复活原意图。已发出的工作仍按其原提交安全完成。

成功解析的非零索引 SHALL 在应用前验证捕获实体的 Scene 和 generation，并仅选择当前仍有资格的同一身份。最新且匹配的 `NoHit` SHALL 清空选择。`Pending`、`Stale` 和 `Failed` SHALL 保留当时的选择。越界索引或读回失败 SHALL 按失败报告，失去时效的命中和背景 SHALL 同样丢弃。

#### Scenario: Preserve the latest explicit selection when an older pick completes

- **WHEN** 一次拾取在途，用户随后再次单击、选择层级树中已选行或显式清空，旧结果在同轮或后续轮完成
- **THEN** 仅当前意图可作用于选择，旧的碰撞或背景结果均无法覆盖它

#### Scenario: Discard an old identity after delete, slot reuse or document replacement

- **WHEN** 原目标在读回前删除，或者同一槽位被恢复的实体复用，或者另一个 Scene 已成为活动文档
- **THEN** 原身份的迟到结果不能选择新对象，Undo 或重新打开同一路径均只接受新的有效点击

#### Scenario: Invalidate the mapping when its context changes

- **WHEN** 某次请求产生后，窗口度量、View extent、有效矩形或相机取景变化，或主视口隐藏后重开
- **THEN** 旧请求保持失效，即使重新使用相同位置或尺寸。相同取景的正常帧推进及 TAA jitter 变化允许当前请求成功完成

#### Scenario: Distinguish a valid background from stale or failed data

- **WHEN** 当前请求先得到一次合法背景，稍后另一次请求得到越界非零索引或过期背景
- **THEN** 只有合法背景清空选择，越界返回失败，过期背景保留当前选择

#### Scenario: Ignore a late hit and a late background after a mode round trip

- **WHEN** 拾取仍在途，用户切入材质或阴影诊断再返回，或切换叠加后恢复，随后原命中或背景返回
- **THEN** 旧结果不改选择。新的合格点击可以正常完成，期间只要命中依据未变，正常换帧及 TAA 抖动不使它过期

#### Scenario: Retire an unpresented pick without losing the selected object

- **WHEN** 已选灯后点击模型，复制已提交但窗口交换失败，下一轮仅显示旧色，原读回先于下一幅有效图完成
- **THEN** 复制按原提交退休，选中灯保持，旧色不能操作该灯。下一次成功呈现不补用旧结果

### Requirement: Keep selection feedback on one live entity

层级、选中名称、Inspector、图标高亮、轮廓和手柄 SHALL 共同指向当前文档中同一存活实体，允许没有选择。名称相同、共享模型和复用槽位不赋予相同身份。任一入口改变选择后，旧目标的编辑资格 SHALL 立即结束。已封存界面与新选择处于不同轮次时，不能把旧名称与另一实体的高亮、轮廓或可操作手柄同时展示为当前选择。下次能完整展示时各处 SHALL 一致，缺少配对覆盖时省略相应标记。

用户 SHALL 能从层级选择无法直接点选的存活对象并发起聚焦。层级可见时能定位拾取结果，更新不抢走正在使用的其它面板或文本焦点。单纯选择、清空或查看限制 SHALL 不修改文档、相机或撤销重做记录。

#### Scenario: Deliver a pick between layout and composition

- **WHEN** 界面按选中灯构建后，球体的有效拾取完成，或两个同名同源实例间发生选择变化
- **THEN** 无一帧把旧名称与新目标的选中标记混为一项。层级、详情、可见轮廓与可用手柄随后对应实际选中的唯一实体，旧手柄不能修改新目标

#### Scenario: Reach a blended surface from the hierarchy

- **WHEN** 一个普通 BLEND 表面覆盖另一个可选实体，用户点选重叠处后再从层级选择该 BLEND 实体
- **THEN** 点击选到后方合格目标，层级选择改为 BLEND 实体，可查看其名称并聚焦。启用叠加时轮廓按该实体实际可见覆盖显示，选择过程本身没有新增编辑

### Requirement: Frame a selection or the scene through the main View

聚焦选择 SHALL 使用所选实体的世界几何范围，组取其有界子树。缺少几何范围时，灯、相机或空节点 SHALL 以本实体局部原点变换后的世界位置为取景中心。全场景取景 SHALL 容纳场景中所有可见且有界的几何，包括当前视锥外的对象。没有几何时可按可见灯和相机的位置取景。两项使用有效画幅和导航镜头，保持有限位姿并在近面和画幅边缘留出余量，不解除隐藏、不改变对象、灯或场景相机，也不承诺消除遮挡或让诊断中缺席的表面参绘。

绑定场景相机时，操作前 SHALL 明示将切到导航。取景来源的切换与新导航位姿 SHALL 同属一次可保存的主 View 编辑，保留其它请求。每次净变化形成一条历史，Undo 恢复原来源与位姿，Redo 恢复取景结果。离散取景跳转及其重放 SHALL 使旧图像映射和不相容的时域前驱失效，匹配新图到达前不得沿用旧图命中。

无选择时聚焦不可用。目标失效、无有效范围或画幅、无法产生合法位姿、编辑受阻时 SHALL 提供原因并保留原请求、版本和历史。同值操作不产生新历史。合法请求已接受但画面尚不可用时，保留请求并报告真实等待或失败。

#### Scenario: Frame a sphere from an authored orthographic camera

- **WHEN** 参考场景使用正交场景相机，用户选择球体，执行明确切换导航的聚焦操作，再撤销和重做
- **THEN** 球体在导航画幅中居中且完整，占画幅的比例大于全景时，场景相机投影与位姿原样保留。一次撤销恢复原相机引用和原导航位姿，一次重做恢复取景。保存后重开按现行文档规则恢复相机请求

#### Scenario: Fit an offscreen group and return to the whole scene

- **WHEN** 在窄画幅从层级选中含视锥外子物体的组，聚焦后再执行全场景取景，并另对一盏远离场景原点的无几何灯聚焦
- **THEN** 首次容纳组内有界几何，随后所有可见有界几何都落入有效画幅。灯按自身世界位置定位，操作保留当前选择及其属性

#### Scenario: Refuse a framing request without a partial camera switch

- **WHEN** 绑定场景相机时取景目标失效或画幅不可用，或对没有可定位对象的空场景请求全场景取景
- **THEN** 可查拒因，原取景来源、导航位姿与历史不变，恢复有效条件后须重新操作

### Requirement: Find and reveal entities without changing the scene

Hierarchy SHALL 在英文工作区按完整原始名称或稳定 ID 做子串检索，ASCII 字母不区分大小写。匹配包含未展开和隐藏的实体。用户 SHALL 能分辨命中项和仅用于说明位置的祖先，查看同名行各自的身份并选中实际目标。空名称仍可按 ID 找到。清空查询恢复未过滤的树与手动折叠状态，允许为定位当前目标展开必要祖先。

检索、定位、展开和滚动 SHALL 不改变选择、相机、文档或历史。查询无结果时有明确提示和清空入口。显式选中结果沿用正常选择。查询期间创建、重命名或从视口选中对象后，层级 SHALL 提供定位当前选择的途径，即使它不匹配查询。更新不得劫持文本焦点或反复滚回选中行。

#### Scenario: Distinguish two matches under collapsed parents

- **WHEN** 两个同名对象分属不同的折叠分支，其中一个已隐藏，用户用大小写不同的名称片段查询，再按 ID 定位并选中其中一个
- **THEN** 两个匹配项均可找到，按身份可区分目标。只有实际选择更新层级、Inspector 和视口反馈。清空查询后无关分支保留折叠状态

#### Scenario: Recover a selection outside the result set

- **WHEN** 查询无匹配，用户从视口选中一个实体，或把当前匹配对象改为不匹配的名称
- **THEN** 不自动选择另一行。当前对象有明确的定位入口，定位后可看到真实父链和目标。随后手动滚动或编辑其它面板时，反馈更新不抢焦点

### Requirement: Create ordinary entities from the hierarchy

即使活动文档中尚无可绘几何，Hierarchy SHALL 允许在可编辑场景的根级添加空组、透视相机、方向灯、点光和聚光。每次确认创建一个具有新稳定 ID、可辨名称、合法局部变换和对应组件的实体。空组没有渲染组件。相机可在现有相机来源列表中使用。三类灯 SHALL 可在 Inspector 中按各自单位编辑，在满足可见与受光条件时参与实际照明。

仅创建成功后 SHALL 选中并可定位新对象，取代旧拾取意图。不得改写原选择对象、自动切换相机或修改其它主 View 请求。创建形成一次可撤销编辑，重做按原稳定 ID 恢复，运行期身份须重新建立。冻结、身份过期或创建被拒时不留下实体、选择变化或历史条目。

#### Scenario: Build a group and a camera in an empty scene

- **WHEN** 新建空场景，依次添加空组和相机，再撤销并重做相机创建
- **THEN** 两者可在树中独立定位，后一次创建选中新相机但仍由原视图取景。撤销仅移除相机，重做恢复可明确选用的相机，旧选择不复活

#### Scenario: Add lights while an earlier pick is in flight

- **WHEN** 参考场景已有选中灯和未完成的点击，用户添加方向灯、点光和聚光，再对新灯分别编辑强度或锥角
- **THEN** 每次新增后操作指向相应新灯，旧命中或背景不能覆盖选择。方向灯使用 lux，点光与聚光使用 cd，聚光内外锥合法。原灯不变，已接受的灯数据和受光输出可对应到新增对象

### Requirement: Edit an entity name and local visibility in place

层级 SHALL 允许对选中的存活实体改名，显示原值供编辑，确认时仅提交名称。重名合法，改名不改变 ID、来源、父级或像素内容版本。展示截断、缺字提示和控件标签不得写回原始 UTF-8 名称。取消、同值或目标失效不形成文档编辑，无法无损提交时 SHALL 说明原因并保留原值。

层级 SHALL 能查看和改变单个实体的本地可见性。该值控制自身的网格、灯光贡献和场景图标，子节点各自保有并使用自己的值。仅隐藏相机不解除取景绑定。关闭可见性不删对象或清空选择。后续匹配画面中隐藏的表面和图标 SHALL 不再提供相应轮廓或拾取命中。影响命中依据的变化立即撤销旧请求资格，包括仅相机图标显隐、同一批次隐藏再恢复。已提交的读回仍按原票据退休。

#### Scenario: Rename one instance and preserve its other edits

- **WHEN** 同名对象共享模型，用户把其中一个改为含空格、数字和 `##` 的名称，随后取消第二次改名，再撤销、重做及另存重开
- **THEN** 一次有效改名只有一条历史，取消无额外记录。重开后原 ID 对应完整名称，另一实例、当前变换、材质覆盖与源文件均未被改写

#### Scenario: Hide the selected object without hiding its children

- **WHEN** 用户依次切换空组、带有可见子灯的网格父级和灯自身的本地可见性，再逐步撤销、重做
- **THEN** 空组不屏蔽子树。隐藏网格后其表面与选中轮廓消失，子灯仍按自己的设置照明。隐藏灯后匹配帧不再消费其照明或图标。各步可从层级找回并恢复目标，保存重开保持各自的值

#### Scenario: Retire a hit and a background when only camera markers change

- **WHEN** 普通受光图显示一个无网格、无灯的相机图标，一次点击尚在等待或已复制，用户隐藏该相机并立即撤销。另一次用延迟的背景结果重复此操作
- **THEN** 两次旧结果都不能改选或清空当前对象。另在隐藏后等待新图，原图标位置可点击后方合格几何，恢复后只有在新图实际交付该图标时它才重新参与命中。再将该相机明确选作取景来源，单独改变其可见性不解除绑定

### Requirement: Reparent an entity from the hierarchy without moving the scene

层级 SHALL 支持将实体拖到另一存活实体或明确的根级目标。有效放下只提交一次改父级，同时保持目标及子树的世界几何变换、相机刚体朝向和方向灯及聚光灯方向。导入节点仍属于原模型实例，保留源节点、版本与覆盖。重挂不改变灯光单位、强度、范围和锥角，不改写模型资产。

挂到自身或后代、无效源或目标、新父不可逆、所需局部变换含不可表达的剪切或无法同时保持刚体朝向时，编辑器 SHALL 拒绝并说明原因。不得自动改用保持局部变换、移动近似值或解释成移到根。取消、拒绝和同父级放下均保留原层级、局部值、版本和历史分支。

#### Scenario: Move a source node out of an instance and back to the root

- **WHEN** 带覆盖的模型源节点挂到一个旋转且允许保持世界变换的组，再拖到根，分别撤销重做并保存重开
- **THEN** 每次变更只占一条历史，父级及局部变换按操作恢复，世界位置、几何覆盖、实例来源和源槽不变。重开后按新父链继续编辑

#### Scenario: Preserve both a mirrored branch and its orientation constraints

- **WHEN** 带相机、方向灯或聚光灯的分支从镜像父级改挂，先试可同时保持几何与朝向的父级，再试只能保留几何的父级
- **THEN** 前者保持世界几何、相机视线及上方向和灯方向。后者明确拒绝，不改变最近接受的取景或灯光

#### Scenario: Reject invalid drops without forking history

- **WHEN** 撤销后仍可重做，用户尝试拖到自身、后代、零轴缩放父级或需要剪切的父级，随后尝试同父级放下及取消拖动
- **THEN** 非法目标有可查原因，所有尝试都未写入场景，原重做仍能得到先前的合法结果

### Requirement: Preserve authored values through compact object editing

Inspector SHALL 将紧凑显示与实际创作值分开。未编辑的本地变换、灯参数、材质因子、颜色和 UV 变换保留原精度及单位语义。确认数字时 SHALL 校验完整的有限输入、单位换算、字段范围及目标类型的可表示性，不能以截断、取前缀或舍入越界值取得成功。应用时只合入本次编辑的字段或分量，复核当前目标及其约束。拒绝不改变已接受值、版本或历史。

材质和纹理 SHALL 以实际稀疏记录区分继承与覆盖。保留已支持的显式同值、零、false 和显式无限。单纯查看或转出未改动的字段不得产生覆盖。已有的显式固定操作仍可写入与源值相等的覆盖。重置 SHALL 只恢复标明的字段或槽的继承，重新求值后仍须符合当前组合，撤销、重做与 v1 保存重开保留这种区别。

#### Scenario: Leave a precise value untouched while editing a neighbour

- **WHEN** 用户查看长小数的本地平移、由四元数显示的旋转和线性颜色，聚焦后原样转出，只改颜色中的一个通道并保存重开
- **THEN** 变换不发生舍入或重算写回，未编辑通道保持原值，只有该颜色字段的新值被提交，旁边的继承字段仍未覆盖

#### Scenario: Reject a value before it rounds into range

- **WHEN** 用户确认一个略大于 1 但转为单精度后会等于 1 的衰减色通道，随后改为合法的 1
- **THEN** 第一次指出值域错误并保留原通道和历史，第二次接受合法末值，其余通道不变

#### Scenario: Reset only one explicit override

- **WHEN** 在同源的两个实例中为一个实例设置显式零或与源相等的扩展因子，另保留其它覆盖及显式无限衰减距离。用户重置一个字段，再撤销、重做并另存重开
- **THEN** 只有目标字段在继承和显式值之间切换，界面与保存内容一致。其它合法覆盖、另一个实例和模型源均不变。若恢复继承会形成不合法组合，则指出原因并保留原覆盖

### Requirement: Preview a continuous object edit as one reversible gesture

对象页 SHALL 支持拖动可调数值与颜色，在同一活动手势内按编辑边界预览合法采样。局部变换、灯、材质和适用的纹理变换沿各自的单位与校验进入真实场景。匹配的后续帧可见其效果。等待、未参绘、拒绝或旧图 SHALL 保留实际身份，不把控件变化当成画面确认。

一次正常释放 SHALL 以最后接受的合法采样结算，拒绝的采样不得部分生效。仅净变化形成一条历史。取消时 SHALL 为仍有效的原目标恢复开始时的精确字段及覆盖状态，目标已退役则不得向替代对象恢复。拖回起点且无显式固定意图时同样恢复原稀疏状态。取消或无净变化均保留原重做分支。活动手势期间暂停历史重放。

#### Scenario: Preview and replay an inherited roughness

- **WHEN** 从继承的粗糙度开始跨帧拖动，在释放前有匹配的正常受光画面，随后正常释放并撤销重做
- **THEN** 画面在释放前已反映中间值，末值仅覆盖该实例的该源槽。一次撤销恢复继承，一次重做恢复末值覆盖，画面随各自的实际接受结果更新

#### Scenario: Cancel a preview without consuming redo

- **WHEN** 已有可重做编辑，用户分别拖动灯强度后失焦、选色时按 Esc，或将原来继承的因子拖回起点释放
- **THEN** 没有残留的中间值、额外覆盖或新历史，原重做仍可执行。有效预览与恢复按实际修改推进场景版本，未完成手势不会因恢复输入而继续

#### Scenario: Reject a coupled sample during a drag

- **WHEN** 聚光内锥已经接受合法预览，后续采样触及或超过外锥，随后正常释放
- **THEN** 越界采样给出原因，不改外锥和最近合法值。正常结束只记录首值至最后合法值的净变化，若没有接受过变化则无新增记录

### Requirement: Edit object colors in an explicit color space

材质与灯的颜色 SHALL 同时提供线性数值和可展开选择的显示色块。界面 SHALL 明示颜色域，色块由线性 RGB 转为 sRGB 显示，选择的显示色按逆变换写成线性 RGB。alpha 是独立线性分量。打开、查看或关闭选色器不将显示精度写回。超出普通显示范围但字段允许的值 SHALL 保留线性编辑能力并提示显示限制，不能因显示限幅而被改写。

#### Scenario: Pick mid-grey without changing opacity

- **WHEN** 用户在基色选择器选择归一化 sRGB 灰度 0.5，保留原 alpha，再撤销重做和保存重开
- **THEN** 线性 RGB 约为 0.214，未调的 alpha 不变。显示色块与该线性值相符，单次颜色手势只占一条记录，重开不重复转换

#### Scenario: Inspect an out-of-display-range specular factor

- **WHEN** 用户展开含大于 1 的合法线性镜面颜色分量的色块，再原样关闭，并查看一盏灯的颜色与强度
- **THEN** 镜面颜色的显示限制可见，原分量仍可精确查看和输入，未产生新历史。灯色保持线性，光度强度继续独立使用 lux 或 cd

### Requirement: Inspect and edit grouped material layers and texture slots on the original primitive

对象页 SHALL 保留当前材质支持的全部常用及扩展字段、适用槽和限制说明。每槽分别标识图像来源或缺席、用途和颜色或通道解释、适用的采样器、UV 集与变换及其覆盖状态。继承图像时仍可独立修改采样设置。无有效 UV、切线、字段资格或组合不支持时 SHALL 明示限制或拒因，保持原值和历史，并保留合法的恢复入口。当前请求与实际参与着色的结果始终可区分。

确认修改后的项目纹理路径 SHALL 只向该实例、固定模型版本、源 Primitive 和槽发起一次来源请求。等待期间沿用已接受值。请求、文档、原目标和原来源均有效时才可合入最新采样设置，经校验接受后按净变化记录一次。切换查看对象不能把已确认请求改投新对象。取消、同槽清除、取代、目标退役或文档失效后 SHALL 丢弃迟到结果。失败保留已接受状态，原目标仍在时可就地修正路径重试。

#### Scenario: Inspect existing layers and unavailable combinations

- **WHEN** 用户查看清漆与薄膜联用的实例，再查看继承 IOR 为零的材质、Unlit 和受限的 BLEND 组合
- **THEN** 适用分组、覆盖和重置可达，兼容 IOR 只读，Unlit 显示实际作用范围。受限组合有原因和可行的恢复入口，诊断帧或其它实例的成功不会确认当前层已受光

#### Scenario: Change sampling on an inherited image

- **WHEN** 用户在继承基色图像的槽修改采样器和 UV 偏移，比较线性数据槽，再尝试缺失的 UV 或无法取得切线框架的法线槽，最后重置基色槽
- **THEN** 图像继承与采样覆盖同时可辨，颜色与数据用途不混用。不可用项无法误写，整槽重置只撤去该槽覆盖，重放及重开与实际采样一致

#### Scenario: Confirm a texture and navigate while it loads

- **WHEN** 用户输入有效的 `Assets/Textures` 项目路径后转到另一字段，加载期间完成其它合法编辑并查看同源另一实例
- **THEN** 仅发起一次请求。成功只写回原槽且保留其间已接受的其它编辑。CPU 等待、场景接受和匹配的正常画面可以区分，当前查看的另一实例不受影响

#### Scenario: Correct a failed path or retire a pending source

- **WHEN** 用户提交越界路径或解码失败的图像，修正后在等待期间取消、重置同槽或改用另一个来源，旧请求随后完成
- **THEN** 可定位失败的槽和原因并修正。旧请求不产生覆盖或历史，即使该槽原先没有覆盖也不迟到回填。只有仍合格的新请求能产生新编辑

### Requirement: Assign project images to the intended material slot or world

拖放、选择器、适用菜单和原路径入口 SHALL 使用相同的项目读取、目标校验、状态提示和历史规则。只接受受支持的 `Assets/Textures` PNG/JPEG 和 `Assets/Environments` EXR，按目标类别区分。等待时保留已生效值，可定位并取消原操作。只将合格的新确认作为替代请求。每次成功的净变化 SHALL 形成一笔可撤销、可重做的编辑，保留 v1 的项目相对引用。仅查看、无净变化、拒绝、取消、取代或失效不得产生相应编辑或清除可重做历史。CPU 完成、创作值已接受与当前画面实际采用须可区分。

对象页 SHALL 标出当前实例及源 Primitive 可接收的各材质槽、颜色域、通道和实际 UV 解释。以目标槽用途解释图像，保持已接受的采样器、UV 集和变换。无合格 UV、切线条件不满足、组合受限或类型不符时说明原因并保留原值。已确认的来源只在原实体代、固定模型、槽、原绑定和请求仍匹配时合入该槽的最新合法设置。改看另一对象不得重定向已确认请求。

World SHALL 无须实体选择即可设置环境，明确标识背景天空与照明。初次设置沿用两项均开的现有默认值，替换时保留当前合法用途、朝向和倍率。不得用预览曝光代替环境或主 View 参数。用途至少开启一项，移除仍为独立操作。

#### Scenario: Interpret one image differently in two slots

- **WHEN** 对共享模型的两个实例，向其中一个 Primitive 的基色和金属粗糙度槽分别拖入和选取同一张有通道标记的图像，等待期间修改合法采样设置并改看另一实例
- **THEN** 只有原目标改变，基色 RGB 按 sRGB、覆盖 alpha 按线性解释，线性 G 和 B 分别表示粗糙度和金属度。保留各自最新采样，另一实例和源模型不变。单次撤销仅回退最后完成的编辑

#### Scenario: Refuse or invalidate a texture assignment

- **WHEN** 向缺 UV 或无合格切线的受限槽尝试指派，向颜色槽拖 EXR，或在合法请求完成前清除同槽、替换来源、换固定模型、删除后撤销或取消
- **THEN** 不可接收时给出目标和原因，无改投或迟到回填。旧请求不覆盖新操作，失败可重新选择，原合法覆盖或继承状态仍按各次已接受编辑生效

#### Scenario: Assign and replace an environment without changing the shot

- **WHEN** 无选择时拖入有效 EXR，随后只保留照明并改动朝向、倍率，再用菜单和选择器换源，撤销、重做并另存重开
- **THEN** 首次可核对天空与照明，换源保留最新设置。每次只改场景环境，标定、请求用途及匹配普通帧的实际用途可查，主 View 曝光、雾和灯不变。重开可恢复同一项目引用与设置

#### Scenario: Discard an obsolete world request

- **WHEN** 已有环境时选中损坏或分类越界的输入，或在新 EXR 就绪前移除环境、取消、取代或更换文档，旧结果随后返回
- **THEN** 只有合法且未失效的操作能修改原场景。未被替换的既有环境可继续使用，主动移除不会被回填，失败不伪装成新图已绘制
