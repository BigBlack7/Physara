# Spec Delta

## ADDED Requirements

### Requirement: Summarize current work and expose actionable details

工作区 SHALL 在不打开菜单时显示一条稳定的当前状态摘要，提供可展开的详情，说明文档、导入、截图及主视口的进度和问题。并发工作 SHALL 可分别定位。摘要优先说明当前需要处理的故障，仍可发现其余活动工作和旧图。无可靠比例时只显示真实阶段。已有路径或未命名、未保存标识、操作目标、可用的取消和失败定位 SHALL 保持可达。

#### Scenario: Follow concurrent work without losing a failure

- **WHEN** 场景保存、资源导入或截图与视口准备并行，一项失败，另一项等待或成功
- **THEN** 摘要能识别当前故障和其他工作的存在。详情分别说明操作、目标、阶段及可用原因。导入的 CPU 就绪、已实例化和视口已绘制可区分，独立成功不能清除尚未解决的故障

#### Scenario: Inspect and retry an eligible operation

- **WHEN** 用户从失败详情定位来源，复制含长路径或特殊字符的原因，修正条件后重试，或在文档更换后查看旧记录
- **THEN** 可取得该条已有的原因正文，显示省略不改变复制内容，复制失败有明确反馈。重试回到原操作并重新核对当前资格、路径与必要确认。无法重试时说明原因或恢复办法。查看、复制或旧记录不能自动写文件、重复实例化或修改新文档

#### Scenario: Keep the status reachable in constrained workspaces

- **WHEN** 收起底区、专注视口或使用窄窗口，在等待与长错误之间切换并查看详情
- **THEN** 摘要和详情入口仍可达，保留退出专注、恢复面板、选中对象及文件操作入口。长内容可查且不遮住活动控件。收起详情不会取消业务工作，隐藏的诊断明细仍遵守可见需求限制

### Requirement: Attribute frame problems and recovery to the original subject

编辑器 SHALL 区分当前请求及准备原因、当前可见的普通图像、只读旧图、测试图或占位以及有界的最近失败记录。保留的首错 SHALL 带原文档身份及当时可得的路径或未命名标识，并给出已有的阶段、目标和附加原因。缺少对应事实时 SHALL 表示未确认。恢复后的历史和已切离的文档 SHALL NOT 占用当前故障提示或授权操作。

#### Scenario: Keep retained pixels distinct from recovery

- **WHEN** 已有正常图像后主图失败，安全界面显示旧色或无可用图，后续有取消、仅界面成功或另一视图完成，最后同一目标取得匹配的正常输出
- **THEN** 最迟在下次可绘制界面可查首错。附加错误不覆盖首错。旧图、占位或无关成功不能确认新请求或恢复交互。匹配恢复后撤下该故障的活动警报，历史仍可查且注明已恢复，失败的原候选保持失败

#### Scenario: Separate a different document and later failures

- **WHEN** 文档 A 失败后打开同名或未命名文档 B，A 的迟到结果到达，B 随后出现新故障
- **THEN** 旧记录若保留仍标明原文档，切换本身不宣告 A 已恢复。B 的状态只由匹配事实更新。新故障可以独立报警并取得自己的首错，历史不随帧数无限增长

### Requirement: Present window synchronization according to backend capability

Window 中的同步设置 SHALL 区分后端支持的操作、用户请求、已确认的结果以及不可用或拒绝原因。标题的请求与确认保持独立。

#### Scenario: Read the fixed Vulkan policy before and after confirmation

- **WHEN** 使用 Vulkan 在交换链确认前、确认 FIFO 后或重建期间查看 Window，并使用键盘和鼠标尝试操作同步项
- **THEN** 明示仅支持 FIFO 且只读，没有可切换入口，不发出同步更改。未确认时不得宣称已生效或已关闭，确认后显示实际 FIFO，绝不显示虚构的交换区间。已有不支持请求的原因仍可查，标题仍可独立修改

#### Scenario: Inspect an OpenGL request that was not confirmed

- **WHEN** 用户请求 OpenGL 交换间隔 0 或 1，宿主先成功确认，后续请求读回失败、不匹配或尚无确认值
- **THEN** VSync 操作表示请求，实际区间另列最后确认值或未确认，并能查到拒因。失败不把请求冒充生效值，标题结果不受影响。再次获得匹配确认后清除对应活动错误，不用帧耗时推断同步状态
