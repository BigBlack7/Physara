# Spec Delta

## MODIFIED Requirements

### Requirement: Store one versioned scene document and stable references

编辑器 SHALL 使用 `Assets/Scenes` 下的 UTF-8 `*.scene.json` 文件，格式整数 `version` 为 1。v1 SHALL 保存稳定实体 ID、名称、可空父级、local TRS、本地可见性和已支持的网格、灯、相机组件。每个模型实例根 SHALL 保存模型路径、所选源 scene 和 `sourceVersion`。其源节点 SHALL 按当前实体记录保存 `instanceEntityId` 和源节点索引，覆盖 SHALL 按源 Primitive 槽保存已编辑的字段和纹理设置。二进制模型、共享材质正文及图像像素 SHALL 由资产提供。文档 SHALL 以记录的实体、层级和组件为准，恢复时保留用户的重设父级与删除结果。

同一 v1 文件 SHALL 往返保存已支持的实例材质覆盖和纹理槽、环境源和雾、主 View 的相机与持久化请求。各字段沿相应的 v1 缺省和取值合同。恢复 SHALL 区分省略而继承的字段与显式的零、false、等于继承值的覆盖及允许为无限的 `null`。覆盖槽 SHALL 保持其目标实例和 Primitive，独立恢复外置图像及用途，或在继承源图像时独立恢复所编辑的 sampler、UV 集与变换。

#### Scenario: Reopen a scene after editing an imported hierarchy
- **WHEN** 同一模型有两个独立实例，用户重设其中一支的父级、删除一个源节点、修改灯值和材质／纹理覆盖后保存并重开
- **THEN** 稳定 ID、实例源定位、编辑的层级、被删节点的缺席、灯值和实例有效覆盖一致，固定模型记录继续提供网格及图像正文

#### Scenario: Start a new untitled scene
- **WHEN** 用户新建空文档，随后对该文档完成首次保存
- **THEN** 新建只产生无路径的空 Scene 和默认主 View 请求，所选文件在首次保存成功后才成为该文档的当前路径

#### Scenario: Round-trip all supported scene and instance fields together
- **WHEN** 一个合法 v1 场景的实例合计使用已支持的核心与扩展材质字段和各纹理槽，并包含可见性和投影差异、灯、环境源和雾。用户通过 Save As 保存并重开
- **THEN** 重开恢复实体局部值与引用、每个目标的稀疏意图及由固定源求得的有效覆盖，其中外置和继承两种图像选择、显式零或 false、有限值／无限值与缺省均可区分。环境和雾随同一场景恢复，各资产源文件保持原样

#### Scenario: Reopen and continue editing a complete main View request
- **WHEN** 文档保存一个可解析的实体相机、独立导航位姿和完整非默认主 View 请求，其中部分设置尚待接受或处于旁路。用户重开后切回导航、编辑一个场景和一个主 View 字段，再次保存重开
- **THEN** 首次恢复实体相机、导航位姿和各已支持请求，实际生效值从当前文档后续匹配的正常输出取得。再次重开使用恢复的导航位姿并保留第二次编辑及其余已保存请求

### Requirement: Resolve scene and asset references from the project root

场景文件 SHALL 受控于项目根的 `Assets/Scenes`。模型引用 SHALL 限于 `Assets/Models`，外置实例纹理 SHALL 限于 `Assets/Textures`，环境图像 SHALL 限于 `Assets/Environments`。文件操作 SHALL 拒绝绝对路径、越出允许目录的相对路径及实际文件位置越界。资产引用 SHALL 从 Runtime 提供的项目资源根解析。Open SHALL 取得本次操作可验证的必要资产，对每个模型核对所选 scene、保存的源身份和源节点／Primitive 定位。Save 和 Save As SHALL 在写出前验证快照中固定模型及实际依赖仍对应当前源。源冲突 SHALL 指出资产，保留活动实例版本和已保存文件。

Save 和 Save As SHALL 在替换目标文件前确认快照直接引用的外置实例纹理及环境路径仍能在相应目录定位普通文件。缺失、不可定位或实际位置越界 SHALL 定位对应资产并拒绝保存，已有文件、当前路径、保存版本及固定的活动内容 SHALL 保持有效。外置实例纹理和环境只保存项目相对路径及创作值，Open SHALL 解析该路径届时可验证的 CPU 内容。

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

#### Scenario: Keep the saved file when an externally referenced image disappears
- **WHEN** 活动文档仍固定一个外置覆盖图或环境的已解码内容，但其路径已缺失或物理位置越界。用户执行 Save 或 Save As，修复路径后再保存重开
- **THEN** 首次保存显示不可用来源，原目标文件、当前路径和保存基线保持原状，活动固定内容仍可用。修复后保存及重开恢复指向允许目录的项目相对引用和相应创作值

### Requirement: Serialize document operations and publish a complete open

