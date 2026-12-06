# display-post-processing Specification

## Purpose

规定单样本静态场景如何把预曝光的线性 HDR 交付为固定 SDR 显示颜色，明确抗锯齿、空间缩放、颜色编码和 HDR 数值比较各自消费的像素版本与色彩域。

## Requirements

### Requirement: Apply the fixed SDR display profile to the current HDR

Physical Lighting SHALL 消费当前 View 实际送达显示阶段的预曝光 linear Rec.709/D65 HDR。固定 `AcesSdr` profile SHALL 依次执行 Rec.709 到 Rec.2020 的线性原色变换、以 D65 为基准的白平衡、对比度、饱和度、固定 Filament ACESToneMapper、向目标 Rec.709/D65 变换和 SDR 色域映射。白平衡在 Rec.2020 线性域完成，对比度在其 LogC 域以中灰为枢轴调整，饱和度在线性 Rec.2020 按该域亮度调整。中性设置 SHALL 保持 D07 固定 profile 的颜色响应，ACESToneMapper SHALL 使用单位倍率。当前预曝光只在工作色生产时应用一次。

该变换 SHALL 由与实际调色设置匹配的 LUT 交付。profile SHALL 定义可复验的输入 shaper、HDR 查表范围、边界取样、线性插值和输出精度。带标记的非线性色样 SHALL 按相同固定变换直接求值。输出 SHALL 为有限的 display-linear Rec.709/D65 RGB，显示值限于 SDR [0, 1]。色域映射 SHALL 在最终数值限幅前将超色域颜色映入目标色域。零饱和度 SHALL 用映射结果的显示线性亮度交付灰阶。输出编码 SHALL 发生在各自的 sRGB 存储或呈现边界。

#### Scenario: Map a neutral ramp and asymmetric saturated HDR by the fixed profile

- **WHEN** 物理显示使用中性调色，接收固定曝光下的黑、灰、不同档位的中性高亮及非对称饱和样点
- **THEN** 黑保持零，中性高亮按参考响应压缩，位于 profile 有效范围内的非饱和高亮仍可区分，彩色样点在目标色域并符合 D07 固定参考的通道值

#### Scenario: Apply white balance and creative controls to the current HDR

- **WHEN** 固定实际 HDR 输入，分别改变色温、色偏、对比度和饱和度，随后用一组非中性设置观察暗部、超白与非对称饱和颜色
- **THEN** 较高色温使灰样偏暖，较高色偏使灰样偏向品红。灰阶对比度及饱和色的色度符合固定顺序的独立参考，饱和度为零时在存储精度内呈灰阶。包含非网格点与查表端点的样点符合声明的精度，结果有限并落在目标色域

### Requirement: Filter only the current display-linear image with optional FXAA

Physical Lighting SHALL 根据实际接受的 AA 选择 None、FXAA 或 HDR TAA。None 和 TAA 的显示变换结果 SHALL 直接交给后续输出。FXAA SHALL 依照渲染栅格内的有效图像矩形，在当帧色调映射完成后用感知亮度检测边缘，并对对应的 display-linear RGB 做线性过滤。感知亮度 SHALL 由显示线性 Rec.709 亮度的平方根取得，其中间存储与最终不透明 alpha 各有语义。取样范围 SHALL 限于当前有效图像，保留低于 profile 边缘阈值的平坦区域及其原颜色。曝光与 ToneMap 的作用均由前序颜色生产者完成。

#### Scenario: Smooth an asymmetric image edge while preserving flat colors and padding

- **WHEN** 同一物理场景以 None 和 FXAA 输出，含亮度可区分的倾斜边缘、平坦色块和固定比例留边
- **THEN** FXAA 只在有效图像内的有对比边缘产生预期线性混合；平坦样点和留边在存储精度内匹配，同一帧的 HDR 与深度语义保持各自已有值

### Requirement: Resample the display image within its output rectangle

