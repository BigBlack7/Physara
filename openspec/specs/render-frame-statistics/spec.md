# render-frame-statistics Specification

## Purpose

让编辑器通过实际帧提交获得可定位的 CPU 阶段时间、渲染和原生操作计数、资源驻留数量及已就绪的 GPU 时长，供固定输入的验证和后续同口径测量使用。

## Requirements

### Requirement: Publish an immutable snapshot of accepted scene frame facts

Runtime SHALL 对实际接受的正常场景帧发布有界只读快照，标识对应的 Scene/View、图像范围、实际渲染配置和提交身份。快照 SHALL 记录 UI、场景与 View 准备、图编译和执行的 CPU 阶段时间，以及 Renderer 的绘制项、灯数、存活 Pass 数，RHI 实际发出的 Draw、Dispatch、绑定、上传（含字节）、barrier 和原生存储创建计数，和有明确归属及采样口径的驻留资源数量。嵌套 CPU 区间 SHALL 标明归属。FrameSlot 背压、事件等待、PresentWait、CPU 工作和 GPU 时长 SHALL 分别标记。正常提交中实际尝试窗口交换时 SHALL 保留该提交的已观测 PresentWait。编辑器 SHALL 直接读取快照，隐藏统计面板时 SHALL 跳过面板构建。失败、取消和安全 UI 帧 SHALL 保留已接受场景统计的身份与值。

#### Scenario: Inspect a cold reference frame and its steady successor
- **WHEN** 参考场景首次使用需上传的资源并成功出图，随后同一场景使用已驻留资源再次成功出图
- **THEN** 统计的实际 Draw 与绑定来自对应提交，首次上传与已复用资源有可解释的差异，驻留数量与其口径一致

#### Scenario: Retain the latest accepted scene statistics during recovery
- **WHEN** 已有正常场景统计，后续只有取消、无新场景输出的列表或安全 UI 被接受
- **THEN** 当前状态可辨认，最后正常场景统计仍带原身份，未把其它工作记作新场景提交

#### Scenario: Separate native dispatch and draw counts within the accepted scope
- **WHEN** 同一录制区间含实际发出的 Draw 与 Dispatch，准备过程中另有空调度及被裁剪的候选 Pass
- **THEN** 两类实际命令各按发出次数统计，空调度及被裁剪工作给该计数贡献零次，资源创建和上传保留各自口径

### Requirement: Resolve GPU timing only from an available matching submission

统计 SHALL 提供一个标明范围的正常场景图 GPU 计时指标。支持的原生设备 SHALL 通过同次录制的时间戳对取得区间，后续在合法设备上下文中轮询，只有匹配的已接受区间可用后 SHALL 发布时长和其原提交身份。等待结果、计时能力不可用或当轮因容量跳过采样 SHALL 可辨认且不提供替代数值。结果读取 SHALL 非阻塞，查询所有权和待处理数量 SHALL 有界，退出沿已有设备退休合同收拢。

正常场景整图区间 SHALL 包含该图内实际发出的截图复制。图外完成轮询、CPU 像素拷行、编码、写入和窗口交换分别属于自己的阶段。计时 SHALL 仅按本区间的 TimerQuery 可用性与提交身份交付，截图 SHALL 按自身复制的接受和完成回执交付。仅用于退休的失败区间 SHALL 无正常整图样本。

#### Scenario: Publish an asynchronous GPU interval for its own frame
- **WHEN** 同一正常场景图的提交已接受，GPU 结果先不可用而后可用，期间提交另一帧
- **THEN** Pending 时显示等待，Ready 时标明所测区间及其原提交，后续帧不借用旧区间时长

#### Scenario: Keep scene output usable when a timing sample cannot be reserved
- **WHEN** 原生计时能力不可用，或者有界计时池全部仍在用
- **THEN** 所对应的统计项标为不可用或跳过取样，正常场景继续，现有查询仍按各自提交生命周期退休

#### Scenario: Allow screenshot and timing consumption to progress independently
- **WHEN** 一笔正常场景图实际包含截图复制，其计时未就绪或因容量跳采，而截图按自身票据完成并交由 CPU 编码
- **THEN** 截图按原身份推进，GPU 样本保持真实状态。仅在相符计时可用时归到原整图区间，CPU 编码与窗口交换按各自阶段记录

### Requirement: Report incremental preparation and arena use

正常接受帧的只读统计 SHALL 带 Scene、结构及内容版本、槽、本次被接受的 View 身份和提交身份。统计 SHALL 分别报告一次共享场景准备的耗时、复用或重建事实、对象、Primitive 与灯的实际更新数量、静态编码次数及各 View 的裁剪耗时与候选规模。统计 SHALL 区分 CPU 编码、实际静态 GPU 写入、View 动态写入和总原生上传。每槽的临时载荷与图 arena SHALL 提供容量、高水位及实际扩容次数，重置游标不计扩容。

事实 SHALL 由操作发生的 owner 记录。共享工作 SHALL 按帧计一次，裁剪按 View 计，失败、取消或安全 UI SHALL 保留最后有效的正常场景快照。展示 SHALL 消费已有只读统计通道，开启统计面板不改变事实计数口径或查询等待行为。

#### Scenario: Distinguish a warm frame from a local edit across slot rotation

- **WHEN** 同一场景经过三个槽暖机，两路 View 继续使用冻结输入，随后提交一次仅影响一个源槽的材质编辑
- **THEN** 快照可从实际更新与编码计数辨认零改写的暖机后帧和局部变化，共享提取只有一项，View 裁剪各自可见，arena 的高水位和扩容事实与各槽实际使用匹配

### Requirement: Report bounded GPU residency and upload reuse

已接受场景的有界只读统计 SHALL 报告几何页的分配容量、已用、空闲和待退休字节，以及能辨别页内碎片的连续空闲范围信息。材质行和绑定 SHALL 报告条目、请求、命中与资源代，纹理/环境 SHALL 报告物理驻留容量和适用条目。RHI SHALL 从实际录制及退休记录发布映射区段容量、占用与高水位、复用或原生分配，以及真实上传次数和字节。脏范围合并后的原生写入 SHALL 按实际命令计数，Renderer 的准备需求 SHALL 保持单独口径。共享物理存储的字节 SHALL 在同一口径只计一次。

