# static-surface-evaluation Specification

## Purpose

规定静态 glTF Primitive 在可见帧中共享的几何变换、切线框架、纹理字段与像素覆盖规则，供 Forward 深度和颜色等消费者一致求值。

## Requirements

### Requirement: Transform static geometry and its surface frame consistently

静态表面 SHALL 使用本轮渲染相机及实例的完整仿射变换。相同几何在各 Pass 产生一致的裁剪空间位置。法线 SHALL 经逆转置并规范化，切线 SHALL 在变换后相对法线重新正交化，bitangent SHALL 保留源 `tangent.w` 与实例及所用 UV 朝向。负 determinant SHALL 与有效正面判定配套。单面绘制剔除背面，双面绘制的背面 SHALL 翻转最终法线一次。不可构造可用变换或切线框架时 SHALL 给出对应 Primitive 和原因。

#### Scenario: Evaluate an asymmetric normal map on a mirrored double-sided instance

- **WHEN** 一份带倾斜法线、已知 tangent handedness 和非对称 normal map 的几何同时以常规和负非均匀缩放出现，并从正反侧观察
- **THEN** 有效正面与源绕序吻合，法线符合仿射和切线约定，单面背侧被剔除，双面背侧使用翻转后的法线

### Requirement: Evaluate the selected UV set and texture transform

活动纹理槽 SHALL 使用有效 UV0/UV1，覆盖后的 `texCoord` 优先。变换 SHALL 按 scale、rotation、offset 应用，并维持统一纹理逻辑行序。normal 贴图所用框架 SHALL 与有效 UV 集及纹理变换的旋转、镜像方向一致。有匹配切线时保留其源 handedness；需要新框架时使用有效 UV 的角点结果并保留接缝。没有所需 UV 或无法取得可用切线框架时 SHALL 报告对应槽。

#### Scenario: Select a different UV set using a transformed texture slot

- **WHEN** UV0 与 UV1 指向不同颜色块，槽指定带 `texCoord` 的 `KHR_texture_transform`，并提供能区分 scale、rotation 和 offset 顺序的参数
- **THEN** 基色及覆盖读取有效集合中的变换后位置，normal 槽的旋转与镜像反映在表面框架中，图像原点保持一致

#### Scenario: Use a normal override with a different tangent UV

- **WHEN** 有效实例覆盖选用与源切线不同的合法 UV 集，且新集合含需要保留的手性接缝
- **THEN** 此实例使用与新 UV 匹配的框架及接缝，源模型和另一实例仍使用各自原有框架；若所需有效框架不可构造，预览说明对应的 normal 槽原因

### Requirement: Evaluate glTF color and data channels in their declared domains

基色 SHALL 为解码的 baseColor texture、线性因子与线性顶点颜色的乘积。roughness、metallic SHALL 分别使用纹理 G/B 与各自因子，AO SHALL 以纹理 R 和 occlusionStrength 从缺省 1 插值。normal SHALL 在线性域解码，normalScale 乘 XY 后规范化并应用表面框架。自发光 SHALL 采用解码后的 emissive texture、线性因子与 emissiveStrength，不生成光源。缺席纹理按标准默认值处理。`KHR_materials_unlit` 的颜色 SHALL 仅来自标准基色，覆盖与双面仍适用。

#### Scenario: Observe channel products with deliberately different values

- **WHEN** 使用具有不同各通道值的 RGBA 纹理、非白顶点颜色和非单位因子，自发光强度大于 1
- **THEN** 线性预览的基色、AO、roughness、metallic、normal 和自发光遵循各自字段与默认值，自发光超 1 的值在适用预览附件范围内仍可观察

#### Scenario: Display unlit color independent of scene lighting and other maps

- **WHEN** Unlit Primitive 带有基色、顶点色和有效 alpha，同时文档的灯或其它非覆盖材质值变化
- **THEN** 已覆盖像素保持标准基色，灯、normal、ORM 和 emissive 均不参与其颜色

### Requirement: Use matching opaque and masked coverage in depth and color

