# Spec Delta

## ADDED Requirements

### Requirement: Publish a replayable OpenGL quality and cost baseline

OpenGL 基线 SHALL 交付可复测的代表负载记录，覆盖小型静态场景、多实例、多灯、复杂静态几何、实际参与的不透明扩展材质、透明和高分辨率。每组 SHALL 提供资产来源与许可、生成或还原输入所需的参数、内容标识、正式 Runtime 的运行命令及候选与设备环境。采样 SHALL 通过该候选的正常编辑器合成、主 View 和窗口交换进行。高分辨率组 SHALL 记录实际客户区和缩放、View 的渲染与显示画布及其有效矩形，并用实际有效栅格确认高分辨率目标。

记录 SHALL 让维护者在临时输出清理后重建输入和复测，区分当前实跑、匹配复用、失败及未覆盖。需要供多个变更比较的结果 SHALL 留存可追溯的实测摘要、比较边界和复测配方。

#### Scenario: Recreate a representative workload after removing temporary outputs

- **WHEN** 维护者从已记录的源码与资产按配方在新构建目录还原一组负载并启动采样
- **THEN** 可核对同一固定场景、必要依赖、相机、可见工作和有效质量，并能从实际运行回执追溯软件与设备配置

#### Scenario: Establish high-resolution coverage from the effective scene raster

- **WHEN** 同一场景在两档固定显示条件下测量，且高档窗口请求尺寸与实际主 View 栅格不同
- **THEN** 两档以各自接受的实际渲染和显示区域登记空间规模与状态，只有达到登记目标的实际有效场景栅格具有高分辨率通过资格

### Requirement: Qualify cost comparisons using matched production outputs

任一等画质成本结论 SHALL 以同一比较组已登记的目标差异为限，其余影响画质或测量范围的输入 SHALL 匹配。记录 SHALL 将采样报告与读回按各自的正常接受票据追溯到匹配的实际生产输入，包括相机和曝光、栅格与有效矩形、路径及效果、实际灯集、资产与 Shader、UI 与呈现条件。单独的画质回放 SHALL 能核对与计时运行的输入及实际工作范围。观测工作产生的额外读回、等待或图活性变化 SHALL 留在其观察记录内。

三路径比较 SHALL 通过适用的既有 HDR、Reverse-Z 深度、覆盖及显示门槛。画质证据 SHALL 标明生产阶段、比较域、判断范围、量化及预先登记的误差界。含扩展材质、折射或排序混合的负载 SHALL 以实际参绘角色和相应可辨的图像结果取得资格。Froxel 正常与溢出负载 SHALL 分别核对实际灯表和退路范围。错票据、掉灯、丢弃请求工作、降档或画质失败 SHALL 保留原因并失去等画质比较资格。不同尺寸或不同场景工作量的受控对照 SHALL 标记为规模比较。

#### Scenario: Compare the same delivered workload on three render paths

- **WHEN** Forward、Forward+ 与 Deferred 对同一组场景、相机、有效栅格、灯和效果执行固定输入采样
- **THEN** 每条路径的工作量、实际扩展与退路以及同口径图像均可查，三路比较仅使用通过已登记判据的接受输出

#### Scenario: Reject a plausible but mismatched image or reduced workload

- **WHEN** 画质图来自旧的场景、其它 View 或不同栅格，或报告中的灯、扩展、透明角色或有效质量低于冻结输入
- **THEN** 记录指出失败的身份或工作量条件，该数据不进入同画质比较，即使图像相似或耗时更短

### Requirement: Report attributable timing and resource distributions

每组 SHALL 提供预热与采样的请求及实得数、原始报告身份和可复算的计算口径。CPU 工作、有效 GPU 整图区间和 Present 交换 SHALL 各自报告样本量、median/p95 与单位。其它宿主等待 SHALL 按阶段与成因报告轮次和总时长。GPU SHALL 只计入同次运行可追溯到接受票据的有效区间，缺样及原因 SHALL 可查。工作量 SHALL 按现有 owner 报告真实 Draw、Dispatch、绑定、分配和上传，逻辑容量、估计驻留和实际原生操作各自保有口径。缺失设备数据 SHALL 保留为不可用。

#### Scenario: Recompute distributions with a late result and a missing interval

- **WHEN** 记录员复算含槽忙轮次、同轮结算的多条区间和一个容量跳采的报告
- **THEN** CPU、GPU、交换与宿主等待分别按各自记录结算，迟到值归原接受票据，跳采保有原因，所列分布能与有效样本复算，宿主等待能按阶段对账

### Requirement: Derive focused optimization candidates from measured bottlenecks

基准结论 SHALL 将观察到的成本追到具体接受负载、已测区间、操作计数和相应 owner。优化候选 SHALL 由同口径复测与可解释的定向对照支持，登记实际目标硬件、待降低的指标及量化依据、可接受的资源代价和等画质复验条件。拟议改进 SHALL 继续以相同的物理语义、已采纳的三路径等价合同和资源所有权为约束。没有足够证据锁定瓶颈的组 SHALL 保留原观察及局限。

#### Scenario: Scope a follow-up based on a repeatable bottleneck

- **WHEN** 同一目标硬件的复测及定向对照能定位可重复的成本和工作变化
- **THEN** 可据报告为对应 owner 登记独立优化候选，并核对其目标、代价和保持输入与画质的验收判据

#### Scenario: Retain a baseline without inferring a cause from noise or waits

- **WHEN** 只有单次变化、缺样导致不可比，或变化仅见于窗口交换或帧槽等待而无可验证的工作归因
- **THEN** 基准保留实测分布和限制，后续优化候选仍待可重复且能定位 owner 的证据
