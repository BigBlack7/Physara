# Spec Delta

## ADDED Requirements

### Requirement: Evaluate transmitted punctual light from the estimated volume exit

活动体积 SHALL 由同一 View 全灯表计算背侧 BTDF 和实际入口的反射。体积的点、聚光透射 SHALL 使用估计出口的朝灯方向、距离、范围和角衰减，方向灯使用该灯原方向。入口与出口的可用灯权重 SHALL 独立判断。反射和透射 SHALL 在各自位置及实际几何侧查询可见性，沿既定影图合同交付。透射使用同一有效 IOR、粗糙度和世界光程，并计入一次入射余弦、物理灯能量、预曝光与透过率。零路径沿薄壁出口求值，活动折射几何的常规投影资格沿现有规定。

#### Scenario: Resolve an exit inside a local light's reach

- **WHEN** 当前有限局部灯能到达体积估计出口而入口在灯的范围或锥角之外，背侧有可启闭的有效 caster，另有方向灯和零光程对照
- **THEN** 有效背照符合出口距离、方向、衰减和可见性，按世界光程吸收。入口不应因此产生该背照的反射。覆盖与透射无关，方向灯和同点对照只出现各自允许的变化

#### Scenario: Illuminate and shadow a volume exit beyond the camera far plane

- **WHEN** 同一正交 View 的远端缩短后仍看见体积入口，有限点光的影响球完全位于主视锥外且能到达出口，在点光和出口之间切换可投影的遮挡物
- **THEN** 缩短前后的开关灯背照差相符，获准的局部影图按同一灯身份遮挡出口。该 View 只留下同点薄壁接收时，前述灯球随原视锥合同剔除

#### Scenario: Preserve a short light distance after a long volume path

- **WHEN** 正常光程和长光程各有同一有限点光位于出口后 0.4 m，透射与灯参数相同，两次出口到灯的真实米制距离都可表达
- **THEN** 两次背照差值相符，出口位置的长位移保留该局部距离

## MODIFIED Requirements

### Requirement: Assemble the complete visible punctual light set

每个受光 View SHALL 从其冻结场景及保守可见性结果取得标准灯。启用的方向灯 SHALL 独立于局部灯集合。无 range 的点光和聚光 SHALL 保持无距离截断。有限 range 的局部灯 SHALL 按世界影响球保守筛选，保留跨入或接触视锥的候选。正常 Physical Lighting 的可见体积另外 SHALL 按可能的世界出口范围保留局部灯。完整灯表 SHALL 合并两种接收域并保持每灯一次，局部影图 SHALL 沿自己的有效投影范围及预算从同一灯身份检查出口接收。工作集 SHALL 保留线性颜色、方向灯 lux、局部灯 candela、有效世界位置或发射方向，以及源 range 和锥角语义。节点缩放影响变换后的姿态，强度、range 和锥角各自沿用源值。Forward SHALL 求值完整集合中的每盏灯一次。

#### Scenario: Preserve light influence outside the camera frustum

- **WHEN** 同一 View 只含同点受光表面，有中心在视锥外而影响球跨入的有限灯、完全分离的有限灯、无截断的局部灯、方向灯和已隐藏的灯
- **THEN** 候选集合包含相交有限灯、无截断局部灯和方向灯，各灯只出现一次，完全分离及隐藏的灯被排除

### Requirement: Evaluate the thin transmission contribution of the matching light

薄壁 Refractive 颜色 SHALL 由共享逐灯求值消费同一冻结 View 的完整方向与局部灯列表，以薄壁 microfacet BTDF 计算背面入射的透射。方向、距离、范围及角衰减 SHALL 使用真实同点薄壁出入口与现有物理单位。透射使用定向几何侧、共享着色法线、有效 IOR 调制的粗糙度和背面入射余弦。反射与透射各自使用其入射方向和阴影查询权重；薄壁偏移按真实指向光源的几何侧确定。每一直接项 SHALL 计入一次其入射余弦、灯能量及本轮预曝光。

匹配影图存在时，透射能接收由原不透明或 MASK caster 提供的可见性。活动 Refractive 仅作为接收表面，常规灯影图的投射沿非折射材质合同。阴影保持常规可见性近似，环境替换与背景辐亮度沿间接光合同求值。

#### Scenario: Isolate back-side lighting and its current visibility

- **WHEN** 镜像双面薄壁材质前后分别有可区分的方向或有限局部灯。后方有可启闭的有效 caster，环境和输入背景辐亮度固定，另有零透射与一档曝光对照
- **THEN** 后方灯的可见差值由薄壁 BTDF 和该灯实际距离、方向及阴影决定，正面反射与其他项保持自身权重。边界角度的结果有限，未遮挡且可表示的逐灯响应按曝光比例变化。活动折射 Draw 无新增常规 caster 深度
