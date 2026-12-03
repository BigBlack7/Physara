# environment-lighting Specification

## Purpose

规定静态场景如何把线性环境辐亮度生成可复用的天空、漫反射和镜面照明资源，并以匹配同一核心 BRDF 的 DFG 交付可验证的预曝光 HDR。定义环境资源身份、独立用途以及候选环境切换的可观察结果。

## Requirements

### Requirement: Prepare versioned environment products for the declared roles

系统 SHALL 按实际声明并被视图需要的用途交付环境产品。天空使用未作粗糙度卷积的 HDR 基础 cube，照明使用带 GGX 卷积的完整可采样 mip 区间和 SH9。SH9 SHALL 交付余弦卷积并含 Lambert 的 `1/π`，常量入射辐亮度在漫反射输入处保持原量级。可采样层级 SHALL 与过滤模型及粗糙度到 mip 的映射配套。环境烘焙身份 SHALL 包含实际源字节哈希、烘焙设置和算法及工具版本。相同身份可复用，源内容或烘焙身份改变时 SHALL 重新取得匹配产品。朝向、环境强度和相机曝光属于查询参数。

#### Scenario: Prepare one declared environment role

- **WHEN** 文档仅声明天空用途并请求物理视口
- **THEN** 视口可显示有效天空，间接照明保持关闭，当前需求只确认天空产品

#### Scenario: Reuse a bake when only the query changes

- **WHEN** 同一线性 EXR 的源哈希和烘焙 profile 相同，多个请求使用不同旋转、强度或曝光，并随后更换实际源字节
- **THEN** 前一组请求共享烘焙产品，查询所得方向和亮度随参数变化。更换源字节后，当前候选须取得相应新产品

### Requirement: Deliver the matched Filament DFG for core shading

核心受光表面 SHALL 共享固定 profile 的线性 DFG，按同一个 `NoV` 和过滤后感知粗糙度查表。DFG SHALL 按 Filament 编码交付 R 等于 split-sum 系数 B，G 等于 A+B，蓝通道保存 cloth 项。核心表面使用 R/G，实现单次散射方向反照率 `E = mix(R,G,F0)`、镜面补偿 `C = 1 + F0×(1/G−1)` 及间接漫反射预算 `1−E`。采样可用范围 SHALL 有正有限的 G 和有限的 R/G。直接镜面与环境镜面 SHALL 各使用一次 C。

#### Scenario: Use the production DFG in direct lighting and a white furnace

- **WHEN** 白色金属以已知粗糙度和视角分别接收固定直接光和常量单位环境，另取一个 R/G 有区别的非对称混合材质样点
- **THEN** 实际查表的方向反照率与独立参考吻合，直接镜面响应使用对应补偿，白色金属的间接镜面在约定误差内闭合，混合样点符合共同通道解释

### Requirement: Evaluate the configured environment in the current working color domain

环境照明 SHALL 用同一环境逆旋转变换 SH9 的着色法线与镜面查询方向，并按匹配烘焙 profile 的过滤后感知粗糙度选择有效 mip。间接漫反射 SHALL 使用共享漫反射色和 `1−E`，环境镜面分量 SHALL 使用预滤波环境及 `E×C`。缺席的材质或屏幕遮蔽 SHALL 提供单位可见性，材质 AO SHALL 只调制间接照明。颜色合成 SHALL 保留直接光和自发光的各自贡献。来自环境贴图的间接光和天空在求值得到的线性 HDR 中各应用一次源标定倍率、环境强度和当帧预曝光。

正常单样本 Physical Lighting 的合格 OPAQUE/MASK 片元 SHALL 从已配对的本 View 不透明光照输入取得屏幕可见性。共享间接光入口 SHALL 使用一次 `min(materialAo, screenAo)`。现有多反弹漫反射可见性和各间接镜面波瓣可见性 SHALL 各按自己的模型使用这个合并值。直接光及 shadow map 可见性、自发光、Unlit 与天空 SHALL 独立于屏幕 AO。BLEND 与 Refractive 的自身着色 SHALL 使用单位屏幕可见性。合成或折射采样仍可读到已经完成间接遮蔽的背景辐亮度。

#### Scenario: Rotate and scale an asymmetric environment

- **WHEN** 固定物理表面和相机位置，依次改变非对称环境的朝向、强度及 View 曝光补偿
- **THEN** 漫反射、镜面和天空方向符合该朝向，只有环境分量随环境强度成比例变化，物理光照各分量在工作格式可表示范围内随 +1 EV 翻倍

