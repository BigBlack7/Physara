# Spec Delta

## ADDED Requirements

### Requirement: Persist the optional main view depth of field request in scene v1

v1 `mainView.requested.depthOfField` SHALL 是可省略的字符串，支持 `off` 和 `physical`，省略时与新建主 View 同为 Off。Save 与 Save As SHALL 捕获主 View 已接受的请求及对应文档版本。保存 Physical SHALL 写出 `physical`，保存 Off 时 SHALL 省略字段。现有 `physicalCamera` 字段仍按其完整请求合同保存和恢复。其他 View 的请求、有效景深、旁路原因、派生 CoC 及其图资源与票据 SHALL 属于各自运行期状态。

格式合法的请求 SHALL 随完整文档事务恢复，当前相机及计划的可用性由新场景的帧确认。未知字符串、显式 `null` 和不匹配类型 SHALL 定位到 `mainView.requested.depthOfField`，拒绝整个文档候选。

#### Scenario: Restore the authored depth of field request before the first effective frame

- **WHEN** 打开省略景深字段的旧 v1 文档，在正交或尚未接受有效景深的主 View 设置 Physical 和合法的物理镜头请求，然后保存并重开
- **THEN** 第一次打开得到 Off，重开精确恢复请求及镜头数据，实际旁路或生效由新文档对应的正常输出确认。随后以 Off 保存时省略景深字段。

#### Scenario: Reject a malformed depth of field field atomically

- **WHEN** 打开包含未知景深值、显式 null 或错误字段类型的 v1 文件
- **THEN** 诊断定位文件和景深字段，旧场景、主 View 请求、活动文档路径和已接受输出继续按失败恢复合同生效。
