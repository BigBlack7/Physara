# Code Review

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查本次 change 及直接消费者。仅按交接清单核对必要的构建输入、产物身份和验证回执。勿遍历整个 `build/` 或把生成物当作产品源码审查。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | **D18-T02 · B2 独立复核通过，已签收。** CR-001 至 CR-005 全部关闭。[签收版本和证据](#b2-evidence)供 A 执行第 7 节。 |
| 模式 / 关联范围 | [工作包](../../../../Docs/History/Initial.md#d18-t02) · [implement-vulkan-window-presentation](proposal.md) · [增量规格](specs/vulkan-window-presentation/spec.md) · [设计](design.md) |
| Agent-A / Agent-B 会话 | 2026-12-12，A 交接 A1，维护者调度本独立会话执行 B1 首审，A 完成 6.2 并交接 A2。2026-12-13，本会话完成 [B2 复核 6.3](tasks.md#review-loop)。 |
| 待审版本 | `v2.0@9f564748ee0238544a5f20f75a438fe418bd9039`，无暂存。请合看 `git diff HEAD` 与 `git status --short -uall`。已跟踪变更为 Core/Error、Platform 的 CMake 与 DeviceHost、内部状态、GlfwWindow，RHI 的 Vulkan.hpp、Profile.cpp、README，构建说明、两份开发入口和本单。新增 Platform 的 HostOperation.hpp、VulkanDeviceHost.hpp/.cpp、VulkanHostInternal.hpp、VulkanPresentation.cpp、VulkanSwapchain.cpp 及当前 change 五份文件。 |
| A 建议的审查档位 | [X 档](../../../../Docs/Iteration/AgentModels.md#review-tier)，当前映射 GPT-6.3 Astra，`max`。请联合核对分发和实际启用、取消与退出时的图像归属、呈现错误是否已入队、同批信号与呈现两种 fence 的复用证明，以及共用窗口代码对 GL 生命周期的影响。 |
| B 实际审查配置 | B1 首审和 B2 复核均由维护者调度本独立 B 会话。两轮实际档位、模型和推理级别待维护者确认。[调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)中的建议未计作实配。 |
| 审查覆盖 / 排除项 | 按[架构 7.8](../../../../Docs/Architecture/RHI.md#vulkan)、[10.3](../../../../Docs/Architecture/Output.md#present)、[11.5](../../../../Docs/Architecture/Lifetime.md#shutdown)及 [T01 主规格](../../../specs/vulkan-device-profile/spec.md)核对窗口与设备所有权、单次交接、同步、暂停、重建、回滚和关闭。核对 [GL 交换](../../../../Platform/Presentation.cpp)及 [Runtime 直接消费者](../../../../Runtime/Frame.cpp)保持原合同。排除 T03–T08 的资源、管线、通用提交、产品选择、画面和交付。 |
| 检查入口、结果与限制 | [A1 命令与结果](tasks.md#a1-checks) · [清单](../../../../build/d18-t02/handoff.json) SHA-256 `4c93d6f005b5946f3304d5e5a1e02064e2eacd438f67dff3d225f8f4226461a8`。B 在补注释前运行 `python build/d18-t02/Verify.py` 通过。后续见 [B1 首审](#b1-evidence)、[A2 整改](#a2-evidence)与 [B2 独立复核](#b2-evidence)。 |

## 问题与整改

以下行号对应 B1 补注释后的工作区。B1 原生复现使用 A1 静态库，A2 复验另行重建并重链。各项独立保留 A 自检和 B 复核记录。

<a id="cr-001"></a>
### CR-001 [P1] 设备丢失后直接销毁仍有在途记录的命令池和同步对象

- **位置**　[VulkanDeviceHost.cpp](../../../../Platform/VulkanDeviceHost.cpp) `VulkanFailure`、`Shutdown` 444–453、`ReleaseDevice`，以及 [VulkanSwapchain.cpp](../../../../Platform/VulkanSwapchain.cpp) `DestroyChain` 156–187。
- **依据**　[增量规格](specs/vulkan-window-presentation/spec.md)第 6、7 条和[架构 11.5](../../../../Docs/Architecture/Lifetime.md#shutdown)。[Vulkan 设备失效规则](https://docs.vulkan.org/spec/latest/chapters/devsandqueues.html#devsandqueues-lost-device)按**返回失效的那次调用**判断 pending 和 in-use。下一次取得返回失效，不能证明上一批命令已经结束。[命令池销毁条件 00041](https://docs.vulkan.org/refpages/latest/refpages/source/vkDestroyCommandPool.html)和[信号量销毁条件 05149](https://docs.vulkan.org/refpages/latest/refpages/source/vkDestroySemaphore.html)仍适用。
- **问题**　已有 `lost` 时跳过整个 `DrainWindow`，收拢途中才失效也会直接执行 `ReleaseDevice`。B1 在槽 0 真实提交并呈现，延后完成观察，在槽 1 取得处模拟 `DEVICE_LOST`。槽 0 仍为 `Presented`，已接受 1、已观察 0，宿主即调用 `destroyPool`，期间没有检查旧槽。A1 的失效对照发生在首笔工作之前。B1 在销毁入口独立等齐三只真实 fence 后才转发，证明的是缺少销毁前提，未制造真实驱动故障。
- **整改与验证要求**　锁存失效后停止新工作。退出时单独确认仍可能被使用的取得、提交、呈现对象满足销毁条件，覆盖失效发生在收拢期间的情况。区分原生清理依据与业务完成，不等待失败票据，不推进正常完成值。复测上面的跨槽次序，记录最后一次收拢与首个销毁的顺序，同时保留无在途工作的失效对照。
- [x] A 已整改并自检
- A 修正与证据　失效退出改为逐槽确认可能在用的原生对象，覆盖正常收拢途中失效。提交本身失效且无有效票据时单独收拢队列，取得及呈现仍按 fence 核对。重链 B1 后，首次销毁命令池前已有宿主等待。补充检查先延迟失效清理，再观察最后 fence 和首次销毁，顺序为 1、2，已接受 1、业务完成仍为 0。保留首笔工作前失效的对照。见 [A2 回执](#a2-evidence)。
- [x] B 已复核通过
- **B2 复核与证据**　[失效收拢](../../../../Platform/VulkanPresentation.cpp)按槽核对取得、提交和可能已入队的呈现。提交本身失效时只在退出路径收拢队列，不等失败编号。两配置重放均在首次销毁前观察到宿主等待，关闭途中失效时最后一次 fence 检查序号 1，首次销毁序号 2，业务完成值仍为 0。另以[双槽呈现失效](#b2-evidence)验证前槽已收拢、后槽延迟时不能提前销毁。已补充失效与正常完成的区别。

<a id="cr-002"></a>
### CR-002 [P1] 取消归还遇到持续的 surface 丢失，关闭无法推进

- **位置**　[VulkanPresentation.cpp](../../../../Platform/VulkanPresentation.cpp) `CollectSlot` 77–92、`CollectWindow` 97–110、`DrainWindow`，以及 [VulkanDeviceHost.cpp](../../../../Platform/VulkanDeviceHost.cpp) `Shutdown` 444–451 和析构。
- **依据**　增量规格第 5、7 条要求失败后保留责任，设备可用时仍要能完成退出。[显式归还](https://docs.vulkan.org/refpages/latest/refpages/source/vkReleaseSwapchainImagesKHR.html)可返回 `VK_ERROR_SURFACE_LOST_KHR`。[销毁交换链的条件 01282](https://docs.vulkan.org/refpages/latest/refpages/source/vkDestroySwapchainKHR.html)要求全部图像使用结束，另须满足[呈现引用的释放条件](https://docs.vulkan.org/refpages/latest/refpages/source/VkSwapchainPresentFenceInfoKHR.html)。
- **问题**　槽 1 的呈现待退休，槽 0 取消后已观察时间线 2 和对应 fence。让槽 0 的归还持续返回 `SURFACE_LOST`，每次都原样留在 `Releasing` 并提前退出整代遍历。B1 连续三次关闭的归还调用累计为 2、3、4，槽 1 的呈现检查始终为 0，`stopped=false` 且仍占用进程。只有撤掉故障才关闭。直接析构会触发终止。
- **原检查的缺口**　[A1 Controls](../../../../build/d18-t02/Controls.cpp) 的 `refuseRelease` 注入一次 `OUT_OF_HOST_MEMORY` 并在关闭前恢复分发。[对应版本的 Vulkan 注册表](https://github.com/KhronosGroup/Vulkan-Docs/blob/v1.4.357/xml/vk.xml#L18765-L18770)为该入口列出 `SURFACE_LOST`、`UNKNOWN` 和 `VALIDATION_FAILED`。应以实际允许的持续表面丢失覆盖退出路径。
- **整改与验证要求**　保留原生首错，禁用该链的新取得与复用。区别可重试等待和永久失去表面，继续收拢其余槽。所有图像使用及已入队呈现均有释放依据后，允许沿整链销毁路径退出，不伪报归还成功或设备丢失。保持归还持续失败，只放开另一个槽的呈现观察，验证先保留后释放、重复关闭幂等、新宿主可占用。
- [x] A 已整改并自检
- A 修正与证据　显式归还返回 `SURFACE_LOST` 时保留未归还状态，槽只允许随链销毁，继续观察其余槽。两配置持续注入同一故障，三次关闭中归还累计 1 次、另一槽累计检查 3 次。仅放开呈现观察后关闭成功，重复关闭和新宿主占用均通过。见 [A2 补充检查](#a2-evidence)。
- [x] B 已复核通过
- **B2 复核与证据**　`CollectSlot` 在设备访问结束、归还报表面丢失后标记 `RetireWithChain`，保留未归还事实。`CollectWindow` 仍检查其它槽。两配置各连续三次关闭，归还累计 1 次，另一槽检查 3 次。保持归还故障，只放开呈现观察后正常退出，重复关闭和重新占用均通过。已核对该阶段只能随链销毁的说明。

<a id="cr-003"></a>
### CR-003 [P2] 建链期间同步改变窗口尺寸，旧链误用了新请求尺寸

- **位置**　[VulkanSwapchain.cpp](../../../../Platform/VulkanSwapchain.cpp) `DescribeChain` 54、`BuildChain` 194–237，[VulkanPresentation.cpp](../../../../Platform/VulkanPresentation.cpp) `AcquireWindow` 125–170 和 `SubmitClear` 309–315。
- **依据**　[设计 3、4](design.md)要求区分建链时的窗口像素与协商范围，提交前尺寸已失效则取消。[Win32 WSI](https://docs.vulkan.org/spec/latest/chapters/VK_KHR_surface/wsi.html)可同步派发消息，[GLFW 事件回调](https://www.glfw.org/docs/latest/input_guide.html#events)也能在轮询之外更新窗口。见 [OnFramebufferSize](../../../../Platform/GlfwInput.cpp) 与 [InputState::Apply](../../../../Platform/InputState.cpp)。
- **问题**　`window` 是累积器的引用。计算 `imageExtent` 后到发布 `requestedPixels` 前，回调可以修改同一对象。B1 在原生建链成功、返回宿主前同步将窗口从 420×280 调至 510×310。第 2 代实际为 420×280，却登记请求 510×310。真实取得成功，轮询后仍未标记重建，`SubmitClear` 返回正常票据 1，驱动实际呈现返回 `OUT_OF_DATE`。第 3 代重建后才恢复。
- **整改与验证要求**　以值保存参与本次协商的像素尺寸，用同一份输入选择范围和登记请求。建链返回后用最新窗口事实决定暂停或重试，已取得再失配则只消费一次取消。复测同步 resize 和零像素，确认旧尺寸不获正常清色票据、恢复后可呈现，同时保持固定或钳制范围不会反复重建。
- [x] A 已整改并自检
- A 修正与证据　按值保存建链像素并用于协商和请求登记。建链后再次核对窗口，取得期间失配则由宿主消费一次取消。B1 的 420×280 → 510×310 对照中，第 2 代保留原请求并安排重建，票据 1 对应第 3 代。另验同步零像素、恢复后呈现和固定范围稳定。见 [A2 重放](#a2-evidence)。
- [x] B 已复核通过
- **B2 复核与证据**　`BuildChain` 用同一份值协商并登记请求，`AcquireWindow` 在建链和成功取得后分别复查实时状态。两配置中第 2 代登记 420×280，窗口变为 510×310 时直接安排重建。第 3 代首次清色才得到票据 1，真实呈现成功。建链中零像素暂停，取得中零像素仅提交一次取消，恢复后能呈现，稳定的固定范围未重复建链。已明确无凭据返回时由谁负责已取得的图像。

<a id="cr-004"></a>
### CR-004 [P2] 关闭接管已提交图像时丢弃最后一次呈现回执

- **位置**　[VulkanPresentation.cpp](../../../../Platform/VulkanPresentation.cpp) `PresentWindow` 337–377 与 `DrainWindow` 395–408，[VulkanDeviceHost.cpp](../../../../Platform/VulkanDeviceHost.cpp) `Info` 和 `Shutdown`。
- **依据**　增量规格第 4 条和设计 5 要求已接受票据、实际尝试、原生结果和退休分别可核对。[呈现过期](https://docs.vulkan.org/refpages/latest/refpages/source/vkQueuePresentKHR.html)仍会排入等待，正常退出与最后一次呈现成功可以分别成立。
- **问题**　调用者已 `SubmitClear` 但尚未 `Present` 时关闭。宿主接管呈现并写入局部 `receipt`，随后直接丢弃。B1 在真实入队后受控返回 `OUT_OF_DATE`，记录到调用 1 次、票据 1、原生码 −1000001004。关闭成功，新增诊断 0，`Info()` 为空。调用方无法区分该次成功、次优或过期，也无法核对这次等待时间。
- **整改与验证要求**　为关闭接管的实际尝试保留一份有界、退出后仍可核对的回执或诊断，关联窗口与交换链代、图像、票据、结果和 CPU 秒数。保持关闭和呈现两个结论独立。用已提交未呈现的关闭路径对照成功与过期，延迟呈现 fence 后重试关闭，验证原生调用和记录均只有一次。
- [x] A 已整改并自检
- A 修正与证据　`ShutdownPresentation()` 在关闭接管实际呈现时保留单份自持回执。成功及受控 OUT_OF_DATE 两条路径都延迟呈现 fence，重试和停止后读取的窗口、代、图像、票据、结果和秒数保持一致，原生调用各 1 次。B1 原探针只数诊断，新增回执由 [A2 补充检查](#a2-evidence)读取。
- [x] B 已复核通过
- **B2 复核与证据**　`DrainWindow` 仅在关闭接管已提交图像时写入自持回执。两配置通过 `ShutdownPresentation()` 读取成功和受控过期结果，延迟后重试及停止后各项身份、票据、原生结果和秒数一致，每个场景只呈现一次。额外双槽检查也保留了失效回执。已核对接口的所属线程、读取时机和按值返回说明。

<a id="cr-005"></a>
### CR-005 [P2] 候选被拒绝时，宿主丢失已查询的能力差值和设备信息

- **位置**　[Profile.cpp](../../../../RHI/Vulkan/Profile.cpp) 205、335 与 [Capabilities.cpp](../../../../RHI/Vulkan/Capabilities.cpp) 193 产生 `Failure`。[VulkanDeviceHost.cpp](../../../../Platform/VulkanDeviceHost.cpp) 的 `OpenCandidate`、`SelectDevice`、`VulkanFailure` 和 [VulkanSwapchain.cpp](../../../../Platform/VulkanSwapchain.cpp) 31、72 将其转为宿主错误。
- **依据**　增量规格第 2 条、[T01 设备与窗口能力规格](../../../specs/vulkan-device-profile/spec.md)和[任务 2.2](tasks.md)要求分候选保留基础结果、实际驱动和可定位的窗口拒因。
- **问题**　RHI 已提供 `required/available`，宿主只传操作名和 `VkResult`。例如缺传输源和缺传输目的都会只剩 `surface.supportedUsageFlags`。下一候选前还会清空设备快照。B1 实机拒绝日志中 Intel 仅有设备名及缺少维护扩展，另一候选仅有 `physical.apiVersion candidate=1`。独立的设备枚举不能还原本次 surface 的用途中缺了哪一位，也无法按枚举序号跨运行确认驱动身份。
- **整改与验证要求**　沿现有有界错误或诊断保存已取得的设备、驱动和选族信息，传递有意义的请求值和实得值或具体缺项。未到达的步骤保持未查询。用现有缺用途对照分别移除传输源和目的，核对拒因可区分，继续尝试下一候选后仍可定位前一设备，且无能力串用。
- [x] A 已整改并自检
- A 修正与证据　按候选复制已取得的基本属性、驱动与选族。早期版本拒绝不填族号。两配置缺传输源或目的时分别得到 `required=19 available=158` 和 `required=19 available=157`。NVIDIA 已被选中后仍可独立读取 Intel 101.6129、族 0 和低版本候选的驱动与版本差值。见 [A2 回执](#a2-evidence)。
- [x] B 已复核通过
- **B2 复核与证据**　`InspectAdapter` 交付独立的已读属性，`VulkanFailure` 在更换候选前复制驱动、已选族和成对数值。两配置复验分别缺传输源、目的时要求均为 19，实得分别为 158、157。选中 NVIDIA 后仍能区分 Intel 101.6129 族 0 与低版本候选，后者保留 API 要求 4206592 和实得 4202855，未虚构队列族。已核对未查询、已选择与创建成功的说明。

优先级用于排序：P0 紧急阻断，P1 高风险，P2 一般缺陷/规范问题，P3 局部可读性问题。所有正式问题均须关闭或由 B 有依据地撤回；非阻塞建议单独注明。撤回保留理由，不勾选为已修复。

## B 的注释覆盖

B1 通读并核对 13 份第一方 C++ 和 CMake 文件。B2 对照原件复核 A2 的 7 份改动，另 6 份与 B1 输入一致。两轮 B 的源码编辑均限于注释。

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| [Error.hpp](../../../../Engine/Core/Error.hpp)、[DeviceHost.cpp](../../../../Platform/DeviceHost.cpp) | 错误域、产品 GL 装配和共用输入发布 | 保留有符号原生码、窗口身份、首错和清理计数 | GL 就绪条件、等待事件归入下次发布、事件借用边界 | 已核对 GL 直接消费者，未发现本轮引入的 GL 回归 |
| [DeviceHostInternal.hpp](../../../../Platform/DeviceHostInternal.hpp)、[HostOperation.hpp](../../../../Platform/HostOperation.hpp)、[GlfwWindow.cpp](../../../../Platform/GlfwWindow.cpp) | 进程占用、稳定的回调目标和 API 选择 | 所属线程、重入、可恢复拒绝、关闭重试 | 身份不回退、GL 专属 context、先断输入再恢复回调和释放进程 | 已复查停止和重新占用，无遗留 |
| [Platform CMake](../../../../Platform/CMakeLists.txt)、[Vulkan.hpp](../../../../RHI/Vulkan.hpp)、[Profile.cpp](../../../../RHI/Vulkan/Profile.cpp) | 私有原生依赖、按候选查询及创建 | 区分已读属性、特性要求与实际启用 | 查询链断开、窗口表替换、版本拒绝时的属性副本 | 已核对可选输出与宿主诊断，无遗留 |
| [VulkanDeviceHost.hpp](../../../../Platform/VulkanDeviceHost.hpp)、[实现](../../../../Platform/VulkanDeviceHost.cpp)、[内部状态](../../../../Platform/VulkanHostInternal.hpp) | 实例、设备、窗口与凭据所有权 | 无凭据的返回、关闭重试、停止后读取回执 | 按候选保留拒因、按槽区分提交和呈现失效 | 已补齐责任与读取条件，无遗留 |
| [VulkanSwapchain.cpp](../../../../Platform/VulkanSwapchain.cpp)、[VulkanPresentation.cpp](../../../../Platform/VulkanPresentation.cpp) | 建链、取得、清色、取消与退休 | 协商快照与实时回调、一次性取消、整链销毁 | 按阶段核对 fence、失效后逐槽收拢、接管呈现只记录一次 | 已同步核对全部修正分支，无遗留 |

<a id="b1-evidence"></a>
### B1 证据和限制

| 类别 | 输入与执行 | 结果与适用范围 |
|---|---|---|
| A1 身份及复用 | 对照 HEAD、空暂存、实际 diff 和未跟踪文件。注释前校验 21 项工作区输入、90 项材料、Debug / Release 各 381 个包和实际加载的 4 个程序 | 复用 A1 两配置构建、依赖、可见窗口、Boundary、Rollback、Release 原生及受控回执。GL 隐藏启动和实际交换沿用 Intel 回执，票据分别为 122、13。未重建产品或另测画质 |
| B 独立重放 | 使用 A1 的 Debug 可执行文件，在隐藏窗口请求 Khronos 验证及同步检查。[Native 回执](../../../../build/d18-t02/b1/native-debug.log) · [Controls 回执](../../../../build/d18-t02/b1/controls-debug.log) | NVIDIA GeForce RTX 4080 Laptop，驱动 621.01，族 0，KHR。取得、连续取消与呈现、错误凭据拒绝、部分创建回滚、延迟呈现与提交 fence 对照通过。未见 VUID 或同步冲突。拒绝日志与源码共同支持 CR-005 |
| B 关闭对照 | [Review.cpp](../../../../build/d18-t02/b1/Review.cpp) 复用 A1 的隐藏窗口消费者，以 [Build.ps1](../../../../build/d18-t02/b1/Build.ps1) 链接 A1 同配置库。[Debug](../../../../build/d18-t02/b1/Debug.log) · [Release](../../../../build/d18-t02/b1/Release.log) | 两配置均复现 CR-001、002、004。真实取得、提交和呈现，进程内控制观察时序及返回码。CR-001 在转发销毁前另行等齐真实 fence，CR-002 在记录三次拒绝后恢复原分发完成清理，CR-004 在真实成功入队后替换结果。无真实设备或表面失效 |
| B 重建对照 | [Resize.cpp](../../../../build/d18-t02/b1/Resize.cpp) 用 [BuildResize.ps1](../../../../build/d18-t02/b1/BuildResize.ps1) 链接同组库。[Debug](../../../../build/d18-t02/b1/resize-Debug.log) · [Release](../../../../build/d18-t02/b1/resize-Release.log) | CR-003 两配置一致。仅首次取得模拟过期以触发重建，控制 GLFW 调整窗口的时机。后续建链、回调、取得、提交、呈现过期及恢复均为真实调用 |
| B 注释核对 | [B1 清单](../../../../build/d18-t02/b1/b1-review.json) SHA-256 `7df419acc51ee0f72705aaee1fea5aac2fad28409aeacf248f938ddf38a1e450`。用 [VerifyAnnotations.py](../../../../build/d18-t02/b1/VerifyAnnotations.py) 按 A1 哈希核对注释前原件与本轮输入 | 13 份文件逐行排除独立注释及字段说明后相同，未触及宏续行、编译指令、CMake 命令。A1 的 90 项材料未被覆盖。B1 原生证据对应注释前 A1，后续整改须重新建立输入对应关系 |

本轮未实测仅 EXT 的设备或真实失效。普通路径按 [Acquire 的信号顺序](https://docs.vulkan.org/spec/latest/chapters/synchronization.html#synchronization-signal-operation-order)、[提交失败语义](https://docs.vulkan.org/refpages/latest/refpages/source/vkQueueSubmit.html)和[呈现入队语义](https://docs.vulkan.org/refpages/latest/refpages/source/vkQueuePresentKHR.html)核对。正常取消通过空提交消费取得信号，完成后显式归还。未入队的内存错误不等呈现 fence，已入队的过期结果仍持有呈现责任。上述结论不覆盖 CR-001、002 的退出缺口。

**复测入口**　从仓库根运行 `build/d18-t02/b1/Build.ps1` 和 `BuildResize.ps1` 后，在该目录依次执行 `Debug.exe`、`Release.exe`、`Resize-Debug.exe`、`Resize-Release.exe`。Debug 沿用 A1 的 `VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation` 和 `VK_LAYER_VALIDATE_SYNC=1`，Release 清除两项设置。脚本当前链接 A1 的 `product/lib`。复核整改时应改用新候选的库和配套头，保留本轮原件。临时程序的退出码只说明观察流程完成，各项预期见对应 CR。

<a id="a2-evidence"></a>
## A2 整改交接

- 2026-12-12，基准与文件范围沿用本单顶部。保留 B1 注释及原始发现，正式代码变化限于 Platform 下 VulkanDeviceHost.hpp/.cpp、VulkanHostInternal.hpp、VulkanPresentation.cpp、VulkanSwapchain.cpp 及 RHI 的 Vulkan.hpp、Vulkan/Profile.cpp。建议沿用 X 档，重点复核失效时逐槽销毁条件、永久失去 surface 后的整链清理、同步回调和诊断归属。B 实际配置仍待维护者登记。
- [A2 清单](../../../../build/d18-t02/a2/handoff.json) SHA-256 `ea1e193a89b1fd9763e8379f81e79dc1f5178b0f65d51f0706f95000de72494b`。仓库根执行 `python build/d18-t02/a2/Verify.py`。保留 A1、B1 材料及签收前状态。详见[复现步骤与范围](tasks.md#a2-recheck)。
- B1 关闭反例重链 [Debug](../../../../build/d18-t02/a2/Review-Debug.log) · [Release](../../../../build/d18-t02/a2/Review-Release.log)。重建反例 [Debug](../../../../build/d18-t02/a2/Resize-Debug.log) · [Release](../../../../build/d18-t02/a2/Resize-Release.log)。[新增对照](../../../../build/d18-t02/a2/Corrections.cpp)及[补充 Debug](../../../../build/d18-t02/a2/Corrections-Debug.log) · [补充 Release](../../../../build/d18-t02/a2/Corrections-Release.log)覆盖持续失效和退出后回执。
- [窗口 Debug](../../../../build/d18-t02/a2/Native-Debug.log) · [窗口 Release](../../../../build/d18-t02/a2/Native-Release.log)。两配置原生 KHR 窗口、现有边界与受控检查通过。未制造真实设备丢失或 surface 丢失。未强制 EXT，GL 复用 A1。下列 B1 结论保留为首审记录，A 自检不改变 B 的复核项。

<a id="b2-evidence"></a>
## B2 签收版本与复核证据

2026-12-13，`v2.0@9f564748ee0238544a5f20f75a438fe418bd9039`，无暂存，含上表所列未暂存和未跟踪输入。签收对象为 A2 实现加 B2 注释。[B2 清单](../../../../build/d18-t02/b2/b2-review.json) SHA-256 `9c45893b443896695d4ceed69bfd228bdfd83e6d3799913aeeeaed9a934cbe79`。问题单与 change tasks 是单独留存的记录，未计入 21 项输入。

- **版本核对**　补注释前运行 `python build/d18-t02/a2/Verify.py`，匹配 A1、B1、A2 各 90、18、55 项材料和 A2 的 21 项输入。补注释后运行 [B2 校验脚本](../../../../build/d18-t02/b2/Verify.py) `python build/d18-t02/b2/Verify.py`，核对最终输入和 19 项本地材料。对比 A2 原件，5 份 Platform 文件仅有中文注释差异，宏、续行、接口和构建命令不变。
- **本轮实跑**　NVIDIA GeForce RTX 4080 Laptop、621.01、族 0、KHR，隐藏窗口。两配置各运行下表 4 个程序，Debug 启用 Khronos 验证层并请求同步验证，未见 VUID、验证错误或同步冲突。前三项直接运行 A2 清单中同配置的程序，第四项按 [Build.ps1](../../../../build/d18-t02/b2/Build.ps1) 链接同配置 A2 库。输出另存于 `build/d18-t02/b2/`。

| 检查 | Debug | Release | 独立判据 |
|---|---|---|---|
| Review | [回执](../../../../build/d18-t02/b2/Review-Debug.log) | [回执](../../../../build/d18-t02/b2/Review-Release.log) | 失效后销毁前已有宿主等待。归还失败不再阻断下一槽。关闭回执另由 Corrections 读取 |
| Resize | [回执](../../../../build/d18-t02/b2/Resize-Debug.log) | [回执](../../../../build/d18-t02/b2/Resize-Release.log) | 同步 resize 后第 2 代无正常提交，第 3 代取得票据 1 并呈现成功 |
| Corrections | [回执](../../../../build/d18-t02/b2/Corrections-Debug.log) | [回执](../../../../build/d18-t02/b2/Corrections-Release.log) | 复核持续归还失败、收拢及提交失效、稳定回执、零像素恢复、固定范围和候选诊断 |
| [LostPresent](../../../../build/d18-t02/b2/LostPresent.cpp) | [回执](../../../../build/d18-t02/b2/LostPresent-Debug.log) | [回执](../../../../build/d18-t02/b2/LostPresent-Release.log) | 槽 0 已呈现，槽 2 提交后由关闭接管。真实入队后模拟设备丢失，延迟槽 2 的呈现观察。旧槽检查 1 次，后槽检查 3 次。放行前未销毁，放行后仅销毁一次。接管呈现只调用一次，票据 2 的失效回执稳定，正常完成值保持 0 |

判定失效清理时按[设备丢失规则](https://docs.vulkan.org/spec/latest/chapters/devsandqueues.html#devsandqueues-lost-device)核对[逐槽等待](https://docs.vulkan.org/refpages/latest/refpages/source/vkWaitForFences.html)和[队列等待](https://docs.vulkan.org/refpages/latest/refpages/source/vkQueueWaitIdle.html)各自覆盖的对象。双槽对照在真实 fence 满足后才模拟相应等待的失效返回，未向驱动转发不安全的销毁。

**复用与限制**　复用 A2 的构建、可见窗口、Controls 和 Boundary 证据。GL 启动、交换与部分初始化回滚复用 A1，已匹配两配置各 381 个包。未重建完整产品或验证仅 EXT 路径。设备和表面失效均为受控返回，未诱发真实硬件故障。整帧 Renderer、产品后端选择和画质不在本次签收范围内。

## 本轮验收与留存

- **B1 首审记录**　2026-12-12，A1 代码未通过，5 项均退回 A。首轮注释已核对，原始问题及整改要求保留在各编号下。
- **B2 代码正确性通过。** [CR-001](#cr-001)、[CR-002](#cr-002)、[CR-003](#cr-003)、[CR-004](#cr-004)、[CR-005](#cr-005) 已分别复核，5/5 关闭。未发现新增阻塞问题。
- **B2 注释可读性通过。** 核对上述 13 份文件的职责、接口、状态转换和失败后的所有权。B 已完成 6.3，签收上述 B2 版本。A 核对签收原件和输入后执行第 7 节，变更行为或构建输入须重新交审。
- A 最终验证结果由 A 记入 change 的 tasks，保留 B 签收时的问题单原件。
- A 在对应 change 的 tasks 留存档位建议、实际审查配置、验收结论和证据。开发计划在对应 T 记录完成状态并引用该 change。
- 归档/重置条件：闭环验收、最终 verify、结论留存且归档成功后恢复空模板。未完成时保留本轮记录。