#### Scenario: Restore unit visibility when occlusion inputs are absent

- **WHEN** 固定灯、材质和环境，仅切换带已知非单位遮蔽值的材质 AO 和缺席 AO 槽
- **THEN** 缺席槽对应单位可见性，间接光符合各自的遮蔽输入，直接光和自发光在两次读取中一致

#### Scenario: Combine material and screen visibility once across the opaque paths

- **WHEN** 固定日照及环境配置、曝光、相机与布局，三条路径依次渲染有局部遮挡的核心和扩展接收面，并使用材质 AO 分别小于和大于实际屏幕可见性的样点和无屏幕遮蔽对照
- **THEN** 三路在同一可见表面使用两者的较小值进入既有间接漫反射和镜面响应。无遮挡处使用正确的材质响应，关闭 AO 或强度为零时得到原单位屏幕输入。直接照明、阴影、自发光、Unlit 及天空的各自贡献保持其独立语义。后段透明片元沿同一背景输入对照时得到原有自身着色。

### Requirement: Use a complete environment generation for each accepted frame

当前帧 SHALL 只消费所需用途与请求身份匹配且内容完整的一代环境。首次使用或版本改变时，实际采样的面及 mip SHALL 由图追溯到完整上传和正确的范围。拒绝、取消、过期或部分上传的候选 SHALL 失去当前帧确认资格。已接受资源由该帧及提交生命周期保活，替换使用独立候选。只有所有本次实际资源消费均成功且正常帧获得可靠提交，系统才 SHALL 确认该帧环境。暂不可用及拒绝 SHALL 保留旧已接受输出资格及可定位原因。

#### Scenario: Accept a complete replacement after an interrupted upload

- **WHEN** 环境 A 已接受，环境 B 的准备或首次上传未能确认，随后又准备并提交了完整 B
- **THEN** 等待期间旧输出仍对应 A 且理由可见，提前完成的 B 子资源没有单独生效，匹配且被接受的正常帧一次确认 B

### Requirement: Evaluate the matched directional reflectance for IOR and specular

IOR/specular 的 Physical Lighting SHALL 按同一表面的 NoV 及过滤后感知粗糙度读取现有 Filament DFG。以 R=B、G=A+B 解出可变 F90 的单次散射反照率 `(G−R)×F0 + R×F90`。介质与金属 SHALL 分别使用各自的 Fresnel 端点及镜面补偿，介质强度参与其反射与漫反射预算。间接介质漫反射的预算 SHALL 由经过补偿的介质镜面方向反照率取最大分量后求补，完整间接响应按金属度混合。

镜面多散射近似在每项直接镜面和环境镜面响应中各应用一次。镜面环境查询及 SH9 漫反射使用同一环境代、朝向与标定。材质 AO 作用于间接照明，直接光、间接光与发射分别在共享工作域施加一次预曝光。没有环境照明请求的 Physical Lighting SHALL 交付有匹配 DFG 补偿的直接光。

#### Scenario: Apply the dielectric energy budget in the unit environment
- **WHEN** 受控表面在无直接灯的单位环境中使用彩色且非单位的 specular 强度，配合零强度和 IOR=0 全反射介质的对照，并取至少一个不同粗糙度或视角的可分辨样点
- **THEN** 镜面反照率与实际 F0、F90 和对应 DFG 一致，漫反射随介质预算变化。零强度只有漫反射，全反射介质保持单位辐亮度且漫反射为零

#### Scenario: Preserve independent environment and exposure inputs
- **WHEN** 同一 IOR/specular 表面依次接受仅直接光、加入非对称环境光和 +1 EV 的正常帧，含一个材质 AO 非单位的对照
- **THEN** 直接镜面使用对应物理补偿，环境方向及 AO 效果只影响匹配的间接分量。工作域可表示的光照分量随 +1 EV 翻倍

### Requirement: Deliver the matched physical clearcoat response

Physical Lighting SHALL 按清漆法线的视角和其过滤后感知粗糙度取得匹配的 GGX 方向反照率和镜面补偿。清漆环境反射 SHALL 使用对应清漆法线的反射方向和对应粗糙度的预滤波环境响应。两层 SHALL 消费同一已准备的环境代、朝向和标定。清漆的出射 Fresnel 权重作用一次，完整基底间接光以同一出射透过率衰减后与清漆贡献合成。

