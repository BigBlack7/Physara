# Spec Delta

## MODIFIED Requirements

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

## ADDED Requirements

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
