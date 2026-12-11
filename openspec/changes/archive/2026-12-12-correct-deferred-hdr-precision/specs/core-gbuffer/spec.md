# Spec Delta

## MODIFIED Requirements

### Requirement: Reconstruct the shared core response within format precision

系统 SHALL 在几何片元取得覆盖分歧前所需的梯度，并在编码前完成法线贴图和几何粗糙度过滤。解码 SHALL 返回线性基色、线性 AO、单位着色法线、过滤后感知粗糙度和金属度，按共享核心模型派生 diffuseColor、F0、F90 与微表面粗糙度。自发光 SHALL 仅施加一次当前预曝光，按通道饱和到 G2 的有限上界；解码返回工作域自发光。对固定输入的字段误差 SHALL 可由对应的 sRGB/UNORM8、binary16、八面体编解码或 R11G11B10 精度解释。

核心 GBuffer 生产者 SHALL 将已编码的两个八面体坐标各自舍入到最近的 binary16 可表示值再写入 G1。在两个值的中点采用尾数最低位为偶数的结果。消费方继续用 G1 的有符号八面体坐标还原单位法线。

#### Scenario: Decode a filtered material with independent color and data channels

- **WHEN** 已知线性基色、非单位 AO 与中间金属度的表面具有非零几何粗糙度核，编码后从原像素解码
- **THEN** RGB 仅经历一对 sRGB 存取转换，AO 按线性 8 位量化，粗糙度匹配一次过滤的结果，单位法线和核心波瓣参数落在各自登记的格式误差内。

#### Scenario: Decode very bright emission at non-unit exposure

- **WHEN** 分别写入零、可分辨的非单位预曝光值及超过某一通道上界的自发光
- **THEN** 零保持为零，可表示值匹配一次预曝光后的通道量化，越界值在 R/G 的 65024 或 B 的 64512 处饱和，其余可表示通道独立保留。

#### Scenario: Store the nearest signed octahedral coordinates

- **WHEN** 核心着色法线的有符号八面体分量落在两个相邻的普通 binary16 值之间，或恰好位于中点
- **THEN** G1 的 XY 分别等于最近的可表示值，中点取尾数最低位为偶数的值。解码继续以配套核心资格和当前 G1 还原单位法线，使用原通道取得过滤粗糙度及金属度。
