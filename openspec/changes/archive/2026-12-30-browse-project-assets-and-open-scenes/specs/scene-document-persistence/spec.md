# Spec Delta

## MODIFIED Requirements

### Requirement: Operate scene documents from the product workspace

正式工作区 SHALL 提供 New、Open、Save、Save As 和 Close Scene。当活动文档尚无路径时，Save SHALL 要求输入 Save As 目标。已有路径时，Save SHALL 使用已确认的当前路径。Open SHALL 接收在当前项目目录中选定的场景。Open 和 Save As SHALL 继续接收 UTF-8 项目相对的 `Assets/Scenes/*.scene.json` 路径，使用现有文档边界校验。工作区 SHALL 显示当前路径或未命名状态、未保存状态、实际文件操作进度、可用的取消动作和拒绝原因。保存中 SHALL 继续允许场景及主 View 编辑，打开期间 SHALL 遵循文档冻结及候选发布合同。

从目录打开场景时，工作区 SHALL 保留选定的项目身份和未经截短的原始项目相对路径。场景选择、显式输入和当前项目的最近场景共用同一打开流程。已选定的目标与保存路径分别保留，确认或保存期间不得按当前行号、显示文字或新选择重新取目标。目录项不能替代对实际根、场景文件、正文和依赖的核验。失败 SHALL 标明本次目标及原因，成功发布后才更新活动场景路径和对应的最近场景。已独立完成的保存按实际结果生效。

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

#### Scenario: Keep the chosen target through a save decision

- **WHEN** 用户从未命名且有修改的文档打开子目录中的场景，目录中还有同名文件。选择保存后继续，另填一个保存目标，等待期间目录因刷新而重排
- **THEN** 只向原项目中明确指定的保存目标写入。保存成功且版本仍匹配后只尝试所选场景。取消、保存失败或其间又编辑时不继续，已完成的保存仍反映在路径和保存状态中

#### Scenario: Refuse a stale or invalid catalog target without losing the current scene

- **WHEN** 已列出的场景在实际打开前丢失、路径改指范围外、正文损坏或缺少依赖，用户已选择放弃修改或刚完成独立保存
- **THEN** 打开失败且目标和原因可查。旧文档、选择、主 View、历史及真实保存结果保留，未成功打开的场景不登记为最近场景，未误开同名文件。修复后可重新选择并打开

#### Scenario: Preserve typed paths and recent scenes alongside the catalog

- **WHEN** 用户分别经目录、手输或粘贴相对路径、当前项目最近场景打开同一文件，再尝试越界路径或切换项目后的旧目标
- **THEN** 三个合法请求恢复相同内容并使用相同的确认、取消和进度反馈。切换路径输入与目录选择时只提交当前明确确认的目标。越界路径或旧项目请求不替换活动文档