空间缩放 SHALL 在显示变换及已启用的 FXAA 后进行。正常场景的输出画布、有效显示矩形和来源渲染矩形 SHALL 属于同一 View 请求。缩放 SHALL 按目标像素中心映射相同的归一化图像 UV，对来源有效矩形内的 display-linear RGB 做双线性取样。图像等尺寸同位置时结果 SHALL 为对应像素；边缘 SHALL 使用有效矩形内的样点，留边 SHALL 显示定义好的不透明底色。ViewOutput 的采样语义 SHALL 为 display-linear，颜色编码 SHALL 在 sRGB 存储写入及最终窗口附件各自的边界按合同完成，编辑 UI 以自己的颜色和覆盖率在线性域合成。

#### Scenario: Resize an asymmetric image and compose UI on the accepted output

- **WHEN** 缩小场景渲染尺寸，在有效矩形四角及留边放置可识别样点，并在显示结果上合成已知颜色、覆盖率的 UI
- **THEN** 视口角向、双线性样点和留边匹配当前布局，UI 合成及最终窗口色码符合线性混合和既有 SDR 编码合同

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

### Requirement: Composite analytic height fog before temporal processing

Forward、Forward+ 和 Deferred 的正常单样本 Physical Lighting SHALL 在天空、折射和排序 BLEND 后、时域与显示变换前应用同一高度雾 profile。输入 SHALL 为本次 View 的预曝光 linear Rec.709/D65 合成 RGB、代表性 Reverse-Z D32、几何覆盖、渲染矩形、实际生产相机及当前预曝光。对渲染有效矩形内的同一像素 SHALL 读取匹配颜色和深度。留边 SHALL 沿用该帧合成色。

世界竖直方向 SHALL 为 +Y，长度 SHALL 以米计。给定基准高度 `h0`、消光系数 `sigma0` 和高度衰减 `k`，高度 `h` 的消光系数为 `sigma0 * exp(-k * (h - h0))`。SHALL 沿实际视线对该系数积分取得光学厚度，以 `T = exp(-opticalDepth)` 得到透射，并以 `T * Csurface + (1 - T) * (preExposure * Cscatter)` 合成 RGB。介质散射项的 `Cscatter` SHALL 使用场景线性相对辐亮度的常量近似，预曝光恰好作用一次。零衰减的介质 SHALL 对应均匀密度。近水平与短程时 SHALL 连续趋于该段的局部均匀积分，密雾端 SHALL 产生有限输出；在附件可表示范围内保留 HDR 超白。

透视视线 SHALL 起于眼点，正交视线 SHALL 起于该像素的近面位置。覆盖有效的有限位置 SHALL 按实际生产深度恢复，通过视线距离与配置的有限最大雾程取较小值决定积分终点。有限远面上的有效零深度 SHALL 按几何覆盖重建。天空、空孔及其它无覆盖像素使用有限最大雾程。有几何覆盖而无限远深度无法给出有限位置时 SHALL 按最大雾程积分并保留覆盖。折射覆盖处 SHALL 使用合成代表性入射表面位置；BLEND 按其后方代表性表面或无覆盖背景距离合成。多层和离屏贡献 SHALL 沿用同一代表距离的近似及合成输入的透明不确定性。高度雾的输出 SHALL 保留输入 alpha、D32 及其来源解释。

#### Scenario: Follow the same exposure and integrate over world height

- **WHEN** 对普通 Physical Lighting HDR 在两个已知米制距离取样，先使用均匀密度，再使固定光程沿高度变化的介质穿过不同高度，并在同一曝光域增加一档补偿
- **THEN** 透射符合各段指数积分，高处较低的消光和斜向不同路径可由独立参考区分。可表示的合成 RGB 对一档曝光翻倍，透射、覆盖和深度取值与曝光无关。

#### Scenario: Distinguish covered far depth from sky in the current render rectangle

- **WHEN** 带非零渲染偏移且渲染与输出栅格大小不同的 View 具有可辨留边、相同 raw zero 的有限远面标样与天空，最大雾程长于远面标样的实距，另以倾斜正交视线查看不同高度的标样
- **THEN** 远面雾程使用恢复的有效表面距离，天空使用配置上限，正交样点从各自近面位置积分。颜色和覆盖与当前渲染矩形配对，留边传递原像素。

