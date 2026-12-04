# Spec Delta

## ADDED Requirements

### Requirement: Own a typed height fog medium on the scene

Scene SHALL 允许添加、修改或移除一项可缺省的世界高度雾介质。介质 SHALL 独立于 HDR 环境源、间接照明和天空用途。字段 SHALL 包含有限的有符号基准高度（m）、有限非负的基准消光系数（m⁻¹）、有限非负的高度衰减系数（m⁻¹）、有限严格正的最大雾程（m）和三通道的有限非负相对散射辐亮度。高度衰减的正值及最大雾程 SHALL 可表示为有限 FP32 正规数，散射通道值 SHALL 在 `[0, 65504]`。显式零消光和零高度衰减各按介质的消光与高度语义保存。

介质 SHALL 由现有 Scene 事务原子更新。有效变更及 Undo/Redo SHALL 同步推进该 Scene 的文档和静态渲染内容版本，供各 View 在下一次冻结工作读取该介质。相机、环境源及 View 独立档位按其各自 owner 管理。非法、同值或目标退役的命令 SHALL 沿既有编辑合同保持当前介质、版本及历史。

#### Scenario: Edit and replay a medium without an environment source

- **WHEN** 在没有 HDR 环境源的活动 Scene 添加带有效参数的雾介质，修改高度，再撤销与重做，并尝试提交非法距离
- **THEN** 各有效应用和重放恢复正确的介质与 Scene 版本，随后准备的 View 可读到相同的新静态内容。非法距离给出字段原因，介质、版本及历史保有上一有效值。
