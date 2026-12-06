# Spec Delta

## ADDED Requirements

### Requirement: Extract HDR bloom in an absolute scene-linear luminance domain

正常单样本 Physical Lighting 的 Bloom SHALL 消费本 View 在有效 TAA 和有效景深之后交付的当前预曝光 linear Rec.709/D65 HDR。阈值 `T_abs` SHALL 以未预曝光的场景线性 Rec.709 亮度表示。提取 SHALL 用生产该颜色的当前 `preExposure` 将阈值换算到输入域一次。对非负工作 RGB `C`，`Y = dot(C, (0.2126, 0.7152, 0.0722))`。`Y` 超过换算阈值 `T` 时，提取 SHALL 按 `(Y − T) / Y` 缩放 RGB。其余样点的提取量 SHALL 为零。提取和过滤 SHALL 保持可表示的超白，有限的 HDR 输入和可表示的合成结果 SHALL 保留在线性 HDR 域。

#### Scenario: Raise exposure without moving the scene-linear extraction threshold

- **WHEN** 固定场景和其他有效输入，选取亮度低于、等于及高于绝对阈值的均匀标样，提高曝光补偿一档，标样及合成结果均在工作色可表示范围
- **THEN** 同一批超阈值标样产生 Bloom。基础 HDR、提取量和合成增量随当次预曝光成比例变化，归一到同一预曝光后在工作精度内相符。阈值处的提取量为零，亮度跨阈值时连续过渡。

#### Scenario: Spread emissive highlights without synthesizing surface illumination

- **WHEN** 一份带 `KHR_materials_emissive_strength` 的不透明受光材质产生超白，另一彩色标样的最大通道超阈值、但 Rec.709 亮度低于阈值。以固定曝光和同一上游计划比较 Bloom 关闭及开启
- **THEN** 自发光按已有材质和预曝光合同进入同笔 HDR，并在超阈值区域按提取后的 RGB 比例参与光晕。低亮度标样自身的提取量为零。Bloom 开关只改变镜头 HDR 及其下游显示色。本次可见灯集合、直接照明、IBL 和镜头前代表性颜色与深度仍由其已有生产合同决定。

### Requirement: Reconstruct and compose bounded bloom at the render rectangle

有效 Bloom SHALL 在当前渲染有效矩形上从半分辨率开始逐级过滤降采样，再将较粗尺度的亮部过滤重建到细一级，最后回到当前渲染栅格。Low 最多 3 级，High 最多 5 级，每级各轴尺寸向上取半，达到 `1 × 1` 后结束。过滤 SHALL 按有效像素的支持范围处理奇数尾行和尾列，取样限制在当前有效矩形及其派生层内。重建 SHALL 保持恒定提取场的值。无量纲强度 `s` SHALL 只在最终 RGB 合成中生效，输出 `C_out = C_in + s × B`，其中 `B` 为重建值。合成 SHALL 保留输入 alpha 和留边。活跃 Pass SHALL 将有限合成结果限制在工作附件可表示的范围，保留该范围内的超白。

#### Scenario: Keep uniform gain while changing the halo footprint

- **WHEN** 在同一足够大画布上，以相同阈值及强度比较 Low 和 High，分别使用均匀超阈值图像和孤立超白亮点，再改变强度
- **THEN** 两档在均匀图像上的 HDR 增量在存储精度内同值，High 可将孤立亮点重建到更宽的邻域，固定滤波结果的合成增量随强度线性变化，容许工作附件的量化和饱和边界。

#### Scenario: Include the last valid texels without bleeding into the border

- **WHEN** 有效图像以非零偏移放在留边画布内，渲染矩形具有奇数边长，亮源落在有效矩形末行或末列；小图变体至少有一轴仅一个有效像素
- **THEN** 末端亮源参与其确切的有效降采样区域，一像素轴仍提供有限结果。滤波和重建局限于来源矩形，矩形外逐像素沿用原底色，alpha 沿用源像素的数据。

## MODIFIED Requirements

### Requirement: Preserve the matching pre-display HDR comparison source

