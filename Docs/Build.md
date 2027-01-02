# 从源码构建与运行

[开发构建](#developer-build) · [启动](#run-options) · [设备条件](#backend-support) · [安装](#runtime-install) · [采样](#runtime-benchmark) · [Shader 开发](#shader-build)

已有安装包时，直接看[运行指南](../Runtime/Runtime.md)。以下命令从仓库根目录的 PowerShell 运行。

<a id="developer-build"></a>
## 构建

需要 Windows x64、Visual Studio 2022 的 MSVC 桌面 C++ 组件、包含 `dxgi1_6.h` 和 `dxcore.h` 的 Windows SDK，以及 CMake 3.24 或更高版本。第一方使用 C++20。普通构建使用[仓库依赖](../ThirdParty/README.md)，无需下载、Python、OpenSpec 或 Vulkan SDK。

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Debug --target Physara --parallel
cmake --build build --config Release --target Physara --parallel
```

可只构建所需配置。多套 SDK 并存时可在配置命令追加 `-DCMAKE_SYSTEM_VERSION=<版本>`。[根工程](../CMakeLists.txt)同时接入两个后端，生成的接口、程序包与可执行文件都在构建目录。

<a id="run-options"></a>
## 运行

```powershell
./build/bin/Debug/Physara.exe --help
./build/bin/Debug/Physara.exe
./build/bin/Debug/Physara.exe --backend=vulkan --hidden --poll-limit=6
```

两种配置均从空文档启动。**开发构建默认使用本次配置的源码项目**。直接打开 `Assets/Scenes/ForwardReference.scene.json` 即可读取仓库里的场景和依赖。保存也会写入实际项目，示例请另存。安装版仍默认使用随包项目。

从 `File > Open Project...` 选择含 `Assets` 的目录或直接选择 `Assets`。当项目目录本身也叫 `Assets` 时，显式选择 `A/Assets` 指向父项目 `A`，选择 `A/Assets/Assets` 才会进入内层项目 `A/Assets`。要继续使用原先放在开发 exe 旁的项目，可从仓库根执行 `./build/bin/Debug/Physara.exe "--project=$((Resolve-Path ./build/bin/Debug).Path)"`，前提是该目录已有自己的 `Assets`。

`File > Recent Scenes` 只显示能与当前项目和 `Assets` 目录身份对应的场景。替换目录后需重新打开作品。只有路径的旧记录仍可用来选择项目，首次进入时从空场景列表开始。若 File 标题旁出现 `[!] Recent`，悬停可查原因。读取失败期间原文件保留，后续成功操作会重试合并。若在仍无法读取时主动移除快捷记录，本次会话只更新内存中的列表。

| 选项 | 行为 |
|---|---|
| `--help` | 语法检查通过后打印用法并退出，不创建窗口 |
| `--backend=opengl` / `--backend=vulkan` | 默认 OpenGL。显式选择失败会报告原后端的原因 |
| `--project=<目录>` | 一次指定本机绝对目录，优先于默认项目。可与普通、隐藏或固定采样组合，独立于开发 Shader 源 |
| `--hidden` | 隐藏真实窗口，仍需图形桌面与呈现能力 |
| `--width=N`、`--height=N` | 任一项显式指定即按窗口化逻辑尺寸启动。使用有效正整数，省略的宽取 1280、高取 720 |
| `--poll-limit=N` | 发布 N 次输入轮询后退出，N 为正整数。轮询数与渲染帧数可能不同 |
| `--shader-source-root=<checkout>` | 用仓库绝对路径启用[开发热重载](#shader-build) |
| `--screen-timing` | 向标准输出写出[屏幕与后处理分项](#timings) |
| `--benchmark-*` | 四项一起提供，见[固定输入采样](#runtime-benchmark) |

OpenGL 和 Vulkan 的普通可见编辑器每次启动默认最大化，之后可自由还原和移动。隐藏运行及固定采样保留窗口化尺寸规则。只指定 `--width=1280` 也能以 1280 × 720 的请求启动。

[参数解析](../Runtime/Main.cpp)区分大小写，拒绝未知、重复或语法错误的选项。退出码 0 表示正常结束，1 表示启动、运行、采样或关闭失败，2 表示参数错误。先查标准错误中的首个失败阶段。

<a id="backend-support"></a>
## 设备条件与实测范围

| 条件 | OpenGL | Vulkan |
|---|---|---|
| 系统与设备 | 4.6 Core、硬件加速、双缓冲，以及可核实的 WGL 上下文。无需 Vulkan 运行时 | 系统加载器与 1.3 驱动，符合[设备条件](../RHI/README.md#vulkan-profile)，产品光栅路径需要 depthClamp |
| 窗口 | 默认后缓冲格式、尺寸和编码符合呈现要求 | Win32 surface，同族图形、计算和呈现，FIFO，R8G8B8A8_SRGB 与 SRGB_NONLINEAR |
| 能力 | 依实际用途核对格式、样本、绑定和布局 | 还需时间线信号量、同步 2、动态渲染、间接绘制、独立混合及安全退休所需的窗口扩展 |

Vulkan 窗口需要 `VK_KHR_get_surface_capabilities2`、相应的 surface maintenance1，以及设备上的交换链和 KHR 或 EXT swapchain maintenance1 功能，包含呈现 fence 与释放未用图像入口。离屏设备可用仍需另查窗口条件。系统加载器、驱动与可选验证层由运行环境提供。

<a id="gpu-selection"></a>
### Windows 选卡

两端都先选符合要求的独显，同类候选按可确认的系统高性能偏好排序，无法可靠排序时保留原枚举顺序。只有无独显或独显均被明确拒绝时才允许合格核显。依据 DXGI 与 DXCore 确认硬件，软件实现和无法核实的身份不能用作回退。

若报 `OpenGL adapter not verified`，先核对失败操作、实际适配器与驱动信息。要求的设备与实际 WGL 上下文不符时，在 Windows「系统 → 屏幕 → 图形」为**当前路径的 exe**选择高性能设备并重启。安装、搬移或切换配置后路径会改变。[选卡实现](../Platform/GraphicsAdapter.cpp)

### 已验证的配置

初始交付在 Windows 11 x64、RTX 4080 Laptop、NVIDIA 621.01 上核对。型号与驱动用于说明覆盖范围，运行时按能力和实际设备身份准入。

| 范围 | 已核对 | 证据与边界 |
|---|---|---|
| Debug / Release 安装 | 搬移后的默认与显式 OpenGL、显式 Vulkan，可见与隐藏启动、呈现和退出 | [交付验收](../openspec/changes/archive/2026-12-14-measure-and-deliver-vulkan-runtime/tasks.md#final-verify) |
| Release 画面 | 两端分别验证 Forward、Forward+、Deferred 配 None、FXAA、1:1 HDR TAA | 参考场景去环境、保留三灯的九组对照。扩展与透明另见[跨后端验收](History/Initial.md#d18-t07) |
| Release 编辑 | 带环境的参考场景、物理受光、方向光修改、另存和重开 | [操作步骤](../Runtime/Runtime.md#example) |
| 拒绝与恢复 | 缺 UI 或场景包、身份不明、加载入口缺失、Vulkan 不支持关闭同步等 | [故障与限制](History/Initial.md#d18-t08)。部分为受控输入，缺 Vulkan 时默认 GL 仍可启动 |

多独显排序和仅核显回退为受控对照。其它硬件、仅 EXT 的维护扩展路径及无开发环境的独立机器未纳入本次窗口实测。不同显卡的记录不用于后端快慢比较。

<a id="source-archive"></a>
## 导出源码

[git archive](https://git-scm.com/docs/git-archive) 默认读取目标提交中的导出规则，不包含工作树修改。先确认 `HEAD` 已包含[资产导出清单](../Assets/.gitattributes)，再从仓库根目录运行以下命令。

```powershell
New-Item -ItemType Directory -Force ./build | Out-Null
git archive --format=zip --prefix=Physara/ -o build/Physara-source.zip HEAD
```

交付前核对压缩包中的[资产范围](../Assets/README.md#distribution)。`Assets/Editor/` 应包含清单中的 13 张 PNG。直接复制工作树或共享 Git 历史会包含额外素材。

<a id="runtime-install"></a>
## 生成可搬移运行包

[构建规则](../Runtime/CMakeLists.txt)在每个配置的 exe 旁生成 `Resources/DefaultProject.txt`。开发副本记录本次源码项目，安装时同名文件只含安装标记。搬移完整前缀时保留该文件。默认信息缺失或项目目录失效时，可见交互启动允许重选，隐藏、固定采样及带轮询上限的启动失败退出 1。不会从当前目录寻找替代素材。

构建 `Physara` 同时部署 `bin/<配置>/Resources/Editor/`。安装前先构建对应配置，搬移时保留该目录。按[通知](../Runtime/RuntimeNotices.md)核对每张原图与副本的摘要。更新图标需同步通知，增减角色还需核对导出清单和构建依赖。缺项的目录不可交付。

安装采用单独的静态 MSVC 运行库构建树。PowerShell 单引号保留配置表达式。每个配置选一个新的空前缀。

```powershell
cmake -S . -B build/package/product -G "Visual Studio 17 2022" -A x64 '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded$<$<CONFIG:Debug>:Debug>'
cmake --build build/package/product --config Release --target Physara
cmake --install build/package/product --config Release --prefix build/package/stage/Release
./build/package/stage/Release/bin/Release/Physara.exe
```

需要 Debug 时将构建、安装和启动命令中的 `Release` 全部换成 `Debug`。安装只接受实际生成的 Debug 或 Release，且不会补做编译。缺失某个文件时先重建对应配置，再换新前缀安装，部分写入的目录不可交付。

按[安装规则](../Runtime/CMakeLists.txt)整体搬移前缀，保留 `bin/<配置>`、`Shaders/<配置>`、`Readme.md` 和 `Licenses/` 的相对关系。每份安装含两端使用的完整产品角色、[参考场景与依赖](../Assets/README.md#forward-参考场景)和[离线通知](../Runtime/RuntimeNotices.md)。不能凭空场景启动成功裁剪按需加载的包。

<a id="asset-import"></a>
<a id="scene-files"></a>
### 检查安装结果

从无关工作目录启动可写副本。从底栏 `Assets` 进入 `Scenes`，双击 `ForwardReference.scene.json`。再用 `File > Open Scene` 或 Ctrl+O 选中同一文件并按 Enter。核对 [Scene status](../Runtime/Runtime.md#browse) 的实际路径为 `Assets/Scenes/ForwardReference.scene.json`，每次仅打开一次，确认已自动请求 `Physical Lighting`。等待主图匹配后核对实际路径。在 `Hierarchy > Add` 新增灯，用层级的 `Edit > Rename` 改成 `Key Light`。单击球体并核对层级与 `Inspector`。按 F 聚焦，切换 W、E、R 并拖动一次手柄。撤销变换，再撤销取景回到文件相机。用 `Frame > Frame Selection` 对照同一目标。切换材质诊断查看 `Guide`，用 `Return to Physical Lighting` 恢复。修改灯光后另存并重开。

按[保存步骤](../Runtime/Runtime.md#edit)选已有场景目录，输入不带后缀的中文名称。先用非法名称检查草稿恢复，再核对完整目标并按 Enter。遇到已有文件时返回改名，保留原件。确认成功后在同一项目的 Assets 与打开选择器找到新文件。继续编辑、Ctrl+S 原位更新并重开，核对引用、编辑值和原始参考文件。

复查[对象属性](../Runtime/Runtime.md#object-fields)时，选 `Smooth dielectric`（`reference-02`），在 `Roughness` 输入 `0.85` 后直接点 `Metallic`，对照原值 `0.24`、覆盖提示和实际受光。拖动粗糙度，松开后撤销一次应回到 `0.85`。再查恢复继承、撤销、重做和另存重开。侧栏收窄后核对分量、重置及切换对象时的定位。邻近的 `Matte dielectric` 原值已经是 `0.85`。

按[图像预览指南](../Runtime/Runtime.md#asset-preview)从 Assets 查找 `ForwardReference.exr`。不点 Load 即可看到全景，点 Preview 应显示 128 × 64 和相对亮度。调节预览曝光并复位，主视口和作品修改状态不变。在含 PNG 和 JPEG 的独立测试项目检查切换颜色与数据、透明棋盘、损坏文件恢复及显式卸载。项目素材无需写入安装目录。

从无关目录启动搬移后的程序，在 Assets 搜索 `Reference.gltf`，点 Load 后对照列表、网格与放大后的源几何。按[模型操作](../Runtime/Runtime.md#import)检查 scene、版本、简化提示、Refresh source 和 Unload。另用独立项目的多 scene glTF 和无贴图 GLB，核对选项切换后轮廓、遮挡和材质分区。超限时查类型标识及原因。分别在 OpenGL 与 Vulkan 观察浏览时主图与文档状态。

继续在两端检查模型放置和指派。用两个含中文和空格的可写项目，准备同路径但可辨的模型与图像，保留源文件和外部依赖的相对位置。关闭再启动或切换项目后，核对当前根、模型子节点和纹理内容。下面的操作均可从项目目录选取。

1. 双击场景。先选灯，从列表或网格拖一个小模型到受光表面，等 `Surface` 标记后松开。核对新根、子节点和手柄。按 E 旋转，再按 F 取景。分别撤销取景、旋转和创建，检查原灯。用 `File > Import Model` 的 `Pick in viewport` 对照同一点。无默认的多 scene 文件按编号选择，取消时不新增实体。
2. 选带 UV 的子节点，把 PNG 拖到 `Object` 的基色槽，再用选择器换 JPEG。核对画面、另一实例、`Show source` 和单步撤销。筛掉当前来源后不能误卸载它。对照缺 UV、缺切线和不匹配类型的拒因。
3. 把 EXR 拖到 `World` 的环境区，分别用选择器和资源菜单换源。核对朝向、倍率、天空、照明与当前受光票据。匹配前保留旧图，不能据此认定新资源已出图。另存重开后核对根位置、相对引用与设置。只在自己的测试项目保存。

另开未改动的参考场景，按[属性页指南](../Runtime/Runtime.md#view)将 `day` 从 96 改为 48 lux，在 Shot 增加 2 EV，在 World 只关天空。逐步比对受光面、预曝光和背景，再撤销、重做。保持文件相机与三灯可见，在 `Render > Shadows` 用 32 MiB 分别试 Hard 1024 和 PCF 512。设备允许 16 层时，点光应从缺三层变为六面齐全。展开明细核对计划、实际受光票据和接触阴影原因。参考网格未开启投影，检查遮挡形状时另用有投影物和接收面的副本。

从底栏 `Details` 查看文件与主视口的请求、故障和恢复情况，或从顶栏 `Scene status`、`Frame status` 直达。核对原场景和失败目标，复制原因后修正路径，通过原文件对话框重新确认。启动失败查标准错误。

按[截图说明](../Runtime/Runtime.md#capture)在两端从 `File > Capture Screenshot` 分别保存三种输出。用固定宽高比的文件相机，调整渲染比例并打开叠加，对照预计尺寸与解码尺寸。EXR 只取有效渲染矩形，视口 PNG 保留留边，窗口 PNG 可见编辑器内容，原 File 下拉遮挡处恢复正常画面。关菜单后从 `Details > Capture` 取消一笔仍可取消的请求，再定位已保存的作品截图并复制路径。核对实际目录属于当前用户，搬移程序或切项目不改变截图目录。

[模型导入](../Runtime/Runtime.md#import) · [资产格式](../Assets/README.md) · [场景文件与保存](Architecture/Scene.md#asset-persistence) · [窗口失败与关闭](Architecture/Lifetime.md#shutdown)

<a id="runtime-benchmark"></a>
## 固定输入性能采样

以下示例使用上面的安装副本，以 PowerShell 7.4 或更新版本重定向原生 UTF-8 JSON。要比较后端，在同一台机器上分别运行两端，核对报告里的实际设备。

```powershell
$exe = './build/package/stage/Release/bin/Release/Physara.exe'
New-Item -ItemType Directory -Force ./build/artifacts/benchmark | Out-Null
foreach ($backend in 'opengl', 'vulkan') {
    & $exe "--backend=$backend" --width=1280 --height=720 `
        --benchmark-scene=Assets/Scenes/ForwardReference.scene.json `
        --benchmark-warmup=120 --benchmark-samples=240 --benchmark-vsync=1 `
        > "./build/artifacts/benchmark/$backend.json"
    if ($LASTEXITCODE -ne 0) { throw "Sampling failed on $backend" }
}
```

`--benchmark-scene` 从本次确认的项目根解析。上面的命令在安装版中继续使用随包项目。要重放其他项目，在同一命令中追加 `"--project=D:\My Projects\Studio"`，场景路径仍以 `Assets/Scenes/` 开头。预热和样本数各取 1 至 10,000。OpenGL 可请求同步 0 或 1，双端对照使用 1 并确认 GL 的实际间隔与 Vulkan 的 FIFO。采样不能与 `--poll-limit`、`--screen-timing` 或 `--shader-source-root` 同用。外部诊断层若也写入标准输出，解析前需区分其消息。

- 先核对 `project.source`（`explicit`、`development` 或 `installed`）、`requestedPath` 与 `resolvedRoot`。未指定目录时请求值为空，尚未确认的实际根为空。报告含本机路径，分享前请检查。
- 再看 `device.adapter`、场景和程序身份、窗口像素与 View 有效矩形。逻辑窗口大小不能代替实际渲染规模。
- 再核对 `samples`、`hostRounds` 和 `summary`。CPU 工作、主机提交、整图 GPU、呈现调用分别统计，时间分布用毫秒。未取得的指标查状态，不能按零参与比较。
- `adapterMemory` 在有界结算后、关闭前按进程采集。`shutdown` 保留退出情况，`reason` 给出运行首因。字段定义见[报告实现](../Runtime/BenchmarkReport.cpp)。

采样使用内存中的默认停靠分区，隔离个人布局和编辑输入，仍绘制编辑器与视口叠加。先用短程采样核对 `window.fixed` 和 `view.fixed`。在上述参考场景、1280 × 720 客户区、100% 缩放下，按 16 像素基准字号、视口工具栏和两行图例测得的显示与渲染画布均为 602 × 556，有效矩形为 `[0,52,602,451]`，叠加已合成，12 个可见 Primitive、3 盏灯。复测以本次报告的 `display`、`render`、`editorOverlayPresented`、`quality` 及工作量为准。窗口尺寸相同仍可能对应不同负载。

普通阴影按当前正常受光实际查询的影图核对边长和过滤。编辑器允许在容量不足时降低边长并保留请求。固定采样遇到这种差异会在预热前失败，可对照 `view.requested.shadows`、`view.lastObserved.shadows` 和 `reason`。灯组按覆盖和预算独立准入，未查询影图时没有可比较的边长。

[如何选对照](Architecture/Lifetime.md#benchmark) · [OpenGL 基准与配方](Performance/OpenGLQualityCostBaseline.md#replay) · [双端实测条件](../openspec/changes/archive/2026-12-14-measure-and-deliver-vulkan-runtime/tasks.md#a2-cost)

<a id="timings"></a>
### 分项计时

单独使用 `--screen-timing` 或在 `View > Frame Statistics` 切换采集。输出为带身份的 CSV 行。按提交票据及 View 的 index、generation 配对。`screen-*` 覆盖共享深度、SAO、接触阴影、SSR 和历史复制，`post-*` 覆盖 TAA、景深和 Bloom。

`*-view` 记录有效配置、矩形及历史，`*-work` 记录工作量和查询数，`*-pass` 记录各 Pass 的终态。只有所有存活区间都有唯一的 `ready` 结果时才合计秒数。`screen-graph` 另记整图区间。停止采集后已发的查询仍可能返回。[采集实现](../Runtime/ScreenTiming.cpp)

<a id="shader-build"></a>
## Shader 构建与热重载

[生成规则](../Engine/Shader/CMakeLists.txt)先通过 `physara_add_shader_interface` 生成接口，再通过 `physara_add_shader_program` 生成程序包。接口进入 `Generated/Shader/<配置>/<名称>`，包进入 `Shaders/<配置>/<名称>.pshader`。完整角色见[变体目录](../Engine/Shader/ProductVariants.cpp)、[渲染器登记](../Engine/CMakeLists.txt)与[基础 UI](../Editor/CMakeLists.txt)。

```powershell
& ./build/bin/Debug/Physara.exe "--shader-source-root=$((Get-Location).Path)"
```

开发热重载需要在 exe 所在目录写入临时文件。更换项目不会改写该位置或观察的源码目录。保存 `Shaders/` 或 `Engine/Shader/Interface/` 的变更后，从底栏 `Details > Shader` 或 `View > Resources > Shader` 查看首错、复制上下文，核对候选请求、活动代与场景票据。累计准备时间和预算见 Resources 的 `Details`。接口布局改变时重新构建配套的 CPU 消费者。启动缺 EditorUi 时检查基础包，场景角色不可用时恢复同一配置的完整资源。

[声明与编译驱动](../Engine/Shader/Interface/README.md) · [换代规则](Architecture/Frame.md#plan-readiness) · [RHI 原生入口](../RHI/README.md) · [架构目录](Architecture.md)
