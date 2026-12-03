# Spec Delta

## ADDED Requirements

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