暂时容量不足、确定超限及资源准备失败 SHALL 通过当前诊断报告相应操作和可用预算。失败、取消或只接受 UI 的帧 SHALL 保留最后正常场景统计身份。Editor SHALL 通过既有只读通道展示这些计数，展示开关 SHALL 不改变资源回收、上传或 GPU 等待行为。

#### Scenario: Observe reused storage and distinguish budget pressure

- **WHEN** 场景在正常帧中首次分配页及上传区段，之后复用已完成范围，并在一轮申请中先后遇到暂时占用和确定超限
- **THEN** 接受帧的快照可区分实际新分配、范围复用和原生上传，容量及高水位可解释，当前诊断区分两种拒绝原因并保留最近有效场景快照

### Requirement: Report prepared surfaces and executed draw batches with distinct units

Runtime SHALL 在正常接受场景的既有只读快照中区分所选 View 的可绘表面数、实际几何 Pass 使用的批次数及间接记录数. 表面数在该 View 工作集内计一次, 批次与记录数随实际执行的几何 Pass 计, 并可辨认 depth 和 color 的贡献. Renderer 的实例/参数上传 SHALL 按正常计划中实际执行的写入报告次数和字节, 与静态写入和每 View 常量写入区分.

整图原生 Draw、绑定和上传 SHALL 保留原采样范围, 包括该图实际执行的 UI 等消费. 一次 MDI SHALL 只计一次原生 Draw, 它所消费的记录按实际记录数在 Renderer 侧计. 绑定 SHALL 来自实际原生状态变更, 上传 SHALL 来自实际传输. Editor 面板 SHALL 标明计数单位和所属 View 或图. 失败、取消或安全 UI SHALL 保留原正常场景快照, 统计显隐 SHALL 保持现有只读行为.

#### Scenario: Reconcile one instanced command and two commands in a batch

- **WHEN** 一个接受的 View 有多个可绘实例, 一次存活颜色 Pass 以一批包含两个间接记录的 MDI 绘制, 其中一条记录消费多个实例
- **THEN** 该 View 的表面数、批次和记录数各自可核对, 该 MDI 仅增加一次原生 Draw, 绑定及实例/参数上传按各自实际变化和发生次数记录

#### Scenario: Keep batch statistics attached to the accepted work

- **WHEN** 两路候选中有分支被裁剪, 或后续只有失败候选的前缀或安全 UI 得到提交
- **THEN** 已接受的 View/图统计只包括各自实际完成的 Pass 和上传, 后续非正常场景提交保持上一正常场景的身份及统计值

### Requirement: Report graph admission and pool operation with distinct units

Runtime SHALL 通过现有只读统计提供最近编译的有界图摘要，以及图池当前的预算和占用。摘要 SHALL 标识图代、正常或安全 UI 以及可用的提交身份，并报告声明、存活、裁剪 Pass 数，实际使用的导入和出口数，以及计划的物理槽数和逻辑字节。只有接受后才标为有效接受的提交。失败及当前准入原因 SHALL 独立可辨认，最近有效的正常场景统计保持其原身份。

池 owner SHALL 报告逻辑字节及对象数的硬上限、空闲上限、当前用量和高水位，并分别提供在录制或预留、在途、外部保留及可回收的容量。总容量 SHALL 对同一物理对象计一次。若标记重叠，口径 SHALL 明确可辨。命中、实际新建、淘汰以及因压力未准入 SHALL 按事实发生计数。图内多个逻辑资源共槽和 RHI 实际 native 创建 SHALL 有独立口径。诊断 SHALL 标明逻辑预算的单位及其适用范围。

Editor SHALL 从该有界快照显示池容量、图摘要和最近原因，保持已有隐藏时跳过面板构建的行为。快照和显示 SHALL 不修改图、持有实际资源、查询阻塞结果或改变回收和命令次序。

#### Scenario: Explain reuse and pressure without replacing the last accepted scene

- **WHEN** 代表帧暖机后再次取得兼容槽，随后尺寸或格式切换使正常候选未准入并执行了独立的安全 UI 图
- **THEN** 诊断可核对存活需求、兼容命中、新建及淘汰的实际计数，显示最近候选的容量原因和安全图身份。上一有效场景的提交、图像身份与计时仍可独立识别

### Requirement: Report Shader preparation and generation status independently of scene acceptance

Shader 与原生准备的事实 owner SHALL 提供有界只读快照，包含当前 Active 代、当前候选请求及其 Pending 或 Failed 状态、程序与变体、可用源路径和行号或实际原生诊断位置。快照 SHALL 区分声明的变体规模、实际准备需求、CPU 包与原生缓存的条目和限额、命中、实际编译或创建次数以及 CPU 编译和 context 线程准备耗时。因额度顺延、压力、失败或丢弃过期结果 SHALL 有对应原因。同一时刻的准备状态及最近一次接受的场景统计 SHALL 保有各自来源。

Editor SHALL 通过现有状态或统计面板显示这些事实及原因。显示开关 SHALL 只影响面板构建，不能触发编译、原生命令、阻塞查询或改变提交及回收次序。

#### Scenario: Show a failed candidate beside a usable active generation

- **WHEN** 一次有效旧代仍在渲染，而新候选先耗尽本轮准备额度，随后出现编译或原生准备错误
- **THEN** 诊断先显示 Pending 的预算原因，失败后显示关联请求和源位置。Active 代及最近接受场景的票据独立可辨，实际执行的编译与 Pipeline 创建分别计量

#### Scenario: Observe reload without changing work through panel visibility

- **WHEN** 在相同输入和请求顺序下显示或隐藏统计面板
- **THEN** 编译、准备额度、代的发布与接受统计来源保持同一合同。面板读取快照仅产生自己的界面构建成本

### Requirement: Report current shadow planning with logical budget units

