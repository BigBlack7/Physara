# Spec Delta

## MODIFIED Requirements

### Requirement: Evaluate shared lighting from the frozen view inputs

Deferred 的 Direct Lighting 和 Physical Lighting SHALL 消费同一冻结 View 的完整灯表、Froxel 与实际获准的阴影范围，并共享核心参数派生、直接光求值与工作域合成。方向灯、有限候选和无范围局部灯 SHALL 遵循共享行号次序，溢出、无有效格及定位不确定时 SHALL 从同一完整局部灯集求值。Physical Lighting SHALL 使用共享 DFG，并在具有请求且完整的环境照明输入时使用同一 SH、预滤波环境及能量项。

屏幕效果关闭时，光照 SHALL 获得 `screenAO=1`、`SSR.confidence=0` 和屏幕预曝光入射反射 RGB 为零的输入。有效的材质 AO 仍作用于间接照明，直接光及自发光 SHALL 保持各自贡献。直接光和环境光 SHALL 各应用一次当前相机预曝光。G2 的已预曝光自发光 SHALL 直接进入工作色聚合。工作色保持当前有限预曝光线性 HDR 合同及几何覆盖 alpha。

在 D17-T03 固定 83 灯溢出负载中，Deferred 的正常接受输出 SHALL 保持同一核心表面、相机/曝光和完整灯表的物理受光响应。以同次构建下匹配的 Forward 输出为参考，预登记连续区域的 RGBA16F 工作色 SHALL 逐 RGB 通道满足 `2^-12 + 0.01 × abs(Forward)`。验收 SHALL 采用原冻结场景、实际栅格、覆盖、有效效果和比较区域，含原登记的五个高光样点。输出 SHALL 保有配对的正常 Reverse-Z D32、有效覆盖及完整材质与灯光工作，经合格的逐图比较取得同画质成本比较资格。

#### Scenario: Consume both normal and fallback light candidates

- **WHEN** 同一核心受光面跨越正常和预算溢出的 Froxel，场景含不同贡献的方向灯、有限灯和无范围局部灯，并能在一个边界样点触发不确定查询
- **THEN** 正常格使用本 View 的紧凑列表，两个退路均保留完整可见灯的贡献和顺序。每个代表性样点的 HDR 与同输入全灯参考匹配到登记的编码和位置重建误差。

#### Scenario: Preserve material AO and single exposure with screen effects disabled

- **WHEN** 非单位预曝光的物理 View 含非零自发光、有区别的材质 AO 和真实环境照明，另外读取固定样点的无环境或无直接光对照
- **THEN** 可辨认出共享 DFG 与当前环境对间接光的响应，材质 AO 只改变该分量，屏幕输入保持中性。G2 自发光与它的工作域数值一致，直接光、间接光和自发光各自符合一次预曝光的参考。

#### Scenario: Preserve the frozen metallic highlight under full-table fallback

- **WHEN** 同一正式候选在匹配的 83 灯、Physical Lighting、None AA、实际矩形和固定曝光下正常接受 Forward、Forward+ 和 Deferred 的输出
- **THEN** 两条 Froxel 路报告实际溢出及 82 条完整局部灯行。三路的预登记连续区、原五个超差像素、配对深度及覆盖均通过原 HDR、D32 和覆盖判据。结果能定位到同一负载的原生接受票据与各自产图阶段。

#### Scenario: Retain the finite-list control after the precision correction

- **WHEN** 同一候选运行 D17-T03 的 32 灯有限列表控制，或渲染直接消费了受修正表面数据的既有合同场景
- **THEN** 有限候选及约定的退路保持完整，稳定区域 HDR、深度、覆盖及适用的显示判据继续通过。图像、工作的实际范围与有效设置可按各自的正常生产票据核对。
