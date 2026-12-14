# 第五篇 · 表面与光照

[全书目录](../Architecture.md) · 上篇 [设备与命令](RHI.md) · 下篇 [成像与呈现](Output.md)

**三条路径如何让同一表面得到可比较的受光结果？**

[Shader 入口](#shader-runtime) · [GBuffer](#geometry) · [阴影](#shadows) · [屏幕效果](#surface-effects) · [材质](#materials) · [光照](#lighting) · [三路径](#opaque-shading) · [透明](#transparency)

<a id="stage-8"></a>
## 8. 让相同表面得到一致的受光结果

设想画面中有一块粗糙金属、一层清漆和一块玻璃。从 Forward 切到 Deferred，改变的是哪些属性先写入附件、哪些像素稍后着色，以及怎样取得灯列表。材质的物理意义和各阶段的颜色域必须保持一致。

<a id="shader-runtime"></a>
### 8.1 从 Pass 入口读 Shader

[Shaders/Passes](../../Shaders/Passes/) 中的入口连接生成接口和共享算法。例如 [Deferred 光照入口](../../Shaders/Passes/Deferred/Lighting.glsl)读取核心表面、重建位置，再调用共用的 [OpaqueLighting](../../Shaders/Lighting/OpaqueLighting.glsl)。沿单个片元追踪时可按下表查找。

| 问题 | 入口 |
|---|---|
| 顶点、实例、世界位置如何对应 | [静态顶点](../../Shaders/Geometry/StaticVertexFetch.glsl) · [光照位置](../../Shaders/Geometry/LightingPosition.glsl) |
| 法线和粗糙度在哪一步过滤 | [表面坐标系](../../Shaders/Geometry/SurfaceFrame.glsl) · [核心参数](../../Shaders/Material/CoreSurface.glsl) |
| 覆盖、纹理槽和材质从何而来 | [覆盖](../../Shaders/Material/StaticCoverage.glsl) · [静态输入](../../Shaders/Material/StaticInputs.glsl) |
| 为什么同一材质能换路径 | [BRDF](../../Shaders/BRDF/CoreBrdf.glsl) · [直接光](../../Shaders/Lighting/Punctual.glsl) · [环境](../../Shaders/Lighting/Environment.glsl) |

接口定义描述可交换的数据，Shader 代码决定实际访问。原生绑定以[反射与管线](RHI.md#rhi-objects)为准。结构性选择进入有限变体，光强、粗糙度和曝光等连续值通过数据传入。

<a id="geometry"></a>
### 8.2 同一个像素的几何、深度与覆盖

静态实例共享网格，实例行给出自身变换与材质。位置沿完整仿射变换进入投影，法线按相容的法线变换处理。镜像会影响正面判定与切线手性，双面处理需与法线采样一致。顶点与片元阶段使用相同的实例身份。

OPAQUE 和 MASK 的深度、颜色及阴影应对同一几何给出一致的覆盖。MASK 的有效 alpha 来自材质因子、顶点和纹理，等于阈值时保留。取得纹理和几何导数后才让片元因覆盖分歧退出。

#### 为什么有深度还需要覆盖标记

主视图以 0 清除 Reverse-Z 深度。有限远平面上的合法几何也可能得到 0。把所有 0 都视为天空，会使远面失去着色与遮挡资格。因此表面需要独立表达覆盖与路线。

| 附件 | 存储格式 | 有效含义 |
|---|---|---|
| G0 | RGBA8_SRGB | 基色 RGB，线性材质 AO 存在 A |
| G1 | RGBA16_FLOAT | 八面体世界法线 XY、过滤后的感知粗糙度、金属度 |
| G2 | R11G11B10_FLOAT | 已乘预曝光的自发光 |
| G3 | R16_UINT | 核心、Unlit、前向扩展或背景，按需附加 SSR 基底资格 |
| 主深度 | D32 | 同一栅格的 Reverse-Z 深度 |

核心四个颜色附件合计 18 B/像素，深度另需 4 B/像素。这个和只说明格式的逻辑大小。分配对齐、驻留实例、其它附件和实际流量需要单独观察。

[核心编解码](../../Shaders/Material/CoreGBuffer.glsl)把法线坐标舍入到最近的 binary16，中点取偶。窄高光会放大微小的方向误差，旧版多灯负载曾暴露这一问题。[精度复验](../Performance/OpenGLQualityCostBaseline.md#deferred-gate)

不透明前向扩展和 Unlit 参与辅助覆盖，胜出时更新 G1 所需分量、G3 和深度，取消该像素的核心照明资格。G0、G2 仍可能含有后方物体的数据，读取前必须看资格。前向路径只在屏幕读者需要时补齐紧凑表面。[GBuffer 规格](../../openspec/specs/core-gbuffer/spec.md)

<a id="shadows"></a>
### 8.3 从遮挡物到一次可见性查询

[阴影规划](Frame.md#light-preparation)先建立光源、投影和层的对应关系。方向灯用有限视深级联，聚光灯使用一个透视投影，点光源用六个匹配的面。区域包含为滤波与接收偏移保留的余量。完整组的物理层和内容版本要对应同一盏灯。

阴影使用常规 D32，近端为 0，以 1 清除并以 Less 写入。投射端偏移与投影、世界 texel 尺度配套。即使一个已分配区域没有投射物，也要交付已定义的清除结果。复用时核对投影、区域代号、遮挡覆盖与实际写入的内容。

[方向光](../../Shaders/Shadow/Directional.glsl)按稳定视深选取和过渡级联。[局部灯](../../Shaders/Shadow/Local.glsl)按当前灯的投影或点光面查询。Hard 比较最近的一个深度，PCF 对 3 × 3 个比较结果等权平均，等深可见。无有效地址或不在接收范围时返回中性可见性 1。

[接触阴影](../../openspec/specs/screen-space-contact-shadows/spec.md)只补充已获准的主方向光。先完成影图比较与级联过渡，再乘一次接触可见性。局部灯、环境和自发光不继承这个因子。[阴影规格](../../openspec/specs/shadow-rendering/spec.md)

<a id="surface-effects"></a>
### 8.4 屏幕信息能回答什么

屏幕效果共用当前 View 的实际栅格、矩形、覆盖和采样矩阵。位置重建从有效像素中心出发，以当前逆投影和齐次除法得到视空间位置，正向距离取 `−z`。投影中已有的 jitter 不再加第二遍。

[深度层级](../../Shaders/ScreenSpace/DepthHierarchy.glsl)以有效矩形左上角为局部原点。奇数尾行列并入末格。每格保留一个有效的真实深度，全空才标记无覆盖。它没有给出保守的最近或最远边界，不能直接用来证明一段反射射线必然无交点。[共同表面规格](../../openspec/specs/screen-space-surface-inputs/spec.md)

| 效果 | 主要计算 | 信息不足时 |
|---|---|---|
| [SAO](../../Shaders/ScreenSpace/AmbientOcclusion.glsl) | 把米制半径投影到屏幕，按深度与法线过滤。透视随视深缩放，正交按固定比例 | 屏幕可见性为 1，保留材质 AO |
| 接触阴影 | 在当前深度上短距离追踪，排除起点并以米制厚度判交 | 保留原来的影图可见性 |
| [SSR](../../Shaders/ScreenSpace/ReflectionTrace.glsl) | 当前几何判交，在前次有效的不透明辐亮度中取色 | 屏幕贡献为 0，保留相应环境反射 |

#### SSR 的几何和颜色来自不同时间

[视图准备](../../openspec/specs/view-preparation/spec.md#requirement-admit-and-publish-reflections-for-the-normal-color-of-each-view)只为启用 SSR 的单样本透视 Physical Lighting 视图安排反射，还需实际环境照明和合格的 OPAQUE 或 MASK 表面。参考场景的默认相机是正交相机，直接打开 SSR 不会产生追踪。

1. 具有各向同性基底资格的表面发出射线。Unlit 与活动各向异性不透明表面仍可被命中。追踪按屏幕主轴步进，使用透视校正的视深区间和厚度判交。
2. 命中点转到世界，再投影到该 View 上次接受的反射栅格。核对边界、覆盖与配对深度，遮挡不符则拒绝。
3. 对历史辐亮度按预曝光比换算，RGB 乘入置信度，A 保存同一置信度。粗糙度过滤让两者使用相同权重。受光处只替换相应的基底镜面份额。

反射历史取天空完成后、折射与混合前的颜色和配对 D32。TAA 的历史来自另一阶段，不能互换。[SSR 规格](../../openspec/specs/screen-space-reflections/spec.md) · [SAO 规格](../../openspec/specs/screen-space-ambient-occlusion/spec.md)

<a id="materials"></a>
### 8.5 从 glTF 输入到表面响应

[MaterialInputs](../../Shaders/Material/MaterialInputs.glsl) 处理有效因子、纹理、UV 与采样域。[CoreSurface](../../Shaders/Material/CoreSurface.glsl) 把标准字段变成着色参数。方向、法线和切线来自 [SurfaceGeometry](../../Shaders/Geometry/SurfaceGeometry.glsl)。这三类数据分开后，Deferred 可以复用已经采样和过滤的参数。

#### 核心 metallic-roughness

设线性基色为 c，金属度为 m，经过几何法线导数过滤和下限处理的感知粗糙度为 p。核心模型采用下式。

```text
diffuseColor = c × (1 − m)
F0           = mix(0.04, c, m)
alpha        = p²
```

基础漫反射为 Lambert。镜面使用 GGX 分布、完整高度相关 Smith 可见性和 Schlick Fresnel。Smith 可见性已含微表面分母，外层对入射方向乘一次余弦。传入直接光前，BRDF 中不含灯强或曝光。

[DFG](../../Engine/Renderer/Lighting/EnvironmentBake.cpp) 用视线与法线夹角的余弦以及 p 查表。沿 Filament 的约定，R 保存积分系数 B，G 保存 A+B。核心方向反照率 `E = mix(R, G, F0)`，镜面多散射补偿 `C = 1 + F0 × (1/G − 1)`，间接漫反射份额使用 `1 − E`。这是实时近似。[算法来源](../Reference/Filament/Lighting.md#f11)

#### 扩展怎样改变响应

| 扩展 | 物理含义与实现边界 |
|---|---|
| IOR、specular | 介质法向反射率由折射率和镜面参数共同决定。IOR 为 0 时进入兼容模式，不将它传给普通折射公式 |
| clearcoat | 独立法线、粗糙度和 Fresnel 的外层，衰减下层贡献，包括自发光 |
| [sheen](../../Shaders/BRDF/SheenBrdf.glsl) | Charlie 分布与配套的环境预积分，按方向反照率为上层留出预算 |
| anisotropy | 切线方向来自贴图与旋转。有效强度 s 给出 `alphaT = mix(alpha, 1, s²)`、`alphaB = alpha`，环境反射采用弯曲方向近似 |
| [iridescence](../../Shaders/BRDF/Iridescence.glsl) | 依据薄膜 IOR、纳米厚度与强度近似薄膜 Fresnel，再进入基底响应 |
| transmission、volume | 覆盖与透射比例分离，按介质内的世界光程对透过部分施加吸收 |
| dispersion | 单 IOR 或 RGB 三路径。由介质、厚度、有效 IOR 和本路准备结果共同决定是否可用 |

对 RGB 色散，中心折射率 n、色散 s 给出 `h = (n − 1) × 0.025 × s`。三个波段使用 `(max(1, n − h), n, n + h)`，分别计算出射点、取样和吸收。这是项目采用的有限近似。未满足条件时核对实际生效档位和原因。

组合范围是有限的。例如清漆可与 sheen 或薄膜组合，各向异性有单独的支持范围。导入、实例覆盖、程序就绪与实际着色要一起核对。[表面规格](../../openspec/specs/static-surface-evaluation/spec.md) · [组合与导入](../../openspec/specs/static-gltf-import/spec.md)

<a id="lighting"></a>
### 8.6 直接光、环境和预曝光

每盏灯在当前表面求入射方向和强度。方向光沿单位方向给出照度。点光与聚光使用米制距离的平方反比，有限范围附加四次距离窗，聚光再乘锥角衰减。反射与透射分别在对应位置计算可见性。所有路径共享[逐灯求值](../../Shaders/Lighting/Punctual.glsl)。

环境照明按不同的积分目标准备。漫反射的 SH9 已包含余弦卷积与 Lambert 的 `1/π`。镜面从 GGX 预滤波环境中按粗糙度取样，与相应 DFG 配套。天空使用没有做这种粗糙度卷积的基础图像。场景可独立选择照明和背景。

SSR 的预乘结果为 `(RGB, A)` 时，合格基底使用 `EnvBase × (1 − A) + RGB × BaseResponse`。RGB 已经乘过置信度。清漆和 sheen 有自身环境项。AO 作用于相应间接光，不能把最终合成色整体压暗。

当前预曝光只对每份物理辐亮度施加一次。G2 自发光、历史换算后的颜色和当前屏幕折射背景已经在工作域内。[直接光规格](../../openspec/specs/punctual-lighting/spec.md) · [环境规格](../../openspec/specs/environment-lighting/spec.md)

<a id="opaque-shading"></a>
### 8.7 三条路径如何比较

Forward 累加完整灯集。Forward+ 使用[同一灯表的候选行](../../Shaders/Lighting/FroxelLighting.glsl)，减少逐像素求值。Deferred 先解码核心表面，只照亮有核心资格的像素，再按共享深度让前向扩展和 Unlit 补色。扩展占比提高时，Deferred 的实际工作也会改变。

对比从同一有效矩形的深度、覆盖、灯集和材质路由开始，再看预曝光 HDR 和显示色。差异集中在高光时，应核对法线量化与粗糙度。整盏灯消失时，优先看灯表、分箱及溢出退路。[前向规格](../../openspec/specs/static-forward-rendering/spec.md) · [延迟规格](../../openspec/specs/deferred-opaque-rendering/spec.md)

<a id="transparency"></a>
### 8.8 天空、折射与混合

天空只填充没有不透明几何覆盖的背景。随后按需为折射准备独立的透明前背景及其 mip。这样一块玻璃可以读取其后方的场景，而不会采样正在写入的颜色附件。

三条路径在单样本 Physical Lighting 下共用折射阶段。[透射材质](../../openspec/specs/static-gltf-import/spec.md#requirement-import-the-standard-thin-transmission-inputs)使用受光的 OPAQUE 或 MASK，基底可用核心模型或 IOR/specular。活动透射与 BLEND、活动清漆、sheen、各向异性或薄膜冲突时，必需的透射扩展会导致导入失败，可选扩展在有合法回退时被省略并报告原因。

[薄壁透射](../../Shaders/Lighting/Transmission.glsl)依据材质透射率划分介质响应。[体积](../../Shaders/Lighting/Volume.glsl)再用网格厚度、实例变换和折射方向估计世界光程与出口，按衰减颜色和距离计算吸收。屏幕取样不足时按环境照明的可用性补足。出射点的局部光和阴影需要单独查询。

最后将支持的核心或 Unlit BLEND 按稳定相机下的 Primitive 包围盒中心由远到近排列。预乘覆盖率执行 over 混合，读取代表深度，保留目的几何覆盖 alpha。该顺序对相交几何只是一种近似。

交给后段的是透明后、雾前的 HDR 与配套的代表深度。可见折射面可以更新这个深度，普通 BLEND 只影响颜色。它解释了为什么半透明叠层可以出现在截图里，却不一定挡住选择操作。

---

[全书目录](../Architecture.md) · 上篇 [设备与命令](RHI.md) · 下篇 [成像与呈现](Output.md)
