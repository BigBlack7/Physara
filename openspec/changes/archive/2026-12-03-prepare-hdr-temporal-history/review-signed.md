# Code Review

> 本页保留 B 签收时的记录。原件与 A 的签收后复验见 [最终验证](tasks.md#final-verification)。

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查无需关注 build 目录内容，只审核 Spec 实际开发内容。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | 2026-12-03，B 已签收第二轮整改版本。CR-001 至 CR-003 全部关闭，待 A 最终验证。 |
| 模式 / 关联范围 | D15-T01，普通合成与 SSR 的共用历史准入、深度身份和逐 View 的成对发布。 [提案](proposal.md) · [设计](design.md) |
| Agent-A / Agent-B 会话 | A 为开发与整改会话。B 首审由维护者独立调度，复核沿当前问题单继续。 |
| 待审版本 | `v2.0@80918d764b99aaa546c1e51af5a5fbe725bc068c` 上的 A 第二轮整改工作区。暂存区为空，清单登记源码、合同、产品、夹具和回执的 SHA-256。 [当前差异](../../../../build/d15-t01/a-fix-2/tracked.diff) · [相对 B 首轮复核的差异](../../../../build/d15-t01/a-fix-2/from-b.diff) · [第二轮整改交接清单](../../../../build/d15-t01/a-fix-2/handoff.json) |
| A 建议的审查档位 | X，GPT-6.2 Astra，`xhigh`。同尺寸、同票据的多 View 出口必须区分，失败前缀的退休和成功历史发布跨越 RenderGraph、Runtime 与 View。 [审查分级](../../../../Docs/Developments/AgentModels.md#review-tier) |
| B 实际审查配置 | 维护者已指派 B。实际档位、具体模型及推理级别尚待维护者确认。 |
| 审查覆盖 / 排除项 | 相机生产编码和公共比较项、透明前历史与代表性深度、View 保存和 Runtime 的提交确认。逐像素 reactive 和 TAA 是 D15 后续包的交付。 |
| 检查入口、结果与限制 | A 的 Debug/Release 构建及隐藏启动、双 View 同票据出口与两方向压力重试、暂停恢复、热重载、前缀、交换及 Fatal 结果已按清单核对并复用。B 独立运行投影探针、三路径 BLEND 单独合成，以及下列两项原生回归。手工面板和其他 GPU、后端未覆盖。 [A 的证据](tasks.md#a-local-evidence) · [B 的回放入口](../../../../build/d15-t01/b-review/ReviewMain.inc) |
| A 首轮整改验证 | 修正版 Debug、Release 正式构建及隐藏启动通过。B 的两项原生复现已复跑，并通过体积色散、SSR 关闭、三路径、双 View 和提交边界回归。 [A 整改证据](tasks.md#a-correction-1) |
| B 首轮整改复核 | 编辑前核对清单全部 SHA-256，覆盖 19 项工作区文件、33 项合同输入、743 项产物、39 项夹具及 46 项证据。在相同 Release 库和 Shader 包上独立运行原问题、透明对照和新增的单点光双向移动用例。 [原问题回放](../../../../build/d15-t01/a-fix-1/b-recheck-review.log) · [透明对照](../../../../build/d15-t01/a-fix-1/b-recheck-transparent.log) · [双向移动对照](../../../../build/d15-t01/b-recheck-1/endpoints.log) |
| A 第二轮整改验证 | Debug、Release 正式构建及隐藏启动通过。CR-003 双向复现、无效设置、Unlit、原问题、透明和双 View 生命周期对照通过。 [A 第二轮整改证据](tasks.md#a-correction-2) |

## 问题与整改

### CR-001 [P2] 单级方向阴影调整过渡比例会清零普通合成前驱

- **位置**　`View::PreparePreview` 将 `ShadowDepthSet::SamplingSettings(m_ShadowSettings)` 写入 `OpaquePlan::shadows`。它只替换边长与过滤方式，默认相等比较仍包含原请求的 `transitionFraction`。最终 `SetPreparedScreenEffects` 比较整份计划并写回 `compatiblePredecessor`。 [View.cpp](../../../../Engine/Renderer/View.cpp) · [View.hpp](../../../../Engine/Renderer/View.hpp)
- **依据**　普通合成按到达其出口的实际生产配置确定前驱。只有一个方向光级联时，最后一级的过渡半宽恒为零。 [历史准入规格](specs/view-preparation/spec.md) · [MakeCascadeIntervals](../../../../Engine/Renderer/Lighting/ShadowVolumes.cpp)
- **复现与影响**　固定场景、位姿和曝光，每个方向光使用一个级联，仅将过渡比例从 0.05 调为 0.19。票据 9556 与 9557 的合成 HDR 和折射后 D32 全图读回相同。9557 的 SSR 正确接续 9556，普通合成却报告前驱 0。读取该字段的消费者会丢弃可用历史。随后把实际过滤方式从 PCF 切为 Hard，9558 的两种前驱均为 0，符合预期。 [B 原生回放](../../../../build/d15-t01/b-review/review.log)
- **整改与验证**　按普通合成实际接收的阴影配置判断兼容性。保持单级过渡调整后两个前驱均指向前次正常提交，并保留实际过滤切换时的首次失效和随后恢复。普通合成还须涵盖透明后段自身的生产输入。
- [x] A 已整改并自检
- A 修正与证据：普通合成与 SSR 共用实际阴影查询的前驱，合成另核对透明程序及色散档位。0.05 → 0.19 后，9312 的两种前驱均为 9311，HDR 和 D32 逐像素一致。切换 Hard 后 9313 两种前驱均为 0，9314 恢复追踪，稳定的普通合成 9315 与 SSR 一起接续 9314。只改体积色散时 9038 的普通合成前驱为 0，SSR 接续 9037。关闭 SSR 后再调整无效过渡比例，9042 接续普通票据 9041。 [阴影回放](../../../../build/d15-t01/a-fix-1/review.log) · [透明与无 SSR 对照](../../../../build/d15-t01/a-fix-1/transparent.log)
- [x] B 已复核通过
- B 复核与证据：同一单级联下，9006 的普通合成和 SSR 均接续 9005，合成 HDR 与代表性 D32 逐像素相同。切为 Hard 后 9007 两个前驱均为 0，9008 用新对追踪，9009 的两种前驱均为 9008。另测仅改色散时，8226 只让普通合成失效，SSR 接续 8225；关闭 SSR 后，单级过渡调整仍保留普通前驱 8229。该项原始误失效已修正。 [阴影与恢复](../../../../build/d15-t01/a-fix-1/b-recheck-review.log) · [色散与无 SSR](../../../../build/d15-t01/a-fix-1/b-recheck-transparent.log)

### CR-002 [P2] 新 Scene 提交材质诊断后无法追溯旧反射对的普通帧回执

- **位置**　文档安装调用 `View::ObserveScene`，立即清除持有普通回执的 `m_AcceptedOpaquePlan`。新 Scene 的 BaseColor 提交又在 `View::Publish` 替换 `m_RenderedScene`。保留的 `ReflectionHistory` 有资源和生产票据，但未保存这次是建史还是追踪、追踪用了哪一笔前驱。 [文档安装](../../../../Editor/Session/SceneDocuments.cpp) · [View.cpp](../../../../Engine/Renderer/View.cpp) · [ReflectionHistory](../../../../Engine/Renderer/View.hpp)
- **依据**　切换 Scene 后，新 Scene 的取样资格为空。在新 Scene 首次普通提交前，旧成功记录仍可按原 Scene 和票据核对，诊断有自己的回执。 [跨 Scene 场景](specs/view-preparation/spec.md#scenario-exclude-a-different-scene-before-a-new-output-is-accepted) · [发布设计](design.md#4-在原有发布点替换完整的-per-view-记录)
- **复现与影响**　旧 Scene 的 9559 为 `Traced`，前驱 9558。安装新文档、加入可绘模型并接受 BaseColor 诊断 9560。View 仍持有票据 9559 的反射对，新 Scene 也没有错误取样，但按旧 Scene 查询普通回执已为空，最近显示记录已指向 9560。仅核对资源票据或空文档测试图会漏掉这项回执丢失。 [B 原生回放](../../../../build/d15-t01/b-review/review.log)
- **整改与验证**　让最近一次成功普通结果的回执随历史保留，当前 Scene 的取样和有效路径继续按自身身份准入。用有几何的诊断重放上述序列，核对旧 Scene 的状态、生产票据与前驱均可追溯，新 Scene 无旧路资格，并在其首个匹配普通提交时发布新记录。
- [x] A 已整改并自检
- A 修正与证据：View 按生产 Scene 保留最近普通回执，活动路径和历史读取按当前 Scene 准入。新 Scene 的 BaseColor 诊断 9316 读回有效几何深度，旧对及 `Traced` 回执仍为 9315、前驱 9314。新 Scene 此时无普通回执和有效路径。普通提交 9317 以无前驱的 `Primed` 发布新对，替换旧回执。 [诊断与普通接受回放](../../../../build/d15-t01/a-fix-1/review.log)
- [x] B 已复核通过
- B 复核与证据：安装新 Scene 后，BaseColor 诊断 9010 的 D32 有几何覆盖。按旧 Scene 仍可查到 9009 的 `Traced`、前驱 9008 及同票据反射对，新 Scene 无普通回执及有效路径。首次普通提交 9011 以 `Primed`、零前驱发布新对，之后旧 Scene 查询失配。已核对活动路径与生产回执各自使用的 Scene 身份。 [原生回放](../../../../build/d15-t01/a-fix-1/b-recheck-review.log)

### CR-003 [P2] 相机移动时切换有效点光阴影，普通合成与 SSR 错误接续旧帧

- **位置**　`PreparedView::CompatibleShadowPredecessor` 在前后两次实际采样都为空时直接返回旧票据，跳过两套设置在同一接收位姿的比较。`PlanReflectionForView` 和普通合成发布均消费该票据。 [ViewPreparation.cpp 第 365 行](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp#L365) · [StaticDraw.cpp](../../../../Engine/Renderer/Draw/StaticDraw.cpp) · [View.cpp](../../../../Engine/Renderer/View.cpp)
- **依据**　改变阴影设置时，应在前后接收位姿分别核对设置是否改变实际生产。起点因点光在视锥外没有影图，终点因阴影被关闭没有影图，两次空采样各自只说明本帧发生了什么。 [生产身份设计](design.md) · [历史准入规格](specs/view-preparation/spec.md) · [已验收的位姿与阴影对照](../2026-12-03-add-screen-space-reflections/tasks.md#a-correction-3)
- **复现与影响**　固定静态场景和 8 MiB 预算，保留一个有限范围点光。保持阴影开启，仅移动相机，实际阴影层按 0 → 6 → 0 变化，SSR 正常接续。再从相同起点移到相同终点并同时关闭阴影，9746 的普通合成和 SSR 均误用 9745，执行一次追踪；反向移动并同时开启阴影，9748 同样误用 9747。单独固定终点、关闭 SSR，只切换阴影开关时，868 个像素的 HDR 至少一个 RGB 通道变化超过 0.01，主 D32 完全相同。 [B 双向回放及读回](../../../../build/d15-t01/b-recheck-1/endpoints.log) · [复现源](../../../../build/d15-t01/b-recheck-1/Endpoints.cpp)
- **整改与验证**　设置与位姿一起变更时，应能识别仅在一个端点生效的阴影变化。上述两个方向的首个接受帧都应将普通前驱置零、SSR 建史且追踪次数为零，下一兼容帧从新对恢复。保留仅移动时的 SSR 接续，以及 CR-001 中无效参数调整时两个角色的接续。复现使用整改清单中的 Release 库和运行环境，在仓库根目录编译、链接后运行 `Endpoints.exe`，本次退出码为 1。 [编译参数](../../../../build/d15-t01/b-recheck-1/compile.rsp) · [链接参数](../../../../build/d15-t01/b-recheck-1/link.rsp) · [运行环境](../../../../build/d15-t01/a-fix-1/Run.py)
- [x] A 已整改并自检
- A 修正与证据：随普通票据保存受光接收者状态，在前后各有接收者的位姿分别比较新旧设置。双向变更的 9676、9679 均以普通和 SSR 零前驱、零追踪 Pass 建史，9677、9680 各自读取新对。只移动相机时 SSR 随 0 → 6 → 0 层连续接续。灯始终不在覆盖范围时两种前驱均保留。Unlit 在 CPU 已规划六层时仍沿用普通前驱。固定终点对照的 868 个 HDR 像素发生变化，D32 逐像素相同。 [双向回放](../../../../build/d15-t01/a-fix-2/endpoints.log) · [无接收者对照](../../../../build/d15-t01/a-fix-2/no-receivers.log)
- [x] B 已复核通过
- B 复核与证据：独立运行双向移动用例。移入并关闭阴影的 9969、移出并开启阴影的 9972 均为 `Primed`，普通合成与 SSR 前驱均为 0，实际追踪 Pass 为 0。9970、9973 分别读取各自新对，普通合成在稳定追踪帧 9971、9974 接续。固定终点单独切换阴影，868 个 HDR 像素的 RGB 最大通道差超过 0.01，D32 逐像素一致。仅移动时 SSR 随 0 → 6 → 0 层连续接续；在点光范围外改动无效设置时，9965 的两个前驱均为 9964。Unlit 对照中 CPU 规划六层，颜色实际采样零层，普通票据 6 接续 5。 [双向移动与固定终点读回](../../../../build/d15-t01/a-fix-2/b-recheck2-endpoints.log) · [Unlit 对照](../../../../build/d15-t01/a-fix-2/b-recheck2-no-receivers.log)

## B 的注释覆盖

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| CameraSnapshot.hpp、ViewPreparation.hpp/.cpp | 相机快照、渲染与显示矩形、同 Scene 候选旧对 | 区分同次相机完整相等与跨帧共用输入相等；标明旧出口持有者 | 中心对称投影去除 XY 抖动并保留 raw D32 的有限或无限远编码；实际深度像素使用生产栅格 | 本轮已核对 |
| StaticDraw.cpp、Forward.cpp/.hpp | 绘制准备、透明前捕获、透明后合成出口 | 建史可在无前驱时进行；单独 BLEND 沿用不透明 D32，整路透明可靠性为未知 | 准备时检验旧对和阴影，组图时确定实际路径及生产角色；三个路径共用透明后段 | 本轮已核对 |
| View.cpp/.hpp | 区分活动文档、显示结果、普通计划和反射对 | 回执查询按生产 Scene，路径另查活动 Scene；零票据与空阴影采样含义各异 | 所有可拒绝检查先于发布；普通合成另查最终生产配方，诊断可保留旧普通回执 | CR-001、CR-002 的修正已核对 |
| StaticGpu.hpp、StaticDraw.cpp、Forward.cpp/.hpp、ViewPreparation.cpp/.hpp | 帧槽持有本路阴影查询和前驱，View 保留最近普通提交 | 受光绘制的接收资格与本帧影图准入结果分别保存，随该 View 的普通票据确认 | 已核对不透明、折射及 BLEND 的接收资格，空查询时对有接收者的前后位姿比较两套设置，最终发布时再核对生产配方 | 已复核 |
| Runtime/Frame.cpp | 逐 View 组图、录制、提交及发布 | 主路须有正常 UI 消费，离屏路有自己的出口；失败前缀票据用于退休 | 按本路透明前版本、用途和深度子资源取对，再核对附件与生产相机 | 本轮已核对 |

## 本轮验收与留存

- **代码正确性**　B 已签收 `v2.0@80918d764b99aaa546c1e51af5a5fbe725bc068c` 上的第二轮整改工作区。编辑前核对 19 项工作区文件、33 项合同输入、743 项产物、26 项夹具及 47 项证据的 SHA-256。三项正式问题已关闭，本轮未发现新增阻塞问题。 [A 整改输入](../../../../build/d15-t01/a-fix-2/handoff.json) · [B 签收清单](../../../../build/d15-t01/b-recheck-2/signed-inputs.json)
- **注释可读性**　通过。累计覆盖十个第一方文件。本轮在 StaticDraw.cpp 补充接收资格的来源，核对了两端点试算、无接收者分支与逐 View 发布的说明。 [绘制准备](../../../../Engine/Renderer/Draw/StaticDraw.cpp) · [阴影前驱比较](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp)
- **B 实测**　投影探针在 526×421 有效矩形对照非零抖动和零抖动，得到无限远两位姿 raw 0.01／0.0125、有限透视 0.00502513、正交 0.502513。Intel OpenGL 4.6 原生回放中，Forward、Forward+、Deferred 的仅 BLEND 计划均改变标样 RGB、保留覆盖和不透明 D32，并报告透明重投影未知。 [投影探针](../../../../build/d15-t01/Projection.cpp) · [三路径读回](../../../../build/d15-t01/b-review/blend.log)
- **复现入口**　B 的驱动链接 A 登记的 Release 库，沿用其 Runtime 观测夹具。在仓库根目录用 MSVC x64 和下列响应文件编译、链接。按 A 的运行入口设置 `PHYSARA_D15_WORK` 和 `PHYSARA_D13_CONFIG` 后，在 `build/d15-t01/b-review` 运行 `Review.exe review`，两项观测均触发缺陷，退出码 1。对照模式 `Review.exe blend` 退出码 0。 [编译参数](../../../../build/d15-t01/b-review/compile.rsp) · [链接参数](../../../../build/d15-t01/b-review/link.rsp) · [环境设置](../../../../build/d15-t01/Run.py) · [问题复现](../../../../build/d15-t01/b-review/review.log)
- A 最终验证：尚未执行。填写最终版本的原生 verify 及证据引用。
- **验证范围与交接**　B 本轮在 Intel OpenGL 4.6 运行双向移动及无接收者回放。Debug／Release 正式构建和隐藏启动、原问题、色散及双 View 生命周期回归复用 A 第二轮匹配记录。手工编辑器面板、其他 GPU 和后端未覆盖。下一环节由 A 按任务 6.1、6.2 完成最终验证、规格同步与归档。 [任务清单](tasks.md#b-recheck-2)
- 归档/重置条件：闭环验收、最终 verify、结论留存且归档成功后恢复空模板。未完成时保留本轮记录。
