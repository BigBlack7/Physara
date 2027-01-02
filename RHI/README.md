# RHI · 接入与移植对照

[公共接口](RHI.hpp) · [OpenGL](#gl) · [Vulkan](#vulkan-profile) · [来源](#sources) · [命名](#names) · [适配差异](#adaptations)

渲染图与原生命令之间的分工见[架构第 7 章](../Docs/Architecture/RHI.md)。本页供直接接入模块或复核上游映射时使用。产品用户查[设备要求](../Docs/Build.md#backend-support)。

| 入口 | 消费者需要什么 |
|---|---|
| [PhysaraRHI](CMakeLists.txt) | 公共描述、句柄、Common、[Validation](Validation.hpp)。不依赖窗口、引擎业务、原生 SDK 或参考快照 |
| [PhysaraRHIOpenGL](OpenGL/CMakeLists.txt) | [OpenGL.hpp](OpenGL.hpp)、有效且属于当前线程的上下文与长寿命回调 |
| [PhysaraRHIVulkan](Vulkan/CMakeLists.txt) | [Vulkan.hpp](Vulkan.hpp)、仓库 Vulkan C 头与动态分发。调用方持有设备、队列和原生环境 |
| [PhysaraPlatform](../Platform/CMakeLists.txt) | 产品通过 [DeviceHost](../Platform/DeviceHost.hpp) 在就绪阶段借用已包装的设备。直接使用私有 Vulkan 窗口入口还需链接 PhysaraRHIVulkan |

普通消费者用 `Device` 创建对象，按所有权规则保持资源和回调有效。录制前确认所属设备与线程，按 Open、录制、Close、ExecuteCommandLists 的顺序使用列表。检查返回值和本次诊断，致命错误后停止提交。通过实际完成观察回收，定期调用 `RunGarbageCollection`。窗口图像另受[宿主取得和呈现规则](../Docs/Architecture/Output.md#present)约束。

<a id="gl"></a>
## OpenGL 原生消费边界

| 操作 | 准入与限制 |
|---|---|
| [设备](OpenGL/Device.cpp)与[格式](OpenGL/Formats.cpp) | 查询具体格式、目标、用途、采样数和限制。元数据与二维基线 flags 不能推导其它目标或传输能力 |
| [Buffer](OpenGL/Buffer.cpp) 和 [Texture](OpenGL/Texture.cpp) | 普通、volatile 与主机读写分开。按资源角色核对范围、类型及样本。三维深度模板存储不可用 |
| [视图与附件](OpenGL/Framebuffer.cpp) | 先核对层、mip、类型解释、分量及整个附件集。`FramebufferAttachment` 可选 aspects，默认采用视图的全部分量 |
| [管线](OpenGL/Pipeline.cpp) | 统一 SPIR-V，按活动接口完成 GLSL 460 转换与链接。图形采用单样本，计算使用独立的单 CS |
| [绘制](OpenGL/CommandListDraw.cpp)与[计算](OpenGL/CommandListCompute.cpp) | Graphics 即时列表，直接绘制、固定数量索引间接绘制和直接 Dispatch。无独立计算或复制队列 |
| [传输](OpenGL/CommandListTransfer.cpp) | `QueryTransferFormatSupport` 分别确认清除、复制、staging、生成 mip 和颜色 resolve。保留区间、行距和编码语义 |
| [图录制](ImmediateGraphics.hpp) | `GraphRecording` 管理图的权限与状态接管。结束接管后先重新设置需要的绘制或计算状态 |
| [上下文](OpenGL/ContextState.cpp) | 缓存和实际 GL 状态一致。末端复制属于已发前缀，同受本次提交保护。退出前归还外部引用，保持上下文和诊断有效 |

[资源与视图](../openspec/specs/opengl-device-resources/spec.md) · [绑定](../openspec/specs/opengl-shader-pipelines/spec.md) · [上传](../openspec/specs/opengl-resource-uploads/spec.md) · [读回](../openspec/specs/opengl-immediate-transfer/spec.md) · [完成](../openspec/specs/opengl-completion-queries/spec.md)

<a id="vulkan-profile"></a>
## Vulkan 设备与窗口

[设备检查](Vulkan/Profile.cpp)按本次真实实例、物理设备与可选 surface 查询。`InspectAdapter` 保留候选身份，枚举序号只在当次有效。`CreateProfileDevice` 复核同一请求，取得可用队列后才交付设备。默认光栅路径需要 `Requirements.depthClamp`，探查与创建应提出同一要求。

Vulkan 1.3 基础路径使用同族的单 Graphics 队列，启用时间线信号量、同步 2、动态渲染、多命令间接绘制、非零首实例与独立混合。其它功能按需求检查并启用。窗口还要满足[实际呈现条件](../Docs/Build.md#backend-support)。

<a id="vulkan-resources"></a>
### 资源和视图

[CreateResourceDevice](Vulkan/Device.cpp) 借用一次成功创建的设备和分发入口。每台逻辑设备由所属线程装配一个资源设备。直接设备、Validation 包装和资源都须先于原生设备结束使用。

- [Memory](Vulkan/Memory.cpp) 按实际内存类型掩码、大小、对齐及专用分配要求为自有存储分配。非 coherent 的主机访问还要分别刷新或失效。映射只允许访问逻辑区间。
- [Buffer](Vulkan/Buffer.cpp) 核对实际角色、子范围与偏移对齐。[Texture](Vulkan/Texture.cpp) 按图像维度、层数、样本、用途与解释格式查询。采样和附件使用各自的视图前提。
- [Sampler](Vulkan/Sampler.cpp) 与图像独立。[Framebuffer](Vulkan/Framebuffer.cpp) 逐个核对附件的用途和范围，普通附件无需额外的采样资格。

<a id="vulkan-pipelines"></a>
### 绑定与管线

[Shader](Vulkan/Shader.cpp) 使用经验证的 SPIR-V 和[共享反射](Spirv/Reflection.cpp)。[Bindings](Vulkan/Bindings.cpp) 保留顺序或显式集合位置，按固定数组的完整元素写入描述符。volatile 绑定另用动态偏移。push 数据不占描述符位置。

[Capabilities](Vulkan/Capabilities.cpp) 分别核对布局位置、各阶段可见资源与全布局限额。图形还需验证入口的阶段接口、顶点流和目标兼容性。相同摘要仍核对实际状态和阶段字节。[管线](Vulkan/Pipeline.cpp)只在本设备复用仍有效的对象。

<a id="vulkan-commands"></a>
### 录制、提交与失效

- [CommandList](Vulkan/CommandList.cpp) 串行录制。即时列表独占打开资格，非即时列表可放弃未提交的录制后重开。物理录制与提交批次各自保持依赖。
- [CommandStates](Vulkan/CommandStates.cpp) 和 [Synchronization](Vulkan/Synchronization.cpp) 落实访问与首用衔接。[绘制](Vulkan/CommandGraphics.cpp)使用单视口和单样本动态渲染。间接参数及顶点、索引、实例范围各自满足读取条件。
- [缓冲上传](Vulkan/CommandBuffers.cpp)在调用内接管字节，volatile 只能从起点写入有效前缀。[纹理复制](Vulkan/CommandTextures.cpp)按实际行距与层级处理。staging 必须读到对应切片最新且已完成的写入。
- [Queries](Vulkan/Queries.cpp) 用事件观察已接受的前缀。计时区间须在同次录制中配对，完成且结果可用后才能取得时长。
- [Queue](Vulkan/Queue.cpp) 在提交前预留在途存储。设备丢失时锁存 Fatal，隔离可能在途的引用，停止等待失败编号。不要确认失败提交的内容或历史。

### 原生窗口与呈现寿命

[窗口宿主](../Platform/VulkanDeviceHost.cpp) 持有实例、surface、逻辑设备和交换链。[图像包装](Vulkan/Window.hpp)只在对应取得与授权录制内使用。归还未使用的图像与完成一次正常呈现是两条路径。同代已有呈现入队、随后显式归还未使用图像时，宿主停止从该代再取得，等真实提交、呈现引用和外部借用结束后按需重建。[呈现实现](../Platform/VulkanPresentation.cpp)

<a id="sources"></a>
## 固定输入

上游为 [NVIDIA-RTX/NVRHI](../Docs/Reference/NVRHI/SourceIndex.md#na) 的 `6b96fb03e07539f08327aea76c56d55f1de9d906`，原始 HeaderVersion 为 27。保留 [MIT 许可](../ThirdParty/nvrhi/LICENSE.txt)及源文件声明。来源相对 `ThirdParty/nvrhi`，目标相对 `RHI`。SHA-256 只把 CRLF 规范为 LF，保留其余字节。升级时逐项复核源与非机械差异。

### 公共头、Common 与 Validation

| 来源 | 目标 | SHA256 (LF) |
|---|---|---|
| [`include/nvrhi/nvrhi.h`](../ThirdParty/nvrhi/include/nvrhi/nvrhi.h) | `RHI.hpp` | `6fe801bd3ea0d039798065c80fdefabbcfcc4d30ebf3941dab9696529ffadcf8` |
| [`include/nvrhi/common/resource.h`](../ThirdParty/nvrhi/include/nvrhi/common/resource.h) | `Resource.hpp` | `479a9a61586b4ba460fc936e24a469901ab8731311b421109bb4747c2ed1be30` |
| [`include/nvrhi/common/containers.h`](../ThirdParty/nvrhi/include/nvrhi/common/containers.h) | `Containers.hpp` | `6df5867f3755b3e6456fbdf4dba8c40bc35a0f643622d5cd720263a28f894db4` |
| [`include/nvrhi/nvrhiHLSL.h`](../ThirdParty/nvrhi/include/nvrhi/nvrhiHLSL.h) | `ShaderTypes.hpp` | `4ac8f5407131320645d2301bfa025b4a66fa5f72a517f1e89453bf107320ef8f` |
| [`include/nvrhi/utils.h`](../ThirdParty/nvrhi/include/nvrhi/utils.h) | `Utils.hpp` | `929ddbafcd6d18601745980656b5acced38f3d7a3faf409c95997fdd65a08a93` |
| [`include/nvrhi/common/misc.h`](../ThirdParty/nvrhi/include/nvrhi/common/misc.h) | Common/Misc.hpp | `15dc45aac6328db04ddcb8b1ed863a5441414192b6c81006dad6fcd91fdf4a49` |
| [`src/common/misc.cpp`](../ThirdParty/nvrhi/src/common/misc.cpp) | Common/Misc.cpp | `b89291c78a31c13c61e02bb870b1dbcf19e333f717786c0ea959a2ea19924c99` |
| [`src/common/format-info.cpp`](../ThirdParty/nvrhi/src/common/format-info.cpp) | Common/FormatInfo.cpp | `e5a4240cf19c050c7ac3088ab4486fc4089e64634b6e9f6581cfe02ddb346908` |
| [`src/common/utils.cpp`](../ThirdParty/nvrhi/src/common/utils.cpp) | Common/Utils.cpp | `92e0c334a6bc51b179f92e0c9cb2c701e8aae9c9095e54726ea8cc562eb1cb04` |
| [`src/common/state-tracking.h`](../ThirdParty/nvrhi/src/common/state-tracking.h) | Common/StateTracking.hpp | `01400f8bc5cbc5b0d52b546e45a35ed66c79d8a4c98cc8b17e6af05c9d325fff` |
| [`src/common/state-tracking.cpp`](../ThirdParty/nvrhi/src/common/state-tracking.cpp) | Common/StateTracking.cpp | `db3af0fd2e64f342908d04c7f1d10c8bbba003b209cff8ea3892a2f229d80759` |
| [`include/nvrhi/validation.h`](../ThirdParty/nvrhi/include/nvrhi/validation.h) | Validation.hpp | `b224d5d4484554207261b864dcd0974845f104fffc1881952dd12a21ec16ebdc` |
| [`src/validation/validation-backend.h`](../ThirdParty/nvrhi/src/validation/validation-backend.h) | Validation/ValidationBackend.hpp | `6c935cc88c44518734b06ceebdc9aea9941726308fc7592f9e3205d3a2b7efb9` |
| [`src/validation/validation-device.cpp`](../ThirdParty/nvrhi/src/validation/validation-device.cpp) | Validation/ValidationDevice.cpp | `b2fc3a065ffbae6f5b6401ba17c4aa602224fd2be6f8d22521cef68a10581264` |
| [`src/validation/validation-commandlist.cpp`](../ThirdParty/nvrhi/src/validation/validation-commandlist.cpp) | Validation/ValidationCommandList.cpp | `3a07c1a0e9dc08725f2ad750ed99cddb6e235334a7af7f7d23dd4762278bd5e1` |

### Vulkan 来源

| 来源 | 对应位置或移植边界 | SHA256 (LF) |
|---|---|---|
| [`include/nvrhi/vulkan.h`](../ThirdParty/nvrhi/include/nvrhi/vulkan.h) | Vulkan.hpp 创建记录与 Vulkan/Queue.cpp 队列借用 | `77a550f9f414474f991175510f0ae8019668473ecbf8233dd1be4ae9e57958ea` |
| [`src/common/versioning.h`](../ThirdParty/nvrhi/src/common/versioning.h) | Vulkan/CommandBuffers.cpp 版本槽和物理录制身份 | `fe6fb46c5458893ef94a442a93fb8ac183c276ea6d4aabe7546a52679cef15f0` |
| [`src/vulkan/vulkan-allocator.cpp`](../ThirdParty/nvrhi/src/vulkan/vulkan-allocator.cpp) | Vulkan/Memory.cpp 内存选择和绑定 | `403c4533ee2594035402e33392e9baa0af09f812b04ffcbf14b98d85d2a7c5a4` |
| [`src/vulkan/vulkan-backend.h`](../ThirdParty/nvrhi/src/vulkan/vulkan-backend.h) | Vulkan.hpp、Vulkan/Device.hpp 分发与资源设备，Vulkan 下 Shader、Bindings、Pipeline 私有头 | `6e91f94aa4156f1f7c8a230b32f4a8fb65318be07ebd03897398eac4aaaed1c0` |
| [`src/vulkan/vulkan-buffer.cpp`](../ThirdParty/nvrhi/src/vulkan/vulkan-buffer.cpp) | Vulkan/Buffer.cpp 映射和版本存储，Vulkan/CommandBuffers.cpp 写入、复制与版本 | `49b9a0614231961186ba53ba50372fd5ade92984c59a4b713cde09eec4e5d460` |
| [`src/vulkan/vulkan-commandlist.cpp`](../ThirdParty/nvrhi/src/vulkan/vulkan-commandlist.cpp) | Vulkan/CommandList.cpp、CommandStates.cpp、CommandListExtra.cpp | `2538ac2159413c35bf9d1dc6a369d14cbef93db40ca8f26a0e770bb3da15d03a` |
| [`src/vulkan/vulkan-compute.cpp`](../ThirdParty/nvrhi/src/vulkan/vulkan-compute.cpp) | Vulkan/Compute.cpp 计算管线，Vulkan/CommandBindings.cpp 调度 | `4cb17c59546f86084a7ff2227e0bf644559eb1335c6abaf088024744eebcebf0` |
| [`src/vulkan/vulkan-constants.cpp`](../ThirdParty/nvrhi/src/vulkan/vulkan-constants.cpp) | Vulkan/Capabilities.cpp 格式子集，Vulkan/Synchronization.cpp 状态 | `674136e027e429ea37911eaf22ed757191843c754fc4670561a93c568585aa1a` |
| [`src/vulkan/vulkan-device.cpp`](../ThirdParty/nvrhi/src/vulkan/vulkan-device.cpp) | Vulkan/Profile.cpp 实际启用条件，Vulkan/Device.cpp 与 Unsupported.cpp 资源入口和拒绝边界 | `34340f97c327234a1dc6f02c0c1a7febb17243393640b26e8ffb2129a01c0ef7` |
| [`src/vulkan/vulkan-graphics.cpp`](../ThirdParty/nvrhi/src/vulkan/vulkan-graphics.cpp) | Vulkan/Framebuffer.cpp 附件，Vulkan/Graphics.cpp 图形管线，Vulkan/CommandGraphics.cpp 绘制 | `f684ea661ec469b5a7d8d60696d1ab2260a33d40b2ddedb3b8d0c0f01b25eb3c` |
| [`src/vulkan/vulkan-meshlets.cpp`](../ThirdParty/nvrhi/src/vulkan/vulkan-meshlets.cpp) | 排除 Mesh | `4e988221b08c8df90a30ae1d02552c015ba066453c5b067fd7a54a052b4b797d` |
| [`src/vulkan/vulkan-queries.cpp`](../ThirdParty/nvrhi/src/vulkan/vulkan-queries.cpp) | Vulkan/Queries.cpp 时间戳与事件 | `112881dbd2098502c07b4e069ae14da5f1638137a9899b90e9dfb27ba7f3765f` |
| [`src/vulkan/vulkan-queue.cpp`](../ThirdParty/nvrhi/src/vulkan/vulkan-queue.cpp) | Vulkan/Queue.cpp 提交与退休 | `0cf4b49a0e97d5ae69d3fa43ef629200dfc18628db5b8d9aedd0a987d434cc1e` |
| [`src/vulkan/vulkan-raytracing.cpp`](../ThirdParty/nvrhi/src/vulkan/vulkan-raytracing.cpp) | 排除 RT | `13ca1634a46f13ba676f3a4a5cdf71dece9ad3493a5488aca674a488287fd675` |
| [`src/vulkan/vulkan-resource-bindings.cpp`](../ThirdParty/nvrhi/src/vulkan/vulkan-resource-bindings.cpp) | Vulkan/Capabilities.cpp 限额, Bindings.cpp 普通布局和集合, Pipeline.cpp 管线布局 | `2ddd6255cb0aa9dd7e8413a31283c77377f8c83719d77bba6e41c3fd3bd23fed` |
| [`src/vulkan/vulkan-shader.cpp`](../ThirdParty/nvrhi/src/vulkan/vulkan-shader.cpp) | Vulkan/Shader.cpp 模块与顶点输入 | `eeae5421645c1391f057c5b1e0c25211673e961b8056075e7c430756ca59583c` |
| [`src/vulkan/vulkan-staging-texture.cpp`](../ThirdParty/nvrhi/src/vulkan/vulkan-staging-texture.cpp) | Vulkan/CommandTextures.cpp 双向 staging | `65b7377b07ec4b8f70d549b401435ff9b69b45193596e8fa2f1dd04f329d44a7` |
| [`src/vulkan/vulkan-state-tracking.cpp`](../ThirdParty/nvrhi/src/vulkan/vulkan-state-tracking.cpp) | Vulkan/Access.hpp、Synchronization.cpp 范围与同步 2 | `943cf750732b276566c34128e0f74ae9a4fe3e41dd7ab5aafdb5615af2459975` |
| [`src/vulkan/vulkan-texture.cpp`](../ThirdParty/nvrhi/src/vulkan/vulkan-texture.cpp) | Vulkan/Texture.cpp、Sampler.cpp 图像与采样，Vulkan/CommandTextures.cpp 上传 | `d0b26600c760f3be330fcda091e17aa64f9ad3ab0c08d0f9071400523fb3035c` |
| [`src/vulkan/vulkan-upload.cpp`](../ThirdParty/nvrhi/src/vulkan/vulkan-upload.cpp) | Vulkan/CommandBuffers.cpp 录制独占的上传块 | `e81ee50657b52bc75568b26aea9837bf0b22377597c744496b798b5222bf8b0e` |

<a id="names"></a>
## 完整改名规则

- 项目根命名空间 `nvrhi` 映射为 `Physara::RHI`. 子域完整映射为 `utils→Utils`、`rt→RT`、`rt::cluster→RT::Cluster`、`coopvec→CoopVec`、`validation→Validation`; 私有共享子域 `input/profile→Input/Profile`. 项目域各段统一 PascalCase, 缩写 RHI/RT 保持项目拼写. 不提供旧域 alias; `std` 及其 hash 特化等外部协议保留规定名称.
- 只对源声明的接口类去掉 I: Resource、Heap、Texture、StagingTexture、SamplerFeedbackTexture、InputLayout、Buffer、Shader、ShaderLibrary、Sampler、Framebuffer、OpacityMicromap、AccelStruct、BindingLayout、BindingSet、DescriptorTable、GraphicsPipeline、ComputePipeline、MeshletPipeline、EventQuery、TimerQuery、Pipeline、ShaderTable、MessageCallback、Device、CommandListLifetimeTracker、CommandList. 构造/析构、继承、前置声明、Handle 和全部类型引用同步映射; 不对其他 I 开头标识符做猜测.
- 非标准协议的普通函数将首字母改为大写, snake_case 自由函数 `hash_combine` 改为 `HashCombine`; 包含 CommandList 的 `draw/dispatch/resolveTexture/commitBarriers` 到 `Draw/Dispatch/ResolveTexture/CommitBarriers`, 不限于动词前缀匹配. 来源已为 PascalCase 的名称保留. 根据函数声明/调用位置改名, 同名 `width/height` 数据字段和参数保持原样.
- `static_vector` 改为 `StaticVector`; 其模板参数 `_max_elements` 改为 `Capacity`, 容量常量 `max_elements` 改为 `MaxElements`, 内部别名 `base` 改为 `Base`.
- 标准容器操作 `at/front/back/data/begin/cbegin/end/cend/empty/size/max_size/fill/swap/push_back/pop_back/resize/emplace_back`、标准 aliases、`std::hash` 与运算符保留; 不提供另一套同义 API. 静态工厂如 `Texture_SRV` 保留与上游协议类型对应的拼写.
- `c_` 常量去掉前缀, cluster 的 `k` 前缀常量去掉 k; 枚举项和值保持上游拼写及数值. `NVRHI_*` 宏统一改为 `PHYSARA_RHI_*`, 导入导出条件不扩展为本轮 DLL 构建能力.
- 句柄/容器内部成员 `ptr_/m_refCount/current_size/m_commandList` 分别改为 `m_Pointer/m_RefCount/m_CurrentSize/m_CommandList`; RefCountPtr::Create 的局部 Ptr 改为 ptr. descriptor 字段和原有纯数据记录字段不改名.
- 通用/Validation 新增映射为 checked_cast→CheckedCast、hash_to_u32→HashToUInt32、align→Align、arraysAreDifferent→ArraysAreDifferent、arrayDifferenceMask→ArrayDifferenceMask、unwrapResource→UnwrapResource、calcSubresource→CalcSubresource. c_FormatInfo→FormatInfoTable 避免遮蔽类型, g_GraphicsShaderStages/g_MeshletShaderStages→GraphicsShaderStages/MeshletShaderStages, kOperationTypeStrings→OperationTypeStrings, m_type→m_QueueType, 私有列表枚举 INITIAL/OPEN/CLOSED→Initial/Open/Closed. Range/BindingSummary 的 Empty/Any/OverlapsWith 是领域方法, 不沿用标准容器命名例外. cpp 私有 helper/表放在所属具名模块域内, 以 static 表达内部链接; 跨文件声明在相应头和领域域中, 不用匿名域或仅用于收纳 helper 的新域.
- 只替换代码标识符及引用方法名的弃用诊断, 不在字符串/注释里盲替换普通英文词. 许可和来源注释保留, 新适配说明用中文. 格式采用项目的 4 空格、Allman、120 列与控制体大括号; 大主头保持单一来源合同, 规模评审见 design.

<a id="adaptations"></a>
## 非机械差异

### 公共接口与通用层

- [StagingRowPitch](Common/Utils.cpp) 供两端创建 staging 及调用方事前核算容量。宽度以本级像素计，返回值包含行尾填充。整块按实际行数累加，格式支持、映射资格和实际返回的步长仍由设备确认。
- 保留原始头版本、原有枚举值和数据布局，追加 OpenGL 设备类型。直接包含必需的标准头。绑定比较与哈希覆盖 `arrayElement`、活动载荷及 `trackLiveness`，忽略未激活 union 成员和填充。指针借用与引用转移遵循 [Resource.hpp](Resource.hpp)。
- `StaticVector` 的初始化列表构造先初始化底层数组，以免整体交换读取未初始化槽。固定容量、索引和元素操作的前提不变。外部值在进入窄字段前验证，描述字段先初始化再使用。[头文件差异](../openspec/changes/archive/2026-10-25-establish-rhi-public-contract/design.md)
- [Common](Common/) 使用剩余容量计算区间，保持整段哨兵和裁剪语义。位集分配先查可表示性，矩阵与索引计算先查溢出。状态跟踪保留待定的永久转换，错误录制不发布元数据，重置放弃记录。[通用层设计](../openspec/changes/archive/2026-10-26-establish-rhi-common-validation/design.md)
- Validation 在 Release 也先核对类型、绑定、范围、旧集合复用和批次状态。批次预检拒绝不消耗已关闭列表，委托后不能假定可以重放。修正上游 sampler-feedback native-handle 工厂的递归委托，未开放 D3D 产品后端。
- 保留 typeless 深度模板与模板分量视图的合法元数据对应。具体导出或读取仍取决于后端用途。GL 顺序布局按管线位置解释集合，显式集合保留 registerSpace，按实际活动资源核对绑定。
- 修正 descriptor-set 索引边界、子资源长度检查和 MSVC Debug 容器清理的分配风险。[首次审查修正](../openspec/changes/archive/2026-11-03-fix-validation-cpu-boundaries/design.md) · [上传与跟踪器](../openspec/changes/archive/2026-10-28-establish-opengl-resource-uploads/design.md)

### Vulkan 适配

`Physara::RHI::Vulkan` 使用 C 分发入口，原生结构、函数指针和枚举保留原拼写。下列差异解释为何不能直接套用参考实现。

| 来源中的假设 | 项目处理 |
|---|---|
| 动态分发初始化受共享库宏保护，graphicsQueueIndex 表示队列族 | 静态库按实例和设备解析动态入口，分别记录族与族内位置 |
| 普通绑定和 bindless 为独立分支 | 实现有限的普通布局，按阶段和全布局计数，不启用 descriptor indexing |
| Common 状态可映到未定义布局 | 分开新建与保留内容，局部更新不得破坏其它已定义像素 |
| 普通映射未覆盖全部缓存维护 | 按实选内存属性和原子粒度处理 flush / invalidate，并保留访问顺序 |
| 没有待发屏障时会提前返回 | 在复制前独立结束不允许传输的渲染作用域 |
| 设备丢失仍可能交出预分配编号 | 提交失败不发布编号、状态或正常完成 |
| 版本槽原子认领没有保护搜索游标 | 在设备所有者线程串行录制，按真实完成回收版本 |

[上游分析](../Docs/Reference/NVRHI.md) · [移植验收](../Docs/History/Initial.md#dev-d18) · [架构目录](../Docs/Architecture.md)
