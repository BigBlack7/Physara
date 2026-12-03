# Tasks

## 1. View 请求与 v1 场景事务

- [x] 1.1 A 在 View 类型化请求、冻结准备值及正常输出回执中定义 Off、Low、High，区分本轮原因、仅建立历史和已执行追踪。用两个独立 View 检查缺省 Off、非法值拒绝、正交保留请求以及改变一路不影响另一路。 [View 规格](specs/view-preparation/spec.md)
- [x] 1.2 A 将可选 `mainView.requested.screenSpaceReflections` 接入 v1 的严格读取、快照保存和整体发布。复用现有文档事务夹具验证旧文档、合法档位往返、Off 省略及非法文档整体回滚；检查序列化只包含持久请求。 [持久化规格](specs/scene-document-persistence/spec.md)

**A 本地记录** Windows x64/MSVC Release 已重建 PhysaraEditor。以 `cl @build/d14-t04/document.rsp` 链接当前正式库并运行 `DocumentProbe.exe`。主/离屏请求隔离、冻结与非法类型化请求、v1 旧字段缺省及显式 Off、Save As 期间后续编辑、High 重开、非法字符串和非字符串 Open 整体回滚均通过。 [回放输入](../../../../build/d14-t04/DocumentProbe.cpp) · [结果](../../../../build/d14-t04/document-Release.log)

## 2. 透明前配对与首次发布

