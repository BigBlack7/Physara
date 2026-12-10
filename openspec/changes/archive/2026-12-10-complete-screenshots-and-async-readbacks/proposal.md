# Proposal

## Why

D16-T04 已用原生 OpenGL staging 和 EventQuery 交付单像素拾取，正常场景图也已有有界的 GPU 计时。D16-T05 要把同样的异步完成合同用于三种截图，让用户保存物理场景 HDR、干净视口或含编辑器 UI 的窗口，并在渲染继续时看到各项请求的结果。 [D16-T05](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t05) · [D16-T04](../2026-12-09-complete-async-gpu-picking/proposal.md)

## What Changes

- 编辑器提供三个明确的截图动作。主 View 的 `SceneHDR` 从物理场景合成结果保存去预曝光的、标记为 scene-linear 的 EXR。`ViewOutput` 从显示变换后的干净视口画布保存 PNG。`FrameOutput` 从当前窗口目标的 UI 合成结果保存 PNG。三者按各自的像素范围和左上起行语义导出。
- 截图请求按身份排队，可取消，容量耗尽时即时反馈。当前图用显式 Copy→Staging 消费指定版本。只在该次复制所在的有效提交真正完成后按实际 row pitch 拷出自持 CPU 像素，再由有界作业编码和保存。有效等待、过期、取消及失败均归到该请求。
- 复用已有 Event/Timer 查询与退休权威。普通渲染、拾取及 GPU 计时各自推进。整图计时仍按原提交归属，计入该图内实际发生的截图复制。截图的 CPU 拷行、编码及文件结果由截图流程消费。
- 本包覆盖 Windows x64/OpenGL 基线、主 View 场景出口和当次编辑器窗口客户区。模块化诊断和整个编辑流程的关闭验收分别由 D16-T06、D16-T07 承接。 [D16-T06](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t06) · [D16-T07](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t07)

## Capabilities

### New Capabilities

- `editor-screenshot-capture` 规定三个用户动作、源和尺寸、非阻塞状态、取消及输出文件的颜色与方向。

### Modified Capabilities

- `editor-frame-graph` 增加截图的显式图内读回、预录制准入及按实际接受提交交付和退休的合同。
- `render-frame-statistics` 明确新增复制 Pass 进入现有整图计时的范围，以及截图完成与可用计时各自按原提交消费的行为。

## Impact

- Editor 会话提交类型化意图和显示状态。Runtime 将实际 View/窗口生产者连接到截图读回，在宿主线程消费查询及映射。现有 RenderGraph、RHI 和 Platform 分别提供依赖、传输与取得/提交回执。 [图资源与依赖](../../../../Docs/Architecture.md#graph-resources) · [编辑合成](../../../../Docs/Architecture.md#editor-output) · [呈现](../../../../Docs/Architecture.md#present) · [读回](../../../../Docs/Architecture.md#readbacks)
- CPU 编码端复用仓库固定的 TinyEXR 和 stb，并以 Core 有界作业保存独立拥有的像素与元数据。视口颜色角色和读回行序沿用已有合同。 [颜色和行序](../../../../Docs/Architecture.md#conventions) · [显示输出](../../../../Docs/Architecture.md#display-output) · [固定依赖](../../../../ThirdParty/README.md)