Physical Lighting 的直接清漆镜面和环境清漆镜面 SHALL 各使用一次对应的镜面补偿。场景省略环境时，Physical Lighting SHALL 交付含匹配 DFG 补偿的直接光和经过清漆的发射。间接项 SHALL 使用对应波瓣的 AO 语义，并与直接光及发射沿现有预曝光合同合成。

#### Scenario: Compare coated directional reflectance in a unit environment
- **WHEN** 白炉中同一受控表面分别使用零清漆和非零清漆，含两种可区分的清漆粗糙度或角度，以及一个有独立基底响应的样点
- **THEN** 零强度恢复对应基底，清漆与基底的合计响应在登记的积分及量化误差内符合选定的能量近似，清漆反射随其视角与粗糙度改变

#### Scenario: Resolve coat direction and DFG with and without an environment
- **WHEN** 同一可见清漆用不同的基底和清漆法线观察有方向性的 HDR 环境，随后在相同 Physical Lighting 配置下省略环境
- **THEN** 清漆层的反射和模糊度跟随其法线和粗糙度，且与基底共享实际环境标定。无环境时仍交付带对应 DFG 补偿的直接光和分层后的自发光
### Requirement: Prepare a matched sheen environment generation for live color demand

生效的 sheen 受光 SHALL 使用匹配的方向反照率 LUT。Direct 和关闭环境照明的 Physical Lighting SHALL 只为各自的实际颜色角色消费方向表。场景声明环境照明并交付 Physical sheen 受光时 SHALL 使用同一匹配源的基底环境与 Charlie/Neubelt 预滤波反射产品。天空、独立表面与无 sheen 的颜色只准备其实际用途。产品身份 SHALL 包含源内容及匹配的烘焙 profile，朝向、强度和曝光 SHALL 按当前 View 查询。

只有所需的源版本、预滤波产物和本轮实际采样范围均完整时，正常受光帧才 SHALL 确认对应环境和材质身份。替换、取消、拒绝或部分上传期间 SHALL 沿 View 完整交付合同保留可读的旧帧与可定位状态。

#### Scenario: Request only the environment products used by each output

- **WHEN** 同一固定环境在天空、仅独立表面、Direct sheen、无环境照明的 Physical sheen 及完全照明的 Physical sheen 中作为可选输入
- **THEN** 受光 sheen 颜色使用匹配的方向表。环境开启时，Physical sheen 进一步实际读取配套预滤波环境。无 sheen 颜色需求的输出由原有产品交付。改变查询朝向、强度或曝光继续复用同一烘焙产品

#### Scenario: Keep the accepted frame through an interrupted sheen environment replacement

- **WHEN** 有效 sheen 帧 A 已接受，随后请求与新源匹配的环境 B，其中 Charlie 产物或上传尚未完成或被拒绝，之后提供完整 B
- **THEN** 等待或拒绝阶段保有已接受 A 与实际欠缺原因，B 的基底与 sheen 产品在全部匹配后的正常受光提交中一并确认

### Requirement: Evaluate the bounded sheen response with matched IBL

Physical sheen 的间接项 SHALL 用与其过滤后粗糙度匹配的 Charlie/Neubelt 环境预滤波，方向来自经环境逆旋转的基底反射，幅度来自同一受限方向反照率预算。基底间接受光 SHALL 先按 sheen 透过权重衰减，额外 sheen 环境项 SHALL 使用自己的间接可见性。清漆进一步衰减包含 sheen 的下层响应。环境标定、强度与预曝光 SHALL 各施加一次，并按现有工作色合同交付。

#### Scenario: Match directional energy in a uniform environment

- **WHEN** 无灯单位环境照射受控布料样点，含零 sheen、两组不同视角或粗糙度以及原始方向反照率超过一的点
- **THEN** 零值恢复对应基底，其余样点按匹配方向预算归一，在登记的积分与量化误差内交付有限的基底和绒光合成

#### Scenario: Distinguish the sheen environment response from the base reflection

- **WHEN** 用可解析的非对称环境照明同一材质，改变环境朝向与曝光，并对照一份仅 DFG 和灯光的 Physical 结果
- **THEN** 环境 sheen 与基底的方向和频率响应符合各自过滤 profile，工作格式可表示的光照随一次曝光变化同比缩放。仅 DFG 结果保有匹配的直接光

### Requirement: Evaluate anisotropic specular IBL with a matched bent reflection direction

