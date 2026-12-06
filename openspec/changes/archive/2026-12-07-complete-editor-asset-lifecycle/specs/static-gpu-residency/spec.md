# Spec Delta

## ADDED Requirements

### Requirement: Prepare a model candidate before adopting its fixed version

GPU 准备 SHALL 在现有预算内为匹配的模型换绑或重新实例化候选准备所需的新版几何范围、有效材质和实际纹理子资源，并同时保有仍由正常 Scene 使用的旧代。候选包 SHALL 关联所需资源、精确写入和相应的后继消费用途。只有所需存储本来有效，或所有相应生产者实际执行并由完整有效的图提交接受，才能发布匹配候选的可用资格。候选确认 SHALL 持有其必需存储直至采用、取消或失效。正式 Draw 和 View 历史仍由各自正常帧交付。

候选预算耗尽 SHALL 给出暂时等待或硬限制的可区分原因。裁剪、未执行、失败、只接受前缀或失效的上传 SHALL 不能确认候选。已发工作 SHALL 保有其精确使用，后续在最后一个访问完成后按正常范围退休。实际的活动组或候选退出 SHALL 推动不再拥有的目录项回收，规则 SHALL 与是否产生可绘对象无关。正常帧维持非阻塞。

#### Scenario: Adopt only the completely accepted new storage
- **WHEN** 旧版本仍有在途绘制，新代的顶点、索引、材质和纹理准备先经历部分生产或未被正常接受，随后获得所有必需生产者的有效接受
- **THEN** 首次尝试不足以确认候选，旧版仍为活动绘制来源。匹配的新代完整接受后可供后继图读取。旧提交保持自己的版本，旧范围只在实际访问结束后可复用

#### Scenario: Reuse accepted opaque caster storage after adoption
- **WHEN** 使用真实基色纹理的 OPAQUE 阴影投射体准备新版，阴影专用顶点和索引的生产者首次被裁剪，随后与覆盖材质获得完整接受
- **THEN** 裁剪后旧组保持活动，候选等待所需存储；采用后首个正常阴影图复用该候选已定义的顶点和索引范围及覆盖材质

#### Scenario: Withdraw a candidate without relying on visible draws
- **WHEN** 候选或最后一个旧依赖退出，随后抽取的合法 Scene 没有该代的可绘几何，部分旧使用仍在途
- **THEN** 失效目录项退出新的绘制和复用资格，旧引用随真实完成退休，空或无可绘记录的有效结果可以推动回收

#### Scenario: Retire the delivered candidate when its replacement is canceled immediately
- **WHEN** Renderer 已持有候选，CPU 在一轮内因组成员变化重新规划并取消新计划
- **THEN** Runtime 交付上一个实际候选的退出通知，Renderer 撤销该代目录的命中资格，旧帧释放后归还范围
