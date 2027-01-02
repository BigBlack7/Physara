# Proposal

## Why

[I02-D02-T03](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t03) 承接已[验收归档的 T02](../2027-01-01-track-scene-savepoints-by-content/tasks.md#archive-result)。现在给 GLB 的 JSON 加几个空格就可能要求重建整组实例，用户也很难在确认前判断会损失哪些覆盖，或在保留旧版后知道为什么保存仍被拒绝。

## What Changes

- 沿用 `Refresh source`。在同一来源和已解析的源 scene 内，区分相同输入、仅排版变化、关联可证明的内容变化和无法安全保留编辑的冲突。真实文件及依赖字节仍决定 `sourceVersion`。
- 对同一简单 GLB 依次只改 JSON 空白、基色、顶点位置，用户均能明确采用。整组保留稳定身份、重挂与删除结果、局部变换和合法覆盖。继承字段随新版更新。
- 在原模型刷新入口对照生效版和候选，列出受影响实例、源节点与槽、覆盖和保存后果。同名节点重排且无法证明关联时保留旧组，先检查重建范围，另行确认才替换。普通采用与确认重建各能作为一笔编辑撤销、重做。
- 保留旧版时说明会话限制和恢复办法。保存、另存及重开继续核对各自实际引用，单纯排版变化同样不能绕过源校验。明确区分未保存星号和当前文件能否写出。

## Capabilities

### New Capabilities

无。

### Modified Capabilities

- `static-gltf-import` 从同次受控输入提供比较所需的来源与关联证据，保持原字节身份。
- `static-scene` 明确整组兼容采用、歧义拒绝、重建边界与两种编辑的历史重放。
- `editor-asset-browser` 在候选决定前后展示差异、覆盖去向、冲突和保留旧版的恢复路径。
- `scene-document-persistence` 明确刷新、保留、采用和撤销后保存点与磁盘源校验各自的结果。

## Impact

[导入](../../../../Engine/Asset/GltfImport.cpp)、[场景事务](../../../../Engine/Scene/SceneTransactions.cpp)、[编辑历史](../../../../Editor/Commands/EditHistory.cpp)和[浏览器](../../../../Editor/Session/AssetBrowser.cpp)共同服务于[面板](../../../../Editor/Panels/AssetPanel.cpp)与[文件操作](../../../../Editor/Session/SceneDocuments.cpp)。沿用[候选驻留与正常绘制](../../../../Docs/Architecture/Frame.md#gpu-residency)、[文档提交边界](../../../../Docs/Architecture/Scene.md#asset-persistence)和现有 v1 引用格式，无文件迁移或新增依赖。

仅承接本 T 和[试用 24](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)。在可写副本核对实际操作、帧结果、历史及磁盘。源只读，排除自动换绑、猜测重排映射、逐项合并覆盖、打包旧模型、阴影持久化、导出及 [D02 整体验收](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02)。
