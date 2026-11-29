# Spec Delta

## ADDED Requirements

### Requirement: Persist sparse iridescence instance overrides in scene v1

场景 v1 SHALL 按实例和源 Primitive 槽保存已覆写的 `iridescenceFactor`、`iridescenceIor`、`iridescenceThicknessMinimum`、`iridescenceThicknessMaximum` 及 `iridescence`、`iridescenceThickness` 纹理槽。两个厚度字段均按 nm 及原端点身份保存。显式零为覆盖，省略项继承，纹理槽分别保留项目图像引用、用途及稀疏采样设置。已有 v1 文档 SHALL 使用同一恢复入口。

打开候选 SHALL 在整体发布前按有效材质合同校验字段、值域、图像用途、目标有效 UV 和组合。验证失败 SHALL 给出字段或目标原因并保留活动文档、已确认路径及可用结果。

#### Scenario: Reopen a sparse reversed film configuration beside an existing v1 document

- **WHEN** 打开省略薄膜覆盖的现有 v1，并保存和重新打开使用显式零因子、反向端点以及不同纹理设置的 v1
- **THEN** 旧文档依源继承，新文档复原目标实例显式值及图像、采样和端点设置，两个槽各自保持原用途

#### Scenario: Refuse an invalid restored film override transactionally

- **WHEN** v1 候选含非法薄膜 IOR、与槽不符的图像用途，或恢复后会产生未支持的有效组合
- **THEN** 诊断定位到对应字段或目标，候选未发布，原活动文档、路径及先前可用结果继续有效
