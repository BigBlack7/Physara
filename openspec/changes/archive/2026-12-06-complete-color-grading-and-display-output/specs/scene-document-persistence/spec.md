# Spec Delta

## ADDED Requirements

### Requirement: Persist the optional main view color grading request in scene v1

v1 `mainView.requested.colorGrading` SHALL 为可省略对象。省略时 SHALL 恢复新建主 View 的中性值，即 `temperature = 0`、`tint = 0`、`contrast = 1`、`saturation = 1`。对象存在时 SHALL 具有这四个字段，其有限合法数值域沿用 View 调色请求合同。Save 与 Save As SHALL 捕获完整合法请求及其文档版本，整组为中性时 SHALL 省略对象。调色实际生效值、LUT 数据与资源代、阶段结果、接受票据和其它 View 的请求 SHALL 由运行期状态提供。

合法对象 SHALL 随完整文档事务恢复。显式 `null`、非对象值、缺失或未知成员、字段类型错误、解析溢出和不在请求域的值 SHALL 拒绝完整候选，并报告源文件与对应对象或字段的 JSON 路径。当前活动文档、View 请求及上次可读输出 SHALL 沿用已有 Open 失败恢复合同。

#### Scenario: Round-trip the authored grade before rendering accepts it

- **WHEN** 打开省略调色对象的旧 v1 文档，在新物理画面仍等待时保存一组合法非中性设置并重新打开，之后恢复中性并再次保存
- **THEN** 旧 v1 使用 D07 中性调色，重开恢复保存快照的四项请求，有效值等待新文档的匹配物理图确认。恢复中性后的 v1 省略调色对象

#### Scenario: Reject an invalid color grading field without replacing the active document

- **WHEN** 已有活动场景，打开含非法调色对象或字段的 v1 文件，包括在建树前发生数值上溢的调色成员
- **THEN** 失败报告指出文件及 `mainView.requested.colorGrading` 中的出错位置，保留原场景、主 View 请求、活动路径及其已有可读输出
