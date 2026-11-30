# Tasks

## 1. 固定源、有效材质与场景 v1

- [x] 1.1 接通 `KHR_materials_volume` 标准字段、线性 G 槽、实际透射依赖与固定源支持记录。沿正式 Asset 入口使用同一小组 glTF/GLB 对照缺省/显式零、合法零效果、标准排斥与 required/optional 缺失依赖；复用 T03 共享图像和固定依赖换代夹具，令 G、R 与 sRGB 值可区分并覆盖一个错误有效 UV。候选、位置诊断和保留依赖与预期一致后结束导入检查。 [导入规格](specs/static-gltf-import/spec.md) · [导入回放](../../../../build/d13-t04/volume-assets-Release.log)
- [x] 1.2 将体积数值及槽覆盖送入 Scene 有效配方、类型化命令和 Scene v1 的读取与写入。用同一固定源的多个实例及旧 v1 验证距离缺席/有限/null、显式零厚度、继承、纹理覆盖和撤销重做。非法命令和非法文档各使用一个可辨样点，经真实编辑及打开入口证明事务保留原状态。 [编辑规格](specs/editor-domain-edits/spec.md) · [持久化规格](specs/scene-document-persistence/spec.md) · [场景回放](../../../../build/d13-t04/volume-docs-Release.log)

## 2. 实例尺度、Shader 接口与共享光程

