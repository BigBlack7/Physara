# scene-document-persistence Specification

## Purpose

规定静态场景和主 View 请求怎样由编辑器会话保存为单个可重开的项目文档，以及路径、版本、取消和失败时用户可以依赖的结果。已发布资产保持可由独立实例引用的只读输入。

## Requirements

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

### Requirement: Persist only the main View's supported requests

主 View SHALL 提供可持久化请求与对应 revision。v1 `mainView` SHALL 保存导航 `cameraPose`、可空 `cameraEntityId` 和 `requested.renderScale`。实体相机引用 SHALL 指向此文档中含相机组件的实体，为空时提供导航请求。持久化请求恢复后的有效输出 SHALL 继续遵循 View 的准备和发布合同。

v1 `mainView.requested.physicalCamera` SHALL 为可省略的物理请求对象。缺少对象时 SHALL 使用与新建主 View 相同的物理缺省值。对象存在时 SHALL 要求完整的有限数值字段 `fNumber`、`shutterSeconds`、`iso`、`exposureCompensationEv`、`sensorHeightMeters`、`navigationFocalLengthMeters` 和 `focusDistanceMeters`，且通过 View 的物理请求校验。保存 SHALL 写入已接受的完整请求。派生 FOV、EV100、预曝光和最后渲染值 SHALL 从其所属运行期状态获得。

v1 `mainView.requested.antiAliasing` SHALL 是可省略的字符串，支持 `none`、`fxaa` 和 `taa`，缺省为新建主 View 的 None。保存 SHALL 捕获有效请求的值，允许省略缺省的 `none`。显式未知值、`null` 或类型不符 SHALL 定位到该字段并拒绝整个 Open 候选。显示 profile、实际 AA 和渲染及输出像素布局 SHALL 从当前准备与成功接受的帧获得。

v1 `mainView.requested.opaquePath` SHALL 是可省略的字符串，支持 `forward`、`forward-plus` 和 `deferred`，缺省为新建主 View 的 Forward。保存 SHALL 捕获已接受的路径请求，允许省略缺省的 `forward`。显式未知值、`null` 或类型不符 SHALL 定位到该字段并拒绝整个 Open 候选。打开成功时 SHALL 随完整文档恢复请求，实际有效路径由随后匹配的正常受光输出确认。

v1 `mainView.requested.dispersionQuality` SHALL 是可省略的字符串，支持 `rgb` 和 `single-ior`，使用与新建 View 相同的 RGB 缺省值。保存 SHALL 捕获当前合法请求，允许省略缺省的 `rgb`。打开 SHALL 在同一文档事务中恢复请求，显式未知值、`null` 和错误类型 SHALL 定位到该字段并拒绝整个候选。有效质量、准备原因及接受票据由对应运行期输出确认。

额外 View、窗口设置、布局、选择、运行期 handle、编辑历史及有效渲染输出 SHALL 保持为各自运行期状态。待选计划、准备诊断、有效路径和历史资格 SHALL 由运行期帧准备与接受合同管理。

#### Scenario: Round-trip a requested value that is still pending
- **WHEN** 主 View 已接收不同于当前有效比率的请求，并选择场景中的相机实体后保存并重开
- **THEN** 主 View 恢复保存的请求比率、导航位姿和可解析的相机实体引用，实际有效值继续按对应输出的接受结果发布

#### Scenario: Reject an invalid main View camera reference
- **WHEN** 文件的 `cameraEntityId` 指向缺失实体或没有相机组件的实体
- **THEN** 候选整体失败，当前活动 Scene、主 View 请求和路径保持有效

#### Scenario: Open a v1 document that predates physical camera settings

- **WHEN** 现有 v1 文件缺少 `physicalCamera`，而 `mainView` 的其余字段合法
- **THEN** 场景和主 View 作为完整候选恢复，保留原相机选择、导航位姿和 render scale，并采用新建主 View 的物理缺省值

#### Scenario: Restore the exact physical camera request after saving

- **WHEN** 主 View 的合法非默认镜头和曝光请求已生效，其新渲染结果尚未确认，用户保存后重开
- **THEN** 文档恢复捕获时的七个请求值及其单位语义，由准备合同重新计算派生值，并由新的匹配场景结果确认渲染状态

#### Scenario: Reject an explicitly invalid physical camera object

- **WHEN** v1 文件的 `physicalCamera` 是 `null`、字段缺失、带未知字段或其物理数值无法接受
- **THEN** 打开失败并给出文件与相关字段原因，原活动 Scene、主 View 请求、路径及编辑状态保持有效

#### Scenario: Restore FXAA from a v1 request before a frame is accepted

- **WHEN** 用户先打开省略 `antiAliasing` 的合法 v1 文件，再选择 FXAA，在新场景帧仍待确认时保存并重开
- **THEN** 首次打开采用 None，重开恢复捕获的 FXAA 请求；实际 AA 由重开后第一次匹配的正常场景结果确认

#### Scenario: Reject an unsupported AA field without publishing the document

- **WHEN** 待打开文件将主 View 的 `antiAliasing` 指定为 `null` 或未支持的值
- **THEN** 文件和该字段的原因可见，原 Scene、主 View 请求、活动路径和已接受输出继续有效

#### Scenario: Restore an opaque path request independently of the accepted path

- **WHEN** 用户打开缺少 `opaquePath` 的 v1 文档，请求 Forward+ 后在有效路径仍为 Forward 时保存并重开
- **THEN** 初次打开的请求为 Forward，重开后恢复保存的 Forward+ 请求并在有效路径尚未确认时显示真实状态。首次有效受光结果使用重开后的当前输入确认

#### Scenario: Reject an invalid v1 opaque path without publishing the document

- **WHEN** v1 文件的 `opaquePath` 是 `null`、非字符串或超出支持值域
- **THEN** Open 诊断包含对应文件及 `mainView.requested.opaquePath`，原活动场景、文档路径、主 View 请求和接受记录依照失败恢复合同继续有效

#### Scenario: Restore a deferred request with FXAA before its first accepted frame

- **WHEN** 主 View 的 Deferred 与 FXAA 编辑已接受，Deferred 渲染仍在等待或被当前设备配置拒绝，用户保存并重开文档
- **THEN** v1 文档恢复 `deferred` 和 `fxaa` 请求，设备准备状态和有效路径由当前主 View 在新场景下的输入及正常回执确认。文件只保有请求值

#### Scenario: Restore requested dispersion quality before a frame is accepted

- **WHEN** 用户打开省略色散质量字段的旧 v1 文档，选择 Single IOR 后在新帧仍待确认时保存并重开，另有文件以未知质量值或 null 恢复 View
- **THEN** 首次打开恢复 RGB 缺省，重开恢复已捕获的 Single IOR 请求，匹配的正常帧随后确认有效质量。非法文件在该字段报告原因，活动 Scene、文档路径、View 请求和既有接受记录继续有效

#### Scenario: Restore the TAA request independently of its accepted history

- **WHEN** 主 View 在实际 TAA 尚未确认时保存合法的 TAA 请求，随后关闭并打开该 v1 文件
- **THEN** `mainView.requested.antiAliasing` 恢复为 `taa`，运行期有效值与历史从新场景的匹配正常结果取得，首个 TAA 提交重建当前色并建立自己的配对。

### Requirement: Validate the document format before restoration

打开 SHALL 在有界输入和结构预算内验证 JSON 及 v1 字段，定位错误到文件及相应字段、实体或资产。未知版本、未知字段或组件、重复对象键或实体 ID、非法数值、无效 TRS、循环及悬空引用 SHALL 被拒绝。数值 SHALL 在字段表示范围内且有限，透视相机的 `far` 可用 `null` 表示无限。其他 `null` SHALL 仅由各字段声明的可空类型解释，缺省只用于 v1 明确允许省略的字段。编辑器 SHALL 写出可由相同 v1 规则读取的记录。

