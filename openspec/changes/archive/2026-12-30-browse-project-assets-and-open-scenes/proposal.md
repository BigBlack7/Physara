# Proposal

## Why

[I02-D01-T02](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t02) 承接[已归档的项目根切换](../2026-12-29-select-and-switch-project-roots/tasks.md#archive-result)。现在 [Assets](../../../../Editor/Panels/AssetPanel.cpp) 只列三类资源、固定显示五行，筛出模型后仍能卸载上一张贴图，[打开场景](../../../../Editor/Panels/DocumentPanel.cpp)还得先知道路径。

## What Changes

- 在已确认项目的 `Assets` 中浏览场景、模型、普通纹理与 EXR。通过目录树和面包屑定位，以原始路径搜索、按类型筛选，在列表和可缩放网格间切换。行列随可用空间改变，条目突出名称，详情给出完整来源。
- 复用已有的文件夹和场景图标。仅列出场景文件名，无需打开正文或加载依赖。浏览和过滤不编辑场景。
- 双击场景可打开。保留 `File > Open Scene` 和 Ctrl+O，两者用同一份项目目录选择场景，支持 Enter 确认。三种入口沿用同一打开动作、未保存保护和失败反馈。保留项目相对路径输入、最近场景及原保存流程。
- 过滤、换目录或刷新使目标不可见时收起旧详情和操作。过期的按下、双击或确认不能落在替补条目上。过滤不等于删除或卸载，不撤销已受理的独立工作。

## Capabilities

### New Capabilities

无。扩展现有工作区、资产浏览和场景文档能力。

### Modified Capabilities

- `editor-asset-browser` — 有界目录中的场景和文件夹、导航与检索、自适应布局、可见选择与操作、图标和预览需求。
- `editor-session-input` — 统一场景选择入口和操作资格，确保双击、Enter、文本、快捷键与弹层只消费各自的输入。
- `scene-document-persistence` — 将所选场景作为明确的 Open 目标，保留手输兼容、版本确认、实际文件核验和失败后的文档状态。

## Impact

涉及 [Core 目录枚举](../../../../Engine/Core/ResourceIO.cpp)、[资产快照](../../../../Engine/Asset/AssetManager.cpp)、Editor 的浏览状态、面板、[会话交接](../../../../Editor/Session/EditorSession.cpp)及[随包指南](../../../../Runtime/Runtime.md#example)。不增加第三方依赖、程序素材或文档字段。项目根、v1、命令行与固定采样的含义不变。

按[计划](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01)独立验收找场景、打开与防误操作。补齐 [I01 图标交付](../2026-12-21-integrate-editor-icons/tasks.md#archive-result)留下的文件夹和场景卡片，以及[试用 08、23](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)中免输路径、Enter 和筛选安全部分。首屏画面由 I03 承接。自动预览、三维缩略图、拖放与指派留在 T03–T05，保存交互和刷新策略留在 I02-D02。本项不做文件管理、跨项目索引或新资产数据库。