Renderer SHALL 为每个已处理 View 提供有界的只读 CPU 规划摘要，标识所属 Scene、View、当前请求和计划版本。摘要 SHALL 报告启用状态和明确原因、请求及有效质量、已分配和未准入的灯数、规划的区域数及层跨度、逻辑字节和上限、所需内容变化及缓存复用。禁用、灯删除、尺寸无效和预算不足的当前结果 SHALL 可辨认。逻辑计划的额度和用量 SHALL 以 CPU 规划单位显示。已接受的场景快照、GPU 时长及原生分配计数 SHALL 保持各自身份和采样口径。

Editor SHALL 从现有统计通道读取摘要，显隐 SHALL 仅改变面板构建。正常帧取消或只接受安全 UI 时，当前 CPU 规划摘要仍可按自身身份辨认，最后已接受的正常场景统计仍保有原值。

#### Scenario: Show planning pressure alongside the last accepted scene

- **WHEN** 一个 View 已有接受的正常场景，之后尺寸或预算使当前 CPU 规划降级，且后续帧没有新的正常场景接受
- **THEN** 面板从摘要显示本次 View、质量与额度原因，最近接受的场景仍带原票据，显示或隐藏面板时规划与提交行为一致

### Requirement: Report accepted shadow production and consumption per view

现有统计 SHALL 报告当前 View 的请求开关、过滤、请求和有效边长、有效预算、计划准入及降级原因。各路 View 的最近正常接受记录 SHALL 带自身 Scene 和提交票据，以及实际消费的分支、过滤、有效边长、使用的组及层数、实际生产及复用的层数、阴影绘制批次与配对深度存储按描述符计算的逻辑字节。当前 CPU 计划字节、已接受图使用的存储逻辑字节、池容量及原生计数 SHALL 各自标明来源和范围。失败、取消或安全 UI SHALL 保留受影响 View 上次正常接受的统计和提交身份。整图 CPU 与 GPU 计时 SHALL 各自仍对应单次提交。

Editor SHALL 沿用只读统计及非阻塞计时。显示与隐藏面板 SHALL 只改变面板构建。GPU 时间只在匹配已接受区间有结果时发布。

#### Scenario: Reconcile planned shadow pressure and accepted shadow work

- **WHEN** 受光 View 首次接受深度并以静态输入复用，随后预算不足使一组阴影被拒绝，且继任帧只有前缀或安全 UI
- **THEN** 接受帧的实际生产、消费和复用计数可与存活 Pass 及其图提交核对。当前规划显示新原因，较早已接受统计仍带原来源。轮询中的 GPU 时长保持原计时状态与身份。

#### Scenario: Keep prior shadow work for a rejected View alongside a newer graph

- **WHEN** 主 View 与离屏 View 同时接受，下一轮离屏 View 的尺寸无效且主 View 继续接受，随后离屏 View 恢复并接受无阴影颜色
- **THEN** 失败期间可同时读取主 View 的新票据、离屏 View 的旧票据及工作量，以及本轮离屏准备的拒绝原因。离屏 View 恢复后报告自己的新票据与零消费。

### Requirement: Report froxel pressure and fallback traversal cost per view

Renderer SHALL 为显式请求 Froxel 的 View 提供有界只读摘要，关联当前 Scene、View 和准备输入。摘要 SHALL 报告网格可用状态及原因、有效索引额度、实际压入的索引条目、总 cell 数、overflow cell 数和溢出或无有效 cell 时每次退路查询遍历的完整可见局部灯行数。可见灯裁剪完成后，后续准备拒绝的结果 SHALL 保有局部灯遍历量、拒绝原因和当前输入身份。

统计面板 SHALL 通过现有只读通道显示这些事实，单位为 cell 或灯行条目。单次退路遍历量 SHALL 标为计算量，原生上传字节及 GPU 时间 SHALL 各按实际执行和提交口径报告。失败、取消或被裁剪的 View SHALL 保持该 View 最近正常接受记录的原身份。统计显示 SHALL 只产生界面构建工作。

#### Scenario: Observe a budget-limited froxel view alongside an independent view

- **WHEN** 两路 View 使用同一场景，其中一路以小预算产生 overflow，且随后只有另一 View 获得新的正常接受
- **THEN** 两路可按各自输入身份核对有效额度、压入条目、溢出格数和退路遍历量。未接受的一路仍保有最近有效的提交记录，诊断显隐不会改变准备、录制或等待行为

#### Scenario: Retain traversal cost when a culled view is rejected

- **WHEN** 同一 Froxel 请求分别在布局时早退、完成可见灯裁剪后被附件限制拒绝、以及完整准备
- **THEN** 布局早退的遍历量保持未知，已裁剪的两轮各交付当前完整可见局部灯行数，附件拒绝保有当前原因

### Requirement: Attribute opaque attachment and route workload to the accepted view

现有正常场景统计 SHALL 按所选 View、实际路径与提交票据报告主深度、GBuffer 及不透明工作色的逻辑附件字节，并公开按存活 Pass 的声明范围计算的附件相关读量和写量。逻辑附件存储以 View 中存活的纹理为单位，同一纹理的多个图版本计一次。读写量按实际使用的 Pass 和范围定口径，清楚标为逻辑指标。诊断颜色的需求可单独辨认，普通路径的统计保持同一边界。整图逻辑槽、池容量、原生分配和实际上传继续保有各自的来源与单位。

相同接受快照 SHALL 报告该 View 的可绘不透明表面数、其中按材质归为 lit `ForwardExtension` 的项数和 Unlit 项数，并能由这两个路由计数与总数得到各自的项数占比。可绘项以当前冻结工作集为准。分母为空 SHALL 表示为不适用。只有新正常场景获接受才 SHALL 替换已有快照，等待新路径时仍按本轮实际接受的策略记录。统计面板沿用只读合同。

#### Scenario: Account for the actual attachments of the three paths

- **WHEN** 先后接受尺寸相同的 Forward、Forward+ 和 Deferred 帧，且 Deferred 有存活的核心与辅助表面生产
- **THEN** 两条前向策略报告实际 D32 与工作色。Deferred 以相应格式独立报告 G0 至 G3，终版表面深度和普通深度角色指向同一 D32 时只计一次存储。每项逻辑读写能追到其存活使用，共享附件的多次使用与一次逻辑存储可分别核对。

