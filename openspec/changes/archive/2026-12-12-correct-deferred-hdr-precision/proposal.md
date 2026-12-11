# Proposal

## Why

D17-T03 固定的 83 灯组在两次原生捕获中重现 5 个 Deferred HDR 超差像素。Forward 与 Forward+ 的对应结果一致。本 Change 是 D17-T03 基准 Change 的子提案。维持原有误差门槛，A 完成精度修复及基准复验后交给维护者统一提交 B。 [工作包](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d17-t03) · [父 Change](../2026-12-12-establish-opengl-quality-cost-baseline/proposal.md) · [实测差值](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#deferred-gate)

## What Changes

- 在冻结的相机、材质、灯与实际栅格上定位 5 个超差像素的数值来源，区分当前 GBuffer 表面编码、位置重建与共享受光输入各自的影响。将修正落实到实际产生误差的环节。 [现行表面合同](../../../../Docs/Architecture.md#geometry)
- 以同一候选的三路径正常接受输出复验原 D17-T03 门槛，核对原 5 个样点与完整连续区的 HDR、配对 Reverse-Z 深度、有效覆盖和实际全表退路。固定场景、物理响应和基础附件合同作为验收输入。 [原画质门槛](../2026-12-12-establish-opengl-quality-cost-baseline/design.md#quality-gates)
- 用 32 灯有限列表及受修正影响的直接消费者护住已有画质和工作量。登记修正的实际成本，再把通过的候选和证据交还 D17-T03。 [性能测量合同](../../../../Docs/Architecture.md#benchmark)

## Capabilities

### New Capabilities

### Modified Capabilities

- `core-gbuffer` 明确核心生产者在 G1 写入前的八面体坐标舍入，沿用既有字段、格式和解码。 [现行核心附件规格](../../../specs/core-gbuffer/spec.md)
- `deferred-opaque-rendering` 补足共享受光需求中对已复现核心高光的等价验收，包括实际全表退路、原误差门槛和固定画质证据。 [现行 Deferred 规格](../../../specs/deferred-opaque-rendering/spec.md)

## Impact

- 修复落实到核心 GBuffer 生产者的 G1 法线写入。复验 Deferred 照明与共用的表面读取角色。基础 GBuffer 的格式、字段语义和预算约束沿用当前架构。 [三路径合同](../../../../Docs/Architecture.md#paths) · [GBuffer 精度增量](specs/core-gbuffer/spec.md)
- 父 Change 负责基准矩阵和性能结论。A 以修复候选复验 83 灯组及受影响的其他组，两个 Change 使用同一候选和问题单进入 B 审查。 [基准验收记录](../2026-12-12-establish-opengl-quality-cost-baseline/tasks.md#a-quality-gate) · [当前问题单](../2026-12-12-establish-opengl-quality-cost-baseline/review-signed.md)
