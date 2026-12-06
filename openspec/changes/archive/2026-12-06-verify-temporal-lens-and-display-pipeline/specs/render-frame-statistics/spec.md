# Spec Delta

## ADDED Requirements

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
