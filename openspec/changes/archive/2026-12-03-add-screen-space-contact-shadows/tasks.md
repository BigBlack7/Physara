# Tasks

## 1. View 请求与 v1 场景事务

- [x] 1.1 实现每路 View 独立的 Off、Low、High 请求及校验，接入文档快照和 v1 读写。用正常 Open 与 Save/Save As 核对旧文档缺省 Off、合法档位随场景恢复、非法档位整份拒绝和离屏请求独立。对照仅切换接触质量的请求，确认既有阴影图计划与 v1 保存语义正常。 [持久化](specs/scene-document-persistence/spec.md) · [准备](specs/view-preparation/spec.md) · [Release 文档回放](../../../../build/d14-t03/local/document-Release.log)

## 2. 完整表面与有界追踪

- [x] 2.1 从实际获准的方向组和当前颜色候选解析带 generation 的灯，沿现有 Shader ABI 生成接触追踪入口。给同图声明单样本基础级读取、局部可见性输出及实际常量上传。检查没有合格颜色读者的候选和有效候选，核对绑定类型、方向、所选组、子资源范围与 AO 或预览共用的基础级。 [设计](design.md#1-从同次表面和主方向光冻结追踪输入) · [基础级与实际读者](../../../../build/d14-t03/local/paths-Release.log)
- [x] 2.2 实现米制区间、步数、起点偏移、厚度和单位退路。用实际 OpenGL 读回的一个薄片和平面对照，辨别有效命中、自遮挡、超过厚度和越界。复用标样比较两种相机、不同有效分辨率及正交有覆盖的 raw zero 与同值空白。核对 Low 和 High 的实际档位参数及边界。 [追踪规格](specs/screen-space-contact-shadows/spec.md) · [原生投影对照](../../../../build/d14-t03/local/paths-Release.log)

## 3. 逐灯消费、准入及接受

- [x] 3.1 生成实际普通受光所需的 Shader 角色，在共享直接光中按匹配灯与名义接收区间组合接触和 Hard/PCF。比较三路当前 HDR、接触结果和配对 D32，用核心和扩展接收面、薄片 MASK 实例、局部灯、环境、透明自身贡献和画外 caster 作为可区分标样。保留一个可辨认的 PCF 分数作为合并对照，并核对接触与 AO 同时有效、原阴影诊断与透明后段的绑定。用缺少一项必需接触读项的候选核实完整 Shader 代拒绝和合法恢复，登记实际包与原生角色准备成本。 [阴影](specs/shadow-rendering/spec.md) · [普通前向](specs/static-forward-rendering/spec.md) · [三路读回](../../../../build/d14-t03/local/paths-Release.log) · [换代拒绝与恢复](../../../../build/d14-t03/local/hot-Release.log)
- [x] 3.2 将效果放入按存活消费者核算的录制前准入。用一次可触发的双 View 容量拒绝比较受限候选、撤去接触后可接受的候选及额度恢复，核对已有阴影图、存活 AO 或预览、当前读者所需上传与两路各自的票据。确认 Off 或只保留独立表面时没有接触专有工作。只在新的失败证据涉及其它入口时补对应回放。 [准备](specs/view-preparation/spec.md) · [原生容量回放](../../../../build/d14-t03/local/admission-Release.log)
- [x] 3.3 以实际接受的普通颜色结算每路档位、灯、生产及兼容前驱身份，发布同票据的追踪 Pass 数、栅格、步数上限和附件逻辑字节。比较 Low、未接受切换、诊断及随后 High 与 Off 的普通接受结果，核对先前记录、实际资源数量和各路票据归属。 [准备](specs/view-preparation/spec.md) · [统计](specs/render-frame-statistics/spec.md) · [接受及成本回放](../../../../build/d14-t03/local/admission-Release.log)

## 4. 产品入口与 A 本地交接

- [x] 4.1 在主 View 的 Renderer 阴影设置接入档位选择，读取当前原因和普通接受的效果及成本。通过正常界面从无主方向光有效组切换到可用组，核对请求、有效值与图票据。比较面板显示和隐藏时的正常图工作。 [编辑器](specs/editor-viewport-output/spec.md) · [控件定向回放](../../../../build/d14-t03/local/editor-fixed-trial.log)
- [x] 4.2 在 Windows x64/MSVC 正式 Debug 与 Release 产品上执行构建和隐藏启动。用匹配的原生检查核对三路共同表面、接触和无接触的颜色与深度及退路，前序各组已经证明的风险直接引用匹配结果。固定版本、场景与相机、设备和驱动、路径和画质、分辨率、VSync、预热及样本数，对比 Off 与 High 的结构工作量。可用计时按同身份记录整图 CPU/GPU 区间及分布，登记实际计时范围和缺口。 [运行入口](../../../../Docs/Build.md#运行) · [验收](../../../../Docs/Architecture.md#tests) · [成本口径](../../../../Docs/Architecture.md#benchmark) · [本地验证记录](#a-local-verification)
- [x] 4.3 确认 D14-T03 三项目标与上述风险各有证据，按已执行、匹配复用和未覆盖记录实际命令、限制与结果。临时复现输入只进 `build/d14-t03/`。在当前问题单登记工作区及直接合同、库和程序包、运行产物和证据的身份，并按实际风险给出 B 档位建议。A 本地检查通过后交维护者调度独立审查，第 5、6 节保持待办。 [工作包](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d14-t03) · [当前问题单](../../../../build/d14-t03/final-verify/review-signed.md) · [档位规则](../../../../Docs/Developments/AgentModels.md#review-tier) · [A 交审记录](#a-review-handoff)

## 5. 独立审查、整改与复核

- [x] 5.1 B 核对 A 交接的工作树和直接消费者，按合同审核三路图、Shader ABI、方向光作用域、当前文档和接受边界。在当前问题单登记发现、实际审查配置、注释覆盖和证据。 [审查流程](../../../../AGENTS.md#review-loop) · [当前问题单](../../../../build/d14-t03/final-verify/review-signed.md)
- [x] 5.2 A 按 CR 编号整改并自检，以实际变更决定最小回放。逐项记录修正、结果、未覆盖范围和新交接版本。没有整改项时按 B 记录结算该步骤。 [当前问题单](../../../../build/d14-t03/final-verify/review-signed.md) · [首轮整改](#a-correction-1) · [第二轮整改](#a-correction-2) · [第三轮整改](#a-correction-3)
- [x] 5.3 B 对对应版本独立复核问题、原生回放和最终注释。逐项确认并签收明确的工作区和证据身份。新增缺陷沿同一问题单交回 A。 [当前问题单](../../../../build/d14-t03/final-verify/review-signed.md) · [第三轮签收](#b-recheck-3)

## 6. 签收后的最终验证与归档

- [x] 6.1 A 先核对 B 的签收清单，按所有增量及设计决策做最终原生 verify。复用匹配输入的有效证据，签收版本上重跑实际受影响和缺证的入口，记录原生环境、覆盖与结果。 [验收](../../../../Docs/Architecture.md#tests) · [最终验证](#final-verification)
- [x] 6.2 留存签收问题单、CR 修正与复核、实际和建议档位及注释结论。将七份增量同步到主规格，核对已有场景并严格校验。确认归档和历史链接后更新工作包和开发计划，再按模板重置当前问题单。 [开发计划](../../../../Docs/Developments/Developments.md#current-stage) · [空模板](../../../../Docs/CodeReview.md.tpl) · [归档记录](#archive-closeout)

<a id="a-local-verification"></a>
## A 本地验证

Windows x64/MSVC 以 `cmake --build build --config Release --target Physara --parallel 6` 构建，Debug 使用对应配置。两个产品均完成构建并以 `Physara.exe --hidden --poll-limit=3` 隐藏启动。每个配置交付 241 个 `.pshader`，Release 合计 36,883,236 字节。 [Release 构建](../../../../build/d14-t03/local/verified-build-Release.log) · [Debug 构建](../../../../build/d14-t03/local/verified-build-Debug.log) · [退出码](../../../../build/d14-t03/local/native-results.json)

原生回放以 Release 产物为输入，在 Intel RaptorLake-S Mobile Graphics Controller、OpenGL 4.6、驱动 32.0.101.6129、单样本下运行。`PrepareContactReplay.py` 沿用 D14-T01/T02 的运行框架、图观测和读回夹具，按当前 Runtime 与 Workspace 源码生成测试副本。`CompileContactReplay.ps1 -Binary ProbeReview` 链接正式库，`RunContactAcceptance.ps1` 执行两次产品启动、文档事务及渲染回放。测试输入为程序内的几何和环境标样。Shader 失效样本放在私有源码副本 `hot-root`，容量样本只在回放中限制实际图编译预算。 [生成](../../../../build/d14-t03/local/PrepareContactReplay.py) · [编译](../../../../build/d14-t03/local/CompileContactReplay.ps1) · [运行](../../../../build/d14-t03/local/RunContactAcceptance.ps1)

- v1 文档验证缺省 Off、主与离屏 View 独立、合法选择和保存快照恢复、C++ 非法档位拒绝及非法 JSON 原子拒绝。相机版本和已有阴影图设置保持配对。 [文档回放](../../../../build/d14-t03/local/document-Release.log)
- 三条路径在 683 × 427 的正交标样均读回二值 R8。核心、扩展及有覆盖的远面读回 0，MASK 孔、无遮挡平面、过厚和边界对照读回 255。HDR 和配对 D32 核对了接触只移除获准主方向光的贡献，画外 caster 保留约三分之一的 PCF 响应。偏移 `(39, 0)`、535 × 357 的透视标样核对 Hard、16 步和仅一级深度。图核对追踪位于完整表面之后，读者限于当前普通颜色。 [三路与投影回放](../../../../build/d14-t03/local/paths-Release.log)
- 双 View 录制前容量回放在同次取得中依次尝试合图、主路带接触和主路中性。三者的稳定需求分别为 20,425,035、13,701,143 和 13,409,502 字节，回放额度为 13,555,322 字节。中性 HDR/D32 与同输入的 AO 和阴影图对照逐值相同，副路保留旧票据，恢复额度后两路接受新票据。Low、未接受的 High 请求、级联诊断、普通 High 的前驱失效与后续续接、普通 Off 的零开销沿同一夹具验证。 [图准入与回执](../../../../build/d14-t03/local/admission-Release.log)
- 编辑器回放模拟聚焦和 ImGui 导航激活，使用实际档位下拉框、阴影开关及 EditorSession 意图处理。High 在无主方向组时显示原因，以及未确认或普通颜色已接受的 Off。接触追踪接受后显示真实票据、主方向光、16 步和 291,641 逻辑字节。隐藏 View Settings 前后的普通 HDR、D32 和存活 Pass 数一致。 [同套回放](../../../../build/d14-t03/local/editor-Release.log) · [控件定向回放](../../../../build/d14-t03/local/editor-fixed-trial.log)
- 缺少 `screenContact` 活动绑定的候选按角色拒绝，旧 Shader 代继续接受 High，恢复源码后从第 1 代切换至第 2 代。缓存预算从 64 MiB 调至 80 MiB，为发布包和候选包同时驻留预留空间。最终缓存占用 72,560,984 字节、452 个条目，回放累计原生创建 69 个管线、原生准备 5.36 s。 [换代与原生准备记录](../../../../build/d14-t03/local/hot-Release.log)
- 在同一场景、正交相机、Forward、PCF、AO Low、683 × 427、VSync Off 下，每组预热 20 帧并采集 40 个 CPU 样本，分别匹配 37 个 GPU 查询。整图由 Off 的 21 个存活 Pass 增至 High 的 23 个，High 含 1 个追踪 Pass、每像素最多 16 步和 291,641 逻辑字节。图 CPU 的 p50/p95 为 1.85/2.83 和 2.22/3.32 ms，整图 GPU 为 2.37/3.72 和 2.51/3.48 ms。GPU 区间覆盖场景及 UI，D14-T05 使用对应的组合压力场景。 [同输入成本回放](../../../../build/d14-t03/local/cost-Release.log)

<a id="a-review-handoff"></a>
## A 交审记录

建议独立审查采用 X 档，GPT-6.2 Astra，`xhigh`。三条路径共用派生 Shader 角色和逐灯可见性，双 View 准入会更换实际图组合，普通颜色须按实际读者发布对应的 Shader 和接触回执。建议 B 按同一版本联合核对这些边界，实际配置由维护者调度。 [当前问题单](../../../../build/d14-t03/final-verify/review-signed.md) · [A 交接清单](../../../../build/d14-t03/local/handoff.json) · [严格校验](../../../../build/d14-t03/local/openspec-validation.json)

<a id="b-first-review"></a>
## B 首审

2026-12-02，B 在 `v2.0`、基准 `1f840eaeda48105a126b53113cb0ac0024c4c7ea` 上核对 A 的交接清单和实际 diff。首审未通过，CR-001 至 CR-004 交 A 整改。B 的实际档位、具体模型及推理级别未获维护者确认。当前问题单按模块登记了本轮注释修改和剩余缺口。[问题、注释与验收记录](../../../../build/d14-t03/final-verify/review-signed.md)

- CR-001，高优先级。无遮挡的受光斜面在 Low 和 High 下均出现自遮挡，中心 289 个像素全部判为命中。CR-002，正常 High 后切级联诊断，面板保留历史票据却遗漏当前无普通消费者的原因。CR-004，普通接触颜色已提供紧凑表面，打开法线预览仍多准备一项重画管线。[B 定向标样](../../../../build/d14-t03/b-review/BReview.cpp) · [原生读回和界面文本](../../../../build/d14-t03/b-review/native.log)
- CR-003，未登记的 AO 基础角色被映射到首个接触角色。两项合法配方编译对照通过，约定的缺省哨兵断言失败。[断言](../../../../build/d14-t03/b-review/RoleContract.cpp) · [MSVC 结果](../../../../build/d14-t03/b-review/role.log)
- B 独立重放交审 Release 的三路颜色与深度、双 View 容量退路，均返回 0。斜面新增标样使用 Intel OpenGL 4.6、单样本 Forward Direct、正交相机及 Hard 阴影图。正式两配置构建和启动、文档事务、缺绑定换代和整图成本复用 A 同输入记录。5.2 由 A 完成，5.3 留给 B 复核整改后的工作区及产物。[三路](../../../../build/d14-t03/b-review/paths.log) · [双 View](../../../../build/d14-t03/b-review/admission.log) · [A 本地记录](#a-local-verification)

<a id="a-correction-1"></a>
## A 首轮整改

首审后的基准和首次交审产物独立留存。使用 `PrepareReviewReplay.py` 从当前 Runtime 和 Workspace 生成观察夹具，并沿用 B 的斜面及角色断言。`RunRoleCheck.ps1` 执行 MSVC 语法检查，`CompileContactReplay.ps1 -Binary ProbeReview` 链接本轮 Release 正式库，`RunReviewAcceptance.ps1 -Mode review` 执行定向回放。原生环境为 Intel OpenGL 4.6、驱动 32.0.101.6129、单样本。 [首审后输入快照](../../../../build/d14-t03/a-correction-1/review-baseline.json) · [准备](../../../../build/d14-t03/a-correction-1/PrepareReviewReplay.py) · [运行](../../../../build/d14-t03/a-correction-1/RunReviewAcceptance.ps1)

- CR-001 在 B 的近掠射正交斜面上，Low 和 High 各有 289/289 个样点为 R8 = 255，中心 HDR 红通道为 0.000899315，D32 为 0.80402，与 Off 对照相同。三路共同表面的薄片、MASK 孔、过厚、边界、正交远面和偏移矩形的透视对照通过。 [采样取舍](design.md#2-以固定米制区间推进并交付二值结果) · [斜面](../../../../build/d14-t03/a-correction-1/slope-Release.log) · [三路与透视](../../../../build/d14-t03/a-correction-1/paths-Release.log)
- CR-002 以当前诊断画面的 `NoConsumer` 和普通接受的历史 High 票据分别显示不可用原因和成本。两次诊断检查均读取到历史票据 6，恢复普通颜色后面板显示新票据 10 和 16 步。 [面板回放](../../../../build/d14-t03/a-correction-1/diagnostic-Release.log)
- CR-003 未登记的 AO 和接触配方均显式返回 `Count`。当前头文件通过 MSVC 的四项断言，覆盖两项合法派生和两种未登记角色。 [角色断言](../../../../build/d14-t03/a-correction-1/RoleContract.cpp) · [编译记录](../../../../build/d14-t03/a-correction-1/role.log)
- CR-004 单配方下法线预览需求由 7 增到 8。请求 Off 后一次等深重画交付相同的 313,845 个预览像素。另一次冷缓存回放对当前图施加 12,507,372 字节额度，在同次取得中撤去接触后补办重画，逐像素复现同一结果。 [准备和容量回放](../../../../build/d14-t03/a-correction-1/preview-Release.log)

整改后执行 `cmake --build build --config Release --target Physara --parallel 6` 及对应 Debug 命令。`RunReviewAcceptance.ps1 -Mode regression` 在两套正式产品上隐藏启动，在 Release 复跑三路、双 View 容量、编辑器、Shader 换代和成本检查，全部通过。缺少 `screenContact` 的候选被拒绝时继续接受第 1 代，恢复合法源码后接受第 2 代。文档事务沿用首轮的 v1 回放记录。 [Release 构建](../../../../build/d14-t03/a-correction-1/build-Release.log) · [Debug 构建](../../../../build/d14-t03/a-correction-1/build-Debug.log) · [回归结果](../../../../build/d14-t03/a-correction-1/regression-results.json) · [换代](../../../../build/d14-t03/a-correction-1/hot-Release.log)

与首轮成本回放使用相同场景、相机、Forward、AO Low、PCF、683 × 427 和 VSync Off。每组预热 20 帧，采集 40 个 CPU 样本，分别匹配 39 和 40 个 GPU 查询。Off 到 High 的存活图 Pass 由 21 增至 23，High 含 1 个追踪 Pass 和 291,641 逻辑字节。计时覆盖本机的场景和 UI 整图。 [本轮成本回放](../../../../build/d14-t03/a-correction-1/cost-Release.log)

A 自检通过，待 B 独立复核。交接清单绑定修正前后的输入、当前正式产物及实际验证证据。 [整改交接清单](../../../../build/d14-t03/a-correction-1/handoff.json) · [相对 B 首审后的修订](../../../../build/d14-t03/a-correction-1/correction.diff) · [严格校验](../../../../build/d14-t03/a-correction-1/openspec-validation.json)

<a id="b-recheck-1"></a>
## B 首轮整改复核

本次核对分支 `v2.0` 和基准 `1f840eaeda48105a126b53113cb0ac0024c4c7ea`，实时 diff 及工作区、合同、产物、回放与证据均匹配首轮整改交接。当前版本未签收。CR-002 至 CR-004 已由 B 复核通过，CR-001 和新增 CR-005 交 A 整改，5.3 继续待办。[问题单](../../../../build/d14-t03/final-verify/review-signed.md) · [输入身份](../../../../build/d14-t03/b-recheck-1/identity.log)

- B 用匹配的 Release 库和 Shader 包复跑 `ProbeReview.exe review`。Intel OpenGL 4.6 上原宽斜面 289/289 点恢复单位可见性；诊断帧 8、9 同时显示当前原因及历史普通票据 6，恢复后显示普通票据 10；正常预览首次仅增加一个键，显式 Off 及冷缓存容量退路都重画一次并匹配 313,845 个像素。以 `cl @build/d14-t03/a-correction-1/role.rsp` 重编四项角色断言，退出码 0。[原生回放](../../../../build/d14-t03/b-recheck-1/review.log) · [MSVC 输出](../../../../build/d14-t03/b-recheck-1/role.log)
- CR-001 仍开放。绕视轴转 45° 后，3 m 宽斜面的对角线 17 点均可见；收窄为 12 mm 后，相同 17 个已覆盖且受光的点在 Low 和 High 下全部自遮挡。CR-005 单独记录正交容差：同一薄片的真实视深差为 0.029 m，大裁剪范围下仍可分辨 4 个 FP32 间距，但 raw 容差对应约 0.0625 m，超过 0.04 m 命中厚度。
- B 的 `Edge.cpp` 复用已核对的观察对象并链接正式 Release 库。同一二进制在 Intel OpenGL 4.6（32.0.101.6129）与 NVIDIA RTX 4080 Laptop OpenGL 4.6（621.01）上各返回 1，均为上述两例的 Low 和 High 与预期不符。新增对照限于正交、Forward Direct、Hard、单样本。三路薄片及偏移透视、双 View 准入、构建启动、换代与计时复用 A 的整改后记录。B 仅补充本轮涉及的 Shader 斜率回退、容差单位及 Editor 当前原因的注释。[B 标样](../../../../build/d14-t03/b-recheck-1/Edge.cpp) · [Intel 读回](../../../../build/d14-t03/b-recheck-1/edge-repeat.log) · [NVIDIA 读回](../../../../build/d14-t03/b-recheck-1/edge.log)

<a id="a-correction-2"></a>
## A 第二轮整改

从 B 首轮复核后的工作树开始，先用 B 的 `Edge.exe` 在 Intel 上复现 CR-001、CR-005。`PrepareEdgeReplay.py` 沿用 B 的标样和首轮已核对的观察对象，加上同像素 HDR、D32 检查及约 −36.67°、28.07° 和 63.03° 的窄面对照。`CompileEdgeReplay.ps1` 将夹具链接到本轮 Release 库，`RunTraceReplay.ps1` 分别执行 `intel`、`nvidia` 和 `paths`。 [输入快照](../../../../build/d14-t03/a-correction-2/review-baseline.json) · [整改前复现](../../../../build/d14-t03/a-correction-2/edge-before.log) · [夹具准备](../../../../build/d14-t03/a-correction-2/PrepareEdgeReplay.py) · [回放入口](../../../../build/d14-t03/a-correction-2/RunTraceReplay.ps1)

- CR-001 用有实际覆盖的局部样本拟合窄面。Intel 的 63.03° 标样读到了大于单次 D32 舍入的局部栅格插值误差，因此拟合增加按斜率换算的亚像素余量，并报告实际残差。最终两个 GPU 的宽窄斜面在两档各有 17/17 点保持单位可见性，受光 HDR 和 D32 与 Off 匹配。原宽斜面 289/289 点与三路薄片、MASK 孔、过厚、边界、正交远面和偏移透视均通过。 [拟合与取舍](design.md#2-以固定米制区间推进并交付二值结果) · [原始深度取样](../../../../build/d14-t03/a-correction-2/edge-raster-failure.csv) · [Intel](../../../../build/d14-t03/a-correction-2/intel-Release.log) · [NVIDIA](../../../../build/d14-t03/a-correction-2/nvidia-Release.log) · [三路](../../../../build/d14-t03/a-correction-2/paths-Release.log)
- CR-005 按实际投影换算相对深度差，用样本的 FP32 间距确定可分辨范围。在近面 1 m、远面 17 m 与 131073 m 的标样中，Low、High 的薄片对照中心均读回 R8 = 0，HDR 红通道从 Off 的 0.084777832 降至 0，D32 与 Off 对账。大范围标样的实际基础级差值仍有 4 个 FP32 间距，对应 0.03125 m。 [Intel](../../../../build/d14-t03/a-correction-2/intel-Release.log) · [NVIDIA](../../../../build/d14-t03/a-correction-2/nvidia-Release.log)

以 `cmake --build build --config Release --target Physara --parallel 6` 和对应 Debug 命令重建正式产品，双方的 `Physara.exe --hidden --poll-limit=3` 均返回 0。原生定向对照在 Intel OpenGL 4.6（32.0.101.6129）和 NVIDIA RTX 4080 Laptop OpenGL 4.6（621.01）的单样本 Forward Direct、Hard 下完成。三路回归和透视在 Intel 上执行。诊断、角色查询及预览复用 B 的首轮复核记录，整图计时和 Shader 换代记录随各自运行版本留存。 [Release 构建](../../../../build/d14-t03/a-correction-2/build-Release.log) · [Debug 构建](../../../../build/d14-t03/a-correction-2/build-Debug.log) · [启动结果](../../../../build/d14-t03/a-correction-2/startup-results.json) · [首轮复核](#b-recheck-1)

A 已完成第二轮整改与自检，CR-001 和 CR-005 待 B 复核。交接清单绑定复核后原输入、当前正式产物和本轮证据。 [本轮交接清单](../../../../build/d14-t03/a-correction-2/handoff.json) · [相对 B 复核后的修订](../../../../build/d14-t03/a-correction-2/correction.diff) · [严格校验](../../../../build/d14-t03/a-correction-2/openspec-validation.json)

<a id="b-recheck-2"></a>
## B 第二轮整改复核

交接基准 `1f840eaeda48105a126b53113cb0ac0024c4c7ea`。B 核对实时工作区、6 个修订文件和清单内产物、夹具、证据。CR-005 通过，CR-001 仍未通过，5.3 待办；CR-002 至 CR-004 延用前轮签认。[当前问题单](../../../../build/d14-t03/final-verify/review-signed.md) · [输入核对](../../../../build/d14-t03/b-recheck-2/identity.log)

- **CR-001**。B 在 Intel OpenGL 4.6（32.0.101.6129）和 NVIDIA RTX 4080 Laptop OpenGL 4.6（621.01）上运行交审 `Edge.exe oblique`，两个设备均返回 0。新增对照只给同一受光窄面添加 z = −8 m 的不投影背景板。Forward Direct、Hard、683 × 427、单样本正交下，无板时 Low、High 均有 17/17 前景像素保持可见；加板后两档均为 0/17，中心直接光归零，中心深度与 Off 一致。`Backdrop.cpp` 链接交审 Release 库并复用当前观察对象，两款 GPU 的新增检查均返回 1。[对照源码](../../../../build/d14-t03/b-recheck-2/Backdrop.cpp) · [Intel](../../../../build/d14-t03/b-recheck-2/backdrop.log) · [NVIDIA](../../../../build/d14-t03/b-recheck-2/backdrop-repeat.log)
- **CR-005**。两个有限正交远面均保留真实薄片命中。远面为 131073 m 时，4 个 FP32 间距对应的 0.03125 m 深度差可区分。两路设备上两档的 R8、HDR、D32 均满足对照。B 在 Shader 中补明采样间距、稀疏拟合的输入范围和相对深度的计算依据。[Intel](../../../../build/d14-t03/b-recheck-2/oblique-repeat.log) · [NVIDIA](../../../../build/d14-t03/b-recheck-2/oblique.log)
- **偏移透视的设备差异**。NVIDIA 重放 `Edge.exe paths` 通过原宽斜面与三路正交检查，在最后的透视固定像素断言退出 2。对同一局部像素 (55, 178) 逐步读取本帧基础深度：Intel 的第 6–8 步有厚度带内的前景，实际 R8 = 0；NVIDIA 的 16 步均未采到这个前景，实际 R8 = 255。保持透视矩阵、抖动、目标像素及几何，只把测试 MASK 的截断值从 128/510 调低到 0.1，两款 GPU 均有三个可命中样本并读回 0。原固定像素期望有设备相关的覆盖前提；该差异单列为回放限制。[原断言](../../../../build/d14-t03/b-recheck-2/paths.log) · [原像素 Intel](../../../../build/d14-t03/b-recheck-2/perspective-intel-original.log) · [原像素 NVIDIA](../../../../build/d14-t03/b-recheck-2/perspective-nvidia-original.log) · [覆盖对照 Intel](../../../../build/d14-t03/b-recheck-2/perspective-intel-interior.log) · [覆盖对照 NVIDIA](../../../../build/d14-t03/b-recheck-2/perspective-nvidia-interior.log)
- **本版本成本**。B 在 Intel 上以上述工作包的成本场景重跑 Off / High。固定 Forward、AO Low、PCF、683 × 427 与 VSync Off，等待 IBL 和有效接触就绪后，每档预热 20 帧、收集 40 个 CPU 样本。存活 Pass 为 21 / 23，接触专有 Pass 为 0 / 1，逻辑字节为 0 / 291641。整图 GPU p50/p95 分别为 2.560/3.883 ms（39 个匹配样本）、2.433/3.805 ms（40 个）；计时包括 UI，此次数据未分离追踪 Pass 自身耗时。Debug/Release 正式构建和启动沿用 A 的本轮记录。[当前版本成本回放](../../../../build/d14-t03/b-recheck-2/cost.log) · [A 的构建记录](#a-correction-2)

<a id="a-correction-3"></a>
## A 第三轮整改

交接输入为 B 第二轮复核后的工作树。以该版本的正式包在 Intel 重放 B 的 `Backdrop.exe`，加远背景板后 Low、High 的 17 个前景样点都发生误遮挡，中心 HDR 红通道归零，D32 与 Off 一致。产品修订集中在接触 Shader。稀疏拟合以候选格为锚，按当步投影保留接触尺度内的实覆盖深度。跨层残差或方向证据不足时，跳过该候选并继续追踪。 [输入快照](../../../../build/d14-t03/a-correction-3/review-baseline.json) · [整改前复现](../../../../build/d14-t03/a-correction-3/backdrop-before.log) · [采样取舍](design.md#2-以固定米制区间推进并交付二值结果)

- `geometry` 在 Intel OpenGL 4.6（32.0.101.6129）和 NVIDIA RTX 4080 Laptop OpenGL 4.6（621.01）上通过。保留 B 的背景板开关，另将后景板移至 z = −4.20 m。三组对照在 Low、High 下均有 17/17 个同位置前景样点为 R8 = 255，HDR 和 D32 与各自 Off 对照一致。宽面及其它旋转窄面也通过。远面 17 m 和 131073 m 的独立薄片正例都读回 R8 = 0，中心 HDR 红通道从 Off 的 0.084777832 降至 0，中心 D32 与 Off 一致。大范围正交对照保留 4 个 FP32 间距、0.03125 m 的可分辨差。 [Intel](../../../../build/d14-t03/a-correction-3/intel-geometry-Release.log) · [NVIDIA](../../../../build/d14-t03/a-correction-3/nvidia-geometry-Release.log)
- 两款设备的 `paths` 均通过，覆盖原宽斜面两档各 289 个样点，以及 Forward、Forward+、Deferred 的独立薄片、MASK 孔、过厚、边界和远面。偏移透视夹具沿用 B 已在两款设备验证有实际薄片覆盖的 MASK 阈值 0.1。 [B 的覆盖依据](#b-recheck-2) · [Intel](../../../../build/d14-t03/a-correction-3/intel-paths-Release.log) · [NVIDIA](../../../../build/d14-t03/a-correction-3/nvidia-paths-Release.log)

Windows x64/MSVC 以 `cmake --build build --config Release --target Physara --parallel 6` 和对应 Debug 命令重建。两个正式产品的 `Physara.exe --hidden --poll-limit=3` 均返回 0。从仓库根目录调用本轮证据目录的 `PrepareTraceReplay.py` 和 `CompileTraceReplay.ps1`，再以 `RunTraceReplay.ps1 -Adapter <intel|nvidia> -Mode <geometry|paths>` 对 Release 包执行四组原生读取。诊断、角色查询、预览和热重载沿用已有验收记录，B 的整图计时适用于其记录的交审产物。 [Release 构建](../../../../build/d14-t03/a-correction-3/build-Release.log) · [Debug 构建](../../../../build/d14-t03/a-correction-3/build-Debug.log) · [启动结果](../../../../build/d14-t03/a-correction-3/startup-results.json) · [夹具入口](../../../../build/d14-t03/a-correction-3/RunTraceReplay.ps1)

CR-001 第三轮整改与自检完成，待 B 独立复核。交接清单绑定复核后原输入、本轮正式产物与回放。 [当前问题单](../../../../build/d14-t03/final-verify/review-signed.md) · [第三轮交接清单](../../../../build/d14-t03/a-correction-3/handoff.json) · [相对 B 输入的修订](../../../../build/d14-t03/a-correction-3/correction.diff) · [严格校验](../../../../build/d14-t03/a-correction-3/openspec-validation.json)

<a id="b-recheck-3"></a>
## B 第三轮复核与签收

2026-12-03，B 签收 D14-T03，CR-001 至 CR-005 全部关闭。签收基准为 `v2.0@1f840eaeda48105a126b53113cb0ac0024c4c7ea`。B 编辑前的实时 diff SHA-256 为 `a85c3560b14ba8372aac587f332618a9c55c3ea7d00e841cfd7cee904eb60f95`。34 个跟踪改动、14 个新增输入、13 项合同、524 项产物、27 项夹具和 22 项证据均匹配。相对上次复核，产品源码只改了接触片元 Shader，两份正式变更产物均为对应配置的追踪包。B 核对了最终注释与邻域筛选、拟合失败后继续追踪的语义，保留现有源码。维护者未提供本会话的实际档位、具体模型与推理级别。[问题单](../../../../build/d14-t03/final-verify/review-signed.md#b-third-signoff) · [签收清单](../../../../build/d14-t03/b-recheck-3/signed-inputs.json) · [交接核对](../../../../build/d14-t03/b-recheck-3/identity.log)

- **CR-001**。Intel（32.0.101.6129）与 NVIDIA RTX 4080 Laptop（621.01）在 OpenGL 4.6 单样本 Release 上复跑 `geometry` 与 `paths`。对于 12 mm、45° 掠射窄面，无板、−8 m 远板和 −4.20 m 近板三组前景对照，Low 和 High 的 17 个样点均保持单位可见性，HDR 和 D32 匹配 Off。原宽斜面两档各 289/289 点正确。三路不透明表面、薄片、MASK 孔、边界、过厚、远面及偏移透视均通过。两组有限正交远裁面仍保留可分辨的真实命中。[Intel 几何](../../../../build/d14-t03/b-recheck-3/intel-geometry.log) · [NVIDIA 几何](../../../../build/d14-t03/b-recheck-3/high-performance-geometry.log) · [Intel 路径](../../../../build/d14-t03/b-recheck-3/intel-paths.log) · [NVIDIA 路径](../../../../build/d14-t03/b-recheck-3/high-performance-paths.log)
- **独立正负对照**。B 在带远背景板的同一窄面前方开关一块不投射阴影图的独立薄片。两款 GPU 上，无遮挡时 Low、High 的中心 R8 = 255，有遮挡时两档均为 0，HDR 红通道从 0.000899315 降至 0。Off 在两种情况下都受光。中心 D32 始终为 0.8125。[B 源码](../../../../build/d14-t03/b-recheck-3/Mixed.cpp) · [Intel](../../../../build/d14-t03/b-recheck-3/mixed-integrated.log) · [NVIDIA](../../../../build/d14-t03/b-recheck-3/mixed-discrete.log)
- **成本与复用范围**。Intel 的既有成本场景使用 Forward、AO Low、PCF、683 × 427、VSync Off。等待 IBL 和接触效果就绪后每档预热 20 帧、采集 40 个 CPU 样本。Off/High 的存活图 Pass 分别为 21/23，接触专有 Pass 为 0/1，逻辑字节为 0/291641。整图 GPU p50/p95 分别为 1.731/3.175 ms 和 2.381/5.075 ms，各匹配 40 和 37 个样本，计时包含场景和 UI。正式构建及启动复用 A 第三轮证据；诊断、目录哨兵、预览容量、文档事务及热重载的实际运行版本见各轮记录。[当前成本](../../../../build/d14-t03/b-recheck-3/cost.log) · [A 第三轮](#a-correction-3)
- **交接**。B 已完成 5.3，A 接续 6.1 最终 verify 和 6.2 规格同步、归档。

<a id="final-verification"></a>
## A 签收后最终验证

2026-12-03，A 在 `v2.0@1f840eaeda48105a126b53113cb0ac0024c4c7ea` 核对 67 项签收输入、524 项产物、A 第三轮的所有夹具和证据，以及 B 的 7 组独立回放。A、B 两份清单之间仅有三个状态记录文件变化。保留 B 签收问题单原始字节，回放后再次核对 524 项产品身份。正式 Debug 和 Release 构建采用匹配的第三轮记录，签收的 `Physara.exe --hidden --poll-limit=3` 两次均返回 0。 [签收输入](../../../../build/d14-t03/final-verify/signed-intake.json) · [产品与回放证据](../../../../build/d14-t03/final-verify/native-evidence.json)

| 验证维度 | 结果与依据 |
|---|---|
| 完整性 | 七份增量的 9 项需求均有实现入口，14 个场景由本轮读回、已签收回放及对应的既有合同覆盖。6.1 完成，6.2 按规格同步、归档及留存结果结算。 |
| 正确性 | `Mixed.exe` 复验远背景旁同一窄面，隐藏遮挡物时 Low、High 均为 R8 = 255，显示时均为 0，中心 D32 同为 0.8125。`Edge.exe paths` 复验原宽斜面两档各 289 个样点、三路薄片和 MASK 孔、独立灯光贡献及偏移透视。正交大裁剪范围的真实薄片、宽窄斜面及两档的近远背景对照采用 B 对签收产物的双设备回放。 [混合遮挡](../../../../build/d14-t03/final-verify/mixed-Release.log) · [三路 HDR、D32 和 R8](../../../../build/d14-t03/final-verify/paths-Release.log) · [B 第三轮签收](#b-recheck-3) |
| 一致性 | 核对当前完整表面、米制比较及主方向光单次乘合，按 View 确认普通颜色、诊断和容量退路的归属。图准入、面板、预览、角色查询和热重载采用已有定向记录。以签收 Release 库重编 `DocumentProbe.exe`，v1 缺省 Off、主路冻结和副路隔离、保存快照、非法打开原子拒绝通过。 [共同表面](../../../../Engine/Renderer/Paths/ScreenInputs.cpp) · [逐灯可见性](../../../../Shaders/Lighting/Punctual.glsl) · [录制前准入](../../../../Runtime/Frame.cpp) · [普通颜色接受](../../../../Engine/Renderer/View.cpp) · [最终文档事务](../../../../build/d14-t03/final-verify/document-Release.log) |

本轮原生图形读回为 Release、Intel RaptorLake-S Mobile Graphics 的 OpenGL 4.6.0 单样本，驱动为 32.0.101.6129。偏移透视夹具采用 0.1 的 MASK 阈值，保证两款设备具有实际薄片覆盖。B 的 Intel/NVIDIA 回放以及按 View 的 Off/High 整图计时随签收记录留存。整图 GPU 时间含 UI，单 Pass 与组合压力测量归 D14-T05。 [B 整图计时](../../../../build/d14-t03/b-recheck-3/cost.log) · [D14-T05](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d14-t05)

<a id="archive-closeout"></a>
## 规格同步与归档

- B 已签收 CR-001 至 CR-005，确认产品代码与注释可读性。A 建议 X 档（GPT-6.2 Astra，`xhigh`），实际审查档位、模型及推理级别由维护者调度，签收时未提供。注释验收记录覆盖完整表面、接触追踪、逐灯消费、Shader 角色、View 准入与回执、Editor 和场景事务。 [B 签收记录](#b-recheck-3) · [签收问题单原件](../../../../build/d14-t03/final-verify/review-signed-original.md) · [签收问题单阅读版](../../../../build/d14-t03/final-verify/review-signed.md) · [B 的注释覆盖](../../../../build/d14-t03/final-verify/review-signed.md#b-的注释覆盖)
- 新建 `screen-space-contact-shadows`，同步 `editor-viewport-output`、`render-frame-statistics`、`scene-document-persistence`、`shadow-rendering`、`static-forward-rendering` 和 `view-preparation`。新增 8 项需求，更新 1 项需求，新增 13 个场景并保留原有场景。48 份主规格和本 change 均通过严格校验。 [接触阴影主规格](../../../specs/screen-space-contact-shadows/spec.md) · [合并核对](../../../../build/d14-t03/final-verify/spec-merge.json) · [主规格校验](../../../../build/d14-t03/final-verify/openspec-synced-specs-validation.json) · [Change 校验](../../../../build/d14-t03/final-verify/openspec-synced-change-validation.json)
- OpenSpec 1.13.2 于 2026-12-03 完成归档。核对归档链接和签收原件后，已按模板重置当前问题单。14 项任务全部完成。D14-T03 已验收，当前工作包转至 D14-T04 · 实现前帧辐亮度 SSR 基线，待规划。 [归档结果](../../../../build/d14-t03/final-verify/openspec-archive.json) · [当前阶段](../../../../Docs/Developments/Developments.md#current-stage) · [D14-T04](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d14-t04)
