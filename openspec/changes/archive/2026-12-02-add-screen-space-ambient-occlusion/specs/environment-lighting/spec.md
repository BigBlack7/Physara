# Environment Lighting Delta

## MODIFIED Requirements

### Requirement: Evaluate the configured environment in the current working color domain

环境照明 SHALL 用同一环境逆旋转变换 SH9 的着色法线与镜面查询方向，并按匹配烘焙 profile 的过滤后感知粗糙度选择有效 mip。间接漫反射 SHALL 使用共享漫反射色和 `1−E`，镜面 SHALL 使用预滤波环境及 `E×C`。缺席的材质或屏幕遮蔽 SHALL 提供单位可见性，材质 AO SHALL 只调制间接照明。颜色合成 SHALL 保留直接光和自发光的各自贡献。间接光和天空在求值得到的线性 HDR 中各应用一次源标定倍率、环境强度和当帧预曝光。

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
