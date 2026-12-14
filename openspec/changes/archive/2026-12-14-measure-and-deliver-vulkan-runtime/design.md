# Design

## Context

[D18-T08](../../../../Docs/History/Initial.md#d18-t08) 从 `v2.0@51ef0a38d66059805e973ea133b09db40aee13a9` 的 [T07 签收结果](../2026-12-14-verify-opengl-vulkan-rendering-parity/tasks.md#final-verify) 出发。旧配对是 Intel OpenGL 与 RTX 4080 Laptop Vulkan，能证明登记场景的输出，不能证明 GL 已选独显。维护者本次明确要求渲染器始终优先使用高性能独显，个人验收机有合格独显。由此收紧[窗口选卡](specs/native-window-host/spec.md)，并显式修改[原 Vulkan 同组顺序](specs/vulkan-window-presentation/spec.md)。

[Runtime](../../../../Runtime/Main.cpp) 已有默认 GL 和显式后端选择。现有 [BenchmarkReport](../../../../Runtime/BenchmarkReport.cpp) 能分别交付 CPU 工作、整图 GPU、交换、图池和驻留数据，未独立测量宿主提交，物理显存标为不可用。[安装规则](../../../../Runtime/CMakeLists.txt) 已收集两端共用的运行包，随包[指南](../../../../Runtime/Runtime.md)仍以 OpenGL 为主，许可清单未覆盖 Vulkan-Headers。

## Goals / Non-Goals

**Goals**

- 在接受产品窗口之前确认实际渲染设备。以同一张 RTX 4080 Laptop 在两端的实跑作为这台机器的验收条件，不能仅靠一个配置标志、设备名称或枚举顺序通过。
- 保持现有 CPU、GPU 和窗口计时可追溯，补齐提交与适配器显存观察。使成本组能关联完整安装候选、质量见证和实际工作量。
- 两种配置各自可搬移，单一程序支持两个后端。[交付范围](specs/project-baseline/spec.md)覆盖用户入口、硬件限制、依赖、许可和故障处置。

**Non-Goals**

不改默认图形 API、渲染模型、Shader ABI、队列数量、呈现模式或 UI 布局。不加 GPU 型号白名单、用户选卡开关、运行中迁移、独立测量程序或系统设置写入。不做无基线的优化、旧基准改写或外部发布。

## Decisions

<a id="selection"></a>
### 1. Platform 在宿主就绪前做一次硬件选择

遵循[后端边界](../../../../Docs/Architecture/RHI.md#vulkan)。[DeviceHost](../../../../Platform/DeviceHost.cpp) 在主线程校验参数之后建立本次创建所需的适配器快照，GL 与 Vulkan 共享硬件分类、排序及拒绝原因。具体后端继续验证自己的实际设备。用于帮助和参数诊断的路径无需探查 GPU。对外只通过 [HostInfo](../../../../Platform/DeviceHost.hpp) 等已有值对象传递必要事实，原生对象不进入 Runtime、Editor 或公共 RHI。

1. 用 Windows [高性能枚举](https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_6/nf-dxgi1_6-idxgifactory6-enumadapterbygpupreference)获取系统偏好次序，记录原始适配器标识和枚举下标。按可用的 [DXCore 属性](https://learn.microsoft.com/en-us/windows/win32/api/dxcore_interface/ne-dxcore_interface-dxcoreadapterproperty)核对 InstanceLuid、IsHardware 和 IsIntegrated，排除软件、纯计算和不能确认属于本次图形候选的条目。Windows 接口和入口解析留在 Platform。按实际可用性查询，缺少某个可选接口时仍可使用其他可验证的原生事实，不能把一次枚举错误解释成没有独显。
2. 先分独显、核显两组。组内能完整对齐时采用系统高性能顺序，平级或缺少可靠顺序时按原生枚举下标稳定处理，保留使用了哪种依据。不能将部分排序和未匹配项混成非传递比较。只对同一设备的已验证映射评分，不能把同名、重复枚举或转译设备当成优先独显。系统偏好表达的是选卡顺序，绝对速度需通过实际工作量测量。按显存容量、厂商名字或型号字符串打分会误判共享内存或同名设备。
3. 维护者所说的“无显卡才核显”沿用 T07 的资格边界，即没有可用独显。没有枚举到独显或全部独显有逐项可追溯的普通准入拒因，才允许已通过全部要求的核显。**系统把 GL 分配到核显、无法确认身份、初始化中途出错均不能证明独显不合格。** 可以确定有更高优先级的合格卡时，不得在低优先级卡上发布正常帧。应用内容、UI 包等后续失败也不触发降卡。
4. 启动诊断保留后端、首因、偏好依据、候选原编号、实得设备及类别、可用身份来源和退路。只有实际就绪后发布成功。无合格设备退出 1，错误参数退出 2。生命周期服从[现有关闭顺序](../../../../Docs/Architecture/Lifetime.md#shutdown)，不在失效后换设备继续旧帧。

<a id="opengl-adapter"></a>
### 2. OpenGL 先请求，再核验当前上下文

[固定 GLFW](../../../../ThirdParty/glfw/src/win32_init.c) 已有导出 `NvOptimusEnablement` 和 `AmdPowerXpressRequestHighPerformance` 的条件分支。[当前静态目标](../../../../ThirdParty/CMakeLists.txt) 没有开启 `_GLFW_USE_HYBRID_HPG`。优先在该私有目标启用现成分支，检查 Debug、Release 最终 exe 导出名及值，避免重复定义与修改上游源码。仅为产品提供高性能偏好，不能以导出存在替代实际设备核验。[Windows 对应用的图形偏好](https://www.nvidia.com/content/Control-Panel-Help/vLatest/en-us/mergedProjects/3D%20Settings/Setting_the_Preferred_Graphics_Processor.htm)可能覆盖驱动面板选择。

[GlfwWindow](../../../../Platform/GlfwWindow.cpp) 建立 WGL 上下文，在 [InspectEnvironment](../../../../Platform/OpenGLDeviceHost.cpp) 有当前上下文后、创建资源设备前核验。保留 4.6 Core、双缓冲、格式和入口检查。优先按 [Khronos Win32 扩展](https://registry.khronos.org/OpenGL/extensions/EXT/EXT_external_objects_win32.txt)的可用性与入口读取当前 GL 设备 LUID 和节点，关联本次适配器。固定 GLAD 未声明该扩展，按需解析，禁止无条件发扩展查询。没有扩展时，只有能够由完整硬件清单、硬件加速上下文和实际驱动身份唯一确定且无冲突的设备才可采用。显示器归属、GL 字符串模糊匹配或偏好设置本身不足以消除歧义。GL 不为识别设备初始化 Vulkan。

WGL 返回的实际设备由系统和驱动共同决定。若当前进程拿到错误或无法确认的设备，不把创建相同上下文的盲重试当作切卡。先回滚，提示当前 exe 路径、目标和实得设备、在 Windows 图形设置中为此 exe 选“高性能”并重启。搬移后路径可能不同，要重新核验。不得静默修改注册表、要求用户禁用核显或在错误设备上继续运行。

<a id="vulkan-candidates"></a>
### 3. Vulkan 按实际候选降序尝试

[SelectDevice](../../../../Platform/VulkanDeviceHost.cpp) 当前按独显和其余设备稳定分组，同组取原顺序。将旧分组谓词改为一次读取每项的排序事实，保留原 `VkPhysicalDevice`、下标和绑定关系。[现有设备探查](../../../../RHI/Vulkan/Profile.cpp) 已能读取 [VkPhysicalDeviceIDProperties](https://docs.vulkan.org/refpages/latest/refpages/source/VkPhysicalDeviceIDProperties.html)。排序前只查询必要的物理设备属性，只有 `deviceLUIDValid` 为真时才使用 LUID 与节点，避免先创建全部逻辑设备或重复执行窗口资格检查。

沿原 OpenCandidate 逐个核对 Vulkan 1.3、功能与格式、同族 Graphics/Compute/Present、surface、swapchain maintenance、呈现 fence、未用图像释放与产品 depthClamp。每次普通拒绝沿原回滚路径撤销候选持有的对象，下一项重新取得自己的属性、限制和分发。所选队列、窗口、资源设备、计时和显存数据须同源。全部拒绝保留尝试顺序中的首因，设备或表面丢失立即停止。原有 [T07 选择对照](../2026-12-14-verify-opengl-vulkan-rendering-parity/tasks.md#a-device) 仍验证原编号与回滚，新增可区分性能次序倒置的对照。

<a id="statistics"></a>
### 4. 补充提交耗时和进程显存，不重定义历史统计

遵循[测量架构](../../../../Docs/Architecture/Lifetime.md#benchmark)和[统计增量](specs/render-frame-statistics/spec.md)。在 [Frame.cpp](../../../../Runtime/Frame.cpp) 现有 `host.SubmitPresentation` 调用前后用同一单调时钟取差。通过 [场景帧统计](../../../../Editor/Session/FrameStatistics.hpp)、[FrameStatistics](../../../../Runtime/FrameStatistics.cpp) 和 [Benchmark](../../../../Runtime/Benchmark.cpp) 传递一次有效值，随对应帧发布。局部结果不跨尝试复用，保留上一合格帧的身份。按现有采样资格过滤首个合格预热、采样和失败结果。

| 观测 | 归属和解释 |
|---|---|
| CPU 工作 | `cpu.workMs` 仍为 UI、场景准备、图声明、编译、执行五项之和。UI 子项不重复加，图执行限于原 ExecuteRenderGraph 区间。 |
| 提交 | 新增 `samples[].submitMs`、`summary.submit` 与 `scopes.submit`，仅计主机提交调用。排除 Close、PrepareSubmission、Present 和后续回收。GL 即时命令和驱动工作可能已在图执行中发生，[GL 提交](../../../../Platform/Presentation.cpp)还包含完成观察设置。[Vulkan 提交](../../../../Platform/VulkanPresentation.cpp)涉及原生队列与同步。不能用这一个值代表全部驱动开销。 |
| GPU | 沿用整图 TimerQuery，含实际编辑器合成。只计同一接受票据的有效结果。迟到归原行，缺样保留状态，禁止用 CPU 时间补齐或逐帧等待。 |
| 呈现与等待 | `presentWaitMs` 为本端实际交换调用的主机耗时，不代表扫描输出或呈现退休。另按 `hostRounds` 分列帧槽背压、窗口不可用、上传与节奏等待。 |
| 显存与资源 | 保留独立的图池逻辑字节、高水位、几何与材质页、纹理及环境驻留估计、上传池、原生创建与传输。引用有重叠，不求和为显存。 |

[Main.cpp](../../../../Runtime/Main.cpp) 在末个合格样本完成、停止新采样且尚未释放设备时，经 Platform 对实际设备做一次带时点的观测。选用 [操作系统进程显存记账](https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_4/nf-dxgi1_4-idxgiadapter3-queryvideomemoryinfo)，依实际适配器与节点分别查本地、非本地分组的 [CurrentUsage 与 Budget](https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_4/ns-dxgi1_4-dxgi_query_video_memory_info)。记录样本截止票据、观测阶段、来源、单位 B 和可用状态。这是进程在该时点的记账值，不推断帧内峰值或精确物理驻留。无法确定节点、接口不支持、部分查询失败或没有合格样本时，对相应项保留空值与原因。保留 `scopes.physicalVideoMemory` 的真实语义。放在测量区间外，避免额外逐帧开销或扰动调度。

[报告](../../../../Runtime/BenchmarkReport.cpp) 沿用版本 1 的增量字段策略，保留现有键、单位和含义。新增设备选择摘要及 `adapterMemory`，分组有独立状态。旧报告缺字段视为无此项证据。提交分布复用现有毫秒换算、中位数和最近秩 p95，偶数中位取中间两值均值，空集合计数 0、分位为空。旧版数据不可补零参与新指标。

<a id="cost"></a>
### 5. 先核实工作相同，再计成本

本次测量对象是已安装 Release 的正常编辑器图。复用 [D17 采样入口](../../../../Docs/Build.md#runtime-benchmark)与 [T07 九组的派生配方](../2026-12-14-verify-opengl-vulkan-rendering-parity/tasks.md#a-inputs)。在临时可写副本内由原参考文档移除 environment，保留三灯、正交相机、曝光、模型和变换，仅切换 opaquePath，AA 固定 None。包含 Deferred 可观测的 G0 路径。带环境原件仍用于安装编辑验收。派生文档不进入安装清单。

| 预登记条件 | 核对方法 |
|---|---|
| 配对 | 同次 Release 构建、同一完整包集和同一 Windows 启动周期，优先用有效 LUID 及节点交叉核对 RTX 4080 Laptop。身份不足时保留设备各自数据，不能借用旧 Intel 回执完成同卡要求。记录电源、显示器、驱动和负载条件。 |
| 最小成本组 | Forward、Forward+、Deferred 各一次双端配对，共 6 组。统一隐藏真实窗口 656×440，按 T07 预期画布 640×363、有效矩形 (78,0,484,363) 复核两端实得值。该组只代表此栅格。缩放或布局改变时按同一新条件重新登记配对及质量依据。 |
| 采样 | 每组使用 `--backend=opengl` 或 `--backend=vulkan`，加 `--hidden --width=656 --height=440 --benchmark-scene=Assets/Scenes/<路径>-none.scene.json --benchmark-warmup=120 --benchmark-samples=240 --benchmark-vsync=1`。路径为 `forward`、`forward-plus`、`deferred`。按合格呈现计数。GL 确认间隔 1，Vulkan 确认 FIFO 且 WGL 区间为空。同步请求相同不代表内部排队相同。 |
| 画质与工作量 | 依据 [T07 判据](../2026-12-14-verify-opengl-vulkan-rendering-parity/design.md#quality)核对实际来源、相位、曝光、灯与角色、扩展占比、Froxel 退路、图活性、HDR、D32、视口和窗口。GL 换卡后重取受影响见证。单独的图读回不得计入正式时间或分配。 |
| 结论 | 每组记录请求与实得帧数、有效数、各分布与缺样，输出 Draw、Dispatch、绑定、上传、分配及上述资源事实。可用 GPU 样本不足以支撑比较时单列缺口，整组无有效 GPU 时间不能算完成 GPU 成本验收。量化差异同时说明同步、驱动、图内工作与测量边界。不设未约定的加速阈值。 |

六组测量回答三条路径的同卡成本问题。另以同一安装候选核对 T07 的三路径 × None、FXAA、TAA 九组双端有效输出，能证明输入、内容、设备、驱动及观察条件等价的才复用。AA 证据用于支持矩阵，不要求把全部画质矩阵再做稳态计时。原 [OpenGL 基准](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#replay)保留其设备与关闭同步的历史口径。原始 JSON、复算和夹具限于 `build/artifacts/d18-t08/`。在本 change 留输入配方、实测摘要与限制，只有确需跨 change 复用的真实结果才整理到 Docs/Performance。

<a id="delivery"></a>
### 6. 用搬移后的同一候选验收

按[现有安装入口](../../../../Docs/Build.md#runtime-install)从空目录离线生成 VS 2022 x64 工程，使用静态 MSVC 运行库，先分别构建 Physara，再为 Debug 与 Release 安装到各自新前缀。沿用 [runtimePackages](../../../../Runtime/CMakeLists.txt) 与私有 RuntimeResources.hpp，交叉核对 Renderer 目标、EditorUi、运行头、安装路径和这次生成的内容与 ABI。T07 的 380 个带 product 标志的角色另加 EditorUi 是已知对照，不能以标志筛选、目录通配或固定数量代替逐项核对。缺包导致部分安装时，修复后另选空前缀重试。

- 核对 [Vulkan-Headers 固定快照](../../../../ThirdParty/README.md#vulkan-头文件快照)的版本、[LICENSE.md](../../../../ThirdParty/vulkan-headers/LICENSE.md)及 LICENSES 下的 Apache-2.0.txt、MIT.txt。在 [RuntimeNotices](../../../../Runtime/RuntimeNotices.md) 与安装规则补齐来源、通知和正文，复核 [NVRHI 移植](../../../../RHI/README.md#vulkan-profile)、已有组件和嵌入资源。只分发[四项授权参考输入](../../../../Assets/README.md#forward-参考场景)。不复制系统 loader、SDK、驱动、验证层、个人资产或工具缓存。
- 检查 exe 导入和运行时加载。保留 [VulkanLoader](../../../../Platform/VulkanLoader.cpp) 按需接入，OpenGL 冷启动不得解析 Vulkan 为前置。两配置搬到无源码依赖的路径，从无关工作目录验证默认、显式两个后端、实际设备、有效编辑器呈现和退出。不能用轮询上限、程序存在或空 UI 代替实际场景验收。
- Release 使用可写副本，两端分别打开原始场景，切到 Physical Lighting，修改同一灯的强度，记录前后值及画面，另存不同名称，退出重启并打开刚写入的文件。核对模型、环境与原件摘要。按[资源失败合同](../../../specs/runtime-lifecycle/spec.md)区分启动缺 UI、首次需用的场景包缺失和写入失败。缺 loader 等故障只用受控进程或现有证据，不改系统安装。
- [运行指南](../../../../Runtime/Runtime.md) 作为随包 Readme，说明可写位置、入口、选卡、搬移后系统偏好和故障处置。[构建说明](../../../../Docs/Build.md) 维护双端构建、依赖、可搬移布局与复测命令。支持表把硬件下限、设备实测、配置、受控与未覆盖分开，痕迹可回查 [T07 边界](../2026-12-14-verify-opengl-vulkan-rendering-parity/tasks.md#a-device)。[架构指南](../../../../Docs/Architecture/Lifetime.md#project-docs)仅在采纳长期技术合同或纠错时更新。

## Risks / Trade-offs

- **系统图形偏好可能覆盖产品提示** → 验收对象为实际执行设备。优先验证安装副本路径，发现错卡先给可操作原因。没有同卡运行就不签收同卡成本，不能用修改系统状态来掩盖缺口。
- **混合显卡、重复名称、软件实现或无效标识** → 标记证据来源和未知状态。单独处理无法排名与无法识别，前者可保留同类稳定顺序，后者不能冒充低端退路。
- **同步节奏掩盖 GPU 或提交成本** → 分列各区间、槽忙和样本量，结论限于实际配置。对异常先查输入漂移和缺样，仅对受影响组复测。
- **安装副本和构建树漂移** → 将源码差异、编译配置、包、许可、参考输入、命令、实得设备、运行结果绑定到同一候选。B 的注释若改变编译或 Shader 指纹，重建并核对受影响的证据。

## Migration Plan

先贯通选卡与诊断，再补统计，按完整候选安装、实测、复核。用户保留原工作区，改用独立可写前缀，配置和个人文档按原相对布局迁移。回退时切回留存的上一份完整前缀，不混用程序和包，不把回退结果算作新候选通过。

B 签收后 A 最终验证，按增量同步并归档。归档后再核对 [D18 出口](../../../../Docs/History/Initial.md#d18-exit)及[初始开发封存](../../../../Docs/History/Initial.md#initial-close)。未通过时保留未完成状态。仅在出口通过后切换工作入口，不移动历史 D 文档，不启动迭代、创建标签或发布。