- [x] 2.1 A 在实际照明、扩展和天空完成处取得颜色及不透明 D32，接入图内精确范围、用途、覆盖语义与只读导出。用一个有可辨天空、前景折射和 BLEND 的标样，在有效矩形及留边读取透明前后两种颜色与深度；同格式复制须逐像素一致，覆盖与 raw D32 可精确对照。也核对后段缺席时的正确出口。 [反射历史规格](specs/screen-space-reflections/spec.md)
- [x] 2.2 A 在 Runtime 正常发布入口按各 View 的输出及两份匹配导出整体确认，由 View 持有最近成对资源与实际相机、布局、曝光、ticket。用相机和矩形可辨的主/离屏路验证同票据不会串对，冷帧有可读的新历史；无普通接受及失败前缀均保留原票据。检查在途读有原资源保活。 [设计](design.md) · [正常提交合同](../../../../Docs/Architecture.md#history-commit)
- [x] 2.3 A 按导出点的语义输入实现历史兼容判定，并与现有普通颜色前驱回执共存。验证纯位姿/曝光保留资格，cut、静态内容及实际影响颜色的质量或路径使下一正常帧重新建立历史；只改显示设置或透明程序应保留兼容对。用连续两个已接受的冷启动帧证明取得历史后可以进入追踪计划。 [历史角色规格](specs/view-preparation/spec.md)

## 3. 投影追踪、过滤和 Shader 交付

- [x] 3.1 A 接入当前完整表面资格与精确深度，按 Low/High 冻结米制及步进参数，声明本帧表面、历史颜色/深度及控制 ABI，完成 DDA、命中点重投影和曝光换算。用具有独立几何预期的偏移透视镜面、单侧有色目标和遮挡边缘读取 trace mip 0；核对反射方向、两档步数/步长、合法非零命中、历史深度拒绝和边界零 RGBA。通过源映射标明采用的固定上游算法及相应版权声明。 [追踪规格](specs/screen-space-reflections/spec.md)
- [x] 3.2 A 在有效反射栅格上实现预乘 RGBA 的 Gaussian 降采样和配套 LOD，精确声明滤波读写层数与临时存储。用有色亮点/零权重相邻区域，在实际基础级与至少一个非零级读取 RGBA，与独立归一化核的取样结果比对；核对 1×1、奇数边缘以及普通和大于 90° 视场下由几何 footprint 预测的级数。记录核宽、尺寸和工作格式量化容差。 [过滤规格](specs/screen-space-reflections/spec.md)
- [x] 3.3 A 将追踪、过滤和消费角色接入既有产品目录与冷包/热候选准入，核对类型、阶段、sampler、mip、设备限额及与 AO/接触/阴影/Froxel 共用的绑定。构建受影响的正式 Shader 包；用同一缺历史深度绑定的包验证冷准备和热候选均能定位错误、完整旧代可用、恢复后新代可提交。 [Shader 规格](specs/shader-generation-reload/spec.md)

## 4. 光照、退路与编辑器

- [x] 4.1 A 在 Forward、Forward+、Deferred 核心及适用的 ForwardExtension 接入同一基底 IBL 合成。复用第 3 节的局部标样，读取匹配表面的 HDR/D32：比较 Off、部分置信度的独立参考、粗糙度阈值两侧；以独立清漆/Sheen 响应和活动/退回等向的各向异性作对照。保持已知基底和相机，确认 BLEND/折射自身使用中性屏幕输入且可看见改变的背景。 [光照规格](specs/environment-lighting/spec.md)
- [x] 4.2 A 将 SSR 纳入真实 View 需求、Shader 准备、图池/上传容量及录制前有界重试。以 Off、仅建立历史及正常追踪对照存活 Pass/范围。用已有双路准入夹具带上本轮历史持有，检查一路能独立提交时对端旧对/票据仍可读；在 SSR 退回而 AO 或接触仍存活的图中核对共享深度及实际原因。限制解除后重新建立并消费匹配对。对未改变的底层压力分类复用已核对证据。 [View 规格](specs/view-preparation/spec.md) · [既有双路证据](../2026-12-02-add-screen-space-ambient-occlusion/tasks.md#final-verification)
- [x] 4.3 A 接入主 View 面板与现有编辑许可、冻结请求和接受回执，补充用户可见的参数与退路说明。沿正交请求、透视首帧、第二个正常帧及一次诊断/安全 UI 观察请求、当前原因、实际档位、读/写票据；面板关闭时图需求不变。 [视口规格](specs/editor-viewport-output/spec.md) · [用户操作说明](../../../../Docs/Build.md)

## 5. 专项集成与独立审查

- [x] 5.1 A 构建 Windows x64/MSVC Debug、Release 正式产品并隐藏启动。在真实单样本 OpenGL 4.6 用相同场景、相机和 Shader 包做三路径短序列，核对已有各步骤的实际集成。选用未饱和样点验证 +1 EV、反遮挡及静态编辑后回到 IBL，再在各自预热的环境强度下检查发光目标贡献。记录设备/驱动、输入、票据、实际命令、原生读回及容差；固定几何比较避开不同等深胜出者。已覆盖的相同输入引用原记录。开发标样只放在 `build/d14-t04/`，组合压力及单项成本留给 T05。 [构建入口](../../../../Docs/Build.md) · [原生验证依据](../../../../Docs/Architecture.md#tests)
- [x] 5.2 A 完成本地检查后，在当前问题单交接基准 commit、实际源码/未跟踪输入、Shader 包与回放身份、结果及未覆盖项，并就成对导出、历史兼容性和预乘能量给出 B 审查档位建议。交接状态可追溯到同一份实际工作区。 [当前问题单](review-signed.md) · [分级](../../../../Docs/Developments/AgentModels.md#review-tier)
- [x] 5.3 B 在维护者调度的独立会话核对交审版本、六份增量和直接消费者，完善本轮涉及完整第一方文件的中文注释；在同一问题单按稳定 CR 编号记录缺陷、依据、注释覆盖和实际审查配置。首审提出 CR-001 至 CR-006，待 A 整改。 [当前问题单](review-signed.md) · [审查合同](../../../../AGENTS.md#review-loop)
- [x] 5.4 A 对 B 的正式发现逐项整改、自检并留存对应证据，交回含 B 注释的实际版本。若没有需要整改的项，由 A 依问题单记录该环节的实际结论。 [当前问题单](review-signed.md)
- [x] 5.5 B 独立核对整改后的实现、证据及更新后的注释，仅由 B 签收最终版本并给出代码与注释结论。仍有正式问题时保留编号，继续 A/B 复核。 [审查合同](../../../../AGENTS.md#review-loop)

## A 本地实施与验收记录

验证平台为 Windows x64、MSVC 19.44、Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0，驱动 32.0.101.6129，单样本。镜面、单侧红色发光目标、倾斜目标法线、遮挡片、折射面和绿色 BLEND 的摆放见标样。原生回放链接正式 Release 库；夹具从本工作树的 Runtime 和编辑器面板生成观察副本，用图出口及原生像素读取核对普通提交。Debug 与 Release 各自编译正式产品并执行三个 poll 的隐藏启动。 [标样几何](../../../../build/d14-t04/Reflections.inc) · [观察副本生成器](../../../../build/d14-t04/PrepareReplay.py) · [构建与回放身份清单](../../../../build/d14-t04/handoff.json)

| 合同 | A 的实际检查与结果 |
|---|---|
| 1.1–1.2、4.3 | 主 View 的 v1 请求经加载、保存快照与重开验证。正交保留 High，离屏请求独立。真实 View Settings 组合框提交 High，显示首帧建史及后继的接受/来源票据；关闭面板后的图 Pass 数相同。WorldNormal 诊断期间保有最近正常回执。 [文档](../../../../build/d14-t04/document-Release.log) · [面板](../../../../build/d14-t04/editor-Release.log) |
| 2.1、3.1 | Forward、Forward+、Deferred 均使用带偏移的采样投影。前景折射改变合成 D32，绿色 BLEND 改变合成 HDR。隐藏两者后逐像素比较，直接导出的整个画布与此前捕获的透明前 HDR、raw D32 相等。天空覆盖为零且有颜色。真实常量缓冲读回 Low 为 2 px / 64 步，High 为 1 px / 128 步，射程均为 3 m。三路径镜心指向红色目标，置信度约 0.526；+1 EV 使未饱和的红通道翻倍，A 保持相同。 [三路径及常量读回](../../../../build/d14-t04/paths-Release.log) |
| 2.2–2.3、5.1 | 同票据两 View 的相机、矩形与原生对象各自匹配。纯相机横移、曝光与 FXAA 保持反射前驱；cut、场景编辑、质量/路径变化先建立新对。旧视角有遮挡时，raw D32 约 0.03087，移动后真实镜面 A 为 0，下一次采样恢复至约 0.542。夹具在录制成功后的 Close/提交交界注入一次失败，非零前缀票据退休，两路原对仍可读。 [状态与显露](../../../../build/d14-t04/state-Release.log) |
| 3.2、4.1 | 在 658×439 与 116×97 读取 RGBA16F 基础级和 mip 1，使用双精度 21×21 归一化参考核（σ=22/6 texel），包括奇数边、零区和部分权重，逐通道容差为 0.00002 + 0.25% × 参考绝对值。1×1 仅有基础级。用相邻像素反投影验证普通和 1.90 rad 宽视场的 p=0.65 LOD，分别约 2.75 和 1.80。白色金属基底的独立能量公式检验置信度只进入一次。三路径还分别检查清漆、Sheen、各向异性纹理零强度；前向检查活动各向异性、粗糙度阈值、两组环境强度和透明合成背景。 [Gaussian 读回](../../../../build/d14-t04/state-Release.log) · [材质与数值参考](../../../../build/d14-t04/materials-Release.log) |
| 3.3 | 冷包与热重载私有源重建的缺项包逐字节相同。两种准入都报告缺失 `historyDepth`。失败保留活动代。恢复源后，新代能提交；仅显示或折射包换代继续追踪，追踪角色换代的首帧重新建史。核对包内容、活动绑定及共享 sampler 的实现位于正式准备入口。 [缺项包内容对照](../../../../build/d14-t04/private-packages.log) · [冷热代回放](../../../../build/d14-t04/reload-Release.log) |
| 4.2 | 主路带 AO。双路图超过 21,950,180 B 上限时，同次窗口取得内主路撤去 SSR、保有两道 AO，回执为图瞬态容量，离屏旧对可读。降至 12,210,629 B 后离屏单独提交，主路保留旧对。解除限制后两路恢复各自历史。只读旧对、录制前选择与新接受票据均在回放中检查。底层池保活与容量分类沿用 T02 的原生证据。 [双向容量回放](../../../../build/d14-t04/pressure-Release.log) · [T02 归档证据](../2026-12-02-add-screen-space-ambient-occlusion/tasks.md#final-verification) |

正式入口为 `cmake --build build --config Debug --target Physara` 和相应的 Release 配置，以及各自的 `Physara.exe --hidden --poll-limit=3`。开发夹具使用 `PrepareReplay.py`、`PrivatePackages.py`、`Compile.ps1`；`RunLocal.ps1` 的 paths、state、materials、pressure、reload、editor、document 与两个 hidden 配置将实际命令、SHA-256、退出码及日志分别写入清单。回放的图/菜单观测、限额控制和失败注入均在 build 中。首次面板夹具在固定次数的 poll 内未完成 High 控件激活。改为滚动到实际控件并等待已呈现的 UI 帧后，请求、两笔票据及关闭面板的检查均通过。原生像素序列在 Release 运行，Debug 覆盖正式构建及隐藏启动。D14 组合压力、成本计量按开发计划留给 T05。 [首轮面板日志](../../../../build/d14-t04/editor-first-attempt.log) · [运行入口](../../../../build/d14-t04/RunLocal.ps1) · [本轮问题单](review-signed.md)

<a id="a-correction-1"></a>
## A 首轮整改与回交

2026-12-03，A 按 B 首审的 CR-001 至 CR-006 完成行为修正和定向自检。开始前逐字节核对 B 留存的 39 个第一方输入，22 个含 B 注释的文件一并纳入基准。整改目录保有审查版快照、相对 B 的差异、当前未暂存及新增文件、正式产物、回放输入及退出回执。 [B 首审](../../../../build/d14-t04/b-review/evidence.json) · [相对 B 的整改差异](../../../../build/d14-t04/a-correction-1/from-b.diff) · [整改交接清单](../../../../build/d14-t04/a-correction-1/handoff.json)

| 问题 | 修正及可观察结果 |
|---|---|
| CR-001 错误 sampler | Forward 和 Forward+ 以派生角色核对 `screenReflection` 的实际采样对。B 的两份原始错误包均被冷入口和完整热候选拒绝，诊断包含 `screenReflection` 与 `environmentSampler`。旧代仍交付红色反射，恢复正确候选后新代成功提交。 [冷热角色回放](../../../../build/d14-t04/a-correction-1/pairs.log) |
| CR-002 近面裁剪 | 裁剪交点保留精确近面 z，DDA 以齐次 w 缩放屏幕参数。普通近面、`1e-8 m`、`1e-36 m` 和恢复普通近面均命中 25/25。当近面越过目标，镜面仍在、25 个 RGBA 全零。三路径的偏移投影、Low/High 和 +1 EV 相邻回归也通过。 [近面读回](../../../../build/d14-t04/a-correction-1/near.log) · [三路径](../../../../build/d14-t04/a-correction-1/paths.log) |
| CR-003 阴影与历史 | 普通阴影质量与诊断请求代分开。诊断往返接续原票据。仅改变单级联未用的分段参数、受远面限制的距离或未用层额度也能接续。实际 Hard→PCF 在接受当帧建史，后一帧追踪。 [阴影质量与票据](../../../../build/d14-t04/a-correction-1/shadows.log) |
| CR-004 固定附件上限 | 建史前预核同一布局和绘制配方的完整追踪附件。正式 128 MiB 单 View 上限下，1920×1400 离屏路连续六笔均为附件容量退路，历史导出与追踪 Pass 均为零。主路持续引用本路前驱。恢复到 192×128 后先建对再追踪。两路动态容量重试另行通过。 [静态上限](../../../../build/d14-t04/a-correction-1/capacity.log) · [共享图重试](../../../../build/d14-t04/a-correction-1/pressure.log) |
| CR-005 测试图提示 | 同一 High 请求从首帧等待变为已显示测试图的无消费者原因。最近普通回执仍为 Unconfirmed，打开面板没有追踪 Pass。 [真实面板](../../../../build/d14-t04/a-correction-1/panel.log) |
| CR-006 空闲 View 上传 | 无追踪读者时保留槽内 LOD 常量，启用追踪时按当前投影与矩形计算。Direct 三个槽预热后，High 和 Off 各六笔普通提交均为零次 192 B View 上传。p=0.65 在普通与宽视场的独立几何参考 LOD 约为 2.75 和 1.80，均与 HDR 读回相符。 [上传与粗糙度对照](../../../../build/d14-t04/a-correction-1/idle.log) |

本轮运行 Windows x64/MSVC Debug、Release 正式构建及各自的隐藏启动。六组 CR 回放及三路径和双路容量两组相邻回归运行于 Release，设备为 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0，驱动 32.0.101.6129。冷热负例使用 B 留存的同一包字节，夹具在 CPU 编译回执交付处替换完整 345 角色表中的一个成员，后续角色准入、帧边界发布与绘制均走产品实现。文件监听、v1 文档事务和组合性能沿用原工作包的验证分工。当前等待 B 独立复核。档位建议继续为 X，B 的实际配置沿用问题单原记录。 [运行命令](../../../../build/d14-t04/a-correction-1/Run.ps1) · [逐项问题单](review-signed.md)

<a id="b-recheck-1"></a>
## B 首轮整改复核

2026-12-03，B 核对首轮整改交接清单及实际工作区，独立运行六组 Release/OpenGL 回归。CR-001、002、004、005、006 通过。CR-003 在单级联、无限远透视相机连续移动且同时改变未用分段权重时仍会丢失前驱。新增 CR-007 记录错误冷包持续被拒期间反复捕获历史的现象。两项均为 P2，待 A 整改后再次复核，5.5 保持未勾选。 [问题单与整改标准](review-signed.md) · [B 复核输入及原生证据](../../../../build/d14-t04/b-recheck-1/evidence.json)

<a id="a-correction-2"></a>
## A 第二轮整改与自检

2026-12-03，A 按 B 首轮复核继续整改 CR-003、CR-007。开工前核对 B 登记的 39 个第一方输入及问题单、任务单。阴影规划与历史比较共用级联计算，另留存抽取前与基准一致的两份 Lighting 文件。本轮回放前后核对 41 个代码与声明输入、正式产品、夹具及观察对象的身份。 [B 的复核基准](../../../../build/d14-t04/b-recheck-1/evidence.json) · [本轮整改差异](../../../../build/d14-t04/a-correction-2/from-b.diff) · [交接清单](../../../../build/d14-t04/a-correction-2/handoff.json)

| 问题 | 实际检查与结果 |
|---|---|
| CR-003 | 在 B 的无限远透视、单方向光、单级联场景，相机移动 0.25 m 使实际远端从 3.73016 变为 3.98016 m。纯移动、单独改变未用权重、移动同时更改权重三种情况均读取紧邻普通票据并执行一个追踪 Pass。组合变化时，9987 读取 9986。Hard→PCF、缩短有效距离、启用两级联、改变实际内部分割均先建史，后一帧才追踪。两级联下，位姿改变了实际端点，而两项权重各变动一个 double 相邻值后仍产生同样的 FP32 分段，此时也可接续。 [相邻票据及实际 Pass](../../../../build/d14-t04/a-correction-2/compound.log) · [诊断往返与预算](../../../../build/d14-t04/a-correction-2/shadows.log) |
| CR-007 | 以 B 的原始错误配对包持续请求 High，受光正常交付，首次确认后再取八个连续票据，均报告 `ShaderUnavailable`，历史导出、追踪及前驱均为零。票据 871 至 879 持续拒绝。换回正包后，880 接受两项导出，881 追踪 880，活动 Shader 代保持 1。再以相同文件长度和写入时间替换，限频重读也能恢复。 [原始错包与恢复](../../../../build/d14-t04/a-correction-2/rejected.log) · [保留写入时间](../../../../build/d14-t04/a-correction-2/preserved-time.log) |
| 独立效果及热候选 | AO+SSR 的颜色包被拒时 AO 继续运行。反向拒绝 AO 后，SSR 连续六帧读取不含 AO 的普通颜色，恢复 AO 后从新配对开始。Forward 与 Forward+ 的热候选错误均定位 `screenReflection/environmentSampler`，兼容旧代继续交付可读镜面像素，正确的完整候选随后发布。 [联合角色](../../../../build/d14-t04/a-correction-2/ao-rejected.log) · [独立 AO 退路](../../../../build/d14-t04/a-correction-2/ao-fallback.log) · [完整热候选与旧代像素](../../../../build/d14-t04/a-correction-2/pairs.log) |

Windows x64/MSVC 的 Debug、Release 正式构建及各自三次 poll 隐藏启动通过。十组原生回放使用最终 Release 库和 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0、驱动 32.0.101.6129，另覆盖三条受光路径、单路附件上限及双向图容量重试。热候选从 CPU 回执交付处接入完整 345 角色表。文件监听与 v1 文档事务沿用此前证据，组合性能归 D14-T05。A 建议继续用 X 档复核，5.5 待 B 确认代码和注释，6.1、6.2 随后执行。 [三路径与像素](../../../../build/d14-t04/a-correction-2/paths.log) · [固定附件上限](../../../../build/d14-t04/a-correction-2/capacity.log) · [双路容量](../../../../build/d14-t04/a-correction-2/pressure.log) · [运行入口](../../../../build/d14-t04/a-correction-2/Run.ps1) · [问题单](review-signed.md)

<a id="b-recheck-2"></a>
## B 第二轮整改复核

2026-12-03，B 对照 A 第二轮清单核实 41 个第一方代码与声明输入，以及登记的正式产品、夹具和回执。在相同 Release/OpenGL 4.6 产品上独立运行七组既有回放，全部通过。CR-007 已签回。原错包持续存在时，连续普通票据 857–865 的历史导出、追踪及前驱均为零，恢复正确包后 866 建史，867 才读取 866。保留文件时间的替换、AO 两个方向的退路、冷热角色准入也通过。 [七组运行](../../../../build/d14-t04/b-recheck-2/runs.json) · [持续拒绝和恢复](../../../../build/d14-t04/b-recheck-2/rejected.log)

CR-003 的原组合用例已通过。两组新增的终点对照仍复现误用旧历史。相机移动且把阴影距离限定在 3.9375 m 时，10022 错读 10021。同一终点只切换距离，744 个普通 HDR 像素发生大于 0.01 的通道变化。相机移动且预算从 8 降至 4 MiB 时，终点失去点光六个阴影面，10417 仍读 10416。只切换预算，868 个 HDR 像素越过同一阈值。两组固定终点的 D32 均逐像素一致。CR-003（P2）继续交 A 整改。累计关闭 6 项，5.5 保持开放，待 B 验收后进入第 6 节。 [距离用例](../../../../build/d14-t04/b-recheck-2/moving-limit.log) · [预算用例](../../../../build/d14-t04/b-recheck-2/moving-budget.log) · [完整验收条件及注释覆盖](review-signed.md) · [B 输入及证据](../../../../build/d14-t04/b-recheck-2/evidence.json)

<a id="a-correction-3"></a>
## A 第三轮整改与自检

2026-12-03，A 处理 B 第二轮复核保留的 CR-003。开工前核对 B 的 41 个第一方输入、问题单、任务单及上一轮交接身份，另留存两份基准版本的 ShadowPlan 文件。 [B 的复核结论](review-signed.md) · [B 的原始证据](../../../../build/d14-t04/b-recheck-2/evidence.json) · [相对 B 注释版的差异](../../../../build/d14-t04/a-correction-3/from-b.diff)

接受的普通颜色随票据保存阴影请求、设备上限、视锥侧界和可见体积的出口范围。设置发生变化时，先用当前生产计划核对上一套设置在同一终点会选中的灯组与完整投影。若两套设置在终点等价而位姿有变化，再用最近接受的相机和同版本静态场景核对起点。比较覆盖实际滤波、边长、整组分配、级联端点、投影与投射物。试算仅使用临时 CPU 数据。设置与采样有无相同的普通帧可直接通过阴影兼容检查。需要复算时，额外的 CPU 工作随可见灯和投射物数量变化。 [历史输入](../../../../Engine/Renderer/View.hpp#L387) · [位姿比较](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp#L331) · [灯组和投影](../../../../Engine/Renderer/Lighting/ShadowPlan.cpp#L466)

| 对照 | A 的实际检查与结果 |
|---|---|
| 移动且改变距离 | B 的单级联场景在终点的自然远端为 4.0625 m，3.9375 m 的新上限只在终点生效。变化首帧 9940 导出两项、前驱 0、追踪 Pass 为 0。9941 执行一次追踪并读取 9940。回到起点并放宽上限也重建，新上限恰等于自然远端时可接续。固定终点关闭 SSR，D32 逐像素相同，744 个 HDR 像素的 RGB 通道最大差超过 0.01。 [距离、票据和颜色读回](../../../../build/d14-t04/a-correction-3/moving-limit.log) |
| 移动且改变预算 | B 的 512×512 D32 场景在 8 MiB 下可以同时容纳方向光一层和点光六面。终点收紧到 4 MiB 后只保留方向光，10031 建史，10032 读取 10031。反向放宽并离开点光时也重建。两个预算都容纳七层时继续追踪。只有点光的对照中，纯移动使实际层数按 0、6、0 变化，三笔票据逐笔接续。固定终点关闭 SSR，D32 逐像素相同，868 个 HDR 像素越过同一阈值。 [灯组、票据和颜色读回](../../../../build/d14-t04/a-correction-3/moving-budget.log) |
| 原兼容边界及提交 | 单级联未用权重、闲置额度、相机移动时对 FP32 分段无影响的微调仍接续。Hard→PCF 和有效多级联分割先建史再追踪。三条受光路径、主路与离屏独立历史、失败前缀后的票据保留也通过。 [级联](../../../../build/d14-t04/a-correction-3/compound.log) · [诊断和闲置预算](../../../../build/d14-t04/a-correction-3/shadows.log) · [三路径](../../../../build/d14-t04/a-correction-3/paths.log) · [提交与两路历史](../../../../build/d14-t04/a-correction-3/state.log) |

Debug、Release 正式构建及三次 poll 隐藏启动均通过。六组原生回放运行于 Windows x64/MSVC Release、Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0、驱动 32.0.101.6129。回放前后核对 43 个代码与声明输入、827 个产品和 53 项夹具输入的 SHA-256。CR-007 冷包和热候选沿用 B 已签回的记录，组合性能归 D14-T05。A 建议继续按 X 档复核 CR-003。5.5 由 B 签收，6.1、6.2 由 A 在签收后完成最终验证、同步与归档。 [运行入口](../../../../build/d14-t04/a-correction-3/Run.ps1) · [回交版本和逐组回执](../../../../build/d14-t04/a-correction-3/handoff.json)

<a id="b-recheck-3"></a>
## B 第三轮整改复核

2026-12-03，B 核对 A 本轮 43 个代码与声明输入及登记的产品、夹具和回执，独立运行六组 Release/OpenGL 4.6 回放，全部通过。移动且收紧有效阴影距离时，9829 建史，9830 才追踪。移动且预算排除点光六面时，10700 建史，10701 才追踪。反向放宽、闲置额度、连续位姿变化、三条受光路径和失败前缀后的双 View 历史均符合预期。 [原两例及相邻回归](../../../../build/d14-t04/b-recheck-3/runs.json)

CR-003（P2）继续开放。固定点光场景只将距离从 1.125 m 改为 1.125000001 m，Shader 收到相同的近远面、投影及偏移，投射物列表相同。关闭 SSR 后同位姿的 HDR、主 D32 和六面阴影深度均逐样点一致，开启 SSR 时 9795 仍清除了 9794 的历史。将距离确实收紧至 0.55 m 会改变 868 个 HDR 像素，此时 9797 建史、9798 追踪正确。B 已在 4 个第一方文件补齐注释，累计 6 项已签回。5.5 待 CR-003 修正，6.1、6.2 待 B 签收。 [点光用例](../../../../build/d14-t04/b-recheck-3/point-precision.log) · [整改条件](review-signed.md) · [B 输入及证据](../../../../build/d14-t04/b-recheck-3/evidence.json)

<a id="a-correction-4"></a>
## A 第四轮整改与自检

2026-12-03，A 按 B 第三轮复核继续处理 CR-003。开工前核对 B 记录的 43 个第一方输入、问题单、任务单及上一轮交接身份。本轮将逐层阴影编码纳入 Renderer 正式目标，普通受光、投射物深度和 SSR 历史比较使用相同的 GPU 交付值。CPU 规划继续按双精度确定覆盖、灯组和投射物。历史核对实际灯身份、子视图及投射物，再比较 FP32 查询矩阵、三段原点、近远面、级联过渡和接收偏移。有投射物的层还比较深度写入矩阵的齐次 Z。 [B 的原始反例](../../../../build/d14-t04/b-recheck-3/point-precision.log) · [Renderer 构建入口](../../../../Engine/CMakeLists.txt#L214) · [共用编码与比较](../../../../Engine/Renderer/Lighting/ShadowSampling.cpp#L37) · [正常绘制消费者](../../../../Engine/Renderer/Draw/StaticDraw.cpp#L1746) · [本轮整改差异](../../../../build/d14-t04/a-correction-4/from-b.diff)

| 对照 | A 的实际检查与结果 |
|---|---|
| B 的点光微调与有效距离 | 1.125→1.125000001 m 时，实际 FP32 近远面仍为 0.0010986328125 m 和 1.125 m，六面投影、偏移和两项投射物均相同。变化首帧 10024 读取 10023 并执行一个追踪 Pass。收紧到 0.55 m 时，10026 导出两项、前驱和追踪 Pass 均为零，10027 才读取 10026。关闭 SSR 后，同位姿 331,884 个 HDR 像素、对应主 D32 及六面共 1,572,864 个 D32 样点逐项一致。0.55 m 对照有 868 个 HDR 像素的 RGB 通道差值超过 0.01。 [B 夹具及正反对照](../../../../build/d14-t04/a-correction-4/point-precision.log) |
| 写深度与投射物边界 | 距离从 1.125000030 m 改为 1.125000031 m，原生读回的 2560 字节查询缓冲完全一致，第一面的光栅常量只有齐次 Z 变化一个 FP32 间隔。该帧 10029 重新建史，10030 读取 10029。把一个平面置于点光投射物的筛选边界后，1.125→1.125000001 m 又出现投影、偏移和查询相同、投射物从 2 增至 3 的情况，10040 重新建史，10041 读取 10040。 [实际缓冲与回执](../../../../build/d14-t04/a-correction-4/point-precision.log) · [边界夹具](../../../../build/d14-t04/a-correction-4/PrecisionControls.inc) |
| 聚光与既有阴影质量 | 原生查询缓冲确认聚光为一层，近似距离编辑接续原票据，0.55 m 建史后恢复追踪。方向级联、未用或经 FP32 舍入等效的权重、诊断往返、有效滤波，以及移动时收紧或反向放宽距离与层预算的回放均通过。 [聚光](../../../../build/d14-t04/a-correction-4/spot-precision.log) · [级联分段](../../../../build/d14-t04/a-correction-4/compound.log) · [诊断与滤波](../../../../build/d14-t04/a-correction-4/shadows.log) · [移动距离](../../../../build/d14-t04/a-correction-4/moving-limit.log) · [灯组预算](../../../../build/d14-t04/a-correction-4/moving-budget.log) |

最终 Debug、Release 正式构建和各自三次 poll 隐藏启动通过。六组原生回放使用最终 Release 库、Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0、驱动 32.0.101.6129。实际读取的查询和写深度缓冲按相应 Pass 的 Readback 出口及接受票据定位。回放前后核对 45 个代码与声明输入、827 个产品和 58 项夹具输入。三条受光路径、双 View 与失败前缀复用 B 第三轮记录，CR-007 冷包与热候选沿用 B 第二轮签回，组合性能归 D14-T05。A 建议按 X 档复核 CR-003。5.5 待 B 签收，随后由 A 完成 6.1、6.2。 [运行入口](../../../../build/d14-t04/a-correction-4/Run.ps1) · [输入身份与逐组回执](../../../../build/d14-t04/a-correction-4/handoff.json) · [当前问题单](review-signed.md)

<a id="b-recheck-4"></a>
## B 第四轮整改复核与签收

2026-12-03，B 签收 `v2.0@24d6823df7a5f45d30b45fd118fefb148e32c8dd` 上清单所列工作区版本。点光等价距离编辑的票据 9600 接续 9599，单面聚光也可接续。实际缩短距离、改变有投射物的写深度偏移或增加投射物均先建史、次帧追踪。六面为空时，相同的偏移变化保持前驱。移动相机时的距离、预算、级联和诊断回归全部通过。CR-001 至 CR-007 全部关闭，5.5 完成。 [签收问题单](review-signed.md) · [输入及原生证据](../../../../build/d14-t04/b-recheck-4/signed-inputs.json)

B 独立运行六组 Release/OpenGL 4.6 回放和一组空影图对照，正式构建与隐藏启动沿用 A 第四轮记录。核对 45 个代码与声明输入，在 3 个第一方文件完善注释，代码与注释均已签收。A 建议 X 档，B 会话记录为 GPT-6.2 Astra、推理级别 `max`，实际 X/Y/Z 档位未获维护者确认。6.1、6.2 由 A 按签收版本执行。 [六组回放](../../../../build/d14-t04/b-recheck-4/runs.json) · [空影图原生回执](../../../../build/d14-t04/b-recheck-4/receipt-empty-point.json)

## 6. 最终验证、规格同步与归档

- [x] 6.1 B 签收后，A 按签收的源码、产品、夹具及适用输入完成最终原生 verify；在本清单记录对应需求、检查身份、实跑/复用与限制。仅在输入变化、检查失败或证据缺口处补跑；影响签收的修正交回 B。 [验证范围](../../../../.agents/skills/physara-verification/SKILL.md)
- [x] 6.2 A 留存问题单、档位建议/实际配置、CR 与双方结论；同步六份 delta，确认现有场景完整及严格校验通过，再按仓库流程归档。核对归档路径与开发计划链接后将 D14-T04 标为完成、D14-T05 标为待规划，最后重置当前问题单。 [工作包入口](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d14-t04)

<a id="final-verification"></a>
## A 最终验证

2026-12-03，A 核对 B 签收的分支、基准提交及其实际工作区。77 个签收文件、45 个代码与声明输入、827 个正式产品、58 个夹具输入和 7 组 B 独立回放的记录及其 SHA-256 均匹配。签收后的代码和注释保持原样。最终验证使用签收的库、着色器包和可执行文件，在独立工作目录运行，各命令、设备输出、退出码及日志摘要已保存。 [签收输入核对](../../../../build/d14-t04/final-verify/signed-intake.json) · [六次原生运行](../../../../build/d14-t04/final-verify/native-evidence.json)

| 合同 | 签收版本的观察结果 |
|---|---|
| 三路径、不透明历史、预曝光 | Forward、Forward+、Deferred 均从透明前的 HDR 与 raw D32 建立配对历史。Low 和 High 在 GPU 上分别读回 2 px / 64 步和 1 px / 128 步，射程均为 3 m。三路镜心置信度约 0.526，+1 EV 对照通过。 [三路径](../../../../build/d14-t04/final-verify/paths.log) |
| View 发布、深度拒绝、粗糙度过滤 | 原生状态回放覆盖相机运动与失效、重投影和双 View 提交失败时保留旧对。显露样点置信度归零，下一次恢复至 0.542。两个尺寸的 Gaussian mip 与参考核吻合，1×1 图仅有一级。 [状态与像素](../../../../build/d14-t04/final-verify/state.log) |
| 阴影生产者与反射前驱 | 点光等价距离编辑后 10066 接续 10065，有效距离变化时 10068 建史、10069 才追踪。有投射物的写入偏移变化触发建史，六面为空时 10124 保留 10123。等价对照的 331884 个 HDR 像素与 1572864 个影图深度样点一致，有效对照有 868 个 HDR 像素的通道差大于 0.01。 [点光精度](../../../../build/d14-t04/final-verify/point-precision.log) · [空影图](../../../../build/d14-t04/final-verify/empty-point.log) |

编辑器请求与来源、v1 往返、各向同性基底和分层材质、极近裁剪、容量退路及着色器冷拒绝/热恢复沿用上文相应轮次的原生对照，本次另核实 27 份历史运行日志的摘要。签收后的 Debug、Release 正式产品均以 `--hidden --poll-limit=3` 正常退出。原生像素复测平台为 Windows x64、Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0，驱动 32.0.101.6129。D14 各效果组合压力与独立耗时属于 T05。 [复用证据](../../../../build/d14-t04/final-verify/reused-evidence.json)

A 按架构 8.4、8.6、9.1 核对准备与提交、追踪与过滤、间接光消费者的职责。六份 delta 的 13 条需求、25 个场景均有对应实现与本节或上述验收记录。B 已签收 CR-001 的采样器配对、CR-002 的近面裁剪、CR-003 的阴影兼容性、CR-004 的附件上限、CR-005 的面板状态、CR-006 的无消费上传及 CR-007 的冷包持续拒绝。B 确认代码、注释均通过；最终独立复核的配置和注释范围见上文第四轮签收及问题单。 [View 准备](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp) · [图与路径准入](../../../../Engine/Renderer/Paths/Forward.cpp) · [追踪](../../../../Shaders/ScreenSpace/ReflectionTrace.glsl) · [普通受光消费](../../../../Shaders/Lighting/OpaqueLighting.glsl) · [签收问题单](review-signed.md)

<a id="archive-closeout"></a>
## A 规格同步与归档

2026-12-03，A 将 SSR 建为独立能力，并同步 View 准备、环境照明、Shader 重载、编辑器视口和 v1 场景文档五份主规格。共新增 9 条需求、修改 4 条，原五份规格的 203 个场景均保留，六份主规格合计 216 个场景。变更严格校验通过，全库 49 份主规格严格校验通过。OpenSpec 已将本 change 移入归档，活动列表已移除该条目。 [SSR 主规格](../../../specs/screen-space-reflections/spec.md) · [逐项合并清单](../../../../build/d14-t04/final-verify/spec-merge.json) · [变更校验](../../../../build/d14-t04/final-verify/validate-change.json) · [全库校验](../../../../build/d14-t04/final-verify/validate-specs.json) · [归档回执](../../../../build/d14-t04/final-verify/openspec-archive.json)

完整签收问题单随 change 留存，阅读副本的相对链接已移至归档位置。签收原件的 SHA-256 为 `5a87664613af8b9b567b74bef5274612df90fafc9f625b9f0cec4cc0b80d086c`。开发计划已将 D14-T04 记为完成，D14-T05 进入待规划。归档链接和签收副本核对通过后，当前问题单已由空模板恢复。 [签收问题单](review-signed.md) · [逐字节原件](../../../../build/d14-t04/final-verify/review-signed-original.md) · [工作包状态](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d14-t05)
