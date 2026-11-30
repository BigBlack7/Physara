# Spec Delta

## ADDED Requirements

### Requirement: Accept refraction from a complete current view plan

正常单样本 Physical Lighting SHALL 由通过该 View 可见性筛选且实际进入颜色计划的 Refractive Draw 请求透明前背景、后段深度及配套的冻结资源。无合格存活 Draw 的普通计划 SHALL 沿已有显式消费者决定背景需求。隐藏、裁剪、表面专用及不适用的诊断模式按各自需求准备。所有交付依该图本次实际描述、资源预算和该 View 的相机、曝光、内容版本准入。

所需角色、资源、Graph 编译或录制未完成时 SHALL 沿原 View 拒绝或等待合同保留相应旧记录。匹配的正常提交才确认折射配方及实际工作色。受影响的静态变化 SHALL 沿现有历史兼容规则，以内容身份和真正接受的生产者结算。无时域消费者的当前配置 SHALL 使用现有接受元数据表达变化。

#### Scenario: Admit only the live current refraction consumers

- **WHEN** 两个 View 分别从有和没有合格透射 Draw 转入隐藏、恢复或待准入状态，其中一个切换内容、栅格或颜色模式
- **THEN** 只有有效且存活的 Refractive 计划产生对应背景和后段深度，均属于各自 View。当其中一路所需资源不能准入时，保留该路上一接受记录并报告原因，可交付的另一路仍正常确认，已发资源按原票据保护

#### Scenario: Update accepted content identity after a material edit

- **WHEN** 来源或实例的透射有效配方、纹理槽或覆盖变化产生新冻结内容，本轮先遇到候选未接受，随后同一 View 正常出图
- **THEN** 未接受尝试保持上轮生产者及内容身份，成功提交按其真实变化确认；纯曝光或连续相机变化继续按原有兼容合同处理。两路 View 各自结算，同轮无历史消费者的配置沿已有颜色接受记录追溯