#### Scenario: Keep route counts and scope tied to the accepted view

- **WHEN** 主 View 与另一 View 的可绘项或路径不同，随后发生仅安全 UI 接受或仅另一 View 正常接受的帧
- **THEN** 所发布的附件和路由计数来自该正常统计所标明的 View 和票据。Unlit 项单独可辨，lit 前向扩展占比可由实际项数复算。最近正常场景统计在仅有安全图时保留原身份。

### Requirement: Compare opaque path cost from matched accepted samples

三路径的固定输入比较 SHALL 在通过同口径画质门槛后记录实际有效策略、工作集、画质、运行环境和采样范围。每组 SHALL 报告 CPU 工作及等待、匹配 GPU 区间、附件与实际操作计数、ForwardExtension 占比和实际 Froxel 工作量。CPU 和 GPU 的有效样本各有分布与样本量。缺失、跳过和失败的查询 SHALL 可辨认，GPU 统计只采用同一运行内可追溯到对应接受票据的原区间。等价、资源或成本结论 SHALL 以实际登记的输入、设备及口径为限。

#### Scenario: Compare matched quality under normal and full-table fallback workloads

- **WHEN** 以同一 Release 构建、可见灯序列、场景、相机与显示设置，在三策略采集等质暖帧并单列实际溢出对照
- **THEN** 每组有可复算的 CPU/GPU 分布及对应的附件、路由、计数和 Froxel 记录。普通与溢出组可按实际查询工作区分。GPU 完成晚到或同轮解析多项时，每条有效样本按自己的生产输入和提交身份归组。

### Requirement: Attribute contact trace cost to the accepting view

帧统计 SHALL 能按 View 和普通颜色提交票据定位接触档位、实际存活的接触追踪 Pass 数、有效追踪栅格、每个接收点的步数上限以及接触可见性附件按描述符计算的逻辑字节。共享的基础深度 SHALL 按既有图资源口径统计。请求关闭或接受中性颜色时，接触专有工作量 SHALL 为零。拒绝或非普通颜色的输出 SHALL 保留各 View 上次普通接受的对应计数。

已有 GPU 计时 SHALL 保持非阻塞且带匹配的已接受图身份，时间范围是整个场景和 UI 图。步数上限与逻辑字节 SHALL 分别以计划上限和逻辑存储口径报告。

#### Scenario: Inspect tracked workload and the neutral receipt

- **WHEN** 主 View 先后以 Low、High 和 Off 正常交付，并有一个失败候选以及一路独立的离屏 View 同时工作
- **THEN** 每次普通接受的追踪输出及其 Pass、栅格和逻辑字节可与实际所属图对照，报告的上限分别为 8、16 和 0。失败和另一 View 的接受无法覆盖本路统计，既有 GPU 区间始终可追溯到实际计时图。

### Requirement: Attribute screen-space GPU work to the accepting view and submission

启用屏幕效果分项测量时，观测结果 SHALL 能区分本 View 的共享深度层级、SAO、接触阴影与 SSR，标明实际普通颜色提交、有效路径、档位、栅格、存活 Pass 和所用层级。共享层级从基础级到实际最高级只计一次。各效果 SHALL 可分别核对自身执行区间的 GPU 时长及工作量。SSR 的建史与稳定追踪 SHALL 可区分，历史导出按实际 GPU 工作及逻辑资源记录。涉及多个不连续 Pass 的分项仅累计同一 View 和票据下属于该项的有效区间。

整图 GPU 区间 SHALL 保有原场景及 UI 范围和原提交身份。裁剪的工作 SHALL 报告零存活 Pass 和无执行区间。执行过但查询缺失、待就绪、跳过或失败的工作 SHALL 保有其可区分状态。分项测量 SHALL 支持按需启停，关闭采集 SHALL 裁掉分项查询开销。启停、迟到结果及采样容量用尽 SHALL 保持正常出图、图活性及各 View 的历史发布语义。

#### Scenario: Share a depth prefix between three live effects

- **WHEN** 同一透视 View 稳定接受 SAO、接触和 SSR 并请求测量，随后只保留接触，最后关闭所有屏幕读者和预览
- **THEN** 三效果同时生效的票据只有一份共享深度工作，各效果另有自己的执行范围。只保留接触时保留其必需的基础级。全部关闭后，这四项的存活 Pass 均为零，整图仍按正常场景票据交付。

#### Scenario: Separate history capture from steady reflection tracing

- **WHEN** 一路合格 View 冷启 SSR 后接受连续两帧，另一 View 在相同图提交上使用不同的设置或栅格
- **THEN** 首帧的配对导出可识别，追踪和 Gaussian 工作为零。次帧的追踪和实际过滤级属于该路自己的票据及前驱。另一 View 的耗时、逻辑字节和状态可独立归属。

#### Scenario: Resolve a late sample without charging a different frame

- **WHEN** 多个已接受区间稍后同时就绪，此时可见票据或档位已改变，且另有一次分项采样因容量被跳过或随未接受图被放弃
- **THEN** 可用时长仅按原 View、票据及分项入样一次。跳过与放弃可辨，均无有效时长。停止采集后正常图继续交付，已发查询按其实际生命周期回收。

### Requirement: Compare screen-space cost at verified quality

固定输入的测量 SHALL 将各路径的质量见证与成本样本对应到相同的有效配置，记录各屏幕效果单开、全关及组合工作的实际生产与消费。每个成本组 SHALL 分列 CPU 工作、FrameSlot 与 Present 等待、整图 GPU 和已执行的四类分项 GPU，提供单位、样本数、中位数与 p95。记录 Pass、分辨率、层数、采样或步数上限、逻辑存储及实际绘制、绑定和上传。计时缺失或样本不足时 SHALL 标明可支持的结论及缺口，性能比较只适用于已通过质量核对的输入、设备、路径和档位。

#### Scenario: Compare a verified combined frame with its controls

