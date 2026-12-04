# display-post-processing Specification

## Purpose

规定单样本静态场景如何把预曝光的线性 HDR 交付为固定 SDR 显示颜色，明确抗锯齿、空间缩放、颜色编码和 HDR 数值比较各自消费的像素版本与色彩域。

## Requirements

### Requirement: Apply the fixed SDR display profile to the current HDR

Physical Lighting SHALL 消费当前场景的预曝光 linear Rec.709/D65 工作色。固定 ColorGrading profile SHALL 依次执行 Rec.709 到 Rec.2020 的线性原色变换、中性白平衡和创作设置、固定 Filament ACESToneMapper、向目标 Rec.709/D65 变换和 SDR 色域映射。输出 SHALL 为有限的 display-linear RGB，显示值限制在 SDR [0,1]。当前预曝光只在工作色生产时应用一次。显示 profile SHALL 具有可复验的 HDR 查表范围及精度，输出编码在选定的存储或呈现边界发生。

#### Scenario: Map a neutral ramp and asymmetric saturated HDR by the fixed profile

- **WHEN** 物理显示接收固定曝光下的黑、灰、不同档位的中性高亮及非对称饱和样点
- **THEN** 黑保持零，中性高亮按参考响应压缩，位于 profile 有效范围内的非饱和高亮仍可区分，彩色样点在目标色域并符合固定参考的通道值

### Requirement: Filter only the current display-linear image with optional FXAA

Physical Lighting SHALL 支持 None 与 FXAA。None SHALL 将该帧的显示变换结果交给后续输出。FXAA SHALL 依照渲染栅格内的有效图像矩形，在当帧色调映射完成后用感知亮度检测边缘，并对对应的 display-linear RGB 做线性过滤。感知亮度 SHALL 由显示线性 Rec.709 亮度的平方根取得，其中间存储与最终不透明 alpha 各有语义。取样范围 SHALL 限于当前有效图像，保留低于 profile 边缘阈值的平坦区域及其原颜色。曝光与 ToneMap 的作用均由前序颜色生产者完成。

#### Scenario: Smooth an asymmetric image edge while preserving flat colors and padding

- **WHEN** 同一物理场景以 None 和 FXAA 输出，含亮度可区分的倾斜边缘、平坦色块和固定比例留边
- **THEN** FXAA 只在有效图像内的有对比边缘产生预期线性混合；平坦样点和留边在存储精度内匹配，同一帧的 HDR 与深度语义保持各自已有值

### Requirement: Resample the display image within its output rectangle

空间缩放 SHALL 在显示变换及已启用的 FXAA 后进行。正常场景的输出画布、有效显示矩形和来源渲染矩形 SHALL 属于同一 View 请求。缩放 SHALL 按目标像素中心映射相同的归一化图像 UV，对来源有效矩形内的 display-linear RGB 做双线性取样。图像等尺寸同位置时结果 SHALL 为对应像素；边缘 SHALL 使用有效矩形内的样点，留边 SHALL 显示定义好的不透明底色。ViewOutput 的采样语义 SHALL 为 display-linear，颜色编码 SHALL 在 sRGB 存储写入及最终窗口附件各自的边界按合同完成，编辑 UI 以自己的颜色和覆盖率在线性域合成。

#### Scenario: Resize an asymmetric image and compose UI on the accepted output

- **WHEN** 缩小场景渲染尺寸，在有效矩形四角及留边放置可识别样点，并在显示结果上合成已知颜色、覆盖率的 UI
- **THEN** 视口角向、双线性样点和留边匹配当前布局，UI 合成及最终窗口色码符合线性混合和既有 SDR 编码合同

### Requirement: Preserve the matching pre-display HDR comparison source

正常场景结果 SHALL 提供显示前预曝光 HDR 的独立只读输入，包含该源的 linear Rec.709/D65 语义、当前预曝光、渲染矩形及对应场景和相机身份。显示变换与 HDR 比较 SHALL 消费同一 View 完成天空、适用的折射、排序混合及有效高度雾后的当前 HDR。高度雾未生效时该输入沿用透明后合成色。上游合成对仍可按其自身生产边界读取。比较或读回 SHALL 在同一已完成工作上取得该源，在附件可表示的范围内 SHALL 保留超白。请求配对深度时 SHALL 使用与合成 HDR 同一成功工作的代表性 D32 和渲染栅格。高度雾仅改变 RGB，深度及覆盖从同一合成对传递。独立表面检查 SHALL 从同一工作所对应的透明前表面生产者取得其 D32。AA 和空间输出只消费所需的后续图像版本，显示颜色和窗口编码 SHALL 只从各自生产者取得。

#### Scenario: Compare emissive HDR independently of AA and final encoding

- **WHEN** 固定场景的可表示自发光产生超白工作色，随后提高一档曝光并比较带或不带 FXAA 的显示输出
- **THEN** 显示前测得的对应 HDR 样点随一档曝光翻倍，AA 选择不改变同一曝光下的 HDR，显示线性值由当前 HDR 经一次显示变换得到

#### Scenario: Compare the matching composite in a scaled viewport

- **WHEN** 一个具有实际折射和普通 BLEND 的 Physical Lighting View 正常接受带留边且渲染、显示大小不同的结果，同时在该图读取显示前合成色及深度与独立表面深度
- **THEN** HDR 标样为实际送入显示映射的混合结果，代表性 D32 与 HDR 在同一渲染像素配对，表面深度在折射覆盖处仍对应其上游几何。显示映射、FXAA 或缩放消费各自阶段的版本，深度读回坐标沿实际渲染栅格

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
