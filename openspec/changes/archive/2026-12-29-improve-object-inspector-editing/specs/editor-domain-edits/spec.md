# Spec Delta

## ADDED Requirements

### Requirement: Preserve authored values through compact object editing

Inspector SHALL 将紧凑显示与实际创作值分开。未编辑的本地变换、灯参数、材质因子、颜色和 UV 变换保留原精度及单位语义。确认数字时 SHALL 校验完整的有限输入、单位换算、字段范围及目标类型的可表示性，不能以截断、取前缀或舍入越界值取得成功。应用时只合入本次编辑的字段或分量，复核当前目标及其约束。拒绝不改变已接受值、版本或历史。

材质和纹理 SHALL 以实际稀疏记录区分继承与覆盖。保留已支持的显式同值、零、false 和显式无限。单纯查看或转出未改动的字段不得产生覆盖。已有的显式固定操作仍可写入与源值相等的覆盖。重置 SHALL 只恢复标明的字段或槽的继承，重新求值后仍须符合当前组合，撤销、重做与 v1 保存重开保留这种区别。

#### Scenario: Leave a precise value untouched while editing a neighbour

- **WHEN** 用户查看长小数的本地平移、由四元数显示的旋转和线性颜色，聚焦后原样转出，只改颜色中的一个通道并保存重开
- **THEN** 变换不发生舍入或重算写回，未编辑通道保持原值，只有该颜色字段的新值被提交，旁边的继承字段仍未覆盖

#### Scenario: Reject a value before it rounds into range

- **WHEN** 用户确认一个略大于 1 但转为单精度后会等于 1 的衰减色通道，随后改为合法的 1
- **THEN** 第一次指出值域错误并保留原通道和历史，第二次接受合法末值，其余通道不变

#### Scenario: Reset only one explicit override

- **WHEN** 在同源的两个实例中为一个实例设置显式零或与源相等的扩展因子，另保留其它覆盖及显式无限衰减距离。用户重置一个字段，再撤销、重做并另存重开
- **THEN** 只有目标字段在继承和显式值之间切换，界面与保存内容一致。其它合法覆盖、另一个实例和模型源均不变。若恢复继承会形成不合法组合，则指出原因并保留原覆盖

### Requirement: Preview a continuous object edit as one reversible gesture

对象页 SHALL 支持拖动可调数值与颜色，在同一活动手势内按编辑边界预览合法采样。局部变换、灯、材质和适用的纹理变换沿各自的单位与校验进入真实场景。匹配的后续帧可见其效果。等待、未参绘、拒绝或旧图 SHALL 保留实际身份，不把控件变化当成画面确认。

一次正常释放 SHALL 以最后接受的合法采样结算，拒绝的采样不得部分生效。仅净变化形成一条历史。取消时 SHALL 为仍有效的原目标恢复开始时的精确字段及覆盖状态，目标已退役则不得向替代对象恢复。拖回起点且无显式固定意图时同样恢复原稀疏状态。取消或无净变化均保留原重做分支。活动手势期间暂停历史重放。

#### Scenario: Preview and replay an inherited roughness

- **WHEN** 从继承的粗糙度开始跨帧拖动，在释放前有匹配的正常受光画面，随后正常释放并撤销重做
- **THEN** 画面在释放前已反映中间值，末值仅覆盖该实例的该源槽。一次撤销恢复继承，一次重做恢复末值覆盖，画面随各自的实际接受结果更新

#### Scenario: Cancel a preview without consuming redo

- **WHEN** 已有可重做编辑，用户分别拖动灯强度后失焦、选色时按 Esc，或将原来继承的因子拖回起点释放
- **THEN** 没有残留的中间值、额外覆盖或新历史，原重做仍可执行。有效预览与恢复按实际修改推进场景版本，未完成手势不会因恢复输入而继续

#### Scenario: Reject a coupled sample during a drag

- **WHEN** 聚光内锥已经接受合法预览，后续采样触及或超过外锥，随后正常释放
- **THEN** 越界采样给出原因，不改外锥和最近合法值。正常结束只记录首值至最后合法值的净变化，若没有接受过变化则无新增记录

