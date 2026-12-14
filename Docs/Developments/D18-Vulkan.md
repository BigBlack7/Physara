# D18 · Vulkan 后端

[初始开发总表](Developments.md#current-stage) · [覆盖索引](Coverage.md) · [历史编号](D18-D19-Extensions.md#dev-d19)

<a id="dev-d18"></a>
## 在同一渲染器中接入 Vulkan

**当前状态**　2026-12-14 已完结。D18-T01 至 D18-T08 全部验收归档，[D18 出口](#d18-exit)通过。前置为 [D17 与 M4](D16-D17-EditorAndDelivery.md#d17-exit)。后续工作从[迭代封面](../Iteration.md#current-stage)进入。

**范围**　复用 Scene、Shader、RenderGraph 与编辑器，保留 OpenGL 基线。依照[架构 7.8](../Architecture.md#vulkan)接入首个单 Graphics 队列的 Vulkan profile。按任务验证实际行为，未满足的硬件条件明确记录。可选高级特性归[迭代候选池](../Iteration/Backlog.md)，不作为本阶段前置或验收项。

<a id="d18-development-tier"></a>
**A 开发建议 M 档。** 设备能力、在途资源、呈现生命周期和整帧一致性需要联合验证。[D17 收尾时的建议](D18-D19-Extensions.md#d19-development-tier)保留当时的模型配置。开工时由维护者按[当前映射](AgentModels.md#model-mapping)调度。

| 任务 | 核心结果 |
|---|---|
| [D18-T01](#d18-t01) | 确定 Vulkan 源映射与设备基础 profile |
| [D18-T02](#d18-t02) | 实现 VulkanDeviceHost 与呈现生命周期 |
| [D18-T03](#d18-t03) | 迁移 Vulkan 资源与视图 |
| [D18-T04](#d18-t04) | 迁移 Vulkan 绑定、Shader 与 Pipeline |
| [D18-T05](#d18-t05) | 迁移命令、上传、barrier 与完成退休 |
| [D18-T06](#d18-t06) | 接通整帧图、UI 与窗口呈现 |
| [D18-T07](#d18-t07) | 核对 OpenGL 与 Vulkan 的渲染与能力一致性 |
| [D18-T08](#d18-t08) | 完成 Vulkan 成本、部署与交付 |

<a id="d18-t01"></a>
### D18-T01 · 确定 Vulkan 源映射与设备基础 profile

**职责位置：** RHI/Vulkan.hpp、RHI/Vulkan、Platform、ThirdParty。**前置：** 本阶段入口满足。**架构依据：** [7.8](../Architecture.md#vulkan)、[7.1](../Architecture.md#rhi)、[7.7](../Architecture.md#capabilities)。

- [x] 按[固定 NVRHI 源基线](../Reference/NVRHI_RHI_Vulkan_Analysis.md#n2)核对实际 Vulkan feature/extension/loader 与提交要求，记录命名和必要差异。
- [x] 选择并验证可覆盖现有基础 renderer 的设备/格式/样本/绑定 profile，保留不支持项的真实报告。
- [x] 补充构建与许可/部署依赖；不因接入 Vulkan 自动开启 RT、mesh、descriptor indexing 或 async queues。

**完成条件：** 需要的原生能力与上游实现一致，基础上层合同不通过新增后端特判来补洞。

**状态**　2026-12-12 已验收归档。Intel 与 NVIDIA 在 Debug、Release 均完成设备创建及单队列时间线提交。产品呈现与交换链退休由 T02 接续，非 coherent 可见性留待 T05 验证。[establish-vulkan-device-profile](../../openspec/changes/archive/2026-12-12-establish-vulkan-device-profile/proposal.md) · [主规格](../../openspec/specs/vulkan-device-profile/spec.md) · [设计](../../openspec/changes/archive/2026-12-12-establish-vulkan-device-profile/design.md) · [B2 签收](../../openspec/changes/archive/2026-12-12-establish-vulkan-device-profile/review-signed.md#b2-evidence) · [验收与归档](../../openspec/changes/archive/2026-12-12-establish-vulkan-device-profile/tasks.md#archive-close)

<a id="d18-t02"></a>
### D18-T02 · 实现 VulkanDeviceHost 与呈现生命周期

**职责位置：** Platform/VulkanDeviceHost.cpp、DeviceHost。**前置：** [D18-T01](#d18-t01)。**架构依据：** [7.8](../Architecture.md#vulkan)、[10.3](../Architecture.md#present)、[11.5](../Architecture.md#shutdown)。

- [x] 对照[现有宿主合同](../../openspec/specs/native-window-host/spec.md)区分共用窗口行为和 OpenGL 专属前提。实现 instance/device/queue 组合、surface/swapchain、acquire token、窗口状态和 native 宿主所有权。
- [x] 定义 acquire wait、render-finished/present 信号、out-of-date/suboptimal、零尺寸与重建协议。
- [x] 实现取消时消费 acquire 信号/处理图像的完整协议，区分渲染完成和呈现引擎已释放资源。

**完成条件：** 宿主可安全 acquire/取消/重建/退出，Engine 不获得 swapchain token 或平台原生类型。

**状态**　2026-12-13 已验收归档。NVIDIA KHR 路径通过 Debug、Release 的原生窗口取得、提交、呈现、取消、重建和关闭检查。Intel 当前驱动缺少配套维护扩展。设备与表面丢失使用受控对照，仅 EXT 路径未实测。产品选择与整帧接入留 T06。[implement-vulkan-window-presentation](../../openspec/changes/archive/2026-12-13-implement-vulkan-window-presentation/proposal.md) · [主规格](../../openspec/specs/vulkan-window-presentation/spec.md) · [设计](../../openspec/changes/archive/2026-12-13-implement-vulkan-window-presentation/design.md) · [B2 签收](../../openspec/changes/archive/2026-12-13-implement-vulkan-window-presentation/review-signed.md#b2-evidence) · [验收与归档](../../openspec/changes/archive/2026-12-13-implement-vulkan-window-presentation/tasks.md#archive-close)

<a id="d18-t03"></a>
### D18-T03 · 迁移 Vulkan 资源与视图

**职责位置：** RHI/Vulkan、Common/Validation。**前置：** [D18-T01](#d18-t01)、[D18-T02](#d18-t02)。**架构依据：** [7.8](../Architecture.md#vulkan)、[7.2](../Architecture.md#rhi-objects)、[1.3](../Architecture.md#shader-build)。

- [x] 迁移 Buffer/Texture/views/Sampler/Framebuffer、原生存储与映射，按公共资源描述和引用模型实现。
- [x] 对照公共接口验证格式/usage/range/对齐、视图兼容、内存/引用关系和初始资源状态，保持来源可追踪。
- [x] 补齐非 coherent 主机映射：按 nonCoherentAtomSize 对齐所需范围，CPU 写后条件 flush、GPU 完成后 CPU 读前条件 invalidate，并建立主机访问依赖；本工作包检查映射范围、对齐和主机访问操作，GPU 可见性随 D18-T05 的正式 copy/readback 链验证，像素 Draw 随命令链接入。

**完成条件：** 实际 Vulkan 分配、映射与主机读写有证据，原生对象和内存生命周期可解释。设备可见性在 [T05](#d18-t05) 验收。

**状态**　2026-12-13 已验收归档。Intel 与 NVIDIA 的资源、视图及主机读写通过 Debug、Release 验证，NVIDIA 完成窗口借用与按代释放。实机主机内存为 coherent，非 coherent 维护与设备丢失采用受控对照。GPU 可见性留 T05，整帧接入留 T06。[migrate-vulkan-resources-and-views](../../openspec/changes/archive/2026-12-13-migrate-vulkan-resources-and-views/proposal.md) · [主规格](../../openspec/specs/vulkan-device-resources/spec.md) · [设计](../../openspec/changes/archive/2026-12-13-migrate-vulkan-resources-and-views/design.md) · [B3 签收](../../openspec/changes/archive/2026-12-13-migrate-vulkan-resources-and-views/review-signed.md#b3-evidence) · [验收与归档](../../openspec/changes/archive/2026-12-13-migrate-vulkan-resources-and-views/tasks.md#archive-close)

<a id="d18-t04"></a>
### D18-T04 · 迁移 Vulkan 绑定、Shader 与 Pipeline

**职责位置：** RHI/Vulkan Binding/Shader/Pipeline。**前置：** [D18-T03](#d18-t03)。**架构依据：** [7.8](../Architecture.md#vulkan)、[7.2](../Architecture.md#rhi-objects)、[1.3](../Architecture.md#shader-build)。

- [x] 迁移 binding layout/set、descriptor 管理、canonical SPIR-V Shader 与 graphics/compute Pipeline，保持公开 Texture/Sampler 语义。
- [x] 验证 Shader ABI、layout/Framebuffer 兼容、缓存 key、动态状态和 descriptor 版本/保活的准备与所有权。在途更新与退休在 [T05](#d18-t05) 验收。
- [x] 对照固定上游行为和现有公共消费者完成有效/非法绑定、不同 sampler、PSO 和资源限额用例；GL lowering 不进入上层。

**完成条件：** 既有 Shader 包和绑定合同可在 Vulkan 建立有效 Pipeline，来源差异和真实能力可追踪。

**状态**　2026-12-13 已验收归档。Intel 与 NVIDIA 的 Debug、Release 均验证了描述符写入、图形与计算管线准备及执行前保活。离屏绘制仅验证剔面。命令、在途更新与完成退休留 T05，整帧接入留 T06。[migrate-vulkan-bindings-shaders-and-pipelines](../../openspec/changes/archive/2026-12-13-migrate-vulkan-bindings-shaders-and-pipelines/proposal.md) · [主规格](../../openspec/specs/vulkan-shader-pipelines/spec.md) · [设计](../../openspec/changes/archive/2026-12-13-migrate-vulkan-bindings-shaders-and-pipelines/design.md) · [B3 签收](../../openspec/changes/archive/2026-12-13-migrate-vulkan-bindings-shaders-and-pipelines/review-signed.md#b3-evidence) · [验收与归档](../../openspec/changes/archive/2026-12-13-migrate-vulkan-bindings-shaders-and-pipelines/tasks.md#archive-close)

<a id="d18-t05"></a>
### D18-T05 · 迁移命令、上传、barrier 与完成退休

**职责位置：** RHI/Vulkan CommandList/Queue/Upload/Queries。**前置：** [D18-T03](#d18-t03)、[D18-T04](#d18-t04)。**架构依据：** [7.8](../Architecture.md#vulkan)、[7.5](../Architecture.md#barriers)、[7.4](../Architecture.md#uploads)、[11.1](../Architecture.md#retirement)、[11.3](../Architecture.md#readbacks)。

- [x] 迁移图形/compute、copy/clear/indirect、staging、query 和公共状态转换；接入同一 GraphManaged 用途入口，copy 入口独立退出活动 rendering scope，不能依赖空 barrier 列表偶然触发退出。
- [x] 接续 T03 的主机映射和 T04 的描述符版本，验证真实提交/完成值、版本化上传、在途更新、绑定/资源引用与 native 删除；设备失效必须锁存 Fatal，Execute 返回后先检查再推进历史，停止新提交且不等待失败 ID。
- [x] 检查 producer/consumer、跨帧上传、释放后提交、coherent/非 coherent copy/readback 可见性、非紧密 row pitch、查询及设备失效退出；首发保持单线程录制，未来启用并行时先以每列表/线程 VCB 状态或原子游标解决共享 cursor，并审核其余共享字段，slot CAS 不能代替该协议。

**完成条件：** 已有 GL 合同用例可按 Vulkan native 行为验证，状态与寿命正确性不靠 deviceWaitIdle。

**状态**　2026-12-13 已验收归档。Intel 与 NVIDIA 的直接和 Validation 路径已验证离屏执行、图授权、跨批同步、主机读回、查询及按完成值退休。两卡均使用 coherent 内存，非 coherent 维护与设备丢失为受控对照。整帧、UI 和窗口信号接入留 T06。[migrate-vulkan-commands-and-retirement](../../openspec/changes/archive/2026-12-13-migrate-vulkan-commands-and-retirement/proposal.md) · [主规格](../../openspec/specs/vulkan-command-execution/spec.md) · [设计](../../openspec/changes/archive/2026-12-13-migrate-vulkan-commands-and-retirement/design.md) · [B5 签收](../../openspec/changes/archive/2026-12-13-migrate-vulkan-commands-and-retirement/review-signed.md#b5-evidence) · [验收与归档](../../openspec/changes/archive/2026-12-13-migrate-vulkan-commands-and-retirement/tasks.md#archive-close)

<a id="d18-t06"></a>
### D18-T06 · 接通整帧图、UI 与窗口呈现

**职责位置：** RenderGraph、Runtime、Editor/ImGui、Platform。**前置：** [D18-T02](#d18-t02)、[D18-T03](#d18-t03)、[D18-T05](#d18-t05)。**架构依据：** [7.8](../Architecture.md#vulkan)、[frame-flow](../Architecture.md#frame-flow)、[10.2](../Architecture.md#imgui-renderer)、[10.3](../Architecture.md#present)。

- [x] 在[同一产品入口](../../openspec/specs/runtime-lifecycle/spec.md)明确后端选择、无参数默认行为、隐藏运行及设备不可用时的诊断。把 acquire 的 RHI 目标/状态导入相同 Graph，在提交边界接入 wait/signal，按宿主协议 present。
- [x] 复用同一 UI RHI renderer、稳定纹理 ID、资源池和完成驱动 FrameSlot，核对 clip/viewport/winding 与 sRGB。
- [x] 验证主图失败/UI fallback、未提交取消、窗口最小化、out-of-date 和在途重建，不新增第二套渲染主循环。

**完成条件：** 唯一产品入口可选择 Vulkan 并启动完整编辑器，平台语义差异局限于指定边界。

**状态**　2026-12-13 已验收归档。默认 OpenGL，显式 Vulkan 可沿同一编辑器整帧图绘制并呈现。已在 NVIDIA 窗口核对正常帧、安全 UI、取消、回收及换代。设备和表面丢失使用受控返回。跨后端一致性留 T07。[integrate-vulkan-editor-frame-presentation](../../openspec/changes/archive/2026-12-13-integrate-vulkan-editor-frame-presentation/proposal.md) · [设计](../../openspec/changes/archive/2026-12-13-integrate-vulkan-editor-frame-presentation/design.md) · [B2 签收](../../openspec/changes/archive/2026-12-13-integrate-vulkan-editor-frame-presentation/review-signed.md#b2) · [规格同步](../../openspec/changes/archive/2026-12-13-integrate-vulkan-editor-frame-presentation/tasks.md#spec-sync) · [验收与归档](../../openspec/changes/archive/2026-12-13-integrate-vulkan-editor-frame-presentation/tasks.md#archive-close)

<a id="d18-t07"></a>
### D18-T07 · 核对 OpenGL 与 Vulkan 的渲染与能力一致性

**职责位置：** RHI、Renderer、Editor、Platform。**前置：** [D18-T06](#d18-t06)。**架构依据：** [12.1](../Architecture.md#tests)、[7.8](../Architecture.md#vulkan)、[conventions](../Architecture.md#conventions)、[8.7](../Architecture.md#opaque-shading)。

- [x] 比较 GL/Vulkan 三路径、目标 glTF 扩展、静态几何、阴影、透明/SSR、None/FXAA/TAA、镜头与最终显示。
- [x] 验证非零实例/索引、方向/深度、拾取/截图、热重载、资源池/在途退出及设备能力门槛。Vulkan 优先合格独显，允许合格核显，无合格设备时明确拒绝。按维护者 2026-12-14 确认，以 RTX 4080 Laptop 实机和缺项拒绝验证 Vulkan，分别登记能力下限与实际覆盖的 GPU、驱动和系统，不外推其他硬件。
- [x] 按数值格式/算法误差定义跨后端容差，明确不同 caps 导致的有效 profile，不伪造完全相同的硬件能力。

**完成条件：** 跨后端相同配置结果等价，后端差异不导致静默缺失功能或换一套物理模型。

**状态**　2026-12-14 已验收归档。Intel OpenGL 与 RTX 4080 Laptop Vulkan 的九组路径与 AA 配对在约定误差界内，已核对原生呈现及关闭。合格核显回退仅作受控流程验证。成本、部署与交付留给 [T08](#d18-t08)。[verify-opengl-vulkan-rendering-parity](../../openspec/changes/archive/2026-12-14-verify-opengl-vulkan-rendering-parity/proposal.md) · [设计与判据](../../openspec/changes/archive/2026-12-14-verify-opengl-vulkan-rendering-parity/design.md) · [最终验证](../../openspec/changes/archive/2026-12-14-verify-opengl-vulkan-rendering-parity/tasks.md#final-verify) · [验收与归档](../../openspec/changes/archive/2026-12-14-verify-opengl-vulkan-rendering-parity/tasks.md#archive-close) · [B2 签收](../../openspec/changes/archive/2026-12-14-verify-opengl-vulkan-rendering-parity/review-signed.md#b2) · [项目基线](../../openspec/specs/project-baseline/spec.md) · [Vulkan 窗口](../../openspec/specs/vulkan-window-presentation/spec.md)

<a id="d18-t08"></a>
### D18-T08 · 完成 Vulkan 成本、部署与交付

**职责位置：** Platform、Runtime、Editor 帧统计、各模块 CMakeLists、ThirdParty、Docs。**前置：** [D18-T07](#d18-t07)。**架构依据：** [12.2](../Architecture.md#benchmark)、[7.8](../Architecture.md#vulkan)、[12.3](../Architecture.md#project-docs)。

- [x] 在同场景/配置和可比设备上采集 CPU/GPU/提交/呈现/显存指标，解释 API/驱动差异。
- [x] 核对 Vulkan 依赖、许可、Shader 包、T06 的启动选择与错误诊断。按[产品交付合同](../../openspec/specs/project-baseline/spec.md)验证干净安装，复查 OpenGL 入口，更新用户说明及实际支持矩阵。
- [x] 核对两后端配置、性能比较条件和已知限制。长期设计变化按[文档职责](../Architecture.md#project-docs)处理。完成受影响行为的原生验证、规格同步与 change 归档。

**完成条件：** Vulkan 后端成为同一 renderer 的受支持实现，后续优化建立独立 change 而不改写已有完成记录。

**状态**　2026-12-14 已验收归档。B3 已签收全部 8 项整改。默认 OpenGL 与显式 OpenGL、Vulkan 均优先选择可核实的合格独显。RTX 4080 Laptop 已完成同卡测量、双配置搬移和两端编辑重开。实机、受控对照与未覆盖条件见[支持矩阵](../Build.md#backend-support)。

[measure-and-deliver-vulkan-runtime](../../openspec/changes/archive/2026-12-14-measure-and-deliver-vulkan-runtime/proposal.md) · [设计](../../openspec/changes/archive/2026-12-14-measure-and-deliver-vulkan-runtime/design.md) · [B3 签收](../../openspec/changes/archive/2026-12-14-measure-and-deliver-vulkan-runtime/review-signed.md#b3) · [同卡测量](../../openspec/changes/archive/2026-12-14-measure-and-deliver-vulkan-runtime/tasks.md#a2-cost) · [最终验证](../../openspec/changes/archive/2026-12-14-measure-and-deliver-vulkan-runtime/tasks.md#final-verify) · [主规格同步](../../openspec/changes/archive/2026-12-14-measure-and-deliver-vulkan-runtime/tasks.md#spec-sync) · [归档](../../openspec/changes/archive/2026-12-14-measure-and-deliver-vulkan-runtime/tasks.md#archive-close)

<a id="d18-exit"></a>
## D18 出口与初始开发结束

**2026-12-14 · D18 与 MV 双后端里程碑通过。** 8 个工作包的 8 份 change 均已归档，245 项 change 任务已完成，签收副本和对应主规格齐全。两端共用 Scene、RenderGraph、Renderer、Editor 和 Runtime，用户明确选择后端。默认仍为 OpenGL。

| 验收范围 | 已确认结果与限制 |
|---|---|
| [设备](#d18-t01)、[资源和视图](#d18-t03)、[绑定与管线](#d18-t04)、[命令和退休](#d18-t05) | Vulkan 1.3 单 Graphics 队列。核对设备能力与启用、资源及附件、Shader 与管线、录制提交、查询、读回和按完成值退休。Intel 与 NVIDIA 的离屏结果不扩大产品窗口支持范围。非 coherent 主机内存维护采用受控对照。 |
| [窗口](#d18-t02)与[编辑器整帧](#d18-t06) | NVIDIA KHR 路径验证取得、正常提交、呈现、取消、重建、安全 UI 和关闭。设备或表面丢失采用受控输入。Intel 当前驱动缺少窗口维护扩展，仅 EXT 路径未实测。 |
| [画质](#d18-t07)与[产品交付](#d18-t08) | RTX 4080 Laptop 上核实两端实际选卡、三路径与三种 AA 的九组输出、六组同卡成本及可搬移产品。多独显及仅核显回退为受控对照。性能结果仅适用于登记场景和同步条件。 |

[初始开发总表](Developments.md#current-stage)与本分卷留在原目录。按[封存流程](../Iteration/Workflow.md#initial-close)切换执行入口，未启动新任务或对外发布。
