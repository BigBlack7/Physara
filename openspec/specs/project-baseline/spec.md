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

### Requirement: Qualify sustained operation of the OpenGL editor

OpenGL 候选的交付验收 SHALL 在同一持续的正式编辑会话中重复导入和卸载资产、切换场景、切换 Forward/Forward+/Deferred 及受支持的 AA 和效果、热重载、跨实际 DPI 缩放、调整窗口尺寸并最小化后恢复。覆盖 SHALL 以实际采用的文档和资产版本、窗口像素范围、有效画质、正常接受的 View 输出及对应的原生呈现为依据。暂停期间 SHALL 维持输入与退休进展，恢复后的正常帧 SHALL 使用当前有效尺寸及设置。

多 View 验收 SHALL 在同一真实图和 Graphics 队列中记录两路实际接受输出及各自的身份。历史 SHALL 由本 View 的合格提交发布，相同 View 的颜色和深度 SHALL 来自相容的同次生产。按已有时域合同发生失效时 SHALL 重新建立受影响的历史。取消、跳帧、只接受 UI 或未被接受的 View 候选 SHALL 保持历史的原提交事实。

#### Scenario: Sustain the editor across repeated scene and native window changes

- **WHEN** 同一编辑会话反复执行已登记的编辑、路径及显示变动，并在有工作的时段最小化后恢复
- **THEN** 暂停轮次继续响应事件和退休，暂停期间新普通提交为零。每次恢复以当前尺寸及设置取得正常输出和实际交换，前后能辨认文档、资产、Shader 代和原生窗口状态

#### Scenario: Observe both views after one rejects a new output

- **WHEN** 主 View 和离屏 View 同帧各自产生正常输出，随后一路候选被拒绝且另一路继续提交，之后被拒一路恢复
- **THEN** 两路的输出、有效设置和时域前驱可独立追溯。被拒一路没有借用同伴票据发布历史，恢复后按自身兼容性继续或先建史，至少有相应生产票据和实际输出见证

### Requirement: Qualify bounded resource pressure and real retirement

连续运行验收 SHALL 提供同一工作集在可比较轮次的占用、高水位及退休记录，覆盖帧内存储、图池、几何/材质/纹理驻留、绑定及 Shader/Pipeline 缓存、有界编辑器诊断和异步工作的活跃 owner。逻辑字节、实际对象、在途使用与可淘汰缓存 SHALL 有明确口径。热身和合法缓存扩容 SHALL 能解释，稳定检查点 SHALL 无持续累积的旧代、未结请求或未退休引用，实际占用 SHALL 满足适用的预算。

query 与上传 SHALL 通过达到容量、等待或降级、真实完成后重新使用的原生操作证明环回。CPU owner 的释放、提交接受、返回 Present 和设备完成 SHALL 各有身份。已卸载对象或过时区段 SHALL 保活至最后实际使用完成或受控收拢，同时释放过期外部持有。临时背压 SHALL 按已有协议解除，超过硬限的请求 SHALL 有可辨的拒绝结果。

#### Scenario: Reuse capacity after a real outstanding use retires

- **WHEN** 轮转的 query 或上传区段仍属于旧票据且又有新合法请求，随后真实设备报告旧票据或 query 结果就绪
- **THEN** 忙时保留在途引用并遵守容量，按相应协议等待、跳采或拒绝。随后取得的结果归原请求，安全区段可重复使用且读回内容保持正确

#### Scenario: Explain retained capacity without retaining a stale owner

- **WHEN** 固定工作集反复换代，旧输出先被 View、UI 或读回保留，且一个请求在空闲条件下仍超硬限
- **THEN** 持有期间的占用和背压可追溯到原 owner 及最后使用，超限请求有确定拒因。当前持有与在途工作解除后，旧代在规定回收条件内退休，重复的稳定检查点留在登记的容量范围内

### Requirement: Qualify bounded failure recovery on the OpenGL product chain

