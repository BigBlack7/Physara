# Proposal

## Why

[D18-T01](../../../../Docs/Developments/D18-Vulkan.md#d18-t01) 已能按设备创建请求核对能力，[D18-T02](../../../../Docs/Developments/D18-Vulkan.md#d18-t02) 已能管理窗口和呈现，但通用 RHI 消费者还不能在这些设备上创建资源。[D18-T03 · 迁移 Vulkan 资源与视图](../../../../Docs/Developments/D18-Vulkan.md#d18-t03) 需要先确定每份存储由谁释放、每个视图能访问什么、主机何时可以读写，供下一步绑定和命令实现使用。

## What Changes

- 在 Vulkan 原生边界借用已创建的设备，通过同一套 `RHI::Device`、资源描述、引用和 Validation 入口创建 Buffer、Texture、视图、Sampler 与 Framebuffer。区分自有存储和宿主借出的交换链图像。
- 按实际启用项和资源用途判定格式、形状、样本、字节范围、对齐及附件兼容性，保留可追溯的内存需求、初始状态和失败诊断。非法输入在 Debug 和 Release 均拒绝。
- 实现有方向的主机映射，按真实内存属性和 `nonCoherentAtomSize` 处理写后刷新、读前失效及访问顺序。用真实分配和已知字节验证主机读写，分开记录原生观测、受控对照和硬件缺口。
- 更新固定 NVRHI 来源对应、许可与差异记录，验证创建失败、依赖保活和销毁顺序。

## Capabilities

### New Capabilities

- `vulkan-device-resources` — Vulkan 设备上的资源创建、内存绑定与映射、视图和附件解释、借用及释放。

### Modified Capabilities

无。沿用 [rhi-public-contract](../../../specs/rhi-public-contract/spec.md)、[rhi-common-validation](../../../specs/rhi-common-validation/spec.md)、[vulkan-device-profile](../../../specs/vulkan-device-profile/spec.md) 和 [vulkan-window-presentation](../../../specs/vulkan-window-presentation/spec.md)。保留 [OpenGL 资源行为](../../../specs/opengl-device-resources/spec.md)及[独立纹理与采样器 ABI](../../../specs/shader-build/spec.md)。

## Impact

- 依据[架构 7.8](../../../../Docs/Architecture.md#vulkan)、[7.2](../../../../Docs/Architecture.md#rhi-objects) 和 [1.3](../../../../Docs/Architecture.md#shader-build)。落点为 [RHI/Vulkan.hpp](../../../../RHI/Vulkan.hpp)、[PhysaraRHIVulkan](../../../../RHI/Vulkan/CMakeLists.txt) 及其后端源文件。复用 Common 与 Validation，仅按已证实的公共校验缺口调整。Platform 限于设备和窗口图像的私有借用与释放，更新[来源说明](../../../../RHI/README.md#vulkan-profile)和[构建说明](../../../../Docs/Build.md)。
- 验收截至真实 Vulkan 资源、映射与主机访问、原生生命周期。T04 负责描述符、Shader 与 Pipeline，T05 负责正式命令、版本使用、在途退休及 copy/readback 可见性，T06 将取得目标导入 Graph 并接入产品。保持 OpenGL 启动方式、通用头依赖和上层算法不变，不据本次结果宣称像素绘制或双后端交付。
