# Spec Delta

## MODIFIED Requirements

### Requirement: Apply a viewport pick only for the latest matching selection intent

会话 SHALL 为合格拾取和显式选择共用新旧顺序。后续合格视口点击、层级树选择和显式清空 SHALL 取代先前拾取，即使选择值相同。完成结果 SHALL 在本轮文档、输入与选择意图更新后验证，再经会话选择入口应用。选择 SHALL 保持为会话状态。

请求及其完成结果 SHALL 匹配原请求身份、活动 Scene 及渲染内容版本、View 身份与有效映射代、目标 extent、取景相机版本和当前有效图像。按下来源须能追溯到确切的已呈现颜色代与提交，拾取复制须独立匹配自己的接受和完成结果。映射代覆盖影响命中的布局、窗口度量、取景配置、实际预览、渲染路径、覆盖程序代与叠加命中条件。普通帧在这些依据相同且仍有合格图像时更替颜色产物或采样 jitter，SHALL 允许未完成的当前请求继续。冻结、换场景、隐藏、失焦、取景或命中依据失效、切入诊断、切换叠加或丧失匹配的已呈现图像 SHALL 退役相应请求。重新回到相同模式或布局不能复活原意图。已发出的工作仍按其原提交安全完成。

成功解析的非零索引 SHALL 在应用前验证捕获实体的 Scene 和 generation，并仅选择当前仍有资格的同一身份。最新且匹配的 `NoHit` SHALL 清空选择。`Pending`、`Stale` 和 `Failed` SHALL 保留当时的选择。越界索引或读回失败 SHALL 按失败报告，失去时效的命中和背景 SHALL 同样丢弃。

#### Scenario: Preserve the latest explicit selection when an older pick completes

- **WHEN** 一次拾取在途，用户随后再次单击、选择层级树中已选行或显式清空，旧结果在同轮或后续轮完成
- **THEN** 仅当前意图可作用于选择，旧的碰撞或背景结果均无法覆盖它

#### Scenario: Discard an old identity after delete, slot reuse or document replacement

- **WHEN** 原目标在读回前删除，或者同一槽位被恢复的实体复用，或者另一个 Scene 已成为活动文档
- **THEN** 原身份的迟到结果不能选择新对象，Undo 或重新打开同一路径均只接受新的有效点击

#### Scenario: Invalidate the mapping when its context changes

- **WHEN** 某次请求产生后，窗口度量、View extent、有效矩形或相机取景变化，或主视口隐藏后重开
- **THEN** 旧请求保持失效，即使重新使用相同位置或尺寸。相同取景的正常帧推进及 TAA jitter 变化允许当前请求成功完成

#### Scenario: Distinguish a valid background from stale or failed data

- **WHEN** 当前请求先得到一次合法背景，稍后另一次请求得到越界非零索引或过期背景
- **THEN** 只有合法背景清空选择，越界返回失败，过期背景保留当前选择

#### Scenario: Ignore a late hit and a late background after a mode round trip

- **WHEN** 拾取仍在途，用户切入材质或阴影诊断再返回，或切换叠加后恢复，随后原命中或背景返回
- **THEN** 旧结果不改选择。新的合格点击可以正常完成，期间只要命中依据未变，正常换帧及 TAA 抖动不使它过期

#### Scenario: Retire an unpresented pick without losing the selected object

- **WHEN** 已选灯后点击模型，复制已提交但窗口交换失败，下一轮仅显示旧色，原读回先于下一幅有效图完成
- **THEN** 复制按原提交退休，选中灯保持，旧色不能操作该灯。下一次成功呈现不补用旧结果

## ADDED Requirements

### Requirement: Keep selection feedback on one live entity

层级、选中名称、Inspector、图标高亮、轮廓和手柄 SHALL 共同指向当前文档中同一存活实体，允许没有选择。名称相同、共享模型和复用槽位不赋予相同身份。任一入口改变选择后，旧目标的编辑资格 SHALL 立即结束。已封存界面与新选择处于不同轮次时，不能把旧名称与另一实体的高亮、轮廓或可操作手柄同时展示为当前选择。下次能完整展示时各处 SHALL 一致，缺少配对覆盖时省略相应标记。

用户 SHALL 能从层级选择无法直接点选的存活对象并发起聚焦。层级可见时能定位拾取结果，更新不抢走正在使用的其它面板或文本焦点。单纯选择、清空或查看限制 SHALL 不修改文档、相机或撤销重做记录。

#### Scenario: Deliver a pick between layout and composition

- **WHEN** 界面按选中灯构建后，球体的有效拾取完成，或两个同名同源实例间发生选择变化
- **THEN** 无一帧把旧名称与新目标的选中标记混为一项。层级、详情、可见轮廓与可用手柄随后对应实际选中的唯一实体，旧手柄不能修改新目标

#### Scenario: Reach a blended surface from the hierarchy

- **WHEN** 一个普通 BLEND 表面覆盖另一个可选实体，用户点选重叠处后再从层级选择该 BLEND 实体
- **THEN** 点击选到后方合格目标，层级选择改为 BLEND 实体，可查看其名称并聚焦。启用叠加时轮廓按该实体实际可见覆盖显示，选择过程本身没有新增编辑

### Requirement: Frame a selection or the scene through the main View

聚焦选择 SHALL 使用所选实体的世界几何范围，组取其有界子树。缺少几何范围时，灯、相机或空节点 SHALL 以本实体局部原点变换后的世界位置为取景中心。全场景取景 SHALL 容纳场景中所有可见且有界的几何，包括当前视锥外的对象。没有几何时可按可见灯和相机的位置取景。两项使用有效画幅和导航镜头，保持有限位姿并在近面和画幅边缘留出余量，不解除隐藏、不改变对象、灯或场景相机，也不承诺消除遮挡或让诊断中缺席的表面参绘。

绑定场景相机时，操作前 SHALL 明示将切到导航。取景来源的切换与新导航位姿 SHALL 同属一次可保存的主 View 编辑，保留其它请求。每次净变化形成一条历史，Undo 恢复原来源与位姿，Redo 恢复取景结果。离散取景跳转及其重放 SHALL 使旧图像映射和不相容的时域前驱失效，匹配新图到达前不得沿用旧图命中。

无选择时聚焦不可用。目标失效、无有效范围或画幅、无法产生合法位姿、编辑受阻时 SHALL 提供原因并保留原请求、版本和历史。同值操作不产生新历史。合法请求已接受但画面尚不可用时，保留请求并报告真实等待或失败。

#### Scenario: Frame a sphere from an authored orthographic camera

- **WHEN** 参考场景使用正交场景相机，用户选择球体，执行明确切换导航的聚焦操作，再撤销和重做
- **THEN** 球体在导航画幅中居中且完整，占画幅的比例大于全景时，场景相机投影与位姿原样保留。一次撤销恢复原相机引用和原导航位姿，一次重做恢复取景。保存后重开按现行文档规则恢复相机请求

#### Scenario: Fit an offscreen group and return to the whole scene

- **WHEN** 在窄画幅从层级选中含视锥外子物体的组，聚焦后再执行全场景取景，并另对一盏远离场景原点的无几何灯聚焦
- **THEN** 首次容纳组内有界几何，随后所有可见有界几何都落入有效画幅。灯按自身世界位置定位，操作保留当前选择及其属性

#### Scenario: Refuse a framing request without a partial camera switch

- **WHEN** 绑定场景相机时取景目标失效或画幅不可用，或对没有可定位对象的空场景请求全场景取景
- **THEN** 可查拒因，原取景来源、导航位姿与历史不变，恢复有效条件后须重新操作
