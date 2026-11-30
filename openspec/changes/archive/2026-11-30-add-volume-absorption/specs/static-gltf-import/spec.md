# Spec Delta

## ADDED Requirements

### Requirement: Import the standard volume inputs with a supported transmission dependency

兼容静态 glTF/GLB 材质 SHALL 保留通过源校验的 `KHR_materials_volume` 声明、mesh 空间的 `thicknessFactor`、线性 `attenuationColor`、世界空间的 `attenuationDistance` 和可选 `thicknessTexture`。缺省分别为 0、白色和无穷距离。显式厚度 SHALL 非负且有限，颜色为三个有限 [0,1] 分量，显式距离 SHALL 为严格正且可交付的有限数值。显式零距离或源 JSON null SHALL 触发字段错误，正长度不能在转换后变成零。

厚度纹理 SHALL 从线性 G 采样，同一图片可独立提供 sRGB 槽和该线性槽。保留的槽 SHALL 验证有效 UV0/UV1、sampler、纹理变换及固定源图像依赖，包含零厚度或零透射的合法声明。缺省贴图乘数为 1。源图像单独换代 SHALL 按现有依赖规则产生新固定版本。

可达材质的非法字段或同材质声明 Unlit、旧 specular-glossiness 的标准排斥 SHALL 拒绝候选并定位到固定材质，包含零效果声明。本 profile SHALL 使用同一材质保留的 `KHR_materials_transmission` 满足依赖，沿其已支持的 lit OPAQUE/MASK 与核心或 IOR/specular 组合。已保留透射但零透射、零厚度或可静态确定无介质份额的 volume 可报告无活动效果。无可用透射依赖或活动组合超出范围时，required volume SHALL 拒绝候选。optional volume SHALL 仅在有可用回退时省略其体积响应及专用槽依赖，按材质报告原因。其它 required 扩展继续适用既定校验。

#### Scenario: Retain fixed source inputs with independent linear thickness

- **WHEN** 可达的标准体积 glTF/GLB 闭合网格共用一张区分 RGB 通道的图像作为 sRGB 基色和线性厚度，厚度使用 UV1 及有效变换，随后只更换外部图像
- **THEN** 体积材质保有源值和两份用途各自的采样身份，依赖重新发布后新版本可见，仍被固定的版本继续指向原图像。保留槽指向不可用的有效 UV 时导入定位到对应 Primitive

#### Scenario: Distinguish default and invalid lengths

- **WHEN** 源分别省略衰减距离、使用显式零距离或保留零厚度的合法纹理声明
- **THEN** 缺省为无限，零距离被拒绝，零厚度声明和保留槽各通过自身校验后报告无活动效果

#### Scenario: Resolve missing supported transmission and forbidden declarations

- **WHEN** 可达材质在 volume 的 required 和 optional 对照中失去可用透射依赖，另有默认因子的 Volume 与 Unlit 同材质声明
- **THEN** required 候选定位失败，optional 有可用回退时只保留合法响应和实际依赖并报告省略。排斥输入即使 optional 仍拒绝，先前固定版本保持可用

## MODIFIED Requirements

### Requirement: Report extension support and valid core fallback

模型 SHALL 公布足以定位的支持报告。在全文件声明中，任何当前未支持的 `extensionsRequired` 成员 SHALL 拒绝。当前 CPU 支持 `KHR_lights_punctual`、`KHR_materials_unlit`、`KHR_materials_emissive_strength`、`KHR_texture_transform`、`KHR_materials_ior`、`KHR_materials_specular`、`KHR_materials_clearcoat`、`KHR_materials_sheen` 、`KHR_materials_anisotropy`、`KHR_materials_iridescence`、`KHR_materials_transmission` 和 `KHR_materials_volume` 在本规格中的标准描述。其它 optional 扩展有完整可用的核心回退时 SHALL 沿该回退导入并报告降级，缺少选定场景必需的可用核心数据时 SHALL 报告不支持。对于所选静态场景，anisotropy、iridescence、transmission 和 volume 的 CPU 支持 SHALL 按实际通过校验的材质与组合报告。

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
