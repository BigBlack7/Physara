# Spec Delta

## MODIFIED Requirements

### Requirement: Report extension support and valid core fallback

模型 SHALL 公布足以定位的支持报告。在全文件声明中，任何当前未支持的 `extensionsRequired` 成员 SHALL 拒绝。当前 CPU 支持 `KHR_lights_punctual`、`KHR_materials_unlit`、`KHR_materials_emissive_strength`、`KHR_texture_transform`、`KHR_materials_ior`、`KHR_materials_specular`、`KHR_materials_clearcoat`、`KHR_materials_sheen` 、`KHR_materials_anisotropy`、`KHR_materials_iridescence` 和 `KHR_materials_transmission` 在本规格中的标准描述。其它 optional 扩展有完整可用的核心回退时 SHALL 沿该回退导入并报告降级，缺少选定场景必需的可用核心数据时 SHALL 报告不支持。对于所选静态场景，anisotropy、iridescence 和 transmission 的 CPU 支持 SHALL 按实际通过校验的材质与组合报告。

对所选静态场景的可达 Primitive，支持报告 SHALL 区分文件声明、该固定源材质已通过的 CPU 组合、已保留但无活动响应的输入、以及实际省略的扩展和原因。只在未选场景使用的已知声明 SHALL 仅报告声明信息。同一模型的材质分别给出结果，部分材质中的扩展可用时，其他材质的同名省略 SHALL 仍有可定位的结论。当前请求失败时，先前固定版本的报告 SHALL 与该版本的数据一同保留。

可用核心回退的 optional `KHR_materials_pbrSpecularGlossiness` SHALL 在声明它的固定材质上报告省略和回退。若有保留槽声明 `KHR_texture_transform`，且这些槽对应的层按源因子均无活动响应，固定源 SHALL 保留该声明、校验所保留的槽并报告无活动效果。任一声明变换的槽参与源材质的有效配方时，该变换能力 SHALL 报告已通过 CPU 校验。

发射槽的变换活动性 SHALL 与标准发射强度报告采用同一源条件。发射颜色全零或强度为零时，此槽保留已校验变换并报告无活动效果。同材质中其它活动槽的变换仍能确认整体变换能力。

活动性 SHALL 依据已验证的源字段及各槽对材质通道的贡献汇总。零 AO 强度或零镜面强度 SHALL 使对应槽的变换无活动效果。源因子使采样通道恒定或所属层无活动响应时，保留槽和变换的校验仍适用。

当槽的活动响应只依赖源图 A 通道，SHALL 以已解码的源通道元数据判定该变换是否可改变采样结果。缺少源 A 时采用固定值 1，变换报告无活动效果。同槽或同材质上可独立生效的 RGB 贡献仍能确认变换能力。槽引用和有效 UV 继续校验。

#### Scenario: Reject a required extension outside the current profile
- **WHEN** 文件声明当前未支持的 required 扩展，即使存在核心字段或它只关联另一个 scene
- **THEN** 拒绝加载并列出该扩展，模型未发布

#### Scenario: Allow only an available optional fallback
- **WHEN** 未支持的 optional 扩展出现于带有效核心回退的输入，或出现在没有可用核心数据的活动内容
- **THEN** 前者发布核心结果并报告扩展降级，后者给出定位明确的未支持结果

#### Scenario: Report required IOR and specular as CPU capabilities
- **WHEN** 合法文件在 extensionsUsed 和 extensionsRequired 中声明 IOR 与 specular，所选静态内容通过字段与引用校验
- **THEN** 模型可发布对应 CPU 材质数据，报告标明两个扩展的 CPU 支持，Renderer 和编辑器仍按实际帧的就绪结果报告受光状态

#### Scenario: Report required clearcoat after CPU validation
- **WHEN** 文件的 extensionsUsed 和 extensionsRequired 声明 clearcoat，且活动的标准材质通过字段、纹理及切线校验
- **THEN** 模型公布清漆的 CPU 支持。面板按实际覆盖模式、颜色准备和已接受帧报告受光状态

#### Scenario: Report validated sheen as a CPU capability

- **WHEN** 合法文件在 extensionsUsed 和 extensionsRequired 中声明 sheen，活动内容通过对应的材质和静态几何校验
- **THEN** CPU 发布对应 sheen 数据与支持报告。受光准备和已接受颜色状态由 Renderer 和 Editor 按实际交付另行确认

#### Scenario: Report validated iridescence as a CPU capability

