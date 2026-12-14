# Proposal

## Why

D15-T01 已交付同 View 的成功提交历史协议，D15-T02 已交付雾后的当前预曝光 HDR。D15-T03 在已有合成对上实现静态场景的时域抗锯齿，使三条渲染路径在相机移动、遮挡变化和曝光调整时都能交付可验证的稳定 HDR。 [开发计划](../../../../Docs/History/Initial.md#d15-t03) · [TAA 架构合同](../../../../Docs/Architecture/Output.md#taa)

## What Changes

- 为 Forward、Forward+ 和 Deferred 的单样本 Physical Lighting 接入同一个 1:1 HDR TAA。以每 View 的采样序列驱动光栅抖动，在雾后重建稳定颜色，按相机重投影、深度、邻域与曝光累积历史。
- 从共享折射与排序 Alpha Blend 交付实际像素的透明失效标记。TAA 在多层透明、显露、空背景和无合格前驱处回退当前重建。成对历史采用本次 `TaaHdr`、合成 raw D32 和覆盖信息，由本 View 的成功场景提交确认。 [历史合同](../../../../Docs/Architecture/Output.md#temporal-contract) · [提交合同](../../../../Docs/Architecture/Lifetime.md#history-commit)
- 通过已有 AA 请求和主 View 文档事务接入 TAA。视口报告实际接受的 AA 和准备原因。选中的 HDR 交给现有显示变换，按生产角色提供显示前稳定色及带配对深度的时域前采样色。 [路径合同](../../../../Docs/Architecture/Frame.md#paths) · [显示合同](../../../../Docs/Architecture/Output.md#display-output)

## Capabilities

### New Capabilities

本次扩展现行能力。

### Modified Capabilities

- `display-post-processing` 定义 1:1 重建、深度拒绝、曝光重标定与累积，并明确 TAA、显示映射和 HDR 读回的接口。 [现行规格](../../../specs/display-post-processing/spec.md)
- `static-forward-rendering` 规定实际透明贡献的失效标记如何随当前合成对交付。 [现行规格](../../../specs/static-forward-rendering/spec.md)
- `view-preparation` 定义 TAA 候选准入、采样序列、角色兼容和成功提交后的配对历史发布。 [现行规格](../../../specs/view-preparation/spec.md)
- `editor-viewport-output` 扩展已接受 AA 的显示与有效图像映射。 [现行规格](../../../specs/editor-viewport-output/spec.md)
- `scene-document-persistence` 扩展 v1 主 View 的 AA 请求值域。 [现行规格](../../../specs/scene-document-persistence/spec.md)

## Impact

涉及 View 与相机准备、共享透明合成及 PostProcess、Shader 产品包与图资源准入、Runtime 的导出确认、Editor 的 AA 请求及 v1 读写。缺少 AA 字段的旧 v1 文件继续采用 None。保存的 `taa` 请求由含此扩展的读取器恢复。 [View 请求与数据边界](../../../../Docs/Architecture/Scene.md#camera)

`ReflectionHdr` 按透明前的实际光栅生产继续供 SSR 使用。TAA 的前驱与稳定导出在镜头、显示和编辑叠加之前结算。D15-T04 至 T07 分别负责镜头、显示终版和阶段序列门槛。 [后续工作包](../../../../Docs/History/Initial.md#d15-t04)
