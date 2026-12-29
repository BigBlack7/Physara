# Spec Delta

## ADDED Requirements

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
