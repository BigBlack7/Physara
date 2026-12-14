# Design

## Context

[D18-T01 提案](proposal.md)的消费者是后续原生宿主和同一套 RHI。当前[根工程](../../../../CMakeLists.txt)分别配置通用 RHI 与 OpenGL，[Platform](../../../../Platform/CMakeLists.txt) 私有装配后者。[设备创建流程](../../../../Platform/DeviceHost.cpp)会激活 GL context，能力查询和[上传准入](../../../../Platform/RhiDeviceHost.cpp)也直接进入 GL。不能把 Vulkan 设备探查插在这条路径上再返回 OpenGL 的 Ready 状态。

[运行时图能力表](../../../../Runtime/Frame.cpp)使用按目标查询的格式与缓冲限制，[静态绘制](../../../../Engine/Renderer/Draw/StaticDraw.cpp)产生含非零首实例的批次，[图形布局](../../../../Engine/Renderer/Materials/StaticGpu.cpp)按程序裁剪资源。这些消费事实决定[增量规格](specs/vulkan-device-profile/spec.md)的准入条件。

## Goals / Non-Goals

- 让 Platform 能从同一物理设备的查询事实生成可执行的单队列请求，并把创建结果交回同一套判定逻辑。区分基础设备、具体窗口条件和单项资源能力，保留受限项的原因。
- 只在开发验证消费者中临时创建原生对象，覆盖真实 surface 查询、最小设备和时间线信号。产品的长期所有权、交换链和取消协议留给 T02。T01 不提供空壳 Device、CommandList 或伪造的功能查询。
- 不改主循环、编辑器、Shader 包、业务算法、OpenGL 默认行为或设备选择策略。T03–T08 的资源分配、原生命令实现、视觉和性能结论均不在此处验收。

## Decisions

### 1. 按使用范围移植，保持原生依赖单向

