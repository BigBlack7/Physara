# Proposal

## Why

D17-T01 已确认正式 OpenGL 渲染链和当前支持范围。现有统计能解释单帧，但 D17-T02 需要从同一个 `Physara` 可执行程序复现一整轮固定输入的暖帧采样，让后续画质与成本比较能对上实际工作量和接受结果。 [D17-T02](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d17-t02) · [D17-T01 验收](../2026-12-11-verify-opengl-baseline-conformance/coverage.md) · [运行时测量](../../../../Docs/Architecture.md#benchmark)

## What Changes

- 为 `Physara` 增加显式命令行采样选项。使用正式场景打开和帧循环，在固定工作区绘制编辑器，按合格的主 View 提交和窗口呈现推进预热及定量采样。成功、取消、超时与错误沿既有退出和资源退休流程结算。 [Runtime 单入口](../../../../Docs/Architecture.md#runtime)
- 记录实际输入的可复现身份，包括构建和资产、场景字节、相机、设备及驱动、窗口与 View 栅格、请求与实际路径、AA、效果、ForwardExtension 项数占比、光源及 Froxel 退路、VSync 和预热/采样数量。区分准备阶段、可比样本与输入漂移或质量降级。
- 按主 View、提交票据与宿主轮次关联现有统计，分别输出 CPU、GPU、FrameSlot 背压、PresentWait、分配、上传、绑定及驻留口径。报告提供可独立复算的样本和 median/p95，显式记录 GPU 缺样与实际 UI 范围。 [统计事实归属](../../../../Docs/Architecture.md#diagnostics)

## Capabilities

### New Capabilities

沿用下列现有能力。

### Modified Capabilities

- `runtime-lifecycle` 增加正式 Runtime 的固定输入采样入口、帧入样条件和有界收尾行为。
- `render-frame-statistics` 增加测量样本归属、资源指标及可复算报告合同。

## Impact

- 主要落在 Runtime 启动、帧调度、统计和报告输出，沿用 EditorSession 场景文档与布局边界、Renderer/RenderGraph 帧准入、Platform 呈现，以及 Asset 和 RHI 的已发布事实。
- 在 Windows x64、已验收的 OpenGL 4.6 环境用现有第一方 Forward 参考场景及针对性变体验证。采样保留正常编辑器合成，单列已有 UI CPU 阶段和整图 GPU 范围。产品启动选项随实施更新至构建说明。 [参考输入](../../../../Assets/README.md#forward-参考场景) · [构建说明](../../../../Docs/Build.md)
- 本工作包交付可复用的采样流程。代表工作负载、画质门槛和优化由 D17-T03 承接，连续运行压力归 D17-T04，运行包与部署归 D17-T05。 [D17 后续工作包](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d17-t03)
