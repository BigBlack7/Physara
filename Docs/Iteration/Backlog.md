# 迭代候选池

[迭代封面](../Iteration.md) · [规划规则](Workflow.md#planning) · [旧编号对照](../Developments/D18-D19-Extensions.md#dev-d18)

这里保存值得继续讨论的方向。以下五项均未立项，不计入初始开发或迭代进度。排列顺序不代表优先级。候选保留原规划中的限制和验收思路，实际范围由维护者与 C 确认。

| 方向 | 候选 |
|---|---|
| 抗锯齿与采样 | [MSAA](#candidate-msaa) |
| 阴影质量 | [PCSS](#candidate-pcss)、[Moments](#candidate-moments) |
| 屏幕空间反射 | [Hi-Z 遍历](#candidate-ssr-hi-z) |
| 镜头与显示 | [Flare](#candidate-flare) |

新想法可以来自使用反馈、性能测量或技术研究。简记问题、受影响的使用者、已有线索和待定选择即可。已确认的工作可直接进入计划。候选转入计划后保留主题锚点、原意和完整任务编号，指向[迭代索引](Index.md)，不在此维护第二份进度。

<a id="candidate-msaa"></a>
## Forward / Forward+ MSAA

**讨论起点**　哪些样本数和 AA 组合有实际需求？切到不兼容路径时如何让用户选择？

**涉及模块**　Renderer/Paths、RenderGraph、RHI、PostProcess。**架构依据**　[5.7](../Architecture.md#plan-readiness)、[8.2](../Architecture.md#geometry)、[7.7](../Architecture.md#capabilities)。

- 定义 Forward/Forward+ 多样本附件、边缘/深度/normal resolve 和透明/后处理兼容矩阵。
- 实现所选样本与格式、资源代/切换、结果 resolve 和有效配置显示；Deferred MSAA 继续保持不支持。
- 对 alphaMask、几何边缘、静态实例、透明、TAA/SSR 等兼容组合做 native conformance，并比较画质/带宽/显存。

**验收方向**　只有明确验证的组合启用；切入 Deferred 时拒绝或按用户选择的可见 policy 解析配置。

<a id="candidate-pcss"></a>
## PCSS 软阴影

**讨论起点**　优先解决哪类光源的软硬过渡？可接受的采样成本是多少？

**涉及模块**　Renderer/Lighting、Shaders/Shadow、Editor/Panels。**架构依据**　[8.3](../Architecture.md#shadows)、[7.7](../Architecture.md#capabilities)。

- 定义 blocker search、半影估计、光源尺寸和 filter 质量，复用已有 shadow-depth 语义。
- 实现级联/spot/point 计划支持范围与参数，控制采样预算及失败/不支持显示。
- 验证接触硬远处软、bias/边界、不同光源与三路径，和 PCF 比较质量及成本。

**验收方向**　PCSS 独立于基础 PCF 验收，不能把采样图案菜单当作算法完成。

<a id="candidate-moments"></a>
## Moments 阴影存储

**讨论起点**　当前深度比较方案在哪些场景不足？能接受多少漏光、带宽和显存开销？

**涉及模块**　Renderer/Lighting/Passes、Shaders/Shadow、RenderGraph。**架构依据**　[8.3](../Architecture.md#shadows)、[6.4](../Architecture.md#graph-resources)。

- 在独立 spec 中选择并解释 EVSM/EVSSM 路线、精度、指数/可见性近似与适用灯类型。
- 同时实现 moments 生成、资源格式、过滤、mip/blur 与采样，切换时使不兼容缓存和资源失效。
- 验证 light bleeding、数值溢出、边界、质量与资源/带宽成本，保留基础 shadow-depth profile。

**验收方向**　新存储和查询链一起完成，有数值和原生证据，名称与实际算法一致。

<a id="candidate-ssr-hi-z"></a>
## SSR Hi-Z 遍历

**讨论起点**　哪些薄几何和粗糙度区间最容易漏交？希望降低哪段成本？

**涉及模块**　Shaders/ScreenSpace、Renderer/Passes。**架构依据**　[8.4](../Architecture.md#surface-effects)、[12.2](../Architecture.md#benchmark)。

- 在基线 ray march 已有画质参考上定义层级步进、交点精化和厚度规则。
- 复用深度层级/ReflectionHdr/曝光与置信度合同，保持屏幕外和无效历史退路。
- 比较高/低 roughness、薄几何、反向深度和分辨率下的错误/漏交及 GPU 成本。

**验收方向**　优化用同质量证据证明收益，不改变历史来源或丢弃困难像素。

<a id="candidate-flare"></a>
## 镜头 flare

**讨论起点**　哪些高亮应该产生光斑？希望提供哪些可控参数？

**涉及模块**　Renderer/PostProcess、Shaders/PostProcess、Editor/Panels。**架构依据**　[9.3](../Architecture.md#lens-effects)、[9.4](../Architecture.md#display-output)。

- 定义作为图像效果的输入域、亮度/质量参数、遮挡近似和与 Bloom/DoF 的固定组合顺序。
- 实现图内 Pass、资源预算、开关裁剪与显示设置，不把 flare 纳入表面能量积分。
- 验证曝光变化、高亮、镜头边缘和 UI 不受污染，测量各质量成本。

**验收方向**　可选图像效果拥有完整 profile，关闭时无不必要资源与执行成本。
