# Proposal

## Why

D16-T03 要让用户在主视口直接调整层级树选中的实体，并辨认实体与网格、灯光、相机和前景遮挡的关系。现有编辑器已提供本地 TRS Inspector、相机导航、统一输入路由和已接受图像映射，可以在这些入口上补齐视口操作与显示。 [D16-T03](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t03) · [已完成的前置 D16-T01](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t01)

## What Changes

- 为主视口提供移动、旋转、缩放及 World/Local 控件。Gizmo 与有效图像对齐，经父逆变换生成合法的本地 TRS，明确报告不可表达的操作。一轮拖拽可逐帧预览，释放后一次 Undo/Redo，取消时恢复仍有效的原目标。
- 将 Gizmo 手势接入现有输入归属和捕获合同。正常已接受图像、当前布局、选择和相机共同限定新手势的起点。相机、文本和模态继续使用各自的输入入口，隐藏或失效会结束旧手势。
- 在当前正常主视口显示世界网格、灯与相机图标和选中表面轮廓。按本次实际生产相机把稳定显示与采样深度配对，在显示变换后合成。编辑可视化只影响当前主视口，选中实体的实际变换继续通过 Scene 的内容版本合同生效。
- 选择沿用层级树和当前会话的选择身份，图标用于显示。D16-T04 负责 GPU 拾取、图标命中策略及异步结果。截图和阶段交付沿后续工作包推进。 [D16-T04](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t04) · [D16-T05](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t05)

## Capabilities

### New Capabilities

### Modified Capabilities

- `editor-domain-edits` 增加 Viewport Gizmo 的坐标、合法性、预览和单次事务合同。
- `editor-session-input` 增加 Gizmo 的当前帧输入归属、终止及与导航竞争的合同。
- `editor-viewport-output` 定义网格、图标和选中表面轮廓、同 View 的深度映射与可见结果。
- `editor-frame-graph` 定义编辑合成的本图输入、显示色交接、活性、准入与失败处理。

## Impact

- Editor/Viewport、Panels、Session 和 Commands 分别处理显示与手势、控件意图、当帧路由和历史。Scene 交付本地变换验证及权威更新。使用仓库已固定的 ImGuizmo。新增场景变换沿用 v1 本地 TRS，Gizmo 模式与叠加属于会话。 [架构 2.3](../../../../Docs/Architecture.md#edits) · [架构 2.4](../../../../Docs/Architecture.md#viewport-input) · [架构 4.1](../../../../Docs/Architecture.md#scene) · [固定依赖](../../../../ThirdParty/README.md)
- Renderer 提供本图实际显示色、深度、CameraSnapshot 和选中几何需要的只读输入。Editor/Viewport 声明合成，Shaders/Passes 提供叠加入口，Runtime 沿现有图与稳定 token 串接到 UI 及提交。涉及产品程序的生成、绑定契约及正式 Editor 消费目标。 [架构 9.4](../../../../Docs/Architecture.md#display-output) · [架构 10.1](../../../../Docs/Architecture.md#editor-output)
