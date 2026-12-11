# project-baseline Specification

## Purpose

定义 Physara 轻量工程基线的构建、依赖追溯、模型与场景格式边界及完成证据，使后续功能能够在明确、可重建的起点上推进。

## Requirements

### Requirement: Rebuild the current baseline
The project SHALL build its implemented baseline with the documented Windows x64 MSVC toolchain in Debug and Release. Build products SHALL stay in the binary tree. The build SHALL NOT require old executables, old shader caches, a compiled absolute asset root or unimplemented business libraries.

#### Scenario: Clean supported build
- **WHEN** a maintainer configures a new binary directory and builds Debug and Release
- **THEN** the implemented source targets build from checked-in inputs without downloading dependencies

### Requirement: Trace curated dependencies
Each selected dependency SHALL have a fixed version or commit, upstream source, license and retained scope recorded in ThirdParty/README.md. Compiled dependencies SHALL build from retained sources. NVRHI SHALL remain a source reference outside the build.

#### Scenario: Offline dependency use
- **WHEN** the retained sources are present and a maintainer configures without network access
- **THEN** no submodule initialization, dependency download or manually prepared library is required

#### Scenario: Reference-only source
- **WHEN** CMake configures the project
- **THEN** NVRHI is absent from the targets, include paths and link dependencies

### Requirement: Separate model assets from editor scenes
The architecture SHALL scope Physara to static rendering and editing, with read-only glTF/GLB models and one JSON per scene. It SHALL define Assets references, stable entity identity, hierarchy, object/render parameters, instance material/texture overrides, ownership, load/save validation and failures without embedding asset bytes or GPU objects. It SHALL exclude animation playback, skinning and morphing, and describe unsupported behavior and resource provenance honestly.

#### Scenario: Review persistence design
- **WHEN** a maintainer reads the Editor, Asset and Scene design
- **THEN** model import and editor scene persistence have consistent responsibilities, file locations and formats

#### Scenario: Review continued scene editing
- **WHEN** a maintainer follows the documented open, edit and save flow
- **THEN** the scene JSON restores referenced assets and editable scene parameters, and instance edits are saved without rewriting glTF/GLB sources

#### Scenario: Review static rendering scope
- **WHEN** a maintainer compares the architecture and development plan
- **THEN** both describe static geometry with editor and camera changes, and neither promises animation playback, skinning or morph implementation

### Requirement: Keep initialization lightweight
The project SHALL organize the current build with root and module CMakeLists.txt files and concise Chinese explanations. Initialization SHALL NOT create CI, standalone Tools programs, development-tool installation targets, repository formatting gates or a predefined test framework. Work-package completion SHALL reflect current executed checks and SHALL NOT imply unimplemented runtime or GPU success.

#### Scenario: Build without auxiliary tooling
- **WHEN** a maintainer builds the C++ project
- **THEN** the build does not install or invoke Node.js, npm, OpenSpec, a formatter or a test framework

#### Scenario: Report available evidence
- **WHEN** the baseline work is reported complete
- **THEN** the report identifies the actual build and document checks and distinguishes them from unimplemented product behavior

### Requirement: Publish traceable OpenGL baseline conformance

OpenGL 基线候选版的验收记录 SHALL 提供可查的支持矩阵，将工程模块、公共接口、目标 profile 和编辑器闭环对应到当前合同及验证结果。记录 SHALL 标明候选源码和产物身份、构建配置、操作系统、GPU 与驱动、实际 OpenGL 版本、验证输入、可复现入口及证据状态。当前实跑和匹配复用 SHALL 可辨，失败、未运行和不适用 SHALL 有范围及原因。

对声明支持的配置，原生语义 SHALL 由真实 OpenGL context 上的操作及其结果证明。复用证据 SHALL 能追溯到相同有效输入、验证条件和环境。缺少必需证据或仍有关键正确性、寿命缺陷的条目 SHALL 保持未验收。设备或驱动范围 SHALL 以实际验证的配置为限。

#### Scenario: Verify the support claim for a candidate configuration

- **WHEN** 维护者对已声明支持的一组候选构建和设备环境查验基线
- **THEN** 每项适用合同均能定位到对应配置、判据及证据，原生结果可追溯到实际操作和读回、呈现或完成回执，CPU 或构建检查各有明确的证明范围

