# Spec Delta

## ADDED Requirements

### Requirement: Accept the effective volume profile for the current draw and view

在正常单样本 Physical Lighting 中，只有通过可见性、配方和实例变换检查且进入本轮颜色计划的体积 Draw SHALL 产生体积专用资源需求。薄壁、无活动体积、隐藏及诊断 SHALL 依据各自实际作用准备。具有合法普通几何但有效世界变换含剪切或光程不可交付的个别实例 SHALL 报告具体体积限制，并在有薄壁能力时以薄壁提交；相同来源的其它可用实例继续交付体积。固定源支持只描述源配方。

每路正常接受 SHALL 记录实际体积或薄壁角色及其实体、Primitive、固定源、内容版本、实际 Shader 和提交身份。角色、绑定或图资源未准备完成时 SHALL 沿现有失败/等待合同保持匹配旧记录。影响体积的源、材质、槽或世界尺度变化 SHALL 在对应 View 成功接受时按既有静态历史兼容规则结算。

#### Scenario: Keep a sheared instance and a failed candidate distinct from active volume

- **WHEN** 主路和离屏 View 分别看到同源实例的正常体积与层级剪切退路，其中一路在合法的体积编辑后遇到候选未准入，再恢复正常提交
- **THEN** 合格实例使用体积，剪切实例的匹配票据报告薄壁及明确原因。只有实际体积消费者要求其深度/资源，未接受的一路保留各自旧记录，另一 View 继续按本次提交结算。当前配方身份在实际接受后更新
