# Spec Delta

## ADDED Requirements

### Requirement: Divide the dielectric base response independently of coverage

受支持的薄壁透射 SHALL 以有限的 `transmissionFactor * transmissionTexture.R` 决定光学分量。采样使用该槽有效 UV、变换、sampler 及线性解码，纹理梯度在片元分歧前形成。OPAQUE SHALL 提供完整覆盖，MASK SHALL 沿实际基色 alpha 与 cutoff 决定整像素接受，双面法线与镜像绕序沿共享几何合同。透射率与基色覆盖独立。

共享表面 SHALL 保留介质 IOR/specular 和金属镜面各自反射响应，将介质的剩余基底响应按 `1-t` 和 `t` 分给漫反射和薄壁透射。透射使用同一有效线性基色 tint 与 `1-metallic`，直接光和间接光各使用相应的角度或方向能量预算。零透射及纯金属保有现有非透射受光端点。IOR=0 SHALL 先使用介质 Fresnel 兼容值 1 再结合 specular，普通 IOR 使用原有合法区间。自发光沿自身预曝光合同。

#### Scenario: Vary transmission without changing the coverage or reflection

- **WHEN** 同一有覆盖像素分别取零、部分和完全透射，另有相同基底的纯金属、MASK 孔与阈值像素作对照
- **THEN** 零值回到既有基底，透射和剩余漫反射按有效介质份额移动，反射与发射保持各自响应。纯金属的色和遮挡符合原金属端点，孔与阈值样点只受有效 alpha 判定

#### Scenario: Resolve dielectric IOR and specular boundary values

- **WHEN** 独立比较缺省 IOR、IOR=1、兼容 IOR=0 及带 specular 强度和颜色的标准值，使用可辨识的掠射、法向及部分金属对照
- **THEN** 有限结果符合各介质 Fresnel 及金属混合，兼容值使用其既定端点。随着透射率变化，反射全能量和基底剩余能量各自符合独立预算
