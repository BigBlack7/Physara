# Tasks

## 1. 固定源和实例材质

- [x] 1.1 在现有资产导入、图像用途、依赖及固定源报告中接入 transmission。用同一小组 glTF/GLB 验收因子、线性 R、UV1/变换、与 sRGB 共图、图像单独换代及无效果声明。覆盖一个缺失有效 UV、一个标准排斥、同一不支持组合的 required/optional 对照和活动配方，核对拒绝或保留的固定源、槽和原因。达到该组可区分证据后沿已有核心导入验证。 [导入规格](specs/static-gltf-import/spec.md) · [Release 导入回放](../../../../build/d13-t03/assets-Release.log)
- [x] 1.2 在 Scene 有效材质及 v1 读写接入稀疏因子、纹理槽、继承和配方校验。由真实编辑命令与保存、打开入口验证共享源的两个实例、显式 0、继承、撤销重做及旧 v1。分别用可辨识的非法组合编辑和文档恢复证明原状态可继续使用，复用相同输入检验实例活动性。 [实例编辑](specs/editor-domain-edits/spec.md) · [持久化](specs/scene-document-persistence/spec.md)

## 2. 共享表面、逐灯和间接光

- [x] 2.1 接通生成 ABI、静态材质 GPU 编码、槽绑定和片元线性采样。反射核对 CPU/GLSL 的实际字段、数组步幅、有效 UV、纹理与 sampler 资源。以非对称纹理与零、部分、完全透射和纯金属标样分离覆盖、漫反射、镜面、透射、自发光，确认 IOR=0 兼容模式与普通端点均保持有限。 [表面规格](specs/static-surface-evaluation/spec.md)
- [x] 2.2 在共享灯循环实现正背侧、薄壁 GGX BTDF 及相应 visibility。用同一可切灯标样区分方向灯、有限局部灯的背面贡献、前方反射与实际 caster 的接收阴影，沿镜像双面样点验证几何侧；对零与非零透射按同一物理强度、方向、入射余弦及曝光独立复算。核对掠射有限性与有界白炉方向积分，保存能发现重复余弦或基底预算错误的数值证据。 [逐灯规格](specs/punctual-lighting/spec.md) · [能量预算](design.md)
- [x] 2.3 接通粗糙背景与照明环境的替换。在同一组原生场景用可辨 mip 的 odd/offset 图案、留边颜色和已知非对称环境，比较内部、边缘、IOR=1 和 1×1 的有限结果。切换环境和 +1 EV，验证环境强度、预曝光和背景输入各自计入一次，并用匹配的独立过滤与能量参考检查当轮工作域的实际读回。 [背景合成](specs/static-forward-rendering/spec.md) · [环境规格](specs/environment-lighting/spec.md)

## 3. 准备、组图和能力发布

- [x] 3.1 将冻结有效配方送入 Refractive 批次、全灯角色和真实 Shader 准入。核对 OPAQUE/MASK、零效果、普通 BLEND 与 D12 材质、surface-only 和诊断的实际 Draw 及资源需求。用一个具区别性的缺失背景或透射绑定的同 ABI 包验证冷准备及未选热候选的拒绝，再恢复合法包追踪完整代的正常提交和带预算推进。包、布局、资源限额与活跃代及候选代共驻证据一起记录。 [Shader 准入](specs/shader-generation-reload/spec.md)
- [x] 3.2 在共享后段接入真实存活的背景和深度复制、Refractive 绘制及普通 BLEND。采用一组前后遮挡、两块折射面、MASK 阈值、远平面及透明层样点，在正常图中核对背景版本和实际取样用途、完整 D32 复制、原表面 G1/G3/D32 与后段 D32。验证任一写入目标只有合法图角色，普通 BLEND 在上游可通过的位置按后段遮挡合成，无折射 Draw 回到旧资源需求。 [共享颜色](specs/static-forward-rendering/spec.md) · [原始表面](specs/core-gbuffer/spec.md)
- [x] 3.3 用两路 View 检查真实存活工作、容量拒绝、隐藏恢复及接受历史。只让一路新增折射需求，使用一次可定位的资源失败及恢复，核对该路保持旧正常记录、另一路继续交付、真实提交退休和当前尺寸/曝光。结合 1.2 的真实材质编辑，核对冻结内容版本和对应的成功接受边界，重用 T02 对原背景读写和 mip 权限的同合同证据。 [View 规格](specs/view-preparation/spec.md)
- [x] 3.4 在 Physical Inspector 接通覆盖和光学参数的稀疏控件、固定源原因与实际薄壁 profile。沿同一编辑/失败/恢复输入读取两路记录，验收选中实体及 Primitive、固定源、真实颜色角色、Shader 代与票据对齐。用普通 BLEND 和有效诊断作为对照，保留可定位的零效果与不兼容原因。 [Inspector 规格](specs/editor-domain-edits/spec.md)