#### Scenario: Reject malformed, ambiguous or unsupported fields
- **WHEN** 文档使用未支持版本、重复 ID、循环 parent、越界数值或当前 schema 未声明的组件或参数
- **THEN** 返回对应的格式或引用原因，文档不按缺省值或局部成功结果替换活动状态

#### Scenario: Distinguish optional values from null
- **WHEN** 合法透视参数保存无限远面，某材质字段省略以继承源值，另一份输入将该非可空材质字段显式设为 null
- **THEN** 前者重开仍为无限远和源值继承，后一份文档因材质字段无效被拒绝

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

### Requirement: Save an immutable revision with safe file replacement

保存 SHALL 在编辑边界捕获独立快照，包含文档身份、Scene 文档 revision、实体及资产引用和主 View 可持久化配置 revision。编码和写入使用该快照，期间 SHALL 允许后续编辑。写入 SHALL 使用受控目标目录中的独占临时文件，完成编码、写入和关闭后安全创建文件或替换获准的目标。编码、路径、写入、关闭或提交失败，以及提交前被接受的取消，SHALL 保留原目标文件。文件提交与取消 SHALL 有确定的胜负边界，已进入提交的操作 SHALL 报告实际结果。

首次保存与显式 Save As SHALL 默认只创建新文件。若实际目标已是普通文件，包括显式另存到当前路径，只有用户针对原项目、当前文档版本和完整目标独立确认覆盖后才允许替换。未经确认时，即使同名文件在检查之后、提交之前才出现，SHALL 保留该文件并报告冲突或失败。目录快照、历史确认和显示名称不得授予覆盖权。受理前目标、项目或文档版本改变须重新确认。许可只适用于本次捕获的快照，取消或失败后不能复用。已有路径的普通 Save 依已确认路径原位更新。

每次提交 SHALL 在原项目内按实际目标和来源重新核验。不能确认项目或目录边界、目标类型不合法、来源冲突、依赖缺失或写入受限时，即使确认覆盖也不得绕过拒绝。失败或获准取消 SHALL 保留原目标、活动路径、已保存版本、有效编辑和最近记录，不发布未完成的文件。

#### Scenario: Keep the previous file when save cannot commit
- **WHEN** 目标已存在，写入或安全替换失败，或者保存于进入提交前被取消
- **THEN** 原文件仍可读取且字节保持，未提交的临时内容被收拢，路径与已保存 revision 保持原状态

#### Scenario: Resolve cancellation at the file commit boundary
- **WHEN** 取消请求与文件提交交错，或在进入提交后才到达
- **THEN** 接受的取消使本次操作无目标文件修改，已进入提交的操作返回不可再取消或实际写入结果

#### Scenario: Require a fresh overwrite decision for a selected destination

- **WHEN** 用户先在首次保存时遇到同名文件，再从已命名文档另存到已有文件，包括手输当前路径。用户先返回改名、取消或在确认前修改文档，随后明确确认一次有效覆盖
- **THEN** 覆盖前原件字节保持不变，旧决定不能写入新目标或新版本。只有最后一次有效确认可替换所示文件，成功才更新活动路径、对应保存版本和最近场景

#### Scenario: Avoid replacing an entry that appeared during submission

- **WHEN** 目录或预览中目标尚不存在，在未授权覆盖的保存提交前另一操作创建了同名文件
- **THEN** 新出现的文件保持原字节，本次不发布成功结果，用户能核对冲突目标并重新选择。不可写、越界或并非普通文件的目标不因选择覆盖而获准

#### Scenario: Reject a confirmed overwrite with invalid sources

- **WHEN** 用户确认覆盖后，保存核验发现固定模型与磁盘冲突、外置纹理或环境消失，或实际保存目录已越界
- **THEN** 显示具体目标与原因，保留原文件、活动文档和已保存版本，范围外无写入。修复后需要新的有效确认，先前覆盖许可不能复用

### Requirement: Identify unsaved changes by persistent scene and main View content

每个活动文档 SHALL 有独立的内容基线。启动、新建、关闭场景和成功切项目交付的未命名文档以初始内容为基线，不虚构路径或保存记录。打开成功以完整恢复的内容为基线。此后只有该文档有效的 Save 或 Save As 成功才将基线移到这次保存的快照。替换未成功时原文档及其基线仍有效，先前独立成功的保存仍生效。

工作区 SHALL 在当前 Scene 或主 View 任一持久化内容不同于基线时标明未保存，全部相同时去掉星号并在详情中显示未修改。只要实际内容相同，撤销、重做、另一分支的编辑、直接改回原值或取消预览恢复原值都得到相同结果。历史的深度、截断和淘汰、运行期身份以及版本号相异均不能单独决定修改状态。撤销和重做 SHALL 继续按实际变化推进各自版本。

内容以 v1 约定的稳定实体身份、关系、组件、来源与稀疏覆盖、环境和介质，以及主 View 的导航位姿、相机引用和全部可持久化请求为准。缺省按恢复语义解释，保留显式覆盖与继承的区别。判定 SHALL 排除文件排版、运行期资源代、有效画面、选择、工作区布局、视口面板显隐和诊断展示。只读查看状态 SHALL 不触发场景写入、来源重载或逐帧整场景编码。

#### Scenario: Return to a savepoint from both directions

- **WHEN** 用户修改灯光并保存，再修改主 View 曝光，依次撤销曝光、撤销灯光、重做灯光、重做曝光
- **THEN** 四步依次为未修改、未保存、未修改、未保存。星号与详情始终一致，路径、磁盘和保存点不随历史移动。每次实际重放仍推进相应版本

#### Scenario: Compare content after replacing or exhausting history

- **WHEN** 把灯强度从 24 改为 48 并保存后撤销，改为 60 到达与保存时相同的历史深度，再经新编辑改回 48。另一次在早期记录已被淘汰后手动还原全部保存值
- **THEN** 60 仍待保存，原分支不可重做。两次精确还原后均无星号，无须再保存或恢复旧历史

#### Scenario: Compare both owners including stable references

- **WHEN** 保存绑定实体相机的作品，删除该相机并回退到导航，再撤销删除。随后只改一项主 View 请求和一项场景环境设置，再逐项恢复
- **THEN** 删除后有星号。恢复相同稳定身份及相机引用后星号消失，即使运行期句柄已换代。后两项仅恢复其一时仍有星号，全部恢复才消失，无需等待渲染结果

#### Scenario: Distinguish authored overrides and persisted source identities

- **WHEN** 对继承的材质字段显式固定与源相等的合法值，再清除覆盖。另对同路径引用分别换成 v1 引用完全相同的资源记录和具有不同 sourceVersion 的有效模型记录
- **THEN** 显式固定仍属修改，恢复继承后回到原保存点。只有运行期记录更换不产生星号，模型持久化身份改变仍属修改，即使画面相同

#### Scenario: Keep non-document actions and abandoned edits separate

- **WHEN** 在无修改的场景切标签、改选择和停靠、隐藏主视口再撤销显隐、查看诊断，随后取消一次已预览的变换并恢复原值。另在已有未保存改名时重复这些操作
- **THEN** 前一组完成后仍无修改，后一组仍有未保存改名。未提交的草稿、同值输入和被拒的编辑都不改变保存点

#### Scenario: Reset the baseline only with the installed document

- **WHEN** 在未命名文档添加实体后撤销，打开一份省略可选缺省值的旧 v1，编辑后尝试打开损坏的场景，再成功打开另一份含相同稳定 ID 但不同创作值的文档
- **THEN** 撤销后无路径、无星号。第一次打开恢复的值无星号，打开失败后原修改和保存点仍在。第二次成功后只按新文档比较，旧版本、路径和历史不能充当新文档的保存点

### Requirement: Acknowledge only the saved document and operation

