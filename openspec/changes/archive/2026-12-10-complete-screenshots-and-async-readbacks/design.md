# Design

## Context

D16-T05 的用户行为见[提案](proposal.md)。现有 `Runtime::DeclareFrame` 从 `ForwardOutput` 取得干净视口色，再用 Editor 的 `BuildGraph` 把叠加和 UI 写入 Host 取得的 `PresentColor`。OpenGL 在图尾交接之后读取该纹理并准备后缓冲，窗口交换单独结算。正常主 View 生产仅在实际 UI 消费时进入图，诊断及回退能走自己的颜色入口。 [帧编排](../../../../Runtime/Frame.cpp) · [View 生产出口](../../../../Engine/Renderer/Paths/Forward.hpp) · [平台交接](../../../../Docs/Architecture/Output.md#present)

D08 已交付单样本颜色对 Read staging 的原生复制和真实 pitch。D14 的 `FrameStatistics` 与可选 `ScreenTiming` 分别轮转 Frame 和 Pass 的 TimerQuery。D16-T04 的 `PickReadbacks` 已经在宿主后续轮从 Graphics Event 取得完成。截图需要把这些原语用于多行、有文件消费端的图像结果。 [传输](../../../specs/opengl-immediate-transfer/spec.md) · [查询](../../../specs/opengl-completion-queries/spec.md) · [拾取读回](../../../../Runtime/PickReadbacks.cpp) · [统计 owner](../../../../Runtime/FrameStatistics.hpp)

## Goals / Non-Goals

**本包目标**

- 在已有产品帧上增加显式来源和异步截图交付，以本次复制实际接受和退休为 GPU/CPU 交接边界。
- 保持 Editor 的用户意图与状态、Runtime 的设备侧读回和 Core CPU 作业之间的单向依赖。范围见[截图规格](specs/editor-screenshot-capture/spec.md)和[帧图增量](specs/editor-frame-graph/spec.md)。

**后续工作归属**

- D16-T06 负责完善诊断面板与查询预算展示，D16-T07 负责所有编辑功能及失败关闭组合的阶段验收。当前包验证截图、计时和本次新增的关闭责任。 [开发分工](../../../../Docs/History/Initial.md#d16-t06)

## Decisions

<a id="request-and-identity"></a>
### 1. 通过 Editor 动作发出不同来源的请求

在 `File > Capture Screenshot` 提供三个来源，沿用 Workspace 的菜单、会话动作及启用条件。Editor 接收值类型状态和结果，呈现各笔活动请求、取消操作及有界的最近结果。Runtime 独占准入、staging、事件查询和 CPU 作业。每笔截图有独立递增身份，依次调度最早可用的合格请求，每张正常图最多录制一次截图复制。满额的点击给出忙原因，已受理的请求继续按自身身份完成。拾取仍按最新选择意图结算。

主 View 请求绑定当前文档、主 View 和像素兼容的目标布局，两个场景动作只使用普通 Direct Lighting 或 Physical Lighting 分支。窗口请求绑定应用窗口及其 framebuffer 配置。正常帧可用时，记录此次匹配的颜色角色、View/Scene 与当前输出代，或 WindowId、`PresentationToken` 对应的目标代和取得号，同时冻结像素范围、格式和来源元数据。输出代或取得号追溯这一次复制。同一视口或窗口继续正常逐帧生成新图像时，其临时资源代照常轮转，不能用逐帧变化的输出代或帧槽索引判定已捕获结果过期。文档切换、View 替换、图像布局或窗口像素配置失效，由输入和发布边界撤销对应请求的资格。相机或曝光的普通变更按各自在源帧的值归档。 [输入归属](../../../specs/editor-session-input/spec.md) · [View 输出代](../../../../Engine/Renderer/View.hpp) · [窗口取得](../../../../Platform/Presentation.hpp)

<a id="graph-sources"></a>
### 2. 从实际生产版本读取三种不同的颜色

| 请求 | 本帧图内来源 | 复制范围与文件 |
|---|---|---|
| `SceneHDR` | 主路 `ForwardOutput::composite->hdrColor`。完成物理合成中的天空、适用折射和排序 BLEND 后，进入高度雾、TAA、景深、Bloom 与显示变换前。使用 `source.camera.exposure.preExposure` | `source.layout.rect`，含矩形偏移，以渲染有效区尺寸写 EXR |
| `ViewOutput` | 主路 `ForwardOutput::display.Color()`。经过当前显示 profile、实际启用的 AA 与最终空间输出，早于 Overlay/UI | `displayLayout.outputExtent` 完整画布，保留定义的留边，以输出像素尺寸写 PNG |
| `FrameOutput` | 当前取得的 `PresentColor` 经正常 `PreparedUiFrame::BuildGraph` 合成写入后的版本 | `PresentTarget::extentPixels` 全客户区，含实际合成界面，以 framebuffer 物理像素写 PNG |

`SceneHDR` 的选择依据是阶段 9 从 `CompositeOutput` 开始。在已交付的显示比较规格中，`displayHdr` 是显示变换实际读取的、可能含 TAA 或镜头效果的另一个颜色角色。本包以各自的生产边界使用两者。View 截图仅复用有真实视觉消费者的正常主路，隐藏或全裁剪时保持场景裁剪。FrameOutput 依赖当前正常 UI 合成，主视口不可用但普通 UI 仍在绘制时也能使用。安全 UI 的旧场景或退路帧仍遵守各自接受规则。拷贝 `PresentColor` 可获得应用实际合成像素，并复用图内同步，窗口装饰和原生交换属于 Platform 的下游边界。 [后处理起点](../../../../Docs/Architecture/Output.md#stage-9) · [显示比较合同](../../../specs/display-post-processing/spec.md) · [编辑与呈现边界](../../../../Docs/Architecture/Output.md#stage-10)

用 `ForwardOutput::source` 的实际预览模式、级数和局部灯身份识别生效的诊断。诊断请求回退到常规受光时仍可捕获。View 确定空场景、占位或 Forward 准备硬拒绝时，将具体原因交给仍待取源的主 View 请求。冷启动占位和安全 UI 复用旧色时沿用同一规则。等待帧槽、Shader、环境或驻留时，合格请求仍按自身身份排队。已经取得本次复制的请求继续按其冻结来源结算。 [来源规格](specs/editor-screenshot-capture/spec.md#requirement-request-a-specific-screenshot-source-from-the-editor)

准备或图准入明确硬拒绝，且本轮采用安全 UI 时，Runtime 给尚待取源的窗口请求交付退回原因并释放槽位。普通 UI 的占位仍可截图。等待帧槽、Shader、环境、驻留、上传或池中现有工作释放时，保留合格的窗口请求。UI 从 Runtime 的单笔结果显示原因，资格随本轮候选判断。 [窗口来源规格](specs/editor-screenshot-capture/spec.md#scenario-resolve-a-window-request-during-a-hard-safe-ui-fallback)

按请求在对应版本声明单 mip、单层、单样本颜色的 `CopySource` Use 和 Readback 根。Pass 通过其 `PassResources` 使用精确源和矩形，拷贝到外部同格式 Read staging 的左上。FrameOutput 与 `Presentation` 导出可同图共存，图尾仍按原导入资源终态归还 `PresentColor`。图内直接依赖能精确保活原生产版本，CPU 跨帧只保存请求、元数据和 staging。加截图前核对真实格式、尺寸、端点容量和已知复制资格。可恢复的截图专属拒绝在 Open 前撤去该请求。截图读取消费增加附件存活或占用并引发容量拒绝时，先保留其余候选，至多重建一次去掉截图的正常图，再依实际准入结果决定是否进入现有回退。Open 后任何命令失败用已有前缀和受控退出路径收束。 [图读回权限](../../../specs/render-graph-execution/spec.md#requirement-schedule-staging-readback-with-existing-graph-permissions) · [正常输出接受](../../../specs/editor-frame-graph/spec.md#requirement-publish-only-accepted-graph-outputs)

图封存、编译或池准入拒绝时，用同一次取得及同一组其它消费者重建对照图。仅在对照图通过录制前准入后，将该次拒绝交给原截图请求。对照图仍拒绝时，正常图沿已有路径退让其它工作，截图保留身份至后续正常帧。端点创建或截图 Pass 声明的直接失败已有明确归属。撤回候选时，Forward 释放已有的合并上传载荷并重新开放声明，纯 UI 候选可直接重建。 [图准入规格](specs/editor-frame-graph/spec.md#requirement-admit-screenshot-work-separately-from-required-frame-work)

<a id="readback-lifecycle"></a>
### 3. 用本次提交推进有界读回并分离计时

在正常图成功执行实际复制、Close 成功且 Host 回执接受有效完整颜色后，立即在下一笔 Graphics 提交前 Set EventQuery。已取得的原票据用于读回和退休关联。交换结果按现有呈现合同单独结算。后续宿主输入轮先应用取消及来源失效，再用零等待查询推进可消费的截图，即使这轮无可用帧槽也处理。完成时 Map 实际 staging 整级，按 `rowPitch` 跨本地行，用逻辑复制范围宽度计算每行所取字节。只拷已定义行，检查尺寸、行跨度和可表示字节数，成功 Unmap 后才让 CPU 作业接手。允许同格式、已安全退休且容得下新复制范围的较宽 staging 复用。这样可以沿产品路径产生 `rowPitch > logicalRowBytes`，仍由定义过的左上区域确定文件像素。

截图以最多三个占用中的请求记录为起点，分别约束在途 staging、拥有型原始像素及编码交付。一次宿主轮最多向编码端移交一帧图像。单笔原始像素最多 64 MiB，Runtime 直接持有的截图 staging 和已预约的 CPU 原始像素各最多 96 MiB，额度在准备阶段按真实 footprint 和格式核算。`3840 × 2160 × 8` 的单笔 HDR 原始像素约 63.3 MiB，可作为设计容量点，实际仍须满足设备的 staging 及图预算。可安全归还的空闲不匹配端点可以淘汰，已发复制的端点由原包继续保活，直至实际完成或受控退出。只为退休保留的槽在安全之前继续占用，失去查询观察者的端点退出复用并交回 RHI 保活与原生预算处理。未就绪保持 Pending，查询/映射的真实错误独立报告。正常输入和绘制中只做有界预算检查、非阻塞可用性观察和已就绪的 CPU 拷行。 [读回架构](../../../../Docs/Architecture/Lifetime.md#readbacks) · [实际保活与失败](../../../../Docs/Architecture/Lifetime.md#retirement)

每张图按请求身份递增检查两个预算。已有请求暂占额度时跳过本轮放不下的项，保留其身份及当前端点，下一项仍可准入。 [调度规格](specs/editor-frame-graph/spec.md#scenario-schedule-the-oldest-admissible-capture)

复用 RHI 的 Event/Timer 和 staging 合同，以及现有 TimerQuery 的 `ReserveTimer → FinishTimer → Poll`。拾取与截图共享设备完成权威，保持各自请求身份、端点额度及应用规则。整图起止由现有 Graph 执行区间界定，实际截图 Copy 落在该区间内。执行后的读回轮询、文件编码、换帧和窗口等待各有归属。计时池满、能力不可用或结果未就绪时延续已有缺样状态，只有原区间 available 才取秒数和归到原票据。 [计时增量](specs/render-frame-statistics/spec.md)

<a id="encode-and-publish"></a>
### 4. 以拥有型数据执行编码和单次文件发布

复用 `Core::JobQueue` 的拥有型输入、取消和完成取回，配置一个 CPU worker，工作输入包括紧密顶部起行像素、编码和来源元数据、请求 ID 和保存目标。Worker 不接收纹理、查询、映射地址、FrameSlot 或 DrawData。截图输入量与活动条目同时有界，编码缓冲也按选定输出格式和尺寸设上限。完成结果由 Runtime 按原请求收束后交 Editor。

Runtime 私有链接已固定的 codec。TinyEXR 使用内存写入接口生成单 part、ZIP scanline FLOAT RGB，从 HALF 工作色解码并用快照的正有限 `preExposure` 反解。保留有限且可表示的值，写入标准 `chromaticities`、`physaraColorSpace=scene-linear` 和原输入曝光 `physaraSourcePreExposure`。PNG 用仓库固定的 stb 单个私有实现编成 8 位 RGB，从 `SRGBA8_UNORM` 的存储码取 RGB，并在 PNG 中交付 sRGB 标记。PNG/EXR 编码都用同一顶部起行的数据语义。内存编码允许检查尺寸、颜色、格式与作业取消，并把使用的最终路径及错误独立于编码器生命周期保存。 [固定依赖](../../../../ThirdParty/README.md) · [坐标与颜色](../../../../Docs/Architecture/Runtime.md#conventions)

PNG 行过滤和容器沿用 stb，通过其压缩回调调用同一份固定 miniz。压缩或最终缓冲分配失败时释放已取得的中间数据并报告请求失败。TinyEXR 的最终缓冲在文件数据组装完整后才移交给调用者。两处快照适配和定点验证记录在依赖清单与任务证据中。 [固定依赖](../../../../ThirdParty/README.md) · [整改验证](tasks.md#a-corrections)

默认写到 `%LOCALAPPDATA%/Physara/Screenshots/`，由程序生成包含来源和唯一成分的文件名，首次保存时在 worker 建立目录。使用系统路径类型处理文件名和目录。采用同目录独占临时文件和无覆盖发布，复用 `Core::ResourceCommit` 的原子取消/提交裁决。场景文档已有的写入入口绑定 Assets，截图由它自己的固定作用域提供目标，复用可共有的文件提交逻辑。提交前取消、过期或失败清理本请求临时文件并保留已存在成品。提交已取得资格后以实际文件结果结算，避免先报取消而文件随后出现。 [作业队列](../../../../Engine/Core/Jobs.hpp) · [文件提交裁决](../../../../Engine/Core/ResourceIO.hpp)

<a id="capture-shutdown"></a>
### 5. 沿宿主的停止和逆依赖顺序关闭

Runtime 退出输入循环就停止受理，撤回待录制和待编码请求，通知取消并 join 编码 worker，之后释放截图端点外部持有。未证明完成的已发访问由在途包及 Host 的显式关闭处理。原生环境可用时由现有 owner 收拢完成与删除，设备失效按已有退出路径释放 CPU 所有权。使用 RAII 覆盖异常离开，成功成品可独立于会话保留。 [关闭合同](../../../../Docs/Architecture/Lifetime.md#shutdown) · [退出实现](../../../../Runtime/Main.cpp)

## Risks / Trade-offs

- **取错出口、旧代或像素栅格** → 原生证据同时核对活图 Pass、源版本、尺寸和内容。复用一张不对称标样区分三种出口，以源曝光、独立颜色及 UI 见证证明它们各自正确。
- **GPU 未就绪、staging 误复用或靠紧密行偶然通过** → 用实际 staging 的较宽端点验证多行，记录返回 pitch 与原票据，保存 Pending、取消、后继提交和失败前缀对应的证据。
- **CPU 复制的耗时与内存压力** → 复制只消耗已准备、完成的一定数量及尺寸的图像。大图可能报容量，编码和文件 I/O 在一个有界 worker 上完成。以慢编码时正常帧继续推进证明无等待依赖。CPU/GPU 耗时若需比较，使用同口径采样。
- **取消与文件发布相撞** → 在同一提交裁决点线性化取消和发布，用文件内容和结果检查临时产物清理与既有文件保留。

## Migration Plan

增量接入现有 Windows/OpenGL 产品入口，与固定 codec 一同构建。文件交付为独立 EXR/PNG，场景 JSON 与工作区布局沿各自现有版本使用。默认目录只在截图写入时创建。回退产品变更时，已经导出的文件仍可由相应图像读取器独立打开。
