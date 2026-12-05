# Proposal

## Why

D15-T03 已为三种不透明路径交付雾后的当前 HDR、稳定 TAA 输出和独立的历史导出。View 已有传感器、焦距、光圈和对焦距离，D15-T04 让这些参数实际驱动透视视口的景深，并使镜头处理后的显示颜色和时域历史各自引用正确的生产版本。 [工作包](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d15-t04) · [前置验收](../2026-12-04-add-hdr-taa/tasks.md#final-verification)

## What Changes

- 在 Forward、Forward+ 和 Deferred 的单样本 Physical Lighting 中接入一个共享的物理景深 profile。在当前 HDR 或稳定 TAA HDR 上，按实际透视镜头和配对代表性深度求有符号 CoC，经近远分层、tile 膨胀和有界 gather/filter 合成。 [镜头合同](../../../../Docs/Architecture.md#lens-effects)
- 将景深合成接在 TAA 解析之后、显示变换之前。显示前读回采用实际送入 ColorGrading 的预曝光 HDR。当前颜色与代表性 D32、稳定 TAA 历史、透明前反射历史继续各按自己的生产点和栅格交付。 [时域合同](../../../../Docs/Architecture.md#temporal-contract) · [显示合同](../../../../Docs/Architecture.md#display-output)
- 为每个 View 提供默认关闭的景深请求。使用已有的相机物理参数编辑，显示请求、与当前输出匹配的实际状态和旁路原因。正交请求保留，继续交付该投影的正常画面。主 View 的开关随 v1 文档保存和恢复。 [相机合同](../../../../Docs/Architecture.md#camera)

## Capabilities

### New Capabilities

本次扩展现行能力。

### Modified Capabilities

- `display-post-processing` 定义薄透镜 CoC、当前 HDR 与代表性深度的配对、近远场合成及实际显示输入的读回。 [现行规格](../../../specs/display-post-processing/spec.md)
- `view-preparation` 定义每 View 的景深准入、无效果旁路、成功提交确认，以及与 TAA 和 SSR 生产身份的关系。 [现行规格](../../../specs/view-preparation/spec.md)
- `editor-viewport-output` 定义景深开关、镜头参数入口、匹配的有效状态和用户可见的准备原因。 [现行规格](../../../specs/editor-viewport-output/spec.md)
- `scene-document-persistence` 定义 v1 主 View 可省略的景深请求及原子恢复。 [现行规格](../../../specs/scene-document-persistence/spec.md)

## Impact

涉及 View 请求与相机准备、共享 `ForwardOutput`、Renderer/PostProcess、图资源和 Shader 产品包、Runtime 的导出及接受路径，以及 Editor 的相机面板、View 命令和 v1 读写。已有场景缺省采用 Off。已保存的 `physical` 请求由含此变更的 v1 读取器恢复。

D15-T05 负责 Bloom，D15-T06 负责显示链终版与兼容矩阵，D15-T07 负责镜头、时域序列及颜色的阶段出口验收。 [后续工作包](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d15-t05)