正常场景结果 SHALL 提供显示变换实际读取的独立只读预曝光 HDR，包含其 linear Rec.709/D65 语义、当前预曝光、渲染矩形及所属 View、场景、相机和成功工作身份。生效的 Bloom SHALL 提供该笔 Bloom 合成 HDR。旁路 Bloom 时，生效的景深 SHALL 提供该笔景深合成 HDR。旁路 Bloom 和景深时，生效的 TAA SHALL 提供稳定栅格的 `TaaHdr`。旁路两项镜头效果且采用 None 或 FXAA 时 SHALL 提供当帧完成天空、适用折射、排序混合及有效高度雾后的采样栅格 HDR。无有效高度雾时，时域前输入沿用透明后合成色。比较或读回 SHALL 按颜色角色取同一已完成工作的版本，并保留附件可表示的超白。

请求同像素的当前颜色与代表性 D32 时，比较 SHALL 取得时域前 HDR、raw D32 及其几何覆盖，使用生成它们的实际采样矩形和相机。TAA 历史配对 SHALL 以景深和 Bloom 前的稳定 TAA 输出作为颜色，独立标明稳定颜色栅格、当次采样深度栅格和两者的采样变换。独立表面检查 SHALL 从同一工作对应的透明前表面生产者取得其 D32。显示变换、FXAA、空间输出及窗口编码 SHALL 从各自的生产者取得颜色。

#### Scenario: Compare emissive HDR independently of AA and final encoding

- **WHEN** 固定场景的可表示自发光产生超白工作色，旁路景深和 Bloom 并提高一档曝光，然后比较带或不带 FXAA 的显示输出
- **THEN** 显示前测得的对应 HDR 样点随一档曝光翻倍，None 与 FXAA 在同一曝光下的 HDR 一致，显示线性值由当前 HDR 经一次显示变换得到

#### Scenario: Compare the matching composite in a scaled viewport

- **WHEN** 一个采用 None 或 FXAA 且具有实际折射和普通 BLEND 的 Physical Lighting View 旁路景深和 Bloom，正常接受带留边且渲染、显示大小不同的结果，同时在该图读取显示前合成色及深度与独立表面深度
- **THEN** HDR 标样为实际送入显示映射的混合结果，代表性 D32 与 HDR 在同一渲染像素配对，表面深度在折射覆盖处仍对应其上游几何。显示映射、FXAA 或缩放消费各自阶段的版本，深度读回坐标沿实际渲染栅格

#### Scenario: Read stable color and current raw depth from their own grids

- **WHEN** TAA 已接受一笔有非零 jitter、有效高度雾及折射的普通输出，景深和 Bloom 均旁路，且渲染矩形、显示矩形及两者的画布不同
- **THEN** 显示映射采样该笔稳定 `TaaHdr`。读取当前 HDR 与 raw D32 时得到同笔、同一采样像素的雾后颜色及合成深度。独立表面读者取得透明前 D32。读取稳定历史的调用方可用生产矩形和 jitter 定位深度采样栅格。

#### Scenario: Read the lens result, temporal history, and current scene pair from one submission

- **WHEN** 一个有 TAA、折射和有效景深的透视帧提交成功，同笔 SSR 计划导出反射历史，Bloom 旁路，读回请求同时检查实际显示输入、两类时域历史和代表性 D32
- **THEN** 实际显示输入是景深合成 HDR，`TaaHdr` 仍由本笔 TAA 解析产生，`ReflectionHdr` 仍从透明前的生产点取得。当前 HDR 与代表性 D32 在本次采样栅格配对。各角色按自己的生产点、View 及成功工作身份解析。

#### Scenario: Read bloom after the eligible lens effects from one accepted graph

- **WHEN** 一个具有有效高度雾、非零 TAA jitter、有效景深和 Bloom 的透视帧成功交付正常显示，同笔导出本 View 的透明前 `ReflectionHdr`
- **THEN** Bloom 的实际输入是该笔景深 HDR，ColorGrading 的实际输入是 Bloom 合成 HDR。`TaaHdr` 来自景深和 Bloom 前的稳定栅格，配对深度仍来自本次采样栅格，`ReflectionHdr` 和深度来自透明前。随后旁路景深但保留 Bloom 时，Bloom 直接消费稳定的 `TaaHdr`。旁路 Bloom 后，显示和比较沿本条要求的顺序选择实际采用的生产版本。
