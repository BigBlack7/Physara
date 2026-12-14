# Design

## Context

`GltfScene.cpp` 在处理文件级声明时生成有界摘要。`GltfImport.cpp` 另按已解码材质补充各向异性与薄膜支持，两个局部降级原因随固定材质保留。其余扩展的摘要尚未完整对应所选场景的实际 Primitive。Inspector 已有按目标和票据查询的 `RenderedLayerColors`，覆盖清漆、sheen、各向异性及薄膜。IOR/specular 基底、Unlit 和组合整体需要与这些现有记录共用同一交付口径。 [导入入口](../../../../Engine/Asset/GltfScene.cpp) · [发布前校验](../../../../Engine/Asset/GltfImport.cpp) · [View 事实](../../../../Engine/Renderer/View.hpp) · [Inspector](../../../../Editor/Panels/PhysicalInspector.cpp)

T05 签收基线每种配置交付 117 个产品包，`ForwardMaterial` 行步长 656 B，最重的薄膜联用见证使用 15/32 个片元纹理单元。完整 SourceReload 的双代共驻见证为 225 项、32,268,028 B，限额 32 MiB，每步原生准入最多一项。这些是上一工作包特定产品包和设备的证据。D12-T06 的范围与验收以本 change 的规格为准。 [T05 签收](../2026-11-29-add-iridescence-material-profile/tasks.md#final-verification) · [当前阶段](../../../../Docs/History/Initial.md#d12-t06) · [提案](proposal.md)

## Goals / Non-Goals

- 让固定源、当前有效材质、实际选用角色和已接受画面可以逐项对账。组合结论能追到输入、设备、正式包与提交。
- 沿用现有 C++/Shader 接口、场景 v1、材质表、几何覆盖路径及接受事务。D12 阶段出口限定单样本不透明路径及现有实时光照近似。 [材质合同](../../../../Docs/Architecture/Shading.md#materials) · [路径及准备合同](../../../../Docs/Architecture/Frame.md#plan-readiness)

## Decisions

### 1. 用现有有效材质条件约束组合<a id="material-combinations"></a>

文件级声明继续校验 required 成员，所选 scene 的可达材质另行判断字段、纹理、框架与组合。标准排斥按同一材质的声明判定，包括空对象。清漆的外层顺序、sheen 的底层缩放及薄膜使用的空气至薄膜近似沿已采纳模型。规范禁止的同材质声明必须在 Unlit 的基色分支前识别。可同场使用各自有效的不同材质。 [导入规格](specs/static-gltf-import/spec.md) · [Khronos 清漆及排斥](https://github.com/KhronosGroup/glTF/blob/7cee0fcddd5730e90d488bfb5aa2e52171483dde/extensions/2.0/Khronos/KHR_materials_clearcoat/README.md#exclusions) · [Khronos sheen 叠层](https://github.com/KhronosGroup/glTF/blob/7cee0fcddd5730e90d488bfb5aa2e52171483dde/extensions/2.0/Khronos/KHR_materials_sheen/README.md#sheen) · [Khronos 薄膜与清漆](https://github.com/KhronosGroup/glTF/blob/7cee0fcddd5730e90d488bfb5aa2e52171483dde/extensions/2.0/Khronos/KHR_materials_iridescence/README.md#clearcoat)

下表按当前组合角色收敛。lit 各行均支持有效的每槽 UV0/UV1 与纹理变换，以及标准自发光。包含清漆的行用同一外层求值衰减其基底光照及发射。Unlit 的变换基色和 alpha 继续参加覆盖，PBR 发射字段只属于回退语义。 [材质层合成](../../../../Docs/Architecture/Shading.md#materials) · [有效材质](../../../../Engine/Scene/SceneMaterial.cpp) · [Khronos Unlit](https://github.com/KhronosGroup/glTF/blob/main/extensions/2.0/Khronos/KHR_materials_unlit/README.md#extending-materials) · [Khronos 发射强度](https://github.com/KhronosGroup/glTF/blob/7cee0fcddd5730e90d488bfb5aa2e52171483dde/extensions/2.0/Khronos/KHR_materials_emissive_strength/README.md)

| 有效材质 | 现有颜色家族 | Deferred 的可见表面与颜色 |
|---|---|---|
| 核心 metallic-roughness，无扩展色层 | Core | Core GBuffer 后由 DeferredLighting 求值 |
| IOR、specular 单用或联用，无其他扩展色层 | IorSpecular | SurfaceAux 后由 ForwardExtension 着色 |
| 清漆，可带 IOR/specular 基底 | Clearcoat | SurfaceAux 后由 ForwardExtension 着色 |
| sheen 或 sheen + 清漆，可带 IOR/specular 基底 | Sheen、SheenClearcoat | SurfaceAux 后由 ForwardExtension 着色 |
| 正强度 anisotropy，可带 IOR/specular 基底 | Anisotropy | SurfaceAux 后由 ForwardExtension 着色 |
| 可产生响应的薄膜或薄膜 + 清漆，可带 IOR/specular 基底 | Iridescence、IridescenceClearcoat | SurfaceAux 后由 ForwardExtension 着色 |
| Unlit，可带基色纹理变换 | 现有 Unlit 基色入口 | SurfaceAux 后由现有 Unlit 颜色入口着色 |

产品范围按 T04、T05 已签收的组合处理。清漆声明及相应有效编辑继续选择清漆家族，因子为零时保留声明语义。各向异性用有效强度判断，sheen 用有效颜色因子判断，薄膜用有效因子与厚度来源判断，图像未逐像素分析。源回退先判各向异性，再按留下的响应判薄膜。清漆、薄膜和 optional 各向异性同材质时可省略各向异性后保留薄膜加清漆。保留当前源槽校验，Scene 对编辑、恢复和撤销重做仍以完整有效材质为准，并拒绝非法组合。为合法但范围外的组合增加颜色家族会扩大阶段出口和设备验证矩阵，此设计采用已存在的七个家族。 [T04 导入规格](../2026-11-28-add-anisotropy-material-profile/specs/static-gltf-import/spec.md) · [T05 导入规格](../2026-11-29-add-iridescence-material-profile/specs/static-gltf-import/spec.md) · [现有路由](../../../../Engine/Renderer/Draw/StaticDraw.cpp)

### 2. 在已有所有者发布能力事实<a id="capability-owners"></a>

Asset 在所选场景的引用和静态几何校验完成后发布固定版本的源材质事实。复用已有字段、材质索引及降级枚举。需要分辨缺省显式声明或部分图层省略时，只增加现有字段无法恢复的标记或原因。关联 Primitive 时使用固定模型自身的索引，多个 Primitive 共用源材质时共用源记录。有界摘要保留为概览，所选材质的事实须可直接查询。未选 scene 已知声明只参与文件级信息，未知 required 仍由文件级入口拒绝。 [Asset 数据](../../../../Engine/Asset/ModelAsset.hpp) · [glTF 导入入口](../../../../Engine/Asset/GltfImport.cpp)

Scene 继续拥有继承与稀疏覆盖的合成结果。Renderer 从已通过准备的 Draw 或明确拒绝的当前请求取得角色和原因，沿 `RenderedScene`、`RenderedLayerColors` 与 View 接受口径保存当前需要的组合记录。沿用实际 Draw 的目标键，记录匹配的实体代、固定模型及源槽，角色摘要按共用程序复用。一个混层 Draw 的 IOR/specular 基底与上层引用同一实际颜色身份。记录随现有 View 票据及 Draw 上限保有，依实际 Draw 集取得，UI 查询时沿用现有只读路径。对当前画面未参绘的目标显示本轮未参与，若已有合法保留的先前快照，显示其原票据。 [冻结 Draw 身份](../../../../Engine/Renderer/Paths/Forward.cpp) · [View 接受记录](../../../../Engine/Renderer/View.cpp) · [编辑器规格](specs/editor-domain-edits/spec.md)

Inspector 从固定源、当前实例与本 View 的准备及接受事实读状态，所需颜色实际就绪后仍需匹配正常提交才能确认颜色。安全 UI、阴影及表面诊断、离屏 View 或旧场景的结果保有各自身份。Renderer 面板在现有 Shader 状态及路径项附近展示组合目录的范围、当前可用性和缺失原因。界面若只使用扩展名集合或 Shader 文件存在性，会掩盖按材质降级和实际设备拒绝，这两种信息只作为来源的一部分。 [编辑面板](../../../../Editor/Panels/PhysicalInspector.cpp) · [Renderer 面板](../../../../Editor/Panels/Workspace.cpp) · [诊断合同](../../../../Docs/Architecture/Lifetime.md#diagnostics)

固定源的旧 specular-glossiness 使用现有声明标记定位核心回退。各槽仍执行导入校验，变换活动状态按保留层的源因子和槽配方汇总。发射槽与发射强度报告共用源颜色及强度判断，任一活动槽的变换可确认整体变换能力。正常颜色计划为实际跳过的可见实例保存紧凑原因及同样的源槽键，与参绘记录一起冻结。裁剪、阴影及仅表面准备各沿自己的范围。Inspector 以当前 View 的请求路径及原因码显示等待或拒绝，并保留实际显示的测试图身份。有效路径继续出图时，从匹配的正常计划独立读取目标的跳过项及实际路径和票据。既有 Frame status 菜单继续使用该 View 的整帧摘要。

源报告对保留变换的槽逐项核对实际采样通道、源因子及所属层是否活动。例如 AO 零强度只产生常量 1，镜面零强度只产生零权重。核心金属粗糙度的两个通道各自拥有因子，MASK 基色还可能通过 alpha 产生覆盖。薄膜的相同厚度端点产生常量，法线的 scale 为零时 Z 仍由采样决定。报告依据源字段能确定的贡献汇总，保留槽沿同一导入校验取得 UV 与资源。Inspector 从已接受场景取得诊断名称和票据，从阴影设置取得关闭原因，从不透明路径准备状态取得普通受光的失败原因。三种信息可同时存在，目标颜色仍由该 View 的正常帧回执确认。

只依赖 A 的变换从同一固定模型的纹理引用读取图像已解码的源通道元数据。缺源 A 时，黑色 MASK 的覆盖取样、镜面强度或 sheen 粗糙度取得的 A 恒为 1。仍可生效的 RGB 贡献按原槽归属参与汇总，报告无需读取像素。Runtime 开始准备每路 View 时开启该路的报告轮次，普通受光准备实际报告后，Inspector 和 View Settings 才显示其原因。诊断票据、普通颜色历史和候选拒绝缓存分别保持原身份。

### 3. 用同一目录执行冷准备和代发布<a id="program-catalog"></a>

以 `ProductPrograms()`、构建产品包和 `StaticForward` 生成接口对账。七组扩展色家族各 12 角色，全灯/Froxel、Direct/Physical 无 IBL/Physical 有 IBL、有无阴影组合后共 84 个扩展包，含其它入口及 UI 的基线为 117 个。Deferred 扩展复用 Forward+ 的 Froxel 颜色家族，材质参数、贴图和纹理变换走数据。实际受限资源以阶段反射、原生布局及使用的 texture/sampler 对为准，同时核对 UBO、SSBO 和所用合计限额。包数、原生 Pipeline 数和原生准备工作各有不同口径，复用现有统计分别记录。 [产品目录](../../../../Engine/Shader/ProductVariants.cpp) · [接口 schema](../../../../Engine/Shader/Interface/StaticForward.json) · [绑定限额](../../../../RHI/OpenGL/BindingPlan.cpp)

沿用 `CheckCandidatePackages` 和分步 `AdvanceCandidateAdmission`。当前跨帧绑定预检从 sheen 家族起步，候选中变化的 IOR/specular 和清漆角色一并纳入相同的扩展绑定检查。可复用结果须匹配设备、角色、包和布局。当前冻结需求的 Pipeline、绑定、材质/几何/光照和图资源按原入口准备。目录内其他角色的绑定预检与实际渲染计划就绪分别记录。全目录预建每种栅格 Pipeline 会占用当前用不到的对象与额度，实际 Pipeline 继续按请求准备。匹配正常图接受后才确认 View 的组合颜色，候选失败直接沿现有回收、限额及旧代提交规则。 [启动与候选准备](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp) · [绑定配方](../../../../Engine/Renderer/Materials/StaticGpu.cpp) · [Shader 规格](specs/shader-generation-reload/spec.md)

冷包与候选使用同一活动反射检查，扩展色家族按所需属性和阶段间插值准入。镜面强度图与镜面色图分别核对最终 IR 中图像和 sampler 的配对，配对名称供活动资源检查与配对判断共用。原生阶段继续计算实际限额，使用合法镜面配对的限额反例与 CPU 接口反例分别取证。

### 4. 用同一冻结场景证明叠层和遮挡<a id="layer-coverage"></a>

在 `build/d12-t06/` 制作可重建的多材质小场景，作为不同角色的同场见证。使用原生产品场景链，沿 D11-T05 读回入口登记输入摘要、正式包、设备/驱动、采样数、分辨率、曝光、阴影、环境、实际路径与接受票据。合格样点包含清漆下 sheen 与发射、清漆下薄膜、用于 IBL 的各向异性、独立基底及 Unlit。用同一图和固定参数运行 Direct、无逐灯贡献的 Physical 环境组及使用实际影图的 Physical 组。用关闭环境或单项因子、旋转各向异性方向、调整薄膜厚度等配对变化证明相应响应存在。单项波瓣边界保留 T01 至 T05 的可追溯签收证据。 [现有画质基准](../../../../Docs/Performance/PathComparisons.md#quality) · [两种薄膜颜色与实际表面证据](../2026-11-29-add-iridescence-material-profile/tasks.md#final-verification)

同场用扩展和核心遮挡交叉关系、变换 UV1 的 MASK 孔洞、Unlit 与稳定等深样点，校对正常接受的预曝光 RGBA16F、配对主 Reverse-Z D32、实际影图和 Deferred 最终 G1/G3 标样。冻结同几何的覆盖、D32 和配对影图以逐位一致为判据，辅助胜出位置的 G3 资格及颜色须与胜出者一致。已有匹配运算的扩展见证用相同 HDR 数据判据。核心连续区沿 D11 基准，根据冻结输入在采集前登记可复算的量化界，分别使用无阴影的 `2^-12 + 0.01 × |Forward|` 或现有阴影/环境的 `2^-11 + 0.025 × |Forward|` 适用见证。边缘按配对深度、覆盖和局部阴影对照单列，保留异常点位及原因。截屏只作参考图，判定使用原始读回。 [三路径规格](specs/view-preparation/spec.md) · [参考判据](../../../../Docs/Performance/PathComparisons.md#quality)

用一个同源双实例的合法稀疏编辑改变有效材质，再撤销或重做，并核对相应正常票据及 `compatiblePredecessor`。同一场景补一次候选失败继续提交旧代的回放，可同时核对历史匹配、选中面板及恢复后的代身份。当前 None/FXAA 回归以已接受历史资格为准。阶段出口能力表随实际组合证据交付，用户入口在现有构建说明关联签收结果。 [静态内容合同](../../../../Docs/Architecture/Scene.md#static-content) · [历史提交合同](../../../../Docs/Architecture/Lifetime.md#history-commit) · [构建说明](../../../../Docs/Architecture/Scene.md#asset-types)

## Risks / Trade-offs

- 文件级概览丢失同模型材质差异 → 用一份双 scene 源的已校验、局部省略和未用声明互为对照，并核对失败重导入仍指向原固定版本。
- 同一共享光照错误会在三条路径内同时出现 → 保留单项签收的独立数值结果，组合见证加入实际发射衰减和缺层对照，并用解析几何对账遮挡及深度。
- 变化但当前未选的颜色包可能通过 CPU 检查后在设备拒绝 → 同一预算检查其绑定并记录角色原因。当前色输出的完成和失败候选分别保有票据。
- 候选双代高水位接近 CPU 包限额 → 运行真实 SourceReload 同时保留两代，核对固定容量和费用。容量调整仅在实际证明当前组合集无法在原有有界额度交付时评估，按测得峰值说明依据。
- 调整 Draw 归属或准备时机可能触及 T05 的 SurfaceAux 拒绝回退、间接合批或安全槽驻留 → 对照签收决策，只复跑实际改变的所有权或绑定合同。 [T05 整改与签收](../2026-11-29-add-iridescence-material-profile/tasks.md#final-verification)

## Migration Plan

现有 v1 场景与只读 glTF/GLB 继续通过同一导入、固定与实例恢复入口。按正常构建部署成套程序和包。新代有任一必须检查失败时使用已接受且兼容的旧代，修复后走新的候选发布。验收记录注明实际设备、配置、覆盖及局限，和同源图像、许可与输入身份一并留在 change。 [构建及部署](../../../../Docs/Build.md#shader-build) · [发布与退休](../../../../Docs/Architecture/Frame.md#plan-readiness)
