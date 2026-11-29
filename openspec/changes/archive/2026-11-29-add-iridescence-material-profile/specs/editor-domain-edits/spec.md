# Spec Delta

## ADDED Requirements

### Requirement: Author and inspect iridescence on the selected static instance

Inspector SHALL 为兼容的 lit OPAQUE/MASK Primitive 提供薄膜因子、独立薄膜 IOR、以 nm 表达的两个厚度端点及两个线性数据纹理槽。用户 SHALL 能独立编辑、清除、撤销和重做单项覆盖，显式零可与继承值区分。提交与恢复 SHALL 用同一有效材质边界核对数值、纹理用途、有效 UV 和当前组合，包含能从任何参与层触发的组合冲突。失败 SHALL 定位到目标及原因，并保留当前已接受的实例状态、历史和可用帧。有效材质变化 SHALL 沿现有静态内容版本使相关不兼容历史失效。

Inspector SHALL 对照固定源版本及源 Primitive 显示实际导入支持或降级原因、当前有效薄膜输入和颜色等待或拒绝，并以该 View 的匹配正常受光票据确认实际薄膜颜色。联用颜色 SHALL 如实显示薄膜和清漆实际使用的组合角色。表面或诊断提交不得冒充新的受光交付。

#### Scenario: Edit sparse film properties and restore the same target

- **WHEN** 两个实例固定同一源模型，用户只在一个目标上更换薄膜槽、反向厚度端点和显式零因子，再逐项清除并撤销或重做
- **THEN** 目标的有效字段、颜色角色与接受票据跟随合法变更，不兼容历史按有效内容失效。另一实例和共享源使用各自原来的数据

#### Scenario: Keep accepted state when a film edit or a color request cannot be delivered

- **WHEN** 对已正常交付薄膜颜色的实例提交不兼容的槽或叠层变更，并在另一合法准备中等待颜色或交付独立诊断
- **THEN** 非法编辑保留已接受的覆盖和相关状态。等待或诊断可辨认，界面仍以最后匹配的正常颜色记录表示已交付的薄膜配置，固定源报告仍归属原模型版本
