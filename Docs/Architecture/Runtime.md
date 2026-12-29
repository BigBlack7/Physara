# 第一篇 · 系统与启动

[全书目录](../Architecture.md) · 下篇 [编辑与场景](Scene.md)

**一帧如何从编辑器走到屏幕，谁持有设备和长期对象？**

[数据流](#data-flow) · [所有权](#owners) · [模块依赖](#modules) · [坐标和单位](#conventions) · [主循环](#frame-flow) · [Shader 构建](#shader-build) · [设备创建](#platform-start)

<a id="overview"></a>
## 0. 一帧的全貌

打开参考场景，把方向光照度减半。编辑器可能先显示新数值，再显示变暗的球体。两件事发生在不同边界。前者来自已接受的编辑事务，后者还需要新的场景快照、灯表、绘制命令和一次有效输出。本书沿这条路径介绍 Physara。

Physara 面向静态场景。模型提供只读的网格和材质，场景保存实例、层级和编辑结果。相机可以移动，灯光和物体可以编辑。系统以版本变化处理内容编辑，使用相机重投影处理连续取景。没有动画播放、蒙皮、Morph 或逐物体运动管线。

<a id="data-flow"></a>
### 0.1 从输入到输出

```mermaid
flowchart TD
    W["Platform · 窗口与输入"] --> E["EditorSession · 布局与编辑事务"]
    A["AssetManager · 已发布的 CPU 资产"] --> E
    E --> S["Scene · 层级、实例、灯光"]
    S --> F["SceneFrame · 只读场景快照"]
    E --> V["View · 相机与画面请求"]
    F --> P["每个 View 的可见集、灯表、绘制与上传"]
    V --> P
    P --> G["RenderGraph · 声明、编译与执行"]
    E -->|"叠加和 UI 请求"| G
    G --> R["RHI · OpenGL 或 Vulkan"]
    R --> O["视图颜色、编辑器合成与窗口目标"]
    O --> H["DeviceHost · 提交与呈现"]
    H --> C["完成、读回与回收"]
    C -->|"下一轮可见的结果"| E
```

图中箭头表达数据依赖。CPU 组织工作时 GPU 可以仍在处理前一次提交。编辑器负责形成编辑意图，也负责将准备好的视图颜色合成到窗口。场景没有有效新输出时，窗口仍可能显示旧图或诊断信息。

<a id="owners"></a>
### 0.2 先看谁能修改状态

| 状态 | 谁写入 | 交给下游的内容 |
|---|---|---|
| 窗口、事件、原生呈现 | [DeviceHost](../../Platform/DeviceHost.hpp) | 每轮输入与一次取得的呈现目标 |
| 模型、纹理、环境 | [AssetManager](../../Engine/Asset/AssetManager.hpp) | 可固定的不可变 CPU 版本 |
| 活动文档与编辑历史 | [EditorSession](../../Editor/Session/EditorSession.hpp) | 当前 Scene 借用、事务结果与界面请求 |
| 实体、层级、实例覆盖 | [Scene](../../Engine/Scene/Scene.hpp) | 编辑后的值、身份和变更集合 |
| 相机、请求、最近接受的输出 | [View](../../Engine/Renderer/View.hpp) | 各路独立的配置、相机和历史依据 |
| 设备级渲染资源 | [ForwardRenderer](../../Engine/Renderer/Paths/Forward.hpp) | 各路径可用的程序、几何、材质及照明资源 |
| 本次准备与图 | [Runtime 帧槽](../../Runtime/Frame.hpp) | 快照、工作集、帧内引用与临时空间 |
| 可复用的图存储 | [GraphResourcePool](../../Engine/Renderer/RenderGraph/GraphResourcePool.hpp) | 受预算、内容保留和完成条件约束的物理对象 |

`ForwardRenderer` 的名称保留了最早的 Forward 路径。今天它负责三条不透明路径和共享后段。要追踪 Deferred，可从[路径选择](Frame.md#paths)进入同一实现。

<a id="modules"></a>
### 0.3 工程边界

从[根工程](../../CMakeLists.txt)看依赖方向，从 [Runtime](../../Runtime/CMakeLists.txt) 看对象如何组合。下表只列影响模块边界的依赖。

| 层次 | 模块 | 可见范围 |
|---|---|---|
| 基础 | [Core](../../Engine/Core/) | 身份、作业、文件、诊断和帧内存，不持有业务对象 |
| 场景 | [Asset](../../Engine/Asset/CMakeLists.txt) → Core，[Scene](../../Engine/Scene/CMakeLists.txt) → Asset | 只处理 CPU 数据，不依赖 RHI |
| 设备 | [RHI](../../RHI/CMakeLists.txt)、[共享反射](../../RHI/Spirv/CMakeLists.txt)、[OpenGL](../../RHI/OpenGL/CMakeLists.txt)、[Vulkan](../../RHI/Vulkan/CMakeLists.txt) | 后端实现公共接口，窗口所有权留在 Platform |
| 宿主 | [Platform](../../Platform/CMakeLists.txt) → Core、RHI | 私有接入 GLFW 与两个后端，暴露窗口值和受限互操作 |
| 渲染 | [Shader](../../Engine/Shader/CMakeLists.txt)、[RenderGraph](../../Engine/Renderer/RenderGraph/CMakeLists.txt)、[Renderer](../../Engine/CMakeLists.txt) | 消费公共设备、场景与程序包，不依赖窗口和编辑器 |
| 交互 | [Editor](../../Editor/CMakeLists.txt) → Platform、Renderer、RHI | 消费输入和视图，管理文档与 UI，封装 ImGui、Gizmo 和 JSON |
| 装配 | [Runtime](../../Runtime/Main.cpp) | 组织输入、准备、图执行、提交和关闭 |

<a id="locate"></a>
### 0.4 从现象定位代码

- 视口没有变化时，先看[请求和接受状态](Scene.md#viewport-input)，再查[准备与切换](Frame.md#plan-readiness)。旧颜色可以合法保留。
- 图中资源已声明却没有执行，先看[活性与出口](Frame.md#graph-compile)。只有存活的工作才需要物理资源。
- 截图和窗口不同，先区分[截图对应的三个阶段](Lifetime.md#readbacks)，再看[输出编码](Output.md#display-output)。

<a id="conventions"></a>
### 0.5 全局约定

| 量 | 约定 | 容易混淆的边界 |
|---|---|---|
| 场景与矩阵 | 米、右手系、+Y 向上，相机局部看向 −Z。列向量、列主序，`clipFromView` 表示从视空间到裁剪空间 | 编辑器角度与内部角度，毫米制镜头与米制场景 |
| 主相机深度 | NDC 深度 [0, 1]，Reverse-Z 近处为 1，清为 0 | 远平面也可能写出 0，覆盖另判。阴影使用[独立约定](Shading.md#shadows) |
| 像素与方向 | 左上为原点。NDC 到 UV 为 `(0.5x + 0.5, 0.5 − 0.5y)` | GL 采用左上角裁剪控制，Vulkan 使用负高度视口。两端各自转换正面绕序 |
| 颜色 | 颜色纹理解码为线性值，参数、法线和深度按数据读取 | 工作 HDR 带预曝光。显示映射输出显示线性值，sRGB 存储按边界编解码 |
| 时间与身份 | 时间计算用秒，报告注明单位。事件序号、实体代、图版本、提交票据各有用途 | 同一帧号不能证明工作完成，也无法识别另一个 View |

<a id="frame-flow"></a>
### 0.6 主循环

[RunEditor](../../Runtime/Main.cpp) 按宿主轮次运行。一次轮询可以没有提交，同一次提交也可以包含多个视图。

1. 轮询事件，先处理关闭意图与上次完成结果。发布 CPU 资产，推进场景文件事务，必要时重新取得活动 Scene。
2. 尝试取得可用的窗口目标。编辑器继续处理输入、完成布局和领域编辑。旧拾取与截图在本轮选择、取消和文档变化生效后再消费。
3. 合并场景变化。若窗口挂起或槽忙，让 CPU 工作继续推进，按原因等待，避免覆盖尚未完成的帧数据。
4. 有目标时，由 [RenderFrame](../../Runtime/Frame.cpp) 冻结场景、准备主视图和可选离屏视图，声明、编译并执行整帧图。
5. 宿主提交并交付窗口。运行时根据真实回执分别处理[输出接受](Lifetime.md#history-commit)、[呈现](Output.md#present)和[资源回收](Lifetime.md#retirement)。

图在录制前被拒绝时可以另建一张安全 UI 图。已经执行了部分命令则要按后端协议收拢，不能在半帧后接一段临时绘制。取得目标后提前退出也要归还其凭据。[帧槽规格](../../openspec/specs/frame-slot-lifecycle/spec.md) · [运行时规格](../../openspec/specs/runtime-lifecycle/spec.md)

<a id="stage-1"></a>
## 1. 从构建到第一帧

<a id="build"></a>
### 1.1 可重建的输入

构建分为第三方源码、第一方模块、Shader 生成和产品装配。配置使用仓库已收录的源码与固定生成输入。第三方快照的来源和裁剪依据见[依赖清单](../../ThirdParty/README.md)。NVRHI 仅作对照，执行的设备代码在 Physara 的 RHI 中。

安装从同一配置取得可执行文件、完整产品角色集合、授权参考场景和离线说明。程序依自身路径查找资源。命令和环境条件见[构建与安装](../Build.md#runtime-install)，支持边界见[项目基线](../../openspec/specs/project-baseline/spec.md)。

<a id="core"></a>
### 1.2 Core 中的 Identity、Jobs 与帧内存

[Identity](../../Engine/Core/Identity.hpp) 以类型区分领域，以索引和非零代号区分一次占用。代号不回绕。它能回答“是否还是原对象”，对象是否仍活着由持有者保证。

[Jobs](../../Engine/Core/Jobs.hpp) 将有界的工作与完成结果交给各自的所有者。后台作业持有完成处理所需的数据，由发起方决定何时发布、取消或丢弃。帧内连续存储由 [FrameArena](../../Engine/Core/FrameArena.hpp) 提供，跨帧结果另行持有。[Diagnostics](../../Engine/Core/Diagnostics.hpp) 保留有界诊断并报告丢失。

<a id="shader-build"></a>
### 1.3 同一份声明如何到达两端

[声明](../../Engine/Shader/Interface/README.md)定义字段、资源和阶段接口。生成器据此形成 C++ 布局、绑定描述与 GLSL 声明。编译器追踪源依赖，将程序编成统一的 Vulkan 语义 SPIR-V，并核对最终反射。两端从同一份程序包出发。

| 核对问题 | 依据 |
|---|---|
| CPU 与 Shader 能否交换数据 | 生成的 ABI 身份，包括布局、资源与阶段接口 |
| 是否可以复用某份编译结果 | 源与传递依赖、声明、选项和实际工具指纹 |
| 运行时需要哪些组合 | [产品变体目录](../../Engine/Shader/ProductVariants.cpp)与当前角色，连续材质参数走数据 |
| 能否在本设备绘制 | [程序包读取](../../Engine/Shader/RhiProgram.hpp)、活动绑定和原生管线准备 |

新增角色必须同时考虑生成、装配、安装和[热重载](Frame.md#plan-readiness)。由构建目标推导交付集合，避免再维护一个包数量常量。[构建规格](../../openspec/specs/shader-build/spec.md)

<a id="runtime"></a>
### 1.4 Runtime 如何装配 Scene 和 View

[wmain](../../Runtime/Main.cpp) 解析参数，创建诊断与选定的宿主。[资源定位](../../Runtime/Resources.cpp)从实际 exe 目录取得程序包与图标。显式项目优先。开发构建从随配置生成的定位信息取得源码项目，安装副本以本配置的 exe 目录为默认项目。热重载观察显式源码，临时目录归程序。`RunProduct` 创建共享图资源池、资产服务、空场景与主 View，将场景交给编辑会话，再准备设备级渲染器。交互与采样共用这套装配。

[目录选择](../../Platform/FolderPicker.cpp)在宿主线程、两轮呈现之间进行。Runtime 持有活动资产服务，[项目切换](Scene.md#asset-persistence)发布后重新取得借用。个人设置、截图各按本机目录处理。固定采样锁定启动项目，独立于个人最近记录，报告中的项目根、场景及程序身份取自同一轮运行。

基础 UI 必须能初始化。场景角色按实际请求准备，缺包可能在第一次受光预览才暴露。可搬移产品因此需要核对完整安装内容。

<a id="platform-start"></a>
### 1.5 一个宿主，两种设备路径

[DeviceHost::Create](../../Platform/DeviceHost.cpp) 按启动时的选择分派。默认 OpenGL，显式选择 Vulkan 时保留该后端的失败原因。两端都先确认实际硬件和窗口准入，合格独显优先。[选卡规则](../Build.md#gpu-selection)

- OpenGL 在 [WGL 宿主](../../Platform/OpenGLDeviceHost.cpp)中创建并核实上下文，结合硬件清单验证当前适配器。
- Vulkan 通过[动态加载](../../Platform/VulkanLoader.cpp)和[原生宿主](../../Platform/VulkanDeviceHost.cpp)创建实例、表面、设备与交换链。设备可离屏运行仍需单独满足窗口条件。
- 上层借用公共设备和本次取得的目标。Platform 保有原生窗口与呈现寿命，RHI 负责命令执行和提交完成。

两端都在宿主线程遵守创建和退出顺序。窗口标题、尺寸、同步请求和实际结果分开记录。[窗口宿主规格](../../openspec/specs/native-window-host/spec.md)

---

[全书目录](../Architecture.md) · 下篇 [编辑与场景](Scene.md)
