# Spec Delta

## ADDED Requirements

### Requirement: Author volume and inspect the matching effective profile

物理 Inspector SHALL 在兼容静态实例上提供 mesh 空间厚度、线性 RGB 衰减色、世界衰减距离（米）及线性 G 厚度槽的稀疏编辑。距离 SHALL 支持继承、有限值和显式无限。厚度与 optical transmission、base alpha、alphaMode 和 cutoff SHALL 各按独立字段表达。撤销重做、恢复继承、取消及非法配方拒绝沿现有编辑事务，仅合法更改推进相关实例。

Inspector SHALL 分别显示源支持或省略原因、当前有效值及选中目标在本 View 的实际角色。正常提交的体积角色 SHALL 匹配实体、Primitive、固定源、Scene 内容、Shader 代、工作色和票据。受限时 SHALL 区分剪切后的薄壁回退、无活动体积、待准备、诊断和旧接受状态。支持范围说明 SHALL 表明世界光程及屏幕退路为静态闭合介质近似。

#### Scenario: Edit and restore volume without changing the shared source

- **WHEN** 通过 Inspector 为两个同源静态实例中的一个编辑厚度、颜色、有限/无限距离和厚度槽，恢复继承并撤销重做，另尝试非法距离或不兼容的材质组合
- **THEN** 合法编辑与接受记录对应选中实例，继承恢复固定源，覆盖和另一个实例各沿自己的配方。非法命令保留前一可用状态。面板按目标回执显示体积、薄壁或具体受限原因

#### Scenario: Confirm a complete numeric draft before creating a volume edit

- **WHEN** 继承无限距离的实例在距离输入框确认单独的负号或零，随后确认合法的 1 m 并撤销，厚度与线性颜色分别确认一次不完整草稿
- **THEN** 每次非法确认提交诊断并保留稀疏值与编辑历史。合法距离经同一事务固定到实例，撤销恢复继承无限

#### Scenario: Check attenuation color bounds before narrowing

- **WHEN** 继承红色分量 0.5 的实例依次确认略大于合法上界且会舍入成 float 1 的草稿，以及合法值 1
- **THEN** 第一次保留实例覆盖和编辑历史并报告输入范围诊断。第二次提交红色分量 1，沿同一事务撤销后恢复继承颜色
