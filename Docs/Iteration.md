# Physara · 持续迭代

[协作流程](Iteration/Workflow.md) · [调度表](Iteration/AgentModels.md) · [问题单](CodeReview.md) · [架构目录](Architecture.md) · [行为规格](../openspec/specs/) · [构建与运行](Build.md)

<a id="current-stage"></a>
## 当前工作

[初始开发](History/Initial.md#current-stage)已封存，OpenGL 与 Vulkan 均已完成[交付验收](Build.md#backend-support)。

| 执行中的任务 | 已指定的下一项 | 活动 change | 下一步 |
|---|---|---|---|
| 无 | 无 | 无 | 维护者与 C 讨论需求 |

确认后的范围见下方计划。维护者指定完整的 `Ixx-Dxx-Txx` 后才启动 A。审查期间从[本轮交接](CodeReview.md#handoff)查候选、轮次与责任人。

<a id="features"></a>
## 新功能候选

以下方向来自[早期计划](History/Initial.md#legacy)，均未立项，排列顺序不代表优先级。

| 方向 | 讨论时先解决的问题 |
|---|---|
| <a id="candidate-msaa"></a>[Forward / Forward+ MSAA](Architecture/Shading.md#geometry) | 哪些边缘需要多样本？明确样本数、深度和法线解析、透明与后处理兼容性，以及切入不支持 MSAA 的 Deferred 时的行为。 |
| <a id="candidate-pcss"></a>[PCSS 软阴影](Architecture/Shading.md#shadows) | 哪些光源需要接触硬化？比较近接触、远离遮挡物和级联边界的效果与 PCF 的成本。 |
| <a id="candidate-moments"></a>[Moments 阴影](Architecture/Shading.md#shadows) | 先确认深度比较的局限，再权衡存储精度、过滤、漏光、带宽和缓存失效。 |
| <a id="candidate-flare"></a>[镜头光斑](Architecture/Output.md#lens-effects) | 定义高亮来源、遮挡近似和曝光域，确认与景深、Bloom 及 UI 的合成顺序。 |

<a id="optimization"></a>
## 优化候选

从[测量入口](Build.md#runtime-benchmark)确定负载和瓶颈。记录现象、证据与待验证的判断，优先级由维护者决定。

| 方向 | 讨论时先解决的问题 |
|---|---|
| <a id="candidate-ssr-hi-z"></a>[SSR Hi-Z 遍历](Architecture/Shading.md#surface-effects) | 现有层级只取代表深度，如何保守地跳过空区间？对照投影步进，核对薄几何、粗糙表面、屏幕边缘与历史失效，在同一画质和栅格下计入建层与追踪成本。 |

<a id="index"></a>
## 迭代索引

尚无已确认的迭代计划。立项与归档沿用[同一索引](Iteration/Workflow.md#iteration-close)，每份计划只登记一次。
