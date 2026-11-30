# Proposal

## Why

[D13-T05](../../../../Docs/Developments/D12-D13-Materials.md#d13-t05) 需要让静态 glTF 体积材质能保留、编辑和呈现标准色散。已验收的 D13-T04 提供世界光程、透明前 HDR/D32 和逐灯及环境透射，但当前只求一个 IOR 的体积出口。 [D13-T04 验收](../2026-11-30-add-volume-absorption/tasks.md#final-verification)

## What Changes

- 导入并报告同材质声明的 `KHR_materials_dispersion`，按规范处理 volume 依赖和排斥。通过物理 Inspector 与 Scene v1 持久化原始 `20/Abbe` 实例值、显式零及继承。
- 正常单样本 Physical Lighting 提供两档 View 质量。默认 `RGB` 为活动体积求三波段 IOR、出口和吸收，`Single IOR` 沿现有体积光学。界面报告当前请求和匹配输出实际接受的档位。
- 三条不透明路径均在共享 Refractive 阶段交付色散。逐波段选择有效的背景 mip 或照明环境，逐灯使用对应出口及可见性，在统一预曝光域合成透射。普通薄壁、几何覆盖、透明前深度和后段透明顺序继续按现有合同交付。
- 以标准输入、强色散边缘和独立数值参考比较两档误差，并给出每片元取样及逐灯工作的上界。三路比较使用同一质量和冻结输入。 [材质模型](../../../../Docs/Architecture.md#materials) · [透明与折射](../../../../Docs/Architecture.md#transparency) · [能力状态](../../../../Docs/Architecture.md#capabilities)

## Capabilities

### New Capabilities

### Modified Capabilities

- `static-gltf-import` 定义标准色散输入、依赖和固定源支持状态。
- `scene-document-persistence` 定义实例色散覆盖与主 View 质量请求的 v1 编码。
- `editor-domain-edits` 定义色散编辑、质量选择和匹配目标的回执。
- `static-surface-evaluation` 定义单 IOR 与 RGB 的光学端点及各波段体积光程与透过率。
- `punctual-lighting` 定义逐波段直接透射的出口、局部灯可达性、阴影与贡献。
- `environment-lighting` 定义每波段背景和环境的替换份额、吸收与曝光。
- `static-forward-rendering` 定义三路共享折射的波段投影及冻结合成资源。
- `view-preparation` 定义每路 View 的质量准备、接受与历史兼容。
- `shader-generation-reload` 定义新增材质和 View 字段在体积冷、热候选上的准入。

## Impact

- 涉及 Asset 扩展识别、Scene 有效材质、Scene v1、编辑器材质与 View 设置、Renderer 静态材质编码和接收记录，以及共享 Shader 的体积光学、直接和间接透射。
- 正常渲染沿用 OpenGL 单样本的现有体积 Shader 角色、全灯列表、同一背景 mip 链及配对 D32。D13-T06 承接统一 CompositeOutput 和阶段出口回归，时域资源随实际消费者接入。 [D13-T06](../../../../Docs/Developments/D12-D13-Materials.md#d13-t06)
