# Code Review

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查本次 change 及直接消费者。仅按交接清单核对必要的构建输入、产物身份和验证回执。勿遍历整个 `build/` 或把生成物当作产品源码审查。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | **2026-12-13 · B3 独立复核通过，CR-001–006 全部关闭。** 已签收 D18-T03 的代码和注释，待维护者调度 A 执行第 7 组收尾。[签收证据](#b3-evidence) |
| 模式 / 关联范围 | [D18-T03 · 迁移 Vulkan 资源与视图](../../../../Docs/Developments/D18-Vulkan.md#d18-t03) · [migrate-vulkan-resources-and-views](proposal.md) · [规格增量](specs/vulkan-device-resources/spec.md) · [设计](design.md) |
| Agent-A / Agent-B 会话 | A1 实施，B1 首审，A2 整改，B2 复核，A3 沿 CR-006 追加整改，B3 由原审查会话独立签收 |
| 签收版本 | `v2.0` 基准 `399964dc80b62d07c4f1e194d36bcaf49f4640e2`，无暂存。未暂存与新增输入见 [A3 清单](../../../../build/d18-t03/a3/handoff.json)，SHA-256 为 `131dccd00a576719c6726bbdd7f844ebdc629f3e649341bc21dfc07d86876cd0`。另含 B3 在 ValidationBackend.hpp 的声明注释及两份审查记录，见 [B3 签收清单](../../../../build/d18-t03/b3/signed-intake.json) |
| A 建议的审查档位 | [X 档](../../../../Docs/Developments/AgentModels.md#review-tier)，GPT-6.3 Astra / `max`。主机缓存维护须联合核对真实内存类型、分配尾部和失败顺序。窗口重建与失效退出须同时证明跨线程最后释放、GPU 和呈现退休 |
| B 实际审查配置 | B1 首审、B2 和 B3 复核的实际档位、模型及推理级别均待维护者确认 |
| 审查覆盖 / 排除项 | RHI/Vulkan.hpp、RHI/Vulkan、Platform 的 Vulkan 宿主与共用状态、来源及构建说明。沿 Common/Validation、图附件、材质及 UI 的实际消费者核对范围、设备归属、视图解释、初态和借用。T04 绑定、T05 命令与 GPU 可见性、T06 产品接入留后续 |
| 检查入口、结果与限制 | [B3 独立重放](#b3-evidence) · [A3 自检](#a3-evidence) · [B2 复核](#b2-evidence) · [A2 自检](#a2-evidence) · [B1 首审](#b1-evidence)。B3 两配置共 8 次实跑，使用真实资源与受控故障 |

## 问题与整改

各项原始位置与问题对应 B1 补注释后的文件。保留 A2、A3 的自检与 B2 退回原因。CR-001–005 由 B2 确认，CR-006 由 B3 确认。各轮行号以当轮源码为准。

### CR-001 [P1] 窗口提交失败已停止宿主，借出的设备仍能创建资源

- **位置**　[VulkanPresentation.cpp](../../../../Platform/VulkanPresentation.cpp) 的 `RunPresentation`、`SubmitWindow` 第 280–293、435–442 行，[HostOperation.hpp](../../../../Platform/HostOperation.hpp) 第 96–111 行，[VulkanDeviceHost.cpp](../../../../Platform/VulkanDeviceHost.cpp) 第 65–76、502–507 行及 [Device.cpp](../../../../RHI/Vulkan/Device.cpp) 的 `Ready`。
- **依据**　[窗口主规格](../../../specs/vulkan-window-presentation/spec.md) 的 “Stop a usable device after submission or surface failure” 要求终止故障后停止新工作，仍按可用设备履行原有责任。[设计第 1、6 节](design.md)沿用该协议。
- **问题**　真实取得并借出设备、创建附件后，受控令清色提交返回 `VK_ERROR_OUT_OF_DEVICE_MEMORY`。宿主撤销 active、关闭 ready，提交值为 0。只有设备丢失或进入 Shutdown 才调用 `StopResources`，期间同一设备仍能新建 128 字节缓冲。[Debug](../../../../build/d18-t03/b1/Debug-memory.log) 和 [Release](../../../../build/d18-t03/b1/Release-memory.log) 均为 `ready=0 lost=0 fatal=0 postFailureCreate=1`。失效对照则拒绝创建。
- **整改与验证要求**　宿主因该类终止故障停止时，同步关闭已借设备的新工作入口，保留解除映射、引用释放和窗口正常收拢，不能误置 lost 或 Fatal。复测 `ReviewHost memory`，要求失败后、首次 Shutdown 前创建即被拒，未接受编号不推进，保留附件时可重试，归还后关闭。对照 `lost` 和可恢复的错误凭据拒绝，后者须保留合法取得及设备的使用资格。
- [x] A 已整改并自检
- A 修正与证据　在宿主确认终止故障并撤销 ready 时通知 Vulkan 停止新工作，保留可恢复拒绝。已有映射仍能解除，只有确认 DEVICE_LOST 才锁存失效并跳过缓存维护。[Debug 内存错误](../../../../build/d18-t03/a2/Debug-ReviewHost-memory.log)与 [Release 内存错误](../../../../build/d18-t03/a2/Release-ReviewHost-memory.log)均得到 `ready=0 lost=0 fatal=0 postFailureCreate=0`。失效对照为 `lost=1 fatal=1`，两者提交值均为零。[附加检查](../../../../build/d18-t03/a2/Debug-HostChecks-memory.log)确认旧凭据拒绝仍保有合法取得、正常设备仍能解除写映射、保留附件时关闭可重试。
- [x] B 已复核通过
- **B2 复核与证据**　[共用操作出口](../../../../Platform/HostOperation.hpp)在终止故障时同步通知已借设备，错误凭据不走该分支。[Debug](../../../../build/d18-t03/b2/Debug-ReviewHost-memory.log) 和 [Release](../../../../build/d18-t03/b2/Release-ReviewHost-memory.log) 均在首次关闭前得到 `ready=0 lost=0 fatal=0 postFailureCreate=0`。失效对照为 `lost=1 fatal=1`。两者均只尝试提交一次，未推进提交值或完成值。另核对解除映射、工作线程归还附件与重试关闭，停止和失效注释已同步。

### CR-002 [P1] MSVC Debug 的纹理包装分配失败可直接终止进程

- **位置**　[Texture.hpp](../../../../RHI/Vulkan/Texture.hpp) 第 88 行 `m_Views`，[Texture.cpp](../../../../RHI/Vulkan/Texture.cpp) 第 35–39、67–76、230 行的 `TextureImpl`、`BorrowWindowImage` 和 `CreateTexture`。
- **依据**　[资源规格](specs/vulkan-device-resources/spec.md)要求失败不发布半成品，窗口取得仍由宿主收回。[设计第 1、2 节](design.md)要求保留普通 CPU 异常边界。当前工具链的同类处理见 [StateTracking.hpp](../../../../RHI/Common/StateTracking.hpp)。
- **问题**　MSVC Debug 的空 vector 和 string 默认构造在 `noexcept` 中分配迭代器代理。普通纹理复制名称时[第 2 次分配失败](../../../../build/d18-t03/b1/alloc-2.log)能报告 -1 并返回空，随后 `m_Views` 的[第 3 次分配失败](../../../../build/d18-t03/b1/alloc-3.log)进入 terminate，尚未调用 vkCreateImage。实际窗口已取得图像且已备好设备和索引表时，`TextureDesc desc` 默认构造名称的[第一次分配失败](../../../../build/d18-t03/b1/borrow-1.log)同样终止。外层 catch 无法取得错误，窗口也无法进入正常关闭接管。
- **整改与验证要求**　让视图表和借入描述的初始化采用可传播分配失败的构造方式，沿既有入口报告首错。分别复测普通创建和活动取得的首次借用，校验空结果或 HostError、原生创建次数、引用与额度未泄漏。窗口应保留活动取得，由 Shutdown 接管一次并最终关闭。保留正常创建对照。
- [x] A 已整改并自检
- A 修正与证据　视图表改用数量构造，借入描述以文本直接构造名称。[普通纹理第 3 次分配](../../../../build/d18-t03/a2/Debug-Review-3.log)现返回空并报告 -1，未发起原生创建。[引用与额度](../../../../build/d18-t03/a2/Debug-Coverage-3.log)未泄漏。[首次借入](../../../../build/d18-t03/a2/Debug-HostChecks-borrow-1.log)收到带原生错误的 HostError，取得仍有效，关闭只执行一次取消。正常对照及首审原程序的其它分配点见 [A2 证据](#a2-evidence)。
- [x] B 已复核通过
- **B2 复核与证据**　[视图表数量构造和窗口名称直接构造](../../../../RHI/Vulkan/Texture.cpp)已避开原先的默认构造路径。Debug [普通纹理第 3 次分配失败](../../../../build/d18-t03/b2/Debug-Review-3.log)返回空并报 -1，原生图像创建为 0。借用时[第 1 次](../../../../build/d18-t03/b2/Debug-ReviewHost-borrow-1.log)和[第 4 次](../../../../build/d18-t03/b2/Debug-ReviewHost-borrow-4.log)分配失败均返回错误并保留 active，随后可关闭。复用 A2 的引用、额度及取消次数断言，未再触发 terminate。

### CR-003 [P1] 销毁交换链时重新分配空表，内存不足会中断退出

- **位置**　[VulkanHostInternal.hpp](../../../../Platform/VulkanHostInternal.hpp) 第 63–71 行 `WindowChain`，[VulkanSwapchain.cpp](../../../../Platform/VulkanSwapchain.cpp) 第 180–217 行 `DestroyChain`。
- **依据**　[窗口主规格](../../../specs/vulkan-window-presentation/spec.md)要求部分创建可回滚、重建和关闭按序释放一次。[设计第 6 节](design.md)要求新增的窗口借用表也服从这条退出路径。
- **问题**　`DestroyChain` 已经销毁子对象与交换链，随后用 `chain = {}` 构造临时空链。在 MSVC Debug 下，原 images 和本轮新增 targets 各需一个 16 字节代理。在没有任何原生句柄的[空链对照](../../../../build/d18-t03/b1/empty-99.log)仍实测两次分配，仅让[新增表的第 2 次分配失败](../../../../build/d18-t03/b1/empty-2.log)即进入 terminate。清理路径可能在销毁旧链后中断，无法继续释放设备或返回原始错误。
- **整改与验证要求**　使本代销毁与状态复位不依赖新的分配，清空两张表、槽、池、句柄和重建标记，保持代号及跨代时间线语义。核对新增表初建时的异常边界。空链复测要求零分配并正常返回，再用原窗口取消、重建和关闭序列核对视图先于链释放、无重复销毁。
- [x] A 已整改并自检
- A 修正与证据　两张表初建均使用可传播分配异常的数量构造。销毁先释放纹理根引用，随后原地清空图像、槽和原生句柄并复位重建标记。[空链](../../../../build/d18-t03/a2/Debug-ReviewHost-empty-2.log)和[带记录的连续两次复位](../../../../build/d18-t03/a2/Debug-HostChecks-clear.log)均为零分配，保留代号和时间线。[初建第二张表](../../../../build/d18-t03/a2/Debug-HostChecks-ctor-2.log)异常可捕获，[按图像扩表失败](../../../../build/d18-t03/a2/Debug-HostChecks-table-1.log)由关闭接管一次。实机窗口两配置销毁视图 3 次、链 2 次、单独销毁交换链图像 0 次。
- [x] B 已复核通过
- **B2 复核与证据**　[WindowChain](../../../../Platform/VulkanHostInternal.hpp) 初建第二张表的[分配异常可捕获](../../../../build/d18-t03/b2/Debug-HostChecks-ctor-2.log)，[扩表失败](../../../../build/d18-t03/b2/Debug-HostChecks-table-1.log)保留取得并由关闭取消一次。[空链](../../../../build/d18-t03/b2/Debug-ReviewHost-empty-2.log)和[连续两次复位](../../../../build/d18-t03/b2/Debug-HostChecks-clear.log)均为零分配，保留代号与时间线。重放[真实窗口序列](../../../../build/d18-t03/b2/Debug-Window.log)确认 3 个视图先于各自的链释放、2 次销毁整链、0 次单独销毁图像。初始化及复位说明与实现一致。

### CR-004 [P2] volatile 常量范围检查放行了对齐的半段

- **位置**　[Buffer.cpp](../../../../RHI/Vulkan/Buffer.cpp) 第 68–97 行 `BufferImpl::ViewRange`，[Capabilities.cpp](../../../../RHI/Vulkan/Capabilities.cpp) 第 224–256 行 `CheckBuffer`。
- **依据**　[规格的缓冲角色与逻辑范围](specs/vulkan-device-resources/spec.md)和[设计第 3 节](design.md)要求范围判定符合公共约束。[ValidationDevice.cpp](../../../../RHI/Validation/ValidationDevice.cpp) 第 2908–2915 行明确禁止部分绑定 volatile 常量。
- **问题**　512 字节、3 版的常量缓冲以 `VolatileConstantBuffer` 请求范围。整段和零长度哨兵均成功，但 `{0,256}` 和 `{256,~0ull}` 也成功。当前逻辑将两类常量都按普通 256 字节子区间判定。[两配置复现](#b1-evidence)检查的是直接及包装入口创建的缓冲所用的后端范围函数，尚未调用 BindingSet。
- **整改与验证要求**　在展开哨兵并核对逻辑容量后，volatile 只接受覆盖完整逻辑描述的一版。复测上述两种半段、整段显式长度和从零开始的剩余长度，保持普通常量合法子区间及 259 字节非对齐整版可用。
- [x] A 已整改并自检
- A 修正与证据　在 CheckBuffer 已确认非空且不越界后，volatile 只接受长度等于逻辑容量的范围。ViewRange 继续负责展开两个剩余长度哨兵。[Debug](../../../../build/d18-t03/a2/Debug-Review.log)、[Release](../../../../build/d18-t03/a2/Release-Review.log) 的直接与包装设备均为 `full=1 explicitFull=1 half=0 tail=0`。另核对 259 字节整版和普通常量的合法 256 字节半段。
- [x] B 已复核通过
- **B2 复核与证据**　[CheckBuffer](../../../../RHI/Vulkan/Capabilities.cpp)先拒绝空区间与越界，再要求 volatile 长度等于逻辑容量，此时偏移只能为零。[Debug](../../../../build/d18-t03/b2/Debug-Review.log) 与 [Release](../../../../build/d18-t03/b2/Release-Review.log) 两类设备入口创建的缓冲均为 `full=1 explicitFull=1 half=0 tail=0`。[补充对照](../../../../build/d18-t03/b2/Debug-Coverage.log)确认两种哨兵、259 字节整版和普通常量 256 字节半段可用。声明已说明单版范围。

### CR-005 [P2] 采样用的默认通道映射使深度附件和存储视图被误拒

- **位置**　[Texture.cpp](../../../../RHI/Vulkan/Texture.cpp) 第 280–290、358–386 行 `ResolveView` 与 `GetNativeView`，对照 [Framebuffer.cpp](../../../../RHI/Vulkan/Framebuffer.cpp) 第 65–67 行。
- **依据**　[公共 TextureDesc 和 GetNativeView](../../../../RHI/RHI.hpp) 第 597–601、877–883 行将默认分量映射用于 SRV。[设计第 4 节](design.md)要求附件及 storage 使用恒等映射。
- **问题**　D32 纹理允许采样和深度附件，默认将 G 映射到 R。采样视图正确，显式只读深度且省略映射时，入口仍继承 SRV 默认值，随后按非采样用途拒绝，原生创建次数为 0。传入显式恒等映射或创建只读 Framebuffer 都成功。仅 storage 的 RGBA8 纹理带 R 取 B 的默认值也复现。见 [Debug](../../../../build/d18-t03/b1/debug.log) 与 [Release](../../../../build/d18-t03/b1/release.log)。
- **整改与验证要求**　先确定用途，再解析分量。仅采样继承默认值或使用合法覆盖，非采样视图未传映射时使用恒等。复测同一纹理两类视图的原生 usage、分量和缓存复用，确认无非法非恒等映射下发，保留缺少用途和错误 aspect 的拒绝。
- [x] A 已整改并自检
- A 修正与证据　先确定用途，再选择缺省映射。只有采样继承 SRV 分量，显式非恒等附件或存储覆盖仍被拒绝。[Debug](../../../../build/d18-t03/a2/Debug-Coverage.log)与 [Release](../../../../build/d18-t03/a2/Release-Coverage.log)在原生创建点核对 usage 与分量、缓存键和创建次数。D32 采样与深度视图区分，省略和显式恒等的附件或存储复用同一视图。缺用途、错误 aspect 和非法覆盖未下发。
- [x] B 已复核通过
- **B2 复核与证据**　[GetNativeView](../../../../RHI/Vulkan/Texture.cpp) 先选用途再取默认分量。两配置均恢复只读深度和 storage 视图。[原生参数与缓存断言](../../../../build/d18-t03/b2/Debug-Coverage.log)确认 D32 采样仍保留重排，附件和存储的默认与显式恒等请求复用，非法覆盖及缺用途请求不增加原生调用。错误 aspect 对照也在创建视图前拒绝。接口与实现说明一致。

### CR-006 [P2] 格式能力预检把原生查询故障报告成格式不支持

- **位置**　[Device.cpp](../../../../RHI/Vulkan/Device.cpp) 第 167–218 行 `QueryFormatSupport` 的 `supports`，对照 [Capabilities.cpp](../../../../RHI/Vulkan/Capabilities.cpp) 第 211–216 行及 [ValidationDevice.cpp](../../../../RHI/Validation/ValidationDevice.cpp) 第 133–152、781–792 行。
- **依据**　[设备主规格](../../../specs/vulkan-device-profile/spec.md)要求区分查询失败和组合不受支持，[资源规格](specs/vulkan-device-resources/spec.md)要求保留首错及已知原生结果。Khronos 列出的 [vkGetPhysicalDeviceImageFormatProperties2 返回码](https://docs.vulkan.org/refpages/latest/refpages/source/vkGetPhysicalDeviceImageFormatProperties2.html)包括格式不支持和内存错误。
- **问题**　先确认 RGBA8 采样纹理可创建，再只让含 SAMPLED 的组合查询返回 `VK_ERROR_OUT_OF_HOST_MEMORY`。`InspectImage` 保存了函数名与 -1，`supports` 却只取成功与否。公开查询没有诊断，直接创建能报告操作和 -1，包装创建只剩 `Unsupported: underlying format query lacks requested texture usage`。两者都没有调用 vkCreateImage。见[查询与创建对照](#b1-evidence)。
- **整改与验证要求**　区分预期的能力不足和原生查询故障。后者在直接查询与包装创建中都应能定位首次失败操作和 VkResult，避免后续泛化错误掩盖原因。复测受控 -1 与正常格式不支持，保留独立可用的用途，正常探查可选用途不应产生虚假的设备故障。
- [x] A 已整改并自检
- A 修正与证据　公开查询保留独立能力并只报告首个原生故障。Validation 继续校验公共描述，Vulkan 创建按实际组合做原生预检，避免二维汇总位掩盖首错。[B1 原程序](../../../../build/d18-t03/a2/Release-Review.log)直连及包装查询均为 `mask=1640 diagnostics=1`，创建拒绝保留 `vkGetPhysicalDeviceImageFormatProperties2 (VkResult -1)`，未调用 vkCreateImage。[多用途对照](../../../../build/d18-t03/a2/Debug-Coverage.log)两次查询故障只报告一次，-11 正常探查零诊断，明确申请不支持的组合时保留 -11。无关的纯附件请求仍可创建。
- [x] B 已复核通过
- **B2 复核与证据**　**部分修复，继续整改。** 原 `QueryFormatSupport`、`CreateTexture` 反例已通过。两配置直接和包装创建都只报一次原生 -1，未创建图像。正常探查 -11 不报错，实际申请不支持的组合时保留 -11。问题仍出现在 [ValidationDevice.cpp](../../../../RHI/Validation/ValidationDevice.cpp) 的 `CreateFramebuffer` 第 1480、1489 行调用 `CheckViewFormat` 第 367–370 行时。它仍向 [QueryFormatSupport](../../../../RHI/Vulkan/Device.cpp) 请求所有用途，且会在缺少目标位时追加通用拒因。
- **B2 反例**　先在真实设备上创建仅供颜色附件和传输的 RGBA8_UNORM 纹理，随后只对指定用途的格式查询返回 -1。[Debug](../../../../build/d18-t03/b2/Debug-Attachments.log) 与 [Release](../../../../build/d18-t03/b2/Release-Attachments.log) 一致。只让采样查询失败，包装入口仍创建了一个附件视图并返回成功，却多发一次 Error。只让颜色查询失败，包装入口先报原生 -1，再报 `Unsupported: underlying format query lacks requested view usage`，导致最后一条诊断错误。相同纹理的直接入口两次都无需重查，均成功且零错误。错误回调会推进[宿主失败计数](../../../../Platform/RhiDeviceHost.cpp)，有效句柄与诊断彼此矛盾。
- **下一次整改与验证**　保留公共范围、格式解释、角色与附件组合校验。让 Vulkan 已创建的纹理按实际附件用途核验，避免无关的二维能力探查。复测 [Attachments.cpp](../../../../build/d18-t03/b2/Attachments.cpp) 的无故障、采样故障与颜色故障三组。未用的采样能力不应产生诊断。已有证据足够时应正常创建且零错误，确需查询且查询失败时只报一次真实操作及返回码，不能补报 Unsupported。核对深度附件共用入口、错误 aspect、合法重试和原始 CR-006 对照。A2 自检记录保留，后续请另记新候选证据。

- **A3 追加整改与自检**　已沿原编号修正 [CheckViewFormat](../../../../RHI/Validation/ValidationDevice.cpp)。公共层先核对视图格式及其与存储的兼容性。仅 Vulkan 颜色和深度附件不再查询二维能力汇总，由后端核对所属设备、实际图像用途、aspect 和子资源，格式重解释另查目标格式的附件能力。公共范围、角色、尺寸、层数与样本组合检查仍保留。
- **A3 复测**　[B2 原程序 Debug](../../../../build/d18-t03/a3/Debug-Attachments.log) 和 [Release](../../../../build/d18-t03/a3/Release-Attachments.log) 的无故障、采样故障、颜色故障三组中，直接与包装入口均为 `denied=0 errorCount=0 success=1 nativeViews=1`。错误 aspect 被拒后可重试。另以实际深度和混合附件核对原生失败只报一次，见 [A3 证据](#a3-evidence)。A 自检完成，待 B 复核此增量。
- **B3 复核与证据**　**通过。** [CheckViewFormat](../../../../RHI/Validation/ValidationDevice.cpp) 第 343–381 行先检查格式解释，仅 Vulkan 颜色和深度附件跳过二维汇总查询。第 1488、1497 行的附件仍经公共范围和组合检查，再由 [AttachmentSet::Add](../../../../RHI/Vulkan/Framebuffer.cpp) 核对设备、角色、实际分量、层级和重叠。[ResolveView](../../../../RHI/Vulkan/Texture.cpp) 核对真实 usage，改用另一编码时另查目标格式的附件能力。第 2668 行的绑定用途不命中新分支。两配置下原反例均无额外诊断，真实视图创建入口的受控失败只报一次原生首错，合法重试成功。[重放明细](#b3-evidence)

## B 的注释覆盖

B1 通读并补注释共 23 份第一方文件。B2 核对 A2 的 16 个变更路径，在其中 7 份文件补充或修正注释。B3 核对附件预检的全部调用点，补齐共用声明的职责边界。保留上游许可、已有职责说明和简单转发的组说明。下表 RHI 内部文件相对 [RHI/Vulkan](../../../../RHI/Vulkan/)，宿主文件相对 [Platform](../../../../Platform/)。

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| [RHI/Vulkan.hpp](../../../../RHI/Vulkan.hpp)、Profile.cpp、Dispatch.hpp、Capabilities.cpp、CMakeLists.txt | 设备准入、入口解析、能力检查和静态目标 | 创建记录能核对的身份、原生借用期限及公共依赖 | 拆除查询链、分别保存两种上限、组合 mutable 与 cube 标志 | 已核对单版容量合同 |
| Device.hpp/.cpp、Unsupported.cpp | 直接设备、回调和当前可消费的操作 | 普通停止、设备丢失、成对解除与输出保护 | 先核实身份再装配分发，区分用途缺项和原生查询故障 | 已核对 CR-006 的首错与包装路径 |
| Memory.hpp/.cpp、Buffer.hpp/.cpp | 自有分配、角色和主机访问 | 需求、逻辑容量、版本步长和指针借用 | 绑定回滚、按原子维护、失效后解除映射与封锁存储 | 已核对 CR-001、004 |
| Texture.hpp/.cpp、Window.hpp | 自有图像、借入图像和公开视图 | 原生归属、可捕获的构造失败、缓存容量与借用寿命 | 初态和保留内容分开，按用途选择默认分量，失败撤回空槽 | 已核对 CR-002、005 |
| Sampler.cpp、Framebuffer.cpp | 采样状态、动态渲染附件与兼容信息 | 可表示边界色、单级单层、强引用与独立视图 | 整组预检后才计算尺寸与创建视图，按已创建前缀回滚 | 当前范围未见独立缺口 |
| DeviceHostInternal.hpp、[HostOperation.hpp](../../../../Platform/HostOperation.hpp)、VulkanDeviceHost.hpp/.cpp、VulkanHostInternal.hpp | 共用宿主状态、窗口取得和跨代设备根引用 | 凭据与引用的有效期、停止与失效的不同义务 | 终止故障同步停用借出设备，普通拒绝保留当前取得，GL 未安装该钩子 | 已核对 CR-001–003 |
| VulkanPresentation.cpp、VulkanSwapchain.cpp | 按代借用、取消、呈现与换代 | 图像下标独立于 CPU 槽，旧凭据和外部借用各自处理 | 保留活动取得、视图先于链释放、原地复位 | 已核对 CR-001–003 |
| [ValidationBackend.hpp](../../../../RHI/Validation/ValidationBackend.hpp)、[ValidationDevice.cpp](../../../../RHI/Validation/ValidationDevice.cpp) | 公共输入校验、策略过滤和包装委托 | 描述与范围、借用、回调、查询和输出 | 说明二维查询适用范围、Vulkan 附件格式检查的返回含义、原始子资源与实际用途的核验方 | 已核对 CR-006，声明与实现一致 |

<a id="b1-evidence"></a>
## B1 证据与复测

**输入核对**　A1 的 24 个 RHI/Platform 路径含来源说明，另有 7 个文档与规划输入、8 项本地输入、18 个二进制和 15 份回执。首审前分别留存原件及问题单、tasks 初始字节。运行 `python build/d18-t03/CheckSource.py` 核实七个固定 NVRHI 输入及 MIT 通知。已对照 [RHI 来源表](../../../../RHI/README.md#vulkan-profile)、[构建入口](../../../../Docs/Build.md#developer-build)和通用 RHI、Vulkan、Platform 三个目标的依赖方向。

**直接消费者**　按 [Common 范围与兼容信息](../../../../RHI/Common/Misc.cpp)、[主机角色](../../../../RHI/Common/Transfer.hpp)、[提交与放弃](../../../../RHI/Common/StateTracking.cpp)和 [Validation](../../../../RHI/Validation/ValidationDevice.cpp)核对直接及包装行为。沿 [GraphExecutor](../../../../Engine/Renderer/RenderGraph/GraphExecutor.cpp)、[图用途](../../../../Engine/Renderer/RenderGraph/PassResources.cpp)、[GBuffer 顺序](../../../../Engine/Renderer/Paths/Forward.hpp)、[几何页](../../../../Engine/Renderer/Materials/StaticGpu.cpp)、[灯表](../../../../Engine/Renderer/Lighting/PunctualLights.cpp)、[材质](../../../../Engine/Renderer/Materials/StaticTextures.cpp)、[环境 cube](../../../../Engine/Renderer/Lighting/EnvironmentGpu.cpp)和 [UI](../../../../Editor/ImGui/UiTextures.cpp)核对实际描述、状态边界及附件选择。

**B1 实跑**　在补注释前，用 [B1 本地工程](../../../../build/d18-t03/b1/CMakeLists.txt)复用 A1 消费者的装配与观测代码，单独编译并链接 A1 对应配置的库。Windows x64、VS 2022、MSVC 19.44、NVIDIA GeForce RTX 4080 Laptop GPU。由仓库根目录运行以下命令，分别以 Debug 和 Release 代入配置。

```powershell
cmake -S build/d18-t03/b1 -B build/d18-t03/b1/out -G "Visual Studio 17 2022" -A x64
foreach ($config in 'Debug', 'Release') {
    cmake --build build/d18-t03/b1/out --config $config --target Review ReviewHost
}
```

下表程序均位于 `build/d18-t03/b1/out/<配置>/`。无分配注入的 Debug 运行启用了 Khronos 验证层和同步检查，日志可见设备层插入，未见 VUID、验证错误、警告或同步冲突。程序普通退出只表示完成观测。整改后使用新候选的头、库和单独的输出目录重新编译，保留 B1 原件。

| 核对项 | 实际运行及结果 |
|---|---|
| CR-001 | [ReviewHost.cpp](../../../../build/d18-t03/b1/ReviewHost.cpp) 的 `ReviewHost.exe memory` 与 `ReviewHost.exe lost` 均在隐藏窗口真实取得后拦截一次队列提交。[Debug 失效](../../../../build/d18-t03/b1/Debug-lost.log)与 [Release 失效](../../../../build/d18-t03/b1/Release-lost.log)均禁止新建，内存错误对照见 CR-001。两种故障均无成功票据，首次关闭保留外部引用，工作线程释放附件后可关闭 |
| CR-002、003 | 仅 MSVC Debug，`_ITERATOR_DEBUG_LEVEL=2`。在指定调用期间让当前线程第 N 次分配抛出 bad_alloc。正常对照为 [Review.exe 99](../../../../build/d18-t03/b1/alloc-99.log)、[ReviewHost.exe borrow 99](../../../../build/d18-t03/b1/borrow-99.log)、[ReviewHost.exe empty 99](../../../../build/d18-t03/b1/empty-99.log)。将 N 分别换成 3、1、2 时均由测试程序的 terminate 处理器记录退出码 86。empty 只测无原生对象的销毁复位。整改后按实际分配点复核，序号只对应 A1 |
| CR-004–006 | [Review.cpp](../../../../build/d18-t03/b1/Review.cpp) 的 `Review.exe` 无参数运行。[Debug](../../../../build/d18-t03/b1/debug.log) 与 [Release](../../../../build/d18-t03/b1/release.log) 均见 `half=1 tail=1`、`readonly-default=0`、`storage default=0`、`query oom mask=1640 diagnostics=0`。范围和视图使用真实资源，查询错误由受控分发返回 |

**复用与限制**　核对 [A1 主机访问、窗口及产品回执](tasks.md#a1-checks)，未重复整套产品构建和 OpenGL 轮询。Intel 和 NVIDIA 的真实 133 字节读写均使用 coherent 内存。非 coherent 的 MPFU、MIPU、刷新或失效失败和原子尾部仅有受控或算术证据。未验证真实设备丢失、GPU copy/readback、像素绘制、编辑器 Vulkan 接入或性能。

**注释与清单**　[B1 清单](../../../../build/d18-t03/b1/b1-review.json) SHA-256 为 `83a2e5d0e5f884c40acbc94973cebca641f279614d945617a75c94a7f06e28a7`。A 开始整改前可运行 `python build/d18-t03/b1/Verify.py`。已核实 23 份源码与构建文件仅变更注释，非注释行、宏续行、指令、许可和 CMake 命令一致。原生复现对应 A1。问题单和 tasks 为独立回填记录。

<a id="a2-evidence"></a>
## A2 整改与自检证据

- 整改前已核对 [A1 清单](../../../../build/d18-t03/handoff.json) `22bd8fcc49850de91ea16f54bd4e90c954ff7b28bf6194b9cbb88a513763fd62` 和 [B1 清单](../../../../build/d18-t03/b1/b1-review.json) `83a2e5d0e5f884c40acbc94973cebca641f279614d945617a75c94a7f06e28a7`。B1 的 Verify.py 只适用于整改前。A2 保留[整改前输入](../../../../build/d18-t03/a2/before/)，实际变化见清单中 `changed_after_B1`。除原有文件，需复核 [HostOperation.hpp](../../../../Platform/HostOperation.hpp) 与 [ValidationDevice.cpp](../../../../RHI/Validation/ValidationDevice.cpp) 两处共用路径。
- [A2 临时工程](../../../../build/d18-t03/a2/CMakeLists.txt)重新编译正式模块、原有 Public/Resources/Window 和未经修改的 B1 Review/ReviewHost。[Coverage](../../../../build/d18-t03/a2/Coverage.cpp) 与 [HostChecks](../../../../build/d18-t03/a2/HostChecks.cpp) 补足原程序只输出观察值、未断言的范围和退出条件。两种配置的[运行脚本](../../../../build/d18-t03/a2/RunChecks.ps1)对应清单内的 35 份运行日志。重新检查须使用独立目录，保留当前清单与回执。
- 两配置 [Debug 窗口](../../../../build/d18-t03/a2/Debug-Window.log)、[Release 窗口](../../../../build/d18-t03/a2/Release-Window.log)、[Debug 资源](../../../../build/d18-t03/a2/Debug-Resources.log)和 [Release 资源](../../../../build/d18-t03/a2/Release-Resources.log)均通过。共享入口另测 OpenGL 隐藏宿主、纹理与三次轮询。保留 A1 的完整产品回执，A2 未重跑完整编辑器。设备丢失、分配或查询失败和非 coherent 路径均为受控对照。详见 [A2 记录](tasks.md#a2-checks)。

<a id="b2-evidence"></a>
## B2 独立复核与复测

**候选**　A2 清单中的 26 个 RHI/Platform 路径、7 个说明及规划输入、26 个二进制、39 份回执均匹配。与 [B1 原件](../../../../build/d18-t03/a2/before/)比对后，确认 A2 在原 23 份源码与构建文件基础上新增两份共用路径的修改，规格增量未变。另核实 B1 原始用例、A2 两个配置的工程源文件与链接库，以及问题单和任务记录。

**实际运行**　B2 在补注释前运行 [Replay.ps1](../../../../build/d18-t03/b2/Replay.ps1)，无参数和 `-Window` 分别启动 7 次、12 次。直接使用 A2 已重链的程序，输出另存至 B2。下列故障均在临时消费者内注入。

| 范围 | 证据与结论 |
|---|---|
| NVIDIA 隐藏窗口 | [Debug 内存错误](../../../../build/d18-t03/b2/Debug-HostChecks-memory.log)、[Release 内存错误](../../../../build/d18-t03/b2/Release-HostChecks-memory.log)、[Debug 丢失](../../../../build/d18-t03/b2/Debug-ReviewHost-lost.log)、[Release 丢失](../../../../build/d18-t03/b2/Release-ReviewHost-lost.log)。先拒绝错误凭据仍可使用原设备，终止故障后不再接受新工作。真实窗口取消、重建与关闭的顺序见 CR-003 |
| 原反例 | 重放两配置的 Review、ReviewHost 及 Debug 分配故障，观察原来触发退出码 86 的三个位置均可返回。另在 Intel 复测 [Coverage](../../../../build/d18-t03/b2/Debug-Coverage.log)，核对普通常量、volatile、视图用途、恒等缓存及 -1 与 -11 的不同语义 |
| B2 新对照 | [临时工程](../../../../build/d18-t03/b2/CMakeLists.txt)仅链接 A2 对应配置的库。在 Intel 101.6129 上分别运行 [Debug](../../../../build/d18-t03/b2/Debug-Attachments.log) 和 [Release](../../../../build/d18-t03/b2/Release-Attachments.log)。真实纹理的直接与包装路径见 CR-006。专用写映射在受控非 coherent 条件下，普通停机后为 FU，即先刷新再解除。设备丢失后再次普通停止仍为 U，仅解除并封锁存储 |

**复测入口**　从仓库根配置 `cmake -S build/d18-t03/b2 -B build/d18-t03/b2/out -G "Visual Studio 17 2022" -A x64`，分别以 Debug、Release 运行 `cmake --build build/d18-t03/b2/out --config <配置> --target Attachments`，再执行 `build/d18-t03/b2/out/<配置>/Attachments.exe`。退出 0 表示观察完成，须核对每组返回值、诊断数和实际创建次数。后续复测要在独立目录指向新候选的库，保留 B2 原件及回执。Debug 非分配注入的 Vulkan 检查已见 Khronos 验证层插入，开启同步检查，未见 VUID 或同步冲突。

**复用及限制**　核对并复用 A2 的双设备 133 字节主机读写、正常创建与引用额度、两配置 OpenGL 隐藏宿主及 Release 窗口序列。没有重跑完整编辑器。未覆盖真实非 coherent 硬件、真实设备丢失、GPU 复制读回和整帧绘制。

**版本留存**　[B2 清单](../../../../build/d18-t03/b2/b2-review.json) SHA-256 为 `4bdc97c56a697ed401560601dcffe80d54ea7058e89d05373195afd8021fdd1f`。下一轮修改前运行 `python build/d18-t03/b2/Verify.py`，另核对问题单与 tasks。7 份源码仅改注释，非注释行、指令和续行一致。原生回执使用 A2 行号，Validation 的诊断行号随注释移动，CR-006 已给出当前定位。

<a id="a3-evidence"></a>
## A3 整改与复测

**输入**　整改前执行 `python build/d18-t03/b2/Verify.py`，核实 A2 清单、B2 复测和 7 份注释改动。保留[整改前快照](../../../../build/d18-t03/a3/before/)。业务逻辑只修改 [ValidationDevice.cpp](../../../../RHI/Validation/ValidationDevice.cpp) 的附件预检，另同步 [RHI 说明](../../../../RHI/README.md#vulkan-resources)、[Change 设计](design.md)和开发状态。A2、B2 原始程序与回执均未改写。

**本轮实跑**　[独立工程](../../../../build/d18-t03/a3/CMakeLists.txt)链接 A3 生成的正式库。两配置各 6 次运行，均返回 0。逐项断言与原始回执由[核对脚本](../../../../build/d18-t03/a3/Verify.py)校验。复核前运行 `python build/d18-t03/a3/Verify.py`，重新编译和运行请另存输出。首次为 B2 临时程序额外启用 /W4 /WX 时，程序的全局 result 触发 C4459。最终按原 B2 消费者参数构建该程序，正式模块和新增消费者保持 /W4 /WX。

| 核对范围 | 结果 |
|---|---|
| B2 原反例 | 纯颜色附件的三组结果见 CR-006。采样和颜色查询故障均未被触发。日志中的错误来自随后故意使用错误 aspect 的请求 |
| [深度与组合检查](../../../../build/d18-t03/a3/ViewUse.cpp) | [Debug](../../../../build/d18-t03/a3/Debug-ViewUse.log) 与 [Release](../../../../build/d18-t03/a3/Release-ViewUse.log) 在 Intel、NVIDIA 上检查直接与包装入口。D32 数组只读层、混合附件均成功，未再查图像组合。错误 aspect、范围、格式、用途、尺寸和重复写入均在创建视图前拒绝。重解释目标缺少颜色附件能力时拒绝，能力恢复后成功。受控 vkCreateImageView 返回 -1 时只报一次真实操作和返回码，重试成功 |
| 原始诊断与回归 | [Review](../../../../build/d18-t03/a3/Release-Review.log) 和 [Coverage](../../../../build/d18-t03/a3/Debug-Coverage.log) 保留直接查询与纹理创建的 -1 首错，正常 -11 探查不报错。[资源组合](../../../../build/d18-t03/a3/Release-Resources.log)与 [OpenGL 隐藏宿主](../../../../build/d18-t03/a3/Debug-Host.log)检查通过，未重跑完整编辑器。Debug 的 Vulkan 程序有 Khronos 层加载记录，未见验证错误、警告或同步冲突 |

**复核边界**　[任务记录](tasks.md#a3-checks)列出复测命令与限制。B2 已确认的 CR-001–005 保持原结论。CR-006 的 B 复核框及 6.3 仍待独立会话确认。

<a id="b3-evidence"></a>
## B3 独立复核与签收

**版本核对**　补注释前两次执行 `python build/d18-t03/a3/Verify.py`，核实 A2、B2 留存材料及 A3 的 26 个 RHI/Platform 路径、7 个说明和规划输入、11 项检查输入、32 个构建产物和 17 份回执。另对照 B2 问题单与 tasks 原件。A3 只改动一处产品逻辑，位置为 ValidationDevice.cpp 的附件预检。设计、RHI 说明及两份开发记录同步更新，规格增量未变。

**独立实跑**　[B3 重放脚本](../../../../build/d18-t03/b3/Replay.py)核对工程引用的消费者源文件、ValidationDevice.obj、库和程序身份，在独立目录留存回执。使用 A3 已构建的程序，Debug、Release 各 4 次。Debug 确认插入 Khronos 验证层并开启同步检查，未见 VUID、验证警告、错误或同步冲突。下表的故障均由开发消费者控制。

| 用例 | B3 观测 |
|---|---|
| [Attachments Debug](../../../../build/d18-t03/b3/Debug-Attachments.log) · [Release](../../../../build/d18-t03/b3/Release-Attachments.log) | B2 原程序在无故障、采样查询故障、颜色查询故障三组中，直接与包装均为 `denied=0 errorCount=0 success=1 nativeViews=1`。仅后续故意传入错误 aspect 时出现一次拒绝，合法重试成功 |
| [ViewUse Debug](../../../../build/d18-t03/b3/Debug-ViewUse.log) · [Release](../../../../build/d18-t03/b3/Release-ViewUse.log) | Intel RaptorLake-S Mobile 和 NVIDIA RTX 4080 Laptop 的 D32 数组只读层、混合附件均成功，原生图像组合重查为零。错误分量、范围、格式、角色、尺寸和重复写入均在创建视图前拒绝。重解释受目标格式能力限制。注入 vkCreateImageView 返回 -1 时只有一条带返回码的原生诊断，随后可重试 |
| [Review Debug](../../../../build/d18-t03/b3/Debug-Review.log) · [Release](../../../../build/d18-t03/b3/Release-Review.log) | B1 的格式查询及创建反例继续通过。直接与包装的创建都保留原生操作名和 -1，未调用 vkCreateImage。整版常量范围及非采样视图对照仍通过 |
| [Coverage Debug](../../../../build/d18-t03/b3/Debug-Coverage.log) · [Release](../../../../build/d18-t03/b3/Release-Coverage.log) | 两个用途查询同时故障只报告首错。正常探查 -11 没有错误回调，显式申请不支持的用途才拒绝并保留返回码，独立附件仍可创建 |

**注释与证据边界**　B3 仅在 ValidationBackend.hpp 的三个声明旁补充 Doxygen，核对原件后确认非注释行、许可、宏续行和编译指令一致。上述程序对应 A3。复用 A3 两配置 Resources、OpenGL 隐藏宿主与 B2 未变的 Vulkan 窗口寿命证据。真实主机读写只覆盖 coherent 内存，非 coherent 维护及设备丢失为受控对照。未将整帧、GPU copy/readback 或完整编辑器运行计入 B3。

## 本轮验收与留存

- **代码正确性**　B3 签收通过。CR-001–006 已关闭 6/6，无新增阻塞项。结论限于 D18-T03。
- **注释可读性**　通过。职责、使用前提、原生检查与失败后状态均已核对。
- **交接**　A 在修改记录前可从仓库根运行 `python build/d18-t03/b3/Verify.py` 核对[签收输入](../../../../build/d18-t03/b3/signed-intake.json)。A3 脚本只对应补注释前的输入。请按 [7.1–7.3](tasks.md#review-loop) 保留签收原件，完成最终验证、同步和归档，成功后再重置问题单。若行为或构建输入再变，交 B 复核受影响部分。