EditorSession SHALL 同时只接受一个新建、打开、保存、另存或关闭场景操作。替换有未保存修改的活动文档前 SHALL 按当前文档状态处理保存、显式放弃或取消。打开从接受时起 SHALL 冻结 Scene、主 View 可持久化请求及相应历史重放，提供进度和取消，继续处理 UI 和非文档动作。只有完整候选通过校验且操作仍匹配活动会话时，主线程 SHALL 在 CPU 帧边界一起替换 Scene 和主 View 请求、更新路径及文档身份并退役旧文档选择和历史。失败或取消 SHALL 恢复编辑，保留原 Scene、路径、主 View 请求和原文档的编辑状态。

#### Scenario: Keep the editor responsive while a document is opening
- **WHEN** 已处理未保存状态的 Open 在等待读取或资产就绪，同期收到文档编辑、第二个文件操作和非文档 UI 动作
- **THEN** 编辑与第二个文件操作被门控，UI 及取消仍可用，只有匹配的完整结果能在边界一起更新 Scene、View 与路径

#### Scenario: Cancel and discard a late open result
- **WHEN** Open 在资产准备或候选校验时被取消，之后后台结果或共享资产完成仍到达
- **THEN** 原活动状态继续可编辑，旧操作无法发布 Scene 或 View，独立资产消费者的已准入请求按原合同继续

#### Scenario: Resolve unsaved changes before opening
- **WHEN** 活动文档有尚未保存的修改，调用者请求 New 或 Open 然后取消替换或明确放弃这些修改
- **THEN** 取消时继续使用当前文档，明确放弃只授权尝试替换，完整候选失败时原文档及其未保存修改仍可编辑

### Requirement: Operate scene documents from the product workspace

正式工作区 SHALL 提供 New、Open、Save、Save As 和 Close Scene。当活动文档尚无路径时，Save SHALL 要求输入 Save As 目标。已有路径时，Save SHALL 使用已确认的当前路径。Open 和 Save As SHALL 接收 UTF-8 项目相对的 `Assets/Scenes/*.scene.json` 路径，使用现有文档边界校验。工作区 SHALL 显示当前路径或未命名状态、未保存状态、实际文件操作进度、可用的取消动作和拒绝原因。保存中 SHALL 继续允许场景及主 View 编辑，打开期间 SHALL 遵循文档冻结及候选发布合同。

New、Open 或 Close Scene 替换有未保存修改的文档时，工作区 SHALL 提供保存后继续、明确放弃或取消。保存后继续 SHALL 只在匹配的保存成功且该快照仍是活动文档的当前持久化版本时提交原替换请求。失败、取消、文档身份失配或保存期间有更新时 SHALL 保留当前文档，提示用户再次处理。放弃 SHALL 仅授权尝试替换已确认身份及版本的文档。首次保存或另存的路径 SHALL 在实际成功后显示为活跃路径。

Close Scene 成功时 SHALL 在编辑边界交付新身份的空、无路径、无未保存修改的文档及缺省主 View 文档请求。旧文档的选择、历史、文件诊断和未完成文档编辑 SHALL 从活动文档状态退役，工作区布局继续可用。只有单独接受的保存阶段可写场景文件。关闭场景后同一工作区 SHALL 仍可新建、打开和继续编辑。

#### Scenario: Save and reopen from the product workspace
- **WHEN** 用户从工作区给未命名文档首次保存，修改后使用 Save，再通过 New 和 Open 打开它
- **THEN** 文件保存与实际路径由完成结果确认，重开还原稳定实体、层级、本地 TRS、主 View 导航位姿、当前可选相机实体和请求渲染比例，选中状态和旧文档历史已退役

#### Scenario: Keep edits made during a save before replacing a scene
- **WHEN** 用户从未保存提示选择保存后继续，在这次保存处理期间又提交一项场景或主 View 修改
- **THEN** 成功结果只确认所捕获的版本与对应保存路径，文档仍为未保存且原替换操作不继续，可对新版本再次执行替换操作

#### Scenario: Preserve the active document when a UI file action fails or is cancelled
- **WHEN** 用户取消未保存提示，或在放弃当前修改后尝试打开一个无法通过校验的文档
- **THEN** 取消不发起替换，打开失败显示原因并恢复编辑，已有 Scene、当前路径、保存基线和主 View 请求仍有效

#### Scenario: Close a document and reopen it in the same workspace
- **WHEN** 用户从工作区关闭一个已保存的文档，再打开它。另一次关闭先在提示中显式放弃当前未保存修改
- **THEN** 每次成功关闭交付空的未命名文档、缺省主 View 文档请求和空选择与历史，原布局及磁盘已保存文件有效。重开恢复保存的数据并可继续编辑

#### Scenario: Save before closing a modified document
- **WHEN** 用户对未命名文档选择 Close Scene 并 Save and Continue，首个 Save As 被拒绝或取消，随后选择可用目标并成功保存同一个未再编辑的版本
- **THEN** 首次操作保留当前脏文档与路径，匹配的第二次保存成功后才发布空场景。再次 Open 成功的目标可恢复本次捕获的修改
