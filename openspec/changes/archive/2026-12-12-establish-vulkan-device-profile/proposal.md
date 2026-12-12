# Proposal

## Why

[D17 与 M4](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d17-exit) 已交付 OpenGL 基线，现有公共 RHI 和 Shader 包保留了 Vulkan 接口与绑定语义，但还没有可供宿主采用的 Vulkan 设备准入依据。[D18-T01](../../../../Docs/Developments/D18-Vulkan.md#d18-t01) 要在移植资源和命令前，确定哪一台设备、哪一族队列及哪些实际启用的能力能承接现有渲染器，并让不满足条件的原因可复查。

## What Changes

- 按 [NVRHI 固定快照](../../../../Docs/Reference/NVRHI/InterfacesAndDevice.md#n2) 建立 Vulkan 源文件与 Physara 目标的对应关系，区分已移植、待移植和本期排除的内容，记录命名、许可、加载与提交语义的必要差异。
- 在 Vulkan 后端边界提供可供 Platform 消费的基础能力判定与设备创建请求。以 Vulkan 1.3 核心入口和单 Graphics 队列为起点，分开报告物理支持、拟启用项、实际创建结果和未实现能力。
- 用现有三路径单样本渲染、UI、读回和计算的真实消费要求约束格式、用途组合、尺寸、样本、布局与绑定限额。按候选报告缺项，拒绝用另一台设备的能力、GL 绑定数或扩展名补足。
- 接入可离线重建的最小依赖，隔离原生头和运行期 loader，保留通用 RHI 独立消费和现有 OpenGL 启动行为。用真实设备验证通过路径，用可定位的反例验证拒绝路径。

## Capabilities

### New Capabilities

- `vulkan-device-profile` — 固定来源、构建与原生加载边界、基础设备和队列准入、Renderer 需求匹配、创建结果与能力报告。

### Modified Capabilities

无。沿用 [project-baseline](../../../specs/project-baseline/spec.md)、[rhi-public-contract](../../../specs/rhi-public-contract/spec.md)、[rhi-common-validation](../../../specs/rhi-common-validation/spec.md) 和 [shader-build](../../../specs/shader-build/spec.md)。现有 [native-window-host](../../../specs/native-window-host/spec.md) 的 OpenGL 就绪条件和 [runtime-lifecycle](../../../specs/runtime-lifecycle/spec.md) 的产品入口继续有效。

## Impact

- 涉及 `RHI/Vulkan.hpp`、`RHI/Vulkan/`、[RHI 来源记录](../../../../RHI/README.md)、Platform 私有接入边界、根与相关模块 CMake、[第三方清单](../../../../ThirdParty/README.md) 和[构建说明](../../../../Docs/Build.md)。遵循[架构 7.1](../../../../Docs/Architecture.md#rhi)、[7.7](../../../../Docs/Architecture.md#capabilities)、[7.8](../../../../Docs/Architecture.md#vulkan)。参考快照不进入正式构建。
- 本包验收到真实候选的能力判定和最小原生创建、提交前提验证。产品宿主及呈现寿命由 T02 接手，资源、绑定、命令由 T03–T05 接手，产品选择、画面一致性和最终部署由 T06–T08 验收。保持现有 Scene、Renderer、RenderGraph、Editor 和 Shader ABI，无新增产品开关或上层后端分支。
