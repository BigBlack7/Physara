# Spec Delta

## ADDED Requirements

### Requirement: Start fixed-input sampling in the product Runtime

`Physara` SHALL 使用现有 Runtime 启动固定输入采样。调用者 SHALL 同时提供 `--benchmark-scene=<项目相对场景路径>`、`--benchmark-warmup=N`、`--benchmark-samples=N` 和 `--benchmark-vsync=0|1`。场景 SHALL 经同一场景文档打开流程恢复，取自产品资源根 `Assets/Scenes` 内的 `*.scene.json`。两个帧数均为 1–10,000 的十进制整数。`--width`、`--height` 和 `--hidden` 继续使用现有窗口语义。缺项、重复、选项值格式或数值越界，以及与 `--poll-limit`、`--screen-timing` 或 `--shader-source-root` 混用，SHALL 按启动参数错误处理，退出 2。

采样 SHALL 装配与产品相同的 Scene、主 View、Editor、Renderer、RenderGraph 和 DeviceHost，使用正常物理受光、默认编辑器布局及正常窗口合成。采样会话 SHALL 隔离本机工作区布局和会改变输入的交互请求，同时继续响应窗口事件及退出。场景及资产 SHALL 以只读输入使用。普通启动 SHALL 继续按用户工作区打开编辑器。

#### Scenario: Start a fixed native editor workload

- **WHEN** 从任意当前目录传入一组有效选项，资源根内存在可恢复的固定场景
- **THEN** 正式 Runtime 通过编辑器打开该场景，按已确认的交换区间和本次实际窗口与 View 尺寸合成并呈现，采样使用固定的内存工作区布局，普通启动仍恢复用户布局

#### Scenario: Reject an invalid sampling invocation

- **WHEN** 采样选项缺项、重复、场景路径语法非法、数值越界或与另一种停止/采集条件冲突
- **THEN** 程序在处理帮助或创建原生宿主前退出 2 并给出参数诊断，合法帮助请求继续退出 0，合法路径的文件缺失或损坏交由场景打开流程报告

### Requirement: Count only current matching scene presentations

采样 SHALL 依次等待所请求的场景、相机及所需资源就绪，预热指定数量的合格帧，再取得指定数量的测量帧。合格帧 SHALL 具备本轮新接受的主 View 正常物理颜色和同票据实际成功的窗口交换，并匹配冻结的场景、相机、窗口与 View 栅格、VSync、有效画质和场景工作集。开启时域效果时，历史初始化与稳定阶段 SHALL 可区分，测量 SHALL 使用与冻结配置相符的阶段。安全 UI、历史场景颜色、未交换的接受结果、槽忙和其他等待 SHALL 单独计入相应状态，保持预热及采样计数的语义。

发现输入、有效质量或受光工作集偏离冻结条件时，报告 SHALL 标明实际差异并结算为无效运行。正常编辑器的视口叠加 SHALL 由同一次合成实际交付，只有冷准备仍可推进的状态可等待。既有合同允许且保持完整灯表的 Froxel fallback SHALL 记录其实际模式和工作量，作为独立采样条件。因跳过应参绘扩展项、体积退回薄壁、灯表拒绝或未满足请求画质而缩减的工作 SHALL 形成明确的无效结果。环境光照按实际受光表面确定适用性，天空按其独立请求核对。

#### Scenario: Warm only after the requested scene starts presenting

- **WHEN** 场景异步恢复期间先出现安全 UI、旧颜色和槽忙轮次，之后取得要求的正常主 View 颜色并实际交换
- **THEN** 预热从相符的新主 View 呈现推进，只在预热达到所请求的数量后采样，测量记录精确覆盖其后的合格票据

#### Scenario: Keep dropped work out of a fixed-quality measurement

- **WHEN** 已冻结的扩展材质工作、有效路径、AA、效果、实际灯集、Froxel 退路、像素栅格或交换设置在运行中发生变化，或者准备结果明确无法提供所请求画质
- **THEN** 程序在采样结果中给出输入或交付偏差及对应事实，运行返回失败。固定的全灯表 Froxel 退路按自己的模式和真实工作量报告

### Requirement: Settle a bounded sampling run through product shutdown

达到请求数量后，产品 SHALL 停止新采样工作，在仍可用的宿主线程上按有界等待轮询已登记的测量 GPU 区间，然后沿正常作业取消、设备收拢和宿主退出顺序释放所有者。冷启动准备及采样期间 SHALL 具有有界的无进展时限。用户关闭、文档失败、准备或运行超时、原生错误及报告输出失败 SHALL 有可辨认的结束结果。只有取得完整合格的 CPU 样本、完成有界 GPU 结算、成功退出宿主并交付报告才 SHALL 返回 0。个别查询缺样或 GPU 计时不可用 SHALL 具有自己的状态和有效样本量。

#### Scenario: Stop recording and collect late GPU intervals

- **WHEN** 最后一笔测量提交完成窗口交换时仍有 GPU 区间未就绪
- **THEN** 产品停止新增采样提交，在有效宿主上轮询现有区间，按原票据接收就绪结果，时限到达时结算剩余缺样，然后走正常退出

#### Scenario: End a sampling run that cannot complete

- **WHEN** 文档或本机宿主明确失败、窗口关闭或本轮长时间没有合格进展
- **THEN** 产品保留实际首因、已取得的样本数量和未完成阶段，沿正常生命周期收拢并退出 1。报告独立记录宿主是否创建与关闭完成、排空重试和最终清理错误
