# Spec Delta

## ADDED Requirements

### Requirement: Attribute benchmark costs to accepted frame and host identities

性能采样 SHALL 按本次运行的 Scene、主 View、帧提交票据及对应宿主轮次记录 CPU、GPU、呈现与工作量数据。CPU 工作 SHALL 分列编辑器/UI、场景与 View 准备、图声明、编译和执行的已测区间。子区间 SHALL 保留嵌套关系。窗口交换耗时 SHALL 取同票据实测结果。FrameSlot 背压和各类事件等待 SHALL 以实际发生的宿主轮次结算，包括没有合格提交的等待轮次。

整图 GPU 时长 SHALL 来自该样本同一接受图的有效原生计时，标注 UI 和图内工作的采集范围。迟到或同轮就绪的多个区间 SHALL 各归原票据，按自己的就绪、容量跳采、能力不可用、失败或结束缺样状态留存。CPU 样本量与 GPU 有效样本量 SHALL 独立。原生 Draw、Dispatch、分配、绑定和上传 SHALL 取实际操作计数及字节。资源驻留、图池、上传池及实际原生存储创建 SHALL 各用对应 owner 的单位和范围，设备未提供物理显存量时 SHALL 标识不可用。

#### Scenario: Join asynchronous results to their producing samples

- **WHEN** 预热或邻近测量帧的 GPU 区间晚到，同一轮取回多条就绪记录，或一个测量票据因查询池容量跳采
- **THEN** 各测量票据只接收自己的结果，预热结果留在测量集合之外，缺样保有原因和空数值，每项分布的样本量可核对

#### Scenario: Preserve the boundaries of work, waits and resources

- **WHEN** 测量段出现槽忙重试，随后正常场景交换并记录编辑器 CPU 工作、上传和驻留值
- **THEN** 槽忙及等待统计归宿主轮次，交换只归该场景票据。CPU 总值仅汇总互不重叠的已测区间，整图 GPU、真实原生计数和逻辑/估计容量各带来源及单位

### Requirement: Report reproducible inputs and recomputable distributions

每次已开始的固定输入采样 SHALL 向标准输出交付一份带格式版本与运行状态的 UTF-8 JSON 报告。完整报告 SHALL 记录实际打开的场景内容 SHA-256、约束画质的资产版本和构建/程序及 Shader 身份、相机与曝光、后端、实际 GPU 及驱动身份、窗口逻辑与像素尺寸和缩放、实际 View 栅格、请求与有效渲染路径、AA 和效果、工作集、请求与确认的交换区间、UI 与计时范围，以及预热和采样的请求/实得数量。工作集 SHALL 可辨认实际参绘及跳过的角色、不透明表面中的 ForwardExtension 分子与分母、灯集和 Froxel 模式及全表查询的适用范围。缺失的设备或运行事实 SHALL 保有明确的状态。报告输出失败时 SHALL 返回失败并沿运行时诊断通道报告原因。

报告 SHALL 交付可独立复算的逐样本数据，分别提供 CPU 工作、GPU 区间和实测 PresentWait 的有效样本数、median 与 p95，注明取值规则和单位。空样本集合 SHALL 对应空分布。报告 SHALL 保留等待与缺样原因、实际资源计数、测量范围及不完整或不可比的条件。同一有效输入配置可复用现有画质见证。对照不同策略或 UI 范围时，等质结论 SHALL 基于实际交付工作集及同口径图像见证。

报告 SHALL 以 UTF-8 记录同一场景的请求与实际打开路径。视口叠加范围 SHALL 对应实际合成及使用的程序身份。失败报告 SHALL 在已观察的票据下保留灯集、装载的程序和已知的材质退路，和首个合格帧的冻结清单分开。已知零灯与未取得该事实 SHALL 可辨认。

#### Scenario: Repeat a normal editor workload under fixed inputs

- **WHEN** 在同一构建、设备/驱动、显示条件和场景上按相同约定运行两次
- **THEN** 除运行身份、票据、时长及实际发生的等待等动态事实外，两次输入资质、有效配置和工作集可核对，各自的样本数量、单位和分布可独立复算

#### Scenario: Keep different quality and work scopes visible in reports

- **WHEN** 比较两组使用不同有效质量、光照工作量、UI 范围或显示条件的采样
- **THEN** 报告能指出各组所使用的输入和实际工作，及其缺样和有效配置，等质成本结论仅在所需匹配与图像见证都成立时有效

#### Scenario: Preserve the last presented inputs when sampling stops between frames

- **WHEN** 采样在合格交换后因关闭窗口或显示条件变化而停止，期间同一 Shader 代可能继续补备程序
- **THEN** 失败报告保留最后一次匹配交换的灯表、实际装载的程序及清单来源票据。首个合格预热的清单仍可独立核对，已知零灯保留空表