- **WHEN** 所选场景包含合法通过字段、引用和组合校验的 required 薄膜材质
- **THEN** CPU 发布对应固定材质和实际支持说明。受光状态仍由实际颜色准备与接受票据决定

#### Scenario: Report selected-scene support per fixed source material

- **WHEN** 同一文件含两个场景，所选场景包含两种可达材质，其中一种通过完整各向异性校验，另一种因清漆已使用而省略 optional 各向异性，另有扩展只用于未选场景
- **THEN** 对前两种固定材质分别报告通过的组合和实际省略原因，未选场景的扩展只显示为已声明。重新导入时若组合校验失败，已有固定版本及其报告保持可读

#### Scenario: Distinguish core fallback and inactive transforms on neighbouring primitives

- **WHEN** 同一模型的相邻 Primitive 分别使用带 optional 旧 specular-glossiness 的核心回退、普通核心材质以及仅清漆槽带变换的零强度清漆材质
- **THEN** 只有第一个 Primitive 能查得旧扩展的省略，第三个可查得已校验槽的变换及无活动效果。源清漆因子变为正值且通过同一槽校验时，该材质的变换状态更新为已通过 CPU 校验

#### Scenario: Report transforms on emission slots using the source emission response

- **WHEN** 两个合法材质的发射槽保留 UV1 变换及相同非零发射颜色，其中一个源发射强度为零，另一个为正
- **THEN** 仅声明发射变换时，两者分别报告无活动效果与通过 CPU 校验。如果零发射材质另有活动基色变换，整体变换能力报告为通过校验。即使发射强度为零，缺少保留槽要求的 UV1 仍应拒绝导入

#### Scenario: Report transforms on occlusion and specular strength slots using their factors

- **WHEN** 同一固定模型分别具有 AO 强度为零和为正、镜面强度为零和为正的四个合法材质，且各材质仅在对照槽保留同样的 UV1 变换
- **THEN** 两个零值槽均报告无活动效果，两个正值槽均报告已通过 CPU 校验。零强度的槽仍保留变换，缺少所需 UV1 的源模型须定位到实际 Primitive 并拒绝导入

#### Scenario: Distinguish alpha-only responses on RGB and RGBA source images

- **WHEN** 黑色 MASK 基色、镜面强度和 sheen 粗糙度分别使用一对保留同样 UV1 变换的 RGB 与 RGBA 源图，且各材质的源因子允许相应的 A 通道影响结果
- **THEN** 三个采样固定 A 值的槽报告无活动效果，三个具有源 A 通道的槽报告已通过 CPU 校验。任一活动 RGB 变换仍能确认整体支持，缺少该材质的保留槽所需 UV1 时仍拒绝导入

#### Scenario: Report thin transmission support for the pinned material

- **WHEN** 可达材质包含通过验证的 required transmission、保留的无活动透射声明及有可用回退的 optional 组合，各自可从所选源 Primitive 查询
- **THEN** 按实际源材质分别显示 CPU 支持、无活动效果及定位明确的省略。仅声明而未被所选场景使用的已知扩展保持声明信息，实际 Refractive 颜色由匹配的 View 接受状态表达

### Requirement: Resolve the finite opaque material combinations at import

对所选静态场景可达且使用非折射配方的 OPAQUE 和 MASK 材质，导入 SHALL 按下列范围保留合法标准参数、声明及有效纹理槽。每个可达 Primitive 仍 SHALL 满足其实际槽和切线空间前提。

| 材质基底 | 同一材质支持的其他活动层 |
|---|---|
| Lit metallic-roughness 核心，或包含 IOR、specular 任一个或两者的同一基底 | 无叠层、clearcoat、sheen、sheen + clearcoat、anisotropy、iridescence、iridescence + clearcoat 中的一项 |
| Unlit | 标准基色及覆盖，保留可用基色槽的纹理变换 |

受支持的 lit 组合 SHALL 保留各实际槽的 `KHR_texture_transform` 和标准发射输入，包括 `KHR_materials_emissive_strength`。Unlit SHALL 按基色、alpha 和双面合同着色，忽略回退用的受光和发射贡献。同一活动材质同时声明 IOR、specular、clearcoat、sheen、anisotropy 或 iridescence 中任一项与 unlit 或旧 specular-glossiness 时，导入 SHALL 定位材质及排斥项并拒绝候选。该规则按声明判断，覆盖缺省值及零因子的扩展对象。不同材质各自通过组合校验后 SHALL 能在同一场景并存。

