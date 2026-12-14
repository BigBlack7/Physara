# Design

## Context

基准为 `v2.0@b6c8876`。D12-T01 至 T04 的已验收能力构成本次输入。Asset 已有可达材质校验与固定依赖，Scene 合成源 Primitive 和稀疏实例覆盖，Renderer 通过材质用途及色家族分别准备颜色、辅助表面和覆盖。T03 已有单独 sheen 与 sheen 加清漆两个家族，T04 已验证新增色角色的冷包及完整候选准入。 [提案](proposal.md) · [T04 验收](../2026-11-28-add-anisotropy-material-profile/tasks.md#final-verification)

薄膜字段及两界面模型取架构 K23 锁定的 Khronos 文档与 schema。现有物理库使用固定 Filament 的 GGX、DFG 及能量模型。保持参数派生、直接灯聚合和环境资源各自的所有权。 [物理输入](../../../../Docs/Architecture/Scene.md#physical-inputs) · [材质模型](../../../../Docs/Architecture/Shading.md#materials) · [统一光照](../../../../Docs/Architecture/Shading.md#lighting) · [Khronos 扩展](https://github.com/KhronosGroup/glTF/blob/7cee0fcddd5730e90d488bfb5aa2e52171483dde/extensions/2.0/Khronos/KHR_materials_iridescence/README.md) · [Khronos schema](https://github.com/KhronosGroup/glTF/blob/7cee0fcddd5730e90d488bfb5aa2e52171483dde/extensions/2.0/Khronos/KHR_materials_iridescence/schema/material.KHR_materials_iridescence.schema.json)

## Goals / Non-Goals

**Goals**

- 从固定源和实例覆盖取得同一个有效薄膜输入，按用途选择阶段、资源和可交付的颜色身份。
- 给共享 GGX 基底提供有界的薄膜 Fresnel 和配套 DFG 响应，以原有外层权重合成清漆。使用同一冻结输入验证三个不透明路径。
- 保留无膜输入的基底数值行为和表面需求，控制活动变体、ABI 及准备额度。

**Non-Goals**

- 阶段级组合矩阵由 D12-T06 汇合。新版透明、BTDF、折射及体积路径按 D13 交付。
- 本 profile 的色彩来自有限阶拟合及 RGB 等效基底反射。全光谱材质、复数金属 IOR 拟合、多层干涉求解及新的环境烘焙产品属于本次模型之外。

## Decisions

<a id="input-and-profile"></a>
### 1. 以源值和有效覆盖决定有限 profile

- `Tables::ReadMaterial` 读取标准薄膜对象，复用标量校验、`Tables::Slot` 和 `GltfGeometry` 的有效 UV 校验。薄膜因子默认 0，范围 [0,1]。薄膜 IOR 默认 1.3，取有限 FP32 的 [1, FloatMax]。厚度默认 100/400 nm，两个有限非负端点各自校验并保留次序。两张图独立走可固定版本的线性数据用途。源材质保留字段、声明、采样与实际读取的外部图像身份。缺席、显式零和类型错误沿现有 glTF 边界区分。 [读入与采样](../../../../Engine/Asset/GltfData.cpp) · [图像解释](../../../../Engine/Asset/ImageDecode.cpp) · [Primitive 校验](../../../../Engine/Asset/GltfGeometry.cpp)
- 在只读材质与已合成 Scene 值上使用同一有效规则。材质因子大于 0 时，无厚度图则由 maximum 判定有无厚度，有厚度图则由任一非零端点判定。颜色准备使用此静态判据。实际纹素的强度和厚度仍在 Shader 求值，CPU 不需解读图像内容。符合现有 `clearcoat` 家族的源声明或实例覆盖选择薄膜加清漆角色，包含清漆权重可为零的实例。薄膜关闭时使用该实例对应的既有角色。 [有效材质](../../../../Engine/Scene/SceneMaterial.cpp) · [Draw 准备](../../../../Engine/Renderer/Draw/StaticDraw.cpp)
- 对所选场景先查标准相斥声明，再应用已存在的其它层组合规则。薄膜兼容核心、IOR/specular 以及其外层清漆。留存的正强度 anisotropy 或具有非零颜色因子的 sheen 与活动薄膜冲突。required iridescence 报告该材质失败。optional iridescence 保留可达的其它响应，省略薄膜槽并记录固定材质的降级原因。用可定位的每材质原因支撑 Inspector，避免依赖有限长度的整模型摘要。CPU 支持摘要在实际通过检查后生成。对于合法保留的零效果薄膜，继续校验并保留其图像槽和源值。其它未支持的 required 扩展继续按文件级声明判定。 [扩展检查](../../../../Engine/Asset/GltfScene.cpp) · [模型发布](../../../../Engine/Asset/GltfImport.cpp) · [导入规格](specs/static-gltf-import/spec.md)

<a id="fresnel"></a>
### 2. 在共享 GGX 内求两界面的薄膜 Fresnel

`MaterialInputs` 用共享 UV 仿射和纹理梯度求槽，强度乘线性 R，厚度在原有端点之间用线性 G 插值。缺席纹理用单位采样。薄膜贴图只给标量参数，不参与 TBN 或覆盖。零强度或零厚度直接使用已有基底响应，保留色角色内出现零纹素时的数值等价。沿用派生的面向几何、着色法线和共享粗糙度过滤。 [采样入口](../../../../Shaders/Material/StaticInputs.glsl) · [共享参数](../../../../Shaders/Material/CoreSurface.glsl)

薄膜 helper 在 BRDF 层接收薄膜 IOR、厚度、入射余弦及基底 F0。空气侧 IOR 为 1，以 Snell 折射确定膜内余弦，光程差为 `2 × nFilm × thicknessNm × cosThetaFilm`。采用锁定 K23 的相位、DC 项与两阶谐波的光谱灵敏度拟合，按所给矩阵转线性 Rec.709。基底 F0 反推等效 IOR 前按固定参考限制到 [0,0.9999]，最终反射率约束在 [0,1]。采用固定实现的近零厚度 IOR 连续过渡，精确零厚度用无膜端点。以最慢衰减的高斯项确定相位计算上界，预计 OPD 到 25,000 nm 时两阶干涉项均低于 FP32 可表示幅度。超过此范围使用 DC 极限，先比较界限再构造乘积，以覆盖有限大 IOR 与厚度。输入继续保留实际 nm 及 IOR。 [K23 近似](https://github.com/KhronosGroup/glTF/blob/7cee0fcddd5730e90d488bfb5aa2e52171483dde/extensions/2.0/Khronos/KHR_materials_iridescence/README.md#iridescence-fresnel) · [Filament 固定实现](https://github.com/google/filament/blob/b4dfdb073d5543d8569d37e0ee26f79cf794db14/shaders/src/surface_brdf.fs#L223)

直接灯使用当前 `LoH` 分别计算 `FfilmDielectric` 与 `FfilmMetal`。介质输入为 T01 已派生的有色 F0 乘一次 specular 权重，基底 IOR=0 先经 T01 兼容映射。金属输入为有效 baseColor。完整薄膜的反射可在基底镜面权重为零时来自空气和薄膜界面。直接光仍用同一个 D/V 和 NoL。无环境 DFG 的 Direct 模式中，介质/金属的镜面端点分别与对应无膜端点按强度混合，Physical 则各按对应端点补偿后混合。核心无膜保留现有混合 F0 的镜面补偿，确保中间 metallic 的零效果也可复用原结果。

对于 IOR/specular 基底，直接漫反射预算为 `1 − maxRGB(mix(FbaseDielectric, FfilmDielectric, k))`，核心基底保持已有 Lambert 作为无膜端点，活动薄膜使用 `1 − k × maxRGB(FfilmDielectric)`。漫反射最后乘介质份额。保留已有着色半球及半角拒绝，预算使用可定义的夹紧 LoH，镜面仅在有效半角求值。薄膜计算放进基底镜面和能量份额，后续共享灯循环、阴影与预曝光仍处理同一波瓣响应。LoH 保留了逐灯入射角变化，光谱计算成本限于活动薄膜颜色。 [基底 BRDF](../../../../Shaders/BRDF/CoreBrdf.glsl) · [共享逐灯入口](../../../../Shaders/Lighting/Punctual.glsl) · [直接光规格](specs/static-surface-evaluation/spec.md)

清漆作为外层，按 K23 的组合近似保留空气至薄膜的求值，忽略清漆与薄膜之间增加的光学界面。先形成完整薄膜基底，再由已有清漆的独立框架与视向权重衰减基底和发射并叠加清漆镜面。清漆参数不参与基底 F0 的反推。特性组合与实际层顺序保持在同一共享光照入口，便于 T06 按证据扩展。 [K23 清漆组合](https://github.com/KhronosGroup/glTF/blob/7cee0fcddd5730e90d488bfb5aa2e52171483dde/extensions/2.0/Khronos/KHR_materials_iridescence/README.md#clearcoat) · [清漆合同](../../../specs/static-surface-evaluation/spec.md)

<a id="ibl-and-energy"></a>
### 3. 用视向等效反射配对现有 DFG

使用固定 Filament 的视向等效方法适配现有 DFG。查询 `NoV = clamp(N·V, 1e−4, 1)` 和已过滤的感知粗糙度。分别以该 NoV 求介质、金属的完整薄膜 Fresnel。令 `w = (1−NoV)^5`，每个端点的 `F0eq = clamp((Ffilm(NoV)−w)/(1−w), 0, 1)`，完整薄膜的 F90 为 1。保持 R=B、G=A+B。完整薄膜的方向反照率为 `E = (G−R) × F0eq + R`，镜面补偿为 `C = 1 + F0eq × (1/G−1)`。每片元的视向等效与 DFG 数据供所有灯和 IBL 共用，灯循环对完整薄膜镜面乘一次 C，Direct 保持单位补偿。

FP32 求值在入射折射率比 `η = 1/nFilm` 接近 1 时，将 Snell 的膜内余弦平方写成 `((nFilm−1)/nFilm) × (1+η) + (η × cosine)^2`。界面透过率使用因式分解的 Schlick 补量，整个薄膜直接累加反射亏量 `1−Ffilm`。视向用 `1−(1−Ffilm)/(1−w)` 作同一反解，保留掠射时的精度。逐灯用当前 LoH 将亏量还原为反射率。 [共享薄膜](../../../../Shaders/BRDF/Iridescence.glsl) · [视向反解](../../../../Shaders/Lighting/Environment.glsl)

间接的完整薄膜分支以 `E × C` 分色缩放对应镜面，介质漫反射按 `max(0, 1 − maxRGB(E_diel × C_diel))` 分配。按 metallic 混合完整薄膜的端点，基底间接光再以 k 混合对应已有无膜贡献与完整薄膜贡献。既有核心无膜采用原核心 DFG、漫反射和 AO，已有 IOR/specular 无膜采用原介质/金属补偿与间接 AO。完整薄膜用未乘 metallic 的介质 baseColor 做漫反射 AO，最后计入介质份额。这样薄膜从零开始过渡，避免在开启薄膜时改变无膜端点的中间金属度及 AO 含义。用原着色法线的等向反射、dominant direction、`p × (2−p) × maxMip` 和 SH 查询供整个基底复用。清漆继续有自己的 NoV、DFG、法线和反射方向。 [现有环境求值](../../../../Shaders/Lighting/Environment.glsl) · [Filament 等效 F0](https://github.com/google/filament/blob/b4dfdb073d5543d8569d37e0ee26f79cf794db14/shaders/src/surface_brdf.fs#L268) · [环境规格](specs/environment-lighting/spec.md)

该方向响应将角度相关的薄膜函数近似为一个 Schlick 端点。掠射处的有界反推和高粗糙度的预滤波会限制等效响应精度。以独立 DFG 及白炉积分记录所选近似的范围。环境产品、照明模式、AO、曝光及既有等向基底的屏幕入射权重沿已有合同。完整角分布的光谱卷积会需要额外环境资源和算法，留在上述 profile 之外。 [环境与屏幕输入](../../../../Docs/Architecture/Shading.md#lighting)

<a id="abi-and-admission"></a>
### 4. 扩展唯一生成 ABI 并保持有限色角色

- 在生成接口 `ForwardMaterial` 追加一个 `float4`，字段次序为因子、薄膜 IOR、minimum、maximum。两组 UV 数组由 13 扩到 15 项，追加 0 基索引 13/14，复用 set 2 t5 材质表，绑定两对片元图像和采样器于 t14/s14、t15/s15。复用已有 `clearcoat.w` 的 IOR/specular 基底标记。预计行步长由 576 B 到 656 B，薄膜数据在偏移 640。由同一 schema 生成 CPU 与 Shader 结构，核对真实反射、行比较、绑定集合和上传缓存所用的步长及字段。 [接口 schema](../../../../Engine/Shader/Interface/StaticForward.json) · [材质行、缓存与位图](../../../../Engine/Renderer/Materials/StaticGpu.hpp)
- 按 `Iridescence` 与 `IridescenceClearcoat` 两个固定家族各补 12 个颜色角色。每个家族覆盖全灯/Froxel × Direct/Physical/IBL × 有无阴影，Deferred 复用 Froxel 程序。按当前 92 个 Renderer 角色估计增加到 116，含 UI 共 117 个正式包。颜色结构用变体，基底类型和连续参数走材质数据。两组角色各用实际槽掩码。清漆联用颜色的 12 个活动材质图像对与既有 sheen 加清漆角色同量级，最高逻辑槽仍须根据反射和实际设备绑定计划核实。没有材质需求的槽沿现有占位绑定，图声明以实际采样及资源活性为准。 [产品角色](../../../../Engine/Shader/ProductVariants.hpp) · [构建清单](../../../../Engine/CMakeLists.txt) · [运行时包查找](../../../../Runtime/Resources.cpp)
- 冷包与 `AdvanceCandidateAdmission` 沿同一 ABI、角色、实际阶段资源及原生检查。未选新角色也纳入候选代准入。T04 签收版实际双代共驻已用 24,076,836 B，进入 T05 时的额度为 24 MiB。正式新集合先用真实 `SourceReload` 测活动与候选共驻，按测得字节及必要余量确定有界额度，保留失败记录。核对固定条目容量、每帧原生准入/Pipeline 工作、旧代保活和全部消费就绪后发布。 [准备入口](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp) · [当前缓存合同](../../../../Engine/Shader/Reload.hpp) · [既有双代证据](../2026-11-28-add-anisotropy-material-profile/tasks.md#final-verification) · [Shader 规格](specs/shader-generation-reload/spec.md)
- 两个薄膜家族各自精确核对顶点实际读取的属性及片元实际消费的插值，并保留共享 ABI 对片元输入与顶点输出的匹配验证。生成顶点接口中的未消费声明沿用同一 ABI。强度和厚度各自独占图像与采样器的实际配对，配对由验证后的 SPIR-V 取得并供冷包和未选热候选检查。 [角色校验](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp) · [IR 反射](../../../../Engine/Shader/Spirv.cpp)

<a id="routing-and-authoring"></a>
### 5. 按可见用途准备并交付实例状态

`StaticDraw` 用冻结有效材质决定颜色角色与 SurfaceAux 路由。仅颜色取用薄膜槽所需 UV 和图像，保留基础 normal 或清漆 normal 原有的几何需求。Depth 与 Shadow 按 MASK 使用实际基色 alpha。SurfaceAux 沿 `OpaqueAuxiliary` 与 MASK 配方取得基底表面，确保 OPAQUE 的覆盖占位与仅颜色纹理均不增加真实 SurfaceAux 上传或依赖。Depth、Shadow、SurfaceAux 及扩展等深色沿用现有的覆盖、实例手性、排序和同深度胜出合同。三路径共用材质和光照，Deferred 的 G1、G3 与 D32 足以给核心资格与后续表面消费者。 [静态几何合同](../../../../Docs/Architecture/Shading.md#geometry) · [材质用途计划](../../../../Engine/Renderer/Draw/StaticDraw.cpp) · [三路径交付规格](specs/static-forward-rendering/spec.md)

OPAQUE 共用颜色材质页时，预深度绑定共享白图，辅助表面把覆盖槽指向自身已读取的表面图。独立阴影 caster 仅在槽已经是白图时复用 OPAQUE 颜色行，MASK 按实际覆盖复用。批次随消费它的 Pass 和实际绑定差异划分，纯颜色批次按各实例材质行解释 alpha，图从对应 Pass 的绑定登记图像身份。路径切换共用同一有序实例块，候选的辅助绑定及间接参数在选路前一同准备。候选成功后才发布，参数字节相同时复用已接受的间接存储。候选失败时，有效计划继续提交本轮 View。 [批次与绑定](../../../../Engine/Renderer/Draw/StaticDraw.cpp) · [图读取](../../../../Engine/Renderer/Paths/Forward.cpp)

安全帧槽编码出有效策略的间接参数后，在驻留计量前释放该槽内大小或设备不匹配的旧缓冲。与有效策略匹配的缓冲由选路事务保活，给候选失败后的回退使用。图读取各批的命令区间，上传覆盖所选参数的完整跨度。 [静态 GPU 驻留合同](../../../specs/static-gpu-residency/spec.md) · [有效策略规划](../../../../Engine/Renderer/Draw/StaticDraw.cpp)

Scene 继续维护类型化覆盖、目标 Primitive 及更新版本。Inspector 可在同一视图分别编辑两端 nm 值、薄膜 IOR、因子和两个槽。Scene 的最终有效材质校验同时覆盖薄膜编辑和其它相关图层的反向激活。提交、清除、撤销、重做、换源与场景 Open 按既有事务走同一规则。v1 只新增可省略字段与命名槽。组合角色沿 `RenderedLayerColors` 提供同一 View 内的薄膜与清漆生产身份，匹配实体代、固定模型及源 Primitive，通过正常颜色接受票据更新。已接受上一个色角色的快照与此刻准备/诊断分开读取。 [Scene 有效材质](../../../../Engine/Scene/SceneMaterial.cpp) · [Inspector](../../../../Editor/Panels/PhysicalInspector.cpp) · [v1 读](../../../../Editor/Session/SceneDocumentRead.cpp) · [v1 写](../../../../Editor/Session/SceneDocumentWrite.cpp) · [View 接受](../../../../Engine/Renderer/View.cpp) · [场景规格](specs/scene-document-persistence/spec.md)

薄膜的四个数值字段可用 Enter 把显示的继承值写成当前实例的显式覆盖。重置仍只清除该字段，由现有历史记录恢复稀疏成员的存在状态。 [Inspector 操作](../../../../Editor/Panels/PhysicalInspector.cpp)

## Risks / Trade-offs

| 风险 | 对应验证 |
|---|---|
| 线性 R/G、独立槽与反向端点可能在同图或保存重开时被合并 | 同源非对称图与独立 UV 的参考数值跨导入、编辑和 GPU 取样对照，固定图像身份 |
| 光程单位、相位、掠射或能量项错误仍可能画出虹彩 | 独立双精度厚度与 LoH 参考，带金属端点、彩色介质和零效果的实际工作色，附近全反射与极值的有限性见证 |
| 视向等效和 DFG 补偿可能改变中间金属度、AO 或清漆调制 | 白炉与定向环境配对，拆分无环境 Physical、已有基底、薄膜和清漆的独立权重，记录近似误差 |
| 通用材质行增长，高槽或组合角色可能只在特定设备、独立表面或未选热包暴露 | 三路径真实冷准备和表面依赖，最重角色设备限制及完整 SourceReload 双代压力，保留一次定位明确的拒绝与恢复 |
| 可选降级或待准备图可能被误报为已受光 | 从固定源与目标 Primitive 的报告追到正常颜色票据，核对失败、独立诊断及有效覆盖再提交 |

## Migration Plan

同一正式构建生成 CPU 消费者和完整 Shader 包，运行时继续由匹配 ABI 和兼容代决定能否发布。既有 v1 直接读取，新增覆盖按相同文档版本的可省略字段写出。读取已带薄膜覆盖的文档需使用认识相应字段的产品。使用 worktree 内冻结的实际验收输入完成 A/B、最终 verify、增量同步和归档。 [独立审查闭环](../../../../AGENTS.md#review-loop) · [开发计划](../../../../Docs/History/Initial.md#current-stage)
