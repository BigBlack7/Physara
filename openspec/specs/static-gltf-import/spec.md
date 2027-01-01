# static-gltf-import Specification

## Purpose

规定 Physara 静态模型导入支持的 glTF 2.0 / GLB 输入、校验和数据语义，使后续 Scene、材质和几何准备可消费完整、可固定版本、可定位失败的只读 CPU 模型记录。

## Requirements

### Requirement: Resolve glTF and GLB sources within the model resource root

模型导入 SHALL 读取项目资源根下 `Assets/Models` 中的 glTF 2.0 文档或 GLB 2 容器。容器和版本 SHALL 在消费其内容前校验。所选 scene 使用的 buffer 和图像 SHALL 支持合法 GLB BIN、图像 bufferView、标准 base64 data URI 和相对文件引用。外部 URI 从声明它的模型目录解析，经规范化和实际打开对象验证后 SHALL 位于允许的 `Assets/Models` 范围内。输入大小、声明范围、累计依赖和解码结果 SHALL 受预算约束。越界、缺失或不支持的输入 SHALL 返回可定位的有界原因。

#### Scenario: Read the same static content from external and embedded sources
- **WHEN** 等价的合法模型分别以相对文件、data URI 或 GLB BIN 和图像 bufferView 提供所需字节
- **THEN** 输入从模型自身的位置及容器解析，得到等价的已验证几何和图像内容

#### Scenario: Reject a disallowed external reference
- **WHEN** 所选模型的有效依赖指定绝对／远程 URI，或实际文件因路径规范化或重解析落在允许范围外
- **THEN** 导入失败，诊断指向相应 buffer 或图像引用，外部正文不进入解码

#### Scenario: Reject an invalid container or excessive dependency
- **WHEN** GLB 的有效块序列、长度或声明范围无法验证，或导入所需字节超过配置
- **THEN** 返回对应容器或预算错误，模型不获得有效记录

### Requirement: Select and validate the static scene being imported

导入 SHALL 支持显式选择合法源 scene，未提供时使用有效默认 scene，再用无默认时唯一已声明的 scene。无可选 scene 或多 scene 无默认时 SHALL 给出可操作原因。所选层级 SHALL 保留源根、节点身份、父子次序、局部 TRS 或可表达为 TRS 的矩阵、负缩放及源 Primitive 槽。非法引用、环、重复父级或无效局部变换 SHALL 拒绝。所选 scene 实际绑定 Skin 或具有 Morph target 的节点 SHALL 拒绝，即使当前权重为零。其它 scene 有合法但未使用的变形数据 SHALL 不阻止静态场景。存在动画时 SHALL 交付源节点初始变换并报告不播放动画。

#### Scenario: Retain the selected source scene and transforms
- **WHEN** 调用方指定有效 scene 或采用确定的默认／唯一 scene，且其层级含负缩放
- **THEN** 结果保留该 scene 的源编号、层级、局部变换及 mesh/Primitive 关联，源几何绕序不随实例变换改写

#### Scenario: Keep unused deformation outside the selected static scene
- **WHEN** 所选 scene 合法且静态，另一 scene 含合法的 Skin 或 Morph，文档还含动画曲线
- **THEN** 所选 scene 成功导入并保留初始变换，支持报告说明动画不播放

#### Scenario: Reject unsupported deformation or invalid hierarchy on the selected path
- **WHEN** 选择的节点实际绑定 Skin、使用带 Morph target 的 mesh，或其层级含非法引用、环或多父
- **THEN** 导入报告对应源节点与原因，未交付部分层级

### Requirement: Decode only validated geometry accessor ranges and values

导入 SHALL 按有效 bufferView 和 accessor offset、stride、元素类型及 count 取得数据。同一 bufferView 被所选几何的不同顶点 accessor 共用时，SHALL 声明 `byteStride`。同一源 accessor 可在多个 Primitive 中复用。计算范围、元数和字节大小 SHALL 在读取、分配或窄化前校验，读取不得越过声明及实际可用字节。对稀疏 accessor，基底缺席时使用标准零基底，校验索引类型、范围及严格递增顺序，叠加后保持元素和 normalized 语义。被消费的核心顶点属性须满足各自的类型、数量和数值约束，索引 SHALL 为合法无符号标量且小于顶点数。供下游使用的局部 bounds SHALL 对应实际解码几何。

