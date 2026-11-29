# Tasks

## 1. 有效材质、透明工作集与有序命令

- [x] 1.1 在 [D13-T01 开发计划](../../../../Docs/Developments/D12-D13-Materials.md#d13-t01) 登记实施启动和 change 引用。从冻结的有效材质分出 BLEND，覆盖缓存命中和冷准备。用一组同源实例的 OPAQUE、MASK、核心 BLEND 及活动扩展 BLEND 对照，核对各自实际颜色去向、特定目标的受限原因，以及透明项在表面和 caster 工作集中的剔除。 [路由规格](specs/static-forward-rendering/spec.md) · [表面规格](specs/core-gbuffer/spec.md)
- [x] 1.2 沿现有几何、实例和参数所有权打包透明 Draw。用包含相邻兼容项、不兼容中间项和同深项的序列，在固定相机及发生远近交叉的相机下核对 CPU 排序键、实际命令和实例范围。检查顺序及完整绑定兼容时即完成，保留此序列给原生叠层复用。 [排序设计](design.md#2-先确定透明顺序再复用现有批次提交)

## 2. 覆盖求值、Shader 和透明光栅状态

- [x] 2.1 接通显式 alpha 模式的生成材质 ABI、颜色片元的预乘输出和独立透明 Pipeline 键。构建受影响的正式包并核对 CPU/GLSL 编码、反射、冷包与热候选使用的实际角色、状态和目标格式。用一次具体的相关角色不匹配检查候选拒绝及旧完整代的保留。 [覆盖率规格](specs/static-surface-evaluation/spec.md) · [光栅设计](design.md#3-复用颜色程序增加透明光栅阶段)
- [x] 2.2 在同一原生图标样中使用可独立复算的纹理、顶点和因子 alpha，比较零覆盖及非零低于 cutoff 时的 BLEND，和 MASK 阈值边界。加入带非对称法线贴图的镜像实例，比较单面剔除与双面响应。读回 HDR 和深度，证明覆盖率只乘一次、背面翻转一次，且环境中的 OPAQUE 或 MASK 命中仍可辨认。 [覆盖率规格](specs/static-surface-evaluation/spec.md)

## 3. 共享组图、受光和提交

- [x] 3.1 在共享天空后声明 BLEND，授权加载后的工作色及最终只读 D32，接到现有显示和预显示 HDR 消费者。用 1.2 的透明叠层和带 MASK 孔、天空、远面及留边的背景对照，以各层的已知覆盖率计算 `Cout = a × Csrc + (1 − a) × Cdst`，核对实际 HDR、目的覆盖 alpha、D32 与 Deferred 表面分类。确认被不透明深度挡住的像素、图版本及声明范围，保留原不透明计数边界。 [组图合同](design.md#4-在天空之后声明一个共享颜色节点)
- [x] 3.2 将受光 BLEND 接到同一 View 的完整灯表、影图、环境和发射。在一个代表性受光标样中分离局部灯、MASK 阴影接收、IBL 和非单位曝光自发光，用关闭对应输入或已有独立受光参考核对各项差值。与 Unlit 行和去掉 BLEND 的影图对照，确认适用色域和 caster 范围。 [受光规格](specs/static-forward-rendering/spec.md)
- [x] 3.3 让透明准备随实际 View 计划就绪、撤回和保活。用只有透明受光的正常 View 和取消透明需求的对照，核对真实 Pass、全灯读取、无存活 Froxel 消费者时的写入和独占额度归还。选一种被本次缓冲或角色改动实际触及的准备拒绝，在另一 View 照常输出的条件下验证旧票据、对端新提交和恢复后的正常接受。 [View 规格](specs/view-preparation/spec.md) · [既有双 View 准入证据](../2026-11-27-enable-deferred-path-switching/tasks.md#final-verification)

## 4. 编辑与用户可见状态

- [x] 4.1 用现有实例事务开放兼容材质的 BLEND、覆盖 alpha 和继承编辑，呈现 Primitive 排序限制。通过正常编辑器入口验证同源实例只修改一项，执行 Undo、Redo 和场景 v1 保存重开。核对 Inspector 的目标、准备或诊断原因、实际接受的混合角色和票据，覆盖相邻的受限组合及未参绘实例。 [编辑规格](specs/editor-domain-edits/spec.md)
- [x] 4.2 根据实际交付在现有 [构建和使用说明](../../../../Docs/Build.md#cpu-资产导入) 更新透明支持范围、覆盖语义及排序限制。核对说明与已接受画面、Inspector 能力和组合边界一致。

## 5. A 本地集成检查与交接

- [x] 5.1 对同一冻结场景和匹配视角、矩形、曝光及画质，取得 Forward、Forward+、Deferred 的正常接受结果。复用 2.2、3.1 和 3.2 的标样，核对三路实际执行身份、颜色差分及配对表面，自发光和透明叠层按解析或匹配参考复算。核心不透明像素按现有格式容差解释，覆盖与深度合同单独对账。 [三路径参考](../../../../Docs/Performance/ThreePathReference.md#画质与表面)
- [x] 5.2 构建受影响的 Windows x64 Debug、Release 产品与同配置 Shader 包，核对正式程序的有界隐藏启动和退出。`openspec validate add-sorted-alpha-blend --strict` 通过后，记录实际执行、复用、未覆盖范围及设备/驱动。开发夹具放在 `build/d13-t01/`。复用匹配输入的既有结果，已识别风险有证据且工作包条件满足即停止扩测。 [构建入口](../../../../Docs/Build.md) · [验证范围](../../../../.agents/skills/physara-verification/SKILL.md)
- [x] 5.3 A 按实际落地范围登记待审源码、产物、标样和证据身份，在 [当前问题单](../../../../build/d13-t01/final/review-signed.md) 给出 X/Y/Z 建议及具体理由，重点说明透明排序、覆盖、Shader 准入或共享资源中的实际审查风险。交维护者调度，保留 B 的任务待完成。 [B 档位依据](../../../../Docs/Developments/AgentModels.md#review-tier)

## 6. 独立审查、整改与签收

- [x] 6.1 B 在独立会话复核实际代码、直接消费者和对应验证证据，覆盖透明顺序、表面与着色准入边界。完善本轮涉及的完整第一方文件注释，在问题单记录实际配置、覆盖范围、可定位结论和稳定 CR 编号。首审发现 CR-001 至 CR-004，均为 P1，待 A 整改。[首审问题单](../../../../build/d13-t01/final/review-signed.md#问题与整改) · [B 原生回放](../../../../build/d13-t01/b-first/native.log)
- [x] 6.2 A 处理属于自己的整改及本地复验，按 CR 登记实际变更和针对性回放，并交回 B。[首轮整改](#a-correction-1) · [第二轮整改](#a-correction-2) · [第三轮整改](#a-correction-3) · [第四轮整改](#a-correction-4) · [第五轮整改与证据](#a-correction-5)
- [x] 6.3 B 独立复核最终改动、针对性证据和注释。CR-001 至 CR-006 全部关闭，代码正确性与注释可读性均通过。[B 最终签收与证据](#b-recheck-5)

## 7. 最终验证与归档

- [x] 7.1 B 签收后，A 比对最终源码、Shader、产品和夹具与签收输入，完成匹配版本的必要原生 verify 和严格规格校验。核对 D13-T01 完成条件，记录实际运行、复用及证据边界。 [A 最终验证](#final-verification)
- [x] 7.2 最终验证通过后同步本 change 增量并归档，核对主规格、工作包状态和归档引用。留存 A 的建议档位、B 的实际配置和签收证据后重置当前问题单，按阶段入口记录下一工作包。 [归档记录](#archive-closeout)

<a id="a-local-verification"></a>
## A 本地验证

2026-11-29 在 Windows x64、MSVC、Intel RaptorLake-S Mobile Graphics Controller、OpenGL 4.6.0 驱动 32.0.101.6129 上执行。Debug 和 Release 各自构建 `Physara` 与同配置正式 Shader 包。两版正式程序的 `--hidden --poll-limit=3` 都以 0 退出。用 OpenSpec 1.13.2 执行 `openspec validate add-sorted-alpha-blend --strict`。[Debug 构建](../../../../build/d13-t01/final-build-Debug.log) · [Release 构建](../../../../build/d13-t01/final-build-Release.log) · [启动退出码](../../../../build/d13-t01/hidden-status.log) · [规格校验](../../../../build/d13-t01/openspec-strict.log)

| 检查 | 当前结果 |
|---|---|
| 排序、覆盖、表面 | 三条路径读取同一静态场景。中心三层合成得到 HDR RGB `(0.125, 0.25, 0.5)`、目的 A `1`、原 D32 `0.552764`。从 GPU 参数缓冲取得六条单实例命令。同深实体顺序、兼容批次、相机反向重排、单面剔除及不透明遮挡与解析预期一致。纹理样本核对因子 A、顶点 A、纹理 A 以及 MASK 阈值。Deferred G3 仍来自上游表面。 [Release](../../../../build/d13-t01/order-Release.log) · [Debug](../../../../build/d13-t01/order-Debug.log) |
| 法线和 Shader 准入 | 镜像双面实例的法线读回与非对称贴图解码的 `(-0.615761, 0.267873, 0.741001)` 及其背面反向相符，镜像单面实例的背面保持背景。正式包通过生成 ABI 的读取，实际着色角色复用核心颜色包。去除热候选 `StaticForwardPhysical` 的 `baseColorImage` 活动绑定触发角色拒绝，原完整代继续接受新透明票据。 [Release](../../../../build/d13-t01/roles-Release.log) |
| 天空和附件 | 三路分别核对天空、MASK 孔及幸存像素、D32 为零的有限远平面、渲染矩形留边。实际图加载上游工作色并读取最终深度，显示读取新的 HDR 版本。统计分别记录两个不透明表面和三个总 Draw。 [Release](../../../../build/d13-t01/sky-Release.log) · [Debug](../../../../build/d13-t01/sky-Debug.log) |
| 受光与影图 | 只让 BLEND 受光，核对实际全灯表读取和零 Froxel 写入。逐项切除输入后，三路同一接收像素的 R 通道为 `0.10022`（点光）、`0.0289917`（MASK 阴影内及仅发射）、`0.111938`（IBL）。独立按 `0.25` 预曝光和 `0.5` 覆盖复算发射，Unlit 对照保持基色合成。去掉透明对象并修改另一透明对象的投射开关后，六层共 393216 个 D32 样本完全相同，实际接受的影图全量复用。 [Release](../../../../build/d13-t01/lighting-Release.log) |
| 双 View 准入 | 将当轮原生 Shader 准备额度设为 1 触发所需透明键等待。主 View 保留上一次接受票据，对端在同一轮获得新票据。观察实际共享批次中由主路撤回的写入数和字节。主路恢复并取得正常透明角色，取消透明需求后独占参数及 Pass 不再入图。 [Release](../../../../build/d13-t01/peer-Release.log) · [Debug](../../../../build/d13-t01/peer-Debug.log) |
| 编辑回放 | 通过 `EditorSession` 的编辑、历史和文件入口，从实际 glTF 创建同源实例并覆盖一个源槽。验证继承、Undo、Redo、v1 保存重开、接受角色与票据。同图包含活动扩展受限和未参绘目标。面板控件及其消费字段以源代码核对。 [Release](../../../../build/d13-t01/editor-Release.log) · [Debug](../../../../build/d13-t01/editor-Debug.log) |

受光数值和热候选用 Release。叠层、天空、双 View 与编辑在 Debug 和 Release 各回放一次。验证装置复用正式 Runtime、Renderer、RHI、Editor 与 Shader 包，在 `build/d13-t01/` 的 Runtime 副本中观察图和接受出口。结果覆盖上述设备与单样本配置。[编译入口](../../../../build/d13-t01/Compile.ps1) · [观察入口](../../../../build/d13-t01/Instrument.py)

<a id="a-review-handoff"></a>
## A 交审

A 建议使用 X 档（GPT-6.2 Astra `xhigh`）。实际顺序要从 CPU 排序、批次、GPU 参数到预显示 HDR 关联核对。双 View 需结合 Shader 准入、上传归还和真实提交确认，验证透明 Pass 等待或退出时各路仍使用自己的有效资源和票据。 [问题单](../../../../build/d13-t01/final/review-signed.md) · [A 输入与原生产物 SHA-256](../../../../build/d13-t01/a-local-inputs.json)

<a id="a-correction-1"></a>
## A 首轮整改

| 审查项 | 修正与回放 |
|---|---|
| CR-001 排序精度 | 以眼点相对的包围盒中心计算稳定视深。正交相机旋转 45° 后，原点和整体平移 `2^48` 的两面合成读回一致。Release 复跑同深、反向相机和三路径间接绘制。 |
| CR-002 诊断回执 | 冻结场景的 OPAQUE/MASK 提供诊断接收者，普通受光仍可消费 BLEND。纯 BLEND 下级联请求回退并合成实际 HDR 与实例票据。加入 MASK 后接受四级诊断并保留原普通颜色票据。 |
| CR-003 安全槽回收 | 在新工作集申请容量前释放已知无消费者的私有绘制缓冲，后续按实际 Draw 和退出路径撤回余量。在 `256 MiB` 已满的账目中双向切换 BLEND 和 OPAQUE，两路都接受新票据。 |
| CR-004 对端准入 | 透明实例与间接参数按实际新增驻留额度计入准入，并为有效主路尚未分配的固定输入留出字节和条目。单独填满两种额度时主路仍取得新 Froxel 帧，离屏保留上一笔并报告对应限制。归还容量后两路接受同轮输出。 |

Windows x64 Debug 与 Release 重新构建 `Physara` 和同配置正式 Shader 包，两种配置的 `--hidden --poll-limit=3` 均以 0 退出。OpenSpec 1.13.2 严格校验和 Git diff 空白检查通过。原生回放在 Intel RaptorLake-S Mobile Graphics Controller、OpenGL 4.6 驱动 32.0.101.6129 上执行，两种配置都通过四项定向回放。复用 B 首审的场景输入和 Runtime 观察入口，容量用例在逻辑账目模拟占用，资源准入、图和提交使用正式实现。Release 另回放已有三路径排序、天空与深度、双 View Shader 等待恢复。 [Debug 构建](../../../../build/d13-t01/a-correction-1/build-Debug.log) · [Release 构建](../../../../build/d13-t01/a-correction-1/build-Release.log) · [Debug 回放](../../../../build/d13-t01/a-correction-1/native-Debug.log) · [Release 回放](../../../../build/d13-t01/a-correction-1/native-Release.log) · [启动状态](../../../../build/d13-t01/a-correction-1/hidden-status.log) · [规格校验](../../../../build/d13-t01/a-correction-1/openspec-strict.log)

编辑器事务、环境光及 Shader 热候选的完整回放沿用 A 初交的覆盖记录。本轮结果和输入已交 B，B 的复核勾选保持待确认。 [A 初交验证](#a-local-verification) · [问题单](../../../../build/d13-t01/final/review-signed.md) · [首轮整改清单](../../../../build/d13-t01/a-correction-1/inputs.json)

<a id="b-recheck-1"></a>
## B 首轮整改复核

独立核对整改清单并重放 Release 原生用例，四项原用例通过。CR-002 已关闭，纯 BLEND 回退的实际 HDR、可见 MASK 接收者的四级诊断及两种票据均匹配。CR-001、CR-003、CR-004 仍待 A 整改。B 分别复现了局部顶点深度差在大世界平移后导致反序、受限 BLEND 推迟冷不透明面首帧提交，以及等形透明批次的新纹理占用主 View 的 Froxel 余量。已补充同帧材质索引、诊断接收资格、实际排序输入及准入时点的注释。任务 6.3 保持待签收。[问题与复核要求](../../../../build/d13-t01/final/review-signed.md#问题与整改) · [原用例](../../../../build/d13-t01/b-recheck-1/replay-release.log) · [局部深度读回](../../../../build/d13-t01/b-recheck-1/local-center.log) · [双 View 容量与票据](../../../../build/d13-t01/b-recheck-1/cold-residency.log)

<a id="a-correction-2"></a>
## A 第二轮整改

| 审查项 | 修正与回放 |
|---|---|
| CR-001 局部深度 | 排序使用对象平移减眼点及对象线性变换后的局部包围盒中心。局部 `-4` 和 `-4.0078125` 的两块面在原点与 `2^48` 平移后均按正确顺序叠色。原视轴旋转、同深及反向相机对照通过。 [局部深度 Release](../../../../build/d13-t01/a-correction-2/LocalCenter-Release.log) · [Debug](../../../../build/d13-t01/a-correction-2/LocalCenter-Debug.log) |
| CR-003 冷资源与安全槽 | 采集可绘项时，分配压力可回收当前安全槽尚未绑定的绘制缓存。实际 Draw 形成后释放无消费者的独占存储。满额下受限 BLEND 可见，首帧仍交付冷 OPAQUE 票据及正确的跳过原因。原双向切换通过。 [容量 Release](../../../../build/d13-t01/a-correction-2/ColdResidency-Release.log) · [Debug](../../../../build/d13-t01/a-correction-2/ColdResidency-Debug.log) |
| CR-004 分配与撤回 | 在设备实际申请点为有效计划保留字节和条目，覆盖等形批次的冷纹理和页扩容。几何页按余量取得 `128 B`，共用覆盖白图计一份。两种满额测试均只接受主路，容量恢复后两路提交。主路等待 Shader 撤回预留时，同帧只重试一次，离屏取得新票据。 [重试 Release](../../../../build/d13-t01/a-correction-2/residency-retry-Release.log) · [Debug](../../../../build/d13-t01/a-correction-2/residency-retry-Debug.log) |

在 Windows x64 MSVC 和 Intel OpenGL 4.6 驱动 32.0.101.6129 上重新构建并运行 Debug、Release 正式产品，`--hidden --poll-limit=3` 都以 0 退出。两种配置重放 B 新增标样、首轮四项用例及同帧重试。容量压力由夹具模拟其余持有者占用，实际资源分配、图和提交沿正式实现执行。Release 另回放既有三路径排序、天空与深度、双 View Shader 等待恢复。编辑器事务、完整受光分量和热候选沿用 A 初交的覆盖记录。OpenSpec 1.13.2 严格校验通过。 [正式构建 Release](../../../../build/d13-t01/a-correction-2/build-Release.log) · [Debug](../../../../build/d13-t01/a-correction-2/build-Debug.log) · [首轮回归 Release](../../../../build/d13-t01/a-correction-2/ReviewCases-Release.log) · [Debug](../../../../build/d13-t01/a-correction-2/ReviewCases-Debug.log) · [启动状态](../../../../build/d13-t01/a-correction-2/hidden-status.log) · [规格校验](../../../../build/d13-t01/a-correction-2/openspec-strict.log)

CR-002 保留 B 关闭记录。CR-001、CR-003、CR-004 的 A 结果已登记，任务 6.3 待独立复核。 [问题单](../../../../build/d13-t01/final/review-signed.md) · [第二轮整改清单](../../../../build/d13-t01/a-correction-2/inputs.json)

<a id="b-recheck-2"></a>
## B 第二轮整改复核

B 核对 A 第二轮清单并重放 Release 局部中心、冷分配、首轮回归及主路 Shader 等待后的离屏重试。上述用例全部通过。CR-001 已关闭，CR-002 保持关闭。追加原生对照复现三项问题。

| 编号 | 实际结果 |
|---|---|
| CR-003 [P1] | 3 个 BLEND 变为 1 个 BLEND 加 1 个已预热 OPAQUE，最终净增 4076 B。在 4088 B 余量下，旧透明命令缓冲释放前的 4096 B 申请使主路错过切换帧。 |
| CR-004 [P1] | 两路均有 Froxel 预留且离屏先收尾时，离屏接受 58，仍可独立交付的主路停在 57。 |
| CR-005 [P2] | 主路成功切到 Forward 并归还 Froxel 预留，先因容量被拒的离屏透明面到下一帧才提交。 |

六个生产文件已补充精度、缓存回收、设备计费及重试的注释。任务 6.3 保持待签收。容量对照在 Intel OpenGL 4.6 上使用模拟驻留占用，分配和提交走正式实现。[问题单及再验要求](../../../../build/d13-t01/final/review-signed.md#问题与整改) · [局部中心](../../../../build/d13-t01/b-recheck-2/LocalCenter.log) · [冷资源](../../../../build/d13-t01/b-recheck-2/ColdResidency.log) · [首轮回归](../../../../build/d13-t01/b-recheck-2/ReviewCases.log) · [失败撤回](../../../../build/d13-t01/b-recheck-2/retry.log) · [追加对照](../../../../build/d13-t01/b-recheck-2/transitions.log)

<a id="a-correction-3"></a>
## A 第三轮整改

| 编号 | 修正与原生结果 |
|---|---|
| CR-003 | 两组 Draw 先编码批次，按实际实例块和命令跨度共同结算槽内旧存储，随后分配各自的缓存。在 4088 B 余量下，透明命令从 3 条变为 1 条，主路和离屏在切换帧共同从 15 到 16，剩余 12 B。4116 B 对照也在首帧交付。 |
| CR-004 | 有效计划的驻留预留先过设备容量检查，收尾继续为对端已获准的预留留出余量。只移动离屏相机、离屏先收尾时，主路从 57 到 58 并接受 Deferred，离屏保留 57 并报告 `SceneResidencyPending`。离屏相机保持原位时，两路同帧接受，主路使用 Forward+。补足第二组 Froxel 的容量后，两路均持有预留，离屏先收尾仍可共同接受 Forward+。 |
| CR-005 | 同帧重试前比较扣除实际占用和对端待物化预留后的设备余量。64 B 冷纹理由首次拒绝转为同帧交付，两路共同从 36 到 37，主路选 Forward 且图中无 Froxel 写入，离屏透明角色使用票据 37。主路继续使用 Forward+、实际消费预留时，容量保持原值，离屏不重试。原有主路 Shader 等待撤回后的同帧重试也通过。 |

Windows x64 MSVC、SDK `10.0.26100.0` 的 Debug 和 Release 均构建并通过 `--hidden --poll-limit=3`。两配置重链 B 原始 `Transitions.cpp`，另运行同源的两路容量与实际消费对照，并复验局部深度、冷纹理字节和条目拒绝及恢复、页扩容、白图共用、首轮回归和 Shader 等待撤回。Release 另运行三路径排序、天空与深度、双 View 等待恢复。OpenSpec 1.13.2 严格校验通过。 [本轮输入与产物](../../../../build/d13-t01/a-correction-3/inputs.json) · [Release 构建](../../../../build/d13-t01/a-correction-3/build-Release.log) · [Debug 构建](../../../../build/d13-t01/a-correction-3/build-Debug.log) · [Release 检查状态](../../../../build/d13-t01/a-correction-3/run-Release.log) · [Debug 检查状态](../../../../build/d13-t01/a-correction-3/run-Debug.log)

容量压力沿用夹具模拟其他持有者的设备逻辑占用，实际资源创建、图和提交在 Intel OpenGL 4.6.0 驱动 32.0.101.6129 执行。票据示例取本轮 Release；编辑器事务、完整受光分量和热候选沿用初交覆盖。 [B 标样 Release](../../../../build/d13-t01/a-correction-3/Transitions-Release.log) · [B 标样 Debug](../../../../build/d13-t01/a-correction-3/Transitions-Debug.log) · [补充对照 Release](../../../../build/d13-t01/a-correction-3/AdmissionControls-Release.log) · [补充对照 Debug](../../../../build/d13-t01/a-correction-3/AdmissionControls-Debug.log) · [失败撤回](../../../../build/d13-t01/a-correction-3/residency-retry-Release.log)

CR-001、CR-002 保留 B 关闭记录。CR-003 至 CR-005 已由 A 自检，任务 6.3 待 B 独立复核。 [当前问题单](../../../../build/d13-t01/final/review-signed.md)

<a id="b-recheck-3"></a>
## B 第三轮整改复核

B 核对第三轮交接输入和产物，独立运行六组 Release 原生检查。4088 B 余量的混合批次换形通过。离屏先收尾时保护主路的已准入预留，两路都能容纳时共同提交；主路成功切至 Forward 后，64 B 冷纹理所在的离屏路在同帧取得票据。CR-004、CR-005 关闭，CR-001、CR-002 保持关闭。[换形与切路](../../../../build/d13-t01/b-recheck-3/Transitions.log) · [容量对照](../../../../build/d13-t01/b-recheck-3/AdmissionControls.log)

| 待整改项 | B 原生对照 |
|---|---|
| CR-003 [P1] | 从 12 个 BLEND 切到一个新顶点布局的 OPAQUE。可回收 4336 B，实际区间、纹理和绘制缓冲合计 4316 B；满额时新页取走全部 4336 B，主路在后续 8 B 纹理申请处停在票据 41。 |
| CR-006 [P2] | 离屏规划成功、先收尾因主路预留被拒，主路随后因 Shader 等待归还预留。帧末已余 2171636 B，两路仍停在 23。主路先撤回的对照中，离屏在同帧接受 12。 |

已核对并补充五个生产文件的批次、页增长、准入及收尾状态注释。任务 6.3 保持待签收。[问题单与再验条件](../../../../build/d13-t01/final/review-signed.md#问题与整改) · [B 夹具](../../../../build/d13-t01/b-recheck-3/Boundary.cpp) · [对照结果](../../../../build/d13-t01/b-recheck-3/boundary.log)

<a id="a-correction-4"></a>
## A 第四轮整改

| 编号 | 修正与原生结果 |
|---|---|
| CR-003 | 冷分配实际回收到安全槽的绘制字节后，本 View 后续新建几何页仅取当前区间所需的容量。零起始余量的 B 标样中，顶点页实际分配 192 B，冷 OPAQUE 与对端在切换首帧共同从 41 到 42，帧末余量 20 B。192 B 起始余量的对照、4088 B 混合批次换形、冷纹理字节及条目边界和对端恢复均通过。 |
| CR-006 | 离屏收尾消耗当前待办计划。先收尾因驻留被拒、主路随后因 `ShaderPending` 释放预留时，离屏在本帧重新规划并收尾一次。B 标样中主路保留 23，离屏用 24 确认透明角色。主路先收尾的对照中，主路保留 11，离屏取得 12。两种顺序均消耗同帧的 1 个准备名额，实际创建 1 个原生 Pipeline。 |

Windows x64 MSVC、SDK `10.0.26100.0` 的 Release 和 Debug 均构建并通过 `--hidden --poll-limit=3`。两配置重链 B 原始 `Boundary.cpp` 与 `Transitions.cpp`，并回放预留用完、容量足够时成功先收尾、冷资源准入及最初规划遭拒后的重试。已成功先收尾的离屏在两配置中均只收尾一次。容量压力由夹具模拟其它持有者的设备逻辑占用，实际几何分配、原生 Pipeline 创建、图和提交均在 Intel OpenGL 4.6.0 驱动 32.0.101.6129 上执行。其它已验收角色沿用 B 第三轮的匹配证据。OpenSpec 1.13.2 严格校验通过。 [Release 构建](../../../../build/d13-t01/a-correction-4/build-Release.log) · [Debug 构建](../../../../build/d13-t01/a-correction-4/build-Debug.log) · [Release 检查](../../../../build/d13-t01/a-correction-4/run-Release.log) · [Debug 检查](../../../../build/d13-t01/a-correction-4/run-Debug.log) · [原生计数与票据](../../../../build/d13-t01/a-correction-4/native-trace.log)

Debug 的既有首次规划重试夹具两次达到 15 秒预热上限，匹配第三轮交接清单的 Debug 可执行文件也在同一阶段超时。将该夹具的预热上限设为 60 秒后，本轮验证通过，测量帧沿用 1 个原生准备名额，主路保持 531，离屏从 531 到 532。 [首次预热](../../../../build/d13-t01/a-correction-4/residency-retry-Debug-warm-timeout.log) · [第三轮产物对照](../../../../build/d13-t01/a-correction-4/residency-retry-Debug-prior-build.log) · [延长预热的确认](../../../../build/d13-t01/a-correction-4/residency-retry-Debug-warmup60.log)

CR-001、CR-002、CR-004、CR-005 保留 B 关闭记录，CR-003 与 CR-006 已由 A 自检，任务 6.3 待 B 独立复核。 [本轮输入与产物](../../../../build/d13-t01/a-correction-4/inputs.json) · [问题单](../../../../build/d13-t01/final/review-signed.md)

<a id="b-recheck-4"></a>
## B 第四轮整改复核

核对第四轮清单后，B 独立运行 Release 的原始边界用例、批次切换、准入正反对照、冷驻留及首次规划重试，全部通过。CR-006 已关闭：先收尾失败后，主路保留 23，离屏以 24 确认透明角色，当帧仍只创建 1 个原生 Pipeline；提前成功的离屏路只收尾一次。Debug 原 15 秒预热超时已记录，B 复跑 60 秒预热夹具后，主路保留 578，离屏取得 579。[B 原生结果](../../../../build/d13-t01/b-recheck-4/Boundary.log) · [成功收尾对照](../../../../build/d13-t01/b-recheck-4/AdmissionControls.log) · [Debug 回放](../../../../build/d13-t01/b-recheck-4/retry-debug-warmup60.log)

仅 CR-003 [P1] 保持打开。相同的 4316 B 可用总量与相同的冷 OPAQUE 输入下，180 B 初始余量加 4136 B 旧缓存时，顶点页取 192 B，两路共同提交；200 B 初始余量加 4116 B 旧缓存时，顶点页取 200 B，最后 20 B 的间接命令只剩 12 B 可用，主路停在 17、离屏取得 18。相关代码与接口注释已核对，任务 6.3 保持待签收。[问题单与再验条件](../../../../build/d13-t01/final/review-signed.md#问题与整改) · [同预算夹具](../../../../build/d13-t01/b-recheck-4/PageBudget.cpp) · [页容量和票据](../../../../build/d13-t01/b-recheck-4/page-budget.log)

<a id="a-correction-5"></a>
## A 第五轮整改

CR-003 的几何页最低申请仍按当前区间准入。页的可选增长只使用扣除对端预留、本 View 剩余工作集额度和两种固定表页余量之后可用的字节。安全槽继续在最低需求受限时归还缓存。增长容量按当前预算计算，两种回收时序使用同一规则。

| 原生对照 | 实际结果 |
|---|---|
| B 原样等容量对照 | 180 B 和 200 B 的起始余量下总容量同为 4316 B，两路各在切换首帧共同取得票据 9 和 18。两次实际新页均为 192 B，冷 OPAQUE 有匹配的正常颜色回执，最终余量均为 0 B。 |
| 常规增长和接近基准页大小的容量边界 | 余量宽裕时顶点页为 4 MiB。初始余量为 4194320 B、已能容纳一个 4 MiB 页时，实际页仅取区间所需的 4194288 B，两路仍在首帧共同提交。 |
| 已验收的容量保护和恢复 | 零起始余量用例仍取 192 B，切换首帧两路共同提交，帧末余 20 B。混合批次和成功换路回放通过。保护对端预留后，128 B 余额可容纳两个 64 B 真实区间，第三个被拒，共用白图按一份计量。 |

Windows x64 MSVC、SDK `10.0.26100.0` 的 Release 和 Debug 构建及 `--hidden --poll-limit=3` 均通过。两配置重链 B 原始 `PageBudget.cpp`、`Boundary.cpp` 和 `Transitions.cpp`，验证正常页增长、等容量切换、预留保护和首轮规划失败后的恢复。Debug 的既有 Shader 等待回归沿用上一轮已验证的 60 秒预热窗口。容量压力来自夹具的设备逻辑账目，页创建及帧提交走 Intel OpenGL 4.6.0 / 32.0.101.6129。其它已验收角色沿用 B 记录。本轮 OpenSpec 1.13.2 严格校验通过。 [Release 构建](../../../../build/d13-t01/a-correction-5/build-Release.log) · [Debug 构建](../../../../build/d13-t01/a-correction-5/build-Debug.log) · [Release 检查](../../../../build/d13-t01/a-correction-5/run-Release.log) · [Debug 检查](../../../../build/d13-t01/a-correction-5/run-Debug.log) · [容量及票据核对](../../../../build/d13-t01/a-correction-5/native-budget.log)

CR-003 已由 A 自检，其余五项保留 B 关闭记录。任务 6.3 待 B 独立复核。 [本轮输入与产物](../../../../build/d13-t01/a-correction-5/inputs.json) · [问题单](../../../../build/d13-t01/final/review-signed.md)

<a id="b-recheck-5"></a>
## B 第五轮复核与最终签收

**D13-T01 的 B 审查通过。** CR-003 在本轮关闭，其余五项保持关闭。签收范围为基准 `f737e66d50b0bdcdf0f19cdaf8eab6cf7d0a3fee` 加 B 最终工作区、A 第五轮产物及对应证据。A 建议 X 档，本轮由维护者指定的独立 Codex B 会话完成；实际档位、模型子型号和推理级别未获确认。[B 签收清单](../../../../build/d13-t01/b-recheck-5/signed-inputs.json) · [当前问题单](../../../../build/d13-t01/final/review-signed.md#本轮验收与留存)

| 编号 | 签收依据 |
|---|---|
| CR-001、002 | 局部中心深度差在大世界平移前后保持透明合成次序。纯 BLEND 的正常颜色回执与加入 MASK 后的独立阴影诊断票据匹配。见前述第二、三轮复核记录。 |
| CR-003 | 最低区间与可选页增长分别计量。总量同为 4316 B，两种起始余量均只新增 192 B 顶点页。Debug 与 Release 都在切换首帧共同接受 9 和 18，余量为零。充足余量下保持 4 MiB 常规页，临界余量下按实际区间分配。[Release](../../../../build/d13-t01/b-recheck-5/PageBudget-Release.log) · [Debug](../../../../build/d13-t01/b-recheck-5/PageBudget-Debug.log) · [增长对照](../../../../build/d13-t01/b-recheck-5/GrowthControls-Release.log) |
| CR-004、005、006 | 双 View 保护已准入的预留。主路成功切换或等待后释放容量时，离屏沿用冻结输入及本帧原生预算重试；已成功先收尾的计划只消费一次。[批次与切换](../../../../build/d13-t01/b-recheck-5/Transitions-Release.log) · [先收尾与恢复](../../../../build/d13-t01/b-recheck-5/Boundary-Release.log) · [冷资源](../../../../build/d13-t01/b-recheck-5/ColdResidency-Release.log) |

B 核对 A 的 35 个工作区输入、Debug/Release 各 143 个产物及 71 个回放文件，在 Intel OpenGL 4.6.0 / 32.0.101.6129 独立执行上述六次回放。容量压力来自夹具的逻辑占用，实际页容量和提交票据取自正式路径。其余原生组合及编辑器检查按历轮记录复用，结论限于本包的 Windows x64 单样本配置。Draw、GPU 驻留、Shader、组图及 View 接受记录的注释已复核；末轮仅补充 `StaticGpu.hpp/.cpp` 的页尺寸合同。任务 7.1 的最终 verify 和 7.2 的同步、归档由 A 负责。[A 第五轮证据](#a-correction-5)

<a id="final-verification"></a>
## A 最终验证

2026-11-29，按 B 签收清单核对 400 个路径的 SHA-256。其中源码与文档 36 项，Debug 和 Release 产物各 143 项，A、B 的回放证据分别 71 项和 6 项，另有 A 的交接清单。`StaticGpu.cpp` 和 `StaticGpu.hpp` 各去掉 B 补写的一行注释后，字节摘要与 A 第五轮源码一致。签收源码、问题单、当时任务清单及重编译前的四个二进制按原字节留存。 [B 签收输入](../../../../build/d13-t01/b-recheck-5/signed-inputs.json) · [输入核对及原件留存](../../../../build/d13-t01/final/signed-input-audit.json)

使用签收源码重建 Windows x64 Debug 和 Release 的 `Physara` 目标。两配置共 238 份产品 Shader 包和生成 ABI 文件与签收摘要一致。正式可执行文件及 `PhysaraRenderer.lib` 重新链接后登记各自摘要。两配置的 `--hidden --poll-limit=3` 及等容量、零余量与离屏恢复回放均通过。等容量的两组输入均分配 192 B 顶点页，两路各以 9、18 确认冷 OPAQUE 的首帧提交。 [Release 构建](../../../../build/d13-t01/final/build-Release.log) · [Debug 构建](../../../../build/d13-t01/final/build-Debug.log) · [签收源码与产物清单](../../../../build/d13-t01/final/verification-manifest.json) · [Release 回放](../../../../build/d13-t01/final/run-Release.log) · [Debug 回放](../../../../build/d13-t01/final/run-Debug.log)

| 规格与场景 | 实现和证据 |
|---|---|
| [静态 Forward](specs/static-forward-rendering/spec.md) · 3 条需求，10 个场景 | 冻结有效材质后按 Primitive 视深及稳定身份排序，沿相邻兼容批次保留逐项命令。原生重放中三路 HDR `(0.125, 0.25, 0.5)`、目的 alpha、D32 与六条命令一致，相机反向后按新顺序提交。Direct、IBL 和阴影贡献随实际接受结果确认。常规页、临界页、共享上传及容量恢复由本轮对照覆盖。 [Draw 实现](../../../../Engine/Renderer/Draw/StaticDraw.cpp) · [三路径顺序](../../../../build/d13-t01/final/contract-order-Release.log) · [受光结果](../../../../build/d13-t01/final/contract-lighting-Release.log) · [几何页对照](../../../../build/d13-t01/final/GrowthControls-Release.log) |
| [静态表面求值](specs/static-surface-evaluation/spec.md) · 2 条需求，3 个场景 | 遮罩覆盖共享 cutoff。BLEND 按纹理、顶点与因子得到线性覆盖，双面使用同一表面坐标框架并在颜色输出前预乘。低覆盖、镜像实例、MASK 孔和遮挡用现有排序、受光与天空标样交叉验证。 [覆盖函数](../../../../Shaders/Material/StaticCoverage.glsl) · [颜色入口](../../../../Shaders/Passes/Forward/Color.glsl) · [顺序和叠色](../../../../build/d13-t01/final/contract-order-Release.log) · [覆盖与 D32](../../../../build/d13-t01/final/contract-sky-Release.log) |
| [核心 GBuffer](specs/core-gbuffer/spec.md) · 1 条需求，3 个场景 | 核心与辅助表面保留实际不透明遮挡，BLEND 在天空后加载 HDR 并读取配对 D32。三路径回放核对远平面、背景、MASK 孔和后段叠色，复用 B 对独立阴影诊断及正常颜色票据的复核。 [组图入口](../../../../Engine/Renderer/Paths/Forward.cpp) · [覆盖与 D32](../../../../build/d13-t01/final/contract-sky-Release.log) · [B 签收](#b-recheck-5) |
| [编辑域](specs/editor-domain-edits/spec.md) · 2 条需求，10 个场景 | Inspector 依据兼容材质开放覆盖编辑，随匹配票据显示实际参与、跳过或缺席。重新验证 glTF 源实例覆盖、撤销重做、恢复继承及 v1 场景存取。固定源、环境请求、失败候选和诊断显示沿用既有签收对照。 [Inspector](../../../../Editor/Panels/PhysicalInspector.cpp) · [接受记录](../../../../Engine/Renderer/View.cpp) · [场景重开](../../../../build/d13-t01/final/contract-editor-Release.log) · [前置对照](../../../../Docs/Developments/D12-D13-Materials.md#d12-t06) |
| [View 准备](specs/view-preparation/spec.md) · 1 条需求，7 个场景 | 同代完成不透明颜色和透明后段。回放锁定仅 BLEND 成为受光需求、取消后归还私有输入、双 View 等待与恢复、已准入预留，以及先收尾被拒后按同帧预算再准备。 [Runtime 交付](../../../../Runtime/Frame.cpp) · [取消及恢复](../../../../build/d13-t01/final/contract-peer-Release.log) · [收尾对照](../../../../build/d13-t01/final/Boundary-Release.log) · [成功切路](../../../../build/d13-t01/final/Transitions-Release.log) |

五项能力的 9 条需求及 33 个场景均有代码和本轮实测或可追溯的签收证据。设计中的排序、共享色附件、覆盖求值和独立接受票据已核对。OpenSpec 1.13.2 严格校验通过。新增回放限于 Windows x64、Intel OpenGL 4.6.0 驱动 32.0.101.6129 的单样本配置，容量压力由夹具模拟。未变角色的冷热准入及热重载沿用已签收的历史记录。 [设计](design.md) · [变更严格校验](../../../../build/d13-t01/final/openspec-change-validation.json) · [B 复核](#b-recheck-5)

<a id="archive-closeout"></a>
## 规格同步与归档

- `core-gbuffer`、`editor-domain-edits`、`static-forward-rendering`、`static-surface-evaluation` 和 `view-preparation` 已同步到主规格，新增 3 条需求、更新 6 条需求。签收增量所列 33 个场景均逐条比对，既有适用场景保留。45 份主规格通过严格校验。 [合并清单](../../../../build/d13-t01/final/spec-merge-apply.json) · [合并后逐条核对](../../../../build/d13-t01/final/spec-merge-check.json) · [主规格校验](../../../../build/d13-t01/final/openspec-spec-validation.json)
- 2026-11-29 以 `spec-driven` 归档 `add-sorted-alpha-blend`。B 签收问题单和当时工作区按原字节留存，另有按归档位置重接链接的阅读版。A 建议 X 档（GPT-6.2 Astra `xhigh`），B 由维护者指定的独立 Codex 会话完成，实际档位、模型子型号和推理级别待确认。 [归档回执](../../../../build/d13-t01/final/openspec-archive.json) · [B 签收问题单](../../../../build/d13-t01/final/review-signed.md) · [签收原文](../../../../build/d13-t01/final/signed-source/Docs/CodeReview.md)
- 开发计划已登记 D13-T01 完成，当前工作包推进到 D13-T02「建立天空与折射背景 mip」，前置已满足。 [当前阶段](../../../../Docs/Developments/Developments.md#current-stage) · [D13-T02](../../../../Docs/Developments/D12-D13-Materials.md#d13-t02)
- 归档后 45 份主规格再次通过严格校验，活动变更列表为空。核对归档及签收链接后，当前问题单按模板重置，17 项任务均已完成。 [归档后校验](../../../../build/d13-t01/final/openspec-post-archive-validation.json) · [活动列表](../../../../build/d13-t01/final/openspec-post-archive-list.json) · [问题单重置](../../../../build/d13-t01/final/review-reset.json)
