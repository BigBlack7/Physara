# Spec Delta

## MODIFIED Requirements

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

## ADDED Requirements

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