OPAQUE SHALL 按几何及面剔除规则参与颜色与深度，MASK SHALL 额外以基色因子 alpha、顶点 alpha 及基色纹理 alpha 的乘积比较同一 alphaCutoff，严格小于阈值时舍弃。当前直接绘制或早期深度组合 SHALL 使用相同采样、抛弃和光栅覆盖，保持遮挡结果一致。受支持的 BLEND 交由单独的颜色合成合同处理。

#### Scenario: See a rear primitive through the same mask holes in both pass arrangements

- **WHEN** 一个包含阈值下方和恰在阈值上的 alpha 样本的前方 MASK Primitive 遮挡后方 OPAQUE Primitive
- **THEN** 只有阈值下方样本露出后方颜色及深度，等于阈值的样本保留前方结果，合并绘制与独立深度加颜色得出相同可见表面

### Requirement: Derive one core metallic-roughness surface response

核心静态表面 SHALL 从有效的线性基色、金属度及感知粗糙度派生共享着色参数。漫反射色为 `baseColor × (1−metallic)`，`F0 = mix(0.04, baseColor, metallic)`，核心 `F90 = 1`。连续因子变化 SHALL 通过材质数据生效，同一绘制布局 SHALL 使用同一份求值和着色程序。材质通道预览中的 G 保留贴图与因子的感知粗糙度乘积。

#### Scenario: Use dielectric, metallic and mixed values from one material layout

- **WHEN** 同一布局对同一非白基色分别使用金属度 0、1 和一个中间值
- **THEN** 介质的 F0 为 0.04 且漫反射包含完整基色，金属的 F0 等于基色且漫反射为零，中间值按线性金属度混合，各次求值使用同一程序

### Requirement: Filter geometric roughness once for core shading

核心粗糙度 SHALL 基于单位几何法线的屏幕导数进行过滤，在选定精度下将过滤后的感知粗糙度限制在正下限至 1，再平方得到微表面粗糙度。光栅片元的导数 SHALL 在逐片元覆盖分歧前取得。着色法线 SHALL 使用已声明的静态切线与双面合同。过滤所得参数 SHALL 供后续求值直接消费一次。

#### Scenario: Broaden a highlight from geometric normal variation

- **WHEN** 两个样点有相同的输入粗糙度，其中一个位于平坦几何，另一个的几何法线有已知屏幕变化量，且样点的输入粗糙度足以观察过滤差异
- **THEN** 有法线变化的样点得到可由所选过滤模型计算的更大微表面粗糙度，材质通道预览仍显示原感知粗糙度，MASK 的可见轮廓保持覆盖合同

### Requirement: Evaluate the shared core BRDF in a defined measure

核心镜面响应 SHALL 使用 GGX NDF、完整的 height-correlated Smith visibility 和 Schlick Fresnel，漫反射 SHALL 使用 Lambert。响应以单位立体角的 BRDF 值交付，Smith visibility 含微表面分母，入射余弦由外层光照或半球积分乘一次。入射方向在着色表面半球外时贡献为零。支持的粗糙度下限、掠射方向和未定义半角 SHALL 产生有限结果。

#### Scenario: Resolve roughness and angular limits

- **WHEN** 核心表面输入粗糙度为 0 或 1，且使用有效法线，分别在正入射、掠射、表面下方和半角退化的方向上求值
- **THEN** 结果分别符合有下限的 GGX 响应、共享掠射约定和零半球外贡献，退化半角的镜面贡献为零，各分量有限

### Requirement: Apply the core DFG encoding and energy response

对于与样点的视角和过滤后感知粗糙度匹配的有效 Filament DFG 值，核心模型 SHALL 以 `R=B`、`G=A+B` 解释 split-sum 系数，取 `E=mix(R,G,F0)`。镜面多散射近似 SHALL 使用 `C=1+F0×(1/G−1)`，间接漫反射预算 SHALL 使用 `1−E`。共享求值 SHALL 交付明确的单次散射和对应能量项，补偿的镜面响应使用一次 C。

