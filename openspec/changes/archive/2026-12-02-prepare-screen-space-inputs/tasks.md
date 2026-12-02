# Tasks

## 1. A 实施完整不透明表面

- [x] 1.1 从 [D14-T01](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d14-t01) 登记当前实施 change。扩展两阶段不透明入口的 typed 需求和输出，表达当前 View 来源、匹配 D32、实际法线/粗糙度/覆盖表示、可选资格及层级前缀。用既有图编译检查核对消费者读最后表面写版本，Deferred 有辅助写入时依赖该写入，Forward 的附加独立 GBuffer 和折射后代表性 D32 仍各自可读。核对无新增需求时的原有组图。 [路径合同](../../../../Docs/Architecture.md#paths) · [表面规格](specs/screen-space-surface-inputs/spec.md)
- [x] 1.2 沿现有前向冻结 Draw 增加紧凑 prepass 和等深颜色组合。共享实例材质、剔除、MASK、切线框架和一次感知粗糙度过滤，Deferred 复用 G1/G3/D32。以同一混合夹具读取核心、扩展、Unlit、MASK 孔与截止点、跨批次等深和真正有覆盖的远面。比较各自普通与前置组合的 D32、有效覆盖及胜出颜色，比较同一胜出者的三路字段。池复用一次后核对空白和留边。保留一处折射与 BLEND 前后深度的对照，证明共同表面仍取上游。样点可区分错序、旧 GBuffer 和合成 D32 时停止。 [表面设计](design.md) · [三路标样](../../../../Docs/Performance/ThreePathReference.md#quality)
- [x] 1.3 将覆盖、DeferredEligible 和 SSR 基底资格分开读取，按有效片元的波瓣及当前请求写入资格，沿同一生成 ABI 解读 G3。用 1.2 夹具的扩展覆盖样点检查不合格前景清除后方资格，增加可区分活动/退回等轴的各向异性纹素及清漆与基底不同法线的样点。核对 Unlit 仍覆盖、有效基底正确获资格、位 3 不改变现有 Deferred 照明。资格未被请求时沿实际角色核对专属采样和准备已裁剪。 [GBuffer 增量](specs/core-gbuffer/spec.md)
- [x] 1.4 将新表面及其配套角色纳入现有生成、产品包、反射和原生准备。按可达变体检查片元输出数值类型、attachment 格式、每个活动槽和顶点布局。新增图角色在各自小节接入并通过同口径检查。原生读回证据与 1.2、1.3 共用同一包身份，避免重复运行相同材质矩阵。 [图形合同](../../../../.agents/skills/physara-graphics/SKILL.md) · [Shader 代际](../../../specs/shader-generation-reload/spec.md)

## 2. A 实施重建与深度层级

- [x] 2.1 从现有 Deferred 重建抽取像素中心到当前采样 clip 的共享函数，交付有限可重建状态和米制 view-space 位置。沿当前相对坐标精度和 Deferred 误差与背景处理。以带非对称留边及不同显示尺寸的已知平面，用实际光栅矩阵和独立几何交点验证有限/无限透视、正交零深度、偏移采样及不可重建状态。采样偏移用夹具表达，不增加运行时设置。与 1.2 的正交原生样点复用，验证新旧 Deferred 受光在同口径内保持匹配。 [重建规格](specs/screen-space-surface-inputs/spec.md#requirement-reconstruct-position-in-the-current-raster-camera)
- [x] 2.2 实现 R32F 基础级和逐级代表性 reduction，沿准确的图版本和 mip 范围准备单级采样与附件。核对源矩形原点、空白哨兵、覆盖零深度和 odd tail。以一个双轴奇数、一个单轴为 1 的尺寸，按独立手算小表读回边界、混合遮挡及空白样点，加一项邻近越界级诊断。对照原生实际 SRV 相对 base level 与当前目标尺寸，确认无 feedback、未初始化访问或相邻 mip 误读。所有已选择范围和原生样点匹配后停止。 [层级规格](specs/screen-space-surface-inputs/spec.md#requirement-build-a-representative-reverse-depth-hierarchy-for-declared-readers)
- [x] 2.3 按当前图实际用途登记 R32F 2D、源 D32、附件字节和图空间。沿现有池统计核对只申请选定前缀，空需求裁掉专属 Pass、附件和上传，Deferred 复用附件没有重复计费。以 2.2 的原生图和 3.2 的组合压力覆盖支持用途及增量预算。记录逻辑字节、真实槽及在途范围，独立效果成本留在 D14-T05。 [资源与用途](../../../../Docs/Architecture.md#graph)

## 3. A 接通类型化预览与 View 退路

- [x] 3.1 在现有 Surface Preview 增加三路径共同 Normal/Roughness 与选择 mip 的层级色，保留原 Depth 和 Deferred 专属通道。沿同一有效矩形、图 SRV、图例及会话选择绑定本帧。用 1.2、2.2 的标样采集当前路径、mip、尺寸、零深度与背景色，核对奇数尾边回映射、路径切换及尺寸缩小后越界占位。用带资格标记的同路由样点验证 G3 预览仍能正确按类着色。 [预览规格](specs/editor-viewport-output/spec.md)
- [x] 3.2 在准备和正式组图接入预览专属方案的就绪和退回，按实际 UI 消费及 View 组合重新核对格式、Shader、上传和图池限额。用双 View 的定向回放覆盖带预览及撤掉预览均被合图准入拒绝、拆分后主路预览恢复。再用容量只够普通主色或只够离屏的见证确认当前占位、选中路新票据和未交付路的旧票据。核对预览独占附件与上传的真实消失、共享工作正常交付和容量恢复后的当前输出。关闭或裁剪用同一回放检查，保留在途预览经历一次尺寸变化以核对按完成票据退休。 [View 规格](specs/view-preparation/spec.md) · [合图重试入口](../../../../Runtime/Frame.cpp)
- [x] 3.3 复用 SourceReload 边界验证一个新增且实际消费的预览或层级角色。针对不兼容接口候选，核对诊断、兼容代可用期间的原有效生产及合法候选就绪后的匹配预览。若入口不能继续提供预览，普通颜色仍取得匹配正常回执，当前预览给出原因。记录 Shader 代、真正消费的图、旧或新票据及恢复。可复用 3.2 的普通帧和恢复样点。 [产品包合同](../../../specs/shader-generation-reload/spec.md)

## 4. A 集成检查与交接

- [x] 4.1 用正式 Windows x64/MSVC Debug 和 Release 构建与隐藏启动验证普通入口。用真实 OpenGL 单样本匹配冻结场景、实际选择的路径、相机、曝光、渲染范围与 Shader 代，核对三路颜色、完整表面、层级及透明前后深度的配对。复用各节同输入的读回，受影响标样按独立参考及记录的 HDR/法线/粗糙度量化和位置误差界判定。D11 夹具仅在确实仍可用且输入匹配时复用，必要时按已登记标样缩小重建本地夹具。身份和集成合同有证据且限制均已记录时停止。 [构建与启动](../../../../Docs/Build.md) · [行为验证](../../../../Docs/Architecture.md#tests)
- [x] 4.2 A 将临时源码、脚本、夹具及回放数据归入 `build/d14-t01/`，在本 change 登记命令、结果、覆盖、复用和未验证范围，并记录待审工作区、产品包及回放输入身份。依据实际风险在 [当前问题单](../../../../build/d14-t01/final-verify/review-signed.md) 写 B 的 X/Y/Z 档位建议、对应模型及要核验的表面、原生 mip 或双 View 准入合同，交维护者调度。只在实施和本地验收满足后确认交接。 [审查分级](../../../../Docs/Developments/AgentModels.md#review-tier) · [验证停止条件](../../../../.agents/skills/physara-verification/SKILL.md)

## 5. 独立审查与签收

- [x] 5.1 B 在独立会话核对交付版本、规格、直接消费者和相称的原生证据，审核实现并补齐本轮涉及的第一方文件注释。在当前问题单记录实际审查配置、CR 问题、影响、验证和需要重跑的证据。首审为 Y 档，CR-001 至 CR-007 待 A 整改。 [首审记录](../../../../build/d14-t01/final-verify/review-signed.md) · [项目交接规范](../../../../AGENTS.md#review-loop)
- [x] 5.2 A 根据同一问题单修正，复跑受整改影响的最小检查，登记整改及对应源码、Shader 产物和回放身份，交回 B。 [首轮整改](#a-correction-verification) · [CR-008 整改](#a-correction-2-verification) · [CR-009 整改](#a-correction-3-verification) · [CR-010 整改](#a-correction-4-verification)
- [x] 5.3 B 已按原 CR 复核整改与相邻消费者，并于 2026-12-02 签收最终源码及注释。CR-001 至 CR-010 全部关闭。 [B 签收记录](#b-final-review)

## 6. B 签收后由 A 完成验证与归档

- [x] 6.1 A 核对 B 签收清单和最终工作区、正式产物、Shader 包、夹具及证据，完成 OpenSpec verify 和原生复验。屏幕读者依赖完整表面，配对范围与限制对应最终交付。 [最终验证](#final-verification)
- [x] 6.2 留存 A 的审查建议、B 的实际配置及签收记录，完成规格同步、严格校验和归档。核对归档链接并更新开发计划及问题单。 [规格同步与归档](#archive-closeout)

<a id="a-local-verification"></a>
## A 本地实现与检查

基准为 `v2.0@bda031239908463253a7337842e4423b9f12a7dc`。正式 Windows x64/MSVC Debug、Release 构建各输出 135 份产品 Shader 包，两个 `Physara.exe --hidden --poll-limit=3` 退出 0，修复后的 Debug 同参数额外复跑三次均退出 0。早期 Debug 在原生纹理上传处发生栈溢出，调用栈和原失败记录已留存。Runtime 改为只沿运行调用链传递启动诊断，保持原编译和链接配置。 [Debug 构建](../../../../build/d14-t01/product-Debug-verified.log) · [Release 构建](../../../../build/d14-t01/product-Release-verified.log) · [原始调用栈](../../../../build/d14-t01/debug-stack.log)

原生回放使用 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0、驱动 32.0.101.6129、单样本。夹具从 D13-T06 原生测试复用静态混合场景和帧驱动，在 `build/d14-t01/` 添加同帧图出口、各向异性/清漆、正交窄边、采样偏移和真实预览面板的定向见证。构建入口为 `CompileReplay.ps1 -Config Debug|Release`，执行对应的 `Replay-<Config>.exe <case>` 并设置 `PHYSARA_D13_CONFIG` 为同一配置。重建用例另设 `PHYSARA_D14_POSITION=1`，加载专用读回包并沿用正式图与投影输入。 [夹具生成](../../../../build/d14-t01/PrepareReplay.py) · [定向判据](../../../../build/d14-t01/ScreenProof.inc)

| 合同 | A 实际结果 |
|---|---|
| 完整表面、路由与合成 | 两个配置的三条路径以 `(26,0,683,427)` 有效矩形交付共同表面。开启前置输入前后的 D32、HDR 对各自路径逐像素一致。Unlit 有覆盖且无 SSR 资格，各向异性强度图的两个样点分别排除和启用资格，清漆保留基底字段。Deferred 的 G3 值 4 与 12 的路由预览均为紫色。独立 GBuffer 及含折射、MASK 和 BLEND 的共享后段回放通过。 [三路径](../../../../build/d14-t01/screen-Release.log) · [Debug](../../../../build/d14-t01/screen-Debug.log) · [独立需求](../../../../build/d14-t01/demand-Release.log) · [透明合成](../../../../build/d14-t01/screen-mix-Release.log) |
| 重建与层级 | 有限透视、无限远透视在 `(+0.75,-0.375)` 像素采样偏移下均重建到相机视深 5 m，横纵坐标符合独立平面交点的 0.001 m 容差。正交对照保留有限远面，透视无限远的 raw zero 不能给出有限位置。各级原生读回符合覆盖与代表值判据，独立离屏 `1×5 → 1×2 → 1×1` 保留末行的实际零深度。 [重建读回](../../../../build/d14-t01/screen-position-Release.log) · [窄边](../../../../build/d14-t01/screen-narrow-Release.log) |
| 真实预览与在途引用 | 正常接受的主 View 有配对层级图，与关闭预览时的 HDR、D32 相同。上一预览票据仍有图池在途占用时缩小栅格，越界请求交付占位，切换 Forward+ 后法线预览来自新矩形。旧引用仍可读，隐藏后撤掉本轮专属前置工作。 [预览与切换](../../../../build/d14-t01/screen-preview-Release.log) · [Debug](../../../../build/d14-t01/screen-preview-Debug.log) |
| 双 View 与 Shader 换代 | 双 View 带预览及撤预览的图瞬态分别为 67,105,264 与 61,809,916 字节，均超测试容量。拆分后的主 View 图以 13,935,048 字节重新得到预览，离屏旧票据仍可读，恢复容量后两路继续交付。另在实际上传压力下分别交付主路、离屏及恢复。SourceReload 拒绝缺少活动深度读取的候选，旧代预览继续提交，合法代 2 用新程序交付可辨预览且旧票据仍可原生读取。 [图池重试](../../../../build/d14-t01/screen-pool-Release.log) · [主路等待](../../../../build/d14-t01/upload-main-Release.log) · [离屏等待](../../../../build/d14-t01/upload-peer-Release.log) · [Shader 换代](../../../../build/d14-t01/screen-hot-Release.log) |
| 单 View 预览退路 | 12,582,912 字节的池拒绝 13,935,048 字节的预览图，随后接受 8,639,700 字节的普通图。以合法的最小渲染比例复验，票据 19 重新交付当前预览，先前普通输出仍可读。 [单 View 预算](../../../../build/d14-t01/screen-budget-Release.log) |

物理效果输出、历史以及效果成本属于后续 D14 工作包。当前证据覆盖上述 Intel/OpenGL 设备的单样本路径、登记的图预算与色深标样。Shader 换代、阶梯容量和重建探针在 Release 运行，Debug 运行正式启动、完整表面、窄边及预览切换。 [本轮输入与复跑清单](../../../../build/d14-t01/handoff.json)

A 建议 B 采用 Y 档，当前映射为 GPT-6.2 Astra、`high`。首审重点为配对表面与真实光栅胜出者、G3 与预览角色的原生接口、每级依赖，以及两路重试中真正提交的票据和存储退路。实际审查配置由 B 按维护者调度登记。 [当前问题单](../../../../build/d14-t01/final-verify/review-signed.md) · [审查分级](../../../../Docs/Developments/AgentModels.md#review-tier)

<a id="a-correction-verification"></a>
## A 首轮整改与复核交接

整改基准为 `v2.0@bda031239908463253a7337842e4423b9f12a7dc`，含 B 首审注释。用 `cmake --build build --config Debug|Release --target Physara` 重建正式程序，两配置各有 135 份正式 Shader 包。正式程序 `--hidden --poll-limit=3` 在 Debug 连续三次及 Release 一次退出 0。整改集成时 Debug 曾在原生纹理上传处栈溢出。Runtime 将错误正文的复制集中到失败入口，同一候选共用一份确定的预览原因，随后复跑相同启动命令。 [Debug 构建](../../../../build/d14-t01/a-fix-1/product-Debug-verified.log) · [Release 构建](../../../../build/d14-t01/a-fix-1/product-Release-verified.log) · [启动退出码](../../../../build/d14-t01/a-fix-1/startup-results.json) · [原失败调用栈](../../../../build/d14-t01/a-fix-1/debug-stack-expanded.log)

在仓库根目录以 `PrepareReview.py` 生成定向夹具及替换包，运行 `CompileReplay.ps1 -Config Debug|Release` 和同配置的 `RunReview.ps1`。回放从原已登记夹具复用场景与原生读回入口，链接本次正式库和包。临界上传额度由夹具在真实设备预检就绪时限制 32 字节写入笔数。预览声明、标签额度与 arena 分配失败在对应测试副本中触发。原生结果覆盖 Intel RaptorLake-S Mobile Graphics / OpenGL 4.6.0 / 32.0.101.6129 的单样本路径。 [夹具生成](../../../../build/d14-t01/a-fix-1/PrepareReview.py) · [验证判据](../../../../build/d14-t01/a-fix-1/ReviewProof.inc) · [回放入口](../../../../build/d14-t01/a-fix-1/RunReview.ps1)

| 问题 | A 实际结果 |
|---|---|
| CR-001 | Debug 冷 Deferred 只有清漆扩展，回执匹配资格辅助包。Release 只替换该包，首张新代的 G1 和摘要随实际绘制变更，兼容前驱清零，下一张稳定帧连接新票据。混合场景验证三种辅助摘要并存，三路表面及 G3 预览同步复跑。 [Debug](../../../../build/d14-t01/a-fix-1/review-aux-Debug.log) · [Release](../../../../build/d14-t01/a-fix-1/review-aux-Release.log) · [三路径与混合配方](../../../../build/d14-t01/a-fix-1/screen-Release.log) |
| CR-002、CR-007 | 普通读者与预览交换 mip 2/1 和 0/2 时均只有一个 R32F 与一个基础级。四笔 32 字节额度交付预览，减至三笔后普通图在新票据交付原有 mip 0，读回值相同。普通读者在 mip 2 的 96 字节控制上传计入实际 View 统计。仅预览时 128 字节归入诊断。 [层级与上传](../../../../build/d14-t01/a-fix-1/review-hierarchy-Release.log) |
| CR-003、CR-004、CR-005 | 两配置通过冷 Forward 法线和首次 mip 0 请求。保持 mip 1 缩放时，首张新图从 `341×213` 换成 `276×172`，历史票据仍显示先前提交。定向拒绝预览声明后主路与离屏获同一新票据，UI 显示首因。限制标签几何后，普通提交的诊断中仍有完整票据和首因。 [Debug](../../../../build/d14-t01/a-fix-1/review-ui-Debug.log) · [Release](../../../../build/d14-t01/a-fix-1/review-ui-Release.log) |
| CR-006 | 在已有 16,384 字节 arena 内可组 12,800 字节普通图，定向拒绝 22,528 字节预览候选的实际扩容。两路普通 View 新提交、显示原因，随后两路接受新帧且主预览恢复。复跑图池压力用例，合图有无预览均超预算时，主路拆出后重新交付预览，离屏旧票据可读并在容量恢复后更新。 [arena 退路](../../../../build/d14-t01/a-fix-1/review-arena-Release.log) · [图池重试](../../../../build/d14-t01/a-fix-1/screen-pool-Release.log) |

本节为整改后的定向复跑，先前完整矩阵保留在本地实现节及初审输入。B 独立复核及最终验证仍由对应任务登记。 [当前问题单](../../../../build/d14-t01/final-verify/review-signed.md) · [本轮输入及证据清单](../../../../build/d14-t01/a-fix-1/handoff.json)

<a id="a-correction-2-verification"></a>
## A 第二轮整改与复核交接

B 首轮整改复核通过 CR-001 至 CR-007，并在同一基准上复现 CR-008。A 为 Forward 和 Forward+ 的必需紧凑前置记录实际批次的普通、资格或各向异性资格角色摘要。兼容前驱仍通过 View 的正常接受记录比较。 [复现](../../../../build/d14-t01/b-recheck-1/compact-history.log) · [当前问题单](../../../../build/d14-t01/final-verify/review-signed.md)

正式 `cmake --build build --config Debug|Release --target Physara` 和 `--hidden --poll-limit=3` 通过，Debug 启动连续三次退出 0。定向回放使用 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0、驱动 32.0.101.6129、单样本。在仓库根运行 `PrepareCompactReview.py`，再以相同配置运行 `CompileReplay.ps1` 和 `RunCompactReview.ps1`。必需路径复用 B 的资格替换包，预览路径以相同覆盖变化生成普通紧凑角色替换包。 [Debug 构建](../../../../build/d14-t01/a-fix-2/product-Debug.log) · [Release 构建](../../../../build/d14-t01/a-fix-2/product-Release.log) · [启动结果](../../../../build/d14-t01/a-fix-2/startup-results.json) · [回放入口](../../../../build/d14-t01/a-fix-2/RunCompactReview.ps1)

| 核对范围 | A 实际结果 |
|---|---|
| 必需紧凑前置单包换代 | Debug 冷 Forward 的摘要匹配实际资格包。Release 在 Forward 和 Forward+ 分别读取 D32，各有 43,690 个原有覆盖样点清除。第 2 代票据 20 的兼容前驱为 0，稳定票据 21 接续 20。其它生产摘要保持匹配。 [Debug](../../../../build/d14-t01/a-fix-2/compact-forward-Debug.log) · [Forward](../../../../build/d14-t01/a-fix-2/compact-forward-Release.log) · [Forward+](../../../../build/d14-t01/a-fix-2/compact-forward-plus-Release.log) |
| 兼容身份与可选读者 | 当普通计划使用基础紧凑角色，替换未参绘的资格包后 D32 逐样点相等，票据 20 接续 19。仅 UI 使用紧凑前置时，替换实际预览配方并验证新覆盖及预览票据，普通回执继续接续 19。 [未参绘角色](../../../../build/d14-t01/a-fix-2/compact-unused-Release.log) · [预览专属](../../../../build/d14-t01/a-fix-2/compact-preview-Release.log) |
| 同帧配方 | 三路径回放通过。Forward 与 Forward+ 均分别记录两种参绘的资格摘要，Deferred 的三种辅助摘要和 G3 路由回归通过。 [混合场景](../../../../build/d14-t01/a-fix-2/screen-Release.log) |

本次复跑覆盖 CR-008 影响的身份与预览边界。首轮已通过的其余检查沿前次记录。B 复核与最终验证待对应任务确认。 [复核输入及证据清单](../../../../build/d14-t01/a-fix-2/handoff.json)

<a id="a-correction-3-verification"></a>
## A 第三轮整改与复核交接

B 已复核通过 CR-001 至 CR-008。对 CR-009，前向诊断重画只用末版主 D32 的只读等深槽。普通 HDR、主深度和兼容前驱由普通计划发布。独立重画仅在当前参与覆盖的几何角色与配套包身份匹配时交付。该判定允许缺少覆盖配对时沿现有占位退路交付普通图。 [B 原生对照](../../../../build/d14-t01/b-recheck-2/preview-toggle.log) · [当前问题单](../../../../build/d14-t01/final-verify/review-signed.md)

正式 `cmake --build build --config Debug|Release --target Physara` 和 `--hidden --poll-limit=3` 通过，Debug 连续三次退出 0。定向回放从仓库根先用 `PreparePreviewReview.py` 生成夹具，再用相同配置的 `CompileReplay.ps1`、`RunPreviewReview.ps1` 运行。实际设备为 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0、32.0.101.6129，单样本。 [Debug 构建](../../../../build/d14-t01/a-fix-3/product-Debug.log) · [Release 构建](../../../../build/d14-t01/a-fix-3/product-Release.log) · [启动结果](../../../../build/d14-t01/a-fix-3/startup-results.json) · [回放入口](../../../../build/d14-t01/a-fix-3/RunPreviewReview.ps1)

| 核对范围 | A 实际结果 |
|---|---|
| 同代面板开关和恢复 | 两配置的正式包对照均逐像素一致。图编译计划确认普通颜色写主 D32，预览只读同一版本。Release 复用 B 的覆盖替换包，第 2 代票据 22 显示角色原因，票据 23 关闭面板后仍接续 22，主 D32 与 HDR RGB 变化像素均为 0。恢复配套包后票据 24 交付只读预览。 [Debug](../../../../build/d14-t01/a-fix-3/compact-preview-Debug.log) · [Release](../../../../build/d14-t01/a-fix-3/compact-preview-Release.log) |
| 必需前置与诊断显示换代 | Forward、Forward+ 的必需紧凑包换代各有 43,690 个实际 D32 样点失去覆盖。首个新票据前驱清零，下一帧接续新票据。SourceReload 拒绝缺少活动绑定的预览显示包，接受合法的半深度显示后预览像素随之变化，普通 HDR、D32 及兼容前驱继续匹配。 [Forward](../../../../build/d14-t01/a-fix-3/compact-forward-Release.log) · [Forward+](../../../../build/d14-t01/a-fix-3/compact-forward-plus-Release.log) · [SourceReload](../../../../build/d14-t01/a-fix-3/screen-hot-Release.log) |
| 邻接图合同 | 复跑普通与预览读者共享层级及临界上传、在途换尺寸和越界退路、双 View 图池拆分后恢复主视口预览。三项均通过。 [共享层级](../../../../build/d14-t01/a-fix-3/review-hierarchy-Release.log) · [真实预览](../../../../build/d14-t01/a-fix-3/screen-preview-Release.log) · [图池退路](../../../../build/d14-t01/a-fix-3/screen-pool-Release.log) |

先前矩阵和 B 结论沿前次记录。CR-009 待 B 复核，最终验证与归档按任务 6 组的接受条件推进。 [本轮待复核输入](../../../../build/d14-t01/a-fix-3/handoff.json)

<a id="a-correction-4-verification"></a>
## A 第四轮整改与复核交接

B 已通过 CR-009，保留第三轮 `Forward.hpp` 注释。CR-010 修正使设备会话只缓存已通过校验的配套包摘要。读取失败保留当前角色占位，仍有预览需求时同一角色的读包尝试至少间隔 250 毫秒。恢复可读且内容匹配时，当前 Shader 代即可取得新票据。 [B 复现与整改要求](../../../../build/d14-t01/final-verify/review-signed.md#cr-010-p2-首次读取配套包失败后恢复可读仍无法恢复预览) · [恢复规格](specs/editor-viewport-output/spec.md#scenario-recover-preview-coverage-after-an-installed-package-becomes-readable)

正式 `cmake --build build --config Debug|Release --target Physara --parallel 6` 通过，`--hidden --poll-limit=3` 在 Debug 运行三次、Release 运行一次，均退出 0。回放从仓库根运行 `python build/d14-t01/a-fix-4/PrepareCoverageRecovery.py`，再分别以 Debug、Release 运行 `CompileReplay.ps1` 和 `RunCoverageReview.ps1`。复用第三轮的读回夹具与 B 的角色替换包，复用候选结果注入入口触发真实候选准入及发布。文件锁仅作用于与正式包字节一致的独立副本。 [Debug 构建](../../../../build/d14-t01/a-fix-4/product-Debug.log) · [Release 构建](../../../../build/d14-t01/a-fix-4/product-Release.log) · [启动记录](../../../../build/d14-t01/a-fix-4/startup-results.json) · [回放入口](../../../../build/d14-t01/a-fix-4/RunCoverageReview.ps1)

| 核对范围 | A 实际结果 |
|---|---|
| 首次读取时可读 | Release 在第 2 代票据 20 交付只读法线预览，普通 HDR 与 D32 同无预览帧逐像素一致。 [可读对照](../../../../build/d14-t01/a-fix-4/compact-coverage-control-Release.log) |
| 首次读取失败后恢复 | 第 2 代关闭面板取得普通对照。锁定包时 Debug 票据 259 和 Release 票据 20 提交普通图并显示 `StaticForwardSurface` 配对原因。解除锁定后，无需换代或重新开关面板，分别于票据 268 和 37 交付与该普通图配对的只读法线预览。两个阶段的普通 HDR 与 D32 均同各自普通对照逐像素一致。 [Debug](../../../../build/d14-t01/a-fix-4/compact-coverage-recovery-Debug.log) · [Release](../../../../build/d14-t01/a-fix-4/compact-coverage-recovery-Release.log) |
| 真实覆盖不匹配 | 两配置正式包的面板开关对照通过。Release 的覆盖替换包继续显示角色占位，第 2 代票据 21/22 的普通 HDR 与 D32 变化像素均为 0。恢复配套包后票据 23 交付预览。 [Debug](../../../../build/d14-t01/a-fix-4/compact-preview-Debug.log) · [Release](../../../../build/d14-t01/a-fix-4/compact-preview-Release.log) |

本轮五项原生回放在 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0、驱动 32.0.101.6129 的单样本 Forward 上串行运行。其余渲染路径、层级与双 View 检查沿用 B 第三轮证据，最终取舍随 B 签收后的验证记录。 [本轮输入及证据](../../../../build/d14-t01/a-fix-4/handoff.json) · [严格校验](../../../../build/d14-t01/a-fix-4/openspec-validation.json)

<a id="b-final-review"></a>
## B 最终签收

2026-12-02，B 按 Y 档（`gpt-6.2-astra`，`high`）完成 D14-T01 的独立审查和四轮整改复核，确认 CR-001 至 CR-010 全部关闭。审查及注释覆盖三路径表面、深度层级、Shader 角色身份、图与上传准入、预览绘制及 UI 回执。基准为 `v2.0@bda031239908463253a7337842e4423b9f12a7dc`，对应 A 第四轮清单及 B 签收后的状态文件。 [签收输入](../../../../build/d14-t01/b-recheck-4/signed-inputs.json) · [逐项记录](../../../../build/d14-t01/final-verify/review-signed.md)

末轮独立运行五项 Intel OpenGL 4.6 单样本回放，均退出 0。锁定配套包时普通图继续提交，解锁后三维场景、面板选择和 Shader 代均保持原值；第 2 代只读预览在 Debug 票据 294、Release 票据 37 恢复。普通 HDR 与主 D32 逐像素一致。真实覆盖不匹配时普通前驱连续，角色占位及原包恢复均符合合同。其余覆盖复用前轮 B 的回放；正式构建及隐藏启动引用 A 第四轮记录。B 已签收，任务 6.1 与 6.2 由 A 完成。 [Debug 恢复](../../../../build/d14-t01/b-recheck-4/compact-coverage-recovery-Debug.log) · [Release 恢复](../../../../build/d14-t01/b-recheck-4/compact-coverage-recovery-Release.log) · [第四轮输入与证据](../../../../build/d14-t01/a-fix-4/handoff.json)

<a id="final-verification"></a>
## A 签收后最终验证

2026-12-02，对照 B 签收清单核对 `v2.0@bda031239908463253a7337842e4423b9f12a7dc`、空暂存区、实际文件集合及 A 第四轮 diff。67 份工作区文件、6 份直接合同、328 份产物（含 270 份正式 Shader 包）、27 份回放输入、33 份 A 证据、A 交接清单及 5 份 B 回放均匹配字节数和 SHA-256。签收时的三份状态文档差异由 B 清单登记。已按字节留存签收问题单及对应工作区。 [签收核对](../../../../build/d14-t01/final-verify/signed-intake.json) · [问题单原件](../../../../build/d14-t01/final-verify/signed-source/Docs/CodeReview.md)

复用已签收的 Windows x64/MSVC 正式构建，以两配置运行 `Physara.exe --hidden --poll-limit=3`。Debug 复跑 `screen`，Release 复跑 `screen-mix`、`screen-narrow`、`review-hierarchy`、`screen-pool`，两次启动和五项最终回放均退出 0。初次 `screen-mix` 的夹具只注入预览请求，实际 UI 没有读者，触发了深度预览断言。保留失败记录，临时夹具改为打开真实深度面板，仍以同版正式库、Shader 包及原判据复验。 [启动及原回放](../../../../build/d14-t01/final-verify/native-replay.json) · [混合场景复验](../../../../build/d14-t01/final-verify/native-mix-replay.json) · [证据摘要](../../../../build/d14-t01/final-verify/native-evidence.json)

| 规格 | 实现与验收依据 |
|---|---|
| `core-gbuffer` | 共同表面读取最末 `SurfaceAux` 写入后的 D32、G1 和 G3。三路使用一致的 MASK 与实际胜出顺序。Debug 复验 Unlit、各向异性及清漆，确认两种前向资格角色、三种辅助角色和 G3 位 3。Release 混合场景三路分别读取折射前 `0.527638`、折射后 `0.753769`，MASK 孔保留折射前值。 [表面组装](../../../../Engine/Renderer/Paths/Forward.cpp) · [基底求值](../../../../Shaders/Material/OpaqueSurfaceInputs.glsl) · [三路径](../../../../build/d14-t01/final-verify/screen-Debug.log) · [透明合成](../../../../build/d14-t01/final-verify/screen-mix-ui-Release.log) |
| `screen-space-surface-inputs` | Forward 与 Forward+ 的必需紧凑表面配对主 D32，Deferred 的读取依赖最后的辅助覆盖。三路在 `(26,0,683,427)` 验证覆盖与层级。`1×5 → 1×2 → 1×1` 保留尾端的真实 D32 零值。按原生标样复用有限透视、无限远透视及正交重建，确认当前矩形及像素中心、实际采样投影和独立的有效位置判断。 [代表性层级](../../../../Engine/Renderer/Paths/ScreenInputs.cpp) · [共享重建](../../../../Shaders/ScreenSpace/Reconstruction.glsl) · [窄边](../../../../build/d14-t01/final-verify/screen-narrow-Release.log) · [重建标样](../../../../build/d14-t01/screen-position-Release.log) |
| `editor-viewport-output` | 真实深度面板与 FXAA 的普通显示在票据 22 配对，深度读自透明前主 D32。B 在相同签收版本上确认同代读包恢复、覆盖不匹配占位及主 HDR/D32 隔离。缩放、mip 边界、附加声明失败的原因和在途引用寿命复用已登记的 A/B 回放。 [预览入口](../../../../Engine/Renderer/Paths/SurfacePreview.cpp) · [真实面板](../../../../build/d14-t01/final-verify/screen-mix-ui-Release.log) · [B 签收](#b-final-review) · [在途缩放与路径切换](../../../../build/d14-t01/a-fix-3/screen-preview-Release.log) |
| `view-preparation` | 同图普通与预览读者共享 R32F 前缀，四笔控制额度交付预览，三笔只交付普通前缀。普通 mip 2 的 96 字节记入 View，其后专属上传按实际存活工作计费。双 View 合图带预览、撤预览皆超池额度时，主路拆分重试后恢复预览，离屏保持旧票据并随后恢复。 [重试与发布](../../../../Runtime/Frame.cpp) · [层级与上传](../../../../build/d14-t01/final-verify/review-hierarchy-Release.log) · [双 View 退路](../../../../build/d14-t01/final-verify/screen-pool-Release.log) |

四份增量规格的 9 项需求、23 个场景及设计的 5 项决定，均有对应实现、图合同和本轮或历轮证据，无待处理的验收缺口。原生结果适用于 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0、32.0.101.6129 单样本静态场景及登记标样。B 第三轮一次探针异常退出的首因仍未确定，第四轮及最终复验采用串行回放。 [活动 change 严格校验](../../../../build/d14-t01/final-verify/openspec-pre-sync-validation.json)

<a id="archive-closeout"></a>
## 规格同步与归档

- A 建议审查 Y 档（GPT-6.2 Astra，`high`），B 按 Y 档独立执行并签收 CR-001 至 CR-010。完整问题单的签收原件与归档后可导航的阅读版均已留存。 [B 签收](#b-final-review) · [签收问题单原件](../../../../build/d14-t01/final-verify/signed-source/Docs/CodeReview.md) · [签收问题单阅读版](../../../../build/d14-t01/final-verify/review-signed.md)
- 新建 `screen-space-surface-inputs`，同步 `core-gbuffer`、`editor-viewport-output` 和 `view-preparation`。共新增 5 项需求，更新 4 项需求，新增 13 个场景。已有场景均保留，46 份主规格通过严格校验。 [共同屏幕输入](../../../specs/screen-space-surface-inputs/spec.md) · [合并核对](../../../../build/d14-t01/final-verify/spec-merge.json) · [主规格校验](../../../../build/d14-t01/final-verify/openspec-synced-specs-validation.json)
- OpenSpec 1.13.2 于 2026-12-02 完成归档，17 项任务闭环。D14-T01 已通过验收，D14-T02 的前置已满足。 [归档结果](../../../../build/d14-t01/final-verify/openspec-archive.json) · [当前阶段](../../../../Docs/Developments/Developments.md#current-stage) · [D14-T02](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d14-t02)
