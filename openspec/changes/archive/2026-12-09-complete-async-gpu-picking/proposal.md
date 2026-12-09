# Proposal

## Why

D16-T04 让用户在主视口直接选中画面中的静态实体或编辑器图标。D16-T03 已交付统一输入归属和配对的视口图像、深度及叠加，当前模型选择仍来自层级树，现有 OpenGL staging 与 EventQuery 可以承接点击后的异步结果。 [D16-T04](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t04) · [前置 D16-T03](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t03)

## What Changes

- 将符合当前输入归属的主视口单击转换为一次替换选择意图。点击采用已接受场景图像的有效矩形，已获得输入的控件、Gizmo 和相机继续消费自己的事件。
- 由正常主 View 按需产生 `R32_UINT` ID 并读回一个像素。`0` 表示背景，`1..N` 对应该请求捕获的身份表。拾取使用静态实例的实际几何与材质覆盖，普通 alpha BLEND 点击穿透，写入代表深度的透射表面可选。接受叠加的灯或相机图标经 CPU 命中和配对深度确认可见后优先。
- 用实际提交的完成查询异步交付结果。只应用仍匹配 Scene、View、相机、布局及最新选择意图的结果。有效背景清除选择，过期或失败保留现有选择。层级树选中、清空及后续点击统一使旧请求失效。
- 本包覆盖原生 OpenGL 主视口拾取及其选择失效检查。D16-T05 承接截图出口、图像编码和通用读回消费者。 [D16-T05](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t05)

## Capabilities

### New Capabilities

### Modified Capabilities

- `editor-session-input` 规定合格视口点击、控件优先级、取景和像素映射。
- `editor-domain-edits` 将视口结果接入统一选择入口，规定新意图、运行期实体代和迟到结果的应用规则。
- `editor-viewport-output` 规定静态、扩展和透射表面的 ID 覆盖以及配对图标的可选范围与优先级。
- `editor-frame-graph` 规定按需 ID 与单像素复制、实际提交和有界轮询、失效与安全退休。

## Impact

- Editor 的 Viewport 和 Session 分别提供点击映射与选择意图的所有权。Runtime 在正常图上配对帧输出、接收读回票据并将完成结果交回会话。 [视口输入](../../../../Docs/Architecture.md#viewport-input) · [异步拾取](../../../../Docs/Architecture.md#readbacks)
- Renderer 与产品 Shader 使用同一 View 的已准备几何、材质覆盖和代表深度。图编排沿用 RHI 既有整数格式、staging 和 EventQuery 接口。 [静态几何](../../../../Docs/Architecture.md#geometry) · [图存储与读回](../../../../Docs/Architecture.md#graph-resources)
