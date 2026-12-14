# Physara 初始开发计划

<a id="current-stage"></a>
## 当前阶段

**D18 · Vulkan 后端。** [D17 与 M4](D16-D17-EditorAndDelivery.md#d17-exit) 已验收。[D18-T01 · 源映射与设备基础](D18-Vulkan.md#d18-t01) 已验收归档。[D18-T02 · VulkanDeviceHost 与呈现生命周期](D18-Vulkan.md#d18-t02) 已验收归档。[D18-T03 · 迁移 Vulkan 资源与视图](D18-Vulkan.md#d18-t03) 已验收归档。[D18-T04 · 迁移 Vulkan 绑定、Shader 与 Pipeline](D18-Vulkan.md#d18-t04) 已验收归档。[D18-T05 · 迁移命令、上传、barrier 与完成退休](D18-Vulkan.md#d18-t05) 已验收归档。[D18-T06 · 接通整帧图、UI 与窗口呈现](D18-Vulkan.md#d18-t06) 已验收归档。[D18-T07 · 核对 OpenGL 与 Vulkan 的渲染与能力一致性](D18-Vulkan.md#d18-t07) 已验收归档。下一项为 [D18-T08 · 完成 Vulkan 成本、部署与交付](D18-Vulkan.md#d18-t08)，待维护者调度。Vulkan 尚未交付。

[阶段任务与前置](D18-Vulkan.md#dev-d18) · [A 开发建议](D18-Vulkan.md#d18-development-tier) · [审查问题单](../CodeReview.md) · [构建与安装](../Build.md) · [后续迭代规划](../Iteration.md#current-stage)

初始开发共 **19 个 D、108 个 T**。D00–D17 的 100 个 T 构成 OpenGL 基线，D18 的 8 个 T 接入 Vulkan。原可选高级特性保留在[候选池](../Iteration/Backlog.md)。查旧提案时按[旧编号对照](D18-D19-Extensions.md)识别主题。

## 1. 开发主线与范围

Physara 面向静态场景，使用只读 glTF/GLB 模型和可继续编辑的 JSON 场景。灯光、材质、相机与静态物体可编辑。动画播放、骨骼、蒙皮及形变不在初始范围内。产品通过一个带编辑器的 Runtime 启动。架构中的[一帧数据流](../Architecture.md#frame-flow)与开发顺序分别编号。

| 里程碑 | 达成阶段 | 可实际观察的结果 |
|---|---|---|
| M0：正式帧骨架 | D05 | Shader/RHI 原生测试通过，带编辑器程序通过 Graph 合成 UI 并呈现，图失败有安全退路 |
| M1：可用物理切片 | D07 | 可导入 glTF 模型、加载 JSON 场景并基础编辑，以物理 Forward、灯光、IBL、曝光和正式显示链显示 |
| M2：三路径骨架 | D11 | 静态几何与阴影已共用，Forward、Forward+、Deferred 在当前已启用配置下原子切换且 HDR 可比 |
| M3：完整渲染能力 | D15 | 目标材质/透明/屏幕效果与时域镜头闭环，三路径共享 None/FXAA/TAA 基础 profile |
| M4：OpenGL 基线交付 | D17 | 编辑/保存/重导入/拾取/截图/诊断与压力验收完整，可重建和部署 |
| MV · 双后端验收 | D18 | 同一上层渲染器通过 Vulkan 原生、整帧一致性、呈现寿命和部署验收，保留 OpenGL 已声明范围 |

M4 已于 2026-12-12 通过。[最终证据与限制](../../openspec/changes/archive/2026-12-12-deliver-rebuildable-opengl-runtime/tasks.md#m4-exit) · [运行指南](../../Runtime/Runtime.md) · [画质与成本基准](../Performance/OpenGLQualityCostBaseline.md)

目标 glTF 材质扩展属于基线。Deferred MSAA、bindless、GPU Froxel producer、异步多队列、heap aliasing、RT、mesh、sparse、自动曝光、运动模糊及其他显示输出需另行确认需求。游戏框架、脚本系统、任意材质图和自研 UI 工具包不属于既定产品范围。

## 2. 工作包与交付

### 2.1 三层任务结构

D 表示一个可集成的阶段，T 表示可独立验收的工作包，包内清单给出必需行为和边界。执行时同时满足阶段入口与 T 前置。前置相同的任务可由维护者调整顺序。已验收编号和事实保留原意。

### 2.2 change 的准备与追踪

按[任务范围规则](../Iteration/Workflow.md#change-scope)从一个目标进入 OpenSpec。T 记录范围、前置、架构锚点、状态和 change 链接。具体方案、检查与证据保存在 change 中。历史记录按下表进入对应分卷查阅。

### 2.3 每项统一的完成门槛

逐项核对包内完成条件与[统一验收要求](../Iteration/Workflow.md#acceptance)。独立审查、最终验证、主规格同步与归档完成后再确认 T。D 的出口还需满足整阶段的集成与验收条件。

## 3. 阶段索引

| 阶段 | 性质 | 入口 | 工作包 | 交付目标 |
|---|---|---|---|---|
| [D00](D00-D02-Foundation.md#dev-d00) 建立可重建的工程与开发基线 | 基线 | 工程起点 | 4 | 形成轻量、可干净配置和构建的 2.0 工程，确认资源归属与依赖来源。 |
| [D01](D00-D02-Foundation.md#dev-d01) 建立 Core 与窗口宿主的可靠寿命 | 基线 | [D00](D00-D02-Foundation.md#dev-d00) | 4 | 获得可采集输入、处理尺寸变化、正确退出的真实 GL 4.6 窗口与最小基础设施。 |
| [D02](D00-D02-Foundation.md#dev-d02) 移植 RHI 合同并实现原生资源 | 基线 | [D01](D00-D02-Foundation.md#dev-d01) | 5 | 保留 NVRHI 完整公共谱系，先实现基础 OpenGL 资源与可验证的设备/资源生命周期。 |
| [D03](D03-D05-FramePipeline.md#dev-d03) 打通 Shader ABI 与第一次原生绘制 | 基线 | [D02](D00-D02-Foundation.md#dev-d02) | 5 | 从统一 Shader 输入到 RHI Pipeline、Draw、提交票据和像素读回形成首条 GPU 纵向链。 |
| [D04](D03-D05-FramePipeline.md#dev-d04) 建立带编辑器的可呈现程序 | 基线 | [D03](D03-D05-FramePipeline.md#dev-d03) | 5 | 让唯一 Runtime 真正启动 Editor，打通 UI 输入、RHI 绘制、窗口末端复制和有界帧槽。 |
| [D05](D03-D05-FramePipeline.md#dev-d05) 让整帧经 RenderGraph 执行 | 基线 | [D04](D03-D05-FramePipeline.md#dev-d04) | 5 | 将上传、测试视口、UI 与窗口输出纳入同一声明、编译和执行链，建立图正确性及失败退路。 |
| [D06](D06-D07-SceneAndForward.md#dev-d06) 接入标准资产、场景与首个真实视口 | 基线 | [D05](D03-D05-FramePipeline.md#dev-d05) | 7 | 把 glTF CPU 数据、Scene、只读准备、GPU 驻留与 Forward 几何连到现有编辑器帧图。 |
| [D07](D06-D07-SceneAndForward.md#dev-d07) 形成可用的物理 Forward 渲染器 | 基线 | [D06](D06-D07-SceneAndForward.md#dev-d06) | 6 | 完成核心 metallic-roughness、物理灯光/相机、IBL 和正确显示，使后续路径有统一的参考输出。 |
| [D08](D08-D11-RenderPaths.md#dev-d08) 完善准备、资源预算与执行能力 | 基线 | [D07](D06-D07-SceneAndForward.md#dev-d07) | 8 | 在现有可用画面的基础上完成大场景所需的增量准备、批处理、图资源池、完整基础 GL 命令和热重载。 |
| [D09](D08-D11-RenderPaths.md#dev-d09) 实现完整基础阴影链 | 基线 | [D08](D08-D11-RenderPaths.md#dev-d08) | 5 | 将保守阴影 CPU 计划、资源预算、静态几何/遮罩绘制及 Hard/PCF 采样接入共享灯光模型。 |
| [D10](D08-D11-RenderPaths.md#dev-d10) 实现 CPU Froxel 与 Forward+ | 基线 | [D09](D08-D11-RenderPaths.md#dev-d09) | 5 | 保持物理模型不变，以 Filament 式 CPU Froxel 改变局部灯候选集合，形成第二条可切换路径。 |
| [D11](D08-D11-RenderPaths.md#dev-d11) 接入 Deferred 并完成三路径切换骨架 | 基线 | [D10](D08-D11-RenderPaths.md#dev-d10) | 5 | 实现紧凑核心 GBuffer、扩展表面辅助合同和共享 deferred lighting，保持完整上下游一致。 |
| [D12](D12-D13-Materials.md#dev-d12) 完成标准不透明材质扩展 | 基线 | [D11](D08-D11-RenderPaths.md#dev-d11) | 6 | 沿标准 glTF 扩展、共享物理库和 ForwardExtension 路由逐项闭环，控制组合与能量近似。 |
| [D13](D12-D13-Materials.md#dev-d13) 完成透明覆盖和物理透射 | 基线 | [D12](D12-D13-Materials.md#dev-d12) | 6 | 把核心 alpha blend 与 transmission/volume/dispersion 放入统一 HDR 合成，维持表面、历史和选择语义。 |
| [D14](D14-D15-ImagePipeline.md#dev-d14) 接入屏幕空间遮蔽、接触阴影与 SSR | 基线 | [D13](D12-D13-Materials.md#dev-d13) | 5 | 在完整表面上接入三路径共享屏幕效果，并随 SSR 首次建立独立 ReflectionHdr 与成对历史深度。 |
| [D15](D14-D15-ImagePipeline.md#dev-d15) 完成时域、镜头和显示链 | 基线 | [D14](D14-D15-ImagePipeline.md#dev-d14) | 7 | 把 HDR 合成、基础高度雾、TAA、物理 DoF、Bloom 和完整显示设置组织为唯一后处理链。 |
| [D16](D16-D17-EditorAndDelivery.md#dev-d16) 完成编辑、持久化、读回与诊断闭环 | 基线 | [D15](D14-D15-ImagePipeline.md#dev-d15) | 7 | 在已接入的编辑器基础上补齐日常创作/调试流程，闭合资产变更、场景保存、GPU 结果消费和资源卸载。 |
| [D17](D16-D17-EditorAndDelivery.md#dev-d17) 完成 OpenGL 基线验收与可复用性能基准 | 基线 | [D16](D16-D17-EditorAndDelivery.md#dev-d16) | 5 | 对已逐步验证的系统执行整体交付验收，确认支持矩阵、可重建运行包、质量与资源预算。 |
| [D18](D18-Vulkan.md#dev-d18) 在同一合同下接入 Vulkan | 初始开发收尾 | [D17](D16-D17-EditorAndDelivery.md#d17-exit) | 8 | 在既有入口验收 Vulkan 与 OpenGL 的真实支持范围、质量与交付。 |

## 4. 分阶段工作清单

上表链接直达分卷。各 T 的前置、完成条件及 change 引用以分卷为准。查阅早期记录可从[首次全仓审查](D00-D02-Foundation.md#baseline-review)进入。

## 5. 全功能与工程覆盖核对

[覆盖索引](Coverage.md)按架构单元、glTF/profile 和工程目录列出初始任务。后续迭代在各自计划中登记受影响的合同。

## 6. 实施过程中怎样维护本计划

A 启动、交接和完成任务时，更新相应 T 与顶部当前入口。近期状态只保留在用目标和下一动作。维护者手动调度独立会话，见[交接职责](../Iteration/Workflow.md#handoff)与[模型映射](AgentModels.md#model-mapping)。

[D18 出口](D18-Vulkan.md#d18-exit)通过后，按[初始开发封存步骤](../Iteration/Workflow.md#initial-close)在原目录标明已完结，由 [Iteration.md](../Iteration.md#current-stage)接续。阶段分界不要求发布。
