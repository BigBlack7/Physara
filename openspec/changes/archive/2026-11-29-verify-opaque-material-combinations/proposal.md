# Proposal

## Why

[D12-T06 · 完成扩展组合与能力回归](../../../../Docs/Developments/D12-D13-Materials.md#d12-t06) 是 D12 的阶段出口。T01 至 T05 已交付各自的标准材质响应及部分组合，当前导入摘要、颜色角色和面板仍按不同粒度报告支持情况，需要一次面向同一场景和实际设备的组合验收。 [阶段基线](../../../../Docs/Developments/D12-D13-Materials.md#dev-d12) · [T05 最终验证](../2026-11-29-add-iridescence-material-profile/tasks.md#final-verification)

## What Changes

- 确定 lit OPAQUE/MASK 的有限组合，覆盖 IOR/specular 基底、清漆、sheen、各向异性和薄膜，以及 `KHR_texture_transform`、`KHR_materials_emissive_strength` 与 `KHR_materials_unlit` 的适用范围。按已采纳合同报告规范排斥、required 组合拒绝和可用的 optional 降级。 [glTF 导入合同](../../../../Docs/Architecture.md#asset-import) · [材质合同](../../../../Docs/Architecture.md#materials)
- 用同一冻结场景比较 Forward、Forward+ 和 Deferred 的直接光、IBL、阴影、SurfaceAux 遮挡及最终深度。以合格参考图和可复算的 HDR、深度及表面分类结果作为组合验收证据。 [三路径合同](../../../../Docs/Architecture.md#opaque-shading) · [已有画质判据](../../../../Docs/Performance/ThreePathReference.md#quality)
- 核对正式 Shader 目录、反射和实际设备绑定上限。面板按固定源、当前配置的准备状态和匹配的正常接受票据显示能力。新代的编译或准备失败时维持完整旧代及其实际可用输出。 [准备与发布合同](../../../../Docs/Architecture.md#plan-readiness) · [验证合同](../../../../Docs/Architecture.md#tests)

## Capabilities

### New Capabilities

### Modified Capabilities

- `static-gltf-import` 更新所选源材质的扩展与组合支持报告，并明确标准排斥和产品范围外组合的处理。
- `view-preparation` 补充有限组合的三路径 HDR、阴影、表面覆盖、深度和历史验收合同。
- `shader-generation-reload` 明确组合颜色角色的有界准入、失败和发布如何影响可用状态。
- `editor-domain-edits` 按选中 Primitive 展示固定源支持、实例请求、准备原因和最后实际接受的组合角色。

## Impact

涉及 Engine/Asset 的模型导入与固定源报告，Scene 的有效材质边界，Renderer 的现有 Draw、View 与着色器准备，Engine/Shader 的有限目录，以及 Editor 的 Inspector 和现有 Renderer 诊断面板。沿用场景 v1、现有材质 ABI 和四个核心 GBuffer 附件，回归范围是 Windows x64 OpenGL 4.6 的单样本不透明路径。透明覆盖、transmission、volume 和 dispersion 归 D13。 [D13 范围](../../../../Docs/Developments/D12-D13-Materials.md#dev-d13)
