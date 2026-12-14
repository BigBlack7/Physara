# Tasks

## 1. A · 固定 D18-T07 的候选与判据

- [x] 1.1 按[前置与计划](../../../../Docs/Developments/D18-Vulkan.md#d18-t07)确认 T06 归档和当前任务身份。按[构建说明](../../../../Docs/Build.md#developer-build)取得可追溯的 Release 产品和 Debug 诊断构建。核对提交、暂存与未跟踪有效输入、配置、实际链接库、程序及同配置 Shader 清单和包摘要，排除混用旧产物。
- [x] 1.2 在本文件登记[配对输入](design.md#pairing)、来源和许可、生成参数与内容摘要、相机及事件序列、预期工作和[分阶段判据](design.md#quality)。先冻结区域、边缘规则、独立参考和误差界。已有配方可还原时复用，临时工程、样件、脚本和回执仅放 `build/d18-t07/`，核对正式构建无此依赖。
- [x] 1.3 用一组正常帧校准两端的观察方式。确认临时读回对应同源生产者、实际范围、接受票据和完成后的行距。与无额外导出的实际产品核对活性和有效配置。用错相位或旧输出及一个局部超差样点验证能拒绝误配并定位最先失败的阶段。合格结果计入第 3 组。

## 2. A · 区分产品下限、实测设备和生效配置

- [x] 2.1 按[设备条件](design.md#devices)列出两端每项产品需求和实测环境。分别以 `--backend=opengl` 和 `--backend=vulkan` 启动同一 Physara 程序。短启动可加 `--hidden --poll-limit=6`，若尚未呈现则用第 3 组正常帧补证。按所选 GPU、驱动、系统、API、启用项、当前 surface、交换或呈现回执及退出核对身份。保留不可用候选的首因及离屏范围，不合并不同设备结果。
- [x] 2.2 从实际资源、布局和包反射还原路径最低格式、样本、用途和绑定需求，按维护者确认在 RTX 4080 Laptop 执行 Vulkan 代表操作和正常产品帧。结合 2.3 登记下限、实得值与拒因，复用匹配帧。其他硬件不作支持承诺，受控或离屏证据不能代替指定实机。
- [x] 2.3 用一处实际受限的用途或活动绑定及相邻可用配置核对请求、实际结果和界面或诊断。必要时以既有受控入口缩减单项限额验证拒绝，标注操作范围。检查另一端独立可用，旧画面或合法降级未计入原配置通过项。

- [x] 2.4 按[窗口增量](specs/vulkan-window-presentation/spec.md)让合格独显优先于核显。用逆序枚举、独显不合格但核显合格和全部不合格对照核对选择、原候选编号、清理和显式失败，并在实际设备确认所选 GPU 与呈现。更新运行说明。

## 3. A · 采集配对帧与静态物理结果

- [x] 3.1 按[主帧设计](design.md#cases)在两端取得三路径各自 None、FXAA、1:1 HDR TAA 的九组配对结果。核实实际 Shader、设置、可见工作、两套矩形、正常提交和成功呈现，TAA 需建史及相容前驱。列出各组有效票据和采样相位，排除等待、占位、保留旧色和安全 UI。
- [x] 3.2 结合[直接和间接绘制](../../../specs/opengl-immediate-draw/spec.md)与[真实静态批次](../../../../Engine/Renderer/Draw/StaticDraw.cpp)验证非零首实例、首索引、基顶点及合法偏移。按独立几何位置和颜色核对非对称角标、scissor、正反面、负缩放、双面、MASK 孔、主深度梯度与远面覆盖。留存可区分漏加和重复加基值的结果。
- [x] 3.3 按[目标扩展表](design.md#cases)将每项 glTF/GLB 输入追到实际节点、Primitive、实例、材质参数、有效角色与可辨响应。比较三路径的核心、Unlit、扩展和透明角色，核对 Deferred 无丢失或重复着色。用已有 required 拒绝及 optional 回退对照区分 CPU 报告与实际贡献，记录未覆盖的组合。
- [x] 3.4 用全灯参考和已知遮挡面核对普通 Froxel、溢出全灯及无范围灯，分别比对方向级联、spot、point 的阴影深度和 Hard/PCF 受光，保持 IBL 与天空。按登记的连续区和边缘规则记录 HDR、D32、覆盖和失败坐标。
- [x] 3.5 用同一背景上的薄壁、体积色散、前后异色 BLEND 核对透明前历史、吸收、折射、排序和代表深度。用独立 over 与反序结果区分层次，核对适用的透明可靠性标记，留下实际源和结果对应关系。

## 4. A · 核对时域、镜头和窗口

- [x] 4.1 在两端用同一透视序列验证 [SSR](../../../specs/screen-space-reflections/spec.md) 的有效命中、环境退路和透明前前驱。结合 TAA 的固定细节计算收敛与误差，沿移动、显露、透明覆盖、曝光改变和静态内容编辑核对历史使用、拒绝及重新建立的实际票据。
- [x] 4.2 复用相位匹配的结果，对照镜头旁路与启用时的焦点、近远 CoC、超白和 Bloom 增量，确认不改写仍相容的上游历史。核对 None 与 FXAA 的零抖动输入、FXAA 边缘和平坦区、TAA 稳定输出，以及实际送入显示变换的 HDR。
- [x] 4.3 按[显示序列](../../../specs/display-post-processing/spec.md)用独立灰阶、亮色和已知 UI 覆盖对照实际调色、线性合成和一次 sRGB 编码。核对干净画布、留边、实际窗口方向、GL 最终复制与交换、Vulkan 原图及呈现。以同一批结果完成同路径跨后端和各端内部三路径比较，逐阶段登记有效样本数、极值、越界位置与结论。

## 5. A · 复核编辑器操作和在途寿命

- [x] 5.1 复用非对称场景，在两端从实际显示位置点击已知实例并检查留边。让一次新选择取代未完成拾取，验证[输入映射](../../../specs/editor-session-input/spec.md)、单像素读回及最终实体身份，迟到结果不覆盖新意图。
- [x] 5.2 分别从两端编辑器请求[三类截图](../../../specs/editor-screenshot-capture/spec.md)，解码实际文件。按各自请求和完成票据检查 SceneHDR 的有效矩形、去预曝光、超白和 EXR 元数据，ViewOutput 与 FrameOutput 的范围、UI 有无、方向及存储色码，独立核对窗口呈现。
- [x] 5.3 在单独开发会话对正在使用的 Shader 先引入可定位失败再给出兼容修订。两端分别核对[热重载](../../../specs/shader-generation-reload/spec.md)的诊断、原代持续绘制、新代整体生效及可辨颜色、旧代最后使用和退休，开发输入仅修改临时副本。
- [x] 5.4 在同一有限[图池](../../../specs/render-graph-resource-pool/spec.md)预算下依次观察未完成、已完成仍被外部持有、两者均解除及兼容复用。核实新旧内容、占用和背压，不用逐帧等待腾空资源。硬限拒绝已有同条件证据即可复用。
- [x] 5.5 两端在仍有已接受的图和读回工作时退出。核实停止发布、帧槽和异步工作终态、实际完成与原生释放顺序。GL 核对上下文有效期，Vulkan 另核对呈现完成与外借解除。记录验证层、同步检查、原生诊断及是否正常关闭。

## 6. A · 处理差异并交接首审

- [x] 6.1 在第 2–5 组发现差异时即保存首次失败输入和阶段，在责任模块按原合同修复，复验最小反例及受影响的最终消费者。统一核实候选没有遗留静默减项、超差、非法操作或提前回收。无须修改产品时记录对应依据。输入不变且风险已有证据即止。
- [x] 6.2 对照[规格增量](specs/project-baseline/spec.md)逐场景留存命令、输入身份、配方、判据、结果与限制。区分当前实跑、匹配复用、受控、失败、未覆盖和不适用。核对默认 OpenGL 未退化、Debug 诊断和 Release 实际结果。检查链接、差异和 `openspec validate verify-opengl-vulkan-rendering-parity --strict`。必需项缺证不勾选。
- [x] 6.3 本地检查通过后，A 更新[执行入口](../../../../Docs/Developments/Developments.md#current-stage)与 T07，在[实时问题单](review-signed.md)交接候选、范围、可复核输入及回执。按[评审分级](../../../../Docs/Developments/AgentModels.md#review-tier)及[当前映射](../../../../Docs/Developments/AgentModels.md#model-mapping)记录建议 B 档位、模型与实际风险，核对独立审查项仍未勾选，交维护者调度。

## 7. 独立审查与整改

- [x] 7.1 B 独立核对候选、受影响文件和消费者、配对与误差依据、设备实测和寿命证据。按[审查流程](../../../../Docs/Iteration/Workflow.md#handoff)补齐涉及的第一方文件注释，在问题单记录实际配置、稳定 CR 编号或无发现结论及审查范围。2026-12-14 [B1 首审与注释](review-signed.md#b1)完成，CR-001 至 CR-007 待 A 整改，未签收。首审配置待维护者确认。
- [x] 7.2 A 按 CR 逐项整改并自检，保留 B 注释，登记新候选及受影响的复验结果。无需修改时记录依据，只确认 A 的字段并交维护者调度复核。2026-12-14 [A2 本地复验](#a2-handoff)通过，七项均待 B2 独立复核。
- [x] 7.3 B 独立复核最终版本、每项 CR 和注释，分别记录正确性、可读性及签收输入。未通过沿原编号退回，签收只由 B 确认。2026-12-14 [B2 签收 A2](#b2-review)，CR-001 至 CR-007 全部关闭，交 A 核对签收输入并完成第 8 组。

## 8. A · 签收后验证及同步

- [x] 8.1 核对最终签收版本及产品、运行资源、临时观察和原始证据身份。留存签收原件与可追溯副本，在本文件记录档位建议、实际 B 配置或未确认状态、各轮 CR 结论、验收证据与限制。产品输入改变则交回 B 复核。
- [x] 8.2 执行最终 OpenSpec verify 及两端原生验证。逐项核对设计与规格、实际有效配置、指定实机和能力门槛证据，用签收候选确认正常场景、实际呈现和关闭，按输入等价性复用其余有效证据。未解决的必需缺口阻止同步。
- [x] 8.3 验证通过后仅同步 `project-baseline` 与 `vulkan-window-presentation` 的新增要求与场景，核对原 OpenGL 条款和其余规格不变，执行 `openspec validate --all --strict` 并核实归档前任务、签收留存和链接齐全。移动后的事项按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)执行，届时记录实际结果。

<a id="a-inputs"></a>
## A 实施记录 · 2026-12-13

### 候选和预登记

- 起点 `v2.0@afbb0961a4a2a98be49d89e60396c7bc9d0a3d0a`，T06 已归档，暂存为空。启动时只有总表、D18 分卷及本 change 五个文件有差异。使用 VS 2022 x64。临时目录下文均相对 `build/d18-t07/`。
- 九组主帧用[四项授权原件及摘要](../../../../Assets/README.md#forward-参考场景)。`Inputs.py` 复制原件，派生文档仅移除 environment 以隔离直接光，并显式写入三种 opaquePath 和三种 antiAliasing 的组合。原件和九文档的 [inputs.json](../../../../build/d18-t07/inputs.json) SHA-256 为 `9ea5477e2048efac31e12ab33487d568be415518e24f7c7a208966f6ded9ba97`。保留原正交投影、三灯及 f/4、1/16 秒、ISO 100，环境另用原场景核对。
- 同一候选两端以隐藏窗口 656×440、VSync 1、预热 1 和采样 1 起步，按实际画布和接受相位配对。按[判据](design.md#quality)取左上原点，平面内点为投影到灰板中心 ±0.2 m、发光片及红绿方向标记内的连续区。平面深度为 `(25−8)/24.9`，背景另辨。遮挡轮廓、斜边和采样核过渡区单列。先核对 HDR、D32，再核对时域和显示。保留全域极值及失败坐标。以相位错配和一个连续区红通道 +0.1 的分析副本作负控。后续新增标样在取得结果前分别登记。

### 构建与首帧校准

- `cmake -S . -B build/d18-t07/native -G "Visual Studio 17 2022" -A x64`，按 Release、Debug 分别 `cmake --build build/d18-t07/native --target Physara --config <配置> --parallel 8`。两配置通过。最初沙箱内 product 目录 MSBuild 节点阻塞，核对命令行后停止该次构建，不采用其产物。Probe 首次提前链接缺尚未生成的 Platform 库，正式库完成后链接通过。
- `python -B build/d18-t07/Candidate.py` 核对每配置 10 个 Runtime 对象、26 库、运行头引用与 381 份包内部摘要。[初始候选](../../../../build/d18-t07/candidate.json) SHA-256 `54108c7589124b1c4318a4c0078dd879990855f9665394d990f696999be20cf2`，Release exe `9c4d8ec123a28625d0f7ab1fd09b5dba56bc9a108a9ce89d9a4d459e8a4ca985`，Debug exe `24d85d0a42bdc3e524228231142118f2235525168bbcd2e4fa7215e043df8845`。Packages.py 复算 ABI、反射、SPIR-V 与印记，两配置活动片元合计峰值 8，最大常量 720 B、结构化容量 1048576 B。
- 运行 `Run.py control Physara Release opengl,vulkan forward-none` 和 `Run.py cal3 Probe Release opengl,vulkan forward-none,forward-taa`。Probe 用 Prepare.py 从正式主循环和 Frame 派生，链接上述正式库。保留 cal 的 GL D32 不支持 staging 和 cal2 的非空 pack 绑定。cal3 通过声明的 CopySource 对 GL D32 和 R8_UINT 用 DSA 同步读回，保存恢复 PBO 及行状态，其余在 Graphics Event 完成后映射。该观察不扩大 GL staging 支持。
- Pair.py 核对正式与观察程序的场景、有效配置、相机、资源及实际 Shader 内容相同。两端正式票据均为 11、15 个活跃 Pass。额外四个复制后 [GL](../../../../build/d18-t07/cal3/forward-none-opengl/err) 票据 12、[Vulkan](../../../../build/d18-t07/cal3/forward-none-vulkan/err) 票据 13，均为 19 个 Pass，交换成功。实际画布 640×363，矩形 (78,0,484,363)。左板 (168,254) 两端 D32 均 0.6827309132、红 0.05291748，发光片红 2.5。错误相位和单点干预均被检出，只有预定像素超界。

### 首个产品差异与附加标样预登记

- Forward 与 Forward+ 通过首轮帧配对，Deferred 在 [Release](../../../../build/d18-t07/original/deferred-none-vulkan/err) 和 [Debug](../../../../build/d18-t07/original-debug/deferred-none-vulkan/err) 正式程序均以 1 退出。DeferredLightingPhysical 入口位置 0 不匹配。共享 StaticForward 声明 13 个插值输入，全屏 Display.vert 只产生位置。保留 Vulkan 的入口校验，令接口生成器支持仅省略用户片元输入，由 Deferred 共同入口显式采用，ABI 与网格插值不变。生成器进入工具指纹，重新配置、构建两配置并重新采集全部九组。
- `Samples.py` 生成第一方四边形、2×2 纹理及场景，沿原正交相机与曝光。Tiles.glb SHA-256 `0a7540fcea86dd255a2778fb1a81ad4c8ed9430721152d28a8c265dd4b751dc9`，Neutral.gltf `b08764c65c1682dd4d090163727d89cc7c0ea81c722c3b2c5100176e91ad27e7`。顶部四格中心 x=−3、−1、1、3 m，y=1.9 m，对照核心与 IOR/specular、clearcoat/sheen、anisotropy、iridescence 的活动角色和响应。中排 y=0.25 m，检查偏移半宽的 MASK 左孔右红、发光、负缩放及双面。底排 y=−1.6 m，x=−2.8、−0.5 m 检查薄壁和体积相对后方 z=−0.7 m 条纹的深度和吸收。x=2.25 m 取实际底色，依次以 0.25、0.5 合成远红和近绿，每次允许一个 FP16 ULP，反序应可辨。避开边缘三个像素，光照与深度沿用原界。

### 九组配对

`python -B build/d18-t07/FinalPair.py matrix` 核对[配对记录](../../../../build/d18-t07/matrix.json)、场景、有效配置、实际 Shader 清单、正常交换与退出。Forward、Forward+、Deferred 按 None/FXAA/TAA 顺序的 GL 与 Vulkan 票据依次为 13/14、14/15、15/16，12/14、14/15、15/16，16/17、17/18、19/19。三组 TAA 均从无前驱建史并取得第 2 相位，jitter (0.25,−0.3888889)，可回查对应前驱。正式 Deferred None 与观察运行扣除四个复制后活跃 Pass 数一致。此处确认取得匹配帧，画质按各阶段另判。

### 定位连续区超差

在 `pairs/` 读回中，Deferred None 右板中心向两侧各取 11 像素，1587 个分量中 1410 个越界。像素 (415,264) 有分量 GL 0.064208984375，Vulkan 0.065185546875，差值为原界的 1.102 倍。两侧相对本机 Forward 均合格。追加 `T07_FIELDS=1` 读[GL](../../../../build/d18-t07/fields/deferred-none-opengl/err) 和 [Vulkan](../../../../build/d18-t07/fields/deferred-none-vulkan/err) 的 G0、G1。相同的线性基色 0.5 对应 sRGB 理想码 187.516，G0 实存 187 与 188，G1 均为 (0,0,1,0)。下一候选要求两端该点存最近码 188，按原界复测两板与上游依赖此生产者的配对帧。

### 定向场景预登记

`More.py` 以原相机和[多灯配方](../../../../Docs/Performance/OpenGLQualityCostBaseline.md)生成 Many，保留原三灯和 80 盏同位 0.01 cd 点光，要求发生溢出且左板与全灯符合原界。Occlude 在 z=0 受光面前放置 z=1 的两块投影板，方向光绕 Y 转 0.5 rad，聚光灯与点灯在原位置，均打开投影，按 512 像素、四级方向、spot 与六面 point 申请。核对层数和各组非清除样点，离边界内点用实际遮挡投影与关阴影对照，PCF 过渡只在采样足迹内解释。Lens 组采用原四元数与位置、透视 yfov 0.75、近远 0.1/25、焦距按传感器与垂直视角换算，f/1.4 对焦 8 m。倾斜金属板预期向右命中红亮标，和板外环境退路分开。视深 5、8、9.7 m 的亮点区分近、焦内、远；SSR、DoF、Bloom 逐次启用，比对上游与镜头后颜色。按生成脚本记录的参数、[原有数值判据](design.md#quality)及实得像素检查。

首轮 LensTrace 的追踪最大置信度为零，保留原记录。入射几何令光线朝 +Z，前向亮板法线与反射射线同向，按背面权重不可命中。追加 `Reflection.py` 的 Hit 序列，沿用原模型，镜面改为绕 Y 1.15 rad，发光板中心 (1.1,0,−1.38)，宽 1.45 m。预期中央反射向 +X、−Z，在亮板朝向有效时取得非零置信度和红色优势，板外保留环境退路。各端按匹配的真实有效相位复核。

### 2026-12-14 · 复验与受光

- `ColorPair.py matrix` 核对[更新后的九组](../../../../build/d18-t07/color-matrix.json)。[G0 写入](../../../../Shaders/Passes/GBuffer/Core.frag)先选最近可表示线性值，sRGB 附件仍作一次编码。两端灰板实存 188，右板中心红通道 0.06030 / 0.06046。该次增量仅重编 StaticCoreGBuffer 包，两端 Debug 和 Release 正式 Deferred 均成功。最终 Deferred 的 None、FXAA、TAA 采样票据依次为 14/14、14/15、16/16。其余两路径使用生成器修正后同一批不受此包影响的结果。
- `Materials.py` 读取 `mat/` 的 Forward、Forward+ 与 Neutral，以及 `color/` 的 Deferred。GL 和 Vulkan 各有三路径四项扩展、两项折射和两项 BLEND。可见体积按 RGB 色散模式，较薄壁对照红通道从 24.875 降到 24.3125。两端折射前、后 D32 为 0.65461850、0.69477916，BLEND 保留下层 0.65461850。透明区 reactive 为 1，旁侧为 0。独立 over 最大通道差 GL 0.000293、Vulkan 0.000120，反序相差超过 0.01。两端各角色标样在同一 HDR 界内。首轮临时脚本将派生场景写在 Debug 副本，Release 未打开，改正临时输出目录后复跑。
- `Light.py` 复算 `lights/`、`hard/` 和 `pcf/`。两端正常 Forward+ 无溢出，83 灯时两路 Froxel 均有 1348 格溢出、局部全表 82。左板全灯与 Forward+ 红均 0.05303955，Deferred 为 0.05328369 / 0.05343628，保留原场景无范围灯。四级方向、spot 与 point 六面共 11 层，Hard 和 PCF 同端深度一致，跨端最大差 1.193e−7，各层清除掩码一致，后续复用 11 层。x=−2.44、0.15、−1.6、0.35 m 遮挡点均衰减，x=1.4 m 对照不变。原场景 IBL 与 sky 均有效，两端在 (−3.8,0) 的天空为 (0.052063,0.039063,0.052063)，符合环境方向和 16 倍强度。HitTrace 两端追踪纹理 (203,223) 为 (7.160156,1.791992,0.717773,1)，原背面标样置信度为零。

### 编辑器与时域复测输入

`Session.py` 使用正式异步 Open 及 EditorSession。固定工作区不接收交互事件，截图动作由只读菜单意图进入，拾取改用独立的 Interactive 会话。以 (0.1875,0.7)、(0.675,0.7) 两个图像 UV 对应左、右板，另点左留边。第二次点击后用 reference-05 显式替代。保存三出口，按源版本还原 EXR/PNG。另用相同场景的 TAA 序列，正常接受第 5 帧后平移 0.18 m，第 8 帧后 +1 EV，第 11 帧后标记 camera cut，第 14 帧后隐藏发光片。检查受光前驱、显露、曝光换算和内容重建。固定细节用原红色斜边的投影三角形，按实测抖动与独立空间积分对比两个完整周期。

### 截图和编辑输入

两端用 `Play.py ui forward-taa` 沿产品 Open、普通帧、三次截图意图和异步文件输出执行，LOCALAPPDATA 只在子进程指向对应临时目录。每笔状态为 Saved。用 [Decode.py](../../../../build/d18-t07/Decode.py) 解 ZIP EXR 与 PNG 滤波，核对截图 1–3 的生产帧 10–12。两端 484×363 EXR 的 scene-linear、色度、1/307.2 源曝光和每个 RGB 通道按一次去预曝光的 FLOAT 舍入逐值匹配，峰值分别 4173.60 和 4176。640×363 视口及 656×440 窗口 PNG 均标记 sRGB，所有行的 RGB 与原附件逐码一致，窗口另有相应成功交换。

### 能力、拾取与收敛对照

- Windows x64 10.0.26300，产品证据见 [GL](../../../../build/d18-t07/color-product/deferred-none-opengl/out) 与 [Vulkan](../../../../build/d18-t07/color-product/deferred-none-vulkan/out)。GL 4.6 Core 为 Intel RaptorLake-S Mobile Graphics Controller 32.0.101.6129，实际交换间隔 1。Vulkan 1.3 产品为 NVIDIA RTX 4080 Laptop 621.01，族 0，FIFO，窗口格式及 maintenance1 按[设备表](design.md#devices)准入。两端均成功完成窗口提交、呈现、关闭。原生 [Limits](../../../../build/d18-t07/limits.log) 对同 UUID 去重，Intel 的 Vulkan 设备和普通 surface 查询可用但缺 maintenance1，Microsoft 转译层物理 API 4202855 低于 4206592。产品最紧的实际设备与理论下限仍分列。GL 和 Vulkan 选用不同 GPU，结论限实测组合。
- `Play.py pick3 forward-taa` 在 Interactive 会话注入受控位置事件并真实执行 ID 和复制。左板中心按 CPU 图标优先选中了 point，故改取无遮挡位置。两端在 UV (0.224,0.7) 均选中 receiver，(0.715,0.7) 提交新拾取后在第 11 步先选 reference-05，迟到结果未覆盖。第 14 步左留边无 UV 和新请求，第 17 步仍为 reference-05。[GL](../../../../build/d18-t07/pick3/opengl/err) · [Vulkan](../../../../build/d18-t07/pick3/vulkan/err)
- `Play.py move forward-taa yes` 通过相机实体编辑改变实际视图。两端板的起列从 139 移到 127，票据 16 接续 15，+1 EV 时发光红 2.5→5，19 接续 18。cut 和静态隐藏后的票据 22、25 均不借用前驱，发光位置恢复背景。第一轮只修改导航位姿，在实体相机下无预期位移，不作移动证据。
- `Temporal.py` 对原斜边 746 点得两端 RMS 比 0.94868，超过 0.8，MSE 从 0.00010814 降到 0.00010359。原区域横跨未覆盖背景和遮挡显露，不能将需要拒绝的历史当作可信同表面累积。保留该失败对照。按[D15 原几何条纹](../2026-12-06-verify-temporal-lens-and-display-pipeline/tasks.md)补独立的同表面细节，保持原收敛界。`Stripe.py` 创建 64 条同深度不透明几何条纹，宽 1.625 像素，交替 0.625 与 0.125，中心行 x=272..367，每像素 128 子采样，两个 16 相位周期。模型 SHA-256 `6e4391b4d9a7aa1f2e7bcdda0fe3c5a54ecb92f50e737fc4e94ec37ffcb3d83f`。

### 目标扩展和时域

- Tiles 的 20 个平面各自引用自己的 Primitive 0，按节点名与色块一一对应。两端灯表均有导入的 80 cd 点灯及 96 lux 方向灯。三路径均交付 4 项 lit 扩展，Deferred 统计实际执行 4 项。前四项相对 Neutral 的中心最大通道响应依次约 0.02939、0.10815、0.02536、0.03348。变换后的 MASK 为左孔右红，发光片红 ≥ 2.5，翻转与双面区域各有预期颜色。按[固定资产合同](../../../specs/static-gltf-import/spec.md)只覆盖本次有限组合。另以 `Fallback.py` 将旧 specular-glossiness 标为 required 或 optional。两端 required 在 `/extensionsRequired/0` 明确拒绝、退出 1，optional 按已有核心路径接受、退出 0，核心角色 18，未作为旧扩展生效。
- `Stability.py` 读取两端 `stripes/` 的 32 个连续相位。第二周期相对仅当前重建的亮度标准差 RMS 比分别 0.121398、0.121401。128 子采样参考的空间 MSE 从 0.01022546 降至 0.00080912、0.00080914。沿用 0.8 上限，不将遮挡显露的原斜边报告为同表面通过。移动序列 (194,254) 由灰板显露，两端重建红由 0.05276489 转为当帧背景 0.01799011。对照前述 SSR 有效命中、退路、独立前驱和相机及静态编辑回执。

### 图池和独立观察

`Native.exe pool` 沿正式库编译并执行一个 16 B 瞬态写入导出，使用单槽 16 B 池，15 B 硬限明确拒绝。[两端回执](../../../../build/d18-t07/native-pool.log)显示第一次使用未完成时再次借用被拒。Event 完成后导出仍持有，借用继续被拒。解除后复用，创建 1、命中 1，GL 读回 110→111，Vulkan 112→113。调试时曾缺少 Common 入口与瞬态额度，误读池导出的空 object 字段，临时程序改为按合同取 Get()。直接与间接绘制另读回 R32_UINT 和 sRGB，GL 不支持的两端均为 staging 的额外缓冲复制已从绘制夹具移除。

窗口追加四角方向及 UI 参考。顶端黑底，x=12..53、y=10..31 内白色 alpha 128 预期 188 码，外侧黑，(90,20) 为 (240,50,10)。GL 在末端复制后交换前另读默认背缓冲、按物理行序核对。Vulkan 以原图 UI 后的图内读回及同笔交换为准。退出对照关闭额外同步观察，截图提交且尚在途时停止正常主循环。

### 在途退出

`T07_EXIT=yes` 时 `Quit.py closing forward-taa` 使用 Session.exe，禁用临时图导出和观察等待。在截图正式登记后退出，命中票据 21，两个设备各有 GPU 读回 1 笔，图池在途／已用为 [GL](../../../../build/d18-t07/closing/opengl/err) 24/26、[Vulkan](../../../../build/d18-t07/closing/vulkan/err) 14/17。两者 host stopped 为真、退出 0，未发布取消中的截图。前一次 quit 用错临时程序，不作在途依据。核对 [Runtime 退出顺序](../../../../Runtime/Main.cpp)、[截图取消与线程收拢](../../../../Runtime/ScreenshotReadbacks.cpp)、[GL 原生回收](../../../../Platform/OpenGLDeviceHost.cpp)和[Vulkan 呈现退休](../../../../Platform/VulkanPresentation.cpp)，保留 T06 已签收的独立退休合同。未重演硬件丢失。另在 Debug Vulkan 产品显式请求 Khronos 层和同步检查，保留未消费输出警告。

### 原生位置、显示和窗口

- `Native.exe` 复用 T05 的 Test.vert/Test.frag SPIR-V，在本次产品宿主的两个设备上核对 VB 偏移 8、直接 IB 偏移 4、首索引 1、基顶点 1、首实例 4，以及零 IB 偏移、参数偏移 4、首索引 2、基顶点 1、首实例 7/8 的两条间接绘制。两端[读取](../../../../build/d18-t07/native-draw.log)非索引、直接、空区和间接标记 13、14、1、18，scissor 外保留 1。实际静态绘制另由 `Observe.py` 临时记录页内元素起点、基顶点、实例起点，含 (6,4,2) 和 (8661,1707,9) 两实例批次。结合 Tiles 的负缩放、双面和 MASK、原图标记、透明深度与遮挡核对。
- [Quality.py](../../../../build/d18-t07/Quality.py) 按[复算输出](../../../../build/d18-t07/quality.json)核对 9 组同路径跨端与 12 组同 AA 对各自 Forward。每组两块 23×23 灰板区、发光片、红色斜面内点和背景共 1061 个样点。D32 最大差 0，RGB HDR、稳定 TAA 最大差均为 0.00054932，视口与窗口最大差均为 1 码，越界 0。以实际显示输入调用固定 Filament 标量参考，绕过 GPU LUT 插值和窗口编码，最大显示线性误差 0.003651、1 码。该结果限登记区域，未声明全屏逐点相同。六种后端和路径配对中 FXAA 与 None 上游 HDR 和 D32 相同，红色斜边局部有 236 个不同显示像素。
- `Run.py paint Session Release opengl,vulkan forward-none` 两端剪裁边界内外 188/0，方向标记 (240,50,10)。默认 GL 背缓冲还原行序后与合成色全幅 RGB 最大差 0，Vulkan 窗口取同笔图尾源和成功呈现回执。启动对照 `Run.py startup Physara Release default,opengl,vulkan short` 均正常退出。
- 透视 Lens 三组配到相位 3 时合成 HDR 相同，建史长度不同导致局部 TAA 差异，不用于证明镜头隔离。追加 `Optics.py`，沿同一 Lens 模型将场景和对焦距离等比缩为 1/10，使用 None、无环境及 SSR，分别取原始、仅 DoF、DoF 加 Bloom、后二者 +1 EV。五场景摘要前缀依次为 d80133d03a78、511abce78a3a、3c8b61721450、402dd86d3803、4a4619a28b37。实际目标视深 0.5、0.8、0.97 m，按原 CoC 界和场景线性阈值对比亮点与外侧暗背景。

### 热重载与镜头隔离

- `Reload2.py` 使用各自临时 checkout 的 Shaders 与 Engine/Shader/Interface。DisplayColorGrading.frag 先加入受控的 `#error rejected_trial`，再将线性 RGB 乘 0.5。两端失败均定位到 fragment，仍用代 2 和原灰板色 (35,35,36)。成功后代 3 约为 (22,23,23) 或 (23,23,23)。[GL 旧代观察](../../../../build/d18-t07/retired/opengl/err)票据 732、739、767。[Vulkan 延长观察](../../../../build/d18-t07/vk-retired/vulkan/err)票据 825、832、862。切换时原代仍有三个 owner，随后仅一份，最终弱引用过期。首次 Vulkan 回放在展示新代后即退出，补跑六轮确认清理。回放只写入临时副本。
- Opt 组两端上游同曝光 HDR 相同，近、焦、远 CoC 为 −3.914404、约 0、1.143382 像素，与独立薄透镜参考最大差 2.49e−7。近亮点中心向右 6 px，开启 DoF 后红从 0.044983 变为 1.990234。近点蓝色 Bloom 增量的 +1 EV 归一值 0.08618 与初值 0.08862 超过同倍率界。两端同现，背景为不随曝光倍增的 Unlit，卷积输入不满足全域同比例。保留该记录，追加 `Exposure.py` 替换为固定辐亮度的低于阈值背景，Physical.glb 摘要 `df0e44fb7b8ee9815fc9b6b79240d3fff4407ecca92d225acc0c78b45c2065cb`。只复测四组开关与曝光，仍按相同中心、各 RGB 通道和原界判定。

[Lens.py](../../../../build/d18-t07/Lens.py) 确认 Opt 基础、DoF 及 DoF 加 Bloom 的同曝光上游逐字节相同。三点签名与物理焦距 `0.012/tan(0.375)` 推导相符，焦点中心值保留，近远亮点足迹相对关闭时扩散。Phys 组四对实机结果在 0.5、0.8、0.97 m 中心红通道的 Bloom 增量分别为 0.8359375、1.03515625、0.921875。全部九分量 +1 EV 后除二与原增量最大差 0，原 Unlit 对照单列。核对两端中心、向右 6 与 12 px 的对应结果均在 HDR 界内。

### 能力边界与有效配置

`Packages.py` 对 381 个正式角色重算静态 ABI、接口和活动 IR。最大片元合计 8、常量范围 720 B、结构化声明 1 MiB。用 T01 的 native.cpp 对当前库和当前生成头重链 `Limits.exe`。包含 set 空洞需 4 个位置，实际 VolumeIblShadows 组合 19 个可见 sampler 准入，受控降至 18 时分别报告片元及合计限额不足。GL 按实际活动单元计，不套用 Vulkan 数值。另以 `Limit.py` 从正式 Frame 生成临时图能力对照，在 R16_UINT 单项去掉 ShaderLoad。Vulkan 请求 Deferred None 时 G3 flags 的 mask 从 172 变为 44，[诊断](../../../../build/d18-t07/limited/deferred-none-vulkan/out)保留纹理名和图编译拒绝，60 秒无合格进展后退出 1，无接受样本。恢复后 [Vulkan](../../../../build/d18-t07/accepted/deferred-none-vulkan/out) 和 [GL](../../../../build/d18-t07/accepted/deferred-none-opengl/out) 均取得原请求，受控对照不计成低规格实机。

<a id="a-device"></a>
### 维护者确认与窗口选卡 · 2026-12-14

维护者确认先选合格独显，仅有合格核显时可用核显，均不合格时禁用 Vulkan。本次 2.2 按 RTX 4080 Laptop 实机与能力门槛验收，取代额外最低规格实机要求。硬件门槛继续按实际角色判断，不以运行成功的设备参数作为最低要求。新增 2.4 与[窗口增量](specs/vulkan-window-presentation/spec.md)。保留默认 GL，未改公共 RHI 或提高需求。

| 项目 | 必要条件、对照与实际覆盖 |
|---|---|
| 配置 | 按[准入表](design.md#devices)和[架构](../../../../Docs/Architecture.md#vulkan)。图形基线单 Graphics 族，产品另需同窗口呈现、设备功能和安全退休条件。实际 NVIDIA 621.01，API 4211045，族 0，FIFO，单样本窗口。实机覆盖四附件 GBuffer、D32、阴影数组、HDR 混合、IBL、R32_UINT、复制及读回。 |
| 最紧角色 | [当前限制检查](../../../../build/d18-t07/Limits.cpp)用生成布局及实际活动峰值验证 4 个 set 位置、片元 sampler 19、片元合计 8、4 个颜色附件及对应范围。RTX 实得 32 个 set 位置，片元 sampler 1048576，颜色附件 8，UBO 65536 B，偏移 UBO/SSBO 64/16 B。模板、布局和实际激活分别判断。19/18、8/7、格式、组合用途、层数与样本要求的缺项对照见 [Limits 日志](../../../../build/d18-t07/limits.log)。GL 单独核对 Intel 4.6 的实际工作，纹理上限 16384、UBO/SSBO 绑定 84/16、合计纹理单元 192，偏移 16/4 B。 |
| 优先级 | [选择逻辑](../../../../Platform/VulkanDeviceHost.cpp)保留原始编号，独显和其余候选各自保持枚举顺序。原序 Intel 在前，[真实设备序列](../../../../build/d18-t07/policy-0/short-vulkan/err)首次尝试即选 2 号原生 RTX 4080 Laptop。两端 Release 正式 Deferred 票据均 14，Debug 分别 73 和 77。原版 [ForwardReference](../../../../build/d18-t07/product-Release/ForwardReference-vulkan/out) 票据 235，11 次 Draw、42 次绑定、158 道屏障，正常呈现与退出，仅验证功能。 |
| 拒绝及备选 | [Order.py](../../../../build/d18-t07/Order.py)与 OrderRun.py 用相同 NVIDIA 句柄受控模拟三个能完成窗口工作的候选，类型依次核显、独显、独显。依次验证首选 1、两独显受控失败后选 0、全失败按 1→2→0 尝试并保留 candidate=1 首因。仅枚举[实际 Intel](../../../../build/d18-t07/policy-4/short-vulkan/err)时缺 maintenance1 退出 1，不回退 GL；两台原生设备时选独显。首轮临时脚本误取同名 D3D12 转译适配器，API 拒绝符合预期，改正夹具后重跑。成功的核显回退只证明选择流程，未证明 Intel Vulkan 实机呈现。 |

调度基于类别和准入，未写死 NVIDIA 品牌或具体型号，不对其他硬件作产品支持承诺。

<a id="a1-handoff"></a>
## A1 · 实施和本地检查交接

2026-12-14，维护者已确认[设备策略与验收调整](#a-device)。本轮只改动窗口优先级、共享片元输入声明和 G0 基色量化，保留原设备门槛、物理模型和既有图提交协议。未修改 OpenGL 默认入口或 RenderGraph 生命周期。T07 的计划勾选仍待独立复核和收尾。

### 最终候选与复查入口

- 以 `v2.0@afbb0961a4a2a98be49d89e60396c7bc9d0a3d0a` 为基准，暂存为空。详见[产品清单](../../../../build/d18-t07/A1Product.json)及[交接清单](../../../../build/d18-t07/A1.json)。后者 SHA-256 为 `f1ae0e06b0820c480d7dcb9414fd55588a8be34656c8d971290b085f7ffbe014`。为保留后续轮次记录，实时问题单与本 tasks 的字节不在清单内。B 开始注释前可在仓库根运行 `python -B build/d18-t07/Evidence.py`，按清单核对 6263 个文件（含中间图、两配置包与历史失败对照）及 95 份成功的固定场景报告。该脚本确认身份，独立审查仍需核查期望和读回。
- 按[构建及运行说明](../../../../Docs/Build.md#developer-build)构建，binary 目录为 `build/d18-t07/native`。A1 Release exe SHA-256 `3c3decfca5767430beb32cfa9eedfb422ad9ac99a086a880e3f1b9cec9bb7bde`，Debug `66e079bb1d814ff632dcbfee5f25a9e6e6bc54f58fdde7cb44a402354cbbe985`。Packages.py 核实每配置 381 包及跨配置相同 ABI。包集合 Release `b0ec3fc8ab9ed556c096758afe2ad655338b38c133128296627ea25f6a2a4bb2`，Debug `340c758d7a595bbbc7b05d48ba021e7aa41aba79e59bb5e1f08607f78d3a3c49`。正式目标不引用临时目录中的脚本或观察程序。
- 以各配置目录的 Physara.exe 运行 `--backend=vulkan --hidden --width=656 --height=440 --benchmark-scene=Assets/Scenes/deferred-none.scene.json --benchmark-warmup=1 --benchmark-samples=1 --benchmark-vsync=1`。GL 换为 `--backend=opengl`。另以 Release 原版参考场景和无参数后端选择的短启动核对功能。每次具体命令在对应目录 run.json。保留 Debug 同步检查请求和实际层消息，10 条未消费输出警告，无 VUID、Validation Error 或 SYNC-HAZARD。没有以本轮采样作任何成本结论。
- 选卡修改后，重链 Probe 并实跑全部 18 项。[A1Pair.py](../../../../build/d18-t07/A1Pair.py) 的 `matrix` 模式读取[最终配对](../../../../build/d18-t07/a1-matrix.json)，[A1Quality.py](../../../../build/d18-t07/A1Quality.py) 重新比较[21 组输出](../../../../build/d18-t07/a1-quality.json)。编号按前述顺序为 10/11、12/12、13/13，10/11、11/12、13/13，13/14、14/15、16/16。原观察程序的闭环、G0 修复后与 A1 三个阶段的票据分别记录，最终判定以这组为准。温度、时序或驱动成本不在结论内。
- 其他定向检查复用同一工作区实跑结果。选择改动发生在候选准备前，两端实际选中设备、驱动、有效角色和已加载包内容未变。对照按运行程序摘要、实际场景、依赖与角色分别核实。材料比较的 Deferred 仅使用 `color/Tiles-deferred-*`，排除 `mat/` 内旧 G0 结果。required 失败、optional 核心回退另用 A1 正式程序复跑。临时图观察、交互输入、限额与枚举条件的改动只证明对应合同，均未写入正式构建。
- 临时程序的生成脚本 `Prepare.py`、`Session.py`、`Observe.py`、`Limit.py`、`Order.py`，工程 `build/d18-t07/CMakeLists.txt`，使用相同 VS x64 配置，输出在 `build/d18-t07/obs` 和 native/bin 下。保持已登记运行目录不变，补测另取目录。复算入口以 `python -B build/d18-t07/<脚本名>` 调用。首次输入失配、探针构建错误和原始对照不列为候选通过结果。

### 场景与证据索引

| 增量场景（文档内顺序） | 直接核对 |
|---|---|
| 项目基线 1–2 | [设备与门槛](#a-device)、Limits、limited 与 accepted。核对实际设备、受控缺项、首因和有效输出。 |
| 项目基线 3–5 | A1Pair、A1Quality、Evidence。含错相位、单点干预、原 G0 超差和修正后同口径对照。 |
| 项目基线 6–8 | Native draw、StaticDraw 的观察输出、Materials、Light、a1fallback。核对寻址、四个活动扩展角色、深度、光照和透明序。 |
| 项目基线 9–10 | Light、Stability、move、Lens、A1Quality、paint。分别核对透明前命中、历史、镜头和窗口的实际生产身份。 |
| 项目基线 11–13 | pick3、Decode、retired 与 vk-retired、Native pool、closing。核对新意图、文件像素、Shader 代切换、复用和停止。 |
| Vulkan 窗口 1–3 | policy-0 至 policy-5、product-Release、product-Debug。分开核对实际枚举、可用核显的受控顺序、真实 Intel 缺项与全拒绝首因。 |

**限制**　未实测合格 Intel Vulkan 窗口、仅 EXT 维护路径、真实设备丢失或多显示器环境。固定采样点、局部条纹和已声明的代表组合不构成所有像素或任意硬件无差异的承诺。保留斜边和 Unlit 混合背景两项不满足同表面、等比例前提的观察数据。性能、部署及正式交付属于 T08。

**A 自检**　两份增量共 6 项新增要求、16 个场景。单项严格校验和全量严格校验通过，后者 58/58。核对本次文档及本地链接和锚点、任务编号、计划原勾选状态。git diff --check 无空白错误，Git 在部分文件提示工作区换行转换。未执行独立 B 验收或归档前最终 verify。

**交审**　已在[当前问题单](review-signed.md)登记 A1。建议独立 B 首审 X 档，按 2026-12-14 映射为 GPT-6.3 Astra / max。重点复查 T07 选卡优先级与诊断、SPIR-V 入口接口、sRGB 量化和跨端观察是否对应同一有效工作。实际配置待维护者与 B 确认。

### A2 整改取样约定

2026-12-14，按 [B1 的七项意见](review-signed.md) 另建 [A2](../../../../build/d18-t07/A2/)，保留 A1 与 B1。原限值、遮罩、色板内区及九组输入不变。运行前封存程序、资源、运行头及实际包序列，运行后重新核对。补跑交互并按发布回执配对，不能用构图时的历史代替。

- CR-001 逐项核对 255 个分界两侧与 B1 两次曝光的 15870 个分量，同时保留 0.5、附件 AO、MASK、视口和窗口对照。
- CR-002 单独关掉 IOR、specular、clearcoat、sheen 各一项，其对应格至少一个通道变化超过两个半精度步长。斜板法线朝 +X，厚度为正，IOR 从红到蓝递增，出射位移依次向左增大。背景从左到右红蓝递增，故对比中心 IOR 时红增、蓝减，各超过两个半精度步长，绿保持在一个步长内。
- CR-003 透视镜沿用命中点 (203,223)，在红光前加折射与混合标记，核对前驱颜色、深度、trace 与合成。对照同一环境关闭 SSR，镜面命中应增加红光，未命中应沿用环境。CR-005 在有历史时切换 Bloom，移动及曝光继承合格历史，cut 和内容编辑拒绝旧前驱，核实首帧与后继。
- CR-004 从正式宿主取原编号，受控顺序与丢失另列。CR-006 分开记录 GL 实际 lowering、阶段和合计限额、真实链接与缺一拒绝。CR-007 使用已登记的普通 Forward+ 帧，校验错代、缺件和错误前驱的拒绝。

#### A2 定向复算区域

- [Cases.py](../../../../build/d18-t07/A2/Cases.py) 在正交画布中心放置绕 Y 转 0.72 rad 的斜板，局部厚度 0.65 m，等比缩放 2，IOR 1.5，色散 24。用折射定律得 R/G/B 出口 x 约 −0.17915 / −0.34030 / −0.43959 m，以相邻出口中点分隔背景。取中心 x=319..321、y=179..183，逐点对照强度比 0.9/0.41 和 0.05/0.54，分别允许 0.01、0.003 的绝对误差，绿沿用一个半精度步长。两端同档仍按连续区原界核对。单项关断沿用 Tiles 顶排两格中心。区别于常规产品配置，这里特意用大色散拉开波段。
- [透明标记](../../../../build/d18-t07/A2/native/bin/Release/Assets/Scenes/Mixed.scene.json) 的来源在画布 (374,181)，对照透视 D32 的 9.38 / 8.55 m。镜面命中取 trace 局部 (203,223)，对应画布 (281,223)。初次观察在同镜面内选出未命中点 (190,120)，固定该点与关闭 SSR 的画布 (268,120) 对照。用同夹具独立重放，另将历史的导出和配对同时错接到合成 D32，保留两个结果。仅认同票据的已发布帧及事件完成后的读回。
- 运动沿用 (194,254) 显露区和移动后发光面中心 (309,281)。Bloom 在两端已有两帧共同前驱时启用，从发布回执追踪到生效。色板按 B1 原坐标复算，记录每个量的最坏点，窗口取画布加 (8,69)。

<a id="a2-handoff"></a>
### A2 · B1 整改和本地复验

**范围**　2026-12-14，基于 `v2.0@afbb0961a4a2a98be49d89e60396c7bc9d0a3d0a` 未提交工作树。保留 [B1 注释及原问题单](../../../../build/d18-t07/A2/before/Docs/CodeReview.md)。本轮产品差异限于 [G0](../../../../Shaders/Passes/GBuffer/Core.frag)、[窗口候选事实](../../../../Platform/VulkanDeviceHost.hpp)和[成功诊断](../../../../Platform/VulkanDeviceHost.cpp)。其余整改补强临时标样、观察和复算。没有改变角色、设备门槛或颜色容差。架构依据仍是[后端边界](../../../../Docs/Architecture.md#vulkan)和[设计](design.md)。

**候选**　在 `build/d18-t07/A2/native` 使用 VS 2022 x64 独立配置并重建 Release 和 Debug 的 Physara，临时程序另在 A2/obs 链接。[Product.json](../../../../build/d18-t07/A2/Product.json) 的 SHA-256 为 `51811bccb623c788a96b267173e2a40d06a1d147fd05789eb9a38e2d22e7eeaf`。两配置分别核对 10 个 Runtime 对象、26 个正式库、运行头及 381 份包。正式程序摘要前缀为 `e95e33e08e43`、`fcd076f191ef`。按 [Prior.py](../../../../build/d18-t07/A2/Prior.py) 核对 [旧输入和新旧模块](../../../../build/d18-t07/A2/prior.log)，A1 6263 项和 B1 113 项相符。重建后编译器指纹和包身份须取新值。两配置仅 StaticCoreGBuffer 的 SPIR-V 字节变化，全部 ABI、活动资源及阶段接口保持一致。

#### 帧、材料与前驱

- **CR-001**　正向幂运算误差可能跨过半码。按逆传递函数给出每个 sRGB8 舍入区间的首个 FP32 位模式，在着色器内逐位定位，再将目标码中心还原为线性值交给附件。AO、MASK 及 G1 沿原处理。[独立十进制复算](../../../../build/d18-t07/A2/Swatch.py)检查 255 个界及两侧共 510 个值。[原板与 +1 EV](../../../../build/d18-t07/A2/Swatch.log) 各 15870 个分量，G0 逐点符合期望，G1、D32 跨端一致，HDR 最大差分别 0.00018311、0.00036621，均在 (399,234) 蓝，超限均为 0。第 8 格 (421,232) G0.g 同为 161，+1 EV 的 HDR.g 为 0.08868408 / 0.08843994。灰板 188。两档视口、窗口最大差各 1 码。
- [九组有效工作](../../../../build/d18-t07/A2/a1-matrix.json)和[同端路径与跨端像素](../../../../build/d18-t07/A2/a1-quality.json)均复跑。A2 内 `a1/` 是新候选复用的九组组名。HDR、TAA 最大差 0.00054932，D32 一致，视口与窗口最多 1 码，GL 默认背缓冲逐码相同。Release 正式 Deferred None 票据均 14，Debug 正式 Deferred TAA 为 GL 69 / Vulkan 77，均完成关闭。Debug Vulkan [原输出](../../../../build/d18-t07/A2/product-Debug/deferred-taa-vulkan/out) 保留 10 条未消费片元输出警告，未见 VUID、验证错误或同步 hazard。
- **CR-002**　[斜板及单项对照](../../../../build/d18-t07/A2/frames.log)在两端的 Single IOR 中心得 (0.393066, 0.383301, 0.517090)，RGB 得 (0.862793, 0.383301, 0.047913)。仅切换档位的 15 个点都符合出口方向及比值。保持其他材质输入，分别撤掉 IOR、specular、clearcoat、sheen 时各格最大通道差折算为 565.5、1044.5、895.25、18 个较大端的半精度步长。三路 [Tiles 与 Neutral](../../../../build/d18-t07/A2/Materials.log)复跑，单独保留薄壁、吸收、MASK 孔洞、双面和排序混合对照。旧正入射结果不再承担色散证明。
- **CR-003**　[导出、前驱与错接对照](../../../../build/d18-t07/A2/all-history.log)中，GL 204→205、Vulkan 237→238 取前驱的透明前颜色 17.1 和深度 2.1，合成深度为 19.2。GL 标记红从 7.160156 降为 0.072266，Vulkan 降为 0.072388，D32 从 0.00668773 变为 0.00772681。两端命中红 7.160156，置信度 1，最终红 6.46875。未命中置信度 0，环境红同为 0.065918。仅错接合成 D32 时命中消失，红回落至 0.065674。见 [Trace.py](../../../../build/d18-t07/A2/Trace.py)、[正常回执](../../../../build/d18-t07/A2/verified/Mixed-vulkan/err)及[错接回执](../../../../build/d18-t07/A2/wrong/Mixed-vulkan/err)。ACCEPT 与 DATA 均在图形队列事件等待并轮询成功后记录，完成的是该笔读回，不能据此推断窗口呈现已退休。
- **CR-005**　按发布后的 `RenderedScene` 核对 PUBLISHED 中的样本和两类前驱，PLAN 与 SESSION 仅供辅助。移动 16←15，显露红 0.052765→0.017990。+1 EV 19←18，发光红 2.5→5。cut 22 和内容版本 2 的首帧 25 均不继承，23←22、26←25，隐藏后恢复背景。样本 0..15 后回到 0，零前驱、旧票据、错相位等干预被拒。[GL](../../../../build/d18-t07/A2/sequence/opengl/err) 与 [Vulkan](../../../../build/d18-t07/A2/sequence/vulkan/err) 分别在 205 / 236 后请求 Bloom，等待期间及生效帧均接续本端上一次合格 TAA 和 SSR。相位 13 的 209←208、240←239 均已生效，(270,200) 红由 6.464844 升至 8.03125。GL 的宿主完成计数保持 0，使用上述 RHI 事件确认。
- [定向统计](../../../../build/d18-t07/A2/metrics.json)逐项记录样本数、最大差及坐标、超限数，含斜板、单项关断、镜面、运动与镜头。着色器的查表成本未作同口径测量，归 T08。

#### 设备、入口与交互

- **CR-004**　[正式路径](../../../../build/d18-t07/A2/fields/SwatchesEV-vulkan/err)通过宿主诊断读取 `candidate=2`、RTX 4080 Laptop 和族 0。[受控顺序](../../../../build/d18-t07/A2/admission.log)只在枚举与失败输入处注入，成功编号来自正式消息。重复合格句柄、首项视作核显时先选 1，1、2 拒绝后选 0。全失败依次尝试 1、2、0 并保留 1 的首因。真实 Intel 单独尝试缺 maintenance1。受控设备丢失、表面丢失均在 2 停止。两端仍分别是 Intel GL 与 NVIDIA Vulkan，未验证合格核显的真实 Vulkan 窗口，未扩大硬件承诺。
- **CR-006**　[Budget.cpp](../../../../build/d18-t07/A2/Budget.cpp)在 Intel 4.6 上由当前产品 SPIR-V 创建 Shader，按活动资源生成匹配布局，调用正式 BuildBindingPlan 和 LowerShader。运行表中 380 个产品程序逐项核对，另 1 份非产品包仅参与包完整性检查。[原生输出](../../../../build/d18-t07/A2/admission/out)中 LOWER 表示仅生成代码，LINK 表示该夹具另在驱动编译并链接。各列依次为去重 UBO、SSBO、采样对，三类的 VS、FS、合计以及合计输出资源和片元输出数。设备行末项是合计输出资源上限。

| GL 活动峰值 | 去重位置需求 / 实得 | VS 需求 / 实得 | FS 需求 / 实得 | 合计需求 / 实得 |
|---|---|---|---|---|
| UBO | 5 / 84 | 1 / 14 | 5 / 14 | 5 / 70 |
| SSBO | 9 / 16 | 3 / 16 | 7 / 16 | 10 / 80 |
| 采样对 | 19 / 192 | 0 / 32 | 19 / 32 | 19 / 192 |

不同列按各程序独立取峰值。DeferredLightingIblShadows 需 5 个片元 UBO。StaticForwardPlusSheenClearcoatIblShadowsAoContactSsr 实际链接，片元 19 对，3+7 个阶段存储块加 1 个片元输出，共 11 / 16。仅将该限额改为 10，正式计划明确拒绝 11/10。此最紧组合未作产品绘制承诺。九组在 Intel 实际执行的代表包括 [StaticForwardPhysical](../../../../build/d18-t07/A2/a1/forward-none-opengl/out)、[StaticForwardPlusPhysical](../../../../build/d18-t07/A2/a1/forward-plus-none-opengl/out)、[StaticCoreGBuffer 和 DeferredLightingPhysical](../../../../build/d18-t07/A2/a1/deferred-none-opengl/out)。Vulkan 的 19/18、8/7 等缺项对照沿用[原设备表](#a-device)，角色 ABI、活动资源和限额逻辑未变。

临时逐个链接全部程序的尝试在 300 秒预算内未完成。拆分后首个 Budget 已输出所有计数，但漏调 DrainDeviceWork 触发退出失败。两次均排除。采用显式收拢后重新运行的 [admission](../../../../build/d18-t07/A2/admission/run.json)，仅对上述峰值角色和三个基础角色做额外驱动链接。未以生成代码冒充全量执行。

- **CR-007**　[Seal.py](../../../../build/d18-t07/A2/Seal.py)在进程启动前保存 invocation.json，结束后复核并写 run.json。绑定命令、配置程序、实际运行头、按头中顺序拼接的 381 个包摘要、场景、模型、外置依赖及有关环境。源码热重载额外封存 checkout、bad、good 和原片元源码，结束验证 good 已发布。程序摘要前缀为 Session `33f550de68a3`、Observe `6b1928d86d7c`、Live `412e8bdc8a7d`。旧交互记录仅留作历史。
- [截图检查](../../../../build/d18-t07/A2/Decode.log)、[拾取与替换](../../../../build/d18-t07/A2/pick3/vulkan/err)、运动、热重载与[在途退出](../../../../build/d18-t07/A2/closing/vulkan/err)两端重跑。EXR 去预曝光及 PNG 像素与本端来源一致，迟到拾取未覆盖 reference-05。坏片元保持代 2 和 (35,35,36)，正确修订发布代 3 后 GL (22,23,23)、Vulkan (23,23,23)，原代弱引用随后过期。退出时票据 21 仍有 1 笔截图在途，均关闭成功。两端 [Light](../../../../build/d18-t07/A2/Light.py) 的普通 Forward+ 参照改为 A2 内已登记的 `a1/forward-plus-none-*`，重新核对溢出、Hard、PCF 与 11 层遮挡。
- **附加建议**　[间接绘制](../../../../build/d18-t07/A2/draw-test/out)将两个记录的基顶点设为 4、7，仍取首索引 2、首实例 7、8。在同一 scissor 内分开覆盖 x=26 和 28，两个设备均读到 13、14、空区 1、17、18。[同库图池复跑](../../../../build/d18-t07/A2/pool-test/out)保持单槽复用及外借背压。

#### A2 复核入口

从仓库根目录运行 `python -B build/d18-t07/A2/Evidence.py`，默认只读。[A2 清单](../../../../build/d18-t07/A2/A2.json) SHA-256 为 `88a096587cceb620c4bda525cdfef13aa1435222f069bacb44b7f1245cab4b19`。含 4619 个文件，关联 72 个基准运行、14 个交互运行和 8 个选卡运行，另登记限额、原生绘制与池回执。包括受控负例，数量不代表均为正常产品帧。校验拒绝错程序、错包序列、错热重载修订、缺帧与清单外参照。问题单与任务进度单独读当前文件。A1 历史身份按 Prior.py 检查，未变的同表面条纹、镜头曝光隔离、受控能力缺项和失败路径仅作旧证据，沿用原限制。

按需在 A2 目录执行 `python -B Swatch.py`、`python -B CheckFrames.py`、`python -B History.py live`、`python -B Admission.py`、`python -B Metrics.py`。保存的结果另含 Materials、Decode、Light、A1Pair 与 A1Quality。原九组脚本接受的时域来源已改为 PUBLISHED。无需重新生成标样或覆盖清单。

**交接**　[原问题单](review-signed.md)按稳定编号填写 A 自检。建议 B2 仍用 [X 档](../../../../Docs/Developments/AgentModels.md#review-tier)，当前为 GPT-6.3 Astra / max。重点复核半码、同票据透明前颜色与深度、跨帧回执以及程序与资源身份。实际配置由维护者确定，B 复核和签收尚未完成。

**静态检查**　2026-12-14，单 change 严格校验通过，全量严格校验 58/58，任务 25/29。核对当前问题单、任务、开发总表、D18 计划中的 433 个本地引用及锚点。Git 差异检查通过，仅提示部分工作区文件换行符转换。

<a id="b2-review"></a>
### B2 · 独立复核与签收

2026-12-14，[原问题单](review-signed.md#b2)的七项正式问题全部关闭，间接绘制建议已采纳。**代码正确性与注释可读性均通过。** 签收 [A2](#a2-handoff) 的 `v2.0@afbb0961a4a2a98be49d89e60396c7bc9d0a3d0a` 加工作树差异及未跟踪输入，[A2 清单](../../../../build/d18-t07/A2/A2.json) SHA-256 为 `88a096587cceb620c4bda525cdfef13aa1435222f069bacb44b7f1245cab4b19`。核对窗口头与实现、G0、接口生成器及 Deferred 入口的完整说明，B2 保留该版源码。两轮 B 实际档位、模型及推理级别待维护者确认。

- **CR-001、004**　独立核对全部 255 个 sRGB8 分界。用原色板和 A2 Probe 在 Intel GL 与 NVIDIA Vulkan 各实跑两档曝光，GL 票据 11、Vulkan 票据 12。各 15870 个 HDR 分量越界为 0，原失败点绿色同为 161。重放见正式宿主选择原 2 号设备，复核受控顺序与终止条件。[B2 输入与回执](../../../../build/d18-t07/B2/B2.json) SHA-256 为 `f6bd808e993ceeead9b1503c99b2f52b1acd5736a3adefa49a84947bdcc0c154`。
- **CR-002、003、005**　独立从模型推导波段落点，复核四个单项关断、透明前颜色与 D32、错误深度负例、运动及 Bloom 切换的已发布相位和前驱。正常 SSR 命中置信度为 1，错接合成深度后为 0。复算九组配对、12 组路径对照和 22 组定向统计，无超界。
- **CR-006、007**　更正 A2 设备表对第 381 份包的分类。380 份具有 `product` 标记，另 1 份为编辑器实际消费的 EditorUi。B2 在 Intel GL [补测其 lowering 和峰值角色链接](../../../../build/d18-t07/B2/admission/out)，峰值不变，合计输出 11/10 拒绝。核对两配置实际包和运行头，复核 14 份交互程序与输入身份、热重载修订、截图解码、拾取与退出。复用 A2 的已登记原生回执，未另行重建或重跑全矩阵。

硬件和历史复用限制沿用 A2，Debug Vulkan 的 10 条未消费片元输出警告保留。A 负责第 8 组的最终验证、签收原件留存、规格同步和归档。

<a id="signed-inputs"></a>
## A · 签收核对与最终验证

### 8.1 签收范围

2026-12-14，B1 退回的 3 项 P1 和 4 项 P2 均已按 [A2](#a2-handoff) 修正。[B2](review-signed.md#b2) 逐项关闭 CR-001 至 CR-007，确认代码正确性与注释可读性，另确认两条索引间接记录均有独立样点。A 建议两轮使用 X 档、GPT-6.3 Astra / max，维护者调度的实际档位、模型及推理级别均未确认。B2 未再改动编译输入。

- [问题单原件](../../../../build/d18-t07/final-verify/CodeReview-signed.md)按原始字节保存，SHA-256 `c431197aac9c6bf18e830bde015701929923a18fbd0ac87830efb8cb28ab2f3e`。[随 change 留存的阅读副本](review-signed.md)只调整链接。两轮意见、整改、复核与注释覆盖均按原编号保留。
- [签收输入快照](../../../../build/d18-t07/final-verify/signed-inputs.json) SHA-256 `f59ce367d6e456f6588c62b29a8344856a57d178fdbc0f85349b5cee0ce66e3c`。基准为 `v2.0@afbb0961a4a2a98be49d89e60396c7bc9d0a3d0a`，无暂存，留存当时 10 份跟踪差异、6 份新增工件及工作树补丁。先按签收态运行 A2/Evidence.py，4619 项全部匹配，程序、场景及依赖、运行头、实际包和各次运行归属通过。该脚本要求签收时的目录与 Git 状态，归档后使用快照核对。
- [B2 清单](../../../../build/d18-t07/B2/B2.json) SHA-256 `f6bd808e993ceeead9b1503c99b2f52b1acd5736a3adefa49a84947bdcc0c154`。57 项哈希相符，4 次色板运行的 24 份读回逐一与 A2 一致。采纳 B2 对 CR-006 的分类更正，运行表覆盖 380 个带 product 标志的角色和 1 个实际使用的 EditorUi。后者需要 1 个顶点 UBO、1 个片元采样对和 1 个颜色输出，最紧组合与缺一拒绝结论不变。

<a id="final-verify"></a>
### 8.2 最终验证

<a id="final-native"></a>
#### 正式程序实跑

2026-12-14，使用签收的 Release `Physara.exe`，SHA-256 `e95e33e08e438efbdb997460e3da40a5c58866ddada100571d849edbea4c3281`。没有重建、插桩或更换包。按[主场景配方](#a-inputs)运行 Deferred None。派生文档 SHA-256 `37ee641a123a88135f243e4e54108b6b2e6028f95821f292073bd503bf4282c1`。从根目录对两种 backend 分别运行以下命令，替换尖括号参数。输出目录由外部记录程序分别管理。

```text
build/d18-t07/A2/native/bin/Release/Physara.exe --hidden --width=656 --height=440 --backend=<opengl|vulkan> --benchmark-scene=Assets/Scenes/deferred-none.scene.json --benchmark-warmup=1 --benchmark-samples=1 --benchmark-vsync=1
```

| 实际设备与原生窗口 | 预热 → 采样 | 正常输出与退出 |
|---|---|---|
| [Intel GL 4.6，32.0.101.6129](../../../../build/d18-t07/final-verify/native/deferred-none-opengl/out) | 13 → 14，交换间隔 1 | 23 个活跃 Pass、13 次绘制，含编辑器叠加，呈现成功，关闭完成，退出 0 |
| [RTX 4080 Laptop Vulkan，621.01](../../../../build/d18-t07/final-verify/native/deferred-none-vulkan/out) | 13 → 14，FIFO | 23 个活跃 Pass、13 次绘制，含编辑器叠加，呈现成功，关闭完成，退出 0 |

[本轮原生回执索引](../../../../build/d18-t07/final-verify/native.json) SHA-256 `7a0a795add9c9f5acaf444c80bc1e0184a2cb909e1eba62895833c22370d5717`。与各自 A2 正式帧逐端核对，调用记录仅观察目录不同。实际 View、场景及依赖、7 个加载角色和内容均跨端一致。两者窗口均为隐藏的真实 656×440 窗口。起初用 GL 的交换间隔字段检查 Vulkan，按 [Benchmark.cpp](../../../../Runtime/Benchmark.cpp) 第 158–182 行改为分别核对本端原生回执。Vulkan 的该字段为空，FIFO 满足同步请求。第 391–392 行要求同一票据已呈现且交换成功。隐藏窗口验证提交和呈现协议，不证明显示器扫描输出。

#### OpenSpec 核对结果

| 维度 | 判定 |
|---|---|
| 完整性 | proposal、design、两份 specs、tasks 齐全。实施、双方审查及签收留存完成。此次验证覆盖全部 6 个新增要求、16 个场景，无修改、删除或重命名。完成本项后为 28/29，最后一项为验证后的同步与归档前核对。 |
| 正确性 | 下表按增量顺序核实原生与受控路径。9 组跨端、12 组同端对照均有有效结果。22 组定向统计共 180680 个分量未越界。无未解决的产品缺口。 |
| 一致性 | 保持设备、窗口、渲染角色和已发布 View 的职责分离。未改变默认 GL、公共 RHI、物理单位、一次编码或独立呈现退休协议。正式工程未依赖临时脚本或夹具。 |

| 增量及场景 | 实现与直接消费者 | 结论及证据范围 |
|---|---|---|
| 项目基线 1–2 · 设备、窗口与有效配置 | [GL 计划](../../../../RHI/OpenGL/BindingPlan.cpp) 42–235 行，[Vulkan 活动输出](../../../../RHI/Vulkan/Pipeline.cpp) 128–131 行 | 结合[设备表](#a-device)、B2 的 UI 补测、受控限额拒绝与实际窗口回执。离屏资格、产品准入和配置退路分别成立。 |
| 项目基线 3–5 · 帧配对与误差 | [片元输入生成](../../../../Engine/Shader/Interface.cpp) 310–341 行，[Deferred 入口](../../../../Shaders/Passes/Deferred/Lighting.glsl) 1–5 行，[G0](../../../../Shaders/Passes/GBuffer/Core.frag) 12–100 行 | 正式程序本轮重跑。复用等输入 A2 读回、B2 独立复测和错相位、单点及错代对照。两端和路径对照最大 HDR、TAA 差 0.0005493164，D32 一致，视口与窗口各至多差 1 码。 |
| 项目基线 6–8 · 静态贡献 | [静态批次](../../../../Engine/Renderer/Draw/StaticDraw.cpp) 1415–1498 行，[不透明及折射](../../../../Engine/Renderer/Paths/Forward.cpp) 4248–4295、4525–4535 行 | 复核定向颜色及覆盖、远面、双记录寻址、四项关断、色散、完整灯集、阴影与排序混合。旧正入射结果只说明吸收差异。 |
| 项目基线 9–10 · 历史和显示 | [历史配对](../../../../Runtime/Frame.cpp) 1082–1104 行，[TAA 与镜头](../../../../Engine/Renderer/Paths/Forward.cpp) 4404–4419、4525–4557 行，[View 发布](../../../../Engine/Renderer/View.cpp) 1244–1307 行 | 复用正常命中与错深度、失效与重建、条纹、薄透镜、等比例曝光、Bloom、FXAA、调色与 UI 对照。保留斜边与混合 Unlit 的原限制。 |
| 项目基线 11–13 · 交互与寿命 | [拾取](../../../../Runtime/PickReadbacks.cpp) 85 行起，[截图](../../../../Runtime/ScreenshotReadbacks.cpp) 567 行起，[换代](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp) 1456–1616 行，[图池](../../../../Engine/Renderer/RenderGraph/GraphResourcePool.cpp) 与 [主循环关闭](../../../../Runtime/Main.cpp) 901–927 行 | 复用身份匹配的拾取替换、EXR/PNG 解码、热重载失败与成功、旧代释放、池背压及在途退出。两端本轮正常收拢完成。 |
| Vulkan 窗口 1–3 · 独显优先、核显回退、全拒绝 | [窗口宿主](../../../../Platform/VulkanDeviceHost.cpp) 144 行起、261–328、457–465 行 | A2 八组顺序与丢失对照、B2 正式设备消息和本轮 RTX 实跑相符。先试合格独显，允许合格核显，全部不合格时拒绝 Vulkan 并保留首因。 |

**结论**　可同步两个增量。当前硬件范围遵从维护者确认的实机与门槛，未把核显受控回退当作 Intel Vulkan 窗口实测。保留 Debug 层的 10 条未消费输出警告。两端 GPU 不同，不能将差异单独归因于 API。成本、实际部署与完整交付留给 D18-T08。

<a id="spec-sync"></a>
### 8.3 规格同步与归档前核对

2026-12-14，按 spec-driven 的两份增量，仅在对应主规格的 Requirements 下追加新增正文。未移除、重命名或修改现有要求。比对[同步前](../../../../build/d18-t07/final-verify/before-specs.json)与[同步后](../../../../build/d18-t07/final-verify/after-specs.json)的 57 份主规格，另外 55 份逐文件未变，两份更新文件的原文均按字节保留，包括原有 OpenGL 交付条款。

| 主规格 | 新增要求 / 场景 | 同步后要求 / 场景 |
|---|---|---|
| [project-baseline](../../../specs/project-baseline/spec.md) | 5 / 13 | 23 / 51 |
| [vulkan-window-presentation](../../../specs/vulkan-window-presentation/spec.md) | 1 / 3 | 11 / 30 |

逐项与[项目基线增量](specs/project-baseline/spec.md)、[选卡增量](specs/vulkan-window-presentation/spec.md)比对，六个标题各出现一次，全部新增场景及要求正文一致。主规格[严格校验](../../../../build/d18-t07/final-verify/sync-specs.json)通过 57/57，含活动 change 的[全量严格校验](../../../../build/d18-t07/final-verify/sync-validate.json)通过 58/58。签收原件与阅读副本已核对，移动后仅调整路径及收尾记录。

<a id="archive-close"></a>
## 归档收尾

2026-12-14，D18-T07 已验收归档。B2 签收 A2 的实现与注释，七项问题全部关闭。A 已完成[签收留存](#signed-inputs)、[正式帧验证](#final-native)和[规格同步](#spec-sync)。下一项为 [D18-T08](../../../../Docs/Developments/D18-Vulkan.md#d18-t08)，待维护者调度。D18 的整体交付与初始开发封存仍待完成。

- **归档前**　[四类工件](../../../../build/d18-t07/final-verify/archive-status.json)完成，[任务](../../../../build/d18-t07/final-verify/archive-apply.json)为 29/29。新增要求 6/6，场景 16/16，未遗留未验证的必需项。[单项](../../../../build/d18-t07/final-verify/change-verify.json)和[全量严格校验](../../../../build/d18-t07/final-verify/before-validate.json)通过，后者 58/58。主规格已匹配全部增量。
- **归档移动**　执行 `openspec archive verify-opengl-vulkan-rendering-parity --skip-specs --yes --json`。[CLI 回执](../../../../build/d18-t07/final-verify/archive.json)确认未重复更新规格。[移动前](../../../../build/d18-t07/final-verify/before-move.json)与[移动后](../../../../build/d18-t07/final-verify/after-move.json)的元数据、提案、设计、任务、两份增量与阅读副本七项摘要逐一相同。随后调整相对链接，追加本段。
- **签收复查**　[阅读副本](review-signed.md#b2) SHA-256 `6ab92ad4ed45fc52909bc3c27cbb8e1676be71d8fe873c0be09b25b6e65afa32`，可由签收原件仅重定位链接得到。[移动后复核](../../../../build/d18-t07/final-verify/post-match.json)确认 A2 的 4619 项、B2 的 57 项及 A 的最终实跑身份一致。已更新的计划和移动的工件用留存的签收态原件核对，产品与构建输入仍查工作树和原生文件。
- **归档后**　[活动列表](../../../../build/d18-t07/final-verify/after-list.json)为空，[全量严格校验](../../../../build/d18-t07/final-verify/after-validate.json)通过 57/57。主规格与同步后快照一致。[初始开发总表](../../../../Docs/Developments/Developments.md#current-stage)与 [D18 分卷](../../../../Docs/Developments/D18-Vulkan.md#d18-t07)已更新，T07 三项通过，T08 原文与未勾选状态保留。
- **问题单恢复**　留存与归档核查完成后，实时问题单已按[空模板](../../../../Docs/CodeReview.md.tpl)恢复，逐字节一致，SHA-256 `50827035bf49b2a7aa7e993062906d3073985200e0f790d84b26f2462288f6e9`。归档、计划、说明、主规格和模板中的 660 处本地链接及锚点均有效。Git 差异和新增工件空白检查通过。
