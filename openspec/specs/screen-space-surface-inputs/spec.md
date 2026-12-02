# screen-space-surface-inputs Specification

## Purpose

规定静态场景的单样本屏幕消费者怎样从本 View 同一次绘制取得完整的透明前表面、基底追踪资格、当前采样空间中的位置以及可逐层查询的代表性主深度，为遮蔽、接触阴影与反射提供共同的输入合同。

## Requirements

### Requirement: Deliver the current complete opaque surface to screen consumers

Forward、Forward+ 与 Deferred 的单样本屏幕输入 SHALL 标识所属 View、实际渲染栅格与有效矩形、生产相机及该次图的最终表面版本。有效像素 SHALL 同时交付可采样主 D32、显式几何覆盖、世界空间单位基底着色法线和一次几何粗糙度过滤后的感知粗糙度。只使用在相同 Draw、实例材质、剔除、MASK 与 Reverse-Z 遮挡合同下实际胜出的核心、扩展或 Unlit OPAQUE/MASK 片元。等深时采用该路径实际颜色的胜出次序。Forward 与 Forward+ 使用颜色也消费的主 D32。Deferred 的完整输入在必要的辅助覆盖后才可读。天空、BLEND、Refractive 和有效矩形外均无该表面的覆盖。

覆盖 SHALL 可独立于 raw depth 和反射资格确定。有限远平面上通过测试的 D32=0 片元保留表面数据。同值的背景在图初始化与存储复用后继续报告无覆盖，无效通道不作为法线和粗糙度使用。

#### Scenario: Match the nearest surface through opaque and transparent routes

- **WHEN** 冻结输入包含前方 Unlit MASK、前后不透明扩展、后方核心接收面及在它们前方胜出的活动折射和 BLEND，按三条路径声明屏幕输入和正常颜色
- **THEN** 遮罩孔、截止边界和遮挡处的深度、法线及粗糙度对应透明前的实际胜出表面。后段折射可改写代表性深度，屏幕输入仍可读取较早版本。Deferred 的读者在最后一次辅助覆盖之后执行。

#### Scenario: Preserve the actual tie winner and initialized coverage

- **WHEN** 同一 View 包含跨批次等深表面、有限远平面、未覆盖像素及图像外留边，随后用可复用的存储准备覆盖已经消失的帧
- **THEN** 各路径的共同表面跟随自己的等深颜色胜出者，远平面保持覆盖及 raw zero。空白、留边及失去几何覆盖的像素均没有有效表面。

### Requirement: Expose isotropic base reflection eligibility on demand

请求 SSR 基底资格的消费者 SHALL 可独立读取覆盖和追踪资格。资格仅表示胜出像素有可追踪的各向同性基底 GGX 波瓣，按其实际有效材质和片元波瓣状态确定。Unlit、各向异性仍生效的基底、未覆盖像素及后段透明表面 SHALL 无此资格。具有合法基底的清漆、sheen、IOR/specular 或薄膜扩展 SHALL 继续交付基底法线和粗糙度。上层波瓣各自的取样参数不进入此合同。没有资格的有效不透明像素继续作为深度遮挡源。未请求资格时，读者不得将缺失字段解释成已测量值。

#### Scenario: Distinguish coverage from reflection eligibility at the front surface

- **WHEN** 有资格的核心面被活动各向异性或 Unlit 遮挡，另有使用各向异性强度图且实际退回各向同性的纹素，以及基底与清漆法线不同的片元
- **THEN** 被遮挡核心的资格不泄漏到胜出的各向异性和 Unlit，二者仍有深度覆盖。退回各向同性的合法基底有资格。清漆片元交付基底法线、粗糙度及对应资格，核心照明路由和可见分类保持其各自的含义。

### Requirement: Reconstruct position in the current raster camera

屏幕位置重建 SHALL 先使用本 View 的有效矩形、采样像素中心、图像轴向和本帧主相机的 `[0,1]` Reverse-Z。以实际采样投影的逆变换及齐次除法恢复 view-space 位置和正向视深 `-z`，需要世界相对方向或位移时使用同一相机的对应变换。有限与无限远透视、有限正交均取各自的当前矩阵。已包含在投影中的 jitter 只应用一次。越界、背景或得到不可表示位置的样本 SHALL 标为不可重建，不提供伪造的有限位置；其真实光栅覆盖仍可独立查询。

#### Scenario: Reconstruct a displaced projected pixel with padding

- **WHEN** 具有非零矩形偏移且显示尺寸不同的 View 使用偏移采样投影绘制已知平面，分别用有限透视和无限透视观察可表示的样点
- **THEN** 原栅格的有效像素中心重建到独立几何参考的相机相对交点，留边和无覆盖位置不重建。改变显示画布而保持实际渲染采样不变时，重建位置一致。

#### Scenario: Reconstruct orthographic depth zero and preserve invalid position state

- **WHEN** 有限正交 View 的远面片元与空白均为 raw zero，而无限远透视下有样本的齐次逆变换不能给出有限位置
- **THEN** 正交有效片元重建到有限远面，空白无位置。不可表示的样本明确不可重建，覆盖查询仍报告真实结果。

### Requirement: Build a representative reverse-depth hierarchy for declared readers

请求层级的读者 SHALL 获得与完整表面配对、从有效矩形原点对应到层级局部原点的层级，包含已交付级数和各级尺寸。基础级 SHALL 对应原栅格中每个像素的 raw D32 及覆盖。每一后续级每轴尺寸为前级的一半向下取整，最小为一，末级最大范围为 1×1。每个源格 SHALL 归属一个目标格的连续区域，奇数尾行列进入各轴末格。每一目标格 SHALL 按固定顺序从其区域挑选一个有效的主 Reverse-Z 代表值。有有效输入就保留有效性和一个实际样本值，区域全空才输出无效状态。层级值不表达保守遮挡边界或线性深度。

声明的读写和原生取样范围 SHALL 限定到实际生产并可读取的子资源。只交付存活读者需要的从基础级到最高请求级的连续前缀。未生产或越界的级 SHALL 报告不可用。依赖精确 hit depth 的消费者使用相应像素的基础表面，粗层表示区域内的近似信息。

#### Scenario: Preserve a covered zero on the trailing edge of an odd hierarchy

- **WHEN** 偏移矩形的宽高为奇数，只有尾行列相交处有 D32=0 的有效有限远面，另有更窄的单轴区域交付同样的层级
- **THEN** 基础级正确映射源原点，尾部有效性传至其逐级所属格，直到已请求的末级。其它全空区域保持无效。原生读回的尺寸与已交付级数一致。

#### Scenario: Sample a representative surface depth without crossing a boundary

- **WHEN** 同一降采样区域跨越近、远几何和背景，读取基础级与一个已请求的较粗级，随后请求相邻尚未生产的级
- **THEN** 基础级各像素维持实际覆盖及深度。较粗级从其区域选择约定的有效 raw depth，结果仍是原样本而不会产生两个表面之间的虚假深度。未交付级显示不可用。
