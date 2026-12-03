# Spec Delta

## MODIFIED Requirements

### Requirement: Evaluate the configured environment in the current working color domain

环境照明 SHALL 用同一环境逆旋转变换 SH9 的着色法线与镜面查询方向，并按匹配烘焙 profile 的过滤后感知粗糙度选择有效 mip。间接漫反射 SHALL 使用共享漫反射色和 `1−E`，环境镜面分量 SHALL 使用预滤波环境及 `E×C`。缺席的材质或屏幕遮蔽 SHALL 提供单位可见性，材质 AO SHALL 只调制间接照明。颜色合成 SHALL 保留直接光和自发光的各自贡献。来自环境贴图的间接光和天空在求值得到的线性 HDR 中各应用一次源标定倍率、环境强度和当帧预曝光。

正常单样本 Physical Lighting 的合格 OPAQUE/MASK 片元 SHALL 从已配对的本 View 不透明光照输入取得屏幕可见性。共享间接光入口 SHALL 使用一次 `min(materialAo, screenAo)`。现有多反弹漫反射可见性和各间接镜面波瓣可见性 SHALL 各按自己的模型使用这个合并值。直接光及 shadow map 可见性、自发光、Unlit 与天空 SHALL 独立于屏幕 AO。BLEND 与 Refractive 的自身着色 SHALL 使用单位屏幕可见性。合成或折射采样仍可读到已经完成间接遮蔽的背景辐亮度。

#### Scenario: Rotate and scale an asymmetric environment

- **WHEN** 固定物理表面和相机位置，依次改变非对称环境的朝向、强度及 View 曝光补偿
- **THEN** 漫反射、镜面和天空方向符合该朝向，只有环境分量随环境强度成比例变化，物理光照各分量在工作格式可表示范围内随 +1 EV 翻倍

#### Scenario: Restore unit visibility when occlusion inputs are absent

- **WHEN** 固定灯、材质和环境，仅切换带已知非单位遮蔽值的材质 AO 和缺席 AO 槽
- **THEN** 缺席槽对应单位可见性，间接光符合各自的遮蔽输入，直接光和自发光在两次读取中一致

#### Scenario: Combine material and screen visibility once across the opaque paths

- **WHEN** 固定日照及环境配置、曝光、相机与布局，三条路径依次渲染有局部遮挡的核心和扩展接收面，并使用材质 AO 分别小于和大于实际屏幕可见性的样点和无屏幕遮蔽对照
- **THEN** 三路在同一可见表面使用两者的较小值进入既有间接漫反射和镜面响应。无遮挡处使用正确的材质响应，关闭 AO 或强度为零时得到原单位屏幕输入。直接照明、阴影、自发光、Unlit 及天空的各自贡献保持其独立语义。后段透明片元沿同一背景输入对照时得到原有自身着色。

## ADDED Requirements

### Requirement: Replace only the eligible isotropic base environment reflection

三条不透明路径及其合格受光扩展 SHALL 在相同单位、曝光及基底模型下混合过滤的屏幕入射量和环境镜面。设过滤输入为预曝光预乘 RGB 和权重 A，基底镜面 SHALL 等于 `EnvBase × (1−A) + RGB × BaseResponse`。EnvBase 已包含环境标定，BaseResponse 为该基底实际使用的 DFG 与能量补偿；基底镜面 AO 和上层衰减在两项上按相同合同各应用一次。RGB 已含置信度及当前预曝光。环境强度和源标定只作用于环境来源。没有有效屏幕输入时交付匹配的完整环境响应。

合格的 IOR/specular、薄膜、清漆和 Sheen 材质 SHALL 按片元实际基底使用这个结果。独立的清漆和 Sheen 环境项保有自己的法线、权重和强度。活动各向异性基底保留其 bent-reflection 环境近似；实际退回各向同性的纹素可按其资格参与。直接光、阴影、间接漫反射、自发光与天空沿原合同求值。Refractive 和 BLEND 自身着色使用中性 SSR，它们可看到已受反射影响的本帧不透明背景。

#### Scenario: Resolve partial confidence on a layered isotropic base

- **WHEN** 可区分的环境和屏幕有色入射共同照亮带清漆或 Sheen 的各向同性基底，在三条路径上读取同一实际表面的部分置信度样点及匹配 Off 对照
- **THEN** HDR 的基底变化符合上述一次加权及衰减，独立上层环境项保有原响应。用环境强度不同且各自已建立历史的发光目标对照时，屏幕来源的发光贡献仍只按该次曝光换算。

#### Scenario: Preserve fallback lobes and independent transparent shading

- **WHEN** 同一图中含有效各向异性、退回各向同性的纹素、Unlit 遮挡和后段透明，并有合法 SSR 命中
- **THEN** 获准纹素可改变基底环境镜面。各向异性基底、Unlit 自身颜色和透明自身的着色仍符合各自独立对照；Unlit 可向另一合法反射提供有覆盖的辐亮度。
