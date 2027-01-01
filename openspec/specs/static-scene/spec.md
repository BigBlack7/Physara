# static-scene Specification

## Purpose

规定静态 Scene 对实体、实例和创作参数的所有权，以及编辑事务、源模型定位、世界变换和独立版本的可观察合同，为持久化与后续只读帧提取提供一致的 CPU 数据。

## Requirements

### Requirement: Distinguish persistent entities from live handles

Scene SHALL 为每个实体分配文档内唯一的非空稳定字符串 `EntityId`，并在快照和恢复时保留该身份。运行期实体访问 SHALL 校验 Scene 身份以及目标槽和 generation。新建实体使用新 ID，历史恢复原实体时可恢复原 ID 并取得新的运行期 handle。Scene SHALL 提供按稳定 ID 查找当前 handle 的入口。

#### Scenario: Reuse a deleted slot with a fresh generation
- **WHEN** Scene 删除一个已选中的实体，随后复用其槽位创建实体，先前的选择或待处理请求交回旧身份
- **THEN** 新实体取得独立的稳定 ID 和有效 handle，旧身份失效，迟到结果无法影响新实体

#### Scenario: Restore an entity into another scene lifetime
- **WHEN** 已保存的实体在重开的文档中恢复，或者历史在同一文档中撤销删除
- **THEN** 可按原稳定 ID 找到恢复的实体，删除或替换前的运行期身份仍被拒绝

### Requirement: Instantiate independent editable model instances

Scene SHALL 从一个 `CpuReady` 模型的所选源 scene 在单次事务中创建实例根和该 scene 的静态节点。实例 SHALL 持有其有效不可变模型版本。节点和 Primitive 槽的来源 SHALL 在该实例及对应源版本内解析，每个实例内同一源节点最多映射到一个实体。节点的名称、local TRS、层级、物体标志及相机和灯值 SHALL 由 Scene 持有，网格和共享材质 SHALL 从固定版本取得。

普通实例化 SHALL 支持在创建时指定实例根的合法局部平移，缺省沿用原点。无父级时该平移就是世界位置。该事务 SHALL 让调用者准确识别所创建的根，保持所有源根之间及子节点的局部关系、初始朝向和尺度。拒绝无效位置或冲突来源时不交付部分结果。重放须恢复同一稳定身份、放置和固定版本，退役的运行期身份保持无效。

#### Scenario: Edit two instances from the same model independently
- **WHEN** 同一模型发布后被实例化两次，其中一个实例的节点变换、灯值或材质覆盖被编辑
- **THEN** 两实例继续共享不可变网格和材质，另一实例的创作数据及源记录保持原值

#### Scenario: Keep an active instance when its asset is refreshed
- **WHEN** AssetManager 为同一路径及所选 scene 发布新版本，或一次新实例化因节点无法转换为支持的 local TRS 而失败
- **THEN** 已有实例仍解析其原来的有效版本，失败的创建不留下部分实例、实体或来源引用

#### Scenario: Place a multi-root source in a single transaction

- **WHEN** 以同一份包含多个根、嵌套、负缩放和重复网格的模型在原点与非零位置各建一次，撤销并重做第二次
- **THEN** 各次返回对应的独立根，所有源节点相对关系相同。一次撤销完整移除第二棵树，重做恢复相同位置和源关联，第一棵树不变

#### Scenario: Reject a position or source that cannot be committed

- **WHEN** 请求含非有限平移，或同一场景已固定同一模型路径和源 scene 的另一源指纹
- **THEN** 整笔拒绝并指出原因，不新增实体、来源引用或有效版本，也不隐式换绑原组

### Requirement: Apply hierarchy mutations as domain transactions

Scene SHALL 通过类型化事务创建、删除、重设父级和编辑实体，验证真实目标、父链接、无环和组件引用后再提交。重设父级 SHALL 明确指定保持 local TRS 或保持 world pose。保持 world pose SHALL 基于截至事务的当前层级，只有新父可逆且求得的 local 可表示为有限 TRS 时才提交。删除子树 SHALL 退役其所有运行期身份。删除包含模型实例根的子树时，事务 SHALL 一并移除该实例由 SourceRef 关联且已移出子树的实体及其后代。

对含相机、方向灯或聚光灯的受影响子树，保持 world pose SHALL 同时保持几何世界变换及这些组件的刚体朝向。若两者无法由同一个合法 local TRS 表达，SHALL 拒绝事务并保留原层级和版本。

