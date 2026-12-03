# Spec Delta

## ADDED Requirements

### Requirement: Persist the main View contact shadow quality

v1 场景文档 SHALL 在主 View 的 `mainView.requested.contactShadows` 保存接触阴影档位。字段可省略，读取缺省为 Off。存在时 SHALL 接受字符串 `off`、`low`、`high`，保存 Off 时省略该字段。当前灯和有效性原因、实际步数或成本、票据、附件与离屏 View 请求属于会话或图状态，文档 SHALL 只记录主 View 的合法请求。

读写 SHALL 沿用现有请求校验、Open 整体发布及 Save/Save As 快照边界。类型或值非法的字段 SHALL 导致整份候选文档校验拒绝，并保留当前已发布场景和 View 请求。

#### Scenario: Restore a saved quality while retaining older v1 documents

- **WHEN** 打开不含该字段的 v1 文档，将主 View 设为 Low 或 High 并保存重开，随后打开含非法档位的候选文档
- **THEN** 旧文档以 Off 恢复，重开时持久化档位随其它主 View 请求恢复。非法候选走现有打开失败路径，当前场景、请求和路径保持之前的已发布版本。
