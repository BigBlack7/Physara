# Spec Delta

## MODIFIED Requirements

### Requirement: Composite core alpha blend in one shared ordered stage

在单样本的正常场景颜色中，系统 SHALL 支持有效材质为核心 metallic-roughness 或标准 Unlit 的 BLEND。它们可使用各自适用的标准基色、纹理变换和发射输入。有效材质需要 IOR/specular、clearcoat、sheen、anisotropy 或 iridescence 着色家族时，该 BLEND 组合 SHALL 交付可定位的受限原因并保留实例的有效参数，按既有跳过合同处理。单独的表面与阴影诊断只消费其现有用途所需的 Draw。

每个 View SHALL 以变换后 Primitive 包围盒中心的稳定相机空间正向深度为依据，按远到近提交 BLEND Draw。同深时按实体下标、实体代和源 Primitive 槽升序。批次仅可包含排序后相邻且完整状态兼容的 Draw，批内命令及实例次序 SHALL 保留合成顺序。

Forward、Forward+ 和 Deferred SHALL 在该 View 的不透明颜色、所需辅助着色、天空及存在的 Refractive Draw 之后使用同一普通排序透明阶段。BLEND SHALL 加载上游工作色，以后段可见折射面参与之后的 D32 进行只读 Reverse-Z `GreaterOrEqual` 比较，无折射时使用最终不透明 D32。RGB 继续以预乘覆盖率的 `over` 合成。目的色的访问由附件加载与混合声明，深度和目的几何覆盖 alpha 保留原值。正常颜色链 SHALL 以该 View 实际合成的颜色版本作为后处理输入。

在受光模式下，核心 BLEND SHALL 消费同一冻结 View 的完整可见灯集及该模式需要的阴影和环境输入，沿用共享表面、BRDF、间接光与预曝光自发光。阴影接收沿用现有不透明与 MASK caster 的可见性，BLEND Draw 只产生颜色。Unlit 及其他材质颜色预览使用各自既有的颜色求值，随后按相同覆盖及顺序合成。

#### Scenario: Composite the same visible layers across the three opaque paths

- **WHEN** 同一单样本场景的两层透明色跨越不透明接收面、MASK 孔及天空，另有一层在不透明深度之后，三种路径分别正常接受同一视角及曝光
- **THEN** 透明重叠处按实际背景与从远到近的 `over` 得到透明后合成 HDR，深度之后的片元不改变像素。目的覆盖 alpha、D32 和不透明表面仍来自各自匹配的上游版本，有效矩形外维持原底色

#### Scenario: Preserve an order that conflicts with state grouping

- **WHEN** 同一 View 中远近两项具有兼容绑定，中间隔着不同状态的透明项，且另有相同深度的重叠实例
- **THEN** 隔开的两项保留中间项的合成位置，同深结果遵循稳定身份。在相机使深度次序交叉后，实际颜色与命令顺序随该 View 的新排序变化，合并其它相邻兼容项时仍保持原顺序

#### Scenario: Shade transparent receivers in the current working domain

- **WHEN** 核心 BLEND 的镜像双面实例接收有限局部光、来自 MASK caster 的阴影和非单位曝光下的环境光与自发光，另有 Unlit BLEND 对照
- **THEN** 分别切去灯、阴影或环境所得差值体现对应的共享受光响应，发射的可见贡献应用一次预曝光及一次覆盖率。Unlit 只使用其基色响应和覆盖，BLEND 实例无额外影图深度

### Requirement: Supply a pre-exposed background for screen-space refraction

Forward、Forward+ 和 Deferred 的正常单样本 Physical Lighting SHALL 共用一个背景生产边界。输入 SHALL 是本 View 完成不透明着色、所需 ForwardExtension 和已启用天空后的工作色版本，早于任何折射、排序 Alpha Blend、高度雾、显示映射和编辑叠加。几何覆盖、MASK 孔、有限远平面及无天空时的初始化底色 SHALL 沿用实际不透明和天空合成语义。仅天空可见时，背景 SHALL 以该次天空工作色建立同样的采样链。

背景 SHALL 使用独立的二维、单样本 RGBA16F 存储。mip 0 SHALL 一对一复制当帧渲染有效矩形内的工作色。背景图像的左上角对应源矩形的左上角，查询坐标 SHALL 由同次渲染矩形映射到背景 UV，滤波范围止于其边缘。可取样链 SHALL 从该矩形尺寸逐轴向下取整减半且每轴至少为 1，至 1×1 为止。各级 SHALL 以同一线性 Rec.709/D65 工作域逐级过滤，RGB 沿用生产该工作色的当轮曝光和超白值范围。背景 RGB 供辐亮度查询，几何覆盖 alpha 与配对 D32 仍由上游表面和场景色合同确定。

消费背景的 Pass SHALL 声明自己实际采样的该图版本及 mip 范围。可变 LOD 的声明范围 SHALL 覆盖其滤波可能读取的各级，包括相邻级。透明后段写入的场景工作色和该背景 SHALL 使用不同存储，正常颜色链继续使用实际的透明后合成工作色作为后处理输入。