#### Scenario: Interpret distinct directional reflectance channels

- **WHEN** 一个核心表面提供来自同一模型的有效 DFG 样点，R 和 G 不同且 F0 的至少一个颜色分量在 0 与 1 之间
- **THEN** 方向反照率、镜面补偿和间接漫反射预算分别符合该 R/G 编码与 F0，各颜色分量可独立对照 CPU 参考

#### Scenario: Integrate a perfectly reflective rough metal in a white furnace

- **WHEN** 理想白色金属在单位均匀半球入射辐亮度下，使用匹配视角和粗糙度的有效 DFG 样点求值
- **THEN** 漫反射为零，单次散射方向反照率符合独立参考积分，补偿后积分在约定容差内接近 1

### Requirement: Derive the shared opaque IOR and specular response

IOR/specular 表面 SHALL 从同一有效材质和几何求得基础波瓣。介质强度为 `specularFactor × specularTexture.A`，线性介质颜色为 `specularColorFactor × decodeSrgb(specularColorTexture.RGB)`，缺席纹理的乘数为 1。普通 IOR 的基准反射率为 `((ior−1)/(ior+1))²`。兼容 IOR=0 的基准 Fresnel 恒为 1，再应用 specular 强度和颜色。介质 F0 为基准反射率乘颜色、逐通道限制上界为 1 后乘强度，F90 为强度。金属波瓣的 F0 来自有效 baseColor，F90 为 1。

直接光 SHALL 用介质 Fresnel 最大颜色分量的补数缩放介质 Lambert 项，并按有效 metallic 混合完整的介质及金属响应。金属镜面贡献独立于介质 IOR、specular 强度与颜色。法线、粗糙度过滤、微表面量纲、几何覆盖和预曝光沿各自的共享合同。数值调节 SHALL 作用于同一已启用的材质 profile。

#### Scenario: Resolve dielectric endpoints and the metal boundary
- **WHEN** 相同几何受固定直接光照射，分别使用缺省扩展值、不同 IOR、有色 specular、零强度及 IOR=0，且有纯介质、纯金属和一个中间金属度的对照
- **THEN** 可辨别的正入射与掠射样点符合标准端点和介质能量分配，零强度给出介质漫反射，兼容值产生指定的角度响应。纯金属输出与介质参数无关，中间金属度按两完整波瓣的比例响应

### Requirement: Evaluate clearcoat over the intact base surface response

清漆表面 SHALL 由有效 `clearcoatFactor × clearcoatTexture.R` 取得层强度，由 `clearcoatRoughnessFactor × clearcoatRoughnessTexture.G` 取得上层感知粗糙度。粗糙度 SHALL 沿共享过滤与下限一次派生至各自的微表面参数。清漆法线 SHALL 使用自己的线性向量、scale、有效 UV 与手性，缺席时使用经过面向处理的未贴图几何法线。基底法线、粗糙度和 IOR/specular 继续单独按其槽求值。

清漆 SHALL 使用 IOR 1.5 对应的中性 F0=0.04、F90=1 和取自清漆法线的出射 Fresnel。有效层权重为强度乘该 Fresnel。直接光 SHALL 以该层权重加上可见清漆 GGX 镜面，以权重余量缩放完整的基底直接响应。基底和清漆使用各自的入射余弦，清漆镜面受实际几何及自身半球可见性约束。光源、衰减和阴影按同一几何输入消费。清漆权重为零时 SHALL 交付对应未覆层基底的受光响应。

受光输出中的基底自发光 SHALL 使用相同的出射透过率，并在共享工作色域施加一次预曝光。清漆层 SHALL 以原有核心或 IOR/specular 基底为输入，两个 IOR 的 Fresnel 参数分别由所属层确定。生效的 sheen SHALL 先与该基底合成，再随完整下层受清漆透过率调制。

