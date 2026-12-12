# Code Review

> 2026-12-12 B 第一次复核签收时的问题单，仅调整相对链接。维护者随后确认两轮实际配置，见[A 最终验证](tasks.md#a-final-verify)。[原件](../../../../build/artifacts/d17-t05/final-verify/signed/review-signed-original.md) SHA-256 为 `bf2b1a68ecdc8a138d8b8e3d8b863319ccd3b7a722dc9d9fee1506382ce5b024`。

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查无需关注 build 目录内容，只审核 Spec 实际开发内容。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | 2026-12-12 · B 第一次复核通过，CR-001 至 CR-005 已全部关闭。待 A 最终验证、同步与归档 |
| 模式 / 关联范围 | 单个 change [deliver-rebuildable-opengl-runtime](proposal.md) · [D17-T05](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d17-t05) |
| Agent-A / Agent-B 会话 | A 为本轮实施会话，B 为维护者调度的独立首审与复核会话 |
| A 整改版本 | `v2.0@a2b60093ea8d13d30974e5257ae000224357e370`，暂存区为空。17 份未暂存，10 份未跟踪。含 B 首审注释、两份 CMake、Editor、Renderer、Runtime、许可及文档。按[整改交接清单](../../../../build/artifacts/d17-t05/a1/handoff.json)逐项核对。[原交接清单](../../../../build/artifacts/d17-t05/handoff.json)与[首审记录](../../../../build/artifacts/d17-t05/a1/b-intake.md)保留作对照。 |
| A 建议的审查档位 | Y · GPT-6.3 Astra，high。安装规则与正式角色目录需要交叉核对，缺包时 View 的请求、替代路径与用户可见首因须逐项对应，还需核对静态 CRT、移植通知及证据复用边界。 [审查分级](../../../../Docs/Developments/AgentModels.md#review-tier) |
| B 实际审查配置 | 维护者已调度独立 B 会话。实际档位、模型与推理级别待维护者确认。 |
| 审查覆盖 / 排除项 | 核对[构建](../../../../Docs/Architecture.md#build)、[运行装配](../../../../Docs/Architecture.md#runtime)和[文档归属](../../../../Docs/Architecture.md#project-docs)，核对两份 CMake、Editor、Renderer、Runtime、交付指南与通知。沿产品角色目录、资源定位、帧前准备、View 接受、UI 合成、场景写入和采样报告核对消费者。未扩展到算法重审或全仓清理。 |
| 首审检查与限制 | [A 首交检查](tasks.md#a-local-evidence) · [标准安装命令](../../../../Docs/Build.md#runtime-install) · [A 首交摘要](../../../../build/artifacts/d17-t05/accept.log)。B 独立运行两种 CMake 配置及一对 Release 缺包与恢复检查，逐项核对以下证据。仅覆盖本机 Intel 32.0.101.6129，B 未重跑整套构建、桌面操作或长测。 |
| A 整改交接 | [整改范围与复查入口](tasks.md#a1-correction) · [一致性摘要](../../../../build/artifacts/d17-t05/a1/accept.log) · [九组正式回放](../../../../build/artifacts/d17-t05/a1/matrix.json)。仍建议 Y 档，重点核对安装前置、离线正文、View 失败信息的归属及清除时机。整改涉及的 Renderer、Runtime 注释已由 B 补齐。 |
| B 复核签收 | [签收输入与回放摘要](../../../../build/artifacts/d17-t05/b1/signed-intake.json)覆盖本次 27 份工作区文件及 1,583 份产品输入。A1 交接后仅增加 B 的注释和审查记录。正式程序与临时时序入口分别核对。 |

## 问题与整改

**复核通过。** 首审 2 项 P1、3 项 P2 均已关闭，未发现新的阻塞问题。各项保留首审位置与复现条件，整改后的结果以对应的 B 复核记录为准。

### CR-001 [P1] 请求构建树未生成的配置时，安装只复制文档仍返回成功

- **位置**　[根 CMakeLists.txt](../../../../CMakeLists.txt) 25–38 行和 [Runtime/CMakeLists.txt](../../../../Runtime/CMakeLists.txt) 91–118 行。
- **依据**　[交付增量](specs/project-baseline/spec.md)要求缺少必需产物时安装失败。[设计决策 1](design.md)要求不支持的配置在安装前给出诊断。
- **问题**　根规则只检查配置名称。VS 仅生成 Release 时，Debug 仍通过名称检查。带生成器表达式的 CRT 检查、程序、包和资产复制全部被 Release 条件跳过。无配置条件的说明及许可正常执行，调用方收到成功状态。
- **B 实跑**　CMake 3.30.0-rc4、VS 2022 x64、MSVC 19.44。以下命令在空目录执行，安装退出 0。[安装清单](../../../../build/d17-t05/b-review-config/install_manifest.txt)仅有 34 项，缺少 `Physara.exe`、全部 Shader 和四份资产。

```powershell
cmake -S . -B build/d17-t05/b-review-config -G "Visual Studio 17 2022" -A x64 '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded$<$<CONFIG:Debug>:Debug>' -DCMAKE_CONFIGURATION_TYPES=Release
cmake --install build/d17-t05/b-review-config --config Debug --prefix build/d17-t05/b-review-config/stage-debug
```

- **整改与验证要求**　在写入前核对请求配置确实存在于该构建树，检查本身须在缺少目标配置时也会执行。用新前缀重放，要求非零退出并说明缺少 Debug。保留正常双配置、动态 CRT 拒绝和单个按需包缺失的既有行为。
- [x] A 已整改并自检
- A 修正与证据　在 Runtime 的首条安装规则中查生成时固定的配置列表。检查独立于生成器表达式，缺配置时也会执行。沿 B 的 Release-only 命令用新目录请求 Debug，[安装报错](../../../../build/artifacts/d17-t05/a1/releaseonly.log)并非零退出，未创建前缀。[动态 CRT](../../../../build/artifacts/d17-t05/a1/dynamic.log)仍拒绝。另一配置保有同名包时，缺 [Release BloomPrefilter](../../../../build/artifacts/d17-t05/a1/missing-install.log) 仍中断复制。恢复后两配置各完整安装 422 项。
- [x] B 已复核通过
- B 复核与证据　核对配置列表由生成期写入，安装检查独立于各配置的生成器条件。在新建 VS 2022 x64 静态 CRT 树只生成 Release，再请求 Debug，[独立复跑](../../../../build/d17-t05/b1/guards/releaseonly/install-b1.log)退出 1，明确指出 Debug 未生成，未创建前缀。另核对 A 的动态 CRT 拒绝、缺包中止及双配置完整安装记录。

### CR-002 [P1] 随包通知遗漏实际编入程序的加载器与 JSON 代码归属

- **位置**　[RuntimeNotices.md](../../../../Runtime/RuntimeNotices.md) 第 24、30 行附近的 glad、json 条目及 [Runtime 安装规则](../../../../Runtime/CMakeLists.txt) 103–118 行。
- **依据**　[交付增量的离线材料要求](specs/project-baseline/spec.md)及[设计决策 3](design.md)覆盖实际使用的组件、移植和只写在源码头的声明。
- **问题**　[OpenGL 后端](../../../../RHI/OpenGL/CMakeLists.txt)链接的是生成的 [gl.c](../../../../ThirdParty/glad/src/gl.c)，其 SPDX 为 `(WTFPL OR CC0-1.0) AND Apache-2.0`。索引引导用户查看头部，但安装目录没有该头部，[glad/LICENSE](../../../../ThirdParty/glad/LICENSE)也未列出这组条款。[khrplatform.h](../../../../ThirdParty/glad/include/KHR/khrplatform.h) 的 2008–2018 Khronos 声明与总许可中另一版年份不同。
- **代码与包内核对**　[场景写入](../../../../Editor/Session/SceneDocumentWrite.cpp)和[报告序列化](../../../../Runtime/BenchmarkReport.cpp)调用 `dump()`。[json.hpp](../../../../ThirdParty/json/single_include/nlohmann/json.hpp) 17600、17625、17653、19544、19618 行可追到 UTF-8 解码和 Grisu2 浮点转换的独立署名。两配置各 33 份通知及许可中均找不到 `WTFPL`、`CC0-1.0`、`Hoehrmann` 或 `Florian Loitsch`，`json/LICENSE.MIT` 仅列 Niels Lohmann。
- **整改与验证要求**　按锁定源码补全生成代码的许可表达式、可离线查到的适用正文与对应声明。核对 JSON 单头另两处署名及实际使用范围。若来源无法确认，保留交付缺口交维护者判定。重新安装两配置，仅用包内文件逐项核对，更新清单及证据。
- [x] A 已整改并自检
- A 修正与证据　按 gl.c、gl.h 及 khrplatform.h 补入[随包通知](../../../../Runtime/RuntimeNotices.md)，新增 glad/LICENSES 下的两份 SPDX 正文，标出离线 Apache 2.0 正文。补齐 JSON 中 Hoehrmann、Loitsch、Hedley 和 Abseil 的归属，区分 C++20 未走的旧版兼容分支。[包内核对](../../../../build/d17-t05/a1/notices.py)在两配置各确认 35 项通知及许可、6 条标识或署名、4 份适用正文。与首交相比仅 exe、通知索引及两份新增正文有变化。
- [x] B 已复核通过
- B 复核与证据　从实际链接的 GLAD 加载器和 JSON 单头回查，两配置各 35 份许可与通知均与交付源文件一致。生成代码 SPDX、Khronos 平台头声明、JSON 的四处独立归属及正文入口均可离线查到。两份新增文本 SHA-256 与[来源登记](../../../../ThirdParty/README.md)相符。核对范围为锁定输入与包内材料。

### CR-003 [P2] 缺少 Bloom 程序时丢失具体角色和读取首因

- **位置**　[Forward.cpp](../../../../Engine/Renderer/Paths/Forward.cpp) 的 `FinishBloom`、[Workspace.cpp](../../../../Editor/Panels/Workspace.cpp) 的 `DrawBloom` 和 `Frame status`、[Benchmark.cpp](../../../../Runtime/Benchmark.cpp) 264–268、417–425 行。
- **依据**　[运行增量](specs/runtime-lifecycle/spec.md)要求在首次消费处说明具体资源或角色及原因。[View 的 Bloom 合同](../../../specs/view-preparation/spec.md)允许正常颜色旁路，[固定采样](../../../specs/runtime-lifecycle/spec.md)要求拒绝不符画质并保留原因。
- **B 实跑**　在独立 Release 副本只省去 `Shaders/Release/BloomPrefilter.pshader`，将参考场景另存为 [BloomCheck.scene.json](../../../../build/d17-t05/b-review-bloom/bin/Release/Assets/Scenes/BloomCheck.scene.json)，仅新增 `mainView.requested.bloom`，取 `low`、阈值 1、强度 0.1。从独立工作目录执行下列参数。原件与 A 交接前缀保持不变。

```text
Physara.exe --hidden --width=880 --height=600 --benchmark-scene=Assets/Scenes/BloomCheck.scene.json --benchmark-warmup=2 --benchmark-samples=3 --benchmark-vsync=0
```

- **问题**　[缺包回执](../../../../build/d17-t05/b-review-bloom/absent.json)中票据 218 的 Bloom 状态为 5，即 `ShaderUnavailable`。退出 1、零采样、正常关闭符合预期，但 stderr、`reason` 和 `lastPreparationReason` 仅给出 `Requested Bloom did not reach the accepted frame`。无法定位哪个阶段无法打开。只补回同一配置的包并重启后，[恢复回执](../../../../build/d17-t05/b-review-bloom/restored.json)显示 3 层 Bloom、票据 226–228、GPU 3/3 ready，退出 0。
- **交互链静查**　`CheckSwitchShader` 提供角色与原因，`FinishBloom` 仅保留枚举。成功旁路的颜色仍可确认当前不透明路径，`DrawBloom` 只显示通用状态，单独的 Bloom 缺包也不会触发新增的 `pathIssue`。Resources 的全局准备快照只保留一个错误，切换停靠页后需求还会变化。
- **整改与验证要求**　让当前效果的失败角色和首因随匹配请求保留，并用于固定采样的失败报告。保持交互旁路可用，避免误挂其他角色的全局错误。用上述同一场景复验缺包和恢复，并在正式 UI 核实能读到具体原因。核对共用该处理方式的其他可选效果。
- [x] A 已整改并自检
- A 修正与证据　把各效果的程序拒绝原因随本路颜色交给 View，Frame status 和固定采样只取匹配记录。用 B 的原场景和原参数重放，[缺包](../../../../build/artifacts/d17-t05/a1/proof-absent.out)时 stderr、reason 和 lastPreparationReason 一致报告 `BloomPrefilter: Cannot open input` 与实际路径，退出 1、零样本。[补回后重启](../../../../build/artifacts/d17-t05/a1/proof-recovered.out)为 3 层、GPU 3/3 ready。正式 Release 中还验证了[交互旁路与首因](../../../../build/artifacts/d17-t05/a1/bloomlastsplit-reason.png)及[同进程恢复](../../../../build/artifacts/d17-t05/a1/bloomlastsplit-recovered.png)。另实跑 HeightFog，其他共用效果按调用链核对。
- [x] B 已复核通过
- B 复核与证据　确认各效果的有界正文由本路持有，最终图按实际旁路原因筛选，固定采样按匹配票据取首个画质差异。B 在独立副本复跑原场景和参数，[缺包](../../../../build/d17-t05/b1/native/absent.out)票据 222 的状态为 5，退出 1、零样本，stderr 和两个原因字段均只带一次 `BloomPrefilter: Cannot open input` 前缀。[补回后](../../../../build/d17-t05/b1/native/recovered.out)为 3 层，票据 229–231，GPU 3/3 ready，退出 0。另同时省去 AO 过滤和 Bloom 预滤包，[首个失败](../../../../build/d17-t05/b1/screen/dual.out)指向 `ScreenAmbientOcclusionFilter`，当时 Bloom 仍在等待。复查 A 的正式界面旁路、同进程恢复及雾缺包证据。

### CR-004 [P2] 帧槽忙时，缺包原因可能只出现在没有呈现的 UI 批次

- **位置**　[Workspace.cpp](../../../../Editor/Panels/Workspace.cpp) 1362–1398 行、[Main.cpp](../../../../Runtime/Main.cpp) 428–455、572、608 行、[View.cpp](../../../../Engine/Renderer/View.cpp) 的 `Defer` 和 `ReportOpaquePreparation`。
- **依据**　[运行增量的场景缺包场景](specs/runtime-lifecycle/spec.md)及[路径切换合同](../../../specs/view-preparation/spec.md)要求旧策略继续出图时，最新请求及其失败原因仍可辨认。
- **问题**　以 A 的[缺 Deferred 包、仍显示 Forward](../../../../build/artifacts/d17-t05/missing2-error.png)为起点。路径失败由 `SelectOpaquePath` 在菜单布局后报告，原策略成功时不产生整帧错误。若下一轮三个槽均忙，`editor.Advance` 能读到失败，但该轮不呈现。随后 `view.Defer(SlotPending)` 清除 `preparationReported`。再取得槽时，菜单先读到 `HasPreparationIssue() == false`，直到本轮布局结束才重新报告失败。若每次呈现之间都夹有忙轮，用户持续看到 Forward，始终看不到该缺包条目。此项为调用顺序推导，未在本机强制制造持续槽忙。
- **整改与验证要求**　区分槽等待与同一请求最近一次实际准备失败，保证下一次可呈现的 UI 仍能解释缺包。请求、场景或结果变化后不能沿用旧诊断。重放一次“报告 Deferred 失败 → 无槽 → 恢复呈现 → 改选有效 Forward+”，核对原因可见、实际路径正确，成功后清除旧失败。
- [x] A 已整改并自检
- A 修正与证据　槽等待只更新当前就绪状态，保留同一请求的最近路径准备报告。切换请求或 Scene、更新文档或相机切镜、接受新结果后不再借出旧正文。用临时入口控制 Retry，实际加载缺包并出图。[时序日志](../../../../build/artifacts/d17-t05/a1/busy-test.err)中 89 轮等待后重新呈现均保留首因。[菜单](../../../../build/artifacts/d17-t05/a1/busy-test-slot.png)可见实际 Forward、请求 Deferred 和一次角色前缀。再改选 [Forward+](../../../../build/artifacts/d17-t05/a1/busy-test-plus.png) 后旧状态和正文均清除。此项为受控时序，未声称 GPU 自然饱和。
- [x] B 已复核通过
- B 复核与证据　确认 `Defer(SlotPending)` 保留原准备报告，换请求或场景时旧正文不再可借，接受目标路径后清除。B 比对受控入口与 Main 的差异，核对探针、链接输入与包身份，在独立隐藏副本缺 `DeferredLightingIbl` 时重放。[日志](../../../../build/d17-t05/b1/native/slots.err)中 151→152 至 327→328 共 89 对等待和恢复均保有首因，实际为 Forward。改选 Forward+ 后 `issue=0 oldDetail=0`，随后 `recovered clean=1`，退出 0。另查 A 的 View Settings 截图，角色前缀仅出现一次。此项控制取槽顺序，未测自然 GPU 饱和。

### CR-005 [P2] 配置专属输出目录可使安装后的 Shader 相对路径失效

- **位置**　[Runtime/CMakeLists.txt](../../../../Runtime/CMakeLists.txt) 46、76–77、91–94 行和 [Resources.cpp](../../../../Runtime/Resources.cpp) 18–32 行。
- **依据**　[设计决策 1–2](design.md)要求安装保留程序与同配置包的相对关系。[运行增量](specs/runtime-lifecycle/spec.md)要求整目录搬移后从当前副本取包。
- **问题**　路径头根据构建时 `TARGET_FILE_DIR` 生成，而安装固定为 `bin/<配置>` 和 `Shaders/<配置>`。B 在标准静态 CRT 配置上将 `-B` 换为 `build/d17-t05/b-review-layout`，另传 `-DCMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE:PATH=<该构建树绝对路径>/custom-out`。实际生成的 [Release 路径头](../../../../build/d17-t05/b-review-layout/Runtime/Private/Release/RuntimeResources.hpp)写入 `../Shaders/Release/EditorUi.pshader`。[安装脚本](../../../../build/d17-t05/b-review-layout/Runtime/cmake_install.cmake)仍把 exe 放在 `bin/Release`。这样首次加载将指向 `bin/Shaders/Release`，与实际安装目录相差一级。默认布局不受影响。此项核到生成结果，未编译自定义布局的产品。
- **整改与验证要求**　让安装布局与生成路径使用相同前提，或仅在安装时明确拒绝相对关系不匹配的构建树，保留普通开发构建。用上述覆盖项核对拒绝原因或搬移启动，再核对标准两配置路径。
- [x] A 已整改并自检
- A 修正与证据　生成头和安装检查共用从目标输出目录到 EditorUi 的相对路径。沿 B 的配置专属 custom-out 反例确认[生成头](../../../../build/d17-t05/a1/layout/Runtime/Private/Release/RuntimeResources.hpp)少一级，配置仍可生成，[安装](../../../../build/artifacts/d17-t05/a1/layout.log)在写入前非零退出。标准 Debug、Release 均生成 `../../Shaders/<配置>/EditorUi.pshader`，搬移后从含同名干扰文件的工作目录分别启动并正常退出。
- [x] B 已复核通过
- B 复核与证据　确认安装检查和路径头共用 `editorUiRelative`。独立配置同一 `custom-out` 反例，[路径头](../../../../build/d17-t05/b1/guards/layout/Runtime/Private/Release/RuntimeResources.hpp)仍按开发布局生成 `../Shaders/Release`，[安装](../../../../build/d17-t05/b1/guards/layout/install-b1.log)退出 1，说明路径不符且未写入前缀。两份标准构建头各 381 个相对包名与对应安装清单逐项一致。

**非阻塞建议**　[缺包菜单](../../../../build/artifacts/d17-t05/missing2-error.png)连续显示两次 `DeferredLightingIbl`。`RejectProductProgram` 与 `CheckSwitchShader` 都加了角色名前缀，后续可统一由一处加名，保留完整的读取原因。

**A 处理**　`CheckSwitchShader` 仅在已有原因未带本角色前缀时补名。CR-003 和 CR-004 的采样及菜单回放已核对。

## B 的注释覆盖

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| [根 CMake](../../../../CMakeLists.txt) | 核对并保留平台、目标装配和顶层安装说明 | 现有检查覆盖配置名及 Physara 的 CRT 选择 | 根文件字节参与 [Shader 编译指纹](../../../../Engine/Shader/CMakeLists.txt)，未做无关调整 | 已复核配置检查与执行顺序 |
| [Runtime CMake](../../../../Runtime/CMakeLists.txt) | 保留各模块职责和私有依赖，补齐 UI 与按需角色的来源 | 区分构建前置、文件安装及失败留下的部分前缀 | 补充生成路径前提和许可分目录原因 | 已复核清单及布局前提 |
| [Workspace.cpp](../../../../Editor/Panels/Workspace.cpp) | 通读菜单、控件、面板、快捷键和意图派发 | 补充 View 正文借用期、路径准备与帧恢复的区别 | 说明同场景回执、缩放手势和后续显示状态解析 | 已复核路径及效果正文来源 |
| [Viewport.cpp](../../../../Editor/Viewport/Viewport.cpp) | 核对布局、命中、图像命令、状态叠加 | 补充诊断路径空值、同批借用、裁剪后无索引和旧图身份 | 说明候选代与提交票据、实际颜色及字形预备 | 当前无独立缺口 |
| [StaticDraw.cpp](../../../../Engine/Renderer/Draw/StaticDraw.cpp)、[ForwardShaderPreparation.cpp](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp) | 核对绘制批次与程序准备边界 | 说明如何按程序角色和管线键区分拒绝与等待 | 补充 AO、接触阴影和反射的组合顺序及角色名前缀去重 | 无 |
| [Forward.hpp](../../../../Engine/Renderer/Paths/Forward.hpp)、[Forward.cpp](../../../../Engine/Renderer/Paths/Forward.cpp) | 核对每路工作色、帧槽和图出口 | 补充拒绝正文持有期、分配失败和收尾撤回 | 说明槽复用时重置来源、程序检查及组图容量的先后关系 | 无 |
| [View.hpp](../../../../Engine/Renderer/View.hpp)、[View.cpp](../../../../Engine/Renderer/View.cpp) | 分开说明路径准备、接受颜色和效果回执 | 明确正文借用期、无槽保留和换代失效 | 核对场景、请求、相机及实际画面身份 | 无 |
| [Frame.cpp](../../../../Runtime/Frame.cpp)、[Benchmark.cpp](../../../../Runtime/Benchmark.cpp) | 核对两路组图、发布与采样 | 说明各路诊断来源及采样时的借用范围 | 说明图准入后封存、交换后复制首因 | 无 |

## 本轮验收与留存

- [x] B 已完成[任务 5.2](tasks.md)的独立首审与注释，实际调度配置仍待维护者确认。
- [x] B 已完成任务 5.4，独立复核通过。代码正确性和注释可读性均通过，CR-001 至 CR-005 全部关闭，非阻塞建议已处理。
- **签收版本**　`v2.0@a2b60093ea8d13d30974e5257ae000224357e370` 加 A1 交接工作区和本轮 B 注释。按相对路径升序对 `路径<TAB>小写 SHA-256<LF>` 的 UTF-8 字节求 SHA-256，1,583 份产品输入合计 `2b1ccf42b9552caa49fe66c7bcbb03e0f369a92d6b3966ef501c38fd91b37e22`。实际原生检查使用 A1 的 [Debug](../../../../build/artifacts/d17-t05/a1/Debug-installed.json) 与 [Release](../../../../build/artifacts/d17-t05/a1/Release-installed.json) 候选，其中 B 自行回放用 Release 和单列的受控入口。B 复核补注释后未重编译，8 份源码与 A1 构建副本去除独立注释及行尾字段说明后逐字节一致，无宏续行或指令改动。
- **整改证据**　B 核对 A1 交接的 17 份未暂存、10 份未跟踪、1,583 份源输入及其构建副本、192 份登记材料，摘要匹配。Debug 和 Release 各 422 项，程序及每份 Shader 与实际构建输出一致，Release ZIP 逐项读回相符。复查 [A1 九组原始报告](../../../../build/artifacts/d17-t05/a1/matrix.json)的程序、场景、角色内容、路径、AA、交换和正常退出，GPU 27/27 ready，三组 TAA 均已解析。
- **复核范围**　B 独立执行 CR-001、003、004、005 的定向回放及 CR-002 的离线核对。可见交互使用 A 登记的截图和操作记录，受控取槽由临时入口驱动。接触阴影、SSR、景深的独立缺包分支按代码核对。未在其他硬件重测，未重新执行完整压力或性能验证。内嵌字体的中文路径显示限制仍在。

### 首审留存

- **B 核对输入**　改注释前核对分支、HEAD、空暂存区、8 份未暂存及 8 份未跟踪文件，16 项 SHA-256 与交接一致。[源输入](../../../../build/artifacts/d17-t05/source.json) 1,581 项一致。独立按 ProductVariants 和派生表还原 380 个 Renderer 角色，加 EditorUi 后与[Debug](../../../../build/artifacts/d17-t05/Debug-installed.json)和[Release](../../../../build/artifacts/d17-t05/Release-installed.json)的各 381 包无差集。每配置清单 420 项逐项核对，包内摘要、角色及配置指纹匹配。PE 导入记录未见动态 MSVC 运行库。四项参考资产与[登记](../../../../Assets/README.md#forward-参考场景)一致。
- **复用 A 的原生证据**　[九组报告索引](../../../../build/artifacts/d17-t05/matrix.json)对应的原始报告中，程序、实际加载角色内容、请求与有效路径及 AA 相符，27/27 GPU ready，三组 TAA 均已解析。核对了[缺基础 UI](../../../../build/artifacts/d17-t05/final-noUI.err)、[缺源码](../../../../build/artifacts/d17-t05/source2-resources.png)、[只读拒绝](../../../../build/artifacts/d17-t05/release2-denied.png)、[重开 48 lx](../../../../build/artifacts/d17-t05/again2-value.png)和[恢复画面](../../../../build/artifacts/d17-t05/again2-restored.png)。中文路径可有缺字。两份 T04 清单对应的 381 包分别与当前配置的 IR、接口、反射及依赖匹配。[T01 的 36 组阶段摘要](../../../../build/artifacts/d17-t05/t01-roles.json)与原始链接记录和当前 Release 材质角色匹配，仅复用对应范围。
- **B 本地检查**　独立反例及限制见各 CR。OpenSpec 1.13.2 单 change 严格校验通过。B 未改行为，三份注释文件去除独立注释行后与交接输入逐字节一致。复查宏和续行，重新配置后两份安装脚本和两配置资源头摘要不变。A 整改时按实际输入更新交接，根 CMake 如有改动须计入 Shader 指纹。

### 后续交接

- **A 最终验证**　尚未执行。由 A 核对签收输入，完成最终 verify，在 change tasks 留存配置、版本、证据和限制，再执行同步、归档。
- **归档及重置条件**　完成独立闭环、最终验证、结论留存与归档后再按模板重置。当前保留本问题单。
