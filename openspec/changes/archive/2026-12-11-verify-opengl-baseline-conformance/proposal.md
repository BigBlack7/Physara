# Proposal

## Why

D16 已验收编辑、读回和关闭流程。随着 OpenGL 基线进入交付验收，维护者需要能从同一候选版本查到完整的模块覆盖、实际支持配置和原生证据，后续采样、压力回放和运行包才有明确的适用范围。 [D16 阶段出口](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-exit) · [D17-T01](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d17-t01)

## What Changes

- 为 OpenGL 基线候选版交付支持矩阵与原生一致性验收记录。按架构单元、目标 glTF/profile 和工程模块映射已有合同，记录每项结论关联的候选、设备/驱动/系统、实际检查及证据状态。 [覆盖索引](../../../../Docs/Developments/Coverage.md) · [合同验证](../../../../Docs/Architecture.md#tests)
- 在 Windows x64/MSVC 和 OpenGL 4.6 Core 的实测配置运行原生验收。核对公共 RHI 及模块依赖、资源的格式/用途/目标/样本集、实际 Shader 绑定限制、操作成功与明确拒绝，以及真实呈现、完成和退出。 [能力合同](../../../../Docs/Architecture.md#capabilities)
- 从正式产品链确认 Forward、Forward+、Deferred 的单样本 None/FXAA/1:1 HDR TAA，核对目标静态 glTF 组合的导入、实际绘制、编辑和保存恢复。把匹配的历史证据、当前实跑及明确的验证缺口登记在验收记录中。 [能力闭环](../../../../Docs/Architecture.md#feature-closure)
- 补齐有独立判据的缺口。发现影响基线交付的偏差时，由对应 owner 处理并复验直接消费者，关键正确性或寿命问题解决后才签收对应合同。

## Capabilities

### New Capabilities

无。

### Modified Capabilities

- `project-baseline` 增加 OpenGL 基线交付的支持与原生验收合同。维护者可按候选版查询实测环境、最低能力条件、受支持和受限配置，以及对应的产品和原生证据。

## Impact

- 验收覆盖 Core、Platform、RHI、Shader、Asset、Scene、Renderer/RenderGraph、Editor 与 Runtime，使用现有模块入口和小范围开发回放。RHI 原生行为沿既有格式、绑定、提交和完成合同验收。
- 实施预期产出版本化的原生验收结果和范围说明，生产修正按发现的现有合同缺陷限定。可复测的输入、命令、结果和边界保存在本变更任务中。
- 性能采样、画质与成本比较、长时压力及运行包分别归 D17-T02 至 T05。可选高级 profile 与 Vulkan 分别归 D18、D19。 [D17 后续工作包](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d17-t02) · [后续阶段](../../../../Docs/Developments/D18-D19-Extensions.md)
