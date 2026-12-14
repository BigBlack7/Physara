# Proposal

## Why

[D13-T06](../../../../Docs/History/Initial.md#d13-t06) 是 D13 的阶段出口。T01 至 T05 已交付排序混合、冻结背景以及薄壁、体积和色散折射。三条路径已共用这些阶段，当前接口分别交付最终工作色、透明前和折射后深度，需要明确合成配对并验证同场景结果。

## What Changes

- Forward、Forward+、Deferred 在各自不透明着色及适用的 ForwardExtension 后接续共享的天空、按需折射背景、Refractive 和排序 Alpha Blend，再把最终预曝光 HDR 与代表性 D32 作为同一 `CompositeOutput` 交付。 [路径组装](../../../../Docs/Architecture/Frame.md#paths) · [透明合同](../../../../Docs/Architecture/Shading.md#transparency)
- 有 Refractive 阶段时使用其后的可见几何 D32，无折射时直接用最终不透明 D32。普通 BLEND 以该深度遮挡并合成 RGB，保留深度和目的几何覆盖。透明前 D32、表面诊断和折射背景继续供各自现有消费者读取。 [表面合同](../../../../Docs/Architecture/Shading.md#geometry)
- 将合成输入与本 View 实际接受的相机、曝光、渲染栅格、内容、路径、Shader 代和票据核对。按现有 View 事务处理失败和恢复，兼容性沿既有接受记录表达。Reactive/invalidity、时域历史纹理和透明拾取随各自消费者接入。 [时域合同](../../../../Docs/Architecture/Output.md#temporal-contract)
- 在同一冻结场景对比三路 HDR、工作色覆盖、上下游深度和实际生产身份。用明确标样验证背景变化、相机改变后的排序交叉、曝光变化及资源重载前后的成功与保留结果。 [验证合同](../../../../Docs/Architecture/Lifetime.md#tests)

## Capabilities

### New Capabilities

### Modified Capabilities

- `static-forward-rendering` 规定共享透明合成出口、代表性深度、冻结背景及混合可观察结果。
- `display-post-processing` 规定显示变换和显示前比较读取同一合成 HDR，以及配对深度的读取口径。
- `view-preparation` 规定各 View 在匹配正常提交上确认合成来源，按真实需求和生命周期管理其图资源。

## Impact

- 涉及 Renderer/Paths 的输出和图组装、PostProcess 的 HDR 消费、现有 View/Runtime 接受链和 Editor 的表面预览与有效输出核对。沿用现有 RenderGraph、着色角色、材质与 Scene v1 请求合同。
- 实施及验收覆盖 OpenGL 单样本基线。可见背景限于屏幕中的透明前表面和天空，多层重叠沿现有单次折射与逐 Primitive 排序近似。 [D13 阶段出口](../../../../Docs/History/Initial.md#dev-d13)
