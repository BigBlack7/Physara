# Proposal

## Why

[I01-D02-T05](../../../../Docs/Iteration.md#i01) 承接 [I01-D02-T04 的归档结果](../2026-12-29-organize-world-shot-and-render-settings/tasks.md#archive-result)。现在查看阴影层和 AO 时文字会挡图，窗口、图和场景的数字要靠手工对票，Shader 首错往往藏在悬停提示里。作者需要在保留视口的同时，从一张图或一条状态查到实际执行的工作及失败原因。

## What Changes

- 保留现有 Surface Preview 通道和子资源选择。让出连续画布，支持等比缩放、复位、调整标量观察范围、展开图例和来源。只改变诊断图。
- 在 Frame Statistics 和 Resources 用可暂停的 CPU/GPU 曲线、可定位的样本和容量条解释耗时与压力。分清有效灯和分箱、四块 Froxel 载荷、整图原生上传及复用。GPU 缺样留空。
- 在 Render Graph 分开显示当前窗口、最近正常场景和实际采集的明细。沿 Pass、资源版本和范围找生产者与消费者。支持从所选对象查看能匹配的记录。未采集、过期、截断和失败各自有说明。
- 从工作区状态直达编译、上传、呈现的原记录。Log 突出警告和失败，合并可展开的重复正常事件。直接显示 Shader 首错和可用位置，能复制全文，查旧有效代、恢复请求和对应画面。
- 诊断只按实际可见需求刷新。保留原有停靠身份、普通统计、异步查询和在途资源的退出规则。

## Capabilities

### New Capabilities

无。

### Modified Capabilities

- `editor-diagnostics` — 诊断面板联动、历史暂停、容量和依赖展示、故障定位及隐藏时的工作边界。
- `editor-viewport-output` — 无遮挡的预览操作、原始与增强灰阶、图例和匹配回执。
- `render-frame-statistics` — 发布可核对的窗口与场景来源、按需图依赖、分箱写入及故障与恢复记录。

## Impact

一个 change 承接 [T05 全部结果和 D02 末项联验](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t05)。按[试用 05、06、18、27、28](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)核对两组多灯、三灯三路径、阴影与 AO、仅 UI 与场景图、开发热重载失败及恢复。在 OpenGL 和 Vulkan 可见窗口走参考场景编辑、检查和撤销重做，保留操作与画面证据。

涉及 Editor 工作区与合成、Runtime 统计与回执、Renderer 图与上传来源、预览 Shader 及配套接口、现有诊断和随包说明。沿用现有构建、设备与采样入口，无新增依赖、场景格式或布局迁移。不改变普通画质、分箱与上传策略、热重载准入或提交顺序。不引入通用图编辑器、抓帧集成或性能日志，不启动 I02、I03。
