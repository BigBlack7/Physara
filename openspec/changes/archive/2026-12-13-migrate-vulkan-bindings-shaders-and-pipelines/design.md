# Design

## Context

[D18-T04](../../../../Docs/History/Initial.md#d18-t04) 的前置已满足，动机见[提案](proposal.md)。规划基线为 `aa15efb`。以下事实决定[增量规格](specs/vulkan-shader-pipelines/spec.md)的实现位置。

| 现状 | 对本次移植的约束 |
|---|---|
| [设备](../../../../RHI/Vulkan/Device.cpp)借用一次成功创建的环境，绑定、阶段、输入和管线仍在[拒绝入口](../../../../RHI/Vulkan/Unsupported.cpp) | 扩展原设备分发，沿用停机、失效及回调，不另建工厂 |
| [能力检查](../../../../RHI/Vulkan/Capabilities.cpp)接收显式集合，已有缓冲、顶点、调度与限额算法 | 补顺序布局、push 与动态常量计数，复用原检查。顶点能力来自 bufferFeatures |
| [包适配](../../../../Engine/Shader/RhiProgram.cpp)核对程序、活动资源及 ABI，向设备传 ShaderDesc 和阶段字节 | 后端看不到包对象、角色名表或预期 ABI hash。直接输入也能绕过包入口，必须从实际字节获得可验证接口 |
| [场景](../../../../Engine/Renderer/Materials/StaticGpu.cpp)按角色筛选集合与附件，[显示](../../../../Engine/Renderer/PostProcess/Display.cpp)可只用后段集合，[UI](../../../../Editor/ImGui/UiRenderer.cpp)有归一化颜色顶点流 | 复用现有生成接口和公共描述。不能要求上层填空集合、重排纹理、传入 Vulkan 状态或改写资源配方 |

## Goals / Non-Goals

- **目标**　保持[架构 1.3](../../../../Docs/Architecture/Runtime.md#shader-build) 的包边界和 [7.2](../../../../Docs/Architecture/RHI.md#rhi-objects) 的对象关系，按 [7.8](../../../../Docs/Architecture/RHI.md#vulkan) 给 T05 留下彼此可匹配的管线接口、集合实参、预期资源用途、动态偏移顺序和强引用。把能在准备时确定的错误拦在对应原生工作之前。
- **范围外**　保留未支持接口的拒绝语义。首个 profile 不含 ShaderLibrary、specialization、bindless、descriptor indexing、可变描述符表、RT、Mesh、多队列、MSAA 或持久化驱动缓存。命令录制、写入与选择 volatile 版本、实际 push、barrier、提交保活和退休归 T05。后续整帧接入和产品热重载不在此处实施。

## Decisions

### 1. 按冻结来源扩展同一个设备

对照[上游分析第 4、5 节](../../../../Docs/Reference/NVRHI/ResourcesAndPipelines.md#n4)和 [RHI 来源清单](../../../../RHI/README.md#vulkan-profile)校验 NVRHI `6b96fb03e07539f08327aea76c56d55f1de9d906` 的实际字节。以下为拟落点，实施时在原清单更新路径、摘要、MIT 通知、命名和非机械差异。

| 固定快照 | RHI/Vulkan 内的职责与差异 |
|---|---|
| [vulkan-resource-bindings.cpp](../../../../ThirdParty/nvrhi/src/vulkan/vulkan-resource-bindings.cpp) | BindingLayout、BindingSet 及管线布局。保留普通池、空位和引用语义，显式校验元素、视图、访问及动态顺序 |
| [vulkan-shader.cpp](../../../../ThirdParty/nvrhi/src/vulkan/vulkan-shader.cpp) | Shader 与 InputLayout。增加自持字节、有限 profile 校验、真实反射和可恢复的输入检查 |
| [vulkan-graphics.cpp](../../../../ThirdParty/nvrhi/src/vulkan/vulkan-graphics.cpp)、[vulkan-compute.cpp](../../../../ThirdParty/nvrhi/src/vulkan/vulkan-compute.cpp) | 分别创建动态渲染与计算 PSO。共用布局、接口匹配、失败清理和复用机制，不移入命令路径 |
| [vulkan-constants.cpp](../../../../ThirdParty/nvrhi/src/vulkan/vulkan-constants.cpp)、[vulkan-backend.h](../../../../ThirdParty/nvrhi/src/vulkan/vulkan-backend.h) | 复用格式映射，补齐当前可表达的状态转换和私有对象定义，沿用 Vulkan C 分发与项目引用模型 |

在 [ResourceDispatch](../../../../RHI/Vulkan/Device.hpp) 和原装配点解析所需创建、更新和销毁入口，缺项在交付前报错。只将本次工厂移出 Unsupported，保留两个 Graphics 重载。原生查询沿 [ObjectTypes](../../../../RHI/Resource.hpp) 借出模块、描述符布局、池及集合、管线布局和管线。拒绝引入第二个设备包装，以免同一设备出现两套归属和失效标记。

[后端目标](../../../../RHI/Vulkan/CMakeLists.txt)私用仓库已构建的 [SPIRV-Tools-static 和 spirv-cross-core](../../../../ThirdParty/ShaderToolchain/CMakeLists.txt)。保留对 PhysaraRHI、固定 C 头的现有可见性。引用参考代码只用于核对，不链接原版 NVRHI、Vulkan-Hpp、系统导入库、glslang、GLSL lowering 或 Engine。以[真实构建入口](../../../../Docs/Build.md#developer-build)验证静态库最终链接，通用目标仍可独立消费。

### 2. 两个入口共用同一套 canonical 含义

[LoadRhiProgram、CreateRhiProgram 与 LoadRhiComputeProgram](../../../../Engine/Shader/RhiProgram.hpp)继续处理文件或已验证内存包、所要求的程序与 ABI、角色预期和包身份。保留 [GraphicsBaselineV1 与 ComputeBaselineV1](../../../../Engine/Shader/Interface/README.md) 的 Vulkan 1.1 目标、SPIR-V 1.3 与 main 入口。Vulkan 1.3 设备不改变包目标。包级别的变体、依赖、代码和 ABI 身份继续在原消费者持有。

直接 CreateShader 先检查描述、字节范围与字对齐长度，复制到对齐且自持的字存储，按目标验证指令，再反射并限制入口、阶段、能力、扩展、执行模式和资源类别。区分声明、静态活动接口及采样关系。无效输入不交由驱动试错。图形只读资源与 Compute 的固定工作组、结构化读写、显式格式 storage image 按现有合同解释。`StorageImageExtendedFormats` 必须对应本次实际启用项。保留直接 RHI 的有限 push 路径，产品包仍拒绝 push。

对照 [Engine 的 IR 检查](../../../../Engine/Shader/Spirv.cpp)与 [OpenGL 原生消费](../../../../RHI/OpenGL/Shader.cpp)，从原 GL 实现提取[仅供后端共享的反射](../../../../RHI/Spirv/Reflection.cpp)，由 PhysaraRHISpirv 私用 spirv-cross-core。两个后端都按静态使用筛选描述符。Vulkan 顶点输出与片元输入按 [OpEntryPoint 的用户接口](https://docs.vulkan.org/spec/latest/chapters/interfaces.html#interfaces-iointerfaces-matching)匹配，包含函数体没有读取的声明。Vulkan 片元入口的[用户输出位置](https://docs.vulkan.org/spec/latest/chapters/interfaces.html#interfaces-fragmentoutput)受 maxFragmentOutputAttachments 限制。预检和管线工厂都检查最高声明位置。仅静态使用的输出要求对应颜色附件，未写入的声明不扩大所需附件数。GL 继续取活动 IO，只在消费处转换数值类别，通用层无需 GLenum 或业务 schema。按阶段保存位置、类型、插值、块 extent、成员 offset、数组和矩阵 stride、布局方向、图像维度、数值类别及访问意图。相同位置跨阶段必须相容。保留 VertexIndex、InstanceIndex 和 FragCoord 原义，不修改 SPIR-V。

[Shader 构建规格](../../../specs/shader-build/spec.md)中 texture-only fetch 提及的 dummy 组合由[架构 7.3](../../../../Docs/Architecture/RHI.md#opengl)和 [GL 规格](../../../specs/opengl-shader-pipelines/spec.md)定义。Vulkan 已有独立图像描述符，不增加逻辑或原生 sampler。图形浮点 2D、cube、2DArray 与片元无符号 2D fetch 保留类别，后者拒绝逻辑采样配对。依据模块中的真实使用识别一图多 sampler 与跨 set 配对，设备限额按 Vulkan 描述符计量。

### 3. 先解析有效 set，再核对整条管线

- 以 [RHI.hpp](../../../../RHI/RHI.hpp) 的类别、slot、元素和可见阶段为准。生成接口使用 set 0–3。显式布局保留 registerSpace，顺序布局要求 registerSpace 为零，在组合时取布局下标。两种模式不能混合。以显式有效位置供 CheckLayout 计数，保留原描述以及调用方顺序与原生位置的双向对应。最高位置受 MaxBindingLayouts 和 maxBoundDescriptorSets 双重限制。空洞用有效空布局占位，不分配业务集合。
- 普通布局处理 Texture SRV、Sampler、普通和 volatile 常量、结构化 SRV、Compute 的结构化和图像 UAV。按公开偏移和实际类别匹配，t 类纹理与结构化读共享槽空间。固定元素数大于一按完整普通集合准备，volatile 仅单元素。数组布局不扩展现有包语法或启用动态索引。拒绝越界、重复、非 canonical 偏移、未支持的 raw/typed 视图或未启用阶段。
- 将 push 从描述符计数分离。全管线最多一项，核对 b 类槽冲突、可见阶段与活动块布局。range 从零开始，非零、4 字节对齐且不超过公共 128 字节和设备上限。集合项按槽及大小对应，不生成描述符。动态常量仍是 UBO。
- 修正 CheckCounts 当前用普通与动态之和比较全局普通额度的路径。[管线布局限制](https://docs.vulkan.org/refpages/latest/refpages/source/VkPipelineLayoutCreateInfo.html)要求当前启用集合下普通与动态 UBO 分别比较全布局额度，单阶段合计两者。保留每布局和全管线的 volatile 公共上限。以完整布局的可见阶段计数，再独立检查活动接口、片元存储及输出合计、颜色数量和设备限制。使用[已核对的角色组合](../2026-12-12-establish-vulkan-device-profile/design.md)复查 17 个材质 sampler 加 2 个照明相关 sampler，不能将互斥变体累加或用 GL 单元数代替。

### 4. 每个普通集合拥有独立版本

沿固定来源为每个普通集合准备一个 maxSets=1 的池，按原生类型汇总元素数。先检查完整布局与实参，再建立所需视图、池和集合。持有布局及实际资源，保证批量写入引用的临时信息地址稳定，按 binding 与 arrayElement 写齐后发布。`vkUpdateDescriptorSets` 无结果码，记录真实调用与验证层结果，不伪造成功码。更换实参新建集合，原版本随其持有者存活。共享可重置池会把回收责任提前引入 T04，当前没有该需求。

| 实参 | 准备时得到的事实 | 交给 T05 的内容 |
|---|---|---|
| [Buffer](../../../../RHI/Vulkan/Buffer.cpp) | 走 ViewRange，保留零和全一哨兵。检查逻辑区间、结构步长、UAV 授权、常量子范围与原生对齐 | 原缓冲、精确字节区间、访问与状态意图 |
| Volatile 常量 | 整版逻辑范围，基址为零。用 versionStride 和 maxVersions 核对最大动态偏移可由 uint32 表示且末版在存储内 | 按[原生动态偏移次序](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdBindDescriptorSets.html)保存集合、binding、元素与缓冲的对应。上游按传入条目收集，乱序输入不能直接沿用。缺少当前版本不许默认为已写入第零版 |
| [Texture](../../../../RHI/Vulkan/Texture.hpp) | 按用途调用 ResolveView 和 CreateView，由集合拥有独立视图。颜色和仅供采样的 D32 使用 SHADER_READ_ONLY_OPTIMAL。D32 同时具备[深度附件用途](https://docs.vulkan.org/refpages/latest/refpages/source/VkImageMemoryBarrier2.html#VUID-VkImageMemoryBarrier2-oldLayout-01210)时使用 DEPTH_STENCIL_READ_ONLY_OPTIMAL。存储使用 GENERAL。存储按原格式、恒等分量、单 mip 及有效层范围 | 保留原图像、精确子资源、用途和要求的布局。写入描述符不改变状态跟踪。窗口包装不增加采样权限 |
| [Sampler](../../../../RHI/Vulkan/Sampler.cpp) | 保留独立采样器引用和原生身份，同一图像可多次配对 | 与实际活动图像核对过滤、深度和数值类别 |

管线入口看不到实际集合，集合入口看不到全部 Shader。分别保存活动需求与已解析实参，在后端内提供一个只读匹配步骤，按布局兼容性、映射和活动位置核对缓冲可见长度、图像形状与数值类型、采样对、存储权限等。本次用本地消费者组合两者核对，T05 在状态接受处消费同一步骤。避免引入公共业务 setter 或提前实现录制。

### 5. 图形与计算按原生状态分别创建

- InputLayout 依描述顺序展开 arraySize，核对位置累加、元素偏移、流号、步长、频率与格式解释。使用 CheckDraw 的顶点部分，查询真实 bufferFeatures。允许无属性的全屏三角形。当前设备采用静态顶点输入，按当前 VS 入口声明的全部用户输入检查[属性位置](https://docs.vulkan.org/refpages/latest/refpages/source/VkGraphicsPipelineCreateInfo.html#VUID-VkGraphicsPipelineCreateInfo-Input-07904)与[数值类型](https://docs.vulkan.org/refpages/latest/refpages/source/VkGraphicsPipelineCreateInfo.html#VUID-VkGraphicsPipelineCreateInfo-Input-08733)。未读取的属性仍须匹配，可复用布局允许额外属性。归一化顶点颜色映射浮点，拾取的 RG32_UINT 实例流保持整数。
- 两个 Graphics 入口都核对同设备对象，传入帧缓冲时先确认归属后取公开 FramebufferInfo。保留颜色格式顺序、深度、sampleCount=1、sampleQuality=0。按实际附件和混合需求检查能力。使用 [VkPipelineRenderingCreateInfo](https://docs.vulkan.org/refpages/latest/refpages/source/VkGraphicsPipelineCreateInfo.html) 与空 render pass，不持有具体帧缓冲。深度只读约束须在实际目标与状态结合时落实。
- 覆盖现有三角形列表、实心光栅、剔除、正反面、深度比较和写入、逐附件混合与颜色写掩码。按[公共目标空间绕序](../../../../Docs/Architecture/Runtime.md#conventions)和[负高度视口](https://docs.vulkan.org/refpages/latest/refpages/source/VkViewport.html)约定，在后端将 frontCounterClockwise=false 映为 VK_FRONT_FACE_COUNTER_CLOCKWISE，true 映为 VK_FRONT_FACE_CLOCKWISE。[正面判定](https://docs.vulkan.org/spec/latest/chapters/primsrast.html#primsrast-polygons)用视口变换后的有向面积，上层镜像处理保持原样，T05 设置视口时不再翻转绕序。
- 使用动态 viewport、scissor 和实际依赖的 blend constants，保留裁剪开关供命令设置值。既有 RasterState 默认 depthClipEnable=false，[GL 执行端](../../../../RHI/OpenGL/ContextGraphics.cpp)开启深度 clamp。按需在原生 Requirements 申请核心 depthClamp，分别核对支持、请求和实际启用，默认不申请。上游可选 EXT_depth_clip_enable 路径不能直接代替该合同。未启用的非实心、深度 clamp、非零偏移 clamp、扩展状态和无适用格式的 stencil 显式拒绝。
- 固定上游仅看 depthBias 常量启用偏移。[当前阴影](../../../../Engine/Renderer/Materials/StaticGpu.cpp)把常量移入投影，只传 slopeScaledDepthBias=1。须在常量或斜率非零时开启[原生深度偏移](https://docs.vulkan.org/refpages/latest/refpages/source/VkPipelineRasterizationStateCreateInfo.html)，分别保存因子。[四目标 GBuffer](../../../../Engine/Renderer/Paths/Forward.hpp) 按 G0–G3 存储。按[实际附件映射](../../../../Engine/Renderer/Paths/ForwardShaderKeys.hpp)将 G0、G3、G2、G1 绑定到 location 0–3，对应 SRGBA8_UNORM、R16_UINT、R11G11B10_FLOAT、RGBA16_FLOAT，另配 D32。透明路径首附件混合且保留目标 alpha，[R8_UINT 标记](../../../../Engine/Renderer/PostProcess/Taa.hpp)独立写入，核实 independentBlend。
- Compute 仅接受 CS 和匹配的布局。复用 CheckDispatch 的 local size 各轴及乘积校验，实际 group count 留给调度入口。另在布局准备前独立核对 [maxComputeSharedMemorySize](https://docs.vulkan.org/refpages/latest/refpages/source/RuntimeSpirv.html#VUID-RuntimeSpirv-Workgroup-06530)。按 [StorageFormat](../../../../RHI/Vulkan/Device.hpp) 和真实能力检查显式图像格式，区分 t 只读块、u 存储块和 u 图像。图形、计算均在创建成功后才发布，不跨类型复用。

[Workgroup 预算](https://docs.vulkan.org/spec/latest/chapters/shaders.html#shaders-scope-workgroup)按 SPIR-V 1.3 整个模块计量。非显式布局允许驱动重排变量，反射记录保守的 std430 字节上界。布尔占 4 字节，向量按基础对齐，矩阵按列，定长数组按对齐后的步长，单层数值记录按成员和结构对齐。分别计算按最大对齐划分独立区间、按每项所需最大前置填充的两个上界，取较小者。混合对齐在限额附近可能保守拒绝。无法按当前类型合同解释的布局或字节运算溢出在模块准备时明确失败。

### 6. 设备内复用不可变原生结果

上层仍拥有角色、代际和帧前预算。后端只复用活跃管线的原生结果。每次请求保留自身的公开描述与强引用，设备内用至多 256 项的弱引用索引查找私有原生管线及其布局。候选先完成归属与合法性核对，再按摘要定位并以完整语义复核。活跃对象自己持有比较所需内容，索引不常驻整份字节码，不强持有子对象。避免 Device 与管线互相保活，避免异线程最终 Release 回调修改索引。失效条目在串行准备时清除。满且无空位时允许独立创建并明确记录未缓存，不驱逐任何实际持有。

设备实例隔离驱动与启用环境。等价键含管线种类、实际阶段字节及入口、反射接口、布局与有效 set 映射、push 范围、展开后的输入、拓扑、有效固定状态、动态状态声明与 FramebufferInfo。计算只取适用项。排除 padding、未用 union、调试名、尺寸、附件身份、实际集合和命令动态值。不同字节即使 ABI 一致也不得误命中。无需持久化 VkPipelineCache 或更改上层缓存。

### 7. 校验和释放各有责任边界

[ValidationDevice](../../../../RHI/Validation/ValidationDevice.cpp)目前用 VertexBuffer 格式位判断输入、用 ConstantBufferRanges 判断子范围，[Vulkan 设备](../../../../RHI/Vulkan/Device.cpp)目前仅报告图像用途且所有 feature 为 false。接入后顶点位独立于二维图像探查，仅在对应绑定可用时开放常量范围。按实际触发点修正顺序布局去重、结构化显式越界在 Resolve 前的检查、合法单层视图及实际用途校验。公共错误不委托，设备归属、精确组合与原生限制仍归后端。保留 GL 路径和 Common 的范围求交语义。

新工作遵守 Ready，沿用原空句柄、MessageCallback 和可恢复 CPU 异常边界。预检和管线创建共用首错解释。模式、集合或 push 重复时报告冲突声明的位置，槽冲突和活动接口失配提供已知阶段与坐标。只有实际限额判定才列出需求和上限，原生失败保留 VkResult。原生失败只清理本次取得的对象，保留首错。设备丢失先锁存 Fatal，再停止新准备。集合释放池及专属视图后才放资源与布局。管线先释放原生 PSO，再释放自有管线布局、空位和所依赖对象。部分创建也按实际所有权清理。设备和回调借用覆盖最后一次释放，跨线程终释遵循 T03 前提。`trackLiveness=false` 仅将提交期间的集合保活交给调用方。

## Risks / Trade-offs

- [准备成功但状态含义错误] → 用实际包与原生创建参数对照，只反查句柄不能识别斜率丢失、颜色顺序或动态偏移错位。
- [包 ABI 与直接输入验证漂移] → 用相同模块经包入口和直接入口准备。直接反射只核对该边界可见的事实，CPU 结构与源码身份沿用原校验。
- [显式布局占用高于活动资源] → 以当前角色过滤后的真实布局及活动 IR 分别检查。限额对照只能证明拒绝规则，设备缺口单列。
- [每集合独立池增加创建成本] → 首次迁移优先隔离寿命，记录所有权和回收。池化与持久缓存需有后续实测依据。
- [真实计算消费者覆盖不足] → 当前产品以图形包为主。用正式生成与编译链在 `build/d18-t04/` 生成最小 ComputeBaselineV1 包，分别说明产品输入与开发输入。

## Migration Plan

先接入设备分发和模块、布局，再完成集合及管线、验证实际消费者，按[任务清单](tasks.md)审查与验收。无需迁移资产、场景或配置。发生阻断时停止交付受影响入口，保留上一有效对象与诊断。若需撤回本次接入，成组恢复对应拒绝入口、能力查询和依赖声明，核对 T03 资源与原有 GL 消费者，不改变既有包和主规格。
