# Proposal

## Why

D15-T01 已为三条静态渲染路径交付成对的合成 HDR、代表性深度和生产相机。D15-T02 在这组输入上接入基础高度雾，先确定场景颜色进入时域阶段前的散射结果，再由 D15-T03 接入 TAA。 [开发计划](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d15-t02) · [时域合同](../../../../Docs/Architecture.md#temporal-contract)

## What Changes

- 在正常单样本 Physical Lighting 的天空、折射和排序 BLEND 之后，用同 View 的 HDR、代表性 D32 和覆盖求世界高度雾。Forward、Forward+ 和 Deferred 共用该阶段，当前显示变换及 HDR 比较消费其实际输出，TAA 将在后续工作包消费该阶段的 HDR。
- 明确指数密度的单位、一次预曝光、有限背景雾程及透明单层近似。沿合成输入交付几何覆盖、代表性深度和透明重投影不确定性。关闭或零密度时直接传递合成色。
- 场景拥有雾介质，View 独立请求 Off 或 Analytic。通过已有编辑事务创作、撤销与保存。面板显示请求、已接受档位及未生效原因，普通帧按实际生产身份确认结果。 [场景与单位](../../../../Docs/Architecture.md#physical-inputs) · [显示边界](../../../../Docs/Architecture.md#display-output)

## Capabilities

### New Capabilities

本次扩展现有能力。

### Modified Capabilities

- `display-post-processing` 定义高度雾积分和取样规则，以及显示与 HDR 比较共用的后处理输入。 [现行规格](../../../specs/display-post-processing/spec.md)
- `static-forward-rendering` 明确透明前背景、透明后合成色与雾后 HDR 的生产和读取边界。 [现行规格](../../../specs/static-forward-rendering/spec.md)
- `view-preparation` 规定雾档位的准入、提交确认和按角色判断的时域资格。 [现行规格](../../../specs/view-preparation/spec.md)
- `static-scene` 增加可独立于环境贴图的 Scene 雾介质及领域编辑。 [现行规格](../../../specs/static-scene/spec.md)
- `scene-document-persistence` 扩展 v1 的场景环境和主 View 请求，允许独立恢复雾介质与档位。 [现行规格](../../../specs/scene-document-persistence/spec.md)
- `editor-domain-edits` 增加介质编辑、View 档位和实际状态的可见入口。 [现行规格](../../../specs/editor-domain-edits/spec.md)

## Impact

涉及 Scene 与 View 的类型化状态、Editor 命令与场景文件、共享场景合成出口、Renderer/PostProcess、Shader 包及 Runtime 接受记录。已有 v1 文件省略雾字段时仍为关闭。仅含雾的环境对象需要本次扩展后的读取器。D15-T03 负责 `TaaHdr`、jitter、逐像素 reactive 与积累，镜头和显示 profile 由 D15-T04 至 T06 推进。 [后续工作包](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d15-t03)
