# Proposal

## Why

[D18-T06 · 接通整帧图、UI 与窗口呈现](../../../../Docs/History/Initial.md#d18-t06) 的前置 [T02 宿主](../../../specs/vulkan-window-presentation/spec.md)、[T03 资源与视图](../../../specs/vulkan-device-resources/spec.md)及 [T05 命令与退休](../../../specs/vulkan-command-execution/spec.md)已验收，但窗口目前只能独立清色，产品帧仍依赖 OpenGL 的末端复制。需要让同一个 Physara 编辑器把真实场景与 UI 绘制到本次取得的 Vulkan 图像，并在取消、重建和失效时正确收回每一份工作。

## What Changes

- 在唯一可执行文件提供 `--backend=opengl` 与 `--backend=vulkan`，省略时沿用 OpenGL。可见与隐藏共用主循环，显式选择失败给出所选后端及具体原因，不静默回退。
- 在现有平台边界装配已验证的产品设备及窗口能力。沿用 Scene、Shader 包、View、渲染图、ImGui RHI renderer、稳定纹理身份、设备资源池与三个帧槽。
- 让图按宿主要求导入并交还原窗口目标。OpenGL 保留采样复制与交换，Vulkan 在同一次 Graphics 提交中等待取得信号、执行完整图、交回 Present 并发出完成信号，再由宿主呈现。
- 区分未提交取消、成功提交、渲染完成和呈现退休。核对安全 UI、挂起恢复、在途换代、失配、错误与退出，保证历史、上传和读回只归属于自己的有效工作。

## Capabilities

### New Capabilities

无。现有入口、窗口协议和图合同已覆盖本次职责。

### Modified Capabilities

- `runtime-lifecycle` 规定启动参数、产品就绪、真实设备诊断和可恢复呈现结果。
- `vulkan-window-presentation` 增加窗口与 RHI 录制的授权、合并提交和双重退休条件。
- `render-graph-compilation` 明确按宿主校验呈现出口及实际角色，拒绝错用采样能力。
- `render-graph-execution` 规定两种呈现目标的原对象、实际状态和最后一次访问交接。
- `editor-frame-graph` 规定共用合成、失败录制处理、业务发布和帧槽与窗口代的独立复用。

## Impact

- [Runtime](../../../../Runtime/Main.cpp) 与[产品帧](../../../../Runtime/Frame.cpp)继续编排产品。[Platform](../../../../Platform/DeviceHost.hpp) 负责窗口与呈现，[Vulkan RHI](../../../../RHI/Vulkan/Queue.cpp) 负责同队列命令与完成。[渲染图](../../../../Engine/Renderer/RenderGraph/GraphCompiler.hpp)与 [UI](../../../../Editor/ImGui/UiRenderer.cpp)只消费通用合同。保留现有 RHI 公共接口、离线构建和 GL 启动条件，更新[构建与运行说明](../../../../Docs/Build.md)。
- 按[架构 7.8](../../../../Docs/Architecture/RHI.md#vulkan)、[整帧流程](../../../../Docs/Architecture/Runtime.md#frame-flow)、[UI](../../../../Docs/Architecture/Output.md#imgui-renderer)与[呈现](../../../../Docs/Architecture/Output.md#present)验收。需在真实窗口运行完整编辑器，证明非空场景、UI 像素、提交及退出，保留 OpenGL 回归。无窗口能力的设备据实记录。
- [T07](../../../../Docs/History/Initial.md#d18-t07) 负责三路径、效果与功能的跨后端等价性，[T08](../../../../Docs/History/Initial.md#d18-t08) 负责成本、安装和正式支持矩阵。本次沿用单队列设备基线，按产品实际用途启用已有能力，不增加第二套渲染器或测量程序。
