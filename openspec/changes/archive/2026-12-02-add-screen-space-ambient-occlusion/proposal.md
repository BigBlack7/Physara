# Proposal

## Why

[D14-T02](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d14-t02) 要让接触处和局部凹陷对环境照明产生可见遮蔽。D14-T01 已交付三条路径共用的完整不透明表面和深度层级，当前不透明着色仍向共享光照入口提供单位屏幕可见性。 [前置验收](../2026-12-02-prepare-screen-space-inputs/tasks.md#final-verification) · [共享光照入口](../../../../Shaders/Lighting/OpaqueLighting.glsl)

## What Changes

- 按当前 View 的实际采样相机和有效渲染矩形计算世界半径 SAO。以有界 spiral 采样、深度和法线感知过滤及上采样交付有限的屏幕可见性，覆盖透视与正交相机。 [屏幕效果合同](../../../../Docs/Architecture.md#surface-effects)
- Forward、Forward+ 和 Deferred 的正常单样本 Physical Lighting 共享这一结果。完整不透明表面提供遮挡，合格不透明片元只在间接光入口合并材质 AO 和屏幕 AO。关闭、强度为零或当轮无法提供可用 AO 时采用单位屏幕可见性。 [光照合同](../../../../Docs/Architecture.md#lighting)
- View 持有独立请求与有效回执。主 View 在现有 Renderer 设置中提供开关、档位、半径、bias 与强度，并在已有 Surface Preview 检查实际生效的屏幕可见性。旧 v1 场景和新建 View 的缺省为关闭，主 View 的合法请求随场景保存。
- 随实际存活的 View 和颜色读者准备相关程序、图资源和上传。启用、退回中性与恢复都按真实接受的颜色生产确认，预览仍按自身 UI 读者准入。

## Capabilities

### New Capabilities

- `screen-space-ambient-occlusion` 定义 SAO 的表面来源、世界尺度、有限档位与按当前表面过滤的可见性输出。

### Modified Capabilities

- `environment-lighting` 定义当前屏幕可见性与材质 AO 的合并位置及间接光作用域。 [现有规格](../../../specs/environment-lighting/spec.md)
- `view-preparation` 增加 AO 请求校验、存活需求、同帧接受、准入退路与兼容前驱结算。 [现有规格](../../../specs/view-preparation/spec.md)
- `editor-viewport-output` 增加主 View 的 SAO 设置、有效状态和实际屏幕可见性预览。 [现有规格](../../../specs/editor-viewport-output/spec.md)
- `scene-document-persistence` 增加 v1 主 View 的可省略 AO 请求对象及完整恢复合同。 [现有规格](../../../specs/scene-document-persistence/spec.md)

## Impact

- 涉及 Renderer 路径准备与屏幕 Pass、Shader 产品及反射 ABI、共享环境光照、Runtime 组图与接受、Editor 面板和场景文档。实施及原生验收沿用 Windows x64/MSVC 与 OpenGL 4.6 单样本基线。 [构建入口](../../../../Docs/Build.md)
- 本次范围覆盖 D14-T02。直接光接触阴影、前帧 SSR 与组合阶段压力验收分别由 D14-T03、D14-T04 和 D14-T05 承接。 [D14 工作包](../../../../Docs/Developments/D14-D15-ImagePipeline.md#dev-d14)
