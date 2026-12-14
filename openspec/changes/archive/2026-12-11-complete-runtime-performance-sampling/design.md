# Design

## Context

Runtime 已在 `RunProduct` 装配宿主、AssetManager、EditorSession、Scene、主 View、Renderer 和图资源池。在 `RunEditor` 的继续轮次中，资产与场景文件发布先于帧准备；`RenderFrame` 随实际 View 接受与窗口交换发布统计。`FrameStatus::Rendered` 也能表示已接受却未交换的窗口帧。`latestScene` 在安全图或拒绝时会保留旧记录，`latestGpu` 只保留一个最近值，`resolvedGpu` 才交付本轮就绪批次。末次普通轮次之后，计时结果可能仍在途中。 [Runtime/Main.cpp](../../../../Runtime/Main.cpp) · [Runtime/Frame.cpp](../../../../Runtime/Frame.cpp) · [Runtime/FrameStatistics.cpp](../../../../Runtime/FrameStatistics.cpp)

`FrameCpuSeconds` 已有图声明和 UI 子区间，RHI 提供原生操作及上传池数据，Renderer 提供实际接受颜色、材质路由、灯表、效果回执和驻留统计。D16-T06 已用专门的开发回放验证诊断面板显隐成本，D17-T01 已验收真实设备、三路径及 AA。D17-T02 把固定输入的采样变成产品可调用的流程，其新增验收集中在同入口、采样选择和证据归属。 [统计合同](../../../../Docs/Architecture/Lifetime.md#diagnostics) · [面板配对实测](../2026-12-10-complete-editor-diagnostics-and-debug-panels/tasks.md#signed-comparison) · [基线验收范围](../2026-12-11-verify-opengl-baseline-conformance/coverage.md)

## Goals / Non-Goals

**Goals**

- 由 Runtime 持有单次启动的采样条件、进度和输出。场景、已接受图像、原生计时与窗口状态继续由各自 owner 发布。
- 用确定的入口、统计口径和有界采样阶段复现一次固定负载。把配置相等、工作集完整与画质见证留给对照判断，把波动及缺样留在可复算数据中。

**Non-Goals**

- 画质门槛、代表场景矩阵及瓶颈优化由 D17-T03 负责。需要隔离 UI 时，以 D16-T06 的配对口径追加匹配对照；本次报告覆盖固定布局下的正常编辑器合成。 [D17-T03](../../../../Docs/History/Initial.md#d17-t03)

## Decisions

<a id="startup-configuration"></a>
### 1. 用正式启动参数固定一次工作负载

把采样参数加到 `StartupOptions` 的现有验证边界，以完整选项组启用会话。窗口尺寸沿用逻辑单位；用 `HostDesc` 请求 0 或 1，在开始预热前检查 `WindowSettings` 已确认请求值。默认可见与 `--hidden` 都照常合成编辑器，实际可见性、DPI/缩放、逻辑客户区、framebuffer 与 View 的渲染/显示画布及相机图像矩形分别登记。可复制的启用方式示例随实现写入 `Docs/Build.md`。 [现有启动选项](../../../../Docs/Build.md) · [窗口合同](../../../specs/window-input/spec.md)

复用 `RequestSceneFile(Open)` 与 `AdvanceSceneDocument` 的打开流程。相机、路径、AA、渲染比例和可持久化效果取场景文档及其类型化请求，基准固定使用 `PhysicalLighting` 与常规显示出口。启动时在 Editor 的布局归属处选用当前缺省停靠布局，只使用内存设置；在 Editor 已有输入边界压住会改变采样条件的交互、诊断预览、拾取与截图请求，宿主继续正常接收窗口、焦点、暂停及关闭事件。显式测量时处理的窗口尺寸或交换条件变化由采样资格结算。普通运行沿用自己的布局恢复、保存及输入事务。 [文档入口](../../../../Editor/Session/EditorSession.hpp) · [布局所有者](../../../../Editor/ImGui/GlfwPlatform.cpp) · [场景文档合同](../../../specs/scene-document-persistence/spec.md)

启动参数从 Windows UTF-16 入口取得，报告保留同一请求的 UTF-8 拼写。Editor 提供共享的路径语法入口，返回完成目录及后缀验证的场景路径。启动校验在帮助或创建宿主前完成，文件作业在实际打开时核对资源根及文件。

<a id="input-identity"></a>
### 2. 在文件发布和接受帧边界确认输入身份

在冷路径从打开操作实际解析的字节计算场景 SHA-256，经与该次 Open 对应的发布结果交付；复用 Core 的 SHA-256。模型用已采用的 `sourceVersion`，纹理/环境用实际源指纹，程序用实际装载的 Shader 包身份。记录本进程产品文件的 SHA-256 与实际构建配置。验收证据用构建输入清单关联源码版本或工作树差异、产品、Shader 和资产摘要。设备身份取 Platform 已验证的后端、vendor、renderer 和原生版本；原生版本字符串与可确认的驱动版本注明来源，无法确认时留空并保留状态。 [摘要与资源 I/O](../../../../Engine/Core/ResourceIO.hpp) · [模型版本](../../../../Engine/Asset/ModelAsset.hpp) · [Shader 包元数据](../../../../Engine/Shader/Types.hpp) · [宿主事实](../../../../Platform/DeviceHost.hpp)

在首次完整正常呈现冻结身份。按同票据的接受事实比对未抖动的相机姿态/投影与曝光、窗口和两份 View 栅格、请求与实际路径/AA/效果、环境、阴影/时域状态、模型/材质角色和已交付灯表。要求输入准备完成，并可确认应参绘的项按预期角色交付。使用已有的裁剪、跳过原因、实际参绘统计和已接受的材质/灯/效果回执。若某个工作量只有准备值，在真正确认输出的边界把匹配的必要事实带给采样器。路由占比使用可绘不透明表面作分母，零分母记空。可见灯与交付灯使用同次 View 准备和实际受光的事实，保持合法裁剪、全表 fallback 与丢失应交付灯的差别。时域先建立与固定配置兼容的历史，再锁定正常采样阶段；抖动序号、各票据和时长属于动态数据。 [接受画质回执](../../../../Engine/Renderer/View.hpp) · [实际绘制工作量](../../../../Engine/Renderer/Paths/Forward.cpp) · [历史接受边界](../../../../Docs/Architecture/Lifetime.md#history-commit)

视口叠加按本次正常 UI 实际采样的合成色及装载摘要确认。冷准备中 Shader 待就绪的交换只记等待，明确省去叠加或冻结后再缺失时拒绝本次采样。环境天空与间接照明分别核对，间接照明还须有实际受光表面。已接受材质计划中因路径范围或剪切退回薄壁的源槽逐项记载并拒绝入样，原本请求薄壁和无活动色散都可形成合法工作集。 [环境用途合同](../../../specs/environment-lighting/spec.md)

<a id="sampling-phases"></a>
### 3. 用真实提交推进预热、采样和收尾

| 阶段 | 进入及推进条件 |
|---|---|
| 准备 | 请求 Open，正常发布资产、Shader 和合法窗口帧。确认有效物理颜色、完整工作集和时域准备条件后，将首个对应的成功呈现计为预热第 1 帧。明确失败立即结算。 |
| 预热 | 按合格的新主 View 呈现计至请求数。最后一笔预热票据之后才开放采样。 |
| 采样 | 在每轮结算点匹配当前新票据与 `PresentationResult`，只从实际交换的合格主 View 保存一条记录。每轮的等待、取消、缺少新主 View 或未交换根据实际阶段单独计数。固定条件漂移终止本次运行。 |
| 结算 | 最后一笔样本后停止取得和录制新帧。继续处理退出和轮询已登记测量区间。清空测量待结算项或达到时限后，按产品既有顺序停止文件任务、回收并关闭宿主。 |

从进阶段或上次合格进展起，准备、预热及采样最多允许 60 秒无进展。GPU 结算沿宿主线程的正常查询路径非阻塞轮询，保留有限事件等待，最多持续 2 秒；以现有完成和关闭合同负责最终资源收拢。暂停轮次保留真实状态，恢复时按现有窗口事实重新判定资格。关闭和 Fatal 优先沿产品退出路径，终态保留触发停止的原因。 [主循环合同](../../../../Docs/Architecture/Runtime.md#frame-flow) · [关闭合同](../../../../Docs/Architecture/Lifetime.md#shutdown)

Debug 正常构图链有较大的临时值。Runtime 在各自的装配点一次分配跨帧统计、设备 Renderer 和显式采样会话的拥有对象，保持原有销毁顺序，使构图调用保有足够的线程栈空间。 [Runtime 装配](../../../../Runtime/Main.cpp)

<a id="metrics-and-report"></a>
### 4. 在原有统计处读数，在测量结束后写报告

- 使用 `FrameStatistics` 快照中本轮接受的 `latestScene`、同票据的交换回执以及 `BeginIteration`/`FinishWait` 的宿主轮次。有必要时从当前已接受帧补齐采样所需的轻量事实。CPU 合计为 `ui + scenePreparation + graphDeclare + graphCompile + graphExecute`，`uiAdvance` 与可用的面板/快照子区间标出嵌套或独立范围。日志及事件等待在其实际发生范围观测。产品事件节奏继续由原循环负责。
- 复用有界整图 TimerQuery 池，每次 `Poll` 消费全部结算项。现有就绪值保有 `SceneFrameIdentity`，将同一有界轮询内的失败终态也按原身份交付给采样消费者。采样器只更新本轮运行已登记且身份匹配的行，保留查询能力不可用、容量跳采、失败及结算时限到达等状态。GPU 数值标明包含正常编辑器合成的整图范围，分项仍由原有显式功能负责。
- 从 RHI 的同区间取差获得 native Draw、Dispatch、绑定、上传次数/字节以及实际纹理和缓冲存储创建，另列上传池容量与重用量。图池、几何、纹理、环境等取各自 owner 的逻辑容量、在途或驻留估计，避免把重叠或累计项合成物理显存总量。实测窗口交换和采样段宿主等待各用自己的身份。
- 用受帧数上限约束的逐样本缓冲和固定大小的宿主分类累计量。热路径只收值，摘要、浮点格式化和 I/O 放到退出结算。使用现有固定 JSON 依赖的私有边界，向标准输出写一份带 `schemaVersion` 的 JSON，含运行状态与首因、输入与实得条件、样本行、宿主分类累计量和分布，诊断正文走原诊断途径。报告保留缺样状态及空值。单位采用毫秒、字节和相应的计数量。median 使用排序中间值（偶数取中间两值的平均），p95 使用最近秩 `ceil(0.95 × n)`，空集合的两项为 `null`。宿主关闭结果进入报告，进程在确认输出流成功写出并刷新后才返回成功。 [统计所有者](../../../../Editor/Session/FrameStatistics.hpp) · [原生计数合同](../../../../RHI/GraphicsStatistics.hpp) · [GPU 计时合同](../../../specs/render-frame-statistics/spec.md)
- 失败报告在原票据下保留已观察到的灯和程序身份。冻结清单随首个合格预热单独留存，真正观察到零灯才记空表。合格交换确认同一场景版本、可见灯集和程序代后，按该程序代的准备进度判断能否复用上次取得的清单。同代继续准备时在帧槽内重读，明确拒绝的交换记录自己的清单。报告写出清单来源票据，窗口关闭或显示变化也能查到此前最后一次匹配交换的事实。关闭由 `DeviceHost` 发布最终停止状态，Runtime 保留排空重试数和最终清理错误，并保留已记录的运行首因及样本。

## Risks / Trade-offs

| 风险 | 处理 |
|---|---|
| 场景打开成功而环境、Shader、实际灯表或效果仍未就绪 | 文件状态和已接受画质各自确认。用确定的进度条件、完整工作集和明确的失配/超时终态。 |
| 旧场景快照、仅安全 UI 交换或晚到计时进入有效行 | 用本轮接受身份、交换票据和每次轮询的原区间归属，保持等候、失败和未呈现的计数。 |
| 统计开销或 UI 范围变化偏置结论 | 保留常规合成并固定布局。复用现有轻量埋点，重活移至冷路径或退出。UI 和整图的实际范围随结果交付。 |
| 启动宽高与真实 framebuffer 或 View 画布不同 | 同时记录三种范围和 DPI。冻结后的实际变化作为不同测量条件处理，采样期间漂移会给出明确失败。 |
| 相同计数掩盖颜色、材质角色或灯光工作变化 | 保留实际有效设置和角色、灯表与退路事实，配对时再以匹配输入的独立图像见证确认等质。 |

## Migration Plan

采样通过新增显式选项启用。现有场景文件继续由版本化文档入口读取，开场景、普通编辑和工作区行为沿原入口验收。正式构建随实现提供使用方式，开发回放和临时输入放在 `build/d17-t02/`，实际测量输出放在 `build/artifacts/d17-t02/`。报告消费者按版本识别字段。 [构建与运行说明](../../../../Docs/Build.md) · [测量产物归属](../../../../Docs/Architecture/Lifetime.md#benchmark)
