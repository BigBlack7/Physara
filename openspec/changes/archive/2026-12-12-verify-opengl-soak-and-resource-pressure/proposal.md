# Proposal

## Why

[D17-T04](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d17-t04) 要在持续编辑、原生窗口换代和资源受压的条件下验收 OpenGL 产品。T01 的原生一致性结果、T02 的固定输入采样与 D16 的定向退出回放提供了对照，本轮需要观察多轮累积、真实票据退休，以及在途关闭和逐阶段初始化失败的结果。 [当前阶段](../../../../Docs/Developments/Developments.md#current-stage) · [画质与成本基准](../../../../Docs/Performance/OpenGLQualityCostBaseline.md)

## What Changes

- 在同一正式编辑会话连续循环导入和卸载、场景切换、三路径及 AA/效果切换、Shader 热重载、跨屏 DPI、resize 与最小化恢复。再通过现有帧入口验收主 View 与离屏 View 的共帧和独立历史。
- 覆盖图、Shader 和资产失败后的恢复，以及真实 query 和上传区段的环回、暂时占用与硬预算耗尽。按原 owner 记录逻辑容量、对象和缓存高水位、最后实际使用的票据及退休结果。
- 分别验收仍有作业和已发 GPU 工作时关闭、初始化各失败交接点的逆序清理，核对回调恢复、worker 收拢和 context 存续期间的原生删除。
- 为候选保存可复算的压力摘要和复测配方，登记触发条件、实际接受结果、匹配复用和待验范围。复现的合同缺陷由对应 owner 纠正并定向复验。

## Capabilities

### New Capabilities

### Modified Capabilities

- `project-baseline` 增加连续编辑、资源容量与票据退休、在途退出及初始化失败的 OpenGL 交付验收要求。

## Impact

Runtime 的正式编辑循环、Host 呈现与关闭、Renderer 的帧槽/图池/View 历史、Shader/Asset 的版本发布，以及 RHI 的 query、上传和原生删除均进入验收。现有能力规格提供行为判据，产物范围是可追溯的阶段验收证据和经复现所需的定向修复。可重建运行包沿 D17-T05 计划，成本优化沿 D17-T03 登记的独立候选推进。 [退休](../../../../Docs/Architecture.md#retirement) · [历史提交](../../../../Docs/Architecture.md#history-commit) · [统计与预算](../../../../Docs/Architecture.md#diagnostics) · [关闭](../../../../Docs/Architecture.md#shutdown) · [D17-T05](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d17-t05)