#### Scenario: Combine interleaving, normalization, and sparse replacement
- **WHEN** 核心材质用到带 offset 和 stride 的 UV，其中整数 normalized 数据含合法 sparse 替换，另有有效的无基底 sparse 数据
- **THEN** 读取结果反映标准归一化、零初值和稀疏覆盖，未覆盖元素保持原值

#### Scenario: Reject invalid accessor spans or vertex indices
- **WHEN** accessor 的类型、对齐、stride 或范围不合法，包括不同顶点 accessor 共用未声明 `byteStride` 的 bufferView，或显式索引超过该 Primitive 的顶点范围
- **THEN** 模型失败并指出对应的 bufferView、accessor 或 Primitive，坏数据不进入拓扑转换

#### Scenario: Reject incorrectly ordered sparse indices
- **WHEN** sparse 索引块的字节范围合法，但包含重复、逆序或越界的索引
- **THEN** 在应用替换和发布前拒绝该 accessor

### Requirement: Deliver canonical triangles and a valid tangent frame when needed

静态 Primitive SHALL 支持 `TRIANGLES`、`TRIANGLE_STRIP` 和 `TRIANGLE_FAN`，交付保持源绕序的三角形索引。无索引时按源顶点顺序建立索引。退化面 SHALL 从有效索引移除，完全退化的 Primitive 保留源槽作空表面。点和线拓扑 SHALL 明确报告不支持。缺少 `NORMAL` 时 SHALL 从有面积的三角形生成逐面法线并忽略源 `TANGENT`。需法线纹理且缺少可用切线时 SHALL 由有效采样 UV 集生成正确的面角点切线。当共享顶点的角点切线或 handedness 不同，SHALL 拆分顶点并重建索引。源合法切线的 `w` SHALL 保留。实际使用的 UV 集缺失、超出 UV0/UV1 或不能形成所需切线空间时，SHALL 报告具体 Primitive 和纹理槽。

#### Scenario: Preserve triangle winding through topology conversion
- **WHEN** 合法的有索引三角带和无索引三角扇带有可区分正反面的顶点布局
- **THEN** 导入结果的三角形索引及绕序符合各自拓扑，对空面积面不生成伪法线

#### Scenario: Generate flat normals despite a source tangent
- **WHEN** 两个不共面的相邻三角形没有 NORMAL，但源提供 TANGENT
- **THEN** 每面输出独立法线，源切线不进入结果；需要法线贴图时由生成的法线重新取得切线框架

#### Scenario: Split shared corners with different tangent frames
- **WHEN** 同一源索引连接镜像 UV 侧的两个面，法线贴图使用 UV1 且缺少源切线
- **THEN** 相异角点有分离的顶点索引和正确 handedness，连续属性随拆分保留

#### Scenario: Report incompatible topology or a missing active UV set
- **WHEN** 所选 Primitive 使用点／线，或其有效纹理槽需要不存在的 UV 集
- **THEN** 返回对应的拓扑或纹理引用诊断，未用零 UV 或任意切线代替

### Requirement: Preserve standard material, image and sampler semantics

核心 metallic-roughness 材质 SHALL 保留标准因子、缺省、纹理引用、`alphaMode`／`alphaCutoff` 与 `doubleSided`。首版图像 SHALL 由每样本至多 8 位的标准 PNG 或 8 位 JPEG 交付 RGBA8，保留有效格式和级数。图像、纹理、sampler 和材质槽 SHALL 分别表达作用，允许同一只读图像供 sRGB 颜色和线性数据两种用途。baseColor/emissive 为 sRGB 颜色，normal/occlusion/metallic-roughness 为线性数据，粗糙度取 G、金属度取 B、遮蔽取 R。纹理 UV 集、变换和 sampler SHALL 保留于各自引用。实际使用的图像、MIME、纹理或 sampler 非法或不在支持范围时 SHALL 报告对应位置。

#### Scenario: Interpret the same model image with two texture uses
- **WHEN** 同一图像被 baseColor 和线性数据槽引用，并有不同 sampler 或 UV 设置
- **THEN** 两槽引用同版像素并保留各自用途、通道和 sampler，变换与 UV 集不被合并