#### Scenario: Distinguish base and coat normals at the geometric horizon
- **WHEN** 同一可见表面以非对称方式扰动基底和清漆法线，包含缺席清漆法线的对照以及光线越过几何半球的样点
- **THEN** 基底贴图只改变基底框架，独立清漆的高光随清漆框架，缺席清漆贴图时其方向来自未扰动几何法线。超出清漆可见半球的方向交付有限结果且无清漆镜面贡献

#### Scenario: Composite direct lighting with independent base and coat inputs
- **WHEN** 核心或 IOR/specular 基底使用同一灯光和几何，分别以零清漆、有效清漆及改变基底 IOR 或 specular 的组合渲染
- **THEN** 零强度响应与对应基底相符，有效清漆按层权重衰减完整基底并交付单独的镜面。改变基底 IOR 或 specular 时，清漆的固定 Fresnel 保持一致

#### Scenario: Attenuate the emissive base at the coat view angle
- **WHEN** 无灯无环境的可见自发光表面在正视及斜视下分别使用零清漆和有效清漆，并改变一次曝光
- **THEN** 工作色中的发射按相应清漆出射透过率变化，所选角度的亮度比符合清漆 Fresnel，曝光只缩放一次已合成的发射

### Requirement: Evaluate the normalized shared sheen layer over the base response

标准 sheen 的有效颜色 SHALL 使用线性 RGB，感知粗糙度 SHALL 由对应因子与线性数据通道取得，并沿共享几何过滤与下限推导独立的 sheen 微表面参数。sheen SHALL 用面向一致且处理过法线贴图的基底法线，通过 Charlie NDF 和 Neubelt visibility 计算波瓣。逐灯贡献 SHALL 受几何和着色半球约束并使用同一光源衰减和阴影语义。

设 `S` 为 sheen 线性颜色，`Eraw` 为实际视向和过滤后粗糙度的匹配 Charlie/Neubelt 方向反照率。直接 sheen SHALL 按 `1/max(1,Eraw)` 归一，间接 sheen SHALL 使用 `min(Eraw,1)`。直接及间接基底受光 SHALL 使用同一 NoV-only 权重 `1−max(S)×min(Eraw,1)`。有效颜色为零时 SHALL 交付对应下层的受光。基底含 IOR/specular 时 SHALL 保有其介质与金属含义。

清漆 SHALL 在 sheen 与基底受光合成后按原有清漆出射权重处理完整下层。发射 SHALL 遵循其原有的清漆透过率与预曝光合同。各层光照权重 SHALL 在工作色限幅前生效。

#### Scenario: Shade the finite grazing lobe with the correct angular measure

- **WHEN** 同一布料标样采用不同的微表面粗糙度，包括触发共享下限的输入，并比较正视、掠射和越出几何半球的灯光方向
- **THEN** 正向样点符合配套 Charlie/Neubelt 方向反照率的受限响应，贡献有界且有限。越出几何半球的灯光方向交付零 sheen 贡献，源粗糙度保有原值

#### Scenario: Composite a sheen layer between the base lighting and clearcoat

- **WHEN** 同一 Directional 或有限局部灯使用零 sheen、彩色 sheen、含 IOR/specular 的基底和位于绒光上的清漆，另有仅发射的对照
- **THEN** 零 sheen 恢复对应基底。有效 sheen 先改变基底受光预算并交付镜面绒光，然后被清漆透过率衰减。仅发射的输出按原有清漆权重与一次预曝光交付

### Requirement: Resolve the anisotropic axes in the effective surface frame

方向槽 SHALL 用自己的有效 UV、采样器、仿射变换及梯度进行线性采样。RG SHALL 从 [0,1] 映射为 [-1,1] 的二维方向并归一，B SHALL 乘材质强度得到有效强度 `s`。缺席方向槽或采样方向退化时，旋转前的方向取 +T。缺席方向槽的强度乘数为 1。采样取得的方向 SHALL 在 Primitive 的切线空间应用正向 `anisotropyRotation`，贴图变换作用于采样坐标。方向槽与基底 normal 采用不同有效 UV 时，二者 SHALL 按各自坐标取样并使用同一基础切线空间解释向量。

