# Design

## Context

[提案](proposal.md) 对应 [D14-T01](../../../../Docs/History/Initial.md#d14-t01)。当前 `PrepareForwardSurface` 只为早期深度需求绘制深度，显式附加 GBuffer 有自己的深度和路由顺序。`PrepareDeferredSurface` 已用 SurfaceAux 更新核心写入后的 D32、G1、G3。Deferred 着色已有基于当前渲染矩形和采样逆投影的重建。普通表面预览从透明前输出读取，Runtime 已具备撤去预览及拆分 View 组合的图重试入口。 [路径代码](../../../../Engine/Renderer/Paths/Forward.cpp) · [Deferred 重建](../../../../Shaders/Passes/Deferred/Lighting.glsl) · [预览消费](../../../../Runtime/Frame.cpp)

## Goals / Non-Goals

**Goals**

各路径把匹配的完整表面交给同一屏幕输入接口，后继可独立判断覆盖、重建能力和 SSR 基底资格。现有采样、图准入、着色代际和 View 接受链能够分别验证这些生产关系。 [屏幕输入规格](specs/screen-space-surface-inputs/spec.md)

**Non-Goals**

SAO、接触阴影、SSR 追踪及历史接线由后续工作包交付。当前层级采用依赖代表性输入的 SAO 基线语义，保守 Hi-Z traversal 为可选后续工作。 [阶段范围](../../../../Docs/History/Initial.md#dev-d14)

## Decisions

### 1. 在各路径的表面入口封存同一份可见事实

在现有 `ViewResourceNeeds` 的真实消费者入口表达基础深度、共同表面、基底资格和最高所需 mip。层级依赖共同表面的覆盖，资格依赖同一片元的表面；纯 D32 消费保留原深度路径。由两阶段不透明入口交付类型化 `SurfaceOutput`，借用本图的最终 D32、法线/粗糙度/覆盖读取视图及生产阶段。类型记录紧凑附件与 GBuffer 的来源差别。View、相机、矩形和路径从同一 `ForwardWorkingSource` 取得。层级输出额外携带源矩形与实际范围。按已有图命名空间使用这些句柄。 [组图合同](../../../../Docs/Architecture/Frame.md#paths) · [现有输出](../../../../Engine/Renderer/Paths/Forward.hpp)

| 实际生产者 | D32 及基底字段 | 栅格和覆盖 |
|---|---|---|
| Forward、Forward+ | 共同表面开启时由同一紧凑 prepass 写主 D32 和一张 RGBA16F。XY 为有符号八面体法线，Z 为过滤后感知粗糙度，A 包含可在 half 中精确表示的覆盖和资格位 | 全尺寸附件配当前有效矩形。清除 D32 与 A 为 0。有覆盖时 A 的覆盖位置位；按需写资格位 |
| Deferred | 读取 SurfaceAux 完成后的 D32、G1 和 G3。无辅助绘制时取最终核心写入 | 使用现有四个 GBuffer 附件。覆盖来自 G3 路由，透射及混合使用后段合成接口 |
| Forward 原深度角色 | 单独读取 `opaqueDepth` 的旧消费者继续使用主 D32 | D32 数值独立于有效覆盖；需要覆盖或完整字段的消费者选择共同表面 |

紧凑 prepass 沿用 `RasterInputs` 及实际颜色的有序 OPAQUE/MASK Draw。保留同一几何、实例变换、物理像素矩形、剔除和 `GreaterOrEqual` 胜出规则，颜色沿原顺序只读等深着色。可合并的批次只调整兼容相邻项。专属输入补足共同表面实际需要的 UV、基底切线、法线和金属粗糙度槽，包括普通 Unlit 颜色没读的输入。无法交付配对 prepass 时，按需求所属候选拒绝或降级。既有独立 GBuffer 仍按其显式需求准备；它自己的深度和 core/Aux 等深次序会与某些前向颜色样点不同，作为共同表面的替代品会丢失胜出者身份。 [几何合同](../../../../Docs/Architecture/Shading.md#geometry) · [Draw 选择](../../../../Engine/Renderer/Draw/StaticDraw.cpp)

屏幕读者依赖最后的表面写版本，屏幕效果的后继可在不透明光照前声明。Deferred 核心颜色继续读 DeferredEligible，辅助颜色只读同一个最终 D32。天空消费原工作色覆盖，Refraction 写入独立后段 D32。共同表面和层级均按普通主相机逆向深度处理，阴影仍使用其自身 convention。 [屏幕阶段](../../../../Docs/Architecture/Shading.md#surface-effects) · [透明阶段](../../../../Docs/Architecture/Shading.md#transparency)

### 2. 共享基底求值及旗标解释

紧凑 prepass 和 SurfaceAux 共用已有覆盖前 UV 梯度、基底切线框架、正反面法线、八面体编码及感知粗糙度过滤。共同表面保存过滤后的 `p`，后续波瓣从它派生 `p²`。清漆法线和层粗糙度由本身颜色角色消费。 [核心编码](../../../../Shaders/Passes/GBuffer/Core.frag) · [辅助编码](../../../../Shaders/Passes/GBuffer/SurfaceAux.frag) · [材料定义](../../../../Shaders/Material/CoreSurface.glsl)

资格请求只准备有实际读者的表面配方。核心 G3 的既有路由已能确定其资格。SurfaceAux 交付资格时在扩展路由写位 3，预览通过低三位解码路由。Forward 从 A 的覆盖位和资格位分别解码，来源描述注明资格是否交付。辅助和紧凑写入均随胜出片元替换全部相关字段，不能继承后方的位。

对实际各向异性配方，共用颜色的有效强度取样、方向框架和是否形成各向异性波瓣的判定，包含纹素乘数为零或实际退回等轴的情况。共用纯材料求值步骤可避免把源扩展声明或 CPU 材质家族直接解释成每像素资格。按配方使用活动的 UBO、纹理和顶点流。请求法线或层级预览的普通辅助和紧凑配方不读取各向异性专用输入。角色、生成接口、原生 attachment/binding 配方和包验证需一致，G3 整数解释沿唯一生成定义。 [受光采样](../../../../Shaders/Passes/Forward/Color.glsl) · [当前 G3 预览](../../../../Shaders/Passes/SurfacePreview/GBuffer.frag) · [产品角色](../../../../Engine/Shader/ProductVariants.cpp)

生产回执与绑定复用同一批首角色选择。Deferred 最终表面的各辅助配方及 Forward、Forward+ 普通计划必需的紧凑前置配方各自记录实际参绘角色的内容摘要。兼容前驱比较使用普通计划的这些摘要。UI 专属预览通过独立的图输出随其实际接受票据确认。 [生产回执](../../../../Engine/Renderer/Paths/Forward.cpp) · [View 历史](../../../../Docs/Architecture/Lifetime.md#history-commit)

### 3. 把像素中心到采样空间的转换作为共用 Shader 代码

从 Deferred 已使用的公式抽取与光照无关的共享输入。整数像素 `p` 先检查有效矩形，`uv = (p + 0.5 - rect.origin) / rect.extent`；当前栅格左上原点对应 `clip = (2u - 1, 1 - 2v, depth, 1)`。本帧 `viewFromRenderClip` 取得齐次位置，成功除以 `w` 后 `-position.z` 为以米计的正向视深。相机相对世界位移取同一快照的视图基，沿用现有相对原点精度。保留 Deferred 的遮挡偏移、重建误差和无有限位置的既有颜色处理。 [相机合同](../../../../Docs/Architecture/Frame.md#stage-5) · [当前 Shader](../../../../Shaders/Passes/Deferred/Lighting.glsl)

有限远面可能有有效零深度，标准无限远投影的 raw zero 则可能得到不可表示的位置。先判断覆盖，再检查齐次除法的有效性，可避免从同一个数值猜测两种状态。用统一逆投影覆盖有限、无限和正交，省去以 `near / depth` 为主路径时为各种投影分别修补坐标的风险。偏移、比例、jitter 以实际渲染物理栅格和已抖动矩阵为准。 [相机快照](../../../../Engine/Renderer/Prepare/CameraSnapshot.hpp)

### 4. 生成按需的代表性深度 mip 前缀

R32_FLOAT 单纹理以有效矩形宽高作为基础级尺寸。基础 Pass 将 `rect.origin + localPixel` 的覆盖样本写成原 raw D32，其余写 `-1.0`。取样接口把该范围外哨兵解释为无效，合法零深度保持有效。像素坐标局部化后，此纹理无需为留边付出存储。D32 和紧凑法线附件本身仍与原栅格配对。

设当前输入轴长 `s`，下一轴长 `d = max(1, floor(s/2))`，目标格 `i` 的起点为 `2*i`。末格以 `s` 为终点，其它以 `2*i+2` 为终点。二维最多含 3×3 个前级格，单轴已到 1 时仍取该轴唯一格。以目标坐标的 X/Y 奇偶偏移作为起点，限制在该区域内，从该点按行主序循环选择第一个有效格。由此建立固定旋转取样，若优先格为空会保留区域内其余几何。无有效格时写 `-1.0`。从源局部坐标定位 mip `L` 时，各轴取 `min(localPixel >> L, extent(L) - 1)`，预览也沿用此映射。

均值会在遮挡边缘生成未出现过的表面深度；Reverse-Z max 会偏向前景，作为最近保守界才有该语义。当前 profile 服务 SAO 代表性取样，对远近混合区域保留一个真实 depth，不保留每个子像素的极值或代表点的原始坐标。精确重建和追踪判断仍基于当前基础表面。 [Reverse-Z 与 reduction](../../../../Docs/Architecture/Frame.md#stage-5) · [SAO 与追踪合同](../../../../Docs/Architecture/Shading.md#surface-effects) · [Filament 参考](../../../../Docs/Reference/Filament/FrameGraphAndPasses.md)

各级 fullscreen Pass 在已就绪角色中使用准确的 `TextureRange`。生成第 `L` 级时取前一版本 mip `L-1` 的单级 sampled view，只写 mip `L` 的单级 color attachment。原生 SRV 在该 view 下的 base level 为 0。基础级和降级分别在对应尺寸完整写入，不需要额外逐级 clear。OpenGL 的绑定预检和图编译分别核对实际子资源不重叠。主 D32 只在独立屏幕 Pass 采样，避免同 Pass 深度附件/采样组合。沿设备实际 sample、render target 和 mip 能力扩展 R32F 2D 准入，复用既有能力行和计费路径，图池以实际需要的前缀计费。该组只需要图形角色，后段折射的颜色 mip 生成不参与。 [图资源合同](../../../../Docs/Architecture/Frame.md#graph) · [精确绑定](../../../../Engine/Renderer/RenderGraph/PassPreparation.cpp) · [图用途](../../../../Engine/Renderer/RenderGraph/GraphPlanUses.cpp) · [原生组合预检](../../../../RHI/OpenGL/CommandListGraphics.cpp)

同一 View 合并普通读者与当前可用预览的最高 mip，只声明一条前缀。普通前缀的控制上传归入该 View，预览追加的级和显示常量归入诊断。实际准入按编译后的存活写入，撤掉预览后按普通读者需要重新声明。 [层级生产](../../../../Engine/Renderer/Paths/ScreenInputs.cpp) · [上传准入](../../../../Runtime/Frame.cpp)

### 5. 预览专属准备随实际可消费的候选组图

Editor 以会话内类型化请求传递通道和层级。Depth 继续直接消费透明前 D32。可见的 Normal/Roughness 选择各路径共同表面。层级模式读取选定 mip，核心专属通道和 G3 路由沿 Deferred GBuffer。预览色从匹配的源矩形转换为现有 UI 采样角色并保留明确图例。级别在实际生产矩形上解析，选中级越界时回报范围和原因。同一 UI 几何段携带本轮图像和由本轮矩形算出的 mip 尺寸。上一接受票据用于面板的历史标记。 [视口规格](specs/editor-viewport-output/spec.md) · [预览入口](../../../../Engine/Renderer/Paths/SurfacePreview.cpp)

普通视口和预览窗口都可产生图中样本时，按实际路径登记预览候选。已有必需紧凑表面或 Deferred 最终表面时直接读取该表面。Forward 和 Forward+ 仅由预览请求共同表面时，先按冻结的普通计划生成 HDR 和主 D32。随后沿原批次次序用独立的等深 Pipeline 重画，主 D32 仅作为只读附件，诊断 Pass 只写紧凑字段。后继层级和预览色使用这些配对数据。普通颜色的 Pipeline 和生产回执均由普通计划决定。 [路径组图](../../../../Engine/Renderer/Paths/Forward.cpp) · [历史兼容性](../../../specs/view-preparation/spec.md#requirement-invalidate-view-history-from-the-accepted-plan-compatibility)

等深只能核对深度。为了保持 MASK 覆盖、有限远面的有效零深度和跨批次等深胜出次序，专属重画还需核对当前实际绘制的颜色、早期深度及紧凑角色与同套安装包的内容身份。设备会话按需保留通过校验的配套摘要。若源码代先发布且配套包暂时不可读，存在预览需求时按角色重试，两次读取至少间隔 250 毫秒，允许在同一 Shader 代恢复覆盖配对。无法确认配对时，沿现有占位给出角色原因，普通图继续提交。着色结果的诊断显示角色沿自身 ABI 和当前代选择。 [预览准备](../../../../Engine/Renderer/Paths/SurfacePreview.cpp) · [配套包校验](../../../../Engine/Renderer/Materials/StaticGpu.cpp)

每次图尝试在已准备 UI 的实际使用与 View 选择上裁决方案。以存活范围计普通封顶及增量额度，包括紧凑附件 `8 × W_raster × H_raster`、层级 `4 × Σ(W_i × H_i)` 和既有预览色、控制数据。Deferred 的 D32/G1/G3 沿既有配额一次计入。预览附加 arena 预留、声明或准入失败时，在录制前通过 `RebuildWithoutSurfacePreview` 重建普通图，并用同一原因准备占位或随票据记录。若随后拆开主与离屏，按本次所选组合重新裁决可用性。所选图及原生引用仍按实际提交与 GPU 完成保护，未选中的图不发布输出。 [View 增量规格](specs/view-preparation/spec.md) · [帧重试入口](../../../../Runtime/Frame.cpp) · [接受与退休合同](../../../../Docs/Architecture/Lifetime.md#history-commit)

## Risks / Trade-offs

| 风险 | 控制和见证 |
|---|---|
| 前置表面从另一套竞排序列取得等深覆盖，或 SurfaceAux 前开始采样 | 对齐各路径当前胜出顺序。用跨批次等深、MASK cutoff、Unlit 与扩展重叠的同帧覆盖、HDR 和字段判据检出偏差 |
| 路由值精确比较误判 G3，或底层资格泄漏 | 整数掩码与覆盖替换走同一 ABI。按有效实例与每像素波瓣状态读回覆盖、资格及路由颜色 |
| 源原点、mip view base、奇数尾边出错，或粗层数值被当成精确位置 | 用偏移矩形、各级独立尺寸/读回和尾角零深度验证。共用坐标换算和按范围原生绑定 |
| 预览失败后仍保有前置表面依赖，或双 View 拆分沿用错误的拒绝记录 | 对实际重试组合核对存活资源、回执和旧票据。缺少预览、硬限制以及可恢复图池压力在自身边界报告 |
| 代表性 mip 丢弃同一区域的其它有效深度 | SAO 继续验证半径和过滤。接触阴影、SSR 采精确基础表面，后续保守 traversal 另行定义界 |
| 角色目录扩张使 Debug 录制进入原生纹理上传时耗尽调用栈 | Runtime 只在 Shader 推进函数中装配包结果。启动失败在帧调用链上传递小型诊断，按原配置复跑隐藏启动 |

## Migration Plan

随当前产品 Shader 和 ABI 一起进入包构建，原生准备完整后再选择相关角色。候选代不兼容时沿现有 SourceReload 保留上一兼容代，普通预览未就绪时使用当前原因。会话 mip 选择随当前 View 尺寸验证，场景 v1 继续沿现有文档合同加载。 [Shader 代际](../../../specs/shader-generation-reload/spec.md) · [场景及 View 请求](../../../specs/scene-document-persistence/spec.md)
