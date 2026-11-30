# Spec Delta

## ADDED Requirements

### Requirement: Resolve two bounded dispersion qualities from the dielectric volume

正常单样本 Physical Lighting SHALL 使用两档色散质量。Single IOR SHALL 使用原有效中心 IOR 的一个体积路径。RGB 在当前 Draw 准入体积、色散为正、有效中心 IOR 大于 1 且存在数值可区分的波段时 SHALL 按 Arch 8.5 的有限近似求 R/G/B。给定中心 `n` 和色散 `s`，`h=(n-1)*0.025*s`，三波段为 `(max(1,n-h),n,n+h)`。超过交付表示范围的蓝端派生值 SHALL 饱和到 FP32 最大有限值。原场景数值保持原有单位及范围。

RGB SHALL 按各自波段 IOR 采用现有 Snell、体积出口和 IOR 调制粗糙度合同。粗糙度、路径和透过率用于各波段实际透射，基底中心 IOR 的 Fresnel 与能量预算仍用于既有反射和透射份额。三个通道分别取得各自的透射分量，保持基底反射、自发光、剩余漫反射和覆盖各自的响应。

零色散、IOR=0 的兼容模式、IOR=1、派生波段无法区分的有效值及 Single IOR SHALL 走原单 IOR 体积端点。整体零厚度或实例退至薄壁时 SHALL 按原薄壁求值。单片元厚度 G 为零时采用原零光程响应，有效透射或非金属介质份额为零时原非透射端点生效。这些情况只执行相应原路径的查询。

#### Scenario: Separate the finite bands and keep the original optical endpoints

- **WHEN** `ior=1.5`、`dispersion=20` 的活动体积依次使用 RGB、Single IOR，另有 `dispersion=80`、零色散、IOR=0/1 与零厚度 G 的对照
- **THEN** 首个 RGB 体积带的 IOR 为 1.25/1.5/1.75，强色散对照的红端为 1，绿蓝仍按模型分离。Single IOR 与零色散使用原中心响应，其余端点按各自原路径交付有限结果

## MODIFIED Requirements

### Requirement: Attenuate only radiance transmitted within the volume

在世界光程 `d`、有限世界衰减距离 `D` 和线性衰减色 `c` 下，体积 SHALL 以逐分量 Beer–Lambert `c^(d/D)` 衰减透射辐亮度。零光程或无限距离的透过率 SHALL 为全 1。正光程、有限距离时，零颜色通道的透过率为 0，颜色为 1 的通道保持 1。有效端点的透过率 SHALL 有限且在 [0,1] 内。无限衰减距离时，正厚度仍可改变间接取样位置和逐灯出口。

体积透过率 SHALL 仅加权共享基底中穿过介质的直接及间接项，乘一次。正厚度的吸收 SHALL 保留正光程语义及其长度比，包括世界位移小到无法改变投影位置的情况。吸收 SHALL 与照明倍率合成后保留可由 HDR 工作域交付的贡献。表面反射及剩余漫反射、自发光与几何覆盖依据各自既定合同。t=0 或无介质份额的片元保有原非透射能量端点。

RGB 质量 SHALL 以共享厚度和同一世界变换为每个通道求对应折射路径长度 `d_i`，使用 `c_i^(d_i/D)` 加权该通道一次。直接和间接透射 SHALL 消费相同的波段路径及吸收约定。零光程、无限距离与黑色通道沿各自既定端点交付。

#### Scenario: Isolate the absorbed energy from surface response

- **WHEN** 保持同一体积、相机和透射因子，只改变衰减色或有限/无限距离，场景含可独立测得的背照或背景、正面反射、自发光和 MASK 阈值对照
- **THEN** 透射差值沿解析光程与线性颜色衰减，反射和发射保持其自身响应。零色、白色和无限距离得到各自有限端点，深度及覆盖只随实际几何和 alpha 合同变化

#### Scenario: Preserve attenuation when intermediate FP32 values are too small

- **WHEN** 同一线性正 G 将一组位移缩入次正规范围而两组光程与距离之比相同，或将强度增至 2^124 倍的局部灯透过率设为 2^-128
- **THEN** 前者保持相同的逐通道透射，包含黑色零通道。后者的可表示 HDR 背照是单位透过率原灯对照的 1/16

#### Scenario: Absorb each channel over its own scaled path

- **WHEN** 倾斜入射的非等比体积取得三个不同的有效世界光程，使用相同的有限世界距离和非单位线性衰减色，并比较无限距离与单 IOR 对照
- **THEN** RGB 每分量的有限/无限透射比符合各自路径，单 IOR 各分量沿中心路径按色衰减。世界距离、几何覆盖与独立表面响应按原合同交付
