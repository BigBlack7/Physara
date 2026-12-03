# Spec Delta

## ADDED Requirements

### Requirement: Apply contact visibility to the admitted main directional contribution

普通 Direct Lighting 与 Physical Lighting SHALL 在 Forward、Forward+ 和 Deferred 的受光 OPAQUE/MASK 上，仅对当前 View 已准入的主方向光及其名义级联接收区间，将该灯经过 Hard 或 PCF 和级联过渡的阴影图可见性与配对的接触可见性相乘一次。只有本次实际获准的灯和完整表面配对时才可使用接触结果。无有效接触输入的情况 SHALL 使用因子 1，保留当前灯的阴影图查询及光照。

额外方向光、局部灯、天空、自发光、环境与材质 AO SHALL 沿用各自的求值。Refractive 与 BLEND 的自身着色 SHALL 继续使用各自的直接阴影约定，读取透明前背景时按既有背景合同取得已着色的不透明颜色。级联及单局部灯诊断 SHALL 继续交付其阴影图的覆盖、过渡和过滤结果。

#### Scenario: Distinguish screen occlusion from a map and another light

- **WHEN** 同一受光 View 的主方向光在固定接收点具有可辨认的 Hard 或 PCF 阴影图值，且同场存在额外光源和环境项，并比较屏幕接触命中、未命中和画外 caster 标样
- **THEN** 只有匹配灯的受光不透明直接反射符合该阴影图值乘接触因子。画外 caster 继续由阴影图遮挡，超出名义级联接收区间的照明使用单位接触因子。额外灯、环境、材质 AO、自发光和自有透明光照可用各自的对照解释。
