## ADDED Requirements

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
- **THEN** 两次均保留原项目和实际成功的保存路径、快照及保存结果，说明未能继续的原因。有新编辑时仍显示未保存，必须重新确认

#### Scenario: Serialize project selection with pending file work

- **WHEN** 已有打开、保存、取消收尾或窗口关闭确认，用户又触发项目选择或最近项目
- **THEN** 冲突操作不会并行替换文档，入口说明占用原因。原文件操作按自身结果结算，过期的激活不能在空闲后自动执行

### Requirement: Keep scene references and file replacement inside the active project

场景操作 SHALL 仅使用其确认的项目，保持 v1 的 `Assets/…` 相对引用和各类文件允许目录。场景正文不保存项目绝对根、程序位置或个人记录。只读项目 SHALL 支持合法打开和会话内编辑，写入失败不得转移到其他位置。场景目标或依赖在实际访问时越界、请求失效或保存失败均不得冒充成功。

#### Scenario: Save a derived scene in the chosen project only

- **WHEN** 两个可写项目有不同的同名场景与模型依赖，用户在选定的项目打开、编辑、另存并重新打开
- **THEN** 仅该根下的目标文件变化，文档保留相对引用与该项目的实际源版本，重开恢复同一来源，另一项目及原始素材不变

#### Scenario: Reject an unwritable or redirected destination

- **WHEN** 用户向实际不可写的目标保存，或另存的父目录或目标经链接重定向到允许范围外
- **THEN** 在原项目报告目标与原因，原文件、活动路径、未保存状态及固定内容仍然有效，范围外不产生临时文件或成品