- **WHEN** 在相同场景、相机、曝光、分辨率、设备和显示条件下比较三路径的同档组合，另以固定路径采集关闭、单开及质量档位对照
- **THEN** 每组可查到冻结输入、普通 HDR/D32 质量对照、该档实际存活的工作和原始计时范围。组合中的共享工作独立列出。各组分布可从已接受票据的有效样本复算。画质失配、退回中性或者 SSR 仅建史的帧单列，不能进入对应稳定启用组。

### Requirement: Attribute temporal and lens GPU work to the accepting view and submission

按需采集 SHALL 从实际执行的普通场景图提供 HDR TAA、DoF 和 Bloom 的独立 GPU 工作范围及逻辑工作量。记录 SHALL 标明原成功提交、带代号的 View、实际路径、AA、景深和 Bloom 档位、Bloom 层数、实际渲染和显示布局。TAA SHALL 区分只重建的建史帧与使用合格前驱的解析帧。每项 SHALL 可核对实际存活 Pass 和逻辑瞬态字节。共享输入、已有输出别名和逻辑图版本 SHALL 按各自的存储合同记账，共用资源的同一逻辑存储只计一次。屏幕效果和整图统计保有原有时间范围。

分项时长 SHALL 只累计同一 View、同一接受票据内属于该分项且全部有效的原生区间。裁剪 SHALL 报告零存活 Pass 和无区间。已执行的工作 SHALL 区分查询待就绪、跳过、不可用、失败、关闭和已就绪。未接受的工作只能用于诊断与退休。采集 SHALL 非阻塞且有界，采集关闭时 SHALL 省去分项查询。采样容量用尽时 SHALL 继续交付可运行的正常图，且按原有提交及完成合同保护在途引用。

#### Scenario: Distinguish prime, resolve and culled lens work on two views

- **WHEN** 启用采集的主 View 经历 TAA 建史和有前驱解析，同时离屏 View 使用不同布局和镜头档位，然后其中一路接受镜头或 TAA 旁路
- **THEN** 同票据的两路结果具有独立身份、实际档位、前驱状态和分项范围。旁路分项的 Pass、专属逻辑瞬态字节与查询数为零。仍执行的各阶段可按自己的真实区间及生产者核对。

#### Scenario: Settle asynchronous intervals across rejection and closing

- **WHEN** 新档位已开始准备，较早的接受帧仍有分项查询在途，另一次尝试未接受或耗尽分项配额，随后停用采集或关闭宿主
- **THEN** 已就绪结果按原 View、票据和分项归属一次。有效场景提交后才失败的窗口交换保留该笔场景计时归属。缺失、放弃和关闭记录具有可辨状态且无有效时长，分项池的启停和资源回收服从真实完成证据。

### Requirement: Compare temporal and lens cost at verified quality

固定输入的成本比较 SHALL 对应通过画质门槛的实际有效配置。每个成本组 SHALL 可按原始接受票据复算 CPU 工作、FrameSlot 与 Present 等待、整图 GPU 及已采样的各分项 GPU 的单位、有效数、中位数与 p95。记录 SHALL 包含设备与驱动、构建、场景与相机、渲染及显示分辨率、配置、实际交换间隔、暖机及采样范围。Pass 与布局、镜头档位、层数、逻辑存储和实际分配、绘制、绑定及上传 SHALL 保有可核对的单位和范围。

#### Scenario: Compare the matched complete chain and lens controls

- **WHEN** 在匹配场景、相机、曝光、分辨率及实际质量下比较三路径的完整链，并对固定路径测量旁路、单开及既有镜头档位
- **THEN** 每组可追溯到相同配置的 HDR 和最终显示见证以及正常接受帧的原始样本。建史、旁路和因区间不全而缺样的结果可辨认。比较结论适用于记录的环境、实际质量及采样口径。

### Requirement: Attribute frame-slot backpressure and asynchronous capacity to their owners

Runtime SHALL 通过现有统计通道发布 FrameSlot 的实际容量、本轮取得状态、因所有槽未完成而重试的轮次，以及对应轮次实际执行的有限事件等待时长。普通节奏、窗口暂停与上传准备等待 SHALL 各自可辨认。Platform SHALL 提供实际交换调用的时长及其窗口提交身份。FrameSlot 轮询和事件等待 SHALL 保有宿主轮次身份，最近正常场景统计仍按原票据交付。

计时与读回 owner SHALL 发布各自的容量、在途和可观测跳采、拒绝或延迟。整图计时在正常候选中每次至多请求一个区间，分项计时由既有显式选择驱动。面板显示开关 SHALL 保持这些采集条件与已登记结果的回收规则。超过容量时 SHALL 提供对应的跳过或等待状态，保持正常提交、计时、截图和拾取各自的完成资格。

#### Scenario: Distinguish a busy slot loop from a window swap
- **WHEN** 所有已有槽仍在途导致宿主重试并执行有限事件等待，随后槽恢复且窗口交换，另一段时间窗口暂停
- **THEN** 背压轮次数和实际事件等待按宿主轮次显示，普通等待和暂停等待单独可辨，交换等待只归相应 Present，旧正常提交的 CPU/GPU 时间仍带原身份

#### Scenario: Explain a saturated timer pool without changing interactive work
- **WHEN** 所有计时槽仍在用时连续接受场景提交，已有读回和若干计时随后分别就绪
- **THEN** 新区间跳采可见，旧完成按原身份消费，显示曲线保留缺样，拾取和截图按自身协议交付

### Requirement: Publish graph details only on bounded demand

图 owner SHALL 按可见请求发布有界只读明细，交付所采图代及正常或安全 UI 类型、已知准入和提交状态、Pass 活性、资源版本、Use 及子资源范围、首末使用与物理槽关系。编译总量、截断的明细及当前拒绝原因 SHALL 各自可辨。快照 SHALL 能独立于图和 FrameSlot 存活，旧明细及其后继回执只能按自己的图代关联。无当前明细请求时 SHALL 继续提供已有简要统计，并停止生成诊断明细。

