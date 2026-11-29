# Proposal

## Why

[D12-T05 · 实现 iridescence 薄膜 profile](../../../../Docs/Developments/D12-D13-Materials.md#d12-t05) 要交付随厚度与角度变化的标准薄膜反射。D12-T01 至 T04 已交付共享基底、清漆、sheen 和各向异性，当前导入仍将 `KHR_materials_iridescence` 视为未支持扩展，三条路径也缺少匹配的薄膜直接光与环境响应。 [T04 归档基线](../2026-11-28-add-anisotropy-material-profile/tasks.md#archive-closeout)

## What Changes

- 为静态 lit OPAQUE/MASK 导入 `KHR_materials_iridescence` 的强度、薄膜 IOR、两端厚度及两张独立的线性数据纹理。厚度以 nm 保存，支持合法反向插值。通过既有实例覆盖交付 Inspector、撤销重做和 v1 场景往返。 [锁定的 Khronos 扩展](https://github.com/KhronosGroup/glTF/blob/7cee0fcddd5730e90d488bfb5aa2e52171483dde/extensions/2.0/Khronos/KHR_materials_iridescence/README.md)
- 为核心及 IOR/specular 基底交付同一有限阶薄膜 Fresnel、介质能量预算和匹配的 IBL。按规范示例支持清漆覆盖薄膜的有限组合，沿用清漆自身的法线、粗糙度和对完整基底的透过率。 [材质合同](../../../../Docs/Architecture.md#materials) · [光照合同](../../../../Docs/Architecture.md#lighting)
- 在 Forward、Forward+ 和 Deferred 的 ForwardExtension 交付同一受光响应。沿用同一静态几何、MASK 覆盖、深度、阴影和 SurfaceAux，以有限角色、真实资源准入和三路径工作域 HDR 读回验收。 [静态几何](../../../../Docs/Architecture.md#geometry) · [计划与 Shader 就绪](../../../../Docs/Architecture.md#plan-readiness)
- 活动薄膜与活动 sheen 或 anisotropy 的联用按 required/optional 规则定位并拒绝或报告降级。阶段级组合和能力回归归 D12-T06，透明与光学透射归 D13。 [D12-T06](../../../../Docs/Developments/D12-D13-Materials.md#d12-t06) · [D13](../../../../Docs/Developments/D12-D13-Materials.md#dev-d13)

## Capabilities

### New Capabilities

### Modified Capabilities

- `static-gltf-import` — 薄膜标准字段、固定资源依赖、组合校验和实际 CPU 支持报告。
- `static-surface-evaluation` — 线性强度和厚度求值、共享薄膜 Fresnel 与直接光叠层。
- `environment-lighting` — 薄膜的视向等效 Fresnel 和匹配的间接能量响应。
- `static-forward-rendering` — 三条不透明路径的薄膜颜色、可见表面和实际交付条件。
- `shader-generation-reload` — 有限薄膜颜色角色和完整兼容代准入。
- `editor-domain-edits` — 实例薄膜编辑、组合校验、准备状态和实际受光身份。
- `scene-document-persistence` — v1 目标实例的稀疏薄膜参数与纹理设置。

## Impact

影响 Asset、Scene、EditorSession、Physical Inspector、Renderer 的材质与角色准备、生成 Shader ABI 和共享光照库。产品二进制及正式 Shader 包随同一 ABI 交付。薄膜使用现有 DFG、GGX 预滤波和 SH 产品。Deferred 沿用四个 GBuffer 附件和 D32，现有 v1 文档经同一入口恢复。 [开发包与前置](../../../../Docs/Developments/D12-D13-Materials.md#d12-t05)
