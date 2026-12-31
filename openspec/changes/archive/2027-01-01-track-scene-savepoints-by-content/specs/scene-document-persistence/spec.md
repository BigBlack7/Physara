# Spec Delta

## ADDED Requirements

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

## MODIFIED Requirements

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