有效方向 SHALL 由已校验的原始 T、`cross(N,T) × tangent.w` 映射，经实例仿射的线性部分进入世界空间，再相对带 normal map 和面向的着色法线正交化。垂直粗糙度轴 SHALL 在同一半球框架内重建。基底 normal 的纹理变换、实例 determinant 及背面处理 SHALL 与既有几何合同一致。插值或法线投影使各向异性轴不可定义的像素 SHALL 使用有限的等向基底响应。

#### Scenario: Distinguish image addressing from material direction rotation

- **WHEN** 基底 normal 使用 UV0，方向图以变换 UV1 采样不同的 RG/B 纹素，并改变一次材质旋转
- **THEN** 方向图读到预计的线性通道，+T 或已编码方向按正弧度朝 +B 转动。纹理变换与材质旋转分别反映在采样位置和高光轴

#### Scenario: Follow mirrored corners and non-uniform instance axes

- **WHEN** 带前后可见标记的拉丝标样使用斜向 RG 或材质角，在独立改变 UV 手性、负 determinant 和非均匀缩放的实例上取样，并用非平坦的基底 normal 对照
- **THEN** 正、背面高光轴与各自几何和着色法线的世界方向相符，镜像接缝和实例变换按各自的手性起作用，面向只作用一次

### Requirement: Evaluate the anisotropic GGX base response

各向异性镜面 SHALL 在共享感知粗糙度过滤和下限之后，从 `alpha=p²`、`alphaT=mix(alpha,1,s²)`、`alphaB=alpha` 得到两轴参数。方向、垂直轴和同一个着色法线的投影 SHALL 输入各向异性 GGX NDF 与高度相关 Smith visibility。visibility 含微表面分母，光照外层乘一次入射余弦。Fresnel、漫反射、金属混合、发射、光衰减及阴影继续按对应核心或 IOR/specular 基底合同求值。

`s=0` 或两轴粗糙度相等时，镜面 SHALL 收敛到对应的等向响应。粗糙度下限、掠射与退化半角 SHALL 交付有限结果，并沿用共享半球判断。

#### Scenario: Compare distinguishable anisotropic light samples and isotropic limits

- **WHEN** 固定同一几何、灯光和 F0/F90，比较方向强度中间值、旋转四分之一圈及零强度，并在最小与最大粗糙度取代表性正向和掠射样点
- **THEN** 两主轴光瓣与采用标准双轴粗糙度的独立数值参考一致，旋转交换主轴，零强度和等轴边界恢复等向结果，合法边界输出有限

### Requirement: Sample the standard thin-film strength and thickness

薄膜 SHALL 用线性 `k = iridescenceFactor × iridescenceTexture.R` 计算片元强度，缺席强度纹理取 1。厚度 SHALL 以 nm 通过 `mix(minimum, maximum, iridescenceThicknessTexture.G)` 求值，缺席厚度纹理取 maximum。两个槽 SHALL 独立应用其采样、有效 UV 和变换。G=0 对应 minimum，G=1 对应 maximum，反向端点也遵循此映射。薄膜采样 SHALL 使用共享基底表面框架并保持相同的覆盖、几何法线和过滤后粗糙度语义。

#### Scenario: Preserve channel, UV and endpoint direction in the sampled film

- **WHEN** 两个槽共享 R、G、B、A 可区分的测试图像，并以各自 UV 设置命中已知纹素，厚度在反向端点间取 0、1 及中间采样，另有缺席厚度图的对照
- **THEN** 各片元薄膜强度和厚度匹配独立线性 R/G 参考。缺图对照使用 maximum，纹理变换只作用于相应槽的坐标及采样梯度

### Requirement: Evaluate thin-film Fresnel within the base lighting response

