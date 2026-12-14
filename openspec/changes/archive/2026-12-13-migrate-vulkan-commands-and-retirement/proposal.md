# Proposal

## Why

[D18-T05 · 迁移命令、上传、barrier 与完成退休](../../../../Docs/History/Initial.md#d18-t05)承接已验收的 [T03 资源与视图](../../../specs/vulkan-device-resources/spec.md)和 [T04 绑定、Shader 与管线](../../../specs/vulkan-shader-pipelines/spec.md)。现有设备能准备对象，但[命令、提交、staging 和查询](../../../../RHI/Vulkan/Unsupported.cpp)尚不能把这些对象用于实际工作，调用方也无法凭真实完成值安全地复用上传区段、读取 GPU 结果或释放在途引用。

## What Changes

- 在当前 Vulkan 设备的单条 Graphics 队列上串行录制并批量提交。区分录制身份、队列接受、GPU 完成与资源退休，支持不等待整台设备空闲的轮询、受控等待及关闭。
- 消费现有图形和计算管线，支持直接绘制、固定数量间接绘制、计算调度、类型化清除、复制、上传及选定颜色 mip 生成。把每次执行所需的动态状态、描述符、常量版本和引用落实到本次录制。
- 让 Automatic、显式状态和 GraphManaged 共用一套同步发射路径。按实际区域与后继访问处理同态依赖和跨提交可见性，复制独立退出动态渲染作用域，保留跨帧局部更新之外的内容。
- 对主机可见存储、volatile 常量和 staging 保持版本与占用，按真实 memory flags 执行必要的缓存维护。用事件快照、时间戳和有行跨度的读回验证执行结果。
- 拒绝失配设备、越界请求和非法提交。提交失败不发布成功状态，设备丢失锁存 Fatal，宿主在采用返回票据前检查失败事实。验证提交前释放、在途替换、正常退休及失效退出。

## Capabilities

### New Capabilities

- `vulkan-command-execution` — 从现有 RHI 录制到单队列执行、同步、上传、查询、读回和完成驱动的资源退休。

### Modified Capabilities

无。遵守 [RHI 公共接口](../../../specs/rhi-public-contract/spec.md)、[Common 与 Validation](../../../specs/rhi-common-validation/spec.md)、[图执行](../../../specs/render-graph-execution/spec.md)和[帧槽寿命](../../../specs/frame-slot-lifecycle/spec.md)的现有要求。保留 [Vulkan 设备条件](../../../specs/vulkan-device-profile/spec.md)和[窗口所有权](../../../specs/vulkan-window-presentation/spec.md)。GL 的即时发出语义继续限于原后端。

## Impact

- 主要改动在 [RHI/Vulkan](../../../../RHI/Vulkan/Device.hpp)，复用 [Common tracker](../../../../RHI/Common/StateTracking.hpp)、[图录制接口](../../../../RHI/ImmediateGraphics.hpp)及 Validation。按[冻结来源](../../../../RHI/README.md#vulkan-profile)登记实际移植和差异。只在需要时补齐通用校验、构建清单和 Platform 停机衔接，保持公共 ABI 和原有 GL 入口。
- 依据[架构 7.8](../../../../Docs/Architecture/RHI.md#vulkan)、[7.4](../../../../Docs/Architecture/RHI.md#uploads)、[7.5](../../../../Docs/Architecture/RHI.md#barriers)、[11.1](../../../../Docs/Architecture/Lifetime.md#retirement)和[11.3](../../../../Docs/Architecture/Lifetime.md#readbacks)。以 Debug、Release 的真实 Vulkan 提交、可核对的字节或像素、查询结果及释放顺序验收。受控限额、故障与未覆盖硬件单列。
- [T06](../../../../Docs/History/Initial.md#d18-t06)负责产品选择、取得与呈现信号接入、完整帧图和 UI。跨后端画质与支持矩阵、部署留后续。首发不增加并行录制、多队列、MSAA、bindless、RT 或新的渲染主循环。