#### Scenario: Reconcile earlier evidence with the current candidate

- **WHEN** 某项原生回放的已构建程序、Shader、夹具或执行条件与当前候选不同，或所需原始证据无法核实
- **THEN** 该证据不计入候选的通过项，适用合同仍待有效回放或等效证据；匹配复用的其它条目可查到原始结果和匹配依据

#### Scenario: Describe failed and untested configurations accurately

- **WHEN** 声明支持的配置尚有关键失败或必需场景未验证，且另有设备或驱动未参加原生验收
- **THEN** 记录保留阻塞项、失败或未运行原因及适用范围，候选的相关能力仍待验收，未参加验收的环境不进入已验证范围

### Requirement: Declare OpenGL support at the scope of actual operations

支持矩阵 SHALL 对 Windows x64 上的 OpenGL 4.6 Core 基线记录最低能力条件、其适用范围和实测值。资源支持 SHALL 能按格式、目标、用途与样本集合区分。Shader 绑定 SHALL 能区分实际活动资源的各阶段限额与设备合计限制。公开 RHI 声明、设备资源能力、可执行原生命令和产品渲染 profile SHALL 有各自的支持含义。已知不支持的调用或配置 SHALL 有可观察的能力结果、拒绝或明确降级，符合各自已采纳的合同。

#### Scenario: Match a format claim to its real operation

- **WHEN** 核对同一格式的存储、采样、附件、传输或着色器读写，以及一个超出实际用途或样本集合的请求
- **THEN** 矩阵能从各自的真实查询和操作结果解释支持范围，受限请求有对应诊断，合法用途取得实际结果

#### Scenario: Distinguish graphics-list compute and multisample storage from product profiles

- **WHEN** 实测设备可在 Graphics 即时列表执行直接 Dispatch，并可创建或 resolve 某些多样本资源
- **THEN** 矩阵分别给出已验证的操作、样本及格式，专用 Compute/Copy 队列、可重放列表和多样本渲染 profile 仍按当前 baseline 合同报告

#### Scenario: Report the limits that bound a required pipeline

- **WHEN** 维护者检查一个产品管线或 RHI 消费者的绑定条件及对应环境
- **THEN** 能定位活动绑定的阶段、所需数量和设备实测限制，并能查到该配置的实际准入结果及不满足条件时的原因

### Requirement: Qualify the delivered static scene and editor profile

验收记录 SHALL 能核对 Forward、Forward+、Deferred 在 Physical Lighting 下的单样本 None、FXAA 和 1:1 HDR TAA、目标静态 glTF/GLB 组合以及编辑器的正式消费链。有效配置 SHALL 以匹配请求的正常接受输出为依据。资产报告 SHALL 可追溯到实际固定源、绘制或明确退路。用户流程、异步发布和退出的通过项 SHALL 能定位到真实文件及渲染结果，或由既有同步和寿命合同定义的操作回执。

#### Scenario: Confirm the nine path and anti-aliasing combinations

- **WHEN** 同一有效输入依次请求三路径各自的 None、FXAA 与 TAA，并核对实际渲染和显示布局
- **THEN** 每项通过的组合都有匹配的正常接受票据、有效设置及颜色证据，TAA 的建史和使用相容前驱可辨。未匹配配置的旧颜色、安全 UI 或诊断帧不能确认该组合

#### Scenario: Trace a target glTF profile to its user-visible result

- **WHEN** 从编辑器打开或导入含目标材质组合的静态文档，并用未支持的 required 扩展与有合法核心回退的 optional 扩展作对照
- **THEN** 记录能对应固定源处理、实际接受的绘制角色和可编辑的结果，required 对照有定位明确的拒绝，optional 对照显示实际保留的响应与降级原因

#### Scenario: Witness editor results through saving and shutdown

- **WHEN** 正式编辑器执行代表性编辑、保存重开、异步拾取或截图，并在带已提交工作的条件下退出
- **THEN** 证据能核对重开后的内容及有效配置、异步请求与结果的有效身份，以及该工作的完成或受控收拢。设备仍可用与已不可用的失败证据各自对应实际观察或标明的受控条件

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