EditorSession SHALL 只在当前有效的成功结果到达时，一起登记所捕获的 Scene 和主 View 内容及其已保存 revision。写入期间继续以原基线判断，成功时 SHALL 用新保存点重新判断当前内容，即使此时没有新的编辑。未提交、冲突、失败或获准取消均不推进保存点。Save As SHALL 仅在该操作成功后更新活动文档路径。会话关闭、操作失效或已有更新操作时，迟到结果 SHALL 无法变更活动路径、保存点、已保存 revision 或 Scene/View。

#### Scenario: Continue editing during a successful Save As
- **WHEN** Save As 捕获 Scene 和主 View 的快照，写入期间又修改实体或 View 请求，随后保存成功
- **THEN** 新路径归当前文档，磁盘只包含捕获的参数，与该快照仍不同的内容继续显示未保存。撤销回该快照时清除提示，重做再次显示提示

#### Scenario: Leave the current path intact on a rejected Save As completion
- **WHEN** 另存失败、提交前被取消或其结果于会话关闭后才交回
- **THEN** 本次结果无法更新活动路径或清除未保存状态，关闭路径按实际文件提交状态收拢工作

#### Scenario: Move the savepoint beneath a newer undo

- **WHEN** 已保存内容甲，普通保存捕获乙，用户在结算前撤销到甲并查看状态，随后保存成功
- **THEN** 成功前甲仍匹配旧保存点。成功后文件为乙，当前甲立即显示未保存，重做至乙后清除星号。若改为写入失败或提交前获准取消，文件及基线仍为甲，重做至乙仍待保存

#### Scenario: Retain the prior baseline after an unsuccessful save

- **WHEN** 用户修改已打开文档，在另存遇到同名冲突后取消，或因固定来源冲突被拒，随后撤销到先前打开的内容
- **THEN** 失败或取消不会把修改登记为已保存。原文件、活动路径、最近记录与基线保留，撤销后恢复未修改，之后重做仍受未保存保护

### Requirement: Operate scene documents from the product workspace

正式工作区 SHALL 提供 New、Open、Save、Save As 和 Close Scene。当活动文档尚无路径时，Save SHALL 要求输入 Save As 目标。已有路径时，Save SHALL 使用已确认的当前路径。Open SHALL 接收在当前项目目录中选定的场景。Open 和 Save As SHALL 继续接收 UTF-8 项目相对的 `Assets/Scenes/*.scene.json` 路径，使用现有文档边界校验。工作区 SHALL 显示当前路径或未命名状态、未保存状态、实际文件操作进度、可用的取消动作和拒绝原因。保存中 SHALL 继续允许场景及主 View 编辑，打开期间 SHALL 遵循文档冻结及候选发布合同。

从目录打开场景时，工作区 SHALL 保留选定的项目身份和未经截短的原始项目相对路径。场景选择、显式输入和当前项目的最近场景共用同一打开流程。已选定的目标与保存路径分别保留，确认或保存期间不得按当前行号、显示文字或新选择重新取目标。目录项不能替代对实际根、场景文件、正文和依赖的核验。失败 SHALL 标明本次目标及原因，成功发布后才更新活动场景路径和对应的最近场景。已独立完成的保存按实际结果生效。

New、Open 或 Close Scene 替换有未保存修改的文档时，工作区 SHALL 提供保存后继续、明确放弃或取消。保存后继续 SHALL 只在匹配的保存成功且该快照仍是活动文档的当前持久化版本时提交原替换请求。失败、取消、文档身份失配或保存期间有更新时 SHALL 保留当前文档，提示用户再次处理。放弃 SHALL 仅授权尝试替换已确认身份及版本的文档。首次保存或另存的路径 SHALL 在实际成功后显示为活跃路径。

Close Scene 成功时 SHALL 在编辑边界交付新身份的空、无路径、无未保存修改的文档及缺省主 View 文档请求。旧文档的选择、历史、文件诊断和未完成文档编辑 SHALL 从活动文档状态退役，工作区布局继续可用。只有单独接受的保存阶段可写场景文件。关闭场景后同一工作区 SHALL 仍可新建、打开和继续编辑。

同一保存步骤 SHALL 服务于直接保存、另存及替换文档、关闭窗口和切项目时的先保存决定。先保存时，未命名文档使用原项目中的命名流程，已命名文档用原路径。保存后继续与放弃的决定均绑定原项目、活动文档、Scene 与主 View 的持久化版本及原动作目标。选择保存或修正草稿本身不得批准后续动作。重试时 SHALL 重新确认仍有效的决定，改存目标不得改投待打开文档或待切换项目。

工作区的星号、详情、New、Open、Close Scene、切项目与窗口关闭 SHALL 共用当前内容的未保存判定。没有冲突操作且内容已回到保存点时，新请求无需处置修改。持久化版本已经变化时，即使内容相同，也 SHALL 拒绝旧的放弃、覆盖和保存后继续授权。只有本次保存成功且授权仍匹配时，才可继续原动作一次。保存失败、获准取消、意图失效或保存中发生持久化更新时，SHALL 不执行原跟进动作，不得以迟到回执再次触发。已经独立成功的保存按实际路径和捕获版本生效，跟进受阻或失败须另报目标和原因。取消关闭保留会话，放弃仅授权尝试当前动作，切项目和退出各自遵守原有完成条件。

窗口关闭时，若当前内容匹配旧保存点，但在途保存仍可能发布不同内容，工作区 SHALL 提示正在等待保存结果并允许取消关闭，不能据此直接退出。文件提交按其自身结果结算，随后按实际内容提供关闭或未保存处置选项。保存回执使处置选项改变时，旧激活 SHALL 不转交给新的关闭或放弃选项，仍有效的取消可继续。取消关闭后，编辑、撤销、重做或迟到回执均不得复活本次退出请求。

#### Scenario: Save and reopen from the product workspace
- **WHEN** 用户从工作区给未命名文档首次保存，修改后使用 Save，再通过 New 和 Open 打开它
- **THEN** 文件保存与实际路径由完成结果确认，重开还原稳定实体、层级、本地 TRS、主 View 导航位姿、当前可选相机实体和请求渲染比例，选中状态和旧文档历史已退役

#### Scenario: Keep edits made during a save before replacing a scene
- **WHEN** 用户从未保存提示选择保存后继续，在这次保存处理期间又提交一项场景或主 View 修改
- **THEN** 成功结果只确认所捕获的版本与对应保存路径，仍不同的内容显示未保存，原替换操作不继续，可对新版本再次执行替换操作

#### Scenario: Preserve the active document when a UI file action fails or is cancelled
- **WHEN** 用户取消未保存提示，或在放弃当前修改后尝试打开一个无法通过校验的文档
- **THEN** 取消不发起替换，打开失败显示原因并恢复编辑，已有 Scene、当前路径、保存基线和主 View 请求仍有效

#### Scenario: Close a document and reopen it in the same workspace
- **WHEN** 用户从工作区关闭一个已保存的文档，再打开它。另一次关闭先在提示中显式放弃当前未保存修改
- **THEN** 每次成功关闭交付空的未命名文档、缺省主 View 文档请求和空选择与历史，原布局及磁盘已保存文件有效。重开恢复保存的数据并可继续编辑

#### Scenario: Save before closing a modified document
- **WHEN** 用户对未命名文档选择 Close Scene 并 Save and Continue，首个 Save As 被拒绝或取消，随后选择可用目标并成功保存同一个未再编辑的版本
- **THEN** 首次操作保留当前脏文档与路径，匹配的第二次保存成功后才发布空场景。再次 Open 成功的目标可恢复本次捕获的修改

#### Scenario: Keep the chosen target through a save decision

