# Spec Delta

## MODIFIED Requirements

### Requirement: Apply the fixed SDR display profile to the current HDR

Physical Lighting SHALL 消费当前 View 实际送达显示阶段的预曝光 linear Rec.709/D65 HDR。固定 `AcesSdr` profile SHALL 依次执行 Rec.709 到 Rec.2020 的线性原色变换、以 D65 为基准的白平衡、对比度、饱和度、固定 Filament ACESToneMapper、向目标 Rec.709/D65 变换和 SDR 色域映射。白平衡在 Rec.2020 线性域完成，对比度在其 LogC 域以中灰为枢轴调整，饱和度在线性 Rec.2020 按该域亮度调整。中性设置 SHALL 保持 D07 固定 profile 的颜色响应，ACESToneMapper SHALL 使用单位倍率。当前预曝光只在工作色生产时应用一次。

该变换 SHALL 由与实际调色设置匹配的 LUT 交付。profile SHALL 定义可复验的输入 shaper、HDR 查表范围、边界取样、线性插值和输出精度。带标记的非线性色样 SHALL 按相同固定变换直接求值。输出 SHALL 为有限的 display-linear Rec.709/D65 RGB，显示值限于 SDR [0, 1]。色域映射 SHALL 在最终数值限幅前将超色域颜色映入目标色域。零饱和度 SHALL 用映射结果的显示线性亮度交付灰阶。输出编码 SHALL 发生在各自的 sRGB 存储或呈现边界。

#### Scenario: Map a neutral ramp and asymmetric saturated HDR by the fixed profile

- **WHEN** 物理显示使用中性调色，接收固定曝光下的黑、灰、不同档位的中性高亮及非对称饱和样点
- **THEN** 黑保持零，中性高亮按参考响应压缩，位于 profile 有效范围内的非饱和高亮仍可区分，彩色样点在目标色域并符合 D07 固定参考的通道值

#### Scenario: Apply white balance and creative controls to the current HDR

- **WHEN** 固定实际 HDR 输入，分别改变色温、色偏、对比度和饱和度，随后用一组非中性设置观察暗部、超白与非对称饱和颜色
- **THEN** 较高色温使灰样偏暖，较高色偏使灰样偏向品红。灰阶对比度及饱和色的色度符合固定顺序的独立参考，饱和度为零时在存储精度内呈灰阶。包含非网格点与查表端点的样点符合声明的精度，结果有限并落在目标色域

## ADDED Requirements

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