沿用 [RHI 映射规则](../../../../RHI/README.md)和[固定源码索引](../../../../Docs/Reference/NVRHI/SourceIndex.md#na)。记录 NVRHI `6b96fb03e07539f08327aea76c56d55f1de9d906` 的原路径、文件 SHA-256 及换行口径、目标路径或后续归属、MIT 通知、机械改名与逐项行为差异。开发核对使用实际留存字节，注明与上游 blob 的关系。参考目录始终只读，不设置构建期哈希门禁。

| 参考输入 | 本次决定与后续归属 |
|---|---|
| `include/nvrhi/vulkan.h`、`vulkan-backend.h`、`vulkan-device.cpp` | `Physara::RHI::Vulkan` 的 `RHI/Vulkan.hpp` 与 `RHI/Vulkan/` 只落地本次需要的查询、请求及启用事实。上游 `graphicsQueueIndex` 表达族索引，保留与族内队列下标的区别。后续 Device 包装借用原生对象 |
| `vulkan-constants.cpp`、`vulkan-texture.cpp`、`vulkan-buffer.cpp`、`vulkan-allocator.cpp`、`vulkan-staging-texture.cpp` | 复用本次所需格式映射，明确 T03 资源、内存与视图，T05 staging 传输及可见性 |
| `vulkan-resource-bindings.cpp`、`vulkan-shader.cpp`、`vulkan-graphics.cpp`、`vulkan-compute.cpp` | 提取布局及动态渲染所需条件。T04 实现 descriptor、Shader 与 Pipeline，T05 实现绘制和调度 |
| `vulkan-commandlist.cpp`、`vulkan-state-tracking.cpp`、`vulkan-queue.cpp`、`vulkan-upload.cpp`、`vulkan-queries.cpp`、`src/common/versioning.h` | 确认 Barrier2、时间线和提交前提。正式录制、保活、查询及回收由 T05 承接 |
| `vulkan-raytracing.cpp`、`vulkan-meshlets.cpp` 和可选 SDK 路径 | 保留公共声明，排除对应实现、扩展请求和无消费者的依赖 |

新增独立静态目标 `PhysaraRHIVulkan`，只依赖通用 RHI 与所需原生头。私有宿主接入经 Platform 消费，GLFW、窗口和业务类型不反向进入后端。原生头仅沿确实需要解析 `Vulkan.hpp` 的目标传播。保持单独 `add_subdirectory(RHI)` 无原生依赖。完整编译上游会同时引入未采用的扩展和第二套公共符号，故逐项移植。

### 2. 离线头文件与动态分发分开管理

建议锁定 [Vulkan-Headers v1.4.357](https://github.com/KhronosGroup/Vulkan-Headers/tree/v1.4.357)，实施时记录对应 commit 和实际文件摘要。T01 采用 C 入口与 `VK_NO_PROTOTYPES`，只保留实际传递头（含所需 `vk_video`）、许可和通知。在 [ThirdParty 清单](../../../../ThirdParty/README.md)登记生成头来源、裁剪和可重复取得方式。引入 Vulkan-Hpp 的时间随首个真实 C++ 绑定消费者确定。头版本不提高最低设备版本。

复用 [现有 GLFW 加载路径](../../../../ThirdParty/glfw/src/vulkan.c)。Platform 在需要 Vulkan 时取得系统 loader 分发入口、所需实例扩展和 surface 事实，后端按全局、实例、设备三级解析必需函数。入口寿命受所属原生对象及 loader 约束，不跨设备缓存。固定 [vulkan-device.cpp](../../../../ThirdParty/nvrhi/src/vulkan/vulkan-device.cpp) 的默认动态分发初始化受共享库宏保护，静态目标不能依赖该分支。避免直接链接 SDK 导入库导致缺 loader 时连 GL 入口都无法启动。系统运行时、驱动与开发期可选验证层的要求分别写入[构建说明](../../../../Docs/Build.md)，不随产品复制本机 SDK。

### 3. 由查询事实生成最小请求，成功后才发布启用结果

1. Platform 提供 loader 与实例、逐设备身份、当前 surface 及其查询结果。查询保留 API 版本、设备与驱动标识、可用 UUID、队列族、内存属性、扩展、feature 及 limits。枚举序号只标识本次记录。缺项、查询错误、未查询分别表达，失败保留操作、可用的原生结果码和有界原因。
2. 选择 Vulkan 1.3 核心路径。固定上游使用 `beginRendering`、`pipelineBarrier2`、timeline semaphore，采用核心入口可避免维护较低版本的扩展别名组合。分别核实可用 API、实例请求与设备版本。一个非空族满足 Graphics、Compute 及其可用传输操作。窗口验证额外要求该族对所给 surface 可呈现、GLFW 所需实例扩展及 `VK_KHR_swapchain`。设备只请求该族的一条队列，族内下标为 0。没有 surface 的结论不得外推。所有族均不支持时，保留设备侧结果并停止窗口探查，避免调用[以 surface 支持为前提的查询](https://docs.vulkan.org/refpages/latest/refpages/source/vkGetPhysicalDeviceSurfaceCapabilitiesKHR.html)。
3. 查询链和[创建链](https://docs.vulkan.org/refpages/latest/refpages/source/VkDeviceCreateInfo.html)分开构造。创建链从关闭状态按需填入 1.2 的 `timelineSemaphore`、1.3 的 `dynamicRendering` 和 `synchronization2`，以及 [multiDrawIndirect](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdDrawIndexedIndirect.html) 和 [drawIndirectFirstInstance](https://docs.vulkan.org/refpages/latest/refpages/source/VkDrawIndexedIndirectCommand.html)。[透明合成](../../../../Engine/Renderer/Materials/StaticGpu.cpp)同时混合 HDR 和写入不混合的 TAA 整数标记，基础设备还需 [independentBlend](https://docs.vulkan.org/refpages/latest/refpages/source/VkPipelineColorBlendStateCreateInfo.html)。窗口与纯设备请求都保留这一渲染需求。依据实际 Shader 能力和状态确定附加位，例如确需扩展 storage 格式时核对 `shaderStorageImageExtendedFormats`。不可把支持链原样提交，也不因材质各向异性参数自动启用采样器特性。固定数量的间接绘制不要求间接计数缓冲。
4. 拥有型请求保存选择依据和启用清单，原生结构指针限于创建调用。创建成功后用**该次实际传入**的请求与取得的设备、队列和分发入口确认结果。事后查询物理设备无法还原启用集合。失败撤销本次发布资格，借入对象仍归原 owner，按取得顺序逆向释放自有对象。正式 RHI 功能支持仍需后续实现与操作证据。

[上游队列](../../../../ThirdParty/nvrhi/src/vulkan/vulkan-queue.cpp)使用 `VkSubmitInfo` 配合时间线值。T01 由临时消费者在所选队列提交一次仅含时间线信号的工作，从初值 0 到目标 1，检查提交返回值、有限等待和完成值。分别验证可解析动态渲染和同步 2 的核心入口。无需提前实现图形命令。失败编号不进入等待或正常完成记录，已接受但尚未确认的工作由该消费者安全收拢。

### 4. 用真实用途确定设备下限

后端只处理原生查询与 RHI 值。由开发验证消费者按以下现有输入组合要求，记录每项来源、必要用途、所需值、实测值和结论，避免在 RHI 中复制业务角色表。基础通过需要覆盖下列现有角色，按实际尺寸、规模和可选请求报告适用范围。硬件有更大容量时也不扩大产品范围。

| 消费者 | 必须区分的条件 |
|---|---|
| [窗口与 UI](../../../../Editor/ImGui/UiRenderer.cpp)、[窗口截图](../../../../Runtime/ScreenshotReadbacks.cpp) | 直接目标候选为 `R8G8B8A8_SRGB` 配 `SRGB_NONLINEAR`，颜色附件、线性合成所需混合、初始化传输目的和截图传输源。分开核对普通图像与 surface 用途、范围和实际支持的呈现模式。仅 BGRA 或缺用途时报告直连方案受限，不静默换序或二次编码 |
| [核心 GBuffer](../../../../Engine/Renderer/Paths/Forward.hpp)、[三路径准备](../../../../Engine/Renderer/Paths/Forward.cpp) | 同时 4 个颜色输出 `SRGBA8_UNORM / RGBA16_FLOAT / R11G11B10_FLOAT / R16_UINT` 与 D32。区分整数 fetch、浮点采样、只读深度联合采样、清除和对应传输。HDR 合成另核对混合、读回及折射背景逐级过滤所需能力 |
| [运行时图能力](../../../../Runtime/Frame.cpp)、[基线格式证据](../2026-12-11-verify-opengl-baseline-conformance/tasks.md#format-minimum-r2) | 材质和 UI 上传用 RGBA8 与 sRGB。按角色检查 R16_FLOAT、R8_UNORM、RG32_FLOAT、RGBA32_FLOAT、R32_FLOAT、TAA 的 R8_UINT、拾取的 R32_UINT。RGBA32_FLOAT 环境 cube 核对六面与实际 mip，D32 阴影数组核对[当前预算](../../../../Engine/Renderer/Lighting/ShadowPlan.hpp)内的层及边长 |
| [静态顶点与拾取](../../../../Engine/Renderer/Materials/StaticGpu.cpp)、UI | 独立查顶点格式及输入限制，覆盖 RG/RGB/RGBA32_FLOAT、RG32_UINT 实例流和 RGBA8_UNORM。按批次检查索引、首实例、`maxDrawIndirectCount`，不以可分配 Buffer 字节数推断可绘制条数 |
| [计算合同](../../../../Engine/Shader/Interface/README.md)与图的存储用途 | 按固定工作组尺寸、总 invocation 和调度规模核对。R32_FLOAT、R32_UINT、RGBA8_UNORM、RGBA16_FLOAT 的 2D 与数组按请求区分 storage 读、写和原子。基础计算能力独立检查，未用的可选格式和原子能力不抬高普通图形路径下限 |

普通图像先取格式特性，再按[具体格式与用途查询](https://docs.vulkan.org/refpages/latest/refpages/source/vkGetPhysicalDeviceImageFormatProperties2.html)核对类型、tiling、flags、usage 的组合和返回的 extent、mip、层、样本集合。cube 核对兼容标志。以单样本需求检查各附件与设备样本集合的交集。窗口还取实际 surface 限制。先拒绝[深度线性 blit](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdBlitImage.html) 和多样本线性采样。仅在消费者确需时要求线性过滤、混合或 blit，不能把所有角色的用途并到一张假想纹理上。[深度层级](../../../../Engine/Renderer/Paths/ScreenInputs.cpp)按所选最高 mip 加一查询 R32_FLOAT，逐 texel 读与过滤分开。阴影按边长、层数和字节预算的交集检查，超预算观察与可选操作各自记录，均不影响基础提交。

### 5. 限额按实际布局和使用阶段结算

[编译器](../../../../Engine/Shader/Compiler.cpp)继续生成 Vulkan 1.1 目标的 SPIR-V 1.3。按 [RHI 偏移](../../../../RHI/RHI.hpp)保持 t/s/b/u 分别为 0/128/256/384，set 0–3 需要至少 4 个位置，保留空洞。用[生成布局](../../../../Engine/Shader/Interface.cpp)与具体角色过滤后的布局核对[每阶段及所有集合的描述符限额](https://docs.vulkan.org/refpages/latest/refpages/source/VkPipelineLayoutCreateInfo.html)，另核对实际 IR 接口和每阶段资源总量。逐包统计同一个片元阶段活动存储资源与输出之和，取本配置峰值与设备的 `maxFragmentCombinedOutputResources` 比较。GL 活动采样对数不能用作 Vulkan 描述符下限。

[StaticForward](../../../../Engine/Shader/Interface/StaticForward.json) 的 set 2 含 17 个纹理、17 个采样器、1 个结构化缓冲。布局可见性取集合并集。与含环境采样器及折射采样器的 set 3 组合时，片元可见采样器合计 19。用这个实际组合检查 19/18 边界，其余类型按对应角色有效布局核对。对互斥角色取各自需求，不把所有变体相加。

核对常量及结构化缓冲范围、动态 UBO 数量和对齐、[图子区间规则](../../../../Engine/Renderer/RenderGraph/GraphPlanUses.cpp)及公共 push 上限。设备动态限制与公共 256 字节常量子区间约束各自生效。场景缓冲 64 MiB 的逻辑预算不等于每次绑定范围。基础 Shader 包仍不引入 push constant。内存记录实际类型与 flags、`nonCoherentAtomSize`，计时记录所选族的有效位数及周期，不据此宣称已有映射或 GPU 计时结果。

## Risks / Trade-offs

- [来源差异被遗漏] → T01 在移植记录明确列出[架构 7.8](../../../../Docs/Architecture/RHI.md#vulkan)的四项必要适配。T03/T05 落实非 coherent 映射对齐、flush/invalidate 和主机顺序。T05 确保 copy 独立退出 rendering，设备丢失锁存 Fatal 且失败编号不发布、不等待，保持单线程录制并记录 VCB 搜索游标的并发限制。
- [跨帧内容丢失] → [上游 Common 映射](../../../../ThirdParty/nvrhi/src/vulkan/vulkan-constants.cpp)为 `UNDEFINED`，[材质](../../../../Engine/Renderer/Materials/StaticGpu.hpp)和 [UI](../../../../Editor/ImGui/UiTextures.cpp)却会恢复 Common 并继续读取。[布局规则](https://docs.vulkan.org/refpages/latest/refpages/source/VkImageMemoryBarrier2.html)禁止普通布局转换以此为新布局。T03/T05 须区分首次未定义和保留内容的物理前态，并以跨帧局部更新读回验证。T01 只登记差异。
- [实机覆盖不足] → 探索时 Intel 与 NVIDIA 原生驱动均枚举出基础功能，只有后者报告 swapchain maintenance1，两者均未枚举非 coherent 主机可见类型。保留原生与转译驱动身份，按本次实际枚举更新。T02 另证[呈现退休](https://docs.vulkan.org/guide/latest/swapchain_semaphore_reuse.html)，T05 未取到对应硬件证据时保留缺口。探查输出不作验收回执。
- [构建输入漂移] → [Shader 指纹](../../../../Engine/Shader/CMakeLists.txt)包含根及 ThirdParty 的 CMake 文件。接入后按新指纹构建并核对配套包，保留 ABI 与旧缓存失效的区别，不放宽指纹或沿用旧程序证明回归。

## Migration Plan

按来源与构建、设备请求、消费者限额、原生验证的顺序接入。保留当前 GL 入口，T02 直接消费已验证的请求和拒因。若需回退，撤回本次专属目标、私有依赖和对应说明，按恢复后的指纹重建 GL 消费者。无场景、资源或配置格式迁移。
