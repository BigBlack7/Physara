# Proposal

## Why

D15-T06 完成固定 SDR 显示 profile 下的每 View 调色，并正式验收三路径的单样本 AA 兼容矩阵。D07-T05 已交付中性 ACES 映射、FXAA 和空间缩放，D15-T03 至 T05 已接通 HDR TAA、DoF 和 Bloom，因此可以从三路径的实际 HDR 出口落实同一显示合同。 [工作包](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d15-t06) · [显示合同](../../../../Docs/Architecture.md#display-output)

## What Changes

- 主 View 提供色温、色偏、对比度和饱和度，离屏 View 使用各自的类型化请求。按实际设置生成或复用 LUT，缺省使用 D07 的中性结果。固定 Filament ACESToneMapper、Rec.709/D65 工作色和 SDR 色域映射贯穿同一 profile。场景 v1 可保存主 View 的完整请求。
- 由同一图尾段交付时域、镜头及预显示 HDR、调色、可选 FXAA、可选空间缩放和 ViewOutput 的对应颜色版本。显示采样保持 display-linear，编辑叠加和窗口 sRGB 编码遵循各自的边界。 [颜色约定](../../../../Docs/Architecture.md#conventions)
- 验收 Forward、Forward+、Deferred 各自的 None、FXAA、1:1 HDR TAA。主视口和离屏输出按实际接受的图报告路径、AA、调色设置、显示 profile 和两套像素布局。等待、拒绝及旧图回退保留其真实来源。 [路径与管线事务](../../../../Docs/Architecture.md#plan-readiness)
- 输出承诺为 SDR sRGB。验证同一固定场景的九种组合及渲染与显示栅格独立映射，使用独立颜色参考和原生读回覆盖设置变化、LUT 写后采样、历史隔离及线性 UI 合成。

## Capabilities

### New Capabilities

本次扩展下列现行能力。

### Modified Capabilities

- `display-post-processing` 定义调色顺序和 LUT 精度、正式显示链以及各阶段可比较的颜色角色。 [现行规格](../../../specs/display-post-processing/spec.md)
- `view-preparation` 定义单样本兼容矩阵、每 View LUT 准备与接受、共享条件及上游历史资格。 [现行规格](../../../specs/view-preparation/spec.md)
- `editor-viewport-output` 定义请求编辑及与真实画面配对的调色、路径、AA 和输出状态。 [现行规格](../../../specs/editor-viewport-output/spec.md)
- `scene-document-persistence` 定义可省略的 v1 主 View 调色请求和完整文档恢复。 [现行规格](../../../specs/scene-document-persistence/spec.md)

## Impact

涉及 Renderer/PostProcess 的 CPU LUT 与显示图、Renderer 的 View 计划和三路径公共后段、Runtime 的正常提交回执，以及 Editor 的请求和场景 v1 读写。沿用显示 Shader 包和查表资源，`DisplayPost` 常量补充标记色样直接求值时所需的 LUT 请求参数。 [实现入口](../../../../Engine/Renderer/PostProcess/Display.cpp) · [Shader 接口](../../../../Engine/Shader/Interface/DisplayPost.json)

时域和镜头序列、颜色与在途压力的阶段出口由 D15-T07 验收，截图产品入口和编码作业归 D16-T05，flare 归 D18-T05。 [阶段出口](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d15-t07) · [截图工作包](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t05) · [Flare 工作包](../../../../Docs/Developments/D18-D19-Extensions.md#d18-t05)
