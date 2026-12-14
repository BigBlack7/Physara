# Code Review

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查本次 change 及直接消费者。仅按交接清单核对必要的构建输入、产物身份和验证回执。勿遍历整个 `build/` 或把生成物当作产品源码审查。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | 2026-12-14，**B2 已签收 A2**。3 项 P1、4 项 P2 全部关闭，代码正确性与注释可读性均通过。[签收版本与限制](#b2) |
| 模式 / 关联范围 | [D18-T07](../../../../Docs/History/Initial.md#d18-t07) · [verify-opengl-vulkan-rendering-parity](proposal.md) · [A1 交接](tasks.md#a1-handoff) · [A2 交接](tasks.md#a2-handoff) |
| Agent-A / Agent-B 会话 | A1 实施 → B1 首审与注释 → A2 整改与自检 → B2 独立复核。交维护者调度 A 执行第 8 组收尾 |
| 待审版本 | `v2.0@afbb0961a4a2a98be49d89e60396c7bc9d0a3d0a`，无暂存，10 个已跟踪文件差异含本单，另有 change 的 6 个未跟踪文件。[A2 清单](../../../../build/d18-t07/A2/A2.json) SHA-256 `88a096587cceb620c4bda525cdfef13aa1435222f069bacb44b7f1245cab4b19`。本单及 tasks 进度另读当前内容。[首审原件](../../../../build/d18-t07/A2/before/Docs/CodeReview.md)保留 A1 和 B1 输入 |
| A 建议的审查档位 | [X 档](../../../../Docs/Iteration/AgentModels.md#review-tier)，[GPT-6.3 Astra，max](../../../../Docs/Iteration/AgentModels.md#model-mapping)。B2 重点核对半码舍入、色板两档曝光、双历史前驱与透明前附件版本、设备诊断、限额和程序证据归属 |
| B 实际审查配置 | 首审、复核均由维护者调度。两轮实际档位、模型及推理级别均待维护者确认，上行仅为 A 的建议 |
| 审查覆盖 / 排除项 | 完整核对 [窗口](../../../../Platform/VulkanDeviceHost.cpp)、[接口生成](../../../../Engine/Shader/Interface.cpp)、[Deferred](../../../../Shaders/Passes/Deferred/Lighting.glsl)、[G0](../../../../Shaders/Passes/GBuffer/Core.frag)，及对应说明、计划和增量。对照实际消费者和设备记录。维护者确认优先合格独显，允许合格核显，没有合格设备则禁用 Vulkan。本轮按 RTX 4080 Laptop 实机及能力门槛验收，不外推其他硬件。成本和部署归 T08 |
| 检查入口、结果与限制 | B 在注释前执行 `python -B build/d18-t07/Evidence.py`，6263 份文件和 95 份报告清单匹配。按 [A1 索引](tasks.md#a1-handoff)复算[原九组](../../../../build/d18-t07/a1-matrix.json)及[路径对照](../../../../build/d18-t07/a1-quality.json)，另在两端实跑 5 对 Release 观察帧。[B1 证据及限制](#b1) |
| A2 复核入口 | 从仓库根目录执行 `python -B build/d18-t07/A2/Evidence.py`，4619 件相符。见[重建及复算索引](tasks.md#a2-handoff)。本轮新增 [VulkanWindowInfo](../../../../Platform/VulkanDeviceHost.hpp) 字段，连同 [Core.frag](../../../../Shaders/Passes/GBuffer/Core.frag) 和 [VulkanDeviceHost.cpp](../../../../Platform/VulkanDeviceHost.cpp) 交 B2 复核。保留 B1 注释。Debug Vulkan 有 10 条未消费输出警告，硬件、性能与部署边界不变 |

## 问题与整改

**B1 首审记录**　原九组指定样点通过。新增的恒定基色色板在 +1 EV 下复现跨端 HDR 超差。另有一处选卡诊断缺失，以及五项验收证据缺口。以下问题描述和行号对应首审版本，各项结论以 B2 复核栏为准。

### CR-001 [P1] G0 半码附近仍会跨端选到相邻码，导致连续受光区超差

- **位置**　[Core.frag](../../../../Shaders/Passes/GBuffer/Core.frag) 第 14–21 行 `QuantizeG0BaseColor` 及 G0 写入。下游为 [DecodeCoreSurface](../../../../Shaders/Material/CoreGBuffer.glsl) 和 [DeferredLighting](../../../../Shaders/Passes/Deferred/Lighting.glsl)。
- **依据**　[配对帧要求](specs/project-baseline/spec.md)及[连续区 HDR 判据](design.md#quality)。以 GL 为参考，每个 RGB 分量须满足 `abs(Δ) ≤ 2^-12 + 0.01 × abs(GL)`。
- **问题**　`roundEven` 的输入已经过浮点幂运算。原 0.5 灰板两端均写 188，仍有合法常量在舍入分界两侧产生不同结果。B 用同一 A1 Probe、同一 GLB、Deferred None、无环境、原三灯和相机取十块平面内区，各 23×23 像素。原曝光 0/15870 个分量越界，仅改为 +1 EV 后 **1587/15870** 越界。两端均为第 2 号读回、接受票据 12，已呈现。
- **复现**　[色板与判据](../../../../build/d18-t07/native/B1/Swatches.json) 第 8 号平面的线性绿色为 `0.3539615273475647`，约合 160.50000746 码。[GL](../../../../build/d18-t07/native/B1/SwatchesEV-opengl/err) 与 [Vulkan](../../../../build/d18-t07/native/B1/SwatchesEV-vulkan/err) 在画布像素 (421,232) 的 G1 同为 (0,0,1,0)，D32 同为 0.6827309132。G0.g 为 **161 / 160**，HDR.g 为 0.08868408203125 / 0.08746337890625，差 0.001220703125，限值 0.0011309814453125。窗口只差 1 码，不能据此放过上游超差。
- **整改与验证要求**　让同一线性输入在舍入边界得到稳定且符合 sRGB8 精度的码值，保留一次附件编码、线性 AO 和原 MASK。复跑 [Swatches](../../../../build/d18-t07/native/B1/Release/Assets/Scenes/Swatches.scene.json) 与 [SwatchesEV](../../../../build/d18-t07/native/B1/Release/Assets/Scenes/SwatchesEV.scene.json)，从 G0 追至 HDR、视口和窗口，保留 0.5 对照并复核受影响的 Deferred 组合。沿用原区域及误差界。

- [x] A 已整改并自检
- A 修正与证据　按逆传递函数的精确舍入区间选码，再回到线性码中心。附件只编码一次，AO 和 MASK 不变。[分界及色板](../../../../build/d18-t07/A2/Swatch.log)复核 255 个界，原曝光和 +1 EV 各 15870 个 HDR 分量均无超限。第 8 格绿同为 161，0.5 同为 188。两端视口、窗口最多差 1 码。[九组回归](../../../../build/d18-t07/A2/a1-quality.json)与[定向统计](../../../../build/d18-t07/A2/metrics.json)通过。
- [x] B 已复核通过
- B 复核与证据　通过。以精确有理数验证 [G0 表](../../../../Shaders/Passes/GBuffer/Core.frag) 的 255 个界均落在相邻两个 FP32 之间，8 次试探访问下标 0..254。B2 用原色板和 A2 Probe 重跑 [GL](../../../../build/d18-t07/B2/SwatchesEV-opengl/err) 与 [Vulkan](../../../../build/d18-t07/B2/SwatchesEV-vulkan/err)。两档各 15870 个 HDR 分量越界均为 0。+1 EV 的 (421,232) 两端 G0.g 均为 161，HDR.g 为 0.08868408 / 0.08843994。0.5 仍为 188，AO、MASK、视口及窗口对照通过。

### CR-002 [P1] 现有体积标样完全无法区分 RGB 色散和 Single IOR

- **位置**　[Samples.py](../../../../build/d18-t07/Samples.py) 第 75–96 行、[Materials.py](../../../../build/d18-t07/Materials.py) 第 15–20、39 行及 [3.3、3.5](tasks.md)。实际消费者为 [PrepareVolumePaths](../../../../Shaders/Lighting/Volume.glsl) 与 [EvaluateIndirectTransmission](../../../../Shaders/Lighting/Transmission.glsl)。
- **依据**　[材质与透明贡献](specs/project-baseline/spec.md)、[定向场景](design.md#cases)及[色散档位](../../../specs/static-surface-evaluation/spec.md)。应从有效波段追到可区分的透射响应。
- **问题**　Neutral 同时移除体积和色散。24.875 → 24.3125 能证明薄壁与吸收体积有差异。正交正入射、平面法线和当前背景使三波段在现有输出中不可分。B 保持 [Tiles](../../../../build/d18-t07/native/B1/Release/Assets/Models/T07/Tiles.glb) 不变，只切换 [RGB](../../../../build/d18-t07/native/B1/Release/Assets/Scenes/Tiles-deferred.scene.json) 与 [Single IOR](../../../../build/d18-t07/native/B1/Release/Assets/Scenes/Single.scene.json)。两端有效档位均从 1 变为 0，TAA 相位均为 2。各端两档整幅 HDR、TAA、视口、窗口均逐字节相同，且复现 A1 的 Deferred HDR。即使所有波段都走中心路径，当前检查仍能通过。
- **整改与验证要求**　保留薄壁与吸收对照，另用可分离的斜入射、有效厚度和异色背景。只切换色散，预先给出红蓝采样方向或光程、中心绿及量化界，核对两端真实波段贡献。IOR/specular、clearcoat/sheen 目前各只有整组与 Neutral 的差分，也应为组内每项提供能区分遗漏的依据，可复用同一标样。

- [x] A 已整改并自检
- A 修正与证据　保留薄壁与吸收对照，另用斜板和三个异色带，固定 GLB 仅切换色散。两端中心从 (0.39307,0.38330,0.51709) 变为 (0.86279,0.38330,0.04791)，红蓝方向及比值符合折射推导，绿不变。单独关掉 IOR、specular、clearcoat、sheen 均可辨，最小响应仍有 18 个半精度步长。[夹具](../../../../build/d18-t07/A2/Cases.py) · [差分](../../../../build/d18-t07/A2/frames.log)
- [x] B 已复核通过
- B 复核与证据　通过。由 [Slant 模型](../../../../build/d18-t07/A2/native/bin/Release/Assets/Models/T07/Slant.glb) 的姿态、厚度和 IOR 独立求得三个出口 x 为 −0.17915、−0.34030、−0.43959 m。核对两份场景只差档位。两端各 15 点的红、蓝比值最大绝对误差分别为 0.000091 和 0.000066 以内，绿相同。逐份比较 GLB，四个关断样件各只移除目标扩展及对应声明，最小响应为 18 个半精度步长。

### CR-003 [P1] SSR 命中帧没有透明后段，无法验证历史取色和深度的来源

- **位置**　[4.1 及定向场景](tasks.md)、[Light.py](../../../../build/d18-t07/Light.py) 第 54–60 行、[Observe.hpp](../../../../build/d18-t07/Observe.hpp) 和 [Forward.cpp](../../../../Engine/Renderer/Paths/Forward.cpp) 第 4522–4538 行。
- **依据**　[跨端时域要求](specs/project-baseline/spec.md)、[配对阶段](design.md#pairing)及[反射历史](../../../specs/screen-space-reflections/spec.md)。SSR 应读取同一前驱的透明前颜色与 D32，命中和环境退路须可区别。
- **问题**　[HitTrace](../../../../build/d18-t07/reflect/HitTrace-vulkan/err) 两端第 7–9 帧在 (203,223) 确有置信度 1 的红色命中，但 `refl` 与 `hdr` 字节相同。A1 清单中导出 `refl` 的 14 个运行目录与导出 `opaqueZ`、`bg` 或 `reactive` 的目录无交集。Tiles 有折射与 BLEND，未开启 SSR。由此未覆盖需要单独复制透明前颜色的分支，误用透明后颜色或折射后 D32 也可通过。只比较 trace 峰值还无法检查未命中的最终受光。
- **整改与验证要求**　沿用透视命中样件，在反射来源前加入能改变合成颜色和代表深度的透明标记。记录透明前后两个版本、实际前驱和完成票据。按预定命中点查验 trace 及最终受光，另以同相位、相同环境的未命中点核对退路。可与 CR-005 合用一次序列。

- [x] A 已整改并自检
- A 修正与证据　红光前增加折射和 BLEND。透明前红 7.16016，合成后约 0.072，D32 从 0.006688 变为 0.007727。实际导出与图形事件完成的 GL 204→205、Vulkan 237→238 命中置信度均为 1，最终红 6.46875。错误深度使置信度归零。同环境未命中红 0.065918，与关闭 SSR 相同。[版本及受控错接](../../../../build/d18-t07/A2/all-history.log) · [回执核对](../../../../build/d18-t07/A2/History.py)
- [x] B 已复核通过
- B 复核与证据　通过。对照 [Runtime 导出与发布](../../../../Runtime/Frame.cpp) 和 [受控改动](../../../../build/d18-t07/A2/Trace.py)，复算 GL 204→205、Vulkan 237→238。同一前驱取色 17.1、D32 2.1，合成 D32 为 19.2。标记合成后红约 0.072，命中读到透明前红 7.160156，置信度 1。只错接合成深度后两端置信度均归零。未命中处的红 0.065918 与同输入关闭 SSR 一致。

### CR-004 [P2] 选卡成功时正式诊断丢失原枚举编号

- **位置**　[VulkanDeviceHost.cpp](../../../../Platform/VulkanDeviceHost.cpp) 第 301–311 行 `SelectDevice` 和第 456–462 行 `PrepareEditor`，对照 [Order.py](../../../../build/d18-t07/Order.py)。
- **依据**　[窗口增量](specs/vulkan-window-presentation/spec.md)要求诊断保留原枚举身份，[设备选择设计](design.md#devices)明确保留原下标。
- **问题**　成功分支直接返回，只有失败分支追加 `candidate=`。就绪日志仅有名称、驱动、族号等。同型同驱动设备或重复枚举时无法还原选中项。[实机的 SELECT 2](../../../../build/d18-t07/policy-0/short-vulkan/err) 和 [回退的 SELECT 0](../../../../build/d18-t07/policy-2/short-vulkan/err) 都来自临时程序额外插入的打印。
- **整改与验证要求**　在选定候选时保留或输出原下标，并与该设备的正式诊断关联。复核后枚举独显优先、同组顺序和回退至 0 号，检查成功编号来自正式路径。全拒绝仍须按尝试顺序保留首因，设备或表面丢失时停止。

- [x] A 已整改并自检
- A 修正与证据　正式窗口快照保存原枚举下标，在就绪消息中关联编号、驱动和队列族。[本机正式宿主](../../../../build/d18-t07/A2/fields/SwatchesEV-vulkan/err)选 2。[受控对照](../../../../build/d18-t07/A2/admission.log)验证同组首选 1、回退 0、全拒绝仍报首因 1，单 Intel 拒绝和两类丢失停止。成功断言取 HOST 消息，已去掉额外 SELECT 输出。
- [x] B 已复核通过
- B 复核与证据　通过。成功分支在返回前保存原下标，组内顺序不变。核对 [B2 宿主消息](../../../../build/d18-t07/B2/Swatches-vulkan/err) 中 candidate=2、RTX 4080 Laptop、族 0。复查 [8 组回执](../../../../build/d18-t07/A2/admission.log) 的正式 HOST 消息，同组合格时选 1，两次普通拒绝后选 0，全拒绝保留 1 的首因，受控设备和表面丢失均在 2 停止。

### CR-005 [P2] 运动和镜头序列没有核对实际采用的时域前驱

- **位置**　[Observe.hpp](../../../../build/d18-t07/Observe.hpp) 第 77 行、[Session.cpp](../../../../build/d18-t07/Session.cpp) 第 421 行、[A1Pair.py](../../../../build/d18-t07/A1Pair.py) 第 26–28、72 行，对照 [View.cpp](../../../../Engine/Renderer/View.cpp) 第 1262–1307 行及 [AddTaa](../../../../Engine/Renderer/Paths/Forward.cpp) 第 4403–4416 行。
- **依据**　[4.1–4.2](tasks.md)要求在运动、显露、曝光和编辑时核实实际采用或拒绝的前驱，镜头效果变化须保留相容历史。
- **问题**　`PLAN prev` 读取构图时已有的历史，`SESSION pred` 读取普通受光的 `compatiblePredecessor`，其 `phase` 只打印 `taa.has_value()`。[移动日志](../../../../build/d18-t07/move/vulkan/err) 中 cut 和隐藏实体对应的 PLAN 仍报 21、24，接受票据 22、25 的 SESSION 则报 0。两者均未记录该帧的 `taa->predecessor` 和 `taa->sample`。九组正式采样另有 [Benchmark](../../../../Runtime/Benchmark.cpp) 的 `taaResolved` 约束，交互序列没有这层证明。Lens 三组首次 trace 分别在第 7、13、17 帧，后补的 [Optics](../../../../build/d18-t07/Optics.py) 关闭了 SSR 和 TAA，只能核对镜头本身。
- **整改与验证要求**　从成功发布的 [RenderedScene](../../../../Engine/Renderer/View.hpp) 读取 `taa` 与 `reflections` 回执。按本端前一笔合格提交配对，核对移动、+1 EV、cut、静态编辑后的首帧与后继帧，并在已有历史时切换一次兼容的镜头效果。保留样点值和实际相位。旧快照、前驱为零或相位错误须能被区分。

- [x] A 已整改并自检
- A 修正与证据　按成功发布的 TAA 样本、前驱、SSR 状态与前驱对照本端上笔提交。移动和 +1 EV 续用，22、25 拒绝旧历史，23、26 重新接续。[移动与显露](../../../../build/d18-t07/A2/frames.log)及[在途镜头切换](../../../../build/d18-t07/A2/all-history.log)均保留像素。Bloom 生效相位 13，GL 209←208、Vulkan 240←239，两类历史均相容。错相位、过期或零前驱干预被拒。
- [x] B 已复核通过
- B 复核与证据　通过。逐帧将 [PUBLISHED](../../../../build/d18-t07/A2/SessionFrame.cpp) 关联到同一笔 ACCEPT 与 DATA。两端各 18 帧的实际样本按 0..15 回绕，移动和 +1 EV 延续历史。22、25 的 TAA 前驱为 0，23、26 分别接续 22、25。两端各 14 帧的 [Bloom 序列](../../../../build/d18-t07/A2/all-history.log) 中，等待及生效时双前驱均接续。相位 13 的 GL 209←208、Vulkan 240←239 在 (270,200) 从稳定红 6.464844 得到镜头后红 8.03125。

### CR-006 [P2] OpenGL 缺少从活动程序到分阶段限额的准入依据

- **位置**　[设备表和 2.2](tasks.md#a-device)、[Packages.py](../../../../build/d18-t07/Packages.py)、[Limits.cpp](../../../../build/d18-t07/Limits.cpp) 及 [BindingPlan.cpp](../../../../RHI/OpenGL/BindingPlan.cpp) 第 214–235 行。
- **依据**　[能力要求](specs/project-baseline/spec.md)和[设备表设计](design.md#devices)要求分别按 GL 采样对、阶段与合计用量以及 Vulkan 布局和活动接口核对最低条件、实得值和拒因。
- **问题**　A1 给出 GL 的 84/16 个 UBO/SSBO 绑定点和 192 个合计纹理单元，缺少本候选单阶段和合计的最紧需求。B 读取 Release 的 `StaticForwardPlusSheenClearcoatIblShadowsAoContactSsr`，活动 VS/FS 存储块分别为 3/7，片元有 1 个输出，GL 合计输出检查需 **11**。片元另有 19 张活动纹理，实际占用还须按 [lowering](../../../../RHI/OpenGL/Lowering.cpp) 的采样对核对。Vulkan 的片元合计 8 和布局 sampler 19/18 不能证明这些 GL 条件。
- **整改与验证要求**　从当前生效程序或等价的既有原生记录列出 GL 最紧角色、分阶段与合计需求、实际限额及一个能区分缺项的对照。标清哪些组合仅按包推导，哪些已在 Intel 实际链接和执行。复用历史证据时注明本轮相关输入的等价依据。

- [x] A 已整改并自检
- A 修正与证据　在 Intel GL 上核对 380 个产品程序的活动计划和实际 lowering。最紧角色额外链接，片元 19 对，存储块 3+7 和颜色输出 1 合计 11，实得 16，受控 10 明确拒绝。[阶段统计](../../../../build/d18-t07/A2/admission.log) · [逐角色记录](../../../../build/d18-t07/A2/admission/out)。完整路径实跑与单独链接的边界见 A2 交接。
- [x] B 已复核通过
- B 复核与证据　通过。核对 380 个渲染程序的 SPIR-V 偏移、阶段计数及正式绑定计划。A2 表外的一个包为运行时使用的 EditorUi，详见 [B2 补测](../../../../build/d18-t07/B2/admission/out)。在 Intel GL 重跑最紧角色，19 个片元采样对，3+7 个存储块加 1 个输出，实限 16 下链接成功，缩至 10 时明确拒绝 11/10。补入 UI 的用量后各峰值不变。

### CR-007 [P2] 交互回执未关联实际运行程序，部分复算还依赖清单外的旧帧

- **位置**　[Evidence.py](../../../../build/d18-t07/Evidence.py) 第 64–108 行、[Play.py](../../../../build/d18-t07/Play.py)、[Reload2.py](../../../../build/d18-t07/Reload2.py)、[Quit.py](../../../../build/d18-t07/Quit.py) 及 [Light.py](../../../../build/d18-t07/Light.py) 第 21 行。
- **依据**　[候选证据要求](specs/project-baseline/spec.md)及[配对设计](design.md#pairing)要求区分本轮实跑和可复用记录，能把程序、资源、Shader 代与读回对上。
- **问题**　95 份成功采样有程序与角色摘要检查。另列的 [UI](../../../../build/d18-t07/ui/opengl/run.json)、[拾取](../../../../build/d18-t07/pick3/vulkan/run.json)、[移动](../../../../build/d18-t07/move/opengl/run.json)、[热重载](../../../../build/d18-t07/retired/opengl/run.json) 和 [退出](../../../../build/d18-t07/closing/vulkan/run.json) 只记录路径、参数和退出结果等。清单中两份 Session 程序摘要分别以 `dee7a2c6`、`400d8e92` 开头，Observe 也有 `1859fcc7`、`b9b423b0` 两版。事后哈希无法确定同一路径当时运行了哪一版。另有 Light 的普通 Froxel 参照取自未登记的 `pairs/`。
- **整改与验证要求**　按运行关联实际 exe 摘要、输入和有关包或热重载修订，能由现存原始记录补证的直接复用。缺少对应关系的只补跑受影响组。将 Light 指向已登记的有效正常帧。验证错代或少文件时复查会明确失败。保留本轮成功的像素和退出观察。

- [x] A 已整改并自检
- A 修正与证据　补跑交互，执行前后核对实际程序、模型依赖、运行头及包序列，热重载另核对原件、错误及有效修订。[启动记录](../../../../build/d18-t07/A2/reload/vulkan/invocation.json) · [截图](../../../../build/d18-t07/A2/Decode.log) · [清单校验](../../../../build/d18-t07/A2/Evidence.py)。Light 已用本候选登记的普通 Forward+。旧版、缺件和清单外参照被拒。另按非阻塞建议拆分两条间接绘制，两端分别读回 [17 和 18](../../../../build/d18-t07/A2/draw-test/out)。
- [x] B 已复核通过
- B 复核与证据　通过。独立从运行头按序复算两套 381 包摘要，核对命令、实际 exe、场景、模型及其外置输入。14 份交互回执对应 Session 10 份、Observe 和 Live 各 2 份。复核重载原件、失败及有效修订，代际 2→2→3，旧代弱引用最终失效。两端各三份截图重解码一致，迟到拾取未覆盖新选择，退出时票据 21 各有 1 笔读回在途。Light 已使用 A2 帧，错代、缺件及旧参照负例均被拒绝。

**非阻塞建议**　[Native.cpp](../../../../build/d18-t07/Native.cpp) 第 70–89 行两条索引间接记录在相同 scissor 和深度绘制同一三角形。第 2 条的 18 会覆盖第 1 条的 17。现有结果能核对末条和非零起点。后续若要单独证明两条记录均贡献，可让两者各有一个互不覆盖的样点。

**B2 确认已采纳**　[新夹具](../../../../build/d18-t07/A2/Native.cpp)保留非零参数偏移、首索引与首实例，基顶点分为 4 和 7。两端在 x=26、28 分别读回 [17 和 18](../../../../build/d18-t07/A2/draw-test/out)。

## B 的注释覆盖

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| [VulkanDeviceHost.hpp](../../../../Platform/VulkanDeviceHost.hpp) · [实现](../../../../Platform/VulkanDeviceHost.cpp) | GLFW、实例、设备和窗口所有权，候选编号属于本次物理设备枚举 | 区分设备选定和链可用。普通拒绝释放候选，丢失立即退出，产品装配失败回滚宿主 | 复核原下标分组、成功诊断及重建时的保留，核对资源收拢、独立呈现退休、外借与重复关闭 | CR-004 说明与实现相符 |
| [Interface.cpp](../../../../Engine/Shader/Interface.cpp) | 补齐数据布局、逻辑绑定、GLSL 和清单生成说明 | 共享声明与活动接口分开，修正结构化 UAV 旧说明。逐文件写入失败可能留下混合代，由清单检出 | 矩阵和数组步长、集合空洞、槽号和 binding、变体重校验、逐输入宏、最后发布清单 | 当前注释无遗留 |
| [Deferred/Lighting.glsl](../../../../Shaders/Passes/Deferred/Lighting.glsl) | 全屏核心受光与辅助颜色分工 | 保留资源和输出，G3 判断资格。重建失败保留覆盖及已预曝光自发光 | 栅格原点、有限远面、相机空间差分到世界法线、误差无法界定时查询完整灯表 | 当前注释无遗留 |
| [GBuffer/Core.frag](../../../../Shaders/Passes/GBuffer/Core.frag) | 核心批次的 G0–G3 与深度生产 | MASK 前取导数，AO 线性，G2 限幅，覆盖与路由同次写入 | 复核半码边界的有理数推导、FP32 位模式、逐位选码和线性码中心写入，保留 G1 的 binary16 精度推导 | CR-001 说明与实现相符 |

## 本轮验收与留存

<a id="b2"></a>
### B2 签收 · 2026-12-14

**代码正确性通过，注释可读性通过。** CR-001 至 CR-007 全部关闭，未撤回任何问题。签收对象为 `v2.0@afbb0961a4a2a98be49d89e60396c7bc9d0a3d0a` 加 [A2 清单](../../../../build/d18-t07/A2/A2.json) 指定的工作树与运行输入，清单 SHA-256 为 `88a096587cceb620c4bda525cdfef13aa1435222f069bacb44b7f1245cab4b19`。[产品清单](../../../../build/d18-t07/A2/Product.json) SHA-256 为 `51811bccb623c788a96b267173e2a40d06a1d147fd05789eb9a38e2d22e7eeaf`。B2 保留已复核的源码及注释，未修改编译输入。本单与 tasks 的进度单独核对。

- **独立实跑**　[B2 清单](../../../../build/d18-t07/B2/B2.json) SHA-256 为 `f6bd808e993ceeead9b1503c99b2f52b1acd5736a3adefa49a84947bdcc0c154`。在 Intel 32.0.101.6129 OpenGL 与 RTX 4080 Laptop 621.01 Vulkan 各重跑原曝光和 +1 EV。两档均取 GL 票据 11、Vulkan 票据 12。逐端核对 G0、G1、D32、HDR、视口和窗口，均与 A2 对应读回逐字节相同。跨端 HDR 最大差分别为 0.0001831055、0.0003662109，视口和窗口至多差 1 码。
- **GL 统计更正**　A2 的 380 份指有 `product` 标记的渲染程序，另一个包是 [EditorUi](../../../../Editor/CMakeLists.txt)，由 [Runtime](../../../../Runtime/Main.cpp) 在创建编辑器时实际使用。其包元数据缺少该标记。B2 使用同一 Budget 在 Intel 上[补测](../../../../build/d18-t07/B2/admission/out)，UI 使用 1 个顶点 UBO、1 个片元采样对、1 个颜色输出，未抬高峰值。Budget 对 UI 只执行 lowering，实际产品帧另有加载记录。最紧角色额外重跑原生链接及 11/10 拒绝，设备正常收拢。
- **复算与复用**　运行 A2 的 Evidence，核对 4619 个文件、72 次基准、14 次交互及 8 次选卡。两配置各核对 10 个 Runtime 对象的链接输入、26 库、381 包及 108 份 Shader 源依赖，较 A1 仅 StaticCoreGBuffer 的 SPIR-V 改变，ABI 与活动接口保持。原九组和 12 组路径对照在内存复算与 A2 记录一致。[定向统计](../../../../build/d18-t07/A2/metrics.json) 22 组共 180680 个分量均在界内。复算材质、前驱、镜头切换、11 层阴影及截图，复用程序身份匹配的正式帧、交互、受控故障和[池回执](../../../../build/d18-t07/A2/pool-test/out)。B2 未另行重建，也未重跑整套窗口和交互矩阵。
- **范围**　保留 [A2 交接](tasks.md#a2-handoff) 的硬件与历史复用边界。Debug Vulkan 仍有 10 条未消费片元输出警告，未见 VUID、Validation Error 或同步 hazard。合格核显回退与丢失均为受控路径。未实测合格 Intel Vulkan 窗口、仅 EXT 维护路径、真实设备丢失或多显示器。查表成本和部署归 T08。

交 A 按第 8 组核对签收输入、留存本单、执行最终 verify、同步与归档。若改变代码或构建输入，受影响部分须重新复核。归档成功并完成留存后方可重置本单。

<a id="b1"></a>
### B1 历史记录 · 2026-12-14

**B1 正确性未通过。** CR-001 至 CR-007 均待 A 处理。**本轮注释已核对。** B 只改了上述源码的说明，未改行为、接口、编译指令、生成字符串或宏续行。整改后仍需复核代码及说明。

#### B 独立核对与实跑

- **版本**　清单按注释前的 A1 工作树核对，暂存为空，逐项阅读 6 个未跟踪 change 文件和实时交接内容。核对 [T06 前置](../../../../Docs/History/Initial.md#d18-t06)、[架构约定](../../../../Docs/Architecture/Runtime.md#conventions)、[Vulkan 边界](../../../../Docs/Architecture/RHI.md#vulkan)、[三路径受光](../../../../Docs/Architecture/Shading.md#opaque-shading)和[验收规则](../../../../Docs/Architecture/Lifetime.md#tests)。B 未重新构建 A1。
- **包和接口**　按 [A1Product](../../../../build/d18-t07/A1Product.json) 独立解析两配置各 381 个包的 SPIR-V 入口和源依赖摘要，每套 108 份实际 Shader 源匹配。每套 18 个 DeferredLighting 变体均无用户片元输入，活动片元输出只在 0。StaticCoreGBuffer 保留 13 对插值量和 4 个输出。与 [Vulkan 管线匹配](../../../../RHI/Vulkan/Pipeline.cpp)、[全屏角色检查](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp)和[资源绑定](../../../../Engine/Renderer/Materials/StaticGpu.cpp)一致。
- **主帧复算**　核对 18 份最终报告与实际 PASS、资源版本、读回和呈现票据。独立复算 9 组同路径跨端和 12 组同端跨路径，每组 1061 点。D32 最大差 0，HDR 和稳定 TAA 最大差均为 0.00054931640625，视口与窗口各 1 码，登记点越界 0。补查绿色标记 (497,68)、红色标记 (474,279) 和发光片。原程序 [A1Pair](../../../../build/d18-t07/A1Pair.py) 的错相位及单点对照通过，[A1Quality](../../../../build/d18-t07/A1Quality.py) 在内存复算与已登记结果一致，未重写 A1 回执。独立调色参考最大线性差约 0.00365，GL 末端复制全幅差 0。
- **B 原生追加**　[本轮输入及回执](../../../../build/d18-t07/native/B1/B1.json) SHA-256 `3205401259024bfc26d515e8f43f7aebd9c6f3ab423724fa0c541e59923acf28`。B 在 Intel 32.0.101.6129 OpenGL 和 RTX 4080 Laptop 621.01 Vulkan 各运行 A1 Release Probe 五次，均实际呈现、正常关闭，执行文件摘要 `d892efcd21653b41d69d35c81b98f766cf9721d69084bbbc69a55de722c8ce71`。两端的有效场景、角色内容、配置及相位按组核对。结果见 CR-001、CR-002 和下项。
- **有限远面**　[Far](../../../../build/d18-t07/native/B1/Release/Assets/Scenes/Far.scene.json) 将正交近远面设为 0/16 m，左板放在世界 z = −8 m。两端均为票据 14。左板 (168,254) 与背景 (90,181) 的 D32 均为 0，HDR 覆盖分别为 1 与 0，左板仍有受光。右板 (404,254) 深度为 0.5。可复用这一项补足 3.2 的远面见证。
- **复测方法**　沿用 [B1 参数](../../../../build/d18-t07/native/B1/SwatchesEV-vulkan/run.json) 和有效 [A1 库与包位置](../../../../build/d18-t07/native/Runtime/Private/Release/RuntimeResources.hpp)，按待验版本重链 Probe。场景和模型来自 [B1 资产](../../../../build/d18-t07/native/B1/Release/Assets/)，放在新观察程序对应的 Assets 目录，两端分别指定新的 `T07_DIR` 和工作目录。色板组设置 `T07_FIELDS=1`。读取票据匹配的 `2-g0.raw`、`2-g1.raw`、`2-z.raw`、`2-hdr.raw` 和显示出口。色板来自 Stripes 的十个单位平面与参考灰板材质，取三组 sRGB 半码反算为 FP32 及相邻各一值，另加 0.5 对照。中心、线性输入和半径见 [Swatches.json](../../../../build/d18-t07/native/B1/Swatches.json)。保留 A1 和 B1 原件。

#### 复用及限制

- **复算**　重跑 [Materials](../../../../build/d18-t07/Materials.py)、[Stability](../../../../build/d18-t07/Stability.py)、[Lens](../../../../build/d18-t07/Lens.py)、[Decode](../../../../build/d18-t07/Decode.py)。混合误差小于 0.000608，六组透明样点的有效性和仅当前重建相符。条纹 RMS 比为 0.121398 / 0.121401，空间 MSE 均下降。近焦远 CoC 符合薄透镜界，Phys 组九分量曝光归一差为 0。两端各一份 EXR 和两份 PNG 与登记源像素匹配。Light 复算仅将普通 Forward+ 的旧 `pairs/` 在内存改指登记的 `a1/`。两端溢出均为 1348 格，11 层影图最大深度差 1.1921e−7，清除掩码一致。
- **复用**　核对选卡六组原始顺序、真实 Intel maintenance1 拒绝及 NVIDIA 产品帧。合格核显回退为受控流程。核对 [资源池](../../../../build/d18-t07/native-pool.log) 完成和解除外借后复用，GL 110→111、Vulkan 112→113。对照拾取替代、热重载失败旧色和成功新色、旧代弱引用过期、票据 21 仍有一笔截屏读回时的退出记录。未独立重跑交互、池或故障注入，交互版本归属见 CR-007。
- **限制**　原斜边和非同比例 Unlit 曝光对照继续按 A1 限制解释。保留 Debug 未消费输出警告。合格 Intel Vulkan 窗口、仅 EXT 维护路径、真实设备丢失和多显示器未测。两端使用不同 GPU，不推断差异只由 API 造成。未作成本或部署结论。
- **下一轮输入**　[编译工具指纹](../../../../Engine/Shader/CMakeLists.txt) 包含 Interface.cpp，Shader 源字节也进入包身份。B 注释后的文件与 A1 摘要不同。A 应保留注释，用新版本更新程序及包清单，按实际影响复验或说明等价重用依据。不得将本轮原生结果标作注释后重建实跑。

此处保留首审时的判断和输入。当前有效结论见 [B2 签收](#b2)。