各向异性环境镜面 SHALL 从同一着色法线、视向、扩展方向的垂直轴、有效强度和过滤后感知粗糙度求 bent-reflection 方向。SHALL 使用本项目固定的 Filament 近似，在相同世界和环境坐标合同下以该方向采样现有 GGX 预滤波 cube，LOD 来自基底过滤后的感知粗糙度。DFG 与能量补偿按基底 NoV、粗糙度和对应 Fresnel 合同，环境 SH 漫反射沿用基底着色法线。环境强度、遮蔽和预曝光按原有求值位置应用。各向异性基底的环境镜面 SHALL 完整保留，不参加等向基底的 SSR 替换。

零强度及等轴粗糙度边界 SHALL 恢复相应的等向环境响应。均匀单位环境 SHALL 交付与所声明的 split-sum 近似匹配的基底方向反照率。Physical 仅在环境用途和必要产品齐备时加入间接照明。Direct 与无环境 Physical 的直接光继续遵循各自的基底 DFG 规则。

#### Scenario: Resolve a rotated directional environment highlight

- **WHEN** 非均匀环境照射有明确切线轴的拉丝标样，独立改变材质旋转、环境旋转和视向，并提供零强度对照
- **THEN** 各向异性环境高光随预测的弯曲方向采样，零强度回到基底反射，环境朝向与材质方向可分别验证。相同曝光设置下天空与漫反射沿各自的合同

#### Scenario: Retain finite white-furnace response at roughness limits

- **WHEN** 用单位均匀环境检查各向异性及对应等向的介质和金属样点，覆盖粗糙度下限、等轴上限和掠射
- **THEN** HDR 有限，白炉读回符合匹配 DFG 和基底能量约定。等轴上限与等向对照一致

### Requirement: Evaluate the matched thin-film directional environment response

Physical Lighting SHALL 按已定面的基底 NoV 和过滤后感知粗糙度使用现有 GGX DFG，按 `R=B`、`G=A+B` 解释。完整薄膜的介质与金属 SHALL 各由同一薄膜 Fresnel 的视向样点派生有界等效 F0，形成匹配的方向反照率与镜面补偿。直接镜面和环境镜面各使用一次其波瓣的补偿。没有环境请求时，Physical Lighting SHALL 仍交付带匹配 DFG 补偿的直接光。零有效强度或零厚度 SHALL 保持已有基底的补偿及间接响应。

IBL SHALL 将对应未覆盖与完整薄膜端点的基底间接贡献按薄膜强度合成。完整薄膜的介质漫反射预算 SHALL 由相匹配、已补偿的介质方向反射率取最大分量后求补。两端点共用着色框架、预滤波 GGX 环境、SH、既有环境标定、AO 和曝光约定。薄膜与清漆联用 SHALL 按清漆合同衰减完整基底间接光，再叠加清漆环境项。薄膜基底采用既有等向环境方向及 LOD 规则。

#### Scenario: Match physical light and IBL to the film and substrate endpoints

- **WHEN** 两种视角或厚度的介质和有色金属使用不同 R/G 的实际 DFG 样点，依次在无环境的 Physical Lighting、单位环境和带方向的 HDR 环境中观察，含无膜对照
- **THEN** 裸基底、薄膜端点及中间强度符合登记的视向等效和能量模型，白炉与预滤波方向样点有限且使用一次镜面补偿，关闭环境时仅保留物理直接光及相应发射

#### Scenario: Composite coated film in the same environment generation

- **WHEN** 同一薄膜基底在带方向的 HDR 环境中使用零清漆及含独立法线的有效清漆，另以非单位材质 AO 和一次曝光变化核对层权重
- **THEN** 基底与清漆依同一环境代和各自粗糙度、法线取得响应，基底的薄膜能量预算在上层衰减前生效，AO 只影响间接项，已合成的各项使用一次当前预曝光

### Requirement: Replace indirect transmission radiance by screen availability

受支持的薄壁及体积间接透射 SHALL 根据该片元的透射方向、经 IOR 调制的粗糙度和屏幕可用性取得辐亮度。屏幕项 SHALL 使用同次透明前背景的预曝光 RGB。环境项 SHALL 查询同代预滤波环境、有效朝向和配套的 mip 映射，应用该 View 的环境强度及预曝光各一次。环境未启用时环境项为零。视野退路使用照明环境，天空显示按背景生产合同。

屏幕与环境 SHALL 按背景取样范围在同一工作域形成一份间接透射辐亮度，并乘一次有效基底透射预算与基色 tint。完全可用时用背景，取样位置无效或越界时用环境，靠边的粗糙取样按有效范围过渡。所需背景未能交付的计划 SHALL 遵循 View 的准备和失败合同。环境镜面、自发光、未透漫反射及直接 BTDF SHALL 使用各自预算和权重。

