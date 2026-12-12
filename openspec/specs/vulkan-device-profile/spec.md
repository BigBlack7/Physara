# vulkan-device-profile Specification

## Purpose

规定 Physara 如何为静态场景渲染器判定 Vulkan 基础设备是否适用，使原生宿主能够取得与具体设备、队列和创建请求一致的能力结果，维护者能够追溯来源、限制及验证范围。

## Requirements

### Requirement: Trace the Vulkan port and isolate native dependencies

Vulkan 接入 SHALL 可追溯到固定 NVRHI 提交、源路径与内容摘要、对应的 Physara 位置、命名规则、许可和非机械差异。记录 SHALL 区分本次交付、后续移植与排除项。实际采用的原生依赖 SHALL 有固定来源、保留范围、许可通知和部署前提。普通 Windows x64 构建 SHALL 可从仓库输入离线完成，不依赖本机 Vulkan SDK、预制库或参考快照参与编译。

#### Scenario: Audit an adapted entry
- **WHEN** 维护者核对一个已接入的设备入口和一个仅在参考代码中存在的扩展入口
- **THEN** 可按记录校验来源和差异，后者没有已实现声明。输入摘要不匹配时原对应关系不能计为验证通过

#### Scenario: Consume the project without a Vulkan development environment
- **WHEN** 在无 Vulkan SDK 和网络依赖的受支持构建环境分别消费通用 RHI、构建 Vulkan 基础组件和现有产品
- **THEN** Debug 与 Release 均可构建，通用 RHI 消费者无需原生头或加载库，现有 OpenGL 产品启动不要求可用的 Vulkan 运行环境

### Requirement: Evaluate one physical device and one graphics queue family

基础 profile SHALL 使用 Vulkan 1.3 或更高的可用核心接口，并分别确认加载环境、实例和物理设备的版本条件及所需入口。每个候选 SHALL 独立保留设备和驱动身份、实际能力、队列族索引与队列数。基础请求 SHALL 只选一个有可用队列且可承担图形、计算和传输的 Graphics 队列族。窗口候选还 SHALL 在同一物理设备和所选族上确认给定 surface 的呈现支持、所需实例扩展和设备交换链扩展。未查询具体 surface 时仅可给出设备侧结果。

#### Scenario: Reject a missing native prerequisite
- **WHEN** 加载器不可用、必要入口缺失或物理设备版本低于基线，即使另一层报告了更高版本
- **THEN** 返回对应阶段与具体缺项，无可用设备结论，不启动替代后端或改变已有 OpenGL 路径

#### Scenario: Keep queue and surface evidence local to the candidate
- **WHEN** 首个候选仅能由不同族分别完成图形和呈现，另一候选的一个族满足全部请求
- **THEN** 前者报告单队列条件不满足，后者按自身族索引取得资格。额外队列和跨设备拼接均不能补足前者

#### Scenario: Stop before unsupported surface queries
- **WHEN** 所有队列族的呈现支持查询均成功返回不支持
- **THEN** 报告此候选没有支持该 surface 的队列族，跳过 surface 能力、格式和呈现模式查询，保留设备侧结果

#### Scenario: Distinguish an unobserved surface from a supported one
- **WHEN** 已有合格的设备侧结果，但尚无目标 surface 的查询结果，或对该 surface 的查询失败
- **THEN** 分别保留未核实或查询失败及其原因，均不发布窗口可用结论

### Requirement: Limit device enablement to the verified baseline

基础创建请求 SHALL 覆盖时间线信号量、动态渲染、同步 2、多条索引间接绘制、非零首实例，以及透明合成与 TAA 标记双附件所需的独立混合（`independentBlend`）。请求 SHALL 仅包含选定范围需要且已获支持的功能和扩展。可选能力缺失 SHALL 按其消费范围报告。首发 SHALL NOT 自动启用 RT、Mesh、descriptor indexing、bindless、稀疏资源或独立 Compute/Copy 队列。

物理支持、创建请求、创建成功后的实际启用集合和后端已实现操作 SHALL 可分别查询或核对。只有与该次成功创建匹配的设备、队列、启用集合和必要分发入口齐备，才能把对应能力交给后续消费者。仅有声明、扩展名或非空函数地址均不能证明功能已启用。

#### Scenario: Fail a required feature despite version support
- **WHEN** 候选版本符合要求，但缺少一个必需功能，或创建请求漏掉一个已支持的必需功能
- **THEN** 指出具体功能及缺失发生在支持还是启用阶段，不交付通过基础 profile 的设备结果

#### Scenario: Keep optional capabilities disabled
- **WHEN** 同一设备还支持光线追踪、描述符索引以及额外队列
- **THEN** 基础请求仅使用选定的单队列及必要功能，可查的物理支持不会变成已启用或已交付的扩展能力

#### Scenario: Preserve a failed creation result
- **WHEN** 候选满足预检，但实际设备创建失败或成功后缺少必需的设备入口
- **THEN** 失败保留原生阶段、已知错误和候选身份，已取得的临时对象可安全释放，不留下可消费的半成品或上次成功结果