验收 SHALL 覆盖一项图声明、编译或准入失败、一次即时图执行已发合法前缀后的失败、一次 Shader 候选失败和一次资产候选失败，以及各自恢复。首个原因 SHALL 可追溯到本次操作。原有可用文档、资产或 Shader 代 SHALL 按各自生效合同保持有效。允许的安全 UI SHALL 保留独立身份。失败候选的接受输出、View 历史与已发工作退休资格 SHALL 可区分。

#### Scenario: Continue after a failed graph attempt with a valid predecessor

- **WHEN** 有可辨的上一正常输出，另一次图在录制前被拒绝，或即时执行在已经实际发出合法工作后失败
- **THEN** 录制前拒绝按已有取消或安全 UI 合同处理，执行失败的合法前缀保留真实退休资格。两个失败候选均无正常输出发布或历史确认，随后合法输入取得新的匹配输出

#### Scenario: Keep the effective asset and shader until a valid replacement is ready

- **WHEN** 已有正常画面时尝试有误的资产候选和 Shader 候选，随后提供各自的有效输入
- **THEN** 失败原因及被拒请求可查，上一有效结果按合同继续可用。只有完成准备且匹配当前请求的替换能生效，旧代按最后实际使用退休

### Requirement: Qualify in-flight shutdown and partial initialization rollback

验收 SHALL 分别覆盖在途关闭与初始化各可失败的所有权交接。关闭 SHALL 停止新工作和迟到发布，并按所属阶段取消或收拢 CPU 工作。有效 context 上的原生工作 SHALL 经真实完成或规定的受控收拢后释放，原生删除 SHALL 在对应 context 销毁前发生。已不可用的 context SHALL 走既有失效协议，完成及可复用状态 SHALL 仅反映已取得的证据。回调及进程宿主占用 SHALL 恢复，关闭 SHALL 保留首因并可安全重复。

验收记录 SHALL 将候选及产物、设备和显示条件、操作顺序、预登记的持续运行门槛和预算判据、原生回执及使用限制关联起来。当前实跑、匹配复用、受控注入、失败及未覆盖 SHALL 可查。必需场景缺证、超过硬限、无法归因的持续增长、死锁、过期历史、意外非法操作和应退未退的资源 SHALL 分别阻止相应验收。

#### Scenario: Close before accepted work and CPU jobs have retired

- **WHEN** 关闭得到授权时仍有已发 GPU 工作与在途文件、资产或 Shader 作业
- **THEN** 新发布停止，作业及真实 GPU 工作按协议收拢。记录可核对回调恢复、worker 终态、实际票据、原生删除与 context 销毁的顺序。发生完成故障时保留首因并使用适用的退出协议

#### Scenario: Fail at an initialization ownership boundary and reinitialize

- **WHEN** 在某个已登记的初始化失败交接点返回错误，随后在同进程沿合法入口再次构造宿主
- **THEN** 首因、是否已取得的 owner、逆序释放、回调恢复及重复清理结果可辨。未取得的资源没有析构副作用，后续合法构造可真正初始化和退出

### Requirement: Install a complete OpenGL product from clean configuration outputs

维护者 SHALL 能在声明的 Windows x64 工具链上，从仓库输入和空构建目录离线构建 Debug 与 Release，并按配置分别安装到新的独立目录。每份安装 SHALL 包含该配置的唯一产品程序、必需的基础 UI 资源，以及该次构建的全部正式 Shader 包，包括按需加载的路径、材质、屏幕效果及编辑器角色。除说明中列出的系统组件和图形驱动外，程序所需运行库 SHALL 随产品提供，可以直接链接进程序。两种布局均 SHALL 能在脱离源码、原构建目录、开发工具搜索路径及既有缓存后运行。

#### Scenario: Install each configuration from a clean build

- **WHEN** 维护者从没有历史产物的构建目录依次构建两个配置，并按说明分别安装
- **THEN** 每个目录中的程序和每个正式角色的包都与所选配置的当次产物相符，没有混入另一配置、目录中偶然遗留的包、生成工具、开发测试材料或缓存。仅复制完整安装目录即可在相应支持环境启动

