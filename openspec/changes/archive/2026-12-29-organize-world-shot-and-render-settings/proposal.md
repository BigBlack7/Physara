# Proposal

## Why

[I01-D02-T04](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t04) 的前置 [I01-D02-T03](../2026-12-29-improve-object-inspector-editing/tasks.md#archive-result) 已归档。选灯后仍要在灯、环境与两处曝光控件间辨认作用范围，而看到“一组阴影超预算”也无法直接知道哪盏灯少了哪些面、为何接触阴影没出现。

## What Changes

- 在现有右栏提供 Object、World、Shot、Render 四个明确目的地。保留 Inspector 和 View Settings 的停靠身份，快捷入口直达同一处字段。选灯编辑灯，异步选择不切走正在操作的全局页。
- **BREAKING** 调整原有曝光双入口约定。Inspector 提供到 Shot 的入口，光圈、快门、ISO 和曝光补偿只在 Shot 编辑。保留主 View 的请求、单位、派生值、历史和正常画面回执。
- World 管环境及雾介质，Shot 管相机来源、镜头、曝光与对焦，Render 按路径与质量、阴影、屏幕效果、成像组织现有请求。给出不可操作的原因，区分合法请求、准备结果、所示画面与历史，退路不改创作值。
- 在 Render 按灯解释阴影组、层、预算、拒因及接触阴影依赖。对象页能查所选灯的对应结果。同步实际操作指南。

## Capabilities

### New Capabilities

无。

### Modified Capabilities

- `editor-session-input` — 四页定位、快捷入口、焦点与失效操作。
- `editor-domain-edits` — 统一曝光编辑，明确环境、雾介质与 View 档位的分工及事务边界。
- `editor-diagnostics` — 在设置旁对照请求和画面，逐灯说明普通与接触阴影。
- `render-frame-statistics` — 为上述检查提供有界、可对应准备轮次和接受票据的逐灯事实。

## Impact

本 change 独立承接 T04，覆盖[试用 12 和试用 17 中的解释与指南](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)。在 OpenGL、Vulkan 可见工作区用[参考场景](../../../../Assets/Scenes/ForwardReference.scene.json)联查改照度、改曝光、仅关天空及撤销重做，对照三灯在 32 MiB 下从 1024 到 PCF 512 的实际分配和画面。

涉及[工作区](../../../../Editor/Panels/Workspace.cpp)、[会话](../../../../Editor/Session/EditorSession.cpp)、[帧统计](../../../../Runtime/FrameStatistics.cpp)和[随包指南](../../../../Runtime/Runtime.md#view)。沿用现有 Scene、View、图与设备合同，无新增依赖、文档格式或布局迁移。普通阴影仍为会话设置，跨会话保存归 [I02-D02-T04](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t04)。不合入 [T05](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t05) 的图形诊断、I02 资产操作、I03 日光世界与效果容量改造。