- **WHEN** 用户从未命名且有修改的文档打开子目录中的场景，目录中还有同名文件。选择保存后继续，另填一个保存目标，等待期间目录因刷新而重排
- **THEN** 只向原项目中明确指定的保存目标写入。保存成功且版本仍匹配后只尝试所选场景。取消、保存失败或其间又编辑时不继续，已完成的保存仍反映在路径和保存状态中

#### Scenario: Refuse a stale or invalid catalog target without losing the current scene

- **WHEN** 已列出的场景在实际打开前丢失、路径改指范围外、正文损坏或缺少依赖，用户已选择放弃修改或刚完成独立保存
- **THEN** 打开失败且目标和原因可查。旧文档、选择、主 View、历史及真实保存结果保留，未成功打开的场景不登记为最近场景，未误开同名文件。修复后可重新选择并打开

#### Scenario: Preserve typed paths and recent scenes alongside the catalog

- **WHEN** 用户分别经目录、手输或粘贴相对路径、当前项目最近场景打开同一文件，再尝试越界路径或切换项目后的旧目标
- **THEN** 三个合法请求恢复相同内容并使用相同的确认、取消和进度反馈。切换路径输入与目录选择时只提交当前明确确认的目标。越界路径或旧项目请求不替换活动文档

#### Scenario: Retry the save without substituting the continuation target

- **WHEN** 未命名文档有编辑，用户经 Assets、Open 或最近场景选定另一场景，或经项目选择、最近项目选定另一项目。先保存时遇到命名或写入失败，修正后重新确认
- **THEN** 失败没有替换文档。再次确认只在原项目保存到修正后的目标。保存及授权仍匹配时才尝试最初选择的目标一次。同名行或目录重排不能改变目标。跟进失败时保留已成功的文件、路径和版本

#### Scenario: Keep a window or document alive when a save cannot authorize continuation

- **WHEN** 用户对未保存文档分别请求新建、关闭场景、关闭窗口或切项目，先取消提示，再选择先保存并在写入中更新实体或主 View 请求
- **THEN** 取消后仍可编辑并再次请求。后一次保存成功只确认捕获版本和实际路径，仍不同的新修改待保存。原动作不自动继续，窗口未退出，原项目、文档与历史可用

#### Scenario: Separate discard from save and window exit

- **WHEN** 放弃修改后打开无效场景或切换到已失效项目，随后分别重新请求关闭场景和关闭窗口
- **THEN** 失败的替换保留原编辑和历史，未经保存不写文件。重新决定只作用于当次动作，关闭场景可继续使用空白工作区，关闭窗口只有获得对应授权才退出

#### Scenario: Reject a superseded decision after a round trip to equal content

- **WHEN** 保存后继续新建、打开、关闭场景或退出时，用户在保存完成前又编辑并撤销到捕获内容。另在放弃或同名覆盖决定生效前改变版本再还原内容
- **THEN** 第一次保存成功后路径和文件属捕获快照，当前无星号，但原动作不继续且能查明原因。后两种旧决定均无权替换文档或文件。重新发起的合格动作按当前状态处理一次

#### Scenario: Cancel a close across an ordinary save and undo

- **WHEN** 保存乙尚未结算，已撤销到旧保存点甲，此时请求关闭窗口。用户取消关闭，保存随后成功。另一次让成功回执先于取消到达
- **THEN** 等待时可以取消关闭。两次都不直接退出，文件为乙，当前甲有星号。取消只撤回关闭，已取消的提示不再出现。重做至乙后仍可编辑，新发起的关闭不再提示丢弃修改

#### Scenario: Use one modification decision for fresh actions

- **WHEN** 分别在改名后、撤销回保存点后、重做改名后，从工作区请求新建、打开、关闭场景、切项目或退出，文件槽空闲且其它条件均满足
- **THEN** 第一次和第三次都要求处置修改，取消后原文档、路径、历史和选择仍在。第二次无丢弃修改提示，只有所请求的动作生效

### Requirement: Persist one optional scene environment request

v1 SHALL 支持可省略的顶层 `environment` 对象。对象存在时 SHALL 包含环境源配置、`heightFog` 介质或两者。省略对象表示这两项均未配置。环境源配置存在时 SHALL 完整包含受控的 `path`、从环境空间到世界空间的单位 xyzw `rotation`、有限非负 `intensity`、独立布尔用途 `lighting` 和 `sky`，其中至少一项用途为真。Open SHALL 从给定的项目根解析 `Assets/Environments` 下的普通文件，与当前 Open 操作核对实际源并固定有效 CPU 版本后才整体发布 Scene 与 View。解码失败、部分环境源配置或非法字段 SHALL 沿现有文档错误合同报告字段或资产。Save SHALL 捕获 Scene 的环境请求及对应文档版本，仅写下已配置的项。标定来自有效源，像素和有效 GPU 状态 SHALL 从拥有者获得。

#### Scenario: Reopen a v1 scene with or without an environment

- **WHEN** 先打开缺少 `environment` 的合法 v1 文件，再保存并重开具有合法非默认环境朝向、强度和单独天空用途的 v1 场景
- **THEN** 第一份文档恢复为未配置环境，后一份恢复所保存的环境请求和值，GPU 就绪状态按当前帧准备另行产生

#### Scenario: Reject an invalid environment without replacing the active document

- **WHEN** 待打开的 v1 文档提交越界环境路径、非法旋转或一个未能成为有效 CPU 版本的源
- **THEN** 打开报告对应的文件和字段或资产错误，先前活动 Scene、View 请求及文档路径仍有效

### Requirement: Persist sparse IOR and specular instance overrides

场景 v1 SHALL 按选定模型实例的源 Primitive 槽保存已覆写的 `ior`、`specularFactor` 和 `specularColorFactor`，以及已覆写的 `specular` 与 `specularColor` 纹理槽。纹理覆盖保留其项目图像引用、用途和已编辑的采样设置。省略项继承固定的源模型，旧 v1 的缺省表达仍可直接读取。打开 SHALL 在发布候选前验证新字段的类型、数值、源 IOR 兼容模式约束和实际纹理用途。写出 SHALL 由同一规则恢复有效覆盖和数据域。

#### Scenario: Reopen an old or extended v1 document through the same entry point
- **WHEN** 打开没有新增覆盖字段的旧 v1，以及保存后重新打开含合法 IOR/specular 覆盖和纹理设置的 v1
- **THEN** 前者保留源继承，后者恢复各实例的有效值、图像引用和采样语义。非法 IOR 或纹理用途的候选返回可定位错误，当前活动文档继续有效

### Requirement: Persist sparse clearcoat instance overrides

场景 v1 SHALL 按模型实例和源 Primitive 槽保存已覆写的 `clearcoatFactor`、`clearcoatRoughnessFactor`、`clearcoatNormalScale` 及 `clearcoat`、`clearcoatRoughness`、`clearcoatNormal` 纹理槽。已覆写纹理 SHALL 保留项目图像引用、与槽匹配的用途及独立采样设置。省略项继承固定源模型，显式零因子保留覆盖身份。写出和重新打开 SHALL 使用同一有效材质规则恢复基底和清漆的各自覆盖。

打开 SHALL 在发布文档候选前校验字段类型、数值、纹理用途、材质组合及目标几何的有效 UV 和切线条件。含清漆覆盖的 v1 与省略清漆字段的既有 v1 SHALL 走现有文档入口。

#### Scenario: Reopen existing and extended v1 documents with sparse clearcoat values
- **WHEN** 打开缺少清漆覆盖字段的旧 v1，并通过同一入口保存和重新打开带有显式零因子、清漆法线槽及采样编辑的 v1
- **THEN** 旧文档继续继承源材质，新文档恢复目标实例的显式值、图像用途、采样和基底覆盖

#### Scenario: Reject an incompatible clearcoat override before document publication
- **WHEN** 待打开的 v1 将颜色用途图像引用写入清漆法线槽，或其清漆贴图需要目标 Primitive 缺失的 UV 或切线空间
- **THEN** 打开交付对应字段或槽的原因，当前活动文档、路径和可用结果继续有效

