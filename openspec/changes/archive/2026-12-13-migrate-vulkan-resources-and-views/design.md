# Design

## Context

[D18-T03](../../../../Docs/History/Initial.md#d18-t03) 的交付边界见[提案](proposal.md)和[新增合同](specs/vulkan-device-resources/spec.md)。当前 `399964d` 的 [Vulkan.hpp](../../../../RHI/Vulkan.hpp) 公开候选、实际设备创建结果和能力检查。[Platform](../../../../Platform/VulkanHostInternal.hpp) 持有逻辑设备和窗口链，链上只有借来的图像，最小清色直接使用原生命令。[通用 Device](../../../../RHI/RHI.hpp) 已有创建、内存需求、视图与映射入口，尚无 Vulkan 实现。

两个现有行为决定了移植边界。[通用 Resolve](../../../../RHI/Common/Misc.cpp) 会取交集，[Validation](../../../../RHI/Validation/ValidationDevice.cpp) 对普通子资源允许这种语义，原生视图还需核对原始请求。[跟踪器](../../../../RHI/Common/StateTracking.cpp) 对首次保持初态的纹理从 Common 起步，[材质](../../../../Engine/Renderer/Materials/StaticGpu.hpp)和 [UI](../../../../Editor/ImGui/UiTextures.cpp) 又会跨帧保留 Common 内容。照搬上游的布局翻译会丢失未覆盖区域。

## Goals / Non-Goals

**Goals**

- 按[架构 7.2](../../../../Docs/Architecture/RHI.md#rhi-objects)让同一资源调用方可直接或经 Validation 使用实际 Vulkan 存储。保持[架构 1.3](../../../../Docs/Architecture/Runtime.md#shader-build)的类型、逻辑集合、独立纹理和采样器语义。
- 让 T04 可取得确切视图、缓冲范围和附件兼容信息，让 T05 可区分可写版本、映射方向、首次使用及保留内容，让 Platform 能解释每项借用何时结束。

**Non-Goals**

不引入堆别名、通用外部内存导入、稀疏或共享分配、新 SDK、分配器依赖或第二套上层接口。暂不交付绑定、Pipeline、命令列表、StagingTexture 传输、GPU 退休、整帧导入和产品后端选择。维持 [T02 的清色与取消协议](../../../specs/vulkan-window-presentation/spec.md)。未交付方法保留公开形状与失败语义。

## Decisions

### 1. 由原生工厂借入环境，资源通过公共 Device 交付

沿用 [T01 的创建链](../../../../RHI/Vulkan/Profile.cpp)。在 Vulkan 专属入口接收同一次创建的 Adapter、CreatedDevice 和借用的 MessageCallback，核对可验证的身份、创建组合、实际启用位并按该 VkDevice 加载资源入口。宿主保证传入的原生记录真实、完整且同源，保证 loader、实例、设备和回调活得更久。后端自持所需的稳定事实，避免借用可移动的候选数组或窗口查询临时量。设备侧离屏消费无需 surface 或 maintenance1。

实现公共 Device 的 Vulkan 派生对象，沿用 [Validation 工厂](../../../../RHI/Validation.hpp)和 [RefCountPtr](../../../../RHI/Resource.hpp)。统一校验可共用的描述规则，后端独立负责直接入口安全、原生对象类型与所属逻辑设备、组合能力和寿命。通用校验只在实际缺口处补齐，不改变 OpenGL 分支和通用区间求交。保持包装层调试名补全和普通 CPU 异常边界。返回空句柄、空指针、false 或相应失败值并由回调区分非法、未支持与原生失败。未支持的查询保护输出，未交付的引用返回方法沿用项目既有拒绝约定。遇设备丢失走 Fatal 并停止新工作，宿主沿原有失效路径收拢。

### 2. 以固定来源分解所有权

按[架构 7.1](../../../../Docs/Architecture/RHI.md#rhi)及[参考第 3、5 章](../../../../Docs/Reference/NVRHI/ResourcesAndPipelines.md#n3)，基线为 NVRHI `6b96fb03e07539f08327aea76c56d55f1de9d906`。在[既有映射表](../../../../RHI/README.md#vulkan-profile)核实实际采用路径的 SHA-256、目标、命名及差异。保留 MIT 通知，继续使用固定 Vulkan C 头和设备分发，参考快照不进正式工程。

| 固定快照中 src/vulkan 下的输入 | Physara 责任与差异 |
|---|---|
| vulkan-backend.h、vulkan-device.cpp | Vulkan 专属工厂和设备包装。保留外部设备所有权，不创建第二个 VkDevice |
| [vulkan-allocator.cpp](../../../../ThirdParty/nvrhi/src/vulkan/vulkan-allocator.cpp)、[vulkan-buffer.cpp](../../../../ThirdParty/nvrhi/src/vulkan/vulkan-buffer.cpp) | 自有分配、绑定、逻辑容量、主机访问。保留实际内存属性，纠正普通映射的缓存维护和 volatile 改写描述问题 |
| [vulkan-texture.cpp](../../../../ThirdParty/nvrhi/src/vulkan/vulkan-texture.cpp)、vulkan-constants.cpp | 创建、借入、视图、采样器和格式映射。拒绝不能准确表达的值，保留原生布局来源 |
| [vulkan-graphics.cpp](../../../../ThirdParty/nvrhi/src/vulkan/vulkan-graphics.cpp) | 只迁移动态渲染的附件视图、保活和兼容信息。命令状态与执行留 T05 |

首版每个自有资源单独分配并在偏移 0 绑定，避免在没有别名需求时引入子分配及共享原子的同步。创建前检查描述、容量和可表示性，按同一物理设备读取 [maxBufferSize](https://docs.vulkan.org/refpages/latest/refpages/source/VkBufferCreateInfo.html)、单次分配上限及[分配数限制](https://docs.vulkan.org/refpages/latest/refpages/source/VkMemoryAllocateInfo.html)。按设备统筹本路径活跃分配数和采样器数，失败回滚额度。以实际 requirements 的 size、alignment、memoryTypeBits 及[专用分配要求](https://docs.vulkan.org/refpages/latest/refpages/source/VkMemoryDedicatedRequirements.html)决定分配。普通存储优先设备本地，主机访问必须可见，读优先 cached，不能把偏好当作必要位。记录类型索引、完整 flags、分配字节和绑定位置，公开需求按对象返回 size/alignment，遵守可选查询失败不改输出的约定。

局部所有者在完整成功后才交付。失败清理与正常释放都按映射、视图、父资源、内存的依赖顺序处理，保留首次错误。每个资源保活所属 Device，设备不强持有所有资源。创建与主机操作串行，最后引用可能由其他线程释放，必须满足 Vulkan 对相关对象的外部同步和宿主关闭顺序。CPU 引用耗尽只覆盖当前无 RHI 提交的路径。T05 按实际最后使用保留并退休提交引用。

### 3. 分开逻辑缓冲、可见范围和版本存储

按[静态几何](../../../../Engine/Renderer/Materials/StaticGpu.cpp)、[灯表](../../../../Engine/Renderer/Lighting/PunctualLights.cpp)与[图用途](../../../../Engine/Renderer/RenderGraph/PassResources.cpp)选取 transfer、vertex、index、indirect、uniform、storage 用途。普通结构化缓冲按 stride 整除及请求的 UAV 权限检查，可与间接参数共用。专用 Read/Write 缓冲分别服务传输目的和源。无现有消费的 typed texel view、扩展设备地址和未验证组合显式拒绝。结构化与常量视图由缓冲、偏移、长度及角色表达，不另造 VkBufferView。

按公开语义展开零长度或全一的剩余范围哨兵，显式长度先与容量减起点比较，拒绝空结果。结构化区间满足元素边界，普通常量子区间还满足公共 256 字节规则，volatile 常量只接受完整逻辑版本。复用 [CheckBuffer](../../../../RHI/Vulkan/Capabilities.cpp) 核对实际 offset 与一次范围上限。T03 形成可由 T04 直接复用的范围判定，不在分配时把整块大缓冲当成一次绑定。

volatile 仅接受合法常量描述。逻辑 byteSize、maxVersions、cpuAccess 保持原值。内部按动态 UBO 偏移和 nonCoherentAtomSize 的共同对齐计算版本步长，安全计算总量及最后版本偏移，满足动态偏移可表示范围。准备可主机写入的物理存储，禁止走普通 MapBuffer。版本选择、写入、提交与复用归 T05。

### 4. 按创建组合和实际解释建立图像视图

以 T01 的 ConvertFormat、InspectImage 为能力来源。公共格式 flags 描述二维基线，在创建时复核最优平铺、完整 usage、flags、维度和实际样本集合。Validation 检查公共描述，Vulkan 纹理创建在调用 vkCreateImage 前按请求组合核对能力，含 UAV 所需的存储格式和 usage。公开二维查询单独报告首次原生故障，创建路径避免用其汇总位掩盖实际失败。格式的读、写、过滤、混合和原子操作分别受限，图像可分配不推导 Shader 或命令可执行。

| 消费者 | 必须能表达的资源条件 |
|---|---|
| [材质纹理](../../../../Engine/Renderer/Materials/StaticTextures.cpp)、UI | RGBA8_UNORM 与 SRGBA8_UNORM 编码独立，多级采样与传输 |
| [环境光](../../../../Engine/Renderer/Lighting/EnvironmentGpu.cpp)、[阴影](../../../../Engine/Renderer/Paths/Forward.cpp) | RGBA32_FLOAT 六面 cube 与 mip、RGBA16_FLOAT 积分图、D32 数组的逐层附件和数组采样 |
| 核心 GBuffer、屏幕效果、拾取 | 按顺序保留 SRGBA8_UNORM、RGBA16_FLOAT、R11G11B10_FLOAT、R16_UINT 与 D32。按 [T01 的角色表](../2026-12-12-establish-vulkan-device-profile/design.md)覆盖其余二维格式，整数 texel 读取不要求线性过滤 |
| [图附件](../../../../Engine/Renderer/RenderGraph/GraphExecutor.cpp)与存储用途 | 落实逻辑格式、单 mip/层、aspect、只读深度和样本。单样本二维及数组 storage 依实际同格式能力判定，MS 只在匹配维度和样本集合下谈存储 |

原始范围按 AllMipLevels、AllArraySlices 与本入口的单级语义解析，先检查 base 和显式 count，再计算选定尺寸。按格式、用途、维度、mip/层、aspect 与实际分量映射区分视图，附件和 storage 使用合法的恒等映射。普通存储限同格式。首个可选重解释对限 RGBA8_UNORM 与 SRGBA8_UNORM，要求 isTypeless，查询与创建同步带 mutable flag，复核[视图兼容](https://docs.vulkan.org/refpages/latest/refpages/source/VkImageViewCreateInfo.html)及[实际用途子集](https://docs.vulkan.org/refpages/latest/refpages/source/VkImageViewUsageCreateInfo.html)。T01 现有查询只加 cube 标志，不能复用普通查询成功代替这一检查。硬件不足时报告具体限制。

组装已有 Vulkan 图像的颜色或深度附件时，Validation 仍核对范围、格式解释、角色和整组兼容性。后端根据已确认的图像用途检查实际子资源。同格式沿用存储创建时的依据，改变解释时仅查目标格式的附件能力。这里不请求二维能力汇总，避免无关采样故障污染成功结果。视图创建失败直接保留原生首错。

公开 GetNativeView 返回不增引用的借用值。由父纹理持有已交付视图，按完整键复用并限定每纹理保留量，容量满时不驱逐仍可被借用的视图。组合对象可自行拥有其短期附件视图，避免逐帧增长。Framebuffer 先预检整组，拒绝空组、角色冲突、重复可写区间、跨设备或尺寸样本不符，再建立视图与强引用，最后构造 FramebufferInfoEx。动态渲染使用实际附件信息，无需创建传统 VkRenderPass 或 VkFramebuffer，也不导出虚假句柄。

Sampler 保留独立过滤、mip、Wrap/Mirror/Clamp 及可表示的固定边界色，比较按固定来源 LESS。检查枚举、有限值、偏移及设备上限。T01 没有启用 samplerAnisotropy，拒绝大于 1 的请求和未支持的缩减模式，不静默替换。

### 5. 用实际分配坐标维护主机访问

[架构 7.8](../../../../Docs/Architecture/RHI.md#vulkan)要求修正上游普通 Map/Unmap。沿用公共整缓冲入口，调用方持有资源到 Unmap。以整份分配作为底层映射范围，交付指针只覆盖逻辑字节。没有外部子区间参数时维护整个逻辑区间，内部版本或子区间只维护涉及的原子。

- 先核对归属、方向、映射互斥及先前访问。T03 仅有无设备使用的自有主机存储，不造完成值。标记当前主机占用，映射失败则回滚。T05 接入时，未接受、未完成或未建立必要依赖的冲突访问不得越过此边界。
- 对非空区间先按减法核对逻辑、绑定及分配界限。按[映射范围规则](https://docs.vulkan.org/refpages/latest/refpages/source/VkMappedMemoryRange.html)，分配内起点向下取整，半开终点按余数补齐，补量超过分配剩余时以真实分配末尾为界。结果须包含在当前映射内，并且不会触及另一个独立活跃版本。
- CPU 写完 → 非 coherent 时 [flush](https://docs.vulkan.org/refpages/latest/refpages/source/vkFlushMappedMemoryRanges.html) → 解除映射并结束主机写入 → 才允许后续提交消费。UnmapBuffer 返回 void，刷新失败必须报告并封锁失败数据，解除原生映射，不能按正常写入交接。
- 有设备生产者时，T05 在其后建立面向 HOST_READ 的内存依赖、确认该次提交完成，再由本路径映射并在非 coherent 时 [invalidate](https://docs.vulkan.org/refpages/latest/refpages/source/vkInvalidateMappedMemoryRanges.html)，成功后才能交付 CPU 指针。失败收回映射。coherent 仅跳过两次条件维护。

主机验收使用独立已知图样。写向经公共入口写入并解除后，由原生消费者在互斥时段重新映射核对。读向由原生消费者事先在单独的主机可见分配内写入、按需刷新并解除，再经公共入口读取同一存储。只借用有权访问的自有 Buffer 与内存，任何时点都不双重映射。此对照可证明字节位置与主机协议，设备可见性仍须 T05 实测。

### 6. 区分初始状态、保留内容与窗口借用

复用 [BufferStateExtension 和 TextureStateExtension](../../../../RHI/Common/StateTracking.hpp)，自持描述先于状态扩展构造且地址稳定。新建图像原生布局从 UNDEFINED 起步，初始化和永久状态仍按接受提交发布。keepInitialState、clearValue 和 stateInitialized 均不能证明某个 texel 有效。保留 Common 时采用可保留内容的原生边界布局（首选 GENERAL），仅首次未定义或明确可丢弃时允许从 UNDEFINED 开始。T03 保存判断所需来源，不在创建时发 barrier。T05 以实际子资源状态和局部更新后的未写像素验证。

[窗口链](../../../../Platform/VulkanSwapchain.cpp)按真实图像数保存本代借用关系。仅 Platform 私有路径能从该代已核实的设备、imageIndex、图像、尺寸和 usage 建立包装。约束为单级单层单样本 SRGBA8_UNORM、颜色附件及双向传输，显式关闭 TextureDesc 默认采样用途。任意原生数值和调用方自述的描述无法证明归属，未经宿主确认的导入拒绝。借用图像无自有分配，不查询或释放交换链内存。布局与取得权限仍由宿主掌握，不从包装推断首次布局或内容。

包装与视图按代绑定，不对 Engine 暴露原生类型或取得凭据。优先在私有宿主需要资源时按图像取得包装，同一代同一索引复用。取消仍由 T02 消费取得信号。重建和关闭先按[呈现协议](../../../../Platform/VulkanPresentation.cpp)收拢设备与呈现责任，停止新的借用，再释放本代视图和包装，最后销毁链。外部引用未退完时保留所有者并沿原 Retry 或 RhiDrainPending 重试，不能用等待设备空闲代替引用释放。部分构造回滚及失效关闭也遵守这一顺序。

## Risks / Trade-offs

- **独立分配可能先达到设备对象数上限。** 记录实际需求和可用限额，超限在原生调用前拒绝，真实分配失败回滚。本包不给出整帧预算或性能结论。
- **借用视图只有裸句柄。** 父级保活、有限复用和关停时的依赖检查一起约束寿命，避免父子循环引用。跨设备和旧代对照使用存活对象，不把无效句柄递给驱动试错。
- **现有设备可能无可用的非 coherent 类型。** 实施时重新按每次分配的类型掩码确认。有条件则原生覆盖，缺失时用受控分发检查真实维护逻辑的范围、顺序和失败。不得把对照计作硬件命中。缺少真实分配、主机字节或窗口借用证据时保留对应验收项。
- **过早切换消费者会扩大回归面。** 继续使用现有静态目标和私有宿主，按[任务单](tasks.md)分组验证。遇到公共行为冲突先回到对应合同处理，保持现有产品路径可独立构建和启动。
