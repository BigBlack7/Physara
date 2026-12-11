# Proposal

## Why

D17-T01 已验收 OpenGL 基线能力，D17-T02 已交付正式 Runtime 的固定输入采样。D17-T03 要把各阶段的画质门槛与当前代表负载的成本放在同一可复测基线上，使后续优化能指出目标硬件上的实际瓶颈，并验证画质和工作量是否仍然匹配。 [当前工作包](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d17-t03) · [运行时采样归档](../2026-12-11-complete-runtime-performance-sampling/tasks.md#a-final-verify)

## What Changes

- 交付覆盖小场景、多实例、多灯、复杂静态几何、不透明扩展材质、透明和高分辨率的代表负载与复测配方。在实测 Windows x64 OpenGL 配置上沿用正式 Runtime、主 View 和正常编辑器合成采样。 [架构测量合同](../../../../Docs/Architecture.md#benchmark)
- 每组成本引用匹配的正常接受图像与工作量证据。三路径比较沿用线性 HDR 与 Reverse-Z D32 门槛，分别验证扩展执行、透明合成、实际灯表与 Froxel 退路。高分辨率组按实测渲染和显示栅格验收。 [三路径参考](../../../../Docs/Performance/ThreePathReference.md#quality) · [透明合同](../../../../Docs/Architecture.md#transparency)
- 保存可复算的 CPU、GPU、等待分布和资源口径，标出缺样与适用范围。只有经过定向对照并能归到实际 owner 的瓶颈，才登记后续聚焦 change 的候选、目标硬件、同画质验收条件和资源代价。 [统计合同](../../../../Docs/Architecture.md#diagnostics)
- 按复用需求留存测量配方和实测摘要。原始数据、派生夹具和开发回放留在 `build/`，归档保留版本身份、结果与复核入口。 [文档归属](../../../../Docs/Architecture.md#project-docs)

## Capabilities

### New Capabilities

### Modified Capabilities

- `project-baseline` 增加可复测的 OpenGL 画质与成本基准交付、比较资格和有证据的瓶颈归因。 [现行基线规格](../../../specs/project-baseline/spec.md)

## Impact

- Runtime 复用 D17-T02 启动选项、固定输入报告与提交边界，Renderer、RHI 和 Editor 各自提供已有的图像、工作计数与计时依据。实施交付为基准与验收证据，具体优化按测量结果另行提案。 [产品采样入口](../../../../Docs/Build.md#runtime-benchmark)
- 83 灯组沿用原画质门槛。子 Change 负责定位并修正 Deferred 精度偏差，本 Change 承接同一候选完成矩阵复验，两者统一交给 B 审查。 [Deferred 精度子提案](../2026-12-12-correct-deferred-hdr-precision/proposal.md) · [当前问题单](review-signed.md)
- D17-T04 负责连续运行与资源压力验收，D17-T05 负责部署及用户入口。基准结论的适用范围由本次实际候选与设备记录限定。 [D17 后续工作包](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d17-t04)
