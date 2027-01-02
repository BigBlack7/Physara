# Proposal

## Why

[I02-D02-T05](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t05) 的前置 [I02-D02-T04](../2027-01-02-persist-main-view-shadow-settings/tasks.md#archive-result) 已验收归档。[试用 15](../../../../Docs/Problem.md#L279) 的三种文件各有正确的尺寸，但用户点击前看不到差别，窗口图还拍进了触发菜单。现在[详情](../../../../Editor/Panels/WorkspaceFeedback.cpp#L234)已能查进度和路径，仍需从一串数字辨认作品、手动查找成品。

## What Changes

- 保留 `File > Capture Screenshot` 三个动作。选择前说明内容、留边、后处理与 UI 边界、格式、预计物理像素宽高及实际输出目录。无法确定时说明原因，受理时复核来源和尺寸。
- `FrameOutput` 先按窗口身份排队，等 File 和截图子菜单离开实际合成画面后再取合格帧。保留窗口中其它可见内容。等待期间可按编号取消，合格的场景与视口截图继续推进。
- 新文件名保留来源类型、扩展名和防重信息，加入取源时的作品名或未命名标识。同名不覆盖。由 `Details > Capture` 按请求查看真实阶段、结果及原因，成功后可在资源管理器中定位文件、复制完整路径。定位失败单独反馈。
- 在可写副本上从真实菜单操作到解码文件，核对 OpenGL 和 Vulkan 的来源、方向、尺寸、色值、实际 UI 与回执。检查排队、目标失效、取消、写入失败及恢复。

## Capabilities

### New Capabilities

无。

### Modified Capabilities

- `editor-screenshot-capture` 细化选择前的信息、窗口等待、作品命名及已发布文件的定位操作。
- `editor-frame-graph` 收紧窗口复制的取源条件，在候选重建、暂忙和多笔请求并存时按实际合成内容判断资格。

## Impact

涉及[工作区](../../../../Editor/Panels/Workspace.cpp#L1347)、[会话交接](../../../../Editor/Session/EditorSession.cpp#L2041)、[主循环](../../../../Runtime/Main.cpp#L497)、[帧候选](../../../../Runtime/Frame.cpp#L1782)、[截图队列](../../../../Runtime/ScreenshotReadbacks.cpp)、[两端 staging 行距](../../../../RHI/Utils.hpp)、[文件命名与发布](../../../../Runtime/ScreenshotEncoding.cpp)、[平台层](../../../../Platform/CMakeLists.txt)的 Windows 定位能力及[随包说明](../../../../Runtime/Runtime.md#capture)。沿用用户截图目录、既有三种像素出口、编码库与无覆盖提交。已有文件保持原名，外部脚本若依赖旧文件名段数需适配。

本 change 完整承接 T05。排除自定义路径、指定分辨率、批量导出、渲染算法或场景格式变更。[D02 整体验收](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02)沿用计划另列证据，待最终候选与全部前置齐备后核对。后续[编辑器全流程](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d02-t06)不在本次实施范围。
