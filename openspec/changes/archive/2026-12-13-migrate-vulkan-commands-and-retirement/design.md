# Design

## Context

[D18-T05 计划](../../../../Docs/History/Initial.md#d18-t05)的验收对象是 RHI 的一次真实执行链。参见[提案](proposal.md)和[可观察行为](specs/vulkan-command-execution/spec.md)。提案基线为 `v2.0` 的 `3a9e57912f533b92638455b31b25193a6e20e5a5`。以下区分已存在的事实和本次选择。

| 已有事实 | 对实现的约束 |
|---|---|
| [CreatedDevice](../../../../RHI/Vulkan.hpp)已提供族内下标 0 的队列、提交、时间线、动态渲染、同步 2 和索引间接入口。[ResourceDevice](../../../../RHI/Vulkan/Device.hpp)目前只保存设备、请求、资源分发和管线弱索引 | 从同一次创建接入队列与必需分发，不能从适配器重新猜测启用集合。[Unsupported.cpp](../../../../RHI/Vulkan/Unsupported.cpp) 中相应拒绝项随能力逐项替换 |
| [T03 主机与视图](../../../../RHI/README.md#vulkan-resources)已有独占分配、实际 memory flags、HostAccess、版本步长和保留布局选择 | 录制与提交还缺设备占用、主机依赖和版本归还。单个 Busy 位无法区分同一存储的多次在途使用 |
| [T04 管线](../../../../RHI/README.md#vulkan-pipelines)已验证布局、目标和静态接口。[绑定项](../../../../RHI/Vulkan/Bindings.hpp)拥有视图、范围与单版跨度 | 命令只补实际对象、用途、动态版本和操作参数检查。复用原生 PSO 不继承首次调用方的资源或动态值 |
| [GraphExecutor](../../../../Engine/Renderer/RenderGraph/GraphExecutor.cpp)使用 [GraphRecording](../../../../RHI/ImmediateGraphics.hpp)，[Validation](../../../../RHI/Validation/ValidationCommandList.cpp)只为有即时占用的 Graphics 录制转交接管与观察 | 保留当前默认参数和公共接口。即时占用是 API 互斥协议。Vulkan 记录原生命令，只有提交才送入队列 |
| [窗口宿主](../../../../Platform/VulkanDeviceHost.cpp)已有自己的取得、取消、窗口时间线和引用收拢，关闭会先 StopResources 再检查剩余引用 | 现有宿主可交付普通资源设备。必须在销毁前收拢该设备的独立提交。当前宿主票据不能充当通用 RHI 完成值 |

## Goals / Non-Goals

**目标**

- 同一队列上的录制、状态依赖、原生执行、读回和退休可沿同一份工作追踪。合法调用能得到确定的数据，拒绝和失败能定位到第一项真实原因。
- 让[既有图执行](../../../specs/render-graph-execution/spec.md)以最小离屏图使用同一 RHI 接口。复用 GL 的输入与独立结果判据，保留 GL 即时发出的独有行为。

**非目标**

- 维持已启用的单样本、格式和阶段范围。没有新设备扩展要求，不提供外部 lifetime tracker、并行录制、独立队列、隐式跨族转移、别名分配、计数缓冲间接绘制或通用原生互操作。
- T05 不把交换链借图作为普通离屏目标，不接管 acquire、present 和产品帧历史。T06 才把本次接受结果与窗口 wait/signal、产品历史提交和 UI 串起来。本次通过直接消费者验证相同的错误采纳顺序。

## Decisions

### 1. 用同一个设备和显式分发接入冻结来源

对照 [RHI 来源表](../../../../RHI/README.md#vulkan-profile)中 NVRHI `6b96fb03e07539f08327aea76c56d55f1de9d906` 的 LF 摘要、[记录与 barrier](../../../../Docs/Reference/NVRHI/RecordingAndBarriers.md#n6)、[执行与提交](../../../../Docs/Reference/NVRHI/ExecutionAndLifetime.md#n8)及[架构 7.8](../../../../Docs/Architecture/RHI.md#vulkan)。在现有 PhysaraRHIVulkan 目标按职责拆分文件。保留适用的 NVIDIA MIT 头，记录自主适配。沿用固定 C 头，不编译参考快照或引入系统 loader 链接。

| 冻结输入 | 在 RHI/Vulkan 中的落点与差异 |
|---|---|
| include/nvrhi/vulkan.h、vulkan-backend.h、vulkan-device.cpp、vulkan-queue.cpp | Device 与 Queue 借用同一 VkDevice/VkQueue。逐项加载命令池、命令、传输、查询和同步入口，区分必需与可选组。沿用 T01 的提交与时间线分发 |
| vulkan-commandlist.cpp、vulkan-state-tracking.cpp、vulkan-constants.cpp | CommandList 持有本次录制，Common 提供抽象跟踪，后端按实际访问转换同步 2。保留首次使用与已保留 Common 的区别 |
| vulkan-graphics.cpp、vulkan-compute.cpp、vulkan-resource-bindings.cpp | 消费现有 GraphicsImpl、ComputeImpl 和 SetImpl，复用独立集合、稀疏映射及管线检查，仅补命令期状态 |
| src/common/versioning.h、vulkan-upload.cpp、vulkan-buffer.cpp、vulkan-texture.cpp、vulkan-staging-texture.cpp | 复用版本所有者语义、T03 对齐和缓存维护。复制主动结束渲染，上传不留借用的 CPU 指针 |
| vulkan-queries.cpp、队列回收路径 | 事件跟随已接受值。计时采用实际队列能力和可用结果。提交失败不通知 executed |

设备创建沿 [CreateResourceDevice](../../../../RHI/Vulkan/Device.cpp)核对原生创建记录，缺少必需入口在发布前回滚。可选计时缺项只影响计时。直接入口核对实际设备、线程、启用项和参数。Validation 负责包装归属、公共描述和调用顺序，修正仅在 GL 分支执行但同样适用于 Vulkan 的必要公共检查，保留 API 特有策略。拒绝在通用头增加 Vulkan 类型，避免把未启用功能从函数地址推断成可用。原生队列查询仅借出当前设备 Graphics 队列，不授予绕过提交流程的所有权。

### 2. 逻辑列表与物理录制分离

[公共 CommandList](../../../../RHI/RHI.hpp)保持单写者。第一版由一个 owner 串行打开、记录、关闭、提交、轮询和回收，多个已关闭列表可以成批提交。默认 enableImmediateExecution=true 按包装合同占用，重开须先关闭并提交。非即时列表仅按串行普通录制语义使用，重开未提交列表时先放弃旧录制，不绕过接管条件进入 GraphManaged。对象最终引用允许异线程解除，录制和队列操作不因此并行。

| 时点 | 所有者与可提交事实 | 失败出口 |
|---|---|---|
| Open | 从设备有界池取得安全的物理命令缓冲和新 recording ID。列表持有跟踪器、用途、引用、上传、查询及观察 | 拒绝非法重入。准备不足不覆盖旧批次，不给出空壳可执行状态 |
| 录制 | 参数和引用在每条原生命令前就绪。可执行状态、原生绑定缓存和访问事实分开保存 | 无副作用的候选失败撤销相应可执行状态。跟踪错误、无法安全续录或部分记录失败使本次录制不可提交 |
| Close | 结束 rendering，完成必要的主机依赖、初态恢复与最终转换，检查成对计时及跟踪错误，结束命令缓冲。保存关闭时观察，不发布接受 | 明确放弃时撤销本 recording 的占用，重置本地跟踪。未发往设备的工作无需模拟 GL 的已发前缀 fence |
| Execute | 整批检查、预留提交所需存储和接受后会用到的所有记录，再一次提交。只在成功后把已准备的记录移交队列 | 预检失败不消耗合法列表。已委托失败按实际结果清理，不能自动恢复已消费的包装状态或重放 |
| 完成 | 按时间线已完成前缀回收物理批次。逻辑列表可先行重用，完成不依赖列表仍在 | Pending 保持占用。失效的可能在途批次进入专用退出路径 |

[DeviceWrapper](../../../../RHI/Validation/ValidationDevice.cpp)整批解包后会先消费 Closed，再委托底层。将公共可判的整批错误放在消费之前。对 Vulkan 独有的录制有效性和组合前态，在消费前由共享只读批次检查或等价的内部委托确认。保持原有包装预检拒绝可重试、底层提交失败不可重放的区别。验证包装和裸列表都不能因 void Open/Close 返回就把失败记录当作有效。列表销毁不隐式提交。命令池按可独立重置的缓冲管理，不能重置仍含 pending 工作的一整池。

### 3. 绑定真实队列，先预检再发布

采用 [T01 已有](../../../../RHI/Vulkan.hpp)的 vkQueueSubmit 与时间线提交信息，在同一队列上配合命令内同步 2。为 RHI 建立一条专用单调时间线，保留 0 表示尚未接受。Platform 自有信号和值保持独立。同一原生队列的访问在宿主 owner 上串行化，不让两把独立锁分别假定独占。单队列无需额外跨队列等待。仅承认同设备已接受的同队列前序值，不接受未来值和其他队列。

- 提交前按顺序验证列表唯一性、队列、设备和关闭结果，检查计数窄化、身份耗尽、时间线允许的未完成差值与占用预算。为本批次的强引用、状态、命令缓冲数组和完成条目预留空间。驱动接受之后不再分配保活记录。
- 同一列表内的转换随命令录制。把入口假设和最终访问摘要保留到提交。按已接受的设备状态及本批前项结果推演每个入口，在各列表前插入必要的短衔接命令缓冲。它们归同一批次、使用同一发射器。首次布局未定时延迟确定第一道转换，或先建立确定的入口布局。不能在多份未提交录制中提前写死相互矛盾的 UNDEFINED。无法衔接的显式前态、永久状态冲突或已失效的内容依据在提交前拒绝。
- [Common 的 CommandListSubmitted](../../../../RHI/Common/StateTracking.cpp)会复查永久状态并发布 extension。把可能失败的冲突判断提前到批预检，必要时提取共享只读检查。原生接受后按顺序无分配地发布跟踪器元数据、观察 ticket、版本和最后使用值。失效、放弃走 Reset，绝不提前调用提交通知。跟踪器内部的 stateInitialized 不等于每个 mip 已有可读内容。

### 4. 状态、访问与图授权各有职责

[架构 7.5](../../../../Docs/Architecture/RHI.md#barriers)规定单一同步发射者。复用 [Common tracker](../../../../RHI/Common/StateTracking.hpp)的状态、永久声明、恢复及 UAV 策略。在 Vulkan 命令侧补齐实际操作的阶段、访问类型、精确范围及跨批次前后关系。记录每份物理资源最后未满足的写、尚需排序的读和已可见的消费域。缓冲按半开字节区间处理重叠与相邻合并，纹理按 aspect、mip、层跟踪布局，矩形覆盖与整层布局分开。随资源或批次释放，避免裸地址重用。不能靠资源状态变化或单个 dirty 标志推断所有依赖。

| 实际用途 | 同步与解释 |
|---|---|
| 顶点、索引、间接参数、常量 | 分别定位输入、间接和实际 Shader 阶段，按读取角色给出访问。动态常量按选中版本的物理区间计算 |
| Shader 采样、存储图像、结构化缓冲 | 从活动接口和 storage 方向得到读写。图像采样布局服从 [ResolveImage](../../../../RHI/Vulkan/Bindings.cpp)，仅采样的 D32 与可挂载只读深度分开，存储图像按 GENERAL 使用 |
| 颜色与深度附件 | Load、混合及测试保留相应读取，区分颜色输出与早晚深度测试。只读深度可和采样合并。拒绝重叠写反馈 |
| 传输与主机 | 清除、更新、复制和过滤各自有读写范围，覆盖实际命令阶段。读回写入到 HOST_READ 需要内存依赖，完成等待与缓存维护另算 |
| Common 与外部状态 | 按 [TextureImpl::CommonLayout](../../../../RHI/Vulkan/Texture.hpp) 区分首次无保留存储和保留的 GENERAL。普通离屏图像不借用窗口 Present 状态，窗口包装仍受宿主协议保护 |

Automatic 从当前绑定和实际命令收集访问，Explicit 消费已提交状态，GraphManaged 经 [GraphExecutionStates](../../../../Engine/Renderer/RenderGraph/GraphExecutionStates.cpp) 先请求合并状态，再由 CommitGraphUses 交付本阶段权限。权限按资源、分量、用途、storage 方向和精确范围检查，indexedBinding 仅用于对应结构化读绑定。只读合并不扩大可写权限。ClearState、切换绑定或提交一组依赖都不抹去尚未满足的读写事实。将布局转换、RAW/WAW 可见性和 WAR 执行顺序合并到同一组必要的原生依赖，避免对无关访问发全局 barrier。

[GraphRecording](../../../../RHI/ImmediateGraphics.hpp)按底层设备和物理 recording ID 接管与归还。Pass 不得自行 CommitBarriers、切换模式或关闭列表。正常和异常出口撤权、失效两类候选并恢复 Automatic。只有执行与恢复都成功才提交图读回候选。已记录的依赖继续受原录制保护，无法安全恢复时阻止提交。按 [GraphResourcePool](../../../../Engine/Renderer/RenderGraph/GraphResourcePool.cpp) 的 GraphicsResourceUse 观察携带未触及单元前态和外部持有判断。ticket、complete、unused 分别由接受、真实完成、确认未使用更新，不能让观察对象反向强持池资源。

### 5. 按操作消费 T04 的准备结果

- 图形和计算分别保存逻辑候选。在设置时调用 [NativePipeline::CheckBindings](../../../../RHI/Vulkan/Pipeline.cpp)，核对同设备、布局、活动资源和集合版本。检查失败立即撤销受影响候选，包括 Validation 在委托前拦下的失败。ClearState 清除逻辑状态和必要的原生缓存，不撤销已记录引用。切换执行类型后要求重新建立相应状态。
- [FramebufferImpl](../../../../RHI/Vulkan/Framebuffer.cpp) 的附件视图目前只在实现内可见。增加后端私有的只读借用方式，返回有序视图和对应范围，保活原帧缓冲。按 [GraphicsImpl](../../../../RHI/Vulkan/Pipeline.hpp) 的兼容信息核对格式、样本及只读深度权限。尺寸、对象和实际 viewport/scissor 属于本次命令，不能从缓存命中的首个目标继承。
- 延迟到实际绘制才开始动态渲染。按图声明用公共 clear 独立定义内容，作用域间保留需要继续使用的内容。正常续画使用 LOAD/STORE，首次无内容时不得声称保留旧值。切目标、计算、需要域外依赖或传输、关闭时显式结束。重开时重新验证并恢复必要动态状态。在 [T04 绕序转换](../../../../RHI/Vulkan/Graphics.cpp)基础上只对公开视口做一次负高度变换，裁剪按左上坐标校验，保留零至一深度、调用方的深度比较、混合常量与整数输出。空动态数组沿用本录制已有值，首次缺少必要区域时拒绝。
- 绘制前核对顶点与实例流、索引类型和偏移。直接与间接命令遵守 [Draw 参数](../../../../RHI/RHI.hpp)和[真实间接消费者](../../../../Engine/Renderer/Paths/Forward.cpp)，区分字节偏移、首索引和顶点基址。固定数量 DrawIndirect、DrawIndexedIndirect 与单条 DispatchIndirect 按各自结构做四字节对齐、减法或宽整数范围检查、原生计数和用途检查。可由参数判定的字节必须有授权，GPU 记录内部的索引和组数合法性由生产者保证，不做同步 CPU 回读。直接 Dispatch 核对三轴组数，局部组大小与共享存储仍由 T04 判定。
- 使用 [PipelineInterface](../../../../RHI/Vulkan/Pipeline.hpp) 的原生 set 到调用方下标映射，跳过空洞并分连续段绑定。每段动态偏移按 set、binding、数组元素递增，包括布局中存在但不活动的动态位置。未使用的位置仍提供合法对齐偏移，不强索取无关写入。活动项在每次消费前取本录制最新有效版本。Push 依据管线范围、字节数与阶段直接写命令，不使用 GL 的 UBO 模拟。重新设置状态后必须重新提供该状态要求的 push 数据。

### 6. 复制、清除和上传共用传输前置步骤

[固定实现](../../../../ThirdParty/nvrhi/src/vulkan/vulkan-state-tracking.cpp)的空 barrier 路径可提前返回。每条必须在 rendering 之外执行的操作先完成无副作用的输入检查，再独立结束作用域、满足用途并发出命令。包括缓冲、图像、双向 staging、所有 clear/update、过滤和要求域外记录的查询重置。传输与图形共享命令缓冲，不追加常驻独立 Copy 队列。验证依据见 [vkCmdCopyBuffer](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdCopyBuffer.html) 与 [vkCmdUpdateBuffer](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdUpdateBuffer.html)。

| 操作 | 准入和最小实现 |
|---|---|
| 普通 Buffer 更新与复制 | 检查逻辑容量、CPU 方向、映射、角色及区间交叠。小更新仅在偏移与长度均四字节对齐且不超过 65536 字节时使用内联更新，确保源字对齐。其它合法写入从独立上传区复制，禁止向外补写覆盖邻字节 |
| 纹理写入与复制 | 以 T03 已支持的单样本二维、数组和 cube 面为界。写入选定 mip/layer，处理紧密与显式行距，检查末行实际读取、深度跨度和乘加溢出。逐行只复制有效字节。普通复制核对同格式、等尺寸、合法矩形及别名。相同图像同子资源如不能满足合法布局与非重叠要求则先拒绝 |
| 类型化清除 | UInt 整缓冲要求 UAV 授权和四字节整倍数。颜色按浮点或归一化、无符号整数区分，深度按 D32 选择 aspect，拒绝 stencil。遵守 CopyDest，不能继承绘制裁剪、掩码或混合。纹理复制不改编码，颜色写入和采样遵守既有 sRGB 边界 |
| 颜色 mip | 对 [Forward 折射使用](../../../../Engine/Renderer/Paths/Forward.cpp)的 RGBA16_FLOAT Texture2D 先查实际 BLIT_SRC、BLIT_DST、线性过滤与用途。预检完整链，逐级从前一级过滤，内部处理前一级写转读及退出状态，按已承诺状态交回图。GraphManaged 只要求已声明的源级与目标级权限，不借内部中间读取放宽其它访问 |
| Staging | 按 [公共范围语义](../../../../RHI/Common/Transfer.hpp) 和本后端实际格式建立每 mip/layer 的行数、有效行字节、行距及对齐起点。原生行长按 texel 表示，CPU pitch 按字节返回。覆盖非零偏移、窄矩形、边界层、最小 mip。不能把 GL 已有的 BC5 或 MSAA 自动算入 T03 格式表 |

### 7. 区分上传占用、版本和主机借用

普通上传区段按实际需求从有界块中分配，随录制登记。超过常规块的单次请求在预算内单独取得空间。错误在改变已提交区段前报告。切换版本不修改 BindingSet 的单版描述符。对照[版本编码](../../../../ThirdParty/nvrhi/src/common/versioning.h)和[架构 7.4](../../../../Docs/Architecture/RHI.md#uploads)，采用带阶段的 owner ID，禁止截断或以槽下标 0 表示失败。

| 当前状态 | 允许的下一步 |
|---|---|
| 空闲 | 当前 recording 独占，复制 CPU 源后才允许返回成功 |
| 录制中 | 本录制可按有效长度消费，重复写获得独立版本。确认未提交的弃用只撤销匹配 recording 的项 |
| 在途 | 接受后按批次 ID 登记，所有引用该版本的工作完成后才可回到空闲 |
| 可见性失败或可能在途 | 停止正常使用，按失败性质清理，不能回滚成空闲版本 |

[BufferImpl::versionStride](../../../../RHI/Vulkan/Buffer.hpp)已包含动态 UBO 和 atom 对齐。每个版本只暴露逻辑长度。volatile 从零偏移写非空前缀，使用前验证覆盖活动块。[Validation 的 WriteBuffer](../../../../RHI/Validation/ValidationCommandList.cpp) 对非 GL 的 volatile 写入另有 65536 字节上限，现有诊断数字与判断相差一字节。裸设备和包装统一按现有上限与实际逻辑容量取小值，修正诊断，普通大更新仍走上传区。保留先前 Draw 已引用的版本，即使同一 BindingSet 未变化。写入者在 owner 上串行移动搜索游标，满时先收割已完成项，仍无空间则背压。并行化前要逐一解决共享游标、录制状态、上传池、引用表和队列访问，不能只给槽声明加 CAS。

[Allocation](../../../../RHI/Vulkan/Memory.hpp)保存实际 flags 与分配边界。复用 MaintenanceRange，区段分别对齐，避免共享未退休的非 coherent atom。先完成必要的 flush 并保证主机写先于设备使用。设备写回以面向主机的依赖及对应完成值为前提，非 coherent 再 invalidate，最后发布指针。整份映射与子区间维护使用同一分配坐标。coherent 分支仍核对占用和完成。失败时不交付读指针，刷新失败按 T03 封锁受影响存储。

只用 HostAccess::DeviceBusy 无法安全处理两个未完成访问。对可映射存储记录未提交占用和最近冲突票据，按实际共用底层分配判断冲突。staging 每个子资源跟踪本次写入范围和有效代，图内读回额外等待执行器成功归还。开始新的写入不沿用上一代 ready。Map 只映射一个完整 mip/layer 的起点，部分复制调用方按已写矩形和返回的 pitch 定位。不隐式等待未完成复制，失败保留输出 pitch。借用持续到配对 Unmap，提交前再次核对录制后可能变化的主机占用。若一次维护失败影响整个分配，所有受影响的结果都失效。

### 8. 查询只观察既有工作

[事件与读回顺序](../../../../Docs/Architecture/Lifetime.md#readbacks)沿用图尾复制、关闭并接受、捕获事件、后续轮询、完成后按实际 pitch 映射。事件保存所属设备和队列最后接受值，零快照为空闲。非零快照再次使用须复位。Poll、显式 Wait、WaitForIdle 和 GC 共用时间线事实。显式等待只等进入调用时的目标，应用等待有界，超时可继续观察。正常帧和关闭不依赖 vkDeviceWaitIdle。

计时按[队列有效位数](https://docs.vulkan.org/refpages/latest/refpages/source/VkQueueFamilyProperties.html)和设备 timestampPeriod 判断支持。用成对时间戳、区间身份和有界查询池，处理跨有效位回绕和纳秒到秒的换算。不同对象可交错计时。重置必须满足命令作用域限制。上次使用的 available 可能在设备执行新 reset 前仍为真，见 [vkGetQueryPoolResults](https://docs.vulkan.org/refpages/latest/refpages/source/vkGetQueryPoolResults.html)。首版保守地等本次已接受批次完成再非阻塞检查两端 availability，不依赖未启用的 hostQueryReset。只有合法区间的新结果能缓存，未配对或已弃用的标记按实际占用收回。可选图计时准入失败允许跳过统计，设备故障仍走错误路径。

### 9. 退休、失败和宿主退出

按[架构 11.1](../../../../Docs/Architecture/Lifetime.md#retirement)在录制使用点取得依赖。保留每次实际绑定的管线、帧缓冲、上传与读回存储、集合及其资源、间接和几何缓冲、查询池区间，不能只持有最后一次状态。按变更与对象身份去重。遵守 trackLiveness=false 的调用方保活责任，集合自身仍持有资源和视图。用外部持有者覆盖真实完成，不把提前释放未托管集合当合法样例。

队列批次持有物理记录及依赖，避免再持有可重新打开的列表或 Validation 包装。设备的在途表仍可能经资源强引用回到设备。用明确的 owner 收拢打断这条环，不能等设备析构才清空。主循环按公共入口推进回收，测试宿主退出前显式停收与排空。在 [窗口宿主关闭路径](../../../../Platform/VulkanDeviceHost.cpp)的 StopResources 与最终引用判断之间加入可重试的 RHI 收拢。停收后保留查询完成与清理所需分发。窗口的 [DrainLostWindow](../../../../Platform/VulkanPresentation.cpp) 继续单独处理窗口引用。异线程最后解除只交付安全释放，需 owner 串行的命令池、队列及共享删除工作由 owner 完成。

| 结果 | 业务发布与清理 |
|---|---|
| 整批预检失败 | 零次提交，保留原合法列表。没有时间线目标、状态发布或版本迁移 |
| 提交返回可证明未接受的普通失败 | 返回零并保留操作和 VkResult。回滚本次暂存，不重放。只收回确定安全的占用，允许按合同重新录制 |
| 接受后观察超时 | 不推进未完成部分，保留时间线目标和全部依赖，稍后轮询或重试退出 |
| 完成证据异常或接受后另报错误 | 已接受的批次仍归队列。暂停未证明安全的复用，保留可定位首错。业务发布与已接受批次的退休分别处理 |
| 提交、轮询、等待或维护确认设备丢失 | 先锁存失效并通过现有回调报告 Fatal。停止新工作，失败候选不发布、不等待。可能在途的记录单独保留，到失效收拢后才解除保护 |

[提交失败](https://docs.vulkan.org/refpages/latest/refpages/source/vkQueueSubmit.html)和[设备丢失时的在用判定](https://docs.vulkan.org/spec/latest/chapters/devsandqueues.html#devsandqueues-lost-device)不能合并成普通弃包。沿用现有窗口失效路径的原则，仅在确认丢失且无法以正常票据判断安全时由 owner 做必要的队列失效收拢。清理结论只用于合法销毁，不产生业务完成值。受控注入不得跳过仍在真实设备运行的批次。

提交消费者从调用前开启首错捕获。Execute 返回后先读取本次诊断与持久 Fatal，再决定是否接纳非零编号、设置事件及推进历史。相同调用即使返回非零也不能抵消 Fatal。T05 用真实队列和受控返回值验证该顺序，T06 再将同一规则用于实际产品提交点。不能直接套用 [GL 已发前缀处理](../../../../Platform/Presentation.cpp)来推断 Vulkan 的接受事实。

## Risks / Trade-offs

- 多份关闭列表引用同一资源。以两份独立录制交换前后顺序对照第一道转换和永久状态冲突，核对一次批接受或零次提交。
- 绑定和管线命中掩盖真实访问。用同一状态连续更新常量、重复调度、跨域消费及图权限收窄检测，原生参数与独立读回互证。
- 硬件可能只选 coherent。记录 memoryTypeBits、兼容候选、实际 flags 与 atom。可合法选择非 coherent 时做双向真机对照，否则用受控分发核对顺序和尾部，保留未覆盖说明。
- 可选计时与在途容量竞争。按设备创建时的明确预算限制命令存储、上传字节和查询槽，记录容量、占用、耗尽及归还。只在实际压力需要时增长到预算，不引入后台回收线程或吞吐承诺。
- Validation 有仅面向 GL 的分支，Vulkan 可能遗漏公共检查或保留旧执行资格。以同一输入跑裸设备与包装设备，回归受影响的 GL 消费者。保持 [GL 上传](../../../specs/opengl-resource-uploads/spec.md)、[绘制](../../../specs/opengl-immediate-draw/spec.md)、[计算](../../../specs/opengl-immediate-compute/spec.md)、[传输](../../../specs/opengl-immediate-transfer/spec.md)与[查询](../../../specs/opengl-completion-queries/spec.md)的已采纳语义。

## Migration Plan

先建立队列与物理录制的最短接受路径，再接同步、传输、主机交接、绑定与执行，最后接图、查询和退出。按[任务清单](tasks.md)逐段验证，形成首个可用的离屏执行链。正式构建不依赖开发检查目录。若需要撤回，先停止暴露命令入口、排空已接受工作，再成组恢复 T04 的拒绝边界与原设备装配。保留 T03、T04 的资源、程序包和公开描述，无需迁移资产或场景。
