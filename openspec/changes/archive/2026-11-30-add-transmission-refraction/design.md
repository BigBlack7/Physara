# Design

## Context

当前开发线的 D13-T01 已在 `StaticDraw` 和 `Forward::DeclareView` 交付共用 Alpha Blend，D13-T02 的 `RefractionBackgroundOutput` 给出透明前 RGBA16F、源渲染矩形和 mip 数。现有调用方以显式需求做图内取样，产品 Draw 尚未提出该需求。Asset 从 `GltfData` 解析标准材质和槽，`GltfImport` 汇总固定源支持，`SceneMaterial` 合成实例有效值。现有 `StaticForward` 生成接口、MaterialColorProfile、全灯颜色入口、完整代 Shader 准备及 View 接受记录覆盖本包所需的边界。 [提案](proposal.md) · [T02 设计](../2026-11-29-add-refraction-background-mips/design.md) · [渲染路径](../../../../Docs/Architecture/Frame.md#paths) · [材质路由](../../../../Docs/Architecture/Frame.md#draws)

## Goals / Non-Goals

**Goals**

- 以一份有效材质配方从导入、实例覆盖和 GPU 编码贯通覆盖选择、直接及间接光、每路 View 的图需求和真实接受状态。
- 复用 D13-T02 的透明前 HDR 资源和现有设备能力、原生录制及提交保活。把本图中真正决定后段遮挡的深度与透明前表面深度标明为不同角色。

**Non-Goals**

- D13-T04 负责厚度、吸收和体积出口。D13-T05 负责波段色散。D13-T06 负责统一 CompositeOutput 和阶段出口。拾取、SSR 历史、TAA 历史及 reactive/invalidity 资源随各自消费者接入。 [工作包顺序](../../../../Docs/History/Initial.md#d13-t03)

## Decisions

### 1. 固定源、实例和片元保持同一套标准字段

`ModelMaterial` 保存 transmission 声明、有限 `transmissionFactor`（默认 0）和 `transmissionTexture` 槽。纹理以独立线性数据用途进入原图像解码、有效 UV、`KHR_texture_transform`、sampler、依赖身份和 GPU 驻留。未指定纹理时乘数为 1。保留槽即使因子为零也完成源验证，活动角色才申请该槽的采样和 GPU 资源。材质记录存数据和活动性，复用单份生成的 C++/GLSL 布局，按槽掩码绑定实际使用资源。

路由在冻结有效材质上判定潜在透射，因子正且存在介质份额即可能消费背景。金属度因子为 1 且无金属度采样时可直接确定无介质贡献。存在贴图时按潜在活动准备，零 R 或金属度为 1 的单个片元沿共享反射及覆盖求值。活动配方只需要核心或 IOR/specular 基底。源文件的非法扩展组合（Unlit、旧 specular-glossiness）按声明拒绝。活动透射配 BLEND 或在既有源规则之后仍活动的 clearcoat、sheen、anisotropy、iridescence 时，required 候选失败。optional 在有可用剩余表面时只省略本层，所省略的专用槽和独立图像依赖也随之省略，固定源给出原因。其它 D12 组合和合法零效果输入沿其原有解析。

场景以 v1 稀疏数值及分离的槽编辑合成有效因子、模式、采样和已有层。用同一配方校验数值、alphaMode、槽与层编辑以及文档恢复，覆盖影响到的全部实际 Primitive。显式 0 是有效覆盖，清除后恢复继承。非法编辑由现有事务保留上一状态，源降级继续据已固定模型报告。实例的有效覆盖与能力状态属于 Scene 和 View 各自的记录。此范围让透明组合与 GPU 绑定压力可按有限角色验收。 [标准输入与排斥](https://github.com/KhronosGroup/glTF/blob/7cee0fcddd5730e90d488bfb5aa2e52171483dde/extensions/2.0/Khronos/KHR_materials_transmission/README.md)

### 2. 分配介质能量并保留原有反射

覆盖、纹理梯度和表面框架沿 `StaticCoverage`、`StaticInputs`、`CoreSurface`。片元透射率 `t = factor * linearR` 只分配介质基底。现有介质和金属镜面仍按各自的 IOR/specular、金属度、DFG 与多散射合同求值。对于直接光，现有漫反射用 `(1-t)` 加权，BTDF 只消费 `t * (1-metallic) * baseColor` 及匹配介质 Fresnel 的剩余预算。对于间接光，把薄壁基底分成剩余漫反射与相同的透射份额，沿该基底已有 DFG 能量余量取值。使用 D12 的标量或分色预算约定，并将金属权重、视向预算、材质 tint 各放在其原有一处。AO 继续用于现有环境漫反射与反射，自发光与可见背景分别沿自身数据域走一次。零 texel 的受覆盖片元具备普通基底受光端点。

在 `EvaluateDirect` 现有灯行、距离、角衰减和指数缩放之内，让正面 BRDF 与背面 BTDF 分别取得入射方向、余弦和实际阴影。视侧由几何法线定向，着色法线用于波瓣，掠射处须同时满足几何和波瓣可见性才贡献信号。用背面入射方向在定向着色法线处镜像得到薄壁 GGX 半向量，按项目的 D/Smith V 测度求 BTDF，使用有效 IOR 调节粗糙度。有限粗糙度下限、向量退化检查和 `abs(NoL)` 单次入射余弦使边界稳定。薄壁出入口同点，局部灯用原高低位相对位置和真实距离。常规影图查询以指向灯的实际方向确定几何法线偏置侧，反射和透射在各自加权前查询，阴影作用只落在对应直接项。Refractive Draw 自身作为受光表面，常规影图 caster 仍取已存在的非折射 OPAQUE/MASK 路由。 [逐灯参考](https://github.com/KhronosGroup/glTF-Sample-Renderer/blob/5650e2c8958801445ac0b38937a83984e3a6b278/source/Renderer/shaders/punctual.glsl#L82) · [项目光照](../../../../Docs/Architecture/Shading.md#lighting)

IOR 缺省沿用 1.5，合法普通值沿用 D12 的 Fresnel。IOR=0 使用单独兼容分支，介质 Fresnel 先取 1 再结合标准 specular 参数，剩余透射预算为正时沿同一薄壁方向和最大 IOR 粗糙度调制求值。这样能同时保留兼容模式和显式改变镜面权重的结果。 [固定 IOR 规范](https://github.com/KhronosGroup/glTF/blob/7cee0fcddd5730e90d488bfb5aa2e52171483dde/extensions/2.0/Khronos/KHR_materials_ior/README.md)

### 3. 薄壁过滤与环境在同一工作色域替换

无体积的 glTF 薄壁使用两界面平均方向的近似。出口与入口同点，平均透射方向为入射视线的延续（从眼至表面的方向，正交用平行视线）。粗糙度和 IOR 改变微表面扩散范围。令 `pT = pFiltered * (2 * clamp(ior - 1, 0, 0.5))`，兼容 IOR=0 取该调制的上限。直接 BTDF 将 `pT²` 限制在共享数值下限及以上，背景查询用 `pT * (mipCount - 1)`，按实际可见级数 clamp 后 LOD 线性取样。该实时近似先调制已过滤的感知粗糙度，1×1 或 IOR=1 的背景 LOD 为 0。 [薄壁扩散](https://github.com/KhronosGroup/glTF/blob/7cee0fcddd5730e90d488bfb5aa2e52171483dde/extensions/2.0/Khronos/KHR_materials_transmission/README.md#refraction) · [Filament 分析](../../../../Docs/Reference/Filament/CompositionAndDisplay.md#f12)

用与背景生产相同的 raster 像素中心、源矩形和 Y 约定求 UV。中心无效或越界时全用环境，禁止钳边生成屏幕外样本。中心在内时按所需最粗相邻级的有效 texel footprint 给屏幕样本权重。用各轴最近边界距离除以该级换算到原矩形的半 texel 宽度，再取最小并 clamp 至 [0,1]。余量由同代预滤波环境提供，使用环境朝向和同一透射方向、配套的环境 LOD，环境缺省贡献为零。此权重只在间接透射的两个入射辐亮度来源之间分配。背景已含本帧不透明照明、扩展、天空与预曝光，环境则应用其强度和当轮曝光一次。背景中的可见场景辐亮度与当前表面的逐灯 BTDF 来源不同，BTDF 只由共享灯循环累加。

### 4. 图需求由合格 Draw 驱动

在 `PlanDraws` 有效材质路由处建立独立的 Refractive Draw，准备、间接打包和绑定沿现有静态批次。颜色采用共享全灯角色，与 T01 一致使用同一冻结列表的完整顺序，也避免为折射引入另一套 Froxel 推导。普通单样本 Physical Lighting 允许该角色，按阴影及 DFG-only/IBL 的实际资源形状选择有限变体。CPU 在完整候选、实际设备 bindings/slots、背景及深度资源形状核对通过后交付。传输和采样计划在已开始原生命令之前就具备真实的准入信息。预览和诊断有各自的现有需求，记录透射角色在不适用的颜色模式下受限。

`DeclareView` 在 `lastOpaquePass` 后继续沿 D13-T02 给出透明前背景。对存活折射颜色增加独立瞬态 D32，用现有 GraphManaged `CopyTexture` 从透明前 D32 的相同画布做同格式全尺寸复制，读写声明使用实际 depth aspect。Refractive 阶段加载工作色与该 D32。用 Reverse-Z `GreaterOrEqual` 测试和写深度，禁用混合，以确定的 Draw 次序决定同深覆盖。OPAQUE 覆盖和 MASK 通过的片元写同一角色的 HDR RGB、几何覆盖 1 和后段 D32。背景只绑定完整声明的独立 mip 链，D32 仅作附件。该次复制让仍在图内读取旧表面的 SurfaceAux/CoreGBuffer 与新深度确实同时可用，预算按图中实际活跃的纹理计量。 [版本与保留](../../../specs/render-graph-compilation/spec.md) · [图资源池](../../../../Docs/Architecture/Frame.md#graph-resources)

后接普通 Alpha Blend，读折射后的 D32，保留目的覆盖与深度。无折射时直接用既有 D32。工作颜色的最终生产者依次为存活的 Blend、Refractive 或透明前 Pass，显示和 HDR 读回按该身份消费。保留显式 `RefractionBackgroundOutput` 供原有独立采样用途。已有折射批次时，单路附件预算计入整画布的新增 D32 和可见矩形实际 RGBA16F mip 链。表面预览在本路已选方案的实际附件上再计一张 SRGBA8，超限仅由预览显示原因。透明后深度用于本包具备几何覆盖的颜色后段遮挡，统一跨后处理的深度角色由 D13-T06 接入。

组图按编译后的存活资源准入物理预算。录制前容量不足时，先撤去可选预览以保住双路普通颜色。合图仍超限时，撤去离屏路，按主路独立图重新准入预览。每个 View 组合最多因预览容量重试一次。主路普通颜色仍超限时保留旧色，并尝试离屏路单独组图。各次尝试从同一冻结准备值选择写入。共享上传只要还有一个选中消费者就随该图声明，合并载荷随被弃用的图销毁后释放。正常颜色及附件只随各路实际提交确认，已发资源随原票据完成后退休。

### 5. 准备与发布按实际角色、源和票据结算

透明前颜色、驻留表、Refractive Pipeline、材质及背景采样绑定均来自同一当轮计划。冷包与源码热重载检查声明角色的完整反射和真实设备 limits。使用现有带预算的 Shader 队列、完整代切换与在途引用，按所用资源布局复用编译变体。活动源码代和共享接口重编候选实测共驻 233 项、34,138,140 B。默认 CPU 包缓存为 34 MiB，条目限额为两份产品目录，仍以实际包编码大小计费。 [共驻验证](../../../../build/d13-t03/a-correction-1/reload-Release.log)

沿 `RenderedLayerColors` 和 View 现有正常场景、诊断及失败记录加入折射角色和目标身份。记录所选 View、Scene 内容代、目标实体/Primitive/固定模型、实际颜色程序、Shader 代、光照配方、已接受票据及可定位准备原因。选中项的“已交付”来自正常工作颜色的匹配记录，较旧记录显示它自己的身份。静态材质编辑和固定源版本变化更新现有内容解释，使用当前已接受计划的兼容规则。无消费者的历史角色随相关阶段启动。

## Risks / Trade-offs

- 粗糙屏幕滤波只覆盖所含源像素 → 可见点用同一像素深度检查，较粗 mip 可能混有邻近前景色。固定边缘权重由填有可辨留边和环境的 odd/offset 场景验证。多个折射物共用同份透明前背景，深度选最近覆盖面，嵌套透射、外部遮挡及焦散属于此近似的质量边界。
- 部分金属、彩色 specular、近掠射和兼容 IOR 易产生错误能量 → 分离背光、反射、未透漫反射和背景，检查独立参考的方向响应、白炉边界、金属端点和曝光比例。
- 先写深度会遮挡它应当读取的背景 → 推迟到已声明的透明前 HDR/深度生产之后，保留上游表面 D32 并核对结束版本。新增 D32 传输和背景采样的原生范围与可交付性由同图读回验证。
- 新槽可能消耗设备或 Shader 代额度 → 依据每角色真实采样和阶段要求准入，以实际使用的产品包验证。超限、编译或候选失败报告可定位原因并保有先前接受的输出。

## Migration Plan

沿 Scene v1 载入缺少 transmission 字段的已有文档并按源默认值合成。CPU 编码、生成接口与 Shader 包随同一产品构建交付。热重载拒绝不兼容的 ABI，继续沿旧活动代的合法范围渲染。正式同步在独立 B 签收、A 的原生最终核验之后执行。
