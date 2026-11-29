# Tasks

## 1. 标准资产与实例状态

- [x] 1.1 扩展只读材质、图像用途、glTF/GLB 字段和 Primitive 槽校验。用正式 Asset 入口读同一最小 glTF 与 GLB，核对默认值、反向端点、R/G 用途、独立 sampler/UV 及无额外切线前提。仅替换参与导入的外部图像，确认新旧固定依赖身份。各取一个可区分值域错误和有效 UV 缺失的负例，核对定位及无部分发布。 [导入规格](specs/static-gltf-import/spec.md)
- [x] 1.2 落地薄膜的组合规则与固定材质诊断。沿相同材质分别用 required/optional 表达不支持的叠层，核对拒绝或省略、其它响应、实际图像依赖及每材质原因。补一个标准排斥项，并用合法清漆联用及零效果对照确认无误拒绝。 [有效范围](design.md#input-and-profile)
- [x] 1.3 接入 Scene 类型化覆盖与 v1 读写和恢复。用两个同源实例和一份文档往返串联独立字段/槽、显式零、反向 nm 端点、单项清除及 Undo/Redo。对照旧 v1 和一次非法组合或槽的恢复，确认当前文档、路径、版本和实例保有资格。合用该夹具驱动 3.3 的实际交付检查。 [编辑规格](specs/editor-domain-edits/spec.md) · [文档规格](specs/scene-document-persistence/spec.md)

## 2. 材质 ABI 与共享照明

- [x] 2.1 由 `StaticForward.json` 生成扩展材质行与槽，更新编码、比较和位图消费者。以正式生成目标、生成断言及编译反射核对有效偏移、656 B 预期步长、t5 和 t14/s14、t15/s15。核对同一页中跨行访问与仅更新一项厚度或 UV 后的实际行身份，登记共同 ABI 字节增量。 [ABI 设计](design.md#abi-and-admission)
- [x] 2.2 在共享材质与 BRDF 库实现两槽采样、双阶光谱 Fresnel 和直接光。复用 1.1 的非对称纹素，按独立 UV 与线性 R/G 参考验证实际取样。用独立双精度参考点组合不同厚度与 LoH、彩色且非单位 specular 介质、纯金属和一个中间金属度，核对预算、相位和两端点。包含零强度或零厚度、基底 IOR=0 及一个会触发光程上界的合法 FP32 极值。以合适的现有着色检查或最小实际 GLSL 读回验证数值，用会偏离参考的通道或单位错误证明读回能区分实现。 [表面规格](specs/static-surface-evaluation/spec.md) · [光谱近似](design.md#fresnel)
- [x] 2.3 接入 NoV 等效 F0、一次 DFG 补偿、间接介质预算及外层清漆。用同一组样点核对 Direct、无环境 Physical、单位环境和定向环境的实际工作色，比较独立 R/G 参考和白炉样点。单独观察可区分法线的清漆贡献及仅发射对照，使用非单位 AO、曝光与零效果样点核对完整基底合成。登记近似误差和发生条件，使用一份夹具复用证明。 [环境规格](specs/environment-lighting/spec.md) · [能量设计](design.md#ibl-and-energy)

## 3. 有限角色、表面路由与编辑器交付

- [x] 3.1 接入独立薄膜和薄膜加清漆的两组有限角色，覆盖全灯、Froxel、灯光模式和阴影。同步包清单、运行时路径、各阶段布局、活动图像/采样器、实际设备上限检查和渲染器选择。以目录的 24 个增量和真实反射核对选中及未选角色的 CPU 配方。验证最重色角色的原生绑定，并核对原有角色的活动资源仍与各自配方一致。 [Shader 规格](specs/shader-generation-reload/spec.md)
- [x] 3.2 将活动薄膜接入既有 ForwardExtension 和表面路由。用一组 OPAQUE/MASK 配对读回查实际覆盖、表面、G3、准备及 RenderGraph 资源读。用同一测试输入撤去颜色包或超出薄膜颜色纹理预算，确认独立表面与阴影沿各自资格工作。检查无薄膜请求走已有角色，以及仅颜色 UV 与真实图像不进入独立表面或覆盖。 [渲染规格](specs/static-forward-rendering/spec.md) · [路由设计](design.md#routing-and-authoring)
- [x] 3.3 接入 Physical Inspector、准备原因和 `RenderedLayerColors` 的正常颜色身份。复用 1.3 的双实例和 3.2 的缺包恢复，核对当前因子、nm 单位、基底与清漆联用角色、固定源降级和正常提交。使用一次反向图层编辑冲突并对照诊断或独立表面提交，核对历史、失败原因和最后正常受光票据。显式零与恢复后的联用色分别具备可核对的角色身份。 [编辑规格](specs/editor-domain-edits/spec.md)

## 4. A 实际构建和跨路径验收

- [x] 4.1 从项目正式目标构建 Windows x64 Debug/Release、配对 Shader 包并运行现有隐藏启动入口。在实际 GL 上使用同 ABI 的一个缺失厚度槽包验证冷准备及未选热候选的可定位拒绝。恢复合法输入，沿真实 `SourceReload` 验证上一活动代在场时整个新候选可用，记录条目、实际字节、共驻峰值、逐帧原生工作及新正常票据。现有定额确实超限时保留日志，按测得值及必要余量修正并复验。 [构建说明](../../../../Docs/Build.md) · [Shader 准入](specs/shader-generation-reload/spec.md)
- [x] 4.2 用同一冻结单样本场景比较 Forward、Forward+ 和 Deferred 的 Direct 及带环境 Physical，复用 2.2–3.3 的标样与合法产品输入。选用相交核心、活动薄膜、薄膜加清漆同场标样、MASK 孔洞和等深竞争，固定曝光、方向/局部灯及实际阴影。用各自匹配的票据核对工作域 HDR、D32、影图和 Deferred G1/G3，并保留能辨认厚度、视角和金属/介质差异的参考图与数值。已有材质回归只重放因 ABI 或共享光照变化而失去等同证据的用途。 [三路径基准](../../../../Docs/Performance/ThreePathReference.md#quality) · [渲染规格](specs/static-forward-rendering/spec.md)

## 5. 独立审查、整改与签收

- [x] 5.1 Agent A 在本地验收达标后登记基准、工作区和相关未跟踪输入、命令与结果、实际设备、正式包、夹具、接受票据及范围。按实际改动推荐 B 的 X/Y/Z 档位，写明光谱与 DFG 能量、已选/未选绑定和双代发布的难核对点。以问题单、签名摘要和可复现结果匹配为交接完成条件，维护者调度独立会话。 [问题单](../../../../build/d12-t05/final/review-signed.md) · [分级依据](../../../../Docs/Developments/AgentModels.md#review-tier)
- [x] 5.2 Agent B 独立核对当前源、完整第一方文件和直接消费者，按风险复查所登记的原生或数值证据。记录实际档位、模型和推理级别，补齐与实际实现一致的职责、接口及流程注释。以问题单记录发现、范围、结论和注释覆盖为完成条件。 [独立审查闭环](../../../../AGENTS.md#review-loop)
  - 2026-11-28 B 完成首审与注释，登记 CR-001 至 CR-005。掠射光照、错误颜色包及 OPAQUE 图依赖已有独立探针结果。Inspector 的同值覆盖缺口由控件到编辑命令的源码路径确认。当前交 A 整改，B 签收留在 5.4。 [本轮问题单](../../../../build/d12-t05/final/review-signed.md)
- [x] 5.3 Agent A 按稳定 CR 编号整改、自检并更新交接输入与证据。影响 GLSL、生成结果或照明时用匹配输入核对相关回归。无整改项时登记不适用及相应的 B 结论。 [整改规范](../../../../.agents/skills/physara-review/SKILL.md)
- [x] 5.4 Agent B 独立复核修正和注释。以实际签收的源码、产品包、已登记证据及全部正式发现的复核状态为完成条件。未通过时继续同一轮编号和交接。 [复核规范](../../../../AGENTS.md#review-loop)
  - 2026-11-29 B 首次整改复核。CR-001 至 CR-005 通过。复核覆盖绑定的使用方时，新登记 CR-006（Deferred 专用绑定失败时本帧 Forward 提交中断）与 CR-007（纯颜色的同源 OPAQUE/MASK 实例拆批）。两项均已原生复现，待 A 整改并交回，本项继续保持开放。 [逐项复核与注释](../../../../build/d12-t05/final/review-signed.md) · [B 路径和批次记录](../../../../build/d12-t05/b-recheck/path-and-batches.log)
  - 2026-11-29 B 第二次整改复核。Debug 与 Release 均通过 CR-006 的同帧 Forward 回退及 CR-007 的间接命令读回，Release 冷暖覆盖对照通过。新增 CR-008：安全槽将 40 B 间接缓冲缩至 20 B 时可被自身的旧缓存阻塞，设备条目上限下连续三次未能准备；仅释放已完成的旧槽缓存后，同样压力下取得新票据。CR-001 至 CR-007 已关闭，本项待 CR-008 整改复核后签收。 [当前问题单](../../../../build/d12-t05/final/review-signed.md) · [B 原生驻留对照](../../../../build/d12-t05/b-recheck-2/resize.log)

  - 2026-11-29 B 签收。基准 `b6c8876caf0be0739a6b1f1b74c76252de0f85c1` 加 A 第三次整改及 B 对 `PlanDraws` 的注释。CR-001 至 CR-008 全部关闭。B 核对 A 的 626 项摘要，独立重放 Debug、Release 的满额替换、同帧回退和合批。4,096 项满额下，票据 4 缩至 20 B，票据 5 同形零写入，票据 6 扩回 40 B。两种配置的图读取范围及 GPU 命令正确，HDR、D32 读回逐位一致。完整三路径和冷暖覆盖引用 A 第三次结果，角色准入与完整 SourceReload 引用包和生成接口一致的第二次结果。源码正确性与注释可读性均通过。 [B 签收版本](../../../../build/d12-t05/b-recheck-3/signed-inputs.json) · [B 满额回放](../../../../build/d12-t05/b-recheck-3/resize-Release.log) · [逐项结论](../../../../build/d12-t05/final/review-signed.md)

## 6. 签收后最终验证与归档

- [x] 6.1 Agent A 在 B 签收后执行最终 verify。比对签收源、改动和产物身份，按正式运行环境重放必要的原生三路径及最相关的就绪检查，复用身份相同的证据。记录实际运行、复用和未覆盖的合同、设备范围及限制，严格校验 change，确认各需求的可复查结果均已交付。 [项目验收](../../../../Docs/Architecture.md#tests)
- [x] 6.2 Agent A 同步七份规格增量到各主规格，核对更新项原场景保留并以 OpenSpec strict 验证主规格和变更。 [提案能力清单](proposal.md#capabilities)
- [x] 6.3 Agent A 留存签收版问题单、A/B 配置与实际证据，归档并更新 D12-T05 状态、当前阶段和归档引用。验明归档与引用一致后按模板重置当前问题单。 [当前阶段](../../../../Docs/Developments/Developments.md#current-stage) · [空模板](../../../../Docs/CodeReview.md.tpl)

测试夹具、故障注入、脚本、临时工程、原图及读回归入 `build/d12-t05/`。优先用可重建的自制薄膜标样和已有获准参考，记录输入身份、来源与许可。每路以匹配的正常接受票据对应 RGBA16F、Reverse-Z D32、覆盖和 Deferred 分类，跨路径逐位比对覆盖及深度。HDR 按已登记的量化规则比较，新薄膜直接光和 IBL 的独立数值样点须先固定输入、误差依据及配方。核心像素重建沿用三路径参考的既有容差。达到上述证据条件后停止，仅在输入、失败或具体覆盖缺口变化时增加回放。 [验证范围](../../../../.agents/skills/physara-verification/SKILL.md) · [三路径样例与判据](../../../../Docs/Performance/ThreePathReference.md#quality)

<a id="a-local-verification"></a>
## A 本地验证

- 已用正式 Release 库回放 glTF/GLB，核对缺省值、反向厚度、同图独立线性 R/G 槽、采样器、有效 UV 及换图后的固定记录。required 冲突拒绝并保留上一个发布版本，optional 冲突保留原活动层并省略薄膜图像依赖。两个同源实例通过显式零、清除、Undo/Redo 和 v1 往返。非法恢复保有活动文档及路径。 [原生检查](../../../../build/d12-t05/film-assets-final-Release.log) · [自制标样](../../../../build/d12-t05/Fixtures.py)
- 共享直接光、无环境 Physical、单位与定向环境、清漆法线/发射、材质 AO 和 +1 EV 使用正式 Release 的实际工作色。103 组 RGB 对照通过独立双精度、实际 DFG 表与配对读回复算。零效果恢复原基底，纯金属独立于介质镜面参数。R/G 误读和 nm 误换算的结果明显越过判据，重复应用 specular 强度的对照也被拒绝。325 nm、p=0.48 时两视角的未补偿方向反射与逐灯光谱积分最大分量差约 0.0392，记录为 NoV 等效的实时近似误差。 [数值复算](../../../../build/d12-t05/lighting-proof.json) · [原生光照回放](../../../../build/d12-t05/film-light-final-Release.log)
- 正式 Debug、Release 产品各生成 117 个 Shader 包，均通过隐藏启动。材质行 656 B，薄膜字段偏移 640，t5 继续作为材质表，新增 t14/s14 与 t15/s15 只在对应颜色片元活跃。最重联用角色实测 15/32 个片元纹理单元。初次 Shader 编译的保留字错误已纠正并留存原日志。 [Debug 构建](../../../../build/d12-t05/product-Debug-handoff.log) · [Release 构建](../../../../build/d12-t05/product-Release-handoff.log) · [原生准入](../../../../build/d12-t05/film-admission-final-Release.log) · [首轮编译日志](../../../../build/d12-t05/product-Release.log)
- 三路径的冻结输入配对，Direct 与 Physical 各有 32,906 个扩展像素逐位匹配，配对 D32 及十层影图逐字节一致。Deferred 获胜者交付实际基底 G1 与 G3，MASK 孔洞读到后方核心表面，等深见证使用既有胜出次序。仅修改目标的一个厚度端点，保持程序及表面读回，目标颜色改变，其余三个见证颜色一致。实例恢复与诊断按正常票据确认，联用颜色在两个层查询中返回同一身份。 [三路径读回复算](../../../../build/d12-t05/route-proof.json) · [原生回放](../../../../build/d12-t05/film-routes-final-Release.log) · [参考图](../../../../build/d12-t05/film-route-5-reference.png)
- 使用实际缺失 `iridescenceThicknessImage` 的同 ABI 冷包与未选热角色，确认可定位拒绝及兼容代恢复。独立 OPAQUE 表面上传 4 B 表面占位，MASK 表面上传 20 B 覆盖图及表面占位，两个表面均无薄膜图像上传。24 MiB 在第二代准备时拒绝并保留旧代。据实际包体积将有界默认值提高至 32 MiB 后，正式 SourceReload 在薄膜、清漆、IBL 和阴影的实际颜色计划上发布两次完整代。活动代与候选代共驻峰值 225 项、32,198,204 B，每帧原生准入保持最多 1 项。 [缺项与独立表面](../../../../build/d12-t05/film-fault-final-Release.log) · [24 MiB 对照](../../../../build/d12-t05/film-reload-24MiB-Release.log) · [完整重载](../../../../build/d12-t05/film-reload-final-Release.log)
- 本地证据覆盖 Windows x64 的 Debug、Release 构建与隐藏启动，以及单设备的 Release 原生 OpenGL 4.6.0、单样本、关闭 VSync 回放。A 建议 B 采用 X 档 GPT-6.2 Astra `xhigh`，联合审查光谱与 DFG 能量、清漆叠层、两组颜色包准入、独立表面与双代发布。B 实际配置由维护者调度后记录。 [本轮问题单](../../../../build/d12-t05/final/review-signed.md) · [SHA-256 交接清单及复现命令](../../../../build/d12-t05/handoff.json)

<a id="a-correction"></a>
## A 整改与自检

- CR-001 保留掠射折射和视向反解的小量。四组原生掠射对照覆盖 IOR=1、紧邻 1 的 FP32 IOR、厚膜 DC 和极大输入。325 nm 的 F0eq 三分量为 (0.510662, 0.510539, 0.510521)，Physical 补偿和单位 IBL 与双精度参考一致。 [原生与参考](../../../../build/d12-t05/a-correct/grazing-proof.json)
- CR-002 与 CR-003 精确限定薄膜家族实际消费的阶段 IO，并从最终 IR 核对两个独立采样对。额外清漆属性和交换采样器的包分别在冷准备和未选热候选被拒绝，活动核心 Pipeline 保留，合法候选恢复。全部 24 个薄膜角色通过原生准入，不同寻址模式的着色结果匹配参考。 [额外输入](../../../../build/d12-t05/a-correct/extra-input.log) · [交换采样器](../../../../build/d12-t05/a-correct/crossed-samplers.log) · [寻址读回](../../../../build/d12-t05/a-correct/corrected-samplers.log)
- CR-004 核对共帧和已接受基色图后的逐 Pass 图像身份、实际提交及 D32。OPAQUE 用占位绑定，MASK 用真实基色，保留 100 个可辨认孔洞像素。暖态颜色继续使用同一已经接受的基色图，材质纹理上传为 0。缺少薄膜颜色包时，独立 OPAQUE 与 MASK 表面仍分别只上传 4 B 和 20 B。 [覆盖图与 D32](../../../../build/d12-t05/a-correct/corrected-coverage.log) · [独立表面回放](../../../../build/d12-t05/a-correct/film-fault.log)
- CR-005 以真实 ImGui 控件的键盘事件提交继承的零，实际编辑事务保留活动 sheen。v1 编解码保有目标的显式零，重置、撤销、重做与同源实例隔离通过。 [已产生的 v1](../../../../build/d12-t05/a-correct/probe/inspector.scene.json) · [操作记录](../../../../build/d12-t05/a-correct/corrected-inspector.log)
- 最终 Debug 和 Release 正式构建与隐藏启动通过，各有 117 个包。最终 Release 八项原生回放全部通过，涵盖 103 组 RGB 复算、Direct 与 Physical 各 32,906 个扩展像素逐位一致，以及配对 D32、十层影图和合法重载。完整候选在 32 MiB 中共驻 225 项、32,268,028 B，单步原生准入仍为 1。原生角度和错误角色检查使用 Intel RaptorLake-S OpenGL 4.6.0 驱动 32.0.101.6129，正式渲染回放使用 NVIDIA RTX 4080 Laptop GPU OpenGL 4.6.0 驱动 621.01。GPU 图读以声明及实际提交检查，性能结论留给独立测量。 [数值参考](../../../../build/d12-t05/a-correct/lighting-proof.json) · [三路径](../../../../build/d12-t05/a-correct/route-proof.json) · [双代发布](../../../../build/d12-t05/a-correct/film-reload.log)

同一问题单保留 B 首审和注释记录。B 首次复核通过本节的 CR-001 至 CR-005。 [本轮问题单](../../../../build/d12-t05/final/review-signed.md) · [首次整改复现清单](../../../../build/d12-t05/a-correct/handoff.json)

<a id="a-correction-2"></a>
## A 第二次整改与自检

- CR-006 在选路前准备候选专用 SurfaceAux 集合，准备失败时保留有效的 Forward 计划。Debug 与 Release 均重放一次原生集合工厂分配失败，拒绝帧正常提交 Forward，票据 9→10，场景内容版本 3→4，并接受当帧相机。Deferred 请求及绑定失败原因仍可读，合法候选随后以票据 12 正常提交。 [Debug 拒绝与恢复](../../../../build/d12-t05/a-correct-2/switch-Debug.log) · [Release 拒绝与恢复](../../../../build/d12-t05/a-correct-2/switch-Release.log)
- CR-007 的同源 OPAQUE 与 MASK 双实例在纯颜色阶段合为 1 批、1 条实例命令。启用预深度后按绑定拆为 2 条，GPU 读回的 `firstInstance:instanceCount` 由 `[0:2]` 变为 `[0:1,1:1]`，关闭后恢复 `[0:2]`。暖态间接存储复用且无新写入，HDR、D32 逐位相同。另以冷、暖逐 Pass 声明和 D32 检查覆盖，MASK 读取真实基色并保留 100 个孔洞像素。 [Debug 间接参数](../../../../build/d12-t05/a-correct-2/split-Debug.log) · [Release 间接参数](../../../../build/d12-t05/a-correct-2/split-Release.log) · [覆盖回归](../../../../build/d12-t05/a-correct-2/corrected-coverage-Release.log)
- Windows x64 Debug、Release 正式构建和隐藏启动通过，各 117 个产品包。Intel RaptorLake-S OpenGL 4.6.0 驱动 32.0.101.6129 完成单样本原生回放。新 Release 包通过 24 个薄膜角色准入。Direct 与 Physical 各 32,906 个扩展像素在三路径间逐位一致，D32 与十层阴影读回相符。完整 SourceReload 的双代共驻为 225 项、32,268,028 B，低于 32 MiB，每步最多一项原生准入。 [角色准入](../../../../build/d12-t05/a-correct-2/film-admission-Release.log) · [三路径读回](../../../../build/d12-t05/a-correct-2/route-proof.json) · [完整重载](../../../../build/d12-t05/a-correct-2/film-reload-Release.log)
- A 已登记本次整改输入、复现命令及 SHA-256。先前的掠射、两类错误包和 Inspector 键盘回放沿用 B 首次复核记录。B 第二次复核已关闭 CR-006、CR-007。 [问题单](../../../../build/d12-t05/final/review-signed.md) · [第二次整改复现清单](../../../../build/d12-t05/a-correct-2/handoff.json)

<a id="a-correction-3"></a>
## A 第三次整改与自检

- CR-008 在安全帧槽确定有效策略的间接参数跨度后归还不匹配的缓冲，再计量实际驻留。可供回退的等形缓冲继续由候选事务保活。Debug、Release 原生回放全程持有 4,084 个压力缓冲。40 B→20 B 后以票据 4 正常提交，图访问范围为 20 B，GPU 读回 `[0:2]`，记账减少 20 B。同形暖态票据 5 没有间接写入。票据 6 再扩到 40 B，读回 `[0:1,1:1]`。每次提交后设备均记账 4,096 项。 [Debug 驻留回放](../../../../build/d12-t05/a-correct-3/resize-Debug.log) · [Release 驻留回放](../../../../build/d12-t05/a-correct-3/resize-Release.log)
- 两种配置复跑 CR-006、CR-007。候选辅助绑定拒绝的同一帧仍提交本轮 Forward，票据 9→10。覆盖按实际绑定拆为两条间接命令，切回颜色恢复合批，HDR 与 D32 逐位相同。Release 的冷暖覆盖与三路径均通过，Direct、Physical 各 32,906 个扩展像素保持逐位相同。 [路径回退](../../../../build/d12-t05/a-correct-3/switch-Release.log) · [合批](../../../../build/d12-t05/a-correct-3/split-Release.log) · [覆盖](../../../../build/d12-t05/a-correct-3/corrected-coverage-Release.log) · [三路径读回](../../../../build/d12-t05/a-correct-3/route-proof.json)
- 正式 Windows x64 Debug、Release 构建与隐藏启动通过。原生回放使用 Intel RaptorLake-S OpenGL 4.6.0 驱动 32.0.101.6129。两种配置的 117 个包及 StaticForward 生成接口均与第二次整改摘要匹配，薄膜角色准入与完整 SourceReload 引用该轮结果。B 随后签收 5.4。 [本次复现清单](../../../../build/d12-t05/a-correct-3/handoff.json) · [问题单](../../../../build/d12-t05/final/review-signed.md) · [先前角色与重载验证](#a-correction-2)

<a id="final-verification"></a>
## A 最终验证

2026-11-29，在 `v2.0@b6c8876caf0be0739a6b1f1b74c76252de0f85c1` 核对 B 签收的工作区 diff、86 项源码或文档输入及登记产物。签收清单 99 项摘要匹配。第三次 A 交接的 626 项中有 622 项逐字节一致，四项差异为 B 签收注释和审查文档。两份 C++ 文件只改动独立注释行，已核对签收前后的可执行内容相同。复用签收的 Windows x64 Debug、Release 构建及每种配置的 117 个正式包。 [签收输入](../../../../build/d12-t05/final/signed-inputs.json) · [一致性核对](../../../../build/d12-t05/final/signature-verification.json)

两个正式程序重新通过 `--hidden --poll-limit=3`。以同一 Release 探针、产品包和夹具在隔离目录重放 `resize`、`film-admission`、`film-routes`。Intel RaptorLake-S Mobile，OpenGL 4.6.0 驱动 32.0.101.6129，640×480 单样本，关闭 VSync。39 项三路径读回与 18 项驻留压力读回均与签收回放逐字节相同。Direct、Physical 分别有 32,906 个扩展像素在三路径间逐位一致，核心像素在登记容差内。4,096 项满额下的票据 4、5、6 分别通过缩容、暖态零写入和再扩容。24 个薄膜角色通过准入，活动纹理单元最多 15/32，材质步长 656 B，薄膜偏移 640 B。 [运行入口](../../../../build/d12-t05/final/RunFinal.ps1) · [退出状态](../../../../build/d12-t05/final/native-exits.json) · [读回复算](../../../../build/d12-t05/final/native-verify.json)

| 能力与场景 | 实现及验收证据 |
|---|---|
| [静态 glTF 导入](specs/static-gltf-import/spec.md)（2 条需求、9 个场景） | 固定源读入薄膜默认值、两端 nm、线性 R/G 和各槽 UV，按实际材质判定 supported、required 拒绝与 optional 降级。使用已签收的 glTF/GLB、源版本更新、非法槽和组合对照，保留已验收的扩展回退场景。 [解析](../../../../Engine/Asset/GltfData.cpp) · [模型发布](../../../../Engine/Asset/GltfImport.cpp) · [导入对照](../../../../build/d12-t05/film-assets-final-Release.log) |
| [实例编辑](specs/editor-domain-edits/spec.md)（1 条需求、2 个场景） | Scene 复用同一有效材质边界，Inspector 从实际控件区分显式零和继承，并按 View 的正常受光票据报告薄膜与清漆。复用双实例、非法编辑、等待或诊断及真实键盘提交证据。 [有效材质](../../../../Engine/Scene/SceneMaterial.cpp) · [Inspector](../../../../Editor/Panels/PhysicalInspector.cpp) · [操作回放](../../../../build/d12-t05/a-correct/corrected-inspector.log) |
| [场景 v1](specs/scene-document-persistence/spec.md)（1 条需求、2 个场景） | v1 稀疏字段保留显式零、反向 nm 和独立槽，沿已有恢复事务拒绝非法字段或组合。复用旧 v1、往返和失败后保留原文档的证据。 [读入](../../../../Editor/Session/SceneDocumentRead.cpp) · [写出](../../../../Editor/Session/SceneDocumentWrite.cpp) · [文档对照](../../../../build/d12-t05/film-assets-final-Release.log) |
| [共享表面](specs/static-surface-evaluation/spec.md)（2 条需求、3 个场景） | 使用独立 R/G 槽、共享 GGX 和双阶 Fresnel；介质与金属各按 LoH 求值，零效果复用原端点，清漆按独立透过率合成。复用签收的纹素、103 组 RGB 对照、掠射和极值样点。 [Fresnel](../../../../Shaders/BRDF/Iridescence.glsl) · [逐灯求值](../../../../Shaders/Lighting/Punctual.glsl) · [数值证据](../../../../build/d12-t05/a-correct/lighting-proof.json) |
| [环境照明](specs/environment-lighting/spec.md)（1 条需求、2 个场景） | NoV 等效 F0 沿现有 DFG、环境和补偿合同求值，清漆衰减配对的完整基底间接光。复用单位环境、定向环境、清漆、AO、预曝光及薄膜 IOR=1 掠射对照。 [间接求值](../../../../Shaders/Lighting/Environment.glsl) · [数值对照](../../../../build/d12-t05/a-correct/lighting-proof.json) · [掠射对照](../../../../build/d12-t05/a-correct/grazing-proof.json) |
| [三路径交付](specs/static-forward-rendering/spec.md)（1 条需求、2 个场景） | 同一材质和波瓣交付三路径。最终重放等深、MASK 孔洞、核心资格、HDR、D32、影图及 Deferred G1/G3。复用独立表面缺包、覆盖图、同帧回退和合批证据。 [Draw 准备](../../../../Engine/Renderer/Draw/StaticDraw.cpp) · [最终读回](../../../../build/d12-t05/final/native-verify.json) · [独立表面](../../../../build/d12-t05/a-correct/film-fault.log) · [签收问题单](../../../../build/d12-t05/final/review-signed.md) |
| [Shader 准入](specs/shader-generation-reload/spec.md)（1 条需求、2 个场景） | 24 个正式角色重新通过，复用包摘要相同的 SourceReload、冷包及未选热候选的拒绝证据。活动代与候选共驻 225 项、32,268,028 B，处于 32 MiB 和单步一项原生准入的记录额度内。 [角色检查](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp) · [本轮准入](../../../../build/d12-t05/final/film-admission-Release.log) · [完整重载](../../../../build/d12-t05/a-correct-2/film-reload-Release.log) |

七项能力的 9 条需求及 22 个场景均映射到签收实现和实测或复用证据。固定源所有权、共享薄膜模型、有限角色和独立表面与设计一致。OpenSpec 1.13.2 严格校验通过。最终原生像素与压力证据覆盖上述 Release 设备和样本配置，Debug 复验覆盖启动。更广泛的扩展组合与能力回归由 D12-T06 验收。 [设计](design.md) · [变更严格校验](../../../../build/d12-t05/final/openspec-change-validation.json)

<a id="archive-closeout"></a>
## 规格同步与归档

- 七份主规格已合并薄膜增量，新增 8 条需求、更新 1 条需求。更新项保留原有 5 个场景及原文，补充薄膜 CPU 支持报告。再次合并的预检结果与已同步的文件相同。全部 45 份主规格及本 change 通过严格校验。 [同步摘要](../../../../build/d12-t05/final/spec-sync.json) · [主规格严格校验](../../../../build/d12-t05/final/openspec-sync-validation.json) · [变更严格校验](../../../../build/d12-t05/final/openspec-post-sync-change-validation.json)
- A 为本工作包开发、整改与最终验证会话，B 由维护者独立调度。A 建议 B 使用 X 档 GPT-6.2 Astra `xhigh`，联合检查光谱与 DFG 能量、清漆叠层、冷包与未选角色准入及双代发布。B 的实际档位、模型和推理级别未登记。签收原文及 A/B 证据已留存。 [签收问题单](../../../../build/d12-t05/final/review-signed.md) · [B 签收清单](../../../../build/d12-t05/final/signed-inputs.json)

- 2026-11-29 以 `spec-driven` 归档 `add-iridescence-material-profile`，18 项工作全部完成。归档后的 45 份主规格通过严格校验，活动列表为空。开发计划已登记 D12-T05 完成，当前工作包推进到 D12-T06。 [归档回执](../../../../build/d12-t05/final/openspec-archive.json) · [归档后校验](../../../../build/d12-t05/final/openspec-main-validation.json) · [活动列表](../../../../build/d12-t05/final/openspec-post-archive-list.json) · [开发计划](../../../../Docs/Developments/Developments.md#current-stage)
- 已将 B 签收问题单按原始字节留存。确认归档路径、合入规格、签收实现及文档链接后，问题单按模板重置。 [签收原文](../../../../build/d12-t05/final/review-signed.md) · [重置前核对](../../../../build/d12-t05/final/archive-before-reset.json)