### Requirement: Reconstruct one stable HDR image at the scene render resolution

当正常单样本 Physical Lighting 采用 TAA，Forward、Forward+ 和 Deferred SHALL 共用一条 1:1 解析链。在适用的高度雾之后，系统 SHALL 以本次渲染矩形的实际采样偏移在稳定像素中心进行 3×3 Lanczos-2 重建。在有效矩形内限制邻域采样与负瓣的过冲，输出同一渲染分辨率的稳定 `TaaHdr`，留边沿用本次合成底色。三种投影情况 SHALL 分别使用有限透视、无限远透视和正交的实际深度语义。视口空间缩放 SHALL 由后续显示阶段处理。

#### Scenario: Resolve a stable image from jittered samples in an offset rectangle

- **WHEN** 奇数尺寸的 View 具有非零渲染矩形偏移，离轴高频标样在透视或正交下随已接受的 TAA 样本变化，显示尺寸与渲染尺寸不同
- **THEN** 合成对随实际光栅取样变化，`TaaHdr` 在稳定渲染像素中心重建且与显示画布独立。留边颜色保持本次底色。恒定辐亮度在附件容差内保持，固定细节序列的累积改善时域收敛。

### Requirement: Reproject only reliable history and accumulate in the current exposure

有效历史 SHALL 来自同一 View 的相容 `TaaHdr` 及其配对 raw D32 和覆盖信息。当前深度 SHALL 按该 View 的去抖动光栅深度编码重投影到前次稳定栅格。前次颜色 SHALL 使用稳定坐标双线性取样，配对 raw 深度 SHALL 使用另外核对边界的采样坐标和点取样。采样抖动差 SHALL 只换算一次。深度一致性 SHALL 比较预期和实际的前帧 raw Reverse-Z 值，以有效局部深度范围处理采样轮廓，并区分有限远面覆盖、空背景和无有限位置的样点。

有效前次辐亮度 SHALL 在滤波混合前以 `currentPreExposure / previousPreExposure` 重标定一次。当前邻域和重标定后的历史 SHALL 在同一可逆 HDR 工作域中限制邻域范围及方差并按有效权重累积，输出可表示的有限预曝光 HDR。无历史、越界、无有效表面、深度显露、不可表示的输入或变换、当前透明无效区域和采到前次受透明污染的历史 SHALL 回退当前的有限重建。含不可靠透明取样的邻域 SHALL 保守降低历史贡献，受影响范围按实际采样足迹决定。无合格历史输入时，解析 SHALL 直接使用本帧重建。

#### Scenario: Keep valid history through continuous camera motion and an exposure edit

- **WHEN** 静态遮挡关系的前后表面和离轴亮度标样已形成历史，相机平移及旋转后观察其间可匹配表面，随后预曝光增加一档
- **THEN** 仍对应同一表面的位置沿自身前驱积累。历史曝光在工作域变换前按两倍换算，颜色保持 HDR 语义并符合已登记容差。预曝光编辑自身仍保持历史资格。

#### Scenario: Reject disocclusion and mixed transparency at the correct samples

- **WHEN** 相机移动显露已遮挡的远表面，经过与背景 D32 有相同值的有效远面，另有折射或多层 BLEND 遮住与随后露出同一个不透明样点
- **THEN** 使用覆盖和两种前帧取样坐标辨别实际表面，显露、空背景及历史透明污染区域恢复当前重建，匹配的干净区域保留历史贡献。任一路历史深度或颜色取样越出其有效矩形时亦走当前重建。

### Requirement: Evaluate signed thin-lens CoC from the current lens and representative depth

