# Spec Delta

## MODIFIED Requirements

### Requirement: Resolve scene and asset references from the project root

场景文件 SHALL 受控于项目根的 `Assets/Scenes`。模型引用 SHALL 限于 `Assets/Models`，外置实例纹理 SHALL 限于 `Assets/Textures`。文件操作 SHALL 拒绝绝对路径、越出允许目录的相对路径及实际文件位置越界。资产引用 SHALL 从 Runtime 提供的项目资源根解析。Open SHALL 取得本次操作可验证的必要资产，对每个模型核对所选 scene、保存的源身份和源节点／Primitive 定位。Save 和 Save As SHALL 在写出前验证快照中固定模型及实际依赖仍对应当前源。源冲突 SHALL 指出资产，保留活动实例版本和已保存文件。

场景 v1 中同一规范模型路径及源 scene SHALL 对应一个可保存的源指纹。精确路径及所选源 scene 相同时，目录查找规则变化 SHALL 保持同一来源组。大小写拼写不同时，别名 SHALL 以实际目录规则为依据。Open SHALL 支持可验证地指向同一文件且源摘要有效的旧 v1 大小写别名。Save 与 Save As SHALL 以捕获的活动实例固定版本判断本次保存，浏览器的 CpuReady、GPU 候选或最近发布代不能替代该依据。遇到受支持的重导入冲突 SHALL 显示受影响来源并提供前往恢复操作的入口。用户已完成兼容换绑或显式重新实例化后，新的快照 SHALL 记录实际固定的新源版本、绑定及仍适用的覆盖。文件成功确认仍只适用于本次捕获的文档与主 View 版本。

#### Scenario: Resolve the same assets from another scene directory
- **WHEN** 场景文件在 `Assets/Scenes` 的子目录被打开或另存，进程工作目录不在项目根
- **THEN** 同一资源引用仍解析到项目根中的模型和纹理，通过绝对或越界路径提交的读写被拒绝

#### Scenario: Detect a model change even on a warm cache
- **WHEN** 活动文档及已有文件引用仍在内存中的模型版本，但磁盘只改动一个实际参与导入的外部 buffer 或图像
- **THEN** 打开报告保存的源版本与当前资产冲突，Save 或 Save As 拒绝写出该旧版本的引用，已固定的实例继续可读

#### Scenario: Open a matching document after the asset cache goes stale
- **WHEN** 已有文件引用磁盘上实际有效的模型版本，而缓存保留该路径和所选 scene 的旧代
- **THEN** Open 取得与磁盘及文件一致的模型候选，按已保存定位恢复，缓存中的旧版本无法决定打开结果

#### Scenario: Save and reopen only the adopted source
- **WHEN** 磁盘源已改变，候选已完成准备但尚未采用，用户先保存或另存，随后成功解决该组并再次保存、重开
- **THEN** 首次操作指出固定源冲突，保留文件和活动路径。后一次写入实际采用的同组新源身份，重开恢复合法的实体、层级和覆盖；场景文件及模型继续按原有路径与 v1 合同读取

#### Scenario: Open an existing document with a different spelling for the same Windows model file
- **WHEN** 旧 v1 文档使用同一个实际模型文件的大小写别名，并保存按当时路径计算的正确源摘要
- **THEN** Open 核对所选 scene、源摘要及当前文件的字节，恢复同一源组，随后保存采用文件的实际路径拼写及对应摘要

#### Scenario: Preserve distinct model sources in a case-sensitive directory
- **WHEN** 两个只在大小写上有差异的模型文件在大小写敏感目录内均可独立打开
- **THEN** 固定引用按各自文件和源 scene 核对，两个来源可以独立恢复并保存

#### Scenario: Keep a live model group through a case-only rename
- **WHEN** 模型固定在活动场景中，源文件或其目录仅改变大小写且旧路径仍指向同一文件，随后磁盘依赖变化并显式刷新
- **THEN** 完整目录仍定位该活动来源，普通实例化拒绝混入新指纹，一次组级采用可保存并重开所有原实例的新版本引用

#### Scenario: Keep an exact model path grouped when the directory case policy changes
- **WHEN** 目录的大小写敏感规则已变化，显式刷新时精确路径及所选源 scene 与活动记录相同，并取得新的固定源指纹
- **THEN** 普通实例化拒绝新旧指纹并存，一次确认换绑原组。目录中可独立打开的其他大小写拼写仍可分别登记、保存和重开

#### Scenario: Recover a current alias after disabling case sensitivity and renaming a live source
- **WHEN** 活动模型所在目录从大小写敏感切换为不敏感，文件仅改名且旧拼写仍可打开同一文件，随后显式刷新实际变更的依赖
- **THEN** 由当前可验证的路径证据定位原登记及活动来源组，普通实例化拒绝混入新指纹，一次确认采用后按实际拼写保存并冷重开
