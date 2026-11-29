# Proposal

## Why

当前静态 glTF 导入和场景文档已保留 `alphaMode=BLEND`，Renderer 仍跳过这类 Primitive，Inspector 也只提供 OPAQUE 和 MASK 编辑。本次交付 [D13-T01](../../../../Docs/Developments/D12-D13-Materials.md#d13-t01)，让核心半透明材质在 D12 已验收的三条不透明路径上共用一个有序的 HDR 合成后段。

## What Changes

- 在 Windows OpenGL 单样本配置中交付核心 metallic-roughness 和标准 Unlit 的 BLEND。复用有效实例材质、共享光照、自发光和阴影接收。需要 D12 扩展着色家族的 BLEND 组合按固定源槽报告受限原因。
- 按每个 View 的稳定相机空间深度远到近排序，同深由稳定 Primitive 身份定序。只按相邻兼容项合批。
- 在不透明、辅助颜色和天空之后，以预乘覆盖率合成 RGB。BLEND 只读 Reverse-Z 深度，继承工作色的几何覆盖标记，显示链消费合成后的工作色。覆盖率 alpha 与光学透射率分别解释。
- Inspector 提供兼容材质的 BLEND 模式编辑和继承恢复，按实际接受的 View、目标与票据说明混合角色、跳过原因和 Primitive 排序的质量限制。沿用场景 v1 的稀疏覆盖与撤销重做。
- 折射背景 mip、透射、体积和色散按 [D13-T02 至 T05](../../../../Docs/Developments/D12-D13-Materials.md#d13-t02) 逐包交付，统一透明链的阶段出口在 [D13-T06](../../../../Docs/Developments/D12-D13-Materials.md#d13-t06) 验收。

## Capabilities

### New Capabilities

沿用既有能力目录。

### Modified Capabilities

- `static-forward-rendering` 交付核心 BLEND 路由、稳定排序和三路径共享颜色合成。
- `static-surface-evaluation` 定义覆盖率、预乘和双面求值的 BLEND 合同。
- `core-gbuffer` 明确受支持的 BLEND 由后段颜色消费，核心及辅助表面只记录 OPAQUE 和 MASK。
- `view-preparation` 把透明颜色需求和产出纳入同一 View 的计划准备、裁剪及提交确认。
- `editor-domain-edits` 交付 BLEND 编辑，并按当前目标的正常帧报告实际合成状态。

## Impact

涉及 Renderer 的静态 Draw、材质 GPU 编码和 Pipeline、共享组图及 View 接受记录，Shader 的共享覆盖与颜色入口，以及 Inspector、现有实例编辑与场景读写链。使用现有 RHI BlendState、图访问和提交接口，以及现有 Shader 包工具链和场景文档版本。
