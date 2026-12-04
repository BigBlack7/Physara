# Spec Delta

## MODIFIED Requirements

### Requirement: Filter only the current display-linear image with optional FXAA

Physical Lighting SHALL 根据实际接受的 AA 选择 None、FXAA 或 HDR TAA。None 和 TAA 的显示变换结果 SHALL 直接交给后续输出。FXAA SHALL 依照渲染栅格内的有效图像矩形，在当帧色调映射完成后用感知亮度检测边缘，并对对应的 display-linear RGB 做线性过滤。感知亮度 SHALL 由显示线性 Rec.709 亮度的平方根取得，其中间存储与最终不透明 alpha 各有语义。取样范围 SHALL 限于当前有效图像，保留低于 profile 边缘阈值的平坦区域及其原颜色。曝光与 ToneMap 的作用均由前序颜色生产者完成。

#### Scenario: Smooth an asymmetric image edge while preserving flat colors and padding

- **WHEN** 同一物理场景以 None 和 FXAA 输出，含亮度可区分的倾斜边缘、平坦色块和固定比例留边
- **THEN** FXAA 只在有效图像内的有对比边缘产生预期线性混合；平坦样点和留边在存储精度内匹配，同一帧的 HDR 与深度语义保持各自已有值

### Requirement: Preserve the matching pre-display HDR comparison source

正常场景结果 SHALL 提供显示变换实际读取的独立只读预曝光 HDR，包含其 linear Rec.709/D65 语义、当前预曝光、渲染矩形及所属 View、场景、相机和成功工作身份。生效的 TAA SHALL 提供稳定栅格的 `TaaHdr`，None 或 FXAA SHALL 提供当帧完成天空、适用折射、排序混合及有效高度雾后的采样栅格 HDR。无有效高度雾时，时域前输入沿用透明后合成色。比较或读回 SHALL 按颜色角色取同一已完成工作的版本，并保留附件可表示的超白。

请求同像素的当前颜色与代表性 D32 时，比较 SHALL 取得时域前 HDR、raw D32 及其几何覆盖，使用生成它们的实际采样矩形和相机。TAA 历史配对 SHALL 独立标明稳定颜色栅格、当次采样深度栅格和两者的采样变换。独立表面检查 SHALL 从同一工作对应的透明前表面生产者取得其 D32。显示变换、FXAA、空间输出及窗口编码 SHALL 从各自的生产者取得颜色。

#### Scenario: Compare emissive HDR independently of AA and final encoding

- **WHEN** 固定场景的可表示自发光产生超白工作色，随后提高一档曝光并比较带或不带 FXAA 的显示输出
- **THEN** 显示前测得的对应 HDR 样点随一档曝光翻倍，None 与 FXAA 在同一曝光下的 HDR 一致，显示线性值由当前 HDR 经一次显示变换得到

#### Scenario: Compare the matching composite in a scaled viewport

- **WHEN** 一个采用 None 或 FXAA 且具有实际折射和普通 BLEND 的 Physical Lighting View 正常接受带留边且渲染、显示大小不同的结果，同时在该图读取显示前合成色及深度与独立表面深度
- **THEN** HDR 标样为实际送入显示映射的混合结果，代表性 D32 与 HDR 在同一渲染像素配对，表面深度在折射覆盖处仍对应其上游几何。显示映射、FXAA 或缩放消费各自阶段的版本，深度读回坐标沿实际渲染栅格

#### Scenario: Read stable color and current raw depth from their own grids

- **WHEN** TAA 已接受一笔有非零 jitter、有效高度雾及折射的普通输出，且渲染矩形、显示矩形及两者的画布不同
- **THEN** 显示映射采样该笔稳定 `TaaHdr`。读取当前 HDR 与 raw D32 时得到同笔、同一采样像素的雾后颜色及合成深度。独立表面读者取得透明前 D32。读取稳定历史的调用方可用生产矩形和 jitter 定位深度采样栅格。

## ADDED Requirements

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
