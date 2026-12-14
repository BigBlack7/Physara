# Design

## Context

[提案](proposal.md)对应 [D18-T06](../../../../Docs/History/Initial.md#d18-t06)。规划基准为 `v2.0` 的 `c702ad6`。以下为已核对的现状，后文决策为拟议实现。

| 边界 | 已有实现与接入缺口 |
|---|---|
| 产品入口 | [Main.cpp](../../../../Runtime/Main.cpp) 先借设备创建池、View、Editor、Forward 及命令列表，之后才取得窗口。[DeviceHost](../../../../Platform/DeviceHost.cpp) 及[设备适配](../../../../Platform/RhiDeviceHost.cpp)的产品工厂、能力、采样计数和上传预检依赖 GL。 |
| Vulkan 窗口 | [宿主](../../../../Platform/VulkanDeviceHost.cpp)用窗口和 maintenance 条件筛选候选。[BorrowTarget](../../../../Platform/VulkanPresentation.cpp) 首次借图时才装配裸资源设备。已有同步、取消、重建和呈现退休围绕原生清色提交工作。 |
| 借入图像 | [Texture.cpp](../../../../RHI/Vulkan/Texture.cpp) 已提供单层单级、不可采样的 SRGBA8 窗口包装，保持初态 Present。[Packet::Owned](../../../../RHI/Vulkan/Synchronization.cpp) 拒绝所有窗口图像，普通图像角色及依赖描述尚不能交回 Present。 |
| 整帧图 | [Frame.cpp](../../../../Runtime/Frame.cpp) 已导入目标、初始化、合成和导出。现有 [Frame.hpp](../../../../Runtime/Frame.hpp) 的边界集合与 [GraphCompileOptions](../../../../Engine/Renderer/RenderGraph/GraphCompiler.hpp) 的默认呈现值面向 GL。[GraphPlanUses](../../../../Engine/Renderer/RenderGraph/GraphPlanUses.cpp) 已核对完整出口，可复用。 |
| 提交与复用 | [GL 呈现](../../../../Platform/Presentation.cpp)在提交前复制，已发前缀需保护。[Vulkan 队列](../../../../RHI/Vulkan/Queue.cpp)按批次建立首用依赖和渲染时间线，目前没有窗口等待与信号。Runtime 目前先写票据并以零值判断能否取消，且将取得 Retry 计为三槽全忙。 |

## Goals / Non-Goals

**目标**

遵守[帧流程](../../../../Docs/Architecture/Runtime.md#frame-flow)、[Vulkan 接入](../../../../Docs/Architecture/RHI.md#vulkan)、[UI](../../../../Docs/Architecture/Output.md#imgui-renderer)、[呈现](../../../../Docs/Architecture/Output.md#present)、[退休](../../../../Docs/Architecture/Lifetime.md#retirement)、[历史](../../../../Docs/Architecture/Lifetime.md#history-commit)、[读回](../../../../Docs/Architecture/Lifetime.md#readbacks)和[关闭](../../../../Docs/Architecture/Lifetime.md#shutdown)。让一个设备、一张存活图、一个已授权批次和一份窗口取得能互相核对。取消或晚到的原生结果必须有唯一的处理方。

**不在本次范围**

保留单 Graphics 队列、所属线程串行录制和固定三槽。无运行中换后端、额外窗口系统、独立 Vulkan 编辑器、另一套材质或 Shader ABI、多队列、并行录制、跨后端全效果比较或安装与性能承诺。保留组件级原生入口作为既有合同，不能用清色演示代替产品验收。

## Decisions

### 1. 在现有产品宿主选择实现

采用[启动增量](specs/runtime-lifecycle/spec.md)中的一次性选择。沿用参数位掩码与数值校验，先校验整个参数集，再处理帮助、诊断和宿主创建。无参数与既有命令继续走 OpenGL。显式 Vulkan 在创建窗口前选择无客户端 API 的 GLFW 路径。GL 启动不解析 Vulkan 入口。将后端标识传至宿主及诊断，在日志和窗口状态中分别报告选择结果与实际就绪阶段。

[DeviceHost](../../../../Platform/DeviceHost.hpp) 继续作为产品外观，在 Platform 内部选择现有 GL 所有者或 VulkanDeviceHost。沿用 [VulkanHostState](../../../../Platform/VulkanHostInternal.hpp) 内嵌的地址稳定的 [DeviceHostState](../../../../Platform/DeviceHostInternal.hpp)。共用输入、窗口身份、延迟请求、错误捕获与 [GLFW 借用](../../../../Platform/GlfwAccess.hpp)读取所选状态。原生对象只有一个强所有者，禁止复制回调状态、二次占用 GLFW 或嵌套进入两次宿主操作保护。保留 [ImGui 平台适配](../../../../Editor/ImGui/GlfwPlatform.cpp) 的 InitForOther 及其输入边界。拆成两个 RunEditor 会复制文档、关闭和工作区规则，后端分派止于宿主操作。

[Platform 构建](../../../../Platform/CMakeLists.txt)已私有链接两后端。[Runtime](../../../../Runtime/CMakeLists.txt)、Engine 和 Editor 继续消费通用类型。原生分发及窗口交接放在 Platform 与后端私有边界。复用固定头、动态加载和现有构建包，避免向通用 RHI 或产品上层传播 Vulkan SDK、库、宏及窗口虚函数。

### 2. 按实际消费者完成设备装配与能力查询

沿用 [T01](../../../specs/vulkan-device-profile/spec.md) 的同一候选及 surface。产品请求在计划和创建设备两处一致，包括当前默认光栅状态要求的 depthClamp、实际使用的绑定和附件能力及 T02 已核准的维护路径。检查当前产品所需的实例、设备分发与真实窗口支持，保留候选身份和首错。只有满足产品路径才能返回可借设备。将资源装配从首次借图中提取共用，产品在创建 Editor 前就拿到唯一裸设备和其 Validation 包装。最小化时也不靠临时取得一帧来创建设备。保持独立原生消费者按需借图的现有行为。

- [已采纳管线合同](../../../specs/vulkan-shader-pipelines/spec.md)继续消费配置匹配的 canonical 包。把后端、设备和驱动纳入实际准备身份。窗口、设备、Validation 和 Renderer 必须指向同一候选。必需 UI 包或字体失败保留启动失败语义，场景管线尚未准备好时沿用诊断 UI。
- 从实际格式、维度及用途组合取得附件、cube、深度数组、存储图像、缓冲范围和对齐限制。只在有依据时开启计算、层采样及可选效果。核对 [EditorGraphProfile](../../../../Runtime/Frame.cpp) 的深度、颜色和缓冲行，保持各自限制。沿用 [Shader 准备](../../../../Runtime/Main.cpp) 的设备身份隔离。填充 GL 默认值会让图通过无法兑现的检查。
- 标题、关闭、光标及 DPI 仍走同一输入 owner。GL 的原生上下文、WGL 间隔及默认帧缓冲观察只对 GL 生效。Vulkan 明确显示实际模式和未满足的请求。现阶段 FIFO 不推导 WGL 间隔。保留现有采样参数及停止合同，[Benchmark](../../../../Runtime/Benchmark.cpp) 无法确认所请求同步条件时走现有失败路径并给出原因。[报告](../../../../Runtime/BenchmarkReport.cpp)须记录真实身份，不能把 Vulkan 失败记成 GL 样本。计数、上传存储和计时缺项保持可辨认，不编造零成本或宣称 T08 比较完成。

### 3. 以取得身份限制窗口访问

按[窗口增量](specs/vulkan-window-presentation/spec.md)保留窗口身份、交换链代、CPU 槽、取得序号及原生图像下标的对应关系。槽只选择同步记录，图像下标选择包装和布局。取得时复制同一份像素快照，WSI 同步触发的后续回调在下一边界处理。只向 Runtime 交付通用目标、当前有效像素范围与不透明凭据。Engine 只见普通纹理和进出状态。尺寸零或失配时不给出虚构目标。目标装配中途失败，活动取得仍由宿主负责。

在实际录制 Open 成功后、首次接触窗口前，经私有适配把本次取得与底层物理录制身份、设备和该张纹理绑定。沿用 [Validation](../../../../RHI/Validation/ValidationCommandList.cpp) 已有的同设备包装核对，区分打开期借用和关闭期借用。窗口包装和附件本身仍不能授权。使用时限定颜色附件、合法传输和窗口进出用途，避免永久状态、任意采样或无授权的普通录制获得窗口访问。提交前再核对已关闭的同一录制和仍有效的取得，拒绝重开、过期或替换后的身份。普通提交不能绕过此检查。成功、取消、放弃和失败按实际阶段解除授权，后继离屏列表不能继承。仅删除窗口拒绝条件会使旧引用在再次取得同图像时越权。

### 4. 由同一张图完成窗口和 UI

[编译](specs/render-graph-compilation/spec.md)与[执行](specs/render-graph-execution/spec.md)共用原有导入、版本、阶段授权和导出路径。

| 事实 | OpenGL | Vulkan |
|---|---|---|
| 外部目标 | 宿主槽拥有的 PresentColor | 本次取得的交换链图像，SRGBA8_UNORM、单样本、单层、单级 |
| 入口与内容 | 按当前宿主入口，整幅重新初始化 | 按该图像已建立的实际前态，首次可丢弃，已交回的布局按 Present 追踪。颜色统一视为未定义，使用前整幅初始化 |
| 出口与最后使用 | ShaderResource，宿主末端复制在跟踪 fence 前 | Present，合成和可选窗口读回后由该录制交回，宿主直接呈现 |

给图编译参数显式传入宿主要求，独立核对导入 final、保持初态和目标身份。把 Present 限于窗口纹理的实际边界，保留深度复合采样状态及原缓冲状态集合。兼容性不能由导入自证。新图像从可丢弃布局进入首次实际使用，逻辑恢复值不证明底层图像已转换。由 [状态请求](../../../../RHI/Vulkan/CommandStates.cpp)和 [同步发射](../../../../RHI/Vulkan/Synchronization.cpp)统一处理首用、图尾和 Close，不能把 Present 当为普通 shader read，不能在宿主重复发图内屏障。已取消的未提交图不发布布局。普通离屏纹理不因此支持 Present。

沿 [Editor UI](../../../specs/editor-ui-rendering/spec.md) 及[整帧增量](specs/editor-frame-graph/spec.md)复用现有 [UiRenderer](../../../../Editor/ImGui/UiRenderer.cpp)、[纹理管理](../../../../Editor/ImGui/UiTextures.cpp)和 [UI Shader](../../../../Shaders/UI/EditorUi.vert)。按真实 draw 解析稳定 ID，View 的显示色与窗口附件分离。保留 DisplayPos、FramebufferScale、裁剪交集、IdxOffset、VtxOffset 及 reset 回调。几何正面、负高度 viewport 和裁剪在 RHI 与管线的既有映射处配对，UI 保持无剔面。顶点和图标解码后在线性域混合，字体 alpha 表示覆盖率，sRGB 附件负责一次编码。禁止在 View、纹理坐标或 UI Shader 再翻转或加一次编码。含 UI 的 [窗口截图](../../../../Runtime/ScreenshotReadbacks.cpp) 读取本次合成版本，在交回 Present 前复制，独立关联其接受与完成。

### 5. 上传准入与图池按实际执行核算

复用 [CollectGraphUploads](../../../../Engine/Renderer/FrameGraph.cpp) 的存活顺序与 [GraphResourcePool](../../../../Engine/Renderer/RenderGraph/GraphResourcePool.cpp)。[现有账单](../../../../Engine/Renderer/FrameGraph.hpp)仅传纹理及缓冲字节数。[Vulkan 写入](../../../../RHI/Vulkan/CommandBuffers.cpp)还按 texel 对齐、分块、目标偏移、源对齐及大小选择直接更新或暂存。只按总字节数会误判块尾损耗或小写入。

由命令后端复用同一份分配与直接更新判据，按需给存活账单补足可验证的写入事实。预检不发命令、不消耗空间，不让 Runtime 重写原生分配器。保留 volatile 独立版本及未完成占用。硬超限给具体原因，在途空间不足返回 Pending，候选变化后重算。GL 仍消费自己的账单。池的临时容量、外部保留输出与上传空间分别准入，安全图重用同一设备预算。只有相符上传实际执行且获有效回执才清除脏状态，仍在途的版本与帧内数据按最后用户退休。

### 6. 让渲染提交同时履行窗口约定

复用 [T05 整批接受](../../../specs/vulkan-command-execution/spec.md)及[窗口交接](../../../specs/vulkan-window-presentation/spec.md)。对照[固定来源的队列和寿命](../../../../Docs/Reference/NVRHI/ExecutionAndLifetime.md#n9)，保持现有单队列分发。在 Platform 与 [窗口私有适配](../../../../RHI/Vulkan/Window.hpp)之间传递仅本次调用有效的同步信息。不能把等待和信号放到无身份的“下次提交”队列，否则预检失败会污染别的列表。

1. **准备**　通过正常 Validation 路径关闭和核对列表。宿主验证取得、窗口快照、图导出与闭合列表。为匹配录制准备一次提交，含 image-available、render-finished、宿主提交 fence 和本槽窗口完成值。RHI 保持自己的批次预检、首用前缀、引用保活与单调票据。二者均先准备好记录及失败时的退路。
2. **接受**　仍经已验证设备 Execute，在同一次原生队列提交中等待本次 image-available，范围覆盖首用前缀、第一次转换及传输。按原顺序执行前缀与命令，同时发出 RHI timeline、既有宿主 timeline 与 render-finished，并挂接本槽提交 fence。二进制和时间线值逐项对应。继续保留宿主用于独立取消的序列，因此不强求两条时间线数值相等。记录两者与 token 的映射。禁止前后另发一笔清色或空提交来补齐同步。
3. **判定**　实际提交边界记住是否已被队列接受或需隔离。Execute 返回后先核对本次诊断及持久 Fatal，再检查可信票据和槽完成观察。只在满足业务接受条件时才写入相应的有效结果。内部保活记录独立存在，即使后续观察登记失败也不会丢失。禁止沿用当前先写 slot.lastSubmission 再看诊断、或仅凭零值取消的假设。
4. **呈现**　只对原代原图像调用一次呈现，等待该批 render-finished。按票据记录尝试、原生结果和实际调用耗时。保留 [PresentWindow](../../../../Platform/VulkanPresentation.cpp) 的已入队、明确未入队与不确定分支。SUBOPTIMAL 保留可用结果并请求重建。OUT_OF_DATE 不算成功。提交后呈现失败不撤销已接受的 View、历史及读回身份。

### 7. 以录制和接受事实决定失败出口

沿用 [TryFrame 与 RenderFrame](../../../../Runtime/Frame.cpp) 的首错、正常图和独立安全图。对 Runtime 暴露能区分取得仍待处理、已归还、已提交及退出接管的结果。每个取得仅有一个消费方，禁止多层清理各自猜测。替换单一 ticket 判断是为了覆盖取消本身也需要同步、已接受后观察失败等情况。

| 观察点 | 处理与可发布内容 |
|---|---|
| 录制前主图准备或编译失败 | 按已有可恢复条件结束失败候选的图绑定和 CPU 借用。对同次有效取得至多独立编译一次安全 UI 图，重新声明必要上传、旧 View 或占位，单独准入。成功仅确认该图的 UI 工作，保持 NoSceneOutputs。 |
| 基础上传暂忙、安全图仍失败、未提交尺寸失效 | 不执行原图。结束元数据借用并保留未确认请求，由宿主按现有 maintenance 协议独立等待取得、确认完成后归还图像。等待不依赖已释放的帧内存。 |
| 已开始执行，随后普通错误 | 不再 fallback。GL 保留已发前缀的真实票据及取消。Vulkan 确认未提交时丢弃对应物理录制，解除 Validation 即时占用和图池观察。当前主循环复用单个默认列表，必要时销毁并重建该失败列表，不直接重开已关闭未提交的即时列表。确认取得未消费后只归还一次。 |
| 准备、录制、关闭或提交发现 Fatal，或提交责任不可信 | 不再录制或发布。保护可能在途的资源，保留原生错误与取得阶段，转宿主控制退出。只有确认未消费且设备可用时才按合法取消处理。错误严重度不证明设备已失效。 |
| 正常图成功且提交可信 | 仅确认实际执行的上传和完整导出。按同图同 View 交付历史、计时、拾取与截图各自的候选，读回还须等待自身真实完成。后续交换结果只更新呈现观察。 |

首次必需字体或 UI 包失败仍按启动失败处理。图在准备、执行及关闭时发生的首错不能被新的诊断捕获、后续成功的安全图或退出覆盖。

### 8. 先回收再取得，分开管理帧槽和窗口代

[FrameSlot](../../../specs/frame-slot-lifecycle/spec.md) 保持三个。沿现有输入轮询推进编辑、文件、资源和查询。正常取帧前及不可绘制、Retry 期间，在宿主线程按非阻塞完成证明解除已完成帧的短期绑定、附件和过期图引用。运行 RHI 回收并推进呈现槽退休，保留仍被 View、长期 token、待返回读回及池观察所需的引用。避免只在下一次 RenderFrame 清理导致 [HasWindowBorrowers](../../../../Platform/VulkanSwapchain.cpp) 永久挡住重建。

- 渲染完成只允许释放其覆盖的引用。槽再次提交须满足本槽相应同步对象的可用条件。提交 fence 还保护未被等待的信号，已入队呈现另等呈现 fence。即使某槽完成，其他槽和同代交换链仍可能在用。继续保留原代直至这些条件及外借全部满足。
- 区分帧槽全忙、取得等待、待重建和窗口挂起。有限事件等待期间不增槽、不重置在途 arena，不把所有 Retry 报成三槽繁忙。只改变 View 尺寸不重建窗口，窗口恢复时按最新像素重新取得。取得前过期没有可取消 token。
- 退出先停止新发布并收拢异步任务和 UI 借用，保持宿主、诊断及设备有效。归还尚未提交的取得，已提交的交由对应呈现与退休路径，保留实际退出呈现回执。按已有失效协议隔离未知访问，确认设备丢失后不等待失败编号。释放所有外借、图及设备引用后，按依赖释放视图、交换链和原生环境。遇到 RhiDrainPending 保留原所有者重试，首错和末次清理结果分别报告。

### 9. 已呈现代显式归还后的重建

实机连续呈现后取消取得，下一次取得的 fence 已完成，但消费该信号的队列提交可能长时间没有进展。[反例与回归](tasks.md#a-recovery)未证明驱动内部原因。[窗口退休](../../../../Platform/VulkanPresentation.cpp)在本代已有呈现入队且显式释放未用图像成功时标记重建。首帧前取消、仅离屏提交和普通呈现不因此换代。沿用现有提交、呈现及外借检查，不提前释放，也不增加每帧空闲等待。连续取消可能增加换代成本。

## Risks / Trade-offs

| 风险 | 取舍与验证 |
|---|---|
| 两条时间线恰好同值掩盖错用 | 在有效图前插入一次取消或无关提交使序号错开，验证两种退休和呈现记录。 |
| 只检查返回码漏掉清屏、翻转或二次编码 | 真实非空场景叠加非对称 UI，同帧复制窗口色，核对已知颜色、裁剪哨兵、方向和实际呈现。 |
| 重建依赖下一帧释放旧引用 | 在存在外借和在途呈现时缩至零再恢复，分别放行渲染、借用与呈现，验证最终取得新代。 |
| 误将离屏或故障注入当作窗口验收 | 区分实际 surface 与设备、验证层、受控 WSI 返回、真实提交和真实像素。无法运行窗口时保留待验收状态。 |

## Migration Plan

先连通设备、能力与目标，再合并提交并接入完整图、退出及实际产品选项。正式启用前保留 OpenGL 为默认，复用 [构建说明](../../../../Docs/Build.md)和 [RHI 来源表](../../../../RHI/README.md)。需要撤回时成组撤下产品选择、窗口授权与对应接线，继续走已验证的 OpenGL 入口。不得通过运行时静默切换掩盖失败。本次无场景、工作区或资源格式迁移。
