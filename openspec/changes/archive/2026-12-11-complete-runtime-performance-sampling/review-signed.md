# Code Review

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查无需关注 build 目录内容，只审核 Spec 实际开发内容。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | **2026-12-11 · B 第二轮整改复核通过，7/7 已签收。** 两项 P1、五项 P2 均关闭，待 A 最终验证、同步及归档。 [签收依据](#b-recheck-2) |
| 模式 / 关联范围 | D17-T02 同一 Runtime 性能采样。 [Change](proposal.md) |
| Agent-A / Agent-B 会话 | A 为 D17-T02 实施会话，B 为维护者调度的独立审查及复核会话。 |
| 首审版本 | `v2.0@d967f44edbb387575da0d215e3aa02d311eb9889` 加 A 首轮送审工作区。23 份第一方源/构建输入集合摘要 `d47e410c3fb0badc9510a09244fdd227abff8405e7b42381111d7b7632c0cc1b`。B 补注释后的接手集合另存。 [首审候选清单](../../../../build/d17-t02/a-handoff.json) · [B 注释后接手输入](../../../../build/d17-t02/a-correction-1/b-intake.json) |
| 首轮整改候选 | 同一基准加已含 B 注释的整改工作区，暂存区为空。27 份生产输入集合 SHA-256 `7d23d97c4aff7a254fcb441cc5160acc5e57d4894c32542d1e2f6f369eeed8e3`。Release exe SHA-256 `40b60c54e7dd703c4d69e7dcaf1f1080258a99fb90356a3ba54f68e6b97a74c4`。 [整改候选清单](../../../../build/d17-t02/a-correction-1/a-correction-handoff.json) · [整改复验](tasks.md#a-correction-1) |
| B 首轮复核后交回 | 27 份生产输入集合 SHA-256 `8af9cbc16c01abefb1e22517c85133a35ede7e11a4d52305f424f86d69ad1417`。本轮在 11 份 C++ 文件中只改注释。 [接手及证据摘要](../../../../build/d17-t02/b-recheck-1/checks.json) |
| 第二轮整改候选 | 同一基准加 B 注释与第二轮整改。29 份生产输入集合 SHA-256 `b49bceb915309aed6149d51f019e4c5f2250c35c7535282b5430132894e75c92`。Release exe SHA-256 `4c14bc5fb5b141cb73cafbf2beb921a491c9d283dc41c977ea2087b7ac5055f0`。 [复核候选清单](../../../../build/d17-t02/a-correction-2/a-correction-handoff.json) |
| B 签收版本 | 同一基准加第二轮整改与 B 最终注释。29 份生产输入集合 SHA-256 `342ac294d6112a45ff913f3e28a5a0c554fa35c6e8c07b85dedbfa6b8df0bb62`。 [逐文件摘要与证据](../../../../build/d17-t02/b-recheck-2/checks.json) |
| A 建议的审查档位 | **X，GPT-6.2 Astra `xhigh`**。重点独立核对当前主 View、实际交换及晚到计时的跨轮配对，扩展材质/实际灯表与画质准入，以及在途关闭与 Debug 栈空间修正。 [审查分级](../../../../Docs/Iteration/AgentModels.md#review-tier) |
| B 实际审查配置 | B 角色已指定，实际档位、模型和推理级别待维护者确认。 [调度约定](../../../../Docs/Iteration/AgentModels.md#review-tier) |
| 审查覆盖 / 排除项 | 首审 23 份，首轮复核 27 份，第二轮复核共 29 份。对照两份增量规格和设计，核对场景打开、实际材质与环境、灯表、叠加、交换、计时及关闭。本轮重点检查 Shader 程序表的准备进度、采样观察与冻结清单的来源。未扩大至 D17-T03 或 D17-T04。 |
| 检查入口、结果与限制 | B 在同一 Windows x64、Intel OpenGL 4.6 设备执行第二轮 9 组回放，复算 A、B 本轮 17 份报告。Debug 及跨屏 DPI 变化复用 A 的本轮记录。长组与图像捕获为首审版本证据。 [第二轮复核](#b-recheck-2) · [首轮复核](#b-recheck-1) · [首审](#b-first-evidence) |

## 问题与整改<a id="review-findings"></a>

各项保留首审版本的定位、现象及 A 的整改证据。首审位置按当轮 B 补注释后的行号和符号记录。首轮复核通过 6 项，剩余的 [CR-006 冻结后失败路径](#cr-006-recheck-1)已在[第二轮复核](#cr-006-recheck-2)通过。

### CR-001 [P1] 编辑器叠加可以在冻结后增减，报告仍给出相同的 Shader 清单和 UI 范围

- 位置：[Frame.cpp](../../../../Runtime/Frame.cpp) `ExecuteFrame` 1208、`RenderFrame` 2790、2973、3184–3200，[Benchmark.cpp](../../../../Runtime/Benchmark.cpp) `PinAcceptedInputs` 296–323、`ObserveFrame` 410–445，[ForwardShaderPreparation.cpp](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp) 1480–1537。
- 依据：[固定输入及正常窗口合成](specs/runtime-lifecycle/spec.md) 和[程序身份、实得 UI 范围](specs/render-frame-statistics/spec.md)。[设计第 2 节](design.md#input-identity)要求在首次完整呈现冻结。
- 问题：叠加程序可在同一 Shader 代内继续补备，图也可因容量撤下叠加。`attempt.overlayPresented` 已知，却没有传给采样器。采样器只在第一次预热抄录当时已装载的角色，后续只比较代号。用同一程序和场景，仅改变隔离副本中 `EditorOverlay.pshader` 是否可用，[完整包](../../../../build/d17-t02/b-review/FastRuntime.json)和[缺包](../../../../build/d17-t02/b-review/no-overlay.json)均退出 0，`build/scene/window/view/loadedShaderContentHashes/scopes` 相同，均没有 EditorOverlay 摘要。完整包每帧 10 次 Draw，缺包每帧 9 次，稳定后分别为 11 和 8 个存活 Pass。
- 整改与验证要求：按主路实际合成回执确认和冻结 UI 范围，等待必需的冷准备，记录对应的角色摘要。普通叠加缺失或中途撤下时明确处理差异，不能把不同范围的帧混入同组。重放上述配对，确认正常组在首个合格预热及采样中均含实际叠加身份，缺包或中途旁路有可核对的原因和有效性结论。
- [x] A 已整改并自检
- A 修正与证据：采样器读取当次窗口交换的实际叠加回执，同一次 Shader 代中的冷准备只记等待。首个合格预热冻结 `EditorOverlay` 摘要，此后每帧核对实际合成。完整包 5/5 帧各有 10 次 Draw，缺包退出 1 且零预热和样本。注入图准入拒绝沿原 `dropOverlay` 重建旁路，已接受的 2 帧保留，随后退出 1。 [完整包](../../../../build/artifacts/d17-t02/a-correction-1/overlay-full.json) · [缺包](../../../../build/artifacts/d17-t02/a-correction-1/overlay-missing.json) · [运行中旁路](../../../../build/artifacts/d17-t02/a-correction-1/controlled-overlay-drop.json)
- [x] B 已复核通过
- B 复核与证据：通过。`RenderFrame` 将最终合成回执和旁路原因随交换提交给 `ObserveFrame`。冷准备只放行 `ShaderPending` 继续等待。核对[完整组](../../../../build/artifacts/d17-t02/b-recheck-1/FastRuntime.json)的固定叠加、`EditorOverlay` 摘要及 5 帧各 10 次 Draw。[缺包](../../../../build/artifacts/d17-t02/b-recheck-1/overlay-missing.json)在预热前退出 1。[受控撤下](../../../../build/artifacts/d17-t02/b-recheck-1/overlay-drop.json)保留已合成的 2 个样本，票据 13 明示未合成并退出 1。已核对装载身份与实际合成的注释。

### CR-002 [P1] 体积材质退回薄壁后仍能通过固定画质准入

- 位置：[StaticDraw.cpp](../../../../Engine/Renderer/Draw/StaticDraw.cpp) `PrepareDraw` 1052–1061、1171–1180，[Forward.cpp](../../../../Engine/Renderer/Paths/Forward.cpp) `CollectLayerDraws`，[Benchmark.cpp](../../../../Runtime/Benchmark.cpp) 265–285、375–406，[BenchmarkReport.cpp](../../../../Runtime/BenchmarkReport.cpp) `Materials` 154–180。
- 依据：[拒绝工作量缩减](specs/runtime-lifecycle/spec.md)和[已接受材质角色](design.md#input-identity)。[体积变换合同](../../../../Engine/Renderer/Prepare/VolumeGeometry.hpp)允许普通渲染明确退回薄壁，采样须识别这项减载。
- 问题：`CheckVolumePath` 返回 `PathRange` 或 `Shear` 后仍有一个折射 Draw，`volumeFallback` 只用于帧间比较。首帧退路可直接成为基准，`CheckQuality` 又仅在已有色散回执时比较档位。给 `reference-01` 的槽 0 设置 transmission 0.8、dispersion 0.08，将厚度从 [0.5](../../../../build/d17-t02/b-review/Volume.json) 改成 [1e-38](../../../../build/d17-t02/b-review/Fallback.json)，体积从 1 变 0，薄壁从 0 变 1，色散变为 null，仍取得 5 个样本并退出 0。[混合场景](../../../../build/d17-t02/b-review/Mixed.json)另有一个正常体积时，全局色散仍显示 RGB，单项退路同样丢失。
- 整改与验证要求：在首帧和后继帧逐项核对已接受的体积退路，报告目标、实际角色及退路原因。请求体积实际只交付薄壁时判为无效并退出 1。用正常、退路和混合三组确认，保留原本只请求薄壁或无活动色散的合法场景。
- [x] A 已整改并自检
- A 修正与证据：逐项检查已接受材质的 `volumeFallback`，报告实体代、模型版本、源槽、请求体积、实际薄壁和退路原因。单项及混合 `path_range` 都在预热前退出 1，混合正体积仍保留色散回执。正常体积、无活动色散和原生薄壁各完成 5 个样本。 [单项退路](../../../../build/artifacts/d17-t02/a-correction-1/volume-fallback.json) · [混合退路](../../../../build/artifacts/d17-t02/a-correction-1/volume-mixed.json) · [正常体积](../../../../build/artifacts/d17-t02/a-correction-1/volume-volume.json) · [无活动色散](../../../../build/artifacts/d17-t02/a-correction-1/volume-volumenodispersion.json) · [薄壁](../../../../build/artifacts/d17-t02/a-correction-1/volume-thinwall.json)
- [x] B 已复核通过
- B 复核与证据：通过。按已接受颜色计划逐 Draw 检查 `volumeFallback`。[单项](../../../../build/artifacts/d17-t02/b-recheck-1/Fallback.json)、[混合](../../../../build/artifacts/d17-t02/b-recheck-1/Mixed.json)均记录 `path_range`，另以父级非均匀缩放和子级旋转触发 [shear](../../../../build/artifacts/d17-t02/b-recheck-1/Shear.json)。三组均保留实体、模型版本、槽 0 和 `volume → refractive`，零预热、零样本、退出 1。混合组另一体积仍有色散。[正常体积](../../../../build/artifacts/d17-t02/b-recheck-1/Volume.json)、[无色散体积](../../../../build/artifacts/d17-t02/b-recheck-1/VolumeNoDispersion.json)、[原生薄壁](../../../../build/artifacts/d17-t02/b-recheck-1/ThinWall.json)均完成 5 帧。已补逐项检查的原因。

### CR-003 [P2] 无受光表面时，合法的天空或 Unlit 输出被判为环境丢失

- 位置：[Benchmark.cpp](../../../../Runtime/Benchmark.cpp) `CheckQuality` 224–228、`ObserveFrame` 375–378，[EnvironmentGpu.cpp](../../../../Engine/Renderer/Lighting/EnvironmentGpu.cpp) `PrepareEnvironment` 223–241、300–302。
- 依据：[按当前 View 需要的用途交付环境](../../../specs/environment-lighting/spec.md)和[合法裁剪、实际参绘角色](design.md#input-identity)。
- 问题：环境 owner 只在存在受光 Draw 时启用 IBL，天空独立。采样器在检查实际受光者前就把整份文档环境与回执比较。将参考相机移至 x=100，零可见表面且天空已正确交付，[天空和照明均开启](../../../../build/d17-t02/b-review/SkyLit.json)退出 1，仅关闭[无消费者的照明](../../../../build/d17-t02/b-review/Sky.json)就退出 0。[只剩 5 个 Unlit 表面](../../../../build/d17-t02/b-review/OnlyUnlit.json)也在零样本时误报环境遗漏。
- 整改与验证要求：用完整可绘工作集确定本帧应消费的环境用途，分别核对天空、实际照明、源及设置。区分无适用读者和应参绘项被丢弃。重放上述三组，同时保持有受光者却缺少已请求 IBL 时拒绝。
- [x] A 已整改并自检
- A 修正与证据：先核对可绘集完整性，再按实际受光 Draw 确定 IBL 适用性。独立核对天空、源和设置。天空和照明均开启但无可见表面、仅天空、仅 5 个 Unlit、仅排序 BLEND 受光四组分别取得 5 个样本。扣除最后一组的 IBL 接受回执后退出 1、零预热和样本。 [天空双请求](../../../../build/artifacts/d17-t02/a-correction-1/environment-skylit.json) · [仅天空](../../../../build/artifacts/d17-t02/a-correction-1/environment-sky.json) · [Unlit](../../../../build/artifacts/d17-t02/a-correction-1/environment-onlyunlit.json) · [仅透明受光](../../../../build/artifacts/d17-t02/a-correction-1/environment-litblendibl.json) · [受控缺回执](../../../../build/artifacts/d17-t02/a-correction-1/controlled-ibl-omitted.json)
- [x] B 已复核通过
- B 复核与证据：通过。先核对绘制完整性，再按受光 Draw 判断 IBL 是否适用，独立比较天空、源和设置。[天空双请求](../../../../build/artifacts/d17-t02/b-recheck-1/SkyLit.json)和[仅天空](../../../../build/artifacts/d17-t02/b-recheck-1/Sky.json)均为零表面且交付天空，[5 个 Unlit](../../../../build/artifacts/d17-t02/b-recheck-1/OnlyUnlit.json)无受光者，[仅 BLEND](../../../../build/artifacts/d17-t02/b-recheck-1/LitBlendIbl.json)实际交付 IBL，四组各 5 帧。对最后一组[受控扣除 IBL 回执](../../../../build/artifacts/d17-t02/b-recheck-1/ibl-omitted.json)后在预热前退出 1。`MatchesEnvironment` 的说明与消费者一致。

### CR-004 [P2] 非法场景路径绕过启动参数校验

- 位置：[Main.cpp](../../../../Runtime/Main.cpp) `ParseOptions` 129–134、`main` 732–763、`RunProduct` 645–651，[SceneDocumentRead.cpp](../../../../Editor/Session/SceneDocumentRead.cpp) `ParseScenePath` 221–236。
- 依据：[采样选项格式和退出码](specs/runtime-lifecycle/spec.md)及[启动参数合同](../../../specs/runtime-lifecycle/spec.md)。语法错误须在原生初始化前退出 2。
- 问题：路径只判断非空。四项齐备时，`--benchmark-scene=Assets/Scenes/a.json` 到创建宿主和编辑器后才报后缀错误，实测退出 1 并输出 preparing 报告。改用 `--benchmark-scene=../a.scene.json --help` 则实测退出 0。
- 整改与验证要求：在处理帮助和创建宿主前共用项目相对路径、允许目录和文件名语法检查。两例均应退出 2，仅写参数诊断。合法帮助仍退出 0，路径合法但文件缺失或损坏仍走文档错误和退出 1。
- [x] A 已整改并自检
- A 修正与证据：启动和 Editor 共用 `SceneDocumentPath::Parse`，采样将语法已验证的路径传给普通 Open 作业。错后缀、目录越界加 `--help` 均只写参数诊断并退出 2，合法帮助退出 0。合法路径的缺失和损坏分别进入文件作业，输出准备失败报告并退出 1。 [错后缀](../../../../build/artifacts/d17-t02/a-correction-1/wrong-suffix.stderr.txt) · [目录越界](../../../../build/artifacts/d17-t02/a-correction-1/outside-help.stderr.txt) · [合法帮助](../../../../build/artifacts/d17-t02/a-correction-1/help.stdout.txt) · [文件缺失](../../../../build/artifacts/d17-t02/a-correction-1/missing-document.json) · [文件损坏](../../../../build/artifacts/d17-t02/a-correction-1/damaged-document.json)
- [x] B 已复核通过
- B 复核与证据：通过。`wmain` 在解释帮助前经 `SceneDocumentPath::Parse` 校验，`SceneDocuments::Begin` 将已验证的路径交给原文件作业。[错后缀](../../../../build/artifacts/d17-t02/b-recheck-1/wrong-suffix.stderr.txt)和[越界加帮助](../../../../build/artifacts/d17-t02/b-recheck-1/outside-help.stderr.txt)均退出 2 且 stdout 为空，[合法帮助](../../../../build/artifacts/d17-t02/b-recheck-1/valid-help.stdout.txt)退出 0。[缺失](../../../../build/artifacts/d17-t02/b-recheck-1/Missing.json)和[损坏](../../../../build/artifacts/d17-t02/b-recheck-1/Broken.json)经文件作业退出 1。已补词法校验、实际访问及请求所有权说明。

### CR-005 [P2] Windows 窄字符参数直接写入 UTF-8 报告，场景名失真

- 位置：[Main.cpp](../../../../Runtime/Main.cpp) 132、647、729–732，[Benchmark.hpp](../../../../Runtime/Benchmark.hpp) `BenchmarkOptions::scene`，[BenchmarkReport.cpp](../../../../Runtime/BenchmarkReport.cpp) 395、420。
- 依据：[正式场景入口](specs/runtime-lifecycle/spec.md)和[可复现的 UTF-8 输入身份](specs/render-frame-statistics/spec.md)。
- 问题：读取文件时由 `filesystem::path` 转换窄参数，`requestedPath` 则将同一串本机代码页字节直接交给 JSON。实测[中文文件名](../../../../build/d17-t02/b-review/透明场景.json)成功打开且退出 0，`openedPath` 为 `Assets/Scenes/透明场景.scene.json`，请求字段却含多个 U+FFFD。按报告复用参数无法定位同一文件。
- 整改与验证要求：从 Windows 无损参数取得路径，把同一请求按明确的编码分别交给文件系统和 UTF-8 输出，确认拥有期覆盖报告。重放中文名及一个本机窄代码页无法表示的合法文件名，核对两处路径、原始文件 SHA-256 和按报告重放的结果。
- [x] A 已整改并自检
- A 修正与证据：`wmain` 分别交付原生宽字符路径与自持 UTF-8 请求。`透明场景.scene.json` 及 Windows ANSI 936 无法表示的 `视口🎨.scene.json` 均核对 `requestedPath`、`openedPath` 和文件 SHA-256。两个文件按报告复制参数重放，各取得 5 个有效原生 GPU 样本。 [中文](../../../../build/artifacts/d17-t02/a-correction-1/unicode-cjk.json) · [含补充平面字符](../../../../build/artifacts/d17-t02/a-correction-1/unicode-outside-acp.json) · [复制参数重放](../../../../build/artifacts/d17-t02/a-correction-1/unicode-outside-acp-again.json)
- [x] B 已复核通过
- B 复核与证据：通过。核对原生参数、UTF-8 转换和报告字符串的持有期。分别按[中文](../../../../build/artifacts/d17-t02/b-recheck-1/cjk.json)和[补充平面字符](../../../../build/artifacts/d17-t02/b-recheck-1/unicode.json)报告的 `requestedPath` 原样重放。[中文重放](../../../../build/artifacts/d17-t02/b-recheck-1/cjk-replay.json)和[补充平面字符重放](../../../../build/artifacts/d17-t02/b-recheck-1/unicode-replay.json)均与对应实开路径、文件 SHA-256 和原场景记录相符，四次均有 5 个有效 GPU 样本。已注明 ASCII 前缀与两种编码的边界。

### CR-006 [P2] 失败报告未完整保留已观察票据的灯集与程序身份

- 位置：[Benchmark.cpp](../../../../Runtime/Benchmark.cpp) `PinAcceptedInputs` 296–323、`ObserveFrame` 373–442，[BenchmarkReport.cpp](../../../../Runtime/BenchmarkReport.cpp) 340–358、395–404。
- 依据：[失败报告的实际差异、灯集与缺失状态](specs/render-frame-statistics/spec.md)以及[不合格帧的事实留存](specs/runtime-lifecycle/spec.md)。
- 问题：保存 `lastObserved` 后，画质或材质拒绝会在复制灯表前返回。A 的[扩展项拒绝](../../../../build/artifacts/d17-t02/dropped-extension.json)中 `visibleLights=deliveredLights=3`，同份报告的 `scene.lights=[]`，程序清单也只剩 UI。与[真实零灯](../../../../build/d17-t02/b-review/NoLight.json)无法仅从空表区分。B 的 SkyLit 和 OnlyUnlit 也出现可见灯非零而清单为空。
- 整改与验证要求：在拒绝时保留已有的本次观察身份，与冻结的合格基准分开。尚未取得的数据用明确的缺失状态表示，已知零灯才写空表。以扩展拒绝、零灯成功及文档损坏三组区分已观测、确认空和不可用，拒绝行仍不得计入预热或采样。
- [x] A 已整改并自检
- A 修正与证据：扩展材质拒绝在 `view.lastObserved` 的实际票据留下 3 盏可见及已交付灯和本次装载的程序。可采样的零灯组写 `scene.lights=[]`。损坏组没有观察到帧，照实写 `null`。拒绝组均零预热和样本。 [已观测的拒绝](../../../../build/artifacts/d17-t02/a-correction-1/rejected-extension.json) · [已知零灯](../../../../build/artifacts/d17-t02/a-correction-1/zero-lights.json) · [不可用](../../../../build/artifacts/d17-t02/a-correction-1/damaged-document.json)
- [x] B 已复核通过
- B 复核与证据：**第二轮通过。** [最后交换、清单来源及反例重放](#cr-006-recheck-2)
- B 首轮复核与证据：**当时仅部分修复，保留 CR-006。** [扩展项拒绝](../../../../build/artifacts/d17-t02/b-recheck-1/DroppedExtension.json)已在原票据保留 3 盏灯和已装载程序，冻结清单为空值。[零灯成功](../../../../build/artifacts/d17-t02/b-recheck-1/NoLight.json)的 `scene.lights=[]` 与[未取得观察](../../../../build/artifacts/d17-t02/b-recheck-1/Broken.json)的 `null` 已可区分。冻结后从帧观察函数外退出仍丢失最后票据的两份清单，见[复现与下一轮验收条件](#cr-006-recheck-1)。已分开说明观察值和冻结值的用途，整改后需复核二者的关联。

<a id="cr-006-recheck-1"></a>
#### CR-006 首轮复核仍未通过的路径

- **触发**　在隔离副本用 `--hidden --benchmark-warmup=1 --benchmark-samples=300 --benchmark-vsync=0`，分别传入 `--benchmark-scene=Assets/Scenes/FastRuntime.scene.json` 和 `--benchmark-scene=Assets/Scenes/NoLight.scene.json`。采样过程中只向本次进程的 Physara 窗口发送 `WM_CLOSE`。两次均退出 1，最后观察票据等于最后样本票据。 [独立关闭回放](../../../../build/d17-t02/b-recheck-1/Close.py) · [进程与结果摘要](../../../../build/d17-t02/b-recheck-1/closes.json)
- **实测**　[有灯](../../../../build/artifacts/d17-t02/b-recheck-1/close-lit.json)收得 43 帧，票据 53 的可见和交付灯数均为 3。[零灯](../../../../build/artifacts/d17-t02/b-recheck-1/close-zero.json)收得 42 帧，票据 52 两数均为 0。两份 `view.lastObserved` 的 `lights`、`loadedShaderContentHashes` 均为 `null`。顶层首帧冻结清单仍有 3 盏或 0 盏灯和各自的 4 项程序，报告未标明最后票据与该清单的对应关系。A 的[关闭票据 56](../../../../build/artifacts/d17-t02/a-correction-1/window-closed.json)和[显示变化票据 101](../../../../build/artifacts/d17-t02/a-correction-1/window-changed.json)也有同一结果。
- **定位**　按本轮注释后行号，[Benchmark.cpp](../../../../Runtime/Benchmark.cpp) `ObserveFrame` 406–415 每次更新观察工作集，冻结前才同时取清单。513–518 将首个合格清单移到 `m_Inputs` 并清空 `m_ObservedInputs`。此后 503–512 仅在本函数内拒绝时补取清单。[Main.cpp](../../../../Runtime/Main.cpp) 376–380 响应关闭及 [Benchmark.cpp](../../../../Runtime/Benchmark.cpp) `BeginRound` 168–170 发现显示条件变化时均绕过该分支。[BenchmarkReport.cpp](../../../../Runtime/BenchmarkReport.cpp) 389–398 仍输出最后票据，却只能写入两个空值，违背[报告规格](specs/render-frame-statistics/spec.md)和[设计第 4 节](design.md#metrics-and-report)的分票据留存要求。
- **交回 A**　让最后已交换票据保有可核对的灯表和程序身份。若复用冻结清单，须能证明同一性并在报告中明确引用，避免把后续变化或拒绝帧误写为首帧。重放上述两例和显示变化，核对三灯明细、已知零灯的空表及各自程序。保持拒绝帧独立、无观察时为空值，首因、样本数及未决 GPU 归属不变。

<a id="cr-006-correction-2"></a>
#### CR-006 第二轮 A 整改与自检

- [x] A 已完成本轮整改并自检
- **修正**　失败报告从已配对的最后交换取得灯和程序，并以 `inputsFromTicket` 标明清单取得时的票据。首个合格预热有自己的冻结清单。通过准入的帧已核对场景版本、灯表和 Shader 代，代内仍有原生准备时从当前帧槽重取，拒绝的交换记录本票据自身的清单。 [Runtime 留存](../../../../Runtime/Benchmark.cpp) · [报告](../../../../Runtime/BenchmarkReport.cpp) · [Shader 准备进度](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp)
- **原生回放**　真实有灯关闭保留 40 帧，最后票据 50 引用票据 10 的三灯明细和 4 项程序。零灯关闭保留 14 帧，票据 24 引用票据 10 的 `[]` 和 4 项程序。跨屏退出保留 87 帧，票据 99 引用票据 12 的三灯明细和 4 项程序。三次首因及最后一笔 `closed_pending` 仍可核对。 [有灯](../../../../build/artifacts/d17-t02/a-correction-2/close-lit.json) · [零灯](../../../../build/artifacts/d17-t02/a-correction-2/close-zero.json) · [跨屏](../../../../build/artifacts/d17-t02/a-correction-2/window-changed.json)
- **变化和拒绝**　开发副本在票据 10 后追加拾取程序准备需求。实际装载的 `PickIcons` 和 `StaticViewportPick` 自票据 12 起出现在最后交换的程序清单，冻结清单保持首个合格交换的 4 项。中途撤下叠加时，被拒的票据 13 单独保留实得清单，此前只有 2 帧入样。预热前的扩展拒绝也保留自己的清单，损坏文档的观察仍为 `null`。 [同代补备](../../../../build/artifacts/d17-t02/a-correction-2/late-shader-close.json) · [冻结后拒绝](../../../../build/artifacts/d17-t02/a-correction-2/observed-rejection.json) · [预热前拒绝](../../../../build/artifacts/d17-t02/a-correction-2/extension-rejected.json) · [无观察](../../../../build/artifacts/d17-t02/a-correction-2/broken-document.json)

<a id="cr-006-recheck-2"></a>
#### CR-006 第二轮 B 复核通过

- **清单来源**　[Benchmark.cpp](../../../../Runtime/Benchmark.cpp) `ObserveFrame` 先匹配场景、主 View、宿主轮次和实际交换。合格帧已核对场景版本、可见灯顺序与程序代，493–517 再用上次交换的准备进度决定是否重新复制清单。等待画质和拒绝的交换各取自身清单。首次合格交换冻结基准，后续观察独立更新。
- **代内补备**　[ForwardShaderPreparation.cpp](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp) 1486–1514 在接续成功或开始原生准备时推进当前表的进度。仅等待预算时不推进，创建 Pipeline 失败前已装载阶段程序的情况也会触发重新读取。[Forward.cpp](../../../../Engine/Renderer/Paths/Forward.cpp) 从本槽所选表读取进度和摘要。[BenchmarkReport.cpp](../../../../Runtime/BenchmarkReport.cpp) 388–402 分列最后交换的 `ticket` 与 `inputsFromTicket`，报告阶段使用自持清单。
- **反例复验**　有灯与零灯关闭的最后票据分别为 58、56，均明确引用各自票据 10 的清单，灯表分别有 3 项与 0 项。窗口改宽和预热中断也能保留最后交换。受控同代补备后，票据 40 使用票据 12 的 6 项程序，首帧仍为 4 项。冻结前后拒绝均使用自己的清单，未取得观察时保留空值。原缺陷关闭，注释可读性通过。 [9 组独立回放与限制](#b-recheck-2)

### CR-007 [P2] 运行失败后再发生宿主关闭错误，报告丢失关闭结果

- 位置：[Main.cpp](../../../../Runtime/Main.cpp) `RuntimeFailure`、`main` 801–811，[Benchmark.cpp](../../../../Runtime/Benchmark.cpp) `Fail` 573–579，[BenchmarkReport.cpp](../../../../Runtime/BenchmarkReport.cpp) 388–418，[RhiDeviceHost.cpp](../../../../Platform/RhiDeviceHost.cpp) `ReleaseResourceDevice`。
- 依据：[设计第 4 节](design.md#metrics-and-report)要求宿主关闭结果进入报告，同时[收尾合同](specs/runtime-lifecycle/spec.md)要求保留采样首因和已取得的样本。
- 问题：源码可确认，尚未注入复现。若运行先因关闭窗口或画质不符失败，随后 `Shutdown` 返回清理错误，第二次 `Fail` 不再写入已有首因。报告没有独立关闭状态，只有 stderr 能看到第二个错误。首次返回 `RhiDrainPending` 时循环还会覆盖后续返回值，报告无法区分重试后完成和最终清理报错。
- 整改与验证要求：保留原停止原因，另行交付宿主是否建立、关闭是否完成及关闭错误，维持在途 owner 的现有收拢顺序。用受控回执核对运行失败后正常关闭和再遇关闭错误两条路径，首因和样本不变，关闭结果可辨，均退出 1。保留正常成功对照。
- [x] A 已整改并自检
- A 修正与证据：报告保留运行首因与已有样本，独立记录宿主创建、最终停止、排空重试和关闭错误。真实窗口关闭保留 44 个样本，宿主正常收拢。受控组共同保留叠加拒绝首因与 2 个样本，分别核对直达正常关闭、一次 Pending 后返回成功、一次 Pending 后最终带清理错误。三组均退出 1。 [真实关闭](../../../../build/artifacts/d17-t02/a-correction-1/window-closed.json) · [Pending 后关闭](../../../../build/artifacts/d17-t02/a-correction-1/controlled-overlay-pending.json) · [最终关闭错误](../../../../build/artifacts/d17-t02/a-correction-1/controlled-overlay-cleanup.json) · [完整成功](../../../../build/artifacts/d17-t02/a-correction-1/overlay-full.json)
- [x] B 已复核通过
- B 复核与证据：通过。`RuntimeFailure` 保留首因，`ObserveShutdown` 独立接收重试后的 `IsStopped()` 和最终错误。[无宿主](../../../../build/artifacts/d17-t02/b-recheck-1/no-host.json)的创建和停止均为 false。[真实关闭](../../../../build/artifacts/d17-t02/b-recheck-1/close-lit.json)保留 43 个样本及 1 笔 `closed_pending`，宿主停止且无清理错误。[直接关闭](../../../../build/artifacts/d17-t02/b-recheck-1/overlay-drop.json)、[一次重试](../../../../build/artifacts/d17-t02/b-recheck-1/overlay-pending.json)、[重试后清理出错](../../../../build/artifacts/d17-t02/b-recheck-1/overlay-cleanup.json)三组受控运行均保留叠加拒绝首因和 2 帧，重试次数依次为 0、1、1，只有最后一组带清理错误。已补齐就绪、停止与错误的区别。

优先级用于排序：P0 紧急阻断，P1 高风险，P2 一般缺陷/规范问题，P3 局部可读性问题。所有正式问题均须关闭或由 B 有依据地撤回；非阻塞建议单独注明。撤回保留理由，不勾选为已修复。

## B 的注释覆盖

首审覆盖 22 份 C++ 和 1 份 CMake。首轮整改增加场景编解码和宿主的 4 份文件，第二轮新增原生程序表与准备实现的 2 份文件。合计 28 份 C++ 和 1 份 CMake。

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| Runtime/Main.cpp、Resources.hpp/.cpp、CMakeLists.txt | 唯一入口、模块路径、产品配置和私有 JSON 依赖 | 原生参数借用期、UTF-8 请求所有权、异步 Open、关闭责任 | 先校验再解释帮助，区分原生路径与请求拼写，分别保留运行首因和关闭结果 | 已核对 |
| Runtime/Benchmark.hpp/.cpp | 一次运行的输入、阶段、已观察和已冻结工作集 | 区分只读 CPU 快照与帧槽借用，说明零秒、缺样和首因 | 逐项体积退路、环境用途、实际合成、首次冻结、同代重取与按票据回填 | 已核对 |
| Runtime/BenchmarkReport.cpp | 退出后生成报告和分布 | 说明空值、逻辑字节、累计量及实测区间 | 互斥 CPU 区间、独立有效样本集、最近秩、交换与清单来源票据、宿主终态 | 已核对 |
| Runtime/Frame.hpp/.cpp、FrameStatistics.hpp/.cpp | 正常图、回退、呈现与跨轮计时 | 区分主路接受和实际交换，明确失败身份借用至下次 Poll | 核对图重建后叠加的实际合成和旁路原因、帧槽复用前的交接及查询终态 | 已核对 |
| Engine/Renderer/Paths/Forward.hpp/.cpp | 三路径生产者、扩展项和槽内程序表 | 扩展项按表面计数，程序内容视图需及时复制 | 核对普通颜色与 Deferred 辅助重画的存活依据，区分角色装载与实际消费 | 已核对程序代与准备进度的读取 |
| Engine/Renderer/Materials/StaticGpu.hpp、Paths/ForwardShaderPreparation.cpp | 设备程序表、需求、补备与候选发布 | 区分代号与代内准备进度，约束同帧补备额度 | 核对接续、等待、部分装载后失败、发布与旧表保活，明确何时须重取清单 | 已核对 |
| Editor/ImGui/GlfwPlatform.hpp/.cpp、UiRenderer.hpp/.cpp、Editor/Session/EditorSession.hpp/.cpp | 工作区模式、输入隔离、UI 程序身份 | 固定模式保留窗口发布，UI 摘要随 renderer 有效 | 区分 ImGui 与领域输入，说明布局 I/O、恢复焦点和 Pipeline 创建后的摘要转移 | 当前说明完整 |
| Editor/Session/SceneDocumentAssets.hpp/.cpp、SceneDocumentTypes.hpp、SceneDocuments.cpp | 场景文件、依赖和主线程安装 | 区分 UI 请求、已校验路径和保存名，文件摘要独立于资产刷新 | 复制只读请求、移交作业、安装或取消候选、保存后更新基线 | 已核对 |
| Editor/Session/SceneDocument.hpp、SceneDocumentRead.cpp | 路径检查和 v1 文档编解码 | 词法检查不访问文件，解码借用同次读取的字节 | 验证目录及文件名，读取后校验预算、结构和字段，再交付自持记录 | 已核对 |
| Platform/DeviceHost.hpp/.cpp | 宿主就绪、排空及停止 | owner 线程查询终态，关闭返回值单独传达错误 | 区分排空重试、释放完成及最终带错停止 | 已核对 |

**注释可读性首审通过。** 在内存中逐项还原 B 的注释改动后，23 份文件均与 A 的原始 SHA-256 一致。核对了行尾、宏续行、编译指令及 CMake 参数。补注释后的同口径集合摘要为 `12d98ee35a1d2bbfb9a74feedfe898abf2a66c6c33e1e74dbda6a3749d165218`。

**首轮整改版注释可读性通过。** 更新 11 份 C++ 的职责、路径所有权、合成、体积、失败清单及关闭语义。逐段检查改动只含独立注释行，核对相邻宏续行、预处理指令及行尾。内存还原后 27 份文件逐一匹配 A 首轮整改候选摘要。`git diff --check`、问题单及任务记录的链接检查、OpenSpec 严格校验均通过。当时 CR-006 的行为仍待修正。

**第二轮整改版注释可读性通过。** 在本轮变动的 7 份 C++ 文件中补齐程序表、代内准备、帧槽借用、清单来源与失败输出的说明。逐段核对改动均为独立注释行，未触及宏、续行、预处理指令及代码行尾。还原注释后 29 份文件逐项匹配 A 的第二轮候选。

<a id="b-first-evidence"></a>
## B 首审证据

- **输入**　接手时暂存区为空，20 份已跟踪的生产输入有修改，另有 3 份新增的 `Runtime/Benchmark*` 文件。生产集合与 A 清单逐项一致。按登记路径核对 Release 产品和回放副本、24 个库、31 个生成头、两处各 381 个包、23 份部署输入及所引用的结果。未遍历 build 树。
- **独立原生回放**　Windows x64、Intel RaptorLake-S Mobile、OpenGL 4.6 Core、驱动 `32.0.101.6129`。Release 程序 SHA-256 为 `1d76dcd363b36c6c183550f8f56a46c69b76a0a1f17b3fd9a94bb405f287aa98`。仅在 `build/d17-t02/b-review/` 副本派生输入，未动 A 的原始场景、包或程序。用下方参数替换场景名即可重放。CR-001 的缺包组在复制叠加包前运行，当前副本已补齐该包。

  ```powershell
  & ./build/d17-t02/b-review/bin/Release/Physara.exe --hidden --benchmark-scene=Assets/Scenes/FastRuntime.scene.json --benchmark-warmup=1 --benchmark-samples=5 --benchmark-vsync=0
  ```

- **接受与结算**　独立运行上述 13 组隔离对照，其中 11 组返回成功并各有 5 个有效 GPU 结果，2 组因 CR-003 在预热前退出。返回成功的组包括 CR-001、002 的误收。另核对[稳定 TAA](../../../../build/d17-t02/b-review/Taa.json)、[仅透明受光](../../../../build/d17-t02/b-review/AllBlend.json)、[全部裁剪](../../../../build/d17-t02/b-review/AllCulled.json)和零灯。重跑 A 登记的 `BenchmarkJoinProbe.exe` 及其 `waits` 分支，乱序、迟到预热、不同 View/栅格、零秒、失败、重复回填、容量跳采和 7 ms 槽忙、3 ms 节奏等待的分类通过。
- **复用与独立复算**　读取 A 的[两组](../../../../build/artifacts/d17-t02/forward-1.json) [Forward](../../../../build/artifacts/d17-t02/forward-2.json)、[Deferred + TAA](../../../../build/artifacts/d17-t02/deferred-taa.json)、[全表退路](../../../../build/artifacts/d17-t02/full-table-fallback.json)、[受控结算](../../../../build/artifacts/d17-t02/capture-and-control.json)、[关闭](../../../../build/artifacts/d17-t02/closed-window.json)和[显示变化](../../../../build/artifacts/d17-t02/changed-window.json)。逐行核对票据、CPU 分项和 GPU 空值，三类分布的有效数、median、p95 均可复算。两组 Forward 各 120 预热、240 样本。全表组 83 盏灯、10,340 个溢出格、单次退路 82 行局部灯。受控组 8 个 CPU 样本中 7 个 GPU 就绪、1 个结算超时。复算成立，跨组等质仍受 CR-001、002 限制。
- **限制**　实跑使用 A 交接的 Release 可执行文件。未重编仅改注释的候选，未重跑 Debug、完整长组、跨屏、关闭或截图矩阵，未注入二次关闭故障。没有新增画质或性能改善结论。本地回放文件随 build 清理，反例条件及判据以上述条目为准。

<a id="b-recheck-1"></a>
## B 首轮整改复核证据

- **输入与注释**　基准及整改候选见交接表。24 份已跟踪修改及 3 份未跟踪的 `Runtime/Benchmark*` 与 A 登记的 27 份生产输入逐项一致，暂存区为空。相对 B 首审注释版，7 份已有文件变化，另增 4 份审查输入。核对 Debug、Release 各自的正式程序、24 个库、31 份生成头及 381 个 Shader 包，另核对部署副本、场景、受控输入和 34 次运行记录。 [接手清单](../../../../build/d17-t02/b-recheck-1/intake.json)
- **独立运行**　在同一台 Intel RaptorLake-S Mobile、OpenGL 4.6、驱动 `32.0.101.6129` 上，隔离复制 A 的 Release 和受控程序。共 32 次进程回放，含正式程序 28 次和受控副本 4 次。常规短组为隐藏窗口、1 帧预热、5 个样本、VSync 0。缺包组在复制叠加包前运行，副本现已补齐。剪切组用正常体积场景，在父级设置缩放 `[1.1,1,1]`，子级绕 Z 轴旋转 45 度。两次实际关闭见 [CR-006](#cr-006-recheck-1)。 [30 次参数与退出码](../../../../build/d17-t02/b-recheck-1/replays.json) · [两次关闭](../../../../build/d17-t02/b-recheck-1/closes.json)
- **样本与统计**　B 的 29 份 JSON 共 166 行、164 个有效 GPU 结果。A 的 28 份 JSON 共 212 行、210 个有效 GPU 结果。逐行核对预热边界、提交和宿主轮次单调性、Scene/View 及其版本、CPU 分项之和、GPU 状态和空值。CPU 工作、整图 GPU、PresentWait 的有效数、median 和最近秩 p95 均能复算。另跑[无 IBL 的 Deferred + TAA](../../../../build/artifacts/d17-t02/b-recheck-1/DeferredTaaNoIbl.json)及[全表退路](../../../../build/artifacts/d17-t02/b-recheck-1/FullTableFallback.json)，各 5 个有效 GPU 样本。重跑整改版配对探针及 `waits`，复核乱序、迟到预热、错误 View 或栅格、重复、零值、失败、容量跳采及槽忙 7 ms、节奏等待 3 ms 的分类。 [复算脚本](../../../../build/d17-t02/b-recheck-1/Recalculate.py) · [逐组结果](../../../../build/d17-t02/b-recheck-1/recalculated.json)
- **限制**　叠加准入拒绝、IBL 回执遗漏、排空重试和最终清理错误来自 A 登记的受控副本，未模拟设备损坏。Debug 和跨屏结果复用 A 本轮记录。未重编注释版，未重跑两组 120/240 或图像捕获，不据短组作性能比较。

<a id="b-recheck-2"></a>
## B 第二轮整改复核证据

**接手与覆盖。** 复核基准为 `v2.0@d967f44edbb387575da0d215e3aa02d311eb9889`。暂存区为空，26 份已跟踪生产文件及 3 份未跟踪的 `Runtime/Benchmark*` 与 A 第二轮清单逐一匹配。对照上轮 B 注释版，5 份既有输入发生变化，新增两份 Renderer 审查输入。核对两种配置的产品与部署程序、各 24 个库、31 份生成头、381 个 Shader 包及 20 份部署资源，另核对受控副本差异、33 份链接输入及 A 登记的 8 组结果。 [接手清单](../../../../build/d17-t02/b-recheck-2/intake.json) · [签收清单](../../../../build/d17-t02/b-recheck-2/checks.json)

**独立回放。** 在 Windows x64、Intel RaptorLake-S Mobile、OpenGL 4.6 Core、驱动 `32.0.101.6129` 上，隔离复制候选 Release 和受控副本。从程序目录外启动，使用 `--hidden`、VSync 0、预热 1 帧。中断组请求 300 个样本，预热中断组另设 600 帧预热。向本轮进程的窗口发送关闭消息或只改变宽度。短组请求 5 帧。表中票据仅在各自进程内有效。 [回放脚本](../../../../build/d17-t02/b-recheck-2/Replay.py) · [参数、进程与摘要](../../../../build/d17-t02/b-recheck-2/replays.json)

| 回放 | 最后交换 / 清单来源 | 灯 / 程序 | 样本 / 有效 GPU | 核对结果 |
|---|---:|---:|---:|---|
| [有灯关闭](../../../../build/artifacts/d17-t02/b-recheck-2/close-lit.json) | 58 / 10 | 3 / 4 | 48 / 47 | 三灯 ID、明细、可见性与冻结清单一致，末笔 `closed_pending` |
| [零灯关闭](../../../../build/artifacts/d17-t02/b-recheck-2/close-zero.json) | 56 / 10 | 0 / 4 | 46 / 45 | 明确空表 `[]`，末笔 `closed_pending` |
| [窗口改宽](../../../../build/artifacts/d17-t02/b-recheck-2/window-changed.json) | 59 / 10 | 3 / 4 | 49 / 49 | framebuffer 从 1280×720 变为 1408×720，保留变化前最后交换 |
| [预热期间关闭](../../../../build/artifacts/d17-t02/b-recheck-2/warmup-close.json) | 57 / 10 | 3 / 4 | 0 / 0 | 48 次预热，末次预热票据等于最后交换，三项分布均为空 |
| [同代补备后关闭](../../../../build/artifacts/d17-t02/b-recheck-2/late-shader-close.json) | 40 / 12 | 3 / 6 | 30 / 29 | 首帧票据 10 的 4 项不变。新增 `PickIcons` 和 `StaticViewportPick`，来源票据 12 属于本组样本 |
| [冻结后拒绝](../../../../build/artifacts/d17-t02/b-recheck-2/observed-rejection.json) | 13 / 13 | 3 / 4 | 2 / 2 | 明示未合成叠加，拒绝票据自持清单且未入样 |
| [冻结前拒绝](../../../../build/artifacts/d17-t02/b-recheck-2/extension-rejected.json) | 15 / 15 | 3 / 9 | 0 / 0 | 扩展项跳过原因和实际清单均在，未生成冻结基准 |
| [文档损坏](../../../../build/artifacts/d17-t02/b-recheck-2/broken-document.json) | 无 | 未取得 | 0 / 0 | 观察与冻结输入均为 `null` |
| [正常完成](../../../../build/artifacts/d17-t02/b-recheck-2/complete.json) | 不适用 | 3 / 4 | 5 / 5 | 退出 0，保留冻结清单，无失败观察 |

**复算与限制。** 正式 Release 7 组，受控副本 2 组。后者仅追加拾取程序准备需求或触发既有叠加撤下分支，不发拾取读回。前 8 组各按预期退出 1，9 组宿主均正常停止。两次关闭与上轮反例的场景及冻结程序身份相同。按角色核对报告摘要与实际包，逐行核对预热边界、宿主轮次、票据、CPU 分项、GPU 状态和空值。B 的 180 行中 177 个 GPU 结果有效，A 的 281 行中 276 个有效。CPU 工作、GPU、PresentWait 的有效数、median、最近秩 p95 全部一致。Debug 和跨屏 DPI 变化复用 A 本轮证据。未重编仅改注释的签收版，未重跑长组或图像捕获，不据此作性能比较。 [检查脚本](../../../../build/d17-t02/b-recheck-2/Verify.py) · [17 组复算](../../../../build/d17-t02/b-recheck-2/verified.json) · [A 第二轮自检](tasks.md#a-correction-2)

## 本轮验收与留存<a id="review-acceptance"></a>

- B 验收版本与结论：**2026-12-11，D17-T02 第二轮整改复核通过。** 签收交接表中含 B 最终注释的 29 份生产输入，集合 SHA-256 `342ac294d6112a45ff913f3e28a5a0c554fa35c6e8c07b85dedbfa6b8df0bb62`。 [逐文件清单](../../../../build/d17-t02/b-recheck-2/checks.json)
- B 确认：CR-001 至 CR-007 全部关闭，代码正确性和注释可读性均通过。已勾选 [5.3](tasks.md#b-recheck-2)。本轮独立运行、复用与未覆盖范围见[第二轮复核证据](#b-recheck-2)。A 最终验证、规格同步及归档待执行。
- A 整改交回：27 份生产输入与 Release、Debug 产物已登记。启动路径和宿主终态新增触及 `SceneDocument.hpp`、`SceneDocumentRead.cpp` 与 `DeviceHost.hpp/.cpp`，本轮复核需核对这些文件的新增合同和注释。 [整改候选清单](../../../../build/d17-t02/a-correction-1/a-correction-handoff.json) · [定向验证范围](tasks.md#a-correction-1)
- A 第二轮整改交回：当前候选复核重点为 CR-006 的最后交换、清单来源与 Shader 代内补备，涉及 Runtime 采样及报告、Renderer 程序表和准备入口。Release、Debug、原生及受控回放均可按清单核对。 [第二轮证据](tasks.md#a-correction-2) · [候选输入](../../../../build/d17-t02/a-correction-2/a-correction-handoff.json)
- A 最终验证：尚未执行。填写最终版本的原生 verify 及证据引用。
- A 在对应 change 的 tasks 留存档位建议、实际审查配置、验收结论和证据。开发计划在相关阶段或工作包记录完成状态并引用该 change。
- 归档/重置条件：闭环验收、最终 verify、结论留存且归档成功后恢复空模板。未完成时保留本轮记录。