- [x] 2.1 扩展 `StaticForward` 生成接口、材质编码和体积 Draw 选择。从冻结有效世界变换区分等比、非等比、镜像和层级剪切，验证同材质两个实例可独立回退或使用体积，零厚度及无活动透射不产生体积需求。用编译和反射核对实际槽、线性用途、对象及材质字段/步幅、UV 与绑定容量。以固定输入验证最后一个新槽和冷热候选一致的反射合同。 [表面规格](specs/static-surface-evaluation/spec.md) · [Shader 规格](specs/shader-generation-reload/spec.md)
- [x] 2.2 完成共享片元的线性厚度、Snell 位移、世界光程及 Beer–Lambert 求值。用独立双精度几何计算给出旋转非等比出口；以固定 `D=1 m`、`c=(1/2,1/4,1)` 为基准，1 m 和 2 m 光程分别预期 `(1/2,1/4,1)` 与 `(1/4,1/16,1)`。在同组对照纳入零厚度或 G=0、无限距离、黑色通道与兼容 IOR，核对有限且无增益的端点。将计算用于后续真实 Shader 读回，避免以独立计算代替 GPU 证据。 [光程设计](design.md#2-从有效世界变换估计一次体积出口) · [表面规格](specs/static-surface-evaluation/spec.md)
- [x] 2.3 接通共享逐灯与间接光消费者。使局部灯的出口距离、cone 和 visibility 与入口反射各自计算，按一次透过率加权；使环境退路与带偏移投影的屏幕 mip 同域合成。编译配对的 Physical/IBL、阴影体积角色，并以能区分入口和出口的参考点、带前景和有效矩形的参考样点登记预期，供 3.2 直接读取。 [逐灯规格](specs/punctual-lighting/spec.md) · [间接光规格](specs/environment-lighting/spec.md)

## 3. 共享后段、原生光学与编辑回执

- [x] 3.1 在现有 Refractive 阶段交付实际薄壁和体积 Draw，只由活体积请求透明前 D32 的采样。检查准备、图与实际绑定中该 D32 和 HDR mip 的读取声明、独立后段 D32 的写入及稳定同深次序。用缺少体积深度或厚度绑定的一份代表性坏包分别驱动冷准备与完整热更，再恢复合法包。记录源/候选代实测共驻及按帧准备，保持匹配旧代与纯薄壁的实际用途；在完整新代提交后停止。 [颜色规格](specs/static-forward-rendering/spec.md) · [Shader 规格](specs/shader-generation-reload/spec.md)
- [x] 3.2 用正式 OpenGL Shader 在一个闭合标准体积场景及其对照读取量化前提明确的线性 HDR 和深度。以背景差分和背照开关分别复用 2.2 的解析结果与 2.3 的点光或聚光出口预期，保留真实 caster 对照以核对查询位置。比较蓝色单位透过通道、镜面/发射控制、零光程、无限距离、投影有效/遮挡/边缘/越界及一次 +1 EV。各样点只回答它可区分的风险；达到相应能量和投影预期后结束本组。 [表面规格](specs/static-surface-evaluation/spec.md) · [透明背景](specs/static-forward-rendering/spec.md) · [光照规格](specs/environment-lighting/spec.md)
- [x] 3.3 在 Physical Inspector 接入单位、距离三态、厚度槽与实际角色。配对 1.2 的真实编辑与已接受版本，在两路 View 测正常体积、剪切后的薄壁实例、一次可定位的准备失败及恢复，核对选中目标的来源、Shader、内容、票据和受限原因。检查其它 View 与历史记录按各自真实提交结算，诊断或失败无法发布体积。 [Inspector 规格](specs/editor-domain-edits/spec.md) · [View 规格](specs/view-preparation/spec.md)

## 4. A 集成验收与交审

- [x] 4.1 通过正式 Windows x64/MSVC Debug、Release 构建和隐藏启动，验证实际加载的匹配 Shader 包。复用 3.2 输入并固定相机、曝光、环境、阴影和单样本质量，比较 Forward、Forward+、Deferred 的接受角色、显示前 HDR、几何覆盖、透明前及后段 D32。混排薄壁、镜像体积、MASK 孔洞与前后 BLEND 检查同深和排序。上游表面采用相应 D11 对照容差。体积在稳定样点按每通道 `2^-12 + 0.01 × |参考值|` 比较独立工作域结果和相同背景输入下的三路差值，覆盖与深度获胜身份独立判定。出现差异时定位到具体风险再最小追加，记录设备、驱动和实际结果。 [构建入口](../../../../Docs/Build.md) · [三路径基线](../../../../Docs/Performance/ThreePathReference.md#quality) · [T03 签收](../2026-11-30-add-transmission-refraction/tasks.md#final-verification)
- [x] 4.2 将需要的新夹具、脚本与证据暂存在 `build/d13-t04/`。通过原入口登记命令、基准、已跟踪及未跟踪改动、产物及输入身份。分别记实际检查、相同输入的复用及未覆盖范围。A 完成实现和本地检查后在 `Docs/CodeReview.md` 记录 B 的建议档位及决定档位的实际风险，交维护者调度。 [验证停止条件](../../../../.agents/skills/physara-verification/SKILL.md) · [档位规则](../../../../Docs/Developments/AgentModels.md#review-tier) · [A 交审](#a-handoff)

## 5. 独立审查、复核与归档

- [x] 5.1 B 独立审查输入、规格、直接消费者与证据，补齐本轮涉及的第一方文件注释。首审提交 CR-001 至 CR-006，待 A 整改。问题单列有对应的 Release OpenGL 和 Inspector 控件复现、实际配置记录及交接限制。 [独立审查](../../../../AGENTS.md#review-loop) · [当前问题单](../../../../build/d13-t04/final-verify/review-signed.md)
- [x] 5.2 A 完成首轮 CR-001 至 CR-006 整改，第二轮复验 CR-006 颜色上界及 CR-007 影图预算，交当前版本及配对证据供 B 独立复核。 [A 首轮整改](#a-review-corrections) · [A 第二轮整改](#a-review-corrections-2)
- [x] 5.3 B 已独立复核最终行为、注释和匹配证据，CR-001 至 CR-007 全部关闭。 [B 最终签收](#b-final-acceptance)
- [x] 5.4 A 核对 B 签收输入后完成 OpenSpec 最终 verify 和必要的原生复验。核对全部验收项、实际档位及复核证据，更新开发计划和归档链接，依流程同步规格、归档并在签收记录留存后复位当前问题单。

<a id="a-local-verification"></a>
## A 本地验证

Windows x64、MSVC 14.44、Windows SDK 10.0.26100.0。正式 Debug 与 Release 均构建 `Physara`，各生成 125 个产品包，其中 4 个体积角色，分别以 `--hidden --poll-limit=3` 启动并返回 0。原生回放设备为 Intel RaptorLake-S Mobile Graphics，OpenGL 4.6.0 驱动 32.0.101.6129。 [Release 构建](../../../../build/d13-t04/verified-build-Release.log) · [Debug 构建](../../../../build/d13-t04/verified-build-Debug.log) · [Release 结果](../../../../build/d13-t04/release-checks.log) · [Debug 结果](../../../../build/d13-t04/debug-checks.log)

| 合同 | 匹配产物的实测 |
|---|---|
| 导入、实例、Scene v1 | 闭合 glTF/GLB 按固定源保留 sRGB 与线性 G 的不同槽解释，外部图像换代保留旧版本。UV1 缺失、零/null/窄化为零的距离、标准排斥、无回退的 required/optional 分别定位。实际编辑、撤销重做、恢复继承与 v1 打开拒绝均按原事务执行。距离的无限和继承也经过 Inspector 使用的类型化编辑入口。 [导入](../../../../build/d13-t04/volume-assets-Release.log) · [场景](../../../../build/d13-t04/volume-docs-Release.log) |
| ABI、光程和覆盖 | 生成的材质步幅为 752 B，对象步幅为 256 B，厚度绑定位于材质槽 17，透明前 D32 位于受光槽 8。线性 G=17/255 时有限/无限比为 0.955261 和 0.911980。零 G 黑色对照与源 IOR=0 的兼容路径通过。三路及两配置的 1 m 和 2 m 样点分别为 `(0.399902, 0.149902, 0.399902)` 和 `(0.199951, 0.0374756, 0.399902)`，原 D32 与后段 D32 为 0.502513 和 0.753769。镜像、MASK 两侧、混合体积/薄壁的同深获胜及 BLEND 遮挡通过。 [ABI](../../../../build/d13-t04/abi.txt) · [纹理回放](../../../../build/d13-t04/volume-map-Release.log) · [Release HDR](../../../../build/d13-t04/volume-hdr-Release.log) · [Debug HDR](../../../../build/d13-t04/volume-hdr-Debug.log) |
| 直接光与背景退路 | 出口距点光 0.4 m，入口在范围外，未吸收蓝通道预期 0.198944，实测 0.198730。启用实际 caster 后为零，曝光增加一档后为 0.397461。三条路径在同一 IBL 与阴影输入下均输出 `(0.202515, 0.103699, 0.384766)`。旋转非等比的独立世界光程为 0.836281 m，核对带偏移栅格中的投影、防前景采样、环境退路、粗糙边缘和两路 View 的剪切回退。 [逐灯与三路](../../../../build/d13-t04/volume-light-Release.log) · [投影与双路](../../../../build/d13-t04/volume-projection-Release.log) |
| 准入及 Shader 代 | 冷包缺少采样深度时定位到 `volumeOpaqueDepth`，保留主路旧薄壁票据，另一路继续交付。热更对未选中的同类坏角色拒绝发布；修复后由第 1 代推进至第 2 代，并通过共享接口变动进入第 3 代。源缓存同口径共驻 248 项、37,522,348 B，38 MiB 上限通过，原 34 MiB 对照在 35,504,316 B 处拒绝继续接纳。原生每步预算为 1。 [Release 冷包](../../../../build/d13-t04/volume-cold-Release.log) · [Debug 冷包](../../../../build/d13-t04/volume-cold-Debug.log) · [合法热代](../../../../build/d13-t04/volume-hot-Release.log) · [原预算对照](../../../../build/d13-t04/volume-hot-first-Release.log) |

用 T03 回放入口的隔离副本链接本次正式库，匹配当次接受票据读取显示前 HDR 和深度。T03 薄壁顺序及逐灯回归也在本次 Release 重新运行。当前范围为上述单设备、单样本配置与登记样点。人工逐个操作 Inspector 控件、其他设备及性能采样未执行。 [准备脚本](../../../../build/d13-t04/PrepareProof.py) · [编译](../../../../build/d13-t04/CompileProof.ps1) · [回放](../../../../build/d13-t04/RunProof.ps1) · [薄壁路由](../../../../build/d13-t04/routes-Release.log) · [薄壁逐灯](../../../../build/d13-t04/lighting-Release.log)

<a id="a-handoff"></a>
## A 交审

基准为 `v2.0@9d0aa7f635c4ce438c60d6d5093ecf4897f58e0b`。建议 B 采用 X 档，GPT-6.2 Astra `xhigh`。独立核对重点为同一出口在灯距、阴影与屏幕深度三处的使用，体积与薄壁同批次序及回执身份，和有限 Shader 代预算下的候选保留与完整发布。 [审查问题单](../../../../build/d13-t04/final-verify/review-signed.md) · [输入和产物清单](../../../../build/d13-t04/handoff.json) · [档位规则](../../../../Docs/Developments/AgentModels.md#review-tier)

<a id="a-review-corrections"></a>
## A 首轮整改与复验

继续使用首审的基准 commit。A 把当前工作区含新增文件、正式库、Shader 包和验证输入按 SHA-256 交接。每项修正、原生结果及 B 复核项留在同一问题编号下。 [问题单](../../../../build/d13-t04/final-verify/review-signed.md) · [整改工作区及证据清单](../../../../build/d13-t04/a-correction-1/handoff.json)

| 风险 | 首轮 A 的实测 |
|---|---|
| CR-001 至 CR-003，灯表、阴影与出口位置 | 正交远端从 8 m 缩为 5.1 m 时，蓝通道背照差为 0.198685 和 0.198730。三路均通过视锥外实际点光影图切换，零厚度薄壁视图的灯数及影图字节均为 0。出口恰在远平面时仍读到相同背景，超出 0.001 m 时走环境。两组长短光程的出口灯距为 0.4 m，HDR 背照差一致。偏移矩形、近处前景和出口阴影用既有原生样点重新检查。 [定向回放](../../../../build/d13-t04/a-correction-1/review-Release.log) · [投影复验](../../../../build/d13-t04/a-correction-1/volume-projection-Release.log) |
| CR-004 和 CR-005，光程与 HDR 指数 | 正 G 的正规和次正规光程保持相同 RGB 吸收，另有零 G 的单位透过对照。强点光加吸收的蓝通道为 0.0124207，强环境退路的蓝通道为 0.00213242，两者分别为各自单位透过率原光照对照的 1/16。 [定向回放](../../../../build/d13-t04/a-correction-1/review-Release.log) · [零 G 及兼容样点](../../../../build/d13-t04/a-correction-1/volume-map-Release.log) |
| CR-006，输入确认及事务 | 实际 ImGui 距离框确认负号和零均报告诊断并产生零条编辑。确认 1 m 后用同一编辑历史撤销到继承无限。真实厚度和颜色控件各拒绝不完整草稿。重跑 Scene v1 的覆盖、撤销、保存和非法打开。 [控件回放](../../../../build/d13-t04/a-correction-1/review-Release.log) · [Scene v1 复验](../../../../build/d13-t04/a-correction-1/volume-docs-Release.log) |

正式 Windows x64 Debug 与 Release 均构建、隐藏启动。复用已展开的 T04 夹具，使用当前正式库和 Shader 包重新链接原生回放。两配置均复验 6 项发现、三路径 HDR/深度及冷包拒绝，Release 另重跑体积逐灯、偏移投影、纹理光程、Scene v1、薄壁光照及完整代热更。热更发布到第 3 代，实测 248 项、37,567,924 B，在现有 38 MiB 上限内。原生设备为 Intel RaptorLake-S Mobile Graphics，OpenGL 4.6.0 驱动 32.0.101.6129，单样本。固定 glTF/GLB 导入沿用初版的独立验证，本轮集中覆盖修改的 View、Shader 和编辑入口。其他设备和性能未测。 [编译脚本](../../../../build/d13-t04/a-correction-1/CompileReplay.ps1) · [回放入口](../../../../build/d13-t04/a-correction-1/RunReplay.ps1) · [Release 结果](../../../../build/d13-t04/a-correction-1/checks-Release.log) · [Debug 结果](../../../../build/d13-t04/a-correction-1/checks-Debug.log)

Debug 首次回放在强环境烘焙的 40 s 等待上限处超时，冷包用例返回栈溢出。夹具把定向回放的局部数据移出共用入口后，冷包在默认栈配置下复验通过。强环境烘焙在 Debug 延长到 180 s 后仍超时。强环境倍率及既有 IBL 对照均以正式 Release 的原生回放取证。Debug 的 CR-005 定向回放使用强点光样点。 [首次日志](../../../../build/d13-t04/a-correction-1/checks-Debug-first.log) · [冷包复验](../../../../build/d13-t04/a-correction-1/cold-Debug-isolated.log) · [Debug 环境等待记录](../../../../build/d13-t04/a-correction-1/checks-Debug-env-limit.log)

<a id="b-correction-recheck-1"></a>
## B 首轮整改复核

B 已复核 CR-001 至 CR-005，原生回放通过。CR-006 的非法距离与撤销对照通过，颜色上界仍能被窄化为合法值。新增 CR-007，背向出口的聚光占用影图预算，造成有效点光漏影。当前版本交回 A，5.3 待最终签收。问题单保留修正摘要、六个文件的注释复核和下轮验收样点。 [本轮结论](../../../../build/d13-t04/final-verify/review-signed.md) · [B 六项回放](../../../../build/d13-t04/b-recheck-1/review-Release.log) · [B 新对照](../../../../build/d13-t04/b-recheck-1/adjacent.log)

<a id="a-review-corrections-2"></a>
## A 第二轮整改与复验

继续使用首轮基准及 B 的注释。CR-006 的实际 RGB 输入先按双精度校验范围，确认 `1.00000001` 产生诊断，场景与历史保留原值，合法 `1` 产生一次可撤销编辑。复用原距离、厚度及颜色草稿对照，覆盖数值确认的直接消费者。 [Release 原生记录](../../../../build/d13-t04/a-correction-2/corrections-Release.log) · [Debug 原生记录](../../../../build/d13-t04/a-correction-2/corrections-Debug.log)

CR-007 沿用首轮的灯表和有限外锥支持查询。4 MiB 影图预算下，背向出口及外锥从侧面与出口盒分离的聚光均报告无接收覆盖。两次开灯时点光保持六面 256 边长、1,572,864 B 和受遮挡 HDR 蓝通道 0，与无聚光对照相符。有效视锥外聚光和点光在 Forward、Forward+、Deferred 均有真实影图。caster 使 HDR 蓝通道从 0.198730 降至 0，零厚度薄壁对照的画外灯数和影图占用为 0。 [阴影规格](specs/shadow-planning/spec.md) · [定向回放源码](../../../../build/d13-t04/a-correction-2/Replay.cpp)

本轮重新构建并隐藏启动正式 Debug 与 Release，使用各自的正式库和 Shader 包复验上述样点及三路径 HDR/D32。Release 还重跑薄壁逐灯和匹配阴影对照。首次整改的吸收端点、背景偏移投影及冷热 Shader 代记录用于本轮未触及的相关合同。原生验证覆盖 Intel RaptorLake-S Mobile Graphics，OpenGL 4.6.0 驱动 32.0.101.6129 的单样本配置。 [编译入口](../../../../build/d13-t04/a-correction-2/CompileReplay.ps1) · [回放入口](../../../../build/d13-t04/a-correction-2/RunReplay.ps1) · [Release 汇总](../../../../build/d13-t04/a-correction-2/checks-Release.log) · [Debug 汇总](../../../../build/d13-t04/a-correction-2/checks-Debug.log) · [当前输入与证据](../../../../build/d13-t04/a-correction-2/handoff.json)

<a id="b-final-acceptance"></a>
## B 第二轮整改复核与签收

D13-T04 在 `v2.0@9d0aa7f635c4ce438c60d6d5093ecf4897f58e0b` 的登记工作区通过独立复核，CR-001 至 CR-007 全部关闭。A 建议 X 档；B 为独立 Codex 会话，维护者未提供实际档位、模型及推理级别。签收清单覆盖含未跟踪文件的工作区、正式产物和复验证据。 [B 签收清单](../../../../build/d13-t04/b-recheck-2/signed-inputs.json)

| 问题 | 已验收行为与证据 |
|---|---|
| CR-001、CR-007 | 可见体积能从视锥外的出口取得局部光及匹配影图。4 MiB 下与两类接收域均分离的聚光不挤占点光六面，实际照到出口的聚光在三路径接受遮挡。外锥接触与分离另经 CPU 入口核验。 [Release](../../../../build/d13-t04/b-recheck-2/corrections-Release.log) · [Debug](../../../../build/d13-t04/b-recheck-2/corrections-Debug.log) · [接触边界](../../../../build/d13-t04/b-recheck-2/contact.log) |
| CR-002、CR-003 | 有限远平面上的出口保留背景，真正越界及近处遮挡走环境。1 m 与 33,554,432 m 光程下保留相同的 0.4 m 灯距。 [光学](../../../../build/d13-t04/b-recheck-2/optics-Release.log) · [前景及双 View](../../../../build/d13-t04/b-recheck-2/volume-projection-Release.log) |
| CR-004、CR-005 | 正 G 的两组等比长度保持黑色及有限吸收，零 G 仍全透。强点光与强环境经衰减后的可表示贡献均保留为对应对照的 1/16。 [光学](../../../../build/d13-t04/b-recheck-2/optics-Release.log) · [纹理](../../../../build/d13-t04/b-recheck-2/volume-map-Release.log) |
| CR-006 | 非法距离、不完整草稿及越过颜色上界的 `1.00000001` 均不生成编辑。合法颜色端点和有限距离可以提交，撤销恢复继承值。 [实际控件与事务](../../../../build/d13-t04/b-recheck-2/corrections-Release.log) |

B 确认固定源与实例覆盖、Draw 与出口范围、Shader 光程和图绑定、View 回执及 Inspector 的最终注释可读。第二轮补明了影响球粗筛与影锥精筛的职责。B 实跑 Debug/Release 三路径 HDR、D32 和本轮整改，Release 另以当前库及包复验光学和冷热代。热更恢复到第 3 代，共驻 37,567,924 B。证据覆盖单台 Intel OpenGL 4.6 单样本；首轮 Debug 强环境烘焙超时，该样点由本轮 Release 确认。正式构建和隐藏启动引用 A 的第二轮记录。5.4 留给 A。 [三路 HDR/D32](../../../../build/d13-t04/b-recheck-2/volume-hdr-Release.log) · [冷包](../../../../build/d13-t04/b-recheck-2/volume-cold-Release.log) · [完整热代](../../../../build/d13-t04/b-recheck-2/volume-hot-Release.log)

<a id="final-verification"></a>
## A 最终验证

B 签收的基准为 `v2.0@9d0aa7f635c4ce438c60d6d5093ecf4897f58e0b`。A 在重建前核对 65 项工作区输入与 383 项验证输入及产物，全部匹配。工作区包含 B 对出口影响球和有限影锥的两处注释。源输入留存字节原件，重建后另登记两套 `Physara.exe` 和 `PhysaraRenderer.lib` 的新摘要。250 个正式 Shader 包及生成接口字节与签收清单相符。 [签收核验](../../../../build/d13-t04/final-verify/signed-intake.json) · [构建及回放产物摘要](../../../../build/d13-t04/final-verify/native-verification.json)

| 原生检查 | 签收源码结果 |
|---|---|
| Windows x64/MSVC Debug、Release | 两配置均构建正式 `Physara` 并以 `--hidden --poll-limit=3` 启动，退出码均为 0。观察程序重新链接当前正式库。 [Debug](../../../../build/d13-t04/final-verify/checks-Debug.log) · [Release](../../../../build/d13-t04/final-verify/checks-Release.log) |
| 三路 HDR/D32，两配置 | 单样本 Forward、Forward+、Deferred 的 1 m 和 2 m 样点均为 (0.399902, 0.149902, 0.399902) 和 (0.199951, 0.0374756, 0.399902)，透明前及后段 D32 为 0.502513 和 0.753769。六组观测的数值与 B 签收一致，Shader 角色、MASK、同深次序及 BLEND 遮挡通过。 [Debug 三路](../../../../build/d13-t04/final-verify/volume-hdr-Debug.log) · [Release 三路](../../../../build/d13-t04/final-verify/volume-hdr-Release.log) |
| Release 编辑及影图预算 | 16 条样点观察与 B 签收回放一致。颜色上界越界产生诊断和零条编辑，合法值可撤销。4 MiB 下，背向及从出口盒旁掠过的聚光均保住点光六面，其 HDR 蓝通道保持为 0。照到出口的聚光和点光在三路径均观察到 caster 将蓝通道由 0.198730 降至 0。 [定向回放](../../../../build/d13-t04/final-verify/corrections-Release.log) · [外锥接触证据](../../../../build/d13-t04/b-recheck-2/contact.log) |
| Release 固定源与 Scene v1 | 隔离夹具复跑 glTF/GLB、共享图像的线性 G 和 sRGB 用途、UV1 与固定源图像换代。非法长度、缺失依赖、标准排斥均定位，optional 回退按实际能力交付。场景 v1 复跑继承、有限值、显式 null、稀疏覆盖、撤销重做、保存重开及非法打开。 [导入](../../../../build/d13-t04/final-verify/volume-assets-Release.log) · [场景文档](../../../../build/d13-t04/final-verify/volume-docs-Release.log) |

| 规格 | 实现与场景依据 |
|---|---|
| [静态 glTF 导入](specs/static-gltf-import/spec.md) · 2 条需求 | 通过源校验的体积材质保留原单位及独立厚度采样，固定材质扩展报告沿实际依赖和回退。当前导入回放验证新增场景，既有材质能力沿原验收。 [材质解析](../../../../Engine/Asset/GltfData.cpp) · [固定源报告](../../../../Engine/Asset/GltfImport.cpp) |
| [实例编辑](specs/editor-domain-edits/spec.md) · 1 条需求 | Inspector 的完整草稿沿类型化事务交付稀疏值。颜色上界、距离、恢复继承及实际角色由本轮编辑回放和已签收的双 View 对照核对。 [Inspector](../../../../Editor/Panels/PhysicalInspector.cpp) · [领域合成](../../../../Engine/Scene/SceneMaterial.cpp) |
| [场景文档](specs/scene-document-persistence/spec.md) · 1 条需求 | v1 编解码区分字段缺席、正米数、null 和零厚度，沿普通文档入口验证恢复及非法候选的事务边界。 [读取](../../../../Editor/Session/SceneDocumentRead.cpp) · [写入](../../../../Editor/Session/SceneDocumentWrite.cpp) |
| [表面求值](specs/static-surface-evaluation/spec.md) · 2 条需求 | 实例列长、镜像绕序及 shear 退路在 Draw 准入，透射方向和光程在覆盖片元求一次。三路和 B 光学证据覆盖线性 G、次正规路径、零光程、无限距离和强亮度吸收。 [Draw](../../../../Engine/Renderer/Draw/StaticDraw.cpp) · [光程](../../../../Shaders/Lighting/Volume.glsl) · [B 光学](../../../../build/d13-t04/b-recheck-2/optics-Release.log) |
| [逐灯](specs/punctual-lighting/spec.md) · 3 条需求 | 完整灯集沿可达接收点准备，入口和出口独立求值。光程 1 m 与 33,554,432 m 共用 0.4 m 灯距对照，实际验证近深处有限灯、画外接收、逐灯可见性和薄壁兼容。 [灯集](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp) · [逐灯](../../../../Shaders/Lighting/Punctual.glsl) · [薄壁回归](../../../../build/d13-t04/a-correction-2/lighting-Release.log) |
| [阴影规划](specs/shadow-planning/spec.md) · 1 条需求 | 有限影锥接触及分离从 CPU 入口核对。分离的聚光在选择影图预算前拒绝，三路径真实读回保持点光六面及有效聚光可见性。 [有限影体](../../../../Engine/Renderer/Lighting/ShadowVolumes.cpp) · [预算](../../../../Engine/Renderer/Lighting/ShadowPlan.cpp) |
| [环境光](specs/environment-lighting/spec.md) · 1 条需求 | 当前预曝光背景按可用性与预滤波环境混合，直接和间接透射各应用一次共享吸收。已签收证据覆盖背景边缘、域外、前景及 +1 EV，强环境透射保留解析端点。 [间接透射](../../../../Shaders/Lighting/Transmission.glsl) · [偏移及环境](../../../../build/d13-t04/b-recheck-2/volume-projection-Release.log) |
| [颜色合成](specs/static-forward-rendering/spec.md) · 1 条需求 | 实际 Draw 使用冻结背景和透明前 D32，Refractive 写独立的后段 D32。已签收的远端、偏移和前景对照与当前三路径覆盖读回共同核对资源职责。 [图声明](../../../../Engine/Renderer/Paths/Forward.cpp) · [远端](../../../../build/d13-t04/b-recheck-2/optics-Release.log) |
| [Shader 代](specs/shader-generation-reload/spec.md) · 1 条需求 | 四个体积角色沿反射验证厚度、透明前 D32 及原背景绑定。复用同一批产品包的 B 冷拒绝和完整热代证据，缺项定位到 `volumeOpaqueDepth`，恢复到第 3 代，共驻 248 项、37,567,924 B。 [准备](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp) · [冷包](../../../../build/d13-t04/b-recheck-2/volume-cold-Release.log) · [热代](../../../../build/d13-t04/b-recheck-2/volume-hot-Release.log) |
| [View 准备](specs/view-preparation/spec.md) · 1 条需求 | 剪切限制和实际体积角色按实例、View 及票据确认。复用 B 的偏移双路剪切回放、冷拒绝时两路票据及热候选恢复，并以当前匹配的三路径角色和深度复验。 [View 回执](../../../../Engine/Renderer/View.cpp) · [双路](../../../../build/d13-t04/b-recheck-2/volume-projection-Release.log) · [冷包回执](../../../../build/d13-t04/b-recheck-2/volume-cold-Release.log) |

14 条新增或更新需求与当前实现相符。21 个新增场景按表中本轮回放和签收证据核对，随更新保留的 20 个既有场景沿原验收记录及其直接消费者核对。设计中的固定源所有权、mesh 厚度与世界米制距离、逐灯及环境预曝光、透明前和后段深度分工与实现一致。OpenSpec 1.13.2 严格校验通过。原生范围为 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0 驱动 32.0.101.6129、单样本。强环境吸收与完整冷热代沿用 B 的 Release 证据，Debug 环境烘焙超时仍记为原验证限制。 [设计](design.md) · [严格校验](../../../../build/d13-t04/final-verify/openspec-change-validation.json)

<a id="archive-closeout"></a>
## 规格同步与归档

- 同步 10 份主规格，新增 9 条需求、更新 5 条需求。21 个新增场景进入主规格，受更新需求包含的 20 个既有场景均保留。45 份主规格通过 OpenSpec 1.13.2 严格校验，同步结果与归档增量逐项比对。 [合并计划](../../../../build/d13-t04/final-verify/spec-merge-plan.json) · [归档后比对](../../../../build/d13-t04/final-verify/spec-merge-archived.json) · [主规格校验](../../../../build/d13-t04/final-verify/openspec-post-archive-validation.json)
- B 已关闭 CR-001 至 CR-007，并通过最终注释验收。A 建议 X 档（GPT-6.2 Astra `xhigh`），B 的实际配置由维护者登记。保留签收问题单原件及重接归档链接后的阅读版。 [B 最终签收](#b-final-acceptance) · [签收原件](../../../../build/d13-t04/final-verify/signed-source/Docs/CodeReview.md) · [签收问题单](../../../../build/d13-t04/final-verify/review-signed.md)
- 2026-11-30 按 spec-driven 归档，14 项任务完成。开发计划登记 D13-T04 验收及 D13-T05 前置结论。归档后核对主规格、路径及签收原件，再按模板复位当前问题单。 [归档回执](../../../../build/d13-t04/final-verify/openspec-archive.json) · [当前阶段](../../../../Docs/Developments/Developments.md#current-stage) · [D13-T05](../../../../Docs/Developments/D12-D13-Materials.md#d13-t05)
