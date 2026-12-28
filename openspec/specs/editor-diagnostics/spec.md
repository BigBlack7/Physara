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

### Requirement: Explain preview meaning and interaction at the viewport

主视口 SHALL 就地标明实际显示的模式和可用操作，区分新请求、已呈现画面、只读旧图、测试图、占位及其原因。普通受光图 SHALL 说明可见手柄和图标的优先级、几何遮挡、MASK 孔洞和 BLEND 点击穿透。透射仅在物理受光实际写入深度时可选中入口表面。无法直接点选时提供层级选择与聚焦指引。材质与阴影诊断 SHALL 明示视口不可拾取或拖动手柄，并提供可直接操作的返回物理受光入口。尚无匹配结果时也能退出诊断请求。状态变化不得使旧图看起来已经换成新模式。

图例 SHALL 对应实际显示的内容。Base Color 表示基色，World Normal 表示映射到 RGB 的世界着色法线，Material Channels 标明 R 为材质遮蔽、G 为感知粗糙度、B 为金属度，Emissive 表示线性自发光。材质诊断须说明 Unlit 沿用基色。Direct Lighting 说明直接光与自发光及线性限幅，Physical Lighting 说明物理显示和实际环境用途。阴影诊断按真实级联或局部灯类型解释。关键信息 SHALL 无需悬停或查看源码即可获得，窄窗可展开详情。

#### Scenario: Read material channels without guessing the Unlit pixels

- **WHEN** 用户在含标准材质和 Unlit 几何的场景依次切换四种材质预览，并在窄窗查看 Material Channels
- **THEN** 图例跟随实际画面，可读出三个通道与 Unlit 例外、不可拾取提示和返回动作，不把 R 解释成屏幕空间 AO

#### Scenario: Explain a shadow override and its fallback

- **WHEN** Physical Lighting 请求上叠加方向光级联或局部灯诊断，随后选中的灯失去分配而正常受光画面仍可交付
- **THEN** 诊断期间显示实际阴影类型与交互限制。回退时分别说明诊断不可用原因和已呈现的普通受光模式，交互提示随实际画面更新

### Requirement: Quantify unavailable targets for the displayed preview

主视口 SHALL 使用该画面的场景、View、实际模式及绘制范围，按原因列明未参与当前预览的对象数量。对诊断视图说明整幅不可拾取的范围和受影响数量。以本视图裁剪后进入准备的实体为对象，同一实体多槽不重复计作多个对象。全部缺席与部分源 Primitive 缺席 SHALL 可区分，分原因的槽数须标单位。不得将被视锥剔除、作者隐藏、像素遮挡、投影只覆盖 MASK 孔洞或批次合并当成模式跳过。普通 BLEND 参与颜色但点击穿透时 SHALL 与缺席分开解释。

缺席数量与原因 SHALL 在当前视口可见，不能依赖先选中缺席对象。只读旧图沿用原身份，尚未取得完整结果时 SHALL 说明未确认或受限原因，不借用上一受光票据补数。完成准备却全部跳过时仍须能查本次拒因与已知数量，保留恢复入口。预览诊断不确认该对象的正常受光角色。

#### Scenario: Explain two missing transmission targets among twelve spheres

- **WHEN** 同一画幅内十二个单槽球体都可在物理受光下绘制，其中一颗薄壁透射、一颗体积透射、一颗普通 BLEND，用户切到 Base Color 再切 Direct Lighting
- **THEN** 物理受光显示十二球。后两种模式各显示其余十球，明确两个对象因透射需要 Physical Lighting 而缺席。基色图标明十二个候选对象均不可拾取，直接光可拾取合格对象。普通 BLEND 仍显示且未计入缺席，返回物理受光后两颗透射球恢复可见且入口表面可选

#### Scenario: Separate partial support from culling and stale counts

- **WHEN** 一个实体有一个正常槽和两个仅物理受光能绘制的透射槽，同源另一实例在视锥外，切换到材质诊断后又遇到一次布局变化与旧图回退
- **THEN** 诊断图中该实体仅部分缺席，可识别受限的两个槽，视锥外实例不计。回退期间旧图统计属于旧画面，新的模式与布局需等匹配结果

#### Scenario: Return from a preview with no eligible draws

- **WHEN** 只有活动透射几何的场景切到不支持透射的材质模式，准备已确认所有候选均被跳过
- **THEN** 显示本次已知缺席数量、透射条件和不可交付原因，旧色或占位不假装已显示诊断图。用户可直接请求返回物理受光

### Requirement: Explain settings against the image they produced