#### Scenario: Retain material defaults and defined texture transforms
- **WHEN** 一个 Primitive 未指定材质，另一个使用核心材质和有效的 KHR_texture_transform
- **THEN** 前者具有标准缺省，后者保留其显式因子和 alpha/双面语义，按每槽的有效 UV 集和变换交付

### Requirement: Retain usable camera and punctual light descriptors

所选 scene 的 perspective 和 orthographic 相机 SHALL 保留 glTF 投影参数，区分缺省与显式值。透视 FOV、近远面与 aspectRatio、正交 magnification 和有限裁剪区间 SHALL 符合项目投影 profile。所选 `KHR_lights_punctual` 灯 SHALL 保留节点引用、方向／点／聚光类型、线性颜色、原标准强度单位、可选 range 和锥角。缺省 range 表示无距离截断，显式 range 和角度须合法。非法或超 profile 的参数 SHALL 返回相应诊断。

#### Scenario: Preserve projection optionals and light units
- **WHEN** 合法场景含未给远面的透视相机、有限正交相机及方向和局部灯
- **THEN** 记录保留可选值与实参，方向灯为 lux，点／聚光灯为 candela，未指定 range 保持无限范围语义

#### Scenario: Distinguish explicit invalid values from omission
- **WHEN** 透视 zfar 或局部灯 range 显式为零，或者正交 magnification 超出本项目 profile
- **THEN** 诊断对准相机或灯字段，显式值未被重新解释成缺省

### Requirement: Report extension support and valid core fallback

模型 SHALL 公布足以定位的支持报告。在全文件声明中，任何当前未支持的 `extensionsRequired` 成员 SHALL 拒绝。当前 CPU 支持 `KHR_lights_punctual`、`KHR_materials_unlit`、`KHR_materials_emissive_strength`、`KHR_texture_transform`、`KHR_materials_ior`、`KHR_materials_specular`、`KHR_materials_clearcoat`、`KHR_materials_sheen` 、`KHR_materials_anisotropy`、`KHR_materials_iridescence`、`KHR_materials_transmission`、`KHR_materials_volume` 和 `KHR_materials_dispersion` 在本规格中的标准描述。其它 optional 扩展有完整可用的核心回退时 SHALL 沿该回退导入并报告降级，缺少选定场景必需的可用核心数据时 SHALL 报告不支持。对于所选静态场景，anisotropy、iridescence、transmission、volume 和 dispersion 的 CPU 支持 SHALL 按实际通过校验的材质与组合报告。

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

### Requirement: Publish complete model records with dependency identity

模型 SHALL 沿通用 CPU 资产发布合同异步加载，和图片共用作业准入，并在 owner 边界交付完整不可变记录。记录 SHALL 包含所选源 scene、可用的标准数据与引用、支持报告和由实际参与导入的文件字节确定的稳定 `sourceVersion`。相同主文件字节、所选源 scene 及实际依赖输入 SHALL 保持源版本。显式刷新后仅变更参与导入的外部 buffer 或图像也 SHALL 改变源版本并发布新内容代。取消、失败、源失效或过期资料 SHALL 保留最后有效版本，结果只表达 CPU 就绪。

对固定版本的源核对 SHALL 使用实际参与导入的主文件与外部依赖读证据，支持区分完全匹配、内容改变和无法读取。在文档边界对固定版本的核对 SHALL 保持该版本及其已发布资产状态有效，采用新候选须经独立的 Asset 发布和 Scene 采用合同。核对 SHALL 保持已有 `sourceVersion` 字节身份的解释。

模型记录 SHALL 使消费者能在同一项目来源及已解析的源 scene 内，分别核对真实输入、所选层级和资源关联、材质及几何变化。依据须来自交付该版本的同批受控输入，已有固定版本在源被覆盖后仍能参加比较。识别纯排版变化须能确认两端只差 JSON 字符串外的排版空白及必要的容器长度和填充，其他载荷与实际依赖一致。字符串内空格、不同的二进制内容或外部依赖变化不得据此被忽略。

刷新比较 SHALL 保留可区分的源节点与父子次序、组件、网格、Primitive 与材质引用、属性和纹理槽到实际依赖的关联。变更数值与改换关联须可区分。无法证明的部分须明确为未确认，不得用缺省值、紧凑表位置、显示名称或相同的最终像素补足。比较不改变导入支持范围、原有限额和源 scene 选择资格。

