# Spec Delta

## MODIFIED Requirements

### Requirement: Publish complete model records with dependency identity

模型 SHALL 沿通用 CPU 资产发布合同异步加载，和图片共用作业准入，并在 owner 边界交付完整不可变记录。记录 SHALL 包含所选源 scene、可用的标准数据与引用、支持报告和由实际参与导入的文件字节确定的稳定 `sourceVersion`。相同主文件字节、所选源 scene 及实际依赖输入 SHALL 保持源版本。显式刷新后仅变更参与导入的外部 buffer 或图像也 SHALL 改变源版本并发布新内容代。取消、失败、源失效或过期资料 SHALL 保留最后有效版本，结果只表达 CPU 就绪。

对固定版本的源核对 SHALL 使用实际参与导入的主文件与外部依赖读证据，支持区分完全匹配、内容改变和无法读取。在文档边界对固定版本的核对 SHALL 保持该版本及其已发布资产状态有效，采用新候选须经独立的 Asset 发布和 Scene 采用合同。核对 SHALL 保持已有 `sourceVersion` 字节身份的解释。

模型记录 SHALL 使消费者能在同一项目来源及已解析的源 scene 内，分别核对真实输入、所选层级和资源关联、材质及几何变化。依据须来自交付该版本的同批受控输入，已有固定版本在源被覆盖后仍能参加比较。识别纯排版变化须能确认两端只差 JSON 字符串外的排版空白及必要的容器长度和填充，其他载荷与实际依赖一致。字符串内空格、不同的二进制内容或外部依赖变化不得据此被忽略。

刷新比较 SHALL 保留可区分的源节点与父子次序、组件、网格、Primitive 与材质引用、属性和纹理槽到实际依赖的关联。变更数值与改换关联须可区分。无法证明的部分须明确为未确认，不得用缺省值、紧凑表位置、显示名称或相同的最终像素补足。比较不改变导入支持范围、原有限额和源 scene 选择资格。

#### Scenario: Commit a validated model through the shared CPU asset service
- **WHEN** 图片和模型使用同一作业额度，模型已在 worker 完成但 owner 尚未处理结果
- **THEN** 模型仍为 `Loading`；在通用发布检查后，才交付完整的 CPU 数据、身份和 sourceVersion

#### Scenario: Change only a resolved model dependency
- **WHEN** 同一 source 和 scene 先以完全相同输入显式刷新，随后只更改参与导入的外部 bin 或图像字节并再次刷新
- **THEN** 第一次保留内容版本，第二次产生新的源版本和完整记录，已固定的旧版本仍可读取

#### Scenario: Leave current content intact after a failed or stale replacement
- **WHEN** 一次替换失败、被取消或在更新的请求之后才交回
- **THEN** 无效结果不发布，诊断和最后有效模型按当前请求状态保留，释放未采纳数据

#### Scenario: Verify a pinned source against its actual dependency bytes
- **WHEN** 场景文档操作核对已固定且仍可读取的模型，期间依次观察相同输入和只改变一个参与导入的外部依赖
- **THEN** 前者报告匹配，后者报告依赖冲突，原模型数据、`sourceVersion` 和 AssetManager 的已发布内容仍可由已有读者取得

#### Scenario: Distinguish a layout edit from a payload change

- **WHEN** 先原样刷新 GLB，再仅增加 JSON 标记之间的空白并合法调整容器长度。随后保持 JSON 不变，修改嵌入的顶点位置。另用 glTF 保持主文件不变而改变实际依赖的图像
- **THEN** 原样刷新保持源版本。后三种输入均有各自的真实源版本，只有空白一例可判为纯排版。其余两例分别能指出几何载荷和图像依赖的改变

#### Scenario: Preserve binding evidence while values change

- **WHEN** 同一所选场景的材质只改基色因子，或只移动位置数据并更新对应范围。另将节点名称中的空格改掉、交换两个节点引用或替换同数量的材质槽关联
- **THEN** 前两例可核对原关联及发生变化的值。后三例均不被报告为单纯排版，关联变更不能凭名称、条目数或旧编号报告相同

#### Scenario: Respect the original scene choice on refresh

- **WHEN** 主文件改变后尝试沿用旧列表选定的编号，或默认项改指另一源 scene
- **THEN** 旧选择不能为新内容授权换绑。原活动组继续有效，重新核对并选择来源后才可对相应组评估新版
