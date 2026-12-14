# Spec Delta

## ADDED Requirements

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