#### Scenario: Commit a validated model through the shared CPU asset service
- **WHEN** 图片和模型使用同一作业额度，模型已在 worker 完成但 owner 尚未处理结果
- **THEN** 模型仍为 `Loading`；在通用发布检查后，才交付完整的 CPU 数据、身份和 sourceVersion

#### Scenario: Change only a resolved model dependency
- **WHEN** 同一 source 和 scene 先以完全相同输入显式刷新，随后只更改参与导入的外部 bin 或图像字节并再次刷新
- **THEN** 第一次保留内容版本，第二次产生新的源版本和完整记录，已固定的旧版本仍可读取

#### Scenario: Leave current content intact after a failed or stale replacement
- **WHEN** 一次替换失败、被取消或在更新的请求之后才交回
- **THEN** 无效结果不发布，诊断和最后有效模型按当前请求状态保留，释放未采纳数据

#### Scenario: Verify a pinned source against its actual dependency bytes
- **WHEN** 场景文档操作核对已固定且仍可读取的模型，期间依次观察相同输入和只改变一个参与导入的外部依赖
- **THEN** 前者报告匹配，后者报告依赖冲突，原模型数据、`sourceVersion` 和 AssetManager 的已发布内容仍可由已有读者取得

#### Scenario: Distinguish a layout edit from a payload change

- **WHEN** 先原样刷新 GLB，再仅增加 JSON 标记之间的空白并合法调整容器长度。随后保持 JSON 不变，修改嵌入的顶点位置。另用 glTF 保持主文件不变而改变实际依赖的图像
- **THEN** 原样刷新保持源版本。后三种输入均有各自的真实源版本，只有空白一例可判为纯排版。其余两例分别能指出几何载荷和图像依赖的改变

#### Scenario: Preserve binding evidence while values change

- **WHEN** 同一所选场景的材质只改基色因子，或只移动位置数据并更新对应范围。另将节点名称中的空格改掉、交换两个节点引用或替换同数量的材质槽关联
- **THEN** 前两例可核对原关联及发生变化的值。后三例均不被报告为单纯排版，关联变更不能凭名称、条目数或旧编号报告相同

#### Scenario: Respect the original scene choice on refresh

- **WHEN** 主文件改变后尝试沿用旧列表选定的编号，或默认项改指另一源 scene
- **THEN** 旧选择不能为新内容授权换绑。原活动组继续有效，重新核对并选择来源后才可对相应组评估新版

### Requirement: Import the standard IOR and specular material inputs

所选静态 scene 使用的 metallic-roughness 材质 SHALL 支持独立及同时使用 `KHR_materials_ior` 和 `KHR_materials_specular`。CPU 记录 SHALL 保留扩展声明、标准参数、有效纹理引用与采样语义。IOR 缺省为 1.5，接受有限可表示的 `ior >= 1` 及单独的兼容值 `0`。specularFactor 缺省为 1，合法范围为 [0,1]。specularColorFactor 缺省为线性 RGB (1,1,1)，接受有限可表示的非负分量，包括大于 1 的合法值。

specularTexture SHALL 使用线性 A 通道数据，specularColorTexture SHALL 使用 sRGB RGB。两个槽分别保留各自的 sampler、UV 集及 `KHR_texture_transform`。有效数据槽缺少图像 A 通道时 SHALL 得到 1。读取的外置扩展纹理属于模型依赖。已支持扩展的非法字段、不可用 UV 或不合法引用 SHALL 在发布前定位到材质及字段或 Primitive 槽。与 `KHR_materials_unlit` 或 `KHR_materials_pbrSpecularGlossiness` 同时出现在同一活动材质的 IOR/specular 扩展 SHALL 被拒绝。

#### Scenario: Publish the standard extension values and image dependencies
- **WHEN** 可达材质含 IOR、specular 的独立声明与联合声明，含缺省项、兼容值 0 和大于 1 的颜色因子，两个槽共用一份有非对称 RGBA 的图像但使用不同采样设置，随后只更换参与导入的外部图像字节
- **THEN** CPU 记录保留声明及合法初值，强度与颜色槽独立解释同一图像，替换图像产生新 sourceVersion，固定的旧记录仍可读

