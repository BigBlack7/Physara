# Proposal

## Why

[D18-T08 · 完成 Vulkan 成本、部署与交付](../../../../Docs/Developments/D18-Vulkan.md#d18-t08) 的前置 [D18-T07](../2026-12-14-verify-opengl-vulkan-rendering-parity/tasks.md#archive-close) 已归档，但当时 OpenGL 在 Intel 核显上运行，Vulkan 在 RTX 4080 Laptop 上运行，不能用这组回执比较同卡成本。维护者要求所有渲染入口优先使用高性能独显，本次需让实际选卡、同卡测量和搬移后的交付验收指向同一个产品。

## What Changes

- **BREAKING** 收紧 Windows 产品窗口的设备准入。默认 OpenGL、显式 OpenGL/Vulkan、可见、隐藏及采样均按合格独显优先、同类按可靠性能偏好从高到低选择。没有合格独显才允许合格核显。无法兑现已知的独显优先级时，诊断并停止，禁止把错卡当作合格回退。无合格硬件时拒绝运行。保留默认后端和显式选择。
- 以维护者使用的 RTX 4080 Laptop 为本次双端实机验收目标，核对实际设备和驱动。在现有正式采样中单列同票据的主机提交耗时，分开解释 CPU、GPU、呈现、宿主等待及显存相关数据。只有通过设备、画质和工作量核对的组才参与比较。
- 从空构建目录分别生成、安装和搬移 Debug 与 Release。核对唯一程序、全部正式 Shader、参考输入、运行依赖与许可。两端验证真实编辑、另存、重开、失败回滚和退出，交付可离线查阅的支持范围与排错方法。
- 留存可复测的成本结论、限制和证据。保留 OpenGL 历史基线，性能优化另立 change。按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)区分本次交付、D18 出口及初始开发封存。

## Capabilities

### New Capabilities

无。

### Modified Capabilities

- `native-window-host` 统一产品窗口的硬件排序、实际设备核验、回退及误选诊断，涵盖系统决定 OpenGL 上下文归属的情况。
- `vulkan-window-presentation` 修订 T07 的同组原枚举顺序规则，采用可验证的性能顺序，保留原编号、逐候选准入和失效协议。
- `render-frame-statistics` 让固定输入报告可复核实际选卡和主机提交区间，区分提交、交换及异步 GPU 结果。
- `project-baseline` 规定双端成本比较资格、完整运行包、搬移验收与实际支持矩阵。

## Impact

- [Platform](../../../../Platform/DeviceHost.cpp) 负责窗口设备选择及原生回执。[Runtime](../../../../Runtime/Frame.cpp) 沿用现有帧循环、[统计](../../../../Runtime/BenchmarkReport.cpp)与[安装规则](../../../../Runtime/CMakeLists.txt)。检查静态 GLFW 的高性能偏好、Windows 适配器身份、Vulkan 动态加载和随包通知。
- 现有 OpenGL 4.6 Core、Vulkan 1.3 窗口、渲染质量及退出合同继续适用。只有 OpenGL 时无需 Vulkan loader。无需第二套 renderer、后台试跑、自动改系统偏好、切换后端、下载 SDK 或更改公共 RHI。
- 本次交付覆盖声明环境下的可重建安装副本。多独显、仅核显和失败分支可用受控对照验证机制，不增加其他型号的支持承诺。外部发布、打标签和下一迭代开发不在本次范围。
