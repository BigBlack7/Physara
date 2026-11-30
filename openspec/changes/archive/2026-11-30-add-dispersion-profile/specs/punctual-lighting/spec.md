# Spec Delta

## MODIFIED Requirements

### Requirement: Evaluate transmitted punctual light from the estimated volume exit

活动体积 SHALL 由同一 View 全灯表计算背侧 BTDF 和实际入口的反射。体积的点、聚光透射 SHALL 使用估计出口的朝灯方向、距离、范围和角衰减，方向灯使用该灯原方向。入口与出口的可用灯权重 SHALL 独立判断。反射和透射 SHALL 在各自位置及实际几何侧查询可见性，沿既定影图合同交付。透射使用同一有效 IOR、粗糙度和世界光程，并计入一次入射余弦、物理灯能量、预曝光与透过率。零路径沿薄壁出口求值，活动折射几何的常规投影资格沿现有规定。

RGB 质量下，每一波段的背侧透射 SHALL 从所属出口计算真实入射、米制距离、范围、聚光锥、可见性、IOR 调制粗糙度与吸收，只取该波段颜色分量。全灯表及候选影图 SHALL 依据可以到达任一有效体积出口的保守范围选择，同一灯保持单个原有身份。入口反射 SHALL 保持现有单次表面响应。每波段的有效透射保有与当前预曝光、实际灯贡献及遮挡的对应关系。

#### Scenario: Resolve an exit inside a local light's reach

- **WHEN** 当前有限局部灯能到达体积估计出口而入口在灯的范围或锥角之外，背侧有可启闭的有效 caster，另有方向灯和零光程对照
- **THEN** 有效背照符合出口距离、方向、衰减和可见性，按世界光程吸收。入口不应因此产生该背照的反射。覆盖与透射无关，方向灯和同点对照只出现各自允许的变化

#### Scenario: Illuminate and shadow a volume exit beyond the camera far plane

- **WHEN** 同一正交 View 的远端缩短后仍看见体积入口，有限点光的影响球完全位于主视锥外且能到达出口，在点光和出口之间切换可投影的遮挡物
- **THEN** 缩短前后的开关灯背照差相符，获准的局部影图按同一灯身份遮挡出口。该 View 只留下同点薄壁接收时，前述灯球随原视锥合同剔除

#### Scenario: Preserve a short light distance after a long volume path

- **WHEN** 正常光程和长光程各有同一有限点光位于出口后 0.4 m，透射与灯参数相同，两次出口到灯的真实米制距离都可表达
- **THEN** 两次背照差值相符，出口位置的长位移保留该局部距离

#### Scenario: Deliver a lit and shadowed band at different exits

- **WHEN** 一盏有限局部灯可以到达某个外侧波段出口但到不了中心出口和入口，切换仅挡住该灯与有效波段之间的 caster，并以 Single IOR 对照
- **THEN** 有效波段按自己的 BTDF、世界光程、灯距和实际影图产生或失去背照，中心没有此灯的透射响应，入口反射保持其独立合同。Single IOR 与中心出口的可达性一致