#### Scenario: Reject a cycle or unrepresentable reparent
- **WHEN** 请求挂到自身或后代，或者请求保持 world pose 但新父不可逆或所需的 local 含 shear
- **THEN** Scene 返回可判断的失败，既有父子链接、local 值、版本和撤销游标保持有效

#### Scenario: Reparent with an explicit transform policy
- **WHEN** 同一实体先按保持 local 挂到另一父级，再按保持 world pose 挂到允许的父级或根
- **THEN** 首次保留 local 并据新父计算 world，后一次保留原 world 并保存相应的新 local

#### Scenario: Delete an instance with a reparented source node
- **WHEN** 实例的源节点已挂到实例外的父级，随后删除实例根
- **THEN** 实例根、其剩余源实体及其被删除后代同时退出，其他实体不会留下指向已删除根或节点的引用

#### Scenario: Preserve a camera direction on a keep-world reparent
- **WHEN** 含相机或定向光源的子树从带镜像缩放的父级请求保持 world pose 地重挂
- **THEN** 如果局部 TRS 能同时保持子树的世界变换和刚体朝向则整体提交，否则拒绝且保留此前的视线、灯方向、层级和版本

### Requirement: Propagate transforms and bounds from dirty roots

Scene SHALL 按右手坐标和列向量合同组合 `worldFromLocal = worldFromParent * T * R * S`。local SHALL 接受表示范围内的非均匀、负和零缩放，拒绝非法数值、无效旋转和不可表示的 local 变换。Scene SHALL 由编辑或候选构建登记脏根，去掉被脏祖先覆盖的根，按父先子后更新受影响的 world 和有效网格 bounds。世界包围盒 SHALL 包含局部有界几何经完整 world 变换的范围。无局部有效 bounds 的几何 SHALL 报告无相应 bounds。

相机和灯的世界位置 SHALL 取同一世界变换下的实体原点。相机及方向灯、聚光灯的世界朝向 SHALL 从父先子的旋转组合取得，以单位方向表达局部 `-Z`，保留相机局部 `+Y` 的上方向。缩放 SHALL 通过完整父子变换影响原点，灯的 range 和锥角保持标准米制距离及角度。派生位置、朝向和几何 bounds SHALL 随同一事务一致发布。

#### Scenario: Transform bounds under nested signed scale
- **WHEN** 父级变换同时影响带旋转、非均匀及负缩放的子节点，父与子均已登记为脏
- **THEN** Scene 按完整父子组合更新实际子树一次，世界 AABB 覆盖已知局部盒的全部变换角点，反射语义保留给下游

#### Scenario: Advance a clean scene without walking its entities
- **WHEN** Scene 已处理本轮变换且下一轮没有脏根
- **THEN** 增量更新从空队列或版本检查返回，世界结果和变换更新版本原样保持

#### Scenario: Derive a rigid camera pose under a scaled parent
- **WHEN** 具有非均匀、有符号或零轴缩放的父级移动或旋转带相机和聚光灯的子节点
- **THEN** 世界原点按完整层级求值，视线与发射方向仍由单位旋转确定，灯的范围和锥角保留原值

### Requirement: Own sparse material and texture overrides per instance

Scene SHALL 按实体与锁定模型版本内的源 Primitive 槽保存已修改的材质字段和纹理槽字段。有效值 SHALL 用固定模型的源材质与该实例覆盖解析，删除覆盖时恢复源值或对应的标准缺省。纹理覆盖 SHALL 可选择资源、用途对应的采样解释、sampler、现有 UV 集和 UV 变换，解析后仍保留原始网格的 UV 能力。参数域、源槽、纹理用途、必要资产与有效 UV SHALL 在应用前验证。

#### Scenario: Override a field and a texture interpretation without copying the model
- **WHEN** 一个 Primitive 把核心材质因子和一处纹理路径、sampler 或 UV 变换设为实例值，再移除覆盖
- **THEN** 期间只有目标实例的有效描述采用覆盖，移除后相应字段回到固定模型的源语义，源材质、图像及另一实例保持原样

#### Scenario: Reject a texture override incompatible with the target
- **WHEN** 命令定位到不存在的 Primitive，或覆盖使用其未提供的 UV 集或错误的纹理用途
- **THEN** 事务返回定位错误，目标已生效的材质值、纹理引用及版本保持有效