有效的透视景深 SHALL 使用本次渲染相机的有效焦距 `f`、View 的光圈 f 数 `N`、传感器高度 `Hs` 和对焦距离 `S`。长度 SHALL 统一为米，求值前 SHALL 确认镜头参数可表示且 `S > f`。有符号传感器弥散圈直径 SHALL 服从薄透镜关系 `C = f² / (N × (S − f)) × (1 − S/d)`，其中 `d` 为沿相机前向的正线性视深。近于焦平面取负，焦平面取零，远于焦平面取正。像素直径 SHALL 以相应有效图像高度除以传感器高度换算。空间滤波 SHALL 根据半径和自身采样尺度求有界足迹，在相同显示矩形下随实际 render scale 换算。

景深 SHALL 使用同一 View 当前合成对的代表性 Reverse-Z D32 和几何覆盖。稳定 TAA 色的每个中心 SHALL 显式映射到该次采样栅格，以该点的当前覆盖及点取样深度求 CoC。None 与 FXAA 的景深输入 SHALL 使用同栅格的当前颜色及合成深度，自定义采样偏移随栅格本身生效。有效矩形内无表面覆盖的背景 SHALL 用无穷远近似，有覆盖的有限远面 SHALL 使用其几何深度。缺少可解释深度的覆盖样点 SHALL 有有限的中性退路。折射采用获胜入射表面的代表性深度。普通 BLEND 的合成色 SHALL 使用其所依附的代表性深度或背景近似，多层透明共享这一空间近似。

#### Scenario: Move the focus plane across known depths and change the aperture

- **WHEN** 透视 View 在光轴两侧布置等视深样点，并在焦距和传感器已知时改变对焦距离及光圈
- **THEN** 同视深样点在足迹限幅前得到相同的有符号半径。对焦位置在计算和存储容差内为零，这也适用于落在有限投影端点的已覆盖焦平面。对焦两侧符号相反。同一焦点配置下，缩小孔径的光圈设置按薄透镜比例缩小未限幅半径。保留源相机 yfov 的透视镜头使用该投影与传感器对应的有效焦距。

#### Scenario: Resolve current depth for a stable image in a scaled and padded viewport

- **WHEN** 一笔有非零 jitter 的 TAA 输出含折射、普通 BLEND、有限远平面覆盖、背景和留边，随后改变 render scale，并在无限远透视下取得第二组已知视深
- **THEN** 稳定色位置使用本笔采样坐标的代表性 D32 和覆盖。有限远面与无覆盖背景按各自语义产生不同的 CoC，折射和 BLEND 使用各自的代表性近似。未限幅直径按有效渲染矩形变化，映射回同一显示矩形的物理模糊尺度一致，留边维持源颜色。

#### Scenario: Keep a circular display footprint on independently scaled axes

- **WHEN** 固定显示矩形，沿单轴改变离屏渲染矩形尺寸
- **THEN** 近远景足迹按各轴渲染到显示的像素尺度换算。显示像素域的圆形散景与半径上限保持一致，两个渲染轴共用同一足迹限幅条件。

### Requirement: Composite bounded near and far defocus in the pre-exposed HDR domain

物理景深 SHALL 保留清晰色、远景模糊和带覆盖的近景模糊三个合成贡献。前景的空间影响 SHALL 按其 CoC 足迹延伸到相邻像素。远景贡献 SHALL 服从较近表面的遮挡，零 CoC 且无近景覆盖的样点 SHALL 保留清晰输入。镜头 HDR 的 alpha SHALL 保留与 CoC 同址读取的当前合成覆盖。处理 SHALL 限于实际图像矩形，矩形外保留原底色。

景深输入和输出 SHALL 同为该次的预曝光 linear Rec.709/D65 HDR。过滤 SHALL 保持有限颜色、平坦辐亮度和可表示的超白，并在相同输入下保持空间取样稳定。景深合成 SHALL 在有效 TAA 之后、ColorGrading 和 ToneMap 之前，后续 FXAA、空间缩放和 sRGB 输出仍由各自的显示阶段执行。

#### Scenario: Cover a focused edge with near bokeh and preserve an HDR highlight

