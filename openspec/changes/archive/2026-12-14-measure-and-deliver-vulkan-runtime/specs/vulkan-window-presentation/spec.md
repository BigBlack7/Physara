# Spec Delta

## MODIFIED Requirements

### Requirement: Prefer eligible discrete GPUs for a Vulkan window

Vulkan 窗口宿主 SHALL 先尝试硬件独显，再尝试合格核显。组内按同一宿主可核实的高性能偏好从高到低尝试，优先级相同或无可靠组内次序时保留原枚举顺序。性能排序不得取代准入。各候选 SHALL 独立满足已有设备、队列、窗口及实际启用要求，CPU、软件或身份不明的实现不得替代合格硬件。

普通准入拒绝后 SHALL 释放该候选已取得的资源并继续尝试。设备或表面丢失仍按原有失效协议终止。诊断 SHALL 保留原枚举编号、实际尝试次序、拒因及最终设备身份。没有合格候选时显式 Vulkan 请求 SHALL 失败并报告首个实际拒因，不能切换到其他后端。

#### Scenario: Prefer a later discrete GPU when both GPUs qualify
- **WHEN** 同一窗口可由先枚举的核显和后枚举的独显分别完整支持
- **THEN** 选用独显，设备、队列和窗口回执都来自该独显。同组内选用性能优先级最高的合格设备，等优先级时取原枚举靠前者

#### Scenario: Use an eligible integrated GPU after ordinary rejections
- **WHEN** 没有独显，或全部独显因各自的普通能力缺项而被拒绝，核显独立满足同一窗口的全部要求
- **THEN** 选用合格核显，已尝试的失败候选有相应原因，核显不继承其他设备的启用状态或资源

#### Scenario: Reject Vulkan when no candidate qualifies
- **WHEN** 显式选择 Vulkan 且所有候选都缺少必要条件，即使 OpenGL 可用
- **THEN** 进程退出 1 并保留首个实际拒因与可用的原候选编号，无窗口工作采纳、无自动后端切换，清理后允许再次启动

#### Scenario: Retain original identities while trying faster devices first
- **WHEN** 候选原编号依次为 0 号核显、1 号较低优先级独显、2 号较高优先级独显，2 号在当前 surface 上不满足呈现条件，1 号合格
- **THEN** 先记录 2 号的原始拒因并归还其资源，再启用 1 号。就绪消息、逻辑设备、队列和交换链均对应 1 号，未尝试 0 号。若同次枚举无可靠组内次序，则先试 1 号

#### Scenario: Preserve a terminal loss during candidate admission
- **WHEN** 高优先级候选在准备时报告设备丢失或表面丢失，即使仍有可用候选
- **THEN** 终止本次启动，保留对应候选和原生失效原因，按已取得的所有权清理，不尝试下一张卡
