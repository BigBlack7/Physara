# Proposal

## Why

[I01-D02-T02](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t02) 的前置 [I01-D02-T01](../2026-12-26-align-viewport-preview-and-selection/tasks.md#archive-result) 已归档，作者能在受光图中选中并聚焦对象，但在层级里还不能直接找到并改名、建立灯组或安全地调整父子关系。现有变换工具与取景入口也需要能用键盘调用，同时保留飞行、文本和手柄各自的输入。

## What Changes

- 在 Hierarchy 按名称和稳定 ID 检索、显示祖先并定位对象。允许同名、空名和折叠分支，清空检索可回到原树。重命名和切换本地可见性只修改相应实体字段。
- 在空场景和已有文档中添加空组、相机、方向灯、点光和聚光。创建成功后选中新对象，选中相机与指定取景相机分开。拖到另一实体或根时保持世界变换及灯、相机的有效朝向。不能保持时说明原因，保留原层级。
- 从层级、Edit 菜单和 Delete 键使用同一删除动作。沿用实例来源关联、活动相机回退和历史重放。每次有净变化的文档编辑可单步撤销、重做，保存重开后可继续编辑。
- 采用[计划建议](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02)的 W / E / R 选择 Move / Rotate / Scale，F 聚焦选择。与工具栏、World / Local 轴向和已有取景动作共用资格。捕获、失焦、文本或弹层期间防止误触，F11 仍只切换布局专注。

## Capabilities

### New Capabilities

无。

### Modified Capabilities

- `editor-domain-edits` — 层级查找、创建、字段编辑、改父级与删除的目标、失败、历史及重开结果。
- `editor-session-input` — 层级控件与工具快捷键的输入归属，明确实体选择与相机来源选择的区别。

## Impact

涉及 [ScenePanels](../../../../Editor/Panels/ScenePanels.cpp)、[Workspace](../../../../Editor/Panels/Workspace.cpp)、[会话](../../../../Editor/Session/EditorSession.cpp)与[编辑历史](../../../../Editor/Commands/EditHistory.cpp)。核对变换手柄、相机选择器、Inspector、渲染提取、图标、拾取和文件往返。复用[现有 Scene 事务](../../../specs/static-scene/spec.md)与 [v1 文档](../../../specs/scene-document-persistence/spec.md)，保持只读模型、已存父子关系及本地可见性语义，无需迁移或新依赖。

以参考场景的“新增灯 → 命名主灯 → 拾取并聚焦球体”为入口，在双后端可见窗口对照真实操作，另验来源关联、拒绝、撤销重做与保存重开。本 change 仅承接 T02。属性草稿、分页和诊断归 T03–T05，模型放置、保存基线和默认世界沿 [I02](../../../../Docs/Iteration.md#i02)、[I03](../../../../Docs/Iteration.md#i03) 执行。
