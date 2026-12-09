# Spec Delta

## MODIFIED Requirements

### Requirement: Select and edit entities in the active hierarchy

层级树 SHALL 展示活动 Scene 已提交的父子关系，并以独立于显示名称的身份区分每一行。选择一行 SHALL 解析为当前 Scene 的存活实体。Transform Inspector SHALL 读取和编辑选中实体的本地平移、旋转及有符号缩放。编辑 SHALL 通过 Scene 事务更新指定的本地字段，保留其它创作值，并按当前父变换传播世界数据。拒绝输入 SHALL 显示原因并保留最近接受的字段值。Inspector 的连续操作 SHALL 遵循视口字段编辑的单次手势、取消及撤销重做合同。

工作区 Delete SHALL 对当前有效选择提交 Scene 子树删除。成功后 SHALL 在同一编辑边界更新层级并退役无效的选择和相机引用。Undo 和 Redo SHALL 通过现有领域事务恢复与删除相应场景记录。恢复实体后的选择 SHALL 由一次新的有效选择意图建立。

#### Scenario: Inspect either of two equally named entities
- **WHEN** 两个实体显示名称相同，其中一个位于父实体下，用户通过层级树依次选择它们
- **THEN** 每次 Inspector 显示相应实体的本地字段，选择不推进文档或渲染内容版本

#### Scenario: Edit and replay a transform under a scaled parent
- **WHEN** 用户连续拖动带非均匀负缩放父级下的子实体局部轴，随后执行 Undo 和 Redo
- **THEN** 父实体和子实体其他本地字段保持原值，世界变换和可见几何随有效预览及每次重放改变，一次 Undo 恢复开始值，一次 Redo 恢复末值

#### Scenario: Delete the selection and retire references
- **WHEN** 用户通过删除动作移除当前选择的子树，其中包括主 View 使用的场景相机，随后撤销并重做
- **THEN** 删除时 Inspector 清空且 View 回退到自己的导航位姿；撤销恢复实体及相机引用并使用新的运行期实体身份，选择保持空；重做再次移除相应实体和引用

## ADDED Requirements

### Requirement: Apply a viewport pick only for the latest matching selection intent

会话 SHALL 为合格拾取和显式选择共用新旧顺序。后续合格视口点击、层级树选择和显式清空 SHALL 取代先前拾取，即使选择值相同。完成结果 SHALL 在本轮文档、输入与选择意图更新后验证，再经会话选择入口应用。选择 SHALL 保持为会话状态。

请求及其完成结果 SHALL 匹配原请求身份、活动 Scene 及渲染内容版本、View 身份与有效映射代、目标 extent、取景相机版本和当前有效图像。映射代覆盖影响命中的布局、窗口度量及取景配置。普通帧在这些依据相同且仍有合格图像时更替颜色产物或采样 jitter，SHALL 允许未完成的当前请求继续。冻结、换场景、隐藏或失效的取景依据 SHALL 退役相应请求。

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
