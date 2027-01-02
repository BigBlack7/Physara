# Proposal

## Why

[I02-D02-T04](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t04) 的前置 [I02-D02-T03](../2027-01-01-classify-model-refresh-and-preserve-overrides/tasks.md#archive-result) 已验收归档。[上次跨进程对照](../2026-12-29-organize-world-shot-and-render-settings/tasks.md#a1)保留了接触阴影 High，普通阴影却回到关闭，用户重开作品还得手动恢复投影和预算。

## What Changes

- 将主 View 普通阴影的开关、过滤、边长、距离、级联数、分割权重、过渡和逻辑字节预算与接触档位一起保存、重开。各自保持独立的请求值，即使暂时关闭、尚无受光帧或设备只能降低边长。
- **BREAKING** 旧版严格读取器会拒绝带新字段 `mainView.requested.shadows` 的 v1。全部普通阴影值为缺省时省略该对象。新版打开旧 v1 按原缺省恢复，不沿用上一作品的设置，不自动补开普通阴影或改写文件。
- 让现有普通阴影编辑参加撤销、重做、保存点和在途保存的版本检查。诊断、窗口同步、选择和布局仍由会话管理。更新 `Render > Shadows` 和[随包指南](../../../../Runtime/Runtime.md#shadow-settings)，标明哪些选项随作品保存，哪些只影响查看。
- 按[试用 17](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)和计划，用可写三灯副本跨进程、跨 OpenGL 与 Vulkan 重开 PCF 512 + High。核对真实投影、正常受光的逐灯层和接触追踪，解释容量不足时整组缺席或降档的原因。

## Capabilities

### New Capabilities

无。

### Modified Capabilities

- `scene-document-persistence` 规定普通阴影的 v1 字段、旧文件缺省、拒绝边界、快照与保存点。
- `view-preparation` 将主 View 的普通阴影从会话请求改为文档请求，按当前设备重新规划。离屏请求和查看诊断保持独立。
- `editor-diagnostics` 修订普通阴影仅限会话的说明，明确可保存选项、仅供查看的选项和重开后实际生效的依据。

## Impact

涉及 [View](../../../../Engine/Renderer/View.hpp)、[工作区](../../../../Editor/Panels/Workspace.cpp)、[编辑历史](../../../../Editor/Commands/EditHistory.cpp)和[场景文件事务](../../../../Editor/Session/SceneDocuments.cpp)。检查[帧准备](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp)、[逐灯明细](../../../../Editor/Panels/ShadowInspection.cpp)及[固定采样报告](../../../../Runtime/BenchmarkReport.cpp)对同一请求的消费。

沿用[阴影规划](../../../specs/shadow-planning/spec.md)、[投影与过滤](../../../specs/shadow-rendering/spec.md)、[接触追踪](../../../specs/screen-space-contact-shadows/spec.md)和原有文件保护。无新增依赖、质量档或渲染算法。仅承接本 T，[导出](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t05)、[D02 整体验收](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02)和后续试用串联另行调度。
