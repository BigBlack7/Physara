# Spec Delta

## ADDED Requirements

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
