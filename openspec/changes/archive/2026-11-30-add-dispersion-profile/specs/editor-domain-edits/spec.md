# Spec Delta

## ADDED Requirements

### Requirement: Author and inspect dispersion with the matching view quality

物理 Inspector SHALL 对具有受支持体积配方的静态实例提供原始无量纲 `20/Abbe` 数字编辑、显式零和恢复继承。提交 SHALL 匹配当前文档、实例和源 Primitive，通过与 Scene 恢复相同的数值及最终配方验证。合法修改、撤销和重做沿现有事务。非法草稿或依赖不成立的最终配方 SHALL 提供原因并保有已接受的值和编辑历史。

View Settings SHALL 提供 `Single IOR` 和 `RGB` 两项质量选择，沿主 View 的字段事务及撤销重做生效。面板 SHALL 同时显示最新合法请求、匹配的有效质量或其不可用状态及原因。Inspector SHALL 区分固定源支持、实例原始值和当前目标实际接受的配方。目标色散记录 SHALL 与该 View 的 Scene 内容、固定模型版本、实体代、Primitive、受光路径、Shader 代和提交票据对应。薄壁退路、无适用 Draw、待确认和诊断输出各显示实际状态。上次可读普通帧可按其原身份显示。

#### Scenario: Override a positive source without losing inheritance or history

- **WHEN** 两个实例共用正色散体积，编辑其中一个为 0、恢复继承并撤销重做，随后确认不能交付的数字草稿
- **THEN** 编辑只影响指定实例，合法操作各自恢复其稀疏状态和受光请求。非法输入保有先前实例值和历史并报告原因

#### Scenario: Show the requested quality and the matching accepted draw

- **WHEN** 所选目标已有 RGB 正常受光输出，用户切换 Single IOR 后进入待准备或诊断，另一路 View 先接受新的质量，再恢复本路正常受光
- **THEN** View Settings 显示本路当前请求及实际状态，旧画面仍带原档位和票据。另一 View 的结果不确认本路目标，本路匹配的正常输出确认其新档位和实际 Draw
