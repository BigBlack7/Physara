# Spec Delta

## ADDED Requirements

### Requirement: Choose a project scene through the shared Open Scene action

`File > Open Scene` 与 Ctrl+O SHALL 进入同一场景选择界面。即使 Assets 被隐藏、折叠或正筛选其它类型，用户仍能在当前项目中查找、选择并确认场景，不必填写路径或先展开底区。选择界面 SHALL 和 Assets 使用同一目录快照、场景范围、路径匹配和刷新结果。若 Assets 正浏览有效的场景子目录则从该处进入，否则从项目的 Scenes 开始。用户能返回场景根。取消选择不得改变原浏览上下文、文档或最近记录。

Assets 和选择界面 SHALL 允许单击选择场景、双击同一场景打开，或在已明确聚焦的场景条目上以 Enter 确认。选择界面还提供可见的 Open 操作。单击、仅有一条结果、输入搜索文字或切换显示方式不得发起打开。目录的激活只做导航，模型、纹理与环境保留各自操作。所有场景入口 SHALL 遵守 Open 的操作资格、未保存保护和反馈，一次激活最多提交一次。无资格时能查明原因。

#### Scenario: Open from the menu or keyboard with Assets unavailable on screen

- **WHEN** 用户收起底区后用 File 打开场景选择器，取消，再从模型筛选状态按 Ctrl+O。另一次从已进入的场景子目录调用这两个入口
- **THEN** 两个入口按同一规则显示当前项目的场景，提供相同的导航、搜索和刷新结果。尚无快照时会启动扫描，完成后可直接选取目标。取消不破坏原过滤、停靠或选中项

#### Scenario: Activate a scene once without typing a path

- **WHEN** 分别在列表和网格单击文件夹、双击目标场景，另在场景选择界面选中目标后按住 Enter 或点击 Open
- **THEN** 文件夹不产生文档请求。每次合格的场景激活只打开所选来源一次或进入一次未保存确认。第二次点击与按键重复均不额外提交，也不替用户批准新弹层的默认选项

#### Scenario: Preserve the available action when a scene scan is incomplete

- **WHEN** 目录尚未就绪、为空、刷新失败或被截断，用户尝试查找场景
- **THEN** 用户能区分等待、没有匹配项和不完整结果，可取消、刷新或使用原有项目相对路径入口。已列出的合法目标可重新核验，不能将旧选择或其它项目中的同名文件当作缺省目标

### Requirement: Keep browser and scene chooser input with its current owner

搜索和路径编辑、模态、活动手柄、相机捕获与文件占用 SHALL 遵守当前工作区的输入优先级与禁用规则。编辑搜索文字的 Enter 不得打开搜索结果，路径编辑只可确认其明确的路径目标。取消、失焦、隐藏、文档换代、切换项目或目标重排后，旧激活不得重放。关闭弹层的输入 SHALL NOT 穿透到底层工作区或视口。

#### Scenario: Interrupt a gesture or consume a key in text

- **WHEN** 在搜索框中按 Enter、Delete 或 Ctrl+O，取消选择器或在一次点击中途失焦，恢复后再对另一行发出新操作
- **THEN** 输入框不启动文档动作或删除实体，旧输入不触发拾取、拖动、打开或卸载。新操作仅作用于新目标

#### Scenario: Hold Open until a file operation finishes

- **WHEN** 文件槽占用期间尝试用菜单、快捷键和场景条目打开，等原操作结束后才松开。另在导航、活动手柄或未保存弹层占用时触发
- **THEN** 原工作按自身状态结束，无冲突打开或延迟激活。恢复可用后一次新的合格操作只提交一个目标