### Requirement: Advance distinct revisions on accepted state changes

Scene SHALL 分别记录持久化实体及环境配置的 `DocumentRevision`、影响像素的非相机静态状态 `RenderContentRevision`，以及影响相机输入的 `CameraRevision`。View SHALL 独立管理其相机请求版本及可持久化配置的 revision。成功应用、撤销、重做 SHALL 按实际变更通过同一归属入口推进对应 revision，无效请求与同值编辑保持 revision。

相机投影或其世界刚体位姿变化 SHALL 推进 Scene 的相机版本，View 导航位姿及相机选择变化 SHALL 推进该 View 的相机请求版本。场景内容版本 SHALL 反映同一事务涉及的渲染对象或灯的变化，包括改变相机实体自身的可渲染组件、灯的有效位置或方向、以及其渲染子树的世界状态。有效环境源、朝向、强度、用途改变或移除 SHALL 推进 Scene 的文档和渲染内容 revision，相机相关状态保持原值。

#### Scenario: Separate naming, camera and render content changes
- **WHEN** 依次重命名实体、调整纯相机实体或主 View 导航位姿，再移动同时带有网格或灯的相机实体或影响渲染子树的祖先
- **THEN** 重命名只改变 Scene 文档版本，纯相机变化推进相关相机和持久化版本，最后一项同时影响对应的相机和静态内容版本

#### Scenario: Invalidate only versions implicated by replay
- **WHEN** 用户撤销和重做已接受的静态参数编辑，其间又提交一次同值或失败的修改
- **THEN** 重放产生与普通领域编辑一致的对应 revision 变化，同值或失败修改保留已接受的状态和版本

#### Scenario: Track a changed direction despite singular geometry scale
- **WHEN** 一个相机实体兼具方向灯或聚光灯，层级的零缩放使组合几何矩阵保持原值，但实体旋转改变了实际视线和灯方向
- **THEN** Scene 仍发布新的世界朝向，并推进相机和静态内容版本；只有纯相机的同类变化时保留静态内容版本

#### Scenario: Track a persisted environment edit as static content
- **WHEN** 用户对活动 Scene 的环境作出有效修改，随后保存并重开
- **THEN** 修改推进所属 Scene 的文档与渲染内容版本，后续帧快照取得新请求；重开恢复所保存的源和字段，相机与主 View 持久化请求仍由各自 owner 处理

### Requirement: Apply and replay environment edits on the owning scene

Scene SHALL 拥有一项可缺省的环境请求。添加、替换、改字段和移除 SHALL 在活动 Scene 上原子应用。存在的请求 SHALL 固定有效 CPU 环境版本，持有单位环境至世界旋转、有限非负倍率及至少一个用途。有效修改 SHALL 留存足够重放的前值与末值及其源引用，Undo/Redo SHALL 在同一 Scene 且当前值满足事务前提时通过相同校验重放。拒绝和同值输入 SHALL 保留当前请求及关联 revision。

#### Scenario: Replay a source replacement without rebinding asset history
- **WHEN** Scene 完成固定环境 A 到固定环境 B 的替换，随后撤销和重做
- **THEN** 两次重放分别恢复已接受的 A 和 B 及该项事务的参数，原场景身份与实体保持有效，随请求取得的 CPU 版本仍可使用

#### Scenario: Refuse to replay an environment transaction into a different scene
- **WHEN** 一个来自退役文档的环境编辑或历史记录试图对活动 Scene 生效
- **THEN** 活动 Scene 拒绝该事务并保留已有环境和版本

### Requirement: Publish bounded render changes from committed scene state

Scene SHALL 随已接受事务发布对应于同一 Scene 身份和最终静态内容版本的变更。对象或灯的增删、源 Primitive 布局变化及活动实例有效模型代切换 SHALL 使渲染结构代失效。结构稳定时，变更 SHALL 标识有变化的对象、Primitive 源槽、有效材质覆盖或灯，包含从父级变换传播到实际渲染子记录的变化。环境变更 SHALL 提供新内容版本和对应的有效环境，保持无关对象、Primitive 和灯记录可复用。

