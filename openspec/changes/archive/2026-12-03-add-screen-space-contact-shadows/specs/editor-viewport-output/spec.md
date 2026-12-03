# Spec Delta

## ADDED Requirements

### Requirement: Edit and inspect contact shadows for the main view

主 View 的 Renderer 阴影设置 SHALL 提供 Off、Low 和 High 档位。编辑 SHALL 随当前 Scene、View 和既有文档编辑许可提交。面板 SHALL 区分请求档位、本轮不可用原因和该 View 最近正常颜色实际接受的档位。有效记录 SHALL 可辨认其灯、追踪步数上限、工作量和提交来源。尚无匹配的普通接收记录时，面板 SHALL 显示未确认状态。显示或隐藏面板 SHALL 只改变 UI 构建。

#### Scenario: Distinguish an unavailable request from accepted contact work

- **WHEN** 编辑器主 View 请求 High，而当前无有效主方向光组，随后以相同请求接受一帧带接触追踪的普通颜色
- **THEN** 前一状态显示 High 请求、当前原因与真实中性或未确认的接受状态。后一状态显示与本次颜色票据匹配的灯、High、16 步上限和接受工作量。