活动体积 SHALL 使用该片元估计出口的屏幕可用性，并以同一 IOR 所得的折射方向查询环境退路。背景和环境的替换完成后，间接透射 SHALL 施加一次与逐灯共享的 Beer–Lambert 透过率。零光程和无限距离仍按各自辐亮度输入工作。其它间接项及曝光合同继续适用。

RGB 质量的每个波段 SHALL 以本波段出口、方向和粗糙度分别决定透明前背景的可用份额。有效屏幕样本 SHALL 取对应预曝光通道。缺少的份额 SHALL 使用照明环境的对应方向、mip 和通道，使用该 View 的环境强度与预曝光各一次。各通道合成 SHALL 保有其对应的同一基底透射预算和一次体积吸收。环境关闭时只有有效屏幕份额供给间接透射。

#### Scenario: Observe the environment contribution in the unavailable footprint

- **WHEN** 同一非对称背景在矩形内部和边缘被粗糙薄壁采样，环境颜色可辨且可切换朝向、强度或关闭，另有一档曝光对照
- **THEN** 内部透射取透明前图案，边界欠缺部分使用配套环境方向与预曝光亮度，关闭环境时该部分为零。可表示的间接透射贡献随本轮曝光成比例，屏幕与环境除共享基底透射预算外各按其生产域结算

#### Scenario: Attenuate indirect radiance once across the screen to environment transition

- **WHEN** 有色体积在屏幕内部、背景中心被前景遮挡处和屏幕外分别得到可辨背景与照明环境，同一个光程有有限/无限距离及 +1 EV 对照
- **THEN** 体积对各位置的透射贡献按同一光程衰减，失效背景由对应方向的环境替换。可表示的预曝光 RGB 随曝光成比例，环境镜面、正面受光和发射各沿自身权重

#### Scenario: Replace only the unavailable channel footprint

- **WHEN** 同一 RGB 体积片元的一个波段取得可辨的背景，另一个投影被前景遮挡或移出矩形，另有靠边的粗糙取样。使用有色定向照明环境，切换该环境并增加一档曝光
- **THEN** 可用分量保留自己的屏幕贡献，遮挡或越界的分量取得其方向对应的环境值，边缘分量以自己的有效范围混合。关闭环境只移除相应退路份额，单档曝光变化使所有可表示的透射差值按当轮比例变化

### Requirement: Replace only the eligible isotropic base environment reflection

三条不透明路径及其合格受光扩展 SHALL 在相同单位、曝光及基底模型下混合过滤的屏幕入射量和环境镜面。设过滤输入为预曝光预乘 RGB 和权重 A，基底镜面 SHALL 等于 `EnvBase × (1−A) + RGB × BaseResponse`。EnvBase 已包含环境标定，BaseResponse 为该基底实际使用的 DFG 与能量补偿；基底镜面 AO 和上层衰减在两项上按相同合同各应用一次。RGB 已含置信度及当前预曝光。环境强度和源标定只作用于环境来源。没有有效屏幕输入时交付匹配的完整环境响应。

合格的 IOR/specular、薄膜、清漆和 Sheen 材质 SHALL 按片元实际基底使用这个结果。独立的清漆和 Sheen 环境项保有自己的法线、权重和强度。活动各向异性基底保留其 bent-reflection 环境近似；实际退回各向同性的纹素可按其资格参与。直接光、阴影、间接漫反射、自发光与天空沿原合同求值。Refractive 和 BLEND 自身着色使用中性 SSR，它们可看到已受反射影响的本帧不透明背景。

#### Scenario: Resolve partial confidence on a layered isotropic base

- **WHEN** 可区分的环境和屏幕有色入射共同照亮带清漆或 Sheen 的各向同性基底，在三条路径上读取同一实际表面的部分置信度样点及匹配 Off 对照
- **THEN** HDR 的基底变化符合上述一次加权及衰减，独立上层环境项保有原响应。用环境强度不同且各自已建立历史的发光目标对照时，屏幕来源的发光贡献仍只按该次曝光换算。

#### Scenario: Preserve fallback lobes and independent transparent shading

- **WHEN** 同一图中含有效各向异性、退回各向同性的纹素、Unlit 遮挡和后段透明，并有合法 SSR 命中
- **THEN** 获准纹素可改变基底环境镜面。各向异性基底、Unlit 自身颜色和透明自身的着色仍符合各自独立对照；Unlit 可向另一合法反射提供有覆盖的辐亮度。