### Requirement: Persist sparse sheen instance overrides

场景 v1 SHALL 按实例及固定源 Primitive 保存已覆写的 `sheenColorFactor`、`sheenRoughnessFactor` 和 `sheenColor`、`sheenRoughness` 纹理槽。已覆写槽 SHALL 保留有效项目图像引用、用途和分别编辑的采样设置。显式零 SHALL 保留覆盖身份，省略项 SHALL 继承源记录。打开 SHALL 在发布候选前核对类型、范围、材质兼容性、槽用途及可用 UV。

#### Scenario: Reopen an old or extended v1 document

- **WHEN** 用同一入口打开已有 v1，并将包含显式零颜色及两个独立 sheen 槽设置的 v1 保存后重开
- **THEN** 旧文档恢复既有的源继承，新文档恢复目标实例的稀疏覆盖和两槽各自的图像与采样语义

#### Scenario: Reject an incompatible sheen slot during open

- **WHEN** 打开一个 sheen 粗糙度槽引用不兼容用途纹理或需要缺席 UV 的 v1
- **THEN** 打开报告对应目标与原因，活动文档、已确认路径及可用结果保有资格

### Requirement: Persist sparse anisotropy instance overrides in scene v1

场景 v1 SHALL 按目标实例及固定源 Primitive 保存已覆写的 `anisotropyStrength`、`anisotropyRotation` 及 `anisotropy` 纹理槽。显式零保持覆盖身份，省略字段继承固定源值。旋转以弧度保存。已覆写槽 SHALL 保存兼容的项目图像用途和已有的稀疏采样设置。打开候选 SHALL 在整体发布前依同一有效材质合同核对字段、范围、用途、有效 UV、可用切线及颜色组合。

#### Scenario: Round-trip extended v1 beside existing v1 documents

- **WHEN** 打开既有 v1，再保存并重新打开有显式零强度、非零弧度旋转和方向纹理设置的 v1
- **THEN** 两者通过同一文档入口，旧文档按源继承，新文档恢复所记录实例的零覆盖、角度、纹理和采样选择

#### Scenario: Keep the active document when anisotropy cannot be restored

- **WHEN** 打开候选中的方向槽用途错误，或合成后的目标 Primitive 缺乏该覆盖所需的切线空间
- **THEN** 报告对应字段或目标原因，活动场景、已确认路径及可用输出继续有效

### Requirement: Persist sparse iridescence instance overrides in scene v1

场景 v1 SHALL 按实例和源 Primitive 槽保存已覆写的 `iridescenceFactor`、`iridescenceIor`、`iridescenceThicknessMinimum`、`iridescenceThicknessMaximum` 及 `iridescence`、`iridescenceThickness` 纹理槽。两个厚度字段均按 nm 及原端点身份保存。显式零为覆盖，省略项继承，纹理槽分别保留项目图像引用、用途及稀疏采样设置。已有 v1 文档 SHALL 使用同一恢复入口。

打开候选 SHALL 在整体发布前按有效材质合同校验字段、值域、图像用途、目标有效 UV 和组合。验证失败 SHALL 给出字段或目标原因并保留活动文档、已确认路径及可用结果。

#### Scenario: Reopen a sparse reversed film configuration beside an existing v1 document

- **WHEN** 打开省略薄膜覆盖的现有 v1，并保存和重新打开使用显式零因子、反向端点以及不同纹理设置的 v1
- **THEN** 旧文档依源继承，新文档复原目标实例显式值及图像、采样和端点设置，两个槽各自保持原用途

#### Scenario: Refuse an invalid restored film override transactionally

- **WHEN** v1 候选含非法薄膜 IOR、与槽不符的图像用途，或恢复后会产生未支持的有效组合
- **THEN** 诊断定位到对应字段或目标，候选未发布，原活动文档、路径及先前可用结果继续有效

### Requirement: Persist sparse thin transmission overrides in scene v1

Scene v1 SHALL 在目标实例的材质覆盖中保存有限 `transmissionFactor` 的显式值，并通过既有纹理覆盖保存 `transmissionTexture` 的引用、槽设置和有效采样身份。缺省字段分别继承相应源值，显式零可覆盖正源因子。恢复 SHALL 以最终配方验证因子、实际 Primitive 的纹理与 UV、覆盖和共用层兼容性，沿现有事务交付。文档保存的是稀疏请求，源文件和已接受 View 结果各沿其自身所有权。

#### Scenario: Reopen old and sparse extended documents

- **WHEN** 同一保存入口处理缺少透射字段的旧 v1 文档以及含显式零、非零覆盖和独立纹理槽的 v1 文档，随后经正常打开及显示计划恢复
- **THEN** 旧文档沿源默认值，扩展文档逐字段恢复其目标实例、采样和覆盖。显式零与缺省继承可区分，原固定源继续可读

#### Scenario: Reject an invalid restored transmission recipe

- **WHEN** v1 请求恢复非法透射因子或一个会把活动透射放入不兼容模式的实例配方
- **THEN** 恢复定位到对应实例及字段或组合，已打开场景与该 View 的接受记录按现有事务语义保留

### Requirement: Persist sparse volume overrides in scene v1

Scene v1 SHALL 在所选实例的材质覆盖中保存 `thicknessFactor`、`attenuationColor` 和 `attenuationDistance`，厚度纹理沿 `volumeThickness` 槽保存纹理引用、用途及有效采样。缺席字段 SHALL 继承固定源及缺省值。显式零厚度 SHALL 覆盖正源厚度。有限衰减距离 SHALL 编码为严格正的 JSON 数字，显式无限 SHALL 编码为 `null`。`null` 仅在本距离字段表达无限，清除该距离字段恢复继承。

打开与保存 SHALL 沿现有版本和事务合同。恢复按最终透射/体积配方和实际槽校验，文档只保存编辑请求，世界尺度、Shader 及 View 回执由各自消费者当轮计算。

#### Scenario: Round trip inherited, finite and unlimited distances

- **WHEN** 固定源具有有限衰减距离，同源实例分别继承、设更大的有限距离和显式无限，另有零厚度及独立厚度槽的稀疏覆盖，使用同一保存和重新打开入口处理这些实例和旧 v1
- **THEN** 保存能区分缺省、数值与 null，恢复保持各实例的有效距离及槽、零厚度和旧 v1 的继承。源材质值不被覆盖文件改写

#### Scenario: Reject an invalid restored volume recipe

- **WHEN** v1 候选准备恢复显式零衰减距离或无法与有效材质和网格共同使用的体积纹理
- **THEN** 打开报告字段或 Primitive，候选不被发布，原打开场景、路径及已接受结果按原事务合同保留

### Requirement: Persist sparse dispersion overrides in scene v1

Scene v1 SHALL 在目标实例的材质覆盖中保存有限非负 `dispersion` 的原始数值。缺席 SHALL 继承固定源，显式零 SHALL 覆盖正源值。保存及恢复沿已有场景事务，恢复 SHALL 验证数值及最终实例配方是否具有受支持的体积和透射依赖。无效数值、`null` 或孤立的色散覆盖 SHALL 定位到字段或配方并拒绝候选。

#### Scenario: Round-trip inherited and disabled dispersion on the same source

- **WHEN** 两个实例共用具有正色散的固定源，一个继承，另一个分别保存显式零和合法正覆盖，再经正常 Open 恢复。另有一份旧 v1 省略色散覆盖
- **THEN** 重开保持各实例的稀疏意图及固定源。零覆盖保有其关闭语义，旧 v1 继续继承

#### Scenario: Keep the open scene after an invalid dispersion override

