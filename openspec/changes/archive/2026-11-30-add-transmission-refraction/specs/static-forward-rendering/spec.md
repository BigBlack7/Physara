# Spec Delta

## MODIFIED Requirements

### Requirement: Composite core alpha blend in one shared ordered stage

在单样本的正常场景颜色中，系统 SHALL 支持有效材质为核心 metallic-roughness 或标准 Unlit 的 BLEND。它们可使用各自适用的标准基色、纹理变换和发射输入。有效材质需要 IOR/specular、clearcoat、sheen、anisotropy 或 iridescence 着色家族时，该 BLEND 组合 SHALL 交付可定位的受限原因并保留实例的有效参数，按既有跳过合同处理。单独的表面与阴影诊断只消费其现有用途所需的 Draw。

每个 View SHALL 以变换后 Primitive 包围盒中心的稳定相机空间正向深度为依据，按远到近提交 BLEND Draw。同深时按实体下标、实体代和源 Primitive 槽升序。批次仅可包含排序后相邻且完整状态兼容的 Draw，批内命令及实例次序 SHALL 保留合成顺序。

Forward、Forward+ 和 Deferred SHALL 在该 View 的不透明颜色、所需辅助着色、天空及存在的 Refractive Draw 之后使用同一普通排序透明阶段。BLEND SHALL 加载上游工作色，以后段可见折射面参与之后的 D32 进行只读 Reverse-Z `GreaterOrEqual` 比较，无折射时使用最终不透明 D32。RGB 继续以预乘覆盖率的 `over` 合成。目的色的访问由附件加载与混合声明，深度和目的几何覆盖 alpha 保留原值。显示和显示前 HDR 读回 SHALL 使用该 View 实际合成的颜色版本。

在受光模式下，核心 BLEND SHALL 消费同一冻结 View 的完整可见灯集及该模式需要的阴影和环境输入，沿用共享表面、BRDF、间接光与预曝光自发光。阴影接收沿用现有不透明与 MASK caster 的可见性，BLEND Draw 只产生颜色。Unlit 及其他材质颜色预览使用各自既有的颜色求值，随后按相同覆盖及顺序合成。

#### Scenario: Composite the same visible layers across the three opaque paths

- **WHEN** 同一单样本场景的两层透明色跨越不透明接收面、MASK 孔及天空，另有一层在不透明深度之后，三种路径分别正常接受同一视角及曝光
- **THEN** 透明重叠处按实际背景与从远到近的 `over` 得到预显示 HDR，深度之后的片元不改变像素。目的覆盖 alpha、D32 和不透明表面仍来自各自匹配的上游版本，有效矩形外维持原底色

#### Scenario: Preserve an order that conflicts with state grouping

- **WHEN** 同一 View 中远近两项具有兼容绑定，中间隔着不同状态的透明项，且另有相同深度的重叠实例
- **THEN** 隔开的两项保留中间项的合成位置，同深结果遵循稳定身份。在相机使深度次序交叉后，实际颜色与命令顺序随该 View 的新排序变化，合并其它相邻兼容项时仍保持原顺序

#### Scenario: Shade transparent receivers in the current working domain

- **WHEN** 核心 BLEND 的镜像双面实例接收有限局部光、来自 MASK caster 的阴影和非单位曝光下的环境光与自发光，另有 Unlit BLEND 对照
- **THEN** 分别切去灯、阴影或环境所得差值体现对应的共享受光响应，发射的可见贡献应用一次预曝光及一次覆盖率。Unlit 只使用其基色响应和覆盖，BLEND 实例无额外影图深度

## ADDED Requirements

### Requirement: Composite the thin refraction stage from the current transparent-free inputs

Forward、Forward+ 和 Deferred 的正常单样本 Physical Lighting SHALL 在不透明、适用的 ForwardExtension 和已声明天空之后，以同一颜色及覆盖合同绘制支持的活动 Refractive Draw。背景 SHALL 由上述已完成版本生成，读取范围包含三线性取样可达的 mip。工作色作为不同存储的加载附件，显示及显示前 HDR 读取本轮最终合成身份。

无体积的平均出射方向沿视线延续。背景中心 SHALL 在生产该颜色的有效渲染矩形中定位，映射沿本帧栅格方向及偏移。一级纹理或 IOR=1 使用 mip 0，通常 IOR 下粗糙度增大应使该背景过滤加宽，LOD SHALL 受实际 mip 范围约束。中心越界使用环境退路，粗糙 footprint 跨边缘时按有效范围分配环境贡献。单层屏幕近似的可见内容以冻结背景为限。

Refractive Draw SHALL 使用从最终不透明 D32 初始化的独立后段深度。通过 Reverse-Z `GreaterOrEqual` 且覆盖有效的 OPAQUE 或 MASK 片元写该深度，以及自身 HDR 和几何覆盖 1。用稳定位次决定同深覆盖，MASK 孔保留上游。后段普通 BLEND 使用该深度，以三路共享的原预乘及排序合同合成。没有 Refractive Draw 时，后段直接沿上游深度。独立不透明表面及原始深度按各自合同读取。

#### Scenario: Preserve both depth roles in matched three-path composition

- **WHEN** 三个已接受的 View 策略使用相同冻结输入，场景有背景核心及辅助表面、前景遮挡物、重叠和 MASK 薄壁、位于折射面前后的普通 BLEND
- **THEN** 可见透射片元读取同一透明前 HDR，最近的合格折射面写后段深度及覆盖，MASK 孔仍能看到其上游颜色及合格的后层。普通 BLEND 在后段深度前或孔处按既有顺序合成。独立读回仍取得上游 D32/G1/G3，矩形外留边保持原值

#### Scenario: Filter the declared mips using the render rectangle

- **WHEN** 原生 Refractive Draw 在带偏移的奇数栅格使用不同粗糙度和有效 IOR，背景各级有可辨值，另有位于边缘、有饱和留边的图案和 1×1 对照
- **THEN** 在同一屏幕点按实际 mip 区间表现对应过滤，边缘不足部分符合环境退路，留边颜色没有进入辐亮度。1×1 只采样基础级，取样与工作色写入的图资源彼此独立
