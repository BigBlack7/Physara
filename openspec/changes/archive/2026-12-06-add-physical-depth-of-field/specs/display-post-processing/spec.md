# Spec Delta

## ADDED Requirements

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

## MODIFIED Requirements

### Requirement: Preserve the matching pre-display HDR comparison source

正常场景结果 SHALL 提供显示变换实际读取的独立只读预曝光 HDR，包含其 linear Rec.709/D65 语义、当前预曝光、渲染矩形及所属 View、场景、相机和成功工作身份。生效的景深 SHALL 提供该笔镜头合成的 HDR。旁路景深时，生效的 TAA SHALL 提供稳定栅格的 `TaaHdr`。旁路景深且采用 None 或 FXAA 时 SHALL 提供当帧完成天空、适用折射、排序混合及有效高度雾后的采样栅格 HDR。无有效高度雾时，时域前输入沿用透明后合成色。比较或读回 SHALL 按颜色角色取同一已完成工作的版本，并保留附件可表示的超白。

请求同像素的当前颜色与代表性 D32 时，比较 SHALL 取得时域前 HDR、raw D32 及其几何覆盖，使用生成它们的实际采样矩形和相机。TAA 历史配对 SHALL 以景深前的稳定 TAA 输出作为颜色，独立标明稳定颜色栅格、当次采样深度栅格和两者的采样变换。独立表面检查 SHALL 从同一工作对应的透明前表面生产者取得其 D32。显示变换、FXAA、空间输出及窗口编码 SHALL 从各自的生产者取得颜色。

#### Scenario: Compare emissive HDR independently of AA and final encoding

- **WHEN** 固定场景的可表示自发光产生超白工作色，旁路景深并提高一档曝光，然后比较带或不带 FXAA 的显示输出
- **THEN** 显示前测得的对应 HDR 样点随一档曝光翻倍，None 与 FXAA 在同一曝光下的 HDR 一致，显示线性值由当前 HDR 经一次显示变换得到

#### Scenario: Compare the matching composite in a scaled viewport

- **WHEN** 一个采用 None 或 FXAA 且具有实际折射和普通 BLEND 的 Physical Lighting View 旁路景深，正常接受带留边且渲染、显示大小不同的结果，同时在该图读取显示前合成色及深度与独立表面深度
- **THEN** HDR 标样为实际送入显示映射的混合结果，代表性 D32 与 HDR 在同一渲染像素配对，表面深度在折射覆盖处仍对应其上游几何。显示映射、FXAA 或缩放消费各自阶段的版本，深度读回坐标沿实际渲染栅格

#### Scenario: Read stable color and current raw depth from their own grids

- **WHEN** TAA 已接受一笔有非零 jitter、有效高度雾及折射的普通输出，景深旁路，且渲染矩形、显示矩形及两者的画布不同
- **THEN** 显示映射采样该笔稳定 `TaaHdr`。读取当前 HDR 与 raw D32 时得到同笔、同一采样像素的雾后颜色及合成深度。独立表面读者取得透明前 D32。读取稳定历史的调用方可用生产矩形和 jitter 定位深度采样栅格。

#### Scenario: Read the lens result, temporal history, and current scene pair from one submission

- **WHEN** 一个有 TAA、折射和有效景深的透视帧提交成功，同笔 SSR 计划导出反射历史，读回请求同时检查实际显示输入、两类时域历史和代表性 D32
- **THEN** 实际显示输入是景深合成 HDR，`TaaHdr` 仍由本笔 TAA 解析产生，`ReflectionHdr` 仍从透明前的生产点取得。当前 HDR 与代表性 D32 在本次采样栅格配对。各角色按自己的生产点、View 及成功工作身份解析。
