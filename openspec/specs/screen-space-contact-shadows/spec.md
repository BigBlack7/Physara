# screen-space-contact-shadows Specification

## Purpose

规定静态不透明受光如何从当前 View 的完整表面获得短程屏幕接触可见性。该能力向获准主方向光提供有限距离和步数的补充遮挡，并为屏幕信息不足的情况定义单位可见性。

## Requirements

### Requirement: Trace contact rays against the current complete opaque surface

Forward、Forward+ 与 Deferred 的接触阴影 SHALL 使用当前 View 经完整不透明覆盖后交付的基础级主深度和真实覆盖。Deferred 的基础级 SHALL 反映辅助覆盖后的实际胜出表面。核心、扩展和 Unlit 的 OPAQUE/MASK 胜出者均可提供遮挡，MASK 孔及背景沿用共同表面的覆盖合同。追踪 SHALL 在折射和排序透明颜色之前使用配对的表面版本，深度样点与接收点属于同一有效渲染矩形和采样相机。

射线 SHALL 从接收点沿当前获准主方向光的入射方向朝向光源，通过实际采样投影访问有效矩形内的基础级像素。透视和正交 SHALL 使用各自的投影进行投影与重建，读取以有效渲染矩形为准。正交远面有覆盖的 raw zero SHALL 继续按其可重建位置判定。屏幕外、无覆盖和不可重建的样本 SHALL 不产生遮挡。

#### Scenario: Resolve the thin opaque occluder across the three lighting paths

- **WHEN** 同一冻结场景含核心接收面、扩展接收实例、薄片 Unlit MASK 遮挡者及位于同屏区域的后段透明物体
- **THEN** 三条路径都按实际胜出薄片的覆盖与深度判定接触。薄片实心处可命中，孔内只可使用真实露出的不透明表面。后段透明物体的深度或覆盖无法产生本次接触命中。

### Requirement: Bound contact work and accept only metric depth hits

接触追踪 SHALL 提供 Off、Low、High 三档。Low 每个接收点最多推进 8 步，High 最多推进 16 步。两档的最大距离均为 0.30 m，起点沿射线偏移 0.02 m，视深厚度为 0.04 m。Off SHALL 无追踪工作并使用单位可见性。

每步 SHALL 在读取前验证投影和访问位置，排除接收点像素。射线的正向视深在命中样本表面之后，且二者的正视深差大于 0 并且不超过厚度时，才是有效命中。首个命中 SHALL 交付 0。未命中、越出有效裁剪和图像范围、耗尽步数或接收点不可重建 SHALL 交付 1。比较 SHALL 以米制视深为准，留边和无效样点 SHALL 无法替代实际表面。

#### Scenario: Bound a contact on a planar witness

- **WHEN** 有效平面上方有可投影的薄片，并以独立几何标样区分命中的前景深度、超过厚度的深度跳跃和无邻近盖住的平面，含朝光线与平面近乎相切的宽、窄斜面对照
- **THEN** 两个档位的射线均受各自步数和共同距离约束。预定命中点交付 0，超过厚度及平面自投影的对照交付 1。

#### Scenario: Preserve an unoccluded foreground beside deeper coverage

- **WHEN** 同一受光窄斜面在固定相机和光源下交替显示后方的背景板，且背景板位于所选前景射线的后方
- **THEN** Low 与 High 的前景接触可见性均为 1，同像素直接光及 D32 与 Off 对照匹配。局部深度证据不足以确认独立遮挡时，该候选保守交付无命中。

#### Scenario: Exit the sampled rectangle without borrowing a border depth

- **WHEN** 同一标样从偏移有效矩形中的透视和正交 View 观察，并改变实际渲染分辨率，射线分别遇到正交可重建的远面、同值空白或屏幕边界
- **THEN** 有效样点按其几何位置参与米制比较。空白和留边无命中，越界射线结束且无边缘重复取样。分辨率只改变离散采样和覆盖，步数、距离与厚度合同仍成立。

#### Scenario: Preserve a resolvable metric hit over a longer orthographic depth range

- **WHEN** 正交相机仅改变远面，薄片和接收面的投影覆盖保持一致，实际基础深度仍能区分厚度带内的遮挡差
- **THEN** Low 与 High 都保留这个命中及相应的直接光衰减。