#### Scenario: A required output is absent at installation

- **WHEN** 所选配置缺少一个按需使用的正式 Shader 包，而另一配置有同名文件
- **THEN** 安装失败并指出缺项，另一配置的文件不能补位。恢复所选配置的构建产物后可以重新得到完整安装

### Requirement: Deliver authorized reference inputs and offline user guidance

每份运行包 SHALL 提供 `Assets/Scenes/ForwardReference.scene.json` 及其原相对位置的 glTF、外部几何和 EXR，保留可核对的原始内容身份。随包资产 SHALL 限于有明确随项目分发依据的输入。交付材料 SHALL 覆盖实际使用的第三方组件、移植内容、内嵌资源及随包资产的来源、适用许可、版权与必要通知。用户 SHALL 可离线查明配置用途、环境和驱动要求、入口、可写位置、基本操作及常见失败的处理方法。

#### Scenario: Inspect a package without the repository

- **WHEN** 用户仅取得一份运行包并查阅其中的说明及许可
- **THEN** 能区分 Release 用户版和 Debug 本机验证用途，找到实际程序、示例及另存路径，了解安装和设备前提、资源缺失与写入失败的处置，并在包内找到对应许可正文和通知

#### Scenario: Establish the scope of bundled content

- **WHEN** 仓库同时含有四份已授权参考输入、其他来源或许可待核实的素材以及开发者自己的场景
- **THEN** 安装后的参考场景能解析全部依赖，内容与登记输入一致。未获随包授权的素材、个人场景和工作区设置均未被收录

### Requirement: Qualify the installed product against the declared OpenGL baseline

交付验收 SHALL 对应实际安装的候选、配置、资源、运行依赖和原生环境，包含两配置的无源码启动与退出，以及 Release 用户在可写副本中完成的真实编辑流程。支持声明 SHALL 能追溯到已验证的设备、三路径与抗锯齿组合、目标静态 glTF/GLB profile 和编辑器行为。当前实跑、匹配复用、失败及未覆盖项 SHALL 分开记录。未满足的必需条件 SHALL 阻止相应基线验收。

#### Scenario: Edit and reopen the installed reference scene

- **WHEN** 用户在搬移后的 Release 产品中打开参考场景，选择 Physical Lighting，修改一个可持久化的灯光参数，另存至新的项目场景路径，退出后重新启动并打开新文件
- **THEN** 主视口呈现与请求一致的正常受光结果，重开后可核对修改值、模型引用及有效画面，原四份输入未改变。保存和重开均使用该安装副本中的文件

#### Scenario: Resolve a gap in candidate evidence

- **WHEN** 较早的一次验收使用了不同的有效 Shader 输入或运行环境，或当前候选只有空编辑器的启动证据
- **THEN** 记录指出不匹配或尚未证明的交付行为，相关配置保持待验收，直至取得对应结果或能核实等效输入和条件的已有证据

### Requirement: Qualify backend profiles against real device and window capabilities

双后端一致性验收 SHALL 分别列出 OpenGL 与 Vulkan 的产品最低能力条件和实际验证环境。每项结论 SHALL 关联操作系统、GPU、驱动、API、必要功能与实际启用项、所用队列和窗口、格式用途与样本、绑定和工作规模限制，以及对应操作的结果。设备侧、窗口侧和特定渲染配置的资格 SHALL 分开判断。声明实测通过的设备 SHALL 有匹配的真实操作证据。各项下限 SHALL 以真实功能、用途和活动布局需求为依据，并有缺项时的拒绝对照。受控缩减能力不构成相应硬件通过的证据。缺少指定环境时该项保持待验收。

用户对同一设置的请求 SHALL 能追溯到各自实际输出的有效设置或具体的拒绝、等待及降级原因。只有符合已有合同的退路才有资格按其实际范围验收。任一后端的限制不得缩减另一后端已支持的配置，或使某项必需工作静默缺失。

