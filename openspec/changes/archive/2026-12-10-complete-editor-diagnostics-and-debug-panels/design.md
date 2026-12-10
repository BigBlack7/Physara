# Design

## Context

`Runtime::FrameStatistics` 已把普通接受帧、最近就绪 GPU 区间、图和池、Shader、阴影及 Froxel 按值交给 Editor。`Workspace.cpp` 在 Frame Statistics 内聚合大量行。帧槽忙主要由 Runtime 日志记录，`PresentWait` 已由 Platform 实测。Core 的诊断环目前没有面板消费者。图编译计划已拥有 Pass 顺序、用途范围、资源版本和物理槽生存期，现有快照只保留总量。

现有 Inspector、View Settings 和 Surface Preview 分别沿字段事务、View 接受回执及帧内 UI token 工作。资产缩略图按可见条目准备，已有 32 项、64 像素边长、4 个作业名额。预览和新诊断沿这些入口扩展。 [提案](proposal.md) · [UI 与会话](../../../../Docs/Architecture.md#editor-input) · [诊断](../../../../Docs/Architecture.md#diagnostics)

## Goals / Non-Goals

- 保持 owner → Runtime 值快照 → Editor 展示与需求的依赖方向。用实际接受或准备的身份解释统计、预算和降级。
- 在同一渲染图安全交付类型化预览，按当前可见范围限制诊断工作，并以配对样本验证主 View 质量和 UI 成本。
- D16-T07 承接整个编辑/关闭流程验证，D17-T02 承接通用测量入口。D16-T06 聚焦 Windows x64/OpenGL 产品链及主 View 的诊断能力。 [后续工作包](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t07) · [运行时测量工作包](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d17-t02)

## Decisions

### 1. 由现有事实 owner 发布，再按身份组合

延用 `Runtime/FrameStatistics` 与 `Editor/Session/FrameStatistics.hpp` 的值快照边界。新增字段跟随真实操作，界面从现有状态和回执组合文字。各类记录按下表保有独立的更新时点。Renderer 的统计从已准备工作集、绘制计划和所有权容器取得，沿已有循环或计数位置更新容量和高水位。Editor 只索引匹配目标和展示有界值。

| owner | 发布值与计量范围 |
| --- | --- |
| Runtime 宿主轮次与 Platform | `HostFrameInput.sequence` 标识当前取得状态、槽上限、全槽 `Retry` 轮次数及其有限事件等待。记录 `WaitForEvents` 实际 elapsed，按取得成功、槽忙或暂停分类。槽忙桶表示忙轮次的宿主事件等待。上传背压和等待来源独立显示。Platform 从实际交换回执发布 PresentWait，带对应的窗口提交和尝试结果。 |
| Editor、Renderer 与 Runtime | Editor 在工作区构建、DrawData 封存与 UI 准备层记录自身 CPU，UI 录制若作为子区间展示则归入 Graph Execute。Renderer 现有共享提取、View 准备/裁剪、Draw 构建、图声明/编译/执行各按真实边界取值。外层区间和子区间标清，UI 时间只覆盖实际 UI 工作。图级原生数和 View 的工作量沿原接受口径分别发布。 |
| RHI 原生设备与计时/读回 owner | 在现有 `GraphicsOperationCounts` 取差边界增加实际发出的 Dispatch，保留各原生操作的单位。空/被拒绝的命令按真实发行点核对。统计使用同一设备计数，避免在调用端推算。沿用 `FrameStatistics::Poll`、`ScreenTiming` 和读回 owner 的在途计量，新增容量、占用、跳采和失败值由原账本取得。 |
| Renderer、Shader 和图池 | 复用 ScenePreparation、Forward 驻留/编码、图池、Shader 代、当前阴影/Froxel 和已接受路由事实。缺项从 arena、Draw 存储和真正维护资源的缓存计数处发布。以对象数、条目、逻辑字节、驻留估计、当前用量或累计峰值标识口径。正在更新的预算与旧接受帧的资源事实分别标示。 |

正常接受记录按 Scene/View、内容及设置版本、布局、路径、Shader 代和提交票据确认。当前准备和拒绝带自己的输入身份，最新 GPU 以原票据发布。多项 GPU 在同一次合法轮询就绪时，每条匹配样本均交给实际采样消费者，面板的最新读数仍可选最大有效票据，历史以票据去重并填入对应位置。Ready 的零秒可保留，Pending、Skipped、Unavailable、Failed 使用状态。采用这条值通道可复用现有统计及既有输出流，避免二次遍历 Scene/资源来重建事实。

### 2. 工作区封存可见需求，面板负责本地展示状态

把诊断展示移到 `Editor/Diagnostics` 和对应 Panels，由 `Workspace` 固定面板表分发，保留 `Physara.FrameStatistics` 与 `Physara.SurfacePreview` 逻辑身份。新 Log、Render Graph 和 Resources 采用稳定 ID，缺省关闭。沿 `WorkspaceFrame` 与封存 UI 的可见需求传到 Runtime。窗口已展开、标签活跃且对应内容范围可见时才提交刷新意图。预览与缩略图还要匹配实际可绘的 Image 或条目；最终图 UI 读验证空裁剪。Runtime 在消费端去重、按时限更新供下一轮显示，隐藏后停止新增展示快照请求。采集分项计时继续由显式的现有控件或启动参数控制。

- Log 用 `Core::Diagnostics::ReadRecent` 的自持值和计数，复制失败保留可定位的上一批及当前失败。过滤结果在刷新或过滤值变化时更新，列表裁剪构建可见行。长条正文可按选中行展开有限详情。
- Render Graph 的轻量规模统计沿 `PublishGraph` 继续发布。一次可见刷新从当次被选中录制的 `CompiledGraphPlan` 及同代声明复制明细，存活 Pass 顺序、裁剪、用途、逻辑版本及存储首末使用沿编译器的事实取得。拒绝信息由实际准入路径发布，图明细回执只更新自己的图代。Editor 只持有有界数字和标签值，图资源的物理引用归编图/执行和设备退休。
- 统计曲线只在实际可见需求期间收集新展示点，按接受票据留有空点，迟到 GPU 只填仍保有的匹配点。重新显示标出采样间断。低成本数值快照、已有 worker 的完成和设备退休沿各自节奏执行。
- Inspector 继续复用固定模型版本、实际材质角色及跳过回执。被查灯用带代 `EntityHandle` 关联 `PreparedView::lights`、`ShadowPlan::lights` 的 `ShadowLightLink` 与已有接受阴影事实，在现有准备处摘取该选中目标的窄结果。View Settings 读当前 View 请求和匹配的 `CameraSnapshot`、`RenderedScene` 及效果回执，分别显示投影、曝光、路径、AA 和各效果实际配置。仅可定位到准备的阶段按准备展示。字段意图由现有 ActionRouter/EditorSession 入口处理。

按需生成明细让快照的存储成本可预期，面板切换仍可复用同一工作区和领域逻辑。

### 3. 通过窄来源和已有 UI 帧内绑定扩展类型化预览

选项沿现有单选 Surface Preview 请求和 `SurfacePreviewColor` token 传递。保持当前表面模式的请求和分辨率合同。新增通道的选择以通道、主 View 及面或级联表示，随后从实际正常计划中取得可采样来源。

| 源 | 接线及输出约束 |
| --- | --- |
| D32 与 `R8_UINT` | Reverse-Z 主深度沿现有 Surface Preview。TAA Validity 从 `ForwardOutput::taaValidity` 的当前写后版本读取，使用整数 `texelFetch` 和 TAA 已有位语义。按生产画布及有效矩形映射，使用同一帧普通颜色的 TAA 状态。 |
| 天空 cubemap | 复用 Forward 的天空资源及本图 `SceneGraphResources` 导入/上传版本。现有天空资源只有 mip 0，面序和方向沿 `EnvironmentBake`。采样从 RHI 现有 cubemap 单面二维子视图取得，图读取一个明确面和一层 mip，显示辐亮度映射仅作用在预览。 |
| 方向阴影 array | 从当前普通图 `ForwardOutput::shadowDepth` 及该 View 实用的方向组查级联到物理层，只准入已定义并处于本图合法读取范围的层。选择一层的 `Texture2DArray` 视图，以相对层 0 使用常规深度灰阶。 |

查看真实源范围、格式和设备能力后再声明 Preview Pass。新颜色使用图内线性单样本 `RGBA8_UNORM`，最长边按预算缩放并保持所选图像的比例，普通 View 保持自己的采样布局。使用 `PassPreparation` 从精确 `TextureRange` 建立采样绑定，只有本图结果经 `UiFrameBindings` 给 UI。预览回执按真实读/写存活及正常图的有效提交确认。换 Scene/View、布局、通道、面或层及源代时刷新占位状态。图拒绝或不匹配只报告相应原因，已发引用由原 FrameSlot/提交票据保活。Shaders 对应 `Engine/CMakeLists.txt` 和现有接口、产品包、ABI/变体及热重载路径按需接入，优先复用已核实的 RHI 视图用途。 [编辑图合同](specs/editor-frame-graph/spec.md) · [预览合同](specs/editor-viewport-output/spec.md)

在 `Runtime/Frame.cpp` 的录制前准入处理缺源、Shader 和预算。明确的预览专属拒绝可以直接选择占位。对来源不明的共享容量失败，复用现有候选比较边界，一次关闭该预览再以同一取得、View、效果、资产和读回意图检查到同一准入阶段。记录两次结果各自的候选身份，比较证明专属失败后使用占位的正常图。比较仍失败时继续按现有顺序归因并处理其它候选，保留拾取和截图各自的配额及回执。进入录制后沿已发前缀和宿主错误合同收拢。通过主 View 正常生产门控和精确导入避免诊断打开时额外触发 TAA、环境烘焙或新的阴影组。

### 4. 在目标 OpenGL 场景采用有界展示预算

以下为本包比较场景的产品初始上限。受设备或既有全局额度约束时公开实际可用额度及原因。临时容量耗尽以延后、截断、占位或跳采继续，沿所属请求的生命周期处理。

| 项 | 上限与推进规则 |
| --- | --- |
| 文本、日志、图明细 | 各可见刷新入口至少间隔 250 ms。首次显示可在允许时请求，重复显隐共用该间隔。Core 环保留现有的 1,024 条和有限正文。单次 Log 展示快照最近 256 条，显示复制/淘汰或截断口径。 |
| 帧历史 | 每会话有界 240 个用于显示的正常接受票据，覆盖明示的可见采样窗口，满后按时间淘汰最旧点。每个原票据只占一项，GPU 缺样保留断点。 |
| 图明细 | 每次采样最多 64 条 Pass、128 条资源、256 条 Use。保留一份当前采样，受限字段使用有界标签。总量来自轻量摘要和已有编译事实，容量不足标为截断。 |
| 材质/资源缩略图 | 复用 32 条、最大 64 × 64 RGBA8、4 个在途作业的既有额度。调度按实际可见条目去重和版本复用，单轮新需求受可用作业槽限制。失效、隐藏后的取消以及旧 draw 借用结束后的释放沿现有协议。 |
| 类型化预览 | 新增通道每候选至多一个转换，最长边 512 px，最大逻辑颜色载荷 1 MiB。通过现有图池和上传额度计入在录制与实际在途资源，超限回退按该预览原因展示。 |
| 采样与读回 | 整图计时沿现有最多 3 个区间，每候选最多借一个。显式分项计时沿现有最多 192 个区间并受原生名字额度约束。拾取和截图保留自己的有界槽及 staging/CPU 预算。超限单位、跳过和完成延迟来自各自 owner。 |

### 5. 在产品链比较面板成本

用同一 Release 构建、原生 OpenGL 设备和实际工作区，在相同布局下保持主视口可见，固定场景与资源 hash、相机、View 与窗口像素尺寸、实际路径/AA/效果及 Shader 代、灯和 Froxel/路由、VSync 及采样配置。隐藏组关闭诊断内容，可见组打开参与测量的统计、日志、图和资源内容，并记录一个实际可用的预览通道及实际可见范围。通过匹配像素见证确认两组的正常颜色、深度和工作范围，区分诊断加入的 UI 与 Preview 工作。每组拟用至少 120 个正常接受帧预热，记录之后 240 个正常接受帧及相应宿主轮次，实报有效 CPU/GPU 样本和缺样。测量用可重复的本地产品 replay 和既有统计输出，在 `build/d16-t06/` 保存实际输入、日志和证据。

CPU 工作、UI 构建、槽忙轮次及等待、PresentWait、整图 GPU、分配与上传等分别列样本数及适用的 median/p95。关联时使用原提交身份，停止时未就绪的区间记录缺样。隐藏组应观察到零新增昂贵展示工作，实际刷新和存储量须符合上限。时间结果报告实测差异及条件，遇缺样、不同质量或影响结论的波动时只追加对应的定向检查。 [测量合同](../../../../Docs/Architecture.md#benchmark) · [统计增量](specs/render-frame-statistics/spec.md)

## Risks / Trade-offs

- 晚到的查询值误填后继图 → 用原 Scene/View 和票据关联所有就绪结果，单列计时环状态及缺样。
- 预览使普通生产变重或抢占必需容量 → 对实际 live UI 做准入，复用当前生产者，按同一候选撤去预览复核。用真实像素和布局检查 culling 及退路。
- 图摘要和浏览器缩略图在标签切换时不断生成 → 在封存 UI 的实际可见边界发需求，限频并核对隐藏时的 owner 工作计数。资源清理仍随当前 Graphics 提交和 worker 结束推进。
- 取差、布局和请求在不同帧发生 → 核对来源的图代、Scene/View 版本与接受票据，展示历史时保留标识。

## Migration Plan

随现有 Editor 和 Shader 产品包部署。新面板沿现有 ImGui 停靠配置读写与初始显隐逻辑。旧工作区通过原窗口 ID 恢复。场景创作与保存沿共同事务和现有 JSON 边界运行。运行中可从 View 菜单撤去诊断需求并使用同一工作区，已在途工作完成后由各 owner 收拢。
