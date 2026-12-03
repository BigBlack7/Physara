# Spec Delta

## ADDED Requirements

### Requirement: Admit reflection producers and opaque consumers from their active shader bindings

产品 Shader 冷准备与热候选 SHALL 以相同生成 ABI 核对 SSR 追踪、Gaussian 过滤和实际参与的环境镜面颜色角色。追踪须可读取本帧完整表面、上一份颜色与配对深度及两帧控制量；过滤须读取所声明的源级；获准的颜色角色须可采样正确的 RGBA 层级及 LOD 参数。各角色 SHALL 核对活动阶段、类型、图像和 sampler 配对、用途及设备限额。正常无 SSR 颜色和独立透明角色保持各自的绑定合同。AO、接触阴影、阴影图及 Froxel 的实际组合继续消费原有输入。

候选有缺项或接口不兼容时 SHALL 定位角色和资源，保留仍可用的完整旧代。成功切换以完整候选及当前需要的原生管线准备为准；反射历史资格由实际参与其生产的程序与输入决定。

#### Scenario: Reject a candidate with a missing history depth binding

- **WHEN** 保有能出图的完整代，给追踪角色提供丢失配对历史深度采样的候选包，分别经过冷准备和包含该角色的热重载准入，随后恢复完整包
- **THEN** 两个入口均定位到同一缺失的追踪输入；热候选被拒期间，旧代与兼容提交仍可用。恢复后按完整代及实际设备绑定准入，再以相应接受帧结算历史。
