# Proposal

## Why

[I02-D01-T03](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t03) 承接[已归档的 T02](../2026-12-30-browse-project-assets-and-open-scenes/tasks.md#archive-result)。用户已经能在 Assets 找到纹理和环境，但[当前实现](../../../../Editor/ImGui/AssetThumbnails.cpp#L406)要先逐项 Load，固定 64 像素的最近点缩图又难以辨认细纹、透明边和明暗差异。

## What Changes

- 列表和网格先显示名字与既有类型图标，按实际可见范围分批预览项目 PNG、JPEG 和 EXR。预览不建立加载登记，不写项目，不修改活动场景。用户主动卸载的来源继续等用户重新加载。
- 从选中项放大查看同一来源，按原比例展示。普通图可区分颜色和线性数据的显示用途，颜色图正确处理透明边及棋盘底。EXR 显示完整全景，提供独立预览曝光和亮度标定信息。
- 显示等待、超限、文件失败及恢复方式。过滤、缩放、隐藏、刷新、卸载和切项目时核对来源及迟到结果。控制读取、像素和 UI 纹理成本，预览额度不足时保留可操作的工作区。
- 用[试用 23](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)中的图像辨认和过滤安全部分验收。对照同一批素材的 Load 次数、可辨细节、两端实际窗口和输出隔离。模型继续显示类型或已有的基色参考，[T04](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t04) 承接实际几何预览，[T05](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t05) 承接放置与指派。

## Capabilities

### New Capabilities

无。

### Modified Capabilities

- `editor-asset-browser` — 扩展按需缩略图，规定免 Load 的可见范围、用途、放大、独立曝光、失效与失败恢复。
- `cpu-asset-publication` — 增加仅为图像预览读取受控快照的行为，隔离正式登记、请求及载荷额度，沿用当前格式和来源校验。
- `editor-ui-rendering` — 限定可选资产预览在 UI 上传、驻留或注册额度不足时的局部退路，保留原有确认与退休条件。

## Impact

涉及 [Asset](../../../../Engine/Asset/AssetManager.hpp)、[目录条目](../../../../Editor/Panels/DirectoryView.cpp#L577)、[详情](../../../../Editor/Panels/AssetPanel.cpp#L106)、[会话](../../../../Editor/Session/EditorSession.cpp#L1156)、[托管纹理](../../../../Editor/ImGui/UiTextures.cpp#L177)及[容量显示](../../../../Editor/Diagnostics/Panels.cpp#L492)。同步受影响的使用说明。沿用现有解码器、UI 合成和设备接口，无新增外部依赖、文件格式、持久化设置或素材写入。保留原项目边界、显式资产操作、截图来源与场景预算口径。