#### Scenario: Separate offscreen success from product admission
- **WHEN** 一台设备可完成离屏绘制和读回，但缺少窗口必需条件，另一台设备可实际启动所选后端并呈现
- **THEN** 记录分别保留前者的离屏范围和窗口缺项、后者的实际窗口及呈现结果。两台设备的能力不能合并，未实测的更低配置仍无通过结论

#### Scenario: Distinguish a supported fallback from a comparable output
- **WHEN** 两端请求相同效果，其中一端的实际用途组合或活动绑定需求超限
- **THEN** 能从该端的限制和可见原因核对被拒、保留的原输出或确实生效的合法退路。另一端保留自身可用范围。不同有效配置不计为原请求的等价结果，必需配置的缺口仍可查

### Requirement: Compare matched native frames across OpenGL and Vulkan

同一候选的两后端 SHALL 对正常单样本 Physical Lighting 下 Forward、Forward+、Deferred 各自的 None、FXAA、1:1 HDR TAA 提供成对原生结果。每对 SHALL 对齐固定场景及依赖、实际 Shader 内容、相机、曝光、灯和环境、有效质量、渲染与显示矩形、历史前驱及适用的采样相位。各侧 SHALL 从自身 View 和正常接受票据追溯到实际生产的颜色、深度及成功呈现的窗口。旧色、诊断或安全 UI、未接受候选及仅完成录制的图不得替代目标帧。

验收 SHALL 按阶段在取得结果前登记比较域、有效区域、独立预期、格式量化或算法误差界及边缘规则。对定义域内的样点，离散身份、覆盖类别和数据归属 SHALL 正确，数值 SHALL 有限且在对应界内。记录 SHALL 可复核候选与运行输入、配对依据、比较规模、极值、越界位置和限制。必需结果缺失、工作被省略或无法解释的超差 SHALL 阻止相应验收。

#### Scenario: Match the nine effective combinations by production identity
- **WHEN** 两端在不同的提交编号及等待轮次下接受同一系列路径和 AA 设置，期间某轮仍展示先前输出
- **THEN** 九组各按真实生效的帧及相位配对。可核对时域前 HDR 及代表性 D32、适用的稳定历史、显示变换实际输入、干净视口及含 UI 窗口。保留旧色的一轮不填补新组合

#### Scenario: Detect a localized error in an otherwise matching image
- **WHEN** 连续受光区出现少量超界样点，或应可见的物体在两端都未贡献颜色，即使整体平均误差很小
- **THEN** 比较可定位失败的实际阶段、区域和输入。全图平均值、事后扩大边缘区、两个后端相互吻合均不能抵消失败

#### Scenario: Reconcile candidate evidence before claiming parity
- **WHEN** 维护者核对一份较早的读回或一次受控能力对照
- **THEN** 可区分当前实跑、有效输入及环境匹配的复用、受控对照、失败、未覆盖和不适用。程序、资源或实际工作不符的回执不能代替该候选的原生结果

### Requirement: Preserve static geometry and physical contributions on both backends

对共同支持的输入，两后端 SHALL 保持同一静态几何、表面覆盖、目标 glTF 扩展语义、物理单位和光照模型。验收 SHALL 从实际来源、材质和实例追溯到三路径中适用的绘制角色与可辨贡献。两端 SHALL 保持相同的逻辑坐标、深度和图像行序，以及完整的可见灯贡献、阴影、背景、折射和排序混合。比较 SHALL 覆盖有效的非零实例与索引寻址以及真实静态批次。

#### Scenario: Locate distinct instances and oriented surfaces
- **WHEN** 有不同标记的实例和索引区间使用非零起点，非对称画面同时含负缩放、正反面、裁剪、遮罩孔及近远遮挡
- **THEN** 两端均命中预期实例和几何，位置、覆盖、剔除与裁剪正确。主深度按 Reverse-Z 选择可见面，阴影按自身深度约定判断，角标在读回和呈现中的方位一致

