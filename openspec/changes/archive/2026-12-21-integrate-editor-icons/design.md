# Design

## Context

[I01-D01-T03](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01-t03) 的基准为 `v2.0@5a9991a939501e0bebdf59e9fb1c7e5c86313d32`。以下为提案时的实际约束。

| 生产者和消费者 | 已有行为及影响 |
|---|---|
| [原图与许可](../../../../Assets/README.md#distribution)、[导出规则](../../../../Assets/.gitattributes) | 13 张受版本管理的 `icon_*.png` 均为 1254×1254、8 位 RGBA。大图有透明边、细线和渐变，`physara` 在首页使用。素材默认排除，现只导出该标志 |
| [产品装配](../../../../Runtime/Main.cpp)、[资源定位](../../../../Runtime/Resources.cpp)、[安装](../../../../Runtime/CMakeLists.txt) | `DeviceHost` 创建后才定位当前模块，项目根现在是 exe 目录。安装已有程序、配置专属 Shader、4 项参考输入与通知，未部署这组图标 |
| [原生宿主](../../../../Platform/GlfwWindow.cpp)、[窗口设置](../../../../Platform/WindowSettings.cpp) | 两后端共用一个带系统边框的 GLFW 主窗口。最大化在创建前请求，标题及交换设置在宿主线程处理。目前未给这个窗口设置项目图标 |
| [会话](../../../../Editor/Session/EditorSession.cpp)、[面板](../../../../Editor/Panels/Workspace.cpp)、[资产列表](../../../../Editor/Panels/AssetPanel.cpp) | 变换为两个组合框，菜单沿用动作表，帮助是 View Settings 中的导航说明。Assets 为按源路径过滤的列表，有预览时显示内容，缺少时在固定方框显示 `3D/IMG/EXR` |
| [缩略图](../../../../Editor/ImGui/AssetThumbnails.cpp)、[UI 纹理](../../../../Editor/ImGui/UiTextures.cpp) | 缩略图按合格来源及版本复用，32 个条目、4 个待办。UI 纹理统一规划，单边 2048、每批上传 16 MiB、托管驻留 32 MiB。当前额度不足会拒绝整批，新增装饰不能挤掉基础字体 |

## Goals / Non-Goals

**目标**　以一套项目资源支持原生窗口和工作区两条显示路径。在真实大小下识别工具、灯和缺少内容预览的资产，保持 [T02 的显示与输入合同](../2026-12-21-improve-editor-readability-and-dpi/tasks.md#archive-result)。

**边界**　维护者于 2026-12-21 确认 `physara` 只作窗口图标。无 exe 图标、资源编译、独立任务栏配置或新菜单系统。保持英文工作流和原始 UTF-8 数据。不做图标主题、热更新、新快捷键、目录树、项目切换、缩略图重写、视口内灯光图元或拾取更换。

## Decisions

<a id="icon-map"></a>
### 1. 让每张图标对应已有入口

按[图文操作](specs/editor-session-input/spec.md)和[资产占位](specs/editor-asset-browser/spec.md)验收。只为已有操作补图。使用原菜单行、树节点或组合项作为唯一交互目标，避免新增小按钮分走焦点。

| 名称 | 本次落点 | 核对重点 |
|---|---|---|
| `physara` | 运行中的主窗口系统标题栏 | 还原后可见，改标题、开关场景或切屏不丢失。窗口外框用原生证据 |
| `folder` | Assets 的 Refresh catalog 目录刷新入口 | 保留刷新文字和扫描、取消语义，不暗示已能选择目录 |
| `file`、`scene` | File 菜单 Save Scene As、Open Scene | 保留动作表、实际标签、快捷键列、模态和取消。目录与场景卡片以后复用相同角色 |
| `mesh`、`texture` | Assets 现有模型、图像和环境行的主图空位 | 模型用 mesh，普通图和 EXR 用 texture，保留类型短标和状态。图标不盖住可信预览 |
| `light` | [Hierarchy](../../../../Editor/Panels/ScenePanels.cpp) 内带灯组件的实体 | 依当前实体与组件判断，名称、父子关系和显隐不决定类型。保留箭头、同名身份、选择、完整提示及等高裁剪 |
| `translate`、`rotation`、`scale` | `DrawViewport` 中 Move、Rotate、Scale 当前值和展开选项 | 沿用 TransformField、World/Local、锁定及现有手柄。普通和 F11 专注共用入口 |
| `panel`、`shortcut`、`info` | View 菜单面板项、Focus Viewport 的 F11 提示、View Settings 现有导航帮助 | 勾选单独保留。shortcut 图案只表示快捷操作，不能代替 Windows 键名或让用户误按 Command |

图标和文字共用一次布局、悬停与点击判断。按[显示辅助](../../../../Editor/Panels/PanelUi.cpp)量测图槽、间距和正文，稳定控件 ID，不把图标编码塞进用户名称。图标缺失或延后时不改变同一布局的命中区。极窄时先让出装饰空间，优先保证输入、文字、展开箭头和操作可达。不要通过给每行加高挤掉现有视口。保留 [ActionRouter](../../../../Editor/Session/ActionRouter.cpp) 的启用规则及[当前输入归属](../../../../Docs/Architecture/Scene.md#editor-input)。

资产行沿用 `2.5 em` 主图框和原裁剪步长，先查匹配版本的现有缩略图，再用类型图，最后仍可读缩写。过滤、滚动、卸载、失效和迟到完成沿当前目录身份处理。不为图标发出项目资产请求。保持现有模型材质预览的含义，不把贴图称作几何预览。

### 2. 显式部署程序资源，保持原图来源单一

- 以 [Assets/Editor](../../../../Assets/Editor) 中指定的 13 个文件为输入。CMake 显式列名，在 `Physara` 的目标依赖上按配置复制到 `bin/<配置>/Resources/Editor/`，安装消费所选配置的同一组文件。以声明式输入、输出与依赖支持单文件更新、缺输出重建和无变化构建。只用链接后的复制事件会漏掉仅 PNG 变化的构建。避免扫描整个素材目录。
- [源码归档](../../../../Docs/Build.md#source-archive)在现有标志之外逐名放行另外 12 项，保留默认排除和其它许可边界。按[静态 CRT 安装](../../../../Docs/Build.md#runtime-install)验证独立前缀。[离线通知](../../../../Runtime/RuntimeNotices.md)与资产说明逐项对应来源、维护者授权范围、名称与内容摘要，区别于 4 项参考输入。沿用现有授权，不推定其它素材可分发。
- Runtime 从实际 exe 位置独立派生程序资源目录。工具路径不取 `projectRoot`、用户配置、当前目录、另一配置或构建机绝对路径。`Assets/Editor` 是源码输入位置。运行包中的图标放在可浏览 `Assets` 之外，不能被模型、贴图选择或同名项目内容替换。现阶段以不同项目内容的两份隔离副本验证。真实项目切换随 [I02-D01-T01](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t01) 联验。
- 选择直接部署 PNG，沿用现有解码依赖，免去新增打包格式、生成器及多套受版本管理的小图。代价是启动时的读盘与缩图。按[交付](specs/project-baseline/spec.md)核对源码和安装的实际字节。缺项不得从旧输出补齐，损坏后的运行退路不能代替完整交付。

### 3. 分开处理窗口图标和控件像素

[Runtime](specs/runtime-lifecycle/spec.md) 负责取程序输入及报告有限诊断。沿用 [Asset 的内存解码能力](../../../../Engine/Asset/ImageDecode.hpp)，由解码模块提供仅接收有界字节的窄入口，保留私有额度和第三方实现。避免直接把私有解码头、GLFW 或 ImGui 传播给上层。按固定角色顺序处理单图，校验文件范围、编码、尺寸、输出字节和分配结果。当前原图最大约 1.43 MiB，建议单件编码上限 2 MiB，解码只接受登记尺寸，单张 RGBA 为 6,290,064 字节。生成小图后释放大图，不同时驻留 13 张原始像素。

- **原生窗口**　装配获得资源后，Platform 在宿主所有者线程向现有窗口应用 `physara` 的小、大 RGBA 图，走固定 GLFW 的 `glfwSetWindowIcon`，调用期间借用有效像素。保留 [T01 原生创建规则](../../../specs/native-window-host/spec.md)，不延迟首显至另一次 Show，不重建、抢焦点或主动显示隐藏窗口。验收运行中的窗口，系统装饰不属于客户区截图。图标读取或设置失败保留系统标识，按宿主错误边界报告，不吞掉其它启动错误。
- **工作区**　Editor 会话拥有其余 12 个角色的紧凑图集和有效位，面板只借用角色、纹理引用和 UV。会话只生成一次，切屏只重新选尺寸。单图缺失、过大或解码失败仅使该角色退回文字，诊断含角色、来源及原因。整体装饰不可用时所有既有控件仍可操作，重启可重新取正常输入。没有 renderer 的 CPU 会话保留文字路径。
- **缩图与边缘**　按实际目标像素预滤波，首选 16、24 的小图与 40、60 的占位图，窗口另取适合系统大、小图的尺寸。布局用逻辑字号，选图按实际帧缓冲比例换算一次。按 sRGB 彩色输入解码，在线性空间按覆盖率加权做面积缩小，恢复直通 alpha 和 sRGB 字节，隔离图块并延展边缘颜色，避免透明黑边或邻图渗色。保持纵横比、方向和视觉中心。按原图对照细线，必要时调整角色内留白。图集建议限制在 512² RGBA8（1 MiB），不按任意 DPI 累积新档。复用 [UI 片元](../../../../Shaders/UI/EditorUi.frag) 的颜色合同，不改 Shader ABI。

### 4. 复用现有 UI 合成与提交路径

[会话](../../../../Editor/Session/EditorSession.cpp)通过 [UiRenderer](../../../../Editor/ImGui/UiRenderer.cpp) 管理图集的托管纹理身份。不可变图集的 `ImTextureData` 地址由 renderer 直接交给 [PlanUploads](../../../../Editor/ImGui/UiTextures.cpp)，复用托管 RGBA32 路径和 sRGB 采样。它不需要逐帧更新或延后销毁请求，省去向 ImGui `UserTextures` 追加地址时的分配。与按项目版本更替的缩略图分开，避免其淘汰或占用资产作业。按[合成合同](../../../../Docs/Architecture/Output.md#imgui-renderer)保持真实 UI draw、裁剪和颜色交接。

- 当前 `PlanUploads` 会合并规划请求且额度不足返回整批失败。识别唯一的可选图集，基础字体等既有工作优先。按实际有资格绘制的图标命令决定需求，首用在剩余额度内安排。若额度不足，在 [UiRenderer](../../../../Editor/ImGui/UiRenderer.cpp) 准备本批几何时跳过该图集对应的独立图形命令，保留文字和原有命中，避免解析未获准的临时身份。正常首用允许同图上传后采样，不能先等成功确认再发首个 draw。无实际消费者时不强制导出。保留其它纹理的已有拒绝与失效诊断。
- [图执行](../../../../Docs/Architecture/Frame.md#graph)中同一帧的多次使用共享纹理版本。仅真实执行、颜色交接和有效提交后确认。取消、裁剪和失败不能发布临时身份，保留可重试的像素。已发前缀按[真实完成](../../../../Docs/Architecture/Lifetime.md#retirement)或受控退出收拢。会话先结束准备和借用，在 renderer 与 ImGui 上下文仍有效时撤回临时身份并释放托管项，随后释放图集像素。复核首帧、正常退出和初始化中途失败。
- 图标进入 [FrameOutput](../../../specs/editor-screenshot-capture/spec.md) 的客户区。沿用[现有帧图](../../../specs/editor-frame-graph/spec.md)，不改干净视口、场景 HDR、视口内灯和相机标记、拾取或选择轮廓。真实设备失败按现有合同退出或重试，不伪装为装饰缺失。

## Risks / Trade-offs

- **小图丢细节或掩盖焦点** → 以 100% / 150% 同尺度真实窗口为准。对照箭头方向、透明边、禁用和选中背景。长名称与深树用 T02 的反例核对，坐标按实际布局重新选取。
- **新增 UI 改变采样负载** → 用原固定场景、两后端、相同质量及叠加记录真实画布、栅格、图标上传与工作量。短跑只查功能。若复测条件变化，更新[配方](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#replay)，不以旧截图或不同负载宣称提速。
- **资源落错位置** → 交叉核对开发输出、实际源码 ZIP、安装清单与通知。用无关工作目录、同名干扰文件、隔离缺项和搬移路径检验真实来源。

## Migration Plan

程序、同配置资源与离线材料一起更新或回退。保持用户场景、项目路径规则、布局、快捷键及启动参数。旧部署中缺少图标时保留文字和错误说明，按完整包恢复。
