# Tasks

## 1. 固定源、实例和文档

- [x] 1.1 在可达 glTF/GLB 材质解析、扩展登记及固定源支持报告接入 `KHR_materials_dispersion`。用一个标准闭合体积夹具的配对材质验证大于 1、缺省、无活动及同材质依赖。用最小变更分别触发 required 缺依赖、optional 省略、零效果标准排斥及窄化前非法值。核对源字段、定位和已有固定版本保留，覆盖这些分支后结束导入检查。 [导入规格](specs/static-gltf-import/spec.md) · [输入设计](design.md#source-and-authoring)
- [x] 1.2 将色散接入 Scene 有效材质、类型化命令、Inspector 与 Scene v1。共用同一固定源的两实例，通过实际提交、撤销重做及保存重开分别证明继承、显式零和正覆盖。用实际数字草稿和失去体积依赖的文档候选证明失败保留原值、历史、活动文档及固定源。 [编辑规格](specs/editor-domain-edits/spec.md) · [持久化规格](specs/scene-document-persistence/spec.md)
- [x] 1.3 在主 View 文档事务和 View Settings 接入两档请求，冻结到各自的准备结果。经正常控件、Undo/Redo 和读写入口，核对旧 v1 缺字段采用 RGB、切换未出图时保存的是合法请求、未知档位或 null 定位失败。按实际交付补充使用说明中的档位和适用范围。 [质量设计](design.md#quality-and-identity) · [View 规格](specs/view-preparation/spec.md) · [构建与运行入口](../../../../Docs/Build.md)

## 2. 静态编码与共享波段光学

- [x] 2.1 以生成接口交付材质的 R/B 派生 IOR 和 View 的质量字段，接入实际上传比较和四个体积角色。核对生成的布局、材质及常量步幅与实际反射、槽和资源容量。通过原准备入口验证新 CPU 对不匹配冷包的拒绝，热更时用一个问题候选证明保有同 ABI 的活动代，合法恢复后分档出图。记实际包集和逐帧准备、共驻字节。以完整恢复、薄壁对照和匹配 ABI 为完成条件。 [ABI 设计](design.md#abi-and-bands) · [Shader 规格](specs/shader-generation-reload/spec.md)
- [x] 2.2 在共享片元路径接通单 IOR 与 RGB 的折射、粗糙度、世界光程和吸收。用 Khronos 非规范示例的独立双精度结果核对 `1.25/1.5/1.75` 及红端限制，使用一对可触发窄化极值的输入核对有限交付。用原生方向可辨及有限/无限吸收对照读回非等比体积的各通道与中心路径。在同组取零色散、零厚度采样和无透射控制样点，验证原路径分支及 IOR=0/1 的兼容端点。对强灯或环境乘上小透过率的一个代表性样点沿用 D13-T04 指数预期。 [表面规格](specs/static-surface-evaluation/spec.md) · [数值参考](design.md#quality-reference)
- [x] 2.3 接通全灯表的逐波段出口、BTDF 和真实影图读取。用一个有限局部灯的配对场景让外侧出口位于有效灯范围或聚光锥内、入口与中心出口在外，切换该波段的真实遮挡物，固定其它光源并读取显示前 HDR 差值。核对灯候选及影图只用一份匹配灯身份、入口项独立，Single IOR 对照符合中心出口。在消费方确认原体积出口盒能覆盖这些波段后停止扩展候选检查。 [逐灯规格](specs/punctual-lighting/spec.md) · [光照设计](design.md#band-lighting)

## 3. 共享折射输出与接受回执

- [x] 3.1 接通各波段在现有 Refractive pass 的投影、透明前 D32、mip 与环境退路。用同一偏移矩形的代表性原生样点让波段分别读到有效 HDR、近处遮挡或域外、粗糙边缘，检查各自贡献与一次曝光。用环境开关和 +1 EV 分辨退路方向及倍率。检查图只读取同轮上游版本和实际 mip 范围，分别保留后段工作色与 D32 的写入身份。 [合成规格](specs/static-forward-rendering/spec.md) · [间接规格](specs/environment-lighting/spec.md)
- [x] 3.2 将 View 和选中材质的质量回执关联到实际 Draw、固定源、内容、布局、Shader 和正常接受票据。用两路 View 请求不同档位并复用同一材质，切换一路质量，令其先失败再正常提交。配对检查另一路、旧帧、诊断帧和剪切薄壁的真实身份，以及实际质量变化的历史兼容性。用相同安全槽的变参回放区分新字段未上传与合法复用。 [View 规格](specs/view-preparation/spec.md) · [编辑规格](specs/editor-domain-edits/spec.md)
- [x] 3.3 在同一标准场景以确定的强边缘样点比较两档显示前 HDR。按独立 RGB 参考报告每通道误差，并用单 IOR 的独立中心结果核对低档。同时报告两档相对 RGB 参考的误差，使用能明确区分中心近似的样点。按实际 Shader 分支核对每片元及每个灯的逻辑工作上界、实际资源数和失效端点。只有实际原生配对计时支持时才报告时间差，采集采用相同版本、设备、场景、范围、预热及有效提交票据。 [质量与工作量](design.md#quality-reference)

## 4. A 集成验收与交审

- [x] 4.1 通过正式 Windows x64/MSVC Debug、Release 构建及隐藏启动，核对实际所用 Shader 包与源接口。复用上述原生夹具，以同一相机、单样本布局、曝光、灯环境及请求比较 Forward、Forward+、Deferred 的实际档位、显示前 HDR 和透明前及后段 D32。稳定数值样点沿 T04 每通道 `2^-12 + 0.01 × |参考值|` 容差，覆盖身份、MASK 孔和普通 BLEND 遮挡另行核对。达到配对质量、光路、资源和接受预期后结束，报告实际设备及覆盖范围。 [构建入口](../../../../Docs/Build.md) · [三路画质口径](../../../../Docs/Performance/ThreePathReference.md#quality) · [T04 对照](../2026-11-30-add-volume-absorption/tasks.md#final-verification)
- [x] 4.2 以 `build/d13-t05/` 承载需要的本地夹具、脚本和证据，登记命令、基准、已跟踪及未跟踪输入、Shader 包和产物身份。区分实际运行、同一输入的复用和未覆盖项。A 在实现及本地检查完成后向当前问题单登记 B 的建议档位、实际审查风险和可定位证据，交维护者调度。 [验证约定](../../../../.agents/skills/physara-verification/SKILL.md) · [审查档位](../../../../Docs/Developments/AgentModels.md#review-tier) · [当前问题单](../../../../build/d13-t05/final-verify/review-signed.md)

## 5. 独立审查、复核与归档

- [x] 5.1 B 在独立会话根据交接的实际输入、规格、直接消费者与证据核对行为，补齐本轮第一方文件的注释并在问题单记录实际配置、覆盖与稳定 CR 编号。B 确认自身首审任务。 [审查闭环](../../../../AGENTS.md#review-loop)
- [x] 5.2 A 按问题单整改并用对应原入口自检，登记源和证据差异。B 的意见、复核状态与 A 的修复证据各由对应会话填写，待复核问题保持现行编号。 [第一轮整改](#a-correction-1) · [第二轮整改](#a-correction-2) · [第三轮整改](#a-correction-3) · [第四轮整改](#a-correction-4) · [第五轮整改](#a-correction-5) · [第六轮整改](#a-correction-6) · [第七轮整改](#a-correction-7)
- [x] 5.3 B 独立复核整改后的实际输入、注释和验证证据，记录已关闭及仍待处理项，全部适用要求通过后验收对应版本。 [B 第七次复核与签收](#b-recheck-7)
- [x] 5.4 A 对照 B 验收的工作区和产物身份执行最终 OpenSpec verify 及必要原生复验。核对 B 的实际档位、模型、推理级别及签收范围，在归档任务记录保全证据后完成主规格同步、开发计划状态和链接更新、归档及问题单复位。 [开发流程](../../../../Docs/Developments/Developments.md#current-stage)

<a id="local-verification"></a>
## A 本地验证

基准为 `v2.0@e083a264876fcebd3853fef60599d0bfda691426`。正式 Windows x64/MSVC Debug 和 Release 构建均通过。两配置的 `Physara.exe --hidden --poll-limit=3` 均正常退出。原生读回来自 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6 和驱动 32.0.101.6129 的单样本配置。 [Debug 构建](../../../../build/d13-t05/build-final-Debug.log) · [Release 构建](../../../../build/d13-t05/build-final-Release.log) · [Debug 检查](../../../../build/d13-t05/checks-Debug.json) · [Release 检查](../../../../build/d13-t05/checks-Release.json)

| 合同 | 本轮实测 |
| --- | --- |
| 导入、编辑与 v1 | 标准 glTF 和 GLB 原值 20 有效。缺省、无效果和 optional 省略可辨，非法依赖、排斥及窄化前越界按材质/字段定位。通过实际 Inspector 输入和 View Settings 选择验证实例隔离、显式零、继承、Undo/Redo、旧 v1 缺省以及失败 Open 保留活动文档。 [导入](../../../../build/d13-t05/assets-Release.log) · [编辑和重开](../../../../build/d13-t05/documents-Release.log) |
| 光程和强光 | 非等比实例有限距离的 HDR 为 `(0.185059, 0.166992, 0.284180)`，符合各波段独立 Beer–Lambert 参考。红端限制、最大有限派生蓝端、零色散、IOR=0/1、零厚度采样和无透射均通过实际颜色检查。有限聚光只增加红通道，接入 caster 后与同 caster、灯关闭的对照相符。强灯乘小透过率仍得到红色 `0.0123825`，符合原灯增量的约 1/16。 [光照](../../../../build/d13-t05/light-Release.log) · [光学](../../../../build/d13-t05/optics-Release.log) |
| 三路和 View | 两配置的 Forward、Forward+、Deferred 配对 RGB 为 `(0.799805, 0.599609, 0.899902)`，Single IOR 为 `(0.399902, 0.599609, 0.500000)`。稳定强边缘样点相对独立 RGB 参考的 RMSE 分别为 `0.000258386` 和 `0.326639`。两档和三路的透明前/后段 D32 均为 `0.527638/0.753769`。MASK 孔、BLEND 遮挡、不同请求共用材质、偏移栅格、一路无效范围时另一 View 继续出图及恢复后历史身份通过。 [Debug 主体](../../../../build/d13-t05/optics-core-Debug.log) · [Release 光学](../../../../build/d13-t05/optics-Release.log) |
| 背景和环境 | 透明前 D32 拒绝被挡的红端，绿蓝保持各自背景。随照明环境旋转，红端退路从 `0.136475` 变为 `0.0512085`，+1 EV 红端贡献翻倍。粗糙边缘仍混合匹配份额，剪切实例用薄壁及原深度合同出图。 [Release 光学](../../../../build/d13-t05/optics-Release.log) |
| Shader 接口和切换 | 生成的材质和 View 步幅为 752 B 和 192 B，新字段分别在偏移 728 B 和 180 B，吸收仍在 736 B。每配置 125 个正式 Shader 包。Debug 和 Release 冷准备均拒绝旧体积 ABI，保留旧票据与独立 View。Release 的完整热候选以同大小的错误字段类型触发 ABI 拒绝，保有活动代 1。恢复合法声明后活动代 2 实际完成两档颜色。候选与旧代占用 241 项、36,664,436 B，限额为 248 项、39,845,888 B，按每帧 4 项额度准备。 [Debug 冷包](../../../../build/d13-t05/cold-Debug.log) · [Release 冷包](../../../../build/d13-t05/cold-Release.log) · [Release 热更](../../../../build/d13-t05/hot-Release.log) |

成本按 Shader 的逻辑查询计。Single IOR 每活动片元最多各做一次临近深度、背景和环境查询，每个灯最多一次出口透射求值。RGB 的对应上界为三次，始终使用一份全灯表、透明前背景和后段 D32。原生验证记录的是输出和请求身份，成本数据以逻辑次数为口径。完整环境烘焙、退路和热更使用 Release。Debug 的额外完整环境回放在 60 秒的烘焙等待处超时，随后通过 Debug 的三路主体、覆盖、前景拒绝及冷包回放。 [Debug 烘焙尝试](../../../../build/d13-t05/optics-with-environment-Debug.log)

<a id="a-handoff"></a>
## A 交审

A 以正式程序、实际 Shader 包和定向回放完成本地检查。交审记录包括未暂存源码、未跟踪的 OpenSpec 文件和检查输入的 SHA-256。使用 `build/d13-t05/CompileReplay.ps1` 重链接当前产物，`build/d13-t05/RunReplay.ps1` 运行配对回放。建议 B 档位 **X，GPT-6.2 Astra，`xhigh`**。重点联合复核三波段出口、Beer–Lambert、当前预曝光、局部灯影图，以及双 View 共用材质时各自的实际质量和 Shader 代回执。B 实际配置由维护者调度后登记。 [当前问题单](../../../../build/d13-t05/final-verify/review-signed.md) · [交审清单](../../../../build/d13-t05/handoff.json) · [复验入口](../../../../build/d13-t05/RunReplay.ps1)

<a id="a-correction-1"></a>
## A 第一轮整改与自检

按 B 首审编号完成四项整改。保留首审补丁和源摘要，登记从首审到整改版变化的文件、完整工作区输入、正式产物、回放与夹具的 SHA-256。 [问题单](../../../../build/d13-t05/final-verify/review-signed.md) · [整改交接清单](../../../../build/d13-t05/a-correction-1/handoff.json)

| 问题 | 对应原入口及实测结果 |
| --- | --- |
| CR-001 | 调整片元 IR 的直接缓冲成员读取反射，冷包和完整候选按同一体积角色合同定位缺项。两个配置各拒绝单独缺 `perView.dispersionRgb` 和 `materialRows.dispersionIorEndpoints` 的同 ABI `StaticForwardVolumePhysical` 冷包，保留主 View 票据且另一 View 继续提交。Release 中两个完整热候选因未选中的 `StaticForwardVolumeIblShadows` 缺少其中一个字段而失败，代 1 和原颜色保持可用。恢复正确源码后，代 2 的 Single IOR 与 RGB 回执取得对应 HDR `(0.399902, 0.599609, 0.500000)` 及 `(0.799805, 0.599609, 0.899902)`。设备预检沿每帧 4 个工作的预算。 [热更日志](../../../../build/d13-t05/a-correction-1/hot-Release.log) |
| CR-002 | TinyGLTF C11 元数据保留非零尾数下溢标记，Scene v1 用原建树回调处理的 SAX 数字事件取得此信息。两配置的模型重导和 Scene Open 都在具体字段拒绝 `±1e-999`，保留已发布模型和活动文档。`0`、`0.000e-999` 和 `1e-45` 分别交付显式零、显式零和 `1.4013e-45`。 [Release 数值回放](../../../../build/d13-t05/a-correction-1/numbers-Release.log) |
| CR-003 | 两处面板共用 View 对相机、场景和请求身份的匹配。移动使用中的实体相机 100 m，只推进 Scene 相机代。提交前两个面板用 `Last accepted` 显示原票据并提示等待，接受新帧后报告无合格色散 Draw 或目标未参绘。 [面板日志](../../../../build/d13-t05/a-correction-1/camera-Release.log) |
| CR-004 | `PreparedView` 在初始构造时冻结质量和文档代。正常准备和缺布局准备均报告 Single IOR，后者返回 `LayoutPending` 并保留已经接受的票据。 [准备日志](../../../../build/d13-t05/a-correction-1/camera-Debug.log) |

正式 Debug/Release 构建、隐藏启动通过。Debug 首两次构建在 MSVC 19.44 遇到 `C1001`，限制构建进程处理器亲和性后沿原编译选项通过。两配置复跑三路两档 HDR/D32、MASK、双 View、体积吸收和遮挡。环境退路、逐灯阴影及完整同 ABI 热更在 Release 复跑。原生范围为 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6、驱动 32.0.101.6129、单样本。 [Debug 构建](../../../../build/d13-t05/a-correction-1/build-Debug.log) · [Release 构建](../../../../build/d13-t05/a-correction-1/build-Release.log) · [Debug 回放](../../../../build/d13-t05/a-correction-1/review-Debug.json) · [Release 定向回放](../../../../build/d13-t05/a-correction-1/review-Release.json) · [Release 光学回放](../../../../build/d13-t05/a-correction-1/regression-Release.json)

在仓库根目录通过 `CompileCorrection.ps1 -Config Debug` 或 `-Config Release` 链接当前库。用 `RunCorrection.ps1` 选择 `numbers`、`camera`、`cold-quality`、`cold-endpoints` 等已登记入口。`PrepareShaders.py` 生成缺端点冷包及热更输入，`hot` 在 Release 运行两次拒绝和恢复。 [复验入口](../../../../build/d13-t05/a-correction-1/RunCorrection.ps1) · [Shader 夹具](../../../../build/d13-t05/a-correction-1/PrepareShaders.py) · [严格 OpenSpec 校验](../../../../build/d13-t05/a-correction-1/openspec-validation.json)

<a id="b-recheck-1"></a>
## B 第一次整改复核

本次复核以 A 第一轮整改清单为基准，B 核对了 50 个工作区输入、312 项产物和 71 项登记证据的 SHA-256。Release 定向回放确认 CR-002 的词法下溢拒绝与真零保留、CR-003 的实体相机历史回执、CR-004 的失败准备请求，三项已关闭。CR-001 的两个缺字段冷包均正确拒绝，但质量读取只在恒假基本块内的同 ABI 冷包仍按 RGB 着色并回报 Single IOR。新增 CR-005 记录视口隐藏后旧票据仍标为当前有效。B 补充 IR 遍历、SAX 标记和 View 匹配的注释。5.3 待上述两项整改后结算。完整热更与 Debug 回放复用 A 的同版本证据。 [问题单](../../../../build/d13-t05/final-verify/review-signed.md) · [B 输入及证据](../../../../build/d13-t05/b-recheck-1/review-inputs.json)

<a id="a-correction-2"></a>
## A 第二轮整改与自检

依据 B 第一次整改复核处理 CR-001、005。清单以 B 交回的工作区摘要为基准，登记本轮文件差异、正式产物、夹具和回放的 SHA-256。 [问题单](../../../../build/d13-t05/final-verify/review-signed.md) · [第二轮交接](../../../../build/d13-t05/a-correction-2/handoff.json)

| 问题 | 对应实测 |
| --- | --- |
| CR-001 | 片元反射按控制流后继与可达调用核对字段。Debug、Release 均拒绝 B 的同 ABI 恒假分支冷包并定位 `perView.dispersionRgb`，主 View 保留原票据，另一 View 继续提交。Release 复验两个完全缺读冷包，并经恒定 `switch` 跳过只能由未选分支调用的端点读取。完整热更拒绝未选中的 `StaticForwardVolumeIblShadows`，活动代 1 及原票据可读。恢复后代 2 的 Single IOR 和 RGB 对应 HDR `(0.399902, 0.599609, 0.500000)` 和 `(0.799805, 0.599609, 0.899902)`。 [switch IR](../../../../build/d13-t05/a-correction-2/inactive-switch-ir.txt) · [热更回放](../../../../build/d13-t05/a-correction-2/hot-inactive-Release.log) |
| CR-005 | 隐藏视口时两处 ImGui 控件保留历史票据并显示布局等待，恢复可见后的正常提交才确认有效档位。帧槽等待同样显示历史及实际原因。夹具加入受光 Opaque Draw，让请求的 Forward+ 实际触发包角色拒绝，原 Forward 路径随后提交新画面。两处面板同时显示实际有效档位和 Forward+ 的失败原因。 [Release 面板](../../../../build/d13-t05/a-correction-2/visibility-Release.log) · [Debug 面板](../../../../build/d13-t05/a-correction-2/visibility-Debug.log) |

两配置正式构建及 `--hidden --poll-limit=3` 启动通过。Release 复跑实体相机移动、正常及缺布局准备和三路径两档核心 HDR/D32。原生覆盖为 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6、驱动 32.0.101.6129、单样本。完整热更在 Release 运行。 [Debug 构建](../../../../build/d13-t05/a-correction-2/build-Debug.log) · [Release 构建](../../../../build/d13-t05/a-correction-2/build-Release.log) · [Debug 回放](../../../../build/d13-t05/a-correction-2/review-Debug.json) · [Release 回放](../../../../build/d13-t05/a-correction-2/review-Release.json)

在仓库根用 `PrepareRecheck.py` 组装隔离夹具，`--package` 生成 switch 冷包。用 `CompileRecheck.ps1` 链接当前产物，`RunRecheck.ps1` 回放清单登记的入口。CR-001、005 随此版本交 B 独立复核。 [回放入口](../../../../build/d13-t05/a-correction-2/RunRecheck.ps1) · [严格 OpenSpec 校验](../../../../build/d13-t05/a-correction-2/openspec-validation.json)

<a id="b-recheck-2"></a>
## B 第二次整改复核

B 核对 A 第二轮交接的 50 个工作区输入、312 项产物和 56 项证据。Release 原生回放确认 CR-005 的隐藏、恢复、帧槽等待及替代路径回执，已关闭。CR-001 原恒假冷包、常量 switch 冷包和未选热角色均正确拒绝，恢复代的两档 HDR 正确。另有两个同 ABI 冷包分别将质量字段或材质端点读入未使用的局部变量，均获准并对两档回报相同 HDR。CR-001 仍开放，CR-002 至 CR-005 已关闭，5.3 待余项复核。B 的本轮源码编辑限于控制流扫描、字段读取与视口票据的注释。 [当前问题单](../../../../build/d13-t05/final-verify/review-signed.md) · [B 定向回放与版本](../../../../build/d13-t05/b-recheck-2/review-inputs.json)

<a id="a-correction-3"></a>
## A 第三轮整改与自检

依据 B 第二次整改复核处理 CR-001。四个体积角色复用验证后的 IR 与 SPIRV-Tools 操作数解析，从片元输出追踪值、控制依赖、局部存储的到达定义和调用结果。冷包与热候选沿现有角色准入消费这份证据。交接以 B 交回的工作区为基准，记录第三轮源码及实际产物的 SHA-256。 [当前问题单](../../../../build/d13-t05/final-verify/review-signed.md) · [交接清单](../../../../build/d13-t05/a-correction-3/handoff.json)

- 两配置读包均确认四个正式体积角色实际使用两个字段，B 的两个同 ABI 冷包各自缺少一个使用证据。原有恒假、常量 switch 和完全缺读对照也通过核对。额外的局部覆盖对照在条件选择前用常量覆盖了读出的质量值，验证到达定义和读取指令本身的区别。 [读包对照](../../../../build/d13-t05/a-correction-3/member-use-Release.log) · [局部覆盖 IR](../../../../build/d13-t05/a-correction-3/overwritten-ir.txt)
- Debug、Release 原生拒绝 B 的两个冷包，报错定位体积角色和字段，主 View 仍可读取原票据，另一 View 继续提交。Release 完整热更拒绝未选中的 `StaticForwardVolumeIblShadows` 端点未使用候选，保持代 1 和原票据可读。恢复后的代 2 分别按 Single IOR 与 RGB 回执交付 HDR `(0.399902, 0.599609, 0.500000)` 和 `(0.799805, 0.599609, 0.899902)`，沿每帧 4 项原生工作的预算完成。 [Debug 定向回放](../../../../build/d13-t05/a-correction-3/review-Debug.json) · [Release 定向回放](../../../../build/d13-t05/a-correction-3/review-Release.json) · [完整热更](../../../../build/d13-t05/a-correction-3/hot-unused-Release.log)
- 正式 Debug、Release 构建及 `--hidden --poll-limit=3` 通过。Release 三路径两档核心 HDR/D32 回归通过。原生覆盖 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6、驱动 32.0.101.6129、单样本。 [Debug 构建](../../../../build/d13-t05/a-correction-3/build-Debug.log) · [Release 构建](../../../../build/d13-t05/a-correction-3/build-Release.log) · [核心光学回放](../../../../build/d13-t05/a-correction-3/optics-core-Release.log)

仓库根目录下用 `PrepareUsage.py` 组装隔离输入，`--package` 生成局部覆盖冷包。沿 `CompileRecheck.ps1` 链接当前产物，用 `RunRecheck.ps1` 运行登记用例。CR-001 随第三轮版本交 B 独立复核。 [回放入口](../../../../build/d13-t05/a-correction-3/RunRecheck.ps1) · [OpenSpec 严格校验](../../../../build/d13-t05/a-correction-3/openspec-validation.json)

<a id="b-recheck-3"></a>
## B 第三次整改复核

B 核对第三轮交接的 55 个工作区输入、312 项产物和 62 项证据。Release 复跑四个正式体积角色、上轮两个错误冷包、单变量覆盖包及未选热角色的拒绝和恢复。上述修正通过。新控制样点中，向量取 `.xy` 的包交付两档正确 HDR。只取 `.zz` 的包、两个材质分量都已覆盖再整向量读取的包也获准，两档均交付中心光路。CR-001 继续开放，CR-002 至 CR-005 维持关闭，5.3 待剩余分量依赖修正后确认。B 在新增输出依赖实现中补充了分析流程注释。 [问题单](../../../../build/d13-t05/final-verify/review-signed.md) · [本轮版本与复验证据](../../../../build/d13-t05/b-recheck-3/review-inputs.json)

<a id="a-correction-4"></a>
## A 第四轮整改与自检

依据 B 第三次整改复核处理 CR-001。逐分量运算只向同宽输入传递所需分量，共用标量仍整体回溯。某次写入覆盖整对象的一部分时，把当前需求拆到子对象，并在各分量找到最近覆盖写入后结束。冷包和源码候选共用这份片元输出依赖证据。 [设计](design.md) · [当前问题单](../../../../build/d13-t05/final-verify/review-signed.md)

- Debug、Release 均确认四个正式体积包和 B 的 `.xy` 对照消费两个字段，原恒假、常量 switch、完全缺读及未使用值对照仍按各自缺项返回。只覆盖一个分量的整向量读仍有端点证据，验证部分写入保留其它分量。 [Debug 读包](../../../../build/d13-t05/a-correction-4/member-use-Debug.log) · [Release 读包](../../../../build/d13-t05/a-correction-4/member-use-Release.log) · [部分覆盖夹具](../../../../build/d13-t05/a-correction-4/partial-src/Lighting/Volume.glsl)
- 两配置直接回放 B 的三个原包。`.xy` 取得与实际包及档位匹配的新票据，Single IOR、RGB 的显示前 HDR 分别为 `(0.399902, 0.599609, 0.500000)`、`(0.799805, 0.599609, 0.899902)`。`.zz` 与两个端点均被覆盖的整向量读按 `materialRows.dispersionIorEndpoints` 拒绝，保留主 View 已接受的票据，另一 View 继续提交。Release 还原生验证 B 的逐分量 `max` 覆盖包获同样的拒绝结果。 [Debug 定向回放](../../../../build/d13-t05/a-correction-4/review-Debug.json) · [Release 定向回放](../../../../build/d13-t05/a-correction-4/review-Release.json)
- Release 完整热更用 `.zz` 表达式替换未选的 `StaticForwardVolumeIblShadows`，定位实际角色和字段。活动代 1 和原票据保持可读，恢复后代 2 在每帧 4 项原生工作预算内准备完成，并分别交付正确的 Single IOR 和 RGB 回执及 HDR。 [热更日志](../../../../build/d13-t05/a-correction-4/hot-swizzle-Release.log)

正式 Debug、Release 构建及 `--hidden --poll-limit=3` 启动通过。Release 三路径两档核心 HDR/D32、双 View 及波段吸收通过。原生范围为 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6、驱动 32.0.101.6129、单样本。范围外的编辑流程、逐灯阴影及环境烘焙沿前序记录复用。 [Debug 构建](../../../../build/d13-t05/a-correction-4/build-Debug.log) · [Release 构建](../../../../build/d13-t05/a-correction-4/build-Release.log) · [核心光学回放](../../../../build/d13-t05/a-correction-4/optics-core-Release.log)

从仓库根目录运行 `PrepareComponents.py` 组装隔离输入，再带 `--package` 生成部分覆盖对照。用 `CompileRecheck.ps1` 链接当前配置的库，按回放清单用 `RunRecheck.ps1` 运行对应的 `-Config` 和 `-Cases`。交接清单以 B 交回版为基准登记本轮源码、产物、夹具及回放的 SHA-256。CR-001 待 B 独立复核，5.3 待 B 验收，5.4 在签收后进行。 [回放入口](../../../../build/d13-t05/a-correction-4/RunRecheck.ps1) · [本轮交接](../../../../build/d13-t05/a-correction-4/handoff.json) · [OpenSpec 严格校验](../../../../build/d13-t05/a-correction-4/openspec-validation.json)

<a id="b-recheck-4"></a>
## B 第四次整改复核

B 核对第四轮交接的 55 个工作区输入、312 项产物及 84 项证据。Release 中原 `.xy` 对照交付两档不同 HDR，原 `.zz` 和分量覆盖包均被准确拒绝，未选热角色拒绝并恢复到代 2 的两档结果通过。另有两个同 ABI 冷包获得了与实际画面不符的 RGB 回执：`FrexpStruct` 结果仅取中心分量，以及从已逐项覆盖的两元素向量按像素动态读取。两个结果都与各自 Single IOR 的中心路径 HDR 相同。仅 CR-001 仍开放，CR-002 至 CR-005 保持关闭，5.3 待剩余缺陷修复后复核。本轮源码编辑限于依赖分析注释。 [问题单](../../../../build/d13-t05/final-verify/review-signed.md) · [B 回放和版本](../../../../build/d13-t05/b-recheck-4/review-inputs.json)

<a id="a-correction-5"></a>
## A 第五轮整改与自检

依据 B 第四次整改复核处理 CR-001。`FrexpStruct` 和 `ModfStruct` 按所取成员内的分量回溯输入。固定向量动态读取拆成具体位置，各位置沿可达路径找到最近覆盖写入，保留下标的选择依赖。两条路径沿冷包和热候选共用的片元反射入口生效。 [设计](design.md) · [当前问题单](../../../../build/d13-t05/final-verify/review-signed.md)

- Debug、Release 均核对四个正式体积角色的两项字段证据和上轮读包对照。复用 B 的动态读取源，仅保留一条覆盖写入的 `index-partial` 对照仍有材质端点证据。 [读包结果](../../../../build/d13-t05/a-correction-5/member-use-Release.log) · [单分量覆盖源](../../../../build/d13-t05/a-correction-5/index-src/Lighting/Volume.glsl)
- 两配置原生回放 B 的三个原包。`split-xy` 的 Draw 程序摘要和提交票据与实际包及档位匹配，Single IOR 和 RGB 的显示前 HDR 分别为 `(0.399902, 0.599609, 0.500000)`、`(0.799805, 0.599609, 0.899902)`。`split-zz` 和 `index-overwrite` 均以 `materialRows.dispersionIorEndpoints` 缺失拒绝，主 View 保持旧票据可读，另一 View 继续提交。 [Debug 回放](../../../../build/d13-t05/a-correction-5/review-Debug.json) · [Release 回放](../../../../build/d13-t05/a-correction-5/review-Release.json)
- Release 完整热更将 `split-zz` 源变更限定到未选的 `StaticForwardVolumeIblShadows`。候选按实际角色和字段拒绝，活动代 1 及原票据可读。恢复后代 2 沿每帧 4 项原生工作的预算准备完成，两档回执及 HDR 与正确包对照一致。 [热更日志](../../../../build/d13-t05/a-correction-5/hot-split-Release.log)

正式 Debug、Release 构建及 `--hidden --poll-limit=3` 启动通过。Release 验证三路径两档核心 HDR/D32、双 View 和波段吸收。原生范围为 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6、驱动 32.0.101.6129、单样本。编辑流程、逐灯阴影及环境烘焙见前序回放。 [Debug 构建](../../../../build/d13-t05/a-correction-5/build-Debug.log) · [Release 构建](../../../../build/d13-t05/a-correction-5/build-Release.log) · [核心光学回放](../../../../build/d13-t05/a-correction-5/optics-core-Release.log)

在仓库根运行 `PrepareComponents.py` 组装隔离输入，带 `--package` 生成 `index-partial`。用 `CompileRecheck.ps1` 链接当前库，以 `RunRecheck.ps1` 运行清单登记的配置和用例。第五轮清单以 B 交回版为基准记录本轮文件、产物、夹具和证据。CR-001 待 B 独立复核，5.3 待 B 验收，5.4 在签收后进行。 [回放入口](../../../../build/d13-t05/a-correction-5/RunRecheck.ps1) · [交接清单](../../../../build/d13-t05/a-correction-5/handoff.json) · [OpenSpec 严格校验](../../../../build/d13-t05/a-correction-5/openspec-validation.json)

<a id="b-recheck-5"></a>
## B 第五次整改复核

交接清单的 55 个工作区文件、312 项产物及 99 项证据匹配。B 在 Debug、Release 复跑四个正式体积角色的字段检查和上轮两个错误冷包的拒绝。Release 复跑正确冷包、未选热角色的拒绝与恢复，以及 Forward、Forward+、Deferred 三路径两档的 HDR/D32，结果均通过。实测设备为 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6、驱动 32.0.101.6129，单样本。构建及隐藏启动复用 A 同版本记录。 [第五轮交接](../../../../build/d13-t05/a-correction-5/handoff.json) · [独立复核清单](../../../../build/d13-t05/b-recheck-5/review-inputs.json)

CR-001 [P1] 仍开放。在正常 Release 冷包入口，同一动态下标写入中心 IOR 后立即按该下标取值，仍获准提交 RGB。B 核对 Draw 的程序摘要和像素，两档的显示前 HDR 相同。只改成读取另一分量时，未覆盖的材质端点使红通道发生变化。复验时用此配对区分确定覆盖与仍有端点参与的情形。CR-002 至 CR-005 维持关闭。B 补充了动态路径及覆盖判定的注释。5.3 待 CR-001 关闭，5.4 待验收后由 A 执行。 [问题单](../../../../build/d13-t05/final-verify/review-signed.md) · [同下标读回](../../../../build/d13-t05/b-recheck-5/same-index.log) · [另一分量对照](../../../../build/d13-t05/b-recheck-5/other-index.log)

<a id="a-correction-6"></a>
## A 第六轮整改与自检

依据 B 第五次整改复核处理 CR-001。片元反射为可证明的动态下标保留选择值的身份。局部加载只有在所有可达路径上的最近写入都指向同一值时才沿该值回溯。按分量展开保留选择值，认定同一次选择的写入覆盖本次读取。可在循环中重算或跨调用的内部下标沿可能重叠的路径处理。 [设计](design.md) · [问题单](../../../../build/d13-t05/final-verify/review-signed.md)

- Debug、Release 的四个正式体积包和既有对照包仍各有预期的字段证据。直接回放 B 的 `same-index`，两配置都按缺失 `materialRows.dispersionIorEndpoints` 拒绝对应体积角色。主 View 已接受的旧票据可读，另一 View 能继续提交。 [Debug 定向回放](../../../../build/d13-t05/a-correction-6/review-Debug.json) · [Release 定向回放](../../../../build/d13-t05/a-correction-6/review-Release.json)
- B 的 `other-index` 在两配置下仍受理，Draw 摘要和回执与实际包匹配，Single IOR 与 RGB 的显示前 HDR 分别为 `(0.399902, 0.599609, 0.500000)` 和 `(0.799805, 0.599609, 0.500000)`。增加一个在动态写入后改写下标变量再读取的 `reassigned-index` 对照。两配置读包有材质端点证据，Release 原生回放取得同一组正确 HDR。 [另一分量回放](../../../../build/d13-t05/a-correction-6/other-index-Release.log) · [重定义夹具](../../../../build/d13-t05/a-correction-6/reassigned-src/Lighting/Volume.glsl) · [重定义回放](../../../../build/d13-t05/a-correction-6/reassigned-index-Release.log)
- Release 完整热更把同下标源码变更限定到未选 `StaticForwardVolumeIblShadows`，候选按角色和字段拒绝，原票据与活动代 1 继续可用。恢复后第 2 代按每帧 4 项原生工作的预算完成，两档分别取得匹配的 HDR 与回执。 [热更回放](../../../../build/d13-t05/a-correction-6/hot-index-Release.log)

正式 Debug、Release 构建和 `--hidden --poll-limit=3` 启动通过。Release 三路径两档核心 HDR/D32、双 View 和波段吸收通过。原生覆盖 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6、驱动 32.0.101.6129，单样本。编辑流程、逐灯阴影及环境烘焙见前序回放。 [Debug 构建](../../../../build/d13-t05/a-correction-6/build-Debug.log) · [Release 构建](../../../../build/d13-t05/a-correction-6/build-Release.log) · [核心光学回放](../../../../build/d13-t05/a-correction-6/optics-core-Release.log)

在仓库根运行 `PrepareComponents.py` 组装隔离输入，带 `--package` 生成 `reassigned-index`。用 `CompileRecheck.ps1` 链接当前库，以 `RunRecheck.ps1` 运行清单登记的配置和用例。清单保存 B 交回基线及 A 的文件差异、正式产物、夹具和回放。CR-001 待 B 独立复核，5.3 待 B 验收，5.4 在签收后执行。 [回放入口](../../../../build/d13-t05/a-correction-6/RunRecheck.ps1) · [交接清单](../../../../build/d13-t05/a-correction-6/handoff.json) · [OpenSpec 严格校验](../../../../build/d13-t05/a-correction-6/openspec-validation.json)

<a id="b-recheck-6"></a>
## B 第六次整改复核

B 核对第六轮交接的 55 个工作区文件、312 项产物和 98 项证据。Debug、Release 独立复跑四个正式体积角色的字段检查以及 `same-index`、`other-index` 两个原包。错误包报告缺失材质色散端点，主 View 保有旧票据，另一 View 继续提交。正确对照保有预期红通道差值。Release 的下标重赋值、未选热角色拒绝并恢复至代 2、三路径两档核心 HDR/D32 均通过。B 在一台 Intel OpenGL 4.6 单样本设备测试，正式构建及隐藏启动复用 A 同版本记录。 [交接清单](../../../../build/d13-t05/a-correction-6/handoff.json) · [B 复核版本及证据](../../../../build/d13-t05/b-recheck-6/review-inputs.json)

CR-001 [P1] 仍开放。B 将原包的逐像素奇偶下标改写为条件赋值。汇合后的写入和读取使用同一下标，期间无重定义。Release Forward 冷包仍获准，票据 16 的 Single IOR 和票据 17 的 RGB 都交付中心路径 HDR。问题单已登记 IR、可复用冷包及正对照。B 补充了下标身份、直接读写前提及前驱定义不一致时的注释。CR-002 至 CR-005 维持关闭，5.3 与 5.4 仍待完成。 [当前问题单](../../../../build/d13-t05/final-verify/review-signed.md) · [实际读回](../../../../build/d13-t05/b-recheck-6/merged-index.log) · [分支及下标指令](../../../../build/d13-t05/b-recheck-6/merged-index-ir.txt)

<a id="a-correction-7"></a>
## A 第七轮整改与自检

依据 B 第六次整改复核处理 CR-001。当不同的 Load 读取同一个直接读写的局部下标，覆盖检查沿所有可达前驱确认较早加载支配较晚加载，且两次加载之间没有重定义。这能保留分支汇合后仍未变化的下标选择。若任一路径有改写，仍按可能重叠追踪实际存活的来源。 [设计](design.md) · [问题单](../../../../build/d13-t05/final-verify/review-signed.md)

- Debug、Release 原生复用 B 的 `merged-index` 冷包，均按缺失 `materialRows.dispersionIorEndpoints` 拒绝 `StaticForwardVolumePhysical`，原主 View 票据仍可读，另一 View 继续提交。四个正式体积角色和前序对照包的读包结果匹配各自字段消费。 [Debug 定向回放](../../../../build/d13-t05/a-correction-7/review-Debug.json) · [Release 定向回放](../../../../build/d13-t05/a-correction-7/review-Release.json)
- `other-index` 在两配置下获准。`reassigned-index` 和新增的 `merged-reassigned` 在两配置下保有材质端点证据，并在 Release 原生回放。新增对照只在 RGB 分支改写下标，验证一条可达的重定义路径足以保留另一个端点。三个正对照的实际包摘要和票据均匹配，Single IOR、RGB 的显示前 HDR 分别为 `(0.399902, 0.599609, 0.500000)` 和 `(0.799805, 0.599609, 0.500000)`。 [正对照回放](../../../../build/d13-t05/a-correction-7/other-index-Release.log) · [条件重赋值源](../../../../build/d13-t05/a-correction-7/merged-reassigned-src/Lighting/Volume.glsl) · [条件重赋值回放](../../../../build/d13-t05/a-correction-7/merged-reassigned-Release.log)
- Release 完整热更把分支汇合反例限定到未选的 `StaticForwardVolumeIblShadows`。候选按角色和字段拒绝，活动代 1 和旧票据可用。恢复后代 2 在每帧 4 项原生工作预算内完成，两档回执和 HDR 均匹配。 [热更回放](../../../../build/d13-t05/a-correction-7/hot-merged-Release.log)

正式 Debug、Release 构建和 `--hidden --poll-limit=3` 启动通过。Release 三路径两档核心 HDR/D32、双 View 和波段吸收通过。原生覆盖 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6、驱动 32.0.101.6129，单样本。编辑流程、逐灯阴影及环境烘焙见前序回放。 [Debug 构建](../../../../build/d13-t05/a-correction-7/build-Debug.log) · [Release 构建](../../../../build/d13-t05/a-correction-7/build-Release.log) · [核心光学回放](../../../../build/d13-t05/a-correction-7/optics-core-Release.log)

在仓库根运行 `PrepareComponents.py` 组装隔离输入，带 `--package` 生成 `merged-reassigned`。用 `CompileRecheck.ps1` 链接当前库，以 `RunRecheck.ps1` 运行清单登记的配置和用例。清单保存 B 交回基线及本轮源码、产物、夹具和回放的 SHA-256。CR-001 待 B 独立复核，5.3 待 B 验收，5.4 在签收后执行。 [回放入口](../../../../build/d13-t05/a-correction-7/RunRecheck.ps1) · [交接清单](../../../../build/d13-t05/a-correction-7/handoff.json) · [OpenSpec 严格校验](../../../../build/d13-t05/a-correction-7/openspec-validation.json)

<a id="b-recheck-7"></a>
## B 第七次整改复核与签收

B 签收 `v2.0@e083a264876fcebd3853fef60599d0bfda691426` 加清单登记的工作区，CR-001 至 CR-005 全部关闭。复核前 55 个工作区输入、312 项产物和 104 项登记证据的 SHA-256 均匹配。本轮改动涉及的源码为 `Engine/Shader/SpirvUsage.cpp`，已核对冷包、编译及四个体积角色的直接消费者。`StoredSelector` 和 `SameSelector` 的注释准确说明了前驱回溯、读取之间发生写入的结果和可用范围。源码注释验收通过。A 建议 X 档，B 为维护者调度的独立 Codex 会话，实际档位、模型和推理级别未提供。 [B 签收清单](../../../../build/d13-t05/b-recheck-7/signed-inputs.json) · [审查问题单](../../../../build/d13-t05/final-verify/review-signed.md)

| 问题 | 签收依据 |
|---|---|
| CR-001 体积角色对色散字段的实际消费 | 四个正式角色均保有质量与材质端点读取。Debug、Release 都拒绝上轮分支汇合冷包。Release 的另一分量、真实重赋值和仅在 RGB 分支重赋值的正对照均交付正确的红通道差值。未选热角色拒绝时保有代 1 及旧票据，恢复到代 2 后两档 HDR 与回执匹配。 [冷包](../../../../build/d13-t05/b-recheck-7/merged-index-Release.log) · [条件重赋值](../../../../build/d13-t05/b-recheck-7/merged-reassigned-Release.log) · [热更](../../../../build/d13-t05/b-recheck-7/hot-merged-Release.log) |
| CR-002 色散数值下溢 | 模型重导和 Scene Open 都拒绝非零尾数下溢，保有先前的模型或文档，真零和最小正次正规值按原义交付。 [第一次复核](../../../../build/d13-t05/b-recheck-1/numbers.log) |
| CR-003 相机移动、CR-004 准备提前返回 | 两处面板在相机移动后将旧票据作为历史。准备因布局缺失提前返回时仍保留 Single IOR 请求和原票据。 [第一次复核](../../../../build/d13-t05/b-recheck-1/camera.log) |
| CR-005 隐藏视口的色散回执 | 隐藏和等待帧槽时两处面板显示历史，恢复及替代路径完成提交后才确认当前档位。 [第二次复核](../../../../build/d13-t05/b-recheck-2/visibility.log) |

本轮 B 在 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6、驱动 32.0.101.6129、单样本上独立复跑。正式 Forward、Forward+、Deferred 的两档显示前 HDR 和 D32 通过，双 View 和波段吸收对照亦通过。Debug/Release 正式构建与隐藏启动复用 A 第七轮记录，导入、编辑器及逐灯和环境退路沿已登记的前序验证留存。5.3 已完成，5.4 最终 verify、主规格同步及归档由 A 执行。 [三路径原生结果](../../../../build/d13-t05/b-recheck-7/optics-core-Release.log) · [A 同版本验证](#a-correction-7)

<a id="final-verification"></a>
## A 最终验证

A 核对 B 签收的 `v2.0@e083a264876fcebd3853fef60599d0bfda691426`。55 个工作区输入、312 项产物、104 项 A 交接证据、10 项 B 本轮回放、3 项前序复核证据和 A 交接清单的 SHA-256 全部匹配。签收版实现源码与 A 第七轮正式构建一致，复用两配置构建产物和 250 个正式 Shader 包。 [签收核验](../../../../build/d13-t05/final-verify/signed-intake.json) · [正式构建记录](#a-correction-7)

Debug、Release 使用匹配的 `Physara.exe` 重新执行 `--hidden --poll-limit=3`，退出码均为 0。两配置重放分支汇合冷包，按缺失 `materialRows.dispersionIorEndpoints` 拒绝，主 View 保留旧票据，另一 View 继续提交。Release 的条件改写对照保有实际端点响应，Single IOR 和 RGB 的红通道分别为 `0.399902` 和 `0.799805`。未选热角色拒绝、兼容代保留与合法代恢复沿 B 同批产物的独立回放核对。 [原生回放与产物身份](../../../../build/d13-t05/final-verify/native-verification.json) · [签收热更](../../../../build/d13-t05/b-recheck-7/hot-merged-Release.log)

Release 以匹配输入复跑 Forward、Forward+、Deferred。Single IOR 的显示前 HDR 为 `(0.399902, 0.599609, 0.500000)`，RGB 为 `(0.799805, 0.599609, 0.899902)`。六组观测的透明前与后段 D32 均为 `0.527638 / 0.753769`，与 B 签收结果匹配。复验覆盖一台 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6、驱动 32.0.101.6129 的单样本配置。完整环境烘焙、环境退路和热更沿 Release 证据，Debug 的前序完整环境烘焙超时仍是验证限制。 [三路径读回](../../../../build/d13-t05/final-verify/optics-core-Release.log) · [前序光学限制](#local-verification)

| 增量规格 | 实现与场景依据 |
|---|---|
| [静态 glTF 导入](specs/static-gltf-import/spec.md) · 2 条需求 | `GltfData` 先核对同材质依赖及排斥，再交付可表示的原始色散因子，固定源报告沿选定 Primitive 结算。使用原导入回放及 B 的下溢、真零对照核对合法依赖、optional 省略、非法声明和固定源保留。 [解析](../../../../Engine/Asset/GltfData.cpp) · [固定源报告](../../../../Engine/Asset/GltfImport.cpp) · [导入回放](../../../../build/d13-t05/assets-Release.log) · [数值复核](../../../../build/d13-t05/b-recheck-1/numbers.log) |
| [Scene 文档](specs/scene-document-persistence/spec.md) · 2 条需求 | v1 稀疏覆盖区分缺席、显式零和正值，主 View 保存合法请求。重开、旧 v1 RGB 缺省、未确认请求和非法数字或枚举的事务边界由前序文档回放核对。 [读取](../../../../Editor/Session/SceneDocumentRead.cpp) · [写入](../../../../Editor/Session/SceneDocumentWrite.cpp) · [编辑与文档](../../../../build/d13-t05/documents-Release.log) |
| [编辑操作](specs/editor-domain-edits/spec.md) · 1 条需求 | Inspector 和 View Settings 经既有事务和票据身份交付。复用实例隔离、恢复继承、非法草稿、相机移动及隐藏视口的实测。 [Inspector](../../../../Editor/Panels/PhysicalInspector.cpp) · [View Settings](../../../../Editor/Panels/Workspace.cpp) · [相机](../../../../build/d13-t05/b-recheck-1/camera.log) · [隐藏视口](../../../../build/d13-t05/b-recheck-2/visibility.log) |
| [表面求值](specs/static-surface-evaluation/spec.md) · 2 条需求 | Draw 从中心 IOR 编码波段端点，片元按各波段求光程及吸收。前序光学核对红端限制、单 IOR、零厚度、非等比和有限距离端点，本轮复跑强边缘与波段吸收。 [Draw 编码](../../../../Engine/Renderer/Draw/StaticDraw.cpp) · [体积光路](../../../../Shaders/Lighting/Volume.glsl) · [光学回放](../../../../build/d13-t05/optics-Release.log) |
| [逐灯照明](specs/punctual-lighting/spec.md) · 1 条需求 | 同一全灯表沿可达出口准备。逐波段使用实际光程、灯距和影图，入口权重独立。前序有限聚光、caster 和强光吸收的读回核对各分量。 [逐灯消费](../../../../Shaders/Lighting/Punctual.glsl) · [定向读回](../../../../build/d13-t05/light-Release.log) |
| [环境光](specs/environment-lighting/spec.md) · 1 条需求 | 对应出口的屏幕与环境各按可用份额及同一预曝光域合成，透射应用一次吸收。前序 Release 光学记录覆盖遮挡、域外、粗糙边缘、环境旋转及曝光。 [间接透射](../../../../Shaders/Lighting/Transmission.glsl) · [环境读回](../../../../build/d13-t05/optics-Release.log) |
| [颜色合成](specs/static-forward-rendering/spec.md) · 1 条需求 | 三路 Refractive 使用同一 View 的透明前 HDR/D32，写入独立后段深度。当前六组 HDR/D32 与前序偏移、MASK 和 BLEND 对照核对冻结资源版本。 [资源声明](../../../../Engine/Renderer/Paths/Forward.cpp) · [本轮三路](../../../../build/d13-t05/final-verify/optics-core-Release.log) |
| [View 准备](specs/view-preparation/spec.md) · 1 条需求 | 准备冻结合法请求，正常接受时确认实际质量和历史身份。核对双 View 各自的提交、薄壁退路、诊断及正常恢复。 [View 准备](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp) · [接受记录](../../../../Engine/Renderer/View.cpp) · [回执对照](../../../../build/d13-t05/b-recheck-2/visibility.log) |
| [Shader 代](specs/shader-generation-reload/spec.md) · 1 条需求 | 四个体积角色共用字段消费与 ABI 检查。两配置冷包复验配合 B 的未选热角色拒绝、原代保活及合法恢复，覆盖角色、字段和票据匹配。 [准入](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp) · [字段证据](../../../../Engine/Shader/SpirvUsage.cpp) · [热更](../../../../build/d13-t05/b-recheck-7/hot-merged-Release.log) |

12 条新增或更新需求与已签收实现相符。15 个新增场景按本轮重放、B 签收和前序登记的定向回放核对，随更新保留的 33 个既有场景沿原验收及直接消费者核对。固定源与实例所有权、每路 View 的冻结请求、逐波段光路和冻结合成输入与设计一致。成本结论覆盖逻辑查询次数。OpenSpec 1.13.2 严格校验通过。 [设计](design.md) · [严格校验](../../../../build/d13-t05/final-verify/openspec-pre-sync-validation.json)

<a id="archive-closeout"></a>
## 规格同步与归档

- 同步 9 份主规格，新增 5 条需求、更新 7 条需求。新增 15 个场景，随更新保留的 33 个既有场景保持原文。45 份主规格通过 OpenSpec 1.13.2 严格校验，归档增量及合并后的主规格逐份核对。 [合并计划](../../../../build/d13-t05/final-verify/spec-merge-plan.json) · [主规格校验](../../../../build/d13-t05/final-verify/openspec-synced-specs-validation.json)
- B 已签收 CR-001 至 CR-005 的实现、注释及复验证据。A 建议 X 档（GPT-6.2 Astra、`xhigh`）。B 由维护者调度，实际档位、模型和推理级别未登记。签收问题单原件和重接归档链接的阅读版均已留存。 [B 第七次签收](#b-recheck-7) · [签收原件](../../../../build/d13-t05/final-verify/signed-source/Docs/CodeReview.md) · [签收问题单](../../../../build/d13-t05/final-verify/review-signed.md)
- 2026-11-30 按 spec-driven 归档，15 项任务完成。开发计划记录 D13-T05 验收及 D13-T06 前置结果。核对归档链接、主规格和签收原件后，按模板复位当前问题单。 [归档回执](../../../../build/d13-t05/final-verify/openspec-archive.json) · [当前阶段](../../../../Docs/Developments/Developments.md#current-stage) · [工作包](../../../../Docs/Developments/D12-D13-Materials.md#d13-t05)