- **WHEN** v1 候选在一个实例恢复未经支持的孤立色散覆盖，或试图以 null 作为色散值
- **THEN** Open 返回对应字段或配方诊断，原文档路径、场景、请求和已接受结果依照原事务合同保留

### Requirement: Persist the main View ambient occlusion request

v1 `mainView.requested.ambientOcclusion` SHALL 为可省略的请求对象，缺席时使用新建主 View 的缺省 AO 请求。对象存在时 SHALL 完整包含布尔 `enabled`、字符串 `quality`（`low`、`medium` 或 `high`）与主 View AO 请求合同内的有限数值 `radiusMeters`、`biasMeters` 和 `intensity`。错误类型、未知或缺失成员、未知质量、`null` 或超出合法域的值 SHALL 报告字段原因并拒绝完整 Open 候选。

保存 SHALL 捕获主 View 当前合法请求及对应文档 revision，所有请求值均为缺省时允许省略对象。Open SHALL 在同一文档事务恢复请求。实际 AO 状态、原因、回执、预览选择、图资源及其它 View 的 AO 请求归运行期管理。

#### Scenario: Restore the AO request independently of a pending or neutral frame

- **WHEN** 打开未含 AO 对象的 v1 文档，编辑一套合法非默认 AO 参数，在普通图仍待确认或当前采用中性退路时保存并重开
- **THEN** 初次打开采用默认关闭配置。重开恢复保存快照中的全部请求字段，实际 AO 由匹配的正常提交重新确认。

#### Scenario: Reject an invalid AO object without publishing a partial document

- **WHEN** v1 文档给出非法质量、非法 radius/bias 组合或空值 AO 对象
- **THEN** Open 提供对应字段的拒绝原因，活动 Scene、路径、主 View 请求和已接受输出保持有效。

### Requirement: Persist the main View contact shadow quality

v1 场景文档 SHALL 在主 View 的 `mainView.requested.contactShadows` 保存接触阴影档位。字段可省略，读取缺省为 Off。存在时 SHALL 接受字符串 `off`、`low`、`high`，保存 Off 时省略该字段。当前灯和有效性原因、实际步数或成本、票据、附件与离屏 View 请求属于会话或图状态，文档 SHALL 只记录主 View 的合法请求。

读写 SHALL 沿用现有请求校验、Open 整体发布及 Save/Save As 快照边界。类型或值非法的字段 SHALL 导致整份候选文档校验拒绝，并保留当前已发布场景和 View 请求。

#### Scenario: Restore a saved quality while retaining older v1 documents

- **WHEN** 打开不含该字段的 v1 文档，将主 View 设为 Low 或 High 并保存重开，随后打开含非法档位的候选文档
- **THEN** 旧文档以 Off 恢复，重开时持久化档位随其它主 View 请求恢复。非法候选走现有打开失败路径，当前场景、请求和路径保持之前的已发布版本。

### Requirement: Persist the optional main view reflection quality in scene v1

v1 场景文档 SHALL 识别可省略的 `mainView.requested.screenSpaceReflections`。缺省及显式 `"off"` 恢复 Off；`"low"`、`"high"` 分别恢复 Low、High。保存 Off 时省略该字段。Save/Save As SHALL 依据其捕获的主 View 请求快照写入。历史内容、采样相机快照、票据、退回原因、有效档位和离屏请求均属运行时状态。字段类型或取值非法 SHALL 使整个 Open 候选失败，保留当前文档、场景和 View 的已发布版本。

#### Scenario: Round-trip the request independently of the current capability

- **WHEN** 从无此字段的 v1 文件打开，在正交 View 中请求 High 后保存并重开，再尝试打开含非法字符串或非字符串字段的文档
- **THEN** 初次恢复为 Off，重开后恢复 High 并按当前相机重新解析能力。非法候选不替换正在编辑的文档或设置。再次保存为 Off 时该字段省略。

### Requirement: Persist height fog medium and main view quality in scene v1

`environment.heightFog` SHALL 为可省略的对象，缺省时 Scene 无雾介质。存在时 SHALL 完整包含以米计的 `baseHeightMeters`、以 m⁻¹ 计的 `densityPerMeter` 和 `heightFalloffPerMeter`、以米计的 `maxDistanceMeters` 及按线性 Rec.709/D65 RGB 排列的三数值 `scatterRadiance`。各值 SHALL 遵循 Scene 介质校验。场景环境贴图配置和雾介质可各自省略。

`mainView.requested.heightFog` SHALL 是可省略的字符串，支持 `off` 和 `analytic`，缺省为新建 View 的 Off。保存 Off 时省略请求字段，已配置的介质及其显式零参数 SHALL 按创建保存快照时的 Scene 值写出。Save 与 Save As SHALL 捕获 Scene 及主 View 的请求和版本。其它 View 的档位、实际雾状态、运行期原因、参数缓冲和票据 SHALL 保持为会话或图状态。

Open SHALL 原子恢复 Scene 介质与主 View 档位。已知字段的非法类型、未知或缺失成员、`null` 和越界数值 SHALL 定位到对应字段并拒绝候选，活动文档及最近接受的输出沿既有错误合同继续有效。

#### Scenario: Reopen a legacy v1 scene and a fog-only environment

- **WHEN** 打开旧 v1 文档，给 Scene 配置无环境贴图的高度雾，并在 Analytic 仍待确认时保存和重开，另检查有环境源且配置零消光的文件
- **THEN** 旧 v1 采用无介质和 Off。保存并重开后按捕获的版本恢复介质及 Analytic，实际档位在新帧确认。环境源和零消光可一起往返，介质显式零值保留。

#### Scenario: Reject a malformed fog field without publishing a partial document

- **WHEN** 打开含不合法的雾介质字段或未知雾档位的候选 v1 文档
- **THEN** Open 报告对应字段，活动 Scene、已确认路径、主 View 请求及已有结果保持其原身份。

### Requirement: Persist the optional main view depth of field request in scene v1

v1 `mainView.requested.depthOfField` SHALL 是可省略的字符串，支持 `off` 和 `physical`，省略时与新建主 View 同为 Off。Save 与 Save As SHALL 捕获主 View 已接受的请求及对应文档版本。保存 Physical SHALL 写出 `physical`，保存 Off 时 SHALL 省略字段。现有 `physicalCamera` 字段仍按其完整请求合同保存和恢复。其他 View 的请求、有效景深、旁路原因、派生 CoC 及其图资源与票据 SHALL 属于各自运行期状态。

格式合法的请求 SHALL 随完整文档事务恢复，当前相机及计划的可用性由新场景的帧确认。未知字符串、显式 `null` 和不匹配类型 SHALL 定位到 `mainView.requested.depthOfField`，拒绝整个文档候选。

#### Scenario: Restore the authored depth of field request before the first effective frame

- **WHEN** 打开省略景深字段的旧 v1 文档，在正交或尚未接受有效景深的主 View 设置 Physical 和合法的物理镜头请求，然后保存并重开
- **THEN** 第一次打开得到 Off，重开精确恢复请求及镜头数据，实际旁路或生效由新文档对应的正常输出确认。随后以 Off 保存时省略景深字段。

#### Scenario: Reject a malformed depth of field field atomically

- **WHEN** 打开包含未知景深值、显式 null 或错误字段类型的 v1 文件
- **THEN** 诊断定位文件和景深字段，旧场景、主 View 请求、活动文档路径和已接受输出继续按失败恢复合同生效。

### Requirement: Persist the optional main view bloom request in scene v1

v1 `mainView.requested.bloom` SHALL 为可省略对象。省略对象时 SHALL 恢复和新 View 相同的 Off、阈值 `1.0` 和强度 `0.10`。对象存在时 SHALL 包含 `quality` (`off`、`low` 或 `high`)、`threshold`（有限数字，范围 `[0, FP32_MAX]`）和 `intensity`（有限数字，范围 `[0, 1]`）。Save 和 Save As SHALL 保存同一文档快照的完整合法请求。仅整组请求等于默认值时 SHALL 省略对象，关闭时仍 SHALL 保存已编辑的非默认参数。当前有效状态、层数、预曝光阈值、资源、票据及离屏 View 请求 SHALL 保持运行期归属。

