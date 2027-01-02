# Proposal

## Why

[I02-D02-T01](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t01) 的[前置 I02-D01](../2026-12-31-place-project-models-and-assign-assets/tasks.md#d01-acceptance) 已整体验收，用户已能从项目目录打开场景，但首次保存仍得填写完整路径。[保存弹窗](../../../../Editor/Panels/DocumentPanel.cpp)交出意图就关闭，漏写后缀或写入失败要重填，另存到已有文件也缺少独立的覆盖确认。

## What Changes

- 首次按 Ctrl+S 或选择另存，直接选当前项目 `Assets/Scenes` 下的已有目录，填作品名即可。预览完整目标，按需补一次 `.scene.json`，支持 Enter 和按钮确认。保留完整项目相对路径输入。有路径的普通保存仍原位更新。
- 首次保存和另存遇到已有文件，明确列出目标，另行确认才允许覆盖。校验或写入失败可在原处修正，取消保留原件和当前文档。保存期间仍能编辑。
- 新建、打开、关闭场景、关闭窗口与切项目共用未保存处置和同一保存入口。保留原动作与独立目标，保存成功后仍须匹配原项目、文档和版本才能继续。保存成功、后续动作失败分别反馈。
- 成功另存才变更活动路径、登记最近场景并更新该项目的浏览目录。旧扫描、失败或取消不能冒充成功。

## Capabilities

### New Capabilities

无。沿用现有项目目录和单文档事务。

### Modified Capabilities

- `editor-session-input` — 目录与名称草稿、完整路径预览、输入归属、覆盖确认和原处修正。
- `scene-document-persistence` — 首存与另存的写入授权、失败保护、未保存决定与后续动作的结算。
- `editor-asset-browser` — 成功保存后按原项目重新取得场景目录，区分已保存与目录尚未更新。

## Impact

涉及 [Workspace](../../../../Editor/Panels/Workspace.cpp)、[EditorSession](../../../../Editor/Session/EditorSession.cpp)、[SceneDocuments](../../../../Editor/Session/SceneDocuments.cpp)、[项目文件写入](../../../../Engine/Core/ResourceIO.cpp)、[Assets](../../../../Editor/Session/AssetBrowser.cpp) 和[随包操作指南](../../../../Runtime/Runtime.md#edit)。沿用窗口退出、状态详情、文件取消与来源核验规则，无新增依赖。v1 读写、旧程序回读、命令行和固定采样的输入格式不变。

以[试用 13](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)和[文件安全要求](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02)验收。在可写副本上证明免输路径保存、失败修正、覆盖保护、重开和未保存处置，不改参考原件。仅承接本 T。内容保存点、模型刷新、阴影持久化、截图分别留给 T02–T05，不增加目录管理或跨项目写入。
