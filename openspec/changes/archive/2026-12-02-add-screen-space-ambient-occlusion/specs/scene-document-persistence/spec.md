# Scene Document Persistence Delta

## ADDED Requirements

### Requirement: Persist the main View ambient occlusion request

v1 `mainView.requested.ambientOcclusion` SHALL 为可省略的请求对象，缺席时使用新建主 View 的缺省 AO 请求。对象存在时 SHALL 完整包含布尔 `enabled`、字符串 `quality`（`low`、`medium` 或 `high`）与主 View AO 请求合同内的有限数值 `radiusMeters`、`biasMeters` 和 `intensity`。错误类型、未知或缺失成员、未知质量、`null` 或超出合法域的值 SHALL 报告字段原因并拒绝完整 Open 候选。

保存 SHALL 捕获主 View 当前合法请求及对应文档 revision，所有请求值均为缺省时允许省略对象。Open SHALL 在同一文档事务恢复请求。实际 AO 状态、原因、回执、预览选择、图资源及其它 View 的 AO 请求归运行期管理。

#### Scenario: Restore the AO request independently of a pending or neutral frame

- **WHEN** 打开未含 AO 对象的 v1 文档，编辑一套合法非默认 AO 参数，在普通图仍待确认或当前采用中性退路时保存并重开
- **THEN** 初次打开采用默认关闭配置。重开恢复保存快照中的全部请求字段，实际 AO 由匹配的正常提交重新确认。

#### Scenario: Reject an invalid AO object without publishing a partial document

- **WHEN** v1 文档给出非法质量、非法 radius/bias 组合或空值 AO 对象
- **THEN** Open 提供对应字段的拒绝原因，活动 Scene、路径、主 View 请求和已接受输出保持有效。
