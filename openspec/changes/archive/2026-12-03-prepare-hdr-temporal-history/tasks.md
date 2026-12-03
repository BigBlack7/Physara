# Tasks

## 1. A 接入相机与生产身份

- [x] 1.1 在相机快照提供与 raw D32 同编码的无抖动投影和逆变换，沿有效矩形及统一 UV 约定解释采样偏移。用离轴、非零抖动及相机移动的数值见证区分有限裁剪矩阵与无限远生产投影。近面 `0.1 m`、目标视深从 `10 m` 到 `8 m` 的对照以 `0.01` 和 `0.0125` 为独立 raw 期望，绝对误差不超过 `1e-6`。有限透视和正交沿用既有投影对照。 [投影增量](specs/view-preparation/spec.md) · [验证技能](../../../../.agents/skills/physara-verification/SKILL.md)
- [x] 1.2 统一普通合成与 SSR 的共用历史比较项，保留反射实际参与生产的配置、角色和阴影判断，以最终路径及实际效果降级结算。在 D14 静态镜面序列核对连续位姿、单档曝光跃迁、cut 与上游质量改变。比较一次只涉及显示或透明的 Shader 换代，确认反射前驱仍对应原票据。用独立校准样点检查 +1 EV 时历史 RGB 翻倍且置信度一致，效果换代后首帧建史、下一兼容帧读取新票据。 [历史增量](specs/view-preparation/spec.md) · [D14 反射回放](../2026-12-03-add-screen-space-reflections/tasks.md#final-verification)

## 2. A 接通共享合成与成对发布

- [x] 2.1 将普通颜色、代表性 raw D32、覆盖解释、透明不确定性和当前生产身份交给同一图的实际读者。复用 D13／D14 混合标样，在三条单样本路径同时核对不透明、折射及仅 BLEND 的可区分像素，再用同一场景的无透明计划核对深度复用。读回区分有限远面有效零深度与背景，确认关闭时域读者时图上无专用标记资源。 [合成增量](specs/static-forward-rendering/spec.md) · [D13 透明基线](../2026-12-01-integrate-static-transparency/tasks.md#final-verification)
- [x] 2.2 复用 Runtime 出口匹配和 `View::Publish`，由相同 View 的普通颜色与完整角色出口确认本次历史。新 Scene 准备更新取样资格，先前成功结果继续按其原身份追溯，普通接受时再结算角色的启用或关闭。用同票据、同尺寸而相机及色块不同的双 View 核对 RGBA16F、D32、矩形、采样矩阵、曝光和实际 Shader 代。用另一 View 或不同深度生产点的出口作拒绝对照。 [发布设计](design.md#4-在原有发布点替换完整的-per-view-记录)

## 3. A 核对暂停、重试和原生提交

- [x] 3.1 以同一双 View 连续序列经过一次仅 UI 的 `NoSceneOutputs`、窗口最小化、单路暂停和恢复，并在新 Scene 首个普通结果前经过诊断输出。核对每路旧票据、相机和曝光的保留，及恢复时相容路径接续或不相容路径重建。让另一条路在单路暂停时正常出图，并在恢复前改变一次有效布局，使两路的前驱和切换边界可区分。 [帧槽合同](../../../specs/frame-slot-lifecycle/spec.md) · [诊断输出合同](../../../specs/editor-viewport-output/spec.md)
- [x] 3.2 用现有图编译或准入拒绝入口检查同次取得中可用主路或可用离屏路的两种保留方向。逐笔记录成功／失败、未接受路的旧出口可读、解除限制后的恢复。用一次有真实退休票据的执行失败前缀检查发布冻结，另核对正常提交后的窗口交换错误。Fatal 沿现行停止入口校验，若失败链输入完全相同可引用已登记证据。 [D14 压力和失败基线](../2026-12-03-verify-screen-space-effects-across-paths/tasks.md#final-verification)
- [x] 3.3 通过正式 Physara 构建和隐藏启动检查集成，使用本工作包对应的 Release 产物完成原生读回和状态序列。登记环境、数据、可执行文件、Shader 包、复用／重放记录及未覆盖范围。仅在改变生成接口时扩大至直接 Shader 消费者的编译和反射。临时材料归入 `build/d15-t01/`。受影响场景达到上述判据，且产物与证据匹配后结束本地验证。 [构建说明](../../../../Docs/Build.md#构建) · [验证范围](../../../../.agents/skills/physara-verification/SKILL.md)

## 4. A 发起独立审查

- [x] 4.1 本地验证完成后在当前问题单登记基准提交、相关暂存与未暂存差异、新增输入、匹配产物、可复现回放与限制。按实际提交和跨帧风险给出 X／Y／Z 建议并附依据。保留待 B 项，由维护者配置并调度审查。 [当前问题单](review-signed.md) · [审查档位](../../../../Docs/Developments/AgentModels.md#review-tier)

## 5. 独立审查与整改

- [x] 5.1 B 核对交接版本、规格、直接消费者与可复放证据，审查相机与编码配对、同票据资源身份和接受回退。已补齐工作包中文注释，首审发现 CR-001、CR-002，待 A 整改。 [首审记录](review-signed.md) · [独立审查与注释](../../../../.agents/skills/physara-review/SKILL.md)
- [x] 5.2 A 已完成 CR-001 至 CR-003 的整改和自检，登记每轮修正版及对应原生证据。 [首轮整改](#a-correction-1) · [第二轮整改](#a-correction-2) · [当前问题单](review-signed.md)
- [x] 5.3 B 已独立复核两轮整改、原生证据与最终注释，签收第二轮整改工作区。CR-001 至 CR-003 全部关闭。 [B 第二轮复核与签收](#b-recheck-2)

## 6. A 最终验证与归档

- [x] 6.1 A 核对 B 签收的源码、产物和回放身份，完成最终 verify，登记实际回放、复用证据、独立审查及验证限制。 [最终验证](#final-verification) · [项目完成门槛](../../../../Docs/Developments/Developments.md#23-每项统一的完成门槛)
- [x] 6.2 两份增量已同步并严格校验，签收问题单已留存。归档和链接核对通过后已按模板重置当前问题单，开发计划转至 D15-T02。 [规格同步与归档](#archive-closeout) · [阶段交接](../../../../Docs/Developments/Developments.md#current-stage)

<a id="a-local-evidence"></a>

## A 本地实施与交接证据

2026-12-03，基准 `v2.0@80918d764b99aaa546c1e51af5a5fbe725bc068c`。正式 Debug、Release 构建和各自的 `--hidden --poll-limit=3` 通过。相机数值探针连接当前 Release 库。原生回放使用 Windows x64、MSVC 19.44 和 Intel RaptorLake-S Mobile Graphics Controller，OpenGL 4.6.0，驱动 32.0.101.6129。 [Debug 构建](../../../../build/d15-t01/build-Debug.log) · [Release 构建](../../../../build/d15-t01/build-Release.log) · [Debug 启动](../../../../build/d15-t01/receipt-hidden-Debug.json) · [Release 启动](../../../../build/d15-t01/receipt-hidden-Release.json)

| 任务 | 本轮结果 |
|---|---|
| 1.1 | 实际 ViewWork 产出有效矩形 526×421。无限远透视的两个位姿分别得到 raw 0.01、0.0125。有限透视与正交分别得到约 0.00502513、0.502513。无抖动正反矩阵与独立的零抖动准备一致，离轴点的 XY 偏移与渲染像素和上方方向一致。 [数值回执](../../../../build/d15-t01/projection.log) |
| 1.2 | 三路径在镜心取得同一量级的反射置信度 0.525879。+1 EV 对照的红色入射分量在登记容差内翻倍，置信度一致。纯相机移动接续旧对，cut 与 High→Low 均先建史，显露样点从 0 恢复至约 0.542。只更新显示程序时，Generation 1→2 的第一笔接受 11815 保留前驱 11814。 [三路径](../../../../build/d15-t01/paths.log) · [时域序列](../../../../build/d15-t01/state.log) · [显示包换代](../../../../build/d15-t01/reload.log) |
| 2.1–2.2 | 三路径的折射后 D32 与透明前历史可区分，关闭透明后直接复用不透明 D32。有限远面与背景的 raw 均为零，覆盖分别为 1 与 0。双 View 同尺寸共用票据 9467，预曝光分别为 0.00333333 和 0.000208333，红色历史像素分别约 0.030014 和 0.00187969。移除主路实际透明前 D32 出口后仍有折射和对端深度，主路保持 9467，离屏发布 9468。 [合成读回](../../../../build/d15-t01/paths.log) · [远面覆盖](../../../../build/d15-t01/far.log) · [双 View](../../../../build/d15-t01/lifecycle.log) |
| 3.1 | 原生最小化期间保持双路 9469。仅 UI 提交 9470 保留历史。一路暂停时对端继续提交，主路恢复后接续自己原票据，变更尺寸的离屏路先建史。安装新 Scene 后诊断仍保留原对 9473，新 Scene 的普通成功帧 9475 首次发布自己的历史。 [暂停与 Scene 切换](../../../../build/d15-t01/lifecycle.log) |
| 3.2 | 录制前以实际图编译瞬态预算拒绝合图。22,676,434 B 时主路退回中性 SSR 并保留 AO，离屏保持 9239。6,347,399 B 时同次取得 9243 最终只接受离屏，主路保持 9242，解除限制后两路恢复。失败前缀 9335 保持 9334，窗口交换失败的有效提交 9336 接续 9334。单独注入 Fatal 的进程保持 9347，新场景票据为 0。 [双向压力](../../../../build/d15-t01/pressure.log) · [前缀与交换](../../../../build/d15-t01/swap.log) · [Fatal](../../../../build/d15-t01/fatal.log) |

回放复用 D14 的第一方生成几何和 OpenGL 读回入口，使用本工作包的实际 Runtime、产品库及 Shader 包。补充的观测与注入只在本地夹具副本。复现使用 [夹具生成](../../../../build/d15-t01/PrepareReplay.py)、[编译](../../../../build/d15-t01/Compile.ps1) 和 [运行入口](../../../../build/d15-t01/Run.py)。配对、生命周期和失败测试均记录实际票据。逐像素 reactive 与 TAA 属于对应后续工作包。手工编辑器面板及其他 GPU、后端未覆盖。[交接清单](../../../../build/d15-t01/handoff.json)

A 建议 B 使用 **X 档（GPT-6.2 Astra，`xhigh`）**。审查重点是同票据两路的出口身份、新 Scene 与旧历史的隔离，以及执行错误前缀和资源退休的发布边界。由维护者配置 B。 [问题单](review-signed.md) · [档位依据](../../../../Docs/Developments/AgentModels.md#review-tier)

<a id="a-correction-1"></a>

## A 首轮整改与自检

2026-12-03，基准 `v2.0@80918d764b99aaa546c1e51af5a5fbe725bc068c`。沿 B 首审后的工作区保留注释，更新受整改影响的阴影兼容、活动路径和回执说明。整理 B 首审后的差异及与当前产品匹配的重放输入。 [首审问题单副本](../../../../build/d15-t01/a-fix-1/b-input/Docs/CodeReview.md) · [相对 B 首审的差异](../../../../build/d15-t01/a-fix-1/from-b.diff) · [整改交接清单](../../../../build/d15-t01/a-fix-1/handoff.json)

| 检查 | 修正版实测 |
|---|---|
| CR-001 阴影兼容 | 单级联过渡比例 0.05 → 0.19 后，9312 的普通合成与 SSR 前驱均为 9311，合成 HDR 和代表性 D32 逐像素一致。PCF → Hard 后 9313 的两个前驱均为 0，9314 读取新反射对，普通合成进入稳定追踪配方后 9315 接续 9314。无 SSR 时，同一类过渡变化保持普通前驱 9041。 [阴影回放](../../../../build/d15-t01/a-fix-1/review.log) · [无 SSR 对照](../../../../build/d15-t01/a-fix-1/transparent.log) |
| CR-001 透明独立输入 | 固定 Scene 内容、相机和阴影，只将体积色散由 RGB 改为 Single IOR。接受的 9038 确认实际色散档位，普通合成前驱为 0，SSR 继续读 9037。9039 的普通合成接续 9038。 [折射回放](../../../../build/d15-t01/a-fix-1/transparent.log) |
| CR-002 诊断和 Scene 切换 | 新 Scene 的 BaseColor 9316 有有效几何深度，旧 Scene 的反射对和 `Traced` 回执仍对应 9315、前驱 9314。新 Scene 的有效路径和普通回执均为空。普通提交 9317 以零前驱建史，确认自己的路径及回执，旧 Scene 查询随之失配。 [Scene 切换回放](../../../../build/d15-t01/a-fix-1/review.log) |
| 相邻回归 | 三条路径读回合成与反射，核对曝光及档位。双 View 同票据 9432 的相机与曝光不同，主路缺失确切深度出口时保持 9432，离屏推进 9433。最小化、仅 UI、单路暂停及恢复保持各自历史。纯位姿、cut、显露及小视口通过。两方向录制前容量拒绝与恢复通过。失败前缀 9636 保留 9635，正常提交 9637 后的窗口交换错误保留 9637。 [三路径](../../../../build/d15-t01/a-fix-1/paths.log) · [生命周期](../../../../build/d15-t01/a-fix-1/lifecycle.log) · [时域序列](../../../../build/d15-t01/a-fix-1/state.log) · [压力](../../../../build/d15-t01/a-fix-1/pressure.log) · [前缀与交换](../../../../build/d15-t01/a-fix-1/swap.log) |

正式 Debug、Release 构建使用工程选定的 Windows SDK 10.0.26100.0，两套产品各自以 `--hidden --poll-limit=3` 正常退出。七组回放在 Windows x64/MSVC 19.44 Release、Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0、驱动 32.0.101.6129 上运行。未受本次整改影响的投影、仅 BLEND、显示热重载和 Fatal 使用上文 A／B 已登记的原轮结果。手工面板及其他 GPU、后端未覆盖。 [Debug 构建](../../../../build/d15-t01/a-fix-1/build-Debug.log) · [Release 构建](../../../../build/d15-t01/a-fix-1/build-Release.log) · [回放入口](../../../../build/d15-t01/a-fix-1/Run.py) · [当前问题单](review-signed.md)

<a id="b-recheck-1"></a>

## B 首轮整改复核

2026-12-03，B 核对首轮整改交接清单并独立运行 Release 原生回放。CR-001、CR-002 已关闭。单级过渡变化保留两种前驱，有效过滤切换可重新建史；新 Scene 的材质诊断保留原 Scene 的普通回执，直至新普通提交替换。 [问题单](review-signed.md) · [原问题回放](../../../../build/d15-t01/a-fix-1/b-recheck-review.log) · [色散与无 SSR 对照](../../../../build/d15-t01/a-fix-1/b-recheck-transparent.log)

新增 CR-003。相机往返点光覆盖范围并同时切换阴影开关，前后实际均无影图时，普通合成和 SSR 在两个方向都误用前驱。固定终点对照确认阴影改变 868 个 HDR 像素，D32 相同。B 已更新受影响注释，5.3 保持待验收，交 A 整改。 [双向原生回放](../../../../build/d15-t01/b-recheck-1/endpoints.log)

<a id="a-correction-2"></a>

## A 第二轮整改与自检

2026-12-03，A 针对 CR-003 保留 B 的复核记录和注释。普通提交保存本帧受光绘制是否有资格读取影图。设置变化时，对前后各有接收者的位姿分别试算两套配置。相容性核对沿用实际灯组、过滤、投影及投射物，两个位姿使用各自冻结的相机和接收范围。 [相对 B 首轮复核的差异](../../../../build/d15-t01/a-fix-2/from-b.diff) · [第二轮整改交接清单](../../../../build/d15-t01/a-fix-2/handoff.json)

| 检查 | 修正版实测 |
|---|---|
| CR-003 双向设置变更 | 从点光范围外移入并关闭阴影时，9676 以普通及 SSR 零前驱完成建史，追踪 Pass 为 0。移回范围外并开启阴影时，9679 同样建史。9677、9680 分别读取 9676、9679，之后稳定的普通合成接续 9677、9680。固定终点关闭 SSR 的对照中，868 个 HDR 像素的 RGB 差值超过 0.01，D32 相同，重复关闭得到相同 HDR。 [双向回放](../../../../build/d15-t01/a-fix-2/endpoints.log) |
| CR-003 兼容对照 | 纯移动 9673 → 9674 → 9675 的实际阴影层数为 0 → 6 → 0，SSR 逐帧接续。两个位姿均在点光覆盖范围外时，9672 的普通合成与 SSR 都继承 9671。Unlit 对照同时移动并开启阴影，CPU 规划六层，颜色未使用影图，票据 6 接续 5。 [兼容回放](../../../../build/d15-t01/a-fix-2/endpoints.log) · [无接收者回放](../../../../build/d15-t01/a-fix-2/no-receivers.log) |
| CR-001、CR-002 与发布边界 | 无效单级联过渡调整后 9441 接续 9440，有效过滤切换重新建史。新 Scene 的 BaseColor 9445 保留原普通回执 9444，普通提交 9446 发布自己的记录。只改体积色散时 8507 使普通合成重建，SSR 接续 8506。双 View 同票据 8820 的出口保持可区分，主路缺失本路 D32 出口时保留 8820，离屏推进 8821。最小化、仅 UI 和恢复对照仍通过。 [原问题回归](../../../../build/d15-t01/a-fix-2/review.log) · [透明回归](../../../../build/d15-t01/a-fix-2/transparent.log) · [双 View 回归](../../../../build/d15-t01/a-fix-2/lifecycle.log) |

正式 Debug、Release 构建及各自的 `--hidden --poll-limit=3` 通过。五组原生回放使用当前 Release 库和 Shader 包，环境为 Windows x64/MSVC 19.44、Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0、驱动 32.0.101.6129。较早的投影、三路径颜色、压力及失败回执见原轮记录。本轮未覆盖手工面板、其他 GPU 和后端。 [Debug 构建](../../../../build/d15-t01/a-fix-2/build-Debug.log) · [Release 构建](../../../../build/d15-t01/a-fix-2/build-Release.log) · [夹具编译](../../../../build/d15-t01/a-fix-2/Compile.ps1) · [运行入口](../../../../build/d15-t01/a-fix-2/Run.py)

<a id="b-recheck-2"></a>

## B 第二轮复核与签收

2026-12-03，B 核对第二轮交接清单全部 SHA-256，独立重放 CR-003 的双向移动及 Unlit 对照。票据 9969、9972 均以零前驱、零追踪建史，9970、9973 分别从新对恢复。点光始终在覆盖范围外时两种前驱均保留，仅移动相机时 SSR 连续接续。Unlit 场景虽有六层 CPU 阴影规划，颜色未读取影图，普通前驱仍保留。 [双向移动回执](../../../../build/d15-t01/a-fix-2/receipt-b-recheck2-endpoints.json) · [无接收者回执](../../../../build/d15-t01/a-fix-2/receipt-b-recheck2-no-receivers.json)

B 确认代码与注释通过，CR-001 至 CR-003 全部关闭。签收基准为 `v2.0@80918d764b99aaa546c1e51af5a5fbe725bc068c` 加第二轮整改和 B 的接收资格注释。验证环境、复用项及未覆盖范围见问题单。A 负责 6.1 最终验证及 6.2 同步归档。 [签收问题单](review-signed.md) · [签收输入及证据](../../../../build/d15-t01/b-recheck-2/signed-inputs.json)

<a id="final-verification"></a>

## A 签收后最终验证

2026-12-03，A 在 `v2.0@80918d764b99aaa546c1e51af5a5fbe725bc068c` 核对 B 的签收版本。19 项工作区文件、33 项合同输入、743 项原产物、26 项夹具和 52 项证据均匹配 SHA-256，9 笔 A／B 会话回放与登记的可执行文件及日志一致。另核对 B 对 `StaticDraw.cpp` 增加的接收资格注释，去除该独立注释后源码与 A 第二轮编译输入逐字节相同。已留存 B 签收问题单原件。 [签收身份核对](../../../../build/d15-t01/final-verify/signed-verification.json) · [问题单原件](../../../../build/d15-t01/final-verify/review-signed.original.md)

从签收源码重建 Debug、Release，正式程序各自以 `--hidden --poll-limit=3` 正常退出。用新的 Release 库重编签收的回放夹具，点光移入并关闭阴影的 9369 与反向的 9372 均以零前驱、零追踪 Pass 建史，9370、9373 各读本路新对。纯移动的阴影层按 0 → 6 → 0 变化，SSR 逐帧接续。固定终点的 868 个 HDR 像素变化超过 0.01，D32 相同。Unlit 对照中 CPU 规划六层，颜色采样零层，票据 6 接续 5。复建后的正式 Shader 包与签收记录一致。 [正式构建与产品指纹](../../../../build/d15-t01/final-verify/final-products.json) · [双向移动](../../../../build/d15-t01/final-verify/endpoints.log) · [Unlit](../../../../build/d15-t01/final-verify/no-receivers.log)

| 规格与覆盖 | 实现与验收依据 |
|---|---|
| 生产投影，3 个场景 | 无抖动投影保留实际渲染的 Reverse-Z 编码，有限裁剪投影用于空间范围。复用离轴读回，无限远两位姿为 0.01、0.0125，并核对有限透视、正交与有效矩形。 [投影实现](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp#L216) · [数值对照](../../../../build/d15-t01/projection.log) |
| 历史兼容与发布，8 个场景 | 冻结同 View、Scene、内容、镜头与布局，阴影按前后接收位姿结算，各角色再比较实际配方。Runtime 按各路颜色消费、透明前版本、深度子资源及提交票据取对。路径等待、切换和在途可读性沿用 D11-T04 的接受证据。连续位姿、曝光、显示热重载、双 View、Scene 诊断、容量、失败前缀与交换沿用已登记回放。 [历史输入](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp#L345) · [View 接受](../../../../Engine/Renderer/View.cpp#L1075) · [Runtime 出口](../../../../Runtime/Frame.cpp#L793) · [路径切换基线](../2026-11-27-enable-deferred-path-switching/tasks.md#final-verification) · [A 本地记录](#a-local-evidence) · [A 第二轮回归](#a-correction-2) |
| 共享合成与代表性深度，4 个场景 | 三条路径均使用共享透明后段。折射交付后段 D32，仅 BLEND 维持上游覆盖和深度。透明活动且无逐像素标记时交付图级不确定性。透明排序、背景与曝光沿用 D13-T06 回放，三路径、折射深度身份、有限远面零深度和仅 BLEND 对照依 A／B 记录。 [合成出口](../../../../Engine/Renderer/Paths/Forward.cpp#L2981) · [透明基线](../2026-12-01-integrate-static-transparency/tasks.md#final-verification) · [三路径](../../../../build/d15-t01/paths.log) · [远面覆盖](../../../../build/d15-t01/far.log) · [仅 BLEND](../../../../build/d15-t01/b-review/blend.log) |

OpenSpec 1.13.2 严格校验通过。三项变更需求与 15 个场景均已按代码、已登记的版本与本次原生证据核对。View 持有接受记录，Runtime 核对图出口和提交，合成沿既有 Pass 顺序交付。B 对 CR-001 至 CR-003 的代码与十个第一方文件的注释均已签收。A 建议 X 档（GPT-6.2 Astra，`xhigh`），B 实际配置未登记。当前复跑为 Windows x64、Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0 单样本，驱动 32.0.101.6129。手工面板、其他 GPU 和后端未覆盖。 [Change 严格校验](../../../../build/d15-t01/final-verify/verify-change.json) · [独立签收](#b-recheck-2)

<a id="archive-closeout"></a>

## 规格同步与归档

- 两份现行规格同步了 3 项修改需求，原有 10 个场景的内容全部留存，并加入 5 个验收场景。归档前核对合并结果，49 份现行规格与活动 change 均通过严格校验。 [view-preparation](../../../specs/view-preparation/spec.md) · [static-forward-rendering](../../../specs/static-forward-rendering/spec.md) · [合并核对](../../../../build/d15-t01/final-verify/sync-audit.json) · [主规格严格校验](../../../../build/d15-t01/final-verify/openspec-synced-specs-validation.json)
- OpenSpec 1.13.2 已于 2026-12-03 完成归档。两份主规格在移动前已同步，归档保留当时的增量及 B 签收结论。 [归档回执](../../../../build/d15-t01/final-verify/openspec-archive.json) · [B 签收记录](review-signed.md) · [签收原件](../../../../build/d15-t01/final-verify/review-signed.original.md)
- D15-T01 已验收。当前工作包已指向具备前置的 D15-T02 · 实现 TAA 前高度雾合成。 [当前阶段](../../../../Docs/Developments/Developments.md#current-stage) · [D15-T02](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d15-t02)
- 归档链接核对通过后，当前问题单已按模板逐字节复位。OpenSpec 当前无活动 change，归档的 13 项任务均已完成。 [归档链接核对](../../../../build/d15-t01/final-verify/archive-audit-before-reset.json) · [活动清单](../../../../build/d15-t01/final-verify/openspec-final-list.json)
