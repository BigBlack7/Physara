# Spec Delta

## ADDED Requirements

### Requirement: Admit and confirm HDR bloom independently per view

每个 View SHALL 保存 `Off`、`Low` 或 `High` 请求及阈值和强度，默认 `Off`、阈值 `1.0`、强度 `0.10`。阈值 SHALL 为区间 `[0, FP32_MAX]` 的有限场景线性亮度，强度 SHALL 为区间 `[0, 1]` 的有限无量纲增益。非法请求 SHALL 在接受整组设置前拒绝，保留该 View 上个合法请求。Forward、Forward+ 和 Deferred 的正常单样本 Physical Lighting SHALL 可在透视和正交布局使用同一后处理 profile。主 View 及离屏 View SHALL 各自依据冻结的请求、实际渲染矩形、颜色存在性、设备格式用途、就绪程序和剩余预算决定准入。

Off、零强度、诊断、仅表面或无正常颜色消费者 SHALL 省去该 View 的 Bloom 专用 Pass、附件与上传。格式、必需程序未就绪或本 View 的 Bloom 增量超出预算时，匹配的正常基线输出 SHALL 可以沿本轮镜头前序生产者继续，保留合法请求并报告本轮旁路原因。真实图失败 SHALL 适用现有的失败与接受合同。Bloom 专用图资源 SHALL 随实际读写和在途票据管理。

实际档位和层数 SHALL 只由匹配当前请求、场景、相机和布局的正常输出确认。活跃 Bloom SHALL 由本次图中实际供显示变换读取的存活合成出口和成功提交票据证明。旧输出、拒绝或失败的候选、诊断或未渲染的 View SHALL 保有各自上一次正常结果的归属。同一提交内的两路 View SHALL 各按自身的输出和来源确认。Bloom 开关、阈值、强度、档位及仅用于 Bloom 的程序变更 SHALL 保持仍相容的 `TaaHdr` 和 `ReflectionHdr` 前驱资格。

#### Scenario: Accept different bloom settings for two views

- **WHEN** 合格的主 View 与正交离屏 View 在同一提交分别请求 Low 和 High，随后只将一路的强度改为零，最后仍在正常路径上关闭另一路
- **THEN** 两路分别确认实际档位、层数和成功提交身份。零强度和 Off 的正常颜色直接采用该路的前序 HDR，没有本路 Bloom 工作或瞬态增量。另一 View 的有效设置由自己的生产和票据决定。

#### Scenario: Bypass an unavailable bloom branch and recover

- **WHEN** 一路有合法开启请求，但必要程序仍在等待或该路 Bloom 增量超出已准备的附件预算，随后条件解除，同场景的另一 View 仍按自己的计划出图
- **THEN** 受限帧可接受原 HDR 链及具体的 Bloom 旁路原因。解除限制后，只有存活的 Bloom 合成实际进入匹配的正常显示输出才确认启用。失败或已经过期的尝试保留各 View 上笔已接受的回执。

#### Scenario: Preserve the eligible color chain under upload pressure

- **WHEN** 正常链的存活写入能通过设备预检，而启用其中某个 View 的 Bloom 后会使写入超出当前额度
- **THEN** 该路以具体上传容量原因旁路 Bloom，保留已经合格的上游效果和合法请求，并在重新核对存活写入后接受新颜色。额度恢复后可以确认 High 或 Low。基线也无法通过时沿现有容量失败规则处理。

#### Scenario: Charge a live explicit refraction background to the bloom budget

- **WHEN** 没有折射 Draw 的正常 View 声明显式背景，当前配置容纳正常链和 Bloom，但余量不足以同时保留独立读者使用的背景 mip 链
- **THEN** 背景读者存活时，包括启用 Bloom 的候选还会超出整图瞬态预算的情况，受限 View SHALL 可在基线图获准后交付该读者及前序 HDR，并报告 Bloom 附件容量旁路。读者被裁剪时，Bloom 可按剩余容量正常确认。两种情况下合成深度都沿用原 D32。基线图本身超出整图容量时，View 沿现有拒绝合同保留上次接受记录。

#### Scenario: Continue both temporal roles across a bloom-only edit

- **WHEN** 透视 View 有相容的 TAA 和 SSR 历史，只改变 Bloom 请求或仅供 Bloom 的程序身份，随后有一次未接受的正常图尝试
- **THEN** 成功帧继续读取各自合格的历史前驱并推进相应配对，采用新 Bloom 的帧只更新本 View 的显示前镜头结果。未接受的图保留上次正常回执和两类历史票据。
