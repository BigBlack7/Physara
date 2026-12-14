# Design

## Context

[D17-T05](../../../../Docs/History/Initial.md#d17-t05) 的交付目标见[提案](proposal.md)。本设计遵循 [1.1 构建](../../../../Docs/Architecture/Runtime.md#build)、[1.4 Runtime](../../../../Docs/Architecture/Runtime.md#runtime) 和 [12.3 文档归属](../../../../Docs/Architecture/Lifetime.md#project-docs)。以提案时的 `v2.0@a2b6009` 为观察起点，实施和验收另行固定实际输入。

- [根工程](../../../../CMakeLists.txt) 组织 Windows x64 静态库和程序，当前没有产品安装规则。[Shader 构建](../../../../Engine/Shader/CMakeLists.txt) 把接口写到 `Generated/Shader/<配置>`，实际包写到 `Shaders/<配置>`。[Runtime](../../../../Runtime/CMakeLists.txt) 已从 Editor 和 Renderer 取得包目标，生成相对 exe 的私有路径头。
- [LocateResources](../../../../Runtime/Resources.cpp) 使用宽字符主模块路径，exe 的父目录就是项目根。[Main](../../../../Runtime/Main.cpp) 在正式宿主上装配资产、空 Scene、主 View 和编辑器。只有显式采样才请求打开指定文件。普通用户从编辑器打开场景。
- [UI 初始化](../../../../Editor/ImGui/UiRenderer.cpp) 使用内嵌默认字体和独立的 EditorUi 包。[场景包消费](../../../../Engine/Renderer/Materials/StaticGpu.cpp) 还从主深度包所在目录按角色名派生屏幕效果和标记路径。空编辑器启动只能证明其中一小部分资源可用。

## Goals / Non-Goals

**目标**　让构建、安装、冷启动和场景首次使用共享同一组路径与角色。安装只选择既有产物，配置与内容身份能够由维护者独立核对。用户可以在可写目录中直接继续创作。

**边界**　只交付当前 Visual Studio 2022 x64 多配置流程下的 Debug、Release 目录。可重建指能从声明输入还原同一功能与配置，不要求不同机器链接出的 PE 字节完全相同。不改变场景格式、Shader ABI、变体、RHI 或图形能力，不新建缓存、启动器、项目选择器、文件关联、自动部署服务或默认测试目标。

## Decisions

### 1. 在独立目录配置交付构建，沿用现有相对路径

使用 [Docs/Build.md](../../../../Docs/Build.md) 的工具链和普通 configure/build 命令。在新的 binary tree 明确选择静态 MSVC 运行库，执行下列拟定流程。路径仅为实施验证示例，安装前缀可替换，每次使用新目录。

```powershell
cmake -S . -B build/d17-t05/product -G "Visual Studio 17 2022" -A x64 '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded$<$<CONFIG:Debug>:Debug>'
cmake --build build/d17-t05/product --config Debug --target Physara
cmake --build build/d17-t05/product --config Release --target Physara
cmake --install build/d17-t05/product --config Debug --prefix build/d17-t05/stage/Debug
cmake --install build/d17-t05/product --config Release --prefix build/d17-t05/stage/Release
```

使用该构建树的一致运行库设置覆盖最终程序及其静态链接依赖，Debug 用于本机开发验证，Release 面向用户。保留普通开发树及上层消费者的原设置。安装规则仅为声明的交付配置提供完整包，配置不受支持时在安装前给出可操作的诊断，避免动态依赖未闭合仍报交付成功。核对实际编译选项、PE 导入及运行时模块来源。系统 DLL 和厂商 OpenGL 驱动由宿主提供。相比扫描 PATH 复制 DLL，这一选择避免依赖本机偶然安装的运行库和调试 DLL，也无需下载或安装额外工具。

| 相对每个新前缀的位置 | 来源与用途 |
|---|---|
| `bin/<配置>/Physara.exe` | Runtime 的产品 target，保留现有开发入口 |
| `Shaders/<配置>/*.pshader` | EditorUi 加 Renderer 全部正式角色，保持从 exe 到包的相对关系 |
| `bin/<配置>/Assets/` | 用户项目根下的参考文档、只读模型与环境，场景目录供另存 |
| `Readme.md`、`Licenses/` | 随包使用说明、来源索引、相应许可正文和通知 |

根及模块 CMakeLists 通过相对目的地安装，沿用真实构建依赖。分别安装到新前缀，成功后搬移整个前缀。将 exe 单独放在顶层需要改变现有路径生成和开发树行为。构建后向用户目录自动复制还会使重建覆盖正在编辑的文件。两种做法都不采用。

### 2. 从产品消费者收集安装输入，独立核对完整性

[Editor](../../../../Editor/CMakeLists.txt) 提供单独的 UI 包，[Renderer](../../../../Engine/CMakeLists.txt) 提供角色族和每个角色的生成路径。Runtime 在现有依赖登记处收集同一组包，用必需文件安装规则逐项交付，保留各配置自己的生成关系。缺包使安装失败，半成品前缀不可交付。避免递归复制 `bin`、`Shaders` 或在安装逻辑里手抄第二张角色表。生成驱动、接口头、源码、depfile、stamp、调试中间物和测试输入留在构建侧。

交付检查以 [ProductPrograms](../../../../Engine/Shader/ProductVariants.cpp) 的正式角色名集合另加 EditorUi 为预期，逐一比对所选配置构建输出、安装结果和搬移副本的相对名及内容摘要。T01 的 381 份仅作历史对照。验证时可在 `build/d17-t05/` 下与产品构建目录分开的临时工程读取角色目录，记录放在 `build/artifacts/d17-t05/`，不为产品新增清单或启动扫描。包的 [compilerFingerprint](../../../../Engine/Shader/Compiler.cpp) 包含构建配置，现有 [ReadPackage](../../../../Engine/Shader/Package.cpp) 核对完整性、ABI 和反射。仅通过 ABI 或文件数量无法证明来自正确配置。

[Filament 的包与接口](../../../../Docs/Reference/Filament/FrameSetup.md#f1)说明变体和消费者布局需要成对交付，[NVRHI 的字节码入口](../../../../Docs/Reference/NVRHI/ResourcesAndPipelines.md#n4)说明编译与设备消费的职责分离。Physara 沿用[已采纳的 Shader 合同](../../../../Docs/Architecture/Runtime.md#shader-build)，设备继续在实际需要时准备程序。架构 1.1 提及的 `ShaderCache` 不构成当前磁盘交付目录，安装取已声明的 `.pshader` 输出。旧缓存、原机驱动程序二进制和开发源均不能替代这些包。

### 3. 按已知来源组织资产、许可和使用说明

从[资产登记](../../../../Assets/README.md#forward-参考场景)显式选择 `Scenes/ForwardReference.scene.json`、`Models/ForwardReference/Reference.gltf`、同目录的 `Geometry.bin` 和 `Environments/ForwardReference.exr`，保留目录、字节和模型 sourceVersion。四份输入在提案时均与登记 SHA-256 相符。随包保留维护者给出的使用与分发范围。字体通过既有 ImGui 入口建立，空场景无需图标或空模型。整树复制会引入待核实素材和个人文档。

以[固定依赖记录](../../../../ThirdParty/README.md)和实际链接、内嵌及移植输入为准。随包保留对应许可和 NOTICE，核对仅见于源码头的条款、内嵌字体、fmt、miniz、MikkTSpace、[RHI 移植](../../../../RHI/README.md)、[显示适配](../../../../Shaders/PostProcess/FilamentSdrGrade.glsl)、[FXAA](../../../../Shaders/PostProcess/DisplayFxaa.frag) 和 [SSR](../../../../Shaders/ScreenSpace/ReflectionTrace.glsl)。NVRHI 快照继续只供参考。原文可直接安装时沿用现有文件，需要摘录的通知保留原文和出处。无法确认的必需材料记为交付缺口，不自行赋予许可。

维护者在 Docs/Build.md 查配置、安装和故障定位。面向用户的短说明随包提供，列出支持前提、实际相对入口、目录搬移、示例打开、可写位置、另存与恢复、退出码和许可入口。避免直接复制包含仓库相对链接的整份开发文档。根 README 保持导航职责，实跑记录进入本 change。

### 4. 让资源问题在对应使用阶段暴露

| 输入或失败 | 负责入口与预期 |
|---|---|
| 无参数、隐藏有界运行 | 同一 Runtime 和原生宿主。正常启动可见、空文档、导航相机。隐藏沿用同一装配。保留帮助、参数错误和固定采样的既有语义 |
| 源码及缓存 | 仅 `--shader-source-root=<绝对工作区>` 启用 [SourceReload](../../../../Engine/Shader/Reload.cpp)。该会话在 exe 目录下管理临时 `ShaderReload-*`，需要可写权限。源码不可用时报告原因，保持可用包。无参数不探测 checkout |
| UI 包或基础字体 | 初始化或必需上传失败，沿 Runtime 保留有限首因、按序关闭并返回 1。故障须能定位角色，不向其他目录搜索 |
| 按需 Shader、模型、环境 | Renderer、Asset 与 EditorSession 沿现有角色或项目路径报告 Pending 或失败。已有编辑器继续，只有新请求正常获接受才能认定恢复 |
| 文档和个人设置 | [EditorSession](../../../../Editor/Session/SceneDocuments.cpp) 只对本项目的 `Assets/Scenes` 读写。写入失败保留原路径和脏状态。布局与截图仍在 `%LOCALAPPDATA%\Physara` 下各自的位置 |

先验收现有行为，缺少诊断时只在掌握角色与首因的边界补齐。启动全量打开场景包会把可恢复失败升级成启动失败，也会破坏既有按需准备预算。[Runtime 规格](../../../specs/runtime-lifecycle/spec.md)与[热重载规格](../../../specs/shader-generation-reload/spec.md)继续约束上述分界。

### 5. 用安装副本完成 D17 出口核对

优先在仅有系统和驱动的受支持环境验证。若在同一台机器复测，使用 `build/d17-t05/` 内不含旧产物的临时源码副本，确认它与候选的有效输入一致。把安装结果复制到独立目录后，只让本轮临时源码和构建目录的原路径不可用，保留实际仓库及已有构建。用独立的用户数据目录、只含系统路径的进程 PATH 和含干扰文件的工作目录启动，记录隔离条件及加载来源。该结果只覆盖实测主机。启动入口直接使用安装后的正式 exe。交互和另存必须有正式工作区操作及落盘证据。[固定采样](../../../../Docs/Build.md#runtime-benchmark)可补充程序、Shader 和实际交换的票据，无法代替用户编辑。

按 [T01 覆盖](../2026-12-11-verify-opengl-baseline-conformance/coverage.md)、[T02 采样](../2026-12-11-complete-runtime-performance-sampling/tasks.md#a-final-verify)、[T03 最终精度与基准](../../../../Docs/Performance/OpenGLQualityCostBaseline.md)及 [T04 最终验证](../2026-12-12-verify-opengl-soak-and-resource-pressure/tasks.md#a-final-verify)核对有效输入、环境与结论。T01 已测 Windows x64、Intel RaptorLake-S Mobile、驱动 32.0.101.6129、OpenGL 4.6 Core 是历史对照。记录本次实际系统、设备、驱动和限制。配置、CRT 或源码变化会影响候选身份，按实际变化核对 Shader IR、接口、原生消费和资源寿命等受影响合同。证据不足时定向补验并保留未覆盖项。

## Risks / Trade-offs

- **构建机掩盖缺失依赖** → 检查两配置导入和加载来源，在不含开发路径的独立环境运行。普通机器上已经装过工具链的事实不能证明运行库齐全。
- **目录看似相同却少了延迟角色** → 按独立角色集逐项核对文件，再用真实路径切换触发首次加载。安装缺项与安装后损坏分开验证。
- **安装目录不可写或被重复使用** → 交付到新前缀，说明推荐用户可写位置。用独立副本验证拒绝与恢复，禁止把用户数据作为重装输入。
- **过度沿用历史结论** → 新安装包必须实际启动并完成编辑。已有能力只有在原证据和等效条件可查时复用，保留未覆盖的硬件与 profile。

## Migration Plan

保留原开发构建及上一份可用目录，先在新前缀安装并验证。用户迁移自行保存的场景和引用资产时保留项目相对关系，不合并不同版本的程序或 Shader。若候选失败，停用该副本、回到原目录并保留新文档和诊断。修复后重建受影响配置，再安装到新前缀。
