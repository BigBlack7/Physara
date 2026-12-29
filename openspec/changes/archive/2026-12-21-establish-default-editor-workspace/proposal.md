# Proposal

## Why

首次使用时，Hierarchy、Inspector、View Settings 与 Viewport 叠在同一停靠组，切页调灯会让主视口失去可绘制区域。[I01-D01-T01](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01-t01) 无前置，先让用户打开已有场景就能同时选灯、改照度和观察受光面，为后续视觉调整提供稳定布局。

## What Changes

- OpenGL 和 Vulkan 普通可见编辑器每次首显即在所在显示器工作区最大化，可自由还原、移动和缩放。显式指定任一维、隐藏运行及固定输入采样沿用原尺寸规则。
- 在单一主窗口内提供左侧层级、中间视口、右侧属性与设置、底部资产及诊断的默认分区。保留自由停靠，窄窗优先让出底区和左栏，提供一键专注视口、退出专注和恢复默认布局的入口。
- 保留有效的个人停靠。仅升级能可靠识别的旧版原始叠页，存疑时保留并提示重置。损坏配置、写入失败和屏幕变化后仍有可操作的恢复路径。
- 固定输入采样继续使用正式编辑器和隔离的内存默认布局。按实际画布、有效矩形、叠加和工作量更新复测说明，保留历史测量条件。

## Capabilities

### New Capabilities

无。

### Modified Capabilities

- `runtime-lifecycle`: 确定普通编辑、显式尺寸、隐藏和固定采样的启动策略，以及采样使用的新默认工作区。
- `native-window-host`: 双后端共同支持创建时请求首显最大化，保留窗口化还原与真实窗口度量。
- `editor-session-input`: 定义默认分区、临时专注与重置，细化本机布局恢复、旧版迁移和异常处理。

## Impact

- Runtime 解析启动参数，Platform 创建 GLFW 窗口，EditorSession 协调 Workspace、ImGui 设置和既有显隐历史。视口请求、拾取、UI 合成、诊断、截图和采样继续消费实际布局与已有回执。无新增依赖、命令行选项或场景格式变化。
- 用 [ForwardReference](../../../../Assets/Scenes/ForwardReference.scene.json) 手动切换 Physical Lighting，无需拖动面板即可调灯、观察结果、打开资产与诊断。另验首显例外、窄窗、专注、重启、迁移和固定采样。同步开发与随包操作说明。
- 本项止于布局和恢复。字体与主题、图标、统一动作及状态反馈留给 T02–T04。保留现有预览缺省、属性入口、资产操作和渲染预算。D01 整体验收仍待后续任务。
