# Proposal

## Why

[I02-D02-T02](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t02) 承接已[签收归档的 T01](../2026-12-31-unify-scene-save-workflow/tasks.md#archive-result)。现在撤销回刚保存的灯光或曝光，版本号仍会递增，工作区继续显示星号并询问是否放弃修改。用户需要知道哪些内容还没保存，同时要防止先前的关闭决定丢掉后来的编辑。

## What Changes

- 用当前文档的 Scene 和主 View 持久化内容判断修改状态。打开以成功安装的内容为准，未命名文档以初始内容为准，保存和另存只在匹配的成功回执到达后改用捕获的快照。
- 撤销、重做或在另一分支还原全部保存值时去掉星号。历史深度相同但内容不同仍提示。选择、布局、查看诊断等操作不影响保存点。
- 让 `Scene status *`、详情、新建、打开、关闭场景、切项目和窗口退出共用同一判断。保存中允许继续编辑。即使后来改回原值，已经过期的保存后继续、放弃或覆盖决定也不能复用。取消关闭后仍可编辑和重新请求。
- 覆盖普通保存尚未结算时撤销到上一个保存点再关窗的交错。不能因旧保存点暂时匹配而丢掉撤销后的内容。

## Capabilities

### New Capabilities

无。

### Modified Capabilities

- `scene-document-persistence` 将保存点与操作版本分开，约定保存、替换、退出、切项目及失败时如何显示和保护当前内容。
- `editor-session-input` 修订层级改名后“直到新版本被保存”的提示条件，保留打开冻结、目标绑定与输入保护。

## Impact

[文档协调器](../../../../Editor/Session/SceneDocuments.cpp)持有保存点。[会话](../../../../Editor/Session/EditorSession.cpp)、[工作区](../../../../Editor/Panels/Workspace.cpp)、[确认弹窗](../../../../Editor/Panels/DocumentPanel.cpp)和 [Runtime 关闭入口](../../../../Runtime/Main.cpp)消费状态与操作结果。沿用 [Scene 版本](../../../specs/static-scene/spec.md#requirement-advance-distinct-revisions-on-accepted-state-changes)和[编辑历史](../../../specs/editor-domain-edits/spec.md#requirement-replay-completed-edits-with-undo-and-redo)，避免每帧序列化场景。无新依赖、文件字段或迁移，保留 v1 校验、源检查和 T01 文件保护。

仅承接本 T 与[试用 14](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)。用可写副本对照可见星号、关闭结果、操作版本与实际文件。模型刷新分级、普通阴影持久化、导出和跨后端作品整体验收留在 [D02 后续任务](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02)。