#### Scenario: Capture the same opaque and sky composition across paths
- **WHEN** 以同一相机和曝光分别运行三条路径。一个静态场景同时包含核心受光面、辅助扩展或 Unlit、MASK 孔、背景天空及颜色可辨的 BLEND
- **THEN** 背景 mip 0 在对应区域取到透明前的核心色、辅助着色及孔中的天空。远平面上的有效几何保有自己的颜色，天空省略时未覆盖区域保有初始化底色，仅天空可见时依其工作色正确取样。具有 BLEND 覆盖的采样处背景与最终 HDR 可区分，各路径的最终 D32 和覆盖沿用上游合同

#### Scenario: Read ordered mip levels of an offset image rectangle
- **WHEN** 某 View 在不同大小的渲染和显示画布上使用非零偏移的奇数尺寸有效渲染矩形，矩形、留边及各取样位置有可辨颜色，存活 Pass 采样基础级和后续级
- **THEN** 背景各级的宽高来自渲染有效矩形。基础级的边缘和不对称图样与源矩形逐像素对应，采样可辨认所选级的过滤值且留边颜色无贡献。生产依赖建立在声明的有效版本上

#### Scenario: Deliver a single level for a one-pixel image
- **WHEN** 有效渲染矩形为 1×1 且存在采样消费者
- **THEN** 仅 mip 0 有效，基础复制和对应读取可执行，图不提交空的 mip 写入范围

#### Scenario: Follow current exposure through the sampled radiance chain
- **WHEN** 同一冻结场景只增加一档 View 曝光补偿，分别采样基础级和含已知环境或发射贡献的下级，所选值均在可表示范围内
- **THEN** 受曝光控制的背景贡献随本帧的工作色翻倍，包含可表示的超白值。背景版本和采样结果可追溯到生产它的视图及曝光，按各自合同显示和混合

### Requirement: Composite the thin refraction stage from the current transparent-free inputs

Forward、Forward+ 和 Deferred 的正常单样本 Physical Lighting SHALL 在不透明、适用的 ForwardExtension 和已声明天空之后，以同一颜色及覆盖合同绘制支持的活动 Refractive Draw。背景 SHALL 由上述已完成版本生成，读取范围包含三线性取样可达的 mip。工作色作为不同存储的加载附件，后处理从本轮实际的透明后合成工作色取得输入。

无体积的平均出射方向沿视线延续。背景中心 SHALL 在生产该颜色的有效渲染矩形中定位，映射沿本帧栅格方向及偏移。一级纹理或 IOR=1 使用 mip 0，通常 IOR 下粗糙度增大应使该背景过滤加宽，LOD SHALL 受实际 mip 范围约束。中心越界使用环境退路，粗糙 footprint 跨边缘时按有效范围分配环境贡献。单层屏幕近似的可见内容以冻结背景为限。

Refractive Draw SHALL 使用从最终不透明 D32 初始化的独立后段深度。通过 Reverse-Z `GreaterOrEqual` 且覆盖有效的 OPAQUE 或 MASK 片元写该深度，以及自身 HDR 和几何覆盖 1。用稳定位次决定同深覆盖，MASK 孔保留上游。后段普通 BLEND 使用该深度，以三路共享的原预乘及排序合同合成。没有 Refractive Draw 时，后段直接沿上游深度。独立不透明表面及原始深度按各自合同读取。

#### Scenario: Preserve both depth roles in matched three-path composition

- **WHEN** 三个已接受的 View 策略使用相同冻结输入，场景有背景核心及辅助表面、前景遮挡物、重叠和 MASK 薄壁、位于折射面前后的普通 BLEND
- **THEN** 可见透射片元读取同一透明前 HDR，最近的合格折射面写后段深度及覆盖，MASK 孔仍能看到其上游颜色及合格的后层。普通 BLEND 在后段深度前或孔处按既有顺序合成。独立读回仍取得上游 D32/G1/G3，矩形外留边保持原值

#### Scenario: Filter the declared mips using the render rectangle

- **WHEN** 原生 Refractive Draw 在带偏移的奇数栅格使用不同粗糙度和有效 IOR，背景各级有可辨值，另有位于边缘、有饱和留边的图案和 1×1 对照
- **THEN** 在同一屏幕点按实际 mip 区间表现对应过滤，边缘不足部分符合环境退路，留边颜色没有进入辐亮度。1×1 只采样基础级，取样与工作色写入的图资源彼此独立

### Requirement: Deliver the shared scene composite and its representative reverse depth

正常单样本场景颜色 SHALL 在 Forward、Forward+ 和 Deferred 的不透明着色及适用的 ForwardExtension 之后，接续同一天空、按需背景、Refractive 和排序 Alpha Blend。合成输出 SHALL 交付透明后、雾前的线性 RGBA16F 与配对的代表性单样本 Reverse-Z D32。颜色及深度使用该 View 的同一实际渲染栅格、有效矩形和相机。Physical Lighting 的 HDR SHALL 保留同轮预曝光的 linear Rec.709/D65 及可表示的超白。

