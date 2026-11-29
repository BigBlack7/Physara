# Spec Delta

## ADDED Requirements

### Requirement: Admit the finite iridescence color roles with their actual bindings

产品 SHALL 为独立薄膜及薄膜加清漆交付两组有限的颜色角色，覆盖全灯或 Froxel、Direct 或 Physical 的环境需求及相应阴影配方。角色 SHALL 使用同一代的材质 ABI、强度与厚度片元纹理及采样器和实际需要的 UV。清漆联用角色 SHALL 同时满足现有清漆阶段接口和资源合同。薄膜角色的 Physical SHALL 使用现有 DFG 和相应的共享环境资源，其余角色仍按自身活动绑定准入。

打包与热重载 SHALL 检查这些角色的程序身份、匹配 ABI、阶段资源与 IO、绑定类型和设备限制。新候选 SHALL 验证当前未选的角色，并在记录的活动代与候选共驻预算和帧前工作预算内推进。整代成功才可在帧边界用于新正常提交。拒绝 SHALL 定位到程序和原因，并保留旧有效代及其可用结果。

#### Scenario: Deliver complete packaged and source-reloaded film roles

- **WHEN** 分别通过正式无源码产品包和真实 SourceReload 准备薄膜，源重载开始时仍有活动代，所用颜色涵盖最重的含清漆、IBL 与阴影角色
- **THEN** 对应阶段与设备绑定通过准入，合法候选在登记的共驻和帧前预算内整体发布，正常提交对应实际使用的代与角色

#### Scenario: Reject a missing required film slot in cold and unselected hot roles

- **WHEN** 一个冷包和一个尚未被 View 选中的热候选颜色角色，在相同 ABI 下缺少必需的厚度图绑定或其它必需活动项，随后提供完整修复候选
- **THEN** 冷准备和热准入各自报告角色和缺项，拒绝不完整颜色或候选，不破坏旧有效代与独立表面资格。恢复合法包后仅由匹配的正常提交确认新颜色