合法的 Bloom 请求 SHALL 随完整文档事务恢复，效果由匹配的新正常帧确认。未知质量、缺失或未知成员、显式 `null`、错误类型及非法数值 SHALL 以相应 JSON 路径诊断并拒绝整个文档候选。

#### Scenario: Restore enabled and inactive bloom requests on reopening

- **WHEN** 打开省略 Bloom 的旧 v1 文件，修改阈值和强度后保存已启用的 High，再以 Off 但保留所调参数保存，并分别重开两个文件
- **THEN** 旧文件以默认值打开。后两份文件分别恢复各自档位和完整参数，实际生效等待匹配的输出。以整组默认值保存时可读取的 v1 文档省略 `bloom` 对象。

#### Scenario: Reject an invalid bloom object atomically

- **WHEN** 已有活动文档时尝试打开具有未知档位或非法强度的 v1 候选，同一边界也收到非对象值、缺失字段、显式 `null` 或在 JSON 建树前发生数值上溢的对象或成员
- **THEN** 诊断指向文件及 `mainView.requested.bloom` 中出错的路径，先前的 Scene、合法 View 请求、活动路径和接受输出依现有失败恢复合同继续使用。

### Requirement: Persist the optional main view color grading request in scene v1

v1 `mainView.requested.colorGrading` SHALL 为可省略对象。省略时 SHALL 恢复新建主 View 的中性值，即 `temperature = 0`、`tint = 0`、`contrast = 1`、`saturation = 1`。对象存在时 SHALL 具有这四个字段，其有限合法数值域沿用 View 调色请求合同。Save 与 Save As SHALL 捕获完整合法请求及其文档版本，整组为中性时 SHALL 省略对象。调色实际生效值、LUT 数据与资源代、阶段结果、接受票据和其它 View 的请求 SHALL 由运行期状态提供。

合法对象 SHALL 随完整文档事务恢复。显式 `null`、非对象值、缺失或未知成员、字段类型错误、解析溢出和不在请求域的值 SHALL 拒绝完整候选，并报告源文件与对应对象或字段的 JSON 路径。当前活动文档、View 请求及上次可读输出 SHALL 沿用已有 Open 失败恢复合同。

#### Scenario: Round-trip the authored grade before rendering accepts it

- **WHEN** 打开省略调色对象的旧 v1 文档，在新物理画面仍等待时保存一组合法非中性设置并重新打开，之后恢复中性并再次保存
- **THEN** 旧 v1 使用 D07 中性调色，重开恢复保存快照的四项请求，有效值等待新文档的匹配物理图确认。恢复中性后的 v1 省略调色对象

#### Scenario: Reject an invalid color grading field without replacing the active document

- **WHEN** 已有活动场景，打开含非法调色对象或字段的 v1 文件，包括在建树前发生数值上溢的调色成员
- **THEN** 失败报告指出文件及 `mainView.requested.colorGrading` 中的出错位置，保留原场景、主 View 请求、活动路径及其已有可读输出

### Requirement: Complete an edited scene round trip through the product workspace

用户从正常工作区打开有可绘静态实体的项目场景后，编辑器 SHALL 在同一会话中支持主 View 导航、实例材质与灯光编辑、静态操纵、撤销和重做、渲染路径与效果切换、视口拾取及截图。视口 SHALL 依据实际接受的场景、View 请求和图像更新。请求仍在准备或回退时 SHALL 显示相应状态，保留画面的身份仍归原接受结果。

用户保存并重开后，文档 SHALL 恢复已保存的稳定实体及资产引用、层级与本地变换、实例覆盖、灯参数、主 View 导航姿态和支持的已保存渲染请求。实际生效的渲染配置 SHALL 由新文档的准备和接受结果确定。选择、编辑历史、活动手势、图像回执和依附旧文档的异步资格 SHALL 按各自寿命退役。独立的本机工作区布局 SHALL 仍可使用。

#### Scenario: Edit and replay a lit scene opened from the workspace
- **WHEN** 用户打开有可区分静态实例和灯的文档，导航至可用的受光视口，在面板提交实例材质和灯参数，并用 Gizmo 提交变换，随后撤销并重做该变换
- **THEN** 后续接受的画面与编辑后的姿态、材质和灯状态相符。一次完成的拖动在历史中可作为一次操作重放，未编辑实例的同源状态保持原值

#### Scenario: Use accepted render settings and consume their asynchronous outputs
- **WHEN** 用户在同一文档切换受支持的渲染路径和效果，随后在匹配的受光视口点击可选实体，并从工作区发出有效截图请求
- **THEN** 当前实际画面、设置回执和对应来源可辨认。完成的拾取只应用到其有效选择意图，完成的截图文件与其冻结来源和原请求相符。等待拾取或截图期间，仍有资格的工作区操作继续推进

#### Scenario: Restore the saved edits as a new document lifetime
- **WHEN** 用户另存该编辑版本，等待匹配的保存成功，关闭场景并通过工作区打开保存后的文件
- **THEN** 新文档恢复保存的实体、覆盖、灯和主 View 请求，重新取得匹配的可用场景画面。旧选择、历史和过期的拾取或主 View 截图结果无法作用于新文档。原场景和模型来源仍可独立打开

### Requirement: Replace the active project only after the document decision succeeds

更换项目 SHALL 与文档操作串行。未保存时向用户提供保存后继续、放弃和取消。决定只对原项目、活动文档、当前 Scene 与主 View 的持久化版本以及所选目标有效。放弃只授权尝试切换。保存后继续 SHALL 按原项目处理 Save 或 Save As，仅在对应操作成功且保存版本仍为当前版本时继续。保存期间允许编辑，已有文件的替换和取消仍遵守原提交边界。

在目标根及新文档就绪且决定仍有效时，工作区 SHALL 一起切换根、资产来源和活动文档，交付新身份的空白未命名文档、默认主 View 文档请求、空选择和空历史。切换本身不写场景。在此之前的失败或取消 SHALL 保留原项目、文档、主 View、路径、保存状态、选择及历史，已独立完成的保存按真实结果生效。失效决定或迟到回执不得发起第二次切换或批准退出。

#### Scenario: Discard only for a valid replacement

- **WHEN** 未保存的甲项目先取消切换，再选择放弃后遇到乙项目不可用，最后重新确认并成功切换
- **THEN** 前两次均能在甲继续编辑和撤销，原修改未被清除。仅最后一次发布乙的空文档，甲的历史和选择不再可用，原文件未被改写

#### Scenario: Save in the original project before switching

- **WHEN** 未命名文档选择保存后切换，两个项目均有同名场景目录。用户先取消或遇到保存失败，随后成功保存且期间没有更新
- **THEN** 首次保留原项目和未保存状态。随后仅在原项目写入所选场景，成功才继续，目标项目没有收到该次保存或原文档路径

#### Scenario: Keep newer edits or a successful save when continuation fails

- **WHEN** 保存后继续期间又有持久化编辑，或版本未变但保存成功后目标项目失效
- **THEN** 两次均保留原项目和实际成功的保存路径、快照及保存结果，说明未能继续的原因。当前内容仍有差异时显示未保存。即使已改回快照内容，原切换决定仍失效，须重新发起

#### Scenario: Serialize project selection with pending file work

- **WHEN** 已有打开、保存、取消收尾或窗口关闭确认，用户又触发项目选择或最近项目
- **THEN** 冲突操作不会并行替换文档，入口说明占用原因。原文件操作按自身结果结算，过期的激活不能在空闲后自动执行