#### Scenario: Observe each active extension in its actual role
- **WHEN** 同一批静态 glTF/GLB 样件在三路径中使用已支持的目标扩展，并含可区分的核心材质、Unlit、扩展着色与合法组合边界
- **THEN** 两端保留各自应有的纹理和材质响应、光源与覆盖。Deferred 的辅助着色与核心照明无遗漏或重复。未激活、明确省略和拒绝有可定位结论，不计作有效贡献

#### Scenario: Preserve light and transparent contributions
- **WHEN** 正常局部灯候选和溢出退路分别生效，接收面有方向和局部阴影，另有可区分的天空、薄壁、体积色散及前后两层混合
- **THEN** 两端的受光和阴影符合完整灯集及相应遮挡参考。折射使用透明前背景，吸收和色散可辨，混合顺序与独立合成结果相符，透明前深度和最终代表性深度可分别核对

### Requirement: Preserve temporal, lens and display semantics across backends

两后端 SHALL 使用同一相机与静态内容的时域规则。SSR 消费对应的透明前历史，TAA 消费匹配的颜色与深度，适用的重投影、拒绝、退路和曝光换算 SHALL 可辨。镜头效果和最终显示 SHALL 在正确的上游版本、颜色域和栅格上产生可比较的结果，保持各自接受的 AA 模式和一次窗口编码。

#### Scenario: Track history through motion, exposure and invalidation
- **WHEN** 两端从无历史开始，在同相位积累细节后移动相机、显露后景、改变曝光并做一次影响静态内容的编辑
- **THEN** 可信表面有正确历史贡献，显露及不可靠覆盖按既定规则使用当前数据。SSR 命中与未命中时的环境退路可区分。曝光换算一次，受影响历史从编辑后的首个合格输出重新建立

#### Scenario: Distinguish lens work, display filtering and UI
- **WHEN** 配对帧包含焦平面、近远亮点、超白、灰阶、细边、留边与已知覆盖率的 UI，分别启用景深和 Bloom 并比较实际 AA 输出
- **THEN** 两端的失焦方向、亮部扩散和调色符合对应参考。None 和 FXAA 的零抖动上游可核对，FXAA 只在显示阶段过滤，TAA 交付稳定 HDR。视口以显示线性值参与合成，窗口保留正确裁剪、方向和一次 sRGB 编码

### Requirement: Preserve editor results and completion ownership across backends

两端 SHALL 按实际接受的视图、窗口和请求身份交付拾取与截图，按有效 Shader 代及各自原生完成条件保护图资源、在途读回和关闭中的工作。通过结论 SHALL 有实际选择、解码文件、代际输出、复用及退休结果支持。

#### Scenario: Pick and export the same asymmetric scene
- **WHEN** 在有留边与非对称角标的主视口选择已知实例，再以新选择取代一笔未完成的拾取，并分别保存 SceneHDR、ViewOutput 与 FrameOutput
- **THEN** 两端选择正确且迟到结果不覆盖新意图。EXR 对应有效合成矩形及一次去预曝光的场景线性 RGB，视口 PNG 保留干净画布，窗口 PNG 保留实际 UI，各自尺寸、行序、色码和完成身份正确。截图成功不能代替窗口呈现证明

#### Scenario: Retain the working shader until replacement succeeds
- **WHEN** 在旧代仍有在途工作的开发会话中，先提交失败的 Shader 候选，再提供具有可辨颜色变化的兼容修订
- **THEN** 两端报告失败原因并继续使用上一有效代，完整修订在合格帧一致生效。可核对新旧颜色、使用票据及旧代最后使用后的释放

#### Scenario: Reuse bounded storage and close with outstanding work
- **WHEN** 旧输出仍被持有或设备尚未完成，后续请求遇到池容量限制，随后条件解除，并在另一笔工作仍在途时关闭
- **THEN** 两端均无提前覆盖、越限或错代读回。释放持有且实际完成后容量可安全复用。退出停止新发布并收拢在途工作，原生资源按有效设备或上下文的寿命释放，Vulkan 窗口还满足独立呈现退休条件

