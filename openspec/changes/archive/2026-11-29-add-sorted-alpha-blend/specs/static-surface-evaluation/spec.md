# Spec Delta

## MODIFIED Requirements

### Requirement: Use matching opaque and masked coverage in depth and color

OPAQUE SHALL 按几何及面剔除规则参与颜色与深度，MASK SHALL 额外以基色因子 alpha、顶点 alpha 及基色纹理 alpha 的乘积比较同一 alphaCutoff，严格小于阈值时舍弃。当前直接绘制或早期深度组合 SHALL 使用相同采样、抛弃和光栅覆盖，保持遮挡结果一致。受支持的 BLEND 交由单独的颜色合成合同处理。

#### Scenario: See a rear primitive through the same mask holes in both pass arrangements

- **WHEN** 一个包含阈值下方和恰在阈值上的 alpha 样本的前方 MASK Primitive 遮挡后方 OPAQUE Primitive
- **THEN** 只有阈值下方样本露出后方颜色及深度，等于阈值的样本保留前方结果，合并绘制与独立深度加颜色得出相同可见表面

## ADDED Requirements

### Requirement: Evaluate linear coverage for sorted alpha blend

核心 BLEND 的覆盖率 SHALL 是有效 baseColor 因子 alpha、顶点颜色 alpha 和所选基色纹理 alpha 的线性乘积。缺省顶点或纹理 alpha 取 1。基色的 RGB 继续按原有颜色域解释，覆盖率使用同一 UV 集、纹理变换和采样器。覆盖率为零时保持目的值，正覆盖率进入连续混合。`alphaCutoff` 只作用于 MASK。

BLEND SHALL 先沿共享核心或 Unlit 表面求得适用的未预乘颜色，再以覆盖率预乘完整 RGB。该覆盖率只控制合成，BRDF 参数及光学透射量各有其自身语义。实例顶点、法线与切线框架、负 determinant 的绕序变化、单面背面剔除及双面背面翻转 SHALL 沿用共享几何合同。纹理梯度须在会使相邻片元分歧的覆盖与材质分支之前取得。

#### Scenario: Blend a texture and vertex coverage product below the mask cutoff

- **WHEN** 同一 Primitive 的有效基色因子、顶点和纹理提供彼此不同的 alpha 值，含零与正值样点，并用同一较高的 cutoff 对照 BLEND、MASK 与 OPAQUE
- **THEN** BLEND 的零样点保留目的色，正样点按线性乘积合成。MASK 阈值以下裁掉、阈值处全覆盖，OPAQUE 使用几何覆盖。纹理 RGB 遵循其 sRGB 解码，alpha 乘积可由原有线性输入复算

#### Scenario: Use the same facing and normal frame for blended instances

- **WHEN** 镜像缩放的同一实例使用带法线贴图的 BLEND，分别采用单面和双面材质从其实际背面观察
- **THEN** 单面样点保留背景，双面按共享框架和一次背面翻转的光照结果合成，两个样点均保留上游深度和表面分类
