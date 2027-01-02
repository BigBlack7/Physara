# Proposal

## Why

[I01-D01-T03](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01-t03) 的前置 [T02](../2026-12-21-improve-editor-readability-and-dpi/tasks.md#archive-result) 已归档并提交。当前工作区的变换、灯光和文件操作主要靠文字辨认，资产缺预览时只显示缩写，项目的 [13 张图标](../../../../Assets/README.md#distribution)只有标志进入源码归档，运行包尚未交付这些资源。

## What Changes

- 按[计划](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01)接入 13 张图标。维护者确认 `physara` 仅作运行中主窗口的图标，保留系统标题栏。排除 exe 文件图标和独立的任务栏定制。
- 为当前变换工具、菜单动作、面板入口、快捷键说明、导航帮助、灯光行与资产占位增加视觉提示。保留英文、快捷键原文、启用条件、选中和焦点。可用预览优先，图标不能冒充资产已加载。
- 在两端 100% / 150% 的小图、资产占位及窗口截图中检验清晰度、透明边、对齐与命中。复用有界像素和纹理，资源异常时仍可按文字操作。
- 开发构建、源码归档及搬移的 Debug / Release 安装均可用。工具图标由程序提供，与项目内容分开。核对原图范围、授权、离线说明与实际安装内容。

## Capabilities

### New Capabilities

无。沿用现有产品入口、编辑器和原生宿主。

### Modified Capabilities

- `editor-session-input` — 现有控件和层级的图文语义、操作与窄栏行为。
- `editor-asset-browser` — 可见资产的类型占位、状态与真实预览切换。
- `editor-ui-rendering` — 不同显示尺寸下的合成、缓存与提交边界。
- `runtime-lifecycle` — 运行中主窗口的标识、程序资源定位和异常退路。
- `project-baseline` — 13 项许可输入的源码导出、开发部署和搬移安装。

## Impact

涉及 Runtime 装配、Platform 窗口适配、Editor 会话与面板、既有 UI 纹理路径、构建安装及通知。沿用固定依赖、图形接口、文档格式、拾取和撤销语义。

只给现有入口加图文提示。[T04](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01-t04)负责动作与反馈统一。[I02-D01-T01](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t01)负责项目切换，文件夹和场景卡片随 [I02-D01-T02](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t02) 验收。保留现有缩略图算法及视口内灯光、相机与手柄的绘制和拾取。