#### Scenario: Inspect a sampled graph while newer candidates proceed
- **WHEN** Render Graph 面板取得一张有裁剪和资源共槽的图的明细，随后在刷新间隔内接受另一张图或出现新的准入拒绝
- **THEN** 明细仍归采样的图代，所列版本、使用范围和生存期可与该计划核对，并能区分当前状态。折叠面板后简要统计继续，新增明细停止

### Requirement: Measure diagnostics visibility with matched scene quality

面板成本测量 SHALL 在同一产品渲染链上比较隐藏组与可见组。各组 SHALL 固定构建与资产、场景、相机、设备驱动、窗口和 View 栅格、实际路径、效果及 AA、扩展材质比例、灯与 Froxel 条件、VSync、采样选择和预热规则。成本比较 SHALL 先核对普通 View 画质与生产相等，记录可见组启用的诊断内容。报告 SHALL 分列 CPU 工作及面板构建、FrameSlot 和 PresentWait、匹配的整图 GPU 区间，并记录实际绘制、绑定、分配及上传量和刷新工作量。CPU/GPU SHALL 分别提供有效样本数、中位数和 p95。缺失 GPU 数据 SHALL 保有自己的状态，结论限于实际采集的输入及范围。

#### Scenario: Compare hidden and visible diagnostics on a fixed native workload
- **WHEN** 在同一 Release 产品链以固定输入和正常 View 像素见证采样两组，部分 GPU 样本晚到或跳采
- **THEN** 两组的工作集和有效质量可以核对。采样按各自原票据归组，CPU 与 GPU 的样本数和分布可复算，刷新与预览的实际工作及查询缺样各有记录

### Requirement: Attribute benchmark costs to accepted frame and host identities

性能采样 SHALL 按本次运行的 Scene、主 View、帧提交票据及对应宿主轮次记录 CPU、GPU、呈现与工作量数据。CPU 工作 SHALL 分列编辑器/UI、场景与 View 准备、图声明、编译和执行的已测区间。子区间 SHALL 保留嵌套关系。窗口交换耗时 SHALL 取同票据实测结果。FrameSlot 背压和各类事件等待 SHALL 以实际发生的宿主轮次结算，包括没有合格提交的等待轮次。

整图 GPU 时长 SHALL 来自该样本同一接受图的有效原生计时，标注 UI 和图内工作的采集范围。迟到或同轮就绪的多个区间 SHALL 各归原票据，按自己的就绪、容量跳采、能力不可用、失败或结束缺样状态留存。CPU 样本量与 GPU 有效样本量 SHALL 独立。原生 Draw、Dispatch、分配、绑定和上传 SHALL 取实际操作计数及字节。资源驻留、图池、上传池及实际原生存储创建 SHALL 各用对应 owner 的单位和范围，设备未提供物理显存量时 SHALL 标识不可用。

#### Scenario: Join asynchronous results to their producing samples

- **WHEN** 预热或邻近测量帧的 GPU 区间晚到，同一轮取回多条就绪记录，或一个测量票据因查询池容量跳采
- **THEN** 各测量票据只接收自己的结果，预热结果留在测量集合之外，缺样保有原因和空数值，每项分布的样本量可核对

#### Scenario: Preserve the boundaries of work, waits and resources

- **WHEN** 测量段出现槽忙重试，随后正常场景交换并记录编辑器 CPU 工作、上传和驻留值
- **THEN** 槽忙及等待统计归宿主轮次，交换只归该场景票据。CPU 总值仅汇总互不重叠的已测区间，整图 GPU、真实原生计数和逻辑/估计容量各带来源及单位

### Requirement: Report reproducible inputs and recomputable distributions

每次已开始的固定输入采样 SHALL 向标准输出交付一份带格式版本与运行状态的 UTF-8 JSON 报告。完整报告 SHALL 记录实际打开的场景内容 SHA-256、约束画质的资产版本和构建/程序及 Shader 身份、相机与曝光、后端、实际 GPU 及驱动身份、窗口逻辑与像素尺寸和缩放、实际 View 栅格、请求与有效渲染路径、AA 和效果、工作集、请求与确认的交换区间、UI 与计时范围，以及预热和采样的请求/实得数量。工作集 SHALL 可辨认实际参绘及跳过的角色、不透明表面中的 ForwardExtension 分子与分母、灯集和 Froxel 模式及全表查询的适用范围。缺失的设备或运行事实 SHALL 保有明确的状态。报告输出失败时 SHALL 返回失败并沿运行时诊断通道报告原因。

报告 SHALL 交付可独立复算的逐样本数据，分别提供 CPU 工作、GPU 区间和实测 PresentWait 的有效样本数、median 与 p95，注明取值规则和单位。空样本集合 SHALL 对应空分布。报告 SHALL 保留等待与缺样原因、实际资源计数、测量范围及不完整或不可比的条件。同一有效输入配置可复用现有画质见证。对照不同策略或 UI 范围时，等质结论 SHALL 基于实际交付工作集及同口径图像见证。

报告 SHALL 以 UTF-8 记录同一场景的请求与实际打开路径。视口叠加范围 SHALL 对应实际合成及使用的程序身份。失败报告 SHALL 在已观察的票据下保留灯集、装载的程序和已知的材质退路，和首个合格帧的冻结清单分开。已知零灯与未取得该事实 SHALL 可辨认。

#### Scenario: Repeat a normal editor workload under fixed inputs

- **WHEN** 在同一构建、设备/驱动、显示条件和场景上按相同约定运行两次
- **THEN** 除运行身份、票据、时长及实际发生的等待等动态事实外，两次输入资质、有效配置和工作集可核对，各自的样本数量、单位和分布可独立复算

#### Scenario: Keep different quality and work scopes visible in reports

- **WHEN** 比较两组使用不同有效质量、光照工作量、UI 范围或显示条件的采样
- **THEN** 报告能指出各组所使用的输入和实际工作，及其缺样和有效配置，等质成本结论仅在所需匹配与图像见证都成立时有效

#### Scenario: Preserve the last presented inputs when sampling stops between frames

