# Tasks

## 1. 导入组合与固定源事实

- [x] 1.1 更新 Asset 的实际支持报告。分别保留文件声明、所选场景通过校验的固定源材质、无活动响应及局部省略原因。用一份双 scene glTF 标样走 `RequestModel`，在活动场景同放合法组合与 optional 降级材质，核对固定材质/Primitive 定位、只用于另一 scene 的声明及失败复载仍可读的前版。glTF/GLB 共用的既有检查可按完全相符的输入复用。 [组合与报告规格](specs/static-gltf-import/spec.md)
  - 实际验证 `combination-assets` 通过。glTF/GLB 两份固定记录均区分选中场景的局部支持与仅声明的 Unlit。显式打开另一 scene 验证其独立支持，失败同路径复载固定保留 revision 1。 [Asset 与实例事务回放](../../../../build/d12-t06/combination-assets.log)
- [x] 1.2 复用已采纳的排斥、源回退次序及 Scene 有效材质校验。沿同一标样以更换声明和因子构造标准排斥、required 拒绝及 optional 降级，覆盖缺省清漆与 Unlit、薄膜与旧 specular-glossiness、清漆与正强度各向异性加薄膜的优先序、sheen 与活动/零效果薄膜。核对相应材质定位、保留的响应和专用槽依赖，及所选场景有多个合法材质时各自可用。旧单扩展值域、UV/切线与透明边界使用身份匹配的证据。 [组合判定](design.md#1-用现有有效材质条件约束组合)
  - 同一次回放覆盖空清漆与 Unlit、薄膜与旧 specular-glossiness、两种 required 组合拒绝、optional 的保留层顺序及独有槽依赖、sheen 与合法零薄膜。 [Asset 与实例事务回放](../../../../build/d12-t06/combination-assets.log)
- [x] 1.3 在现有实例事务中核对显式零、恢复继承及相反图层触发的非法编辑。复用两个固定同源的目标与同一合法 v1 标样，确认一方的实际变化不影响另一方，拒绝保留原值和编辑历史。若改动触及恢复边界，用一次 v1 存开对照证明校验一致。 [有效材质与编辑合同](../../../../Docs/Architecture.md#physical-inputs) · [编辑器规格](specs/editor-domain-edits/spec.md)
  - 同源双实例回放通过。显式零、冲突拒绝之后的撤销、重做及清除均归属对应实例。 [Asset 与实例事务回放](../../../../build/d12-t06/combination-assets.log)

## 2. 产品变体与事务准入

- [x] 2.1 对账产品变体、生成 ABI 和实际原生限额。核对七组各 12 个扩展角色、当前 117 个产品包、656 B 材质行及薄膜偏移，登记反射和设备实测各活动阶段及合计的 texture/sampler 对、UBO 和 SSBO 使用及限额。核对最重的联用色、共享表面/覆盖配方和实际链接，重复角色使用已有匹配记录。构建 Windows x64 Debug、Release 并各运行正式程序的有界隐藏启动，记录包和可执行文件身份。 [有限角色规格](specs/shader-generation-reload/spec.md) · [构建入口](../../../../Docs/Build.md#构建)
  - 正式 Debug/Release 构建及隐藏启动通过。116 个 Renderer 角色与 1 个 EditorUi 包，每种配置共 117 包。84 个扩展色角色通过设备配方检查，最大 FS texture/sampler 对为 sheen + clearcoat 的 16/32，合计 16/192。UBO 峰值为 VS 1/14、FS 4/14、合计 5/70，SSBO 为 3/16、7/16、10/80。材质行 656 B，薄膜偏移 640 B。 [绑定记录](../../../../build/d12-t06/combination-admission.log) · [Release 构建](../../../../build/d12-t06/product-Release.log) · [Debug 构建](../../../../build/d12-t06/product-Debug.log)
- [x] 2.2 将候选变化的 IOR/specular 和清漆纳入现有分步设备绑定准入。先保有实际提交的旧组合代，以本地 SourceReload 触发一个真实编译失败及一个可到达的未选扩展角色绑定拒绝。后者可以复用相符的输入，须覆盖本轮新纳入角色的设备边界。修复后以同场正常票据检查完整代发布，登记活动/候选共驻字节、条目、每步原生额度和角色原因。交叉核对失败期间旧代继续提交、配对资源身份和独立表面准备。 [代发布设计](design.md#3-用同一目录执行冷准备和代发布) · [T05 双代记录](../2026-11-29-add-iridescence-material-profile/tasks.md#final-verification)
  - Windows x64 Release，Intel RaptorLake-S OpenGL 4.6。真实 SourceReload 的代码错误及编译成功后未选 IOR/specular 角色的 49/32 片元采样对拒绝均保留完整旧代。修复后正常接受新代。失败和恢复过程中 CPU 包峰值为 227 项、33,427,016 B，单步原生准入最多 1 项。独立 OPAQUE/MASK 表面在颜色缺包时仍交付真实覆盖。 [事务回放](../../../../build/d12-t06/combination-reload.log) · [独立表面验证](../../../../build/d12-t06/film-fault.log)

## 3. Renderer 与编辑器状态

- [x] 3.1 从现有封存 Draw 与 View 准备和接受记录交付组合身份。以一个参与清漆与薄膜的 IOR/specular 实例和一个变换基色 Unlit 实例确认实际角色及同一提交的适用范围，核对准备中、当前未参绘或仅诊断时的状态。使用另一 View 或另一个同源实例的正常票据作身份负对照，保持只读记录在现有路径中复用。 [事实发布设计](design.md#2-在已有所有者发布能力事实)
  - 由正常接受票据核对三路核心、Unlit、薄膜/清漆与 IOR/specular 基底。联用各层查询得到同一程序及票据，错误模型 revision 无命中。诊断保留原正常颜色身份。 [正常图回放](../../../../build/d12-t06/combination-routes.log)
- [x] 3.2 在 Inspector 与现有 Renderer 面板显示固定源支持或降级、实例请求、当前设备与路径的准备原因，以及相符的接受票据和 Shader 代。用 1.1、2.2 和 3.1 的输入从正常界面核对选中目标、实际组合、旧代可用、新代失败和成功恢复。一次合法零值或覆盖编辑及一次表面或阴影诊断足以验证面板遵循正常颜色确认，面板显隐沿用已有只读合同。 [编辑器规格](specs/editor-domain-edits/spec.md)
  - 用实际 Inspector 控件输出核对原源组合、Pending 与诊断。Renderer 统计显示 84 个扩展角色，失败时保留 Active 2 并报告原生限额，恢复后显示 Active 3。 [Inspector](../../../../build/d12-t06/native/combination-accepted.txt) · [等待](../../../../build/d12-t06/native/combination-pending.txt) · [诊断](../../../../build/d12-t06/native/combination-diagnostic.txt) · [失败面板](../../../../build/d12-t06/native/combination-reload-failed-panel.txt) · [恢复面板](../../../../build/d12-t06/native/combination-reload-recovered-panel.txt)

## 4. A 本地组合与阶段出口核对

- [x] 4.1 执行同一冻结合法混合场景的三路径原生回归。Direct、仅环境贡献的 Physical、有影图的 Physical 三组均匹配相机、栅格、曝光、真实灯及环境。使用有限同场标样覆盖适用色家族，按有效色层变化核对各向异性 IBL 方向、清漆下 sheen 与发射、薄膜与清漆、IOR/specular 基底及 Unlit；至少对每项新增组合用一个能揭示缺层的对照或复用同输入验收。保存匹配票据的 HDR、D32、影图和参考图，按预登记的色值和几何判据复算。 [组合回归设计](design.md#4-用同一冻结场景证明叠层和遮挡) · [三路径画质基准](../../../../Docs/Performance/ThreePathReference.md#quality)
  - Direct、仅 IBL、带影图的 Physical 的每组内，Forward 和 Forward+ 的 RGBA16F 逐位一致。三路各有 47,355 个扩展像素及 4,216 个 Unlit 像素逐位一致，核心最大误差 3.8147e-5。分别改变 IOR/specular、sheen、薄膜厚度和倾斜面各向异性方向取得可分辨的 IBL 对照。发射强度和外层透过率符合独立预期。 [读回复算](../../../../build/d12-t06/route-proof.json)
- [x] 4.2 在 4.1 同场回放中检查活动扩展与核心前后遮挡、UV1 变换 MASK 的孔洞、Unlit 和稳定等深胜出。核对 Deferred G1/G3、最终覆盖、主深度、配对影图和 SurfaceAux 对应的可见颜色。沿 1.3、3.2 的实例编辑核对正常接受的有效内容变化及历史前驱资格。若代码改变相应所有权或路径准入，用 T05 已有回放核对实际受影响的同帧回退、合批或驻留边界。 [现有 SurfaceAux 与历史合同](../../../../Docs/Architecture.md#opaque-shading) · [三路径增量规格](specs/view-preparation/spec.md)
  - 主 D32 及实际 10 层影图逐位匹配。Deferred 的 G1、G3、MASK 孔洞、前层核心和等深胜出符合解析样点。PCF 开关对照有 33,386 个像素的红分量下降，深度和 G3 不变。编辑后的首张正常颜色无历史前驱，诊断不更新受光票据。 [三路径数据](../../../../build/d12-t06/native) · [数值判据](../../../../build/d12-t06/RouteProof.py)
- [x] 4.3 在本 change 落下按材质行的能力/证据表，记清可用配置、排斥或降级、图像与原始读回、证据身份及覆盖局限。对 T01 至 T05 已验收的导入、ABI、直接光、IBL、覆盖和历史边界记录本轮运行或可追溯复用。只把具备本轮或匹配证据的组合写入用户入口，更新现有构建说明相关能力段落及开发计划的待审状态、change 引用。核对各处链接、实际用语和 `openspec validate verify-opaque-material-combinations --strict`。 [开发计划](../../../../Docs/Developments/D12-D13-Materials.md#d12-t06) · [验证范围](../../../../.agents/skills/physara-verification/SKILL.md)
  - 能力表和实际证据见下方本地验收记录。用户入口及当前阶段已链接该 Change，OpenSpec 严格校验、相关路径和锚点核对通过。 [构建说明](../../../../Docs/Build.md#cpu-资产导入) · [开发计划](../../../../Docs/Developments/Developments.md#current-stage)

## 5. 独立审查、整改与签收

- [x] 5.1 Agent A 登记待审版本、相关工作区输入、实际命令与检查身份、局限和风险。将合法/不支持组合、颜色准备与实际票据、失败旧代保活的复核入口交给维护者。根据本轮实际跨模块或原生证据难度，在 `Docs/CodeReview.md` 给出 X/Y/Z 档和具体依据。交接时保留 B 的任务未勾选。 [当前问题单](#independent-review) · [B 分级依据](../../../../Docs/Developments/AgentModels.md#review-tier)
  - 待审基准、工作区 diff、正式产品、标样、实际原生结果和局限已登记。A 建议 X 档 GPT-6.2 Astra `xhigh`，重点核对可选组合省略、实际 Draw/票据归属、未选 Shader 原生拒绝与旧代连续提交。 [当前问题单](#independent-review) · [SHA-256 交接](../../../../build/d12-t06/handoff.json)
- [x] 5.2 Agent B 在独立会话按本 change、架构合同及直接消费者审查。复核实际输入和组合、Shader 事务、图及面板身份，完善本轮第一方文件注释，在问题单登记实际配置、覆盖、结论和稳定 CR 编号。首轮发现 CR-001 至 CR-006，已交 A 整改。 [独立审查约定](../../../../AGENTS.md#review-loop) · [首轮问题与证据](#independent-review)
- [x] 5.3 Agent A 按 CR 逐项整改和自检，登记实际改动、签名、可复现结果及缺口。在输入变化或独立风险需要时重跑相关原生检查。若该轮无整改项，按实际 B 结论记录。
  - CR-001 至 CR-006 的首轮修正与自检证据已登记，首轮版本已交 B 复核。 [A 整改证据](#a-first-correction) · [当前问题单](#independent-review) · [SHA-256 交接](../../../../build/d12-t06/a-correct-1/handoff.json)
  - A 第二轮完成 CR-003、004、006 的边界整改和定向回放，已交 B 再复核。 [A 第二轮自检](#a-second-correction) · [第二轮 SHA-256 交接](../../../../build/d12-t06/a-correct-2/handoff.json)
  - A 第三轮完成 CR-003、006 的剩余整改和定向回放，待 B 独立复核。 [A 第三轮自检](#a-third-correction) · [第三轮 SHA-256 交接](../../../../build/d12-t06/a-correct-3/handoff.json)
  - A 第四轮完成 CR-007、008 的整改和定向回放，待 B 独立复核。[A 第四轮自检](#a-fourth-correction) · [第四轮 SHA-256 交接](../../../../build/d12-t06/a-correct-4/handoff.json)
- [x] 5.4 Agent B 独立复核最终版改动、原生证据和注释。公开本轮的正确性、可读性与验收结论，所有问题按各自 CR 闭合后签收。整改与复核可反复，A、B 各自只确认所负责的项。 [复核与注释](../../../../.agents/skills/physara-review/SKILL.md#注释覆盖与验收)
  - B 第一次整改复核已完成。CR-001、002、005 通过；CR-003、004、006 的原反例通过，测试图保留期间的请求拒绝、回退路径接受帧的目标跳过说明、零发射强度纹理变换仍需整改。5.4 等待最终版本。 [逐项结论与证据](#independent-review) · [B 边界回放](../../../../build/d12-t06/b-recheck-1/boundary.log)
  - B 第二次整改复核完成。回退票据 8 的三实例归属通过，CR-004 关闭。CR-003 的并行诊断请求仍遮住已发生的颜色拒绝；CR-006 的 AO 和镜面强度槽在源因子为零时仍报变换有效。累计 4 项关闭，2 项待 A 整改。 [逐项结果](#independent-review) · [B 原生复验](../../../../build/d12-t06/b-recheck-2/other-states.log)
  - B 第三次整改复核完成。CR-001 至 CR-006 均通过。新发现 CR-007 记录成功接受 CSM 时误报普通颜色布局等待，CR-008 记录缺源 alpha 时三个仅依赖 A 的槽误报变换有效。两项 P2 待 A 整改，5.4 保持待办。 [本轮验收与留存](#independent-review) · [B 原生对照](../../../../build/d12-t06/b-recheck-3/complements.log)
  - B 第四次复核已签收基准 `24290174f20ae883e4e2f8b9b8e014778b0814bb` 加第四轮整改及 B 注释。CR-007 的 CSM 票据与普通受光拒绝、CR-008 的 RGB/RGBA 仅 A 通道对照全部通过，累计八项关闭。B 在 Intel OpenGL 4.6.0 单采样设备上运行五组 Release 回放，同帧主路与离屏路的失败互换后仍正确归属。B 完善并核对导入、View 与 Runtime 注释，代码正确性、注释可读性均通过。双配置构建与启动引用 A 本轮记录，254 项 Shader 包与生成输入及 57 项画质读回按相同内容复用。A 接续第 6 节。[B 签收清单](../../../../build/d12-t06/b-recheck-4/signed-inputs.json) · [逐项结论、范围与注释](#independent-review) · [双 View 对照](../../../../build/d12-t06/b-recheck-4/parallel-views.log)

## 6. 签收后最终验证与归档

- [x] 6.1 Agent A 比对 B 签收源和正式产物，执行匹配最终版的必要原生 verify。核对阶段出口能力表每行的组合、导入、ABI、Direct/IBL、三路覆盖/历史和参考证据，按同输入复用未受影响的检查。记录实际运行、复用、未覆盖与设备范围，并严格校验 change。 [D12 阶段出口](../../../../Docs/Developments/D12-D13-Materials.md#d12-t06) · [A 最终验证](#final-verification)
- [x] 6.2 留存 A 建议档位、B 实际配置及结论、最终输入与证据和问题单快照。在 B 签收且最终验证通过后同步本次增量并归档，核对四份主规格、归档链接与任务记录一致。 [文档职责](../../../../Docs/Architecture.md#project-docs) · [归档记录](#archive-closeout)
- [x] 6.3 归档后核对开发计划的 D12 出口与 D13 入口，更新阶段状态及归档引用。按 D13 工作包及其架构难点记录下一阶段 A 的 M/N 建议，实际调度由维护者选定。留存证据并核对引用后重置当前审查问题单，按完成结果确认收尾。 [阶段收尾](../../../../Docs/Developments/Developments.md#current-stage) · [A 分级依据](../../../../Docs/Developments/AgentModels.md#development-tier)

测试脚本、标样、故障输入、临时执行工程、原始读回及参考图归 `build/d12-t06/`。记录自制或已获许可的来源、内容摘要、实际命令、构建配置、设备及适用结果。任何局部重采需与同口径接受票据配对。满足各项合同且输入可追溯后停止，失败、输入变化或独立缺口才补采。 [验证和临时输入规则](../../../../.agents/skills/physara-verification/SKILL.md)

<a id="local-capability-results"></a>
## A 本地能力与阶段出口证据

Windows x64，Intel RaptorLake-S Mobile Graphics Controller，OpenGL 4.6.0 驱动 32.0.101.6129。原生回放为 Release、640×480、单样本、VSync 关闭。每组按同一几何、灯、环境与实际接受的工作色票据核对。图像统一使用显示增益 64 和同一压缩曲线，由实际预曝光读回产生。 [Direct 参考图](../../../../build/d12-t06/combination-direct-reference.png) · [IBL 参考图](../../../../build/d12-t06/combination-ibl-reference.png) · [Physical+PCF 参考图](../../../../build/d12-t06/combination-shadow-reference.png)

| 材质行 | A 本轮验证的组合与主要见证 |
|---|---|
| 核心 metallic-roughness | 匹配深度、核心受光资格，经编码和重建后的差异处于既有组内容差。透过 MASK 孔洞见到核心，另有核心覆盖扩展的前后见证。 |
| IOR/specular | IOR 与 specular 同场输入、UV1 镜面色槽，参数变化产生独立响应，Deferred 由 ForwardExtension 输出。独立扩展及 IOR=0 规则引用 T01 的已验收范围。 |
| 清漆 | 清漆和 IOR/specular 同 Draw，独立法线槽。 |
| sheen | IOR/specular 基底上的 sheen，直接光与仅 IBL 的颜色均有同场见证。 |
| sheen + 清漆 | 保持清漆时使 sheen 失效，颜色发生变化。去掉逐灯和 IBL 后，标准发射乘数及清漆衰减的实测比值为 0.97070–0.97135，符合 0.9712 的独立预期。 |
| 各向异性 | IOR/specular 基底上的倾斜面，切线空间方向旋转后 IBL 样点最大分量差 9.16e-5。 |
| 薄膜 | IOR/specular 基底上的 UV1 变换 MASK，孔洞、覆盖、阴影和最终表面旗标配对。 |
| 薄膜 + 清漆 | IOR/specular 基底、薄膜与清漆从同一色角色和 Shader 代确认，厚度变化的 IBL 样点最大分量差 9.06e-5。 |
| Unlit | 变换到 UV1 的已知 sRGB texel，三组照明读回都为约 (0.05838, 0.75, 0.47998, 1)。Deferred 由辅助表面及基色入口交付。 |

所选场景同时包含各自合法的材质时可独立报告。glTF/GLB 回放覆盖标准排斥、清漆与活动各向异性的范围限制、薄膜和活动 sheen 的范围限制、optional 局部降级及零效果声明。旧单项数值边界与参考由各自签收记录承载，正式 Shader 包与 T05 交接的 Debug/Release 共 234 包和 20 份生成输入逐项匹配。本轮未重新采集每种单项极值、各设备配置或 T05 的完整驻留压力矩阵。 [T01](../2026-11-28-add-ior-specular-material-profile/tasks.md#final-verification) · [T02](../2026-11-28-add-clearcoat-material-profile/tasks.md#final-verification) · [T03](../2026-11-28-add-sheen-material-profile/tasks.md#final-verification) · [T04](../2026-11-28-add-anisotropy-material-profile/tasks.md#final-verification) · [T05](../2026-11-29-add-iridescence-material-profile/tasks.md#final-verification)

A 的本地结论按当前实际设备和有限组合给出。独立 B 审查、整改复核及最终 verify 有各自的任务和接受记录。

<a id="a-first-correction"></a>
## A 首轮整改与自检

| 问题 | 当前版本验证结果 |
|---|---|
| CR-001 · 两套 UV 的角色接口 | B 的原包经冷准入和未选候选拒绝，定位独立 IOR/specular 的片元 `vUv1`。旧代 1 继续接受票据 5。相容包发布代 2 后，在同一受光样点的 UV1 票据 9 与 UV0 票据 12 分别读到纯蓝和纯红，活动颜色分量均为 0.0121689。 |
| CR-002 · 镜面槽配对 | B 的原包保留相同活动资源，实际 7 对采样处在 32 对设备限额内。冷与热均拒绝交叉配对，旧代 1 继续接受票据 6。使用独立重新打包的相容角色恢复，正常色和实际票据均来自完整代 2。 |
| CR-003 · View 等待原因 | 通过 Runtime 相同的 View 状态接口重放无 detail 的等待采样。实际 Inspector 同时显示等待状态和原票据 4，继续正常采样后只报告新接受票据 5。 |
| CR-004 · 同源实例跳过归属 | 同一 View 的三个同源实例分别显示正常颜色、实际 BLEND 跳过和视锥外未参绘。错误模型版本无法取得跳过记录，恢复为 OPAQUE 后到票据 6 实际参绘。 |
| CR-005 · 固定源核心回退 | B 标样的 Primitive 0 报告旧 specular-glossiness 的 optional 省略及核心回退，相邻普通材质的 Primitive 1 查无该状态。文件级回退概览保留，声明该扩展为 required 的对照导入拒绝。 |
| CR-006 · 变换活动状态 | 同一清漆变换槽在源因子 0 和 0.75 时分别为 Inactive 和 Validated。两个输入仍解析并校验保留槽的变换，缺少引用 UV1 的对应反例均定位到 Primitive 2 并拒绝。 |

用 B 登记的两个故障包走公开冷角色入口与完整候选准备。恢复在隔离源中用正式构建器生成语义相容且内容身份变化的独立 IOR/specular 包。探针沿注入请求推进原生准备，在实际 View 接受之后读取 HDR。 [冷/热反例与读回](../../../../build/d12-t06/a-correct-1/review-shader-contract.log) · [固定材质、实例和实际面板](../../../../build/d12-t06/a-correct-1/review-assets-inspector.log) · [探针与标样入口](../../../../build/d12-t06/a-correct-1/Prepare.py)

Windows x64 Debug、Release 均完成正式构建与 `--hidden --poll-limit=3` 隐藏启动。两种配置的 234 个正式 Shader 包、20 份选定生成输入逐项匹配首轮 A 交接。Release 用本轮库重链探针，84 个产品扩展角色通过冷准入和设备绑定，最大 FS 采样对为 16/32。 [Debug 构建](../../../../build/d12-t06/a-correct-1/build-Debug.log) · [Release 构建](../../../../build/d12-t06/a-correct-1/build-Release.log) · [冷准入和绑定统计](../../../../build/d12-t06/a-correct-1/combination-admission.log)

重新执行合法组合资产回放与固定混合场景三路径原生回归。Direct、仅 IBL 和 Physical+PCF 各组的 Forward/Forward+ HDR 一致，三路 D32 相同。各组 47,355 个扩展和 4,216 个 Unlit 像素与 Deferred 对应逐字节一致，核心最大分量误差 3.8147e-5，PCF 组的 10 层影图匹配。所对账的 57 份原始读回与首轮 A 交接逐字节一致，材质覆盖、历史前驱及配对控制均通过复算。 [组合资产](../../../../build/d12-t06/a-correct-1/combination-assets.log) · [新接受票据](../../../../build/d12-t06/a-correct-1/combination-routes.log) · [三路径数值判定](../../../../build/d12-t06/a-correct-1/route-proof.json)

重新执行 SourceReload 完整事务。镜面槽各自保持合法配对，未选 `StaticForwardIorSpecularPhysical` 的核心与 DFG 额外采样令片元数量达到 38/32，实际 OpenGL 绑定准入拒绝。编译失败和设备拒绝期间，旧代 2 分别接受票据 982 和 1795。合法源恢复后代 3 接受票据 2682，峰值为 227/232 项、33,427,016/33,554,432 B，单步最多 1 项原生准备。薄膜独立表面回放通过，OPAQUE 保留 4 B 占位输入，MASK 的覆盖和占位输入合计 20 B，合法恢复在 Deferred 接受票据 16。 [文件监视事务](../../../../build/d12-t06/a-correct-1/combination-reload.log) · [Renderer 实际失败面板](../../../../build/d12-t06/a-correct-1/native/combination-reload-failed-panel.txt) · [独立表面](../../../../build/d12-t06/a-correct-1/film-fault.log)

本轮原生回放范围为 Windows x64 Release、Intel RaptorLake-S OpenGL 4.6.0、单采样和 VSync 关闭。Debug 范围为构建及启动。单项波瓣极值及先前驻留压力边界沿用相符的 T01 至 T05 证据。B 的独立复核与签收待进行。 [整改交接清单](../../../../build/d12-t06/a-correct-1/handoff.json)

<a id="a-second-correction"></a>
## A 第二轮整改与自检

| 问题 | 当前版本验证结果 |
|---|---|
| CR-003 · 测试图与路径请求 | View 经正常图接受测试图。启用 IOR/specular 实例后，B 登记的角色包使 Forward+ 拒绝。实际 Inspector 一并显示测试图身份、请求路径、失败原因及角色。此时 View 没有正常颜色回执。改选 Forward 后，面板显示首个正常颜色票据 5。原无详情的等待采样也从票据 4 正常恢复到 5。 |
| CR-004 · 回退计划与选中目标 | 再次请求 Forward+ 后，旧 Forward 路径从票据 7 推进到 8。面板同时显示 Forward+ 拒绝及票据 8 的目标事实。参绘实例有受光回执，被跳过的实例有 BLEND 原因，视锥外同源实例只显示未参绘。 |
| CR-006 · 零发射变换 | 使用 B 的两份 glTF 和同一张发射图。源强度 0 和 1 时，固定材质报告和实际 Primitive 面板分别显示 Inactive 与 Validated。强度为零但同时声明活动基色变换时，整体变换报告为 Validated。缺少发射槽引用的 UV1 时，源强度为零的输入仍在 Primitive 校验处拒绝。 |

三项用例沿真实 Asset 导入、Runtime 提交和 Inspector 绘制入口运行。原来的固定源回退、零清漆、同源实例、无详情等待和合法组合资产用例一并通过。 [B 边界回放](../../../../build/d12-t06/a-correct-2/boundary.log) · [原资产和界面用例](../../../../build/d12-t06/a-correct-2/review-assets-inspector.log) · [组合资产](../../../../build/d12-t06/a-correct-2/combination-assets.log)

正式 Windows x64 Debug、Release 构建及 `--hidden --poll-limit=3` 隐藏启动均通过。正式 Shader 包与选定生成输入共 254 项逐项匹配首轮整改。Shader 准入、换代与三路径的画质验证复用 B 第一次整改复核及 A 首轮的对应证据。本轮实际原生回放范围为 Intel RaptorLake-S OpenGL 4.6.0、Release、单采样与 VSync 关闭，Debug 范围为构建及启动。5.4 待 B 再复核。 [本轮签名清单](../../../../build/d12-t06/a-correct-2/handoff.json) · [已有准入与画质证据](#a-first-correction)

<a id="a-third-correction"></a>
## A 第三轮整改与自检

| 问题 | 当前版本验证结果 |
|---|---|
| CR-003 · 诊断与普通受光准备同时呈现 | 首次接受 Base Color 票据 3，面板标明预览身份以及目标尚无正常颜色回执。保持阴影关闭，请求 CSM 与 Forward+ 直接照明后，实际角色拒绝与诊断不可用同时显示，原 Base Color 票据仍可识别。改选 Forward 后，在 CSM 仍处于请求状态时首次接受正常颜色票据 5。 |
| CR-006 · 各槽按源响应报告变换 | B 原标样的四个 Primitive 中，仅 AO 或镜面强度槽保留 UV1 变换。两组的零强度分别为 Inactive，正强度为 Validated，实际 Inspector 逐项匹配。缺少零 AO 槽引用的 UV1 时仍在导入阶段拒绝。单个补充标样核对基色 alpha 覆盖、金属与粗糙度的独立乘数、介质镜面色的零响应、清漆与 sheen 粗糙度因子、薄膜常量厚度。 |

沿真实导入、Runtime 提交和 Inspector 绘制执行 B 两项边界。第二轮的测试图保留和票据 5 恢复、票据 8 的 Forward 回退与三实例归属、发射强度及混合变换再次通过。原无详情采样等待、固定源核心回退、零清漆槽校验和合法组合资产回放通过。 [本轮边界](../../../../build/d12-t06/a-correct-3/other-states.log) · [第二轮边界复验](../../../../build/d12-t06/a-correct-3/boundary.log) · [原资产和界面用例](../../../../build/d12-t06/a-correct-3/review-assets-inspector.log) · [组合资产](../../../../build/d12-t06/a-correct-3/combination-assets.log)

Windows x64 Debug、Release 正式构建及有界隐藏启动均通过。两配置 234 份正式 Shader 包和 20 份选定生成输入匹配既有交接。三路径 HDR、深度与 PCF 等 57 份原始读回复核 SHA-256，沿用本 change 首轮整改及 B 的对应证据。第三轮原生范围为 Intel RaptorLake-S OpenGL 4.6.0、Release、单采样与 VSync 关闭。Debug 范围为构建与启动。 [签名清单](../../../../build/d12-t06/a-correct-3/handoff.json) · [首轮画质证据](#a-first-correction)

<a id="a-fourth-correction"></a>
## A 第四轮整改与自检

| 问题 | 当前版本验证结果 |
|---|---|
| CR-007 · 实际 CSM 与普通受光准备状态 | 640×480 连续接受四级联 CSM 票据 4、5，Inspector 和 View Settings 均无普通受光布局等待。关闭 CSM 后以同布局接受首次正常颜色票据 6。独立对照在 CSM 不可用时保留 Base Color 票据 3，并显示 Forward+ 实际拒绝和角色 `StaticForwardPlusIorSpecular`。从普通受光拒绝恢复到 CSM 票据 9 时，仍能查看正常颜色票据 8。 |
| CR-008 · 缺源 A 时的变换报告 | B 的六个 Primitive 覆盖黑色 MASK 基色、镜面强度和 sheen 粗糙度。三项 RGB 源均为 `Inactive`，三项含可变 A 的 RGBA 源均为 `Validated`，实际 Inspector 逐项一致。移除仅 A 的 RGB 镜面强度槽所需 UV1 仍触发导入拒绝。混合活动 RGB 基色与仅 A 纹理时，材质仍确认变换有效。 |

重编观察程序并链接本轮 Release 库，沿真实导入、Runtime 提交和编辑器面板执行两个新反例及四组既有定向回归。后者覆盖源因子与 UV、测试图保留、回退票据归属、固定源说明、采样等待及合法组合。[两个新反例](../../../../build/d12-t06/a-correct-4/complements.log) · [状态与源因子](../../../../build/d12-t06/a-correct-4/other-states.log) · [回退边界](../../../../build/d12-t06/a-correct-4/boundary.log) · [资产与面板](../../../../build/d12-t06/a-correct-4/review-assets-inspector.log) · [组合资产](../../../../build/d12-t06/a-correct-4/combination-assets.log)

Windows x64 Debug、Release 正式构建及有界隐藏启动通过。原生范围为 Intel RaptorLake-S OpenGL 4.6.0、Release、单采样、VSync 关闭。两配置 234 份正式 Shader 包及 20 份选定生成输入、三路径 HDR、深度与 PCF 的 57 项既有原始读回均按 SHA-256 核对。原 Shader 准入、SourceReload 和三路径画质沿用既有证据。5.4 等待 B 独立复核。[本轮签名及命令](../../../../build/d12-t06/a-correct-4/handoff.json) · [首轮原生证据](#a-first-correction)

<a id="final-verification"></a>
## A 最终验证

2026-11-29，在基准提交 `24290174f20ae883e4e2f8b9b8e014778b0814bb` 上核对 B 签收的 383 项不同路径。其中 42 项为源码与文档，包含未跟踪的 OpenSpec 文件。工作区补丁与签收版逐字节一致。A 第四轮后 B 补充的三条源码注释均为独立注释行，可执行内容和预处理指令相同。[B 签收输入](../../../../build/d12-t06/b-recheck-4/signed-inputs.json) · [最终验证清单与命令](../../../../build/d12-t06/final-verify/verification-manifest.json)

用签收源码重建 Windows x64 Debug 和 Release 的正式 `Physara` 目标，两配置均通过 `--hidden --poll-limit=3`。234 份产品 Shader 包和 20 份选定生成输入与签收摘要一致。记录正式重新链接的库和程序摘要。以本轮 Release 库重链 B 的回放入口和包含签收注释的 Runtime 观察入口，原生重放 `parallel-views`、`complements`。结果与 B 回放日志逐字节一致。主路 CSM 票据 4 与离屏路真实 Forward+ 拒绝同帧可见，互换后主路拒绝仍定位 `StaticForwardPlusIorSpecular`，离屏路接受 Forward 票据 5。连续 CSM、普通颜色恢复、六个 RGB/RGBA Primitive、缺 UV1 及独立活动 RGB 对照均通过。[Debug 构建](../../../../build/d12-t06/final-verify/build-Debug.log) · [Release 构建](../../../../build/d12-t06/final-verify/build-Release.log) · [双 View](../../../../build/d12-t06/final-verify/parallel-views.log) · [CSM 与源通道](../../../../build/d12-t06/final-verify/complements.log)

核对 57 项既有原始读回并重新执行数值与参考图计算，结果和三张参考图与已签收回放一致。Direct、仅 IBL、Physical+PCF 三组的 Forward 和 Forward+ HDR 各自逐字节相同，三路径 D32 逐字节相同。每组 47,355 个扩展像素及 4,216 个 Unlit 像素与 Deferred 对应像素逐字节相同，各组核心分量误差均在各自预登记容差内，最大值为 `3.8147e-5`。PCF 的 10 层影图一致，MASK 孔洞、等深胜出、表面旗标和有效材质变更后的历史前驱资格与接受票据相符。[数值复算](../../../../build/d12-t06/final-verify/route-proof.json) · [Direct](../../../../build/d12-t06/final-verify/combination-direct-reference.png) · [IBL](../../../../build/d12-t06/final-verify/combination-ibl-reference.png) · [Physical+PCF](../../../../build/d12-t06/final-verify/combination-shadow-reference.png)

| 规格与场景 | 实现和证据 |
|---|---|
| [静态 glTF 导入](specs/static-gltf-import/spec.md) · 2 条需求，14 个场景 | 选定场景的固定材质按源因子、槽及解码通道报告。沿发布入口核对 GLB/glTF、required 拒绝、optional 省略、零效果、合法剩余组合、同源实例和保留槽 UV，失败重导入保留固定源。 [导入实现](../../../../Engine/Asset/GltfImport.cpp) · [组合同场与编辑](../../../../build/d12-t06/a-correct-1/combination-assets.log) · [变换边界](../../../../build/d12-t06/b-recheck-4/other-states.log) |
| [Shader 准入和发布](specs/shader-generation-reload/spec.md) · 1 条需求，3 个场景 | 复用同包的 117 个角色目录、84 个扩展颜色角色实机准入与布局记录，材质步长 656 B、薄膜偏移 640 B，当前正式角色 FS 最高 16/32。冷包与未选热候选缺 UV1 或镜面 sampler 交叉时拒绝。完整 SourceReload 复用实际编译失败及 38/32 原生采样对拒绝的连续旧代和代 3 恢复票据。 [绑定实现](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp) · [正式角色](../../../../build/d12-t06/a-correct-1/combination-admission.log) · [冷与热边界](../../../../build/d12-t06/a-correct-1/review-shader-contract.log) · [完整重载](../../../../build/d12-t06/a-correct-1/combination-reload.log) |
| [编辑域与渲染状态](specs/editor-domain-edits/spec.md) · 1 条需求，9 个场景 | 固定源、实例请求、当前 View 准备及最后接受票据分别取自其所有者。覆盖失败候选、测试图、采样等待、同源实例、CSM 不可用和实际接受、普通与离屏准备分离。复用一致的既有打开与环境请求的接受边界。 [Inspector](../../../../Editor/Panels/PhysicalInspector.cpp) · [View 实现](../../../../Engine/Renderer/View.cpp) · [真实拒绝](../../../../build/d12-t06/b-recheck-4/other-states.log) · [测试图与回退](../../../../build/d12-t06/b-recheck-4/boundary.log) |
| [三路径 View 准备](specs/view-preparation/spec.md) · 1 条需求，6 个场景 | 按能力表逐行核对核心、IOR/specular、清漆、sheen、sheen + 清漆、各向异性、薄膜、薄膜 + 清漆及 Unlit。复算独立 Direct/IBL/阴影贡献、清漆下发射、遮挡和深度、SurfaceAux 旗标及历史前驱。紧凑与溢出遍历复用 D11 签收证据，表面缺包回放复用相符的独立表面证据。 [能力表](#local-capability-results) · [Draw 路由](../../../../Engine/Renderer/Draw/StaticDraw.cpp) · [灯遍历](../2026-11-27-establish-three-path-equivalence-and-previews/tasks.md#final-verification) · [独立表面](../../../../build/d12-t06/a-correct-1/film-fault.log) |

四份增量的 5 条需求及 32 个场景均有实施和本轮或可追溯的签收证据，所有权、有限角色和共享覆盖符合本 change 设计。OpenSpec 1.13.2 严格校验通过。新执行的原生回放限于 Release、Intel RaptorLake-S Mobile 的 OpenGL 4.6.0 驱动 32.0.101.6129、单样本和 VSync 关闭。Debug 覆盖构建和启动。完整 Shader 重载与画质采集沿用已核对的本 change 回放，单项材质边界沿用 T01 至 T05 的验收范围。多采样、其它驱动和透明链未纳入本次验收。[设计](design.md) · [能力和前置证据](#local-capability-results)

<a id="independent-review"></a>
## 独立审查与签收

B 在第四次整改复核签收代码正确性与注释可读性。A 的审查建议为 X 档 GPT-6.2 Astra `xhigh`，重点是固定源 optional 省略、实际 View 与 Draw 票据归属、未选角色的原生拒绝及完整旧代持续出图。B 实际为维护者调度的独立 Codex 会话（GPT-6），实际档位、具体版本和推理级别待维护者登记。[签收问题单原文](../../../../build/d12-t06/final-verify/review-signed.md) · [B 签收摘要](../../../../build/d12-t06/b-recheck-4/signed-inputs.json)

| 问题 | 签收结论 |
|---|---|
| CR-001 | 独立 IOR/specular 冷、热准入均拒绝缺 UV1 插值，旧代保持提交，合法包恢复后核对实际 UV0/UV1 颜色。 |
| CR-002 | 冷、热准入均拒绝交叉镜面强度与镜面色 sampler，即使活动配对数未超限。旧代继续提交，合法包可完整发布。 |
| CR-003 | 无详情等待、保留测试图、诊断不可用与真实受光拒绝均可与历史票据并列显示，恢复后确认新正常帧。 |
| CR-004 | 有效路径回退时，实际接受计划按目标和票据分别说明参绘、BLEND 跳过、视锥外未参绘。 |
| CR-005 | 旧 specular-glossiness 的 optional 核心回退只归属相应固定源。相邻普通 Primitive 不带该状态，required 对照拒绝。 |
| CR-006 | 零清漆、发射、AO 和镜面强度按各槽响应报告无活动效果，保留有效槽与 UV 校验。 |
| CR-007 | 实际 CSM 不误报普通布局等待，普通受光的真实拒绝及角色保留。同帧双 View 的拒绝各归所属视口。 |
| CR-008 | 仅从 A 取样的 RGB/RGBA 三对变换正确区分，独立 RGB 贡献及保留槽的 UV 保持合同。 |

注释核对覆盖 glTF 导入和固定版本，Draw 目标和活动 Shader 角色，冷热准入与限额，View 准备、接受及 Runtime 两路归属，Inspector 和 Workspace 当前状态。最终补注的三个文件依次说明解码后的源通道、缓存拒绝的重新报告与主路和离屏路各自开始准备的位置。[B 回放记录](../../../../build/d12-t06/b-recheck-4/parallel-views.log) · [签收时任务快照](../../../../build/d12-t06/final-verify/tasks-signed.md)

<a id="archive-closeout"></a>
## 规格同步与归档

- 同步 `static-gltf-import`、`shader-generation-reload`、`editor-domain-edits` 与 `view-preparation` 四份主规格，新增 2 条需求、更新 3 条需求，补入 20 个场景并保留既有场景。同步后按签收增量逐项比对，当前 change 和全部 45 份主规格通过严格校验。[同步清单](../../../../build/d12-t06/final-verify/spec-sync.json) · [Change 校验](../../../../build/d12-t06/final-verify/openspec-change-validation.json) · [主规格校验](../../../../build/d12-t06/final-verify/openspec-spec-validation.json)
- 2026-11-29 以 `spec-driven` 归档 `verify-opaque-material-combinations`。归档后 45 份主规格再次通过严格校验，活动变更列表为空。签收问题单、当时任务和基准补丁按原字节留存。[归档回执](../../../../build/d12-t06/final-verify/openspec-archive.json) · [归档后校验](../../../../build/d12-t06/final-verify/openspec-post-archive-validation.json) · [活动列表](../../../../build/d12-t06/final-verify/openspec-post-archive-list.json) · [签收记录](#independent-review)
- 开发计划登记 D12-T06 和 D12 阶段出口完成，当前入口推进到 D13。下一工作包为 D13-T01，A 建议 D13 采用 M 档（GPT-6.2 Astra `high`），用于贯通折射背景、透射与三路径透明合成的原生验收。[开发计划](../../../../Docs/Developments/Developments.md#current-stage) · [D13 入口](../../../../Docs/Developments/D12-D13-Materials.md#dev-d13)
- 核对归档链接与签收实现后，当前问题单按模板重置，17 项任务全部完成。签收原文中的相对链接沿签收时的 Docs 目录解释。[签收原文](../../../../build/d12-t06/final-verify/review-signed.md) · [重置前核对](../../../../build/d12-t06/final-verify/archive-before-reset.json)
