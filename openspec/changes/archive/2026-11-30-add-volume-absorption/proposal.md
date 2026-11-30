# Proposal

## Why

[D13-T04 · 实现 volume 吸收与厚度](../../../../Docs/Developments/D12-D13-Materials.md#d13-t04) 接续已验收的薄壁透射，让标准 glTF/GLB 玻璃在相同透射因子下随介质颜色、厚度和实例大小产生不同的折射与吸收。D13-T03 已提供三路共用的 Refractive 后段、透明前背景和逐灯透射，本包在这些消费者上交付有厚度的静态材质。 [前置验收](../2026-11-30-add-transmission-refraction/tasks.md#final-verification) · [材质合同](../../../../Docs/Architecture.md#materials) · [透明合同](../../../../Docs/Architecture.md#transparency)

## What Changes

- 导入 `KHR_materials_volume` 的厚度、线性 G 厚度纹理、线性衰减色和世界衰减距离。按固定源材质报告标准排斥、透射依赖、合法零效果及 required/optional 的实际结果。场景 v1 和物理 Inspector 保存、编辑并恢复实例稀疏值，区分继承、零厚度和显式无限距离。 [Khronos Volume 规范](https://github.com/KhronosGroup/glTF/blob/7cee0fcddd5730e90d488bfb5aa2e52171483dde/extensions/2.0/Khronos/KHR_materials_volume/README.md)
- 用当前实例的世界变换估计 Snell 折射位移及世界光程。支持等比缩放和已登记的非等比近似，遇到有效剪切时明确报告并交付可用的薄壁结果。固定源与其他实例各自保有原输入。
- 在共享 Refractive 阶段，用同一体积出口及 Beer–Lambert 系数求背照逐灯透射和背景/环境透射。保留介质 IOR/specular、金属份额、未透漫反射、自发光及 OPAQUE/MASK 的覆盖合同。沿 D13-T03 有限组合交付，普通透射和体积可与其他合法材质在同场绘制。
- 三种不透明路径共用折射顺序、背景和后段遮挡。用有效矩形、透明前深度和环境退路约束投影后的屏幕样本，记录每路 View 实际提交的体积或薄壁角色。范围为单样本 Physical Lighting 的静态闭合介质表面近似。波段色散由 D13-T05 交付，统一 CompositeOutput 及阶段出口由 D13-T06 交付。 [后续工作包](../../../../Docs/Developments/D12-D13-Materials.md#d13-t05)

## Capabilities

### New Capabilities

沿用以下已采纳的能力路径。

### Modified Capabilities

- `static-gltf-import` 增加 volume 字段、依赖、纹理和固定源支持报告。
- `scene-document-persistence` 增加场景 v1 的稀疏厚度、衰减与槽覆盖。
- `editor-domain-edits` 增加带单位的体积编辑及与当前目标、View 对应的生效信息。
- `static-surface-evaluation` 增加体积边界、按实例计算的世界光程和透射吸收语义。
- `punctual-lighting` 增加体积出口处的局部灯求值、可见性和透射吸收。
- `shadow-planning` 将体积出口纳入有限局部阴影接收域，按外锥覆盖判定聚光影图准入。
- `environment-lighting` 增加共享体积光程下的屏幕/环境辐亮度替换与吸收。
- `static-forward-rendering` 增加体积投影、透明前深度门槛及混合薄壁和体积时的共享颜色合成。
- `view-preparation` 增加每路活动体积资源与实例降级的实际接受记录。
- `shader-generation-reload` 增加体积角色的接口、采样资源与完整代准入。

## Impact

Asset、Scene 与 EditorSession 贯通源输入及实例覆盖，Physical Inspector 读取同目标的有效配方与 View 回执。静态 Draw 与生成的 StaticForward 接口交付实例尺度和材质数据，共享 Material、Lighting 及 Refractive 后段消费这些数据。体积读既有透明前深度，Refractive 继续写先前分离的后段深度。验收需要本机 OpenGL 的真实 HDR/深度读回、配对的三路冻结输入及现有 A/B 审查闭环。 [构建入口](../../../../Docs/Build.md) · [审查流程](../../../../AGENTS.md#review-loop)
