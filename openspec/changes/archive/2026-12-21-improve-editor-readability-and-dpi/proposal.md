# Proposal

## Why

[I01-D01-T02](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01-t02) 的唯一前置 [I01-D01-T01](../2026-12-21-establish-default-editor-workspace/tasks.md#archive-result) 已归档并进入 `v2.0@541bdd9`。选灯、调光和看图已有同时可见的布局，本次要解决菜单透字、窄栏拥挤、相近英文名称难辨和跨屏后控件命中偏移的风险。

## What Changes

- 按 [D01 视觉与交互约定](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01)统一暗色层次、正文与辅助值、焦点、间距和不透底的菜单。在窄栏给文字和操作留出折行或滚动空间，保留视口及恢复入口。
- 维护者确认个人工作流使用英文界面，场景和模型均用英文命名。用英文名称、路径、数字和符号检查树、详情、输入框、现有 Assets 与 Log 过滤及窗口截图。保留已有 UTF-8 文件和数据兼容性。
- 以本帧窗口度量调整文字、布局和命中，跨屏往返后核对滚动、弹层与视口拾取。沿用单主窗口、双后端、现有停靠与截图合同。
- 保留[试用 10](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)的实际调灯和菜单验收。撤回本项中文专项和随包字体建议，Hierarchy 搜索留给 I01-D02-T02。[范围调整](design.md#scope-decision)记录试用 21 及计划衔接，原中文目标不记为通过。

## Capabilities

### New Capabilities

无。

### Modified Capabilities

- `editor-session-input` — 工作区层次、窄栏操作、已有输入与过滤控件的可用性、跨 DPI 的布局和命中。
- `editor-ui-rendering` — 英文文字与符号辨识、菜单遮挡、窗口合成及缩放时的字体图集更新。

## Impact

- 涉及 Editor 的平台适配、面板、会话输入和 UI 合成。沿用现有字体与启动合同，不增加字体依赖、安装项、系统字库探测或中文输入法专项。
- Scene、View、文档格式、路径权限、撤销和既有输入发布接口保持兼容。用已有场景的可写副本验证，不修改参考资产。复核实际画布与有效栅格，避免把窗口尺寸当作相同采样负载。
- 图标归 I01-D01-T03，统一动作和异步反馈归 T04。层级搜索定位与改名归 [I01-D02-T02](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t02)，完整项目浏览器及文件工作流归 I02。
