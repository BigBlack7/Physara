# Spec Delta

## MODIFIED Requirements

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

### Requirement: Operate scene documents from the product workspace

正式工作区 SHALL 提供 New、Open、Save、Save As 和 Close Scene。当活动文档尚无路径时，Save SHALL 要求输入 Save As 目标。已有路径时，Save SHALL 使用已确认的当前路径。Open SHALL 接收在当前项目目录中选定的场景。Open 和 Save As SHALL 继续接收 UTF-8 项目相对的 `Assets/Scenes/*.scene.json` 路径，使用现有文档边界校验。工作区 SHALL 显示当前路径或未命名状态、未保存状态、实际文件操作进度、可用的取消动作和拒绝原因。保存中 SHALL 继续允许场景及主 View 编辑，打开期间 SHALL 遵循文档冻结及候选发布合同。

从目录打开场景时，工作区 SHALL 保留选定的项目身份和未经截短的原始项目相对路径。场景选择、显式输入和当前项目的最近场景共用同一打开流程。已选定的目标与保存路径分别保留，确认或保存期间不得按当前行号、显示文字或新选择重新取目标。目录项不能替代对实际根、场景文件、正文和依赖的核验。失败 SHALL 标明本次目标及原因，成功发布后才更新活动场景路径和对应的最近场景。已独立完成的保存按实际结果生效。

New、Open 或 Close Scene 替换有未保存修改的文档时，工作区 SHALL 提供保存后继续、明确放弃或取消。保存后继续 SHALL 只在匹配的保存成功且该快照仍是活动文档的当前持久化版本时提交原替换请求。失败、取消、文档身份失配或保存期间有更新时 SHALL 保留当前文档，提示用户再次处理。放弃 SHALL 仅授权尝试替换已确认身份及版本的文档。首次保存或另存的路径 SHALL 在实际成功后显示为活跃路径。

Close Scene 成功时 SHALL 在编辑边界交付新身份的空、无路径、无未保存修改的文档及缺省主 View 文档请求。旧文档的选择、历史、文件诊断和未完成文档编辑 SHALL 从活动文档状态退役，工作区布局继续可用。只有单独接受的保存阶段可写场景文件。关闭场景后同一工作区 SHALL 仍可新建、打开和继续编辑。

同一保存步骤 SHALL 服务于直接保存、另存及替换文档、关闭窗口和切项目时的先保存决定。先保存时，未命名文档使用原项目中的命名流程，已命名文档用原路径。保存后继续与放弃的决定均绑定原项目、活动文档、Scene 与主 View 的持久化版本及原动作目标。选择保存或修正草稿本身不得批准后续动作。重试时 SHALL 重新确认仍有效的决定，改存目标不得改投待打开文档或待切换项目。

只有本次保存成功且授权仍匹配时，才可继续原动作一次。保存失败、获准取消、意图失效或保存中发生持久化更新时，SHALL 不执行原跟进动作，不得以迟到回执再次触发。已经独立成功的保存按实际路径和捕获版本生效，跟进受阻或失败须另报目标和原因。取消关闭保留会话，放弃仅授权尝试当前动作，切项目和退出各自遵守原有完成条件。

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
- **THEN** 取消后仍可编辑并再次请求。后一次保存成功只确认捕获版本和实际路径，新修改仍待保存。原动作不自动继续，窗口未退出，原项目、文档与历史可用

#### Scenario: Separate discard from save and window exit

- **WHEN** 放弃修改后打开无效场景或切换到已失效项目，随后分别重新请求关闭场景和关闭窗口
- **THEN** 失败的替换保留原编辑和历史，未经保存不写文件。重新决定只作用于当次动作，关闭场景可继续使用空白工作区，关闭窗口只有获得对应授权才退出
