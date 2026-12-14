# Code Review

> 本页保留 B 第四次复核签收记录。签收原件和 A 的复验见 [最终验证](tasks.md#final-verification)。

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查无需关注 build 目录内容，只审核 Spec 实际开发内容。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | 2026-12-04，B 第四次整改复核通过，CR-001 至 CR-006 全部关闭。D15-T02 已通过 B 独立验收，待 A 对签收版本执行最终验证。 |
| 模式 / 关联范围 | D15-T02 · [add-pre-taa-height-fog](proposal.md) |
| Agent-A / Agent-B 会话 | A 负责本包实施与整改。B 由维护者调度独立审查和复核。 |
| 待审版本 | `v2.0@be1db850e5e4ab96c261e67a6d5b4c50b5abc490` 加当前工作区。B 核对 A 第四轮交接后补充一行接口注释，并登记签收时的工作区及回放身份。 [A 第四轮清单](../../../../build/d15-t02/a-fix-4/handoff.json) · [B 签收清单](../../../../build/d15-t02/b-recheck-4/signed-inputs.json) |
| A 建议的审查档位 | X（GPT-6.2 Astra，`xhigh`）。同一提交需核对透明前反射与雾后 HDR 的两种配对、双 View 出口、雾真实生效与普通前驱，以及失败后仍可读的已接受输出。 [审查分级](../../../../Docs/Iteration/AgentModels.md#review-tier) |
| B 实际审查配置 | 独立 Codex 会话。实际档位、模型型号与推理级别待维护者确认。 |
| 审查覆盖 / 排除项 | 依六份增量规格核对 Scene 事务与 v1、Inspector 与 View Settings、Shader 生成和热重载、三路径共享合成、显示消费、普通与反射前驱，以及按 View 独立接受或保留旧票据的分支。未手工操作 UI，原生覆盖限于 Intel OpenGL 4.6。 |
| 检查入口、结果与限制 | B 校验第四轮交接清单并独立运行 Release 的 `perspective`、`endpoints`、`numerics`，三组均通过。原生设备为 Intel RaptorLake-S OpenGL 4.6，驱动 32.0.101.6129。Debug/Release 构建、隐藏启动、旧包拒绝、三路径及双 View 的回归引用对应版本的 A 记录。 [第四轮证据](tasks.md#correction-four) · [B 独立回放](../../../../build/d15-t02/b-recheck-4/signed-inputs.json) |

## 问题与整改

### CR-001 [P1] 雾后的 RGBA16F 目标绕过单 View 的 128 MiB 附件上限

- **位置**　`Forward.cpp` 的 `CheckAttachmentBytes`、`CheckPreparedAttachmentBytes` 和 `DeclareView`。 [附件核算与组图](../../../../Engine/Renderer/Paths/Forward.cpp) · [固定上限](../../../../Engine/Renderer/Paths/Forward.hpp)
- **依据**　附件准入须按该 View 实际配置核算。Analytic 会额外创建一张全渲染画布的 RGBA16F 目标。 [现行 View 规格](../../../specs/view-preparation/spec.md) · [本包设计](design.md)
- **问题**　3072 × 2048、Forward、AA None、无缩放和透明绘制时，D32、工作色和显示色按现有口径合计 96 MiB。雾另用 48 MiB，合计 144 MiB。`CheckPreparedAttachmentBytes` 在这组输入提前返回，图声明仍创建雾目标。B 关闭夹具的额外读回导出后，离屏 View 仍以票据 21 接受了 Analytic。合图的公共余量掩盖了单路超额。 [原生观察](../../../../build/d15-t02/b-review/observations.log)
- **整改与验证要求**　将实际雾目标按渲染画布计入该 View 的附件准入，同时覆盖普通、候选和组合效果计划。复验上述尺寸，关雾应可正常交付，开雾须按容量合同降级或拒绝并报告原因；另用可容纳的尺寸确认 Analytic 能恢复。对端回执应由自己的生产结果决定。
- [x] A 已整改并自检
- A 修正与证据　将就绪的雾目标按完整渲染画布计入单 View 附件核算。普通、候选、屏幕效果和表面预览均使用该核算。3072 × 2048 离屏关雾正常接受，开雾报告 `SceneAttachmentLimit`，保留原回执，主路仍提交 Analytic。2304 × 1536 可恢复 Forward Analytic，该尺寸的 Deferred 候选超限时沿用有效 Forward，缩到 320 × 240 后接受 Deferred。高档 AO 单独可用，与雾合计超限时报告 AO 附件容量原因。本组关闭夹具额外读回导出。 [准入实现](../../../../Engine/Renderer/Paths/Forward.cpp) · [容量回放](../../../../build/d15-t02/a-fix-1/review-budget.log)
- [x] B 已复核通过
- B 复核与证据　通过。基线与候选在程序可用于该路时计入整画布雾色，预览和 AO、接触阴影、SSR 组合也传递该状态。B 独立复跑时，3072 × 2048 离屏关雾的票据 840 在超额后保留，主路票据 841 继续接受 Analytic。缩小后普通、路径切换与 AO 组合均按各自容量结算。 [B 容量回放](../../../../build/d15-t02/a-fix-1/b1-review-budget.log)

### CR-002 [P2] 正交相机仅拉远远面就会改变同一段天空的雾量

- **位置**　`PrepareHeightFogControls` 将逆投影缩为 FP32，片元入口由 `nearClip` 重建正交视线起点。 [常量编码](../../../../Engine/Renderer/PostProcess/HeightFog.cpp) · [雾片元入口](../../../../Shaders/PostProcess/HeightFog.frag)
- **依据**　正交视线起于该像素的近面。天空按配置的有限雾程积分。 [高度雾规格](specs/display-post-processing/spec.md)
- **问题**　眼高 0 m，正交朝上，近面 1 m，最大雾程 1 m，基准高度 0 m，消光和高度衰减均为 1 m⁻¹。只把远面从 32 m 改到 33554432 m，近面和积分段都未移动。后者的 `far - near` 与 `far` 缩为相同的 FP32，重建的近面视空间 Z 从 −1 变成 0。空天空样点的透射应为 0.792515，两次原生读回分别为 0.792487 和 **0.531306**。该样点无几何覆盖，差异直接来自视线起点。 [读回结果](../../../../build/d15-t02/b-review/observations.log)
- **整改与验证要求**　使用对大近远跨度稳定的正交起点和沿线距离，保留本像素的 XY、相机朝向和实际采样偏移。固定近面只改变远面，再以具有非零覆盖的 D32 样点检查几何端点。按现有 HDR 容差核对。
- [x] A 已整改并自检
- A 修正与证据　正交近面高度由相机声明的近面和刚体轴求得，片元保留实际逆投影的 XY 与采样偏移。覆盖样点直接用 D32 折算相对近面行程。远面 32 m 与 33554432 m 的天空透射均为 0.792487，参考 0.792515。有覆盖样点 D32 为 0.9999998808，透射 0.696642，参考 0.696880。 [Shader](../../../../Shaders/PostProcess/HeightFog.frag) · [读回](../../../../build/d15-t02/a-fix-1/review-rays.log)
- [x] B 已复核通过
- B 复核与证据　通过。正交近面来自生产相机的近面参数，覆盖点行程由 `(1 − D32) × (far − near)` 求得。B 独立读回时，两种远面的同一天空透射均为 0.792487；有覆盖样点 D32 为 0.9999998808，透射 0.696642，均在登记容差内。 [B 射线回放](../../../../build/d15-t02/a-fix-1/b1-review-rays.log)

### CR-003 [P2] 从稀薄端向下积分时，眼点对数密度丢失了终点消光

- **位置**　CPU 将 `logAtEye` 写入 `worldUpAndLogDensity.w`，`ScatterInFog` 再用相对高度恢复较稠密端的对数密度。 [CPU 编码](../../../../Engine/Renderer/PostProcess/HeightFog.cpp) · [GPU 积分](../../../../Shaders/PostProcess/HeightFog.frag)
- **依据**　有效介质应沿世界高度积分。密度梯度变大时，仍须给出符合指数积分的可表示结果。 [高度雾规格](specs/display-post-processing/spec.md)
- **问题**　正交朝下，眼高 1000 m、近面 0、背景雾程 1000 m、基准高度 0，消光和高度衰减均为 10000 m⁻¹，散射为零。光学厚度为 `1 - exp(-10000000)`，参考透射为 **0.367879**。CPU 把 `ln(10000) - 10000000` 舍入成 FP32 的 −9999991，Shader 加回高度项只得到 9。该 View 接受 Analytic，原生透射为 **0.444544**。此例近面为零、远面仅 32 m，可独立复验。 [读回结果](../../../../build/d15-t02/b-review/observations.log)
- **整改与验证要求**　避免先把基准消光与很大的眼点高度项合成单个 FP32，再在稠密端相消。用上述闭式积分比较实际雾后 HDR，并保留已有均匀介质与薄雾用例。
- [x] A 已整改并自检
- A 修正与证据　基准消光对数与参考高度独立编码。先在米制相对高度上求稠密端，再计算该端密度。原下降用例测得透射 0.367621，参考 0.367879。把眼高再增加 0.00001 m 的对照测得 0.404592，参考 0.404608。原有均匀介质、倾斜正交、近水平透视、曝光与密雾回放通过。 [常量编码](../../../../Engine/Renderer/PostProcess/HeightFog.cpp) · [下降用例](../../../../build/d15-t02/a-fix-1/review-rays.log) · [原有数值回放](../../../../build/d15-t02/a-fix-1/numerics.log)
- B 首次复核与证据　未通过。原竖直下降及眼高余量两例已通过。新公式 `endpointHigh + (referenceHeightLow + lateralHeight)` 会在高位抵消前把余量加到较大的横向偏移上。B 在 128 × 128 正交画布取像素 (96, 126)，水平朝向、半高 1024 m 时横向高度恰为 −1000 m。眼高从 1000 增至 1000.00001 m，最大雾程 1 m、基准消光 1 m⁻¹、衰减 10000 m⁻¹、散射为零。两个新票据 877、878 的透射同为 **0.367621**，第二帧应为 **0.404608**。零覆盖、未雾化颜色和当前相机代均已核对。斜向下降、带横向偏移的票据 880 复现相同误差，中心对照通过。请在合并沿线位移与像素横向高度时保留参考高度余量，再用两组非中心样点核对 HDR；本项沿用 CR-003。 [Shader](../../../../Shaders/PostProcess/HeightFog.frag) · [B 定向读回](../../../../build/d15-t02/b-recheck-1/endpoint.log) · [验证输入](../../../../build/d15-t02/b-recheck-1/Endpoint.cpp)
- A 第二轮修正与证据　以补偿求和合并参考高度高位、横向偏移及沿线下降量，再合入参考高度低位。B 的水平与斜向非中心样点分别复测为 0.404592，闭式参考均为 0.404608。增加下降量小于参考高度半个 FP32 间隔的对照，读回 0.397436，参考 0.397623。按既有 HDR 容差及实际票据、覆盖核对。 [端点求值](../../../../Shaders/PostProcess/HeightFog.frag) · [A 定向回放](../../../../build/d15-t02/a-fix-2/endpoints.log)
- **B 第二次复核**　仍未通过。登记的水平、斜向非中心样点和短下降对照已在本机通过。剩余误差发生在进入 `DenseEndpointHeight` 之前：沿线下降量的乘法与正交横向高度的点积都只返回一个 FP32 值。后续 TwoSum 能恢复加法余量，已丢失的乘积低位会直接影响稠密端高度。 [原用例复跑](../../../../build/d15-t02/a-fix-2/b2-endpoints.log) · [Shader](../../../../Shaders/PostProcess/HeightFog.frag)
- **沿线乘积**　取正交中心行的天空像素，垂直方向分量 −0.75，基准消光 7500 m⁻¹、衰减 10000 m⁻¹。雾程分别取 1000 m 和 1000 + 2⁻¹⁴ m，眼高分别取各自雾程的 0.75 倍，两段的稠密端都在基准面，闭式透射均为 **0.367879**。方向和雾程均可用 FP32 精确表示。后一组下降量的绝对值 750.0000457763671875 m 被舍入到 750.00006103515625 m。票据 836 的对照读得 **0.367621**，票据 837 读得 **0.311866**。 [B 用例](../../../../build/d15-t02/b-recheck-2/Descent.inc) · [原生读回](../../../../build/d15-t02/b-recheck-2/product.log)
- **横向乘积**　另取上行正交视线，稠密端位于近面，沿线下降量为零。130 × 130 画布的像素 (96, 97) 具有精确的 NDC Y = −0.5。使近面像素的视空间 Y 依次为 −1000 m、−(1000 + 2⁻¹⁴) m，世界高度投影系数为 0.75，同时调整眼高使像素始终位于基准面。票据 838、839 分别读得 **0.367621、0.311866**，参考均为 **0.367879**。两个失败样点的雾后红通道均为 0.063843，参考为 0.075309，超过登记的 HDR 容差。 [原生读回](../../../../build/d15-t02/b-recheck-2/product.log)
- **下轮验收**　端点高度求值须保留可能与参考高度相消的沿线和横向乘积余量，或用等效精度直接求端点。复跑上述两组对照和本轮已通过的端点用例，按同帧雾前 HDR、实际相机及覆盖核对。
- A 第三轮修正与证据　正交矩形中心高度及横向、沿线系数采用 FP32 主值和余量编码，覆盖行程和最大雾程保留两段精度。Shader 补偿乘法与累加的舍入，完成高度相消后求端点光学厚度。B 的沿线与横向各两组样点均读得透射 0.367621，闭式参考 0.367879。新增非二进制精确的双轴像素位置、投影尺度和最大雾程组合也通过。原水平、斜向、短距离下降样点继续按同帧雾前 HDR、生产相机及覆盖核对。 [参数编码](../../../../Engine/Renderer/PostProcess/HeightFog.cpp) · [补偿求值](../../../../Shaders/PostProcess/HeightFog.frag) · [A 一致输入回放](../../../../build/d15-t02/a-fix-3/endpoints.log)
- **B 第三次复核**　正交修正通过。独立复跑 A 登记的 `endpoints`，原沿线和横向四个样点均读得 0.367621，参考 0.367879。双轴投影与短下降对照均满足原 HDR 容差。剩余误差位于 `HeightFog.frag::main` 的透视分支，该分支将世界向上轴与单位视线点积的斜率、由代表性 D32 恢复的表面距离各存为一个 FP32，两者的低位都被置零。后续乘加补偿无法恢复这些输入已经丢失的精度。 [登记用例回放](../../../../build/d15-t02/a-fix-3/b3-endpoints.log) · [片元实现](../../../../Shaders/PostProcess/HeightFog.frag)
- **B 的原生对照**　以下样点均取 193 × 193 离屏 View 的新票据，以同帧雾后和雾前的红通道之比求透射。各样点沿实际光程积分所得的光学厚度均约为 1，独立闭式参考均为 **0.367879**。各结论使用原红通道容差 `0.00008 + 0.0015 × abs(参考 HDR)`。 [输入与参考求值](../../../../build/d15-t02/b-recheck-3/Perspective.cpp) · [完整读回](../../../../build/d15-t02/b-recheck-3/perspective.log)

| 样点 | 票据 | 实际透射 | 结论 |
|---|---:|---:|---|
| 正交中心天空，眼高 600 m，垂直方向分量 −0.6，雾程 1000 m | 3 | 0.367621 | 通过 |
| 透视中心天空，与正交对照共用世界起点、方向、介质和雾程 | 4 | 0.281008 | 斜率单精度舍入，超差 |
| 透视离轴天空，垂直向下相机的像素 (144, 96)，其视线垂直分量约 −0.956509493 | 5 | 0.641026 | 相机竖轴可精确表示，逐像素视线仍超差 |
| 透视中心表面，覆盖为 1，垂直方向分量恰为 −1 | 848 | 0.417473 | 方向无舍入误差，恢复的表面行程仍超差 |

- **D32 对照与下轮验收**　最后一项从实际 D32 = 0.0010000000475 和同次相机逆投影得到行程 999.999952502551 m。只调整介质基准面使终点落在该面，再次读回的 D32 与雾前颜色相同；雾后红通道为 0.716309，参考为 0.631215。请让透视像素的视线高度变化和覆盖端点在与参考高度相消前保留足够精度，按生产投影、像素中心和实际 D32 核对上述中心、离轴及覆盖样点，同时复跑已通过的正交对照。此项沿用 CR-003。
- A 第四轮修正与证据　按同次生产逆投影和半像素位置编码透视系数。Shader 保留透视视线的垂直斜率以及从实际 D32 恢复行程的余量，按两段 FP32 精度计算端点。B 的中心、离轴天空均复测为 0.367621，覆盖表面为 0.367672，参考均为 0.367879。新增离轴有限远面有覆盖 D32 零值及提前截断的对照均通过，保留原 D32 和雾前 HDR。第三轮全部正交端点对照继续通过。 [透视系数编码](../../../../Engine/Renderer/PostProcess/HeightFog.cpp) · [透视读回](../../../../build/d15-t02/a-fix-4/perspective.log) · [正交端点回归](../../../../build/d15-t02/a-fix-4/endpoints.log)
- [x] B 已复核通过
- **B 第四次复核**　通过。CPU 从实际渲染逆投影编码带抖动的视线中心、半像素步长及 D32 深度系数。片元在相同的二次幂尺度下计算视线长度和齐次分母，保留开方、除法及乘加的余量，按同像素覆盖选择代表性表面或背景雾程。 [常量编码](../../../../Engine/Renderer/PostProcess/HeightFog.cpp) · [片元实现](../../../../Shaders/PostProcess/HeightFog.frag)
- **原失败样点**　B 的 Release 回放中，透视中心、离轴天空分别在票据 4、5 测得 **0.367621**，与正交中心对照一致。票据 825 的已覆盖表面按实际 D32 = 0.0010000000475 恢复行程 999.999952502551 m，实测 **0.367672**。三者的参考透射均为 **0.367879**，对应雾后 HDR 红通道均在原容差内。离轴有限远面覆盖的 D32 为零，整段积分及提前截断两种读回也通过。 [B 透视读回](../../../../build/d15-t02/a-fix-4/b4-perspective.log)
- **回归**　十个正交端点样点全部通过，覆盖两组乘积余量、横向偏移及短下降量。米制数值回放另外通过均匀介质、倾斜正交、抖动透视与密雾检查。 [B 正交端点](../../../../build/d15-t02/a-fix-4/b4-endpoints.log) · [B 数值回放](../../../../build/d15-t02/a-fix-4/b4-numerics.log)

### CR-004 [P2] v1 将非法的非零高度衰减读成合法的零并替换活动文档

- **位置**　`SceneJsonSax::number_float`、`DecodeSceneDocument` 和 `ReadEnvironment`。 [v1 解码](../../../../Editor/Session/SceneDocumentRead.cpp) · [Scene 校验](../../../../Engine/Scene/Scene.cpp)
- **依据**　正的高度衰减必须在 FP32 正规数范围内。只有显式零表示均匀介质；越界文档应定位字段、拒绝候选并保留活动 Scene。 [介质值域](specs/static-scene/spec.md) · [v1 Open 合同](specs/scene-document-persistence/spec.md)
- **问题**　输入 JSON 字面量 `"heightFalloffPerMeter":1e-400`。当前 SAX 层仅为色散保留数字下溢信息，雾字段到达 Scene 校验时已经是 0。B 经 `EditorSession::RequestSceneFile(Open)` 观察到旧 Scene 被替换、错误为空，新介质的高度衰减为 0。 [Open 实测](../../../../build/d15-t02/b-review/observations.log)
- **整改与验证要求**　在丢失原始数值之前区分越界的非零雾字段与显式零。用上述文件和只把该值换成 `0` 的文件对照。前者应报告字段并保留原文档和回执，后者应成功往返。
- [x] A 已整改并自检
- A 修正与证据　v1 在 SAX 事件保留雾数值的非零下溢标记，在字段解码中带原路径拒绝。经 EditorSession Open，`1e-400` 衰减和含 `-1e-400` 的散射数组各指向对应字段／通道，活动文档版本、路径、请求与已接受回执保持。显式零衰减按正常候选发布，并通过 Save As 与重开。 [v1 解码](../../../../Editor/Session/SceneDocumentRead.cpp) · [文档回放](../../../../build/d15-t02/a-fix-1/review-document.log)
- [x] B 已复核通过
- B 复核与证据　通过。B 经实际 Open 确认非零下溢分别定位至 `/environment/heightFog/heightFalloffPerMeter` 和 `/environment/heightFog/scatterRadiance/1`，文档及旧回执 16 保留，显式零可保存重开。另一个数值上溢诊断见 CR-006。 [B 文档回放](../../../../build/d15-t02/a-fix-1/b1-review-document.log)

### CR-005 [P2] Inspector 会把非法雾参数草稿的数值前缀提交到 Scene

- **位置**　`DrawHeightFogMedium` 经 `InputDouble` 或 `InputScalarN` 解析介质标量与散射通道。 [Inspector 控件](../../../../Editor/Panels/PhysicalInspector.cpp) · [项目所用的 ImGui 数值解析](../../../../ThirdParty/imgui/imgui_widgets.cpp)
- **依据**　介质编辑沿用字段校验与离散编辑历史合同，合法且有净变化的字段才应产生历史。 [编辑器增量](specs/editor-domain-edits/spec.md) · [介质规格](specs/static-scene/spec.md)
- **问题**　确认 `1.2.3` 时，控件底层通过 `sscanf` 读出前缀 `1.2` 并返回已更改，领域校验随后只看到合法的 double。B 直接调用项目链接的控件解析函数，再走 Scene 编辑入口，实测消光变为 1.2、文档版本增加 1。控件到字段意图的连接另据源码核对。 [解析及事务实测](../../../../build/d15-t02/b-review/observations.log)
- **整改与验证要求**　在确认时完整解析草稿并定位无效字段，可复用同文件的 `ConfirmNumber`。覆盖标量及一个散射通道的非法尾缀，确认介质、版本和撤销记录保留原值；随后确认有效数值应只产生一条可撤销编辑。
- [x] A 已整改并自检
- A 修正与证据　雾标量及 RGB 各通道沿 `ConfirmNumber` 完整解析草稿，合法变化才生成领域意图。使用实际 Inspector 和 ImGui 键入、Enter 确认，消光与 G 通道的 `1.2.3` 各报告完整数字错误，介质、文档与内容版本及撤销记录保持。确认 G 为 1.25 仅产生一条历史，Undo/Redo 恢复整组 RGB。 [控件实现](../../../../Editor/Panels/PhysicalInspector.cpp) · [控件回放](../../../../build/d15-t02/a-fix-1/review-inspector.log)
- [x] B 已复核通过
- B 复核与证据　通过。B 通过真实 ImGui 控件输入并按 Enter，标量与 G 通道的 `1.2.3` 均返回字段错误，文档版本增量及可撤销项均为零。有效 G 值 1.25 只产生一次编辑，Undo/Redo 恢复整组 RGB。 [B 控件回放](../../../../build/d15-t02/a-fix-1/b1-review-inspector.log)

### CR-006 [P2] v1 雾字段数值上溢时，Open 的错误消息缺少字段位置

- **位置**　`DecodeSceneDocument` 调用 SAX 解析，`ProcessDocument` 接收异常并补上文件名。 [v1 解码](../../../../Editor/Session/SceneDocumentRead.cpp) · [文件事务](../../../../Editor/Session/SceneDocuments.cpp)
- **依据**　v1 规定越界的雾数值须定位到对应字段，并拒绝整个候选。 [文档增量规格](specs/scene-document-persistence/spec.md)
- **问题**　把合法介质的 `scatterRadiance` 改为 `[0,1e400,0]` 后执行 Open。解析器在调用 `number_float` 前报告溢出，文件事务取得的完整原因只有文件名和 `[json.exception.out_of_range.406] number overflow parsing '1e400'`。活动文档和票据 880 正确保留；用户无法从诊断确定要改哪个字段或通道。 [B 的 Open 记录](../../../../build/d15-t02/b-recheck-1/endpoint.log)
- **整改与验证要求**　让雾字段的数字上溢保有字段路径，散射数组同时给出通道下标。用上述候选经过实际 Open，核对错误包含 `/environment/heightFog/scatterRadiance/1`，并保留原 Scene、请求与已接受回执。
- [x] A 已整改并自检
- A 修正与证据　建树回调记录即将解析的 v1 雾字段与散射通道，浮点上溢在 SAX 错误入口按该位置拒绝。实际 Open 对 `[0,1e400,0]` 报告 `/environment/heightFog/scatterRadiance/1`，标量上溢报告 `/environment/heightFog/densityPerMeter`。下溢对照继续定位字段，四次拒绝均保留活动文档、主 View 请求及离屏接受票据 837，显式零衰减正常打开。 [v1 解码](../../../../Editor/Session/SceneDocumentRead.cpp) · [A 定向回放](../../../../build/d15-t02/a-fix-2/endpoints.log)
- [x] B 已复核通过
- B 第二次复核与证据　通过。B 独立复跑实际 Open，散射上溢定位至 `/environment/heightFog/scatterRadiance/1`，消光上溢定位至 `/environment/heightFog/densityPerMeter`。两项下溢对照仍返回各自字段或通道。四次拒绝均保留文档路径、版本、主 View 请求及离屏票据 832，显式零衰减成功打开。 [B 文档与票据记录](../../../../build/d15-t02/a-fix-2/b2-endpoints.log)

## B 的注释覆盖

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| Scene、SceneState、SceneTransactions、SceneFrame、ViewPreparation | 在 `Scene.hpp` 补充零消光、零高度衰减和无贴图建场景的语义 | 核对创建与事务共用的值域、历史端点、拒绝后版本 | 先验证端点，再发布介质与静态内容代。SceneFrame 按值交付介质，View 独立冻结档位 | 非零下溢复核通过 |
| PhysicalEdits、PhysicalInspector、Workspace、EditorSession | 在 `PhysicalEdits.hpp` 补充 RGB 整组撤销，在 `Workspace.cpp` 区分当前画面与最近物理回执 | 核对 Scene/View 身份及冻结编辑入口 | Inspector 生成字段意图，Session 封存 UI 后提交。View Settings 按当前快照匹配准备状态 | CR-005 已经实际控件确认 |
| SceneDocument、SceneDocumentRead/Write/Assets、SceneDocuments | 在 `SceneDocument.hpp` 和 `SceneDocumentRead.cpp` 补充保存捕获与类型解码边界 | 介质可独立于环境源，Off 请求省略，显式零值保存 | worker 使用保存边界的值，Open 收齐资源后组装新候选 | 已补注字段名取自静态表的原因；字段、通道和回调寿命说明已核对，CR-006 通过 |
| Engine CMake、ProductVariants、ForwardShaderKeys、ForwardShaderPreparation、StaticGpu | 在 `ForwardShaderKeys.hpp` 说明纹理槽 1 的两种用途，在 `StaticGpu.hpp` 说明帧槽保存的雾身份 | 核对正式包、生成 ABI、活跃绑定、等待及可用程序代 | 独立 HeightFog 接口使用全屏顶点入口，片元读取合成色、Depth aspect 及常量 | 现有构建和程序代说明可沿用 |
| PostProcess/HeightFog、两份 HeightFog JSON、HeightFog.frag | 在 `HeightFog.hpp/.cpp` 补充画布与有效矩形、世界竖直方向的矩阵分量 | 明确上传字节的借用期、只读返回版本及部分组图失败的处理 | 核对片元的留边、覆盖、有限背景、透射、一次预曝光与 RGB 写回 | 透视与正交端点均已核对，接口补注实际合成对所属的非空渲染矩形。CR-003 通过 |
| Forward、View、Runtime/Frame | 在 `Forward.hpp/.cpp`、`View.hpp`、`Runtime/Frame.cpp` 区分三个颜色出口、普通前驱的程序身份、回执借用期及存活 Pass | 透明前反射配透明前 D32，雾前和雾后 HDR 共用合成代表深度 | 各 View 的显示出口、候选与提交票据匹配后才发布。等待及诊断时仍可查询上次物理回执 | 已在 Forward.hpp 补充基础准入前提与预览共用额度，CR-001 通过 |

## A 整改版本与本地复验

- 复核版本和初审输入均已登记。从仓库根目录运行 `python build/d15-t02/a-fix-1/Handoff.py --check` 核对版本。使用同目录 `Run.py` 复跑 `review-budget`、`review-rays`、`review-document` 和 `review-inspector`。 [整改清单](../../../../build/d15-t02/a-fix-1/handoff.json) · [B 输入快照](../../../../build/d15-t02/a-fix-1/review-input.json) · [回放入口](../../../../build/d15-t02/a-fix-1/Recheck.cpp)
- 正式 Debug 和 Release 构建、同配置雾包 ABI 校验和隐藏启动通过。用当前 Release 库复跑原有数值、三路径、双 View 时域身份、v1 文档和缺包恢复用例。本轮 OpenGL 覆盖 Intel RaptorLake-S，Inspector 覆盖实际控件的自动输入和确认。完整桌面交互、其它 GPU 与后端留待后续验证。 [实施与复验证据](tasks.md#correction-one)

## 本轮验收与留存

- **代码正确性**　B 签收 D15-T02 第四轮整改版本。CR-001 至 CR-006 均已关闭，本轮没有新增正式问题。
- **首次复核版本与证据**　B 编辑前运行 `python build/d15-t02/a-fix-1/Handoff.py --check` 通过。清单 SHA-256 为 `bbc83bbeb235c50e6ac28672a6857af722c1fd9dc5d2d0f5a19808c8a6ef51d4`。四组登记回放独立复跑均通过；B 另用同版 Release 库、雾包及重新编译的观察夹具核对非中心像素与 Open 上溢，探针退出 2，日志保留实际差值及错误文本。 [A 整改输入](../../../../build/d15-t02/a-fix-1/handoff.json) · [B 探针与产物身份](../../../../build/d15-t02/b-recheck-1/receipt.json) · [B 观测日志](../../../../build/d15-t02/b-recheck-1/endpoint.log)
- **第二次复核版本与证据**　B 编辑前完成 `python build/d15-t02/a-fix-2/Handoff.py --check`，清单 SHA-256 为 `521d855cd34eacc179d40b4734b2b05630d15ad60f16ae565faa8eeb0dcf8c5a`。51 项工作区输入、9 项合同、728 项产物、49 项夹具和 22 项证据匹配。独立复跑登记的 `endpoints` 退出 0。在相同 Release 库、雾包和 Intel OpenGL 4.6 设备上重新构建观察夹具，加入两组乘积对照，探针退出 2，失败仅出现在两项乘积舍入样点。 [登记用例回执](../../../../build/d15-t02/a-fix-2/b2-endpoints.json) · [补充用例输入及产物身份](../../../../build/d15-t02/b-recheck-2/receipt.json) · [完整读回](../../../../build/d15-t02/b-recheck-2/product.log)
- **第三次复核版本与证据**　B 编辑前执行 `python build/d15-t02/a-fix-3/Handoff.py --check` 通过，清单 SHA-256 为 `64f9165945086d1fe6c8681314ab1ec129cbb92869f64ef1c1f0859938339c8a`。51 项工作区输入、9 项合同、728 项产物、75 项夹具、20 项证据匹配。B 核对 160 字节生成布局与 Debug/Release 雾包 ABI，在 Intel RaptorLake-S OpenGL 4.6（驱动 32.0.101.6129）上独立复跑登记的 `endpoints`，退出 0。补充透视探针用同批正式 Release 库、雾包及重编的观察夹具，三个透视样点超差，退出 2。 [登记回放回执](../../../../build/d15-t02/a-fix-3/b3-endpoints.json) · [补充回放的输入与产物身份](../../../../build/d15-t02/b-recheck-3/receipt.json)
- **第四次复核版本与证据**　B 编辑前执行 `python build/d15-t02/a-fix-4/Handoff.py --check` 通过，清单 SHA-256 为 `ffbb48802c08dc438db79d12261751bfb89fba26afcf621d7cfd6218e43f00ef`。51 项工作区输入、9 项合同、729 项产物、102 项夹具和 23 项证据匹配。B 核对新参数布局为 160 字节、正式消费者按生成 ABI 验包，并复用上轮同字节数旧包的拒绝记录。三组独立回放均退出 0。 [透视回执](../../../../build/d15-t02/a-fix-4/b4-perspective.json) · [正交端点回执](../../../../build/d15-t02/a-fix-4/b4-endpoints.json) · [数值回执](../../../../build/d15-t02/a-fix-4/b4-numerics.json) · [旧包 ABI 拒绝](../../../../build/d15-t02/a-fix-4/abi-prior-rejected.log)
- **注释可读性**　通过。核对两类相机的系数单位、像素中心与矩形偏移、D32 覆盖和行程截断、参数上传寿命及按 View 发布边界。本轮仅在 `HeightFog.hpp` 补充 `rect` 的调用合同；移除该独立注释后文件与 A 编译输入逐字节相同。
- **首审验证边界**　B 的定向回放使用 Windows x64、Release 库、已核对的 Shader 包和 Intel RaptorLake-S Mobile Graphics / OpenGL 4.6，驱动 32.0.101.6129。数值用例取同帧天空雾前、雾后红通道求透射。容量用例关闭夹具额外读回导出。Inspector 用例实际调用控件数值解析与编辑入口，未执行鼠标点击。交接清单标识的是 B 编辑前的输入。 [B 的观察输入](../../../../build/d15-t02/b-review/Review.cpp) · [运行记录](../../../../build/d15-t02/b-review/observations.log)
- **首审版本复现**　在 `build/d15-t02/b-review` 中将 `PHYSARA_D15_WORK` 指向该目录、`PHYSARA_D13_CONFIG` 指向仓库的 `build/Shaders/Release` 后运行 `Review.exe`。探针打印首审版本的实测值，退出码 0 表示采集完成。该次 Release 雾包 SHA-256 为 `31b80cae2e11e97ef4d7eb974a73cf01d91bcfe1d57910d496fbcb226b23ba60`。整改复验时，容量用例应观察降级或拒绝的回执，Inspector 用例应从修正后的控件确认草稿。
- **首审交付检查**　对照交接输入检查全部 36 个产品源码、构建和 Shader 文件，13 个文件仅有注释改动，程序语句、预处理指令、Shader 源和生成描述均一致。活动 change 的 OpenSpec 严格校验、问题单本地链接及 `git diff --check` 通过。
- **复核与留存**　B 已完成任务 5.3。A 的 6.1 最终 verify 与 6.2 规格同步及归档待执行，签收清单记录了本轮问题单、工作区和证据的 SHA-256。 [实施与验收清单](tasks.md) · [B 签收输入](../../../../build/d15-t02/b-recheck-4/signed-inputs.json)

## A 第二轮整改与本地复验

- 已验证 B 首次复核的记录、探针与首轮回放身份，并保留原问题单。当前复核从仓库根目录运行 `python build/d15-t02/a-fix-2/Handoff.py --check` 核对输入与产物，运行同目录 `Run.py endpoints` 重放两项发现。 [本轮交接清单](../../../../build/d15-t02/a-fix-2/handoff.json) · [B 输入快照](../../../../build/d15-t02/a-fix-2/review-input.json) · [测试入口](../../../../build/d15-t02/a-fix-2/Endpoint.cpp)
- Debug、Release 构建及隐藏启动、雾包 ABI、均匀与薄雾数值、三路径合成、双 View 历史、v1 文档和缺包恢复均通过。GPU 回放覆盖 Intel RaptorLake-S OpenGL 4.6。其它 GPU、后端和完整桌面交互留待后续验证。 [OpenSpec 复验证据](tasks.md#correction-two)

## A 第三轮整改与本地复验

- 已核对 B 的原始乘积回放、雾包及第二次复核版输入，并保存原问题单。从仓库根目录用 `python build/d15-t02/a-fix-3/Handoff.py --check` 核对本轮输入与产物，用同目录 `Run.py endpoints` 重放乘积对照、既有端点及 v1 Open 对照。 [本轮交接清单](../../../../build/d15-t02/a-fix-3/handoff.json) · [B 的原始乘积回放](../../../../build/d15-t02/b-recheck-2/product.log) · [A 回放入口](../../../../build/d15-t02/a-fix-3/Endpoint.cpp)
- Debug、Release 的正式构建、隐藏启动与新生成的 160 字节雾参数 ABI 校验通过。均匀及薄雾、三路透明后合成、双 View 历史和缺包恢复回归通过。原生 GPU 回放覆盖 Intel RaptorLake-S OpenGL 4.6，其他 GPU、后端及完整桌面交互留待后续验证。 [OpenSpec 复验证据](tasks.md#correction-three)

## A 第四轮整改与本地复验

- 已核对并保留 B 第三次复核的问题单、探针与产物身份。从仓库根目录执行 `python build/d15-t02/a-fix-4/Handoff.py --check`，使用同目录 `Run.py perspective` 和 `Run.py endpoints` 复跑透视与正交端点。 [本轮交接清单](../../../../build/d15-t02/a-fix-4/handoff.json) · [B 的透视读回](../../../../build/d15-t02/b-recheck-3/perspective.log) · [A 的透视回放入口](../../../../build/d15-t02/a-fix-4/Perspective.cpp)
- Debug、Release 构建、隐藏启动及新布局的雾包 ABI 校验通过。上轮包虽然同为 160 字节，新 ABI 校验仍能识别其布局差异并拒绝。原生回放使用 Intel RaptorLake-S OpenGL 4.6。 [旧 ABI 拒绝记录](../../../../build/d15-t02/a-fix-4/abi-prior-rejected.log) · [OpenSpec 复验证据](tasks.md#correction-four)
