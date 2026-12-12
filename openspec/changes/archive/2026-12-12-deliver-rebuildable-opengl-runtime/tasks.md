# Tasks

## 1. A 建立配置隔离的产品安装入口

- [x] 1.1 按[设计](design.md)在根及 Runtime CMakeLists 接入按配置安装，保留普通开发配置。先核对新交付树的配置结果及最终程序、静态依赖的 CRT 选项，确保 Debug 与 Release 分开、无混用。对不能满足依赖的配置确认安装给出原因。在 [Docs/Build.md](../../../../Docs/Build.md) 写明前置、配置和按配置构建及安装的实际命令。
- [x] 1.2 在现有 EditorUi 和 Renderer 包依赖登记处收集安装文件，沿用实际 exe 到配置资源的相对关系。核对生成规则、目标依赖、按需派生角色和相对安装目的地，确保只有一套包生成者，不引入第二份手写角色表。检查生成的安装规则只列出对应配置的正式包及程序。
- [x] 1.3 从无历史产物的目录按说明离线配置、构建 Debug 和 Release 的 Physara。记录实际版本、变更输入、工具链、配置与构建结果，核对 exe、生成接口和各自的包来自新树，源码未写入生成物。普通开发入口只复查受影响部分。临时材料限于 `build/d17-t05/` 和 `build/artifacts/d17-t05/`。

## 2. A 完成随包输入及安装检查

