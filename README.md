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
  <a href="Docs/Build.md#backend-support"><img src="https://img.shields.io/badge/Vulkan-1.3-9E454E?style=flat&amp;labelColor=263844" alt="Vulkan 1.3"></a>
  <a href="RHI/README.md"><img src="https://img.shields.io/badge/OpenGL-4.6-76AFC4?style=flat&amp;labelColor=263844" alt="OpenGL 4.6"></a>
  <a href="Docs/Build.md"><img src="https://img.shields.io/badge/Windows-x64-667787?style=flat&amp;labelColor=263844" alt="Windows x64"></a>
</p>

## Overview

Physara is a C++20 physically based renderer for static scenes with a lightweight editor. Its goal is to render beautiful scenery with algorithms that are easy to study and refine. Import glTF or GLB models, edit materials, lights and cameras, and save the scene as a separate JSON document. The same editor runs **Forward, Forward+ and Deferred** on OpenGL 4.6 or Vulkan 1.3.

OpenGL is the default. Use `--backend=vulkan` to select Vulkan. [Build from source](Docs/Build.md#developer-build) · [Run the editor](Runtime/Runtime.md#start) · [Tested configurations](Docs/Build.md#backend-support)

## 阅读与开发

| 目的 | 入口 |
|---|---|
| 第一次使用 | [构建与安装](Docs/Build.md) · [参考场景](Runtime/Runtime.md#example) · [编辑与保存](Runtime/Runtime.md#edit) |
| 理解渲染器 | [架构全书](Docs/Architecture.md) · [一帧的数据流](Docs/Architecture/Runtime.md#data-flow) · [三路径](Docs/Architecture/Frame.md#paths) |
| 规划与交付 | [当前迭代](Docs/Iteration.md#current-stage) · [协作流程](Docs/Iteration/Workflow.md) · [开发约定](AGENTS.md) · [初始开发索引](Docs/History/Initial.md) |
| 查行为和性能 | [已采纳规格](openspec/specs/) · [固定输入采样](Docs/Build.md#runtime-benchmark) · [画质与成本对照](Docs/Architecture/Lifetime.md#benchmark) |
| 查接口和来源 | [Shader 声明](Engine/Shader/Interface/README.md) · [RHI 移植](RHI/README.md) · [资产](Assets/README.md) · [第三方依赖](ThirdParty/README.md) · [随包通知](Runtime/RuntimeNotices.md) |

## Design references

[Filament](Docs/Reference/Filament.md) informs the rendering and display design. [NVRHI](Docs/Reference/NVRHI.md) informs the device interface and resource lifetime model. Each reference book follows the upstream implementation. The [architecture guide](Docs/Architecture.md) describes Physara's choices.

<a id="development-workflow"></a>
## A/B/C 协作流程

维护者决定范围并手动调度各独立会话。[当前任务](Docs/Iteration.md#current-stage) · [交接与停止位置](Docs/Iteration/Workflow.md#handoff) · [问题单](Docs/CodeReview.md) · [模型档位](Docs/Iteration/AgentModels.md#model-mapping)

```mermaid
flowchart TD
    C["维护者与 C 讨论问题与方案"] --> Q{"维护者确认范围？"}
    Q -->|继续讨论| C
    Q -->|确认| P["C 登记计划，交回维护者"]
    P --> A["维护者指定任务并启动 A"]
    A --> S["A 提案，按授权实施与自检"]
    S --> B["B 独立审查并注释"]
    B --> F["A 整改与自检，或说明无需修正的依据"]
    F --> R{"B 复核代码与注释"}
    R -->|未通过| F
    R -->|签收| V["A 最终验证、同步规格、归档 change"]
    V --> D{"该计划全部 D 已完成？"}
    D -->|是| H["A 归档整份计划，更新索引"]
    D -->|否| N["等待维护者调度"]
    H --> N
```