- **WHEN** 采样在合格交换后因关闭窗口或显示条件变化而停止，期间同一 Shader 代可能继续补备程序
- **THEN** 失败报告保留最后一次匹配交换的灯表、实际装载的程序及清单来源票据。首个合格预热的清单仍可独立核对，已知零灯保留空表

### Requirement: Attribute host submission separately from graph execution and presentation

固定输入采样 SHALL 为每个合格场景样本单列主机耗在提交本帧已准备图形工作的时间，按本次运行、Scene、主 View、宿主轮次和接受票据关联。该区间 SHALL 从调用宿主提交到返回为止。它与图执行、窗口取得及准备、实际呈现调用、事件等待、异步 GPU 时间分别报告，保持原 CPU 工作合计与已有字段含义。采样不得为计时插入额外的 GPU 等待或改变提交次数。

逐样本值和独立汇总 SHALL 使用毫秒，给出有效数、中位数和最近秩 p95。有效零值与未测值 SHALL 可区分，空集合没有虚构时长。提交成功但未完成本次匹配呈现的工作仍按原协议退休，不能作为一个成功的性能样本。

#### Scenario: Recompute independent CPU and submission distributions
- **WHEN** 一次采样含偶数个合格帧、数次槽忙等待和迟到的 GPU 回执
- **THEN** 能分别由有效行复算 CPU 工作、主机提交、GPU 与窗口交换的样本数及分布。提交不重复计入图执行或原 CPU 工作合计，宿主等待留在原轮次，GPU 结果归原票据

#### Scenario: Discard a cancelled or unpresented attempt
- **WHEN** 同一会话先后发生取得取消、仅安全 UI、已接受但窗口过期未交换及一次正常呈现
- **THEN** 只有最后一笔符合采样条件的交换能产生该行提交值。若会话在首个合格样本前终止，提交数为零且分布为空，原失败和已接受工作的寿命仍可核对

### Requirement: Identify the measured adapter and the scope of graphics memory

固定输入报告 SHALL 将本次实际渲染设备与请求的后端、原生设备身份、可用的驱动标识、硬件类别、优先级依据及回退状态关联。报告 SHALL 分别保留请求的同步条件和实际确认的交换间隔或呈现模式，能判断两个样本组是否来自可比的设备及窗口。

报告 SHALL 将可核实的本进程适配器显存用量、系统预算及其观测时点和单位，与逻辑图容量、资源驻留估计、上传池、原生创建和传输量分开。缺少对应能力、设备归属不明确或查询失败时 SHALL 给出不可用项和原因，不能以零、总容量、其他适配器数据或池字节之和补位。系统记账量不得声称为硬件实测物理驻留峰值。

#### Scenario: Distinguish the actual window policy from the request
- **WHEN** 两次采样均请求垂直同步，OpenGL 确认交换间隔 1，Vulkan 确认 FIFO
- **THEN** 每份报告均能查明实得 GPU 和原生同步事实。Vulkan 的交换间隔保持空值，不能从请求值推导有效模式或从设备名称相同推断同一卡

#### Scenario: Keep valid counters when an adapter measurement is unavailable
- **WHEN** 能获得图池、几何、纹理和上传计数，但当前设备只有部分显存分组可查或无法核实查询所属节点
- **THEN** 仅交付有真实来源的分组值及其口径，缺项有具体状态。其它计数和帧计时保持有效，不能据此声称两端物理显存占用相等

### Requirement: Correlate per-light allocations and accepted shadow use

现有只读统计 SHALL 支持按需核对主 View 各灯的阴影准备及实际受光使用。准备记录 SHALL 能关联同轮场景内容、View、相机与有效画幅、预览、阴影请求和计划版本。对于可见灯，须能按带代的灯身份查到其完整子视图所需层数、各已分配级联或面的逻辑层及分配身份，或无分配原因。预算解释使用同轮有效边长、层和字节限制。有效区域数、含空位的逻辑跨度及其字节不可混用。

已接受普通受光的逐灯查询层 SHALL 来自该次实际使用的物理层及对应提交。无查询的匹配正常结果须与未确认区分。诊断分支、失败前缀、安全 UI、其它 View 及过期准备不得推进该记录。记录只提供有界事实，不持有所示图像资源，不触发额外阴影生产、同步等待或改变正常渲染。超出单次展示范围 SHALL 可继续查看，缺少匹配明细须标明，不得推测缺席。

#### Scenario: Distinguish logical holes from the sampled array

- **WHEN** 普通受光的主方向光、聚光和点光均获分配，移除中间灯组后保留其余逻辑地址，随后成功接受新颜色
- **THEN** 计划按包含空位的实际跨度核算，保留的点光仍有六个可辨逻辑面。受光查询层按本次紧排数组解释，空位不计作已采样层。相同地址重新分配时不会继承旧灯的回执

#### Scenario: Keep preparation and color receipts independent

- **WHEN** 已有一次正常受光，改变预算或相机后只有新准备、单灯诊断或安全 UI，另一路 View 接受颜色，最后主路成功接受无阴影查询的普通受光
- **THEN** 准备显示本轮输入与原因，旧受光记录仍带原票据。最后一次接受明确显示无查询。隐藏或重新展开明细不改变各次决定、图工作和票据来源

#### Scenario: Inspect a light outside the first visible rows

- **WHEN** 灯数超过一屏，用户滚到另一同名灯，旧明细迟到，随后该灯被删除且槽位复用
- **THEN** 每一行只读取对应身份的有界事实。未取得的结果与确实被裁剪或超预算可区分，旧行不能标为新灯的计划或实际消费

### Requirement: Attribute window output and sampled graphs to their own work

统计 SHALL 分别标识宿主轮次和尝试、最近编译图、实际提交与交换、主窗口使用的画面及最近正常接受的场景。能够区分主 View、独立离屏 View、仅 UI 与安全 UI、测试图、保留色及无输出。每项只带当时可证实的图代、场景、View、来源版本和票据。窗口未交换、取消或仅有失败前缀 SHALL 保留各自状态。不得用最近的票据补缺。帧历史中保留的每个样本 SHALL 可查其来源、CPU 工作、GPU 状态和同票有效时长。

