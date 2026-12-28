# Spec Delta

## ADDED Requirements

### Requirement: Correlate per-light allocations and accepted shadow use

现有只读统计 SHALL 支持按需核对主 View 各灯的阴影准备及实际受光使用。准备记录 SHALL 能关联同轮场景内容、View、相机与有效画幅、预览、阴影请求和计划版本。对于可见灯，须能按带代的灯身份查到其完整子视图所需层数、各已分配级联或面的逻辑层及分配身份，或无分配原因。预算解释使用同轮有效边长、层和字节限制。有效区域数、含空位的逻辑跨度及其字节不可混用。

已接受普通受光的逐灯查询层 SHALL 来自该次实际使用的物理层及对应提交。无查询的匹配正常结果须与未确认区分。诊断分支、失败前缀、安全 UI、其它 View 及过期准备不得推进该记录。记录只提供有界事实，不持有所示图像资源，不触发额外阴影生产、同步等待或改变正常渲染。超出单次展示范围 SHALL 可继续查看，缺少匹配明细须标明，不得推测缺席。

#### Scenario: Distinguish logical holes from the sampled array

- **WHEN** 普通受光的主方向光、聚光和点光均获分配，移除中间灯组后保留其余逻辑地址，随后成功接受新颜色
- **THEN** 计划按包含空位的实际跨度核算，保留的点光仍有六个可辨逻辑面。受光查询层按本次紧排数组解释，空位不计作已采样层。相同地址重新分配时不会继承旧灯的回执

#### Scenario: Keep preparation and color receipts independent

- **WHEN** 已有一次正常受光，改变预算或相机后只有新准备、单灯诊断或安全 UI，另一路 View 接受颜色，最后主路成功接受无阴影查询的普通受光
- **THEN** 准备显示本轮输入与原因，旧受光记录仍带原票据。最后一次接受明确显示无查询。隐藏或重新展开明细不改变各次决定、图工作和票据来源

#### Scenario: Inspect a light outside the first visible rows

- **WHEN** 灯数超过一屏，用户滚到另一同名灯，旧明细迟到，随后该灯被删除且槽位复用
- **THEN** 每一行只读取对应身份的有界事实。未取得的结果与确实被裁剪或超预算可区分，旧行不能标为新灯的计划或实际消费
