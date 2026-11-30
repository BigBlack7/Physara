# Spec Delta

## ADDED Requirements

### Requirement: Persist sparse volume overrides in scene v1

Scene v1 SHALL 在所选实例的材质覆盖中保存 `thicknessFactor`、`attenuationColor` 和 `attenuationDistance`，厚度纹理沿 `volumeThickness` 槽保存纹理引用、用途及有效采样。缺席字段 SHALL 继承固定源及缺省值。显式零厚度 SHALL 覆盖正源厚度。有限衰减距离 SHALL 编码为严格正的 JSON 数字，显式无限 SHALL 编码为 `null`。`null` 仅在本距离字段表达无限，清除该距离字段恢复继承。

打开与保存 SHALL 沿现有版本和事务合同。恢复按最终透射/体积配方和实际槽校验，文档只保存编辑请求，世界尺度、Shader 及 View 回执由各自消费者当轮计算。

#### Scenario: Round trip inherited, finite and unlimited distances

- **WHEN** 固定源具有有限衰减距离，同源实例分别继承、设更大的有限距离和显式无限，另有零厚度及独立厚度槽的稀疏覆盖，使用同一保存和重新打开入口处理这些实例和旧 v1
- **THEN** 保存能区分缺省、数值与 null，恢复保持各实例的有效距离及槽、零厚度和旧 v1 的继承。源材质值不被覆盖文件改写

#### Scenario: Reject an invalid restored volume recipe

- **WHEN** v1 候选准备恢复显式零衰减距离或无法与有效材质和网格共同使用的体积纹理
- **THEN** 打开报告字段或 Primitive，候选不被发布，原打开场景、路径及已接受结果按原事务合同保留
