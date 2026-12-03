# Proposal

## Why

[D14-T05](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d14-t05) 是 D14 的出口。SAO、接触阴影和 SSR 已分别在真实 OpenGL 上验收。阶段出口还需要同一场景、同一画质下的组合像素、资源压力结果，以及共享深度层级、SAO、接触阴影和 SSR 各自的成本。现有整图 GPU 时间包含场景和 UI，无法据此判断哪项屏幕工作产生了开销。 [现有统计](../../../specs/render-frame-statistics/spec.md) · [测量合同](../../../../Docs/Architecture.md#benchmark)

## What Changes

- 在正常单样本 Physical Lighting 上固定一组透视输入。用 Forward、Forward+、Deferred 的同位置线性 HDR、D32、覆盖和效果读回对照，检验核心/扩展/Unlit 的前后遮挡、折射与 BLEND、相机运动、显露以及曝光变化。 [屏幕效果](../../../../Docs/Architecture.md#surface-effects)
- 用同一双 View 序列覆盖奇数有效矩形、render scale、开关、暂停恢复及在途重建，按实际接受票据判定共享层级、被裁剪的独占工作和仍可读的旧输出。 [既有 View 合同](../../../specs/view-preparation/spec.md)
- 为按需测量定义可归属到 View、提交与存活工作的 GPU 区间。分开报告共享层级及三个效果的质量、工作量与耗时，同时保留整图、CPU 工作和等待的各自口径。 [行为验证](../../../../Docs/Architecture.md#tests) · [三路径既有测量](../../../../Docs/Performance/ThreePathReference.md#cost)

## Capabilities

### New Capabilities

### Modified Capabilities

- `render-frame-statistics` 增加屏幕效果分项测量合同，明确共享工作只计一次，以及裁剪、建史、查询未就绪和可比较样本的表达。组合画质和 View 生命周期的判据沿用已采纳的渲染规格。 [现有规格](../../../specs/render-frame-statistics/spec.md)

## Impact

- Renderer 负责已编译图中的实际工作与来源，Runtime 负责有界的异步观测，Editor/Diagnostics 消费只读结果。按需采集沿用产品 Runtime、RenderGraph、RHI 时间戳和现有统计入口。 [运行时统计](../../../../Runtime/FrameStatistics.hpp) · [图执行](../../../../Engine/Renderer/RenderGraph/GraphExecutor.cpp)
- 工作包交付限于现有 Windows x64 / OpenGL 4.6 基线。质量核查、压力序列、分项计时及可重算数据由本 change 留存，开发夹具放在 `build/d14-t05/`。Hi-Z traversal 优化、D15 时域功能和跨设备性能承诺均在本工作包范围之外。完成独立 A/B 验收与最终验证后才结算 D14 出口。 [开发计划](../../../../Docs/Developments/D14-D15-ImagePipeline.md#dev-d14) · [交付流程](../../../../AGENTS.md#review-loop)
