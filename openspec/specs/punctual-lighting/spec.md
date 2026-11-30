# punctual-lighting Specification

## Purpose

规定静态场景的方向灯、点光和聚光如何成为每个 View 的完整直接光输入，定义源强度单位、影响范围、当前帧的资源交付以及共享的入射光求值合同。

## Requirements

### Requirement: Assemble the complete visible punctual light set

每个受光 View SHALL 从其冻结场景及保守可见性结果取得标准灯。启用的方向灯 SHALL 独立于局部灯集合。无 range 的点光和聚光 SHALL 保持无距离截断。有限 range 的局部灯 SHALL 按世界影响球保守筛选，保留跨入或接触视锥的候选。正常 Physical Lighting 的可见体积另外 SHALL 按可能的世界出口范围保留局部灯。完整灯表 SHALL 合并两种接收域并保持每灯一次，局部影图 SHALL 沿自己的有效投影范围及预算从同一灯身份检查出口接收。工作集 SHALL 保留线性颜色、方向灯 lux、局部灯 candela、有效世界位置或发射方向，以及源 range 和锥角语义。节点缩放影响变换后的姿态，强度、range 和锥角各自沿用源值。Forward SHALL 求值完整集合中的每盏灯一次。

#### Scenario: Preserve light influence outside the camera frustum

- **WHEN** 同一 View 只含同点受光表面，有中心在视锥外而影响球跨入的有限灯、完全分离的有限灯、无截断的局部灯、方向灯和已隐藏的灯
- **THEN** 候选集合包含相交有限灯、无截断局部灯和方向灯，各灯只出现一次，完全分离及隐藏的灯被排除

### Requirement: Deliver the current light set to the shading pass

受光颜色输出 SHALL 读取与本次相机和场景对应的灯记录及有效数量。生成接口 SHALL 定义 CPU 和 Shader 共用的数据布局，图 SHALL 声明实际初始化与读取的范围及版本。无灯时 SHALL 使用零计数，前置深度保持原有资源及覆盖合同。灯表超出可绑定、可编码或可上传范围时 SHALL 报告原因，视口继续沿已接受输出和现有待确认或拒绝路径工作。只有完整、匹配且被正常图实际采样并接受的结果 SHALL 作为本次受光画面发布。

#### Scenario: Refresh a light set whose count has stayed the same

- **WHEN** 同一个已安全复用的帧槽观察同一 View，灯数量保持相同而强度或发射方向改变
- **THEN** 颜色读取新灯值和对应 View 常量，其他未回收槽仍使用各自的版本

#### Scenario: Retain the accepted output when the complete light set cannot be delivered

- **WHEN** 已有正常受光画面，而当前候选超出灯表容量或其匹配上传尚未接受，随后收到可完整交付的请求
- **THEN** 处理失败或等待期间保有上一接受结果及原因，后续可靠提交才确认完整新灯表产生的画面

### Requirement: Evaluate directional and local illuminance in standard units

方向灯 SHALL 用世界发射轴的反方向作为片元入射方向，从 lux 得到与位置无关的入射量。点光与聚光 SHALL 以片元到灯位的方向及米制距离求值，基础入射量为 `I/r²`。显式 range SHALL 使用 `max(1 − (r/R)^4, 0)`，无 range 时距离窗为 1。聚光 SHALL 在内锥保持全强度，在外锥及以外归零，两锥间按发射轴夹角的余弦差归一化后平方。每盏灯 SHALL 乘一次线性 RGB，局部灯与片元完全重合的无方向样点 SHALL 给出零直接贡献。

#### Scenario: Use directional illuminance independent of distance

- **WHEN** 方向灯的世界发射轴、线性 RGB 和 lux 固定，移动其节点位置，随后改变发射轴朝向
- **THEN** 位移不改变其入射量或方向，轴转向改变入射方向，照射到的片元按线性 RGB 得到各通道贡献

#### Scenario: Fall off by inverse square and respect a finite range

- **WHEN** 点光以相同 candela 分别在两倍距离上照射固定样点，并在另一帧指定有限 range
- **THEN** 无 range 时远样点入射量为近样点的四分之一，有限灯按距离窗衰减并在 range 边界及外侧归零

#### Scenario: Apply spot attenuation on the emitter side

- **WHEN** 聚光的光源和样点距离固定，仅旋转发射轴，使样点分别位于内锥、两端余弦的中点以及外锥外
- **THEN** 角衰减分别为 1、1/4 和 0，样点在灯轴背面时同样为零

### Requirement: Apply visibility to the matching direct light contribution

完整灯表的每盏灯 SHALL 从同一 View、Scene 及带 generation 的灯身份取得其可用阴影输入或中性对应。交付给光照的引用 SHALL 对应本轮有效灯行及已定义且获准查询的组。排序、灯表复用、区域复用和同一源槽的灯替换 SHALL 不把旧灯或另一盏灯的阴影交给当前灯。

共享直接光求值 SHALL 以对应查询的 visibility 对该灯的直接贡献加权，同时沿用其颜色、物理强度、距离、角度和表面响应约定。灯不具备阴影组或样点超出覆盖时 SHALL 以 1 求值该灯。IBL、自发光或其他灯的贡献保持各自的求值权重。

#### Scenario: Preserve independent contribution after a light mapping changes

- **WHEN** 一个接收表面同时由可区分颜色的聚光和点光照明，某盏灯被遮挡，随后改变灯表排列或用带新 generation 的灯复用原槽
- **THEN** 逐灯 HDR 差值对应当前实际受遮挡的那盏灯。获拒绝阴影预算的灯仍保有原本的衰减和颜色贡献，新灯按照当前配对的阴影输入求值。

### Requirement: Evaluate the thin transmission contribution of the matching light

薄壁 Refractive 颜色 SHALL 由共享逐灯求值消费同一冻结 View 的完整方向与局部灯列表，以薄壁 microfacet BTDF 计算背面入射的透射。方向、距离、范围及角衰减 SHALL 使用真实同点薄壁出入口与现有物理单位。透射使用定向几何侧、共享着色法线、有效 IOR 调制的粗糙度和背面入射余弦。反射与透射各自使用其入射方向和阴影查询权重；薄壁偏移按真实指向光源的几何侧确定。每一直接项 SHALL 计入一次其入射余弦、灯能量及本轮预曝光。

匹配影图存在时，透射能接收由原不透明或 MASK caster 提供的可见性。活动 Refractive 仅作为接收表面，常规灯影图的投射沿非折射材质合同。阴影保持常规可见性近似，环境替换与背景辐亮度沿间接光合同求值。

#### Scenario: Isolate back-side lighting and its current visibility

- **WHEN** 镜像双面薄壁材质前后分别有可区分的方向或有限局部灯。后方有可启闭的有效 caster，环境和输入背景辐亮度固定，另有零透射与一档曝光对照
- **THEN** 后方灯的可见差值由薄壁 BTDF 和该灯实际距离、方向及阴影决定，正面反射与其他项保持自身权重。边界角度的结果有限，未遮挡且可表示的逐灯响应按曝光比例变化。活动折射 Draw 无新增常规 caster 深度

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
