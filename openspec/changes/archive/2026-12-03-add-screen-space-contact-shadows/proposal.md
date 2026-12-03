# Proposal

## Why

[D14-T03](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d14-t03) 要让主方向光的阴影图在薄片、脚边等近距离接触处获得屏幕内遮挡补充。D14-T01 已交付三条路径共用的完整不透明表面和主深度，现有直接光可以基于这份表面加入短程可见性。 [前置验收](../2026-12-02-prepare-screen-space-inputs/tasks.md#final-verification) · [屏幕效果合同](../../../../Docs/Architecture.md#surface-effects)

## What Changes

- 在当前 View 的有效渲染矩形内，朝向获准的主方向光使用基础深度追踪短射线。透视和正交使用各自实际采样投影，命中采用明确的米制距离、偏移及厚度，缺少可证实的命中时交付单位可见性。
- 在 Forward、Forward+ 和 Deferred 的正常单样本 Direct Lighting 与 Physical Lighting 中，只将接触可见性合入该灯的受光不透明反射。Hard/PCF 继续提供方向光、局部灯和画外 caster 的阴影图可见性，现有阴影诊断继续显示阴影图查询。 [阴影合同](../../../../Docs/Architecture.md#shadows) · [光照合同](../../../../Docs/Architecture.md#lighting)
- 每个 View 独立请求关闭、Low 或 High，对应 0、8 或 16 步上限。主 View 在 Renderer 的阴影设置中编辑，并从匹配的正常接收回执观察有效档位、灯、步数、逻辑图工作量及退路原因。主 View 的请求沿用 v1 场景事务，既有文档缺省为关闭。
- 按实际受光消费者准入追踪和附件，复用同图内 AO、深度预览等读者共用的基础深度。可选工作受限时，接受匹配的原阴影图颜色并报告原因，各 View 及其实际颜色生产身份独立结算。

## Capabilities

### New Capabilities

- `screen-space-contact-shadows` 定义当前完整表面的米制短射线、质量上限、有效命中与单位可见性退路。

### Modified Capabilities

- `shadow-rendering` 定义主方向光的 Hard/PCF 可见性与屏幕命中的合并边界。 [现有规格](../../../specs/shadow-rendering/spec.md)
- `static-forward-rendering` 明确前向普通颜色与既有阴影图诊断的可见性来源。 [现有规格](../../../specs/static-forward-rendering/spec.md)
- `view-preparation` 定义按 View 请求、存活需求、容量退路及正常颜色接受。 [现有规格](../../../specs/view-preparation/spec.md)
- `editor-viewport-output` 增加主 View 的接触阴影控制和匹配接收状态。 [现有规格](../../../specs/editor-viewport-output/spec.md)
- `render-frame-statistics` 记录实际接受的追踪 Pass、步数上限及逻辑附件成本。 [现有规格](../../../specs/render-frame-statistics/spec.md)
- `scene-document-persistence` 定义 v1 主 View 的可省略档位及恢复合同。 [现有规格](../../../specs/scene-document-persistence/spec.md)

## Impact

- 涉及 Renderer 共同表面和图准入、Shader 包与共享逐灯求值、View 正常颜色接受、Editor 阴影面板及 v1 场景编解码。验收使用现有 Windows x64/MSVC 和 OpenGL 4.6 单样本入口。 [构建入口](../../../../Docs/Build.md)
- 本 Change 对应 D14-T03 的短程直接可见性。前帧反射与组合效果压力验收分别由 D14-T04 和 D14-T05 承接。 [D14 工作包](../../../../Docs/Developments/D14-D15-ImagePipeline.md#dev-d14)