代表性深度 SHALL 使用普通 BLEND 遮挡所依据的版本。有 Refractive 绘制时，该版本 SHALL 从最终不透明 D32 初始化，按既有 Reverse-Z 比较和 OPAQUE/MASK 覆盖接收最近的折射表面。无 Refractive 绘制时，代表性深度 SHALL 直接使用最终不透明 D32。代表性深度描述已覆盖表面的光栅位置。折射出口、背景取样和 BRDF/BTDF 只决定对应的颜色贡献。普通 BLEND SHALL 以只读深度依稳定视深次序合成预乘 RGB，保留目的覆盖 alpha 和深度。天空、留边及 MASK 孔服从各自的上游覆盖合同，有限远平面与空背景的同值深度 SHALL 可按有效范围和几何覆盖区分。

背景消费者 SHALL 读取本轮不透明、扩展和天空之后的透明前颜色副本及实际需要的 mip。Refractive 与 BLEND 的目的色 SHALL 通过附件加载取得，Refractive 的背景取样使用独立存储。体积的屏幕深度采样 SHALL 读取透明前 D32，折射光栅写入独立的后段 D32。独立表面与类型化表面预览 SHALL 继续取得其对应的透明前表面版本。合成色 SHALL 取自本轮实际最后的透明合成生产者，缺少相应阶段时沿用最近的已定义上游颜色。启用高度雾时 SHALL 读取此合成对，产生独立的时域前颜色版本并传递同版深度和覆盖；折射背景和 `ReflectionHdr` 继续取各自的透明前输入。

供时域阶段消费的合成输入 SHALL 标明实际代表性深度来自不透明版本还是折射后的版本。几何有效性 SHALL 随同一像素的覆盖及有效矩形判定。对只有天空、留边或空孔的像素，深度不提供有效表面位置。存在活跃折射或 BLEND 生产且未交付配对的像素级透明标记时，合成输入 SHALL 在图级将透明重投影可靠性报告为未知。可验证的几何覆盖与 D32 SHALL 继续交付。依赖透明标记的消费者须按该不确定性选择有效退路。无透明生产的计划 SHALL 表达无透明贡献。时域专用图资源 SHALL 由实际读者的需求准入。

#### Scenario: Match the two depth roles and the actual color across three paths

- **WHEN** 三条路径以同一冻结的单样本 Physical Lighting 输入正常提交，混合场景含核心、辅助表面和天空、与 MASK 孔交叠的薄壁及活动体积、处在折射面前后的普通 BLEND，并有留边和有限远面标样
- **THEN** 三路背景取自同轮透明前标样。折射赢得覆盖处的代表性 D32 等于其光栅深度，MASK 孔内可见通过测试的后层或不透明背景。BLEND 只改变通过深度测试的 RGB，透明前 D32、表面预览和留边各按原生产者可读。覆盖及胜出身份匹配，稳定 HDR 在登记容差内符合独立的分层参考

#### Scenario: Update sorted overlap from the current camera

- **WHEN** 相机移动使颜色可区分的相交 BLEND Primitive 的中心视深次序交换，固定视角还有同深标样，随后各策略以相同的新相机正常提交
- **THEN** 重叠像素按本 View 当轮远到近次序和同深稳定身份进行 `over`，批次保持该顺序。没有 Refractive Draw 的配置以最终不透明 D32 作为代表性深度，仅含 BLEND 和背景的像素保持其原覆盖和深度

#### Scenario: Rebuild the current background with the current exposure

- **WHEN** 同一混合场景先改变参与屏幕折射的可辨背景，再于固定几何和布局下增加一档曝光补偿。用于倍率比较的辐亮度样点为受曝光控制且在工作格式可表示范围内
- **THEN** 新背景基础级、过滤结果和对应透射贡献采用本次背景。曝光对照样点符合一次预曝光的两倍关系，工作色覆盖和两种 D32 保持匹配。同一像素的折射背景可与后段 BLEND 后的最终 HDR 区分

#### Scenario: Identify the transparent uncertainty of the representative depth

- **WHEN** 普通色在同一渲染栅格含可见折射、不透明表面上的普通 BLEND、空 MASK 孔及有覆盖的远面零深度，且该图没有像素级透明标记的消费者，随后用无透明 Draw 的正常计划提交
- **THEN** 第一笔交付可辨别的折射后代表性深度、原有覆盖和同次曝光。BLEND 样点的 D32 表示其遮挡表面，透明重投影可靠性未知。远面覆盖与空孔可辨。后一笔直接使用最终不透明 D32 并报告无透明贡献。两笔均随实际普通颜色生产确认各自身份。

#### Scenario: Apply fog once to the actual transparent composite

- **WHEN** 单样本正常 Physical Lighting 在同一 View 输出颜色可区分的薄折射面、具有 MASK 孔的几何、压在背景或折射面前的 BLEND，以及无覆盖背景，且有效高度雾与 SSR 都有实际消费
- **THEN** 雾使用最终透明后 RGB 与实际代表性 D32；折射位置按入射表面距离取样，BLEND 保持所依附的代表性深度或背景雾程。雾后颜色可追溯到该合成对，覆盖、D32 及透明不确定性相同。折射背景和配对反射历史仍取透明前颜色及各自深度。