#### Scenario: Reject malformed or incompatible supported material extensions
- **WHEN** 选定材质使用介于 0 和 1 的非零 IOR、有效扩展槽缺少所需 UV，或组合了同材质的 Unlit 和 specular
- **THEN** 导入交付对应字段、槽或扩展冲突的错误，失败候选无法取得 CPU 就绪资格

### Requirement: Import standard clearcoat material inputs and their tangent prerequisites

选定静态场景的 metallic-roughness 材质 SHALL 接受 `KHR_materials_clearcoat` 声明，并保留强度、感知粗糙度、可选法线和各槽的采样语义。 `clearcoatFactor` 与 `clearcoatRoughnessFactor` 的默认值均为 0，合法范围为 [0,1]。强度纹理使用线性 R，粗糙度纹理使用线性 G，缺席纹理的乘数为 1。清漆法线采用独立线性 RGB 向量槽，normal scale 默认 1，接受有限可表示的值并按 normalTexture 语义作用于 XY。

每个源槽 SHALL 保留自己的 sampler、有效 UV 集和 `KHR_texture_transform`，参与读取的外部图像 SHALL 进入模型依赖身份。带清漆法线槽的 Primitive SHALL 具有可用的源 `NORMAL` 和 `TANGENT`，或由有效基底 normal 槽提供可用切线空间。槽的有效 UV 和切线框架 SHALL 按静态几何合同校验。非法字段、不合法引用和无可用框架的候选 SHALL 定位至材质字段或 Primitive 槽。清漆与 Unlit 或 pbrSpecularGlossiness 出现在同一活动材质时 SHALL 拒绝该候选。清漆可与合法的 IOR/specular、emissive_strength 和 texture_transform 一同导入。

#### Scenario: Publish standard clearcoat values and independently interpreted slots
- **WHEN** glTF 或 GLB 包含缺省声明和有图的清漆材质，强度与粗糙度槽共享 R/G 分量可区分的图像且使用不同采样设置，随后只替换参与导入的外部清漆图像字节
- **THEN** 固定 CPU 记录保留声明、缺省值、线性通道和各自槽语义，图像改动产生新 sourceVersion，旧固定结果仍可读

#### Scenario: Resolve or reject a clearcoat normal within the selected primitive
- **WHEN** 清漆法线分别用于已有源切线框架的几何、由有效基底法线槽建立框架的几何，以及缺少所需有效 UV 或切线空间的输入
- **THEN** 合法输入取得对应有效采样框架，非法输入定位到清漆法线槽，失败候选无法发布 CPU 材质

#### Scenario: Reject malformed fields or a prohibited clearcoat combination
- **WHEN** 选定材质的清漆因子超出合法范围，或同一材质声明清漆及 Unlit 或 pbrSpecularGlossiness
- **THEN** 导入指出对应字段或相斥扩展，现有固定版本继续可用
### Requirement: Import the standard sheen material inputs

静态 glTF/GLB 中声明 `KHR_materials_sheen` 的受支持 lit metallic-roughness 材质 SHALL 保留有限的 `sheenColorFactor` 三个线性分量和 `sheenRoughnessFactor`，各分量范围均为 [0,1]。缺省颜色为零向量，缺省粗糙度为零。颜色槽 SHALL 以 sRGB 解码后的 RGB 乘颜色因子，粗糙度槽 SHALL 以线性 A 乘粗糙度因子。缺图槽各用单位乘数。两个槽 SHALL 各自保留采样器、有效 UV0/UV1 和适用的纹理变换。参与导入的图像和采样引用 SHALL 归属所发布的固定源记录。

同一材质的 sheen 声明与 unlit 或旧 specular-glossiness 同时存在时 SHALL 给出字段定位并拒绝该不兼容材质。通过校验的核心、IOR/specular 和 clearcoat 参数 SHALL 保持各自的标准含义。超范围、类型错误或活动几何无法使用的有效 UV SHALL 在模型发布前得到位置和原因。

#### Scenario: Resolve sheen defaults and both independent texture interpretations

- **WHEN** glTF 与 GLB 的对应材质含缺省值对照，以及同时引用有明显 RGB/A 差异的同源图像、两种采样用途和不同有效 UV 变换的 sheen 槽
- **THEN** 缺省 sheen 颜色和粗糙度为零，两个槽保留各自的有效 UV、采样设置和色彩域。替换实际依赖图像使新内容使用新源版本，已有固定引用仍对应它的源像素

