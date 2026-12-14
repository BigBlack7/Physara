# Design

## Context

基线 `v2.0@9d0aa7f` 已交付 D13-T03。`GltfData` 解析透射配方，`GltfImport` 汇总固定源状态，`SceneMaterial` 合成实例有效值，`StaticDraw` 将薄壁批次交给共享 Refractive 阶段。`StaticForward` 生成接口现有 16 个材质纹理槽。`EvaluateThinIndirect` 在片元位置查透明前背景，`EvaluateDirect` 从同一表面位置查询薄壁两侧的灯。Refractive 附件深度由透明前 D32 初始化，原 D32 已能独立交付给表面消费者。 [前置设计](../2026-11-30-add-transmission-refraction/design.md) · [提案](proposal.md)

## Goals / Non-Goals

**Goals**

- Scene 的有效光学配方、实例的世界变换和 View 的实际输出各自有明确所有者。直接与间接透射以同一个片元出口和衰减结果为输入。
- 利用既有静态批次、冻结全灯表、背景 mip、后段 D32 和提交门槛。正常颜色、诊断和准备失败各保有真实身份。

**Non-Goals**

- 体积质量范围为从外部观察静态闭合介质的单界面、给定厚度近似。内部观察、多层介质跟踪、背面求交、体散射、焦散和有色投影属于此质量范围之外。D13-T05 和 D13-T06 的交付边界见提案。 [透明合同](../../../../Docs/Architecture/Shading.md#transparency)

## Decisions

### 1. 资产保留标准配方，实例以同一规则解释覆盖

`ModelMaterial` 增加 typed volume 字段及声明和省略原因。厚度因子缺省 0，独立 `VolumeThickness` 线性数据槽读取 G、无图乘 1。衰减色缺省白色并限制在线性 [0,1]，衰减距离缺省无限，显式值为严格正且能交付 FP32 的世界米数。外部数值先校验原值及窄化结果，避免正常正长度被窄化成具有另一语义的零。保留槽沿 `ImageUse`、有效 UV0/UV1、sampler、槽变换和固定依赖身份验证，允许同源图像的 sRGB 与线性用途并存。体积距离无穷或衰减色为白时，正厚度仍可改变折射出口。 [Khronos Volume 字段](https://github.com/KhronosGroup/glTF/blob/7cee0fcddd5730e90d488bfb5aa2e52171483dde/extensions/2.0/Khronos/KHR_materials_volume/README.md#properties)

先处理原有有限配方的 transmission；volume 以同一材质保留的标准 transmission 作为本产品依赖。源排斥对声明生效，覆盖默认和零值。required 依赖无法实现时拒绝相应候选，optional 只在有可用回退时省略 volume 及其专用依赖，保留材质定位原因。透射声明保留但其响应为零时，合法 volume 字段和槽可以保留且报告无活动效果。零厚度、零透射或可确定的纯金属在准备时不产生体积需求，存在活动纹理仍以潜在响应准备。D13-T03 的 lit OPAQUE/MASK、核心或 IOR/specular 有限组合适用本包，同场材质各自走所属着色路径。

`SceneMaterial` 使用现有类型化编辑、稀疏合成和事务校验。Scene v1 使用 `thicknessFactor`、`attenuationColor`、`attenuationDistance` 和纹理槽 `volumeThickness`。外层 optional 表达继承，距离值内部表示正数或无限。Scene 与 GPU 编码消费类型化的距离。Scene 文档里缺席是继承，`null` 是显式无限。glTF 源的缺省字段提供无限，显式 `null` 在该数字字段非法。Inspector 对厚度、衰减色通道和距离确认完整草稿及有效范围，再提交编辑。衰减色和 Scene v1 使用同一双精度范围，在窄化为 float 字段前校验。距离框用占位提示显示当前无限状态，恢复继承与设置无限各有单独操作。 [Scene 文档合同](../../../../Docs/Architecture/Scene.md#asset-persistence) · [实例规格](specs/editor-domain-edits/spec.md)

### 2. 从有效世界变换估计一次体积出口<a id="volume-exit"></a>

在 Draw 准备阶段从冻结 `worldFromLocal` 的 double 线性列求 `s = (|col0|, |col1|, |col2|)`。使用归一化列的无量纲内积判断相互正交。阈值取 binary32 epsilon 的 8 倍，以容许可交付矩阵的正交舍入。层级中父级非等比缩放和子级旋转可能产生真实剪切，即使各自是合法 TRS。现有对象帧失效沿原拒绝路径；具有合法普通表面但剪切或光程尺度超出可交付范围的实例记录局部原因并采用薄壁。镜像仍按原 winding/handedness 处理，列长为正。该判断随有效世界变换或固定源解释改变，结果属于实例 Draw，渲染共用源的另一实例不受影响。 [实例变换](../../../../Docs/Architecture/Shading.md#geometry) · [世界光程合同](../../../../Docs/Architecture/Shading.md#transparency)

在通过覆盖的片元使用既有 UV 梯度取厚度，`h = thicknessFactor * linearG`。取朝向观察侧的框架生成 `r = refract(-V, N, 1 / ior)`，透视和正交共享表面的 V 定义。着色法线失去几何侧有效性时沿定向几何法线求有限折射方向。IOR=1 方向直通；IOR=0 沿兼容 Fresnel，仍有透射余量时采用直通方向。以 `offsetWorld = h * (s ⊙ r)`、`d = length(offsetWorld)` 估计出口位移和光程。等比 `s` 时光程为 `h*s.x`，非等比按 Khronos 示例的列长分量近似，旋转后的非等比对象仍是近似。世界衰减距离独立保留。顶点或对象数据传实际实例尺度，材质行继续保留原始 mesh 长度。体积边界从外部绘制几何正面，活动边界按现有镜像规则剔面并忽略 doubleSided。正因子而 G=0 的片元沿零位移、零吸收求值，边界剔面仍由 Draw 决定。 [项目所选尺度近似](../../../../Docs/Reference/Filament/CompositionAndDisplay.md#f12) · [固定逐灯示例](https://github.com/KhronosGroup/glTF-Sample-Renderer/blob/5650e2c8958801445ac0b38937a83984e3a6b278/source/Renderer/shaders/pbr.frag#L315-L326) · [标准体积边界](https://github.com/KhronosGroup/glTF/blob/7cee0fcddd5730e90d488bfb5aa2e52171483dde/extensions/2.0/Khronos/KHR_materials_volume/README.md#extending-materials)

光程复用为透射乘数 `T = exp(log(c) * (d / D))`，`c` 为线性衰减色，`D` 为世界衰减距离。轴向厚度、折射向量和正线性 G 按二进制尾数及指数合成。位移编码回世界坐标，光程另从共享指数与缩放后的向量长度计算，由此保留位移下溢时的正光程和长度比。零光程与无限距离使用单位透过率。有限距离下黑通道编码为零尾数，白通道为 1。其余通道在对数域求 Beer–Lambert，并将结果保留为尾数及整数指数。共享片元结果携带出口位移、折射方向及该透过率。指数限幅只在与照明合成后也低于 HDR 工作域的范围发生。 [Khronos 吸收定义](https://github.com/KhronosGroup/glTF/blob/7cee0fcddd5730e90d488bfb5aa2e52171483dde/extensions/2.0/Khronos/KHR_materials_volume/README.md#attenuation)

### 3. 光照与背景均消费同一光程

GPU 行对有限距离保存世界米数的 `log2(D)`，对各正颜色通道保存 `-ln(c)`。黑色通道有独立编码，无限距离编码为零光学厚度。片元在有效位移下用最大分量求 `log2(d)`，在指数域合成长度比。这样，正距离的极小值仍能传递到 Beer–Lambert，非零颜色的对数由已校验的 CPU 值产生。超出可稳定计算的实例轴向位移范围走既定薄壁回退。

正常 Physical Lighting 的 View 对可见体积入口按各轴最大厚度位移扩展并合并包围盒。Draw 与范围准备共用实例列长、剪切和轴向厚度准入。有限灯影响球接触主视锥或出口包围盒时进入同一原序灯表。局部影图按自身有效远端检查两类接收域。聚光将出口盒裁至影响球的外包盒并归一到灯心相对坐标，复用常规接收视锥的外锥支持查询。确认两类接收域均与有限外锥分离后，规划在选择层边长和分配预算前记录无接收覆盖。阴影计划按灯身份选择 caster，片元按实际范围和锥角计算光照。 [逐灯规格](specs/punctual-lighting/spec.md) · [阴影准入](specs/shadow-planning/spec.md)

`EvaluateDirect` 从入口计算现有反射与漫反射。体积背侧 BTDF 在估计出口求点光和聚光的朝灯方向、实际米制距离、范围及锥角。方向灯保持其方向。出口位移沿相对位置的第三段传递，主差值先抵消该位移，再合回低位余量，保留大光程旁的短灯距。入口与出口分别计算各自入射权重并查询对应几何侧的常规阴影。GGX 波瓣共用同一 IOR 粗糙度调制和背侧余弦合同。逐灯透射在工作域缩放前合并透过率、灯强、逆平方距离及预曝光的指数，保留最终可表示的 HDR 贡献。 [项目光照合同](../../../../Docs/Architecture/Shading.md#lighting) · [逐灯出口参考](https://github.com/KhronosGroup/glTF-Sample-Renderer/blob/5650e2c8958801445ac0b38937a83984e3a6b278/source/Renderer/shaders/pbr.frag#L315-L326)

间接项以本轮 `clipFromOrigin` 投影眼点相对的 `P + offsetWorld`，按主 View NDC、左上矩形和正 w 计算背景样本。零光程直接回到薄壁像素中心与过滤。正光程的出口范围检查使用矩阵深度行与齐次行的乘加误差尺度，保留可用的远平面与天空。有效中心按当前绝对像素从同一冻结的透明前 D32 读取单个样本。其 Reverse-Z 深度在舍入容差外明显近于出口时走环境，中心越界或不可投影也走环境。粗糙 mip 和边缘 footprint 沿 D13-T03 的实际矩形、LOD 和权重，环境退路使用界面折射方向与匹配预滤波资源。屏幕项使用已经预曝光的背景，环境项合并源辐亮度与环境倍率的指数。二者各自应用有效基底透射预算和同一 `T` 后相加。漫反射的 `1-t`、反射、AO 和发射沿各自域。 [坐标合同](../../../../Docs/Architecture/Runtime.md#conventions) · [透明背景](specs/static-forward-rendering/spec.md)

### 4. 保留共享后段的资源与接受边界

在原 Refractive 后段保持一份背景、一份可写的后段 D32 和一条确定的覆盖次序，允许该批次表混有薄壁和体积。体积读的是生成背景时的透明前 D32，声明实际 depth aspect 的 sampled access，校验设备格式与绑定能力；后段写入仍是独立的 copy 目的。透明前 GBuffer/SurfaceAux、普通 BLEND 和后段 D32 的角色沿既有合同。用已冻结的活动体积 Draw 驱动上述深度读取，避免使 thin-only 候选依赖额外输入。零透射和无合格 Draw 按原工作集分支。体积的出口只参与颜色查询，覆盖和写后段深度来自实际光栅入口。 [核心表面合同](../../../specs/core-gbuffer/spec.md) · [View 规格](specs/view-preparation/spec.md)

体积额外使用厚度槽、实例尺度及原深度取样，按物理/IBL 与阴影开关在现有 Refractive 家族旁登记有限体积角色。常量强度、距离及纹理有无均走材质数据。让薄壁角色的依赖保持可独立准入。`StaticForward` 生成定义同时更新材质槽数、步幅和消费者；扩大前缀槽数时核对材质相等性、UV 标记、稀疏槽掩码、对象/材质缓冲区边界与驻留键。冷包、热候选和包含两种角色的实际帧需在现有 Shader 工作预算内完整准备。用实际包代范围测量共驻，若需要容量修订，以实测和有限上界记录。体积是否参与由具体目标、冻结源及其实际程序确认，混合帧中的薄壁和体积各登记自己的 Shader 身份。剪切退路在当前正常票据标明薄壁和体积受限的原因；准备失败、另一路 View 或诊断不能生成当前体积交付凭据。 [Shader 准入](specs/shader-generation-reload/spec.md) · [编辑回执](specs/editor-domain-edits/spec.md)

## Risks / Trade-offs

- 世界光程与场景缩放混淆 → 用相同源的等比缩放做 `T(D)=c`、`T(2D)=c²`，再用旋转非等比和层级剪切区分列长近似与错误的材质共享。
- 同一介质的反射、自发光或覆盖被误乘衰减，或灯在入口范围外被提前裁掉 → 原生 HDR 辅以受控灯和曝光对照，分别观察来自出口与入口的信号，配对读取覆盖及两份深度。
- 投影中心取到透明前前景或背景 mip 的边界颜色 → 中心按原深度拒绝前景，矩形边缘按已有权重过渡。粗糙足迹仍可能混入邻近不透明像素，单层屏幕背景的可见范围是质量上限。
- 新材质行、深度访问及 Shader 包可能碰到设备或准备预算 → 用实包布局、反射、设备采样准入及冷热切换验证。单条受影响 View 的失败保留可追溯的先前结果。

## Migration Plan

使用新接口时随正式构建重生成对应 Shader 包。旧 Scene v1 的字段缺席继续继承固定源，保存新的稀疏覆盖仍使用 v1；此前不支持并省略的源 volume 由新导入重新解释。兼容的上一活动 Shader 代与场景结果在候选确认前保留。包的 ABI 与运行版本配对验证。
