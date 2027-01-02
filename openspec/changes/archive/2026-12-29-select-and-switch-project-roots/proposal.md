# Proposal

## Why

[I02-D01-T01](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t01) 承接已通过的 [I01-D02 整体验收](../2026-12-29-visualize-and-link-editor-diagnostics/tasks.md#d02-acceptance)。当前 [Runtime](../../../../Runtime/Resources.cpp) 总从 exe 旁取项目，开发者要复制素材才能打开仓库场景，换一份同名项目时也无法确认正在读写哪一份。

## What Changes

- **BREAKING** 开发构建省略项目参数时改用本次配置的源码项目。原来放在开发 exe 旁的项目可显式选择。安装版仍默认使用本副本的随包项目，整体搬移后仍能按原命令运行。
- 增加 `--project=<本机绝对目录>`，普通、隐藏和固定采样共用。可选项目本身或其 `Assets`。显式项目不可用时说明原因，可见交互入口允许重选，自动运行直接报告失败。
- 工作区显示已确认的实际根，提供目录选择、最近项目和按项目区分的最近场景。切换沿用保存、放弃、取消的确认。成功进入新项目的空文档，失败保留原会话。
- 目录、加载、依赖、刷新核对和场景读写统一使用活动根。文档仍只存项目相对引用。程序包、图标、热重载临时目录与个人设置、截图各用原属位置。采样报告能关联所选项目、实际输入与程序。

## Capabilities

### New Capabilities

无。项目选择接入现有产品与编辑会话。

### Modified Capabilities

- `project-baseline` — 区分开发配置与可搬移安装的默认项目，保持构建、部署和授权范围。
- `runtime-lifecycle` — 启动参数、根选择和失效处理、单项目装配、程序资源隔离与固定采样。
- `editor-session-input` — 工作区选目录、查看真实根、重开项目和当前项目的最近场景。
- `scene-document-persistence` — 切换前的文档确认、保存后继续和新旧项目间的原子交接。
- `render-frame-statistics` — 成功与失败的固定输入报告区分请求目录、实际根和来源。

## Impact

涉及 [构建与安装](../../../../Runtime/CMakeLists.txt)、[主循环](../../../../Runtime/Main.cpp)、Platform 目录选择、Editor 工作区和文档、Core 文件边界、Asset 服务与[采样报告](../../../../Runtime/BenchmarkReport.cpp)。复用现有静态导入、文件格式和图形后端，目录选择使用 Windows 系统能力。同步面向开发者与随包用户的说明。

以[计划](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01)中的项目定位、切换、重开及失败保护独立验收，补齐[图标交付留下的跨项目检查](../2026-12-21-integrate-editor-icons/tasks.md#archive-result)。只在本 T 覆盖现有入口。场景目录、预览、放置和指派归 T02–T05，保存交互改版、保存点判定与刷新策略归 I02-D02。无多根合并、外部搬运、通用文件管理或资产数据库。
