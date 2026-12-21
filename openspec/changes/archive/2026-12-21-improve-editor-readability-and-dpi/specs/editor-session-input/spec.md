# Spec Delta

## ADDED Requirements

### Requirement: Keep editor controls readable across panel widths

编辑器 SHALL 用中性深灰背景、较亮的面板、分组间距和清楚的字重或明度区分标题、正文、辅助值与禁用内容。青色突出焦点和可交互状态，橙色留给视口选择。键盘焦点、悬停、选中与不可用状态 SHALL 可分辨，警告和错误 SHALL 同时有文字及形状提示。常用操作无需悬停即可发现。

#### Scenario: Adjust a light from the default workspace

- **WHEN** 用户在 1280×720 或有足够空间的最大化窗口打开参考场景，选灯、调整照度、切换 Inspector 与 View Settings，再打开菜单和诊断
- **THEN** 无需拖动面板即可看见视口变化，能辨认当前分组、字段、数值、单位和操作入口。用键盘移动焦点及用鼠标悬停时可辨认各自目标，禁用动作不会被激活

#### Scenario: Read and scroll a narrow panel

- **WHEN** 用户收窄属性栏和底区，在长名称、路径、多轴字段、错误说明和长列表间滚动，再把窗口缩小和恢复
- **THEN** 说明和放不下的操作可折行或分行，输入框及等高列表可滚动或查看完整内容，标签、值和相邻点击区互不遮挡。滚动只作用于有资格的区域，末项可达，小窗口仍能打开场景和恢复视口

### Requirement: Preserve text and focus in existing editor controls

编辑器 SHALL 保持英文界面，已有输入框和过滤框在窄栏及不同缩放下 SHALL 能看清当前编辑位置和匹配结果。显示省略、缺字退路和标签格式 SHALL NOT 改写原始 UTF-8 数据、选择身份或提交的路径。文本、模态和工作区动作保持单次消费。

#### Scenario: Filter similar English paths and messages

- **WHEN** 用户在 Assets 中按英文片段过滤仅后缀不同的模型路径，在 Log 中过滤相应消息，再清空查询
- **THEN** 可辨认当前输入与匹配项的差异，并能查看完整内容。类型或级别限制仍生效，清空后可恢复列表，过滤本身不编辑场景或切换实体选择

#### Scenario: Edit a path without triggering another action

- **WHEN** 用户在文件框输入、粘贴或修正含空格和数字的英文路径，使用编辑键、取消或切换焦点，随后明确另存并重开场景
- **THEN** 光标与可见文字位置一致，按键不会误删实体或触发其它工作区动作，文件操作使用经原有规则校验的原文，原有实体名称和引用能正确恢复

### Requirement: Match workspace scale to current interaction geometry

可渲染主窗口的文字、间距、行高和交互区域 SHALL 随当前内容缩放一起调整。命中使用本轮逻辑坐标，裁剪按独立的帧缓冲比例换算。跨屏、暂停恢复及反复缩放 SHALL NOT 累积放大、重置个人停靠或把旧图映射用于新点击。

#### Scenario: Move between two display scales and return

- **WHEN** 同一窗口从 100% 移至 150% 再移回，用户在各屏点选菜单、相邻列表行、输入框和视口内目标
- **THEN** 字号和控件随屏变化，焦点、插入点、裁剪边缘和可见目标的命中一致，回到相同尺寸和缩放时无累积漂移。菜单覆盖、留边和未匹配的新布局不透传拾取

#### Scenario: Resume with changed framebuffer metrics

- **WHEN** 窗口最小化后在不同缩放下恢复，或帧缓冲比例变化而内容缩放未变
- **THEN** 首个有效界面按新度量布局并裁剪，仅像素比例变化不再次放大逻辑字号或偏移鼠标，已有选择和可用自定义停靠保留
