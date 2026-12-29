# Proposal

## Why

[I01-D02-T03](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t03) 的前置 [I01-D02-T02](../2026-12-28-complete-hierarchy-editing-and-transform-shortcuts/tasks.md#archive-result) 已归档。作者已能选中并聚焦球体，但在 Inspector 输入粗糙度后直接点金属度，现有控件可能丢掉未按 Enter 的值，过长的小数和跨对象沿用的滚动位置也让人难以核对实际改了什么。

## What Changes

- 在现有 Inspector 明确标出对象、组件和当前源 Primitive。局部变换、灯光和常用材质优先，按用途展开扩展和贴图槽。名称在前、值在后，窄栏分行，保留单位、状态和重置入口。换目标时定位到新目标，清掉旧草稿。
- 数字紧凑显示，编辑用原精度。Enter 或主动转到同一目标的另一字段只确认一次，错误留在原处修正。数值和颜色拖动可在视口预览，一次净变化只记一条历史。Esc、系统失焦或目标失效安全结束未完成的操作。
- 色块可展开选色，区分显示用 sRGB 和线性创作值。材质及纹理明确继承、实例覆盖和有效值，能按原有作用范围恢复继承。贴图路径确认只发起原目标的资源请求，加载、场景接受与实际出图分别反馈。

## Capabilities

### New Capabilities

无。

### Modified Capabilities

- `editor-session-input` — 对象页的可读布局、目标定位、焦点交接、取消和错误修正。
- `editor-domain-edits` — 对象字段的精确提交、连续预览与历史、颜色转换、稀疏覆盖及贴图请求的可见结果。

## Impact

涉及 [Inspector](../../../../Editor/Panels/PhysicalInspector.cpp)、[局部变换](../../../../Editor/Panels/ScenePanels.cpp)、[工作区](../../../../Editor/Panels/Workspace.cpp)、[会话](../../../../Editor/Session/EditorSession.cpp)、[物理编辑](../../../../Editor/Commands/PhysicalEdits.cpp)与[历史](../../../../Editor/Commands/EditHistory.cpp)。沿用 Scene 校验、只读模型、v1 文件、既有渲染和 UI 合成，不引入依赖或迁移。保留现有环境、雾和两处曝光入口，分页归并与阴影说明留给 T04，诊断改造留给 T05，资产浏览、选择器和拖放留给 [I02](../../../../Docs/Iteration.md#i02)。

本 change 独立承接 T03 与[试用 11](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)。在双后端可见窗口用[参考场景](../../../../Assets/Scenes/ForwardReference.scene.json)将 `Smooth dielectric` 的粗糙度从 `0.24` 改为 `0.85` 后直接切到金属度，对照窄栏、画面、撤销重做和另存重开。另查多 Primitive、同源实例、错误及中断，联验至调灯，不提前验收整个 D02。