连续事务 SHALL 按受影响的身份合并同一结构内的变更，待发布数据的规模 SHALL 受当前实体及源槽规模约束。撤销和重做 SHALL 走同一发布合同。失败、同值、纯名称和纯相机修改 SHALL 保留原待发布的静态变更及结构代。仅发布同路径新文件资产时，既有实例 SHALL 继续使用其已生效的固定资产代。

#### Scenario: Coalesce edits across input iterations without a frame slot

- **WHEN** 正常输入继续但帧槽暂不可用，同一父级、其下一个灯和一个 Primitive 覆盖被重复修改，期间还发生撤销重做、同值编辑和纯相机移动
- **THEN** 后续准备取得最终已接受状态所需的局部变更，覆盖实际受影响的渲染后代，每个受影响身份按用途合并，待发布规模与编辑次数无关

#### Scenario: Identify an actual change of the extraction layout

- **WHEN** 同路径的新模型先由资产服务发布，随后用户提交实例增删或活动实例采用新固定模型版本
- **THEN** 单独的资产发布保留现有实例和布局，已接受的结构变化提供新结构代，失效的旧索引不能用于解释新记录

### Requirement: Own a typed height fog medium on the scene

Scene SHALL 允许添加、修改或移除一项可缺省的世界高度雾介质。介质 SHALL 独立于 HDR 环境源、间接照明和天空用途。字段 SHALL 包含有限的有符号基准高度（m）、有限非负的基准消光系数（m⁻¹）、有限非负的高度衰减系数（m⁻¹）、有限严格正的最大雾程（m）和三通道的有限非负相对散射辐亮度。高度衰减的正值及最大雾程 SHALL 可表示为有限 FP32 正规数，散射通道值 SHALL 在 `[0, 65504]`。显式零消光和零高度衰减各按介质的消光与高度语义保存。

介质 SHALL 由现有 Scene 事务原子更新。有效变更及 Undo/Redo SHALL 同步推进该 Scene 的文档和静态渲染内容版本，供各 View 在下一次冻结工作读取该介质。相机、环境源及 View 独立档位按其各自 owner 管理。非法、同值或目标退役的命令 SHALL 沿既有编辑合同保持当前介质、版本及历史。

#### Scenario: Edit and replay a medium without an environment source

- **WHEN** 在没有 HDR 环境源的活动 Scene 添加带有效参数的雾介质，修改高度，再撤销与重做，并尝试提交非法距离
- **THEN** 各有效应用和重放恢复正确的介质与 Scene 版本，随后准备的 View 可读到相同的新静态内容。非法距离给出字段原因，介质、版本及历史保有上一有效值。

### Requirement: Adopt an explicitly confirmed model version as one scene transaction

同一活动文档中相同规范模型路径与已解析源 scene 的实例 SHALL 作为同组采用候选。仅有目录中的新记录 SHALL 保持所有实例原固定版本。普通导入请求若将为现有组混入不同源指纹，SHALL 拒绝并提供组级恢复原因。采用 SHALL 针对匹配的 Scene、当前组成员及基准版本，在已确认匹配候选及其 GPU 资格后于 CPU 帧边界整体提交。

兼容采用 SHALL 建立受影响的 SourceRef、节点、Primitive 及材质槽的一一关联，并以新固定模型验证所有保留的实例覆盖。来源关系以可验证的源身份或等价映射为依据。仅同名、同数量或同一旧索引的观察不足以授予换绑资格。成功 SHALL 保留实例与成员的稳定 ID、仍存活的 entity generation、作者编辑的层级、局部 TRS、组件及稀疏覆盖，重新求值依赖的源定位与派生范围，并发布本次涉及的文档、提取和内容版本。实际改变的静态内容按新的版本进入各 View。

候选或受影响组发生失配、取消、拒绝或映射冲突时，Scene SHALL 保留当前活动内容与编辑历史并给出对应原因。首次显式采用通过的前后两个固定版本 SHALL 可沿有界编辑历史重放，重放使用实际接受过的两端及同一场景事务校验。先前版本在冷驻留时沿正常帧准备，保存资格沿当前源校验。

对于源版本不同但关联可证的候选，Scene SHALL 允许用户整组采用仅 JSON 排版的更新、保持绑定的基色修改和保持绑定的顶点位置修改，包括随位置更新的合法范围。每一种都要验证所选层级、节点及组件、网格到 Primitive、材质与槽、属性和依赖的对应关系。关联证据不能由相同的可见效果或单独一份源摘要替代。未改描述而更新实际依赖的原有兼容路径继续有效。

