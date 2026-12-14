# Spec Delta

## ADDED Requirements

### Requirement: Prefer eligible discrete GPUs for a Vulkan window

Vulkan 窗口宿主 SHALL 优先尝试独立显卡，在独显组及其余候选组内保持原枚举顺序。类型只决定优先级，各候选 SHALL 独立满足已有设备、队列、窗口及实际启用要求。普通拒绝后 SHALL 释放该候选已取得的资源并继续尝试，设备或表面丢失仍按原有失效协议终止。诊断 SHALL 保留原枚举身份。没有合格候选时显式 Vulkan 请求 SHALL 失败并报告首个实际拒因，不能切换到其他后端。

#### Scenario: Prefer a later discrete GPU when both GPUs qualify
- **WHEN** 同一窗口可由先枚举的核显和后枚举的独显分别完整支持
- **THEN** 选用独显，设备、队列和窗口回执都来自该独显。同组有多台合格设备时选用其中最先枚举的一台

#### Scenario: Use an eligible integrated GPU after ordinary rejections
- **WHEN** 没有独显，或独显因普通能力缺项而被拒绝，核显独立满足同一窗口的全部要求
- **THEN** 选用合格核显，已尝试的失败候选有相应原因，核显不继承其他设备的启用状态或资源

#### Scenario: Reject Vulkan when no candidate qualifies
- **WHEN** 显式选择 Vulkan 且所有候选都缺少必要条件，即使 OpenGL 可用
- **THEN** 进程退出 1 并保留首个实际拒因与可用的原候选编号，无窗口工作采纳、无自动后端切换，清理后允许再次启动
