# Spec Delta

## ADDED Requirements

### Requirement: Name a scene in an existing project directory

在未命名文档上使用 `File > Save Scene`、Ctrl+S 或未保存提示中的保存，以及对任一文档使用 `File > Save Scene As`、Ctrl+Shift+S，工作区 SHALL 提供同一命名方式。用户可在当前项目 `Assets/Scenes` 及其已观察到的合法子目录中选择已有目录，包括空目录，只填作品名即可。即使 Assets 收起或筛选其它类型，仍可选目录。已有路径的普通保存 SHALL 直接使用该路径。

工作区 SHALL 在确认前展示实际项目根与完整目标路径。作品名是单个非空文件名。名称框缺少 `.scene.json` 时自动补全一次，已有规范后缀时保留，仅后缀大小写不符时提示修正，反复预览和重试不得重复追加。空主名、路径分隔符、非法组件或不能原样提交的名称 SHALL 明确拒绝。工作区 SHALL 保留手输或粘贴完整 UTF-8 项目相对路径的入口，按既有场景路径规则校验。两种输入方式只提交当前明确确认的目标。

目录正在加载、缺失、不可读或枚举不完整时 SHALL 能辨认状态并重试。刷新不得将原选择改投同名目录或上级目录。缺少目录不得自动创建或改写到其它位置。只浏览或取消不改变文档、历史、最近记录及 Assets 的浏览位置。

#### Scenario: Save a new work by name and update it in place

- **WHEN** 用户收起 Assets 后首次按 Ctrl+S，选中空子目录，输入 `布光 01` 并按 Enter，成功后再编辑并按 Ctrl+S
- **THEN** 首次确认前可核对所选项目下该目录的 `布光 01.scene.json`，无需手输目录或后缀。第二次原位更新同一文件，不再要求命名或确认另存覆盖。重开恢复第二次保存的编辑

#### Scenario: Keep the exact target across naming modes

- **WHEN** 用户分别通过菜单和 Ctrl+Shift+S 另存，在同名子目录间切换，输入 `Lamp ### 2.scene.json`，再切换到完整项目相对路径方式并确认另一合法目标
- **THEN** 两入口能核对相同的完整预览，特殊字符不改变文件名，已有后缀不重复。只有最终所选方式对应的目标收到保存，不误写同名目录或原文档

#### Scenario: Handle missing or incomplete directory choices

- **WHEN** 场景目录缺失、不可读取、结果截断或选中后刷新发现目录已经消失
- **THEN** 用户能看到原因或范围，可刷新、改选或显式输入合法路径。未确认其它目标前不改投、不建目录。取消后仍能在原浏览上下文继续工作

### Requirement: Correct a failed scene save in the original draft

命名步骤 SHALL 支持明确的保存按钮和输入完成后的 Enter。一次激活最多提交当前步骤一次。与文本组合、重复按键、失焦或弹层切换有关的输入不得批准后续覆盖、放弃修改、触发底层快捷键或操作视口。发现已有目标时 SHALL 显示完整目标并提供独立的覆盖确认、返回改名和取消途径。

输入或准入被拒时 SHALL 在原处显示原因并保留目录、名称或路径原文。受理后 SHALL 允许继续编辑、查看进度并在可取消时取消原操作。若写入失败且项目与文档仍匹配，工作区 SHALL 让用户在原命名步骤直接修改原草稿，看到对应目标、原因及待继续的动作，无须重新操作原入口或重填。普通保存失败时可重试或改为另存。重试须重新确认当前有效决定，过期回执不得抢占其它输入或恢复旧授权。

#### Scenario: Correct invalid input without losing the selected folder

- **WHEN** 用户在场景子目录先提交空名称、仅 `.scene.json` 或含路径分隔符的作品名，随后在同一位置修正名称并确认
- **THEN** 错误可见，所选目录和原输入仍可编辑，原文件、路径和修改状态不变。修正后只保存一次且后缀正确

#### Scenario: Return to the same draft after a write failure

- **WHEN** 另存已受理后遇到拒写或依赖丢失，用户在等待中继续编辑，修复条件或改选可用目标后重试
- **THEN** 工作区区分当前文件和失败目标，保留完整草稿和新编辑。用户能直接修正并重新确认，成功文件包含重试时捕获的内容。旧失败通知不能覆盖新结果

#### Scenario: Do not carry an activation into a destructive choice

- **WHEN** 用户按住 Enter 提交同名作品、双击提交按钮，或在确认期间失焦、换版再恢复
- **THEN** 原输入不能触发覆盖或放弃。返回改名保留原文，取消不写入。必须重新作出对应当前目标的决定，操作不穿透到工作区