- [x] 2.1 明确安装[四份参考输入](../../../../Assets/README.md#forward-参考场景)并保留相对路径。核对场景、glTF、外部 buffer 及环境依赖，逐项对照登记摘要和授权范围。排除扫描整个 Assets 树、用户文档与工作区设置的规则。
- [x] 2.2 按实际依赖、内嵌字体、移植代码及 Shader 来源配置许可与通知，补随包短说明。对照[第三方登记](../../../../ThirdParty/README.md)、[移植来源](../../../../RHI/README.md)及源码内声明核对正文、归属和资产许可。检查说明涵盖两配置用途、系统前提、搬移、打开与另存、权限、运行选项和错误处置。必需许可未确认时保留缺口。
- [x] 2.3 分别安装到新前缀，以正式程序角色目录另加 EditorUi 为预期，核对每种配置的 exe、完整包名集合、文件摘要、四份资产、许可和离线可读的本地链接。放一份无关包作排除对照。核对 PE 导入，排除未随包提供的非系统依赖、构建驱动及测试材料。记录差集为空后停止，包数量只作辅助。
- [x] 2.4 在隔离的交付构建树暂时移开一个按需角色包，保留另一配置的同名包。确认安装非零退出且指出缺项。用正式构建恢复缺项并安装至新前缀，复核受影响文件。保留失败和恢复结果，后续仅使用完整候选。

## 3. A 验证安装后的资源定位与失败边界

- [x] 3.1 沿 [Runtime 增量](specs/runtime-lifecycle/spec.md) 核对实际模块定位、项目路径、用户布局、截图和开发源入口。把两个完整安装目录分别搬到含中文和空格的独立位置，从有同名干扰资源的另一目录启动。隔离原输入、原构建树、开发 PATH 与旧缓存并记录方法，核对实际模块来源。两配置均观察无参数可见空编辑器、可绘制时的 UI 呈现和正常退出 0。核对布局来自独立用户目录，截图路径沿用匹配证据或按变化补查。以一次 `--hidden --poll-limit=12` 对照同一装配，确认无工作目录写入。
- [x] 3.2 在 3.1 的无源码会话中打开参考场景，核对正常受光且无热重载告警。另显式指定不存在的绝对 `--shader-source-root`，核对热重载原因、有效包可用及无隐式源码回退。仅在行为或提示有缺口时修正对应入口，核对使用说明与实际输出。
- [x] 3.3 在 Release 副本分别缺少 EditorUi 和首次请求的单一路径专用包。前者须有指向 UI 包的首因、有序退出 1，后者须能定位角色、保留编辑响应且没有错误接受该路径。改选资源齐全的路径须能正常呈现。核对同名干扰包没有补位，失败说明与实际处理一致。
- [x] 3.4 在独立副本制造一处可达的另存写入拒绝，确认原场景、路径和未保存编辑保留，无隐式改存，错误原因可见。改用可写目标并确认匹配写入成功。可和 4.1 合用同一会话。本组若修正了生产输入，重新构建、安装并复核受影响结果。

## 4. A 完成用户流程与基线核对

- [x] 4.1 按离线说明用安装的 Release 正式编辑器打开 ForwardReference，选择 Physical Lighting，观察可识别的几何、照明及环境。把方向灯从 96 lx 调为 48 lx，另存为新的 `Assets/Scenes/*.scene.json`，退出后从另一工作目录重启并重开。核对新值、模型 sourceVersion、当前正常画面、退出结果及原四份摘要。保留正式交互与文件证据，采样或辅助探针不能单独证明操作完成。
- [x] 4.2 对照[既有覆盖](../2026-12-11-verify-opengl-baseline-conformance/coverage.md)、[精度及质量基准](../../../../Docs/Performance/OpenGLQualityCostBaseline.md)和[压力验收](../2026-12-12-verify-opengl-soak-and-resource-pressure/tasks.md#a-final-verify)核对 D17 支持范围。以本次安装的 Release 实际切换 Forward、Forward+、Deferred，核对匹配的新受光输出和按需角色。逐项对齐三路径 × None、FXAA、1:1 HDR TAA 及目标静态 glTF/GLB 组合、明确拒绝或回退的证据。CRT、包或其他输入影响对应结论时定向补验，覆盖完整即停止。
- [x] 4.3 对照[交付增量](specs/project-baseline/spec.md)记录两配置来源、安装与运行身份、操作系统、GPU、驱动、OpenGL、命令、实际结果、复用依据和未覆盖项。按验证后的命令复核 Docs/Build.md 与包内说明，在副本中查到许可和故障提示。严格校验 change、检查 diff 和链接。必需项缺失则保留待验收，不扩大硬件或性能结论。

## 5. 独立审查、整改与复核

- [x] 5.1 A 在完成实现及本地检查后，按[分级依据](../../../../Docs/Developments/AgentModels.md#review-tier)在[当前问题单](review-signed.md)登记推荐 B 档位、映射模型和具体风险，交接基准、暂存及未暂存改动、新增文件、安装与回放身份、命令及限制。更新工作包为待审，核对待 B 项未勾选后交由维护者调度。
- [x] 5.2 B 在独立会话核对合同、完整变更文件、直接消费者及安装证据，补齐涉及的第一方文件注释。在问题单记录维护者确认的实际档位、模型与推理级别、覆盖及稳定 CR 编号或无发现结论，仅确认自己的审查项。
- [x] 5.3 A 按 CR 逐项整改，定向重建和复查受影响的安装与原生行为，登记含 B 注释的新候选及证据。只确认自己的整改项，无需整改时注明依据。
- [x] 5.4 B 独立复核全部正式问题、最终候选、注释及对应证据，分别给出正确性与可读性结论并签收明确版本。未通过的保留原编号，回到 A 整改。各会话只确认自己负责的项。

## 6. A 最终验证、同步及 D17 收尾

- [x] 6.1 B 签收后核对签收输入与安装候选，执行最终 OpenSpec verify 和必要的原生复验。逐项核对两份增量、D17-T01 至 T05 的完成条件、[覆盖索引](../../../../Docs/Developments/Coverage.md)与 M4 出口。把签收版本、建议和实际配置、CR 结论、注释范围、证据及限制保存在本任务记录。D17 必需证据不全时保留待验项，暂缓同步与归档。签收后若代码或构建输入改变，交回 B 复核受影响部分。
- [x] 6.2 最终验证通过后仅同步本次 `project-baseline` 和 `runtime-lifecycle` 增量。核对原有目的、要求和场景完整，新要求只出现一次，执行严格校验并记录结果。
- [x] 6.3 保存签收问题单原件及可追溯副本，确认待归档范围后归档本 change。核对归档内容、相对链接、活动列表与全量严格校验，成功后按[模板](../../../../Docs/CodeReview.md.tpl)重置当前问题单。失败保留现场。
- [x] 6.4 证据齐全且已归档后更新 [D17-T05 和阶段出口](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d17-t05)及[当前阶段](../../../../Docs/Developments/Developments.md#current-stage)，核对全部基线工作包、实际支持和遗留限制。按[阶段分级](../../../../Docs/Developments/AgentModels.md#development-tier)在后续阶段入口记录 A 的 M/N 建议、关键依据及对应模型，保留 [D18 可选](../../../../Docs/Developments/D18-D19-Extensions.md#dev-d18)和 [D19 可直接接续](../../../../Docs/Developments/D18-D19-Extensions.md#dev-d19)的关系。核对链接与状态后结束。

<a id="a-local-evidence"></a>
## A 实施与本地检查记录

2026-12-12，基于 `v2.0@a2b60093ea8d13d30974e5257ae000224357e370` 及本轮工作区。本节保留 A 首交时的检查，当前候选见[首审整改与自检](#a1-correction)。配置与运行材料位于 `build/d17-t05/`，回执位于 `build/artifacts/d17-t05/`。临时目录可清理，复验依据为本文的输入、命令与观察判据。

### 构建与安装 · 1.1–2.4

- 使用 Windows x64 10.0.26300.10251、CMake 3.30.0-rc4、Visual Studio 17 2022 生成器、MSVC 19.44.35228、SDK 10.0.26100.0。由仓库实际文件制作临时 `src`，无旧构建、缓存、Git 元数据和开发检查。按[安装说明](../../../../Docs/Build.md#runtime-install)将 `-S .` 换为该副本，构建另加 `--parallel 8 -- /nr:false`。两个配置从新树构建成功，没有下载步骤。普通开发树另行配置，仍为动态 CRT，安装明确拒绝。静态交付树 26 个含 CRT 设置的编译目标均为 Debug /MTd、Release /MT。RelWithDebInfo 安装拒绝。
- 首版实跑发现安装副本的路径标签和失败原因问题。修正两份 Editor 源码与用户说明后，用同一配置重新构建两个 Physara、安装至新前缀并核对临时树与工作区的 1,581 份有效输入。仅 exe、Readme.md 相对首版发生变化。最终候选分别见 [Debug 清单](../../../../build/artifacts/d17-t05/Debug-installed.json)、[Release 清单](../../../../build/artifacts/d17-t05/Release-installed.json)、[源输入](../../../../build/artifacts/d17-t05/source.json)及[检查摘要](../../../../build/artifacts/d17-t05/accept.log)。
- 独立链接当前 PhysaraShader 导出 ProductPrograms 的 380 个唯一角色，另加 EditorUi。逐一核对所选配置、包内角色、校验摘要和安装及搬移字节。两份前缀各 420 文件，程序 1、包 381、参考输入 4、说明 1、通知与许可文件 33。未登记的 `Unregistered.pshader` 未进入安装。四份参考输入的 SHA-256 与[授权记录](../../../../Assets/README.md#forward-参考场景)一致。对照 18 个上游来源，包括内嵌字体、RHI 和 Shader 移植、源码头与传递依赖，许可正文和原始通知在包内可读。
- 首版仅移开 Release 的 `DeferredLightingIbl.pshader`，Debug 同名包仍在。安装非零退出，指出所缺 Release 文件。构建 `PhysaraShaderPackageDeferredLightingIbl` 后安装至新前缀，420 份全同。最终该包仍为 `1433ab6c04ef1fc8804b885298c12d937b43c742cacf76fc0a64511bfeb32f1d`。沿用相同安装规则、包与配置的拒绝证据。 [缺包](../../../../build/artifacts/d17-t05/missing.log) · [恢复](../../../../build/artifacts/d17-t05/rebuild.log)
- 本轮干净前缀保留于 `build/d17-t05/stage-current/{Debug,Release}`。Debug exe SHA-256 为 `0595ed05a587dd0fef702d065e0be87d70874feb767a25b2304755aea4b74ec3`，Release 为 `cecde87b0625d3a67f499ee1edc91690315bccbce3a109d8efb40d2a24bdcd13`。本地 Release ZIP 为 `a38ee996ca1675ce0cc770a0b7d3a068762e55f3d4741c5991dc3f0fa0fee757`，从 ZIP 逐项读回与干净前缀一致。未对外发布。

### 原生交互与错误恢复 · 3.1–4.1

- 在同一主机将完整前缀复制到 `搬移 验证` 下，临时源码、两个构建目录和原安装前缀均已改名，原路径不可用。进程 PATH 只保留 Windows 系统目录，另设独立用户与临时目录、两个含干扰文件的工作目录。两配置直接导入均只含 OPENGL32、bcrypt、GDI32、KERNEL32、USER32、SHELL32、IMM32。可见会话各观察到 59 个模块，除产品、系统和厂商驱动目录外有本机 Nahimic 音效组件，未从开发工具目录载入依赖。没有在另一台裸机上实跑。 [环境](../../../../build/artifacts/d17-t05/release2.json) · [模块](../../../../build/artifacts/d17-t05/release2.modules)
- 两个正式 exe 无参数均可见、空文档、停靠编辑器可用，正常退出 0。两配置各执行 `--hidden --poll-limit=12` 返回 0。用面向本进程窗口的 Win32 菜单、鼠标和字符输入操作正式产品，仅捕获该窗口。Debug 执行 File → Capture Screenshot → FrameOutput with UI，得到 1280×720 PNG。布局及截图均在隔离的 LOCALAPPDATA 下，工作目录无写入。 [Debug](../../../../build/artifacts/d17-t05/debug2-start.png) · [Release](../../../../build/artifacts/d17-t05/release2-start.png)
- 通过 File → Open Scene 打开 ForwardReference，选择 Physical Lighting。等待 HDR 环境准备结束，分别确认 [Forward](../../../../build/artifacts/d17-t05/release2-forward.png)、[Forward+](../../../../build/artifacts/d17-t05/release2-plus.png)、[Deferred](../../../../build/artifacts/d17-t05/release2-deferred.png) 受光画面及有效路径。首版固定显示 Forward，现从所示场景的实际受光路径取名，阴影和材质诊断仍按自身模式显示。普通会话无源码告警。另显式指定不存在的绝对开发根，[Resources](../../../../build/artifacts/d17-t05/source2-resources.png) 显示 Failed 和具体路径，已接受物理画面与普通会话图像字节相同。
- 独立副本缺 EditorUi，另有 Debug 正确包，仍[报告首因](../../../../build/artifacts/d17-t05/final-noUI.err)并退出 1。另一个副本仅缺 DeferredLightingIbl，先进入 Forward 再请求 Deferred。首版切到同一停靠区的 View Settings 会让布局等待覆盖准备原因，现可在视口可见时打开 [Frame status](../../../../build/artifacts/d17-t05/missing2-error.png) 查到请求路径、缺包角色和打开失败原因，实际颜色沿用 Forward。改选 [Forward+](../../../../build/artifacts/d17-t05/missing2-recover.png) 后恢复，错误菜单消失。内嵌字体不能完整显示中文目录，菜单的路径片段可显示问号，角色、文件名和原因可读。实际文件访问使用宽路径，基础 UI 错误的标准错误流保留 UTF-8 路径。
- 用 Inspector 将方向灯 96 lx 改为 48 lx，另存至只读副本 Denied.scene.json 得到 [Win32 5](../../../../build/artifacts/d17-t05/release2-denied.png)，原路径和未保存状态保留。另存 [MyLighting.scene.json](../../../../build/artifacts/d17-t05/release2-saved.png) 成功，退出后换工作目录并沿用隔离布局，重新打开[确认 48 lx](../../../../build/artifacts/d17-t05/again2-value.png)和 [Deferred 画面](../../../../build/artifacts/d17-t05/again2-restored.png)。两实例 sourceVersion 均为 `19bc38d466634badb6be69ccd70f5be73d79dfe9c0bda7f5c5a51d6ef1495700`，新文件 SHA-256 为 `c9bed880599be2f8dbf223fab04fdad0a65b1c514df58baec427bf5b0eca1438`。原四份输入和拒绝目标保持原字节。 [操作序列](../../../../build/artifacts/d17-t05/release2.actions)

### 交付能力与复用边界 · 4.2–4.3

- 本机 Intel RaptorLake-S Mobile Graphics Controller，32.0.101.6129，OpenGL 4.6 Core，GLSL 4.60。对最终 Release 另取独立安装副本，复用 T04 签收的 B 场景原文及参考依赖，仅替换 `mainView.requested.opaquePath` 与 `antiAliasing`。实际执行 `--hidden --width=880 --height=600 --benchmark-scene=Assets/Scenes/<组合>.scene.json --benchmark-warmup=2 --benchmark-samples=3 --benchmark-vsync=0`。逐项核对 exe、场景、实际加载的各包内容、正常交换和关闭。每组 11 个 drawItems、3 个有效采样，27/27 GPU ready，TAA 三组均确认 resolve。仅作交付验证，各进程票据独立，不比较耗时。 [九组摘要](../../../../build/artifacts/d17-t05/matrix.json)

| 路径 | None | FXAA | 1:1 HDR TAA |
|---|---|---|---|
| Forward | 219–221 | 223–225 | 221–223 |
| Forward+ | 215–217 | 217–219 | 218–220 |
| Deferred | 219–221 | 223–225 | 217–219 |

- 两配置各 381 包的 IR、ABI、反射、角色与依赖逐项匹配 T04 签收清单所指原始包。构建配置导致新编译指纹，使用当前 exe 和包作运行验收。对照 [T01 资产覆盖](../2026-12-11-verify-opengl-baseline-conformance/coverage.md#coverage-assets)，从 12 份 glTF/GLB × 三路径原始记录按 digest 找到实际链接的 VS、FS，36/36 均匹配[当前包的阶段摘要](../../../../build/artifacts/d17-t05/t01-roles.json)。覆盖核心与 MASK、IOR、清漆及 sheen、各向异性、薄膜、透明、薄壁和体积。复核原始 required 拒绝和 optional 退路，T01 以来 Asset 导入与 TinyGLTF 源未改。该复用只证明对应导入及材质角色，未重跑全部材质样件。已变的 GBuffer 精度按 [T03 修正后的基准](../../../../Docs/Performance/OpenGLQualityCostBaseline.md)及本次 Deferred 实跑核对。
- 沿用 T04 已验收的持续运行和资源压力范围，本轮未重做长测、跨屏及全套故障注入。没有扩展到其他硬件、驱动、系统、MSAA 产品 profile 或 Vulkan。源码、包、消费及恢复各有定向证据后停止，待独立复核。

<a id="a-handoff"></a>
### A 交接 · 5.1

本 change 严格校验通过，已核对 diff、文档本地链接和锚点。建议 B 用 Y 档，当前映射 GPT-6.3 Astra，high。重点核对安装清单与延迟角色、静态 CRT 和通知范围、缺包时请求与实际输出的身份、菜单诊断及复用边界。实际审查配置待维护者调度，B 的结论待填写。 [当前问题单](review-signed.md) · [待审版本与原始回执索引](../../../../build/artifacts/d17-t05/handoff.json)

<a id="a1-correction"></a>
## A 首审整改与自检 · 5.3

2026-12-12，B [首审记录](../../../../build/artifacts/d17-t05/a1/b-intake.md)提出 2 项 P1 和 3 项 P2。A 在相同分支和基准上纳入 B 的 Runtime CMake、Workspace、Viewport 注释，逐项修改并自检。当前以[整改交接清单](../../../../build/artifacts/d17-t05/a1/handoff.json)为准，原清单及其截图只证明首交范围。暂存区为空，17 份未暂存、10 份未跟踪。仍建议 Y 档，重点复核安装前置、离线通知、两路 View 各效果回执与路径失败的有效期。B 已在[问题单](review-signed.md)登记首审，实际配置待确认。5.2、5.4 由 B 确认，当前未签收。

### 配置、布局和随包通知 · CR-001、002、005

- 按首交工具链及[标准入口](../../../../Docs/Build.md#runtime-install)，以 B 的 VS 2022 x64 静态 CRT 参数分别增加 `-DCMAKE_CONFIGURATION_TYPES=Release` 并安装 Debug，或增加 `-DCMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE:PATH=<构建树>/custom-out` 并安装 Release。前者在不依赖目标配置生成条件的检查中[拒绝未生成的 Debug](../../../../build/artifacts/d17-t05/a1/releaseonly.log)，后者共用路径头的相对路径表达式，因生成的是 `../Shaders/Release` 而[拒绝不兼容布局](../../../../build/artifacts/d17-t05/a1/layout.log)。另用默认[动态 CRT](../../../../build/artifacts/d17-t05/a1/dynamic.log)安装。三者均非零退出，未建立目标前缀。
- 对首交的独立静态树更新[1,583 份输入](../../../../build/artifacts/d17-t05/a1/source.json)，执行 `cmake --build build/d17-t05/product --config <配置> --target Physara --parallel 8 -- /nr:false` 重建 [Debug](../../../../build/artifacts/d17-t05/a1/Debug.log) 与 [Release](../../../../build/artifacts/d17-t05/a1/Release.log)。沿用首交空树验证，本轮为增量重建。暂时移开 Release 的 BloomPrefilter，Debug 同名包仍在，[安装中断](../../../../build/artifacts/d17-t05/a1/missing-install.log)并指出所缺路径。恢复原件后安装到 `build/d17-t05/a1/stage/<配置>`。运行前把临时源码和构建树分别改名保留为 `src-a1`、`product-a1`。
- 根据 GLAD 生成文件、Khronos 头与 JSON 单头补齐离线正文索引、署名和适用分支。分别从包内[核对通知及正文](../../../../build/artifacts/d17-t05/a1/notices.log)。对照首交，仅 exe、RuntimeNotices.md 和新增的两份 SPDX 正文有变化。两配置各 422 项，含程序 1、包 381、参考输入 4、说明 1、通知及许可 35。所有 Shader 与首交逐字节一致，再核对 T04 的 IR、ABI、反射及依赖。PE 直接导入仍为首交的 7 个系统 DLL。
- [Debug 清单](../../../../build/artifacts/d17-t05/a1/Debug-installed.json)及 [Release 清单](../../../../build/artifacts/d17-t05/a1/Release-installed.json)对应的程序 SHA-256 分别为 `b5452a085809e5396f3ae71075f509fe9e8f4d92e72102cc50b9beba986baf40`、`9daa8c462e8ecf0361edb229a63c9b6d0d0f28536bfe118cc6c6eaa0dc84ef18`。两配置保持 `../../Shaders/<配置>`，搬移到含中文和空格的目录后从带干扰文件的工作目录执行 `--hidden --poll-limit=12` 均退出 0。缺 Release EditorUi 且有 Debug 同名包时仍[拒绝启动](../../../../build/artifacts/d17-t05/a1/final-noUI.err)。[Release 候选 ZIP](../../../../build/artifacts/d17-t05/a1/Physara-2.0.0-Windows-x64-Release.zip)回读 422 项匹配，SHA-256 为 `39248000ef3c5fa40b683eaa34d4a4f6bfdf7c074db99b946d413d4e28b5e3cb`。 [一致性摘要](../../../../build/artifacts/d17-t05/a1/accept.log)

### 效果旁路和等待后的诊断 · CR-003、004

- 各效果独立保留具体程序的拒绝原因，随本路颜色发布到 View。固定采样按已接受画质的第一个不符项取对应原因，UI 核对场景与请求身份。对 B 的 BloomCheck 原文件（SHA-256 `ee510c269713c094dba73fa2d6464eaaa89bb60139a79edaec7a5ddc2af24551`）重放[首审参数](../../../../build/artifacts/d17-t05/a1/proof-absent.json)。早期试跑副本被另存改写，排除该组，以下仅采用重新核对原件的副本。
- 只移除 Release BloomPrefilter 时，[缺包回执](../../../../build/artifacts/d17-t05/a1/proof-absent.out)票据 230，状态 5，零采样并正常关闭，退出 1。[stderr](../../../../build/artifacts/d17-t05/a1/proof-absent.err)、reason 和 lastPreparationReason 均为一次角色前缀、Cannot open input 及完整 UTF-8 路径。只补回原包并[重启](../../../../build/artifacts/d17-t05/a1/proof-recovered.out)后 3 层 Bloom，票据 226–228，GPU 3/3 ready，退出 0。另用正式 Release 的可见窗口核对[旁路菜单](../../../../build/artifacts/d17-t05/a1/bloomlastsplit-reason.png)与[同进程补包恢复](../../../../build/artifacts/d17-t05/a1/bloomlastsplit-recovered.png)，恢复后条目消失。内嵌字体仍可能将中文目录显示为问号。
- 另开启解析雾并省去 HeightFog 及 BloomPrefilter 两包，[该次报告](../../../../build/artifacts/d17-t05/a1/mixed.out)按首个不符项给出 HeightFog 的读取失败，Bloom 当时仍在等待。AO、接触阴影、SSR、景深沿准备、回执、UI 和采样链静查，未逐项做缺包注入。
- 路径准备失败与本轮槽等待分开保存。仅在 `build/d17-t05/a1/` 使用[临时入口](../../../../build/d17-t05/a1/probe.py)和同次 Release 的其余 9 个对象及库，控制请求与取得帧槽的时序。实际加载 ForwardReference，缺 DeferredLightingIbl 时请求 Deferred，交替返回 Retry 和真实取槽。[日志](../../../../build/artifacts/d17-t05/a1/busy-test.err)记录 89 轮等待后再呈现（361→362 至 537→538），均保留失败。[菜单](../../../../build/artifacts/d17-t05/a1/busy-test-slot.png)显示实际 Forward、请求 Deferred 和不重复的角色首因。第 90 次等待后请求 [Forward+](../../../../build/artifacts/d17-t05/a1/busy-test-plus.png)，旧问题及正文清除，实际路径恢复，退出 0。此项为受控回放，未证明真实 GPU 持续占满帧槽。
- 同一 Intel 设备、首交参数和场景变体，使用本次正式 Release 重新执行[三条路径 × 三种抗锯齿](../../../../build/artifacts/d17-t05/a1/matrix.json)。逐组匹配 exe、场景、加载的程序内容、有效路径及 AA，27/27 GPU ready，三组 TAA 均已解析。未用于比较性能。未改的场景另存与重开、开发源码缺失、历史材质及压力覆盖沿用首交限定范围，未在新程序上重跑这些项目。
- 交接前完成 `git diff --check`、本地文档链接及锚点核对，OpenSpec [单 change](../../../../build/artifacts/d17-t05/a1/strict-change.json)和[全量](../../../../build/artifacts/d17-t05/a1/strict-all.json)严格校验均通过（53/53）。此处只确认 A 的 5.3，最终 verify、同步及归档留待 B 签收后执行。

<a id="a-final-verify"></a>
## 6.1 最终验证与签收留存

2026-12-12，OpenSpec 1.13.2，spec-driven。A 建议 Y 档（GPT-6.3 Astra，`high`）。维护者在 B 签收后确认，独立首审和第一次复核均实际使用 **X 档（GPT-6.3 Astra，`xhigh`）**。签收原文保留当时的待确认字段。B 已勾选 5.2、5.4 及五项 CR，确认代码正确性与注释可读性均通过。首审覆盖两份 CMake、Workspace 与 Viewport，复核另覆盖 StaticDraw、Forward 及程序准备、View、Frame 和 Benchmark 的完整文件职责、借用期、失败与发布顺序。

- [B 签收输入](../../../../build/artifacts/d17-t05/final-verify/signed/signed-intake.json)对应 `v2.0@a2b60093ea8d13d30974e5257ae000224357e370`，暂存区为空。逐项匹配 17 份未暂存与 10 份未跟踪文件，1,583 份产品输入的集合 SHA-256 为 `2b1ccf42b9552caa49fe66c7bcbb03e0f369a92d6b3966ef501c38fd91b37e22`。核过[问题单原件](../../../../build/artifacts/d17-t05/final-verify/signed/review-signed-original.md)和[任务原件](../../../../build/artifacts/d17-t05/final-verify/signed/tasks-signed-original.md)。
- [最终对账](../../../../build/artifacts/d17-t05/final-verify/verification.json)核过首交 167 项、A1 交接 192 项和 B1 复核 20 项材料，重算两套安装清单、各 381 份 Shader、Release ZIP 及 9 组原始采样的角色、内容、场景与交换结果。正式程序为上文 A1 的 Debug 和 Release。B1 的 8 份源码相对 A1 构建副本只有独立注释和两处行尾说明差异，去除这些说明后代码相同，未改变宏续行、指令或行号语义。按 L0 复用已签收的原生结果，最终核验未重编译或重复采样。
- CR-001、005 经 B 另建工程重放。仅生成 Release 时安装 Debug 及改变相对布局的 Release 安装均退出 1，未写入前缀。CR-002 经 B 核对锁定源码、两份新增正文和两配置离线材料。CR-003 经 B 复跑 Bloom 缺包，票据 222 的失败角色与首因匹配，恢复后 229–231 三笔 GPU ready。另缺 AO 过滤与 Bloom 预滤时，报告首个实际失败的 AO 角色。CR-004 经 B 用受控入口独立重放 89 对等待与恢复，改选 Forward+ 后旧诊断清除。角色名前缀重复的建议也已处理。

| 核对维度 | 结论 |
|---|---|
| 完整性 | 接手时 18/22，实施、自检与独立审查全部完成。初检列出的四个待办依次为本项登记、6.2 同步、6.3 归档与问题单复原、6.4 阶段收尾。后两项依赖归档结果，按实际完成时点勾选。 |
| 正确性 | 两份增量共 5 项新增需求、11 个场景，逐项核过实现、消费者和证据。无修改、移除或改名需求。 |
| 一致性 | 设计的五项决定均有对应实现。沿用产品目标、现有程序角色、相对路径、正式编辑与图形入口，临时试验均在 build 下。未发现设计偏差、遗漏场景或代码风格待改项。 |

| 需求与场景 | 实现及验收依据 |
|---|---|
| 按配置完整安装，2 个场景 | [根工程](../../../../CMakeLists.txt) 25–38 行与 [Runtime 装配](../../../../Runtime/CMakeLists.txt) 19–46、92–111 行。首交在空树构建，A1 双配置重建与新前缀安装，逐项对照角色集、程序、静态 CRT 和 PE 导入。缺所选配置的必需包时安装失败，恢复后才采用完整副本。 |
| 授权输入与离线指导，2 个场景 | Runtime CMake 113 行起显式列出四份输入，摘要匹配[资产登记](../../../../Assets/README.md#forward-参考场景)。核对[用户入口](../../../../Runtime/Runtime.md)、[离线通知](../../../../Runtime/RuntimeNotices.md)及 35 项许可材料。安装集合不含私人文档、其它资产或测试文件。 |
| 验收产品及证据差异，2 个场景 | [文档发布](../../../../Editor/Session/SceneDocuments.cpp) 539–594 行、[实际路径](../../../../Editor/Viewport/Viewport.cpp) 128–212 行。复用未改变的交互写入与重开链，核对原件、另存 48 lx、模型身份与新画面。A1 用实际安装的 Release 重跑九组，27/27 GPU ready。首交、A1 与 B 的受控回放均按各自身份核对。 |
| 搬移定位与无源码运行，2 个场景 | [资源定位](../../../../Runtime/Resources.cpp) 17–32 行及 [Main](../../../../Runtime/Main.cpp) 663–746、819–881 行。搬移后可见与隐藏模式共用入口，独立工作目录有同名干扰文件。按首交原始模块记录、布局、截图及开发源码根失败回放核对，A1 两配置隐藏启动正常。 |
| 首次消费故障，3 个场景 | [基础 UI](../../../../Editor/ImGui/UiRenderer.cpp) 543 行、[View](../../../../Engine/Renderer/View.cpp) 480–504、827–870 行、[菜单](../../../../Editor/Panels/Workspace.cpp) 1371–1433 行及[采样](../../../../Runtime/Benchmark.cpp) 217–280、414 行。缺 UI 包退出 1，缺场景包保留实际路径及诊断，改选可恢复。拒写保留原件与未保存编辑，仅成功提交更新另存路径。 |

### D17 与 M4 出口核对

[覆盖索引](../../../../Docs/Developments/Coverage.md)包含 60 行架构、16 行 glTF 及 profile、35 行工程归属。对照 [T01 覆盖表](../2026-12-11-verify-opengl-baseline-conformance/coverage.md)，109 行适用，两行 Vulkan 留给 D19。按[阶段清单](../../../../build/artifacts/d17-t05/final-verify/baseline.json)核对 D00 至 D17 的 100 个工作包，归档前只有 T05 的三项交付勾选待完成。

- [D16 出口](../2026-12-11-verify-editor-workflow-and-shutdown/tasks.md#a-final-verify)已验收编辑、撤销、保存重开、重导入、异步拾取与截图、诊断及关闭。[T01](../2026-12-11-verify-opengl-baseline-conformance/tasks.md#a-final-verify)已核对设备限制、原生行为、混合 DPI 与静态 glTF/GLB。沿用其 12 份样件的 36 组实际材质角色证据，范围见上文 4.2，目标外 required 仍拒绝。
- [T02](../2026-12-11-complete-runtime-performance-sampling/tasks.md#a-final-verify)已按真实呈现票据区分预热、采样、等待和关闭结算。[T03](../2026-12-12-establish-opengl-quality-cost-baseline/tasks.md#a-final-verify)及[精度子项](../2026-12-12-correct-deferred-hdr-precision/tasks.md#a-final-verify)已完成七类负载、质量与成本复算，保留[复测配方](../../../../Docs/Performance/OpenGLQualityCostBaseline.md)。本次无新增性能结论。
- [T04](../2026-12-12-verify-opengl-soak-and-resource-pressure/tasks.md#a-final-verify)已验收 18 轮、1,214.384 秒持续运行，以及多 View、容量环回、旧代退休、部分初始化失败与在途关闭。本次没有改变这些资源的所有者、预算或提交协议。[T05](#a1-correction)补齐完整安装、搬移、编辑与资源错误处理。M4 的必需合同均有证据，进入同步与归档。
- 支持声明限本机 Windows x64、Intel RaptorLake-S Mobile、驱动 32.0.101.6129、OpenGL 4.6 Core，三路径单样本 None、FXAA、1:1 HDR TAA。未在其它设备或独立裸机上验证。中文路径在内嵌字体下可能缺字。D18 的选配 profile 与 D19 的 Vulkan 尚未实施。

<a id="spec-sync"></a>
## 6.2 主规格同步

2026-12-12，仅同步 [project-baseline](../../../specs/project-baseline/spec.md) 和 [runtime-lifecycle](../../../specs/runtime-lifecycle/spec.md)。前者由 15 项需求、32 个场景增至 18 项、38 个，后者由 10 项、39 个增至 12 项、44 个。两份主规格原始字节均完整保留，新增内容逐项匹配增量，5 个新需求标题各出现一次。没有删除、改名或覆盖旧场景。[单项验证](../../../../build/artifacts/d17-t05/final-verify/verify-change.json)与[主规格严格校验](../../../../build/artifacts/d17-t05/final-verify/spec-validation.json)均通过，主规格 52/52。 [同步对账](../../../../build/artifacts/d17-t05/final-verify/spec-sync.json)

<a id="archive-closeout"></a>
## 6.3 归档与问题单复原

2026-12-12，归档前[严格校验](../../../../build/artifacts/d17-t05/final-verify/pre-archive-validate.json)通过 53/53。OpenSpec 报告 20/22，剩余两项包含归档后操作。两份主规格已分别同步并复查，使用 OpenSpec 1.13.2 的 `archive deliver-rebuildable-opengl-runtime --skip-specs --yes --json` 避免重复写入。归档[回执](../../../../build/artifacts/d17-t05/final-verify/openspec-archive.json)中的 `specsUpdated: false` 仅指移动步骤。含 .openspec.yaml 在内的[六份工件](../../../../build/artifacts/d17-t05/final-verify/archive-move.json)在移动前后逐字节一致。

调整归档相对链接并保存[签收阅读副本](review-signed.md)，问题单原件 SHA-256 为 `bf2b1a68ecdc8a138d8b8e3d8b863319ccd3b7a722dc9d9fee1506382ce5b024`。复查归档链接、主规格和[活动列表](../../../../build/artifacts/d17-t05/final-verify/active.json)，确认无活动 change，[归档后全量校验](../../../../build/artifacts/d17-t05/final-verify/post-archive-validate.json)通过 52/52。随后将实时问题单按[模板](../../../../Docs/CodeReview.md.tpl)恢复并[逐字节比对](../../../../build/artifacts/d17-t05/final-verify/ledger-reset.json)。

<a id="m4-exit"></a>
## 6.4 D17 阶段出口与 M4

2026-12-12，[阶段清单复查](../../../../build/artifacts/d17-t05/final-verify/milestone.json)确认 D00–D17 共 100/100 个基线工作包已完成，M4 在[最终验证](#a-final-verify)所列设备、profile 与限制内通过。用户按[安装说明](../../../../Docs/Build.md#runtime-install)和[随包指南](../../../../Runtime/Runtime.md)可从可写副本启动、打开、编辑、另存并重新打开参考场景。签收的[Release 本地运行包](../../../../build/artifacts/d17-t05/a1/Physara-2.0.0-Windows-x64-Release.zip)未对外发布。

已更新[当前阶段](../../../../Docs/Developments/Developments.md#current-stage)与[D17 出口](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d17-exit)。[D18](../../../../Docs/Developments/D18-D19-Extensions.md#d18-development-tier) 五项按需选定，[D19](../../../../Docs/Developments/D18-D19-Extensions.md#d19-development-tier) 八项可从 M4 直接接续。按各阶段完整范围均建议 A 使用 M 档（GPT-6.3 Astra，`high`）。未启动后续工作包。

收尾复核共 22/22 项完成。对归档、开发计划、覆盖索引、交付说明、当前问题单及两份主规格的 17 份文档，核对 995 个本地链接和其中 706 个锚点，未发现失效引用。签收后产品输入未变。
