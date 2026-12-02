# Tasks

## 1. 主 View 请求与场景文档

- [x] 1.1 在 View 引入类型化 AO 请求及整体验证，通过当前 Scene/View 的文档编辑入口冻结到每路准备快照。缺省关闭，校验半径、bias、强度、有效档位和身份。用一个合法非缺省更新及一个非法 radius/bias 组合检查实际入口和请求 revision，确认非法请求给出定位原因、原合法值仍有效，独立 View 保有自己的设置。 [请求合同](specs/view-preparation/spec.md#requirement-prepare-ambient-occlusion-only-for-a-live-opaque-lighting-consumer)
- [x] 1.2 在 v1 场景读写增加可省略的 AO 对象。沿现有 Scene/View 文档操作检查旧文档缺省、非默认请求在当前有效 AO 仍未确认时的保存与重开，以及带非法对象的完整拒绝。核对文件只编码请求、有效值由新正常帧确认、拒绝保留活动场景与 View、写入期间新编辑仍保有未保存状态。复用同一对象校验，选择一个能覆盖新字段的拒绝样本。 [文档规格](specs/scene-document-persistence/spec.md)

## 2. SAO 求值与过滤

- [x] 2.1 在共享屏幕 Pass 接入两种完整表面读法和每 View 一个有效层级前缀，生成 AO 求值及过滤所需的正式程序和 R16F 目标。以现有产品包、生成接口、反射和图用途核对两种布局的纹理类型、常量、附件、实际存活 mip 与 View 上传。用定向图声明及原生消费确认 RAW/WAR 无冲突，Deferred 实际读在最后 SurfaceAux 之后，前向普通需求使用配对主 D32。与 2.2、2.3 共用原生读回，关闭和共享条目在 3.2 核对。 [表面对接与图计划](design.md#1-由实际准备的-view-和不透明颜色读者决定-ao) · [构建与包入口](../../../../Docs/Build.md#构建)
- [x] 2.2 实现固定档位的米制 spiral 与范围检查。以同一组可控凹角及平面标样核对三档真实工作范围与样本上限，确认接触处可见性低于无遮挡平面。用距相机 2 m、4 m 的对照在远离画面边界的选定方向独立估算取样 footprint，透视约为 2∶1，等尺寸正交为 1∶1。覆盖非零源矩形、一次 render scale 变化及一组实际采样偏移。用同一标样内有已知间距与法线的样点区分超半径或 bias 拒绝后的中性，并比较一个未饱和遮挡点的强度响应。读取实际 AO 样点与图状态，确认粗层空白及基础像素的分工。 [米制采样规格](specs/screen-space-ambient-occlusion/spec.md#requirement-project-a-bounded-metric-sao-kernel-for-the-current-camera)
- [x] 2.3 实现深度和法线感知的过滤及低分辨率上采样。给同一标样加入薄前景、不同深度的背景、一个连续深度但法线相离的边界和有覆盖的有限远面。以奇数偏移矩形读原始和最终 AO，检查中心无遮挡样点与无相容权重的样点为 1、各断层对面的排除和尾边落点。让曾产生非单位可见性的前景在后续帧消失，查真实复用后新空白是否为 1。以一个单像素轴检查末格合法，优先复用 D14-T01 登记的窄幅或已知采样栅格。 [过滤规格](specs/screen-space-ambient-occlusion/spec.md#requirement-filter-visible-sao-without-mixing-unrelated-surfaces) · [前置标样](../2026-12-02-prepare-screen-space-inputs/tasks.md#final-verification)

## 3. 光照消费、提交状态及观察入口

- [x] 3.1 将最终 AO 接入实际 Forward、Forward+ 的有效不透明颜色角色及 Deferred 核心光照、等深扩展，验证原生绑定使用准确源矩形和同次 AO。用同一场景的核心与扩展接收面，取材质 AO 分别低于和高于屏幕可见性的两个样点。与 AO 关闭且材质可见性设为独立参考较小值的 HDR 对照，区分 `min`、相乘或漏乘。用相同 IBL 下有无带阴影的测试灯的 HDR 差分检查直接项，在受控自发光或 Unlit 样点检查独立贡献，闭合各自的曝光口径。核对透明绑定与背景样点，确认折射和 BLEND 自身使用单位屏幕可见性，后段可读取实际已遮蔽的背景。与 2.2、2.3 合用场景和采样记录。 [IBL 规格](specs/environment-lighting/spec.md)
- [x] 3.2 将 AO 专属能力、纹理、层级和上传纳入实际所选 View 计划。沿既有录制前准入重试准备单路中性方案。以主 View 与离屏 View 不同相机及档位的配对正常图定向触发一种真实 AO 容量拒绝，核对受影响路的中性 HDR、原因和票据、对端有效输出、重新计量及恢复。以同一场景关闭与零强度的正常帧对照 HDR 和主 D32，并在这两个状态及一个无 IBL 读者的模式核对 AO 专属角色、纹理、绑定和上传已裁掉。留一个仍读取层级的合法诊断或独立读者，确认共享前缀按其实际需求保留。 [存活与退路合同](specs/view-preparation/spec.md#requirement-prepare-ambient-occlusion-only-for-a-live-opaque-lighting-consumer)
- [x] 3.3 以实际采用的 AO 角色及参数加入每 View 的正常颜色接受、准备原因和生产兼容性。复用 3.2 的接受顺序和对端票据，观察待确认变化、实际生效、退到中性及恢复的各自前驱，确认未接受候选不推进。在现有 SourceReload 入口换一个实际 AO 角色，检查不兼容接口或未完整候选按原有有效代与诊断工作，合法内容替换成功接受后按本路真实生产结算。仅预览和持续中性状态下的参数变化继续保持兼容。检查实际产品身份和当前图角色，已有 Shader 机制覆盖的相同检查可复用。 [接受规格](specs/view-preparation/spec.md#requirement-confirm-ambient-occlusion-with-the-accepted-color-that-consumed-it) · [Shader 代规格](../../../specs/shader-generation-reload/spec.md)
- [x] 3.4 从现有 Renderer 面板编辑 AO 请求并标注实际状态。在真实主视口 UI 中选择 Screen AO，确认显示的是本轮光照读取的 AO、有效尺寸和票据，Deferred 的材质 AO 仍可单独辨认。固定相机、场景、普通有效 AO 配置和 Shader 代，开关或完全裁剪预览后对照普通 HDR/D32 与兼容前驱。验证实际无 AO 的一帧显示原因、不会由预览引入相关准备。复用 3.2 的退路确认面板能够区分最新请求、当前原因和最后接受的实际值。更新受影响的构建/运行入口说明并核对链接。 [视口规格](specs/editor-viewport-output/spec.md) · [预览前置验收](../2026-12-02-prepare-screen-space-inputs/tasks.md#final-verification)

## 4. A 本地集成验证与交接

- [x] 4.1 用正式 Windows x64/MSVC Debug 与 Release 构建并隐藏启动，使用真实 OpenGL 4.6 单样本消费 2.2 至 3.4 的输出。固定源和 Shader 包、相机/曝光、像素范围、环境和实际质量，在三路径对照同一组局部接触、薄物体、遮罩孔、Unlit/扩展遮挡、背景与透明前/合成后的 D32。登记同表面且避开不同等深胜出者的 AO/HDR 样点和误差口径。背景、无遮挡标样和无相容权重的可见性要求恰为 1，HDR 用工作格式量化和已有路径误差说明容差。打开和关闭分支的资源数量、实际档位及有效范围记录到此 change。相同输入的已核对读回直接复用，独立效果及组合性能测量留给 D14-T05。 [实施门槛](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d14-t02) · [验证范围](../../../../.agents/skills/physara-verification/SKILL.md)
- [x] 4.2 A 将开发检查、夹具、脚本和回放限定在 `build/d14-t02/`。记录实际命令、结果、未覆盖条件、基准 commit、工作区差异和新增文件，以及相关产品和回放输入身份。按实际风险在 [当前问题单](../../../../build/d14-t02/final-verify/review-signed.md) 填写建议 B 档位、模型映射及重点核验的采样边界、三路共享光照和容量退路，交维护者调度。实现与本地检查满足后才确认交接。 [审查分级](../../../../Docs/Developments/AgentModels.md#review-tier)

## 5. 独立审查、整改与复核

- [x] 5.1 B 在独立会话核对待审版本、规格、真实消费者及相关验证，通读本轮涉及的第一方文件并补齐职责、接口和流程注释。提交实际审查配置、注释覆盖、正式 CR 及可复现判据，登记需补跑的边界。 [审查合同](../../../../.agents/skills/physara-review/SKILL.md)
- [x] 5.2 A 按 CR 编号整改并自检，复用同一合同判据验证修正范围，保留 B 的注释并校对被改变的说明。仅完成 A 所属项。没有缺陷时记录无整改项及相应证据。
- [x] 5.3 B 独立复核修正、原生回归及最终注释并签收确定版本，登记实际签收输入及覆盖限制。仍有缺陷时保留 CR 及原因并继续循环。只有 B 确认代码和注释后的版本可进入 6。 [交接与签收](../../../../AGENTS.md#review-loop)

## 6. B 签收后的最终验证及归档

- [x] 6.1 A 核对 B 签收的工作区、必要合同、构建产物及回放输入身份，对照全部需求和设计决策完成最终原生 verify。相同输入的已签收证据可复用，输入变化或证据缺口按受影响的实际消费补验。确认 D14-T02 三项目标均有匹配证据并记录限制。 [原生验收范围](../../../../Docs/Architecture.md#tests)
- [x] 6.2 保留签收问题单、CR 背景、A 建议与 B 实际档位、注释及最终结果。同步五份 delta 至主规格，保留既有场景并严格校验。归档及核对历史链接后，更新工作包和当前阶段引用，最后按空模板重置当前问题单。归档或签收未完成时保留现有审查记录。 [开发计划](../../../../Docs/Developments/Developments.md#current-stage) · [空模板](../../../../Docs/CodeReview.md.tpl)

## A 本地验证记录

请求及文档阶段用 Release 的正式 PhysaraEditor 与 Renderer 库验证。回放在真实 EditHistory、ViewWork 和 SceneDocuments 入口下核对合法请求将文档代推进一次、拒绝的 bias 保留完整请求和版本、离屏 View 继续使用自己的缺省。旧 v1 缺省、异步 Save As 捕获后继续编辑、重开恢复已保存请求及故障 Open 保留活动版本与路径均通过。 [构建](../../../../build/d14-t02/document-compile-final.log) · [回放](../../../../build/d14-t02/document-Release-final.log)

正式 Windows x64/MSVC Debug 与 Release 各生成 172 份产品 Shader 包。`Physara.exe --hidden --poll-limit=3` 在 Release 一次、Debug 三次退出 0。早期 Debug 在候选图录制时耗尽调用栈。将准入动作、AO 原因和拥有型错误正文分开存储后，按原编译、链接及启动配置复跑通过。 [Debug 构建](../../../../build/d14-t02/product-Debug-final.log) · [Release 构建](../../../../build/d14-t02/product-Release-final.log) · [启动退出码](../../../../build/d14-t02/startup-final.json) · [原失败栈](../../../../build/d14-t02/debug-stack.log)

原生夹具使用 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0、驱动 32.0.101.6129，采样数为一。可复跑入口为 `PrepareReplay.py`、`CompileReplay.ps1` 与 `RunReplay.ps1`，从仓库根执行。夹具保留对应普通帧票据，用 R16F、R32F、RGBA16F 与 D32 的实际读回检查验收样点。回放所加导出只用于观测。 [生成](../../../../build/d14-t02/PrepareReplay.py) · [构建](../../../../build/d14-t02/CompileReplay.ps1) · [回放](../../../../build/d14-t02/RunReplay.ps1)

有效矩形 `26,0 + 683×427` 的三档原始附件分别为 `342×214`、`342×214`、`683×427`。求值档位上限为 7、11、16 次，由控制值随 View 上传。透视 2 m 和 4 m 的原始遮蔽足迹为 115 与 58 像素，等尺寸正交两处均为 50 像素。缩放至 0.59 并以相同光栅投影施加采样偏移后，2 m 足迹为 94 像素。半径 0.10 m 与 bias 0.27 m 分别排除了标样的近层贡献。强度从 1.8 降为 0.9 时，未饱和样点遮蔽减半至量化容差内。有限远面早期过滤结果为 0.999512，改为累加遮蔽后，无遮挡平面、背景和该远面均读回恰好 1。 [档位与预览](../../../../build/d14-t02/quality-Release-result.log) · [投影](../../../../build/d14-t02/projection-Release-result.log)

配对双 View 的离屏 High 请求在 `2500×2200` 遇到该路附件上限，主路 Medium 继续交付，离屏用同一提交接受中性色。缩回 `481×361` 后重计并恢复该路，主 View 普通 HDR 和 D32 与原值相同。另一回放以 13 MiB 的实际图池上限拒绝 High，录制前重建后 HDR 和 D32 等于关闭对照，缩放后重新接受 High。Direct Lighting 保留独立层级读者时，主路仍裁去 AO，离屏路保持有效 AO。 [双 View](../../../../build/d14-t02/capacity-Release-result.log) · [图池](../../../../build/d14-t02/pool-Release-result.log)

SourceReload 用实际过滤角色验证拒绝和切换。删去活动深度读取后，包反射拒绝候选，View 继续用第 1 代已就绪 AO。恢复 ABI 并修改合法遮蔽系数后，第 2 代随成功的普通颜色被接受，仅受影响 View 的兼容前驱断开。持续中性的另一路在同一提交维持自己的兼容前驱。 [原生重载](../../../../build/d14-t02/reload-Release-result.log)

三路径中档验证均使用透明前的同次主 D32。Forward 与 Forward+ 的紧凑表面先于 AO 求值，Deferred 在最后 SurfaceAux 后消费最终 G1/G3 与 D32。求值读取四级 R32F 前缀，过滤仅读基础级，每路有一笔共享的 176 B AO 控制上传。每路开启时有两张 R16F 附件和两个专属 Pass，关闭或零强度时均为零。此标样在开启时另需一张四级 R32F，前向两路还各需一张紧凑表面。关闭与零强度的普通 HDR、主 D32 完全相同。仪器化完整图的开启与关闭预算分别为 Forward 和 Forward+ 的 17,788,838 / 13,001,016 B，以及 Deferred 的 20,927,288 / 16,139,466 B。 [三路径图与读回](../../../../build/d14-t02/paths-Release-result.log)

三路在相同非等深竞争样点读到核心 0.877441 和扩展 0.896484 的 AO。遮罩孔露出接收面，通过阈值的像素使用遮罩自身深度。核心和扩展的实际 HDR 分别与材质可见性设为独立较小值的对照相符，乘积对照有可分辨差异。三路方向阴影的直接光差分误差低于 `6e-5`，Unlit 和背景样点保持原 HDR。窗口的折射背景与合成颜色实际继承受遮蔽的背景，折射及 BLEND Pass 无屏幕 AO 读取，合成前后 D32 各自保持配对。中档跨路径比较用 `0.002` 的 AO 容差、`2e-6` 的 D32 容差，HDR 用 `8e-5 + 1.2%` 的工作色容差。 [预曝光对照](../../../../build/d14-t02/paths-Release-result.log)

奇数矩形的深度断层和同深度反向法线邻接处分别验证了过滤排斥，法线断层两侧读值为 0.864258 和 1。前景移走后在同一池纹理观察到新空白及尾格为 1。离屏 `1×5` 的 `1×3` 工作栅格含覆盖的 raw zero 接收像素，其相邻格只提供不相容的近表面或空白，最终可见性与尾格均为 1。 [过滤边界](../../../../build/d14-t02/projection-Release-result.log)

编辑器打开 Screen AO 后在相同代读取配对的最终 AO，SRGBA8 读回符合该样点的显示编码。关闭面板与打开面板的普通 HDR/D32 完全相同，关闭后继续使用普通颜色兼容前驱。无 AO 输出时预览无需引入 AO，Deferred 的 Material AO 在单独票据上由原 GBuffer 路径显示。Release 完成三路径、投影、双 View、图池和热重载对照。Debug 复验档位和编辑器消费，早期 45 s 的回放在环境烘焙阶段超时，延长夹具等待窗口后通过。组合性能由 D14-T05 验收。 [Release 预览](../../../../build/d14-t02/quality-Release-result.log) · [Debug 初次超时](../../../../build/d14-t02/quality-Debug-native.log) · [Debug 原生回放](../../../../build/d14-t02/quality-Debug-result.log)

A 交审基准为 `v2.0@4d086bf2c37c66dccc171af79a1beb54bb351a76`。建议 B 档位 X，映射 GPT-6.2 Astra `xhigh`，重点联合验证三路输入与 IBL 消费、录制前准入及 Shader 切换后的 View 生产身份。B 配置与首审由维护者调度。 [问题单](../../../../build/d14-t02/final-verify/review-signed.md) · [输入与证据清单](../../../../build/d14-t02/inputs.json)

## B 独立首审记录

2026-12-02，B 核对交审清单并完成源码注释。Release 定向回放发现 CR-001 至 CR-006，首审退回 A 整改。覆盖共享顶点程序热重载、双 View 图存储拒绝、普通表面复用、中性退路下的独立预览、最近普通 AO 回执和当帧预览票据。逐项证据、注释范围和复核判据保存在当前问题单。B 为独立 Codex 会话，具体调度档位、模型与推理级别待维护者确认。 [首审问题单](../../../../build/d14-t02/final-verify/review-signed.md) · [热重载与诊断回放](../../../../build/d14-t02/b-review-first/review.log) · [图池对照](../../../../build/d14-t02/b-review-first/neutral13.log) · [票据与受控预留拒绝](../../../../build/d14-t02/b-review-first/boundaries-final.log)

## A 首轮整改记录

CR-001 用默认缓存发布完整源码代后，替换当前颜色共用的 `Static.vert`，以实际顶点位移验证输出变化。当前产品的活动代有 171 项、24,763,916 B。准备替换期间仍有旧代正常提交，请求 3 发布后用新代读取 HDR 与 D32。新代首笔前驱清零，稳定提交接续。缓存为 48,376,844 / 67,108,864 B 和 318 / 342 项。另以 1 B 上限检查真实包拒绝信息。CR-003 同样以 ABI 兼容的紧凑表面修改检查 Forward 和 Forward+。法线和粗糙度使用同图表面，面板开关保持普通 HDR、主 D32 和前驱。关闭 AO 后检查独立重画仍遵守原几何配对。 [换代及表面对照](../../../../build/d14-t02/a-fix-1/hot-Release.log)

CR-002 按实际选中的 View 重算图预留。在 19,968 B 夹具上限下拒绝 27,648 B 双路图，主路在同一次取得内以 19,968 B 和有效 Medium AO 交付。离屏仍保有上一票据。双路部分声明阶段注入 `OutOfStorage` 得到相同分路结果；移除限制后两路各取得新回执。补正前的初次回放发现，拆图后仍统计未选离屏路的私有载荷，导致本可容纳的主路再被迫撤去 AO。保留该次反例及最终预留记录。 [反例](../../../../build/d14-t02/a-fix-1/storage-warm-overcount.log) · [最终预留与声明](../../../../build/d14-t02/a-fix-1/storage-Release.log)

CR-004 在真实 13 MiB 图池分别观察 High 有预览拒绝、High 无预览拒绝、中性含深度预览接受。三个计划分别为 15,119,808 B、13,864,428 B 和 9,895,080 B。中性结果的 HDR、主 D32、深度预览三份读回与关闭 AO 的对照完全一致。切换 Screen AO 后占位显示本轮池容量原因。 [图池回放](../../../../build/d14-t02/a-fix-1/neutral-preview-Release.log)

CR-005 的面板分别显示首次诊断的未确认信息、切回诊断时沿用的 Medium 普通回执、新正常中性色的实际关闭回执。CR-006 比较首张 Screen AO、后续连续两次提交及一次缩放的真实 UI 标签、输出尺寸、View 颜色代和 Graphics 票据。实际纹理尺寸从 `683×427` 变为 `552×345`，当前标签与预览接受回执按 View 帧关联。首次 Debug 界面回放在等待环境烘焙时触及 240 秒夹具上限。将该等待窗口延长后，最终 Debug 通过同组界面断言。 [Release 界面](../../../../build/d14-t02/a-fix-1/ui-Release.log) · [Debug 界面](../../../../build/d14-t02/a-fix-1/ui-Debug.log) · [Debug 首次等待](../../../../build/d14-t02/a-fix-1/ui-Debug-initial.log)

最终正式 Windows x64/MSVC Debug 和 Release 构建及 `--hidden --poll-limit=3` 启动均完成。每种配置核对 172 份正式 Shader 包。Release 定向回放与三路径读回使用 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0、驱动 32.0.101.6129、单样本。CPU 存储错误由夹具注入，图池拒绝和颜色、深度、预览、Shader 发布使用原生路径。本轮使用最终源码和库复跑受影响的检查。实施期已记录的 v1 文档事务与完整算法矩阵保留在前文，组合性能仍由 D14-T05 验收。 [正式 Debug 构建](../../../../build/d14-t02/a-fix-1/product-Debug-final.log) · [正式 Release 构建](../../../../build/d14-t02/a-fix-1/product-Release-final.log) · [启动记录](../../../../build/d14-t02/a-fix-1/startup.json) · [三路径读回](../../../../build/d14-t02/a-fix-1/paths-Release.log)

复跑入口是分类目录内的 `PrepareCorrection.py`、`CompileCorrection.ps1` 与 `RunCorrection.ps1`。本轮基准仍为 `v2.0@4d086bf2c37c66dccc171af79a1beb54bb351a76`。交接清单绑定工作区变更和直接合同、正式库和 Shader 包、夹具及回放证据。B 首审记录和各项 B 复核字段已保留，待独立签收。 [整改交接清单](../../../../build/d14-t02/a-fix-1/handoff.json) · [当前问题单](../../../../build/d14-t02/final-verify/review-signed.md)

## B 首轮整改复核记录

2026-12-02，B 已核对 A 首轮整改的工作区和交接清单，CR-001 至 CR-006 全部复核通过。Release 单样本 Intel OpenGL 回放验证了共享顶点换代后的普通颜色、双 View 在预留或声明失败时拆图、普通表面与诊断重画的选择、中性 AO 下的深度预览、普通 AO 回执和当帧标签。B 补充了 View 回执与 Runtime 重试的两处注释。 [逐项结果与注释范围](../../../../build/d14-t02/final-verify/review-signed.md#b-首轮整改复核) · [本轮回放身份](../../../../build/d14-t02/b-recheck-1/evidence.json)

新增 CR-007（P2）。夹具分别限制图编译 Pass 表及图池预留表的 CPU 分配，合计请求超过上限时两路场景保留旧票据，单独的主路在同一上限下可交付 Medium AO。A 接续整改，5.3 及第 6 节保持待办。 [两路与单路对照](../../../../build/d14-t02/b-recheck-1/tables.log)

## A 第二轮整改记录

CR-007 将 `CompileRenderGraph` 和 `GraphResourcePool::Admit` 的 `OutOfStorage` 接到现有录制前容量退路，按可选预览、主路、独立离屏能力重算候选。两个入口保留 `Frame.Compile` 或 `Frame.GraphPool` 与原始分配错误。单路因 CPU 图存储不足撤去 AO 后，回执使用 `GraphStorage`，帧诊断保留原始阶段及原因。无效图继续走安全 UI，致命错误结束取得。 [Runtime 修正](../../../../Runtime/Frame.cpp) · [设计决策 5](design.md#5-按候选组准入沿原有接受边界发布结果)

复用 B 在 Pass 表及槽预留表分配点的注入。编译表每次上限 23 项，40 项双路失败候选无提交，同一取得 870 的单主路以 23 项提交 Medium AO。离屏可读旧回执为 869，解除上限后双路提交 871。图池表每次上限 11 槽，18 槽双路失败，同一取得 880 的单主路以 11 槽提交 Medium AO。离屏可读旧回执为 879，恢复后双路提交 881。两次失败的阶段及原因都可在帧诊断和离屏准备详情查到。 [原生表分配回放](../../../../build/d14-t02/a-fix-2/tables.log)

同一回放使额外深度预览先因编译表空间退让，普通 AO 在 883 继续交付。主路单独从 23 项退到 11 项后，885 确认中性 AO 与 `GraphStorage`。将双路图的颜色附件能力置零，编译真实拒绝该候选，安全 UI 提交 887，普通双路保留 886。夹具在池准入前通过宿主的 RHI 消息回调注入一次 Fatal，图池同时报告 CPU 存储拒绝，该次取得没有新增提交，两路保留 888，首份错误包含池阶段和 RHI 消息。另在真实 13 MiB 图池复验 CR-004 的中性深度预览，HDR、主 D32 与关闭对照一致。 [CPU 与错误分类](../../../../build/d14-t02/a-fix-2/tables.log) · [图池回归](../../../../build/d14-t02/a-fix-2/neutral-preview.log)

最终 Windows x64/MSVC Debug 和 Release 构建与隐藏启动均通过。定向原生回放使用 Release、Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0、驱动 32.0.101.6129、单样本。CPU 分配失败和 Fatal 消息由夹具注入。回放覆盖同次取得、实际渲染及旧图保留，不以系统级内存耗尽或真实设备丢失作为输入。复跑入口是分类目录内的 `PrepareAdmission.py`、`CompileAdmission.ps1` 和 `RunAdmission.ps1`。 [Debug 构建](../../../../build/d14-t02/a-fix-2/product-Debug.log) · [Release 构建](../../../../build/d14-t02/a-fix-2/product-Release.log) · [启动](../../../../build/d14-t02/a-fix-2/startup.json)

B 首轮复核字段及新增的两处注释已保留。当前只确认 A 的 CR-007 整改与自检，待 B 复核并签收后执行第 6 节。 [当前问题单](../../../../build/d14-t02/final-verify/review-signed.md) · [第二轮交接清单](../../../../build/d14-t02/a-fix-2/handoff.json)

## B 第二轮整改复核与签收

2026-12-02，B 签收 `v2.0@4d086bf2c37c66dccc171af79a1beb54bb351a76` 上清单所列工作区版本，CR-001 至 CR-007 全部关闭。B 已核对 A 第二轮的工作区、合同、产品及回放输入，补充并核实 Runtime 准入入口的一行流程注释。本轮 B 为维护者指定的独立 Codex 会话，A 建议 X 档，实际档位、模型及推理级别未获确认。 [签收清单](../../../../build/d14-t02/b-recheck-2/signed-inputs.json) · [本轮问题单及注释结论](../../../../build/d14-t02/final-verify/review-signed.md#b-第二轮整改复核与签收)

B 在 Release、Intel OpenGL 4.6 单样本复验了编译表、池预留表的两处拒绝，核对同一次取得的主路提交、对端可读旧色、原始错误及恢复双路的票据。另用 17 项编译表上限验证主路撤去 AO 后仍放不下时，离屏路以 10 项独立提交，主路保留旧票据。预览、单位可见性退路、无效图安全 UI 与 Fatal 停止均符合原合同。CPU 分配与 Fatal 消息使用注入，正式构建和 Debug 证据复用 A 的交接。A 从 6.1 开始最终验证。 [双路与错误对照](../../../../build/d14-t02/b-recheck-2/tables.log) · [离屏退路](../../../../build/d14-t02/b-recheck-2/peer.log) · [图池与深度预览](../../../../build/d14-t02/b-recheck-2/neutral-preview.log)

<a id="final-verification"></a>
## A 签收后最终验证

2026-12-02，A 核对 `v2.0@4d086bf2c37c66dccc171af79a1beb54bb351a76` 的 B 签收清单与工作区。66 项签收文件、A 交接中的 398 项产物、两轮相关回放及其输入的 SHA-256 匹配。去掉签收版 `Runtime/Frame.cpp` 新增的一行独立注释，文件即恢复交审哈希。保留问题单原件的字节和签收哈希。基于签收代码重建正式 Debug 和 Release，两个隐藏启动均退出 0，其他 396 项已登记产物保持同一身份。 [签收输入核对](../../../../build/d14-t02/final-verify/signed-intake.json) · [最终产物与原生证据](../../../../build/d14-t02/final-verify/native-evidence.json)

| 验证维度 | 结果与依据 |
|---|---|
| 完整性 | 五份 delta 的 9 项需求均有实现入口，17 个场景由新回放、匹配的已签收证据或原有合同覆盖。任务 6.1 完成，6.2 按归档实绩结算。 |
| 正确性 | 最终 Release 复验透视 2 m 与 4 m 足迹 115 与 58 像素，正交均为 50。奇数范围、法线断层、新空白及 `1×5` 的有覆盖零深度按 SAO 规格交付。三路的核心和扩展受光样点分别读得 0.877441、0.896484 的屏幕可见性，HDR 符合较小值的间接光对照，直接阴影、自发光、透明自身及关闭与零强度基线均通过原有判据。 [投影与过滤](../../../../build/d14-t02/final-verify/projection-Release.log) · [三路 HDR、D32 与遮挡](../../../../build/d14-t02/final-verify/paths-Release.log) |
| 一致性 | 对照六项设计决策核对按 View 冻结请求、普通表面与层级、滤后可见性绑定、预算及接受边界，以及编辑器和 v1 事务。编译表上限 17 项时，双路、主路带 AO、主路中性均未提交，离屏以 10 项在取得 870 交付，主路继续保有 869，双路在 871 恢复。v1 缺省、保存快照、请求版本及非法打开回滚用最终库复验。 [配对表面与绑定](../../../../Engine/Renderer/Paths/Forward.cpp) · [录制前准入](../../../../Runtime/Frame.cpp) · [离屏退路](../../../../build/d14-t02/final-verify/peer-Release.log) · [文档事务](../../../../build/d14-t02/final-verify/document-Release.log) |

档位及界面复验、Shader 热重载、图池预览和错误分类沿用已核对身份的原生记录。正式 Windows x64/MSVC 两种配置均构建并隐藏启动，新增场景回放使用 Release 与 Intel RaptorLake-S Mobile Graphics 的 OpenGL 4.6.0 单样本，驱动为 32.0.101.6129。CPU 容量与致命消息由夹具注入，组合性能按 D14-T05 验收。 [已复用证据](../../../../build/d14-t02/final-verify/native-evidence.json) · [B 的独立回放](#b-第二轮整改复核与签收) · [D14-T05](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d14-t05)

<a id="archive-closeout"></a>
## 规格同步与归档

- B 已签收 CR-001 至 CR-007，确认代码与注释。A 建议 X 档（GPT-6.2 Astra，`xhigh`），实际档位、模型与推理级别待维护者确认。注释验收覆盖屏幕输入、SAO 求值与过滤、普通表面和诊断重画、Shader 产品与三路光照消费、View 接受边界以及 Editor 回执和 v1 文档事务。保留签收时的问题单原件及重定位链接后的阅读版。 [B 签收](#b-第二轮整改复核与签收) · [签收问题单原件](../../../../build/d14-t02/final-verify/review-signed-original.md) · [签收问题单阅读版](../../../../build/d14-t02/final-verify/review-signed.md) · [注释覆盖](../../../../build/d14-t02/final-verify/review-signed.md#b-的注释覆盖)
- 新建 `screen-space-ambient-occlusion`，同步 `editor-viewport-output`、`environment-lighting`、`scene-document-persistence` 和 `view-preparation`。共新增 7 项需求，更新 2 项需求，新增 12 个场景。既有场景全部保留，47 份主规格和本 change 均通过严格校验。 [SAO 主规格](../../../specs/screen-space-ambient-occlusion/spec.md) · [合并核对](../../../../build/d14-t02/final-verify/spec-merge.json) · [主规格校验](../../../../build/d14-t02/final-verify/openspec-synced-specs-validation.json) · [Change 校验](../../../../build/d14-t02/final-verify/openspec-synced-change-validation.json)
- OpenSpec 1.13.2 于 2026-12-02 完成归档。确认归档历史链接及签收原件后，按模板重置当前问题单。16 项任务全部完成。D14-T02 已验收，当前工作包转至 D14-T03 · 实现屏幕接触阴影，待规划。 [归档结果](../../../../build/d14-t02/final-verify/openspec-archive.json) · [当前阶段](../../../../Docs/Developments/Developments.md#current-stage) · [D14-T03](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d14-t03)
