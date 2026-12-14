# Physara · 持续迭代

[协作流程](Iteration/Workflow.md) · [调度表](Iteration/AgentModels.md) · [问题单](CodeReview.md) · [架构目录](Architecture.md) · [行为规格](../openspec/specs/) · [构建与运行](Build.md)

<a id="current-stage"></a>
## 当前工作

[初始开发](History/Initial.md#current-stage)已封存，OpenGL 与 Vulkan 均已完成[交付验收](Build.md#backend-support)。

| 执行中的任务 | 已指定的下一项 | 活动 change | 下一步 |
|---|---|---|---|
| 无 | 无 | 无 | 维护者与 C 在新会话讨论[两项优先优化](#optimization) |

已确认的计划见[迭代索引](#index)。维护者指定完整的 `Ixx-Dxx-Txx` 后才启动 A。审查期间从[本轮交接](CodeReview.md#handoff)查候选版本、轮次与责任人。

<a id="candidates"></a>
## 候选方向

[Optimization · 优化](#optimization) · [Features · 功能](#features) · [分类与立项](Iteration/Workflow.md#planning)

以下方向均未立项。维护者与 C 逐项讨论，确认方案和范围后登记计划。<a id="legacy-candidates"></a>早期条目的来源见[旧 D18 编号对照](History/Initial.md#legacy)。

<a id="optimization"></a>
### 优化候选

**渲染器与编辑器两项优化并列最高优先级，均先于功能开发。**

| 优先级 | 方向 | 使用场景与改善目标 |
|---|---|---|
| 最高 | <a id="candidate-renderer-optimization"></a>[渲染器性能深度优化与工程精简](Architecture/Lifetime.md#benchmark) | 面向个人使用，后续功能与优化聚焦 NVIDIA 高性能显卡，非 NVIDIA 显卡不纳入支持规划。用[固定负载](Build.md#runtime-benchmark)在同等画质下定位 CPU、GPU 和显存瓶颈，梳理可精简的抽象与兼容分支。讨论硬件范围调整对[现有选卡规则](Build.md#gpu-selection)和双后端的影响。 |
| 最高 | <a id="candidate-editor-ux"></a>[编辑器界面美化与功能优化](Architecture/Scene.md#editor-input) | 参考 Unity 与 Unreal Engine（UE）的工作区布局和交互习惯，统一视觉层级、配色与间距。沿导入、选择、属性编辑和视口预览流程，简化重复操作，改善功能入口与操作反馈。 |
| 待定 | <a id="candidate-ssr-hi-z"></a>[SSR 追踪性能优化（Hi-Z 遍历）](Architecture/Shading.md#surface-effects) | 在同等画质和分辨率下减少反射追踪耗时。现有层级只保存代表深度，需评估如何安全跳过空区间。与当前投影步进对比时计入建层成本，检查薄几何、粗糙表面、屏幕边缘的漏交与误交，以及历史失效后的回退。 |

<a id="features"></a>
### 功能候选

建议先做[性能日志](#candidate-performance-log)与 [RenderDoc 分析](#candidate-renderdoc-ai)，再推进 [Shadertoy](#candidate-shadertoy)、[全局光照](#candidate-gi)和[虚拟几何与纹理](#candidate-virtual-geometry-texture)。其余增强项按使用需求安排。

<a id="feature-modules"></a>
#### 新增模块

| 方向 | 目标与讨论重点 |
|---|---|
| <a id="candidate-renderdoc-ai"></a>[RenderDoc 抓帧与 AI 分析](Architecture/Frame.md#graph) | 接入 RenderDoc，提供 AI 可调用的项目内抓帧与分析脚本。从捕获到最终输出，沿 Pass、绘制事件和中间资源核对整帧正确性，定位首个偏差并给出可复查的证据。 |
| <a id="candidate-shadertoy"></a>[Shadertoy 兼容模式](Architecture/Frame.md#plan-readiness) | 在编辑器中运行、修改和预览 Shadertoy 风格的片元着色器。讨论 `mainImage` 入口、时间与鼠标输入、纹理通道及多缓冲反馈的兼容范围。 |
| <a id="candidate-gi"></a>[全局光照系统（GI）](Architecture/Shading.md#lighting) | 对比 NVIDIA GI 管线与常用 GI 方法，评估静态场景的间接光质量、编辑后更新成本和显存需求，明确与现有环境光照及屏幕空间反射的分工。 |
| <a id="candidate-virtual-geometry-texture"></a>[虚拟几何与虚拟纹理](Architecture/Frame.md#gpu-residency) | 探索接入 Nanite 式虚拟几何与虚拟纹理（Virtual Texture），让高精度静态场景按需加载几何和纹理。讨论细节选择、纹理分页、显存预算与缺页时的显示效果。 |

<a id="feature-enhancements"></a>
#### 功能增强

| 方向 | 目标与讨论重点 |
|---|---|
| <a id="candidate-performance-log"></a>[基于 spdlog 的 CPU/GPU 性能日志](Architecture/Lifetime.md#diagnostics) | 给现有帧统计增加日志输出，按提交票据与视图关联 CPU 分项、异步 GPU 计时和等待时间。讨论日志粒度、缺失样本的表示及记录开销。 |
| <a id="candidate-msaa"></a>[Forward / Forward+ MSAA](Architecture/Shading.md#geometry) | 为两条前向路径增加多样本抗锯齿。明确样本数、深度和法线解析、透明与后处理兼容性，以及切入[不支持 MSAA 的 Deferred](Architecture/RHI.md#capabilities) 时的行为。 |
| <a id="candidate-pcss"></a>[PCSS 软阴影](Architecture/Shading.md#shadows) | 复用现有阴影深度，让阴影在接触处清晰、远离遮挡物时逐渐变软。确定适用光源、光源尺寸和采样预算，对照 PCF 检查级联边界、画质与成本。 |
| <a id="candidate-moments"></a>[Moments 阴影存储与过滤](Architecture/Shading.md#shadows) | 为现有阴影系统增加可过滤的深度矩表示。评估从生成、存储到可见性查询的完整路径，权衡精度、漏光、带宽、显存与切换时的缓存失效。 |
| <a id="candidate-flare"></a>[镜头光斑（Flare）](Architecture/Output.md#lens-effects) | 为镜头后处理增加可选光斑效果。明确高亮来源、遮挡近似、曝光域以及与景深、Bloom 的合成顺序。光斑不影响 UI，关闭时跳过专用处理。 |

<a id="index"></a>
## 迭代索引

尚无已确认的迭代计划。立项与归档沿用[同一索引](Iteration/Workflow.md#iteration-close)，每份计划只登记一次。
