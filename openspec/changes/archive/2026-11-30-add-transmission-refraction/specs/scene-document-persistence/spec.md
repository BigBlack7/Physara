# Spec Delta

## ADDED Requirements

### Requirement: Persist sparse thin transmission overrides in scene v1

Scene v1 SHALL 在目标实例的材质覆盖中保存有限 `transmissionFactor` 的显式值，并通过既有纹理覆盖保存 `transmissionTexture` 的引用、槽设置和有效采样身份。缺省字段分别继承相应源值，显式零可覆盖正源因子。恢复 SHALL 以最终配方验证因子、实际 Primitive 的纹理与 UV、覆盖和共用层兼容性，沿现有事务交付。文档保存的是稀疏请求，源文件和已接受 View 结果各沿其自身所有权。

#### Scenario: Reopen old and sparse extended documents

- **WHEN** 同一保存入口处理缺少透射字段的旧 v1 文档以及含显式零、非零覆盖和独立纹理槽的 v1 文档，随后经正常打开及显示计划恢复
- **THEN** 旧文档沿源默认值，扩展文档逐字段恢复其目标实例、采样和覆盖。显式零与缺省继承可区分，原固定源继续可读

#### Scenario: Reject an invalid restored transmission recipe

- **WHEN** v1 请求恢复非法透射因子或一个会把活动透射放入不兼容模式的实例配方
- **THEN** 恢复定位到对应实例及字段或组合，已打开场景与该 View 的接受记录按现有事务语义保留
