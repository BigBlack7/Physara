# Spec Delta

## ADDED Requirements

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
