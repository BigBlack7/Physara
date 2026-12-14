# Design

## Context

D14-T01 为 Forward、Forward+ 与 Deferred 提供按实际最终覆盖配对的 `SurfaceOutput`、采样相机和基础深度。D14-T02 的 SAO 已使用深度前缀和普通颜色接受回执。当前方向光 ShadowPlan 提供获准的主光组，普通光照与阴影诊断共享 `QueryShadow`，可见性分别在表面和适用的透射位置求值。当前统计的 GPU 区间覆盖整次场景与 UI 图提交。 [共同屏幕输入](../../../specs/screen-space-surface-inputs/spec.md) · [光照入口](../../../../Shaders/Lighting/OpaqueLighting.glsl) · [阴影查询](../../../../Shaders/Shadow/Visibility.glsl) · [帧统计](../../../specs/render-frame-statistics/spec.md)

架构规定完整不透明覆盖、按灯直接可见性及单次预曝光。固定 Filament 分析用于参考当前深度短距离查询及可见性合并的思想，以下参数和主方向光范围是 Physara 的首个 profile。 [8.3 阴影](../../../../Docs/Architecture/Shading.md#shadows) · [8.4 屏幕效果](../../../../Docs/Architecture/Shading.md#surface-effects) · [8.6 光照](../../../../Docs/Architecture/Shading.md#lighting) · [固定上游分析](../../../../Docs/Reference/Filament/FrameGraphAndPasses.md#f9)

## Goals / Non-Goals

**Goals**

- 保证三路颜色读取同一配对表面上的接触结果，且可追溯到当轮已准入的方向光和实际提交。
- 将追踪开销约束到每路最多一次全屏 Pass 和一个有效矩形内的有界步进，沿用现有图准入、Shader 代和 View 接受边界。

**Non-Goals**

- 局部灯与额外方向光的屏幕追踪、透明 BTDF 接收、层级穿越和时域积累需要独立定义的采样和消费合同。前帧反射、跨效果压力矩阵分别归 D14-T04、D14-T05。 [D14 工作包](../../../../Docs/History/Initial.md#dev-d14)

## Decisions

### 1. 从同次表面和主方向光冻结追踪输入<a id="trace-input"></a>

Renderer 从当前颜色候选的 `ShadowPlan::Directional()` 和实际灯表绑定中确定唯一源灯，保留带 generation 的灯身份及该候选中的阴影组引用。从同一灯行的入射方向构造米制 view-space 单位方向，使用当前采样相机的旋转和投影。组引用用于颜色的匹配，灯身份用于回执和兼容判断。只有正常不透明受光角色能提出需求，阴影关闭、组不可用以及只有诊断、Unlit、透明或独立表面的候选均走各自已有的无接触角色。

追踪在完整不透明覆盖之后读取共同深度的 mip 0。Forward 和 Forward+ 沿用已有屏幕消费者驱动的普通配对表面及只读颜色深度。Deferred 读取核心与辅助覆盖合并后的基础级，核心和 ForwardExtension 消费同一结果。将读者的最高级请求取最大值，单独接触只需基础一级，AO 或预览存活时共用同次前缀。图声明和原生采样范围都只授权本次追踪读取的一级。直接读清除后的主 D32 无法区分覆盖为零深度与同值空白。共同基础级已编码了该区分。 [屏幕输入](../../../../Engine/Renderer/Paths/ScreenInputs.cpp) · [基础级覆盖](../../../../Shaders/Passes/ScreenSpace/DepthBase.glsl) · [阴影计划](../../../../Engine/Renderer/Lighting/ShadowPlan.hpp)

### 2. 以固定米制区间推进并交付二值结果<a id="contact-march"></a>

在有效矩形自己的局部像素中心复用现有屏幕重建。沿朝灯方向，在距接收点 0.02 至 0.30 m 的区间推进，Low 与 High 分别用 8 和 16 个等长步的右端点。使用采样投影进行齐次裁剪和投影，有限正交和透视经过同一边界检查。每步离开裁剪体或半开有效矩形即结束。接收像素始终跳过，其余基础级样本先以格中心的米制视深差筛选厚度带内的候选。世界空间偏移与视深厚度由同一 profile 提供。 [坐标与重建](../../../../Shaders/ScreenSpace/Reconstruction.glsl) · [追踪规格](specs/screen-space-contact-shadows/spec.md)

候选须在相同的亚像素位置复核。投影平面的 raw depth 对屏幕坐标线性，优先使用横纵连续覆盖的样本确定投影位移所需的斜率。窄面缺少轴向样本时，以格中心为锚，对 5 × 5 范围内处于接触尺度的实覆盖深度拟合。候选格两侧的范围以最大追踪距离与厚度之和设定，按实际投影换算成相对 raw depth，过滤远离该格的前后层。带内数据须通过残差核对。栅格插值有 `1/256` 像素的局部拟合余量，由斜率换算为深度，实际残差计入命中的不确定度。共线样本仅支持该线上的投影点。跨层或证据不足以验证投影点时，该候选无命中，射线继续检查剩余步数。每个格中心候选最多额外读取 32 个邻格，访问范围限于有效矩形内的 mip 0。 [接触追踪](../../../../Shaders/Passes/ScreenSpace/ContactShadow.frag)

射线步进和候选深度先表示为相对接收格 D32 的差，再在同一亚像素位置比较。把候选与射线的 raw 差以 `wRay / (Pzz - Pwz × dSurface)` 换算为米制视深差。正交的系数是远近面间距，透视使用实际齐次系数。判定的不确定度取两次深度存储的 FP32 间距、斜率的不确定度和相对差运算的舍入。只有确定为正且落入 `(0, 0.04 m]` 的米制视深差才返回 0。大范围正交下只要存储仍能区分该差值，就可交付实际命中。射线余下步数没有有效证据时返回 1。 [接触追踪](../../../../Shaders/Passes/ScreenSpace/ContactShadow.frag)

使用一张与有效矩形同尺寸、单样本的 `R8_UNORM` 接触可见性附件，RenderTarget 与 ShaderResource 能力复用现有格式检查入口。每个局部像素明确写 0 或 1，颜色以整数源 texel 读取。二值域使近邻读取和紧凑附件足以表达结果。投影 DDA 或更粗层级的穿越需要另外定义命中和厚度的保守性，D14-T03 采用固定步数以控制最坏成本。 [格式映射](../../../../RHI/OpenGL/Formats.cpp)

### 3. 在共享逐灯反射入口合并可见性

从当前不透明颜色片元读取对应接触因子，和匹配组引用一起传到共享逐灯入口。只有方向灯引用与产品绑定的组相同且处于名义 CSM 接收区间时，使用 `V = Vmap × Vcontact`。区间资格沿用方向查询的选级结果，`Vmap` 来自现有 Hard/PCF 和级联过渡。当屏幕项为 1，地图查询仍提供完整可见性。这样遮挡归属明确，整色后乘会把其它灯、自发光和间接分量一并改暗。正常与退路 Froxel 遍历把同一个因子交给同一逐灯规则。后段薄壁、体积出口和 BLEND 着色沿用原阴影角色，透明前背景中的接触效果随原有背景采样传递。 [逐灯求值](../../../../Shaders/Lighting/Punctual.glsl) · [Froxel 光照](../../../../Shaders/Lighting/FroxelLighting.glsl) · [方向光查询](../../../../Shaders/Shadow/Directional.glsl)

为实际消费阴影的正常不透明角色从现有产品配方派生含接触读项的绑定。实际组合包含接触单开与已有 AO 共用，关闭或退路选已有颜色角色。档位以步数和米制参数进入生成的 ABI 数据，同一角色可运行两档。将全屏估计独立成图 Pass，各路径均使用本 View 的当前结果，Deferred 核心和扩展颜色共用该结果。逐片元内联追踪会让各颜色角色分别携带追踪输入。沿用现有生成、反射和热重载完整代拒绝机制，按实际准备集核对包、程序和 Pipeline 额度。 [既有角色清单](../../../../Engine/Shader/AmbientOcclusionPrograms.inc) · [Shader 准备](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp)

### 4. 按真实消费准入并发布接受回执

View 持有独立的类型化档位，请求随正常文档版本冻结。Renderer 仅在当前候选拥有配对输入、就绪角色和容量时加入接触图工作。把可见性附件及接触独占的基础级、上传纳入已有候选容量核算。失去合图、普通颜色或接触读者时，用实际选择的 View、预览与 AO 需求重算声明和上传。法线等共同表面预览登记显示管线，优先复用普通候选计划的表面。实际获准的组合失去这个表面时，预览收尾可按剩余原生额度补办等深重画管线。沿 Runtime 既有录制前容量退路保留预览及拆图的处理边界。对到达单路可选效果回退的候选，先撤去接触并重算，仍需降级时继续已有 AO 及普通退路。每路在同次取得中只撤去一次接触。无效图、Fatal 或提交已开始后的错误沿原处理，保留真实阶段和首因。先清空整组屏幕需求会误删其它仍存活的工作。 [图准入](../../../../Runtime/Frame.cpp) · [普通屏幕工作](../../../../Engine/Renderer/Paths/Forward.cpp) · [预览准备](../../../../Engine/Renderer/Paths/SurfacePreview.cpp)

在正常颜色真正接受时记录实际档位、配对灯、有效矩形、相关颜色和追踪程序身份及提交票据。普通中性颜色也有自己的接受记录。接触对前驱的兼容输入只来自实际生产配方和对应程序、匹配光源，随现有内容及布局兼容键结算。稳定相机运动继续使用原有重投影资格，独立诊断和未接受候选保留最近普通记录。把面板请求或图候选作为接受依据会制造从未实际呈现的有效状态。 [View 接受](../../../../Engine/Renderer/View.cpp) · [准备合同](specs/view-preparation/spec.md)

### 5. 复用 Renderer 面板、文档事务及统计边界

主 View 使用现有 Renderer 阴影设置和带 Scene、View 身份的编辑意图。v1 的 `mainView.requested.contactShadows` 是可省略字符串，读取支持 `off`、`low`、`high`，保存 Off 归一化为省略。和其它主 View 请求一起通过 Open 校验并发布，随 Save 和 Save As 的快照写入。接触档位作为独立请求，避免一次质量切换触发原阴影图重新拟合或级联深度失效。逐灯或资产级新字段会扩大当前类型和场景兼容范围，基线所需的灯身份已来自 View 的准入结果。 [v1 读取](../../../../Editor/Session/SceneDocumentRead.cpp) · [v1 写入](../../../../Editor/Session/SceneDocumentWrite.cpp)

从每路已接受颜色提取实际存活追踪 Pass 数、有效宽高、步数上限和 `R8_UNORM` 的逻辑字节。共享基础深度仍在整图统计中计量。面板从匹配 Scene、View 请求与相机的当前显示结果读取不可用原因，另以最近普通颜色的回执显示实际档位和成本。级联诊断可以报告缺少普通受光消费者，同时显示前一次普通 High 的对应票据。GPU 时间沿已有整图异步查询口径报告。单独的查询池和 Pass 计时会扩大资源寿命和等待验证范围，当前成本判断使用可对账的结构量及同输入整图样本。 [统计发布](../../../../Runtime/FrameStatistics.hpp) · [面板](../../../../Editor/Panels/Workspace.cpp)

## Risks / Trade-offs

- 当前深度只描述最近表面，像素离散和有限步数可能漏检细薄遮挡。用可区分的薄片、遮罩孔、平面自遮挡对照和屏幕边界登记近似的有效范围，画外部分由原阴影图提供。
- 基础深度可能与辅助覆盖、缩放或透明后段错配。用配对图版本及局部像素坐标约束访问，并对实际 HDR、追踪输出和 D32 做同输入读回。
- 可选资源或热重载拒绝可能误删 AO、污染普通回执或使另一 View 退回旧色。核对一次真实录制前拒绝、单独可接受候选和恢复，再复用匹配的 D14-T02 其它边界证据。

## Migration Plan

部署沿用 v1 和现有 Shader 包生成入口。旧文档打开时保持 Off，带合法档位的文档按当前主 View 请求恢复。运行中可将质量设为 Off 回到现有阴影图路径。 [持久化合同](specs/scene-document-persistence/spec.md)