- **WHEN** 失焦前景跨越 tile 边界遮挡对焦背景，另有一处清晰的近表面遮住带超白亮点的失焦远层
- **THEN** 近景散景按足迹覆盖后方边缘，单个半分辨率格的前景也能连续越过 tile 边界。清晰前缘可遮住远层取样。孤立高亮保留有限的 HDR 模糊足迹，远离这些足迹的焦内细节和平坦颜色在存储精度内保留。

#### Scenario: Distribute an isolated near silhouette across half-resolution cells

- **WHEN** 均匀焦内背景前的孤立失焦前景平移一像素，横纵方向均跨过半分辨率分格，来源面积、辐亮度与 CoC 相同
- **THEN** 近层按来源面积和有权重的孔径足迹一起分摊颜色与覆盖。由清晰向模糊过渡时，原像素保留的份额与散开份额互补。平移对齐的散景剖面、积分辐亮度及背景残留在离散误差内相符。整片均匀近表面的内部保持相应的覆盖与辐亮度。

#### Scenario: Reveal a focused backdrop with a subpixel near axis

- **WHEN** 均匀焦内背景前有一处未被图像矩形裁切的孤立小前景，显示矩形固定，渲染矩形沿一轴缩小至该轴的 CoC 半径小于半个渲染像素，另一轴的孔径仍能把近层颜色散到来源区域外
- **THEN** 源区露出的部分恢复可见后景的共有底色。清晰近色与散开近色按同一份额结算，每种渲染布局中的前景积分与该布局实际采样的来源积分在离散和存储误差内相符。

#### Scenario: Reveal a sloped focused surface behind an isolated near silhouette

- **WHEN** 孤立近景周围可见均匀焦内平面，该平面相对成像面倾斜，附近可能另有深度不同的焦内表面
- **THEN** 露出位置按与同一局部平面相容的可见样点恢复共有底色。多个表面都获得空间支持时，按露出位置的深度选最前表面。源区露出的底色与散开的近景覆盖互补。每种栅格以前景实际输入评估积分。

#### Scenario: Select a backdrop across a depth edge using support at the exposed pixel

- **WHEN** 一处后方焦内亮带比均匀底色更靠近镜头，亮带的实际边界在露出像素的一侧，底色在露出位置周围可见
- **THEN** 露出部分恢复由周围样点支持的底色，亮带自身保持相应的 HDR 和覆盖。亮带向外加宽时，边界另一侧的底色与前景散开份额仍互补。

#### Scenario: Filter an isolated far HDR source over the aperture

- **WHEN** 均匀且无遮拦的失焦远层包含孤立 HDR 亮点，且孔径覆盖多个半分辨率样格
- **THEN** 高亮连续扩展到圆形足迹内部，积分辐亮度在离散和存储容差内保留。足迹外保留平坦底色，增加清晰的近侧表面可阻断该高亮贡献。

#### Scenario: Reveal filtered far radiance through partial near coverage

- **WHEN** 失焦近层仅部分遮盖镜头输出，近源孔径内可见的后方远层含有孤立失焦 HDR 亮点
- **THEN** 合成按露出位置的接收深度重建局部远层滤波色及覆盖，已确认的底色承担其余份额。原前景位置的远层贡献和输出积分与仅显示远层的对照相符，容许遮挡边缘重建误差。

#### Scenario: Preserve the exposed backdrop through the far blur transition

- **WHEN** 相邻亮带开始提供局部远层滤波，露出位置的底色由另一个可见表面支持
- **THEN** 局部远层贡献按接收位置的 CoC 和实际覆盖混入后景，底色承担其余份额。源区露出颜色与隐藏近景的镜头 HDR 按近景覆盖比例相符，前景的清晰部分与散开部分仍按同一来源份额结算。

#### Scenario: Reconstruct a sloped receiver through the far blur transition

- **WHEN** 露出位置周围可见连续的均匀斜面，该斜面进入远层过渡或其样点分布在过渡阈值两侧
- **THEN** 相容采样归属同一表面，合成根据露出位置的表面深度和对应 CoC 结算底色与局部远层覆盖。相邻深度断层维持各自的遮挡，近景积分及恢复的后景颜色与显隐对照在重建容差内相符。

