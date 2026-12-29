# Proposal

## Why

[I01-D02-T01](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t01) 的前置 [I01-D01 整体验收](../2026-12-22-unify-editor-actions-and-feedback/tasks.md#d01-acceptance) 已通过。普通打开场景仍可能显示 Base Color，作者看得见球却选不中，透射物体还会缺席，而先前选中灯的手柄可能仍可操作。

## What Changes

- 普通 Open 成功安装场景时，主视口从 Physical Lighting 开始。保留六种预览和独立阴影诊断，可从诊断就地返回物理受光。用英文图例说明实际画面、哪里能点、哪些对象因何缺席。
- **BREAKING** 收紧主视口交互。材质和阴影诊断不再提供可拖动的场景手柄。旧图、占位、遮挡区域和未呈现的输出不授予新命中。只让仍匹配的最新点击更新选择，名称、层级、Inspector、轮廓与手柄跟随同一个实体。
- 提供聚焦选择和全场景取景。允许从层级选取点击会穿透的对象。绑定场景相机时明示会切到导航，一次取景可整体撤销。提供会话内叠加开关，关闭后仍能拾取正常受光画面的合格几何。
- 按[试用 09、25](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)检查参考场景和十二球场景，另验模式切换、迟到结果、选择与手柄交接、取景和叠加的失败与恢复。

## Capabilities

### New Capabilities

无。

### Modified Capabilities

- `static-forward-rendering` — 区分基础预览初值与编辑器成功打开场景后的模式。
- `editor-session-input` — 视口操作入口、实际图像与输入归属、手柄的启用与中断。
- `editor-domain-edits` — 最新选择的交付、跨面板目标一致性和主 View 取景事务。
- `editor-viewport-output` — 按叠加开关和实际受光画面交付网格、图标与选择轮廓。
- `editor-frame-graph` — 按实际需求准备编辑叠加，保持几何拾取与干净输出独立。**BREAKING** 正常分帧准备尚未完成时保留最新合格点击，硬拒绝仍失败。见[试用 09 的实施决定](design.md#cold-pick)。
- `editor-diagnostics` — 当前预览的图例、可选范围、缺席数量和原因。

## Impact

涉及 [EditorSession](../../../../Editor/Session/EditorSession.cpp)、工作区、导航和手柄，[View](../../../../Engine/Renderer/View.cpp) 与静态绘制准备，以及 [Runtime 合成](../../../../Runtime/Frame.cpp)和拾取读回。OpenGL 与 Vulkan 共用行为。保留三条不透明路径、现有材质与透明覆盖、v1 文档、固定采样、截图来源和离屏 View。无需新依赖。后续实施同步[操作说明](../../../../Runtime/Runtime.md#edit)和[安装核对步骤](../../../../Docs/Build.md#runtime-install)。

仅承接 T01。层级增删改与新快捷键、数值草稿、属性页重组和诊断面板扩展留给 T02–T05。项目与保存策略、新建世界、首次准备耗时和全流程验收按 I02、I03 原计划推进。