正强度 anisotropy 与清漆声明或非零 sheen 因子联用时，按已采纳的各向异性范围处理。薄膜 SHALL 根据可产生的非零响应及此前留下的 anisotropy 和 sheen 判定兼容性。超出该产品范围的扩展若列为 required，SHALL 导致该材质的候选失败。若该扩展为 optional 且其余响应可用，SHALL 省略该项及其专用图像依赖，保留可用材质和明确原因。在清漆声明保留、各向异性省略的输入中，允许与清漆联用的薄膜 SHALL 仍可通过其自身校验。可用的零效果声明 SHALL 遵循各扩展现有的字段和槽校验。全文件 required 声明继续由导入入口判定，活动透射适用薄壁输入要求的有限范围。普通 BLEND 继续适用其现有合同。

#### Scenario: Preserve supported layers and per-slot data in distinct opaque materials

- **WHEN** 所选静态场景含合法的 IOR/specular 加清漆与 sheen、同基底薄膜加清漆，以及另一材质的各向异性与变换后的纹理，并含独立的基色纹理变换 Unlit 材质
- **THEN** 各材质通过自己的字段和几何校验，保留实际组合、槽语义和有效 UV。合法同场材质各自有固定源支持记录

#### Scenario: Reject a standard exclusion at the material even with a default factor

- **WHEN** 一个可达材质同用 Unlit 与缺省清漆声明，清漆只列为 optional，另有一例旧 specular-glossiness 同用薄膜
- **THEN** 两个候选均在相应材质给出排斥原因，并保留已固定的旧版本

#### Scenario: Preserve only the legal layers when an optional combination is outside the product profile

- **WHEN** 同一可达材质要求非零薄膜、正强度各向异性和清漆，其中各向异性分别列为 optional 和 required，另有活动 sheen 与薄膜的冲突标样
- **THEN** optional 各向异性被省略并明确报告，清漆与薄膜的合法剩余组合继续可用。required 各向异性导致候选失败。对第二组，optional 薄膜可报告降级后保留 sheen，required 薄膜报告材质和组合并拒绝。未达到活动条件的薄膜或各向异性按各自的源槽合同保留

## ADDED Requirements

### Requirement: Import the standard thin transmission inputs

兼容静态 lit glTF/GLB SHALL 保存 `KHR_materials_transmission` 的声明、有限 FP32 `transmissionFactor`（[0,1]，缺省为 0）及可选 `transmissionTexture`。纹理 SHALL 按线性 R 取样，沿用有效 UV0/UV1、sampler、每槽 `KHR_texture_transform` 及固定源图像依赖。同一图像可同时作为此线性槽和 sRGB 槽。缺省纹理乘数为 1。保留的槽即使因子为零也 SHALL 校验源引用与所需 UV。基底 IOR 可以缺省，沿现有标准 IOR/specular 输入和默认值 1.5。

可达材质的非法字段，或与 Unlit、旧 specular-glossiness 同一材质的标准排斥，SHALL 定位到候选源并拒绝，排斥覆盖零值声明。活动薄壁 profile SHALL 支持核心或 IOR/specular 基底的 lit OPAQUE/MASK。源因子为零，或金属因子为 1 且无金属度采样时，透射 SHALL 可报告为无活动效果。需同时求值 BLEND 或既有组合解析后仍活动的清漆、sheen、anisotropy、iridescence 时，required 透射 SHALL 拒绝候选。optional 透射在剩余响应可用时 SHALL 省略本层及其专用槽，保留剩余响应及固定材质定位原因，缺少可用回退时 SHALL 报告不支持。其它扩展继续按各自文件声明和产品范围判定。

#### Scenario: Preserve a linear transmission slot and its source identity

- **WHEN** 选定 glTF/GLB 的可达材质使用缺省 IOR、带有效 UV1 变换的透射槽，图像 RGB 通道不同且也用作基色，随后只替换该外部图像
- **THEN** 活动透射保存各槽独立的颜色域、采样器和变换。新图像进入新固定版本，旧版本继续可读。无纹理或无因子的配方各采用其标准缺省值

#### Scenario: Validate inactive declarations and diagnose a limited combination

- **WHEN** 同一测试输入含零因子但槽所需 UV 缺失、与 Unlit 联用的缺省声明，以及分别为 required 和 optional 的活动透射与 BLEND 或保留 D12 活动层
- **THEN** 非法字段、缺失 UV 和标准排斥有可定位的失败。活动冲突在 required 候选失败，optional 候选在有可用回退时只省略透射及其专用图像依赖。合法无活动对照保存已校验字段和槽。未发布任何失败候选的部分数据