薄膜颜色 SHALL 采用固定的双阶光谱灵敏度近似，根据薄膜 IOR、折射角、nm 光程和基底端点的 F0 得到有限的线性 RGB Fresnel。直接光在共享 GGX 波瓣用对应灯的 `LoH` 求薄膜 Fresnel，分别与未覆盖的介质和金属 Fresnel 按采样强度混合，再按有效 metallic 合成。介质薄膜使用含标准 IOR、specular 颜色及强度的 F0，金属薄膜使用有效线性基色，介质强度不得再次缩放薄膜结果或影响金属。基底 IOR=0 SHALL 继续使用现有兼容模式的派生值。粗糙度过滤、D/V、半球、阴影和预曝光遵循共享光照合同。

薄膜介质漫反射 SHALL 使用反射最强通道的标量能量预算，保留无薄膜端点采用的核心或 IOR/specular 漫反射行为。片元强度或厚度为零时 SHALL 完全恢复对应未覆膜响应。支持的掠射、近全反射 F0 及有限极值 SHALL 产出有限结果。清漆联用时 SHALL 在薄膜基底外按现有的独立清漆波瓣和透过率合成，使用清漆的法线、粗糙度、固定 IOR 及对整个下层含发射的出射衰减。薄膜仅调制基底反射与介质漫反射预算。

#### Scenario: Resolve thickness and incidence before mixing the metallic endpoints

- **WHEN** 在固定几何与视线下改变灯方向使 LoH 可区分，比较两个厚度、彩色非单位 specular 的介质、金属及一个中间金属度，另取零薄膜或零厚度及一个有效极值
- **THEN** 直接色与所选光谱及 GGX 参考相符，介质的漫反射预算随强度变化，纯金属与介质输入无关，零效果样点恢复基底，极值结果有限

#### Scenario: Preserve separate coat and substrate responses

- **WHEN** 同一含薄膜、非零发射的表面用独立清漆法线，以零清漆及非零清漆分别受光，并使用一个仅发射的对照
- **THEN** 改变薄膜厚度会改变基底反射，清漆波瓣保持自己的 Fresnel 和方向。相同的清漆透过率衰减全部基底响应与发射，薄膜本身不改变发射

### Requirement: Evaluate linear coverage for sorted alpha blend

核心 BLEND 的覆盖率 SHALL 是有效 baseColor 因子 alpha、顶点颜色 alpha 和所选基色纹理 alpha 的线性乘积。缺省顶点或纹理 alpha 取 1。基色的 RGB 继续按原有颜色域解释，覆盖率使用同一 UV 集、纹理变换和采样器。覆盖率为零时保持目的值，正覆盖率进入连续混合。`alphaCutoff` 只作用于 MASK。

BLEND SHALL 先沿共享核心或 Unlit 表面求得适用的未预乘颜色，再以覆盖率预乘完整 RGB。该覆盖率只控制合成，BRDF 参数及光学透射量各有其自身语义。实例顶点、法线与切线框架、负 determinant 的绕序变化、单面背面剔除及双面背面翻转 SHALL 沿用共享几何合同。纹理梯度须在会使相邻片元分歧的覆盖与材质分支之前取得。

#### Scenario: Blend a texture and vertex coverage product below the mask cutoff

- **WHEN** 同一 Primitive 的有效基色因子、顶点和纹理提供彼此不同的 alpha 值，含零与正值样点，并用同一较高的 cutoff 对照 BLEND、MASK 与 OPAQUE
- **THEN** BLEND 的零样点保留目的色，正样点按线性乘积合成。MASK 阈值以下裁掉、阈值处全覆盖，OPAQUE 使用几何覆盖。纹理 RGB 遵循其 sRGB 解码，alpha 乘积可由原有线性输入复算

#### Scenario: Use the same facing and normal frame for blended instances

- **WHEN** 镜像缩放的同一实例使用带法线贴图的 BLEND，分别采用单面和双面材质从其实际背面观察
- **THEN** 单面样点保留背景，双面按共享框架和一次背面翻转的光照结果合成，两个样点均保留上游深度和表面分类

### Requirement: Divide the dielectric base response independently of coverage

