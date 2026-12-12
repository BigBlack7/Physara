# Design

## Context

[D18-T02](../../../../Docs/Developments/D18-Vulkan.md#d18-t02) 承接 [T01 的验收边界](../2026-12-12-establish-vulkan-device-profile/tasks.md)。T01 用临时窗口核对了 surface 支持和时间线 0→1，没有创建交换链。两台设备都能建立基础请求，只有当时的 NVIDIA 候选报告了 swapchain maintenance1。T01 没有请求该特性，不能据此宣称任何一台已通过呈现验收。

[当前创建流程](../../../../Platform/DeviceHost.cpp)先激活 GL context，再核实默认缓冲、建立 raw/Validation 设备并读取 WGL 设置。[现有呈现](../../../../Platform/Presentation.cpp)按槽保存 PresentColor 和 Event，末端复制后才交换。[Runtime](../../../../Runtime/Frame.cpp)在准备失败时可直接退还尚未录制的 GL 取得。Vulkan 成功取得时已承担图像和信号的处理责任，即使之后没有任何场景命令。

## Goals / Non-Goals

**目标**

- 按[增量规格](specs/vulkan-window-presentation/spec.md)在正式 Platform 路径验证真实窗口图像的完整寿命。任一时刻均能判断谁有权推进、哪些原生操作已接受、哪些对象仍不可复用。
- 为 [T03](../../../../Docs/Developments/D18-Vulkan.md#d18-t03)、[T05](../../../../Docs/Developments/D18-Vulkan.md#d18-t05) 和 [T06](../../../../Docs/Developments/D18-Vulkan.md#d18-t06) 留下明确的借用边界与单次提交交接。

**非目标**

不增加产品选择、第二套事件循环、通用窗口虚函数或未经验证的 RHI 包装。不接入完整 Renderer、UI、截图、运行时切换 VSync、跨队列所有权转移、设备透明恢复或呈现性能调优。首版只走普通非共享交换链。正常最小帧只需完整初始化颜色，无需 Shader、图形管线或帧缓冲包装。

## Decisions

### 1. 同一窗口所有权，两个明确的就绪条件

[架构 7.8](../../../../Docs/Architecture.md#vulkan)将原生窗口与设备寿命交给 Platform。增加 Platform 内部的 VulkanDeviceHost 所有者和可由原生消费者显式调用的创建入口，实现在 `Platform/VulkanDeviceHost.cpp`。沿用 [DeviceHost 内部状态](../../../../Platform/DeviceHostInternal.hpp)能共用的窗口事实与操作保护。继续由现有产品工厂返回满足 [native-window-host](../../../specs/native-window-host/spec.md) 的 GL 宿主。把半初始化 Vulkan 设备从该工厂作为 Ready 返回会违反 GetDevice 的承诺。

| 共用或分开的责任 | 处置 |
|---|---|
| [进程占用与回调](../../../../Platform/GlfwWindow.cpp) | 两条路径使用同一个 ReserveProcess、WindowId 分配源和 GLFW 错误捕获。先校验配置和所属线程，再执行原生操作。窗口用户指针始终指向寿命稳定的同一状态。重入、线程错误、身份耗尽均在副作用前拒绝 |
| [窗口输入](../../../../Platform/GlfwInput.cpp)与 [WindowState](../../../../Platform/Input.hpp) | 复用初始化、轮询、有限事件等待、回调卸载和单次发布。逻辑尺寸、像素尺寸、缩放与最小化分别保留。closeRequested 只发布意图，等待期间不提前消费下一批输入 |
| OpenGL | 保持原窗口 hints、context、GL 入口、验证设备、[WGL 设置确认](../../../../Platform/WindowSettings.cpp)、PresentColor 与 Event。关闭保留外部引用拒绝、待收拢和当前 context 检查 |
| Vulkan | 默认 hints 后设置 GLFW_NO_API。跳过 GL 激活、WGL 设置、GL 资源和解绑逻辑。独立保存原生能力快照、当前窗口状态和阶段，不向 GL HostInfo 填虚构值，零像素时可有宿主而无可取得链 |

创建与销毁均在主线程，整个宿主串行操作。原生错误保留窗口代、阶段、操作、候选、原始 VkResult 和有界自持消息，沿现有首错与附加错误归并规则处理。区分 GLFW、GL 与 Vulkan 来源，不能让现有二选一的格式化把 VkResult 记成 GL 错误。回调内不做重建和提交。沿 [Platform 私有构建关系](../../../../Platform/CMakeLists.txt)接入，原生头、分发宏和 GLFW 类型不传给 Runtime、Editor 或通用 RHI。

### 2. 取得可证明退休的窗口路径

沿 [VulkanLoader](../../../../Platform/VulkanLoader.cpp) 获取实例入口与 GLFW 必需扩展。通过 GLFW 创建 Win32 surface。沿 [T01 的查询、计划、创建和失败回滚](../../../../RHI/Vulkan/Profile.cpp)增量加入明确的呈现需求，避免再建一套设备创建器。按枚举顺序检查同一物理设备、surface 和单 Graphics/Compute/Present 族，保留各候选拒因；下一候选不继承前一候选的入口、能力或链。没有可用候选时明确失败。已运行宿主不静默换卡或切换 GL。候选错误在替换快照前复制已取得的设备名称、厂商、设备与驱动标识和选定族。版本提前拒绝时保留已读基本属性，未选族时不填默认族号。限额与用途同时记录 required 和 available。

此次窗口路径选择 **maintenance1 的呈现 fence 和显式归还图像**。优先完整 [KHR 路径](https://docs.vulkan.org/refpages/latest/refpages/source/VK_KHR_swapchain_maintenance1.html)，兼容具备同等能力的 [EXT 路径](https://docs.vulkan.org/refpages/latest/refpages/source/VK_EXT_swapchain_maintenance1.html)。按实际可用的实例扩展和设备扩展匹配，不根据 API 版本、驱动名或函数地址推定启用。

1. 创建实例前核对并启用所需 surface 扩展、`VK_KHR_get_surface_capabilities2` 和对应的 [KHR surface maintenance1](https://docs.vulkan.org/refpages/latest/refpages/source/VK_KHR_surface_maintenance1.html) 或 [EXT 同族依赖](https://docs.vulkan.org/refpages/latest/refpages/source/VK_EXT_surface_maintenance1.html)。实例层需覆盖后续要尝试的设备路径，名称去重。T01 的 1.3 核心已提供 features2 入口。
2. 只对具备相应依赖的候选查 `swapchainMaintenance1`。在 [Requirements、DeviceRequest 与成功记录](../../../../RHI/Vulkan.hpp)明确区分未请求、KHR、EXT。选择一条完整路径，将 VK_KHR_swapchain、对应设备扩展和特性位写入真实创建链，取匹配的释放入口并验证全部必需分发。不可重复挂接别名结构。查询链地址不留在拷贝的快照里。入口缺失时在实际所有者释放设备前回滚。
3. 纯设备及 T01 原有仅检查窗口的请求保持原语义。未满足额外条件只拒绝本次窗口路径。保留基础能力与受限原因，并在 RHI、构建说明中登记这一差别。

仅按再次取得同一图像回收等待信号量，还解决不了退出时最后一批呈现。Khronos 的[信号量复用说明](https://docs.vulkan.org/guide/latest/swapchain_semaphore_reuse.html)指出 WaitIdle 缺少这里需要的呈现保证。首版选择能验证的路径，不对无相应机制的设备宣称完整窗口支持。

### 3. 按帧边界和实际 surface 建立一代

每次进入取得边界，先推进回收、合并最新窗口事实。最小化、零像素或原生范围为零时返回 Suspended，保留事件处理和已有清理责任。普通 View 调整不置重建标记。对非零范围刷新当前 surface 的队列支持、能力、格式和模式，遵守 T01 的无支持族提前结束规则。已选设备、族或 surface 失效时停止该路径。

- 按 [VkSwapchainCreateInfoKHR](https://docs.vulkan.org/refpages/latest/refpages/source/VkSwapchainCreateInfoKHR.html) 使用固定 currentExtent，否则将 framebuffer 像素限制在可用范围。区分最近处理的窗口像素值与实际链尺寸，避免固定范围或钳制导致每帧重建。协商前复制窗口像素，建链与登记使用同一份值。原生建链或取得期间可能同步触发窗口回调，返回后再检查最新像素和最小化状态。失配时无取得则暂停或重试，已有取得则由宿主接管一次取消。图像数以 minImageCount 和有界槽需求为依据，受非零 maxImageCount 约束，检查算术及实际返回数。完整枚举成功前不发布。
- 采用 T01 的 sRGB 配对及颜色附件、传输源、传输目的组合，调用 [InspectImage](../../../../RHI/Vulkan/Capabilities.cpp) 复核实际尺寸、混合与单样本条件。单层、单 mip、独占同族，使用支持的当前变换及可用复合透明度，优先不透明。初始选择 FIFO，并报告实际选择。T02 不把 FIFO 声称为已确认的 WGL 设置，也不更改产品设置。
- 宿主维护一个当前代及其有界槽记录。出现待重建时停止旧代新取得，只推进已取得图像和已有回执。旧代安全收拢后销毁，再以空 oldSwapchain 创建一代，成功后整体发布并分配不回绕的新代。舍弃新旧链重叠能避免多次 resize 堆积待退休链，也避开传入 oldSwapchain 后即使创建失败旧链仍退休的陷阱。新建期间再次失配按最新事实有限重试，硬失败回滚部分新对象，绝不回到已销毁链。

### 4. 单次取得和两条结束路径

沿用 [PresentationToken](../../../../Platform/Presentation.hpp) 的 WindowId、slotIndex、targetGeneration、acquisition。宿主另存实际 imageIndex 和状态，不假设槽号等于图像下标。每代图像记录其真实布局来源与待归还情况，不按槽推断颜色内容。对外至多一个 CPU 活动取得；已交给宿主退休的多笔工作受现有 1–3 个槽约束。

| 状态与事件 | 结果与仍由宿主保有的责任 |
|---|---|
| 空闲，窗口不可渲染或槽仍忙 | Suspended 或 Retry，不调用不合法的取得。检查槽范围、阶段及代号余量后才进入驱动 |
| [取得](https://docs.vulkan.org/refpages/latest/refpages/source/vkAcquireNextImageKHR.html)使用有限 timeout | NOT_READY、TIMEOUT 无图像，OUT_OF_DATE 无图像且标记重建。均不把未绑定的 fence 当作待完成。SUCCESS、SUBOPTIMAL 立即登记图像和信号，后者同时标记重建 |
| 已取得，准备交付或录制 | 先记录内部责任，再交付凭据。后续分配或准备失败沿取消路径。进入提交前重校验阶段与活动身份，参数拒绝不消费合法取得 |
| 已取得，正常提交已接受 | 仅保留一次呈现资格和真实票据。此后窗口变化或调用方放弃，由宿主完成交接，不能再次取消、重发提交或重复等待取得信号 |
| 已取得，未提交而取消 | 立即结束调用方权限。宿主接管等待和归还，完成前禁止相应资源及图像复用。未归还图像时暂缓新的 acquire，防止连续取消超过原生取得限额 |
| 已呈现或取消待回收 | 每个槽记录仍需观察的完成条件，旧凭据不可重用。允许其他满足条件的槽继续，不把 GPU 完成与呈现退休合并 |

**每槽的资源。** 在取得之前准备二进制 image-available、独立的 acquire fence、二进制 render-finished、整批提交 fence、present fence、宿主命令存储及回执位置。只在上次实际用途已完成后重用。fence 重置与待观察登记分开，已重置不代表已有操作会发信号。保留 acquire fence 是为了在成功取得后连等待提交也未被接受的异常路径仍能证明取得信号操作已结束。[同一提交批次中的信号操作没有先后保证](https://docs.vulkan.org/spec/latest/chapters/synchronization.html#synchronization-signal-operation-order)。因此另用提交 fence 覆盖整批信号，尤其是呈现未入队时无人等待的 render-finished。只在提交接受后观察它。每笔在途记录标明原生对象与所属代，槽复用额外受该槽呈现 fence 约束。

**正常交接。** 按[架构 10.3](../../../../Docs/Architecture.md#present)提前登记本图像的一次 wait/signal。T02 由宿主自有的最小命令缓冲完整清色，使用 T01 单队列提交和同步 2 barrier。首次使用允许显式丢弃旧内容，从 UNDEFINED 转 TRANSFER_DST_OPTIMAL，覆盖全部像素后由传输写转 PRESENT_SRC_KHR。等待阶段覆盖首次布局转换及清除，首版保守使用 ALL_COMMANDS。不得把“已取得”当作已有有效颜色。用现有 vkQueueSubmit 和时间线结构，二进制信号量在配套值数组中占零值位置，提交一次同时给出 render-finished 和单调的宿主完成值。只有成功接受才登记该值。

**未使用图像的取消。** 采用[架构 11.5](../../../../Docs/Architecture.md#shutdown)允许的显式释放路径。丢弃尚未提交的录制，宿主发出只等待 image-available、只发宿主时间线的空工作提交。观察该值且图像无设备访问后，按原链和 imageIndex 调用 [vkReleaseSwapchainImagesKHR 或 EXT](https://docs.vulkan.org/refpages/latest/refpages/source/vkReleaseSwapchainImagesKHR.html)。释放不替代信号消费，也不改变已知布局。此路径不发 render-finished、不调用 present、不读取旧颜色、不借用 FrameArena。选择它可以避免取消时显示空白帧。归还未成功前不清除责任。

### 5. 分开证明提交、呈现和退休

使用一次单链 [vkQueuePresentKHR](https://docs.vulkan.org/refpages/latest/refpages/source/vkQueuePresentKHR.html)，等待本次 render-finished 并登记匹配的 [呈现 fence](https://docs.vulkan.org/refpages/latest/refpages/source/VkSwapchainPresentFenceInfoKHR.html)。记录是否实际调用、单调 CPU 秒区间、原生结果、所用代和提交值。应用可以安全释放相关引用与画面已经显示是不同事实。

| 观察 | 允许的动作 |
|---|---|
| 提交成功且时间线达到本次值 | 可确认该批命令执行与 acquire 等待，结合 acquire fence 保护取得对象。不能单凭它重用 present 等待信号量或销毁链 |
| 呈现 SUCCESS / SUBOPTIMAL | 交还取得，两者都保留呈现 fence，后者另排重建。即使 CPU 已返回，未观察到 fence 的信号量仍不可重用 |
| 呈现 OUT_OF_DATE / SURFACE_LOST | 按已入队保留等待和 fence，前者排重建，后者停止并收拢。保留已接受的提交，不能再次等待相同二进制信号量或重复释放图像 |
| 明确未入队的呈现内存错误 | 没有对应的呈现 fence 信号可等。停止新工作，等待此前已接受的设备工作，安全归还仍持有的图像，销毁未被消耗的信号量，不作为空闲信号量复用 |
| 对应呈现 fence 已发信号 | 该次呈现引用达到安全释放条件。整代仍须全部呈现记录、GPU 访问、取得及取消义务都已收拢，才可销毁链 |

槽数有界，首版每槽同时等待其设备与呈现条件，代价是可能更早返回 Retry。未来如果拆开池，须保持同一证据强度。不要根据计时、帧号、下一个槽、等待空闲或验证层没有报告错误来推断完成。

### 6. 失败和关闭只有一个所有者

[固定上游队列](../../../../ThirdParty/nvrhi/src/vulkan/vulkan-queue.cpp)和[队列分析](../../../../Docs/Reference/NVRHI/ExecutionAndLifetime.md#n9)用于核对提交边界。此处仅保留宿主必要提交。显式检查 [vkQueueSubmit 结果](https://docs.vulkan.org/refpages/latest/refpages/source/vkQueueSubmit.html)，预留的下一值不是票据。若内存错误使等待提交未入队，不等该值。可用设备上先用 acquire fence 确认原生信号完成，确保没有在途访问，受控归还图像并销毁未消费的信号量。此为失败退出专用路径，不作为正常取消或复用。归还、查询或等待的失败不能被覆写为完成。结果不明则隔离相关对象并报告未完成，禁止推定可安全复用。

停止入口锁住新取得，按阶段结束活动工作，轮询或有限等待有效证据。超时返回待收拢并保留所有者、回调、设备与窗口，允许继续关闭。明确 DEVICE_LOST 时沿既有 Fatal 通道锁存设备失效，停止正常提交与等待，只做允许的失效清理。仅出现 Fatal、验证错误或 surface 丢失不足以证明设备丢失。关闭严格依赖子对象先于父对象，解绑输入回调后再毁窗口，保留 GLFW 分发直到最后一个 Vulkan 调用。

- 关闭接管有效提交时，将本次实际呈现的窗口和代、取得号、图像、提交值、原生结果和 CPU 秒数保存为一份自持回执。重试只观察剩余责任，停止后仍能从同一宿主读取。
- 若显式归还因 surface 丢失而失败，保留未归还事实，不再重试该操作或复用该槽。确认该图像的使用已结束后，继续收拢同代的其他图像和呈现引用，最后按[交换链销毁条件](https://docs.vulkan.org/refpages/latest/refpages/source/vkDestroySwapchainKHR.html)整代销毁。
- 即使在关闭途中才发生[设备失效](https://docs.vulkan.org/spec/latest/chapters/devsandqueues.html#devsandqueues-lost-device)，也按各槽的取得、提交及呈现责任检查原生销毁条件。仅以该次等待覆盖的对象解释 SUCCESS 或 DEVICE_LOST，超时仍保留对象。提交调用本身失效且没有可靠票据时，退出专用的队列等待只收拢可能在途的命令，不能替代呈现 fence。此路径不等待失败时间线编号，不推进正常完成值。

```text
停止新取得 → 处理活动取得及在途工作 → 解除图像借用和同步引用
→ 命令及交换链子对象 → 交换链 → 设备与 surface → 实例
→ 卸载窗口回调并销毁窗口 → 终止 GLFW、恢复进程回调与独占权
```

队列和交换链图像是借用句柄，不单独销毁。初始化失败按已取得的所有权子集反序执行。旧宿主重复 Shutdown 不触碰新宿主。保持现有显式关闭与析构约束，不能在析构时丢掉未完成责任。

## Risks / Trade-offs

- **只有部分设备支持可证明的呈现退休。** → T01 的名字枚举只作线索。实测实例依赖、设备特性、实际启用、呈现 fence 和归还入口。缺条件的设备列为受限，至少一台合格实机走完正例才通过。
- **窗口事件与驱动结果不同步。** → 用可见窗口验证改变尺寸、最小化和恢复。按调用结果判定是否持有图像及同步义务，不要求特定窗口动作必然产生某个 VkResult。缺失分支以开发目录的受控分发验证，不伪造驱动已取得或已提交的事实。
- **取消与关闭发生在很窄的失败区间。** → 取得前先备好收拢所需存储，取得后先登记责任。用延迟呈现证据、提交未接受和失败退出分别核对资源销毁序列。
- **临时队列接入被长期复制。** → 当前仅宿主最小清色和取消需要的状态。T03 引入借用图像包装，T05 统一提交与完成来源，T06 由真实列表替换清色工作并绑定一次 wait/signal。保留 Platform 的呈现所有权，不再平行提交一次模拟渲染。

## Migration Plan

按[提案](proposal.md)只在显式原生入口启用。开发消费者直接链接正式目标，留在 `build/d18-t02/`。现有窗口与产品回归通过后交独立审查。如果需要回退，在停止并收拢已创建宿主后撤回新增的私有接入、窗口额外需求及其说明，保留 T01 基础请求与原 OpenGL 工厂，无场景或配置迁移。
