# Spec Delta

## ADDED Requirements

### Requirement: Persist the optional main view bloom request in scene v1

v1 `mainView.requested.bloom` SHALL 为可省略对象。省略对象时 SHALL 恢复和新 View 相同的 Off、阈值 `1.0` 和强度 `0.10`。对象存在时 SHALL 包含 `quality` (`off`、`low` 或 `high`)、`threshold`（有限数字，范围 `[0, FP32_MAX]`）和 `intensity`（有限数字，范围 `[0, 1]`）。Save 和 Save As SHALL 保存同一文档快照的完整合法请求。仅整组请求等于默认值时 SHALL 省略对象，关闭时仍 SHALL 保存已编辑的非默认参数。当前有效状态、层数、预曝光阈值、资源、票据及离屏 View 请求 SHALL 保持运行期归属。

合法的 Bloom 请求 SHALL 随完整文档事务恢复，效果由匹配的新正常帧确认。未知质量、缺失或未知成员、显式 `null`、错误类型及非法数值 SHALL 以相应 JSON 路径诊断并拒绝整个文档候选。

#### Scenario: Restore enabled and inactive bloom requests on reopening

- **WHEN** 打开省略 Bloom 的旧 v1 文件，修改阈值和强度后保存已启用的 High，再以 Off 但保留所调参数保存，并分别重开两个文件
- **THEN** 旧文件以默认值打开。后两份文件分别恢复各自档位和完整参数，实际生效等待匹配的输出。以整组默认值保存时可读取的 v1 文档省略 `bloom` 对象。

#### Scenario: Reject an invalid bloom object atomically

- **WHEN** 已有活动文档时尝试打开具有未知档位或非法强度的 v1 候选，同一边界也收到非对象值、缺失字段、显式 `null` 或在 JSON 建树前发生数值上溢的对象或成员
- **THEN** 诊断指向文件及 `mainView.requested.bloom` 中出错的路径，先前的 Scene、合法 View 请求、活动路径和接受输出依现有失败恢复合同继续使用。
