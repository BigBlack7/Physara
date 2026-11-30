# Spec Delta

## ADDED Requirements

### Requirement: Admit refraction color roles with their actual sampling inputs

透射颜色角色 SHALL 按实际材质输入、UV、背景 mip 取样范围、静态几何和匹配的逐灯/DFG/环境/阴影资源验证生成接口、布局、绑定及真实设备限额。普通颜色、独立表面和影图各以其实际角色准入，备用或未选透射角色的完整 ABI SHALL 在候选 Shader 代发布前通过核对。零因子、无贴图的身份乘数及未消费纹理按各自槽需求交付。

冷包或源码候选的透射角色与运行 ABI 不兼容、资源槽不满足实际合同或超出可用预算时 SHALL 给出可定位原因。候选完整之前沿已有切换门槛保留兼容活动代。新活动代、引用资源与在途命令 SHALL 仍受既有帧工作预算及提交寿命保护。

#### Scenario: Reject an incomplete role and recover a complete color generation

- **WHEN** 冷准备或完整热候选缺少必需的透射槽或背景取样绑定，之后提供有同代且设备准入的完整包
- **THEN** 缺项角色被明确拒绝，旧活动代的合法用途继续出图。完整新代经预算推进后才交付当前 Refractive 颜色，已发帧保持原生命令所引用的布局及资源
