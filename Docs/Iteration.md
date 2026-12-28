# Physara · 持续迭代

[协作流程](Iteration/Workflow.md) · [A/B 提示词](Iteration/Prompts.md) · [调度表](Iteration/AgentModels.md) · [问题单](CodeReview.md) · [架构目录](Architecture.md) · [行为规格](../openspec/specs/) · [构建与运行](Build.md)

<a id="current-stage"></a>
## 当前工作

[初始开发](History/Initial.md#current-stage)已封存，OpenGL 与 Vulkan 均已完成[交付验收](Build.md#backend-support)。

| 执行中的任务 | 已指定的下一项 | 活动 change | 下一步 |
|---|---|---|---|
| 无 | 无 | 无 | [I01-D02-T02 已归档](../openspec/changes/archive/2026-12-28-complete-hierarchy-editing-and-transform-shortcuts/tasks.md#archive-result) · [双项签收](../openspec/changes/archive/2026-12-28-complete-hierarchy-editing-and-transform-shortcuts/review-signed.md#b12-result)。[I01-D02-T03](Iteration/Active/I01-EditorWorkspace.md#i01-d02-t03) 前置已满足，待维护者指定。[D02 建议 M 档](Iteration/Active/I01-EditorWorkspace.md#i01-d02)。C 待同步[拾取等待决定](../openspec/changes/archive/2026-12-26-align-viewport-preview-and-selection/design.md#cold-pick)和[英文验收范围](../openspec/changes/archive/2026-12-21-improve-editor-readability-and-dpi/design.md#scope-decision) |

已确认的计划见[迭代索引](#index)。维护者指定完整的 `Ixx-Dxx-Txx` 后才启动 A。审查期间从[本轮交接](CodeReview.md#handoff)查候选版本、轮次与责任人。

<a id="candidates"></a>
## 方向与优先级

[Optimization · 优化](#optimization) · [Features · 功能](#features) · [分类与立项](Iteration/Workflow.md#planning)

已立项的方向从[迭代索引](#index)进入。其余为候选，确认方案和范围后再登记。<a id="legacy-candidates"></a>早期条目的来源见[旧 D18 编号对照](History/Initial.md#legacy)。

<a id="optimization"></a>
### 优化顺序

<a id="candidate-editor-ux"></a>
**先完成编辑器界面美化与功能优化。** 按 [I01 工作区](#i01) → [I02 项目与资产](#i02) → [I03 默认世界与出图](#i03) 交付。用同一次创作检验布局、导入、打光、取景和保存。完成 I03-D02 整体验收后再讨论渲染器性能深度优化与工程精简。两项均优先于独立 Features。

以下优化尚未立项。

| 优先级 | 方向 | 使用场景与改善目标 |
|---|---|---|
| 最高 | <a id="candidate-renderer-optimization"></a>[渲染器性能深度优化与工程精简](Architecture/Lifetime.md#benchmark) | 面向个人使用，后续功能与优化聚焦 NVIDIA 高性能显卡，非 NVIDIA 显卡不纳入支持规划。用[固定负载](Build.md#runtime-benchmark)在同等画质下定位 CPU、GPU 和显存瓶颈，梳理可精简的抽象与兼容分支。讨论硬件范围调整对[现有选卡规则](Build.md#gpu-selection)和双后端的影响。 |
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

下列三份计划同属[编辑器界面美化与功能优化](#candidate-editor-ux)，于 2026-12-15 由维护者授权 C 统筹登记。状态与 change 记在对应 T。[归档](Iteration/Workflow.md#iteration-close)时保留原编号和锚点。

表中先后是建议的交付顺序。跨 D 的前置指前一工作包已整体验收。A 在指定范围内按[真实消费者与验收边界](Iteration/Workflow.md#change-scope)确定 change，按需调整既有规格。计划描述的是目标行为，现行说明和主规格随实现验收更新。

| 计划 | 整体交付 | 启动前置 |
|---|---|---|
| <a id="i01"></a>[I01 · 编辑器工作区](Iteration/Active/I01-EditorWorkspace.md) | D01 默认布局与视觉识别，D02 场景编辑与可视化检查 | 无 |
| <a id="i02"></a>[I02 · 项目资产与作品管理](Iteration/Active/I02-ProjectAssets.md) | D01 从项目浏览、预览和放置资源，D02 刷新、保存、重开与导出 | I01-D02 整体验收 |
| <a id="i03"></a>[I03 · 默认世界与视口交付](Iteration/Active/I03-EditorRendering.md) | D01 日光、大气天空与环境贴图，D02 画质兑现和编辑器全流程验收 | I02-D02 整体验收 |