## 4. A 集成验证与交审

- [x] 4.1 用正式 Windows x64/MSVC Debug、Release 构建及匹配的生成 Shader 包，运行现有隐藏启动入口。用配对的 Release 样点连接前述原生证据，比较 Forward、Forward+、Deferred 的同一冻结输入、曝光、阴影与环境、两份深度和预显示 RGBA16F。透明前核心颜色沿 D11 固定参考的对应容差，折射颜色以各路实际背景及独立算得的局部阴影和能量对照；覆盖和诊断身份逐项核对。记录构建、设备、编译包、输入、票据、原始数据、预期及分项通过范围。出现差异时仅扩大相应检查，达到上述门槛即停止。 [构建入口](../../../../Docs/Build.md) · [三路径基准](../../../../Docs/Performance/ThreePathReference.md#quality)
- [x] 4.2 将开发夹具、脚本及暂存测试数据放在 `build/d13-t03/`，沿正式库和产品入口采集。记录实际运行、输入一致的复用证据和未覆盖范围。登记基准提交以及改动和未跟踪输入、产物及独立复现入口。A 完成本地检查后按覆盖、光照数值、实际图寿命及失败接受风险在问题单给出 B 的档位建议和理由，交由维护者调度。 [验证规则](../../../../.agents/skills/physara-verification/SKILL.md) · [A 交审](#a-handoff) · [审查档位](../../../../Docs/Developments/AgentModels.md#review-tier)

## 5. 独立审查与归档

- [x] 5.1 B 按实际输入独立审查规格、代码、直接消费者及原生证据，补齐本轮第一方文件的有效注释。在同一问题单记录实际模型/档位、范围、复核和稳定编号。首审退回 A，CR-001 至 CR-005 待整改。 [B 首审与历次复核](../../../../build/d13-t03/final-verify/review-signed.md#问题与整改)
- [x] 5.2 A 按 B 的具体问题整改并自检，以实改风险和关联合同选择最小充分复现，提交当前输入、结果与限制供 B 再核。 [第一轮整改](#a-correction-1) · [第二轮整改](#a-correction-2)
- [x] 5.3 B 对整改后的实际代码、注释、输入和结果独立复核，记录结论及最终签收身份。CR-001 至 CR-006 全部关闭。 [B 最终签收](#b-recheck-2)
- [x] 5.4 A 核对 B 签收输入后做最终 OpenSpec 验证和对应的原生复验；相同输入可引用真实配对证据。保存档位、独立复核和最终结果，核对规格合并、开发计划和归档链接，再按既有流程同步规格、归档和复位问题单。

<a id="a-local-verification"></a>
## A 本地验证

2026-11-30 使用 Windows x64、MSVC 14.44、Windows SDK 10.0.26100.0 和 Intel RaptorLake-S Mobile Graphics 的 OpenGL 4.6.0 驱动 32.0.101.6129。正式 Debug、Release 均构建 `Physara` 并通过 `--hidden --poll-limit=3`。两配置分别校验四个 Refractive 产品包及生成 ABI。正式构建使用相同警告门槛和串行 MSBuild，保留间歇性 `C1001` 的失败记录及后续通过记录。 [Release 构建](../../../../build/d13-t03/rebuild-attachment-Release.log) · [Debug 构建](../../../../build/d13-t03/rebuild-attachment-Debug.log) · [Release 启动](../../../../build/d13-t03/hidden-Release.log) · [Debug 启动](../../../../build/d13-t03/hidden-Debug.log) · [原始 C1001](../../../../build/d13-t03/build-Release-C1001-1.log)

| 任务 | 实际结果 |
|---|---|
| 1.1–1.2 导入与实例 | glTF/GLB 的共享图像分别作 sRGB 基色和线性 R 透射，采用独立 UV。有效 UV 缺失、Unlit 排斥及 required BLEND 组合被拒绝，optional BLEND 保留核心配方。单独改写外部图像后发布了新固定源。由编辑、撤销、重做及 v1 保存/打开入口核对两个实例、显式 0、继承、纹理覆盖和失败事务。 [导入](../../../../build/d13-t03/assets-Release.log) · [文档](../../../../build/d13-t03/documents-Release.log) |
| 2.1 表面与 ABI | Material 步幅 704 B，透射因子位于 688 B。View 大小 192 B，背景矩形和最大 mip 位于 160 B 与 176 B。产品包校验及逐片元读回核对独立纹理与 sampler。线性 R 与 0.75 因子得到 0.658824，检验零效、纯金属与兼容 IOR=0 的可辨端点。 [Release ABI](../../../../build/d13-t03/abi-Release.log) · [Debug ABI](../../../../build/d13-t03/abi-Debug.log) · [原生采样](../../../../build/d13-t03/maps-Release.log) |
| 2.2 逐灯 | 方向灯与点光背照得到 0.0325928 与 0.0158691，双面镜像反向观察得到相同方向灯值。真实 caster 使点光透射衰减至 0，三路一致。掠射读回为 0.000462055，独立结果为 0.000462210，白炉方向积分为 0.879154。另验前向反射、零透射及 +1 EV。 [逐灯回放](../../../../build/d13-t03/lighting-Release.log) |
| 2.3 间接光 | 检验带 (0,36) 偏移的 105×65 有效矩形，独立复算相邻 mip 的过滤与粗糙边缘面积。核对 IOR=1 和方形投影的 1×1。环境强度减半、反向旋转与 +1 EV 都通过独立辐亮度对照。边缘 R 由背景 0.0121841 变为含环境的 0.054657，旋转后为 0.342529，+1 EV 后为 0.685059。 [过滤与环境](../../../../build/d13-t03/filtering-Release.log) |
| 3.1 Shader 准入 | 同 ABI 坏包缺少活跃的 `refractionBackground`，冷准备拒绝主路候选且另一 View 接受。热更拒绝未选中的坏角色，恢复后从代 1 切至代 2 并在票据 1218 提交。源码包缓存 226 项、33,533,296 B，限制为 240 项、33,554,432 B。回放逐帧检查原生启动量不超过 1。 [冷包](../../../../build/d13-t03/shader-cold-Release.log) · [热源](../../../../build/d13-t03/shader-hot-Release.log) |
| 3.2 合成与原表面 | 三路同一点的原 D32 和后段 D32 分别为 0.452261 和 0.753769。Deferred 的 G1/G3 保留原不透明面。验证普通 BLEND 的前后遮挡、近远折射、MASK 阈值、远平面覆盖、清漆角色及无存活 Draw 时省去折射分支。原背景读写和 mip 权限沿用 D13-T02 已签收的图与 RHI 合同。 [三路回放](../../../../build/d13-t03/routes-Release.log) · [前置验收](../2026-11-29-add-refraction-background-mips/tasks.md#final-verification) |
| 3.3–3.4 View 与 Inspector | 只有离屏 View 看到活动透射。2816×1760 能容纳普通附件，加入实际 HDR mip 与 D32 后超出单路限制。离屏保留内容和正常票据 4，主路提交 5。隐藏后恢复至 7，以当前因子和曝光采样，曾保留的对象仍可按原票据读取。Base Color 诊断获得自己的票据 8，并可查回旧正常折射记录。由实际编辑命令、固定源和 View 回执核对 Inspector 使用的字段及身份。 [双路回放](../../../../build/d13-t03/views-Release.log) · [Debug 双路](../../../../build/d13-t03/views-Debug.log) |
| 4.1 三路集成 | 透明前核心颜色满足 D11 混合表面容差。冻结环境、曝光与六层点光影图后，三路接受票据 877–879 的预显示 HDR 样点均为 (0.115356, 0.0456238, 0.0911865)，两份 D32 均为 0.703518 和 0.753769。背景读回在同一容差内，实际 Shader 为 IBL + Shadows 角色。 [Release 汇总](../../../../build/d13-t03/replay-Release.log) · [Debug 汇总](../../../../build/d13-t03/replay-Debug.log) |

回放复用 D13-T02 已登记的会话入口。隔离的 Runtime 副本添加匹配票据的图出口及读回观察，Renderer、RenderGraph、Scene 和 RHI 链接对应正式库。覆盖范围为本机 OpenGL、单样本配置和已登记的样点。Inspector 通过真实编辑事务、视口回执及控件接线核查；人工逐控件交互、其他设备和性能采样未运行。 [准备入口](../../../../build/d13-t03/PrepareProof.py) · [编译入口](../../../../build/d13-t03/CompileProof.ps1) · [回放入口](../../../../build/d13-t03/RunProof.ps1)

<a id="a-handoff"></a>
## A 交审

建议 B 采用 X 档，GPT-6.2 Astra `xhigh`。独立复核需把镜面/BTDF 的能量分配、两份深度的图版本、双 View 独立预算和完整 Shader 代的接受记录对应到同一冻结输入。基准为 `v2.0@cf06c022fb1371563bd4ce3d6fb2e50e579c9feb`。 [签收问题单](../../../../build/d13-t03/final-verify/review-signed.md) · [输入与产物清单](../../../../build/d13-t03/handoff.json) · [审查档位](../../../../Docs/Developments/AgentModels.md#review-tier)

<a id="a-correction-1"></a>
## A 第一轮整改

CR-001 至 CR-005 的整改与自检已登记在原问题单，待 B 复核。两方向图池压力、共享冷上传和恢复使用正式 Runtime。表面预览使用隔离的固定尺寸输入及图回执观测。逐灯及源码重编沿用正常 Shader 准备和 View 接受路径，HDR 读回按对应提交票据观测。 [各项证据](../../../../build/d13-t03/final-verify/review-signed.md#问题与整改) · [本轮工作区和产物清单](../../../../build/d13-t03/a-correction-1/handoff.json)

正式 Debug、Release 构建、隐藏启动及两配置下四个折射产品包的现有 ABI 核验均通过。本轮通过 Release 7 项、Debug 5 项原生回放。Debug 冷包曾在 Intel OpenGL 调用链耗尽栈，抽出失败恢复的旧色与状态物化后，同配置下冷包保留旧主路并交付离屏路。原生覆盖本机 OpenGL 单样本，UI 统计口径按源码和产品目录核查。 [Release 汇总](../../../../build/d13-t03/a-correction-1/replay-Release.log) · [Debug 汇总](../../../../build/d13-t03/a-correction-1/replay-Debug.log) · [Debug 初始栈回溯](../../../../build/d13-t03/a-correction-1/stack-Debug.log) · [复现入口](../../../../build/d13-t03/a-correction-1/Run.ps1)

## B 第一轮整改复核

CR-001 至 CR-005 已独立复核通过。新增 CR-006 [P2]：离屏折射使合图超限后，单独提交的主路继续沿用双路图的预览容量占位。48 MiB 池下交替请求离屏，主路在相同输入上分别交付 0 和 2,362,752 B 的深度预览。待 A 整改后复核，5.3 保持开放。 [签收问题单](../../../../build/d13-t03/final-verify/review-signed.md#问题与整改) · [B 原生对照](../../../../build/d13-t03/b-recheck-1/preview-split.log)

<a id="a-correction-2"></a>
## A 第二轮整改

CR-006 在实际组合变化后重新准入主路预览。保留合图拒绝的原顺序及离屏原因。每个组合最多执行一次无预览重试。48 MiB 原生交替对照中，离屏保留旧票据，主路每次接受都交付 2,362,752 B 的深度预览。主路自身带预览超限时，普通色正常提交，选中容量占位。缩小渲染画布后恢复预览。 [交替对照](../../../../build/d13-t03/a-correction-2/preview-split-Release.log) · [主路超限与恢复](../../../../build/d13-t03/a-correction-2/preview-too-large-Release.log)

正式 Debug、Release 构建和隐藏启动通过。每种配置在本机 Intel OpenGL 单样本运行 4 项定向回放，包含 CR-001 的两种交付方向与共享冷上传。交替对照和单路回放使用正式 Runtime，主路超限回放只在隔离 Runtime 增加 UI 原因观测。CR-006 待 B 复核。 [Release 汇总](../../../../build/d13-t03/a-correction-2/replay-Release.log) · [Debug 汇总](../../../../build/d13-t03/a-correction-2/replay-Debug.log) · [本轮输入与产物](../../../../build/d13-t03/a-correction-2/handoff.json)

<a id="b-recheck-2"></a>
## B 第二轮复核与签收

2026-11-30，B 签收 `v2.0@cf06c022fb1371563bd4ce3d6fb2e50e579c9feb` 及本轮工作区。CR-001 至 CR-006 均已关闭，代码和注释验收通过。A 建议 X 档，维护者调度独立 B 会话；实际模型子型号、推理级别及档位待维护者确认。任务 5.4 由 A 接续。 [签收问题单](../../../../build/d13-t03/final-verify/review-signed.md#本轮验收与留存) · [最终工作区与产物 SHA-256 清单](../../../../build/d13-t03/b-recheck-2/signed-inputs.json)

| 复核范围 | B 独立观察 |
|---|---|
| CR-006，拆为主路后的可用预览 | 原反例链接本轮重新编译的正式 `Runtime/Frame.cpp`。48 MiB 池中，离屏维持票据 3；带离屏请求的主路票据 5、6、8 和仅主路的 7、9 均交付 2,362,752 B 的预览。双配置回放还确认拆分时仅有两次合图拒绝。 [原反例](../../../../build/d13-t03/b-recheck-2/reference-Release.log) · [Release](../../../../build/d13-t03/b-recheck-2/preview-split-Release.log) · [Debug](../../../../build/d13-t03/b-recheck-2/preview-split-Debug.log) |
| CR-006，主路自身的容量边界 | 2048×1280 时，第三次拒绝来自主路加预览，主色仍正常提交，预览选择池容量占位。缩至 1600×1000 后，主色与 6,400,000 B 预览同票据交付。 [Release](../../../../build/d13-t03/b-recheck-2/preview-too-large-Release.log) · [Debug](../../../../build/d13-t03/b-recheck-2/preview-too-large-Debug.log) |
| CR-001 双向单路交付 | 48 MiB 和 32 MiB 两个对照分别保住主路和离屏路。胜出路各执行 5 笔共享冷写入，读到红色标样；压力解除后双路重新接受。 [Release 主路](../../../../build/d13-t03/b-recheck-2/pool-Release.log) · [Release 离屏](../../../../build/d13-t03/b-recheck-2/pool-main-Release.log) · [Debug 主路](../../../../build/d13-t03/b-recheck-2/pool-Debug.log) · [Debug 离屏](../../../../build/d13-t03/b-recheck-2/pool-main-Debug.log) |

CR-002 的 34 MiB Shader 热重载共驻与坏包保代、CR-003 的单路折射与预览累计预算、CR-004 的逐灯可见性及 CR-005 的 84 个不透明扩展角色计数沿用第一轮 B 复核结果。第二轮检查覆盖本机 Intel OpenGL 4.6、驱动 32.0.101.6129、单样本。Debug 和 Release 各执行以上四项，加上 B 重新编译的 Release 原反例共九次。正式应用构建和隐藏启动引用 A 的匹配记录。B 补注确认了预览拒绝的作用范围及换组时的诊断顺序。 [A 第二轮证据](#a-correction-2) · [B 第一轮热源回放](../../../../build/d13-t03/b-recheck-1/reload-Release.log)


<a id="final-verification"></a>
## A 最终验证

2026-11-30 核对 B 签收清单的 418 个不同路径。分支、基准、空索引、47 个修改文件及 19 个新增文件均匹配。B 最后一轮正式源码的变化为 Runtime 的一行重试注释，去掉该行后的字节与 A 第二轮清单一致。Windows x64/MSVC Debug 和 Release 正式重编 Physara，两种配置的构建及 --hidden --poll-limit=3 均返回 0。每种配置的 121 个产品包和 23 个正式库仍与签收身份一致，重新链接的可执行文件和签收二进制分别留存身份。 [B 输入核验](../../../../build/d13-t03/final-verify/signed-inputs-check.json) · [正式产物](../../../../build/d13-t03/final-verify/final-product-identities.json) · [Debug 构建](../../../../build/d13-t03/final-verify/build-Debug.log) · [Release 构建](../../../../build/d13-t03/final-verify/build-Release.log)

| 本轮重放 | 实际结果 |
|---|---|
| 预览准入与恢复，共 4 次 | 两配置以签收后的正式 Runtime 重放 48 MiB 池的交替请求。带离屏请求和仅主路的正常主色均交付 2,362,752 B 深度预览。带离屏请求有两次合图拒绝，离屏保持旧票据。使用只增加原因观测的 Runtime 副本复验主路自身超限。2048×1280 时接受普通颜色、选择池容量占位，1600×1000 时接受 6,400,000 B 预览。 [两配置回放](../../../../build/d13-t03/final-verify/replay.log) · [复现入口](../../../../build/d13-t03/final-verify/Replay.ps1) |
| 固定源与场景文档，Release 各 1 次 | 用当前正式库核对 glTF/GLB、共享图源的两种采样语义、UV1 变换及外部图像换代。有效 UV 缺失、标准排斥、required 活动 BLEND 被拒绝，optional 活动 BLEND 保留核心配方。场景 v1 核对真实编辑、显式 0、撤销重做、保存重开、旧文档默认和非法恢复。 [导入](../../../../build/d13-t03/final-verify/spec-replay/assets-Release.log) · [文档](../../../../build/d13-t03/final-verify/spec-replay/documents-Release.log) |
| 贴图、过滤和双 View，Release 各 1 次 | 当前签收 Shader 包的线性 R 调制得 0.658824，兼容 IOR=0 和零镜面权重的剩余量为 1。105×65 偏移矩形、1×1、背景过滤、环境转动及 +1 EV 通过独立对照。三路在 IBL + Shadows 样点的 HDR 均为 (0.115356, 0.0456238, 0.0911865)，原 D32 和后段 D32 均为 0.703518 与 0.753769。2816×1760 离屏拒绝保留票据 4，主路提交 5，离屏随后以当前输入恢复到 7，诊断另记票据 8。 [贴图](../../../../build/d13-t03/final-verify/spec-replay/maps-Release.log) · [过滤与三路](../../../../build/d13-t03/final-verify/spec-replay/filtering-Release.log) · [双 View](../../../../build/d13-t03/final-verify/spec-replay/views-Release.log) |

| 规格 | 对应实现及验收 |
|---|---|
| [静态 glTF 导入](specs/static-gltf-import/spec.md) · 3 条需求，3 个新增场景 | 固定源负责解析、有效 UV、依赖和局部能力报告。该轮导入回放覆盖薄壁的各项初始校验和文件换代，已有不透明扩展场景沿 D12 验收。 [固定材质解析](../../../../Engine/Asset/GltfData.cpp#L326) · [D12 回归](../2026-11-29-verify-opaque-material-combinations/tasks.md#local-capability-results) |
| [实例编辑](specs/editor-domain-edits/spec.md) · 1 条需求，2 个新增场景 | 沿原事务编辑及退回稀疏覆盖。Inspector 区分固定源与实例，并使用选中目标的接受回执。用文档和双路回放核对真实覆盖、模式、正常角色与诊断票据，控件接线由源码核对。 [材质事务](../../../../Engine/Scene/SceneMaterial.cpp#L319) · [Inspector](../../../../Editor/Panels/PhysicalInspector.cpp#L445) |
| [场景文档](specs/scene-document-persistence/spec.md) · 1 条需求，2 个新增场景 | Scene 文档的 v1 编解码保存稀疏因子及独立纹理槽，读取旧文档沿源合成，非法组合由正常恢复入口拒绝。 [读取](../../../../Editor/Session/SceneDocumentRead.cpp#L388) · [写入](../../../../Editor/Session/SceneDocumentWrite.cpp#L118) |
| [表面求值](specs/static-surface-evaluation/spec.md) · 1 条需求，2 个新增场景 | 材质路径从有效属性及槽绑定取得透射。当前贴图回放配合匹配包的反射及背照证据核对透明端点、覆盖、纯金属、有限 IOR 和镜面预算。 [静态批次路由](../../../../Engine/Renderer/Draw/StaticDraw.cpp#L318) · [表面求值](../../../../Shaders/Material/CoreSurface.glsl) |
| [逐灯](specs/punctual-lighting/spec.md) · 1 条需求，1 个新增场景 | 在共享逐灯循环内分几何侧和波瓣可见性，再查询对应可见性并计算背面 BTDF。复用匹配的方向光、点光、镜像、真实阴影、掠射和白炉读回，方向灯为 0.0325928，点光被遮挡时贡献为 0。 [逐灯求值](../../../../Shaders/Lighting/Punctual.glsl#L86) · [Release 逐灯](../../../../build/d13-t03/a-correction-1/lighting-Release.log) |
| [环境光](specs/environment-lighting/spec.md) · 1 条需求，1 个新增场景 | 采样 mip 与边缘覆盖份额由实际背景矩形决定。照明环境补齐缺少的背景后，共用一次基底透射预算。当前 Release 过滤回放分离边缘、环境强度、朝向和曝光。 [薄壁取样](../../../../Shaders/Lighting/Transmission.glsl) |
| [颜色合成](specs/static-forward-rendering/spec.md) · 2 条需求，2 个新增场景 | 统一在天空后生产不可变背景，并在独立 D32 上绘制合格折射，结束后排序 BLEND 只读该深度。匹配的三路覆盖回放保留旧 D32 和 GBuffer，观察前后遮挡、MASK 孔、远平面和无 Draw 的分支裁剪。当前过滤回放核查三路 HDR、背景复用和两份深度。 [后段声明](../../../../Engine/Renderer/Paths/Forward.cpp#L2455) · [覆盖回放](../../../../build/d13-t03/a-correction-1/routes-Release.log) |
| [核心表面](specs/core-gbuffer/spec.md) · 1 条需求，1 个新增场景 | 透明前 D32 及 Deferred G1/G3 仍由上游表面生产，在对应票据上和独立后段深度成对检查。 [D32 复制](../../../../Engine/Renderer/Paths/Forward.cpp#L2439) · [B 三路复核](../../../../build/d13-t03/b-recheck-1/routes-Release.log) |
| [Shader 代](specs/shader-generation-reload/spec.md) · 1 条需求，1 个新增场景 | 按正常角色准入四个折射产品包，冷包与未选热候选缺失背景绑定时拒绝，候选完整后才按预算发布。复用两个配置的 ABI，以及 34 MiB 缓存下的活跃代、候选代和当前产品身份匹配的回放。 [资源对校验](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp#L440) · [ABI](../../../../build/d13-t03/a-correction-1/abi-Release.log) · [冷包](../../../../build/d13-t03/a-correction-1/shader-cold-Debug.log) · [热更](../../../../build/d13-t03/a-correction-1/reload-Release.log) |
| [View 准备](specs/view-preparation/spec.md) · 1 条需求，2 个新增场景 | 按实际批次及选路核算单路附件和合图预算，本次选路的预览限制随组合转换重新求值。旧输出、拒绝原因和胜出路的共享上传按各自角色与票据结算。 [Runtime 准入](../../../../Runtime/Frame.cpp#L1628) · [双向提交复核](#b-recheck-2) |

13 条新增或更新需求的实现与设计合同已对应。17 个新增场景有上述原生回放、独立 B 验收和受影响消费者的配对证据，20 个随更新需求保留的场景沿原合同核对。静态输入、有效配方、预曝光域、两份深度、View 接受和 Shader 代均沿既有模块所有权与限制。最终 OpenSpec 1.13.2 严格校验通过。原生范围为本机 Intel RaptorLake-S Mobile OpenGL 4.6.0 驱动 32.0.101.6129 的单样本配置。人工逐控件操作、其他设备和性能采样未运行。 [设计](design.md) · [严格校验](../../../../build/d13-t03/final-verify/openspec-change-validation.json)

<a id="archive-closeout"></a>
## 规格同步与归档

- 同步 10 份主规格，新增 9 条需求、更新 4 条需求。签收增量的 17 个新增场景写入主规格，既有场景保留。逐项比对归档增量后，45 份主规格通过 OpenSpec 1.13.2 严格校验。 [增量合并](../../../../build/d13-t03/final-verify/spec-merge-apply.json) · [归档后比对](../../../../build/d13-t03/final-verify/spec-merge-archived.json) · [主规格校验](../../../../build/d13-t03/final-verify/openspec-post-archive-validation.json)
- B 已关闭 CR-001 至 CR-006，代码和注释验收通过。CR-001 对应双路独立接受与共享冷上传，CR-002 对应源码候选共驻和失败保代，CR-003 对应折射与预览统一计费，CR-004 对应逐灯可见性，CR-005 对应不透明扩展角色计数，CR-006 对应选路变化后的预览重新准入。B 注释覆盖固定源、Scene/Editor、Renderer/View/Runtime、Shader 构建与 GLSL。A 建议 X 档（GPT-6.2 Astra xhigh），B 的实际模型子型号、推理级别和档位待维护者确认。问题单保留签收原件和重接归档链接的阅读版。 [签收记录](#b-recheck-2) · [签收问题单](../../../../build/d13-t03/final-verify/review-signed.md) · [签收原件](../../../../build/d13-t03/final-verify/signed-source/Docs/CodeReview.md)
- 2026-11-30 按 spec-driven 归档，15 项任务完成，当前问题单按模板复位。开发计划登记 D13-T03 验收完成，D13-T04 的前置已满足。原生回放及临时证据位于对应工作包的 build 目录。 [归档回执](../../../../build/d13-t03/final-verify/openspec-archive.json) · [当前阶段](../../../../Docs/Developments/Developments.md#current-stage) · [D13-T04](../../../../Docs/Developments/D12-D13-Materials.md#d13-t04)

