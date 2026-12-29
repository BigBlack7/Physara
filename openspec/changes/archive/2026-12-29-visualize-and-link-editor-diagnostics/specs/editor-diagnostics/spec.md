# Spec Delta

## ADDED Requirements

### Requirement: Navigate from a frame or object to related diagnostic records

在默认工作区打开 Frame Statistics、Render Graph、Resources、Log 和 Surface Preview 时 SHALL 保持主视口可见，允许放大检查并返回。沿用当前面板入口及自定义停靠。面板 SHALL 分栏或分组标明当前窗口与实际图像、当前准备、最近正常场景和明细采样的来源与时间关系，区分主路、离屏、仅 UI、旧票据及未确认。打开诊断不强制被用户隐藏的视图重新生产。

用户 SHALL 能展开 Pass → 资源 → 消费者，点选 Pass 或资源可定位同图相关记录，查看读写范围、用途、活性、首末使用与物理复用。从当前选择的对象可定位已有的相关准备或绘制记录，标明能证明的粒度。相同名称、行号、物理槽或相邻票据不能代替身份。缺少关联时 SHALL 说明未采集、不适用、截断或已失效，不能自动跳到替代项。诊断选择不得反向更改层级选择或文档历史。

#### Scenario: Open the graph beside the viewport and inspect a consumer

- **WHEN** 默认工作区正常显示参考场景，先开统计再开图，展开一个写入及其读者，随后主动隐藏视口
- **THEN** 前两次打开均能看到场景，无需拖动面板。可从写入定位相应资源版本与消费者。视口隐藏后可辨认仅 UI 的工作与原场景票据，仍有明细则注明原图，未采集则说明原因

#### Scenario: Follow a selected subject across replacement

- **WHEN** 选中有阴影的灯或指定实例的 Primitive 并定位记录，随后切换同名对象、文档或图，原关联失效
- **THEN** 可定位原灯的准备和用层或原实例的表面角色及已有相关记录。只能证明批次或 View 时明确范围。新对象不继承旧关联，旧激活不落到新行

### Requirement: Inspect frame history and resource pressure visually

Frame Statistics SHALL 提供共用时间单位的 CPU 和 GPU 小曲线，支持暂停查看、选点查来源、票据、数值和缺样状态以及恢复采样。暂停时展示保持稳定，隐藏、暂停或来源切换形成可辨断点。不得跨缺样连线、补零或让迟到区间落入别的点。暂停不阻塞提交、显式分项采样或已登记工作退休。

Frame Statistics 与 Resources SHALL 以分组、数值和容量条对照工作量及限制。用户能从灯数与分箱压力追到有效条目和各块实际写入，区分当前准备、所选 View、整图、累计值和等待。比例只使用同一范围和单位且有意义的分母，无法量化时显示状态。高水位、当前占用、复用和压力原因可查，共享或重叠部分不得误加。

#### Scenario: Pause around a late GPU result

- **WHEN** 暂停含未就绪、跳采和有效零值的历史并选点，期间有 GPU 回执、场景切换和新提交，随后恢复
- **THEN** 暂停画面和选点保持原读数，缺样与有效零值可辨。原查询照常结算，恢复后不跨间隔连线，已淘汰点不会被新样本冒用

#### Scenario: Inspect pressure without a misleading percentage

- **WHEN** 正常场景存在分箱溢出，图池内有重叠持有，随后发生上传等待且一项容量未提供或为零
- **THEN** 可核对溢出格占总格、索引占额度、上传量与复用及各自来源。图池总量不重复，未知或无可用分母的项仍有明确数值或原因，不显示虚假比例

### Requirement: Open the matching problem from status and inspect its recovery

工作区 SHALL 从状态或可展开详情直接定位 Shader 编译、上传和呈现各自的记录，无需手动找页、筛日志或悬停。并发问题分别可查。跳转 SHALL 显露并定位原记录，已打开时仍能定位。被取代或已淘汰时说明去向或限制。仅主动操作改变焦点。不得触发重试、改变同步策略、产生编辑、打断无关输入或使旧记录获得操作资格。

Shader 失败 SHALL 直接显示首条有意义的错误、程序和可用的源文件及位置，允许查看和复制完整诊断正文，含已有的后续行和包含来源。显示折行、省略和过滤不得改变复制内容。上游截断或复制失败须明确提示。可用旧代继续交付，尚无可用代时说明原因。恢复后可对照原失败、当前请求、有效代及匹配画面。

#### Scenario: Reach an upload or window issue after ordinary logs have rolled over

- **WHEN** 底区收起且 Log 有过滤条件，上传被拒或呈现未完成，随后有大量正常日志，再从状态定位各问题
- **THEN** 直接看到对应操作、限制或交换结果和可得身份，可分辨等待、失败、已恢复或过期。无可用明细时仍显示保留的首因，不能以相邻成功记录代替

#### Scenario: Read and copy a multiline failure without hovering

- **WHEN** 开发会话在可用旧代上引入一个带文件位置和多行上下文的编译错误，再修复并等到匹配场景呈现
- **THEN** 状态可达实际错误行及其位置，复制内容包含记录全文。旧画面和原代可辨，修复后故障退出当前报警，恢复记录和实际呈现结果可核对

#### Scenario: Explain incomplete error text

- **WHEN** 原生准备仅报告设备错误，或编译诊断超出保留量，或剪贴板写入失败
- **THEN** 保留实际原因及可用位置，无位置时不虚构行号。分别说明截断和复制结果，不把残缺正文声称为完整复制

### Requirement: Keep routine events searchable and diagnostic refresh demand driven

Log SHALL 默认突出警告与失败。重复的正常提交和呈现记录按同类合并，仍可按级别、原文和票据检索、展开并核对次数和单条来源。不得把不同失败、警告或省略原因吞入正常组。保留原始记录的顺序、截断、丢弃与读取失败信息。

诊断的明细拷贝、关联整理、过滤分组、文字格式化、曲线追加及预览专用工作 SHALL 仅随对应内容的实际可见需求发生。折叠、关闭、非活动页签、全裁剪、专注视口时停止相应工作。状态摘要可继续消费有界事实，不为隐藏面板生成明细。恢复显示后按既有刷新上限取得新事实，等待期间说明旧来源。

#### Scenario: Find one submission inside repeated normal traffic

- **WHEN** 正常提交与呈现交替出现，中间夹有一次警告和失败，用户恢复显示正常级别并按其中一个票据检索
- **THEN** 默认容易看到问题，重复正常项合并后仍能找到原条目、时间、事件和票据。明确合并数量与保留范围，警告与失败各自可读

#### Scenario: Hide expensive details while work continues

- **WHEN** 日志、图、统计和预览曾可见，用户只保留标题、换到另一页或将正文完全滚出，再重开
- **THEN** 不可见期间各自的昂贵刷新停止，其他可见消费者、正常回执和已有查询仍能推进。重开后只按当前资格恢复，失败仍保有来源，既有布局与交互可继续