World、Shot 和 Render SHALL 分清当前合法请求、准备或拒绝原因、视口所示图像和最近接受的对应结果。World 说明环境源、标定与实际照明和天空用途。Shot 说明当前请求的相机、投影、镜头与曝光及已接受的相机和曝光。Render SHALL 标明当前取景来源，按路径与质量、阴影、屏幕效果、成像分组，保留六种基础预览与三条路径、渲染比例、色散质量、普通阴影和诊断、接触阴影、AO、SSR、雾、景深、Bloom、AA 和调色。各项可查请求、有效值及差异原因，保留已有工作量、限制和来源说明。

声明画面配置 SHALL 依据对应 View 真正采样的输出。尚待接受的候选、正常交付、只读旧图、诊断、测试图和占位 SHALL 可区分。最近接受值须带原场景、目标及票据等必要身份，尚无对应记录时明示未确认。旁路、退路、准备或另一 View 的成功 SHALL NOT 覆盖请求、创建历史或代替匹配确认。

#### Scenario: Follow a camera and environment edit through an old image

- **WHEN** 参考场景正常显示后，用户依次将方向灯从 96 lux 改为 48 lux、曝光补偿从 0 改为 +2 EV、只关天空。其间新候选等待或失败，视口沿用旧色，随后接受新图
- **THEN** 三处分别说明真实灯值、曝光、环境用途，灯名不随数值重写。请求与旧画面的原曝光、天空和票据可分辨。新图确认后照明仍用环境，天空已停用。逐次撤销和重做只恢复对应字段

#### Scenario: Compare requested effects with a diagnostic and a fallback

- **WHEN** 有效路径仍为 Forward 时主 View 请求另一条路径，保有 AA 和非中性调色，切入材质或阴影诊断再返回物理受光
- **THEN** Render 保留路径请求与准备原因。旧路径交付只确认其实际配置。诊断时可读出真实模式、AA None 和调色旁路。恢复后按匹配受光输出票据显示实际路径、AA、调色、显示配置及渲染和输出尺寸

### Requirement: Explain ordinary and contact shadows for each light

Render 的阴影区 SHALL 允许逐灯查看名称、可辨身份、灯型、当前可见准备、所需级联或面、获准的逻辑层及缺席原因。普通阴影开关、过滤、请求与计划边长、每 View 请求及有效预算、已用层跨度和逻辑字节可对照。未获整组时 SHALL 说明该灯的需求与具体限制，能区分预算、设备、非主方向光、无覆盖、隐藏或裁剪、禁用及尚无匹配准备。Object 的选灯说明 SHALL 与对应记录一致。可查实际受光使用的层和票据，不能由计划或单灯诊断推定。

接触阴影 SHALL 将 Off、Low、High 请求与是否有可用普通阴影主方向光组、有效不透明受光消费者及屏幕输入联系起来。只将已接受的追踪工作归给匹配的主方向光，指明灯、档位、步数上限、工作量及票据。关闭、退回中性、未确认和有效追踪可区分。普通阴影的会话设置与可保存的接触请求须可辨，切换任一项不得代改另一项。

#### Scenario: Identify the rejected group and recover all six faces

- **WHEN** 参考三灯都有覆盖、方向光四级、设备允许 16 层，开启普通阴影并固定 32 MiB，先取 1024 再改 PCF 512
- **THEN** 在 1024 下可查方向光四层、聚光一层、仅余三层容不下点光六面，点光仍贡献直接光。512 下三组共十一层，逐面可查。已接受的受光结果分别对应实际过滤、层与票据，切换诊断不改变普通阴影预算或层级中的选择

#### Scenario: See contact eligibility before and after switching ordinary shadows

- **WHEN** High 接触请求已保存而普通阴影关闭，在有完整不透明受光输入和可用容量的参考场景启用 PCF 512，确认追踪后查看点光诊断，再回到普通受光并关掉普通阴影
- **THEN** 起初可见缺少主方向光组的原因与开启位置。正常追踪后只有主方向光标为 High、上限 16 步。局部灯和诊断不继承接触结果，诊断期间仍能查原受光票据。关闭普通阴影后请求保留，新普通帧确认中性和原因

#### Scenario: Keep a diagnostic rejection separate from ordinary lighting

- **WHEN** 请求点光诊断时该灯超预算，随后为它恢复整组，再隐藏或删除该灯并用同名灯替代
- **THEN** 无组时可查该灯的拒因和实际交付的基础画面。完整接受诊断后能辨认六面和诊断身份。失效后原回执不能归给替代灯，用户仍可退出诊断
