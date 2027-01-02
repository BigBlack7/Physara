# Proposal

## Why

[I02-D01-T05](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t05) 承接[已归档的 T04](../2026-12-30-render-model-geometry-thumbnails/tasks.md#archive-result)。现在能在 Assets 辨认文件，换纹理或环境仍须重新填写路径，实例化后手柄还可能留在原先的灯上，正对应[试用 22、23](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)。

## What Changes

- Assets 列表和网格双击模型按原点实例化，也能拖到视口看落点。File > Import Model 从同一项目目录选择，支持原点和点选视口两种方式。多 scene 可查名称和编号并选择，保留默认、唯一场景和手输入口。
- 优先选实际受光图中的有效表面，其次是地面网格。无可靠位置时说明原因，原点须由用户明确选择。只平移新实例根，保留源层级。成功后可查根和子节点，默认选中新根，可立即聚焦。等待期间更新的选择优先。
- 项目 PNG/JPEG 可拖到当前实例合适的材质槽，EXR 可拖到 World 或从资产菜单指派。槽和 World 各有等效选择器。展示槽用途、颜色或通道及 UV、天空和照明用途，可从使用处定位项目来源。
- 各入口共用原有校验、异步加载和历史。一次净修改可一步撤销，过期、取消和拒绝不改文档或选择。区分候选、已提交编辑和实际画面。
- 本 change 完整承接 T05 和 [D01 整体验收](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01)的串联检查。沿用 T01 的单根、T02 的目录和场景打开、T03/T04 的预览。用开发版、搬移安装与两个同名异内容的项目验证零复制、零手输路径的创作流程。原版桌子和相机只查浏览、放置意图与真实状态，完整出图仍归 [I03-D02-T01](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d02-t01)。

## Capabilities

### New Capabilities

无。

### Modified Capabilities

- `editor-asset-browser` — 直接使用当前结果、按类型选取项目来源及从使用处返回来源。
- `static-gltf-import` — 显式查询源 scene 列表并核对所选模型版本。
- `editor-session-input` — 统一资产手势、选择器和菜单的目标、激活与失效规则。
- `editor-viewport-output` — 显示可复核的表面或网格落点，区分等待、不可用与原点。
- `editor-frame-graph` — 按需取得配对的覆盖与深度，限制额外工作，按真实提交退休。
- `static-scene` — 在创建实例的同一事务中设置根位置并识别新根。
- `editor-domain-edits` — 实例化后的选择顺序、纹理与环境的原目标提交和重放。

## Impact

主要涉及 [Workspace](../../../../Editor/Panels/Workspace.cpp)、[EditorSession](../../../../Editor/Session/EditorSession.cpp)、[模型导入](../../../../Editor/Session/SceneImport.cpp)、[属性编辑](../../../../Editor/Commands/PhysicalEdits.cpp)、[Asset](../../../../Engine/Asset/AssetManager.hpp)、[Scene](../../../../Engine/Scene/Scene.cpp)、[主视口生产](../../../../Engine/Renderer/Paths/Forward.cpp)和 [Runtime](../../../../Runtime/Frame.cpp)。落点需按需 Shader、构建和随包资源，使用现有双后端和公共 RHI。实施时同步操作和安装说明。

保留项目相对引用、只读源、场景 v1、现有材质与环境支持范围、刷新和采用规则。无新依赖、外部文件拖入、模型吸附或铺底、日光世界、保存与导出改造。I02-D02 和 I03 的工作不在本次授权内。
