# Code Review

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查无需关注 build 目录内容，只审核 Spec 实际开发内容。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | 2026-12-10，**B 第三轮复核通过，签收 CR-001 至 CR-008**。代码正确性和注释可读性均通过。交 A 执行最终验证、同步和归档。 |
| 模式 / 关联范围 | D16-T06 `complete-editor-diagnostics-and-debug-panels` 单 change。 [提案](proposal.md) · [设计](design.md) |
| Agent-A / Agent-B 会话 | 开发会话 A / 本次独立审查会话 B，维护者协调后续交接 |
| 待审版本 / B 签收版本 | `v2.0` 基准 `b4847f9ccd702ad6cad50746023fe49296a9e556`。A 第三轮源码集合 SHA-256 `229f9b46c4cd8905f74bd194fe1ed5fa21b339c57ca108ea89a068b74bb2d12e`。`build/d16-t06/a-correction-3/a-correction-evidence.json` 登记 55 个源码与构建输入、两套产品、Shader 包、原生回放及记录。B 仅补充注释后的签收集合为 `88ec56d4e94236dcf89fcdac38ddeb09f055c9aca11914e0957f872a97ecbe1d`。 [签收与证据](#b-recheck-3) |
| A 建议的审查档位 | **X，GPT-6.2 Astra，`xhigh`**。需要联合核对迟到计时与窗口交换各自的票据、同图预览的子资源版本与跨帧寿命，以及共享图池拒绝时现有拾取和截图的独立交付。面板隐藏成本需用相同质量的实际样本复核。 [审查分级](../../../../Docs/Iteration/AgentModels.md#review-tier) |
| B 实际审查配置 | 维护者已调度独立 B 会话。实际档位、模型及推理级别尚未确认，按[调度约定](../../../../Docs/Iteration/AgentModels.md#review-tier)保留待确认。 |
| 审查覆盖 / 排除项 | Editor 的诊断面板、工作区和 Inspector，Runtime 的诊断和图准入，Renderer 的统计和类型化预览，OpenGL 原生调度计数，Shader 接口、产品包和 CMake 接线，以及四份对应规格增量。D16-T07 全流程及 D17 基准矩阵属于后续工作包。 |
| 检查入口、结果与限制 | Windows x64 Debug/Release 产品重建和常规启动通过。Intel 与 NVIDIA 原生回放验证了双向模式变更、相机换代、画布和图池退路。NVIDIA 另核对无正文的拟合失败、隐藏视口及恢复时的实际 UI。B 独立重放并用第三轮候选重测 480 帧。 [A 第三轮整改与自检](tasks.md#a-correction-3) |

## 问题与整改

**B 第三轮复核通过。** 本轮关闭 CR-002、CR-007，沿用其余六项通过记录。以下各项按轮次保留原始问题与整改过程。第三轮 B 日志位于 `build/d16-t06/b-recheck-3/`，与 A 同名的日志分别保存。
**B 第二轮复核**　CR-002 在预览模式切换后仍会沿用旧可见集，CR-007 在主路只返回失败枚举时仍会丢失预览原因。以下第二轮 B 证据均位于 `build/d16-t06/b-recheck-2/`。源码行号按第二轮补注释后的版本记录。
**B 第一轮复核**　CR-001、003、004、005、006、008 通过。CR-002 仍会在自动宽高比改变后误用旧灯光准备，CR-007 仍会在必需图被拒后丢失预览占位原因。第一轮 B 的日志和补充回放均置于 `build/d16-t06/b-recheck-1/`，行号按各自日志独立定位。

**B 首审结论为未通过。** 首审发现 1 项 P1、7 项 P2。CR-001 会使诊断面板改变普通渲染和拾取，CR-008 记录验证缺口。原始位置按首审补注释后的工作区记录。各次复核位置按对应轮次补注释后的工作区记录。首审日志位于 `build/d16-t06/b-review/`，A 自检日志位于 `build/d16-t06/a-correction-1/`。

### CR-001 [P1] 类型化预览按主画布计费，改变正常 Bloom 并丢弃拾取

- **位置**　[Forward.cpp](../../../../Engine/Renderer/Paths/Forward.cpp) `CheckAttachmentBytes` 1127、`CheckPreparedAttachmentBytes` 1348–1354、`LensEffectsForGraph` 1401–1431、`Declare` 4613–4664。[Frame.cpp](../../../../Runtime/Frame.cpp) 1567–1574、2794–2799。
- **依据**　[编辑图准入](specs/editor-frame-graph/spec.md) 和 [预览输出](specs/editor-viewport-output/spec.md) 要求保留普通质量及其他合格消费者。设计 §3–4 限定新增颜色的实际尺寸。
- **问题**　所有非空 `preview` 都让主画布每像素多计 4 B。3661×1224 主画布、1850×1224 有效区、1 倍渲染、Forward、无 AA 时，256² 天空面实占 262,144 B，却计入 17,924,256 B。Low Bloom 的 119,153,952 B 因此被算成 137,078,208 B，越过 128 MiB。B 的 Intel 回放中，票据 30、32、33 依次为关闭预览时三级 Bloom、打开后 `AttachmentCapacity`、再收起后恢复三级。关闭 Bloom 再点击，票据 36 保留预览、拾取在途为 0，日志报拾取附件超额。收起后票据 39 提交拾取并选中目标。两处都在 Runtime 做图池对照前已改变其他工作。见 `boundary.log` 169、203、216、262–264、300–302、324 行。
- **整改与验证要求**　用实际预览输出尺寸核算额外颜色，保留既有表面和层级各自的计费规则。若合计仍有压力，先保留普通效果、叠加、拾取及截图做无预览对照，避免先降 Bloom 或消费点击。重放上述尺寸并对同一命中点做开关对照，核对普通颜色、深度、Bloom 票据和拾取结果。再保留一个确实只能撤去预览的边界。
- [x] A 已整改并自检
- A 按转换输出尺寸计费，先确定无类型化预览时可准入的常规效果。遇到附件或共享池压力时，优先对保留其他消费者的同一组合做无预览对照。Intel `Boundary.log` 的 `LARGE_BLOOM`、`LARGE_PICK` 与 `ATTACHMENT_COMPARISON` 记录 3661×1224 画布两侧的三级 Bloom、相同 RGB/D32、同点实体 4，以及真正超限时优先撤去预览的票据 44。
- [x] B 已复核通过
- **B 第一轮通过。** `Boundary.log` 209、258、295、433 行。票据 30、33 同为三级 Bloom，3661×1224 下普通 RGB 和 D32 一致，预览颜色计 262,144 B。票据 37、40 同点均选中实体 4。`xmag=2.38` 时票据 45 撤去预览并保留常规附件。复查了实际尺寸计费、独立背景存活检查和拾取前的对照顺序。

### CR-002 [P2] 场景相机改变后，Inspector 仍把旧灯光裁剪标成当前准备结果

- **位置**　[LightInspection](../../../../Editor/Session/FrameStatistics.hpp) 208–217、[PublishLight](../../../../Runtime/FrameStatistics.cpp) 101–130、[DrawLightInspection](../../../../Editor/Panels/PhysicalInspector.cpp) 907–939。
- **依据**　[诊断规格](specs/editor-diagnostics/spec.md) 要求按目标、View 和必要版本区分当前准备、等待与历史。[SceneTransactions.cpp](../../../../Engine/Scene/SceneTransactions.cpp) 的 `ClassifyWorld` 允许相机位姿独立推进相机代。
- **问题**　匹配条件缺少决定可见集的场景相机代。B 选中范围 0.5 m 的点光，只把活动正交相机的 X 移到 200 m，在下次准备前读取真实 ImGui 文本。相机代 1→2，渲染内容代仍为 12，View 文档代仍为 6。View Settings 已显示 `Previous camera`，Inspector 仍显示 `Light prepared`。下一次准备确认该灯已在视野外，见 `b-observations.log` 775、788 行。期间没有新帧槽时误报可持续多轮。
- **整改与验证要求**　从实际准备输入带出决定灯光可见性和阴影规划的相机身份及版本，在展示时核对。新请求未准备时给出等待或失效原因，保留原接受票据作为历史。重放只移动实体相机、无新准备、恢复准备三步，核对灯的可见性和文字同时切换。
- [x] A 已整改并自检
- A 用准备时的相机实体、来源、场景相机代及 View 相机代核对 Inspector 的灯光准备。NVIDIA `Replay.log` 的 `LIGHT_CAMERA` 只推进场景相机代 1→2，无新准备时显示 Pending 并保留历史票据 121，恢复后该灯显示在当前 View 外。
- [x] B 已复核通过
- **B 第一轮未通过。** 原相机位姿用例通过，见 `Replay.log` 1064 行。还缺少决定投影的视口布局。见 [LightInspection](../../../../Editor/Session/FrameStatistics.hpp) 237–249、[PublishLight](../../../../Runtime/FrameStatistics.cpp) 101–134、[DrawLightInspection](../../../../Editor/Panels/PhysicalInspector.cpp) 916–933。[Parameters](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp) 70–77 会从输出尺寸派生未指定宽高比的透视投影。[Viewport::Request](../../../../Editor/Viewport/Viewport.cpp) 291–303 在窗口改尺寸时可沿用同一请求代。
- **B 复现**　设置透视相机 `yfov=1`、不指定宽高比，相机位于 (0,0,6)，点光位于 (3,0,0)，范围 0.5 m。将实际输出从 724×256 改到 212×474，仅推进布局。场景内容、View 文档、Scene 相机、View 相机和请求代均未变。NVIDIA 票据 125 后 Inspector 仍显示 `Light prepared / shadows Planned`，下一次准备的票据 126 已显示出界。Intel 票据 126→127 复现相同结果。见 `observe.log` 1083–1101、`more.log` 1088–1106。
- **交回 A**　把实际影响投影与裁剪的布局输入纳入当前结果匹配。仅核对 `requestRevision` 无法判别本例。布局变化后、匹配准备到达前只显示等待和原票据历史。用宽→窄→宽及无新准备的中间轮次核对文字、可见集与历史，保留实体相机独立换代回归。
- **A 第二轮整改与自检**　Inspector 使用同一轮视口测得的渲染和显示尺寸匹配准备，接受灯光票据也核对实际的两张画布。`More.log` 和 `Replay.log` 的 `LIGHT_ASPECT_WAIT`、`LIGHT_ASPECT_READY` 记录 724×256 → 212×474 → 724×256。两次改尺寸各有两轮无新准备的 UI，均显示 Pending 和上一票据，随后实际可见性依次变为出界、重新可见。两个设备都通过原来的 `LIGHT_CAMERA` 独立相机位姿回归。
- **B 第二轮未通过。** 场景相机独立换代和 724×256 → 212×474 → 724×256 均通过。每次改尺寸后两轮无新准备时，Inspector 显示等待并保留旧票据。NVIDIA 票据 130→131→132、Intel 票据 129→130→131 分别确认可见、出界和恢复，见 `Replay-diagnostics.log` 1068–1108、`More-diagnostics.log` 1080–1121。
- **剩余问题**　[LightInspection](../../../../Editor/Session/FrameStatistics.hpp) 235–251 和 [PublishLight](../../../../Runtime/FrameStatistics.cpp) 101–136 未记录准备时的预览模式，[DrawLightInspection](../../../../Editor/Panels/PhysicalInspector.cpp) 919–939 因而仍会匹配上一模式。[RequestPreview](../../../../Engine/Renderer/View.cpp) 362–371 改模式时不推进文档代。[ViewPreparation.cpp](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp) 127–144、576–588、614–645 仅为启用 TAA 的物理光照增加半像素抖动余量，模式会改变灯光裁剪边界。
- **B 实测**　启用 TAA，正交相机横向半幅 3.25 m，有效渲染宽度 666 px。点光范围 0.5 m，位置约为 (3.7622, 0, 0) m。用与编辑器相同的 `View::RequestPreview` 切换 Physical Lighting → Direct Lighting → Physical Lighting，保持实体、相机、两张画布及各版本不变。两次切换后各有两轮只推进 UI，先沿用票据 131 的 `Light prepared`，再沿用票据 133 的 `Light outside`。重新准备的票据 133、134 分别确认出界和可见。见 `More.cpp` 1642–1688、`B-More-diagnostics.log` 1110–1145。
- **再次交回 A**　把主路准备时的预览模式纳入当前灯光结果匹配。切换期间保留原票据历史，匹配准备到达前显示等待，不能沿用旧模式的可见性或阴影结论。双向切换时分别断言等待期不出现旧状态和新准备后显示正确状态，保留相机、画布回归。
- **A 第三轮整改与自检**　准备快照带实际预览模式，Inspector 用当前会话请求或本轮已选模式匹配，接受记录也核对提交的实际模式。`More-diagnostics.log` 和 `Replay-diagnostics.log` 的 `LIGHT_MODE_WAIT`、`LIGHT_MODE_READY` 核对 Physical Lighting → Direct Lighting → Physical Lighting，每次切换各有两轮仅推进 UI，均显示 Pending 和原票据。新准备先确认点灯出界，再恢复可见。独立相机换代和宽→窄→宽回归在两块 GPU 上通过。
- **B 第三轮通过。** [PublishLight 与 AcceptLight](../../../../Runtime/FrameStatistics.cpp) 分别冻结准备模式、核对实际提交模式。[Inspector](../../../../Editor/Panels/PhysicalInspector.cpp) 优先读取本次布局已经选中的模式，再核对两张画布、相机和内容版本。NVIDIA 与 Intel 均通过场景相机独立换代、宽窄画布往返及 TAA 边界点光的模式往返。两次改模式后各两轮只推进 UI，均显示 Pending 与旧票据。两块设备的场景票据均为 138→140→141，可见性依次为可见、出界、可见。见 `Replay-diagnostics.log` 1056–1156、`More-diagnostics.log` 1080–1180。
- **同帧补验**　B 另在 Intel 上通过 View Settings 的 Preview 下拉框双向切换。点击当帧 Inspector 已隐藏旧可见性并显示等待，仍能看到历史票据 34、36。新模式分别在票据 36、37 确认。见 `Selector-diagnostics.log` 105–137。

### CR-003 [P2] 面板只露出控件时仍复制日志、追加曲线并刷新不可见文本

- **位置**　[DiagnosticsPanels::Draw / DrawHistory / DrawLog](../../../../Editor/Diagnostics/Panels.cpp) 521–538、564–607、618–669 和 [FrameStatistics](../../../../Runtime/FrameStatistics.cpp) 151–187。
- **依据**　[可见需求](specs/editor-diagnostics/spec.md) 及设计 §2、§4 规定按实际可见内容请求刷新，隐藏期间继续结算在途数据。
- **问题**　`Draw` 只判断整个窗口裁剪框非空，随后无条件置 `demand.log` 或 `demand.statistics`。`DrawHistory` 发现曲线不可见时只跳过绘制。B 将两窗口分别缩到 225×58、滚动位置 0，内部裁剪高 38，记录列表、曲线和统计明细都在控件下方。超过 250 ms 后，日志读取 5→6，曲线写入位置 54→55，三个文本缓存仍全部刷新。见 `b-observations.log` 812、815 行。
- **整改与验证要求**　按日志列表、曲线和统计文本各自的实际可见范围控制复制、追加与格式化，保留可滚动布局和控件交互。验证只露控件、滚动到正文、再隐藏三个状态，确认全裁剪期间对应增量为零，重新可见时曲线有断点，旧查询仍能回填。
- [x] A 已整改并自检
- A 分别按日志列表、帧曲线和文本可见范围刷新，用原高度保留滚动。`Replay.log` 的 `CLIPPING` 核对只露控件时本列表、曲线和文本均暂停，滚动恢复后另起曲线段，只露统计文字时曲线仍暂停，折叠后再次停采。原生组合回放同时核对隐藏期间在途查询回填与缩略图隐藏门控。
- [x] B 已复核通过
- **B 第一轮通过。** `Replay.log` 110、266、475、1026 行。只露控件时日志读取和曲线追加停止，其余两个可见面板仍可刷新。滚动恢复后曲线另起一段，仅露正文时曲线暂停，折叠后再次停采。核对了可见行过滤、缩略图隐藏以及三张原票据的迟到计时回填。

### CR-004 [P2] Render Graph 丢失被替换候选的准入阶段和拒绝原因

- **位置**　[Frame.cpp](../../../../Runtime/Frame.cpp) `RejectGraphAdmission`、`TryFrame` 1669–1708、1716–1726、1831–1839 及对照处理 2736–2753，[FrameStatistics.hpp](../../../../Runtime/FrameStatistics.hpp) `PublishGraph` / `ReportPoolPressure`，[FormatGraphSummary](../../../../Editor/Diagnostics/Panels.cpp) 144–162。
- **依据**　[图明细和准入](specs/render-frame-statistics/spec.md) 与设计 §3 要求区分当前拒绝、编译摘要及采样图代，记录两次候选的归属。
- **问题**　带预览的图池拒绝提前返回对照，只保存文字。下一次 `PublishGraph` 覆盖摘要，对照成功仅写 `ReportTicket`，没有把拒绝图代、阶段和原因交给图面板。B 在共享池边界观察到图 72、票据 69 已接受且 `graphPressure=0`，只能从日志知道预览曾被撤去。再收紧后安全图 78 才有压力正文，仍无被拒图身份。上传准入拒绝也不经 `ReportPoolPressure`。见 `b-observations.log` 475–477 行。
- **整改与验证要求**　独立保留本轮实际准入结果及来源，区分宿主轮次、可获得的图代、拒绝阶段、临时等待和硬拒绝。对照通过后才确认预览归因。核对图面板能同时解释被拒候选、最终接受图及上次采样明细，覆盖撤去预览可通过和仍拒绝两条路径。
- [x] A 已整改并自检
- A 独立登记宿主轮次、候选序号、可用图代、拒绝阶段及原因，保留预览对照两侧与接受票据。`Replay.log` 的 `PRESSURE`、`GRAPH_REJECTION` 核对图池撤去预览后接受票据 82、请求 1 截图保存，以及对照仍失败时安全 UI 票据 83 与拒绝图 90、最近编译图 91 和历史明细分别可辨。
- [x] B 已复核通过
- **B 第一轮通过。** `Replay.log` 645–663 行。无预览对照通过时图 86 接受票据 83，截图请求 1 独立保存。必需图也被拒绝时，宿主轮次 160 的第 4 次尝试保留图 91 的拒因，安全图 92 仅取得窗口票据 84，场景仍为 83。面板可同时读取拒绝阶段、两侧对照和历史明细。预览占位的原因传递仍按 CR-007 跟进。

### CR-005 [P2] Resources 缺少真实绑定缓存和驻留额度，无法解释哪一项耗尽

- **位置**　[StaticDraw.cpp](../../../../Engine/Renderer/Draw/StaticDraw.cpp) 376 附近、[StaticGpu.cpp](../../../../Engine/Renderer/Materials/StaticGpu.cpp) 29–32、1818–1830、2039–2056，[ForwardRenderer::ResidencyCounts](../../../../Engine/Renderer/Paths/Forward.cpp) 1072–1103 及 [FormatResources](../../../../Editor/Diagnostics/Panels.cpp) 405–447。
- **依据**　[诊断规格](specs/editor-diagnostics/spec.md)、[现行驻留与复用规格](../../../specs/render-frame-statistics/spec.md) 和[架构 §11.4](../../../../Docs/Architecture/Lifetime.md#diagnostics) 分别要求材质行、绑定、驻留用量和可用额度。
- **问题**　`materialBindings` 按材质页和采样组合复用，多个数值不同的材质行可以命中同一绑定。快照只复制 `materials`、材质请求/命中/代和 sampler 数，缺少绑定缓存自己的条目和复用事实。设备及单 View 已有字节与条目上限、占用和拒绝路径，面板只有分项字节及旧场景计数，无法据此判断本次准备受哪个额度限制。
- **整改与验证要求**　在现有绑定查找和驻留记账处发布对应值，区分活动缓存、仍计费的退休存储、实际限额与当前压力，标明可用的高水位和单位。用同页同采样但不同数值行验证绑定命中与材质命中能分开，再对照一次受限准备及旧正常场景票据。避免面板遍历资源重算。
- [x] A 已整改并自检
- A 由驻留和绑定所有者记录独立绑定请求/命中/生成、设备实占及高水位、仍计费的退休存储、各 View 工作集及本轮拒绝维度。`Replay.log` 的 `BINDING_CACHE` 观察到不同材质行新增 2、实际绑定请求和命中各增 2、集合新增 0。`RESIDENCY_PRESSURE` 实际触发 View 的 2,048 条目限额，Resources 同时显示当前拒绝与旧场景票据 130。
- [x] B 已复核通过
- **B 第一轮通过。** `Replay.log` 1112、1151 行。材质行增加 2，绑定请求及命中各增加 2，新集合为 0。单 View 已用 2,048 项时再申请 1 项，Resources 显示本次拒绝和旧场景票据 131。复查了绑定强弱引用、独立存储与页区间的退休记账，以及准备失败后按起始代取各路用量的路径。

### CR-006 [P2] Frame Statistics 漏掉接受图的原生存储创建数和未知的 Froxel 遍历量

- **位置**　[Panels.cpp](../../../../Editor/Diagnostics/Panels.cpp) `FormatGraphSummary` 144–162、`DrawFroxelStatistics` 287–314、`FormatFrameStatistics` 318–401 和 [Frame.cpp](../../../../Runtime/Frame.cpp) `ExecuteFrame`。
- **依据**　[当前工作量与压力](specs/editor-diagnostics/spec.md) 明确要求 Frame Statistics 显示实际资源创建，布局早退时标明退路遍历量未知，嵌套计时标明归属。
- **问题**　正常场景的 `frame.native.textureStorages` 和 `bufferStorages` 已随票据保存，统计面板却只列出 Draw、Dispatch、绑定、屏障及上传。Render Graph 里的创建数属于最近编译图，后续安全 UI 会替换它。例如票据 69 场景仍有效时，图面板已切到票据 70。另在 `fallbackLocalCount` 缺值时整行消失，无法区分布局早退与未展示。提取、View 准备、Draw 构建同属外层场景准备，当前文本只标出裁剪嵌套。
- **整改与验证要求**　从已接受快照展示两类创建数及原票据，给子区间标明上级。Froxel 已请求但未裁剪时显式显示未知，保留合法的 0 行。用一次正常场景后接安全图、一次布局早退和一次零局部灯的准备核对实际面板文本。
- [x] A 已整改并自检
- A 从接受场景快照展示原生纹理、缓冲存储创建及票据，标明场景准备计时的子区间，区分 Froxel 查询量未知和合法零值。`Replay.log` 的 `STORAGE_TEXT` 确认安全 UI 后仍显示场景票据 82 的 6 次纹理及 3 次缓冲创建，`FROXEL_TEXT` 分别经历真实布局早退和零局部灯。
- [x] B 已复核通过
- **B 第一轮通过。** `Replay.log` 647–651、820 行。安全 UI 票据 84 后，原生创建数仍取场景票据 83 的 6 个纹理和 3 个缓冲存储。实际零局部灯显示 0，布局早退显示 unknown。核对了准备、裁剪和 Draw 构建子区间的归属。

### CR-007 [P2] 类型化预览在普通生产者尚未就绪时丢失具体原因

- **位置**　[Frame.cpp](../../../../Runtime/Frame.cpp) 2430–2454、2495–2529、2716–2725，[EditorSession::PrepareUiFrame](../../../../Editor/Session/EditorSession.cpp) 1440–1462，[UiRenderer.cpp](../../../../Editor/ImGui/UiRenderer.cpp) 800–854。
- **依据**　[当前生产者变化场景](specs/editor-viewport-output/spec.md) 要求区分环境换代期间的等待、失败、缺源与额度退路。
- **问题**　切换天空环境后，主路可能因 `EnvironmentPending` 或 `EnvironmentRejected` 提前退出。`!mainFailure` 阻止预览准备，`previewUnavailable` 仍为空。无旧色时预览得到要求可见视口的通用文字，有旧色时安全 UI 又将原因替换为 `Surface preview unavailable in safe UI`。可见视口中的等待与确定失败在预览位置得到了相同解释。主视口本身仍有更具体的原因。
- **整改与验证要求**　把主路已知的当前生产状态带到类型化预览占位，保留安全 UI 禁止新采样的约束，历史回执只解释原票据。用可见 Environment Face 对照旧天空、换源 Pending、确定失败及恢复，检查预览自身的文字和实际 UI 采样。
- [x] A 已整改并自检
- A 把当前生产者的 Pending 或 Failed 带到类型化预览占位，安全 UI 保持无采样。`Replay.log` 的 `ENV_PENDING_UI`、`ENV_FAILED_UI` 解码实际 UI 字样。更换天空时先等待，注入一次后台烘焙内存申请失败后见到失败原因，换入有效天空后在票据 93 核对恢复的最终像素。
- [x] B 已复核通过
- **B 第一轮未通过。** 换天空时预览已显示烘焙等待及失败，恢复票据 94 重新采样，见 `Replay.log` 712–728 行。若主路准备成功、随后在共享图池准入时失败，预览仍会丢失当前原因。[Frame.cpp](../../../../Runtime/Frame.cpp) 2600–2613 只保存准备期正文，2834–2843 在对照时临时使用原拒因，2863 结束对照。3117 改用安全 UI 后，下次尝试又回到通用提示。[EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp) 1456–1458 此时只能转交该提示。
- **B 复现**　保持普通视口与 Environment Face 可见。给图池留下基线加 96 KiB 时，撤去预览的对照成功，标签带有图池原因。改为仅留基线的一半时，对照也失败。图 92 明确记录 `Pool / waiting`，安全图 93 交换票据 85，场景仍为 84，转换数为 0。实际 UI 字形却是 `Surface preview requires a matching visible scene viewport`。见 `more.log` 648–656 和 `More.cpp` 1206–1215。
- **交回 A**　保留导致主路退回安全 UI 的本轮可用原因，区分共享容量暂占、确定拒绝和缺少可见视口。对照也失败时应说明普通生产者受阻，避免把压力归到预览。复跑两侧池压、旧色保留与解除压力后的新采样，核对预览区域实际字形、零转换和原票据。
- **A 第二轮整改与自检**　普通主路被撤去时用该候选的实际准入结果填充预览占位，后继安全 UI 继续带此原因。`More.log` 和 `Replay.log` 记录撤去预览后可准入、普通图暂占时显示 Pending、关视口的独立提示和恢复后首个有效像素。`More-hard.log` 在同一 6 MiB 图池先接受小画布，再扩大画布触发确定拒绝，预览实际字形显示 Failed，安全 UI 票据 28 没有转换并保留场景票据 27，缩回后票据 29 恢复采样。
- **B 第二轮未通过。** 上轮图池反例已修复。NVIDIA 和 Intel 分别在窗口票据 87、86 看到主路 Pending，隐藏视口后才显示缺少视口，恢复票据 90、89 重新采样。Intel 的 6 MiB 硬上限在票据 26 显示 Failed，票据 27 恢复。B 另加离屏出口，附加路接受或再次被拒时，主路标签均保留第 6 次尝试的 8,815,148 B 拒因，未被第 7 次尝试的 13,189,280 B 覆盖。见 `Replay-diagnostics.log` 636–662、`More-diagnostics.log` 648–674、`More-hard.log` 68–84、`B-More-hard.log` 119–122。
- **剩余问题**　[ViewPreparation.cpp](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp) 83–110、568–573 在画面拟合失败时只返回 `InvalidImageRect`。[View::PrepareDiagnostic](../../../../Engine/Renderer/View.cpp) 878–881 已保留该原因。[Frame.cpp](../../../../Runtime/Frame.cpp) 2600–2613 只在有 `mainFailure` 或 `prepared.failure` 正文时填写预览提示。此时没有普通场景图可供准入，2614–2633 的图拒因路径也不适用，2855–2856 退回到缺少可见视口的通用文字。
- **B 实测**　NVIDIA 上保持 Environment Face 和视口可见，显示画布 290×154、渲染宽 232 px，合法正交相机宽高比改为 261∶1。显示区可拟合一行，渲染区高度向下取整为 0。窗口票据 24 上主路已报告 `InvalidImageRect`，场景仍为 23，转换为 0，实际预览字形却是 `Surface preview requires a matching visible scene viewport`。恢复原投影后票据 25 的 63 个最终 UI 色样通过。见 `LayoutCases.hpp` 68–91、`B-Layout-hard.log` 85–103。
- **再次交回 A**　当可见主路只有结构化原因时，按当前准备或输出的实际状态生成占位，保留现有详细正文、池压对照及真正缺少视口的分支。可参照 [ViewStatus](../../../../Editor/Panels/Workspace.cpp) 73–107 的状态含义。覆盖无正文的拟合失败、视口关闭和恢复，直接核对预览区字形，失败时无转换，恢复后只采样新图。
- **A 第三轮整改与自检**　有普通视口像素消费者且候选只带状态枚举时，Editor 复用设置和 Inspector 的原因标签。实际准入和准备正文优先。`Layout-hard.log` 在 261∶1 正交投影下复现渲染画布拟合失败，窗口票据 31 实际显示 `Failed - camera image does not fit the viewport`，转换为零，原场景票据 30 保留。保持同一相机关闭视口后，标签切到缺少可见视口。恢复投影和视口后的票据 33 核对 63 个实际 UI 色样。暂占、硬上限及附加视图成功和再失败的主路拒因均通过原生回归。
- **B 第三轮通过。** [Runtime](../../../../Runtime/Frame.cpp) 在无详细正文时显式传空值。[EditorSession](../../../../Editor/Session/EditorSession.cpp) 仅在有视口请求且有实际像素读者时采用本次输出的原因枚举。NVIDIA 的 261∶1 正交相机在显示画布 290×154、渲染宽 232 px 下触发拟合失败。窗口票据 28 的预览实际显示 `Failed - camera image does not fit the viewport`，无转换，原场景票据 27 保持。保持该相机并关闭视口后仅出现缺少可见视口提示。恢复视口及投影后，票据 30 对应新图，63 个最终 UI 色样匹配。见 `Layout-hard.log` 85–104。
- **回归**　两块设备的池暂占与环境烘焙 Pending、Failed 正文仍保留，解除压力后重新取样，窗口截图请求 1 保存成功。Intel 的 6 MiB 硬上限回放中，离屏路在票据 34 成功或下一轮以 13,189,280 B 被拒时，主路均保留票据 33 的旧色和自己的 8,815,148 B 拒因，未采样预览。见 `Replay-diagnostics.log` 628–716、`More-diagnostics.log` 652–740、`More-hard.log` 69–122。

### CR-008 [P2] 现有预览样点无法区分 TAA 三个位和两个阴影层的实际内容

- **位置**　[任务 3.1–3.2](tasks.md)、[Validity.frag](../../../../Shaders/Passes/SurfacePreview/Validity.frag)、[ShadowLayer.frag](../../../../Shaders/Passes/SurfacePreview/ShadowLayer.frag)。本地交接入口为 `native/Cases.hpp` 的 `DrawWitness` / `Preview`。
- **依据**　[预览验收场景](specs/editor-viewport-output/spec.md) 指定可区分的整数位、实际内容不同的阴影层及对应像素。
- **问题**　B 在 A 的原生采样位置打印了源值。TAA 9 点仅有 RGB 101 和 000，绿位恒零，红蓝始终相同。阴影层 0、1 各 9 点都等于清除值 1。当前断言能核对绑定层号，却允许交换红蓝、忽略绿色或恒白阴影通过。采样终点是转换附件，也没有核对 UI 最终采样的图像区域。见 `b-observations.log` 369、515、529 行。此项是验收证据缺口，尚未见到转换公式错误。
- **整改与验证要求**　在原回放中选择有反应性且覆盖与可靠位能分离的实际像素，并取两个层间深度不同、含非清除值的区域。先断言输入具备区分度，再核对转换色和避开标签的真实 UI 区域。换层或换源后验证读取本图结果，不能仅以程序执行或层号正确作为像素通过依据。
- [x] A 已整改并自检
- A 扩展原生回放的测试场景与取样。`Replay.log` 的 `TAA_BITS` 核对 43,077 个反应性像素及 13,433 个覆盖位和可靠位不同的像素。`SHADOW_LAYERS` 核对两层分别含 1,290、1,120 个非清除值，并验证层间可区分。`UI_PIXELS` 核对实际转换绑定、转换色和每次 63 个最终 UI 色样，覆盖 TAA、阴影层及环境换面换源。
- [x] B 已复核通过
- **B 第一轮通过，包含 B 补充取样。** 全转换附件已覆盖 43,077 个反应性像素和 13,433 个覆盖位与可靠位不同的像素。TAA 最终 UI 的 63 个色样中，20 个有明显绿色、6 个红蓝可分。原网格在两层阴影上仍全为白色，见 `observe.log` 538、758、773 行。B 在同场景扩大标签外采样范围，按实际 UI 映射、双线性过滤和 sRGB 编码逐点复算。层 0、1 各核对 2,280 点，分别有 88、70 点灰度低于 250，两层同位置有 95 点相差超过 8 级，最大取整误差 1 级。见 `MorePixels.hpp` 203–263 与 `more.log` 760–780。换面、换源和失效层无采样的检查也通过。后续如需重放阴影 UI，沿用有区分度的网格。

## B 的注释覆盖

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| Editor/Diagnostics、Session 的 Diagnostics、FrameStatistics、EditorSession、UiFrame | 工作区缓存、值快照和本轮需求 | 只在布局时借用，复制失败保留旧批次，历史按票据保留空点 | 区分文本限频、日志行筛选、曲线断点和图代 | 已核对画布和准备模式，明确空原因与默认文字的区别 |
| Editor/Panels 的 Workspace、PhysicalInspector、ScenePanels 及 ImGui 的 UiRenderer、AssetThumbnails | 选择、字段事务、历史回执和帧内图像 | 实体代、固定资产代、帧内 token 与已接受颜色各自有效 | 区分图像拟合、当前标签、历史票据和缩略图待办 | 已核对点击当帧的等待与历史、拟合失败与隐藏视口的占位 |
| Runtime 的 Main、Frame、FrameStatistics、ScreenTiming | 宿主等待、候选准入、计时和接受发布 | 区分主路、附加路、安全图和失败前缀 | 说明对照顺序、Open 边界、按代补回执及同轮多结果 | 已核对仅有枚举时的原因传递、主路与离屏归因及模式匹配 |
| Runtime 的 PickReadbacks、ScreenshotReadbacks 及 RHI 的 GraphicsStatistics、OpenGL/CommandListCompute | 读回槽占用和实际原生操作 | 失败前缀仍占端点，截图 staging 与原始像素分账 | 保留拾取非阻塞轮询说明，补充暂缓计次和 Dispatch 发行点 | 拾取沿用第一轮结果，第三轮复跑截图对照 |
| Renderer 的 View、Forward、StaticGpu、StaticDraw、StaticTextures、EnvironmentGpu、RenderGraph、SurfacePreview | 类型化源、工作集、图内转换和接受统计 | 说明通道相关版本、紧排物理层、借用与失败后放弃候选 | 逐次解析写后版本，区分源画布、有效区、缩图和各槽累计值 | 已核对转换计费、图代、绑定和驻留退休 |
| ForwardShaderKeys、ForwardShaderPreparation、ProductVariants、Runtime/Resources、三个 CMake 目标及 Shader | 角色、包路径、生成 ABI 和原生布局 | 说明共享接口的活动子集、子视图坐标与颜色编码 | 核对产品目录、TypedPreview 及三个程序 JSON。保留 Taa.frag 和 Engine 构建接线的既有说明，补共享位定义及转换注释 | 已补最终 UI 的分层样本 |

**首审注释**　首审核对交接清单的 51 个文件，在 43 个文件补充或校正注释。其余 8 个保留既有说明或声明式配置。当前注释可用于追踪实现，整改引起的行为变化仍须逐项复查。未代 A 修改产品行为。

## B 首审记录与留存

- **版本**　`v2.0` 无暂存改动。A 登记的 39 个已跟踪改动和 12 个未跟踪源码及构建输入与实际集合、逐项 SHA-256 一致。已核对清单点名的 fixture、回放、链接输入、产品、Shader 包、生成接口与记录。B 注释后按同一算法计算的源码集合为 `3e13d8694bebf7761ecd00d7787c0b40c896e2604691d496a842f9c5e9d4f6f1`，仅作整改起点。
- **B 实跑**　沿用交接的 Release 链接输入和固定场景，在本包 `b-review/` 内独立编译两份回放。NVIDIA RTX 4080 Laptop / 621.01 的 `Replay.exe . diagnostics` 复核槽忙与恢复、同轮 3 项查询、历史断点、菜单停靠、日志与图明细、类型化转换、池压与截图、灯和相机。Intel RaptorLake-S Mobile / 32.0.101.6129 的 `Boundary.exe . diagnostics` 检查大画布与小预览。两份日志中的 `PASS` 仅表示回放执行完成，新增观测的反例见上文。未把两台设备的时间做性能对比。
- **B 复算**　按原票据关联 `benchmark.log`，隐藏组 147–386、可见组 510–749 各有 240 个正常提交，整图 GPU 均无缺样。CPU 已记录区间合计中位数 / p95 分别为 3.917 / 5.935 ms 和 4.695 / 6.479 ms，整图 GPU 为 0.805 / 7.140 ms 和 1.054 / 7.800 ms。文本、日志、图明细增量分别为 0 / 0 / 0 和 183 / 61 / 61。两组普通颜色与 D32 文件逐字节一致，结论限于 A 记录的固定输入。
- **检查边界**　复用 A 的构建、启动及成对测量。原生观测对应补注释前的交接输入。B 逐项核对注释差异、预处理指令、续行、JSON 和链接。未重建注释后的产品及 Shader 包，未执行最终 verify、规格同步或归档。A 整改时请纳入注释后的 Shader 源及传递 include，更新实际生成物和证据身份。
- **首审结论**　首审交回 8 项，第一轮复核沿用原编号。

## A 第一轮整改交回

- **已核对版本**　整改前独立复算 B 注释后的 51 个文件，集合指纹与 B 首审记录一致。整改后按同一算法登记 55 个文件，并重建产品与类型化 Shader 包。 [源码与本地回放记录](tasks.md#a-correction-1)
- **复核范围**　沿用 X 档建议，重点核对同一组合的附件和图池退路、准备失败后各 View 的驻留归属、当前结果与历史票据的分别展示，以及实际取样和最终 UI 像素能否区分各通道。B 复核及后续签收沿用以上 CR 编号。

## B 第一轮复核记录与留存

- **B 验收版本与结论**　2026-12-10 第一轮复核未签收。代码正确性仍有 CR-002、CR-007 两项 P2，保留 5.3 待验收。A 的 8 项自检标记记录第一轮交回情况。
- **版本核对**　基准与本单一致，无暂存改动。43 个已跟踪和 12 个未跟踪源码及构建输入与 A 构建前、交回时两份清单一致。相对首审注释版变化 16 个文件。逐项核过 10 个场景输入、28 个回放输入、31 个链接输入、2 个产品、762 个 Shader 包、14 个生成接口文件、18 项记录与 11 个文档输入。
- **B 实跑**　以独立场景副本和用户数据目录重放 A 的 Release `Replay.exe` 和 `Boundary.exe`。另用相同链接输入独立编译 B 的 `Replay.exe` 和 `More.exe`，分别留存 `observe.log`、`more.log`。NVIDIA RTX 4080 Laptop / 621.01 和 Intel RaptorLake-S Mobile / 32.0.101.6129 均复现 CR-002。CR-007 的池压字形、CR-008 的密集取样在 Intel 验证。补充回放的 `PASS` 仅表示断言通过，另行打印的反例按上文判定。
- **B 复算**　复用 A 的 NVIDIA 固定质量测量。隐藏组 147–386 和可见组 510–749 各 240 张正常票据，整图 GPU 与实际交换均无缺样，普通颜色与 D32 文件逐字节相同。CPU 已记录区间合计中位数 / p95 为 4.890 / 6.950 ms 和 5.631 / 8.784 ms，整图 GPU 为 0.802 / 0.824 ms 和 1.060 / 8.238 ms。文本刷新、日志读取、图明细采样分别为 0 / 0 / 0 和 183 / 61 / 61。详见 `metrics.json`，仅适用于原测量条件。
- **注释可读性**　本轮在 14 个文件补充或校正曲线与日志裁剪、图代和候选、对照范围、物理与逻辑驻留、绑定寿命及占位原因等说明。现有说明与实现一致，两项未通过路径待整改后再核对。逐文件比较非注释内容、预处理指令与续行均未改变，差异见 `comments.diff`。
- **交回版本**　B 补注释后的 55 个输入集合 SHA-256 为 `449846f74a83bcd3c270a182dc626245fc9ec9814b97e0a4ca3384829d9f0a43`，见 `build/d16-t06/b-recheck-1/b-annotated-source.json`。该版本供 A 继续整改。原生回放对应补注释前的 A 交接版本。复用 A 的产品构建与启动，未重建注释后的产品，未执行最终 verify、同步或归档。

## A 第二轮整改交回

- 从 B 补注释的 55 个文件复算出同一输入指纹，整改后有 9 个文件相对该版本变化。六项 B 通过记录沿用原编号。两项保留问题的源码指纹、设备、运行入口和实际回归结果已登记。 [A 第二轮整改与自检](tasks.md#a-correction-2)

## B 第二轮复核记录与留存

- **B 验收版本与结论**　2026-12-10 第二轮复核未签收。CR-001、003、004、005、006、008 保持通过。CR-002、007 两项 P2 交回 A。任务 5.3 保持未勾选。
- **版本核对**　分支及基准与交接一致，无暂存改动。第二轮构建前和交回的 55 个源码与构建输入指纹一致，包含 43 个已跟踪和 12 个未跟踪文件。相对第一轮 B 注释版有 9 个文件变化。逐项核对 10 个场景输入、21 个回放与构建输入、31 个链接输入、2 套产品、762 个 Shader 包、14 个生成接口文件、15 项记录与 11 个文档输入，均匹配。Shader 包及生成接口与第一轮逐项相同。
- **B 实跑**　使用独立场景和用户数据目录，重放 A 的 Release `Replay.exe <B 目录> diagnostics`、`More.exe <B 目录> diagnostics` 和 `More.exe <B 目录> hard`。另用同一批 Release 链接输入编译 B 的 `More.exe` 和 `Layout.exe`。Intel RaptorLake-S Mobile / 32.0.101.6129 复核模式切换和离屏对照，NVIDIA RTX 4080 Laptop / 621.01 复核相机拟合早退。两项反例是对实际 UI 输出的额外观测，日志末尾的 `PASS` 只表示现有断言通过。
- **注释可读性**　核对 9 个变化文件及直接消费者，在其中 8 个文件补充或校正 Inspector 追加绘制、布局度量与最终请求、灯光准备与接受、拒因借用及主路回退说明。保留 `Editor/Session/FrameStatistics.hpp` 现有画布字段说明。逐文件核对非注释内容、预处理指令和续行，均未改变。两条未通过路径的说明随修正复查。
- **交回版本与限制**　注释后的 55 项源码集合 SHA-256 为 `3a424955e32b01b7f26310c1778de5fcfed54311370cda213b8a56a7aa6be0f1`。见 `build/d16-t06/b-recheck-2/b-annotated-source.json`、`comments.diff` 和 `b-recheck-evidence.json`。原生结果对应 A 第二轮交回版本。复用 A 的 Debug/Release 构建与启动，未重建注释后的产品。第一轮性能测量留在原输入下，本轮未重测或据此推断性能变化。

## A 第三轮整改交回

- 源码输入与 B 补注释后的 55 项独立复算匹配。相对该版本修正 6 个文件并保留 B 记录。两项剩余路径在第三轮实跑，等待 B 核对结论与受影响的注释。 [A 第三轮整改与自检](tasks.md#a-correction-3)

<a id="b-recheck-3"></a>

## 本轮验收与留存

- **B 验收版本与结论**　2026-12-10，D16-T06 第三轮复核签收。CR-001 至 CR-008 全部通过，无遗留正式问题。基准为 `v2.0` 的 `b4847f9ccd702ad6cad50746023fe49296a9e556`。已勾选 [任务 5.3](tasks.md#b-recheck-3)。
- **版本核对**　无暂存改动。43 个已跟踪和 12 个未跟踪源码及构建输入与 A 的构建前及交回集合一致。相对第二轮 B 注释版变化 6 个文件。复核 10 个场景输入、34 个回放及构建输入、31 个链接输入、两套产品、762 个 Shader 包、14 个生成接口文件、18 项记录与 11 个文档输入，均匹配。
- **代码正确性**　复核了灯光准备、同帧选择、接受发布以及预览原因从主路到 UI 的传递。重放裁剪与迟到计时、截图、环境换源、TAA 和阴影分层等组合。大画布 Bloom 与同点拾取、绑定及单 View 驻留限额沿用第一轮结果，相关计费和缓存实现未变。本轮未重跑这三组专项。
- **注释可读性**　核对 6 个修正文件及直接消费者。在 PhysicalInspector、EditorSession、UiFrame 和 Runtime/Frame 补充模式生效时机、空正文约定、实际视口读者和标签省略条件。保留两份 FrameStatistics 文件的模式身份和接受说明。逐文件核对非注释内容、预处理指令及续行均未变化。差异见 `comments.diff`。
- **证据边界**　复用 A 的 Debug/Release 构建和启动。B 使用独立场景副本及用户数据目录，重放 A 的 Release 程序，并用同一批链接输入编译 B 的 Selector。设备为 NVIDIA RTX 4080 Laptop / 621.01 和 Intel RaptorLake-S Mobile / 32.0.101.6129。原生结果对应 A 第三轮源码 `229f9b46c4cd8905f74bd194fe1ed5fa21b339c57ca108ea89a068b74bb2d12e`。B 未重建补注释后的产品。
- **交回 A**　签收源码集合 SHA-256 为 `88ec56d4e94236dcf89fcdac38ddeb09f055c9aca11914e0957f872a97ecbe1d`。本地 `build/d16-t06/b-recheck-3/signed-inputs.json` 分别登记签收输入、实跑输入、产品、链接单元、包、接口及回放证据。实际审查档位、模型及推理级别仍按维护者确认情况记录。

### B 第三轮同质量测量

使用 A 第三轮 Release `Replay.exe build/d16-t06/b-recheck-3 benchmark`，在上述 NVIDIA 设备上复用四面片、固定相机和环境。窗口 1000×640，Forward 无 AA，渲染画布 785×441，显示画布 981×551。可见组打开四个诊断面板和 Environment Face。两组各预热 120 帧，再各采 240 帧。逐票核对两组的视图配置，普通颜色和 D32 文件逐字节一致。耗时列为中位数 / p95。

| 指标 | 隐藏组，票据 154–393 | 可见组，票据 517–756 |
|---|---:|---:|
| CPU 已记录区间合计 ms | 4.733 / 10.125 | 5.560 / 10.475 |
| 面板构建 ms | 0 / 0 | 0.043 / 0.190 |
| 有限事件等待 ms | 53.689 / 56.225 | 52.712 / 64.356 |
| PresentWait ms | 0.037 / 0.060 | 0.038 / 0.103 |
| 整图 GPU ms | 0.110 / 0.117 | 0.148 / 0.155 |
| CPU / GPU / 交换有效样本 | 240 / 240 / 240 | 240 / 240 / 240 |
| 原生 Draw / 绑定，中位数 | 12 / 61 | 25 / 68 |
| 上传次数 / 字节，中位数 | 7 / 19,638 | 8 / 161,156 |
| 新建纹理 / 缓冲存储，中位数 | 5 / 3 | 6 / 4 |
| 文本刷新 / 日志读取 / 图明细采样 | 0 / 0 / 0 | 184 / 61 / 61 |

两组 GPU 均无缺样，未出现槽忙、暂停或上传等待轮次。原始数据见 `Replay-benchmark.log`、`metrics.json` 和两组普通颜色、深度文件。结论限于本次固定条件，不跨轮次或设备比较性能。

- **A 最终验证**　尚未执行。B 签收后由 A 在 [change tasks](tasks.md) 留存实际审查配置、修正与复核摘要、最终版本、证据及限制。
- **归档与重置**　闭环验收、最终验证、留存及归档成功后再按[空模板](../../../../Docs/CodeReview.md.tpl)重置，当前保留本问题单。