#### Scenario: Reject invalid sheen inputs before model publication

- **WHEN** 所选材质的 sheen 颜色或粗糙度越界、槽声明引用缺席的有效 UV，或同一材质把 sheen 与 unlit 或旧 specular-glossiness 一起声明
- **THEN** 对应字段、纹理或排斥扩展获得明确诊断，未通过校验的材质候选失去模型发布资格

### Requirement: Import standard anisotropy with a defined tangent space

所选静态场景的兼容 glTF/GLB 材质 SHALL 保留 `KHR_materials_anisotropy` 声明、[0,1] 的 `anisotropyStrength`、有限可表示的 `anisotropyRotation` 和可选的 `anisotropyTexture`。强度和旋转缺省均为 0。旋转以弧度保存，正角从切线朝副切线转动。纹理 SHALL 以线性 RGB 解释方向和强度，保留其 sampler、有效 UV0/UV1 与 `KHR_texture_transform`。已读取的外部图像 SHALL 纳入模型依赖身份。

通过本 profile 导入的 anisotropy Primitive SHALL 具有有效源 NORMAL/TANGENT，或由可用的基底 normal 槽建立切线空间。缺 NORMAL 时沿 glTF 逐面生成法线并忽略源切线，再按基底 normal 的有效 UV 生成可用的角点框架。存在镜像或相异角点方向时 SHALL 保留拆分和 handedness。方向纹理本身只提供材质方向及强度。字段格式非法、有效 UV 缺失或框架不可用时 SHALL 给出对应材质字段、Primitive 属性或基底 normal 槽的原因。与 unlit 或 pbrSpecularGlossiness 同材质声明 SHALL 被拒绝。

本颜色 profile SHALL 接受核心及 IOR/specular 基底。正强度 anisotropy 需要与现有清漆颜色家族或有效非零 sheen 一同求值时，若 anisotropy 在 `extensionsRequired` 中 SHALL 报告该材质和组合并拒绝候选。若 anisotropy 为 optional 且其它已支持响应仍可使用，SHALL 交付它们并报告该材质省略了 anisotropy。BLEND SHALL 沿现有透明支持边界报告。

#### Scenario: Import defaults and a linear direction map with its own effective UV

- **WHEN** 有可用源框架的可达材质分别使用缺省声明及一张线性各通道可区分、具有 sampler 和 UV 变换的方向图，另一个候选只更新参与导入的外部图像
- **THEN** 缺省为零强度和零旋转，另一材质保留字段、槽的数据域和有效采样设置。新图像获得新源版本，已有固定模型仍对应原来的图像

#### Scenario: Obtain tangent space from the source or the base normal map

- **WHEN** 使用同一各向异性材质的标样分别有合法源切线、仅有可生成有效镜像角点框架的基底 normal 槽，或仅有方向纹理而缺可用框架
- **THEN** 前两种取得各自的源或派生框架及手性，第三种报告实际缺失的条件。无 NORMAL 的输入沿逐面法线规则处理

#### Scenario: Diagnose invalid fields and limited material combinations

- **WHEN** 选定材质有越界强度、缺席的方向槽有效 UV 或标准排斥项，或正强度各向异性和清漆组合分别声明为 required 与 optional
- **THEN** 非法项及 required 组合被定位并拒绝。可用的 optional 组合报告省略 anisotropy 并保有有效清漆响应，CPU 支持报告反映实际导入的配置

### Requirement: Import the standard opaque iridescence inputs

所选静态 glTF/GLB 的兼容 lit metallic-roughness 材质 SHALL 保留 `KHR_materials_iridescence` 声明、有限 FP32 `iridescenceFactor`（[0,1]，默认 0）、`iridescenceIor`（至少 1，默认 1.3）以及 `iridescenceThicknessMinimum` 和 `iridescenceThicknessMaximum`（各自非负，默认 100 和 400 nm）。厚度端点可相等或反向，按源次序保留。薄膜 IOR 独立于基底 IOR，兼容值 0 仅适用于基底。