受支持的薄壁透射 SHALL 以有限的 `transmissionFactor * transmissionTexture.R` 决定光学分量。采样使用该槽有效 UV、变换、sampler 及线性解码，纹理梯度在片元分歧前形成。OPAQUE SHALL 提供完整覆盖，MASK SHALL 沿实际基色 alpha 与 cutoff 决定整像素接受，双面法线与镜像绕序沿共享几何合同。透射率与基色覆盖独立。

共享表面 SHALL 保留介质 IOR/specular 和金属镜面各自反射响应，将介质的剩余基底响应按 `1-t` 和 `t` 分给漫反射和薄壁透射。透射使用同一有效线性基色 tint 与 `1-metallic`，直接光和间接光各使用相应的角度或方向能量预算。零透射及纯金属保有现有非透射受光端点。IOR=0 SHALL 先使用介质 Fresnel 兼容值 1 再结合 specular，普通 IOR 使用原有合法区间。自发光沿自身预曝光合同。

#### Scenario: Vary transmission without changing the coverage or reflection

- **WHEN** 同一有覆盖像素分别取零、部分和完全透射，另有相同基底的纯金属、MASK 孔与阈值像素作对照
- **THEN** 零值回到既有基底，透射和剩余漫反射按有效介质份额移动，反射与发射保持各自响应。纯金属的色和遮挡符合原金属端点，孔与阈值样点只受有效 alpha 判定

#### Scenario: Resolve dielectric IOR and specular boundary values

- **WHEN** 独立比较缺省 IOR、IOR=1、兼容 IOR=0 及带 specular 强度和颜色的标准值，使用可辨识的掠射、法向及部分金属对照
- **THEN** 有限结果符合各介质 Fresnel 及金属混合，兼容值使用其既定端点。随着透射率变化，反射全能量和基底剩余能量各自符合独立预算

### Requirement: Derive a world path from the instance and mesh thickness

有活动透射的选定体积 profile SHALL 以 `thicknessFactor * linearG` 求 mesh 空间厚度，指定槽使用自身有效 UV、纹理变换和 sampler。无厚度图时因子直接给出厚度。体积出射近似 SHALL 从当前相机方向、定向表面和有效 IOR 求 Snell 位移，按该实例的 world 线性变换列长估计世界光程和出口。等比缩放 SHALL 使世界光程成比例，非等比使用已声明的分量尺度近似。衰减距离 SHALL 保留原世界单位。IOR=1 直通，IOR=0 沿兼容 Fresnel，仍有有效透射时使用该模式的直通方向。

有效正厚度体积边界 SHALL 按真实几何正面及镜像绕序绘制，其剔面独立于来源的 doubleSided。正因子但厚度采样为零时位移和光程为零，Draw 的边界合同仍适用。整体零厚度和已有薄壁配方 SHALL 沿原薄壁方向与覆盖。活动体积使用有效的 per-instance 世界变换，无法表达体积光程的剪切 SHALL 按 View 合同报告薄壁回退。

#### Scenario: Vary absorption with authored thickness and effective instance scale

- **WHEN** 两个等比实例共用有限衰减距离 1 m 的有色材质，并分别产生 1 m 和 2 m 光程，另有旋转后的非等比、镜像、零厚度和纹理 G=0 的对照
- **THEN** 两等比实例的透过率分别为线性衰减色及其逐分量平方，衰减距离保持 1 m，非等比光程符合列长近似。镜像几何正面和两个零光程来源各符合自身覆盖合同

### Requirement: Attenuate only radiance transmitted within the volume

在世界光程 `d`、有限世界衰减距离 `D` 和线性衰减色 `c` 下，体积 SHALL 以逐分量 Beer–Lambert `c^(d/D)` 衰减透射辐亮度。零光程或无限距离的透过率 SHALL 为全 1。正光程、有限距离时，零颜色通道的透过率为 0，颜色为 1 的通道保持 1。有效端点的透过率 SHALL 有限且在 [0,1] 内。无限衰减距离时，正厚度仍可改变间接取样位置和逐灯出口。

