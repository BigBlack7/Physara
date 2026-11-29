# Spec Delta

## ADDED Requirements

### Requirement: Evaluate the matched thin-film directional environment response

Physical Lighting SHALL 按已定面的基底 NoV 和过滤后感知粗糙度使用现有 GGX DFG，按 `R=B`、`G=A+B` 解释。完整薄膜的介质与金属 SHALL 各由同一薄膜 Fresnel 的视向样点派生有界等效 F0，形成匹配的方向反照率与镜面补偿。直接镜面和环境镜面各使用一次其波瓣的补偿。没有环境请求时，Physical Lighting SHALL 仍交付带匹配 DFG 补偿的直接光。零有效强度或零厚度 SHALL 保持已有基底的补偿及间接响应。

IBL SHALL 将对应未覆盖与完整薄膜端点的基底间接贡献按薄膜强度合成。完整薄膜的介质漫反射预算 SHALL 由相匹配、已补偿的介质方向反射率取最大分量后求补。两端点共用着色框架、预滤波 GGX 环境、SH、既有环境标定、AO 和曝光约定。薄膜与清漆联用 SHALL 按清漆合同衰减完整基底间接光，再叠加清漆环境项。薄膜基底采用既有等向环境方向及 LOD 规则。

#### Scenario: Match physical light and IBL to the film and substrate endpoints

- **WHEN** 两种视角或厚度的介质和有色金属使用不同 R/G 的实际 DFG 样点，依次在无环境的 Physical Lighting、单位环境和带方向的 HDR 环境中观察，含无膜对照
- **THEN** 裸基底、薄膜端点及中间强度符合登记的视向等效和能量模型，白炉与预滤波方向样点有限且使用一次镜面补偿，关闭环境时仅保留物理直接光及相应发射

#### Scenario: Composite coated film in the same environment generation

- **WHEN** 同一薄膜基底在带方向的 HDR 环境中使用零清漆及含独立法线的有效清漆，另以非单位材质 AO 和一次曝光变化核对层权重
- **THEN** 基底与清漆依同一环境代和各自粗糙度、法线取得响应，基底的薄膜能量预算在上层衰减前生效，AO 只影响间接项，已合成的各项使用一次当前预曝光
