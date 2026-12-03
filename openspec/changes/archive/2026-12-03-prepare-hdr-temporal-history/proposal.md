# Proposal

## Why

D14 已让 SSR 读取 `ReflectionHdr` 的颜色和深度对。相机兼容性、实际生产配置和提交身份目前分别在普通合成、反射准备和发布时判断。D15-T01 将明确其中共用的时域合同，使后续高度雾和 TAA 能从指定 View 的实际生产结果取得深度、覆盖、曝光与相机数据。 [D15-T01](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d15-t01) · [时域合同](../../../../Docs/Architecture.md#temporal-contract)

## What Changes

- 由 View 区分最近一次成功历史与本次候选的取样资格。按历史角色使用本轮实际选中的路径、投影、栅格、静态内容、质量及相关着色器输入。连续相机位姿和曝光变化可接续兼容的历史。
- 将颜色、配对 raw Reverse-Z 深度、实际生产相机、有效矩形、预曝光及非零提交票据随相同正常 View 结果确认。以现有 `ReflectionHdr` 为运行入口，覆盖两路共享票据、各自暂停复用、失败前缀及恢复。
- 明确合成色的代表性深度、几何覆盖和透明引起的重投影不确定性，交付与实际 raw depth 编码一致的无抖动投影。SSR 继续使用其透明前颜色的实际采样栅格，并用当前与前次预曝光之比换算历史辐亮度。

## Capabilities

### New Capabilities

本次扩展现有能力。

### Modified Capabilities

- `view-preparation` 明确深度编码配对的投影、按实际生产角色的历史准入和逐 View 提交确认。 [现行规格](../../../specs/view-preparation/spec.md)
- `static-forward-rendering` 明确合成输出可供时域消费者检验的深度来源、覆盖与透明不确定性，以及按需读取合同。 [现行规格](../../../specs/static-forward-rendering/spec.md)

## Impact

涉及相机快照、View 接受记录、共享合成与 SSR 准备以及 Runtime 导出确认。SSR 和图池继续沿现有规格交付真实反射、只读导入和在途保护。D15-T02 负责高度雾，D15-T03 负责 `TaaHdr` 生产、逐像素 reactive 消费和 TAA 重建。现行单样本 None／FXAA 配置仍可独立运行。 [反射规格](../../../specs/screen-space-reflections/spec.md) · [图池规格](../../../specs/render-graph-resource-pool/spec.md) · [后续工作包](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d15-t02)
