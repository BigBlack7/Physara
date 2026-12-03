# Spec Delta

## ADDED Requirements

### Requirement: Persist the optional main view reflection quality in scene v1

v1 场景文档 SHALL 识别可省略的 `mainView.requested.screenSpaceReflections`。缺省及显式 `"off"` 恢复 Off；`"low"`、`"high"` 分别恢复 Low、High。保存 Off 时省略该字段。Save/Save As SHALL 依据其捕获的主 View 请求快照写入。历史内容、采样相机快照、票据、退回原因、有效档位和离屏请求均属运行时状态。字段类型或取值非法 SHALL 使整个 Open 候选失败，保留当前文档、场景和 View 的已发布版本。

#### Scenario: Round-trip the request independently of the current capability

- **WHEN** 从无此字段的 v1 文件打开，在正交 View 中请求 High 后保存并重开，再尝试打开含非法字符串或非字符串字段的文档
- **THEN** 初次恢复为 Off，重开后恢复 High 并按当前相机重新解析能力。非法候选不替换正在编辑的文档或设置。再次保存为 Off 时该字段省略。
