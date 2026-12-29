## ADDED Requirements

### Requirement: Choose and identify the active project in the workspace

可见交互工作区 SHALL 提供 `File > Open Project` 目录选择入口。用户可选含 `Assets` 的项目或直接选中其 `Assets`，无需键入路径。工作区 SHALL 能查看当前实际项目根的完整路径，与待选目标、场景相对路径及错误信息明确区分。含空格和中文的合法路径使用原值，显示缩略或缺字退路不得改变选择结果。

选择操作 SHALL 遵守模态、输入归属和文件操作互斥规则。取消选择、选择同一已确认项目或候选被拒不得重置当前文档。失败时用户能看到原因并重试。完成、失焦或取消后，选择器中的输入不得触发底层快捷键、拾取或拖动。切换成功 SHALL 保留窗口、后端与用户停靠布局。

#### Scenario: Select the Assets folder and recognize the resulting project

- **WHEN** 用户从菜单直接选择另一项目的 `Assets`，两项目末级目录同名，父路径包含空格、中文或较长的共同前缀
- **THEN** 界面能完整辨认实际生效的父目录。根与该项目的空文档一起出现。再次选择同一项目本身保留当前文档、选择和历史

#### Scenario: Cancel or reject a folder choice without leaking input

- **WHEN** 用户在原文档有选择和未保存修改时取消目录选择，随后选择无效目录，再次打开选择器
- **THEN** 原项目和编辑状态仍可用，未产生文件写入、意外命令或视口点击。无效选择有可区分的原因，重试不需要重启

### Requirement: Reopen recent projects and their own recent scenes

工作区 SHALL 为当前用户保留有界的最近项目及各项目的最近场景入口，跨进程可用。项目只在成功进入后登记，场景只在该项目实际打开或成功保存后登记。最近项目须经同一项目切换确认，最近场景只从其所属的当前项目按现有打开流程恢复，使用同一未保存保护和资产校验。记录不得成为自动启动或缺文件时的替代来源。

用户 SHALL 能移除失效的记录而不删除项目或场景。记录不可读、损坏或不可写时 SHALL 保留既有项目与文档结果，提供可辨的提示或空列表，不以项目、程序或当前目录代写个人设置。记录读写独立于停靠布局和截图，浏览缓存不得写入素材目录。

#### Scenario: Reopen two projects containing the same scene name

- **WHEN** 用户在甲、乙分别打开同一相对路径下的不同场景，重启后先从最近项目进入甲，再从甲的最近场景进入作品
- **THEN** 冷启动仍按显式或默认根开始。进入甲时先显示空文档，场景入口只展示甲的记录，重开后内容和来源均属于甲。乙的同名记录仍归乙

#### Scenario: Remove a stale shortcut and keep editing with unavailable settings

- **WHEN** 记录中的目录或场景失效，用户尝试重开并移除该项。另一次会话中个人记录损坏或写入失败
- **THEN** 失效项有可定位的失败原因，可单独移除，其他文件和活动文档不受影响。记录故障不阻止正常选项目、打开或保存，不撤销已成功的操作