#### Scenario: Keep a far highlight within its footprint when the local far layer is covered

- **WHEN** 近层遮住露出位置的全部远层重建抽头，同层均匀底色仍可从多个方向观察，露出位置处于一个或多个局部 HDR 亮点的有效足迹之外。后景 CoC 可以位于清晰过渡阈值任一侧。
- **THEN** 露出部分按周围可见的共有底色估计。各亮点的贡献限于自身有效足迹，开关近层的对照保持亮点位置和相应的 HDR 积分，容许近层遮挡所引起的衰减。

#### Scenario: Adjust exposure in a settled TAA sequence

- **WHEN** 固定相机以有效 TAA 和景深渲染清晰标样与失焦亮点，待 TAA 收敛后保持镜头与几何输入并提高一档曝光
- **THEN** 景深保持有界的模糊尺度和稳定的取样位置，恒定 HDR 区域和可表示的清晰及失焦标样随同一次预曝光变化，ToneMap 从景深合成版本取得输入。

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

### Requirement: Deliver one SDR display chain with identifiable color stages

Forward、Forward+ 和 Deferred 的正常单样本 Physical Lighting SHALL 使用同一条顺序。天空、适用的透明合成及有效高度雾交付时域前 HDR，随后依次消费有效 1:1 HDR TAA、DoF、Bloom、ToneMap/ColorGrading、实际 FXAA 及按布局需要的空间缩放，最后得到独立于编辑 UI 的 ViewOutput。旁路的阶段 SHALL 由其后继直接读取实际前驱版本。FXAA 只消费已调色的显示线性图及其感知亮度。TAA 保持渲染栅格解析，空间缩放使用实际渲染、显示矩形及各自画布。

获接受的结果 SHALL 明确 View、场景、生产相机、实际路径、AA、显示 profile、像素范围和成功工作身份。同次图消费者 SHALL 能区分显示实际读取的预曝光 HDR、调色后颜色、有效 FXAA 颜色和终端 ViewOutput，并按各自的生产版本、栅格和色彩域读取。可选阶段只有实际执行才提供自己的结果。当调色或 FXAA 已是最后一步，对应逻辑阶段 SHALL 允许以终端色表达并按 sRGB 存储语义解码。正常 ViewOutput SHALL 以不透明 alpha 交付。感知亮度的中间 alpha SHALL 只供 FXAA 读者使用。

ViewOutput SHALL 采用 SDR sRGB 目标及 display-linear Rec.709/D65 采样语义。后续编辑叠加和 UI SHALL 在显示线性域合成，窗口附件 SHALL 按其呈现合同编码一次。当前可用的物理显示 profile SHALL 限于 SDR sRGB，其他显示目标属于独立能力。

#### Scenario: Read the real stages before and after spatial scaling

- **WHEN** 非中性调色的 Physical Lighting 在渲染有效矩形与显示有效矩形不同、带可识别四角及留边的画布上接受 TAA 与镜头效果，另一次接受 FXAA
- **THEN** 调色读取该笔最后实际 HDR 生产者。调色和 FXAA 中间结果使用渲染栅格，空间输出使用显示栅格。TAA 帧仅由后续空间缩放改变尺寸，FXAA 帧的缩放取自已过滤的线性 RGB。角向、目标像素中心和留边均与两套矩形对应。各角色读取可定位到同一成功工作及自己的生产阶段

#### Scenario: Keep viewport storage and final window encoding at their own boundaries

- **WHEN** 读取存在非中性调色的正常 ViewOutput，在同笔实际窗口图上以已知 sRGB 颜色与覆盖率绘制 UI
- **THEN** ViewOutput 采样还原显示线性场景色，UI 使用自身解码后的颜色线性混合，窗口码值符合一次呈现编码。在渲染与显示布局相同且无 FXAA 的分支，终端调色直接交付相同语义的 ViewOutput

### Requirement: Preserve a comparable physical display sequence across render paths

