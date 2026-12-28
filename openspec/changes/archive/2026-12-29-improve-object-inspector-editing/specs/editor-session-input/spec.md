# Spec Delta

## ADDED Requirements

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
