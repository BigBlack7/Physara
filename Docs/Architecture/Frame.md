# 第三篇 · 工作集与帧图

[全书目录](../Architecture.md) · 上篇 [编辑与场景](Scene.md) · 下篇 [设备与命令](RHI.md)

**同一场景如何为多个视图准备数据，并得到可执行的图？**

[帧槽](#frame-state) · [快照](#prepare) · [灯与阴影](#light-preparation) · [驻留](#gpu-residency) · [合批](#draws) · [切换](#plan-readiness) · [三路径](#paths) · [图编译](#graph-compile) · [复用](#graph-resources)

<a id="stage-5"></a>
## 5. 把一次编辑变成可绘制的工作

方向光的数值已经改变。场景里其它实体的网格和材质完全没动。理想情况下，渲染器只需更新依赖这盏灯的数据，并让不再兼容的历史失效。难点在于不同帧槽可能仍保留着不同版本。

<a id="frame-state"></a>
### 5.1 三种寿命

| 范围 | 实际对象 | 跨越的边界 |
|---|---|---|
| 设备 | [ForwardRenderer](../../Engine/Renderer/Paths/Forward.hpp)、图资源池 | 程序、几何、材质与图存储可供多个视图及多次提交使用 |
| 视图 | [View](../../Engine/Renderer/View.hpp) | 请求、相机、接受的颜色与各类历史按视图独立演进 |
| 本次取得 | [FrameSlot](../../Runtime/Frame.hpp) | 可重用的场景存储、本次各路工作集、图尝试、UI 绑定与真实提交引用 |

主视口和按需离屏视图共享场景数据。两者有各自的尺寸、相机、灯表和交付结果。相同的提交票据不足以把一幅颜色认作另一视图的输出。

槽内的场景存储、普通帧临时空间和图临时空间彼此分离。丢弃一次图尝试时，重试仍可借用本轮已冻结的记录和上传数据。下一次取回同一槽，要先由宿主核实[复用条件](Lifetime.md#retirement)。

<a id="prepare"></a>
### 5.2 SceneFrame 如何追上场景

[CollectSceneChanges](../../Runtime/Frame.cpp) 在编辑事务完成后将变更分发到所有槽。每个槽记住自己尚未吸收的修改。下次安全取得时，[SceneFrameStorage](../../Engine/Renderer/Prepare/SceneFrame.hpp) 才更新该槽的连续记录。

- **首次提取或结构失配**　按当前实体和固定模型布局重建对象、Primitive、材质引用与灯的索引。
- **结构相容**　依照合并的变更更新受影响记录。一个实体的多个 Primitive 共享对象变换，材质覆盖保留源槽的含义。
- **同一次取得中的多个 View**　借用同一份只读快照。各自的可见集只保存属于该快照的索引。

如果只更新当前槽并立即清除场景的变化记录，其它槽轮转回来时就可能重新显示 96 lux 的灯。这是分发先于确认消费的原因。

[提取实现](../../Engine/Renderer/Prepare/SceneFrame.cpp) · [场景快照规格](../../openspec/specs/scene-frame-preparation/spec.md)

<a id="view-preparation"></a>
### 5.3 每个视图的空间

[ViewPreparation](../../Engine/Renderer/Prepare/ViewPreparation.cpp) 从视图请求和冻结场景解析有效相机，计算显示画布、渲染画布及两者的有效矩形。缩放改变渲染栅格，固定宽高比可能留下边带。重建三维位置时，像素中心和矩形偏移必须来自产生深度的栅格。

稳定投影为裁剪提供有限视锥。无限远透视的稳定远面根据场景范围确定，实际采样投影仍可以没有有限远面。[视锥判定](../../Engine/Renderer/Prepare/ViewFrustum.hpp)保留与边界相交的对象，并为抖动与滤波留出余量。这样采样序列不会让屏幕边缘的候选集逐帧跳动。

一条 View 可能只请求表面预览，也可能需要受光、历史和显示输出。准备阶段先弄清消费者，再决定深度层级、完整表面或后处理是否值得分配。[视图准备规格](../../openspec/specs/view-preparation/spec.md)

<a id="light-preparation"></a>
### 5.4 灯表、阴影与环境

[灯表](../../Engine/Renderer/Lighting/PunctualLights.cpp)先保留方向灯，将无距离截断的局部灯与有有限范围的灯区别处理。有限灯按影响体保守筛选。体积透射可能在另一个位置出射，需要把出射点可能接收的灯也纳入准备。行号在本次 View 的灯表中解释。

[CPU Froxel](../../Engine/Renderer/Lighting/Froxel.cpp) 把视锥分成网格。XY 对应有效矩形上的稳定投影，透视 Z 按正向视深对数分层，正交 Z 线性分层。每个格只保存有限灯候选的索引范围。无范围的局部灯另存全局行号，方向灯独立查询。

正常查询按灯表的相对顺序合并候选。溢出、位置不确定或没有有效格时，逐行遍历完整局部灯表。溢出会增加工作量，不能用截断灯表来获得更短的时间。[分箱规格](../../openspec/specs/froxel-light-preparation/spec.md)

[阴影计划](../../Engine/Renderer/Lighting/ShadowPlan.cpp)使用稳定相机确定接收范围，另行寻找能投影到该范围的遮挡物。画面外的物体仍可能投影到画面内。分配区域时保留光源身份、投影、边缘余量和内容版本。可复用的计划与已经写入的有效影图需要分别确认。[规划规格](../../openspec/specs/shadow-planning/spec.md)

[环境缓存](../../Engine/Renderer/Lighting/EnvironmentCache.cpp)合并两路视图的实际需求。仅绘制天空与准备间接照明所需的产物不同。需要的源、预计算结果和上传版本就绪后，受光部分才能采用该环境。

<a id="gpu-residency"></a>
### 5.5 从 CPU 版本到 GPU 驻留

[几何与材质存储](../../Engine/Renderer/Materials/StaticGpu.cpp)按实际使用的固定版本复用物理页和区间。[纹理准备](../../Engine/Renderer/Materials/StaticTextures.cpp)还要考虑用途、格式、采样器和可访问的 mip。相同路径的文件内容可能已经换代，同一图片的颜色和数据用途也可能需要不同的解释。

一次新上传经历四步。

1. 准备阶段保留目标区间和稳定的 CPU 载荷。新旧版本共存时一并计入预算。
2. [FrameGraph](../../Engine/Renderer/FrameGraph.hpp) 把写入登记为图中的 Pass，记录目标版本、字节区间或图像子资源。消费者引用上传后的版本。
3. 图编译后按仍会执行的上传核算容量，区分单次需求太大和旧提交仍占用空间。后者可以等待容量归还。
4. 依据实际执行、出口与提交回执确认哪些版本可供后继帧复用。被裁掉的上传不会改变驻留状态，已发出的工作要保活至完成。

模型刷新时，候选准备与正常绘制可以共同引用旧页。只有整组依赖满足后，编辑器才可接受新固定版本。[驻留规格](../../openspec/specs/static-gpu-residency/spec.md)

<a id="draws"></a>
### 5.6 从 Primitive 到绘制批次

[StaticDraw](../../Engine/Renderer/Draw/StaticDraw.cpp) 合并源材质与实例覆盖，确定表面路由、几何流、对象行、材质行和纹理绑定。镜像、双面和 MASK 的判断贯穿颜色、深度与需要相同覆盖的其它绘制。

不透明项按实际管线、完整绑定、几何页、深度和稳定来源组织。排序键加速比较，合批时仍须检查真实对象、范围、布局与状态。相邻项共用同一索引序列和基顶点时可以实例化，兼容的不同命令可组成间接批次。容量不足时保持顺序分段。

每个实例仍能定位自己的对象与材质行。透明混合需要[独立的先后顺序](Shading.md#transparency)，不能沿用不透明排序。阴影视图也有自己的候选和投影。

<a id="plan-readiness"></a>
### 5.7 路径切换与 Shader 换代

以 Forward 切换 Deferred 为例。用户修改的是请求，当前可绘制的路径可能仍为 Forward。新路径需要准备核心 GBuffer、辅助表面、Froxel、照明角色和相容的附件布局。已有图像只说明上一次输出有效。

[ForwardRenderer](../../Engine/Renderer/Paths/Forward.cpp) 在帧前汇总实际需求。[程序准备](../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp)按预算建立绑定与原生管线。具备条件时，`SelectOpaquePath` 把路径和工作集一起选定。局部失败可保留有效策略和原因。没有可用策略时保留上次可读颜色或显示占位。

开发热重载由 [SourceReload](../../Engine/Shader/Reload.cpp) 观察输入、合并变化并构造候选。源修订、ABI、角色和实际绑定都要符合本轮需求。完整候选在冻结前发布，仍被录制或提交持有的旧代继续有效。拒绝的候选不取代活动代。[换代规格](../../openspec/specs/shader-generation-reload/spec.md)

最终有效配置由实际接受的场景结果确认。历史复用还要检查[生产配置和图像身份](Output.md#temporal-contract)。

<a id="stage-6"></a>
## 6. 从视图需求到整帧执行计划

<a id="paths"></a>
### 6.1 三条路径的分歧与汇合

[路径实现](../../Engine/Renderer/Paths/Forward.cpp)把差异集中在表面准备和不透明受光。场景快照、阴影、屏幕效果、透明、后处理和编辑器输出共用同一批模块。

| 路径与片元入口 | 完整表面从何而来 | 不透明受光 | 局部灯 |
|---|---|---|---|
| [Forward](../../Shaders/Passes/Forward/Color.frag) | 屏幕读者需要时准备紧凑表面 | 几何片元直接求值 | 完整可见集 |
| [Forward+](../../Shaders/Passes/Forward/FroxelColor.frag) | 同 Forward | 几何片元直接求值 | [Froxel 候选与完整退路](../../Shaders/Lighting/FroxelLighting.glsl) |
| [Deferred](../../Shaders/Passes/Deferred/Lighting.frag) | [核心 GBuffer 加辅助覆盖](Shading.md#geometry) | 核心按像素求值，扩展与 Unlit 前向补色 | 与 Forward+ 共用的 Froxel |

```mermaid
flowchart TD
    P["视图需求与上传"] --> S["按需准备表面与深度"]
    S --> X["SAO、接触阴影、SSR"]
    P --> H["阴影与灯表"]
    S --> L["不透明核心与适用的前向扩展"]
    H --> L
    X --> L
    L --> K["天空"]
    K --> R["透明前反射历史"]
    K --> A["折射与排序混合"]
    A --> D["雾、时域、景深、Bloom、显示"]
    D --> U["叠加、UI、窗口目标"]
```

这是生产与消费关系。可选节点随需求裁剪，SSR 读取此前接受的反射历史。当前帧在天空之后保留新的反射源，避免形成同帧反馈。

<a id="graph"></a>
### 6.2 资源、版本与权限

[RenderGraph](../../Engine/Renderer/RenderGraph/RenderGraph.hpp) 持有声明和延后执行的数据。`PassBuilder` 在声明期记录用途。执行期的 `PassResources` 只解析本 Pass 已获准的类型、版本、用途与范围，回调所借的数据须活到执行结束。

一个纹理身份包含图代、资源索引和逻辑版本。写入推进版本，底层存储可以仍是同一个对象。纹理按 mip、层和 aspect，缓冲按字节区间判断覆盖。`Load` 需要前一版内容，清除会建立指定范围的初始值。

例如某颜色已导出给 SSR，后续透明还要覆盖这块存储。仅保留版本号无法保存旧像素。实际路径在后段会覆盖时复制透明前颜色，后段无需写入时可直接导出只读结果。[声明规格](../../openspec/specs/render-graph-contract/spec.md)

<a id="graph-compile"></a>
### 6.3 编译如何删掉无用工作

[编译器](../../Engine/Renderer/RenderGraph/GraphCompiler.cpp)接收已封存的图、能力与预算，在 CPU 上完成验证和规划。缺少内容来源、非法反馈或依赖环都会使计划失败。

| 关系 | 含义 | 对裁剪的影响 |
|---|---|---|
| RAW，写后读 | 消费者需要生产者写出的范围 | 从出口向前保留所需生产者 |
| WAR，读后写 | 旧内容要在被覆盖前读完 | 约束存活节点顺序 |
| WAW，写后写 | 重叠写入保持版本顺序 | 约束存活节点顺序 |

图从导出和显式读回等根开始传播活性。无消费者的普通上传可以被裁掉。旧版本仍需在图尾交付时，不能允许后继存活写入破坏该范围。编译器为存活节点确定顺序、首末使用和[物理存储计划](../../Engine/Renderer/RenderGraph/GraphPlanStorage.cpp)。[编译规格](../../openspec/specs/render-graph-compilation/spec.md)

<a id="graph-resources"></a>
### 6.4 图内复用与跨帧复用

同一张图中，寿命不相交且描述相容的瞬态资源可共享物理槽。新逻辑资源仍需自行建立有效内容。外部导入使用原对象，按照入口状态接入并按约定的最终状态交还。

跨图时，[资源池](../../Engine/Renderer/RenderGraph/GraphResourcePool.cpp)核算已承诺、正在录制、在途、被外部持有和空闲的存储。只有实际工作完成、无外部保留且状态可信的对象才可重新分配。上次视口颜色和跨帧历史仍被使用时不能提前覆盖。

[执行器](../../Engine/Renderer/RenderGraph/GraphExecutor.cpp) 在首次使用时取得资源，解析附件与绑定，按[用途与同步协议](RHI.md#barriers)执行。创建或回调仍可能失败。失败时保留首错、停止后续 Pass、保护已发工作，不发布成功出口。

[资源池规格](../../openspec/specs/render-graph-resource-pool/spec.md) · [执行规格](../../openspec/specs/render-graph-execution/spec.md) · [编辑器整帧图](../../openspec/specs/editor-frame-graph/spec.md)

---

[全书目录](../Architecture.md) · 上篇 [编辑与场景](Scene.md) · 下篇 [设备与命令](RHI.md)
