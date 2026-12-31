# Spec Delta

## MODIFIED Requirements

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
