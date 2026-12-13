# Proposal

## Why

[D18-T03](../../../../Docs/Developments/D18-Vulkan.md#d18-t03) 已交付 Vulkan 资源、视图和附件，但同一设备仍拒绝创建绑定、Shader 和 Pipeline。[D18-T04 · 迁移 Vulkan 绑定、Shader 与 Pipeline](../../../../Docs/Developments/D18-Vulkan.md#d18-t04) 要让现有 Shader 包和公共 RHI 消费者能在真实设备上准备可用的图形与计算管线，为 T05 提供可核对的布局、状态与引用。

## What Changes

- 通过现有设备入口创建普通 BindingLayout 和不可变 BindingSet。把逻辑集合、寄存器类别、槽和数组元素映射到原生描述符，保留独立 Texture 与 Sampler、精确视图及缓冲范围。
- 从既有 canonical SPIR-V 创建自持的 Shader，按实际活动接口核对阶段、布局、输入输出、常量、存储访问和设备限额。保持打包与直接 RHI 输入各自的准入条件。
- 创建 InputLayout、PipelineLayout、动态渲染 Graphics Pipeline 和独立 Compute Pipeline。保留目标兼容性、固定状态、命令动态状态声明及设备内的准确复用条件。
- 验证描述符版本、动态偏移顺序、依赖保活、失败回退和实际原生销毁。按固定来源记录适配差异，以真实包、直接消费者和错误输入验证 Debug 与 Release。

## Capabilities

### New Capabilities

- `vulkan-shader-pipelines` — Vulkan 设备上的有限绑定与描述符、Shader ABI、原生管线准备、兼容复用及执行前所有权。

### Modified Capabilities

无。沿用 [RHI 公共合同](../../../specs/rhi-public-contract/spec.md)、[Common 与 Validation](../../../specs/rhi-common-validation/spec.md)、[设备基础](../../../specs/vulkan-device-profile/spec.md)、[资源与视图](../../../specs/vulkan-device-resources/spec.md)和 [Shader 构建](../../../specs/shader-build/spec.md)。保留 [OpenGL 的组合采样与程序准备](../../../specs/opengl-shader-pipelines/spec.md)和[既有代际发布](../../../specs/shader-generation-reload/spec.md)行为。

## Impact

- 按[架构 7.8](../../../../Docs/Architecture.md#vulkan)、[7.2](../../../../Docs/Architecture.md#rhi-objects) 和 [1.3](../../../../Docs/Architecture.md#shader-build)，主体落在 [PhysaraRHIVulkan](../../../../RHI/Vulkan/CMakeLists.txt)。补齐已证实的公共校验差异，复用仓库内验证与反射依赖，更新[移植记录](../../../../RHI/README.md#vulkan-profile)和[构建说明](../../../../Docs/Build.md)。公共头、包格式、上层渲染路径和产品启动方式不变。
- 验收截至实际写入的描述符、成功创建的原生 PSO 和执行前寿命。[T05](../../../../Docs/Developments/D18-Vulkan.md#d18-t05) 接续命令绑定、动态值、同步、在途更新与完成退休。[T06](../../../../Docs/Developments/D18-Vulkan.md#d18-t06) 接入整帧和产品选择。像素等价、成本与部署分别留给 T07、T08。