`iridescenceTexture` 和 `iridescenceThicknessTexture` SHALL 分别解释为线性 R 和线性 G。保留各槽的 sampler、有效 UV0/UV1、适用的 `KHR_texture_transform` 及实际读取的图像依赖。合格的零效果声明也 SHALL 保留字段和槽，并核对引用与有效 UV。薄膜槽沿用静态几何的 UV 校验，无独立切线前提。非法标量、已保留槽的引用无效，或同一材质同时声明 iridescence 与 unlit 或旧 pbrSpecularGlossiness 时，SHALL 定位错误并拒绝候选。

本颜色范围包括核心或 IOR/specular 基底，以及外覆已支持清漆的组合。可产生非零薄膜效果的材质需要同时求值活动 sheen 或活动 anisotropy 时，required iridescence SHALL 指出实际材质及组合并拒绝发布。optional iridescence 在其余响应可用时 SHALL 省略薄膜及其专用槽，并随固定材质保留可定位的降级原因。已有其它扩展的组合规则先行确定保留的响应。BLEND 仍按现有透明边界报告。

#### Scenario: Import defaults, reversed endpoints and independent linear slots

- **WHEN** 可达材质包含缺省薄膜声明，以及两个槽共享非对称 RGBA 图像但使用不同有效 UV、变换或 sampler 的薄膜材质，且该材质的 minimum 大于 maximum，之后只替换参与导入的外部图像
- **THEN** 缺省值为 0、1.3、100 nm 和 400 nm，反向端点保留，两个槽保持各自的数据用途与采样设置。外部图像变更产生新源版本，已有固定版本仍可读。同一输入在 glTF 和 GLB 上遵循相同合同

#### Scenario: Reject invalid film fields and unusable source slots

- **WHEN** 可达材质包含小于 1 的薄膜 IOR、非法厚度或缺失的槽有效 UV，或薄膜声明与 unlit 或旧 pbrSpecularGlossiness 并存
- **THEN** 拒绝候选并定位到对应字段、Primitive 槽或排斥项，已有固定模型继续可读。有有效 UV 且无需 base normal 或清漆 normal 槽的标样可在无切线下使用薄膜

#### Scenario: Diagnose an iridescence combination outside the delivered color profiles

- **WHEN** 一个可达材质需要同时求值非零薄膜和活动 sheen 或 anisotropy，文件分别声明 iridescence 为 required 与 optional，另有零效果或允许清漆联用的对照
- **THEN** required 冲突在该材质报告失败。optional 冲突交付有效的其余响应并报告仅省略薄膜，省略的槽不产生专用图像依赖。其余对照按实际材质和几何校验保留薄膜声明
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

### Requirement: Import the standard thin transmission inputs

兼容静态 lit glTF/GLB SHALL 保存 `KHR_materials_transmission` 的声明、有限 FP32 `transmissionFactor`（[0,1]，缺省为 0）及可选 `transmissionTexture`。纹理 SHALL 按线性 R 取样，沿用有效 UV0/UV1、sampler、每槽 `KHR_texture_transform` 及固定源图像依赖。同一图像可同时作为此线性槽和 sRGB 槽。缺省纹理乘数为 1。保留的槽即使因子为零也 SHALL 校验源引用与所需 UV。基底 IOR 可以缺省，沿现有标准 IOR/specular 输入和默认值 1.5。

可达材质的非法字段，或与 Unlit、旧 specular-glossiness 同一材质的标准排斥，SHALL 定位到候选源并拒绝，排斥覆盖零值声明。活动薄壁 profile SHALL 支持核心或 IOR/specular 基底的 lit OPAQUE/MASK。源因子为零，或金属因子为 1 且无金属度采样时，透射 SHALL 可报告为无活动效果。需同时求值 BLEND 或既有组合解析后仍活动的清漆、sheen、anisotropy、iridescence 时，required 透射 SHALL 拒绝候选。optional 透射在剩余响应可用时 SHALL 省略本层及其专用槽，保留剩余响应及固定材质定位原因，缺少可用回退时 SHALL 报告不支持。其它扩展继续按各自文件声明和产品范围判定。

#### Scenario: Preserve a linear transmission slot and its source identity

- **WHEN** 选定 glTF/GLB 的可达材质使用缺省 IOR、带有效 UV1 变换的透射槽，图像 RGB 通道不同且也用作基色，随后只替换该外部图像
- **THEN** 活动透射保存各槽独立的颜色域、采样器和变换。新图像进入新固定版本，旧版本继续可读。无纹理或无因子的配方各采用其标准缺省值

