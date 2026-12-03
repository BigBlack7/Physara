# Spec Delta

## ADDED Requirements

### Requirement: Attribute contact trace cost to the accepting view

帧统计 SHALL 能按 View 和普通颜色提交票据定位接触档位、实际存活的接触追踪 Pass 数、有效追踪栅格、每个接收点的步数上限以及接触可见性附件按描述符计算的逻辑字节。共享的基础深度 SHALL 按既有图资源口径统计。请求关闭或接受中性颜色时，接触专有工作量 SHALL 为零。拒绝或非普通颜色的输出 SHALL 保留各 View 上次普通接受的对应计数。

已有 GPU 计时 SHALL 保持非阻塞且带匹配的已接受图身份，时间范围是整个场景和 UI 图。步数上限与逻辑字节 SHALL 分别以计划上限和逻辑存储口径报告。

#### Scenario: Inspect tracked workload and the neutral receipt

- **WHEN** 主 View 先后以 Low、High 和 Off 正常交付，并有一个失败候选以及一路独立的离屏 View 同时工作
- **THEN** 每次普通接受的追踪输出及其 Pass、栅格和逻辑字节可与实际所属图对照，报告的上限分别为 8、16 和 0。失败和另一 View 的接受无法覆盖本路统计，既有 GPU 区间始终可追溯到实际计时图。
