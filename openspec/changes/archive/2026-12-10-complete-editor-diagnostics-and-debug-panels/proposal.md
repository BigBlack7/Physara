# Proposal

## Why

D16-T04 与 D16-T05 已交付拾取和截图，运行时也已记录正常场景提交的计时、原生操作与资源开销。D16-T06 要让编辑者在同一工作区查明当前成本、资源压力及实际退路，并控制诊断展示自身的开销。 [D16-T06](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t06) · [D16-T04](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t04) · [D16-T05](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t05)

## What Changes

- 完善可停靠的 Frame Statistics、Log、Render Graph 与 Resources 诊断入口。按各事实所属的轮次、图代、Scene/View 和接受票据呈现 CPU/GPU 工作、FrameSlot 背压、PresentWait、原生操作、缓存/资源预算、Froxel 与材质路由。
- 在 Inspector 和 View Settings 中把材质、灯、相机、路径、AA 与效果的请求和实际采用结果对应起来。等待、失败、过期、退路及历史回执各有明确来源，编辑继续走同一字段事务。
- 扩展 Surface Preview 的类型化通道，在现有主 View 预览中检查深度、无符号整数标记、环境 cubemap 面与方向阴影 array 层。图内读取精确匹配的源及子资源，转换为 UI 可采样颜色。资源或预算不可用时显示原因。
- 限制日志、历史曲线、图明细、缩略图和计时查询的工作量。只为实际可见的诊断内容生成昂贵展示数据，在 Windows x64 Release 的同一 OpenGL 产品链测隐藏与显示的 CPU/GPU 成本。

## Capabilities

### New Capabilities

- `editor-diagnostics` 规定诊断面板、日志与曲线、请求与实际配置的状态显示、图和资源检查以及按需刷新。

### Modified Capabilities

- `render-frame-statistics` 补齐等待、原生 Dispatch 与采样容量的事实，增加按需图明细和同口径面板成本测量。
- `editor-frame-graph` 增加诊断预览的显式子资源读取、录制前可选工作准入与按提交交付。
- `editor-viewport-output` 增加主 View 中整数、环境面和阴影层的可观察预览语义，沿用既有表面和深度通道。

## Impact

- Runtime 编排各统计 owner，Core 提供有限诊断日志，Platform 与 RHI 提供真实等待、原生操作和查询状态，Renderer 提供关联 View 的规划、资源及接受回执。Editor/Diagnostics 读取值快照，Panels 管理布局、可见需求和受限命令。 [面板与动作](../../../../Docs/Architecture.md#editor-input) · [统计快照](../../../../Docs/Architecture.md#diagnostics)
- Preview Pass、实际纹理读取和 UI 合成使用同一渲染图和提交退休链。新增程序沿现有 Shader 接口、打包和候选发布流程，结果适用于经过验证的 OpenGL 基线。 [编辑输出](../../../../Docs/Architecture.md#editor-output) · [退休](../../../../Docs/Architecture.md#retirement)
- 本包验收诊断功能、工作量边界及面板对照测量。编辑流程和关闭完整性由 D16-T07 验收，可复用的统一运行时采样流程由 D17-T02 交付。 [测量合同](../../../../Docs/Architecture.md#benchmark) · [D16-T07](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t07) · [D17-T02](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d17-t02)
