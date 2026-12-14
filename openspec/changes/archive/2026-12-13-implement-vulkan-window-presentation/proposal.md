# Proposal

## Why

[D18-T01](../../../../Docs/History/Initial.md#d18-t01) 已验证真实设备创建和单队列提交，尚未取得、归还或退休过窗口图像。[D18-T02](../../../../Docs/History/Initial.md#d18-t02) 要在接入渲染资源和整帧之前，明确当窗口变化、帧取消或原生操作失败时，谁仍持有图像和同步对象，何时可以再次使用或销毁。

## What Changes

- 在 Platform 增加可独立消费的 Vulkan 原生宿主。复用现有进程独占、线程、窗口身份、事件与诊断规则，通过 GLFW 创建无 GL context 的窗口和 surface。由宿主掌管 instance、设备、同族单队列、交换链及其子对象。
- 沿用 T01 的候选和创建链，按具体 surface 复核图像用途及交换链条件。把可靠的呈现资源退休机制作为本次窗口路径的额外条件，缺失时报告该候选的具体限制，保留设备侧结果。
- 建立有界、一次性取得及提交交接。覆盖已取得但未提交时的取消、已提交后的呈现失败、暂停与恢复、窗口变化、按代重建、可重试关闭及设备失效。分别观察提交接受、GPU 完成、呈现结果和呈现资源可释放。
- 在真实窗口上用最小颜色初始化与呈现验证协议，验证拒绝及回滚分支，并回归共用宿主变更对 OpenGL 的影响。

## Capabilities

### New Capabilities

- `vulkan-window-presentation` — Platform 原生 Vulkan 窗口的准入、图像取得、同步、取消、重建、呈现退休和关闭。

### Modified Capabilities

无。沿用 [vulkan-device-profile](../../../specs/vulkan-device-profile/spec.md) 的基础准入及按需启用规则。[native-window-host](../../../specs/native-window-host/spec.md) 的现有产品创建、环境快照和 WGL 设置仍以 OpenGL 为前提。[opengl-window-presentation](../../../specs/opengl-window-presentation/spec.md)、[window-input](../../../specs/window-input/spec.md)、[frame-slot-lifecycle](../../../specs/frame-slot-lifecycle/spec.md) 和 [runtime-lifecycle](../../../specs/runtime-lifecycle/spec.md) 的现有行为保持不变。

## Impact

- 依据[架构 7.8](../../../../Docs/Architecture/RHI.md#vulkan)、[10.3](../../../../Docs/Architecture/Output.md#present) 和 [11.5](../../../../Docs/Architecture/Lifetime.md#shutdown)。主要落点为 `Platform/VulkanDeviceHost.cpp`、[DeviceHost](../../../../Platform/DeviceHost.cpp)、[GLFW 窗口](../../../../Platform/GlfwWindow.cpp)、[呈现合同](../../../../Platform/Presentation.hpp)、[Vulkan 设备请求](../../../../RHI/Vulkan.hpp)及相关私有构建依赖。按实际支持范围更新[构建说明](../../../../Docs/Build.md)和[来源及能力说明](../../../../RHI/README.md#vulkan-profile)。
- 验收截至宿主真实取得、最小提交与呈现、取消、重建和退出。T03 包装图像与视图，T04 接入管线，T05 接入通用队列与命令，T06 才将目标导入同一 Graph 并选择产品后端。此次不新增产品参数、不向 Engine 暴露 token 或原生类型，不验收渲染画质或成本。