### Requirement: Qualify OpenGL and Vulkan costs on the same rendering hardware

双后端交付 SHALL 使用同一 Release 产品、相同实际渲染硬件和可复测的配置，分别记录 Forward、Forward+、Deferred 的同路径成本。计时 SHALL 来自正常主视图、编辑器合成与成功呈现的固定输入测量。每组 SHALL 满足已有匹配工作量与画质合同，登记候选、设备归属、输入、分辨率与有效矩形、同步及显示条件、预热、样本、缺样、误差依据和重测步骤。

结论 SHALL 分析 CPU 工作、主机提交、有效整图 GPU、呈现和其他等待的分布或对应轮次，列出渲染工作量、原生创建与上传、显存相关数据和不可用项。只有与实际证据相符的 API 和驱动差异才可归因。不同 GPU、不同质量、不同同步目标或无合格图像依据的数据 SHALL 单独说明，不得支持后端快慢结论，亦不得替代约定的同卡验收。

#### Scenario: Reproduce a qualified pair
- **WHEN** 同一显卡上的两个后端以相同路径、参考输入、有效质量、渲染和显示区域及匹配的同步目标完成稳态采样
- **THEN** 每端有独立的呈现和画质证据，能追溯实际灯集、扩展角色和退路，能从各自带票据的数据复算分布，辨明 API 工作落在图执行、提交还是呈现范围内

#### Scenario: Exclude a faster but unmatched run
- **WHEN** 一组数据取自核显而另一组取自独显，或一端关闭同步、降低画质、遗漏工作或缺少对应 GPU 计时
- **THEN** 保留可用原始结果、差异及缺口。失配组不进入等条件比较，缺失指标不产生相对收益。缺少本次必需的同卡对照时该项仍待验收

### Requirement: Deliver both selectable backends in each relocatable product

每份受支持的 Windows x64 Debug 和 Release 安装 SHALL 延续现有干净离线构建、独立前缀、单一产品入口、参考输入及授权范围，提供同一配置下两后端所用的全部正式 Shader 和基础 UI 资源。随包说明和许可 SHALL 覆盖实际链接、移植、生成、内嵌或分发的内容以及 Vulkan 接入来源，区分系统提供的运行时、驱动与开发工具。运行不依赖源码目录、开发工具、SDK、验证层、另一配置或历史缓存。默认及显式 OpenGL 启动 SHALL 保持独立于 Vulkan 运行时。

#### Scenario: Move a complete configuration out of the development workspace
- **WHEN** 用户只取得一个配置的安装目录，从无关工作目录启动默认、显式 OpenGL 和显式 Vulkan，并按需打开使用不同路径的场景
- **THEN** 在对应支持环境均由这一份程序和同一配置的资源完成初始化、实际渲染与关闭。能离线核对两端前提、选卡结果、使用步骤、软件和资产来源及许可。其它目录的同名文件不参与

#### Scenario: Detect an incomplete or contaminated delivery
- **WHEN** 本配置缺少一个仅按需装载的正式包，或随包缺少 Vulkan 接入所需通知、混入另一配置、测试材料或未获分发授权的资产
- **THEN** 缺包安装失败并可定位缺项，部分目录不得交付。其余不符合项阻止验收，不能以空编辑器启动或其它目录存在文件抵消

### Requirement: Verify installed workflows and publish the actual backend support matrix

交付验收 SHALL 在搬移后的各配置验证两个后端的实际启动、设备、呈现与退出，在可写 Release 副本中按后端验证打开参考场景、物理受光、编辑、另存、退出及重开。支持矩阵 SHALL 关联设备与窗口门槛、实测环境、有效配置、静态材质与编辑范围、明确拒绝和已知限制。每项证据 SHALL 区分本候选实跑、具备等价依据的复用、受控对照和未验证项。未满足的必需条件阻止交付验收。

