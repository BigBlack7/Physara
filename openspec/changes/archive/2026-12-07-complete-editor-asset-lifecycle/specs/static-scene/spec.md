# Spec Delta

## ADDED Requirements

### Requirement: Adopt an explicitly confirmed model version as one scene transaction

同一活动文档中相同规范模型路径与已解析源 scene 的实例 SHALL 作为同组采用候选。仅有目录中的新记录 SHALL 保持所有实例原固定版本。普通导入请求若将为现有组混入不同源指纹，SHALL 拒绝并提供组级恢复原因。采用 SHALL 针对匹配的 Scene、当前组成员及基准版本，在已确认匹配候选及其 GPU 资格后于 CPU 帧边界整体提交。

兼容采用 SHALL 建立受影响的 SourceRef、节点、Primitive 及材质槽的一一关联，并以新固定模型验证所有保留的实例覆盖。来源关系以可验证的源身份或等价映射为依据。仅同名、同数量或同一旧索引的观察不足以授予换绑资格。成功 SHALL 保留实例与成员的稳定 ID、仍存活的 entity generation、作者编辑的层级、局部 TRS、组件及稀疏覆盖，重新求值依赖的源定位与派生范围，并发布本次涉及的文档、提取和内容版本。实际改变的静态内容按新的版本进入各 View。

候选或受影响组发生失配、取消、拒绝或映射冲突时，Scene SHALL 保留当前活动内容与编辑历史并给出对应原因。首次显式采用通过的前后两个固定版本 SHALL 可沿有界编辑历史重放，重放使用实际接受过的两端及同一场景事务校验。先前版本在冷驻留时沿正常帧准备，保存资格沿当前源校验。

#### Scenario: Adopt a validated dependency change for multiple instances
- **WHEN** 同源两个实例含各自改动和纹理覆盖，重导入后节点及槽关联可证明，源节点曾被重挂且另一个源节点此前已删除
- **THEN** 用户确认的同一事务为两实例切换有效版本，保留实体身份、重挂、删除结果及合法覆盖。依赖几何和材料重新从新代解析，后续提取收到相同的新结构和内容身份

#### Scenario: Reject an ambiguous change with unchanged names and counts
- **WHEN** 源仍有同样的节点名称和数量，或相同的 Primitive 槽数，但条目重排导致源关联无法证明，或候选使原覆盖的 UV 或材质组合失效
- **THEN** 给出关联或覆盖原因，整组继续使用各自原固定内容，稳定身份、创作值和版本仍可用

#### Scenario: Reject a candidate prepared for a previous group or scene
- **WHEN** 候选等待或已就绪时改变同源实例成员、覆盖或来源绑定，随后交回过期确认，或文档已被替换
- **THEN** 过期候选不能应用。仍需采用时，系统以当前有效组重新取得候选资格

#### Scenario: Replay an accepted adoption by fixed source endpoints
- **WHEN** 用户完成兼容采用并在同一文档执行对应 Undo 和 Redo
- **THEN** 每次实际重放采用该项事务已接受的固定版本，正确恢复关联和创作值，并按各自版本继续匹配正常绘制和保存资格

### Requirement: Replace a conflicted model group through explicit reinstantiation

映射冲突可通过明确确认后重新实例化受影响组。系统 SHALL 先验证新固定源的完整替换、父引用与所需驻留资格，再提交替换。重新实例化 SHALL 在确认时说明会被替换的源实体、覆盖与受影响的层级范围，合法的根放置与无关实体保持有效。旧实体的运行期身份 SHALL 退役，新实体取得合法的新身份，关联选择和相机引用沿现有领域事务处理。失败或取消 SHALL 保留整个旧组。

#### Scenario: Reinstantiate after a topology conflict
- **WHEN** 候选结构与活动同源组不兼容，用户检查受影响范围并确认替换
- **THEN** 合法的新组一次发布，旧选择和相机引用按既有规则失效或退回，另一次取消或新源无法准备时完整旧组仍有效
