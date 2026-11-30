# Spec Delta

## ADDED Requirements

### Requirement: Evaluate the thin transmission contribution of the matching light

Refractive 颜色 SHALL 由共享逐灯求值消费同一冻结 View 的完整方向与局部灯列表，以薄壁 microfacet BTDF 计算背面入射的透射。方向、距离、范围及角衰减 SHALL 使用真实同点薄壁出入口与现有物理单位。透射使用定向几何侧、共享着色法线、有效 IOR 调制的粗糙度和背面入射余弦。反射与透射各自使用其入射方向和阴影查询权重；薄壁偏移按真实指向光源的几何侧确定。每一直接项 SHALL 计入一次其入射余弦、灯能量及本轮预曝光。

匹配影图存在时，透射能接收由原不透明或 MASK caster 提供的可见性。活动 Refractive 仅作为接收表面，常规灯影图的投射沿非折射材质合同。阴影保持常规可见性近似，环境替换与背景辐亮度沿间接光合同求值。

#### Scenario: Isolate back-side lighting and its current visibility

- **WHEN** 镜像双面薄壁材质前后分别有可区分的方向或有限局部灯。后方有可启闭的有效 caster，环境和输入背景辐亮度固定，另有零透射与一档曝光对照
- **THEN** 后方灯的可见差值由薄壁 BTDF 和该灯实际距离、方向及阴影决定，正面反射与其他项保持自身权重。边界角度的结果有限，未遮挡且可表示的逐灯响应按曝光比例变化。活动折射 Draw 无新增常规 caster 深度
