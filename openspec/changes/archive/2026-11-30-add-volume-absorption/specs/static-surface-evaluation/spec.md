# Spec Delta

## ADDED Requirements

### Requirement: Derive a world path from the instance and mesh thickness

有活动透射的选定体积 profile SHALL 以 `thicknessFactor * linearG` 求 mesh 空间厚度，指定槽使用自身有效 UV、纹理变换和 sampler。无厚度图时因子直接给出厚度。体积出射近似 SHALL 从当前相机方向、定向表面和有效 IOR 求 Snell 位移，按该实例的 world 线性变换列长估计世界光程和出口。等比缩放 SHALL 使世界光程成比例，非等比使用已声明的分量尺度近似。衰减距离 SHALL 保留原世界单位。IOR=1 直通，IOR=0 沿兼容 Fresnel，仍有有效透射时使用该模式的直通方向。

有效正厚度体积边界 SHALL 按真实几何正面及镜像绕序绘制，其剔面独立于来源的 doubleSided。正因子但厚度采样为零时位移和光程为零，Draw 的边界合同仍适用。整体零厚度和已有薄壁配方 SHALL 沿原薄壁方向与覆盖。活动体积使用有效的 per-instance 世界变换，无法表达体积光程的剪切 SHALL 按 View 合同报告薄壁回退。

#### Scenario: Vary absorption with authored thickness and effective instance scale

- **WHEN** 两个等比实例共用有限衰减距离 1 m 的有色材质，并分别产生 1 m 和 2 m 光程，另有旋转后的非等比、镜像、零厚度和纹理 G=0 的对照
- **THEN** 两等比实例的透过率分别为线性衰减色及其逐分量平方，衰减距离保持 1 m，非等比光程符合列长近似。镜像几何正面和两个零光程来源各符合自身覆盖合同

### Requirement: Attenuate only radiance transmitted within the volume

在世界光程 `d`、有限世界衰减距离 `D` 和线性衰减色 `c` 下，体积 SHALL 以逐分量 Beer–Lambert `c^(d/D)` 衰减透射辐亮度。零光程或无限距离的透过率 SHALL 为全 1。正光程、有限距离时，零颜色通道的透过率为 0，颜色为 1 的通道保持 1。有效端点的透过率 SHALL 有限且在 [0,1] 内。无限衰减距离时，正厚度仍可改变间接取样位置和逐灯出口。

体积透过率 SHALL 仅加权共享基底中穿过介质的直接及间接项，乘一次。正厚度的吸收 SHALL 保留正光程语义及其长度比，包括世界位移小到无法改变投影位置的情况。吸收 SHALL 与照明倍率合成后保留可由 HDR 工作域交付的贡献。表面反射及剩余漫反射、自发光与几何覆盖依据各自既定合同。t=0 或无介质份额的片元保有原非透射能量端点。

#### Scenario: Isolate the absorbed energy from surface response

- **WHEN** 保持同一体积、相机和透射因子，只改变衰减色或有限/无限距离，场景含可独立测得的背照或背景、正面反射、自发光和 MASK 阈值对照
- **THEN** 透射差值沿解析光程与线性颜色衰减，反射和发射保持其自身响应。零色、白色和无限距离得到各自有限端点，深度及覆盖只随实际几何和 alpha 合同变化

#### Scenario: Preserve attenuation when intermediate FP32 values are too small

- **WHEN** 同一线性正 G 将一组位移缩入次正规范围而两组光程与距离之比相同，或将强度增至 2^124 倍的局部灯透过率设为 2^-128
- **THEN** 前者保持相同的逐通道透射，包含黑色零通道。后者的可表示 HDR 背照是单位透过率原灯对照的 1/16
