# Spec Delta

## ADDED Requirements

### Requirement: Inspect source scenes before importing a selected model

针对明确指定的项目 glTF 或 GLB，系统 SHALL 能在正式实例化前按源顺序提供 scene 编号、可得名称和默认项信息。无名、重名或显示受限时编号仍须可区分。查询 SHALL 遵守模型读取、解析、容量及取消边界，不要求先成功导入任一 scene，不解码各场景的几何和图像，不发布可实例化版本。无 scene、非法声明、读取失败或超限须有可操作的原因。

按列表作出的选择 SHALL 只解释为同一来源和对应主文件内容的编号。正式导入仍须核对所选场景、依赖和实际版本，沿用显式优先、合法默认、未指定默认时唯一项的解析顺序。不能用旧名称、列表位置或缓存的另一版本猜配。单独的列表不证明可导入性，不改变已发布内容、实例、加载登记或已有源指纹的含义。

#### Scenario: Inspect names even when a default import cannot succeed

- **WHEN** 分别查看无默认的多 scene glTF 和有默认的 GLB，含同名、无名及仅在未选 scene 使用的蒙皮，明确选择合法静态项
- **THEN** 可按编号识别和选择静态项，不依次导入其余场景。实际加载只按原静态导入规则决定成败，选择蒙皮项仍报告拒因

#### Scenario: Retire a stale list without silently changing models

- **WHEN** 查看列表后主文件场景重排且刷新，或列表仍在准备时取消、改选来源、切到有同名文件的项目，旧结果稍后返回
- **THEN** 旧结果不能替换当前列表或授权对另一份内容实例化。已知失配要求重新核对，重新查询失败时仍能辨认原因且原固定模型保持有效
