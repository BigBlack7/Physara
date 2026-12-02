# Proposal

## Why

[D14-T01](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d14-t01) 为 SAO、接触阴影和 SSR 建立同一套屏幕输入。D13 已分开透明前和合成后的深度，当前 Deferred 可交付最终 GBuffer，Forward 和 Forward+ 的普通颜色计划仍只有主 D32，三条路径还缺少配对的完整表面、分层深度和位置重建合同。 [D14 入口](../../../../Docs/Developments/Developments.md#current-stage) · [D13-T06 验收](../2026-12-01-integrate-static-transparency/tasks.md#final-verification)

## What Changes

- 按当前 View 的存活消费者提供透明前的类型化表面。Forward 与 Forward+ 共用紧凑前置表面及同一 D32，Deferred 复用经过 SurfaceAux 的最终 D32、G1 和 G3。覆盖、基底着色法线、过滤后感知粗糙度及按需的 SSR 基底资格都对应实际胜出的几何。 [路径组装](../../../../Docs/Architecture.md#paths) · [表面合同](../../../../Docs/Architecture.md#geometry)
- 在有效渲染矩形内，以当前采样投影和主 Reverse-Z 重建位置。提供按需求截断的代表性深度金字塔，规定有效样本、空白、窄边及奇数尺寸的取样语义。 [View 准备](../../../../Docs/Architecture.md#stage-5) · [屏幕效果输入](../../../../Docs/Architecture.md#surface-effects)
- 在现有主 View 表面预览中提供三路径的深度、世界着色法线、粗糙度和选定深度层级。按实际 UI 消费决定专属资源与 Pass，预览准备或准入失败时保留可交付的普通颜色和独立 View，记录当前原因。 [视口与预览](../../../../Docs/Architecture.md#editor-output)

## Capabilities

### New Capabilities

- `screen-space-surface-inputs` 定义完整不透明表面、覆盖与基底资格、位置重建和深度金字塔。

### Modified Capabilities

- `core-gbuffer` 扩展 G3 的资格约定，保持核心照明与可见路由的含义，覆盖时替换胜出者的资格。 [现有规格](../../../specs/core-gbuffer/spec.md)
- `view-preparation` 增加按所选 View、路径和有效消费者准备屏幕输入及回收预览专属需求的合同。 [现有规格](../../../specs/view-preparation/spec.md)
- `editor-viewport-output` 增加共同表面和深度层级预览，明确 mip 选择、匹配帧与准入退路。 [现有规格](../../../specs/editor-viewport-output/spec.md)

## Impact

- 涉及 Renderer/Paths、屏幕 Pass、Shader 产品接口和原生准备、RenderGraph 用途与预算、Runtime 组图及 Editor Surface Preview。单样本 OpenGL 为实施和验收基线，场景文件与 View 持久化字段沿用现有合同。 [现有路径接口](../../../../Engine/Renderer/Paths/Forward.hpp) · [现有表面预览](../../../../Engine/Renderer/Paths/SurfacePreview.cpp)
- 本工作包交付的层级服务后续 SAO 取样。接触阴影与 SSR 可读取同一套精确基础表面。遮蔽、光照接线、反射历史与跨效果阶段验收分别由 D14-T02 至 D14-T05 承接。 [后续工作包](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d14-t02)