### Requirement: Qualify format support for the requested operation

格式判定 SHALL 对应实际格式、图像类型与视图要求、存储方式、创建标志、用途组合、尺寸、层、mip 和样本数。基础渲染使用单样本，SHALL 区分附件、混合、着色器读取、线性过滤、存储读写和传输的需要。二维、数组与 cube 的结果不得互相代用。窗口候选 SHALL 单独核对目标 surface 的格式与色彩空间组合和实际可用用途。未支持的组合、查询失败及尚未验证的操作 SHALL 有可辨结果。

#### Scenario: Separate allocation from sampling and transfer
- **WHEN** 同一格式可用作颜色附件，但目标组合缺少消费者所需的过滤、传输或组合创建能力
- **THEN** 单独附件结果保留，依赖该组合的请求明确失败并给出缺项，即使各单项查询曾分别成功

#### Scenario: Reject filtering that the operation forbids
- **WHEN** 请求深度线性 blit 或多样本线性采样，即使该格式公布了线性过滤位
- **THEN** 拒绝该描述，普通深度读取、单样本颜色过滤 blit 与多样本逐样本读取仍按各自用途判断

#### Scenario: Match dimensions and sample sets
- **WHEN** 同格式二维请求可用，但所需 cube、深度数组层数、mip 数或请求样本数超出对应能力
- **THEN** 仅满足实际条件的组合可用，受限组合报告请求与实测边界，多样本分配能力不扩大单样本产品范围

#### Scenario: Check the window color consumer
- **WHEN** 普通离屏 sRGB 纹理满足条件，而目标 surface 无匹配颜色组合或缺少窗口截图所需的传输源用途
- **THEN** 离屏能力仍可辨认，直接使用该窗口图像完成全部请求的候选不通过，并指出受影响的颜色或读回用途

### Requirement: Check the shared renderer against native limits

基础 profile SHALL 按同一设备上的实际消费者覆盖 Forward、Forward+、Deferred、编辑器合成与基础计算所需的限额。保持现有 canonical SPIR-V、逻辑 set、分离的纹理与采样器、寄存器类别和数值布局。判定 SHALL 同时核对布局可见阶段及集合合计的描述符数量、最高集合位置、缓冲范围与偏移对齐、附件数量及实际绘制和计算规模。活动资源与布局占用 SHALL 按各自规则计量。缺少必要条件时 SHALL 定位受影响角色和限额，不得静默丢弃资源、替换算法或由上层增加后端特例。

#### Scenario: Count ordinary material and pass bindings together
- **WHEN** 材质与光照布局各自未超限，但两者在同一阶段可见的采样器合计超过该设备上限
- **THEN** 该组合被拒绝，所需数、限额及阶段可查。满足边界的组合保留独立的纹理和采样器身份，同号的不同寄存器类别不合并

#### Scenario: Preserve a sparse set position and per-use limits
- **WHEN** 一个消费者只使用逻辑集合 3，或请求的缓冲偏移不满足当前设备对该绑定类别的对齐
- **THEN** 集合 3 按需要覆盖位置 0 至 3 判定，对齐按实际类别判定。仅按非空集合数量或缓冲总容量判断无法取得通过结果

#### Scenario: Compare actual fragment demand with the device limit
- **WHEN** 同配置片元包中活动存储资源与输出的合计峰值恰好等于设备上限
- **THEN** 该项通过，低于峰值才限制对应程序。未使用的额外过滤、存储原子操作和预算外容量观察不得抬高基础要求

#### Scenario: Reject an incomplete base renderer
- **WHEN** 一台候选可以创建基础 UI 所需资源，但缺少四个同时使用的核心 GBuffer 颜色附件或必需的间接绘制能力
- **THEN** 保留已满足的局部条件，完整基础 profile 拒绝并指出受影响的路径或操作

### Requirement: Bound native qualification to verified evidence

维护者 SHALL 能根据记录将基础准入结果追溯到本次输入、设备与驱动、请求、实际启用项、所选队列、受检资源条件和原生操作结果。通过项 SHALL 有真实设备创建及该队列时间线提交和完成观察的证据。失败、未覆盖和受控对照 SHALL 分开登记。Debug 和 Release SHALL 一致拒绝不满足合同的输入。基础结果不授予产品窗口呈现、资源读写、像素输出或跨后端一致性的验收资格。

#### Scenario: Observe a real queue completion
- **WHEN** 按合格请求在真实候选上创建逻辑设备，使用所选队列提交一个可识别的时间线信号并观察完成
- **THEN** 可核对创建与该次提交的身份、目标值和实得完成值，未提交、提交失败或完成未证实时不能记录为成功

#### Scenario: Report an unavailable hardware path
- **WHEN** 当前设备只有 coherent 的主机可见内存，或未提供可选的呈现维护功能
- **THEN** 按设备记录实际内存属性和呈现能力缺口，保留可独立验证的结果，未声称已验证非 coherent 可见性或交换链退休
