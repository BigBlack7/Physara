# Spec Delta

## ADDED Requirements

### Requirement: Sample the standard thin-film strength and thickness

薄膜 SHALL 用线性 `k = iridescenceFactor × iridescenceTexture.R` 计算片元强度，缺席强度纹理取 1。厚度 SHALL 以 nm 通过 `mix(minimum, maximum, iridescenceThicknessTexture.G)` 求值，缺席厚度纹理取 maximum。两个槽 SHALL 独立应用其采样、有效 UV 和变换。G=0 对应 minimum，G=1 对应 maximum，反向端点也遵循此映射。薄膜采样 SHALL 使用共享基底表面框架并保持相同的覆盖、几何法线和过滤后粗糙度语义。

#### Scenario: Preserve channel, UV and endpoint direction in the sampled film

- **WHEN** 两个槽共享 R、G、B、A 可区分的测试图像，并以各自 UV 设置命中已知纹素，厚度在反向端点间取 0、1 及中间采样，另有缺席厚度图的对照
- **THEN** 各片元薄膜强度和厚度匹配独立线性 R/G 参考。缺图对照使用 maximum，纹理变换只作用于相应槽的坐标及采样梯度

### Requirement: Evaluate thin-film Fresnel within the base lighting response

薄膜颜色 SHALL 采用固定的双阶光谱灵敏度近似，根据薄膜 IOR、折射角、nm 光程和基底端点的 F0 得到有限的线性 RGB Fresnel。直接光在共享 GGX 波瓣用对应灯的 `LoH` 求薄膜 Fresnel，分别与未覆盖的介质和金属 Fresnel 按采样强度混合，再按有效 metallic 合成。介质薄膜使用含标准 IOR、specular 颜色及强度的 F0，金属薄膜使用有效线性基色，介质强度不得再次缩放薄膜结果或影响金属。基底 IOR=0 SHALL 继续使用现有兼容模式的派生值。粗糙度过滤、D/V、半球、阴影和预曝光遵循共享光照合同。

薄膜介质漫反射 SHALL 使用反射最强通道的标量能量预算，保留无薄膜端点采用的核心或 IOR/specular 漫反射行为。片元强度或厚度为零时 SHALL 完全恢复对应未覆膜响应。支持的掠射、近全反射 F0 及有限极值 SHALL 产出有限结果。清漆联用时 SHALL 在薄膜基底外按现有的独立清漆波瓣和透过率合成，使用清漆的法线、粗糙度、固定 IOR 及对整个下层含发射的出射衰减。薄膜仅调制基底反射与介质漫反射预算。

#### Scenario: Resolve thickness and incidence before mixing the metallic endpoints

- **WHEN** 在固定几何与视线下改变灯方向使 LoH 可区分，比较两个厚度、彩色非单位 specular 的介质、金属及一个中间金属度，另取零薄膜或零厚度及一个有效极值
- **THEN** 直接色与所选光谱及 GGX 参考相符，介质的漫反射预算随强度变化，纯金属与介质输入无关，零效果样点恢复基底，极值结果有限

#### Scenario: Preserve separate coat and substrate responses

- **WHEN** 同一含薄膜、非零发射的表面用独立清漆法线，以零清漆及非零清漆分别受光，并使用一个仅发射的对照
- **THEN** 改变薄膜厚度会改变基底反射，清漆波瓣保持自己的 Fresnel 和方向。相同的清漆透过率衰减全部基底响应与发射，薄膜本身不改变发射
