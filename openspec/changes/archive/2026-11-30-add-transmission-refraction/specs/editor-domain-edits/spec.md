# Spec Delta

## ADDED Requirements

### Requirement: Author and inspect thin transmission independently of alpha coverage

物理 Inspector SHALL 在兼容静态实例上提供 transmission 因子和线性纹理槽的稀疏编辑及继承恢复。编辑 SHALL 与基色 alpha、alphaMode、cutoff 及现有 IOR/specular 分字段表达。字段、纹理、覆盖或其它材质层的编辑使活动组合超出交付范围时 SHALL 沿已有事务报告对应原因，保有上一个有效实例状态。显式零、取消、撤销、重做及来源继承沿现有编辑合同。

Inspector SHALL 按当前选择目标区分固定源支持/省略、有效实例值和这路 View 的当前准备状态。实际提交的 Refractive 角色 SHALL 对应选中实体、Primitive、固定源、当轮正常工作色、实际 Shader 代和接受票据。较早输出和诊断各标其实际身份。面板 SHALL 显示该薄壁 profile 的屏幕背景、环境退路和有限多层能力。

#### Scenario: Edit coverage and transmission with different effects

- **WHEN** 两个实例共用固定材质，选中其中一个为透射设置显式零、合法纹理、恢复继承并撤销重做，另对活动透射尝试不兼容的 BLEND/层编辑
- **THEN** 只有所选实例的合法覆盖值生效，透明覆盖仍沿该实例独立的 alpha 设定。非法组合明确失败，重新选择目标仍读到各自的固定源及有效值

#### Scenario: Show the role of the matching accepted view and target

- **WHEN** 带透射的当前目标曾有正常 Refractive 颜色，之后发生待准备、失败、有效诊断或切换选择，最终本 View 接受新的正常计划
- **THEN** 面板能追溯旧与新正常票据及当前原因，显示的已交付角色来自匹配目标在对应正常工作颜色的实际 Shader。无活动透射或当前有效模式超出范围时按实际情况报告