#### Scenario: Reissue a project switch after restoring the saved content

- **WHEN** 在甲项目选择先保存再切至乙，写入中修改主 View 又撤销，成功回执到达后重新选择乙
- **THEN** 保存只在甲生效。原决定不切换，当前内容无星号，仍能撤销和重做。新请求在目标仍有效时无需重复保存，切换后以乙的空白文档为独立基线

### Requirement: Keep scene references and file replacement inside the active project

场景操作 SHALL 仅使用其确认的项目，保持 v1 的 `Assets/…` 相对引用和各类文件允许目录。场景正文不保存项目绝对根、程序位置或个人记录。只读项目 SHALL 支持合法打开和会话内编辑，写入失败不得转移到其他位置。场景目标或依赖在实际访问时越界、请求失效或保存失败均不得冒充成功。

#### Scenario: Save a derived scene in the chosen project only

- **WHEN** 两个可写项目有不同的同名场景与模型依赖，用户在选定的项目打开、编辑、另存并重新打开
- **THEN** 仅该根下的目标文件变化，文档保留相对引用与该项目的实际源版本，重开恢复同一来源，另一项目及原始素材不变

#### Scenario: Reject an unwritable or redirected destination

- **WHEN** 用户向实际不可写的目标保存，或另存的父目录或目标经链接重定向到允许范围外
- **THEN** 在原项目报告目标与原因，原文件、活动路径、未保存状态及固定内容仍然有效，范围外不产生临时文件或成品

### Requirement: Keep model source validity separate from the scene savepoint after refresh

模型刷新、查看、取消和保留旧版 SHALL 不修改活动文档的持久化内容或保存点。即使当前内容与保存点相同，固定模型与实际来源不符或无法核验时，Save 与 Save As 仍须拒绝写出对应快照，说明受影响模型、源 scene 及原因并提供恢复入口。保留旧版只在会话内维持旧引用，不把旧模型写回来源、复制进场景或赋予下次打开资格。

普通采用、确认重建及其 Undo、Redo 后，工作区 SHALL 按当时实际固定的 v1 引用与其他创作值重新判断未保存状态。仅排版变化引起的不同 `sourceVersion` 同样参与比较。每次保存须独立核验所捕获的固定来源和实际依赖。已观察到的冲突不能永久禁止重试，先前的通过也不能替代本次核验。成功只确认该次捕获的内容，失败不推进保存点、不改变活动路径、既有目标或最近记录。

#### Scenario: Keep an old model even when the scene is unmodified

- **WHEN** 已保存的作品仍固定旧版，用户仅改变模型 JSON 空白并刷新，选择保留，再分别尝试保存和另存
- **THEN** 无其他编辑时仍无星号。磁盘源仍不匹配时两次写入都被拒绝，已有目标保持原字节，不产生新作品。可定位原模型并重新处理，直接重开旧文件仍须通过原来源检查

#### Scenario: Restore the original source or explicitly adopt the new one

- **WHEN** 在保留后恢复完全匹配的原始文件和依赖并重试。另在新版来源有效时分别完成兼容采用或明确重建，再保存并冷重开
- **THEN** 恢复原输入可消除该来源障碍，不要求先换绑。采用或重建后相对旧保存点有修改。成功文件记录实际生效的组、源版本、稳定引用及仍适用的覆盖，冷重开还原这些内容，无须新增 v1 字段

#### Scenario: Recheck the endpoint after undo and redo

- **WHEN** 从已保存的旧组采用或重建至新版，在另存前撤销，磁盘仍为新版。随后重做、保存，再撤销和重做
- **THEN** 首次撤销恢复旧内容且无其他修改时无星号，保存旧端仍因源不符受阻。重做后可保存新版。成功后再撤销显示修改，重做至新版清除星号。各次历史移动不改磁盘，不复活过期的覆盖或关闭决定

#### Scenario: Check the snapshot when the source or binding changes again

- **WHEN** 采用后到保存核验前依赖再次改变，或一次旧绑定的保存已成功提交但回执到达前活动组已换绑
- **THEN** 前者不能沿用采用时的检查，拒绝失配写入。后者只确认已经提交的旧快照和路径，当前内容与它不同仍显示未保存，不批准过期的跟进动作

### Requirement: Persist the main View ordinary shadow request in scene v1

v1 的 `mainView.requested.shadows` SHALL 为可省略对象。缺少整个对象时，主 View SHALL 恢复下表全部缺省值，与上个文档、设备和接触档位无关。对象存在时 SHALL 恰好包含以下八个字段。

| 字段 | 合法 JSON 值 | 缺省 |
|---|---|---|
| `enabled` | 布尔 | `false` |
| `filter` | 字符串 `hard` 或 `pcf` | `hard` |
| `edge` | 整数 256、512 或 1024，单位为 texel | 1024 |
| `shadowDistanceMeters` | 有限正数，单位为米 | 50 |
| `directionalCascades` | 整数 1 至 4 | 4 |
| `splitLambda` | 有限数，范围 `[0, 1]` | 0.5 |
| `transitionFraction` | 有限数，范围 `[0, 0.25]` | 0.05 |
| `byteBudget` | 整数 4194304、8388608、16777216 或 33554432，单位为字节 | 33554432 |

Save 和 Save As SHALL 在八项均为缺省时省略整个对象，否则写全捕获时的合法请求。关闭时也保留其它非缺省值。平级的 `contactShadows` SHALL 独立沿用原有档位和省略规则。文档不记录设备上限、实际分配、灯组诊断、帧票据或离屏请求。旧 v1 读取器仍按其未知字段规则拒绝含 `shadows` 的文件。

普通阴影编辑 SHALL 遵守主 View 请求的编辑许可、历史、内容保存点及异步版本合同。打开 SHALL 整体校验并安装场景与请求。显式 `null`、错误类型、缺项、未知或重复键、非法档位、越界或不可表示的数值 SHALL 使候选失败并给出文件及相关字段或键的原因。取消或安装失败时原文档、请求、预览、路径、历史与保存点保持有效。

#### Scenario: Restore independent shadow requests and previous v1 defaults

- **WHEN** 在使用 PCF 512 的文档后打开仅含 High 接触档位的旧 v1，保存副本，再打开两项均缺省的旧文件
- **THEN** 第一次普通阴影按完整缺省关闭，High 保留，副本省略 `shadows`。第二次两种阴影均关闭。旧文件的环境与其它请求按原合同恢复，打开本身不改写文件

#### Scenario: Save a disabled or not yet effective configuration

- **WHEN** 主 View 使用非缺省距离、级数、分割与过渡，选择 PCF 512、8 MiB 和 High，在普通阴影关闭时另存，再开启并在新受光结果尚未确认时保存另一副本，分别在新进程重开
- **THEN** 两份文件都恢复完整八项与 High，只有开关不同。相机、路径、环境、曝光和调色各自保持保存值。诊断选择和最近的有效质量没有写入任一份文件

#### Scenario: Reject a malformed replacement without leaving the current diagnostic

- **WHEN** 当前作品正在查看阴影诊断，尝试打开 `shadows` 为 `null`、缺少 `filter`、含未知键、重复键、非法边长、非正距离、越界过渡或无效预算的各份候选，另一次在安装前取消
- **THEN** 每个非法候选整体拒绝，即使普通阴影关闭也能定位问题。取消和拒绝均保留原作品及其诊断、选择、历史与保存点，没有局部应用另一份接触请求

#### Scenario: Keep a newer edit independent of the captured save

- **WHEN** 保存后继续关闭的操作已捕获 PCF 512，写入期间改为 1024，待写入成功后撤销再重做
- **THEN** 磁盘和新基线对应 512。当前 1024 仍标为未保存，旧关闭不执行。撤销回 512 消除星号，重做恢复星号，两次都不复活旧决定。只查看级联或灯面不产生历史或修改标记