#### Scenario: Reopen an edit using the installed renderer
- **WHEN** 用户在搬移后的 Release 副本分别用两个后端修改参考场景的可持久化灯光参数，另存新文件，退出后重新启动并打开各自保存的文档
- **THEN** 能核对选卡、实际呈现、修改值、模型及环境引用和重开的有效画面。四项原始参考输入不变，不依赖开发机工作区

#### Scenario: Separate loader failure from a supported default launch
- **WHEN** 当前系统没有可用的 Vulkan 加载入口，OpenGL 路径和相应硬件满足全部条件
- **THEN** 无参数和显式 OpenGL 可运行。显式 Vulkan 保留后端与失败阶段，退出 1 并释放已取得的资源，不切换后端。用户可按随包说明区分加载失败、驱动或选卡不符与资源缺失

#### Scenario: Bound a support claim by current evidence
- **WHEN** 旧报告只覆盖另一设备、程序、Shader 内容或配置，或仅有受控核显回退与故障输入
- **THEN** 矩阵说明哪些行为仍可按等价条件复用、哪些必须补测，未实测的机器和配置不增加支持承诺

### Requirement: Deliver the authorized editor icon set with the product

Physara 的源码归档、开发构建及每份 Debug 和 Release 安装 SHALL 覆盖已授权的 13 项图标。集合为 `physara`、`folder`、`file`、`scene`、`mesh`、`texture`、`light`、`translate`、`rotation`、`scale`、`panel`、`shortcut`、`info`。源码归档 SHALL 含对应原图。程序资源 SHALL 独立于可编辑项目，离线材料 SHALL 说明来源、使用授权与实际交付内容。其他素材的导出边界及四项参考输入保持不变。

#### Scenario: Build from a source archive and update one input

- **WHEN** 从本次源码归档在空目录离线构建，再替换一项图标输入并增量构建同一配置
- **THEN** 无需手工补文件即可使用全部图标，输出可核对到当前输入，单项更新后使用新内容。清单外的新增素材不因本次规则而被导出或部署

#### Scenario: Relocate a complete installation and reject missing inputs

- **WHEN** 分别搬移两种配置的独立安装，从无关目录启动，并另在隔离副本中以缺少必需图标输入的配置尝试交付
- **THEN** 完整副本使用自身资源，离线通知覆盖全部 13 项。缺项在构建或安装时可定位，不借用另一配置或历史文件完成交付，受损运行副本的文字退路不构成交付成功

### Requirement: Provide distinct development and installed default projects

Debug 与 Release 的开发构建 SHALL 默认使用本次配置的 Physara 源码项目，直接读取其 `Assets`，无需复制项目内容、改变工作目录或把构建机绝对项目根编入程序。默认项目的定位信息 SHALL 与本次构建配置一致，不依赖上次构建的遗留文件。两种安装均 SHALL 保留同一配置的产品、完整程序资源和原有授权范围，仅以搬移后的随包项目作为安装默认值。安装不得带入指向开发项目的定位信息、个人素材或最近记录。离线说明 SHALL 给出两种默认值、显式重选、相对引用和写入位置。

#### Scenario: Start a developer build outside the source tree

- **WHEN** 从独立构建树生成两个配置，在含干扰文件的无关目录启动，开发 exe 旁也有同名场景
- **THEN** 两配置默认显示本次源码项目，用原位置的参考场景、模型和 EXR 完成打开。修改项目素材无需重新部署，按现有打开或刷新规则读取，仍可显式选择 exe 旁的原项目

#### Scenario: Move the installed configuration away from its build

- **WHEN** 分别安装 Debug 和 Release 到独立空前缀，将完整副本搬至含中文和空格的目录，隔离源码和构建树后运行
- **THEN** 不指定项目时可使用本副本四项参考输入、程序目录的 13 项图标及同配置 Shader 包。另选项目不改变这些程序资源的来源。安装内容不含开发定位或其他未授权素材
