# 第四篇 · 设备与命令

[全书目录](../Architecture.md) · 上篇 [工作集与帧图](Frame.md) · 下篇 [表面与光照](Shading.md)

**同一张图如何在 OpenGL 和 Vulkan 上正确执行？**

[对象](#rhi-objects) · [OpenGL](#opengl) · [上传](#uploads) · [同步](#barriers) · [提交](#command-execution) · [能力](#capabilities) · [Vulkan](#vulkan)

<a id="stage-7"></a>
## 7. 同一个用途，两种执行方式

上一篇的图已经决定某个 Pass 写入深度，后续 Pass 要读取它。图能说明“读哪一版的哪个范围”。到了设备层，还要决定需要什么状态、原生命令何时发出，以及谁保留资源到访问结束。

<a id="rhi"></a>
### 7.1 公共接口与来源

[公共头](../../RHI/RHI.hpp)沿用 NVRHI 的设备、资源、绑定、命令和引用模型。`Physara::RHI` 保留公共接口谱系，Common 处理通用规则，Validation 包装公共调用，后端提供原生实现。窗口和交换链归 Platform。

[移植索引](../../RHI/README.md)保存源映射、许可、改名与非机械适配。研究上游时查 [NVRHI 参考书](../Reference/NVRHI.md)。上游的可选能力与本项目实际开放的功能分别核对。[公共规格](../../openspec/specs/rhi-public-contract/spec.md)

<a id="rhi-objects"></a>
### 7.2 一次绘制需要什么

| 对象 | 表达的事实 | 需要核对的关系 |
|---|---|---|
| Buffer、Texture | 存储的形状和可用角色 | 设备归属、大小、格式、样本与用途 |
| View、Framebuffer | 这次按何种格式解释哪些区间或子资源 | 维度、层级、分量、附件尺寸与兼容性 |
| BindingLayout、BindingSet | 接口位置与实际绑定 | 集合、逻辑槽、阶段、类型、数组元素与资源范围 |
| Shader、Pipeline | 程序、固定状态和相容目标 | 最终 IR、阶段接口、输入布局、活动资源与设备限制 |
| CommandList | 当前录制、动态状态与访问 | 录制阶段、管线和资源是否仍匹配、命令实际消费范围 |

[ValidationDevice](../../RHI/Validation/ValidationDevice.cpp) 和 [ValidationCommandList](../../RHI/Validation/ValidationCommandList.cpp) 在委托前检查可由公共输入决定的约束。原生能力、对象归属、当前录制和实际完成要由底层确认。只有驱动调用成功也不足以证明上层发布了有效图像。

[引用句柄](../../RHI/Resource.hpp)维持 CPU 对象寿命。裸指针按借用处理。GPU 访问另有提交保活。诊断回调、设备和原生环境的寿命要覆盖仍会使用它们的对象。[通用验证规格](../../openspec/specs/rhi-common-validation/spec.md)

<a id="opengl"></a>
### 7.3 OpenGL 如何执行统一的 Shader

[OpenGL 设备](../../RHI/OpenGL/Device.cpp)在有效的 4.6 Core 上下文中建立能力表，使用 `GL_UPPER_LEFT` 和 `GL_ZERO_TO_ONE`。格式能力还要区分目标、采样、附件、传输和存储用途。

程序包中的 SPIR-V 保留逻辑 set 和槽号。纹理和采样器是两个独立的资源，同一纹理可以与不同采样器配对。GL 的纹理单元需要知道实际使用了哪些组合。

1. [共享反射](../../RHI/Spirv/Reflection.cpp) 给出入口、接口和实际活动资源。
2. [BindingPlan](../../RHI/OpenGL/BindingPlan.cpp) 把逻辑绑定映射到有限的 UBO、SSBO、图像和采样单元，逐阶段及合计核对上限。
3. [Lowering](../../RHI/OpenGL/Lowering.cpp) 按计划生成 GLSL，完成采样器组合与内建变量适配。管线准备完成原生编译与链接。
4. 录制时按当前管线解释绑定。同一组逻辑资源换到另一管线，原生映射也可能改变。

[设备资源](../../openspec/specs/opengl-device-resources/spec.md) · [Shader 与管线](../../openspec/specs/opengl-shader-pipelines/spec.md)

<a id="uploads"></a>
### 7.4 上传、动态常量与读回

CPU 交给录制的字节、GPU 实际读取的版本、CPU 日后再使用的临时存储有不同的寿命。运行时先按存活图用途核算容量，设备再为真实操作选择路径。

| 工作 | OpenGL | Vulkan |
|---|---|---|
| 普通缓冲更新 | [小块直接更新或映射区段复制](../../RHI/OpenGL/CommandListUpload.cpp) | [符合条件时内联更新，否则使用录制持有的上传块](../../RHI/Vulkan/CommandBuffers.cpp) |
| 纹理传输 | [按方向和行距使用 PBO 与纹理复制](../../RHI/OpenGL/CommandListStaging.cpp) | [按层级、区域与布局记录图像和缓冲复制](../../RHI/Vulkan/CommandTextures.cpp) |
| 易变常量 | 绑定已写入的对齐版本区间 | 在动态偏移中选择本次写入的物理版本 |
| Push 数据 | 由后端映射到专用常量区间 | 用原生 push constant 范围 |

易变常量允许同一逻辑 Buffer 在不同调用处具有不同内容。版本空间耗尽时须等相应工作释放或报告容量不足。尚未完成的版本不可被下一次写入覆盖。

读回先复制到专用存储，取得提交与完成依据后才读取。按返回行距解释数据，不能以图像宽度猜测实际步幅。[GL 上传](../../openspec/specs/opengl-resource-uploads/spec.md) · [传输](../../openspec/specs/opengl-immediate-transfer/spec.md)

<a id="barriers"></a>
### 7.5 一个同步决策入口

直接调用时，Automatic 模式从操作推导用途。显式状态由调用方按协议提交。执行图时，[GraphRecording](../../RHI/ImmediateGraphics.hpp) 使打开的列表进入 GraphManaged 模式，计划在每个消费点提供用途。后端沿同一套跟踪和发射机制落实要求。

[图的用途映射](../../Engine/Renderer/RenderGraph/GraphPlanUses.cpp)区分附件读写、采样、存储、传输和间接参数。需要清除时先处理清除用途和精确范围，再建立本次普通访问。结束图录制时撤销临时权限和可执行状态，已经发出的命令与引用仍然有效。

<a id="depth-read"></a>
#### 同一块深度从附件变成采样源

公共深度采样请求采用 `ShaderResource | DepthRead`。作为只读深度附件同时采样时保留相容的读取语义。公共跟踪器按声明检查永久状态。后端再按实际图像角色解析访问与布局。仅有采样用途的深度纹理不应被额外要求拥有深度附件用途。

这个例子中有三个独立问题。图负责判定所读内容是否由匹配版本产生，公共层负责判定声明状态是否相容，后端负责选取实际可用的屏障。省略任一层都可能让一个合法描述在使用时失败。

- [OpenGL 访问跟踪](../../RHI/OpenGL/ShaderAccess.cpp)按实际重叠范围和后继消费域处理存储访问。相同的状态枚举仍可能需要内存屏障。
- [Vulkan 同步](../../RHI/Vulkan/Synchronization.cpp)把阶段、访问和布局落实到缓冲区间或图像子资源。按真实提交顺序衔接前次访问与本次首用。
- [公共状态跟踪](../../RHI/Common/StateTracking.cpp)维护初始、临时和永久状态。跟踪元数据提交、内容初始化和 GPU 完成是三个不同的事件。

<a id="command-execution"></a>
### 7.6 录制、执行与提交

产品使用 Graphics 命令列表。`Open` 开始一次录制，设置当前工作需要的状态，执行图，`Close` 结束本次录制，随后由宿主按取得的目标提交。重新打开的逻辑列表可以承载新的物理工作。

**OpenGL** 在有效上下文中即时发出命令。[ContextState](../../RHI/OpenGL/ContextState.cpp) 跳过冗余状态设置，但每次访问仍须满足资源、范围与同步要求。清除、复制和窗口交接若改变状态，要同步更新或失效相应缓存。提交时用 [fence 与 flush](../../RHI/OpenGL/Submission.cpp) 为已发工作建立可追踪的完成点。

**Vulkan** 将操作写进[物理命令缓冲](../../RHI/Vulkan/CommandList.cpp)，在 [Execute](../../RHI/Vulkan/Queue.cpp) 时提交。录制本身不推进完成值。批次、引用和同步信息要一起核对，不能把一次已消费的工作当作可重放模板。

因此两端单独的主机提交耗时不能代表全部 CPU 图形成本。比较时还要看[图执行与等待](Lifetime.md#benchmark)。

[GL 绘制](../../openspec/specs/opengl-immediate-draw/spec.md) · [GL 计算](../../openspec/specs/opengl-immediate-compute/spec.md) · [Vulkan 命令](../../openspec/specs/vulkan-command-execution/spec.md)

<a id="capabilities"></a>
### 7.7 支持范围如何判断

按 **公共接口 → 设备与资源用途 → 实际管线和命令 → 产品配置** 逐层判断。例如某格式可以创建多样本资源，产品仍可能没有该渲染路径、法线解析、历史与透明组合的支持。

| 问题 | 当前边界 |
|---|---|
| 产品如何选择后端 | 启动时选 OpenGL 或 Vulkan，共用同一编辑器与三条路径。没有静默跨后端切换 |
| 计算和传输是否需要其它队列 | 使用 Graphics 路径承载已开放的操作，不依赖独立 Compute / Copy 队列 |
| 材质如何绑定 | 普通有限集合与按角色准备的资源。无 bindless 前提 |
| 能否使用 RT、Mesh、稀疏资源 | 公共类型保留，不在当前开放范围 |
| 基础抗锯齿 | 物理受光下单样本 None、FXAA 和 1:1 HDR TAA。产品未开放 MSAA 路径 |

实际窗口与驱动覆盖见[支持矩阵](../Build.md#backend-support)。具体操作按设备能力和当前消费者判定，失败保留拒绝原因。

<a id="vulkan"></a>
### 7.8 Vulkan 的设备、队列与 Platform 分工

[设备准入](../../RHI/Vulkan/Profile.cpp)依据 Vulkan 1.3 的实际可用能力。产品使用单 Graphics 队列、动态渲染、同步 2 和时间线信号量。窗口还要校验具体 surface、呈现与维护能力。宿主保留实例、逻辑设备和队列的原生寿命。

| 边界 | 执行要点 |
|---|---|
| [资源设备](../../RHI/Vulkan/Device.cpp) | 借入宿主的设备与分发入口。资源、视图、包装和回调借用先结束，再销毁原生环境 |
| [存储与映射](../../RHI/Vulkan/Memory.cpp) | 按实际内存要求和类型分配。非 coherent 写入后刷新，读取前失效，维护范围满足原子粒度和分配边界。两种内存都要求正确的访问顺序 |
| [绑定](../../RHI/Vulkan/Bindings.cpp)与[管线](../../RHI/Vulkan/Pipeline.cpp) | 直接消费经验证的 SPIR-V，保留逻辑集合和槽位。核对活动接口、完整布局、动态偏移与目标格式 |
| [光栅](../../RHI/Vulkan/Graphics.cpp)与[绘制](../../RHI/Vulkan/CommandGraphics.cpp) | 负高度视口与目标空间正面约定一起转换，保留上游已经处理的模型镜像语义 |
| 传输 | 复制前结束不允许该操作的动态渲染作用域，即使没有挂起的状态转换也一样 |
| [呈现](../../Platform/VulkanPresentation.cpp) | 取得凭据只授权指定的图像和录制。区分渲染完成、呈现引擎归还、未使用图像释放与交换链退休 |

设备丢失时保留首个致命诊断，停止发布和提交。失败请求没有可等待的成功编号。窗口重建与取消沿[呈现协议](Output.md#present)处理。

[设备规格](../../openspec/specs/vulkan-device-profile/spec.md) · [资源规格](../../openspec/specs/vulkan-device-resources/spec.md) · [管线规格](../../openspec/specs/vulkan-shader-pipelines/spec.md)

---

[全书目录](../Architecture.md) · 上篇 [工作集与帧图](Frame.md) · 下篇 [表面与光照](Shading.md)
