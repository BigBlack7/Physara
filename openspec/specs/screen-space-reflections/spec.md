# screen-space-reflections Specification

## Purpose

规定静态场景在透视视图中如何利用当前完整不透明表面和最近成功渲染的透明前辐亮度产生屏幕空间反射，定义可配对的历史、可核验的交点、预曝光和粗糙度过滤，以及缺失屏幕信息时的环境反射退路。

## Requirements

### Requirement: Capture paired pre-transparency reflection history

每个实际获准的反射 View SHALL 交付独立角色 `ReflectionHdr`。RGB 来自本次不透明核心、适用的前向扩展及天空完成时的预曝光线性 RGBA16F，保留真实几何覆盖 alpha。配对深度 SHALL 是同次栅格化、透明前的单样本主 Reverse-Z raw D32。两者共用实际渲染画布、有效矩形和像素映射。折射、排序 BLEND、显示与 UI 的后续写入 SHALL 保持该历史快照只读。无天空时使用该次已定义的背景色。

颜色、深度、View/Scene 身份、RenderContentRevision、渲染与输出布局、实际生产配置、生产相机的 stable 和采样矩阵、jitter、preExposure 与非零提交票据 SHALL 共同指向同一次接受的普通场景图。只可使用本 View 的成对记录。下一图可依正常单队列提交次序只读消费；仍有引用或未完成的实际访问 SHALL 受保护。

#### Scenario: Distinguish opaque history from refracted depth and blended color

- **WHEN** 主路与离屏路可共享提交票据但各有相机或布局，其中一路同时看见核心面、扩展、Unlit MASK 孔中的天空、前方折射和有辨识色的 BLEND
- **THEN** 读取其历史得到该路透明前的颜色、覆盖和不透明 D32。折射胜出处的合成代表性深度和 BLEND 后的 HDR 可与历史区分。另一 View 的出口及显示像素无法作为这对历史的任一成员。

### Requirement: Bound perspective reflection tracing on the complete current surface

追踪 SHALL 使用当前有效矩形、真实采样投影、胜出片元的覆盖、世界空间基底着色法线、过滤后的感知粗糙度及基底资格。Forward 与 Forward+ 使用与颜色匹配的紧凑表面，Deferred 使用最终辅助覆盖后的完整表面。只有合格各向同性基底能发射反射射线；Unlit 和活动各向异性不透明表面仍可被射线命中。天空、未覆盖处、留边及后段透明不提供几何交点。有限远面有覆盖的 raw zero SHALL 仍可按真实投影重建。

Low 与 High SHALL 均在有效渲染分辨率追踪，主轴 stride 分别为 2、1 个渲染像素，上限分别为 64、128 步。两档最大射程均为 3.0 m，起点偏移 0.01 m，交点视深厚度 0.10 m。射线 SHALL 取眼点至接收点的入射方向绕基底法线的反射，裁剪近面和可访问矩形，在透视校正的每步视空间深度区间与相应像素精确线性视深、厚度带相交时才能认定候选。起点自身、越界及无法重建的样本不提供命中。

#### Scenario: Trace toward an identifiable visible reflector

- **WHEN** 非对称静态标样在已知镜面方向上放置有色目标，并以 MASK 孔、窄前景和侧向无命中区域作对照，分别用三条路径及两种步长读取追踪结果
- **THEN** 有覆盖且落入采样区间的已知目标在正确一侧给出命中；遮挡取自最近的真实不透明表面，越界或超过米制范围的射线交付零贡献。读回所用栅格和步数上限与实际档位一致。

### Requirement: Validate the reprojected hit and rescale incident radiance once

命中 SHALL 从当前 view space 变换到世界，再投影到本 View 历史颜色的实际生产栅格；像素中心、有效矩形偏移、轴向及采样 jitter 各按其生产定义使用一次。取色前 SHALL 验证正齐次可见性、图像范围、历史几何覆盖，以及该命中点在历史相机中的预期米制视深与配对 raw depth 重建值一致，采用 0.10 m 的历史视深容差。历史颜色采样与接受的深度属于同一像素。未配对、反遮挡、不可表示位置及范围外样本 SHALL 产生零 RGBA。

对有效命中，SSRTrace SHALL 输出 `(Lh × currentPreExposure / historyPreExposure × c, c)`。Lh 为历史预曝光 RGB，c 在 [0,1]，随边缘、射程末端和背向衰减。遮挡拒绝在历史采色之前完成。可表示的结果 SHALL 遵守一次曝光换算，保持线性、有限并保留超白值。首帧或整份历史失效时，受光方取得全零屏幕贡献。

#### Scenario: Separate camera motion, disocclusion and exposure

- **WHEN** 静态有色目标经连续相机平移移至另一历史像素，附近另一区域在旧相机下被前景占据，采样投影有已知偏移，当前曝光随后提高 1 EV
- **THEN** 相容样点取到目标在旧相机下的颜色，未覆盖或旧深度不符处回到环境。相同有效命中且在工作格式范围内的入射 RGB 随曝光翻倍，置信度不受曝光改变。

### Requirement: Filter premultiplied reflections at the calibrated roughness footprint

系统 SHALL 以 SSRTrace 为基础级，对预乘 RGB 和置信度以相同的归一化 Gaussian 权重逐级降采样。各级只覆盖本 View 有效栅格，奇数尺寸、单像素轴及只有一级的输入都有可定义的有效范围。受光方 SHALL 按接收表面的过滤后感知粗糙度 p、正向视深、实际透视视场和反射分辨率选择可读 LOD，与本 profile 的 Gaussian 宽度相匹配。粗糙度接近 `sqrt(0.5)` 时屏幕贡献平滑降至零，在该阈值及以上使用完整的基底环境反射。

只有通过本像素资格、命中和历史检验的接收点 SHALL 消费过滤结果。无合格命中或零权重处使用匹配的 IBL。该硬性有效性判定不再次乘入已预乘的置信度。

#### Scenario: Observe roughness filtering and reject invalid receivers at the boundary

- **WHEN** 有色亮点旁有零置信度区域，在保持有效命中的多个接收点改变粗糙度、观察距离或视场，并读取基础级、非零级和最终 HDR
- **THEN** 有效范围内的反射展宽和所选级与配套 Gaussian footprint 一致，中间置信度的 RGB 与 A 按同一核传播。无资格或历史拒绝的相邻像素保持环境响应，跨过粗糙度上限后屏幕项归零。
