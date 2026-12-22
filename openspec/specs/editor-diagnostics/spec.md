# editor-diagnostics Specification

## Purpose

使编辑者在工作区定位场景、视口与提交所对应的实际渲染成本、资源压力和降级原因。诊断面板消费有界只读事实，并按实际可见需求刷新展示。

## Requirements

### Requirement: Inspect diagnostics in dockable panels

编辑器 SHALL 在主工作区通过 View 菜单提供可停靠的 Frame Statistics、Log、Render Graph 和 Resources。它们 SHALL 通过现有会话管理显隐和停靠身份。诊断显隐、过滤、历史曲线和资源预览选择 SHALL 属于工作区展示状态。新会话 SHALL 使用对应面板的缺省显隐。面板 SHALL 通过快照及已有命令入口消费领域状态。

#### Scenario: Reopen diagnostics in the current workspace
- **WHEN** 用户将诊断面板停靠到工作区后关闭，再从 View 菜单重新打开，并在期间切换活动文档
- **THEN** 面板沿同一逻辑身份继续布局，按当前文档更新可用事实及占位，显隐与过滤操作只更新会话展示状态

### Requirement: Explain current work and pressure from owner snapshots

Frame Statistics SHALL 分别显示 CPU 工作与阶段、FrameSlot 背压、事件等待、PresentWait、整图 GPU 采样状态及最近可用区间。整图原生 Draw、Dispatch、绑定、上传次数及字节、barrier 和实际资源创建 SHALL 按其采样范围显示。共享提取、实际绘制批次和记录、View 裁剪、材质路由及 Froxel 工作 SHALL 按各自单位及范围显示。Froxel 退路的灯行遍历量 SHALL 标示为单次查询的工作量，布局早退时按未知显示。整图、各 View 和当前准备各自显示来源和可用的票据。

Render Graph SHALL 显示当前准入结果、最近编译摘要和可用的图明细。Resources SHALL 显示各 owner 的容量、使用量、高水位与压力结果，覆盖 FrameArena 与绘制临时工作集、上传池、图池、几何页、材质及绑定缓存、纹理与环境驻留、Shader/PSO 准备缓存，以及诊断缩略图、读回与查询的实际容量。逻辑字节、驻留估计、Native 分配次数和实际传输各自标明单位与口径。带历史身份的已接受结果 SHALL 可与当前失败、顺延和安全 UI 区分。

#### Scenario: Explain fallback alongside a previously accepted scene frame
- **WHEN** 带 ForwardExtension 和 Froxel 溢出的正常场景已有接受记录，后继候选因图存储压力只接受安全 UI，GPU 计时随后就绪
- **THEN** 面板分别定位当前图压力与安全图、原正常场景与其各项计数、当前 Froxel 规划以及该 GPU 区间的原票据，逻辑容量和实际操作使用各自单位

### Requirement: Identify requested and effective settings at their subjects

Inspector SHALL 标识所选实例和 Primitive 使用的固定资产版本、材质及纹理请求、实际参绘角色或跳过原因。选中灯 SHALL 显示原有物理编辑字段和单位，以及当前 View 的可见灯准备、阴影准入或退路及其原因。View Settings SHALL 显示请求的导航或场景相机、实际接受投影和曝光、路径、AA、阴影与各效果所请求和实际采用的配置。各项 SHALL 按对应的 Scene、目标、View 及所需版本关联状态。匹配接受时 SHALL 显示实际值与票据。未就绪、拒绝、不可用及当前采用的退路 SHALL 可区分。历史结果在仍可提供时 SHALL 标注其原目标和票据。字段编辑 SHALL 继续遵循现有冻结、验证和 Undo/Redo 事务。

#### Scenario: Inspect a pending edit and then the matching output
- **WHEN** 用户编辑材质纹理、灯的阴影条件、相机或效果，新的请求尚在等待或被拒绝，而先前颜色仍可显示，随后有效请求由正常帧接受
- **THEN** 面板在各自目标位置显示当前请求与实际状态，先前颜色、光源计划或镜头曝光仍可按原身份辨认。匹配的实际配置仅随其接受票据确认，选择或文档已经换代的结果只可作为有来源的历史事实

### Requirement: Bound presentation refresh by visible demand

Log SHALL 从有界诊断快照展示最近记录，支持级别和文本过滤、可见行裁剪，公开保留量、截断、淘汰和读取失败。Frame Statistics SHALL 提供有限 CPU/GPU 历史曲线，按原接受票据配对有效读数，并把缺样留作间断。日志、统计文本和图明细 SHALL 在实际可见时按有上限的频率更新，首次展开可立即请求一轮刷新。历史或图明细超过展示容量时 SHALL 标明保留边界或截断。缩略图 SHALL 按合格的可见条目及源版本复用，发送量受待办额度约束。隐藏、折叠、停靠在非活动标签或全裁剪的内容 SHALL 停止对应的昂贵复制、格式化、明细生成、缩略图准备和预览工作。普通 owner 统计与已登记 GPU 工作 SHALL 按各自协议继续发布和退休。

#### Scenario: Inspect a full diagnostic buffer and hide its consumers
- **WHEN** 新日志和帧样本持续到达，诊断历史达到容量，用户过滤记录然后折叠、关闭或切走面板标签
- **THEN** 显示可解释的保留量、丢弃与刷新状态，仅构建可见行。隐藏期间诊断展示停止请求对应的日志快照、图明细和预览，已在途工作继续按原身份回收，恢复显示后按当前事实和有界历史继续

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
