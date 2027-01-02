# Proposal

## Why

[I02-D01-T04](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t04) 承接[已归档的 T03](../2026-12-30-preview-project-textures-and-exr/tasks.md#archive-result)。提案基准 `5c4eb80` 的模型卡片只找首张基色图，同贴图的两种形状看起来一样，无贴图的模型即使加载成功也看不到轮廓。

## What Changes

- 在 Assets 列表和网格中，用当前已就绪的 glTF/GLB 源场景的实际三角形生成模型主图。按有效几何整体取景，使用统一中性背景和预览光。无贴图可辨形，同贴图能辨轮廓，相同轮廓能辨代表性材质差异。明确说明材质简化范围。
- 保留[现有加载边界](../../../specs/editor-asset-browser/spec.md#requirement-show-versioned-thumbnails-on-demand)。未登记的模型保持类型图标和加载提示，浏览不读模型正文。既有加载入口、默认或显式源 scene、刷新、卸载和候选确认语义不变。即使当前场景实例固定了别的版本，卡片也只说明对应的源资产。
- 按实际可见范围和显示尺寸分批准备。等待、无可绘制表面、失败、被换出或超预算时保留模型标识、名称与可查原因。旧结果不得跨源 scene、版本、项目或尺寸误用。保留已发引用，限制后台工作和存储。
- 按[计划](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01)与[试用 23](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)中模型辨认的部分验收。对照无贴图、同图异形、同形异材、同源多 scene 及失败恢复，核对两端实际操作、主视口与文档隔离。
- 限于模型卡片。不增加模型查看器、相机交互、自动导入或资产格式。多 scene 名称选择、拖放、实例化和指派增强由 [T05](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t05) 承接。大模型在本项核对浏览与真实状态，原版大模型完整出图仍归 [I03-D02](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d02)。

## Capabilities

### New Capabilities

无。

### Modified Capabilities

- `editor-asset-browser` — 扩展按版本交付缩略图的要求，规定模型几何与材质辨认、来源匹配、受限退路和浏览隔离。

## Impact

主要影响 [Editor 预览生成与调度](../../../../Editor/ImGui/AssetThumbnails.cpp#L419)、[目录行](../../../../Editor/Panels/DirectoryView.cpp#L604)、[模型详情](../../../../Editor/Panels/AssetPanel.cpp#L296)、[Resources](../../../../Editor/Diagnostics/Panels.cpp#L490) 及相应使用和安装说明。复用[不可变模型记录](../../../../Engine/Asset/ModelAsset.hpp#L415)、[可选 UI 纹理交付](../../../specs/editor-ui-rendering/spec.md#requirement-isolate-optional-asset-previews-from-ui-texture-pressure)与现有截图分层。无需改变正式导入、主场景渲染、RHI、Shader、场景文件、用户设置或安装素材。