按需采集的图明细 SHALL 能沿实际内容依赖辨认生产 Pass、资源类型、身份、读写版本、用途、访问范围与消费 Pass。导入、导出、裁剪、仅约束存储顺序和实际内容传递不得混淆。采样时和接受后的状态按同一图代配对。后继仅 UI 图 SHALL 不把前次采到的正常场景明细改标为当前。明细缺失、过期、复制失败或超出保留量时 SHALL 说明范围和限制，不以缺行推断没有依赖。诊断不改变编译、活性、命令或资源寿命。

#### Scenario: Keep a retained scene distinct from a later window graph

- **WHEN** 主 View 已正常接受并采到明细，随后窗口只合成 UI、借旧色，另一轮仅离屏 View 成功，之后主图已接受但交换未成功
- **THEN** 各次窗口使用的图和实际颜色来源可辨，场景统计按实际接受的 View 与票据推进。旧明细只能标为其原图，未交换的主图不成为已呈现画面

#### Scenario: Follow partially overwritten content through a shared slot

- **WHEN** 两个存活写入分别贡献读取范围的一部分，另有附件 Load、完全覆盖、无关的裁剪 Pass 和复用同一物理槽的另一项资源
- **THEN** 消费者可追到实际贡献的版本及范围，Load 可追前版，完全覆盖不虚构旧内容读取。裁剪和共槽各自标明，不产生虚假消费者

#### Scenario: Inspect a partial or unavailable capture

- **WHEN** 详细采样只保留部分记录，随后采集失败或新图在编译前被拒绝
- **THEN** 正常摘要和拒绝原因仍可读，已保留部分带原图和截断标记，缺失部分明确未知。没有明细请求时不再建立关系或复制明细

### Requirement: Reconcile light preparation and live froxel uploads

统计 SHALL 区分当前各 View 的分箱准备和所选正常场景票据的已执行工作。按实际来源报告可见与交付灯数、格数、溢出格、有效索引与额度、每次完整退路查询的局部灯行数及不可用原因。准备阶段耗时与可单独归属的分箱耗时 SHALL 区别标明。不得把溢出格计作受影响的像素或查询次数。

正常场景中实际执行的 Froxel 参数、格头、有限索引、全局局部灯行号写入 SHALL 可按 View 核对有效载荷、各自写入字节与合计，并标出和整图上传的包含关系。上传需求、实际写入、原生传输、分配与复用、逻辑及驻留容量分别计量。沿用既有统计与固定输入采样口径。诊断不改变灯表、退路、写入及预算。

#### Scenario: Compare concentrated and distributed lights

- **WHEN** 同一场景分别使用全表与分箱路径，对高重叠 83 灯及分散 256 灯各作一次对照
- **THEN** 各组能核对实际灯数与完整受光，区分正常格、溢出、全表及未请求。格和索引有各自分母，布局早退时未知量不显示为零，旧票据不借用本次准备

#### Scenario: Explain repeated writes on an unchanged three-light view

- **WHEN** 相同三灯和透视画幅在三条路径暖机后保持静止，随后有另一 View 被裁剪或本轮只取得失败前缀
- **THEN** 可见四项有效量和实际写入差异、所属 View、整图范围、原生总量及上传块分配和复用。已定义的空尾部可解释，未执行项不记入写入，失败前缀不替换上一正常结果

### Requirement: Retain the diagnostic subject through failure and recovery

运行期 SHALL 为 Shader 候选、上传准入和窗口呈现问题保留有界、自持且可定位的记录。按来源保留已知的操作、阶段、请求或尝试、首因、附因、预算及结果。尚无提交时仍可定位。Shader 记录 SHALL 提供程序、变体、阶段、首条实际错误、可得的原文件与位置和可复制的诊断正文。不可定位时保留实际报告。超限或收集失败须可辨，日志淘汰不改变仍保留的故障。

更换请求、当前候选成功、实际采用的程序代与匹配的窗口恢复 SHALL 分别表达。旧代继续工作、另一目标成功或单独的提交票据不能代替相应的恢复证据。记录不要求故障后继续绘制，不改变致命错误的停止及退出合同。

#### Scenario: Keep a compiler error while a working generation is reused

- **WHEN** 当前源请求因 include 内的语法错误失败，较早请求迟到，修复后内容与已有活动代等价
- **THEN** 原失败可查首错、源位置和正文。迟到结果不更新当前状态，合法复用可确认新请求就绪，实际画面仍按使用该代的 View 和票据核对

#### Scenario: Separate upload pressure from presentation failure

- **WHEN** 一次上传在提交前等待或超限，随后另一尝试提交成功但窗口过期，期间日志环发生淘汰
- **THEN** 两处能分别定位准入原因与窗口结果，前者不借后者的票据。可重试、确定拒绝、未交换及后续匹配恢复的记录保持原有责任范围

### Requirement: Attribute each fixed-input run to its resolved project

已开始的固定采样 SHALL 在既有 UTF-8 JSON 报告中区分显式项目请求、开发默认和安装默认，并保留可得的原始请求目录与经过确认的实际项目根。成功报告 SHALL 能将该根与同一次运行的场景请求路径、实际打开的相对路径、场景及资产摘要、程序配置、exe 和已加载 Shader 身份对应。现有路径字段的含义、票据、计数和计时口径保持不变。

失败时 SHALL 保留首因和已知事实，尚未解析的根、尚未打开的场景及不可得的来源明确表示为未知。不得用请求值、其他项目、当前目录或默认根填充未确认结果。

#### Scenario: Compare runs with identical relative scene paths

- **WHEN** 同一程序分别指定甲项目和乙项目的 `Assets`，两次使用相同的相对场景路径和不同的输入内容
- **THEN** 每份报告都能核对各自原始请求、实际父根、相对路径和对应内容摘要。相同程序身份可复核，未指定项目的对照能辨认默认来源

#### Scenario: Distinguish root resolution failure from a failed scene open

- **WHEN** 一次采样指定不存在的项目，另一次项目已确认但场景文件缺失
- **THEN** 均返回失败报告。前者保留请求且无已确认根，后者保留已确认根，两者都没有成功打开的场景或合格样本