### Requirement: Edit object colors in an explicit color space

材质与灯的颜色 SHALL 同时提供线性数值和可展开选择的显示色块。界面 SHALL 明示颜色域，色块由线性 RGB 转为 sRGB 显示，选择的显示色按逆变换写成线性 RGB。alpha 是独立线性分量。打开、查看或关闭选色器不将显示精度写回。超出普通显示范围但字段允许的值 SHALL 保留线性编辑能力并提示显示限制，不能因显示限幅而被改写。

#### Scenario: Pick mid-grey without changing opacity

- **WHEN** 用户在基色选择器选择归一化 sRGB 灰度 0.5，保留原 alpha，再撤销重做和保存重开
- **THEN** 线性 RGB 约为 0.214，未调的 alpha 不变。显示色块与该线性值相符，单次颜色手势只占一条记录，重开不重复转换

#### Scenario: Inspect an out-of-display-range specular factor

- **WHEN** 用户展开含大于 1 的合法线性镜面颜色分量的色块，再原样关闭，并查看一盏灯的颜色与强度
- **THEN** 镜面颜色的显示限制可见，原分量仍可精确查看和输入，未产生新历史。灯色保持线性，光度强度继续独立使用 lux 或 cd

### Requirement: Inspect and edit grouped material layers and texture slots on the original primitive

对象页 SHALL 保留当前材质支持的全部常用及扩展字段、适用槽和限制说明。每槽分别标识图像来源或缺席、用途和颜色或通道解释、适用的采样器、UV 集与变换及其覆盖状态。继承图像时仍可独立修改采样设置。无有效 UV、切线、字段资格或组合不支持时 SHALL 明示限制或拒因，保持原值和历史，并保留合法的恢复入口。当前请求与实际参与着色的结果始终可区分。

确认修改后的项目纹理路径 SHALL 只向该实例、固定模型版本、源 Primitive 和槽发起一次来源请求。等待期间沿用已接受值。请求、文档、原目标和原来源均有效时才可合入最新采样设置，经校验接受后按净变化记录一次。切换查看对象不能把已确认请求改投新对象。取消、同槽清除、取代、目标退役或文档失效后 SHALL 丢弃迟到结果。失败保留已接受状态，原目标仍在时可就地修正路径重试。

#### Scenario: Inspect existing layers and unavailable combinations

- **WHEN** 用户查看清漆与薄膜联用的实例，再查看继承 IOR 为零的材质、Unlit 和受限的 BLEND 组合
- **THEN** 适用分组、覆盖和重置可达，兼容 IOR 只读，Unlit 显示实际作用范围。受限组合有原因和可行的恢复入口，诊断帧或其它实例的成功不会确认当前层已受光

#### Scenario: Change sampling on an inherited image

- **WHEN** 用户在继承基色图像的槽修改采样器和 UV 偏移，比较线性数据槽，再尝试缺失的 UV 或无法取得切线框架的法线槽，最后重置基色槽
- **THEN** 图像继承与采样覆盖同时可辨，颜色与数据用途不混用。不可用项无法误写，整槽重置只撤去该槽覆盖，重放及重开与实际采样一致

#### Scenario: Confirm a texture and navigate while it loads

- **WHEN** 用户输入有效的 `Assets/Textures` 项目路径后转到另一字段，加载期间完成其它合法编辑并查看同源另一实例
- **THEN** 仅发起一次请求。成功只写回原槽且保留其间已接受的其它编辑。CPU 等待、场景接受和匹配的正常画面可以区分，当前查看的另一实例不受影响

#### Scenario: Correct a failed path or retire a pending source

- **WHEN** 用户提交越界路径或解码失败的图像，修正后在等待期间取消、重置同槽或改用另一个来源，旧请求随后完成
- **THEN** 可定位失败的槽和原因并修正。旧请求不产生覆盖或历史，即使该槽原先没有覆盖也不迟到回填。只有仍合格的新请求能产生新编辑
