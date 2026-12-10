# Render Frame Statistics Spec Delta

## MODIFIED Requirements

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
