# 构建与运行

需要 Windows x64、Visual Studio 2022/MSVC 的 C++ 桌面开发组件与 Windows SDK, 以及 CMake 3.24+. 第一方代码使用 C++20; Shader 编译依赖以精简源码和固定表快照直接编译, 普通配置/构建不需要 Python 或运行上游生成器. 获取/升级这些快照时才使用 Python 3, 复现说明见 [第三方来源](../ThirdParty/README.md#shader-固定生成源码).

## 构建

在仓库根目录执行:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Debug --parallel
cmake --build build --config Release --parallel
```

依赖源码随仓库保存在 ThirdParty, 配置不下载依赖; 版本与许可见 [ThirdParty/README.md](../ThirdParty/README.md). 所有编译产物进入所选 binary 目录, 不依赖个人机器的绝对路径. 需要选择某个已安装 SDK 时可在 configure 命令中指定 `-DCMAKE_SYSTEM_VERSION=<版本>`.

当前第一方目标是 PhysaraCore、PhysaraAsset、PhysaraScene、PhysaraRenderGraph、PhysaraRenderer、PhysaraShader、PhysaraPlatform、PhysaraRHI、PhysaraRHIOpenGL、PhysaraEditor 静态库及产品程序 Physara. PhysaraScene 提供静态实体、实例和类型化场景快照, EnTT 和 GLM 留在实现中. PhysaraRenderGraph 提供 CPU 图声明、封存图编译与即时录制执行, 依赖 Core 与公共 RHI. Shader 模块内的构建入口见下节. PhysaraRHI 提供模块 include/C++20、公共头和 Common/Validation 通用定义. PhysaraRHIOpenGL 单独封闭 loader 和原生实现依赖. Runtime 通过 Core、Asset、Scene、Renderer、Platform 和 Editor 的入口装配. ImGui 和场景 JSON 是 Editor 的私有依赖. NVRHI 源码仅供参考. [图编译入口](../Engine/Renderer/RenderGraph/GraphCompiler.hpp) · [图执行入口](../Engine/Renderer/RenderGraph/GraphExecutor.hpp) · [RHI 来源说明](../RHI/README.md)

Platform PRIVATE 链接 PhysaraRHIOpenGL, 在 Ready 前装配 raw Device 与 Validation, 并在释放 context 前收拢. 普通消费者通过 Host 的借用入口访问资源; 直接原生消费者链接 PhysaraRHIOpenGL 并包含 OpenGL.hpp. 只使用通用合同的独立工程仍可单独 add_subdirectory(RHI), 不需要 loader/Platform 或 SDK. 原生 target 包含基础资源、基线图形/传输即时列表、持久映射存储、Event/Timer 查询、状态跟踪及真实提交/完成退休. Platform 用闭合包的末端复制入口消费窗口颜色, 在同一包 Execute 后检查 Win32 交换结果, 源资源沿真实完成保活. [RHI 支持范围](../RHI/README.md#opengl-原生消费边界)

<a id="runtime-install"></a>
## 构建可搬移的 OpenGL 运行包

在仓库根目录打开 PowerShell。另选空的构建目录，保留上面的开发构建。使用同一套 Windows x64、Visual Studio 2022 和 SDK，依赖与 Shader 输入均来自仓库。单引号让 PowerShell 原样传递按配置选择静态 MSVC 运行库的表达式。

```powershell
cmake -S . -B build/d17-t05/product -G "Visual Studio 17 2022" -A x64 '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded$<$<CONFIG:Debug>:Debug>'
cmake --build build/d17-t05/product --config Debug --target Physara
cmake --build build/d17-t05/product --config Release --target Physara
cmake --install build/d17-t05/product --config Debug --prefix build/d17-t05/stage/Debug
cmake --install build/d17-t05/product --config Release --prefix build/d17-t05/stage/Release
```

每个配置使用一个**新的空前缀**，不要覆盖已有工作区。可以只构建和安装所需配置。安装前先完成对应配置的构建，缺少任何正式包时按出现的文件名检查构建日志，重建该配置后换新前缀重试。安装入口仅接受该构建树实际生成的 Debug 或 Release 配置，拒绝普通开发树的动态 CRT。自定义程序输出目录若改变从 exe 到 Shader 的相对路径，请另建使用默认目录的交付树。开发构建仍可使用自己的输出目录。

将整个 Release 前缀复制到用户可写的位置，从任意工作目录运行其中的 `bin/Release/Physara.exe`。Debug 前缀用于开发机验证，入口为 `bin/Debug/Physara.exe`。编译工具和旧缓存无需复制。系统仍须提供 Windows 图形环境和符合产品能力要求的 OpenGL 4.6 Core 驱动。

- 保持 `Shaders/<配置>` 相对程序的位置，目录内含 UI 及当前产品所有按需角色的 `.pshader`。启动缺 EditorUi 时查看标准错误。场景角色不可用时保持视口可见，打开 `Frame status` 查看请求路径和原因，恢复同次构建的完整目录。
- `bin/<配置>/Assets` 随附[参考场景及三份依赖](../Assets/README.md#forward-参考场景)。从 `File > Open Scene` 输入 `Assets/Scenes/ForwardReference.scene.json`，选择 `Physical Lighting`，使用 `Save Scene As` 另存。写入失败时检查当前副本的场景目录权限。个人布局和截图保存在用户本地数据目录。
- 普通启动使用二进制包。仅开发热重载需要显式传入 `--shader-source-root`，并允许在 exe 目录创建临时的 `ShaderReload-*`。开发时的接口、源码、依赖记录和构建工具留在原树。随包 `Readme.md` 与 `Licenses/` 提供[用户说明](Runtime.md)和[来源与通知](RuntimeNotices.md)。

## CPU 资产导入

PhysaraAsset 使用 Core 的受控读取、SHA-256 和 CPU 作业, 通过私有的固定 stb 解码图片. 直接消费者使用 AssetManager::Create 提供绝对的本地项目资源目录, 然后在 owner 线程通过 RequestImage 请求 Assets/Textures 或 Assets/Editor 下的相对路径. CPU 输入轮次调用 PublishCompleted, 用 Status 取得请求状态、失败原因及最后有效版本. 显式刷新先使源失效再重新请求, 也可取消当前请求. 关闭时停止接单和发布并收拢作业. [资产入口](../Engine/Asset/AssetManager.hpp)

图片入口接受每样本至多 8 位的标准 PNG 和 8 位 JPEG, 解码为顶部起行的 RGBA8. CgBI PNG 返回 UnsupportedEncoding. 用途描述区分 sRGB 颜色、线性数据与 alpha 语义. CpuReady 是可固定的 CPU 版本, GPU 驻留由 Renderer 消费. [图像语义](Architecture.md#asset-images)

`RequestEnvironment` 从 `Assets/Environments` 读取单 part、2:1、scanline RGB(A) OpenEXR, 支持 HALF/FLOAT 以及无压缩、ZIPS、ZIP、PIZ. 像素交付为顶部起行的线性 Rec.709 RGB, alpha 忽略. 缺省色度按 Rec.709/D65 解释, `whiteLuminance` 存在时记录文件声明的单位白亮度, 否则显示相对亮度. `StatusEnvironment` 区分当前请求与最后有效版本. [环境入口](../Engine/Asset/AssetManager.hpp)

模型消费者链接 PhysaraAsset, 用 `RequestModel` 提交 `Assets/Models` 内的项目相对路径, 并可指定 glTF scene 下标. 在同一 owner 轮次调用 `PublishCompleted`, 再用 `StatusModel` 取得请求状态和 `ModelVersion`. 文件、外部依赖和内嵌图片统一通过该模型作业取得. 显式调用 `InvalidateSource` 再请求时重新核对依赖指纹, 旧记录可由调用方固定. [请求入口](../Engine/Asset/AssetManager.hpp) · [模型数据](../Engine/Asset/ModelAsset.hpp)

静态 profile 接受 glTF 2.0 和 GLB 2, 支持三角形、带及扇、UV0/UV1 和核心 metallic-roughness. Scene 实例固定已发布的 CPU 模型记录, GPU 上传由后续渲染准备消费. `PhysaraAsset` 私有链接随仓库提供的 TinyGLTF C11 与 MikkTSpace. `ImportLimits` 约束累计模型输入、解析和几何准备, 像素与几何保有额度覆盖候选和旧版本. MikkTSpace 切线生成要求同一焊接顶点至多有 1024 个面角点, 超限返回 `ModelByteLimit`, 以约束固定实现的递归深度. [导入合同](Architecture.md#asset-import) · [第三方来源](../ThirdParty/README.md)

单样本 OPAQUE/MASK 材质支持核心 metallic-roughness、IOR/specular 基底，以及清漆、sheen、sheen 加清漆、各向异性、薄膜、薄膜加清漆。每个合法 lit 组合支持实际采样槽的 UV0/UV1 与 `KHR_texture_transform`，以及标准发射强度。Unlit 使用变换后的基色和覆盖。导入按规范拒绝相斥声明，按相应 required 或 optional 合同处理超出当前范围的同材质组合。Inspector 可查询固定源局部降级、当前准备原因和实际接受的颜色角色、路径、Shader 代及票据。[组合范围与验收](../openspec/changes/archive/2026-11-29-verify-opaque-material-combinations/tasks.md#local-capability-results)

单样本 BLEND 支持核心 metallic-roughness 和标准 Unlit。Inspector 可为兼容实例将 `Alpha mode` 设为 BLEND，修改 `Base color (linear RGBA)` 的 A 分量，或恢复继承。覆盖率取基色因子 A、顶点 A 和基色纹理 A 的乘积。`Alpha cutoff` 只用于 MASK。Forward、Forward+ 和 Deferred 共用天空后的透明合成。BLEND 测试可见折射面参与后的深度，无折射时使用最终不透明深度。合成保留目标深度和覆盖标记。受光 BLEND 接收灯光、环境和阴影，透明 Primitive 不产生影图深度。需要扩展着色的 BLEND 在 Inspector 显示受限原因。正常受光帧确认实际参与颜色合成后，Inspector 显示 `Sorted Alpha Blend` 角色和对应票据。[透明合成合同](Architecture.md#transparency)

透明顺序以各 Primitive 的包围盒中心在当前相机中的深度为准，从远到近绘制。同深度按稳定实例身份和源槽排序。相交 Primitive 与同一 Primitive 内的自重叠可能出现排序伪影。

薄壁透射在正常 `Physical Lighting` 中支持核心 metallic-roughness 和 IOR/specular 的 OPAQUE/MASK 实例。Inspector 提供 `Transmission factor` 和 `Transmission texture [linear R]` 的实例覆盖与继承，使用原覆盖模式决定像素是否可见。折射面共用不透明场景和天空的预曝光背景，照明环境补充屏幕采样缺失的部分。Inspector 显示固定源处理结果、当前准备原因和已接受的 `Refractive` 角色及票据。[透明合成合同](Architecture.md#transparency)

有受支持体积配方的静态实例可在 Physical Inspector 编辑 `Dispersion (20/Abbe)` 或恢复继承。显式零关闭实例色散。View Settings 的 `Dispersion quality` 在正常单样本 `Physical Lighting` 中生效，`RGB` 为默认三波段近似，`Single IOR` 使用中心折射率。面板显示当前请求及实际接受的档位和票据。两档共享透明前背景、深度及环境退路，RGB 的出口和吸收按波段分别求值。 [材质模型](Architecture.md#materials)

产品从实际 exe 目录解析 Assets, 作业线程在首次有效请求时启动. 从任意工作目录启动时, 资产根和 UI Shader 包位置均以 exe 为基准.

View Settings 的 `Screen space reflections` 控制主 View 的屏幕空间反射。单样本透视 Physical Lighting 在使用环境照明的不透明表面支持 Low（2 像素步长、最多 64 步）和 High（1 像素步长、最多 128 步）。首个兼容提交建立历史，后续帧按已接受的颜色和深度追踪。面板显示当前原因、有效档位、提交及来源票据。正交相机保留请求并继续使用环境反射。旧 v1 文档缺省 Off。 [屏幕效果](Architecture.md#surface-effects)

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

## Shader 构建

PhysaraShader 是 CPU 编译/包消费库, PUBLIC 使用 Core 的有界错误值和 RHI 句柄合同, 编译库和 JSON 为私有实现, 字节摘要复用 Core 的 CNG 实现. PhysaraShaderBuild 是 Engine/Shader 内部薄构建驱动. 默认产品构建在 `Shaders/<Debug|Release>/` 下生成 `EditorUi`、`StaticForward`、`StaticDepth`、`ForwardDisplay`、`StaticForwardPhysical`、`StaticForwardIbl`、`ForwardSky`、`DisplayColorGrading`、`DisplayFxaa`、`DisplayScale`、`StaticShadowDepth` 、`StaticCascadePreview`、`StaticSpotShadowPreview`、`StaticPointShadowPreview` 及三个 `StaticForward*Shadows` 受光变体的 `.pshader` 包. Runtime 共享各包的唯一生成目标, 按配置和实际 exe 目录解析. `EditorUi` 包不匹配或缺失时启动返回 1. Forward、天空和显示后处理按实际视口需求读取对应包, 包或 Pipeline 不可用时视口说明原因, 其余 UI 可继续运行. [声明说明](../Engine/Shader/Interface/README.md)

运行期消费使用 [RhiProgram.hpp](../Engine/Shader/RhiProgram.hpp) 的 `LoadRhiProgram(device, packagePath, expectedAbiHash)`, 通常从生成 Data.hpp 的 `AbiHash` 传入期望值. 成功结果拥有 VS/PS RHI 句柄和包身份, 包原始 CPU 存储可释放; 返回前任一阶段失败不交付部分集合. 此入口只链接通用 RHI, 不反向依赖 native backend; 所用 Device 的 owner/context 前提由实际消费者满足. 原生 GL 的绑定展平、GLSL 460 编译/link 在 `CreateGraphicsPipeline` 中发生, 随后通过公共集合/Framebuffer、SetGraphicsState 和受支持的直接或固定数量 indexed indirect Draw 消费. 单样本执行及未交付命令见 [RHI](../RHI/README.md#opengl-原生消费边界).

默认产品构建还生成 `StaticCoreGBuffer` 与 `StaticSurfaceAux`，两包共用当前 `StaticForward` 生成接口。Renderer 按显式表面需求准备原生角色。透明合成复用核心前向颜色程序及独立的透明 Pipeline 状态。部署时将与程序同配置生成的 Shader 包一同交付。 [D11-T02](Developments/D08-D11-RenderPaths.md#d11-t02) · [D13-T01](Developments/D12-D13-Materials.md#d13-t01)

同一配置的 `HeightFog.pshader` 随产品生成及部署. 正常 Physical Lighting 启用有效介质时才请求原生程序, 雾使用透明后 HDR 与代表性 D32. 程序等待或不可用时, 视口显示普通合成色和当前原因. [时域前边界](Architecture.md#temporal-contract)

`EditorOverlay.pshader` 与 `StaticSelectionMask.pshader` 随对应配置生成及部署. 前者用于正常主视口的显示线性合成, 后者在当前实体有可绘表面时提供选中覆盖. [编辑器输出](Architecture.md#editor-output)

`DeferredLighting` 产品包族沿用 `StaticForward` 生成接口. Renderer 在 Deferred 策略需要核心受光时准备对应的 Direct、DFG 或 IBL 角色, 各自按实际阴影需求选择版本. 屏幕角色采样最终 GBuffer 和 D32, 使用同 View 的光照资源. 启动与热重载沿用同配置包及原有的帧前准备预算. [D11-T04](Developments/D08-D11-RenderPaths.md#d11-t04)

Compute 包使用 `LoadRhiComputeProgram` 校验 profile 与 ABI. RHI 的 `CreateComputePipeline` 在准备阶段链接单 CS, 之后由已打开的 Graphics 即时列表设置 Compute 状态并直接 `Dispatch`. 支持的存储格式、绑定和同步见 [OpenGL 能力范围](../RHI/README.md#opengl-原生消费边界).

模块提供 `physara_add_shader_interface(name schema)` 和 `physara_add_shader_program(name interfaceName program sourceRoot)`. 调用方显式提供真实输入路径, 在同一 CMake 作用域先声明接口再声明程序. Compute 使用 `physara_add_shader_interface(name schema COMPUTE)`, 让 Compute.glsl 进入必要输出及包依赖. 后者返回 `<name>Package` 数据路径与 `<name>PackageTarget` 唯一生成 target. 每个消费者通过 `add_dependencies(consumer ${MainPackageTarget})` (以 name=Main 为例) 或 target DEPENDS 共享此前置, 再读取包路径; 不能只把包文件分别挂到多个独立生成消费者. 生成头消费者依赖 `PhysaraShaderInterface<name>`、包含生成头根, 使用绑定头时链接 PhysaraRHI. 编译核心不 include 自己的生成物.

规则将接口写入 `<binary>/Generated/Shader/<Debug|Release>/<name>`, 包写入 `<binary>/Shaders/<Debug|Release>/<name>.pshader`. 全部必要输出、工具/请求依赖和源 DEPFILE 显式声明, 配置间没有共同写入者. 删除必要输出会重新生成, 不变输入不执行 Shader 编译.

驱动提供下列命令, 路径参数由实际消费者指定:

```text
PhysaraShaderBuild generate <schema> <output-directory> <stamp> [io-variant]
PhysaraShaderBuild build <program> <source-root> <interface-root> <package> <depfile> <stamp>
PhysaraShaderBuild check <package> <expected-abi>
```

直接 build 始终执行编译/最终核对. 构建输入路径不允许目录联接、符号链接等 reparse point, 首次解析就拒绝, 不把联接切换留给增量时间戳猜测. 非 main/超 profile 输入、混合代、损坏包和不可写输出均非零退出. depfile/stamp 先原子写入, 在发布前就把辅助文件时间设为上一成功包的时间; 包最后发布, CMake 首输出与 depfile 左侧均为包. 辅助时间不会提前表示构建完成, stamp 即使被占用而无法清理, 解除失败条件后的 CMake 构建仍须重跑. 首次构建缺少包时始终未完成. 已成功核对的包若字节相同则只刷新求值时间, 不替换内容, 避免仅输入 mtime 改变后持续重编译; 普通无改动构建不运行驱动. 调用者只在命令成功后使用辅助输出. 可传播的异常返回有界 Failure, noexcept 内的致命 OOM 由构建进程有界报告后失败退出, 不承诺同进程恢复.

开发测试代码、脚本、Shader/JSON 样例和临时 CMake 工程只放在 build 下归类目录, 不注册到正式工程或默认构建. 删除 build 后按上节命令重新配置/构建即可, 不需要也不自动恢复本地测试材料. 具体检查入口、实际运行/复用结果与限制保存在对应 change tasks; 验证预算遵循 [验证技能](../.agents/skills/physara-verification/SKILL.md).

D03-T05 的固定原生图案消费者、实际命令及最终验收见 [图像门槛归档](../openspec/changes/archive/2026-11-08-establish-opengl-native-draw-gate/tasks.md#final-verification). 它复用正式 Shader/RHI 与非零提交后的 Event 完成链, 仅在 build 冷路径读回; 不提供公共 staging/map/异步读回接口, 本地材料不是 Runtime 的绘制入口或普通构建前提.

## 运行

```powershell
./build/bin/Debug/Physara.exe
./build/bin/Debug/Physara.exe --help
./build/bin/Debug/Physara.exe --hidden --poll-limit=3
```

Release 程序位于 `build/bin/Release/Physara.exe`. 可见和隐藏模式装配同一真实窗口/GL 宿主和 RHI 编辑器会话, 都需要窗口系统和支持 OpenGL 4.6 Core 的驱动.

| 选项 | 含义 |
|---|---|
| `--help` | 显示用法后退出, 不创建 Diagnostics 或初始化原生库; 其余参数仍须通过语法检查 |
| `--hidden` | 创建隐藏窗口 |
| `--screen-timing` | 启动时开启屏幕效果、TAA、DoF 和 Bloom 的 GPU 分项采集，记录写入标准输出。也可在 `View > Frame Statistics` 通过 `Capture screen GPU timings to stdout` 启停。 |
| `--width=N` / `--height=N` | 十进制无符号 32 位逻辑尺寸, 默认 1280x720; 零值或超过原生 int 范围由宿主配置校验拒绝 |
| `--poll-limit=N` | 成功消费指定次数的 poll 后退出; N 为正的无符号 64 位整数 |
| `--shader-source-root=<checkout>` | 从指定工作区绝对路径启用 Forward 与显示 Shader 的开发热重载 |
| `--benchmark-scene=Assets/Scenes/<name>.scene.json` | 从程序资源根打开指定场景，进入固定输入采样 |
| `--benchmark-warmup=N` / `--benchmark-samples=N` | 合格预热帧数与采样帧数，均为 1 至 10,000 的十进制整数 |
| `--benchmark-vsync=0` / `--benchmark-vsync=1` | 请求并核对宿主的实际交换区间 |

选项不可重复; 未知选项、位置参数、符号、空值、尾随字符、溢出和零 poll limit 属于参数错误.

在启用 Shader 热重载的会话中保存 `Shaders` 或 `Engine/Shader/Interface` 下的文件。可在 `View > Resources` 查看 Active 代、当前请求、Pending 或 Failed、原始编译位置和准备额度。失败时视图继续使用有效计划或上次接受的画面。调整 CPU 接口布局后使用普通产品构建生成配套消费者。

| 返回码 | 含义 |
|---|---|
| 0 | 帮助、正常关闭、达到 poll limit，或成功完成采样、关闭和报告输出 |
| 1 | Diagnostics、宿主或 Editor 创建失败，必需基础 UI 初始化失败，运行或关闭失败，或采样取消、超时、失配或报告输出失败。stderr 提供有界诊断 |
| 2 | 参数语法错误, 在原生初始化前退出 |

<a id="runtime-benchmark"></a>
### 固定输入性能采样

把参考场景及其依赖按原路径放在 exe 同级的 `Assets` 树后，从任意当前目录使用该程序的路径启动。四个 `--benchmark-*` 选项须一起提供，与 `--poll-limit`、`--screen-timing` 和 `--shader-source-root` 互斥。下面的重定向示例使用 PowerShell 7.4 或更新版本的原生字节流。 [参考资产路径和摘要](../Assets/README.md#forward-参考场景)

```powershell
New-Item -ItemType Directory -Force ./build/artifacts/d17-t02 | Out-Null
& ./build/bin/Release/Physara.exe --width=1280 --height=720 `
    --benchmark-scene=Assets/Scenes/ForwardReference.scene.json `
    --benchmark-warmup=120 --benchmark-samples=240 --benchmark-vsync=0 `
    > ./build/artifacts/d17-t02/forward.json
```

场景参数在初始化宿主前核对项目相对目录与 `.scene.json` 后缀。非法路径语法退出 2，路径合法但文件缺失或损坏时由场景文档入口报告并退出 1。Windows 路径按原生宽字符打开，报告以 UTF-8 保留请求和实际打开的拼写。

场景文档固定相机、路径、AA 和效果请求。会话使用默认内存工作区、物理受光和正常编辑器合成。`--hidden` 同样使用正式呈现链，报告记录实际可见性、逻辑尺寸、像素和缩放。预热及采样按本轮主 View 的合格新提交和实际窗口交换推进，正常视口叠加必须完成合成。冻结后条件漂移会报告实际原因，窗口关闭会终止本次采样。

报告的 `schemaVersion` 为 `1`。`hostRounds` 按阶段记录槽忙和实际等待，`samples` 按提交和轮次记录 CPU、PresentWait、原生计数及 GPU 状态。整图 GPU 包含编辑器合成，CPU 工作合计包含图声明，UI 子区间单独标记。`summary` 使用毫秒，分别提供出现次数、中位数和最近秩 p95。缺失的 GPU 或设备数据以 `null` 和对应状态交付，驻留和池字节使用各 owner 的逻辑或估计口径。对照运行先核对 `scene`、`build`、`device`、`window`、`view` 及工作集，再结合匹配的画质证据。 [运行时测量合同](Architecture.md#benchmark)

`scene.lights` 和 `loadedShaderContentHashes` 来自首次合格交换。运行失败时，`view.lastObserved` 记录最后一次匹配的交换票据、灯表、已装载程序及逐项体积退路。`inputsFromTicket` 标明实际取得这份灯和程序清单的交换票据，其中可以是经核对后复用的首次预热票据。已知零灯写为 `[]`，尚未观察到匹配交换时 `view.lastObserved` 为 `null`。`reason` 保留运行首因，`shutdown` 记录宿主创建、关闭完成、排空重试和最终清理错误。

### 普通帧与资源退休

可渲染轮次生成主窗口停靠区和面板. Runtime 将诊断/纹理/几何上传、窗口清屏和 UI 合成纳入同一张 RenderGraph, 编译后按存活上传准入并执行. Runtime 按索引取得三个帧槽之一, 由同槽的 Event 完成观察决定 CPU 存储和 PresentColor 的复用. 视口有可采样的离屏测试图时显示其颜色, 场景状态和诊断占位在面板中可辨认. 基础 UI 程序或首个字体 atlas 初始化失败返回 1. 列表关闭后由宿主复制有效颜色, 接受提交后交换窗口缓冲. PresentWait 来自实际交换调用.

主图在执行前声明或编译失败时, Runtime 最多重建一张独立的安全 UI 图. 视口显示标识明确的上次有效输出, 没有旧输出则显示失败占位; 新请求的比例和有效尺寸保持分开. `Frame status` 菜单显示最近首错、附加失败及当前恢复状态, 即使 Inspector 隐藏也可查看; 长诊断自动换行, 高度超出可见区域时可纵向滚动阅读. 安全图不会确认失败主图的 View 输出, 仅确认自身实际完成并被接受的 UI 更新.

普通帧取消会继续处理输入和资源退休; 已开始执行的失败不再追加安全图, 不复制或交换无效颜色. 可合法提交的失败前缀按真实票据保活, 对应窗口目标在完成后换代, 后续安全帧可继续. Fatal、无法关闭或可靠提交/观察的工作以及末端复制失败转受控退出. 可恢复帧错误本身不使正常关闭返回 1. [失败与恢复合同](../openspec/changes/archive/2026-11-15-handle-frame-graph-failures/proposal.md)

槽全忙时继续处理输入和有限事件等待. 最小化或 framebuffer 为零时清理交互并暂停新帧. 达到 poll 上限或收到已确认的窗口关闭后停止新录制, 最后一次 GPU 使用按设备的完成与关闭协议收拢. [阶段计划](Developments/D03-D05-FramePipeline.md#d04-t04)

- 将 glTF/GLB 及其依赖放在实际 exe 同级的 `Assets/Models`, 并建立用于保存的 `Assets/Scenes` 目录. 选择 `File > Import Model`, 输入如 `Assets/Models/Example/Example.gltf` 的项目相对路径. 可选字段指定文件内的 scene 下标. `Scene status` 显示导入进度、已实例化状态、支持说明及取消入口. 视口的 Pending 和有效画面另外确认 GPU 工作.
- 在 `View > Assets` 打开资产面板，按路径或类型筛选模型、纹理和环境。选中来源后可加载、实例化或卸载。卸载会归还登记容量，场景已固定的资产随原实例继续可用。已加载的可见项可显示缩略图。
- 用 `Refresh source` 读取模型的最新依赖。兼容版本在 GPU 准备完成后可用 `Adopt candidate` 一次更新同源同 scene 的实例。选择 `Prepare reinstantiation` 可查看结构冲突影响的实体和覆盖，再确认重新实例化。用 `Keep current version` 结束候选，兼容采用和重新实例化都能通过编辑历史撤销。
- 在 `Hierarchy` 选中一行, 在 `Inspector` 拖动 `Local Transform` 的平移、旋转或缩放, 或 Ctrl+单击数值后键入. 旋转为 XYZ 度, 缩放保留符号. `Edit > Delete` 或 Delete 删除所选子树, `Ctrl+Z` 和 `Ctrl+Y` 可撤销与重做.
- 在 `Hierarchy` 选中实体后, 用 `Viewport` 工具栏选择 `Move`、`Rotate` 或 `Scale`, 并选用 `World` 或 `Local` 轴. 在正常场景图像上用左键拖动手柄. 松开左键提交一条编辑记录, 按 Esc 或失焦恢复拖动前的值. `Ctrl+Z` 与 `Ctrl+Y` 可撤销和重做已提交的拖动. 选择当前取景相机或其祖先时, 面板会提示改用导航或切换相机. 父级变换使结果无法以本地 TRS 表达时, 面板会显示拒绝原因.
- 正常主视口在世界 XZ 平面显示网格, 以菱形和线框标识灯及相机, 并沿选中实体的可见表面绘制细轮廓. 标记跟随稳定取景, 受同帧场景深度和有效画面边界约束. 叠加暂不可用时可继续查看普通画面, `View Settings` 显示原因.
- 在 `Direct Lighting` 或 `Physical Lighting` 的正常主视口单击可选择静态实体, 结果在 GPU 完成后的编辑轮次进入 `Hierarchy` 与 `Inspector`. 普通 alpha BLEND 可点击穿透, 写入场景深度的透射入口可选, 可见灯和相机图标优先. 点击背景清空选择. 启动默认的 `Base Color` 属于材质诊断, 可在视口预览菜单切换到受光画面.
- 在 `File > Capture Screenshot` 选择 `SceneHDR (.exr)`、`ViewOutput (.png)` 或 `FrameOutput with UI (.png)`。SceneHDR 导出有效渲染矩形内的场景线性 RGB，取截图当帧场景合成色并去除预曝光。ViewOutput 保存干净视口画布和留边。前两项需要普通受光输出，视口显示测试图或阴影诊断时可用 FrameOutput 保存含该画面和实际 UI 的窗口客户区。菜单显示在途请求、取消入口、保存路径和失败原因，成功文件写入 `%LOCALAPPDATA%\Physara\Screenshots\`。 [截图工作包](Developments/D16-D17-EditorAndDelivery.md#d16-t05)
- `File` 提供 `New Scene`、`Open Scene`、`Save Scene`、`Save Scene As` 和 `Close Scene`。新建、打开、保存和另存的快捷键依次为 Ctrl+N、Ctrl+O、Ctrl+S 和 Ctrl+Shift+S。打开或另存时输入如 `Assets/Scenes/Example.scene.json` 的项目相对路径。新文档第一次保存会询问目标。新建、打开或关闭有未保存修改的场景时，可保存后继续、放弃或取消。关闭成功后回到空白未命名场景，当前布局仍可用。`Scene status` 显示当前路径、文件进度和失败原因。
- 点击主窗口关闭按钮时，有未保存修改会显示 `Save and Close`、`Discard` 和 `Cancel`。提示期间文档版本更新时，请重新确认。保存当前版本成功后退出，首次保存时填写场景路径。取消保留会话和编辑，保存失败或保存期间又有修改时可在 `Scene status` 查看结果并重试。 [窗口关闭合同](Architecture.md#shutdown)
- 正常退出时，已建立的主窗口停靠布局保存到 `%LOCALAPPDATA%\Physara\imgui.ini`，下次启动在首个工作区帧恢复。布局缺失、读取失败或面板没有可用的布局记录时，相关面板使用默认停靠。布局写入失败时保留已有设置。新会话的选择、撤销历史和场景从空状态开始，可经 `File > Open Scene` 继续编辑已保存的场景。
- 保存报告固定模型源冲突时，在 `Scene status` 使用 `Show conflicting model in Assets` 定位项目路径和源 scene。完成组级处置后重试保存。
- 在 `View Settings` 选择导航或场景相机, 调整 `Preview` 与 `Render scale` (0.50x 至 1.00x). `Requested` 显示请求比例, `Effective` 显示最后确认的比例与显示画布像素尺寸. 在有效导航图像内按住右键用鼠标和 WASD/QE 飞行, Alt+左键环绕, 中键平移. 按 Esc 可取消尚未结束的手势. 如需同时看图与参数, 将 `Viewport` 和 `View Settings` 停靠在不同区域.
- 在 `View Settings` 输入光圈、快门、ISO、曝光补偿、传感器高度、导航焦距或对焦距离后按 Enter 提交，可用 Undo/Redo 重放。传感器和焦距用毫米，对焦距离用米，快门用秒。场景透视相机使用源 `yfov` 并显示由传感器高度反推的焦距。面板分别显示当前 EV100、请求预曝光和最后成功场景帧的预曝光。
- 在 `Inspector` 展开实例的源 Primitive 可设置线性材质因子和项目纹理路径，数值及路径输入按 Enter 提交。字段或纹理槽的重置恢复继承值。选中灯可编辑线性颜色、lux／candela 强度及适用的 range 和锥角。Inspector 的环境和主 View 曝光区独立于实体选择，资源状态区显示 Pending、已应用或失败，最后正常出图的参数单独可查。纹理路径从 `Assets/Textures` 读取，环境路径从 `Assets/Environments` 读取。
- `Preview > Direct Lighting` 用场景中的方向灯、点光、聚光及材质自发光显示受光表面。直接光和自发光使用当帧预曝光，当前视口在线性工作色上限幅显示。Unlit 用标准基色。初始模式为 `Base Color`。在 View Settings 可对照请求模式与 `Last accepted preview`。灯表拒绝时，设置面板和视口显示灯表原因，Frame status 保留更具体的诊断。 [D07 直接光](Developments/D06-D07-SceneAndForward.md#d07-t03)
- `Preview > Physical Lighting` 使用同一场景灯表和匹配 DFG, 按场景 `environment` 的用途加入间接光和天空. `Assets/Environments` 下的 EXR 可从 v1 场景恢复或通过 Inspector 设置. View Settings 显示请求及最后实际接受的环境、用途和标定. 初次准备在 CPU 冷路径进行, 等待或失败时可使用已接受的旧视口或带原因的占位. 该模式使用固定 Filament ACES SDR 显示 profile. [D07 环境光](Developments/D06-D07-SceneAndForward.md#d07-t04)
- 在 `View Settings > Anti-aliasing` 选择 None、FXAA 或 TAA。TAA 以场景渲染像素解析 HDR，FXAA 对已调色的线性颜色作空间过滤。两种 AA 用于 Physical Lighting，诊断预览沿自己的线性显示配置使用实际 None。`Render scale` 调整场景栅格，视口显示仍按面板物理像素输出。 [显示工作包](Developments/D14-D15-ImagePipeline.md#d15-t06)
- 在 View Settings 修改调色值，按 Enter 确认，或用 `Reset color grading` 恢复中性。面板的画面状态随本次视口读取的颜色显示实际路径、AA、调色和两套尺寸。新颜色以 `Pending acceptance` 和本轮 View 帧号标记，回退时显示旧画面的原提交票据及原因。测试图与诊断画面标示调色旁路。物理输出为 SDR sRGB，HDR10、HLG、Display P3 和 ICC 输出属于独立 profile。 [颜色和编码约定](Architecture.md#conventions)
- 在 `Renderer` 开启 `Shadows` 后，Direct Lighting 和 Physical Lighting 使用当前 View 已准入的阴影。可在同一面板切换 Hard／PCF、分辨率和每 View 逻辑预算。
- `Shadow diagnostic` 可显示主方向光级联或一盏局部灯。色相表示级联权重或所查点光面，明暗表示与普通光照共用的可见性。统计面板分别显示当前规划和最近接受帧的实际生产与复用。结束诊断后恢复原预览模式。
- 在 `View > Surface Preview` 打开当前主视口的表面诊断。三条受光路径都可查看 Reverse-Z 深度、世界着色法线、感知粗糙度及深度层级。深度近端为 1。选择 `Reverse-Z hierarchy` 后可输入 mip，接受的预览显示该级和像素尺寸，有效零深度为黑色，空白为灰色。Deferred 另提供基色、材质 AO、金属度、预曝光自发光和路由，自发光以 `x / (1 + x)` 映射。主视口需要同时可见并交付匹配的受光帧。所选级或预览资源不可用时，预览显示当前原因。
- 在 View Settings 的 Screen Ambient Occlusion 中开启 SAO，设定质量、半径、bias 和强度。普通 Physical Lighting 的不透明环境照明消费该结果，面板显示最近普通受光帧确认的配置、采样尺寸和票据，切到诊断画面后仍可查看这份回执。Surface Preview 的 `Screen AO` 显示光照所用的最终可见性，白色对应无遮挡。图像标签显示实际尺寸和 View 帧号，预览历史记录关联该帧号和 Graphics 提交票据。正式产品生成屏幕 Pass 以及不透明 IBL 所用的 AO 配套包。 [屏幕效果合同](Architecture.md#surface-effects)
- 显示变换与显示前 HDR 比较读取同笔 `ForwardOutput::displayHdr`。生产点按实际生效阶段依次取 Bloom 合成、DoF 合成、稳定 `TaaHdr` 或时域前的 `preTemporalHdr`。无雾时 `preTemporalHdr` 沿用 `composite.hdrColor`。需要同采样栅格的颜色与代表性 D32 时，配对读取 `preTemporalHdr` 和 `composite.depth`。独立表面读取 `opaqueDepth`，SSR 则读取透明前 `ReflectionHdr` 及其配对深度。用同次成功工作的 `source` 核对模式、相机、预曝光和渲染布局。ViewOutput 交付视口显示色，PresentColor 交付含 UI 的窗口色。 [Forward 输出](../Engine/Renderer/Paths/Forward.hpp) · [颜色合同](Architecture.md#display-output)
- 在 `View > Frame Statistics` 查看最后正常接受的场景票据、CPU 阶段耗时、图执行区间内实际发出的 Draw、资源绑定、上传笔数和紧密字节、原生 barrier 和 Forward 缓存条目。GPU 以毫秒显示同一图执行区间，包含场景和 UI，结果带原票据。窗口交换耗时单独列出。固定场景的资源安装和标样见 [Forward 参考场景](../Assets/README.md#forward-参考场景)。
- 分项采集默认关闭。开启后，把同一次运行的 CSV 行按提交票据和 View 的 index、generation 关联。各分项依次为 `depth`（共享深度）、`sao`、`contact`、`ssr`（追踪与过滤）和 `history-copy`（历史专有复制）。每项包括自己的控制上传。直接导出既有历史资源时没有复制区间。
  - `screen-view` 依次记录票据、View index/generation、路径、有效矩形 x/y/w/h、有效 AO/接触/SSR 档、反射状态及前驱、深度与反射级数、AO 工作宽/高、历史导出数，以及实际渲染画布宽/高。AO 的 0 表示关闭，1–3 对应 Low 至 High。其余档位与状态沿用 View 枚举。
  - `screen-work` 依次记录票据、View index/generation、分项、执行 Pass 数、取得查询的 Pass 数、状态和首次使用的逻辑纹理/缓冲字节。一个物理槽在不同时间承载两个逻辑资源时分别记账。`culled` 表示无执行区间，`skipped` 表示容量不足，`unavailable` 表示查询不可用，`failed` 表示查询失败，`discarded` 表示该路未发布普通颜色。
  - `screen-pass` 依次记录票据、View index/generation、分项、图内 Pass 下标和查询终态。仅 `ready` 带有效秒数。只有同一分项全部存活 Pass 的区间就绪才可合计。整图的 `screen-graph` 行按原票据输出一次终态。ready 带秒数，skipped、unavailable、failed 的时长字段为空。停止采集后，已发查询仍可按原身份写出。会话正常关闭前最后轮询一次，仍未就绪的已接受区间输出 closed，时长留空。
  - `post-view` 依次记录票据、View index/generation、实际路径与 AA、TAA 状态与样本下标和前驱票据、景深状态、Bloom 状态与档位和层数、渲染布局、显示布局。各布局按画布宽/高及有效矩形 x/y/w/h 记录。TAA 状态为 `off`、`prime` 或 `resolve`，关闭时样本和前驱均为零。路径、AA、景深和 Bloom 数值沿用 View 枚举。
  - `post-work` 和 `post-pass` 的列顺序分别同 `screen-work` 和 `screen-pass`，分项为 `taa`、`dof` 和 `bloom`。各组包含自己声明范围内的存活控制上传和渲染 Pass。DoF 正常执行 1 个专属上传和 6 个渲染 Pass。五层 Bloom 执行 5 个专属上传和 10 个渲染 Pass。首次使用的逻辑字节可与实际分配、图池用量分别核对。同票据、同 View index/generation 的工作行中，取得查询数与执行 Pass 数相等且大于零，并且每个查询都有唯一的 `ready` 终态时，才可将秒数相加作为分项时长。部分就绪的秒数仍能定位到各 Pass。
- `Frame Statistics` 的不透明附件按已接受 View 列出 D32、工作色和 G0 至 G3 的逻辑字节，预览目标单列。逻辑读写按存活 Pass 声明的整附件范围累加。路由比例按可绘实例表面项计，分别显示 lit 前向扩展和 Unlit 的计数。
- 通过 `View > Viewport` 或面板关闭按钮编辑主视口显隐. 在 `Edit` 菜单用 `Undo`、`Redo` 重放显隐和比例编辑, 也可用 `Ctrl+Z`、`Ctrl+Y`. 一次拖拽只生成一条记录, 按 Esc 或失焦会取消尚未结束的预览.
- 在 `Window` 菜单切换 `VSync`, 用 `Effective interval` 查看宿主确认的交换区间. 在 `Title` 中输入标题后按 Enter 提交, 用标题栏和 `Requested title`、`Effective title` 核对结果. 字库缺失的字符在 `Draft title` 和标题回执中显示为 Unicode 码点, 如 `\u{4e2d}`. 两项窗口设置各有自己的确认结果和错误原因. [编辑与窗口设置计划](Developments/D03-D05-FramePipeline.md#d04-t05)

## 接口与开发资料

宿主、输入值和 CPU 编辑器会话的合同见公开头. [DeviceHost.hpp](../Platform/DeviceHost.hpp) · [Input.hpp](../Platform/Input.hpp) · [EditorSession.hpp](../Editor/Session/EditorSession.hpp)

项目方案见 [Architecture](Architecture.md), 当前阶段与工作包见 [Developments](Developments/Developments.md#current-stage); 每次实现的取舍和实际检查证据保存在对应 OpenSpec change. 开发约定见 [AGENTS.md](../AGENTS.md).

## 历史本地检查

D02 的实际命令、源码身份与资源/上传读回结果保存在 [资源一致性 change](../openspec/changes/archive/2026-10-29-establish-opengl-resource-conformance/tasks.md). 当时的本地 fixture 及其私有 accessor 是开发材料, 不属于当前工程入口. 2026-11-04 清理后, 正式 Core/Platform 不再保留测试故障宏, RHI 不再保留 ResourceChecks/UploadChecks 的测试 friend; 不能直接用旧 fixture 证明当前输入通过, 也不自动恢复它们.

需要复现历史结论时按归档中的源码/fixture 身份取得实际输入. 当前变更优先使用受影响的正式构建与已有消费者, 按验证技能选择最小检查; 本地材料可随 build 清理.
