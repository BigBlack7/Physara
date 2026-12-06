# Proposal

## Why

D15-T05 为自发光和其他 HDR 高亮提供可调的镜头光晕。D15-T03 已交付稳定 HDR 及独立时域历史，D15-T04 已交付显示前的物理景深出口，现在可以在三条渲染路径共享的 HDR 后段接入 Bloom。 [工作包](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d15-t05) · [TAA 验收](../2026-12-04-add-hdr-taa/tasks.md#final-verification) · [景深验收](../2026-12-06-add-physical-depth-of-field/tasks.md#final-verification)

## What Changes

- 为正常单样本 Physical Lighting 增加共享的多尺度 HDR Bloom。每个 View 可选择 Off、Low 或 High，调节场景线性亮度阈值和无量纲合成增益。档位改变光晕的空间尺度，均匀亮区的单位增益保持一致。 [镜头合同](../../../../Docs/Architecture.md#lens-effects)
- 在有效 TAA 和 DoF 之后合成，ColorGrading 读取实际的镜头 HDR 出口。自发光继续使用现有 glTF 和材质光物理合同，Bloom 只传播图像高亮。当前颜色与 D32、TAA 历史和透明前反射历史各由原生产点交付。 [时域合同](../../../../Docs/Architecture.md#temporal-contract) · [显示合同](../../../../Docs/Architecture.md#display-output)
- 在主 View 提供可保存的 Bloom 请求，显示与本次图像匹配的生效档位、旁路原因或等待状态。含旧 v1 请求的场景仍以 Off 打开。主 View 和合格离屏 View 分别确认实际采用的结果。
- 在实际出图中对照曝光、超白与自发光、奇数有效矩形、关闭与资源旁路。以固定场景记录各档位的实际图资源及逻辑读写量。 [验证与测量合同](../../../../Docs/Architecture.md#tests)

## Capabilities

### New Capabilities

本次扩展现行能力。

### Modified Capabilities

- `display-post-processing` 定义 Bloom 的亮度提取、归一化多尺度重建、HDR 合成及实际显示输入的生产角色。 [现行规格](../../../specs/display-post-processing/spec.md)
- `view-preparation` 定义每 View 的 Bloom 准入、旁路、发布和历史兼容。 [现行规格](../../../specs/view-preparation/spec.md)
- `editor-viewport-output` 定义主 View 的 Bloom 编辑和对应画面的确认状态。 [现行规格](../../../specs/editor-viewport-output/spec.md)
- `scene-document-persistence` 定义主 View 在 v1 中的可省略 Bloom 请求及完整文档恢复。 [现行规格](../../../specs/scene-document-persistence/spec.md)

## Impact

涉及 Renderer/PostProcess、三路径共享的 HDR 尾段、Shader 接口和产品包、View 与 Runtime 的接受记录，以及 Editor 面板、请求事务和场景读写。按本工作包交付基础 Bloom。ColorGrading 扩展和最终 AA 兼容矩阵由 D15-T06 负责，镜头与时域的阶段验收由 D15-T07 负责，flare 归 D18-T05。 [显示链工作包](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d15-t06) · [阶段验收](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d15-t07) · [Flare 工作包](../../../../Docs/Developments/D18-D19-Extensions.md#d18-t05)