#### Scenario: Validate inactive declarations and diagnose a limited combination

- **WHEN** 同一测试输入含零因子但槽所需 UV 缺失、与 Unlit 联用的缺省声明，以及分别为 required 和 optional 的活动透射与 BLEND 或保留 D12 活动层
- **THEN** 非法字段、缺失 UV 和标准排斥有可定位的失败。活动冲突在 required 候选失败，optional 候选在有可用回退时只省略透射及其专用图像依赖。合法无活动对照保存已校验字段和槽。未发布任何失败候选的部分数据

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

### Requirement: Import dispersion with a retained volume dependency

所选静态 glTF/GLB 材质 SHALL 将 `KHR_materials_dispersion` 作为对象读取，保留声明和 `20/Abbe` 数值。缺省为 0，当前 Physara 输入接受有限、非负且可表示为 FP32 的值，允许大于 1。输入 SHALL 在窄化前检查，正值不得因范围不足被静默改成零。对象或字段非法、同材质声明 Unlit 或旧 specular-glossiness 时 SHALL 定位到源材质并拒绝候选，包含零效果的 optional 声明。

色散 SHALL 依赖同一材质已保留的 volume 及其已支持的 transmission，IOR 沿原字段或缺省 1.5。依赖缺少或已省略时 required 色散 SHALL 拒绝候选。optional 色散有合法回退时 SHALL 省略色散响应并报告该材质及原因，继续交付其余受支持配方。零色散、零体积厚度、零透射、可静态确定无介质份额或无可区分 IOR 的合法材质 SHALL 报告源输入已保留且无活动色散。固定源支持 SHALL 与 View 当轮的质量、实例变换及接受状态独立。

#### Scenario: Publish a material with standard dispersion and its default

- **WHEN** 所选内容同时使用有合法 volume 和 transmission 依赖的 required 色散材质，其中一项省略 IOR 并设置大于 1 的色散，另一项省略色散字段或保留零厚度
- **THEN** 固定 CPU 数据保存有效原始值和默认 IOR，非活动对照保留合法声明并报告无效果。只有声明而未用于所选内容的扩展状态仍为声明信息

#### Scenario: Reject a forbidden or malformed declaration and report a missing dependency

- **WHEN** 同一源配方对照包含 required 与 optional 色散但缺少已保留的同材质 volume，另有色散为非数值或负数、默认色散与 Unlit 或旧 specular-glossiness 联用
- **THEN** required 缺依赖、非法字段和标准排斥返回材质及扩展定位。optional 缺依赖且有合法回退时只省略色散响应并报告该材质的原因，失败请求保留先前固定版本及其报告

### Requirement: Inspect source scenes before importing a selected model

针对明确指定的项目 glTF 或 GLB，系统 SHALL 能在正式实例化前按源顺序提供 scene 编号、可得名称和默认项信息。无名、重名或显示受限时编号仍须可区分。查询 SHALL 遵守模型读取、解析、容量及取消边界，不要求先成功导入任一 scene，不解码各场景的几何和图像，不发布可实例化版本。无 scene、非法声明、读取失败或超限须有可操作的原因。

按列表作出的选择 SHALL 只解释为同一来源和对应主文件内容的编号。正式导入仍须核对所选场景、依赖和实际版本，沿用显式优先、合法默认、未指定默认时唯一项的解析顺序。不能用旧名称、列表位置或缓存的另一版本猜配。单独的列表不证明可导入性，不改变已发布内容、实例、加载登记或已有源指纹的含义。

#### Scenario: Inspect names even when a default import cannot succeed

- **WHEN** 分别查看无默认的多 scene glTF 和有默认的 GLB，含同名、无名及仅在未选 scene 使用的蒙皮，明确选择合法静态项
- **THEN** 可按编号识别和选择静态项，不依次导入其余场景。实际加载只按原静态导入规则决定成败，选择蒙皮项仍报告拒因

#### Scenario: Retire a stale list without silently changing models

- **WHEN** 查看列表后主文件场景重排且刷新，或列表仍在准备时取消、改选来源、切到有同名文件的项目，旧结果稍后返回
- **THEN** 旧结果不能替换当前列表或授权对另一份内容实例化。已知失配要求重新核对，重新查询失败时仍能辨认原因且原固定模型保持有效
