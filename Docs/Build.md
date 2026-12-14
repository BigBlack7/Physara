# 构建与运行

[开发构建](#developer-build) · [运行参数](#run-options) · [实测范围](#backend-support) · [交付安装](#runtime-install) · [采样](#runtime-benchmark) · [Shader 构建](#shader-build) · [导入](#asset-import) · [场景文件](#scene-files)

已取得运行包时，直接阅读[运行指南](../Runtime/Runtime.md)。本页面向从源码构建、诊断和测量产品的维护者。

<a id="developer-build"></a>
## 构建

需要 Windows x64、Visual Studio 2022 的 MSVC 桌面 C++ 组件、含 `dxgi1_6.h` 和 `dxcore.h` 的 Windows SDK 和 CMake 3.24+。第一方代码使用 C++20。固定依赖和 Shader 生成源码快照随仓库提供，普通配置与构建不下载依赖，不需要 Python 或上游生成器。升级快照见[第三方来源](../ThirdParty/README.md#shader-固定生成源码)。

在仓库根目录运行 PowerShell。

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Debug --parallel
cmake --build build --config Release --parallel
```

可在配置时用 `-DCMAKE_SYSTEM_VERSION=<版本>` 选择已安装的 SDK。构建产物进入指定的 binary 目录。运行需可用的 Windows 图形环境，默认后端要求 OpenGL 4.6 Core 驱动。各路径仍须满足设备的格式、绑定与输出资源限制。

### Vulkan 设备、资源、管线与原生窗口组件

普通构建同时生成 `PhysaraRHIVulkan` 静态库。直接原生消费者链接该目标并包含 `Vulkan.hpp`，通过固定 [Vulkan C 头](../ThirdParty/README.md) 与动态分发访问设备，无需 Vulkan SDK、导入库或网络。单独构建通用 `PhysaraRHI` 不引入原生依赖。`PhysaraPlatform` 私有接入 GLFW 的动态加载入口与[原生 Vulkan 宿主](../Platform/VulkanDeviceHost.hpp)。直接使用该内部宿主的原生消费者需同时链接 `PhysaraPlatform` 与 `PhysaraRHIVulkan`。

Vulkan 探查需要系统 loader 与可用的 Vulkan 1.3 驱动。原生窗口另需 Win32 surface、同族 Graphics/Compute/Present、交换链和可安全退休的呈现路径。当前实现选择 FIFO 和 R8G8B8A8_SRGB / SRGB_NONLINEAR，要求实例支持 VK_KHR_get_surface_capabilities2 及配套 surface_maintenance1，设备支持相应的 KHR 或 EXT swapchain_maintenance1 扩展与特性、呈现 fence 和未用图像释放入口。仅通过设备基础检查的候选仍可能无法创建该窗口。开发诊断可用 Khronos 验证层。外部启用该层时，诊断可能与采样报告共用标准输出，自动读取前应分离层消息。系统运行时、驱动、SDK 和验证层均不从开发机复制进产品。缺加载入口、缺设备能力及窗口条件不符应按各自原因处理。详见 [RHI 能力边界](../RHI/README.md#vulkan-profile)。选择 Vulkan 时还要能为同一设备启用产品光栅状态需要的 depthClamp。Vulkan 使用原物理设备编号记录候选。仅在能力检查确认不支持时，释放已取得对象再沿优先级尝试下一项。查询出错、原生创建失败、设备或表面丢失均会停止。设备选择或窗口准入失败时保留实际拒因，不会自动换到 OpenGL。

资源消费者在 `CreateProfileDevice` 成功后，将原 Adapter、创建记录和长寿命诊断回调传给 `RHI::Vulkan::CreateResourceDevice`。每台逻辑设备仅装配一个资源设备，按需用 `Validation::CreateValidationLayer` 包装。离屏分配和映射无需窗口扩展。原生宿主负责串行调用和收拢最后引用，在全部资源、包装和回调借用结束后销毁设备。资源工厂不会接管实例、队列、设备或交换链。

离屏 Shader、绑定和管线准备使用同一个 Device，无需 surface。使用现有默认光栅状态（关闭深度裁剪）时，规划和创建设备均须显式指定 `Requirements.depthClamp=true`。通过 CMake 目标 `PhysaraRHIVulkan` 链接固定 SPIR-V 校验与反射实现。直接模块输入只需要公共 ShaderDesc 和 canonical 字节，消费现有编译包时另链接 `PhysaraShader`。GL 的 GLSL 转换与驱动链接仍属于 OpenGL 后端。支持范围见[绑定与管线](../RHI/README.md#vulkan-pipelines)。管线创建成功只表明静态准备完成。

离屏执行在装配线程使用默认 Graphics 命令列表，按 Open、录制、Close、ExecuteCommandLists 的顺序推进。调用方在接纳非零提交值前先核对本次错误和持续锁存的 Fatal。读回先录入复制，成功提交后立即设置 Event，后续 Poll 成功再映射并按实际行距读取。由设备 owner 定期执行 RunGarbageCollection。正常退出先停止新录制，确认最后已接受的提交完成并解除所有持有，再销毁原生设备。发生设备丢失时不得等待失败编号，按[失效收拢协议](../RHI/README.md#vulkan-commands)处理。窗口宿主另行负责交换链与呈现退休。产品使用同一编辑器与图执行路径。Vulkan 在第一次取得前装配资源设备和公共校验层，每次合成和呈现使用当前取得的图像。

<a id="gpu-selection"></a>
### Windows 图形设备选择

默认 GL、显式 GL/Vulkan、可见、隐藏与固定输入采样均优先使用硬件独显。同类候选能完整对应系统高性能列表时按偏好降序，平级或缺少可靠顺序时保留原枚举顺序。系统偏好不能保证某个场景的实际速度。没有独显或该后端全部独显均有明确准入拒因时，才允许满足相同要求的核显。CPU、软件实现和未核实设备不能作为退路。

Platform 通过系统 DXGI 清单和可用的 DXCore 属性确认硬件。选择 Vulkan 时核对原生类型、可用的设备 LUID 和节点，按当前窗口执行完整准入。同一 LUID 的硬件分类冲突时，只有能确定排在冲突项之前的独显才可尝试。每次普通拒绝后对剩余候选重新判断。若冲突可能改变首选，包括因缺少名次而恢复原序，就停止并报告双方身份。静态 GLFW 为 exe 导出 NVIDIA 和 AMD 的高性能请求。OpenGL 仍需把当前 WGL 上下文关联到优先设备。优先查 Win32 扩展提供的 LUID 与节点，缺少扩展时只接受硬件像素格式与唯一的精确适配器名称匹配。选择 OpenGL 无需 Vulkan 运行时。

若报 `OpenGL adapter not verified`，请检查失败操作、原生码及 Actual。Unconfirmed 表示未查明的候选可能改变首选，先检查驱动和系统图形组件。若 Required 与 Actual 的 LUID 不同，按下面的路径检查系统分配。在 Windows 设置的「系统 → 屏幕 → 图形」中为错误消息列出的程序选择高性能独显，重启程序。安装、搬移和切换 Debug / Release 会改变程序路径。宿主不改写系统偏好，无法证明高优先级设备不合格时不会直接在低档设备运行。

<a id="backend-support"></a>
### 双后端实测范围

[D18-T08](Developments/D18-Vulkan.md#d18-t08) 在 Windows 11 x64、RTX 4080 Laptop、NVIDIA 621.01 上按以下范围核对。设备型号用于说明实测条件。运行时按能力、呈现条件与实际设备身份准入。

| 范围 | OpenGL | Vulkan |
|---|---|---|
| 窗口门槛 | 4.6 Core、硬件加速、双缓冲、受支持的默认帧缓冲和资源格式。需要 DXGI 清单、DXCore 硬件分类和可核实的 WGL 上下文。 | 系统加载器、[1.3 能力下限](../RHI/README.md#vulkan-profile)、depthClamp、同族图形/计算/呈现与上列窗口扩展。FIFO、R8G8B8A8_SRGB、SRGB_NONLINEAR。 |
| 搬移后的 Debug 与 Release | 无参数及显式 OpenGL，可见编辑器和隐藏窗口均实跑。 | 显式 Vulkan，可见编辑器和隐藏窗口均实跑。 |
| Release 静态场景 | Forward、Forward+、Deferred 各配 None、FXAA、1:1 HDR TAA。三路 None 测量使用交换间隔 1。 | 相同九组均核对有效输出。三路 None 的同卡测量使用 FIFO。 |
| Release 编辑 | 两端分别打开带环境的参考场景，切换物理受光，修改方向光、另存、退出及重开。 | 同左。 |
| 拒绝与恢复 | 受控错误路由和身份不明均拒绝。受控缺 Vulkan 入口时仍可运行。 | 受控缺加载入口、要求关闭同步、无合格硬件或设备丢失时失败，保留原后端。 |
| 资源故障 | 两端均验证缺 EditorUi 启动失败和缺场景角色时采样失败，GL 另验证另存拒写及重试。 | 同一安装合同，使用本配置的资源。 |

九组使用参考场景的静态材质和三灯，移除环境以固定直接光输入。模型扩展、透明等更广的等价性边界见 [D18-T07](Developments/D18-Vulkan.md#d18-t07)。其历史 Intel GL 数据不参与同卡比较。安装配置拒绝和交互式改选恢复沿用 [D17](Developments/D16-D17-EditorAndDelivery.md#d17-exit) 中未改变的检查。仅核显、多个独显的排序和故障回退为受控对照。未在其它型号、仅 EXT 维护扩展的驱动或无开发环境的独立机器上实测，不据此承诺兼容性或速度。

<a id="run-options"></a>
## 运行

```powershell
./build/bin/Debug/Physara.exe
./build/bin/Debug/Physara.exe --help
./build/bin/Debug/Physara.exe --hidden --poll-limit=3
./build/bin/Debug/Physara.exe --backend=vulkan --hidden --poll-limit=6
```

Release 入口是 `build/bin/Release/Physara.exe`。可见与隐藏模式使用同一真实宿主、RHI 和编辑器。开发构建的资源根是当前 exe 所在目录，请按[资产登记](../Assets/README.md#forward-参考场景)放入所需素材，或使用已含参考输入的[安装副本](#runtime-install)。

| 选项 | 含义 |
|---|---|
| `--help` | 显示用法后退出, 无需创建 Diagnostics 或初始化原生库。其余参数仍须通过语法检查 |
| `--backend=opengl` / `--backend=vulkan` | 只选择一次，区分大小写。省略时使用 OpenGL，无需可用的 Vulkan 运行时 |
| `--hidden` | 创建隐藏窗口，仍需真实窗口和呈现能力 |
| `--screen-timing` | 启动时开启屏幕效果、TAA、DoF 和 Bloom 的 GPU 分项采集，记录写入标准输出。也可在 `View > Frame Statistics` 通过 `Capture screen GPU timings to stdout` 启停。 |
| `--width=N` / `--height=N` | 十进制无符号 32 位逻辑尺寸, 默认 1280×720。零值或超过原生 int 范围由宿主配置校验拒绝 |
| `--poll-limit=N` | 成功消费指定次数的 poll 后退出。N 为正的无符号 64 位整数 |
| `--shader-source-root=<checkout>` | 从指定工作区的绝对路径显式启用产品 Shader 的开发热重载 |
| `--benchmark-scene=Assets/Scenes/<name>.scene.json` | 从程序资源根打开指定场景，进入固定输入采样 |
| `--benchmark-warmup=N` / `--benchmark-samples=N` | 合格预热帧数与采样帧数，均为 1 至 10,000 的十进制整数 |
| `--benchmark-vsync=0` / `--benchmark-vsync=1` | OpenGL 核对实际交换区间。Vulkan 仅支持同步请求 1，按实际 FIFO 确认，报告的 WGL 区间为空 |

选项不可重复。未知选项、位置参数、符号、空值、尾随字符、溢出和零 poll limit 属于参数错误.

在启用 Shader 热重载的会话中保存 `Shaders` 或 `Engine/Shader/Interface` 下的文件。可在 `View > Resources` 查看 Active 代、当前请求、Pending 或 Failed、原始编译位置和准备额度。失败时视图继续使用有效计划或上次接受的画面。调整 CPU 接口布局后使用普通产品构建生成配套消费者。

| 返回码 | 含义 |
|---|---|
| 0 | 帮助、正常关闭、达到 poll limit，或成功完成采样、关闭和报告输出 |
| 1 | Diagnostics、宿主或 Editor 创建失败，必需基础 UI 初始化失败，运行或关闭失败，或采样取消、超时、失配或报告输出失败。stderr 提供有界诊断 |
| 2 | 参数语法错误, 在原生初始化前退出 |

<a id="runtime-install"></a>
## 构建可搬移的双后端运行包

在仓库根目录打开 PowerShell。另选空的构建目录，保留上面的开发构建。使用同一套 Windows x64、Visual Studio 2022 和 SDK，依赖与 Shader 输入均来自仓库。单引号让 PowerShell 原样传递按配置选择静态 MSVC 运行库的表达式。

```powershell
cmake -S . -B build/package/product -G "Visual Studio 17 2022" -A x64 '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded$<$<CONFIG:Debug>:Debug>'
cmake --build build/package/product --config Debug --target Physara
cmake --build build/package/product --config Release --target Physara
cmake --install build/package/product --config Debug --prefix build/package/stage/Debug
cmake --install build/package/product --config Release --prefix build/package/stage/Release
```

每个配置使用一个**新的空前缀**，不要覆盖已有工作区。可以只构建和安装所需配置。安装前先完成对应配置的构建，缺少任何正式包时按出现的文件名检查构建日志，重建该配置后换新前缀重试。安装入口仅接受该构建树实际生成的 Debug 或 Release 配置，拒绝普通开发树的动态 CRT。自定义程序输出目录若改变从 exe 到 Shader 的相对路径，请另建使用默认目录的交付树。开发构建仍可使用自己的输出目录。

将整个 Release 前缀复制到用户可写的位置，从任意工作目录运行其中的 `bin/Release/Physara.exe`。Debug 前缀用于开发机验证，入口为 `bin/Debug/Physara.exe`。编译工具和旧缓存无需复制。系统须提供 Windows 图形环境和符合所选后端要求的驱动。两种配置各自包含同一套后端入口。运行包使用 [Windows 设备选择](#gpu-selection)，显式 Vulkan 需系统加载器，普通启动使用 OpenGL。

- 保持 `Shaders/<配置>` 相对程序的位置，目录内含 UI 及当前产品所有按需角色的 `.pshader`。启动缺 EditorUi 时查看标准错误。场景角色不可用时保持视口可见，打开 `Frame status` 查看请求路径和原因，恢复同次构建的完整目录。
- `bin/<配置>/Assets` 随附[参考场景及三份依赖](../Assets/README.md#forward-参考场景)。从 `File > Open Scene` 输入 `Assets/Scenes/ForwardReference.scene.json`，选择 `Physical Lighting`，使用 `Save Scene As` 另存。写入失败时检查当前副本的场景目录权限。个人布局和截图保存在用户本地数据目录。
- 普通启动使用二进制包。仅开发热重载需要显式传入 `--shader-source-root`，并允许在 exe 目录创建临时的 `ShaderReload-*`。开发时的接口、源码、依赖记录和构建工具留在原树。随包 `Readme.md` 与 `Licenses/` 提供[用户说明](../Runtime/Runtime.md)和[来源与通知](../Runtime/RuntimeNotices.md)。

<a id="runtime-benchmark"></a>
## 固定输入性能采样

把参考场景及其依赖按原路径放在 exe 同级的 `Assets` 树后，从任意当前目录使用该程序的路径启动。四个 `--benchmark-*` 选项须一起提供，与 `--poll-limit`、`--screen-timing` 和 `--shader-source-root` 互斥。下面的重定向示例使用 PowerShell 7.4 或更新版本的原生字节流。 [参考资产路径和摘要](../Assets/README.md#forward-参考场景)

```powershell
New-Item -ItemType Directory -Force ./build/artifacts/benchmark | Out-Null
& ./build/bin/Release/Physara.exe --width=1280 --height=720 `
    --benchmark-scene=Assets/Scenes/ForwardReference.scene.json `
    --benchmark-warmup=120 --benchmark-samples=240 --benchmark-vsync=0 `
    > ./build/artifacts/benchmark/forward.json
```

场景参数在初始化宿主前核对项目相对目录与 `.scene.json` 后缀。非法路径语法退出 2，路径合法但文件缺失或损坏时由场景文档入口报告并退出 1。Windows 路径按原生宽字符打开，报告以 UTF-8 保留请求和实际打开的拼写。

场景文档固定相机、路径、AA 和效果请求。会话使用默认内存工作区、物理受光和正常编辑器合成。`--hidden` 同样使用正式呈现链，报告记录实际可见性、逻辑尺寸、像素和缩放。预热及采样按本轮主 View 的合格新提交和实际窗口交换推进，正常视口叠加必须完成合成。冻结后条件漂移会报告实际原因，窗口关闭会终止本次采样。

报告的 `schemaVersion` 为 `1`。`hostRounds` 按阶段记录槽忙和实际等待，`samples` 按提交和轮次记录 CPU、PresentWait、原生计数及 GPU 状态。整图 GPU 包含编辑器合成，CPU 工作合计包含图声明，UI 子区间单独标记。`summary` 使用毫秒，分别提供出现次数、中位数和最近秩 p95。缺失的 GPU 或设备数据以 `null` 和对应状态交付，驻留和池字节使用各 owner 的逻辑或估计口径。对照运行先核对 `scene`、`build`、`device`、`window`、`view` 及工作集，再结合匹配的画质证据。 [运行时测量合同](Architecture.md#benchmark)

`scene.lights` 和 `loadedShaderContentHashes` 来自首次合格交换。运行失败时，`view.lastObserved` 记录最后一次匹配的交换票据、灯表、已装载程序及逐项体积退路。`inputsFromTicket` 标明实际取得这份灯和程序清单的交换票据，其中可以是经核对后复用的首次预热票据。已知零灯写为 `[]`，尚未观察到匹配交换时 `view.lastObserved` 为 `null`。`reason` 保留运行首因，`shutdown` 记录宿主创建、关闭完成、排空重试和最终清理错误。

复测前核对[基准场景、质量判据和有效工作量](Performance/OpenGLQualityCostBaseline.md)。本节演示开发构建。若用安装副本，请替换 exe 路径并保留该安装目录的完整相对布局。

双端比较时两份命令分别加 `--backend=opengl`、`--backend=vulkan`，均使用 `--benchmark-vsync=1`。GL 核对间隔 1，Vulkan 核对 `confirmedPresentMode=FIFO`，其 `confirmedSwapInterval` 为空。不要把上面关闭垂直同步的例子当作 Vulkan 同步对照。

- `device.adapter` 记录本端首选及实际原编号、尝试序号、硬件类别、排序与回退依据。LUID 是本次 Windows 启动周期的十进制字符串，节点掩码和匹配来源用于辨别同名设备。不能仅凭显示器归属判断实际渲染 GPU。
- 版本 1 新增 `samples[].submitMs` 与 `summary.submit`。只测主机提交已准备列表的调用，沿用有效数、median 及最近秩 p95。GL 即时执行的大部分工作可能已经发生在图执行阶段，Vulkan 提交还涉及同步。提交、图外准备和交换均不加进原 CPU 工作五项之和。窗口调用时间不代表呈现引擎归还图像。旧报告没有提交项时该数据不可用。
- `adapterMemory` 在完成有界 GPU 结算、释放设备前，按末个采样票据标记观测阶段。DXGI 的 local、nonLocal 两组分别报告当前进程使用量与系统预算，单位 B。无法归属节点或查询失败时保留原因和空值。该时点的记账量、逻辑图存储和各池的高水位不能相加，也不能直接当作物理显存峰值。

### 分项计时与输出身份

下面的诊断用于交叉核对报告。分项采集与固定输入采样分别运行。

- 在 `View > Frame Statistics` 查看最后正常接受的场景票据、CPU 阶段耗时、图执行区间内实际发出的 Draw、资源绑定、上传笔数和紧密字节、原生 barrier 和 Forward 缓存条目。GPU 以毫秒显示同一图执行区间，包含场景和 UI，结果带原票据。窗口交换耗时单独列出。固定场景的资源安装和标样见 [Forward 参考场景](../Assets/README.md#forward-参考场景)。
- `Frame Statistics` 的不透明附件按已接受 View 列出 D32、工作色和 G0 至 G3 的逻辑字节，预览目标单列。逻辑读写按存活 Pass 声明的整附件范围累加。路由比例按可绘实例表面项计，分别显示 lit 前向扩展和 Unlit 的计数。
- 分项采集默认关闭。开启后，把同一次运行的 CSV 行按提交票据和 View 的 index、generation 关联。各分项依次为 `depth`（共享深度）、`sao`、`contact`、`ssr`（追踪与过滤）和 `history-copy`（历史专有复制）。每项包括自己的控制上传。直接导出既有历史资源时没有复制区间。
  - `screen-view` 依次记录票据、View index/generation、路径、有效矩形 x/y/w/h、有效 AO/接触/SSR 档、反射状态及前驱、深度与反射级数、AO 工作宽/高、历史导出数，以及实际渲染画布宽/高。AO 的 0 表示关闭，1–3 对应 Low 至 High。其余档位与状态沿用 View 枚举。
  - `screen-work` 依次记录票据、View index/generation、分项、执行 Pass 数、取得查询的 Pass 数、状态和首次使用的逻辑纹理/缓冲字节。一个物理槽在不同时间承载两个逻辑资源时分别记账。`culled` 表示无执行区间，`skipped` 表示容量不足，`unavailable` 表示查询不可用，`failed` 表示查询失败，`discarded` 表示该路未发布普通颜色。
  - `screen-pass` 依次记录票据、View index/generation、分项、图内 Pass 下标和查询终态。仅 `ready` 带有效秒数。只有同一分项全部存活 Pass 的区间就绪才可合计。整图的 `screen-graph` 行按原票据输出一次终态。ready 带秒数，skipped、unavailable、failed 的时长字段为空。停止采集后，已发查询仍可按原身份写出。会话正常关闭前最后轮询一次，仍未就绪的已接受区间输出 closed，时长留空。
  - `post-view` 依次记录票据、View index/generation、实际路径与 AA、TAA 状态与样本下标和前驱票据、景深状态、Bloom 状态与档位和层数、渲染布局、显示布局。各布局按画布宽/高及有效矩形 x/y/w/h 记录。TAA 状态为 `off`、`prime` 或 `resolve`，关闭时样本和前驱均为零。路径、AA、景深和 Bloom 数值沿用 View 枚举。
  - `post-work` 和 `post-pass` 的列顺序分别同 `screen-work` 和 `screen-pass`，分项为 `taa`、`dof` 和 `bloom`。各组包含自己声明范围内的存活控制上传和渲染 Pass。DoF 正常执行 1 个专属上传和 6 个渲染 Pass。五层 Bloom 执行 5 个专属上传和 10 个渲染 Pass。首次使用的逻辑字节可与实际分配、图池用量分别核对。同票据、同 View index/generation 的工作行中，取得查询数与执行 Pass 数相等且大于零，并且每个查询都有唯一的 `ready` 终态时，才可将秒数相加作为分项时长。部分就绪的秒数仍能定位到各 Pass。

显示变换与显示前 HDR 比较读取同笔 `ForwardOutput::displayHdr`。生产点按实际生效阶段依次取 Bloom 合成、DoF 合成、稳定 `TaaHdr` 或时域前的 `preTemporalHdr`。无雾时 `preTemporalHdr` 沿用 `composite.hdrColor`。需要同采样栅格的颜色与代表性 D32 时，配对读取 `preTemporalHdr` 和 `composite.depth`。独立表面读取 `opaqueDepth`，SSR 则读取透明前 `ReflectionHdr` 及其配对深度。用同次成功工作的 `source` 核对模式、相机、预曝光和渲染布局。ViewOutput 交付视口显示色，PresentColor 交付含 UI 的窗口色。 [Forward 输出](../Engine/Renderer/Paths/Forward.hpp) · [颜色合同](Architecture.md#display-output)

### 普通帧与资源退休

Runtime 的普通帧将上传、清屏、场景与 UI 合成纳入同一张图。三个槽各自依靠 Event 完成观察复用 CPU 存储与 PresentColor。基础 UI 程序或首个字体上传失败返回 1。窗口复制发生在提交之前，交换等待来自实际交换调用。

主图在执行前失败时，最多重建一张独立安全 UI 图，只确认它实际交付的 UI 更新。视口显示标记过的上次有效输出或失败占位，`Frame status` 保留首因与恢复状态。已经开始执行的失败不会追加安全图或交换无效颜色。可提交的失败前缀沿真实票据保活，目标完成后换代。Fatal、无法可靠关闭、提交或观察，以及末端复制失败进入受控退出。可恢复帧错误本身不改变正常退出码。[失败与恢复合同](../openspec/changes/archive/2026-11-15-handle-frame-graph-failures/proposal.md)

槽全忙时继续处理输入与有限等待。窗口最小化或像素尺寸为零时清理交互并暂停新帧。达到 poll 上限或确认关闭后停止新录制，按[完成与关闭协议](Architecture.md#shutdown)收拢最后一次 GPU 使用。

<a id="shader-build"></a>
## Shader 构建

`PhysaraShader` 负责 CPU 编译和包消费，`PhysaraShaderBuild` 是构建驱动。完整的程序角色以[产品目录](../Engine/Shader/ProductVariants.cpp)、[Renderer 登记](../Engine/CMakeLists.txt)和[基础 UI](../Editor/CMakeLists.txt)为准。安装由[Runtime](../Runtime/CMakeLists.txt)汇总同配置产物，不能依据空编辑器启动时的加载列表裁剪。

### 生成依赖

- 在同一 CMake 作用域先调用 `physara_add_shader_interface(name schema [COMPUTE] [DERIVED])`。`COMPUTE` 增加 Compute.glsl，`DERIVED` 按名称选择同一 schema 中的 IO 变体。
- 再调用 `physara_add_shader_program(name interfaceName program sourceRoot [PRODUCT])`。`PRODUCT` 将产品角色交给驱动校验。生成规则返回 `<name>Package` 路径及 `<name>PackageTarget`。各消费者通过 `add_dependencies` 或 target 依赖共享同一个生成目标。
- 头文件消费者依赖 `PhysaraShaderInterface<name>` 并包含生成根，使用绑定头时链接 PhysaraRHI。编译核心不包含自己的生成物。详见[生成规则](../Engine/Shader/CMakeLists.txt)及[接口与编译约束](../Engine/Shader/Interface/README.md)。

规则将接口写入 `<binary>/Generated/Shader/<Debug|Release>/<name>`, 包写入 `<binary>/Shaders/<Debug|Release>/<name>.pshader`. 全部必要输出、工具/请求依赖和源 DEPFILE 显式声明, 配置间没有共同写入者. 删除必要输出会重新生成, 不变输入不执行 Shader 编译.

驱动提供下列命令, 路径参数由实际消费者指定:

```text
PhysaraShaderBuild generate <schema> <output-directory> <stamp> [io-variant]
PhysaraShaderBuild build <program> <source-root> <interface-root> <package> <depfile> <stamp> [product-role]
PhysaraShaderBuild check <package> <expected-abi>
```

直接调用驱动的 `build` 会编译并核对最终结果。输入路径不能包含目录联接、符号链接等 reparse point。非 main、超出 profile、混合代、损坏包和不可写输出均非零退出。先原子写入 depfile 和 stamp，包最后发布。包是 CMake 首输出及 depfile 左侧目标。辅助文件时间对齐上一成功包，不得提前标记成功。若 stamp 被占用且失败清理未完成，解除占用后必须重试。包内容相同则只刷新求值时间。调用者只在命令成功后使用结果。可传播的异常返回有界 Failure，致命分配失败可使构建进程退出。

### 运行期消费

- [LoadRhiProgram](../Engine/Shader/RhiProgram.hpp) 以包路径和生成的 AbiHash 核对输入，完整交付图形阶段或报告失败。CPU 包可在创建后释放。GL 绑定映射、GLSL 460 编译与链接在准备图形 Pipeline 时发生。`LoadRhiComputeProgram` 校验单 CS，`CreateComputePipeline` 准备后由 Graphics 即时列表设置状态并 Dispatch。见 [RHI 支持范围](../RHI/README.md#opengl-原生消费边界)。
- `StaticCoreGBuffer`、`StaticSurfaceAux` 和 DeferredLighting 族复用 StaticForward 生成接口。按实际受光、环境与阴影需求准备变体。透明合成复用前向颜色程序并使用独立管线状态。[三路径合同](Architecture.md#paths)
- 基础 EditorUi 缺失时启动失败。EditorOverlay 和 StaticSelectionMask 随包交付，按实际叠加及选中覆盖需求使用。有效介质触发 HeightFog，输入是透明后 HDR 与代表性 D32。可选效果无法准备时沿正常颜色旁路并保留原因。[屏幕效果](Architecture.md#surface-effects) · [编辑器输出](Architecture.md#editor-output)

<a id="asset-import"></a>
## CPU 资产导入

[AssetManager](../Engine/Asset/AssetManager.hpp) 使用绝对本地项目根。由 owner 线程提交项目相对路径，在 CPU 输入轮次调用 `PublishCompleted`，再读取请求状态、失败原因及最后有效版本。`CpuReady` 表示 CPU 版本可固定，GPU 驻留由 Renderer 另行确认。首次有效请求才启动作业线程，关闭时停止接单和发布并收拢作业。

| 入口 | 输入与边界 |
|---|---|
| `RequestImage` / `Status` | `Assets/Textures` 或 `Assets/Editor`。标准 PNG 每样本至多 8 位，JPEG 为 8 位，解码到顶部起行的 RGBA8。拒绝 CgBI。按用途区分 sRGB、线性数据及 alpha |
| `RequestEnvironment` / `StatusEnvironment` | `Assets/Environments`。单 part、2:1、scanline RGB(A) OpenEXR，HALF/FLOAT，无压缩、ZIPS、ZIP 或 PIZ。输出顶部起行的线性 Rec.709 RGB，忽略 alpha。缺省色度为 Rec.709/D65，有 `whiteLuminance` 时记录声明的单位白亮度，否则显示相对亮度 |
| `RequestModel` / `StatusModel` | `Assets/Models`。可指定 glTF scene 下标，文件、外部依赖及内嵌图片由同一作业取得。显式刷新用 `InvalidateSource` 后再请求，重新核对依赖，已固定的 `ModelVersion` 可继续使用 |

静态 profile 接受 glTF 2.0 和 GLB 2, 支持三角形、带及扇、UV0/UV1 和核心 metallic-roughness. Scene 实例固定已发布的 CPU 模型记录, GPU 上传由后续渲染准备消费. `PhysaraAsset` 私有链接随仓库提供的 TinyGLTF C11 与 MikkTSpace. `ImportLimits` 约束累计模型输入、解析和几何准备, 像素与几何保有额度覆盖候选和旧版本. MikkTSpace 切线生成要求同一焊接顶点至多有 1024 个面角点, 超限返回 `ModelByteLimit`, 以约束固定实现的递归深度. [导入合同](Architecture.md#asset-import) · [第三方来源](../ThirdParty/README.md)

### 材质与受光范围

单样本 OPAQUE/MASK 材质支持核心 metallic-roughness、IOR/specular 基底，以及清漆、sheen、sheen 加清漆、各向异性、薄膜、薄膜加清漆。每个合法 lit 组合支持实际采样槽的 UV0/UV1 与 `KHR_texture_transform`，以及标准发射强度。Unlit 使用变换后的基色和覆盖。导入按规范拒绝相斥声明，按相应 required 或 optional 合同处理超出当前范围的同材质组合。Inspector 可查询固定源局部降级、当前准备原因和实际接受的颜色角色、路径、Shader 代及票据。[组合范围与验收](../openspec/changes/archive/2026-11-29-verify-opaque-material-combinations/tasks.md#local-capability-results)

单样本 BLEND 支持核心 metallic-roughness 和标准 Unlit。Inspector 可为兼容实例将 `Alpha mode` 设为 BLEND，修改 `Base color (linear RGBA)` 的 A 分量，或恢复继承。覆盖率取基色因子 A、顶点 A 和基色纹理 A 的乘积。`Alpha cutoff` 只用于 MASK。Forward、Forward+ 和 Deferred 共用天空后的透明合成。BLEND 测试可见折射面参与后的深度，无折射时使用最终不透明深度。合成保留目标深度和覆盖标记。受光 BLEND 接收灯光、环境和阴影，透明 Primitive 不产生影图深度。需要扩展着色的 BLEND 在 Inspector 显示受限原因。正常受光帧确认实际参与颜色合成后，Inspector 显示 `Sorted Alpha Blend` 角色和对应票据。[透明合成合同](Architecture.md#transparency)

透明顺序以各 Primitive 的包围盒中心在当前相机中的深度为准，从远到近绘制。同深度按稳定实例身份和源槽排序。相交 Primitive 与同一 Primitive 内的自重叠可能出现排序伪影。

薄壁透射在正常 `Physical Lighting` 中支持核心 metallic-roughness 和 IOR/specular 的 OPAQUE/MASK 实例。Inspector 提供 `Transmission factor` 和 `Transmission texture [linear R]` 的实例覆盖与继承，使用原覆盖模式决定像素是否可见。折射面共用不透明场景和天空的预曝光背景，照明环境补充屏幕采样缺失的部分。Inspector 显示固定源处理结果、当前准备原因和已接受的 `Refractive` 角色及票据。[透明合成合同](Architecture.md#transparency)

有受支持体积配方的静态实例可在 Physical Inspector 编辑 `Dispersion (20/Abbe)` 或恢复继承。显式零关闭实例色散。View Settings 的 `Dispersion quality` 在正常单样本 `Physical Lighting` 中生效，`RGB` 为默认三波段近似，`Single IOR` 使用中心折射率。面板显示当前请求及实际接受的档位和票据。两档共享透明前背景、深度及环境退路，RGB 的出口和吸收按波段分别求值。 [材质模型](Architecture.md#materials)

View Settings 的 `Screen space reflections` 控制主 View 的屏幕空间反射。单样本透视 Physical Lighting 在使用环境照明的不透明表面支持 Low（2 像素步长、最多 64 步）和 High（1 像素步长、最多 128 步）。首个兼容提交建立历史，后续帧按已接受的颜色和深度追踪。面板显示当前原因、有效档位、提交及来源票据。正交相机保留请求并继续使用环境反射。旧 v1 文档缺省 Off。 [屏幕效果](Architecture.md#surface-effects)

### 诊断视图

三条路径的 `Surface Preview` 支持 Reverse-Z 深度、世界着色法线、感知粗糙度与深度层级。深度近端为 1。可在 `Reverse-Z hierarchy` 选择 mip，有效零深度显示为黑色，空白为灰色。Deferred 还提供基色、材质 AO、金属度、预曝光自发光和路由，自发光以 `x / (1 + x)` 显示。保持主视口可见并确认匹配的受光帧。

`Screen AO` 显示最终可见性，白色表示无遮挡。SAO 作用于普通物理受光的不透明环境光照。面板保留最近确认的配置、采样尺寸和票据，预览以 View 帧号关联提交。[屏幕效果合同](Architecture.md#surface-effects)

<a id="scene-files"></a>
## 静态场景文档

正式程序启动时装配空 Scene 和默认主 View。Scene 消费固定的 `ModelVersion`，提供类型化领域事务、稳定 ID 查找、世界变换和只读记录。EditorSession 在编辑边界通过 `EditScene`、`EditMainView` 和 `ReplayEdit` 应用或重放意图。通过 `RequestSceneFile` 请求新建、打开、保存、另存或关闭场景，用 `SceneStatus` 读取未保存版本、路径和操作进度。Runtime 在每个继续运行的 CPU 轮次依次发布资产结果、推进文件工作并提交仍有效的模型实例。 [Scene 入口](../Engine/Scene/Scene.hpp) · [会话入口](../Editor/Session/EditorSession.hpp)

场景使用 `Assets/Scenes` 中的 UTF-8 `*.scene.json`，格式整数版本为 1。保存稳定实体、层级、local TRS、静态网格标志、灯、相机、实例源和已支持的核心及扩展材质覆盖。纹理槽保存外置图像引用或源图继承，以及已编辑的采样、UV 集和变换。透视相机 `far: null` 与体积衰减距离 `attenuationDistance: null` 各自表示无限。首次保存用 Save As 选择所在目录已存在的项目相对路径。保存核对固定模型的实际依赖，也会检查所引用的外置纹理及环境图像能否从各自目录定位。缺少来源或路径越界会提示对应资源并保留目标文件。单文件上限为 16 MiB，JSON 值数量上限为 200 万，输入解析深度上限为 32。 [持久化合同](Architecture.md#asset-persistence)

`mainView` 保存导航 `cameraPose`、可空 `cameraEntityId` 及 `requested`。请求包括渲染比例、物理镜头及曝光、抗锯齿、不透明路径、色散、环境遮蔽、接触阴影、屏幕空间反射、雾、景深、Bloom 和调色。实际渲染状态由重开后的正常帧确认，环境和主 View 设置可在打开后继续编辑保存。 [主 View 合同](../openspec/specs/scene-document-persistence/spec.md)

主 View 的物理请求保存在 v1 `mainView.requested.physicalCamera`. 保存使用秒、米和曝光档数。读取缺少整个对象的旧 v1 文件时采用 f/16、1/125 秒、ISO 100、0 EV 补偿、24 mm 传感器、60° 导航视场对应的焦距以及 10 m 对焦距离。 [物理相机合同](Architecture.md#camera)

v1 的 `mainView.requested.antiAliasing` 可写 `none`、`fxaa` 或 `taa`。省略字段使用 None。文档保存请求，有效 AA 和显示尺寸由匹配的正常帧确认。

v1 的 `mainView.requested.opaquePath` 可写 `forward`、`forward-plus` 或 `deferred`。省略时使用 Forward。有效路径由匹配的受光帧确认。View Settings 与离屏 View 都可请求三条路径，每条路径的单样本 Physical Lighting 均支持 None、FXAA 和 1:1 HDR TAA。Direct Lighting 使用 LinearClamp/None。Deferred+MSAA 能力为 false。 [路径准备](Architecture.md#plan-readiness)

主 View 的 `mainView.requested.colorGrading` 可省略。存在时需要完整的 `temperature`、`tint`、`contrast` 和 `saturation`。色温与色偏的范围均为 −1 到 1，对比度为 0.5 到 1.5，饱和度为 0 到 2。默认值依次为 0、0、1、1，对应中性 Filament ACES SDR。保存中性组时省略该对象，离屏 View 的请求属于运行期。 [显示合同](Architecture.md#display-output)

v1 可省略顶层 `environment`. 环境源配置使用 `path`、环境到世界的 xyzw 单位四元数 `rotation`、有限非负 `intensity` 和布尔用途 `lighting`、`sky`. 配置源时至少选择一个用途, 路径相对 exe 资源根并位于 `Assets/Environments`. Open 取得当前 CPU 版本后才整体恢复 Scene/View, Save 保留请求字段. [场景文档合同](Architecture.md#asset-persistence)

Scene 可在 `environment.heightFog` 保存独立于环境源的高度雾介质, 包括米制高度和雾程、每米消光及高度衰减、场景线性 RGB 相对散射辐亮度. 主 View 的 `mainView.requested.heightFog` 接受 `off` 或 `analytic`, 缺省为 Off, 保存 Off 时省略. 介质参数在 Inspector 编辑, View Settings 显示请求和正常物理帧确认的实际档位. [D15-T02](Developments/D14-D15-ImagePipeline.md#d15-t02)

## 接口与开发资料

- [根工程](../CMakeLists.txt)组织第一方静态库及唯一产品 Physara。Scene 内部使用 EnTT 和 GLM。Editor 负责 ImGui 与场景 JSON，Runtime 还使用 JSON 输出采样报告。NVRHI 仅供参考。
- [通用 RHI](../RHI/CMakeLists.txt)可独立消费。Platform 私有链接 PhysaraRHIOpenGL，在 Ready 前装配 raw Device 与 Validation，在释放 context 前收拢。普通消费者通过宿主借用设备。直接原生消费者链接 PhysaraRHIOpenGL 并包含 OpenGL.hpp。
- [DeviceHost](../Platform/DeviceHost.hpp) · [输入](../Platform/Input.hpp) · [编辑会话](../Editor/Session/EditorSession.hpp) · [图编译](../Engine/Renderer/RenderGraph/GraphCompiler.hpp) · [图执行](../Engine/Renderer/RenderGraph/GraphExecutor.hpp)
- [架构指南](Architecture.md) · [当前迭代](Iteration.md#current-stage) · [初始开发归档](Developments/Developments.md#current-stage) · [开发约定](../AGENTS.md)

## 历史本地检查

开发检查材料仅存于工作包的 `build/` 子目录。普通配置和构建不依赖这些材料，也不自动恢复。历史的[资源一致性](../openspec/changes/archive/2026-10-29-establish-opengl-resource-conformance/tasks.md)和[图像门槛](../openspec/changes/archive/2026-11-08-establish-opengl-native-draw-gate/tasks.md#final-verification)使用当时的源码和夹具。复用前核对实际输入，按[验证范围](../.agents/skills/physara-verification/SKILL.md)选择受影响的检查。