验证 SHALL 覆盖同组每个根及其全部仍存活的来源成员，包括已移出原父链的成员。已删除的成员不因兼容采用重新出现。各实例继续分别保留合法的显式字段，未覆盖的字段取新源值。任一对应不明或保留的覆盖失效时，整组不得普通采用，不得自动丢弃、改投或部分提交。候选、计划、确认和历史双向重放须遵守同一关联与覆盖约束。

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

#### Scenario: Adopt three successive edits to the same simple GLB

- **WHEN** 一个简单 GLB 有两个同组实例，已编辑放置和局部变换，一处继承基色，另一处显式覆盖基色。依次只改 JSON 空白、只改同一材质的基色、只移动同一 Primitive 的顶点，每轮刷新、检查后明确采用
- **THEN** 三次均可普通采用，各产生一笔整组编辑。首轮换为实际新版且创作值与画面保持。第二轮继承值改变，显式覆盖保持。第三轮几何和相应范围更新。各次均保留原稳定 ID、存活句柄、变换和合法覆盖

#### Scenario: Stop a plausible but unproven association

- **WHEN** 对两个同名节点重排并改变来源关联，或交换同数量 Primitive 的材质引用，另使其中一个实例的纹理覆盖所需 UV 不再可用
- **THEN** 显示无法核对的来源或失效覆盖位置，所有实例保持原固定版本和编辑。即使另一实例可用也不部分提交。未另行确认重建前不产生编辑

#### Scenario: Undo an adoption after a newer refresh

- **WHEN** 整组采用后磁盘又改变，或浏览器另有更新的就绪记录，此时撤销并重做已接受的采用
- **THEN** 一次撤销恢复本次采用前的固定端点，一次重做恢复本次接受的端点。两端分别按原实例的关联、覆盖和创作值求值，不跟随目录最新记录。重放失败时历史游标和实际内容不变

### Requirement: Replace a conflicted model group through explicit reinstantiation

映射冲突可通过明确确认后重新实例化受影响组。系统 SHALL 先验证新固定源的完整替换、父引用与所需驻留资格，再提交替换。重新实例化 SHALL 在确认时说明会被替换的源实体、覆盖与受影响的层级范围，合法的根放置与无关实体保持有效。旧实体的运行期身份 SHALL 退役，新实体取得合法的新身份，关联选择和相机引用沿现有领域事务处理。失败或取消 SHALL 保留整个旧组。

准备重建与批准替换 SHALL 是两个独立动作。确认范围须覆盖按父子关系及实例来源一起退役的实体，包括重挂出去的源节点和随闭包移除的其他后代。须能分辨哪些根放置可保留、哪些成员与覆盖会丢失。计划的有效目标或影响范围改变后，旧确认失效。不能以不合法的父引用、失败的导入或未通过的准备结果提交重建。

一次成功的确认替换 SHALL 可在当前文档中作为一笔编辑撤销和重做。撤销恢复旧组的稳定 ID、创作关系、覆盖和本次事务影响的相机绑定，重做恢复已接受的新组。已退役的运行期句柄和依附其上的操作不得重新生效。

#### Scenario: Reinstantiate after a topology conflict
- **WHEN** 候选结构与活动同源组不兼容，用户检查受影响范围并确认替换
- **THEN** 合法的新组一次发布，旧选择和相机引用按既有规则失效或退回，另一次取消或新源无法准备时完整旧组仍有效

#### Scenario: Review and replay the full replacement scope

- **WHEN** 重建范围包含移出原层级的源节点、带覆盖的实体和活动相机。用户先准备再取消，随后重新准备并确认，依次撤销和重做
- **THEN** 准备及取消期间旧组、历史、选择及相机均保留。确认才替换已披露的范围，保留合法根放置和无关实体，旧选择失效，相机按规则回退。单次撤销和重做分别恢复两端及对应相机状态，旧句柄仍失效

#### Scenario: Decline an obsolete or invalid replacement

- **WHEN** 用户检查影响范围后又增加会随组退役的后代、修改覆盖，或一个需保留的根引用了将被退役且无有效替代的父级
- **THEN** 先前确认不能提交变化后的替换。前两种必须重新核对实际范围并明确确认，后一种须说明需要先处理的父级。拒绝不再改变场景或历史
