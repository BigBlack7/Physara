# Spec Delta

## ADDED Requirements

### Requirement: Author the scene medium and request per-view height fog

Inspector SHALL 在现有场景环境创作区允许添加、移除及编辑高度雾介质，并标出高度、消光、高度衰减、最大雾程和相对散射辐亮度的单位或颜色域。无环境贴图时该入口仍可用。View Settings SHALL 提供 Off 和 Analytic 的主 View 档位。Scene 介质编辑与主 View 档位 SHALL 分别提交给其 owner，沿用当前文档与目标身份、冻结和 Undo/Redo 的检查。有效离散编辑 SHALL 以实际字段变化形成一条历史；校验拒绝与同值输入沿现有编辑合同处理。

面板 SHALL 区分请求、目前准备状态和最近一次正常物理场景所接受的有效档位。尚无有效记录、关闭、缺介质、零密度、诊断范围、等待和准备失败 SHALL 以与本轮实际状态匹配的说明显示。界面 SHALL 明示该 profile 使用有限背景雾程和透明代表性深度近似。

#### Scenario: Edit fog from the current document and see the actual quality

- **WHEN** 用户在无环境贴图的活动 Scene 编辑有效介质、从 View Settings 请求 Analytic，在新色尚未被正常图接受时查看状态，并撤销和重做一次设置
- **THEN** 两项编辑各按所属文档请求重放，请求与已接受档位可辨。成功提交后面板才确认本次有效结果，界面给出当前限制；被冻结或过期的编辑沿原合同拒绝。
