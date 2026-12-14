# Proposal

## Why

[D18-T07 · 核对 OpenGL 与 Vulkan 的渲染与能力一致性](../../../../Docs/History/Initial.md#d18-t07) 的前置 [T06 整帧呈现](../2026-12-13-integrate-vulkan-editor-frame-presentation/tasks.md#final-native) 已验收。用户现在能选择后端打开同一场景，仍需证明相同有效配置下两者保留了相同的表面、光照、时域结果和编辑行为，并能解释受设备限制的差异。

## What Changes

- 在同一产品候选上按设备登记最低能力、实际启用项、所选窗口和有效画质。区分正常接受、明确拒绝、合法降级与未验证配置，保留原有 OpenGL 支持范围。按维护者 2026-12-14 确认，Vulkan 先尝试独显，允许通过全部条件的核显，候选均不合格时拒绝启动。本轮以 RTX 4080 Laptop 和能力门槛验收 Vulkan。
- 对照两后端的 Forward、Forward+、Deferred 和各自的 None、FXAA、TAA，追踪从几何、HDR 和深度到含 UI 窗口的实际生产与呈现。按格式和算法预先规定比较区域、误差界及失败条件。
- 用可辨的静态 glTF/GLB 材质和几何验证目标扩展、灯、阴影、透明与折射、SSR、镜头和显示。核对非零实例与索引、绕序和上下方向、异步拾取、三类截图、Shader 热重载、图池复用及在途退出。
- 将缺失工作、超差和错误退休追到实际负责的模块，按原合同修复可复现问题。留下可复测的输入、判据、结果及覆盖限制，供后续同画质比较使用。

## Capabilities

### New Capabilities

无。

### Modified Capabilities

- `vulkan-window-presentation` 规定物理设备的尝试顺序、独立准入与无合格设备时的结果。
- `project-baseline` 增加双后端产品的一致性验收要求，规定哪些设备和帧可以比较、怎样证明等价、哪些证据缺口阻止验收。沿用各生产者的现行合同与既有 OpenGL 验收要求。

## Impact

- [产品帧](../../../../Runtime/Frame.cpp)、[Renderer](../../../../Engine/Renderer/)、[Editor](../../../../Editor/)、[Platform](../../../../Platform/) 与 [RHI](../../../../RHI/) 共同提供证据。遵循[验证](../../../../Docs/Architecture/Lifetime.md#tests)、[Vulkan 边界](../../../../Docs/Architecture/RHI.md#vulkan)、[坐标与颜色](../../../../Docs/Architecture/Runtime.md#conventions)和[三路径着色](../../../../Docs/Architecture/Shading.md#opaque-shading)。继续使用同一 Scene、Shader 包、物理模型和渲染图。
- 验收以真实设备上的配对结果、独立参考和完成记录为准。指定设备或必需输出缺证时对应项待验收。无新增产品选项、依赖、素材分发或测试框架，不改变默认后端。
- [D18-T08](../../../../Docs/History/Initial.md#d18-t08) 负责成本比较、安装、用户说明与正式交付。本次不承诺性能、未实测硬件或新渲染特性。