固定静态场景的正常单样本 Physical Lighting SHALL 在 Forward、Forward+ 和 Deferred 各自采用实际接受的 None、FXAA 或 TAA 时交付可比较的 HDR 到 SDR 序列。配对比较 SHALL 按同一场景输入、生产相机、预曝光、有效档位、布局、历史状态及适用的采样相位定位。比较 SHALL 分别使用时域前 HDR 与同栅格代表性 D32、适用的稳定 `TaaHdr` 和透明前 `ReflectionHdr`、显示变换实际读取的 HDR、ViewOutput 与成功呈现的窗口色。各角色 SHALL 具有正确的生产阶段、栅格和接受身份。匹配表面的覆盖和深度 SHALL 符合对应几何合同。颜色 SHALL 在预先登记且与该阶段精度相符的误差内等价，允许的差异须能由输入差异或声明的格式精度解释。

连续相机位姿和曝光变化 SHALL 保持兼容前驱的资格，通过各自有效性检查的样点 SHALL 继续取得历史辐亮度。显露、越界与透明不可靠处 SHALL 各按其时域生产合同使用当帧数据或环境退路。静态编辑、camera cut、实际路径或布局变化 SHALL 使受影响角色在下一笔正常输出从新输入建史。下游镜头与调色变化 SHALL 保留仍兼容的上游历史。成功呈现的窗口色 SHALL 对应这次窗口图实际消费的 ViewOutput。无新正常颜色时，被保留的图像和历史 SHALL 保有各自的原 View 与票据。

#### Scenario: Compare a matched normal output for each path and AA choice

- **WHEN** 三路径分别在同一冻结输入上接受 None、FXAA 与 TAA，具有可辨的场景表面、高频边缘、有效 HDR 超白、奇数渲染矩形和不同的显示布局
- **THEN** 同一 AA 的三路径在各角色的匹配样点交付等价的受光、覆盖、深度与显示颜色。None 和 FXAA 的时域前 HDR 对应同一零抖动输入。TAA 的合成深度仍来自采样栅格，稳定 HDR 与后续实际显示从各自生产者取得。配置和图像可由各自的接受票据核对。

#### Scenario: Follow valid reprojection and recover the current surface in a motion sequence

- **WHEN** 一组已积累的静态细节和可反射标记随相机平移、旋转而改变屏幕位置，前后表面发生显露，含折射和 BLEND 的覆盖进入并离开取样邻域，另有一次独立曝光提升一档
- **THEN** 同表面仍有可辨的正确历史贡献，固定细节积累降低闪烁。显露和不可靠透明位置符合当前重建，SSR 命中使用透明前的匹配前驱，未命中得到对应环境退路。未饱和的预曝光 HDR 与相应亮部增量符合一次曝光换算，输出端颜色符合当前 HDR 的 SDR 参考。

#### Scenario: Confirm transitions by each view's accepted color

- **WHEN** 已有两种历史的 View 依次遇到静态内容编辑、camera cut、实际路径和 AA 切换，以及暂停或隐藏恢复，期间另一路可继续接受正常颜色
- **THEN** 受影响的历史从匹配新配置的正常首帧建起，随后从本 View 的相容前驱接续。关闭 TAA 的已接受计划解除它的取样资格，SSR 依自身生产合同保持或建立前驱。暂停期间的旧图保有原票据，恢复后按本路的相容性判定，画面及可见 effective 配置归属于同次接受。

#### Scenario: Change only lens and display processing over the same upstream work

- **WHEN** 兼容的序列分别切换 DoF 和 Bloom、改变合法调色，观察灰阶、焦平面及两侧的超白亮点和超色域标样，并在实际视口上叠加已知颜色及覆盖率的 UI
- **THEN** 下游变化在其正确的 HDR 或显示阶段出现，兼容的 `TaaHdr` 和 `ReflectionHdr` 继续从各自上游生产点发布。灰阶、高亮和色域映射符合 SDR profile，视口采样为 display-linear，UI 按自身线性颜色及覆盖率合成，窗口色码与合成后的一次 sRGB 编码相符。