体积透过率 SHALL 仅加权共享基底中穿过介质的直接及间接项，乘一次。正厚度的吸收 SHALL 保留正光程语义及其长度比，包括世界位移小到无法改变投影位置的情况。吸收 SHALL 与照明倍率合成后保留可由 HDR 工作域交付的贡献。表面反射及剩余漫反射、自发光与几何覆盖依据各自既定合同。t=0 或无介质份额的片元保有原非透射能量端点。

RGB 质量 SHALL 以共享厚度和同一世界变换为每个通道求对应折射路径长度 `d_i`，使用 `c_i^(d_i/D)` 加权该通道一次。直接和间接透射 SHALL 消费相同的波段路径及吸收约定。零光程、无限距离与黑色通道沿各自既定端点交付。

#### Scenario: Isolate the absorbed energy from surface response

- **WHEN** 保持同一体积、相机和透射因子，只改变衰减色或有限/无限距离，场景含可独立测得的背照或背景、正面反射、自发光和 MASK 阈值对照
- **THEN** 透射差值沿解析光程与线性颜色衰减，反射和发射保持其自身响应。零色、白色和无限距离得到各自有限端点，深度及覆盖只随实际几何和 alpha 合同变化

#### Scenario: Preserve attenuation when intermediate FP32 values are too small

- **WHEN** 同一线性正 G 将一组位移缩入次正规范围而两组光程与距离之比相同，或将强度增至 2^124 倍的局部灯透过率设为 2^-128
- **THEN** 前者保持相同的逐通道透射，包含黑色零通道。后者的可表示 HDR 背照是单位透过率原灯对照的 1/16

#### Scenario: Absorb each channel over its own scaled path

- **WHEN** 倾斜入射的非等比体积取得三个不同的有效世界光程，使用相同的有限世界距离和非单位线性衰减色，并比较无限距离与单 IOR 对照
- **THEN** RGB 每分量的有限/无限透射比符合各自路径，单 IOR 各分量沿中心路径按色衰减。世界距离、几何覆盖与独立表面响应按原合同交付

### Requirement: Resolve two bounded dispersion qualities from the dielectric volume

正常单样本 Physical Lighting SHALL 使用两档色散质量。Single IOR SHALL 使用原有效中心 IOR 的一个体积路径。RGB 在当前 Draw 准入体积、色散为正、有效中心 IOR 大于 1 且存在数值可区分的波段时 SHALL 按 Arch 8.5 的有限近似求 R/G/B。给定中心 `n` 和色散 `s`，`h=(n-1)*0.025*s`，三波段为 `(max(1,n-h),n,n+h)`。超过交付表示范围的蓝端派生值 SHALL 饱和到 FP32 最大有限值。原场景数值保持原有单位及范围。

RGB SHALL 按各自波段 IOR 采用现有 Snell、体积出口和 IOR 调制粗糙度合同。粗糙度、路径和透过率用于各波段实际透射，基底中心 IOR 的 Fresnel 与能量预算仍用于既有反射和透射份额。三个通道分别取得各自的透射分量，保持基底反射、自发光、剩余漫反射和覆盖各自的响应。

零色散、IOR=0 的兼容模式、IOR=1、派生波段无法区分的有效值及 Single IOR SHALL 走原单 IOR 体积端点。整体零厚度或实例退至薄壁时 SHALL 按原薄壁求值。单片元厚度 G 为零时采用原零光程响应，有效透射或非金属介质份额为零时原非透射端点生效。这些情况只执行相应原路径的查询。

#### Scenario: Separate the finite bands and keep the original optical endpoints

- **WHEN** `ior=1.5`、`dispersion=20` 的活动体积依次使用 RGB、Single IOR，另有 `dispersion=80`、零色散、IOR=0/1 与零厚度 G 的对照
- **THEN** 首个 RGB 体积带的 IOR 为 1.25/1.5/1.75，强色散对照的红端为 1，绿蓝仍按模型分离。Single IOR 与零色散使用原中心响应，其余端点按各自原路径交付有限结果
