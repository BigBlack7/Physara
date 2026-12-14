<p align="center">
  <a href="#overview">
    <img src="Assets/Editor/icon_physara.png" width="220" alt="Physara renderer logo">
  </a>
</p>

<h1 align="center"><samp>P H Y S A R A</samp></h1>

<p align="center">
  <strong>A Physically Based Renderer With Lightweight Scene Editor</strong>
  <br>
</p>

<p align="center">
  <a href="Docs/Build.md"><img src="https://img.shields.io/badge/C%2B%2B-20-368D9B?style=flat&amp;labelColor=263844" alt="C++20"></a>
  <a href="RHI/README.md"><img src="https://img.shields.io/badge/OpenGL-4.6-76AFC4?style=flat&amp;labelColor=263844" alt="OpenGL 4.6"></a>
  <a href="Docs/Build.md"><img src="https://img.shields.io/badge/Windows-x64-667787?style=flat&amp;labelColor=263844" alt="Windows x64"></a>
  <a href="Docs/Build.md#backend-support"><img src="https://img.shields.io/badge/Vulkan-1.3-9E454E?style=flat&amp;labelColor=263844" alt="Vulkan 1.3"></a>
  <a href="Docs/Iteration.md#current-stage"><img src="https://img.shields.io/badge/Status-Initial%20plan%20complete-368D9B?style=flat&amp;labelColor=263844" alt="Initial development complete"></a>
</p>

<br>

## Overview

Physara is a **C++20 rendering project** for static scenes, with a lightweight editor for working with geometry, materials, lights, and cameras.

The goal is to create **Beautiful Scenery** through rendering algorithms that remain clear enough to study, refine, and maintain. The same editor supports **Forward, Forward+, and Deferred** shading with **OpenGL 4.6** or **Vulkan 1.3**. OpenGL is the default. Start Physara with `--backend=vulkan` to use Vulkan. See the [tested configurations and hardware requirements](Docs/Build.md#backend-support).

See the [build instructions](Docs/Build.md) and [runtime guide](Runtime/Runtime.md). Follow [current iterations](Docs/Iteration.md#current-stage) or browse the [completed initial plan](Docs/Developments/Developments.md#current-stage).

## Design references

Physara draws on [Filament](Docs/Reference/Filament_Rendering_Pipeline_Analysis.md) for rendering and display design, and [NVRHI](Docs/Reference/NVRHI_RHI_Vulkan_Analysis.md) for rendering interfaces and resource management.

The linked notes document the ideas studied and the decisions made for Physara. Dependency versions and notices are collected in the [third-party guide](ThirdParty/README.md).

<a id="development-workflow"></a>
## Development workflow · A/B/C 协作流程

维护者与 C 确认需求，手动调度 A、B 的独立会话。初始开发与后续迭代共用开发、审查和验收流程。图中的整份文档归档适用于后续迭代。

```mermaid
flowchart TD
    U[维护者提出需求] --> C[Agent C 讨论与规划]
    C --> Q{维护者确认}
    Q -->|继续讨论| C
    Q -->|确认| P[写入迭代开发计划]
    P --> A[维护者启动 Agent A]
    A --> S[OpenSpec 提案与实施]
    S --> L[本地验证]
    L --> B[Agent B 独立审查与注释]
    B --> F[Agent A 整改与自检]
    F --> R[Agent B 独立复核]
    R -->|未通过| F
    R -->|通过| V[Agent A 最终验证与归档]
    V --> D{文档内全部 D 完成}
    D -->|否| N[等待维护者启动下一任务]
    D -->|是| H[整份迭代文档归档]
```

[迭代封面](Docs/Iteration.md#current-stage) · [职责与交接](Docs/Iteration/Workflow.md#handoff) · [模型分级](Docs/Developments/AgentModels.md#model-mapping)
