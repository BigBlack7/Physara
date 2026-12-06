# Spec Delta

## ADDED Requirements

### Requirement: Hand off exact imported geometry ranges to later drawing

图 SHALL 能把导入的顶点页或索引页的指定版本与字节范围交给其 GPU 驻留 owner，表达对应后继顶点或索引使用。出口 SHALL 限于拥有相应用途的导入 Buffer 和已定义的精确范围，并遵循导入时声明的图尾状态。编译 SHALL 按该范围追踪并保活真正需要的写入，保持同页其他范围的独立性。

后继绘制 SHALL 以匹配的物理页、有效生产范围和完整接受事实形成新的图内导入。出口 SHALL 沿已导入资源所有权交接并只授权所声明的范围。角色不符、未定义区间及版本被覆盖的交接 SHALL 返回对应原因。准备、编译或仅录制完成不足以提供后继可读内容。

#### Scenario: Carry one prepared geometry range across two graphs
- **WHEN** 同一导入几何页写入两个独立区域，图尾只为后继绘制交付其中一个区域
- **THEN** 编译保活匹配写入并裁掉无消费者的写入。完整接受后下一图以实际对应角色读取已交付区域，跨未定义间隙或使用错误角色的交付明确拒绝
